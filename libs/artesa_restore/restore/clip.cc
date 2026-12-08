/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

/* De-clip: A-SPADE (Kitić, Bertin, Gribonval 2015; frame-wise as in
 * Záviška, Rajmic et al.). Each frame that contains clipped samples is
 * reconstructed as the sparsest signal (in a 2x redundant DFT frame) that
 * keeps the reliable samples and lies beyond the clip level where the
 * original was clipped. Reliable samples are never changed. Frames are
 * independent, so they run on all CPU cores. */

#include <atomic>
#include <cmath>
#include <mutex>
#include <thread>

#include "restore/dsp_util.h"
#include "restore/fft.h"

using namespace ArtesaRestore;
using namespace ArtesaRestore::Util;

namespace {

struct ClipJob {
	std::vector<float> const* x;
	std::vector<int8_t> const* mask; /* 0 reliable, 1 clipped high, -1 clipped low */
	float thp, thn;
};

struct Quality {
	int s, maxit;
	double eps;
};

void
aspade_frame (FFT const& fft, std::vector<float> const& y, std::vector<int8_t> const& mk,
              float thp, float thn, Quality const& q, std::vector<float>& xhat)
{
	size_t const N = y.size ();
	size_t const M = fft.size ();
	size_t const H = M / 2 + 1;
	double const sc = 1.0 / sqrt ((double)M);
	double const isc = sqrt ((double)M);

	std::vector<float> pad (M, 0.f), syn (M);
	std::vector<Complex> Ax (H), z (H), u (H, Complex (0, 0)), tmpc (H);
	std::vector<float> mags (H);

	auto analysis = [&] (std::vector<float> const& v, std::vector<Complex>& out) {
		std::fill (pad.begin (), pad.end (), 0.f);
		std::copy (v.begin (), v.end (), pad.begin ());
		fft.forward_real (pad.data (), out.data ());
		for (auto& c : out) {
			c *= (float)sc;
		}
	};
	auto wnorm = [&] (std::vector<Complex> const& v) {
		double s = std::norm (v[0]) + std::norm (v[H - 1]);
		for (size_t b = 1; b + 1 < H; ++b) {
			s += 2.0 * std::norm (v[b]);
		}
		return sqrt (s);
	};

	double ynorm = 0;
	for (float v : y) {
		ynorm += (double)v * v;
	}
	ynorm = sqrt (ynorm);
	double const eps = q.eps * std::max (ynorm, 1e-6);

	xhat = y;
	int k = q.s;
	std::vector<float> sorted (H);
	analysis (xhat, Ax);
	for (int it = 1; it <= q.maxit; ++it) {
		for (size_t b = 0; b < H; ++b) {
			tmpc[b] = Ax[b] + u[b];
			mags[b] = std::abs (tmpc[b]);
		}
		/* hard thresholding: keep the k largest coefficients */
		size_t keep = std::min<size_t> ((size_t)k, H);
		std::copy (mags.begin (), mags.end (), sorted.begin ());
		std::nth_element (sorted.begin (), sorted.begin () + (H - keep), sorted.end ());
		float const thr = sorted[H - keep];
		for (size_t b = 0; b < H; ++b) {
			z[b] = mags[b] >= thr ? tmpc[b] : Complex (0, 0);
		}
		/* synthesis of (z - u), then projection onto the consistent set */
		for (size_t b = 0; b < H; ++b) {
			tmpc[b] = z[b] - u[b];
		}
		fft.inverse_real (tmpc.data (), syn.data ());
		for (size_t i = 0; i < N; ++i) {
			float v = (float)(syn[i] * isc);
			if (mk[i] == 0) {
				v = y[i];
			} else if (mk[i] > 0) {
				v = std::max (v, thp);
			} else {
				v = std::min (v, thn);
			}
			xhat[i] = v;
		}
		/* residual and dual update */
		analysis (xhat, Ax);
		for (size_t b = 0; b < H; ++b) {
			tmpc[b] = Ax[b] - z[b];
		}
		if (wnorm (tmpc) <= eps) {
			break;
		}
		for (size_t b = 0; b < H; ++b) {
			u[b] += tmpc[b];
		}
		k += q.s;
	}
}

} // namespace

bool
ArtesaRestore::declip (Planar& a, double rate, ClipParams const& p, Progress const& prog, std::string& report)
{
	if (a.empty () || a[0].empty ()) {
		return true;
	}
	Quality q;
	switch (p.quality) {
		case 0:  q = Quality{ 16, 60, 0.03 }; break;
		case 2:  q = Quality{ 4, 300, 0.02 }; break;
		default: q = Quality{ 8, 150, 0.03 }; break;
	}

	size_t const N   = scaled_pow2 (rate, 2048);
	size_t const hop = N / 4;
	std::vector<float> const g = hann (N);

	size_t total_clipped = 0, total = 0;
	double new_peak = 0, old_peak = 0;

	/* masks and the list of frames to process, per channel */
	struct Work { size_t ch; long start; };
	std::vector<Work> work;
	std::vector<std::vector<int8_t> > masks (a.size ());
	std::vector<float> thp (a.size ()), thn (a.size ());

	for (size_t c = 0; c < a.size (); ++c) {
		auto const& x = a[c];
		size_t const L = x.size ();
		total += L;
		float mx = 0, mn = 0;
		for (float v : x) {
			mx = std::max (mx, v);
			mn = std::min (mn, v);
		}
		old_peak = std::max (old_peak, (double)std::max (mx, -mn));
		float hp, lp;
		if (p.threshold_db > 0) {
			float pk = std::max (mx, -mn);
			hp = (float)(pk * db2lin (-p.threshold_db));
			lp = -hp;
		} else {
			hp = mx * (1.f - 1e-4f);
			lp = mn * (1.f - 1e-4f);
		}
		thp[c] = hp;
		thn[c] = lp;
		auto& mk = masks[c];
		mk.assign (L, 0);
		for (size_t i = 0; i < L; ++i) {
			if (hp > 0 && x[i] >= hp) mk[i] = 1;
			else if (lp < 0 && x[i] <= lp) mk[i] = -1;
		}
		if (p.threshold_db <= 0) {
			/* auto: only runs of 2+ samples at the rail are clipping */
			for (size_t i = 0; i < L; ++i) {
				if (mk[i] && !((i > 0 && mk[i - 1] == mk[i]) || (i + 1 < L && mk[i + 1] == mk[i]))) {
					mk[i] = 0;
				}
			}
		}
		size_t cnt = 0;
		for (int8_t v : mk) {
			cnt += v != 0;
		}
		if (cnt < 4) {
			std::fill (mk.begin (), mk.end (), 0);
			continue;
		}
		total_clipped += cnt;
		/* frames start at -(N - hop) so every sample is covered by N/hop frames */
		for (long st = -(long)(N - hop); st < (long)L; st += (long)hop) {
			bool any = false;
			for (long i = std::max (0L, st); i < std::min ((long)L, st + (long)N); ++i) {
				if (mk[i]) { any = true; break; }
			}
			if (any) {
				work.push_back (Work{ c, st });
			}
		}
	}

	if (total_clipped == 0) {
		report = "De-clip: no clipping found (nothing changed)";
		return true;
	}

	std::vector<std::vector<double> > acc (a.size ()), wsum (a.size ());
	for (size_t c = 0; c < a.size (); ++c) {
		if (std::any_of (masks[c].begin (), masks[c].end (), [] (int8_t v) { return v != 0; })) {
			acc[c].assign (a[c].size (), 0.0);
			wsum[c].assign (a[c].size (), 0.0);
		}
	}

	std::atomic<size_t> next (0), done (0);
	std::atomic<bool> cancel (false);
	std::mutex lock;
	unsigned const nthreads = std::max (1u, std::min (16u, std::thread::hardware_concurrency ()));

	auto worker = [&] () {
		FFT fft (2 * N);
		std::vector<float> y (N), xhat;
		std::vector<int8_t> mk (N);
		size_t i;
		while (!cancel && (i = next++) < work.size ()) {
			Work const& w = work[i];
			auto const& x = a[w.ch];
			auto const& m = masks[w.ch];
			long const L = (long)x.size ();
			for (size_t j = 0; j < N; ++j) {
				long n = w.start + (long)j;
				bool in = n >= 0 && n < L;
				y[j]  = in ? x[n] : 0.f;
				mk[j] = in ? m[n] : 0;
			}
			aspade_frame (fft, y, mk, thp[w.ch], thn[w.ch], q, xhat);
			{
				std::lock_guard<std::mutex> lg (lock);
				for (size_t j = 0; j < N; ++j) {
					long n = w.start + (long)j;
					if (n >= 0 && n < L) {
						acc[w.ch][n]  += g[j] * xhat[j];
						wsum[w.ch][n] += g[j];
					}
				}
			}
			++done;
		}
	};

	std::vector<std::thread> threads;
	for (unsigned t = 0; t < nthreads; ++t) {
		threads.emplace_back (worker);
	}
	while (done < work.size () && !cancel) {
		std::this_thread::sleep_for (std::chrono::milliseconds (50));
		if (prog && !prog ((double)done / (double)work.size ())) {
			cancel = true;
		}
	}
	for (auto& t : threads) {
		t.join ();
	}
	if (cancel) {
		return false;
	}

	for (size_t c = 0; c < a.size (); ++c) {
		if (acc[c].empty ()) {
			continue;
		}
		auto& x = a[c];
		for (size_t i = 0; i < x.size (); ++i) {
			if (masks[c][i] && wsum[c][i] > 1e-6) {
				x[i] = (float)(acc[c][i] / wsum[c][i]);
			}
			new_peak = std::max (new_peak, (double)fabsf (x[i]));
		}
	}

	report = "De-clip: " + fmt (100.0 * (double)total_clipped / (double)std::max<size_t> (1, total), 2)
	         + " % of samples rebuilt, peak " + fmt (lin2db (old_peak), 1) + " → " + fmt (lin2db (new_peak), 1) + " dBFS";
	return true;
}
