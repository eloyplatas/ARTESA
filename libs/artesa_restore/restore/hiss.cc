/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

/* De-hiss / broadband noise reduction: STFT + optimally-modified log-spectral
 * amplitude estimator (OM-LSA, Cohen & Berdugo 2001), decision-directed a
 * priori SNR (Ephraim & Malah) and a hard floor at -reduction dB.
 *
 * Noise estimate, one of:
 *  - automatic profile: per bin, a low percentile of the power over the whole
 *    material, bias-corrected (stationary hiss under music);
 *  - learned profile: mean power of a stretch of noise alone (selection);
 *  - adaptive: the same automatic profile, measured over 6 s windows and
 *    interpolated, for noise that changes over time. */

#include <cmath>

#include "restore/dsp_util.h"
#include "restore/fft.h"

using namespace ArtesaRestore;
using namespace ArtesaRestore::Util;

size_t
ArtesaRestore::hiss_fft_size (double rate)
{
	return scaled_pow2 (rate, 2048);
}

namespace {

/** Exponential integral E1(x), x > 0 (Abramowitz & Stegun). */
double
expint1 (double x)
{
	if (x <= 0) {
		return 30.0;
	}
	if (x < 1.0) {
		double sum = -0.5772156649015329 - log (x);
		double term = 1.0;
		for (int k = 1; k <= 12; ++k) {
			term *= -x / k;
			sum -= term / k;
		}
		return sum;
	}
	double const num = x * x + 2.334733 * x + 0.250621;
	double const den = x * x + 3.330657 * x + 1.681534;
	return exp (-x) / x * num / den;
}

/** STFT frame iterator helper. */
struct Stft {
	size_t n, hop;
	std::vector<float> win;
	FFT fft;
	Stft (size_t nn) : n (nn), hop (nn / 4), win (hann (nn)), fft (nn) {}

	long first () const { return -(long)(n - hop); }

	void frame (std::vector<float> const& x, long st, std::vector<float>& buf, std::vector<Complex>& spec) const {
		long const L = (long)x.size ();
		for (size_t i = 0; i < n; ++i) {
			long j = st + (long)i;
			buf[i] = (j >= 0 && j < L) ? x[j] * win[i] : 0.f;
		}
		fft.forward_real (buf.data (), spec.data ());
	}
};

/** Hiss is smooth across frequency; a steady tone (drone, pad, organ) is
 * not. Cap each bin at 1.5x the median of its +-8 neighbours so steady
 * musical tones are not mistaken for noise. */
template <typename T>
void
cap_peaks (std::vector<T>& v)
{
	std::vector<T> src = v, win;
	long const H = (long)v.size ();
	for (long b = 0; b < H; ++b) {
		win.clear ();
		for (long j = std::max (0L, b - 8); j <= std::min (H - 1, b + 8); ++j) {
			win.push_back (src[j]);
		}
		std::nth_element (win.begin (), win.begin () + win.size () / 2, win.end ());
		v[b] = std::min (src[b], (T)(1.5 * win[win.size () / 2]));
	}
}

std::vector<float>
auto_profile (std::vector<float> const& x, Stft const& st, long from = 0, long to = -1)
{
	size_t const H = st.n / 2 + 1;
	long const L = to < 0 ? (long)x.size () : std::min ((long)x.size (), to);
	long const F = from > 0 ? from : st.first ();
	long nfr = 0;
	for (long s = F; s < L; s += (long)st.hop) {
		++nfr;
	}
	long const maxfr = 3000;
	long const stride = std::max (1L, nfr / maxfr);
	std::vector<std::vector<float> > cols (H);
	std::vector<float> buf (st.n);
	std::vector<Complex> spec (H);
	long idx = 0;
	for (long s = F; s < L; s += (long)st.hop, ++idx) {
		if (idx % stride) {
			continue;
		}
		st.frame (x, s, buf, spec);
		double e = 0;
		for (size_t b = 0; b < H; ++b) {
			e += std::norm (spec[b]);
		}
		if (e < 1e-14) {
			continue; /* digital silence would pull the floor to zero */
		}
		for (size_t b = 0; b < H; ++b) {
			cols[b].push_back (std::norm (spec[b]));
		}
	}
	std::vector<float> psd (H, 0.f);
	if (cols[0].empty ()) {
		return psd;
	}
	/* 10th percentile of an exponential variable is 0.105 x its mean */
	double const corr = 1.0 / -log (0.9);
	for (size_t b = 0; b < H; ++b) {
		auto& v = cols[b];
		size_t k = v.size () / 10;
		std::nth_element (v.begin (), v.begin () + k, v.end ());
		psd[b] = (float)(v[k] * corr);
	}
	cap_peaks (psd);
	return psd;
}

} // namespace

NoiseProfile
ArtesaRestore::learn_noise_profile (Planar const& a, double rate)
{
	NoiseProfile np;
	if (a.empty () || a[0].empty ()) {
		return np;
	}
	Stft st (hiss_fft_size (rate));
	size_t const H = st.n / 2 + 1;
	std::vector<double> acc (H, 0.0);
	std::vector<float> buf (st.n);
	std::vector<Complex> spec (H);
	size_t frames = 0;
	for (auto const& x : a) {
		long const L = (long)x.size ();
		/* whole frames inside the selection only */
		for (long s = 0; s + (long)st.n <= L; s += (long)st.hop) {
			st.frame (x, s, buf, spec);
			for (size_t b = 0; b < H; ++b) {
				acc[b] += std::norm (spec[b]);
			}
			++frames;
		}
	}
	if (frames == 0) {
		return np;
	}
	np.rate = rate;
	np.fft_size = st.n;
	np.seconds = (double)a[0].size () / rate;
	np.psd.resize (H);
	for (size_t b = 0; b < H; ++b) {
		np.psd[b] = (float)(acc[b] / (double)frames);
	}
	return np;
}

bool
ArtesaRestore::dehiss (Planar& a, double rate, HissParams const& p, Progress const& prog, std::string& report)
{
	if (a.empty () || a[0].empty ()) {
		return true;
	}
	Stft st (hiss_fft_size (rate));
	size_t const n = st.n;
	size_t const H = n / 2 + 1;

	HissParams::Noise mode = p.noise;
	if (mode == HissParams::Learned && !(p.profile.valid () && p.profile.fft_size == n && fabs (p.profile.rate - rate) < 1)) {
		mode = HissParams::AutoProfile;
	}

	double const Gmin  = db2lin (-std::max (0.0, p.reduction_db));
	double const nscl  = pow (10.0, p.sensitivity_db / 10.0);
	double const sm    = std::max (0.0, std::min (1.0, p.smoothing));
	double const add   = 0.92 + 0.06 * sm;          /* decision-directed weight */
	int    const fsm   = sm > 0.75 ? 1 : 0;         /* gain smoothing across bins */
	double const ximin = pow (10.0, -25.0 / 10.0);
	double const q     = 0.2;                       /* a priori speech/music absence */

	double sum_att = 0;
	size_t cnt_att = 0;

	for (size_t c = 0; c < a.size (); ++c) {
		auto& x = a[c];
		long const L = (long)x.size ();

		std::vector<float> noise (H, 0.f);
		/* adaptive: profiles of 6 s windows every 3 s */
		std::vector<std::vector<float> > seg_psd;
		std::vector<double> seg_c;
		if (mode == HissParams::Learned) {
			noise = p.profile.psd;
		} else if (mode == HissParams::AutoProfile) {
			noise = auto_profile (x, st);
		} else {
			long const W = (long)(6.0 * rate), hop = (long)(3.0 * rate);
			for (long a0 = 0;; a0 += hop) {
				long const a1 = std::min (L, a0 + W);
				seg_psd.push_back (auto_profile (x, st, a0, a1));
				seg_c.push_back (0.5 * (double)(a0 + a1));
				if (a1 >= L) {
					break;
				}
			}
			for (auto& sp : seg_psd) {
				for (auto& v : sp) {
					v = (float)(v * nscl);
				}
			}
		}
		for (auto& v : noise) {
			v = (float)(v * nscl);
		}


		std::vector<double> Gprev (H, 1.0), gprev (H, 1.0);
		std::vector<double> out (x.size (), 0.0), wsum (x.size (), 0.0);
		std::vector<float> buf (n), ob (n);
		std::vector<Complex> spec (H);
		std::vector<double> G (H), Gs (H), nbv (H);

		long nfr = 0;
		for (long s = st.first (); s < L; s += (long)st.hop) {
			++nfr;
		}
		long fi = 0;
		for (long s = st.first (); s < L; s += (long)st.hop, ++fi) {
			st.frame (x, s, buf, spec);
			if (mode == HissParams::Adaptive) {
				double const t = (double)s + 0.5 * (double)n;
				size_t j = 0;
				while (j + 1 < seg_c.size () && seg_c[j + 1] < t) {
					++j;
				}
				size_t const k = std::min (j + 1, seg_c.size () - 1);
				double fr = 0;
				if (k != j && seg_c[k] > seg_c[j]) {
					fr = std::max (0.0, std::min (1.0, (t - seg_c[j]) / (seg_c[k] - seg_c[j])));
				}
				for (size_t b = 0; b < H; ++b) {
					nbv[b] = seg_psd[j][b] * (1 - fr) + seg_psd[k][b] * fr;
				}
			}
			for (size_t b = 0; b < H; ++b) {
				double P = std::norm (spec[b]);
				double nb = mode == HissParams::Adaptive ? nbv[b] : (double)noise[b];
				nb = std::max (nb, 1e-20);
				double gam = std::min (P / nb, 1e4);
				double xi  = add * Gprev[b] * Gprev[b] * gprev[b] + (1 - add) * std::max (gam - 1.0, 0.0);
				xi = std::max (xi, ximin);
				double v = gam * xi / (1 + xi);
				double GH1 = std::min (1.0, xi / (1 + xi) * exp (0.5 * expint1 (std::max (v, 1e-8))));
				double pp = 1.0 / (1.0 + q / (1 - q) * (1 + xi) * exp (-v));
				double g = pow (GH1, pp) * pow (Gmin, 1 - pp);
				G[b] = std::max (g, Gmin);
				gprev[b] = gam;
				Gprev[b] = GH1;
			}
			/* smoothing across neighbouring bins */
			for (size_t b = 0; b < H; ++b) {
				if (fsm == 0) {
					Gs[b] = G[b];
					continue;
				}
				double acc = 0, w = 0;
				for (int d = -fsm; d <= fsm; ++d) {
					long j = (long)b + d;
					if (j < 0 || j >= (long)H) continue;
					double ww = 1.0 / (1 + abs (d));
					acc += ww * G[j];
					w += ww;
				}
				Gs[b] = acc / w;
			}
			for (size_t b = 3; b < H; b += 4) {
				sum_att += lin2db (Gs[b]);
				++cnt_att;
			}
			for (size_t b = 0; b < H; ++b) {
				spec[b] *= (float)Gs[b];
			}
			st.fft.inverse_real (spec.data (), ob.data ());
			for (size_t i = 0; i < n; ++i) {
				long j = s + (long)i;
				if (j >= 0 && j < L) {
					out[j]  += ob[i] * st.win[i];
					wsum[j] += st.win[i] * st.win[i];
				}
			}
			if (prog && (fi % 256) == 0 && !prog (((double)c + (double)fi / (double)nfr) / (double)a.size ())) {
				return false;
			}
		}
		for (long i = 0; i < L; ++i) {
			if (wsum[i] > 1e-3) {
				x[i] = (float)(out[i] / wsum[i]);
			}
		}
	}

	static char const* names[] = { "automatic profile", "learned profile", "adaptive" };
	report = std::string ("De-hiss: ") + names[(int)mode] + ", up to −" + fmt (p.reduction_db, 0) + " dB";
	if (cnt_att) {
		report += " (mean " + fmt (sum_att / (double)cnt_att, 1) + " dB)";
	}
	return true;
}
