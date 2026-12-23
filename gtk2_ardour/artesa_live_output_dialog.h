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

#include <sigc++/signal.h>

#include "ardour/artesa_live_output.h"

namespace ARDOUR {
	class Session;
}

/** Artesa: File > Save Live Output to Disk (see ARDOUR::ArtesaLiveOutput). */
namespace ArtesaLiveOutputUI {

void toggle (); ///< ask what and start; or finish, if it is running
void stop ();   ///< finish, and tell where the file is

/** once a session is there: watch for the end of a recording */
void init ();

std::string status (); ///< short text for the transport bar

ARDOUR::ArtesaLiveOutput::Config load (ARDOUR::Session&);
void                             save (ARDOUR::Session&, ARDOUR::ArtesaLiveOutput::Config const&);

extern sigc::signal<void> Changed; ///< started, stopped, or time went on

} // namespace ArtesaLiveOutputUI
