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
#include <glibmm/convert.h>
#include <glibmm/main.h>

#include <ytkmm/menu.h>
#include <ytkmm/menu_elems.h>
#include <ytkmm/window.h>

#include "ardour/jsfx_plugin.h"
#include "ardour/plug_insert_base.h"

#include "gtkmm2ext/gui_thread.h"
#include "gtkmm2ext/utils.h"
#include "widgets/tooltips.h"

#include "gui_thread.h"
#include "timers.h"

#include "jsfx_plugin_ui.h"
#include "ui_config.h"

#include "ysfx.h"

#include "pbd/i18n.h"

using namespace ARDOUR;
using namespace ArdourWidgets;

JSFXPluginUI::JSFXPluginUI (std::shared_ptr<PlugInsertBase> pib, std::shared_ptr<JSFXPlugin> jsfx)
	: PlugUIBase (pib)
	, _jsfx (jsfx)
	, _width (0)
	, _height (0)
	, _buttons (0)
	, _mouse_over (false)
	, _visible (false)
	, _reload_button (_("Reload"))
	, _applied_buttons (0)
	, _in_gfx (false)
	, _window_state_changed (false)
	, _size_changed (false)
	, _scale (std::max (1.f, UIConfiguration::instance ().get_ui_scale ()))
{
	setup ();
}

JSFXPluginUI::JSFXPluginUI (std::shared_ptr<PlugInsertBase> pib)
	: PlugUIBase (pib)
	, _width (0)
	, _height (0)
	, _buttons (0)
	, _mouse_over (false)
	, _visible (false)
	, _reload_button (_("Reload"))
	, _applied_buttons (0)
	, _in_gfx (false)
	, _window_state_changed (false)
	, _size_changed (false)
	, _scale (std::max (1.f, UIConfiguration::instance ().get_ui_scale ()))
{
}

void
JSFXPluginUI::setup ()
{
	_ardour_buttons_box.set_spacing (6);
	_ardour_buttons_box.set_border_width (6);
	add_common_widgets (&_ardour_buttons_box);

	if (has_code ()) {
		_reload_button.set_name ("generic button");
		set_tooltip (_reload_button, _("Recompile this JSFX from disk, keeping its state.\nEdited JSFX files are also reloaded automatically."));
		_reload_button.signal_clicked.connect (sigc::mem_fun (*this, &JSFXPluginUI::reload_clicked));
		_ardour_buttons_box.pack_end (_reload_button, false, false);

		_jsfx->Reloaded.connect (_reload_connection, invalidator (*this), std::bind (&JSFXPluginUI::reloaded, this, std::placeholders::_1), gui_context ());
	}

	uint32_t w, h;
	gfx_dim (w, h);
	w = rint (w * _scale);
	h = rint (h * _scale);
	_canvas.set_size_request (w, h);

	/* accept files dropped from a file manager (gfx_getdropfile) */
	std::vector<Gtk::TargetEntry> targets;
	targets.push_back (Gtk::TargetEntry ("text/uri-list"));
	_canvas.drag_dest_set (targets, Gtk::DEST_DEFAULT_ALL, Gdk::ACTION_COPY);
	_canvas.signal_drag_data_received ().connect (sigc::mem_fun (*this, &JSFXPluginUI::canvas_drag_data_received));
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
	if (_jsfx) {
		close ();
	}
}

void
JSFXPluginUI::close ()
{
	_update_connection.disconnect ();
	if (ysfx_t* f = fx ()) {
		/* detach our framebuffer and callbacks (ysfx does not accept NULL) */
		ysfx_gfx_set_window_state (f, false, false, false);
		ysfx_gfx_config_t gc;
		memset (&gc, 0, sizeof (gc));
		gc.scale_factor = 1.0;
		ysfx_gfx_setup (f, &gc);
	}
}

/* what a JSFX is asked */

ysfx_t* JSFXPluginUI::fx () const { return _jsfx->ysfx (); }
void    JSFXPluginUI::gfx_dim (uint32_t& w, uint32_t& h) const { _jsfx->gfx_dim (w, h); }
bool    JSFXPluginUI::draw () { return ysfx_gfx_run (fx ()); }
void    JSFXPluginUI::before_draw () { _jsfx->flush_slider_changes (); }
uint32_t JSFXPluginUI::frames_per_second () const { return ysfx_get_requested_framerate (fx ()); }
bool    JSFXPluginUI::has_code () const { return true; }

gint
JSFXPluginUI::get_preferred_height ()
{
	uint32_t w, h;
	gfx_dim (w, h);
	return rint (h * _scale) + 40;
}

gint
JSFXPluginUI::get_preferred_width ()
{
	uint32_t w, h;
	gfx_dim (w, h);
	return std::max<gint> (rint (w * _scale), 400);
}

int
JSFXPluginUI::package (Gtk::Window& win)
{
	win.signal_map_event ().connect (sigc::mem_fun (*this, &JSFXPluginUI::start_updating));
	/* before the window looks at its shortcuts */
	win.signal_key_press_event ().connect (sigc::mem_fun (*this, &JSFXPluginUI::window_key), false);
	win.signal_key_release_event ().connect (sigc::mem_fun (*this, &JSFXPluginUI::window_key), false);
	win.signal_unmap_event ().connect (sigc::mem_fun (*this, &JSFXPluginUI::stop_updating));
	return 0;
}

void
JSFXPluginUI::grab_focus ()
{
	_canvas.grab_focus ();
}

void
JSFXPluginUI::setup_gfx (uint32_t w, uint32_t h, bool force)
{
	if (w == 0 || h == 0 || (!force && w == _width && h == _height)) {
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
	gc.scale_factor  = _scale; /* gfx_ext_retina */
	gc.show_menu     = &JSFXPluginUI::show_menu;
	gc.set_cursor    = &JSFXPluginUI::set_cursor;
	gc.get_drop_file = &JSFXPluginUI::get_drop_file;
	ysfx_gfx_setup (fx (), &gc);
}

bool
JSFXPluginUI::start_updating (GdkEventAny*)
{
	_visible = true;
	_update_connection.disconnect ();
	uint32_t fps = frames_per_second ();
	if (fps < 1 || fps > 120) {
		fps = 30;
	}
	_update_connection = Glib::signal_timeout ().connect (sigc::mem_fun (*this, &JSFXPluginUI::tick), 1000 / fps);
	window_state_changed ();
	return false;
}

bool
JSFXPluginUI::stop_updating (GdkEventAny*)
{
	_visible    = false;
	_mouse_over = false;
	_update_connection.disconnect ();
	window_state_changed ();
	return false;
}

bool
JSFXPluginUI::tick ()
{
	/* deliver sliderchange()/slider_automate() from the JSFX code to Ardour */
	before_draw ();

	if (_in_gfx) {
		/* re-entered from a nested main loop (e.g. gfx_showmenu) */
		return true;
	}

	deliver_waiting ();
	deliver_mouse ();

	if (_width > 0 && _height > 0) {
		_in_gfx = true;
		if (draw ()) {
			_canvas.queue_draw ();
		}
		_in_gfx = false;
		deliver_waiting ();
	}
	return true;
}

void
JSFXPluginUI::window_state_changed ()
{
	_window_state_changed = true;
	deliver_waiting ();
}

void
JSFXPluginUI::deliver_waiting ()
{
	if (_in_gfx) {
		return;
	}
	if (_size_changed) {
		_size_changed = false;
		setup_gfx (_canvas.get_width (), _canvas.get_height ());
	}
	if (_window_state_changed) {
		_window_state_changed = false;
		ysfx_gfx_set_window_state (fx (), _visible && _canvas.has_focus (), _visible, _mouse_over);
	}
	while (!_key_queue.empty ()) {
		KeyEvent const k = _key_queue.front ();
		_key_queue.pop_front ();
		ysfx_gfx_add_key (fx (), k.mods, k.key, k.press);
	}
}

void
JSFXPluginUI::queue_mouse (uint32_t mods, double x, double y, double wheel, double hwheel)
{
	MouseEvent ev = { mods, x, y, _buttons, wheel, hwheel };
	/* collapse plain motion into the previous event with the same buttons */
	if (!_mouse_queue.empty () && wheel == 0 && hwheel == 0) {
		MouseEvent& last (_mouse_queue.back ());
		if (last.buttons == _buttons && last.wheel == 0 && last.hwheel == 0) {
			last = ev;
			return;
		}
	}
	_mouse_queue.push_back (ev);
}

void
JSFXPluginUI::deliver_mouse ()
{
	while (!_mouse_queue.empty ()) {
		MouseEvent ev = _mouse_queue.front ();
		_mouse_queue.pop_front ();
		ysfx_gfx_update_mouse (fx (), ev.mods, ev.x, ev.y, ev.buttons, ev.wheel, ev.hwheel);
		const bool transition = ev.buttons != _applied_buttons;
		_applied_buttons      = ev.buttons;
		if (transition) {
			/* one press/release per frame */
			break;
		}
	}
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
	if (_in_gfx) {
		_size_changed = true;
		return;
	}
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
	queue_mouse (mods_from_state (ev->state), ev->x, ev->y, 0, 0);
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
	} else {
		/* GDK_2BUTTON_PRESS etc: JSFX detect double clicks themselves */
		return true;
	}
	queue_mouse (mods_from_state (ev->state), ev->x, ev->y, 0, 0);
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
	queue_mouse (mods_from_state (ev->state), ev->x, ev->y, w, hw);
	return true;
}

bool
JSFXPluginUI::canvas_crossing (GdkEventCrossing* ev)
{
	_mouse_over = ev->type == GDK_ENTER_NOTIFY;
	window_state_changed ();
	return false;
}

bool
JSFXPluginUI::window_key (GdkEventKey* ev)
{
	return typing () && canvas_key (ev);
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
	KeyEvent const k = { mods_from_state (ev->state), key, ev->type == GDK_KEY_PRESS };
	_key_queue.push_back (k);
	deliver_waiting ();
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
	if (GTK_MENU_SHELL (root->gobj ())->active) {
		g_main_loop_run (mr.loop);
	} /* else the mouse belongs to somebody else, and there is no menu */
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
JSFXPluginUI::set_cursor (void* user_data, int32_t cursor)
{
	JSFXPluginUI* self = static_cast<JSFXPluginUI*> (user_data);
	Glib::RefPtr<Gdk::Window> win = self->_canvas.get_window ();
	if (!win) {
		return;
	}
	/* REAPER uses the Win32 cursor resource ids */
	GdkCursorType ct;
	switch (cursor) {
		case 32513: ct = GDK_XTERM; break;
		case 32514: case 32650: ct = GDK_WATCH; break;
		case 32515: ct = GDK_CROSSHAIR; break;
		case 32516: ct = GDK_SB_UP_ARROW; break;
		case 32642: ct = GDK_BOTTOM_RIGHT_CORNER; break;
		case 32643: ct = GDK_BOTTOM_LEFT_CORNER; break;
		case 32644: ct = GDK_SB_H_DOUBLE_ARROW; break;
		case 32645: ct = GDK_SB_V_DOUBLE_ARROW; break;
		case 32646: ct = GDK_FLEUR; break;
		case 32648: ct = GDK_X_CURSOR; break;
		case 32649: ct = GDK_HAND2; break;
		default:
			gdk_window_set_cursor (win->gobj (), NULL);
			return;
	}
	GdkCursor* c = gdk_cursor_new (ct);
	gdk_window_set_cursor (win->gobj (), c);
	gdk_cursor_unref (c);
}

const char*
JSFXPluginUI::get_drop_file (void* user_data, int32_t index)
{
	JSFXPluginUI* self = static_cast<JSFXPluginUI*> (user_data);
	if (index < 0) {
		self->_drops.clear ();
		return 0;
	}
	if ((size_t) index >= self->_drops.size ()) {
		return 0;
	}
	return self->_drops[index].c_str ();
}

void
JSFXPluginUI::canvas_drag_data_received (const Glib::RefPtr<Gdk::DragContext>& ctx, int x, int y, const Gtk::SelectionData& data, guint /*info*/, guint time)
{
	std::vector<std::string> uris = data.get_uris ();
	_drops.clear ();
	for (std::vector<std::string>::const_iterator u = uris.begin (); u != uris.end (); ++u) {
		try {
			_drops.push_back (Glib::filename_from_uri (*u));
		} catch (...) {
		}
	}
	/* the JSFX reads the drop position from mouse_x/mouse_y */
	queue_mouse (0, x, y, 0, 0);
	ctx->drag_finish (!_drops.empty (), false, time);
}

void
JSFXPluginUI::reload_clicked ()
{
	bool ok = _jsfx->reload ();
	_jsfx->Reloaded (ok); /* EMIT SIGNAL */
}

void
JSFXPluginUI::reloaded (bool ok)
{
	if (!ok) {
		return;
	}
	/* the effect was recompiled: attach our framebuffer to the new instance */
	setup_gfx (_width, _height, true);
	if (_visible) {
		start_updating (0);
	}
	_canvas.queue_draw ();
}
