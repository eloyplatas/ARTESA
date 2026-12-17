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
#include <ytkmm/checkbutton.h>
#include <ytkmm/comboboxtext.h>
#include <ytkmm/label.h>
#include <ytkmm/progressbar.h>

#include "ai/stem_separator.h"

#include "ardour_dialog.h"
#include "artesa_job.h"

namespace ARDOUR {
	class Trigger;
	class AudioRegion;
}

/** Artesa: Region > Separate Stems... (Demucs v4, and the RoFormer / MDX23C models
 * prepared on this machine, via ONNX Runtime, CPU or GPU).
 * Separation runs on a worker thread; the stems are imported as new tracks
 * aligned with the region and put in a route group. */
class StemSeparationDialog : public ArdourDialog
{
public:
	StemSeparationDialog (std::shared_ptr<ARDOUR::AudioRegion>, ARDOUR::Session*, bool visible = true);
	~StemSeparationDialog ();

	/* Artesa remote control (MCP): the same work without the window.
	 * `done` is called on the GUI thread when the job ends. */
	typedef std::function<void (bool ok, std::string const& message)> RemoteDone;
	bool   remote_separate (std::string const& model_id, std::vector<std::string> const& stems, std::string const& device,
	                        int mute_original, RemoteDone done, std::string& error);
	bool   remote_get_model (std::string const& model_id, RemoteDone done, std::string& error);
	double remote_progress () const;

	/** Artesa: separate a clip of the cue page; each stem goes to the same
	 * slot of a new track, with the clip's launch settings. */
	void set_clip_source (std::shared_ptr<ARDOUR::Trigger>);
	void   remote_cancel () { _runner.cancel (); }

	/** Load ONNX Runtime and apply the AI preferences (models folder). Safe to call often. */
	static bool ensure_runtime ();

protected:
	void on_response (int);
	bool on_delete_event (GdkEventAny*);

private:
	enum Job { None, DownloadRuntime, DownloadModel, PrepareModel, Separate };

	void model_changed ();
	void rebuild_stems ();
	void update_state ();
	void download_runtime (bool gpu);
	void download_model ();
	void start_separation ();
	void cancel_or_close ();
	void job_finished (bool ok, std::string const& err);
	void import_stems ();

	ArtesaAI::ModelInfo const* model () const;

	std::shared_ptr<ARDOUR::AudioRegion> _region;

	Gtk::Label        _region_label;
	Gtk::Label        _runtime_label;
	Gtk::HBox         _runtime_buttons;
	Gtk::Button       _btn_runtime_cpu;
	Gtk::Button       _btn_runtime_gpu;
	Gtk::ComboBoxText _model_combo;
	Gtk::Label        _model_label;
	Gtk::Button       _btn_model_download;
	Gtk::HBox         _stems_box;
	std::vector<Gtk::CheckButton*> _stem_buttons;
	Gtk::ComboBoxText _device_combo;
	Gtk::CheckButton  _mute_original;
	Gtk::ProgressBar  _progress;
	Gtk::Label        _status;
	Gtk::Button*      _btn_close;
	Gtk::Button*      _btn_separate;

	/* worker */
	Job                      _job;
	std::mutex               _result_lock;
	ArtesaAI::SeparationResult _result;
	std::vector<std::string> _wanted;
	ArtesaAI::Planar         _input;
	int                      _rate;
	RemoteDone               _remote_done;
	std::shared_ptr<ARDOUR::Trigger> _clip_source;
	ArtesaJob                _runner; /* last: joins the worker before the rest goes */
};

#include "option_editor.h"

/** Artesa: Preferences > AI: ONNX Runtime status (version, devices, library)
 * and the installed models. */
class AIStatusPanel : public OptionEditorComponent
{
public:
	AIStatusPanel ();

	void parameter_changed (std::string const&) {}
	void set_state_from_config () { update (); }
	void add_to_page (OptionEditorPage*);
	Gtk::Widget& tip_widget () { return _label; }

private:
	void update ();
	Gtk::VBox  _box;
	Gtk::Label _label;
	Gtk::Button _refresh;
};
