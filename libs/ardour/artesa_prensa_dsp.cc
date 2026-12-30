/*
 * Copyright (C) 2026 Eloy Platas
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

/* Artesa: Prensa, the compressor of Eloy Platas, for artesa_prensa_plugin.cc.
 * What Processor.cpp does in the VST3: from the parameters to the engine.
 * Compiled for AVX2 and FMA: nothing of this may run without Engine::cpu_ok (). */

#include <algorithm>
#include <cmath>
#include <cstring>

#include "ardour/artesa_prensa_dsp.h"

#ifdef __AVX2__

#include <xmmintrin.h>

#include "prensa/dsp/Core.h"

namespace ARDOUR {
namespace ArtesaPrensa {

using std::string;

static_assert ((int) prensa::mGlue == Glue && (int) prensa::mBrick == Brickwall && (int) prensa::mMu == VariMu, "modes");
static_assert ((int) prensa::chMS == MidSide && (int) prensa::chSide == OnlySide, "channels");

/* ------------------------------------------------- from values to controls */

namespace {

struct BankIndex {
	int thr, drive, makeup, cl_ratio, cl_knee, cl_atk, cl_rel, cl_hold, cl_det, cl_auto, fet_ratio, fet_atk, fet_rel, fet_auto;
	int di_ratio, di_atk, di_rel, op_mode, op_cell, op_emph, bus_ratio, bus_atk, bus_rel;
	int ds_ratio, ds_atk, ds_rel, ds_dhp, ds_dband, ds_dist, ds_ahp, mu_knee, mu_time, gl_ratio, gl_speed;

	BankIndex (string const& s)
	{
#define I(x) x = find_param (s + #x)
		I (thr); I (drive); I (makeup); I (cl_ratio); I (cl_knee); I (cl_atk); I (cl_rel); I (cl_hold); I (cl_det); I (cl_auto);
		I (fet_ratio); I (fet_atk); I (fet_rel); I (fet_auto); I (di_ratio); I (di_atk); I (di_rel); I (op_mode); I (op_cell); I (op_emph);
		I (bus_ratio); I (bus_atk); I (bus_rel); I (ds_ratio); I (ds_atk); I (ds_rel); I (ds_dhp); I (ds_dband); I (ds_dist); I (ds_ahp);
		I (mu_knee); I (mu_time); I (gl_ratio); I (gl_speed);
#undef I
	}
};

struct Index {
	BankIndex mid, side;
	int       mode, os, chan, ext, listen, link, mix, match, delta, bypass, schpf, sclpf, bw_thr, bw_ceil, bw_look, bw_rel, bw_det, bw_auto;

	Index ()
		: mid ("")
		, side ("s_")
	{
#define I(x) x = find_param (#x)
		I (mode); I (os); I (chan); I (ext); I (listen); I (link); I (mix); I (match); I (delta); I (bypass); I (schpf); I (sclpf);
		I (bw_thr); I (bw_ceil); I (bw_look); I (bw_rel); I (bw_det); I (bw_auto);
#undef I
	}
};

Index const&
index_of ()
{
	static Index const i;
	return i;
}

int  step (float v) { return lrintf (v); }
bool on (float v) { return v > .5f; }

void
read_bank (prensa::Bank& b, BankIndex const& x, Index const& at, float const* v)
{
	b.c.thr   = v[x.thr];
	b.c.drive = v[x.drive];
	b.c.link  = on (v[at.link]);
	b.c.schpf = v[at.schpf] < 20.5 ? 0 : v[at.schpf];
	b.c.sclpf = v[at.sclpf] > 19900 ? 0 : v[at.sclpf];
	b.makeup  = v[x.makeup];

	b.clean.ratio     = v[x.cl_ratio];
	b.clean.knee      = v[x.cl_knee];
	b.clean.attackMs  = v[x.cl_atk];
	b.clean.releaseMs = v[x.cl_rel];
	b.clean.holdMs    = v[x.cl_hold];
	b.clean.det       = step (v[x.cl_det]);
	b.clean.autoRel   = on (v[x.cl_auto]);

	b.fet.ratioIdx  = step (v[x.fet_ratio]);
	b.fet.attackMs  = v[x.fet_atk];
	b.fet.releaseMs = v[x.fet_rel];
	b.fet.autoRel   = on (v[x.fet_auto]);

	b.diode.ratioIdx = step (v[x.di_ratio]);
	b.diode.attackMs = on (v[x.di_atk]) ? 6 : 3;
	b.diode.relIdx   = step (v[x.di_rel]);

	b.mu.knee   = 4 * (double) v[x.mu_knee];
	b.mu.relIdx = step (v[x.mu_time]);

	b.opto = { on (v[x.op_mode]), v[x.op_emph], step (v[x.op_cell]) };
	b.bus  = { step (v[x.bus_ratio]), step (v[x.bus_atk]), step (v[x.bus_rel]) };
	b.dist = { step (v[x.ds_ratio]), v[x.ds_atk], v[x.ds_rel], on (v[x.ds_dhp]), on (v[x.ds_dband]), on (v[x.ds_ahp]), step (v[x.ds_dist]) };
	b.glue = { v[x.gl_ratio], v[x.gl_speed] };
}

prensa::Params
controls (float const* v)
{
	Index const&   at (index_of ());
	prensa::Params p;
	read_bank (p, at.mid, at, v);
	read_bank (p.side, at.side, at, v);
	p.mode            = step (v[at.mode]);
	p.os              = step (v[at.os]);
	p.channels        = step (v[at.chan]);
	p.ext             = on (v[at.ext]);
	p.listen          = on (v[at.listen]);
	p.mix             = v[at.mix];
	p.match           = on (v[at.match]);
	p.delta           = on (v[at.delta]);
	p.bypass          = on (v[at.bypass]);
	p.brickThr        = v[at.bw_thr];
	p.ceiling         = v[at.bw_ceil];
	p.brick.releaseMs = v[at.bw_rel];
	p.brick.autoRel   = on (v[at.bw_auto]);
	p.brick.det       = step (v[at.bw_det]);
	p.brick.lookMs    = v[at.bw_look];
	return p;
}

/** No denormals while it runs, whatever Artesa's preferences say: the engine was tested that way */
struct Quick {
	unsigned const was;
	Quick () : was (_mm_getcsr ()) { _mm_setcsr (was | 0x8040); }
	~Quick () { _mm_setcsr (was); }
};

} // anonymous namespace

/* ----------------------------------------------------------------- engine */

struct Engine::Impl {
	prensa::Core       core;
	std::vector<float> last, mid;
	int                os;
};

Engine::Engine (double rate, float const* values, bool fade_in)
	: _i (new Impl)
{
	size_t const n = params ().size ();
	_i->last.assign (values, values + n);
	_i->mid = _i->last;
	_i->os  = step (values[index_of ().os]);
	_i->core.prepare (rate, controls (values), fade_in);
}

Engine::~Engine ()
{
}

void
Engine::process (float const* now, float* l, float* r, float const* kl, float const* kr, uint32_t n)
{
	Quick const              quick;
	std::vector<Param> const& ps (params ());
	std::vector<float>&      last (_i->last);
	std::vector<float>&      mid (_i->mid);
	size_t const             bytes = ps.size () * sizeof (float);

	if (memcmp (now, last.data (), bytes) == 0) {
		_i->core.process (l, r, n, kl, kr);
		return;
	}
	uint32_t const piece = prensa::Core::kChunk;
	for (uint32_t from = 0; from < n; from += piece) {
		uint32_t const len = std::min (piece, n - from);
		float const    way = float (from + len) / float (n);
		for (size_t i = 0; i < ps.size (); ++i) {
			mid[i] = ps[i].kind == Param::Dial && way < 1 ? last[i] + way * (now[i] - last[i]) : now[i];
		}
		_i->core.set (controls (mid.data ()));
		_i->core.process (l + from, r + from, len, kl ? kl + from : 0, kr ? kr + from : 0);
	}
	memcpy (last.data (), now, bytes);
}

void Engine::silence () { _i->core.silence (); }
int  Engine::latency (float const* v) const { return _i->core.latency (step (v[index_of ().mode])); }
bool Engine::fits (float const* v) const { return step (v[index_of ().os]) == _i->os; }

void     Engine::measure_match () { _i->core.measureAgain (); }
double   Engine::measuring () const { return _i->core.measuring (); }
unsigned Engine::measured () const { return _i->core.measured (); }
bool     Engine::match_stale (float const* v) const { return _i->core.matchStale (controls (v)); }
string   Engine::match_state () const { return _i->core.matchState (); }
void     Engine::set_match_state (string const& s) { _i->core.setMatchState (s); }

Meters
Engine::meters ()
{
	prensa::Core& c (_i->core);
	Meters        m;
	for (int i = 0; i < 2; ++i) {
		m.in[i]         = c.inPk[i].exchange (0);
		m.out[i]        = c.outPk[i].exchange (0);
		m.mid_side[i]   = c.msPk[i].exchange (0);
		m.distortion[i] = c.thdPct[i].load ();
	}
	m.key            = c.keyPk.exchange (0);
	m.reduction      = c.grNow.exchange (0);
	m.reduction_side = c.grSide.exchange (0);
	m.match          = c.matchDb.load ();
	return m;
}

unsigned
Engine::frames () const
{
	return _i->core.histW.load (std::memory_order_acquire);
}

Frame
Engine::frame (unsigned i) const
{
	prensa::Frame const& f (_i->core.hist[i % prensa::Core::kHist]);
	return { f.in, f.out, f.gr, f.side };
}

/* ------------------------------------------------------------------ curve */

struct Curve::Impl {
	prensa::StaticCurve curve;
};

Curve::Curve ()
	: _i (new Impl)
{
}

Curve::~Curve ()
{
}

void
Curve::run (float const* values, bool side, float const* in, float* out, int n)
{
	prensa::Params p (controls (values));
	if (side) {
		static_cast<prensa::Bank&> (p) = p.side;
	}
	bool const   limiter = p.mode == prensa::mBrick;
	double const made    = limiter ? p.ceiling - p.brickThr : p.makeup;
	_i->curve.reduction (p, p, in, out, n);
	for (int i = 0; i < n; ++i) {
		double const dry = pow (10., in[i] / 20), wet = pow (10., (in[i] - out[i] + made) / 20);
		double const y = limiter ? wet : dry + (wet - dry) * p.mix;
		out[i]         = y > 1e-7 ? 20 * log10 (y) : -150;
	}
}

void
distressor_times (float attack, float release, int ratio, double& a, double& r)
{
	a = prensa::Distressor::attackSec (attack, ratio) * 1000;
	r = prensa::Distressor::releaseSec (release, ratio) * 1000;
}

} // namespace ArtesaPrensa
} // namespace ARDOUR

#else /* another kind of processor: Engine::cpu_ok () is false there, and nobody calls these */

namespace ARDOUR {
namespace ArtesaPrensa {

struct Engine::Impl {};
struct Curve::Impl {};

Engine::Engine (double, float const*, bool) {}
Engine::~Engine () {}
void        Engine::process (float const*, float*, float*, float const*, float const*, uint32_t) {}
void        Engine::silence () {}
int         Engine::latency (float const*) const { return 0; }
bool        Engine::fits (float const*) const { return true; }
void        Engine::measure_match () {}
double      Engine::measuring () const { return 0; }
unsigned    Engine::measured () const { return 0; }
bool        Engine::match_stale (float const*) const { return false; }
std::string Engine::match_state () const { return ""; }
void        Engine::set_match_state (std::string const&) {}
Meters      Engine::meters () { return Meters (); }
unsigned    Engine::frames () const { return 0; }
Frame       Engine::frame (unsigned) const { return Frame (); }

Curve::Curve () {}
Curve::~Curve () {}
void Curve::run (float const*, bool, float const* in, float* out, int n) { std::copy (in, in + n, out); }

void distressor_times (float, float, int, double& a, double& r) { a = r = 0; }

} // namespace ArtesaPrensa
} // namespace ARDOUR

#endif
