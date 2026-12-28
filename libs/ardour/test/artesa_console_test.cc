/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

/* Console summing against the original Airwindows plugins, and in a real session.
 *
 * Stand-alone; needs a checkout of https://github.com/airwindows/airwindows.
 * How to build and run it: see artesa_console_test.sh
 */

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <map>
#include <thread>
#include <vector>

#include <glib/gstdio.h>
#include <glibmm/fileutils.h>
#include <glibmm/miscutils.h>
#include <sndfile.h>

#include "pbd/abstract_ui.h"
#include "pbd/abstract_ui.inc.cc"
#include "pbd/file_utils.h"

#include "ardour/ardour.h"
#include "ardour/artesa_console.h"
#include "ardour/artesa_console_channel.h"
#include "ardour/automation_list.h"
#include "ardour/interthread_info.h"
#include "ardour/audio_track.h"
#include "ardour/audioengine.h"
#include "ardour/audioregion.h"
#include "ardour/filename_extensions.h"
#include "ardour/gain_control.h"
#include "ardour/io.h"
#include "ardour/location.h"
#include "ardour/port.h"
#include "ardour/pannable.h"
#include "ardour/playlist.h"
#include "ardour/region_factory.h"
#include "ardour/session.h"
#include "ardour/session_event.h"
#include "ardour/simple_export.h"
#include "ardour/source_factory.h"

using namespace ARDOUR;
using std::string;
using std::vector;

/* for VST2, the application has these */
int  vstfx_init (void*) { return 0; }
void vstfx_exit () {}

/* the plugins, see artesa_console_test_ref.cc */
struct Reference {
	virtual ~Reference () {}
	virtual void run (vector<float>& l, vector<float>& r) = 0;
	virtual void set (string const& name, float) = 0;
};
Reference* new_reference (string const&, double rate);

static int failures = 0;

static void
check (bool ok, char const* fmt, double v = 0)
{
	printf (ok ? "ok    " : "FAIL  ");
	printf (fmt, v);
	printf ("\n");
	failures += ok ? 0 : 1;
}

static double
max_diff (vector<float> const& a, vector<float> const& b, size_t from = 0)
{
	double d = 0;
	if (a.size () != b.size ()) {
		return INFINITY;
	}
	for (size_t i = from; i < a.size (); ++i) {
		d = std::max (d, (double) fabsf (a[i] - b[i]));
	}
	return d;
}

static vector<float>
noise_and_sines (int seed, size_t n, double rate, double gain)
{
	vector<float> v (n);
	unsigned      r = 1234567u * (seed + 1);
	for (size_t i = 0; i < n; ++i) {
		r = r * 1664525u + 1013904223u;
		double const t   = i / rate;
		double const env = exp (-fmod (t * (1 + 0.31 * seed), 0.5) * 8);
		v[i] = gain * (0.6 * env * sin (2 * M_PI * (55 + 41 * seed) * t) + 0.25 * sin (2 * M_PI * (900 + 311 * seed) * t) + 0.3 * env * (r / 4294967296.0 - 0.5));
	}
	return v;
}

/* ------------------------------------------------------------------------- */

typedef ArtesaConsoleParam P;

struct Values {
	Values ()
	{
		for (int p = 0; p < P::N; ++p) {
			v[p] = P::get (p).normal;
		}
	}
	float v[P::N];
};

/** what a channel does with a stereo signal, up to the summing */
static void
strip (ArtesaConsole::Model m, double sr, Values const& v, vector<float>& l, vector<float>& r)
{
	ArtesaConsoleStripDSP d;
	d.set_channels (2);
	/* odd sizes: they must not matter. Only the detector of R minds, and it gets multiples of 64 */
	for (size_t i = 0, n = 0; i < l.size (); i += n) {
		n = std::min<size_t> (l.size () - i, m == ArtesaConsole::R ? 192 : 1 + (i * 7) % 509);
		float* b[2] = {&l[i], &r[i]};
		d.run (m, sr, v.v, b, n);
	}
}

static void
test_dsp ()
{
	char const* const names[] = {"", "MC", "R", "X3"};
	for (double rate : {44100., 48000., 96000., 192000.}) {
		for (int mm = ArtesaConsole::MC; mm < ArtesaConsole::NModels; ++mm) {
			ArtesaConsole::Model const m = (ArtesaConsole::Model) mm;
			for (int channel = 1; channel >= 0; --channel) {
				for (int set = 0; set < 9; ++set) {
					double const gain = set == 1 ? 2.0 : set == 2 ? 0.2 : 0.7;
					Values       v;
					string const name = string (names[m]) + (channel ? " channel" : " buss");
					Reference*   ref  = new_reference (name, rate);
					if (set > 2) {
						srand (set * 100 + m);
						for (int p = 1; p < P::N; ++p) {
							/* the highest Q rings for minutes */
							float const x = (rand () % 1000) / 1000.f * .8f + (strstr (P::get (p).symbol, "-q") ? 0 : .1f);
							if (p == P::RComp && !channel) {
								/* on a bus the plugin measures what is still encoded, Artesa what is heard */
								continue;
							}
							if (P::available (p, m, m == ArtesaConsole::MC && !channel)) {
								v.v[p] = x;
								ref->set (P::get (p).symbol, x);
							}
						}
					}
					/* the compressor of X3 also starts with something in it, and lets go slowly */
					double const  silence = m == ArtesaConsole::X3 ? 6 : 1;
					size_t const  n = (size_t) (rate * (silence + 2)) / 1024 * 1024;
					vector<float> l = noise_and_sines (m, n, rate, gain), r = noise_and_sines (m + 5, n, rate, gain * .6);
					/* the plugins fade their controls in at first: let them do it in silence */
					for (size_t i = 0; i < rate * silence; ++i) {
						l[i] = r[i] = 0;
					}
					vector<float> a = l, b = r;

					if (channel) {
						strip (m, rate, v, a, b);
					}
					for (vector<float>* x : {&a, &b}) {
						ArtesaConsoleDSP d;
						if (channel) {
							vector<float> const y = *x;
							d.encode (m, rate, y.data (), x->data (), n);
						} else {
							d.decode (m, rate, x->data (), n, v.v[P::MCMaster]);
						}
					}
					if (!channel && m != ArtesaConsole::MC) {
						strip (m, rate, v, a, b);
					}

					ref->run (l, r);
					delete ref;
					double const err = std::max (max_diff (a, l, rate * silence), max_diff (b, r, rate * silence));
					string const what = name + " " + std::to_string ((int) rate) + " Hz, " + (set > 2 ? "settings " + std::to_string (set - 2) : "defaults, gain " + std::to_string (gain).substr (0, 3)) + ": difference to the plugin %g";
					check (err < 1e-5, what.c_str (), err);
				}
			}
		}
	}
}

/* ------------------------------------------------------------------------- */

struct TestRequest : public BaseUI::BaseRequestObject {
};

class TestUI : public AbstractUI<TestRequest>
{
public:
	TestUI () : AbstractUI<TestRequest> ("test_ui")
	{
		pthread_set_name ("test_ui_thread");
		_run_loop_thread = PBD::Thread::self ();
		set_event_loop_for_thread (this);
		SessionEvent::create_per_thread_pool ("test", 512);
	}
	void do_request (TestRequest*) {}
};

static string dir;
static double const rate = 48000;
static size_t const len  = 48000 * 4;

static string
write_wav (string const& name, vector<float> const& l, vector<float> const& r)
{
	string const path = Glib::build_filename (dir, name + ".wav");
	SF_INFO      nfo;
	memset (&nfo, 0, sizeof (nfo));
	nfo.samplerate = rate;
	nfo.channels   = 2;
	nfo.format     = SF_FORMAT_WAV | SF_FORMAT_FLOAT;
	SNDFILE* f = sf_open (path.c_str (), SFM_WRITE, &nfo);
	vector<float> x;
	for (size_t i = 0; i < l.size (); ++i) {
		x.push_back (l[i]);
		x.push_back (r[i]);
	}
	sf_writef_float (f, x.data (), l.size ());
	sf_close (f);
	return path;
}

typedef vector<vector<float>> Stereo;

static Stereo
mixdown (Session* s, string const& name)
{
	SimpleExport ex;
	ex.set_session (s);
	ex.set_preset ("11111111-2222-3333-4444-555555555555");
	ex.set_folder (dir);
	ex.set_name (name);
	ex.set_range (0, len);
	bool const ok = ex.run_export ();
	Stereo     out (2);
	SF_INFO    nfo;
	memset (&nfo, 0, sizeof (nfo));
	SNDFILE* f = sf_open (Glib::build_filename (dir, name + ".wav").c_str (), SFM_READ, &nfo);
	if (!ok || !f) {
		check (false, ("export " + name).c_str ());
		return out;
	}
	vector<float> x (nfo.frames * nfo.channels);
	sf_readf_float (f, x.data (), nfo.frames);
	sf_close (f);
	for (size_t i = 0; i < x.size (); ++i) {
		out[i % 2].push_back (x[i]);
	}
	return out;
}

static vector<float> scaled (vector<float> v, float g);

/** one side of a track or bus, from its input to the console */
static vector<float>
through (ArtesaConsole::Model m, vector<float> x, float fader, Values const& v)
{
	auto run = [&] () {
		ArtesaConsoleStripDSP d;
		d.set_channels (1);
		float* b = x.data ();
		d.run (m, rate, v.v, &b, len);
	};
	if (m != ArtesaConsole::MC) {
		run ();
	}
	x = scaled (x, fader);
	if (m == ArtesaConsole::MC) {
		run ();
	}
	return x;
}

static vector<float>
sum_up (ArtesaConsole::Model m, vector<vector<float>> const& in)
{
	ArtesaConsoleDSP bus;
	vector<float>    sum (len, 0.f), tmp (len);
	for (auto const& i : in) {
		ArtesaConsoleDSP ch;
		ch.encode (m, rate, i.data (), tmp.data (), len);
		for (size_t k = 0; k < len; ++k) {
			sum[k] += tmp[k];
		}
	}
	bus.decode (m, rate, sum.data (), len);
	return sum;
}

static vector<float>
at_master (ArtesaConsole::Model m, vector<vector<float>> const& in)
{
	vector<float> const x = sum_up (m, in);
	return m == ArtesaConsole::MC ? x : through (m, x, 1, Values ());
}

/** tracks without any setting, into the master */
static vector<float>
expect (ArtesaConsole::Model m, vector<vector<float>> const& in, vector<float> const& faders)
{
	vector<vector<float>> v;
	for (size_t i = 0; i < in.size (); ++i) {
		v.push_back (through (m, in[i], faders[i], Values ()));
	}
	return at_master (m, v);
}

static vector<float>
scaled (vector<float> v, float g)
{
	for (auto& x : v) {
		x *= g;
	}
	return v;
}

/** the largest second difference: a click */
static double
roughness (vector<float> const& v)
{
	double d = 0;
	for (size_t i = 2 + rate / 10; i < v.size (); ++i) {
		d = std::max (d, fabs ((double) v[i] - 2. * v[i - 1] + v[i - 2]));
	}
	return d;
}

static void
test_session ()
{
	AudioEngine* engine = AudioEngine::create ();
	engine->set_backend ("None (Dummy)", "Unit-Test", "");
	engine->set_sample_rate (rate);
	engine->set_buffer_size (1024);
	if (engine->start () != 0) {
		check (false, "start the engine");
		return;
	}

	BusProfile profile;
	profile.master_out_channels = 2;

	string const sdir = Glib::build_filename (dir, "session");
	Session*     s    = new Session (*engine, sdir, "session", &profile, "", false);
	engine->set_session (s);

	vector<Stereo>                      in;
	vector<std::shared_ptr<AudioTrack>> tracks;
	for (int t = 0; t < 4; ++t) {
		/* the last one is smooth, to look for clicks */
		Stereo st;
		st.push_back (noise_and_sines (2 * t, len, rate, 0.4));
		st.push_back (noise_and_sines (2 * t + 1, len, rate, 0.4));
		in.push_back (st);
		string const path = write_wav ("in" + std::to_string (t), st[0], st[1]);

		AudioTrackList atl = s->new_audio_track (2, 2, std::shared_ptr<RouteGroup> (), 1, "T" + std::to_string (t), PresentationInfo::max_order);
		std::shared_ptr<AudioTrack> tr = atl.front ();
		tr->gain_control ()->set_value (GAIN_COEFF_UNITY, PBD::Controllable::NoGroup); /* new tracks are at -18 dB */
		SourceList srcs;
		for (int c = 0; c < 2; ++c) {
			srcs.push_back (SourceFactory::createExternal (DataType::AUDIO, *s, path, c, Source::Flag (0), true, false));
		}
		PBD::PropertyList pl;
		pl.add (Properties::start, timepos_t (samplepos_t (0)));
		pl.add (Properties::length, timecnt_t (samplecnt_t (len)));
		pl.add (Properties::name, "r" + std::to_string (t));
		pl.add (Properties::whole_file, true);
		std::shared_ptr<Region>      r  = RegionFactory::create (srcs, pl);
		std::shared_ptr<AudioRegion> ar = std::dynamic_pointer_cast<AudioRegion> (r);
		ar->set_fade_in_active (false);
		ar->set_fade_out_active (false);
		tr->playlist ()->add_region (r, timepos_t (samplepos_t (0)));
		tracks.push_back (tr);
	}

	auto select = [&] (int m) { s->config.set_console_model (ArtesaConsole::id ((ArtesaConsole::Model) m)); g_usleep (600000); };
	auto column = [&] (int c) {
		return vector<vector<float>> {in[0][c], in[1][c], in[2][c], in[3][c]};
	};
	auto compare = [&] (string const& name, Stereo const& got, Stereo const& want, double tolerance = 3e-5) {
		/* the filters of ConsoleMC were at rest in one case only */
		double const e = std::max (max_diff (got[0], want[0], rate / 2), max_diff (got[1], want[1], rate / 2));
		check (e < tolerance, (name + ": difference %g").c_str (), e);
	};

	/* four tracks into the master */
	Stereo plain;
	for (int m = 0; m < ArtesaConsole::NModels; ++m) {
		select (m);
		string const n   = ArtesaConsole::label ((ArtesaConsole::Model) m);
		Stereo const got = mixdown (s, "a" + std::to_string (m));
		if (m == 0) {
			plain = got;
			Stereo sum (2, vector<float> (len, 0.f));
			for (int c = 0; c < 2; ++c) {
				for (auto const& i : in) {
					for (size_t k = 0; k < len; ++k) {
						sum[c][k] += i[c][k];
					}
				}
			}
			compare ("Off, 4 tracks", got, sum);
			continue;
		}
		compare (n + ", 4 tracks", got, Stereo {expect ((ArtesaConsole::Model) m, column (0), {1, 1, 1, 1}), expect ((ArtesaConsole::Model) m, column (1), {1, 1, 1, 1})});
		check (max_diff (got[0], plain[0]) > 1e-3, (n + " changes the mix, by %g").c_str (), max_diff (got[0], plain[0]));
	}

	/* the same once more: Off is still the same */
	select (0);
	Stereo const again = mixdown (s, "off2");
	check (max_diff (plain[0], again[0]) == 0 && max_diff (plain[1], again[1]) == 0, "Off again: identical");

	/* a track that also goes to a hardware output gets into the mix in the same way */
	select (ArtesaConsole::R);
	Stereo const r_before = mixdown (s, "r1");
	vector<string> phys;
	engine->get_physical_outputs (DataType::AUDIO, phys);
	tracks[0]->output ()->connect (tracks[0]->output ()->nth (0), phys.back ());
	g_usleep (300000);
	Stereo const r_after = mixdown (s, "r2");
	check (max_diff (r_before[0], r_after[0], rate / 2) < 1e-6, "connected to a hardware output as well: difference %g", max_diff (r_before[0], r_after[0], rate / 2));

	/* fader, and two of them by way of a bus */
	RouteList           rl  = s->new_audio_route (2, 2, std::shared_ptr<RouteGroup> (), 1, "Bus", PresentationInfo::AudioBus, PresentationInfo::max_order);
	std::shared_ptr<Route> bus = rl.front ();
	tracks[1]->gain_control ()->set_value (0.5, PBD::Controllable::NoGroup);
	for (int t = 2; t < 4; ++t) {
		tracks[t]->output ()->disconnect ();
		for (int c = 0; c < 2; ++c) {
			tracks[t]->output ()->connect (tracks[t]->output ()->nth (c), bus->input ()->nth (c)->name ());
		}
	}
	g_usleep (300000);
	for (int m = 1; m < ArtesaConsole::NModels; ++m) {
		select (m);
		Stereo want;
		for (int c = 0; c < 2; ++c) {
			ArtesaConsole::Model const mm = (ArtesaConsole::Model) m;
			Values const               d;
			vector<float> const        b = through (mm, sum_up (mm, {through (mm, in[2][c], 1, d), through (mm, in[3][c], 1, d)}), 1, d);
			want.push_back (at_master (mm, {through (mm, in[0][c], 1, d), through (mm, in[1][c], 0.5, d), b}));
		}
		compare (string (ArtesaConsole::label ((ArtesaConsole::Model) m)) + ", bus and fader", mixdown (s, "b" + std::to_string (m)), want, 6e-5);
	}

	/* mute the bus */
	select (ArtesaConsole::X3);
	bus->mute_control ()->set_value (1, PBD::Controllable::NoGroup);
	g_usleep (300000);
	{
		Stereo want;
		for (int c = 0; c < 2; ++c) {
			want.push_back (expect (ArtesaConsole::X3, {in[0][c], in[1][c]}, {1, 0.5}));
		}
		compare ("X3, muted bus", mixdown (s, "mute"), want, 6e-5);
	}
	bus->mute_control ()->set_value (0, PBD::Controllable::NoGroup);

	/* settings, of a track and of a bus; frozen; automated */
	bus->mute_control ()->set_value (0, PBD::Controllable::NoGroup);
	{
		auto set = [] (std::shared_ptr<Route> r, Values& v, int p, float x) {
			v.v[p] = x;
			r->console_channel ()->control_for (p)->set_value (x, PBD::Controllable::NoGroup);
		};
		Values t0, b;
		set (tracks[0], t0, P::MCTreble, .7f);
		set (tracks[0], t0, P::MCMidPeak, .6f);
		set (tracks[0], t0, P::RDrive, .13f);
		set (tracks[0], t0, P::RMid, .4f);
		set (tracks[0], t0, P::RHighpass, .2f);
		set (tracks[0], t0, P::XMore, .2f);
		set (tracks[0], t0, P::XHighpass, .2f);
		set (bus, b, P::MCBass, .6f);
		set (bus, b, P::RHigh, .3f);
		set (bus, b, P::XInput, .55f);
		set (bus, b, P::XLowpass, .6f);
		check (tracks[0]->console_channel ()->touched () && !tracks[1]->console_channel ()->touched (), "knows which channels are in use");

		Stereo unfrozen[ArtesaConsole::NModels];
		for (int mm = 1; mm < ArtesaConsole::NModels; ++mm) {
			ArtesaConsole::Model const m = (ArtesaConsole::Model) mm;
			select (m);
			Values const d;
			Stereo       want;
			for (int c = 0; c < 2; ++c) {
				vector<float> const x = through (m, sum_up (m, {through (m, in[2][c], 1, d), through (m, in[3][c], 1, d)}), 1, b);
				want.push_back (at_master (m, {through (m, in[0][c], 1, t0), through (m, in[1][c], 0.5, d), x}));
			}
			unfrozen[m] = mixdown (s, "c" + std::to_string (m));
			compare (string (ArtesaConsole::label (m)) + ", with settings", unfrozen[m], want, 2e-3);
		}

		/* In: off is as if nothing had been set */
		tracks[0]->console_channel ()->control_for (P::In)->set_value (0, PBD::Controllable::NoGroup);
		bus->console_channel ()->control_for (P::In)->set_value (0, PBD::Controllable::NoGroup);
		select (ArtesaConsole::R);
		{
			ArtesaConsole::Model const m = ArtesaConsole::R;
			Values const               d;
			Stereo                     want;
			for (int c = 0; c < 2; ++c) {
				vector<float> const x = through (m, sum_up (m, {through (m, in[2][c], 1, d), through (m, in[3][c], 1, d)}), 1, d);
				want.push_back (at_master (m, {through (m, in[0][c], 1, d), through (m, in[1][c], 0.5, d), x}));
			}
			compare ("switched off", mixdown (s, "in"), want, 6e-5);
		}
		tracks[0]->console_channel ()->control_for (P::In)->set_value (1, PBD::Controllable::NoGroup);
		bus->console_channel ()->control_for (P::In)->set_value (1, PBD::Controllable::NoGroup);

		for (int mm = 1; mm < ArtesaConsole::NModels; ++mm) {
			select (mm);
			InterThreadInfo itt;
			tracks[0]->freeze_me (itt);
			compare (string (ArtesaConsole::label ((ArtesaConsole::Model) mm)) + ", frozen track", mixdown (s, "f" + std::to_string (mm)), unfrozen[mm], 5e-3);
			tracks[0]->unfreeze ();
			compare (string (ArtesaConsole::label ((ArtesaConsole::Model) mm)) + ", no longer frozen", mixdown (s, "g" + std::to_string (mm)), unfrozen[mm], 5e-3);
		}

		/* automation: silent for the first half */
		select (ArtesaConsole::R);
		for (int t = 1; t < 4; ++t) {
			tracks[t]->mute_control ()->set_value (1, PBD::Controllable::NoGroup);
		}
		std::shared_ptr<AutomationControl> ac = tracks[0]->console_channel ()->control_for (P::RDrive);
		ac->alist ()->fast_simple_add (timepos_t (samplepos_t (0)), 0);
		ac->alist ()->fast_simple_add (timepos_t (samplepos_t (len / 2)), 0);
		ac->alist ()->fast_simple_add (timepos_t (samplepos_t (len / 2 + 4800)), .1);
		ac->set_automation_state (Play);
		g_usleep (200000);
		Stereo const a = mixdown (s, "auto");
		float        first = 0, second = 0;
		for (size_t i = 24000; i < len; ++i) {
			if (i < len / 2 - 2000) {
				first = std::max (first, fabsf (a[0][i]));
			} else if (i > len / 2 + 10000) {
				second = std::max (second, fabsf (a[0][i]));
			}
		}
		check (first < 1e-4 && second > .1, "automation");
		ac->set_automation_state (ARDOUR::Off);
		for (int t = 1; t < 4; ++t) {
			tracks[t]->mute_control ()->set_value (0, PBD::Controllable::NoGroup);
		}
		/* the master of MC */
		s->master_out ()->console_channel ()->control_for (P::MCMaster)->set_value (.5, PBD::Controllable::NoGroup);
		select (ArtesaConsole::MC);
		float low = 0, high = 0;
		Stereo const lower = mixdown (s, "m");
		for (float x : lower[0]) {
			low = std::max (low, fabsf (x));
		}
		for (float x : unfrozen[ArtesaConsole::MC][0]) {
			high = std::max (high, fabsf (x));
		}
		check (low > .2 * high && low < .5 * high, "ConsoleMC: master level, %g", low / high);
		s->master_out ()->console_channel ()->set_defaults ();
		check (!s->master_out ()->console_channel ()->touched (), "back to the defaults");
	}

	/* something from outside into the bus: no crash, no NaN, everything is still there */
	vector<string> cap;
	engine->get_physical_inputs (DataType::AUDIO, cap);
	bus->input ()->connect (bus->input ()->nth (0), cap.front ());
	g_usleep (300000);
	{
		Stereo const g  = mixdown (s, "ext");
		bool         ok = true;
		for (float x : g[0]) {
			ok &= std::isfinite (x);
		}
		check (ok, "with a hardware input");
	}
	bus->input ()->disconnect (bus->input ()->nth (0), cap.front ());

	/* only smooth things now: change the model all the time while exporting */
	g_usleep (300000);
	for (auto const& t : tracks) {
		t->playlist ()->clear ();
	}
	vector<float> sine (len);
	for (size_t i = 0; i < len; ++i) {
		sine[i] = 0.5 * sin (2 * M_PI * 110 * i / rate);
	}
	string const path = write_wav ("sine", sine, sine);
	for (auto const& t : tracks) {
		SourceList srcs;
		for (int c = 0; c < 2; ++c) {
			srcs.push_back (SourceFactory::createExternal (DataType::AUDIO, *s, path, c, Source::Flag (0), true, false));
		}
		PBD::PropertyList pl;
		pl.add (Properties::start, timepos_t (samplepos_t (0)));
		pl.add (Properties::length, timecnt_t (samplecnt_t (len)));
		pl.add (Properties::name, "sine");
		pl.add (Properties::whole_file, true);
		std::shared_ptr<Region> r = RegionFactory::create (srcs, pl);
		std::dynamic_pointer_cast<AudioRegion> (r)->set_fade_in_active (false);
		t->playlist ()->add_region (r, timepos_t (samplepos_t (0)));
	}
	for (auto const& t : tracks) {
		t->gain_control ()->set_value (0.25, PBD::Controllable::NoGroup);
	}
	double steady = 0;
	for (int m = 0; m < ArtesaConsole::NModels; ++m) {
		select (m);
		steady = std::max (steady, roughness (mixdown (s, "s" + std::to_string (m))[0]));
	}
	double worst = 0;
	int    changes = 0;
	for (int round = 0; round < 12; ++round) {
		std::atomic<bool> stop (false);
		std::thread       th ([&] () {
			for (int m = 1; !stop; ++m) {
				s->console ().set_model ((ArtesaConsole::Model) (m % ArtesaConsole::NModels));
				g_usleep (1500);
			}
		});
		uint32_t const before = s->console ().cycle ().epoch[0] + s->console ().cycle ().epoch[1];
		worst = std::max (worst, roughness (mixdown (s, "switch")[0]));
		stop  = true;
		th.join ();
		changes += s->console ().cycle ().epoch[0] + s->console ().cycle ().epoch[1] - before;
	}
	printf ("      %d changes; roughness %g while changing, %g without\n", changes, worst, steady);
	check (changes > 20 && worst < steady * 2.0, "no clicks when the model changes");

	/* saved with the session */
	select (ArtesaConsole::MC);
	string const control_id = tracks[0]->console_channel ()->control_for (P::RMid)->id ().to_s ();
	s->save_state ("");
	tracks.clear (); /* nothing may outlive the session */
	rl.clear ();
	bus.reset ();
	engine->remove_session ();
	delete s;
	s = new Session (*engine, sdir, "session", 0, "", false);
	engine->set_session (s);
	g_usleep (300000);
	check (s->config.get_console_model () == "console-mc" && s->console ().model () == ArtesaConsole::MC, "restored with the session");
	{
		std::shared_ptr<Route> r = s->route_by_name ("T0");
		check (r && fabsf (r->console_channel ()->value (P::RMid) - .4f) < 1e-5 && r->console_channel ()->control_for (P::RMid)->id ().to_s () == control_id, "so are the settings of a channel");
		check (r && r->console_channel ()->control_for (P::RDrive)->alist ()->size () == 3, "and their automation");
	}
	{
		Stereo const a = mixdown (s, "restored");
		check (roughness (a[0]) > 0, "reopened session is heard");
		select (0);
		check (max_diff (a[0], mixdown (s, "restored_off")[0], rate / 2) > 1e-3, "and the console is wired after loading");
	}

	engine->remove_session ();
	delete s;
	engine->stop ();
}

int
main (int argc, char** argv)
{
	dir = Glib::build_filename (Glib::get_tmp_dir (), "artesa-console-test");
	PBD::remove_directory (dir);
	g_mkdir_with_parents (dir.c_str (), 0755);

	setvbuf (stdout, 0, _IOLBF, 0);

	/* export as float */
	g_file_set_contents (Glib::build_filename (dir, "float.preset").c_str (),
	                     "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
	                     "<ExportPreset id=\"11111111-2222-3333-4444-555555555555\" name=\"float\">\n"
	                     "  <ExportFormat id=\"11111111-2222-3333-4444-666666666666\"/>\n"
	                     "  <ExportFilename><Folder relative=\"0\" path=\"/tmp\"/><Field name=\"label\" enabled=\"0\"/>"
	                     "<Field name=\"session\" enabled=\"0\"/><Field name=\"snapshot\" enabled=\"0\"/><Field name=\"timespan\" enabled=\"1\"/>"
	                     "<Field name=\"revision\" enabled=\"0\"/><Field name=\"time\" enabled=\"0\" value=\"T_None\"/>"
	                     "<Field name=\"date\" enabled=\"0\" value=\"D_None\"/></ExportFilename>\n"
	                     "</ExportPreset>\n", -1, 0);
	g_file_set_contents (Glib::build_filename (dir, "float.format").c_str (),
	                     "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
	                     "<ExportFormatSpecification name=\"float\" id=\"11111111-2222-3333-4444-666666666666\">\n"
	                     "  <Encoding id=\"F_WAV\" type=\"T_Sndfile\" extension=\"wav\" name=\"WAV\" has-sample-format=\"1\" channel-limit=\"256\"/>\n"
	                     "  <SampleRate rate=\"1\"/><SRCQuality quality=\"SRC_SincBest\"/>\n"
	                     "  <EncodingOptions><Option name=\"sample-format\" value=\"SF_Float\"/><Option name=\"dithering\" value=\"D_None\"/>"
	                     "<Option name=\"tag-metadata\" value=\"0\"/><Option name=\"tag-support\" value=\"0\"/><Option name=\"broadcast-info\" value=\"0\"/></EncodingOptions>\n"
	                     "  <Processing><Normalize enabled=\"0\" target=\"0\"/><Silence><Start><Trim enabled=\"0\"/><Add enabled=\"0\"/></Start>"
	                     "<End><Trim enabled=\"0\"/><Add enabled=\"0\"/></End></Silence></Processing>\n"
	                     "</ExportFormatSpecification>\n", -1, 0);
	g_setenv ("ARDOUR_EXPORT_FORMATS_PATH", (dir + ":" + Glib::getenv ("ARDOUR_EXPORT_FORMATS_PATH")).c_str (), 1);

	test_dsp ();

	if (!ARDOUR::init (true, "")) {
		return 2;
	}
	new TestUI;
	test_session ();

	printf ("%d failures\n", failures);
	fflush (stdout);
	_exit (failures ? 1 : 0);
}
