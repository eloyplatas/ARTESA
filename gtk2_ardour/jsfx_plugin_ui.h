/*
 * Copyright (C) 2026 Eloy Platas
 *
 * Artesa: GUI for JSFX effects with a @gfx section (ysfx/LICE rendering).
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

#include <deque>
#include <vector>

#include <ytkmm/box.h>
#include <ytkmm/drawingarea.h>

#include "pbd/signals.h"

#include "widgets/ardour_button.h"

#include "plugin_ui.h"

namespace ARDOUR {
	class JSFXPlugin;
}

class JSFXPluginUI : public PlugUIBase, public Gtk::VBox
{
public:
	JSFXPluginUI (std::shared_ptr<ARDOUR::PlugInsertBase>, std::shared_ptr<ARDOUR::JSFXPlugin>);
	~JSFXPluginUI ();

	gint get_preferred_height ();
	gint get_preferred_width ();
	bool resizable () { return true; }

	int  package (Gtk::Window&);
	bool start_updating (GdkEventAny*);
	bool stop_updating (GdkEventAny*);

	void grab_focus ();

private:
	std::shared_ptr<ARDOUR::JSFXPlugin> _jsfx;

	Gtk::HBox                   _ardour_buttons_box;
	Gtk::DrawingArea            _canvas;
	ArdourWidgets::ArdourButton _reload_button;

	std::vector<std::string> _drops;

	/* mouse events are queued and delivered one button transition per
	 * gfx frame, so that short clicks are not lost (JSFX poll mouse_cap) */
	struct MouseEvent {
		uint32_t mods;
		double   x, y;
		uint32_t buttons;
		double   wheel, hwheel;
	};
	std::deque<MouseEvent> _mouse_queue;
	uint32_t               _applied_buttons;
	bool                   _in_gfx;
	void queue_mouse (uint32_t mods, double x, double y, double wheel, double hwheel);
	void deliver_mouse ();
	PBD::ScopedConnection    _reload_connection;
	double                   _scale;

	std::vector<uint8_t> _pixels;
	uint32_t             _width;
	uint32_t             _height;
	uint32_t             _buttons;
	bool                 _mouse_over;
	bool                 _visible;

	sigc::connection _update_connection;

	void setup_gfx (uint32_t w, uint32_t h, bool force = false);
	bool tick ();
	void reload_clicked ();
	void reloaded (bool ok);
	void canvas_drag_data_received (const Glib::RefPtr<Gdk::DragContext>&, int x, int y, const Gtk::SelectionData&, guint info, guint time);

	bool canvas_expose (GdkEventExpose*);
	void canvas_size_allocate (Gtk::Allocation&);
	bool canvas_motion (GdkEventMotion*);
	bool canvas_button (GdkEventButton*);
	bool canvas_scroll (GdkEventScroll*);
	bool canvas_crossing (GdkEventCrossing*);
	bool canvas_key (GdkEventKey*);

	static uint32_t mods_from_state (guint state);

	/* ysfx gfx callbacks */
	static int32_t show_menu (void* user_data, const char* menu_spec, int32_t xpos, int32_t ypos);
	static void    set_cursor (void* user_data, int32_t cursor);
	static const char* get_drop_file (void* user_data, int32_t index);
};
