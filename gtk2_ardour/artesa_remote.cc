/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#include <cctype>
#include <cmath>
#include <cstdio>

#include <boost/property_tree/json_parser.hpp>

#include "pbd/controllable.h"

#include "ardour/artesa_remote.h"
#include "ardour/automation_control.h"
#include "ardour/region.h"
#include "ardour/region_factory.h"
#include "ardour/route.h"
#include "ardour/session.h"
#include "ardour/stripable.h"

#include "ardour_ui.h"
#include "artesa_bounce_track.h"
#include "artesa_remote.h"

using namespace ARDOUR;

namespace ArtesaRemoteGUI {

void
init ()
{
	static bool done = false;
	if (done) {
		return;
	}
	done = true;
	register_core_tools ();
	register_feature_tools ();
	register_session_tools ();
	register_cue_tools ();
	register_reference_tools ();
	register_live_output_tools ();
	register_link_tools ();
	register_loudness_tools ();
	register_midi_learn_tools ();
	register_modulation_tools ();
	register_fx_bypass_tools ();
	register_console_tools ();
	register_scale_tools ();
	register_warp_tools ();
	register_take_tools ();
	ArtesaBounce::register_remote_tool ();
}

void
add (std::string const& name, std::string const& title, std::string const& description,
     std::string const& input_schema, Fn fn, int timeout_s)
{
	ArtesaRemote::Tool t;
	t.name         = name;
	t.title        = title;
	t.description  = description;
	t.input_schema = input_schema;
	t.gui_thread   = true;
	t.timeout_s    = timeout_s;
	t.handler      = [fn] (std::string const& args, std::string& result, std::string& error) {
		pt::ptree tree;
		try {
			std::istringstream is (args.empty () ? std::string ("{}") : args);
			pt::read_json (is, tree);
		} catch (std::exception const& e) {
			error = std::string ("Invalid arguments: ") + e.what ();
			return false;
		}
		std::ostringstream out;
		if (!fn (tree, out, error)) {
			if (error.empty ()) {
				error = "failed";
			}
			return false;
		}
		result = out.str ();
		return true;
	};
	ArtesaRemote::register_tool (t);
}

std::string
q (std::string const& s)
{
	std::string r = "\"";
	for (unsigned char c : s) {
		switch (c) {
			case '"':  r += "\\\""; break;
			case '\\': r += "\\\\"; break;
			case '\n': r += "\\n"; break;
			case '\r': r += "\\r"; break;
			case '\t': r += "\\t"; break;
			default:
				if (c < 0x20) {
					char buf[8];
					snprintf (buf, sizeof (buf), "\\u%04x", c);
					r += buf;
				} else {
					r += (char)c;
				}
		}
	}
	return r + "\"";
}

std::string
num (double v)
{
	if (!std::isfinite (v)) {
		return "null";
	}
	char buf[64];
	snprintf (buf, sizeof (buf), "%.10g", v);
	return buf;
}

std::optional<std::string>
get_str (pt::ptree const& t, std::string const& path)
{
	boost::optional<pt::ptree const&> n = t.get_child_optional (pt::ptree::path_type (path, '/'));
	if (!n || !n->empty ()) {
		return std::nullopt;
	}
	return n->data ();
}

std::optional<double>
get_num (pt::ptree const& t, std::string const& path)
{
	std::optional<std::string> s = get_str (t, path);
	if (!s || s->empty ()) {
		return std::nullopt;
	}
	char*        end = 0;
	double const v   = strtod (s->c_str (), &end);
	if (!end || *end != '\0') {
		return std::nullopt;
	}
	return v;
}

std::optional<bool>
get_bool (pt::ptree const& t, std::string const& path)
{
	std::optional<std::string> s = get_str (t, path);
	if (!s) {
		return std::nullopt;
	}
	if (*s == "true" || *s == "1" || *s == "yes" || *s == "on") {
		return true;
	}
	if (*s == "false" || *s == "0" || *s == "no" || *s == "off") {
		return false;
	}
	return std::nullopt;
}

std::vector<std::string>
get_str_array (pt::ptree const& t, std::string const& path)
{
	std::vector<std::string>          r;
	boost::optional<pt::ptree const&> n = t.get_child_optional (pt::ptree::path_type (path, '/'));
	if (!n) {
		return r;
	}
	if (n->empty ()) {
		if (!n->data ().empty ()) {
			r.push_back (n->data ());
		}
		return r;
	}
	for (auto const& c : *n) {
		r.push_back (c.second.data ());
	}
	return r;
}

Session*
session ()
{
	return ARDOUR_UI::instance () ? ARDOUR_UI::instance ()->the_session () : 0;
}

bool
parse_id (std::string const& s, PBD::ID& id)
{
	if (s.empty () || s.size () > 20) {
		return false;
	}
	for (char c : s) {
		if (!isdigit ((unsigned char)c)) {
			return false;
		}
	}
	id = PBD::ID (s);
	return true;
}

std::shared_ptr<Stripable>
stripable_by_id (std::string const& s)
{
	PBD::ID id;
	if (!session () || !parse_id (s, id)) {
		return std::shared_ptr<Stripable> ();
	}
	return session ()->stripable_by_id (id);
}

std::shared_ptr<Route>
route_by_id (std::string const& s)
{
	return std::dynamic_pointer_cast<Route> (stripable_by_id (s));
}

std::shared_ptr<Region>
region_by_id (std::string const& s)
{
	PBD::ID id;
	if (!parse_id (s, id)) {
		return std::shared_ptr<Region> ();
	}
	return RegionFactory::region_by_id (id);
}

std::shared_ptr<AutomationControl>
control_by_id (std::string const& s)
{
	PBD::ID id;
	if (!parse_id (s, id)) {
		return std::shared_ptr<AutomationControl> ();
	}
	return std::dynamic_pointer_cast<AutomationControl> (PBD::Controllable::by_id (id));
}

std::optional<int64_t>
get_time (pt::ptree const& t, std::string const& prefix)
{
	std::string const ks = prefix.empty () ? std::string ("sample") : prefix + "Sample";
	std::string const kt = prefix.empty () ? std::string ("seconds") : prefix + "Seconds";
	if (std::optional<double> v = get_num (t, ks)) {
		return (int64_t)llround (*v);
	}
	if (std::optional<double> v = get_num (t, kt)) {
		if (!session ()) {
			return std::nullopt;
		}
		return (int64_t)llround (*v * session ()->nominal_sample_rate ());
	}
	return std::nullopt;
}

} // namespace ArtesaRemoteGUI
