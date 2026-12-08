/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

/* DC removal, de-wind (adaptive high-pass) and de-plosive (low-band ducking). */

#include <cmath>

#include "restore/dsp_util.h"

using namespace ArtesaRestore;
using namespace ArtesaRestore::Util;

/* ------------------------------------------------------------------- DC */

bool
ArtesaRestore::remove_dc (Planar& a, double rate, Progress const& prog, std::string& report)
{
	double worst = 0;
	Biquad hp;
	hp.highpass (rate, 5.0, M_SQRT1_2);
	for (size_t c = 0; c < a.size (); ++c) {
		auto& x = a[c];
		if (x.empty ()) {
			continue;
		}
		double sum = 0;
		for (float v : x) {
			sum += v;
		}
		double const mean = sum / (double)x.size ();
		worst = std::max (worst, fabs (mean));
		for (float& v : x) {
			v = (float)(v - mean);
		}
		filtfilt (hp, x);
		if (prog && !prog ((c + 1.0) / a.size ())) {
			return false;
		}
	}
	if (worst > 1e-6) {
		report = "DC: offset " + fmt (lin2db (worst), 1) + " dBFS removed";
	} else {
		report = "DC: no significant offset (below 5 Hz filtered)";
	}
	return true;
}

/* --------------------------------------------------------- shared helpers */

/** Moving RMS over a centred window of `w` samples. */
static std::vector<float>
moving_rms (std::vector<float> const& x, size_t w)
{
	std::vector<float> out (x.size ());
	if (x.empty ()) {
		return out;
	}
	w = std::max<size_t> (1, w);
	size_t const h = w / 2;
	double acc = 0;
	size_t lo = 0, hi = 0; /* window [lo, hi) */
	for (size_t i = 0; i < x.size (); ++i) {
		size_t nlo = i > h ? i - h : 0;
		size_t nhi = std::min (x.size (), i + h + 1);
		while (hi < nhi) { acc += (double)x[hi] * x[hi]; ++hi; }
		while (lo < nlo) { acc -= (double)x[lo] * x[lo]; ++lo; }
		out[i] = (float)sqrt (std::max (0.0, acc) / (double)(hi - lo));
	}
	return out;
}

/** Peak-hold smoothing of a control curve, both directions:
 * `attack` samples before an event, `release` samples after it. */
static void
hold_smooth (std::vector<float>& v, double attack, double release)
{
	if (v.empty ()) {
		return;
	}
	float const rf = (float)exp (-1.0 / std::max (1.0, release));
	float const af = (float)exp (-1.0 / std::max (1.0, attack));
	float s = 0;
	for (size_t i = 0; i < v.size (); ++i) {
		s = std::max (v[i], s * rf);
		v[i] = s;
	}
	s = 0;
	for (size_t i = v.size (); i-- > 0;) {
		s = std::max (v[i], s * af);
		v[i] = s;
	}
}

/** Periodicity of a low band around each block (max normalised
 * autocorrelation past its first zero crossing, lags up to 30 ms, 50 ms
 * windows, on a 1 kHz copy).
 * Wind and plosive pops are aperiodic bursts; bass notes and kick drums
 * ring at a pitch, so this keeps both modules off music's low end. */
static std::vector<float>
lf_periodicity (std::vector<float> const& lowband, double rate, size_t blk)
{
	size_t const dec = std::max<size_t> (1, (size_t)(rate / 1000.0));
	double const dr = rate / (double)dec;
	std::vector<float> d (lowband.size () / dec);
	for (size_t i = 0; i < d.size (); ++i) {
		d[i] = lowband[i * dec]; /* already low-passed well below 500 Hz */
	}
	size_t const nb = (lowband.size () + blk - 1) / blk;
	std::vector<float> out (nb, 0.f);
	long const W = (long)(0.050 * dr);
	long const lmax = (long)(0.030 * dr);
	for (size_t b = 0; b < nb; ++b) {
		long const c = (long)((b * blk + blk / 2) / dec);
		long const s = c - W / 2;
		if (s < 0 || s + W + lmax >= (long)d.size ()) {
			continue;
		}
		double e0 = 0;
		for (long i = 0; i < W; ++i) e0 += (double)d[s + i] * d[s + i];
		if (e0 < 1e-12) {
			continue;
		}
		/* a pitched sound has a second autocorrelation peak (at its period)
		 * after the first zero crossing; low-passed noise just decays */
		double best = 0;
		bool crossed = false;
		for (long l = 1; l <= lmax; ++l) {
			double acc = 0, el = 0;
			for (long i = 0; i < W; ++i) {
				acc += (double)d[s + i] * d[s + i + l];
				el  += (double)d[s + i + l] * d[s + i + l];
			}
			double const r = acc / sqrt (e0 * el + 1e-20);
			if (!crossed) {
				crossed = r < 0;
				continue;
			}
			best = std::max (best, r);
		}
		out[b] = (float)best;
	}
	return out;
}

/* ----------------------------------------------------------------- wind */

namespace {

/** TPT state-variable high-pass (stable under fast cut-off modulation). */
struct SVFHighPass {
	double ic1 = 0, ic2 = 0, a1 = 0, a2 = 0, a3 = 0, k = M_SQRT2;
	void set (double rate, double fc) {
		double g = tan (M_PI * std::min (fc, rate * 0.45) / rate);
		a1 = 1.0 / (1.0 + g * (g + k));
		a2 = g * a1;
		a3 = g * a2;
	}
	inline double run (double x) {
		double v3 = x - ic2;
		double v1 = a1 * ic1 + a2 * v3;
		double v2 = ic2 + a2 * ic1 + a3 * v3;
		ic1 = 2 * v1 - ic1;
		ic2 = 2 * v2 - ic2;
		return x - k * v1 - v2;
	}
};

} // namespace

bool
ArtesaRestore::dewind (Planar& a, double rate, WindParams const& p, Progress const& prog, std::string& report)
{
	if (a.empty () || a[0].empty ()) {
		return true;
	}
	std::vector<float> m = mono (a);
	std::vector<float> lo = m, mid = m;
	Biquad f;
	f.lowpass (rate, 120.0, M_SQRT1_2);
	filtfilt (f, lo);
	f.highpass (rate, 300.0, M_SQRT1_2);
	filtfilt (f, mid);
	f.lowpass (rate, 2000.0, M_SQRT1_2);
	filtfilt (f, mid);

	size_t const blk = std::max<size_t> (16, (size_t)(rate * 0.005));
	size_t const nb  = (m.size () + blk - 1) / blk;
	double const thr = 20.0 - 2.0 * std::max (1.0, std::min (10.0, p.sensitivity)); /* dB of LF excess */
	std::vector<float> amt (nb, 0.f);
	std::vector<float> const per = lf_periodicity (lo, rate, blk);
	for (size_t b = 0; b < nb; ++b) {
		double el = 0, em = 0;
		size_t s = b * blk, e = std::min (m.size (), s + blk);
		for (size_t i = s; i < e; ++i) {
			el += (double)lo[i] * lo[i];
			em += (double)mid[i] * mid[i];
		}
		el /= (double)(e - s);
		em /= (double)(e - s);
		if (el < 1e-7) { /* below about -70 dBFS: nothing to do */
			continue;
		}
		if (per[b] > 0.6f) { /* pitched: bass or kick, not wind */
			continue;
		}
		double r = 10.0 * log10 ((el + 1e-14) / (em + 1e-14));
		amt[b] = (float)std::max (0.0, std::min (1.0, (r - thr) / 12.0));
	}
	/* 10 ms before a gust, 150 ms after */
	hold_smooth (amt, 0.010 * rate / blk, 0.150 * rate / blk);

	size_t active = 0;
	for (float v : amt) {
		if (v > 0.05f) {
			++active;
		}
	}
	if (prog && !prog (0.2)) {
		return false;
	}

	double const base = 20.0;
	double const top  = std::max (base * 1.5, p.max_cutoff);
	auto cutoff_at = [&] (size_t i) {
		double pos = (double)i / (double)blk - 0.5;
		size_t b0 = (size_t)std::max (0.0, floor (pos));
		size_t b1 = std::min (nb - 1, b0 + 1);
		double fr = std::max (0.0, std::min (1.0, pos - (double)b0));
		double v = amt[std::min (b0, nb - 1)] * (1 - fr) + amt[b1] * fr;
		return base * pow (top / base, v);
	};

	size_t const upd = 32;
	for (size_t c = 0; c < a.size (); ++c) {
		auto& x = a[c];
		SVFHighPass hp;
		for (size_t i = 0; i < x.size (); ++i) {
			if (i % upd == 0) {
				hp.set (rate, cutoff_at (i));
			}
			x[i] = (float)hp.run (x[i]);
		}
		SVFHighPass hb;
		for (size_t i = x.size (); i-- > 0;) {
			if (i % upd == upd - 1 || i == x.size () - 1) {
				hb.set (rate, cutoff_at (i));
			}
			x[i] = (float)hb.run (x[i]);
		}
		if (prog && !prog (0.2 + 0.8 * (c + 1.0) / a.size ())) {
			return false;
		}
	}
	double secs = (double)active * blk / rate;
	report = "De-wind: filter active " + fmt (secs, 1) + " s (up to " + fmt (top, 0) + " Hz)";
	return true;
}

/* -------------------------------------------------------------- plosive */

bool
ArtesaRestore::deplosive (Planar& a, double rate, PlosiveParams const& p, Progress const& prog, std::string& report)
{
	if (a.empty () || a[0].empty ()) {
		return true;
	}
	Biquad lp;
	lp.lowpass (rate, std::max (40.0, std::min (500.0, p.crossover)), M_SQRT1_2);

	/* zero-phase low band, high band as the exact complement */
	Planar low (a.size ());
	for (size_t c = 0; c < a.size (); ++c) {
		low[c] = a[c];
		filtfilt (lp, low[c]);
	}
	std::vector<float> lm = mono (low);
	std::vector<float> m  = mono (a);
	std::vector<float> hm (m.size ());
	for (size_t i = 0; i < m.size (); ++i) {
		hm[i] = m[i] - lm[i];
	}
	size_t const w = std::max<size_t> (8, (size_t)(rate * 0.005));
	std::vector<float> el = moving_rms (lm, w);
	std::vector<float> eh = moving_rms (hm, w);
	if (prog && !prog (0.4)) {
		return false;
	}

	double const sens = std::max (1.0, std::min (10.0, p.sensitivity));
	double const thr  = 18.0 - 1.5 * sens; /* low band over high band, dB */
	size_t const pblk = std::max<size_t> (16, (size_t)(rate * 0.005));
	std::vector<float> const per = lf_periodicity (lm, rate, pblk);
	std::vector<float> gr (m.size (), 0.f);
	for (size_t i = 0; i < m.size (); ++i) {
		if (el[i] < 3e-3f) { /* ~ -50 dBFS */
			continue;
		}
		if (per[i / pblk] > 0.6f) { /* pitched low end (kick, bass, voiced sound) */
			continue;
		}
		double r = lin2db ((el[i] + 1e-9) / (eh[i] + 1e-9));
		if (r > thr) {
			gr[i] = (float)std::min (p.max_reduction, r - thr);
		}
	}
	hold_smooth (gr, 0.003 * rate, 0.040 * rate);

	size_t events = 0;
	bool in = false;
	for (size_t i = 0; i < gr.size (); ++i) {
		if (!in && gr[i] > 1.f) { ++events; in = true; }
		else if (in && gr[i] < 0.5f) { in = false; }
	}

	for (size_t c = 0; c < a.size (); ++c) {
		auto& x = a[c];
		auto const& l = low[c];
		for (size_t i = 0; i < x.size (); ++i) {
			if (gr[i] > 0.f) {
				float g = (float)db2lin (-gr[i]);
				x[i] = (x[i] - l[i]) + l[i] * g;
			}
		}
	}
	if (prog && !prog (1.0)) {
		return false;
	}
	report = "De-plosive: " + std::to_string (events) + " plosives softened (< " + fmt (p.crossover, 0) + " Hz)";
	return true;
}
