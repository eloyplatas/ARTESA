/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

/* De-wow / de-flutter.
 *
 * A speed error scales every frequency by the same factor at a given
 * moment. The instantaneous frequency of the strongest partials is measured
 * with a phase vocoder; the frame-to-frame change of its logarithm, taken as
 * a weighted median over all partials (so one instrument's vibrato or a new
 * note does not count), gives the derivative of the log speed. Integrated
 * and band-limited (wow: 0.25-6 Hz; with flutter: up to ~60 Hz) it is the
 * speed curve, which a time-varying windowed-sinc resampler undoes.
 * Length and average alignment are kept. */

#include <cmath>

#include "restore/dsp_util.h"
#include "restore/fft.h"

using namespace ArtesaRestore;
using namespace ArtesaRestore::Util;

namespace {

double
princarg (double ph)
{
	return ph - 2.0 * M_PI * floor ((ph + M_PI) / (2.0 * M_PI));
}

double
weighted_median (std::vector<std::pair<double, double> >& v)
{
	std::sort (v.begin (), v.end ());
	double tot = 0;
	for (auto const& e : v) tot += e.second;
	double acc = 0;
	for (auto const& e : v) {
		acc += e.second;
		if (acc >= tot / 2) {
			return e.first;
		}
	}
	return v.empty () ? 0 : v.back ().first;
}

/** Lanczos-windowed sinc table: TAPS taps, PH fractional phases (+1 for interpolation). */
struct SincTable {
	static int const HALF = 16;
	static int const TAPS = 2 * HALF;
	static int const PH = 512;
	std::vector<float> t;
	SincTable () : t ((size_t)(PH + 1) * TAPS) {
		for (int ph = 0; ph <= PH; ++ph) {
			double frac = (double)ph / PH;
			double sum = 0;
			for (int k = 0; k < TAPS; ++k) {
				double xx = (double)(k - HALF + 1) - frac;
				double v;
				if (fabs (xx) < 1e-9) {
					v = 1;
				} else if (fabs (xx) >= HALF) {
					v = 0;
				} else {
					v = sin (M_PI * xx) / (M_PI * xx) * sin (M_PI * xx / HALF) / (M_PI * xx / HALF);
				}
				t[(size_t)ph * TAPS + k] = (float)v;
				sum += v;
			}
			for (int k = 0; k < TAPS; ++k) {
				t[(size_t)ph * TAPS + k] /= (float)sum;
			}
		}
	}
	float interp (std::vector<float> const& x, double pos) const {
		long ip = (long)floor (pos);
		double fr = pos - (double)ip;
		double fp = fr * PH;
		int p0 = (int)fp;
		float pf = (float)(fp - p0);
		float const* a = &t[(size_t)p0 * TAPS];
		float const* b = &t[(size_t)std::min (p0 + 1, (int)PH) * TAPS];
		long const L = (long)x.size ();
		double acc = 0;
		for (int k = 0; k < TAPS; ++k) {
			long j = ip + k - HALF + 1;
			if (j < 0 || j >= L) continue;
			acc += (double)x[j] * (a[k] + pf * (b[k] - a[k]));
		}
		return (float)acc;
	}
};

} // namespace

bool
ArtesaRestore::dewow (Planar& a, double rate, WowParams const& p, Progress const& prog, std::string& report)
{
	if (a.empty () || a[0].empty ()) {
		return true;
	}
	std::vector<float> m = mono (a);
	long const L = (long)m.size ();
	size_t const N = scaled_pow2 (rate, 4096);
	size_t const hop = N / 16;
	if (L < (long)(N * 4)) {
		report = "De-wow: too short";
		return true;
	}
	FFT fft (N);
	std::vector<float> win = hann (N), buf (N);
	std::vector<Complex> spec (N / 2 + 1);
	size_t const blo = (size_t)ceil (100.0 * N / rate);
	size_t const bhi = std::min (N / 2 - 3, (size_t)(5000.0 * N / rate));
	size_t const nb = N / 2 + 1;

	std::vector<double> ph_prev (nb, 0), if_prev (nb, -1), if_cur (nb, -1), mag (nb, 0), mag_prev (nb, 0);
	long const T = (L - (long)N) / (long)hop + 1;
	std::vector<double> D (T, 0.0);
	std::vector<std::pair<double, double> > dv;
	std::vector<std::pair<double, size_t> > peaks;
	double const expct = 2.0 * M_PI * (double)hop / (double)N;
	/* largest plausible change of log speed per frame: 0.5 % wow at 4 Hz,
	 * or 0.15 % flutter at 40 Hz */
	double const dmax = (p.flutter ? 0.0015 * 2 * M_PI * 40.0 : 0.005 * 2 * M_PI * 4.0) * (double)hop / rate * 1.5;

	for (long t = 0; t < T; ++t) {
		long st = t * (long)hop;
		for (size_t i = 0; i < N; ++i) {
			buf[i] = m[st + i] * win[i];
		}
		fft.forward_real (buf.data (), spec.data ());
		double mx = 0;
		for (size_t b = blo - 2; b <= bhi + 2; ++b) {
			mag[b] = std::abs (spec[b]);
			mx = std::max (mx, mag[b]);
		}
		for (size_t b = blo - 2; b <= bhi + 2; ++b) {
			double ph = std::arg (spec[b]);
			if (t > 0) {
				double dphi = princarg (ph - ph_prev[b] - expct * (double)b);
				if_cur[b] = (double)b + dphi / expct;
			}
			ph_prev[b] = ph;
		}
		if (t >= 2 && mx > 1e-6) {
			peaks.clear ();
			for (size_t b = blo; b <= bhi; ++b) {
				if (mag[b] > mag[b - 1] && mag[b] >= mag[b + 1] && mag[b] > mag[b - 2] && mag[b] >= mag[b + 2] && mag[b] > mx * 1e-3) {
					peaks.push_back (std::make_pair (mag[b], b));
				}
			}
			std::sort (peaks.begin (), peaks.end (), [] (auto const& x, auto const& y) { return x.first > y.first; });
			if (peaks.size () > 30) {
				peaks.resize (30);
			}
			dv.clear ();
			for (auto const& pk : peaks) {
				size_t b = pk.second;
				if (if_prev[b] <= 0 || if_cur[b] <= 0) continue;
				if (fabs (if_cur[b] - (double)b) > 1.0 || fabs (if_prev[b] - (double)b) > 1.0) continue;
				/* steady partials only: no note onsets or releases */
				if (mag_prev[b] < 0.7 * mag[b] || mag_prev[b] > 1.4 * mag[b]) continue;
				dv.push_back (std::make_pair (log (if_cur[b]) - log (if_prev[b]), pk.first));
			}
			if (dv.size () >= 4) {
				double d = weighted_median (dv);
				/* a speed error moves every partial together: most of them
				 * must agree with the median, or this frame is a note change */
				size_t agree = 0;
				for (auto const& e : dv) {
					if (fabs (e.first - d) < 2e-4) {
						++agree;
					}
				}
				if (agree * 3 >= dv.size () * 2 && fabs (d) < dmax) {
					D[t] = d;
				}
			}
		}
		std::swap (if_prev, if_cur);
		std::swap (mag_prev, mag);
		if (prog && (t % 512) == 0 && !prog (0.6 * (double)t / (double)T)) {
			return false;
		}
	}

	/* remove isolated outliers (median filter), then integrate */
	{
		int const half = p.flutter ? 1 : 7;
		std::vector<double> Dm (T, 0.0), win;
		for (long t = 0; t < T; ++t) {
			win.clear ();
			for (long j = std::max (0L, t - half); j <= std::min (T - 1, t + half); ++j) {
				win.push_back (D[j]);
			}
			Dm[t] = median (win);
		}
		D.swap (Dm);
	}
	/* log speed: integrate, then band-limit (zero phase) */
	std::vector<double> s (T, 0.0);
	for (long t = 1; t < T; ++t) {
		s[t] = s[t - 1] + D[t];
	}
	double const fr = rate / (double)hop;
	Biquad hp, lp;
	hp.highpass (fr, 0.25, M_SQRT1_2);
	filtfilt (hp, s);
	filtfilt (hp, s);
	lp.lowpass (fr, p.flutter ? std::min (60.0, fr * 0.4) : 6.0, M_SQRT1_2);
	filtfilt (lp, s);
	double const amt = std::max (0.0, std::min (1.0, p.amount));
	double maxdev = 0;
	for (auto& v : s) {
		v *= amt;
		maxdev = std::max (maxdev, fabs (exp (v) - 1.0));
	}
	if (maxdev < 0.0005) {
		report = "De-wow: no speed variation found (nothing changed)";
		return true;
	}

	/* speed at input position T (frames centred at t*hop + N/2) */
	auto speed_at = [&] (double pos) {
		double ft = (pos - (double)N / 2) / (double)hop;
		if (ft <= 0) return exp (s.front ());
		if (ft >= (double)(T - 1)) return exp (s.back ());
		long i = (long)ft;
		double f = ft - (double)i;
		return exp (s[i] * (1 - f) + s[i + 1] * f);
	};

	/* map output sample n -> input position: dPos/dn = 1 / speed(Pos) */
	std::vector<double> pos (L);
	double P = 0;
	for (long n = 0; n < L; ++n) {
		pos[n] = P;
		P += 1.0 / speed_at (P);
	}
	/* keep the average alignment: remove the mean offset */
	double off = 0;
	for (long n = 0; n < L; ++n) off += pos[n] - (double)n;
	off /= (double)L;
	for (long n = 0; n < L; ++n) pos[n] -= off;

	SincTable const tab;
	for (size_t c = 0; c < a.size (); ++c) {
		std::vector<float> src = a[c];
		auto& x = a[c];
		for (long n = 0; n < L; ++n) {
			x[n] = tab.interp (src, pos[n]);
			if (prog && (n % 262144) == 0 && !prog (0.6 + 0.4 * ((double)c + (double)n / (double)L) / (double)a.size ())) {
				return false;
			}
		}
	}
	report = "De-wow: max. speed deviation " + fmt (maxdev * 100.0, 2) + " %" + (p.flutter ? " (wow + flutter)" : " (wow)");
	return true;
}
