/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#include <cmath>

#include <glibmm/main.h>
#include <glibmm/miscutils.h>

#include <ytkmm/alignment.h>
#include <ytkmm/box.h>
#include <ytkmm/button.h>
#include <ytkmm/checkbutton.h>
#include <ytkmm/comboboxtext.h>
#include <ytkmm/entry.h>
#include <ytkmm/filechooserdialog.h>
#include <ytkmm/label.h>
#include <ytkmm/spinbutton.h>
#include <ytkmm/stock.h>
#include <ytkmm/table.h>

#include "pbd/compose.h"
#include "pbd/error.h"
#include "pbd/xml++.h"

#include "ardour/session.h"
#include "ardour/session_directory.h"

#include "ardour_dialog.h"
#include "ardour_message.h"
#include "ardour_ui.h"
#include "artesa_live_output_dialog.h"
#include "artesa_remote.h"

#include "pbd/i18n.h"

using namespace ARDOUR;
using std::string;

typedef ArtesaLiveOutput Live;

sigc::signal<void> ArtesaLiveOutputUI::Changed;

namespace {

char const* const state_node = X_("ArtesaLiveOutput");

int const kbps_list[] = { 96, 128, 160, 192, 256, 320 };
int const rate_list[] = { 0, 44100, 48000, 88200, 96000, 192000 };

struct FormatName {
	Live::Format format;
	char const*  id;
	char const*  name;
} const formats[] = {
	{ Live::WAV, "wav", N_("WAV") },
	{ Live::W64, "w64", N_("Wave64") },
	{ Live::AIFF, "aiff", N_("AIFF") },
	{ Live::CAF, "caf", N_("CAF") },
	{ Live::FLAC, "flac", N_("FLAC") },
	{ Live::Vorbis, "ogg", N_("Ogg Vorbis") },
	{ Live::Opus, "opus", N_("Opus") },
	{ Live::MP3, "mp3", N_("MP3") },
};

bool
lossy (Live::Format f)
{
	return f == Live::Vorbis || f == Live::Opus || f == Live::MP3;
}

class Dialog : public ArdourDialog
{
public:
	Dialog (Session&, Live::Config const&);
	Live::Config config () const;

private:
	void update ();
	void browse ();

	Session& _s;

	std::vector<Live::Format> _format_at;

	Gtk::Entry        _dir, _name;
	Gtk::Button       _browse;
	Gtk::Label        _preview;
	Gtk::ComboBoxText _format, _bits, _kbps, _rate, _channels, _marks;
	Gtk::CheckButton  _only_rolling, _stop, _gate;
	Gtk::SpinButton   _gate_db, _gate_ms;
	Gtk::Label        _bits_label, _marks_label;
};

Dialog::Dialog (Session& s, Live::Config const& c)
	: ArdourDialog (_("Save Live Output to Disk"), true)
	, _s (s)
	, _browse (_("Browse..."))
	, _only_rolling (_("Save output only while playing or recording"))
	, _stop (_("Stop saving output on first stop"))
	, _gate (_("Do not save when below (dB):"))
	, _gate_db (*Gtk::manage (new Gtk::Adjustment (c.gate_db, -120, 0, 1, 6)), 0, 1)
	, _gate_ms (*Gtk::manage (new Gtk::Adjustment (c.gate_ms, 10, 60000, 100, 1000)), 0, 0)
{
	_dir.set_text (Glib::path_get_dirname (c.path));
	_name.set_text (Glib::path_get_basename (c.path));
	_name.set_width_chars (44);

	int n = 0;
	for (auto const& f : formats) {
		if (!Live::available (f.format)) {
			continue;
		}
		_format.append_text (_(f.name));
		_format_at.push_back (f.format);
		if (f.format == c.format) {
			_format.set_active (n);
		}
		++n;
	}
	if (_format.get_active_row_number () < 0) {
		_format.set_active (0);
	}
	_bits.append_text (_("16 bit"));
	_bits.append_text (_("24 bit"));
	_bits.append_text (_("32 bit float"));
	_bits.set_active (c.bits == 16 ? 0 : c.bits == 32 ? 2 : 1);
	n = 0;
	for (int k : kbps_list) {
		_kbps.append_text (string_compose (_("%1 kbps"), k));
		if (k == c.kbps) {
			_kbps.set_active (n);
		}
		++n;
	}
	if (_kbps.get_active_row_number () < 0) {
		_kbps.set_active (n - 1);
	}
	n = 0;
	for (int r : rate_list) {
		_rate.append_text (r ? string_compose (_("%1 Hz"), r) : string_compose (_("Session's (%1 Hz)"), s.sample_rate ()));
		if (r == c.rate) {
			_rate.set_active (n);
		}
		++n;
	}
	if (_rate.get_active_row_number () < 0) {
		_rate.set_active (0);
	}
	_channels.append_text (_("Mono"));
	_channels.append_text (_("Stereo"));
	_channels.append_text (_("All of the master's"));
	_channels.set_active (c.channels == 1 ? 0 : c.channels == 0 ? 2 : 1);
	for (auto const& m : { _("None"), _("Markers and regions"), _("Markers and regions whose name starts with #"), _("Markers only"),
	                       _("Markers whose name starts with #"), _("Regions only"), _("Regions whose name starts with #") }) {
		_marks.append_text (m);
	}
	_marks.set_active (c.marks);
	_only_rolling.set_active (c.only_rolling);
	_stop.set_active (c.stop_on_stop);
	_gate.set_active (c.gate);

	auto label = [] (string const& t) {
		Gtk::Label* l = Gtk::manage (new Gtk::Label (t));
		l->set_alignment (1, 0.5);
		return l;
	};
	_bits_label.set_alignment (1, 0.5);
	_marks_label.set_text (_("Markers in the file:"));
	_marks_label.set_alignment (1, 0.5);
	_preview.set_alignment (0, 0.5);
	_preview.set_ellipsize (Pango::ELLIPSIZE_MIDDLE);

	Gtk::HBox* bb = Gtk::manage (new Gtk::HBox (false, 6));
	bb->pack_start (_bits, true, true);
	bb->pack_start (_kbps, true, true);

	Gtk::Table* t = Gtk::manage (new Gtk::Table (8, 3));
	t->set_spacings (6);
	Gtk::AttachOptions const F = Gtk::FILL, E = Gtk::EXPAND | Gtk::FILL;
	int r = 0;
	t->attach (*label (_("Folder:")), 0, 1, r, r + 1, F, F);
	t->attach (_dir, 1, 2, r, r + 1, E, F);
	t->attach (_browse, 2, 3, r, r + 1, F, F);
	++r;
	t->attach (*label (_("File name:")), 0, 1, r, r + 1, F, F);
	t->attach (_name, 1, 3, r, r + 1, E, F);
	++r;
	t->attach (_preview, 1, 3, r, r + 1, E, F);
	++r;
	t->attach (*label (_("Format:")), 0, 1, r, r + 1, F, F);
	t->attach (_format, 1, 3, r, r + 1, E, F);
	++r;
	t->attach (_bits_label, 0, 1, r, r + 1, F, F);
	t->attach (*bb, 1, 3, r, r + 1, E, F);
	++r;
	t->attach (*label (_("Sample rate:")), 0, 1, r, r + 1, F, F);
	t->attach (_rate, 1, 3, r, r + 1, E, F);
	++r;
	t->attach (*label (_("Channels:")), 0, 1, r, r + 1, F, F);
	t->attach (_channels, 1, 3, r, r + 1, E, F);
	++r;
	t->attach (_marks_label, 0, 1, r, r + 1, F, F);
	t->attach (_marks, 1, 3, r, r + 1, E, F);

	Gtk::HBox* g = Gtk::manage (new Gtk::HBox (false, 6));
	g->pack_start (_gate, false, false);
	g->pack_start (_gate_db, false, false);
	g->pack_start (*label (_("for more than (ms):")), false, false);
	g->pack_start (_gate_ms, false, false);

	Gtk::Label* help = Gtk::manage (new Gtk::Label (
	    _("Everything the master bus delivers is saved, also while the transport is stopped, until you choose this menu item again or click "
	      "the time in the transport bar. With the options above, what is skipped leaves no gap in the file.\n"
	      "In the name: $project $session $date $time $datetime $year $month $day $hour $minute $second $tempo $user")));
	help->set_line_wrap (true);
	help->set_alignment (0, 0.5);
	help->set_size_request (520, -1);

	Gtk::VBox* v = get_vbox ();
	v->set_spacing (10);
	v->set_border_width (10);
	v->pack_start (*t, false, false);
	v->pack_start (_only_rolling, false, false);
	v->pack_start (_stop, false, false);
	v->pack_start (*g, false, false);
	v->pack_start (*help, false, false);

	add_button (Gtk::Stock::CANCEL, Gtk::RESPONSE_CANCEL);
	add_button (_("Start"), Gtk::RESPONSE_OK);
	set_default_response (Gtk::RESPONSE_OK);
	_name.set_activates_default (true);

	_browse.signal_clicked ().connect (sigc::mem_fun (*this, &Dialog::browse));
	_format.signal_changed ().connect (sigc::mem_fun (*this, &Dialog::update));
	_gate.signal_toggled ().connect (sigc::mem_fun (*this, &Dialog::update));
	_name.signal_changed ().connect (sigc::mem_fun (*this, &Dialog::update));
	_dir.signal_changed ().connect (sigc::mem_fun (*this, &Dialog::update));
	v->show_all ();
	update ();
}

void
Dialog::update ()
{
	Live::Config const c = config ();
	bool const         l = lossy (c.format);
	if (c.format == Live::FLAC && c.bits == 32) {
		_bits.set_active (1); /* integers only */
	}
	_bits_label.set_text (l ? _("Quality:") : _("Bit depth:"));
	if (l) {
		_kbps.show ();
		_bits.hide ();
	} else {
		_bits.show ();
		_kbps.hide ();
	}
	_marks.set_sensitive (c.format == Live::WAV);
	_marks_label.set_sensitive (c.format == Live::WAV);
	_gate_db.set_sensitive (c.gate);
	_gate_ms.set_sensitive (c.gate);
	_preview.set_text (Glib::path_get_basename (Live::expand (_s, _name.get_text ())) + "." + Live::extension (c.format));
	set_response_sensitive (Gtk::RESPONSE_OK, !_name.get_text ().empty () && Glib::path_is_absolute (_dir.get_text ()));
}

void
Dialog::browse ()
{
	Gtk::FileChooserDialog d (*this, _("Folder"), Gtk::FILE_CHOOSER_ACTION_SELECT_FOLDER);
	d.add_button (Gtk::Stock::CANCEL, Gtk::RESPONSE_CANCEL);
	d.add_button (Gtk::Stock::OPEN, Gtk::RESPONSE_OK);
	d.set_current_folder (_dir.get_text ());
	if (d.run () == Gtk::RESPONSE_OK) {
		_dir.set_text (d.get_filename ());
	}
}

Live::Config
Dialog::config () const
{
	Live::Config c;
	c.path         = Glib::build_filename (_dir.get_text (), _name.get_text ());
	int const f    = _format.get_active_row_number ();
	c.format       = f >= 0 ? _format_at[f] : Live::WAV;
	c.bits         = _bits.get_active_row_number () == 0 ? 16 : _bits.get_active_row_number () == 2 ? 32 : 24;
	c.kbps         = kbps_list[std::max (0, _kbps.get_active_row_number ())];
	c.rate         = rate_list[std::max (0, _rate.get_active_row_number ())];
	c.channels     = _channels.get_active_row_number () == 0 ? 1 : _channels.get_active_row_number () == 2 ? 0 : 2;
	c.marks        = (Live::Marks)std::max (0, _marks.get_active_row_number ());
	c.only_rolling = _only_rolling.get_active ();
	c.stop_on_stop = _stop.get_active ();
	c.gate         = _gate.get_active ();
	c.gate_db      = _gate_db.get_value ();
	c.gate_ms      = _gate_ms.get_value_as_int ();
	return c;
}

Session*
the_session ()
{
	return ARDOUR_UI::instance () ? ARDOUR_UI::instance ()->the_session () : 0;
}

} // namespace

namespace ArtesaLiveOutputUI {

Live::Config
load (Session& s)
{
	Live::Config c;
	c.path = Glib::build_filename (s.session_directory ().export_path (), "$project-live-$datetime");
	if (XMLNode* n = s.extra_xml (state_node)) {
		int f = c.format, m = c.marks;
		n->get_property (X_("path"), c.path);
		n->get_property (X_("format"), f);
		n->get_property (X_("bits"), c.bits);
		n->get_property (X_("kbps"), c.kbps);
		n->get_property (X_("rate"), c.rate);
		n->get_property (X_("channels"), c.channels);
		n->get_property (X_("only-rolling"), c.only_rolling);
		n->get_property (X_("stop-on-stop"), c.stop_on_stop);
		n->get_property (X_("gate"), c.gate);
		n->get_property (X_("gate-db"), c.gate_db);
		n->get_property (X_("gate-ms"), c.gate_ms);
		n->get_property (X_("marks"), m);
		c.format = (Live::Format)std::max (0, std::min ((int)Live::MP3, f));
		c.marks  = (Live::Marks)std::max (0, std::min ((int)Live::RegionsHash, m));
	}
	return c;
}

void
save (Session& s, Live::Config const& c)
{
	XMLNode* n = new XMLNode (state_node);
	n->set_property (X_("path"), c.path);
	n->set_property (X_("format"), (int)c.format);
	n->set_property (X_("bits"), c.bits);
	n->set_property (X_("kbps"), c.kbps);
	n->set_property (X_("rate"), c.rate);
	n->set_property (X_("channels"), c.channels);
	n->set_property (X_("only-rolling"), c.only_rolling);
	n->set_property (X_("stop-on-stop"), c.stop_on_stop);
	n->set_property (X_("gate"), c.gate);
	n->set_property (X_("gate-db"), c.gate_db);
	n->set_property (X_("gate-ms"), c.gate_ms);
	n->set_property (X_("marks"), (int)c.marks);
	s.add_extra_xml (*n);
	s.set_dirty ();
}

static bool
tick ()
{
	static bool was = false;
	Live&       l   = Live::instance ();
	if (l.finished ()) {
		stop ();
	}
	if (l.active () || was) {
		was = l.active ();
		Changed (); /* EMIT SIGNAL */
	}
	return true;
}

void
init ()
{
	static bool done = false;
	if (!done) {
		done = true;
		Glib::signal_timeout ().connect (sigc::ptr_fun (&tick), 250);
	}
}

string
status ()
{
	Live&     l = Live::instance ();
	int const s = l.seconds ();
	char      b[64];
	if (s >= 3600) {
		snprintf (b, sizeof (b), "%d:%02d:%02d", s / 3600, (s / 60) % 60, s % 60);
	} else {
		snprintf (b, sizeof (b), "%d:%02d", s / 60, s % 60);
	}
	return string_compose (l.paused () ? _("Paused %1") : _("Saving %1"), b);
}

void
stop ()
{
	Live& l = Live::instance ();
	if (!l.active ()) {
		return;
	}
	uint64_t const lost = l.dropped ();
	l.stop ();
	if (!l.error ().empty ()) {
		PBD::error << string_compose (_("Live output: %1 (%2)"), l.error (), l.path ()) << endmsg;
	} else {
		PBD::info << string_compose (_("Live output saved: %1"), l.path ()) << endmsg;
	}
	if (lost) {
		PBD::warning << string_compose (_("Live output: the disk was too slow, %1 samples are missing"), lost) << endmsg;
	}
	Changed (); /* EMIT SIGNAL */
}

void
toggle ()
{
	Session* s = the_session ();
	if (!s) {
		return;
	}
	init ();
	if (Live::instance ().active ()) {
		stop ();
		return;
	}
	Dialog d (*s, load (*s));
	if (d.run () != Gtk::RESPONSE_OK) {
		return;
	}
	d.hide ();
	Live::Config const c = d.config ();
	save (*s, c);
	string err;
	if (!Live::instance ().start (*s, c, err)) {
		ArdourMessageDialog m (err, false, Gtk::MESSAGE_ERROR);
		m.run ();
	}
	Changed (); /* EMIT SIGNAL */
}

} // namespace ArtesaLiveOutputUI

/* --------------------------------------------------------------------- MCP */

namespace ArtesaRemoteGUI {

static void
live_json (std::ostringstream& out)
{
	Live& l = Live::instance ();
	out << "{\"saving\":" << b (l.active ()) << ",\"paused\":" << b (l.paused ()) << ",\"seconds\":" << num (l.seconds ())
	    << ",\"path\":" << (l.path ().empty () ? string ("null") : q (l.path ())) << ",\"lostSamples\":" << l.dropped ()
	    << ",\"error\":" << (l.error ().empty () ? string ("null") : q (l.error ())) << "}";
}

void
register_live_output_tools ()
{
	add ("liveOutput/status", "Save live output: status", "Whether the live output of the master bus is being saved to a file, how much is saved, and where.",
	     "{\"type\":\"object\",\"properties\":{},\"additionalProperties\":false}",
	     [] (pt::ptree const&, std::ostringstream& out, string&) {
		     live_json (out);
		     return true;
	     });
	add ("liveOutput/start", "Save live output: start",
	     "Start saving what the master bus delivers to an audio file, in real time, whatever the transport does, until liveOutput/stop. "
	     "Options not given are those last used in the session. path: absolute, without extension; $project $date $time $datetime are replaced; "
	     "an existing file is never overwritten. bits: 16, 24, 32 (float). kbps: lossy formats. sampleRate 0: the session's. channels: 1, 2, or 0 "
	     "for all of the master's. onlyWhileRolling: skip while the transport is stopped. stopOnFirstStop: finish when the transport stops. "
	     "skipBelowDb: skip when quieter than this for skipAfterMs (null or absent: never). markers: cues in the file (wav only).",
	     "{\"type\":\"object\",\"properties\":{\"path\":{\"type\":\"string\"},\"format\":{\"type\":\"string\",\"enum\":[\"wav\",\"w64\",\"aiff\",\"caf\",\"flac\",\"ogg\",\"opus\",\"mp3\"]},"
	     "\"bits\":{\"type\":\"integer\",\"enum\":[16,24,32]},\"kbps\":{\"type\":\"integer\"},\"sampleRate\":{\"type\":\"integer\"},\"channels\":{\"type\":\"integer\"},"
	     "\"onlyWhileRolling\":{\"type\":\"boolean\"},\"stopOnFirstStop\":{\"type\":\"boolean\"},\"skipBelowDb\":{\"type\":\"number\"},\"skipAfterMs\":{\"type\":\"integer\"},"
	     "\"markers\":{\"type\":\"string\",\"enum\":[\"none\",\"markers+regions\",\"markers+regions#\",\"markers\",\"markers#\",\"regions\",\"regions#\"]}},"
	     "\"additionalProperties\":false}",
	     [] (pt::ptree const& a, std::ostringstream& out, string& err) {
		     Session* s = session ();
		     if (!s) {
			     err = "No session loaded";
			     return false;
		     }
		     Live::Config c = ArtesaLiveOutputUI::load (*s);
		     if (auto v = get_str (a, "path")) {
			     c.path = *v;
		     }
		     if (auto v = get_str (a, "format")) {
			     bool ok = false;
			     for (auto const& f : formats) {
				     if (*v == f.id) {
					     c.format = f.format;
					     ok       = true;
				     }
			     }
			     if (!ok) {
				     err = "Unknown format";
				     return false;
			     }
		     }
		     if (auto v = get_num (a, "bits")) {
			     c.bits = *v;
		     }
		     if (auto v = get_num (a, "kbps")) {
			     c.kbps = *v;
		     }
		     if (auto v = get_num (a, "sampleRate")) {
			     if (*v != 0 && (*v < 8000 || *v > 384000)) {
				     err = "Bad sampleRate";
				     return false;
			     }
			     c.rate = *v;
		     }
		     if (auto v = get_num (a, "channels")) {
			     if (*v < 0 || *v > 2) {
				     err = "channels: 0, 1 or 2";
				     return false;
			     }
			     c.channels = *v;
		     }
		     if (auto v = get_bool (a, "onlyWhileRolling")) {
			     c.only_rolling = *v;
		     }
		     if (auto v = get_bool (a, "stopOnFirstStop")) {
			     c.stop_on_stop = *v;
		     }
		     if (auto v = get_num (a, "skipBelowDb")) {
			     c.gate    = true;
			     c.gate_db = std::max (-120., std::min (0., *v));
		     } else {
			     c.gate = false;
		     }
		     if (auto v = get_num (a, "skipAfterMs")) {
			     c.gate_ms = std::max (1., std::min (600000., *v));
		     }
		     if (auto v = get_str (a, "markers")) {
			     char const* const names[] = { "none", "markers+regions", "markers+regions#", "markers", "markers#", "regions", "regions#" };
			     bool              ok      = false;
			     for (int n = 0; n < 7; ++n) {
				     if (*v == names[n]) {
					     c.marks = (Live::Marks)n;
					     ok      = true;
				     }
			     }
			     if (!ok) {
				     err = "Unknown value for markers";
				     return false;
			     }
		     }
		     ArtesaLiveOutputUI::init ();
		     if (!Live::instance ().start (*s, c, err)) {
			     return false;
		     }
		     ArtesaLiveOutputUI::save (*s, c);
		     ArtesaLiveOutputUI::Changed (); /* EMIT SIGNAL */
		     live_json (out);
		     return true;
	     });
	add ("liveOutput/stop", "Save live output: stop", "Finish the file.",
	     "{\"type\":\"object\",\"properties\":{},\"additionalProperties\":false}",
	     [] (pt::ptree const&, std::ostringstream& out, string& err) {
		     if (!Live::instance ().active ()) {
			     err = "The live output is not being saved";
			     return false;
		     }
		     ArtesaLiveOutputUI::stop ();
		     live_json (out);
		     return true;
	     });
}

} // namespace ArtesaRemoteGUI
