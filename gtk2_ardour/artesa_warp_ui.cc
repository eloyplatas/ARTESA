/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#include <algorithm>
#include <atomic>
#include <cmath>
#include <map>
#include <thread>

#include <glib/gstdio.h>
#include <glibmm/main.h>

#include <ytkmm/checkbutton.h>
#include <ytkmm/comboboxtext.h>
#include <ytkmm/main.h>
#include <ytkmm/menuitem.h>
#include <ytkmm/progressbar.h>
#include <ytkmm/separatormenuitem.h>
#include <ytkmm/spinbutton.h>
#include <ytkmm/stock.h>
#include <ytkmm/table.h>

#include "pbd/compose.h"
#include "pbd/stateful_diff_command.h"

#include "temporal/tempo.h"

#include "ardour/audioregion.h"
#include "ardour/playlist.h"
#include "ardour/region_factory.h"
#include "ardour/session.h"
#include "ardour/source_factory.h"

#include "gtkmm2ext/doi.h"

#include "canvas/canvas.h"
#include "canvas/line.h"
#include "canvas/rectangle.h"

#include "ardour_dialog.h"
#include "ardour_message.h"
#include "artesa_job.h"
#include "artesa_remote.h"
#include "artesa_warp_ui.h"
#include "audio_region_view.h"
#include "editor.h"
#include "editor_drag.h"
#include "gui_thread.h"
#include "keyboard.h"
#include "ui_config.h"

#include "pbd/i18n.h"

using namespace ARDOUR;
using std::shared_ptr;
using std::string;
using std::vector;
using Temporal::timepos_t;

typedef ArtesaWarpSource                 WS;
typedef vector<shared_ptr<AudioRegion> > Regions;

namespace {

uint32_t const color        = 0xffb347ff;
uint32_t const color_active = 0xff5533ff;
uint32_t const color_line   = 0xffb34799;
double const   handle_w     = 9;
double const   handle_h     = 11;

Editor&
the_editor ()
{
	return dynamic_cast<Editor&> (PublicEditor::instance ());
}

/** position on the timeline <-> in the time of a region's source */
samplepos_t
to_source (shared_ptr<Region const> r, samplepos_t t)
{
	return r->start_sample () + t - r->position_sample ();
}

samplepos_t
to_timeline (shared_ptr<Region const> r, samplepos_t w)
{
	return w - r->start_sample () + r->position_sample ();
}

float
rate_of (shared_ptr<AudioRegion> r)
{
	return r->audio_source ()->sample_rate ();
}

/** run in another thread; the GUI only goes on, behind a progress window, if it takes long */
bool
with_progress (string const& text, std::function<bool (WS::Progress const&, string&)> const& f, string& err)
{
	std::atomic<double> fraction (0);
	std::atomic<bool>   done (false), cancel (false);
	bool                ok = false;
	std::thread         t ([&] () {
		ok = f ([&] (double x) { fraction = x; return !cancel; }, err);
		done = true;
	});

	gint64 const                  start = g_get_monotonic_time ();
	std::unique_ptr<ArdourDialog> d;
	Gtk::ProgressBar              bar;
	while (!done) {
		if (!d && g_get_monotonic_time () - start > 400000) {
			d.reset (new ArdourDialog (text, true, false));
			d->add_button (Gtk::Stock::CANCEL, Gtk::RESPONSE_CANCEL);
			d->signal_response ().connect ([&cancel] (int) { cancel = true; });
			bar.set_size_request (360, -1);
			d->get_vbox ()->pack_start (bar, false, false, 12);
			d->get_vbox ()->show_all ();
			d->present ();
		}
		if (d) {
			bar.set_fraction (std::min (1.0, (double)fraction));
			while (gtk_events_pending ()) {
				gtk_main_iteration ();
			}
		}
		Glib::usleep (10000);
	}
	t.join ();
	return ok;
}

void
complain (string const& err)
{
	if (!err.empty () && err != "cancelled") {
		ArdourMessageDialog d (err, false, Gtk::MESSAGE_ERROR);
		d.run ();
	}
}

bool
same_place (shared_ptr<Region> a, shared_ptr<Region> b)
{
	return a->position_sample () == b->position_sample () && a->length_samples () == b->length_samples ();
}

/** the selected audio regions, or the one under the mouse, in sets that go together */
vector<Regions>
chosen (Editor& e)
{
	vector<AudioRegionView*> v;
	for (auto const& r : e.get_selection ().regions) {
		if (AudioRegionView* a = dynamic_cast<AudioRegionView*> (r)) {
			v.push_back (a);
		}
	}
	if (v.empty ()) {
		if (AudioRegionView* a = dynamic_cast<AudioRegionView*> (e.get_entered_region_view ())) {
			v.push_back (a);
		}
	}
	vector<Regions>              sets;
	std::set<shared_ptr<Region> > seen;
	for (auto const& a : v) {
		if (seen.count (a->region ())) {
			continue;
		}
		sets.push_back (ArtesaWarpUI::together (e, a));
		seen.insert (sets.back ().begin (), sets.back ().end ());
	}
	sets.erase (std::remove_if (sets.begin (), sets.end (), [] (Regions const& r) { return r.empty (); }), sets.end ());
	return sets;
}

} // namespace

/* ------------------------------------------------------------------ change */

Regions
ArtesaWarpUI::together (Editor& e, AudioRegionView* view)
{
	vector<RegionView*> views;
	PublicEditor::instance ().get_equivalent_regions (view, views, Properties::group_select.property_id);
	for (auto const& r : e.get_selection ().regions) {
		views.push_back (r);
	}
	Regions v;
	if (!view->audio_region ()->locked ()) {
		v.push_back (view->audio_region ());
	}
	for (auto const& r : views) {
		shared_ptr<AudioRegion> a = std::dynamic_pointer_cast<AudioRegion> (r->region ());
		if (!v.empty () && a && !a->locked () && a->playlist () && same_place (a, v[0]) && rate_of (a) == rate_of (v[0]) && std::find (v.begin (), v.end (), a) == v.end ()) {
			v.push_back (a);
		}
	}
	/* always in the same order, so that what has been stretched is found again */
	if (v.size () > 1) {
		std::sort (v.begin () + 1, v.end (), [] (auto const& a, auto const& b) { return a->playlist ()->id () < b->playlist ()->id (); });
	}
	return v;
}

ArtesaWarpMap
ArtesaWarpUI::with_ends (ArtesaWarpMap m, shared_ptr<Region const> r)
{
	samplepos_t const a = r->start_sample ();
	samplepos_t const b = a + r->length_samples ();
	/* a marker at the very end does instead */
	samplecnt_t const near = std::dynamic_pointer_cast<AudioRegion const> (r)->audio_source ()->sample_rate () / 100;
	ArtesaWarpMap     v    = m;
	for (samplepos_t w : { a, b }) {
		if (std::none_of (m.begin (), m.end (), [&] (auto const& p) { return llabs (p.w - w) <= near; })) {
			v.push_back (ArtesaWarpPoint { (samplepos_t)llrint (ArtesaWarp::to_original (m, w)), w });
		}
	}
	std::sort (v.begin (), v.end (), [] (auto const& x, auto const& y) { return x.w < y.w; });
	return v;
}

bool
ArtesaWarpUI::commit (vector<Change> const& changes, string const& what, string& err, vector<shared_ptr<Region> >* results)
{
	if (changes.empty ()) {
		return true;
	}
	Editor&  e = the_editor ();
	Session* s = e.session ();
	if (!s) {
		return false;
	}
	for (auto const& c : changes) {
		for (auto const& r : c.regions) {
			if (!r->playlist ()) {
				err = _("The region is no longer there");
				return false;
			}
		}
	}
	vector<Change>   todo = changes;
	vector<WS::Spec> specs;
	for (auto& c : todo) {
		/* those that are stretched together are always in the same order,
		 * whichever was used: what is in the cache is found again */
		shared_ptr<AudioRegion> lead = c.regions[0];
		std::sort (c.regions.begin (), c.regions.end (), [] (auto const& a, auto const& b) { return a->playlist ()->id () < b->playlist ()->id (); });
		samplecnt_t const d = c.regions[0]->start_sample () - lead->start_sample ();
		c.map               = ArtesaWarp::sane (c.map, rate_of (lead));
		for (auto& p : c.map) {
			p.s += d;
			p.w += d;
		}
		specs.push_back (ArtesaWarp::spec (c.regions, c.map));
	}

	if (!with_progress (_("Warping Audio"), [&] (WS::Progress const& p, string& er) {
		    for (size_t i = 0; i < specs.size (); ++i) {
			    if (!WS::render (*s, specs[i], [&] (double x) { return p ((i + x) / specs.size ()); }, er)) {
				    return false;
			    }
		    }
		    return true;
	    }, err)) {
		return false;
	}

	/* they may have gone in the meantime */
	std::set<shared_ptr<Playlist> > playlists;
	for (auto const& c : todo) {
		for (auto const& r : c.regions) {
			if (!r->playlist ()) {
				err = _("The region is no longer there");
				return false;
			}
			playlists.insert (r->playlist ());
		}
	}

	e.begin_reversible_command (what);
	for (auto const& p : playlists) {
		p->clear_changes ();
	}
	std::set<shared_ptr<Region> > selected;
	for (auto const& r : e.get_selection ().regions) {
		selected.insert (r->region ());
	}
	vector<shared_ptr<Region> > select;
	for (size_t i = 0; i < todo.size (); ++i) {
		vector<shared_ptr<Region> > const n = ArtesaWarp::make (todo[i].regions, specs[i]);
		if (n.empty ()) {
			err = _("The original audio is missing");
		}
		for (size_t k = 0; k < n.size (); ++k) {
			shared_ptr<Region> old = todo[i].regions[k];
			old->playlist ()->replace_region (old, n[k], old->position ());
			if (selected.count (old)) {
				select.push_back (n[k]);
			}
			if (results) {
				results->push_back (n[k]);
			}
		}
	}
	for (auto const& p : playlists) {
		e.add_command (new PBD::StatefulDiffCommand (p));
	}
	e.commit_reversible_command ();
	if (!err.empty ()) {
		return false;
	}

	/* the new ones are selected if the old ones were; their views come soon */
	if (!select.empty ()) {
		Glib::signal_idle ().connect_once ([select] () {
			Editor&             ed = the_editor ();
			vector<RegionView*> v;
			for (auto const& r : select) {
				if (RegionView* rv = PublicEditor::instance ().regionview_from_region (r)) {
					v.push_back (rv);
				}
			}
			if (!v.empty ()) {
				ed.get_selection ().set (v);
			}
		});
	}
	return true;
}

/* ---------------------------------------------------------------- quantize */

vector<samplepos_t>
ArtesaWarpUI::attacks (Regions const& regions, Quantize const& q)
{
	vector<vector<float> > in;
	samplecnt_t const      len = regions[0]->length_samples ();
	for (size_t i = 0; i < regions.size (); ++i) {
		if (q.listen >= 0 && q.listen != (int)i) {
			continue;
		}
		for (uint32_t c = 0; c < regions[i]->n_channels (); ++c) {
			in.push_back (vector<float> (len, 0.f));
			regions[i]->audio_source (c)->read (in.back ().data (), regions[i]->start_sample (), len);
		}
	}
	if (in.empty ()) {
		return vector<samplepos_t> ();
	}
	vector<samplepos_t> v = ArtesaWarp::find_attacks (in, rate_of (regions[0]), q.threshold, q.sensitivity);
	for (auto& x : v) {
		x += regions[0]->start_sample ();
	}
	return v;
}

/** the closest line of the grid, and half the distance between lines there */
static samplepos_t
grid_line (samplepos_t t, ArtesaWarpUI::Quantize q, double& half)
{
	if (q.grid <= 0 && the_editor ().grid_type () == Editing::GridTypeNone) {
		q.grid = .25;
	}
	Temporal::TempoMap::SharedPtr map (Temporal::TempoMap::use ());
	double const                  ppq = Temporal::ticks_per_beat;
	if (q.grid <= 0) {
		Editor const&   e = the_editor ();
		timepos_t const p (t);
		samplepos_t const g = e.snap_to_bbt (p, Temporal::RoundNearest, SnapToGrid_Unscaled).samples ();
		samplepos_t const n = e.snap_to_bbt (timepos_t (g + 32), Temporal::RoundUpAlways, SnapToGrid_Unscaled).samples ();
		half                = std::max<samplecnt_t> (1, n - g) / 2.;
		return g;
	}
	double const beat = map->quarters_at_sample (t).to_ticks () / ppq;
	auto         at   = [&] (double b) { return map->sample_at (Temporal::Beats::ticks (llrint (b * ppq))); };
	double const pair = 2 * q.grid;
	double const base = floor (beat / pair) * pair;
	double const off  = pair * q.swing / 100;
	double       best = base;
	for (double b : { base + off, base + pair }) {
		if (fabs (beat - b) < fabs (beat - best)) {
			best = b;
		}
	}
	half = (at (best + q.grid) - at (best)) / 2.;
	return at (best);
}

ArtesaWarpUI::Plan
ArtesaWarpUI::plan (Regions const& regions, vector<samplepos_t> const& attacks, Quantize const& q)
{
	Plan                    out;
	shared_ptr<AudioRegion> r     = regions[0];
	ArtesaWarpMap const     old   = ArtesaWarp::markers (r);
	float const             rate  = rate_of (r);
	samplecnt_t const       least = rate / 100;
	samplepos_t const       a     = r->start_sample ();
	samplepos_t const       b     = a + r->length_samples ();

	/* what is in and what is outside */
	vector<ArtesaWarpPoint> in;
	for (auto const& p : old) {
		if (p.w < a - least || p.w > b + least) {
			out.map.push_back (p);
		} else if (!q.find && p.w > a + least && p.w < b - least) {
			in.push_back (p);
		}
	}
	if (q.find) {
		for (samplepos_t w : attacks) {
			if (w > a + least && w < b - least) {
				in.push_back (ArtesaWarpPoint { (samplepos_t)llrint (ArtesaWarp::to_original (old, w)), w });
			}
		}
	}
	out.found = in.size ();

	if (q.only_mark) {
		out.map.insert (out.map.end (), in.begin (), in.end ());
		/* what has been moved before stays so */
		if (!old.empty ()) {
			out.map = with_ends (out.map, r);
		}
		out.map = ArtesaWarp::sane (out.map, rate);
		return out;
	}

	/* one attack for each line */
	struct Hit {
		ArtesaWarpPoint p;
		samplepos_t     to;
		double          distance;
	};
	std::map<samplepos_t, Hit> lines;
	double                     sum = 0;
	for (auto const& p : in) {
		double            half = 1;
		samplepos_t const t    = to_timeline (r, p.w);
		samplepos_t const g    = grid_line (t, q, half);
		double const      d    = llabs (g - t);
		sum += d;
		if (d > half * q.reach / 100 + 1) {
			continue;
		}
		auto i = lines.find (g);
		if (i == lines.end () || d < i->second.distance) {
			lines[g] = Hit { p, to_source (r, t + llrint ((g - t) * q.strength / 100)), d };
		}
	}
	out.average = in.empty () ? 0 : sum / in.size () / rate * 1000;

	/* the ends stay where they are */
	ArtesaWarpPoint const first { (samplepos_t)llrint (ArtesaWarp::to_original (old, a)), a };
	ArtesaWarpPoint const last { (samplepos_t)llrint (ArtesaWarp::to_original (old, b)), b };
	ArtesaWarpMap         v (1, first);
	for (auto const& l : lines) {
		ArtesaWarpPoint const p { l.second.p.s, l.second.to };
		samplecnt_t const     ds = p.s - v.back ().s, dw = p.w - v.back ().w;
		if (ds < least || dw < least || ds > 8 * dw || dw > 8 * ds || last.s - p.s < least || last.w - p.w < least) {
			continue;
		}
		v.push_back (p);
		if (llabs (p.w - l.second.p.w) > 1) {
			++out.moved;
		}
	}
	v.push_back (last);
	out.map.insert (out.map.end (), v.begin (), v.end ());
	std::sort (out.map.begin (), out.map.end (), [] (auto const& x, auto const& y) { return x.w < y.w; });
	out.map = ArtesaWarp::sane (out.map, rate);
	return out;
}

namespace {

struct Grid {
	double      beats;
	char const* name;
	char const* id;
} const grids[] = {
	{ 0, N_("The editor's grid (1/16 if it has none)"), "editor" }, { 1, "1/4", "1/4" }, { .5, "1/8", "1/8" }, { 1. / 3, "1/8T", "1/8T" }, { .25, "1/16", "1/16" }, { 1. / 6, "1/16T", "1/16T" }, { .125, "1/32", "1/32" },
};

class WarpQuantizeDialog : public ArdourDialog
{
public:
	WarpQuantizeDialog (vector<Regions> const& sets)
		: ArdourDialog (_("Quantize Audio"))
		, _sets (sets)
		, _found (sets.size ())
		, _threshold (*Gtk::manage (new Gtk::Adjustment (-35, -80, 0, 1, 6)), 0, 0)
		, _sensitivity (*Gtk::manage (new Gtk::Adjustment (40, 0, 100, 1, 10)), 0, 0)
		, _swing (*Gtk::manage (new Gtk::Adjustment (50, 50, 75, 1, 5)), 0, 0)
		, _strength (*Gtk::manage (new Gtk::Adjustment (100, 0, 100, 1, 10)), 0, 0)
		, _reach (*Gtk::manage (new Gtk::Adjustment (100, 5, 100, 1, 10)), 0, 0)
		, _only (_("Only put the markers, do not move anything"))
		, _ignore (true)
	{
		bool have = false;
		for (auto const& s : _sets) {
			have |= ArtesaWarp::markers (s[0]).size () > 2;
		}
		_what.append_text (_("Find the attacks"));
		if (have) {
			_what.append_text (_("Use the markers there are"));
		}
		_what.set_active (have ? 1 : 0);
		_listen.append_text (_("All of them"));
		size_t n = 1;
		if (_sets.size () == 1) {
			for (auto const& r : _sets[0]) {
				_listen.append_text (r->name ());
			}
			n = _sets[0].size ();
		}
		_listen.set_active (0);
		for (auto const& g : grids) {
			_grid.append_text (_(g.name));
		}
		_grid.set_active (4);

		Gtk::Table* t = Gtk::manage (new Gtk::Table (8, 2));
		t->set_spacings (6);
		int  y   = 0;
		auto row = [&] (string const& text, Gtk::Widget& w) {
			Gtk::Label* l = Gtk::manage (new Gtk::Label (text));
			l->set_alignment (1, .5);
			t->attach (*l, 0, 1, y, y + 1, Gtk::FILL);
			t->attach (w, 1, 2, y, y + 1);
			++y;
		};
		row (_("Move:"), _what);
		if (n > 1) {
			row (_("Listen to:"), _listen);
		}
		row (_("Threshold (dB):"), _threshold);
		row (_("Sensitivity (%):"), _sensitivity);
		row (_("Grid:"), _grid);
		row (_("Swing (%):"), _swing);
		row (_("Strength (%):"), _strength);
		row (_("Only within (% of the way to the next line):"), _reach);
		t->attach (_only, 1, 2, y, y + 1);
		get_vbox ()->set_spacing (8);
		get_vbox ()->set_border_width (10);
		get_vbox ()->pack_start (*t, false, false);
		_status.set_alignment (0, .5);
		_status.set_line_wrap ();
		_status.set_size_request (420, -1);
		get_vbox ()->pack_start (_status, false, false);
		get_vbox ()->show_all ();

		add_button (Gtk::Stock::CANCEL, Gtk::RESPONSE_CANCEL);
		_apply = add_button (Gtk::Stock::APPLY, Gtk::RESPONSE_OK);
		set_default_response (Gtk::RESPONSE_OK);

		_what.signal_changed ().connect (sigc::mem_fun (*this, &WarpQuantizeDialog::listen_later));
		_listen.signal_changed ().connect (sigc::mem_fun (*this, &WarpQuantizeDialog::listen_later));
		_threshold.signal_value_changed ().connect (sigc::mem_fun (*this, &WarpQuantizeDialog::listen_later));
		_sensitivity.signal_value_changed ().connect (sigc::mem_fun (*this, &WarpQuantizeDialog::listen_later));
		_grid.signal_changed ().connect (sigc::mem_fun (*this, &WarpQuantizeDialog::update));
		_swing.signal_value_changed ().connect (sigc::mem_fun (*this, &WarpQuantizeDialog::update));
		_strength.signal_value_changed ().connect (sigc::mem_fun (*this, &WarpQuantizeDialog::update));
		_reach.signal_value_changed ().connect (sigc::mem_fun (*this, &WarpQuantizeDialog::update));
		_only.signal_toggled ().connect (sigc::mem_fun (*this, &WarpQuantizeDialog::update));
		signal_response ().connect (sigc::mem_fun (*this, &WarpQuantizeDialog::done));
		_ignore = false;
		listen_later ();
	}

private:
	ArtesaWarpUI::Quantize options () const
	{
		ArtesaWarpUI::Quantize q;
		q.find        = _what.get_active_row_number () != 1;
		q.listen      = _listen.get_active_row_number () - 1;
		q.threshold   = _threshold.get_value ();
		q.sensitivity = _sensitivity.get_value ();
		q.grid        = grids[std::max (0, _grid.get_active_row_number ())].beats;
		q.swing       = _swing.get_value ();
		q.strength    = _strength.get_value ();
		q.reach       = _reach.get_value ();
		q.only_mark   = _only.get_active ();
		return q;
	}

	void listen_later ()
	{
		if (_ignore) {
			return;
		}
		_apply->set_sensitive (false);
		bool const find = _what.get_active_row_number () != 1;
		_listen.set_sensitive (find);
		_threshold.set_sensitive (find);
		_sensitivity.set_sensitive (find);
		_later.disconnect ();
		if (!find) {
			update ();
			return;
		}
		_status.set_text (_("Listening..."));
		_later = Glib::signal_timeout ().connect ([this] () {
			if (_job.running ()) {
				_job.cancel ();
				return true; /* again, when it has stopped */
			}
			ArtesaWarpUI::Quantize const q = options ();
			_job.start ([this, q] (ArtesaJob::Progress const& p, string&) {
				    for (size_t i = 0; i < _sets.size (); ++i) {
					    if (!p (i / (double)_sets.size ())) {
						    return false;
					    }
					    _found[i] = ArtesaWarpUI::attacks (_sets[i], q);
				    }
				    return true;
			    },
			            [this] (bool ok, string const&) { if (ok) { update (); } });
			return false;
		}, 250);
	}

	void update ()
	{
		if (_ignore || (_job.running () && _what.get_active_row_number () != 1)) {
			return;
		}
		ArtesaWarpUI::Quantize const q = options ();
		_plans.clear ();
		int    found = 0, moved = 0;
		double sum   = 0;
		for (size_t i = 0; i < _sets.size (); ++i) {
			_plans.push_back (ArtesaWarpUI::plan (_sets[i], _found[i], q));
			found += _plans.back ().found;
			moved += _plans.back ().moved;
			sum += _plans.back ().average * _plans.back ().found;
		}
		_grid.set_sensitive (!q.only_mark);
		_swing.set_sensitive (!q.only_mark && q.grid > 0);
		_strength.set_sensitive (!q.only_mark);
		_reach.set_sensitive (!q.only_mark);
		if (!found) {
			_status.set_text (_("No attacks found: try a lower threshold, or more sensitivity."));
		} else if (q.only_mark) {
			_status.set_text (string_compose (_("%1 attacks."), found));
		} else {
			char avg[32];
			snprintf (avg, sizeof (avg), "%.1f", sum / found);
			_status.set_text (string_compose (_("%1 attacks, %2 ms from the grid on average. %3 will move."), found, avg, moved));
		}
		_apply->set_sensitive (found > 0);
	}

	void done (int response)
	{
		_later.disconnect ();
		_job.cancel ();
		hide ();
		if (response == Gtk::RESPONSE_OK) {
			vector<ArtesaWarpUI::Change> c;
			for (size_t i = 0; i < _plans.size () && i < _sets.size (); ++i) {
				if (_plans[i].found) {
					c.push_back (ArtesaWarpUI::Change { _sets[i], _plans[i].map });
				}
			}
			string err;
			if (!ArtesaWarpUI::commit (c, _("quantize audio"), err)) {
				complain (err);
			}
		}
		delete_when_idle (this);
	}

	vector<Regions>                  _sets;
	vector<vector<samplepos_t> >     _found;
	vector<ArtesaWarpUI::Plan>       _plans;
	Gtk::ComboBoxText                _what, _listen, _grid;
	Gtk::SpinButton                  _threshold, _sensitivity, _swing, _strength, _reach;
	Gtk::CheckButton                 _only;
	Gtk::Label                       _status;
	Gtk::Button*                     _apply;
	sigc::connection                 _later;
	bool                             _ignore;
	ArtesaJob                        _job;
};

} // namespace

/* ----------------------------------------------------------------- actions */

void
ArtesaWarpUI::quantize (Editor& e)
{
	vector<Regions> const sets = chosen (e);
	if (!sets.empty ()) {
		(new WarpQuantizeDialog (sets))->present ();
	}
}

/** @return false if there is one already, or it is out of the region */
static bool
add_at (Regions const& regions, samplepos_t t, ArtesaWarpUI::Change& c)
{
	shared_ptr<AudioRegion> r     = regions[0];
	samplepos_t const       w     = to_source (r, t);
	samplecnt_t const       least = rate_of (r) / 100;
	c                             = ArtesaWarpUI::Change { regions, ArtesaWarp::markers (r) };
	if (w < r->start_sample () + least || w > r->start_sample () + r->length_samples () - least
	    || std::any_of (c.map.begin (), c.map.end (), [&] (auto const& p) { return llabs (p.w - w) < least; })) {
		return false;
	}
	c.map.push_back (ArtesaWarpPoint { (samplepos_t)llrint (ArtesaWarp::to_original (c.map, w)), w });
	std::sort (c.map.begin (), c.map.end (), [] (auto const& a, auto const& b) { return a.w < b.w; });
	return true;
}

void
ArtesaWarpUI::add_marker (Editor& e)
{
	samplepos_t const t = e.get_preferred_edit_position ().samples ();
	vector<Change>    changes;
	for (auto const& s : chosen (e)) {
		Change c;
		if (add_at (s, t, c)) {
			changes.push_back (c);
		}
	}
	string err;
	if (!commit (changes, _("add warp marker"), err)) {
		complain (err);
	}
}

void
ArtesaWarpUI::remove_all (Editor& e)
{
	vector<Change> changes;
	for (auto const& s : chosen (e)) {
		if (std::any_of (s.begin (), s.end (), [] (auto const& r) { return (bool)ArtesaWarp::source (r); })) {
			changes.push_back (Change { s, ArtesaWarpMap () });
		}
	}
	string err;
	if (!commit (changes, _("remove warp markers"), err)) {
		complain (err);
	}
}

void
ArtesaWarpUI::session_loaded (Session* s)
{
	if (!s) {
		return;
	}
	vector<shared_ptr<WS> > missing;
	for (auto const& r : RegionFactory::regions ()) {
		for (auto const& x : r.second->sources ()) {
			shared_ptr<WS> w = std::dynamic_pointer_cast<WS> (x);
			if (w) {
				w->resolve ();
				if (!w->complete () && std::find (missing.begin (), missing.end (), w) == missing.end ()) {
					missing.push_back (w);
				}
			}
		}
	}
	if (missing.empty ()) {
		return;
	}
	/* when the session is on the screen */
	Glib::signal_timeout ().connect_once ([missing, s] () {
		if (the_editor ().session () != s) {
			return;
		}
		string err;
		with_progress (_("Warping Audio Again"), [&] (WS::Progress const& p, string& e) {
			for (size_t i = 0; i < missing.size (); ++i) {
				if (!WS::render (*s, missing[i]->spec (), [&] (double x) { return p ((i + x) / missing.size ()); }, e)) {
					return false;
				}
			}
			return true;
		}, err);
		for (auto const& w : missing) {
			w->now_complete ();
			if (w->complete ()) {
				/* built anew, so that the views hear of it */
				g_unlink (w->construct_peak_filepath (string (), true, false).c_str ());
				SourceFactory::setup_peakfile (w, true);
			}
		}
		complain (err);
	}, 1000);
}

/* ------------------------------------------------------------------- mouse */

namespace {

/** Moves a marker: the sound under it goes with it, and what is on both sides
 * stretches. With Shift the marker moves over the sound, which stays. */
class WarpMarkerDrag : public Drag
{
public:
	WarpMarkerDrag (Editor& e, ArdourCanvas::Item* i, AudioRegionView* v, ArtesaWarpUI::Markers& m, size_t index)
		: Drag (e, i, Temporal::AudioTime, e.get_trackview_group ())
		, _editor (e)
		, _markers (m)
		, _index (index)
		, _regions (ArtesaWarpUI::together (e, v))
		, _slide (false)
	{
		_region = v->audio_region ();
		_old    = ArtesaWarp::markers (_region);
		_to = _from = _old[index].w;
	}

	void setup_pointer_offset ()
	{
		_pointer_offset = timepos_t (to_timeline (_region, _from)).distance (raw_grab_time ());
	}

	void start_grab (GdkEvent* ev, Gdk::Cursor* c)
	{
		Drag::start_grab (ev, c);
		_slide = Gtkmm2ext::Keyboard::modifier_state_contains (ev->button.state, Gtkmm2ext::Keyboard::TertiaryModifier);

		/* the neighbours; with the ends of the region if there are none */
		ArtesaWarpPoint const me = _old[_index];
		_map                     = _slide ? _old : ArtesaWarpUI::with_ends (_old, _region);
		_at                      = std::find (_map.begin (), _map.end (), me) - _map.begin ();
		samplecnt_t const least  = rate_of (_region) / 100;
		_lo                      = _region->start_sample () + least;
		_hi                      = _region->start_sample () + _region->length_samples () - least;
		if (_at > 0) {
			samplecnt_t const ds = me.s - _map[_at - 1].s;
			_lo                  = std::max (_lo, _map[_at - 1].w + (_slide ? least : std::max (least, ds / 8)));
			if (!_slide) {
				_hi = std::min (_hi, _map[_at - 1].w + ds * 8);
			}
		}
		if (_at + 1 < _map.size ()) {
			samplecnt_t const ds = _map[_at + 1].s - me.s;
			_hi                  = std::min (_hi, _map[_at + 1].w - (_slide ? least : std::max (least, ds / 8)));
			if (!_slide) {
				_lo = std::max (_lo, _map[_at + 1].w - ds * 8);
			}
		}
	}

	void motion (GdkEvent* ev, bool)
	{
		if (_lo > _hi) {
			return;
		}
		_to = std::max (_lo, std::min (_hi, to_source (_region, adjusted_current_time (ev).samples ())));
		if (!_markers.move (_index, _editor.sample_to_pixel (_to - _region->start_sample ()))) {
			return;
		}
		char buf[128];
		int  n = snprintf (buf, sizeof (buf), "%+.1f ms", (_to - _from) / rate_of (_region) * 1000.);
		if (!_slide && _at > 0 && _at + 1 < _map.size ()) {
			auto ratio = [this] (size_t a, size_t b, samplepos_t wa, samplepos_t wb) { return 100. * (wb - wa) / (double)(_map[b].s - _map[a].s); };
			snprintf (buf + n, sizeof (buf) - n, "\n%.1f %% | %.1f %%", ratio (_at - 1, _at, _map[_at - 1].w, _to), ratio (_at, _at + 1, _to, _map[_at + 1].w));
		}
		show_verbose_cursor_text (buf);
	}

	void finished (GdkEvent* ev, bool moved)
	{
		if (!moved || _regions.empty ()) {
			_markers.update ();
			return;
		}
		motion (ev, false);
		if (_to == _from) {
			return;
		}
		ArtesaWarpUI::Change c { _regions, _map };
		if (_slide) {
			c.map[_at].s = llrint (ArtesaWarp::to_original (_old, _to));
		}
		c.map[_at].w = _to;
		/* not in here: the marker, its view and this go away with it */
		Glib::signal_idle ().connect_once ([c] () {
			string err;
			if (!ArtesaWarpUI::commit (vector<ArtesaWarpUI::Change> (1, c), _("move warp marker"), err)) {
				complain (err);
				for (auto const& r : c.regions) {
					if (AudioRegionView* v = dynamic_cast<AudioRegionView*> (PublicEditor::instance ().regionview_from_region (r))) {
						v->update_warp_markers ();
					}
				}
			}
		});
	}

	void aborted (bool)
	{
		_markers.update ();
	}

	bool y_movement_matters () const { return false; }

private:
	Editor&                 _editor;
	ArtesaWarpUI::Markers&  _markers;
	size_t                  _index;
	Regions                 _regions;
	shared_ptr<AudioRegion> _region;
	ArtesaWarpMap           _old, _map;
	size_t                  _at;
	samplepos_t             _from, _to, _lo, _hi;
	bool                    _slide;
};

void
change_later (Regions const& regions, ArtesaWarpMap const& m, string const& what)
{
	ArtesaWarpUI::Change const c { regions, m };
	Glib::signal_idle ().connect_once ([c, what] () {
		string err;
		if (!c.regions.empty () && !ArtesaWarpUI::commit (vector<ArtesaWarpUI::Change> (1, c), what, err)) {
			complain (err);
		}
	});
}

ArtesaWarpMap
without (ArtesaWarpMap m, size_t i)
{
	m.erase (m.begin () + i);
	return m;
}

void
marker_menu (AudioRegionView* v, size_t index, GdkEventButton* ev)
{
	static std::unique_ptr<Gtk::Menu> menu;
	menu.reset (new Gtk::Menu);

	Regions const           regions = ArtesaWarpUI::together (the_editor (), v);
	shared_ptr<AudioRegion> r       = v->audio_region ();
	ArtesaWarpMap const     m       = ArtesaWarp::markers (r);
	if (regions.empty () || index >= m.size ()) {
		return;
	}
	auto item = [&] (string const& text, std::function<void ()> const& f) {
		Gtk::MenuItem* i = Gtk::manage (new Gtk::MenuItem (text));
		i->signal_activate ().connect (f);
		menu->append (*i);
	};
	item (_("Move to the Grid"), [=] () {
		double                 half;
		ArtesaWarpUI::Quantize q;
		q.grid          = 0;
		ArtesaWarpMap n = m;
		n[index].w      = to_source (r, grid_line (to_timeline (r, n[index].w), q, half));
		ArtesaWarpPoint const p = n[index];
		n                       = ArtesaWarp::sane (ArtesaWarpUI::with_ends (n, r), rate_of (r));
		if (std::find (n.begin (), n.end (), p) != n.end ()) {
			change_later (regions, n, _("move warp marker"));
		}
	});
	item (_("Back to Where It Was"), [=] () {
		ArtesaWarpMap n = m;
		n[index].w      = llrint (ArtesaWarp::to_warped (without (m, index), n[index].s));
		change_later (regions, n, _("move warp marker"));
	});
	item (_("Remove Marker"), [=] () { change_later (regions, without (m, index), _("remove warp marker")); });
	menu->append (*Gtk::manage (new Gtk::SeparatorMenuItem));
	item (_("Quantize Audio..."), [=] () { (new WarpQuantizeDialog (vector<Regions> (1, regions)))->present (); });
	item (_("Remove All Warp Markers"), [=] () { change_later (regions, ArtesaWarpMap (), _("remove warp markers")); });
	menu->show_all ();
	menu->popup (ev->button, ev->time);
}

} // namespace

ArtesaWarpUI::Markers::Markers (AudioRegionView& v, ArdourCanvas::Container* g)
	: _view (v)
	, _group (g)
{
}

ArtesaWarpUI::Markers::~Markers ()
{
	for (auto& m : _markers) {
		delete m.line;
		delete m.handle;
	}
}

bool
ArtesaWarpUI::Markers::move (size_t i, double x)
{
	if (i >= _markers.size ()) {
		return false;
	}
	double const h = _view.height ();
	double const s = std::max (1.f, UIConfiguration::instance ().get_ui_scale ());
	_markers[i].line->set (ArdourCanvas::Duple (x, 0), ArdourCanvas::Duple (x, h - 1));
	_markers[i].handle->set (ArdourCanvas::Rect (rint (x - handle_w * s / 2), 0, rint (x + handle_w * s / 2), std::min (h, handle_h * s)));
	return true;
}

void
ArtesaWarpUI::Markers::update ()
{
	shared_ptr<Region> r = _view.region ();
	_map                 = ArtesaWarp::markers (r);

	while (_markers.size () < _map.size ()) {
		size_t const i = _markers.size ();
		Marker       m;
		m.line = new ArdourCanvas::Line (_group);
		m.line->set_ignore_events (true);
		m.line->set_outline_color (color_line);
		m.handle = new ArdourCanvas::Rectangle (_group);
		m.handle->set_fill_color (color);
		m.handle->set_outline_color (0x000000ff);
		m.handle->set_data ("regionview", &_view);
		ArdourCanvas::Rectangle* h = m.handle;
		m.handle->Event.connect ([this, i, h] (GdkEvent* ev) {
			Editor& e = the_editor ();
			switch (ev->type) {
				case GDK_ENTER_NOTIFY:
					h->set_fill_color (color_active);
					return true;
				case GDK_LEAVE_NOTIFY:
					h->set_fill_color (color);
					return true;
				case GDK_2BUTTON_PRESS:
				case GDK_3BUTTON_PRESS:
					return true;
				case GDK_BUTTON_PRESS:
					if (e.drags ()->active ()) {
						return true;
					}
					if (Gtkmm2ext::Keyboard::is_delete_event (&ev->button)) {
						change_later (together (e, &_view), without (_map, i), _("remove warp marker"));
					} else if (Gtkmm2ext::Keyboard::is_context_menu_event (&ev->button)) {
						marker_menu (&_view, i, &ev->button);
					} else if (ev->button.button == 1) {
						e.drags ()->set (new WarpMarkerDrag (e, h, &_view, *this, i), ev);
					}
					return true;
				case GDK_BUTTON_RELEASE:
				case GDK_MOTION_NOTIFY:
					/* for the drag */
					return e.drags ()->active () ? PublicEditor::instance ().canvas_feature_line_event (ev, h, &_view) : true;
				default:
					return false;
			}
		});
		_markers.push_back (m);
	}
	while (_markers.size () > _map.size ()) {
		delete _markers.back ().line;
		delete _markers.back ().handle;
		_markers.pop_back ();
	}

	Editor&           e    = the_editor ();
	samplepos_t const a    = r->start_sample ();
	samplepos_t const b    = a + r->length_samples ();
	double            last = -1000;
	for (size_t i = 0; i < _map.size (); ++i) {
		double const x = e.sample_to_pixel (_map[i].w - a);
		move (i, x);
		bool const in   = _map[i].w > a && _map[i].w < b;
		bool const room = x - last >= handle_w + 1; /* else there are too many: zoom in */
		if (in && room) {
			_markers[i].line->show ();
			_markers[i].line->raise_to_top ();
		} else {
			_markers[i].line->hide ();
		}
		if (in && room) {
			_markers[i].handle->show ();
			_markers[i].handle->raise_to_top ();
			last = x;
		} else {
			_markers[i].handle->hide ();
		}
	}
}

/* --------------------------------------------------------------------- MCP */

namespace ArtesaRemoteGUI {

static bool
regions_of (pt::ptree const& a, Regions& v, string& err)
{
	shared_ptr<AudioRegion> r = std::dynamic_pointer_cast<AudioRegion> (region_by_id (get_str (a, "regionId").value_or ("")));
	AudioRegionView*        w = r ? dynamic_cast<AudioRegionView*> (PublicEditor::instance ().regionview_from_region (r)) : 0;
	if (!w) {
		err = "No audio region with that id on the timeline";
		return false;
	}
	if (get_bool (a, "alone").value_or (false)) {
		v.push_back (r);
	} else {
		v = ArtesaWarpUI::together (the_editor (), w);
	}
	if (v.empty ()) {
		err = "The region is locked";
		return false;
	}
	return true;
}

static void
warp_json (std::ostringstream& out, vector<shared_ptr<Region> > const& regions)
{
	out << "{\"regions\":[";
	bool first = true;
	for (auto const& r : regions) {
		shared_ptr<WS> s = ArtesaWarp::source (r);
		out << (first ? "" : ",") << "{\"regionId\":" << q (r->id ().to_s ()) << ",\"name\":" << q (r->name ()) << ",\"track\":" << q (r->playlist () ? r->playlist ()->name () : "")
		    << ",\"warped\":" << b ((bool)s);
		if (s) {
			out << ",\"ready\":" << b (s->complete ()) << ",\"together\":" << s->spec ().inputs.size () << ",\"markers\":[";
			ArtesaWarpMap const m = s->map ();
			for (size_t i = 0; i < m.size (); ++i) {
				out << (i ? "," : "") << "{\"index\":" << i << ",\"sample\":" << to_timeline (r, m[i].w) << ",\"original\":" << m[i].s << "}";
			}
			out << "]";
		}
		out << "}";
		first = false;
	}
	out << "]}";
}

static bool
do_commit (vector<ArtesaWarpUI::Change> const& c, string const& what, std::ostringstream& out, string& err)
{
	vector<shared_ptr<Region> > results;
	if (!ArtesaWarpUI::commit (c, what, err, &results)) {
		return false;
	}
	warp_json (out, results);
	return true;
}

#define REGION "\"regionId\":{\"type\":\"string\"},\"alone\":{\"type\":\"boolean\"}"
#define REGION_HELP                                                                                                                            \
	"Regions of the same track group, or selected, with the same position and length are warped together, in phase (alone: true, only this "    \
	"one). The regions are replaced: go on with the new ids that are returned. "

void
register_warp_tools ()
{
	add ("warp/get", "Warp markers: get",
	     "The warp markers of an audio region: where each one is on the timeline (sample), and what sample of the original audio is heard there.",
	     "{\"type\":\"object\",\"properties\":{\"regionId\":{\"type\":\"string\"}},\"required\":[\"regionId\"],\"additionalProperties\":false}",
	     [] (pt::ptree const& a, std::ostringstream& out, string& err) {
		     shared_ptr<Region> r = region_by_id (get_str (a, "regionId").value_or (""));
		     if (!std::dynamic_pointer_cast<AudioRegion> (r)) {
			     err = "No audio region with that id";
			     return false;
		     }
		     warp_json (out, vector<shared_ptr<Region> > (1, r));
		     return true;
	     });
	add ("warp/add", "Warp markers: add", "Put a warp marker on an audio region, at a position of the timeline (sample, or seconds). Nothing moves until it is moved. " REGION_HELP,
	     "{\"type\":\"object\",\"properties\":{" REGION ",\"sample\":{\"type\":\"integer\"},\"seconds\":{\"type\":\"number\"}},\"required\":[\"regionId\"],\"additionalProperties\":false}",
	     [] (pt::ptree const& a, std::ostringstream& out, string& err) {
		     Regions v;
		     if (!regions_of (a, v, err)) {
			     return false;
		     }
		     auto t = get_time (a, "");
		     if (!t) {
			     err = "Give sample or seconds";
			     return false;
		     }
		     ArtesaWarpUI::Change c;
		     if (!add_at (v, *t, c)) {
			     err = "Out of the region, or less than 10 ms from another marker or from its ends";
			     return false;
		     }
		     return do_commit (vector<ArtesaWarpUI::Change> (1, c), _("add warp marker"), out, err);
	     }, 600);
	add ("warp/move", "Warp markers: move",
	     "Move a warp marker (index from warp/get) to a position of the timeline: the sound under it goes with it, and what is up to the next marker on "
	     "each side is stretched. The ends of the region do not move. " REGION_HELP,
	     "{\"type\":\"object\",\"properties\":{" REGION ",\"index\":{\"type\":\"integer\"},\"sample\":{\"type\":\"integer\"},\"seconds\":{\"type\":\"number\"}},"
	     "\"required\":[\"regionId\",\"index\"],\"additionalProperties\":false}",
	     [] (pt::ptree const& a, std::ostringstream& out, string& err) {
		     Regions v;
		     if (!regions_of (a, v, err)) {
			     return false;
		     }
		     ArtesaWarpUI::Change c { v, ArtesaWarp::markers (v[0]) };
		     int const            i = get_num (a, "index").value_or (-1);
		     auto                 t = get_time (a, "");
		     if (i < 0 || i >= (int)c.map.size () || !t) {
			     err = "No marker with that index, or no sample or seconds";
			     return false;
		     }
		     ArtesaWarpPoint p = c.map[i];
		     c.map             = ArtesaWarpUI::with_ends (c.map, v[0]);
		     auto at           = std::find (c.map.begin (), c.map.end (), p);
		     p.w               = to_source (v[0], *t);
		     at->w             = p.w;
		     ArtesaWarpMap const s = ArtesaWarp::sane (c.map, rate_of (v[0]));
		     if (s != c.map) {
			     err = "Too far: over another marker or the end of the region, or stretched more than 8 times";
			     return false;
		     }
		     return do_commit (vector<ArtesaWarpUI::Change> (1, c), _("move warp marker"), out, err);
	     }, 600);
	add ("warp/remove", "Warp markers: remove", "Remove one warp marker (index from warp/get), or, without index, all of them: the audio is as it was. " REGION_HELP,
	     "{\"type\":\"object\",\"properties\":{\"regionId\":{\"type\":\"string\"},\"alone\":{\"type\":\"boolean\"},\"index\":{\"type\":\"integer\"}},\"required\":[\"regionId\"],\"additionalProperties\":false}",
	     [] (pt::ptree const& a, std::ostringstream& out, string& err) {
		     Regions v;
		     if (!regions_of (a, v, err)) {
			     return false;
		     }
		     ArtesaWarpUI::Change c { v, ArtesaWarp::markers (v[0]) };
		     if (auto i = get_num (a, "index")) {
			     if (*i < 0 || *i >= c.map.size ()) {
				     err = "No marker with that index";
				     return false;
			     }
			     c.map = without (c.map, *i);
		     } else {
			     c.map.clear ();
		     }
		     return do_commit (vector<ArtesaWarpUI::Change> (1, c), _("remove warp marker"), out, err);
	     }, 600);
	add ("warp/quantize", "Quantize audio",
	     "Find the attacks in an audio region (or use its warp markers: useMarkers) and move them to the grid, stretching what is between. grid: editor, "
	     "1/4, 1/8, 1/8T, 1/16, 1/16T, 1/32. swing: 50 (straight) to 75 %. strength: %. within: only attacks closer to a line than this % of half a grid step. "
	     "threshold: dB; sensitivity: 0 to 100. listenTo: id of the region of the group in which to look for attacks (all, if not given). onlyMarkers: put "
	     "markers on the attacks, and move nothing. dryRun: only report. " REGION_HELP,
	     "{\"type\":\"object\",\"properties\":{" REGION ",\"useMarkers\":{\"type\":\"boolean\"},\"grid\":{\"type\":\"string\"},\"swing\":{\"type\":\"number\"},\"strength\":{\"type\":\"number\"},"
	     "\"within\":{\"type\":\"number\"},\"threshold\":{\"type\":\"number\"},\"sensitivity\":{\"type\":\"number\"},\"listenTo\":{\"type\":\"string\"},\"onlyMarkers\":{\"type\":\"boolean\"},"
	     "\"dryRun\":{\"type\":\"boolean\"}},\"required\":[\"regionId\"],\"additionalProperties\":false}",
	     [] (pt::ptree const& a, std::ostringstream& out, string& err) {
		     Regions v;
		     if (!regions_of (a, v, err)) {
			     return false;
		     }
		     ArtesaWarpUI::Quantize o;
		     o.find        = !get_bool (a, "useMarkers").value_or (false);
		     o.swing       = std::max (50., std::min (75., get_num (a, "swing").value_or (50)));
		     o.strength    = std::max (0., std::min (100., get_num (a, "strength").value_or (100)));
		     o.reach       = std::max (0., std::min (100., get_num (a, "within").value_or (100)));
		     o.threshold   = get_num (a, "threshold").value_or (o.threshold);
		     o.sensitivity = std::max (0., std::min (100., get_num (a, "sensitivity").value_or (o.sensitivity)));
		     o.only_mark   = get_bool (a, "onlyMarkers").value_or (false);
		     if (auto g = get_str (a, "grid")) {
			     auto x = std::find_if (std::begin (grids), std::end (grids), [&] (Grid const& y) { return *g == y.id; });
			     if (x == std::end (grids)) {
				     err = "Unknown grid";
				     return false;
			     }
			     o.grid = x->beats;
		     }
		     if (auto l = get_str (a, "listenTo")) {
			     auto x = std::find_if (v.begin (), v.end (), [&] (auto const& r) { return r->id ().to_s () == *l; });
			     if (x == v.end ()) {
				     err = "listenTo is not one of the regions that are warped together";
				     return false;
			     }
			     o.listen = x - v.begin ();
		     }
		     vector<samplepos_t> found;
		     if (o.find) {
			     off_gui_thread ([&] () { found = ArtesaWarpUI::attacks (v, o); });
		     }
		     ArtesaWarpUI::Plan const p = ArtesaWarpUI::plan (v, found, o);
		     if (get_bool (a, "dryRun").value_or (false) || !p.found) {
			     out << "{\"attacks\":" << p.found << ",\"wouldMove\":" << p.moved << ",\"averageDistanceMs\":" << num (p.average) << "}";
			     return true;
		     }
		     ArtesaWarpUI::Change c { v, p.map };
		     return do_commit (vector<ArtesaWarpUI::Change> (1, c), _("quantize audio"), out, err);
	     }, 1800);
}

} // namespace ArtesaRemoteGUI
