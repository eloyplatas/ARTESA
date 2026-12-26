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

#include <algorithm>
#include <cmath>

#include <glibmm/convert.h>
#include <glibmm/main.h>
#include <glibmm/miscutils.h>

#include <ytkmm/filechooserdialog.h>
#include <ytkmm/separator.h>
#include <ytkmm/stock.h>
#include <ytkmm/window.h>

#include "pbd/compose.h"

#include "ardour/dB.h"
#include "ardour/plug_insert_base.h"
#include "ardour/plugin_insert.h"
#include "ardour/route.h"
#include "ardour/session.h"

#include "gtkmm2ext/gui_thread.h"
#include "gtkmm2ext/utils.h"
#include "widgets/ardour_knob.h"
#include "widgets/tooltips.h"

#include "artesa_ir_plugin_ui.h"
#include "automation_controller.h"
#include "gui_thread.h"
#include "ui_config.h"

#include "pbd/i18n.h"

using namespace ARDOUR;
using namespace ArdourWidgets;
using std::string;

namespace {

/* microphone A, microphone B */
double const mic_color[2][3] = { { .36, .72, .95 }, { .96, .64, .28 } };

uint32_t const fft_size = 16384;

/** the last folder an impulse response was picked from, for all windows */
string last_folder;

void
paint_background (Cairo::RefPtr<Cairo::Context> const& cr, GdkEventExpose* ev)
{
	cr->rectangle (ev->area.x, ev->area.y, ev->area.width, ev->area.height);
	cr->clip ();
	cr->set_source_rgb (.075, .085, .10);
	cr->paint ();
}

string
describe (ArtesaIRPlugin::IRInfo const& i)
{
	string const ch = i.channels == 1 ? _("Mono") : i.channels == 2 ? _("Stereo") : string_compose (_("%1 channels"), i.channels);
	char         b[64];
	snprintf (b, sizeof (b), ", %.2f s, %.1f kHz", i.seconds, i.file_sample_rate / 1000.);
	return ch + b;
}

void
draw_text (Cairo::RefPtr<Cairo::Context> const& cr, double x, double y, string const& t)
{
	cr->move_to (x, y);
	cr->show_text (t);
}

} // namespace

ArtesaIRPluginUI::ArtesaIRPluginUI (std::shared_ptr<PlugInsertBase> pib, std::shared_ptr<ArtesaIRPlugin> air)
	: PlugUIBase (pib)
	, _air (air)
	, _align_button (_("Align Mics"))
	, _stereo_button (_("Stereo Output"))
	, _data_dirty (true)
	, _draw_dirty (true)
	, _scale (std::max (1.f, UIConfiguration::instance ().get_ui_scale ()))
{
	_match[0] = _match[1] = 1.f;
	_pan[0] = _pan[1] = 0;

	set_border_width (0);
	set_spacing (0);

	_toolbar.set_spacing (6);
	_toolbar.set_border_width (6);
	add_common_widgets (&_toolbar);
	_stereo_button.set_name ("generic button");
	_stereo_button.signal_clicked.connect (sigc::mem_fun (*this, &ArtesaIRPluginUI::toggle_stereo));
	set_tooltip (_stereo_button, _("On a mono track: two outputs, left and right"));
	pack_start (_toolbar, false, false);

	if (_air->kind () == P::Pantalla) {
		build_pantalla ();
	} else {
		build_reverb ();
	}

	_status.set_alignment (0, .5);
	_status.set_padding (10, 4);
	_status.set_ellipsize (Pango::ELLIPSIZE_END);
	pack_start (_status, false, false);

	_air->IRChanged.connect (_changes, invalidator (*this), std::bind (&ArtesaIRPluginUI::ir_changed, this), gui_context ());

	show_all ();
	_stereo_button.set_no_show_all (); /* the window shows everything again */
	if (_pi) {
		_pi->PluginIoReConfigure.connect (_changes, invalidator (*this), std::bind (&ArtesaIRPluginUI::channels_changed, this), gui_context ());
	}
	channels_changed ();
	ir_changed ();
}

ArtesaIRPluginUI::~ArtesaIRPluginUI ()
{
	_tick_connection.disconnect ();
}

/* --------------------------------------------------------------- building */

void
ArtesaIRPluginUI::setup_slot (uint32_t slot, string const& empty_text)
{
	SlotRow& r = _slot[slot];
	r.prev.set_text ("<");
	r.next.set_text (">");
	r.clear.set_text (_("Clear"));
	r.name.set_text (empty_text);
	r.name.set_text_ellipsize (Pango::ELLIPSIZE_MIDDLE);
	r.name.set_layout_ellipsize_width (PANGO_SCALE * 200 * _scale);

	set_tooltip (r.prev, _("Previous impulse response in the folder"));
	set_tooltip (r.next, _("Next impulse response in the folder"));
	set_tooltip (r.clear, _("Use no impulse response here"));

	for (ArdourButton* b : { &r.prev, &r.next, &r.name, &r.clear }) {
		b->set_name ("generic button");
	}
	r.prev.signal_clicked.connect (sigc::bind (sigc::mem_fun (*this, &ArtesaIRPluginUI::step), slot, -1));
	r.next.signal_clicked.connect (sigc::bind (sigc::mem_fun (*this, &ArtesaIRPluginUI::step), slot, 1));
	r.name.signal_clicked.connect (sigc::bind (sigc::mem_fun (*this, &ArtesaIRPluginUI::choose_file), slot));
	r.clear.signal_clicked.connect (sigc::bind (sigc::mem_fun (*this, &ArtesaIRPluginUI::clear), slot));

	r.box.set_spacing (4);
	r.box.pack_start (r.prev, false, false);
	r.box.pack_start (r.next, false, false);
	r.box.pack_start (r.name, true, true);
	r.box.pack_start (r.clear, false, false);
	accept_drops (r.name, slot);
}

Gtk::Widget*
ArtesaIRPluginUI::control (uint32_t param, string const& label)
{
	Gtk::VBox*  box = manage (new Gtk::VBox);
	Gtk::Label* l   = manage (new Gtk::Label (label));
	Gtk::Label* v   = manage (new Gtk::Label);
	box->set_spacing (3);
	box->pack_start (*l, false, false);

	Evoral::Parameter const            ep (PluginAutomation, 0, param);
	std::shared_ptr<AutomationControl> ac = std::dynamic_pointer_cast<AutomationControl> (_pib->control (ep));
	if (!ac) {
		return box;
	}

	std::shared_ptr<AutomationController> c = AutomationController::create (ep, ac->desc (), ac, true);
	c->widget ()->set_size_request (44 * _scale, 44 * _scale);
	string const docs = _air->get_parameter_docs (param);
	if (!docs.empty ()) {
		set_tooltip (*c->widget (), docs);
	}
	_controls.push_back (c);

	Gtk::Alignment* a = manage (new Gtk::Alignment (.5, .5, 0, 0));
	a->add (*c);
	box->pack_start (*a, false, false);

	/* room for the longest text, so that nothing moves while turning */
	v->set_width_chars (param == P::mic_parameter (0, P::MicDelay) || param == P::mic_parameter (1, P::MicDelay) ? 16 : 9);
	box->pack_start (*v, false, false);
	if (_values.size () <= param) {
		_values.resize (param + 1, 0);
	}
	_values[param] = v;

	ac->Changed.connect (_changes, invalidator (*this), std::bind (&ArtesaIRPluginUI::parameter_changed, this, param), gui_context ());
	parameter_changed (param);
	return box;
}

Gtk::Widget*
ArtesaIRPluginUI::toggle (uint32_t param, string const& text, string const& style, string const& tip)
{
	Evoral::Parameter const            ep (PluginAutomation, 0, param);
	std::shared_ptr<AutomationControl> ac = std::dynamic_pointer_cast<AutomationControl> (_pib->control (ep));
	if (!ac) {
		return manage (new Gtk::Label (text));
	}
	std::shared_ptr<AutomationController> c = AutomationController::create (ep, ac->desc (), ac);
	if (ArdourButton* b = dynamic_cast<ArdourButton*> (c->widget ())) {
		b->set_text (text);
		b->set_name (style);
		b->set_size_request (-1, 24 * _scale);
	}
	set_tooltip (*c->widget (), tip);
	_controls.push_back (c);
	ac->Changed.connect (_changes, invalidator (*this), std::bind (&ArtesaIRPluginUI::parameter_changed, this, param), gui_context ());
	return c.get ();
}

static void
pack_knobs (Gtk::HBox& box, std::vector<Gtk::Widget*> const& w)
{
	box.set_spacing (8);
	for (Gtk::Widget* i : w) {
		box.pack_start (*i, true, true);
	}
}

void
ArtesaIRPluginUI::build_pantalla ()
{
	Gtk::HBox* mics = manage (new Gtk::HBox);
	mics->set_spacing (12);
	mics->set_border_width (8);

	for (uint32_t m = 0; m < 2; ++m) {
		Gtk::VBox* box = manage (new Gtk::VBox);
		box->set_spacing (6);

		Gtk::Label* title = manage (new Gtk::Label);
		char        markup[64];
		snprintf (markup, sizeof (markup), "<b><span foreground=\"#%02x%02x%02x\">%s</span></b>",
		          (int)(mic_color[m][0] * 255), (int)(mic_color[m][1] * 255), (int)(mic_color[m][2] * 255), m == 0 ? _("Mic A") : _("Mic B"));
		title->set_markup (markup);
		title->set_alignment (0, .5);

		Gtk::HBox* head = manage (new Gtk::HBox);
		head->set_spacing (4);
		head->pack_start (*title, true, true);
		head->pack_end (*toggle (P::mic_parameter (m, P::MicSolo), "S", "solo button", _("Hear this microphone only")), false, false);
		head->pack_end (*toggle (P::mic_parameter (m, P::MicMute), "M", "mute button", _("Mute this microphone")), false, false);
		head->pack_end (*toggle (P::mic_parameter (m, P::MicInvert), "Ø", "invert button", _("Invert the phase (polarity) of this microphone")), false, false);

		setup_slot (m, _("Load an IR…"));

		_wave[m].set_size_request (300 * _scale, 90 * _scale);
		_wave[m].signal_expose_event ().connect (sigc::bind (sigc::mem_fun (*this, &ArtesaIRPluginUI::expose_wave), m));
		accept_drops (_wave[m], m);

		Gtk::HBox* knobs = manage (new Gtk::HBox);
		_pan[m] = control (P::mic_parameter (m, P::MicPan), _("Pan"));
		pack_knobs (*knobs, { control (P::mic_parameter (m, P::MicLevel), _("Level")),
		                      _pan[m],
		                      control (P::mic_parameter (m, P::MicDelay), _("Delay")) });

		box->pack_start (*head, false, false);
		box->pack_start (_slot[m].box, false, false);
		box->pack_start (_wave[m], true, true);
		box->pack_start (*knobs, false, false);
		mics->pack_start (*box, true, true);
	}
	pack_start (*mics, true, true);

	_align_button.set_name ("generic button");
	_align_button.signal_clicked.connect (sigc::mem_fun (*this, &ArtesaIRPluginUI::align));
	set_tooltip (_align_button, _("Set the delay and the phase with which both microphones add up best.\nThen trust your ears: some misalignment can be the sound you want."));

	_display.set_size_request (-1, 150 * _scale);
	_display.signal_expose_event ().connect (sigc::mem_fun (*this, &ArtesaIRPluginUI::expose_response));

	Gtk::Alignment* pad = manage (new Gtk::Alignment (.5, .5, 1, 1));
	pad->set_padding (0, 8, 8, 8);
	pad->add (_display);
	pack_start (*pad, true, true);

	Gtk::HBox* bottom = manage (new Gtk::HBox);
	bottom->set_border_width (8);
	Gtk::VBox* buttons = manage (new Gtk::VBox);
	buttons->set_spacing (6);
	buttons->pack_start (_align_button, false, false);
	buttons->pack_start (_stereo_button, false, false);
	buttons->pack_start (*toggle (P::PantallaMatch, _("Match IR Levels"), "generic button", _air->get_parameter_docs (P::PantallaMatch)), false, false);
	Gtk::Alignment* ba = manage (new Gtk::Alignment (.5, .5, 1, 0));
	ba->add (*buttons);
	pack_knobs (*bottom, { ba, control (P::PantallaLowCut, _("Low Cut")), control (P::PantallaHighCut, _("High Cut")), control (P::PantallaOutput, _("Output")) });
	pack_start (*bottom, false, false);
}

void
ArtesaIRPluginUI::build_reverb ()
{
	Gtk::VBox* top = manage (new Gtk::VBox);
	top->set_spacing (6);
	top->set_border_width (8);

	setup_slot (0, _("Load an IR…"));
	setup_slot (1, _("Load…"));

	_display.set_size_request (620 * _scale, 170 * _scale);
	_display.signal_expose_event ().connect (sigc::mem_fun (*this, &ArtesaIRPluginUI::expose_reverb));
	accept_drops (_display, 0);

	Gtk::HBox*  second = manage (new Gtk::HBox);
	Gtk::Label* l      = manage (new Gtk::Label (_("Right input (optional)")));
	set_tooltip (*l, _("For true stereo reverbs that come as two stereo files:\nthe file of the left input goes above, that of the right one here."));
	second->set_spacing (8);
	second->pack_start (*l, false, false);
	second->pack_start (_slot[1].box, true, true);

	top->pack_start (_slot[0].box, false, false);
	top->pack_start (_display, true, true);
	top->pack_start (*second, false, false);
	pack_start (*top, true, true);

	Gtk::HBox* row1 = manage (new Gtk::HBox);
	Gtk::HBox* row2 = manage (new Gtk::HBox);
	row1->set_border_width (8);
	row2->set_border_width (8);

	Gtk::VBox* buttons = manage (new Gtk::VBox);
	buttons->set_spacing (6);
	buttons->pack_start (_stereo_button, false, false);
	buttons->pack_start (*toggle (P::ReverbReverse, _("Reverse"), "generic button", _("Play the impulse response backwards")), false, false);
	buttons->pack_start (*toggle (P::ReverbMatch, _("Match IR Levels"), "generic button", _air->get_parameter_docs (P::ReverbMatch)), false, false);
	Gtk::Alignment* ba = manage (new Gtk::Alignment (.5, .5, 1, 0));
	ba->add (*buttons);

	pack_knobs (*row1, { control (P::ReverbStart, _("Start")), control (P::ReverbLength, _("Length")), control (P::ReverbFade, _("Fade Out")), control (P::ReverbPreDelay, _("Pre-Delay")), ba });
	pack_knobs (*row2, { control (P::ReverbLowCut, _("Low Cut")), control (P::ReverbHighCut, _("High Cut")), control (P::ReverbWidth, _("Width")), control (P::ReverbWet, _("Reverb Level")), control (P::ReverbMix, _("Dry/Wet")), control (P::ReverbOutput, _("Output")) });
	pack_start (*row1, false, false);
	pack_start (*manage (new Gtk::HSeparator), false, false);
	pack_start (*row2, false, false);
}

/* ----------------------------------------------------------------- window */

void
ArtesaIRPluginUI::package (Gtk::Window& win)
{
	win.signal_map_event ().connect (sigc::mem_fun (*this, &ArtesaIRPluginUI::start_updating));
	win.signal_unmap_event ().connect (sigc::mem_fun (*this, &ArtesaIRPluginUI::stop_updating));
}

bool
ArtesaIRPluginUI::start_updating (GdkEventAny*)
{
	_tick_connection.disconnect ();
	_tick_connection = Glib::signal_timeout ().connect (sigc::mem_fun (*this, &ArtesaIRPluginUI::tick), 40);
	_draw_dirty      = true;
	return false;
}

bool
ArtesaIRPluginUI::stop_updating (GdkEventAny*)
{
	_tick_connection.disconnect ();
	return false;
}

bool
ArtesaIRPluginUI::tick ()
{
	if (_data_dirty) {
		_data_dirty = false;
		_draw_dirty = true;
		for (uint32_t s = 0; s < 2; ++s) {
			if (_air->kind () == P::Reverb) {
				_air->shaped_response (_shaped[s], s);
				continue;
			}
			std::shared_ptr<ArtesaIR::IRData const> d = _air->ir_data (s);
			_match[s] = _air->match_gain (s);
			if (d) {
				_spectrum[s] = ArtesaIR::spectrum (d->channels[0], fft_size);
			} else {
				_spectrum[s].clear ();
			}
		}
	}
	if (_draw_dirty) {
		_draw_dirty = false;
		_wave[0].queue_draw ();
		_wave[1].queue_draw ();
		_display.queue_draw ();
	}
	return true;
}

void
ArtesaIRPluginUI::parameter_changed (uint32_t p)
{
	_draw_dirty = true;

	if (_air->kind () == P::Pantalla ? p == P::PantallaMatch : p >= P::ReverbStart) {
		_data_dirty = true;
	}
	if (p >= _values.size () || !_values[p]) {
		return;
	}
	std::shared_ptr<AutomationControl> ac = std::dynamic_pointer_cast<AutomationControl> (_pib->control (Evoral::Parameter (PluginAutomation, 0, p)));
	if (!ac) {
		return;
	}
	string t = ac->get_user_string ();
	if (_air->kind () == P::Pantalla && p < 2 * P::N_MicParameters && p % P::N_MicParameters == P::MicDelay) {
		/* the way sound travels in that time, at 20 C */
		char b[64];
		snprintf (b, sizeof (b), "%.2f ms · %.1f cm", ac->get_value (), ac->get_value () * 34.3);
		t = b;
	}
	if (_values[p]->get_text () != t) {
		_values[p]->set_text (t);
	}
}

/* ---------------------------------------------------------------- actions */

void
ArtesaIRPluginUI::say (string const& t)
{
	_status.set_text (t);
}

void
ArtesaIRPluginUI::ir_changed ()
{
	_data_dirty = true;
	string status;

	for (uint32_t s = 0; s < 2; ++s) {
		P::IRInfo const i = _air->ir_info (s);
		SlotRow&        r = _slot[s];

		string tip;
		if (i.name.empty ()) {
			r.name.set_text (s == 1 && _air->kind () == P::Reverb ? _("Load…") : _("Load an IR…"));
			tip = _("Click to choose a file, or drop one here");
		} else {
			r.name.set_text (i.missing ? string_compose (_("Missing: %1"), i.name) : i.name);
			if (i.missing) {
				tip = string_compose (_("The file was not found:\n%1"), i.origin);
			} else {
				tip = i.origin + "\n" + describe (i);
			}
		}
		set_tooltip (r.name, Gtkmm2ext::markup_escape_text (tip));
		r.prev.set_sensitive (!i.name.empty ());
		r.next.set_sensitive (!i.name.empty ());
		r.clear.set_sensitive (!i.name.empty ());

		if (i.missing) {
			status = string_compose (_("The file \"%1\" was not found. Load it again."), i.name);
		} else if (i.loaded && s == 0 && status.empty ()) {
			if (_air->kind () == P::Reverb) {
				status = describe (i);
				if (i.channels >= 4) {
					status += string (" · ") + _("true stereo");
				}
			} else if (i.channels > 1) {
				status = _("The file has more than one channel: the first one is used.");
			}
		}
	}

	bool const both = _air->ir_info (0).loaded && _air->ir_info (1).loaded;
	_align_button.set_sensitive (both);
	if (_air->kind () == P::Reverb) {
		/* a file with four channels already has the right input */
		bool const four = _air->ir_info (0).channels >= 4;
		_slot[1].box.set_sensitive (!four || _air->ir_info (1).loaded);
		if (four && _air->ir_info (1).loaded) {
			status = _("The first file is true stereo already: the second one is not used.");
		}
	}
	if (status.empty () && !_air->ir_info (0).loaded && !_air->ir_info (1).loaded) {
		status = _("Without an impulse response the sound passes unchanged.");
	}
	say (status);
}

void
ArtesaIRPluginUI::choose_file (uint32_t slot)
{
	Gtk::FileChooserDialog d (_("Load Impulse Response"), Gtk::FILE_CHOOSER_ACTION_OPEN);
	if (Gtk::Window* w = dynamic_cast<Gtk::Window*> (get_toplevel ())) {
		d.set_transient_for (*w);
	}
	d.add_button (Gtk::Stock::CANCEL, Gtk::RESPONSE_CANCEL);
	d.add_button (Gtk::Stock::OPEN, Gtk::RESPONSE_OK);
	d.set_default_response (Gtk::RESPONSE_OK);

	Gtk::FileFilter audio, all;
	audio.set_name (_("Audio files"));
	for (char const* e : { "wav", "wave", "aif", "aiff", "aifc", "flac", "caf", "w64", "rf64", "ogg" }) {
		/* case does not matter */
		string pat = "*.";
		for (char const* c = e; *c; ++c) {
			if (g_ascii_isalpha (*c)) {
				pat += string ("[") + *c + (char) g_ascii_toupper (*c) + "]";
			} else {
				pat += *c;
			}
		}
		audio.add_pattern (pat);
	}
	all.set_name (_("All files"));
	all.add_pattern ("*");
	d.add_filter (audio);
	d.add_filter (all);

	string const origin = _air->ir_info (slot).origin;
	if (!origin.empty () && Glib::file_test (origin, Glib::FILE_TEST_EXISTS)) {
		d.set_filename (origin);
	} else if (!last_folder.empty ()) {
		d.set_current_folder (last_folder);
	}

	if (d.run () != Gtk::RESPONSE_OK) {
		return;
	}
	string const f = d.get_filename ();
	d.hide ();
	last_folder = Glib::path_get_dirname (f);

	string err;
	if (!_air->load_ir (slot, f, err)) {
		say (string_compose (_("Cannot load \"%1\": %2"), Glib::path_get_basename (f), err));
	}
}

void
ArtesaIRPluginUI::step (uint32_t slot, int direction)
{
	string err;
	if (!_air->step_ir (slot, direction, err)) {
		say (err);
	}
}

void
ArtesaIRPluginUI::clear (uint32_t slot)
{
	_air->clear_ir (slot);
}

void
ArtesaIRPluginUI::align ()
{
	ArtesaIR::Alignment const a = _air->find_alignment ();
	if (!a.valid) {
		say (_("These two impulse responses cannot be aligned."));
		return;
	}
	auto set = [this] (uint32_t p, double v) {
		if (std::shared_ptr<AutomationControl> ac = std::dynamic_pointer_cast<AutomationControl> (_pib->control (Evoral::Parameter (PluginAutomation, 0, p)))) {
			ac->set_value (v, PBD::Controllable::NoGroup);
		}
	};
	set (P::mic_parameter (0, P::MicDelay), a.delay_a * 1000.);
	set (P::mic_parameter (1, P::MicDelay), a.delay_b * 1000.);
	set (P::mic_parameter (0, P::MicInvert), 0);
	set (P::mic_parameter (1, P::MicInvert), a.invert_b ? 1 : 0);

	double const ms = 1000. * std::max (a.delay_a, a.delay_b);
	char         b[160];
	if (ms < .001) {
		snprintf (b, sizeof (b), "%s", _("The microphones were aligned already."));
	} else {
		snprintf (b, sizeof (b), _("Mic %s delayed by %.2f ms."), a.delay_a > 0 ? "A" : "B", ms);
	}
	say (string (b) + (a.invert_b ? string (" ") + _("Phase of Mic B inverted.") : string ()));
}

/** A mono track sends one channel through its plugins, unless a plugin has
 *  two outputs. That can be chosen with the pins too, but nobody looks there. */
void
ArtesaIRPluginUI::toggle_stereo ()
{
	Route* r = _pi ? dynamic_cast<Route*> (_pi->owner ()) : 0;
	if (!r) {
		return;
	}
	uint32_t const want = _pi->output_streams ().n_audio () == 2 ? 1 : 2;
	if (_pi->session ().actively_recording ()) {
		say (_("The outputs cannot be changed while recording."));
		return;
	}
	r->plugin_preset_output (_pi, ChanCount (DataType::AUDIO, want));
	if (_pi->output_streams ().n_audio () != want) {
		say (_("This track has strict I/O: it always has as many outputs as inputs."));
	}
	channels_changed ();
}

void
ArtesaIRPluginUI::channels_changed ()
{
	if (!_pi) {
		_stereo_button.hide ();
		return;
	}
	bool const mono   = _pi->input_streams ().n_audio () < 2;
	bool const stereo = _pi->output_streams ().n_audio () >= 2;
	if (mono) {
		_stereo_button.show ();
	} else {
		_stereo_button.hide ();
	}
	_stereo_button.set_active (stereo);
	for (Gtk::Widget* p : _pan) {
		if (p) {
			p->set_sensitive (stereo);
		}
	}
}

void
ArtesaIRPluginUI::accept_drops (Gtk::Widget& w, uint32_t slot)
{
	std::vector<Gtk::TargetEntry> targets;
	targets.push_back (Gtk::TargetEntry ("text/uri-list"));
	w.drag_dest_set (targets, Gtk::DEST_DEFAULT_ALL, Gdk::ACTION_COPY);
	w.signal_drag_data_received ().connect (sigc::bind (sigc::mem_fun (*this, &ArtesaIRPluginUI::drag_data_received), slot));
}

void
ArtesaIRPluginUI::drag_data_received (const Glib::RefPtr<Gdk::DragContext>& ctx, int, int, const Gtk::SelectionData& data, guint, guint time, uint32_t slot)
{
	bool   ok = false;
	string err;
	/* two files at once: one for each slot */
	for (auto const& u : data.get_uris ()) {
		if (slot >= P::n_slots) {
			break;
		}
		try {
			string const f = Glib::filename_from_uri (u);
			if (_air->load_ir (slot, f, err)) {
				ok = true;
				++slot;
			} else {
				say (string_compose (_("Cannot load \"%1\": %2"), Glib::path_get_basename (f), err));
			}
		} catch (Glib::ConvertError const&) {
		}
	}
	ctx->drag_finish (ok, false, time);
}

/* --------------------------------------------------------------- displays */

bool
ArtesaIRPluginUI::mic_heard (uint32_t m) const
{
	bool const solo = value (P::mic_parameter (0, P::MicSolo)) > .5f || value (P::mic_parameter (1, P::MicSolo)) > .5f;
	return value (P::mic_parameter (m, P::MicMute)) < .5f && (!solo || value (P::mic_parameter (m, P::MicSolo)) > .5f);
}

/** The first milliseconds of a microphone, with its delay and phase: both
 *  displays have the same time scale, so that they can be compared. */
bool
ArtesaIRPluginUI::expose_wave (GdkEventExpose* ev, uint32_t m)
{
	Cairo::RefPtr<Cairo::Context> cr = _wave[m].get_window ()->create_cairo_context ();
	double const                  w = _wave[m].get_width (), h = _wave[m].get_height ();
	paint_background (cr, ev);
	cr->set_font_size (9 * _scale);

	double const ms = 12;
	cr->set_line_width (1);
	for (int t = 2; t < ms; t += 2) {
		double const x = floor (w * t / ms) + .5;
		cr->set_source_rgb (.17, .19, .22);
		cr->move_to (x, 0);
		cr->line_to (x, h);
		cr->stroke ();
		cr->set_source_rgb (.45, .48, .52);
		draw_text (cr, x + 3, h - 4, string_compose ("%1 ms", t));
	}
	cr->set_source_rgb (.3, .32, .35);
	cr->move_to (0, floor (h / 2) + .5);
	cr->line_to (w, floor (h / 2) + .5);
	cr->stroke ();

	std::shared_ptr<ArtesaIR::IRData const> d = _air->ir_data (m);
	if (!d) {
		return true;
	}
	std::vector<float> const& ir = d->channels[0];
	float                     peak = 0;
	for (float s : ir) {
		peak = std::max (peak, fabsf (s));
	}
	if (peak <= 0) {
		return true;
	}

	double const delay = value (P::mic_parameter (m, P::MicDelay));
	double const sign  = value (P::mic_parameter (m, P::MicInvert)) > .5f ? 1 : -1; /* y points down */
	double const amp   = sign * (h * .5 - 4) / peak;
	double const per   = w / (ms * d->sample_rate / 1000.); /* pixels per sample */

	cr->set_source_rgba (mic_color[m][0], mic_color[m][1], mic_color[m][2], mic_heard (m) ? 1. : .35);
	cr->set_line_width (1.3);
	cr->set_line_join (Cairo::LINE_JOIN_ROUND);
	double const x0 = w * delay / ms;
	cr->move_to (0, h / 2);
	cr->line_to (x0, h / 2);
	for (size_t i = 0; i < ir.size (); ++i) {
		double const x = x0 + i * per;
		cr->line_to (x, h / 2 + amp * ir[i]);
		if (x > w) {
			break;
		}
	}
	cr->stroke ();
	return true;
}

/** Frequency response: each microphone and what comes out of both */
bool
ArtesaIRPluginUI::expose_response (GdkEventExpose* ev)
{
	Cairo::RefPtr<Cairo::Context> cr = _display.get_window ()->create_cairo_context ();
	double const                  w = _display.get_width (), h = _display.get_height ();
	paint_background (cr, ev);
	cr->set_font_size (9 * _scale);

	double const f0 = 40, f1 = 16000, top = 18, range = 54;
	auto         xf = [&] (double f) { return w * log (f / f0) / log (f1 / f0); };
	auto         yd = [&] (double db) { return h * (top - db) / range; };

	cr->set_line_width (1);
	for (double db = 12; db > top - range; db -= 12) {
		cr->set_source_rgb (.17, .19, .22);
		cr->move_to (0, floor (yd (db)) + .5);
		cr->line_to (w, floor (yd (db)) + .5);
		cr->stroke ();
		cr->set_source_rgb (.45, .48, .52);
		draw_text (cr, 4, yd (db) - 3, string_compose ("%1 dB", (int) db));
	}
	static struct {
		double      f;
		char const* t;
	} const marks[] = { { 100, "100" }, { 200, "200" }, { 500, "500" }, { 1000, "1k" }, { 2000, "2k" }, { 5000, "5k" }, { 10000, "10k" } };
	for (auto const& k : marks) {
		double const x = floor (xf (k.f)) + .5;
		cr->set_source_rgb (.17, .19, .22);
		cr->move_to (x, 0);
		cr->line_to (x, h);
		cr->stroke ();
		cr->set_source_rgb (.45, .48, .52);
		draw_text (cr, x + 3, h - 4, k.t);
	}

	size_t const bins = fft_size / 2 + 1;
	bool const   have[2] = { _spectrum[0].size () == bins, _spectrum[1].size () == bins };
	if (!have[0] && !have[1]) {
		return true;
	}

	double const sr = _air->session ().nominal_sample_rate ();

	/* power per bin of A, B and both */
	std::vector<double> pw[3];
	std::vector<std::complex<double>> sum (bins);
	for (uint32_t m = 0; m < 2; ++m) {
		if (!have[m]) {
			continue;
		}
		double const gain  = _match[m] * dB_to_coefficient (value (P::mic_parameter (m, P::MicLevel)));
		double const sign  = value (P::mic_parameter (m, P::MicInvert)) > .5f ? -1 : 1;
		double const delay = value (P::mic_parameter (m, P::MicDelay)) / 1000.;
		pw[m].resize (bins);
		for (size_t b = 0; b < bins; ++b) {
			std::complex<double> v = std::complex<double> (_spectrum[m][b]) * gain * sign;
			pw[m][b]               = std::norm (v);
			if (mic_heard (m)) {
				sum[b] += v * std::polar (1., -2. * M_PI * b * sr / fft_size * delay);
			}
		}
	}

	/* the cuts, and what goes out */
	double const low = value (P::PantallaLowCut), high = value (P::PantallaHighCut);
	double const out = dB_to_coefficient (value (P::PantallaOutput));
	pw[2].resize (bins);
	for (size_t b = 0; b < bins; ++b) {
		double const f = b * sr / fft_size;
		double       p = std::norm (sum[b]) * out * out;
		if (low > 20) {
			double const r = pow (f / low, 4);
			p *= r / (1 + r);
		}
		if (high < 20000) {
			p /= 1 + pow (f / high, 4);
		}
		pw[2][b] = p;
	}

	bool const both = have[0] && have[1];
	for (int c = 0; c < 3; ++c) {
		if (pw[c].empty ()) {
			continue;
		}
		/* running sums: the average over 1/6 octave for each pixel */
		std::vector<double> acc (bins + 1, 0.);
		for (size_t b = 0; b < bins; ++b) {
			acc[b + 1] = acc[b] + pw[c][b];
		}
		auto at = [&] (double b) {
			size_t const i = std::min<size_t> (bins - 1, b);
			return acc[i] + (b - i) * pw[c][i];
		};
		if (c < 2) {
			cr->set_source_rgba (mic_color[c][0], mic_color[c][1], mic_color[c][2], !mic_heard (c) ? .2 : both ? .7 : .5);
			cr->set_line_width (1.2);
		} else {
			cr->set_source_rgb (.93, .95, .97);
			cr->set_line_width (2);
		}
		for (int x = 0; x <= (int) w; ++x) {
			double const f  = f0 * pow (f1 / f0, x / w);
			double const lo = std::min<double> (bins - 1, f * .944 * fft_size / sr + .5);
			double const hi = std::min<double> (bins, f * 1.059 * fft_size / sr + .5);
			double const p  = (at (hi) - at (lo)) / std::max (hi - lo, 1e-6);
			double const y  = yd (10. * log10 (std::max (p, 1e-12)));
			if (x == 0) {
				cr->move_to (x, y);
			} else {
				cr->line_to (x, y);
			}
		}
		cr->stroke ();
	}
	return true;
}

/** Level of the impulse response over time, left up and right down */
bool
ArtesaIRPluginUI::expose_reverb (GdkEventExpose* ev)
{
	Cairo::RefPtr<Cairo::Context> cr = _display.get_window ()->create_cairo_context ();
	double const                  w = _display.get_width (), h = _display.get_height ();
	paint_background (cr, ev);
	cr->set_font_size (9 * _scale);

	double const sr  = _air->session ().nominal_sample_rate ();
	double const pre = value (P::ReverbPreDelay) / 1000.;
	size_t const len = std::max (_shaped[0].size (), _shaped[1].size ());
	double const sec = len ? pre + len / sr : 1.;

	/* a line every 50 ms, 100 ms, ... 5 s, whatever has room */
	double step = 5;
	for (double s : { .01, .02, .05, .1, .2, .5, 1., 2. }) {
		if (w * s / sec > 55 * _scale) {
			step = s;
			break;
		}
	}
	cr->set_line_width (1);
	for (double t = step; t < sec; t += step) {
		double const x = floor (w * t / sec) + .5;
		cr->set_source_rgb (.17, .19, .22);
		cr->move_to (x, 0);
		cr->line_to (x, h);
		cr->stroke ();
		cr->set_source_rgb (.45, .48, .52);
		char b[32];
		if (step < 1) {
			snprintf (b, sizeof (b), "%.0f ms", t * 1000);
		} else {
			snprintf (b, sizeof (b), "%.0f s", t);
		}
		draw_text (cr, x + 3, h - 4, b);
	}

	float peak = 0;
	for (uint32_t c = 0; c < 2; ++c) {
		for (float s : _shaped[c]) {
			peak = std::max (peak, fabsf (s));
		}
	}
	double const mid = floor (h / 2) + .5;
	if (peak > 0) {
		double const range = 72; /* dB from the middle to the edge */
		for (uint32_t c = 0; c < 2; ++c) {
			std::vector<float> const& ir = _shaped[c];
			cr->set_source_rgba (mic_color[c][0], mic_color[c][1], mic_color[c][2], .9);
			cr->move_to (w * pre / sec, mid);
			for (int x = floor (w * pre / sec); x <= (int) w; ++x) {
				double const t0 = std::max (0., x / w * sec - pre), t1 = std::max (0., (x + 1) / w * sec - pre);
				size_t const a = std::min<size_t> (ir.size (), t0 * sr), b = std::min<size_t> (ir.size (), std::max (t0 * sr + 1, t1 * sr));
				float        p = 0;
				for (size_t i = a; i < b; ++i) {
					p = std::max (p, fabsf (ir[i]));
				}
				double const db = 20. * log10 (std::max (p / peak, 1e-6f));
				double const y  = std::max (0., 1. + db / range) * (h / 2 - 4);
				cr->line_to (x, c == 0 ? mid - y : mid + y);
			}
			cr->line_to (w, mid);
			cr->close_path ();
			cr->fill ();
		}
		cr->set_source_rgb (.8, .83, .87);
		draw_text (cr, 4, 12 * _scale, "L");
		draw_text (cr, 4, h - 16 * _scale, "R");
	}
	cr->set_source_rgb (.3, .32, .35);
	cr->move_to (0, mid);
	cr->line_to (w, mid);
	cr->stroke ();
	return true;
}
