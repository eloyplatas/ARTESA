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

#include <cairo.h>
#include <glibmm/main.h>

#include <ytkmm/menu.h>
#include <ytkmm/menu_elems.h>
#include <ytkmm/window.h>

#include "ardour/jsfx_plugin.h"
#include "ardour/plug_insert_base.h"

#include "gtkmm2ext/gui_thread.h"

#include "jsfx_plugin_ui.h"
#include "ui_config.h"

#include "ysfx.h"

#include "pbd/i18n.h"

using namespace ARDOUR;

JSFXPluginUI::JSFXPluginUI (std::shared_ptr<PlugInsertBase> pib, std::shared_ptr<JSFXPlugin> jsfx)
	: PlugUIBase (pib)
	, _jsfx (jsfx)
	, _width (0)
	, _height (0)
	, _buttons (0)
	, _mouse_over (false)
	, _visible (false)
{
	_ardour_buttons_box.set_spacing (6);
	_ardour_buttons_box.set_border_width (6);
	add_common_widgets (&_ardour_buttons_box);

	uint32_t w, h;
	_jsfx->gfx_dim (w, h);
	_canvas.set_size_request (w, h);
	_canvas.set_can_focus (true);
	_canvas.add_events (Gdk::POINTER_MOTION_MASK | Gdk::BUTTON_PRESS_MASK | Gdk::BUTTON_RELEASE_MASK |
	                    Gdk::SCROLL_MASK | Gdk::ENTER_NOTIFY_MASK | Gdk::LEAVE_NOTIFY_MASK |
	                    Gdk::KEY_PRESS_MASK | Gdk::KEY_RELEASE_MASK);

	_canvas.signal_expose_event ().connect (sigc::mem_fun (*this, &JSFXPluginUI::canvas_expose));
	_canvas.signal_size_allocate ().connect (sigc::mem_fun (*this, &JSFXPluginUI::canvas_size_allocate));
	_canvas.signal_motion_notify_event ().connect (sigc::mem_fun (*this, &JSFXPluginUI::canvas_motion));
	_canvas.signal_button_press_event ().connect (sigc::mem_fun (*this, &JSFXPluginUI::canvas_button));
	_canvas.signal_button_release_event ().connect (sigc::mem_fun (*this, &JSFXPluginUI::canvas_button));
	_canvas.signal_scroll_event ().connect (sigc::mem_fun (*this, &JSFXPluginUI::canvas_scroll));
	_canvas.signal_enter_notify_event ().connect (sigc::mem_fun (*this, &JSFXPluginUI::canvas_crossing));
	_canvas.signal_leave_notify_event ().connect (sigc::mem_fun (*this, &JSFXPluginUI::canvas_crossing));
	_canvas.signal_key_press_event ().connect (sigc::mem_fun (*this, &JSFXPluginUI::canvas_key));
	_canvas.signal_key_release_event ().connect (sigc::mem_fun (*this, &JSFXPluginUI::canvas_key));

	pack_start (_ardour_buttons_box, false, false);
	pack_start (_canvas, true, true);
	_ardour_buttons_box.show_all ();
	_canvas.show ();

	setup_gfx (w, h);
}

JSFXPluginUI::~JSFXPluginUI ()
{
	_update_connection.disconnect ();
	if (ysfx_t* fx = _jsfx->ysfx ()) {
		/* detach our framebuffer and callbacks (ysfx does not accept NULL) */
		ysfx_gfx_set_window_state (fx, false, false, false);
		ysfx_gfx_config_t gc;
		memset (&gc, 0, sizeof (gc));
		gc.scale_factor = 1.0;
		ysfx_gfx_setup (fx, &gc);
	}
}

gint
JSFXPluginUI::get_preferred_height ()
{
	uint32_t w, h;
	_jsfx->gfx_dim (w, h);
	return h + 40;
}

gint
JSFXPluginUI::get_preferred_width ()
{
	uint32_t w, h;
	_jsfx->gfx_dim (w, h);
	return std::max<gint> (w, 400);
}

int
JSFXPluginUI::package (Gtk::Window& win)
{
	win.signal_map_event ().connect (sigc::mem_fun (*this, &JSFXPluginUI::start_updating));
	win.signal_unmap_event ().connect (sigc::mem_fun (*this, &JSFXPluginUI::stop_updating));
	return 0;
}

void
JSFXPluginUI::grab_focus ()
{
	_canvas.grab_focus ();
}

void
JSFXPluginUI::setup_gfx (uint32_t w, uint32_t h)
{
	if (w == 0 || h == 0 || (w == _width && h == _height)) {
		return;
	}
	_width  = w;
	_height = h;
	_pixels.assign ((size_t)w * h * 4, 0);

	ysfx_gfx_config_t gc;
	memset (&gc, 0, sizeof (gc));
	gc.user_data     = this;
	gc.pixel_width   = w;
	gc.pixel_height  = h;
	gc.pixel_stride  = 4 * w;
	gc.pixels        = &_pixels[0];
	gc.scale_factor  = 1.0;
	gc.show_menu     = &JSFXPluginUI::show_menu;
	gc.set_cursor    = &JSFXPluginUI::set_cursor;
	gc.get_drop_file = &JSFXPluginUI::get_drop_file;
	ysfx_gfx_setup (_jsfx->ysfx (), &gc);
}

bool
JSFXPluginUI::start_updating (GdkEventAny*)
{
	_visible = true;
	_update_connection.disconnect ();
	uint32_t fps = ysfx_get_requested_framerate (_jsfx->ysfx ());
	if (fps < 1 || fps > 120) {
		fps = 30;
	}
	_update_connection = Glib::signal_timeout ().connect (sigc::mem_fun (*this, &JSFXPluginUI::tick), 1000 / fps);
	ysfx_gfx_set_window_state (_jsfx->ysfx (), _canvas.has_focus (), true, _mouse_over);
	return false;
}

bool
JSFXPluginUI::stop_updating (GdkEventAny*)
{
	_visible = false;
	_update_connection.disconnect ();
	ysfx_gfx_set_window_state (_jsfx->ysfx (), false, false, false);
	return false;
}

bool
JSFXPluginUI::tick ()
{
	/* deliver sliderchange()/slider_automate() from the JSFX code to Ardour */
	_jsfx->flush_slider_changes ();

	if (_width > 0 && _height > 0) {
		if (ysfx_gfx_run (_jsfx->ysfx ())) {
			_canvas.queue_draw ();
		}
	}
	return true;
}

bool
JSFXPluginUI::canvas_expose (GdkEventExpose* ev)
{
	if (_pixels.empty ()) {
		return true;
	}
	cairo_t*         cr  = gdk_cairo_create (_canvas.get_window ()->gobj ());
	cairo_surface_t* img = cairo_image_surface_create_for_data (&_pixels[0], CAIRO_FORMAT_RGB24, _width, _height, 4 * _width);

	cairo_rectangle (cr, ev->area.x, ev->area.y, ev->area.width, ev->area.height);
	cairo_clip (cr);
	cairo_set_source_surface (cr, img, 0, 0);
	cairo_paint (cr);

	cairo_surface_destroy (img);
	cairo_destroy (cr);
	return true;
}

void
JSFXPluginUI::canvas_size_allocate (Gtk::Allocation& a)
{
	setup_gfx (a.get_width (), a.get_height ());
}

uint32_t
JSFXPluginUI::mods_from_state (guint state)
{
	uint32_t m = 0;
	if (state & GDK_SHIFT_MASK)   { m |= ysfx_mod_shift; }
	if (state & GDK_CONTROL_MASK) { m |= ysfx_mod_ctrl; }
	if (state & GDK_MOD1_MASK)    { m |= ysfx_mod_alt; }
	if (state & GDK_MOD4_MASK)    { m |= ysfx_mod_super; }
	return m;
}

bool
JSFXPluginUI::canvas_motion (GdkEventMotion* ev)
{
	ysfx_gfx_update_mouse (_jsfx->ysfx (), mods_from_state (ev->state), ev->x, ev->y, _buttons, 0, 0);
	return true;
}

bool
JSFXPluginUI::canvas_button (GdkEventButton* ev)
{
	uint32_t b = 0;
	switch (ev->button) {
		case 1: b = ysfx_button_left; break;
		case 2: b = ysfx_button_middle; break;
		case 3: b = ysfx_button_right; break;
		default: return false;
	}
	if (ev->type == GDK_BUTTON_PRESS) {
		_buttons |= b;
		_canvas.grab_focus ();
	} else if (ev->type == GDK_BUTTON_RELEASE) {
		_buttons &= ~b;
	}
	ysfx_gfx_update_mouse (_jsfx->ysfx (), mods_from_state (ev->state), ev->x, ev->y, _buttons, 0, 0);
	return true;
}

bool
JSFXPluginUI::canvas_scroll (GdkEventScroll* ev)
{
	double w = 0, hw = 0;
	switch (ev->direction) {
		case GDK_SCROLL_UP:    w  =  1; break;
		case GDK_SCROLL_DOWN:  w  = -1; break;
		case GDK_SCROLL_LEFT:  hw = -1; break;
		case GDK_SCROLL_RIGHT: hw =  1; break;
		default: break;
	}
	ysfx_gfx_update_mouse (_jsfx->ysfx (), mods_from_state (ev->state), ev->x, ev->y, _buttons, w, hw);
	return true;
}

bool
JSFXPluginUI::canvas_crossing (GdkEventCrossing* ev)
{
	_mouse_over = ev->type == GDK_ENTER_NOTIFY;
	ysfx_gfx_set_window_state (_jsfx->ysfx (), _canvas.has_focus (), _visible, _mouse_over);
	return false;
}

bool
JSFXPluginUI::canvas_key (GdkEventKey* ev)
{
	uint32_t key = 0;
	switch (ev->keyval) {
		case GDK_KEY_BackSpace: key = ysfx_key_backspace; break;
		case GDK_KEY_Escape:    key = ysfx_key_escape; break;
		case GDK_KEY_Delete:    key = ysfx_key_delete; break;
		case GDK_KEY_Left:      key = ysfx_key_left; break;
		case GDK_KEY_Right:     key = ysfx_key_right; break;
		case GDK_KEY_Up:        key = ysfx_key_up; break;
		case GDK_KEY_Down:      key = ysfx_key_down; break;
		case GDK_KEY_Page_Up:   key = ysfx_key_page_up; break;
		case GDK_KEY_Page_Down: key = ysfx_key_page_down; break;
		case GDK_KEY_Home:      key = ysfx_key_home; break;
		case GDK_KEY_End:       key = ysfx_key_end; break;
		case GDK_KEY_Insert:    key = ysfx_key_insert; break;
		case GDK_KEY_Return:
		case GDK_KEY_KP_Enter:  key = '\r'; break;
		case GDK_KEY_Tab:       key = '\t'; break;
		default:
			if (ev->keyval >= GDK_KEY_F1 && ev->keyval <= GDK_KEY_F12) {
				key = ysfx_key_f1 + (ev->keyval - GDK_KEY_F1);
			} else {
				key = gdk_keyval_to_unicode (ev->keyval);
			}
			break;
	}
	if (key == 0) {
		return false;
	}
	ysfx_gfx_add_key (_jsfx->ysfx (), mods_from_state (ev->state), key, ev->type == GDK_KEY_PRESS);
	return true;
}

/* ****************************************************************************/

namespace {
struct MenuRun {
	GMainLoop* loop;
	int32_t    result;
};

void
menu_item_activated (MenuRun* mr, int32_t id)
{
	mr->result = id;
}

void
menu_done (MenuRun* mr)
{
	if (g_main_loop_is_running (mr->loop)) {
		g_main_loop_quit (mr->loop);
	}
}
}

int32_t
JSFXPluginUI::show_menu (void* user_data, const char* menu_spec, int32_t /*xpos*/, int32_t /*ypos*/)
{
	ysfx_menu_t* menu = ysfx_parse_menu (menu_spec);
	if (!menu) {
		return 0;
	}

	MenuRun mr;
	mr.loop   = g_main_loop_new (NULL, FALSE);
	mr.result = 0;

	Gtk::Menu*              root = new Gtk::Menu;
	std::vector<Gtk::Menu*> stack;
	stack.push_back (root);

	for (uint32_t i = 0; i < menu->insn_count; ++i) {
		ysfx_menu_insn_t const& in = menu->insns[i];
		Gtk::Menu_Helpers::MenuList& items (stack.back ()->items ());
		switch (in.opcode) {
			case ysfx_menu_item:
				if (in.item_flags & ysfx_menu_item_checked) {
					items.push_back (Gtk::Menu_Helpers::CheckMenuElem (in.name ? in.name : ""));
					static_cast<Gtk::CheckMenuItem*> (&items.back ())->set_active (true);
				} else {
					items.push_back (Gtk::Menu_Helpers::MenuElem (in.name ? in.name : ""));
				}
				items.back ().signal_activate ().connect (sigc::bind (sigc::ptr_fun (&menu_item_activated), &mr, (int32_t)in.id));
				if (in.item_flags & ysfx_menu_item_disabled) {
					items.back ().set_sensitive (false);
				}
				break;
			case ysfx_menu_separator:
				items.push_back (Gtk::Menu_Helpers::SeparatorElem ());
				break;
			case ysfx_menu_sub: {
				Gtk::Menu* sub = Gtk::manage (new Gtk::Menu);
				items.push_back (Gtk::Menu_Helpers::MenuElem (in.name ? in.name : "", *sub));
				if (in.item_flags & ysfx_menu_item_disabled) {
					items.back ().set_sensitive (false);
				}
				stack.push_back (sub);
				break;
			}
			case ysfx_menu_endsub:
				if (stack.size () > 1) {
					stack.pop_back ();
				}
				break;
		}
	}
	ysfx_menu_free (menu);

	root->signal_deactivate ().connect (sigc::bind (sigc::ptr_fun (&menu_done), &mr));
	root->popup (1, gtk_get_current_event_time ());
	g_main_loop_run (mr.loop);
	/* let the activate signal of the chosen item be delivered */
	while (Gtk::Main::events_pending ()) {
		Gtk::Main::iteration (false);
	}
	g_main_loop_unref (mr.loop);
	delete root;

	(void) user_data;
	return mr.result;
}

void
JSFXPluginUI::set_cursor (void* user_data, int32_t /*cursor*/)
{
	(void) user_data;
}

const char*
JSFXPluginUI::get_drop_file (void* /*user_data*/, int32_t /*index*/)
{
	return 0;
}
