/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#include <cmath>
#include <cstdio>

#include <ytkmm/menu.h>
#include <ytkmm/checkmenuitem.h>
#include <ytkmm/menu_elems.h>
#include <ytkmm/radiomenuitem.h>

#include "pbd/compose.h"

#include "ardour/artesa_link.h"
#include "ardour/session.h"

#include "widgets/tooltips.h"

#include "ardour_ui.h"
#include "artesa_link_ui.h"
#include "artesa_remote.h"
#include "gui_thread.h"

#include "pbd/i18n.h"

using namespace ARDOUR;
using std::string;

ArtesaLinkButton::ArtesaLinkButton ()
	: ArdourButton (_("Link"))
	, _count (0)
{
	set_name ("transport active option button");
	set_sizing_text (_("Link 00"));
	signal_button_press_event ().connect (sigc::mem_fun (*this, &ArtesaLinkButton::pressed), false);
	ArtesaLink::instance ().Changed.connect (_connections, invalidator (*this), [this] () { update (); }, gui_context ());
	Glib::signal_timeout ().connect (sigc::mem_fun (*this, &ArtesaLinkButton::update), 200);
	update ();
}

void
ArtesaLinkButton::set_session (Session* s)
{
	static bool ticking = false;
	ArtesaLink::instance ().set_session (s);
	if (!ticking) {
		ticking = true;
		Glib::signal_timeout ().connect ([] () { ArtesaLink::instance ().poll (); return true; }, 20);
	}
}

void
ArtesaLinkButton::toggle ()
{
	ArtesaLink& l = ArtesaLink::instance ();
	l.set_enabled (!l.enabled ());
}

bool
ArtesaLinkButton::pressed (GdkEventButton* ev)
{
	if (!ArtesaLink::instance ().session ()) {
		return true;
	}
	if (ev->button == 1 && ev->type == GDK_BUTTON_PRESS) {
		toggle ();
	} else if (ev->button == 3) {
		popup (ev);
	}
	return true;
}

bool
ArtesaLinkButton::update ()
{
	ArtesaLink&              l = ArtesaLink::instance ();
	ArtesaLink::Status const s = l.status ();

	++_count;
	string tip = _("Ableton Link: share tempo and beat with other programs and devices of the network. Right-click for options.");

	if (!l.enabled ()) {
		set_text (_("Link"));
		set_active_state (Gtkmm2ext::Off);
	} else {
		set_text (s.peers > 0 ? string_compose (_("Link %1"), s.peers) : string (_("Link")));
		/* blink while the transport waits for the others */
		bool const lit = s.waiting ? (_count & 1) : true;
		set_active_state (s.paused ? Gtkmm2ext::ImplicitActive : (lit ? Gtkmm2ext::ExplicitActive : Gtkmm2ext::Off));

		char bpm[32];
		snprintf (bpm, sizeof (bpm), "%.2f", s.tempo);
		tip += "\n\n";
		if (s.paused) {
			tip += _("Paused: the session follows an external clock.");
		} else {
			tip += s.peers == 1 ? string (_("1 other")) : string_compose (_("%1 others"), s.peers);
			tip += string_compose (_(", %1 BPM"), bpm);
			if (s.leading) {
				tip += "\n";
				tip += _("This session has tempo changes: it sets the tempo, and does not follow the others.");
			}
			if (s.waiting) {
				tip += "\n";
				tip += _("Waiting for the start of the bar.");
			}
		}
	}
	if (tip != _tip) {
		_tip = tip;
		ArdourWidgets::set_tooltip (*this, tip);
	}
	return true;
}

void
ArtesaLinkButton::popup (GdkEventButton* ev)
{
	using namespace Gtk;
	using namespace Gtk::Menu_Helpers;

	ArtesaLink& l    = ArtesaLink::instance ();
	Gtk::Menu*   menu = ARDOUR_UI::instance ()->shared_popup_menu ();
	MenuList& items = menu->items ();

	items.push_back (CheckMenuElem (_("Ableton Link")));
	CheckMenuItem* on = static_cast<CheckMenuItem*> (&items.back ());
	on->set_active (l.enabled ());
	on->signal_toggled ().connect ([] () { toggle (); });

	items.push_back (CheckMenuElem (_("Start and Stop with the Others")));
	CheckMenuItem* ss = static_cast<CheckMenuItem*> (&items.back ());
	ss->set_active (l.start_stop_sync ());
	ss->signal_toggled ().connect ([] () { ArtesaLink::instance ().set_start_stop_sync (!ArtesaLink::instance ().start_stop_sync ()); });

	items.push_back (SeparatorElem ());

	RadioMenuItem::Group group;
	struct {
		ArtesaLink::Align a;
		char const*       name;
	} const choices[] = {
		{ ArtesaLink::AlignBeat, N_("Start on the Beat") },
		{ ArtesaLink::AlignBar, N_("Start on the Bar") },
		{ ArtesaLink::Align2Bars, N_("Start Every 2 Bars") },
		{ ArtesaLink::Align4Bars, N_("Start Every 4 Bars") },
	};
	for (auto const& c : choices) {
		items.push_back (RadioMenuElem (group, _(c.name)));
		RadioMenuItem* i = static_cast<RadioMenuItem*> (&items.back ());
		i->set_active (l.align () == c.a);
		ArtesaLink::Align const a = c.a;
		i->signal_toggled ().connect ([i, a] () {
			if (i->get_active ()) {
				ArtesaLink::instance ().set_align (a);
			}
		});
	}

	menu->popup (ev->button, ev->time);
}

/* ---- MCP --------------------------------------------------------------- */

namespace ArtesaRemoteGUI {

static void
link_json (std::ostringstream& out)
{
	ArtesaLink&              l = ArtesaLink::instance ();
	ArtesaLink::Status const s = l.status ();
	char const*              a = l.align () == ArtesaLink::AlignBeat ? "beat" : l.align () == ArtesaLink::AlignBar ? "bar" : l.align () == ArtesaLink::Align2Bars ? "2bars" : "4bars";

	out << "{\"enabled\":" << b (l.enabled ()) << ",\"startStopSync\":" << b (l.start_stop_sync ()) << ",\"align\":" << q (a);
	if (l.enabled ()) {
		out << ",\"peers\":" << s.peers << ",\"tempo\":" << num (s.tempo) << ",\"othersPlaying\":" << (l.start_stop_sync () ? b (s.playing) : string ("null"))
		    << ",\"paused\":" << b (s.paused) << ",\"sessionLeads\":" << b (s.leading) << ",\"waitingToStart\":" << b (s.waiting)
		    << ",\"inTime\":" << b (s.locked) << ",\"errorMs\":" << num (s.error_ms);
	}
	out << "}";
}

void
register_link_tools ()
{
	add ("link/status", "Ableton Link: status",
	     "Ableton Link: whether it is on, how many other programs or devices there are, the shared tempo, and how well the session keeps "
	     "time with them (errorMs: positive when the session is late; only while rolling). paused: the session follows an external clock. "
	     "sessionLeads: the session has tempo changes of its own, so it sets the shared tempo and does not follow it.",
	     "{\"type\":\"object\",\"properties\":{},\"additionalProperties\":false}",
	     [] (pt::ptree const&, std::ostringstream& out, string&) {
		     link_json (out);
		     return true;
	     });
	add ("link/set", "Ableton Link: options",
	     "Turn Ableton Link on or off and set its options, which are saved with the session. When others are already in the network, turning it "
	     "on changes the session's tempo to theirs. startStopSync: start and stop together. align: with others present, playback waits for the "
	     "shared beat, bar, or group of 2 or 4 bars. tempo: change the tempo (BPM, quarter notes) for everybody.",
	     "{\"type\":\"object\",\"properties\":{\"enabled\":{\"type\":\"boolean\"},\"startStopSync\":{\"type\":\"boolean\"},"
	     "\"align\":{\"type\":\"string\",\"enum\":[\"beat\",\"bar\",\"2bars\",\"4bars\"]},\"tempo\":{\"type\":\"number\",\"minimum\":20,\"maximum\":999}},"
	     "\"additionalProperties\":false}",
	     [] (pt::ptree const& a, std::ostringstream& out, string& err) {
		     ArtesaLink& l = ArtesaLink::instance ();
		     if (!l.session ()) {
			     err = "No session loaded";
			     return false;
		     }
		     if (auto v = get_str (a, "align")) {
			     if (*v == "beat") {
				     l.set_align (ArtesaLink::AlignBeat);
			     } else if (*v == "bar") {
				     l.set_align (ArtesaLink::AlignBar);
			     } else if (*v == "2bars") {
				     l.set_align (ArtesaLink::Align2Bars);
			     } else if (*v == "4bars") {
				     l.set_align (ArtesaLink::Align4Bars);
			     } else {
				     err = "align: beat, bar, 2bars or 4bars";
				     return false;
			     }
		     }
		     if (auto v = get_bool (a, "startStopSync")) {
			     l.set_start_stop_sync (*v);
		     }
		     if (auto v = get_bool (a, "enabled")) {
			     l.set_enabled (*v);
		     }
		     if (auto v = get_num (a, "tempo")) {
			     if (!l.set_tempo (*v)) {
				     err = "The tempo cannot be changed: Link is off or paused, the session has tempo changes of its own, or the value is not between 20 and 999";
				     return false;
			     }
		     }
		     link_json (out);
		     return true;
	     });
}

} // namespace ArtesaRemoteGUI
