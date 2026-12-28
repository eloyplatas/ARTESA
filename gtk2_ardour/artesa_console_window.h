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

#pragma once

#include <map>
#include <memory>
#include <string>
#include <vector>

#include <ytkmm/alignment.h>
#include <ytkmm/box.h>
#include <ytkmm/drawingarea.h>
#include <ytkmm/label.h>

#include "pbd/signals.h"

#include "ardour/artesa_console.h"

#include "widgets/ardour_button.h"
#include "widgets/ardour_dropdown.h"

#include "ardour_window.h"

namespace ARDOUR {
	class AutomationControl;
	class ArtesaConsoleChannel;
	class Route;
	class Session;
}

class AutomationController;

/** Artesa: the channel strip of the console of one track, bus or the master */
class ArtesaConsoleWindow : public ArdourWindow
{
public:
	static ArtesaConsoleWindow& instance ();

	static void session_loaded (ARDOUR::Session*);

	void show_for (std::shared_ptr<ARDOUR::Route>);
	void show_selected ();

	/** also for the button in the mixer */
	static void add_menu_items (Gtk::Menu&, std::shared_ptr<ARDOUR::Route>, ARDOUR::Session*);

private:
	ArtesaConsoleWindow ();

	void set_session (ARDOUR::Session*);
	void set_route (std::shared_ptr<ARDOUR::Route>);
	void session_parameter_changed (std::string const&);
	void selection_changed ();
	void route_going_away ();
	void name_changed ();
	void rebuild ();
	void value_changed (uint32_t);
	void update_in ();
	void menu ();
	bool tick ();
	bool expose (GdkEventExpose*);

	Gtk::Widget* knob (uint32_t param, char const* label = 0);
	Gtk::Widget* section (std::string const& title, std::vector<Gtk::Widget*> const&);
	void         message (std::string const&);

	std::shared_ptr<ARDOUR::ArtesaConsoleChannel> channel () const;
	ARDOUR::ArtesaConsole::Model                  model () const;

	std::weak_ptr<ARDOUR::Route> _route;

	Gtk::VBox                    _box;
	Gtk::HBox                    _toolbar;
	ArdourWidgets::ArdourButton  _color;
	Gtk::Label                   _name;
	ArdourWidgets::ArdourDropdown _model;
	ArdourWidgets::ArdourButton  _in;
	ArdourWidgets::ArdourButton  _follow;
	ArdourWidgets::ArdourButton  _options;
	Gtk::DrawingArea             _display;
	Gtk::Alignment               _display_pad;
	Gtk::VBox                    _controls_box;

	std::vector<std::shared_ptr<AutomationController>> _controllers;
	std::map<uint32_t, Gtk::Label*>                    _values;
	std::vector<float>                                 _freq;
	std::vector<float>                                 _curve;
	bool                                               _curve_dirty;
	float                                              _reduction; ///< dB
	float                                              _reduction_shown;
	float                                              _scale;

	PBD::ScopedConnectionList _route_connections;
	PBD::ScopedConnectionList _control_connections;
	PBD::ScopedConnectionList _session_changes;
	PBD::ScopedConnection     _selection_connection;
	sigc::connection          _timer;
};

/** Artesa: opens it from a mixer strip, and shows if something is set there */
class ArtesaConsoleButton : public ArdourWidgets::ArdourButton
{
public:
	ArtesaConsoleButton ();

	void set_route (std::shared_ptr<ARDOUR::Route>, ARDOUR::Session*);

private:
	bool pressed (GdkEventButton*);
	void update ();

	std::weak_ptr<ARDOUR::Route> _route;
	ARDOUR::Session*             _session;
	PBD::ScopedConnectionList    _connections;
	bool                         _pending;
};
