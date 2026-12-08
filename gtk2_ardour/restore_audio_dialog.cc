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
#include <cstring>

#include <csignal>
#include <deque>
#include <sys/wait.h>
#include <unistd.h>

#include <sndfile.h>

#include <glib/gstdio.h>
#include <glibmm/fileutils.h>
#include <glibmm/miscutils.h>

#include <ytkmm/alignment.h>
#include <ytkmm/frame.h>
#include <ytkmm/scale.h>
#include <ytkmm/scrolledwindow.h>
#include <ytkmm/stock.h>

#include "pbd/compose.h"
#include "pbd/file_utils.h"
#include "pbd/error.h"
#include "pbd/property_list.h"
#include "pbd/stateful_diff_command.h"

#include "ardour/audiofilesource.h"
#include "ardour/audioregion.h"
#include "ardour/audiosource.h"
#include "ardour/filesystem_paths.h"
#include "ardour/filter.h"
#include "ardour/rc_configuration.h"
#include "ardour/playlist.h"
#include "ardour/region_factory.h"
#include "ardour/session.h"
#include "ardour/source_factory.h"
#include "ardour/srcfilesource.h"

#include "ai/models.h"
#include "ai/restorer.h"
#include "ai/runtime.h"

#include "widgets/tooltips.h"

#include "public_editor.h"
#include "restore_audio_dialog.h"
#include "selection.h"
#include "time_selection.h"

#include "pbd/i18n.h"

using namespace ARDOUR;
using namespace ArtesaRestore;
using std::string;

ChainSettings                  RestoreAudioDialog::_settings;
RestoreAudioDialog::AISettings RestoreAudioDialog::_ai_settings;

namespace {

/** Writes precomputed audio as the new sources of a region, so the
 * replacement goes through Ardour's normal region-filter path. */
class RestoreFilter : public ARDOUR::Filter
{
public:
	RestoreFilter (Session& s, Planar const& data)
		: Filter (s)
		, _data (data)
	{
	}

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
				if ((samplecnt_t)ch.size () < pos + cnt) {
					return -1;
				}
				if (asrc->write (const_cast<float*> (ch.data ()) + pos, cnt) != cnt) {
					return -1;
				}
			}
		}
		return finish (region, nsrcs);
	}

private:
	Planar const& _data;
};

string
secs1 (double s)
{
	char buf[32];
	snprintf (buf, sizeof (buf), "%.1f", s);
	return buf;
}

double
source_rate (std::shared_ptr<AudioRegion> const& r)
{
	return r->audio_source () ? (double)r->audio_source ()->sample_rate () : 48000.0;
}

} // namespace

/* ****************************************************************************/

RestoreAudioDialog::RestoreAudioDialog (std::vector<std::shared_ptr<AudioRegion> > const& regions, Session* s)
	: ArdourDialog (_("Restore Audio"))
	, _regions (regions)
	, _table (1, 2, false)
	, _row (0)
	, _building (true)
	, _click_link (_("Link channels"))
	, _click_protect (_("Protect transients"))
	, _crackle_protect (_("Protect transients"))
	, _hum_odd (_("Odd only"))
	, _hum_adaptive (_("Follow drift"))
	, _hiss_learn (_("Learn from range"))
	, _wow_flutter (_("Include flutter"))
	, _btn_prev_orig (_("Original"))
	, _btn_prev_rest (_("Restored"))
	, _btn_prev_diff (_("Removed only"))
	, _btn_prev_stop (_("Stop"))
	, _prev_pos (0)
	, _prev_rate (48000)
	, _prev_valid (false)
	, _prev_want (PreviewRestored)
	, _job (None)
{
	set_session (s);
	build ();
	_building = false;
	update_state ();
}

RestoreAudioDialog::~RestoreAudioDialog ()
{
	_runner.cancel ();
	if (_session) {
		_session->cancel_audition ();
	}
	for (auto const& f : _temp_files) {
		g_unlink (f.c_str ());
	}
}

Gtk::CheckButton*
RestoreAudioDialog::module_row (string const& title, string const& tip, Gtk::HBox*& params)
{
	Gtk::CheckButton* c = Gtk::manage (new Gtk::CheckButton);
	Gtk::Label*       l = Gtk::manage (new Gtk::Label);
	l->set_markup (string_compose ("<b>%1</b>", Glib::Markup::escape_text (title)));
	c->add (*l);
	ArdourWidgets::set_tooltip (*c, tip);
	params = Gtk::manage (new Gtk::HBox (false, 12));
	_table.resize (_row + 1, 2);
	_table.attach (*c, 0, 1, _row, _row + 1, Gtk::FILL, Gtk::SHRINK, 4, 3);
	_table.attach (*params, 1, 2, _row, _row + 1, Gtk::FILL | Gtk::EXPAND, Gtk::SHRINK, 4, 3);
	++_row;
	c->signal_toggled ().connect (sigc::mem_fun (*this, &RestoreAudioDialog::update_state));
	return c;
}

RestoreAudioDialog::Slider
RestoreAudioDialog::slider (Gtk::HBox* box, string const& label, double lo, double hi, double step, int digits, double val, string const& unit)
{
	Gtk::HBox*       h = Gtk::manage (new Gtk::HBox (false, 4));
	Gtk::Label*      l = Gtk::manage (new Gtk::Label (unit.empty () ? label : string_compose ("%1 (%2)", label, unit)));
	Gtk::Adjustment* a = Gtk::manage (new Gtk::Adjustment (val, lo, hi, step, step * 10, 0));
	Gtk::HScale*     s = Gtk::manage (new Gtk::HScale (*a));
	s->set_digits (digits);
	s->set_value_pos (Gtk::POS_RIGHT);
	s->set_size_request (120, -1);
	h->pack_start (*l, false, false);
	h->pack_start (*s, false, false);
	box->pack_start (*h, false, false);
	a->signal_value_changed ().connect ([this] () { _prev_valid = false; });
	return Slider{ a, h };
}

void
RestoreAudioDialog::build ()
{
	ChainSettings const& cs = _settings;
	Gtk::HBox* p;
	Gtk::HBox* p2;

	if (_regions.size () == 1) {
		auto const& r = _regions.front ();
		_region_label.set_markup (string_compose (_("Region <b>%1</b>: %2 channel(s), %3 s at %4 Hz"),
		                                          Glib::Markup::escape_text (r->name ()), r->n_channels (),
		                                          (int)(r->length_samples () / source_rate (r)), (int)source_rate (r)));
	} else {
		_region_label.set_markup (string_compose (_("<b>%1 regions</b> (each one is restored with the same settings)"), _regions.size ()));
	}
	_region_label.set_alignment (0, 0.5);

	_c_dc = module_row (_("DC / subsonic"), _("Removes DC offset and content below 5 Hz."), p);
	_c_dc->set_active (cs.dc);

	_c_clip = module_row (_("De-clip"), _("Rebuilds the waveform where it was flattened by clipping (A-SPADE). "
	                                     "Only the clipped samples change; the result can go above 0 dBFS."), p);
	_clip_thr = slider (p, _("Threshold"), 0, 6, 0.1, 1, cs.clip.threshold_db, _("dB below peak, 0 = auto"));
	_clip_quality.append_text (_("Fast"));
	_clip_quality.append_text (_("Normal"));
	_clip_quality.append_text (_("High"));
	_clip_quality.set_active (cs.clip.quality);
	p->pack_start (_clip_quality, false, false);
	_c_clip->set_active (cs.declip);

	_c_click = module_row (_("De-click / pop"), _("Finds clicks and pops with an autoregressive model and rebuilds them from the "
	                                             "surrounding audio. Percussive hits are left alone."), p);
	_click_sens = slider (p, _("Sensitivity"), 1, 10, 0.5, 1, cs.click.sensitivity);
	_click_len  = slider (p, _("Max. length"), 0.2, 20, 0.1, 1, cs.click.max_len_ms, "ms");
	_click_link.set_active (cs.click.link_channels);
	_click_protect.set_active (cs.click.protect_transients);
	p->pack_start (_click_link, false, false);
	p->pack_start (_click_protect, false, false);
	_c_click->set_active (cs.declick);

	_c_crackle = module_row (_("De-crackle"), _("Removes dense micro-clicks (vinyl and shellac crackle)."), p);
	_crackle_sens = slider (p, _("Sensitivity"), 1, 10, 0.5, 1, cs.crackle.sensitivity);
	_crackle_protect.set_active (cs.crackle.protect_transients);
	p->pack_start (_crackle_protect, false, false);
	_c_crackle->set_active (cs.decrackle);

	_c_hum = module_row (_("De-hum"), _("Finds the mains hum (50/60 Hz and harmonics), follows its drift and removes only "
	                                   "the harmonics that are present. Subtraction leaves music at the same frequencies "
	                                   "(a kick at 50 Hz) untouched; notches are for hum whose level changes quickly."), p);
	{
		Gtk::VBox* v = Gtk::manage (new Gtk::VBox (false, 2));
		p->pack_start (*v, false, false);
		p  = Gtk::manage (new Gtk::HBox (false, 12));
		p2 = Gtk::manage (new Gtk::HBox (false, 12));
		v->pack_start (*p, false, false);
		v->pack_start (*p2, false, false);
	}
	_hum_base.append_text (_("Auto (50/60 Hz)"));
	_hum_base.append_text ("50 Hz");
	_hum_base.append_text ("60 Hz");
	_hum_base.append_text (_("Custom"));
	_hum_base.set_active ((int)cs.hum.base);
	p->pack_start (_hum_base, false, false);
	_hum_custom = slider (p, _("Custom"), 20, 400, 0.1, 1, cs.hum.custom_hz, "Hz");
	_hum_harm   = slider (p, _("Harmonics"), 1, 40, 1, 0, cs.hum.harmonics);
	_hum_odd.set_active (cs.hum.odd_only);
	p->pack_start (_hum_odd, false, false);
	_hum_mode.append_text (_("Subtraction"));
	_hum_mode.append_text (_("Notches"));
	_hum_mode.set_active (cs.hum.subtract ? 0 : 1);
	p2->pack_start (_hum_mode, false, false);
	_hum_depth = slider (p2, _("Depth"), 6, 60, 1, 0, cs.hum.depth_db, "dB");
	_hum_width = slider (p2, _("Notch width"), 0.3, 10, 0.1, 1, cs.hum.width_hz, "Hz");
	_hum_adaptive.set_active (cs.hum.adaptive);
	p2->pack_start (_hum_adaptive, false, false);
	_c_hum->set_active (cs.dehum);

	ArtesaAI::Models::set_dir (Config->get_ai_models_dir ());
	add_ai_row (_("AI voice isolation"),
	            _("Inworld Voice Isolator v1 (Apache-2.0): keeps the foreground voice and removes noise, music and "
	              "background talkers. For dialogue and vocal takes. Prepared once on this machine (needs Python 3)."),
	            { "voice-isolator" }, {});
	add_ai_row (_("AI music denoise"),
	            _("Mel-Band RoFormer by aufr33 (MIT): removes broadband noise from music. The aggressive model removes more "
	              "and can dull the top end. Prepared once on this machine (needs Python 3)."),
	            { "denoise", "denoise-aggr" }, { _("Normal"), _("Aggressive") });
	add_ai_row (_("AI de-reverb"),
	            _("RoFormer models by anvuew (GPL-3.0): remove reverb and keep the dry sound. 'Voice in a room' is trained "
	              "on voices recorded in rooms. Prepared once on this machine (needs Python 3)."),
	            { "dereverb", "dereverb-room" }, { _("Music and voice"), _("Voice in a room") });

	_c_plosive = module_row (_("De-plosive"), _("Softens p/b pops in voice recordings: ducks the low band when an unpitched burst suddenly dominates. "
	                                           "Meant for voice; on a full mix it can also soften kicks."), p);
	_plos_sens  = slider (p, _("Sensitivity"), 1, 10, 0.5, 1, cs.plosive.sensitivity);
	_plos_xover = slider (p, _("Crossover"), 60, 400, 5, 0, cs.plosive.crossover, "Hz");
	_plos_red   = slider (p, _("Max. reduction"), 3, 40, 1, 0, cs.plosive.max_reduction, "dB");
	_c_plosive->set_active (cs.deplosive);

	_c_wind = module_row (_("De-wind"), _("Adaptive high-pass that rises only while wind or handling rumble is present (unpitched low end). "
	                                     "Meant for voice and location recordings; on a bass-heavy mix it can thin out the bass."), p);
	_wind_sens = slider (p, _("Sensitivity"), 1, 10, 0.5, 1, cs.wind.sensitivity);
	_wind_cut  = slider (p, _("Max. cut-off"), 60, 600, 5, 0, cs.wind.max_cutoff, "Hz");
	_c_wind->set_active (cs.dewind);

	_c_hiss = module_row (_("De-hiss / noise"), _("Broadband noise reduction (OM-LSA). Automatic profile: estimated from the "
	                                             "quietest moments of each frequency. Learned: from a range with noise alone "
	                                             "(select it with the Range tool and press Learn). Adaptive: for noise that changes."), p);
	{
		Gtk::VBox* v = Gtk::manage (new Gtk::VBox (false, 2));
		p->pack_start (*v, false, false);
		p  = Gtk::manage (new Gtk::HBox (false, 12));
		p2 = Gtk::manage (new Gtk::HBox (false, 12));
		v->pack_start (*p, false, false);
		v->pack_start (*p2, false, false);
	}
	_hiss_noise.append_text (_("Automatic profile"));
	_hiss_noise.append_text (_("Learned profile"));
	_hiss_noise.append_text (_("Adaptive"));
	_hiss_noise.set_active ((int)cs.hiss.noise);
	p->pack_start (_hiss_noise, false, false);
	p->pack_start (_hiss_learn, false, false);
	p->pack_start (_hiss_profile_label, false, false);
	_hiss_red    = slider (p2, _("Reduction"), 1, 40, 0.5, 1, cs.hiss.reduction_db, "dB");
	_hiss_sens   = slider (p2, _("Sensitivity"), -6, 12, 0.5, 1, cs.hiss.sensitivity_db, "dB");
	_hiss_smooth = slider (p2, _("Smoothing"), 0, 1, 0.05, 2, cs.hiss.smoothing);
	_hiss_learn.signal_clicked ().connect (sigc::mem_fun (*this, &RestoreAudioDialog::learn_profile));
	_c_hiss->set_active (cs.dehiss);

	_c_wow = module_row (_("De-wow"), _("Measures speed variations of tape or vinyl (all partials moving together) and "
	                                   "resamples to undo them. Not for solo voices with vibrato."), p);
	_wow_amount = slider (p, _("Amount"), 0, 100, 5, 0, cs.wow.amount * 100, "%");
	_wow_flutter.set_active (cs.wow.flutter);
	p->pack_start (_wow_flutter, false, false);
	_c_wow->set_active (cs.dewow);

	if (cs.hiss.profile.valid ()) {
		_hiss_profile_label.set_text (string_compose (_("%1 s learned"), secs1 (cs.hiss.profile.seconds)));
	}

	/* anything that changes the result invalidates the preview */
	auto inval = [this] () { _prev_valid = false; update_state (); };
	for (Gtk::ComboBoxText* c : { &_clip_quality, &_hum_base, &_hum_mode, &_hiss_noise }) {
		c->signal_changed ().connect (inval);
	}
	for (Gtk::CheckButton* c : { &_click_link, &_click_protect, &_crackle_protect, &_hum_odd, &_hum_adaptive, &_wow_flutter }) {
		c->signal_toggled ().connect (inval);
	}

	/* preview */
	Gtk::HBox* pv = Gtk::manage (new Gtk::HBox (false, 6));
	Gtk::Label* pl = Gtk::manage (new Gtk::Label (_("Preview:")));
	pv->pack_start (*pl, false, false);
	pv->pack_start (_btn_prev_orig, false, false);
	pv->pack_start (_btn_prev_rest, false, false);
	pv->pack_start (_btn_prev_diff, false, false);
	pv->pack_start (_btn_prev_stop, false, false);
	pv->pack_start (_preview_label, false, false);
	_preview_label.set_text (_("10 s from the playhead (or the region start)"));
	_btn_prev_orig.signal_clicked ().connect (sigc::bind (sigc::mem_fun (*this, &RestoreAudioDialog::preview), PreviewOriginal));
	_btn_prev_rest.signal_clicked ().connect (sigc::bind (sigc::mem_fun (*this, &RestoreAudioDialog::preview), PreviewRestored));
	_btn_prev_diff.signal_clicked ().connect (sigc::bind (sigc::mem_fun (*this, &RestoreAudioDialog::preview), PreviewRemoved));
	_btn_prev_stop.signal_clicked ().connect (sigc::mem_fun (*this, &RestoreAudioDialog::stop_preview));

	Gtk::Label* order = Gtk::manage (new Gtk::Label);
	order->set_markup (string_compose ("<small>%1</small>", Glib::Markup::escape_text (
		_("Modules run top to bottom. The region is replaced by the restored audio (undo restores it); the original files stay on disk."))));
	order->set_alignment (0, 0.5);
	order->set_line_wrap (true);

	_status.set_alignment (0, 0);
	_status.set_line_wrap (true);
	_status.set_selectable (true);
	_progress.set_no_show_all ();

	get_vbox ()->set_spacing (8);
	get_vbox ()->set_border_width (8);
	get_vbox ()->pack_start (_region_label, false, false);
	get_vbox ()->pack_start (_table, false, false);
	get_vbox ()->pack_start (*order, false, false);
	get_vbox ()->pack_start (*pv, false, false);
	get_vbox ()->pack_start (_progress, false, false);
	Gtk::ScrolledWindow* sw = Gtk::manage (new Gtk::ScrolledWindow);
	sw->set_policy (Gtk::POLICY_NEVER, Gtk::POLICY_AUTOMATIC);
	sw->set_size_request (-1, 90);
	sw->add (_status);
	get_vbox ()->pack_start (*sw, false, false);

	_btn_close = add_button (Gtk::Stock::CLOSE, Gtk::RESPONSE_CLOSE);
	_btn_apply = add_button (_("Restore"), Gtk::RESPONSE_OK);

	show_all ();
}

void
RestoreAudioDialog::on_response (int r)
{
	/* not ArdourDialog's default: it would hide the dialog and run the GUI
	 * loop, which deletes it while the response is still being emitted */
	if (r == Gtk::RESPONSE_OK) {
		start_apply ();
		return;
	}
	cancel_or_close ();
}

bool
RestoreAudioDialog::on_delete_event (GdkEventAny*)
{
	cancel_or_close ();
	return true;
}

void
RestoreAudioDialog::cancel_or_close ()
{
	if (_job != None) {
		_runner.cancel ();
		_status.set_text (_("Cancelling..."));
		return;
	}
	stop_preview ();
	hide ();
}

void
RestoreAudioDialog::add_ai_row (string const& title, string const& tip, std::vector<string> const& ids, std::vector<string> const& variants)
{
	size_t const k = _ai.size ();
	Gtk::HBox*   p;
	AIRow        row;
	row.check   = module_row (title, tip, p);
	row.ids     = ids;
	row.variant = 0;
	if (variants.size () > 1) {
		row.variant = Gtk::manage (new Gtk::ComboBoxText);
		for (auto const& v : variants) {
			row.variant->append_text (v);
		}
		row.variant->set_active (std::min<int> (_ai_settings.variant[k], (int)variants.size () - 1));
		p->pack_start (*row.variant, false, false);
		row.variant->signal_changed ().connect ([this] () { _prev_valid = false; ai_update_state (); update_state (); });
	}
	row.mix     = slider (p, _("Mix"), 0, 100, 5, 0, _ai_settings.mix[k], "%");
	row.state   = Gtk::manage (new Gtk::Label);
	row.prepare = Gtk::manage (new Gtk::Button (_("Prepare...")));
	row.prepare->set_no_show_all (true);
	p->pack_start (*row.state, false, false);
	p->pack_start (*row.prepare, false, false);
	row.prepare->signal_clicked ().connect (sigc::bind (sigc::mem_fun (*this, &RestoreAudioDialog::prepare_model), k));
	row.check->set_active (_ai_settings.on[k]);
	_ai.push_back (row);
	ai_update_state ();
}

string
RestoreAudioDialog::ai_id (size_t k) const
{
	AIRow const& r = _ai[k];
	int const    v = r.variant ? std::max (0, r.variant->get_active_row_number ()) : 0;
	return r.ids[std::min<size_t> ((size_t)v, r.ids.size () - 1)];
}

void
RestoreAudioDialog::ai_update_state ()
{
	for (size_t k = 0; k < _ai.size (); ++k) {
		AIRow&                           r  = _ai[k];
		string const                     id = ai_id (k);
		ArtesaAI::RestoreModelInfo       info;
		ArtesaAI::RestoreModelEntry const* e = ArtesaAI::RestoreModels::find (id);
		bool const ok = ArtesaAI::RestoreModels::installed (id, &info);
		if (ok) {
			r.state->set_markup (info.random_weights
			                         ? string_compose ("<span foreground=\"#e05050\">%1</span>", _("test export (random weights)"))
			                         : string_compose ("<small>%1 (%2)</small>", _("ready"), Glib::Markup::escape_text (info.license)));
			r.prepare->hide ();
		} else {
			r.state->set_markup (string_compose ("<small>%1</small>",
			                                     Glib::Markup::escape_text (string_compose (_("not prepared: downloads %1 once"),
			                                                                               e ? e->download : string ("?")))));
			r.prepare->show ();
		}
		if (!ok && r.check->get_active ()) {
			r.check->set_active (false);
		}
		r.check->set_sensitive (ok);
	}
}

void
RestoreAudioDialog::prepare_model (size_t k)
{
	if (_job != None) {
		return;
	}
	string const id = ai_id (k);
	string       script;
	PBD::Searchpath sp (ARDOUR::ardour_data_search_path ());
	sp.add_subdirectory_to_paths ("artesa_ai");
	if (!PBD::find_file (sp, "prepare.py", script)) {
		_status.set_text (_("Cannot find artesa_ai/prepare.py in Artesa's data folders."));
		return;
	}
	string const python = Glib::find_program_in_path ("python3");
	if (python.empty ()) {
		_status.set_text (_("Python 3 is needed to prepare the AI models: sudo apt install python3 python3-venv"));
		return;
	}
	string const out_dir = ArtesaAI::Models::dir ();
	_job = Prepare;
	_progress.show ();
	_status.set_text (string_compose (_("Preparing '%1': a Python environment of Artesa's own (once, about 1 GB), the "
	                                    "original weights, and their conversion to ONNX. This takes a while."), id));
	update_state ();

	_runner.start ([this, python, script, id, out_dir] (ArtesaJob::Progress const& p, string& err) {
		std::vector<string> argv = { python, "-u", script, "--model", id, "--out-dir", out_dir };
		GPid pid   = 0;
		int  out_fd = -1;
		try {
			Glib::spawn_async_with_pipes (string (), argv, Glib::SPAWN_DO_NOT_REAP_CHILD,
			                              [] () {
				                              setpgid (0, 0);          /* own group: cancel stops pip too */
				                              dup2 (STDOUT_FILENO, STDERR_FILENO);
			                              },
			                              &pid, 0, &out_fd, 0);
		} catch (Glib::Error const& e) {
			err = e.what ();
			return false;
		}
		FILE*              f = fdopen (out_fd, "r");
		std::deque<string> tail;
		char               line[4096];
		bool               cancelled = false;
		while (f && fgets (line, sizeof (line), f)) {
			string l (line);
			while (!l.empty () && (l.back () == '\n' || l.back () == '\r')) {
				l.pop_back ();
			}
			if (l.compare (0, 9, "PROGRESS ") == 0) {
				char*        end = 0;
				double const fr  = strtod (l.c_str () + 9, &end);
				string const txt = end && *end ? string (end + 1) : string ();
				_runner.set_text (txt);
				if (!p (fr) && !cancelled) {
					cancelled = true;
					kill (-pid, SIGTERM);
				}
			} else if (!l.empty ()) {
				tail.push_back (l);
				if (tail.size () > 12) {
					tail.pop_front ();
				}
			}
			if (!cancelled && _runner.cancel_requested ()) {
				cancelled = true;
				kill (-pid, SIGTERM);
			}
		}
		if (f) {
			fclose (f);
		}
		int status = 0;
		waitpid (pid, &status, 0);
		Glib::spawn_close_pid (pid);
		if (cancelled) {
			err = "cancelled";
			return false;
		}
		if (!WIFEXITED (status) || WEXITSTATUS (status) != 0) {
			for (auto const& t : tail) {
				err += t + "\n";
			}
			if (err.empty ()) {
				err = "prepare.py failed";
			}
			return false;
		}
		return true;
	}, sigc::mem_fun (*this, &RestoreAudioDialog::job_finished), &_progress);
}

ChainSettings
RestoreAudioDialog::chain_settings ()
{
	settings_from_ui ();
	ChainSettings cs = _settings;
	std::vector<std::pair<string, double> > models;
	for (size_t k = 0; k < _ai.size (); ++k) {
		if (_ai[k].check->get_active ()) {
			models.push_back (std::make_pair (ai_id (k), _ai[k].mix.adj->get_value () / 100.0));
		}
	}
	_ai_error = std::make_shared<string> ();
	if (!models.empty ()) {
		ArtesaAI::Device const dev  = ArtesaAI::device_from_name (Config->get_ai_device ());
		string const           ort  = Config->get_ai_onnxruntime ();
		std::shared_ptr<string> sink = _ai_error;
		cs.ai_steps = (int)models.size () * 4; /* AI takes longer than the DSP modules */
		cs.ai = [models, dev, ort, sink] (Planar& a, double rate, ArtesaRestore::Progress const& p, std::vector<string>& rep) {
			if (!ArtesaAI::Runtime::instance ().load (ort)) {
				*sink = ArtesaAI::Runtime::instance ().info ().error;
				return false;
			}
			for (size_t k = 0; k < models.size (); ++k) {
				auto sub = [&p, k, &models] (double f) { return p (((double)k + f) / (double)models.size ()); };
				string r, e;
				if (!ArtesaAI::Restorer::run (models[k].first, dev, a, rate, models[k].second, sub, r, e)) {
					*sink = e;
					return false;
				}
				rep.push_back (r);
			}
			return true;
		};
	}
	return cs;
}

void
RestoreAudioDialog::settings_from_ui ()
{
	for (size_t k = 0; k < _ai.size () && k < 3; ++k) {
		_ai_settings.on[k]      = _ai[k].check->get_active ();
		_ai_settings.variant[k] = _ai[k].variant ? std::max (0, _ai[k].variant->get_active_row_number ()) : 0;
		_ai_settings.mix[k]     = _ai[k].mix.adj->get_value ();
	}
	ChainSettings& cs = _settings;
	cs.dc        = _c_dc->get_active ();
	cs.declip    = _c_clip->get_active ();
	cs.declick   = _c_click->get_active ();
	cs.decrackle = _c_crackle->get_active ();
	cs.dehum     = _c_hum->get_active ();
	cs.deplosive = _c_plosive->get_active ();
	cs.dewind    = _c_wind->get_active ();
	cs.dehiss    = _c_hiss->get_active ();
	cs.dewow     = _c_wow->get_active ();

	cs.clip.threshold_db = _clip_thr.adj->get_value ();
	cs.clip.quality      = std::max (0, _clip_quality.get_active_row_number ());

	cs.click.sensitivity        = _click_sens.adj->get_value ();
	cs.click.max_len_ms         = _click_len.adj->get_value ();
	cs.click.link_channels      = _click_link.get_active ();
	cs.click.protect_transients = _click_protect.get_active ();

	cs.crackle.sensitivity        = _crackle_sens.adj->get_value ();
	cs.crackle.protect_transients = _crackle_protect.get_active ();

	cs.hum.base      = (HumParams::Base)std::max (0, _hum_base.get_active_row_number ());
	cs.hum.custom_hz = _hum_custom.adj->get_value ();
	cs.hum.harmonics = (int)_hum_harm.adj->get_value ();
	cs.hum.odd_only  = _hum_odd.get_active ();
	cs.hum.subtract  = _hum_mode.get_active_row_number () != 1;
	cs.hum.depth_db  = _hum_depth.adj->get_value ();
	cs.hum.width_hz  = _hum_width.adj->get_value ();
	cs.hum.adaptive  = _hum_adaptive.get_active ();

	cs.plosive.sensitivity   = _plos_sens.adj->get_value ();
	cs.plosive.crossover     = _plos_xover.adj->get_value ();
	cs.plosive.max_reduction = _plos_red.adj->get_value ();

	cs.wind.sensitivity = _wind_sens.adj->get_value ();
	cs.wind.max_cutoff  = _wind_cut.adj->get_value ();

	cs.hiss.noise          = (HissParams::Noise)std::max (0, _hiss_noise.get_active_row_number ());
	cs.hiss.reduction_db   = _hiss_red.adj->get_value ();
	cs.hiss.sensitivity_db = _hiss_sens.adj->get_value ();
	cs.hiss.smoothing      = _hiss_smooth.adj->get_value ();

	cs.wow.amount  = _wow_amount.adj->get_value () / 100.0;
	cs.wow.flutter = _wow_flutter.get_active ();
}

void
RestoreAudioDialog::update_state ()
{
	if (_building) {
		return;
	}
	bool const busy = _job != None;
	_prev_valid = _prev_valid && !busy;

	_clip_thr.widget->set_sensitive (_c_clip->get_active ());
	_clip_quality.set_sensitive (_c_clip->get_active ());
	for (Gtk::Widget* w : { _click_sens.widget, _click_len.widget, (Gtk::Widget*)&_click_link, (Gtk::Widget*)&_click_protect }) {
		w->set_sensitive (_c_click->get_active ());
	}
	_click_link.set_sensitive (_c_click->get_active () && _regions.front ()->n_channels () > 1);
	_crackle_sens.widget->set_sensitive (_c_crackle->get_active ());
	_crackle_protect.set_sensitive (_c_crackle->get_active ());

	bool const hum = _c_hum->get_active ();
	bool const notch = _hum_mode.get_active_row_number () == 1;
	for (Gtk::Widget* w : { (Gtk::Widget*)&_hum_base, _hum_harm.widget, (Gtk::Widget*)&_hum_odd, (Gtk::Widget*)&_hum_mode,
	                        _hum_depth.widget, (Gtk::Widget*)&_hum_adaptive }) {
		w->set_sensitive (hum);
	}
	_hum_custom.widget->set_sensitive (hum && _hum_base.get_active_row_number () == (int)HumParams::Custom);
	_hum_width.widget->set_sensitive (hum && notch);

	for (Gtk::Widget* w : { _plos_sens.widget, _plos_xover.widget, _plos_red.widget }) {
		w->set_sensitive (_c_plosive->get_active ());
	}
	_wind_sens.widget->set_sensitive (_c_wind->get_active ());
	_wind_cut.widget->set_sensitive (_c_wind->get_active ());

	bool const hiss = _c_hiss->get_active ();
	for (Gtk::Widget* w : { (Gtk::Widget*)&_hiss_noise, _hiss_red.widget, _hiss_sens.widget, _hiss_smooth.widget,
	                        (Gtk::Widget*)&_hiss_learn, (Gtk::Widget*)&_hiss_profile_label }) {
		w->set_sensitive (hiss);
	}
	_wow_amount.widget->set_sensitive (_c_wow->get_active ());
	_wow_flutter.set_sensitive (_c_wow->get_active ());

	_table.set_sensitive (!busy);
	_btn_prev_orig.set_sensitive (!busy);
	_btn_prev_rest.set_sensitive (!busy);
	_btn_prev_diff.set_sensitive (!busy);

	settings_from_ui ();
	int ai_on = 0;
	for (auto& r : _ai) {
		bool const on = r.check->get_active ();
		ai_on += on;
		r.mix.widget->set_sensitive (on);
		if (r.variant) {
			r.variant->set_sensitive (!busy);
		}
		r.prepare->set_sensitive (!busy);
	}
	_btn_apply->set_sensitive (!busy && _settings.enabled_count () + ai_on > 0);
	_btn_close->set_label (busy ? _("Cancel") : _("Close"));
	_prev_valid = false;
}

bool
RestoreAudioDialog::read_region (std::shared_ptr<AudioRegion> const& r, samplepos_t offset, samplecnt_t len, Planar& out) const
{
	uint32_t const nch = r->n_channels ();
	out.assign (nch, std::vector<float> ((size_t)std::max<samplecnt_t> (0, len), 0.f));
	for (uint32_t c = 0; c < nch; ++c) {
		if (r->read (out[c].data (), offset, len, (int)c) != len) {
			return false;
		}
	}
	return true;
}

void
RestoreAudioDialog::learn_profile ()
{
	TimeSelection const& ts = PublicEditor::instance ().get_selection ().time;
	if (ts.empty ()) {
		_status.set_text (_("Select a range that contains only the noise (Range tool, 'R'), then press Learn."));
		return;
	}
	samplepos_t const s = ts.start_sample ();
	samplepos_t const e = ts.end_sample ();
	for (auto const& r : _regions) {
		samplepos_t const rs = r->position_sample ();
		samplepos_t const re = rs + r->length_samples ();
		samplepos_t const a  = std::max (s, rs);
		samplepos_t const b  = std::min (e, re);
		double const rate = source_rate (r);
		if (b - a < (samplecnt_t)(0.2 * rate)) {
			continue;
		}
		Planar noise;
		if (!read_region (r, a - rs, b - a, noise)) {
			continue;
		}
		NoiseProfile np = learn_noise_profile (noise, rate);
		if (!np.valid ()) {
			continue;
		}
		_settings.hiss.profile = np;
		_hiss_noise.set_active ((int)HissParams::Learned);
		_hiss_profile_label.set_text (string_compose (_("%1 s learned"), secs1 (np.seconds)));
		_status.set_text (string_compose (_("Noise profile learned from %1 s of '%2'."), secs1 (np.seconds), r->name ()));
		_prev_valid = false;
		return;
	}
	_status.set_text (_("The range must overlap the region by at least 0.2 s."));
}

std::shared_ptr<AudioRegion>
RestoreAudioDialog::region_for_preview () const
{
	samplepos_t const ph = _session ? _session->transport_sample () : 0;
	for (auto const& r : _regions) {
		if (ph >= r->position_sample () && ph < r->position_sample () + r->length_samples ()) {
			return r;
		}
	}
	return _regions.front ();
}

string
RestoreAudioDialog::write_temp_wav (Planar const& a, double rate, string const& tag)
{
	string const path = Glib::build_filename (Glib::get_tmp_dir (), string_compose ("artesa-restore-%1-%2.wav", (int)getpid (), tag));
	SF_INFO info;
	memset (&info, 0, sizeof (info));
	info.samplerate = (int)rate;
	info.channels   = (int)a.size ();
	info.format     = SF_FORMAT_WAV | SF_FORMAT_FLOAT;
	SNDFILE* f = sf_open (path.c_str (), SFM_WRITE, &info);
	if (!f) {
		return "";
	}
	size_t const n = a.empty () ? 0 : a[0].size ();
	std::vector<float> inter (n * a.size ());
	for (size_t i = 0; i < n; ++i) {
		for (size_t c = 0; c < a.size (); ++c) {
			inter[i * a.size () + c] = a[c][i];
		}
	}
	sf_writef_float (f, inter.data (), (sf_count_t)n);
	sf_close (f);
	if (std::find (_temp_files.begin (), _temp_files.end (), path) == _temp_files.end ()) {
		_temp_files.push_back (path);
	}
	return path;
}

void
RestoreAudioDialog::audition_file (string const& path, samplepos_t pos)
{
	if (!_session || path.empty ()) {
		return;
	}
	_session->cancel_audition ();

	SF_INFO info;
	memset (&info, 0, sizeof (info));
	SNDFILE* f = sf_open (path.c_str (), SFM_READ, &info);
	if (!f) {
		return;
	}
	sf_close (f);

	SourceList srclist;
	bool const old_sbp = AudioSource::get_build_peakfiles ();
	AudioSource::set_build_peakfiles (false);
	for (int n = 0; n < info.channels; ++n) {
		try {
			std::shared_ptr<AudioFileSource> afs = std::dynamic_pointer_cast<AudioFileSource> (
			    SourceFactory::createExternal (DataType::AUDIO, *_session, path, n, Source::Flag (AudioFileSource::NoPeakFile), false));
			if (afs->sample_rate () != _session->nominal_sample_rate ()) {
				srclist.push_back (std::shared_ptr<SrcFileSource> (new SrcFileSource (*_session, afs, SrcBest)));
			} else {
				srclist.push_back (afs);
			}
		} catch (failed_constructor&) {
			PBD::error << string_compose (_("Restore Audio: cannot play %1"), path) << endmsg;
			AudioSource::set_build_peakfiles (old_sbp);
			return;
		}
	}
	AudioSource::set_build_peakfiles (old_sbp);
	if (srclist.empty ()) {
		return;
	}
	PBD::PropertyList plist;
	plist.add (ARDOUR::Properties::start, Temporal::timepos_t (0));
	plist.add (ARDOUR::Properties::length, srclist[0]->length ());
	plist.add (ARDOUR::Properties::name, string (_("Restore preview")));
	plist.add (ARDOUR::Properties::layer, 0);
	std::shared_ptr<AudioRegion> r = std::dynamic_pointer_cast<AudioRegion> (RegionFactory::create (srclist, plist, false));
	if (!r) {
		return;
	}
	r->set_position (Temporal::timepos_t (pos));
	_session->audition_region (r);
}

void
RestoreAudioDialog::stop_preview ()
{
	if (_session) {
		_session->cancel_audition ();
	}
}

void
RestoreAudioDialog::preview (PreviewKind kind)
{
	if (_job != None || !_session) {
		return;
	}
	stop_preview ();
	settings_from_ui ();
	_prev_want = kind;

	/* the excerpt: 10 s from the playhead if it is inside a region, plus
	 * one second of context on each side for the modules' edges */
	std::shared_ptr<AudioRegion> r = region_for_preview ();
	double const rate = source_rate (r);
	samplepos_t const rs = r->position_sample ();
	samplecnt_t const rl = r->length_samples ();
	samplepos_t const ph = _session->transport_sample ();
	samplepos_t start = (ph >= rs && ph < rs + rl) ? ph - rs : 0;
	samplecnt_t len = std::min<samplecnt_t> ((samplecnt_t)(10 * rate), rl - start);
	samplecnt_t const ctx = (samplecnt_t)rate;
	samplepos_t const cs = std::max<samplepos_t> (0, start - ctx);
	samplepos_t const ce = std::min<samplepos_t> (rl, start + len + ctx);

	if (!_prev_valid || _prev_pos != rs + start || _prev_in.empty () || _prev_in[0].size () != (size_t)len) {
		_prev_valid = false;
		Planar full;
		if (!read_region (r, cs, ce - cs, full)) {
			_status.set_text (_("Cannot read the region."));
			return;
		}
		_prev_in.assign (full.size (), std::vector<float> ());
		for (size_t c = 0; c < full.size (); ++c) {
			_prev_in[c].assign (full[c].begin () + (start - cs), full[c].begin () + (start - cs) + len);
		}
		_prev_pos  = rs + start;
		_prev_rate = rate;
		_work_audio.assign (1, full);
		_work_rate.assign (1, rate);
		/* trim offsets for when the job is done */
		_prev_out.clear ();
		samplecnt_t const lead = start - cs;
		if (kind == PreviewOriginal) {
			audition_file (write_temp_wav (_prev_in, rate, "original"), _prev_pos);
			_preview_label.set_text (_("Playing the original..."));
			return;
		}
		ChainSettings const cset = chain_settings ();
		_job = Preview;
		_progress.show ();
		_status.set_text (_("Rendering the preview..."));
		update_state ();
		_runner.start ([this, cset, lead, len] (ArtesaJob::Progress const& p, string& err) {
			Planar a;
			double rate;
			{
				std::lock_guard<std::mutex> lm (_lock);
				a    = _work_audio[0];
				rate = _work_rate[0];
			}
			std::vector<string> rep;
			if (!ArtesaRestore::process (a, rate, cset, p, rep)) {
				err = (_ai_error && !_ai_error->empty ()) ? *_ai_error : string ("cancelled");
				return false;
			}
			for (auto& ch : a) {
				ch.erase (ch.begin (), ch.begin () + lead);
				ch.resize ((size_t)len);
			}
			std::lock_guard<std::mutex> lm (_lock);
			_prev_out = a;
			_reports  = rep;
			return true;
		}, sigc::mem_fun (*this, &RestoreAudioDialog::job_finished), &_progress);
		return;
	}

	switch (kind) {
		case PreviewOriginal:
			audition_file (write_temp_wav (_prev_in, _prev_rate, "original"), _prev_pos);
			_preview_label.set_text (_("Playing the original..."));
			break;
		case PreviewRestored:
			audition_file (write_temp_wav (_prev_out, _prev_rate, "restored"), _prev_pos);
			_preview_label.set_text (_("Playing the restored version..."));
			break;
		case PreviewRemoved: {
			Planar d = _prev_in;
			for (size_t c = 0; c < d.size () && c < _prev_out.size (); ++c) {
				for (size_t i = 0; i < d[c].size () && i < _prev_out[c].size (); ++i) {
					d[c][i] -= _prev_out[c][i];
				}
			}
			audition_file (write_temp_wav (d, _prev_rate, "removed"), _prev_pos);
			_preview_label.set_text (_("Playing only what is removed..."));
			break;
		}
	}
}

void
RestoreAudioDialog::start_apply ()
{
	if (_job != None || !_session) {
		return;
	}
	stop_preview ();
	if (chain_settings ().enabled_count () == 0) {
		return;
	}

	/* read every region (raw: no gain, no fades) on the GUI thread */
	_work_audio.clear ();
	_work_rate.clear ();
	for (auto const& r : _regions) {
		Planar a;
		if (!read_region (r, 0, r->length_samples (), a)) {
			_status.set_text (string_compose (_("Cannot read region '%1'."), r->name ()));
			return;
		}
		_work_audio.push_back (std::move (a));
		_work_rate.push_back (source_rate (r));
	}

	ChainSettings const cset = chain_settings ();
	_job = Apply;
	_progress.show ();
	_status.set_text (_("Restoring..."));
	update_state ();
	_runner.start ([this, cset] (ArtesaJob::Progress const& p, string& err) {
		size_t const n = _work_audio.size ();
		std::vector<string> all;
		for (size_t i = 0; i < n; ++i) {
			ArtesaJob::Progress sub = [&p, i, n] (double f) { return p (((double)i + f) / (double)n); };
			std::vector<string> rep;
			if (!ArtesaRestore::process (_work_audio[i], _work_rate[i], cset, sub, rep)) {
				err = (_ai_error && !_ai_error->empty ()) ? *_ai_error : string ("cancelled");
				return false;
			}
			if (n > 1) {
				all.push_back (string_compose (_("Region %1:"), i + 1));
			}
			all.insert (all.end (), rep.begin (), rep.end ());
		}
		std::lock_guard<std::mutex> lm (_lock);
		_reports = all;
		return true;
	}, sigc::mem_fun (*this, &RestoreAudioDialog::job_finished), &_progress);
}

void
RestoreAudioDialog::job_finished (bool ok, string const& err)
{
	Job const job = _job;
	_job = None;
	_progress.hide ();

	if (!ok) {
		_status.set_text (err == "cancelled" ? string (_("Cancelled.")) : string_compose (_("Error: %1"), err));
		_work_audio.clear ();
		ai_update_state ();
		update_state ();
		return;
	}

	string rep;
	{
		std::lock_guard<std::mutex> lm (_lock);
		for (auto const& r : _reports) {
			rep += (rep.empty () ? "" : "\n") + r;
		}
	}

	if (job == Prepare) {
		ai_update_state ();
		update_state ();
		_status.set_text (_("The model is ready: tick it to use it."));
		return;
	}

	if (job == Preview) {
		_work_audio.clear ();
		update_state ();
		_prev_valid = true;
		_status.set_text (rep);
		preview (_prev_want);
		return;
	}

	apply_results ();
	_status.set_text (rep);
	PBD::info << string_compose (_("Restore Audio:\n%1"), rep) << endmsg;
	update_state ();
}

void
RestoreAudioDialog::apply_results ()
{
	if (!_session) {
		return;
	}
	bool in_command = false;
	for (size_t i = 0; i < _regions.size () && i < _work_audio.size (); ++i) {
		std::shared_ptr<AudioRegion> region = _regions[i];
		std::shared_ptr<Playlist> playlist = region->playlist ();
		if (!playlist) {
			continue;
		}
		RestoreFilter filter (*_session, _work_audio[i]);
		if (region->apply (filter, 0) != 0 || filter.results.empty ()) {
			PBD::error << string_compose (_("Restore Audio: could not write the new audio for '%1'"), region->name ()) << endmsg;
			continue;
		}
		if (!in_command) {
			_session->begin_reversible_command (_("restore audio"));
			in_command = true;
		}
		playlist->clear_changes ();
		playlist->clear_owned_changes ();
		playlist->freeze ();
		std::shared_ptr<Region> nr = filter.results.front ();
		playlist->replace_region (region, nr, nr->position ());
		playlist->thaw ();
		std::vector<PBD::Command*> cmds;
		playlist->rdiff (cmds);
		_session->add_commands (cmds);
		_session->add_command (new PBD::StatefulDiffCommand (playlist));
		/* further runs work on the restored region */
		if (std::shared_ptr<AudioRegion> ar = std::dynamic_pointer_cast<AudioRegion> (nr)) {
			_regions[i] = ar;
		}
	}
	if (in_command) {
		_session->commit_reversible_command ();
	}
	_work_audio.clear ();
	_prev_valid = false;
}
