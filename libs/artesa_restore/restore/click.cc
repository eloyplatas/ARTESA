/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

/* De-click / de-pop and de-crackle.
 *
 * Detection: block-wise autoregressive model; a sample is suspect when both
 * the forward and the backward prediction errors exceed K times their robust
 * (MAD) spread. Using both errors pins down where the corruption is, instead
 * of the p samples the forward error alone smears it over.
 *
 * Transient protection: a click does not change the level of what follows;
 * a drum hit does. Events followed by a sustained rise of the envelope are
 * left alone.
 *
 * Repair: least-squares AR interpolation (Janssen 1986; Godsill & Rayner
 * 1998), solved exactly with a banded Cholesky factorisation. */

#include <cmath>

#include "restore/dsp_util.h"
#include "restore/fft.h"

using namespace ArtesaRestore;
using namespace ArtesaRestore::Util;

namespace {

struct Span {
	size_t s, e; /* [s, e) */
};

struct DetectOpts {
	double K;
	size_t block;
	int    p;
	size_t maxlen;
	bool   protect;
	double rate;
};

double
rms (std::vector<float> const& x, size_t s, size_t e)
{
	if (e <= s) {
		return 0;
	}
	double a = 0;
	for (size_t i = s; i < e; ++i) {
		a += (double)x[i] * x[i];
	}
	return sqrt (a / (double)(e - s));
}

size_t
detect (std::vector<float> const& x, DetectOpts const& o, std::vector<Span>& out, size_t& protected_count)
{
	size_t const N = x.size ();
	int const p = o.p;
	if (N < (size_t)(4 * p + 16)) {
		return 0;
	}
	std::vector<uint8_t> flag (N, 0);
	std::vector<float> w = hann (o.block * 2);
	std::vector<float> buf (o.block * 2);
	std::vector<double> r, a;
	std::vector<double> ef, eb, tmp, pf, pb;
	size_t const W = std::max<size_t> (32, (size_t)(0.003 * o.rate)); /* local level window */
	size_t const G = o.maxlen + 2;                                    /* guard around the event */
	size_t const marg = W + G + 1;

	for (size_t bs = 0; bs < N; bs += o.block) {
		size_t const be = std::min (N, bs + o.block);
		size_t const ws = bs > o.block / 2 ? bs - o.block / 2 : 0;
		size_t const we = std::min (N, ws + o.block * 2);
		size_t const wn = we - ws;
		for (size_t i = 0; i < wn; ++i) {
			buf[i] = x[ws + i] * w[i * (o.block * 2) / std::max<size_t> (1, wn)];
		}
		autocorr (buf.data (), wn, p, r);
		if (r[0] < 1e-18) {
			continue; /* digital silence */
		}
		levinson (r, p, a);

		/* residuals over the block plus a margin for the local level */
		size_t const xs = bs > marg ? bs - marg : 0;
		size_t const xe = std::min (N, be + marg);
		size_t const xn = xe - xs;
		ef.assign (xn, 0.0);
		eb.assign (xn, 0.0);
		for (size_t j = 0; j < xn; ++j) {
			size_t n = xs + j;
			if (n >= (size_t)p) {
				double acc = x[n];
				for (int k = 1; k <= p; ++k) {
					acc -= a[k] * x[n - k];
				}
				ef[j] = acc;
			}
			if (n + p < N) {
				double acc = x[n];
				for (int k = 1; k <= p; ++k) {
					acc -= a[k] * x[n + k];
				}
				eb[j] = acc;
			}
		}
		size_t const bn = be - bs;
		size_t const b0 = bs - xs;
		tmp.assign (bn, 0);
		for (size_t j = 0; j < bn; ++j) tmp[j] = fabs (ef[b0 + j]);
		double const sf = 1.4826 * median (tmp) + 1e-12;
		for (size_t j = 0; j < bn; ++j) tmp[j] = fabs (eb[b0 + j]);
		double const sb = 1.4826 * median (tmp) + 1e-12;
		/* prefix sums of squared residuals for the local level */
		pf.assign (xn + 1, 0.0);
		pb.assign (xn + 1, 0.0);
		for (size_t j = 0; j < xn; ++j) {
			pf[j + 1] = pf[j] + ef[j] * ef[j];
			pb[j + 1] = pb[j] + eb[j] * eb[j];
		}
		auto local = [&] (std::vector<double> const& pre, size_t j) {
			/* mean over [j-W, j-g) and (j+g, j+W] */
			size_t l0 = j > W ? j - W : 0, l1 = j > G ? j - G : 0;
			size_t r0 = std::min (xn, j + G + 1), r1 = std::min (xn, j + W + 1);
			double sum = 0, cnt = 0;
			if (l1 > l0) { sum += pre[l1] - pre[l0]; cnt += (double)(l1 - l0); }
			if (r1 > r0) { sum += pre[r1] - pre[r0]; cnt += (double)(r1 - r0); }
			return cnt > 0 ? sqrt (sum / cnt) : 0.0;
		};
		for (size_t j = 0; j < bn; ++j) {
			size_t const jj = b0 + j;
			double const f = fabs (ef[jj]), b = fabs (eb[jj]);
			double const lf = local (pf, jj), lb = local (pb, jj);

			if (f > o.K * sf && b > o.K * sb && f > o.K * lf && b > o.K * lb) {
				flag[bs + j] |= 1; /* core: both errors high */
			}
			/* weaker evidence, used to find where the event starts/ends:
			 * the forward error can't rise before it, the backward error
			 * can't stay high after it */
			double const Kl = 0.5 * o.K;
			if (f > Kl * std::max (sf, lf)) flag[bs + j] |= 2;
			if (b > Kl * std::max (sb, lb)) flag[bs + j] |= 4;
		}
	}

	/* group flagged samples (gaps up to 3 samples) into spans */
	std::vector<Span> raw;
	for (size_t i = 0; i < N;) {
		if (!(flag[i] & 1)) {
			++i;
			continue;
		}
		size_t s = i, e = i + 1, j = i + 1;
		while (j < N && j <= e + 3) {
			if (flag[j] & 1) {
				e = j + 1;
			}
			++j;
		}
		i = e;
		/* extend to where the forward error first rises / backward error last falls */
		size_t lim = o.maxlen;
		while (s > 0 && (flag[s - 1] & 2) && lim--) {
			--s;
		}
		lim = o.maxlen;
		while (e < N && (flag[e] & 4) && lim--) {
			++e;
		}
		i = std::max (i, e);
		size_t const pad = std::max<size_t> (2, (size_t)(o.rate / 12000.0));
		raw.push_back (Span{ s > pad ? s - pad : 0, std::min (N, e + pad) });
	}
	/* a smooth bump (longer click, pop) only shows at its edges: join
	 * events close enough to be one */
	std::vector<Span> joined;
	for (auto const& sp : raw) {
		if (!joined.empty () && sp.s <= joined.back ().e + o.maxlen / 2 && sp.e - joined.back ().s <= o.maxlen) {
			joined.back ().e = std::max (joined.back ().e, sp.e);
		} else {
			joined.push_back (sp);
		}
	}

	size_t found = 0;
	size_t const pre = (size_t)(0.030 * o.rate), gap = (size_t)(0.002 * o.rate);
	for (auto const& sp : joined) {
		size_t const s = sp.s, e = sp.e;
		if (e - s > o.maxlen) {
			continue; /* too long for a click: leave it */
		}
		if (o.protect) {
			size_t a0 = s > pre ? s - pre : 0, a1 = s > gap ? s - gap : 0;
			size_t b0 = std::min (N, e + gap), b1 = std::min (N, e + pre);
			double before = rms (x, a0, a1), after = rms (x, b0, b1);
			if (after > 2.0 * before && after > 1e-4) {
				++protected_count;
				continue;
			}
		}
		out.push_back (Span{ s, e });
		++found;
	}
	return found;
}

/** Merge overlapping / touching spans (sorted output). */
std::vector<Span>
merge (std::vector<Span> v)
{
	std::sort (v.begin (), v.end (), [] (Span const& x, Span const& y) { return x.s < y.s; });
	std::vector<Span> out;
	for (auto const& s : v) {
		if (!out.empty () && s.s <= out.back ().e + 2) {
			out.back ().e = std::max (out.back ().e, s.e);
		} else {
			out.push_back (s);
		}
	}
	return out;
}

/** Least-squares AR interpolation of x[s..e). */
void
lsar (std::vector<float>& x, size_t s, size_t e, int p_base)
{
	size_t const N = x.size ();
	size_t const m = e - s;
	if (m == 0) {
		return;
	}
	int p = (int)std::min<size_t> (300, std::max<size_t> ((size_t)p_base, 2 * m));
	size_t const L = std::max<size_t> (1024, 8 * (size_t)p);

	/* AR model from the clean context on both sides */
	std::vector<double> r (p + 1, 0.0), rr;
	std::vector<float> buf;
	auto add_ctx = [&] (size_t a0, size_t a1) {
		if (a1 <= a0 + (size_t)p * 2) {
			return;
		}
		size_t n = a1 - a0;
		std::vector<float> w = hann (n);
		buf.resize (n);
		for (size_t i = 0; i < n; ++i) {
			buf[i] = x[a0 + i] * w[i];
		}
		autocorr (buf.data (), n, p, rr);
		for (int k = 0; k <= p; ++k) {
			r[k] += rr[k];
		}
	};
	add_ctx (s > L ? s - L : 0, s);
	add_ctx (e, std::min (N, e + L));
	if (r[0] < 1e-20) {
		for (size_t i = s; i < e; ++i) {
			x[i] = 0.f;
		}
		return;
	}
	std::vector<double> a;
	levinson (r, p, a);

	/* b = [1, -a1 .. -ap]; Rb(k) = sum b_l b_{l+k} */
	std::vector<double> b (p + 1);
	b[0] = 1;
	for (int k = 1; k <= p; ++k) {
		b[k] = -a[k];
	}
	std::vector<double> Rb (p + 1, 0.0);
	for (int k = 0; k <= p; ++k) {
		for (int l = 0; l + k <= p; ++l) {
			Rb[k] += b[l] * b[l + k];
		}
	}

	/* banded SPD system: M (m x m, half-bandwidth p) * u = rhs */
	int const bw = std::min<int> (p, (int)m - 1);
	std::vector<double> rhs (m, 0.0);
	for (size_t i = 0; i < m; ++i) {
		long const gi = (long)(s + i);
		double acc = 0;
		for (int d = 1; d <= p; ++d) {
			long jl = gi - d - 0; /* known sample left of the gap */
			if (jl < (long)s && jl >= 0 && (long)s - jl <= p) {
				acc += Rb[d] * x[jl];
			}
			long jr = gi + d;
			if (jr >= (long)e && jr < (long)N && jr - (long)(e - 1) <= p) {
				acc += Rb[d] * x[jr];
			}
		}
		rhs[i] = -acc;
	}
	/* L stored as m x (bw+1): Lb[i][k] = L(i, i-k) */
	std::vector<double> Lb (m * (bw + 1), 0.0);
	auto Mij = [&] (size_t i, size_t j) {
		size_t d = i > j ? i - j : j - i;
		return d <= (size_t)p ? Rb[d] + (d == 0 ? 1e-9 * Rb[0] : 0.0) : 0.0;
	};
	for (size_t i = 0; i < m; ++i) {
		size_t const j0 = i > (size_t)bw ? i - bw : 0;
		for (size_t j = j0; j <= i; ++j) {
			double sum = Mij (i, j);
			size_t const k0 = std::max (j0, j > (size_t)bw ? j - bw : 0);
			for (size_t k = k0; k < j; ++k) {
				sum -= Lb[i * (bw + 1) + (i - k)] * Lb[j * (bw + 1) + (j - k)];
			}
			if (j == i) {
				Lb[i * (bw + 1)] = sqrt (std::max (sum, 1e-30));
			} else {
				Lb[i * (bw + 1) + (i - j)] = sum / Lb[j * (bw + 1)];
			}
		}
	}
	/* forward / back substitution */
	std::vector<double> y (m);
	for (size_t i = 0; i < m; ++i) {
		double sum = rhs[i];
		size_t const j0 = i > (size_t)bw ? i - bw : 0;
		for (size_t j = j0; j < i; ++j) {
			sum -= Lb[i * (bw + 1) + (i - j)] * y[j];
		}
		y[i] = sum / Lb[i * (bw + 1)];
	}
	for (size_t i = m; i-- > 0;) {
		double sum = y[i];
		size_t const j1 = std::min (m - 1, i + bw);
		for (size_t j = i + 1; j <= j1; ++j) {
			sum -= Lb[j * (bw + 1) + (j - i)] * y[j];
		}
		y[i] = sum / Lb[i * (bw + 1)];
	}
	for (size_t i = 0; i < m; ++i) {
		x[s + i] = (float)y[i];
	}
}

struct RunResult {
	size_t repaired = 0;
	size_t protected_count = 0;
};

bool
run_impulse (Planar& a, DetectOpts const& o, int passes, bool link, Progress const& prog, RunResult& res)
{
	size_t const nch = a.size ();
	size_t steps = (size_t)passes * nch * 2, step = 0;
	std::vector<std::vector<Span> > done (nch); /* repaired in earlier passes */
	for (int pass = 0; pass < passes; ++pass) {
		std::vector<std::vector<Span> > spans (nch);
		size_t prot = 0;
		for (size_t c = 0; c < nch; ++c) {
			detect (a[c], o, spans[c], prot);
			if (prog && !prog ((double)++step / steps)) {
				return false;
			}
		}
		if (pass == 0) {
			res.protected_count = prot;
		}
		if (link && nch > 1) {
			std::vector<Span> all;
			for (auto const& v : spans) {
				all.insert (all.end (), v.begin (), v.end ());
			}
			all = merge (all);
			for (auto& v : spans) {
				v = all;
			}
		} else {
			for (auto& v : spans) {
				v = merge (v);
			}
		}
		size_t count = 0;
		for (size_t c = 0; c < nch; ++c) {
			/* a leftover next to an earlier repair is the same event:
			 * redo the union from clean context in one go */
			std::vector<Span> todo;
			for (auto const& sp : spans[c]) {
				Span u = sp;
				for (auto const& d : done[c]) {
					if (d.s <= u.e + o.maxlen / 2 && u.s <= d.e + o.maxlen / 2) {
						Span m{ std::min (u.s, d.s), std::max (u.e, d.e) };
						if (m.e - m.s <= o.maxlen + o.maxlen / 2) {
							u = m;
						}
					}
				}
				todo.push_back (u);
			}
			todo = merge (todo);
			for (auto const& sp : todo) {
				lsar (a[c], sp.s, sp.e, o.p);
			}
			done[c].insert (done[c].end (), todo.begin (), todo.end ());
			count = std::max (count, spans[c].size ());
			if (prog && !prog ((double)++step / steps)) {
				return false;
			}
		}
		res.repaired += count;
		if (count == 0) {
			break;
		}
	}
	return true;
}

} // namespace

bool
ArtesaRestore::declick (Planar& a, double rate, ClickParams const& p, Progress const& prog, std::string& report)
{
	DetectOpts o;
	double const sens = std::max (1.0, std::min (10.0, p.sensitivity));
	o.K       = 3.0 + (10.0 - sens);
	o.block   = scaled_pow2 (rate, 2048);
	o.p       = std::max (20, (int)lround (rate / 1500.0));
	o.maxlen  = std::max<size_t> (2, (size_t)(p.max_len_ms * rate / 1000.0));
	o.protect = p.protect_transients;
	o.rate    = rate;
	RunResult res;
	if (!run_impulse (a, o, std::max (1, std::min (4, p.passes)), p.link_channels, prog, res)) {
		return false;
	}
	report = "De-click: " + std::to_string (res.repaired) + " clicks/pops repaired";
	if (p.protect_transients && res.protected_count) {
		report += ", " + std::to_string (res.protected_count) + " transients left alone";
	}
	return true;
}

bool
ArtesaRestore::decrackle (Planar& a, double rate, CrackleParams const& p, Progress const& prog, std::string& report)
{
	DetectOpts o;
	double const sens = std::max (1.0, std::min (10.0, p.sensitivity));
	o.K       = 2.0 + (10.0 - sens) * 0.45;
	o.block   = scaled_pow2 (rate, 1024);
	o.p       = std::max (16, (int)lround (rate / 2000.0));
	o.maxlen  = std::max<size_t> (2, (size_t)(0.0005 * rate));
	o.protect = p.protect_transients;
	o.rate    = rate;
	RunResult res;
	if (!run_impulse (a, o, 2, false, prog, res)) {
		return false;
	}
	report = "De-crackle: " + std::to_string (res.repaired) + " micro-clicks repaired";
	return true;
}
