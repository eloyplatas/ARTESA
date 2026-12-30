/*
 * Copyright (C) 2026 Eloy Platas
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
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
#include <functional>

#include <ydk/gdkkeysyms.h>

#include <glibmm/main.h>

#include <ydkmm/cursor.h>

#include <ytkmm/tooltip.h>
#include <ytkmm/window.h>

#include "ardour/automation_control.h"
#include "ardour/plug_insert_base.h"
#include "ardour/plugin_insert.h"
#include "ardour/session.h"

#include "artesa_prensa_ui.h"
#include "ui_config.h"

#include "pbd/i18n.h"

using namespace ARDOUR;
using std::string;

namespace AP = ARDOUR::ArtesaPrensa;

/* The numbers here are those of Editor.cpp in the VST3 */

static const double W = 960, H = 610, HEAD = 44, BAR = 52;
static const float  FLOOR = -60, TOP = 6;

/* Cincel's palette */
static const uint32_t TEXT = 0xDFE6E9, TEXT2 = 0x9AA5AA, DIM = 0x848F95, FAINT = 0x707A7F, CONTROL = 0x0D1012, HOVER = 0x1A1F22, PANEL = 0x121518,
                      BORDER = 0x2A3135, SUBTLE = 0x20262A, BHOVER = 0x343C40, FACE = 0x15181A, FACELIT = 0x22272A, TRACK = 0x22292D, RIM = 0x0A0C0D,
                      EDGE = 0x30373B, POINTER = 0xEEF2F4, GOOD = 0x5FBF7A, WARN = 0xE3A84B, ACCENT = 0x5CC8EA, AFILL = 0x0F2A33, ABORDER = 0x1D5A6D,
                      DANGER = 0xF0838F, DFILL = 0x2A1215, DBORDER = 0x6A2A31, CLIP = 0xE24B4A, GBG = 0x101316, GLOW = 0x08090A, DBLAB = 0xBFBF00,
                      SIDEC = 0xB79CF5, WHITE = 0xFFFFFF;

static float
db_of (float v)
{
	return v > 1e-7f ? 20 * log10f (v) : -150.f;
}

static string
number (double v, int decimals)
{
	char b[32];
	snprintf (b, sizeof (b), "%.*f", decimals, v);
	for (char* c = b; *c; ++c) {
		if (*c == ',') {
			*c = '.';
		}
	}
	return b;
}

static void
colour (Cairo::RefPtr<Cairo::Context> const& c, uint32_t rgb, double alpha = 1)
{
	c->set_source_rgba (((rgb >> 16) & 255) / 255., ((rgb >> 8) & 255) / 255., (rgb & 255) / 255., alpha);
}

template <class G> static void
stop (G const& g, double at, uint32_t rgb)
{
	g->add_color_stop_rgb (at, ((rgb >> 16) & 255) / 255., ((rgb >> 8) & 255) / 255., (rgb & 255) / 255.);
}

ArtesaPrensaUI::ArtesaPrensaUI (std::shared_ptr<PlugInsertBase> pib, std::shared_ptr<ArtesaPrensaPlugin> prensa)
	: PlugUIBase (pib)
	, _prensa (prensa)
	, _ui_scale (std::max (1.f, UIConfiguration::instance ().get_ui_scale ()))
	, _scale (_ui_scale)
	, _x0 (0)
	, _y0 (0)
	, _hits (_places)
	, _mx (-1)
	, _my (-1)
	, _mx_shown (-1)
	, _my_shown (-1)
	, _drag_position (0)
	, _last_y (0)
	, _fresh (false)
	, _maths (AP::Engine::cpu_ok () ? new AP::Curve : 0)
	, _values (prensa->values ())
	, _in_top (-150)
	, _out_top (-150)
	, _key (-150)
	, _gr (0)
	, _gr_side (0)
	, _gr_max (24)
	, _match (0)
	, _thd (0)
	, _measured (0)
	, _latency_shown (-1)
	, _state_shown (-1)
{
	for (int i = 0; i < 2; ++i) {
		_in[i] = _out[i] = _ms[i] = -150;
	}
	if (P::EnginePtr e = _prensa->engine ()) {
		_measured = e->measured ();
	}

	set_border_width (0);
	set_spacing (0);
	_toolbar.set_spacing (6);
	_toolbar.set_border_width (6);
	add_common_widgets (&_toolbar);

	_canvas.set_size_request (rint (W * .75 * _ui_scale), rint (H * .75 * _ui_scale));
	_canvas.set_can_focus (true);
	_canvas.add_events (Gdk::POINTER_MOTION_MASK | Gdk::BUTTON_PRESS_MASK | Gdk::BUTTON_RELEASE_MASK | Gdk::SCROLL_MASK | Gdk::LEAVE_NOTIFY_MASK);
	_canvas.signal_expose_event ().connect (sigc::mem_fun (*this, &ArtesaPrensaUI::expose));
	_canvas.signal_motion_notify_event ().connect (sigc::mem_fun (*this, &ArtesaPrensaUI::motion));
	_canvas.signal_leave_notify_event ().connect (sigc::mem_fun (*this, &ArtesaPrensaUI::leave));
	_canvas.signal_button_press_event ().connect (sigc::mem_fun (*this, &ArtesaPrensaUI::button_press), false);
	_canvas.signal_button_release_event ().connect (sigc::mem_fun (*this, &ArtesaPrensaUI::button_release), false);
	_canvas.set_has_tooltip (true);
	_canvas.signal_query_tooltip ().connect (sigc::mem_fun (*this, &ArtesaPrensaUI::tooltip));
	_canvas.signal_scroll_event ().connect (sigc::mem_fun (*this, &ArtesaPrensaUI::scroll), false);

	pack_start (_toolbar, false, false);
	pack_start (_canvas, true, true);
	_toolbar.show_all ();
	_canvas.show ();
	recalc ();
}

ArtesaPrensaUI::~ArtesaPrensaUI ()
{
	_tick_connection.disconnect ();
	for (auto& c : _key_connection) {
		c.disconnect ();
	}
	end_drag (); /* closed in the middle of one */
	delete _maths;
}

gint
ArtesaPrensaUI::get_preferred_width ()
{
	return rint (W * _ui_scale);
}

gint
ArtesaPrensaUI::get_preferred_height ()
{
	return rint (H * _ui_scale) + 40;
}

void
ArtesaPrensaUI::package (Gtk::Window& win)
{
	win.set_default_size (get_preferred_width (), get_preferred_height ());
	win.signal_map_event ().connect (sigc::mem_fun (*this, &ArtesaPrensaUI::start_updating));
	win.signal_unmap_event ().connect (sigc::mem_fun (*this, &ArtesaPrensaUI::stop_updating));
	/* before the window looks at its shortcuts */
	_key_connection[0] = win.signal_key_press_event ().connect (sigc::mem_fun (*this, &ArtesaPrensaUI::key), false);
	_key_connection[1] = win.signal_key_release_event ().connect (sigc::mem_fun (*this, &ArtesaPrensaUI::key), false);
}

void
ArtesaPrensaUI::grab_focus ()
{
	_canvas.grab_focus ();
}

bool
ArtesaPrensaUI::start_updating (GdkEventAny*)
{
	if (P::EnginePtr e = _prensa->engine ()) {
		e->meters (); /* what was played with the window closed */
	}
	_tick_connection.disconnect ();
	_tick_connection = Glib::signal_timeout ().connect (sigc::mem_fun (*this, &ArtesaPrensaUI::tick), 33);
	return false;
}

bool
ArtesaPrensaUI::stop_updating (GdkEventAny*)
{
	_tick_connection.disconnect ();
	end_drag ();
	end_typing (false);
	return false;
}

/* ------------------------------------------------------------- parameters */

std::shared_ptr<AutomationControl>
ArtesaPrensaUI::control (string const& id) const
{
	return std::dynamic_pointer_cast<AutomationControl> (_pib->control (Evoral::Parameter (PluginAutomation, 0, AP::find_param (id))));
}

float
ArtesaPrensaUI::val (string const& id) const
{
	return _values[AP::find_param (id)];
}

string
ArtesaPrensaUI::print (string const& id) const
{
	return AP::params ()[AP::find_param (id)].print (val (id));
}

void
ArtesaPrensaUI::touch (string const& id, bool yn)
{
	if (std::shared_ptr<AutomationControl> ac = control (id)) {
		Temporal::timepos_t const when (ac->session ().transport_sample ());
		if (yn) {
			ac->start_touch (when);
		} else {
			ac->stop_touch (when);
		}
	}
}

/** @param alone not in the middle of a drag */
void
ArtesaPrensaUI::set (string const& id, float v, bool alone)
{
	std::shared_ptr<AutomationControl> ac = control (id);
	if (!ac) {
		return;
	}
	if (alone) {
		touch (id, true);
	}
	ac->set_value (v, PBD::Controllable::NoGroup);
	if (alone) {
		touch (id, false);
	}
}

bool
ArtesaPrensaUI::side_shown () const
{
	int const c = channels ();
	return c == AP::OnlySide || (c == AP::MidSide && _prensa->edits_side ());
}

string
ArtesaPrensaUI::own (string const& id) const
{
	return side_shown () && AP::find_param ("s_" + id) >= 0 ? "s_" + id : id;
}

/** The controls of one bank to the other */
void
ArtesaPrensaUI::copy_bank (bool to_side)
{
	for (auto const& p : AP::params ()) {
		if (p.id.compare (0, 2, "s_") != 0) {
			continue;
		}
		string const mid = p.id.substr (2);
		string const from = to_side ? mid : p.id, to = to_side ? p.id : mid;
		if (val (from) != val (to)) {
			set (to, val (from));
		}
	}
}

bool
ArtesaPrensaUI::side_untouched () const
{
	for (auto const& p : AP::params ()) {
		if (p.id.compare (0, 2, "s_") == 0 && fabsf (p.position (val (p.id)) - p.position (p.normal)) > 1e-4f) {
			return false;
		}
	}
	return true;
}

/** Side starts with the settings in use, not with the factory ones, unless it already has its own */
void
ArtesaPrensaUI::pick_channels (int c)
{
	if (channels () == AP::LeftRight && c != AP::LeftRight && side_untouched ()) {
		copy_bank (true);
	}
	set ("chan", c);
}

/* ------------------------------------------------------------------ time */

void
ArtesaPrensaUI::queue (Rect const& r)
{
	int const x = floor (_x0 + r.x * _scale), y = floor (_y0 + r.y * _scale);
	_canvas.queue_draw_area (x, y, ceil (r.w * _scale) + 2, ceil (r.h * _scale) + 2);
}

bool
ArtesaPrensaUI::tick ()
{
	_values = _prensa->values ();

	P::EnginePtr const e (_prensa->engine ());
	bool const         on = e && (!_pi || _pi->enabled ());
	AP::Meters         m  = e ? e->meters () : AP::Meters ();
	auto               fall = [] (float& shown, float now) { shown = std::max (now, shown - 1.2f); };
	for (int i = 0; i < 2; ++i) {
		float const a = db_of (m.in[i]), b = db_of (m.out[i]);
		fall (_in[i], a);
		fall (_out[i], b);
		fall (_ms[i], db_of (m.mid_side[i]));
		_in_top  = std::max (_in_top, a);
		_out_top = std::max (_out_top, b);
	}
	fall (_key, db_of (m.key));
	_gr      = m.reduction > _gr ? m.reduction : _gr + .25f * (m.reduction - _gr);
	_gr_side = m.reduction_side > _gr_side ? m.reduction_side : _gr_side + .25f * (m.reduction_side - _gr_side);
	_match   = m.match;

	bool const lit[2] = { _thd >= 1, _thd >= 3 };
	_thd              = std::max (_thd * .85f, m.distortion[side_shown ()]);

	if (e && e->measured () != _measured) {
		if (e->measured () > _measured) {
			_prensa->match_measured ();
		}
		_measured = e->measured ();
	}

	/* only what moves is drawn again */
	int const latency = _prensa->signal_latency ();
	int const state   = (e ? 1 : 0) + (on ? 2 : 0) + (_prensa->edits_side () ? 4 : 0);
	if (recalc () || latency != _latency_shown || state != _state_shown || _mx != _mx_shown || _my != _my_shown
	    || lit[0] != (_thd >= 1) || lit[1] != (_thd >= 3)) {
		_latency_shown = latency;
		_state_shown   = state;
		_mx_shown      = _mx;
		_my_shown      = _my;
		_canvas.queue_draw ();
	} else if (on) {
		queue ({ 0, HEAD, 58, H - HEAD - BAR });
		queue ({ W - 58, HEAD, 58, H - HEAD - BAR });
		queue ({ 66, HEAD + 54, W - 132, graph_height () });
	}
	return true;
}

/** @return true if something was changed */
bool
ArtesaPrensaUI::recalc ()
{
	std::vector<float> now (_values);
	now.push_back (side_shown ());
	if (now == _shown_for && !_curve.empty ()) {
		return false;
	}
	_shown_for.swap (now);
	int const          n = 121;
	std::vector<float> x (n);
	for (int i = 0; i < n; ++i) {
		x[i] = -60 + .5f * i;
	}
	_curve = x;
	if (_maths) {
		_maths->run (&_values[0], side_shown (), &x[0], &_curve[0], n);
	}
	return true;
}

/* -------------------------------------------------------------- primitives */

void
ArtesaPrensaUI::rounded (C const& c, Rect r, double q) const
{
	c->begin_new_sub_path ();
	c->arc (r.right () - q, r.y + q, q, -M_PI / 2, 0);
	c->arc (r.right () - q, r.bottom () - q, q, 0, M_PI / 2);
	c->arc (r.x + q, r.bottom () - q, q, M_PI / 2, M_PI);
	c->arc (r.x + q, r.y + q, q, M_PI, 3 * M_PI / 2);
	c->close_path ();
}

void
ArtesaPrensaUI::fill (C const& c, Rect r, uint32_t rgb, double alpha) const
{
	colour (c, rgb, alpha);
	c->rectangle (r.x, r.y, r.w, r.h);
	c->fill ();
}

void
ArtesaPrensaUI::box (C const& c, Rect r, double q, uint32_t inside, uint32_t border) const
{
	rounded (c, r, q);
	colour (c, inside);
	c->fill ();
	rounded (c, r.grown (-.5), q);
	colour (c, border);
	c->set_line_width (1);
	c->stroke ();
}

static void
font (Cairo::RefPtr<Cairo::Context> const& c, double size, bool bold)
{
	c->select_font_face ("Liberation Sans", Cairo::FONT_SLANT_NORMAL, bold ? Cairo::FONT_WEIGHT_BOLD : Cairo::FONT_WEIGHT_NORMAL);
	c->set_font_size (size * 1.0133);
}

double
ArtesaPrensaUI::width (C const& c, string const& s, double size, bool bold) const
{
	font (c, size, bold);
	Cairo::TextExtents e;
	c->get_text_extents (s, e);
	return e.x_advance;
}

void
ArtesaPrensaUI::text (C const& c, Rect r, string const& s, double size, bool bold, uint32_t rgb, Align a) const
{
	double const       w = a == Left ? 0 : width (c, s, size, bold);
	Cairo::FontExtents f;
	font (c, size, bold);
	c->get_font_extents (f);
	colour (c, rgb);
	c->move_to (a == Left ? r.x : a == Right ? r.right () - w : r.cx () - w / 2, r.cy () + (f.ascent - f.descent) / 2);
	c->show_text (s);
}

/** A value, or what is being typed in its place */
void
ArtesaPrensaUI::value_text (C const& c, Rect r, string const& id, string const& s, double size, Align a)
{
	if (_typing != id) {
		text (c, r, s, size, true, TEXT, a);
		return;
	}
	Rect const q = { r.x, r.cy () - 11, r.w, 22 };
	box (c, q, 3, CONTROL, ACCENT);
	double const w = width (c, _typed, size, true);
	if (_fresh && !_typed.empty ()) {
		fill (c, { r.cx () - w / 2 - 2, q.y + 3, w + 4, q.h - 6 }, ABORDER);
	}
	text (c, q, _typed, size, true, TEXT, Centre);
	fill (c, { r.cx () + w / 2 + 1, q.y + 4, 1, q.h - 8 }, TEXT);
}

double
ArtesaPrensaUI::segments (C const& c, double x, double y, double h, std::vector<double> const& w, std::vector<string> const& names, string const& id0, int chosen)
{
	string const id  = own (id0);
	double       all = 0;
	for (double a : w) {
		all += a;
	}
	int const sel = chosen >= 0 ? chosen : lrintf (val (id));
	box (c, { x, y, all, h }, 5, CONTROL, BORDER);
	for (int i = 0; i < (int) w.size (); ++i) {
		Rect const r  = { x, y, w[i], h };
		bool const on = i == sel, hv = hot (r);
		if (i && i != sel && i - 1 != sel) {
			fill (c, { x, y + 1, 1, h - 2 }, BORDER);
		}
		if (hv && !on) {
			rounded (c, r.grown (-1), 4);
			colour (c, HOVER);
			c->fill ();
		}
		if (on) {
			box (c, r, 5, AFILL, ABORDER);
		}
		text (c, r, names[i], 13, on, on ? ACCENT : hv ? TEXT : DIM, Centre);
		_hits->push_back ({ r, Segment, id, i });
		x += w[i];
	}
	return x;
}

void
ArtesaPrensaUI::button (C const& c, Rect r, string const& s, string const& id, bool danger)
{
	bool const on = val (id) > .5f, hv = hot (r);
	box (c, r, 5, on ? (danger ? DFILL : AFILL) : hv ? HOVER : CONTROL, on ? (danger ? DBORDER : ABORDER) : hv ? BHOVER : BORDER);
	text (c, r, s, 13, on, on ? (danger ? DANGER : ACCENT) : hv ? TEXT : DIM, Centre);
	_hits->push_back ({ r, Toggle, id, 0 });
}

void
ArtesaPrensaUI::toggle (C const& c, Rect r, string const& s, string const& id0)
{
	string const id = own (id0);
	bool const   on = val (id) > .5f, hv = hot (r);
	box (c, r, r.h / 2, on ? AFILL : hv ? HOVER : CONTROL, on ? ABORDER : BORDER);
	colour (c, on ? ACCENT : EDGE);
	c->arc (r.x + 12, r.cy (), 3, 0, 2 * M_PI);
	c->fill ();
	text (c, r.from_left (14), s, 11, on, on ? ACCENT : hv ? TEXT : DIM, Centre);
	_hits->push_back ({ r, Toggle, id, 0 });
}

void
ArtesaPrensaUI::dial (C const& c, double cx, double cy, Dial const& d)
{
	string const     id = own (d.id);
	AP::Param const& p (AP::params ()[AP::find_param (id)]);
	double const     v = p.position (val (id)), s = 1.22;
	Rect const       area = { cx - 48, cy - 62, 96, 122 };
	text (c, { cx - 60, cy - 62, 120, 14 }, d.label, 11, false, DIM, Centre);
	auto arc = [&] (double a, double b, uint32_t rgb) {
		c->begin_new_sub_path ();
		c->arc (cx, cy, 29 * s, .75 * M_PI + 1.5 * M_PI * a, .75 * M_PI + 1.5 * M_PI * b);
		colour (c, rgb);
		c->set_line_width (2 * s);
		c->stroke ();
	};
	auto disc = [&] (double radius) {
		c->begin_new_sub_path ();
		c->arc (cx, cy, radius * s, 0, 2 * M_PI);
	};
	arc (0, 1, TRACK);
	double const o = d.both_ways ? p.position (p.normal) : 0;
	if (fabs (v - o) > .004) {
		arc (std::min (o, v), std::max (o, v), ACCENT);
	}
	disc (21);
	colour (c, RIM);
	c->fill ();
	Cairo::RefPtr<Cairo::RadialGradient> g = Cairo::RadialGradient::create (cx - 3.2 * s, cy - 5.6 * s, 0, cx - 3.2 * s, cy - 5.6 * s, 21.6 * s);
	stop (g, 0, FACELIT);
	stop (g, 1, FACE);
	disc (20);
	c->set_source (g);
	c->fill ();
	disc (19.5);
	colour (c, hot (area) || _drag == id ? DIM : EDGE);
	c->set_line_width (1);
	c->stroke ();
	double const th = .75 * M_PI + 1.5 * M_PI * v, a = cos (th), b = sin (th);
	for (int shadow = 1; shadow >= 0; --shadow) {
		double const k = shadow ? s : 0;
		c->move_to (cx + 7 * s * a + k, cy + 7 * s * b + k);
		c->line_to (cx + 16 * s * a + k, cy + 16 * s * b + k);
		colour (c, shadow ? 0 : POINTER, shadow ? .6 : 1);
		c->set_line_width ((shadow ? 2.4 : 2) * s);
		c->stroke ();
	}
	string const value = d.value.empty () ? p.print (val (id)) : d.value;
	Rect const   vr    = { cx - 48, cy + 39, 96, 18 };
	if (d.unit.empty () || _typing == id) {
		value_text (c, vr, id, value, 14, Centre);
	} else {
		double const w1 = width (c, value, 14, true), w2 = width (c, d.unit, 12, false), x = cx - (w1 + 5 + w2) / 2;
		text (c, { x, vr.y, w1 + 2, 18 }, value, 14, true, TEXT, Left);
		text (c, { x + w1 + 5, vr.y, w2 + 2, 18 }, d.unit, 12, false, DIM, Left);
	}
	_hits->push_back ({ { area.x, area.y, area.w, area.h - 20 }, Drag, id, 0 });
	_hits->push_back ({ vr, Value, id, 0 });
}

void
ArtesaPrensaUI::field (C const& c, Rect r, string const& label, string const& id)
{
	bool const hv = hot (r) || _drag == id;
	box (c, r, 5, hv ? HOVER : CONTROL, hv ? BHOVER : BORDER);
	double const w = width (c, label, 11, false);
	text (c, { r.x + 10, r.y, w + 4, r.h }, label, 11, false, DIM, Left);
	Rect const v = r.from_left (w + 18);
	value_text (c, _typing == id ? Rect { v.x, v.y, v.w - 4, v.h } : v, id, print (id), 13, Left);
	_hits->push_back ({ r, Drag, id, 0 });
}

void
ArtesaPrensaUI::lamp (C const& c, double x, double y, const char* s, bool on, uint32_t rgb)
{
	if (on) {
		c->arc (x, y, 7, 0, 2 * M_PI);
		colour (c, rgb, .25);
		c->fill ();
	}
	c->arc (x, y, 3.5, 0, 2 * M_PI);
	colour (c, on ? rgb : TRACK);
	c->fill ();
	text (c, { x + 9, y - 8, 70, 16 }, s, 11, false, on ? rgb : FAINT, Left);
}

void
ArtesaPrensaUI::meter (C const& c, Rect r, const char* label, const float db[2], float top, bool left, Kind kind)
{
	text (c, { r.x, r.y, r.w, 26 }, label, 11, true, DIM, Centre);
	double const y0 = r.y + 28, y1 = r.bottom () - 26, bx = left ? r.right () - 26 : r.x + 14;
	auto         y_of = [&] (float d) { return y1 - (std::min (TOP, std::max (FLOOR, d)) - FLOOR) / (TOP - FLOOR) * (y1 - y0); };
	Cairo::RefPtr<Cairo::LinearGradient> g = Cairo::LinearGradient::create (0, y_of (0), 0, y_of (-12));
	stop (g, 0, CLIP);
	stop (g, .25, WARN);
	stop (g, 1, GOOD);
	for (int i = 0; i < 2; ++i) {
		double const x = bx + 7 * i, y = y_of (db[i]);
		fill (c, { x, y0, 5, y1 - y0 }, TRACK);
		if (y < y1 - .5) {
			c->rectangle (x, y, 5, y1 - y);
			c->set_source (g);
			c->fill ();
		}
	}
	fill (c, { bx - 1, floor (y_of (0)), 14, 1 }, WHITE, .35);
	for (int d : { 6, 0, -6, -12, -18, -24, -36, -48, -60 }) {
		text (c, { left ? bx - 30 : bx + 15, y_of (d) - 7, 26, 14 }, (d > 0 ? "+" : "") + std::to_string (d), 10.5, false, DBLAB, left ? Right : Left);
	}
	text (c, { r.x, y1 + 4, r.w, 16 }, top < -99 ? string ("-inf") : number (top, 1), 11, false, top > 0 ? CLIP : DIM, Centre);
	_hits->push_back ({ r, kind, "", 0 });
}

/* ---------------------------------------------------------------- sections */

/* Each part keeps its own list of places to click, so those that are not drawn stay as they were. */

bool
ArtesaPrensaUI::expose (GdkEventExpose* ev)
{
	C            c  = _canvas.get_window ()->create_cairo_context ();
	double const cw = _canvas.get_width (), ch = _canvas.get_height ();
	_scale          = std::min (cw / W, ch / H);
	_x0             = rint ((cw - W * _scale) / 2);
	_y0             = rint ((ch - H * _scale) / 2);

	c->rectangle (ev->area.x, ev->area.y, ev->area.width, ev->area.height);
	c->clip ();
	colour (c, GLOW);
	c->paint ();
	c->translate (_x0, _y0);
	c->scale (_scale, _scale);

	Cairo::RefPtr<Cairo::LinearGradient> g = Cairo::LinearGradient::create (0, HEAD, 0, H - BAR);
	stop (g, 0, GBG);
	stop (g, 1, GLOW);
	c->rectangle (0, 0, W, H);
	c->set_source (g);
	c->fill ();

	Rect const clip = { (ev->area.x - _x0) / _scale, (ev->area.y - _y0) / _scale, ev->area.width / _scale, ev->area.height / _scale };
	size_t     part = 0;
	auto draw = [&] (Rect r, std::function<void (Rect)> what) {
		_hits        = &_places[part++];
		Rect const q = r.grown (4);
		if (q.x >= clip.right () || q.right () <= clip.x || q.y >= clip.bottom () || q.bottom () <= clip.y) {
			return;
		}
		_hits->clear ();
		c->save ();
		what (r);
		c->restore ();
	};

	draw ({ 0, 0, W, HEAD }, [&] (Rect) { header (c); });
	if (!_maths) {
		text (c, { 0, 200, W, 40 }, _("Prensa needs a processor with AVX2 and FMA. The audio passes through untouched."), 15, false, TEXT, Centre);
		return true;
	}
	double const y = HEAD, h = H - HEAD - BAR;
	draw ({ 0, y, 58, h }, [&] (Rect r) { meter (c, r, "IN", _in, _in_top, false, ClearIn); });
	draw ({ W - 58, y, 58, h }, [&] (Rect r) { meter (c, r, "OUT", _out, _out_top, true, ClearOut); });
	Rect const in = { 66, y + 12, W - 132, h - 24 };
	bool const ms = channels () == AP::MidSide;
	draw ({ in.x, in.y, in.w, 32 }, [&] (Rect r) { tabs (c, r); });
	draw ({ in.x, in.y + 42, in.w, graph_height () }, [&] (Rect r) {
		graph (c, { r.x, r.y, r.w - 216, r.h });
		transfer (c, { r.right () - 206, r.y, 206, r.h });
	});
	draw ({ in.x, in.y + 220, in.w, 28 }, [&] (Rect r) { if (ms) { edit_row (c, r); } });
	draw ({ in.x, in.y + 258, in.w, in.h - 258 }, [&] (Rect r) { card (c, r); });
	draw ({ 0, H - BAR, W, BAR }, [&] (Rect r) { bar (c, r); });
	return true;
}

void
ArtesaPrensaUI::header (C const& c)
{
	fill (c, { 0, 0, W, HEAD }, CONTROL);
	fill (c, { 0, HEAD - 1, W, 1 }, SUBTLE);
	double x = 12;
	text (c, { x, 0, 60, HEAD }, "Pren", 20, false, WARN, Left);
	x += width (c, "Pren", 20, false);
	text (c, { x, 0, 60, HEAD }, "sa", 20, true, WARN, Left);
	x += width (c, "sa", 20, true) + 10;
	fill (c, { x, 15, 1, 14 }, BORDER);
	x += 11;
	for (const char* s = "COMPRESSOR"; *s; ++s) {
		string const one (1, *s);
		text (c, { x, 0, 20, HEAD }, one, 11, false, DIM, Left);
		x += width (c, one, 11, false) + 1.4;
	}
	text (c, { 196, 0, 92, HEAD }, "CHANNELS", 11, false, FAINT, Right);
	if (limiter ()) {
		text (c, { 298, 0, 180, HEAD }, "L/R (LIMITER)", 11, false, FAINT, Left);
	} else {
		size_t const n = _hits->size ();
		segments (c, 298, 9, 26, { 48, 48, 48, 48 }, { "L/R", "M/S", "Mid", "Side" }, "chan");
		for (size_t i = n; i < _hits->size (); ++i) {
			(*_hits)[i].kind = Channels;
		}
	}
	double const sx = W - 12 - 4 * 38;
	text (c, { sx - 170, 0, 162, HEAD }, limiter () ? "OVERSAMPLING (NOT USED)" : "OVERSAMPLING", 11, false, FAINT, Right);
	segments (c, sx, 9, 26, { 38, 38, 38, 38 }, { "1x", "2x", "4x", "8x" }, "os");
}

void
ArtesaPrensaUI::tabs (C const& c, Rect r)
{
	static struct {
		int         mode;
		const char* name;
	} const order[] = {
		{ AP::Clean, "Clean" }, { AP::Fet, "FET" }, { AP::Diode, "Diode" }, { AP::Opto, "Opto" }, { AP::VariMu, "Vari-Mu" },
		{ AP::Bus, "Bus" }, { AP::Glue, "Glue" }, { AP::Distressor, "Distressor" }, { AP::Brickwall, "Brickwall" }
	};
	std::vector<string> names;
	int                 sel = 0;
	for (auto const& i : order) {
		if (i.mode == mode ()) {
			sel = names.size ();
		}
		names.push_back (i.name);
	}
	size_t const n = _hits->size ();
	segments (c, r.x, r.y, r.h, std::vector<double> (names.size (), r.w / names.size ()), names, "mode", sel);
	for (size_t i = 0; i < names.size (); ++i) {
		(*_hits)[n + i].i = order[i].mode; /* the place in the window is not the number of the mode */
	}
}

/** Under the graph in M/S: which one the controls show, and copying it to the other */
void
ArtesaPrensaUI::edit_row (C const& c, Rect r)
{
	bool const side = _prensa->edits_side ();
	box (c, { r.x, r.y, 240, r.h }, 5, CONTROL, BORDER);
	for (int i = 0; i < 2; ++i) {
		Rect const q  = { r.x + 120 * i, r.y, 120, r.h };
		bool const on = side == (i == 1), hv = hot (q);
		if (on) {
			box (c, q, 5, AFILL, ABORDER);
		} else if (hv) {
			rounded (c, q.grown (-1), 4);
			colour (c, HOVER);
			c->fill ();
		}
		text (c, q, i ? "Side" : "Mid", 13, on, on ? ACCENT : hv ? TEXT : DIM, Centre);
		_hits->push_back ({ q, Edit, "edit", i });
	}
	Rect const q = { r.x + 250, r.y, 120, r.h };
	box (c, q, 5, hot (q) ? HOVER : CONTROL, hot (q) ? BHOVER : BORDER);
	text (c, q, side ? "Copy to Mid" : "Copy to Side", 13, false, hot (q) ? TEXT : DIM, Centre);
	_hits->push_back ({ q, Copy, "copy", 0 });
	text (c, r.from_left (384), string ("The controls below are ") + (side ? "SIDE" : "MID"), 12, false, FAINT, Left);
}

void
ArtesaPrensaUI::graph (C const& c, Rect r)
{
	box (c, r, 6, PANEL, BORDER);
	Rect const         in = r.grown (-1);
	P::EnginePtr const e (_prensa->engine ());
	int const          n    = (int) in.w - 38;
	unsigned const     last = e ? e->frames () & ~1u : 0; /* two 5 ms frames per pixel, on a grid that does not shimmer */
	double const       y0   = in.bottom ();
	int const          ch   = channels ();
	bool const         two = ch == AP::MidSide, side = ch == AP::OnlySide;
	float const        top  = _gr_max;
	auto               level_y = [&] (float d) { return y0 - std::min (1.f, std::max (0.f, (d + 60) / 66)) * in.h; };
	auto               gr_y    = [&] (float d) { return in.y + 6 + std::min (d, top) / top * (in.h - 14); };

	std::vector<double> level[2], line[2];
	float               worst = 0;
	for (int i = 0; i < n; ++i) {
		float pk[2] = { 0, 0 }, gr[2] = { 0, 0 };
		for (int k = 0; k < 2; ++k) {
			int64_t const j = (int64_t) last - 2 * (n - i) + k;
			if (j < 0) {
				continue;
			}
			AP::Frame const f = e->frame (j);
			pk[0]             = std::max (pk[0], f.in);
			pk[1]             = std::max (pk[1], f.out);
			gr[0]             = std::max (gr[0], f.reduction);
			gr[1]             = std::max (gr[1], f.reduction_side);
		}
		if (side) {
			gr[0] = gr[1];
		}
		worst = std::max (worst, std::max (gr[0], gr[1]));
		for (int k = 0; k < 2; ++k) {
			level[k].push_back (level_y (db_of (pk[k])));
			line[k].push_back (gr_y (gr[k]));
		}
	}
	/* the scale opens for the next frame when the line needs it */
	_gr_max = worst > 47 ? 72 : worst > 23 || (_gr_max > 24 && worst > 21) ? 48 : 24;

	c->save ();
	c->rectangle (in.x, in.y, in.w, in.h);
	c->clip ();
	for (int k = 0; k < 2; ++k) {
		c->move_to (in.x, y0);
		for (int i = 0; i < n; ++i) {
			c->line_to (in.x + i, level[k][i]);
		}
		c->line_to (in.x + n - 1, y0);
		c->close_path ();
		colour (c, k ? ACCENT : 0x30383D, k ? .3 : 1);
		c->fill ();
	}
	c->set_line_width (1.6);
	c->set_line_join (Cairo::LINE_JOIN_BEVEL);
	for (int k = two ? 1 : 0; k >= 0; --k) {
		for (int i = 0; i < n; ++i) {
			c->line_to (in.x + i, line[k][i]);
		}
		colour (c, k ? SIDEC : WARN);
		c->stroke ();
	}
	c->restore ();

	for (int i = 0; i < 5; ++i) {
		int const d = i * (int) top / 4;
		text (c, { in.right () - 34, std::min (in.bottom () - 15, std::max (in.y + 2, gr_y (d) - 7)), 28, 14 }, d ? "-" + std::to_string (d) : string ("0"), 10.5, false, DBLAB, Right);
	}

	if (!e || (_pi && !_pi->enabled ())) {
		text (c, in, _("Off. Turn it on with the bypass button above, on the right"), 13, false, DIM, Centre);
		return;
	}

	bool const match = val ("match") > .5f, no_key = val ("ext") > .5f && !limiter () && _key < -90;
	double     ty = in.y + 46;
	auto       db = [] (float v) { return (v > .05f ? "-" : "") + number (v, 1); };
	rounded (c, { in.x + 4, in.y + 4, two ? 172. : no_key ? 150. : match ? 128. : 104., 44. + (match ? 38 : 0) + (no_key ? 14 : 0) }, 5);
	colour (c, PANEL, .82);
	c->fill ();
	text (c, { in.x + 10, in.y + 7, 120, 14 }, "GAIN REDUCTION", 10.5, false, WARN, Left);
	if (two) {
		for (int i = 0; i < 2; ++i) {
			double const x = in.x + 10 + 82 * i;
			text (c, { x, in.y + 21, 14, 26 }, i ? "S" : "M", 13, true, i ? SIDEC : WARN, Left);
			text (c, { x + 15, in.y + 20, 66, 26 }, db (i ? _gr_side : _gr), 20, true, TEXT, Left);
		}
	} else {
		text (c, { in.x + 10, in.y + 20, 130, 26 }, db (side ? _gr_side : _gr) + " dB", 20, true, TEXT, Left);
	}
	if (no_key) {
		text (c, { in.x + 10, ty, 160, 14 }, "NO EXTERNAL SIGNAL", 10.5, false, WARN, Left);
		ty += 14;
	}
	if (match) {
		double const left  = e->measuring ();
		bool const   stale = e->match_stale (&_values[0]), limit = fabsf (_match) > 47.9f;
		string const s     = left > 2.99 ? string ("WAITING FOR SOUND")
		                     : left > 0  ? "MEASURING " + number (left, 1) + " s"
		                     : limit     ? string ("MATCH AT ITS LIMIT")
		                                 : string ("MATCH ") + (_match > 0 ? "+" : "") + number (_match, 1) + " dB";
		text (c, { in.x + 10, ty, 160, 14 }, s, 10.5, false, limit || left > 0 ? WARN : ACCENT, Left);
		if (left <= 0) {
			Rect const q = { in.x + 9, ty + 17, 114, 18 };
			box (c, q, 4, hot (q) ? HOVER : CONTROL, stale ? 0xA47C3D : hot (q) ? BHOVER : BORDER);
			text (c, q, stale ? "Changed: measure" : "Measure again", 11, false, stale ? WARN : hot (q) ? TEXT : DIM, Centre);
			_hits->push_back ({ q, Measure, "measure", 0 });
		}
	}
}

void
ArtesaPrensaUI::transfer (C const& c, Rect r)
{
	box (c, r, 6, PANEL, BORDER);
	Rect const in = r.grown (-1);
	auto       X  = [&] (double d) { return in.x + (d + 60) / 60 * in.w; };
	auto       Y  = [&] (double d) { return in.bottom () - (d + 60) / 60 * in.h; };
	c->save ();
	c->rectangle (in.x, in.y, in.w, in.h);
	c->clip ();
	c->move_to (X (-60), Y (-60));
	c->line_to (X (0), Y (0));
	colour (c, WHITE, .1);
	c->set_line_width (1);
	c->stroke ();
	fill (c, { floor (X (val (limiter () ? string ("bw_thr") : own ("thr")))), in.y, 1, in.h }, WARN, .55);
	for (size_t i = 0; i < _curve.size (); ++i) {
		c->line_to (X (-60 + .5 * i), Y (std::max (_curve[i], -70.f)));
	}
	colour (c, WHITE);
	c->set_line_width (1.8);
	c->set_line_join (Cairo::LINE_JOIN_ROUND);
	c->stroke ();
	float const l = std::min (0.f, val ("ext") > .5f && !limiter () ? _key : channels () ? _ms[side_shown ()] : std::max (_in[0], _in[1]));
	if (l > -60) {
		float const  q = (l + 60) * 2;
		size_t const i = q;
		float const  y = i + 1 < _curve.size () ? _curve[i] + (q - i) * (_curve[i + 1] - _curve[i]) : _curve.back ();
		c->arc (X (l), Y (y), 7.5, 0, 2 * M_PI);
		colour (c, ACCENT, .3);
		c->fill ();
		c->arc (X (l), Y (y), 3.5, 0, 2 * M_PI);
		colour (c, ACCENT);
		c->fill ();
	}
	c->restore ();
	text (c, { in.x + 8, in.y + 7, 60, 14 }, "OUT", 10.5, false, FAINT, Left);
	text (c, { in.right () - 40, in.bottom () - 20, 32, 14 }, "IN", 10.5, false, FAINT, Right);
}

void
ArtesaPrensaUI::card (C const& c, Rect r)
{
	rounded (c, { r.x - 2, r.y + 1, r.w + 4, r.h + 4 }, 8);
	colour (c, 0, .35);
	c->fill ();
	box (c, r, 6, PANEL, BORDER);
	double const x0 = r.x + 16, right = r.right () - 16, h = 28, LX = 84;
	double       y = r.y + 14;
	int const    m = mode ();

	auto label = [&] (double x, const char* s) { text (c, { x, y, 90, h }, s, 12, false, TEXT2, Left); };
	auto rep   = [] (int n, double w) { return std::vector<double> (n, w); };

	std::vector<Dial> d;
	Dial const        thr = { "THRESHOLD", "thr", false, "", "" }, drv = { "DRIVE", "drive", true, "", "" }, mk = { "MAKEUP", "makeup", true, "", "" };

	switch (m) {
		case AP::Clean:
			label (x0, "DETECTOR");
			segments (c, x0 + LX, y, h, rep (3, 90), { "Peak", "RMS", "Peak + RMS" }, "cl_det");
			toggle (c, { right - 126, y + 3, 126, 22 }, "AUTO RELEASE", "cl_auto");
			d = { thr, { "RATIO", "cl_ratio", false, "", "" }, { "ATTACK", "cl_atk", false, "", "" }, { "RELEASE", "cl_rel", false, "", "" },
			      { "HOLD", "cl_hold", false, "", "" }, { "KNEE", "cl_knee", false, "", "" }, mk };
			break;
		case AP::Fet:
			label (x0, "RATIO");
			segments (c, x0 + LX, y, h, rep (5, 62), { "4", "8", "12", "20", "All" }, "fet_ratio");
			toggle (c, { right - 150, y + 3, 150, 22 }, "PROGRAM RELEASE", "fet_auto");
			d = { thr, { "ATTACK", "fet_atk", false, "", "" }, { "RELEASE", "fet_rel", false, "", "" }, drv, mk };
			break;
		case AP::Diode:
			label (x0, "RATIO");
			segments (c, x0 + LX, y, h, rep (5, 62), { "1.5", "2", "3", "4", "6" }, "di_ratio");
			label (right - 200, "ATTACK");
			segments (c, right - 132, y, h, rep (2, 66), { "Fast", "Slow" }, "di_atk");
			y += 36;
			label (x0, "RELEASE");
			segments (c, x0 + LX, y, h, rep (6, 62), { "0.1 s", "0.4 s", "0.8 s", "1.5 s", "Auto 1", "Auto 2" }, "di_rel");
			d = { thr, drv, mk };
			break;
		case AP::Opto:
			label (x0, "MODE");
			segments (c, x0 + LX, y, h, rep (2, 95), { "Compress", "Limit" }, "op_mode");
			label (right - 300, "CELL");
			segments (c, right - 246, y, h, rep (3, 82), { "Fast", "Medium", "Slow" }, "op_cell");
			d = { thr, { "HF EMPHASIS", "op_emph", false, "", "" }, drv, mk };
			break;
		case AP::Bus:
			label (x0, "RATIO");
			segments (c, x0 + LX, y, h, rep (3, 62), { "2", "4", "10" }, "bus_ratio");
			label (right - 384, "ATTACK");
			segments (c, right - 312, y, h, rep (6, 52), { "0.1", "0.3", "1", "3", "10", "30" }, "bus_atk");
			y += 36;
			label (x0, "RELEASE");
			segments (c, x0 + LX, y, h, rep (5, 62), { "0.1 s", "0.3 s", "0.6 s", "1.2 s", "Auto" }, "bus_rel");
			d = { thr, drv, mk };
			break;
		case AP::Distressor: {
			label (x0, "RATIO");
			segments (c, x0 + LX, y, h, { 58, 58, 58, 58, 58, 82, 58, 74, 82 }, { "1:1", "2:1", "3:1", "4:1", "6:1", "10 Opto", "20:1", "Nuke", "British" }, "ds_ratio");
			y += 36;
			label (x0, "DETECTOR");
			toggle (c, { x0 + LX, y + 3, 64, 22 }, "HP", "ds_dhp");
			toggle (c, { x0 + LX + 72, y + 3, 76, 22 }, "BAND", "ds_dband");
			label (x0 + 262, "AUDIO");
			double const e = segments (c, x0 + 314, y, h, rep (3, 72), { "Clean", "Dist 2", "Dist 3" }, "ds_dist");
			toggle (c, { e + 10, y + 3, 64, 22 }, "HP", "ds_ahp");
			lamp (c, right - 146, y + 14, "1%", _thd >= 1, GOOD);
			lamp (c, right - 88, y + 14, "REDLINE", _thd >= 3, CLIP);
			float const atk = val (own ("ds_atk")), rel = val (own ("ds_rel"));
			double      a, b;
			AP::distressor_times (atk, rel, lrintf (val (own ("ds_ratio"))), a, b);
			auto time = [] (double v) {
				return v < 1 ? number (v * 1000, 0) + " us" : v < 10 ? number (v, 1) + " ms" : v < 1000 ? number (v, 0) + " ms" : number (v / 1000, 1) + " s";
			};
			d = { thr, { "ATTACK", "ds_atk", false, number (atk, 1), time (a) }, { "RELEASE", "ds_rel", false, number (rel, 1), b > 0 ? time (b) : string ("varies") }, drv, mk };
			break;
		}
		case AP::VariMu:
			label (x0, "TIME");
			segments (c, x0 + LX, y, h, { 62, 62, 62, 62, 80, 100 }, { "0.3 s", "0.8 s", "2 s", "5 s", "2-10 s", "0.3-25 s" }, "mu_time");
			d = { thr, { "KNEE", "mu_knee", false, "", "" }, drv, mk };
			break;
		case AP::Glue:
			d = { thr, { "RATIO", "gl_ratio", false, "", "" }, { "SPEED", "gl_speed", false, "", "" }, mk };
			break;
		case AP::Brickwall:
			label (x0, "DETECTOR");
			segments (c, x0 + LX, y, h, rep (2, 95), { "Sample", "True peak" }, "bw_det");
			toggle (c, { right - 126, y + 3, 126, 22 }, "AUTO RELEASE", "bw_auto");
			d = { { "THRESHOLD", "bw_thr", false, "", "" }, { "CEILING", "bw_ceil", false, "", "" }, { "LOOKAHEAD", "bw_look", false, "", "" }, { "RELEASE", "bw_rel", false, "", "" } };
			break;
		default:
			break;
	}
	double const top = y + h, cy = top + (r.bottom () - top) / 2 + 3, u = std::min (140., (r.w - 20) / d.size ()), sx = r.cx () - u * d.size () / 2;
	for (size_t i = 0; i < d.size (); ++i) {
		dial (c, sx + u * (i + .5), cy, d[i]);
	}
}

void
ArtesaPrensaUI::bar (C const& c, Rect r)
{
	fill (c, r, CONTROL);
	fill (c, { r.x, r.y, r.w, 1 }, SUBTLE);
	double const y = r.y + 11, h = 30;
	bool const   bw = limiter ();
	if (!bw) {
		field (c, { 10, y, 110, h }, "MIX", "mix");
		field (c, { 126, y, 116, h }, "SC HPF", "schpf");
		field (c, { 248, y, 126, h }, "SC LPF", "sclpf");
		button (c, { 380, y, 60, h }, "Ext", "ext");
		button (c, { 446, y, 66, h }, "Listen", "listen");
	}
	if (!channels ()) {
		button (c, { bw ? 10. : 518., y, 54, h }, "Link", "link");
	}
	button (c, { W - 246, y, 76, h }, "Match", "match");
	button (c, { W - 162, y, 68, h }, "Delta", "delta");
	button (c, { W - 86, y, 76, h }, "Bypass", "bypass", true);
	text (c, { 578, y, 130, h }, "Latency " + std::to_string (_prensa->signal_latency ()) + " samples", 12, false, FAINT, Centre);
}

/* ------------------------------------------------------------------- mouse */

ArtesaPrensaUI::Hit const*
ArtesaPrensaUI::at (double x, double y, bool wheel) const
{
	for (auto const& part : _places) {
		for (auto i = part.rbegin (); i != part.rend (); ++i) {
			if (i->r.has (x, y) && (!wheel || i->kind == Drag || i->kind == Value)) {
				return &*i;
			}
		}
	}
	return 0;
}

void
ArtesaPrensaUI::place (double x, double y)
{
	_mx = (x - _x0) / _scale;
	_my = (y - _y0) / _scale;
}

void
ArtesaPrensaUI::hover ()
{
	Hit const* h = at (_mx, _my);
	GdkCursorType const k = !h || h->kind == ClearIn || h->kind == ClearOut ? GDK_LEFT_PTR : h->kind == Drag ? GDK_SB_V_DOUBLE_ARROW : h->kind == Value ? GDK_XTERM : GDK_HAND2;
	if (Glib::RefPtr<Gdk::Window> w = _canvas.get_window ()) {
		w->set_cursor (Gdk::Cursor (Gdk::CursorType (k)));
	}
}

/** Next to the control, not under the whole drawing */
bool
ArtesaPrensaUI::tooltip (int x, int y, bool, Glib::RefPtr<Gtk::Tooltip> const& tip)
{
	place (x, y);
	Hit const* h = at (_mx, _my);
	string     t = h ? AP::help (h->id) : "";
	if (t.empty () || !_drag.empty () || !_typing.empty ()) {
		return false;
	}
	/* lines of some 60 letters */
	size_t line = 0;
	for (size_t i = 0; i < t.size (); ++i) {
		if (t[i] == ' ' && i - line > 55) {
			t[i] = '\n';
			line = i;
		}
	}
	tip->set_text (t);
	tip->set_tip_area (Gdk::Rectangle (_x0 + h->r.x * _scale, _y0 + h->r.y * _scale, h->r.w * _scale, h->r.h * _scale));
	return true;
}

bool
ArtesaPrensaUI::motion (GdkEventMotion* ev)
{
	place (ev->x, ev->y);
	if (_drag.empty ()) {
		hover ();
		return true;
	}
	AP::Param const& p (AP::params ()[AP::find_param (_drag)]);
	_drag_position = std::min (1., std::max (0., _drag_position + (_last_y - ev->y) / _scale / (ev->state & GDK_SHIFT_MASK ? 1600 : 200)));
	_last_y        = ev->y;
	set (_drag, p.value (_drag_position), false);
	return true;
}

bool
ArtesaPrensaUI::leave (GdkEventCrossing*)
{
	if (_drag.empty ()) {
		_mx = _my = -1;
	}
	return false;
}

bool
ArtesaPrensaUI::button_press (GdkEventButton* ev)
{
	if (ev->button != 1 && ev->button != 3) {
		return false;
	}
	_canvas.grab_focus ();
	_values = _prensa->values ();
	place (ev->x, ev->y);
	Hit const* q = at (_mx, _my);

	if (ev->type == GDK_2BUTTON_PRESS) {
		if (q && q->kind == Drag) {
			end_drag ();
			set (q->id, AP::params ()[AP::find_param (q->id)].normal);
		}
		return true;
	}
	if (ev->type != GDK_BUTTON_PRESS) {
		return true;
	}
	end_typing (true);
	if (!q) {
		return true;
	}
	Hit const h (*q);
	switch (h.kind) {
		case Channels:
			pick_channels (h.i);
			break;
		case Edit:
			_prensa->edit_side (h.i == 1);
			break;
		case Copy:
			copy_bank (!_prensa->edits_side ());
			break;
		case Measure:
			if (P::EnginePtr e = _prensa->engine ()) {
				e->measure_match ();
			}
			break;
		case ClearIn:
			_in_top = -150;
			_canvas.queue_draw ();
			break;
		case ClearOut:
			_out_top = -150;
			_canvas.queue_draw ();
			break;
		case Segment:
			set (h.id, h.i);
			break;
		case Toggle:
			set (h.id, val (h.id) > .5f ? 0 : 1);
			break;
		case Value:
			begin_typing (h);
			break;
		case Drag:
			if (ev->button == 3) {
				begin_typing (h);
			} else if (ev->state & GDK_CONTROL_MASK) {
				set (h.id, AP::params ()[AP::find_param (h.id)].normal);
			} else {
				_drag          = h.id;
				_drag_position = AP::params ()[AP::find_param (h.id)].position (val (h.id));
				_last_y        = ev->y;
				touch (_drag, true);
			}
			break;
	}
	return true;
}

void
ArtesaPrensaUI::end_drag ()
{
	if (!_drag.empty ()) {
		touch (_drag, false);
		_drag.clear ();
	}
}

bool
ArtesaPrensaUI::button_release (GdkEventButton* ev)
{
	if (ev->button == 1) {
		end_drag ();
		place (ev->x, ev->y);
		hover ();
	}
	return true;
}

bool
ArtesaPrensaUI::scroll (GdkEventScroll* ev)
{
	if (ev->direction != GDK_SCROLL_UP && ev->direction != GDK_SCROLL_DOWN) {
		return false;
	}
	place (ev->x, ev->y);
	Hit const* h = at (_mx, _my, true);
	if (!h || !_drag.empty ()) {
		return true;
	}
	AP::Param const& p (AP::params ()[AP::find_param (h->id)]);
	float const      by = (ev->state & GDK_SHIFT_MASK ? .0025f : .02f) * (ev->direction == GDK_SCROLL_UP ? 1 : -1);
	set (h->id, p.value (p.position (_prensa->get_parameter (AP::find_param (h->id))) + by));
	return true;
}

/* ------------------------------------------------------------------ typing */

void
ArtesaPrensaUI::begin_typing (Hit const& h)
{
	_typing = h.id;
	_typed  = print (h.id);
	_fresh  = true;
	_canvas.queue_draw ();
}

/** Clicking elsewhere accepts what was typed, as Enter does; only Escape throws it away */
void
ArtesaPrensaUI::end_typing (bool accept)
{
	if (_typing.empty ()) {
		return;
	}
	string const id = _typing;
	_typing.clear ();
	float v;
	if (accept && !_fresh && AP::params ()[AP::find_param (id)].parse (_typed, v)) {
		set (id, v);
	}
	_canvas.queue_draw ();
}

bool
ArtesaPrensaUI::key (GdkEventKey* ev)
{
	if (_typing.empty ()) {
		return false;
	}
	if (ev->type != GDK_KEY_PRESS) {
		return true;
	}
	switch (ev->keyval) {
		case GDK_KEY_Return:
		case GDK_KEY_KP_Enter:
			end_typing (true);
			return true;
		case GDK_KEY_Escape:
			end_typing (false);
			return true;
		case GDK_KEY_BackSpace:
		case GDK_KEY_Delete:
			if (_fresh) {
				_typed.clear ();
			} else if (!_typed.empty ()) {
				_typed.erase (_typed.size () - 1);
			}
			_fresh = false;
			break;
		default: {
			/* the decimal key of the keypad gives a comma or a point */
			guint32 const u = gdk_keyval_to_unicode (ev->keyval);
			if (u < 32 || u > 126 || (ev->state & (GDK_CONTROL_MASK | GDK_MOD1_MASK))) {
				return true;
			}
			if (_fresh) {
				_typed.clear ();
			}
			_fresh = false;
			if (_typed.size () < 12) {
				_typed += (char) u;
			}
			break;
		}
	}
	_canvas.queue_draw ();
	return true;
}
