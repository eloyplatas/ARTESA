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
#include <ctime>
#include <thread>
#include <vector>

#include <glib.h>
#include <glib/gstdio.h>
#include <glibmm/fileutils.h>
#include <glibmm/miscutils.h>

#include <samplerate.h>
#include <sndfile.h>

#include "pbd/compose.h"
#include "pbd/ringbuffer.h"

#include "temporal/tempo.h"

#include "ardour/artesa_live_output.h"
#include "ardour/audio_buffer.h"
#include "ardour/audio_port.h"
#include "ardour/audioengine.h"
#include "ardour/io.h"
#include "ardour/location.h"
#include "ardour/route.h"
#include "ardour/session.h"

#include "pbd/i18n.h"

using namespace ARDOUR;
using std::string;
using std::vector;

namespace {
/** a stretch of the timeline and where it is in the file (session rate) */
struct Span {
	uint64_t    at;
	samplepos_t pos;
	uint64_t    len;
};
} // namespace

struct ArtesaLiveOutput::Job {
	Job (size_t ring) : audio (ring), spans (1024) {}

	Session* session;
	Config   cfg;
	uint32_t nch;       ///< in the file
	double   in_rate;
	double   out_rate;
	SNDFILE* sf;
	SRC_STATE* src;

	PBD::RingBuffer<float> audio;
	PBD::RingBuffer<Span>  spans;

	/* process thread */
	Span           span { 0, 0, 0 };
	uint64_t       quiet = 0;
	bool           open  = false;
	bool           was_rolling = false;
	vector<float>  tmp;

	std::atomic<uint64_t> saved { 0 };
	std::atomic<uint64_t> lost { 0 };
	std::atomic<bool>     idle { false };
	std::atomic<bool>     finish { false };
	std::atomic<bool>     failed { false };

	/* writer */
	std::atomic<bool> quit { false };
	std::thread       thread;
	uint64_t          written = 0;
	vector<Span>      all_spans;
	string            write_error;

	void push_span ()
	{
		if (span.len) {
			spans.write (&span, 1);
			span.len = 0;
		}
	}
	void work ();
	bool drain (bool last);
};

/* ----------------------------------------------------------- process thread */

void
ArtesaLiveOutput::run (Route& master, samplepos_t start_sample, pframes_t nframes)
{
	Job* const j = _job.load ();
	if (!j || nframes == 0 || j->finish.load () || j->failed.load ()) {
		return;
	}
	Session& s = master.session ();
	if (&s != j->session || s.exporting ()) {
		return;
	}
	/* the short fade when stopping still belongs to what was playing */
	bool const rolling = s.transport_state_rolling () || s.declick_in_progress ();
	if (j->cfg.stop_on_stop && j->was_rolling && !rolling) {
		j->push_span ();
		j->finish = true;
		return;
	}
	j->was_rolling = rolling;

	if (j->cfg.only_rolling && !rolling) {
		j->push_span ();
		j->idle = true;
		return;
	}

	std::shared_ptr<PortSet> ports = master.output ()->ports ();
	uint32_t const           have  = ports->num_ports (DataType::AUDIO);
	if (have == 0) {
		return;
	}

	uint32_t const nch = j->nch;
	float* const   out = j->tmp.data ();
	nframes            = std::min<pframes_t> (nframes, j->tmp.size () / nch);
	for (uint32_t c = 0; c < nch; ++c) {
		if (nch == 1 && have > 1) {
			Sample const* l = ports->nth_audio_port (0)->get_audio_buffer (nframes).data ();
			Sample const* r = ports->nth_audio_port (1)->get_audio_buffer (nframes).data ();
			for (pframes_t n = 0; n < nframes; ++n) {
				out[n] = .5f * (l[n] + r[n]);
			}
		} else if (c < have || (c == 1 && have == 1)) {
			Sample const* x = ports->nth_audio_port (c < have ? c : 0)->get_audio_buffer (nframes).data ();
			for (pframes_t n = 0; n < nframes; ++n) {
				out[n * nch + c] = x[n];
			}
		} else {
			for (pframes_t n = 0; n < nframes; ++n) {
				out[n * nch + c] = 0;
			}
		}
	}

	auto save = [&] (pframes_t from, pframes_t cnt) {
		if (cnt == 0) {
			return;
		}
		size_t const room = j->audio.write_space () / nch;
		if (room < cnt) {
			j->lost.fetch_add (cnt - room);
			cnt = room;
		}
		if (cnt == 0) {
			return;
		}
		uint64_t const at = j->saved.load ();
		j->audio.write (out + (size_t)from * nch, (size_t)cnt * nch);
		if (rolling) {
			/* what is written now is heard, at this position, once it is out */
			samplepos_t const pos = start_sample + master.output ()->latency () + from;
			if (j->span.len && j->span.at + j->span.len == at && j->span.pos + (samplepos_t)j->span.len == pos) {
				j->span.len += cnt;
			} else {
				j->push_span ();
				j->span = Span { at, pos, cnt };
			}
		} else {
			j->push_span ();
		}
		j->saved.store (at + cnt);
	};

	if (!j->cfg.gate) {
		j->idle = false;
		save (0, nframes);
		return;
	}

	float const    thr  = powf (10.f, j->cfg.gate_db / 20.f);
	uint64_t const hold = llrint (j->cfg.gate_ms * j->in_rate / 1000.);
	pframes_t      from = 0;
	for (pframes_t n = 0; n < nframes; ++n) {
		bool loud = false;
		for (uint32_t c = 0; c < nch; ++c) {
			loud |= fabsf (out[n * nch + c]) >= thr;
		}
		if (loud) {
			j->quiet = 0;
			if (!j->open) {
				j->open = true;
				from    = n;
			}
		} else if (j->open && ++j->quiet > hold) {
			save (from, n - from);
			j->open = false;
		}
	}
	if (j->open) {
		save (from, nframes - from);
	}
	j->idle = !j->open;
}

/* ------------------------------------------------------------------- writer */

bool
ArtesaLiveOutput::Job::drain (bool last)
{
	Span s;
	while (spans.read (&s, 1) == 1) {
		all_spans.push_back (s);
	}

	size_t const  chunk = 8192;
	vector<float> in (chunk * nch);
	vector<float> conv;
	while (true) {
		size_t const n = audio.read (in.data (), std::min (audio.read_space () / nch, chunk) * nch) / nch;
		if (n == 0 && !(last && src)) {
			return true;
		}
		float const* data   = in.data ();
		size_t       frames = n;
		if (src) {
			double const ratio = out_rate / in_rate;
			conv.resize ((size_t)(chunk * ratio + 1024) * nch);
			SRC_DATA d;
			memset (&d, 0, sizeof (d));
			d.data_in       = in.data ();
			d.input_frames  = n;
			d.src_ratio     = ratio;
			d.end_of_input  = last && n == 0;
			long used       = 0;
			do {
				d.data_in      = in.data () + used * nch;
				d.input_frames = n - used;
				d.data_out     = conv.data ();
				d.output_frames = conv.size () / nch;
				if (src_process (src, &d)) {
					write_error = _("sample rate conversion failed");
					return false;
				}
				used += d.input_frames_used;
				if (d.output_frames_gen > 0 && sf_writef_float (sf, conv.data (), d.output_frames_gen) != d.output_frames_gen) {
					write_error = sf_strerror (sf);
					return false;
				}
				written += d.output_frames_gen;
			} while (used < (long)n || (d.end_of_input && d.output_frames_gen > 0));
			if (n == 0) {
				return true;
			}
			continue;
		}
		if (sf_writef_float (sf, data, frames) != (sf_count_t)frames) {
			write_error = sf_strerror (sf);
			return false;
		}
		written += frames;
	}
}

void
ArtesaLiveOutput::Job::work ()
{
	int const every = 20;
	int       tick  = 0;
	uint64_t  at    = 0;
	while (!quit.load ()) {
		g_usleep (50000);
		if (!failed.load () && !drain (false)) {
			failed = true;
		}
		if (++tick >= every && !failed.load ()) {
			tick = 0;
			if (written != at) {
				/* so that it can be opened meanwhile, and survives a crash */
				if (cfg.format <= CAF) {
					sf_command (sf, SFC_UPDATE_HEADER_NOW, 0, 0);
				}
				sf_write_sync (sf);
				at = written;
			}
		}
	}
	if (!failed.load () && !drain (true)) {
		failed = true;
	}
}

/* ------------------------------------------------------------------ markers */

namespace {

struct Cue {
	uint32_t at;
	uint32_t len; ///< 0: marker
	string   name;
};

void
put32 (string& s, uint32_t v)
{
	for (int i = 0; i < 4; ++i) {
		s += (char)((v >> (8 * i)) & 0xff);
	}
}

void
chunk (string& out, char const* id, string const& data)
{
	out.append (id, 4);
	put32 (out, data.size ());
	out += data;
	if (data.size () & 1) {
		out += '\0';
	}
}

/** The marks are only known when the file is complete, and libsndfile writes
 * cues ahead of the audio: append them, which WAV allows. */
bool
append_cues (string const& path, vector<Cue> const& cues)
{
	FILE* f = g_fopen (path.c_str (), "r+b");
	if (!f) {
		return false;
	}
	char head[12];
	bool ok = fread (head, 1, 12, f) == 12 && !memcmp (head + 8, "WAVE", 4);
	bool const rf64 = ok && !memcmp (head, "RF64", 4);
	ok = ok && (rf64 || !memcmp (head, "RIFF", 4));

	if (ok) {
		string cue, adtl ("adtl");
		put32 (cue, cues.size ());
		uint32_t id = 0;
		for (auto const& c : cues) {
			++id;
			put32 (cue, id);
			put32 (cue, c.at);
			cue += "data";
			put32 (cue, 0);
			put32 (cue, 0);
			put32 (cue, c.at);
			string t;
			put32 (t, id);
			t += c.name;
			t += '\0';
			chunk (adtl, "labl", t);
			if (c.len) {
				string l;
				put32 (l, id);
				put32 (l, c.len);
				l += "rgn ";
				put32 (l, 0);
				put32 (l, 0);
				chunk (adtl, "ltxt", l);
			}
		}
		string add;
		chunk (add, "cue ", cue);
		chunk (add, "LIST", adtl);

		fseeko (f, 0, SEEK_END);
		if (ftello (f) & 1) {
			fputc (0, f);
		}
		ok = fwrite (add.data (), 1, add.size (), f) == add.size ();
		uint64_t const riff = (uint64_t)ftello (f) - 8;
		if (rf64) {
			/* RF64 size WAVE ds64 size riffSize(8) */
			fseeko (f, 20, SEEK_SET);
			for (int i = 0; i < 8; ++i) {
				fputc ((riff >> (8 * i)) & 0xff, f);
			}
		} else {
			fseeko (f, 4, SEEK_SET);
			for (int i = 0; i < 4; ++i) {
				fputc ((riff >> (8 * i)) & 0xff, f);
			}
		}
	}
	return fclose (f) == 0 && ok;
}

} // namespace

/* --------------------------------------------------------------- GUI thread */

ArtesaLiveOutput&
ArtesaLiveOutput::instance ()
{
	static ArtesaLiveOutput l;
	return l;
}

ArtesaLiveOutput::ArtesaLiveOutput ()
	: _job (0)
	, _last_seconds (0)
{
}

ArtesaLiveOutput::~ArtesaLiveOutput ()
{
	if (_owner) {
		_job          = 0;
		_owner->quit  = true;
		_owner->thread.join ();
		sf_close (_owner->sf);
	}
}

char const*
ArtesaLiveOutput::extension (Format f)
{
	switch (f) {
		case WAV: return "wav";
		case W64: return "w64";
		case AIFF: return "aiff";
		case CAF: return "caf";
		case FLAC: return "flac";
		case Vorbis: return "ogg";
		case Opus: return "opus";
		case MP3: return "mp3";
	}
	return "wav";
}

static int
sf_format (ArtesaLiveOutput::Config const& c)
{
	int const pcm = c.bits == 16 ? SF_FORMAT_PCM_16 : c.bits == 32 ? SF_FORMAT_FLOAT : SF_FORMAT_PCM_24;
	switch (c.format) {
		case ArtesaLiveOutput::WAV: return SF_FORMAT_RF64 | pcm; /* becomes a normal WAV when closed below 4 GB */
		case ArtesaLiveOutput::W64: return SF_FORMAT_W64 | pcm;
		case ArtesaLiveOutput::AIFF: return SF_FORMAT_AIFF | pcm;
		case ArtesaLiveOutput::CAF: return SF_FORMAT_CAF | pcm;
		case ArtesaLiveOutput::FLAC: return SF_FORMAT_FLAC | (c.bits == 16 ? SF_FORMAT_PCM_16 : SF_FORMAT_PCM_24);
		case ArtesaLiveOutput::Vorbis: return SF_FORMAT_OGG | SF_FORMAT_VORBIS;
		case ArtesaLiveOutput::Opus: return SF_FORMAT_OGG | SF_FORMAT_OPUS;
		case ArtesaLiveOutput::MP3: return SF_FORMAT_MPEG | SF_FORMAT_MPEG_LAYER_III;
	}
	return 0;
}

bool
ArtesaLiveOutput::available (Format f)
{
	Config c;
	c.format = f;
	SF_INFO i;
	memset (&i, 0, sizeof (i));
	i.format     = sf_format (c);
	i.channels   = 2;
	i.samplerate = 48000;
	return sf_format_check (&i);
}

string
ArtesaLiveOutput::expand (Session& s, string const& pattern)
{
	time_t    now = time (0);
	struct tm t;
	localtime_r (&now, &t);
	auto fmt = [&t] (char const* f) {
		char b[64];
		strftime (b, sizeof (b), f, &t);
		return string (b);
	};
	char bpm[32];
	snprintf (bpm, sizeof (bpm), "%.0f", Temporal::TempoMap::use ()->metric_at (Temporal::timepos_t (std::max<samplepos_t> (0, s.transport_sample ()))).tempo ().quarter_notes_per_minute ());

	/* longer names first: $date is also the start of $datetime */
	std::pair<string, string> const vars[] = {
		{ "$datetime", fmt ("%Y-%m-%d_%H-%M-%S") }, { "$date", fmt ("%Y-%m-%d") }, { "$time", fmt ("%H-%M-%S") },
		{ "$project", s.snap_name () }, { "$session", s.name () }, { "$year2", fmt ("%y") }, { "$year", fmt ("%Y") },
		{ "$month", fmt ("%m") }, { "$day", fmt ("%d") }, { "$hour", fmt ("%H") }, { "$minute", fmt ("%M") },
		{ "$second", fmt ("%S") }, { "$tempo", bpm }, { "$user", Glib::get_user_name () },
	};
	string out;
	for (size_t i = 0; i < pattern.size ();) {
		bool hit = false;
		for (auto const& v : vars) {
			if (pattern.compare (i, v.first.size (), v.first) == 0) {
				string x = v.second;
				std::replace (x.begin (), x.end (), '/', '-');
				out += x;
				i += v.first.size ();
				hit = true;
				break;
			}
		}
		if (!hit) {
			out += pattern[i++];
		}
	}
	return out;
}

bool
ArtesaLiveOutput::start (Session& s, Config const& config, string& err)
{
	if (_owner) {
		err = _("The live output is already being saved");
		return false;
	}
	std::shared_ptr<Route> master = s.master_out ();
	if (!master || master->n_outputs ().n_audio () == 0) {
		err = _("The session has no master bus");
		return false;
	}
	if (config.path.empty ()) {
		err = _("No file name");
		return false;
	}
	if (!available (config.format)) {
		err = _("This format is not supported by the installed libsndfile");
		return false;
	}

	Config c   = config;
	double const in_rate = s.sample_rate ();
	double rate          = c.rate > 0 ? c.rate : in_rate;
	if (c.format == MP3 && rate > 48000) {
		rate = fmod (rate, 44100) == 0 ? 44100 : 48000;
	} else if (c.format == Opus) {
		rate = 48000;
	}
	uint32_t const nm  = master->n_outputs ().n_audio ();
	uint32_t       nch = c.channels == 1 ? 1 : c.channels == 0 ? nm : (uint32_t)std::max (2, c.channels);
	if (c.format == MP3 && nch > 2) {
		nch = 2;
	}

	string const base = expand (s, c.path);
	string const dir  = Glib::path_get_dirname (base);
	if (!Glib::path_is_absolute (base)) {
		err = _("The path of the file must be absolute");
		return false;
	}
	if (g_mkdir_with_parents (dir.c_str (), 0755)) {
		err = string_compose (_("Cannot create the folder %1"), dir);
		return false;
	}
	/* never over an existing file */
	string path = base + "." + extension (c.format);
	for (int n = 2; Glib::file_test (path, Glib::FILE_TEST_EXISTS); ++n) {
		path = base + "-" + std::to_string (n) + "." + extension (c.format);
	}

	SF_INFO info;
	memset (&info, 0, sizeof (info));
	info.format     = sf_format (c);
	info.samplerate = lrint (rate);
	info.channels   = nch;
	if (!sf_format_check (&info)) {
		err = string_compose (_("This format does not support %1 channel(s) at %2 Hz"), nch, info.samplerate);
		return false;
	}
	SNDFILE* sf = sf_open (path.c_str (), SFM_WRITE, &info);
	if (!sf) {
		err = string_compose (_("Cannot create %1: %2"), path, sf_strerror (0));
		return false;
	}
	sf_command (sf, SFC_SET_CLIPPING, 0, SF_TRUE);
	if (c.format == WAV) {
		sf_command (sf, SFC_RF64_AUTO_DOWNGRADE, 0, SF_TRUE);
	} else if (c.format == MP3) {
		int mode = SF_BITRATE_MODE_CONSTANT;
		sf_command (sf, SFC_SET_BITRATE_MODE, &mode, sizeof (mode));
		double level = std::max (0., std::min (1., (320. - c.kbps) / (320. - 32.)));
		sf_command (sf, SFC_SET_COMPRESSION_LEVEL, &level, sizeof (level));
	} else if (c.format == Vorbis) {
		double q = std::max (0., std::min (1., (c.kbps - 64.) / (500. - 64.)));
		sf_command (sf, SFC_SET_VBR_ENCODING_QUALITY, &q, sizeof (q));
	} else if (c.format == Opus) {
		/* libsndfile: 1 is 6 kbps per channel, 0 is 256 */
		double level = std::max (0., std::min (1., (256. - c.kbps / (double)nch) / 250.));
		sf_command (sf, SFC_SET_COMPRESSION_LEVEL, &level, sizeof (level));
	}

	std::unique_ptr<Job> j (new Job ((size_t)(in_rate * 8) * nch));
	j->session  = &s;
	j->cfg      = c;
	j->nch      = nch;
	j->in_rate  = in_rate;
	j->out_rate = rate;
	j->sf       = sf;
	j->src      = 0;
	j->tmp.resize (8192 * nch);
	if (rate != in_rate) {
		int e  = 0;
		j->src = src_new (SRC_SINC_BEST_QUALITY, nch, &e);
		if (!j->src) {
			sf_close (sf);
			g_unlink (path.c_str ());
			err = _("Cannot convert the sample rate");
			return false;
		}
	}
	_path  = path;
	_error.clear ();
	_owner = std::move (j);
	Job* p = _owner.get ();
	p->thread = std::thread ([p] () { p->work (); });
	_job.store (p);
	return true;
}

void
ArtesaLiveOutput::stop ()
{
	if (!_owner) {
		return;
	}
	{
		/* the process thread is not inside run() while this is held */
		PBD::Mutex::Lock lm (AudioEngine::instance ()->process_lock ());
		_job.store (0);
	}
	Job& j = *_owner;
	j.push_span ();
	j.quit = true;
	j.thread.join ();

	_last_seconds = j.written / j.out_rate;
	if (j.failed.load ()) {
		_error = j.write_error.empty () ? string (_("The file could not be written")) : j.write_error;
	}
	if (sf_close (j.sf) && _error.empty ()) {
		_error = _("The file could not be completed");
	}
	if (j.src) {
		src_delete (j.src);
	}

	Marks const m = j.cfg.marks;
	if (m != NoMarks && j.cfg.format == WAV && _error.empty ()) {
		bool const   hash    = m == MarkersRegionsHash || m == MarkersHash || m == RegionsHash;
		bool const   markers = m != Regions && m != RegionsHash;
		bool const   regions = m != Markers && m != MarkersHash;
		double const ratio   = j.out_rate / j.in_rate;
		vector<Cue>  cues;
		for (auto const& l : j.session->locations ()->list ()) {
			bool const range = l->is_range_marker () && !l->is_session_range ();
			bool const mark  = l->is_mark () && !l->is_xrun () && !l->is_cue_marker () && !l->is_clock_origin ();
			if (l->is_hidden () || !((range && regions) || (mark && markers)) || (hash && l->name ().compare (0, 1, "#") != 0)) {
				continue;
			}
			samplepos_t const at = l->start_sample ();
			for (auto const& s : j.all_spans) {
				if (at < s.pos || at >= s.pos + (samplepos_t)s.len) {
					continue;
				}
				/* a region ends where what was saved of it ends */
				uint64_t const in  = s.at + (at - s.pos);
				uint64_t const len = range ? std::min<uint64_t> (l->end_sample () - at, s.at + s.len - in) : 0;
				cues.push_back (Cue { (uint32_t)llrint (in * ratio), (uint32_t)llrint (len * ratio), l->name () });
			}
		}
		std::sort (cues.begin (), cues.end (), [] (Cue const& a, Cue const& b) { return a.at < b.at; });
		if (!cues.empty () && !append_cues (_path, cues)) {
			_error = _("The markers could not be written");
		}
	}
	_owner.reset ();
}

Session*
ArtesaLiveOutput::session () const
{
	return _owner ? _owner->session : 0;
}

bool
ArtesaLiveOutput::finished () const
{
	return _owner && (_owner->finish.load () || _owner->failed.load ());
}

bool
ArtesaLiveOutput::paused () const
{
	return _owner && _owner->idle.load ();
}

double
ArtesaLiveOutput::seconds () const
{
	return _owner ? _owner->saved.load () / _owner->in_rate : _last_seconds;
}

uint64_t
ArtesaLiveOutput::dropped () const
{
	return _owner ? _owner->lost.load () : 0;
}

string
ArtesaLiveOutput::path () const
{
	return _path;
}
