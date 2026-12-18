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

#include <glibmm/fileutils.h>
#include <glibmm/markup.h>
#include <glibmm/miscutils.h>

#include <ytkmm/filechooserdialog.h>
#include <ytkmm/stock.h>
#include <ytkmm/table.h>

#include "pbd/compose.h"
#include "pbd/error.h"

#include "ardour/audiofilesource.h"
#include "ardour/audioregion.h"
#include "ardour/rc_configuration.h"
#include "ardour/region_factory.h"
#include "ardour/session.h"
#include "ardour/source_factory.h"
#include "ardour/srcfilesource.h"

#include "ai/models.h"

#include "artesa_ai_ui.h"
#include "editing.h"
#include "public_editor.h"
#include "region_view.h"
#include "sample_search_window.h"
#include "selection.h"

#include "pbd/i18n.h"

using namespace ARDOUR;
using namespace ArtesaAI;
using std::string;

SampleSearchWindow&
SampleSearchWindow::instance ()
{
	static SampleSearchWindow* w = new SampleSearchWindow ();
	return *w;
}

std::vector<string>
SampleSearchWindow::folders ()
{
	std::vector<string> v;
	string const        s = Config->get_ai_sample_folders ();
	size_t              b = 0;
	while (b < s.size ()) {
		size_t const e = s.find ('\n', b);
		string const f = s.substr (b, e == string::npos ? string::npos : e - b);
		if (!f.empty ()) {
			v.push_back (f);
		}
		if (e == string::npos) {
			break;
		}
		b = e + 1;
	}
	return v;
}

void
SampleSearchWindow::set_folders (std::vector<string> const& v)
{
	string s;
	for (auto const& f : v) {
		s += (s.empty () ? "" : "\n") + f;
	}
	Config->set_ai_sample_folders (s);
}

SampleSearchWindow::SampleSearchWindow ()
	: ArdourWindow (_("Sample Search"))
	, _btn_prepare (_("Prepare..."))
	, _btn_add (_("Add folder..."))
	, _btn_remove (_("Remove"))
	, _btn_index (_("Update index"))
	, _btn_search (_("Search"))
	, _btn_like_region (_("Like the selected region"))
	, _btn_like_result (_("Like this result"))
	, _btn_play (Gtk::Stock::MEDIA_PLAY)
	, _btn_stop (Gtk::Stock::MEDIA_STOP)
	, _btn_import (_("Import at playhead"))
	, _job (None)
{
	set_border_width (8);
	set_default_size (640, 620);

	_model_label.set_alignment (0, 0.5);
	_model_label.set_line_wrap (true);
	_index_label.set_alignment (0, 0.5);
	_status.set_alignment (0, 0.5);
	_status.set_line_wrap (true);
	_btn_prepare.signal_clicked ().connect (sigc::mem_fun (*this, &SampleSearchWindow::prepare_model));
	ArtesaAIUI::fill_devices (_device_combo);

	_fstore = Gtk::ListStore::create (_fcols);
	_fview.set_model (_fstore);
	_fview.append_column (_("Folders"), _fcols.path);
	_fview.set_headers_visible (false);
	_fview.set_size_request (-1, 70);
	_btn_add.signal_clicked ().connect (sigc::mem_fun (*this, &SampleSearchWindow::add_folder));
	_btn_remove.signal_clicked ().connect (sigc::mem_fun (*this, &SampleSearchWindow::remove_folder));
	_btn_index.signal_clicked ().connect (sigc::mem_fun (*this, &SampleSearchWindow::update_index));

	_query.signal_activate ().connect (sigc::mem_fun (*this, &SampleSearchWindow::search_text));
	_btn_search.signal_clicked ().connect (sigc::mem_fun (*this, &SampleSearchWindow::search_text));
	_btn_like_region.signal_clicked ().connect (sigc::mem_fun (*this, &SampleSearchWindow::search_like_region));
	_btn_like_result.signal_clicked ().connect (sigc::mem_fun (*this, &SampleSearchWindow::search_like_result));

	_hstore = Gtk::ListStore::create (_hcols);
	_hview.set_model (_hstore);
	_hview.append_column (_("Match"), _hcols.score);
	_hview.append_column (_("File"), _hcols.name);
	_hview.append_column (_("Length"), _hcols.length);
	_hview.append_column (_("Folder"), _hcols.folder);
	_hview.signal_row_activated ().connect (sigc::mem_fun (*this, &SampleSearchWindow::row_activated));
	_hview.get_selection ()->signal_changed ().connect (sigc::mem_fun (*this, &SampleSearchWindow::update_state));
	_hscroll.add (_hview);
	_hscroll.set_policy (Gtk::POLICY_AUTOMATIC, Gtk::POLICY_AUTOMATIC);
	_btn_play.signal_clicked ().connect (sigc::mem_fun (*this, &SampleSearchWindow::play));
	_btn_stop.signal_clicked ().connect (sigc::mem_fun (*this, &SampleSearchWindow::stop));
	_btn_import.signal_clicked ().connect (sigc::mem_fun (*this, &SampleSearchWindow::import));

	Gtk::VBox* vb = Gtk::manage (new Gtk::VBox (false, 6));
	{
		Gtk::HBox* h = Gtk::manage (new Gtk::HBox (false, 6));
		h->pack_start (_model_label, true, true);
		h->pack_start (_btn_prepare, false, false);
		Gtk::Label* l = Gtk::manage (new Gtk::Label (_("Run on:")));
		h->pack_start (*l, false, false);
		h->pack_start (_device_combo, false, false);
		vb->pack_start (*h, false, false);
	}
	{
		Gtk::HBox* h = Gtk::manage (new Gtk::HBox (false, 6));
		Gtk::ScrolledWindow* sw = Gtk::manage (new Gtk::ScrolledWindow);
		sw->add (_fview);
		sw->set_policy (Gtk::POLICY_AUTOMATIC, Gtk::POLICY_AUTOMATIC);
		h->pack_start (*sw, true, true);
		Gtk::VBox* b = Gtk::manage (new Gtk::VBox (false, 4));
		b->pack_start (_btn_add, false, false);
		b->pack_start (_btn_remove, false, false);
		b->pack_start (_btn_index, false, false);
		h->pack_start (*b, false, false);
		vb->pack_start (*h, false, false);
		vb->pack_start (_index_label, false, false);
	}
	{
		Gtk::HBox* h = Gtk::manage (new Gtk::HBox (false, 6));
		h->pack_start (_query, true, true);
		h->pack_start (_btn_search, false, false);
		vb->pack_start (*h, false, false);
		Gtk::HBox* h2 = Gtk::manage (new Gtk::HBox (false, 6));
		Gtk::Label* l = Gtk::manage (new Gtk::Label (_("Or by sound:")));
		h2->pack_start (*l, false, false);
		h2->pack_start (_btn_like_region, false, false);
		h2->pack_start (_btn_like_result, false, false);
		vb->pack_start (*h2, false, false);
	}
	vb->pack_start (_hscroll, true, true);
	{
		Gtk::HBox* h = Gtk::manage (new Gtk::HBox (false, 6));
		h->pack_start (_btn_play, false, false);
		h->pack_start (_btn_stop, false, false);
		h->pack_end (_btn_import, false, false);
		vb->pack_start (*h, false, false);
	}
	vb->pack_start (_progress, false, false);
	vb->pack_start (_status, false, false);
	add (*vb);

	_query.set_tooltip_text (_("Describe the sound in English: \"dry 808 kick\", \"warm analog pad with a slow attack\", "
	                           "\"vinyl crackle\", \"female vocal chop with reverb\"..."));
	_btn_prepare.set_no_show_all ();
	_progress.set_no_show_all ();
	rebuild_folders ();
	vb->show_all ();
	update_state ();
}

void
SampleSearchWindow::set_session (ARDOUR::Session* s)
{
	ArdourWindow::set_session (s);
	update_state ();
}

bool
SampleSearchWindow::on_delete_event (GdkEventAny*)
{
	hide ();
	return true;
}

void
SampleSearchWindow::rebuild_folders ()
{
	_fstore->clear ();
	for (auto const& f : folders ()) {
		(*_fstore->append ())[_fcols.path] = f;
	}
}

void
SampleSearchWindow::update_state ()
{
	bool const        busy = _job != None;
	ClapModelInfo     cm;
	bool const        ok = Clap::installed (&cm);
	RuntimeInfo const ri = Runtime::instance ().info ();

	if (ok) {
		_model_label.set_markup (string_compose ("<small>%1 (%2)</small>", Glib::Markup::escape_text (cm.title),
		                                         Glib::Markup::escape_text (cm.license)));
		string err;
		SampleIndex::instance ().load (err);
		size_t const n = SampleIndex::instance ().size ();
		_index_label.set_markup (string_compose ("<small>%1</small>", Glib::Markup::escape_text (
		        n ? string_compose (_("%1 sounds indexed. Update the index after adding sounds to the folders."), n)
		          : string (_("Nothing indexed yet: add your sample folders and press Update index.")))));
	} else {
		_model_label.set_markup (string_compose ("<small>%1</small>", Glib::Markup::escape_text (
		        _("CLAP is not prepared yet: Prepare downloads LAION's model (about 800 MB, Apache-2.0) and converts it "
		          "(needs python3 and python3-venv)."))));
		_index_label.set_text ("");
	}
	if (!ri.loaded) {
		_status.set_markup (ArtesaAIUI::runtime_markup ());
	}
	bool const can = !busy && ok && ri.loaded;
	bool const sel = !selected_path ().empty ();
	_btn_prepare.set_visible (!ok);
	_btn_prepare.set_sensitive (!busy);
	_btn_add.set_sensitive (!busy);
	_btn_remove.set_sensitive (!busy);
	_btn_index.set_sensitive (can && !folders ().empty ());
	_btn_index.set_label (busy && _job == Index ? _("Stop") : _("Update index"));
	if (busy && _job == Index) {
		_btn_index.set_sensitive (true);
	}
	_btn_search.set_sensitive (can);
	_btn_like_region.set_sensitive (can && _session);
	_btn_like_result.set_sensitive (can && sel);
	_btn_play.set_sensitive (sel && _session);
	_btn_stop.set_sensitive (_session);
	_btn_import.set_sensitive (sel && _session);
	_device_combo.set_sensitive (!busy && ri.loaded);
}

void
SampleSearchWindow::prepare_model ()
{
	if (_job != None) {
		return;
	}
	string err;
	_job = Prepare;
	_progress.show ();
	_status.set_text (_("Preparing CLAP: a Python environment of Artesa's own (once, about 1 GB), the model, its conversion."));
	if (!ArtesaAIUI::prepare ("clap-music", _runner, sigc::mem_fun (*this, &SampleSearchWindow::job_finished), &_progress, err)) {
		_job = None;
		_progress.hide ();
		_status.set_text (err);
	}
	update_state ();
}

void
SampleSearchWindow::add_folder ()
{
	Gtk::FileChooserDialog d (*this, _("Add a sample folder"), Gtk::FILE_CHOOSER_ACTION_SELECT_FOLDER);
	d.add_button (Gtk::Stock::CANCEL, Gtk::RESPONSE_CANCEL);
	d.add_button (Gtk::Stock::ADD, Gtk::RESPONSE_OK);
	if (d.run () != Gtk::RESPONSE_OK) {
		return;
	}
	std::vector<string> v = folders ();
	string const        f = d.get_filename ();
	if (!f.empty () && std::find (v.begin (), v.end (), f) == v.end ()) {
		v.push_back (f);
		set_folders (v);
		rebuild_folders ();
	}
	update_state ();
}

void
SampleSearchWindow::remove_folder ()
{
	Gtk::TreeModel::iterator i = _fview.get_selection ()->get_selected ();
	if (!i) {
		return;
	}
	string const        f = (*i)[_fcols.path];
	std::vector<string> v = folders ();
	v.erase (std::remove (v.begin (), v.end (), f), v.end ());
	set_folders (v);
	rebuild_folders ();
	update_state ();
}

void
SampleSearchWindow::update_index ()
{
	if (_job == Index) {
		_runner.cancel ();
		_status.set_text (_("Stopping (what is indexed is kept)..."));
		return;
	}
	if (_job != None) {
		return;
	}
	std::vector<string> const f   = folders ();
	Device const              dev = ArtesaAIUI::selected_device (_device_combo);
	_job                          = Index;
	_progress.show ();
	_status.set_text (_("Indexing: each new or changed file is listened to once (about half a second each on the CPU)."));
	update_state ();
	ArtesaJob* r = &_runner;
	_runner.start ([this, f, dev, r] (ArtesaJob::Progress const& p, string& err) {
		size_t added = 0, removed = 0, failed = 0;
		bool   ok    = SampleIndex::instance ().update (f, dev, [p, r] (double x, string const& file) {
			if (!file.empty ()) {
				r->set_text (Glib::path_get_basename (file));
			}
			return p (x);
		}, added, removed, failed, err);
		std::lock_guard<std::mutex> lm (_lock);
		_job_text = string_compose (_("%1 new or changed, %2 gone, %3 unreadable."), added, removed, failed);
		return ok;
	}, sigc::mem_fun (*this, &SampleSearchWindow::job_finished), &_progress);
}

void
SampleSearchWindow::run_query (std::function<bool (std::vector<float>&, string&)> embed, string const& what)
{
	if (_job != None) {
		return;
	}
	_job        = Query;
	_query_what = what;
	_progress.show ();
	_status.set_text (string_compose (_("Searching: %1"), what));
	update_state ();
	_runner.start ([this, embed] (ArtesaJob::Progress const& p, string& err) {
		std::vector<float> q;
		if (!SampleIndex::instance ().load (err) || !embed (q, err)) {
			return false;
		}
		p (0.8);
		std::vector<SampleIndex::Hit> hits = SampleIndex::instance ().search (q, 100);
		std::lock_guard<std::mutex>   lm (_lock);
		_hits = hits;
		return true;
	}, sigc::mem_fun (*this, &SampleSearchWindow::job_finished), &_progress);
}

void
SampleSearchWindow::search_text ()
{
	string const t = _query.get_text ();
	if (t.empty ()) {
		_status.set_text (_("Type what you are looking for."));
		return;
	}
	Device const dev = ArtesaAIUI::selected_device (_device_combo);
	run_query ([t, dev] (std::vector<float>& q, string& err) { return Clap::embed_text (dev, t, q, err); }, "\"" + t + "\"");
}

void
SampleSearchWindow::search_like_region ()
{
	if (!_session) {
		return;
	}
	std::shared_ptr<AudioRegion> ar;
	for (auto const& rv : PublicEditor::instance ().get_selection ().regions) {
		if ((ar = std::dynamic_pointer_cast<AudioRegion> (rv->region ()))) {
			break;
		}
	}
	if (!ar) {
		_status.set_text (_("Select an audio region in the editor first."));
		return;
	}
	auto   audio = std::make_shared<Planar> ();
	double rate  = 48000;
	if (!ArtesaAIUI::read_region (ar, *audio, rate)) {
		_status.set_text (_("Cannot read the region's audio."));
		return;
	}
	/* CLAP listens to 10 s at a time: the region's first 30 s are plenty */
	for (auto& c : *audio) {
		if (c.size () > (size_t)(30 * rate)) {
			c.resize ((size_t)(30 * rate));
		}
	}
	Device const dev = ArtesaAIUI::selected_device (_device_combo);
	run_query ([audio, rate, dev] (std::vector<float>& q, string& err) {
		string used;
		return Clap::embed_audio (dev, *audio, rate, q, used, err);
	}, string_compose (_("like the region '%1'"), ar->name ()));
}

void
SampleSearchWindow::search_like_result ()
{
	string const path = selected_path ();
	if (path.empty ()) {
		return;
	}
	Device const dev = ArtesaAIUI::selected_device (_device_combo);
	run_query ([path, dev] (std::vector<float>& q, string& err) {
		if (SampleIndex::instance ().embedding_of (path, q)) {
			return true;
		}
		Planar a;
		double rate = 0, dur = 0;
		string used;
		return SampleIndex::read_audio (path, 0, 30, a, rate, dur, err) && Clap::embed_audio (dev, a, rate, q, used, err);
	}, string_compose (_("like '%1'"), Glib::path_get_basename (path)));
}

void
SampleSearchWindow::show_hits ()
{
	std::vector<SampleIndex::Hit> hits;
	{
		std::lock_guard<std::mutex> lm (_lock);
		hits = _hits;
	}
	_hstore->clear ();
	for (auto const& h : hits) {
		Gtk::TreeModel::Row row = *_hstore->append ();
		char                buf[32];
		snprintf (buf, sizeof (buf), "%.0f %%", std::max (0.0, h.score) * 100.0);
		row[_hcols.score] = buf;
		row[_hcols.name]  = Glib::path_get_basename (h.path);
		snprintf (buf, sizeof (buf), h.seconds < 60 ? "%.1f s" : "%.0f s", h.seconds);
		row[_hcols.length] = buf;
		row[_hcols.folder] = Glib::path_get_dirname (h.path);
		row[_hcols.path]   = h.path;
	}
	_status.set_text (hits.empty () ? string (_("Nothing found: is the index up to date?"))
	                                : string_compose (_("%1 best matches %2. Double-click to listen."), hits.size (), _query_what));
}

string
SampleSearchWindow::selected_path () const
{
	Gtk::TreeModel::iterator i = const_cast<Gtk::TreeView&> (_hview).get_selection ()->get_selected ();
	if (!i) {
		return string ();
	}
	return (*i)[_hcols.path];
}

void
SampleSearchWindow::row_activated (Gtk::TreeModel::Path const&, Gtk::TreeViewColumn*)
{
	play ();
}

bool
SampleSearchWindow::audition (ARDOUR::Session* s, string const& path, string& error)
{
	if (!s) {
		error = "no session";
		return false;
	}
	s->cancel_audition ();
	Planar probe;
	double rate = 0, dur = 0;
	if (!SampleIndex::read_audio (path, 0, 0.01, probe, rate, dur, error)) {
		return false;
	}
	SourceList srcs;
	bool const old = AudioSource::get_build_peakfiles ();
	AudioSource::set_build_peakfiles (false);
	for (size_t n = 0; n < probe.size (); ++n) {
		try {
			std::shared_ptr<AudioFileSource> afs = std::dynamic_pointer_cast<AudioFileSource> (
			        SourceFactory::createExternal (DataType::AUDIO, *s, path, n, Source::Flag (AudioFileSource::NoPeakFile), false));
			if (afs->sample_rate () != s->nominal_sample_rate ()) {
				srcs.push_back (std::shared_ptr<SrcFileSource> (new SrcFileSource (*s, afs, SrcBest)));
			} else {
				srcs.push_back (afs);
			}
		} catch (failed_constructor&) {
			AudioSource::set_build_peakfiles (old);
			error = "cannot open " + path;
			return false;
		}
	}
	AudioSource::set_build_peakfiles (old);
	if (srcs.empty ()) {
		error = "no channels";
		return false;
	}
	PBD::PropertyList plist;
	plist.add (Properties::start, Temporal::timepos_t (0));
	plist.add (Properties::length, srcs[0]->length ());
	plist.add (Properties::name, Glib::path_get_basename (path));
	plist.add (Properties::layer, 0);
	std::shared_ptr<Region> r = RegionFactory::create (srcs, plist, false);
	if (!r) {
		error = "cannot make a region";
		return false;
	}
	r->set_position (Temporal::timepos_t (s->transport_sample ()));
	s->audition_region (r);
	return true;
}

void
SampleSearchWindow::play ()
{
	string const path = selected_path ();
	string       err;
	if (!path.empty () && !audition (_session, path, err)) {
		_status.set_text (string_compose (_("Cannot play: %1"), err));
	}
}

void
SampleSearchWindow::stop ()
{
	if (_session) {
		_session->cancel_audition ();
	}
}

void
SampleSearchWindow::import ()
{
	string const path = selected_path ();
	if (path.empty () || !_session) {
		return;
	}
	stop ();
	std::vector<string>  paths (1, path);
	Temporal::timepos_t  pos (_session->transport_sample ());
	PublicEditor::instance ().do_import (paths, Editing::ImportDistinctFiles, Editing::ImportAsTrack, SrcBest, SMFTrackName,
	                                     SMFTempoIgnore, pos);
	_status.set_text (string_compose (_("Imported '%1' on a new track at the playhead."), Glib::path_get_basename (path)));
}

void
SampleSearchWindow::job_finished (bool ok, string const& err)
{
	Job const job = _job;
	_job          = None;
	string msg;
	if (ok && job == Query) {
		show_hits ();
		msg = _status.get_text ();
	} else if (ok && job == Index) {
		std::lock_guard<std::mutex> lm (_lock);
		msg = string_compose (_("Index updated: %1"), _job_text);
	} else if (ok) {
		msg = _("CLAP is ready. Add your sample folders and press Update index.");
	} else {
		msg = err == "cancelled" ? string (_("Stopped.")) : string_compose (_("Error: %1"), err);
		if (err != "cancelled") {
			PBD::error << string_compose (_("Sample Search: %1"), err) << endmsg;
		}
	}
	_status.set_text (msg);
	_progress.hide ();
	update_state ();
	if (_remote_done) {
		RemoteDone d = _remote_done;
		_remote_done = RemoteDone ();
		d (ok, msg);
	}
}

double
SampleSearchWindow::remote_progress () const
{
	return const_cast<Gtk::ProgressBar&> (_progress).get_fraction ();
}

bool
SampleSearchWindow::remote_index (std::vector<string> const& f, RemoteDone done, string& error)
{
	if (_job != None) {
		error = "busy";
		return false;
	}
	if (!Clap::installed (0, &error)) {
		error = "CLAP is not prepared (use samples/prepare_model): " + error;
		return false;
	}
	if (!f.empty ()) {
		for (auto const& d : f) {
			if (!Glib::file_test (d, Glib::FILE_TEST_IS_DIR)) {
				error = "not a folder: " + d;
				return false;
			}
		}
		set_folders (f);
		rebuild_folders ();
	}
	if (folders ().empty ()) {
		error = "no sample folders: give folders";
		return false;
	}
	_remote_done = done;
	update_index ();
	if (_job != Index) {
		_remote_done = RemoteDone ();
		error        = _status.get_text ();
		return false;
	}
	return true;
}

bool
SampleSearchWindow::remote_prepare (RemoteDone done, string& error)
{
	if (_job != None) {
		error = "busy";
		return false;
	}
	if (Clap::installed ()) {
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
