/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#include <cmath>
#include <map>
#include <vector>

#include <rubberband/RubberBandStretcher.h>

#include "pbd/error.h"
#include "pbd/progress.h"
#include "pbd/stateful_diff_command.h"
#include "pbd/xml++.h"

#include "temporal/tempo.h"

#include "ardour/artesa_clips.h"
#include "ardour/artesa_link.h"
#include "ardour/audioregion.h"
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
}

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
	if (si.empty ()) {
		return;
	}

	TempoMap::WritableSharedPtr tmap = TempoMap::write_copy ();
	timepos_t const             pos (s.transport_sample ());
	bool                        changed = false;

	if (si.bpm > 0) {
		Temporal::TempoPoint const& tp = tmap->tempo_at (pos);
		if (fabs (tp.note_types_per_minute () - si.bpm) > 1e-6 || tp.ramped ()) {
			tmap->change_tempo (const_cast<Temporal::TempoPoint&> (tp), Temporal::Tempo (si.bpm, tp.note_type ()));
			changed = true;
		}
	}
	if (si.divisions > 0 && si.note > 0) {
		Temporal::MeterPoint const& mp = tmap->meter_at (pos);
		if (mp.divisions_per_bar () != si.divisions || mp.note_value () != si.note) {
			tmap->set_meter (Temporal::Meter (si.divisions, si.note), mp.time ());
			changed = true;
		}
	}
	if (changed) {
		TempoMap::update (tmap);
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
place_clip (Session& s, Playlist& pl, TriggerPtr const& trig, ClipRecord const& cr, samplepos_t end)
{
	std::shared_ptr<Region> region = trig->the_region ();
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

		/* a stretching trigger plays its beats at the session tempo */
		AudioTrigger* at = dynamic_cast<AudioTrigger*> (trig.get ());
		if (at && at->stretchable () && at->segment_tempo () > 0 && at->segment_beatcnt () > 0) {
			samplecnt_t const p = tmap->sample_at (b0 + Beats::from_double (at->segment_beatcnt ())) - origin;
			if (p > 0) {
				played = p;
			}
		}

		std::shared_ptr<Region> base = region;
		if (llabs (played - natural) > std::max<samplecnt_t> (1, natural / 1000)) {
			base = stretched (s, ar, played, at->stretch_mode ());
			if (!base) {
				PBD::warning << string_compose (_("Record clips: could not stretch '%1', placed unstretched"), region->name ()) << endmsg;
				base   = region;
				played = natural;
			}
		}
		if (played <= 0) {
			return;
		}

		samplecnt_t const step = pass > Beats () ? tmap->sample_at (b0 + pass) - origin : played;
		if (step <= 0) {
			return;
		}

		for (samplepos_t pos = origin; pos < end; pos += step) {
			samplepos_t const from = std::max (pos, start);
			samplepos_t const to   = std::min (end, pos + std::min (step, played));
			if (to <= from) {
				continue;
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

void
ArtesaClips::flush_clip_recording (Session& s)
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
			TriggerPtr trig = box->trigger (ev[n].slot);
			if (trig) {
				place_clip (s, *pl, trig, ev[n], end);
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
