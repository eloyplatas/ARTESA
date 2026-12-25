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
#include <set>

#include "ardour/artesa_scale.h"

#include "pbd/i18n.h"

using namespace ARDOUR;

ArtesaFitToScale::ArtesaFitToScale (MusicalKey const& key, Outside o, int degrees)
	: _outside (o)
	, _degrees (degrees)
{
	for (int n = 0; n < 128; ++n) {
		/* the key leaves out the lowest notes: go by an octave in the middle */
		if (key.in_key (60 + n % 12)) {
			_scale.push_back (n);
		}
	}
}

std::string
ArtesaFitToScale::name () const
{
	return _degrees ? _("transpose in scale") : _("fit to scale");
}

int
ArtesaFitToScale::pitch (int note) const
{
	if (_scale.empty ()) {
		return note;
	}
	/* the first one that is not below */
	int const n  = _scale.size ();
	int       hi = std::lower_bound (_scale.begin (), _scale.end (), note) - _scale.begin ();
	int       at, extra = 0;

	if (hi < n && _scale[hi] == note) {
		at = hi;
	} else {
		int const lo = hi - 1;
		if (lo < 0) {
			at = hi;
		} else if (hi >= n) {
			at = lo;
		} else if (_outside == Higher || (_outside == Nearest && _scale[hi] - note < note - _scale[lo])) {
			at = hi;
		} else {
			at = lo;
		}
		if (_outside == Stay) {
			if (_degrees == 0) {
				return note;
			}
			extra = note - _scale[at];
		}
	}

	/* off the keyboard: the same note in the last octave that has it */
	int const octave = std::count_if (_scale.begin (), _scale.end (), [] (int x) { return x < 12; });
	int       to     = at + _degrees;
	while (to < 0) {
		to += octave;
	}
	while (to >= n) {
		to -= octave;
	}
	return std::max (0, std::min (127, _scale[to] + extra));
}

PBD::Command*
ArtesaFitToScale::operator() (std::shared_ptr<MidiModel> model, Temporal::Beats, std::vector<Notes>& seqs)
{
	typedef MidiModel::NoteDiffCommand Diff;
	typedef MidiModel::NotePtr         NotePtr;

	std::map<NotePtr, int> to; /* what changes */
	for (auto const& s : seqs) {
		for (auto const& n : s) {
			++_result.notes;
			if (!std::binary_search (_scale.begin (), _scale.end (), (int)n->note ())) {
				++_result.outside;
			}
			int const p = pitch (n->note ());
			if (p != n->note ()) {
				to[n] = p;
			}
		}
	}
	if (to.empty ()) {
		return 0;
	}

	struct Item {
		NotePtr n;
		bool    moved;
		int64_t start, end;
	};
	/* The same key cannot be pressed twice: see what becomes of notes that meet,
	 * also with those that were not to be changed */
	std::map<std::pair<int, int>, std::vector<Item> > keys;
	{
		MidiModel::ReadLock lock (model->read_lock ());
		for (auto const& n : model->notes ()) {
			auto const    i = to.find (n);
			int64_t const t = n->time ().to_ticks ();
			keys[std::make_pair ((int)n->channel (), i == to.end () ? (int)n->note () : i->second)].push_back (Item { n, i != to.end (), t, t + n->length ().to_ticks () });
		}
	}

	int64_t const              together = Temporal::ticks_per_beat / 32; /* played as one */
	std::set<NotePtr>          gone;
	std::map<NotePtr, int64_t> length;
	for (auto& k : keys) {
		std::vector<Item>& v = k.second; /* in order of time */
		std::stable_sort (v.begin (), v.end (), [] (Item const& a, Item const& b) { return a.start < b.start; });
		Item* last = 0;
		for (auto& i : v) {
			if (last && (last->moved || i.moved)) {
				if (i.start - last->start <= together) {
					/* the one that was there stays, or the longer one */
					bool const second = last->moved == i.moved ? i.end > last->end : last->moved;
					gone.insert (second ? last->n : i.n);
					++_result.merged;
					if (second) {
						length.erase (last->n);
						last = &i;
					}
					continue;
				}
				if (last->end > i.start) {
					last->end       = i.start;
					length[last->n] = i.start - last->start;
					++_result.cut;
				}
			}
			last = &i;
		}
	}

	Diff* cmd = new Diff (model, name ());
	for (auto const& n : gone) {
		cmd->remove (n);
	}
	for (auto const& t : to) {
		if (!gone.count (t.first)) {
			cmd->change (t.first, Diff::NoteNumber, (uint8_t)t.second);
			++_result.changed;
		}
	}
	for (auto const& l : length) {
		if (!gone.count (l.first)) {
			cmd->change (l.first, Diff::Length, Temporal::Beats::ticks (l.second));
		}
	}
	return cmd;
}
