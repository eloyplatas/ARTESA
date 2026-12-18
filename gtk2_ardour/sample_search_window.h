/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#pragma once

#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

#include <ytkmm/box.h>
#include <ytkmm/button.h>
#include <ytkmm/comboboxtext.h>
#include <ytkmm/entry.h>
#include <ytkmm/label.h>
#include <ytkmm/liststore.h>
#include <ytkmm/progressbar.h>
#include <ytkmm/scrolledwindow.h>
#include <ytkmm/treeview.h>

#include "ai/clap.h"

#include "ardour_window.h"
#include "artesa_job.h"

namespace ARDOUR {
	class AudioRegion;
}

/** Artesa: Window > Sample Search. The audio files of some folders are
 * indexed with CLAP (audio and text in one space); then search them by
 * words ("dry 808 kick", "warm pad with slow attack"), or by sound: like
 * the selected region, or like a result. Audition, import at the playhead. */
class SampleSearchWindow : public ArdourWindow
{
public:
	static SampleSearchWindow& instance ();

	void set_session (ARDOUR::Session*);

	/* Artesa remote control (MCP) */
	typedef std::function<void (bool ok, std::string const& message)> RemoteDone;
	bool   remote_index (std::vector<std::string> const& folders, RemoteDone, std::string& error);
	bool   remote_prepare (RemoteDone, std::string& error);
	double remote_progress () const;
	void   remote_cancel () { _runner.cancel (); }

	/** The folders in the preferences. */
	static std::vector<std::string> folders ();
	static void                     set_folders (std::vector<std::string> const&);

	/** Audition a file through the session's auditioner. */
	static bool audition (ARDOUR::Session*, std::string const& path, std::string& error);

private:
	SampleSearchWindow ();

	enum Job { None, Prepare, Index, Query };

	void update_state ();
	void prepare_model ();
	void add_folder ();
	void remove_folder ();
	void rebuild_folders ();
	void update_index ();
	void search_text ();
	void search_like_region ();
	void search_like_result ();
	void run_query (std::function<bool (std::vector<float>&, std::string&)> embed, std::string const& what);
	void show_hits ();
	void play ();
	void stop ();
	void import ();
	void row_activated (Gtk::TreeModel::Path const&, Gtk::TreeViewColumn*);
	std::string selected_path () const;
	void job_finished (bool ok, std::string const& err);
	bool on_delete_event (GdkEventAny*);

	struct FolderCols : public Gtk::TreeModelColumnRecord {
		FolderCols () { add (path); }
		Gtk::TreeModelColumn<std::string> path;
	};
	struct HitCols : public Gtk::TreeModelColumnRecord {
		HitCols () { add (score); add (name); add (length); add (folder); add (path); }
		Gtk::TreeModelColumn<std::string> score, name, length, folder, path;
	};

	Gtk::Label        _model_label;
	Gtk::Button       _btn_prepare;
	Gtk::ComboBoxText _device_combo;

	FolderCols                   _fcols;
	Glib::RefPtr<Gtk::ListStore> _fstore;
	Gtk::TreeView                _fview;
	Gtk::Button                  _btn_add, _btn_remove, _btn_index;
	Gtk::Label                   _index_label;

	Gtk::Entry  _query;
	Gtk::Button _btn_search, _btn_like_region, _btn_like_result;

	HitCols                      _hcols;
	Glib::RefPtr<Gtk::ListStore> _hstore;
	Gtk::TreeView                _hview;
	Gtk::ScrolledWindow          _hscroll;
	Gtk::Button                  _btn_play, _btn_stop, _btn_import;

	Gtk::ProgressBar _progress;
	Gtk::Label       _status;

	Job                                   _job;
	std::mutex                            _lock;
	std::vector<ArtesaAI::SampleIndex::Hit> _hits;
	std::string                           _query_what;
	std::string                           _job_text;
	RemoteDone                            _remote_done;
	ArtesaJob                             _runner;
};
