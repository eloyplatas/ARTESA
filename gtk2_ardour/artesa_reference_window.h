/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#pragma once

#include <memory>
#include <mutex>
#include <string>
#include <vector>

#include <ytkmm/box.h>
#include <ytkmm/button.h>
#include <ytkmm/checkbutton.h>
#include <ytkmm/label.h>
#include <ytkmm/liststore.h>
#include <ytkmm/progressbar.h>
#include <ytkmm/scale.h>
#include <ytkmm/spinbutton.h>
#include <ytkmm/treeview.h>

#include "ardour/artesa_reference.h"
#include "ardour/session_handle.h"

#include "widgets/ardour_button.h"

#include "ardour_window.h"
#include "artesa_job.h"

/** Artesa: A/B with reference tracks: which ones, at what level. The sound is
 * ARDOUR::ArtesaReference; this keeps its list in the session, loads and
 * measures the files, and matches the loudness of the mix. GUI thread only. */
class ReferenceAB : public ARDOUR::SessionHandlePtr, public sigc::trackable
{
public:
	static ReferenceAB& instance ();

	struct Entry {
		std::string path;
		double      trim_db  = 0;
		double      start    = 0;    ///< seconds, range that loops and is measured
		double      end      = 0;    ///< 0: to the end
		double      duration = 0;    ///< known once loaded
		float       lufs     = -200; ///< of the range
		float       peak_db  = -200; ///< true peak of the range
	};

	void set_session (ARDOUR::Session*);

	std::vector<Entry> const& entries () const { return _entries; }
	int  current () const { return _current; }

	bool add (std::string const& path, std::string& error); ///< and make it the current one
	void remove (int);
	void select (int);
	void set_trim (double db);
	void set_range (double start, double end);
	void set_match (bool);
	bool match () const { return _match; }
	void set_follow (bool);
	void set_active (bool); ///< B; waits for the file to load
	bool active () const;

	bool               loading () const { return _job.running (); }
	std::string const& error () const { return _error; }
	double             applied_gain_db () const { return _applied_db; }
	bool               capped () const { return _capped; } ///< matching would clip: less gain applied

	sigc::signal<void> Changed;

private:
	ReferenceAB ();

	void load_current ();
	void measure ();
	bool tick ();
	void save ();
	void apply_range ();

	std::vector<Entry> _entries;
	int                _current = -1;
	bool               _match   = true;
	bool               _want_active = false;
	bool               _remeasure   = false;
	bool               _reload      = false;
	double             _applied_db  = 0;
	bool               _capped      = false;
	std::string        _error;

	std::shared_ptr<ARDOUR::ArtesaReference::Audio> _audio;
	std::string                                     _audio_path;

	/* results of the worker */
	std::mutex                                      _lock;
	std::shared_ptr<ARDOUR::ArtesaReference::Audio> _new_audio;
	float                                           _new_lufs;
	float                                           _new_peak;

	sigc::connection _timer;
	ArtesaJob        _job; /* last: joins the worker first */
};

class ReferenceWindow : public ArdourWindow
{
public:
	static ReferenceWindow& instance ();

private:
	ReferenceWindow ();

	void changed ();
	bool tick ();
	void add ();
	void remove ();
	void row_changed ();
	void range_changed ();

	struct Cols : public Gtk::TreeModelColumnRecord {
		Cols () { add (name); add (lufs); add (length); add (index); }
		Gtk::TreeModelColumn<std::string> name, lufs, length;
		Gtk::TreeModelColumn<int>         index;
	};

	Cols                         _cols;
	Glib::RefPtr<Gtk::ListStore> _store;
	Gtk::TreeView                _view;
	Gtk::Button                  _add, _remove;
	ArdourWidgets::ArdourButton  _a, _b;
	Gtk::CheckButton             _match, _follow;
	Gtk::Button                  _reset;
	Gtk::Label                   _levels;
	Gtk::SpinButton              _trim, _start, _end;
	Gtk::HScale                  _pos;
	Gtk::Label                   _status;
	bool                         _ignore;
};
