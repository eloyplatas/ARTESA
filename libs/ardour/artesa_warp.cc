/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#include <algorithm>
#include <cinttypes>
#include <cmath>
#include <cstring>
#include <fcntl.h>
#include <mutex>
#include <sstream>
#include <thread>
#include <unistd.h>

#include <glib/gstdio.h>
#include <glibmm/fileutils.h>
#include <glibmm/miscutils.h>

#include <rubberband/RubberBandStretcher.h>

#include "pbd/compose.h"
#include "pbd/file_utils.h"

#include "ardour/artesa_warp.h"
#include "ardour/audioregion.h"
#include "ardour/filename_extensions.h"
#include "ardour/region_factory.h"
#include "ardour/session.h"
#include "ardour/session_directory.h"
#include "ardour/source_factory.h"
#include "ardour/transient_detector.h"

#include "pbd/i18n.h"

using namespace ARDOUR;
using std::shared_ptr;
using std::string;
using std::vector;

typedef ArtesaWarpSource::Spec Spec;
typedef vector<vector<float> > Planar;

/* --------------------------------------------------------------- the cache */

static char const* const cache_dir = "warp";
static char const* const suffix    = ".awarp";

/* file: header, then the channels one after the other, float */
struct Header {
	char     magic[4];
	uint32_t channels;
	int64_t  length;
};

static string
cache_path (Session const& s)
{
	return Glib::build_filename (s.session_directory ().root_path (), cache_dir);
}

static bool
stretched (ArtesaWarpMap const& m, size_t i)
{
	return m[i + 1].s - m[i].s != m[i + 1].w - m[i].w;
}

/** all that the sound of a piece depends on */
static string
piece_name (Spec const& spec, size_t i, float rate)
{
	std::ostringstream o;
	o << "v4 " << rate << ' ' << spec.map[i + 1].s - spec.map[i].s << ' ' << spec.map[i + 1].w - spec.map[i].w;
	for (auto const& in : spec.inputs) {
		o << ' ' << in.source.to_s () << ':' << spec.map[i].s + in.offset;
	}
	string const str = o.str ();
	uint64_t     h[2] = { 14695981039346656037ull, 1099511628211ull * 7919 };
	for (unsigned char c : str) {
		h[0] = (h[0] ^ c) * 1099511628211ull;
		h[1] = (h[1] ^ (c + 131)) * 1099511628211ull;
		h[1] ^= h[1] >> 29;
	}
	char buf[40];
	snprintf (buf, sizeof (buf), "%016" PRIx64 "%016" PRIx64, h[0], h[1]);
	return string (buf) + suffix;
}

static bool
valid (string const& path, uint32_t channels, samplecnt_t length)
{
	GStatBuf st;
	return g_stat (path.c_str (), &st) == 0 && st.st_size == (off_t)(sizeof (Header) + sizeof (float) * channels * length);
}

static bool
write_piece (string const& path, Planar const& data, string& err)
{
	string const tmp = string_compose ("%1.%2.tmp", path, std::hash<std::thread::id> () (std::this_thread::get_id ()));
	FILE*        f   = g_fopen (tmp.c_str (), "wb");
	if (!f) {
		err = string_compose (_("Cannot write %1 (%2)"), tmp, g_strerror (errno));
		return false;
	}
	Header h;
	memcpy (h.magic, "AWP1", 4);
	h.channels = data.size ();
	h.length   = data[0].size ();
	bool ok    = fwrite (&h, sizeof (h), 1, f) == 1;
	for (auto const& c : data) {
		ok = ok && fwrite (c.data (), sizeof (float), c.size (), f) == c.size ();
	}
	ok = fclose (f) == 0 && ok;
	if (!ok || g_rename (tmp.c_str (), path.c_str ()) != 0) {
		err = string_compose (_("Cannot write %1 (%2)"), path, g_strerror (errno));
		g_unlink (tmp.c_str ());
		return false;
	}
	return true;
}

static void
read_or_silence (shared_ptr<AudioSource> src, Sample* dst, samplepos_t pos, samplecnt_t cnt)
{
	memset (dst, 0, sizeof (Sample) * cnt);
	if (!src) {
		return;
	}
	samplecnt_t const len = src->readable_length_samples ();
	samplepos_t const a   = std::max<samplepos_t> (0, pos);
	samplepos_t const b   = std::min<samplepos_t> (len, pos + cnt);
	if (b > a) {
		src->read (dst + (a - pos), a, b - a);
	}
}

/* ------------------------------------------------------------- stretching */

/** gains of a crossfade that keeps the level, with signals that are alike to
 * a degree of `rho` */
static void
fade_gains (double t, double rho, float& out, float& in)
{
	double const a = 1 - t;
	double const n = 1 / sqrt (a * a + t * t + 2 * a * t * std::max (0.0, std::min (1.0, rho)));
	out            = a * n;
	in             = t * n;
}

/** how alike a[] and b[] are */
static double
likeness (Planar const& a, samplepos_t pa, Planar const& b, samplepos_t pb, samplecnt_t n)
{
	double ab = 0, aa = 0, bb = 0;
	for (size_t c = 0; c < a.size (); ++c) {
		float const* x = a[c].data () + pa;
		float const* y = b[c].data () + pb;
		for (samplecnt_t i = 0; i < n; ++i) {
			ab += x[i] * y[i];
			aa += x[i] * x[i];
			bb += y[i] * y[i];
		}
	}
	return aa > 1e-12 && bb > 1e-12 ? ab / sqrt (aa * bb) : 1;
}

/** Stretch what is between two markers. The attack after the first marker, and
 * the last moments before the second one, are the original, sample by sample. */
static bool
stretch_piece (Spec const& spec, vector<shared_ptr<AudioSource> > const& in, size_t k, float rate, Planar& out, std::atomic<bool> const& stop)
{
	using RubberBand::RubberBandStretcher;

	samplepos_t const s0  = spec.map[k].s;
	samplecnt_t const ds  = spec.map[k + 1].s - s0;
	samplecnt_t const dw  = spec.map[k + 1].w - spec.map[k].w;
	samplecnt_t const m   = std::min (ds, dw);
	size_t const      nch = in.size ();

	samplecnt_t const hold = std::min<samplecnt_t> (.012 * rate, m / 4); /* original */
	samplecnt_t const fade = std::min<samplecnt_t> (.006 * rate, m / 8); /* to the stretched sound */
	samplecnt_t const tail = std::min<samplecnt_t> (.025 * rate, m / 4); /* in here, back */
	samplecnt_t const back = std::max<samplecnt_t> (1, std::min<samplecnt_t> (.008 * rate, tail / 2));
	samplecnt_t const pre  = 4096;                                       /* for the stretcher to get going */
	samplecnt_t const post = 8192;                                       /* and to come to an end */

	Planar orig (nch, vector<float> (pre + ds));
	for (size_t c = 0; c < nch; ++c) {
		read_or_silence (in[c], orig[c].data (), s0 - pre + spec.inputs[c].offset, pre + ds);
	}
	/* What the stretcher hears does not go on with what comes next, whose attack
	 * would be heard before its time, but with the same sound, backwards. Nor
	 * with the last moment, where it may have begun: that is not used anyway. */
	samplecnt_t const guard = std::min<samplecnt_t> (.003 * rate, tail / 4);
	samplecnt_t const body  = ds - guard;
	Planar            feed (orig);
	for (size_t c = 0; c < nch; ++c) {
		feed[c].resize (pre + ds + post);
		for (samplecnt_t i = 0; i < guard + post; ++i) {
			samplecnt_t const b    = i % (2 * body);
			feed[c][pre + body + i] = orig[c][pre + (b < body ? body - 1 - b : b - body)];
		}
	}

	size_t const        ilen  = pre + ds + post;
	size_t const        olen  = pre + dw + post;
	size_t const        block = 4096;
	int const           opts  = RubberBandStretcher::OptionProcessOffline | RubberBandStretcher::OptionEngineFiner | RubberBandStretcher::OptionThreadingNever
	                       | RubberBandStretcher::OptionChannelsTogether;
	RubberBandStretcher rb ((size_t)rate, nch, opts, olen / (double)ilen, 1.0);
	rb.setExpectedInputDuration (ilen);
	rb.setMaxProcessSize (block);
	/* as it is until the crossfade is over */
	std::map<size_t, size_t> keys;
	keys[pre]               = pre;
	keys[pre + hold + fade] = pre + hold + fade;
	keys[pre + ds]          = pre + dw;
	rb.setKeyFrameMap (keys);

	Planar               got (nch);
	vector<float const*> ip (nch);
	vector<float*>       op (nch);
	Planar               tmp (nch, vector<float> (block));
	for (int pass = 0; pass < 2; ++pass) {
		for (size_t pos = 0; pos < ilen; pos += block) {
			size_t const n    = std::min (block, ilen - pos);
			bool const   last = pos + n >= ilen;
			for (size_t c = 0; c < nch; ++c) {
				ip[c] = feed[c].data () + pos;
			}
			if (stop) {
				return false;
			}
			if (pass == 0) {
				rb.study (ip.data (), n, last);
				continue;
			}
			rb.process (ip.data (), n, last);
			int avail;
			while ((avail = rb.available ()) > 0) {
				size_t const r = std::min<size_t> (avail, block);
				for (size_t c = 0; c < nch; ++c) {
					op[c] = tmp[c].data ();
				}
				size_t const g = rb.retrieve (op.data (), r);
				for (size_t c = 0; c < nch; ++c) {
					got[c].insert (got[c].end (), tmp[c].begin (), tmp[c].begin () + g);
				}
			}
		}
	}

	out.assign (nch, vector<float> (dw));
	for (size_t c = 0; c < nch; ++c) {
		got[c].resize (olen, 0.f);
		std::copy (got[c].begin () + pre, got[c].begin () + pre + dw, out[c].begin ());
	}

	/* the attack */
	{
		double const rho = fade > 0 ? likeness (orig, pre + hold, got, pre + hold, fade) : 1;
		for (samplecnt_t i = 0; i < hold + fade; ++i) {
			float a = 1, b = 0;
			if (i >= hold) {
				fade_gains ((i - hold + .5) / fade, rho, a, b);
			}
			for (size_t c = 0; c < nch; ++c) {
				out[c][i] = a * orig[c][pre + i] + b * out[c][i];
			}
		}
	}
	/* the end: change over where both are most alike */
	{
		samplecnt_t best = 0;
		double      rho  = -2;
		/* some 3 ms before the marker at the latest: the attack may begin a bit early */
		for (samplecnt_t p = 0; p + back + guard <= tail; p += 16) {
			double const l = likeness (got, pre + dw - tail + p, orig, pre + ds - tail + p, back);
			if (l > rho) {
				rho  = l;
				best = p;
			}
		}
		for (samplecnt_t i = best; i < tail; ++i) {
			float a = 0, b = 1;
			if (i < best + back) {
				fade_gains ((i - best + .5) / back, rho, a, b);
			}
			for (size_t c = 0; c < nch; ++c) {
				out[c][dw - tail + i] = a * out[c][dw - tail + i] + b * orig[c][pre + ds - tail + i];
			}
		}
	}
	return true;
}

bool
ArtesaWarpSource::render (Session& session, Spec const& spec, Progress const& progress, string& err)
{
	if (spec.map.size () < 2) {
		return true;
	}
	vector<shared_ptr<AudioSource> > in;
	for (auto const& i : spec.inputs) {
		in.push_back (std::dynamic_pointer_cast<AudioSource> (session.source_by_id (i.source)));
	}
	auto const first = std::find_if (in.begin (), in.end (), [] (auto const& x) { return (bool)x; });
	if (first == in.end ()) {
		err = _("The original audio is missing");
		return false;
	}
	float const  rate = (*first)->sample_rate ();
	string const dir  = cache_path (session);
	if (g_mkdir_with_parents (dir.c_str (), 0755) != 0) {
		err = string_compose (_("Cannot create %1 (%2)"), dir, g_strerror (errno));
		return false;
	}

	struct Todo {
		size_t k;
		string path;
	};
	vector<Todo>          todo;
	std::set<string>      seen;
	double                total = 0;
	for (size_t k = 0; k + 1 < spec.map.size (); ++k) {
		if (!stretched (spec.map, k)) {
			continue;
		}
		string const path = Glib::build_filename (dir, piece_name (spec, k, rate));
		if (seen.insert (path).second && !valid (path, spec.inputs.size (), spec.map[k + 1].w - spec.map[k].w)) {
			todo.push_back (Todo { k, path });
			total += spec.map[k + 1].s - spec.map[k].s;
		}
	}
	if (todo.empty ()) {
		return true;
	}

	std::atomic<size_t>  next (0);
	std::atomic<int64_t> done (0);
	std::atomic<bool>    stop (false);
	std::atomic<int>     running (0);
	std::mutex           err_lock;
	auto                 work = [&] () {
		while (!stop) {
			size_t const n = next++;
			if (n >= todo.size ()) {
				break;
			}
			size_t const k = todo[n].k;
			Planar       out;
			string       e;
			bool         ok = false;
			try {
				ok = stretch_piece (spec, in, k, rate, out, stop) && write_piece (todo[n].path, out, e);
			} catch (std::exception const& x) {
				e = x.what ();
			}
			if (!ok) {
				std::lock_guard<std::mutex> lm (err_lock);
				if (err.empty ()) {
					err = e;
				}
				stop = true;
			}
			done += spec.map[k + 1].s - spec.map[k].s;
		}
		--running;
	};
	/* leave one CPU to the audio */
	size_t const        n = std::min<size_t> (todo.size (), std::max (1, (int)std::thread::hardware_concurrency () - 1));
	vector<std::thread> threads;
	running = n;
	for (size_t i = 0; i < n; ++i) {
		threads.push_back (std::thread (work));
	}
	bool cancelled = false;
	while (running > 0) {
		if (!cancelled && progress && !progress (done / total)) {
			cancelled = true;
			stop      = true;
		}
		std::this_thread::sleep_for (std::chrono::milliseconds (5));
	}
	for (auto& t : threads) {
		t.join ();
	}
	if (cancelled) {
		err = "cancelled";
	}
	return !stop;
}

int64_t
ArtesaWarpSource::cleanup (Session& s, std::set<shared_ptr<Source> > const& used)
{
	std::set<string> needed;
	for (auto const& u : used) {
		if (shared_ptr<ArtesaWarpSource> w = std::dynamic_pointer_cast<ArtesaWarpSource> (u)) {
			for (auto const& p : w->_pieces) {
				needed.insert (Glib::path_get_basename (p->path));
			}
		}
	}
	int64_t        n = 0;
	vector<string> files;
	string const   dir = cache_path (s);
	if (!Glib::file_test (dir, Glib::FILE_TEST_IS_DIR)) {
		return 0;
	}
	try {
		Glib::Dir d (dir);
		for (auto const& f : d) {
			if (f.size () > 6 && f.substr (f.size () - 6) == suffix && !needed.count (f)) {
				files.push_back (f);
			}
		}
	} catch (...) {
	}
	for (auto const& f : files) {
		string const path = Glib::build_filename (dir, f);
		GStatBuf     st;
		if (g_stat (path.c_str (), &st) == 0 && g_unlink (path.c_str ()) == 0) {
			n += st.st_size;
		}
	}
	return n;
}

/* ------------------------------------------------------------- the source */

static std::atomic<uint64_t> generations (0);

ArtesaWarpSource::ArtesaWarpSource (Session& s, string const& name, shared_ptr<Spec const> spec, uint32_t self, uint64_t generation)
	: Source (s, DataType::AUDIO, name)
	, AudioSource (s, name)
	, _spec (spec)
	, _self (self)
	, _generation (generation)
{
	init ();
}

ArtesaWarpSource::ArtesaWarpSource (Session& s, XMLNode const& node)
	: Source (s, node)
	, AudioSource (s, node)
	, _self (0)
	, _generation (0)
{
	if (set_state (node, Stateful::loading_state_version)) {
		throw failed_constructor ();
	}
}

ArtesaWarpSource::~ArtesaWarpSource ()
{
	for (auto const& o : _originals) {
		if (o) {
			o->dec_use_count ();
		}
	}
}

void
ArtesaWarpSource::init ()
{
	_flags = Flag (_flags & ~(Writable | CanRename | Removable | RemovableIfEmpty | RemoveAtDestroy));
	resolve ();

	string const      dir  = cache_path (_session);
	ArtesaWarpMap const& m = _spec->map;
	_pieces.clear ();
	for (size_t i = 0; i + 1 < m.size (); ++i) {
		std::unique_ptr<Piece> p (new Piece);
		if (stretched (m, i)) {
			p->path  = Glib::build_filename (dir, piece_name (*_spec, i, sample_rate ()));
			p->ready = valid (p->path, _spec->inputs.size (), m[i + 1].w - m[i].w);
		}
		_pieces.push_back (std::move (p));
	}
	if (shared_ptr<AudioSource> o = original ()) {
		samplecnt_t const moved = m.empty () ? 0 : m.back ().w - m.back ().s;
		_length                 = timecnt_t::from_samples (std::max<samplecnt_t> (1, o->readable_length_samples () + moved));
	}
}

void
ArtesaWarpSource::resolve () const
{
	PBD::Mutex::Lock lm (_original_lock);
	_originals.resize (_spec->inputs.size ());
	for (size_t i = 0; i < _originals.size (); ++i) {
		if (!_originals[i]) {
			_originals[i] = std::dynamic_pointer_cast<AudioSource> (_session.source_by_id (_spec->inputs[i].source));
			if (_originals[i]) {
				_originals[i]->inc_use_count ();
			}
		}
	}
}

shared_ptr<AudioSource>
ArtesaWarpSource::original () const
{
	PBD::Mutex::Lock lm (_original_lock);
	return _originals[_self];
}

vector<shared_ptr<AudioSource> >
ArtesaWarpSource::originals () const
{
	/* the session may be locked: no looking up here */
	PBD::Mutex::Lock                 lm (_original_lock);
	vector<shared_ptr<AudioSource> > v;
	for (auto const& o : _originals) {
		if (o) {
			v.push_back (o);
		}
	}
	return v;
}

ArtesaWarpMap
ArtesaWarpSource::map () const
{
	ArtesaWarpMap     m   = _spec->map;
	samplecnt_t const off = _spec->inputs[_self].offset;
	for (auto& p : m) {
		p.s += off;
		p.w += off;
	}
	return m;
}

float
ArtesaWarpSource::sample_rate () const
{
	shared_ptr<AudioSource> o = original ();
	return o ? o->sample_rate () : _session.nominal_sample_rate ();
}

bool
ArtesaWarpSource::complete () const
{
	return std::all_of (_pieces.begin (), _pieces.end (), [] (auto const& p) { return p->path.empty () || p->ready; });
}

void
ArtesaWarpSource::now_complete ()
{
	for (size_t i = 0; i < _pieces.size (); ++i) {
		if (!_pieces[i]->path.empty ()) {
			_pieces[i]->ready = valid (_pieces[i]->path, _spec->inputs.size (), _spec->map[i + 1].w - _spec->map[i].w);
		}
	}
}

bool
ArtesaWarpSource::keep (std::set<shared_ptr<Source> > const& used) const
{
	return _generation + 25 > generations || std::any_of (used.begin (), used.end (), [this] (auto const& s) { return s.get () == this; });
}

void
ArtesaWarpSource::read_original (Sample* dst, samplepos_t s, samplecnt_t cnt) const
{
	read_or_silence (original (), dst, s, cnt);
}

samplecnt_t
ArtesaWarpSource::read_unlocked (Sample* dst, samplepos_t start, samplecnt_t cnt) const
{
	ArtesaWarpMap const& m   = _spec->map;
	samplecnt_t const    off = _spec->inputs[_self].offset;
	samplepos_t          pos = start - off; /* in the time of the map */
	samplepos_t const    end = pos + cnt;

	/* the marker before */
	size_t i = std::upper_bound (m.begin (), m.end (), pos, [] (samplepos_t p, ArtesaWarpPoint const& x) { return p < x.w; }) - m.begin ();

	while (pos < end) {
		samplepos_t const to = i < m.size () ? std::min (end, m[i].w) : end;
		samplecnt_t const n  = to - pos;
		if (i == 0 || i == m.size () || _pieces[i - 1]->path.empty ()) {
			samplecnt_t const moved = m.empty () ? 0 : (i == 0 ? m[0].w - m[0].s : m[i - 1].w - m[i - 1].s);
			read_original (dst, pos - moved + off, n);
		} else {
			Piece const&      p    = *_pieces[i - 1];
			samplecnt_t const len  = m[i].w - m[i - 1].w;
			samplepos_t const at   = pos - m[i - 1].w;
			bool              done = false;
			if (p.ready) {
				int const fd = g_open (p.path.c_str (), O_RDONLY, 0);
				if (fd >= 0) {
					size_t const want = n * sizeof (float);
					done              = pread (fd, dst, want, sizeof (Header) + (off_t)(_self * len + at) * sizeof (float)) == (ssize_t)want;
					::close (fd);
				}
			}
			if (!done) {
				/* not made yet: better the wrong pitch than nothing */
				double const          r  = (m[i].s - m[i - 1].s) / (double)len;
				samplepos_t const     s  = m[i - 1].s + (samplepos_t)(at * r);
				samplecnt_t const     ns = (samplecnt_t)(n * r) + 2;
				std::vector<Sample>   x (ns);
				read_original (x.data (), s + off, ns);
				for (samplecnt_t j = 0; j < n; ++j) {
					double const      q = j * r;
					samplecnt_t const a = std::min<samplecnt_t> ((samplecnt_t)q, ns - 2);
					dst[j]              = x[a] + (q - a) * (x[a + 1] - x[a]);
				}
			}
		}
		dst += n;
		pos = to;
		++i;
	}
	return cnt;
}

string
ArtesaWarpSource::construct_peak_filepath (string const&, const bool, const bool) const
{
	return Glib::build_filename (_session.session_directory ().peak_path (), "warp-" + id ().to_s () + ARDOUR::peakfile_suffix);
}

int
ArtesaWarpSource::setup_peakfile ()
{
	if (!complete ()) {
		return 0; /* when it is */
	}
	return initialize_peakfile (string ());
}

XMLNode&
ArtesaWarpSource::get_state () const
{
	XMLNode&           node (AudioSource::get_state ());
	std::ostringstream m, in;
	samplepos_t        s = 0, w = 0;
	for (auto const& p : _spec->map) {
		/* differences, they are short */
		m << (s || w || m.tellp () > 0 ? " " : "") << p.s - s << ':' << p.w - p.s - w;
		s = p.s;
		w = p.w - p.s;
	}
	for (auto const& i : _spec->inputs) {
		in << (in.tellp () > 0 ? " " : "") << i.source.to_s () << ':' << i.offset;
	}
	node.set_property (X_("warp-map"), m.str ());
	node.set_property (X_("warp-inputs"), in.str ());
	node.set_property (X_("warp-self"), _self);
	node.set_property (X_("warp-length"), _length.samples ());
	return node;
}

int
ArtesaWarpSource::set_state (const XMLNode& node, int version)
{
	if (Source::set_state (node, version) || AudioSource::set_state (node, version)) {
		return -1;
	}
	shared_ptr<Spec> spec (new Spec);
	string           m, in;
	int64_t          len  = 0;
	if (!node.get_property (X_("warp-map"), m) || !node.get_property (X_("warp-inputs"), in) || !node.get_property (X_("warp-self"), _self)) {
		return -1;
	}

	std::istringstream im (m), ii (in);
	int64_t            a, b, s = 0, w = 0;
	char               c;
	while (im >> a >> c >> b) {
		s += a;
		w += b;
		if (!spec->map.empty () && (s <= spec->map.back ().s || s + w <= spec->map.back ().w)) {
			return -1;
		}
		spec->map.push_back (ArtesaWarpPoint { s, s + w });
	}
	string word;
	while (ii >> word) {
		size_t const x = word.find (':');
		if (x == string::npos) {
			return -1;
		}
		spec->inputs.push_back (Spec::Input { PBD::ID (word.substr (0, x)), (samplecnt_t)strtoll (word.c_str () + x + 1, 0, 10) });
	}
	if (_self >= spec->inputs.size ()) {
		return -1;
	}
	_spec = spec;
	if (node.get_property (X_("warp-length"), len)) {
		_length = timecnt_t::from_samples (len);
	}
	init ();
	return 0;
}

/* ---------------------------------------------------------------- regions */

shared_ptr<ArtesaWarpSource>
ArtesaWarp::source (shared_ptr<Region const> r)
{
	return r && !r->sources ().empty () ? std::dynamic_pointer_cast<ArtesaWarpSource> (r->source (0)) : shared_ptr<ArtesaWarpSource> ();
}

ArtesaWarpMap
ArtesaWarp::markers (shared_ptr<Region const> r)
{
	shared_ptr<ArtesaWarpSource> s = source (r);
	return s ? s->map () : ArtesaWarpMap ();
}

template<samplepos_t ArtesaWarpPoint::*A, samplepos_t ArtesaWarpPoint::*B>
static double
convert (ArtesaWarpMap const& m, double x)
{
	if (m.empty ()) {
		return x;
	}
	size_t const i = std::upper_bound (m.begin (), m.end (), x, [] (double v, ArtesaWarpPoint const& p) { return v < p.*A; }) - m.begin ();
	if (i == 0) {
		return x - m[0].*A + m[0].*B;
	}
	ArtesaWarpPoint const& p = m[i - 1];
	if (i == m.size ()) {
		return x - p.*A + p.*B;
	}
	return p.*B + (x - p.*A) * (m[i].*B - p.*B) / (double)(m[i].*A - p.*A);
}

double
ArtesaWarp::to_warped (ArtesaWarpMap const& m, double s)
{
	return convert<&ArtesaWarpPoint::s, &ArtesaWarpPoint::w> (m, s);
}

double
ArtesaWarp::to_original (ArtesaWarpMap const& m, double w)
{
	return convert<&ArtesaWarpPoint::w, &ArtesaWarpPoint::s> (m, w);
}

ArtesaWarpMap
ArtesaWarp::sane (ArtesaWarpMap in, float rate)
{
	std::stable_sort (in.begin (), in.end (), [] (auto const& a, auto const& b) { return a.s < b.s; });
	samplecnt_t const least = .01 * rate;
	ArtesaWarpMap     out;
	for (auto const& p : in) {
		if (!out.empty ()) {
			samplecnt_t const ds = p.s - out.back ().s, dw = p.w - out.back ().w;
			if (ds < least || dw < least || dw > 8 * ds || ds > 8 * dw) {
				continue;
			}
		}
		out.push_back (p);
	}
	return out;
}

/** what channel `c` of `r` was made of */
static PBD::ID
original_of (shared_ptr<AudioRegion> r, uint32_t c)
{
	shared_ptr<Source> s = r->source (c);
	if (shared_ptr<ArtesaWarpSource> w = std::dynamic_pointer_cast<ArtesaWarpSource> (s)) {
		return w->spec ().inputs[w->self ()].source;
	}
	return s->id ();
}

/** which input of `s` channel `c` of regions[i] is; the first one of the first region is `base` samples off */
static int
find_input (Spec const& s, vector<shared_ptr<AudioRegion> > const& regions, size_t i, uint32_t c, samplecnt_t base)
{
	PBD::ID const     id  = original_of (regions[i], c);
	samplecnt_t const off = regions[i]->start_sample () - regions[0]->start_sample () + base;
	for (size_t n = 0; n < s.inputs.size (); ++n) {
		if (s.inputs[n].source == id && s.inputs[n].offset == off) {
			return n;
		}
	}
	return -1;
}

Spec
ArtesaWarp::spec (vector<shared_ptr<AudioRegion> > const& regions, ArtesaWarpMap const& m)
{
	Spec s;
	s.map = m;

	/* A part of what has been warped together before (one track was split, say)
	 * still listens to the rest: it stays in phase with it, and what does not
	 * change is in the cache. */
	if (shared_ptr<ArtesaWarpSource> w = source (regions[0])) {
		s.inputs               = w->spec ().inputs;
		samplecnt_t const base = s.inputs[w->self ()].offset;
		bool              all  = true;
		for (size_t i = 0; i < regions.size (); ++i) {
			for (uint32_t c = 0; c < regions[i]->n_channels (); ++c) {
				all = all && find_input (s, regions, i, c, base) >= 0;
			}
		}
		if (all) {
			for (auto& p : s.map) {
				p.s -= base;
				p.w -= base;
			}
			return s;
		}
		s.inputs.clear ();
	}

	for (auto const& r : regions) {
		for (uint32_t c = 0; c < r->n_channels (); ++c) {
			s.inputs.push_back (Spec::Input { original_of (r, c), r->start_sample () - regions[0]->start_sample () });
		}
	}
	return s;
}

vector<shared_ptr<Region> >
ArtesaWarp::make (vector<shared_ptr<AudioRegion> > const& regions, Spec const& s)
{
	vector<shared_ptr<Region> > v;
	shared_ptr<Spec const>      spec (new Spec (s));
	uint64_t const              generation = ++generations;
	samplecnt_t                 base       = 0;

	if (shared_ptr<ArtesaWarpSource> w = source (regions[0])) {
		samplecnt_t const b = w->spec ().inputs[w->self ()].offset;
		if (find_input (s, regions, 0, 0, b) >= 0) {
			base = b;
		}
	}
	for (size_t i = 0; i < regions.size (); ++i) {
		shared_ptr<AudioRegion> r = regions[i];
		SourceList              srcs;
		for (uint32_t c = 0; c < r->n_channels (); ++c) {
			int const          n = find_input (s, regions, i, c, base);
			shared_ptr<Source> o = n < 0 ? shared_ptr<Source> () : r->session ().source_by_id (s.inputs[n].source);
			if (!o) {
				return vector<shared_ptr<Region> > ();
			}
			srcs.push_back (s.map.empty () ? o : SourceFactory::createWarp (r->session (), o->name (), spec, n, generation));
		}
		PBD::PropertyList p;
		p.add (Properties::whole_file, false);
		p.add (Properties::name, r->name ());
		shared_ptr<Region> x = RegionFactory::create (r, srcs, p);
		/* so that the other time tools start from this sound */
		x->set_ancestral_data (timepos_t (samplepos_t (0)), x->length (), 1, 1);
		v.push_back (x);
	}
	return v;
}

/* ---------------------------------------------------------------- attacks */

namespace {

/** for the detector */
struct Memory : public AudioReadable {
	Memory (Planar const& d) : data (d) {}
	samplecnt_t read (Sample* dst, samplepos_t pos, samplecnt_t cnt, int channel) const
	{
		samplecnt_t const n = std::max<samplecnt_t> (0, std::min<samplecnt_t> (cnt, data[channel].size () - pos));
		std::copy (data[channel].begin () + pos, data[channel].begin () + pos + n, dst);
		return n;
	}
	samplecnt_t   readable_length_samples () const { return data[0].size (); }
	uint32_t      n_channels () const { return data.size (); }
	Planar const& data;
};

} // namespace

vector<samplepos_t>
ArtesaWarp::find_attacks (Planar const& in, float sr, float threshold, float sensitivity)
{
	if (in.empty () || in[0].size () < 1024) {
		return vector<samplepos_t> ();
	}
	samplecnt_t const len = in[0].size ();
	uint32_t const    nch = in.size ();
	Memory            readable (in);

	/* transients */
	AnalysisFeatureList trans;
	try {
		TransientDetector td (sr);
		for (uint32_t c = 0; c < nch; ++c) {
			AnalysisFeatureList these;
			td.reset ();
			td.set_threshold (threshold > -80.f ? powf (10.f, threshold * 0.05f) : 0.f);
			td.set_sensitivity (4, sensitivity);
			if (td.run ("", &readable, c, these) == 0) {
				td.update_positions (&readable, c, these);
				trans.insert (trans.end (), these.begin (), these.end ());
			}
		}
	} catch (...) {
		/* no vamp plugins: go on with the other one */
	}
	/* and an energy detector of our own: the onset plugin can miss soft
	 * or low attacks (a kick's sine, for example). Peak envelope in short
	 * frames; an onset is a jump over the recent average. */
	{
		samplecnt_t const F     = 128;
		float const       floor = threshold > -80.f ? powf (10.f, threshold * 0.05f) : 0.f;
		float const       ratio = 1.5f + 3.f * (100.f - sensitivity) / 100.f;
		vector<float> env;
		for (samplecnt_t i = 0; i + F <= len; i += F) {
			float m = 0;
			for (samplecnt_t j = i; j < i + F; ++j) {
				for (uint32_t c = 0; c < nch; ++c) {
					m = std::max (m, fabsf (in[c][j]));
				}
			}
			env.push_back (m);
		}
		samplepos_t last = -(samplepos_t)sr;
		for (size_t i = 1; i < env.size (); ++i) {
			size_t const a    = i >= 8 ? i - 8 : 0;
			float        prev = 0;
			for (size_t j = a; j < i; ++j) {
				prev += env[j];
			}
			prev /= (float)(i - a);
			samplepos_t const pos = (samplepos_t)i * F;
			if (env[i] > floor && env[i] > ratio * prev + 1e-4f && pos - last > (samplepos_t)(0.03 * sr)) {
				trans.push_back (pos);
				last = pos;
			}
		}
		trans.sort ();
	}

	TransientDetector::cleanup_transients (trans, sr, 30.f);

	/* the detectors work in frames (hundreds of samples): find each attack
	 * in the waveform itself, the first point that reaches 30% of the hit's
	 * peak with a clearly quieter stretch 2..4 ms before it (so a previous
	 * hit's tail does not count) */
	{
		samplecnt_t const win  = (samplecnt_t)(0.012 * sr);
		samplecnt_t const look = (samplecnt_t)(0.002 * sr);
		auto amp = [&] (samplepos_t i) {
			float v = 0;
			for (uint32_t c = 0; c < nch; ++c) {
				v = std::max (v, fabsf (in[c][i]));
			}
			return v;
		};
		AnalysisFeatureList confirmed;
		for (auto t : trans) {
			samplepos_t const a = std::max<samplepos_t> (2 * look, t - win);
			samplepos_t const b = std::min<samplepos_t> (len, t + win);
			float             peak = 0;
			for (samplepos_t i = a; i < b; ++i) {
				peak = std::max (peak, amp (i));
			}
			if (peak <= 0) {
				continue;
			}
			for (samplepos_t i = a; i < b; ++i) {
				if (amp (i) < 0.3f * peak) {
					continue;
				}
				/* 2..4 ms before: a low note takes a while to rise */
				float before = 0;
				for (samplepos_t j = i - 2 * look; j < i - look; ++j) {
					before = std::max (before, amp (j));
				}
				if (before < 0.21f * peak) {
					/* only attacks found in the waveform count: a detector
					 * can report a hit late, closer to a grid line */
					/* and where it begins: up to 3 ms before */
					samplecnt_t const q     = std::max<samplecnt_t> (1, sr / 4000);
					float const       quiet = std::max (.04f * peak, 1.5f * before);
					samplepos_t       o     = i;
					for (samplepos_t j = i - 1; j > i - look * 3 / 2 && j > i - 2 * look && j >= 0; --j) {
						if (amp (j) > quiet) {
							o = j;
						} else if (o - j > q) {
							break;
						}
					}
					confirmed.push_back (o);
					break;
				}
			}
		}
		trans = confirmed;
		trans.sort ();
		trans.unique ();
	}
	return vector<samplepos_t> (trans.begin (), trans.end ());
}
