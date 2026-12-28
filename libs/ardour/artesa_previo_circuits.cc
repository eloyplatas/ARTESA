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

/* Artesa: the circuits of Previo's engine "Circuit HQ".
 *
 * From Previo 0.4 (Eloy Platas), which takes them from HybridEQ:
 * Copyright (c) 2026 Marcos Quirino Deida, MIT License (see README-ARTESA.md).
 */

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <mutex>
#include <vector>

#include "ardour/artesa_previo_circuits.h"

using namespace ARDOUR::ArtesaPrevio;

namespace {

struct NpnModel {
	double is, bf, br, va, cje, cjc;
	double tf;  ///< forward transit time
	bool   pnp; ///< all polarities mirrored
};

double const VT    = 0.02585;
double const V_LIM = 0.95;

inline double
exp_lim (double u, double& d)
{
	if (u < V_LIM) {
		double const e = exp (u / VT);
		d              = e / VT;
		return e;
	}
	static double const e0 = exp (V_LIM / VT);
	d                      = e0 / VT;
	return e0 * (1.0 + (u - V_LIM) / VT);
}

/** Small nonlinear circuit solver: nodal analysis, trapezoidal integration,
 *  Newton iteration for every sample. Node 0 is ground. Everything is allocated
 *  in prepare (). */
class Solver
{
public:
	Solver ()
		: _node_fixed (1, 1)
		, _node_val (1, 0.0)
	{
	}

	int add_node ()
	{
		_node_fixed.push_back (0);
		_node_val.push_back (0.0);
		return _node_fixed.size () - 1;
	}

	int add_fixed_node (double v)
	{
		_node_fixed.push_back (1);
		_node_val.push_back (v);
		return _node_fixed.size () - 1;
	}

	void set_fixed (int node, double v) { _node_val[node] = v; }

	/** @return its index, for set_r () */
	int add_r (int a, int b, double ohm, bool variable)
	{
		_res.push_back ({ a, b, 1.0 / ohm, variable });
		return _res.size () - 1;
	}

	void set_r (int i, double ohm) { _res[i].g = 1.0 / ohm; }

	void add_c (int a, int b, double farad) { _caps.push_back ({ a, b, farad, 0, 0, 0 }); }

	/** with isat > 0 the flux is l_sat i + (l0 - l_sat) isat tanh (i / isat) */
	void add_l (int a, int b, double l0, double l_sat, double isat) { _inds.push_back ({ a, b, l0, l_sat, isat, 0, 0, 0 }); }

	/** v(sa) - v(sb) = n (v(pa) - v(pb)) */
	void add_ideal (int pa, int pb, int sa, int sb, double n) { _idls.push_back ({ pa, pb, sa, sb, n, 0 }); }

	void add_diode (int anode, int cathode, double is, double n) { _dios.push_back ({ anode, cathode, is, n }); }

	/** out: a limited gain (v(p) - v(n)) behind rout */
	void add_buffer (int p, int n, int out, double gain, double vmax, double rout) { _bufs.push_back ({ p, n, out, gain, vmax, 1.0 / rout }); }

	/** input resistance, one pole (gbw, aol), slew limit (V/us), output clip and resistance */
	void add_opamp (int inp, int inn, int out, double gbw, double sr, double aol, double vsw, double rout, double rin)
	{
		double const ci   = 1e-12;
		double const gm   = 6.2831853 * gbw * ci;
		double const imax = sr * 1e6 * ci;
		int const    n1   = add_node ();
		add_r (inp, inn, rin, false);
		_gms.push_back ({ inp, inn, n1, gm, imax });
		add_c (n1, 0, ci);
		add_r (n1, 0, aol / gm, false);
		_leaks.push_back ({ n1, 1.1 * vsw, imax / (1.1 * vsw) });
		add_buffer (n1, 0, out, 1.0, vsw, rout);
	}

	void add_npn (int c, int b, int e, NpnModel const& m)
	{
		_bjts.push_back ({ c, b, e, m, 0, 0 });
		if (m.cje > 0) {
			add_c (b, e, m.cje);
		}
		if (m.cjc > 0) {
			add_c (b, c, m.cjc);
		}
	}

	bool prepare (double sample_rate);

	double sample_rate () const { return _sr; }
	double voltage (int node) const { return v (node); }

	void restore_dc ();
	void restore_dc_at (double sample_rate);
	void step ();

private:
	struct Res { int a, b; double g; bool var; };
	struct Cap { int a, b; double c, v_prev, i_prev, geq; };
	struct Ind { int a, b; double l0, l_sat, isat; int ex; double phi_prev, v_prev; };
	struct Idl { int pa, pb, sa, sb; double n; int ex; };
	struct Dio { int a, c; double is, n; };
	struct Gm { int p, n, node; double gm, imax; };
	struct Leak { int node; double vcl, k; };
	struct Buf { int p, n, out; double gain, vmax, g; };
	struct Bjt { int c, b, e; NpnModel m; double q_prev, iq_prev; };
	struct LinEntry { int row, var; double val; };

	static double flux (Ind const& l, double i)
	{
		return l.isat <= 0 ? l.l0 * i : l.l_sat * i + (l.l0 - l.l_sat) * l.isat * tanh (i / l.isat);
	}
	static double flux_d (Ind const& l, double i)
	{
		if (l.isat <= 0) {
			return l.l0;
		}
		double const t = tanh (i / l.isat);
		return l.l_sat + (l.l0 - l.l_sat) * (1.0 - t * t);
	}

	double v (int node) const
	{
		int const k = _idx[node];
		return k >= 0 ? _x[k] : _node_val[node];
	}
	void add_f (int node, double val)
	{
		int const k = _idx[node];
		if (k >= 0) {
			_f[k] += val;
		}
	}
	void add_j (int row, int col, double val)
	{
		int const r = _idx[row], c = _idx[col];
		if (r >= 0 && c >= 0) {
			_jac[r * _n + _col_pos[c]] += val;
		}
	}
	/* r, c: with "x" they are unknowns, not nodes */
	void add_jxn (int r, int col, double val)
	{
		int const c = _idx[col];
		if (c >= 0) {
			_jac[r * _n + _col_pos[c]] += val;
		}
	}
	void add_jnx (int row, int c, double val)
	{
		int const r = _idx[row];
		if (r >= 0) {
			_jac[r * _n + _col_pos[c]] += val;
		}
	}
	void branch (int a, int b, double i, double g)
	{
		add_f (a, i);
		add_f (b, -i);
		add_j (a, a, g);
		add_j (a, b, -g);
		add_j (b, b, g);
		add_j (b, a, -g);
	}

	void init_history ();
	void stamp_linear ();
	void stamp_ind (Ind const&);
	void stamp_nonlinear ();
	void assemble ();
	void assemble_fast ();
	void assemble_current ();
	void build_linear ();
	void update_const ();
	bool solve_dynamic ();
	bool solve_static ();
	bool solve_linear ();
	void build_symbolic ();
	bool settle (double sample_rate);
	void order_columns ();
	bool newton (int max_it, double tol, double step_lim);

	typedef std::vector<double> Doubles;
	typedef std::vector<int>    Ints;
	typedef std::vector<char>   Flags;

	Flags   _node_fixed;
	Doubles _node_val;
	Ints    _idx;

	std::vector<Res>      _res;
	std::vector<Cap>      _caps;
	std::vector<Ind>      _inds;
	std::vector<Idl>      _idls;
	std::vector<Bjt>      _bjts;
	std::vector<Dio>      _dios;
	std::vector<Gm>       _gms;
	std::vector<Leak>     _leaks;
	std::vector<Buf>      _bufs;
	std::vector<LinEntry> _lin_entries;
	std::vector<LinEntry> _fix_entries;

	Doubles _x_save, _node_prev, _node_target;
	Doubles _x, _x_dc, _f, _dx, _jac, _rhs, _sol, _jac_lin, _bconst;
	Ints    _col_pos, _inv_pos, _rp, _nz_idx, _nz_start, _nz_end;
	Ints    _rp_s, _s_nz_idx, _s_elim_rows, _s_nz_start, _s_nz_end, _s_elim_start;
	Flags   _pattern;

	std::vector<std::pair<double, double>> _cap_hist, _ind_hist;

	bool     _static_ok         = false;
	bool     _fast_ok           = false;
	double   _sr                = 48000;
	int      _n                 = 0;
	int      _node_unknowns     = 0;
	double   _h                 = 1e-5;
	double   _gmin              = 1e-12;
	bool     _dc                = false;
	uint32_t _consecutive_fails = 0;
};

/** Finish construction: allocate and find the operating point */
bool
Solver::prepare (double sample_rate)
{
	_h           = 0.5 / sample_rate;
	int const nn = _node_fixed.size ();
	_idx.assign (nn, -1);
	int k = 0;
	for (int i = 0; i < nn; ++i) {
		if (!_node_fixed[i]) {
			_idx[i] = k++;
		}
	}
	_node_unknowns = k;
	for (auto& l : _inds) {
		l.ex = k++;
	}
	for (auto& t : _idls) {
		t.ex = k++;
	}
	int const n = _n = k;
	_x.assign (n, 0);
	_f.assign (n, 0);
	_dx.assign (n, 0);
	_rhs.assign (n, 0);
	_sol.assign (n, 0);
	_rp.assign (n, 0);
	_nz_start.assign (n, 0);
	_nz_end.assign (n, 0);
	_nz_idx.assign (n * n, 0);
	_jac.assign (n * n, 0);
	_x_save.assign (n, 0);
	_node_target.assign (nn, 0);
	for (auto& c : _caps) {
		c.geq = 2.0 * c.c * sample_rate;
	}
	order_columns ();
	std::fill (_x.begin (), _x.end (), 0);

	_static_ok = _fast_ok = false;
	bool ok = true;
	_dc     = true;
	for (double gm : { 1e-3, 1e-5, 1e-7, 1e-9, 1e-12 }) {
		_gmin = gm;
		ok    = newton (200, 1e-9, 5.0) && ok;
	}
	if (!ok) {
		/* ramp the supplies and integrate to the operating point instead */
		_dc = false;
		if (settle (sample_rate)) {
			_dc   = true;
			_gmin = 1e-12;
			newton (200, 1e-8, 5.0);
			ok = true; /* the settled point is already a valid one */
		}
	}
	_dc        = false;
	_gmin      = 1e-12;
	_x_dc      = _x;
	_node_prev = _node_val;
	_sr        = sample_rate;
	build_linear ();
	_fast_ok = true;
	init_history ();
	build_symbolic ();
	return ok;
}

void
Solver::restore_dc ()
{
	_x         = _x_dc;
	_node_prev = _node_val;
	init_history ();
}

void
Solver::restore_dc_at (double sample_rate)
{
	_sr = sample_rate;
	_h  = 0.5 / sample_rate;
	for (auto& c : _caps) {
		c.geq = 2.0 * c.c * sample_rate;
	}
	build_linear ();
	restore_dc ();
}

/** Advance one sample, the inputs are set */
void
Solver::step ()
{
	_x_save = _x;
	if (!newton (8, 1e-7, 5.0)) {
		/* go there from the last sample in small steps */
		_x                 = _x_save;
		_node_target       = _node_val;
		bool         ok    = true;
		int const    steps = 8;
		size_t const nn    = _node_val.size ();
		for (int k = 1; k <= steps && ok; ++k) {
			for (size_t i = 0; i < nn; ++i) {
				_node_val[i] = _node_prev[i] + (_node_target[i] - _node_prev[i]) * k / steps;
			}
			ok = newton (40, 1e-7, 1.0);
		}
		_node_val = _node_target;
		if (!ok || !std::isfinite (_x[0])) {
			_x = _x_save;
			if (++_consecutive_fails > 200) {
				restore_dc ();
				_consecutive_fails = 0;
			}
		} else {
			_consecutive_fails = 0;
		}
	}
	_node_prev = _node_val;
	for (auto& c : _caps) {
		double const vn = v (c.a) - v (c.b);
		c.i_prev        = c.geq * (vn - c.v_prev) - c.i_prev;
		c.v_prev        = vn;
	}
	for (auto& l : _inds) {
		l.phi_prev = flux (l, _x[l.ex]);
		l.v_prev   = v (l.a) - v (l.b);
	}
	for (auto& q : _bjts) {
		if (q.m.tf <= 0) {
			continue;
		}
		double       d;
		double const vbe = (q.m.pnp ? -1.0 : 1.0) * (v (q.b) - v (q.e));
		double const qd  = q.m.tf * q.m.is * (exp_lim (vbe, d) - 1.0);
		q.iq_prev        = 2.0 * _sr * (qd - q.q_prev) - q.iq_prev;
		q.q_prev         = qd;
	}
	update_const ();
}

void
Solver::init_history ()
{
	for (auto& c : _caps) {
		c.v_prev = v (c.a) - v (c.b);
		c.i_prev = 0;
	}
	for (auto& l : _inds) {
		l.phi_prev = flux (l, _x[l.ex]);
		l.v_prev   = 0;
	}
	for (auto& q : _bjts) {
		double const u = std::min ((q.m.pnp ? -1.0 : 1.0) * (v (q.b) - v (q.e)), V_LIM);
		q.q_prev       = q.m.tf * q.m.is * (exp (u / VT) - 1.0);
		q.iq_prev      = 0;
	}
	if (!_bconst.empty ()) {
		update_const ();
	}
}

void
Solver::stamp_linear ()
{
	for (int k = 0; k < _node_unknowns; ++k) {
		_f[k] += _gmin * _x[k];
		_jac[k * _n + _col_pos[k]] += _gmin;
	}
	for (auto const& r : _res) {
		if (!r.var) {
			branch (r.a, r.b, r.g * (v (r.a) - v (r.b)), r.g);
		}
	}
	if (!_dc) {
		for (auto const& c : _caps) {
			branch (c.a, c.b, c.geq * (v (c.a) - v (c.b) - c.v_prev) - c.i_prev, c.geq);
		}
	}
	for (auto const& l : _inds) {
		if (l.isat <= 0) {
			stamp_ind (l);
		}
	}
	for (auto const& t : _idls) {
		double const j = _x[t.ex];
		add_f (t.sa, j);
		add_f (t.sb, -j);
		add_f (t.pa, -t.n * j);
		add_f (t.pb, t.n * j);
		add_jnx (t.sa, t.ex, 1.0);
		add_jnx (t.sb, t.ex, -1.0);
		add_jnx (t.pa, t.ex, -t.n);
		add_jnx (t.pb, t.ex, t.n);
		_f[t.ex] += (v (t.sa) - v (t.sb)) - t.n * (v (t.pa) - v (t.pb));
		add_jxn (t.ex, t.sa, 1.0);
		add_jxn (t.ex, t.sb, -1.0);
		add_jxn (t.ex, t.pa, -t.n);
		add_jxn (t.ex, t.pb, t.n);
	}
}

void
Solver::stamp_ind (Ind const& l)
{
	double const i   = _x[l.ex];
	double const vab = v (l.a) - v (l.b);
	add_f (l.a, i);
	add_f (l.b, -i);
	add_jnx (l.a, l.ex, 1.0);
	add_jnx (l.b, l.ex, -1.0);
	if (_dc) {
		_f[l.ex] += vab;
		add_jxn (l.ex, l.a, 1.0);
		add_jxn (l.ex, l.b, -1.0);
	} else {
		_f[l.ex] += flux (l, i) - l.phi_prev - _h * (vab + l.v_prev);
		_jac[l.ex * _n + _col_pos[l.ex]] += flux_d (l, i);
		add_jxn (l.ex, l.a, -_h);
		add_jxn (l.ex, l.b, _h);
	}
}

void
Solver::stamp_nonlinear ()
{
	for (auto const& r : _res) {
		if (r.var) {
			branch (r.a, r.b, r.g * (v (r.a) - v (r.b)), r.g);
		}
	}
	for (auto const& l : _inds) {
		if (l.isat > 0) {
			stamp_ind (l);
		}
	}
	for (auto const& d : _dios) {
		double       de;
		double const e = exp_lim ((v (d.a) - v (d.c)) / d.n, de);
		branch (d.a, d.c, d.is * (e - 1.0), d.is * de / d.n);
	}
	for (auto const& t : _gms) {
		double const th = tanh (t.gm * (v (t.p) - v (t.n)) / t.imax);
		double const g  = t.gm * (1.0 - th * th);
		add_f (t.node, -t.imax * th);
		add_j (t.node, t.p, -g);
		add_j (t.node, t.n, g);
	}
	for (auto const& l : _leaks) {
		double const vn  = v (l.node);
		double const x   = vn / l.vcl;
		double const x2  = x * x;
		double const x4  = x2 * x2;
		double const x8  = x4 * x4;
		double const x16 = x8 * x8;
		add_f (l.node, l.k * vn * x16);
		add_j (l.node, l.node, 17.0 * l.k * x16);
	}
	for (auto const& b : _bufs) {
		/* x / (1 + x^8)^(1/8) */
		double const x  = b.gain * (v (b.p) - v (b.n)) / b.vmax;
		double const x2 = x * x;
		double const x4 = x2 * x2;
		double const u  = 1.0 + x4 * x4;
		double const ui = pow (u, -0.125);
		double const vt = b.vmax * x * ui;
		double const dv = b.gain * ui / u;
		add_f (b.out, -(vt - v (b.out)) * b.g);
		add_j (b.out, b.out, b.g);
		add_j (b.out, b.p, -dv * b.g);
		add_j (b.out, b.n, dv * b.g);
	}
	for (auto const& q : _bjts) {
		double const pol = q.m.pnp ? -1.0 : 1.0;
		double const vb = v (q.b), vc = v (q.c), ve = v (q.e);
		double const vbc = pol * (vb - vc);
		double       def, der;
		double const ef = exp_lim (pol * (vb - ve), def);
		double const er = exp_lim (vbc, der);
		double const i_f = q.m.is * (ef - 1.0);
		double const i_r = q.m.is * (er - 1.0);
		double const gf  = q.m.is * def;
		double const gr  = q.m.is * der;
		double       e   = 1.0 - vbc / q.m.va;
		double       d_e = -1.0 / q.m.va;
		if (e < 0.2) {
			e   = 0.2;
			d_e = 0;
		}
		double const ict    = (i_f - i_r) * e;
		double const dic_be = gf * e;
		double const dic_bc = -gr * e + (i_f - i_r) * d_e - gr / q.m.br;
		double const ic     = ict - i_r / q.m.br;
		double const ib     = i_f / q.m.bf + i_r / q.m.br;
		double const dib_be = gf / q.m.bf;
		double const dib_bc = gr / q.m.br;
		add_f (q.c, pol * ic);
		add_f (q.b, pol * ib);
		add_f (q.e, -pol * (ic + ib));
		double const dic_b = dic_be + dic_bc, dic_c = -dic_bc, dic_e = -dic_be;
		double const dib_b = dib_be + dib_bc, dib_c = -dib_bc, dib_e = -dib_be;
		add_j (q.c, q.b, dic_b);
		add_j (q.c, q.c, dic_c);
		add_j (q.c, q.e, dic_e);
		add_j (q.b, q.b, dib_b);
		add_j (q.b, q.c, dib_c);
		add_j (q.b, q.e, dib_e);
		add_j (q.e, q.b, -(dic_b + dib_b));
		add_j (q.e, q.c, -(dic_c + dib_c));
		add_j (q.e, q.e, -(dic_e + dib_e));
		if (q.m.tf > 0 && !_dc) {
			/* diffusion charge, base to emitter */
			double const k  = 2.0 * _sr;
			double const iq = k * (q.m.tf * i_f - q.q_prev) - q.iq_prev;
			double const g  = k * q.m.tf * gf;
			add_f (q.b, pol * iq);
			add_f (q.e, -pol * iq);
			add_j (q.b, q.b, g);
			add_j (q.b, q.e, -g);
			add_j (q.e, q.b, -g);
			add_j (q.e, q.e, g);
		}
	}
}

void
Solver::assemble ()
{
	std::fill (_f.begin (), _f.end (), 0);
	std::fill (_jac.begin (), _jac.end (), 0);
	stamp_linear ();
	stamp_nonlinear ();
}

/** The constant linear part is copied, only the nonlinear devices are stamped */
void
Solver::assemble_fast ()
{
	_jac = _jac_lin;
	_f   = _bconst;
	for (auto const& e : _lin_entries) {
		_f[e.row] += e.val * _x[e.var];
	}
	for (auto const& e : _fix_entries) {
		_f[e.row] += e.val * _node_val[e.var];
	}
	stamp_nonlinear ();
}

void
Solver::assemble_current ()
{
	if (_dc || !_fast_ok) {
		assemble ();
	} else {
		assemble_fast ();
	}
}

/** The Jacobian of the linear elements, at the current sample rate */
void
Solver::build_linear ()
{
	int const n = _n;
	_dc         = false;
	_gmin       = 1e-12;
	std::fill (_f.begin (), _f.end (), 0);
	std::fill (_jac.begin (), _jac.end (), 0);
	stamp_linear ();
	_jac_lin = _jac;
	_inv_pos.resize (n);
	for (int i = 0; i < n; ++i) {
		_inv_pos[_col_pos[i]] = i;
	}
	_lin_entries.clear ();
	for (int r = 0; r < n; ++r) {
		for (int c = 0; c < n; ++c) {
			double const val = _jac_lin[r * n + c];
			if (val != 0) {
				_lin_entries.push_back ({ r, _inv_pos[c], val });
			}
		}
	}
	_bconst.resize (n);

	/* what every volt on a fixed node adds to the residual, without history */
	_fix_entries.clear ();
	_x_save      = _x;
	_node_target = _node_val;
	_cap_hist.resize (_caps.size ());
	_ind_hist.resize (_inds.size ());
	for (size_t i = 0; i < _caps.size (); ++i) {
		_cap_hist[i]    = std::make_pair (_caps[i].v_prev, _caps[i].i_prev);
		_caps[i].v_prev = _caps[i].i_prev = 0;
	}
	for (size_t i = 0; i < _inds.size (); ++i) {
		_ind_hist[i]      = std::make_pair (_inds[i].phi_prev, _inds[i].v_prev);
		_inds[i].phi_prev = _inds[i].v_prev = 0;
	}
	std::fill (_x.begin (), _x.end (), 0);
	for (size_t k = 1; k < _node_fixed.size (); ++k) {
		if (!_node_fixed[k]) {
			continue;
		}
		std::fill (_node_val.begin (), _node_val.end (), 0);
		_node_val[k] = 1.0;
		std::fill (_f.begin (), _f.end (), 0);
		stamp_linear ();
		for (int r = 0; r < n; ++r) {
			if (_f[r] != 0) {
				_fix_entries.push_back ({ r, (int) k, _f[r] });
			}
		}
	}
	_x        = _x_save;
	_node_val = _node_target;
	for (size_t i = 0; i < _caps.size (); ++i) {
		_caps[i].v_prev = _cap_hist[i].first;
		_caps[i].i_prev = _cap_hist[i].second;
	}
	for (size_t i = 0; i < _inds.size (); ++i) {
		_inds[i].phi_prev = _ind_hist[i].first;
		_inds[i].v_prev   = _ind_hist[i].second;
	}
	update_const ();
}

void
Solver::update_const ()
{
	std::fill (_bconst.begin (), _bconst.end (), 0);
	for (auto const& c : _caps) {
		double const cst = -c.geq * c.v_prev - c.i_prev;
		int const    ra = _idx[c.a], rb = _idx[c.b];
		if (ra >= 0) {
			_bconst[ra] += cst;
		}
		if (rb >= 0) {
			_bconst[rb] -= cst;
		}
	}
	for (auto const& l : _inds) {
		if (l.isat <= 0) {
			_bconst[l.ex] += -l.phi_prev - _h * l.v_prev;
		}
	}
}

/** Solve jac dx = -f with row pivoting over a fixed column order */
bool
Solver::solve_dynamic ()
{
	int const n = _n;
	for (int i = 0; i < n; ++i) {
		_rhs[i] = -_f[i];
		_rp[i]  = i;
	}
	int nz_top = 0;
	for (int c = 0; c < n; ++c) {
		int    p    = c;
		double best = fabs (_jac[_rp[c] * n + c]);
		for (int r = c + 1; r < n; ++r) {
			double const a = fabs (_jac[_rp[r] * n + c]);
			if (a > best) {
				best = a;
				p    = r;
			}
		}
		if (best < 1e-300) {
			return false;
		}
		std::swap (_rp[c], _rp[p]);
		int const    prow = _rp[c] * n;
		double const inv  = 1.0 / _jac[prow + c];
		_nz_start[c]      = nz_top;
		for (int k = c + 1; k < n; ++k) {
			if (_jac[prow + k] != 0) {
				_nz_idx[nz_top++] = k;
			}
		}
		_nz_end[c]      = nz_top;
		double const bp = _rhs[_rp[c]];
		for (int r = c + 1; r < n; ++r) {
			int const row = _rp[r] * n;
			if (_jac[row + c] == 0) {
				continue;
			}
			double const m = _jac[row + c] * inv;
			for (int q = _nz_start[c]; q < _nz_end[c]; ++q) {
				int const k = _nz_idx[q];
				_jac[row + k] -= m * _jac[prow + k];
			}
			_rhs[_rp[r]] -= m * bp;
		}
	}
	for (int i = n - 1; i >= 0; --i) {
		int const prow = _rp[i] * n;
		double    sum  = _rhs[_rp[i]];
		for (int q = _nz_start[i]; q < _nz_end[i]; ++q) {
			sum -= _jac[prow + _nz_idx[q]] * _sol[_nz_idx[q]];
		}
		_sol[i] = sum / _jac[prow + i];
	}
	for (int i = 0; i < n; ++i) {
		_dx[i] = _sol[_col_pos[i]];
	}
	return true;
}

/** The same with the pivots of build_symbolic ().
 *  @return false when one of them has become too small */
bool
Solver::solve_static ()
{
	int const n = _n;
	for (int i = 0; i < n; ++i) {
		_rhs[i] = -_f[i];
	}
	double* const    jac = _jac.data ();
	int const* const nz  = _s_nz_idx.data ();
	for (int c = 0; c < n; ++c) {
		int const           prow = _rp_s[c];
		double const* const pr   = jac + prow * n;
		int const           q0 = _s_nz_start[c], q1 = _s_nz_end[c];
		double              mx = fabs (pr[c]);
		for (int q = q0; q < q1; ++q) {
			mx = std::max (mx, fabs (pr[nz[q]]));
		}
		/* also false for NaN */
		if (!(fabs (pr[c]) > 1e-9 * mx) || !(mx > 1e-290)) {
			return false;
		}
		double const inv = 1.0 / pr[c];
		double const bp  = _rhs[prow];
		for (int e = _s_elim_start[c]; e < _s_elim_start[c + 1]; ++e) {
			int const     rrow = _s_elim_rows[e];
			double* const row  = jac + rrow * n;
			double const  m    = row[c] * inv;
			for (int q = q0; q < q1; ++q) {
				row[nz[q]] -= m * pr[nz[q]];
			}
			_rhs[rrow] -= m * bp;
		}
	}
	for (int i = n - 1; i >= 0; --i) {
		int const           prow = _rp_s[i];
		double const* const pr   = jac + prow * n;
		double              sum  = _rhs[prow];
		for (int q = _s_nz_start[i]; q < _s_nz_end[i]; ++q) {
			sum -= pr[nz[q]] * _sol[nz[q]];
		}
		_sol[i] = sum / pr[i];
	}
	for (int i = 0; i < n; ++i) {
		_dx[i] = _sol[_col_pos[i]];
	}
	return true;
}

bool
Solver::solve_linear ()
{
	if (_static_ok) {
		if (solve_static ()) {
			return true;
		}
		assemble_current ();
	}
	return solve_dynamic ();
}

/** Keep the pivot order found at the operating point, and what is eliminated */
void
Solver::build_symbolic ()
{
	int const n = _n;
	_static_ok  = false;
	_dc         = false;
	assemble_fast ();
	if (!solve_dynamic ()) {
		return;
	}
	_rp_s    = _rp;
	Flags pt = _pattern;
	_s_nz_start.assign (n, 0);
	_s_nz_end.assign (n, 0);
	_s_nz_idx.clear ();
	_s_elim_start.assign (n + 1, 0);
	_s_elim_rows.clear ();
	for (int c = 0; c < n; ++c) {
		int const prow = _rp_s[c];
		_s_nz_start[c] = _s_nz_idx.size ();
		for (int k = c + 1; k < n; ++k) {
			if (pt[prow * n + k]) {
				_s_nz_idx.push_back (k);
			}
		}
		_s_nz_end[c]     = _s_nz_idx.size ();
		_s_elim_start[c] = _s_elim_rows.size ();
		for (int r = c + 1; r < n; ++r) {
			int const rrow = _rp_s[r];
			if (!pt[rrow * n + c]) {
				continue;
			}
			_s_elim_rows.push_back (rrow);
			for (int q = _s_nz_start[c]; q < _s_nz_end[c]; ++q) {
				pt[rrow * n + _s_nz_idx[q]] = 1;
			}
		}
	}
	_s_elim_start[n] = _s_elim_rows.size ();
	_static_ok       = true;
}

/** The operating point by raising the supplies and waiting until nothing moves */
bool
Solver::settle (double sample_rate)
{
	Doubles const target = _node_val;
	std::fill (_x.begin (), _x.end (), 0);
	std::fill (_node_val.begin (), _node_val.end (), 0);
	for (auto& c : _caps) {
		c.v_prev = c.i_prev = 0;
	}
	for (auto& l : _inds) {
		l.phi_prev = l.v_prev = 0;
	}
	for (auto& q : _bjts) {
		q.q_prev = q.iq_prev = 0;
	}
	_dc          = false;
	_gmin        = 1e-12;
	double t     = 0;
	double dt    = 1e-6;
	int    guard = 0;
	bool   good  = true;
	while (t < 6.0 && guard++ < 40000) {
		Doubles const x_prev = _x;
		double const  tn     = t + dt;
		double const  sc     = std::min (tn / 0.05, 1.0);
		for (size_t k = 0; k < _node_val.size (); ++k) {
			_node_val[k] = target[k] * sc;
		}
		_sr = 0.5 / dt;
		_h  = dt;
		for (auto& c : _caps) {
			c.geq = c.c / dt;
		}
		if (!newton (60, 1e-8, 1.0)) {
			_x = x_prev;
			dt *= 0.5;
			if (dt < 1e-13) {
				good = false;
				break;
			}
			continue;
		}
		for (auto& c : _caps) {
			c.v_prev = v (c.a) - v (c.b);
			c.i_prev = 0;
		}
		for (auto& l : _inds) {
			l.phi_prev = flux (l, _x[l.ex]);
			l.v_prev   = 0;
		}
		for (auto& q : _bjts) {
			double d;
			q.q_prev  = q.m.tf * q.m.is * (exp_lim ((q.m.pnp ? -1.0 : 1.0) * (v (q.b) - v (q.e)), d) - 1.0);
			q.iq_prev = 0;
		}
		t  = tn;
		dt = std::min (dt * 1.4, 0.02);
	}
	_node_val = target;
	_sr       = sample_rate;
	_h        = 0.5 / sample_rate;
	for (auto& c : _caps) {
		c.geq = 2.0 * c.c * sample_rate;
	}
	return good;
}

/** The order of elimination: minimum degree on the pattern of the Jacobians */
void
Solver::order_columns ()
{
	int const n = _n;
	_col_pos.resize (n);
	for (int i = 0; i < n; ++i) {
		_col_pos[i] = i;
		_x[i]       = 0.1 * sin (1.7 * i + 0.3) + 0.4;
	}
	Flags pat (n * n, 0);
	for (int mode = 0; mode < 2; ++mode) {
		_dc = mode == 0;
		assemble ();
		for (int k = 0; k < n * n; ++k) {
			if (_jac[k] != 0) {
				pat[k] = 1;
			}
		}
	}
	_dc = false;
	std::vector<Ints> adj (n);
	for (int r = 0; r < n; ++r) {
		for (int c = 0; c < n; ++c) {
			if (r != c && (pat[r * n + c] || pat[c * n + r])) {
				adj[r].push_back (c);
			}
		}
	}
	Flags done (n, 0);
	for (int pos = 0; pos < n; ++pos) {
		int best = -1, bd = n + 1;
		for (int i = 0; i < n; ++i) {
			if (done[i]) {
				continue;
			}
			int const d = std::count_if (adj[i].begin (), adj[i].end (), [&] (int w) { return !done[w]; });
			if (d < bd) {
				bd   = d;
				best = i;
			}
		}
		done[best]     = 1;
		_col_pos[best] = pos;
		Ints nb;
		for (int w : adj[best]) {
			if (!done[w]) {
				nb.push_back (w);
			}
		}
		for (int a : nb) {
			for (int b : nb) {
				if (a != b && std::find (adj[a].begin (), adj[a].end (), b) == adj[a].end ()) {
					adj[a].push_back (b);
				}
			}
		}
	}
	_pattern.assign (n * n, 0);
	for (int r = 0; r < n; ++r) {
		for (int c = 0; c < n; ++c) {
			if (pat[r * n + c]) {
				_pattern[r * n + _col_pos[c]] = 1;
			}
		}
	}
}

bool
Solver::newton (int max_it, double tol, double step_lim)
{
	for (int it = 0; it < max_it; ++it) {
		assemble_current ();
		if (!solve_linear ()) {
			return false;
		}
		double mx = 0;
		for (int k = 0; k < _node_unknowns; ++k) {
			mx = std::max (mx, fabs (_dx[k]));
		}
		double const lim = _dc ? 2.0 : step_lim;
		double const sc  = mx > lim ? lim / mx : 1.0;
		double       mi  = 0;
		for (int k = 0; k < _n; ++k) {
			_x[k] += sc * _dx[k];
			if (k >= _node_unknowns) {
				mi = std::max (mi, fabs (_dx[k]));
			}
		}
		if (sc == 1.0 && mx < tol && mi < tol * 1e-2) {
			return true;
		}
	}
	return false;
}

/* ****************************************************************************
 * the circuits
 */

/** Peak at 1 kHz in the second half of a sine.
 *  @param n negative leg of a balanced input, or -1 */
double
measure_peak (Solver& s, int p, int n, int out_p, int out_n, double amp, double seconds, bool half)
{
	double const w     = 2.0 * 3.14159265358979 * 1000.0 / s.sample_rate ();
	int const    count = s.sample_rate () * seconds;
	double       pk    = 0;
	for (int i = 0; i < count; ++i) {
		double const e = (half ? 0.5 * amp : amp) * sin (w * i);
		s.set_fixed (p, e);
		if (n >= 0) {
			s.set_fixed (n, -e);
		}
		s.step ();
		if (i > count / 2) {
			pk = std::max (pk, fabs (s.voltage (out_p) - (out_n >= 0 ? s.voltage (out_n) : 0.0)));
		}
	}
	return pk;
}

/** Transformer-coupled line path: input transformer, three-transistor feedback
 *  preamp, class-A output stage, gapped output transformer, 600 ohm load */
class NType : public Circuit
{
public:
	static constexpr double full_scale = 2.0;

	bool     prepare (double);
	Circuit* clone () const { return new NType (*this); }
	double   max_gain () const { return 20.0; }
	void     restore_dc () { _s.restore_dc (); }
	void     restore_dc_at (double sr) { _s.restore_dc_at (sr); }
	void     set_gain (double);
	double   process (double x)
	{
		_s.set_fixed (n_in, x * full_scale);
		_s.step ();
		return _s.voltage (n_out) * _out_scale / full_scale;
	}

private:
	void build ();

	Solver _s;
	int    n_in, n_out, r_gain;
	double _out_scale = 1.0;

	static constexpr double IN_SOURCE   = 10000.0;
	static constexpr double IN_DCR_PRI  = 350.0;
	static constexpr double IN_DCR_SEC  = 28.0;
	static constexpr double IN_TURNS    = 0.25;
	static constexpr double IN_L0       = 100.0;
	static constexpr double IN_LSAT     = 5.0;
	static constexpr double IN_ISAT     = 0.0005;
	static constexpr double IN_LEAK     = 0.02;
	static constexpr double IN_CAP      = 200e-12;
	static constexpr double OUT_DCR_PRI = 12.0;
	static constexpr double OUT_DCR_SEC = 40.0;
	static constexpr double OUT_TURNS   = 1.7;
	static constexpr double OUT_L0      = 4.0;
	static constexpr double OUT_LSAT    = 0.3;
	static constexpr double OUT_ISAT    = 0.06;
	static constexpr double OUT_LEAK    = 0.0005;
	static constexpr double VCEO        = 59.4;
	static constexpr double RAIL        = 24.0;
	static constexpr double LOAD        = 600.0;
	static constexpr double BIAS_POT    = 0.5;
	static constexpr double R11_NOMINAL = 1800.0;
};

/** Balanced console mic preamp: matched pair with op-amp current feedback,
 *  instrumentation pair, difference amp, DC servos, line driver */
class Brit : public Circuit
{
public:
	static constexpr double full_scale = 1.7;

	bool     prepare (double);
	Circuit* clone () const { return new Brit (*this); }
	double   max_gain () const { return 1000.0; }
	void     restore_dc ()
	{
		_s.restore_dc ();
		_last_gain = 0;
	}
	void restore_dc_at (double sr)
	{
		_s.restore_dc_at (sr);
		_last_gain = 0;
	}
	void   set_gain (double);
	double process (double x)
	{
		double const e = 0.5 * x * full_scale;
		_s.set_fixed (n_sp, e);
		_s.set_fixed (n_sn, -e);
		_s.step ();
		return (_s.voltage (n_out_p) - _s.voltage (n_out_n)) * _out_scale / full_scale;
	}

private:
	void          build ();
	static double gain_at (double r) { return (1.0 + 2000.0 / (27.0 + r)) * (1.02 + 2000.0 / (39.0 + r)); }

	Solver _s;
	int    n_sp, n_sn, n_out_p, n_out_n, rv_a, rv_b;
	double _last_gain = 0;
	double _out_scale = 1.0;

	static constexpr double RAIL   = 15.0;
	static constexpr double RV_MAX = 2200.0;
};

/** Transformer-coupled console mic channel: mic transformer, attenuator ladder,
 *  gain switch, op-amp stage, class-AB pair into the output transformer whose
 *  third winding closes the loop */
class Fsf : public Circuit
{
public:
	static constexpr double full_scale = 0.8;

	bool     prepare (double);
	Circuit* clone () const { return new Fsf (*this); }
	double   max_gain () const { return 75.0; }
	void     restore_dc ()
	{
		_s.restore_dc ();
		set_pos (_pos);
	}
	void restore_dc_at (double sr)
	{
		_s.restore_dc_at (sr);
		set_pos (_pos);
	}
	void   set_gain (double);
	double process (double x)
	{
		double const e = 0.5 * x * _trim * full_scale;
		_s.set_fixed (n_sp, e);
		_s.set_fixed (n_sn, -e);
		_s.step ();
		return (_s.voltage (n_out_p) - _s.voltage (n_out_n)) * _out_scale / full_scale;
	}

private:
	void build ();
	void set_pos (int);

	static constexpr int positions = 12;
	static constexpr int REF_POS   = 6;

	Solver _s;
	int    n_sp, n_sn, n_out_p, n_out_n;
	int    r_m[6], r_z[7];
	int    _pos  = REF_POS;
	double _trim = 1.0;
	double _gain_db[positions];
	double _out_scale = 1.0;

	static constexpr double RAIL     = 15.0;
	static constexpr double MIC_L    = 12.0;
	static constexpr double MIC_LSAT = 0.6;
	static constexpr double MIC_ISAT = 0.0004;
	static constexpr double OUT_L    = 2.0;
	static constexpr double OUT_LSAT = 0.2;
	static constexpr double OUT_ISAT = 0.15;
};

/** Transformer-coupled mic preamp: 1:8 mic transformer, discrete op-amp with a
 *  T feedback network, 1:2 output transformer, output pad */
class AType : public Circuit
{
public:
	static constexpr double full_scale = 0.6;

	bool     prepare (double);
	Circuit* clone () const { return new AType (*this); }
	double   max_gain () const { return 100.0; }
	void     restore_dc ()
	{
		_s.restore_dc ();
		_last_gain = 0;
	}
	void restore_dc_at (double sr)
	{
		_s.restore_dc_at (sr);
		_last_gain = 0;
	}
	void   set_gain (double);
	double process (double x)
	{
		double const e = 0.5 * x * full_scale;
		_s.set_fixed (n_sp, e);
		_s.set_fixed (n_sn, -e);
		_s.step ();
		return (_s.voltage (n_out_p) - _s.voltage (n_out_n)) * _out_scale / full_scale;
	}

private:
	void          build ();
	static double stage_gain (bool high, double ra)
	{
		double const rg = high ? 1.0 / (1.0 / 1e3 + 1.0 / 100.0) : 1e3;
		double const vw = 1.0 + 1e3 / rg;
		return vw + ra * ((vw - 1.0) / 1e3 + vw / ((POT - ra) + 1e3));
	}

	Solver _s;
	int    n_sp, n_sn, n_out_p, n_out_n, r_pa, r_pb, r_high;
	double _last_gain = 0;
	double _out_scale = 1.0;

	static constexpr double MIC_LSAT = 0.1;
	static constexpr double MIC_ISAT = 0.0024;
	static constexpr double OUT_LSAT = 0.1;
	static constexpr double OUT_ISAT = 0.08;
	static constexpr double POT      = 10e3;
};

/* ------------------------------------------------------------------ gains */

bool
NType::prepare (double sr)
{
	build ();
	bool const ok = _s.prepare (sr);
	set_gain (1.0);
	_out_scale = 1e-3 / measure_peak (_s, n_in, -1, n_out, -1, 1e-3, 0.1, false);
	_s.restore_dc ();
	return ok;
}

/** closed-loop gain relative to the network as built, set by R11 as the gain switch does */
void
NType::set_gain (double g)
{
	double const delta  = 0.00627;
	g                   = std::min (std::max (g, 1.0), 20.0);
	double const g_out  = 1.0 / 2200.0 + 1.0 / 51000.0;
	double const g_gnd0 = 1.0 / 390.0 + 1.0 / R11_NOMINAL;
	double const beta0  = g_out / (g_out + g_gnd0);
	double const beta   = std::max ((beta0 + delta) / g - delta, 0.002);
	double const g11    = g_out * (1.0 / beta - 1.0) - 1.0 / 390.0;
	_s.set_r (r_gain, g11 > 1.0 / 20000.0 ? 1.0 / g11 : 20000.0);
}

bool
Brit::prepare (double sr)
{
	build ();
	bool const ok = _s.prepare (sr);
	set_gain (1.0);
	_out_scale = 1e-3 / measure_peak (_s, n_sp, n_sn, n_out_p, n_out_n, 1e-3, 0.25, true);
	restore_dc ();
	return ok;
}

void
Brit::set_gain (double g)
{
	if (fabs (g - _last_gain) <= 1e-4 * _last_gain) {
		return;
	}
	_last_gain          = g;
	double const target = gain_at (RV_MAX) * std::max (g, 1.0);
	double       lo = 0, hi = RV_MAX;
	for (int i = 0; i < 40; ++i) {
		double const mid = 0.5 * (lo + hi);
		if (gain_at (mid) > target) {
			lo = mid;
		} else {
			hi = mid;
		}
	}
	double const r = 0.5 * (lo + hi) + 1e-3;
	_s.set_r (rv_a, r);
	_s.set_r (rv_b, r);
}

bool
Fsf::prepare (double sr)
{
	build ();
	bool const ok = _s.prepare (sr);
	for (int p = 1; p <= positions; ++p) {
		_s.restore_dc ();
		set_pos (p);
		double const amp = 1e-3 * pow (10.0, -((p - 1) * 6.0) / 20.0);
		_gain_db[p - 1]  = 20.0 * log10 (measure_peak (_s, n_sp, n_sn, n_out_p, n_out_n, amp, 0.15, true) / amp);
	}
	_out_scale = pow (10.0, -_gain_db[REF_POS - 1] / 20.0);
	_s.restore_dc ();
	set_pos (REF_POS);
	return ok;
}

/** One deck of the switch picks the input tap, the other the feedback tap */
void
Fsf::set_pos (int p)
{
	_pos    = p;
	auto sw = [this] (int r, bool closed) { _s.set_r (r, closed ? 1e-3 : 1e9); };
	for (int i = 0; i < 5; ++i) {
		sw (r_m[i], p == i + 1);
	}
	sw (r_m[5], p >= 6);
	sw (r_z[0], p <= 6);
	for (int i = 1; i < 7; ++i) {
		sw (r_z[i], p == 6 + i);
	}
}

/** the nearest position of the switch, the rest is an input trim */
void
Fsf::set_gain (double g)
{
	double const target   = _gain_db[REF_POS - 1] + 20.0 * log10 (std::max (g, 1e-3));
	int          best     = _pos;
	double       best_err = fabs (target - _gain_db[_pos - 1]) - 0.5;
	for (int p = 1; p <= positions; ++p) {
		double const e = fabs (target - _gain_db[p - 1]);
		if (e < best_err) {
			best_err = e;
			best     = p;
		}
	}
	if (best != _pos) {
		set_pos (best);
	}
	_trim = pow (10.0, (target - _gain_db[_pos - 1]) / 20.0);
}

bool
AType::prepare (double sr)
{
	build ();
	bool const ok = _s.prepare (sr);
	set_gain (1.0);
	_out_scale = 1e-3 / measure_peak (_s, n_sp, n_sn, n_out_p, n_out_n, 1e-3, 0.25, true);
	restore_dc ();
	return ok;
}

void
AType::set_gain (double g)
{
	if (fabs (g - _last_gain) <= 1e-4 * _last_gain) {
		return;
	}
	_last_gain          = g;
	double const target = 2.0 * std::max (g, 1.0);
	bool const   high   = target > stage_gain (false, POT) * 0.999;
	double       lo = 0, hi = POT;
	for (int i = 0; i < 40; ++i) {
		double const mid = 0.5 * (lo + hi);
		if (stage_gain (high, mid) < target) {
			lo = mid;
		} else {
			hi = mid;
		}
	}
	double const ra = 0.5 * (lo + hi);
	_s.set_r (r_pa, ra + 1e-3);
	_s.set_r (r_pb, POT - ra + 1e-3);
	_s.set_r (r_high, high ? 1e-2 : 1e9);
}

/* --------------------------------------------------------------- netlists */

void
NType::build ()
{
	_s = Solver ();
	NpnModel const bc184c = { 1.8e-14, 450.0, 5.0, 80.0, 9e-12, 5e-12, 1.06e-9, false };
	NpnModel const bc184c_hi = { 1.8e-14, 650.0, 5.0, 80.0, 9e-12, 5e-12, 1.06e-9, false };
	NpnModel const n2n3055 = { 1e-12, 37.0, 5.0, 100.0, 500e-12, 200e-12, 64e-9, false };
	Solver& s = _s;
	int const n = s.add_fixed_node (RAIL);
	this->n_in = s.add_fixed_node (0.0);

	int in_a = s.add_node (), in_b = s.add_node (), in_p = s.add_node (), in_s = s.add_node ();
	int const u = s.add_node ();
	s.add_r (this->n_in, in_a, IN_SOURCE, false);
	s.add_r (in_a, in_b, IN_DCR_PRI, false);
	s.add_l (in_b, in_p, IN_LEAK, 0.0, 0.0);
	s.add_l (in_p, 0, IN_L0, IN_LSAT, IN_ISAT);
	s.add_ideal (in_p, 0, in_s, 0, IN_TURNS);
	s.add_r (in_s, u, IN_DCR_SEC, false);
	s.add_c (u, 0, IN_CAP);

	int b1 = s.add_node (), fb = s.add_node (), c1 = s.add_node (), e1 = s.add_node ();
	int dec = s.add_node (), e2 = s.add_node (), c2 = s.add_node (), out = s.add_node ();
	int t = s.add_node (), tt = s.add_node (), ss = s.add_node (), p = s.add_node ();
	s.add_r (u, 0, 120e3, false);
	s.add_c (b1, u, 10e-6);
	s.add_r (b1, fb, 68e3, false);
	s.add_c (c1, b1, 100e-12);
	s.add_c (b1, e1, 1500e-12);
	s.add_npn (c1, b1, e1, bc184c_hi);
	s.add_r (n, dec, 33e3, false);
	s.add_r (dec, c1, 47e3, false);
	s.add_c (dec, e2, 22e-6);
	s.add_c (c1, fb, 680e-12);
	s.add_npn (c2, c1, e2, bc184c);
	s.add_r (n, c2, 5.1e3, false);
	s.add_r (e2, fb, 470.0, false);
	s.add_r (fb, 0, 1.5e3, false);
	s.add_c (fb, 0, 125e-6);
	s.add_c (e2, ss, 22e-6);
	s.add_npn (n, c2, out, bc184c);
	s.add_c (out, p, 22e-6);
	s.add_r (out, t, 2.2e3, false);
	s.add_r (t, 0, 390.0, false);
	s.add_r (e1, t, 10e3, false);
	s.add_c (ss, 0, 1000e-12);
	s.add_c (t, tt, 400e-6);
	this->r_gain = s.add_r (tt, 0, R11_NOMINAL, true);
	s.add_r (p, tt, 51e3, false);

	int n1 = s.add_node (), ob1 = s.add_node (), oc1 = s.add_node (), k = s.add_node ();
	int wip = s.add_node (), b = s.add_node (), ofb = s.add_node (), d = s.add_node ();
	int c = s.add_node (), f = s.add_node ();
	s.add_c (n1, p, 10e-6);
	s.add_r (n1, ob1, 2.2e3, false);
	s.add_npn (oc1, ob1, k, bc184c_hi);
	s.add_c (oc1, ob1, 220e-12);
	s.add_c (ob1, k, 4.7e-9);
	s.add_r (ob1, wip, 56e3, false);
	s.add_r (n, oc1, 68e3, false);
	s.add_r (k, 0, 1.2e3, false);
	s.add_c (b, ofb, 80e-6);
	s.add_r (ofb, k, 3.3e3, false);
	s.add_c (ofb, k, 330e-12);
	s.add_npn (b, oc1, d, bc184c);
	s.add_r (d, 0, 18e3, false);
	s.add_npn (b, d, c, n2n3055);
	s.add_r (c, wip, 4.7e3 * (1.0 - BIAS_POT), false);
	s.add_r (wip, 0, 4.7e3 * BIAS_POT, false);
	s.add_r (c, 0, 47.0, false);
	s.add_c (b, f, 80e-6);
	s.add_r (f, 0, 33e3, false);

	int pa = s.add_node (), pb = s.add_node (), sa = s.add_node ();
	this->n_out = s.add_node ();
	int const zn = s.add_node ();
	s.add_r (n, pa, OUT_DCR_PRI, false);
	s.add_l (pa, pb, OUT_LEAK, 0.0, 0.0);
	s.add_l (pb, b, OUT_L0, OUT_LSAT, OUT_ISAT);
	s.add_ideal (pb, b, sa, 0, OUT_TURNS);
	int const vceo = s.add_fixed_node (VCEO);
	s.add_diode (b, vceo, 1e-14, 1.0);
	s.add_r (sa, this->n_out, OUT_DCR_SEC, false);
	s.add_r (this->n_out, 0, LOAD, false);
	s.add_r (this->n_out, zn, 1.5e3, false);
	s.add_c (zn, 0, 10e-9);
}

void
Brit::build ()
{
	_s = Solver ();
	NpnModel const mat02 = { 1.2e-13, 605.0, 5.0, 200.0, 40e-12, 23e-12, 0.8e-9, false };
	Solver& s = _s;
	int const vp = s.add_fixed_node (RAIL);
	s.add_fixed_node (-RAIL);
	this->n_sp = s.add_fixed_node (0.0);
	this->n_sn = s.add_fixed_node (0.0);
	auto ne3 = [] (Solver& s, int p, int n, int o) { s.add_opamp (p, n, o, 48e6, 13.0, 1e5, 13.0, 10.0, 1e6); };
	auto ne10 = [] (Solver& s, int p, int n, int o) { s.add_opamp (p, n, o, 34e6, 13.0, 1e5, 13.0, 10.0, 1e6); };
	auto tl = [] (Solver& s, int p, int n, int o) { s.add_opamp (p, n, o, 5.25e6, 20.0, 2e5, 13.5, 125.0, 1e6); };

	int inp = s.add_node (), inn = s.add_node ();
	s.add_r (this->n_sp, inp, 75.0, false);
	s.add_r (this->n_sn, inn, 75.0, false);

	int const nph = s.add_node ();
	s.add_r (inn, nph, 6.8e3, false);
	s.add_r (inp, nph, 6.8e3, false);
	s.add_c (nph, 0, 100e-6);
	s.add_r (nph, 0, 1e3, false);

	int n_l2 = s.add_node (), n_l1 = s.add_node (), n_ba = s.add_node (), n_bb = s.add_node ();
	s.add_c (inp, n_l2, 2.2e-6);
	s.add_l (n_l2, n_ba, 18e-6, 0.0, 0.0);
	s.add_c (inn, n_l1, 2.2e-6);
	s.add_l (n_l1, n_bb, 18e-6, 0.0, 0.0);
	int n_z1 = s.add_node (), n_z2 = s.add_node ();
	s.add_c (n_ba, 0, 100e-12);
	s.add_c (n_ba, n_z1, 330e-12);
	s.add_r (n_z1, 0, 300.0, false);
	s.add_r (n_ba, 0, 100e3, false);
	s.add_c (n_bb, 0, 100e-12);
	s.add_c (n_bb, n_z2, 330e-12);
	s.add_r (n_z2, 0, 300.0, false);
	s.add_r (n_bb, 0, 100e3, false);

	int vccf = s.add_node (), n_ca = s.add_node (), n_cb = s.add_node (), n_ref = s.add_node ();
	int n_ea = s.add_node (), n_eb = s.add_node (), n_rva = s.add_node ();
	s.add_r (vp, vccf, 100.0, false);
	s.add_c (vccf, 0, 220e-6);
	s.add_r (vccf, n_ca, 3.9e3, false);
	s.add_r (vccf, n_cb, 3.9e3, false);
	s.add_r (vccf, n_ref, 4.22e3, false);
	s.add_r (n_ref, 0, 10e3, false);
	s.add_c (n_ref, 0, 10e-6);
	s.add_npn (n_ca, n_ba, n_ea, mat02);
	s.add_npn (n_cb, n_bb, n_eb, mat02);
	s.add_r (n_ea, n_rva, 27.0, false);
	this->rv_a = s.add_r (n_rva, n_eb, RV_MAX, true);
	int n_z3 = s.add_node (), n_z4 = s.add_node ();
	s.add_c (n_ca, n_z3, 330e-12);
	s.add_r (n_z3, 0, 200.0, false);
	s.add_c (n_cb, n_z4, 330e-12);
	s.add_r (n_z4, 0, 200.0, false);
	int n_o29 = s.add_node (), n_o22 = s.add_node (), n_x1 = s.add_node (), n_x2 = s.add_node ();
	ne3 (s, n_ref, n_ca, n_o29);
	s.add_r (n_o29, n_ea, 1e3, false);
	s.add_r (n_ea, n_x1, 100.0, false);
	s.add_c (n_x1, n_o29, 470e-12);
	ne3 (s, n_ref, n_cb, n_o22);
	s.add_r (n_o22, n_eb, 1e3, false);
	s.add_r (n_eb, n_x2, 100.0, false);
	s.add_c (n_x2, n_o22, 470e-12);

	int tp3 = s.add_node (), tp4 = s.add_node (), n_n30 = s.add_node (), n_o30 = s.add_node ();
	int n_rvb = s.add_node (), n_n23 = s.add_node (), n_o23 = s.add_node (), n_sv1 = s.add_node ();
	s.add_c (n_o29, tp3, 2.2e-6);
	s.add_r (tp3, 0, 100e3, false);
	s.add_c (n_o22, tp4, 2.2e-6);
	s.add_r (tp4, 0, 100e3, false);
	ne3 (s, tp3, n_n30, n_o30);
	s.add_r (n_n30, n_o30, 1e3, false);
	s.add_c (n_n30, n_o30, 100e-12);
	s.add_r (n_n30, 0, 49.9e3, false);
	s.add_r (n_n30, n_rvb, 39.0, false);
	this->rv_b = s.add_r (n_rvb, n_n23, RV_MAX, true);
	ne3 (s, tp4, n_n23, n_o23);
	s.add_r (n_n23, n_o23, 1e3, false);
	s.add_c (n_n23, n_o23, 100e-12);
	s.add_r (n_n23, n_sv1, 49.9e3, false);

	int n_sp = s.add_node (), n_sm = s.add_node ();
	tl (s, n_sp, n_sm, n_sv1);
	s.add_r (n_o23, n_sp, 470e3, false);
	s.add_c (n_sp, 0, 940e-9);
	s.add_r (n_o30, n_sm, 470e3, false);
	s.add_c (n_sm, n_sv1, 940e-9);

	int n_p24 = s.add_node (), n_n24 = s.add_node (), n_o24 = s.add_node (), n_sv2 = s.add_node ();
	s.add_r (n_o30, n_p24, 1.0 / (1.0 / 6.8e3 + 1.0 / 100e3), false);
	s.add_r (n_p24, 0, 6.8e3, false);
	s.add_r (n_p24, n_sv2, 100e3, false);
	s.add_r (n_o23, n_n24, 6.8e3, false);
	s.add_r (n_n24, n_o24, 6.8e3, false);
	ne10 (s, n_p24, n_n24, n_o24);

	int const n_sm2 = s.add_node ();
	tl (s, 0, n_sm2, n_sv2);
	s.add_r (n_o24, n_sm2, 470e3, false);
	s.add_c (n_sm2, n_sv2, 940e-9);

	int n_spo = s.add_node (), n_sn = s.add_node ();
	s.add_r (n_o24, 0, 10e3, false);
	s.add_buffer (n_o24, 0, n_spo, 0.995, 7.4, 50.0);
	s.add_buffer (n_o24, 0, n_sn, -0.995, 7.4, 50.0);
	this->n_out_p = s.add_node ();
	this->n_out_n = s.add_node ();
	s.add_c (this->n_out_p, n_spo, 100e-6);
	s.add_c (this->n_out_n, n_sn, 100e-6);
	s.add_r (this->n_out_p, 0, 10e3, false);
	s.add_r (this->n_out_n, 0, 10e3, false);
	s.add_r (this->n_out_p, this->n_out_n, 600.0, false);
}

void
Fsf::build ()
{
	_s = Solver ();
	NpnModel const bc441 = { 1e-13, 100.0, 5.0, 100.0, 60e-12, 30e-12, 3.2e-9, false };
	NpnModel const bc461 = { 1e-13, 100.0, 5.0, 100.0, 60e-12, 30e-12, 3.2e-9, true };
	double d4148_is = 2.52e-9, d4148_n = 1.752;
	Solver& s = _s;
	int const vp = s.add_fixed_node (RAIL);
	int const vn = s.add_fixed_node (-RAIL);
	this->n_sp = s.add_fixed_node (0.0);
	this->n_sn = s.add_fixed_node (0.0);
	auto ne = [] (Solver& s, int p, int n, int o) { s.add_opamp (p, n, o, 10e6, 6.0, 1e5, 13.0, 10.0, 100e3); };

	int inp = s.add_node (), inn = s.add_node ();
	s.add_r (this->n_sp, inp, 75.0, false);
	s.add_r (this->n_sn, inn, 75.0, false);

	int const nph = s.add_node ();
	s.add_r (inp, nph, 3.6e3, false);
	s.add_r (inn, nph, 3.6e3, false);
	s.add_r (nph, 0, 2.4e3, false);

	int n_tp = s.add_node (), n_ts = s.add_node (), s5 = s.add_node ();
	s.add_r (inp, n_tp, 22.0, false);
	s.add_l (n_tp, inn, MIC_L, MIC_LSAT, MIC_ISAT);
	s.add_ideal (n_tp, inn, n_ts, 0, 5.0);
	s.add_r (n_ts, s5, 1760.0, false);

	int const n_zb = s.add_node ();
	s.add_c (s5, n_zb, 220e-12);
	s.add_r (n_zb, 0, 5.6e3, false);
	int t_e = s.add_node (), t_d = s.add_node (), t_c = s.add_node (), t_b = s.add_node (), t_a = s.add_node ();
	s.add_r (s5, t_e, 15e3, false);
	s.add_r (t_e, t_d, 9.1e3, false);
	s.add_r (t_d, t_c, 4.7e3, false);
	s.add_r (t_c, t_b, 2.2e3, false);
	s.add_r (t_b, t_a, 1e3, false);
	s.add_r (t_a, 0, 1e3, false);

	int const wm = s.add_node ();
	int const taps[] = { t_a, t_b, t_c, t_d, t_e, s5 };
	for (int i = 0; i < (int) (sizeof (taps) / sizeof (int)); ++i) {
            int const t = taps[i];
		this->r_m[i] = s.add_r (t, wm, 1e9, true);
	}

	int p1 = s.add_node (), n1 = s.add_node (), o1 = s.add_node (), n_dc = s.add_node ();
	s.add_c (wm, p1, 100e-6 + 100e-9);
	s.add_r (p1, 0, 220e3, false);
	ne (s, p1, n1, o1);
	s.add_c (n1, o1, 220e-12);
	s.add_r (o1, n_dc, 6.2e3, false);
	s.add_r (n_dc, n1, 6.2e3, false);
	s.add_c (n_dc, 0, 100e-6);
	int n_y = s.add_node (), t_x = s.add_node (), t20 = s.add_node (), t21 = s.add_node (), t22 = s.add_node ();
	int t23 = s.add_node (), t24 = s.add_node (), t25 = s.add_node (), n_g = s.add_node ();
	s.add_c (o1, n_y, 100e-6);
	s.add_r (n_y, t_x, 1.8e3, false);
	s.add_r (t_x, t20, 2.4e3, false);
	s.add_r (t20, t21, 1.2e3, false);
	s.add_r (t21, t22, 560.0, false);
	s.add_r (t22, t23, 270.0, false);
	s.add_r (t23, t24, 120.0, false);
	s.add_r (t24, t25, 56.0, false);
	s.add_r (t25, n_g, 56.0, false);
	s.add_c (n_g, 0, 100e-6);
	int const ztaps[] = { t_x, t20, t21, t22, t23, t24, t25 };
	for (int i = 0; i < (int) (sizeof (ztaps) / sizeof (int)); ++i) {
            int const t = ztaps[i];
		this->r_z[i] = s.add_r (t, n1, 1e9, true);
	}

	int p3 = s.add_node (), mtr = s.add_node ();
	s.add_c (o1, p3, 100e-6);
	s.add_r (p3, 0, 4.7e3, false);
	s.add_c (p3, mtr, 100e-6);
	s.add_r (mtr, 0, 10e3, false);

	int n3 = s.add_node (), o3 = s.add_node (), q = s.add_node (), q2 = s.add_node (), out = s.add_node ();
	int bl = s.add_node (), bn = s.add_node (), bp = s.add_node (), en = s.add_node (), ep = s.add_node ();
	ne (s, p3, n3, o3);
	s.add_r (n3, q, 1.2e3, false);
	s.add_r (q, q2, 240.0, false);
	s.add_r (q2, out, 1.2e3, false);
	s.add_c (q, out, 22e-9);
	s.add_c (bl, q2, 100e-6);
	s.add_r (vp, bn, 1.8e3, false);
	s.add_diode (bn, o3, d4148_is, d4148_n);
	s.add_diode (o3, bp, d4148_is, d4148_n);
	s.add_r (bp, vn, 1.8e3, false);
	s.add_c (bn, bp, 47e-9);
	s.add_npn (vp, bn, en, bc441);
	s.add_r (en, out, 22.0, false);
	s.add_npn (vn, bp, ep, bc461);
	s.add_r (ep, out, 22.0, false);

	int n_po = s.add_node (), n_so = s.add_node (), y = s.add_node (), o = s.add_node (), n_to = s.add_node ();
	s.add_r (out, n_po, 10.0, false);
	s.add_l (n_po, 0, OUT_L, OUT_LSAT, OUT_ISAT);
	s.add_ideal (n_po, 0, n_so, o, 1.0);
	s.add_r (y, n_so, 20.0, false);
	s.add_ideal (n_po, 0, n_to, 0, 0.5);
	s.add_r (bl, n_to, 10.0, false);

	this->n_out_p = y;
	this->n_out_n = o;
	s.add_r (y, 0, 1e6, false);
	s.add_r (o, 0, 1e6, false);
	s.add_r (y, o, 600.0, false);
}

void
AType::build ()
{
	_s = Solver ();
	Solver& s = _s;
	this->n_sp = s.add_fixed_node (0.0);
	this->n_sn = s.add_fixed_node (0.0);

	int inp = s.add_node (), inn = s.add_node ();
	s.add_r (this->n_sp, inp, 75.0, false);
	s.add_r (this->n_sn, inn, 75.0, false);

	int n_c3 = s.add_node (), nph = s.add_node ();
	s.add_c (inp, n_c3, 470e-12);
	s.add_c (inn, n_c3, 470e-12);
	s.add_c (n_c3, 0, 100e-12);
	s.add_r (inp, nph, 6.8e3, false);
	s.add_r (inn, nph, 6.8e3, false);
	s.add_c (nph, 0, 100e-6);
	s.add_r (nph, 0, 150.0, false);

	int n_t1p = s.add_node (), n_t1s = s.add_node (), tp1 = s.add_node ();
	s.add_r (inp, n_t1p, 30.0, false);
	s.add_l (n_t1p, inn, 2.0, 2.0 * MIC_LSAT, MIC_ISAT);
	s.add_ideal (n_t1p, inn, n_t1s, 0, 8.0);
	s.add_r (tp1, n_t1s, 1000.0, false);
	int const n_z = s.add_node ();
	s.add_c (tp1, n_z, 22e-12);
	s.add_r (n_z, 0, 10e3, false);
	s.add_r (tp1, 0, 100e3, false);

	int n = s.add_node (), a = s.add_node (), w = s.add_node (), n_p1 = s.add_node (), g = s.add_node (), n_r11 = s.add_node ();
	s.add_opamp (tp1, n, a, 20e6, 15.0, 3e5, 14.0, 5.0, 1e6);
	s.add_c (a, n, 100e-12);
	this->r_pa = s.add_r (a, w, POT / 2.0, true);
	this->r_pb = s.add_r (w, n_p1, POT / 2.0, true);
	s.add_r (n, w, 1e3, false);
	s.add_r (n_p1, g, 1e3, false);
	s.add_r (n, g, 1e3, false);
	s.add_r (n, n_r11, 100.0, false);
	this->r_high = s.add_r (n_r11, g, 1e9, true);
	s.add_c (g, 0, 1000e-6);
	s.add_c (g, 0, 470e-9);

	int n_l = s.add_node (), b = s.add_node (), n_t2p = s.add_node (), n_t2s = s.add_node ();
	this->n_out_p = s.add_node ();
	this->n_out_n = s.add_node ();
	s.add_c (a, n_l, 1000e-6);
	s.add_r (a, n_l, 39.0, false);
	s.add_l (n_l, b, 6e-6, 0.0, 0.0);
	s.add_r (b, 0, 10e3, false);
	s.add_r (b, n_t2p, 5.0, false);
	s.add_l (n_t2p, 0, 1.0, OUT_LSAT, OUT_ISAT);
	s.add_ideal (n_t2p, 0, n_t2s, this->n_out_n, 2.0);
	s.add_r (this->n_out_p, n_t2s, 20.0, false);
	s.add_r (this->n_out_p, this->n_out_n, 2.2e3, false);
	s.add_r (this->n_out_p, 0, 1e6, false);
	s.add_r (this->n_out_n, 0, 1e6, false);

	int n_pa = s.add_node (), n_pb = s.add_node ();
	s.add_r (this->n_out_p, n_pa, 1e3, false);
	s.add_r (n_pa, n_pb, 220.0, false);
	s.add_r (n_pb, this->n_out_n, 1e3, false);

	s.add_r (this->n_out_p, this->n_out_n, 600.0, false);
}

template <typename T>
Circuit const*
shared ()
{
	static std::once_flag     once;
	static std::unique_ptr<T> c;
	std::call_once (once, [] () {
		std::unique_ptr<T> t (new T);
		if (t->prepare (Circuit::rate)) {
			c = std::move (t);
		}
	});
	return c.get ();
}

} // namespace

Circuit const*
Circuit::get (int kind)
{
	switch (kind) {
		case 1:
			return shared<Brit> ();
		case 2:
			return shared<NType> ();
		case 3:
			return shared<Fsf> ();
		case 4:
			return shared<AType> ();
		default:
			return 0;
	}
}
