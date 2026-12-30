/* Artesa: Prensa in a real session: random settings, latency, delta, bypass, blocks, Match, sessions.
 * See artesa_prensa_test.sh */

#include <cmath>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <limits>
#include <random>
#include <set>
#include <string>
#include <thread>

#include <glib/gstdio.h>
#include <glibmm/miscutils.h>
#include <glibmm/thread.h>

#include "pbd/abstract_ui.inc.cc" // instantiate template
#include "pbd/pbd.h"
#include "pbd/xml++.h"

#include "ardour/ardour.h"
#include "ardour/artesa_prensa_plugin.h"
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

typedef std::vector<V> VV;

/** drums and a tone: loud and soft, bass and treble, left and right not the same */
static VV
sound (size_t n, int seed, uint32_t nc = 2)
{
	std::mt19937 g (seed);
	VV           x (nc, V (n));
	for (size_t i = 0; i < n; ++i) {
		double const t = fmod (i / 48000., .35), z = g () / 2147483648. - 1;
		double const l = .7 * exp (-t / .07) * (.7 * sin (408 * t) + .3 * z) + .12 * sin (i * .05) + .05 * sin (i * .9);
		x[0][i]        = l;
		if (nc > 1) { x[1][i] = .8 * l + .08 * sin (i * .031 + 1); }
	}
	return x;
}

static double db (double v) { return v > 0 ? 20 * log10 (v) : -999; }

/** the largest of a - b * sign, with b later by some samples */
static double
residual (VV const& a, VV const& b, double sign = 1, size_t late = 0, size_t from = 0)
{
	double m = 0;
	for (size_t c = 0; c < a.size (); ++c) {
		for (size_t i = std::max (from, late); i < a[c].size (); ++i) { m = std::max<double> (m, fabs (a[c][i] - sign * b[c][i - late])); }
	}
	return db (m);
}

static VV
sum (VV const& a, VV const& b)
{
	VV r (a);
	for (size_t c = 0; c < a.size (); ++c) { for (size_t i = 0; i < a[c].size (); ++i) { r[c][i] += b[c][i]; } }
	return r;
}

static double
power (VV const& a, size_t from, size_t to)
{
	double p = 0;
	for (auto const& c : a) { for (size_t i = from; i < to; ++i) { p += c[i] * (double) c[i]; } }
	return 10 * log10 (p / ((to - from) * a.size ()) + 1e-30);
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

static std::string
state_of (Plugin& p)
{
	XMLNode*    s = &p.get_state ();
	XMLNode*    c = s->child ("PrensaState");
	std::string r;
	if (c) {
		c->get_property ("match", r);
		r = "match " + r + ": ";
		for (auto const& i : c->children ()) { std::string v; if (i->get_property ("value", v)) { r += v + " "; } }
	}
	delete s;
	return r;
}

static int P (const char* id) { int const p = ArtesaPrensa::find_param (id); need (p >= 0); return p; }
static void put (Plugin& p, const char* id, float v) { p.set_parameter (P (id), v, 0); }
static ArtesaPrensaPlugin& prensa (PluginPtr const& p) { return *std::dynamic_pointer_cast<ArtesaPrensaPlugin> (p); }

int
main (int argc, char** argv)
{
	setvbuf (stdout, 0, _IOLBF, 0);
	std::string const dir   = argv[1];
	int const         cases = atoi (argv[2]), rate = atoi (argv[3]);
	std::string const dump  = argc > 4 ? argv[4] : "";
	char              t[300];

	Glib::thread_init ();
	need (ARDOUR::init (true, localedir));
	AudioEngine* e = AudioEngine::create ();
	need (!!e->set_backend ("None (Dummy)", "Prensa", ""));
	e->set_sample_rate (rate);
	e->set_buffer_size (1024);
	need (e->start () == 0);
	new TestUI;

	BusProfile profile;
	profile.master_out_channels = 2;
	Session* s = new Session (*e, dir, "prensa", &profile, "", false);
	e->set_session (s);
	ProcessThread* pt = new ProcessThread;
	pt->get_buffers ();
	printf ("session at %g Hz\n", (double) s->nominal_sample_rate ());
	need ((int) e->sample_rate () == rate);

	PluginInfoPtr info;
	for (auto const& i : PluginManager::instance ().artesa_plugin_info ()) { if (i->unique_id == "artesa:prensa") { info = i; } }
	check (!!info, "the plugin manager knows Prensa");
	auto make = [&] () { return info->load (*s); };
	std::vector<ArtesaPrensa::Param> const& ps (ArtesaPrensa::params ());

	/* --- parameters */
	{
		PluginPtr    p = make ();
		bool         ok = true, texts = true;
		std::mt19937 g (3);
		for (uint32_t i = 0; i < p->parameter_count (); ++i) {
			ParameterDescriptor d;
			p->get_parameter_descriptor (i, d);
			float const v = p->get_parameter (i);
			if (d.label.empty () || !(v >= d.lower && v <= d.upper) || v != p->default_value (i)) { ok = false; printf ("  %u %s %g\n", i, d.label.c_str (), v); }
			for (int k = 0; k < 200; ++k) {
				float const       x = ps[i].value (g () / 4294967296.);
				std::string const a = ps[i].print (x);
				float             y = -1;
				if (ps[i].kind != ArtesaPrensa::Param::Dial) { continue; }
				if (!ps[i].parse (a, y) || (ps[i].print (y) != a && fabsf (y - x) > .006 * fabsf (x)) || fabsf (ps[i].value (ps[i].position (x)) - x) > 1e-3 * (ps[i].upper - ps[i].lower)) { texts = false; printf ("  %s: %g is %s is %g\n", ps[i].label.c_str (), x, a.c_str (), y); }
			}
		}
		check (ok, "parameters: " + std::to_string (p->parameter_count ()) + ", all with a name and a default within their range");
		std::set<Evoral::Parameter> const au = p->automatable ();
		check (au.size () == ps.size () - 1 && !au.count (Evoral::Parameter (PluginAutomation, 0, P ("os"))), "everything but Oversampling can be automated");
		check (texts, "each value, written and read again, is the same");
		float v;
		check (ps[P ("sclpf")].parse ("5", v) && v == 5000 && ps[P ("fet_atk")].parse ("200", v) && fabsf (v - .2f) < 1e-6 && ps[P ("makeup")].parse ("-3,5", v) && v == -3.5f && ps[P ("cl_rel")].parse ("1.2 s", v) && fabsf (v - 1200) < .01 && !ps[P ("thr")].parse ("abc", v), "what a person types");

		/* before it is turned on */
		p = make ();
		Run r (*p, 2);
		VV const x = sound (4096, 1);
		check (residual (r (x, 512), x) == -999 && p->signal_latency () == 0 && !prensa (p).engine (), "never turned on: the sound goes through, no latency, no engine");
	}

	/* --- random settings */
	{
		std::mt19937 g (rate);
		auto rnd = [&] () { return g () / 4294967296.; };
		int  bad_latency = 0, bad_delta = 0, bad_bypass = 0, bad_block = 0, bad_new = 0, bad_finite = 0;
		double worst_delta = -999, worst_block = -999, worst_bypass = -999, worst_new = -999;
		for (int k = 0; k < cases; ++k) {
			V v;
			for (auto const& p : ps) { v.push_back (p.value (rnd ())); }
			v[P ("mode")] = k % 9; v[P ("os")] = (k / 9) % 4;
			v[P ("listen")] = v[P ("delta")] = v[P ("bypass")] = 0; v[P ("match")] = 0;
			for (const char* id : { "thr", "s_thr" }) { v[P (id)] = -40 * rnd (); }
			bool const limiter = k % 9 == ArtesaPrensa::Brickwall;
			auto with = [&] (std::vector<std::pair<const char*, float> > const& more) {
				PluginPtr p = make ();
				for (size_t i = 0; i < v.size (); ++i) { p->set_parameter (i, v[i], 0); }
				for (auto const& i : more) { put (*p, i.first, i.second); }
				p->activate ();
				return p;
			};
			VV const    x = sound (rate, k);
			PluginPtr   a = with ({});
			size_t const lat = a->signal_latency ();
			Run         ra (*a, 2);
			VV const    ya = ra (x, 512);
			bad_finite += !finite (ya);

			/* the latency: of a click, with nothing to compress */
			{
				PluginPtr p = with ({ { "thr", 0 }, { "s_thr", 0 }, { "bw_thr", 0 }, { "bw_ceil", 0 }, { "makeup", 0 }, { "s_makeup", 0 }, { "drive", 0 }, { "s_drive", 0 }, { "ds_ahp", 0 }, { "s_ds_ahp", 0 }, { "mix", 1 } });
				Run r (*p, 2); VV c (2, V (4096, 0.f)); c[0][1000] = c[1][1000] = .01f;
				VV const y = r (c, 256); size_t at = 0;
				for (size_t i = 0; i < 4096; ++i) { if (fabsf (y[0][i]) > fabsf (y[0][at])) { at = i; } }
				if (at - 1000 != (size_t) p->signal_latency ()) { ++bad_latency; printf ("  case %d: says %d, is %d\n", k, (int) p->signal_latency (), (int) at - 1000); }
			}
			/* output + delta = input, without what comes after the compressor. The limiter is compared with its own raised input */
			if (!limiter) {
				PluginPtr d = with ({ { "delta", 1 }, { "makeup", 0 }, { "s_makeup", 0 }, { "mix", 1 } }), o = with ({ { "makeup", 0 }, { "s_makeup", 0 }, { "mix", 1 } });
				Run rd (*d, 2), ro (*o, 2);
				double const q = residual (sum (rd (x, 512), ro (x, 512)), x, 1, lat, rate / 10);
				worst_delta = std::max (worst_delta, q); bad_delta += q > -110;
			}
			{
				PluginPtr b = with ({ { "bypass", 1 } }); Run rb (*b, 2);
				double const q = residual (rb (x, 512), x, 1, lat);
				worst_bypass = std::max (worst_bypass, q); bad_bypass += q > -140;
			}
			for (uint32_t block : { 64, 37, 1024, 8192 }) {
				PluginPtr b = with ({}); Run rb (*b, 2);
				double const q = residual (rb (x, block), ya);
				worst_block = std::max (worst_block, q); bad_block += q > -120;
			}
			/* off and on again, or a jump in the song: as a new one, with nothing of before */
			a->flush ();
			double const q = residual (ra (x, 512), ya);
			worst_new = std::max (worst_new, q); bad_new += q > -110;

			if (!dump.empty ()) {
				/* with a change of all dials in the middle, and the sidechain */
				FILE* f = fopen ((dump + "/" + std::to_string (rate) + "-" + std::to_string (k)).c_str (), "wb"); need (f);
				V v2 (v);
				for (size_t i = 0; i < v.size (); ++i) { if (ps[i].kind == ArtesaPrensa::Param::Dial) { v2[i] = ps[i].value (rnd ()); } }
				PluginPtr p = with ({});
				int32_t const h[4] = { rate, (int32_t) v.size (), (int32_t) x[0].size (), 512 };
				fwrite (h, 4, 4, f); fwrite (&v[0], 4, v.size (), f); fwrite (&v2[0], 4, v.size (), f);
				for (auto const& c : x) { fwrite (&c[0], 4, c.size (), f); }
				Run r (*p, 2);
				VV y (2, V (x[0].size ()));
				bool changed = false;
				for (size_t at = 0; at + 512 <= x[0].size (); at += 512) {
					if (at > x[0].size () / 2 && !changed) { changed = true; for (size_t i = 0; i < v.size (); ++i) { p->set_parameter (i, v2[i], 0); } }
					VV const z = r ({ V (&x[0][at], &x[0][at] + 512), V (&x[1][at], &x[1][at] + 512) }, 512);
					for (int c = 0; c < 2; ++c) { std::copy (z[c].begin (), z[c].end (), &y[c][at]); }
				}
				for (auto const& c : y) { fwrite (&c[0], 4, c.size (), f); }
				fclose (f);
			}
		}
		snprintf (t, sizeof t, "%d random settings: finite", cases); check (!bad_finite, t);
		check (!bad_latency, "the latency is what it says");
		snprintf (t, sizeof t, "output and delta add up to the input (worst %.1f dBFS)", worst_delta); check (!bad_delta, t);
		snprintf (t, sizeof t, "bypass is the input (worst %.1f dBFS)", worst_bypass); check (!bad_bypass, t);
		snprintf (t, sizeof t, "the same in blocks of 64, 37, 1024 and 8192 (worst %.1f dBFS)", worst_block); check (!bad_block, t);
		snprintf (t, sizeof t, "after a jump it sounds as a new one (worst %.1f dBFS)", worst_new); check (!bad_new, t);
	}

	/* --- every control does something, through the plugin */
	{
		static const char* const own[] = { "cl_", "fet_", "di_", "op_", "bus_", "ds_", "bw_", "mu_", "gl_" };
		int n = 0; std::string dead;
		VV const x = sound (rate * 2, 5);
		for (size_t i = 0; i < ps.size (); ++i) {
			bool const        side = ps[i].id.compare (0, 2, "s_") == 0;
			std::string const id   = side ? ps[i].id.substr (2) : ps[i].id;
			int               mode = ArtesaPrensa::Fet;
			for (int m = 0; m < 9; ++m) { if (id.compare (0, strlen (own[m]), own[m]) == 0) { mode = m; } }
			VV y[2];
			for (int h = 0; h < 2; ++h) {
				PluginPtr p = make ();
				put (*p, "mode", mode); put (*p, "thr", -30); put (*p, "s_thr", -30); put (*p, "bw_thr", -14); put (*p, "link", 0); put (*p, "chan", side ? 3 : 0);
				if (id == "bw_rel") { put (*p, "bw_auto", 0); }
				if (id == "ds_dist") { put (*p, "drive", 12); put (*p, "s_drive", 12); }
				p->set_parameter (i, h ? ps[i].upper : ps[i].lower, 0);
				p->activate ();
				Run r (*p, 2); y[h] = r (x, 512);
			}
			++n;
			if (residual (y[0], y[1], 1, 0, rate / 4) - power (y[0], 0, rate) < -60) { dead += ps[i].id + " "; }
		}
		check (dead.empty (), "each of the " + std::to_string (n) + " controls changes the sound " + dead);
	}

	/* --- mono, rubbish */
	{
		PluginPtr a = make (), b = make ();
		for (auto const& p : { a, b }) { put (*p, "thr", -30); p->activate (); }
		Run ra (*a, 1), rb (*b, 2);
		VV const m = sound (24000, 3, 1), st = { m[0], m[0] };
		VV const ya = ra (m, 512), yb = rb (st, 512);
		check (residual ({ yb[0] }, ya) == -999, "mono sounds as one side of stereo");
		VV bad = sound (4096, 4, 1);
		bad[0][100] = std::numeric_limits<float>::infinity (); bad[0][200] = std::nanf ("");
		check (finite (ra (bad, 512)) && finite (ra (m, 512)), "inf and NaN do not get in");
	}

	/* --- another oversampling while it plays */
	{
		PluginPtr a = make ();
		put (*a, "mode", ArtesaPrensa::Clean); a->activate ();
		Run ra (*a, 2);
		VV x (2, V (1024));
		double peak = 0, step = 0, jump = 0; float last = 0; int at = 0; bool ok = true; size_t n = 0;
		for (int k = 0; k < 200; ++k) {
			for (int i = 0; i < 1024; ++i) { x[0][i] = x[1][i] = .3 * sin (2 * M_PI * 100 * n++ / rate); }
			if (k == 50) { put (*a, "os", 3); }
			if (k == 125) { put (*a, "os", 0); }
			VV const y = ra (x, 1024); ok &= finite (y);
			for (float f : y[0]) { step = fabsf (f - last); last = f; peak = std::max<double> (peak, fabsf (f)); if (++at > 4096) { jump = std::max (jump, step); } }
			g_usleep (1024 * 1000000ll / rate); /* as fast as it sounds */
		}
		double const normal = .3 * 2 * M_PI * 100 / rate;
		snprintf (t, sizeof t, "oversampling changed while it plays: latency %d at 1x, largest step %.2f times that of the tone", (int) a->signal_latency (), jump / normal);
		check (ok && a->signal_latency () == 0 && jump < 4 * normal && peak < .32, t);
	}

	/* --- Match */
	{
		PluginPtr a = make ();
		put (*a, "mode", ArtesaPrensa::Distressor); put (*a, "thr", -36); put (*a, "match", 1); a->activate ();
		Run ra (*a, 2);
		VV const x = sound (rate * 6, 8);
		VV const y = ra (x, 512);
		size_t const l = a->signal_latency ();
		double const off = power (y, rate * 4 + l, x[0].size ()) - power (x, rate * 4, x[0].size () - l);
		ArtesaPrensaPlugin::EnginePtr en = prensa (a).engine ();
		snprintf (t, sizeof t, "Match: measured %u time, the output is %+.2f dB from the input", en->measured (), off);
		check (en->measured () == 1 && fabs (off) < 1.5, t);
		std::string const st = state_of (*a);
		XMLNode* n = &a->get_state ();
		PluginPtr b = make (); b->set_state (*n, PBD::Stateful::current_state_version); delete n; b->activate ();
		a->flush ();
		Run rb (*b, 2);
		check (state_of (*b) == st && residual (ra (x, 512), rb (x, 512)) < -110 && prensa (b).engine ()->measured () == 0, "and saved: the same sound, without measuring again");
		check (!en->match_stale (&prensa (a).values ()[0]), "it is for these settings");
		put (*a, "thr", -20);
		check (en->match_stale (&prensa (a).values ()[0]), "and no longer when they change");
		put (*a, "os", 3); ra (sound (4096, 1), 512); g_usleep (400000); ra (sound (4096, 1), 512);
		check (prensa (a).engine () != en && prensa (a).engine ()->match_state () == en->match_state (), "another oversampling keeps the gain");
	}

	/* --- saving and changing while it plays, from other threads */
	{
		PluginPtr a = make (), b = make ();
		for (auto const& p : { a, b }) { put (*p, "thr", -30); put (*p, "match", 1); p->activate (); }
		Run ra (*a, 2), rb (*b, 2);
		std::atomic<bool> stop (false);
		int saves = 0;
		std::thread th ([&] { while (!stop) { state_of (*a); ++saves; g_usleep (500); } });
		VV const x = sound (rate * 10, 9);
		VV const ya = ra (x, 128);
		stop = true; th.join ();
		check (residual (rb (x, 128), ya) == -999, "saved " + std::to_string (saves) + " times while it played: the sound does not change");

		stop = false;
		std::thread t2 ([&] { std::mt19937 r (1); while (!stop) { int const p = r () % ps.size (); a->set_parameter (p, ps[p].value (r () / 4294967296.), 0); g_usleep (300); } });
		std::thread t3 ([&] { while (!stop) { XMLNode* n = &a->get_state (); a->set_state (*n, PBD::Stateful::current_state_version); delete n; prensa (a).engine ()->measure_match (); prensa (a).engine ()->meters (); g_usleep (3000); } });
		std::thread t4 ([&] { while (!stop) { a->activate (); a->flush (); g_usleep (20000); } });
		bool f = true; double peak = 0;
		for (int k = 0; k < 3; ++k) { VV const y = ra (x, 128); f &= finite (y); for (float q : y[0]) { peak = std::max<double> (peak, fabsf (q)); } }
		stop = true; t2.join (); t3.join (); t4.join ();
		snprintf (t, sizeof t, "random changes, states and new engines while it plays: finite, peak %.1f dBFS", db (peak));
		check (f && peak < 1000, t);
		for (int k = 0; k < 50; ++k) { PluginPtr q = make (); q->activate (); put (*q, "os", k % 4); } /* deleted while its engine is wanted */
	}

	/* --- the sidechain */
	{
		PluginPtr a = make ();
		check (a->input_streams ().n_audio () == 4 && !a->describe_io_port (DataType::AUDIO, true, 1).is_sidechain && a->describe_io_port (DataType::AUDIO, true, 2).is_sidechain,
		       "a stereo sidechain: " + a->describe_io_port (DataType::AUDIO, true, 2).name);
		put (*a, "mode", ArtesaPrensa::Clean); put (*a, "thr", -30); put (*a, "ext", 1); a->activate ();
		Run  r (*a, 2);
		auto level = [&] (float key, int connect) {
			ChanMapping in (ChanCount (DataType::AUDIO, 2)), out (ChanCount (DataType::AUDIO, 2));
			if (connect > 0) { in.set (DataType::AUDIO, 2, 4); }
			if (connect > 1) { in.set (DataType::AUDIO, 3, 5); }
			float p = 0;
			for (int k = 0; k < 200; ++k) {
				for (int i = 0; i < 1024; ++i) { for (int c = 0; c < 2; ++c) { r.bufs.get_audio (c).data ()[i] = .1f; r.bufs.get_audio (4 + c).data ()[i] = key * (i & 32 ? 1 : -1); } }
				a->connect_and_run (r.bufs, r.pos, r.pos + 1024, 1.0, in, out, 1024, 0); r.pos += 1024;
				p = r.bufs.get_audio (0).data ()[1023];
			}
			return db (p / .1);
		};
		double const loud = level (.5, 2), one = level (.5, 1), soft = level (.001, 2), none = level (.5, 0);
		snprintf (t, sizeof t, "a loud key %.1f dB, in mono %.1f, a soft one %.1f, not connected %.1f", loud, one, soft, none);
		check (loud < -10 && fabs (one - loud) < .1 && fabs (soft) < .1 && fabs (none) < .1, t);
	}

	/* --- presets and copies */
	{
		PluginPtr a = make ();
		put (*a, "thr", -43.21f); put (*a, "mode", 1); put (*a, "match", 1); a->activate ();
		Run ra (*a, 2); ra (sound (rate * 5, 2), 512);
		check (prensa (a).engine ()->match_state () != "", "Match has measured");
		Plugin::PresetRecord r = a->save_preset ("prensa test");
		PluginPtr b = make ();
		check (r.valid && b->load_preset (r) && fabsf (b->get_parameter (P ("thr")) + 43.21f) < .001 && b->get_parameter (P ("mode")) == 1, "a preset, saved and loaded");
		check (state_of (*b).compare (0, 8, "match : ") == 0, "without the gain that Match found for other music");
		a->remove_preset ("prensa test");
		ArtesaPrensaPlugin c (prensa (a));
		check (state_of (*a) == state_of (c) && c.get_parameter (P ("mode")) == 1, "a copy has the same state");
		XMLNode n ("artesafx"); XMLNode* ch = new XMLNode ("PrensaState"); n.add_child_nocopy (*ch); ch->set_property ("match", std::string ("junk 7 7 7 7 7"));
		for (auto const& i : { std::make_pair ("thr", "nan"), std::make_pair ("mode", "77"), std::make_pair ("nothing", "1"), std::make_pair ("drive", "-1e30") }) { XMLNode* q = new XMLNode ("Control"); q->set_property ("id", std::string (i.first)); q->set_property ("value", std::string (i.second)); ch->add_child_nocopy (*q); }
		b->set_state (n, PBD::Stateful::current_state_version); b->activate (); Run rb (*b, 2);
		check (finite (rb (sound (4096, 1), 512)) && b->get_parameter (P ("mode")) == ArtesaPrensa::Distressor, "a broken state gives the defaults");
	}

	/* --- new tracks */
	for (int nc = 1; nc <= 2; ++nc) {
		std::list<std::shared_ptr<AudioTrack> > l = s->new_audio_track (nc, 2, 0, 1, "New", PresentationInfo::max_order, Normal, true);
		std::shared_ptr<Route> r = l.front ();
		std::string            what;
		bool                   off = true;
		for (uint32_t i = 0; auto p = r->nth_plugin (i); ++i) {
			std::shared_ptr<PluginInsert> q = std::dynamic_pointer_cast<PluginInsert> (p);
			what += q->plugin ()->unique_id () + " ";
			off &= !q->enabled () && q->signal_latency () == 0 && !q->sidechain_input ();
		}
		check (what == "artesa:previo artesa:cincel artesa:prensa " && off, "a new track of " + std::to_string (nc) + ": Previo, Cincel and Prensa, turned off");
		std::shared_ptr<PluginInsert> q = std::dynamic_pointer_cast<PluginInsert> (r->nth_plugin (2));
		check (!prensa (q->plugin ()).engine (), "and Prensa has no engine yet");
		put (*q->plugin (), "thr", -32.1f);
		std::shared_ptr<Plugin> c = PlugInsertBase::plugin_factory (q->plugin ());
		check (c && fabsf (c->get_parameter (P ("thr")) + 32.1f) < .001, "an insert can make another one of it");
		RouteList d = s->new_route_from_template (1, PresentationInfo::max_order, r->get_template (), "Copy", NewPlaylist);
		uint32_t n = 0;
		while (!d.empty () && d.front ()->nth_plugin (n)) { ++n; }
		check (n == 3, "a copy of the track has them once");
		q->activate ();
		g_usleep (200000);
		check (q->enabled () && q->get_count () == 1 && q->signal_latency () > 0, "Prensa, turned on there: latency " + std::to_string (q->signal_latency ()));
	}

	/* --- in a track, saved with the session */
	{
		std::list<std::shared_ptr<AudioTrack> > l = s->new_audio_track (2, 2, 0, 1, "Prensa", PresentationInfo::max_order, Normal, true);
		std::shared_ptr<Route> r = l.front ();
		std::shared_ptr<PluginInsert> pi (new PluginInsert (*s, *s, make ()));
		check (r->add_processor (pi, PreFader, 0, true) == 0 && pi->enabled (), "in a stereo track, turned on");
		check (pi->sidechain_input_pins ().n_audio () == 2 && r->add_sidechain (pi) && pi->sidechain_input ()->n_ports ().n_audio () == 2, "its sidechain can be added: 2 channels");
		put (*pi->plugin (), "thr", -27.7f); put (*pi->plugin (), "mode", ArtesaPrensa::Brickwall); put (*pi->plugin (), "s_cl_rel", 777);
		g_usleep (500000);
		samplecnt_t const lat = pi->signal_latency ();
		check (fabs (lat - rate * .005) <= 1, "Brickwall: the track knows the latency, " + std::to_string (lat) + " samples");
		prensa (pi->plugin ()).engine ()->set_match_state ("6 -512 99 3 250 7 ");
		std::string const before = state_of (*pi->plugin ());
		pi->deactivate (); g_usleep (100000); pi->activate (); g_usleep (100000);
		check (before == state_of (*pi->plugin ()) && pi->signal_latency () == lat, "off and on again: nothing is lost");
		s->save_state ("");
		pi.reset (); r.reset (); l.clear ();
		e->remove_session (); delete s;
		g_usleep (300000);

		s = new Session (*e, dir, "prensa", 0, "", false);
		e->set_session (s);
		bool found = false;
		for (auto const& rt : *s->get_routes ()) {
			for (uint32_t i = 0; auto p = rt->nth_plugin (i); ++i) {
				std::shared_ptr<PluginInsert> q = std::dynamic_pointer_cast<PluginInsert> (p);
				if (q && q->plugin ()->unique_id () == "artesa:prensa" && fabsf (q->plugin ()->get_parameter (P ("thr")) + 27.7f) < .001) {
					found = true;
					g_usleep (300000);
					check (q->enabled () && q->signal_latency () == lat, "the session, opened again, has it turned on, with the same latency");
					check (before == state_of (*q->plugin ()), "and with the same state, Match too");
					if (before != state_of (*q->plugin ())) { printf ("%s\n%s\n", before.c_str (), state_of (*q->plugin ()).c_str ()); }
				}
			}
		}
		check (found, "it is in the session");
		e->remove_session (); delete s;
	}
	info.reset ();
	printf (failures ? "%d FAILED\n" : "all fine\n", failures);
	fflush (stdout);
	_exit (failures ? 1 : 0);
}
