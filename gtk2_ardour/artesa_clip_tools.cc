/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#include <algorithm>
#include <cmath>
#include <map>

#include <glibmm/main.h>

#include <ytkmm/box.h>
#include <ytkmm/checkbutton.h>
#include <ytkmm/comboboxtext.h>
#include <ytkmm/label.h>
#include <ytkmm/progressbar.h>
#include <ytkmm/scale.h>
#include <ytkmm/spinbutton.h>
#include <ytkmm/stock.h>
#include <ytkmm/table.h>

#include <rubberband/RubberBandStretcher.h>

#include "pbd/compose.h"
#include "pbd/error.h"

#include "temporal/tempo.h"

#include "ardour/artesa_clips.h"
#include "ardour/audioregion.h"
#include "ardour/midi_region.h"
#include "ardour/audiosource.h"
#include "ardour/filter.h"
#include "ardour/session.h"
#include "ardour/source.h"
#include "ardour/transient_detector.h"
#include "ardour/triggerbox.h"

#include "ardour_dialog.h"
#include "artesa_clip_tools.h"
#include "artesa_job.h"
#include "stem_separation_dialog.h"

#include "pbd/i18n.h"

using namespace ARDOUR;
using std::string;

namespace {

typedef std::vector<std::vector<float> > Planar;

/* ------------------------------------------------------------------ helpers */

/** Writes precomputed audio as the new sources of a region. */
class WarpFilter : public ARDOUR::Filter
{
public:
	WarpFilter (Session& s, Planar const& data)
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
		for (size_t n = 0; n < nsrcs.size (); ++n) {
			std::shared_ptr<AudioSource> asrc = std::dynamic_pointer_cast<AudioSource> (nsrcs[n]);
			std::vector<float> const&    ch   = _data[std::min (n, _data.size () - 1)];
			if (!asrc || (samplecnt_t)ch.size () < len) {
				return -1;
			}
			for (samplecnt_t pos = 0; pos < len; pos += 65536) {
				samplecnt_t const cnt = std::min<samplecnt_t> (65536, len - pos);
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

/** Put `region` in the slot of `t`, with t's settings and beat count. */
void
replace_clip_region (std::shared_ptr<Trigger> t, std::shared_ptr<Region> region, string const& name)
{
	TriggerBox&                       box = t->box ();
	uint32_t const                    slot = t->index ();
	std::shared_ptr<Trigger::UIState> st (new Trigger::UIState ());
	t->get_ui_state (*st);
	/* get_ui_state() has what the trigger is using; take changes that it has
	 * not picked up yet, too */
	st->launch_style              = t->launch_style ();
	st->follow_action0            = t->follow_action0 ();
	st->follow_action1            = t->follow_action1 ();
	st->follow_action_probability = t->follow_action_probability ();
	st->follow_count              = t->follow_count ();
	st->follow_length             = t->follow_length ();
	st->use_follow_length         = t->use_follow_length ();
	st->quantization              = t->quantization ();
	st->legato                    = t->legato ();
	st->velocity_effect           = t->velocity_effect ();
	st->stretchable               = t->stretchable ();
	st->cue_isolated              = t->cue_isolated ();
	st->name                      = name;
	AudioTrigger* at    = dynamic_cast<AudioTrigger*> (t.get ());
	double const  beats = at ? at->segment_beatcnt () : 0;

	box.enqueue_trigger_state_for_region (region, st);
	box.set_from_selection (slot, region);

	if (beats > 0) {
		std::weak_ptr<Region> wr (region);
		TriggerBox*           bp    = &box;
		int                   tries = 100;
		/* the slot loads in a worker thread: then restore the beat count */
		Glib::signal_timeout ().connect ([bp, wr, slot, beats, tries] () mutable {
			if (--tries < 0) {
				return false;
			}
			TriggerPtr    tr = bp->trigger (slot);
			AudioTrigger* a  = tr ? dynamic_cast<AudioTrigger*> (tr.get ()) : 0;
			if (!a || tr->the_region () != wr.lock ()) {
				return true;
			}
			a->set_segment_beatcnt (beats);
			return false;
		}, 100);
	}
}

/* warped audio (its first source; the slot copies the region) -> the
 * region it came from (for Unwarp) */
std::map<PBD::ID, std::shared_ptr<Region> > warped_from;

PBD::ID
clip_key (std::shared_ptr<Region> const& r)
{
	return r && !r->sources ().empty () && r->source (0) ? r->source (0)->id () : PBD::ID (0);
}

/* -------------------------------------------------------------------- warp */

struct WarpParams {
	int    grid        = 16;   ///< 8, 16 or 32 (note value of the grid)
	double strength    = 1.0;  ///< 0..1: how far transients move to the grid
	float  threshold   = -35;  ///< dB, onset detector
	float  sensitivity = 40;   ///< 0..100
};

/** Detect transients and move them onto the beat grid (offline RubberBand
 * with a key-frame map: the length does not change). */
bool
warp_to_grid (std::shared_ptr<AudioRegion> r, double beats, WarpParams const& p, Planar& out, int& moved,
              ArtesaJob::Progress const& progress, string& err)
{
	samplecnt_t const len = r->length_samples ();
	uint32_t const    nch = r->n_channels ();
	float const       sr  = r->session ().sample_rate ();
	if (len < 1024 || nch == 0 || beats <= 0) {
		err = _("The clip is too short or has no beat length");
		return false;
	}

	/* read */
	Planar in (nch, std::vector<float> (len));
	for (uint32_t c = 0; c < nch; ++c) {
		if (r->read (in[c].data (), 0, len, (int)c) != len) {
			err = _("Could not read the clip's audio");
			return false;
		}
	}
	if (!progress (0.1)) {
		err = "cancelled";
		return false;
	}

	/* transients */
	AnalysisFeatureList trans;
	try {
		TransientDetector td (sr);
		for (uint32_t c = 0; c < nch; ++c) {
			AnalysisFeatureList these;
			td.reset ();
			td.set_threshold (p.threshold > -80.f ? powf (10.f, p.threshold * 0.05f) : 0.f);
			td.set_sensitivity (4, p.sensitivity);
			if (td.run ("", r.get (), c, these) == 0) {
				td.update_positions (r.get (), c, these);
				trans.insert (trans.end (), these.begin (), these.end ());
			}
		}
	} catch (...) {
		err = _("Could not load the onset detector (vamp plugins)");
		return false;
	}
	/* and an energy detector of our own: the onset plugin can miss soft
	 * or low attacks (a kick's sine, for example). Peak envelope in short
	 * frames; an onset is a jump over the recent average. */
	{
		samplecnt_t const F     = 128;
		float const       floor = p.threshold > -80.f ? powf (10.f, p.threshold * 0.05f) : 0.f;
		float const       ratio = 1.5f + 3.f * (100.f - p.sensitivity) / 100.f;
		std::vector<float> env;
		for (samplecnt_t i = 0; i + F <= len; i += F) {
			float m = 0;
			for (samplecnt_t j = i; j < i + F; ++j) {
				for (uint32_t c = 0; c < nch; ++c) {
					m = std::max (m, fabsf (in[c][j]));
				}
			}
			env.push_back (m);
		}
		samplepos_t last = -(samplepos_t)sr;
		for (size_t i = 1; i < env.size (); ++i) {
			size_t const a    = i >= 8 ? i - 8 : 0;
			float        prev = 0;
			for (size_t j = a; j < i; ++j) {
				prev += env[j];
			}
			prev /= (float)(i - a);
			samplepos_t const pos = (samplepos_t)i * F;
			if (env[i] > floor && env[i] > ratio * prev + 1e-4f && pos - last > (samplepos_t)(0.03 * sr)) {
				trans.push_back (pos);
				last = pos;
			}
		}
		trans.sort ();
	}

	TransientDetector::cleanup_transients (trans, sr, 30.f);

	/* the detectors work in frames (hundreds of samples): find each attack
	 * in the waveform itself, the first point that reaches 30% of the hit's
	 * peak with a clearly quieter stretch 2..4 ms before it (so a previous
	 * hit's tail does not count) */
	{
		samplecnt_t const win  = (samplecnt_t)(0.012 * sr);
		samplecnt_t const look = (samplecnt_t)(0.002 * sr);
		auto amp = [&] (samplepos_t i) {
			float v = 0;
			for (uint32_t c = 0; c < nch; ++c) {
				v = std::max (v, fabsf (in[c][i]));
			}
			return v;
		};
		AnalysisFeatureList confirmed;
		for (auto t : trans) {
			samplepos_t const a = std::max<samplepos_t> (2 * look, t - win);
			samplepos_t const b = std::min<samplepos_t> (len, t + win);
			float             peak = 0;
			for (samplepos_t i = a; i < b; ++i) {
				peak = std::max (peak, amp (i));
			}
			if (peak <= 0) {
				continue;
			}
			for (samplepos_t i = a; i < b; ++i) {
				if (amp (i) < 0.3f * peak) {
					continue;
				}
				/* 2..4 ms before: a low note takes a while to rise */
				float before = 0;
				for (samplepos_t j = i - 2 * look; j < i - look; ++j) {
					before = std::max (before, amp (j));
				}
				if (before < 0.21f * peak) {
					/* only attacks found in the waveform count: a detector
					 * can report a hit late, closer to a grid line */
					confirmed.push_back (i);
					break;
				}
			}
		}
		trans = confirmed;
		trans.sort ();
		trans.unique ();
	}
	if (!progress (0.3)) {
		err = "cancelled";
		return false;
	}

	/* boundaries: each attack (a little before it, so it stays whole)
	 * moves to (towards) the nearest grid line */
	double const      step = (double)len / (beats * p.grid / 4.0);
	samplecnt_t const pre  = (samplecnt_t)(0.002 * sr);
	std::map<long, std::pair<double, samplepos_t> > best; /* grid line -> (distance, attack) */
	for (samplepos_t t : trans) {
		if (t <= step / 4 || t >= len - step / 4) {
			continue;
		}
		long const   g = lrint (t / step);
		double const d = fabs (t - g * step);
		auto         i = best.find (g);
		if (i == best.end () || d < i->second.first) {
			best[g] = std::make_pair (d, t);
		}
	}
	std::vector<samplepos_t> src (1, 0), dst (1, 0);
	moved = 0;
	for (auto const& b : best) {
		samplepos_t const t   = b.second.second;
		double const      tgt = b.first * step;
		samplepos_t const s0  = t - pre;
		samplepos_t const d0  = (samplepos_t)llrint (t + p.strength * (tgt - t)) - pre;
		/* keep at least 10 ms per piece, on both sides */
		if (s0 <= src.back () + sr / 100 || d0 <= dst.back () + sr / 100 || d0 >= len - sr / 100 || s0 >= len - sr / 100) {
			continue;
		}
		src.push_back (s0);
		dst.push_back (d0);
		if (llabs (d0 - s0) > 1) {
			++moved;
		}
	}
	src.push_back (len);
	dst.push_back (len);
	if (src.size () < 3) {
		err = _("No transients were found to warp (try a lower threshold or a higher sensitivity)");
		return false;
	}

	/* render: each piece stretched on its own to its new length, so every
	 * attack starts exactly where it should (like Live's Beats mode) */
	using namespace RubberBand;
	out.assign (nch, std::vector<float> (len, 0.f));
	size_t const               block = 4096;
	std::vector<float const*>  iptr (nch);
	std::vector<float*>        optr (nch);
	std::vector<float>         tmp (nch * block);
	samplecnt_t const          fade = std::min<samplecnt_t> (64, sr / 1000);

	for (size_t k = 0; k + 1 < src.size (); ++k) {
		samplecnt_t const ilen = src[k + 1] - src[k];
		samplecnt_t const olen = dst[k + 1] - dst[k];
		std::vector<std::vector<float> > piece (nch);
		if (ilen == olen) {
			for (uint32_t c = 0; c < nch; ++c) {
				piece[c].assign (in[c].begin () + src[k], in[c].begin () + src[k + 1]);
			}
		} else {
			RubberBandStretcher rb ((size_t)sr, nch,
			                        RubberBandStretcher::OptionProcessOffline | RubberBandStretcher::OptionEngineFiner
			                            | RubberBandStretcher::OptionWindowShort,
			                        (double)olen / (double)ilen, 1.0);
			rb.setExpectedInputDuration (ilen);
			rb.setMaxProcessSize (block);
			for (samplecnt_t pos = 0; pos < ilen; pos += block) {
				size_t const cnt = std::min<samplecnt_t> (block, ilen - pos);
				for (uint32_t c = 0; c < nch; ++c) {
					iptr[c] = in[c].data () + src[k] + pos;
				}
				rb.study (iptr.data (), cnt, pos + (samplecnt_t)cnt >= ilen);
			}
			auto drain = [&] () {
				int avail;
				while ((avail = rb.available ()) > 0) {
					size_t const n = std::min<size_t> (avail, block);
					for (uint32_t c = 0; c < nch; ++c) {
						optr[c] = tmp.data () + c * block;
					}
					size_t const got = rb.retrieve (optr.data (), n);
					for (uint32_t c = 0; c < nch; ++c) {
						piece[c].insert (piece[c].end (), optr[c], optr[c] + got);
					}
				}
			};
			for (samplecnt_t pos = 0; pos < ilen; pos += block) {
				size_t const cnt = std::min<samplecnt_t> (block, ilen - pos);
				for (uint32_t c = 0; c < nch; ++c) {
					iptr[c] = in[c].data () + src[k] + pos;
				}
				rb.process (iptr.data (), cnt, pos + (samplecnt_t)cnt >= ilen);
				drain ();
			}
			drain ();
		}
		/* exact length, a short fade at the end against clicks at the joins */
		for (uint32_t c = 0; c < nch; ++c) {
			piece[c].resize (olen, 0.f);
			if (k + 2 < src.size ()) {
				for (samplecnt_t i = 0; i < fade && i < olen; ++i) {
					piece[c][olen - 1 - i] *= (float)i / fade;
				}
			}
			std::copy (piece[c].begin (), piece[c].end (), out[c].begin () + dst[k]);
		}
		if (!progress (0.3 + 0.65 * (double)(k + 1) / (src.size () - 1))) {
			err = "cancelled";
			return false;
		}
	}
	for (auto& o : out) {
		o.resize (len, 0.f); /* same length as the clip */
	}
	return true;
}

class WarpDialog : public ArdourDialog
{
public:
	WarpDialog (std::shared_ptr<Trigger> t, Session* s)
		: ArdourDialog (_("Warp Clip to Grid"))
		, _trigger (t)
		, _strength (0, 101, 1)
		, _sensitivity (0, 101, 1)
		, _threshold (-80, -5, 1)
	{
		set_session (s);
		AudioTrigger* at = dynamic_cast<AudioTrigger*> (t.get ());
		_beats           = at ? at->segment_beatcnt () : 0;

		Gtk::Label* info = Gtk::manage (new Gtk::Label (
		    string_compose (_("Clip '%1': %2 beats at %3 BPM.\nTransients are found and moved onto the grid; the clip keeps "
		                      "its length. Unwarp (in the slot's menu) brings the original back."),
		                    t->name (), PBD::to_string (lrint (_beats * 100) / 100.0), PBD::to_string (lrint (at ? at->segment_tempo () * 10 : 0) / 10.0))));
		info->set_line_wrap (true);
		info->set_alignment (0, 0.5);

		_grid.append ("1/8");
		_grid.append ("1/16");
		_grid.append ("1/32");
		_grid.set_active (1);
		_strength.set_value (100);
		_sensitivity.set_value (40);
		_threshold.set_value (-35);
		for (Gtk::HScale* sc : { &_strength, &_sensitivity, &_threshold }) {
			sc->set_digits (0);
			sc->set_value_pos (Gtk::POS_RIGHT);
			sc->set_size_request (220, -1);
		}

		Gtk::Table* tb = Gtk::manage (new Gtk::Table (4, 2));
		tb->set_spacings (6);
		int row = 0;
		auto add = [&] (string const& l, Gtk::Widget& w) {
			Gtk::Label* lb = Gtk::manage (new Gtk::Label (l));
			lb->set_alignment (1, 0.5);
			tb->attach (*lb, 0, 1, row, row + 1, Gtk::FILL, Gtk::FILL);
			tb->attach (w, 1, 2, row, row + 1, Gtk::EXPAND | Gtk::FILL, Gtk::FILL);
			++row;
		};
		add (_("Grid:"), _grid);
		add (_("Strength (%):"), _strength);
		add (_("Sensitivity:"), _sensitivity);
		add (_("Threshold (dB):"), _threshold);

		_status.set_alignment (0, 0.5);
		_status.set_line_wrap (true);
		get_vbox ()->set_spacing (8);
		get_vbox ()->pack_start (*info, false, false);
		get_vbox ()->pack_start (*tb, false, false);
		get_vbox ()->pack_start (_progress, false, false);
		get_vbox ()->pack_start (_status, false, false);

		add_button (Gtk::Stock::CLOSE, Gtk::RESPONSE_CANCEL);
		_go = add_button (_("Warp"), Gtk::RESPONSE_OK);
		show_all ();
		_progress.hide ();
	}

	void on_response (int r)
	{
		if (r != Gtk::RESPONSE_OK) {
			_job.cancel ();
			ArdourDialog::on_response (r);
			return;
		}
		if (_job.running ()) {
			return;
		}
		std::shared_ptr<AudioRegion> region = std::dynamic_pointer_cast<AudioRegion> (_trigger->the_region ());
		if (!region) {
			_status.set_text (_("The slot has no audio clip"));
			return;
		}
		WarpParams p;
		p.grid        = _grid.get_active_row_number () == 0 ? 8 : _grid.get_active_row_number () == 2 ? 32 : 16;
		p.strength    = _strength.get_value () / 100.0;
		p.sensitivity = _sensitivity.get_value ();
		p.threshold   = _threshold.get_value ();
		double const beats = _beats;

		_go->set_sensitive (false);
		_progress.show ();
		_status.set_text (_("Finding transients and warping..."));
		_job.start (
		    [this, region, beats, p] (ArtesaJob::Progress const& prog, string& err) {
			    return warp_to_grid (region, beats, p, _out, _moved, prog, err);
		    },
		    [this, region] (bool ok, string const& err) {
			    _go->set_sensitive (true);
			    _progress.hide ();
			    if (!ok) {
				    _status.set_text (err == "cancelled" ? string (_("Cancelled.")) : err);
				    return;
			    }
			    WarpFilter f (*_session, _out);
			    if (region->apply (f, 0) != 0 || f.results.empty ()) {
				    _status.set_text (_("Could not write the warped audio"));
				    return;
			    }
			    std::shared_ptr<Region> nr = f.results.front ();
			    /* the original of an already warped clip stays the first one */
			    auto i = warped_from.find (clip_key (region));
			    warped_from[clip_key (nr)] = i != warped_from.end () ? i->second : std::shared_ptr<Region> (region);
			    replace_clip_region (_trigger, nr, _trigger->name ());
			    _status.set_text (string_compose (_("Done: %1 transients moved onto the grid."), _moved));
			    _out.clear ();
		    },
		    &_progress);
	}

private:
	std::shared_ptr<Trigger> _trigger;
	double                   _beats;
	Gtk::ComboBoxText        _grid;
	Gtk::HScale              _strength;
	Gtk::HScale              _sensitivity;
	Gtk::HScale              _threshold;
	Gtk::ProgressBar         _progress;
	Gtk::Label               _status;
	Gtk::Button*             _go;
	Planar                   _out;
	int                      _moved = 0;
	ArtesaJob                _job; /* last: joins the worker first */
};

void
open_warp (std::shared_ptr<Trigger> t, Session* s)
{
	WarpDialog* d = new WarpDialog (t, s);
	d->signal_response ().connect ([d] (int r) {
		if (r != Gtk::RESPONSE_OK) {
			Glib::signal_idle ().connect_once ([d] () { delete d; });
		}
	});
	d->present ();
}

void
unwarp (std::shared_ptr<Trigger> t)
{
	std::shared_ptr<Region> r = t->the_region ();
	if (!r) {
		return;
	}
	auto i = warped_from.find (clip_key (r));
	if (i == warped_from.end ()) {
		return;
	}
	string name = t->name ();
	replace_clip_region (t, i->second, name);
}

void
open_stems (std::shared_ptr<Trigger> t, Session* s)
{
	std::shared_ptr<AudioRegion> r = std::dynamic_pointer_cast<AudioRegion> (t->the_region ());
	if (!r) {
		return;
	}
	StemSeparationDialog* d = new StemSeparationDialog (r, s);
	d->set_clip_source (t);
	d->signal_response ().connect ([d] (int r) {
		if (r == Gtk::RESPONSE_CANCEL || r == Gtk::RESPONSE_CLOSE || r == Gtk::RESPONSE_DELETE_EVENT) {
			Glib::signal_idle ().connect_once ([d] () { delete d; });
		}
	});
	d->present ();
}

/* ----------------------------------------------------------------- quantize */

class QuantizeClipDialog : public ArdourDialog
{
public:
	QuantizeClipDialog (std::shared_ptr<Trigger> t, Session* s)
		: ArdourDialog (_("Quantize Clip"))
		, _trigger (t)
		, _strength (0, 101, 1)
		, _swing (50, 76, 1)
		, _triplet (_("Triplets"))
		, _ends (_("Quantize note ends too"))
	{
		set_session (s);
		Gtk::Label* info = Gtk::manage (new Gtk::Label (string_compose (
		    _("Clip '%1'. The clip can keep playing while you try settings. Undo (Ctrl+Z) takes back each one.\n"
		      "Swing: 50 is straight, 66 is a triplet feel, 75 is the most. It delays every other grid step."),
		    t->name ())));
		info->set_line_wrap (true);
		info->set_alignment (0, 0.5);
		info->set_size_request (380, -1);

		_grid.append ("1/4");
		_grid.append ("1/8");
		_grid.append ("1/16");
		_grid.append ("1/32");
		_grid.set_active (last_grid);
		_strength.set_value (last_strength);
		_swing.set_value (last_swing);
		_triplet.set_active (last_triplet);
		_ends.set_active (last_ends);
		for (Gtk::HScale* sc : { &_strength, &_swing }) {
			sc->set_digits (0);
			sc->set_value_pos (Gtk::POS_RIGHT);
			sc->set_size_request (220, -1);
		}

		Gtk::Table* tb = Gtk::manage (new Gtk::Table (4, 3));
		tb->set_spacings (6);
		int  row = 0;
		auto add = [&] (string const& l, Gtk::Widget& w) {
			Gtk::Label* lb = Gtk::manage (new Gtk::Label (l));
			lb->set_alignment (1, 0.5);
			tb->attach (*lb, 0, 1, row, row + 1, Gtk::FILL, Gtk::FILL);
			tb->attach (w, 1, 2, row, row + 1, Gtk::EXPAND | Gtk::FILL, Gtk::FILL);
			++row;
		};
		add (_("Grid:"), _grid);
		tb->attach (_triplet, 2, 3, 0, 1, Gtk::FILL, Gtk::FILL);
		add (_("Strength (%):"), _strength);
		add (_("Swing (%):"), _swing);
		tb->attach (_ends, 1, 3, row, row + 1, Gtk::FILL, Gtk::FILL);

		_status.set_alignment (0, 0.5);
		_status.set_line_wrap (true);
		get_vbox ()->set_spacing (8);
		get_vbox ()->pack_start (*info, false, false);
		get_vbox ()->pack_start (*tb, false, false);
		get_vbox ()->pack_start (_status, false, false);
		add_button (Gtk::Stock::CLOSE, Gtk::RESPONSE_CANCEL);
		add_button (_("Quantize"), Gtk::RESPONSE_OK);
		show_all ();
	}

	void on_response (int r)
	{
		if (r != Gtk::RESPONSE_OK) {
			ArdourDialog::on_response (r);
			return;
		}
		last_grid     = std::max (0, _grid.get_active_row_number ());
		last_strength = _strength.get_value ();
		last_swing    = _swing.get_value ();
		last_triplet  = _triplet.get_active ();
		last_ends     = _ends.get_active ();

		ArtesaClips::QuantizeParams p;
		p.grid     = 4 << last_grid;
		p.strength = last_strength / 100.0;
		p.swing    = last_swing / 100.0;
		p.triplet  = last_triplet;
		p.ends     = last_ends;
		string    err;
		int const n = ArtesaClipTools::quantize (_trigger, _session, p, err);
		_status.set_text (n < 0 ? err : string_compose (_("Done: %1 notes changed."), n));
	}

private:
	std::shared_ptr<Trigger> _trigger;
	Gtk::ComboBoxText        _grid;
	Gtk::HScale              _strength;
	Gtk::HScale              _swing;
	Gtk::CheckButton         _triplet;
	Gtk::CheckButton         _ends;
	Gtk::Label               _status;

	static int    last_grid;
	static double last_strength;
	static double last_swing;
	static bool   last_triplet;
	static bool   last_ends;
};

int    QuantizeClipDialog::last_grid     = 2;
double QuantizeClipDialog::last_strength = 100;
double QuantizeClipDialog::last_swing    = 50;
bool   QuantizeClipDialog::last_triplet  = false;
bool   QuantizeClipDialog::last_ends     = false;

void
open_quantize (std::shared_ptr<Trigger> t, Session* s)
{
	QuantizeClipDialog* d = new QuantizeClipDialog (t, s);
	d->signal_response ().connect ([d] (int r) {
		if (r != Gtk::RESPONSE_OK) {
			Glib::signal_idle ().connect_once ([d] () { delete d; });
		}
	});
	d->present ();
}

/* ------------------------------------------------------------------- scenes */

class SceneDialog : public ArdourDialog
{
public:
	SceneDialog (Session* s, int32_t scene)
		: ArdourDialog (string_compose (_("Scene %1: Tempo and Meter"), cue_marker_name (scene)), true)
		, _scene (scene)
		, _use_tempo (_("Tempo (BPM):"))
		, _use_meter (_("Meter:"))
		, _bpm (*Gtk::manage (new Gtk::Adjustment (120, 20, 400, 0.1, 1)), 0, 2)
		, _div (*Gtk::manage (new Gtk::Adjustment (4, 1, 64, 1, 1)), 0, 0)
	{
		set_session (s);
		ArtesaClips::SceneInfo const si = ArtesaClips::scene_info (*s, scene);
		Temporal::TempoMap::SharedPtr tm = Temporal::TempoMap::use ();
		Temporal::timepos_t const     pos (s->transport_sample ());

		_use_tempo.set_active (si.bpm > 0);
		_bpm.set_value (si.bpm > 0 ? si.bpm : tm->tempo_at (pos).note_types_per_minute ());
		_use_meter.set_active (si.divisions > 0);
		_div.set_value (si.divisions > 0 ? si.divisions : tm->meter_at (pos).divisions_per_bar ());
		for (int n : { 1, 2, 4, 8, 16 }) {
			_note.append (string_compose ("/ %1", n));
		}
		int const note = si.divisions > 0 ? si.note : tm->meter_at (pos).note_value ();
		_note.set_active (note == 1 ? 0 : note == 2 ? 1 : note == 8 ? 3 : note == 16 ? 4 : 2);

		Gtk::Label* info = Gtk::manage (new Gtk::Label (
		    _("When this scene is launched, the tempo and meter in effect at the playhead change to these (like a scene "
		      "tempo in Live). Leave a box unticked to keep it as it is.")));
		info->set_line_wrap (true);
		info->set_alignment (0, 0.5);
		info->set_size_request (360, -1);

		Gtk::Table* tb = Gtk::manage (new Gtk::Table (2, 3));
		tb->set_spacings (6);
		tb->attach (_use_tempo, 0, 1, 0, 1, Gtk::FILL, Gtk::FILL);
		tb->attach (_bpm, 1, 3, 0, 1, Gtk::FILL, Gtk::FILL);
		tb->attach (_use_meter, 0, 1, 1, 2, Gtk::FILL, Gtk::FILL);
		tb->attach (_div, 1, 2, 1, 2, Gtk::FILL, Gtk::FILL);
		tb->attach (_note, 2, 3, 1, 2, Gtk::FILL, Gtk::FILL);

		get_vbox ()->set_spacing (8);
		get_vbox ()->pack_start (*info, false, false);
		get_vbox ()->pack_start (*tb, false, false);
		add_button (Gtk::Stock::CANCEL, Gtk::RESPONSE_CANCEL);
		add_button (Gtk::Stock::OK, Gtk::RESPONSE_OK);
		show_all ();
	}

	void store ()
	{
		static int const notes[] = { 1, 2, 4, 8, 16 };
		ArtesaClips::SceneInfo si;
		si.bpm       = _use_tempo.get_active () ? _bpm.get_value () : 0;
		si.divisions = _use_meter.get_active () ? (int)_div.get_value () : 0;
		si.note      = notes[std::max (0, std::min (4, _note.get_active_row_number ()))];
		ArtesaClips::set_scene_info (*_session, _scene, si);
	}

private:
	int32_t           _scene;
	Gtk::CheckButton  _use_tempo;
	Gtk::CheckButton  _use_meter;
	Gtk::SpinButton   _bpm;
	Gtk::SpinButton   _div;
	Gtk::ComboBoxText _note;
};

} // namespace

int
ArtesaClipTools::quantize (std::shared_ptr<Trigger> t, Session* s, ArtesaClips::QuantizeParams const& p, string& error)
{
	if (!t || !s) {
		error = _("No clip");
		return -1;
	}
	std::shared_ptr<Region> nr;
	int const               n = ArtesaClips::quantize_clip (*s, t, p, nr, error);
	if (n > 0 && nr) {
		replace_clip_region (t, nr, t->name ());
	}
	return n;
}

void
ArtesaClipTools::add_clip_menu_items (Gtk::Menu_Helpers::MenuList& items, std::shared_ptr<Trigger> t, Session* s)
{
	using namespace Gtk::Menu_Helpers;
	if (t && s && std::dynamic_pointer_cast<MidiRegion> (t->the_region ())) {
		items.push_back (SeparatorElem ());
		items.push_back (MenuElem (_("Quantize and Swing..."), sigc::bind (&open_quantize, t, s)));
		return;
	}
	if (!t || !s || !std::dynamic_pointer_cast<AudioRegion> (t->the_region ())) {
		return;
	}
	items.push_back (SeparatorElem ());
	items.push_back (MenuElem (_("Separate Stems..."), sigc::bind (&open_stems, t, s)));
	items.push_back (MenuElem (_("Warp to Grid (Transients)..."), sigc::bind (&open_warp, t, s)));
	if (warped_from.find (clip_key (t->the_region ())) != warped_from.end ()) {
		items.push_back (MenuElem (_("Unwarp"), sigc::bind (&unwarp, t)));
	}
}

void
ArtesaClipTools::add_scene_menu_items (Gtk::Menu_Helpers::MenuList& items, int32_t scene, Session* s, std::function<void ()> changed)
{
	using namespace Gtk::Menu_Helpers;
	if (!s) {
		return;
	}
	items.push_back (SeparatorElem ());
	items.push_back (MenuElem (_("Scene Tempo and Meter..."), [s, scene, changed] () {
		SceneDialog d (s, scene);
		if (d.run () == Gtk::RESPONSE_OK) {
			d.store ();
			if (changed) {
				changed ();
			}
		}
	}));
}

string
ArtesaClipTools::scene_tooltip (Session* s, int32_t scene)
{
	string tip = _("Click to launch all clips in this row\nRight-click to select properties for all clips in this row");
	if (!s) {
		return tip;
	}
	ArtesaClips::SceneInfo const si = ArtesaClips::scene_info (*s, scene);
	if (si.bpm > 0) {
		tip += "\n" + string_compose (_("Tempo: %1 BPM"), PBD::to_string (lrint (si.bpm * 100) / 100.0));
	}
	if (si.divisions > 0) {
		tip += "\n" + string_compose (_("Meter: %1/%2"), si.divisions, si.note);
	}
	return tip;
}
