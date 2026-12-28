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
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include <boost/property_tree/ptree.hpp>

#include "pbd/id.h"

namespace ARDOUR {
	class AutomationControl;
	class Region;
	class Route;
	class Session;
	class Stripable;
}

/** Artesa: tools for remote control (the MCP server), run on the GUI thread.
 * They are registered in ARDOUR::ArtesaRemote; the MCP HTTP surface lists
 * and calls them. */
namespace ArtesaRemoteGUI {

/** Register every tool (once). */
void init ();

/* parts, one per file */
void register_core_tools ();     ///< actions, controls, automation, Lua
void register_feature_tools ();  ///< restoration, stems, jobs, presets
void register_cue_tools ();      ///< Cue page: clips and scenes
void register_loudness_tools (); ///< match loudness
void register_link_tools ();     ///< Ableton Link
void register_live_output_tools (); ///< the master's output to a file
void register_midi_learn_tools (); ///< MIDI learn and assignments
void register_modulation_tools (); ///< modulators; delta and matched bypass
void register_reference_tools (); ///< A/B with reference tracks
void register_console_tools ();   ///< channel strips of the console
void register_fx_bypass_tools (); ///< tracks without their plugins
void register_scale_tools ();    ///< scales, fit notes to them
void register_warp_tools ();     ///< warp markers, quantize audio
void register_take_tools ();     ///< take lanes and comping
void register_session_tools ();  ///< export, video, groups, VCAs, ports

/* ---- helpers shared by the tool files ---- */

namespace pt = boost::property_tree;

typedef std::function<bool (pt::ptree const& args, std::ostringstream& out, std::string& error)> Fn;

void add (std::string const& name, std::string const& title, std::string const& description,
          std::string const& input_schema, Fn fn, int timeout_s = 60);

std::string q (std::string const&);  ///< JSON string, quoted
std::string num (double);            ///< JSON number (null if not finite)
inline std::string b (bool v) { return v ? "true" : "false"; }

std::optional<std::string> get_str (pt::ptree const&, std::string const& path);
std::optional<double>      get_num (pt::ptree const&, std::string const& path);
std::optional<bool>        get_bool (pt::ptree const&, std::string const& path);
std::vector<std::string>   get_str_array (pt::ptree const&, std::string const& path);

ARDOUR::Session* session ();          ///< the loaded session, or 0
bool             parse_id (std::string const&, PBD::ID&); ///< strict: decimal digits only

std::shared_ptr<ARDOUR::Stripable>         stripable_by_id (std::string const&);
std::shared_ptr<ARDOUR::Route>             route_by_id (std::string const&);
/** the slot that trackId and scene name; false if there is no clip in it */
bool clip_arg (pt::ptree const&, std::shared_ptr<ARDOUR::Trigger>&, std::string& error);
std::shared_ptr<ARDOUR::Region>            region_by_id (std::string const&);
std::shared_ptr<ARDOUR::AutomationControl> control_by_id (std::string const&);

/** run `f` in another thread and wait for it, while the GUI goes on */
void off_gui_thread (std::function<void ()> const& f);

/** loudness (LUFS) and true peak (dBTP; -200: silence) of what these routes put
 * out between two points, by a faster than realtime export. Blocks, while the
 * GUI goes on; `progress` returns false to stop. */
bool measure_outputs (std::vector<std::shared_ptr<ARDOUR::Route> > const&, int64_t start, int64_t end,
                      std::function<bool (double)> const& progress, std::vector<std::pair<double, double> >& levels, std::string& error);

/** a time in samples from {"sample": n} or {"seconds": s} at `path` (prefix, may be "") */
std::optional<int64_t> get_time (pt::ptree const&, std::string const& prefix);

} // namespace ArtesaRemoteGUI
