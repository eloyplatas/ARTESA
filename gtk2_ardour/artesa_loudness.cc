/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#include <algorithm>
#include <cmath>
#include <cstring>
#include <map>
#include <random>
#include <set>
#include <thread>

#include <glib.h>
#include <glib/gstdio.h>
#include <glibmm/fileutils.h>
#include <glibmm/main.h>
#include <glibmm/miscutils.h>

#include <sndfile.h>

#include <ytkmm/filechooserdialog.h>
#include <ytkmm/main.h>
#include <ytkmm/scrolledwindow.h>
#include <ytkmm/separator.h>
#include <ytkmm/stock.h>

#include "pbd/compose.h"
#include "pbd/stateful_diff_command.h"

#include "temporal/tempo.h"

#include "ardour/audioplaylist.h"
#include "ardour/audioregion.h"
#include "ardour/dB.h"
#include "ardour/gain_control.h"
#include "ardour/lufs_meter.h"
#include "ardour/session.h"
#include "ardour/track.h"

#include "ardour_message.h"
#include "ardour_ui.h"
#include "artesa_loudness.h"
#include "artesa_remote.h"
#include "audio_region_view.h"
#include "public_editor.h"
#include "route_time_axis.h"
#include "selection.h"

#include "pbd/i18n.h"

using namespace ARDOUR;
using std::shared_ptr;
using std::string;
using std::vector;

namespace ArtesaLoudness {

namespace {

const uint32_t max_channels = 5;

/** Integrated loudness by ITU-R BS.1770-4, gated over all the blocks (the
 * session's meters use a histogram and count the first, incomplete ones,
 * which matters in short samples), and true peak. */
class Meter
{
public:
	Meter (double rate, uint32_t channels)
		: _tp (rate, channels)
		, _n (channels)
		, _hop (std::max (1l, lrint (rate / 10)))
		, _pos (0)
		, _sum (0)
		, _total (0)
		, _count (0)
		, _z (channels, vector<double> (4, 0.))
	{
		double const G = 3.999843853973347, Q = 0.7071752369554196, f = 1681.974450955533;
		double const K = tan (M_PI * f / rate), Vh = pow (10., G / 20.), Vb = pow (Vh, 0.4996667741545416);
		double const a0 = 1 + K / Q + K * K;
		double const c0[] = { (Vh + Vb * K / Q + K * K) / a0, 2 * (K * K - Vh) / a0, (Vh - Vb * K / Q + K * K) / a0, 2 * (K * K - 1) / a0, (1 - K / Q + K * K) / a0 };
		double const q = 0.5003270373238773, h = tan (M_PI * 38.13547087602444 / rate), b0 = 1 + h / q + h * h;
		double const c1[] = { 1, -2, 1, 2 * (h * h - 1) / b0, (1 - h / q + h * h) / b0 };
		std::copy (c0, c0 + 5, _c[0]);
		std::copy (c1, c1 + 5, _c[1]);
	}

	void run (float const** data, uint32_t n)
	{
		_tp.run (data, n);
		for (uint32_t i = 0; i < n; ++i) {
			for (uint32_t c = 0; c < _n; ++c) {
				double x = data[c][i];
				for (int s = 0; s < 2; ++s) {
					double const* k = _c[s];
					double*       z = _z[c].data () + 2 * s;
					double const  y = k[0] * x + z[0];
					z[0]            = k[1] * x - k[3] * y + z[1];
					z[1]            = k[2] * x - k[4] * y;
					x               = y;
				}
				_sum += (c > 2 ? 1.41 : 1.0) * x * x;
			}
			++_count;
			if (++_pos == _hop) {
				_hops.push_back (_sum / _hop);
				_total += _sum;
				_sum = 0;
				_pos = 0;
			}
		}
	}

	bool   too_short () const { return _hops.size () < 4; }
	double dbtp () const { return _tp.max_dbtp () <= -199 ? -200 : _tp.max_dbtp (); }
	double lufs () const
	{
		if (_count == 0) {
			return -200;
		}
		if (too_short ()) {
			/* less than one block: all there is */
			return level ((_total + _sum) / _count);
		}
		vector<double> blocks;
		for (size_t i = 3; i < _hops.size (); ++i) {
			double const p = (_hops[i] + _hops[i - 1] + _hops[i - 2] + _hops[i - 3]) / 4;
			if (level (p) > -70) {
				blocks.push_back (p);
			}
		}
		if (blocks.empty ()) {
			return -200;
		}
		double sum = 0;
		for (double p : blocks) {
			sum += p;
		}
		double const gate = sum / blocks.size () / 10; /* -10 LU */
		double       s    = 0;
		size_t       n    = 0;
		for (double p : blocks) {
			if (p > gate) {
				s += p;
				++n;
			}
		}
		return level (s / n);
	}

private:
	static double level (double p) { return p > 1e-20 ? -0.691 + 10 * log10 (p) : -200; }

	LUFSMeter               _tp;
	uint32_t                _n;
	long                    _hop, _pos;
	double                  _sum, _total;
	uint64_t                _count;
	double                  _c[2][5];
	vector<vector<double> > _z;
	vector<double>          _hops;
};

void
finish (Item& i, Meter const& m)
{
	i.lufs     = m.lufs ();
	i.dbtp     = m.dbtp ();
	i.measured = true;
	if (i.silent ()) {
		i.note = _("silence");
	} else if (m.too_short ()) {
		i.note = _("shorter than 0.4 s: approximate");
	}
}

/** `read` puts `n` samples from `at` of a channel into a cleared buffer */
bool
measure_stream (Item& i, double rate, uint32_t channels, samplecnt_t length,
                std::function<void (float*, samplecnt_t at, samplecnt_t n, uint32_t chn)> const& read, std::function<bool (double)> const& progress)
{
	if (channels == 0 || channels > max_channels) {
		i.error = string_compose (_("cannot measure %1 channels"), channels);
		return true;
	}
	samplecnt_t const       chunk = 8192;
	vector<vector<float> >  buf (channels, vector<float> (chunk));
	vector<float const*>    ptr (channels);
	Meter                   m (rate, channels);
	for (samplecnt_t at = 0; at < length; at += chunk) {
		samplecnt_t const n = std::min (chunk, length - at);
		for (uint32_t c = 0; c < channels; ++c) {
			std::fill (buf[c].begin (), buf[c].end (), 0.f);
			read (buf[c].data (), at, n, c);
			ptr[c] = buf[c].data ();
		}
		m.run (ptr.data (), n);
		if (progress && !progress (at / (double)length)) {
			return false;
		}
	}
	finish (i, m);
	return true;
}

bool
measure_file (Item& i, std::function<bool (double)> const& progress)
{
	SF_INFO info;
	memset (&info, 0, sizeof (info));
	SNDFILE* sf = sf_open (i.path.c_str (), SFM_READ, &info);
	if (!sf) {
		i.error = sf_strerror (0);
		return true;
	}
	if (info.channels < 1 || info.channels > (int)max_channels) {
		i.error = string_compose (_("cannot measure %1 channels"), info.channels);
		sf_close (sf);
		return true;
	}
	sf_count_t const       chunk = 8192;
	vector<float>          in (chunk * info.channels);
	vector<vector<float> > buf (info.channels, vector<float> (chunk));
	vector<float const*>   ptr (info.channels);
	Meter                  m (info.samplerate, info.channels);
	sf_count_t             at = 0, n;
	while ((n = sf_readf_float (sf, in.data (), chunk)) > 0) {
		for (int c = 0; c < info.channels; ++c) {
			for (sf_count_t k = 0; k < n; ++k) {
				buf[c][k] = in[k * info.channels + c];
			}
			ptr[c] = buf[c].data ();
		}
		m.run (ptr.data (), n);
		at += n;
		if (progress && !progress (info.frames > 0 ? at / (double)info.frames : 0)) {
			sf_close (sf);
			return false;
		}
	}
	sf_close (sf);
	finish (i, m);
	return true;
}

double
trim_db (shared_ptr<Route> r)
{
	shared_ptr<GainControl> t = r->trim_control ();
	return t ? accurate_coefficient_to_dB (t->get_value ()) : 0;
}

/** Write `i.path` with its gain to a new file. */
bool
write_file (Item& i, Options const& o, std::function<bool (double)> const& progress)
{
	SF_INFO info;
	memset (&info, 0, sizeof (info));
	SNDFILE* in = sf_open (i.path.c_str (), SFM_READ, &info);
	if (!in) {
		i.result = sf_strerror (0);
		return false;
	}

	SF_INFO oi     = info;
	string  base   = Glib::path_get_basename (i.path);
	string  ext;
	size_t const dot = base.rfind ('.');
	if (dot != string::npos && dot > 0) {
		ext  = base.substr (dot);
		base = base.substr (0, dot);
	}
	int const major = info.format & SF_FORMAT_TYPEMASK;
	int const sub   = info.format & SF_FORMAT_SUBMASK;
	bool const pcm  = sub == SF_FORMAT_PCM_S8 || sub == SF_FORMAT_PCM_U8 || sub == SF_FORMAT_PCM_16 || sub == SF_FORMAT_PCM_24 || sub == SF_FORMAT_PCM_32;
	if ((!pcm && sub != SF_FORMAT_FLOAT && sub != SF_FORMAT_DOUBLE) || major == SF_FORMAT_RAW) {
		/* lossy and rare ones: do not encode again */
		oi.format = SF_FORMAT_WAV | SF_FORMAT_PCM_24;
		ext       = ".wav";
	}
	oi.frames = 0;
	oi.seekable = 0;
	oi.sections = 0;

	string const folder = o.folder.empty () ? Glib::path_get_dirname (i.path) : o.folder;
	string const suffix = o.suffix.empty () ? string (_(" (matched)")) : o.suffix;
	g_mkdir_with_parents (folder.c_str (), 0755);
	string path = Glib::build_filename (folder, base + suffix + ext);
	for (int n = 2; Glib::file_test (path, Glib::FILE_TEST_EXISTS); ++n) {
		path = Glib::build_filename (folder, base + suffix + "-" + std::to_string (n) + ext);
	}
	SNDFILE* out = sf_open (path.c_str (), SFM_WRITE, &oi);
	if (!out) {
		i.result = sf_strerror (0);
		sf_close (in);
		return false;
	}
	sf_command (out, SFC_SET_CLIPPING, 0, SF_TRUE);

	/* what the file says about itself */
	for (int s = SF_STR_FIRST; s <= SF_STR_LAST; ++s) {
		if (char const* t = s == SF_STR_SOFTWARE ? 0 : sf_get_string (in, s)) {
			sf_set_string (out, s, t);
		}
	}
	SF_BROADCAST_INFO_VAR (2048) bext;
	memset (&bext, 0, sizeof (bext));
	if (sf_command (in, SFC_GET_BROADCAST_INFO, &bext, sizeof (bext)) == SF_TRUE) {
		sf_command (out, SFC_SET_BROADCAST_INFO, &bext, sizeof (bext));
	}
	SF_CUES cues;
	memset (&cues, 0, sizeof (cues));
	if (sf_command (in, SFC_GET_CUE, &cues, sizeof (cues)) == SF_TRUE) {
		sf_command (out, SFC_SET_CUE, &cues, sizeof (cues));
	}
	SF_INSTRUMENT inst;
	memset (&inst, 0, sizeof (inst));
	if (sf_command (in, SFC_GET_INSTRUMENT, &inst, sizeof (inst)) == SF_TRUE) {
		sf_command (out, SFC_SET_INSTRUMENT, &inst, sizeof (inst));
	}

	int const  osub   = oi.format & SF_FORMAT_SUBMASK;
	bool const same   = fabs (i.gain) < 1e-9;
	double const step = same ? 0 : osub == SF_FORMAT_PCM_16 ? 1. / 32768 : (osub == SF_FORMAT_PCM_S8 || osub == SF_FORMAT_PCM_U8) ? 1. / 128 : 0;
	double const gain = pow (10., i.gain / 20.);
	std::minstd_rand                       rng (1);
	std::uniform_real_distribution<double> rnd (-.5, .5);

	sf_count_t const chunk = 8192;
	vector<double>   buf (chunk * info.channels);
	sf_count_t       at = 0, n;
	bool             ok = true, go = true;
	while (ok && go && (n = sf_readf_double (in, buf.data (), chunk)) > 0) {
		for (sf_count_t k = 0; k < n * info.channels; ++k) {
			buf[k] *= gain;
			if (step > 0) {
				buf[k] += step * (rnd (rng) + rnd (rng)); /* TPDF dither */
			}
		}
		ok = sf_writef_double (out, buf.data (), n) == n;
		at += n;
		go = !progress || progress (info.frames > 0 ? at / (double)info.frames : 0);
	}
	if (!ok) {
		i.result = sf_strerror (out);
	}
	sf_close (in);
	if (sf_close (out) != 0 && ok) {
		ok       = false;
		i.result = _("the file could not be completed");
	}
	if (!ok || !go) {
		g_unlink (path.c_str ());
		if (ok) {
			i.result = _("cancelled");
		}
		return false;
	}
	i.result = path;
	return true;
}

/** a fader or trim, relative to where it is */
void
move_control (Item& i, shared_ptr<GainControl> c, vector<std::function<void ()> >& undo)
{
	if (!c) {
		i.result = _("it has no such control");
		i.failed = true;
		return;
	}
	if (c->automation_playback ()) {
		i.result = _("its automation is playing: set it to Manual, or apply elsewhere");
		i.failed = true;
		return;
	}
	double const old = c->get_value ();
	if (old < 1e-5) {
		i.result = _("it is all the way down");
		i.failed = true;
		return;
	}
	double const want = old * pow (10., i.gain / 20.);
	double const v    = std::max (c->lower (), std::min (c->upper (), want));
	c->set_value (v, PBD::Controllable::NoGroup);
	std::weak_ptr<GainControl> w = c;
	undo.push_back ([w, old] () {
		if (shared_ptr<GainControl> x = w.lock ()) {
			x->set_value (old, PBD::Controllable::NoGroup);
		}
	});
	double const missing = 20 * log10 (want / v);
	if (fabs (missing) > .05) {
		i.result = string_compose (_("the control ends there: %1 dB are missing"), string_compose ("%1", std::round (missing * 10) / 10));
		i.failed = true;
		i.gain -= missing;
	}
}

} // namespace

bool
measure (Item& i, std::function<bool (double)> const& progress)
{
	i.measured = false;
	i.lufs = i.dbtp = -200;
	i.note.clear ();
	i.error.clear ();
	i.result.clear ();
	i.failed = false;

	if (i.kind == Item::IsFile) {
		return measure_file (i, progress);
	}

	vector<float> mix (8192), gain (8192);

	if (i.kind == Item::IsRegion) {
		shared_ptr<AudioRegion> r = i.region.lock ();
		if (!r || !r->playlist ()) {
			i.error = _("the region is gone");
			return true;
		}
		/* as it is heard: with its gain, envelope, fades and effects */
		samplepos_t const pos = r->position_sample ();
		return measure_stream (i, r->session ().nominal_sample_rate (), r->n_channels (), r->length_samples (),
		                       [&] (float* b, samplecnt_t at, samplecnt_t n, uint32_t c) { r->read_at (b, mix.data (), gain.data (), pos + at, n, c); }, progress);
	}

	shared_ptr<Route>    rt = i.route.lock ();
	shared_ptr<Track>    t  = std::dynamic_pointer_cast<Track> (rt);
	shared_ptr<Playlist> p  = t ? t->playlist () : shared_ptr<Playlist> ();
	shared_ptr<AudioPlaylist> pl = std::dynamic_pointer_cast<AudioPlaylist> (p);
	if (!pl) {
		i.error = rt ? _("it has no audio regions: measure its output instead") : _("the track is gone");
		return true;
	}
	if (pl->n_regions () == 0) {
		i.error = _("it has no regions");
		return true;
	}
	std::pair<timepos_t, timepos_t> const ext = pl->get_extent ();
	samplepos_t const start = ext.first.samples ();
	bool const go = measure_stream (i, t->session ().nominal_sample_rate (), std::max (1u, t->n_inputs ().n_audio ()), ext.second.samples () - start,
	                                [&] (float* b, samplecnt_t at, samplecnt_t n, uint32_t c) {
		                                pl->read (b, mix.data (), gain.data (), timepos_t (start + at), timecnt_t (n), c);
	                                }, progress);
	if (i.measured && !i.silent ()) {
		double const tr = trim_db (rt);
		i.lufs += tr;
		i.dbtp += tr;
	}
	return go;
}

void
plan (vector<Item>& items, Options const& o)
{
	double goal = o.target;
	if (o.like >= 0 && o.like < (int)items.size ()) {
		Item const& l = items[o.like];
		if (!l.measured || l.silent ()) {
			for (auto& i : items) {
				i.gain   = 0;
				i.capped = false;
			}
			return;
		}
		goal = l.lufs;
	}
	double loudest = -200, room = 1e9;
	for (auto const& i : items) {
		if (i.use && i.measured && !i.silent ()) {
			loudest = std::max (loudest, i.lufs);
			room    = std::min (room, o.ceiling - i.dbtp);
		}
	}
	for (size_t n = 0; n < items.size (); ++n) {
		Item& i  = items[n];
		i.gain   = 0;
		i.capped = false;
		if (!i.use || !i.measured || i.silent () || (int)n == o.like) {
			continue;
		}
		double const g = goal - (o.same_gain ? loudest : i.lufs);
		double const m = o.same_gain ? room : o.ceiling - i.dbtp;
		i.capped       = g > m + 1e-6;
		i.gain         = i.capped && o.respect ? m : g;
	}
}

double
reachable (vector<Item> const& items, double ceiling)
{
	double r = 1e9;
	for (auto const& i : items) {
		if (i.use && i.measured && !i.silent ()) {
			r = std::min (r, i.lufs + ceiling - i.dbtp);
		}
	}
	return r > 1e8 ? -200 : r;
}

void
apply (vector<Item>& items, Options const& o, vector<std::function<void ()> >& undo, std::function<bool (double)> const& progress)
{
	Session* const s = ArtesaRemoteGUI::session ();
	undo.clear ();

	size_t total = 0, done = 0;
	for (auto const& i : items) {
		total += i.use && i.measured && !i.silent ();
	}

	std::set<shared_ptr<AudioRegion> > seen; /* tracks may share a playlist */
	vector<std::pair<std::weak_ptr<AudioRegion>, gain_t> > old;
	bool in_command = false;
	auto scale = [&] (shared_ptr<AudioRegion> r, double db) {
		if (!r || !seen.insert (r).second) {
			return;
		}
		if (!in_command) {
			PublicEditor::instance ().begin_reversible_command (_("match loudness"));
			in_command = true;
		}
		old.push_back (std::make_pair (r, r->scale_amplitude ()));
		r->clear_changes ();
		r->set_scale_amplitude (r->scale_amplitude () * pow (10., db / 20.));
		s->add_command (new PBD::StatefulDiffCommand (r));
	};

	for (auto& i : items) {
		i.result.clear ();
		i.failed = false;
		if (!i.use || !i.measured || i.silent ()) {
			continue;
		}
		if (i.kind == Item::IsFile) {
			size_t const at = done;
			if (!write_file (i, o, [&] (double f) { return !progress || progress ((at + f) / total); })) {
				i.failed = true;
				if (progress && !progress (at / (double)total)) {
					break;
				}
			}
		} else if (fabs (i.gain) < .005) {
			/* it is there already */
		} else if (i.kind == Item::IsRegion) {
			if (shared_ptr<AudioRegion> r = i.region.lock ()) {
				scale (r, i.gain);
			} else {
				i.failed = true;
				i.result = _("the region is gone");
			}
		} else if (shared_ptr<Route> r = i.route.lock ()) {
			if (o.apply == ToFader) {
				move_control (i, r->gain_control (), undo);
			} else if (o.apply == ToTrim) {
				move_control (i, r->trim_control (), undo);
			} else {
				shared_ptr<Track>         t  = std::dynamic_pointer_cast<Track> (r);
				shared_ptr<AudioPlaylist> pl = t ? std::dynamic_pointer_cast<AudioPlaylist> (t->playlist ()) : shared_ptr<AudioPlaylist> ();
				if (!pl) {
					i.failed = true;
					i.result = _("it has no audio regions: use the trim or the fader");
				} else {
					shared_ptr<RegionList> rl = pl->region_list ();
					for (auto const& x : *rl) {
						scale (std::dynamic_pointer_cast<AudioRegion> (x), i.gain);
					}
				}
			}
		} else {
			i.failed = true;
			i.result = _("the track is gone");
		}
		++done;
	}
	if (in_command) {
		PublicEditor::instance ().commit_reversible_command ();
		undo.push_back ([old] () {
			Session* x = ArtesaRemoteGUI::session ();
			if (!x) {
				return;
			}
			PublicEditor::instance ().begin_reversible_command (_("revert match loudness"));
			for (auto const& r : old) {
				if (shared_ptr<AudioRegion> a = r.first.lock ()) {
					a->clear_changes ();
					a->set_scale_amplitude (r.second);
					x->add_command (new PBD::StatefulDiffCommand (a));
				}
			}
			PublicEditor::instance ().commit_reversible_command ();
		});
	}
	if (s && !undo.empty ()) {
		s->set_dirty ();
	}
}

/** all of them; GUI thread. False: cancelled */
static bool
measure_outputs (vector<Item>& items, std::function<bool (double)> const& progress)
{
	Session*                   s = ArtesaRemoteGUI::session ();
	vector<shared_ptr<Route> > routes;
	vector<size_t>             index;
	samplepos_t                start = std::numeric_limits<samplepos_t>::max (), end = 0;
	bool                       bus = false;
	for (size_t n = 0; n < items.size (); ++n) {
		Item& i    = items[n];
		i.measured = false;
		i.lufs = i.dbtp = -200;
		i.note.clear ();
		i.error.clear ();
		i.result.clear ();
		i.failed = false;
		shared_ptr<Route> r = i.route.lock ();
		if (!r || r->n_outputs ().n_audio () == 0) {
			i.error = r ? _("it puts out no audio") : _("the track is gone");
			continue;
		}
		routes.push_back (r);
		index.push_back (n);
		shared_ptr<Track> t = std::dynamic_pointer_cast<Track> (r);
		if (t && t->playlist () && t->playlist ()->n_regions ()) {
			std::pair<timepos_t, timepos_t> const e = t->playlist ()->get_extent ();
			start = std::min (start, e.first.samples ());
			end   = std::max (end, e.second.samples ());
		} else {
			bus = true;
		}
	}
	if (!s || routes.empty ()) {
		return true;
	}
	if (bus || end <= start) {
		if (Location* l = s->locations ()->session_range_location ()) {
			start = std::min (start, l->start_sample ());
			end   = std::max (end, l->end_sample ());
		}
	}
	string err;
	vector<std::pair<double, double> > levels;
	if (end <= start) {
		err = _("the session is empty");
	} else {
		end += 2 * s->nominal_sample_rate (); /* tails */
		bool stop = false;
		bool const ok = ArtesaRemoteGUI::measure_outputs (routes, start, end, [&] (double f) {
			stop |= progress && !progress (f);
			return !stop;
		}, levels, err);
		if (stop) {
			return false;
		}
		if (ok) {
			err.clear ();
		} else if (err.empty ()) {
			err = _("it could not be measured");
		}
	}
	for (size_t n = 0; n < routes.size (); ++n) {
		Item& i = items[index[n]];
		if (!err.empty ()) {
			i.error = err;
			continue;
		}
		i.lufs     = levels[n].first;
		i.dbtp     = levels[n].second;
		i.measured = true;
		if (i.silent ()) {
			i.note = routes[n]->muted () || routes[n]->muted_by_others_soloing () ? _("silence: it is muted") : _("silence");
		}
	}
	return true;
}

static Item
item_for (shared_ptr<AudioRegion> r)
{
	Item i;
	i.kind   = Item::IsRegion;
	i.region = r;
	i.name   = r->name ();
	return i;
}

static Item
item_for (shared_ptr<Route> r)
{
	Item i;
	i.kind  = Item::IsTrack;
	i.route = r;
	i.name  = r->name ();
	return i;
}

static Item
item_for (string const& path)
{
	Item i;
	i.kind = Item::IsFile;
	i.path = path;
	i.name = Glib::path_get_basename (path);
	return i;
}

/** what measuring again would give after apply(), when that can be told */
static bool
shift (vector<Item>& items, Options const& o)
{
	for (auto& i : items) {
		if (i.kind == Item::IsTrack && o.measure == Output && o.apply != ToFader) {
			return false; /* through the plugins */
		}
		shared_ptr<AudioRegion> r = i.region.lock ();
		if (r && r->has_region_fx ()) {
			return false;
		}
	}
	for (auto& i : items) {
		if (i.kind != Item::IsFile && i.use && i.measured && !i.silent () && (!i.failed || i.gain != 0)) {
			i.lufs += i.gain;
			i.dbtp += i.gain;
		}
	}
	return true;
}

} // namespace ArtesaLoudness

/* ------------------------------------------------------------------- window */

using namespace ArtesaLoudness;

static string
one (double v, bool sign = false)
{
	char b[32];
	snprintf (b, sizeof (b), sign ? "%+.1f" : "%.1f", fabs (v) < .05 ? 0. : v);
	return b;
}

LoudnessWindow&
LoudnessWindow::instance ()
{
	static LoudnessWindow* w = new LoudnessWindow;
	return *w;
}

LoudnessWindow::LoudnessWindow ()
	: ArdourWindow (_("Match Loudness"))
	, _job (new ArtesaJob)
	, _ignore (false)
	, _busy (false)
	, _stop (false)
	, _from_regions (_("Selected Regions"))
	, _from_tracks (_("Selected Tracks"))
	, _from_files (_("Add Audio Files..."))
	, _again (_("Measure Again"))
	, _to_value (_group, _("Bring to (LUFS):"))
	, _to_like (_group, _("Match to:"))
	, _target (*Gtk::manage (new Gtk::Adjustment (-14, -60, 0, .5, 3)), 0, 1)
	, _ceiling (*Gtk::manage (new Gtk::Adjustment (-1, -30, 6, .1, 1)), 0, 1)
	, _same_gain (_("Same gain for all: the loudest gets there and the balance between them is kept"))
	, _browse (_("Browse..."))
	, _cancel (_("Cancel"))
	, _revert (_("Revert"))
	, _go (_("Apply"))
{
	set_border_width (10);
	set_default_size (820, 520);

	_store = Gtk::ListStore::create (_cols);
	_view.set_model (_store);
	_view.append_column_editable ("", _cols.use);
	_view.append_column (_("Name"), _cols.name);
	_view.append_column (_("LUFS"), _cols.lufs);
	_view.append_column (_("Peak (dBTP)"), _cols.dbtp);
	_view.append_column (_("Gain (dB)"), _cols.gain);
	_view.append_column (_("LUFS after"), _cols.after);
	_view.append_column (_("Peak after"), _cols.peak);
	_view.append_column ("", _cols.note);
	_view.get_column (1)->set_expand (true);
	_view.get_column (1)->set_resizable (true);
	for (int c = 2; c <= 6; ++c) {
		if (Gtk::CellRenderer* r = _view.get_column_cell_renderer (c)) {
			r->property_xalign () = 1.0;
		}
	}
	_store->signal_row_changed ().connect ([this] (Gtk::TreeModel::Path const& p, Gtk::TreeModel::iterator const& i) {
		if (!_ignore && p[0] < (int)_items.size ()) {
			_items[p[0]].use = (*i)[_cols.use];
			refresh ();
		}
	});
	Gtk::ScrolledWindow* sw = Gtk::manage (new Gtk::ScrolledWindow);
	sw->set_policy (Gtk::POLICY_AUTOMATIC, Gtk::POLICY_AUTOMATIC);
	sw->add (_view);
	sw->set_size_request (-1, 200);

	auto label = [] (string const& t) {
		Gtk::Label* l = Gtk::manage (new Gtk::Label (t));
		l->set_alignment (0, .5);
		return l;
	};

	Gtk::HBox* from = Gtk::manage (new Gtk::HBox (false, 6));
	from->pack_start (*label (_("Take:")), false, false);
	from->pack_start (_from_regions, false, false);
	from->pack_start (_from_tracks, false, false);
	from->pack_start (_from_files, false, false);
	from->pack_end (_again, false, false);

	_measure.append_text (_("The audio, before the plugins"));
	_measure.append_text (_("What they put out, with plugins, fader and pan"));
	_measure.set_active (0);
	_apply_to.append_text (_("Gain of their regions"));
	_apply_to.append_text (_("Trim"));
	_apply_to.set_active (0);
	_track_box.set_spacing (6);
	_track_box.pack_start (*label (_("Measure:")), false, false);
	_track_box.pack_start (_measure, false, false);
	_track_box.pack_start (*label (_("Apply to:")), false, false);
	_track_box.pack_start (_apply_to, false, false);

	Gtk::HBox* goal = Gtk::manage (new Gtk::HBox (false, 6));
	goal->pack_start (_to_value, false, false);
	goal->pack_start (_target, false, false);
	goal->pack_start (_to_like, false, false);
	goal->pack_start (_like, true, true);

	Gtk::HBox* peak = Gtk::manage (new Gtk::HBox (false, 6));
	_policy.append_text (_("stay below it, even if the loudness is not reached"));
	_policy.append_text (_("only warn"));
	_policy.set_active (0);
	peak->pack_start (*label (_("Highest peak (dBTP):")), false, false);
	peak->pack_start (_ceiling, false, false);
	peak->pack_start (_policy, false, false);

	Gtk::HBox* reach = Gtk::manage (new Gtk::HBox (false, 6));
	_use_reach.set_label (_("Use it"));
	_reach.set_alignment (0, .5);
	reach->pack_start (_reach, false, false);
	reach->pack_start (_use_reach, false, false);

	_file_box.set_spacing (6);
	_file_box.pack_start (*label (_("Save copies in:")), false, false);
	_file_box.pack_start (_folder, true, true);
	_file_box.pack_start (_browse, false, false);
	_file_box.pack_start (*label (_("Add to the name:")), false, false);
	_file_box.pack_start (_suffix, false, false);
	_suffix.set_text (_(" (matched)"));
	_suffix.set_width_chars (14);
	Gtkmm2ext::UI::instance ()->set_tip (_folder, _("Empty: next to each original. The originals are never changed."));

	_controls.set_spacing (8);
	_controls.pack_start (_track_box, false, false);
	_controls.pack_start (*goal, false, false);
	_controls.pack_start (_same_gain, false, false);
	_controls.pack_start (*peak, false, false);
	_controls.pack_start (*reach, false, false);
	_controls.pack_start (_file_box, false, false);

	Gtk::HBox* bottom = Gtk::manage (new Gtk::HBox (false, 6));
	bottom->pack_start (_bar, true, true);
	bottom->pack_end (_go, false, false);
	bottom->pack_end (_revert, false, false);
	bottom->pack_end (_cancel, false, false);
	Gtkmm2ext::UI::instance ()->set_tip (_revert, _("Put gains, trims and faders back as they were before the last Apply"));

	Gtk::VBox* v = Gtk::manage (new Gtk::VBox (false, 8));
	v->pack_start (*from, false, false);
	v->pack_start (*sw, true, true);
	v->pack_start (_controls, false, false);
	v->pack_start (*bottom, false, false);
	add (*v);
	v->show_all ();

	_from_regions.signal_clicked ().connect (sigc::mem_fun (*this, &LoudnessWindow::open_regions));
	_from_tracks.signal_clicked ().connect (sigc::mem_fun (*this, &LoudnessWindow::open_tracks));
	_from_files.signal_clicked ().connect (sigc::mem_fun (*this, &LoudnessWindow::add_files));
	_again.signal_clicked ().connect (sigc::mem_fun (*this, &LoudnessWindow::analyze));
	_measure.signal_changed ().connect ([this] () {
		if (_ignore) {
			return;
		}
		/* the fader comes after what is measured as "the audio" */
		_ignore = true;
		int const was = _apply_to.get_active_row_number ();
		_apply_to.clear_items ();
		_apply_to.append_text (_("Gain of their regions"));
		_apply_to.append_text (_("Trim"));
		if (_measure.get_active_row_number () == 1) {
			_apply_to.append_text (_("Fader"));
			_apply_to.set_active (2);
		} else {
			_apply_to.set_active (std::min (was, 1));
		}
		_ignore = false;
		analyze ();
	});
	for (Gtk::ComboBoxText* c : { &_apply_to, &_like, &_policy }) {
		c->signal_changed ().connect (sigc::mem_fun (*this, &LoudnessWindow::refresh));
	}
	_like.signal_changed ().connect ([this] () {
		if (!_ignore) {
			_to_like.set_active (true);
		}
	});
	_target.signal_value_changed ().connect ([this] () { _to_value.set_active (true); refresh (); });
	_ceiling.signal_value_changed ().connect (sigc::mem_fun (*this, &LoudnessWindow::refresh));
	_to_value.signal_toggled ().connect (sigc::mem_fun (*this, &LoudnessWindow::refresh));
	_same_gain.signal_toggled ().connect (sigc::mem_fun (*this, &LoudnessWindow::refresh));
	_use_reach.signal_clicked ().connect ([this] () {
		double const r = reachable (_items, _ceiling.get_value ());
		if (r > -199) {
			_target.set_value (floor (r * 10) / 10);
			_to_value.set_active (true);
		}
	});
	_browse.signal_clicked ().connect ([this] () {
		Gtk::FileChooserDialog d (*this, _("Folder"), Gtk::FILE_CHOOSER_ACTION_SELECT_FOLDER);
		d.add_button (Gtk::Stock::CANCEL, Gtk::RESPONSE_CANCEL);
		d.add_button (Gtk::Stock::OPEN, Gtk::RESPONSE_OK);
		if (d.run () == Gtk::RESPONSE_OK) {
			_folder.set_text (d.get_filename ());
		}
	});
	_cancel.signal_clicked ().connect ([this] () { _stop = true; _job->cancel (); });
	_revert.signal_clicked ().connect (sigc::mem_fun (*this, &LoudnessWindow::revert));
	_go.signal_clicked ().connect (sigc::mem_fun (*this, &LoudnessWindow::do_apply));

	busy (false);
	rebuild ();
}

Item::Kind
LoudnessWindow::kind () const
{
	return _items.empty () ? Item::IsFile : _items.front ().kind;
}

ArtesaLoudness::Options
LoudnessWindow::options () const
{
	Options o;
	o.target    = _target.get_value ();
	o.like      = _to_like.get_active () ? _like.get_active_row_number () : -1;
	o.ceiling   = _ceiling.get_value ();
	o.respect   = _policy.get_active_row_number () == 0;
	o.same_gain = _same_gain.get_active ();
	o.measure   = _measure.get_active_row_number () == 1 ? Output : Audio;
	o.apply     = _apply_to.get_active_row_number () == 2 ? ToFader : _apply_to.get_active_row_number () == 1 ? ToTrim : ToRegions;
	o.folder    = _folder.get_text ();
	o.suffix    = _suffix.get_text ();
	return o;
}

void
LoudnessWindow::busy (bool yn)
{
	_busy = yn;
	_controls.set_sensitive (!yn);
	_view.set_sensitive (!yn);
	for (Gtk::Button* b : { &_from_regions, &_from_tracks, &_from_files }) {
		b->set_sensitive (!yn);
	}
	_again.set_sensitive (!yn && !_items.empty ());
	_cancel.set_sensitive (yn);
	_revert.set_sensitive (!yn && !_undo.empty ());
	if (!yn) {
		_bar.hide ();
	} else {
		_bar.set_fraction (0);
		_bar.show ();
		_go.set_sensitive (false);
	}
}

void
LoudnessWindow::session_going_away ()
{
	_stop = true;
	_job.reset (new ArtesaJob); /* waits for one that is reading its regions */
	_items.clear ();
	_undo.clear ();
	busy (false);
	rebuild ();
	ArdourWindow::session_going_away ();
}

void
LoudnessWindow::open_regions ()
{
	if (_busy) {
		present ();
		return;
	}
	vector<Item> v;
	for (auto const& i : PublicEditor::instance ().get_selection ().regions) {
		AudioRegionView* arv = dynamic_cast<AudioRegionView*> (i);
		if (arv) {
			v.push_back (item_for (arv->audio_region ()));
		}
	}
	set_items (v, false);
}

void
LoudnessWindow::open_tracks ()
{
	if (_busy) {
		present ();
		return;
	}
	vector<Item> v;
	for (auto const& i : PublicEditor::instance ().get_selection ().tracks) {
		RouteTimeAxisView* rtv = dynamic_cast<RouteTimeAxisView*> (i);
		if (rtv && rtv->route () && !rtv->route ()->is_master ()) {
			v.push_back (item_for (rtv->route ()));
		}
	}
	std::sort (v.begin (), v.end (), [] (Item const& a, Item const& b) {
		return a.route.lock ()->presentation_info ().order () < b.route.lock ()->presentation_info ().order ();
	});
	set_items (v, false);
}

void
LoudnessWindow::add_files ()
{
	Gtk::FileChooserDialog d (*this, _("Add Audio Files"), Gtk::FILE_CHOOSER_ACTION_OPEN);
	d.add_button (Gtk::Stock::CANCEL, Gtk::RESPONSE_CANCEL);
	d.add_button (Gtk::Stock::ADD, Gtk::RESPONSE_OK);
	d.set_select_multiple (true);
	static string last;
	if (!last.empty ()) {
		d.set_current_folder (last);
	}
	if (d.run () != Gtk::RESPONSE_OK) {
		return;
	}
	last = d.get_current_folder ();
	vector<Item> v;
	for (string const f : d.get_filenames ()) {
		v.push_back (item_for (f));
	}
	d.hide ();
	set_items (v, kind () == Item::IsFile);
}

void
LoudnessWindow::set_items (vector<Item> const& v, bool append)
{
	if (!append) {
		_items.clear ();
	}
	_items.insert (_items.end (), v.begin (), v.end ());
	_undo.clear ();
	set_session (ArtesaRemoteGUI::session ());
	present ();
	rebuild ();
	analyze ();
}

void
LoudnessWindow::rebuild ()
{
	_ignore = true;
	int const was = _like.get_active_row_number ();
	_store->clear ();
	_like.clear_items ();
	for (auto const& i : _items) {
		(*_store->append ())[_cols.name] = i.name;
		_like.append_text (i.name);
	}
	if (!_items.empty ()) {
		_like.set_active (std::max (0, std::min ((int)_items.size () - 1, was)));
	}
	_ignore = false;
	if (kind () == Item::IsTrack) {
		_track_box.show ();
	} else {
		_track_box.hide ();
	}
	if (kind () == Item::IsFile) {
		_file_box.show ();
		_go.set_label (_("Save Copies"));
	} else {
		_file_box.hide ();
		_go.set_label (_("Apply"));
	}
	refresh ();
}

void
LoudnessWindow::refresh ()
{
	if (_ignore) {
		return;
	}
	Options const o = options ();
	plan (_items, o);

	_ignore = true;
	size_t n    = 0;
	bool   any  = false;
	for (auto const& r : _store->children ()) {
		if (n >= _items.size ()) {
			break;
		}
		Item const& i  = _items[n++];
		bool const  ok = i.measured && !i.silent ();
		any |= ok && i.use;
		r[_cols.use]   = i.use;
		r[_cols.lufs]  = ok ? one (i.lufs) : i.measured ? "-inf" : "";
		r[_cols.dbtp]  = ok ? one (i.dbtp) : "";
		r[_cols.gain]  = ok && i.use ? one (i.gain, true) : "";
		r[_cols.after] = ok && i.use ? one (i.lufs + i.gain) : "";
		r[_cols.peak]  = ok && i.use ? one (i.dbtp + i.gain) : "";
		string note    = !i.error.empty () ? i.error : i.failed ? i.result : i.note;
		if (ok && i.use && i.capped && note.empty ()) {
			note = o.respect ? _("limited by its peak") : _("its peak goes over the limit");
		}
		if (note.empty () && !i.result.empty ()) {
			note = string_compose (_("saved: %1"), Glib::path_get_basename (i.result));
		}
		r[_cols.note] = note;
	}
	_ignore = false;

	double const reach = reachable (_items, o.ceiling);
	if (reach > -199 && !o.same_gain) {
		_reach.set_text (string_compose (_("Without going over that peak, all of them can reach %1 LUFS."), one (floor (reach * 10) / 10)));
		_use_reach.show ();
	} else {
		_reach.set_text ("");
		_use_reach.hide ();
	}
	if (!_busy) {
		_go.set_sensitive (any);
	}
}

void
LoudnessWindow::analyze ()
{
	if (_busy || _items.empty ()) {
		busy (_busy);
		return;
	}
	busy (true);
	_stop = false;

	if (kind () == Item::IsTrack && options ().measure == Output) {
		/* by an export, which has to be run from this thread */
		vector<Item> v = _items;
		_bar.set_text (_("Measuring..."));
		bool const go = ArtesaLoudness::measure_outputs (v, [this] (double f) {
			_bar.set_fraction (std::max (0., std::min (1., f)));
			return !_stop;
		});
		if (go) {
			_items = v;
		}
		analyzed ();
		return;
	}

	std::shared_ptr<vector<Item> > v (new vector<Item> (_items));
	_job->start ([v] (ArtesaJob::Progress const& p, string&) {
		Temporal::TempoMap::fetch ();
		for (size_t n = 0; n < v->size (); ++n) {
			if (!measure ((*v)[n], [&] (double f) { return p ((n + f) / v->size ()); })) {
				return false;
			}
		}
		return true;
	}, [this, v] (bool ok, string const&) {
		if (ok) {
			_items = *v;
		}
		analyzed ();
	}, &_bar);
}

void
LoudnessWindow::analyzed ()
{
	busy (false);
	refresh ();
}

void
LoudnessWindow::do_apply ()
{
	if (_busy) {
		return;
	}
	Options const o = options ();
	plan (_items, o);

	if (kind () == Item::IsFile) {
		busy (true);
		std::shared_ptr<vector<Item> > v (new vector<Item> (_items));
		_job->start ([v, o] (ArtesaJob::Progress const& p, string&) {
			vector<std::function<void ()> > none;
			ArtesaLoudness::apply (*v, o, none, p);
			return p (1);
		}, [this, v] (bool, string const&) {
			_items = *v;
			analyzed ();
		}, &_bar);
		return;
	}

	ArtesaLoudness::apply (_items, o, _undo, std::function<bool (double)> ());
	if (shift (_items, o)) {
		busy (false);
		refresh ();
	} else {
		analyze ();
	}
}

void
LoudnessWindow::revert ()
{
	for (auto const& u : _undo) {
		u ();
	}
	_undo.clear ();
	analyze ();
}

/* --------------------------------------------------------------------- MCP */

namespace ArtesaRemoteGUI {

void
off_gui_thread (std::function<void ()> const& f)
{
	std::atomic<bool> done (false);
	std::thread       th ([&] () { Temporal::TempoMap::fetch (); f (); done = true; });
	while (!done) {
		while (Gtk::Main::events_pending ()) {
			Gtk::Main::iteration (false);
		}
		Glib::usleep (5000);
	}
	th.join ();
}

void
register_loudness_tools ()
{
	add ("loudness/match", "Match loudness",
	     "Measure the integrated loudness (LUFS) and true peak of regions, tracks or audio files, and bring them to targetLufs, or to the loudness of "
	     "one of them (matchTo: its position in the list, from 0). Give exactly one of regionIds, routeIds or files. By default it only measures and "
	     "says which gain each would need; apply=true applies it: to the gain of the regions (undoable); for tracks to applyTo (regions, trim or "
	     "fader); for files, by writing copies (the originals are not changed). measure, for tracks: audio (before the plugins, with trim) or output "
	     "(with plugins, fader and pan; the only one that allows applyTo fader). truePeakDbtp: highest peak; the gain is reduced to stay below it "
	     "unless allowOver is true. sameGain: one gain for all, the loudest gets to the target. reachableLufs in the answer: the highest target "
	     "that all of them can reach below that peak.",
	     "{\"type\":\"object\",\"properties\":{\"regionIds\":{\"type\":\"array\",\"items\":{\"type\":\"string\"}},"
	     "\"routeIds\":{\"type\":\"array\",\"items\":{\"type\":\"string\"}},\"files\":{\"type\":\"array\",\"items\":{\"type\":\"string\"}},"
	     "\"targetLufs\":{\"type\":\"number\"},\"matchTo\":{\"type\":\"integer\"},\"truePeakDbtp\":{\"type\":\"number\"},\"allowOver\":{\"type\":\"boolean\"},"
	     "\"sameGain\":{\"type\":\"boolean\"},\"measure\":{\"type\":\"string\",\"enum\":[\"audio\",\"output\"]},"
	     "\"applyTo\":{\"type\":\"string\",\"enum\":[\"regions\",\"trim\",\"fader\"]},\"apply\":{\"type\":\"boolean\"},"
	     "\"folder\":{\"type\":\"string\"},\"suffix\":{\"type\":\"string\"}},\"additionalProperties\":false}",
	     [] (pt::ptree const& a, std::ostringstream& out, string& err) {
		     vector<string> const regions = get_str_array (a, "regionIds"), rts = get_str_array (a, "routeIds"), files = get_str_array (a, "files");
		     if (!regions.empty () + !rts.empty () + !files.empty () != 1) {
			     err = "Give one of regionIds, routeIds or files";
			     return false;
		     }
		     if (!session ()) {
			     err = "No session loaded";
			     return false;
		     }
		     vector<Item> items;
		     for (auto const& id : regions) {
			     shared_ptr<AudioRegion> r = std::dynamic_pointer_cast<AudioRegion> (region_by_id (id));
			     if (!r || !r->playlist ()) {
				     err = "Not an audio region on a track: " + id;
				     return false;
			     }
			     items.push_back (item_for (r));
		     }
		     for (auto const& id : rts) {
			     shared_ptr<Route> r = route_by_id (id);
			     if (!r) {
				     err = "No track or bus with id " + id;
				     return false;
			     }
			     items.push_back (item_for (r));
		     }
		     for (auto const& f : files) {
			     items.push_back (item_for (f));
		     }

		     Options o;
		     o.target    = get_num (a, "targetLufs").value_or (-14);
		     o.like      = get_num (a, "matchTo").value_or (-1);
		     o.ceiling   = get_num (a, "truePeakDbtp").value_or (-1);
		     o.respect   = !get_bool (a, "allowOver").value_or (false);
		     o.same_gain = get_bool (a, "sameGain").value_or (false);
		     o.folder    = get_str (a, "folder").value_or ("");
		     o.suffix    = get_str (a, "suffix").value_or ("");
		     o.measure   = get_str (a, "measure").value_or ("audio") == "output" ? Output : Audio;
		     string const to = get_str (a, "applyTo").value_or (o.measure == Output ? "fader" : "regions");
		     o.apply = to == "fader" ? ToFader : to == "trim" ? ToTrim : ToRegions;
		     if (o.like >= (int)items.size () || (get_num (a, "matchTo") && o.like < 0)) {
			     err = "matchTo is not a position in the list";
			     return false;
		     }
		     if (!rts.empty () && o.measure == Audio && o.apply == ToFader) {
			     err = "applyTo fader needs measure output";
			     return false;
		     }
		     if (!(o.target >= -70 && o.target <= 0) || !(o.ceiling >= -60 && o.ceiling <= 12)) {
			     err = "targetLufs or truePeakDbtp out of range";
			     return false;
		     }
		     bool const doit = get_bool (a, "apply").value_or (false);

		     if (!rts.empty () && o.measure == Output) {
			     ArtesaLoudness::measure_outputs (items, std::function<bool (double)> ());
		     } else {
			     off_gui_thread ([&] () { for (auto& i : items) { measure (i, std::function<bool (double)> ()); } });
		     }
		     plan (items, o);
		     double const reach = reachable (items, o.ceiling);
		     if (doit) {
			     vector<std::function<void ()> > undo;
			     if (!files.empty ()) {
				     off_gui_thread ([&] () { ArtesaLoudness::apply (items, o, undo, std::function<bool (double)> ()); });
			     } else {
				     ArtesaLoudness::apply (items, o, undo, std::function<bool (double)> ());
			     }
		     }
		     out << "{\"applied\":" << b (doit) << ",\"reachableLufs\":" << (reach > -199 ? num (reach) : string ("null")) << ",\"items\":[";
		     bool first = true;
		     for (auto const& i : items) {
			     out << (first ? "" : ",") << "{\"name\":" << q (i.name);
			     first = false;
			     if (!i.error.empty ()) {
				     out << ",\"error\":" << q (i.error) << "}";
				     continue;
			     }
			     if (i.silent ()) {
				     out << ",\"silent\":true,\"note\":" << q (i.note) << "}";
				     continue;
			     }
			     out << ",\"integratedLufs\":" << num (i.lufs) << ",\"truePeakDbtp\":" << num (i.dbtp) << ",\"gainDb\":" << num (i.gain)
			         << ",\"limitedByPeak\":" << b (i.capped && o.respect) << ",\"overPeak\":" << b (i.capped && !o.respect);
			     if (!i.note.empty ()) {
				     out << ",\"note\":" << q (i.note);
			     }
			     if (i.failed) {
				     out << ",\"applyError\":" << q (i.result);
			     } else if (!i.result.empty ()) {
				     out << ",\"file\":" << q (i.result);
			     }
			     out << "}";
		     }
		     out << "]}";
		     return true;
	     },
	     3600);
}

} // namespace ArtesaRemoteGUI
