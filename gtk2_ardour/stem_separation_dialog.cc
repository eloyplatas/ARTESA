/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#include <algorithm>
#include <cstdio>
#include <set>

#include <sndfile.h>

#include <glib/gstdio.h>
#include <glibmm/fileutils.h>
#include <glibmm/main.h>
#include <glibmm/miscutils.h>

#include <ytkmm/stock.h>
#include <ytkmm/table.h>

#include "pbd/compose.h"
#include "pbd/error.h"
#include "pbd/file_utils.h"

#include "ardour/audioregion.h"
#include "ardour/rc_configuration.h"
#include "ardour/route_group.h"
#include "ardour/session.h"
#include "ardour/playlist.h"
#include "ardour/track.h"
#include "ardour/triggerbox.h"

#include "ai/clap.h"
#include "ai/mastering.h"
#include "ai/models.h"
#include "ai/pitch.h"
#include "ai/restorer.h"
#include "ai/runtime.h"

#include "artesa_prepare.h"
#include "editing.h"
#include "public_editor.h"
#include "stem_separation_dialog.h"

#include "pbd/i18n.h"

using namespace ARDOUR;
using namespace ArtesaAI;
using std::string;

static string
human_size (uint64_t b)
{
	char buf[32];
	snprintf (buf, sizeof (buf), "%.0f MB", b / 1e6);
	return buf;
}

static string
stem_title (string const& s)
{
	if (s == "drums") return _("Drums");
	if (s == "bass") return _("Bass");
	if (s == "other") return _("Other");
	if (s == "vocals") return _("Vocals");
	if (s == "guitar") return _("Guitar");
	if (s == "piano") return _("Piano");
	if (s == "instrumental") return _("Instrumental");
	if (s == "kick") return _("Kick");
	if (s == "snare") return _("Snare");
	if (s == "toms") return _("Toms");
	if (s == "hh") return _("Hi-hat");
	if (s == "ride") return _("Ride");
	if (s == "crash") return _("Crash");
	return s;
}

bool
StemSeparationDialog::ensure_runtime ()
{
	Models::set_dir (Config->get_ai_models_dir ());
	return Runtime::instance ().load (Config->get_ai_onnxruntime ());
}

StemSeparationDialog::StemSeparationDialog (std::shared_ptr<AudioRegion> r, ARDOUR::Session* s, bool visible)
	: ArdourDialog (_("Separate Stems"), false)
	, _region (r)
	, _btn_runtime_cpu (_("Download ONNX Runtime (CPU)"))
	, _btn_runtime_gpu (_("Download ONNX Runtime (NVIDIA GPU)"))
	, _btn_model_download (_("Download model"))
	, _mute_original (_("Mute the original region"))
	, _job (None)
	, _rate (48000)
{
	set_session (s);
	set_skip_taskbar_hint (true);
	set_resizable (false);

	_region_label.set_alignment (0, 0.5);
	_region_label.set_markup (string_compose (_("<b>%1</b>  (%2 channel(s), %3 s)"),
	                                          Glib::Markup::escape_text (r->name ()), r->n_channels (),
	                                          (int)(r->length ().samples () / (double)s->sample_rate ())));

	_runtime_label.set_alignment (0, 0.5);
	_runtime_label.set_line_wrap (true);
	_runtime_label.set_size_request (520, -1);
	_runtime_buttons.set_spacing (6);
	_runtime_buttons.pack_start (_btn_runtime_cpu, false, false);
	_runtime_buttons.pack_start (_btn_runtime_gpu, false, false);
	_btn_runtime_cpu.signal_clicked ().connect (sigc::bind (sigc::mem_fun (*this, &StemSeparationDialog::download_runtime), false));
	_btn_runtime_gpu.signal_clicked ().connect (sigc::bind (sigc::mem_fun (*this, &StemSeparationDialog::download_runtime), true));

	for (auto const& m : Models::catalog ()) {
		_model_combo.append_text (m.title);
	}
	ModelInfo const* cfg = Models::find (Config->get_stems_model ());
	_model_combo.set_active (cfg ? (int)(cfg - &Models::catalog ()[0]) : 0);
	_model_combo.signal_changed ().connect (sigc::mem_fun (*this, &StemSeparationDialog::model_changed));

	_model_label.set_alignment (0, 0.5);
	_model_label.set_line_wrap (true);
	_model_label.set_size_request (520, -1);
	_btn_model_download.signal_clicked ().connect (sigc::mem_fun (*this, &StemSeparationDialog::download_model));

	_stems_box.set_spacing (8);

	_mute_original.set_active (Config->get_stems_mute_original ());

	_status.set_alignment (0, 0.5);
	_status.set_line_wrap (true);
	_status.set_size_request (520, -1);

	Gtk::Table* t = Gtk::manage (new Gtk::Table (7, 2));
	t->set_spacings (6);
	int row = 0;
	Gtk::Label* l;
#define LABEL(txt) l = Gtk::manage (new Gtk::Label (txt)); l->set_alignment (1, 0.5); t->attach (*l, 0, 1, row, row + 1, Gtk::FILL, Gtk::FILL);
	LABEL (_("Region:"));
	t->attach (_region_label, 1, 2, row, row + 1); ++row;
	LABEL (_("Engine:"));
	t->attach (_runtime_label, 1, 2, row, row + 1); ++row;
	t->attach (_runtime_buttons, 1, 2, row, row + 1, Gtk::FILL, Gtk::SHRINK); ++row;
	LABEL (_("Model:"));
	t->attach (_model_combo, 1, 2, row, row + 1, Gtk::FILL, Gtk::SHRINK); ++row;
	{
		Gtk::HBox* h = Gtk::manage (new Gtk::HBox (false, 6));
		h->pack_start (_model_label, true, true);
		h->pack_start (_btn_model_download, false, false);
		t->attach (*h, 1, 2, row, row + 1); ++row;
	}
	LABEL (_("Stems:"));
	t->attach (_stems_box, 1, 2, row, row + 1, Gtk::FILL, Gtk::SHRINK); ++row;
	LABEL (_("Run on:"));
	t->attach (_device_combo, 1, 2, row, row + 1, Gtk::FILL, Gtk::SHRINK); ++row;
	t->attach (_mute_original, 1, 2, row, row + 1, Gtk::FILL, Gtk::SHRINK); ++row;
#undef LABEL

	get_vbox ()->set_spacing (8);
	get_vbox ()->set_border_width (8);
	get_vbox ()->pack_start (*t, false, false);
	get_vbox ()->pack_start (_progress, false, false);
	get_vbox ()->pack_start (_status, false, false);

	_btn_close    = add_button (Gtk::Stock::CLOSE, Gtk::RESPONSE_CLOSE);
	_btn_separate = add_button (_("Separate"), Gtk::RESPONSE_OK);
	/* handled in on_response (): ArdourDialog's default would hide the dialog
	 * and run the GUI loop, which deletes it while the response is emitted */
	_btn_model_download.set_no_show_all ();
	_runtime_buttons.set_no_show_all ();

	ensure_runtime ();

	/* devices: Auto + what the loaded runtime offers */
	_device_combo.append_text (_("Auto (GPU if available)"));
	RuntimeInfo const ri = Runtime::instance ().info ();
	for (Device d : ri.devices) {
		_device_combo.append_text (device_name (d));
	}
	_device_combo.set_active (0);
	Device const pref = device_from_name (Config->get_ai_device ());
	for (size_t i = 0; i < ri.devices.size (); ++i) {
		if (ri.devices[i] == pref) {
			_device_combo.set_active ((int)i + 1);
		}
	}

	rebuild_stems ();
	if (visible) {
		show_all ();
	} else {
		get_vbox ()->show_all (); /* remote control: never shown */
	}
	_runtime_buttons.set_visible (!Runtime::instance ().loaded ());
	if (!Runtime::instance ().loaded ()) {
		_btn_runtime_cpu.show ();
		_btn_runtime_gpu.show ();
	}
	_progress.hide ();
	update_state ();
}

void
StemSeparationDialog::on_response (int r)
{
	if (r == Gtk::RESPONSE_OK) {
		start_separation ();
		return;
	}
	cancel_or_close ();
}

bool
StemSeparationDialog::on_delete_event (GdkEventAny*)
{
	cancel_or_close ();
	return true;
}

StemSeparationDialog::~StemSeparationDialog ()
{
	_runner.cancel ();
}

ModelInfo const*
StemSeparationDialog::model () const
{
	int const i = _model_combo.get_active_row_number ();
	if (i < 0 || i >= (int)Models::catalog ().size ()) {
		return 0;
	}
	return &Models::catalog ()[i];
}

void
StemSeparationDialog::model_changed ()
{
	if (ModelInfo const* m = model ()) {
		Config->set_stems_model (m->id);
	}
	rebuild_stems ();
	update_state ();
}

void
StemSeparationDialog::rebuild_stems ()
{
	for (auto b : _stem_buttons) {
		_stems_box.remove (*b);
		delete b;
	}
	_stem_buttons.clear ();
	ModelInfo const* m = model ();
	if (!m) {
		return;
	}
	for (auto const& s : m->sources) {
		Gtk::CheckButton* b = new Gtk::CheckButton (stem_title (s));
		b->set_active (true);
		b->set_name (s);
		_stems_box.pack_start (*b, false, false);
		_stem_buttons.push_back (b);
		b->show ();
	}
}

void
StemSeparationDialog::update_state ()
{
	bool const       busy = _job != None;
	RuntimeInfo const ri  = Runtime::instance ().info ();
	ModelInfo const* m    = model ();

	if (ri.loaded) {
		string devs;
		for (Device d : ri.devices) {
			devs += (devs.empty () ? "" : ", ") + device_name (d);
		}
		_runtime_label.set_markup (string_compose (_("ONNX Runtime %1 - can run on: <b>%2</b>"), ri.version, devs));
	} else {
		_runtime_label.set_markup (string_compose (
		    _("<b>ONNX Runtime was not found.</b> Download it here, or install it (e.g. <tt>sudo apt install libonnxruntime1.21</tt>, "
		      "or <tt>pip install onnxruntime-gpu</tt> for NVIDIA) and reopen this window.\n<small>%1</small>"),
		    Glib::Markup::escape_text (ri.error)));
	}
	_runtime_buttons.set_sensitive (!busy);

	bool const installed = m && Models::installed (*m);
	bool const prepared  = m && m->kind == ModelInfo::StemsPrepared;
	/* models run by PyTorch need no ONNX Runtime */
	bool needs_ort = true;
	if (m) {
		string state;
		if (prepared && installed) {
			RestoreModelInfo info;
			RestoreModels::installed (m->id, &info);
			needs_ort = info.kind != "python";
			state = info.random_weights
			            ? string_compose ("<span foreground=\"#e05050\">%1</span>", _("Test export (random weights): not for real use."))
			            : string (Glib::Markup::escape_text (string_compose (_("Prepared. License: %1."), m->license)));
		} else if (prepared) {
			state = Glib::Markup::escape_text (string_compose (_("Not prepared yet: Prepare downloads %1 once and converts it "
			                                                     "(needs python3 and python3-venv). License: %2."),
			                                                   m->download, m->license));
		} else {
			state = Glib::Markup::escape_text (installed ? string (_("Installed."))
			                                             : string_compose (_("Not downloaded yet (%1)."), human_size (m->total_size ())));
		}
		_model_label.set_markup (string_compose ("<small>%1\n%2</small>", Glib::Markup::escape_text (m->description), state));
		_btn_model_download.set_label (prepared ? _("Prepare...") : _("Download model"));
	}
	_btn_model_download.set_visible (m && !installed);
	_btn_model_download.set_sensitive (!busy);

	_model_combo.set_sensitive (!busy);
	_stems_box.set_sensitive (!busy);
	_device_combo.set_sensitive (!busy && ri.loaded && needs_ort);
	_mute_original.set_sensitive (!busy);
	_btn_separate->set_sensitive (!busy && (ri.loaded || !needs_ort) && installed);
	_btn_close->set_label (busy ? _("Cancel") : _("Close"));
}

void
StemSeparationDialog::cancel_or_close ()
{
	if (_job != None) {
		_runner.cancel ();
		_status.set_text (_("Cancelling..."));
		return;
	}
	hide ();
}

void
StemSeparationDialog::download_runtime (bool gpu)
{
	if (_job != None) {
		return;
	}
	_job = DownloadRuntime;
	_status.set_text (string_compose (_("Downloading %1"), Runtime::official_url (gpu)));
	_progress.show ();
	update_state ();
	_runner.start ([gpu] (ArtesaJob::Progress const& p, string& err) { return Runtime::download_official (gpu, p, err); },
	               sigc::mem_fun (*this, &StemSeparationDialog::job_finished), &_progress);
}

void
StemSeparationDialog::download_model ()
{
	ModelInfo const* m = model ();
	if (!m || _job != None) {
		return;
	}
	if (m->kind == ModelInfo::StemsPrepared) {
		string python, script, err;
		if (!ArtesaPrepare::find (python, script, err)) {
			_status.set_text (err);
			return;
		}
		string const id      = m->id;
		string const out_dir = Models::dir ();
		_job = PrepareModel;
		_status.set_text (string_compose (_("Preparing %1: a Python environment of Artesa's own (once, about 1 GB), the "
		                                    "original weights (%2), and their conversion. This takes a while."),
		                                  m->title, m->download));
		_progress.show ();
		update_state ();
		_runner.start ([this, python, script, id, out_dir] (ArtesaJob::Progress const& p, string& err) {
			return ArtesaPrepare::run (python, script, id, out_dir, _runner, p, err);
		}, sigc::mem_fun (*this, &StemSeparationDialog::job_finished), &_progress);
		return;
	}
	_job = DownloadModel;
	_status.set_text (string_compose (_("Downloading %1 to %2"), m->title, Models::dir ()));
	_progress.show ();
	update_state ();
	ModelInfo const mi = *m;
	_runner.start ([mi] (ArtesaJob::Progress const& p, string& err) { return Models::download (mi, p, err); },
	               sigc::mem_fun (*this, &StemSeparationDialog::job_finished), &_progress);
}

void
StemSeparationDialog::start_separation ()
{
	ModelInfo const* m = model ();
	if (!m || _job != None || !_session) {
		return;
	}

	_wanted.clear ();
	for (auto b : _stem_buttons) {
		if (b->get_active ()) {
			_wanted.push_back (b->get_name ());
		}
	}
	if (_wanted.empty ()) {
		_status.set_text (_("Choose at least one stem."));
		return;
	}

	Device dev = Device::Auto;
	int const di = _device_combo.get_active_row_number ();
	RuntimeInfo const ri = Runtime::instance ().info ();
	if (di > 0 && di - 1 < (int)ri.devices.size ()) {
		dev = ri.devices[di - 1];
	}
	Config->set_ai_device (device_name (dev));
	Config->set_stems_mute_original (_mute_original.get_active ());

	/* read the region (raw: no gain, no fades) on the GUI thread */
	samplecnt_t const len = _region->length ().samples ();
	uint32_t const    nch = std::min<uint32_t> (2, _region->n_channels ());
	_input.assign (nch, std::vector<float> ((size_t)len, 0.f));
	for (uint32_t c = 0; c < nch; ++c) {
		_region->read (_input[c].data (), 0, len, (int)c);
	}
	_rate = _session->sample_rate ();

	_job = Separate;
	_progress.show ();
	_status.set_text (_("Separating... (this can take a few minutes on the CPU)"));
	update_state ();

	ModelInfo const mi = *m;
	_runner.start ([this, mi, dev] (ArtesaJob::Progress const& p, string& err) {
		SeparationResult res;
		bool ok = StemSeparator::separate (mi, dev, _input, _rate, _wanted, p, res, err);
		std::lock_guard<std::mutex> lm (_result_lock);
		_result = std::move (res);
		return ok;
	}, sigc::mem_fun (*this, &StemSeparationDialog::job_finished), &_progress);
}

void
StemSeparationDialog::job_finished (bool ok, string const& err)
{
	Job const job = _job;

	if (job == Separate && ok) {
		import_stems ();
	} else if (ok) {
		_status.set_text (job == DownloadRuntime ? _("ONNX Runtime downloaded. Restart Artesa to use it.")
		                  : job == PrepareModel  ? _("The model is ready.")
		                                         : _("Model downloaded."));
	} else {
		_status.set_text (err == "cancelled" ? string (_("Cancelled.")) : string_compose (_("Error: %1"), err));
		PBD::error << string_compose (_("Separate stems: %1"), err) << endmsg;
	}

	_input.clear ();
	_job = None;
	_progress.hide ();
	update_state ();
	if (_remote_done) {
		RemoteDone d = _remote_done;
		_remote_done = RemoteDone ();
		d (ok, ok ? string (_status.get_text ()) : err);
	}
}

double
StemSeparationDialog::remote_progress () const
{
	return const_cast<Gtk::ProgressBar&> (_progress).get_fraction ();
}

static int
catalog_index (string const& id)
{
	std::vector<ModelInfo> const& cat = Models::catalog ();
	for (size_t i = 0; i < cat.size (); ++i) {
		if (cat[i].id == id) {
			return (int)i;
		}
	}
	return -1;
}

bool
StemSeparationDialog::remote_separate (string const& model_id, std::vector<string> const& stems, string const& device,
                                       int mute_original, RemoteDone done, string& error)
{
	if (_job != None) {
		error = "busy";
		return false;
	}
	if (!model_id.empty ()) {
		int const i = catalog_index (model_id);
		if (i < 0) {
			error = string_compose ("unknown model '%1' (see stems/models)", model_id);
			return false;
		}
		_model_combo.set_active (i);
	}
	ModelInfo const* m = model ();
	if (!m || !Models::installed (*m)) {
		error = string_compose ("model '%1' is not installed (use stems/get_model)", m ? m->id : model_id);
		return false;
	}
	if (!stems.empty ()) {
		for (auto const& s : stems) {
			if (std::find (m->sources.begin (), m->sources.end (), s) == m->sources.end ()) {
				string have;
				for (auto const& x : m->sources) {
					have += (have.empty () ? "" : ", ") + x;
				}
				error = string_compose ("model '%1' has no stem '%2' (it has: %3)", m->id, s, have);
				return false;
			}
		}
		for (auto b : _stem_buttons) {
			b->set_active (std::find (stems.begin (), stems.end (), string (b->get_name ())) != stems.end ());
		}
	}
	if (!device.empty ()) {
		bool found = device == "auto" || device == "Auto";
		if (found) {
			_device_combo.set_active (0);
		}
		RuntimeInfo const ri = Runtime::instance ().info ();
		for (size_t i = 0; !found && i < ri.devices.size (); ++i) {
			if (device_name (ri.devices[i]) == device) {
				_device_combo.set_active ((int)i + 1);
				found = true;
			}
		}
		if (!found) {
			error = string_compose ("device '%1' is not available", device);
			return false;
		}
	}
	if (mute_original >= 0) {
		_mute_original.set_active (mute_original > 0);
	}
	_remote_done = done;
	start_separation ();
	if (_job != Separate) {
		error        = _status.get_text ().empty () ? string ("could not start (is ONNX Runtime installed?)") : string (_status.get_text ());
		_remote_done = RemoteDone ();
		return false;
	}
	return true;
}

bool
StemSeparationDialog::remote_get_model (string const& model_id, RemoteDone done, string& error)
{
	if (_job != None) {
		error = "busy";
		return false;
	}
	int const i = catalog_index (model_id);
	if (i < 0) {
		error = string_compose ("unknown model '%1' (see stems/models)", model_id);
		return false;
	}
	_model_combo.set_active (i);
	if (Models::installed (Models::catalog ()[i])) {
		error = "already installed";
		return false;
	}
	_remote_done = done;
	download_model ();
	if (_job == None) {
		error        = _status.get_text ();
		_remote_done = RemoteDone ();
		return false;
	}
	return true;
}

void
StemSeparationDialog::import_stems ()
{
	SeparationResult res;
	{
		std::lock_guard<std::mutex> lm (_result_lock);
		res = std::move (_result);
	}

	/* write the stems next to the session, import (copies them in), clean up */
	string tmpdir = Glib::build_filename (_session->path (), string_compose ("stems-tmp-%1", (long)time (0)));
	g_mkdir_with_parents (tmpdir.c_str (), 0755);

	string base = _region->name ();
	std::replace (base.begin (), base.end (), '/', '-');

	std::vector<string> paths;
	for (auto const& s : _wanted) {
		auto i = res.stems.find (s);
		if (i == res.stems.end ()) {
			continue;
		}
		string const path = Glib::build_filename (tmpdir, base + " - " + stem_title (s) + ".wav");
		SF_INFO      info;
		memset (&info, 0, sizeof (info));
		info.samplerate = _rate;
		info.channels   = 2;
		info.format     = SF_FORMAT_WAV | SF_FORMAT_FLOAT;
		SNDFILE* f      = sf_open (path.c_str (), SFM_WRITE, &info);
		if (!f) {
			_status.set_text (string_compose (_("Cannot write %1"), path));
			continue;
		}
		Planar const& p = i->second;
		std::vector<float> inter (p[0].size () * 2);
		for (size_t k = 0; k < p[0].size (); ++k) {
			inter[2 * k]     = p[0][k];
			inter[2 * k + 1] = p[1][k];
		}
		sf_writef_float (f, inter.data (), (sf_count_t)p[0].size ());
		sf_close (f);
		paths.push_back (path);
	}

	/* routes before the import, to find the new tracks afterwards */
	std::set<PBD::ID> before;
	for (auto const& r : *_session->get_routes ()) {
		before.insert (r->id ());
	}

	Temporal::timepos_t pos (_clip_source ? Temporal::timepos_t () : _region->position ());
	PublicEditor::instance ().do_import (paths, Editing::ImportDistinctFiles, Editing::ImportAsTrack, ARDOUR::SrcBest,
	                                     ARDOUR::SMFTrackName, ARDOUR::SMFTempoIgnore, pos);

	if (_clip_source) {
		/* clip mode: move each new track's region into the clip's slot */
		uint32_t const                     slot = _clip_source->index ();
		Trigger::UIState                   st;
		_clip_source->get_ui_state (st);
		AudioTrigger const* const          at   = dynamic_cast<AudioTrigger const*> (_clip_source.get ());
		double const                       beats = at ? const_cast<AudioTrigger*> (at)->segment_beatcnt () : 0;
		for (auto const& r : *_session->get_routes ()) {
			std::shared_ptr<Track> t = std::dynamic_pointer_cast<Track> (r);
			if (!t || before.find (r->id ()) != before.end () || !t->triggerbox () || !t->playlist ()) {
				continue;
			}
			std::shared_ptr<RegionList> regs = t->playlist ()->region_list ();
			if (regs->empty ()) {
				continue;
			}
			std::shared_ptr<Region> reg = regs->front ();
			t->playlist ()->clear_changes ();
			t->playlist ()->remove_region (reg);
			std::shared_ptr<Trigger::UIState> ust (new Trigger::UIState ());
			*ust      = st;
			ust->name = reg->name ();
			t->triggerbox ()->enqueue_trigger_state_for_region (reg, ust);
			t->triggerbox ()->set_from_selection (slot, reg);
			if (beats > 0) {
				/* keep the clip's beat count once the slot has loaded */
				std::weak_ptr<TriggerBox> wb (t->triggerbox ());
				std::weak_ptr<Region>     wr (reg);
				int                       tries = 50;
				Glib::signal_timeout ().connect ([wb, wr, slot, beats, tries] () mutable {
					std::shared_ptr<TriggerBox> b = wb.lock ();
					if (!b || --tries < 0) {
						return false;
					}
					TriggerPtr tr = b->trigger (slot);
					AudioTrigger* a = tr ? dynamic_cast<AudioTrigger*> (tr.get ()) : 0;
					if (!a || tr->the_region () != wr.lock ()) {
						return true;
					}
					a->set_segment_beatcnt (beats);
					return false;
				}, 100);
			}
		}
	}

	std::shared_ptr<RouteGroup> rg = _session->new_route_group (string_compose (_("Stems: %1"), _region->name ()));
	int added = 0;
	for (auto const& r : *_session->get_routes ()) {
		if (before.find (r->id ()) == before.end () && std::dynamic_pointer_cast<Track> (r)) {
			rg->add (r);
			++added;
		}
	}

	if (!_clip_source && _mute_original.get_active () && added) {
		_region->set_muted (true);
	}

	for (auto const& p : paths) {
		g_unlink (p.c_str ());
	}
	g_rmdir (tmpdir.c_str ());

	string msg = string_compose (_("Done in %1 s on %2: %3 stem track(s) added."), (int)res.seconds, res.device, added);
	if (!res.fallback.empty ()) {
		msg += "\n" + string_compose (_("The GPU could not be used, so it ran on the CPU:\n%1"), res.fallback);
	}
	_status.set_text (msg);
	PBD::info << msg << endmsg;
}

/* ****************************************************************************/

AIStatusPanel::AIStatusPanel ()
	: _box (false, 6)
	, _refresh (_("Check again"))
{
	_label.set_alignment (0, 0.5);
	_label.set_line_wrap (true);
	_label.set_selectable (true);
	_label.set_size_request (560, -1);
	_refresh.signal_clicked ().connect (sigc::mem_fun (*this, &AIStatusPanel::update));
	Gtk::HBox* h = Gtk::manage (new Gtk::HBox);
	h->pack_start (_refresh, false, false);
	_box.pack_start (_label, false, false);
	_box.pack_start (*h, false, false);
	_box.show_all ();
	update ();
}

void
AIStatusPanel::add_to_page (OptionEditorPage* p)
{
	add_widget_to_page (p, &_box);
}

void
AIStatusPanel::update ()
{
	StemSeparationDialog::ensure_runtime ();
	RuntimeInfo const ri = Runtime::instance ().info ();
	string m;
	if (ri.loaded) {
		string devs;
		for (Device d : ri.devices) {
			devs += (devs.empty () ? "" : ", ") + device_name (d);
		}
		m = string_compose (_("<b>ONNX Runtime %1</b> (C API %2)\n%3\nCan run on: <b>%4</b>"), ri.version, ri.api_version,
		                    Glib::Markup::escape_text (ri.library), devs);
		if (ri.devices.size () == 1) {
			m += "\n" + Glib::Markup::escape_text (_("This build only uses the CPU. For an NVIDIA GPU, download the GPU build "
			                                         "from Region > Separate Stems, or install 'onnxruntime-gpu' with pip; "
			                                         "for AMD, a MIGraphX build; for Intel, an OpenVINO build. Then restart Artesa."));
		}
	} else {
		m = string_compose (_("<b>ONNX Runtime was not found.</b>\n%1\nInstall it (e.g. <tt>sudo apt install libonnxruntime1.21</tt> or "
		                      "<tt>pip install onnxruntime-gpu</tt>), or download it from Region > Separate Stems."),
		                    Glib::Markup::escape_text (ri.error));
	}

	m += "\n\n" + string_compose (_("<b>Models</b> in %1:"), Glib::Markup::escape_text (Models::dir ()));
	for (auto const& mi : Models::catalog ()) {
		m += "\n  " + Glib::Markup::escape_text (mi.title) + ": " +
		     (Models::installed (mi) ? string (_("installed"))
		      : mi.kind == ModelInfo::StemsPrepared ? string_compose (_("not prepared (downloads %1)"), mi.download)
		                                            : string_compose (_("not downloaded (%1)"), human_size (mi.total_size ())));
	}
	/* Artesa: the models of the other AI features */
	{
		ArtesaAI::PitchModelInfo   pm;
		ArtesaAI::ClapModelInfo    cm;
		ArtesaAI::MasteringModelInfo mm;
		m += "\n  " + Glib::Markup::escape_text (_("Audio to MIDI (FCPE pitch)")) + ": " +
		     (ArtesaAI::PitchEstimator::installed (&pm) ? string (_("prepared")) : string (_("not prepared (~50 MB)")));
		m += "\n  " + Glib::Markup::escape_text (_("Sample search (CLAP)")) + ": " +
		     (ArtesaAI::Clap::installed (&cm) ? string (_("prepared")) : string (_("not prepared (~800 MB)")));
		m += "\n  " + Glib::Markup::escape_text (_("Master to reference (ITO-Master)")) + ": " +
		     (ArtesaAI::Mastering::installed (&mm) ? string (_("prepared")) : string (_("not prepared (~400 MB, non-commercial)")));
	}
	_label.set_markup (m);
}

void
StemSeparationDialog::set_clip_source (std::shared_ptr<Trigger> t)
{
	_clip_source = t;
	set_title (string_compose (_("Separate Stems: clip %1"), t ? t->name () : string ()));
	_mute_original.hide ();
}
