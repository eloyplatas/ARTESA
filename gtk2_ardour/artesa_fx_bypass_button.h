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

#include "pbd/signals.h"

#include "widgets/ardour_button.h"

namespace ARDOUR {
	class Route;
	class Session;
}

/** Artesa: the button of a mixer strip to hear it without its plugins, as loud as with them */
class ArtesaFXBypassButton : public ArdourWidgets::ArdourButton
{
public:
	ArtesaFXBypassButton ();
	~ArtesaFXBypassButton ();

	void set_route (std::shared_ptr<ARDOUR::Route>, ARDOUR::Session*);

	/** all tracks and busses that are selected: to what the first of them is not */
	static void toggle_selected (ARDOUR::Session*);

private:
	bool pressed (GdkEventButton*);
	void arm (bool);
	void update ();
	void update_text ();
	void menu (GdkEventButton*);

	std::weak_ptr<ARDOUR::Route> _route;
	ARDOUR::Session*             _session;
	bool                         _armed;
	PBD::ScopedConnectionList    _connections;
	sigc::connection             _timer;
};
