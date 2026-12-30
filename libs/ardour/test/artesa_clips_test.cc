/* Artesa: the clips of the Cue page, measured sample by sample: loops, launching, Repeat and
 * Gate, recording into slots, controllers. The test plays the part of the audio engine.
 * See artesa_clips_test.sh */

#include <cmath>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <map>
#include <random>
#include <set>
#include <sstream>
#include <thread>
#include <functional>
#include <glib/gstdio.h>
#include <glibmm/miscutils.h>
#include <glibmm/thread.h>
#include <sndfile.h>
#include "pbd/abstract_ui.inc.cc"
#include "pbd/pbd.h"
#include "pbd/xml++.h"
#include "ardour/ardour.h"
#include "ardour/amp.h"
#include "ardour/artesa_clips.h"
#include "ardour/audio_buffer.h"
#include "ardour/audio_track.h"
#include "ardour/audioengine.h"
#include "ardour/audioregion.h"
#include "ardour/buffer_set.h"
#include "ardour/midi_buffer.h"
#include "ardour/midi_model.h"
#include "ardour/midi_region.h"
#include "ardour/midi_source.h"
#include "ardour/midi_state_tracker.h"
#include "ardour/midi_track.h"
#include "ardour/playlist.h"
#include "ardour/process_thread.h"
#include "ardour/rc_configuration.h"
#include "ardour/region_factory.h"
#include "ardour/session.h"
#include "ardour/triggerbox.h"
#include "midi++/parser.h"
#include "temporal/tempo.h"
using namespace ARDOUR; using namespace Temporal; using std::string; using std::vector;
int  vstfx_init (void*) { return 0; }
void vstfx_exit () {}
static const char* localedir = "";
#define NEED(x) do { if (!(x)) { printf ("CANNOT GO ON: %s (line %d)\n", #x, __LINE__); fflush (stdout); _exit (3); } } while (0)
struct TestRequest : public BaseUI::BaseRequestObject {};
class TestUI : public AbstractUI<TestRequest> { public:
	TestUI () : AbstractUI<TestRequest> ("test_ui") { _run_loop_thread = PBD::Thread::self (); set_event_loop_for_thread (this); SessionEvent::create_per_thread_pool ("test", 512); }
	void do_request (TestRequest*) {} };
static Session* S; static AudioEngine* E; static string TDIR; static int const SR = 48000;
static int fails = 0;
static void check (bool ok, const char* f, ...) { va_list a; va_start (a, f); printf ("%s ", ok ? "  ok " : "FAIL "); vprintf (f, a); va_end (a); printf ("\n"); fflush (stdout); fails += !ok; }

static void
boot (string dir, int buffer_size)
{
	TDIR = dir; setvbuf (stdout, 0, _IOLBF, 0); Glib::thread_init ();
	NEED (ARDOUR::init (true, localedir));
	E = AudioEngine::create (); NEED (E->set_backend ("None (Dummy)", "Clips", ""));
	E->set_sample_rate (SR); E->set_buffer_size (buffer_size); NEED (E->start () == 0);
	new TestUI;
	BusProfile p; p.master_out_channels = 2;
	S = new Session (*E, dir + "/s", "s", &p, "", false); E->set_session (S);
	(new ProcessThread)->get_buffers ();
}
static void detach () { /* the engine no longer runs the session: we do */
	E->remove_session (); g_usleep (100000); }
static void set_tempo (double bpm, int d = 4, int n = 4) {
	auto m = TempoMap::write_copy (); m->set_tempo (Tempo (bpm, 4), timepos_t (0)); m->set_meter (Meter (d, n), timepos_t (0)); TempoMap::update (m); TempoMap::fetch (); }
static string wav (string name, vector<vector<float>> const& x) {
	string p = TDIR + "/" + name + ".wav"; SF_INFO i = {}; i.samplerate = SR; i.channels = x.size (); i.format = SF_FORMAT_WAV | SF_FORMAT_FLOAT;
	SNDFILE* f = sf_open (p.c_str (), SFM_WRITE, &i); NEED (f); vector<float> b (x.size () * x[0].size ());
	for (size_t k = 0; k < x[0].size (); ++k) for (size_t c = 0; c < x.size (); ++c) b[k * x.size () + c] = x[c][k];
	sf_writef_float (f, b.data (), x[0].size ()); sf_close (f); return p; }
/* sample i has the value (i+1)/2^23 (+ch/2): the output tells which sample it is */
static vector<vector<float>> ramp (size_t n, int ch = 2) { vector<vector<float>> x (ch, vector<float> (n)); for (int c = 0; c < ch; ++c) for (size_t i = 0; i < n; ++i) x[c][i] = (i + 1) / 8388608.f; return x; }
static long idx (float v) { return lrint (v * 8388608.) - 1; }

struct Ev { samplepos_t t; int a, b, c; };
struct Rig {
	std::shared_ptr<Track> tr; std::shared_ptr<TriggerBox> tb; BufferSet bufs; samplepos_t pos = 0; int nch; bool midi;
	vector<vector<float>> out; vector<Ev> ev; samplepos_t out0 = 0; std::function<float (int, samplepos_t)> input; vector<Ev> midi_in; double speed = 1;
	Rig (bool m = false, int ch = 2) : nch (ch), midi (m) {
		if (m) { auto l = S->new_midi_track (ChanCount (DataType::MIDI, 1), ChanCount (DataType::MIDI, 1), false, PluginInfoPtr (), 0, std::shared_ptr<RouteGroup> (), 1, "M", PresentationInfo::max_order, Normal, false, true); NEED (!l.empty ()); tr = l.front (); }
		else { auto l = S->new_audio_track (ch, 2, std::shared_ptr<RouteGroup> (), 1, "A", PresentationInfo::max_order, Normal, false, true); NEED (!l.empty ()); tr = l.front (); }
		tb = tr->triggerbox (); NEED (tb);
		bufs.ensure_buffers (DataType::AUDIO, 8, 8192); bufs.ensure_buffers (DataType::MIDI, 1, 65536);
		out.resize (m ? 1 : ch);
	}
	void one (pframes_t n) { n = std::min<pframes_t> (n, E->samples_per_cycle ());
		TempoMap::fetch ();
		bufs.set_count (ChanCount (DataType::AUDIO, midi ? 0 : nch) ); if (midi) bufs.set_count (ChanCount (DataType::MIDI, 1));
		if (midi) { bufs.get_midi (0).clear (); for (auto& e : midi_in) if (e.t >= pos && e.t < pos + n) { uint8_t b[3] = { (uint8_t)e.a, (uint8_t)e.b, (uint8_t)e.c }; bufs.get_midi (0).push_back (e.t - pos, Evoral::MIDI_EVENT, 3, b); } }
		else for (int c = 0; c < nch; ++c) { float* d = bufs.get_audio (c).data (); for (pframes_t i = 0; i < n; ++i) d[i] = input ? input (c, pos + i) : 0; }
		bool const inp = (bool) input || !midi_in.empty ();
		tr->_pending_process_reorder.store (0); tb->run (bufs, pos, pos + (speed ? n : 0), speed, n, true);
		if (midi) { for (auto const& e : bufs.get_midi (0)) { uint8_t const* b = e.buffer (); if (!inp || true) ev.push_back ({ pos + (samplepos_t) e.time (), b[0], e.size () > 1 ? b[1] : 0, e.size () > 2 ? b[2] : 0 }); } }
		else for (int c = 0; c < nch; ++c) { float* d = bufs.get_audio (c).data (); out[c].insert (out[c].end (), d, d + n); }
		if (speed) pos += n;
	}
	void run (samplepos_t until, pframes_t n = 256) { while (pos < until) one (std::min<samplepos_t> (n, until - pos)); }
	void reset (samplepos_t p = 0) { tb->stop_all_immediately (); one (256); one (256); tb->realtime_handle_transport_stopped (); for (auto& t : tb->all_triggers) { t->shutdown_from_fwd (); t->_bang = 0; t->_unbang = 0; t->_requests.stop = false; } tb->_stop_all = false; pos = p; for (auto& o : out) o.clear (); ev.clear (); out0 = p; }
	void load (int slot, string path) { auto old = tb->trigger (slot)->the_region (); tb->set_from_path (slot, path); wait (slot, old); }
	void load (int slot, std::shared_ptr<Region> r) { auto old = tb->trigger (slot); tb->set_from_selection (slot, r); for (int i = 0; i < 300 && tb->trigger (slot) == old; ++i) { g_usleep (5000); double s = speed; speed = 0; quiet (); speed = s; } NEED (tb->trigger (slot) != old); }
	void quiet () { TempoMap::fetch (); if (tb->_currently_playing) { auto k = out; one (256); out = k; } for (size_t n = 0; n < tb->all_triggers.size (); ++n) if (tb->all_triggers[n] != tb->_currently_playing) tb->maybe_swap_pending (n); }
	void wait (int slot, std::shared_ptr<Region> old) { for (int i = 0; i < 400; ++i) { quiet (); auto r = tb->trigger (slot)->the_region (); if (r && r != old) { for (auto& t : tb->all_triggers) if (t != tb->_currently_playing) t->update_properties (); return; } g_usleep (5000); } NEED (!"clip did not load"); }
	Trigger& operator[] (int n) { return *tb->trigger (n); }
	AudioTrigger& a (int n) { return *dynamic_cast<AudioTrigger*> (tb->trigger (n).get ()); }
	MIDITrigger& m (int n) { return *dynamic_cast<MIDITrigger*> (tb->trigger (n).get ()); }
	/* spans of continuous audio: at timeline t, source index i, length l */
	struct Span { samplepos_t t; long i; long l; };
	vector<Span> spans (int c = 0) { vector<Span> v; for (size_t k = 0; k < out[c].size (); ++k) { long i = idx (out[c][k]); bool z = out[c][k] == 0; long prev = v.empty () ? -99 : v.back ().i + v.back ().l; bool cont = !v.empty () && v.back ().t + v.back ().l == out0 + (samplepos_t) k;
		if (z) continue; if (cont && i == prev) ++v.back ().l; else v.push_back ({ out0 + (samplepos_t) k, i, 1 }); } return v; }
	string str (vector<Span> const& v, size_t n = 8) { std::ostringstream o; for (size_t k = 0; k < v.size () && k < n; ++k) o << " [t=" << v[k].t << " src=" << v[k].i << " len=" << v[k].l << "]"; if (v.size () > n) o << " ... (" << v.size () << ")"; if (v.empty ()) o << " (silence)"; return o.str (); }
	string evs (size_t n = 14) { std::ostringstream o; for (size_t k = 0; k < ev.size () && k < n; ++k) { char b[60]; snprintf (b, 60, " %ld:%02x/%d/%d", (long) ev[k].t, ev[k].a, ev[k].b, ev[k].c); o << b; } if (ev.size () > n) o << " ..."; if (ev.empty ()) o << " (nothing)"; return o.str (); }
};
static string mid (string name, vector<std::array<int, 4>> notes /* start tick, len, note, chan */, int beats) {
	/* PPQ 960 */ std::string p = TDIR + "/" + name + ".mid"; vector<std::pair<int, vector<uint8_t>>> e;
	for (auto& n : notes) { e.push_back ({ n[0], { uint8_t (0x90 | n[3]), uint8_t (n[2]), 100 } }); e.push_back ({ n[0] + n[1], { uint8_t (0x80 | n[3]), uint8_t (n[2]), 0 } }); }
	std::stable_sort (e.begin (), e.end (), [] (auto& a, auto& b) { return a.first != b.first ? a.first < b.first : (a.second[0] & 0xf0) < (b.second[0] & 0xf0); });
	vector<uint8_t> t; auto var = [&] (uint32_t v) { uint8_t b[5]; int n = 0; do { b[n++] = v & 127; v >>= 7; } while (v); while (n--) t.push_back (b[n] | (n ? 128 : 0)); };
	int at = 0; for (auto& x : e) { var (x.first - at); at = x.first; t.insert (t.end (), x.second.begin (), x.second.end ()); }
	var (beats * 960 - at); t.push_back (0xff); t.push_back (0x2f); t.push_back (0);
	FILE* f = fopen (p.c_str (), "wb"); uint8_t h[] = { 'M','T','h','d',0,0,0,6,0,0,0,1,3,0xc0,'M','T','r','k', uint8_t (t.size () >> 24), uint8_t (t.size () >> 16), uint8_t (t.size () >> 8), uint8_t (t.size ()) };
	fwrite (h, 1, sizeof h, f); fwrite (t.data (), 1, t.size (), f); fclose (f); return p; }

static void
settings (Trigger& t, bool stretch = false)
{
	t.set_stretchable (stretch);
	t.set_quantization (BBT_Offset (1, 0, 0));
	t.set_follow_action0 (FollowAction (FollowAction::Again));
	t.set_launch_style (Trigger::OneShot);
	t.set_allow_patch_changes (false);
	t.update_properties ();
}

static int
playing (Rig& r)
{
	return r.tb->_currently_playing ? (int) r.tb->_currently_playing->index () : -1;
}

/* the bars at which the notes `n` start, in ms after the bar; the worst one */
static double
late (Rig& r, double bar, int n, int& count)
{
	double w = 0;
	count = 0;
	for (auto& e : r.ev) {
		if ((e.a & 0xf0) == 0x90 && e.c && e.b == n) {
			double const l = e.t - lrint (e.t / bar) * bar;
			w = fabs (l) > fabs (w) ? l : w;
			++count;
		}
	}
	return w * 1000 / SR;
}

static void
arm (Rig& r, int slot, BBT_Offset const& d)
{
	r[slot].set_quantization (BBT_Offset (1, 0, 0));
	r[slot].update_properties ();
	r.tb->set_record_enabled (true);
	r[slot].arm (d);
}

static bool
recorded (Rig& r, int slot)
{
	for (int i = 0; i < 200 && !r[slot].the_region (); ++i) { g_usleep (10000); }
	return (bool) r[slot].the_region ();
}

int
main (int argc, char** argv)
{
	int const N   = argc > 2 ? atoi (argv[2]) : 256;
	int const BAR = 96000, BEAT = 24000;
	boot (argv[1], N);
	Rig a, m (true);
	set_tempo (120);
	detach ();
	printf ("buffers of %d samples\n", N);

	string const one = wav ("loop 120bpm", ramp (BAR));
	string const line = mid ("line", { { 0, 900, 60, 0 }, { 960, 900, 62, 0 }, { 1920, 900, 64, 0 }, { 2880, 960, 65, 0 } }, 4);
	string const two = mid ("two", { { 0, 900, 60, 0 }, { 960, 900, 62, 0 }, { 1920, 900, 64, 0 }, { 2880, 900, 65, 0 }, { 3840, 900, 70, 0 }, { 6720, 960, 73, 0 } }, 8);

	/* --- loops stay on the grid */
	m.load (0, line);
	settings (m[0]);
	for (double bpm : { 85., 95., 107.5, 120., 165., 174. }) {
		set_tempo (bpm);
		double const bar = 240. / bpm * SR;
		m.reset ();
		m[0].bang ();
		m.run (lrint (bar * 64) - 3000, N);
		int c;
		double const w = late (m, bar, 60, c);
		check (c == 64 && fabs (w) < .5, "MIDI loop, %g bpm, 64 bars: %d passes, at most %.2f ms off", bpm, c, w);
	}
	set_tempo (120);
	a.load (9, one);
	settings (a[9]);
	a[9].set_use_follow_length (true);
	a[9].set_follow_length (BBT_Offset (0, 2, 0));
	a[9].update_properties ();
	a.reset ();
	a[9].bang ();
	a.run (4 * BAR - 1000, N);
	auto s = a.spans ();
	check (s.size () == 8 && s[7].t == 7 * BAR / 2, "follow length of 2 beats:%s", a.str (s, 3).c_str ());

	/* --- stretching does not eat the start of the clip */
	{
		vector<vector<float>> x (2, vector<float> (BAR));
		for (int i = 0; i < BAR; ++i) { x[0][i] = x[1][i] = .5 * sin (2 * M_PI * 1000 * i / SR + .7); }
		a.load (8, wav ("sine 120bpm", x));
		settings (a[8], true);
		for (double bpm : { 90., 120., 140. }) {
			set_tempo (bpm);
			long const bar = lrint (240 / bpm * SR);
			a.reset ();
			a[8].bang ();
			a.run (4 * bar, N);
			long z = 0;
			while (z < 5000 && fabs (a.out[0][2 * bar + z]) < 1e-5) { ++z; }
			check (z < 8, "120 bpm loop stretched to %g: %ld silent samples at the start of a pass", bpm, z);
		}
		set_tempo (120);
	}

	/* --- launching */
	for (int n = 0; n < 3; ++n) { a.load (n, one); settings (a[n]); }
	a.reset ();
	a[0].bang (); a.run (BAR / 2, N);
	a[1].bang (); a.run (BAR / 2 + 6000, N);
	a[1].bang (); a.run (2 * BAR + BAR / 2, N);
	int const p1 = playing (a);
	a[2].bang (); a.run (3 * BAR + BAR / 2, N);
	check (p1 == 1 && playing (a) == 2, "a clip launched twice does not block the next one");
	a[1].bang (); a.run (3 * BAR + BAR / 2 + 6000, N);
	a.tb->stop_all_quantized (); a.run (5 * BAR, N);
	check (playing (a) == -1, "Stop also calls off the clip that waits");
	a.reset ();
	a[0].bang (); a.run (BAR / 4, N);
	a[1].bang (); a.run (BAR / 2, N);
	a[2].bang (); a.run (BAR + BAR / 2, N);
	check (playing (a) == 2, "of two clips launched in the same bar, the last one plays");
	a.reset ();
	a.run (BAR / 4, N); a[0].bang ();
	a.run (BAR / 2, N); a[1].bang ();
	a.run (2 * BAR, N);
	s = a.spans ();
	check (!s.empty () && s[0].t == BAR, "a clip that waits is replaced in silence:%s", a.str (s, 3).c_str ());
	a.reset ();
	a.run (BAR / 4, N); a[0].bang ();
	a.run (BAR / 2, N); a.tb->stop_all_quantized ();
	a.run (2 * BAR, N);
	check (a.spans ().empty (), "a clip that waits is stopped in silence");

	/* --- Repeat and Gate */
	for (auto q : { BBT_Offset (1, 0, 0), BBT_Offset (0, 1, 0), BBT_Offset (0, 0, 960) }) {
		long const l = q.bars ? BAR : q.beats ? BEAT : BEAT / 2;
		settings (a[0]);
		a[0].set_launch_style (Trigger::Repeat); a[0].set_quantization (q); a[0].update_properties ();
		a.reset ();
		a[0].bang (); a.run (2 * BAR, N);
		s = a.spans ();
		check ((long) s.size () == 2 * BAR / l && s[1].t == l && s[0].l == l, "Repeat, %ld samples:%s", l, a.str (s, 2).c_str ());
		settings (m[0]);
		m[0].set_launch_style (Trigger::Repeat); m[0].set_quantization (q); m[0].update_properties ();
		m.reset ();
		m[0].bang (); m.run (2 * BAR - 1000, N);
		int c = 0;
		for (auto& e : m.ev) { c += (e.a & 0xf0) == 0x90 && e.c && e.b == 60; }
		check (c == 2 * BAR / l, "Repeat, MIDI: first note %d times in 2 bars", c);
	}
	settings (a[0]); settings (m[0]);
	a[0].set_launch_style (Trigger::Gate); a[0].update_properties ();
	a.reset ();
	a[0].bang (); a.run (3 * BAR + BAR / 4, N); a[0].unbang (); a.run (4 * BAR, N);
	s = a.spans ();
	check (s.size () == 4 && s[3].t == 3 * BAR && s[3].l < BAR / 2, "Gate, held for 3 passes:%s", a.str (s, 4).c_str ());
	settings (a[0]);

	/* --- the end of a trimmed clip */
	m.load (1, two); settings (m[1]);
	m[1].the_region ()->trim_end (timepos_t (m[1].the_region ()->position ().beats () + Beats (4, 0)));
	m.one (N); m.reset ();
	m[1].bang (); m.run (3 * BAR - 1000, N);
	int c;
	late (m, BAR, 70, c);
	check (c == 0, "a note that starts where the clip ends is not played");

	/* --- recording */
	auto count = [] (int, samplepos_t t) { return (t + 1) / 8388608.f; };
	int slot = 10;
	for (int existing = 0; existing < 2; ++existing) {
		int const lat = 1056;
		a.tr->set_align_choice (existing ? UseExistingMaterial : UseCaptureTime, true);
		a.tb->_capture_offset = lat; a.tb->_playback_offset = 0;
		a.reset (); a.input = count;
		arm (a, slot, BBT_Offset (1, 0, 0));
		samplepos_t const st = a.tb->_the_arm_info.start_samples;
		a.run (st + BAR + lat + 2000, N);
		NEED (recorded (a, slot));
		AudioTrigger& t = a.a (slot);
		long const l = idx (t.data.audio_data (0)[5000]), rr = idx (t.data.audio_data (1)[5000]);
		check (l == rr && l == st + 5000 + (existing ? lat : 0), "recorded: left %ld, right %ld", l, rr);
		auto ar = std::dynamic_pointer_cast<AudioRegion> (t.the_region ());
		vector<float> x (6000), y (6000);
		ar->read (x.data (), 0, 6000, 0); ar->read (y.data (), 0, 6000, 1);
		check (idx (x[5000]) == l && idx (y[5000]) == l, "its file: left %ld, right %ld", idx (x[5000]), idx (y[5000]));
		check (ar->length_samples () == BAR && t.data_length () == BAR && fabs (t._beatcnt - 4) < 1e-4, "with latency, 1 bar is %ld samples and %.4f beats", (long) ar->length_samples (), t._beatcnt);
		a.input = nullptr; ++slot;
	}
	a.tb->_capture_offset = 0;
	Config->set_max_audio_clip_duration (10.);
	for (int bars : { 1, 8, 16 }) {
		a.reset (); a.input = count;
		arm (a, slot, BBT_Offset (bars, 0, 0));
		a.run ((bars + 3) * BAR, N);
		bool const ok = recorded (a, slot);
		check (ok && a[slot].the_region ()->length_samples () == bars * BAR, "%d bars asked for, %.2f recorded", bars, ok ? a[slot].the_region ()->length_samples () / 96000. : 0.);
		a.input = nullptr; ++slot;
	}
	a.reset (); a.input = count;
	arm (a, slot, BBT_Offset ());
	if (a.tb->_the_arm_info.end_samples) { /* the slot's own length */
		a.tb->_the_arm_info.end_samples = 0; a.tb->compute_capture_limit (a.tb->_the_arm_info, 0);
	}
	a.run (30 * BAR / 4, N);
	check (recorded (a, slot) && a[slot].the_region ()->length_samples () % BAR == 0, "until stopped, and never stopped: %.2f bars, what fits", a[slot].the_region ()->length_samples () / 96000.);
	++slot;
	for (int early = 0; early < 2; ++early) {
		a.reset (); a.input = count;
		arm (a, slot, BBT_Offset (2, 0, 0));
		samplepos_t const st = a.tb->_the_arm_info.start_samples;
		a.run (early ? st - BAR / 2 : st + BAR / 2, N);
		a.speed = 0; a.one (N); a.speed = 1;
		if (early) {
			g_usleep (300000);
			check (!a[slot].the_region (), "stopped during the count-in: the slot stays empty");
		} else {
			check (recorded (a, slot) && a[slot].the_region ()->length_samples () > 0, "stopped while recording: %.2f bars kept", a[slot].the_region ()->length_samples () / 96000.);
		}
		check (!a.tb->explicit_queue.read_space () && playing (a) == -1, "and the transport is not asked to roll again");
		a.input = nullptr; ++slot;
	}
	m.tb->_capture_offset = 1056; m.tb->_playback_offset = 0;
	m.tr->set_align_choice (UseExistingMaterial, true);
	m.reset ();
	arm (m, 5, BBT_Offset (1, 0, 0));
	{
		samplepos_t const st = m.tb->_the_arm_info.start_samples;
		for (int b = 0; b < 4; ++b) {
			m.midi_in.push_back ({ st + 1056 + b * BEAT + 10, 0x90, 60 + b, 100 });
			m.midi_in.push_back ({ st + 1056 + b * BEAT + 20000, 0x80, 60 + b, 0 });
		}
		m.run (st + BAR + 3000, N);
		m.midi_in.clear ();
		NEED (recorded (m, 5));
		m[5].set_allow_patch_changes (false);
		m.ev.clear ();
		m.run (st + 12 * BAR - 1000, N);
		double const w = late (m, BAR, 60, c);
		check (c >= 9 && fabs (w) < 1, "MIDI, recorded with latency: %d passes, at most %.2f ms off", c, w);
	}

	/* --- controllers */
	E->set_session (S);
	m.reset (); E->set_session (S);
	TriggerBox::add_custom_midi_binding ({ 0x90, 36 }, m.tb->order (), 0);
	{
		MIDI::Parser p;
		auto send = [&] (int x, int y, int z) { MIDI::byte b[3] = { MIDI::byte (x), MIDI::byte (y), MIDI::byte (z) }; PBD::Mutex::Lock lx (E->process_lock ()); m[0]._bang = 0; m[0]._unbang = 0; TriggerBox::midi_input_handler (p, b, 3, 0); return std::make_pair ((int) m[0]._bang, (int) m[0]._unbang); };
		auto on = send (0x90, 36, 127);
		check (on.first == 1 && fabs (m[0]._pending_velocity_gain - 1) < .001, "pad, velocity 127: gain %.2f", m[0]._pending_velocity_gain);
		auto zero = send (0x90, 36, 0), off = send (0x80, 36, 0);
		check (!zero.first && zero.second == 1 && !off.first && off.second == 1, "pad released, both ways");
	}
	TriggerBox::remove_custom_midi_binding (m.tb->order (), 0);
	int x, y;
	check (!TriggerBox::lookup_custom_midi_binding ({ 0x90, 36 }, x, y), "MIDI un-learn");

	printf (fails ? "%d failures\n" : "all fine\n", fails);
	fflush (stdout);
	_exit (fails ? 1 : 0);
}
