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

#include <glibmm/fileutils.h>
#include <glibmm/main.h>
#include <glibmm/miscutils.h>

#include <ytkmm/filechooserdialog.h>
#include <ytkmm/stock.h>
#include <ytkmm/table.h>

#include "ai/audio_util.h"
#include "ai/clap.h"

#include "pbd/compose.h"
#include "pbd/xml++.h"

#include "ardour/dB.h"
#include "ardour/lufs_meter.h"
#include "ardour/session.h"

#include "artesa_reference_window.h"
#include "artesa_remote.h"

#include "pbd/i18n.h"

using namespace ARDOUR;
using std::string;

namespace {

char const* const state_node = X_("ArtesaReference");

/** loudness and true peak of [from, to) */
bool
analyse (ArtesaReference::Audio const& a, double rate, int64_t from, int64_t to, ArtesaJob::Progress const& prog, float& lufs, float& peak)
{
	LUFSMeter m (rate, 2);
	m.integrate (true);
	int64_t const len = to - from;
	int64_t const blk = 8192;
	/* the meter looks at 400 ms blocks: repeat something shorter */
	int64_t const total = std::max<int64_t> (len, rate);
	for (int64_t p = 0; p < total;) {
		int64_t const at = p % len;
		int64_t const n  = std::min (blk, std::min (len - at, total - p));
		float const*  in[2] = { a[0].data () + from + at, a[a.size () > 1 ? 1 : 0].data () + from + at };
		m.run (in, n);
		p += n;
		if (!prog (0.5 + 0.5 * p / total)) {
			return false;
		}
	}
	lufs = m.integrated_loudness ();
	peak = m.max_dbtp ();
	return true;
}

string
db_text (double v)
{
	char b[32];
	if (v <= -100) {
		return "–";
	}
	snprintf (b, sizeof (b), "%.1f", v);
	return b;
}

} // namespace

ReferenceAB&
ReferenceAB::instance ()
{
	static ReferenceAB* r = new ReferenceAB; /* outlives the GUI's static destruction */
	return *r;
}

ReferenceAB::ReferenceAB ()
{
	_timer = Glib::signal_timeout ().connect (sigc::mem_fun (*this, &ReferenceAB::tick), 150);
}

void
ReferenceAB::set_session (Session* s)
{
	SessionHandlePtr::set_session (s);
	ArtesaReference& r = ArtesaReference::instance ();
	_job.cancel ();
	r.set_active (false);
	r.set_audio (std::shared_ptr<ArtesaReference::Audio> (), s ? s->sample_rate () : 48000);
	r.reset_mix ();
	r.set_follow (false);
	_entries.clear ();
	_current     = -1;
	_match       = true;
	_want_active = false;
	_reload = _remeasure = false;
	_audio.reset ();
	_audio_path.clear ();
	_error.clear ();

	if (s) {
		if (XMLNode* n = s->extra_xml (state_node)) {
			bool follow = false;
			n->get_property (X_("match"), _match);
			n->get_property (X_("follow"), follow);
			r.set_follow (follow);
			for (auto const& c : n->children ()) {
				Entry e;
				if (c->name () != X_("Reference") || !c->get_property (X_("path"), e.path)) {
					continue;
				}
				c->get_property (X_("trim"), e.trim_db);
				c->get_property (X_("start"), e.start);
				c->get_property (X_("end"), e.end);
				_entries.push_back (e);
			}
			n->get_property (X_("current"), _current);
			if (_current >= (int)_entries.size ()) {
				_current = -1;
			}
		}
	}
	Changed (); /* EMIT SIGNAL */
}

void
ReferenceAB::save ()
{
	if (!_session) {
		return;
	}
	XMLNode* n = new XMLNode (state_node);
	n->set_property (X_("match"), _match);
	n->set_property (X_("follow"), ArtesaReference::instance ().follow ());
	n->set_property (X_("current"), _current);
	for (auto const& e : _entries) {
		XMLNode* c = n->add_child (X_("Reference"));
		c->set_property (X_("path"), e.path);
		c->set_property (X_("trim"), e.trim_db);
		c->set_property (X_("start"), e.start);
		c->set_property (X_("end"), e.end);
	}
	_session->add_extra_xml (*n); /* replaces the one there was */
	_session->set_dirty ();
}

bool
ReferenceAB::add (string const& path, string& error)
{
	if (!_session) {
		error = _("No session loaded");
		return false;
	}
	if (!Glib::path_is_absolute (path) || !Glib::file_test (path, Glib::FILE_TEST_IS_REGULAR)) {
		error = string_compose (_("No such file: %1"), path);
		return false;
	}
	ArtesaAI::Planar probe;
	double           rate = 0, dur = 0;
	if (!ArtesaAI::SampleIndex::read_audio (path, 0, 0.01, probe, rate, dur, error)) {
		return false;
	}
	for (size_t i = 0; i < _entries.size (); ++i) {
		if (_entries[i].path == path) {
			select (i);
			return true;
		}
	}
	Entry e;
	e.path     = path;
	e.duration = dur;
	_entries.push_back (e);
	select (_entries.size () - 1);
	return true;
}

void
ReferenceAB::remove (int i)
{
	if (i < 0 || i >= (int)_entries.size ()) {
		return;
	}
	_entries.erase (_entries.begin () + i);
	if (i == _current) {
		set_active (false);
		_current = -1;
		_audio.reset ();
		_audio_path.clear ();
		ArtesaReference::instance ().set_audio (_audio, _session ? _session->sample_rate () : 48000);
		if (!_entries.empty ()) {
			select (std::min<int> (i, _entries.size () - 1));
		}
	} else if (i < _current) {
		--_current;
	}
	save ();
	Changed (); /* EMIT SIGNAL */
}

void
ReferenceAB::select (int i)
{
	if (i < 0 || i >= (int)_entries.size ()) {
		return;
	}
	_current = i;
	_error.clear ();
	save ();
	load_current ();
	Changed (); /* EMIT SIGNAL */
}

void
ReferenceAB::apply_range ()
{
	if (_current < 0 || !_audio || !_session) {
		return;
	}
	Entry const& e = _entries[_current];
	double const r = _session->sample_rate ();
	ArtesaReference::instance ().set_range (llrint (e.start * r), e.end > 0 ? llrint (e.end * r) : 0);
}

void
ReferenceAB::load_current ()
{
	if (_current < 0 || !_session) {
		return;
	}
	if (_audio && _audio_path == _entries[_current].path) {
		return;
	}
	if (_job.running ()) {
		_reload = true;
		_job.cancel ();
		return;
	}
	_reload           = false;
	string const path = _entries[_current].path;
	double const sr   = _session->sample_rate ();
	double const s    = _entries[_current].start;
	double const e    = _entries[_current].end;

	/* the one that was playing goes at once: what is heard is what is shown */
	_audio.reset ();
	_audio_path.clear ();
	_want_active = _want_active || ArtesaReference::instance ().active ();
	ArtesaReference::instance ().set_audio (_audio, sr);

	_job.start (
	    [this, path, sr, s, e] (ArtesaJob::Progress const& prog, string& err) {
		    ArtesaAI::Planar in;
		    double           rate = 0, dur = 0;
		    if (!ArtesaAI::SampleIndex::read_audio (path, 0, 0, in, rate, dur, err)) {
			    return false;
		    }
		    if (in.empty () || in[0].empty ()) {
			    err = _("The file is empty");
			    return false;
		    }
		    if (in.size () > 2) {
			    in.resize (2);
		    }
		    std::shared_ptr<ArtesaReference::Audio> a (new ArtesaReference::Audio);
		    for (auto& ch : in) {
			    if (!prog (0.2)) {
				    return false;
			    }
			    if (fabs (rate - sr) < 0.5) {
				    a->push_back (std::move (ch));
				    continue;
			    }
			    std::vector<float> o;
			    if (!ArtesaAI::resample (ch, rate, o, sr, ArtesaAI::resampled_length (ch.size (), rate, sr), err)) {
				    return false;
			    }
			    a->push_back (std::move (o));
		    }
		    int64_t const len  = (*a)[0].size ();
		    int64_t       from = std::min<int64_t> (len, llrint (s * sr));
		    int64_t       to   = e > 0 ? std::min<int64_t> (len, llrint (e * sr)) : len;
		    if (to - from < sr / 20) {
			    from = 0;
			    to   = len;
		    }
		    float l, p;
		    if (!analyse (*a, sr, from, to, prog, l, p)) {
			    return false;
		    }
		    std::lock_guard<std::mutex> lm (_lock);
		    _new_audio = a;
		    _new_lufs  = l;
		    _new_peak  = p;
		    return true;
	    },
	    [this, path] (bool ok, string const& err) {
		    if (_current < 0 || !_session || _entries[_current].path != path || _reload) {
			    return; /* tick() starts the right one */
		    }
		    if (!ok) {
			    _error       = err;
			    _want_active = false;
			    Changed (); /* EMIT SIGNAL */
			    return;
		    }
		    {
			    std::lock_guard<std::mutex> lm (_lock);
			    _audio                      = _new_audio;
			    _entries[_current].lufs     = _new_lufs;
			    _entries[_current].peak_db  = _new_peak;
			    _new_audio.reset ();
		    }
		    _audio_path                 = path;
		    _entries[_current].duration = (*_audio)[0].size () / (double)_session->sample_rate ();
		    ArtesaReference::instance ().set_audio (_audio, _session->sample_rate ());
		    apply_range ();
		    ArtesaReference::instance ().seek (ArtesaReference::instance ().range_start ());
		    tick (); /* the right level before it is heard */
		    if (_want_active) {
			    _want_active = false;
			    ArtesaReference::instance ().set_active (true);
		    }
		    Changed (); /* EMIT SIGNAL */
	    });
}

void
ReferenceAB::measure ()
{
	if (_job.running ()) {
		_remeasure = true;
		return;
	}
	_remeasure = false;
	if (_current < 0 || !_audio) {
		return;
	}
	std::shared_ptr<ArtesaReference::Audio> a    = _audio;
	string const                            path = _audio_path;
	double const                            sr   = _session->sample_rate ();
	int64_t const                           from = ArtesaReference::instance ().range_start ();
	int64_t const                           to   = ArtesaReference::instance ().range_end ();
	_job.start (
	    [this, a, sr, from, to] (ArtesaJob::Progress const& prog, string&) {
		    float l, p;
		    if (!analyse (*a, sr, from, to, prog, l, p)) {
			    return false;
		    }
		    std::lock_guard<std::mutex> lm (_lock);
		    _new_lufs = l;
		    _new_peak = p;
		    return true;
	    },
	    [this, path] (bool ok, string const&) {
		    if (ok && _current >= 0 && _entries[_current].path == path) {
			    std::lock_guard<std::mutex> lm (_lock);
			    _entries[_current].lufs    = _new_lufs;
			    _entries[_current].peak_db = _new_peak;
		    }
		    Changed (); /* EMIT SIGNAL */
	    });
}

bool
ReferenceAB::tick ()
{
	if (!_job.running ()) {
		if (_reload) {
			load_current ();
		} else if (_remeasure) {
			measure ();
		}
	}
	if (_current < 0) {
		return true;
	}
	ArtesaReference& r = ArtesaReference::instance ();
	Entry const&     e = _entries[_current];
	double           g = e.trim_db;
	float const      m = r.mix_integrated ();
	if (_match && m > -69 && e.lufs > -69) {
		g += m - e.lufs;
	}
	_capped = false;
	if (g > 0 && e.peak_db > -100 && e.peak_db + g > 0) {
		/* never louder than full scale */
		g       = std::max (0.0, -(double)e.peak_db);
		_capped = true;
	}
	_applied_db = g;
	r.set_gain (dB_to_coefficient (g));
	return true;
}

void
ReferenceAB::set_trim (double db)
{
	if (_current >= 0) {
		_entries[_current].trim_db = std::max (-40.0, std::min (20.0, db));
		tick ();
		save ();
		Changed (); /* EMIT SIGNAL */
	}
}

void
ReferenceAB::set_range (double start, double end)
{
	if (_current >= 0) {
		_entries[_current].start = std::max (0.0, start);
		_entries[_current].end   = std::max (0.0, end);
		apply_range ();
		measure ();
		save ();
		Changed (); /* EMIT SIGNAL */
	}
}

void
ReferenceAB::set_match (bool yn)
{
	_match = yn;
	tick ();
	save ();
	Changed (); /* EMIT SIGNAL */
}

void
ReferenceAB::set_follow (bool yn)
{
	ArtesaReference::instance ().set_follow (yn);
	save ();
	Changed (); /* EMIT SIGNAL */
}

bool
ReferenceAB::active () const
{
	return ArtesaReference::instance ().active () || _want_active;
}

void
ReferenceAB::set_active (bool yn)
{
	if (yn && _current < 0) {
		yn = false;
	}
	if (yn && !ArtesaReference::instance ().loaded ()) {
		_want_active = true;
		_error.clear ();
		load_current ();
	} else {
		_want_active = false;
		ArtesaReference::instance ().set_active (yn);
	}
	Changed (); /* EMIT SIGNAL */
}

/* ------------------------------------------------------------------ window */

ReferenceWindow&
ReferenceWindow::instance ()
{
	static ReferenceWindow* w = new ReferenceWindow;
	return *w;
}

ReferenceWindow::ReferenceWindow ()
	: ArdourWindow (_("Reference A/B"))
	, _add (_("Add..."))
	, _remove (_("Remove"))
	, _match (_("Match the loudness of the mix"))
	, _follow (_("Follow the transport (same position as the playhead)"))
	, _reset (_("Measure the mix again"))
	, _trim (*Gtk::manage (new Gtk::Adjustment (0, -40, 20, 0.5, 3)), 0, 1)
	, _start (*Gtk::manage (new Gtk::Adjustment (0, 0, 36000, 1, 10)), 0, 1)
	, _end (*Gtk::manage (new Gtk::Adjustment (0, 0, 36000, 1, 10)), 0, 1)
	, _pos (0, 1, 0.1)
	, _ignore (false)
{
	set_border_width (10);
	set_default_size (520, 460);

	Gtk::Label* info = Gtk::manage (new Gtk::Label (
	    _("Compare the mix with finished tracks. The reference takes the place of the master's output: it does not go through the "
	      "master's plugins or fader, and it is never exported.")));
	info->set_line_wrap (true);
	info->set_alignment (0, 0.5);
	info->set_size_request (480, -1);

	_store = Gtk::ListStore::create (_cols);
	_view.set_model (_store);
	_view.append_column (_("Reference"), _cols.name);
	_view.append_column (_("LUFS"), _cols.lufs);
	_view.append_column (_("Length"), _cols.length);
	_view.get_column (0)->set_expand (true);
	_view.set_size_request (-1, 110);
	_view.get_selection ()->signal_changed ().connect (sigc::mem_fun (*this, &ReferenceWindow::row_changed));

	_a.set_text (_("A: Mix"));
	_b.set_text (_("B: Reference"));
	_a.set_name ("monitor button");
	_b.set_name ("monitor button");
	_a.signal_clicked.connect ([] () { ReferenceAB::instance ().set_active (false); });
	_b.signal_clicked.connect ([] () { ReferenceAB::instance ().set_active (true); });

	_add.signal_clicked ().connect (sigc::mem_fun (*this, &ReferenceWindow::add));
	_remove.signal_clicked ().connect (sigc::mem_fun (*this, &ReferenceWindow::remove));
	_reset.signal_clicked ().connect ([] () { ArtesaReference::instance ().reset_mix (); });
	_match.signal_toggled ().connect ([this] () { if (!_ignore) { ReferenceAB::instance ().set_match (_match.get_active ()); } });
	_follow.signal_toggled ().connect ([this] () { if (!_ignore) { ReferenceAB::instance ().set_follow (_follow.get_active ()); } });
	_trim.signal_value_changed ().connect ([this] () { if (!_ignore) { ReferenceAB::instance ().set_trim (_trim.get_value ()); } });
	_start.signal_value_changed ().connect (sigc::mem_fun (*this, &ReferenceWindow::range_changed));
	_end.signal_value_changed ().connect (sigc::mem_fun (*this, &ReferenceWindow::range_changed));
	_pos.set_digits (1);
	_pos.set_draw_value (true);
	_pos.set_value_pos (Gtk::POS_RIGHT);
	_pos.signal_value_changed ().connect ([this] () {
		if (!_ignore && _session) {
			ArtesaReference::instance ().seek (llrint (_pos.get_value () * _session->sample_rate ()));
		}
	});
	_levels.set_alignment (0, 0.5);
	_status.set_alignment (0, 0.5);
	_status.set_line_wrap (true);

	Gtk::HBox* lb = Gtk::manage (new Gtk::HBox (false, 6));
	lb->pack_start (_add, false, false);
	lb->pack_start (_remove, false, false);
	Gtk::HBox* ab = Gtk::manage (new Gtk::HBox (true, 6));
	ab->pack_start (_a, true, true);
	ab->pack_start (_b, true, true);
	ab->set_size_request (-1, 40);

	Gtk::Table* t = Gtk::manage (new Gtk::Table (3, 4));
	t->set_spacings (6);
	auto label = [] (string const& s) {
		Gtk::Label* l = Gtk::manage (new Gtk::Label (s));
		l->set_alignment (1, 0.5);
		return l;
	};
	t->attach (*label (_("Trim (dB):")), 0, 1, 0, 1, Gtk::FILL, Gtk::FILL);
	t->attach (_trim, 1, 2, 0, 1, Gtk::FILL, Gtk::FILL);
	t->attach (*label (_("Loop from (s):")), 0, 1, 1, 2, Gtk::FILL, Gtk::FILL);
	t->attach (_start, 1, 2, 1, 2, Gtk::FILL, Gtk::FILL);
	t->attach (*label (_("to (0 = end):")), 2, 3, 1, 2, Gtk::FILL, Gtk::FILL);
	t->attach (_end, 3, 4, 1, 2, Gtk::FILL, Gtk::FILL);
	t->attach (*label (_("Position (s):")), 0, 1, 2, 3, Gtk::FILL, Gtk::FILL);
	t->attach (_pos, 1, 4, 2, 3, Gtk::EXPAND | Gtk::FILL, Gtk::FILL);

	Gtk::HBox* mb = Gtk::manage (new Gtk::HBox (false, 6));
	mb->pack_start (_match, false, false);
	mb->pack_end (_reset, false, false);

	Gtk::VBox* v = Gtk::manage (new Gtk::VBox (false, 8));
	v->pack_start (*info, false, false);
	v->pack_start (_view, true, true);
	v->pack_start (*lb, false, false);
	v->pack_start (*ab, false, false);
	v->pack_start (*mb, false, false);
	v->pack_start (_levels, false, false);
	v->pack_start (*t, false, false);
	v->pack_start (_follow, false, false);
	v->pack_start (_status, false, false);
	Gtk::Window::add (*v);
	v->show_all ();

	ReferenceAB::instance ().Changed.connect (sigc::mem_fun (*this, &ReferenceWindow::changed));
	Glib::signal_timeout ().connect (sigc::mem_fun (*this, &ReferenceWindow::tick), 200);
	changed ();
}

void
ReferenceWindow::changed ()
{
	ReferenceAB& r = ReferenceAB::instance ();
	set_session (r.session ());
	_ignore = true;
	_store->clear ();
	int n = 0;
	for (auto const& e : r.entries ()) {
		Gtk::TreeModel::Row row = *_store->append ();
		row[_cols.name]         = Glib::path_get_basename (e.path);
		row[_cols.lufs]         = db_text (e.lufs);
		char b[32];
		snprintf (b, sizeof (b), "%d:%02d", (int)e.duration / 60, (int)e.duration % 60);
		row[_cols.length] = e.duration > 0 ? string (b) : string ("–");
		row[_cols.index]  = n;
		if (n == r.current ()) {
			_view.get_selection ()->select (row);
		}
		++n;
	}
	bool const have = r.current () >= 0;
	if (have) {
		ReferenceAB::Entry const& e = r.entries ()[r.current ()];
		_trim.set_value (e.trim_db);
		_start.set_value (e.start);
		_end.set_value (e.end);
		_pos.set_range (0, std::max (1.0, e.duration));
	}
	for (Gtk::Widget* w : { (Gtk::Widget*)&_b, (Gtk::Widget*)&_trim, (Gtk::Widget*)&_start, (Gtk::Widget*)&_end, (Gtk::Widget*)&_pos, (Gtk::Widget*)&_remove }) {
		w->set_sensitive (have);
	}
	_match.set_active (r.match ());
	_follow.set_active (ArtesaReference::instance ().follow ());
	_a.set_active (!r.active ());
	_b.set_active (r.active ());
	_status.set_text (!r.error ().empty () ? r.error () : r.loading () ? string (_("Loading and measuring the reference...")) : string ());
	_ignore = false;
	tick ();
}

bool
ReferenceWindow::tick ()
{
	if (!get_visible () || !_session) {
		return true;
	}
	ReferenceAB&     r = ReferenceAB::instance ();
	ArtesaReference& a = ArtesaReference::instance ();
	float const      m = a.mix_integrated ();
	string           t = string_compose (_("Mix: %1 LUFS    Reference: %2 LUFS    Applied to the reference: %3 dB"), db_text (m),
	                                     r.current () >= 0 ? db_text (r.entries ()[r.current ()].lufs) : string ("–"), db_text (r.applied_gain_db ()));
	if (r.match () && m <= -69) {
		t += string ("\n") + _("Play the mix for a few seconds so that it can be measured; until then the reference is not matched.");
	} else if (r.capped ()) {
		t += string ("\n") + _("The reference would clip at the mix's loudness: it stays at full scale, quieter than the mix.");
	}
	_levels.set_text (t);
	if (a.loaded () && !a.follow ()) {
		_ignore = true;
		_pos.set_value (a.position () / (double)_session->sample_rate ());
		_ignore = false;
	}
	_pos.set_sensitive (r.current () >= 0 && !a.follow ());
	return true;
}

void
ReferenceWindow::row_changed ()
{
	if (_ignore) {
		return;
	}
	Gtk::TreeModel::iterator i = _view.get_selection ()->get_selected ();
	if (i) {
		int const n = (*i)[_cols.index];
		/* not from inside the selection's signal: changed() refills the list */
		Glib::signal_idle ().connect_once ([n] () {
			if (n != ReferenceAB::instance ().current ()) {
				ReferenceAB::instance ().select (n);
			}
		});
	}
}

void
ReferenceWindow::range_changed ()
{
	if (!_ignore) {
		ReferenceAB::instance ().set_range (_start.get_value (), _end.get_value ());
	}
}

void
ReferenceWindow::add ()
{
	Gtk::FileChooserDialog d (*this, _("Add Reference"), Gtk::FILE_CHOOSER_ACTION_OPEN);
	d.add_button (Gtk::Stock::CANCEL, Gtk::RESPONSE_CANCEL);
	d.add_button (Gtk::Stock::ADD, Gtk::RESPONSE_OK);
	d.set_select_multiple (true);
	if (d.run () != Gtk::RESPONSE_OK) {
		return;
	}
	string errors;
	for (auto const& f : d.get_filenames ()) {
		string err;
		if (!ReferenceAB::instance ().add (f, err)) {
			errors += err + "\n";
		}
	}
	if (!errors.empty ()) {
		_status.set_text (errors);
	}
}

void
ReferenceWindow::remove ()
{
	ReferenceAB::instance ().remove (ReferenceAB::instance ().current ());
}

/* --------------------------------------------------------------------- MCP */

namespace ArtesaRemoteGUI {

static void
status_json (std::ostringstream& out)
{
	ReferenceAB&     r = ReferenceAB::instance ();
	ArtesaReference& a = ArtesaReference::instance ();
	auto db = [] (double v) { return v <= -100 ? string ("null") : num (v); };
	double const sr = session () ? session ()->sample_rate () : 48000;

	out << "{\"hearing\":" << q (a.active () ? "reference" : "mix") << ",\"loading\":" << b (r.loading ()) << ",\"match\":" << b (r.match ())
	    << ",\"followTransport\":" << b (a.follow ()) << ",\"mixLufs\":" << db (a.mix_integrated ()) << ",\"mixShortTermLufs\":" << db (a.mix_short_term ())
	    << ",\"appliedGainDb\":" << num (r.applied_gain_db ()) << ",\"limitedToFullScale\":" << b (r.capped ())
	    << ",\"position\":" << num (a.position () / sr) << ",\"error\":" << (r.error ().empty () ? string ("null") : q (r.error ()))
	    << ",\"references\":[";
	int n = 0;
	for (auto const& e : r.entries ()) {
		out << (n ? "," : "") << "{\"index\":" << n << ",\"path\":" << q (e.path) << ",\"current\":" << b (n == r.current ())
		    << ",\"seconds\":" << num (e.duration) << ",\"lufs\":" << db (e.lufs) << ",\"truePeakDb\":" << db (e.peak_db)
		    << ",\"trimDb\":" << num (e.trim_db) << ",\"loopStart\":" << num (e.start) << ",\"loopEnd\":" << num (e.end) << "}";
		++n;
	}
	out << "]}";
}

void
register_reference_tools ()
{
	add ("reference/status", "Reference A/B: status",
	     "The reference tracks of the session, which one is current, whether the mix (A) or the reference (B) is heard, and the "
	     "measured loudness of both. The mix is measured while the transport rolls.",
	     "{\"type\":\"object\",\"properties\":{},\"additionalProperties\":false}",
	     [] (pt::ptree const&, std::ostringstream& out, string&) {
		     status_json (out);
		     return true;
	     });
	add ("reference/add", "Reference A/B: add", "Add a reference track (absolute path of an audio file) and make it the current one. It loads in the background.",
	     "{\"type\":\"object\",\"properties\":{\"path\":{\"type\":\"string\"}},\"required\":[\"path\"],\"additionalProperties\":false}",
	     [] (pt::ptree const& a, std::ostringstream& out, string& err) {
		     if (!ReferenceAB::instance ().add (get_str (a, "path").value_or (""), err)) {
			     return false;
		     }
		     status_json (out);
		     return true;
	     });
	add ("reference/set", "Reference A/B: set",
	     "Change what is heard and how; only what is given. hear: mix (A) or reference (B). index: which reference. match: same loudness as "
	     "the mix. trimDb: extra gain of the current reference. loopStart, loopEnd: seconds (loopEnd 0 = end). followTransport: play from the "
	     "playhead's position. position: seconds. resetMix: measure the mix again. remove: take the current reference off the list.",
	     "{\"type\":\"object\",\"properties\":{\"hear\":{\"type\":\"string\",\"enum\":[\"mix\",\"reference\"]},\"index\":{\"type\":\"integer\"},"
	     "\"match\":{\"type\":\"boolean\"},\"trimDb\":{\"type\":\"number\"},\"loopStart\":{\"type\":\"number\"},\"loopEnd\":{\"type\":\"number\"},"
	     "\"followTransport\":{\"type\":\"boolean\"},\"position\":{\"type\":\"number\"},\"resetMix\":{\"type\":\"boolean\"},\"remove\":{\"type\":\"boolean\"}},"
	     "\"additionalProperties\":false}",
	     [] (pt::ptree const& a, std::ostringstream& out, string& err) {
		     ReferenceAB& r = ReferenceAB::instance ();
		     if (!session ()) {
			     err = "No session loaded";
			     return false;
		     }
		     if (auto v = get_num (a, "index")) {
			     if (*v < 0 || *v >= r.entries ().size ()) {
				     err = "No reference with that index";
				     return false;
			     }
			     r.select ((int)*v);
		     }
		     bool const needs = get_str (a, "hear").value_or ("") == "reference" || get_num (a, "trimDb") || get_num (a, "loopStart")
		                        || get_num (a, "loopEnd") || get_num (a, "position") || get_bool (a, "remove").value_or (false);
		     if (needs && r.current () < 0) {
			     err = "There is no reference: add one with reference/add";
			     return false;
		     }
		     if (auto v = get_bool (a, "match")) {
			     r.set_match (*v);
		     }
		     if (auto v = get_bool (a, "followTransport")) {
			     r.set_follow (*v);
		     }
		     if (auto v = get_num (a, "trimDb")) {
			     r.set_trim (*v);
		     }
		     auto ls = get_num (a, "loopStart"), le = get_num (a, "loopEnd");
		     if (ls || le) {
			     ReferenceAB::Entry const& e = r.entries ()[r.current ()];
			     r.set_range (ls.value_or (e.start), le.value_or (e.end));
		     }
		     if (auto v = get_num (a, "position")) {
			     ArtesaReference::instance ().seek (llrint (std::max (0.0, *v) * session ()->sample_rate ()));
		     }
		     if (get_bool (a, "resetMix").value_or (false)) {
			     ArtesaReference::instance ().reset_mix ();
		     }
		     if (get_bool (a, "remove").value_or (false)) {
			     r.remove (r.current ());
		     }
		     if (auto v = get_str (a, "hear")) {
			     r.set_active (*v == "reference");
		     }
		     status_json (out);
		     return true;
	     });
}

} // namespace ArtesaRemoteGUI
