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
#include <functional>
#include <memory>
#include <string>

#include <ytkmm/menu.h>

#include "ardour/artesa_clips.h"

namespace ARDOUR {
	class MidiOperator;
	class Session;
	class Trigger;
}

/** Artesa: tools for the clips of the cue page.
 *  - Separate Stems... on an audio clip (stems go to the same slot of new tracks)
 *  - Warp to Grid... (transients moved onto the beat grid; Unwarp restores)
 *  - per-scene tempo and meter */
namespace ArtesaClipTools {

/** Add the clip items to a slot's context menu. */
void add_clip_menu_items (Gtk::Menu_Helpers::MenuList&, std::shared_ptr<ARDOUR::Trigger>, ARDOUR::Session*);

/** Add the scene items to a scene (cue row) context menu. */
void add_scene_menu_items (Gtk::Menu_Helpers::MenuList&, int32_t scene, ARDOUR::Session*, std::function<void ()> changed = std::function<void ()> ());

/** Quantize a MIDI clip (see ArtesaClips::quantize_clip) and put the result in
 * its slot. Returns the number of notes changed, or -1 with `error`. */
int quantize (std::shared_ptr<ARDOUR::Trigger>, ARDOUR::Session*, ARDOUR::ArtesaClips::QuantizeParams const&, std::string& error);

/** Do something with the notes of a MIDI clip that are heard. The clip gets its
 * own copy of them if they are also used elsewhere. */
bool edit_notes (std::shared_ptr<ARDOUR::Trigger>, ARDOUR::Session*, ARDOUR::MidiOperator&, std::string& error);

/** Tooltip text for a scene button (its tempo and meter, if any). */
std::string scene_tooltip (ARDOUR::Session*, int32_t scene);

} // namespace ArtesaClipTools
