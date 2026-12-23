/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#pragma once

#include <memory>
#include <vector>

#include <ytkmm/menu.h>

#include "temporal/timeline.h"

#include "canvas/fwd.h"

#include "widgets/ardour_button.h"

#include "time_axis_view.h"

namespace ARDOUR {
	class Playlist;
	class Region;
	class Track;
}

namespace ArdourWaveView {
	class WaveView;
}

class RouteTimeAxisView;

/** Artesa: one take of a track, shown as a lane under it. Dragging over the
 * lane puts that part of the take into the comp (the track itself); double
 * click, the whole region. What is in the comp is drawn in the track's
 * colour. */
class TakeLaneView : public TimeAxisView
{
public:
	TakeLaneView (ARDOUR::Session*, PublicEditor&, RouteTimeAxisView& parent, ArdourCanvas::Canvas&,
	              std::shared_ptr<ARDOUR::Track>, std::shared_ptr<ARDOUR::Playlist>);
	~TakeLaneView ();

	std::shared_ptr<ARDOUR::Playlist> lane () const { return _lane; }

	/* TimeAxisView, AxisView */
	std::string name () const;
	std::string state_id () const;
	Gdk::Color  color () const;
	std::shared_ptr<ARDOUR::Stripable>      stripable () const;
	ARDOUR::PresentationInfo const&         presentation_info () const;
	void set_height (uint32_t, TrackHeightMode m = OnlySelf, bool from_idle = false);
	void set_samples_per_pixel (double);
	bool selectable () const { return false; }
	void _get_selectables (Temporal::timepos_t const&, Temporal::timepos_t const&, double, double, std::list<Selectable*>&, bool) {}
	void get_inverted_selectables (Selection&, std::list<Selectable*>&) {}

	void update_chosen (); ///< redraw what is in the comp

protected:
	bool can_edit_name () const { return false; }
	bool controls_ebox_button_press (GdkEventButton*);
	bool controls_ebox_button_release (GdkEventButton*) { return true; }

private:
	struct Item {
		std::shared_ptr<ARDOUR::Region>         region;
		ArdourCanvas::Container*                group;
		ArdourCanvas::Rectangle*                back;
		std::vector<ArdourWaveView::WaveView*>  waves;
		std::vector<ArdourCanvas::Rectangle*>   notes;
	};

	void rebuild ();
	void clear ();
	void layout ();
	bool canvas_event (GdkEvent*);
	void update_drag (GdkEvent*);
	void use_all ();
	void popup_menu (GdkEventButton*, std::shared_ptr<ARDOUR::Region>);
	void rename ();
	void remove ();
	void audition (std::shared_ptr<ARDOUR::Region>);
	std::shared_ptr<ARDOUR::Region> region_at (Temporal::timepos_t const&) const;

	std::shared_ptr<ARDOUR::Track>    _track;
	std::shared_ptr<ARDOUR::Playlist> _lane;

	ArdourCanvas::Rectangle*              _base;
	ArdourCanvas::Container*              _chosen_group;
	std::vector<ArdourCanvas::Rectangle*> _chosen;
	ArdourCanvas::Rectangle*              _drag_rect;
	std::vector<Item>                     _items;

	bool                _dragging;
	double              _drag_x;
	bool                _moved;
	Temporal::timepos_t _drag_start;
	Temporal::timepos_t _drag_a;
	Temporal::timepos_t _drag_b;

	ArdourWidgets::ArdourButton _use_button;
	ArdourWidgets::ArdourButton _remove_button;
	Gtk::Menu*                  _menu;

	PBD::ScopedConnectionList _lane_connections;
	std::vector<std::unique_ptr<PBD::ScopedConnection> > _peak_connections;
	sigc::connection          _color_connection;
};

/** The lanes of a track: creates and removes the TakeLaneViews. */
class TakeLanes : public sigc::trackable
{
public:
	TakeLanes (RouteTimeAxisView&, std::shared_ptr<ARDOUR::Track>, ArdourCanvas::Canvas&);
	~TakeLanes ();

	/** items for the track's context menu */
	static void add_menu_items (Gtk::Menu_Helpers::MenuList&, std::shared_ptr<ARDOUR::Track>);

	/** action: toggle the lanes of the selected tracks */
	static void toggle_selected ();

private:
	void sync ();
	void queue_sync ();
	bool idle ();
	void comp_changed ();
	void connect_comp ();

	RouteTimeAxisView&                          _rtv;
	std::shared_ptr<ARDOUR::Track>              _track;
	ArdourCanvas::Canvas&                       _canvas;
	std::vector<std::shared_ptr<TakeLaneView> > _views;
	bool                                        _need_sync;
	sigc::connection                            _idle;
	PBD::ScopedConnectionList                   _connections;
	PBD::ScopedConnectionList                   _comp_connections;
};
