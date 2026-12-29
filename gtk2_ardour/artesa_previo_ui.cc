/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

#include <algorithm>
#include <cmath>
#include <cstdio>

#include <glibmm/main.h>

#include <ytkmm/alignment.h>
#include <ytkmm/separator.h>
#include <ytkmm/table.h>
#include <ytkmm/window.h>

#include "pbd/compose.h"

#include "ardour/automation_control.h"
#include "ardour/plug_insert_base.h"
#include "ardour/plugin_insert.h"

#include "gtkmm2ext/gui_thread.h"
#include "gtkmm2ext/utils.h"
#include "widgets/ardour_knob.h"
#include "widgets/tooltips.h"

#include "artesa_previo_ui.h"
#include "automation_controller.h"
#include "gui_thread.h"
#include "ui_config.h"

#include "pbd/i18n.h"

using namespace ARDOUR;
using namespace ArdourWidgets;
using std::string;

static float const meter_low  = -60;
static float const meter_high = 6;

ArtesaPrevioUI::ArtesaPrevioUI (std::shared_ptr<PlugInsertBase> pib, std::shared_ptr<ArtesaPrevioPlugin> previo)
	: PlugUIBase (pib)
	, _previo (previo)
	, _match_stale (false)
	, _scale (std::max (1.f, UIConfiguration::instance ().get_ui_scale ()))
{
	for (auto& v : _values) {
		v = 0;
	}
	for (int i = 0; i < 2; ++i) {
		_level[i][0] = _level[i][1] = _max[i] = -200;
	}

	set_border_width (0);
	set_spacing (0);

	_toolbar.set_spacing (6);
	_toolbar.set_border_width (6);
	add_common_widgets (&_toolbar);
	pack_start (_toolbar, false, false);

	Gtk::VBox* choices = manage (new Gtk::VBox);
	choices->set_spacing (8);
	for (Gtk::Widget* w : { choice (P::Type, _("Type")), choice (P::Engine, _("Engine")), choice (P::Pad, _("Pad")),
	                        choice (P::Oversampling, _("Oversampling")), choice (P::Filter, _("Filter")) }) {
		choices->pack_start (*w, false, false);
	}

	Gtk::HBox* knobs = manage (new Gtk::HBox (true));
	knobs->set_spacing (8);
	for (Gtk::Widget* w : { knob (P::Gain), knob (P::Output), knob (P::Mix) }) {
		knobs->pack_start (*w, true, true);
	}

	Gtk::HBox* toggles = manage (new Gtk::HBox (true));
	toggles->set_spacing (6);
	for (Gtk::Widget* w : { toggle (P::Comp, _("Gain Comp")), match_button (), toggle (P::Delta, _("Delta")), toggle (P::Invert, "Ø") }) {
		toggles->pack_start (*w, true, true);
	}

	Gtk::VBox* middle = manage (new Gtk::VBox);
	middle->set_spacing (14);
	middle->pack_start (*choices, false, false);
	middle->pack_start (*manage (new Gtk::HSeparator), false, false);
	middle->pack_start (*knobs, false, false);
	middle->pack_start (*toggles, false, false);

	Gtk::HBox* body = manage (new Gtk::HBox);
	body->set_spacing (14);
	body->set_border_width (12);
	body->pack_start (*meter (false), false, false);
	body->pack_start (*middle, true, true);
	body->pack_start (*meter (true), false, false);
	pack_start (*body, true, true);

	_status.set_alignment (0, .5);
	_status.set_padding (12, 6);
	pack_start (_status, false, false);

	if (_pi) {
		_pi->ActiveChanged.connect (_changes, invalidator (*this), std::bind (&ArtesaPrevioUI::update_status, this), gui_context ());
	}
	_match_stale = false; /* building it was no change */
	update_status ();
	show_all ();
}

ArtesaPrevioUI::~ArtesaPrevioUI ()
{
	_tick_connection.disconnect ();
}

/* --------------------------------------------------------------- building */

std::shared_ptr<AutomationControl>
ArtesaPrevioUI::control_for (uint32_t p) const
{
	return std::dynamic_pointer_cast<AutomationControl> (_pib->control (Evoral::Parameter (PluginAutomation, 0, p)));
}

/** a row of buttons, one of them is lit */
Gtk::Widget*
ArtesaPrevioUI::choice (uint32_t p, string const& label)
{
	Gtk::HBox*  row = manage (new Gtk::HBox);
	Gtk::Label* l   = manage (new Gtk::Label (label));
	l->set_alignment (0, .5);
	l->set_size_request (90 * _scale, -1);
	row->pack_start (*l, false, false);

	std::shared_ptr<AutomationControl> ac = control_for (p);
	if (!ac) {
		return row;
	}

	/* the names, by value */
	std::vector<string> names;
	for (auto const& i : *_previo->get_scale_points (p)) {
		names.resize (std::max<size_t> (names.size (), i.second + 1));
		names[i.second] = i.first;
	}

	Gtk::HBox* buttons = manage (new Gtk::HBox (true));
	buttons->set_spacing (2);
	for (size_t i = 0; i < names.size (); ++i) {
		ArdourButton* b = manage (new ArdourButton (names[i]));
		b->set_name ("mouse mode button");
		b->set_size_request (76 * _scale, 26 * _scale);
		b->signal_clicked.connect ([ac, i] () { ac->set_value (i, PBD::Controllable::NoGroup); });
		set_tooltip (*b, _previo->get_parameter_docs (p));
		buttons->pack_start (*b, true, true);
		_choices[p].push_back (b);
	}
	row->pack_start (*buttons, true, true);

	ac->Changed.connect (_changes, invalidator (*this), std::bind (&ArtesaPrevioUI::parameter_changed, this, p), gui_context ());
	parameter_changed (p);
	return row;
}

Gtk::Widget*
ArtesaPrevioUI::knob (uint32_t p)
{
	Gtk::VBox*                         box = manage (new Gtk::VBox);
	std::shared_ptr<AutomationControl> ac  = control_for (p);
	box->set_spacing (3);
	if (!ac) {
		return box;
	}
	box->pack_start (*manage (new Gtk::Label (ac->desc ().label)), false, false);

	std::shared_ptr<AutomationController> c = AutomationController::create (ac->parameter (), ac->desc (), ac, true);
	c->widget ()->set_size_request (56 * _scale, 56 * _scale);
	set_tooltip (*c->widget (), _previo->get_parameter_docs (p));
	_controls.push_back (c);

	Gtk::Alignment* a = manage (new Gtk::Alignment (.5, .5, 0, 0));
	a->add (*c);
	box->pack_start (*a, false, false);

	_values[p] = manage (new Gtk::Label);
	_values[p]->set_width_chars (9); /* nothing moves while turning */
	box->pack_start (*_values[p], false, false);

	ac->Changed.connect (_changes, invalidator (*this), std::bind (&ArtesaPrevioUI::parameter_changed, this, p), gui_context ());
	parameter_changed (p);
	return box;
}

Gtk::Widget*
ArtesaPrevioUI::toggle (uint32_t p, string const& text)
{
	std::shared_ptr<AutomationControl> ac = control_for (p);
	if (!ac) {
		return manage (new Gtk::Label (text));
	}
	std::shared_ptr<AutomationController> c = AutomationController::create (ac->parameter (), ac->desc (), ac);
	if (ArdourButton* b = dynamic_cast<ArdourButton*> (c->widget ())) {
		b->set_text (text);
		b->set_name ("mouse mode button");
		b->set_size_request (-1, 26 * _scale);
	}
	set_tooltip (*c->widget (), _previo->get_parameter_docs (p));
	_controls.push_back (c);
	ac->Changed.connect (_changes, invalidator (*this), std::bind (&ArtesaPrevioUI::parameter_changed, this, p), gui_context ());
	return c.get ();
}

/** measures, the value goes into a parameter: it is saved, and can be undone by hand */
Gtk::Widget*
ArtesaPrevioUI::match_button ()
{
	_match.set_text (_("Match Gain"));
	_match.set_name ("mouse mode button");
	_match.set_size_request (-1, 26 * _scale);
	_match.signal_clicked.connect ([this] () {
		_previo->measure (!_previo->measuring ());
		update_status ();
	});
	set_tooltip (_match, _previo->get_parameter_docs (P::Match));
	if (std::shared_ptr<AutomationControl> ac = control_for (P::Match)) {
		ac->Changed.connect (_changes, invalidator (*this), std::bind (&ArtesaPrevioUI::update_status, this), gui_context ());
	}
	return &_match;
}

Gtk::Widget*
ArtesaPrevioUI::meter (bool output)
{
	Gtk::DrawingArea& m = _meter[output];
	m.set_size_request (46 * _scale, -1);
	m.add_events (Gdk::BUTTON_PRESS_MASK);
	m.signal_expose_event ().connect (sigc::bind (sigc::mem_fun (*this, &ArtesaPrevioUI::expose_meter), output));
	m.signal_button_press_event ().connect ([this, output] (GdkEventButton*) {
		_max[output] = -200;
		_meter[output].queue_draw ();
		return true;
	}, false);
	set_tooltip (m, output ? _("Peak level after Previo. Click to reset the maximum.") : _("Peak level before Previo. Click to reset the maximum."));
	return &m;
}

/* ----------------------------------------------------------------- window */

void
ArtesaPrevioUI::package (Gtk::Window& win)
{
	win.set_resizable (false);
	win.signal_map_event ().connect (sigc::mem_fun (*this, &ArtesaPrevioUI::start_updating));
	win.signal_unmap_event ().connect (sigc::mem_fun (*this, &ArtesaPrevioUI::stop_updating));
}

bool
ArtesaPrevioUI::start_updating (GdkEventAny*)
{
	for (int i = 0; i < 2; ++i) {
		/* what was played with the window closed */
		_previo->peak (i, 0);
		_previo->peak (i, 1);
	}
	_tick_connection.disconnect ();
	_tick_connection = Glib::signal_timeout ().connect (sigc::mem_fun (*this, &ArtesaPrevioUI::tick), 40);
	return false;
}

bool
ArtesaPrevioUI::stop_updating (GdkEventAny*)
{
	_tick_connection.disconnect ();
	if (_previo->measuring ()) {
		/* nobody is there to take it */
		_previo->measure (false);
		update_status ();
	}
	return false;
}

bool
ArtesaPrevioUI::tick ()
{
	for (int i = 0; i < 2; ++i) {
		bool draw = false;
		for (int c = 0; c < 2; ++c) {
			float const p   = _previo->peak (i, c);
			float const db  = p > 1e-10f ? 20 * log10f (p) : -200;
			float const old = _level[i][c];
			_level[i][c]    = std::max (db, std::max (old - 1.f, -200.f)); /* falls 25 dB/s */
			draw |= _level[i][c] != old && std::max (old, _level[i][c]) > meter_low;
			if (db > _max[i]) {
				_max[i] = db;
				draw    = true;
			}
		}
		if (draw) {
			_meter[i].queue_draw ();
		}
	}
	float db;
	if (_previo->take_match (db)) {
		std::shared_ptr<AutomationControl> match = control_for (P::Match), comp = control_for (P::Comp);
		if (match && comp) {
			match->set_value (db, PBD::Controllable::NoGroup);
			comp->set_value (1, PBD::Controllable::NoGroup);
		}
		_match_stale = false;
		update_status ();
	} else if (_previo->measuring ()) {
		update_status ();
	}
	return true;
}

void
ArtesaPrevioUI::parameter_changed (uint32_t p)
{
	std::shared_ptr<AutomationControl> ac = control_for (p);
	if (!ac) {
		return;
	}
	for (size_t i = 0; i < _choices[p].size (); ++i) {
		_choices[p][i]->set_active_state (i == (size_t)ac->get_value () ? Gtkmm2ext::ExplicitActive : Gtkmm2ext::Off);
	}
	if (_values[p]) {
		string const t = ac->get_user_string ();
		if (_values[p]->get_text () != t) {
			_values[p]->set_text (t);
		}
	}
	if (p == P::Type || p == P::Engine || p == P::Pad || p == P::Gain) {
		_match_stale = true;
	}
	update_status ();
}

void
ArtesaPrevioUI::update_status ()
{
	if (_choices[P::Filter].empty ()) {
		return; /* not built yet */
	}
	int const factor = _previo->factor ();
	for (ArdourButton* b : _choices[P::Filter]) {
		b->set_sensitive (factor > 1);
	}

	char b[64];
	snprintf (b, sizeof (b), "%+.1f dB", _previo->drive ());
	string t = string_compose (_("%1 into the preamp"), b);
	t += string (" · ") + string_compose (_("latency %1 samples"), _previo->signal_latency ());
	if (_previo->measuring ()) {
		snprintf (b, sizeof (b), "%.0f %%", 100 * _previo->measured ());
		t = string_compose (_("Match Gain: play something, %1"), b);
	} else if (_previo->get_parameter (P::Comp) > .5f) {
		snprintf (b, sizeof (b), "%+.1f dB", _previo->compensation ());
		t += string (" · ") + string_compose (_("compensation %1"), b);
		if (_match_stale && _previo->get_parameter (P::Match) != 0) {
			t += string (" · ") + _("changed, match again");
		}
	}
	_match.set_active_state (_previo->measuring () ? Gtkmm2ext::ExplicitActive : Gtkmm2ext::Off);
	if (_pi && !_pi->active ()) {
		t = string (_("Off")) + " · " + t;
	}
	_status.set_text (t);
}

bool
ArtesaPrevioUI::expose_meter (GdkEventExpose* ev, bool output)
{
	Gtk::DrawingArea&             area = _meter[output];
	Cairo::RefPtr<Cairo::Context> cr   = area.get_window ()->create_cairo_context ();
	cr->rectangle (ev->area.x, ev->area.y, ev->area.width, ev->area.height);
	cr->clip ();

	double const w = area.get_width (), h = area.get_height ();
	double const top = 18 * _scale, bottom = h - 18 * _scale;
	double const bar = 7 * _scale, gap = 2 * _scale;
	/* the numbers are on the outer side */
	double const x0 = output ? 0 : w - 2 * bar - gap;
	auto         y  = [&] (double db) { return bottom - (bottom - top) * (std::min<double> (std::max<double> (db, meter_low), meter_high) - meter_low) / (meter_high - meter_low); };

	cr->set_font_size (9 * _scale);
	auto text = [&] (string const& t, double cx, double cy) {
		Cairo::TextExtents e;
		cr->get_text_extents (t, e);
		cr->move_to (cx - e.width / 2 - e.x_bearing, cy - e.height / 2 - e.y_bearing);
		cr->show_text (t);
	};

	for (int c = 0; c < 2; ++c) {
		double const x = x0 + c * (bar + gap);
		cr->set_source_rgb (.075, .085, .10);
		cr->rectangle (x, top, bar, bottom - top);
		cr->fill ();
		double const l = _level[output][c];
		if (l > meter_low) {
			cr->set_source_rgb (.23, .56, .90);
			cr->rectangle (x, y (std::min (l, 0.)), bar, bottom - y (std::min (l, 0.)));
			cr->fill ();
			if (l > 0) {
				cr->set_source_rgb (.89, .29, .25);
				cr->rectangle (x, y (l), bar, y (0) - y (l));
				cr->fill ();
			}
		}
	}

	double const center = x0 + bar + gap / 2;
	double const num    = output ? 2 * bar + gap + 14 * _scale : 14 * _scale;
	for (int db : { 0, -6, -12, -18, -24, -36, -48, -60 }) {
		if (db == 0 || db == -18) {
			cr->set_source_rgb (.80, .83, .87);
		} else {
			cr->set_source_rgb (.50, .54, .59);
		}
		char b[8];
		snprintf (b, sizeof (b), "%d", db);
		text (b, num, y (db));
	}
	cr->set_source_rgb (.80, .83, .87);
	text (output ? _("Out") : _("In"), center, 8 * _scale);

	if (_max[output] > 0) {
		cr->set_source_rgb (.95, .42, .36);
	}
	char b[16];
	if (_max[output] > -100) {
		snprintf (b, sizeof (b), "%.1f", _max[output]);
	} else {
		snprintf (b, sizeof (b), "-inf");
	}
	text (b, output ? center + 3 * _scale : center - 3 * _scale, h - 7 * _scale);
	return true;
}
