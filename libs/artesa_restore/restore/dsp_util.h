/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#pragma once

/* Internal helpers shared by the restoration modules (not exported). */

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <string>
#include <vector>

#include "restore/restore.h"

namespace ArtesaRestore {
namespace Util {

/** Direct-form-I biquad (double precision state). */
struct Biquad {
	double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
	double x1 = 0, x2 = 0, y1 = 0, y2 = 0;

	void reset () { x1 = x2 = y1 = y2 = 0; }

	inline double run (double x) {
		double y = b0 * x + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2;
		x2 = x1; x1 = x; y2 = y1; y1 = y;
		return y;
	}

	/* RBJ cookbook */
	void lowpass  (double rate, double f, double q);
	void highpass (double rate, double f, double q);
	/** Band-pass with 0 dB peak gain. */
	void bandpass (double rate, double f, double q);
};

/** Zero-phase (forward-backward) filtering of a whole buffer. */
void filtfilt (Biquad const& proto, std::vector<float>& x);
void filtfilt (Biquad const& proto, std::vector<double>& x);

/** Mono mix (mean of channels). */
std::vector<float> mono (Planar const& a);

/** Median of a copy. */
double median (std::vector<double> v);

/** Autocorrelation r[0..p] of x[0..n). */
void autocorr (float const* x, size_t n, int p, std::vector<double>& r);

/** Levinson-Durbin: r[0..p] -> a[1..p] (a[0] unused) of x[n] ~ sum a[k] x[n-k].
 * Returns the prediction error power. */
double levinson (std::vector<double> const& r, int p, std::vector<double>& a);

/** Short "x.y" formatting. */
std::string fmt (double v, int decimals);

inline double db2lin (double db) { return pow (10.0, db / 20.0); }
inline double lin2db (double l)  { return 20.0 * log10 (std::max (l, 1e-20)); }

size_t FFT_pow2_near (double v);

inline size_t scaled_pow2 (double rate, size_t at48k) {
	return FFT_pow2_near ((double)at48k * rate / 48000.0);
}

/** Split progress of one module into equal parts. */
struct SubProgress {
	Progress const& p;
	double base, span;
	SubProgress (Progress const& pp, double b, double s) : p (pp), base (b), span (s) {}
	bool operator() (double f) const { return p ? p (base + span * std::min (1.0, std::max (0.0, f))) : true; }
};

} // namespace Util
} // namespace ArtesaRestore
