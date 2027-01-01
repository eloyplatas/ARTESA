/* Artesa: the clips of the Cue page, measured sample by sample: loops, launching, Repeat and
 * Gate, scenes, recording into slots, controllers. The test plays the part of the audio engine.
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
#include "ardour/location.h"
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
#include "ardour/utils.h"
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

static bool
sounds (vector<Rig::Span> const& s, size_t n, samplepos_t t, long i, long l)
{
	return s.size () > n && s[n].t == t && s[n].i == i && s[n].l == l;
}

/* what a loop is, and how it goes along with others */
static void
loops (int N)
{
	int const BAR = 96000, BEAT = 24000;
	Rig a, m (true);

	/* --- the tempo and the length of a loop */
	struct { const char* name; double bpm; } names[] = {
		{ "120bpm funk", 120 }, { "break_170 BPM", 170 }, { "Loop 93,5bpm", 93.5 }, { "a_128_bpm_x", 128 },
		{ "x-174.00-BPM", 174 }, { "loop.120bpm", 120 }, { "bpm", -1 }, { "9bpm", -1 }, { "no tempo 120", -1 } };
	bool ok = true;
	for (auto& n : names) { ok = ok && tempo_from_name (n.name) == n.bpm; }
	check (ok, "tempo written in the name");
	ok = true;
	int k = 0;
	for (double bpm : { 90., 120., 145., 174. }) {
		for (int beats : { 2, 4, 6, 12, 16, 20 }) {
			char nm[40]; snprintf (nm, 40, "n%d %gbpm", ++k, bpm);
			a[0].set_region (nullptr);
			a.load (0, wav (nm, ramp (lrint (beats * 60 / bpm * SR))));
			ok = ok && fabs (a.a (0)._beatcnt - beats) < 1e-3 && a[0].stretchable () && a[0].quantization () == BBT_Offset (1, 0, 0) && a[0].follow_action0 ().type == FollowAction::Again;
		}
	}
	check (ok, "loops of 2 to 20 beats at 90 to 174 bpm are loops, with those beats");

	/* --- a copy is another clip */
	string const two = wav ("two 120bpm", ramp (2 * BAR)), one = wav ("one 120bpm", ramp (BAR));
	a.load (0, two);
	a.load (1, a[0].the_region ());
	a[0].the_region ()->trim_end (timepos_t (a[0].the_region ()->position_sample () + BAR));
	a.one (N);
	check (a[1].the_region () != a[0].the_region () && a[1].the_region ()->length_samples () == 2 * BAR && fabs (a.a (0)._beatcnt - 4) < 1e-3, "trimming a clip does not touch its copy");
	m.load (0, mid ("copy", { { 0, 900, 60, 0 }, { 960, 900, 62, 0 } }, 4));
	m.load (1, m[0].the_region ());
	check (m[0].the_region ()->source () != m[1].the_region ()->source (), "nor do the notes of a MIDI clip");

	/* --- switching */
	a.load (0, one); a.load (1, two); settings (a[0]); settings (a[1]);
	a[1].set_quantization (BBT_Offset (4, 0, 0)); a[1].update_properties ();
	a.reset ();
	a[0].bang (); a.run (BAR / 2, N); a[1].bang (); a.run (6 * BAR, N);
	auto s = a.spans ();
	check (sounds (s, 3, 3 * BAR, 0, BAR) && sounds (s, 4, 4 * BAR, 0, 2 * BAR), "a short loop goes on until the next clip can start:%s", a.str (s, 5).c_str ());

	settings (a[1]); a[0].set_legato (true); a[0].update_properties ();
	a.reset ();
	a[1].bang (); a.run (BAR + BEAT, N); a[0].bang (); a.run (3 * BAR, N);
	s = a.spans ();
	{
		vector<Rig::Span> l; /* without the fade at the switch */
		for (auto& x : s) { if (x.l > 200) { l.push_back (x); } }
		check (l.size () == 3 && l[1].t - l[1].i == BAR && l[1].t - BAR - BEAT < N + 200 && l[2].t == 2 * BAR, "legato takes over at the same place:%s", a.str (l, 3).c_str ());
	}
	a[0].set_legato (false); settings (a[0]);

	a[0].set_follow_count (3); a[0].update_properties ();
	a.load (2, wav ("three 120bpm", ramp (3 * BEAT))); settings (a[2]); a[2].set_follow_count (3); a[2].update_properties ();
	a.reset ();
	a[2].bang (); a.run (2 * BAR, N);
	s = a.spans ();
	check (sounds (s, 1, 3 * BEAT, 0, 3 * BEAT) && sounds (s, 2, 6 * BEAT, 0, 2 * BEAT), "3 beats, 3 times: without gaps");
	a[0].set_follow_count (1); settings (a[0]);

	a[0].set_launch_style (Trigger::ReTrigger); a[0].update_properties ();
	a.reset ();
	a[0].bang (); a.run (BEAT, N); a[0].set_quantization (BBT_Offset (0, 2, 0)); a[0].bang (); a.run (2 * BAR, N);
	s = a.spans ();
	check (s.size () == 2 && s[0].l == BAR && s[1].t == BAR, "Retrigger goes on until its time comes:%s", a.str (s, 3).c_str ());
	settings (a[0]);

	a.reset ();
	a[0].bang (); a.run (BAR / 2, N);
	{
		auto old = a[0].the_region ();
		a.tb->set_from_path (0, two);
		for (int i = 0; i < 200 && !a.tb->all_triggers[0]->replacement_ready (); ++i) { g_usleep (10000); }
		a.run (BAR + BEAT, N);
		check (a[0].the_region () != old && playing (a) == 0, "a file loaded over a loop that plays comes in when that goes round");
	}

	/* --- level */
	a.reset ();
	a.load (0, one); settings (a[0]);
	a[0].set_velocity_effect (.5); a[0].update_properties ();
	a.reset (); a[0].bang (.5); a.run (BEAT, N);
	check (fabs (a.out[0][5000] / (5001 / 8388608.f) - .75) < 1e-3, "velocity sense 50 %%, velocity 50 %%: 75 %%");
	a[0].set_velocity_effect (0);
	{
		auto ar = std::dynamic_pointer_cast<AudioRegion> (a[0].the_region ());
		ar->set_scale_amplitude (.25);
		a[0].update_properties ();
		a.reset (); a[0].bang (); a.run (BEAT, N);
		check (fabs (a.out[0][5000] / (5001 / 8388608.f) - .25) < 1e-3, "the gain of the region");
	}

	/* --- channels and programs */
	m.load (0, mid ("chn", { { 0, 900, 60, 0 }, { 960, 900, 62, 2 } }, 4));
	settings (m[0]); m[0].set_allow_patch_changes (true);
	m.m (0).set_channel_map (0, 5); m.m (0).set_channel_map (2, 0);
	m.reset (); m[0].bang (); m.run (BAR - 1000, N);
	{
		bool five = false, first = false, prog = false;
		for (auto& e : m.ev) { five = five || (e.a == 0x95 && e.b == 60); first = first || (e.a == 0x90 && e.b == 62); prog = prog || (e.a & 0xf0) == 0xc0; }
		check (five && first && !prog, "channel map, also to channel 1; and no programs that nobody asked for");
	}

	/* --- recording: change of mind */
	a[5].set_region (nullptr);
	a.tb->_capture_offset = 0;
	a.reset ();
	arm (a, 5, BBT_Offset (1, 0, 0));
	a.run (BEAT, N); a[5].disarm (); a.run (5 * BAR, N); g_usleep (200000);
	check (!a[5].playable () && !a.tb->_arm_info.load (), "the count-in can be called off");
	a.reset ();
	arm (a, 5, BBT_Offset (8, 0, 0));
	samplepos_t st = a.tb->_the_arm_info.start_samples;
	a.run (st + BAR + BEAT, N); a[5].disarm (); a.run (st + 3 * BAR, N);
	check (recorded (a, 5) && a[5].the_region ()->length_samples () == 2 * BAR, "8 bars asked for, stopped in the second one: 2");
	a[6].set_region (nullptr);
	a.reset ();
	arm (a, 6, BBT_Offset (2, 0, 0));
	st = a.tb->_the_arm_info.start_samples;
	a.run (st + BEAT, N); a.load (6, one); a.run (st + 4 * BAR, N);
	check (a[6].the_region ()->length_samples () == BAR && !a.tb->_arm_info.load (), "a file loaded into the slot that records");

	/* --- the arrangement */
	{
		settings (a[1]); settings (a[0]);
		a.tb->_playback_offset = 0;
		PBD::ID const id = a[1].the_region ()->id ();
		ClipRecord r1 (a.tb.get (), 1, &a[1], id, 0, 0, 1), r2 (a.tb.get (), 1, &a[1], id, 3 * BAR, 2 * BAR, .5);
		TriggerBox::clip_records.write (&r1, 1); TriggerBox::clip_records.write (&r2, 1);
		S->_transport_sample = 4 * BAR;
		ArtesaClips::flush_clip_recording (*S);
		std::map<samplepos_t, std::shared_ptr<Region> > rs;
		a.tr->playlist ()->foreach_region ([&] (std::shared_ptr<Region> x) { rs[x->position_sample ()] = x; });
		auto half = std::dynamic_pointer_cast<AudioRegion> (rs[3 * BAR]);
		check (rs.size () == 3 && rs[0]->length_samples () == 2 * BAR && rs[2 * BAR] && rs[2 * BAR]->length_samples () == BAR && half && half->start_sample () == BAR && fabs (half->scale_amplitude () - .5) < 1e-3, "clips recorded to the arrangement: legato and velocity");
	}

	/* --- meters */
	auto mp = TempoMap::write_copy ();
	mp->set_meter (Meter (7, 8), BBT_Argument (Temporal::BBT_Time (3, 1, 0)));
	mp->set_meter (Meter (3, 4), BBT_Argument (Temporal::BBT_Time (5, 1, 0)));
	TempoMap::update (mp); TempoMap::fetch ();
	a.load (3, wav ("hit", ramp (3000))); settings (a[3]);
	a[3].set_follow_action0 (FollowAction (FollowAction::None));
	ok = true;
	for (int bars : { 1, 2, 4 }) {
		a[3].set_quantization (BBT_Offset (bars, 0, 0)); a[3].update_properties ();
		for (samplepos_t from : { 1000L, 193000L, 290000L, 365000L, 440000L }) {
			a.reset (from); a[3].bang (); a.run (from + 9 * BAR, N);
			s = a.spans ();
			if (s.empty ()) { ok = false; continue; }
			auto b = TempoMap::use ()->bbt_at (timepos_t (s[0].t));
			ok = ok && b.beats == 1 && b.ticks < 3 && (b.bars - 1) % bars == 0;
		}
	}
	check (ok, "clips start on the bar after meter changes");
	m.load (0, mid ("four", { { 0, 400, 60, 0 }, { 960, 400, 61, 0 }, { 1920, 400, 62, 0 }, { 2880, 400, 63, 0 } }, 4));
	settings (m[0]);
	m.reset (2 * BAR); m[0].bang (); m.run (8 * BAR, N);
	samplepos_t last = 0; int n = 0; ok = true;
	for (auto& e : m.ev) { if ((e.a & 0xf0) == 0x90 && e.c) { ok = ok && (!last || labs (e.t - last - BEAT) < 30); last = e.t; ++n; } }
	check (ok && n > 18, "4 beats are 4 beats in 7/8, too: %d notes", n);
	set_tempo (120);
}

/* anything at any time: launch, stop, load, copy, clear, trim, edit, record, change settings and tempo.
 * No note may stay on, and nothing may crash. More of it with SEED=... STEPS=... */
static double
beat_of (samplepos_t s)
{
	return DoubleableBeats (TempoMap::use ()->quarters_at_sample (s)).to_double ();
}

static string
tempos ()
{
	TempoMap::fetch ();
	std::ostringstream o;
	for (auto const& x : TempoMap::use ()->tempos ()) {
		o << " " << DoubleableBeats (x.beats ()).to_double () << ":" << lrint (x.note_types_per_minute ());
	}
	return o.str ();
}

static long
memory () /* MB */
{
	long all = 0, used = 0;
	if (FILE* f = fopen ("/proc/self/statm", "r")) {
		if (fscanf (f, "%ld %ld", &all, &used) != 2) { used = 0; }
		fclose (f);
	}
	return used * (sysconf (_SC_PAGESIZE) / 1024) / 1024;
}

/* scenes, cues, and what happens to the clips when something else changes */
/* --- recording, and going round without a seam. W is the time on the wall: in a transport loop the
 * position goes back, and what is played does not */

static long W;

static void
go (Rig& r, long until, int N, Location* l = 0, vector<Ev> const& live = vector<Ev> ())
{
	while (W < until) {
		int const n = std::min<long> (N, until - W);
		r.midi_in.clear ();
		for (auto e : live) {
			if (e.t >= W && e.t < W + n) {
				e.t += r.pos - W;
				r.midi_in.push_back (e);
			}
		}
		r.one (n);
		W += n;
		if (l && r.pos >= l->end_sample ()) {
			r.pos -= l->end_sample () - l->start_sample ();
		}
	}
	r.midi_in.clear ();
}

/* arm it; returns when the recording will start */
static long
arm_now (Rig& r, int slot, BBT_Offset const& d)
{
	S->_transport_sample = r.pos;
	arm (r, slot, d);
	return W + r.tb->_the_arm_info.start_samples - r.pos;
}

static float
largest_step (Rig& r, long t)
{
	float m = 0;
	for (long k = t - 300; k < t + 300; ++k) {
		m = std::max (m, fabsf (r.out[0][k] - r.out[0][k - 1]));
	}
	return m;
}

static vector<vector<float>>
tone (double cycles, long len)
{
	vector<vector<float>> x (2, vector<float> (len));
	for (long k = 0; k < len; ++k) {
		x[0][k] = x[1][k] = .5 * cos (2 * M_PI * cycles * k / len + .3);
	}
	return x;
}

static void
recording (int N)
{
	int const BAR = 96000, BEAT = 24000;
	set_tempo (120);
	Rig a, m (true);
	int slot = 0;

	float const longest = Config->get_max_audio_clip_duration ();
	Config->set_max_audio_clip_duration (60);

	auto live = [&a] (int, samplepos_t p) { return (W + (p - a.pos) + 1) / 8388608.f; };

	for (int lat : { 0, 1100, 3000 }) {
		for (int ll : { 0, 1, 3 }) { /* bars of the transport loop */
			Location l (*S, timepos_t ((samplepos_t) 0), timepos_t ((samplepos_t) std::max (1, ll) * BAR), "Loop", Location::IsAutoLoop);
			Location* lp = ll ? &l : 0;
			for (Rig* r : { &a, &m }) {
				r->tb->_capture_offset = lat;
				r->tb->_playback_offset = 0;
				r->tr->set_align_choice (UseExistingMaterial, true);
				r->reset ();
				r->tb->_loop_location = lp;
			}
			W = 0; a.input = live;
			go (a, 50000, N, lp);
			long const st = arm_now (a, slot, BBT_Offset (2, 0, 0)), end = st + 2 * BAR;
			a.input = [&a, live, end, lat] (int c, samplepos_t p) { return W + (p - a.pos) < end + lat ? live (c, p) : 0.f; };
			go (a, end + 5 * BAR, N, lp);
			NEED (recorded (a, slot));
			long wrong = 0;
			for (long k = end; k < end + 5 * BAR - N; ++k) {
				long const ph = (k - end) % (2 * BAR);
				float const x = a.out[0][k] - (k < end + lat ? (k + 1) / 8388608.f : 0.f);
				wrong += ph > 100 && ph < 2 * BAR - 260 && labs (idx (x) - (st + lat + ph)) > 2;
			}
			check (!wrong && a.a (slot).data_length () == 2 * BAR, "2 bars with a latency of %d, in a transport loop of %d: %ld samples wrong in the next 5 bars", lat, ll, wrong);

			/* notes 4 ms before the beat */
			vector<Ev> notes;
			for (int b = -4; b < 9; ++b) {
				notes.push_back ({ st + lat + b * BEAT - 200, 0x90, 60 + b, 100 });
				notes.push_back ({ st + lat + b * BEAT + 9000, 0x80, 60 + b, 0 });
			}
			W = 0;
			go (m, 50000, N, lp, notes);
			arm_now (m, slot, BBT_Offset (2, 0, 0));
			go (m, end + lat, N, lp, notes);
			go (m, end + 5 * BAR, N, lp);
			NEED (recorded (m, slot));
			int first = 0;
			for (auto& e : m.ev) {
				first += (e.a & 0xf0) == 0x90 && e.c && e.b == 60;
			}
			check (first == 4, "MIDI, the same: the first note sounds %d times (1 live, 3 passes)", first);
			++slot;
		}
	}
	for (Rig* r : { &a, &m }) {
		r->tb->_loop_location = 0;
		r->tb->_capture_offset = 0;
	}

	/* the playhead moves */
	a.reset (); W = 0; a.input = live;
	go (a, 50000, N);
	arm_now (a, slot, Trigger::until_stopped ());
	a.pos += 9 * BAR + 777;
	go (a, W + 2000, N);
	long const st = W + a.tb->_the_arm_info.start_samples - a.pos;
	go (a, st + 3 * BAR + BEAT, N);
	a[slot].disarm ();
	go (a, st + 6 * BAR, N);
	check (recorded (a, slot) && a.a (slot).data_length () == 4 * BAR, "moved in the count-in, until stopped: %.3f bars", a.a (slot).data_length () / (double) BAR);
	++slot;

	/* a sound that is held: recorded, stretched, launched, switched and stopped */
	a.input = [] (int, samplepos_t p) { return (float) (.5 * sin (2 * M_PI * 1000.37 * p / SR)); };
	a.reset (); W = 0;
	go (a, 50000, N);
	long const e = arm_now (a, slot, BBT_Offset (1, 0, 0)) + BAR;
	go (a, e, N);
	a.input = nullptr;
	go (a, e + 3 * BAR + 1000, N);
	check (largest_step (a, e + BAR) < .09 && largest_step (a, e + 2 * BAR) < .09, "a held sound, recorded: steps of %.3f at the seams", largest_step (a, e + BAR));

	a.load (30, wav ("h1 120bpm", tone (400, BAR)));
	a.load (31, wav ("h2 120bpm", tone (523, BAR)));
	for (double bpm : { 120., 97., 131. }) {
		set_tempo (bpm);
		long const bar = lrint (240. * SR / bpm);
		settings (a[30], true); settings (a[31], true);
		a.reset ();
		a.run (1000, N); a[30].bang ();
		a.run (4 * bar + 5000, N); a[31].bang ();
		a.run (6 * bar + 5000, N); a.tb->stop_all_quantized ();
		a.run (8 * bar, N);
		float w = 0;
		for (int b = 1; b < 8; ++b) {
			w = std::max (w, largest_step (a, b * bar));
		}
		check (w < .05, "held sounds at %.0f bpm: launched, looped, switched and stopped with steps of %.3f", bpm, w);
	}
	set_tempo (120);

	/* all of it, also if it lasts a whole number of blocks of the stretcher */
	{
		long const L = 96 * 1024;
		a.load (30, wav ("whole", tone (2000, L)));
		a.a (30).set_segment_tempo (4 * 60. * SR / L);
		settings (a[30], true);
		a[30].set_follow_action0 (FollowAction (FollowAction::Stop));
		a[30].update_properties ();
		set_tempo (100); a.reset (); a[30].bang (); a.run (2 * 115200, N);
		long last = 0;
		for (long k = 0; k < (long) a.out[0].size (); ++k) {
			last = fabsf (a.out[0][k]) > .1 ? k : last;
		}
		check (labs (last - 115200) < 300, "a stretched clip ends %.1f ms before its end", (115200 - last) * 1000. / SR);
		set_tempo (120);
	}

	/* slots: cleared and brought back, things that do not belong there, channels */
	a[30].set_name ("mine"); a[30].set_gain (.5); a[30].update_properties ();
	a.reset (); a.tb->clear_slot (30);
	check (!a[30].playable () && a.tb->cleared_clip (30) == "mine", "cleared: %s", a.tb->cleared_clip (30).c_str ());
	a.tb->restore_slot (30); a.wait (30, std::shared_ptr<Region> ());
	check (a[30].playable () && a[30].name () == "mine" && a[30].gain () == .5f && a.tb->cleared_clip (30).empty (), "and back: %s, gain %.2f", a[30].name ().c_str (), a[30].gain ());
	std::shared_ptr<Region> const had = a[30].the_region ();
	check (!a.tb->set_from_path (30, mid ("no", { { 0, 100, 60, 0 } }, 4)) && !a.tb->set_from_selection (30, m[0].the_region ()), "MIDI is refused in an audio slot");
	g_usleep (100000); a.quiet ();
	check (a[30].the_region () == had, "and the slot keeps what it had");
	{
		Rig one (false, 1);
		vector<vector<float>> x (2, vector<float> (BAR));
		for (int k = 0; k < BAR; ++k) { x[0][k] = .2; x[1][k] = .6; }
		one.load (0, wav ("two 120bpm", x)); settings (one[0]);
		one.reset (); one[0].bang (); one.run (BAR, N);
		check (fabsf (one.out[0][50000] - .4f) < .01, "a stereo file on a mono track is mixed: %.2f", one.out[0][50000]);
	}

	/* the right follow action, without a left one */
	a.load (31, wav ("r2 120bpm", ramp (BAR)));
	a.load (30, wav ("r1 120bpm", ramp (BAR)));
	settings (a[30]); settings (a[31]);
	a[30].set_follow_action0 (FollowAction (FollowAction::None)); a[30].set_follow_action1 (FollowAction (FollowAction::ForwardTrigger)); a[30].set_follow_action_probability (100); a[30].update_properties ();
	a.reset (); a[30].bang (); a.run (BAR + 5000, N);
	check (playing (a) == 31, "None to the left and 100 %% to the right: %d plays (31)", playing (a));

	/* launched, and cleared before it starts */
	m.load (30, mid ("e1", { { 0, 400, 60, 0 } }, 4)); m.load (31, mid ("e2", { { 0, 400, 61, 0 } }, 4));
	settings (m[30]); settings (m[31]);
	m.reset (); m[30].bang (); m.run (BAR + 5000, N);
	m[31].bang (); m.one (N); m[31].set_region (nullptr); m.run (4 * BAR + 5000, N);
	m[30].bang (); m.run (7 * BAR, N);
	check (playing (m) == 30, "the next one still starts after a clip was launched and then cleared: %d (30)", playing (m));

	/* cleared while it is being written */
	set_tempo (480);
	a.input = [] (int, samplepos_t) { return .1f; };
	int left = 0;
	std::mt19937 g (1);
	for (int i = 0; i < 40; ++i) {
		a.reset (); a[31].set_region (nullptr); a.run (512, N);
		S->_transport_sample = a.pos; arm (a, 31, BBT_Offset (1 + g () % 4, 0, 0));
		for (int k = 0; k < 9000 && a.tb->_arm_info.load (); ++k) { a.one (N); }
		for (int k = g () % 3; k; --k) { a.one (N); }
		g_usleep (g () % 2000);
		a.tb->clear_slot (31);
		for (int k = 0; k < 500 && (a[31].playable () || a[31].the_region ()); ++k) { a.one (N); g_usleep (1000); }
		left += a[31].playable () || a[31].the_region ();
	}
	check (!left, "40 recordings cleared at once: %d still there", left);
	a.input = nullptr;
	Config->set_max_audio_clip_duration (longest);
	set_tempo (120);

	/* a tempo that changes: while recording, and under a clip. Last: the points stay in the map */
	auto point = [] (double bpm, int bar) { auto tm = TempoMap::write_copy (); tm->set_tempo (Tempo (bpm, 4), BBT_Argument (bar, 1, 0)); TempoMap::update (tm); TempoMap::fetch (); };
	{
		vector<vector<float>> x (2, vector<float> (16 * BAR));
		for (int b = 0; b < 64; ++b) { for (int k = 0; k < 400; ++k) { x[0][b * BEAT + k] = x[1][b * BEAT + k] = .8 * exp (-k / 60.) * (k % 2 ? 1 : -1); } }
		a.load (30, wav ("clicks 120bpm", x));
		settings (a[30], true);
	}
	point (80, 4);
	a.reset (); a[30].bang (); a.run (TempoMap::use ()->sample_at (Beats (33, 0)), N);
	double w = 0;
	for (int b = 0; b < 32; ++b) {
		long const c = TempoMap::use ()->sample_at (Beats (b, 0));
		float pk = 0; long f = 0;
		for (long k = std::max (0L, c - 4000); k < c + 4000; ++k) { pk = std::max (pk, fabsf (a.out[0][k])); }
		for (long k = std::max (0L, c - 4000); k < c + 4000; ++k) { if (fabsf (a.out[0][k]) > .5 * pk) { f = k; break; } }
		w = std::max (w, fabs (f - c) * 1000. / SR);
	}
	check (w < 4, "120 -> 80 bpm under a clip: its beats are at most %.1f ms off", w);
	a.load (31, wav ("gone 120bpm", ramp (BAR))); a[31].set_region (nullptr); a.one (N);
	a.reset (); W = 0; go (a, 50000, N);
	long const s2 = arm_now (a, 31, BBT_Offset (2, 0, 0));
	go (a, s2 + 6 * BAR, N);
	check (recorded (a, 31) && fabs (a.a (31)._beatcnt - 8) < .01, "recorded through a tempo change: %.3f beats", a.a (31)._beatcnt);
}

static void
scenes (int N)
{
	int const BAR = 96000, BEAT = 24000;
	{
		auto map = TempoMap::write_copy ();
		while (map->n_meters () > 1) { map->remove_meter (map->meters ().back ()); }
		TempoMap::update (map);
	}
	set_tempo (120);
	Rig a, m (true);
	string const one = wav ("s1 120bpm", ramp (BAR)), four = wav ("s4 120bpm", ramp (4 * BAR));
	auto neg = ramp (4 * BAR);
	for (auto& c : neg) { for (auto& x : c) { x = -x; } }
	string const other = wav ("neg 120bpm", neg);
	string const notes = mid ("sn", { { 0, 400, 60, 0 }, { 960, 400, 61, 0 }, { 1920, 400, 62, 0 }, { 2880, 400, 63, 0 } }, 4);
	string const longer = mid ("sl", { { 0, 3000, 40, 0 }, { 3840, 9000, 44, 0 }, { 13440, 400, 54, 0 } }, 16);

	/* --- memory */
	a.load (0, wav ("big 120bpm", ramp (32 * BAR))); settings (a[0]);
	{
		auto ar = std::dynamic_pointer_cast<AudioRegion> (a[0].the_region ());
		ar->trim_end (timepos_t (ar->position_sample () + 32 * BAR - 100)); a.one (N);
		long const before = memory ();
		for (int i = 1; i < 25; ++i) { ar->trim_end (timepos_t (ar->position_sample () + 32 * BAR - i * 1000)); a.one (N); }
		for (int i = 0; i < 25; ++i) { ar->set_scale_amplitude (1 - i / 100.f); }
		a.one (N); g_usleep (100000);
		check (memory () - before < 150, "50 edits of a clip of 24 MB: %ld MB more", memory () - before);
	}

	/* --- the transport loop */
	{
		int wrong = 0;
		for (samplepos_t from : { 0, BAR + BEAT }) for (int len : { 2 * BAR, BAR + BEAT, BEAT / 2 }) for (auto const& f : { notes, longer }) {
			m.reset (); m[0].set_region (nullptr); m.one (N); m.load (0, f); settings (m[0]);
			m[0].set_quantization (BBT_Offset (-1, 0, 0)); m[0].update_properties ();
			m.reset (from);
			Location loop (*S, timepos_t (from), timepos_t (samplepos_t (from + len)), "Loop", Location::IsAutoLoop);
			m.tb->_loop_location = &loop;
			vector<double> due;
			for (int k = 0; k < 40; ++k) {
				if (f == notes) { due.push_back (k); } else { for (int x : { 0, 4, 14 }) { due.push_back (k * 16 + x); } }
			}
			m[0].bang ();
			samplepos_t total = 0;
			size_t n = 0;
			while (total < 10 * BAR) {
				m.ev.clear ();
				samplepos_t const p = m.pos;
				m.one (N);
				for (auto& e : m.ev) {
					if ((e.a & 0xf0) == 0x90 && e.c) { double const at = (total + e.t - p) / double (BEAT); if (at >= 39.99) { continue; } if (fabs (at - due[n]) > .01) { ++wrong; printf ("   loop %ld+%d %s: note %d at %.4f not %.4f\n", (long) from, len, f == notes ? "4" : "16", (int) n, at, due[n]); } ++n; }
				}
				total += m.pos - p;
				if (m.pos >= from + len) { m.pos -= len; }
			}
			wrong += llabs ((long) n - (f == notes ? 40 : 8));
			m.tb->_loop_location = 0;
		}
		check (!wrong, "MIDI clips in transport loops where they do not fit: %d wrong notes", wrong);
	}

	{
		a.reset (); a[0].set_region (nullptr); a.one (N); a.load (0, one); settings (a[0]);
		a[0].set_quantization (BBT_Offset (-1, 0, 0)); a[0].update_properties ();
		int const len = BAR + BEAT + 100;
		a.reset ();
		Location loop (*S, timepos_t (samplepos_t (0)), timepos_t (samplepos_t (len)), "Loop", Location::IsAutoLoop);
		a.tb->_loop_location = &loop;
		a[0].bang ();
		while (a.out[0].size () < size_t (8 * BAR)) { a.one (N); if (a.pos >= len) { a.pos -= len; } }
		a.tb->_loop_location = 0;
		long bad = 0;
		for (size_t k = 0; k < a.out[0].size (); ++k) { bad += llabs (idx (a.out[0][k]) - long (k % BAR)) > 40; }
		check (!bad, "and an audio clip, when the loop ends within a buffer: %ld wrong samples", bad);
		a.reset ();
	}

	/* --- a scene with a tempo of its own */
	m.reset ();
	a[0].set_region (nullptr);
	a.load (0, one); settings (a[0], true);
	m.load (0, notes); settings (m[0]);
	{
		ArtesaClips::SceneInfo si;
		si.bpm = 90;
		ArtesaClips::set_scene_info (*S, 5, si);
		m.reset (); m[0].bang ();
		samplepos_t const click = 4 * BAR + 57600;
		m.run (click, N);
		S->_transport_sample = click;
		ArtesaClips::apply_scene (*S, 5);
		string const t = tempos ();
		m.run (click + 4 * BAR, N);
		double worst = 0, last = -1, gap = 0;
		for (auto& e : m.ev) {
			if ((e.a & 0xf0) == 0x90 && e.c) {
				double const b = beat_of (e.t);
				worst = std::max (worst, fabs (b - round (b)));
				gap   = last < 0 ? 0 : std::max (gap, b - last);
				last  = b;
			}
		}
		check (t == " 0:120 20:90" && worst < .01 && gap < 1.01, "a scene changes the tempo at its bar, and not before:%s; notes %.3f beats off, %.2f apart", t.c_str (), worst, gap);
		S->_transport_sample = 0;
		si.bpm = 120;
		ArtesaClips::set_scene_info (*S, 5, si);
		ArtesaClips::apply_scene (*S, 5);
		check (tempos () == " 0:120", "from the start again:%s", tempos ().c_str ());

		si.bpm = 100;
		ArtesaClips::set_scene_info (*S, 5, si);
		Location* cue = new Location (*S, timepos_t (Beats (8, 0)), timepos_t (Beats (8, 0)), "c", Location::Flags (Location::IsMark | Location::IsCueMarker), 5);
		S->locations ()->add (cue);
		string const there = tempos ();
		cue->move_to (timepos_t (Beats (12, 0)));
		string const moved = tempos ();
		/* the same tempo was already there, from launching the scene; from the start again, only the marker is left */
		S->locations ()->remove (cue);
		S->_transport_sample = 5 * BEAT;
		ArtesaClips::apply_scene (*S, 5);
		cue = new Location (*S, timepos_t (Beats (8, 0)), timepos_t (Beats (8, 0)), "c", Location::Flags (Location::IsMark | Location::IsCueMarker), 5);
		S->locations ()->add (cue);
		S->_transport_sample = 0;
		ArtesaClips::apply_scene (*S, 6);
		string const kept = tempos ();
		S->locations ()->remove (cue);
		check (kept == " 0:120 8:100", "the tempo of a cue marker stays after launching another scene:%s", kept.c_str ());
		check (there == " 0:120 8:100" && moved == " 0:120 12:100" && tempos () == " 0:120", "cue markers of a scene with a tempo:%s;%s;%s", there.c_str (), moved.c_str (), tempos ().c_str ());
		ArtesaClips::set_scene_info (*S, 5, ArtesaClips::SceneInfo ());
	}
	for (double bpm : { 90., 140. }) {
		set_tempo (120);
		m.reset (); m[0].bang ();
		samplepos_t const when = 4 * BAR + 57600;
		m.run (when, N); set_tempo (bpm); m.run (when + 4 * BAR, N);
		bool   ok   = true;
		double last = -1;
		for (auto& e : m.ev) {
			if ((e.a & 0xf0) == 0x90 && e.c && e.t > when) {
				double const b = beat_of (e.t);
				ok = ok && fabs (b - round (b)) < .01 && lrint (b) % 4 == e.b - 60 && (last < 0 || b - last < 1.01);
				last = b;
			}
		}
		check (ok && last > 0, "120 to %.0f bpm by hand: in time with the bars", bpm);
	}
	set_tempo (120);

	/* --- cue markers and the transport */
	{
		a.reset ();
		S->_cue_events.clear ();
		S->_cue_events.push_back (CueEvent (0, 0));
		a.tb->fast_forward (S->_cue_events, 3 * BAR + 5000);
		a.speed = 0; a.pos = 3 * BAR + 5000; a.one (N);
		bool const waits = a.tb->_locate_armed;
		a.tb->fast_forward (S->_cue_events, 0);
		a.pos = 0; a.one (N);
		check (waits && !a.tb->_locate_armed, "after a cue and back at the start, clips can start the transport");
		a.speed = 1;
		S->_cue_events.clear ();
		a.reset ();
	}

	/* --- a scene stays the active one during the pre-roll */
	a[0].set_region (nullptr); a.one (N);
	a.load (0, one); settings (a[0]);
	for (auto style : { Trigger::Toggle, Trigger::Gate, Trigger::ReTrigger }) {
		a[0].set_launch_style (style); a[0].update_properties ();
		a.reset ();
		S->_active_cue.store (0); TriggerBox::new_cue ();
		a.run (BEAT, N);
		S->_active_cue.store (-1);
		a.run (3 * BAR, N);
		auto const s = a.spans ();
		check (sounds (s, 0, 0, 0, BAR) && sounds (s, 1, BAR, 0, BAR) && sounds (s, 2, 2 * BAR, 0, BAR), "launched once by its scene, style %d:%s", (int) style, a.str (s, 3).c_str ());
	}
	settings (a[0]);

	/* --- legato in a scene */
	a[0].set_region (nullptr);
	a.load (0, four); a.load (1, other); settings (a[0]); settings (a[1]);
	a[1].set_legato (true); a[1].update_properties ();
	a.reset (); a[0].bang (); a.run (BAR + BEAT + 5000, N);
	a.tb->_active_scene = 1; a.run (3 * BAR, N);
	{
		size_t k = 0;
		while (k < a.out[0].size () && a.out[0][k] >= 0) { ++k; }
		check (llabs ((long) k - 2 * BAR) < 100 && labs (idx (-a.out[0][k + 500]) - (long) k - 500) < 3, "a legato clip waits for its scene: at %.3f bars, sample %ld", k / double (BAR), idx (-a.out[0][k + 500]) - 500);
	}
	a[1].set_legato (false);

	/* --- saving */
	a.reset (); a[0].bang (); a.run (BEAT, N);
	a[0].set_launch_style (Trigger::Toggle); a[0].set_follow_count (3); a[0].set_quantization (BBT_Offset (2, 0, 0)); a[0].set_gain (.5);
	a.run (2 * BEAT, N);
	{
		XMLNode& x (a[0].get_state ());
		string l, f, q; float g = 0;
		x.get_property ("launch-style", l); x.get_property ("follow-count", f); x.get_property ("quantization", q); x.get_property ("gain", g);
		check (l == "Toggle" && f == "3" && q == "2|0|0" && fabs (g - .5) < 1e-3, "settings changed while a clip plays are saved: %s, %s times, %s, gain %.2f", l.c_str (), f.c_str (), q.c_str (), g);
		delete &x;
	}

	/* --- a copy of a track */
	a.reset (); m.reset ();
	for (Rig* r : { &a, &m }) {
		XMLNode   st (r->tr->get_state ());
		RouteList l  = S->new_route_from_template (1, PresentationInfo::max_order, st, "copy", SharePlaylist);
		auto      c  = l.empty () ? std::shared_ptr<TriggerBox> () : l.front ()->triggerbox ();
		auto      o  = c ? c->trigger (0)->the_region () : std::shared_ptr<Region> ();
		auto      is = (*r)[0].the_region ();
		check (o && o != is && (r == &a || o->source () != is->source ()), "the %s clips of a duplicated track are its own", r == &a ? "audio" : "MIDI");
	}

	/* --- clips recorded to the arrangement, and then replaced */
	settings (a[0]);
	{
		auto const was = a[0].the_region ()->name ();
		a.tr->playlist ()->clear ();
		TriggerBox::set_clip_recording (true);
		ClipRecord r1 (a.tb.get (), 0, &a[0], a[0].the_region ()->id (), 0, 0, 1), r2 (a.tb.get (), -1, 0, PBD::ID (0), 4 * BAR, 4 * BAR, 1);
		TriggerBox::clip_records.write (&r1, 1); TriggerBox::clip_records.write (&r2, 1);
		a.load (0, one);
		g_usleep (200000);
		S->_transport_sample = 4 * BAR;
		ArtesaClips::flush_clip_recording (*S);
		TriggerBox::set_clip_recording (false);
		string     n;
		samplecnt_t len = 0;
		a.tr->playlist ()->foreach_region ([&] (std::shared_ptr<Region> x) { n = x->name (); len = x->length_samples (); });
		check (n.compare (0, was.size (), was) == 0 && len == 4 * BAR, "a clip that was replaced after it sounded: '%s' in the arrangement", n.c_str ());
	}

	/* --- and while the tempo changes */
	{
		a.reset (); a[0].set_region (nullptr); a.one (N); a.load (0, one); settings (a[0], true);
		a.tr->playlist ()->clear ();
		auto map = TempoMap::write_copy ();
		map->set_tempo (Tempo (90, 4), timepos_t (Beats (8, 0)));
		TempoMap::update (map); TempoMap::fetch ();
		samplepos_t const stop = TempoMap::use ()->sample_at (Beats (16, 0));
		ClipRecord r1 (a.tb.get (), 0, &a[0], a[0].the_region ()->id (), 0, 0, 1);
		TriggerBox::clip_records.write (&r1, 1);
		S->_transport_sample = stop;
		ArtesaClips::flush_clip_recording (*S);
		std::map<samplepos_t, samplecnt_t> rs;
		a.tr->playlist ()->foreach_region ([&] (std::shared_ptr<Region> x) { rs[x->position_sample ()] = x->length_samples (); });
		std::ostringstream o;
		for (auto const& x : rs) { o << " " << beat_of (x.first) << "+" << x.second; }
		check (rs.size () == 4 && rs.count (2 * BAR) && labs (rs[2 * BAR] - 128000) < 3 && rs[BAR] == BAR, "a clip recorded to the arrangement over a change of tempo:%s", o.str ().c_str ());
		map = TempoMap::write_copy ();
		map->remove_tempo (map->tempos ().back ());
		TempoMap::update (map); TempoMap::fetch ();
	}

	/* --- pads go with their tracks */
	{
		auto hit = [&] (int note) {
			int x = -99, y = -99;
			TriggerBox::lookup_custom_midi_binding ({ 0x90, uint8_t (note) }, x, y);
			return x == -99 ? std::shared_ptr<TriggerBox> () : S->triggerbox_at (x);
		};
		for (Rig* r : { &a, &m }) { r->tr->presentation_info ().set_trigger_track (true); }
		S->reassign_track_numbers ();
		TriggerBox::clear_custom_midi_bindings ();
		TriggerBox::add_custom_midi_binding ({ 0x90, 50 }, m.tb->order (), 0);
		bool const at_first = hit (50) == m.tb;
		a.tr->presentation_info ().set_trigger_track (false);
		S->reassign_track_numbers ();
		bool const hidden = hit (50) == m.tb;
		a.tr->presentation_info ().set_trigger_track (true);
		a.tr->set_presentation_order (1000);
		S->reassign_track_numbers ();
		check (at_first && hidden && hit (50) == m.tb, "a pad goes with its track, wherever that is moved to");
		TriggerBox::clear_custom_midi_bindings ();
	}

	/* --- a track is removed while its clip is being loaded */
	{
		string const big = wav ("huge", ramp (60 * BAR));
		bool         ok  = true;
		for (int k = 0; k < 4; ++k) {
			std::shared_ptr<Route>    r = S->new_audio_track (2, 2, std::shared_ptr<RouteGroup> (), 1, "Z", PresentationInfo::max_order, Normal, false, true).front ();
			std::weak_ptr<TriggerBox> w (r->triggerbox ());
			r->triggerbox ()->set_from_path (0, big);
			g_usleep (k * 15000);
			S->remove_route (r);
			r.reset ();
			ok = ok && w.expired ();
		}
		g_usleep (500000);
		check (ok, "tracks removed while they load a clip");
	}
}

/* what launches clips, and what calls that off: cues, scenes, follow actions, a second press */
static void
launching (int N)
{
	int const BAR = 96000, BEAT = 24000;
	set_tempo (120);
	CueBehavior const behaviour = S->config.get_cue_behavior ();
	S->config.set_cue_behavior (FollowCues);
	Rig a, b, m (true);
	string const beats2 = wav ("two beats 120bpm", ramp (2 * BEAT)), bar = wav ("one bar 120bpm", ramp (BAR));
	auto cues = [] (vector<std::pair<int, samplepos_t> > const& v) {
		S->_cue_events.clear ();
		for (auto const& c : v) { S->_cue_events.push_back (CueEvent (c.first, c.second)); }
	};
	auto sounding = [] (Rig& r) { long n = 0; for (float f : r.out[0]) { n += f != 0; } return n; };

	/* --- a slot that had a stretched clip, recorded again */
	a.load (0, wav ("slow 90bpm", ramp (2 * 128000))); settings (a[0], true);
	a.reset (); a[0].bang (); a.run (BAR, N);
	a.tb->clear_slot (0); a.reset ();
	a.tb->_capture_offset = 0;
	W = 0;
	a.input = [&a] (int, samplepos_t p) { return (W + (p - a.pos) + 1) / 8388608.f; };
	go (a, 50000, N);
	{
		long const st = arm_now (a, 0, BBT_Offset (1, 0, 0)), end = st + BAR;
		a.input = [&a, end] (int, samplepos_t p) { return W + (p - a.pos) < end ? (W + (p - a.pos) + 1) / 8388608.f : 0.f; };
		go (a, end + 4 * BAR, N);
		NEED (recorded (a, 0));
		long wrong = 0;
		for (long k = end; k < end + 4 * BAR - N; ++k) {
			long const ph = (k - end) % BAR;
			wrong += ph > 100 && ph < BAR - 260 && labs (idx (a.out[0][k]) - (st + ph)) > 2;
		}
		check (!wrong, "recorded where there was a clip with another tempo: %ld samples wrong in 4 passes", wrong);
		a.input = nullptr;
	}

	/* --- a cue is where it is, and not where the buffer starts */
	a.load (1, beats2); settings (a[1]);
	a[1].set_quantization (BBT_Offset (-1, 0, 0)); a[1].set_follow_action0 (FollowAction (FollowAction::Stop)); a[1].update_properties ();
	long off = 0;
	for (samplepos_t p : { 50000, 77123, 100777, 130999 }) {
		cues ({ { 1, p } });
		a.reset (); a.run (p + 20000, N);
		auto const s = a.spans ();
		off = s.empty () ? 999999 : std::max<long> (off, llabs (s[0].t - p));
	}
	check (off < 2, "a cue without quantization: %ld samples off", off);

	/* --- launched by a scene: as often as it says, whatever its style, also if launched twice */
	for (int style : { Trigger::OneShot, Trigger::ReTrigger, Trigger::Gate, Trigger::Toggle, Trigger::Repeat }) {
		a[1].set_quantization (BBT_Offset (1, 0, 0)); a[1].set_launch_style ((Trigger::LaunchStyle) style); a[1].set_follow_count (3); a[1].update_properties ();
		cues ({ { 1, BAR } });
		a.reset (); a.run (8 * BAR, N);
		check (llabs (sounding (a) - 6 * BEAT) < 300, "3 times, launched by a cue, style %d: sounds for %.2f beats", style, sounding (a) / (double) BEAT);
	}
	a[1].set_launch_style (Trigger::OneShot); a[1].update_properties ();
	cues ({ { 1, 0 }, { 1, 20000 } });
	a.reset (); a.run (8 * BAR, N);
	check (llabs (sounding (a) - 6 * BEAT) < 300, "3 times, and its scene launched again while it plays: %.2f beats", sounding (a) / (double) BEAT);
	cues ({});

	/* --- the next one comes in time, also in the silence after the sound of this one */
	cues ({});
	a.load (2, bar); settings (a[2]);
	a[1].set_follow_count (1); settings (a[1]); a[1].set_use_follow_length (true); a[1].set_follow_length (BBT_Offset (2, 0, 0)); a[1].update_properties ();
	off = 0;
	for (samplepos_t at : { BEAT, 3 * BEAT, 5 * BEAT }) {
		for (int beats : { 1, 4 }) {
			a[2].set_quantization (beats == 4 ? BBT_Offset (1, 0, 0) : BBT_Offset (0, 1, 0)); a[2].update_properties ();
			a.reset (); a[1].bang (); a.run (at + 1000, N); a[2].bang (); a.run (4 * BAR, N);
			long const due = (at / (beats * BEAT) + 1) * beats * BEAT;
			long first = -1;
			for (auto const& x : a.spans ()) { first = x.l == BAR && first < 0 ? x.t : first; }
			off = std::max (off, std::abs (first - due));
		}
	}
	check (off < 3, "launched in the silent part of another clip: %ld samples late", off);
	a[1].set_use_follow_length (false);

	/* --- and until then this one goes round, also if its pass ends on a bar */
	a.reset (); m.reset ();
	for (Rig* r : { &a, &m }) {
		r->load (2, r == &a ? bar : mid ("onbar", { { 0, 300, 60, 0 }, { 960, 300, 61, 0 }, { 1920, 300, 62, 0 }, { 2880, 300, 63, 0 } }, 4));
		r->load (3, r == &a ? beats2 : mid ("nextone", { { 0, 300, 70, 0 } }, 4));
		settings ((*r)[2]); settings ((*r)[3]);
		(*r)[3].set_quantization (BBT_Offset (4, 0, 0)); (*r)[3].update_properties ();
		r->reset (); (*r)[2].bang (); r->run (BAR / 2, N); (*r)[3].bang (); r->run (4 * BAR - N, N);
	}
	{
		int n = 0;
		for (auto& e : m.ev) { n += (e.a & 0xf0) == 0x90 && e.c; }
		check (n == 16 && llabs (sounding (a) - 4 * BAR + N) < 10, "a loop of one bar goes on for 4 bars, until the next one can start: %d notes, %.2f bars", n, sounding (a) / (double) BAR);
	}

	a[2].set_launch_style (Trigger::ReTrigger); a[2].set_quantization (BBT_Offset (4, 0, 0)); a[2].update_properties ();
	a.reset (); a[2].bang (); a.run (BAR / 2, N); a[2].bang (); a.run (8 * BAR - N, N);
	check (llabs (sounding (a) - 8 * BAR + N) < 10, "and Retrigger, until it starts again: %.2f bars", sounding (a) / (double) BAR);

	/* --- a cue exactly on the bar where a loop goes round, wherever the buffer begins */
	a.reset (); m.reset ();
	a[1].set_follow_count (1); a[2].set_follow_count (1);
	settings (a[1]); settings (a[2]);
	off = 0;
	for (samplepos_t shift : { 0, 100 }) {
		cues ({ { 1, 0 }, { 2, 2 * BAR }, { CueRecord::stop_all, 4 * BAR } });
		a.reset (); a.run (shift, N); a.run (6 * BAR, N);
		auto const s = a.spans ();
		long first = -1, last = 0;
		for (auto const& x : s) { first = x.l == BAR && first < 0 ? x.t : first; last = std::max<long> (last, x.t + x.l); }
		off = std::max (off, std::max (std::abs (first - 2 * BAR), std::abs (last - 4 * BAR)));
	}
	cues ({});
	check (off < 3, "a cue and a stop on the bar where a loop goes round: %ld samples late", off);

	/* --- a second press of Toggle */
	settings (a[1]); a[1].set_launch_style (Trigger::Toggle); a[1].update_properties ();
	a.reset (); a.run (BEAT, N); a[1].bang (); a.run (2 * BEAT, N); a[1].bang (); a.run (4 * BAR, N);
	check (!sounding (a), "Toggle pressed again before it starts: silence");
	a.load (2, bar); settings (a[2]);
	a.reset (); a[2].bang (); a.run (BEAT, N); a[1].bang (); a.run (2 * BEAT, N); a[1].bang (); a.run (4 * BAR, N);
	check (playing (a) == 2 && llabs (sounding (a) - 4 * BAR) < 10, "and while another one plays: that one goes on");

	/* --- what is replaced can be brought back */
	a.reset ();
	a[2].set_name ("first"); a[2].update_properties ();
	a.load (2, beats2);
	check (a.tb->cleared_clip (2) == "first", "a clip that was replaced can come back: '%s'", a.tb->cleared_clip (2).c_str ());

	for (int style : { Trigger::Gate, Trigger::Repeat }) {
		a.load (2, bar); settings (a[2]); a[2].set_launch_style ((Trigger::LaunchStyle) style); a[2].update_properties ();
		a.reset (); a[2].bang (); a.run (BEAT, N);
		auto old = a[2].the_region ();
		a.tb->set_from_path (2, beats2);
		for (int i = 0; i < 200 && !a.tb->all_triggers[2]->replacement_ready (); ++i) { g_usleep (10000); }
		a.run (BAR + BEAT, N);
		check (a[2].the_region () != old && playing (a) == 2, "a file loaded over a clip that is held, style %d", style);
	}
	a.reset ();

	/* --- a quarter is a quarter, also in 7/8 */
	set_tempo (120, 7, 8);
	a.load (2, bar); settings (a[2]);
	a[2].set_launch_style (Trigger::Repeat); a[2].set_quantization (BBT_Offset (0, 1, 0)); a[2].update_properties ();
	m.load (2, mid ("rep", { { 0, 300, 60, 0 }, { 480, 300, 61, 0 }, { 960, 300, 62, 0 } }, 4)); settings (m[2]);
	m[2].set_launch_style (Trigger::Repeat); m[2].set_quantization (BBT_Offset (0, 1, 0)); m[2].update_properties ();
	a.reset (); a[2].bang (); a.run (10 * BEAT, N);
	m.reset (); m[2].bang (); m.run (10 * BEAT - 100, N);
	{
		auto const s = a.spans ();
		int n = 0, other = 0;
		for (auto& e : m.ev) { if ((e.a & 0xf0) == 0x90 && e.c) { n += e.b == 61; other += e.b == 62; } }
		check (s.size () == 10 && sounds (s, 3, 3 * BEAT, 0, BEAT) && n >= 9 && !other, "Repeat each 1/4 in 7/8:%s; notes on the second eighth %d", a.str (s, 2).c_str (), n);
	}
	set_tempo (120);

	/* --- to go to a place sounds like having played until there */
	a.reset (); m.reset ();
	a.load (0, bar); a.load (1, beats2); a.load (2, wav ("three beats 120bpm", ramp (3 * BEAT)));
	b.load (0, bar); b.load (1, beats2); b.load (2, wav ("three beats, too 120bpm", ramp (3 * BEAT)));
	for (Rig* r : { &a, &b }) {
		for (int i = 0; i < 3; ++i) { settings ((*r)[i]); }
		(*r)[0].set_follow_count (2); (*r)[0].set_follow_action0 (FollowAction (FollowAction::ForwardTrigger)); (*r)[0].update_properties ();
		(*r)[1].set_quantization (BBT_Offset (2, 0, 0)); (*r)[1].update_properties ();
		(*r)[2].set_follow_count (3); (*r)[2].set_follow_action0 (FollowAction (FollowAction::Stop)); (*r)[2].update_properties ();
	}
	struct { const char* what; vector<std::pair<int, samplepos_t> > c; } const ways[] = {
		{ "one clip", { { 0, 0 } } },
		{ "a follow action to one with another grid", { { 0, BAR } } },
		{ "the next one waits for its grid", { { 2, 0 }, { 1, 2 * BAR + BEAT } } },
		{ "a stop", { { 1, 0 }, { CueRecord::stop_all, 2 * BAR + BEAT }, { 2, 5 * BAR } } },
		{ "twice the same", { { 2, 0 }, { 2, BEAT }, { 0, 4 * BAR } } } };
	for (auto const& w : ways) {
		cues (w.c);
		long wrong = 0;
		for (samplepos_t p : { 2 * BAR, 2 * BAR + 2 * BEAT, 3 * BAR, 3 * BAR + 777, 4 * BAR + BEAT, 6 * BAR }) {
			a.reset (); a.run (p + 4 * BAR, N);
			b.reset (); b.pos = b.out0 = p; b.speed = 0;
			b.tb->non_realtime_locate (p); b.one (N);
			for (auto& o : b.out) { o.clear (); }
			b.speed = 1; b.run (p + 4 * BAR, N);
			for (long k = 300; k < 4 * BAR; ++k) { wrong += labs (idx (a.out[0][p + k]) - idx (b.out[0][k])) > 2 && idx (a.out[0][p + k]) % BEAT > 300 && idx (b.out[0][k]) % BEAT > 300; }
		}
		check (!wrong, "located, against played from the start, %s: %ld samples differ", w.what, wrong);
	}
	cues ({});
	S->config.set_cue_behavior (behaviour);
}

static void
random_use (int N)
{
	int const BAR = 96000;
	Rig a, m (true);
	vector<string> aw, mw;
	for (int i = 0; i < 6; ++i) { aw.push_back (wav ("f" + std::to_string (i) + (i % 2 ? " 120bpm" : ""), ramp (i == 3 ? 24000 : i == 4 ? 72000 : BAR * (1 + i % 2)))); vector<std::array<int, 4>> n; for (int k = 0; k < 4 * (1 + i % 3); ++k) n.push_back ({ k * 960 + 40 * i, 700 + 60 * i, 60 + k, i % 3 }); mw.push_back (mid ("f" + std::to_string (i), n, 4 * (1 + i % 3))); a.load (i, aw[i]); m.load (i, mw[i]); }
	std::mt19937 g (getenv ("SEED") ? atoi (getenv ("SEED")) : 1); auto R = [&] (int n) { return (int) (g () % n); }; long ops = 0; int worst = 0; BBT_Offset qs[] = { BBT_Offset (1, 0, 0), BBT_Offset (0, 1, 0), BBT_Offset (0, 0, 480), BBT_Offset (-1, 0, 0), BBT_Offset (2, 0, 0) };
	std::map<int, int> on; size_t seen = 0; int hung = 0, junk = 0, loads = 0, recs = 0, steps = getenv ("STEPS") ? atoi (getenv ("STEPS")) : 500; float peak = 0;
	a.input = [] (int, samplepos_t t) { return (t % 1000) / 8388608.f; };
	for (int step = 0; step < steps; ++step) { Rig& r = R (2) ? a : m; int n = R (8); Trigger& t = r[n]; ++ops; int op = R (30); string& path = (&r == &a ? aw : mw)[R (6)];
		switch (op) { case 0: case 1: case 2: case 3: t.bang (R (100) / 100.f); break; case 4: t.unbang (); break; case 5: r.tb->stop_all_quantized (); break; case 6: if (!R (3)) r.tb->stop_all_immediately (); break; case 7: t.set_launch_style ((Trigger::LaunchStyle) R (5)); break; case 8: t.set_quantization (qs[R (5)]); break; case 9: t.set_follow_count (1 + R (3)); break; case 10: t.set_follow_action0 (FollowAction ((FollowAction::Type) R (8), R (2) ? FollowAction::Targets () : FollowAction::Targets (R (256)))); break; case 11: t.set_use_follow_length (R (2)); t.set_follow_length (BBT_Offset (0, 1 + R (7), 0)); break; case 12: t.set_stretchable (R (2)); break; case 13: r.tb->bang_trigger_at (n, 1); break;
			case 14: if (!R (4)) { set_tempo (70 + R (110), R (4) ? 4 : 3); a.tb->tempo_map_changed (); m.tb->tempo_map_changed (); } break;
			case 15: if (t.the_region () && !R (2)) { auto g2 = t.the_region (); long l = 6000 + R (180000); if (&r == &a) { l = std::min<long> (l, g2->source (0)->length ().samples () - g2->start_sample ()); if (l > 100) g2->trim_end (timepos_t (g2->position_sample () + l)); } else g2->trim_end (timepos_t (g2->position ().beats () + Beats::ticks (480 + R (12000)))); } break;
			case 16: if (t.the_region ()) { auto g2 = t.the_region (); if (&r == &a) g2->trim_front (timepos_t (std::max<samplepos_t> (0, g2->position_sample () + R (20000) - 10000))); } break;
			case 17: t.set_legato (R (2)); break; case 18: t.set_velocity_effect (R (100) / 100.f); break; case 19: t.set_gain (R (200) / 100.f); break;
			case 20: r.tb->set_from_path (n, path); ++loads; break; case 21: t.set_region (nullptr); break;
			case 22: { int k = R (8); if (r[k].the_region ()) { auto st = std::make_shared<Trigger::UIState> (); r[k].get_ui_state (*st); auto reg = r[k].the_region (); r.tb->enqueue_trigger_state_for_region (reg, st); r.tb->set_from_selection (n, reg); ++loads; } break; }
			case 23: if (&r == &a) { AudioTrigger& at = a.a (n); if (!at.active ()) at.set_stretch_mode ((Trigger::StretchMode) R (3)); if (at.the_region () && !at.active ()) at.set_segment_beatcnt (1 + R (16)); } else { if (R (2)) m.m (n).set_channel_map (R (3), R (16)); else m.m (n).unset_channel_map (R (3)); } break;
			case 24: if (&r == &m && t.the_region ()) { auto mm = std::dynamic_pointer_cast<MidiRegion> (t.the_region ())->model (); if (mm && mm->notes ().size () > 1) { auto* c = mm->new_note_diff_command ("x"); auto it = mm->notes ().begin (); std::advance (it, R (mm->notes ().size ())); if (R (2)) c->remove (*it); else { c->change (*it, MidiModel::NoteDiffCommand::Length, Beats::ticks (100 + R (4000))); } (*c) (); delete c; } } break;
			case 25: if (!t.playable () && !r.tb->_arm_info.load ()) { r.tb->_capture_offset = R (2) * 600; r.tb->set_record_enabled (true); t.arm (R (3) ? BBT_Offset (1 + R (2), 0, 0) : Trigger::until_stopped ()); ++recs; } break;
			case 26: if (R (2)) for (auto& x : r.tb->all_triggers) if (x->armed ()) x->disarm (); break; case 27: r.tb->set_record_enabled (R (2)); break;
			case 28: { XMLNode& x = r.tb->get_state (); delete &x; break; }
			case 29: if (!R (3)) { a.speed = m.speed = 0; for (int k = 0; k < 3; ++k) { a.one (N); m.one (N); } a.tb->realtime_handle_transport_stopped (); m.tb->realtime_handle_transport_stopped (); samplepos_t p = R (3) ? a.pos : R (100) * 9600; a.pos = m.pos = p; for (int k = 0; k < 3; ++k) { a.one (N); m.one (N); } a.speed = m.speed = 1; a.one (N); m.one (N); while (a.pos != m.pos) (a.pos < m.pos ? a : m).one (N); } break; }
		int k = 1 + R (60); while (k--) { a.one (N); m.one (N); } for (auto& o : a.out) { for (float x : o) { if (!std::isfinite (x)) junk = 1; peak = std::max (peak, fabsf (x)); } o.clear (); }
		for (; seen < m.ev.size (); ++seen) { auto& e = m.ev[seen]; int key = (e.a & 15) * 128 + e.b; if ((e.a & 0xf0) == 0x90 && e.c) on[key] = 1; else if ((e.a & 0xf0) == 0x80 || (e.a & 0xf0) == 0x90) on[key] = 0; if (e.b > 127 || e.c > 127) ++junk; }
		if (!m.tb->_currently_playing) for (auto& p : on) if (p.second) { ++hung; if (hung < 4) printf ("  hung note %d ch %d after op %d (step %d, %s)\n", p.first % 128, p.first / 128, op, step, &r == &a ? "audio" : "midi"); p.second = 0; }
		m.ev.clear (); seen = 0; S->_transport_sample = 0; }
	for (int i = 0; i < 8; ++i) if (a[i].playable () && !a[i].the_region ()) g_usleep (300000);
	int na = 0, nm = 0; for (auto& t : a.tb->all_triggers) na += t->playable (); for (auto& t : m.tb->all_triggers) nm += t->playable (); check (a.tb->_active_slots == na && m.tb->_active_slots == nm, "slots counted %d %d, real %d %d", a.tb->_active_slots.load (), m.tb->_active_slots.load (), na, nm);
	check (!hung && !junk && peak < 4, "%ld operations, %d loads, %d recordings: hung notes %d, junk %d, peak %.2f", ops, loads, recs, hung, junk, peak);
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

	char const* const only = getenv ("ONLY");
	if (!only || !strcmp (only, "loops")) { loops (N); }
	if (!only || !strcmp (only, "scenes")) { scenes (N); }
	if (!only || !strcmp (only, "launching")) { launching (N); }
	if (!only || !strcmp (only, "recording")) { recording (N); }
	if (!only || !strcmp (only, "random")) { random_use (N); }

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
