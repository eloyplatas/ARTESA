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

#include "ardour/libardour_visibility.h"
#include "ardour/midi_model.h"
#include "ardour/midi_operator.h"
#include "ardour/scale.h"

namespace ARDOUR {

/** Artesa: move notes into a scale, and up or down along it. */
class LIBARDOUR_API ArtesaFitToScale : public MidiOperator
{
public:
	enum Outside {
		Nearest, ///< the lower one if both are as near
		Lower,
		Higher,
		Stay ///< not in the scale; moved by degrees, they keep their distance to it
	};
	struct Result {
		int notes   = 0;
		int outside = 0; ///< not in the scale
		int changed = 0; ///< with another pitch
		int merged  = 0; ///< gone: they became the same note as another at the same time
		int cut     = 0; ///< shorter: they became the same note as one that begins before they end
	};
	typedef Evoral::Sequence<Temporal::Beats>::Notes Notes;

	ArtesaFitToScale (MusicalKey const&, Outside, int degrees);

	int pitch (int note) const; ///< what becomes of a note

	/** @return 0 if nothing changes. Adds to result(). */
	PBD::Command* operator() (std::shared_ptr<MidiModel>, Temporal::Beats, std::vector<Notes>&);
	std::string   name () const;

	Result const& result () const { return _result; }

private:
	std::vector<int> _scale; ///< all notes in it, rising
	Outside          _outside;
	int              _degrees;
	Result           _result;
};

} // namespace ARDOUR
