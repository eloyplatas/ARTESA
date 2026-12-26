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

#include <ytkmm/menuitem.h>
#include <ytkmm/separatormenuitem.h>
#include <ytkmm/stock.h>

#include "pbd/compose.h"
#include "pbd/controllable.h"

#include "ardour/automation_control.h"
#include "ardour/delivery.h"
#include "ardour/gain_control.h"
#include "ardour/pannable.h"
#include "ardour/panner_shell.h"
#include "ardour/plugin.h"
#include "ardour/plugin_insert.h"
#include "ardour/route.h"
#include "ardour/send.h"
#include "ardour/session.h"

#include "artesa_midi_learn.h"
#include "artesa_modulation_window.h"
#include "artesa_remote.h"
#include "gui_thread.h"

#include "pbd/i18n.h"

using namespace ARDOUR;
using std::shared_ptr;
using std::string;
using std::vector;

typedef ArtesaModulation Mod;

namespace {

struct Period {
	double      beats;
	char const* name;
} const periods[] = {
	{ 32, N_("8 bars (4/4)") }, { 16, N_("4 bars (4/4)") }, { 8, N_("2 bars (4/4)") }, { 4, N_("1 bar (4/4)") },
	{ 3, "1/2." }, { 2, "1/2" }, { 4. / 3, "1/2T" }, { 1.5, "1/4." }, { 1, "1/4" }, { 2. / 3, "1/4T" },
	{ .75, "1/8." }, { .5, "1/8" }, { 1. / 3, "1/8T" }, { .375, "1/16." }, { .25, "1/16" }, { 1. / 6, "1/16T" }, { .125, "1/32" },
};

char const* const type_ids[]    = { "lfo", "steps", "envelope", "follower", "macro" };
char const* const type_names[]  = { N_("LFO"), N_("Steps"), N_("Envelope"), N_("Follower"), N_("Macro") };
char const* const shape_ids[]   = { "sine", "triangle", "sawUp", "sawDown", "square", "sampleHold", "smoothRandom" };
char const* const shape_names[] = { N_("Sine"), N_("Triangle"), N_("Saw up"), N_("Saw down"), N_("Square"), N_("Sample & Hold"), N_("Smooth random") };
char const* const trigger_ids[] = { "notes", "level", "tempo" };

struct Param {
	string                        name;
	shared_ptr<AutomationControl> ac;
};

/** what of a track can be modulated besides plugins */
vector<Param>
mixer_controls (shared_ptr<Route> r)
{
	vector<Param> v;
	auto          add = [&v] (string const& n, shared_ptr<AutomationControl> c) {
		if (c) {
			v.push_back (Param { n, c });
		}
	};
	add (_("Fader"), r->gain_control ());
	add (_("Trim"), r->trim_control ());
	if (r->panner_shell () && r->pannable ()) {
		add (_("Pan"), r->pannable ()->pan_azimuth_control);
		if (r->main_outs () && r->main_outs ()->input_streams ().n_audio () > 1) {
			add (_("Pan width"), r->pannable ()->pan_width_control);
		}
	}
	r->foreach_processor ([&add] (std::weak_ptr<Processor> w) {
		shared_ptr<Send> s = std::dynamic_pointer_cast<Send> (w.lock ());
		if (s && s->display_to_user ()) {
			add (string_compose (_("Send: %1"), s->display_name ()), s->gain_control ());
		}
	});
	return v;
}

vector<Param>
plugin_params (shared_ptr<PluginInsert> pi)
{
	vector<Param> v;
	auto const    params = pi->what_can_be_automated ();
	for (auto const& p : params) {
		if (p.type () != PluginAutomation) {
			continue;
		}
		shared_ptr<AutomationControl> ac   = std::dynamic_pointer_cast<AutomationControl> (pi->control (p));
		string const                  name = pi->describe_parameter (p);
		if (ac && name != X_("hidden") && !name.empty ()) {
			v.push_back (Param { name, ac });
		}
	}
	return v;
}

vector<shared_ptr<PluginInsert> >
plugins (shared_ptr<Route> r)
{
	vector<shared_ptr<PluginInsert> > v;
	r->foreach_processor ([&v] (std::weak_ptr<Processor> w) {
		if (shared_ptr<PluginInsert> p = std::dynamic_pointer_cast<PluginInsert> (w.lock ())) {
			v.push_back (p);
		}
	});
	return v;
}

vector<shared_ptr<Route> >
routes (Session* s)
{
	RouteList rl (*s->get_routes ());
	rl.sort (Stripable::Sorter (true));
	vector<shared_ptr<Route> > v;
	for (auto const& r : rl) {
		if (!r->is_auditioner () && !r->is_monitor ()) {
			v.push_back (r);
		}
	}
	return v;
}

/** menus take _ as a mnemonic */
string
menu_text (string s)
{
	for (size_t i = 0; (i = s.find ('_', i)) != string::npos; i += 2) {
		s.insert (i, "_");
	}
	return s;
}

string
default_name (Mod::Type t)
{
	int n = 1;
	for (auto const& m : Mod::instance ().modulators ()) {
		if (m.type == t) {
			++n;
		}
	}
	return string_compose ("%1 %2", _(type_names[t]), n);
}

Mod::Modulator
fresh (Mod::Type t)
{
	Mod::Modulator m;
	m.type    = t;
	m.name    = default_name (t);
	m.bipolar = t == Mod::LFO;
	if (t == Mod::Steps) {
		m.beats = .25;
	}
	if (t == Mod::Follower) {
		m.attack  = .005;
		m.release = .15;
	}
	return m;
}

} // namespace

/* ------------------------------------------------------------------- window */

string
ModulationWindow::describe (shared_ptr<AutomationControl> ac)
{
	Session* s = Mod::instance ().session ();
	if (!s || !ac) {
		return string ();
	}
	for (auto const& r : routes (s)) {
		for (auto const& p : mixer_controls (r)) {
			if (p.ac == ac) {
				return r->name () + " / " + p.name;
			}
		}
		for (auto const& pi : plugins (r)) {
			if (std::dynamic_pointer_cast<AutomationControl> (pi->control (ac->parameter ())) == ac) {
				return r->name () + " / " + pi->display_name () + " / " + pi->describe_parameter (ac->parameter ());
			}
		}
	}
	return ac->name ();
}

void
ModulationWindow::session_loaded (Session* s)
{
	Mod::instance ().set_session (s);
	static bool timer = false;
	if (!timer) {
		timer = true;
		Glib::signal_timeout ().connect ([] () { Mod::instance ().prune (); return true; }, 400);
	}
}

ModulationWindow&
ModulationWindow::instance ()
{
	static ModulationWindow* w = new ModulationWindow;
	return *w;
}

#define SPIN(v, lo, hi, step, digits) *Gtk::manage (new Gtk::Adjustment (v, lo, hi, step, 10 * step)), 0, digits

ModulationWindow::ModulationWindow ()
	: ArdourWindow (_("Modulators"))
	, _current (0)
	, _ignore (false)
	, _mine (false)
	, _add (_("Add"))
	, _remove (_("Remove"))
	, _bipolar (_("Both ways around the parameter's value"))
	, _hz (SPIN (1, 0.001, 100, 0.1, 3))
	, _phase (SPIN (0, 0, 360, 15, 0))
	, _width (SPIN (50, 1, 99, 5, 0))
	, _count (SPIN (8, 1, 64, 1, 0))
	, _glide (SPIN (0, 0, 100, 5, 0))
	, _attack (SPIN (10, 0, 30000, 5, 1))
	, _decay (SPIN (200, 0, 30000, 10, 1))
	, _sustain (SPIN (50, 0, 100, 5, 0))
	, _release (SPIN (200, 0, 30000, 10, 1))
	, _threshold (SPIN (-24, -90, 6, 1, 1))
	, _gain (SPIN (0, -40, 60, 1, 1))
	, _value (0, 100, 0.1)
	, _add_param (_("Add parameter"))
	, _add_touched (_("Add last parameter moved"))
	, _midi (_("MIDI Learn"))
{
	set_border_width (10);
	set_default_size (760, 640);

	_store = Gtk::ListStore::create (_cols);
	_view.set_model (_store);
	_view.append_column_editable ("", _cols.on);
	_view.append_column (_("Modulator"), _cols.name);
	_view.append_column (_("Type"), _cols.kind);
	_view.get_column (1)->set_expand (true);
	_view.set_size_request (230, 200);
	_view.get_selection ()->signal_changed ().connect (sigc::mem_fun (*this, &ModulationWindow::selected));
	_store->signal_row_changed ().connect ([this] (Gtk::TreeModel::Path const&, Gtk::TreeModel::iterator const& i) {
		if (_ignore) {
			return;
		}
		Mod::Modulator const* m = Mod::instance ().get ((*i)[_cols.id]);
		if (m && m->enabled != (*i)[_cols.on]) {
			Mod::Modulator x = *m;
			x.enabled        = (*i)[_cols.on];
			_mine            = true;
			Mod::instance ().change (x);
			_mine = false;
		}
	});

	_add.signal_clicked ().connect (sigc::mem_fun (*this, &ModulationWindow::add_menu));
	_remove.signal_clicked ().connect ([this] () { Mod::instance ().remove (_current); });

	_rate_mode.append_text (_("Follows the tempo"));
	_rate_mode.append_text (_("Free (Hz)"));
	for (auto const& p : periods) {
		_beats.append_text (_(p.name));
	}
	for (auto const& n : shape_names) {
		_shape.append_text (_(n));
	}
	_trigger.append_text (_("Notes of a track"));
	_trigger.append_text (_("Level of a track"));
	_trigger.append_text (_("The tempo"));

	Gtk::VBox* t = Gtk::manage (new Gtk::VBox (false, 6));
	auto row = [this, t] (string const& text, Gtk::Widget& w) {
		/* rows that are not of the current type are hidden */
		Gtk::Label* l = Gtk::manage (new Gtk::Label (text));
		l->set_alignment (1, 0.5);
		l->set_size_request (110, -1);
		Gtk::HBox* h = Gtk::manage (new Gtk::HBox (false, 6));
		h->pack_start (*l, false, false);
		h->pack_start (w, true, true);
		h->show_all ();
		h->set_no_show_all ();
		t->pack_start (*h, false, false);
		_rows.push_back (h);
	};
	row (_("Speed:"), _rate_mode);
	row (_("Period:"), _beats);
	row (_("Hz:"), _hz);
	row (_("Start (degrees):"), _phase);
	row (_("Shape:"), _shape);
	row (_("On for (%):"), _width);
	row (_("Steps:"), _step_area);
	row (_("How many:"), _count);
	row (_("Glide (%):"), _glide);
	row (_("Started by:"), _trigger);
	row (_("Listens to:"), _source);
	row (_("Threshold (dB):"), _threshold);
	row (_("Attack (ms):"), _attack);
	row (_("Decay (ms):"), _decay);
	row (_("Sustain (%):"), _sustain);
	row (_("Release (ms):"), _release);
	row (_("Gain (dB):"), _gain);
	row (_("Value (%):"), _value);
	_value.set_digits (1);
	_value.set_value_pos (Gtk::POS_RIGHT);

	_scope.set_size_request (-1, 70);
	_scope.signal_expose_event ().connect (sigc::mem_fun (*this, &ModulationWindow::expose_scope), false);
	_step_area.set_size_request (300, 90);
	_step_area.add_events (Gdk::BUTTON_PRESS_MASK | Gdk::POINTER_MOTION_MASK);
	_step_area.signal_expose_event ().connect (sigc::mem_fun (*this, &ModulationWindow::expose_steps), false);
	_step_area.signal_button_press_event ().connect ([this] (GdkEventButton* ev) { return step_mouse (ev->x, ev->y); }, false);
	_step_area.signal_motion_notify_event ().connect ([this] (GdkEventMotion* ev) { return (ev->state & GDK_BUTTON1_MASK) && step_mouse (ev->x, ev->y); }, false);

	Gtk::HBox* nb = Gtk::manage (new Gtk::HBox (false, 6));
	nb->pack_start (*Gtk::manage (new Gtk::Label (_("Name:"))), false, false);
	nb->pack_start (_name, true, true);
	_settings.set_spacing (8);
	_settings.pack_start (*nb, false, false);
	_settings.pack_start (_scope, false, false);
	_settings.pack_start (*t, false, false);
	_settings.pack_start (_bipolar, false, false);

	auto changed_by_user = [this] () { apply (); };
	for (Gtk::ComboBoxText* c : { &_rate_mode, &_beats, &_shape, &_trigger, &_source }) {
		c->signal_changed ().connect (changed_by_user);
	}
	for (Gtk::SpinButton* s : { &_hz, &_phase, &_width, &_count, &_glide, &_attack, &_decay, &_sustain, &_release, &_threshold, &_gain }) {
		s->signal_value_changed ().connect (changed_by_user);
	}
	_value.signal_value_changed ().connect (changed_by_user);
	_bipolar.signal_toggled ().connect (changed_by_user);
	_name.signal_changed ().connect (changed_by_user);

	Gtk::HBox* lb = Gtk::manage (new Gtk::HBox (true, 6));
	lb->pack_start (_add);
	lb->pack_start (_remove);
	Gtk::VBox* left = Gtk::manage (new Gtk::VBox (false, 6));
	left->pack_start (_view, true, true);
	left->pack_start (*lb, false, false);
	Gtk::HBox* top = Gtk::manage (new Gtk::HBox (false, 12));
	top->pack_start (*left, false, false);
	top->pack_start (_settings, true, true);

	_add_param.signal_clicked ().connect (sigc::mem_fun (*this, &ModulationWindow::param_menu));
	_add_touched.signal_clicked ().connect ([this] () {
		if (_session) {
			add_link (std::dynamic_pointer_cast<AutomationControl> (ArtesaLastMoved::get ()));
		}
	});
	Gtk::HBox* pb = Gtk::manage (new Gtk::HBox (false, 6));
	pb->pack_start (_add_param, false, false);
	pb->pack_start (_add_touched, false, false);
	pb->pack_start (_hint, true, true);
	pb->pack_start (_midi, false, false);
	_midi.signal_clicked ().connect (sigc::mem_fun (*this, &ModulationWindow::midi_menu));
	_midi.set_tooltip_text (_("Give a knob of a MIDI controller to a setting of this modulator, or to how much it moves a parameter"));
	ArtesaMidiLearn::attach (_value, [this] () { return Mod::instance ().setting (_current, Mod::SValue); });
	_hint.set_alignment (0, 0.5);
	_hint.set_ellipsize (Pango::ELLIPSIZE_MIDDLE);

	_links.set_spacing (2);
	_links_scroll.set_policy (Gtk::POLICY_NEVER, Gtk::POLICY_AUTOMATIC);
	_links_scroll.add (_links);
	_links_scroll.set_size_request (-1, 130);

	Gtk::Label* what = Gtk::manage (new Gtk::Label (_("Moves these parameters, around the value they have (how much, % of their range):")));
	what->set_alignment (0, 0.5);

	Gtk::VBox* v = Gtk::manage (new Gtk::VBox (false, 8));
	v->pack_start (*top, false, false);
	v->pack_start (*what, false, false);
	v->pack_start (_links_scroll, true, true);
	v->pack_start (*pb, false, false);
	add (*v);
	v->show_all ();

	Mod::instance ().Changed.connect (_changed_connection, invalidator (*this), std::bind (&ModulationWindow::changed, this), gui_context ());
	Mod::instance ().SettingsTaken.connect (_taken_connection, invalidator (*this), std::bind (&ModulationWindow::taken, this), gui_context ());
	Glib::signal_timeout ().connect (sigc::mem_fun (*this, &ModulationWindow::tick), 50);
	changed ();
}

void
ModulationWindow::show_for (shared_ptr<PluginInsert> pi)
{
	_plugin = pi;
	present ();
}

Mod::Modulator const*
ModulationWindow::current () const
{
	return Mod::instance ().get (_current);
}

void
ModulationWindow::changed ()
{
	if (_mine) {
		return;
	}
	set_session (Mod::instance ().session ());
	fill_list ();
	fill_settings ();
	fill_links ();
}

/** a MIDI controller moved something */
void
ModulationWindow::taken ()
{
	if (_mine) {
		return;
	}
	fill_list ();
	fill_settings ();
	fill_links ();
}

void
ModulationWindow::midi_menu ()
{
	Mod::Modulator const* m = current ();
	if (!m) {
		return;
	}
	uint32_t const id = m->id;
	_menu.reset (new Gtk::Menu);
	auto item = [this, id] (string const& text, Mod::Setting s, PBD::ID const& control) {
		Gtk::MenuItem* i = Gtk::manage (new Gtk::MenuItem (text));
		i->signal_activate ().connect ([id, s, control] () {
			Glib::signal_idle ().connect_once ([id, s, control] () { ArtesaMidiLearn::learn (Mod::instance ().setting (id, s, control)); });
		});
		_menu->append (*i);
	};
	for (auto const& s : Mod::instance ().settings (*m)) {
		item (Mod::setting_name (s), s, PBD::ID (0));
	}
	for (auto const& l : Mod::instance ().links ()) {
		if (l.modulator == id && l.resolved) {
			item (string_compose ("%1: %2", Mod::setting_name (Mod::SDepth), l.name), Mod::SDepth, l.control_id);
		}
	}
	_menu->append (*Gtk::manage (new Gtk::SeparatorMenuItem));
	Gtk::MenuItem* i = Gtk::manage (new Gtk::MenuItem (_("MIDI Assignments...")));
	i->signal_activate ().connect ([] () { MidiAssignmentsWindow::instance ().present (); });
	_menu->append (*i);
	_menu->show_all ();
	_menu->popup (1, gtk_get_current_event_time ());
}

void
ModulationWindow::fill_list ()
{
	_ignore = true;
	_store->clear ();
	if (!current ()) {
		_current = Mod::instance ().modulators ().empty () ? 0 : Mod::instance ().modulators ().back ().id;
		_history.clear ();
	}
	for (auto const& m : Mod::instance ().modulators ()) {
		Gtk::TreeModel::Row r = *_store->append ();
		r[_cols.on]           = m.enabled;
		r[_cols.name]         = m.name;
		r[_cols.kind]         = _(type_names[m.type]);
		r[_cols.id]           = m.id;
		if (m.id == _current) {
			_view.get_selection ()->select (r);
		}
	}
	_ignore = false;
}

void
ModulationWindow::selected ()
{
	if (_ignore) {
		return;
	}
	Gtk::TreeModel::iterator i = _view.get_selection ()->get_selected ();
	if (i && (*i)[_cols.id] != _current) {
		_current = (*i)[_cols.id];
		_history.clear ();
		fill_settings ();
		fill_links ();
	}
}

void
ModulationWindow::fill_settings ()
{
	Mod::Modulator const* m = current ();
	_settings.set_sensitive (m != 0);
	_remove.set_sensitive (m != 0);
	_add.set_sensitive (Mod::instance ().session () != 0);
	_add_param.set_sensitive (m != 0);
	_midi.set_sensitive (m != 0);

	vector<bool> on (_rows.size (), false);
	if (m) {
		bool const osc   = m->type == Mod::LFO || m->type == Mod::Steps || (m->type == Mod::Envelope && m->trigger == Mod::TriggerTempo);
		bool const hears = m->type == Mod::Follower || (m->type == Mod::Envelope && m->trigger != Mod::TriggerTempo);
		on[RRate] = on[RPhase] = osc;
		on[RBeats]     = osc && m->sync;
		on[RHz]        = osc && !m->sync;
		on[RShape]     = m->type == Mod::LFO;
		on[RWidth]     = (m->type == Mod::LFO && m->shape == Mod::Square) || (m->type == Mod::Envelope && osc);
		on[RSteps] = on[RCount] = on[RGlide] = m->type == Mod::Steps;
		on[RTrigger]   = m->type == Mod::Envelope;
		on[RSource]    = hears;
		on[RThreshold] = m->type == Mod::Envelope && m->trigger == Mod::TriggerLevel;
		on[RAttack] = on[RRelease] = m->type == Mod::Envelope || m->type == Mod::Follower;
		on[RDecay] = on[RSustain] = m->type == Mod::Envelope;
		on[RGain]  = m->type == Mod::Follower;
		on[RValue] = m->type == Mod::Macro;
	}
	for (size_t i = 0; i < _rows.size (); ++i) {
		if (on[i]) {
			_rows[i]->show ();
		} else {
			_rows[i]->hide ();
		}
	}
	if (!m) {
		return;
	}

	_ignore = true;
	if (_name.get_text () != m->name) {
		_name.set_text (m->name);
	}
	_bipolar.set_active (m->bipolar);
	_rate_mode.set_active (m->sync ? 0 : 1);
	int    best = 0, n = 0;
	double d    = 1e9;
	for (auto const& p : periods) {
		if (fabs (p.beats - m->beats) < d) {
			d    = fabs (p.beats - m->beats);
			best = n;
		}
		++n;
	}
	_beats.set_active (best);
	_hz.set_value (m->hz);
	_phase.set_value (m->phase * 360);
	_shape.set_active (m->shape);
	_width.set_value (m->width * 100);
	_steps = m->steps;
	_count.set_value (std::max<size_t> (1, m->steps.size ()));
	_glide.set_value (m->glide * 100);
	_attack.set_value (m->attack * 1000);
	_decay.set_value (m->decay * 1000);
	_sustain.set_value (m->sustain * 100);
	_release.set_value (m->release * 1000);
	_threshold.set_value (m->threshold_db);
	_gain.set_value (m->gain_db);
	_value.set_value (m->value * 100);
	_trigger.set_active (m->trigger);

	_source.clear_items ();
	_source_ids.clear ();
	if (Session* s = Mod::instance ().session ()) {
		n = 0;
		for (auto const& r : routes (s)) {
			_source.append_text (r->name ());
			_source_ids.push_back (r->id ());
			if (r->id () == m->source) {
				_source.set_active (n);
			}
			++n;
		}
	}
	_ignore = false;
	_step_area.queue_draw ();
}

void
ModulationWindow::apply ()
{
	Mod::Modulator const* m = current ();
	if (_ignore || !m) {
		return;
	}
	Mod::Modulator x = *m;
	x.name           = _name.get_text ();
	x.bipolar        = _bipolar.get_active ();
	x.sync           = _rate_mode.get_active_row_number () != 1;
	int const p      = _beats.get_active_row_number ();
	if (p >= 0) {
		x.beats = periods[p].beats;
	}
	x.hz    = _hz.get_value ();
	x.phase = _phase.get_value () / 360;
	x.shape = (Mod::Shape)std::max (0, _shape.get_active_row_number ());
	x.width = _width.get_value () / 100;
	if (x.type == Mod::Steps) {
		_steps.resize (_count.get_value_as_int (), .5f);
		x.steps = _steps;
	}
	x.glide        = _glide.get_value () / 100;
	x.attack       = _attack.get_value () / 1000;
	x.decay        = _decay.get_value () / 1000;
	x.sustain      = _sustain.get_value () / 100;
	x.release      = _release.get_value () / 1000;
	x.threshold_db = _threshold.get_value ();
	x.gain_db      = _gain.get_value ();
	x.value        = _value.get_value () / 100;
	x.trigger      = (Mod::Trigger)std::max (0, _trigger.get_active_row_number ());
	int const s    = _source.get_active_row_number ();
	if (s >= 0 && s < (int)_source_ids.size ()) {
		x.source = _source_ids[s];
	}

	bool const relayout = x.sync != m->sync || x.shape != m->shape || x.trigger != m->trigger;
	_mine               = true;
	Mod::instance ().change (x);
	_mine = false;

	_ignore = true;
	for (auto const& i : _store->children ()) {
		if (i[_cols.id] == _current) {
			i[_cols.name] = x.name;
		}
	}
	_ignore = false;
	if (relayout) {
		/* not from inside the combo's own signal */
		Glib::signal_idle ().connect_once (sigc::mem_fun (*this, &ModulationWindow::fill_settings));
	}
	_step_area.queue_draw ();
}

void
ModulationWindow::fill_links ()
{
	for (auto const& w : _links.get_children ()) {
		_links.remove (*w); /* managed: this deletes it */
	}
	for (auto const& l : Mod::instance ().links ()) {
		if (l.modulator != _current) {
			continue;
		}
		Gtk::HBox*  h    = Gtk::manage (new Gtk::HBox (false, 6));
		Gtk::Label* name = Gtk::manage (new Gtk::Label (l.resolved ? l.name : string_compose (_("%1 (missing)"), l.name)));
		name->set_alignment (0, 0.5);
		name->set_ellipsize (Pango::ELLIPSIZE_MIDDLE);
		name->set_size_request (330, -1);
		Gtk::HScale* depth = Gtk::manage (new Gtk::HScale (-100, 100, 1));
		depth->set_digits (0);
		depth->set_value_pos (Gtk::POS_RIGHT);
		depth->set_value (l.depth * 100);
		Gtk::Button* x = Gtk::manage (new Gtk::Button (_("Remove")));

		uint32_t const                   id  = l.modulator;
		PBD::ID const                    cid = l.control_id;
		std::weak_ptr<AutomationControl> w   = l.control;
		string const                     n   = l.name;
		depth->signal_value_changed ().connect ([this, depth, id, w, n] () {
			if (shared_ptr<AutomationControl> ac = w.lock ()) {
				_mine = true;
				Mod::instance ().link (id, ac, depth->get_value () / 100, n);
				_mine = false;
			}
		});
		x->signal_clicked ().connect ([id, cid] () {
			/* the button goes away with it */
			Glib::signal_idle ().connect_once ([id, cid] () { Mod::instance ().unlink (id, cid); });
		});
		h->pack_start (*name, false, false);
		h->pack_start (*depth, true, true);
		h->pack_start (*x, false, false);
		h->show_all ();
		_links.pack_start (*h, false, false);
	}
}

void
ModulationWindow::add_link (shared_ptr<AutomationControl> ac)
{
	if (!ac || !_current) {
		return;
	}
	Mod::Modulator const* m = current ();
	Mod::instance ().link (_current, ac, m && m->bipolar ? .25 : .5, describe (ac));
}

void
ModulationWindow::add_menu ()
{
	_menu.reset (new Gtk::Menu);
	for (int t = Mod::LFO; t <= Mod::Macro; ++t) {
		Gtk::MenuItem* i = Gtk::manage (new Gtk::MenuItem (_(type_names[t])));
		i->signal_activate ().connect ([this, t] () {
			uint32_t const id = Mod::instance ().add (fresh ((Mod::Type)t));
			_current          = id;
			changed ();
		});
		_menu->append (*i);
	}
	_menu->show_all ();
	_menu->popup (1, gtk_get_current_event_time ());
}

void
ModulationWindow::add_params (Gtk::Menu& menu, shared_ptr<PluginInsert> pi, std::function<void (shared_ptr<AutomationControl>)> const& f)
{
	vector<Param> const v    = plugin_params (pi);
	size_t const        page = 30;
	Gtk::Menu*          m    = &menu;
	for (size_t n = 0; n < v.size (); ++n) {
		if (v.size () > page && n % page == 0) {
			m = Gtk::manage (new Gtk::Menu);
			Gtk::MenuItem* i = Gtk::manage (new Gtk::MenuItem (string_compose ("%1 – %2", n + 1, std::min (v.size (), n + page))));
			i->set_submenu (*m);
			menu.append (*i);
		}
		Gtk::MenuItem*                   i = Gtk::manage (new Gtk::MenuItem (v[n].name));
		std::weak_ptr<AutomationControl> w = v[n].ac;
		i->signal_activate ().connect ([f, w] () { f (w.lock ()); });
		m->append (*i);
	}
}

void
ModulationWindow::param_menu ()
{
	Session* s = Mod::instance ().session ();
	if (!s) {
		return;
	}
	auto link = [this] (shared_ptr<AutomationControl> ac) { add_link (ac); };
	_menu.reset (new Gtk::Menu);
	if (shared_ptr<PluginInsert> pi = _plugin.lock ()) {
		Gtk::Menu* m = Gtk::manage (new Gtk::Menu);
		add_params (*m, pi, link);
		Gtk::MenuItem* i = Gtk::manage (new Gtk::MenuItem (pi->display_name ()));
		i->set_submenu (*m);
		_menu->append (*i);
		_menu->append (*Gtk::manage (new Gtk::SeparatorMenuItem));
	}
	for (auto const& r : routes (s)) {
		Gtk::Menu* m = Gtk::manage (new Gtk::Menu);
		for (auto const& p : mixer_controls (r)) {
			Gtk::MenuItem*                   i = Gtk::manage (new Gtk::MenuItem (p.name));
			std::weak_ptr<AutomationControl> w = p.ac;
			i->signal_activate ().connect ([this, w] () { add_link (w.lock ()); });
			m->append (*i);
		}
		for (auto const& pi : plugins (r)) {
			Gtk::Menu* pm = Gtk::manage (new Gtk::Menu);
			add_params (*pm, pi, link);
			Gtk::MenuItem* i = Gtk::manage (new Gtk::MenuItem (pi->display_name ()));
			i->set_submenu (*pm);
			m->append (*i);
		}
		Gtk::MenuItem* i = Gtk::manage (new Gtk::MenuItem (r->name ()));
		i->set_submenu (*m);
		_menu->append (*i);
	}
	_menu->show_all ();
	_menu->popup (1, gtk_get_current_event_time ());
}

bool
ModulationWindow::tick ()
{
	if (!get_visible ()) {
		return true;
	}
	if (_current) {
		_history.push_back (Mod::instance ().output (_current));
		while (_history.size () > 120) { /* 6 s */
			_history.pop_front ();
		}
		_scope.queue_draw ();
	}
	shared_ptr<AutomationControl> ac = _session ? std::dynamic_pointer_cast<AutomationControl> (ArtesaLastMoved::get ()) : shared_ptr<AutomationControl> ();
	bool const                    ok = ac && _current && Mod::instance ().can_modulate (ac);
	_add_touched.set_sensitive (ok);
	string const text = ok ? describe (ac) : string ();
	if (_hint.get_text () != text) {
		_hint.set_text (text);
	}
	return true;
}

bool
ModulationWindow::expose_scope (GdkEventExpose* ev)
{
	Cairo::RefPtr<Cairo::Context> cr = _scope.get_window ()->create_cairo_context ();
	double const                  w = _scope.get_width (), h = _scope.get_height ();
	cr->rectangle (ev->area.x, ev->area.y, ev->area.width, ev->area.height);
	cr->clip ();
	cr->set_source_rgb (.11, .12, .13);
	cr->paint ();
	Mod::Modulator const* m = current ();
	if (!m) {
		return true;
	}
	double const top = 6, span = h - 12;
	auto         y = [&] (float v) { return top + span * (m->bipolar ? .5 - .5 * v : 1 - v); };
	cr->set_line_width (1);
	cr->set_source_rgb (.3, .32, .34);
	cr->move_to (0, floor (y (0)) + .5);
	cr->line_to (w, floor (y (0)) + .5);
	cr->stroke ();
	cr->set_source_rgb (.35, .75, .95);
	cr->set_line_width (1.5);
	for (size_t i = 0; i < _history.size (); ++i) {
		double const x = w * (i + 120 - _history.size ()) / 119.;
		if (i) {
			cr->line_to (x, y (_history[i]));
		} else {
			cr->move_to (x, y (_history[i]));
		}
	}
	cr->stroke ();
	return true;
}

bool
ModulationWindow::expose_steps (GdkEventExpose*)
{
	Cairo::RefPtr<Cairo::Context> cr = _step_area.get_window ()->create_cairo_context ();
	double const                  w = _step_area.get_width (), h = _step_area.get_height ();
	cr->set_source_rgb (.11, .12, .13);
	cr->paint ();
	size_t const n = _steps.size ();
	for (size_t i = 0; i < n; ++i) {
		double const x = w * i / n, bw = w / n;
		cr->set_source_rgb (.2, .22, .24);
		cr->rectangle (x + 1, 0, bw - 2, h);
		cr->fill ();
		double const v = std::max (1., h * _steps[i]);
		cr->set_source_rgb (.35, .75, .95);
		cr->rectangle (x + 1, h - v, bw - 2, v);
		cr->fill ();
	}
	return true;
}

bool
ModulationWindow::step_mouse (double x, double y)
{
	if (_steps.empty ()) {
		return true;
	}
	int const i = std::max (0, std::min ((int)_steps.size () - 1, (int)(x / _step_area.get_width () * _steps.size ())));
	_steps[i]   = std::max (0., std::min (1., 1 - y / _step_area.get_height ()));
	apply ();
	return true;
}

/* --------------------------------------------------------------------- MCP */

namespace ArtesaRemoteGUI {

static void
modulator_json (std::ostringstream& out, Mod::Modulator const& m)
{
	out << "{\"id\":" << m.id << ",\"type\":" << q (type_ids[m.type]) << ",\"name\":" << q (m.name) << ",\"enabled\":" << b (m.enabled)
	    << ",\"bipolar\":" << b (m.bipolar) << ",\"output\":" << num (Mod::instance ().output (m.id));
	bool const osc = m.type == Mod::LFO || m.type == Mod::Steps || (m.type == Mod::Envelope && m.trigger == Mod::TriggerTempo);
	if (osc) {
		out << ",\"sync\":" << b (m.sync) << ",\"beats\":" << num (m.beats) << ",\"hz\":" << num (m.hz) << ",\"phase\":" << num (m.phase);
	}
	if (m.type == Mod::LFO) {
		out << ",\"shape\":" << q (shape_ids[m.shape]) << ",\"width\":" << num (m.width);
	}
	if (m.type == Mod::Steps) {
		out << ",\"glide\":" << num (m.glide) << ",\"steps\":[";
		for (size_t i = 0; i < m.steps.size (); ++i) {
			out << (i ? "," : "") << num (m.steps[i]);
		}
		out << "]";
	}
	if (m.type == Mod::Envelope) {
		out << ",\"trigger\":" << q (trigger_ids[m.trigger]) << ",\"width\":" << num (m.width) << ",\"decay\":" << num (m.decay)
		    << ",\"sustain\":" << num (m.sustain) << ",\"thresholdDb\":" << num (m.threshold_db);
	}
	if (m.type == Mod::Envelope || m.type == Mod::Follower) {
		out << ",\"attack\":" << num (m.attack) << ",\"release\":" << num (m.release) << ",\"sourceTrackId\":" << q (m.source.to_s ());
	}
	if (m.type == Mod::Follower) {
		out << ",\"gainDb\":" << num (m.gain_db);
	}
	if (m.type == Mod::Macro) {
		out << ",\"value\":" << num (m.value);
	}
	out << ",\"targets\":[";
	bool first = true;
	for (auto const& l : Mod::instance ().links ()) {
		if (l.modulator != m.id) {
			continue;
		}
		out << (first ? "" : ",") << "{\"controlId\":" << q (l.control_id.to_s ()) << ",\"name\":" << q (l.name) << ",\"depth\":" << num (l.depth);
		if (shared_ptr<AutomationControl> ac = l.control.lock ()) {
			out << ",\"value\":" << num (ac->get_value ()) << ",\"modulatedValue\":" << num (ac->modulated_value ());
		} else {
			out << ",\"missing\":true";
		}
		out << "}";
		first = false;
	}
	out << "]}";
}

/** what is in `a`, over `m` */
static bool
read_modulator (pt::ptree const& a, Mod::Modulator& m, string& err)
{
	auto pick = [&] (char const* key, char const* const* ids, int n, int& v) {
		if (auto s = get_str (a, key)) {
			for (int i = 0; i < n; ++i) {
				if (*s == ids[i]) {
					v = i;
					return true;
				}
			}
			err = string ("Unknown value for ") + key;
			return false;
		}
		return true;
	};
	int shape = m.shape, trigger = m.trigger;
	if (!pick ("shape", shape_ids, 7, shape) || !pick ("trigger", trigger_ids, 3, trigger)) {
		return false;
	}
	m.shape   = (Mod::Shape)shape;
	m.trigger = (Mod::Trigger)trigger;
	struct { char const* key; double* v; } const nums[] = {
		{ "beats", &m.beats }, { "hz", &m.hz }, { "phase", &m.phase }, { "width", &m.width }, { "glide", &m.glide }, { "attack", &m.attack },
		{ "decay", &m.decay }, { "sustain", &m.sustain }, { "release", &m.release }, { "thresholdDb", &m.threshold_db }, { "gainDb", &m.gain_db }, { "value", &m.value },
	};
	for (auto const& n : nums) {
		if (auto v = get_num (a, n.key)) {
			*n.v = *v;
		}
	}
	/* the kind of speed that is given is the one that is meant */
	if (get_num (a, "hz") && !get_num (a, "beats")) {
		m.sync = false;
	} else if (get_num (a, "beats")) {
		m.sync = true;
	}
	if (auto v = get_bool (a, "sync")) {
		m.sync = *v;
	}
	if (auto v = get_bool (a, "enabled")) {
		m.enabled = *v;
	}
	if (auto v = get_bool (a, "bipolar")) {
		m.bipolar = *v;
	}
	if (auto v = get_str (a, "name")) {
		m.name = *v;
	}
	if (auto v = get_str (a, "sourceTrackId")) {
		shared_ptr<Route> r = route_by_id (*v);
		if (!r) {
			err = "No track or bus with that id";
			return false;
		}
		m.source = r->id ();
	}
	if (a.get_child_optional ("steps")) {
		m.steps.clear ();
		for (auto const& s : get_str_array (a, "steps")) {
			m.steps.push_back (atof (s.c_str ()));
		}
		if (m.steps.empty () || m.steps.size () > 64) {
			err = "steps: 1 to 64 numbers between 0 and 1";
			return false;
		}
	}
	return true;
}

#define MOD_FIELDS                                                                                                                                   \
	"\"name\":{\"type\":\"string\"},\"enabled\":{\"type\":\"boolean\"},\"bipolar\":{\"type\":\"boolean\"},\"sync\":{\"type\":\"boolean\"},"          \
	"\"beats\":{\"type\":\"number\"},\"hz\":{\"type\":\"number\"},\"phase\":{\"type\":\"number\"},"                                                  \
	"\"shape\":{\"type\":\"string\",\"enum\":[\"sine\",\"triangle\",\"sawUp\",\"sawDown\",\"square\",\"sampleHold\",\"smoothRandom\"]},"             \
	"\"width\":{\"type\":\"number\"},\"steps\":{\"type\":\"array\",\"items\":{\"type\":\"number\"}},\"glide\":{\"type\":\"number\"},"                \
	"\"trigger\":{\"type\":\"string\",\"enum\":[\"notes\",\"level\",\"tempo\"]},\"sourceTrackId\":{\"type\":\"string\"},"                            \
	"\"thresholdDb\":{\"type\":\"number\"},\"attack\":{\"type\":\"number\"},\"decay\":{\"type\":\"number\"},\"sustain\":{\"type\":\"number\"},"      \
	"\"release\":{\"type\":\"number\"},\"gainDb\":{\"type\":\"number\"},\"value\":{\"type\":\"number\"}"

#define MOD_HELP                                                                                                                                     \
	"beats: period in quarter notes, following the tempo (for steps, of one step); or hz: free speed. phase, width, glide, sustain, value and steps " \
	"go from 0 to 1. attack, decay and release are seconds. bipolar: moves both ways around the parameter's value. follower: follows the level of "  \
	"sourceTrackId, times gainDb. envelope: started by the notes of a MIDI track, by the level of a track going over thresholdDb, or by the tempo "  \
	"(width: how long it is held). macro: one value for many parameters."

void
register_modulation_tools ()
{
	add ("modulation/list", "Modulators: list", "The modulators of the session, their settings, and the parameters each one moves.",
	     "{\"type\":\"object\",\"properties\":{},\"additionalProperties\":false}",
	     [] (pt::ptree const&, std::ostringstream& out, string&) {
		     out << "{\"modulators\":[";
		     bool first = true;
		     for (auto const& m : Mod::instance ().modulators ()) {
			     out << (first ? "" : ",");
			     modulator_json (out, m);
			     first = false;
		     }
		     out << "]}";
		     return true;
	     });
	add ("modulation/add", "Modulators: add",
	     "Add a modulator; then use modulation/link to choose what it moves. " MOD_HELP,
	     "{\"type\":\"object\",\"properties\":{\"type\":{\"type\":\"string\",\"enum\":[\"lfo\",\"steps\",\"envelope\",\"follower\",\"macro\"]}," MOD_FIELDS "},"
	     "\"required\":[\"type\"],\"additionalProperties\":false}",
	     [] (pt::ptree const& a, std::ostringstream& out, string& err) {
		     if (!Mod::instance ().session ()) {
			     err = "No session loaded";
			     return false;
		     }
		     string const t = get_str (a, "type").value_or ("");
		     for (int i = 0; i < 5; ++i) {
			     if (t == type_ids[i]) {
				     Mod::Modulator m = fresh ((Mod::Type)i);
				     if (!read_modulator (a, m, err)) {
					     return false;
				     }
				     modulator_json (out, *Mod::instance ().get (Mod::instance ().add (m)));
				     return true;
			     }
		     }
		     err = "Unknown type";
		     return false;
	     });
	add ("modulation/set", "Modulators: change", "Change a modulator; only what is given. " MOD_HELP,
	     "{\"type\":\"object\",\"properties\":{\"id\":{\"type\":\"integer\"}," MOD_FIELDS "},\"required\":[\"id\"],\"additionalProperties\":false}",
	     [] (pt::ptree const& a, std::ostringstream& out, string& err) {
		     Mod::Modulator const* c = Mod::instance ().get (get_num (a, "id").value_or (0));
		     if (!c) {
			     err = "No modulator with that id (see modulation/list)";
			     return false;
		     }
		     Mod::Modulator m = *c;
		     if (!read_modulator (a, m, err)) {
			     return false;
		     }
		     Mod::instance ().change (m);
		     modulator_json (out, *Mod::instance ().get (m.id));
		     return true;
	     });
	add ("modulation/remove", "Modulators: remove", "Remove a modulator. What it moved stays at its own value.",
	     "{\"type\":\"object\",\"properties\":{\"id\":{\"type\":\"integer\"}},\"required\":[\"id\"],\"additionalProperties\":false}",
	     [] (pt::ptree const& a, std::ostringstream& out, string& err) {
		     uint32_t const id = get_num (a, "id").value_or (0);
		     if (!Mod::instance ().get (id)) {
			     err = "No modulator with that id (see modulation/list)";
			     return false;
		     }
		     Mod::instance ().remove (id);
		     out << "{\"removed\":" << id << "}";
		     return true;
	     });
	add ("modulation/link", "Modulators: move a parameter",
	     "Let a modulator move a parameter (controlId from controls/list): any automatable plugin parameter, a fader, trim, send level, pan or pan "
	     "width. depth: -1 to 1 of the parameter's whole range (as its slider shows it); 0 removes the link. Again with another depth: changes it. "
	     "The parameter's own value or automation is not changed: the modulator moves around it.",
	     "{\"type\":\"object\",\"properties\":{\"id\":{\"type\":\"integer\"},\"controlId\":{\"type\":\"string\"},\"depth\":{\"type\":\"number\"}},"
	     "\"required\":[\"id\",\"controlId\",\"depth\"],\"additionalProperties\":false}",
	     [] (pt::ptree const& a, std::ostringstream& out, string& err) {
		     uint32_t const id = get_num (a, "id").value_or (0);
		     double const   d  = get_num (a, "depth").value_or (0);
		     if (!Mod::instance ().get (id)) {
			     err = "No modulator with that id (see modulation/list)";
			     return false;
		     }
		     string const cid = get_str (a, "controlId").value_or ("");
		     PBD::ID      pid;
		     if (d == 0 && parse_id (cid, pid)) {
			     Mod::instance ().unlink (id, pid);
		     } else {
			     shared_ptr<AutomationControl> ac = control_by_id (cid);
			     if (!ac) {
				     err = "No control with that id (see controls/list)";
				     return false;
			     }
			     if (!Mod::instance ().link (id, ac, d, ModulationWindow::describe (ac))) {
				     err = "This control cannot be modulated";
				     return false;
			     }
		     }
		     modulator_json (out, *Mod::instance ().get (id));
		     return true;
	     });
	add ("plugins/oversampling", "Plugin: oversampling",
	     "Run one plugin of a track at 2 or 4 times the sample rate of the session (at most 192 kHz), against the aliasing of distortion, saturation, "
	     "clippers and fast compressors. Only JSFX and VST3 plugins with audio inputs. factor 1 is off. exportOnly: 1x while playing, the factor for "
	     "export, bounce and freeze. Without factor: just reports. pluginIndex: as in controls/list.",
	     "{\"type\":\"object\",\"properties\":{\"trackId\":{\"type\":\"string\"},\"pluginIndex\":{\"type\":\"integer\"},"
	     "\"factor\":{\"type\":\"integer\",\"enum\":[1,2,4]},\"exportOnly\":{\"type\":\"boolean\"}},\"required\":[\"trackId\",\"pluginIndex\"],\"additionalProperties\":false}",
	     [] (pt::ptree const& a, std::ostringstream& out, string& err) {
		     shared_ptr<Route> r = route_by_id (get_str (a, "trackId").value_or (""));
		     if (!r) {
			     err = "No track or bus with that id";
			     return false;
		     }
		     shared_ptr<PluginInsert> pi = std::dynamic_pointer_cast<PluginInsert> (r->nth_plugin (get_num (a, "pluginIndex").value_or (0)));
		     if (!pi) {
			     err = "No plugin with that index";
			     return false;
		     }
		     shared_ptr<Plugin> p = pi->plugin ();
		     if (auto f = get_num (a, "factor")) {
			     if (*f != 1 && *f != 2 && *f != 4) {
				     err = "factor must be 1, 2 or 4";
				     return false;
			     }
			     if (*f > p->max_oversampling ()) {
				     err = p->can_oversample () ? "That would be more than 192 kHz" : "Only JSFX and VST3 plugins with audio inputs and outputs can be oversampled";
				     return false;
			     }
			     if (!pi->set_oversampling (*f, a.get<bool> ("exportOnly", false))) {
				     err = "The plugin does not work at that rate";
				     return false;
			     }
		     }
		     out << "{\"plugin\":" << q (pi->name ()) << ",\"supported\":" << b (pi->can_oversample ()) << ",\"factor\":" << p->oversampling ()
		         << ",\"exportOnly\":" << b (p->oversampling_export_only ()) << ",\"maxFactor\":" << p->max_oversampling ()
		         << ",\"latencySamples\":" << pi->effective_latency () << "}";
		     return true;
	     });
	add ("plugins/compare", "Plugin: hear what it does",
	     "Listening aids for one plugin of a track. mode delta: only the difference between its output and its input. matched: the input instead of "
	     "the output, at the output's loudness (a fair bypass; it needs some 0.4 s of signal to measure). normal: neither. Never exported or saved. "
	     "Without mode: just reports. pluginIndex: as in controls/list.",
	     "{\"type\":\"object\",\"properties\":{\"trackId\":{\"type\":\"string\"},\"pluginIndex\":{\"type\":\"integer\"},"
	     "\"mode\":{\"type\":\"string\",\"enum\":[\"normal\",\"delta\",\"matched\"]}},\"required\":[\"trackId\",\"pluginIndex\"],\"additionalProperties\":false}",
	     [] (pt::ptree const& a, std::ostringstream& out, string& err) {
		     shared_ptr<Route> r = route_by_id (get_str (a, "trackId").value_or (""));
		     if (!r) {
			     err = "No track or bus with that id";
			     return false;
		     }
		     shared_ptr<PluginInsert> pi = std::dynamic_pointer_cast<PluginInsert> (r->nth_plugin (get_num (a, "pluginIndex").value_or (0)));
		     if (!pi) {
			     err = "No plugin with that index";
			     return false;
		     }
		     if (auto m = get_str (a, "mode")) {
			     if (!pi->can_compare ()) {
				     err = "This plugin has no audio input to compare with";
				     return false;
			     }
			     pi->set_compare_mode (*m == "delta" ? ArtesaCompare::Delta : *m == "matched" ? ArtesaCompare::Matched : ArtesaCompare::Normal);
		     }
		     char const* const names[] = { "normal", "delta", "matched" };
		     out << "{\"plugin\":" << q (pi->name ()) << ",\"mode\":" << q (names[pi->compare_mode ()]) << ",\"measured\":" << b (pi->compare_ready ())
		         << ",\"loudnessChangeDb\":" << (pi->compare_ready () ? num (pi->compare_gain_db ()) : string ("null")) << "}";
		     return true;
	     });
}

} // namespace ArtesaRemoteGUI
