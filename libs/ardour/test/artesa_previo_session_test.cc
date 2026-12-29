/* Artesa: Previo in a real session: dry/wet, delta, ceiling, Match Gain, old states.
 * See artesa_previo_session_test.sh */

#include <cmath>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <limits>
#include <random>
#include <set>
#include <sstream>
#include <thread>

#include <glib/gstdio.h>
#include <glibmm/miscutils.h>
#include <glibmm/thread.h>

#include "pbd/abstract_ui.inc.cc" // instantiate template
#include "pbd/pbd.h"
#include "pbd/xml++.h"

#include "ardour/ardour.h"
#include "ardour/artesa_previo_plugin.h"
#include "ardour/audio_buffer.h"
#include "ardour/audio_track.h"
#include "ardour/audioengine.h"
#include "ardour/buffer_set.h"
#include "ardour/plugin_insert.h"
#include "ardour/plugin_manager.h"
#include "ardour/process_thread.h"
#include "ardour/session.h"

using namespace ARDOUR;
typedef std::vector<float> V;

/* for VST2, the application has these */
int  vstfx_init (void*) { return 0; }
void vstfx_exit () {}

static const char* localedir = "";
static int         failures  = 0;

/* not assert (), which an optimised build leaves out */
static void need (bool ok) { if (!ok) { printf ("FAIL   cannot go on\n"); fflush (stdout); abort (); } }

static void
check (bool ok, std::string const& what)
{
	printf ("%s  %s\n", ok ? "ok   " : "FAIL ", what.c_str ());
	failures += !ok;
}

struct Run {
	Plugin&     p;
	uint32_t    nc;
	BufferSet   bufs;
	ChanMapping map;
	samplepos_t pos = 0;

	Run (Plugin& pl, uint32_t n) : p (pl), nc (n), map (ChanCount (DataType::AUDIO, n))
	{
		bufs.ensure_buffers (ChanCount (DataType::AUDIO, 8), 8192);
		bufs.set_count (ChanCount (DataType::AUDIO, 8));
		ChanCount in (DataType::AUDIO, n), aux, out (DataType::AUDIO, n);
		if (true) {
			need (p.match_variable_io (in, aux, out));
			need (p.reconfigure_io (in, aux, out));
		}
	}
	std::vector<V> operator() (std::vector<V> const& x, uint32_t block)
	{
		std::vector<V> y (nc, V (x[0].size ()));
		for (size_t at = 0; at < x[0].size (); at += block) {
			pframes_t const n = std::min<size_t> (block, x[0].size () - at);
			for (uint32_t c = 0; c < 8; ++c) {
				float* d = bufs.get_audio (c).data ();
				for (pframes_t i = 0; i < n; ++i) { d[i] = c < nc ? x[c][at + i] : 0; }
			}
			p.connect_and_run (bufs, pos, pos + n, 1.0, map, map, n, 0);
			pos += n;
			for (uint32_t c = 0; c < nc; ++c) { memcpy (&y[c][at], bufs.get_audio (c).data (), n * sizeof (float)); }
		}
		return y;
	}
};

static std::vector<V>
sound (size_t n, int seed, uint32_t nc = 2)
{
	std::mt19937                    g (seed);
	std::normal_distribution<float> d (0, .1);
	std::vector<V>                  x (nc, V (n));
	for (size_t i = 0; i < n; ++i) {
		float const e = i % 9600 < 3000 ? 1.f : .1f;
		for (auto& c : x) { c[i] = e * d (g); }
	}
	return x;
}

static double
difference (std::vector<V> const& a, std::vector<V> const& b)
{
	double m = 0, l = 1e-30;
	for (size_t c = 0; c < a.size (); ++c) {
		for (size_t i = 0; i < a[c].size (); ++i) {
			m = std::max<double> (m, fabs (a[c][i] - b[c][i]));
			l = std::max<double> (l, fabs (a[c][i]));
		}
	}
	return m > 0 ? 20 * log10 (m / l) : -999;
}

static bool finite (std::vector<V> const& a)
{
	for (auto const& c : a) for (float f : c) { uint32_t u; memcpy (&u, &f, 4); if ((u & 0x7f800000u) == 0x7f800000u) { return false; } }
	return true;
}

struct TestRequest : public BaseUI::BaseRequestObject {};

class TestUI : public AbstractUI<TestRequest>
{
public:
	TestUI () : AbstractUI<TestRequest> ("test_ui")
	{
		_run_loop_thread = PBD::Thread::self ();
		set_event_loop_for_thread (this);
		SessionEvent::create_per_thread_pool ("test", 512);
	}
	void do_request (TestRequest*) {}
};

int
main (int argc, char** argv)
{
	setvbuf (stdout, 0, _IOLBF, 0);
	std::string const dir=argv[1];
Glib::thread_init ();
	PBD::ScopedConnectionList con;
	need (ARDOUR::init (true, localedir));
	AudioEngine* e = AudioEngine::create ();
	need (!!e->set_backend ("None (Dummy)", "Previo", ""));
	e->set_sample_rate (48000);
	e->set_buffer_size (1024);
	need (e->start () == 0);
	new TestUI;

	BusProfile profile;
	profile.master_out_channels = 2;
	Session* s = new Session (*e, dir, "previo", &profile, "", false);
	e->set_session (s);
	/* the JSFX host needs buffers of the thread */
	
	PluginInfoPtr info;
	for (auto const& i : PluginManager::instance ().artesa_plugin_info ()) { if (i->unique_id == "artesa:previo") { info = i; } }
	need (!!info);
	typedef ArtesaPrevioPlugin P;
	typedef std::vector<std::pair<int, float> > Set;
	char const* const kinds[] = { "Brit", "N-Type", "FSF", "A-Type" };
	auto make = [&] (Set const& v) { PluginPtr p = info->load (*s); for (auto const& x : v) { p->set_parameter (x.first, x.second, 0); } return p; };
	auto settle = [&] (PluginPtr p, uint32_t nc) {
		std::unique_ptr<Run> r (new Run (*p, nc));
		std::vector<V> z (nc, V (1024, 0.f));
		p->activate ();
		for (int i = 0; i < 80; ++i) { (*r) (z, 1024); g_usleep (2000); }
		return r;
	};
	auto energy = [] (V const& v, size_t from) { double e = 0; for (size_t i = from; i < v.size (); ++i) { e += v[i] * (double) v[i]; } return 10 * log10 (e / (v.size () - from) + 1e-30); };
	auto quiet = [&] (double g) { auto x = sound (24000, 3); for (auto& c : x) for (auto& v : c) { v *= g; } return x; };
	ArtesaPrevioPlugin* pp;

	/* --- half dry: nothing gets lost. Circuit has a response of its own */
	for (int kind = 0; kind < 4; ++kind) {
		double worst = 0, delta = -999;
		for (int os = 0; os < 4; ++os) for (int fir = 0; fir < 2; ++fir) {
			auto x = quiet (.003);
			double e[3];
			for (int k = 0; k < 3; ++k) {
				PluginPtr p = make ({ { P::Type, kind }, { P::Oversampling, os }, { P::Filter, fir }, { P::Mix, k == 1 ? 50 : 100 }, { P::Delta, k == 2 } });
				auto r = settle (p, 2);
				e[k] = energy ((*r) (x, 512)[0], 8000);
			}
			worst = std::max (worst, fabs (e[1] - e[0]));
			delta = std::max (delta, e[2] - e[0]);
		}
		char b[200]; snprintf (b, sizeof b, "%s, Standard: white noise loses %.3f dB at 50 %%, delta is at %.0f dB", kinds[kind], worst, delta);
		check (worst < .02 && delta < -35, b);
	}
	/* --- louder in, not quieter out, and an end */
	for (int kind = 0; kind < 4; ++kind) {
		double last = -99, drop = 0, peak = 0;
		for (int g = 0; g <= 24; g += 4) {
			PluginPtr p = make ({ { P::Type, kind }, { P::Pad, 2 }, { P::Gain, g }, { P::Oversampling, 1 } });
			auto r = settle (p, 1);
			std::vector<V> x (1, V (24000));
			for (size_t i = 0; i < x[0].size (); ++i) { x[0][i] = .25 * sin (2 * M_PI * 200 * i / 48000.); }
			auto y = (*r) (x, 512);
			double const e = energy (y[0], 9600);
			drop = std::max (drop, last - e); last = e;
			for (float v : y[0]) { peak = std::max<double> (peak, fabs (v)); }
		}
		char b[200]; snprintf (b, sizeof b, "%s, Standard: peak %.2f at most, falls %.2f dB with more gain", kinds[kind], peak, drop);
		check (peak < 1.3 && drop < .1, b);
	}
	/* --- Match Gain */
	for (int engine = 0; engine < 2; ++engine) for (int kind = 0; kind < 4; ++kind) for (int g : { 0, 18, 24 }) {
		PluginPtr p = make ({ { P::Type, kind }, { P::Engine, engine }, { P::Gain, g }, { P::Oversampling, 1 }, { P::Comp, 1 }, { P::Output, 3 }, { P::Mix, 40 } });
		pp = dynamic_cast<ArtesaPrevioPlugin*> (p.get ());
		auto r = settle (p, 2);
		std::vector<V> x (2, V (48000 * 5)); // pink, some
		std::mt19937 rg (7); std::normal_distribution<float> nd (0, 1);
		for (auto& c : x) { double a = 0, b = 0, d = 0; for (auto& v : c) { double const w = nd (rg); a = .997 * a + .03 * w; b = .96 * b + .1 * w; d = .6 * d + .3 * w; v = .35 * (a + b + d + .1 * w); } }
		pp->measure (true);
		(*r) (x, 512);
		float db = 99;
		bool const done = pp->take_match (db);
		if (done) { p->set_parameter (P::Match, db, 0); }
		/* loudness of both, measured apart from the plugin */
		p->set_parameter (P::Output, 0, 0);
		double l[2];
		for (int dry = 0; dry < 2; ++dry) {
			p->set_parameter (P::Mix, dry ? 0 : 100, 0);
			auto y = (*r) (x, 512);
			P::Loudness k; double e = 0;
			for (int c = 0; c < 2; ++c) { k = P::Loudness (); k.design (48000); memset (k.z, 0, sizeof k.z); for (size_t i = 0; i < y[c].size (); ++i) { double const v = k.weigh (0, y[c][i]); if (i > 48000) { e += v * v; } } }
			l[dry] = 10 * log10 (e);
		}
		char b[200]; snprintf (b, sizeof b, "%s, engine %d, gain %d: match %+.1f dB, then %+.2f dB from the dry sound", kinds[kind], engine, g, db, l[0] - l[1]);
		check (done && fabs (l[0] - l[1]) < .3, b);
	}
	{
		PluginPtr p = make ({ { P::Gain, 12 } });
		pp = dynamic_cast<ArtesaPrevioPlugin*> (p.get ());
		auto r = settle (p, 2);
		pp->measure (true);
		std::vector<V> z (2, V (48000 * 5, 0.f));
		(*r) (z, 512);
		float db;
		check (!pp->take_match (db) && pp->measuring () && pp->measured () == 0, "silence is not measured");
		pp->measure (false);
		check (!pp->measuring (), "a measurement can be given up");
	}
	/* --- states */
	{
		PluginPtr p = make ({ { P::Match, 4.5 }, { P::Comp, 1 }, { P::Engine, 1 } });
		XMLNode* st = &p->get_state ();
		PluginPtr q = make ({});
		q->set_state (*st, PBD::Stateful::current_state_version);
		check (q->get_parameter (P::Match) == 4.5 && q->get_parameter (P::Engine) == 1, "Match Gain is saved");
		for (auto const& c : st->children ()) { std::string y; if (c->get_property ("symbol", y) && y == "engine") { c->set_property ("value", 2.f); } if (y == "match") { c->set_property ("symbol", "none"); } }
		q->set_state (*st, PBD::Stateful::current_state_version);
		check (q->get_parameter (P::Match) == 0 && q->get_parameter (P::Engine) == 1, "an older one with Circuit HQ gets Circuit");
		q->set_parameter (P::Engine, 0, 0);
		q->set_parameter (P::Engine, 2, 0);
		check (q->get_parameter (P::Engine) == 1, "its control, too");
	}
	printf (failures ? "%d failures\n" : "all fine\n", failures);
	fflush (stdout);
	_exit (failures ? 1 : 0);
}
