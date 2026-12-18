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

#include <glibmm/markup.h>

#include <ytkmm/stock.h>
#include <ytkmm/table.h>

#include "pbd/compose.h"
#include "pbd/error.h"
#include "pbd/basename.h"
#include "pbd/file_utils.h"
#include "pbd/property_list.h"
#include "pbd/memento_command.h"
#include "pbd/stateful_diff_command.h"

#include "evoral/Note.h"

#include "temporal/tempo.h"

#include "ardour/audioregion.h"
#include "ardour/automation_control.h"
#include "ardour/automation_list.h"
#include "ardour/midi_model.h"
#include "ardour/midi_region.h"
#include "ardour/midi_source.h"
#include "ardour/midi_track.h"
#include "ardour/playlist.h"
#include "ardour/profile.h"
#include "ardour/rc_configuration.h"
#include "ardour/region_factory.h"
#include "ardour/session.h"

#include "ai/models.h"

#include "artesa_ai_ui.h"
#include "pitch_to_midi_dialog.h"

#include "pbd/i18n.h"

using namespace ARDOUR;
using namespace ArtesaAI;
using std::string;
using Temporal::timecnt_t;
using Temporal::timepos_t;

PitchOptions PitchToMidiDialog::_last;

bool
PitchToMidiDialog::installed ()
{
	return PitchEstimator::installed ();
}

PitchToMidiDialog::PitchToMidiDialog (std::shared_ptr<AudioRegion> r, ARDOUR::Session* s, bool visible)
	: ArdourDialog (_("Audio to MIDI (Pitch)"), false)
	, _region (r)
	, _btn_prepare (_("Prepare..."))
	, _confidence (_last.confidence * 100, 5, 95, 1, 10)
	, _min_note (_last.min_note_ms, 10, 1000, 5, 50)
	, _split (_last.split_cents, 20, 300, 5, 25)
	, _gate (_last.gate_db, -90, -10, 1, 6)
	, _onset (_last.onset_db, 0, 24, 0.5, 3)
	, _low (_last.f0_low, 0, 2000, 1, 10)
	, _high (_last.f0_high, 0, 2000, 1, 10)
	, _bends (_("Pitch bend (glides, vibrato; range 2 semitones)"))
	, _job (None)
	, _rate (48000)
{
	set_session (s);
	set_skip_taskbar_hint (true);
	set_resizable (false);

	_region_label.set_alignment (0, 0.5);
	_region_label.set_markup (string_compose (_("<b>%1</b>  (%2 channel(s), %3 s)"), Glib::Markup::escape_text (r->name ()),
	                                          r->n_channels (), (int)(r->length ().samples () / (double)s->sample_rate ())));
	for (Gtk::Label* l : { &_engine_label, &_model_label, &_status }) {
		l->set_alignment (0, 0.5);
		l->set_line_wrap (true);
		l->set_size_request (480, -1);
	}
	_bends.set_active (_last.bends);
	_btn_prepare.signal_clicked ().connect (sigc::mem_fun (*this, &PitchToMidiDialog::prepare_model));
	ArtesaAIUI::fill_devices (_device_combo);

	Gtk::Table* t = Gtk::manage (new Gtk::Table (12, 3));
	t->set_spacings (6);
	int         row = 0;
	Gtk::Label* l;
#define LABEL(txt)                                   \
	l = Gtk::manage (new Gtk::Label (txt));          \
	l->set_alignment (1, 0.5);                       \
	t->attach (*l, 0, 1, row, row + 1, Gtk::FILL, Gtk::FILL);
#define SPIN(adj, digits, unit)                                                      \
	{                                                                                \
		Gtk::SpinButton* sb = Gtk::manage (new Gtk::SpinButton (adj, 1, digits));     \
		t->attach (*sb, 1, 2, row, row + 1, Gtk::FILL, Gtk::SHRINK);                  \
		Gtk::Label* u = Gtk::manage (new Gtk::Label (unit));                         \
		u->set_alignment (0, 0.5);                                                    \
		t->attach (*u, 2, 3, row, row + 1, Gtk::FILL, Gtk::SHRINK);                   \
		++row;                                                                        \
	}
	LABEL (_("Region:"));
	t->attach (_region_label, 1, 3, row, row + 1); ++row;
	LABEL (_("Engine:"));
	t->attach (_engine_label, 1, 3, row, row + 1); ++row;
	LABEL (_("Model:"));
	{
		Gtk::HBox* h = Gtk::manage (new Gtk::HBox (false, 6));
		h->pack_start (_model_label, true, true);
		h->pack_start (_btn_prepare, false, false);
		t->attach (*h, 1, 3, row, row + 1); ++row;
	}
	LABEL (_("Run on:"));
	t->attach (_device_combo, 1, 3, row, row + 1, Gtk::FILL, Gtk::SHRINK); ++row;
	LABEL (_("Pitch confidence:"));
	SPIN (_confidence, 0, _("% (lower: more notes, more mistakes)"));
	LABEL (_("Shortest note:"));
	SPIN (_min_note, 0, _("ms"));
	LABEL (_("New note after a move of:"));
	SPIN (_split, 0, _("cents"));
	LABEL (_("Ignore below the loudest by:"));
	SPIN (_gate, 0, _("dB"));
	LABEL (_("Re-attack on a rise of:"));
	SPIN (_onset, 1, _("dB (0: off)"));
	LABEL (_("Lowest pitch:"));
	SPIN (_low, 0, _("Hz (0: any)"));
	LABEL (_("Highest pitch:"));
	SPIN (_high, 0, _("Hz (0: any)"));
	t->attach (_bends, 1, 3, row, row + 1, Gtk::FILL, Gtk::SHRINK); ++row;
#undef SPIN
#undef LABEL

	Gtk::Label* hint = Gtk::manage (new Gtk::Label ());
	hint->set_alignment (0, 0.5);
	hint->set_line_wrap (true);
	hint->set_size_request (480, -1);
	hint->set_markup (string_compose ("<small>%1</small>", Glib::Markup::escape_text (
	        _("For one voice or instrument at a time (vocals, bass, a lead line). For a full mix, separate the stems first "
	          "(Region > Separate Stems) and convert the stem. The notes go to a new MIDI track."))));

	get_vbox ()->set_spacing (8);
	get_vbox ()->set_border_width (8);
	get_vbox ()->pack_start (*t, false, false);
	get_vbox ()->pack_start (*hint, false, false);
	get_vbox ()->pack_start (_progress, false, false);
	get_vbox ()->pack_start (_status, false, false);

	_btn_close   = add_button (Gtk::Stock::CLOSE, Gtk::RESPONSE_CLOSE);
	_btn_convert = add_button (_("Convert"), Gtk::RESPONSE_OK);
	_btn_prepare.set_no_show_all ();

	if (visible) {
		show_all ();
	} else {
		get_vbox ()->show_all ();
	}
	_progress.hide ();
	update_state ();
}

PitchToMidiDialog::~PitchToMidiDialog ()
{
	_runner.cancel ();
}

void
PitchToMidiDialog::on_response (int r)
{
	if (r == Gtk::RESPONSE_OK) {
		start ();
		return;
	}
	cancel_or_close ();
}

bool
PitchToMidiDialog::on_delete_event (GdkEventAny*)
{
	cancel_or_close ();
	return true;
}

void
PitchToMidiDialog::cancel_or_close ()
{
	if (_job != None) {
		_runner.cancel ();
		_status.set_text (_("Cancelling..."));
		return;
	}
	hide ();
}

void
PitchToMidiDialog::update_state ()
{
	bool const        busy = _job != None;
	RuntimeInfo const ri   = Runtime::instance ().info ();
	PitchModelInfo    pm;
	string            err;
	bool const        ok = PitchEstimator::installed (&pm, &err);

	_engine_label.set_markup (ArtesaAIUI::runtime_markup ());
	if (ok) {
		_model_label.set_markup (string_compose ("<small>%1\n%2</small>", Glib::Markup::escape_text (pm.title),
		                                         Glib::Markup::escape_text (string_compose (_("Prepared. License: %1."), pm.license))));
	} else {
		_model_label.set_markup (string_compose ("<small>%1</small>", Glib::Markup::escape_text (
		        _("FCPE (Fast Context-based Pitch Estimation) is not prepared yet: Prepare installs it from its pip package "
		          "(about 50 MB, MIT license) and converts it (needs python3 and python3-venv)."))));
	}
	_btn_prepare.set_visible (!ok);
	_btn_prepare.set_sensitive (!busy);
	_device_combo.set_sensitive (!busy && ri.loaded);
	_btn_convert->set_sensitive (!busy && ok && ri.loaded);
	_btn_close->set_label (busy ? _("Cancel") : _("Close"));
}

void
PitchToMidiDialog::prepare_model ()
{
	if (_job != None) {
		return;
	}
	string err;
	_job = Prepare;
	_progress.show ();
	_status.set_text (_("Preparing FCPE: a Python environment of Artesa's own (once, about 1 GB), the model, its conversion."));
	if (!ArtesaAIUI::prepare ("pitch-fcpe", _runner, sigc::mem_fun (*this, &PitchToMidiDialog::job_finished), &_progress, err)) {
		_job = None;
		_progress.hide ();
		_status.set_text (err);
	}
	update_state ();
}

PitchOptions
PitchToMidiDialog::options () const
{
	PitchOptions o;
	o.confidence  = const_cast<Gtk::Adjustment&> (_confidence).get_value () / 100.0;
	o.min_note_ms = const_cast<Gtk::Adjustment&> (_min_note).get_value ();
	o.split_cents = const_cast<Gtk::Adjustment&> (_split).get_value ();
	o.gate_db     = const_cast<Gtk::Adjustment&> (_gate).get_value ();
	o.onset_db    = const_cast<Gtk::Adjustment&> (_onset).get_value ();
	o.f0_low      = const_cast<Gtk::Adjustment&> (_low).get_value ();
	o.f0_high     = const_cast<Gtk::Adjustment&> (_high).get_value ();
	o.bends       = const_cast<Gtk::CheckButton&> (_bends).get_active ();
	return o;
}

void
PitchToMidiDialog::start ()
{
	if (_job != None || !_session) {
		return;
	}
	if (!ArtesaAIUI::read_region (_region, _input, _rate)) {
		_status.set_text (_("Cannot read the region's audio."));
		return;
	}
	_last            = options ();
	Device const dev = ArtesaAIUI::selected_device (_device_combo);
	_job             = Convert;
	_progress.show ();
	_status.set_text (_("Finding the pitch..."));
	update_state ();
	_runner.start ([this, dev] (ArtesaJob::Progress const& p, string& err) {
		PitchTrack tr;
		string     used;
		bool const ok = PitchEstimator::track (dev, _input, _rate, p, tr, used, err);
		std::lock_guard<std::mutex> lm (_result_lock);
		_track       = std::move (tr);
		_device_used = used;
		return ok;
	}, sigc::mem_fun (*this, &PitchToMidiDialog::job_finished), &_progress);
}

void
PitchToMidiDialog::job_finished (bool ok, string const& err)
{
	Job const job = _job;
	_job          = None;
	string msg;
	if (job == Convert && ok) {
		ok = make_midi (msg);
		if (!ok) {
			PBD::error << string_compose (_("Audio to MIDI: %1"), msg) << endmsg;
		}
	} else if (ok) {
		msg = _("FCPE is ready.");
	} else {
		msg = err == "cancelled" ? string (_("Cancelled.")) : string_compose (_("Error: %1"), err);
		PBD::error << string_compose (_("Audio to MIDI: %1"), err) << endmsg;
	}
	_status.set_text (msg);
	_input.clear ();
	_progress.hide ();
	update_state ();
	if (_remote_done) {
		RemoteDone d = _remote_done;
		_remote_done = RemoteDone ();
		d (ok, msg);
	}
}

bool
PitchToMidiDialog::make_midi (string& report)
{
	PitchTrack tr;
	{
		std::lock_guard<std::mutex> lm (_result_lock);
		tr = _track;
	}
	std::vector<PitchNote> const notes = PitchEstimator::notes (tr, _last);
	if (notes.empty ()) {
		report = _("No notes found: lower the pitch confidence or the level gate, or check that the region holds one "
		           "voice or instrument.");
		return true;
	}

	/* a new MIDI track under the region's own track */
	PresentationInfo::order_t order = PresentationInfo::max_order;
	for (auto const& rt : *_session->get_routes ()) {
		std::shared_ptr<Track> t = std::dynamic_pointer_cast<Track> (rt);
		if (t && t->playlist () == _region->playlist ()) {
			order = rt->presentation_info ().order () + 1;
		}
	}
	ChanCount const one (DataType::MIDI, 1);
	std::list<std::shared_ptr<MidiTrack> > tracks = _session->new_midi_track (
	        one, one, Config->get_strict_io () || Profile->get_mixbus (), std::shared_ptr<PluginInfo> (), (Plugin::PresetRecord*)0,
	        std::shared_ptr<RouteGroup> (), 1, _region->name () + " MIDI", order, Normal, true);
	if (tracks.empty ()) {
		report = _("Could not create a MIDI track.");
		return false;
	}
	std::shared_ptr<MidiTrack> mt = tracks.front ();
	std::shared_ptr<Playlist>  pl = mt->playlist ();
	std::shared_ptr<Source>    src = _session->create_midi_source_by_stealing_name (mt);
	if (!pl || !src) {
		report = _("Could not create a MIDI source.");
		return false;
	}

	timepos_t const pos = _region->position ();
	timecnt_t const len (_region->length ().beats (), pos);

	std::shared_ptr<Region> region;
	{
		PBD::PropertyList plist;
		plist.add (Properties::start, timecnt_t (Temporal::BeatTime));
		plist.add (Properties::length, len);
		plist.add (Properties::automatic, true);
		plist.add (Properties::whole_file, true);
		plist.add (Properties::name, PBD::basename_nosuffix (src->name ()));
		region = RegionFactory::create (src, plist);
	}
	{
		PBD::PropertyList plist;
		plist.add (Properties::name, region->name ());
		region = RegionFactory::create (region, plist);
	}
	std::shared_ptr<MidiRegion> mr = std::dynamic_pointer_cast<MidiRegion> (region);
	if (!mr || !mr->midi_source (0) || !mr->midi_source (0)->model ()) {
		report = _("Could not create a MIDI region.");
		return false;
	}

	_session->begin_reversible_command (_("audio to MIDI"));
	region->set_position (pos);
	pl->clear_changes ();
	pl->add_region (region, pos, 1.0, false);
	_session->add_command (new PBD::StatefulDiffCommand (pl));

	/* notes, in beats from the region's start (the tempo map at their own time) */
	Temporal::TempoMap::SharedPtr tmap  = Temporal::TempoMap::use ();
	samplepos_t const             start = pos.samples ();
	Temporal::Beats const         b0    = tmap->quarters_at (pos);
	samplecnt_t const             sr    = _session->sample_rate ();
	auto beats_at = [&] (double seconds) {
		samplepos_t const s = start + (samplepos_t)llround (seconds * sr);
		return tmap->quarters_at (timepos_t (s)) - b0;
	};

	std::shared_ptr<MidiModel>    model = mr->midi_source (0)->model ();
	MidiModel::NoteDiffCommand*   cmd   = model->new_note_diff_command (_("audio to MIDI"));
	for (auto const& n : notes) {
		Temporal::Beats const a = beats_at (n.start);
		Temporal::Beats const e = beats_at (n.end);
		if (e <= a) {
			continue;
		}
		cmd->add (std::shared_ptr<Evoral::Note<Temporal::Beats> > (
		        new Evoral::Note<Temporal::Beats> (0, a, e - a, (uint8_t)n.note, (uint8_t)n.velocity)));
	}
	model->apply_diff_command_as_subcommand (*_session, cmd);

	size_t bend_points = 0;
	if (_last.bends) {
		std::shared_ptr<AutomationControl> ac =
		        std::dynamic_pointer_cast<AutomationControl> (model->control (Evoral::Parameter (MidiPitchBenderAutomation, 0, 0), true));
		if (ac && ac->alist ()) {
			std::shared_ptr<AutomationList> al = ac->alist ();
			XMLNode&                         before = al->get_state ();
			al->freeze ();
			for (auto const& n : notes) {
				for (auto const& b : n.bend) {
					double const v = std::max (0.0, std::min (16383.0, 8192.0 + b.second / 2.0 * 8192.0));
					al->add (timepos_t (beats_at (b.first)), v, false, false);
					++bend_points;
				}
				/* back to centre at the note's end */
				al->add (timepos_t (beats_at (n.end)), 8192.0, false, false);
			}
			al->thaw ();
			_session->add_command (new MementoCommand<AutomationList> (*al.get (), &before, &al->get_state ()));
		}
	}
	_session->commit_reversible_command ();

	int lo = 127, hi = 0;
	for (auto const& n : notes) {
		lo = std::min (lo, n.note);
		hi = std::max (hi, n.note);
	}
	report = string_compose (_("%1 notes (MIDI %2 to %3) on the new track '%4' (computed on %5)."), notes.size (), lo, hi,
	                         mt->name (), _device_used);
	if (bend_points) {
		report += " " + string_compose (_("%1 pitch bend points."), bend_points);
	}
	return true;
}

double
PitchToMidiDialog::remote_progress () const
{
	return const_cast<Gtk::ProgressBar&> (_progress).get_fraction ();
}

bool
PitchToMidiDialog::remote_convert (RemoteOptions const& o, RemoteDone done, string& error)
{
	if (_job != None) {
		error = "busy";
		return false;
	}
	if (!installed ()) {
		error = "the FCPE pitch model is not prepared (use pitch/prepare_model)";
		return false;
	}
	if (!Runtime::instance ().loaded ()) {
		error = "ONNX Runtime is not available (see stems/models)";
		return false;
	}
	if (!ArtesaAIUI::select_device (_device_combo, o.device, error)) {
		return false;
	}
	if (o.confidence) { _confidence.set_value (*o.confidence * 100.0); }
	if (o.min_note_ms) { _min_note.set_value (*o.min_note_ms); }
	if (o.split_cents) { _split.set_value (*o.split_cents); }
	if (o.gate_db) { _gate.set_value (*o.gate_db); }
	if (o.onset_db) { _onset.set_value (*o.onset_db); }
	if (o.low_hz) { _low.set_value (*o.low_hz); }
	if (o.high_hz) { _high.set_value (*o.high_hz); }
	if (o.bends >= 0) { _bends.set_active (o.bends > 0); }
	_remote_done = done;
	start ();
	if (_job == None) {
		_remote_done = RemoteDone ();
		error        = _status.get_text ();
		return false;
	}
	return true;
}

bool
PitchToMidiDialog::remote_prepare (RemoteDone done, string& error)
{
	if (_job != None) {
		error = "busy";
		return false;
	}
	if (installed ()) {
		error = "already prepared";
		return false;
	}
	_remote_done = done;
	prepare_model ();
	if (_job == None) {
		_remote_done = RemoteDone ();
		error        = _status.get_text ();
		return false;
	}
	return true;
}
