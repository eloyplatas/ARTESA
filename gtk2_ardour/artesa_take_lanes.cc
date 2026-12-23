/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#include <algorithm>
#include <cmath>

#include <glibmm/main.h>

#include "pbd/compose.h"
#include "pbd/unwind.h"

#include "ardour/artesa_comp.h"
#include "ardour/audioregion.h"
#include "ardour/audiosource.h"
#include "ardour/midi_model.h"
#include "ardour/midi_region.h"
#include "ardour/playlist.h"
#include "ardour/session.h"
#include "ardour/session_playlists.h"
#include "ardour/track.h"

#include "canvas/canvas.h"
#include "canvas/container.h"
#include "canvas/rectangle.h"

#include "gtkmm2ext/colors.h"
#include "gtkmm2ext/keyboard.h"
#include "gtkmm2ext/rgb_macros.h"

#include "waveview/wave_view.h"

#include "widgets/prompter.h"
#include "widgets/tooltips.h"

#include "ardour_message.h"
#include "artesa_remote.h"
#include "artesa_take_lanes.h"
#include "gui_thread.h"
#include "public_editor.h"
#include "route_time_axis.h"
#include "selection.h"
#include "ui_config.h"
#include "utils.h"

#include "pbd/i18n.h"

using namespace ARDOUR;
using namespace ArdourWidgets;
using std::shared_ptr;
using std::string;
using Temporal::timepos_t;

namespace {

/** exclusive end */
timepos_t
end_of (shared_ptr<Region> const& r)
{
	return r->position () + r->length ();
}

Gtkmm2ext::Color
with_alpha (Gtkmm2ext::Color c, double a)
{
	return UINT_RGBA_CHANGE_A (c, (uint32_t)(a * 255));
}

} // namespace

/* ------------------------------------------------------------ TakeLaneView */

TakeLaneView::TakeLaneView (Session* s, PublicEditor& e, RouteTimeAxisView& p, ArdourCanvas::Canvas& canvas,
                            shared_ptr<Track> t, shared_ptr<Playlist> pl)
	: SessionHandlePtr (s)
	, TimeAxisView (s, e, &p, canvas)
	, _track (t)
	, _lane (pl)
	, _base (new ArdourCanvas::Rectangle (_canvas_display))
	, _chosen_group (0)
	, _drag_rect (0)
	, _dragging (false)
	, _drag_x (0)
	, _moved (false)
	, _menu (0)
{
	_base->set_x1 (ArdourCanvas::COORD_MAX);
	_base->set_outline (false);
	_base->set_fill_color (UIConfiguration::instance ().color_mod ("audio automation track fill", "automation track fill"));
	_base->Event.connect (sigc::mem_fun (*this, &TakeLaneView::canvas_event));

	_chosen_group = new ArdourCanvas::Container (_canvas_display);
	_drag_rect    = new ArdourCanvas::Rectangle (_canvas_display);
	_drag_rect->set_fill_color (0xffffff40);
	_drag_rect->set_outline_color (0xffffffc0);
	_drag_rect->set_ignore_events (true);
	_drag_rect->hide ();

	/* header: name, "use", remove */
	if (name_label.get_parent ()) {
		name_label.get_parent ()->remove (name_label);
	}
	name_label.set_text (pl->name ());
	name_label.set_alignment (Gtk::ALIGN_START, Gtk::ALIGN_CENTER);
	name_label.set_name (X_("TrackParameterName"));
	name_label.set_ellipsize (Pango::ELLIPSIZE_MIDDLE);
	name_label.set_size_request (floor (60.0 * UIConfiguration::instance ().get_ui_scale ()), -1);
	set_tooltip (name_label, "");

	_use_button.set_text (_("Use"));
	_use_button.set_name ("route button");
	_use_button.set_can_focus (false);
	_remove_button.set_icon (ArdourIcon::CloseCross);
	_remove_button.set_tweaks (ArdourButton::TrackHeader);
	_remove_button.set_name ("route button");
	_remove_button.set_can_focus (false);
	set_tooltip (_use_button, _("Put this whole take in the comp"));
	set_tooltip (_remove_button, _("Remove this take"));
	set_tooltip (controls_ebox, string_compose (_("%1\nDrag over the lane to use that part of the take. Double-click to use a whole region. Right-click for more."), pl->name ()));

	controls_table.set_no_show_all ();
	controls_table.set_border_width (0);
	controls_table.attach (_remove_button, 1, 2, 0, 1, Gtk::SHRINK, Gtk::SHRINK, 0, 0);
	controls_table.attach (name_label, 2, 3, 0, 1, Gtk::FILL | Gtk::EXPAND, Gtk::FILL | Gtk::EXPAND, 2, 0);
	controls_table.attach (_use_button, 3, 4, 0, 1, Gtk::SHRINK, Gtk::SHRINK, 2, 0);
	name_label.show ();
	_use_button.show ();
	_remove_button.show ();
	controls_table.show_all ();

	controls_base_selected_name   = X_("AutomationTrackControlsBaseSelected");
	controls_base_unselected_name = X_("AutomationTrackControlsBase");
	controls_ebox.set_name (controls_base_unselected_name);
	time_axis_frame.set_name (controls_base_unselected_name);

	_use_button.signal_clicked.connect (sigc::mem_fun (*this, &TakeLaneView::use_all));
	/* removing the take deletes this view: not from its own button's signal */
	_remove_button.signal_clicked.connect ([this] () { Glib::signal_idle ().connect_once (sigc::mem_fun (*this, &TakeLaneView::remove)); });

	uint32_t h;
	set_height (get_gui_property ("height", h) ? h : preset_height (HeightSmall));
	set_marked_for_display (true);

	_lane->ContentsChanged.connect (_lane_connections, invalidator (*this), std::bind (&TakeLaneView::rebuild, this), gui_context ());
	_lane->NameChanged.connect (_lane_connections, invalidator (*this), [this] () { name_label.set_text (_lane->name ()); }, gui_context ());
	_track->presentation_info ().PropertyChanged.connect (_lane_connections, invalidator (*this), [this] (PBD::PropertyChange const& c) {
		if (c.contains (Properties::color)) {
			rebuild ();
		}
	}, gui_context ());
	_track->route_group_changed.connect (_lane_connections, invalidator (*this), std::bind (&TakeLaneView::rebuild, this), gui_context ());
	_color_connection = UIConfiguration::instance ().ColorsChanged.connect (sigc::mem_fun (*this, &TakeLaneView::rebuild));

	rebuild ();
}

TakeLaneView::~TakeLaneView ()
{
	_color_connection.disconnect ();
	_lane_connections.drop_connections ();
	clear ();
	delete _menu;
	CatchDeletion (this);
}

string
TakeLaneView::name () const
{
	return _lane->name ();
}

string
TakeLaneView::state_id () const
{
	return string_compose ("takelane %1", _lane->id ().to_s ());
}

Gdk::Color
TakeLaneView::color () const
{
	return parent ? parent->color () : Gtkmm2ext::gdk_color_from_rgba (_track->presentation_info ().color ()); /* of the group, if it shares it */
}

shared_ptr<Stripable>
TakeLaneView::stripable () const
{
	return _track;
}

PresentationInfo const&
TakeLaneView::presentation_info () const
{
	return _track->presentation_info ();
}

void
TakeLaneView::clear ()
{
	_peak_connections.clear ();
	for (auto& i : _items) {
		delete i.group; /* and what is in it */
	}
	_items.clear ();
}

void
TakeLaneView::rebuild ()
{
	clear ();

	Gtkmm2ext::Color const c = Gtkmm2ext::gdk_color_to_rgba (color ());
	std::vector<shared_ptr<Region> > regions;
	_lane->foreach_region ([&regions] (shared_ptr<Region> r) { regions.push_back (r); });
	std::stable_sort (regions.begin (), regions.end (), [] (shared_ptr<Region> const& a, shared_ptr<Region> const& b) { return a->layer () < b->layer (); });

	for (auto const& r : regions) {
		Item i;
		i.region = r;
		i.group  = new ArdourCanvas::Container (_canvas_display);
		i.group->set_ignore_events (true);
		i.back = new ArdourCanvas::Rectangle (i.group);
		i.back->set_fill_color (with_alpha (c, 0.18));
		i.back->set_outline_color (with_alpha (c, 0.7));

		if (shared_ptr<AudioRegion> ar = std::dynamic_pointer_cast<AudioRegion> (r)) {
			bool ready = true;
			for (uint32_t n = 0; n < ar->n_channels (); ++n) {
				PBD::ScopedConnection* pc = 0;
				if (!ar->audio_source (n)->peaks_ready ([this] () { Gtkmm2ext::UI::instance ()->call_slot (invalidator (*this), std::bind (&TakeLaneView::rebuild, this)); }, &pc, gui_context ())) {
					ready = false;
					if (pc) {
						_peak_connections.push_back (std::unique_ptr<PBD::ScopedConnection> (pc));
					}
				}
			}
			for (uint32_t n = 0; ready && n < std::min<uint32_t> (2, ar->n_channels ()); ++n) {
				ArdourWaveView::WaveView* w = new ArdourWaveView::WaveView (i.group, ar);
				w->set_channel (n);
				w->set_show_zero_line (false);
				w->set_fill_color (UIConfiguration::instance ().color ("waveform fill"));
				w->set_outline_color (UIConfiguration::instance ().color ("waveform outline"));
				w->set_clip_color (UIConfiguration::instance ().color ("waveform outline"));
				w->set_logscaled (UIConfiguration::instance ().get_waveform_scale () == ARDOUR::Logarithmic);
				w->set_ignore_events (true);
				i.waves.push_back (w);
			}
		} else if (shared_ptr<MidiRegion> mr = std::dynamic_pointer_cast<MidiRegion> (r)) {
			if (mr->model ()) {
				MidiModel::ReadLock lm (mr->model ()->read_lock ());
				for (auto const& n : mr->model ()->notes ()) {
					if (n->time () < mr->start ().beats () || !(n->time () < mr->start ().beats () + mr->length ().beats ()) || i.notes.size () > 4000) {
						continue;
					}
					ArdourCanvas::Rectangle* x = new ArdourCanvas::Rectangle (i.group);
					x->set_outline (false);
					x->set_fill_color (UIConfiguration::instance ().color ("waveform fill"));
					i.notes.push_back (x);
				}
			}
		}
		_items.push_back (i);
	}

	_drag_rect->raise_to_top ();
	layout ();
	update_chosen ();
}

void
TakeLaneView::layout ()
{
	double const h   = std::max<double> (4, height - 2);
	double const spp = _editor.get_current_zoom ();

	_base->set_y1 (height);

	for (auto& i : _items) {
		double const x = _editor.time_to_pixel (i.region->position ());
		double const w = std::max (1.0, _editor.time_to_pixel (end_of (i.region)) - x);
		i.group->set_position (ArdourCanvas::Duple (x, 1));
		i.back->set (ArdourCanvas::Rect (0, 0, w, h));

		double const ch = h / std::max<size_t> (1, i.waves.size ());
		for (size_t n = 0; n < i.waves.size (); ++n) {
			i.waves[n]->set_y_position (n * ch);
			i.waves[n]->set_height (ch);
			i.waves[n]->set_samples_per_pixel (spp);
		}

		if (!i.notes.empty ()) {
			shared_ptr<MidiRegion> mr = std::dynamic_pointer_cast<MidiRegion> (i.region);
			MidiModel::ReadLock    lm (mr->model ()->read_lock ());
			int                    lo = 127, hi = 0;
			for (auto const& n : mr->model ()->notes ()) {
				lo = std::min<int> (lo, n->note ());
				hi = std::max<int> (hi, n->note ());
			}
			hi               = std::max (hi, lo + 11);
			double const nh  = (h - 4) / (hi - lo + 1);
			size_t       k   = 0;
			for (auto const& n : mr->model ()->notes ()) {
				if (n->time () < mr->start ().beats () || !(n->time () < mr->start ().beats () + mr->length ().beats ())) {
					continue;
				}
				if (k >= i.notes.size ()) {
					break;
				}
				double const a = _editor.time_to_pixel (mr->source_beats_to_absolute_time (n->time ())) - x;
				double const b = std::min (w, _editor.time_to_pixel (mr->source_beats_to_absolute_time (n->end_time ())) - x);
				double const y = 2 + (hi - n->note ()) * nh;
				i.notes[k++]->set (ArdourCanvas::Rect (a, y, std::max (a + 1, b), y + std::max (1.0, nh - 0.5)));
			}
		}
	}
}

void
TakeLaneView::update_chosen ()
{
	for (auto& r : _chosen) {
		delete r;
	}
	_chosen.clear ();

	Gtkmm2ext::Color const c = Gtkmm2ext::gdk_color_to_rgba (color ());
	for (auto const& s : ArtesaComp::chosen (_track, _lane)) {
		ArdourCanvas::Rectangle* r = new ArdourCanvas::Rectangle (_chosen_group);
		r->set (ArdourCanvas::Rect (_editor.time_to_pixel (s.start), 1, _editor.time_to_pixel (s.end), height - 1));
		r->set_fill_color (with_alpha (c, 0.85));
		r->set_outline_color (0xffffff90);
		r->set_ignore_events (true);
		_chosen.push_back (r);
	}
}

void
TakeLaneView::set_height (uint32_t h, TrackHeightMode m, bool from_idle)
{
	TimeAxisView::set_height (h, m, from_idle);
	if (_base) {
		layout ();
		update_chosen ();
	}
}

void
TakeLaneView::set_samples_per_pixel (double fpp)
{
	TimeAxisView::set_samples_per_pixel (fpp);
	layout ();
	update_chosen ();
}

shared_ptr<Region>
TakeLaneView::region_at (timepos_t const& t) const
{
	for (auto i = _items.rbegin (); i != _items.rend (); ++i) {
		if (!(t < i->region->position ()) && t < end_of (i->region)) {
			return i->region;
		}
	}
	return shared_ptr<Region> ();
}

void
TakeLaneView::update_drag (GdkEvent* ev)
{
	timepos_t t = _editor.canvas_event_time (ev);
	_editor.snap_to_with_modifier (t, ev);
	if (t.is_negative ()) {
		t = timepos_t (t.time_domain ());
	}
	_drag_a = std::min (_drag_start, t);
	_drag_b = std::max (_drag_start, t);
	_drag_rect->set (ArdourCanvas::Rect (_editor.time_to_pixel (_drag_a), 0, _editor.time_to_pixel (_drag_b), height));
	_drag_rect->show ();
}

bool
TakeLaneView::canvas_event (GdkEvent* ev)
{
	switch (ev->type) {
		case GDK_BUTTON_PRESS: {
			timepos_t t = _editor.canvas_event_time (ev);
			if (ev->button.button == 3) {
				popup_menu (&ev->button, region_at (t));
				return true;
			}
			if (ev->button.button != 1) {
				return false;
			}
			_editor.snap_to_with_modifier (t, ev);
			_drag_start = t;
			_drag_a = _drag_b = t;
			_drag_x           = ev->button.x;
			_dragging         = true;
			_moved            = false;
			_base->grab ();
			return true;
		}

		case GDK_MOTION_NOTIFY:
			if (!_dragging) {
				return false;
			}
			if (!_moved && fabs (ev->motion.x - _drag_x) < 3) {
				return true;
			}
			_moved = true;
			update_drag (ev);
			return true;

		case GDK_BUTTON_RELEASE:
			if (!_dragging || ev->button.button != 1) {
				return false;
			}
			_dragging = false;
			_base->ungrab ();
			_drag_rect->hide ();
			if (_moved && _drag_a < _drag_b) {
				ArtesaComp::choose (_track, _lane, _drag_a, _drag_b);
			}
			return true;

		case GDK_2BUTTON_PRESS:
			if (ev->button.button == 1) {
				if (shared_ptr<Region> r = region_at (_editor.canvas_event_time (ev))) {
					ArtesaComp::choose (_track, _lane, r->position (), end_of (r));
				}
				return true;
			}
			return false;

		default:
			break;
	}
	return false;
}

bool
TakeLaneView::controls_ebox_button_press (GdkEventButton* ev)
{
	if (ev->button == 3) {
		popup_menu (ev, shared_ptr<Region> ());
		return true;
	}
	return TimeAxisView::controls_ebox_button_press (ev); /* resizing */
}

void
TakeLaneView::use_all ()
{
	std::pair<timepos_t, timepos_t> const e = _lane->get_extent ();
	ArtesaComp::choose (_track, _lane, e.first, e.second);
}

void
TakeLaneView::popup_menu (GdkEventButton* ev, shared_ptr<Region> r)
{
	using namespace Gtk::Menu_Helpers;
	delete _menu;
	_menu = new Gtk::Menu;
	_menu->set_name ("ArdourContextMenu");
	MenuList& items = _menu->items ();
	if (r) {
		items.push_back (MenuElem (_("Use This Region"), [this, r] () { ArtesaComp::choose (_track, _lane, r->position (), end_of (r)); }));
		items.push_back (MenuElem (_("Listen to This Region"), [this, r] () { audition (r); }));
		items.push_back (SeparatorElem ());
	}
	items.push_back (MenuElem (_("Use Whole Take"), sigc::mem_fun (*this, &TakeLaneView::use_all)));
	items.push_back (MenuElem (_("Rename Take..."), sigc::mem_fun (*this, &TakeLaneView::rename)));
	items.push_back (MenuElem (_("Remove Take"), [this] () { Glib::signal_idle ().connect_once (sigc::mem_fun (*this, &TakeLaneView::remove)); }));
	items.push_back (SeparatorElem ());
	TakeLanes::add_menu_items (items, _track);
	_menu->popup (ev->button, ev->time);
}

void
TakeLaneView::audition (shared_ptr<Region> r)
{
	if (_session) {
		_session->audition_region (r);
	}
}

void
TakeLaneView::rename ()
{
	Prompter p (true);
	p.set_title (_("Rename Take"));
	p.set_prompt (_("Name of the take:"));
	p.set_initial_text (_lane->name ());
	p.add_button (_("Rename"), Gtk::RESPONSE_ACCEPT);
	p.set_response_sensitive (Gtk::RESPONSE_ACCEPT, false);
	p.show_all ();
	if (p.run () == Gtk::RESPONSE_ACCEPT) {
		string n;
		p.get_result (n);
		if (!n.empty () && !_session->playlists ()->by_name (n)) {
			_lane->set_name (n);
		}
	}
}

void
TakeLaneView::remove ()
{
	ArdourMessageDialog m (string_compose (_("Remove the take \"%1\"?\n\nThis cannot be undone. What the comp uses of it stays in the comp, "
	                                         "and the recorded files stay in the session."), _lane->name ()),
	                       false, Gtk::MESSAGE_QUESTION, Gtk::BUTTONS_OK_CANCEL);
	if (m.run () != Gtk::RESPONSE_OK) {
		return;
	}
	shared_ptr<Track>    t = _track;
	shared_ptr<Playlist> l = _lane;
	_lane_connections.drop_connections ();
	l->drop_references ();
	t->PlaylistAdded (); /* EMIT SIGNAL: the list of playlists has changed; this view goes when idle */
}

/* --------------------------------------------------------------- TakeLanes */

TakeLanes::TakeLanes (RouteTimeAxisView& r, shared_ptr<Track> t, ArdourCanvas::Canvas& c)
	: _rtv (r)
	, _track (t)
	, _canvas (c)
	, _need_sync (false)
{
	_track->TakeLanesChanged.connect (_connections, MISSING_INVALIDATOR, std::bind (&TakeLanes::queue_sync, this), gui_context ());
	_track->PlaylistAdded.connect (_connections, MISSING_INVALIDATOR, std::bind (&TakeLanes::queue_sync, this), gui_context ());
	_track->PlaylistChanged.connect (_connections, MISSING_INVALIDATOR, std::bind (&TakeLanes::queue_sync, this), gui_context ());
	queue_sync ();
}

TakeLanes::~TakeLanes ()
{
	_idle.disconnect ();
	_connections.drop_connections ();
	_comp_connections.drop_connections ();
	for (auto& v : _views) {
		_rtv.drop_lane (v);
	}
	_views.clear ();
}

void
TakeLanes::queue_sync ()
{
	_need_sync = true;
	if (!_idle.connected ()) {
		_idle = Glib::signal_idle ().connect (sigc::mem_fun (*this, &TakeLanes::idle));
	}
}

void
TakeLanes::comp_changed ()
{
	if (!_idle.connected ()) {
		_idle = Glib::signal_idle ().connect (sigc::mem_fun (*this, &TakeLanes::idle));
	}
}

bool
TakeLanes::idle ()
{
	if (_need_sync) {
		_need_sync = false;
		sync ();
	}
	for (auto& v : _views) {
		v->update_chosen ();
	}
	return false;
}

void
TakeLanes::connect_comp ()
{
	_comp_connections.drop_connections ();
	if (_track->playlist () && !_views.empty ()) {
		_track->playlist ()->ContentsChanged.connect (_comp_connections, MISSING_INVALIDATOR, std::bind (&TakeLanes::comp_changed, this), gui_context ());
		_track->playlist ()->LayeringChanged.connect (_comp_connections, MISSING_INVALIDATOR, std::bind (&TakeLanes::comp_changed, this), gui_context ());
	}
}

void
TakeLanes::sync ()
{
	std::vector<shared_ptr<Playlist> > want;
	if (_track->take_lanes ()) {
		want = ArtesaComp::lanes (_track);
	}

	std::vector<shared_ptr<TakeLaneView> > keep;
	bool                                   changed = false;
	for (auto& v : _views) {
		if (std::find (want.begin (), want.end (), v->lane ()) == want.end ()) {
			v->hide ();
			_rtv.drop_lane (v);
			changed = true;
		}
	}
	for (auto const& p : want) {
		auto i = std::find_if (_views.begin (), _views.end (), [&p] (shared_ptr<TakeLaneView> const& v) { return v->lane () == p; });
		if (i != _views.end ()) {
			keep.push_back (*i);
			continue;
		}
		shared_ptr<TakeLaneView> v (new TakeLaneView (&_track->session (), _rtv.editor (), _rtv, _canvas, _track, p));
		_rtv.add_lane (v);
		keep.push_back (v);
		changed = true;
	}
	_views.swap (keep);
	connect_comp ();
	if (changed) {
		_rtv.request_redraw ();
	}
}

void
TakeLanes::add_menu_items (Gtk::Menu_Helpers::MenuList& items, shared_ptr<Track> t)
{
	using namespace Gtk::Menu_Helpers;
	if (!t) {
		return;
	}
	bool const on = t->take_lanes ();
	items.push_back (CheckMenuElem (_("Take Lanes")));
	Gtk::CheckMenuItem* ci = static_cast<Gtk::CheckMenuItem*> (&items.back ());
	ci->set_active (on);
	ci->signal_activate ().connect ([t, on] () { ArtesaComp::enable (t, !on); });
	if (on) {
		items.push_back (MenuElem (_("Keep Comp as a New Take"), [t] () { ArtesaComp::keep_comp (t); }));
		items.push_back (MenuElem (_("Make Takes from the Comp's Layers"), [t] () { ArtesaComp::make_lanes_from_comp (t); }));
	}
}

void
TakeLanes::toggle_selected ()
{
	std::vector<shared_ptr<Track> > v;
	bool                            all_on = true;
	for (auto const& i : PublicEditor::instance ().get_selection ().tracks) {
		RouteTimeAxisView* rtv = dynamic_cast<RouteTimeAxisView*> (i);
		if (rtv && rtv->track ()) {
			v.push_back (rtv->track ());
			all_on = all_on && rtv->track ()->take_lanes ();
		}
	}
	for (auto const& t : v) {
		ArtesaComp::enable (t, !all_on);
	}
}

/* --------------------------------------------------------------------- MCP */

namespace ArtesaRemoteGUI {

static shared_ptr<Track>
track_arg (pt::ptree const& a, string& err)
{
	shared_ptr<Track> t = std::dynamic_pointer_cast<Track> (route_by_id (get_str (a, "trackId").value_or ("")));
	if (!t) {
		err = "No track with that trackId";
	}
	return t;
}

static void
takes_json (std::ostringstream& out, shared_ptr<Track> t)
{
	double const sr = t->session ().sample_rate ();
	out << "{\"trackId\":" << q (t->id ().to_s ()) << ",\"lanesShown\":" << b (t->take_lanes ()) << ",\"comp\":" << q (t->playlist ()->name ())
	    << ",\"takes\":[";
	bool first = true;
	for (auto const& l : ArtesaComp::lanes (t)) {
		std::pair<timepos_t, timepos_t> const e = l->get_extent ();
		out << (first ? "" : ",") << "{\"takeId\":" << q (l->id ().to_s ()) << ",\"name\":" << q (l->name ()) << ",\"start\":" << num (e.first.samples () / sr)
		    << ",\"end\":" << num (e.second.samples () / sr) << ",\"inComp\":[";
		bool f2 = true;
		for (auto const& s : ArtesaComp::chosen (t, l)) {
			out << (f2 ? "" : ",") << "[" << num (s.start.samples () / sr) << "," << num (s.end.samples () / sr) << "]";
			f2 = false;
		}
		out << "]}";
		first = false;
	}
	out << "]}";
}

void
register_take_tools ()
{
	add ("takes/list", "Takes of a track", "The takes (lanes) of a track and which parts of each, in seconds, are in the comp (what is heard).",
	     "{\"type\":\"object\",\"properties\":{\"trackId\":{\"type\":\"string\"}},\"required\":[\"trackId\"],\"additionalProperties\":false}",
	     [] (pt::ptree const& a, std::ostringstream& out, string& err) {
		     shared_ptr<Track> t = track_arg (a, err);
		     if (!t) {
			     return false;
		     }
		     takes_json (out, t);
		     return true;
	     });
	add ("takes/lanes", "Show take lanes",
	     "Turn take lanes on or off for a track. On, its overlapping regions become takes if it had none, and each recording pass becomes a take.",
	     "{\"type\":\"object\",\"properties\":{\"trackId\":{\"type\":\"string\"},\"on\":{\"type\":\"boolean\"}},\"required\":[\"trackId\",\"on\"],\"additionalProperties\":false}",
	     [] (pt::ptree const& a, std::ostringstream& out, string& err) {
		     shared_ptr<Track> t = track_arg (a, err);
		     if (!t) {
			     return false;
		     }
		     ArtesaComp::enable (t, get_bool (a, "on").value_or (true));
		     takes_json (out, t);
		     return true;
	     });
	add ("takes/choose", "Choose part of a take",
	     "Put the part of a take between start and end (seconds) into the comp, with crossfades (crossfadeMs, 10 by default). Undoable.",
	     "{\"type\":\"object\",\"properties\":{\"trackId\":{\"type\":\"string\"},\"takeId\":{\"type\":\"string\"},\"start\":{\"type\":\"number\"},"
	     "\"end\":{\"type\":\"number\"},\"crossfadeMs\":{\"type\":\"number\"}},\"required\":[\"trackId\",\"takeId\",\"start\",\"end\"],\"additionalProperties\":false}",
	     [] (pt::ptree const& a, std::ostringstream& out, string& err) {
		     shared_ptr<Track> t = track_arg (a, err);
		     if (!t) {
			     return false;
		     }
		     string const id = get_str (a, "takeId").value_or ("");
		     double const sr = t->session ().sample_rate ();
		     for (auto const& l : ArtesaComp::lanes (t)) {
			     if (l->id ().to_s () != id) {
				     continue;
			     }
			     timepos_t const s (samplepos_t (llrint (std::max (0.0, get_num (a, "start").value_or (0)) * sr)));
			     timepos_t const e (samplepos_t (llrint (std::max (0.0, get_num (a, "end").value_or (0)) * sr)));
			     if (!ArtesaComp::choose (t, l, s, e, get_num (a, "crossfadeMs").value_or (10))) {
				     err = "The take has nothing between start and end";
				     return false;
			     }
			     takes_json (out, t);
			     return true;
		     }
		     err = "No take with that takeId on the track (see takes/list)";
		     return false;
	     });
}

} // namespace ArtesaRemoteGUI
