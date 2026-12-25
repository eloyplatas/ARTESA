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

#include "ardour/artesa_scale.h"

class EditingContext;
class MidiView;

namespace ARDOUR {
	class MidiRegion;
	class Session;
	class Trigger;
}

/** Artesa: "Fit to Scale..." for notes, regions and clips */
namespace ArtesaScaleUI {

/** the selected notes of each view, or all of them if none are */
void fit_views (EditingContext&, std::vector<MidiView*> const&);
/** the selected notes, along the scale of their track */
void step (EditingContext&, std::vector<MidiView*> const&, int degrees);
void fit_clip (std::shared_ptr<ARDOUR::Trigger>, ARDOUR::Session*);

/** the notes of a region, or of a clip, that are heard */
ARDOUR::ArtesaFitToScale::Notes notes_of (std::shared_ptr<ARDOUR::MidiRegion>);

/** the names of the scales, the usual ones first */
std::vector<std::string> const& scales ();

} // namespace ArtesaScaleUI
