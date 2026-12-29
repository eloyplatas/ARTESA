/*
 * Copyright (C) 2026 Eloy Platas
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
 *
 * Cincel comes from ReEQ2 by Justin Johnson, (c) 2021-2026, and its filters from ivantsov-filters,
 * (c) 2025-2026 Yuriy Ivantsov; both MIT. See cincel/LICENSE.
 */

/* Built without -ffast-math: the tables and the comparisons need real IEEE arithmetic. */

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <new>

#include "WDL/fft.h"

#include "ardour/artesa_cincel_dsp.h"

namespace ARDOUR { namespace ArtesaCincel {

namespace {

const int    LOOPS = 1048576; // EEL2's limit for a loop
const double CLOSE = 0.00001; // and its tolerance

inline bool   yes (double x) { return std::fabs (x) >= CLOSE; }
inline bool   same (double a, double b) { return std::fabs (a - b) < CLOSE; }
inline double least (double a, double b) { return a < b ? a : b; }
inline double most (double a, double b) { return a > b ? a : b; }
inline double square (double x) { return x * x; }
inline double signum (double x) { return x > 0 ? 1 : x < 0 ? -1 : 0; }
inline double power (double a, double b) { return std::pow (a, b); }
inline int    times (double n) { return n < 1 ? 0 : n > LOOPS ? LOOPS : (int) n; }
inline double mod (double a, double b)
{
	uint32_t const d = (uint32_t) (int64_t) std::fabs (b);
	return d ? (double) ((uint32_t) (int64_t) std::fabs (a) % d) : 0;
}
inline double band (double a, double b) { return (double) ((int64_t) a & (int64_t) b); }
inline double bor (double a, double b) { return (double) ((int64_t) a | (int64_t) b); }
inline double bxor (double a, double b) { return (double) ((int64_t) a ^ (int64_t) b); }
inline double shl (double a, double b) { return (double) ((int) a << ((int) b & 31)); }
inline double shr (double a, double b) { return (double) ((int) a >> ((int) b & 31)); }

inline double bin64 (char const* s, double at)
{
	double v; memcpy (&v, s + (int) at, 8); return v; // little endian, as the tables
}
inline double bin32 (char const* s, double at)
{
	float v; memcpy (&v, s + (int) at, 4); return v;
}

double time_precise ()
{
	return std::chrono::duration<double> (std::chrono::system_clock::now ().time_since_epoch ()).count ();
}

/* What the instances tell each other (the spectra that Instances and EQ Match show). Each one writes only
 * its own slot; the size covers the JSFX's layout. */
const uint32_t SHARED = 1 << 18;
double         shared_memory[SHARED];

using std::ceil; using std::cos; using std::exp; using std::fabs; using std::floor; using std::log;
using std::log10; using std::sin; using std::sqrt; using std::tan; using std::atan; using std::atan2;
using std::asin; using std::acos;

/* in the order of window_variables () */
#define WINDOW_VARIABLES \
	WINDOW_VARIABLE (gfx_r) WINDOW_VARIABLE (gfx_g) WINDOW_VARIABLE (gfx_b) WINDOW_VARIABLE (gfx_a) WINDOW_VARIABLE (gfx_a2) \
	WINDOW_VARIABLE (gfx_w) WINDOW_VARIABLE (gfx_h) WINDOW_VARIABLE (gfx_x) WINDOW_VARIABLE (gfx_y) WINDOW_VARIABLE (gfx_mode) \
	WINDOW_VARIABLE (gfx_clear) WINDOW_VARIABLE (gfx_texth) WINDOW_VARIABLE (gfx_dest) WINDOW_VARIABLE (gfx_ext_retina) \
	WINDOW_VARIABLE (gfx_ext_flags) WINDOW_VARIABLE (mouse_x) WINDOW_VARIABLE (mouse_y) WINDOW_VARIABLE (mouse_cap) \
	WINDOW_VARIABLE (mouse_wheel) WINDOW_VARIABLE (mouse_hwheel)
const int N_WINDOW_VARIABLES = 20;

#include "cincel/cincel_types.inc"

struct Code {
	typedef Engine::Window Window;
	double* M;
	uint32_t size;
	double  nowhere;
	double  spl[8];

	/* two buffers that the JSFX keeps far away from the rest */
	static const uint32_t HIGH = 15000000, HIGH_SIZE = 16384;
	double high[HIGH_SIZE];

	double srate = 0, samplesblock = 0, play_state = 0, play_position = 0, beat_position = 0, tempo = 120, ts_num = 4, ts_denom = 4;
	double num_ch = 2, pdc_delay = 0, pdc_bot_ch = 0, pdc_top_ch = 0, pdc_midi = 0, ext_noinit = 0, ext_nodenorm = 0, ext_tail_size = 0;
	double trigger = 0;

	/* what the window has, while there is one */
	double  no_window[N_WINDOW_VARIABLES];
#define WINDOW_VARIABLE(x) double* x = 0;
	WINDOW_VARIABLES
#undef WINDOW_VARIABLE
	Window* window = 0;
	char    instance_name[64];

	void set_window (Window* w)
	{
		double* v[N_WINDOW_VARIABLES];
		for (int i = 0; i < N_WINDOW_VARIABLES; ++i) { v[i] = w ? w->variable (i) : &no_window[i]; }
		int i = 0;
#define WINDOW_VARIABLE(x) x = v[i++];
		WINDOW_VARIABLES
#undef WINDOW_VARIABLE
		window = w;
	}
	double api (int function, int n, double** a) { return window ? window->call (function, n, a) : 0; }
	static double lit (int n) { return TEXTS + n; }

	double name_size () { return strnlen (instance_name, sizeof (instance_name)); }
	double name_char (double i) { return i >= 0 && i < sizeof (instance_name) ? (double) (unsigned char) instance_name[(int) i] : 0; }

	enum {
#define API(x) A_##x,
#include "cincel/cincel_api.inc"
#undef API
	};

#include "cincel/cincel_state.inc"

	/* memory: an index anywhere outside reads and writes nothing, as in the JSFX */
	inline double& m (double i)
	{
		uint32_t const k = (uint32_t) (int) (i + CLOSE);
		if (__builtin_expect (k < size, 1)) { return M[k]; }
		return k - HIGH < HIGH_SIZE ? high[k - HIGH] : (nowhere = 0);
	}
	inline double& gm (double i)
	{
		uint32_t const k = (uint32_t) (int) (i + CLOSE);
		return k < SHARED ? shared_memory[k] : (nowhere = 0);
	}
	inline double spl_at (double i)
	{
		uint32_t const k = (uint32_t) (int) (i + CLOSE);
		return k < 8 ? spl[k] : 0;
	}
	bool inside (int64_t at, int64_t n) const { return at >= 0 && n > 0 && at + n <= (int64_t) size; }

	double memset (double at, double v, double n)
	{
		int64_t const a = (int64_t) (at + CLOSE), c = (int64_t) (n + CLOSE);
		if (inside (a, c)) { std::fill (M + a, M + a + c, v); }
		else if (a >= HIGH && a + c <= HIGH + HIGH_SIZE) { std::fill (high + a - HIGH, high + a - HIGH + c, v); }
		return at;
	}
	double memcpy (double to, double from, double n)
	{
		int64_t const a = (int64_t) (to + CLOSE), b = (int64_t) (from + CLOSE), c = (int64_t) (n + CLOSE);
		if (inside (a, c) && inside (b, c)) { memmove (M + a, M + b, c * sizeof (double)); }
		return to;
	}

	/* FFT: WDL's, the one the JSFX uses */
	/* where the FFT puts things in order: the window has its own, since both threads do this at once */
	std::vector<double> scratch, window_scratch;
	static inline thread_local bool drawing = false;

	int bits (double n)
	{
		int b = 0;
		for (int l = (int) (n + 0.0001); l > 1 && b < 15; l >>= 1) { ++b; }
		return b;
	}
	double fft_any (double at, double n, bool inverse)
	{
		int const b = bits (n); int64_t const a = (int64_t) (at + 0.0001);
		if (b >= 4 && inside (a, (int64_t) 2 << b)) { WDL_fft ((WDL_FFT_COMPLEX*) (M + a), 1 << b, inverse); }
		return at;
	}
	double fft (double at, double n) { return fft_any (at, n, false); }
	double ifft (double at, double n) { return fft_any (at, n, true); }
	double fft_real (double at, double n)
	{
		int const b = bits (n); int64_t const a = (int64_t) (at + 0.0001);
		if (b >= 4 && inside (a, (int64_t) 1 << b)) { WDL_real_fft ((WDL_FFT_REAL*) (M + a), 1 << b, 0); }
		return at;
	}
	double permute (double at, double n, bool forward)
	{
		int const b = bits (n); int64_t const a = (int64_t) (at + 0.0001); int const len = 1 << b;
		if (b < 2 || !inside (a, (int64_t) 2 * len)) { return at; }
		double* d = M + a; double* t = drawing ? &window_scratch[0] : &scratch[0];
		::memcpy (t, d, 2 * len * sizeof (double));
		for (int x = 0; x < len; ++x) {
			int const y = WDL_fft_permute (len, x);
			if (forward) { d[2 * x] = t[2 * y]; d[2 * x + 1] = t[2 * y + 1]; }
			else         { d[2 * y] = t[2 * x]; d[2 * y + 1] = t[2 * x + 1]; }
		}
		return at;
	}
	double fft_permute (double at, double n) { return permute (at, n, true); }
	double fft_ipermute (double at, double n) { return permute (at, n, false); }

	/* the state: 32 bit floats in a row */
	std::string* io; size_t io_at; bool io_writing;

	double file_avail () { return io_writing ? -1 : (double) (io->size () > io_at ? (io->size () - io_at) / 4 : 0); }
	double file_var (double& v)
	{
		float f;
		if (io_writing) { f = (float) v; io->append ((char const*) &f, 4); return 1; }
		if (io_at + 4 > io->size ()) { io_at = io->size (); v = 0; return 0; }
		::memcpy (&f, io->data () + io_at, 4); io_at += 4; v = f;
		return 1;
	}
	double file_mem (double at, double n)
	{
		int const c = (int) (n + CLOSE);
		for (int i = 0; i < c; ++i) { if (!file_var (m (at + i))) { return i; } }
		return c;
	}

	uint32_t seed;
	double   random (double n) { seed = seed * 1664525u + 1013904223u; return n * (seed / 4294967296.0); }

#include "cincel/cincel_code.inc"
#include "cincel/cincel_tables.inc"
};

/* the memory the code asks for (checked when it starts) */
const uint32_t MEMORY_SIZE = 8 * 1048576;

} // namespace

std::vector<Slider> const&
sliders ()
{
	static std::vector<Slider> const s = {
#define SLIDER(id, var, normal, lower, upper, step, label, choices) { id, #var, normal, lower, upper, step, label, choices },
#include "cincel/cincel_sliders.inc"
#undef SLIDER
	};
	return s;
}

struct Engine::Impl {
	Code*   code;
	double* slider[257];
	bool    changed;

	Impl (double rate)
	{
		static std::once_flag once;
		std::call_once (once, [] { WDL_fft_init (); });
		/* zeroed: every variable starts at 0, as in the JSFX */
		code = new Code ();
		code->M = (double*) calloc (MEMORY_SIZE, sizeof (double));
		if (!code->M) { delete code; throw std::bad_alloc (); }
		code->size = MEMORY_SIZE;
		code->scratch.resize (2 * 32768); code->window_scratch.resize (2 * 32768);
		code->io = 0; code->seed = (uint32_t) (uintptr_t) this ^ (uint32_t) (time_precise () * 1e6);
		std::fill (slider, slider + 257, (double*) 0);
#define SLIDER(id, var, normal, lower, upper, step, label, choices) slider[id] = &code->var; code->var = normal;
#include "cincel/cincel_sliders.inc"
#undef SLIDER
		code->set_window (0);
		*code->gfx_ext_retina = 1;
		code->srate = rate; code->samplesblock = 1024;
		code->run_init ();
		changed = true;
	}
	~Impl () { free (code->M); delete code; }
};

Engine::Engine (double rate) : _impl (new Impl (rate)) {}
Engine::~Engine () {}

void
Engine::process (float const* const* in, float* const* out, uint32_t n_samples)
{
	Code& c (*_impl->code);
	if (n_samples == 0) { return; }
	c.samplesblock = n_samples;
	c.num_ch = n_in;
	update ();
	c.run_block ();

	const double denormal = c.ext_nodenorm > 0.5 ? 0 : 0.0000000000000001; // as the JSFX host adds
	bool const side = in[2] || in[3] || in[4] || in[5] || in[6] || in[7];
	for (uint32_t i = 0; i < n_samples; ++i) {
		c.spl[0] = (double) in[0][i] + denormal;
		c.spl[1] = (double) in[1][i] + denormal;
		for (uint32_t k = 2; k < 8; ++k) { c.spl[k] = side && in[k] ? (double) in[k][i] + denormal : denormal; }
		c.run_sample ();
		float const l = (float) c.spl[0], r = (float) c.spl[1];
		out[0][i] = l; out[1][i] = r;
	}
}

void
Engine::set (int s, double v)
{
	if (s < 1 || s > 256 || !_impl->slider[s] || *_impl->slider[s] == v) { return; }
	*_impl->slider[s] = v;
	_impl->changed = true;
}

double Engine::get (int s) const { return s < 1 || s > 256 || !_impl->slider[s] ? 0 : *_impl->slider[s]; }
void Engine::set_play_state (int p) { _impl->code->play_state = p; }
uint32_t Engine::latency () const { double const l = _impl->code->pdc_delay; return l > 0 ? (uint32_t) (l + 0.5) : 0; }
double Engine::rate () const { return _impl->code->srate; }

void
Engine::update ()
{
	if (_impl->changed) {
		_impl->changed = false;
		_impl->code->run_slider ();
	}
}

void
Engine::save (State& s)
{
	Code& c (*_impl->code);
	/* the state has both the sliders and what is made from them */
	update ();
	s.data.clear (); s.sliders.clear ();
	c.io = &s.data; c.io_at = 0; c.io_writing = true;
	c.run_serialize ();
	c.io = 0;
	for (auto const& i : sliders ()) { s.sliders.push_back (std::make_pair (i.id, *_impl->slider[i.id])); }
}

void
Engine::load (State const& s)
{
	Code& c (*_impl->code);
	for (auto const& i : sliders ()) { *_impl->slider[i.id] = i.normal; }
	for (auto const& i : s.sliders) { if (i.first > 0 && i.first < 257 && _impl->slider[i.first]) { *_impl->slider[i.first] = i.second; } }
	std::string d (s.data);
	c.io = &d; c.io_at = 0; c.io_writing = false;
	c.run_serialize ();
	c.io = 0;
	_impl->changed = true;
}

void
Engine::replaces (Engine const& old)
{
	_impl->code->Pub_RT = old._impl->code->Pub_RT;
}

std::vector<char const*> const&
Engine::Window::functions ()
{
	static std::vector<char const*> const v = {
#define API(x) #x,
#include "cincel/cincel_api.inc"
#undef API
	};
	return v;
}

std::vector<char const*> const&
Engine::Window::variables ()
{
	static std::vector<char const*> const v = {
#define WINDOW_VARIABLE(x) #x,
	WINDOW_VARIABLES
#undef WINDOW_VARIABLE
	};
	return v;
}

std::vector<char const*> const&
Engine::Window::texts ()
{
	static std::vector<char const*> const v = {
#define TEXT(x) x,
#include "cincel/cincel_text.inc"
#undef TEXT
	};
	return v;
}

int Engine::Window::first_text () { return (int) Code::TEXTS; }
int Engine::Window::width () { return Code::WINDOW_WIDTH; }
int Engine::Window::height () { return Code::WINDOW_HEIGHT; }

void
Engine::set_window (Window* w)
{
	Code& c (*_impl->code);
	double const flags = *c.gfx_ext_flags;
	c.set_window (w);
	*c.gfx_ext_flags = flags;
	if (w) {
		*c.gfx_ext_retina = 1;
		c.run_texts ();
		w->set_text ((int) Code::s_instance_name, c.instance_name);
	}
}

void
Engine::draw ()
{
	Code& c (*_impl->code);
	if (!c.window) { return; }
	Code::drawing = true;
	c.run_gfx ();
	Code::drawing = false;
	set_name (c.window->text ((int) Code::s_instance_name));
}

bool Engine::typing () const { return _impl->code->ui_popup == 9 || _impl->code->ui_inst_edit != 0; }
std::string Engine::name () const { return std::string (_impl->code->instance_name, (size_t) _impl->code->name_size ()); }

void
Engine::set_name (std::string const& s)
{
	Code& c (*_impl->code);
	if (s != name ()) {
		/* the audio thread reads it, a letter at a time */
		strncpy (c.instance_name, s.c_str (), sizeof (c.instance_name) - 1);
		if (c.window) { c.window->set_text ((int) Code::s_instance_name, c.instance_name); }
	}
}

double*
Engine::variable (char const* name)
{
#ifdef CINCEL_TEST
	static struct { char const* n; size_t at; } const all[] = {
#define VAR(n, x) { n, __builtin_offsetof (Code, x) },
#include "cincel/cincel_vars.inc"
#undef VAR
	};
	for (auto const& v : all) { if (!strcasecmp (name, v.n)) { return (double*) ((char*) _impl->code + v.at); } }
#endif
	return 0;
}

double*
Engine::memory (char const* array, uint32_t index)
{
	double* a = variable (array);
	return a ? &_impl->code->m (*a + index) : 0;
}

} } // namespace
