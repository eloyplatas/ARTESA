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
#include <map>
#include <vector>

#include <rubberband/RubberBandStretcher.h>

#include "pbd/error.h"
#include "pbd/unwind.h"
#include "pbd/progress.h"
#include "pbd/stateful_diff_command.h"
#include "pbd/xml++.h"

#include "temporal/tempo.h"

#include "ardour/artesa_clips.h"
#include "ardour/artesa_link.h"
#include "ardour/audioregion.h"
#include "ardour/location.h"
#include "ardour/midi_model.h"
#include "ardour/midi_region.h"
#include "ardour/midi_source.h"
#include "ardour/playlist.h"

#include "ardour/rb_effect.h"
#include "ardour/region_factory.h"
#include "ardour/route.h"
#include "ardour/session.h"
#include "ardour/session_playlists.h"
#include "ardour/timefx_request.h"
#include "ardour/track.h"
#include "ardour/triggerbox.h"

#include "pbd/i18n.h"

using namespace ARDOUR;
using namespace Temporal;

namespace {

char const* const scenes_node = X_("ArtesaScenes");

XMLNode*
scene_node (Session& s, int32_t scene, bool create)
{
	XMLNode* root = s.extra_xml (scenes_node);
	if (!root) {
		if (!create) {
			return 0;
		}
		s.add_extra_xml (*new XMLNode (scenes_node));
		root = s.extra_xml (scenes_node);
		if (!root) {
			return 0;
		}
	}
	for (auto const& c : root->children ()) {
		int32_t i;
		if (c->name () == X_("Scene") && c->get_property (X_("index"), i) && i == scene) {
			return c;
		}
	}
	if (!create) {
		return 0;
	}
	XMLNode* n = root->add_child (X_("Scene"));
	n->set_property (X_("index"), scene);
	return n;
}

} // namespace

ArtesaClips::SceneInfo
ArtesaClips::scene_info (Session& s, int32_t scene)
{
	SceneInfo si;
	if (XMLNode* n = scene_node (s, scene, false)) {
		n->get_property (X_("bpm"), si.bpm);
		n->get_property (X_("divisions"), si.divisions);
		n->get_property (X_("note"), si.note);
	}
	return si;
}

void
ArtesaClips::set_scene_info (Session& s, int32_t scene, SceneInfo const& si)
{
	XMLNode* n = scene_node (s, scene, !si.empty ());
	if (!n) {
		return;
	}
	if (si.empty ()) {
		if (XMLNode* root = s.extra_xml (scenes_node)) {
			root->remove_node_and_delete (X_("Scene"), X_("index"), PBD::to_string (scene));
		}
	} else {
		n->set_property (X_("bpm"), si.bpm);
		n->set_property (X_("divisions"), si.divisions);
		n->set_property (X_("note"), si.note);
	}
	s.set_dirty ();
	sync_cue_tempos (s);
}

namespace {

/* Tempos and meters that scenes put into the tempo map are kept in the session as
 *
 * <Made kind="launch|cue" at="ticks" bpm=".." .. was-bpm=".." .. />
 *
 * so that they can be taken out again when they are not wanted any more: those of an earlier
 * run through the scenes, or of a cue marker that was moved. */

char const* const made_node = X_("Made");

/* TempoMap::tempo_at() and ::meter_at() give the one before if there is one right there */

TempoPoint&
tempo_in_effect (TempoMap& tm, Beats const& b)
{
	TempoPoint const* r = &tm.tempos ().front ();
	for (auto const& tp : tm.tempos ()) {
		if (tp.beats () > b) {
			break;
		}
		r = &tp;
	}
	return const_cast<TempoPoint&> (*r);
}

Temporal::MeterPoint&
meter_in_effect (TempoMap& tm, Beats const& b)
{
	Temporal::MeterPoint const* r = &tm.meters ().front ();
	for (auto const& mp : tm.meters ()) {
		if (mp.beats () > b) {
			break;
		}
		r = &mp;
	}
	return const_cast<Temporal::MeterPoint&> (*r);
}

/** put a scene's tempo and meter at `at' (on a beat, or a bar if there is a meter)
 * @return what to keep about it, or null if it was like that already */
XMLNode*
put_scene_tempo (TempoMap& tm, Beats const& at, ArtesaClips::SceneInfo const& si, std::string const& kind)
{
	XMLNode* n = new XMLNode (made_node);
	n->set_property (X_("kind"), kind);
	n->set_property (X_("at"), at.to_ticks ());
	n->set_property (X_("key"), kind + PBD::to_string (at.to_ticks ()));
	bool changed = false;

	if (si.divisions > 0 && si.note > 0) {
		Temporal::MeterPoint const& mp = meter_in_effect (tm, at);
		if (mp.divisions_per_bar () != si.divisions || mp.note_value () != si.note) {
			if (mp.beats () == at) {
				n->set_property (X_("was-divisions"), mp.divisions_per_bar ());
				n->set_property (X_("was-note"), mp.note_value ());
			}
			tm.set_meter (Meter (si.divisions, si.note), timepos_t (at));
			n->set_property (X_("divisions"), si.divisions);
			changed = true;
		}
	}

	if (si.bpm > 0) {
		TempoPoint&  tp  = tempo_in_effect (tm, at);
		double const now = tp.ramped () ? tp.note_types_per_minute_at_DOUBLE (timepos_t (at)) : tp.note_types_per_minute ();
		int const    nt  = tp.note_type ();

		if (fabs (now - si.bpm) > 1e-6 || tp.ramped ()) {
			if (tp.beats () == at) {
				n->set_property (X_("was-bpm"), tp.note_types_per_minute ());
				n->set_property (X_("was-end-bpm"), tp.end_note_types_per_minute ());
			} else if (tp.ramped ()) {
				/* until here it stays as it was, and nothing that sounds moves */
				tm.change_tempo (tp, Tempo (tp.note_types_per_minute (), now, nt));
			}
			tm.set_tempo (Tempo (si.bpm, nt), timepos_t (at));
			n->set_property (X_("bpm"), si.bpm);
			changed = true;
		}
	}

	if (!changed) {
		delete n;
		return 0;
	}
	return n;
}

/** the opposite, if nobody has changed it since */
void
take_out (TempoMap& tm, XMLNode const& n)
{
	int64_t ticks = 0;
	double  bpm   = 0;
	double  was   = 0;
	int     div   = 0;

	n.get_property (X_("at"), ticks);
	Beats const at (Beats::ticks (ticks));

	if (n.get_property (X_("bpm"), bpm)) {
		TempoPoint* tp = &tempo_in_effect (tm, at);
		if (tp->beats () == at && fabs (tp->note_types_per_minute () - bpm) < 1e-6) {
			if (n.get_property (X_("was-bpm"), was)) {
				double end = was;
				n.get_property (X_("was-end-bpm"), end);
				tm.change_tempo (*tp, Tempo (was, end, tp->note_type ()));
			} else {
				tm.remove_tempo (*tp);
			}
		}
	}
	if (n.get_property (X_("divisions"), div)) {
		Temporal::MeterPoint* mp = &meter_in_effect (tm, at);
		if (mp->beats () == at && mp->divisions_per_bar () == div) {
			int wd = 0;
			int wn = 0;
			if (n.get_property (X_("was-divisions"), wd) && n.get_property (X_("was-note"), wn)) {
				tm.set_meter (Meter (wd, wn), timepos_t (at));
			} else {
				tm.remove_meter (*mp);
			}
		}
	}
}

XMLNode*
scenes_root (Session& s)
{
	if (!s.extra_xml (scenes_node)) {
		s.add_extra_xml (*new XMLNode (scenes_node));
	}
	return s.extra_xml (scenes_node);
}

/** take out what is of this kind, and later than `after'. @return if there was any */
bool
take_out_all (Session& s, TempoMap& tm, std::string const& kind, Beats const& after)
{
	XMLNode* root = s.extra_xml (scenes_node);
	if (!root) {
		return false;
	}
	std::multimap<int64_t, XMLNode*> found;
	for (auto const& c : root->children ()) {
		std::string k;
		int64_t     at = 0;
		if (c->name () == made_node && c->get_property (X_("kind"), k) && k == kind && c->get_property (X_("at"), at) && at > after.to_ticks ()) {
			found.insert (std::make_pair (at, c));
		}
	}
	/* from the end, so that the places of the others are still right */
	for (auto i = found.rbegin (); i != found.rend (); ++i) {
		take_out (tm, *i->second);
		root->remove_nodes_and_delete (X_("key"), kind + PBD::to_string (i->first));
	}
	return !found.empty ();
}

Beats
on_bar (TempoMap const& tm, Beats const& b, bool up)
{
	BBT_Argument const bbt (tm.bbt_at (timepos_t (b)));
	return tm.quarters_at (up ? tm.round_up_to_bar (bbt) : tm.round_to_bar (bbt));
}

/** where the clips of a scene come in if it is launched now */
Beats
scene_start (Session& s, TempoMap::SharedPtr const& tm, int32_t scene, bool on_a_bar)
{
	/* the process thread will be a little further when it gets the launch */
	samplepos_t const now  = s.transport_sample () + (s.transport_rolling () ? s.get_block_size () : 0);
	samplepos_t       last = -1;

	std::shared_ptr<RouteList const> rl = s.get_routes ();
	for (auto const& r : *rl) {
		std::shared_ptr<TriggerBox> box = r->triggerbox ();
		if (!box || !r->presentation_info ().trigger_track ()) {
			continue;
		}
		TriggerPtr t = box->trigger (scene);
		if (!t || !t->playable () || t->cue_isolated ()) {
			continue;
		}
		samplepos_t at         = now;
		bool        will_start = false;
		t->compute_start (tm, now, now + 600 * s.sample_rate (), t->quantization (), at, will_start);
		if (will_start) {
			last = std::max (last, at);
		}
	}

	Beats b = tm->quarters_at_sample (last < 0 ? now : last);
	if (last < 0 || on_a_bar) {
		return on_bar (*tm, b - std::min (b, Beats::ticks (2)), true);
	}
	/* tempo changes are on beats */
	Beats const beat = Beats (b.get_beats (), 0);
	return b - beat <= Beats::ticks (2) ? beat : beat + Beats (1, 0);
}

} // namespace

void
ArtesaClips::apply_scene (Session& s, int32_t scene)
{
	if (scene < 0 || scene == CueRecord::stop_all) {
		return;
	}
	SceneInfo si = scene_info (s, scene);
	if (si.bpm > 0) {
		/* with Ableton Link the tempo is everybody's, and we follow it. A scene's is in
		 * notes of the meter in effect */
		int const nt = TempoMap::fetch ()->tempo_at (timepos_t (s.transport_sample ())).note_type ();
		if (ArtesaLink::instance ().session () == &s && ArtesaLink::instance ().set_tempo (si.bpm * 4. / nt)) {
			si.bpm = 0;
		}
	}

	TempoMap::WritableSharedPtr tmap = TempoMap::write_copy ();
	/* when its clips start, and not from here on, let alone from the start of the song: until
	 * then others play, and what is on the timeline before that has its place */
	Beats const at = scene_start (s, tmap, scene, si.divisions > 0);

	/* the scenes that were launched later than this the last time are not going to be */
	bool changed = take_out_all (s, *tmap, X_("launch"), at);

	if (!si.empty ()) {
		if (XMLNode* n = put_scene_tempo (*tmap, at, si, X_("launch"))) {
			scenes_root (s)->add_child_nocopy (*n);
			changed = true;
		}
	}

	if (changed) {
		TempoMap::update (tmap);
		s.set_dirty ();
		/* one that was taken out can have been that of a cue marker, too */
		sync_cue_tempos (s);
	} else {
		TempoMap::abort_update ();
	}
}

void
ArtesaClips::sync_cue_tempos (Session& s)
{
	/* taking one out and putting it back in must not get us here again */
	static bool busy = false;

	if (busy || s.loading () || s.deletion_in_progress ()) {
		return;
	}

	std::vector<std::pair<Location*, SceneInfo> > cues;

	if (s.config.get_cue_behavior () & FollowCues) {
		for (auto const& l : s.locations ()->list ()) {
			if (l->is_cue_marker () && l->cue_id () != CueRecord::stop_all) {
				SceneInfo const si = scene_info (s, l->cue_id ());
				if (!si.empty ()) {
					cues.push_back (std::make_pair (l, si));
				}
			}
		}
	}

	XMLNode* root = s.extra_xml (scenes_node);
	auto     state = [&] () {
		std::string str;
		if (root) {
			for (auto const& c : root->children ()) {
				std::string k;
				if (c->name () == made_node && c->get_property (X_("kind"), k) && k == X_("cue")) {
					for (auto const& p : c->properties ()) {
						str += p->value () + ' ';
					}
					str += '/';
				}
			}
		}
		return str;
	};

	std::string const was = state ();
	if (was.empty () && cues.empty ()) {
		return;
	}

	PBD::Unwinder<bool> uw (busy, true);

	TempoMap::WritableSharedPtr tmap = TempoMap::write_copy ();

	take_out_all (s, *tmap, X_("cue"), Beats::ticks (-1));

	std::sort (cues.begin (), cues.end (), [] (std::pair<Location*, SceneInfo> const& a, std::pair<Location*, SceneInfo> const& b) { return a.first->start () < b.first->start (); });

	for (auto const& c : cues) {
		Beats at = tmap->quarters_at (c.first->start ());
		if (c.second.divisions > 0) {
			at = on_bar (*tmap, at, false);
		} else {
			at = (at + Beats::ticks (Temporal::ticks_per_beat / 2));
			at = Beats (at.get_beats (), 0);
		}
		if (XMLNode* n = put_scene_tempo (*tmap, at, c.second, X_("cue"))) {
			root = scenes_root (s);
			root->add_child_nocopy (*n);
		}
	}

	if (state () != was) {
		TempoMap::update (tmap);
		s.set_dirty ();
	} else {
		TempoMap::abort_update ();
	}
}

/* ------------------------------------------------------------------------ */

namespace {

/** A copy of an audio region stretched by `ratio` (new/old length). */
std::shared_ptr<Region>
stretched (Session& s, std::shared_ptr<AudioRegion> const& r, samplecnt_t new_len, Trigger::StretchMode mode)
{
	/* the same as AudioTrigger::alloc_stretcher() */
	RubberBand::RubberBandStretcher::Options transients = RubberBand::RubberBandStretcher::OptionTransientsCrisp;
	if (mode == Trigger::Mixed) {
		transients = RubberBand::RubberBandStretcher::OptionTransientsMixed;
	} else if (mode == Trigger::Smooth) {
		transients = RubberBand::RubberBandStretcher::OptionTransientsSmooth;
	}
	TimeFXRequest req;
	req.time_fraction  = Temporal::ratio_t (new_len, std::max<samplecnt_t> (1, r->length_samples ()));
	req.pitch_fraction = 1.0;
	req.opts           = RubberBand::RubberBandStretcher::OptionProcessOffline | RubberBand::RubberBandStretcher::OptionStretchPrecise
	           | transients;
	req.cancel = false;
	/* RBEffect needs a progress object */
	struct Quiet : public PBD::Progress {
		void set_overall_progress (float) {}
	} quiet;
	RBEffect fx (s, req);
	if (fx.run (r, &quiet) != 0 || fx.results.empty ()) {
		return std::shared_ptr<Region> ();
	}
	return fx.results.front ();
}

/** A copy of a MIDI region, with notes of its own, played softer or louder. */
std::shared_ptr<Region>
with_velocity (std::shared_ptr<Region> const& region, gain_t level)
{
	std::shared_ptr<MidiRegion> mr = std::dynamic_pointer_cast<MidiRegion> (RegionFactory::create (region, true, true));
	std::shared_ptr<MidiModel>  model = mr ? mr->model () : std::shared_ptr<MidiModel> ();
	if (!model) {
		return region;
	}
	MidiModel::NoteDiffCommand* cmd = model->new_note_diff_command (_("record clips"));
	for (auto const& n : model->notes ()) {
		int const v = std::max (1L, std::min (127L, lrintf (n->velocity () * level)));
		if (v != n->velocity ()) {
			cmd->change (n, MidiModel::NoteDiffCommand::Velocity, (uint8_t)v);
		}
	}
	/* part of making the region, not something to undo */
	(*cmd) ();
	delete cmd;
	return mr;
}

/** Put a clip on the playlist as the trigger played it according to `cr`, until `end`. */
void
place_clip (Session& s, Playlist& pl, Trigger* trig, ClipRecord const& cr, samplepos_t end)
{
	/* what sounded, also if the slot was cleared since */
	std::shared_ptr<Region> region = trig->the_region ();
	if (!region || region->id () != cr.region) {
		if (std::shared_ptr<Region> r = RegionFactory::region_by_id (cr.region)) {
			region = r;
		}
	}
	if (!region) {
		return;
	}

	TempoMap::SharedPtr tmap (TempoMap::use ());
	samplepos_t const   start  = cr.when;
	samplepos_t const   origin = std::min (cr.origin, start);
	Beats const         b0     = tmap->quarters_at_sample (origin);
	gain_t const        level  = cr.level * trig->gain ();

	/* how long a pass lasts, if that is not the length of the clip */
	Beats        pass;
	BBT_Offset   q = trig->quantization ();
	if (trig->launch_style () == Trigger::Repeat && !(q < BBT_Offset (0, 0, 0)) && q != BBT_Offset ()) {
		pass = tmap->bbtwalk_to_quarters (tmap->bbt_at (b0), q);
	} else if (trig->use_follow_length () && trig->follow_action0 ().type != FollowAction::None) {
		pass = tmap->bbtwalk_to_quarters (tmap->bbt_at (b0), trig->follow_length ());
	}

	if (std::shared_ptr<AudioRegion> ar = std::dynamic_pointer_cast<AudioRegion> (region)) {
		samplecnt_t const natural = ar->length_samples ();
		samplecnt_t       played  = natural;
		Beats             in_beats; /* a pass, if it follows the tempo */

		/* a stretching trigger plays its beats at the session tempo */
		AudioTrigger* at = dynamic_cast<AudioTrigger*> (trig);
		if (at && at->stretchable () && at->segment_tempo () > 0 && at->segment_beatcnt () > 0) {
			samplecnt_t const p = tmap->sample_at (b0 + Beats::from_double (at->segment_beatcnt ())) - origin;
			if (p > 0) {
				played = p;
				in_beats = Beats::from_double (at->segment_beatcnt ());
			}
		}

		/* the same clip as long as `len', and what was made of it before: the tempo can
		 * change (with a scene) while it goes on */
		Beats const beats = in_beats;
		std::vector<std::pair<samplecnt_t, std::shared_ptr<Region> > > made;
		auto base_for = [&] (samplecnt_t len) {
			if (beats <= Beats () || llabs (len - natural) <= std::max<samplecnt_t> (1, natural / 1000)) {
				return region;
			}
			for (auto const& m : made) {
				if (llabs (m.first - len) <= std::max<samplecnt_t> (2, natural / 10000)) {
					return m.second;
				}
			}
			std::shared_ptr<Region> r = stretched (s, ar, len, at->stretch_mode ());
			made.push_back (std::make_pair (len, r));
			return r;
		};
		if (!base_for (played)) {
			PBD::warning << string_compose (_("Record clips: could not stretch '%1', placed unstretched"), region->name ()) << endmsg;
			played   = natural;
			in_beats = Beats ();
		}
		if (played <= 0) {
			return;
		}

		bool const follows = in_beats > Beats ();

		if (pass > Beats ()) {
			in_beats = pass;
		}

		/* where pass n starts. Samples are counted from the start each time: rounding them
		 * adds up, and leaves scraps of a sample or two at the end */
		auto pass_at = [&] (int64_t n) -> samplepos_t {
			return in_beats > Beats () ? tmap->sample_at (b0 + Beats::ticks (in_beats.to_ticks () * n)) : origin + n * played;
		};

		if (pass_at (1) <= origin) {
			return;
		}

		for (int64_t n = 0; pass_at (n) < end; ++n) {
			samplepos_t const pos  = pass_at (n);
			samplecnt_t const len  = follows ? tmap->sample_at (tmap->quarters_at_sample (pos) + beats) - pos : played;
			samplepos_t const from = std::max (pos, start);
			samplepos_t const to   = std::min (end, std::min (pass_at (n + 1), pos + len));
			if (to - from < 32) {
				continue;
			}
			std::shared_ptr<Region> base = follows ? base_for (len) : region;
			if (!base) {
				base = region;
			}
			std::shared_ptr<Region> c = RegionFactory::create (base, true);
			c->set_position (timepos_t (pos));
			c->trim_to (timepos_t (from), timecnt_t (to - from));
			if (std::shared_ptr<AudioRegion> car = std::dynamic_pointer_cast<AudioRegion> (c)) {
				car->set_scale_amplitude (ar->scale_amplitude () * level);
			}
			pl.add_region (c, timepos_t (from));
		}
		return;
	}

	/* MIDI: in beats */
	Beats const len  = region->length ().beats ();
	Beats const step = pass > Beats () ? pass : len;
	if (len <= Beats () || step <= Beats ()) {
		return;
	}
	std::shared_ptr<Region> base = region;
	if (fabsf (level - 1.f) > 0.001f) {
		base = with_velocity (region, level);
	}
	Beats const b_start = start == origin ? b0 : tmap->quarters_at_sample (start);
	Beats const b_end   = tmap->quarters_at_sample (end);
	for (Beats pos = b0; pos < b_end; pos += step) {
		Beats const from = std::max (pos, b_start);
		Beats const to   = std::min (b_end, pos + std::min (step, len));
		if (to - from <= Beats::ticks (2)) {
			continue;
		}
		std::shared_ptr<Region> c = RegionFactory::create (base, true);
		c->set_position (timepos_t (pos));
		c->trim_to (timepos_t (from), timecnt_t (to - from, timepos_t (from)));
		pl.add_region (c, timepos_t (from));
	}
}

} // namespace

static void
put_on_timeline (Session& s)
{
	std::map<TriggerBox*, std::vector<ClipRecord> > per_box;
	ClipRecord                                       cr;
	while (TriggerBox::clip_records.read (&cr, 1) == 1) {
		per_box[cr.box].push_back (cr);
	}
	if (per_box.empty ()) {
		return;
	}

	samplepos_t const                stop = s.transport_sample ();
	bool                             in_command = false;
	std::shared_ptr<RouteList const> rl = s.get_routes ();

	for (auto const& r : *rl) {
		std::shared_ptr<Track>      track = std::dynamic_pointer_cast<Track> (r);
		std::shared_ptr<TriggerBox> box   = r->triggerbox ();
		if (!track || !box) {
			continue;
		}
		auto i = per_box.find (box.get ());
		if (i == per_box.end ()) {
			continue;
		}
		std::vector<ClipRecord> const& ev = i->second;
		std::shared_ptr<Playlist>      pl = track->playlist ();
		if (!pl) {
			continue;
		}

		pl->clear_changes ();
		pl->clear_owned_changes ();
		pl->freeze ();
		for (size_t n = 0; n < ev.size (); ++n) {
			if (ev[n].slot < 0) {
				continue;
			}
			samplepos_t const start = ev[n].when;
			samplepos_t const end   = n + 1 < ev.size () ? ev[n + 1].when : stop;
			if (end <= start) {
				continue;
			}
			if (ev[n].trigger) {
				/* and not what is in the slot now */
				place_clip (s, *pl, ev[n].trigger, ev[n], end);
			}
		}
		pl->thaw ();

		if (!in_command) {
			s.begin_reversible_command (_("record clips"));
			in_command = true;
		}
		std::vector<PBD::Command*> cmds;
		pl->rdiff (cmds);
		s.add_commands (cmds);
		s.add_command (new PBD::StatefulDiffCommand (pl));
	}

	if (in_command) {
		s.commit_reversible_command ();
	}
}

void
ArtesaClips::flush_clip_recording (Session& s)
{
	TriggerBox::worker->flushing_clip_recording ();
	put_on_timeline (s);
	TriggerBox::worker->clip_recording_flushed ();
}

/* ---- quantize ---- */

namespace {

/** is the source of this slot's region used by anything else? */
bool
source_shared (Session& s, Trigger const& t, std::shared_ptr<Source> src)
{
	if (s.playlists ()->source_use_count (src) > 0) {
		return true;
	}
	std::shared_ptr<RouteList const> rl = s.get_routes ();
	for (auto const& r : *rl) {
		std::shared_ptr<TriggerBox> box = r->triggerbox ();
		if (!box) {
			continue;
		}
		for (int32_t n = 0; n < TriggerBox::default_triggers_per_box; ++n) {
			TriggerPtr x = box->trigger (n);
			if (x && x.get () != &t && x->the_region () && x->the_region ()->uses_source (src)) {
				return true;
			}
		}
	}
	return false;
}

/** Nearest step of a grid whose odd steps are delayed by the swing. */
int64_t
to_grid (int64_t ticks, double step, double swing)
{
	/* a swung note is at most half a step late: it still belongs to its own
	 * step, so quantizing again with another swing moves it correctly */
	int64_t const n     = (int64_t) ceil (ticks / step - 0.5 - 1e-6);
	double const  delay = (n % 2) ? (swing - 0.5) * 2.0 * step : 0.0;
	return llrint (n * step + delay);
}

} // namespace

std::shared_ptr<MidiRegion>
ArtesaClips::own_region (Session& s, std::shared_ptr<Trigger> t, std::shared_ptr<Region>& replacement, std::string& error)
{
	std::shared_ptr<MidiRegion> mr = t ? std::dynamic_pointer_cast<MidiRegion> (t->the_region ()) : std::shared_ptr<MidiRegion> ();
	if (!mr) {
		error = _("The slot has no MIDI clip");
		return mr;
	}
	if (source_shared (s, *t, mr->midi_source (0))) {
		try {
			std::shared_ptr<MidiSource> ns = s.create_midi_source_for_session (mr->midi_source (0)->name ());
			std::shared_ptr<MidiRegion> c  = ns ? mr->clone (ns) : std::shared_ptr<MidiRegion> ();
			if (!c) {
				error = _("Could not copy the clip");
				return std::shared_ptr<MidiRegion> ();
			}
			replacement = c;
			replacement->set_name (mr->name ());
			mr          = c;
		} catch (...) {
			error = _("Could not copy the clip");
			return std::shared_ptr<MidiRegion> ();
		}
	}
	return mr;
}

int
ArtesaClips::quantize_clip (Session& s, std::shared_ptr<Trigger> t, QuantizeParams const& p,
                            std::shared_ptr<Region>& replacement, std::string& error)
{
	replacement.reset ();
	std::shared_ptr<MidiRegion> mr = t ? std::dynamic_pointer_cast<MidiRegion> (t->the_region ()) : std::shared_ptr<MidiRegion> ();
	if (!mr) {
		error = _("The slot has no MIDI clip");
		return -1;
	}
	if (p.grid != 4 && p.grid != 8 && p.grid != 16 && p.grid != 32) {
		error = _("The grid must be 4, 8, 16 or 32");
		return -1;
	}

	mr = own_region (s, t, replacement, error);
	if (!mr) {
		return -1;
	}

	std::shared_ptr<MidiModel> model = mr->model ();
	if (!model) {
		error = _("The clip has no notes loaded");
		return -1;
	}

	double const  step     = Temporal::ticks_per_beat * 4.0 / p.grid * (p.triplet ? 2.0 / 3.0 : 1.0);
	double const  swing    = std::max (0.5, std::min (0.75, p.swing));
	double const  strength = std::max (0.0, std::min (1.0, p.strength));
	int64_t const start    = mr->start ().beats ().to_ticks ();
	int64_t const len      = mr->length ().beats ().to_ticks ();
	int           changed  = 0;

	MidiModel::NoteDiffCommand* cmd = model->new_note_diff_command (_("quantize clip"));
	{
		MidiModel::ReadLock lock (model->read_lock ());

		for (auto const& n : model->notes ()) {
			int64_t const pos = n->time ().to_ticks () - start;
			int64_t const dur = n->length ().to_ticks ();
			if (pos < 0 || pos >= len) {
				continue; /* outside the clip */
			}
			int64_t npos = pos + llrint ((to_grid (pos, step, swing) - pos) * strength);
			int64_t ndur = dur;
			if (npos >= len) {
				/* early for the first beat of the next pass: that is the clip's
				 * first beat, unless the same note is already there */
				bool taken = false;
				for (auto const& o : model->notes ()) {
					if (o != n && o->note () == n->note () && o->channel () == n->channel ()) {
						int64_t const op = o->time ().to_ticks () - start;
						taken |= op >= 0 && op < step / 2;
					}
				}
				npos = taken ? pos : npos - len;
			}
			if (p.ends) {
				int64_t const e = pos + dur;
				int64_t const q = e + llrint ((to_grid (e, step, swing) - e) * strength);
				ndur            = npos < pos - len / 2 ? dur : q - npos;
				if (ndur < step / 4) {
					ndur = llrint (step);
				}
			}
			bool c = false;
			if (npos != pos) {
				cmd->change (n, MidiModel::NoteDiffCommand::StartTime, Temporal::Beats::ticks (start + npos));
				c = true;
			}
			if (ndur != dur) {
				cmd->change (n, MidiModel::NoteDiffCommand::Length, Temporal::Beats::ticks (ndur));
				c = true;
			}
			changed += c;
		}
	}

	if (!changed) {
		delete cmd;
		return 0;
	}
	model->apply_diff_command_as_commit (s, cmd);
	return changed;
}
