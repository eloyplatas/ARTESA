/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#include <cmath>
#include <cstdio>
#include <cstring>
#include <sstream>

#include <glibmm/fileutils.h>
#include <glibmm/markup.h>
#include <glibmm/miscutils.h>

#include <ytkmm/filefilter.h>
#include <ytkmm/stock.h>
#include <ytkmm/table.h>

#include "pbd/compose.h"
#include "pbd/error.h"
#include "pbd/stateful_diff_command.h"

#include "ardour/audioregion.h"
#include "ardour/audiosource.h"
#include "ardour/filter.h"
#include "ardour/playlist.h"
#include "ardour/rc_configuration.h"
#include "ardour/session.h"

#include "ai/clap.h"
#include "ai/models.h"

#include "artesa_ai_ui.h"
#include "reference_master_dialog.h"

#include "pbd/i18n.h"

using namespace ARDOUR;
using namespace ArtesaAI;
using std::string;

namespace {

/** Writes precomputed audio as the region's new sources (Ardour's region-filter path). */
class MasterFilter : public ARDOUR::Filter
{
public:
	MasterFilter (ARDOUR::Session& s, Planar const& data) : Filter (s), _data (data) {}

	int run (std::shared_ptr<Region> r, PBD::Progress*)
	{
		std::shared_ptr<AudioRegion> region = std::dynamic_pointer_cast<AudioRegion> (r);
		if (!region || _data.empty ()) {
			return -1;
		}
		SourceList nsrcs;
		if (make_new_sources (region, nsrcs, "", false)) {
			return -1;
		}
		samplecnt_t const len = region->length_samples ();
		samplecnt_t const blk = 65536;
		for (size_t n = 0; n < nsrcs.size (); ++n) {
			std::shared_ptr<AudioSource> asrc = std::dynamic_pointer_cast<AudioSource> (nsrcs[n]);
			if (!asrc) {
				return -1;
			}
			std::vector<float> const& ch = _data[std::min (n, _data.size () - 1)];
			for (samplecnt_t pos = 0; pos < len; pos += blk) {
				samplecnt_t const cnt = std::min (blk, len - pos);
				if ((samplecnt_t)ch.size () < pos + cnt || asrc->write (const_cast<float*> (ch.data ()) + pos, cnt) != cnt) {
					return -1;
				}
			}
		}
		return finish (region, nsrcs);
	}

private:
	Planar const& _data;
};

/** A setting in words: "Low shelf gain  +2.4 dB". */
string
describe (MasteringSetting const& s)
{
	string name = s.name;
	static char const* const tidy[][2] = { { "_gain_db", " gain" }, { "_cutoff_freq", " frequency" }, { "_q_factor", " Q" },
	                                       { "_comp_thresh", " compressor threshold" }, { "_comp_ratio", " compressor ratio" },
	                                       { "_exp_thresh", " expander threshold" }, { "_exp_ratio", " expander ratio" },
	                                       { "_at", " attack" }, { "_rt", " release" }, { "low_shelf", "low band" },
	                                       { "high_shelf", "high band" }, { "mid_band", "mid band" }, { "_db", "" } };
	for (auto const& t : tidy) {
		size_t const at = name.find (t[0]);
		if (at != string::npos && (string (t[0])[0] != '_' || at + strlen (t[0]) == name.size ())) {
			name.replace (at, strlen (t[0]), t[1]);
		}
	}
	if (name == "at") { name = "attack"; }
	if (name == "rt") { name = "release"; }
	for (auto& c : name) {
		if (c == '_') {
			c = ' ';
		}
	}
	char        buf[64];
	string const& n = s.name;
	if (n == "parallel_weight_factor") {
		snprintf (buf, sizeof (buf), "%.0f %% wet", s.value * 100.0);
		name = "mix";
	} else if (n == "width") {
		snprintf (buf, sizeof (buf), "%.0f %%", s.value * 200.0);
	} else if (n.find ("cutoff") != string::npos || n.find ("freq") != string::npos) {
		snprintf (buf, sizeof (buf), "%.0f Hz", s.value);
	} else if (n.find ("q_factor") != string::npos) {
		snprintf (buf, sizeof (buf), "Q %.2f", s.value);
	} else if (n.find ("ratio") != string::npos) {
		snprintf (buf, sizeof (buf), "%.2f:1", s.value);
	} else if (n == "at" || n == "rt" || n.size () > 3 && (n.compare (n.size () - 3, 3, "_at") == 0 || n.compare (n.size () - 3, 3, "_rt") == 0)) {
		snprintf (buf, sizeof (buf), "%.0f ms", s.value);
	} else {
		snprintf (buf, sizeof (buf), "%+.1f dB", s.value);
	}
	return string_compose ("  %1: %2", name, buf);
}

string
json_str (string const& s)
{
	string o = "\"";
	for (char c : s) {
		if (c == '"' || c == '\\') {
			o += '\\';
		}
		o += c;
	}
	return o + "\"";
}

} // namespace

bool
ReferenceMasterDialog::installed ()
{
	return Mastering::installed ();
}

ReferenceMasterDialog::ReferenceMasterDialog (std::shared_ptr<AudioRegion> r, ARDOUR::Session* s, bool visible)
	: ArdourDialog (_("Master to Reference"), false)
	, _region (r)
	, _btn_prepare (_("Prepare..."))
	, _reference (_("Choose the reference track"), Gtk::FILE_CHOOSER_ACTION_OPEN)
	, _target (-14, -30, -6, 0.5, 1)
	, _analysis (30, 0, 600, 5, 30)
	, _job (None)
	, _rate (48000)
	, _ref_rate (48000)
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
		l->set_size_request (500, -1);
	}
	Gtk::FileFilter audio;
	audio.set_name (_("Audio files"));
	for (char const* e : { "*.wav", "*.WAV", "*.aif", "*.aiff", "*.flac", "*.ogg", "*.mp3", "*.MP3", "*.w64", "*.caf" }) {
		audio.add_pattern (e);
	}
	_reference.add_filter (audio);
	string const last = Config->get_ai_master_reference ();
	if (!last.empty () && Glib::file_test (last, Glib::FILE_TEST_EXISTS)) {
		_reference.set_filename (last);
	}
	_reference.signal_selection_changed ().connect (sigc::mem_fun (*this, &ReferenceMasterDialog::update_state));

	_loudness.append_text (_("-14 LUFS, as ITO-Master"));
	_loudness.append_text (_("The reference's loudness"));
	_loudness.append_text (_("Target below"));
	_loudness.append_text (_("Leave the level as the chain makes it"));
	_loudness.set_active (0);
	_loudness.signal_changed ().connect (sigc::mem_fun (*this, &ReferenceMasterDialog::update_state));

	_btn_prepare.signal_clicked ().connect (sigc::mem_fun (*this, &ReferenceMasterDialog::prepare_model));
	ArtesaAIUI::fill_devices (_device_combo);

	_settings.set_editable (false);
	_settings.set_cursor_visible (false);
	_settings_scroll.add (_settings);
	_settings_scroll.set_policy (Gtk::POLICY_NEVER, Gtk::POLICY_AUTOMATIC);
	_settings_scroll.set_size_request (500, 200);
	_settings_scroll.set_no_show_all ();

	Gtk::Table* t = Gtk::manage (new Gtk::Table (9, 3));
	t->set_spacings (6);
	int         row = 0;
	Gtk::Label* l;
#define LABEL(txt)                          \
	l = Gtk::manage (new Gtk::Label (txt)); \
	l->set_alignment (1, 0.5);              \
	t->attach (*l, 0, 1, row, row + 1, Gtk::FILL, Gtk::FILL);
	LABEL (_("Region:"));
	t->attach (_region_label, 1, 3, row, row + 1); ++row;
	LABEL (_("Reference:"));
	t->attach (_reference, 1, 3, row, row + 1, Gtk::FILL, Gtk::SHRINK); ++row;
	LABEL (_("Engine:"));
	t->attach (_engine_label, 1, 3, row, row + 1); ++row;
	LABEL (_("Model:"));
	{
		Gtk::HBox* h = Gtk::manage (new Gtk::HBox (false, 6));
		h->pack_start (_model_label, true, true);
		h->pack_start (_btn_prepare, false, false);
		t->attach (*h, 1, 3, row, row + 1); ++row;
	}
	LABEL (_("Output loudness:"));
	t->attach (_loudness, 1, 3, row, row + 1, Gtk::FILL, Gtk::SHRINK); ++row;
	LABEL (_("Target:"));
	{
		Gtk::SpinButton* sb = Gtk::manage (new Gtk::SpinButton (_target, 1, 1));
		t->attach (*sb, 1, 2, row, row + 1, Gtk::FILL, Gtk::SHRINK);
		l = Gtk::manage (new Gtk::Label (_("LUFS")));
		l->set_alignment (0, 0.5);
		t->attach (*l, 2, 3, row, row + 1, Gtk::FILL, Gtk::SHRINK); ++row;
	}
	LABEL (_("Analyse the loudest:"));
	{
		Gtk::SpinButton* sb = Gtk::manage (new Gtk::SpinButton (_analysis, 1, 0));
		t->attach (*sb, 1, 2, row, row + 1, Gtk::FILL, Gtk::SHRINK);
		l = Gtk::manage (new Gtk::Label (_("s of the region (0: all; more needs more memory)")));
		l->set_alignment (0, 0.5);
		t->attach (*l, 2, 3, row, row + 1, Gtk::FILL, Gtk::SHRINK); ++row;
	}
	LABEL (_("Run on:"));
	t->attach (_device_combo, 1, 3, row, row + 1, Gtk::FILL, Gtk::SHRINK); ++row;
#undef LABEL

	Gtk::Label* hint = Gtk::manage (new Gtk::Label ());
	hint->set_alignment (0, 0.5);
	hint->set_line_wrap (true);
	hint->set_size_request (500, -1);
	hint->set_markup (string_compose ("<small>%1</small>", Glib::Markup::escape_text (
	        _("For a finished mix. The region is replaced by the mastered audio (Edit > Undo restores it; the original files "
	          "stay on disk). ITO-Master's code and weights are CC BY-NC 4.0: non-commercial use only. Loudness targets are "
	          "met only while the peak stays under 0 dBFS: louder than that, the level is lowered instead."))));

	get_vbox ()->set_spacing (8);
	get_vbox ()->set_border_width (8);
	get_vbox ()->pack_start (*t, false, false);
	get_vbox ()->pack_start (*hint, false, false);
	get_vbox ()->pack_start (_progress, false, false);
	get_vbox ()->pack_start (_status, false, false);
	get_vbox ()->pack_start (_settings_scroll, true, true);

	_btn_close  = add_button (Gtk::Stock::CLOSE, Gtk::RESPONSE_CLOSE);
	_btn_master = add_button (_("Master"), Gtk::RESPONSE_OK);
	_btn_prepare.set_no_show_all ();

	if (visible) {
		show_all ();
	} else {
		get_vbox ()->show_all ();
	}
	_progress.hide ();
	update_state ();
}

ReferenceMasterDialog::~ReferenceMasterDialog ()
{
	_runner.cancel ();
}

void
ReferenceMasterDialog::on_response (int r)
{
	if (r == Gtk::RESPONSE_OK) {
		start ();
		return;
	}
	cancel_or_close ();
}

bool
ReferenceMasterDialog::on_delete_event (GdkEventAny*)
{
	cancel_or_close ();
	return true;
}

void
ReferenceMasterDialog::cancel_or_close ()
{
	if (_job != None) {
		_runner.cancel ();
		_status.set_text (_("Cancelling..."));
		return;
	}
	hide ();
}

void
ReferenceMasterDialog::update_state ()
{
	bool const         busy = _job != None;
	RuntimeInfo const  ri   = Runtime::instance ().info ();
	MasteringModelInfo mm;
	bool const         ok   = Mastering::installed (&mm);
	bool const         have_ref = !_reference.get_filename ().empty () || _remote_ref_region || !_remote_ref_path.empty ();

	_engine_label.set_markup (ArtesaAIUI::runtime_markup ());
	if (ok) {
		_model_label.set_markup (string_compose ("<small>%1\n%2</small>", Glib::Markup::escape_text (mm.title),
		                                         Glib::Markup::escape_text (string_compose (_("Prepared. License: %1."), mm.license))));
	} else {
		_model_label.set_markup (string_compose ("<small>%1</small>", Glib::Markup::escape_text (
		        _("ITO-Master is not prepared yet: Prepare downloads its weights from the authors (about 400 MB) and converts "
		          "them (needs python3 and python3-venv). License: CC BY-NC 4.0, non-commercial."))));
	}
	_btn_prepare.set_visible (!ok);
	_btn_prepare.set_sensitive (!busy);
	_reference.set_sensitive (!busy);
	_loudness.set_sensitive (!busy);
	_device_combo.set_sensitive (!busy && ri.loaded);
	_btn_master->set_sensitive (!busy && ok && ri.loaded && have_ref);
	_btn_close->set_label (busy ? _("Cancel") : _("Close"));
}

void
ReferenceMasterDialog::prepare_model ()
{
	if (_job != None) {
		return;
	}
	string err;
	_job = Prepare;
	_progress.show ();
	_status.set_text (_("Preparing ITO-Master: a Python environment of Artesa's own (once, about 1 GB), the weights from "
	                    "the authors, their conversion. This takes a while."));
	if (!ArtesaAIUI::prepare ("master-ito", _runner, sigc::mem_fun (*this, &ReferenceMasterDialog::job_finished), &_progress, err)) {
		_job = None;
		_progress.hide ();
		_status.set_text (err);
	}
	update_state ();
}

void
ReferenceMasterDialog::start ()
{
	if (_job != None || !_session) {
		return;
	}
	if (!ArtesaAIUI::read_region (_region, _input, _rate)) {
		_status.set_text (_("Cannot read the region's audio."));
		return;
	}
	string err;
	if (_remote_ref_region) {
		if (!ArtesaAIUI::read_region (_remote_ref_region, _ref, _ref_rate)) {
			_status.set_text (_("Cannot read the reference region."));
			return;
		}
		_ref_name = _remote_ref_region->name ();
	} else {
		string const path = _remote_ref_path.empty () ? string (_reference.get_filename ()) : _remote_ref_path;
		double       dur  = 0;
		if (path.empty () || !SampleIndex::read_audio (path, 0, 0, _ref, _ref_rate, dur, err)) {
			_status.set_text (string_compose (_("Cannot read the reference: %1"), err));
			return;
		}
		Config->set_ai_master_reference (path);
		_ref_name = Glib::path_get_basename (path);
	}

	MasteringOptions o;
	switch (_loudness.get_active_row_number ()) {
		case 1: o.loudness = MasteringOptions::MatchReference; break;
		case 2: o.loudness = MasteringOptions::Target; break;
		case 3: o.loudness = MasteringOptions::None; break;
		default: o.loudness = MasteringOptions::ModelDefault; break;
	}
	o.target_lufs      = _target.get_value ();
	o.analysis_seconds = _analysis.get_value ();

	Device const dev = ArtesaAIUI::selected_device (_device_combo);
	_job             = Master;
	_progress.show ();
	_settings_scroll.hide ();
	_status.set_text (_("Normalising the input, listening to the reference, predicting the settings..."));
	update_state ();
	_runner.start ([this, dev, o] (ArtesaJob::Progress const& p, string& err) {
		MasteringResult res;
		bool const      ok = Mastering::run (dev, _input, _rate, _ref, _ref_rate, o, p, res, err);
		std::lock_guard<std::mutex> lm (_result_lock);
		_result = std::move (res);
		return ok;
	}, sigc::mem_fun (*this, &ReferenceMasterDialog::job_finished), &_progress);
}

bool
ReferenceMasterDialog::apply (string& report)
{
	MasteringResult res;
	{
		std::lock_guard<std::mutex> lm (_result_lock);
		res = std::move (_result);
	}
	std::shared_ptr<Playlist> pl = _region->playlist ();
	if (!pl) {
		report = _("The region is no longer in a playlist.");
		return false;
	}
	MasterFilter filter (*_session, res.audio);
	if (_region->apply (filter, 0) != 0 || filter.results.empty ()) {
		report = _("Could not write the mastered audio.");
		return false;
	}
	_session->begin_reversible_command (_("master to reference"));
	pl->clear_changes ();
	pl->clear_owned_changes ();
	pl->freeze ();
	std::shared_ptr<Region> nr = filter.results.front ();
	pl->replace_region (_region, nr, nr->position ());
	pl->thaw ();
	std::vector<PBD::Command*> cmds;
	pl->rdiff (cmds);
	_session->add_commands (cmds);
	_session->add_command (new PBD::StatefulDiffCommand (pl));
	_session->commit_reversible_command ();
	if (std::shared_ptr<AudioRegion> ar = std::dynamic_pointer_cast<AudioRegion> (nr)) {
		_region = ar;
	}

	/* the settings, for the dialog and for MCP */
	std::ostringstream text, js;
	string             fx;
	js << "{\"reference\":" << json_str (_ref_name) << ",\"device\":" << json_str (res.device) << ",\"seconds\":" << res.seconds
	   << ",\"inputLufs\":" << (std::isfinite (res.input_lufs) ? std::to_string (res.input_lufs) : string ("null"))
	   << ",\"referenceLufs\":" << (std::isfinite (res.reference_lufs) ? std::to_string (res.reference_lufs) : string ("null"))
	   << ",\"outputLufs\":" << (std::isfinite (res.output_lufs) ? std::to_string (res.output_lufs) : string ("null"))
	   << ",\"settings\":[";
	for (size_t i = 0; i < res.settings.size (); ++i) {
		MasteringSetting const& s = res.settings[i];
		if (s.fx != fx) {
			fx = s.fx;
			text << (i ? "\n" : "") << fx << "\n";
		}
		text << describe (s) << "\n";
		js << (i ? "," : "") << "{\"fx\":" << json_str (s.fx) << ",\"name\":" << json_str (s.name) << ",\"value\":" << s.value
		   << ",\"normalized\":" << s.norm << "}";
	}
	js << "]}";
	_settings_json = js.str ();
	_settings.get_buffer ()->set_text (text.str ());
	_settings_scroll.show ();
	_settings.show ();

	char lufs[160];
	snprintf (lufs, sizeof (lufs), "%.1f / %.1f / %.1f", res.input_lufs, res.reference_lufs, res.output_lufs);
	report = string_compose (_("Mastered like '%1' in %2 s on %3. Loudness (input / reference / output): %4 LUFS. "
	                           "Edit > Undo restores the original."),
	                         _ref_name, (int)std::lround (res.seconds), res.device, lufs);
	if (!res.fallback.empty ()) {
		report += " " + string_compose (_("(GPU not used: %1)"), res.fallback);
	}
	return true;
}

void
ReferenceMasterDialog::job_finished (bool ok, string const& err)
{
	Job const job = _job;
	_job          = None;
	string msg;
	if (job == Master && ok) {
		ok = apply (msg);
	} else if (ok) {
		msg = _("ITO-Master is ready.");
	} else {
		msg = err == "cancelled" ? string (_("Cancelled.")) : string_compose (_("Error: %1"), err);
		PBD::error << string_compose (_("Master to Reference: %1"), err) << endmsg;
	}
	_status.set_text (msg);
	_input.clear ();
	_ref.clear ();
	_progress.hide ();
	update_state ();
	if (_remote_done) {
		RemoteDone d = _remote_done;
		_remote_done = RemoteDone ();
		d (ok, msg);
	}
}

double
ReferenceMasterDialog::remote_progress () const
{
	return const_cast<Gtk::ProgressBar&> (_progress).get_fraction ();
}

bool
ReferenceMasterDialog::remote_master (RemoteOptions const& o, RemoteDone done, string& error)
{
	if (_job != None) {
		error = "busy";
		return false;
	}
	if (!installed ()) {
		error = "ITO-Master is not prepared (use master/prepare_model)";
		return false;
	}
	if (!Runtime::instance ().loaded ()) {
		error = "ONNX Runtime is not available (see stems/models)";
		return false;
	}
	_remote_ref_region.reset ();
	_remote_ref_path.clear ();
	if (o.reference_region) {
		_remote_ref_region = o.reference_region;
	} else if (!o.reference_path.empty ()) {
		if (!Glib::file_test (o.reference_path, Glib::FILE_TEST_IS_REGULAR)) {
			error = "no such file: " + o.reference_path;
			return false;
		}
		_remote_ref_path = o.reference_path;
	} else {
		error = "give referencePath or referenceRegionId";
		return false;
	}
	if (!ArtesaAIUI::select_device (_device_combo, o.device, error)) {
		return false;
	}
	if (o.loudness == "model") { _loudness.set_active (0); }
	else if (o.loudness == "reference") { _loudness.set_active (1); }
	else if (o.loudness == "target") { _loudness.set_active (2); }
	else if (o.loudness == "none") { _loudness.set_active (3); }
	else if (!o.loudness.empty ()) {
		error = "loudness must be model, reference, target or none";
		return false;
	}
	if (o.target_lufs) { _target.set_value (*o.target_lufs); }
	if (o.analysis_seconds) { _analysis.set_value (*o.analysis_seconds); }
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
ReferenceMasterDialog::remote_prepare (RemoteDone done, string& error)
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
