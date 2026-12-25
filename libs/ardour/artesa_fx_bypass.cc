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
#include <sstream>

#include "ardour/artesa_fx_bypass.h"
#include "ardour/automation_control.h"
#include "ardour/buffer_set.h"
#include "ardour/meter.h"
#include "ardour/plugin_insert.h"
#include "ardour/rc_configuration.h"
#include "ardour/session.h"

using namespace ARDOUR;

ArtesaFXBypass::ArtesaFXBypass (Session& s)
	: _session (s)
	, _used (false)
	, _any (false)
	, _offline (false)
	, _on (false)
	, _next (0)
	, _bypassed (false)
	, _touched (false)
	, _armed (0)
	, _changed (false)
{
}

ArtesaFXBypass::Parts
ArtesaFXBypass::build (ProcessorList const& procs) const
{
	Parts parts;
	bool  open = false;
	for (auto const& p : procs) {
		std::shared_ptr<PluginInsert> pi = std::dynamic_pointer_cast<PluginInsert> (p);
		if (!pi) {
			if (!std::dynamic_pointer_cast<PeakMeter> (p)) {
				open = false; /* fader, send, insert... */
			}
			continue;
		}
		if (pi->is_instrument () && pi->input_streams ().n_midi () > 0) {
			/* there would be nothing left; also of those before it */
			parts.clear ();
			open = false;
			continue;
		}
		if (!pi->display_to_user () || pi->is_channelstrip () || pi->input_streams ().n_audio () == 0 || pi->output_streams ().n_audio () == 0) {
			open = false;
			continue;
		}
		if (!open) {
			parts.push_back (Part ());
			parts.back ().first = p.get ();
			open                = true;
		}
		parts.back ().last = p.get ();
		parts.back ().plugins.push_back (pi);
	}

	size_t n = 0;
	for (auto& s : parts) {
		uint32_t const n_in  = s.plugins.front ()->input_streams ().n_audio ();
		uint32_t const n_out = s.plugins.back ()->output_streams ().n_audio ();
		samplecnt_t    lat   = 0;
		for (uint32_t o = 0; o < n_out; ++o) {
			s.source.push_back (o < n_in ? o : o % n_in); /* mono in, stereo out: both sides */
		}
		for (auto const& pi : s.plugins) {
			lat += std::max<samplecnt_t> (pi->plugin (0)->max_latency (), pi->effective_latency ());
		}
		if (_used) {
			Part const* old = n < _parts.size () ? &_parts[n] : 0;
			if (old && old->compare && old->source.size () == n_out && lat <= old->capacity) {
				s.compare  = old->compare;
				s.capacity = old->capacity;
			} else {
				s.capacity = std::max<samplecnt_t> (2 * lat, _session.nominal_sample_rate ());
				s.compare.reset (new ArtesaCompare (n_out, s.capacity, _session.nominal_sample_rate ()));
				s.compare->set_keep ();
				float db;
				if (old && old->compare && old->compare->known (db)) {
					s.compare->set_known (db);
				} else if (n < _saved.size ()) {
					s.compare->set_known (_saved[n]);
				}
			}
		}
		++n;
	}
	return parts;
}

void
ArtesaFXBypass::swap (Parts& parts)
{
	_params.drop_connections ();
	_parts.swap (parts);
	_any = !_parts.empty ();
	if (!_used) {
		return;
	}
	for (auto const& s : _parts) {
		for (auto const& pi : s.plugins) {
			pi->ActiveChanged.connect_same_thread (_params, [this] () { _changed = true; });
			for (auto const& c : pi->controls ()) {
				std::shared_ptr<AutomationControl> ac = std::dynamic_pointer_cast<AutomationControl> (c.second);
				if (ac) {
					AutomationControl* const p = ac.get (); /* the connection goes with it */
					ac->Changed.connect_same_thread (_params, [this, p] (bool, PBD::Controllable::GroupControlDisposition) {
						if (!p->automation_playback ()) {
							_changed = true;
						}
					});
				}
			}
		}
	}
	_changed = true;
}

bool
ArtesaFXBypass::gain_db (float& db) const
{
	db = 0;
	for (auto const& s : _parts) {
		float g;
		if (!s.compare || !s.compare->known (g)) {
			return false;
		}
		db += g;
	}
	return _any;
}

std::string
ArtesaFXBypass::gains () const
{
	std::string r;
	for (auto const& s : _parts) {
		float g;
		if (!s.compare || !s.compare->known (g)) {
			break;
		}
		char buf[32];
		snprintf (buf, sizeof (buf), "%d ", (int)lrintf (g * 1000)); /* no decimal point: the locale has a say in it */
		r += buf;
	}
	return r;
}

void
ArtesaFXBypass::set_gains (std::string const& str)
{
	std::istringstream s (str);
	int                v;
	_saved.clear ();
	while (s >> v) {
		_saved.push_back (v / 1000.f);
	}
}

void
ArtesaFXBypass::begin (bool offline, samplepos_t start, pframes_t nframes)
{
	_on = false;
	if (!_used) {
		return;
	}
	_on = _bypassed.load () || (!offline && (_touched.load () || _armed.load () > 0));
	bool const fresh = offline != _offline || (offline && start != _next);
	_offline         = offline;
	_next            = start + nframes;

	bool const                bypass = _bypassed.load ();
	ArtesaCompare::Mode const m      = !bypass ? ArtesaCompare::Normal : Config->get_fx_bypass_matches_volume () ? ArtesaCompare::Matched : ArtesaCompare::Dry;
	bool const                chg    = _changed.exchange (false);
	for (auto& s : _parts) {
		if (!s.compare) {
			continue;
		}
		if (fresh || !_on) {
			s.compare->idle ();
		}
		if (chg) {
			s.compare->changed ();
		}
		s.compare->set_mode (m);
	}
}

void
ArtesaFXBypass::before (Processor* p, BufferSet& bufs, pframes_t nframes)
{
	if (!_on) {
		return;
	}
	for (auto& s : _parts) {
		if (s.first == p && s.compare) {
			s.compare->input (bufs, s.source.data (), nframes);
		}
	}
}

void
ArtesaFXBypass::after (Processor* p, BufferSet& bufs, pframes_t nframes)
{
	if (!_on) {
		return;
	}
	for (size_t n = 0; n < _parts.size (); ++n) {
		Part& s = _parts[n];
		if (s.last != p || !s.compare) {
			continue;
		}
		samplecnt_t lat = 0;
		for (auto const& pi : s.plugins) {
			if (pi->active ()) {
				lat += pi->effective_latency ();
			}
		}
		/* exports: one gain from beginning to end. After the first part, the
		 * plugins do not get what they usually do while all are bypassed. */
		bool const hold = _offline || (n > 0 && s.compare->mode () != ArtesaCompare::Normal);
		s.compare->output (bufs, lat, nframes, hold, _offline);
	}
}
