/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstring>

#include "ardour/artesa_oversampler.h"

using namespace ARDOUR;

namespace {

/* Half-band filters of 4k + 3 taps. Apart from the one in the middle, only
 * the 2k + 2 even ones are not zero, and only those are kept.
 *
 * First stage: at 44.1 kHz, flat up to 20 kHz and closed from 24.1 kHz.
 * What is left in between folds back above 20 kHz.
 * The second one only has to remove what is far above. */
const uint32_t stage1_k = 34;
const uint32_t stage2_k = 7;

/* the plugin's latency is made a multiple of the factor */
const uint32_t max_pad = 3;

double
bessel_i0 (double x)
{
	double sum = 1, term = 1;
	for (int i = 1; i < 60; ++i) {
		term *= (x / (2. * i)) * (x / (2. * i));
		sum += term;
	}
	return sum;
}

std::vector<float>
design (uint32_t k)
{
	double const        beta = 10.06; /* Kaiser, 100 dB */
	uint32_t const      n    = 2 * k + 2;
	double const        c    = 2 * k + 1;
	std::vector<double> t (n);
	double              sum = 0;
	for (uint32_t i = 0; i < n; ++i) {
		double const d = 2. * i - c;
		double const r = d / (c + 1);
		t[i]           = sin (M_PI * d / 2.) / (M_PI * d) * bessel_i0 (beta * sqrt (1. - r * r)) / bessel_i0 (beta);
		sum += t[i];
	}
	std::vector<float> rv (n);
	for (uint32_t i = 0; i < n; ++i) {
		rv[i] = t[i] * .5 / sum;
	}
	return rv;
}

std::vector<float> const&
stage1 ()
{
	static const std::vector<float> t (design (stage1_k));
	return t;
}

std::vector<float> const&
stage2 ()
{
	static const std::vector<float> t (design (stage2_k));
	return t;
}

/* the taps are symmetric: no need to reverse them */
inline float
dot (float const* t, float const* x, uint32_t n)
{
	float s = 0;
	for (uint32_t i = 0; i < n; ++i) {
		s += t[i] * x[i];
	}
	return s;
}

} // namespace

void
ArtesaOversampler::Line::setup (uint32_t h, uint32_t n)
{
	history = h;
	buf.assign (h + n, 0.f);
}

void
ArtesaOversampler::Line::advance (uint32_t n)
{
	memmove (buf.data (), buf.data () + n, history * sizeof (float));
}

void
ArtesaOversampler::Line::clear ()
{
	std::fill (buf.begin (), buf.end (), 0.f);
}

ArtesaOversampler::ArtesaOversampler (uint32_t factor, uint32_t n_in, uint32_t n_out, uint32_t block_size)
	: _factor (factor)
	, _block_size (0)
	, _in (n_in)
	, _out (n_out)
	, _in_ptr (n_in + 1)
	, _out_ptr (n_out + 1)
{
	assert (factor == 2 || factor == 4);
	stage1 ();
	stage2 ();
	set_block_size (block_size);
}

uint32_t
ArtesaOversampler::filter_latency (uint32_t factor)
{
	switch (factor) {
		case 2:
			return 2 * stage1_k + 1;
		case 4:
			/* the second stage takes an odd number of samples at 2x: downsample () adds one */
			return 2 * stage1_k + 1 + stage2_k + 1;
		default:
			return 0;
	}
}

void
ArtesaOversampler::set_block_size (uint32_t n)
{
	_block_size = n;

	uint32_t const h1 = 2 * stage1_k + 1;
	uint32_t const h2 = 2 * stage2_k + 1;

	for (size_t c = 0; c < _in.size (); ++c) {
		In& i (_in[c]);
		i.x1.setup (h1, n);
		i.x2.setup (h2, _factor == 4 ? 2 * n : 0);
		i.top.assign (_factor * n, 0.f);
		_in_ptr[c] = i.top.data ();
	}
	for (size_t c = 0; c < _out.size (); ++c) {
		Out& o (_out[c]);
		o.top.setup (max_pad, _factor * n);
		o.e4.setup (h2, _factor == 4 ? 2 * n : 0);
		o.o4.setup (h2, _factor == 4 ? 2 * n : 0);
		/* + 1: see filter_latency () */
		o.e2.setup (h1 + 1, n);
		o.o2.setup (h1 + 1, n);
		_out_ptr[c] = o.top.data ();
	}
}

void
ArtesaOversampler::reset ()
{
	for (auto& i : _in) {
		i.x1.clear ();
		i.x2.clear ();
	}
	for (auto& o : _out) {
		o.top.clear ();
		o.e4.clear ();
		o.o4.clear ();
		o.e2.clear ();
		o.o2.clear ();
	}
}

/** n samples in @p x (with their history before them) to 2 n in @p y */
void
ArtesaOversampler::up (std::vector<float> const& taps, float const* x, float* y, uint32_t n)
{
	uint32_t const nt = taps.size ();
	uint32_t const k  = nt / 2 - 1;
	float const*   t  = taps.data ();
	for (uint32_t i = 0; i < n; ++i) {
		y[2 * i]     = 2.f * dot (t, x + i - (nt - 1), nt);
		y[2 * i + 1] = x[(int64_t)i - k];
	}
}

/** 2 n samples, even and odd ones apart, to n in @p y */
void
ArtesaOversampler::down (std::vector<float> const& taps, float const* even, float const* odd, float* y, uint32_t n)
{
	uint32_t const nt = taps.size ();
	uint32_t const k  = nt / 2 - 1;
	float const*   t  = taps.data ();
	for (uint32_t i = 0; i < n; ++i) {
		y[i] = dot (t, even + i - (nt - 1), nt) + .5f * odd[(int64_t)i - k - 1];
	}
}

float**
ArtesaOversampler::upsample (float const* const* in, uint32_t n)
{
	assert (n <= _block_size);
	for (size_t c = 0; c < _in.size (); ++c) {
		In& i (_in[c]);
		memcpy (i.x1.data (), in[c], n * sizeof (float));
		if (_factor == 4) {
			up (stage1 (), i.x1.data (), i.x2.data (), n);
			up (stage2 (), i.x2.data (), i.top.data (), 2 * n);
			i.x2.advance (2 * n);
		} else {
			up (stage1 (), i.x1.data (), i.top.data (), n);
		}
		i.x1.advance (n);
	}
	return _in_ptr.data ();
}

void
ArtesaOversampler::downsample (float* const* out, uint32_t n, uint32_t plugin_latency)
{
	assert (n <= _block_size);
	uint32_t const pad = (_factor - plugin_latency % _factor) % _factor;

	for (size_t c = 0; c < _out.size (); ++c) {
		Out&         o (_out[c]);
		float const* top = o.top.data () - pad;
		float*       e2  = o.e2.data ();
		float*       o2  = o.o2.data ();

		if (_factor == 4) {
			float* e4 = o.e4.data ();
			float* o4 = o.o4.data ();
			for (uint32_t i = 0; i < 2 * n; ++i) {
				e4[i] = top[2 * i];
				o4[i] = top[2 * i + 1];
			}
			/* in place of the plugin's output, which is no longer needed but for its end */
			float tail[max_pad];
			memcpy (tail, o.top.data () + 4 * n - max_pad, sizeof (tail));
			float* tmp = o.top.data ();
			down (stage2 (), e4, o4, tmp, 2 * n);
			o.e4.advance (2 * n);
			o.o4.advance (2 * n);

			/* one sample later: what was even is now odd */
			for (uint32_t i = 0; i < n; ++i) {
				o2[i] = tmp[2 * i];
				e2[i] = tmp[2 * i + 1];
			}
			memcpy (o.top.buf.data (), tail, sizeof (tail));
			/* e2 is one behind: its sample i belongs to i + 1 */
			down (stage1 (), e2 - 1, o2, out[c], n);
		} else {
			for (uint32_t i = 0; i < n; ++i) {
				e2[i] = top[2 * i];
				o2[i] = top[2 * i + 1];
			}
			o.top.advance (2 * n);
			down (stage1 (), e2, o2, out[c], n);
		}
		o.e2.advance (n);
		o.o2.advance (n);
	}
}
