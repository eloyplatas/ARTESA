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

#include <ytkmm/checkbutton.h>
#include <ytkmm/checkmenuitem.h>
#include <ytkmm/comboboxtext.h>
#include <ytkmm/menuitem.h>
#include <ytkmm/separatormenuitem.h>
#include <ytkmm/sizegroup.h>
#include <ytkmm/spinbutton.h>

#include "gtkmm2ext/utils.h"

#include "pbd/compose.h"
#include "pbd/convert.h"
#include "pbd/unwind.h"

#include "control_protocol/control_protocol.h"

#include "ardour/artesa_modulation.h"
#include "ardour/audioengine.h"
#include "ardour/automation_control.h"
#include "ardour/control_protocol_manager.h"
#include "ardour/monitor_control.h"
#include "ardour/plugin_insert.h"
#include "ardour/port.h"
#include "ardour/route.h"
#include "ardour/session.h"
#include "ardour/solo_isolate_control.h"
#include "ardour/stripable.h"

#include "widgets/binding_proxy.h"
#include "widgets/popup.h"

#include "ardour_message.h"
#include "artesa_midi_learn.h"
#include "artesa_modulation_window.h"
#include "artesa_remote.h"
#include "gui_thread.h"
#include "keyboard.h"

#include "pbd/i18n.h"

using namespace ARDOUR;
using std::shared_ptr;
using std::string;
using std::vector;

typedef ArtesaMidiBinding    Binding;
typedef ArtesaModulation     Mod;
typedef PBD::Controllable    Ctrl;

namespace {

/** f (surface) for each surface that can learn. They cannot go away: that is up to this thread */
void
each_surface (std::function<void (ArtesaMidiBindings&)> const& f)
{
	for (auto const& i : ControlProtocolManager::instance ().control_protocol_infos ()) {
		vector<ControlProtocol*> v;
		{
			PBD::RWLock::ReaderLock lm (i->instance_lock);
			v = i->instances;
		}
		for (auto const& cp : v) {
			if (ArtesaMidiBindings* b = dynamic_cast<ArtesaMidiBindings*> (cp)) {
				f (*b);
			}
		}
	}
}

vector<Binding>
bindings ()
{
	vector<Binding> v;
	each_surface ([&v] (ArtesaMidiBindings& s) {
		vector<Binding> const b = s.midi_bindings ();
		v.insert (v.end (), b.begin (), b.end ());
	});
	return v;
}

/** the keys are unique: the others ignore it */
void
change (Binding const& b)
{
	each_surface ([&b] (ArtesaMidiBindings& s) { s.set_midi_binding (b); });
}

void
forget (uint64_t key)
{
	each_surface ([key] (ArtesaMidiBindings& s) { s.remove_midi_binding (key); });
}

bool
binding_of (shared_ptr<Ctrl> c, Binding& b)
{
	for (auto const& x : bindings ()) {
		if (c && x.control.lock () == c) {
			b = x;
			return true;
		}
	}
	return false;
}

struct Input {
	string port, name;
	bool   through;
};

vector<Input>
midi_inputs ()
{
	vector<Input>  v;
	vector<string> ports;
	AudioEngine*   e = AudioEngine::instance ();
	e->get_ports ("", DataType::MIDI, PortFlags (IsPhysical | IsOutput), ports);
	for (auto const& p : ports) {
		string name = e->get_pretty_name_by_name (p);
		if (name.empty ()) {
			name = p.substr (p.find (':') == string::npos ? 0 : p.find (':') + 1);
		}
		bool const through = PBD::downcase (p + name).find ("through") != string::npos;
		v.push_back (Input { p, name, through });
	}
	return v;
}

/** @return the port of the first surface that can learn */
shared_ptr<Port>
learn_port ()
{
	shared_ptr<Port> p;
	each_surface ([&p] (ArtesaMidiBindings& s) {
		if (!p) {
			p = s.midi_bindings_port ();
		}
	});
	return p;
}

/** a surface that can learn, listening to something */
bool
prepare ()
{
	bool any = false, connected = false;
	auto look = [&] () {
		each_surface ([&] (ArtesaMidiBindings& s) {
			any             = true;
			auto const port = s.midi_bindings_port ();
			connected |= port && port->connected ();
		});
	};
	look ();
	if (!any) {
		ControlProtocolManager& m = ControlProtocolManager::instance ();
		CPDeviceIdentifier      generic ("Generic MIDI", "Any", "Generic MIDI");
		if (!Mod::instance ().session () || !m.cpi_by_name (generic.protocol_name) || m.user_activate (generic) != 0) {
			return false;
		}
		look ();
	}
	if (any && !connected) {
		if (shared_ptr<Port> p = learn_port ()) {
			for (auto const& i : midi_inputs ()) {
				if (!i.through) {
					p->connect (i.port);
				}
			}
		}
	}
	return any;
}

ArdourWidgets::PopUp* prompt = 0;
std::weak_ptr<Ctrl>   learning;
PBD::ScopedConnection learned_connection;

void
learned ()
{
	learned_connection.disconnect ();
	learning.reset ();
	if (prompt && prompt->get_visible ()) {
		prompt->remove ();
	}
}

string
percent (double v)
{
	return string_compose ("%1", lrint (v * 100));
}

char const* const mode_ids[]   = { "absolute", "latching", "relativeTwosComplement", "relativeSignBit", "relativeSignBitInverse", "relativeOffset" };
char const* const mode_names[] = { N_("Knob or fader"),    N_("Button with on and off"), N_("Endless (1 / 127)"),
	                               N_("Endless (1 / 65)"), N_("Endless (65 / 1)"),       N_("Endless (65 / 63)") };

} // namespace

/* -------------------------------------------------------------------- learn */

string
ArtesaMidiLearn::describe (shared_ptr<Ctrl> c)
{
	if (!c) {
		return string ();
	}
	string const m = Mod::instance ().describe (c);
	if (!m.empty ()) {
		return m;
	}
	shared_ptr<AutomationControl> ac = std::dynamic_pointer_cast<AutomationControl> (c);
	Session*                      s  = Mod::instance ().session ();
	if (!ac || !s) {
		return c->name ();
	}
	StripableList sl;
	s->get_stripables (sl);
	for (auto const& x : sl) {
		struct {
			shared_ptr<AutomationControl> ac;
			char const*                   name;
		} const all[] = {
			{ x->gain_control (), N_("Fader") },
			{ x->mute_control (), N_("Mute") },
			{ x->solo_control (), N_("Solo") },
			{ x->solo_isolate_control (), N_("Solo isolate") },
			{ x->solo_safe_control (), N_("Solo safe") },
			{ x->rec_enable_control (), N_("Record enable") },
			{ x->rec_safe_control (), N_("Record safe") },
			{ x->monitoring_control (), N_("Monitoring") },
			{ x->trim_control (), N_("Trim") },
		};
		for (auto const& i : all) {
			if (i.ac == ac) {
				return x->name () + " / " + _(i.name);
			}
		}
	}
	return ModulationWindow::describe (ac);
}

bool
ArtesaMidiLearn::learn (shared_ptr<Ctrl> c)
{
	if (!c) {
		return false;
	}
	if (!prepare ()) {
		ArdourMessageDialog d (_("MIDI learn needs the Generic MIDI control surface, which could not be started."));
		d.run ();
		return false;
	}
	bool heard = false;
	each_surface ([&heard] (ArtesaMidiBindings& s) { heard |= s.midi_bindings_port () && s.midi_bindings_port ()->connected (); });
	if (!heard) {
		ArdourMessageDialog d (_("There is no MIDI controller to learn from. Connect one, and choose it in Window > MIDI Assignments."));
		d.run ();
		return false;
	}

	if (!prompt) {
		prompt = new ArdourWidgets::PopUp (Gtk::WIN_POS_MOUSE, 30000, false);
		prompt->signal_unmap ().connect ([] () {
			/* clicked, or too late; or done, and then this does nothing */
			learned_connection.disconnect ();
			if (shared_ptr<Ctrl> x = learning.lock ()) {
				Ctrl::StopLearning (x);
			}
			learning.reset ();
		});
	}
	if (prompt->get_visible ()) {
		prompt->remove ();
	}
	learning = c;
	c->LearningFinished.connect (learned_connection, MISSING_INVALIDATOR, std::bind (&learned), gui_context ());
	Ctrl::StartLearning (c);
	prompt->set_text (string_compose (_("Move a knob, fader or button of your controller for\n\n%1\n\nClick here to cancel."), describe (c)));
	prompt->touch ();
	return true;
}

void
ArtesaMidiLearn::learn_last_moved ()
{
	shared_ptr<Ctrl> c = ArtesaLastMoved::get ();
	if (!c) {
		ArdourMessageDialog d (_("First move the parameter that you want to control, with the mouse; then use this."));
		d.run ();
		return;
	}
	learn (c);
}

void
ArtesaMidiLearn::add_menu_items (Gtk::Menu& menu, Which which, string const& what)
{
	auto name = [&what] (string const& s) { return what.empty () ? s : string_compose ("%1: %2", s, what); };

	Gtk::MenuItem* l = Gtk::manage (new Gtk::MenuItem (name (_("MIDI Learn"))));
	l->signal_activate ().connect ([which] () {
		/* the menu has the mouse until this is over */
		Glib::signal_idle ().connect_once ([which] () { learn (which ()); });
	});
	Gtk::MenuItem* f = Gtk::manage (new Gtk::MenuItem (name (_("Forget MIDI"))));
	f->signal_activate ().connect ([which] () {
		Binding b;
		if (binding_of (which (), b)) {
			forget (b.key);
		}
	});
	Gtk::MenuItem* a = Gtk::manage (new Gtk::MenuItem (_("MIDI Assignments...")));
	a->signal_activate ().connect ([] () { MidiAssignmentsWindow::instance ().present (); });

	/* some menus are built once: say what is so now each time it is shown */
	menu.signal_show ().connect ([which, f, name_ = name (_("Forget MIDI"))] () {
		Binding    b;
		bool const on = binding_of (which (), b);
		f->set_sensitive (on);
		if (Gtk::Label* t = dynamic_cast<Gtk::Label*> (f->get_child ())) {
			t->set_text (on ? string_compose ("%1 (%2)", name_, b.midi_name ()) : name_);
		}
	});
	for (Gtk::MenuItem* i : { l, f, a }) {
		if (i == a && !what.empty ()) {
			delete a;
			break;
		}
		i->show ();
		menu.append (*i);
	}
}

static std::unique_ptr<Gtk::Menu> own_menu;

void
ArtesaMidiLearn::attach (Gtk::Widget& w, Which which)
{
	w.signal_button_press_event ().connect ([which] (GdkEventButton* ev) {
		if (ev->type != GDK_BUTTON_PRESS || !Gtkmm2ext::Keyboard::is_context_menu_event (ev) || !which ()) {
			return false;
		}
		own_menu.reset (new Gtk::Menu);
		add_menu_items (*own_menu, which);
		own_menu->popup (ev->button, ev->time);
		return true;
	}, false);
}

void
ArtesaMidiLearn::plugin_menu (shared_ptr<PluginInsert> pi)
{
	if (!pi) {
		return;
	}
	own_menu.reset (new Gtk::Menu);
	shared_ptr<AutomationControl> last = std::dynamic_pointer_cast<AutomationControl> (ArtesaLastMoved::get ());
	bool const                    here = last && std::dynamic_pointer_cast<AutomationControl> (pi->control (last->parameter ())) == last;

	Gtk::MenuItem* i = Gtk::manage (new Gtk::MenuItem (here ? string_compose (_("MIDI Learn: %1 (moved last)"), Gtkmm2ext::markup_escape_text (pi->describe_parameter (last->parameter ())))
	                                                        : string (_("MIDI Learn: move a parameter first, or choose it below"))));
	i->set_sensitive (here);
	std::weak_ptr<Ctrl> w = last;
	i->signal_activate ().connect ([w] () { Glib::signal_idle ().connect_once ([w] () { learn (w.lock ()); }); });
	own_menu->append (*i);

	Gtk::Menu* m = Gtk::manage (new Gtk::Menu);
	ModulationWindow::add_params (*m, pi, [] (shared_ptr<AutomationControl> ac) {
		std::weak_ptr<Ctrl> w = ac;
		Glib::signal_idle ().connect_once ([w] () { learn (w.lock ()); });
	});
	i = Gtk::manage (new Gtk::MenuItem (_("MIDI Learn")));
	i->set_submenu (*m);
	own_menu->append (*i);
	own_menu->append (*Gtk::manage (new Gtk::SeparatorMenuItem));

	i = Gtk::manage (new Gtk::MenuItem (_("MIDI Assignments...")));
	i->signal_activate ().connect ([] () { MidiAssignmentsWindow::instance ().present (); });
	own_menu->append (*i);
	own_menu->show_all ();
	own_menu->popup (1, gtk_get_current_event_time ());
}

void
ArtesaMidiLearn::init ()
{
	static bool done = false;
	if (done) {
		return;
	}
	done = true;

	/* Ctrl + middle click, as ever */
	ArdourWidgets::BindingProxy::learn = [] (shared_ptr<Ctrl> c) { learn (c); };

	static PBD::ScopedConnection moved;
	Mod::instance ().SettingMoved.connect (moved, MISSING_INVALIDATOR, std::bind (&Mod::settings_moved, &Mod::instance ()), gui_context ());

	/* keep the names, for when something goes missing */
	static PBD::ScopedConnection named;
	ArtesaMidiBindings::BindingsChanged.connect (named, MISSING_INVALIDATOR, [] () {
		for (auto const& x : bindings ()) {
			string const n = describe (x.control.lock ());
			if (!n.empty () && n != x.name) {
				each_surface ([&] (ArtesaMidiBindings& s) { s.name_midi_binding (x.key, n); });
			}
		}
	}, gui_context ());

	/* a plugin that changes a parameter while the mouse button is down: that is the user */
	Glib::signal_timeout ().connect ([] () {
		static int      since = 99;
		GdkDisplay*     d     = gdk_display_get_default ();
		GdkModifierType mask  = GdkModifierType (0);
		if (d) {
			gdk_display_get_pointer (d, 0, 0, 0, &mask);
		}
		since = (mask & (GDK_BUTTON1_MASK | GDK_BUTTON2_MASK | GDK_BUTTON3_MASK)) ? 0 : std::min (99, since + 1);
		ArtesaLastMoved::confirm (since < 6); /* it may tell a bit late */
		return true;
	}, 50);
}

/* ------------------------------------------------------------------- window */

MidiAssignmentsWindow&
MidiAssignmentsWindow::instance ()
{
	static MidiAssignmentsWindow* w = new MidiAssignmentsWindow;
	return *w;
}

MidiAssignmentsWindow::MidiAssignmentsWindow ()
	: ArdourWindow (_("MIDI Assignments"))
	, _inputs (_("Controllers..."))
	, _learn (_("Learn Last Parameter Moved"))
	, _none (_("Nothing has been learned yet.\n\nRight click a fader, a knob, or a slider of a plugin's generic window, and choose MIDI Learn.\n"
	           "Or move any parameter, also in a plugin's own window, and press the button above."))
{
	set_border_width (10);
	set_default_size (900, 380);

	_inputs.signal_clicked ().connect (sigc::mem_fun (*this, &MidiAssignmentsWindow::inputs_menu));
	_learn.signal_clicked ().connect (sigc::ptr_fun (&ArtesaMidiLearn::learn_last_moved));
	for (Gtk::Label* l : { &_inputs_label, &_last }) {
		l->set_alignment (0, 0.5);
		l->set_ellipsize (Pango::ELLIPSIZE_MIDDLE);
	}
	Gtk::HBox* a = Gtk::manage (new Gtk::HBox (false, 8));
	a->pack_start (_inputs, false, false);
	a->pack_start (_inputs_label, true, true);
	Gtk::HBox* b = Gtk::manage (new Gtk::HBox (false, 8));
	b->pack_start (_learn, false, false);
	b->pack_start (_last, true, true);
	Glib::RefPtr<Gtk::SizeGroup> g = Gtk::SizeGroup::create (Gtk::SIZE_GROUP_HORIZONTAL);
	g->add_widget (_inputs);
	g->add_widget (_learn);

	_rows.set_spacing (3);
	_scroll.set_policy (Gtk::POLICY_AUTOMATIC, Gtk::POLICY_AUTOMATIC);
	_scroll.add (_rows);

	Gtk::VBox* v = Gtk::manage (new Gtk::VBox (false, 8));
	v->pack_start (*a, false, false);
	v->pack_start (*b, false, false);
	v->pack_start (_scroll, true, true);
	add (*v);
	v->show_all ();

	_none.show ();
	_none.reference (); /* it comes and goes */

	ArtesaMidiBindings::BindingsChanged.connect (_changed_connection, invalidator (*this), std::bind (&MidiAssignmentsWindow::changed, this), gui_context ());
	Glib::signal_timeout ().connect (sigc::mem_fun (*this, &MidiAssignmentsWindow::tick), 500);
	fill (vector<Binding> ());
	tick ();
}

void
MidiAssignmentsWindow::on_show ()
{
	refresh ();
	ArdourWindow::on_show ();
}

static bool
same (Binding const& a, Binding const& b)
{
	return a.key == b.key && a.control.lock () == b.control.lock () && a.event == b.event && a.channel == b.channel && a.number == b.number && a.mode == b.mode
	       && fabs (a.min - b.min) < 1e-4 && fabs (a.max - b.max) < 1e-4 && a.invert == b.invert && a.pickup == b.pickup;
}

void
MidiAssignmentsWindow::changed ()
{
	/* our own changes come back late: do not put old values into a widget that is in use */
	_later.disconnect ();
	_later = Glib::signal_timeout ().connect (sigc::mem_fun (*this, &MidiAssignmentsWindow::refresh), 150);
}

bool
MidiAssignmentsWindow::refresh ()
{
	vector<Binding> const now = bindings ();
	vector<string>        names;
	for (auto const& b : now) {
		names.push_back (ArtesaMidiLearn::describe (b.control.lock ()));
	}
	if (now.size () != _shown.size () || !std::equal (now.begin (), now.end (), _shown.begin (), same) || names != _names) {
		_names = names;
		fill (now);
	}
	return false;
}

void
MidiAssignmentsWindow::edit (Binding const& b)
{
	for (auto& x : _shown) {
		if (x.key == b.key) {
			x = b;
		}
	}
	change (b);
}

void
MidiAssignmentsWindow::fill (vector<Binding> const& v)
{
	_shown = v;
	for (auto const& w : _rows.get_children ()) {
		_rows.remove (*w); /* managed: this deletes it, all but _none */
	}
	if (v.empty ()) {
		_rows.pack_start (_none, true, true);
		return;
	}

	enum { CName, CMidi, CMode, CFrom, CTo, CInvert, CPickup, CRemove, NCols };
	vector<Glib::RefPtr<Gtk::SizeGroup> > cols;
	for (int i = 0; i < NCols; ++i) {
		cols.push_back (Gtk::SizeGroup::create (Gtk::SIZE_GROUP_HORIZONTAL));
	}
	auto put = [&cols] (Gtk::HBox* h, int c, Gtk::Widget& w) {
		cols[c]->add_widget (w);
		h->pack_start (w, c == CName, c == CName);
	};

	Gtk::HBox*        head    = Gtk::manage (new Gtk::HBox (false, 8));
	char const* const names[] = { N_("Moves"), N_("Controller"), N_("Kind"), N_("From %"), N_("To %"), N_("Inverted"), N_("Pick up"), "" };
	for (int i = 0; i < NCols; ++i) {
		Gtk::Label* l = Gtk::manage (new Gtk::Label (*names[i] ? _(names[i]) : ""));
		l->set_alignment (0, 0.5);
		put (head, i, *l);
	}
	head->show_all ();
	_rows.pack_start (*head, false, false);

	for (size_t n = 0; n < v.size (); ++n) {
		Binding const    b = v[n];
		shared_ptr<Ctrl> c = b.control.lock ();
		uint64_t const   k = b.key;
		Gtk::HBox*       h = Gtk::manage (new Gtk::HBox (false, 8));

		Gtk::Label* name = Gtk::manage (new Gtk::Label (c ? _names[n] : string_compose (_("%1 (missing)"), b.name)));
		name->set_alignment (0, 0.5);
		name->set_ellipsize (Pango::ELLIPSIZE_MIDDLE);
		name->set_size_request (240, -1);
		put (h, CName, *name);

		Gtk::Label* midi = Gtk::manage (new Gtk::Label (b.midi_name ()));
		midi->set_alignment (0, 0.5);
		put (h, CMidi, *midi);

		Gtk::ComboBoxText* mode = Gtk::manage (new Gtk::ComboBoxText);
		vector<int>        modes;
		if (b.toggle) {
			modes = { Binding::Absolute, Binding::Latching };
			mode->append_text (_("Button: each press"));
			mode->append_text (_(mode_names[Binding::Latching]));
		} else {
			for (int i : { (int)Binding::Absolute, (int)Binding::RelativeTwos, (int)Binding::RelativeSign, (int)Binding::RelativeSignInverse, (int)Binding::RelativeOffset }) {
				modes.push_back (i);
				mode->append_text (_(mode_names[i]));
			}
		}
		auto const at = std::find (modes.begin (), modes.end (), (int)b.mode);
		mode->set_active (at == modes.end () ? 0 : at - modes.begin ());
		mode->set_sensitive (b.event == 0xb0);
		put (h, CMode, *mode);

		Gtk::SpinButton* from = Gtk::manage (new Gtk::SpinButton (*Gtk::manage (new Gtk::Adjustment (b.min * 100, 0, 100, 1, 10)), 0, 1));
		Gtk::SpinButton* to   = Gtk::manage (new Gtk::SpinButton (*Gtk::manage (new Gtk::Adjustment (b.max * 100, 0, 100, 1, 10)), 0, 1));
		Gtk::CheckButton* inv  = Gtk::manage (new Gtk::CheckButton);
		Gtk::CheckButton* pick = Gtk::manage (new Gtk::CheckButton);
		inv->set_active (b.invert);
		pick->set_active (b.pickup);
		Gtkmm2ext::set_size_request_to_display_given_text (*from, "100.0", 30, 6);
		Gtkmm2ext::set_size_request_to_display_given_text (*to, "100.0", 30, 6);
		from->set_tooltip_text (_("Where the parameter is with the knob all the way down"));
		to->set_tooltip_text (_("Where the parameter is with the knob all the way up"));
		pick->set_tooltip_text (_("Nothing happens until the knob passes the parameter's value, so that it does not jump. Off: it jumps to the knob."));
		put (h, CFrom, *from);
		put (h, CTo, *to);
		put (h, CInvert, *inv);
		put (h, CPickup, *pick);

		Gtk::Button* x = Gtk::manage (new Gtk::Button (_("Forget")));
		put (h, CRemove, *x);

		for (Gtk::Widget* w : std::initializer_list<Gtk::Widget*> { from, to, inv, pick }) {
			w->set_sensitive (!b.toggle);
		}

		auto apply = [this, k, mode, modes, from, to, inv, pick] () {
			for (auto const& s : _shown) {
				if (s.key == k) {
					Binding y = s;
					y.mode    = (Binding::Mode)modes[std::max (0, mode->get_active_row_number ())];
					y.min     = from->get_value () / 100;
					y.max     = to->get_value () / 100;
					y.invert  = inv->get_active ();
					y.pickup  = pick->get_active ();
					if (y.min > y.max) {
						return; /* on the way to something else */
					}
					edit (y);
					break;
				}
			}
		};
		mode->signal_changed ().connect (apply);
		from->signal_value_changed ().connect (apply);
		to->signal_value_changed ().connect (apply);
		inv->signal_toggled ().connect (apply);
		pick->signal_toggled ().connect (apply);
		x->signal_clicked ().connect ([k] () { forget (k); });

		h->show_all ();
		_rows.pack_start (*h, false, false);
	}
}

void
MidiAssignmentsWindow::inputs_menu ()
{
	if (!Mod::instance ().session ()) {
		return;
	}
	bool any = false;
	each_surface ([&any] (ArtesaMidiBindings&) { any = true; });
	if (!any && !prepare ()) {
		return;
	}
	_menu.reset (new Gtk::Menu);
	shared_ptr<Port>    p  = learn_port ();
	vector<Input> const in = midi_inputs ();
	for (auto const& i : in) {
		Gtk::CheckMenuItem* c = Gtk::manage (new Gtk::CheckMenuItem (i.name, false));
		c->set_active (p && p->connected_to (i.port));
		string const port = i.port;
		c->signal_toggled ().connect ([port, c] () {
			if (shared_ptr<Port> p = learn_port ()) {
				if (c->get_active ()) {
					p->connect (port);
				} else {
					p->disconnect (port);
				}
			}
		});
		_menu->append (*c);
	}
	if (in.empty ()) {
		Gtk::MenuItem* i = Gtk::manage (new Gtk::MenuItem (_("There are no MIDI inputs")));
		i->set_sensitive (false);
		_menu->append (*i);
	}
	_menu->show_all ();
	_menu->popup (1, gtk_get_current_event_time ());
}

bool
MidiAssignmentsWindow::tick ()
{
	if (!get_visible ()) {
		return true;
	}
	string           text;
	shared_ptr<Port> p = learn_port ();
	vector<string>   to;
	if (p) {
		p->get_connections (to);
	}
	for (auto const& t : to) {
		string name = AudioEngine::instance ()->get_pretty_name_by_name (t);
		text += (text.empty () ? "" : ", ") + (name.empty () ? t : name);
	}
	if (text.empty ()) {
		text = _("No controller is connected: they are, all of them, when you learn something");
	}
	if (_inputs_label.get_text () != text) {
		_inputs_label.set_text (text);
	}
	shared_ptr<Ctrl> const c = ArtesaLastMoved::get ();
	text                     = ArtesaMidiLearn::describe (c);
	_learn.set_sensitive ((bool)c);
	if (_last.get_text () != text) {
		_last.set_text (text);
	}
	/* names of tracks change, plugins go away */
	refresh ();
	return true;
}

/* --------------------------------------------------------------------- MCP */

namespace ArtesaRemoteGUI {

static void
binding_json (std::ostringstream& out, Binding const& b)
{
	shared_ptr<Ctrl> c = b.control.lock ();
	out << "{\"key\":" << b.key << ",\"controlId\":" << q (b.control_id.to_s ()) << ",\"name\":" << q (c ? ArtesaMidiLearn::describe (c) : b.name) << ",\"missing\":" << ArtesaRemoteGUI::b (!c)
	    << ",\"midi\":" << q (b.midi_name ()) << ",\"event\":" << b.event << ",\"channel\":" << b.channel + 1 << ",\"number\":" << b.number << ",\"mode\":" << q (mode_ids[b.mode])
	    << ",\"min\":" << num (b.min) << ",\"max\":" << num (b.max) << ",\"invert\":" << ArtesaRemoteGUI::b (b.invert) << ",\"pickup\":" << ArtesaRemoteGUI::b (b.pickup);
	if (c) {
		out << ",\"value\":" << num (c->get_value ());
	}
	out << "}";
}

static char const* const setting_ids[] = { "value", "speed", "phase", "width", "glide", "attack", "decay", "sustain", "release", "threshold", "gain", "enabled", "amount" };

/** controlId; or modulatorId and setting; or last */
static shared_ptr<Ctrl>
wanted (pt::ptree const& a, string& err)
{
	if (auto m = get_num (a, "modulatorId")) {
		string const s = get_str (a, "setting").value_or ("value");
		PBD::ID      link (0);
		if (auto l = get_str (a, "controlId")) {
			if (!parse_id (*l, link)) {
				err = "Bad controlId";
				return shared_ptr<Ctrl> ();
			}
		}
		for (int i = 0; i <= Mod::SDepth; ++i) {
			if (s == setting_ids[i]) {
				shared_ptr<Ctrl> c = Mod::instance ().setting (*m, (Mod::Setting)i, link);
				if (!c) {
					err = "No such modulator; or, for amount, it does not move that controlId";
				}
				return c;
			}
		}
		err = "Unknown setting";
		return shared_ptr<Ctrl> ();
	}
	shared_ptr<Ctrl> c;
	if (auto id = get_str (a, "controlId")) {
		c = control_by_id (*id);
		if (!c) {
			err = "No control with that id (see controls/list)";
		}
	} else {
		c = ArtesaLastMoved::get ();
		if (!c) {
			err = "No parameter has been moved yet";
		}
	}
	return c;
}

static bool
read_options (pt::ptree const& a, Binding& x, string& err)
{
	if (auto m = get_str (a, "mode")) {
		bool ok = false;
		for (int i = 0; i <= Binding::RelativeOffset; ++i) {
			if (*m == mode_ids[i]) {
				x.mode = (Binding::Mode)i;
				ok     = true;
			}
		}
		if (!ok) {
			err = "Unknown mode";
			return false;
		}
	}
	x.min    = get_num (a, "min").value_or (x.min);
	x.max    = get_num (a, "max").value_or (x.max);
	x.invert = get_bool (a, "invert").value_or (x.invert);
	x.pickup = get_bool (a, "pickup").value_or (x.pickup);
	if (!(x.min >= 0 && x.max <= 1 && x.min <= x.max)) {
		err = "min and max go from 0 to 1, min first; use invert to turn it around";
		return false;
	}
	return true;
}

#define WHICH                                                                                                                              \
	"\"controlId\":{\"type\":\"string\"},\"modulatorId\":{\"type\":\"integer\"},\"setting\":{\"type\":\"string\",\"enum\":[\"value\","     \
	"\"speed\",\"phase\",\"width\",\"glide\",\"attack\",\"decay\",\"sustain\",\"release\",\"threshold\",\"gain\",\"enabled\",\"amount\"]}"
#define OPTIONS                                                                                                                            \
	"\"mode\":{\"type\":\"string\",\"enum\":[\"absolute\",\"latching\",\"relativeTwosComplement\",\"relativeSignBit\","                    \
	"\"relativeSignBitInverse\",\"relativeOffset\"]},\"min\":{\"type\":\"number\"},\"max\":{\"type\":\"number\"},"                         \
	"\"invert\":{\"type\":\"boolean\"},\"pickup\":{\"type\":\"boolean\"}"
#define WHICH_HELP                                                                                                                         \
	"What to control: controlId from controls/list; or modulatorId with a setting of that modulator (amount: how much it moves controlId); " \
	"or none of them for the parameter that was moved last. "
#define OPTIONS_HELP                                                                                                                       \
	"min, max: the part of the parameter's travel, 0 to 1, that the knob covers. pickup: nothing happens until the knob passes the "       \
	"parameter's value. mode: relative ones are for endless knobs; latching for buttons that keep an on and off state."

void
register_midi_learn_tools ()
{
	add ("midiLearn/list", "MIDI learn: list",
	     "What the knobs and buttons of MIDI controllers are assigned to, the MIDI inputs they are heard from, and the parameter moved last.",
	     "{\"type\":\"object\",\"properties\":{},\"additionalProperties\":false}",
	     [] (pt::ptree const&, std::ostringstream& out, string&) {
		     out << "{\"assignments\":[";
		     bool first = true;
		     for (auto const& x : bindings ()) {
			     out << (first ? "" : ",");
			     binding_json (out, x);
			     first = false;
		     }
		     shared_ptr<Port> p = learn_port ();
		     out << "],\"port\":" << (p ? q (p->name ()) : "null") << ",\"inputs\":[";
		     first = true;
		     for (auto const& i : midi_inputs ()) {
			     out << (first ? "" : ",") << "{\"port\":" << q (i.port) << ",\"name\":" << q (i.name) << ",\"connected\":" << b (p && p->connected_to (i.port)) << "}";
			     first = false;
		     }
		     out << "],\"movedLast\":";
		     if (shared_ptr<Ctrl> c = ArtesaLastMoved::get ()) {
			     out << "{\"controlId\":" << q (c->id ().to_s ()) << ",\"name\":" << q (ArtesaMidiLearn::describe (c)) << "}";
		     } else {
			     out << "null";
		     }
		     out << "}";
		     return true;
	     });
	add ("midiLearn/learn", "MIDI learn: learn",
	     "Ask the user to move a knob, fader or button of the MIDI controller, and assign it. Returns at once, while a message on the screen waits for "
	     "30 s; see midiLearn/list for the result. " WHICH_HELP,
	     "{\"type\":\"object\",\"properties\":{" WHICH "},\"additionalProperties\":false}",
	     [] (pt::ptree const& a, std::ostringstream& out, string& err) {
		     if (!session ()) {
			     err = "No session loaded";
			     return false;
		     }
		     shared_ptr<Ctrl> c = wanted (a, err);
		     if (!c) {
			     return false;
		     }
		     std::weak_ptr<Ctrl> w = c;
		     Glib::signal_idle ().connect_once ([w] () { ArtesaMidiLearn::learn (w.lock ()); });
		     out << "{\"waitingFor\":" << q (ArtesaMidiLearn::describe (c)) << "}";
		     return true;
	     });
	add ("midiLearn/assign", "MIDI learn: assign",
	     "Assign a MIDI controller without moving it: channel 1 to 16 and cc or note 0 to 127, or pitchBend true. What used that message, or "
	     "controlled that parameter, is replaced. " WHICH_HELP OPTIONS_HELP,
	     "{\"type\":\"object\",\"properties\":{" WHICH ",\"channel\":{\"type\":\"integer\"},\"cc\":{\"type\":\"integer\"},\"note\":{\"type\":\"integer\"},"
	     "\"pitchBend\":{\"type\":\"boolean\"}," OPTIONS "},\"required\":[\"channel\"],\"additionalProperties\":false}",
	     [] (pt::ptree const& a, std::ostringstream& out, string& err) {
		     if (!session ()) {
			     err = "No session loaded";
			     return false;
		     }
		     Binding x;
		     int const channel = get_num (a, "channel").value_or (0);
		     auto      cc = get_num (a, "cc"), note = get_num (a, "note");
		     bool      bend = get_bool (a, "pitchBend").value_or (false);
		     x.event        = cc ? 0xb0 : note ? 0x90 : 0xe0;
		     x.number       = cc ? *cc : note ? *note : 0;
		     x.channel      = channel - 1;
		     if (channel < 1 || channel > 16 || x.number < 0 || x.number > 127 || (cc ? 1 : 0) + (note ? 1 : 0) + (bend ? 1 : 0) != 1) {
			     err = "Give a channel from 1 to 16, and one of cc, note (0 to 127) or pitchBend";
			     return false;
		     }
		     shared_ptr<Ctrl> c = wanted (a, err);
		     if (!c || !read_options (a, x, err)) {
			     return false;
		     }
		     if (!prepare ()) {
			     err = "The Generic MIDI control surface could not be started";
			     return false;
		     }
		     x.control = c;
		     bool done = false;
		     each_surface ([&] (ArtesaMidiBindings& s) {
			     if (!done) {
				     s.add_midi_binding (x);
				     done = true;
			     }
		     });
		     x.control_id = c->id ();
		     x.toggle     = c->is_toggle ();
		     out << "{\"assigned\":" << q (ArtesaMidiLearn::describe (c)) << ",\"midi\":" << q (x.midi_name ()) << "}";
		     return true;
	     });
	add ("midiLearn/set", "MIDI learn: change", "Change an assignment, by its key from midiLearn/list; only what is given. " OPTIONS_HELP,
	     "{\"type\":\"object\",\"properties\":{\"key\":{\"type\":\"integer\"}," OPTIONS "},\"required\":[\"key\"],\"additionalProperties\":false}",
	     [] (pt::ptree const& a, std::ostringstream& out, string& err) {
		     uint64_t const k = get_num (a, "key").value_or (0);
		     for (auto x : bindings ()) {
			     if (x.key == k) {
				     if (!read_options (a, x, err)) {
					     return false;
				     }
				     change (x);
				     binding_json (out, x);
				     return true;
			     }
		     }
		     err = "No assignment with that key (see midiLearn/list)";
		     return false;
	     });
	add ("midiLearn/remove", "MIDI learn: forget", "Forget an assignment, by its key from midiLearn/list.",
	     "{\"type\":\"object\",\"properties\":{\"key\":{\"type\":\"integer\"}},\"required\":[\"key\"],\"additionalProperties\":false}",
	     [] (pt::ptree const& a, std::ostringstream& out, string& err) {
		     uint64_t const k = get_num (a, "key").value_or (0);
		     for (auto const& x : bindings ()) {
			     if (x.key == k) {
				     forget (k);
				     out << "{\"forgotten\":" << q (x.midi_name ()) << "}";
				     return true;
			     }
		     }
		     err = "No assignment with that key (see midiLearn/list)";
		     return false;
	     });
}

} // namespace ArtesaRemoteGUI
