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

namespace ARDOUR {
	class Route;
	class Track;
}

/** Artesa: "Bounce Track" — render whole tracks to new audio tracks.
 *
 * The range is the extent of the track's regions (plus an optional tail
 * for reverbs and delays). With processing, the plugins, trim and fader
 * (with its automation) are rendered; the panner is not, its static
 * position is copied to the new track. MIDI tracks are rendered through
 * their instrument. The new track goes right below the original, with
 * its colour and output connections; the original can be muted,
 * deactivated (no CPU) or left alone.
 */
namespace ArtesaBounce {

enum Original { KeepOriginal, MuteOriginal, DeactivateOriginal };

struct Options {
	bool     with_processing = true;
	double   tail_seconds    = 2.0;
	Original original        = MuteOriginal;
};

struct Result {
	std::shared_ptr<ARDOUR::Track> source;
	std::shared_ptr<ARDOUR::Route> bounced;   ///< null on error/cancel
	std::string                    error;
	bool                           cancelled = false;
};

/** Menu entry: bounce the selected tracks (or `clicked` when it is not
 * part of the selection), after a dialog with the options. */
void bounce_selected_tracks ();
void bounce_from_track_menu (std::weak_ptr<ARDOUR::Route> clicked);

/** Run without dialogs. With `progress` a progress window with Cancel is
 * shown and the rendering runs in a worker thread; without it, it runs
 * on the calling (GUI) thread. */
std::vector<Result> bounce_tracks (std::vector<std::shared_ptr<ARDOUR::Track> > const&, Options const&, bool progress);

/** MCP tool tracks/bounce */
void register_remote_tool ();

}
