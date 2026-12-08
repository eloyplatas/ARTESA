/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#include <cassert>
#include <cmath>
#include <utility>

#include "restore/fft.h"

using namespace ArtesaRestore;

size_t
FFT::next_pow2 (size_t v)
{
	size_t n = 1;
	while (n < v) {
		n <<= 1;
	}
	return n;
}

FFT::FFT (size_t n)
	: _n (n)
{
	assert (n >= 2 && (n & (n - 1)) == 0);
	_tw.resize (n / 2);
	for (size_t k = 0; k < n / 2; ++k) {
		double a = -2.0 * M_PI * (double)k / (double)n;
		_tw[k] = Complex ((float)cos (a), (float)sin (a));
	}
	unsigned bits = 0;
	while ((size_t (1) << bits) < n) {
		++bits;
	}
	_rev.resize (n);
	for (size_t i = 0; i < n; ++i) {
		uint32_t r = 0;
		for (unsigned b = 0; b < bits; ++b) {
			if (i & (size_t (1) << b)) {
				r |= 1u << (bits - 1 - b);
			}
		}
		_rev[i] = r;
	}
	_tmp.resize (n);
	if (n >= 4) {
		_half.reset (new FFT (n / 2));
	}
}

void
FFT::transform (Complex* a, bool inv) const
{
	size_t const n = _n;
	for (size_t i = 0; i < n; ++i) {
		size_t j = _rev[i];
		if (i < j) {
			std::swap (a[i], a[j]);
		}
	}
	for (size_t len = 2; len <= n; len <<= 1) {
		size_t const half = len >> 1;
		size_t const step = n / len;
		for (size_t i = 0; i < n; i += len) {
			Complex* p = a + i;
			Complex* q = a + i + half;
			for (size_t j = 0; j < half; ++j) {
				Complex const& w = _tw[j * step];
				float const wr = w.real ();
				float const wi = inv ? -w.imag () : w.imag ();
				float const qr = q[j].real ();
				float const qi = q[j].imag ();
				float const vr = qr * wr - qi * wi;
				float const vi = qr * wi + qi * wr;
				float const ur = p[j].real ();
				float const ui = p[j].imag ();
				p[j] = Complex (ur + vr, ui + vi);
				q[j] = Complex (ur - vr, ui - vi);
			}
		}
	}
	if (inv) {
		float const s = 1.f / (float)n;
		for (size_t i = 0; i < n; ++i) {
			a[i] *= s;
		}
	}
}

void
FFT::forward (Complex* data) const
{
	transform (data, false);
}

void
FFT::inverse (Complex* data) const
{
	transform (data, true);
}

void
FFT::forward_real (float const* in, Complex* out) const
{
	if (!_half) {
		for (size_t i = 0; i < _n; ++i) {
			_tmp[i] = Complex (in[i], 0.f);
		}
		transform (_tmp.data (), false);
		for (size_t i = 0; i <= _n / 2; ++i) {
			out[i] = _tmp[i];
		}
		return;
	}
	/* pack even/odd samples into one half-size complex transform */
	size_t const h = _n / 2;
	Complex* z = _tmp.data ();
	for (size_t k = 0; k < h; ++k) {
		z[k] = Complex (in[2 * k], in[2 * k + 1]);
	}
	_half->transform (z, false);
	Complex const z0 = z[0];
	out[0] = Complex (z0.real () + z0.imag (), 0.f);
	out[h] = Complex (z0.real () - z0.imag (), 0.f);
	for (size_t k = 1; k < h; ++k) {
		Complex const a = z[k];
		Complex const b = std::conj (z[h - k]);
		float const er = 0.5f * (a.real () + b.real ()), ei = 0.5f * (a.imag () + b.imag ());
		float const dr = 0.5f * (a.real () - b.real ()), di = 0.5f * (a.imag () - b.imag ());
		/* odd part = (a - b) / (2i) = (di, -dr) */
		float const orr = di, oi = -dr;
		Complex const& w = _tw[k];
		float const tr = orr * w.real () - oi * w.imag ();
		float const ti = orr * w.imag () + oi * w.real ();
		out[k] = Complex (er + tr, ei + ti);
	}
}

void
FFT::inverse_real (Complex const* in, float* out) const
{
	size_t const h = _n / 2;
	if (!_half) {
		_tmp[0] = Complex (in[0].real (), 0.f);
		for (size_t i = 1; i < h; ++i) {
			_tmp[i]      = in[i];
			_tmp[_n - i] = std::conj (in[i]);
		}
		_tmp[h] = Complex (in[h].real (), 0.f);
		transform (_tmp.data (), true);
		for (size_t i = 0; i < _n; ++i) {
			out[i] = _tmp[i].real ();
		}
		return;
	}
	Complex* z = _tmp.data ();
	/* a real signal's DC and Nyquist bins are real: their imaginary parts
	 * are ignored, as every C2R transform does */
	auto bin = [in, h] (size_t k) {
		return (k == 0 || k == h) ? Complex (in[k].real (), 0.f) : in[k];
	};
	for (size_t k = 0; k < h; ++k) {
		Complex const a = bin (k);
		Complex const b = std::conj (bin (h - k));
		float const er = 0.5f * (a.real () + b.real ()), ei = 0.5f * (a.imag () + b.imag ());
		float const dr = 0.5f * (a.real () - b.real ()), di = 0.5f * (a.imag () - b.imag ());
		/* odd = (a - b)/2 * conj(w) */
		Complex const& w = _tw[k];
		float const orr = dr * w.real () + di * w.imag ();
		float const oi  = di * w.real () - dr * w.imag ();
		/* Z = even + i*odd */
		z[k] = Complex (er - oi, ei + orr);
	}
	_half->transform (z, true);
	for (size_t k = 0; k < h; ++k) {
		out[2 * k]     = z[k].real ();
		out[2 * k + 1] = z[k].imag ();
	}
}

std::vector<float>
ArtesaRestore::hann (size_t n)
{
	std::vector<float> w (n);
	for (size_t i = 0; i < n; ++i) {
		w[i] = (float)(0.5 - 0.5 * cos (2.0 * M_PI * (double)i / (double)n));
	}
	return w;
}
