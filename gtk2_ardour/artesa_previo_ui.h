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

/* Artesa: the window of Previo */

#ifndef __gtk_ardour_artesa_previo_ui_h__
#define __gtk_ardour_artesa_previo_ui_h__

#include <memory>
#include <string>
#include <vector>

#include <ytkmm/box.h>
#include <ytkmm/drawingarea.h>
#include <ytkmm/label.h>

#include "pbd/signals.h"

#include "ardour/artesa_previo_plugin.h"

#include "widgets/ardour_button.h"

#include "plugin_ui.h"

namespace ARDOUR {
	class AutomationControl;
}

class AutomationController;

class ArtesaPrevioUI : public PlugUIBase, public Gtk::VBox
{
public:
	ArtesaPrevioUI (std::shared_ptr<ARDOUR::PlugInsertBase>, std::shared_ptr<ARDOUR::ArtesaPrevioPlugin>);
	~ArtesaPrevioUI ();

	gint get_preferred_height () { return -1; }
	gint get_preferred_width () { return -1; }
	bool resizable () { return false; }

	void package (Gtk::Window&);
	bool start_updating (GdkEventAny*);
	bool stop_updating (GdkEventAny*);

private:
	typedef ARDOUR::ArtesaPrevioPlugin P;

	std::shared_ptr<ARDOUR::AutomationControl> control_for (uint32_t) const;

	Gtk::Widget* choice (uint32_t param, std::string const& label);
	Gtk::Widget* knob (uint32_t param);
	Gtk::Widget* toggle (uint32_t param, std::string const& text);
	Gtk::Widget* match_button ();
	Gtk::Widget* meter (bool output);

	void parameter_changed (uint32_t);
	void update_status ();
	bool tick ();
	bool expose_meter (GdkEventExpose*, bool output);

	std::shared_ptr<ARDOUR::ArtesaPrevioPlugin>        _previo;
	std::vector<std::shared_ptr<AutomationController>> _controls;
	std::vector<ArdourWidgets::ArdourButton*>          _choices[P::N_Parameters];
	Gtk::Label*                                        _values[P::N_Parameters];

	Gtk::HBox        _toolbar;
	Gtk::Label       _status;
	Gtk::DrawingArea _meter[2];
	float            _level[2][2]; ///< in, out; dB
	float            _max[2];
	ArdourWidgets::ArdourButton _match;
	bool             _match_stale; ///< type, engine or gain changed since
	float            _scale;

	sigc::connection          _tick_connection;
	PBD::ScopedConnectionList _changes;
};

#endif
