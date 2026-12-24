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
#include <string>
#include <vector>

#include <ytkmm/box.h>
#include <ytkmm/button.h>
#include <ytkmm/checkbutton.h>
#include <ytkmm/comboboxtext.h>
#include <ytkmm/entry.h>
#include <ytkmm/label.h>
#include <ytkmm/liststore.h>
#include <ytkmm/progressbar.h>
#include <ytkmm/radiobutton.h>
#include <ytkmm/spinbutton.h>
#include <ytkmm/treeview.h>

#include "ardour_window.h"
#include "artesa_job.h"

namespace ARDOUR {
	class AudioRegion;
	class Route;
	class Session;
}

/** Artesa: measure the loudness of regions, tracks or audio files, and bring
 * them to a value or to the loudness of one of them. */
namespace ArtesaLoudness {

enum Measure { Audio, Output };          ///< tracks: before the plugins (regions and trim), or all they put out
enum Apply { ToRegions, ToTrim, ToFader }; ///< tracks

struct Item {
	/* one of these */
	std::weak_ptr<ARDOUR::AudioRegion> region;
	std::weak_ptr<ARDOUR::Route>       route;
	std::string                        path;

	std::string name;
	bool        use      = true;
	bool        measured = false;
	double      lufs     = -200;  ///< integrated
	double      dbtp     = -200;
	std::string note;             ///< about the measurement
	std::string error;

	double      gain   = 0;       ///< dB, by plan()
	bool        capped = false;   ///< the peak does not allow the whole gain
	std::string result;           ///< file written, or what went wrong when applying
	bool        failed = false;

	enum Kind { IsRegion, IsTrack, IsFile } kind = IsFile;
	bool silent () const { return lufs <= -199; }
};

struct Options {
	double      target    = -14;
	int         like      = -1;    ///< index of the item whose loudness is the target
	double      ceiling   = -1;    ///< dBTP
	bool        respect   = true;  ///< never go over the ceiling, even if the loudness is not reached
	bool        same_gain = false; ///< the loudest reaches the target; the balance is kept
	Measure     measure   = Audio;
	Apply       apply     = ToRegions;
	std::string folder;            ///< of the copies of files; empty: next to each one
	std::string suffix;            ///< of their names; empty: the target
};

/** which gain each needs */
void plan (std::vector<Item>&, Options const&);

/** the highest target that all can reach without going over the ceiling (-200: none measured) */
double reachable (std::vector<Item> const&, double ceiling);

/** any thread but one with realtime duties; not for Output */
bool measure (Item&, std::function<bool (double)> const& progress);

/** GUI thread: apply the plan. What undoes it goes to `undo`. */
void apply (std::vector<Item>&, Options const&, std::vector<std::function<void ()> >& undo, std::function<bool (double)> const& progress);

} // namespace ArtesaLoudness

class LoudnessWindow : public ArdourWindow
{
public:
	static LoudnessWindow& instance ();

	void open_regions (); ///< with the selected regions
	void open_tracks ();  ///< with the selected tracks

private:
	LoudnessWindow ();

	void session_going_away ();
	void add_files ();
	void set_items (std::vector<ArtesaLoudness::Item> const&, bool append);
	void analyze ();
	void analyzed ();
	void refresh ();       ///< plan again, and show it
	void rebuild ();       ///< the list, from the items
	void do_apply ();
	void revert ();
	void busy (bool);
	ArtesaLoudness::Options options () const;
	ArtesaLoudness::Item::Kind kind () const;

	struct Cols : public Gtk::TreeModelColumnRecord {
		Cols () { add (use); add (name); add (lufs); add (dbtp); add (gain); add (after); add (peak); add (note); }
		Gtk::TreeModelColumn<bool>        use;
		Gtk::TreeModelColumn<std::string> name, lufs, dbtp, gain, after, peak, note;
	};

	std::vector<ArtesaLoudness::Item>  _items;
	std::vector<std::function<void ()> > _undo;
	std::unique_ptr<ArtesaJob>         _job;
	bool                               _ignore;
	bool                               _busy;
	bool                               _stop; ///< cancel an analysis that runs in the GUI thread

	Cols                         _cols;
	Glib::RefPtr<Gtk::ListStore> _store;
	Gtk::TreeView                _view;
	Gtk::Button                  _from_regions, _from_tracks, _from_files, _again;
	Gtk::HBox                    _track_box, _file_box;
	Gtk::VBox                    _controls;
	Gtk::ComboBoxText            _measure, _apply_to, _like, _policy;
	Gtk::RadioButtonGroup        _group;
	Gtk::RadioButton             _to_value, _to_like;
	Gtk::SpinButton              _target, _ceiling;
	Gtk::CheckButton             _same_gain;
	Gtk::Label                   _reach;
	Gtk::Button                  _use_reach;
	Gtk::Entry                   _folder, _suffix;
	Gtk::Button                  _browse;
	Gtk::ProgressBar             _bar;
	Gtk::Button                  _cancel, _revert, _go;
};
