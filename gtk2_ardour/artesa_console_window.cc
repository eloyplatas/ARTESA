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
#include <cmath>
#include <cstdio>

#include <glibmm/main.h>

#include <ytkmm/menu.h>
#include <ytkmm/separator.h>

#include "pbd/compose.h"

#include "ardour/artesa_console_channel.h"
#include "ardour/route.h"
#include "ardour/selection.h"
#include "ardour/session.h"

#include "gtkmm2ext/colors.h"
#include "gtkmm2ext/gui_thread.h"
#include "gtkmm2ext/utils.h"
#include "widgets/ardour_knob.h"
#include "widgets/tooltips.h"

#include "ardour_ui.h"
#include "artesa_console_window.h"
#include "artesa_remote.h"
#include "automation_controller.h"
#include "gui_thread.h"
#include "public_editor.h"
#include "ui_config.h"

#include "pbd/i18n.h"

using namespace ARDOUR;
using namespace ArdourWidgets;
using std::shared_ptr;
using std::string;

typedef ArtesaConsoleParam P;

/* ****************************************************************************
 * settings of a channel, copied
 */

namespace {

struct Copied {
	ArtesaConsole::Model            model = ArtesaConsole::Off;
	std::vector<std::pair<int, float>> values;
} copied;

void
copy_settings (shared_ptr<ArtesaConsoleChannel> c, ArtesaConsole::Model m)
{
	copied.model = m;
	copied.values.clear ();
	for (uint32_t p = 0; p < P::N; ++p) {
		if (c->available (p)) {
			copied.values.push_back (std::make_pair (p, c->value (p)));
		}
	}
}

void
paste_settings (shared_ptr<ArtesaConsoleChannel> c)
{
	for (auto const& v : copied.values) {
		if (c->available (v.first)) {
			c->control_for (v.first)->set_value (v.second, PBD::Controllable::NoGroup);
		}
	}
}

/** the selected ones, if @p r is one of them */
std::vector<shared_ptr<Route>>
targets (shared_ptr<Route> r, Session* s)
{
	std::vector<shared_ptr<Route>>             v;
	CoreSelection::StripableAutomationControls sc;
	s->selection ().get_stripables (sc);
	for (auto const& x : sc) {
		shared_ptr<Route> i = std::dynamic_pointer_cast<Route> (x.stripable);
		if (i && i->console_channel () && std::find (v.begin (), v.end (), i) == v.end ()) {
			v.push_back (i);
		}
	}
	if (std::find (v.begin (), v.end (), r) == v.end ()) {
		v.assign (1, r);
	}
	return v;
}

bool
has_audio (shared_ptr<Route> r)
{
	return r && r->console_channel () && r->n_outputs ().n_audio () > 0;
}

string
model_text (ArtesaConsole::Model m)
{
	return m == ArtesaConsole::Off ? _("Off") : string (ArtesaConsole::label (m));
}

/** choose the model of the session */
void
add_model_items (Gtk::Menu& menu, Session* s, bool with_off)
{
	using namespace Gtk::Menu_Helpers;
	MenuList& items = menu.items ();
	for (int i = with_off ? ArtesaConsole::Off : ArtesaConsole::MC; i < ArtesaConsole::NModels; ++i) {
		ArtesaConsole::Model const m = ArtesaConsole::Model (i);
		items.push_back (CheckMenuElem (model_text (m)));
		Gtk::CheckMenuItem* c = static_cast<Gtk::CheckMenuItem*> (&items.back ());
		c->set_draw_as_radio (true);
		c->set_active (m == s->console ().model ());
		c->signal_activate ().connect ([s, m] () { s->config.set_console_model (ArtesaConsole::id (m)); });
	}
}

} // namespace

void
ArtesaConsoleWindow::add_menu_items (Gtk::Menu& menu, shared_ptr<Route> r, Session* s)
{
	using namespace Gtk::Menu_Helpers;
	MenuList&                        items = menu.items ();
	shared_ptr<ArtesaConsoleChannel> c     = r->console_channel ();
	ArtesaConsole::Model const       m     = s->console ().model ();
	bool const                       many  = targets (r, s).size () > 1;

	items.push_back (MenuElem (_("Copy Settings"), [c, m] () { copy_settings (c, m); }));
	items.push_back (MenuElem (many ? _("Paste Settings to Selected") : _("Paste Settings"), [r, s] () {
		for (auto const& x : targets (r, s)) {
			paste_settings (x->console_channel ());
		}
	}));
	items.back ().set_sensitive (copied.model == m && !copied.values.empty ());
	items.push_back (MenuElem (many ? _("Reset Selected to Defaults") : _("Reset to Defaults"), [r, s] () {
		for (auto const& x : targets (r, s)) {
			x->console_channel ()->set_defaults ();
		}
	}));
}

/* ****************************************************************************
 * window
 */

ArtesaConsoleWindow&
ArtesaConsoleWindow::instance ()
{
	static ArtesaConsoleWindow* w = new ArtesaConsoleWindow;
	return *w;
}

static bool created = false;

ArtesaConsoleWindow::ArtesaConsoleWindow ()
	: ArdourWindow (_("Console"))
	, _color (ArdourButton::Element (ArdourButton::Edge | ArdourButton::Body | ArdourButton::Text | ArdourButton::Inactive))
	, _in (_("In"))
	, _follow (_("Follow Selection"), ArdourButton::led_default_elements)
	, _options (_("Settings"))
	, _display_pad (.5, .5, 1, 1)
	, _curve_dirty (true)
	, _reduction (0)
	, _reduction_shown (0)
	, _scale (std::max (1.f, UIConfiguration::instance ().get_ui_scale ()))
{
	created = true;

	for (int i = 0; i < 160; ++i) {
		_freq.push_back (25 * pow (20000. / 25., i / 159.));
	}

	_color.set_name ("tracknumber label");
	_color.set_size_request (36 * _scale, -1);
	_name.set_alignment (0, .5);
	_name.set_ellipsize (Pango::ELLIPSIZE_END);

	_model.set_name ("mouse mode button");
	{
		using namespace Gtk::Menu_Helpers;
		std::vector<string> texts;
		for (int i = ArtesaConsole::Off; i < ArtesaConsole::NModels; ++i) {
			ArtesaConsole::Model const m = ArtesaConsole::Model (i);
			texts.push_back (model_text (m));
			_model.add_menu_elem (MenuElem (texts.back (), [this, m] () {
				if (_session) {
					_session->config.set_console_model (ArtesaConsole::id (m));
				}
			}));
		}
		_model.set_sizing_texts (texts);
	}
	set_tooltip (_model, _("The model of the whole session. Every channel keeps its own settings for each model."));

	_in.set_name ("mouse mode button");
	_in.signal_clicked.connect ([this] () {
		if (shared_ptr<ArtesaConsoleChannel> c = channel ()) {
			shared_ptr<AutomationControl> ac = c->control_for (P::In);
			ac->set_value (ac->get_value () > .5 ? 0 : 1, PBD::Controllable::NoGroup);
		}
	});
	set_tooltip (_in, _("The controls of this channel. Off: as if all of them were at their default. The sum of the console stays on."));

	_follow.set_name ("generic button");
	_follow.set_active (true);
	_follow.signal_clicked.connect ([this] () {
		_follow.set_active (!_follow.get_active ());
		selection_changed ();
	});
	set_tooltip (_follow, _("Show the track or bus that is selected"));

	_options.set_name ("generic button");
	_options.signal_clicked.connect (sigc::mem_fun (*this, &ArtesaConsoleWindow::menu));

	_toolbar.set_spacing (6);
	_toolbar.set_border_width (8);
	_toolbar.pack_start (_color, false, false);
	_toolbar.pack_start (_name, true, true);
	_toolbar.pack_end (_options, false, false);
	_toolbar.pack_end (_follow, false, false);
	_toolbar.pack_end (_in, false, false);
	_toolbar.pack_end (_model, false, false);

	_display.set_size_request (640 * _scale, 150 * _scale);
	_display.signal_expose_event ().connect (sigc::mem_fun (*this, &ArtesaConsoleWindow::expose));
	_display_pad.set_padding (0, 4, 8, 8);
	_display_pad.add (_display);

	_toolbar.set_size_request (656 * _scale, -1); /* the same without a display */
	_box.pack_start (_toolbar, false, false);
	_box.pack_start (_display_pad, true, true);
	_box.pack_start (_controls_box, false, false);
	add (_box);
	_box.show_all ();
	_display_pad.set_no_show_all ();

	signal_map ().connect ([this] () {
		_timer.disconnect ();
		_timer       = Glib::signal_timeout ().connect (sigc::mem_fun (*this, &ArtesaConsoleWindow::tick), 40);
		_curve_dirty = true;
	});
	signal_unmap ().connect ([this] () { _timer.disconnect (); });

	PresentationInfo::Change.connect (_selection_connection, invalidator (*this), [this] (PBD::PropertyChange const& c) {
		if (c.contains (Properties::selected)) {
			selection_changed ();
		} else if (c.contains (Properties::color)) {
			name_changed ();
		}
	}, gui_context ());

	rebuild ();
}

void
ArtesaConsoleWindow::session_loaded (Session* s)
{
	/* the window is made when it is wanted for the first time */
	if (created) {
		instance ().set_session (s);
	}
}

void
ArtesaConsoleWindow::set_session (Session* s)
{
	if (s == _session) {
		return;
	}
	set_route (shared_ptr<Route> ());
	_session_changes.drop_connections ();
	ArdourWindow::set_session (s);
	if (!s) {
		hide ();
		return;
	}
	s->config.ParameterChanged.connect (_session_changes, invalidator (*this), std::bind (&ArtesaConsoleWindow::session_parameter_changed, this, _1), gui_context ());
	s->DropReferences.connect (_session_changes, invalidator (*this), [this] () { set_session (0); }, gui_context ());
	rebuild ();
}

shared_ptr<ArtesaConsoleChannel>
ArtesaConsoleWindow::channel () const
{
	shared_ptr<Route> r = _route.lock ();
	return r ? r->console_channel () : shared_ptr<ArtesaConsoleChannel> ();
}

ArtesaConsole::Model
ArtesaConsoleWindow::model () const
{
	return _session ? _session->console ().model () : ArtesaConsole::Off;
}

void
ArtesaConsoleWindow::show_for (shared_ptr<Route> r)
{
	set_session (ARDOUR_UI::instance ()->the_session ());
	if (has_audio (r)) {
		set_route (r);
	}
	present ();
}

void
ArtesaConsoleWindow::show_selected ()
{
	set_session (ARDOUR_UI::instance ()->the_session ());
	if (!_session) {
		return;
	}
	shared_ptr<Route> r = std::dynamic_pointer_cast<Route> (_session->selection ().first_selected_stripable ());
	if (!has_audio (r)) {
		r = _route.lock () ? _route.lock () : _session->master_out ();
	}
	show_for (r);
}

void
ArtesaConsoleWindow::selection_changed ()
{
	if (!_session || !_follow.get_active () || !get_visible ()) {
		return;
	}
	shared_ptr<Route> r = std::dynamic_pointer_cast<Route> (_session->selection ().first_selected_stripable ());
	if (has_audio (r)) {
		set_route (r);
	}
}

void
ArtesaConsoleWindow::set_route (shared_ptr<Route> r)
{
	if (r == _route.lock () && r) {
		return;
	}
	_route_connections.drop_connections ();
	_route = r;
	if (r) {
		r->DropReferences.connect (_route_connections, invalidator (*this), std::bind (&ArtesaConsoleWindow::route_going_away, this), gui_context ());
		r->PropertyChanged.connect (_route_connections, invalidator (*this), [this] (PBD::PropertyChange const&) { name_changed (); }, gui_context ());
	}
	rebuild ();
}

void
ArtesaConsoleWindow::route_going_away ()
{
	set_route (shared_ptr<Route> ());
}

void
ArtesaConsoleWindow::name_changed ()
{
	shared_ptr<Route> r = _route.lock ();
	if (!r) {
		_name.set_text (_("Select a track or bus"));
		_color.set_text ("");
		_color.set_fixed_colors (0x3a3f47ff, 0x3a3f47ff);
		set_title (_("Console"));
		return;
	}
	_name.set_markup ("<b>" + Gtkmm2ext::markup_escape_text (r->name ()) + "</b>");
	int64_t const n = r->track_number ();
	_color.set_text (r->is_master () ? "M" : n != 0 ? PBD::to_string (std::abs (n)) : "");
	uint32_t const c = r->presentation_info ().color_set () ? r->presentation_info ().color () : 0x6b717aff;
	_color.set_fixed_colors (c, c);
	set_title (string_compose (_("Console: %1"), r->name ()));
}

void
ArtesaConsoleWindow::session_parameter_changed (string const& p)
{
	if (p == "console-model") {
		rebuild ();
	}
}

void
ArtesaConsoleWindow::menu ()
{
	shared_ptr<Route> r = _route.lock ();
	if (!r || !_session) {
		return;
	}
	Gtk::Menu* m = ARDOUR_UI::instance ()->shared_popup_menu ();
	add_menu_items (*m, r, _session);
	m->popup (1, gtk_get_current_event_time ());
}

/* --------------------------------------------------------------- controls */

Gtk::Widget*
ArtesaConsoleWindow::knob (uint32_t p, char const* label)
{
	shared_ptr<AutomationControl> ac = channel ()->control_for (p);

	Gtk::VBox*  box = manage (new Gtk::VBox);
	Gtk::Label* l   = manage (new Gtk::Label (label ? label : _(P::get (p).label)));
	Gtk::Label* v   = manage (new Gtk::Label);
	box->set_spacing (3);
	box->pack_start (*l, false, false);

	shared_ptr<AutomationController> c = AutomationController::create (ac->parameter (), ac->desc (), ac, true);
	c->widget ()->set_size_request (40 * _scale, 40 * _scale);
	set_tooltip (*c->widget (), _(P::get (p).tip));
	_controllers.push_back (c);

	Gtk::Alignment* a = manage (new Gtk::Alignment (.5, .5, 0, 0));
	a->add (*c);
	box->pack_start (*a, false, false);

	v->set_width_chars (9); /* nothing moves while turning */
	box->pack_start (*v, false, false);
	_values[p] = v;

	ac->Changed.connect (_control_connections, invalidator (*this), std::bind (&ArtesaConsoleWindow::value_changed, this, p), gui_context ());
	value_changed (p);
	return box;
}

Gtk::Widget*
ArtesaConsoleWindow::section (string const& title, std::vector<Gtk::Widget*> const& w)
{
	Gtk::VBox*  box = manage (new Gtk::VBox);
	Gtk::Label* l   = manage (new Gtk::Label);
	l->set_markup ("<b><span foreground=\"#5cb8f2\">" + Gtkmm2ext::markup_escape_text (title) + "</span></b>");
	l->set_alignment (0, .5);
	Gtk::HBox* row = manage (new Gtk::HBox);
	row->set_spacing (4);
	for (Gtk::Widget* i : w) {
		row->pack_start (*i, true, true);
	}
	box->set_spacing (6);
	box->set_border_width (8);
	box->pack_start (*l, false, false);
	box->pack_start (*row, false, false);
	return box;
}

void
ArtesaConsoleWindow::message (string const& text)
{
	Gtk::Label* l = manage (new Gtk::Label (text));
	l->set_padding (20, 40);
	l->set_justify (Gtk::JUSTIFY_CENTER);
	_controls_box.pack_start (*l, false, false);
}

void
ArtesaConsoleWindow::rebuild ()
{
	_control_connections.drop_connections ();
	_values.clear ();
	std::vector<Gtk::Widget*> old = _controls_box.get_children ();
	for (Gtk::Widget* w : old) {
		_controls_box.remove (*w);
	}
	/* the knobs go only now that their boxes are gone */
	for (Gtk::Widget* w : old) {
		delete w;
	}
	_controllers.clear ();

	ArtesaConsole::Model const       m = model ();
	shared_ptr<ArtesaConsoleChannel> c = channel ();

	name_changed ();
	_model.set_active (model_text (m));
	_model.set_active_state (m == ArtesaConsole::Off ? Gtkmm2ext::Off : Gtkmm2ext::ExplicitActive);
	_in.set_sensitive (c && c->available (P::In));
	_options.set_sensitive (c && m != ArtesaConsole::Off);
	update_in ();

	bool const plain = !c || m == ArtesaConsole::Off || (m == ArtesaConsole::MC && c->master ());

	auto pack = [this] (std::vector<std::pair<Gtk::Widget*, int>> const& sections) {
		if (!_controls_box.get_children ().empty ()) {
			_controls_box.pack_start (*manage (new Gtk::HSeparator), false, false);
		}
		Gtk::HBox* row = manage (new Gtk::HBox);
		bool       first = true;
		for (auto const& s : sections) {
			if (!first) {
				row->pack_start (*manage (new Gtk::VSeparator), false, false);
			}
			first = false;
			row->pack_start (*s.first, true, true);
		}
		_controls_box.pack_start (*row, false, false);
	};

	if (!c) {
		message (_("Select a track, a bus or the master."));
	} else if (m == ArtesaConsole::Off) {
		message (_("The console is off.\nChoose a model above: it is for the whole session."));
	} else if (m == ArtesaConsole::MC && c->master ()) {
		pack ({ { section (_("Master bus"), { knob (P::MCMaster) }), 1 } });
	} else if (m == ArtesaConsole::MC) {
		pack ({ { section (_("Bass"), { knob (P::MCBass) }), 1 },
		        { section (_("Mid"), { knob (P::MCMidPeak), knob (P::MCMidFreq) }), 2 },
		        { section (_("Treble"), { knob (P::MCTreble) }), 1 } });
	} else if (m == ArtesaConsole::R) {
		pack ({ { section (_("Filter"), { knob (P::RHighpass) }), 1 },
		        { section (_("Compressor"), { knob (P::RComp), knob (P::RAttack), knob (P::RRelease) }), 3 },
		        { section (_("Saturation"), { knob (P::RDrive) }), 1 } });
		pack ({ { section (_("Low"), { knob (P::RLow, _("Gain")), knob (P::RLowF), knob (P::RLowQ) }), 3 },
		        { section (_("Mid"), { knob (P::RMid, _("Gain")), knob (P::RMidF), knob (P::RMidQ) }), 3 },
		        { section (_("High"), { knob (P::RHigh, _("Gain")), knob (P::RHighF), knob (P::RHighQ) }), 3 } });
	} else if (m == ArtesaConsole::X3) {
		pack ({ { section (_("Drive"), { knob (P::XInput), knob (P::XMore) }), 2 },
		        { section (_("Compressor"), { knob (P::XThresh), knob (P::XAttack), knob (P::XRelease), knob (P::XInvWet) }), 4 } });
		pack ({ { section (_("Bass"), { knob (P::XBass, _("Gain")), knob (P::XBassF) }), 2 },
		        { section (_("Low Mid"), { knob (P::XLMid, _("Gain")), knob (P::XLMidF) }), 2 },
		        { section (_("High Mid"), { knob (P::XHMid, _("Gain")), knob (P::XHMidF) }), 2 },
		        { section (_("High"), { knob (P::XHigh, _("Gain")), knob (P::XHighF) }), 2 } });
		pack ({ { section (_("Highpass"), { knob (P::XHighpass, _("Freq")), knob (P::XHighpassQ) }), 2 },
		        { section (_("Lowpass"), { knob (P::XLowpass, _("Freq")), knob (P::XLowpassQ) }), 2 } });
	}

	if (c && m != ArtesaConsole::Off) {
		c->control_for (P::In)->Changed.connect (_control_connections, invalidator (*this), std::bind (&ArtesaConsoleWindow::value_changed, this, (uint32_t) P::In), gui_context ());
		if (c->frozen ()) {
			message (_("This track is frozen: its settings are part of the frozen audio."));
		}
	}

	_controls_box.show_all ();
	if (plain) {
		_display_pad.hide ();
	} else {
		_display_pad.show ();
		_display.show ();
	}
	_reduction = _reduction_shown = 0;
	_curve_dirty                  = true;
	resize (1, 1); /* to what it needs */
}

void
ArtesaConsoleWindow::update_in ()
{
	shared_ptr<ArtesaConsoleChannel> c  = channel ();
	bool const                       on = c && c->available (P::In) && c->value (P::In) > .5f;
	_in.set_active_state (on ? Gtkmm2ext::ExplicitActive : Gtkmm2ext::Off);
}

void
ArtesaConsoleWindow::value_changed (uint32_t p)
{
	shared_ptr<ArtesaConsoleChannel> c = channel ();
	if (!c) {
		return;
	}
	_curve_dirty = true;
	if (p == P::In) {
		update_in ();
		return;
	}
	auto i = _values.find (p);
	if (i != _values.end ()) {
		string const t = c->control_for (p)->get_user_string ();
		if (i->second->get_text () != t) {
			i->second->set_text (t);
		}
	}
}

/* ---------------------------------------------------------------- display */

bool
ArtesaConsoleWindow::tick ()
{
	shared_ptr<ArtesaConsoleChannel> c = channel ();
	ArtesaConsole::Model const       m = model ();
	if (!c || m == ArtesaConsole::Off || !_display.get_visible ()) {
		return true;
	}
	bool draw = false;
	if (_curve_dirty) {
		_curve_dirty = false;
		draw         = true;
		bool const on = c->value (P::In) > .5f;
		float      v[P::N];
		for (uint32_t p = 0; p < P::N; ++p) {
			v[p] = on ? c->value (p) : P::get (p).normal;
		}
		_curve = ArtesaConsoleStripDSP::response (m, _session->nominal_sample_rate (), v, _freq);
	}
	float const now = 20 * log10f (std::max (c->gain_reduction (), 1e-4f));
	/* falls back slowly */
	_reduction = fabsf (now) > fabsf (_reduction) ? now : _reduction * .85f;
	if (fabsf (_reduction - _reduction_shown) > .05f) {
		draw = true;
	}
	if (draw) {
		_display.queue_draw ();
	}
	return true;
}

bool
ArtesaConsoleWindow::expose (GdkEventExpose* ev)
{
	Cairo::RefPtr<Cairo::Context> cr = _display.get_window ()->create_cairo_context ();
	cr->rectangle (ev->area.x, ev->area.y, ev->area.width, ev->area.height);
	cr->clip ();

	shared_ptr<ArtesaConsoleChannel> c     = channel ();
	ArtesaConsole::Model const       m     = model ();
	bool const                       meter = m == ArtesaConsole::R || m == ArtesaConsole::X3;
	double const                     h     = _display.get_height ();
	double const                     gw    = meter ? 58 * _scale : 0; /* gain reduction */
	double const                     gap   = meter ? 6 * _scale : 0;
	double const                     w     = _display.get_width () - gw - gap;

	cr->set_font_size (9 * _scale);
	cr->set_source_rgb (.075, .085, .10);
	cr->rectangle (0, 0, w, h);
	cr->fill ();

	double const f0 = 25, f1 = 20000, range = 18;
	auto         xf = [&] (double f) { return w * log (f / f0) / log (f1 / f0); };
	auto         yd = [&] (double db) { return h * (range - db) / (2 * range); };
	auto text = [&] (double x, double y, string const& t) {
		cr->move_to (x, y);
		cr->show_text (t);
	};

	cr->set_line_width (1);
	for (int db = 12; db >= -12; db -= 6) {
		if (db == 0) {
			cr->set_source_rgb (.27, .30, .34);
		} else {
			cr->set_source_rgb (.17, .19, .22);
		}
		cr->move_to (0, floor (yd (db)) + .5);
		cr->line_to (w, floor (yd (db)) + .5);
		cr->stroke ();
		if (db % 12 == 0) {
			cr->set_source_rgb (.45, .48, .52);
			text (4, yd (db) - 3, string_compose ("%1 dB", db));
		}
	}
	static struct {
		double      f;
		char const* t;
	} const marks[] = { { 50, "50" }, { 100, "100" }, { 200, "200" }, { 500, "500" }, { 1000, "1k" }, { 2000, "2k" }, { 5000, "5k" }, { 10000, "10k" } };
	for (auto const& k : marks) {
		double const x = floor (xf (k.f)) + .5;
		cr->set_source_rgb (.17, .19, .22);
		cr->move_to (x, 0);
		cr->line_to (x, h);
		cr->stroke ();
		cr->set_source_rgb (.45, .48, .52);
		text (x + 3, h - 4, k.t);
	}

	if (c && _curve.size () == _freq.size ()) {
		bool const on = c->value (P::In) > .5f;
		cr->save ();
		cr->rectangle (0, 0, w, h);
		cr->clip ();
		for (size_t i = 0; i < _freq.size (); ++i) {
			double const x = xf (_freq[i]), y = yd (_curve[i]);
			if (i == 0) {
				cr->move_to (x, y);
			} else {
				cr->line_to (x, y);
			}
		}
		if (on) {
			cr->set_source_rgb (.93, .95, .97);
		} else {
			cr->set_source_rgb (.42, .45, .49);
		}
		cr->set_line_width (2);
		cr->stroke_preserve ();
		cr->line_to (w, yd (0));
		cr->line_to (0, yd (0));
		cr->close_path ();
		cr->set_source_rgba (.23, .56, .90, on ? .16 : .06);
		cr->fill ();
		cr->restore ();
	}

	if (meter) {
		double const x0 = w + gap;
		cr->set_source_rgb (.075, .085, .10);
		cr->rectangle (x0, 0, gw, h);
		cr->fill ();

		double const top = 16 * _scale, bottom = h - 18 * _scale, most = 24;
		cr->set_line_width (1);
		for (int db = 0; db <= most; db += 6) {
			double const y = floor (top + (bottom - top) * db / most) + .5;
			cr->set_source_rgb (.17, .19, .22);
			cr->move_to (x0, y);
			cr->line_to (x0 + gw, y);
			cr->stroke ();
			cr->set_source_rgb (.45, .48, .52);
			text (x0 + 4, y - 2, PBD::to_string (db));
		}
		double const size = std::min (1., fabs (_reduction) / most) * (bottom - top);
		if (_reduction <= 0) {
			cr->set_source_rgb (.91, .51, .23);
		} else {
			cr->set_source_rgb (.24, .77, .42); /* expansion */
		}
		cr->rectangle (x0 + gw * .52, top, gw * .3, size);
		cr->fill ();

		char b[32];
		snprintf (b, sizeof (b), "%+.1f", fabsf (_reduction) < .05f ? 0.f : _reduction);
		cr->set_source_rgb (.85, .87, .89);
		text (x0 + 4, h - 5, _("GR"));
		text (x0 + 24 * _scale, h - 5, fabsf (_reduction) < .05f ? "0.0" : b);
		_reduction_shown = _reduction;
	}
	return true;
}

/* ****************************************************************************
 * button in the mixer
 */

ArtesaConsoleButton::ArtesaConsoleButton ()
	: _session (0)
	, _pending (false)
{
	set_name ("mouse mode button");
	set_no_show_all ();
	signal_button_press_event ().connect (sigc::mem_fun (*this, &ArtesaConsoleButton::pressed), false);
}

void
ArtesaConsoleButton::set_route (shared_ptr<Route> r, Session* s)
{
	_connections.drop_connections ();
	_route   = r;
	_session = s;
	if (r && r->console_channel ()) {
		for (uint32_t p = 0; p < P::N; ++p) {
			r->console_channel ()->control_for (p)->Changed.connect (_connections, invalidator (*this), [this] (bool, PBD::Controllable::GroupControlDisposition) {
				/* many at once, when something is pasted or automated */
				if (!_pending) {
					_pending = true;
					Glib::signal_timeout ().connect_once (sigc::mem_fun (*this, &ArtesaConsoleButton::update), 60);
				}
			}, gui_context ());
		}
		r->io_changed.connect (_connections, invalidator (*this), std::bind (&ArtesaConsoleButton::update, this), gui_context ());
		s->config.ParameterChanged.connect (_connections, invalidator (*this), [this] (string p) {
			if (p == "console-model") {
				update ();
			}
		}, gui_context ());
	}
	update ();
}

void
ArtesaConsoleButton::update ()
{
	_pending = false;
	shared_ptr<Route> r = _route.lock ();
	if (!has_audio (r) || !_session) {
		hide ();
		return;
	}
	ArtesaConsole::Model const m = _session->console ().model ();
	if (m == ArtesaConsole::Off) {
		/* it only looks insensitive: a click offers the models */
		set_text (_("Console"));
		set_active_state (Gtkmm2ext::Off);
		set_visual_state (Gtkmm2ext::VisualState (visual_state () | Gtkmm2ext::Insensitive));
		set_tooltip (*this, _("The console is off. Click to choose a model, for the whole session."));
		show ();
		return;
	}
	set_visual_state (Gtkmm2ext::VisualState (visual_state () & ~Gtkmm2ext::Insensitive));
	shared_ptr<ArtesaConsoleChannel> c   = r->console_channel ();
	bool const                       off = c->available (P::In) && c->value (P::In) < .5f;
	string const                     n   = string (ArtesaConsole::label (m)).substr (7);
	set_text (off ? string_compose (_("%1 off"), n) : string_compose (_("%1 EQ"), n));
	if (c->master () && m == ArtesaConsole::MC) {
		set_text (_("MC bus"));
	}
	set_active_state (off || !c->touched () ? Gtkmm2ext::Off : Gtkmm2ext::ExplicitActive);
	set_tooltip (*this, _("Channel strip of the console. Blue when something is set.\nClick to open it, Ctrl+click to switch its controls on and off.\nRight-click to copy, paste and reset, and for the model."));
	show ();
}

bool
ArtesaConsoleButton::pressed (GdkEventButton* ev)
{
	shared_ptr<Route> r = _route.lock ();
	if (!r || !_session || !r->console_channel () || ev->type != GDK_BUTTON_PRESS) {
		return true;
	}
	if (_session->console ().model () == ArtesaConsole::Off) {
		if (ev->button == 1 || ev->button == 3) {
			Gtk::Menu* m = ARDOUR_UI::instance ()->shared_popup_menu ();
			add_model_items (*m, _session, false);
			m->popup (ev->button, ev->time);
		}
	} else if (ev->button == 3) {
		using namespace Gtk::Menu_Helpers;
		Gtk::Menu* m = ARDOUR_UI::instance ()->shared_popup_menu ();
		ArtesaConsoleWindow::add_menu_items (*m, r, _session);
		Gtk::Menu* models = manage (new Gtk::Menu);
		add_model_items (*models, _session, true);
		m->items ().push_back (SeparatorElem ());
		m->items ().push_back (MenuElem (_("Console of the Session"), *models));
		m->popup (ev->button, ev->time);
	} else if (ev->button == 1 && (ev->state & GDK_CONTROL_MASK)) {
		shared_ptr<AutomationControl> ac = r->console_channel ()->control_for (P::In);
		if (r->console_channel ()->available (P::In)) {
			ac->set_value (ac->get_value () > .5 ? 0 : 1, PBD::Controllable::NoGroup);
		}
	} else if (ev->button == 1) {
		ArtesaConsoleWindow::instance ().show_for (r);
	}
	return true;
}

/* --------------------------------------------------------------------- MCP */

namespace ArtesaRemoteGUI {

void
register_console_tools ()
{
	add ("console/channel", "Console channel strip",
	     "Read or change the channel strip of the console (EQ, compressor, filters, drive) of tracks, busses or the master (routeIds). Every model has its "
	     "own controls and settings; these are those of the current one (see console/model). All values go from 0 to 1. set: an object with symbols and "
	     "values, e.g. {\"r-mid\":0.4,\"r-mid-freq\":0.6}. in: false hears the strip as if all was at its default. reset: first back to the defaults. "
	     "Returns every control with its symbol, id (for controls/* and automation/*), value, default and text. gainReductionDb is that of the compressor.",
	     "{\"type\":\"object\",\"properties\":{\"routeIds\":{\"type\":\"array\",\"items\":{\"type\":\"string\"}},\"set\":{\"type\":\"object\"},"
	     "\"in\":{\"type\":\"boolean\"},\"reset\":{\"type\":\"boolean\"}},\"required\":[\"routeIds\"],\"additionalProperties\":false}",
	     [] (pt::ptree const& a, std::ostringstream& out, string& err) {
		     Session* s = session ();
		     if (!s) {
			     err = "No session loaded";
			     return false;
		     }
		     ArtesaConsole::Model const m = s->console ().model ();
		     if (m == ArtesaConsole::Off) {
			     err = "The console is off: choose a model with console/model";
			     return false;
		     }
		     std::vector<shared_ptr<Route>> rl;
		     for (auto const& id : get_str_array (a, "routeIds")) {
			     shared_ptr<Route> r = route_by_id (id);
			     if (!r || !r->console_channel ()) {
				     err = "No such track or bus, or it has no console strip: " + id;
				     return false;
			     }
			     rl.push_back (r);
		     }
		     std::vector<std::pair<int, float>> values;
		     if (auto const set = a.get_child_optional ("set")) {
			     for (auto const& v : *set) {
				     int const p = P::by_symbol (v.first);
				     auto const x = v.second.get_value_optional<double> ();
				     if (p < 0 || !x || *x < 0 || *x > 1) {
					     err = "Unknown control, or its value is not between 0 and 1: " + v.first;
					     return false;
				     }
				     for (auto const& r : rl) {
					     if (!r->console_channel ()->available (p)) {
						     err = v.first + " does not belong to the current model (" + ArtesaConsole::id (m) + ") on " + r->name ();
						     return false;
					     }
				     }
				     values.push_back (std::make_pair (p, (float) *x));
			     }
		     }
		     out << "{\"model\":" << q (ArtesaConsole::id (m)) << ",\"channels\":[";
		     bool first = true;
		     for (auto const& r : rl) {
			     shared_ptr<ArtesaConsoleChannel> c = r->console_channel ();
			     if (get_bool (a, "reset").value_or (false)) {
				     c->set_defaults ();
			     }
			     for (auto const& v : values) {
				     c->control_for (v.first)->set_value (v.second, PBD::Controllable::NoGroup);
			     }
			     if (auto in = get_bool (a, "in")) {
				     c->control_for (P::In)->set_value (*in ? 1 : 0, PBD::Controllable::NoGroup);
			     }
			     out << (first ? "" : ",") << "{\"id\":" << q (r->id ().to_s ()) << ",\"name\":" << q (r->name ())
			         << ",\"gainReductionDb\":" << num (20 * log10 (std::max (c->gain_reduction (), 1e-4f))) << ",\"controls\":[";
			     first     = false;
			     bool head = true;
			     for (uint32_t p = 0; p < P::N; ++p) {
				     if (!c->available (p)) {
					     continue;
				     }
				     shared_ptr<AutomationControl> ac = c->control_for (p);
				     out << (head ? "" : ",") << "{\"symbol\":" << q (P::get (p).symbol) << ",\"id\":" << q (ac->id ().to_s ()) << ",\"name\":" << q (_(P::get (p).name))
				         << ",\"value\":" << num (ac->get_value ()) << ",\"default\":" << num (P::get (p).normal) << ",\"text\":" << q (ac->get_user_string ())
				         << ",\"help\":" << q (_(P::get (p).tip)) << "}";
				     head = false;
			     }
			     out << "]}";
		     }
		     out << "]}";
		     return true;
	     });
}

} // namespace ArtesaRemoteGUI
