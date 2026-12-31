/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

/* Artesa remote tools for the Cue page (clips and scenes): cues/ */

#include <algorithm>
#include <cmath>

#include <glibmm/fileutils.h>
#include <glibmm/miscutils.h>

#include "pbd/compose.h"

#include "temporal/tempo.h"

#include "ardour/artesa_clips.h"
#include "ardour/dB.h"
#include "ardour/region.h"
#include "ardour/route.h"
#include "ardour/session.h"
#include "ardour/smf_source.h"
#include "ardour/track.h"
#include "ardour/triggerbox.h"

#include "artesa_clip_tools.h"
#include "artesa_remote.h"

#include "pbd/i18n.h"

using namespace ARDOUR;
using std::string;

namespace ArtesaRemoteGUI {
namespace {

int const n_scenes = TriggerBox::default_triggers_per_box;

/* ---- names <-> values ---- */

struct StyleName {
	Trigger::LaunchStyle v;
	char const*          n;
};
StyleName const styles[] = {
	{ Trigger::OneShot, "trigger" }, { Trigger::ReTrigger, "retrigger" }, { Trigger::Gate, "gate" },
	{ Trigger::Toggle, "toggle" }, { Trigger::Repeat, "repeat" }
};

struct QuantName {
	int32_t     bars, beats, ticks;
	char const* n;
};
QuantName const quants[] = {
	{ -1, 0, 0, "none" }, { 4, 0, 0, "4 bars" }, { 2, 0, 0, "2 bars" }, { 1, 0, 0, "1 bar" },
	{ 0, 2, 0, "1/2" }, { 0, 1, 0, "1/4" }, { 0, 0, 960, "1/8" }, { 0, 0, 480, "1/16" },
	{ 0, 0, 240, "1/32" }, { 0, 0, 120, "1/64" }
};

struct FollowName {
	FollowAction::Type v;
	char const*        n;
};
FollowName const follows[] = {
	{ FollowAction::None, "none" }, { FollowAction::Stop, "stop" }, { FollowAction::Again, "again" },
	{ FollowAction::ForwardTrigger, "forward" }, { FollowAction::ReverseTrigger, "reverse" },
	{ FollowAction::FirstTrigger, "first" }, { FollowAction::LastTrigger, "last" },
	{ FollowAction::JumpTrigger, "jump" }
};

struct StretchName {
	Trigger::StretchMode v;
	char const*          n;
};
StretchName const stretches[] = {
	{ Trigger::Crisp, "crisp" }, { Trigger::Mixed, "mixed" }, { Trigger::Smooth, "smooth" }
};

string
quant_name (Temporal::BBT_Offset const& o)
{
	if (o < Temporal::BBT_Offset (0, 0, 0)) {
		return "none";
	}
	for (auto const& x : quants) {
		if (o == Temporal::BBT_Offset (x.bars, x.beats, x.ticks)) {
			return x.n;
		}
	}
	return string_compose ("%1|%2|%3", o.bars, o.beats, o.ticks);
}

/** "A".."AF" -> index, or -1 */
int
scene_index (string s)
{
	for (char& c : s) {
		c = g_ascii_toupper (c);
	}
	for (int i = 0; i < n_scenes; ++i) {
		if (cue_marker_name (i) == s) {
			return i;
		}
	}
	return -1;
}

bool
scene_arg (pt::ptree const& a, int& scene, string& err)
{
	std::optional<string> s = get_str (a, "scene");
	if (!s) {
		err = "Missing 'scene' (a letter: A, B, ... see cues/list)";
		return false;
	}
	scene = scene_index (*s);
	if (scene < 0) {
		err = "No scene '" + *s + "': they go from A to " + cue_marker_name (n_scenes - 1);
		return false;
	}
	return true;
}

bool
box_arg (pt::ptree const& a, std::shared_ptr<Route>& r, std::shared_ptr<TriggerBox>& box, string& err)
{
	if (!session ()) {
		err = "No session loaded";
		return false;
	}
	std::optional<string> id = get_str (a, "trackId");
	r                        = id ? route_by_id (*id) : std::shared_ptr<Route> ();
	if (!r) {
		err = id ? "No track with id " + *id : "Missing 'trackId'";
		return false;
	}
	box = r->triggerbox ();
	if (!box) {
		err = "'" + r->name () + "' has no clip slots (only audio and MIDI tracks do)";
		return false;
	}
	return true;
}

bool
slot_arg (pt::ptree const& a, std::shared_ptr<Route>& r, std::shared_ptr<TriggerBox>& box, TriggerPtr& t, string& err)
{
	int scene;
	if (!box_arg (a, r, box, err) || !scene_arg (a, scene, err)) {
		return false;
	}
	t = box->trigger (scene);
	if (!t) {
		err = "No such slot";
		return false;
	}
	return true;
}

/** a clip that was just loaded is in the slot's queued state first */
bool
loaded_arg (TriggerPtr const& t, string& err)
{
	if (!t->the_region ()) {
		err = "The slot is empty";
		return false;
	}
	return true;
}

/* ---- output ---- */

string
follow_json (FollowAction const& f)
{
	string n = "none";
	for (auto const& x : follows) {
		if (x.v == f.type) {
			n = x.n;
		}
	}
	string s = "{\"type\":" + q (n);
	if (f.type == FollowAction::JumpTrigger) {
		s += ",\"targets\":[";
		bool first = true;
		for (int i = 0; i < n_scenes; ++i) {
			if (f.targets.test (i)) {
				s += (first ? "" : ",") + q (cue_marker_name (i));
				first = false;
			}
		}
		s += "]";
	}
	return s + "}";
}

char const*
state_name (Trigger const& t)
{
	switch (t.state ()) {
		case Trigger::Stopped:
			return "stopped";
		case Trigger::WaitingToStart:
			return "waiting to start";
		case Trigger::Running:
			return "playing";
		case Trigger::WaitingForRetrigger:
			return "playing, waiting to retrigger";
		case Trigger::WaitingToStop:
			return "playing, waiting to stop";
		case Trigger::WaitingToSwitch:
			return "playing, waiting to switch";
		case Trigger::Stopping:
			return "stopping";
	}
	return "stopped";
}

void
slot_json (std::ostream& out, Trigger const& t)
{
	out << "{\"scene\":" << q (cue_marker_name (t.index ())) << ",\"loaded\":" << b ((bool)t.the_region ());
	if (t.armed ()) {
		out << ",\"armed\":true";
	}
	if (!t.the_region ()) {
		out << "}";
		return;
	}
	/* the accessors give the settings as the user sees them; the trigger takes
	 * them at its next (re)launch */
	std::shared_ptr<Region> r = t.the_region ();

	out << ",\"name\":" << q (t.name ()) << ",\"state\":" << q (state_name (t)) << ",\"regionId\":" << q (r->id ().to_s ());
	if (AudioTrigger* at = dynamic_cast<AudioTrigger*> (const_cast<Trigger*> (&t))) {
		out << ",\"type\":\"audio\",\"seconds\":" << num (r->length_samples () / (double)session ()->sample_rate ())
		    << ",\"beats\":" << num (at->segment_beatcnt ()) << ",\"tempo\":" << num (at->segment_tempo ())
		    << ",\"stretch\":" << b (t.stretchable ());
		for (auto const& x : stretches) {
			if (x.v == at->stretch_mode ()) {
				out << ",\"stretchMode\":" << q (x.n);
			}
		}
	} else {
		out << ",\"type\":\"midi\",\"beats\":" << num (r->length ().beats ().to_ticks () / (double)Temporal::ticks_per_beat);
	}
	for (auto const& x : styles) {
		if (x.v == t.launch_style ()) {
			out << ",\"launchStyle\":" << q (x.n);
		}
	}
	out << ",\"quantization\":" << q (quant_name (t.quantization ())) << ",\"gainDb\":" << num (accurate_coefficient_to_dB (t.gain ()))
	    << ",\"followAction\":" << follow_json (t.follow_action0 ()) << ",\"followAction2\":" << follow_json (t.follow_action1 ())
	    << ",\"followAction2Probability\":" << t.follow_action_probability () << ",\"followCount\":" << t.follow_count ()
	    << ",\"legato\":" << b (t.legato ()) << ",\"cueIsolated\":" << b (t.cue_isolated ())
	    << ",\"velocityEffect\":" << num (t.velocity_effect ()) << "}";
}

/* ---- tools ---- */

bool
cues_list (pt::ptree const& a, std::ostringstream& out, string& err)
{
	if (!session ()) {
		err = "No session loaded";
		return false;
	}
	bool const all = get_bool (a, "includeEmpty").value_or (false);

	out << "{\"recordingToArrangement\":" << b (TriggerBox::clip_recording ()) << ",\"scenes\":[";
	std::vector<bool>      used (n_scenes, false);
	StripableList          sl;
	session ()->get_stripables (sl);
	sl.sort (Stripable::Sorter ());

	std::ostringstream tracks;
	bool               ft = true;
	for (auto const& st : sl) {
		std::shared_ptr<Track> r = std::dynamic_pointer_cast<Track> (st);
		if (!r || !r->triggerbox ()) {
			continue;
		}
		std::shared_ptr<TriggerBox> box = r->triggerbox ();
		tracks << (ft ? "" : ",") << "{\"trackId\":" << q (r->id ().to_s ()) << ",\"name\":" << q (r->name ())
		       << ",\"type\":" << q (box->data_type () == DataType::MIDI ? "midi" : "audio")
		       << ",\"shownInCuePage\":" << b (r->presentation_info ().trigger_track ());
		TriggerPtr cp = box->currently_playing ();
		tracks << ",\"playing\":" << (cp ? q (cue_marker_name (cp->index ())) : string ("null")) << ",\"slots\":[";
		bool fs = true;
		for (int i = 0; i < n_scenes; ++i) {
			TriggerPtr t = box->trigger (i);
			if (!t) {
				continue;
			}
			used[i] = used[i] || t->the_region ();
			if (t->the_region () || t->armed () || all) {
				tracks << (fs ? "" : ",");
				slot_json (tracks, *t);
				fs = false;
			}
		}
		tracks << "]}";
		ft = false;
	}

	bool first = true;
	for (int i = 0; i < n_scenes; ++i) {
		ArtesaClips::SceneInfo const si = ArtesaClips::scene_info (*session (), i);
		if (!used[i] && si.empty () && !all) {
			continue;
		}
		out << (first ? "" : ",") << "{\"scene\":" << q (cue_marker_name (i));
		if (si.bpm > 0) {
			out << ",\"bpm\":" << num (si.bpm);
		}
		if (si.divisions > 0) {
			out << ",\"meter\":" << q (string_compose ("%1/%2", si.divisions, si.note));
		}
		out << "}";
		first = false;
	}
	out << "],\"tracks\":[" << tracks.str () << "]}";
	return true;
}

bool
cues_launch_scene (pt::ptree const& a, std::ostringstream& out, string& err)
{
	int scene;
	if (!session () || !scene_arg (a, scene, err)) {
		err = err.empty () ? "No session loaded" : err;
		return false;
	}
	session ()->trigger_cue_row (scene);
	out << "{\"launched\":" << q (cue_marker_name (scene)) << "}";
	return true;
}

bool
cues_launch (pt::ptree const& a, std::ostringstream& out, string& err)
{
	std::shared_ptr<Route>      r;
	std::shared_ptr<TriggerBox> box;
	TriggerPtr                  t;
	if (!slot_arg (a, r, box, t, err) || !loaded_arg (t, err)) {
		return false;
	}
	float const v = std::max (0.0, std::min (1.0, get_num (a, "velocity").value_or (1.0)));
	t->bang (v);
	out << "{\"launched\":" << q (t->name ()) << ",\"quantization\":" << q (quant_name (t->quantization ())) << "}";
	return true;
}

bool
cues_stop (pt::ptree const& a, std::ostringstream& out, string& err)
{
	if (!session ()) {
		err = "No session loaded";
		return false;
	}
	bool const now = get_bool (a, "now").value_or (false);
	if (!get_str (a, "trackId")) {
		session ()->trigger_stop_all (now);
		out << "{\"stopped\":\"all tracks\"}";
		return true;
	}
	std::shared_ptr<Route>      r;
	std::shared_ptr<TriggerBox> box;
	if (!box_arg (a, r, box, err)) {
		return false;
	}
	if (now) {
		box->stop_all_immediately ();
	} else {
		box->stop_all_quantized ();
	}
	out << "{\"stopped\":" << q (r->name ()) << "}";
	return true;
}

bool
cues_load (pt::ptree const& a, std::ostringstream& out, string& err)
{
	std::shared_ptr<Route>      r;
	std::shared_ptr<TriggerBox> box;
	TriggerPtr                  t;
	if (!slot_arg (a, r, box, t, err)) {
		return false;
	}
	std::optional<string> path = get_str (a, "path");
	std::optional<string> rid  = get_str (a, "regionId");
	if ((bool)path == (bool)rid) {
		err = "Give either 'path' or 'regionId'";
		return false;
	}
	if (path) {
		if (!Glib::path_is_absolute (*path) || !Glib::file_test (*path, Glib::FILE_TEST_IS_REGULAR)) {
			err = "No such file (an absolute path is needed): " + *path;
			return false;
		}
		bool const midi = SMFSource::safe_midi_file_extension (*path);
		if (midi != (box->data_type () == DataType::MIDI)) {
			err = string (midi ? "A MIDI file needs a MIDI track" : "An audio file needs an audio track");
			return false;
		}
		std::shared_ptr<Region> before = t->the_region ();
		box->set_from_path (t->index (), *path);
	} else {
		std::shared_ptr<Region> reg = region_by_id (*rid);
		if (!reg) {
			err = "No region with id " + *rid;
			return false;
		}
		if (reg->data_type () != box->data_type ()) {
			err = "The region and the track are of different types (audio/MIDI)";
			return false;
		}
		box->set_from_selection (t->index (), reg);
	}
	if (!r->presentation_info ().trigger_track ()) {
		/* otherwise the clip would be there but not on the Cue page */
		r->presentation_info ().set_trigger_track (true);
	}
	out << "{\"loading\":true,\"trackId\":" << q (r->id ().to_s ()) << ",\"scene\":" << q (cue_marker_name (t->index ()))
	    << ",\"note\":\"the clip loads in the background: check it with cues/list\"}";
	return true;
}

bool
cues_clear (pt::ptree const& a, std::ostringstream& out, string& err)
{
	std::shared_ptr<Route>      r;
	std::shared_ptr<TriggerBox> box;
	TriggerPtr                  t;
	if (!slot_arg (a, r, box, t, err)) {
		return false;
	}
	t->set_region (std::shared_ptr<Region> ());
	out << "{\"cleared\":true}";
	return true;
}

template <typename T, typename V, size_t N>
bool
by_name (pt::ptree const& a, char const* key, T const (&table)[N], std::optional<V>& v, string& err)
{
	std::optional<string> s = get_str (a, key);
	if (!s) {
		return true;
	}
	string all;
	for (auto const& x : table) {
		if (*s == x.n) {
			v = x.v;
			return true;
		}
		all += (all.empty () ? "" : ", ") + string (x.n);
	}
	err = string (key) + " must be one of: " + all;
	return false;
}

bool
follow_arg (pt::ptree const& a, string const& key, std::optional<FollowAction>& f, string& err)
{
	std::optional<FollowAction::Type> ty;
	if (!by_name (a, key.c_str (), follows, ty, err)) {
		return false;
	}
	if (!ty) {
		return true;
	}
	FollowAction::Targets tg;
	if (*ty == FollowAction::JumpTrigger) {
		for (auto const& s : get_str_array (a, key + "Targets")) {
			int const i = scene_index (s);
			if (i < 0) {
				err = "No scene '" + s + "'";
				return false;
			}
			tg.set (i);
		}
		if (tg.none ()) {
			err = "'jump' needs " + key + "Targets (scene letters)";
			return false;
		}
	}
	f = FollowAction (*ty, tg);
	return true;
}

bool
cues_set (pt::ptree const& a, std::ostringstream& out, string& err)
{
	std::shared_ptr<Route>      r;
	std::shared_ptr<TriggerBox> box;
	TriggerPtr                  t;
	if (!slot_arg (a, r, box, t, err) || !loaded_arg (t, err)) {
		return false;
	}

	/* check everything before changing anything */
	std::optional<Trigger::LaunchStyle> style;
	std::optional<Trigger::StretchMode> smode;
	std::optional<FollowAction>         f0, f1;
	std::optional<Temporal::BBT_Offset> quant;
	if (!by_name (a, "launchStyle", styles, style, err) || !by_name (a, "stretchMode", stretches, smode, err)
	    || !follow_arg (a, "followAction", f0, err) || !follow_arg (a, "followAction2", f1, err)) {
		return false;
	}
	if (std::optional<string> s = get_str (a, "quantization")) {
		string all;
		for (auto const& x : quants) {
			if (*s == x.n) {
				quant = Temporal::BBT_Offset (x.bars, x.beats, x.ticks);
			}
			all += (all.empty () ? "" : ", ") + string (x.n);
		}
		if (!quant) {
			err = "quantization must be one of: " + all;
			return false;
		}
	}
	std::optional<double> beats = get_num (a, "beats");
	AudioTrigger*         at    = dynamic_cast<AudioTrigger*> (t.get ());
	if (beats && (!at || *beats <= 0)) {
		err = at ? "beats must be positive" : "beats can only be set on audio clips";
		return false;
	}

	if (!at && (smode || get_bool (a, "stretch"))) {
		err = "MIDI clips are not stretched";
		return false;
	}

	if (std::optional<string> n = get_str (a, "name")) {
		t->set_name (*n);
	}
	if (style) {
		t->set_launch_style (*style);
	}
	if (quant) {
		t->set_quantization (*quant);
	}
	if (f0) {
		t->set_follow_action0 (*f0);
	}
	if (f1) {
		t->set_follow_action1 (*f1);
	}
	if (std::optional<double> v = get_num (a, "followAction2Probability")) {
		t->set_follow_action_probability (std::max (0.0, std::min (100.0, *v)));
	}
	if (std::optional<double> v = get_num (a, "followCount")) {
		t->set_follow_count (std::max (1.0, std::min (128.0, *v)));
	}
	if (std::optional<double> v = get_num (a, "gainDb")) {
		t->set_gain (dB_to_coefficient (std::max (-120.0, std::min (20.0, *v))));
	}
	if (std::optional<double> v = get_num (a, "velocityEffect")) {
		t->set_velocity_effect (std::max (0.0, std::min (1.0, *v)));
	}
	if (std::optional<bool> v = get_bool (a, "legato")) {
		t->set_legato (*v);
	}
	if (std::optional<bool> v = get_bool (a, "cueIsolated")) {
		t->set_cue_isolated (*v);
	}
	if (std::optional<bool> v = get_bool (a, "stretch")) {
		t->set_stretchable (*v);
	}
	if (smode) {
		at->set_stretch_mode (*smode);
	}
	if (beats) {
		at->set_segment_beatcnt (*beats);
	}
	slot_json (out, *t);
	return true;
}

bool
cues_set_scene (pt::ptree const& a, std::ostringstream& out, string& err)
{
	int scene;
	if (!session () || !scene_arg (a, scene, err)) {
		err = err.empty () ? "No session loaded" : err;
		return false;
	}
	ArtesaClips::SceneInfo si = ArtesaClips::scene_info (*session (), scene);
	if (std::optional<double> v = get_num (a, "bpm")) {
		if (*v != 0 && (*v < 20 || *v > 400)) {
			err = "bpm must be between 20 and 400, or 0 for none";
			return false;
		}
		si.bpm = *v;
	}
	if (std::optional<string> m = get_str (a, "meter")) {
		int d = 0, n = 0;
		if (m->empty ()) {
			si.divisions = 0;
		} else if (sscanf (m->c_str (), "%d/%d", &d, &n) == 2 && d >= 1 && d <= 64 && (n == 1 || n == 2 || n == 4 || n == 8 || n == 16)) {
			si.divisions = d;
			si.note      = n;
		} else {
			err = "meter must look like \"3/4\" (empty for none)";
			return false;
		}
	}
	ArtesaClips::set_scene_info (*session (), scene, si);
	out << "{\"scene\":" << q (cue_marker_name (scene)) << ",\"bpm\":" << (si.bpm > 0 ? num (si.bpm) : string ("null"))
	    << ",\"meter\":" << (si.divisions > 0 ? q (string_compose ("%1/%2", si.divisions, si.note)) : string ("null")) << "}";
	return true;
}

bool
cues_record (pt::ptree const& a, std::ostringstream& out, string& err)
{
	std::shared_ptr<Route>      r;
	std::shared_ptr<TriggerBox> box;
	TriggerPtr                  t;
	if (!slot_arg (a, r, box, t, err)) {
		return false;
	}
	if (!get_bool (a, "on").value_or (true)) {
		t->disarm ();
		box->set_record_enabled (false);
		out << "{\"armed\":false}";
		return true;
	}
	std::shared_ptr<Track> tr = std::dynamic_pointer_cast<Track> (r);
	if (!tr || tr->rec_enable_control ()->get_value ()) {
		err = "The track itself is armed for recording: disarm it to record into a slot";
		return false;
	}
	if (t->the_region ()) {
		err = "The slot is not empty: clear it first (cues/clear)";
		return false;
	}
	int const bars = (int)get_num (a, "bars").value_or (1);
	if (bars < 1 || bars > 64) {
		err = "bars must be between 1 and 64";
		return false;
	}
	if (!r->presentation_info ().trigger_track ()) {
		/* otherwise the clip would be there but not on the Cue page */
		r->presentation_info ().set_trigger_track (true);
	}
	box->set_record_enabled (true);
	t->arm (Temporal::BBT_Offset (bars, 0, 0));
	if (!t->armed ()) {
		err = "The slot could not be armed";
		return false;
	}
	out << "{\"armed\":true,\"bars\":" << bars
	    << ",\"note\":\"recording starts at the slot's launch quantization once the transport rolls\"}";
	return true;
}

bool
cues_record_arrangement (pt::ptree const& a, std::ostringstream& out, string& err)
{
	if (!session ()) {
		err = "No session loaded";
		return false;
	}
	std::optional<bool> on = get_bool (a, "on");
	if (!on) {
		err = "Missing 'on'";
		return false;
	}
	TriggerBox::set_clip_recording (*on);
	out << "{\"recordingToArrangement\":" << b (TriggerBox::clip_recording ()) << "}";
	return true;
}

bool
cues_quantize (pt::ptree const& a, std::ostringstream& out, string& err)
{
	std::shared_ptr<Route>      r;
	std::shared_ptr<TriggerBox> box;
	TriggerPtr                  t;
	if (!slot_arg (a, r, box, t, err) || !loaded_arg (t, err)) {
		return false;
	}
	ArtesaClips::QuantizeParams p;
	p.grid      = (int)get_num (a, "grid").value_or (16);
	p.triplet   = get_bool (a, "triplet").value_or (false);
	p.strength  = get_num (a, "strength").value_or (100) / 100.0;
	p.swing     = get_num (a, "swing").value_or (50) / 100.0;
	p.ends      = get_bool (a, "noteEnds").value_or (false);
	int const n = ArtesaClipTools::quantize (t, session (), p, err);
	if (n < 0) {
		return false;
	}
	out << "{\"notesChanged\":" << n << "}";
	return true;
}

} // namespace

bool
clip_arg (pt::ptree const& a, TriggerPtr& t, string& err)
{
	std::shared_ptr<Route>      r;
	std::shared_ptr<TriggerBox> box;
	return slot_arg (a, r, box, t, err) && loaded_arg (t, err);
}

void
register_cue_tools ()
{
	string const slot = "\"trackId\":{\"type\":\"string\"},\"scene\":{\"type\":\"string\",\"description\":\"scene letter: A, B ... Z, AA ... AF\"}";
	auto schema = [] (string const& props, string const& req = "") {
		return "{\"type\":\"object\",\"properties\":{" + props + "}" + (req.empty () ? string () : ",\"required\":[" + req + "]")
		       + ",\"additionalProperties\":false}";
	};
	string const need = "\"trackId\",\"scene\"";
	string const fa   = "{\"type\":\"string\",\"enum\":[\"none\",\"stop\",\"again\",\"forward\",\"reverse\",\"first\",\"last\",\"jump\"]}";
	string const ltr  = "{\"type\":\"array\",\"items\":{\"type\":\"string\"}}";

	add ("cues/list", "Clips and scenes",
	     "The Cue page: scenes (rows, with their own tempo and meter if set) and, for each track, its loaded slots with "
	     "their state and settings. 'includeEmpty' lists empty slots too.",
	     schema ("\"includeEmpty\":{\"type\":\"boolean\"}"), &cues_list);
	add ("cues/launch_scene", "Launch scene",
	     "Launch every clip of a scene (and start the transport), applying the scene's tempo and meter.",
	     schema ("\"scene\":{\"type\":\"string\"}", "\"scene\""), &cues_launch_scene);
	add ("cues/launch", "Launch clip", "Launch one clip, at its launch quantization.",
	     schema (slot + ",\"velocity\":{\"type\":\"number\",\"minimum\":0,\"maximum\":1}", need), &cues_launch);
	add ("cues/stop", "Stop clips",
	     "Stop the clips of a track, or of every track without 'trackId'. At the next quantization point, or at once with 'now'. "
	     "The transport keeps rolling.",
	     schema ("\"trackId\":{\"type\":\"string\"},\"now\":{\"type\":\"boolean\"}"), &cues_stop);
	add ("cues/load", "Load clip",
	     "Load a slot from a file (absolute path) or from a region of the session. Replaces what the slot had.",
	     schema (slot + ",\"path\":{\"type\":\"string\"},\"regionId\":{\"type\":\"string\"}", need), &cues_load, 300);
	add ("cues/clear", "Clear slot", "Empty a slot (its audio or MIDI file stays in the session).", schema (slot, need), &cues_clear);
	add ("cues/set", "Clip settings",
	     "Change a clip's settings; only the ones given. They apply the next time the clip starts or loops. "
	     "followAction happens after followCount plays; followAction2Probability (0-100) is how often followAction2 is used "
	     "instead. 'beats' is the length of an audio clip in beats, which sets how it is stretched to the session tempo.",
	     schema (slot + ",\"name\":{\"type\":\"string\"},\"launchStyle\":{\"type\":\"string\",\"enum\":[\"trigger\",\"retrigger\",\"gate\",\"toggle\",\"repeat\"]},"
	             "\"quantization\":{\"type\":\"string\",\"enum\":[\"none\",\"4 bars\",\"2 bars\",\"1 bar\",\"1/2\",\"1/4\",\"1/8\",\"1/16\",\"1/32\",\"1/64\"]},"
	             "\"followAction\":" + fa + ",\"followActionTargets\":" + ltr + ",\"followAction2\":" + fa + ",\"followAction2Targets\":" + ltr
	             + ",\"followAction2Probability\":{\"type\":\"number\"},\"followCount\":{\"type\":\"number\"},\"gainDb\":{\"type\":\"number\"},"
	             "\"velocityEffect\":{\"type\":\"number\"},\"legato\":{\"type\":\"boolean\"},\"cueIsolated\":{\"type\":\"boolean\"},"
	             "\"stretch\":{\"type\":\"boolean\"},\"stretchMode\":{\"type\":\"string\",\"enum\":[\"crisp\",\"mixed\",\"smooth\"]},\"beats\":{\"type\":\"number\"}",
	             need),
	     &cues_set);
	add ("cues/set_scene", "Scene tempo and meter",
	     "The tempo and meter a scene sets when launched. bpm 0 or an empty meter remove them.",
	     schema ("\"scene\":{\"type\":\"string\"},\"bpm\":{\"type\":\"number\"},\"meter\":{\"type\":\"string\"}", "\"scene\""), &cues_set_scene);
	add ("cues/record", "Record into slot",
	     "Arm an empty slot to record the track's input (audio or MIDI) for a number of bars. It starts at the launch "
	     "quantization while the transport rolls. 'on': false disarms.",
	     schema (slot + ",\"bars\":{\"type\":\"integer\",\"minimum\":1,\"maximum\":64},\"on\":{\"type\":\"boolean\"}", need), &cues_record);
	add ("cues/record_to_arrangement", "Record clips to arrangement",
	     "Turn 'Rec Clips' on or off: while the session records, launched clips become regions on their tracks when the transport stops.",
	     schema ("\"on\":{\"type\":\"boolean\"}", "\"on\""), &cues_record_arrangement);
	add ("cues/quantize", "Quantize MIDI clip",
	     "Quantize the notes of a MIDI clip and add swing (undoable). grid: 4, 8, 16 or 32 (note value). strength 0-100 %. "
	     "swing 50 (straight) to 75 %. noteEnds also quantizes where notes end.",
	     schema (slot + ",\"grid\":{\"type\":\"integer\",\"enum\":[4,8,16,32]},\"triplet\":{\"type\":\"boolean\"},"
	             "\"strength\":{\"type\":\"number\"},\"swing\":{\"type\":\"number\"},\"noteEnds\":{\"type\":\"boolean\"}", need),
	     &cues_quantize);
}

} // namespace ArtesaRemoteGUI
