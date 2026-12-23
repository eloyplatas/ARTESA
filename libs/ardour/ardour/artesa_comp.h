/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#pragma once

#include <memory>
#include <string>
#include <vector>

#include "temporal/timeline.h"

#include "ardour/libardour_visibility.h"
#include "ardour/types.h"

namespace ARDOUR {

class Playlist;
class Region;
class Session;
class Track;

/** Artesa: take lanes and comping.
 *
 * The takes of a track are ordinary playlists of it (so other versions of
 * Artesa and Ardour open the session as usual): the one in use is the comp,
 * the others are the lanes. Choosing part of a take copies that part of its
 * lane into the comp, replacing what was there, with crossfades; the lanes
 * are never changed. */
namespace ArtesaComp {

/** The track's other playlists that have something in them, oldest first. */
LIBARDOUR_API std::vector<std::shared_ptr<Playlist> > lanes (std::shared_ptr<Track>);

/** Turn lanes on or off for a track. Turning them on, when it has no takes
 * yet, makes them from its regions: overlapping ones (from loop recording)
 * become one take each. While on, every recording pass becomes a take. */
LIBARDOUR_API void enable (std::shared_ptr<Track>, bool);

/** Copies of the regions in the comp as new takes, one per layer. */
LIBARDOUR_API int make_lanes_from_comp (std::shared_ptr<Track>);

/** A take with a copy of the comp as it is now. */
LIBARDOUR_API std::shared_ptr<Playlist> keep_comp (std::shared_ptr<Track>);

/** Put [start, end) of a take into the comp. Tracks in the same route group
 * (active, with "Selection" shared) that have a take of the same recording
 * pass get the same edit. Undoable. @return false if the take has nothing there */
LIBARDOUR_API bool choose (std::shared_ptr<Track>, std::shared_ptr<Playlist> lane, Temporal::timepos_t const& start,
                           Temporal::timepos_t const& end, double crossfade_ms = 10);

struct LIBARDOUR_API Span {
	Temporal::timepos_t start;
	Temporal::timepos_t end;
};

/** The parts of a take that are in the comp. */
LIBARDOUR_API std::vector<Span> chosen (std::shared_ptr<Track>, std::shared_ptr<Playlist> lane);

/** Track calls this with the regions of a recording that just ended (one per
 * loop pass), each at its position but in no playlist yet. They become takes;
 * returns the ones that the comp needs: later passes hide earlier ones. */
std::vector<std::shared_ptr<Region> > captured (Track&, std::vector<std::shared_ptr<Region> > const&, std::string const& take_id);

} // namespace ArtesaComp
} // namespace ARDOUR
