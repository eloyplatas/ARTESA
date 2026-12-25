/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#include <algorithm>
#include <cstdio>

#include <ytkmm/menu.h>

#include "pbd/compose.h"

#include "ardour/rc_configuration.h"
#include "ardour/route.h"
#include "ardour/selection.h"
#include "ardour/session.h"

#include "ardour_ui.h"
#include "artesa_fx_bypass_button.h"
#include "artesa_remote.h"
#include "gui_thread.h"
#include "timers.h"
#include "utils.h"
#include "widgets/tooltips.h"

#include "pbd/i18n.h"

using namespace ARDOUR;
using std::shared_ptr;
using std::string;

ArtesaFXBypassButton::ArtesaFXBypassButton ()
	: ArdourButton (_("FX"))
	, _session (0)
	, _armed (false)
{
	set_name ("mute button");
	signal_button_press_event ().connect (sigc::mem_fun (*this, &ArtesaFXBypassButton::pressed), false);
	/* measure from now, for the first press to act at once */
	signal_enter_notify_event ().connect ([this] (GdkEventCrossing*) { arm (true); update_text (); return false; }, false);
	signal_leave_notify_event ().connect ([this] (GdkEventCrossing*) { arm (false); return false; }, false);
}

ArtesaFXBypassButton::~ArtesaFXBypassButton ()
{
	_timer.disconnect ();
	arm (false);
}

void
ArtesaFXBypassButton::arm (bool yn)
{
	shared_ptr<Route> r = _route.lock ();
	if (yn == _armed || (yn && (!r || !r->has_fx ()))) {
		return;
	}
	_armed = yn;
	if (r) {
		r->arm_fx_bypass (yn);
	}
}

void
ArtesaFXBypassButton::set_route (shared_ptr<Route> r, Session* s)
{
	arm (false);
	_connections.drop_connections ();
	_timer.disconnect ();
	_route   = r;
	_session = s;
	if (r) {
		r->FXBypassChanged.connect (_connections, invalidator (*this), std::bind (&ArtesaFXBypassButton::update, this), gui_context ());
		Config->ParameterChanged.connect (_connections, invalidator (*this), [this] (string p) {
			if (p == "fx-bypass-matches-volume") {
				update_text ();
			}
		}, gui_context ());
	}
	update ();
}

void
ArtesaFXBypassButton::update ()
{
	shared_ptr<Route> r = _route.lock ();
	_timer.disconnect ();
	if (!r) {
		return;
	}
	bool const off = r->fx_bypassed ();
	set_sensitive (r->has_fx () || off);
	set_active_state (off ? Gtkmm2ext::ExplicitActive : Gtkmm2ext::Off);
	if (off) {
		_timer = Timers::second_connect (sigc::mem_fun (*this, &ArtesaFXBypassButton::update_text));
	}
	update_text ();
}

void
ArtesaFXBypassButton::update_text ()
{
	shared_ptr<Route> r = _route.lock ();
	if (!r) {
		return;
	}
	bool const  off   = r->fx_bypassed ();
	bool const  match = Config->get_fx_bypass_matches_volume ();
	float       db    = 0;
	bool const  known = r->fx_bypass_gain_db (db);
	char        g[32];
	snprintf (g, sizeof (g), "%+.1f", db);
	set_text (off ? _("FX off") : _("FX"));

	string tip;
	if (!r->has_fx ()) {
		tip = _("There are no plugins to bypass");
	} else {
		tip = off ? _("All plugins are bypassed. Click to hear them again.") : _("Click to hear it without its plugins.");
		if (match) {
			tip += "\n";
			tip += known ? string_compose (_("Volume matched: %1 dB on the sound without plugins."), g)
			             : _("The volume will be matched: play some of it to measure.");
		} else {
			tip += _("\nThe volume is not matched.");
		}
		tip += _("\nRight-click for options.");
	}
	ArdourWidgets::set_tooltip (*this, tip);
}

static void
set_all (Session* s, bool yn)
{
	shared_ptr<RouteList const> rl = s->get_routes ();
	for (auto const& r : *rl) {
		if (r->has_fx () || !yn) {
			r->set_fx_bypassed (yn);
		}
	}
}

static RouteList
selected_routes (Session* s)
{
	RouteList                 rl;
	CoreSelection::StripableAutomationControls sc;
	s->selection ().get_stripables (sc);
	for (auto const& x : sc) {
		shared_ptr<Route> r = std::dynamic_pointer_cast<Route> (x.stripable);
		if (r && r->has_fx () && std::find (rl.begin (), rl.end (), r) == rl.end ()) {
			rl.push_back (r);
		}
	}
	return rl;
}

void
ArtesaFXBypassButton::toggle_selected (Session* s)
{
	if (!s) {
		return;
	}
	RouteList rl = selected_routes (s);
	if (rl.empty ()) {
		return;
	}
	bool const yn = !rl.front ()->fx_bypassed ();
	for (auto const& r : rl) {
		r->set_fx_bypassed (yn);
	}
}

void
ArtesaFXBypassButton::menu (GdkEventButton* ev)
{
	using namespace Gtk::Menu_Helpers;
	Gtk::Menu* m     = ARDOUR_UI::instance ()->shared_popup_menu ();
	MenuList&  items = m->items ();
	items.push_back (CheckMenuElem (_("Match Volume")));
	Gtk::CheckMenuItem* c = static_cast<Gtk::CheckMenuItem*> (&items.back ());
	c->set_active (Config->get_fx_bypass_matches_volume ());
	c->signal_activate ().connect ([c] () { Config->set_fx_bypass_matches_volume (c->get_active ()); });
	items.push_back (SeparatorElem ());
	Session* s = _session;
	items.push_back (MenuElem (_("Bypass Plugins of All Tracks and Busses"), [s] () { set_all (s, true); }));
	items.push_back (MenuElem (_("Turn Them All On Again"), [s] () { set_all (s, false); }));
	m->popup (ev->button, ev->time);
}

bool
ArtesaFXBypassButton::pressed (GdkEventButton* ev)
{
	shared_ptr<Route> r = _route.lock ();
	if (!r || !_session || ev->type != GDK_BUTTON_PRESS) {
		return true;
	}
	if (ev->button == 3) {
		menu (ev);
		return true;
	}
	if (ev->button != 1) {
		return true;
	}
	bool const yn = !r->fx_bypassed ();
	RouteList  rl = selected_routes (_session);
	if (std::find (rl.begin (), rl.end (), r) == rl.end ()) {
		rl.assign (1, r); /* not one of the selected: only this */
	}
	for (auto const& x : rl) {
		x->set_fx_bypassed (yn);
	}
	return true;
}

/* --------------------------------------------------------------------- MCP */

namespace ArtesaRemoteGUI {

void
register_fx_bypass_tools ()
{
	add ("tracks/bypass_effects", "Bypass the plugins of tracks",
	     "Hear tracks or busses (routeIds; the master too) without their plugins, to compare. By default as loud as with them: the difference in loudness "
	     "(K-weighted) is measured while they play. bypass: true or false; without it, only the state. matchVolume applies to all tracks. Sends, inserts, faders and "
	     "instruments are not bypassed. It also affects exports and bounces. gainDb is what is added to the sound without plugins (null: not measured yet).",
	     "{\"type\":\"object\",\"properties\":{\"routeIds\":{\"type\":\"array\",\"items\":{\"type\":\"string\"}},\"bypass\":{\"type\":\"boolean\"},"
	     "\"matchVolume\":{\"type\":\"boolean\"}},\"required\":[\"routeIds\"],\"additionalProperties\":false}",
	     [] (pt::ptree const& a, std::ostringstream& out, string& err) {
		     RouteList rl;
		     for (auto const& id : get_str_array (a, "routeIds")) {
			     shared_ptr<Route> r = route_by_id (id);
			     if (!r) {
				     err = "No such track or bus: " + id;
				     return false;
			     }
			     rl.push_back (r);
		     }
		     if (auto m = get_bool (a, "matchVolume")) {
			     Config->set_fx_bypass_matches_volume (*m);
		     }
		     auto yn = get_bool (a, "bypass");
		     out << "{\"matchVolume\":" << b (Config->get_fx_bypass_matches_volume ()) << ",\"tracks\":[";
		     bool first = true;
		     for (auto const& r : rl) {
			     if (yn && (r->has_fx () || !*yn)) {
				     r->set_fx_bypassed (*yn);
			     }
			     float db;
			     out << (first ? "" : ",") << "{\"id\":" << q (r->id ().to_s ()) << ",\"name\":" << q (r->name ()) << ",\"hasPlugins\":" << b (r->has_fx ())
			         << ",\"bypassed\":" << b (r->fx_bypassed ()) << ",\"gainDb\":" << (r->fx_bypass_gain_db (db) ? num (db) : string ("null")) << "}";
			     first = false;
		     }
		     out << "]}";
		     return true;
	     });
}

} // namespace ArtesaRemoteGUI
