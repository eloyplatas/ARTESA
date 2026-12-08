/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

/* De-hum: find the mains fundamental (50/60 Hz, or a custom one) by harmonic
 * summation on a long-term spectrum, optionally follow its slow drift, and
 * subtract narrow zero-phase band-passes at the harmonics that are actually
 * there. Only those few Hz are touched; the rest of the spectrum is left
 * bit-for-bit (apart from float rounding). */

#include <algorithm>
#include <cmath>

#include "restore/dsp_util.h"
#include "restore/fft.h"

using namespace ArtesaRestore;
using namespace ArtesaRestore::Util;

namespace {

struct Spectrum {
	std::vector<double> db; ///< power in dB per bin
	double binhz = 1;

	double at (double hz) const {
		double b = hz / binhz;
		if (b < 1 || b >= (double)db.size () - 2) {
			return -200;
		}
		size_t i = (size_t)b;
		double f = b - (double)i;
		return db[i] * (1 - f) + db[i + 1] * f;
	}

	/** Median level around hz, excluding the peak itself. */
	double floor_at (double hz) const {
		std::vector<double> v;
		int lo = (int)((hz - 8.0) / binhz), hi = (int)((hz + 8.0) / binhz);
		int xlo = (int)((hz - 2.0) / binhz), xhi = (int)((hz + 2.0) / binhz);
		for (int i = std::max (1, lo); i <= hi && i < (int)db.size (); ++i) {
			if (i >= xlo && i <= xhi) {
				continue;
			}
			v.push_back (db[i]);
		}
		return v.empty () ? -200 : median (v);
	}
};

/** Welch power spectrum of x (Hann, 50 % overlap, at most `max_segs` segments). */
Spectrum
welch (std::vector<float> const& x, size_t from, size_t len, size_t n, double rate, size_t max_segs)
{
	Spectrum s;
	s.binhz = rate / (double)n;
	std::vector<double> acc (n / 2 + 1, 0.0);
	FFT fft (n);
	std::vector<float> w = hann (n), buf (n);
	std::vector<Complex> out (n / 2 + 1);

	size_t segs = len >= n ? 1 + (len - n) / (n / 2) : 1;
	size_t step = n / 2;
	if (segs > max_segs) {
		step = (len - n) / (max_segs - 1);
		segs = max_segs;
	}
	size_t used = 0;
	for (size_t k = 0; k < segs; ++k) {
		size_t st = from + k * step;
		for (size_t i = 0; i < n; ++i) {
			size_t j = st + i;
			buf[i] = (j < from + len && j < x.size ()) ? x[j] * w[i] : 0.f;
		}
		fft.forward_real (buf.data (), out.data ());
		for (size_t b = 0; b <= n / 2; ++b) {
			acc[b] += std::norm (out[b]);
		}
		++used;
	}
	s.db.resize (acc.size ());
	for (size_t b = 0; b < acc.size (); ++b) {
		s.db[b] = 10.0 * log10 (acc[b] / std::max<size_t> (1, used) + 1e-30);
	}
	return s;
}

bool
wanted_harmonic (int k, HumParams const& p)
{
	return k <= p.harmonics && (!p.odd_only || (k % 2) == 1);
}

/** Sum of prominences (dB above local floor, capped) of the wanted harmonics. */
double
score (Spectrum const& s, double f0, HumParams const& p, double nyq, std::vector<double> const* floors)
{
	double sum = 0;
	for (int k = 1; k <= p.harmonics; ++k) {
		if (!wanted_harmonic (k, p)) {
			continue;
		}
		double hz = f0 * k;
		if (hz > nyq * 0.9 || hz > 4000) {
			break;
		}
		double fl = floors ? (*floors)[k] : s.floor_at (hz);
		double pr = s.at (hz) - fl;
		sum += std::max (0.0, std::min (30.0, pr));
	}
	return sum;
}

/** Frequency of the hum over time by complex demodulation: each harmonic is
 * shifted to 0 Hz with the coarse f0, low-passed (100 ms blocks) and its
 * phase rotation between blocks, averaged over ~2 s (music near a harmonic
 * rotates at other rates and averages out), gives the offset from the
 * coarse f0. Returns f0 per block; `centers` gets the block centres. */
std::vector<double>
demod_track (std::vector<float> const& m, double rate, double f0c, std::vector<int> const& harm,
             std::vector<double>& centers)
{
	/* 0.4123 s blocks: a +-1.2 Hz band, and not a simple fraction of a
	 * beat, so rhythm does not leak into the estimate */
	size_t const B = std::max<size_t> (64, (size_t)(0.4123 * rate));
	size_t const nb = m.size () / B;
	centers.clear ();
	std::vector<double> out;
	if (nb < 4) {
		return out;
	}
	std::vector<std::vector<std::complex<double> > > R;
	std::vector<int> used;
	for (int k : harm) {
		if (k > 9) {
			continue;
		}
		double const w = 2.0 * M_PI * f0c * k / rate;
		std::complex<double> rot (cos (-w), sin (-w)), ph (1, 0);
		std::vector<std::complex<double> > z (nb);
		for (size_t j = 0; j < nb; ++j) {
			std::complex<double> acc (0, 0);
			for (size_t i = 0; i < B; ++i) {
				acc += (double)m[j * B + i] * ph;
				ph *= rot;
			}
			ph /= std::abs (ph); /* keep the oscillator on the unit circle */
			z[j] = acc;
		}
		/* hum is steady: blocks much louder than usual at this harmonic
		 * are music passing by, and are left out */
		std::vector<double> mag (nb);
		for (size_t j = 0; j < nb; ++j) {
			mag[j] = std::abs (z[j]);
		}
		double const lim = 1.6 * median (mag);
		std::vector<std::complex<double> > r (nb, 0.0);
		for (size_t j = 1; j < nb; ++j) {
			if (mag[j] < lim && mag[j - 1] < lim) {
				r[j] = z[j] * std::conj (z[j - 1]);
			}
		}
		R.push_back (r);
		used.push_back (k);
	}
	if (used.empty ()) {
		return out;
	}
	int const W = 4;
	double const Tb = (double)B / rate;
	std::vector<std::pair<double, double> > est;
	for (size_t j = 1; j < nb; ++j) {
		est.clear ();
		for (size_t h = 0; h < used.size (); ++h) {
			std::complex<double> acc (0, 0);
			for (long d = -W; d <= W; ++d) {
				long jj = (long)j + d;
				if (jj >= 1 && jj < (long)nb) {
					acc += R[h][jj];
				}
			}
			if (std::abs (acc) <= 0) {
				continue;
			}
			double const df = std::arg (acc) / (2.0 * M_PI * Tb) / used[h];
			est.push_back (std::make_pair (df, sqrt (std::abs (acc)) * used[h]));
		}
		/* weighted median across harmonics */
		double d = 0;
		if (!est.empty ()) {
			std::sort (est.begin (), est.end ());
			double tot = 0, acc = 0;
			for (auto const& e : est) tot += e.second;
			for (auto const& e : est) {
				acc += e.second;
				if (acc >= tot / 2) { d = e.first; break; }
			}
		}
		out.push_back (f0c + d);
		centers.push_back ((double)(j * B));
	}
	return out;
}

} // namespace

bool
ArtesaRestore::dehum (Planar& a, double rate, HumParams const& p, Progress const& prog, std::string& report)
{
	if (a.empty () || a[0].empty ()) {
		return true;
	}
	size_t const len = a[0].size ();
	double const nyq = rate / 2;
	std::vector<float> m = mono (a);

	/* ---- global detection on a long-term spectrum (~0.37 Hz resolution) */
	size_t n = FFT_pow2_near (rate * 2.7);
	while (n > 4096 && n > len) {
		n >>= 1;
	}
	Spectrum s = welch (m, 0, len, n, rate, 48);
	if (prog && !prog (0.15)) {
		return false;
	}

	/* mains frequency stays well within +-0.5 Hz of nominal */
	double lo = 49.5, hi = 60.5;
	switch (p.base) {
		case HumParams::Hz50:   lo = 49.5;  hi = 50.5; break;
		case HumParams::Hz60:   lo = 59.5;  hi = 60.5; break;
		case HumParams::Custom: lo = p.custom_hz * 0.98; hi = p.custom_hz * 1.02; break;
		default: break;
	}
	double best = 0, bestf = p.base == HumParams::Hz60 ? 60.0 : (p.base == HumParams::Custom ? p.custom_hz : 50.0);
	for (double f = lo; f <= hi; f += 0.005) {
		if (p.base == HumParams::Auto && f > 50.5 && f < 59.5) {
			f = 59.5;
		}
		double sc = score (s, f, p, nyq, 0);
		if (sc > best) {
			best = sc;
			bestf = f;
		}
	}
	double f0 = bestf;

	/* Segment spectra (~1.4 s): hum is stationary, music is not. A harmonic
	 * counts only if it stands out in most segments (median prominence). */
	size_t sn = FFT_pow2_near (rate * 1.4);
	while (sn > 4096 && sn > len) {
		sn >>= 1;
	}
	size_t const hop = sn / 2;
	size_t nseg = len > sn ? 1 + (len - sn) / hop : 1;
	size_t const seg_stride = std::max<size_t> (1, nseg / 240);
	std::vector<Spectrum> segs;
	std::vector<double> seg_center;
	for (size_t k = 0; k < nseg; k += seg_stride) {
		segs.push_back (welch (m, k * hop, sn, sn, rate, 1));
		seg_center.push_back ((double)(k * hop + sn / 2));
		if (prog && (segs.size () % 16) == 0 && !prog (0.15 + 0.25 * (double)k / (double)nseg)) {
			return false;
		}
	}

	std::vector<int> harm;
	double fund_prom = 0;
	std::vector<double> floors (p.harmonics + 1, -200);
	for (int k = 1; k <= p.harmonics; ++k) {
		double hz = f0 * k;
		if (hz > nyq * 0.9 || hz > 6000) {
			break;
		}
		if (!wanted_harmonic (k, p)) {
			continue;
		}
		std::vector<double> pr;
		for (auto const& ss : segs) {
			/* allow for drift: best level within +-0.2 Hz per harmonic order */
			double best_lv = -300;
			double span = std::min (0.6, 0.2 * k);
			for (double d = -span; d <= span + 1e-9; d += span / 4) {
				best_lv = std::max (best_lv, ss.at (hz + d));
			}
			pr.push_back (best_lv - ss.floor_at (hz));
		}
		floors[k] = s.floor_at (hz);
		double med = median (pr);
		/* with 50/60 Hz or a frequency chosen by the user, hum is known to
		 * be there: accept weaker (masked) harmonics */
		double const need = p.base == HumParams::Auto ? 6.0 : 3.0;
		if (!p.present_only || med > need) {
			harm.push_back (k);
			if (k == 1) {
				fund_prom = med;
			}
		}
	}
	if (p.present_only && p.base != HumParams::Custom) {
		/* real mains hum always shows in the low harmonics */
		int low = 0;
		for (int k : harm) {
			low += k <= 7;
		}
		if (low < 2 && fund_prom < 10.0) {
			harm.clear ();
		}
	}
	if (harm.empty ()) {
		report = "De-hum: no mains hum found (nothing changed)";
		return true;
	}

	/* ---- precise frequency and drift by complex demodulation */
	std::vector<double> track_t, track_f;
	{
		std::vector<double> ft = demod_track (m, rate, f0, harm, track_t);
		if (!ft.empty ()) {
			for (auto& v : ft) {
				v = std::max (f0 - 0.2, std::min (f0 + 0.2, v));
			}
			/* running median over ~3 s: the grid drifts slowly */
			std::vector<double> sm (ft.size ()), w;
			for (size_t i = 0; i < ft.size (); ++i) {
				w.clear ();
				for (long d = -15; d <= 15; ++d) {
					long j = (long)i + d;
					if (j >= 0 && j < (long)ft.size ()) w.push_back (ft[j]);
				}
				sm[i] = median (w);
			}
			ft.swap (sm);
			f0 = median (ft);
			if (p.adaptive) {
				track_f = ft;
			} else {
				track_t.clear ();
			}
		} else {
			track_t.clear ();
		}
	}
	double fmin = f0, fmax = f0;
	for (double f : track_f) {
		fmin = std::min (fmin, f);
		fmax = std::max (fmax, f);
	}
	auto f0_at = [&] (size_t i) -> double {
		if (track_t.size () < 2) {
			return f0;
		}
		double t = (double)i;
		if (t <= track_t.front ()) return track_f.front ();
		if (t >= track_t.back ()) return track_f.back ();
		size_t j = (size_t)(std::upper_bound (track_t.begin (), track_t.end (), t) - track_t.begin ());
		j = std::min (std::max<size_t> (j, 1), track_t.size () - 1) - 1;
		double fr = (t - track_t[j]) / (track_t[j + 1] - track_t[j]);
		return track_f[j] * (1 - fr) + track_f[j + 1] * fr;
	};

	double const g = 1.0 - db2lin (-std::max (0.0, p.depth_db));

	if (p.subtract) {
		/* ---- removal by subtraction of the estimated steady hum */
		std::vector<double> phi (len);
		double acc = 0;
		for (size_t i = 0; i < len; ++i) {
			phi[i] = acc;
			acc += 2.0 * M_PI * f0_at (i) / rate;
			if (acc > 2.0 * M_PI * 1e6) {
				/* stay accurate in double: phase is only used mod 2pi*k */
				acc = fmod (acc, 2.0 * M_PI);
			}
		}
		size_t const B = std::max<size_t> (64, (size_t)(0.1 * rate));
		size_t const nb = std::max<size_t> (1, len / B);
		int const W = 5;
		size_t work = 0, total = a.size () * harm.size ();
		for (size_t c = 0; c < a.size (); ++c) {
			auto& x = a[c];
			std::vector<double> hum (len, 0.0);
			for (int k : harm) {
				std::vector<std::complex<double> > z (nb);
				std::vector<double> mag (nb);
				for (size_t j = 0; j < nb; ++j) {
					size_t s0 = j * B, s1 = (j + 1 == nb) ? len : s0 + B;
					std::complex<double> zz (0, 0);
					for (size_t i = s0; i < s1; ++i) {
						double ph = k * phi[i];
						zz += (double)x[i] * std::complex<double> (cos (ph), -sin (ph));
					}
					z[j] = zz * (2.0 / (double)(s1 - s0));
					mag[j] = std::abs (z[j]);
				}
				double const lim = 1.6 * median (mag);
				std::vector<std::complex<double> > A (nb);
				for (size_t j = 0; j < nb; ++j) {
					std::complex<double> sum (0, 0);
					int cnt = 0;
					for (long d = -W; d <= W; ++d) {
						long jj = (long)j + d;
						if (jj >= 0 && jj < (long)nb && mag[jj] < lim) {
							sum += z[jj];
							++cnt;
						}
					}
					A[j] = cnt ? sum / (double)cnt : std::complex<double> (0, 0);
				}
				for (size_t i = 0; i < len; ++i) {
					double pos = (double)i / (double)B - 0.5;
					long j0 = (long)floor (pos);
					double fr = pos - (double)j0;
					long ja = std::max (0L, std::min ((long)nb - 1, j0));
					long jb = std::max (0L, std::min ((long)nb - 1, j0 + 1));
					std::complex<double> amp = A[ja] * (1 - fr) + A[jb] * fr;
					double ph = k * phi[i];
					hum[i] += amp.real () * cos (ph) - amp.imag () * sin (ph);
				}
				++work;
				if (prog && !prog (0.4 + 0.6 * (double)work / (double)total)) {
					return false;
				}
			}
			for (size_t i = 0; i < len; ++i) {
				x[i] = (float)(x[i] - g * hum[i]);
			}
		}
	} else {
		/* ---- removal: x - g * sum(zero-phase band-pass at k*f0(t)) */
		size_t const upd = 64;
		size_t const nupd = (len + upd - 1) / upd;
		std::vector<double> f0blk (nupd);
		for (size_t b = 0; b < nupd; ++b) {
			f0blk[b] = f0_at (b * upd + upd / 2);
		}

		size_t work = 0, total = a.size () * harm.size ();
		for (size_t c = 0; c < a.size (); ++c) {
			auto& x = a[c];
			std::vector<double> d (len, 0.0), tmp (len);
			for (int k : harm) {
				Biquad bp;
				/* forward */
				for (size_t i = 0; i < len; ++i) {
					if (i % upd == 0) {
						double fk = f0blk[i / upd] * k;
						Biquad nb;
						nb.bandpass (rate, fk, fk / std::max (0.1, p.width_hz));
						bp.b0 = nb.b0; bp.b1 = nb.b1; bp.b2 = nb.b2; bp.a1 = nb.a1; bp.a2 = nb.a2;
					}
					tmp[i] = bp.run (x[i]);
				}
				/* backward */
				bp.reset ();
				for (size_t i = len; i-- > 0;) {
					if (i % upd == upd - 1 || i == len - 1) {
						double fk = f0blk[i / upd] * k;
						Biquad nb;
						nb.bandpass (rate, fk, fk / std::max (0.1, p.width_hz));
						bp.b0 = nb.b0; bp.b1 = nb.b1; bp.b2 = nb.b2; bp.a1 = nb.a1; bp.a2 = nb.a2;
					}
					d[i] += bp.run (tmp[i]);
				}
				++work;
				if (prog && !prog (0.4 + 0.6 * (double)work / (double)total)) {
					return false;
				}
			}
			for (size_t i = 0; i < len; ++i) {
				x[i] = (float)(x[i] - g * d[i]);
			}
		}
	}

	std::string hs;
	for (size_t i = 0; i < harm.size () && i < 8; ++i) {
		hs += (i ? "," : "") + std::to_string (harm[i]);
	}
	if (harm.size () > 8) {
		hs += ",…";
	}
	report = "De-hum: " + fmt (f0, 2) + " Hz";
	if (fmax - fmin > 0.005) {
		report += " (drift " + fmt (fmin, 2) + "–" + fmt (fmax, 2) + ")";
	}
	report += ", harmonics " + hs + ", −" + fmt (p.depth_db, 0) + " dB" + (p.subtract ? " (subtraction)" : " (notch)");
	return true;
}
