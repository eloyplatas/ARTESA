// Synthetic tests for libartesa_restore: each degradation is added to a clean
// "music" signal and the SNR against the clean signal is measured before and
// after the module.
//
// Build and run (from libs/artesa_restore):
//   g++ -std=c++17 -O2 -I. tests/restore_test.cc restore/*.cc -o /tmp/restore_test -pthread
//   /tmp/restore_test
#include <chrono>
#include <cmath>
#include <cstdio>
#include <random>
#include <algorithm>

#include "restore/restore.h"

using namespace ArtesaRestore;

static const double R = 48000;
static std::mt19937 rng (1234);

static Planar
music (double secs, bool drums = true)
{
	size_t L = (size_t)(secs * R);
	Planar a (2, std::vector<float> (L, 0.f));
	double notes[] = { 220, 277.18, 329.63, 440, 392, 246.94, 293.66, 349.23 };
	std::normal_distribution<double> nd (0, 1);
	for (size_t i = 0; i < L; ++i) {
		double t = i / R;
		int k = (int)(t / 0.5);
		double tn = t - k * 0.5;
		double f = notes[k % 8];
		double env = exp (-tn * 3.0) * 0.25 * std::min (1.0, tn / 0.005) * std::min (1.0, (0.5 - tn) / 0.005);
		double v = 0;
		for (int h = 1; h <= 8; ++h) {
			v += sin (2 * M_PI * f * h * t + h) / h;
		}
		double pad = 0.05 * sin (2 * M_PI * 110 * t) + 0.03 * sin (2 * M_PI * 164.8 * t);
		a[0][i] = (float)(v * env + pad);
		a[1][i] = (float)(v * env * 0.8 + pad * 1.1);
	}
	if (drums) {
		/* noisy drum hits every 0.5 s offset by 0.25 */
		for (double t0 = 0.25; t0 < secs - 0.3; t0 += 0.5) {
			size_t s = (size_t)(t0 * R);
			for (size_t j = 0; j < (size_t)(0.15 * R); ++j) {
				double e = exp (-(double)j / (0.02 * R)) * 0.4 * std::min (1.0, j / (0.0005 * R));
				double v = nd (rng) * e + sin (2 * M_PI * 60 * j / R) * e;
				a[0][s + j] += (float)v;
				a[1][s + j] += (float)v * 0.9f;
			}
		}
	}
	return a;
}

static double
snr (Planar const& ref, Planar const& x, size_t skip = 0)
{
	double s = 0, e = 0;
	for (size_t c = 0; c < ref.size (); ++c) {
		for (size_t i = skip; i + skip < ref[c].size (); ++i) {
			s += (double)ref[c][i] * ref[c][i];
			double d = (double)x[c][i] - ref[c][i];
			e += d * d;
		}
	}
	return 10 * log10 (s / std::max (e, 1e-30));
}

static Progress nop = [] (double) { return true; };

template <typename F>
static void
run (char const* name, Planar const& clean, Planar dirty, F fn, size_t skip = 0)
{
	double before = snr (clean, dirty, skip);
	std::string rep;
	auto t0 = std::chrono::steady_clock::now ();
	fn (dirty, rep);
	double secs = std::chrono::duration<double> (std::chrono::steady_clock::now () - t0).count ();
	double after = snr (clean, dirty, skip);
	printf ("%-11s SNR %6.1f -> %6.1f dB  (%+.1f)  %.2fs  | %s\n", name, before, after, after - before, secs, rep.c_str ());
}

int
main ()
{
	double const secs = 10;
	Planar clean = music (secs);
	size_t const L = clean[0].size ();

	/* DC */
	{
		Planar d = clean;
		for (auto& c : d) for (auto& v : c) v += 0.05f;
		run ("dc", clean, d, [] (Planar& x, std::string& r) { remove_dc (x, R, nop, r); }, (size_t)R);
	}
	/* hum: 50.13 Hz drifting, odd+even harmonics */
	{
		Planar d = clean;
		double ph = 0;
		for (size_t i = 0; i < L; ++i) {
			double f = 50.13 + 0.04 * sin (2 * M_PI * 0.1 * i / R);
			ph += 2 * M_PI * f / R;
			double h = 0.02 * sin (ph) + 0.012 * sin (3 * ph + 1) + 0.006 * sin (5 * ph + 2) + 0.004 * sin (2 * ph) + 0.003 * sin (7 * ph);
			d[0][i] += (float)h;
			d[1][i] += (float)h;
		}
		HumParams p;
		run ("dehum", clean, d, [&] (Planar& x, std::string& r) { dehum (x, R, p, nop, r); });
		HumParams po = p; po.base = HumParams::Custom; po.custom_hz = 50.13; po.adaptive = false;
		run ("dehum-orcl", clean, d, [&] (Planar& x, std::string& r) { dehum (x, R, po, nop, r); });
		HumParams pw = p; pw.subtract = false;
		run ("dehum-ntch", clean, d, [&] (Planar& x, std::string& r) { dehum (x, R, pw, nop, r); });
		/* nothing to find on clean material */
		run ("dehum-none", clean, clean, [&] (Planar& x, std::string& r) { dehum (x, R, p, nop, r); });
	}
	/* clicks */
	for (int variant = 0; variant < 2; ++variant) {
		Planar base = variant ? music (secs, false) : clean;
		Planar d = base;
		std::uniform_real_distribution<double> u (0, 1);
		int n = 0;
		std::vector<std::pair<size_t,int> > inj;
		for (int k = 0; k < 60; ++k) {
			size_t s = (size_t)(u (rng) * (L - 1000)) + 500;
			int len = 1 + (int)(u (rng) * 25);
			inj.push_back (std::make_pair (s, len));
			double amp = (0.2 + 0.6 * u (rng)) * (u (rng) < 0.5 ? -1 : 1);
			/* vinyl-like click: sharp, broadband, decaying */
			std::normal_distribution<double> cn (0, 1);
			for (int j = 0; j < len; ++j) {
				double sh = exp (-3.0 * j / len) * (j == 0 ? 1.0 : cn (rng) * 0.6);
				d[0][s + j] += (float)(amp * sh);
				d[1][s + j] += (float)(amp * sh * 0.7);
			}
			++n;
		}
		ClickParams p;
		run (variant ? "declick-ton" : "declick", base, d, [&] (Planar& x, std::string& r) { declick (x, R, p, nop, r); });
		if (variant) {
			continue;
		}
		run ("declick-cl", clean, clean, [&] (Planar& x, std::string& r) { declick (x, R, p, nop, r); });
		ClickParams np = p;
		np.protect_transients = false;
		run ("declick-np", clean, clean, [&] (Planar& x, std::string& r) { declick (x, R, np, nop, r); });
	}
	/* crackle */
	{
		Planar d = clean;
		std::uniform_real_distribution<double> u (0, 1);
		for (int k = 0; k < 3000; ++k) {
			size_t s = (size_t)(u (rng) * (L - 10));
			size_t c = u (rng) < 0.5 ? 0 : 1;
			int len = 1 + (int)(u (rng) * 3);
			double amp = (0.02 + 0.05 * u (rng)) * (u (rng) < 0.5 ? -1 : 1);
			for (int j = 0; j < len; ++j) d[c][s + j] += (float)amp;
		}
		CrackleParams p;
		run ("decrackle", clean, d, [&] (Planar& x, std::string& r) { decrackle (x, R, p, nop, r); });
		run ("decrackl-cl", clean, clean, [&] (Planar& x, std::string& r) { decrackle (x, R, p, nop, r); });
	}
	/* clipping: x2 gain clipped at +-0.8 */
	{
		Planar ref = clean;
		for (auto& c : ref) for (auto& v : c) v *= 2.f;
		Planar d = ref;
		size_t nclip = 0;
		for (auto& c : d) for (auto& v : c) { if (fabsf (v) > 0.8f) { v = v > 0 ? 0.8f : -0.8f; ++nclip; } }
		printf ("            (%.2f %% samples clipped)\n", 100.0 * nclip / (2.0 * L));
		Planar ton = music (secs, false);
		for (auto& c : ton) for (auto& v : c) v *= 3.f;
		Planar dt = ton;
		size_t nc2 = 0;
		for (auto& c : dt) for (auto& v : c) { if (fabsf (v) > 0.8f) { v = v > 0 ? 0.8f : -0.8f; ++nc2; } }
		printf ("            tonal: (%.2f %% samples clipped)\n", 100.0 * nc2 / (2.0 * L));
		for (int q = 0; q <= 1; ++q) {
			ClipParams p;
			p.quality = q;
			run (q ? "declipT-n" : "declipT-f", ton, dt, [&] (Planar& x, std::string& r) { declip (x, R, p, nop, r); });
		}
		for (int q = 0; q <= 1; ++q) {
			ClipParams p;
			p.quality = q;
			run (q ? "declip-n" : "declip-f", ref, d, [&] (Planar& x, std::string& r) { declip (x, R, p, nop, r); });
		}
	}
	/* hiss */
	{
		Planar d = clean;
		std::normal_distribution<double> nd (0, 0.01);
		for (auto& c : d) for (auto& v : c) v += (float)nd (rng);
		HissParams p;
		run ("dehiss-auto", clean, d, [&] (Planar& x, std::string& r) { dehiss (x, R, p, nop, r); });
		p.noise = HissParams::Adaptive;
		run ("dehiss-adap", clean, d, [&] (Planar& x, std::string& r) { dehiss (x, R, p, nop, r); });
		/* learned from 2 s of noise alone */
		Planar nz (2, std::vector<float> ((size_t)(2 * R)));
		for (auto& c : nz) for (auto& v : c) v = (float)nd (rng);
		p.noise = HissParams::Learned;
		p.profile = learn_noise_profile (nz, R);
		run ("dehiss-lrn", clean, d, [&] (Planar& x, std::string& r) { dehiss (x, R, p, nop, r); });
	}
	/* wow: 0.4 % at 1.2 Hz */
	{
		Planar d = clean;
		std::vector<double> pos (L);
		double const A = 0.004 / (2 * M_PI * 1.2 / R); /* zero-mean displacement */
		for (size_t i = 0; i < L; ++i) {
			pos[i] = i + A * sin (2 * M_PI * 1.2 * i / R);
		}
		for (size_t c = 0; c < 2; ++c) {
			for (size_t i = 0; i < L; ++i) {
				double q = pos[i];
				size_t k = (size_t)q;
				double f = q - k;
				d[c][i] = k + 1 < L ? (float)(clean[c][k] * (1 - f) + clean[c][k + 1] * f) : 0.f;
			}
		}
		/* reference: what the wow-free signal looks like at the same average position */
		WowParams p;
		run ("dewow", clean, d, [&] (Planar& x, std::string& r) { dewow (x, R, p, nop, r); }, (size_t)R);
		{
			Planar o = d; std::string r1, r2; dewow (o, R, p, nop, r1); dewow (o, R, p, nop, r2);
			printf ("            residual after correction: %s\n", r2.c_str ());
		}
		run ("dewow-none", clean, clean, [&] (Planar& x, std::string& r) { dewow (x, R, p, nop, r); }, (size_t)R);
	}
	/* wind: LF noise gusts */
	{
		Planar d = clean;
		std::normal_distribution<double> nd (0, 1);
		double s1 = 0, s2 = 0;
		for (size_t i = 0; i < L; ++i) {
			double t = i / R;
			double g = (t > 3 && t < 5) ? 0.3 : 0.0;
			s1 = 0.995 * s1 + 0.005 * nd (rng);
			s2 = 0.995 * s2 + 0.005 * s1 * 10;
			d[0][i] += (float)(g * s2);
			d[1][i] += (float)(g * s2 * 0.8);
		}
		WindParams p;
		run ("dewind", clean, d, [&] (Planar& x, std::string& r) { dewind (x, R, p, nop, r); });
	}
	/* plosives: LF thumps */
	{
		Planar d = clean;
		for (double t0 = 1.1; t0 < secs - 1; t0 += 1.7) {
			size_t s = (size_t)(t0 * R);
			/* a "p": one broad low-frequency pressure pulse plus a little
			 * low-passed noise, not a pitched tone */
			std::normal_distribution<double> pn (0, 1);
			double lp = 0;
			for (size_t j = 0; j < (size_t)(0.06 * R); ++j) {
				double e = sin (M_PI * j / (0.06 * R));
				lp = 0.99 * lp + 0.01 * pn (rng);
				double v = 0.5 * e * e * (j < 0.03 * R ? 1.0 : -0.4) + 2.0 * e * lp;
				d[0][s + j] += (float)v;
				d[1][s + j] += (float)v;
			}
		}
		PlosiveParams p;
		run ("deplosive", clean, d, [&] (Planar& x, std::string& r) { deplosive (x, R, p, nop, r); });
		run ("deplos-cl", clean, clean, [&] (Planar& x, std::string& r) { deplosive (x, R, p, nop, r); });
	}
	return 0;
}
