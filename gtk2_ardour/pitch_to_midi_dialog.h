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
#include <optional>
#include <string>
#include <vector>

#include <ytkmm/adjustment.h>
#include <ytkmm/box.h>
#include <ytkmm/button.h>
#include <ytkmm/checkbutton.h>
#include <ytkmm/comboboxtext.h>
#include <ytkmm/label.h>
#include <ytkmm/progressbar.h>
#include <ytkmm/spinbutton.h>

#include "ai/pitch.h"

#include "ardour_dialog.h"
#include "artesa_job.h"

namespace ARDOUR {
	class AudioRegion;
	class MidiTrack;
}

/** Artesa: Region > Audio to MIDI (Pitch)... FCPE finds the pitch of a
 * monophonic part (voice, bass, a lead), the notes go to a new MIDI track
 * under the region's track, with velocities from the level and, optionally,
 * pitch bend. Undoable (the new track stays). */
class PitchToMidiDialog : public ArdourDialog
{
public:
	PitchToMidiDialog (std::shared_ptr<ARDOUR::AudioRegion>, ARDOUR::Session*, bool visible = true);
	~PitchToMidiDialog ();

	/* Artesa remote control (MCP) */
	typedef std::function<void (bool ok, std::string const& message)> RemoteDone;
	struct RemoteOptions {
		RemoteOptions () : bends (-1) {}
		std::optional<double> confidence, min_note_ms, split_cents, gate_db, onset_db, low_hz, high_hz;
		int         bends; ///< -1: as in the dialog
		std::string device;
	};
	bool   remote_convert (RemoteOptions const&, RemoteDone, std::string& error);
	bool   remote_prepare (RemoteDone, std::string& error);
	double remote_progress () const;
	void   remote_cancel () { _runner.cancel (); }

	static bool installed ();

protected:
	void on_response (int);
	bool on_delete_event (GdkEventAny*);

private:
	enum Job { None, Prepare, Convert };

	void update_state ();
	void prepare_model ();
	void start ();
	void cancel_or_close ();
	void job_finished (bool ok, std::string const& err);
	bool make_midi (std::string& report);
	ArtesaAI::PitchOptions options () const;

	std::shared_ptr<ARDOUR::AudioRegion> _region;

	Gtk::Label        _region_label;
	Gtk::Label        _engine_label;
	Gtk::Label        _model_label;
	Gtk::Button       _btn_prepare;
	Gtk::ComboBoxText _device_combo;
	Gtk::Adjustment   _confidence;
	Gtk::Adjustment   _min_note;
	Gtk::Adjustment   _split;
	Gtk::Adjustment   _gate;
	Gtk::Adjustment   _onset;
	Gtk::Adjustment   _low;
	Gtk::Adjustment   _high;
	Gtk::CheckButton  _bends;
	Gtk::ProgressBar  _progress;
	Gtk::Label        _status;
	Gtk::Button*      _btn_close;
	Gtk::Button*      _btn_convert;

	Job                    _job;
	ArtesaAI::Planar       _input;
	double                 _rate;
	std::mutex             _result_lock;
	ArtesaAI::PitchTrack   _track;
	std::string            _device_used;
	RemoteDone             _remote_done;
	ArtesaJob              _runner; /* last: joins the worker first */

	static ArtesaAI::PitchOptions _last;
};
