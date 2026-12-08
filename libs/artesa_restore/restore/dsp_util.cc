/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#include <cstdio>

#include "restore/dsp_util.h"
#include "restore/fft.h"

using namespace ArtesaRestore;
using namespace ArtesaRestore::Util;

static void
rbj_common (Biquad& q, double b0, double b1, double b2, double a0, double a1, double a2)
{
	q.b0 = b0 / a0; q.b1 = b1 / a0; q.b2 = b2 / a0;
	q.a1 = a1 / a0; q.a2 = a2 / a0;
}

void
Biquad::lowpass (double rate, double f, double qq)
{
	double w = 2 * M_PI * std::min (f, rate * 0.49) / rate;
	double c = cos (w), al = sin (w) / (2 * qq);
	rbj_common (*this, (1 - c) / 2, 1 - c, (1 - c) / 2, 1 + al, -2 * c, 1 - al);
}

void
Biquad::highpass (double rate, double f, double qq)
{
	double w = 2 * M_PI * std::min (f, rate * 0.49) / rate;
	double c = cos (w), al = sin (w) / (2 * qq);
	rbj_common (*this, (1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + al, -2 * c, 1 - al);
}

void
Biquad::bandpass (double rate, double f, double qq)
{
	double w = 2 * M_PI * std::min (f, rate * 0.49) / rate;
	double c = cos (w), al = sin (w) / (2 * qq);
	rbj_common (*this, al, 0, -al, 1 + al, -2 * c, 1 - al);
}

template <typename T>
static void
filtfilt_t (Biquad const& proto, std::vector<T>& x)
{
	if (x.empty ()) {
		return;
	}
	Biquad f = proto;
	/* start from the first sample's steady state to limit edge transients */
	f.reset ();
	double const dc_gain_num = f.b0 + f.b1 + f.b2;
	double const dc_gain_den = 1 + f.a1 + f.a2;
	double const g = fabs (dc_gain_den) > 1e-12 ? dc_gain_num / dc_gain_den : 0;
	f.x1 = f.x2 = x.front ();
	f.y1 = f.y2 = x.front () * g;
	for (size_t i = 0; i < x.size (); ++i) {
		x[i] = (T)f.run (x[i]);
	}
	f.reset ();
	f.x1 = f.x2 = x.back ();
	f.y1 = f.y2 = x.back () * g;
	for (size_t i = x.size (); i-- > 0;) {
		x[i] = (T)f.run (x[i]);
	}
}

void
Util::filtfilt (Biquad const& proto, std::vector<float>& x)
{
	filtfilt_t (proto, x);
}

void
Util::filtfilt (Biquad const& proto, std::vector<double>& x)
{
	filtfilt_t (proto, x);
}

std::vector<float>
Util::mono (Planar const& a)
{
	if (a.empty ()) {
		return std::vector<float> ();
	}
	std::vector<float> m (a[0].size (), 0.f);
	float const s = 1.f / (float)a.size ();
	for (auto const& c : a) {
		for (size_t i = 0; i < m.size () && i < c.size (); ++i) {
			m[i] += c[i] * s;
		}
	}
	return m;
}

double
Util::median (std::vector<double> v)
{
	if (v.empty ()) {
		return 0;
	}
	size_t mid = v.size () / 2;
	std::nth_element (v.begin (), v.begin () + mid, v.end ());
	return v[mid];
}

void
Util::autocorr (float const* x, size_t n, int p, std::vector<double>& r)
{
	r.assign (p + 1, 0.0);
	for (int k = 0; k <= p; ++k) {
		double s = 0;
		for (size_t i = k; i < n; ++i) {
			s += (double)x[i] * (double)x[i - k];
		}
		r[k] = s;
	}
}

double
Util::levinson (std::vector<double> const& rin, int p, std::vector<double>& a)
{
	std::vector<double> r = rin;
	/* white-noise correction keeps the model stable on silent/tonal data */
	r[0] = r[0] * (1.0 + 1e-6) + 1e-20;
	a.assign (p + 1, 0.0);
	std::vector<double> tmp (p + 1, 0.0);
	double err = r[0];
	for (int i = 1; i <= p; ++i) {
		double acc = r[i];
		for (int j = 1; j < i; ++j) {
			acc -= a[j] * r[i - j];
		}
		double k = acc / err;
		tmp = a;
		a[i] = k;
		for (int j = 1; j < i; ++j) {
			a[j] = tmp[j] - k * tmp[i - j];
		}
		err *= (1.0 - k * k);
		if (err <= 1e-30) {
			err = 1e-30;
			break;
		}
	}
	return err;
}

std::string
Util::fmt (double v, int decimals)
{
	char buf[64];
	snprintf (buf, sizeof (buf), "%.*f", decimals, v);
	return buf;
}

size_t
Util::FFT_pow2_near (double v)
{
	size_t n = FFT::next_pow2 ((size_t)std::max (2.0, v));
	if (n > 2 && (double)n / v > 1.5) {
		n >>= 1;
	}
	return n;
}
