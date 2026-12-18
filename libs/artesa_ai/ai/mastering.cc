/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

/* Mastering by reference with ITO-Master's predictor.
 *
 * The networks (CC BY-NC 4.0, Sony Research) run in ONNX Runtime. Everything
 * else is written here from the descriptions of the algorithms it must
 * reproduce, so that a mix prepared and processed by Artesa matches the
 * original Python implementation:
 *
 *  - pyloudnorm's BS.1770 meter (its K-weighting biquads and gating);
 *  - the input normalisation of ITO-Master's Audio_Effects_Normalizer for a
 *    mix: EQ matching to an average spectrum (STFT of 65536, a 1001-tap
 *    FIR from scipy's firwin2, zero-phase with filtfilt), stereo image
 *    balance, loudness;
 *  - the chain of dasp-pytorch / torchcomp effects (RBJ biquads, tanh
 *    saturation, Linkwitz-Riley crossovers, compressor/expander and limiter
 *    gain computers with one-pole ballistics).
 *
 * dasp-pytorch applies its biquads with the frequency-sampling method over a
 * FFT at least twice the signal long; that is the IIR filter itself up to
 * the aliasing of its tail, so here they run as IIR filters in double
 * precision. */

#include <algorithm>
#include <chrono>
#include <cmath>
#include <complex>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <limits>
#include <map>
#include <mutex>

#include "ai/audio_util.h"
#include "ai/mastering.h"
#include "ai/models.h"

using namespace ArtesaAI;
namespace fs = std::filesystem;

typedef std::complex<double> Cx;

MasteringModelInfo::MasteringModelInfo ()
	: rate (44100)
	, norm_fft (65536)
	, norm_hop (16384)
	, norm_taps (1001)
	, norm_eq_lufs (-30)
	, norm_min_db (-40)
	, norm_mono_threshold (0.975)
	, norm_imager (0.8833)
	, norm_loudness (-15.69)
	, output_lufs (-14)
	, random_weights (false)
{
}

MasteringOptions::MasteringOptions ()
	: loudness (ModelDefault)
	, target_lufs (-14)
	, analysis_seconds (30)
	, reference_seconds (60)
{
}

namespace {

std::string const model_id = "master-ito";

/* ------------------------------------------------------------------ FFT */

/** Iterative radix-2 complex FFT, double precision. */
class DFFT
{
public:
	explicit DFFT (size_t n)
		: _n (n)
		, _rev (n)
		, _tw (n / 2)
	{
		int bits = 0;
		while (((size_t)1 << bits) < n) {
			++bits;
		}
		for (size_t i = 0; i < n; ++i) {
			size_t r = 0;
			for (int b = 0; b < bits; ++b) {
				if (i & ((size_t)1 << b)) {
					r |= (size_t)1 << (bits - 1 - b);
				}
			}
			_rev[i] = r;
		}
		for (size_t k = 0; k < n / 2; ++k) {
			_tw[k] = std::polar (1.0, -2.0 * M_PI * (double)k / (double)n);
		}
	}

	void forward (Cx* a) const { run (a, false); }
	void inverse (Cx* a) const
	{
		run (a, true);
		double const s = 1.0 / (double)_n;
		for (size_t i = 0; i < _n; ++i) {
			a[i] *= s;
		}
	}

private:
	void run (Cx* a, bool inv) const
	{
		for (size_t i = 0; i < _n; ++i) {
			if (i < _rev[i]) {
				std::swap (a[i], a[_rev[i]]);
			}
		}
		for (size_t len = 2; len <= _n; len <<= 1) {
			size_t const step = _n / len;
			for (size_t i = 0; i < _n; i += len) {
				for (size_t j = 0; j < len / 2; ++j) {
					Cx w = _tw[j * step];
					if (inv) {
						w = std::conj (w);
					}
					Cx const u = a[i + j];
					Cx const v = a[i + j + len / 2] * w;
					a[i + j]           = u + v;
					a[i + j + len / 2] = u - v;
				}
			}
		}
	}

	size_t              _n;
	std::vector<size_t> _rev;
	std::vector<Cx>     _tw;
};

/* -------------------------------------------------------------- biquads */

struct Biquad {
	double b0, b1, b2, a1, a2; /* normalised by a0 */
};

/** The RBJ cookbook forms as dasp_pytorch.signal.biquad and pyloudnorm write them. */
Biquad
design (char const* type, double gain_db, double fc, double q, double rate)
{
	double const A     = std::pow (10.0, gain_db / 40.0);
	double const w0    = 2.0 * M_PI * (fc / rate);
	double const alpha = std::sin (w0) / (2.0 * q);
	double const c     = std::cos (w0);
	double const sA    = std::sqrt (A);
	double b0, b1, b2, a0, a1, a2;
	std::string const t (type);
	if (t == "high_shelf") {
		b0 = A * ((A + 1) + (A - 1) * c + 2 * sA * alpha);
		b1 = -2 * A * ((A - 1) + (A + 1) * c);
		b2 = A * ((A + 1) + (A - 1) * c - 2 * sA * alpha);
		a0 = (A + 1) - (A - 1) * c + 2 * sA * alpha;
		a1 = 2 * ((A - 1) - (A + 1) * c);
		a2 = (A + 1) - (A - 1) * c - 2 * sA * alpha;
	} else if (t == "low_shelf") {
		b0 = A * ((A + 1) - (A - 1) * c + 2 * sA * alpha);
		b1 = 2 * A * ((A - 1) - (A + 1) * c);
		b2 = A * ((A + 1) - (A - 1) * c - 2 * sA * alpha);
		a0 = (A + 1) + (A - 1) * c + 2 * sA * alpha;
		a1 = -2 * ((A - 1) + (A + 1) * c);
		a2 = (A + 1) + (A - 1) * c - 2 * sA * alpha;
	} else if (t == "peaking") {
		b0 = 1 + alpha * A;
		b1 = -2 * c;
		b2 = 1 - alpha * A;
		a0 = 1 + alpha / A;
		a1 = -2 * c;
		a2 = 1 - alpha / A;
	} else if (t == "low_pass") {
		b0 = (1 - c) / 2;
		b1 = 1 - c;
		b2 = (1 - c) / 2;
		a0 = 1 + alpha;
		a1 = -2 * c;
		a2 = 1 - alpha;
	} else { /* high_pass */
		b0 = (1 + c) / 2;
		b1 = -(1 + c);
		b2 = (1 + c) / 2;
		a0 = 1 + alpha;
		a1 = -2 * c;
		a2 = 1 - alpha;
	}
	return Biquad{ b0 / a0, b1 / a0, b2 / a0, a1 / a0, a2 / a0 };
}

/** Direct form II transposed, zero initial state (scipy's lfilter). */
void
iir (Biquad const& f, std::vector<double>& x)
{
	double z1 = 0, z2 = 0;
	for (auto& v : x) {
		double const in = v;
		double const y  = f.b0 * in + z1;
		z1              = f.b1 * in - f.a1 * y + z2;
		z2              = f.b2 * in - f.a2 * y;
		v               = y;
	}
}

/* ------------------------------------------------------------- loudness */

double
loudness_of (std::vector<std::vector<double> > const& ch, double rate)
{
	if (ch.empty () || ch[0].empty ()) {
		return -std::numeric_limits<double>::infinity ();
	}
	size_t const N = ch[0].size ();
	double const Tg = 0.4, step = 0.25;
	if ((double)N < Tg * rate) {
		return -std::numeric_limits<double>::infinity ();
	}
	Biquad const shelf = design ("high_shelf", 4.0, 1500.0, 1.0 / std::sqrt (2.0), rate);
	Biquad const hp    = design ("high_pass", 0.0, 38.0, 0.5, rate);
	static double const G[5] = { 1.0, 1.0, 1.0, 1.41, 1.41 };

	double const T       = (double)N / rate;
	long const   nblocks = (long)std::nearbyint ((T - Tg) / (Tg * step)) + 1; /* np.round: half to even */
	if (nblocks <= 0) {
		return -std::numeric_limits<double>::infinity ();
	}
	size_t const nch = std::min<size_t> (5, ch.size ());
	std::vector<std::vector<double> > z (nch, std::vector<double> ((size_t)nblocks, 0.0));
	for (size_t c = 0; c < nch; ++c) {
		std::vector<double> y (ch[c]);
		iir (shelf, y);
		iir (hp, y);
		/* prefix sums of squares for the overlapping blocks */
		std::vector<double> cum (N + 1, 0.0);
		for (size_t i = 0; i < N; ++i) {
			cum[i + 1] = cum[i] + y[i] * y[i];
		}
		for (long j = 0; j < nblocks; ++j) {
			long l = (long)(Tg * ((double)j * step) * rate);
			long u = (long)(Tg * ((double)j * step + 1) * rate);
			l      = std::min<long> (std::max<long> (0, l), (long)N);
			u      = std::min<long> (std::max<long> (l, u), (long)N);
			z[c][j] = (1.0 / (Tg * rate)) * (cum[u] - cum[l]);
		}
	}
	std::vector<double> l ((size_t)nblocks);
	for (long j = 0; j < nblocks; ++j) {
		double s = 0;
		for (size_t c = 0; c < nch; ++c) {
			s += G[c] * z[c][j];
		}
		l[j] = -0.691 + 10.0 * std::log10 (s);
	}
	auto gated_mean = [&] (double gamma_r, bool use_r, std::vector<double>& avg) -> bool {
		avg.assign (nch, 0.0);
		long n = 0;
		for (long j = 0; j < nblocks; ++j) {
			bool const in = use_r ? (l[j] > gamma_r && l[j] > -70.0) : (l[j] >= -70.0);
			if (!in) {
				continue;
			}
			++n;
			for (size_t c = 0; c < nch; ++c) {
				avg[c] += z[c][j];
			}
		}
		if (n == 0) {
			return false;
		}
		for (auto& a : avg) {
			a /= (double)n;
		}
		return true;
	};
	std::vector<double> avg;
	if (!gated_mean (0, false, avg)) {
		return -std::numeric_limits<double>::infinity (); /* pyloudnorm: NaN -> -inf */
	}
	double s = 0;
	for (size_t c = 0; c < nch; ++c) {
		s += G[c] * avg[c];
	}
	double const gamma_r = -0.691 + 10.0 * std::log10 (s) - 10.0;
	if (!gated_mean (gamma_r, true, avg)) {
		return -std::numeric_limits<double>::infinity ();
	}
	s = 0;
	for (size_t c = 0; c < nch; ++c) {
		s += G[c] * avg[c];
	}
	return -0.691 + 10.0 * std::log10 (s);
}

/** ITO-Master's lufs_normalize (fx_utils and data_normalization): measured on
 * x + 1e-10, gain to the target, scaled down if the peak exceeds 1. */
void
lufs_normalize_d (std::vector<std::vector<double> >& x, double rate, double target)
{
	std::vector<std::vector<double> > m (x);
	for (auto& c : m) {
		for (auto& v : c) {
			v += 1e-10;
		}
	}
	double const L = loudness_of (m, rate);
	if (!std::isfinite (L)) {
		return; /* silence: the original would produce NaN; leave it alone */
	}
	double const g    = std::pow (10.0, (target - L) / 20.0);
	double       peak = 0;
	for (auto& c : x) {
		for (auto& v : c) {
			v *= g;
			peak = std::max (peak, std::fabs (v));
		}
	}
	double const div = std::max (1.0, 1e-6 + peak);
	if (div != 1.0) {
		for (auto& c : x) {
			for (auto& v : c) {
				v /= div;
			}
		}
	}
}

double
max_db (std::vector<std::vector<double> > const& x)
{
	double m = 0;
	for (auto const& c : x) {
		for (double v : c) {
			m = std::max (m, std::fabs (v));
		}
	}
	return 20.0 * std::log10 (m + 1e-30);
}

/* ------------------------------------------------------------ FIR (EQ) */

std::vector<double>
firwin2_impl (int numtaps, std::vector<double> const& freq, std::vector<double> const& gain)
{
	/* scipy.signal.firwin2, type I (odd numtaps), nyq = 1, Hamming window */
	int const nfreqs = 1 + (1 << (int)std::ceil (std::log2 ((double)numtaps)));
	std::vector<double> x ((size_t)nfreqs), fx ((size_t)nfreqs);
	size_t k = 0;
	for (int i = 0; i < nfreqs; ++i) {
		x[i] = (double)i / (double)(nfreqs - 1);
		/* np.interp over the (increasing) grid */
		while (k + 1 < freq.size () && freq[k + 1] < x[i]) {
			++k;
		}
		if (x[i] <= freq.front ()) {
			fx[i] = gain.front ();
		} else if (x[i] >= freq.back ()) {
			fx[i] = gain.back ();
		} else {
			size_t j = k;
			while (j + 1 < freq.size () && freq[j + 1] < x[i]) {
				++j;
			}
			double const f0 = freq[j], f1 = freq[j + 1];
			double const t  = f1 > f0 ? (x[i] - f0) / (f1 - f0) : 0.0;
			fx[i]           = gain[j] + t * (gain[j + 1] - gain[j]);
		}
	}
	/* shifted by (numtaps - 1) / 2, then irfft of length 2 (nfreqs - 1) */
	int const M = 2 * (nfreqs - 1);
	std::vector<Cx> spec ((size_t)M, Cx (0, 0));
	for (int i = 0; i < nfreqs; ++i) {
		Cx const shift = std::exp (Cx (0, -(double)(numtaps - 1) / 2.0 * M_PI * x[i]));
		spec[i]        = fx[i] * shift;
	}
	/* hermitian completion (irfft ignores the imaginary parts at 0 and nyquist) */
	spec[0]          = Cx (spec[0].real (), 0);
	spec[nfreqs - 1] = Cx (spec[nfreqs - 1].real (), 0);
	for (int i = 1; i < nfreqs - 1; ++i) {
		spec[M - i] = std::conj (spec[i]);
	}
	DFFT fft ((size_t)M);
	fft.inverse (spec.data ());
	std::vector<double> out ((size_t)numtaps);
	for (int n = 0; n < numtaps; ++n) {
		double const w = 0.54 - 0.46 * std::cos (2.0 * M_PI * (double)n / (double)(numtaps - 1)); /* symmetric Hamming */
		out[n]         = spec[n].real () * w;
	}
	return out;
}

/** y = FIR(b) over x, as lfilter (b, 1, x, zi = lfilter_zi * x[0]): the
 * filter's history holds x[0]. Overlap-add with FFT blocks. */
void
fir_steady (std::vector<double> const& b, std::vector<double>& x)
{
	size_t const T = b.size ();
	size_t const N = x.size ();
	if (N == 0 || T == 0) {
		return;
	}
	/* prepend T - 1 copies of x[0]: identical to the steady-state initial conditions */
	std::vector<double> in (T - 1 + N);
	std::fill (in.begin (), in.begin () + (T - 1), x[0]);
	std::copy (x.begin (), x.end (), in.begin () + (T - 1));

	size_t F = 1;
	while (F < 4 * T) {
		F <<= 1;
	}
	size_t const L = F - T + 1;
	DFFT         fft (F);
	std::vector<Cx> H (F, Cx (0, 0));
	for (size_t i = 0; i < T; ++i) {
		H[i] = b[i];
	}
	fft.forward (H.data ());

	std::vector<double> out (in.size () + T, 0.0);
	std::vector<Cx>     buf (F);
	/* two real blocks per complex FFT */
	for (size_t pos = 0; pos < in.size (); pos += 2 * L) {
		size_t const p2 = pos + L;
		for (size_t i = 0; i < F; ++i) {
			double re = 0, im = 0;
			if (i < L && pos + i < in.size ()) {
				re = in[pos + i];
			}
			if (i < L && p2 + i < in.size ()) {
				im = in[p2 + i];
			}
			buf[i] = Cx (re, im);
		}
		fft.forward (buf.data ());
		for (size_t i = 0; i < F; ++i) {
			buf[i] *= H[i];
		}
		fft.inverse (buf.data ());
		for (size_t i = 0; i < F; ++i) {
			if (pos + i < out.size ()) {
				out[pos + i] += buf[i].real ();
			}
			if (p2 + i < out.size ()) {
				out[p2 + i] += buf[i].imag ();
			}
		}
	}
	for (size_t i = 0; i < N; ++i) {
		x[i] = out[T - 1 + i];
	}
}

void
filtfilt_impl (std::vector<double> const& b, std::vector<double>& x)
{
	/* scipy: padtype odd, padlen 3 * len (b) */
	size_t const N    = x.size ();
	size_t       edge = 3 * b.size ();
	if (N <= edge) {
		edge = N > 1 ? N - 1 : 0; /* scipy refuses; keep going with what fits */
	}
	std::vector<double> ext (N + 2 * edge);
	for (size_t i = 0; i < edge; ++i) {
		ext[i] = 2 * x[0] - x[edge - i];
	}
	std::copy (x.begin (), x.end (), ext.begin () + edge);
	for (size_t i = 0; i < edge; ++i) {
		ext[edge + N + i] = 2 * x[N - 1] - x[N - 2 - i];
	}
	fir_steady (b, ext);
	std::reverse (ext.begin (), ext.end ());
	fir_steady (b, ext);
	std::reverse (ext.begin (), ext.end ());
	std::copy (ext.begin () + edge, ext.begin () + edge + N, x.begin ());
}

/** get_eq_matching for one channel (already padded by the caller). */
void
eq_match (MasteringModelInfo const& m, std::vector<double>& x, double rate)
{
	{
		std::vector<std::vector<double> > one (1, x);
		if (!(max_db (one) > m.norm_min_db)) {
			return;
		}
		lufs_normalize_d (one, rate, m.norm_eq_lufs);
		x.swap (one[0]);
	}
	size_t const n_fft = (size_t)m.norm_fft;
	size_t const hop   = (size_t)m.norm_hop;
	size_t const bins  = n_fft / 2 + 1;
	if (m.eq_target.size () != bins || x.size () < n_fft) {
		return;
	}
	/* STFT without centring, sqrt(Hann) window, mean magnitude */
	std::vector<double> win (n_fft);
	for (size_t i = 0; i < n_fft; ++i) {
		win[i] = std::sqrt (0.5 - 0.5 * std::cos (2.0 * M_PI * (double)i / (double)n_fft));
	}
	size_t const frames = 1 + (x.size () - n_fft) / hop;
	std::vector<double> avg (bins, 0.0);
	DFFT                fft (n_fft);
	std::vector<Cx>     buf (n_fft);
	/* two real frames per complex FFT */
	for (size_t f = 0; f < frames; f += 2) {
		bool const two = f + 1 < frames;
		for (size_t i = 0; i < n_fft; ++i) {
			double const a = x[f * hop + i] * win[i];
			double const b = two ? x[(f + 1) * hop + i] * win[i] : 0.0;
			buf[i]         = Cx (a, b);
		}
		fft.forward (buf.data ());
		for (size_t k = 0; k < bins; ++k) {
			Cx const zk = buf[k];
			Cx const zn = std::conj (buf[(n_fft - k) % n_fft]);
			Cx const A  = 0.5 * (zk + zn);
			Cx const B  = Cx (0, -0.5) * (zk - zn);
			avg[k] += std::abs (A);
			if (two) {
				avg[k] += std::abs (B);
			}
		}
	}
	for (auto& a : avg) {
		a /= (double)frames;
	}
	/* the gain curve: sqrt of target / average (in amplitude) */
	std::vector<double> freq (bins), gain (bins);
	for (size_t k = 0; k < bins; ++k) {
		freq[k] = (double)k / (double)(bins - 1);
		gain[k] = std::sqrt ((m.eq_target[k] + 1e-30) / (avg[k] + 1e-30));
	}
	std::vector<double> const b = firwin2_impl (m.norm_taps, freq, gain);
	filtfilt_impl (b, x);
}

/** process_balance: data_1 gets tgt of the total energy, data_2 the rest. */
void
balance (std::vector<double>& d1, std::vector<double>& d2, double tgt, double eps = 1e-4)
{
	double e1 = 0, e2 = 0;
	for (double v : d1) {
		e1 += v * v;
	}
	for (double v : d2) {
		e2 += v * v;
	}
	double const total = e1 + e2;
	double const g1    = std::sqrt (tgt * total / (e1 + eps));
	double const ne1   = e1 * g1 * g1;
	double const left  = total - ne1;
	double const g2    = std::sqrt (std::max (0.0, left) / (e2 + 1e-3));
	for (auto& v : d1) {
		v *= g1;
	}
	for (auto& v : d2) {
		v *= g2;
	}
}

void
imager_normalize (MasteringModelInfo const& m, std::vector<std::vector<double> >& x, double rate)
{
	size_t const N = x[0].size ();
	std::vector<double> mid (N), side (N);
	auto to_ms = [&] () {
		for (size_t i = 0; i < N; ++i) {
			mid[i]  = x[0][i] + x[1][i];
			side[i] = x[0][i] - x[1][i];
		}
	};
	auto to_lr = [&] () {
		for (size_t i = 0; i < N; ++i) {
			x[0][i] = (mid[i] + side[i]) / 2;
			x[1][i] = (mid[i] - side[i]) / 2;
		}
	};
	to_ms ();
	double me = 0, se = 0;
	for (size_t i = 0; i < N; ++i) {
		me += mid[i] * mid[i];
		se += side[i] * side[i];
	}
	if (me + se > 0 && me / (me + se) > m.norm_mono_threshold) {
		/* almost mono: a Haas delay on the left channel, at the energy of the
		 * input. (ITO-Master draws the delay, feedback and channel at random;
		 * here they are fixed: 20 ms, 0.5, left.) */
		double e_in = 0, e_out = 0;
		long const d = (long)std::lround (0.020 * rate);
		std::vector<double> l (x[0]);
		for (size_t i = 0; i < N; ++i) {
			e_in += x[0][i] * x[0][i] + x[1][i] * x[1][i];
			long const j = ((long)i - d % (long)N + (long)N) % (long)N; /* np.roll */
			l[i] += 0.5 * x[0][j];
		}
		x[0].swap (l);
		for (size_t i = 0; i < N; ++i) {
			e_out += x[0][i] * x[0][i] + x[1][i] * x[1][i];
		}
		double const s = std::sqrt ((e_in / (2.0 * N)) / std::max (1e-7, e_out / (2.0 * N)));
		for (auto& c : x) {
			for (auto& v : c) {
				v *= s;
			}
		}
		to_ms ();
	}
	balance (mid, side, m.norm_imager);
	to_lr ();
	balance (x[0], x[1], 0.5);
	to_ms ();
	balance (mid, side, m.norm_imager);
	to_lr ();
}

/* ------------------------------------------------------------- dynamics */

double
ms2coef (double ms, double rate)
{
	return 1.0 - std::exp (-2200.0 / ms / rate);
}

/** torchcomp's compressor_core: one-pole smoothing, `at` while falling below the state. */
void
ballistics (std::vector<double>& x, double zi, double at, double rt)
{
	double g = zi;
	for (auto& f : x) {
		double const coeff = f < g ? at : rt;
		g                  = g * (1.0 - coeff) + coeff * f;
		f                  = g;
	}
}

/** torchcomp's compexp_gain over |x| (x: the band summed over the channels). */
std::vector<double>
compexp_gain (std::vector<double> const& sum, double ct, double cr, double et, double er, double at, double rt)
{
	double const cs = 1.0 - 1.0 / cr;
	double const es = 1.0 - 1.0 / er;
	std::vector<double> f (sum.size ());
	for (size_t i = 0; i < sum.size (); ++i) {
		double const L = 20.0 * std::log10 (std::max (std::fabs (sum[i]), 1e-12));
		double const g = std::min (0.0, std::min (cs * (ct - L), es * (et - L)));
		f[i]           = std::pow (10.0, g / 20.0);
	}
	ballistics (f, 1.0, at, rt);
	return f;
}

std::map<std::string, double>
fx_params (MasteringModelInfo const& m, std::vector<double> const& norm, std::string const& fx)
{
	std::map<std::string, double> p;
	for (size_t i = 0; i < m.params.size () && i < norm.size (); ++i) {
		if (m.params[i].fx == fx) {
			p[m.params[i].name] = m.params[i].lo + norm[i] * (m.params[i].hi - m.params[i].lo);
		}
	}
	return p;
}

std::vector<std::vector<double> >
to_double (Planar const& p)
{
	std::vector<std::vector<double> > d (p.size ());
	for (size_t c = 0; c < p.size (); ++c) {
		d[c].assign (p[c].begin (), p[c].end ());
	}
	return d;
}

void
to_float (std::vector<std::vector<double> > const& d, Planar& p)
{
	p.resize (d.size ());
	for (size_t c = 0; c < d.size (); ++c) {
		p[c].assign (d[c].begin (), d[c].end ());
	}
}

void
chain_d (MasteringModelInfo const& m, std::vector<double> const& norm, std::vector<std::vector<double> >& x)
{
	double const sr = m.rate;
	size_t const N  = x[0].size ();
	for (std::string const& fx : m.chain) {
		std::map<std::string, double> p = fx_params (m, norm, fx);
		if (fx == "eq") {
			static char const* const bands[] = { "low_shelf", "band0", "band1", "band2", "band3", "high_shelf" };
			for (char const* bnd : bands) {
				std::string const k (bnd);
				char const*       type = k == "low_shelf" ? "low_shelf" : k == "high_shelf" ? "high_shelf" : "peaking";
				Biquad const      f    = design (type, p[k + "_gain_db"], p[k + "_cutoff_freq"], p[k + "_q_factor"], sr);
				for (auto& c : x) {
					iir (f, c);
				}
			}
		} else if (fx == "distortion") {
			double const drive = std::pow (10.0, p["drive_db"] / 20.0);
			double const w     = p["parallel_weight_factor"];
			for (auto& c : x) {
				for (auto& v : c) {
					v = w * std::tanh (v * drive) + (1 - w) * v;
				}
			}
		} else if (fx == "multiband_comp") {
			std::vector<std::vector<double> > low (x), high (x), mid (x);
			Biquad const lp = design ("low_pass", 0.0, p["low_cutoff"], 1.0 / std::sqrt (2.0), sr);
			Biquad const hp = design ("high_pass", 0.0, p["high_cutoff"], 1.0 / std::sqrt (2.0), sr);
			for (size_t c = 0; c < x.size (); ++c) {
				iir (lp, low[c]);
				iir (lp, low[c]);
				iir (hp, high[c]);
				iir (hp, high[c]);
				for (size_t i = 0; i < N; ++i) {
					mid[c][i] = x[c][i] - low[c][i] - high[c][i];
				}
			}
			auto band = [&] (std::vector<std::vector<double> >& b, std::string const& k) {
				std::vector<double> sum (N, 0.0);
				for (auto const& c : b) {
					for (size_t i = 0; i < N; ++i) {
						sum[i] += c[i];
					}
				}
				std::vector<double> const g = compexp_gain (sum, p[k + "_comp_thresh"], p[k + "_comp_ratio"], p[k + "_exp_thresh"],
				                                            p[k + "_exp_ratio"], ms2coef (p[k + "_at"], sr), ms2coef (p[k + "_rt"], sr));
				for (auto& c : b) {
					for (size_t i = 0; i < N; ++i) {
						c[i] *= g[i];
					}
				}
			};
			band (low, "low_shelf");
			band (high, "high_shelf");
			band (mid, "mid_band");
			double const w = p["parallel_weight_factor"];
			for (size_t c = 0; c < x.size (); ++c) {
				for (size_t i = 0; i < N; ++i) {
					x[c][i] = w * (low[c][i] + high[c][i] + mid[c][i]) + (1 - w) * x[c][i];
				}
			}
		} else if (fx == "gain") {
			double const g = std::pow (10.0, p["gain_db"] / 20.0);
			for (auto& c : x) {
				for (auto& v : c) {
					v *= g;
				}
			}
		} else if (fx == "imager") {
			if (x.size () < 2) {
				continue;
			}
			double const w  = p["width"];
			double const r2 = std::sqrt (2.0);
			for (size_t i = 0; i < N; ++i) {
				double md = (x[0][i] + x[1][i]) / r2 * 2 * (1 - w);
				double sd = (x[0][i] - x[1][i]) / r2 * 2 * w;
				x[0][i]   = (md + sd) / r2;
				x[1][i]   = (md - sd) / r2;
			}
		} else if (fx == "limiter") {
			std::vector<double> peak (N, 0.0);
			for (auto const& c : x) {
				for (size_t i = 0; i < N; ++i) {
					peak[i] += c[i];
				}
			}
			for (auto& v : peak) {
				v = std::fabs (v);
			}
			double const at = ms2coef (p["at"], sr);
			double const rt = ms2coef (p["rt"], sr);
			ballistics (peak, 0.0, rt, at); /* torchcomp: the detector's times are swapped */
			double const lt = std::pow (10.0, p["threshold"] / 20.0);
			for (auto& v : peak) {
				v = v > 0 ? std::min (1.0, lt / v) : 1.0;
			}
			ballistics (peak, 1.0, at, rt);
			for (auto& c : x) {
				for (size_t i = 0; i < N; ++i) {
					c[i] *= peak[i];
				}
			}
		}
	}
}

/* ---------------------------------------------------------------- model */

bool
read_info (MasteringModelInfo& m, std::string& error)
{
	std::string const dir  = Models::dir ();
	std::string const json = (fs::path (dir) / (model_id + ".json")).string ();
	std::map<std::string, std::string> v;
	if (!read_flat_json (json, v, error)) {
		return false;
	}
	auto txt = [&] (char const* k) { auto i = v.find (k); return i == v.end () ? std::string () : i->second; };
	auto num = [&] (char const* k, double d) { auto i = v.find (k); return i == v.end () ? d : atof (i->second.c_str ()); };
	if (txt ("kind") != "ito-master") {
		error = json + " is not an ITO-Master model";
		return false;
	}
	m.id             = txt ("id");
	m.title          = txt ("title");
	m.license        = txt ("license");
	m.encoder_path   = (fs::path (dir) / txt ("encoder")).string ();
	m.predictor_path = (fs::path (dir) / txt ("predictor")).string ();
	m.rate           = (int)num ("sample_rate", 44100);
	m.chain          = split_list (txt ("chain"));
	m.norm_fft       = (int)num ("norm_fft", 65536);
	m.norm_hop       = (int)num ("norm_hop", 16384);
	m.norm_taps      = (int)num ("norm_taps", 1001);
	m.norm_eq_lufs   = num ("norm_eq_lufs", -30);
	m.norm_min_db    = num ("norm_min_db", -40);
	m.norm_mono_threshold = num ("norm_mono_threshold", 0.975);
	m.norm_imager    = num ("norm_imager", 0.8833);
	m.norm_loudness  = num ("norm_loudness", -15.69);
	m.output_lufs    = num ("output_lufs", -14);
	m.random_weights = txt ("random_weights") == "true";
	m.params.clear ();
	for (std::string const& s : split_list (txt ("params"))) {
		/* fx:name:lo:hi */
		size_t const a = s.find (':');
		size_t const b = a == std::string::npos ? a : s.find (':', a + 1);
		size_t const c = b == std::string::npos ? b : s.find (':', b + 1);
		if (c == std::string::npos) {
			error = json + ": bad parameter '" + s + "'";
			return false;
		}
		m.params.push_back (MasteringModelInfo::Param{ s.substr (0, a), s.substr (a + 1, b - a - 1),
		                                               atof (s.substr (b + 1, c - b - 1).c_str ()), atof (s.substr (c + 1).c_str ()) });
	}
	if (m.chain.empty () || m.params.empty () || m.norm_fft < 2 || (m.norm_fft & (m.norm_fft - 1)) || m.norm_taps < 3) {
		error = json + ": incomplete model description";
		return false;
	}
	std::string const eq = (fs::path (dir) / txt ("eq_target")).string ();
	std::ifstream     f (eq, std::ios::binary);
	if (!f) {
		error = "missing " + eq;
		return false;
	}
	size_t const bins = (size_t)m.norm_fft / 2 + 1;
	m.eq_target.assign (bins, 0.0);
	f.read ((char*)m.eq_target.data (), (std::streamsize)(bins * sizeof (double)));
	if ((size_t)f.gcount () != bins * sizeof (double)) {
		error = eq + ": too short";
		return false;
	}
	std::error_code ec;
	for (std::string const& p : { m.encoder_path, m.predictor_path }) {
		if (!fs::is_regular_file (p, ec)) {
			error = "missing " + p;
			return false;
		}
	}
	return true;
}

std::mutex                                       session_lock;
std::map<std::string, std::shared_ptr<Session> > sessions; /* by path + device */

std::shared_ptr<Session>
session_for (std::string const& path, Device device, std::string& error)
{
	std::string const key = path + "|" + device_name (device);
	{
		std::lock_guard<std::mutex> lm (session_lock);
		auto                        i = sessions.find (key);
		if (i != sessions.end ()) {
			return i->second;
		}
	}
	OpenOptions o;
	o.low_memory = true; /* whole songs: no arena */
	std::shared_ptr<Session> s = Runtime::instance ().open (path, device, error, o);
	if (s) {
		std::lock_guard<std::mutex> lm (session_lock);
		sessions[key] = s;
	}
	return s;
}

/** Stereo at the model's rate. */
bool
prepare (Planar const& in, double rate, int to, std::vector<std::vector<double> >& out, std::string& error)
{
	if (in.empty () || in[0].empty ()) {
		error = "no audio";
		return false;
	}
	long const N = resampled_length ((long)in[0].size (), rate, to);
	out.assign (2, std::vector<double> ());
	for (size_t c = 0; c < 2; ++c) {
		std::vector<float> r;
		if (!resample (in[std::min (c, in.size () - 1)], rate, r, to, N, error)) {
			return false;
		}
		out[c].assign (r.begin (), r.end ());
	}
	return true;
}

/** The loudest stretch of `seconds` (1 s steps); the whole signal if shorter. */
void
excerpt (std::vector<std::vector<double> > const& x, double rate, double seconds, size_t& a, size_t& n)
{
	size_t const N = x[0].size ();
	a              = 0;
	n              = N;
	if (seconds <= 0 || (double)N <= seconds * rate) {
		return;
	}
	size_t const win  = (size_t)(seconds * rate);
	size_t const step = (size_t)rate;
	std::vector<double> e (N / step + 1, 0.0);
	for (size_t i = 0; i < N; ++i) {
		e[i / step] += x[0][i] * x[0][i] + x[1][i] * x[1][i];
	}
	size_t const wb = win / step;
	double       best = -1, cur = 0;
	for (size_t j = 0; j < e.size (); ++j) {
		cur += e[j];
		if (j >= wb) {
			cur -= e[j - wb];
		}
		if (j + 1 >= wb && cur > best && (j + 1 - wb) * step + win <= N) {
			best = cur;
			a    = (j + 1 - wb) * step;
		}
	}
	n = win;
}

std::vector<float>
interleave_planar (std::vector<std::vector<double> > const& x, size_t a, size_t n)
{
	/* [1, 2, n]: channel-major */
	std::vector<float> v (2 * n);
	for (size_t c = 0; c < 2; ++c) {
		for (size_t i = 0; i < n; ++i) {
			v[c * n + i] = (float)x[c][a + i];
		}
	}
	return v;
}

} // namespace

/* ****************************************************************************/

bool
Mastering::installed (MasteringModelInfo* info, std::string* error)
{
	MasteringModelInfo m;
	std::string        e;
	bool const         ok = read_info (m, e);
	if (info) {
		*info = m;
	}
	if (error) {
		*error = e;
	}
	return ok;
}

void
Mastering::release_sessions ()
{
	std::lock_guard<std::mutex> lm (session_lock);
	sessions.clear ();
}

double
Mastering::integrated_loudness (Planar const& x, double rate)
{
	return loudness_of (to_double (x), rate);
}

void
Mastering::lufs_normalize (Planar& x, double rate, double lufs)
{
	std::vector<std::vector<double> > d = to_double (x);
	lufs_normalize_d (d, rate, lufs);
	to_float (d, x);
}

std::vector<double>
Mastering::firwin2 (int numtaps, std::vector<double> const& freq, std::vector<double> const& gain)
{
	return firwin2_impl (numtaps, freq, gain);
}

void
Mastering::filtfilt_fir (std::vector<double> const& b, std::vector<double>& x)
{
	filtfilt_impl (b, x);
}

static void
normalize_d (MasteringModelInfo const& m, std::vector<std::vector<double> >& x,
             std::vector<std::string> const& stages = std::vector<std::string> { "eq", "imager", "loudness" })
{
	/* normalize_audio_per_effect: each effect on the signal padded with
	 * norm_fft zeros at both ends, skipped when it peaks below norm_min_db */
	size_t const N   = x[0].size ();
	size_t const pad = (size_t)m.norm_fft;
	for (std::string const& effect : stages) {
		std::vector<std::vector<double> > p (2, std::vector<double> (N + 2 * pad, 0.0));
		for (size_t c = 0; c < 2; ++c) {
			std::copy (x[c].begin (), x[c].end (), p[c].begin () + pad);
		}
		if (max_db (p) > m.norm_min_db) {
			std::string const e (effect);
			if (e == "eq") {
				for (auto& c : p) {
					eq_match (m, c, m.rate);
				}
			} else if (e == "imager") {
				imager_normalize (m, p, m.rate);
			} else {
				lufs_normalize_d (p, m.rate, m.norm_loudness);
			}
		}
		for (size_t c = 0; c < 2; ++c) {
			/* the original works in float32 between the stages */
			for (size_t i = 0; i < N; ++i) {
				x[c][i] = (double)(float)p[c][pad + i];
			}
		}
	}
}

void
Mastering::normalize_input (MasteringModelInfo const& m, Planar& stereo, std::vector<std::string> const& stages)
{
	std::vector<std::vector<double> > d = to_double (stereo);
	if (d.size () == 1) {
		d.push_back (d[0]);
	}
	if (stages.empty ()) {
		normalize_d (m, d);
	} else {
		normalize_d (m, d, stages);
	}
	to_float (d, stereo);
}

void
Mastering::apply_chain (MasteringModelInfo const& m, std::vector<double> const& norm, Planar& stereo)
{
	std::vector<std::vector<double> > d = to_double (stereo);
	chain_d (m, norm, d);
	to_float (d, stereo);
}

std::vector<MasteringSetting>
Mastering::settings (MasteringModelInfo const& m, std::vector<double> const& norm)
{
	std::vector<MasteringSetting> s;
	for (size_t i = 0; i < m.params.size () && i < norm.size (); ++i) {
		MasteringModelInfo::Param const& p = m.params[i];
		s.push_back (MasteringSetting{ p.fx, p.name, norm[i], p.lo + norm[i] * (p.hi - p.lo) });
	}
	return s;
}

bool
Mastering::run (Device device, Planar const& input, double rate, Planar const& reference, double ref_rate,
                MasteringOptions const& o, std::function<bool (double)> progress, MasteringResult& res, std::string& error)
{
	auto const t0 = std::chrono::steady_clock::now ();
	auto       step = [&] (double f) {
		if (progress && !progress (f)) {
			error = "cancelled";
			return false;
		}
		return true;
	};

	MasteringModelInfo m;
	if (!read_info (m, error)) {
		return false;
	}
	std::vector<std::vector<double> > x, ref;
	if (!prepare (input, rate, m.rate, x, error) || !prepare (reference, ref_rate, m.rate, ref, error)) {
		return false;
	}
	if (x[0].size () < (size_t)m.rate || ref[0].size () < (size_t)m.rate) {
		error = "the input and the reference must be at least 1 s long";
		return false;
	}
	res.input_lufs     = loudness_of (x, m.rate);
	res.reference_lufs = loudness_of (ref, m.rate);
	if (!step (0.05)) {
		return false;
	}

	/* 1. the reference's embedding */
	std::shared_ptr<Session> enc = session_for (m.encoder_path, device, error);
	if (!enc) {
		return false;
	}
	res.device   = enc->device ();
	res.fallback = enc->fallback_reason ();
	std::vector<float> emb;
	{
		size_t a, n;
		excerpt (ref, m.rate, o.reference_seconds, a, n);
		std::vector<float> const r = interleave_planar (ref, a, n);
		std::vector<int64_t>     shape;
		if (!enc->run ("reference", { 1, 2, (int64_t)n }, r.data (), "embedding", emb, shape, error)) {
			return false;
		}
	}
	if (!step (0.3)) {
		return false;
	}

	/* 2. the input, normalised as the model was trained */
	normalize_d (m, x);
	if (!step (0.5)) {
		return false;
	}

	/* 3. the settings */
	std::shared_ptr<Session> pred = session_for (m.predictor_path, device, error);
	if (!pred) {
		return false;
	}
	std::vector<double> norm;
	{
		size_t a, n;
		excerpt (x, m.rate, o.analysis_seconds, a, n);
		std::vector<float> const in = interleave_planar (x, a, n);
		std::vector<TensorOut>   out;
		if (!pred->run ({ Tensor ("audio", { 1, 2, (int64_t)n }, in.data ()), Tensor ("embedding", { 1, (int64_t)emb.size () }, emb.data ()) },
		                { "params" }, out, error)) {
			return false;
		}
		norm.assign (out[0].data.begin (), out[0].data.end ());
	}
	if (norm.size () != m.params.size ()) {
		error = "the predictor gave " + std::to_string (norm.size ()) + " parameters, the model description has " +
		        std::to_string (m.params.size ());
		return false;
	}
	res.settings = settings (m, norm);
	if (!step (0.75)) {
		return false;
	}

	/* 4. the chain, then the output level */
	chain_d (m, norm, x);
	switch (o.loudness) {
		case MasteringOptions::ModelDefault: lufs_normalize_d (x, m.rate, m.output_lufs); break;
		case MasteringOptions::MatchReference:
			if (std::isfinite (res.reference_lufs)) {
				lufs_normalize_d (x, m.rate, res.reference_lufs);
			}
			break;
		case MasteringOptions::Target: lufs_normalize_d (x, m.rate, o.target_lufs); break;
		case MasteringOptions::None: break;
	}
	res.output_lufs = loudness_of (x, m.rate);
	if (!step (0.9)) {
		return false;
	}

	/* back to the input's rate, length and channel count */
	size_t const N = input[0].size ();
	res.audio.assign (input.size (), std::vector<float> ());
	for (size_t c = 0; c < input.size (); ++c) {
		std::vector<float> f;
		if (input.size () == 1) {
			f.resize (x[0].size ());
			for (size_t i = 0; i < f.size (); ++i) {
				f[i] = (float)((x[0][i] + x[1][i]) * 0.5);
			}
		} else {
			f.assign (x[std::min<size_t> (c, 1)].begin (), x[std::min<size_t> (c, 1)].end ());
		}
		if (!resample (f, m.rate, res.audio[c], rate, (long)N, error)) {
			return false;
		}
	}
	res.seconds = std::chrono::duration<double> (std::chrono::steady_clock::now () - t0).count ();
	step (1.0);
	return true;
}
