/* Artesa: Cincel in a real session, against Cincel.jsfx in Artesa's own JSFX host.
 * See artesa_cincel_test.sh */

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
#include "ardour/artesa_cincel_plugin.h"
#include "ardour/artesa_cincel_window.h"
#include "ardour/audio_buffer.h"
#include "ardour/audio_track.h"
#include "ardour/audioengine.h"
#include "ardour/buffer_set.h"
#include "ardour/jsfx_plugin.h"
#include "ardour/plugin_insert.h"
#include "ardour/plugin_manager.h"
#include "ardour/process_thread.h"
#include "ardour/session.h"

#include "ysfx.h"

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
		if (dynamic_cast<ArtesaCincelPlugin*> (&p)) {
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

/* the state of the JSFX, as that of the plugin */
static void
transfer (Plugin& from, Plugin& to)
{
	XMLNode* s  = &from.get_state ();
	XMLNode* js = s->child ("JSFXState");
	need (js);
	XMLNode  n ("artesafx");
	XMLNode* c = new XMLNode ("CincelState");
	for (auto const& i : js->children ()) { c->add_child_copy (*i); }
	n.add_child_nocopy (*c);
	need (to.set_state (n, PBD::Stateful::current_state_version) == 0);
	delete s;
}

static std::string
state_of (Plugin& p, const char* node)
{
	XMLNode*    s = &p.get_state ();
	XMLNode*    c = s->child (node);
	std::string r;
	std::map<int, std::string> sliders; // the JSFX host has its own order
	if (c) {
		for (auto const& i : c->children ()) {
			std::string v;
			int         ix;
			if (i->get_property ("value", v) && i->get_property ("index", ix)) { sliders[ix] = v; } else { r += i->child_content (); }
		}
	}
	for (auto i = sliders.rbegin (); i != sliders.rend (); ++i) { r = i->second + " " + r; }
	delete s;
	return r;
}

/** Shows where two states are not the same. Opening a state makes the sliders again from the 32 bit numbers
 * in it, as the JSFX does, so they can change in the 8th digit. */
static bool
alike (std::string const& a, std::string const& b, int except = -1)
{
	if (a == b) { return true; }
	std::istringstream x (a), y (b);
	std::string        i, j;
	int                n = 0, shown = 0;
	while (x >> i && y >> j) {
		if (i != j && i.size () < 60 && fabs (atof (i.c_str ()) - atof (j.c_str ())) < 1e-6) { continue; }
		if (i != j && shown < 8) {
			if (i.size () < 60) {
				++shown; printf ("  value %d: %s, %s\n", n, i.c_str (), j.c_str ()); continue; }
			gsize l, m;
			float* f = (float*) g_base64_decode (i.c_str (), &l); float* g = (float*) g_base64_decode (j.c_str (), &m);
			
			for (gsize k = 0, c = 0; k < std::min (l, m) / 4 && c < 12; ++k) { if ((int) k != except && memcmp (&f[k], &g[k], 4)) {
				if (c == 0) { ++shown; }
				 printf ("    %d: %.9g, %.9g\n", (int) k, f[k], g[k]); ++c; } }
			g_free (f); g_free (g);
		}
		++n;
	}
	return shown == 0;
}

static int P (int slider) { int const p = ArtesaCincelPlugin::parameter_of_slider (slider); need (p >= 0); return p; }

int
main (int argc, char** argv)
{
	setvbuf (stdout, 0, _IOLBF, 0);
	std::string const jsfx = argv[1], dir = argv[2];
	int const         cases = argc > 3 ? atoi (argv[3]) : 12;

	Glib::thread_init ();
	PBD::ScopedConnectionList con;
	need (ARDOUR::init (true, localedir));
	AudioEngine* e = AudioEngine::create ();
	need (!!e->set_backend ("None (Dummy)", "Cincel", ""));
	e->set_sample_rate (48000);
	e->set_buffer_size (1024);
	need (e->start () == 0);
	new TestUI;

	BusProfile profile;
	profile.master_out_channels = 2;
	Session* s = new Session (*e, dir, "cincel", &profile, "", false);
	e->set_session (s);
	/* the JSFX host needs buffers of the thread */
	ProcessThread* pt = new ProcessThread;
	pt->get_buffers ();
	printf ("session at %g Hz\n", (double) s->nominal_sample_rate ());

	PluginInfoPtr info;
	for (auto const& i : PluginManager::instance ().artesa_plugin_info ()) { if (i->unique_id == "artesa:cincel") { info = i; } }
	check (!!info, "the plugin manager knows Cincel");
	PluginPtr np = info->load (*s);

	/* --- parameters */
	{
		bool ok = true;
		for (uint32_t i = 0; i < np->parameter_count (); ++i) {
			ParameterDescriptor d;
			np->get_parameter_descriptor (i, d);
			float const v = np->get_parameter (i);
			if (d.label.empty () || !(v >= d.lower && v <= d.upper) || v != np->default_value (i)) { ok = false; printf ("  %u %s %g\n", i, d.label.c_str (), v); }
		}
		check (ok, "parameters: " + std::to_string (np->parameter_count ()) + ", all with a name and a default within their range");
		ParameterDescriptor d;
		np->get_parameter_descriptor (P (21), d); printf ("       %s: %g..%g, default %g\n", d.label.c_str (), d.lower, d.upper, d.normal);
		np->get_parameter_descriptor (P (23), d); printf ("       %s: %g..%g, default %g\n", d.label.c_str (), d.lower, d.upper, d.normal);
	}

	/* --- the same sound as the JSFX */
	std::mt19937 g (5);
	auto rnd = [&] (double a, double b) { return std::uniform_real_distribution<double> (a, b) (g); };
	auto pick = [&] (int n) { return (int) (g () % n); };
	int same = 0, same_state = 0, same_latency = 0;
	double worst = -999;
	JSFXPlugin* js = new JSFXPlugin (*e, *s, jsfx, Glib::path_get_dirname (jsfx));
	js->activate ();
	std::map<int, int> jp; // slider: parameter of the JSFX, in order of number
	{
		XMLNode* st = &js->get_state (); int k = 0;
		for (auto const& i : st->child ("JSFXState")->children ()) { int ix; if (i->name () == "Slider" && i->get_property ("index", ix)) { jp[ix + 1] = k++; } }
		delete st;
	}
	for (int k = 0; k < cases; ++k) {
		std::vector<std::pair<int, double> > v;
		for (int b = 0; b < 6; ++b) {
			int const f = b < 5 ? 18 + 7 * b : 23 + 7 * b, d = 137 + 6 * b;
			double const set[] = { pick (3) ? 2. : 0., (double) pick (5), (double) pick (16), rnd (5, 95), rnd (-15, 15), rnd (5, 80), (double) pick (6) };
			for (int i = 0; i < 7; ++i) { v.push_back ({ f + i, set[i] }); }
			v.push_back ({ d, pick (3) == 0 }); v.push_back ({ d + 1, rnd (-50, -10) }); v.push_back ({ d + 3, rnd (-15, 15) });
		}
		v.push_back ({ 237, (double) (k % 4) }); v.push_back ({ 236, (double) pick (3) }); v.push_back ({ 2, (double) pick (3) });
		v.push_back ({ 251, (double) pick (2) }); v.push_back ({ 252, rnd (0, 20) }); v.push_back ({ 9, pick (2) ? 100. : 60. });
		v.push_back ({ 56, (double) pick (2) });
		for (auto const& i : v) { js->set_parameter (jp[i.first], i.second, 0); }
		Run rj (*js, 2);
		rj (sound (4096, 1000 + k), 512);

		/* both from the same state */
		PluginPtr a = info->load (*s);
		transfer (*js, *a);
		a->activate ();
		JSFXPlugin* j2 = new JSFXPlugin (*js);
		j2->activate ();
		Run ra (*a, 2), rb (*j2, 2);
		/* what use_engine () plays, too */
		std::vector<V> z (2, V (1024, 0.f));
		rb (z, 512);
		std::vector<V> const x = sound (48000, k);
		std::vector<V> const ya = ra (x, 256), yb = rb (x, 256);
		double const d = difference (ya, yb);
		worst = std::max (worst, d);
		same += d == -999; same_latency += a->signal_latency () == j2->signal_latency ();
		same_state += alike (state_of (*a, "CincelState"), state_of (*j2, "JSFXState"), 419 /* the number of the instance */);
		if (d != -999) { printf ("  case %d: %.1f dB\n", k, d); }
		delete j2;
	}
	char t[300];
	snprintf (t, sizeof t, "against the JSFX: %d of %d with the same samples (worst difference %.1f dB), latency %d, state %d", same, cases, worst, same_latency, same_state);
	check (same == cases && same_latency == cases && same_state == cases, t);

	/* --- mono is one side of a stereo track */
	{
		PluginPtr a = info->load (*s), b = info->load (*s);
		for (auto const& p : { a, b }) {
			p->set_parameter (P (18), 2, 0); p->set_parameter (P (21), 1000, 0); p->set_parameter (P (22), 12, 0); p->set_parameter (P (23), 1, 0);
			p->activate ();
		}
		Run ra (*a, 1), rb (*b, 2);
		std::vector<V> m = sound (24000, 3, 1), st = { m[0], m[0] };
		std::vector<V> const ya = ra (m, 512), yb = rb (st, 512);
		check (difference ({ yb[0] }, ya) == -999, "mono sounds as one side of stereo");

		/* and 1 kHz is 1 kHz */
		std::vector<V> sine (1, V (48000));
		double const rate = e->sample_rate ();
		for (size_t i = 0; i < sine[0].size (); ++i) { sine[0][i] = .1 * sin (2 * M_PI * 1000 * i / rate); }
		std::vector<V> const ys = ra (sine, 512);
		double a2 = 0, b2 = 0;
		for (size_t i = 24000; i < 48000; ++i) { a2 += sine[0][i] * sine[0][i]; b2 += ys[0][i] * ys[0][i]; }
		snprintf (t, sizeof t, "a bell of +12 dB at 1000 Hz gives %.2f dB there", 10 * log10 (b2 / a2));
		check (fabs (10 * log10 (b2 / a2) - 12) < .05, t);

		/* rubbish in, and after it */
		std::vector<V> bad = sound (4096, 4, 1);
		bad[0][100] = std::numeric_limits<float>::infinity (); bad[0][200] = std::nanf ("");
		check (finite (ra (bad, 512)) && finite (ra (m, 512)), "inf and NaN do not get in");
	}

	/* --- saving and changing while it plays, from another thread */
	{
		PluginPtr a = info->load (*s), b = info->load (*s);
		for (auto const& p : { a, b }) {
			p->set_parameter (P (18), 2, 0); p->set_parameter (P (22), 9, 0); p->set_parameter (P (137), 1, 0); p->set_parameter (P (138), -45, 0);
			p->activate ();
		}
		Run ra (*a, 2), rb (*b, 2);
		std::atomic<bool> stop (false);
		int saves = 0;
		std::thread th ([&] { while (!stop) { state_of (*a, "CincelState"); ++saves; g_usleep (500); } });
		std::vector<V> const x = sound (480000, 9);
		std::vector<V> const ya = ra (x, 128);
		stop = true; th.join ();
		check (difference (rb (x, 128), ya) == -999, "saved " + std::to_string (saves) + " times while it played: the sound does not change");

		stop = false;
		std::thread t2 ([&] { std::mt19937 r (1); while (!stop) { a->set_parameter (r () % a->parameter_count (), (float) (r () % 100), 0); g_usleep (300); } });
		std::thread t3 ([&] { while (!stop) { XMLNode* n = &a->get_state (); a->set_state (*n, PBD::Stateful::current_state_version); delete n; g_usleep (3000); } });
		bool const f = finite (ra (x, 128));
		stop = true; t2.join (); t3.join ();
		check (f, "random changes and states while it plays: finite");
	}

	/* --- the window: a click on a curve's node and a drag, while it plays */
	{
		PluginPtr a = info->load (*s);
		a->set_parameter (P (18), 2, 0); a->set_parameter (P (21), 1000, 0); a->set_parameter (P (22), 6, 0);
		a->set_parameter (P (237), 1, 0); /* linear phase: FFTs in both threads */
		a->activate ();
		ArtesaCincelPlugin&  c (*std::dynamic_pointer_cast<ArtesaCincelPlugin> (a));
		ArtesaCincel::Canvas canvas;
		int const            w = ArtesaCincel::Canvas::width (), h = ArtesaCincel::Canvas::height ();
		std::vector<uint32_t> px (w * h, 0);
		ysfx_gfx_config_t    gc;
		memset (&gc, 0, sizeof (gc));
		gc.pixel_width = w; gc.pixel_height = h; gc.pixels = (uint8_t*) px.data (); gc.scale_factor = 1;
		gc.show_menu = [] (void*, const char*, int32_t, int32_t) -> int32_t { return 0; };
		gc.set_cursor = [] (void*, int32_t) {};
		gc.get_drop_file = [] (void*, int32_t) -> const char* { return 0; };
		ysfx_gfx_setup (canvas.ysfx (), &gc);
		ysfx_gfx_set_window_state (canvas.ysfx (), true, true, true);

		std::atomic<bool> stop (false), good (true);
		float             peak = 0;
		std::thread th ([&] {
			Run ra (*a, 2); std::vector<V> const x = sound (48000, 11);
			while (!stop) {
				std::vector<V> const y = ra (x, 256);
				if (!finite (y)) { good = false; }
				for (float f : y[0]) { if (fabsf (f) > peak) { peak = fabsf (f); } }
			}
		});
		int      x = 10, y = 300;
		uint32_t b = 0;
		auto     frames = [&] (int n) { while (n--) { ysfx_gfx_update_mouse (canvas.ysfx (), 0, x, y, b, 0, 0); c.draw (canvas, b != 0); g_usleep (20000); } };
		int      changes = 0, starts = 0, ends = 0;
		PBD::ScopedConnectionList cl;
		c.ParameterChangedExternally.connect_same_thread (cl, [&] (uint32_t, float) { ++changes; });
		c.StartTouch.connect_same_thread (cl, [&] (uint32_t) { ++starts; });
		c.EndTouch.connect_same_thread (cl, [&] (uint32_t) { ++ends; });
		frames (20);
		size_t colours = std::set<uint32_t> (px.begin (), px.end ()).size ();
		check (colours > 300, "the window draws: " + std::to_string (colours) + " colours");
		check (changes == 0, "and changes nothing by itself");
		/* the node: 1 kHz is at 644 of 1120, +6 dB at 150 of the graph */
		x = 644; y = 150; frames (10);
		b = ysfx_button_left; frames (3);
		for (int i = 0; i < 20; ++i) { x += 5; y -= 1; frames (1); }
		b = 0; frames (3);
		float const f = c.get_parameter (P (21)), g2 = c.get_parameter (P (22));
		snprintf (t, sizeof t, "a node dragged: %.0f Hz, %+.1f dB; %d changes told, touched %d, let go %d", f, g2, changes, starts, ends);
		check (f > 1500 && g2 > 7 && changes > 10 && starts >= 2 && starts == ends, t);
		c.set_parameter (P (22), -9, 0);
		frames (5);
		check (c.get_parameter (P (22)) == -9, "a change from outside stays");
		std::string const st = state_of (c, "CincelState");
		c.activate (); frames (3);
		XMLNode* n = &c.get_state (); c.set_parameter (P (22), 3, 0); frames (2); c.set_state (*n, PBD::Stateful::current_state_version); delete n; frames (2);
		check (alike (st, state_of (c, "CincelState")), "off, on and an old state, with the window open");
		stop = true; th.join ();
		snprintf (t, sizeof t, "the sound, meanwhile: finite, and no louder than %.1f", peak);
		check (good && peak < 4, t);
	}

	/* --- a sidechain */
	{
		PluginPtr a = info->load (*s);
		check (a->input_streams ().n_audio () == 8 && !a->describe_io_port (DataType::AUDIO, true, 1).is_sidechain && a->describe_io_port (DataType::AUDIO, true, 2).is_sidechain,
		       "three stereo sidechains: " + a->describe_io_port (DataType::AUDIO, true, 2).name + "...");
	}

	/* --- presets and copies */
	{
		PluginPtr a = info->load (*s);
		a->set_parameter (P (21), 432.1f, 0); a->set_parameter (P (18), 2, 0);
		Plugin::PresetRecord r = a->save_preset ("cincel test");
		PluginPtr b = info->load (*s);
		check (r.valid && b->load_preset (r) && fabs (b->get_parameter (P (21)) - 432.1) < .01, "a preset, saved and loaded");
		check (state_of (*a, "CincelState") == state_of (*b, "CincelState"), "the preset has the whole state");
		a->remove_preset ("cincel test");
		ArtesaCincelPlugin c (*std::dynamic_pointer_cast<ArtesaCincelPlugin> (a));
		check (state_of (*a, "CincelState") == state_of (c, "CincelState") && c.get_parameter (P (18)) == 2, "a copy has the same state");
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
		std::shared_ptr<PluginInsert> q = std::dynamic_pointer_cast<PluginInsert> (r->nth_plugin (1));
		q->plugin ()->set_parameter (P (21), 321, 0);
		std::shared_ptr<Plugin> c = PlugInsertBase::plugin_factory (q->plugin ());
		check (c && fabs (c->get_parameter (P (21)) - 321) < .01, "and an insert can make another one of it");
		RouteList d = s->new_route_from_template (1, PresentationInfo::max_order, r->get_template (), "Copy", NewPlaylist);
		uint32_t n = 0;
		while (!d.empty () && d.front ()->nth_plugin (n)) { ++n; }
		check (n == 3, "a copy of the track has them once");
		q->activate ();
		g_usleep (200000);
		check (q->enabled () && q->get_count () == 1, "Cincel, turned on there");
	}

	/* --- in a track, saved with the session */
	{
		std::list<std::shared_ptr<AudioTrack> > l = s->new_audio_track (2, 2, 0, 1, "Cincel", PresentationInfo::max_order, Normal, true);
		std::shared_ptr<Route> r = l.front ();
		std::shared_ptr<PluginInsert> pi (new PluginInsert (*s, *s, info->load (*s)));
		check (r->add_processor (pi, PreFader, 0, true) == 0 && pi->enabled (), "in a stereo track, turned on");
		check (pi->sidechain_input_pins ().n_audio () == 6 && r->add_sidechain (pi) && pi->sidechain_input ()->n_ports ().n_audio () == 6, "its sidechain can be added: 6 channels");
		pi->plugin ()->set_parameter (P (18), 2, 0); pi->plugin ()->set_parameter (P (21), 777, 0); pi->plugin ()->set_parameter (P (237), 1, 0);
		g_usleep (500000);
		samplecnt_t const lat = pi->signal_latency ();
		check (lat > 0, "linear phase: the track knows the latency, " + std::to_string (lat) + " samples");
		std::string const before = state_of (*pi->plugin (), "CincelState");
		pi->deactivate (); g_usleep (100000); pi->activate (); g_usleep (100000);
		check (alike (before, state_of (*pi->plugin (), "CincelState")) && pi->signal_latency () == lat, "off and on again: nothing is lost");
		s->save_state ("");
		pi.reset (); r.reset (); l.clear (); np.reset ();
		delete js;
		e->remove_session (); delete s;
		g_usleep (1000000); // the number of an instance is free after 0.6 s

		s = new Session (*e, dir, "cincel", 0, "", false);
		e->set_session (s);
		bool found = false;
		for (auto const& rt : *s->get_routes ()) {
			for (uint32_t i = 0; auto p = rt->nth_plugin (i); ++i) {
				std::shared_ptr<PluginInsert> q = std::dynamic_pointer_cast<PluginInsert> (p);
				if (q && q->plugin ()->unique_id () == "artesa:cincel" && fabs (q->plugin ()->get_parameter (P (21)) - 777) < .01) { // not those that came with the tracks
					found = true;
					g_usleep (300000);
					check (q->enabled () && q->signal_latency () == lat && fabs (q->plugin ()->get_parameter (P (21)) - 777) < .01, "the session, opened again, has it with its settings");
					check (alike (before, state_of (*q->plugin (), "CincelState")), "and with the same state");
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
