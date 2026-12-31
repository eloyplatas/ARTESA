/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#pragma once

#include <cstdint>
#include <memory>
#include <string>

#include "ardour/libardour_visibility.h"

namespace ARDOUR {

class Region;
class Session;
class Trigger;

/** Artesa: additions to the clip (cue) page. */
namespace ArtesaClips {

/** A scene's own tempo and meter, applied when the scene is launched.
 * bpm == 0 / divisions == 0 mean "leave as is". */
struct LIBARDOUR_API SceneInfo {
	double bpm       = 0;
	int    divisions = 0; ///< beats per bar
	int    note      = 4; ///< note value of a beat

	bool empty () const { return bpm <= 0 && divisions <= 0; }
};

LIBARDOUR_API SceneInfo scene_info (Session&, int32_t scene);
LIBARDOUR_API void      set_scene_info (Session&, int32_t scene, SceneInfo const&);

/** Called when a scene is launched (Session::trigger_cue_row): change the
 * tempo and meter where its clips will start, like Live's scene tempo. */
LIBARDOUR_API void apply_scene (Session&, int32_t scene);

/** The same for scenes that are launched by cue markers: their tempos are part of the tempo map,
 * where the markers are. To be called when markers or scenes change. */
LIBARDOUR_API void sync_cue_tempos (Session&);

/** Called when the transport stops: turn the clip launches logged while
 * recording (TriggerBox::clip_records) into regions on the tracks. */
LIBARDOUR_API void flush_clip_recording (Session&);

/** Quantize the notes of a MIDI clip, with swing. */
struct LIBARDOUR_API QuantizeParams {
	int    grid     = 16;    ///< note value of the grid: 4, 8, 16, 32
	bool   triplet  = false;
	double strength = 1.0;   ///< 0..1, how far notes move to the grid
	double swing    = 0.5;   ///< 0.5 (straight) .. 0.75: where the off-beat falls in each pair of steps
	bool   ends     = false; ///< quantize note ends too (otherwise notes keep their length)
};

/** Undoable. If the notes are also used elsewhere (the timeline, another
 * slot), the clip gets its own copy first and `replacement` is the region to
 * put in the slot (null when the slot's region was edited in place).
 * @return number of notes changed, or -1 with `error` set. */
LIBARDOUR_API int quantize_clip (Session&, std::shared_ptr<Trigger>, QuantizeParams const&,
                                 std::shared_ptr<Region>& replacement, std::string& error);

/** The MIDI region of a slot, to change its notes. If they are also used
 * elsewhere it is a copy, and `replacement` is to be put in the slot. */
LIBARDOUR_API std::shared_ptr<MidiRegion> own_region (Session&, std::shared_ptr<Trigger>, std::shared_ptr<Region>& replacement, std::string& error);

} // namespace ArtesaClips
} // namespace ARDOUR
