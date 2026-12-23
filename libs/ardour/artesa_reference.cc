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

#include "ardour/artesa_reference.h"
#include "ardour/audio_buffer.h"
#include "ardour/audio_port.h"
#include "ardour/io.h"
#include "ardour/lufs_meter.h"
#include "ardour/route.h"
#include "ardour/session.h"

using namespace ARDOUR;

ArtesaReference&
ArtesaReference::instance ()
{
	static ArtesaReference r;
	return r;
}

ArtesaReference::ArtesaReference ()
	: _rate (0)
	, _rt (0)
	, _cycle (0)
	, _active (false)
	, _follow (false)
	, _gain (1.f)
	, _start (0)
	, _end (0)
	, _seek (-1)
	, _pos (0)
	, _mix (0)
	, _cur_gain (1.f)
{
}

ArtesaReference::~ArtesaReference ()
{
	_rt = 0;
}

void
ArtesaReference::retire ()
{
	uint64_t const now = _cycle.load ();
	_old.erase (std::remove_if (_old.begin (), _old.end (), [now] (auto const& o) { return now > o.first + 2; }), _old.end ());
}

void
ArtesaReference::publish ()
{
	std::unique_ptr<RT> n (new RT);
	n->audio = _audio;
	n->meter = _meter;
	_rt.store (n.get ());
	if (_current) {
		_old.push_back (std::make_pair (_cycle.load (), std::move (_current)));
	}
	_current = std::move (n);
	retire ();
}

void
ArtesaReference::set_rate (samplecnt_t rate)
{
	if (rate == _rate && _meter) {
		return;
	}
	_rate = rate;
	_meter.reset (new LUFSMeter (rate, 2));
	_meter->integrate (true);
	publish ();
}

void
ArtesaReference::set_audio (std::shared_ptr<Audio> a, samplecnt_t rate)
{
	if (a && (a->empty () || a->front ().empty ())) {
		a.reset ();
	}
	if (!a) {
		_active = false;
	}
	_audio = a;
	_start = 0;
	_end   = a ? (samplepos_t)a->front ().size () : 0;
	_seek  = 0;
	if (rate != _rate || !_meter) {
		set_rate (rate);
	} else {
		publish ();
	}
}

void
ArtesaReference::set_range (samplepos_t start, samplepos_t end)
{
	samplepos_t const len = _audio ? (samplepos_t)_audio->front ().size () : 0;
	start                 = std::max<samplepos_t> (0, std::min (start, len));
	end                   = end <= 0 ? len : std::min (end, len);
	if (end - start < _rate / 20) {
		start = 0;
		end   = len;
	}
	_start = start;
	_end   = end;
}

float
ArtesaReference::mix_integrated () const
{
	return _meter ? _meter->integrated_loudness () : -200.f;
}

float
ArtesaReference::mix_short_term () const
{
	return _meter ? _meter->short_term () : -200.f;
}

void
ArtesaReference::reset_mix ()
{
	if (_meter) {
		_meter->reset ();
	}
}

void
ArtesaReference::run (Route& master, samplepos_t start_sample, pframes_t nframes)
{
	_cycle.fetch_add (1);

	RT* const rt = _rt.load ();
	if (!rt || nframes == 0) {
		return;
	}

	Session& s = master.session ();
	if (s.exporting ()) {
		_mix = 0;
		return;
	}

	std::shared_ptr<PortSet> ports = master.output ()->ports ();
	uint32_t const           nout  = ports->num_ports (DataType::AUDIO);
	if (nout == 0) {
		return;
	}
	Sample* out[2];
	out[0] = ports->nth_audio_port (0)->get_audio_buffer (nframes).data ();
	out[1] = nout > 1 ? ports->nth_audio_port (1)->get_audio_buffer (nframes).data () : out[0];

	bool const rolling = s.transport_state_rolling ();
	if (rt->meter && rolling) {
		float const* in[2] = { out[0], out[1] };
		rt->meter->run (in, nframes);
	}

	samplepos_t const seek = _seek.exchange (-1);
	if (seek >= 0) {
		_pos = seek;
	}

	bool const on = _active.load () && rt->audio;
	if (!on && _mix <= 0.f) {
		_cur_gain = _gain;
		return;
	}
	if (!rt->audio) {
		_mix = 0;
		return;
	}

	Audio const&       a      = *rt->audio;
	float const*       l      = a[0].data ();
	float const*       r      = a.size () > 1 ? a[1].data () : l;
	samplepos_t const  len    = a[0].size ();
	samplepos_t const  start  = std::min<samplepos_t> (_start, len);
	samplepos_t const  end    = std::min<samplepos_t> (_end, len);
	bool const         follow = _follow;
	bool const         silent = (follow && !rolling) || end <= start;
	samplepos_t        pos    = follow ? start_sample : _pos.load ();
	float const        step   = 1.f / (0.01f * std::max<samplecnt_t> (_rate, 8000)); /* 10 ms */
	float const        target = on ? 1.f : 0.f;
	float const        gt     = _gain;
	float const        gs     = 1.f - expf (-30.f / std::max<samplecnt_t> (_rate, 8000)); /* smooth level changes */

	if (!follow && (pos < start || pos >= end)) {
		pos = start;
	}

	for (pframes_t n = 0; n < nframes; ++n) {
		_mix = _mix < target ? std::min (target, _mix + step) : std::max (target, _mix - step);
		_cur_gain += (gt - _cur_gain) * gs;

		float sl = 0, sr = 0;
		if (!silent && pos >= 0 && pos < len) {
			sl = l[pos] * _cur_gain;
			sr = r[pos] * _cur_gain;
		}
		if (nout == 1) {
			out[0][n] = out[0][n] * (1.f - _mix) + .5f * (sl + sr) * _mix;
		} else {
			out[0][n] = out[0][n] * (1.f - _mix) + sl * _mix;
			out[1][n] = out[1][n] * (1.f - _mix) + sr * _mix;
		}
		++pos;
		if (!follow && pos >= end) {
			pos = start;
		}
	}
	for (uint32_t c = 2; c < nout; ++c) {
		/* a stereo reference has nothing for further outputs */
		Sample*     x  = ports->nth_audio_port (c)->get_audio_buffer (nframes).data ();
		float const g = 1.f - _mix;
		for (pframes_t n = 0; n < nframes; ++n) {
			x[n] *= g;
		}
	}
	_pos = pos;
}
