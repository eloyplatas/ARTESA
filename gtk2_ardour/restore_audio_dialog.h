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

#include <ytkmm/adjustment.h>
#include <ytkmm/box.h>
#include <ytkmm/button.h>
#include <ytkmm/checkbutton.h>
#include <ytkmm/comboboxtext.h>
#include <ytkmm/label.h>
#include <ytkmm/progressbar.h>
#include <ytkmm/table.h>

#include "restore/restore.h"

#include "ardour_dialog.h"
#include "artesa_job.h"

namespace ARDOUR {
	class AudioRegion;
}

/** Artesa: Region > Restore Audio...
 *
 * Offline restoration of the selected audio regions (libartesa_restore):
 * DC, de-clip, de-click, de-crackle, de-hum, de-plosive, de-wind, de-hiss,
 * de-wow, in that order. The result replaces each region as a normal,
 * undoable region operation (new sources; the originals stay on disk).
 * Preview plays a few seconds as original, restored, or only what is
 * removed. */
class RestoreAudioDialog : public ArdourDialog
{
public:
	RestoreAudioDialog (std::vector<std::shared_ptr<ARDOUR::AudioRegion> > const&, ARDOUR::Session*, bool visible = true);
	~RestoreAudioDialog ();

	/* Artesa remote control (MCP): the same work without the window.
	 * `done` is called on the GUI thread when the job ends. */
	typedef std::function<void (bool ok, std::string const& message)> RemoteDone;
	bool   remote_apply (ArtesaRestore::ChainSettings const&, std::vector<std::pair<std::string, double> > const& ai_models,
	                     RemoteDone done, std::string& error);
	bool   remote_prepare (std::string const& ai_model, RemoteDone done, std::string& error);
	double remote_progress () const;
	void   remote_cancel () { _runner.cancel (); }

protected:
	void on_response (int);
	bool on_delete_event (GdkEventAny*);

private:
	enum Job { None, Preview, Apply, Prepare };
	enum PreviewKind { PreviewOriginal, PreviewRestored, PreviewRemoved };

	struct Slider {
		Gtk::Adjustment* adj;
		Gtk::Widget*     widget;
	};

	void build ();

	/* AI models (libartesa_ai): one row each, a variant to choose where
	 * there are several, prepared once on this machine (prepare.py) */
	struct AIRow {
		Gtk::CheckButton*        check;
		Gtk::ComboBoxText*       variant;
		std::vector<std::string> ids;
		Gtk::Label*              state;
		Gtk::Button*             prepare;
		Slider                   mix;
	};
	struct AISettings {
		bool   on[3]      = { false, false, false };
		int    variant[3] = { 0, 0, 0 };
		double mix[3]     = { 100, 100, 100 };
	};
	void        add_ai_row (std::string const& title, std::string const& tip, std::vector<std::string> const& ids,
	                        std::vector<std::string> const& variants);
	std::string ai_id (size_t row) const;
	void        ai_update_state ();
	void        prepare_model (size_t row);
	ArtesaRestore::ChainSettings chain_settings ();
	Gtk::CheckButton* module_row (std::string const& title, std::string const& tip, Gtk::HBox*& params);
	Slider slider (Gtk::HBox* box, std::string const& label, double lo, double hi, double step, int digits, double val, std::string const& unit = "");

	void settings_from_ui ();
	void update_state ();
	void learn_profile ();
	void preview (PreviewKind);
	void stop_preview ();
	void start_apply ();
	void cancel_or_close ();
	void job_finished (bool ok, std::string const& err);
	void apply_results ();

	std::shared_ptr<ARDOUR::AudioRegion> region_for_preview () const;
	bool read_region (std::shared_ptr<ARDOUR::AudioRegion> const&, ARDOUR::samplepos_t offset, ARDOUR::samplecnt_t len, ArtesaRestore::Planar&) const;
	std::string write_temp_wav (ArtesaRestore::Planar const&, double rate, std::string const& tag);
	void audition_file (std::string const& path, ARDOUR::samplepos_t pos);

	std::vector<std::shared_ptr<ARDOUR::AudioRegion> > _regions;

	/* settings kept between uses (this run of Artesa) */
	static ArtesaRestore::ChainSettings _settings;
	static AISettings                   _ai_settings;
	std::vector<AIRow>                  _ai;
	std::shared_ptr<std::string>        _ai_error;

	Gtk::Label _region_label;
	Gtk::Table _table;
	int        _row;
	bool       _building; ///< no state updates while the widgets are being made

	Gtk::CheckButton* _c_dc;
	Gtk::CheckButton* _c_clip;    Slider _clip_thr; Gtk::ComboBoxText _clip_quality;
	Gtk::CheckButton* _c_click;   Slider _click_sens, _click_len; Gtk::CheckButton _click_link, _click_protect;
	Gtk::CheckButton* _c_crackle; Slider _crackle_sens; Gtk::CheckButton _crackle_protect;
	Gtk::CheckButton* _c_hum;     Gtk::ComboBoxText _hum_base; Slider _hum_custom, _hum_harm, _hum_depth, _hum_width;
	                              Gtk::ComboBoxText _hum_mode; Gtk::CheckButton _hum_odd, _hum_adaptive;
	Gtk::CheckButton* _c_plosive; Slider _plos_sens, _plos_xover, _plos_red;
	Gtk::CheckButton* _c_wind;    Slider _wind_sens, _wind_cut;
	Gtk::CheckButton* _c_hiss;    Gtk::ComboBoxText _hiss_noise; Slider _hiss_red, _hiss_sens, _hiss_smooth;
	                              Gtk::Button _hiss_learn; Gtk::Label _hiss_profile_label;
	Gtk::CheckButton* _c_wow;     Slider _wow_amount; Gtk::CheckButton _wow_flutter;

	Gtk::Button      _btn_prev_orig, _btn_prev_rest, _btn_prev_diff, _btn_prev_stop;
	Gtk::Label       _preview_label;
	Gtk::ProgressBar _progress;
	Gtk::Label       _status;
	Gtk::Button*     _btn_close;
	Gtk::Button*     _btn_apply;

	/* preview cache: excerpt + its restored version for the current settings */
	ArtesaRestore::Planar _prev_in, _prev_out;
	ARDOUR::samplepos_t   _prev_pos;   ///< timeline position of the excerpt
	double                _prev_rate;
	bool                  _prev_valid;
	PreviewKind           _prev_want;
	std::vector<std::string> _temp_files;

	/* worker */
	Job                   _job;
	std::mutex            _lock;
	std::vector<ArtesaRestore::Planar> _work_audio; ///< per region (apply)
	std::vector<double>   _work_rate;
	std::vector<std::string> _reports;
	/* remote control */
	bool                                       _visible;
	bool                                       _remote;
	ArtesaRestore::ChainSettings               _remote_cs;
	std::vector<std::pair<std::string, double> > _remote_ai;
	RemoteDone                                 _remote_done;

	ArtesaJob             _runner; /* last: joins the worker first */
};
