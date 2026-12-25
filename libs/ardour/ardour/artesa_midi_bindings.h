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
#include <vector>

#include "pbd/id.h"
#include "pbd/signals.h"

#include "ardour/libardour_visibility.h"

namespace PBD {
	class Controllable;
}

namespace ARDOUR {

class Port;

/** Artesa: one thing on a MIDI controller, and what it moves */
struct LIBARDOUR_API ArtesaMidiBinding {
	enum Mode {
		Absolute,     ///< knob or fader; for switches: each press toggles
		Latching,     ///< switches only: the button itself has an on and an off
		RelativeTwos, ///< endless knobs, in the usual dialects: 1, 2.. up; 127, 126.. down
		RelativeSign, ///< 1, 2.. up; 65, 66.. down
		RelativeSignInverse, ///< 65, 66.. up; 1, 2.. down
		RelativeOffset,      ///< 65, 66.. up; 63, 62.. down
	};

	uint64_t                         key = 0;   ///< for as long as the program runs
	std::weak_ptr<PBD::Controllable> control;   ///< expired: missing now
	PBD::ID                          control_id = PBD::ID (0);
	std::string                      name;      ///< as last seen, for display
	std::string                      device;    ///< the surface it belongs to
	bool                             toggle  = false; ///< the control is a switch

	int event   = 0; ///< MIDI status byte without the channel
	int channel = 0; ///< 0..15
	int number  = 0; ///< controller or note

	Mode   mode   = Absolute;
	double min    = 0; ///< 0..1 of the control's travel
	double max    = 1;
	bool   invert = false;
	bool   pickup = true; ///< do nothing until the knob passes the control's value

	/** "CC 21, channel 1" */
	std::string midi_name () const;
};

/** Artesa: a control surface whose learned bindings can be listed and changed.
 * Any thread may call; changes happen in the surface's own thread, soon. */
class LIBARDOUR_API ArtesaMidiBindings
{
public:
	virtual ~ArtesaMidiBindings ();

	virtual std::vector<ArtesaMidiBinding> midi_bindings () = 0;
	/** changes mode, range, inversion and pickup, by key */
	virtual void set_midi_binding (ArtesaMidiBinding const&) = 0;
	/** bind without learning; what used that MIDI message, or moved that control, is forgotten */
	virtual void add_midi_binding (ArtesaMidiBinding const&) = 0;
	virtual void remove_midi_binding (uint64_t key) = 0;
	/** for display when the control is missing; does not signal */
	virtual void name_midi_binding (uint64_t key, std::string const&) = 0;
	virtual std::shared_ptr<Port> midi_bindings_port () const = 0;

	static PBD::Signal<void()> BindingsChanged; ///< from any thread

	static uint64_t new_key ();
};

/** Artesa: the control that the user moved last, wherever: also in the own
 * window of a plugin that does not tell when its knobs are grabbed. */
class LIBARDOUR_API ArtesaLastMoved
{
public:
	static std::shared_ptr<PBD::Controllable> get ();

	/** surely moved by the user */
	static void set (std::weak_ptr<PBD::Controllable>);
	/** a plugin changed its own parameter. It may be the user, or not:
	 * confirm() decides, with what the GUI knows of the mouse. Realtime safe. */
	static void maybe (std::weak_ptr<PBD::Controllable> const&);
	static void confirm (bool by_user);
};

} // namespace ARDOUR
