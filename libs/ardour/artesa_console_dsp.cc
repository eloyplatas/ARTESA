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

/* The sound is that of these plugins by Chris Johnson (https://github.com/airwindows/airwindows):
 *
 *   ConsoleMCChannel, ConsoleMCBuss, ConsoleR, ConsoleX3
 *   Copyright (c) airwindows, Airwindows uses the MIT license
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */

/* The channel strips: what these plugins do before their summing curve. Some
 * things differ on purpose:
 *
 * - fader and pan are those of the track
 * - controls that jumped (or clicked, when something was switched on) are faded
 * - the compressor of ConsoleR looks at 64 samples at a time and not at the
 *   buffer size of the audio engine, and that of ConsoleX3 does not start every
 *   buffer with another limit: an export sounds like what was heard
 */

#include <algorithm>
#include <cmath>
#include <cstring>

#include "ardour/artesa_console_channel.h"

using namespace ARDOUR;

typedef ArtesaConsoleParam P;

static uint32_t const grid = 64;

ArtesaConsoleStripDSP::ArtesaConsoleStripDSP ()
{
	reset ();
}

void
ArtesaConsoleStripDSP::set_channels (uint32_t n)
{
	_ch.resize (n);
	_x.resize (n);
	_dry.resize (n);
	reset ();
}

static void
clear (double* d, size_t n)
{
	std::fill (d, d + n, 0.);
}

void
ArtesaConsoleStripDSP::reset ()
{
	for (auto& c : _ch) {
		c.sub_bass = c.mbp_last = 0;
		clear (c.mbp, 18);
		clear (&c.eq[0][0][0], 3 * 3 * 4);
		clear (c.hp, 2 * n_poles);
		clear (c.lp, 2 * n_poles);
		clear (c.treble, 8);
		clear (c.mid, 10);
		clear (c.avg, 3);
		clear (c.sub, 2);
		c.bip_low = c.bip_tape = Bip {0, 0, 0, 0};
		c.ring.assign (n_ring, 0.);
	}
	clear (&_eq_pos[0][0], 9);
	clear (_mc, 4);
	_smooth_pos  = 0;
	_fresh       = true;
	_idle        = false;
	_comp_a      = _comp_b = _comp_c = _comp_sum = _comp_pos = _comp_min = 0;
	_comp        = 1;
	_gain        = 1;
	_kernel_size = 0;
	_kernel_freq = _kernel_amount = -1;
	_ring_pos    = 0;
	_grid        = 0;
}

inline double
ArtesaConsoleStripDSP::Bip::run (double pos)
{
	const double vel  = a - pos;
	a = pos;
	const double acc  = b - vel;
	b = vel;
	const double jerk = c - acc;
	c = acc;
	const double snap = d - jerk;
	d = jerk;
	return 1.0 + fabs (acc) * 0.0618 - fabs (jerk) * 0.05982 + fabs (snap) * 0.0206;
}

/** about sin () */
static inline double
tape_hack (double x)
{
	x = std::max (std::min (x, 2.305929007734908), -2.305929007734908);
	const double x2 = x * x;
	double       p  = x * x2;
	double       y  = x - p / 6.0;
	p *= x2;
	y += p / 69.0;
	p *= x2;
	y -= p / 2530.08;
	p *= x2;
	y += p / 224985.6;
	p *= x2;
	y -= p / 9979200.0;
	return y;
}

/** the controls move along Bezier curves */
inline void
ArtesaConsoleStripDSP::smooth (uint32_t count, double const* target, double step, double trim)
{
	_smooth_pos += step;
	if (_smooth_pos > trim) {
		_smooth_pos = 0;
		for (uint32_t i = 0; i < count; ++i) {
			Smooth& s (_smooth[i]);
			s.c = s.b;
			s.b = s.a;
			s.a = target[i];
		}
	}
	const double t  = _smooth_pos;
	const double la = (1.0 - t) * (1.0 - t);
	const double lb = 2.0 * (1.0 - t) * t;
	const double lc = t * t;
	for (uint32_t i = 0; i < count; ++i) {
		Smooth& s (_smooth[i]);
		if (s.a == s.b && s.b == s.c) {
			s.v = s.a;
		} else {
			s.v = (s.b + (s.c * la) + (s.b * lb) + (s.a * lc)) * 0.5;
		}
	}
}

/** make @p step fit an integer number of times. @return where it wraps */
static double
round_step (double& step)
{
	int const n = step > 0.000001 ? (int) (1.0 / step) : 999999;
	step        = 0.99999999 / n;
	return 1.0 - (step * ((double) n / (n + 1.0)));
}

static double
compressor_step (double knob, double least, double scale)
{
	double r = std::max (pow ((1.0 - knob) * 0.4, 4.0) / scale, least);
	return r / (2.0 / pow (scale, 0.5 - ((scale - 1.0) * 0.0375)));
}

static inline void
most_extreme (float& gain, double g)
{
	/* reduction counts from 1 down, expansion from 1 up */
	if (g > 0 && fabs (log (g)) > fabs (log (gain))) {
		gain = g;
	}
}

void
ArtesaConsoleStripDSP::run (ArtesaConsole::Model m, double rate, float const* v, float* const* buf, uint32_t n)
{
	if (_ch.empty ()) {
		return;
	}

	_gain = 1;

	std::vector<float*>::size_type const nch = _ch.size ();
	float*                               at[64];
	if (nch > 64) {
		return;
	}

	for (uint32_t done = 0; done < n;) {
		uint32_t const todo = std::min (n - done, grid - _grid);
		for (size_t c = 0; c < nch; ++c) {
			at[c] = buf[c] + done;
		}
		switch (m) {
			case ArtesaConsole::MC:
				run_mc (rate, v, at, todo);
				break;
			case ArtesaConsole::R:
				run_r (rate, v, at, todo);
				break;
			case ArtesaConsole::X3:
				run_x3 (rate, v, at, todo);
				break;
			default:
				return;
		}
		_fresh = false;
		_grid  = (_grid + todo) % grid;
		done += todo;
	}
}

/* ****************************************************************************
 * ConsoleR
 */

void
ArtesaConsoleStripDSP::run_r (double rate, float const* v, float* const* buf, uint32_t n)
{
	enum { Low0, High, Mid, Low, HighF, MidF, LowF, HighQ, MidQ, LowQ, Thresh, Ratio, More, Count };

	size_t const nch   = _ch.size ();
	double const scale = rate / 48000.0;
	bool const   twice = scale < 1.2;

	double highest = 0;
	for (size_t c = 0; c < nch; ++c) {
		for (uint32_t i = 0; i < n; ++i) {
			highest = std::max (highest, (double) fabsf (buf[c][i]));
		}
	}

	double t[Count];
	t[Low0]  = pow (v[P::RHighpass] * 0.5, 2.0) / scale;
	t[HighF] = pow (v[P::RHighF] + 0.618, 2.0) / scale;
	t[HighQ] = 0.51 - (v[P::RHighQ] * ((v[P::RHigh] * 0.125) + 0.875) * 0.5);
	t[High]  = v[P::RHigh] > 0 ? sqrt ((pow (v[P::RHigh], 3.0) / t[HighF]) / t[HighQ]) : 0;
	if (twice) {
		t[HighF] *= 0.5;
	}
	t[MidF]   = (pow (v[P::RMidF] + 0.1, 3.0) * 0.07) / scale;
	t[MidQ]   = 0.251 - (v[P::RMidQ] * ((v[P::RMid] * 0.125) + 0.875) * 0.25);
	t[Mid]    = v[P::RMid] > 0 ? sqrt ((pow (v[P::RMid], 3.0) / t[MidF]) / t[MidQ]) : 0;
	t[LowF]   = (pow (v[P::RLowF] + 0.25, 4.0) * 0.00015) / scale;
	t[LowQ]   = 0.1251 - (v[P::RLowQ] * ((v[P::RLow] * 0.125) + 0.875) * 0.125);
	t[Low]    = v[P::RLow] > 0 ? sqrt ((pow (v[P::RLow], 3.0) / t[LowF]) / t[LowQ]) : 0;
	t[Thresh] = pow (v[P::RComp] + 0.6180339887498949, 2.0) * 1.6180339887498949;
	t[Ratio]  = pow (1.0 - v[P::RComp], 1.6180339887498949);
	t[More]   = v[P::RDrive] * 10.0;

	if (_fresh) {
		for (int i = 0; i < Count; ++i) {
			_smooth[i] = Smooth {t[i], t[i], t[i], t[i]};
		}
	}

	double       step = std::max (pow (0.5 * 0.25, 3.0) / scale, 0.00001);
	double const trim = round_step (step);

	double       attack      = compressor_step (v[P::RAttack], 0.0001, scale);
	double const attack_trim = round_step (attack);
	double const release     = compressor_step (v[P::RRelease], 0.00001, scale);

	Smooth const* const s = _smooth;

	for (uint32_t i = 0; i < n; ++i) {
		smooth (Count, t, step, trim);

		bool const comp = s[Ratio].v != 1.0;
		bool const eq   = s[High].v != 0 || s[Mid].v != 0 || s[Low].v != 0;

		double const thresh = s[Thresh].v;
		double const ratio  = s[Ratio].v;
		double const more   = s[More].v;
		double const before = _comp;

		if (comp) {
			double const ctrl = std::min (highest * more, sqrt (thresh) * _comp * 0.6180339887498949);
			_comp_min = std::max (_comp_min - release, ctrl);
			_comp_sum += _comp_min * attack;
			_comp_pos += attack;
			if (_comp_pos > attack_trim) {
				_comp_pos = 0;
				_comp_c   = _comp_b;
				_comp_b   = _comp_a;
				_comp_a   = _comp_sum;
				_comp_sum = 0;
			}
			double const x = _comp_pos;
			_comp = _comp_b + (_comp_c * (1.0 - x) * (1.0 - x)) + (_comp_b * 2.0 * (1.0 - x) * x) + (_comp_a * x * x);
			_comp = 1.0 - std::min (_comp, 0.9999);
			if (i + 1 == n) {
				most_extreme (_gain, (before * _comp * (1.0 - ratio) + ratio * (1.0 - _comp * (1.0 - ratio))) / (1.0 - ratio + ratio * ratio));
			}
		} else if (_comp != 1) {
			_comp_a = _comp_b = _comp_c = _comp_sum = _comp_pos = _comp_min = 0;
			_comp   = 1;
		}

		for (size_t c = 0; c < nch; ++c) {
			Channel& ch (_ch[c]);
			double   x = buf[c][i];

			/* RetroBass */
			double& rb (ch.sub_bass);
			rb = (rb * (1.0 - s[Low0].v)) + (x * s[Low0].v);
			if (fabs (rb) > 1.18e-37) {
				double const dry = x;
				x *= rb * 0.96;
				x = ((x * x) * -0.166666666666666) * (x * x) + x;
				x /= rb * 0.96;
				x *= ch.bip_low.run (dry - x);
			}
			x -= rb * 0.92;

			x *= more;

			/* Dynamics4 */
			if (comp) {
				double const dry = x;
				x *= before / thresh;
				x *= (1.0 - ratio) * _comp * thresh;
				x += dry * ratio * (1.0 - (_comp * (1.0 - ratio)));
			}

			/* TapeHack */
			x *= more;
			double const y = tape_hack (x);
			x = y * ch.bip_tape.run (x - y);

			/* MidBump */
			if (eq) {
				double* const m   = ch.mbp;
				double const  in  = x;
				double const  hf  = s[HighF].v, hq = s[HighQ].v;
				double const  mf  = s[MidF].v, mq = s[MidQ].v;
				double const  lf  = s[LowF].v, lq = s[LowQ].v;
				if (twice) {
					m[0] = hf * m[1] + m[0];
					m[1] = hf * (hq * (ch.mbp_last + in) * 0.5) - m[0] - (hq * m[1]) + m[1];
					m[2] = 0.5 * m[2] + m[1];
					m[3] = 0.5 * m[3] + m[2];
					m[4] = 0.5 * m[4] + m[3];
					ch.mbp_last = in;
				}
				m[0] = hf * m[1] + m[0];
				m[1] = hf * (hq * in) - m[0] - (hq * m[1]) + m[1];
				m[2] = 0.5 * m[2] + m[1];
				m[3] = 0.5 * m[3] + m[2];
				m[4] = 0.5 * m[4] + m[3];
				x += m[4] * s[High].v;

				m[5] = mf * m[6] + m[5];
				m[6] = mf * (mq * in) - m[5] - (mq * m[6]) + m[6];
				m[7] = 0.5 * m[7] + m[6];
				m[8] = 0.5 * m[8] + m[7];
				m[9] = 0.5 * m[9] + m[8];
				m[10] = 0.5 * m[10] + m[9];
				x += m[10] * s[Mid].v;

				m[11] = lf * m[12] + m[11];
				m[12] = lf * (lq * in) - m[11] - (lq * m[12]) + m[12];
				m[13] = 0.5 * m[13] + m[12];
				m[14] = 0.5 * m[14] + m[13];
				m[15] = 0.5 * m[15] + m[14];
				m[16] = 0.5 * m[16] + m[15];
				m[17] = 0.5 * m[17] + m[16];
				x += m[17] * s[Low].v;
			} else if (i == 0) {
				clear (ch.mbp, 18);
				ch.mbp_last = 0;
			}

			buf[c][i] = x;
		}
	}
}

/* ****************************************************************************
 * ConsoleX3
 */

void
ArtesaConsoleStripDSP::run_x3 (double rate, float const* v, float* const* buf, uint32_t n)
{
	enum { High, HMid, LMid, Bass, HighQ, MidQ, LowQ, Thresh, Ratio, More, LoFreq, HiFreq, Input, TapeOn, CompOn, Count };

	size_t const nch   = _ch.size ();
	double const scale = rate / 44100.0;

	double const high_ref  = v[P::XHighF] - 0.3;
	double const hmid_ref  = v[P::XHMidF] - 0.5;
	double const lmid_ref  = v[P::XLMidF] - 0.7;
	double const bass_ref  = v[P::XBassF] - 0.9;

	double t[Count];
	t[High]   = (pow (v[P::XHigh] + 0.5, 3.0) + 3.0) * 0.25;
	t[HMid]   = (pow (v[P::XHMid] + 0.5, 3.0) + 3.0) * 0.25;
	t[LMid]   = (pow (v[P::XLMid] + 0.5, 3.0) + 3.0) * 0.25;
	t[Bass]   = (pow (v[P::XBass] + 0.5, 3.0) + 3.0) * 0.25;
	t[HighQ]  = 0.84 + ((hmid_ref - high_ref) * 0.1666666);
	t[MidQ]   = 0.84 + ((lmid_ref - hmid_ref) * 0.1666666);
	t[LowQ]   = 0.84 + ((bass_ref - lmid_ref) * 0.1666666);
	t[Thresh] = pow (v[P::XThresh] + 0.6180339887498949, 2.0) * 1.6180339887498949;
	t[Ratio]  = pow (1.0 - (fabs (v[P::XInvWet] - 0.5) * 2.0), 1.6180339887498949);
	t[More]   = (v[P::XMore] * 3.0) + 1.0;
	t[LoFreq] = pow (std::max (v[P::XLowpass], 0.002f), scale);
	t[HiFreq] = pow (v[P::XHighpass], scale + 2.0);
	t[Input]  = v[P::XInput] * 2.0;
	t[TapeOn] = v[P::XMore] < 0.0001 ? 0 : 1;
	t[CompOn] = v[P::XThresh] > 0.9999 ? 0 : 1;

	if (_fresh) {
		for (int i = 0; i < Count; ++i) {
			_smooth[i] = Smooth {t[i], t[i], t[i], t[i]};
		}
	}

	Smooth const* const s = _smooth;

	/* nothing to do, as long as nobody touches it */
	bool idle = true;
	for (int i = 0; i < Count && idle; ++i) {
		double const neutral = i == HiFreq || i == TapeOn || i == CompOn ? 0 : 1;
		if ((i >= HighQ && i <= More)) {
			continue;
		}
		idle = t[i] == neutral && s[i].a == neutral && s[i].b == neutral && s[i].c == neutral;
	}
	if (idle) {
		if (!_idle) {
			reset ();
			_idle = true;
		}
		for (int i = 0; i < Count; ++i) {
			_smooth[i] = Smooth {t[i], t[i], t[i], t[i]};
		}
		return;
	}
	_idle = false;

	double       step = std::max (pow (0.5 * 0.25, 3.0) / scale, 0.00001);
	double const trim = round_step (step);

	double       attack      = compressor_step (v[P::XAttack], 0.0001, scale);
	double const attack_trim = round_step (attack);
	double const release     = compressor_step (v[P::XRelease], 0.00001, scale);
	bool const   compress    = v[P::XInvWet] > 0.499999;

	double split[3], split_trim[3];
	split[0] = 0.75 + (high_ref * 0.25);
	split[2] = 0.25 + (bass_ref * 0.25);
	split[1] = (split[0] + split[2] + hmid_ref + lmid_ref) * 0.25;
	for (int k = 0; k < 3; ++k) {
		split[k] = std::min (split[k] / scale, 1.0);
		split_trim[k] = round_step (split[k]);
	}

	int const hp_poles = pow (v[P::XHighpassQ] * 3.0, 3.0) + 1;
	int const lp_poles = pow (v[P::XLowpassQ] * 3.0, 3.0) + 1;

	double* const x = _x.data ();

	/* BezEQ4, three times in a row with something in between */
	auto equalize = [&] (int stage) {
		double pos[3];
		bool   wrap[3];
		for (int k = 0; k < 3; ++k) {
			pos[k] = _eq_pos[stage][k] + split[k];
			wrap[k] = pos[k] > split_trim[k];
			if (wrap[k]) {
				pos[k] = 0;
			}
			_eq_pos[stage][k] = pos[k];
		}
		double const g[4] = {s[High].v, s[HMid].v, s[LMid].v, s[Bass].v};
		double const q[3] = {s[HighQ].v, s[MidQ].v, s[LowQ].v};
		for (size_t c = 0; c < nch; ++c) {
			double in  = x[c];
			double out = 0;
			for (int k = 0; k < 3; ++k) {
				double* const e = _ch[c].eq[stage][k];
				e[0] += in * split[k];
				if (wrap[k]) {
					e[3] = e[2];
					e[2] = e[1];
					e[1] = e[0] * (0.5 - (split[k] * 0.082));
					e[0] = 0;
				}
				double const p = pos[k];
				double       y = e[2] + (e[3] * (1.0 - p) * (1.0 - p));
				y += (e[2] * 2.0 * (1.0 - p) * p) + (e[1] * p * p);
				y *= q[k];
				out += (in - y) * g[k];
				in = y;
			}
			x[c] = out + in * g[3];
		}
	};

	for (uint32_t i = 0; i < n; ++i) {
		smooth (Count, t, step, trim);

		for (size_t c = 0; c < nch; ++c) {
			x[c] = buf[c][i] * s[Input].v;
		}

		equalize (0);

		if (s[CompOn].v > 0) {
			/* Dynamics3 */
			double const thresh = s[Thresh].v;
			double const dry_g  = s[Ratio].v;
			double const before = _comp;
			double       loud   = 0;
			for (size_t c = 0; c < nch; ++c) {
				_dry[c] = x[c];
				x[c] *= (compress ? before : 1.0) / thresh;
				loud = std::max (loud, fabs (x[c]));
			}
			double const ctrl = std::min (loud, sqrt (thresh) * _comp * 0.6180339887498949);
			_comp_min = std::max (_comp_min - release, ctrl);
			_comp_sum += _comp_min * attack;
			_comp_pos += attack;
			if (_comp_pos > attack_trim) {
				_comp_pos = 0;
				_comp_c   = _comp_b;
				_comp_b   = _comp_a;
				_comp_a   = _comp_sum;
				_comp_sum = 0;
			}
			double const p = _comp_pos;
			_comp = _comp_b + (_comp_c * (1.0 - p) * (1.0 - p)) + (_comp_b * 2.0 * (1.0 - p) * p) + (_comp_a * p * p);
			_comp = 1.0 - std::min (_comp, 0.9999);

			double const wet_g = compress ? (1.0 - dry_g) * _comp * thresh : (1.0 - dry_g) / (0.1 + thresh) / _comp;
			double const mix_g = dry_g * (1.0 - (_comp * (1.0 - dry_g)));
			for (size_t c = 0; c < nch; ++c) {
				double const wet = tape_hack (x[c] * wet_g) + _dry[c] * mix_g;
				x[c]             = _dry[c] + s[CompOn].v * (wet - _dry[c]);
			}
			if (i + 1 == n) {
				double const rest = compress ? 1.0 - dry_g : (1.0 - dry_g) / (0.1 + thresh) / thresh;
				double const now  = compress ? before * _comp * (1.0 - dry_g) : rest / _comp;
				most_extreme (_gain, (now + mix_g) / (rest + dry_g * dry_g));
			}
		} else if (_comp != 1) {
			_comp_a = _comp_b = _comp_c = _comp_sum = _comp_pos = _comp_min = 0;
			_comp   = 1;
		}

		equalize (1);

		if (s[TapeOn].v > 0) {
			/* Weave */
			for (size_t c = 0; c < nch; ++c) {
				double const dry = x[c];
				double       y   = dry * s[More].v;
				double const pre = y;
				if (y != 0) {
					y = std::max (std::min (y, 1.0), -1.0) * 1.27;
					double const w = sqrt (fabs (y));
					y = sin (y * w) / w;
				}
				y *= _ch[c].bip_tape.run (pre - y);
				x[c] = dry + s[TapeOn].v * (y - dry);
			}
		}

		equalize (2);

		/* Cabs2 */
		double const hp = s[HiFreq].v;
		double const lp = s[LoFreq].v;
		for (size_t c = 0; c < nch; ++c) {
			double y = x[c];
			if (hp > 0) {
				double low = y;
				for (int k = 0; k < hp_poles; ++k) {
					double* const e = &_ch[c].hp[2 * k];
					e[1] = (e[1] * (1.0 - hp)) + ((low - e[0]) * hp);
					low  = ((e[0] + (e[1] * hp)) * (1.0 - hp)) + (low * hp);
					e[0] = ((e[0] + (e[1] * hp)) * (1.0 - hp)) + (low * hp);
					y -= low * (1.0 / (double) hp_poles);
				}
			} else if (i == 0) {
				clear (_ch[c].hp, 2 * n_poles);
			}
			if (lp < 1) {
				for (int k = 0; k < lp_poles; ++k) {
					double* const e = &_ch[c].lp[2 * k];
					e[1] = (e[1] * (1.0 - lp)) + ((y - e[0]) * lp);
					y    = ((e[0] + (e[1] * lp)) * (1.0 - lp)) + (y * lp);
					e[0] = ((e[0] + (e[1] * lp)) * (1.0 - lp)) + (y * lp);
				}
			} else if (i == 0) {
				clear (_ch[c].lp, 2 * n_poles);
			}
			buf[c][i] = y;
		}
	}
}

/* ****************************************************************************
 * ConsoleMC
 */

static inline double
pear (double x, double* p, int stages, double f)
{
	for (int s = 0; s < stages; ++s, p += 2) {
		const double slew = ((x - p[0]) + p[1]) * f * 0.5;
		p[0] = x = (f * x) + ((1.0 - f) * (p[0] + p[1]));
		p[1] = slew;
	}
	return x;
}

/** @p amount from -1 to 3: thinner or fatter. @p makeup for each stage */
static inline double
fatten (double x, double amount, double const* makeup)
{
	if (amount > 0) {
		for (int s = 0; s < 3 && amount > s; ++s) {
			double const w = std::min (amount - s, 1.0);
			x = (x * (1.0 - w)) + (sin (x * M_PI_2) * w * makeup[s]);
		}
	} else if (amount < 0) {
		double const w = std::min (-amount, 1.0);
		x = std::max (std::min (x, 1.0), -1.0);
		x = (x * (1.0 - w)) + std::copysign ((1.0 - cos (x)) * sin (w), x);
	}
	return x;
}

static inline double
fat_amount (double v)
{
	v = v * 6.0 - 3.0;
	return v < 0 ? v / 3.0 : v;
}

void
ArtesaConsoleStripDSP::run_mc (double rate, float const* v, float* const* buf, uint32_t n)
{
	size_t const nch    = _ch.size ();
	double const scale  = rate / 44100.0;
	int const    tier   = std::max (1, std::min (3, (int) floor (scale)));
	double const f_high = tier == 1 ? 0.853 : (tier == 2 ? 0.4265 : 0.21325);
	double const f_mid  = tier == 1 ? 0.026912 : (tier == 2 ? 0.013456 : 0.006728);
	double const trim   = 0.0046999 / scale;

	static double const treble_makeup[3] = {1.0, 1.0, 1.0};
	static double const bass_makeup[3]   = {1.6, 1.4, 1.2};

	double const target[4] = {v[P::MCTreble], v[P::MCMidFreq], v[P::MCMidPeak], v[P::MCBass]};
	double       from[4];
	double const k = 1.0 - exp (-(double) n / (0.01 * rate));
	for (int i = 0; i < 4; ++i) {
		if (_fresh || fabs (target[i] - _mc[i]) < 1e-5) {
			_mc[i] = target[i];
		}
		from[i] = _mc[i];
		_mc[i] += (target[i] - _mc[i]) * k;
	}

	/* ResEQ2: only boosts */
	double const freq   = pow (_mc[1] + 0.16, 3);
	double const amount = _mc[2] * _mc[2];
	if (freq != _kernel_freq || amount != _kernel_amount) {
		_kernel_size = (amount * 63.0) + 1;
		for (uint32_t x = 0; x < _kernel_size; ++x) {
			double const w = sin (((double) (_kernel_size - x) / (double) _kernel_size) * M_PI_2);
			_kernel[x] = (x * freq < M_PI_4 ? sin ((x * freq) * 4.0) : cos (x * freq)) * freq * w;
		}
		_kernel_freq   = freq;
		_kernel_amount = amount;
	}
	double const mid_dry = std::min (1.5 - amount, 1.0);
	double const part    = tier == 1 ? 1.0 : (tier == 2 ? 0.5 : 0.333);

	int const start = _ring_pos;
	for (size_t c = 0; c < nch; ++c) {
		Channel&      ch (_ch[c]);
		double* const ring = ch.ring.data ();
		int           pos  = start;

		for (uint32_t i = 0; i < n; ++i) {
			double const t        = (double) (i + 1) / n;
			double const fat_high = fat_amount (from[0] + (_mc[0] - from[0]) * t);
			double const fat_low  = fat_amount (from[3] + (_mc[3] - from[3]) * t);

			double const x       = buf[c][i];
			double const low_mid = pear (x, ch.treble, 4, f_high);
			double       bass    = pear (low_mid, ch.mid, 5, f_mid);
			double       treble  = x - low_mid;
			double       mid     = low_mid - bass;

			if (scale > 1.1) {
				double avg = (treble + ch.avg[0]) * 0.5;
				ch.avg[0]  = treble;
				treble     = avg;
				if (scale > 2.1) {
					avg       = (treble + ch.avg[1]) * 0.5;
					ch.avg[1] = treble;
					treble    = avg;
				}
			}
			treble = fatten (treble, fat_high, treble_makeup);
			if (scale > 1.1) {
				double const avg = (treble + ch.avg[2]) * 0.5;
				ch.avg[2]        = treble;
				treble           = avg;
			}

			pos       = pos + 1 == (int) n_ring ? 0 : pos + 1;
			ring[pos] = mid;
			if (amount > 0) {
				double peak = 0;
				for (uint32_t j = 1; j < _kernel_size; ++j) {
					int const y = j * tier;
					for (int q = y; q > y - tier; --q) {
						int const at = pos - q;
						peak += ring[at < 0 ? at + (int) n_ring : at] * _kernel[j] * part;
					}
				}
				mid = peak * amount + mid * mid_dry;
			}

			bass = std::max (std::min (bass, 1.0), -1.0);
			bass = fatten (bass, fat_low, bass_makeup);

			/* SubTight */
			double sub = bass * trim;
			for (int j = 0; j < 2; ++j) {
				double const s = 0.5 + fabs (sub * 0.5);
				sub       = ch.sub[j] + (sin (ch.sub[j] - sub) * s);
				ch.sub[j] = sub * s;
			}
			bass -= std::max (std::min (sub, 0.25), -0.25) * 16.0;

			buf[c][i] = bass + mid + treble;
		}
		if (c + 1 == nch) {
			_ring_pos = pos;
		}
	}
}

/* ****************************************************************************
 * for the display
 */

std::vector<float>
ArtesaConsoleStripDSP::response (ArtesaConsole::Model m, double rate, float const* values, std::vector<float> const& freq)
{
	float v[P::N];
	std::copy (values, values + P::N, v);
	v[P::RDrive]  = P::get (P::RDrive).normal;
	v[P::RComp]   = 0;
	v[P::XInput]  = P::get (P::XInput).normal;
	v[P::XMore]   = 0;
	v[P::XThresh] = 1;

	uint32_t const      len = rate > 60000 ? 16384 : 8192;
	std::vector<double> power (freq.size (), 0.);

	/* the EQ of ConsoleX3 depends on where a signal starts */
	static uint32_t const offset[] = {0, 37, 101};

	for (uint32_t o : offset) {
		ArtesaConsoleStripDSP d;
		d.set_channels (1);
		std::vector<float> buf (len + o, 0.f);
		buf[o] = 1e-3f;
		float* b = buf.data ();
		d.run (m, rate, v, &b, buf.size ());

		for (size_t i = 0; i < freq.size (); ++i) {
			double const w = 2 * cos (2 * M_PI * freq[i] / rate);
			double       s1 = 0, s2 = 0;
			for (uint32_t k = o; k < buf.size (); ++k) {
				double const s0 = buf[k] + w * s1 - s2;
				s2 = s1;
				s1 = s0;
			}
			power[i] += (s1 * s1 + s2 * s2 - w * s1 * s2) * 1e6 / 3;
		}
	}

	std::vector<float> db;
	for (double p : power) {
		db.push_back (10 * log10 (std::max (p, 1e-12)));
	}
	return db;
}
