/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#pragma once

#include <string>

#include "pbd/signals.h"

#include "widgets/ardour_button.h"

namespace ARDOUR {
	class Session;
}

/** Artesa: Ableton Link in the transport bar. Click: on and off; right click:
 * options. It shows how many others there are. */
class ArtesaLinkButton : public ArdourWidgets::ArdourButton
{
public:
	ArtesaLinkButton ();

	/** the engine for the session, and the timer that keeps it going */
	static void set_session (ARDOUR::Session*);
	static void toggle ();

private:
	bool pressed (GdkEventButton*);
	bool update ();
	void popup (GdkEventButton*);

	int                       _count;
	std::string               _tip;
	PBD::ScopedConnectionList _connections;
};
