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

/* Artesa: the sound of Previo, without anything of a plugin around it.
 *
 * From Previo 0.4 (Eloy Platas), which takes the preamps from HybridEQ and the
 * design of the oversampling filters from OpenPluginSDK:
 * Copyright (c) 2026 Marcos Quirino Deida, MIT License (see README-ARTESA.md).
 */

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstring>
#include <map>
#include <mutex>
#include <vector>

#include "ardour/artesa_previo_circuits.h"
#include "ardour/artesa_previo_dsp.h"

using namespace ARDOUR::ArtesaPrevio;

namespace {

typedef std::vector<double> Doubles;

/* ****************************************************************************
 * oversampling: polyphase FIR stages of 2x, minimum or linear phase
 */

double
bessel_i0 (double x)
{
	double const q = x * x / 4.0;
	double term = 1, sum = 1, k = 1;
	while (term > sum * 1e-17 && k <= 500) {
		term *= q / (k * k);
		sum += term;
		k += 1;
	}
	return sum;
}

/** Lowpass at a quarter of the high rate */
Doubles
kaiser_lowpass (double rate, double atten_db, double transition)
{
	double const over    = 2.0 * rate;
	double const d_omega = 2.0 * M_PI * transition / over;
	int const    m       = std::max (ceil ((atten_db - 8.0) / (2.285 * d_omega)), 2.0);
	int const    n       = (m + 1) | 1;
	double const beta    = 0.1102 * (atten_db - 8.7); /* above 50 dB */
	double const denom   = bessel_i0 (beta);
	Doubles      h (n);
	for (int i = 0; i < n; ++i) {
		double const t = i - (n - 1) / 2.0;
		double const r = 2.0 * i / (n - 1) - 1.0;
		double const w = bessel_i0 (beta * sqrt (std::max (1.0 - r * r, 0.0))) / denom;
		h[i]           = w * (fabs (t) < 1e-12 ? 0.5 : sin (0.5 * M_PI * t) / (M_PI * t));
	}
	return h;
}

typedef std::complex<double> C;

/** not scaled */
void
fft (std::vector<C>& a, bool inverse)
{
	size_t const n = a.size ();
	for (size_t i = 1, j = 0; i < n; ++i) {
		size_t bit = n >> 1;
		for (; j & bit; bit >>= 1) {
			j ^= bit;
		}
		j ^= bit;
		if (i < j) {
			std::swap (a[i], a[j]);
		}
	}
	std::vector<C> w (n / 2);
	for (size_t i = 0; i < n / 2; ++i) {
		w[i] = std::polar (1.0, (inverse ? 2.0 : -2.0) * M_PI * i / n);
	}
	for (size_t len = 2; len <= n; len <<= 1) {
		size_t const half = len / 2, step = n / len;
		for (size_t i = 0; i < n; i += len) {
			for (size_t k = 0; k < half; ++k) {
				C const u        = a[i + k];
				C const v        = a[i + k + half] * w[k * step];
				a[i + k]         = u + v;
				a[i + k + half]  = u - v;
			}
		}
	}
}

/** The minimum-phase factor, half as long, of a linear-phase filter */
Doubles
minimum_phase (Doubles const& linear)
{
	size_t const n = linear.size ();
	size_t const m = (n - 1) / 2;
	size_t       l = 8192;
	while (l < n * 64) {
		l *= 2;
	}
	std::vector<C> a (l);
	for (size_t i = 0; i < n; ++i) {
		a[(i + l - m) % l] = linear[i];
	}
	fft (a, false);
	double lo = a[0].real ();
	for (size_t k = 0; k <= l / 2; ++k) {
		lo = std::min (lo, a[k].real ());
	}
	double const lift = std::max (-lo, 0.0) * 1.05 + 1e-15;

	/* the logarithm of the magnitude gives the phase */
	std::vector<C> s (l);
	for (size_t k = 0; k <= l / 2; ++k) {
		double const mag = sqrt (std::max (a[k].real () + lift, 0.0)) / sqrt (1.0 + lift);
		s[k]             = log (std::max (mag, 1e-9));
		if (k > 0 && k < l / 2) {
			s[l - k] = s[k];
		}
	}
	fft (s, true);
	for (size_t k = 0; k < l; ++k) {
		s[k] *= (k == 0 || k == l / 2 ? 1.0 : k < l / 2 ? 2.0 : 0.0) / l;
	}
	fft (s, false);
	for (auto& v : s) {
		v = std::polar (exp (v.real ()), v.imag ());
	}
	fft (s, true);
	Doubles h (m + 1);
	for (size_t i = 0; i <= m; ++i) {
		h[i] = s[i].real () / l;
	}
	return h;
}

double
group_delay (Doubles const& h, double freq)
{
	double const w = 2.0 * M_PI * freq;
	double       re = 0, im = 0, nre = 0, nim = 0;
	for (size_t n = 0; n < h.size (); ++n) {
		double const c = cos (w * n), s = sin (w * n);
		re += h[n] * c;
		im -= h[n] * s;
		nre += n * h[n] * c;
		nim -= n * h[n] * s;
	}
	return (nre * re + nim * im) / (re * re + im * im);
}

struct Taps {
	Doubles even, odd;
};

/** The filters of a sample rate, for all instances */
struct Filters {
	Taps     taps[3][2];   ///< stage, linear
	uint32_t delay[3][2]; ///< with 1, 2 or 3 stages

	Filters (double session_rate)
	{
		double total[2] = { 0, 0 };
		for (int s = 0; s < 3; ++s) {
			double const rate       = session_rate * (1 << s);
			double const transition = rate - 2.0 * 0.45 * session_rate;
			for (int linear = 0; linear < 2; ++linear) {
				Doubles h = linear ? kaiser_lowpass (rate, 100.0, transition) : minimum_phase (kaiser_lowpass (rate, 210.0, transition));
				for (auto& v : h) {
					v = (float)v; /* as in Previo */
				}
				/* there and back, in samples of the session */
				double const d = linear ? (h.size () - 1) / 2.0 : group_delay (h, 100.0 / (2.0 * rate));
				total[linear] += d / (1 << s);
				delay[s][linear] = rint (total[linear]);

				Taps& t = taps[s][linear];
				t.even.assign ((h.size () + 1) / 2, 0);
				t.odd.assign ((h.size () + 1) / 2, 0);
				for (size_t i = 0; i < h.size (); ++i) {
					(i % 2 ? t.odd : t.even)[i / 2] = h[i];
				}
			}
		}
	}

	static Filters const& get (double session_rate)
	{
		static std::mutex                                       lock;
		static std::map<double, std::unique_ptr<Filters const>> all;
		std::lock_guard<std::mutex>                             lm (lock);
		std::unique_ptr<Filters const>&                         f = all[session_rate];
		if (!f) {
			f.reset (new Filters (session_rate));
		}
		return *f;
	}
};

/** the newest samples, newest first */
struct History {
	Doubles buf;
	int     pos = 0;
	int     k   = 0;

	void setup (int n)
	{
		k = n;
		buf.assign (2 * n, 0);
	}
	void clear ()
	{
		std::fill (buf.begin (), buf.end (), 0);
		pos = 0;
	}
	void push (double x)
	{
		pos          = pos == 0 ? k - 1 : pos - 1;
		buf[pos]     = x;
		buf[pos + k] = x;
	}
	double dot (Doubles const& taps) const
	{
		double const* const a = &buf[pos];
		double const* const b = &taps[0];
		double              s = 0;
		for (int i = 0; i < k; ++i) {
			s += a[i] * b[i];
		}
		return s;
	}
};

struct Stage {
	Taps const* taps;
	History     up, down_even, down_odd;

	void setup (Taps const& t)
	{
		taps = &t;
		up.setup (t.even.size ());
		down_even.setup (t.even.size ());
		down_odd.setup (t.even.size ());
	}
	void clear ()
	{
		up.clear ();
		down_even.clear ();
		down_odd.clear ();
	}
	void upsample (float const* in, float* out, uint32_t n)
	{
		for (uint32_t i = 0; i < n; ++i) {
			up.push (in[i]);
			out[2 * i]     = 2.0 * up.dot (taps->even);
			out[2 * i + 1] = 2.0 * up.dot (taps->odd);
		}
	}
	void downsample (float const* in, float* out, uint32_t n)
	{
		for (uint32_t i = 0; i < n; ++i) {
			down_even.push (in[2 * i]);
			double const e = down_even.dot (taps->even);
			double const o = down_odd.dot (taps->odd);
			down_odd.push (in[2 * i + 1]);
			out[i] = e + o;
		}
	}
};

/** One channel up to the high rate and back */
struct Rate {
	std::vector<Stage> stages;
	std::vector<float> buf[4]; ///< 0: at the session's rate, then after each stage

	void setup (Filters const& f, int factor, bool linear)
	{
		for (int s = 0; (2 << s) <= factor; ++s) {
			stages.push_back (Stage ());
			stages.back ().setup (f.taps[s][linear]);
		}
		for (size_t s = 0; s <= stages.size (); ++s) {
			buf[s].assign (Core::max_samples << s, 0);
		}
	}
	void clear ()
	{
		for (auto& s : stages) {
			s.clear ();
		}
	}
	/** @return n * factor samples to work on */
	float* up (float const* in, uint32_t n)
	{
		memcpy (&buf[0][0], in, n * sizeof (float));
		for (size_t s = 0; s < stages.size (); ++s) {
			stages[s].upsample (&buf[s][0], &buf[s + 1][0], n << s);
		}
		return &buf[stages.size ()][0];
	}
	void down (float* out, uint32_t n)
	{
		for (size_t s = stages.size (); s > 0; --s) {
			stages[s - 1].downsample (&buf[s][0], &buf[s - 1][0], n << (s - 1));
		}
		memcpy (out, &buf[0][0], n * sizeof (float));
	}
};

/* ****************************************************************************
 * antiderivative antialiasing, for the engine "Standard"
 */

/** ln (cosh (x)) */
inline double
log_cosh (double x)
{
	double const a = fabs (x);
	return a + log1p (exp (-2.0 * a)) - M_LN2;
}

/** Transformer core: slope 1, saturates smoothly */
inline double
core_saturate (double v, double sat)
{
	double const r = v / sat;
	return v / sqrt (1.0 + r * r);
}

inline double
core_saturate_f (double v, double sat)
{
	double const r = v / sat;
	return sat * sat * sqrt (1.0 + r * r);
}

/** Output limit of an op-amp: slope 1 below the rails, a hard knee at them */
inline double
rail_limit (double v, double rail)
{
	double const t  = fabs (v) / rail;
	double const t2 = t * t;
	double const t4 = t2 * t2;
	return v / pow (1.0 + t4 * t4, 0.125);
}

/** Integral of t / (1 + t^8)^(1/8), a table with cubic interpolation */
struct RailTable {
	static constexpr int size = 4096;

	double g[size + 1];
	double f[size + 1];

	static constexpr double max  = 8.0;
	static constexpr double step = max / size;

	static double value (double t) { return t / pow (1.0 + pow (t, 8.0), 0.125); }

	RailTable ()
	{
		for (int i = 0; i <= size; ++i) {
			f[i] = value (i * step);
		}
		g[0] = 0;
		for (int i = 0; i < size; ++i) {
			double       acc = 0;
			double const h   = step / 16.0;
			for (int k = 0; k < 16; ++k) {
				double const a = i * step + k * h;
				acc += h / 6.0 * (value (a) + 4.0 * value (a + 0.5 * h) + value (a + h));
			}
			g[i + 1] = g[i] + acc;
		}
	}

	double integral (double t) const
	{
		if (!(t < max)) {
			return g[size] + (t - max);
		}
		double const u  = t / step;
		int const    i  = std::min ((int)u, size - 1);
		double const s  = u - i;
		double const s2 = s * s;
		double const s3 = s2 * s;
		return (2.0 * s3 - 3.0 * s2 + 1.0) * g[i] + (s3 - 2.0 * s2 + s) * step * f[i] + (-2.0 * s3 + 3.0 * s2) * g[i + 1] + (s3 - s2) * step * f[i + 1];
	}

	static RailTable const& get ()
	{
		static RailTable const t;
		return t;
	}
};

/** One stage y = f(x) with the antiderivative F and a slope for small signals.
 *
 *  Only what differs from a straight line is averaged; the line goes through an
 *  allpass with the same delay, so that clean sound keeps its treble. */
struct Residual {
	double x1 = 0, f1 = 0, r1 = 0, apx = 0, apy = 0;
	bool   primed = false;

	double step (double x, double f, double F, double slope, bool on)
	{
		double const lin_in = slope * x;
		if (!primed) {
			apx = apy = lin_in;
		}
		double const lin = (1.0 / 3.0) * (lin_in - apy) + apx;
		apx              = lin_in;
		apy              = lin;

		double const r      = f - lin_in;
		double const fr     = F - 0.5 * slope * x * x;
		double       result = lin + r;
		if (on && primed) {
			double const dx = x - x1;
			if (fabs (dx) > 1.0e-5) {
				double       mean = (fr - f1) / dx;
				double const lo   = std::min (r, r1);
				double const hi   = std::max (r, r1);
				double const tol  = (hi - lo) + 1.0e-6 * (1.0 + fabs (r));
				if (!(mean >= lo - tol && mean <= hi + tol)) {
					mean = r;
				}
				double const c  = fabs (x) > 1.0e-9 ? 1.0 - f / lin_in : 0.0;
				double const c2 = c * c;
				double const c4 = c2 * c2;
				double const c8 = c4 * c4;
				double const k8 = 6.561e-5; /* 0.3^8 */
				double const w  = c8 / (c8 + k8);
				result          = lin + mean + w * (0.5 * slope * (x + x1) - lin);
			}
		}
		x1     = x;
		f1     = fr;
		r1     = r;
		primed = true;
		return result;
	}
};

/** A transistor leg: solves w + kappa (e^w - 1) = v, returns e^w */
inline double
solve_leg (double v, double kappa)
{
	double w = v >= 0 ? (kappa > 1e-9 ? std::min (v, log1p (v / kappa)) : v) : 0.0;
	for (int i = 0; i < 6; ++i) {
		w              = std::min (w, 20.0);
		double const e = exp (w);
		w -= (w + kappa * (e - 1.0) - v) / (1.0 + kappa * e);
	}
	return exp (std::min (w, 20.0));
}

inline double
leg_f (double i, double kappa)
{
	return i + 0.5 * kappa * i * i;
}

/** A gain stage in its feedback loop: y = h (x - beta y) */
inline double
solve_loop (double x, double beta, double a0, double kappa, double& y)
{
	double const v_s = 20.0;
	for (int i = 0; i < 5; ++i) {
		double const cur  = solve_leg ((x - beta * y) * v_s, kappa);
		double const h    = a0 * (cur - 1.0) / v_s;
		double const dh   = a0 * cur / (1.0 + kappa * cur);
		double const step = (y - h) / (1.0 + beta * dh);
		y -= std::min (std::max (step, -2.0), 2.0);
	}
	y = std::min (std::max (y, -8.0), 8.0);
	return y;
}

/** One channel of the engine "Standard" */
class StandardPreamp
{
public:
	void setup (int kind, double rate)
	{
		_kind = kind;
		_dc_a = 1.0 - exp (-2.0 * M_PI * 1.5 / rate);
		RailTable::get ();
	}

	void clear ()
	{
		for (auto& r : _r) {
			r = Residual ();
		}
		_y1 = _y2 = _dc1 = _dc2 = 0;
		_prev                   = -1;
	}

	double process (double in, double g)
	{
		/* the antiderivatives hold while the gain does */
		bool const on = fabs (g - _prev) <= 1.0e-6 * g;
		_prev         = g;

		switch (_kind) {
			case Brit:
				return brit (in, g, on);
			case NType:
				return ntype (in, g, on);
			case FSF:
				return fsf (in * g, on);
			default: {
				double const x = in * g;
				return _r[0].step (x, tanh (1.4 * x) / 1.4 + 0.03 * x * fabs (x),
				                   log_cosh (1.4 * x) / (1.4 * 1.4) + 0.01 * x * x * fabs (x), 1.0, on);
			}
		}
	}

private:
	static double rail_f (double v, double rail) { return rail * rail * RailTable::get ().integral (fabs (v) / rail); }

	double rail (int stage, double v, double limit, bool on) { return _r[stage].step (v, rail_limit (v, limit), rail_f (v, limit), 1.0, on); }

	/** balanced transistor input and op-amp stages */
	double brit (double in, double g, bool on)
	{
		double const open     = 20.0;
		double const mismatch = 0.0015;
		double const clip     = 1.2;
		double const gain     = std::max (g, 1.0);
		double const g1       = std::min (pow (gain, 0.7), open);
		double const kappa    = open / g1 - 1.0;
		double const v        = in * std::min (g, 1.0) * open;
		double const a        = solve_leg (v, kappa);
		double const b        = solve_leg (-v, kappa);
		double const o1       = _r[0].step (v, 0.5 * ((1.0 + mismatch) * a - b - mismatch),
		                                    0.5 * ((1.0 + mismatch) * leg_f (a, kappa) + leg_f (b, kappa) - mismatch * v),
		                                    0.5 * (2.0 + mismatch) / (1.0 + kappa), on);
		return rail (2, gain / g1 * rail (1, o1, clip, on), clip, on);
	}

	/** transistor feedback stages between two transformers */
	double ntype (double in, double g, bool on)
	{
		double const a0_gain = 300, k_gain = 0.5, a0_drv = 60, k_drv = 2;
		double const aeff_gain = a0_gain / (1.0 + k_gain);
		double const aeff_drv  = a0_drv / (1.0 + k_drv);
		double const gain      = std::min (std::max (g, 1.0), 0.9 * aeff_gain);
		double const x         = in * std::min (g, 1.0);

		double const v  = _r[0].step (x, core_saturate (x, 2.0), core_saturate_f (x, 2.0), 1.0, on);
		double       y1 = solve_loop (v, 1.0 / gain - 1.0 / aeff_gain, a0_gain, k_gain, _y1);
		y1              = rail (1, y1, y1 >= 0 ? 1.5 : 1.1, on);
		_dc1 += _dc_a * (y1 - _dc1);
		y1 -= _dc1;
		double y2 = solve_loop (y1, 1.0 - 1.0 / aeff_drv, a0_drv, k_drv, _y2);
		y2        = rail (2, y2, y2 >= 0 ? 1.6 : 1.3, on);
		_dc2 += _dc_a * (y2 - _dc2);
		y2 -= _dc2;
		return _r[3].step (y2, core_saturate (y2, 2.5), core_saturate_f (y2, 2.5), 1.0, on);
	}

	/** input and output transformers */
	double fsf (double s, bool on)
	{
		double const w1 = 0.62, k1 = 1.15, w2 = 0.38, k2 = 2.2;
		double const norm = w1 * k1 + w2 * k2;
		double const asym = 0.06, drive = 1.35, out_asym = 0.08;
		double const y = _r[0].step (s, (w1 * tanh (k1 * s) + w2 * tanh (k2 * s)) / norm + asym * s * s,
		                             (w1 * log_cosh (k1 * s) / k1 + w2 * log_cosh (k2 * s) / k2) / norm + asym * s * s * s / 3.0, 1.0, on);
		return _r[1].step (y, tanh (drive * y) / drive + out_asym * y * fabs (y),
		                   log_cosh (drive * y) / (drive * drive) + out_asym * y * y * fabs (y) / 3.0, 1.0, on);
	}

	int      _kind = Brit;
	double   _dc_a = 0;
	Residual _r[4];
	double   _prev = -1;
	double   _y1 = 0, _y2 = 0, _dc1 = 0, _dc2 = 0;
};

/* ****************************************************************************
 * engine "Circuit": transformer, stage, coupling, stage, transformer and a
 * linear response, with parameters fitted to the full circuits
 */

struct Model {
	double p[16];
	double weights[10];
};

Model const models[4] = {
	{ { 3.463562006046425, -4.8283137373023015, 0.10749537422501478, 1.222015796619517,
	    4.042326842915957, -0.00018596908952878133, 2.1563044392745074, 3.3446252928485567,
	    0.002946751286836913, 0.10000000006635328, -2.3025850929940455, 0.0,
	    -6.907755268982137, 0.8, 1.5, -3.912023005428146 },
	  { -0.05102701470024714, 1.0147285960960135, 0.04071772676604607, -0.0059189324142149774,
	    0.002480735087277913, -0.0020380267175612505, 0.004360135757332908, -0.01773995383793982,
	    0.08425314770603307, -0.3134774234202374 } },
	{ { 9.296266809838045, -4.826124501314295, 1.6936183079101188, 9.744321843415099,
	    1.5889805217575619, 0.11219039577148793, 1.189376657635726, 5.543940791630054,
	    0.35857835923044346, 2.59527380003121, -0.010172390356011363, -0.9494497880474321,
	    7.818679421331468, 1.0110401510333806, 2.1422176447657595, -2.302585092994046 },
	  { -1.8843530577138612, 1.2927099998502976, -0.40943183105429837, 0.0027759455253449764,
	    -0.010824865052649636, 0.023944680997115157, -0.08946435544690846, 0.4704289016975169,
	    2.5367318143239634, -2.710999603139211 } },
	{ { 1.9614899944826065, -0.002446596048921279, 1.8561247328110924, 34.690017887217046,
	    1.676872054478479, 0.0023911299912997563, 1.07, 20.0,
	    -3.683783174979194e-5, 0.2039157373715844, -3.758017980550431, -0.9917562736465575,
	    -6.907755268982137, 0.8, 1.5, -3.912023005428146 },
	  { 1.3627500197009728, -0.35611127079856253, -0.0069700486636494145, 0.0010904593692582162,
	    0.0019987915469679572, -0.005233895119183557, 0.023123884508892554, -0.4446134271664043,
	    -0.27037431958792046, -0.0473031485362593 } },
	{ { 9.250194871526581, -2.9815306756814453, 3.1945180386784315, 3.216216429898507,
	    5.295831151192965, -0.00019668326021138327, 1.5134463855107465, 7.909167899622656,
	    4.8318757947696245e-5, 0.10000000000124405, -5.696748973773985, -0.12942979731729198,
	    -6.907755268982137, 0.8, 1.5, -3.912023005428146 },
	  { 0.27975041596629024, 0.6479991230820608, 0.07062519365360567, 0.001938130397854775,
	    0.00014124292583202525, -0.0010931062654800352, 0.0041586752169487625, -0.01972849469295745,
	    0.09826330626178553, -0.37213236771910446 } },
};

double const response_poles[10] = { 0.3, 2.0, 15.0, 60.0, 250.0, 1000.0, 4000.0, 12000.0, 30000.0, 80000.0 };

int const curve_size = 2049;

/** A function in a table that is finer around zero, cubic interpolation */
struct Curve {
	Doubles v;
	double  limit = 0, warped_limit = 0, scale = 0;

	template <typename F>
	void build (double extent, F const& f)
	{
		limit        = extent;
		warped_limit = extent / (1.0 + extent);
		scale        = (curve_size - 1) / (2.0 * warped_limit);
		v.resize (curve_size);
		for (int i = 0; i < curve_size; ++i) {
			double const u = -warped_limit + i / scale;
			v[i]           = f (u / (1.0 - fabs (u)));
		}
	}

	double lookup (double x) const
	{
		double const u   = x / (1.0 + fabs (x));
		double const pos = std::min (std::max ((u + warped_limit) * scale, 0.0), curve_size - 1.0);
		int const    i   = std::min ((int)pos, curve_size - 2);
		double const t   = pos - i;
		if (i == 0) {
			return v[i] + t * (v[i + 1] - v[i]);
		}
		if (i == curve_size - 2) {
			return v[i] + t * (v[i + 1] - v[i]);
		}
		double const a = v[i - 1], b = v[i], c = v[i + 1], d = v[i + 2];
		return b + 0.5 * t * (c - a + t * (2.0 * a - 5.0 * b + 4.0 * c - d + t * (3.0 * (b - c) + d - a)));
	}
};

/** The same with straight lines between the points, and their integral */
struct IntegratedCurve {
	Doubles knots, values, integrals, slopes;
	double  limit = 0, warp_limit = 0, scale = 0;

	struct Point {
		double value = 0, integral = 0;
		int    segment = 0;
	};

	template <typename F>
	void build (double extent, F const& f)
	{
		int const n = curve_size, center = (n - 1) / 2;
		limit      = extent;
		warp_limit = extent / (1.0 + extent);
		scale      = (n - 1) / (2.0 * warp_limit);
		knots.resize (n);
		values.resize (n);
		integrals.resize (n);
		slopes.resize (n - 1);
		for (int i = 0; i < n; ++i) {
			double const u = (i - center) / scale;
			knots[i]       = u / (1.0 - fabs (u));
			values[i]      = f (knots[i]);
		}
		knots[0]     = -extent;
		knots[n - 1] = extent;
		for (int i = 0; i < n - 1; ++i) {
			slopes[i] = (values[i + 1] - values[i]) / (knots[i + 1] - knots[i]);
		}
		integrals[center] = 0;
		for (int i = center + 1; i < n; ++i) {
			integrals[i] = integrals[i - 1] + 0.5 * (values[i - 1] + values[i]) * (knots[i] - knots[i - 1]);
		}
		for (int i = center - 1; i >= 0; --i) {
			integrals[i] = integrals[i + 1] - 0.5 * (values[i] + values[i + 1]) * (knots[i + 1] - knots[i]);
		}
	}

	Point evaluate (double x) const
	{
		int const last = curve_size - 1;
		Point     p;
		if (x <= -limit) {
			p.value    = values[0];
			p.integral = integrals[0] + (x + limit) * values[0];
			p.segment  = -1;
		} else if (x >= limit) {
			p.value    = values[last];
			p.integral = integrals[last] + (x - limit) * values[last];
			p.segment  = last;
		} else {
			double const u  = x / (1.0 + fabs (x));
			int const    i  = std::min (std::max ((int)((u + warp_limit) * scale), 0), last - 1);
			double const dx = x - knots[i];
			p.value         = values[i] + dx * slopes[i];
			p.integral      = integrals[i] + dx * (values[i] + 0.5 * dx * slopes[i]);
			p.segment       = i;
		}
		return p;
	}
};

/** Averages over an IntegratedCurve, but not the straight way through */
struct CurveADAA {
	bool                   ready    = false;
	double                 previous = 0;
	IntegratedCurve::Point cached;

	double process (double in, IntegratedCurve const& c)
	{
		IntegratedCurve::Point const cur = c.evaluate (in);
		if (!ready) {
			previous = in;
			cached   = cur;
			ready    = true;
			return cur.value;
		}
		double const                 old   = previous;
		IntegratedCurve::Point const prior = cached;
		previous                           = in;
		cached                             = cur;
		double const delta                 = in - old;
		double       average;
		if (cur.segment == prior.segment) {
			average = 0.5 * cur.value + 0.5 * prior.value;
		} else if (fabs (delta) < 1e-5 * std::max (1.0, std::max (fabs (in), fabs (old)))) {
			average = c.evaluate (0.5 * in + 0.5 * old).value;
		} else {
			average = (cur.integral - prior.integral) / delta;
		}
		return std::min (std::max (average + 0.5 * delta, 4.0 * c.values.front ()), 4.0 * c.values.back ());
	}
};

struct Clip {
	Curve           curve;
	IntegratedCurve integrated;
	double          rail = 1, order = 1, bias = 0, offset = 0, slope = 1;

	double exact (double x) const
	{
		double const v = x + rail * bias;
		double const t = fabs (v / rail);
		double const c = t > 1e6 ? copysign (rail, v) : v / pow (1.0 + pow (t, 2.0 * order), 1.0 / (2.0 * order));
		return (c - offset) / slope;
	}

	void build (double r, double o, double b, bool antialias)
	{
		rail  = r;
		order = o;
		bias  = b;

		double const s = 1.0 + pow (fabs (b), 2.0 * o);
		offset         = r * b / pow (s, 1.0 / (2.0 * o));
		slope          = pow (s, -1.0 - 1.0 / (2.0 * o));
		auto f         = [this] (double x) { return exact (x); };
		curve.build (64.0, f);
		if (antialias) {
			integrated.build (64.0, f);
		}
	}

	double process (double x) const { return fabs (x) < curve.limit ? curve.lookup (x) : exact (x); }
};

struct Transformer {
	Curve  inverse;
	double a = 0, b = 0, positive = 0, negative = 0, tail_slope = 1;

	void build (double rate, double hz, double flux, double r, double dc)
	{
		double const origin = tanh (dc);
		double const slope  = r + (1.0 - r) * (1.0 - origin * origin);

		a          = M_PI * hz / rate;
		b          = 0.5 / (rate * flux);
		tail_slope = r / slope + a;
		positive   = (1.0 - r) * (1.0 - origin) / slope;
		negative   = (1.0 - r) * (-1.0 - origin) / slope;
		inverse.build (8.0, [&] (double w) {
			if (w == 0) {
				return 0.0;
			}
			double lo = (w - positive) / tail_slope - 1.0;
			double hi = (w - negative) / tail_slope + 1.0;
			for (int i = 0; i < 55; ++i) {
				double const q = 0.5 * (lo + hi);
				if ((r * q + (1.0 - r) * (tanh (q + dc) - origin)) / slope + a * q < w) {
					lo = q;
				} else {
					hi = q;
				}
			}
			return 0.5 * (lo + hi);
		});
	}

	double process (double in, double& state) const
	{
		double const w   = state + b * in;
		double const q   = fabs (w) < inverse.limit ? inverse.lookup (w) : (w - (w > 0 ? positive : negative)) / tail_slope;
		double const out = in - (a / b) * q;
		state += 2.0 * b * out;
		return out;
	}
};

inline double
highpass (double x, double& state, double g)
{
	double const v   = (x - state) * g;
	double const low = v + state;
	state            = low + v;
	return x - low;
}

/** What a model needs at one rate, for all instances */
struct Coefficients {
	bool        cores;  ///< the transformers saturate
	bool        charge; ///< the second stage loads the coupling
	bool        antialias;
	double      threshold, gate;
	Clip        first, second;
	Transformer input, output;
	double      input_g, coupling_g, output_g, coupling_a, coupling_d, release;
	double      response_g[10];
	double      weights[10];

	Coefficients (int model, double rate, bool aa)
	{
		double const* const p  = models[model].p;
		auto                hp = [rate] (double hz) {
                        double const t = M_PI * hz / rate;
                        return t / (1.0 + t);
		};
		cores     = model != 0;
		charge    = model == 1;
		antialias = aa;
		threshold = charge ? p[13] : 1.0;
		gate      = charge ? p[14] : 1.5;
		first.build (p[3], p[4], p[5], aa);
		second.build (p[6], p[7], p[8], aa);
		if (cores) {
			input.build (rate, p[0], exp (p[1]), 0.05, 0.0);
			output.build (rate, p[9], exp (p[10]), model == 1 ? 0.075 : 0.1, p[11]);
		}
		input_g    = hp (p[0]);
		coupling_g = hp (p[2]);
		output_g   = hp (p[9]);
		coupling_a = M_PI * p[2] / rate;
		coupling_d = charge ? M_PI * exp (p[12]) / rate : 0.0;
		release    = exp (-1.0 / (rate * (charge ? exp (p[15]) : 0.02)));
		for (int i = 0; i < 10; ++i) {
			response_g[i] = hp (response_poles[i]);
			weights[i]    = models[model].weights[i];
		}
	}

	static Coefficients const& get (int kind, double session_rate, int factor)
	{
		typedef std::pair<double, std::pair<int, int>>                       Key;
		static std::mutex                                                   lock;
		static std::map<Key, std::unique_ptr<Coefficients const>>           all;
		std::lock_guard<std::mutex>                                         lm (lock);
		std::unique_ptr<Coefficients const>& c = all[Key (session_rate, std::make_pair (kind, factor))];
		if (!c) {
			c.reset (new Coefficients (kind - 1, session_rate * factor, factor == 1));
		}
		return *c;
	}
};

/** One channel of the engine "Circuit" */
class ReducedPreamp
{
public:
	void setup (Coefficients const& c) { _c = &c; }

	void clear ()
	{
		_in = _coupling = _out = _env = 0;
		std::fill (_response, _response + 10, 0);
		_first.ready = _second.ready = false;
	}

	double process (double x)
	{
		Coefficients const& c = *_c;
		double              v = c.cores ? c.input.process (x, _in) : highpass (x, _in, c.input_g);
		v                     = c.antialias ? _first.process (v, c.first.integrated) : c.first.process (v);
		if (c.charge) {
			_env              = std::max (fabs (x), _env * c.release);
			double const gate = std::min (std::max ((_env - c.gate) / c.gate, 0.0), 1.0);
			double const d    = c.coupling_d * gate * gate * (3.0 - 2.0 * gate);
			double const rhs  = v - _coupling;
			double const a    = 1.0 + c.coupling_a;
			double       y    = rhs / a;
			if (y > c.threshold) {
				double const delta = rhs - a * c.threshold;
				y                  = c.threshold + 2.0 * delta / (a + sqrt (a * a + 4.0 * d * delta));
			}
			_coupling = 2.0 * (v - y) - _coupling;
			v         = y;
		} else {
			v = highpass (v, _coupling, c.coupling_g);
		}
		v          = c.antialias ? _second.process (v, c.second.integrated) : c.second.process (v);
		v          = c.cores ? c.output.process (v, _out) : highpass (v, _out, c.output_g);
		double sum = 0;
		for (int i = 0; i < 10; ++i) {
			sum += c.weights[i] * highpass (v, _response[i], c.response_g[i]);
		}
		return sum;
	}

private:
	Coefficients const* _c = 0;
	CurveADAA           _first, _second;
	double              _in = 0, _coupling = 0, _out = 0, _env = 0;
	double              _response[10];
};

/* ****************************************************************************
 * engine "Circuit HQ"
 */

/** Butterworth, 8th order */
struct Lowpass8 {
	double b0[4], b1[4], a1[4], a2[4], z1[4], z2[4];

	void design (double fs, double fc)
	{
		static double const q[4] = { 0.50979558, 0.60134489, 0.89997622, 2.56291545 };
		double const        w0   = 2.0 * M_PI * std::min (fc, 0.49 * fs) / fs;
		double const        cw = cos (w0), sw = sin (w0);
		for (int i = 0; i < 4; ++i) {
			double const al = sw / (2.0 * q[i]);
			double const a0 = 1.0 + al;
			b0[i]           = (1.0 - cw) * 0.5 / a0;
			b1[i]           = (1.0 - cw) / a0;
			a1[i]           = -2.0 * cw / a0;
			a2[i]           = (1.0 - al) / a0;
			z1[i] = z2[i] = 0;
		}
	}
	double process (double x)
	{
		for (int i = 0; i < 4; ++i) {
			double const y = b0[i] * x + z1[i];
			z1[i]          = b1[i] * x - a1[i] * y + z2[i];
			z2[i]          = b0[i] * x - a2[i] * y;
			x              = y;
		}
		return x;
	}
};

/** One channel of the engine "Circuit HQ". The circuit runs at some 96 kHz,
 *  with filters around it when that is not the rate of the oversampling. */
class CircuitPreamp
{
public:
	/** @return false if there is no such circuit */
	bool setup (int kind, double rate)
	{
		Circuit const* const c = Circuit::get (kind);
		if (!c) {
			return false;
		}
		_circuit.reset (c->clone ());
		_rate  = rate;
		_decim = std::max (1, (int)rint (rate / Circuit::rate));
		return true;
	}

	void clear ()
	{
		double const internal = _rate / _decim;
		_circuit->restore_dc_at (internal);
		_down.design (_rate, 0.4 * internal);
		_up.design (_rate, 0.4 * internal);
		_last_gain = 0;
		_phase     = 0;
	}

	double process (double in, double g)
	{
		double const x = in * std::min (g, 1.0);
		if (_decim == 1) {
			return step (x, g);
		}
		double const xf = _down.process (x);
		double       up = 0;
		if (_phase == 0) {
			up = step (xf, g) * _decim;
		}
		if (++_phase >= _decim) {
			_phase = 0;
		}
		return _up.process (up);
	}

private:
	/** the circuit gives what gain it can, the rest is applied to its input */
	double step (double x, double g)
	{
		double const gain = std::max (g, 1.0);
		double const cg   = std::min (gain, _circuit->max_gain ());
		if (fabs (cg - _last_gain) > 1e-4 * _last_gain) {
			_circuit->set_gain (cg);
			_last_gain = cg;
		}
		double const y = _circuit->process (x * (gain / cg));
		if (!std::isfinite (y)) {
			_circuit->restore_dc ();
			_last_gain = 0;
			return 0;
		}
		return y;
	}

	std::unique_ptr<Circuit> _circuit;
	Lowpass8                 _down, _up;
	double                   _rate      = 0;
	double                   _last_gain = 0;
	int                      _decim     = 1;
	int                      _phase     = 0;
};

} // namespace

/* ****************************************************************************
 * all of it
 */

uint32_t
ARDOUR::ArtesaPrevio::latency (double sample_rate, int factor, bool linear)
{
	int const stages = factor >= 8 ? 3 : factor >= 4 ? 2 : factor >= 2 ? 1 : 0;
	return stages ? Filters::get (sample_rate).delay[stages - 1][linear] : 0;
}

struct Core::Impl {
	Setup          setup;
	double         rate; ///< with oversampling
	int            factor;
	Rate           wet[2], dry[2];
	StandardPreamp standard[2];
	ReducedPreamp  reduced[2];
	CircuitPreamp  circuit[2];
	bool           invert;

	/* the gain, in small steps */
	float drive;
	float target;
	float coef;
	float ratio;
	int   left;

	float next_drive ()
	{
		if (setup.engine == Reduced) {
			/* in 20 ms, a constant ratio */
			if (left == 0) {
				return target;
			}
			drive = --left > 0 ? drive * ratio : target;
		} else {
			drive += (target - drive) * coef;
		}
		return drive;
	}

	void set_target (float t)
	{
		if (t == target) {
			return;
		}
		target = t;
		left   = rate * .02;
		ratio  = exp ((logf (t) - logf (drive)) / left);
	}
};

Core::Core (double sample_rate, Setup const& s)
	: _p (new Impl)
{
	_p->setup  = s;
	_p->factor = s.factor ();
	_p->rate   = sample_rate * _p->factor;
	_p->coef   = 1.f - (float)exp (-1.0 / (_p->rate * 0.04)); /* single precision, as in Previo */

	if (_p->factor > 1) {
		Filters const& f = Filters::get (sample_rate);
		for (int c = 0; c < 2; ++c) {
			_p->wet[c].setup (f, _p->factor, s.linear);
			_p->dry[c].setup (f, _p->factor, s.linear);
		}
	}
	for (int c = 0; c < 2; ++c) {
		if (s.engine == CircuitHQ && !_p->circuit[c].setup (s.kind, _p->rate)) {
			_p->setup.engine = Standard; /* does not happen */
		}
		_p->standard[c].setup (s.kind, _p->rate);
		if (s.engine == Reduced) {
			_p->reduced[c].setup (Coefficients::get (s.kind, sample_rate, _p->factor));
		}
	}
	/* this circuit inverts. Previo does not, dry/wet and delta need that. */
	_p->invert = s.kind == NType && _p->setup.engine != Standard;
	reset (0);
}

Core::~Core ()
{
}

Setup const&
Core::setup () const
{
	return _p->setup;
}

void
Core::reset (float drive_db)
{
	_p->drive = _p->target = powf (10.f, drive_db * .05f);
	_p->left               = 0;
	_p->ratio              = 1;
	for (int c = 0; c < 2; ++c) {
		_p->wet[c].clear ();
		_p->dry[c].clear ();
		if (_p->setup.engine == CircuitHQ) {
			_p->circuit[c].clear ();
		} else if (_p->setup.engine == Reduced) {
			_p->reduced[c].clear ();
		} else {
			_p->standard[c].clear ();
		}
	}
}

void
Core::run (float* const* wet, float* const* dry, uint32_t n_channels, uint32_t n, float drive_db)
{
	Impl&     p    = *_p;
	int const over = p.factor;
	float*    x[2] = { wet[0], n_channels > 1 ? wet[1] : 0 };

	p.set_target (powf (10.f, drive_db * .05f));

	if (over > 1) {
		for (uint32_t c = 0; c < n_channels; ++c) {
			x[c] = p.wet[c].up (wet[c], n);
			p.dry[c].up (dry[c], n);
			p.dry[c].down (dry[c], n);
		}
	}

	float const    sign = p.invert ? -1.f : 1.f;
	uint32_t const m    = n * over;
	for (uint32_t i = 0; i < m; ++i) {
		double const g = p.next_drive ();
		for (uint32_t c = 0; c < n_channels; ++c) {
			double const in = x[c][i];
			double       y;
			switch (p.setup.engine) {
				case CircuitHQ:
					y = p.circuit[c].process (in, g);
					break;
				case Reduced:
					y = p.reduced[c].process (in * g);
					break;
				default:
					y = p.standard[c].process (in, g);
					break;
			}
			x[c][i] = sign * (float)y;
		}
	}

	if (over > 1) {
		for (uint32_t c = 0; c < n_channels; ++c) {
			p.wet[c].down (wet[c], n);
		}
	}
}
