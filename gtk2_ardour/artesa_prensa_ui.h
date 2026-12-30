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

/* Artesa: the window of Prensa, drawn as in the VST3 */

#ifndef __gtk_ardour_artesa_prensa_ui_h__
#define __gtk_ardour_artesa_prensa_ui_h__

#include <memory>
#include <string>
#include <vector>

#include <cairomm/context.h>

#include <ytkmm/box.h>
#include <ytkmm/drawingarea.h>

#include "ardour/artesa_prensa_plugin.h"

#include "plugin_ui.h"

namespace ARDOUR {
	class AutomationControl;
}

class ArtesaPrensaUI : public PlugUIBase, public Gtk::VBox
{
public:
	ArtesaPrensaUI (std::shared_ptr<ARDOUR::PlugInsertBase>, std::shared_ptr<ARDOUR::ArtesaPrensaPlugin>);
	~ArtesaPrensaUI ();

	gint get_preferred_height ();
	gint get_preferred_width ();
	bool resizable () { return true; }

	void package (Gtk::Window&);
	bool start_updating (GdkEventAny*);
	bool stop_updating (GdkEventAny*);
	void grab_focus ();

private:
	typedef ARDOUR::ArtesaPrensaPlugin   P;
	typedef Cairo::RefPtr<Cairo::Context> C;

	struct Rect {
		double x, y, w, h;
		double right () const { return x + w; }
		double bottom () const { return y + h; }
		double cx () const { return x + w / 2; }
		double cy () const { return y + h / 2; }
		bool   has (double px, double py) const { return px >= x && px < x + w && py >= y && py < y + h; }
		Rect   from_left (double d) const { return { x + d, y, w - d, h }; }
		Rect   grown (double d) const { return { x - d, y - d, w + 2 * d, h + 2 * d }; }
	};
	enum Kind { Segment, Toggle, Drag, Value, ClearIn, ClearOut, Channels, Edit, Copy, Measure };
	enum Align { Left, Centre, Right };
	struct Hit {
		Rect        r;
		Kind        kind;
		std::string id;
		int         i;
	};
	struct Dial {
		const char* label;
		const char* id;
		bool        both_ways;
		std::string value, unit;
	};

	/* events */
	bool tick ();
	bool expose (GdkEventExpose*);
	bool motion (GdkEventMotion*);
	bool leave (GdkEventCrossing*);
	bool button_press (GdkEventButton*);
	bool button_release (GdkEventButton*);
	bool scroll (GdkEventScroll*);
	bool key (GdkEventKey*);
	bool tooltip (int x, int y, bool keyboard, Glib::RefPtr<Gtk::Tooltip> const&);
	void place (double x, double y);
	void hover ();
	void queue (Rect const&);

	/* parameters. Mid/side: `own` gives the id of a control in the bank that is shown */
	std::shared_ptr<ARDOUR::AutomationControl> control (std::string const& id) const;
	float       val (std::string const& id) const;
	std::string print (std::string const& id) const;
	void        set (std::string const& id, float, bool alone = true);
	void        touch (std::string const& id, bool);
	int         mode () const { return lrintf (val ("mode")); }
	bool        limiter () const { return mode () == ARDOUR::ArtesaPrensa::Brickwall; }
	int         channels () const { return limiter () ? 0 : lrintf (val ("chan")); }
	bool        side_shown () const;
	std::string own (std::string const& id) const;
	void        copy_bank (bool to_side);
	bool        side_untouched () const;
	void        pick_channels (int);
	void        begin_typing (Hit const&);
	void        end_typing (bool accept);
	void        end_drag ();

	/* drawing */
	void        header (C const&);
	void        tabs (C const&, Rect);
	void        edit_row (C const&, Rect);
	void        graph (C const&, Rect);
	void        transfer (C const&, Rect);
	void        card (C const&, Rect);
	void        bar (C const&, Rect);
	double      segments (C const&, double x, double y, double h, std::vector<double> const& widths, std::vector<std::string> const& names, std::string const& id, int chosen = -1);
	void        button (C const&, Rect, std::string const& text, std::string const& id, bool danger = false);
	void        toggle (C const&, Rect, std::string const& text, std::string const& id);
	void        dial (C const&, double cx, double cy, Dial const&);
	void        field (C const&, Rect, std::string const& label, std::string const& id);
	void        meter (C const&, Rect, const char* label, const float db[2], float top, bool labels_left, Kind);
	void        lamp (C const&, double x, double y, const char* text, bool on, uint32_t colour);
	void        value_text (C const&, Rect, std::string const& id, std::string const& text, double size, Align);
	void        rounded (C const&, Rect, double radius) const;
	void        fill (C const&, Rect, uint32_t colour, double alpha = 1) const;
	void        box (C const&, Rect, double radius, uint32_t fill, uint32_t border) const;
	void        text (C const&, Rect, std::string const&, double size, bool bold, uint32_t colour, Align) const;
	double      width (C const&, std::string const&, double size, bool bold) const;
	bool        hot (Rect const& r) const { return r.has (_mx, _my); }
	bool        recalc ();
	Hit const*  at (double x, double y, bool wheel = false) const;
	double      graph_height () const { return channels () == ARDOUR::ArtesaPrensa::MidSide ? 170 : 206; }

	std::shared_ptr<ARDOUR::ArtesaPrensaPlugin> _prensa;

	Gtk::HBox        _toolbar;
	Gtk::DrawingArea _canvas;
	double           _ui_scale;
	double           _scale, _x0, _y0; ///< of the drawing in the canvas
	sigc::connection _tick_connection;
	sigc::connection _key_connection[2];

	std::vector<Hit>  _places[8]; ///< where to click, by part of the window
	std::vector<Hit>* _hits;      ///< those of the part that is being drawn
	double            _mx, _my;
	double            _mx_shown, _my_shown;

	std::string _drag;
	float       _drag_position;
	double      _last_y;

	std::string _typing; ///< id of what is being typed, or ""
	std::string _typed;
	bool        _fresh;  ///< the next key replaces it all

	ARDOUR::ArtesaPrensa::Curve* _maths;
	std::vector<float>           _values, _shown_for;
	std::vector<float>           _curve;
	float    _in[2], _out[2], _ms[2], _in_top, _out_top, _key;
	float    _gr, _gr_side, _gr_max, _match, _thd;
	unsigned _measured;
	int      _latency_shown;
	int      _state_shown;
};

#endif
