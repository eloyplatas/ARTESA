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

#include "ardour/artesa_compare.h"
#include "ardour/audio_buffer.h"
#include "ardour/buffer_set.h"

using namespace ARDOUR;

static const pframes_t max_cycle = 8192;

ArtesaCompare::ArtesaCompare (uint32_t channels, samplecnt_t max_latency, double rate)
	: _rate (rate)
	, _channels (0)
	, _mask (0)
	, _w (0)
	, _filled (0)
	, _running (false)
	, _sum_wet (0)
	, _sum_dry (0)
	, _measured (0)
	, _a (1)
	, _b (0)
	, _mode (Normal)
	, _armed (0)
	, _gain_db (0)
	, _ready (false)
	, _changed (false)
	, _known_db (0)
	, _known (false)
	, _keep (false)
{
	/* K-weighting (ITU-R BS.1770) for any rate: high shelf, then high pass */
	{
		double const G = 3.999843853973347, Q = 0.7071752369554196, f = 1681.974450955533;
		double const K = tan (M_PI * f / rate), Vh = pow (10., G / 20.), Vb = pow (Vh, 0.4996667741545416);
		double const a0 = 1 + K / Q + K * K;
		_c[0][0] = (Vh + Vb * K / Q + K * K) / a0;
		_c[0][1] = 2 * (K * K - Vh) / a0;
		_c[0][2] = (Vh - Vb * K / Q + K * K) / a0;
		_c[0][3] = 2 * (K * K - 1) / a0;
		_c[0][4] = (1 - K / Q + K * K) / a0;
	}
	{
		double const Q = 0.5003270373238773, f = 38.13547087602444;
		double const K = tan (M_PI * f / rate), a0 = 1 + K / Q + K * K;
		_c[1][0] = 1;
		_c[1][1] = -2;
		_c[1][2] = 1;
		_c[1][3] = 2 * (K * K - 1) / a0;
		_c[1][4] = (1 - K / Q + K * K) / a0;
	}
	configure (channels, max_latency);
}

void
ArtesaCompare::configure (uint32_t channels, samplecnt_t max_latency)
{
	uint64_t size = 1;
	while (size < (uint64_t)std::max<samplecnt_t> (max_latency, 8192) + 2 * max_cycle) {
		size <<= 1;
	}
	if (channels == _channels && size <= _mask + 1) {
		return;
	}
	_channels = channels;
	_mask     = size - 1;
	_ring.assign (channels, std::vector<float> (size, 0.f));
	_fw.assign (channels, KFilter ());
	_fd.assign (channels, KFilter ());
	_running = false;
}

double
ArtesaCompare::weigh (KFilter& f, double x) const
{
	for (int s = 0; s < 2; ++s) {
		double const* c = _c[s];
		double*       z = f.z + 2 * s;
		double const  y = c[0] * x + z[0];
		z[0]            = c[1] * x - c[3] * y + z[1];
		z[1]            = c[2] * x - c[4] * y;
		x               = y;
	}
	return x;
}

bool
ArtesaCompare::wanted ()
{
	if (_mode.load () != Normal || _armed.load () > 0 || _a != 1.f || _b != 0.f) {
		return true;
	}
	_running = false;
	return false;
}

void
ArtesaCompare::input (BufferSet& bufs, int const* source, pframes_t nframes)
{
	if (!_running) {
		_running = true;
		_filled  = 0;
		_sum_wet = _sum_dry = _measured = 0;
		_ready   = false;
		_a       = 1;
		_b       = 0;
		if (_keep) {
			for (auto& r : _ring) {
				std::fill (r.begin (), r.end (), 0.f);
			}
		}
		std::fill (_fw.begin (), _fw.end (), KFilter ());
		std::fill (_fd.begin (), _fd.end (), KFilter ());
	}
	for (uint32_t c = 0; c < _channels; ++c) {
		float* const        r = _ring[c].data ();
		Sample const* const s = source[c] >= 0 ? bufs.get_audio (source[c]).data () : 0;
		for (pframes_t n = 0; n < nframes; ++n) {
			r[(_w + n) & _mask] = s ? s[n] : 0.f;
		}
	}
}

void
ArtesaCompare::output (BufferSet& bufs, samplecnt_t latency, pframes_t nframes, bool hold, bool cut)
{
	Mode const m    = _mode.load ();
	uint32_t const nc = std::min<uint32_t> (_channels, bufs.count ().n_audio ());
	bool const fits = latency >= 0 && (uint64_t)latency + max_cycle < _mask + 1;
	uint64_t const r = _w - latency;

	/* level */
	if (_changed.exchange (false)) {
		_sum_wet *= .002;
		_sum_dry *= .002;
	}
	double ew = 0, ed = 0;
	bool const have = fits && _filled >= (uint64_t)latency;
	if (have && !hold) {
		for (uint32_t c = 0; c < nc; ++c) {
			Sample const* const w = bufs.get_audio (c).data ();
			float const* const  d = _ring[c].data ();
			for (pframes_t n = 0; n < nframes; ++n) {
				double const x = weigh (_fw[c], w[n] + 1e-20);
				double const y = weigh (_fd[c], d[(r + n) & _mask] + 1e-20);
				ew += x * x;
				ed += y * y;
			}
		}
		if (ed / nframes > 1e-6) { /* -60: silence tells nothing */
			double const keep = exp (-(double)nframes / (3. * _rate));
			_sum_wet          = _sum_wet * keep + ew;
			_sum_dry          = _sum_dry * keep + ed;
			_measured += nframes / _rate;
		}
	}
	float gain = 1;
	if (_sum_dry > 0) {
		gain = sqrt (_sum_wet / _sum_dry);
		gain = std::max (0.001f, std::min (100.f, gain));
		_gain_db.store (20.f * log10f (gain));
	}
	_ready.store (_measured >= 0.4);
	if (_keep && !hold && _measured >= 0.4) {
		set_known (_gain_db);
	}

	/* mix = wet * a + dry * b */
	float ta = 1, tb = 0;
	if (have && m == Delta) {
		tb = -1;
	} else if (have && m == Matched && _measured >= 0.4) {
		ta = 0;
		tb = gain;
	}
	if (_keep && fits && (m == Dry || (m == Matched && (_known || hold)))) {
		ta = 0;
		tb = m == Matched && _known ? powf (10.f, _known_db / 20.f) : 1.f;
	}
	if (cut) {
		_a = ta;
		_b = tb;
	}
	if (!(_a == ta && _b == tb) || ta != 1 || tb != 0) {
		float const coeff = 1.f - expf (-1.f / (0.005f * _rate)); /* some 20 ms to settle */
		float       a = _a, b = _b;
		for (uint32_t c = 0; c < nc; ++c) {
			Sample* const      w = bufs.get_audio (c).data ();
			float const* const d = _ring[c].data ();
			a = _a, b = _b;
			for (pframes_t n = 0; n < nframes; ++n) {
				a += (ta - a) * coeff;
				b += (tb - b) * coeff;
				w[n] = w[n] * a + d[(r + n) & _mask] * b;
			}
		}
		_a = fabsf (a - ta) < 1e-5f ? ta : a;
		_b = fabsf (b - tb) < 1e-5f ? tb : b;
	}

	_w += nframes;
	_filled = std::min<uint64_t> (_filled + nframes, _mask + 1);
}
