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

#include <ytkmm/adjustment.h>
#include <ytkmm/box.h>
#include <ytkmm/button.h>
#include <ytkmm/comboboxtext.h>
#include <ytkmm/filechooserbutton.h>
#include <ytkmm/label.h>
#include <ytkmm/progressbar.h>
#include <ytkmm/scrolledwindow.h>
#include <ytkmm/spinbutton.h>
#include <ytkmm/textview.h>

#include "ai/mastering.h"

#include "ardour_dialog.h"
#include "artesa_job.h"

namespace ARDOUR {
	class AudioRegion;
}

/** Artesa: Region > Master to Reference... ITO-Master (Sony Research,
 * non-commercial) predicts the settings of a mastering chain (EQ,
 * saturation, three-band compressor, gain, width, limiter) that make the
 * region sound like a reference track; Artesa runs the chain and replaces
 * the region (undoable; the original files stay on disk). The settings are
 * shown afterwards. */
class ReferenceMasterDialog : public ArdourDialog
{
public:
	ReferenceMasterDialog (std::shared_ptr<ARDOUR::AudioRegion>, ARDOUR::Session*, bool visible = true);
	~ReferenceMasterDialog ();

	/* Artesa remote control (MCP) */
	typedef std::function<void (bool ok, std::string const& message)> RemoteDone;
	struct RemoteOptions {
		std::string                         reference_path;
		std::shared_ptr<ARDOUR::AudioRegion> reference_region;
		std::string                         loudness; ///< "model", "reference", "target", "none" ("" = as in the dialog)
		std::optional<double>               target_lufs, analysis_seconds;
		std::string                         device;
	};
	bool   remote_master (RemoteOptions const&, RemoteDone, std::string& error);
	bool   remote_prepare (RemoteDone, std::string& error);
	double remote_progress () const;
	void   remote_cancel () { _runner.cancel (); }
	std::string last_settings_json () const { return _settings_json; }

	static bool installed ();

protected:
	void on_response (int);
	bool on_delete_event (GdkEventAny*);

private:
	enum Job { None, Prepare, Master };

	void update_state ();
	void prepare_model ();
	void start ();
	void cancel_or_close ();
	void job_finished (bool ok, std::string const& err);
	bool apply (std::string& report);

	std::shared_ptr<ARDOUR::AudioRegion> _region;

	Gtk::Label             _region_label;
	Gtk::Label             _engine_label;
	Gtk::Label             _model_label;
	Gtk::Button            _btn_prepare;
	Gtk::FileChooserButton _reference;
	Gtk::ComboBoxText      _loudness;
	Gtk::Adjustment        _target;
	Gtk::Adjustment        _analysis;
	Gtk::ComboBoxText      _device_combo;
	Gtk::ProgressBar       _progress;
	Gtk::Label             _status;
	Gtk::ScrolledWindow    _settings_scroll;
	Gtk::TextView          _settings;
	Gtk::Button*           _btn_close;
	Gtk::Button*           _btn_master;

	Job                       _job;
	ArtesaAI::Planar          _input, _ref;
	double                    _rate, _ref_rate;
	std::string               _ref_name;
	std::mutex                _result_lock;
	ArtesaAI::MasteringResult _result;
	std::string               _settings_json;
	std::shared_ptr<ARDOUR::AudioRegion> _remote_ref_region;
	std::string               _remote_ref_path;
	RemoteDone                _remote_done;
	ArtesaJob                 _runner; /* last */
};
