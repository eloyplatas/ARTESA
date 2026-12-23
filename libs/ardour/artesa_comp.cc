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

#include "pbd/compose.h"

#include "ardour/artesa_comp.h"
#include "ardour/audioregion.h"
#include "ardour/playlist.h"
#include "ardour/playlist_factory.h"
#include "ardour/region_factory.h"
#include "ardour/route_group.h"
#include "ardour/session.h"
#include "ardour/session_playlists.h"
#include "ardour/track.h"

#include "pbd/i18n.h"

using namespace ARDOUR;
using namespace Temporal;
using std::shared_ptr;
using std::string;
using std::vector;

namespace {

typedef vector<shared_ptr<Region> > Regions;

/** exclusive end */
timepos_t
end_of (shared_ptr<Region> const& r)
{
	return r->position () + r->length ();
}


Regions
regions_of (shared_ptr<Playlist> pl)
{
	Regions r;
	pl->foreach_region ([&r] (shared_ptr<Region> x) { r.push_back (x); });
	std::stable_sort (r.begin (), r.end (), [] (shared_ptr<Region> const& a, shared_ptr<Region> const& b) {
		return a->position () != b->position () ? a->position () < b->position () : a->layer () < b->layer ();
	});
	return r;
}

/** the same, lowest layer first */
Regions
by_layer (Regions r)
{
	std::stable_sort (r.begin (), r.end (), [] (shared_ptr<Region> const& a, shared_ptr<Region> const& b) { return a->layer () < b->layer (); });
	return r;
}

/** A copy with the same source. (RegionFactory's plain copy gives a MIDI
 * region a file of its own, if the session is set so, and then it would not be
 * known as part of the same take.) */
shared_ptr<Region>
copy_of (shared_ptr<Region> r)
{
	PBD::PropertyList plist;
	plist.add (Properties::name, r->name ());
	plist.add (Properties::whole_file, false);
	return RegionFactory::create (r, plist, true);
}

shared_ptr<Playlist>
new_lane (Track& t, string const& pgroup)
{
	Session& s = t.session ();
	string   name;
	for (int n = 1; n < 10000; ++n) {
		name = string_compose (_("%1 take %2"), t.name (), n);
		if (!s.playlists ()->by_name (name)) {
			break;
		}
	}
	shared_ptr<Playlist> pl = PlaylistFactory::create (t.data_type (), s, name, false);
	if (pl) {
		pl->set_orig_track_id (t.id ());
		pl->set_pgroup_id (pgroup);
	}
	return pl;
}

bool
overlaps (Regions const& in, shared_ptr<Region> r)
{
	for (auto const& x : in) {
		if (x->position () < end_of (r) && r->position () < end_of (x)) {
			return true;
		}
	}
	return false;
}

/** spread regions (oldest first) over as few lanes as possible without
 * overlaps, never putting one in an older lane than something it covers */
vector<Regions>
spread (Regions const& rs)
{
	vector<Regions> lanes;
	for (auto const& r : rs) {
		size_t n = lanes.size ();
		while (n > 0 && !overlaps (lanes[n - 1], r)) {
			--n;
		}
		if (n == lanes.size ()) {
			lanes.push_back (Regions ());
		}
		lanes[n].push_back (r);
	}
	return lanes;
}

int
add_lanes (Track& t, Regions const& rs, string const& pgroup)
{
	int n = 0;
	for (auto const& l : spread (rs)) {
		++n;
		shared_ptr<Playlist> pl = new_lane (t, pgroup.empty () ? pgroup : string_compose ("%1/%2", pgroup, n));
		if (!pl) {
			return n - 1;
		}
		for (auto const& r : l) {
			pl->add_region (copy_of (r), r->position ());
		}
	}
	if (n > 0) {
		t.PlaylistAdded (); /* EMIT SIGNAL */
	}
	return n;
}

/** Two regions with the same source and the same value here are parts of the
 * same take, at its original place. */
int64_t
alignment (shared_ptr<Region> r)
{
	if (r->data_type () == DataType::MIDI) { /* whatever the playlist's time domain */
		return r->position ().beats ().to_ticks () - r->start ().beats ().to_ticks ();
	}
	return r->position_sample () - r->start_sample ();
}

bool
same_take (shared_ptr<Region> a, shared_ptr<Region> b)
{
	return a->source (0) == b->source (0) && llabs (alignment (a) - alignment (b)) <= 2;
}

void
copy_fade (shared_ptr<AudioRegion> from, shared_ptr<AudioRegion> to, bool in)
{
	if (in) {
		*to->inverse_fade_in () = *from->inverse_fade_in (); /* set_fade_in() leaves it as it was */
		to->set_fade_in (from->fade_in ());
		to->set_fade_in_active (from->fade_in_active ());
	} else {
		*to->inverse_fade_out () = *from->inverse_fade_out ();
		to->set_fade_out (from->fade_out ());
		to->set_fade_out_active (from->fade_out_active ());
	}
}

/** the same place, to a sample (or tick) */
bool
same_place (timepos_t const& a, timepos_t const& b)
{
	if (a.time_domain () == BeatTime && b.time_domain () == BeatTime) {
		return a.beats () == b.beats ();
	}
	return a.samples () == b.samples ();
}

/* An edit is worked out on a Draft and then applied to the comp in one go:
 * the playlist only sees regions that stay. Regions are never changed, only
 * replaced, because undo would miss changes to a region that also leaves the
 * playlist. */
class Draft
{
public:
	Draft (shared_ptr<Playlist> pl)
		: audio (pl->data_type () == DataType::AUDIO)
		, _pl (pl)
		, _regions (by_layer (regions_of (pl)))
		, _before (_regions)
	{
	}

	bool const audio;

	Regions const& layers () const { return _regions; }

	bool covered (timepos_t const& t, shared_ptr<Region> const& except) const
	{
		for (auto const& r : _regions) {
			if (r != except && !(t < r->position ()) && t < end_of (r)) {
				return true;
			}
		}
		return false;
	}

	void add (shared_ptr<Region> r) { _regions.push_back (r); }
	void remove (shared_ptr<Region> r) { _regions.erase (std::find (_regions.begin (), _regions.end (), r)); }
	void replace (shared_ptr<Region> r, Regions const& with)
	{
		auto i = _regions.erase (std::find (_regions.begin (), _regions.end (), r));
		_regions.insert (i, with.begin (), with.end ());
	}
	void raise (shared_ptr<Region> r)
	{
		remove (r);
		add (r);
	}

	/** @return false if there is nothing to change */
	bool apply ()
	{
		if (_regions == _before) {
			return false;
		}
		_pl->clear_changes ();
		_pl->clear_owned_changes ();
		_pl->freeze ();
		for (auto const& r : _before) {
			if (std::find (_regions.begin (), _regions.end (), r) == _regions.end ()) {
				_pl->remove_region (r);
			}
		}
		for (auto const& r : _regions) {
			if (std::find (_before.begin (), _before.end (), r) == _before.end ()) {
				_pl->add_region (r, r->position ());
			}
		}
		for (auto const& r : _regions) {
			_pl->raise_region_to_top (r);
		}
		_pl->thaw ();
		_pl->rdiff_and_add_command (&_pl->session ());
		return true;
	}

private:
	shared_ptr<Playlist> _pl;
	Regions              _regions; /* in layer order */
	Regions              _before;
};

/** `src` cut to [start, end), as a new region at `start` */
shared_ptr<Region>
piece_of (shared_ptr<Region> src, timepos_t const& start, timepos_t const& end)
{
	timecnt_t const   off = src->position ().distance (start);
	PBD::PropertyList plist;
	plist.add (Properties::start, src->start () + off);
	plist.add (Properties::length, start.distance (end));
	plist.add (Properties::name, src->name ());
	plist.add (Properties::whole_file, false);
	plist.add (Properties::automatic, true);
	plist.add (Properties::layer, 0);
	shared_ptr<Region> r = RegionFactory::create (src, off, plist, true);
	r->set_position (start);
	return r;
}

/** take [a, b) out of every region */
void
cut (Draft& d, timepos_t const& a, timepos_t const& b)
{
	Regions const rs (d.layers ());
	for (auto const& c : rs) {
		timepos_t const p = c->position ();
		timepos_t const e = end_of (c);
		if (!(p < b) || !(a < e) || same_place (p, b) || same_place (a, e)) {
			continue;
		}
		shared_ptr<AudioRegion> ac = std::dynamic_pointer_cast<AudioRegion> (c);
		Regions                 with;

		if (p < a && !same_place (p, a)) {
			with.push_back (piece_of (c, p, a));
			if (ac) {
				shared_ptr<AudioRegion> al = std::dynamic_pointer_cast<AudioRegion> (with.back ());
				copy_fade (ac, al, true);
				al->set_default_fade_out ();
			}
		}
		if (b < e && !same_place (b, e)) {
			with.push_back (piece_of (c, b, e));
			if (ac) {
				shared_ptr<AudioRegion> ar = std::dynamic_pointer_cast<AudioRegion> (with.back ());
				ar->set_default_fade_in ();
				copy_fade (ac, ar, false);
			}
		}
		d.replace (c, with);
	}
}

/* Every boundary in the comp is made the same way: the piece on the right
 * starts a crossfade earlier than the boundary, with a fade-in, and lies on
 * top of the piece on the left, which ends at the boundary. */

/** is all of [a, b) this take already, with nothing on top? */
bool
already_there (Draft const& d, shared_ptr<Region> r, timepos_t const& a, timepos_t const& b)
{
	shared_ptr<Region> top;
	for (auto const& c : d.layers ()) {
		if (!(c->position () < b) || !(a < end_of (c)) || same_place (c->position (), b) || same_place (a, end_of (c))) {
			continue;
		}
		top = c;
	}
	return top && !top->muted () && same_take (top, r) && !(a < top->position ()) && !(end_of (top) < b);
}

/** put [a, b) of region `r` of a lane into the comp */
void
put (Draft& d, shared_ptr<Region> r, timepos_t const& a, timepos_t const& b, samplecnt_t xf)
{
	if (already_there (d, r, a, b)) {
		return;
	}

	cut (d, a, b);

	/* neighbours: the ones that are heard */
	shared_ptr<Region> left, right;
	{
		Regions const rs (d.layers ());
		for (auto const& c : rs) {
			if (same_place (end_of (c), a)) {
				if (d.audio && c->length_samples () <= xf && d.covered (c->position (), c)) {
					/* the head of a crossfade whose piece has just been
					 * replaced, over the end of the piece before it */
					d.remove (c);
					continue;
				}
				left = c;
			} else if (same_place (c->position (), b)) {
				if (d.audio && c->length_samples () <= xf && d.covered (c->position (), c) && d.covered (end_of (c), c)) {
					/* what is left of a piece, under the next one's crossfade */
					d.remove (c);
					continue;
				}
				right = c;
			}
		}
	}

	/* `n`, the new piece, goes on top. What was heard over the pieces that it
	 * joins, or over the piece after, has to stay over them. */
	Regions const      before (d.layers ());
	shared_ptr<Region> joined_left, joined_right;

	timepos_t               ps = a;
	timepos_t               pe = b;
	shared_ptr<AudioRegion> fade_in_from, fade_out_from;
	samplecnt_t             head = 0;

	if (left && same_take (left, r) && !(left->position () < r->position ())) {
		/* the piece before is the same take: one longer piece */
		ps           = left->position ();
		fade_in_from = std::dynamic_pointer_cast<AudioRegion> (left);
		joined_left  = left;
		d.remove (left);
	} else if (d.audio && left) {
		head = std::min<samplecnt_t> (xf, std::max<samplecnt_t> (0, a.samples () - r->position_sample ()));
		ps   = timepos_t (a.samples () - head);
	} else if (d.audio && same_place (a, r->position ())) {
		fade_in_from = std::dynamic_pointer_cast<AudioRegion> (r);
	}

	if (right && same_take (right, r) && !(end_of (r) < end_of (right))) {
		pe            = end_of (right);
		fade_out_from = std::dynamic_pointer_cast<AudioRegion> (right);
		joined_right  = right;
		d.remove (right);
		right.reset ();
	} else if (d.audio && !right && same_place (b, end_of (r))) {
		fade_out_from = std::dynamic_pointer_cast<AudioRegion> (r);
	}

	shared_ptr<Region>      n  = piece_of (r, ps, pe);
	shared_ptr<AudioRegion> an = std::dynamic_pointer_cast<AudioRegion> (n);
	if (an) {
		if (head > 0) {
			an->set_fade_in (FadeConstantPower, head);
			an->set_fade_in_active (true);
		} else if (fade_in_from) {
			copy_fade (fade_in_from, an, true);
		} else {
			an->set_default_fade_in ();
		}
		if (fade_out_from) {
			copy_fade (fade_out_from, an, false);
		} else {
			an->set_default_fade_out ();
		}
	}

	Regions lift; /* lowest first */
	for (auto const& c : before) {
		bool over = c == right;
		if (!over && c != joined_left && c != joined_right) {
			/* `before` is in layer order: anything in `lift` is under c */
			Regions under (lift);
			for (auto const& j : { joined_left, joined_right }) {
				if (j && std::find (before.begin (), before.end (), j) < std::find (before.begin (), before.end (), c)) {
					under.push_back (j);
				}
			}
			over = overlaps (under, c);
		}
		if (over) {
			lift.push_back (c);
		}
	}

	if (d.audio && right) {
		/* the piece after starts its crossfade over the end of this one */
		shared_ptr<AudioRegion> ar = std::dynamic_pointer_cast<AudioRegion> (right);
		samplecnt_t const       h  = std::min<samplecnt_t> (std::min<samplecnt_t> (xf, right->start_sample ()), std::max<samplecnt_t> (0, b.samples () - ps.samples () - head));
		if (h > 0) {
			shared_ptr<Region>      nr = piece_of (right, timepos_t (b.samples () - h), end_of (right));
			shared_ptr<AudioRegion> x  = std::dynamic_pointer_cast<AudioRegion> (nr);
			x->set_fade_in (FadeConstantPower, h);
			x->set_fade_in_active (true);
			copy_fade (ar, x, false);
			d.replace (right, Regions (1, nr));
			std::replace (lift.begin (), lift.end (), right, nr);
		}
	}

	d.add (n);
	for (auto const& c : lift) {
		d.raise (c);
	}
}

/** @return false if the lane has nothing there; adds to the current command
 * (`changed`) unless the comp was like that already */
bool
choose_one (shared_ptr<Track> t, shared_ptr<Playlist> lane, timepos_t start, timepos_t end, samplecnt_t xf, bool& changed)
{
	shared_ptr<Playlist> comp = t->playlist ();
	if (!comp || !lane || comp == lane || lane->data_type () != comp->data_type ()) {
		return false;
	}
	start.set_time_domain (comp->time_domain ());
	end.set_time_domain (comp->time_domain ());
	if (comp->data_type () == DataType::AUDIO) {
		/* a grid line can be between two samples */
		start = timepos_t (start.samples ());
		end   = timepos_t (end.samples ());
	}

	Draft d (comp);
	bool  any = false;
	/* lowest layer first, in case the lane has overlaps */
	for (auto const& r : by_layer (regions_of (lane))) {
		if (r->muted () || !(r->position () < end) || !(start < end_of (r))) {
			continue;
		}
		any         = true;
		timepos_t a = std::max (start, r->position ());
		timepos_t b = std::min (end, end_of (r));
		a.set_time_domain (comp->time_domain ());
		b.set_time_domain (comp->time_domain ());
		if (a < b) {
			put (d, r, a, b, d.audio ? xf : 0);
		}
	}
	changed = d.apply () || changed;
	return any;
}

} // namespace

vector<shared_ptr<Playlist> >
ArtesaComp::lanes (shared_ptr<Track> t)
{
	vector<shared_ptr<Playlist> > v;
	if (!t || !t->playlist ()) {
		return v;
	}
	for (auto const& p : t->session ().playlists ()->playlists_for_track (t)) {
		if (p != t->playlist () && !p->hidden () && !p->empty () && p->data_type () == t->data_type ()) {
			v.push_back (p);
		}
	}
	std::sort (v.begin (), v.end (), [] (shared_ptr<Playlist> const& a, shared_ptr<Playlist> const& b) { return a->id () < b->id (); });
	return v;
}

void
ArtesaComp::enable (shared_ptr<Track> t, bool yn)
{
	if (!t || t->take_lanes () == yn) {
		return;
	}
	if (yn && lanes (t).empty ()) {
		make_lanes_from_comp (t);
	}
	t->set_take_lanes (yn);
}

int
ArtesaComp::make_lanes_from_comp (shared_ptr<Track> t)
{
	if (!t || !t->playlist ()) {
		return 0;
	}
	Regions r = regions_of (t->playlist ());
	r = by_layer (r);
	/* takes recorded together (same take id) on several tracks can then be
	 * chosen together */
	string const id = r.empty () || !r.front ()->source (0) ? string () : r.front ()->source (0)->take_id ();
	int const    n  = add_lanes (*t, r, id);
	if (n > 0) {
		t->session ().set_dirty ();
	}
	return n;
}

shared_ptr<Playlist>
ArtesaComp::keep_comp (shared_ptr<Track> t)
{
	if (!t || !t->playlist () || t->playlist ()->empty ()) {
		return shared_ptr<Playlist> ();
	}
	shared_ptr<Playlist> pl = new_lane (*t, string ());
	if (pl) {
		Regions r = regions_of (t->playlist ());
		r = by_layer (r);
		for (auto const& x : r) {
			shared_ptr<Region> c = copy_of (x);
			pl->add_region (c, x->position ());
			pl->raise_region_to_top (c);
		}
		t->PlaylistAdded (); /* EMIT SIGNAL */
		t->session ().set_dirty ();
	}
	return pl;
}

bool
ArtesaComp::choose (shared_ptr<Track> t, shared_ptr<Playlist> lane, timepos_t const& start, timepos_t const& end, double crossfade_ms)
{
	if (!t || !lane || !(start < end)) {
		return false;
	}
	Session&          s  = t->session ();
	samplecnt_t const xf = llrint (std::max (0.0, std::min (500.0, crossfade_ms)) * s.nominal_sample_rate () / 1000.0);

	s.begin_reversible_command (_("choose take"));
	bool changed = false;
	bool done    = choose_one (t, lane, start, end, xf, changed);

	string const           id = lane->pgroup_id ();
	shared_ptr<RouteGroup> g  = t->route_group ();
	if (done && !id.empty () && g && g->is_active () && g->is_select ()) {
		for (auto const& r : *g->route_list ()) {
			shared_ptr<Track> o = std::dynamic_pointer_cast<Track> (r);
			if (!o || o == t) {
				continue;
			}
			for (auto const& l : lanes (o)) {
				if (l->pgroup_id () == id) {
					choose_one (o, l, start, end, xf, changed);
					break;
				}
			}
		}
	}
	if (changed) {
		s.commit_reversible_command ();
	} else {
		s.abort_reversible_command ();
	}
	return done;
}

vector<ArtesaComp::Span>
ArtesaComp::chosen (shared_ptr<Track> t, shared_ptr<Playlist> lane)
{
	vector<Span> out;
	if (!t || !t->playlist () || !lane) {
		return out;
	}
	Regions const comp = regions_of (t->playlist ());
	for (auto const& r : regions_of (lane)) {
		for (auto const& c : comp) {
			if (c->muted () || !same_take (c, r)) {
				continue;
			}
			timepos_t a = c->position ();
			if (shared_ptr<AudioRegion> ac = std::dynamic_pointer_cast<AudioRegion> (c)) {
				samplecnt_t const f = ac->fade_in_length ().samples ();
				if (ac->fade_in_active () && f > 64 && c->position () > r->position ()) {
					a = timepos_t (c->position_sample () + f); /* the crossfade belongs to the piece before */
				}
			}
			a           = std::max (a, r->position ());
			timepos_t b = std::min (end_of (c), end_of (r));
			if (!(a < b)) {
				continue;
			}
			/* what other pieces on top of it hide */
			vector<Span> v (1, Span { a, b });
			for (auto const& o : comp) {
				if (o == c || o->layer () <= c->layer () || o->muted () || !o->opaque ()) {
					continue;
				}
				vector<Span> w;
				for (auto const& x : v) {
					if (!(o->position () < x.end) || !(x.start < end_of (o))) {
						w.push_back (x);
						continue;
					}
					timepos_t os = o->position ();
					if (shared_ptr<AudioRegion> ao = std::dynamic_pointer_cast<AudioRegion> (o)) {
						samplecnt_t const f = ao->fade_in_length ().samples ();
						if (ao->fade_in_active () && f > 64) {
							os = timepos_t (o->position_sample () + f);
						}
					}
					if (x.start < os) {
						w.push_back (Span { x.start, std::min (os, x.end) });
					}
					if (end_of (o) < x.end) {
						w.push_back (Span { end_of (o), x.end });
					}
				}
				v.swap (w);
			}
			out.insert (out.end (), v.begin (), v.end ());
		}
	}
	return out;
}

vector<shared_ptr<Region> >
ArtesaComp::captured (Track& t, vector<shared_ptr<Region> > const& rs, string const& take_id)
{
	Regions keep;
	if (rs.empty ()) {
		return keep;
	}
	add_lanes (t, rs, take_id);
	for (size_t i = 0; i < rs.size (); ++i) {
		bool hidden = false;
		for (size_t j = i + 1; j < rs.size (); ++j) {
			hidden = hidden || (!(rs[i]->position () < rs[j]->position ()) && !(end_of (rs[j]) < end_of (rs[i])));
		}
		if (!hidden) {
			keep.push_back (rs[i]);
		}
	}
	return keep;
}
