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
#include <string>
#include <vector>

#include <ytkmm/box.h>
#include <ytkmm/button.h>
#include <ytkmm/label.h>
#include <ytkmm/menu.h>
#include <ytkmm/scrolledwindow.h>

#include "pbd/controllable.h"
#include "pbd/signals.h"

#include "ardour/artesa_midi_bindings.h"

#include "ardour_window.h"

namespace ARDOUR {
	class PluginInsert;
}

/** Artesa: MIDI learn for everything, without having to set up a control
 * surface first, and what has been learned. */
namespace ArtesaMidiLearn {

/** once */
void init ();

/** wait for a controller to be moved. Switches Generic MIDI on and connects
 * the MIDI inputs if nobody has done so. */
bool learn (std::shared_ptr<PBD::Controllable>);
void learn_last_moved ();

/** "Track / Plugin / Parameter" */
std::string describe (std::shared_ptr<PBD::Controllable>);

typedef std::function<std::shared_ptr<PBD::Controllable> ()> Which;

/** "MIDI Learn" and so on. `what`: added to the name, when there are several */
void add_menu_items (Gtk::Menu&, Which, std::string const& what = std::string ());
/** a context menu with only that, for widgets that have none */
void attach (Gtk::Widget&, Which);

void plugin_menu (std::shared_ptr<ARDOUR::PluginInsert>);

} // namespace ArtesaMidiLearn

class MidiAssignmentsWindow : public ArdourWindow
{
public:
	static MidiAssignmentsWindow& instance ();

private:
	MidiAssignmentsWindow ();

	void changed ();
	bool refresh ();
	void fill (std::vector<ARDOUR::ArtesaMidiBinding> const&);
	void edit (ARDOUR::ArtesaMidiBinding const&);
	void inputs_menu ();
	bool tick ();
	void on_show ();

	Gtk::Button         _inputs, _learn;
	Gtk::Label          _inputs_label, _last, _none;
	Gtk::VBox           _rows;
	Gtk::ScrolledWindow _scroll;

	std::vector<ARDOUR::ArtesaMidiBinding> _shown;
	std::vector<std::string>               _names;
	sigc::connection                       _later;
	std::unique_ptr<Gtk::Menu>             _menu;
	PBD::ScopedConnection                  _changed_connection;
};
