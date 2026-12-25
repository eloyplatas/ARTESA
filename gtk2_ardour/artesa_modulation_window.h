/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#pragma once

#include <deque>
#include <memory>
#include <string>
#include <vector>

#include <ytkmm/box.h>
#include <ytkmm/button.h>
#include <ytkmm/checkbutton.h>
#include <functional>

#include <ytkmm/comboboxtext.h>
#include <ytkmm/drawingarea.h>
#include <ytkmm/entry.h>
#include <ytkmm/label.h>
#include <ytkmm/liststore.h>
#include <ytkmm/menu.h>
#include <ytkmm/scale.h>
#include <ytkmm/scrolledwindow.h>
#include <ytkmm/spinbutton.h>
#include <ytkmm/treeview.h>

#include "pbd/signals.h"

#include "ardour/artesa_modulation.h"

#include "ardour_window.h"

/** Artesa: LFOs, step patterns, envelopes, followers and macros, and what
 * they move (see ARDOUR::ArtesaModulation). */
class ModulationWindow : public ArdourWindow
{
public:
	static ModulationWindow& instance ();

	/** show it, offering this plugin's parameters first */
	void show_for (std::shared_ptr<ARDOUR::PluginInsert>);

	/** new session, and regular housekeeping of the engine */
	static void session_loaded (ARDOUR::Session*);

	/** "Track / Plugin / Parameter" */
	static std::string describe (std::shared_ptr<ARDOUR::AutomationControl>);

	/** a menu item for each of its parameters */
	static void add_params (Gtk::Menu&, std::shared_ptr<ARDOUR::PluginInsert>, std::function<void (std::shared_ptr<ARDOUR::AutomationControl>)> const&);

private:
	ModulationWindow ();

	void changed ();
	void fill_list ();
	void fill_settings ();
	void fill_links ();
	void apply ();                ///< widgets -> modulator
	void selected ();
	void add_menu ();
	void param_menu ();
	void add_link (std::shared_ptr<ARDOUR::AutomationControl>);
	bool tick ();
	bool expose_scope (GdkEventExpose*);
	bool expose_steps (GdkEventExpose*);
	bool step_mouse (double x, double y);
	void midi_menu ();
	void taken ();

	typedef ARDOUR::ArtesaModulation Mod;
	ARDOUR::ArtesaModulation::Modulator const* current () const;

	struct Cols : public Gtk::TreeModelColumnRecord {
		Cols () { add (on); add (name); add (kind); add (id); }
		Gtk::TreeModelColumn<bool>        on;
		Gtk::TreeModelColumn<std::string> name, kind;
		Gtk::TreeModelColumn<uint32_t>    id;
	};

	uint32_t                     _current;
	bool                         _ignore;
	bool                         _mine; ///< the change comes from a widget here
	Cols                         _cols;
	Glib::RefPtr<Gtk::ListStore> _store;
	Gtk::TreeView                _view;
	Gtk::Button                  _add, _remove;

	Gtk::VBox         _settings;
	Gtk::Entry        _name;
	Gtk::CheckButton  _bipolar;
	Gtk::ComboBoxText _rate_mode, _beats, _shape, _trigger, _source;
	Gtk::SpinButton   _hz, _phase, _width, _count, _glide;
	Gtk::SpinButton   _attack, _decay, _sustain, _release, _threshold, _gain;
	Gtk::HScale       _value;
	Gtk::DrawingArea  _scope, _step_area;
	std::vector<Gtk::Widget*> _rows;
	enum { RRate, RBeats, RHz, RPhase, RShape, RWidth, RSteps, RCount, RGlide, RTrigger, RSource, RThreshold, RAttack, RDecay, RSustain, RRelease, RGain, RValue };

	std::vector<PBD::ID> _source_ids;
	std::vector<float>   _steps;
	std::deque<float>    _history;

	Gtk::ScrolledWindow _links_scroll;
	Gtk::VBox           _links;
	Gtk::Button         _add_param, _add_touched, _midi;
	Gtk::Label          _hint;

	std::unique_ptr<Gtk::Menu>          _menu;
	std::weak_ptr<ARDOUR::PluginInsert> _plugin;
	PBD::ScopedConnection               _changed_connection, _taken_connection;
};
