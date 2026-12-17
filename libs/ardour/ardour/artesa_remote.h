/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#pragma once

#include <functional>
#include <string>
#include <vector>

#include "ardour/libardour_visibility.h"

namespace ARDOUR {

/** Artesa: extra remote-control tools (used by the MCP surface).
 *
 * The GUI registers tools here; the MCP HTTP surface lists them next to its
 * own and calls them. A tool gets its arguments as a JSON object (text) and
 * returns a JSON value (text) or an error message. Tools marked `gui_thread`
 * must be called on the GUI thread (the surface takes care of that). */
namespace ArtesaRemote {

typedef std::function<bool (std::string const& args_json, std::string& result_json, std::string& error)> Handler;

struct LIBARDOUR_API Tool {
	std::string name;         ///< "group/verb"
	std::string title;
	std::string description;
	std::string input_schema; ///< a JSON Schema object (text)
	bool        gui_thread = true;
	int         timeout_s  = 60; ///< how long a caller should wait for it
	Handler     handler;
};

LIBARDOUR_API void register_tool (Tool const&);
LIBARDOUR_API void unregister_all ();
LIBARDOUR_API std::vector<Tool> tools ();

/** Find a tool by name; "a/b", "a_b" and "a.b" are the same name. */
LIBARDOUR_API bool find (std::string const& name, Tool& out);

/** Same normalisation `find` uses (all separators become '_'). */
LIBARDOUR_API std::string normalize_name (std::string const&);

} // namespace ArtesaRemote
} // namespace ARDOUR
