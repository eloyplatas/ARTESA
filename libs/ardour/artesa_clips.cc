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
#include "ardour/audioregion.h"
#include "ardour/playlist.h"
#include "ardour/rb_effect.h"
#include "ardour/region_factory.h"
#include "ardour/route.h"
#include "ardour/session.h"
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
	SceneInfo const si = scene_info (s, scene);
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
stretched (Session& s, std::shared_ptr<AudioRegion> const& r, samplecnt_t new_len)
{
	TimeFXRequest req;
	req.time_fraction  = Temporal::ratio_t (new_len, std::max<samplecnt_t> (1, r->length_samples ()));
	req.pitch_fraction = 1.0;
	req.opts           = RubberBand::RubberBandStretcher::OptionProcessOffline | RubberBand::RubberBandStretcher::OptionStretchPrecise
	           | RubberBand::RubberBandStretcher::OptionTransientsCrisp;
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

/** Put a clip on the playlist from `start` to `end`, repeating it like the
 * trigger loops it. */
void
place_clip (Session& s, Playlist& pl, TriggerPtr const& trig, samplepos_t start, samplepos_t end)
{
	std::shared_ptr<Region> region = trig->the_region ();
	if (!region) {
		return;
	}

	if (std::shared_ptr<AudioRegion> ar = std::dynamic_pointer_cast<AudioRegion> (region)) {
		samplecnt_t const natural = ar->length_samples ();
		samplecnt_t       played  = natural;

		/* a stretching trigger plays its beats at the session tempo */
		AudioTrigger* at = dynamic_cast<AudioTrigger*> (trig.get ());
		if (at && at->stretchable () && at->segment_tempo () > 0 && at->segment_beatcnt () > 0) {
			Beats const       b0 = timepos_t (start).beats ();
			Beats const       b1 = b0 + Beats::from_double (at->segment_beatcnt ());
			samplecnt_t const p  = timepos_t (b1).samples () - start;
			if (p > 0) {
				played = p;
			}
		}

		std::shared_ptr<Region> base = region;
		if (llabs (played - natural) > std::max<samplecnt_t> (1, natural / 1000)) {
			base = stretched (s, ar, played);
			if (!base) {
				PBD::warning << string_compose (_("Record clips: could not stretch '%1', placed unstretched"), region->name ()) << endmsg;
				base   = region;
				played = natural;
			}
		}
		if (played <= 0) {
			return;
		}

		for (samplepos_t pos = start; pos < end; pos += played) {
			std::shared_ptr<Region> c = RegionFactory::create (base, true);
			samplecnt_t const       len = std::min<samplecnt_t> (played, end - pos);
			c->set_length (timecnt_t (len));
			if (std::shared_ptr<AudioRegion> car = std::dynamic_pointer_cast<AudioRegion> (c)) {
				car->set_scale_amplitude (trig->gain ());
			}
			pl.add_region (c, timepos_t (pos));
		}
		return;
	}

	/* MIDI: in beats */
	Beats const len = region->length ().beats ();
	if (len <= Beats ()) {
		return;
	}
	Beats const b_end = timepos_t (end).beats ();
	for (Beats pos = timepos_t (start).beats (); pos < b_end; pos += len) {
		std::shared_ptr<Region> c  = RegionFactory::create (region, true);
		Beats const             cl = std::min (len, b_end - pos);
		c->set_length (timecnt_t (cl));
		pl.add_region (c, timepos_t (pos));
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
				place_clip (s, *pl, trig, start, end);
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
