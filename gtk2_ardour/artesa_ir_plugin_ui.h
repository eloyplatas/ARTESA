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

/* Artesa: windows of the impulse-response effects (Pantalla, Reverb IR) */

#ifndef __gtk_ardour_artesa_ir_plugin_ui_h__
#define __gtk_ardour_artesa_ir_plugin_ui_h__

#include <complex>
#include <memory>
#include <string>
#include <vector>

#include <ytkmm/box.h>
#include <ytkmm/drawingarea.h>
#include <ytkmm/label.h>

#include "pbd/signals.h"

#include "ardour/artesa_ir_plugin.h"

#include "widgets/ardour_button.h"

#include "plugin_ui.h"

class AutomationController;

class ArtesaIRPluginUI : public PlugUIBase, public Gtk::VBox
{
public:
	ArtesaIRPluginUI (std::shared_ptr<ARDOUR::PlugInsertBase>, std::shared_ptr<ARDOUR::ArtesaIRPlugin>);
	~ArtesaIRPluginUI ();

	gint get_preferred_height () { return -1; }
	gint get_preferred_width () { return -1; }
	bool resizable () { return true; }

	void package (Gtk::Window&);
	bool start_updating (GdkEventAny*);
	bool stop_updating (GdkEventAny*);

private:
	typedef ARDOUR::ArtesaIRPlugin P;

	/** file name and buttons of an impulse response */
	struct SlotRow {
		Gtk::HBox                   box;
		ArdourWidgets::ArdourButton prev;
		ArdourWidgets::ArdourButton next;
		ArdourWidgets::ArdourButton name;
		ArdourWidgets::ArdourButton clear;
	};

	void build_pantalla ();
	void build_reverb ();

	void         setup_slot (uint32_t slot, std::string const& empty_text);
	Gtk::Widget* control (uint32_t param, std::string const& label);
	Gtk::Widget* toggle (uint32_t param, std::string const& text, std::string const& style, std::string const& tip);
	void         accept_drops (Gtk::Widget&, uint32_t slot);
	void         drag_data_received (const Glib::RefPtr<Gdk::DragContext>&, int, int, const Gtk::SelectionData&, guint, guint, uint32_t slot);

	void choose_file (uint32_t slot);
	void step (uint32_t slot, int direction);
	void clear (uint32_t slot);
	void align ();
	void toggle_stereo ();
	void channels_changed ();
	void say (std::string const&);

	void ir_changed ();
	void parameter_changed (uint32_t);
	bool tick ();

	bool expose_wave (GdkEventExpose*, uint32_t slot);
	bool expose_response (GdkEventExpose*);
	bool expose_reverb (GdkEventExpose*);

	float value (uint32_t p) const { return _air->get_parameter (p); }
	bool  mic_heard (uint32_t mic) const;

	std::shared_ptr<ARDOUR::ArtesaIRPlugin>            _air;
	std::vector<std::shared_ptr<AutomationController>> _controls;
	std::vector<Gtk::Label*>                           _values;

	Gtk::HBox                   _toolbar;
	SlotRow                     _slot[2];
	Gtk::DrawingArea            _wave[2];
	Gtk::DrawingArea            _display;
	ArdourWidgets::ArdourButton _align_button;
	ArdourWidgets::ArdourButton _stereo_button; /**< on mono tracks */
	Gtk::Widget*                _pan[2];
	Gtk::Label                  _status;

	/* what the displays draw */
	std::vector<std::complex<float>> _spectrum[2];
	float                            _match[2];
	std::vector<float>               _shaped[2];
	bool                             _data_dirty;
	bool                             _draw_dirty;

	float                     _scale;
	sigc::connection          _tick_connection;
	PBD::ScopedConnectionList _changes;
};

#endif
