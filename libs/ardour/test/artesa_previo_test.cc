/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

/* Artesa: compares ArtesaPrevio::Core with Previo itself, see artesa_previo_test.sh */

#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "ardour/artesa_previo_dsp.h"

using namespace ARDOUR::ArtesaPrevio;

static char const* const kinds[]   = { "", "Brit", "N-Type", "FSF", "A-Type" };
static char const* const engines[] = { "Standard", "Circuit" };

/** drums and tones, up to full level, different on both sides, then silence */
static std::vector<float>
signal (double sr, size_t n)
{
	std::vector<float> x (2 * n);
	uint32_t           seed = 1;
	for (size_t i = 0; i < n; ++i) {
		double const t   = i / sr;
		double const b   = fmod (t, .125);
		seed             = seed * 1664525 + 1013904223;
		double const r   = (int32_t)seed / 2147483648.;
		double const env = t > .8 * n / sr ? 0 : 1;
		x[2 * i]         = env * (.45 * sin (2 * M_PI * 60 * b) * exp (-b * 20) + .3 * r * exp (-b * 60) + .2 * sin (2 * M_PI * 997 * t));
		x[2 * i + 1]     = env * (.6 * sin (2 * M_PI * 110 * t) + .1 * r + .25 * sin (2 * M_PI * 5201 * t));
	}
	return x;
}

int
main (int argc, char** argv)
{
	std::string const ref = argv[1];
	int               failed = 0, ok = 0;

	for (double sr : { 44100., 48000., 96000. }) {
		size_t const       n = .5 * sr;
		std::vector<float> x = signal (sr, n);
		FILE*              f = fopen ("in.raw", "wb");
		fwrite (&x[0], 4, x.size (), f);
		fclose (f);

		for (int kind = 1; kind <= 4; ++kind) {
			for (int engine = 0; engine < 2; ++engine) {
				for (int os = 1; os <= 8; os *= 2) {
					for (int linear = 0; linear < 2; ++linear) {
						if (os == 1 && linear) {
							continue;
						}
						if (sr > 48000 && os > 2) {
							continue;
						}
						Setup s;
						s.kind         = kind;
						s.engine       = engine;
						s.oversampling = os;
						s.linear       = linear;

						/* FSF and A-Type of the engine Standard are not the same any more with a lot of gain */
						float const g0 = 0, g1 = engine == Standard && kind >= FSF ? -12 : 18;
						char        cmd[512];
						snprintf (cmd, sizeof (cmd), "%s %.0f %d %d %d %d %g %g < in.raw > out.raw 2> latency.txt", ref.c_str (), sr, kind, engine, os, linear, g0, g1);
						if (system (cmd)) {
							printf ("cannot run %s\n", cmd);
							return 1;
						}
						std::vector<float> y (4 * n);
						f = fopen ("out.raw", "rb");
						size_t const got = fread (&y[0], 4, y.size (), f);
						fclose (f);
						unsigned lat = 0;
						f            = fopen ("latency.txt", "r");
						bool const l = fscanf (f, "%u", &lat) == 1;
						fclose (f);

						Core core (sr, s);
						core.reset (g0);

						double diff = 0, peak = 0, dry_diff = 0;
						auto   t0   = std::chrono::steady_clock::now ();
						double spent = 0;
						for (size_t i = 0; i < n; i += Core::max_samples) {
							size_t const m = std::min<size_t> (Core::max_samples, n - i);
							float        w[2][Core::max_samples], d[2][Core::max_samples];
							for (size_t k = 0; k < m; ++k) {
								for (int c = 0; c < 2; ++c) {
									w[c][k] = d[c][k] = x[2 * (i + k) + c];
								}
							}
							float* wp[2] = { w[0], w[1] };
							float* dp[2] = { d[0], d[1] };
							t0 = std::chrono::steady_clock::now ();
							core.run (wp, dp, 2, m, i < n / 2 ? g0 : g1);
							spent += std::chrono::duration<double> (std::chrono::steady_clock::now () - t0).count ();
							for (size_t k = 0; k < m; ++k) {
								for (int c = 0; c < 2; ++c) {
									float const* const r = &y[4 * (i + k)];
									diff     = std::max (diff, (double)fabsf (w[c][k] - r[c]));
									dry_diff = std::max (dry_diff, (double)fabsf (d[c][k] - r[2 + c]));
									peak     = std::max (peak, (double)fabsf (r[c]));
								}
							}
						}
						bool const good = got == y.size () && l && lat == latency (sr, s.oversampling, linear) && diff < (engine == Standard && kind >= FSF ? 2e-2 : 2e-5) && (engine == Standard || dry_diff < 5e-6); /* that dry has the delay of the preamp */
						(good ? ok : failed)++;
						printf ("%s %.0f %-7s %-10s %dx %s: diff %.1e, dry %.1e, peak %.2f, latency %u/%u, CPU %.1f %%\n", good ? "ok  " : "FAIL",
						        sr, kinds[kind], engines[engine], s.oversampling, linear ? "FIR" : "IIR", diff, dry_diff, peak, latency (sr, s.oversampling, linear), lat, 100 * spent / (n / sr));
					}
				}
			}
		}
	}
	printf ("%d ok, %d failed\n", ok, failed);
	return failed ? 1 : 0;
}
