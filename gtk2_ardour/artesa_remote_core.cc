/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

/* Artesa remote tools, layer 1: generic access to everything.
 *  - actions/*     every GUI action (menus, key bindings)
 *  - controls/*    every automatable parameter (faders, pans, sends, plugins)
 *  - automation/*  automation lists of those parameters
 *  - lua/execute   Lua with the same bindings as Window > Scripting
 */

#include <glibmm/main.h>
#include <algorithm>
#include <cmath>
#include <set>

#include <ytkmm/toggleaction.h>

#include "pbd/memento_command.h"

#include "ardour/automatable.h"
#include "ardour/automation_control.h"
#include "ardour/automation_list.h"
#include "ardour/dB.h"
#include "ardour/event_type_map.h"
#include "ardour/lua_api.h"
#include "ardour/luabindings.h"
#include "ardour/pannable.h"
#include "ardour/plugin_insert.h"
#include "ardour/route.h"
#include "ardour/session.h"
#include "ardour/stripable.h"

#include "LuaBridge/LuaBridge.h"
#include "lua/luastate.h"

#include "gtkmm2ext/actions.h"

#include "actions.h"
#include "artesa_remote.h"
#include "luainstance.h"
#include "public_editor.h"
#include "ui_config.h"

#include "pbd/i18n.h"

using namespace ARDOUR;
using std::string;

namespace ArtesaRemoteGUI {

namespace {

string
lower (string s)
{
	std::transform (s.begin (), s.end (), s.begin (), [] (unsigned char c) { return (char)tolower (c); });
	return s;
}

string
strip_mnemonic (string s)
{
	s.erase (std::remove (s.begin (), s.end (), '_'), s.end ());
	return s;
}

/* ------------------------------------------------------------------ actions */

bool
actions_list (pt::ptree const& a, std::ostringstream& out, string&)
{
	std::vector<string>                       paths, labels, tips, keys;
	std::vector<Glib::RefPtr<Gtk::Action> > acts;
	ActionManager::get_all_actions (paths, labels, tips, keys, acts);

	string const filter = lower (get_str (a, "filter").value_or (""));
	string const group  = get_str (a, "group").value_or ("");
	size_t const offset = (size_t)std::max (0.0, get_num (a, "offset").value_or (0));
	size_t const limit  = (size_t)std::max (1.0, get_num (a, "limit").value_or (300));

	std::vector<size_t> hit;
	for (size_t i = 0; i < paths.size (); ++i) {
		if (!group.empty () && paths[i].compare (0, group.size () + 1, group + "/") != 0) {
			continue;
		}
		if (!filter.empty () && lower (paths[i]).find (filter) == string::npos && lower (strip_mnemonic (labels[i])).find (filter) == string::npos
		    && lower (tips[i]).find (filter) == string::npos) {
			continue;
		}
		hit.push_back (i);
	}
	std::sort (hit.begin (), hit.end (), [&paths] (size_t x, size_t y) { return paths[x] < paths[y]; });

	out << "{\"total\":" << hit.size () << ",\"offset\":" << offset << ",\"actions\":[";
	bool first = true;
	for (size_t k = offset; k < hit.size () && k < offset + limit; ++k) {
		size_t const                    i  = hit[k];
		Glib::RefPtr<Gtk::ToggleAction> ta = Glib::RefPtr<Gtk::ToggleAction>::cast_dynamic (acts[i]);
		out << (first ? "" : ",") << "{\"path\":" << q (paths[i]) << ",\"label\":" << q (strip_mnemonic (labels[i]));
		if (!tips[i].empty ()) {
			out << ",\"tooltip\":" << q (tips[i]);
		}
		out << ",\"sensitive\":" << b (acts[i]->get_sensitive ());
		if (ta) {
			out << ",\"toggle\":true,\"active\":" << b (ta->get_active ());
		}
		out << "}";
		first = false;
	}
	out << "]}";
	return true;
}

bool
actions_execute (pt::ptree const& a, std::ostringstream& out, string& err)
{
	std::optional<string> path = get_str (a, "path");
	if (!path || path->empty ()) {
		err = "Missing 'path' (see actions/list)";
		return false;
	}
	Glib::RefPtr<Gtk::Action> act = ActionManager::get_action (*path, false);
	if (!act) {
		err = "No such action: " + *path;
		return false;
	}
	if (!act->get_sensitive ()) {
		err = "The action is not available now (insensitive): " + *path;
		return false;
	}
	Glib::RefPtr<Gtk::ToggleAction> ta     = Glib::RefPtr<Gtk::ToggleAction>::cast_dynamic (act);
	std::optional<bool>             active = get_bool (a, "active");
	if (ta && active) {
		if (ta->get_active () != *active) {
			ta->set_active (*active);
		}
	} else if (*path == "Common/Quit" || *path == "Main/Close") {
		/* these stop the server, which waits for this answer: answer first */
		Glib::signal_timeout ().connect_once ([act] () { act->activate (); }, 200);
	} else {
		act->activate ();
	}
	out << "{\"path\":" << q (*path) << ",\"executed\":true";
	if (ta) {
		out << ",\"active\":" << b (ta->get_active ());
	}
	out << "}";
	return true;
}

/* ----------------------------------------------------------------- controls */

struct Ctl {
	std::shared_ptr<AutomationControl> ac;
	string                             owner;
	string                             owner_type;
	int                                plugin_index;
};

void
collect_controls (std::shared_ptr<Stripable> const& s, std::vector<Ctl>& out, bool plugins)
{
	std::set<PBD::ID> seen;
	auto              add_set = [&] (Automatable* a, string const& owner, string const& type, int pi) {
		if (!a) {
			return;
		}
		for (auto const& c : a->controls ()) {
			std::shared_ptr<AutomationControl> ac = std::dynamic_pointer_cast<AutomationControl> (c.second);
			if (!ac || seen.count (ac->id ())) {
				continue;
			}
			seen.insert (ac->id ());
			out.push_back (Ctl { ac, owner, type, pi });
		}
	};

	add_set (s.get (), s->name (), "strip", -1);

	std::shared_ptr<Route> r = std::dynamic_pointer_cast<Route> (s);
	if (!r) {
		return;
	}
	if (r->pannable ()) {
		add_set (r->pannable ().get (), _("Panner"), "panner", -1);
	}
	std::vector<std::shared_ptr<Processor> > procs;
	r->foreach_processor ([&procs] (std::weak_ptr<Processor> w) {
		if (std::shared_ptr<Processor> p = w.lock ()) {
			procs.push_back (p);
		}
	});
	for (auto const& p : procs) {
		if (std::dynamic_pointer_cast<PluginInsert> (p)) {
			if (!plugins) {
				continue;
			}
			int pi = -1;
			for (uint32_t n = 0;; ++n) {
				std::shared_ptr<Processor> q = r->nth_plugin (n);
				if (!q) {
					break;
				}
				if (q == p) {
					pi = (int)n;
					break;
				}
			}
			add_set (p.get (), p->display_name (), "plugin", pi);
		} else {
			add_set (p.get (), p->display_name (), "processor", -1);
		}
	}
}

string
auto_state_name (AutoState s)
{
	switch (s) {
		case Off:   return "manual";
		case Write: return "write";
		case Touch: return "touch";
		case Play:  return "play";
		case Latch: return "latch";
	}
	return "manual";
}

bool
parse_auto_state (string const& s, AutoState& st)
{
	string const l = lower (s);
	if (l == "off" || l == "manual") { st = Off; return true; }
	if (l == "play" || l == "read")  { st = Play; return true; }
	if (l == "write")                { st = Write; return true; }
	if (l == "touch")                { st = Touch; return true; }
	if (l == "latch")                { st = Latch; return true; }
	return false;
}

bool
is_gain_like (std::shared_ptr<AutomationControl> const& ac)
{
	switch (ac->desc ().type) {
		case GainAutomation:
		case TrimAutomation:
		case BusSendLevel:
		case InsertReturnLevel:
		case MainOutVolume:
		case SurroundSendLevel:
			return true;
		default:
			return false;
	}
}

void
control_json (std::ostringstream& out, Ctl const& c, std::shared_ptr<Stripable> const& s)
{
	std::shared_ptr<AutomationControl> const& ac = c.ac;
	ParameterDescriptor const&                d  = ac->desc ();
	double const                              v  = ac->get_value ();
	out << "{\"id\":" << q (ac->id ().to_s ()) << ",\"name\":" << q (ac->name ());
	if (s) {
		out << ",\"stripId\":" << q (s->id ().to_s ()) << ",\"strip\":" << q (s->name ());
	}
	out << ",\"owner\":" << q (c.owner) << ",\"ownerType\":" << q (c.owner_type);
	if (c.plugin_index >= 0) {
		out << ",\"pluginIndex\":" << c.plugin_index;
	}
	out << ",\"parameter\":" << q (EventTypeMap::instance ().to_symbol (ac->parameter ()))
	    << ",\"value\":" << num (v)
	    << ",\"interface\":" << num (ac->internal_to_interface (v))
	    << ",\"display\":" << q (ac->get_user_string ())
	    << ",\"lower\":" << num (d.lower) << ",\"upper\":" << num (d.upper) << ",\"normal\":" << num (d.normal);
	if (is_gain_like (ac)) {
		out << ",\"db\":" << num (accurate_coefficient_to_dB (v));
	}
	if (d.toggled) {
		out << ",\"toggled\":true";
	}
	if (d.integer_step) {
		out << ",\"integer\":true";
	}
	if (d.enumeration) {
		out << ",\"enumeration\":true";
	}
	if (d.logarithmic) {
		out << ",\"logarithmic\":true";
	}
	if (d.scale_points && !d.scale_points->empty ()) {
		out << ",\"scalePoints\":[";
		bool first = true;
		for (auto const& sp : *d.scale_points) {
			out << (first ? "" : ",") << "{\"label\":" << q (sp.first) << ",\"value\":" << num (sp.second) << "}";
			first = false;
		}
		out << "]";
	}
	if (ac->alist ()) {
		out << ",\"automationState\":" << q (auto_state_name (ac->automation_state ()))
		    << ",\"automationPoints\":" << ac->alist ()->size ();
	}
	out << "}";
}

bool
controls_list (pt::ptree const& a, std::ostringstream& out, string& err)
{
	Session* s = session ();
	if (!s) {
		err = "No session loaded";
		return false;
	}
	std::optional<string> sid     = get_str (a, "stripId");
	string const          filter  = lower (get_str (a, "filter").value_or (""));
	string const          otype   = lower (get_str (a, "ownerType").value_or (""));
	bool const            plugins = get_bool (a, "includePlugins").value_or (true);
	std::optional<double> pidx    = get_num (a, "pluginIndex");
	size_t const          limit   = (size_t)std::max (1.0, get_num (a, "limit").value_or (500));

	StripableList strips;
	if (sid) {
		std::shared_ptr<Stripable> st = stripable_by_id (*sid);
		if (!st) {
			err = "No track, bus or VCA with that id";
			return false;
		}
		strips.push_back (st);
	} else {
		s->get_stripables (strips);
	}

	size_t total = 0, shown = 0;
	out << "{\"controls\":[";
	for (auto const& st : strips) {
		std::vector<Ctl> ctls;
		collect_controls (st, ctls, plugins);
		for (auto const& c : ctls) {
			if (!otype.empty () && c.owner_type != otype) {
				continue;
			}
			if (pidx && c.plugin_index != (int)*pidx) {
				continue;
			}
			if (!filter.empty () && lower (c.ac->name ()).find (filter) == string::npos && lower (c.owner).find (filter) == string::npos) {
				continue;
			}
			++total;
			if (shown < limit) {
				out << (shown ? "," : "");
				control_json (out, c, st);
				++shown;
			}
		}
	}
	out << "],\"total\":" << total << ",\"shown\":" << shown << "}";
	return true;
}

/* the stripable that owns a control, and its entry (for owner names) */
bool
find_control (string const& id, Ctl& ctl, std::shared_ptr<Stripable>& owner, string& err)
{
	std::shared_ptr<AutomationControl> ac = control_by_id (id);
	if (!ac) {
		err = "No control with that id (see controls/list)";
		return false;
	}
	ctl = Ctl { ac, "", "", -1 };
	if (Session* s = session ()) {
		StripableList strips;
		s->get_stripables (strips);
		for (auto const& st : strips) {
			std::vector<Ctl> ctls;
			collect_controls (st, ctls, true);
			for (auto const& c : ctls) {
				if (c.ac == ac) {
					ctl   = c;
					owner = st;
					return true;
				}
			}
		}
	}
	return true;
}

bool
controls_get (pt::ptree const& a, std::ostringstream& out, string& err)
{
	Ctl                        c;
	std::shared_ptr<Stripable> st;
	if (!find_control (get_str (a, "id").value_or (""), c, st, err)) {
		return false;
	}
	control_json (out, c, st);
	return true;
}

bool
controls_set (pt::ptree const& a, std::ostringstream& out, string& err)
{
	Ctl                        c;
	std::shared_ptr<Stripable> st;
	if (!find_control (get_str (a, "id").value_or (""), c, st, err)) {
		return false;
	}
	std::shared_ptr<AutomationControl> const& ac = c.ac;
	ParameterDescriptor const&                d  = ac->desc ();

	double v;
	if (std::optional<double> x = get_num (a, "value")) {
		v = *x;
	} else if (std::optional<double> x = get_num (a, "interface")) {
		v = ac->interface_to_internal (std::min (1.0, std::max (0.0, *x)));
	} else if (std::optional<double> x = get_num (a, "db")) {
		if (!is_gain_like (ac)) {
			err = "'db' only applies to gain, trim and send levels";
			return false;
		}
		v = *x <= -200 ? 0 : dB_to_coefficient (*x);
	} else if (std::optional<string> x = get_str (a, "label")) {
		if (!d.scale_points) {
			err = "This control has no named values";
			return false;
		}
		auto i = d.scale_points->find (*x);
		if (i == d.scale_points->end ()) {
			err = "No named value '" + *x + "'";
			return false;
		}
		v = i->second;
	} else if (std::optional<bool> x = get_bool (a, "on")) {
		v = *x ? d.upper : d.lower;
	} else {
		err = "Give one of: value, interface (0..1), db, label, on";
		return false;
	}
	v = std::min<double> (d.upper, std::max<double> (d.lower, v));
	bool const group = get_bool (a, "useGroup").value_or (false);
	ac->set_value (v, group ? PBD::Controllable::UseGroup : PBD::Controllable::NoGroup);
	control_json (out, c, st);
	return true;
}

/* --------------------------------------------------------------- automation */

std::shared_ptr<AutomationList>
alist_for (pt::ptree const& a, std::shared_ptr<AutomationControl>& ac, string& err)
{
	ac = control_by_id (get_str (a, "id").value_or (""));
	if (!ac) {
		err = "No control with that id (see controls/list)";
		return std::shared_ptr<AutomationList> ();
	}
	std::shared_ptr<AutomationList> al = ac->alist ();
	if (!al) {
		err = "This control cannot be automated";
	}
	return al;
}

void
undoable (Session* s, std::shared_ptr<AutomationList> const& al, XMLNode& before, string const& what)
{
	s->begin_reversible_command (what);
	s->add_command (new MementoCommand<AutomationList> (*al.get (), &before, &al->get_state ()));
	s->commit_reversible_command ();
}

bool
automation_get (pt::ptree const& a, std::ostringstream& out, string& err)
{
	std::shared_ptr<AutomationControl> ac;
	std::shared_ptr<AutomationList>    al = alist_for (a, ac, err);
	if (!al) {
		return false;
	}
	std::optional<int64_t> start = get_time (a, "start");
	std::optional<int64_t> end   = get_time (a, "end");
	size_t const           maxp  = (size_t)std::max (1.0, get_num (a, "maxPoints").value_or (2000));
	double const           sr    = session () ? session ()->nominal_sample_rate () : 48000;

	out << "{\"id\":" << q (ac->id ().to_s ()) << ",\"name\":" << q (ac->name ())
	    << ",\"automationState\":" << q (auto_state_name (ac->automation_state ())) << ",\"points\":[";
	size_t n = 0, total = 0;
	for (auto const& ev : al->events ()) {
		int64_t const t = ev->when.samples ();
		if ((start && t < *start) || (end && t > *end)) {
			continue;
		}
		++total;
		if (n < maxp) {
			out << (n ? "," : "") << "{\"sample\":" << t << ",\"seconds\":" << num (t / sr) << ",\"value\":" << num (ev->value)
			    << ",\"interface\":" << num (ac->internal_to_interface (ev->value)) << "}";
			++n;
		}
	}
	out << "],\"total\":" << total << "}";
	return true;
}

bool
automation_set_state (pt::ptree const& a, std::ostringstream& out, string& err)
{
	std::shared_ptr<AutomationControl> ac;
	std::shared_ptr<AutomationList>    al = alist_for (a, ac, err);
	if (!al) {
		return false;
	}
	AutoState st;
	if (!parse_auto_state (get_str (a, "state").value_or (""), st)) {
		err = "state must be one of: manual, play, write, touch, latch";
		return false;
	}
	ac->set_automation_state (st);
	out << "{\"id\":" << q (ac->id ().to_s ()) << ",\"automationState\":" << q (auto_state_name (ac->automation_state ())) << "}";
	return true;
}

bool
automation_add (pt::ptree const& a, std::ostringstream& out, string& err)
{
	Session* s = session ();
	if (!s) {
		err = "No session loaded";
		return false;
	}
	std::shared_ptr<AutomationControl> ac;
	std::shared_ptr<AutomationList>    al = alist_for (a, ac, err);
	if (!al) {
		return false;
	}
	boost::optional<pt::ptree const&> pts = a.get_child_optional ("points");
	if (!pts || pts->empty ()) {
		err = "Missing 'points': [{sample|seconds, value|interface|db}, ...]";
		return false;
	}
	ParameterDescriptor const& d = ac->desc ();

	std::vector<std::pair<int64_t, double> > add;
	for (auto const& p : *pts) {
		std::optional<int64_t> t = get_time (p.second, "");
		if (!t || *t < 0) {
			err = "Each point needs 'sample' or 'seconds' (>= 0)";
			return false;
		}
		double v;
		if (std::optional<double> x = get_num (p.second, "value")) {
			v = *x;
		} else if (std::optional<double> x = get_num (p.second, "interface")) {
			v = ac->interface_to_internal (std::min (1.0, std::max (0.0, *x)));
		} else if (std::optional<double> x = get_num (p.second, "db")) {
			v = *x <= -200 ? 0 : dB_to_coefficient (*x);
		} else {
			err = "Each point needs 'value', 'interface' or 'db'";
			return false;
		}
		add.push_back (std::make_pair (*t, std::min<double> (d.upper, std::max<double> (d.lower, v))));
	}
	std::sort (add.begin (), add.end ());

	XMLNode& before = al->get_state ();
	al->freeze ();
	if (get_bool (a, "replaceRange").value_or (false) && !add.empty ()) {
		al->clear (Temporal::timepos_t (add.front ().first), Temporal::timepos_t (add.back ().first));
	}
	for (auto const& p : add) {
		al->add (Temporal::timepos_t (p.first), p.second, false, true);
	}
	al->thaw ();
	undoable (s, al, before, _("add automation"));

	if (ac->automation_state () == Off && get_bool (a, "play").value_or (true)) {
		ac->set_automation_state (Play);
	}
	out << "{\"id\":" << q (ac->id ().to_s ()) << ",\"added\":" << add.size () << ",\"points\":" << al->size ()
	    << ",\"automationState\":" << q (auto_state_name (ac->automation_state ())) << "}";
	return true;
}

bool
automation_clear (pt::ptree const& a, std::ostringstream& out, string& err)
{
	Session* s = session ();
	if (!s) {
		err = "No session loaded";
		return false;
	}
	std::shared_ptr<AutomationControl> ac;
	std::shared_ptr<AutomationList>    al = alist_for (a, ac, err);
	if (!al) {
		return false;
	}
	std::optional<int64_t> start = get_time (a, "start");
	std::optional<int64_t> end   = get_time (a, "end");
	XMLNode&               before = al->get_state ();
	if (start || end) {
		al->clear (Temporal::timepos_t (start.value_or (0)), Temporal::timepos_t (end.value_or (INT64_MAX / 4)));
	} else {
		al->clear ();
	}
	undoable (s, al, before, _("clear automation"));
	out << "{\"id\":" << q (ac->id ().to_s ()) << ",\"points\":" << al->size () << "}";
	return true;
}

/* ---------------------------------------------------------------------- Lua */

LuaState*   lua_interp  = 0;
Session*    lua_session = 0;
string      lua_output;

void
lua_print (string s)
{
	lua_output += s + "\n";
}

void
lua_setup ()
{
	delete lua_interp;
	lua_interp = new LuaState (true, UIConfiguration::instance ().get_sandbox_all_lua_scripts ());
	lua_interp->Print.connect (&lua_print);
	lua_State* L = lua_interp->getState ();
	LuaInstance::register_classes (L, UIConfiguration::instance ().get_sandbox_all_lua_scripts ());
	luabridge::push<PublicEditor*> (L, &PublicEditor::instance ());
	lua_setglobal (L, "Editor");
	lua_session = session ();
	if (lua_session) {
		LuaBindings::set_session (L, lua_session);
	}
}

bool
lua_execute (pt::ptree const& a, std::ostringstream& out, string& err)
{
	std::optional<string> code = get_str (a, "code");
	if (!code || code->empty ()) {
		err = "Missing 'code'";
		return false;
	}
	if (!lua_interp || lua_session != session () || get_bool (a, "reset").value_or (false)) {
		lua_setup ();
	}
	lua_State* L = lua_interp->getState ();
	lua_output.clear ();

	int const top = lua_gettop (L);
	bool      ok  = false;
	string    error;
	if (luaL_loadbuffer (L, code->c_str (), code->size (), "=mcp") != 0) {
		error = lua_tostring (L, -1) ? lua_tostring (L, -1) : "syntax error";
	} else if (lua_pcall (L, 0, LUA_MULTRET, 0) != 0) {
		error = lua_tostring (L, -1) ? lua_tostring (L, -1) : "runtime error";
	} else {
		ok = true;
	}
	std::vector<string> results;
	if (ok) {
		for (int i = top + 1; i <= lua_gettop (L); ++i) {
			size_t      len;
			char const* s = luaL_tolstring (L, i, &len);
			results.push_back (s ? string (s, len) : string ("nil"));
			lua_pop (L, 1);
		}
	}
	lua_settop (L, top);
	lua_interp->collect_garbage ();

	out << "{\"ok\":" << b (ok) << ",\"output\":" << q (lua_output) << ",\"results\":[";
	for (size_t i = 0; i < results.size (); ++i) {
		out << (i ? "," : "") << q (results[i]);
	}
	out << "]";
	if (!ok) {
		out << ",\"error\":" << q (error);
	}
	out << "}";
	return true; /* a Lua error is a result, not a failure of the tool */
}

} // namespace

void
register_core_tools ()
{
	add ("actions/list", "List actions",
	     "List Artesa's GUI actions: everything in the menus and in the key-binding editor (more than a thousand). "
	     "Filter by text or by group (the part before '/': Main, Editor, Common, Transport, Region, MIDI, Mixer...). "
	     "Toggle actions report whether they are active.",
	     "{\"type\":\"object\",\"properties\":{"
	     "\"filter\":{\"type\":\"string\",\"description\":\"text to find in path, label or tooltip\"},"
	     "\"group\":{\"type\":\"string\",\"description\":\"action group, e.g. Editor\"},"
	     "\"offset\":{\"type\":\"integer\",\"minimum\":0},"
	     "\"limit\":{\"type\":\"integer\",\"minimum\":1}},\"additionalProperties\":false}",
	     &actions_list);

	add ("actions/execute", "Execute action",
	     "Run a GUI action by path (from actions/list), as if chosen in a menu. It works on the current editor "
	     "selection where the action does. For toggle actions, 'active' sets the state instead of toggling. "
	     "Actions that open a dialog show it on screen and wait for the user.",
	     "{\"type\":\"object\",\"properties\":{"
	     "\"path\":{\"type\":\"string\",\"description\":\"e.g. Editor/split-region, Common/toggle-editor-and-mixer\"},"
	     "\"active\":{\"type\":\"boolean\"}},\"required\":[\"path\"],\"additionalProperties\":false}",
	     &actions_execute, 120);

	add ("controls/list", "List parameters",
	     "List automatable parameters with their current values: track/bus/VCA gain, trim, mute, solo, phase, "
	     "pan and width, send levels, and every plugin parameter (LV2, VST, VST3, LADSPA, Lua and JSFX sliders). "
	     "Each has an id for controls/get, controls/set and automation/*. 'interface' is the 0..1 fader position.",
	     "{\"type\":\"object\",\"properties\":{"
	     "\"stripId\":{\"type\":\"string\",\"description\":\"route or VCA id (tracks/list); all when omitted\"},"
	     "\"ownerType\":{\"type\":\"string\",\"enum\":[\"strip\",\"panner\",\"plugin\",\"processor\"]},"
	     "\"pluginIndex\":{\"type\":\"integer\",\"minimum\":0},"
	     "\"includePlugins\":{\"type\":\"boolean\"},"
	     "\"filter\":{\"type\":\"string\",\"description\":\"text in the parameter or owner name\"},"
	     "\"limit\":{\"type\":\"integer\",\"minimum\":1}},\"additionalProperties\":false}",
	     &controls_list);

	add ("controls/get", "Get parameter",
	     "Read one parameter by id: value, fader position, display text, range, named values, automation state.",
	     "{\"type\":\"object\",\"properties\":{\"id\":{\"type\":\"string\"}},\"required\":[\"id\"],\"additionalProperties\":false}",
	     &controls_get);

	add ("controls/set", "Set parameter",
	     "Set one parameter by id. Give exactly one of: 'value' (native units, e.g. Hz, ms, gain factor), "
	     "'interface' (0..1 fader position), 'db' (gain, trim and send levels), 'label' (a named value), "
	     "'on' (switches). 'useGroup' applies it through the route group.",
	     "{\"type\":\"object\",\"properties\":{\"id\":{\"type\":\"string\"},"
	     "\"value\":{\"type\":\"number\"},\"interface\":{\"type\":\"number\",\"minimum\":0,\"maximum\":1},"
	     "\"db\":{\"type\":\"number\"},\"label\":{\"type\":\"string\"},\"on\":{\"type\":\"boolean\"},"
	     "\"useGroup\":{\"type\":\"boolean\"}},\"required\":[\"id\"],\"additionalProperties\":false}",
	     &controls_set);

	add ("automation/get", "Get automation",
	     "Read the automation points of a parameter (id from controls/list), optionally in a time range.",
	     "{\"type\":\"object\",\"properties\":{\"id\":{\"type\":\"string\"},"
	     "\"startSample\":{\"type\":\"integer\"},\"startSeconds\":{\"type\":\"number\"},"
	     "\"endSample\":{\"type\":\"integer\"},\"endSeconds\":{\"type\":\"number\"},"
	     "\"maxPoints\":{\"type\":\"integer\",\"minimum\":1}},\"required\":[\"id\"],\"additionalProperties\":false}",
	     &automation_get);

	add ("automation/set_state", "Set automation mode",
	     "Set a parameter's automation mode: manual (off), play, write, touch or latch.",
	     "{\"type\":\"object\",\"properties\":{\"id\":{\"type\":\"string\"},"
	     "\"state\":{\"type\":\"string\",\"enum\":[\"manual\",\"play\",\"write\",\"touch\",\"latch\"]}},"
	     "\"required\":[\"id\",\"state\"],\"additionalProperties\":false}",
	     &automation_set_state);

	add ("automation/add_points", "Add automation points",
	     "Add automation points to a parameter (undoable). Each point has a time ('sample' or 'seconds') and a "
	     "value ('value' native, 'interface' 0..1, or 'db' for gains). 'replaceRange' first removes the points "
	     "between the first and last new point. The mode switches to play if it was manual (unless play=false).",
	     "{\"type\":\"object\",\"properties\":{\"id\":{\"type\":\"string\"},"
	     "\"points\":{\"type\":\"array\",\"items\":{\"type\":\"object\",\"properties\":{"
	     "\"sample\":{\"type\":\"integer\"},\"seconds\":{\"type\":\"number\"},"
	     "\"value\":{\"type\":\"number\"},\"interface\":{\"type\":\"number\"},\"db\":{\"type\":\"number\"}}}},"
	     "\"replaceRange\":{\"type\":\"boolean\"},\"play\":{\"type\":\"boolean\"}},"
	     "\"required\":[\"id\",\"points\"],\"additionalProperties\":false}",
	     &automation_add);

	add ("automation/clear", "Clear automation",
	     "Remove a parameter's automation points, all or within a time range (undoable).",
	     "{\"type\":\"object\",\"properties\":{\"id\":{\"type\":\"string\"},"
	     "\"startSample\":{\"type\":\"integer\"},\"startSeconds\":{\"type\":\"number\"},"
	     "\"endSample\":{\"type\":\"integer\"},\"endSeconds\":{\"type\":\"number\"}},"
	     "\"required\":[\"id\"],\"additionalProperties\":false}",
	     &automation_clear);

	add ("lua/execute", "Run Lua",
	     "Run Lua code in Artesa with the same bindings as Window > Scripting: 'Session' (ARDOUR.Session), "
	     "'Editor', 'ARDOUR', 'ArdourUI', 'Temporal' and the rest of Ardour's Lua API. Reaches everything that "
	     "has no tool of its own. print() output and the returned values come back. Variables persist between "
	     "calls (reset=true starts afresh). It runs on the GUI thread: keep it short.",
	     "{\"type\":\"object\",\"properties\":{\"code\":{\"type\":\"string\"},\"reset\":{\"type\":\"boolean\"}},"
	     "\"required\":[\"code\"],\"additionalProperties\":false}",
	     &lua_execute, 120);
}

} // namespace ArtesaRemoteGUI
