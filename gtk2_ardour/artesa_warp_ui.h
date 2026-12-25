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

#include "ardour/artesa_warp.h"

namespace ArdourCanvas {
	class Container;
	class Line;
	class Rectangle;
}

class AudioRegionView;
class Editor;

namespace ArtesaWarpUI {

/** Regions that are warped as one, the leading one first, and their markers in its time */
struct Change {
	std::vector<std::shared_ptr<ARDOUR::AudioRegion> > regions;
	ARDOUR::ArtesaWarpMap                              map;
};

/** a region, and those of its group or of the selection that are at the same place */
std::vector<std::shared_ptr<ARDOUR::AudioRegion> > together (Editor&, AudioRegionView*);

/** Stretch what is needed, and put the new regions in place, as one undo step.
 * GUI thread; it goes on, with a progress window if it takes long.
 * @return false if there was an error (or "cancelled") */
bool commit (std::vector<Change> const&, std::string const& what, std::string& error,
             std::vector<std::shared_ptr<ARDOUR::Region> >* results = 0);

/** markers for the ends of the region, so that what is outside does not move */
ARDOUR::ArtesaWarpMap with_ends (ARDOUR::ArtesaWarpMap, std::shared_ptr<ARDOUR::Region const>);

struct Quantize {
	bool   find        = true;  ///< attacks; else the markers there are
	int    listen      = -1;    ///< index of the region to find them in; -1: all
	double threshold   = -35;   ///< dB
	double sensitivity = 40;    ///< 0..100
	double grid        = .25;   ///< in quarter notes; 0: the editor's
	double swing       = 50;    ///< %, 50: straight
	double strength    = 100;   ///< %
	double reach       = 100;   ///< %: attacks farther than this part of half a grid step are left alone
	bool   only_mark   = false; ///< do not move anything
};

struct Plan {
	ARDOUR::ArtesaWarpMap map;
	int                   found = 0, moved = 0;
	double                average = 0; ///< distance from the grid, ms
};

/** attacks, in the time of regions[0]->start(). Slow; any thread. */
std::vector<samplepos_t> attacks (std::vector<std::shared_ptr<ARDOUR::AudioRegion> > const&, Quantize const&);
Plan                     plan (std::vector<std::shared_ptr<ARDOUR::AudioRegion> > const&, std::vector<samplepos_t> const& attacks, Quantize const&);

/* actions, on the selected regions, or the one under the mouse */
void add_marker (Editor&);
void quantize (Editor&);
void remove_all (Editor&);

/** make what the cache lacks */
void session_loaded (ARDOUR::Session*);

/** what a region view shows */
class Markers
{
public:
	Markers (AudioRegionView&, ArdourCanvas::Container*);
	~Markers ();
	void update (); ///< number, place and size
	bool move (size_t index, double x); ///< while dragging

private:
	struct Marker {
		ArdourCanvas::Line*      line;
		ArdourCanvas::Rectangle* handle;
	};
	AudioRegionView&         _view;
	ArdourCanvas::Container* _group;
	std::vector<Marker>      _markers;
	ARDOUR::ArtesaWarpMap    _map;
};

} // namespace ArtesaWarpUI
