/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#pragma once

#include <glibmm/refptr.h>

namespace Gtk {
	class ActionGroup;
}

namespace ARDOUR {
	class Session;
}

/** Artesa: "Edit > MCP Server for Claude" check item. The MCP server is
 * an ordinary control surface (off by default); this turns it on or off
 * and follows changes made in Preferences > Control Surfaces. */
namespace ArtesaMCP {
	void register_actions (Glib::RefPtr<Gtk::ActionGroup> common);
	void set_session (ARDOUR::Session*);
}
