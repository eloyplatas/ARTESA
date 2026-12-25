/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#include <algorithm>
#include <map>

#include <ytkmm/comboboxtext.h>
#include <ytkmm/label.h>
#include <ytkmm/spinbutton.h>
#include <ytkmm/stock.h>
#include <ytkmm/table.h>

#include "pbd/compose.h"

#include "ardour/midi_model.h"
#include "ardour/midi_region.h"
#include "ardour/midi_track.h"
#include "ardour/parameter_descriptor.h"
#include "ardour/session.h"
#include "ardour/triggerbox.h"

#include "ardour_dialog.h"
#include "artesa_clip_tools.h"
#include "artesa_remote.h"
#include "artesa_scale_ui.h"
#include "editing_context.h"
#include "midi_view.h"

#include "pbd/i18n.h"

using namespace ARDOUR;
using std::shared_ptr;
using std::string;
using std::vector;

typedef ArtesaFitToScale Fit;

vector<string> const&
ArtesaScaleUI::scales ()
{
	static vector<string> v;
	if (v.empty ()) {
		for (auto const& m : MusicalMode::modes_by_tuning) {
			if (m.first == TwelveTone && std::find (v.begin (), v.end (), m.second.name ()) == v.end ()) {
				v.push_back (m.second.name ());
			}
		}
		vector<string> const first = { _("Major"), _("Minor"), _("Harmonic Minor"), _("Melodic Minor Ascending"), _("Pentatonic Major"), _("Pentatonic Minor"), _("Blues Scale") };
		auto                 rank  = [&first] (string const& s) { return std::find (first.begin (), first.end (), s) - first.begin (); };
		std::stable_sort (v.begin (), v.end (), [&] (string const& a, string const& b) { return rank (a) != rank (b) ? rank (a) < rank (b) : (rank (a) == (long)first.size () && a < b); });
	}
	return v;
}

static string
root_name (int n)
{
	return ParameterDescriptor::midi_note_name (n, true, false);
}

Fit::Notes
ArtesaScaleUI::notes_of (shared_ptr<MidiRegion> r)
{
	Fit::Notes            v;
	shared_ptr<MidiModel> m = r->model ();
	if (m) {
		MidiModel::ReadLock lock (m->read_lock ());
		int64_t const       a = r->start ().beats ().to_ticks ();
		int64_t const       b = a + r->length ().beats ().to_ticks ();
		for (auto const& n : m->notes ()) {
			int64_t const t = n->time ().to_ticks ();
			if (t >= a && t < b) {
				v.insert (n);
			}
		}
	}
	return v;
}

namespace {

class FitDialog : public ArdourDialog
{
public:
	typedef std::function<void (Fit&)> Try; ///< see what it would do, and nothing else

	FitDialog (MusicalKey const* key, string const& what, Try const& t)
		: ArdourDialog (_("Fit to Scale"), true)
		, _try (t)
		, _degrees (*Gtk::manage (new Gtk::Adjustment (0, -21, 21, 1, 7)), 0, 0)
	{
		for (int n = 0; n < 12; ++n) {
			_root.append_text (root_name (n));
		}
		_root.set_active (key ? ((int)key->root ()) % 12 : 0);
		vector<string> names = ArtesaScaleUI::scales ();
		if (key && std::find (names.begin (), names.end (), key->mode_name ()) == names.end ()) {
			_own.reset (new MusicalKey (*key)); /* made by the user */
			names.push_back (key->mode_name ());
		}
		for (auto const& s : names) {
			_mode.append_text (s);
		}
		_mode.set_active_text (key ? key->mode_name () : names[0]);

		_outside.append_text (_("To the nearest one"));
		_outside.append_text (_("Down"));
		_outside.append_text (_("Up"));
		_outside.append_text (_("Leave them"));
		_outside.set_active (last_outside);

		Gtk::Table* tb = Gtk::manage (new Gtk::Table (3, 3));
		tb->set_spacings (6);
		int  row = 0;
		auto add = [&] (string const& l, Gtk::Widget& w, int cols) {
			Gtk::Label* lb = Gtk::manage (new Gtk::Label (l));
			lb->set_alignment (1, 0.5);
			tb->attach (*lb, 0, 1, row, row + 1, Gtk::FILL, Gtk::FILL);
			tb->attach (w, 1, 1 + cols, row, row + 1, Gtk::EXPAND | Gtk::FILL, Gtk::FILL);
		};
		add (_("Scale:"), _root, 1);
		tb->attach (_mode, 2, 3, row, row + 1, Gtk::EXPAND | Gtk::FILL, Gtk::FILL);
		++row;
		add (_("Notes that are not in it:"), _outside, 2);
		++row;
		add (_("Then move, in steps of the scale:"), _degrees, 1);
		_interval.set_alignment (0, 0.5);
		tb->attach (_interval, 2, 3, row, row + 1, Gtk::EXPAND | Gtk::FILL, Gtk::FILL);

		Gtk::Label* info = Gtk::manage (new Gtk::Label (what));
		for (Gtk::Label* l : { info, &_status }) {
			l->set_alignment (0, 0.5);
			l->set_line_wrap ();
			l->set_size_request (440, -1);
		}
		get_vbox ()->set_spacing (10);
		get_vbox ()->set_border_width (8);
		get_vbox ()->pack_start (*info, false, false);
		get_vbox ()->pack_start (*tb, false, false);
		get_vbox ()->pack_start (_status, false, false);
		get_vbox ()->show_all ();
		add_button (Gtk::Stock::CANCEL, Gtk::RESPONSE_CANCEL);
		_apply = add_button (Gtk::Stock::APPLY, Gtk::RESPONSE_OK);
		set_default_response (Gtk::RESPONSE_OK);

		for (Gtk::ComboBoxText* c : { &_root, &_mode, &_outside }) {
			c->signal_changed ().connect (sigc::mem_fun (*this, &FitDialog::update));
		}
		_degrees.signal_value_changed ().connect (sigc::mem_fun (*this, &FitDialog::update));
		update ();
	}

	Fit get () const
	{
		int const    root = std::max (0, _root.get_active_row_number ());
		string const mode = _mode.get_active_text ();
		last_outside      = std::max (0, _outside.get_active_row_number ());
		return Fit (_own && mode == _own->mode_name () ? MusicalKey (root, static_cast<MusicalMode const&> (*_own)) : MusicalKey (root, mode), (Fit::Outside)last_outside, _degrees.get_value_as_int ());
	}

private:
	void update ()
	{
		static char const* const names[] = { "", N_("a second"), N_("a third"), N_("a fourth"), N_("a fifth"), N_("a sixth"), N_("a seventh"), N_("an octave") };
		int const                d       = _degrees.get_value_as_int ();
		/* these names go for scales of seven notes */
		Fit          f     = get ();
		string const mode  = _mode.get_active_text ();
		size_t const size  = _own && mode == _own->mode_name () ? _own->elements ().size () : MusicalMode (mode).elements ().size ();
		bool const   named = d && abs (d) <= 7 && size == 7;
		_interval.set_text (named ? string_compose (d > 0 ? _("%1 up") : _("%1 down"), _(names[abs (d)])) : "");

		_try (f);
		Fit::Result const& r = f.result ();
		string             s;
		if (!r.notes) {
			s = _("There are no notes.");
		} else {
			s = string_compose (_("%1 notes, %2 of them not in the scale. %3 change."), r.notes, r.outside, r.changed + r.merged);
			if (r.merged) {
				s += string_compose (_("\n%1 go away: they become the same note as another one at the same time."), r.merged);
			}
			if (r.cut) {
				s += string_compose (_("\n%1 are cut short: the same note begins again before they end."), r.cut);
			}
		}
		_status.set_text (s);
		_apply->set_sensitive (r.changed + r.merged > 0);
	}

	Try                         _try;
	std::unique_ptr<MusicalKey> _own;
	Gtk::ComboBoxText           _root, _mode, _outside;
	Gtk::SpinButton             _degrees;
	Gtk::Label                  _interval, _status;
	Gtk::Button*                _apply;
	static int                  last_outside;
};

int FitDialog::last_outside = 0;

void
dry_run (Fit& f, shared_ptr<MidiModel> m, Fit::Notes const& n)
{
	vector<Fit::Notes> v (1, n);
	if (m) {
		delete f (m, Temporal::Beats (), v);
	}
}

/** the track that a clip is on */
MusicalKey const*
key_of (shared_ptr<Trigger> t, Session* s)
{
	shared_ptr<RouteList const> rl = s->get_routes ();
	for (auto const& r : *rl) {
		if (r->triggerbox () && r->triggerbox ().get () == &t->box ()) {
			return r->key ();
		}
	}
	return s->key ();
}

/** @return notes changed, or -1 */
int
apply_to_clip (shared_ptr<Trigger> t, Session* s, Fit& f, string& err)
{
	/* no copy of the clip if there is nothing to change */
	shared_ptr<MidiRegion> r    = std::dynamic_pointer_cast<MidiRegion> (t->the_region ());
	Fit                    test = f;
	if (r) {
		dry_run (test, r->model (), ArtesaScaleUI::notes_of (r));
		if (test.result ().changed + test.result ().merged == 0) {
			f = test;
			return 0;
		}
	}
	return ArtesaClipTools::edit_notes (t, s, f, err) ? f.result ().changed + f.result ().merged : -1;
}

} // namespace

void
ArtesaScaleUI::fit_views (EditingContext& ec, vector<MidiView*> const& all)
{
	vector<MidiView*> const views = ec.filter_to_unique_midi_region_views (all);
	if (views.empty ()) {
		return;
	}
	bool selected = false;
	for (auto const& v : views) {
		selected |= v->selection_size () > 0;
	}
	shared_ptr<MidiTrack> mt = views[0]->midi_track ();
	Session*              s  = ec.session ();
	FitDialog d (mt ? mt->key () : s ? s->key () : 0, selected ? _("The selected notes.") : _("All the notes: none are selected."), [&] (Fit& f) {
		for (auto const& v : views) {
			delete ec.apply_midi_note_edit_op_to_region (f, *v);
		}
	});
	if (d.run () == Gtk::RESPONSE_OK) {
		Fit f = d.get ();
		d.hide ();
		ec.apply_midi_note_edit_op (f, views);
	}
}

void
ArtesaScaleUI::step (EditingContext& ec, vector<MidiView*> const& all, int degrees)
{
	/* each track may have a scale of its own */
	std::map<MusicalKey const*, vector<MidiView*> > keys;
	for (auto const& v : ec.filter_to_unique_midi_region_views (all)) {
		shared_ptr<MidiTrack> mt = v->midi_track ();
		MusicalKey const*     k  = mt ? mt->key () : ec.session () ? ec.session ()->key () : 0;
		if (k && v->selection_size () > 0) {
			keys[k].push_back (v);
		}
	}
	for (auto const& k : keys) {
		Fit f (*k.first, Fit::Stay, degrees);
		ec.apply_midi_note_edit_op (f, k.second);
	}
}

void
ArtesaScaleUI::fit_clip (shared_ptr<Trigger> t, Session* s)
{
	shared_ptr<MidiRegion> r = t ? std::dynamic_pointer_cast<MidiRegion> (t->the_region ()) : shared_ptr<MidiRegion> ();
	if (!r || !s) {
		return;
	}
	Fit::Notes const notes = ArtesaScaleUI::notes_of (r);
	FitDialog        d (key_of (t, s), string_compose (_("Clip '%1'."), t->name ()), [&] (Fit& f) { dry_run (f, r->model (), notes); });
	if (d.run () == Gtk::RESPONSE_OK) {
		Fit    f = d.get ();
		string err;
		d.hide ();
		if (apply_to_clip (t, s, f, err) < 0) {
			PBD::error << err << endmsg;
		}
	}
}

/* --------------------------------------------------------------------- MCP */

namespace ArtesaRemoteGUI {

static void
key_json (std::ostringstream& out, MusicalKey const* k)
{
	if (!k) {
		out << "null";
		return;
	}
	out << "{\"root\":" << q (root_name (((int)k->root ()) % 12)) << ",\"scale\":" << q (k->mode_name ()) << "}";
}

/** root and scale; or `fallback` if there are none */
static std::unique_ptr<MusicalKey>
read_key (pt::ptree const& a, MusicalKey const* fallback, string& err)
{
	std::unique_ptr<MusicalKey> k;
	auto                        root = get_str (a, "root"), scale = get_str (a, "scale");
	if (!root && !scale) {
		if (fallback) {
			k.reset (new MusicalKey (*fallback));
		} else {
			err = "Give root and scale";
		}
		return k;
	}
	int r = fallback ? ((int)fallback->root ()) % 12 : 0;
	if (root) {
		static char const* const letters = "C D EF G A B";
		size_t const             l       = root->empty () ? string::npos : string (letters).find (toupper ((*root)[0]));
		string const             rest    = root->empty () ? "" : root->substr (1);
		if (l == string::npos || (*root)[0] == ' ' || (rest != "" && rest != "#" && rest != "b")) {
			err = "root: C, C#, Db, D ... B";
			return k;
		}
		r = (l + (rest == "#" ? 1 : rest == "b" ? 11 : 0)) % 12;
	}
	string const name = scale ? *scale : fallback ? fallback->mode_name () : string (_("Major"));
	if (std::find (ArtesaScaleUI::scales ().begin (), ArtesaScaleUI::scales ().end (), name) == ArtesaScaleUI::scales ().end ()) {
		err = "Unknown scale (see scale/list)";
		return k;
	}
	k.reset (new MusicalKey (r, name));
	return k;
}

#define KEY "\"root\":{\"type\":\"string\"},\"scale\":{\"type\":\"string\"}"

void
register_scale_tools ()
{
	add ("scale/list", "Scales: list", "The scales there are, and the one that the session and each MIDI track use.",
	     "{\"type\":\"object\",\"properties\":{},\"additionalProperties\":false}",
	     [] (pt::ptree const&, std::ostringstream& out, string&) {
		     out << "{\"scales\":[";
		     bool first = true;
		     for (auto const& s : ArtesaScaleUI::scales ()) {
			     out << (first ? "" : ",") << q (s);
			     first = false;
		     }
		     out << "],\"session\":";
		     key_json (out, session () ? session ()->key () : 0);
		     out << ",\"tracks\":[";
		     first = true;
		     if (session ()) {
			     shared_ptr<RouteList const> rl = session ()->get_routes ();
			     for (auto const& r : *rl) {
				     if (std::dynamic_pointer_cast<MidiTrack> (r)) {
					     out << (first ? "" : ",") << "{\"trackId\":" << q (r->id ().to_s ()) << ",\"name\":" << q (r->name ()) << ",\"own\":" << b (r->own_scale ()) << ",\"key\":";
					     key_json (out, r->key ());
					     out << "}";
					     first = false;
				     }
			     }
		     }
		     out << "]}";
		     return true;
	     });
	add ("scale/fit", "Fit notes to a scale",
	     "Move the notes of a MIDI region (regionId), or of a MIDI clip of the cue page (trackId and scene, A, B...), into a scale, and transpose them along it. "
	     "root (C, C#, Db...) and scale (see scale/list): the track's own if not given. outside: what to do with notes that are not in the scale: nearest, "
	     "lower, higher or stay. degrees: then move up or down by so many steps of the scale (2: a third). Notes that become the same as another at the same time "
	     "are removed. dryRun: only count.",
	     "{\"type\":\"object\",\"properties\":{\"regionId\":{\"type\":\"string\"},\"trackId\":{\"type\":\"string\"},\"scene\":{\"type\":\"string\"}," KEY
	     ",\"outside\":{\"type\":\"string\",\"enum\":[\"nearest\",\"lower\",\"higher\",\"stay\"]},\"degrees\":{\"type\":\"integer\"},\"dryRun\":{\"type\":\"boolean\"}},\"additionalProperties\":false}",
	     [] (pt::ptree const& a, std::ostringstream& out, string& err) {
		     if (!session ()) {
			     err = "No session loaded";
			     return false;
		     }
		     shared_ptr<Trigger>    t;
		     shared_ptr<MidiRegion> r;
		     MusicalKey const*      k = session ()->key ();
		     if (auto id = get_str (a, "regionId")) {
			     r = std::dynamic_pointer_cast<MidiRegion> (region_by_id (*id));
			     if (r) {
				     shared_ptr<RouteList const> rl = session ()->get_routes ();
				     for (auto const& x : *rl) {
					     shared_ptr<Track> tr = std::dynamic_pointer_cast<Track> (x);
					     if (tr && r->playlist () && tr->playlist () == r->playlist ()) {
						     k = x->key ();
					     }
				     }
			     }
		     } else {
			     if (!clip_arg (a, t, err)) {
				     return false;
			     }
			     r = std::dynamic_pointer_cast<MidiRegion> (t->the_region ());
			     k = key_of (t, session ());
		     }
		     if (!r || !r->model ()) {
			     err = "No MIDI region or clip there";
			     return false;
		     }
		     std::unique_ptr<MusicalKey> key = read_key (a, k, err);
		     if (!key) {
			     return false;
		     }
		     string const o  = get_str (a, "outside").value_or ("nearest");
		     int const    od = o == "nearest" ? Fit::Nearest : o == "lower" ? Fit::Lower : o == "higher" ? Fit::Higher : o == "stay" ? Fit::Stay : -1;
		     int const    dg = get_num (a, "degrees").value_or (0);
		     if (od < 0 || abs (dg) > 70) {
			     err = "outside: nearest, lower, higher or stay; degrees: up to 70";
			     return false;
		     }
		     Fit        f (*key, (Fit::Outside)od, dg);
		     bool const dry = get_bool (a, "dryRun").value_or (false);
		     if (dry) {
			     dry_run (f, r->model (), ArtesaScaleUI::notes_of (r));
		     } else if (t) {
			     if (apply_to_clip (t, session (), f, err) < 0) {
				     return false;
			     }
		     } else {
			     vector<Fit::Notes> v (1, ArtesaScaleUI::notes_of (r));
			     if (PBD::Command* c = f (r->model (), Temporal::Beats (), v)) {
				     r->model ()->apply_diff_command_as_commit (*session (), c);
			     }
		     }
		     Fit::Result const& x = f.result ();
		     out << "{\"key\":";
		     key_json (out, key.get ());
		     out << ",\"notes\":" << x.notes << ",\"notInScale\":" << x.outside << ",\"changed\":" << x.changed << ",\"removed\":" << x.merged << ",\"cutShort\":" << x.cut << "}";
		     return true;
	     });
}

} // namespace ArtesaRemoteGUI
