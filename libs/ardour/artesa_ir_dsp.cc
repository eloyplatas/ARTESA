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

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

#include <fftw3.h>
#include <glib.h>
#include <glib/gstdio.h>
#include <pthread.h>
#include <samplerate.h>
#include <sndfile.h>

#include "pbd/failed_constructor.h"
#include "pbd/mutex.h"
#include "pbd/pthread_utils.h"

#include "ardour/ardour.h"
#include "ardour/artesa_ir_dsp.h"

#include "pbd/i18n.h"

using namespace ARDOUR;
using namespace ARDOUR::ArtesaIR;

/* ****************************************************************************
 * files
 */

std::string
IRData::file_hash (std::string const& path)
{
	FILE* f = g_fopen (path.c_str (), "rb");
	if (!f) {
		return "";
	}
	GChecksum* cs = g_checksum_new (G_CHECKSUM_SHA1);
	guchar     buf[65536];
	size_t     n;
	while ((n = fread (buf, 1, sizeof (buf), f)) > 0) {
		g_checksum_update (cs, buf, n);
	}
	const bool  ok = !ferror (f);
	std::string rv = g_checksum_get_string (cs);
	g_checksum_free (cs);
	fclose (f);
	return ok ? rv : "";
}

std::shared_ptr<IRData>
IRData::load (std::string const& path, double sample_rate, double max_seconds, std::string& err)
{
	std::shared_ptr<IRData> nil;
	SF_INFO                 info;
	memset (&info, 0, sizeof (info));

	SNDFILE* sf = sf_open (path.c_str (), SFM_READ, &info);
	if (!sf) {
		err = sf_strerror (0);
		return nil;
	}
	if (info.channels < 1 || info.channels > 8 || info.samplerate < 1) {
		sf_close (sf);
		err = _("not a usable impulse response (1 to 8 channels)");
		return nil;
	}

	const uint32_t   nch = info.channels;
	const sf_count_t max = (sf_count_t) ceil (max_seconds * info.samplerate);

	/* the length in the header is not always known, or right */
	std::vector<float> data;
	std::vector<float> chunk (4096 * nch);
	sf_count_t         got = 0;
	while (got < max) {
		const sf_count_t n = sf_readf_float (sf, &chunk[0], std::min<sf_count_t> (4096, max - got));
		if (n <= 0) {
			break;
		}
		data.insert (data.end (), chunk.begin (), chunk.begin () + n * nch);
		got += n;
	}
	sf_close (sf);

	if (got < 1) {
		err = _("the file is empty");
		return nil;
	}

	float peak = 0;
	for (float& s : data) {
		/* files can hold anything, and a NaN would stay in the filters.
		 * (Bit test, the build may use -ffast-math) */
		uint32_t u;
		memcpy (&u, &s, sizeof (u));
		if ((u & 0x7f800000u) == 0x7f800000u) {
			s = 0;
		}
		peak = std::max (peak, fabsf (s));
	}
	if (peak <= 0) {
		err = _("the file is silent");
		return nil;
	}

	if (fabs (info.samplerate - sample_rate) > 0.5) {
		const double ratio = sample_rate / info.samplerate;
		if (!src_is_valid_ratio (ratio)) {
			err = _("cannot convert the sample rate");
			return nil;
		}
		const long         nout = (long) ceil (got * ratio) + 16;
		std::vector<float> res (nout * nch);
		SRC_DATA           d;
		memset (&d, 0, sizeof (d));
		d.data_in       = &data[0];
		d.data_out      = &res[0];
		d.input_frames  = got;
		d.output_frames = nout;
		d.src_ratio     = ratio;
		if (int e = src_simple (&d, SRC_SINC_BEST_QUALITY, nch)) {
			err = src_strerror (e);
			return nil;
		}
		got = d.output_frames_gen;
		res.resize (got * nch);
		/* the sum of a response grows with the number of samples */
		for (float& s : res) {
			s /= ratio;
		}
		data.swap (res);
		if (got < 1) {
			err = _("the file is empty");
			return nil;
		}
	}

	/* silence at the end costs CPU for nothing */
	const float floor = peak * 1e-5f; /* -100 dB */
	sf_count_t  end   = got;
	while (end > 1) {
		bool quiet = true;
		for (uint32_t c = 0; c < nch; ++c) {
			quiet = quiet && fabsf (data[(end - 1) * nch + c]) < floor;
		}
		if (!quiet) {
			break;
		}
		--end;
	}

	std::shared_ptr<IRData> rv (new IRData);
	rv->sample_rate      = sample_rate;
	rv->file_sample_rate = info.samplerate;
	rv->hash             = file_hash (path);
	rv->channels.resize (nch);
	for (uint32_t c = 0; c < nch; ++c) {
		rv->channels[c].resize (end);
		for (sf_count_t i = 0; i < end; ++i) {
			rv->channels[c][i] = data[i * nch + c];
		}
	}
	return rv;
}

/* ****************************************************************************
 * analysis
 */

namespace {

/** real FFT with its plans */
struct FFT {
	FFT (uint32_t n)
		: size (n)
		, time (fftwf_alloc_real (n))
		, freq (fftwf_alloc_complex (n / 2 + 1))
	{
		PBD::Mutex::Lock lk (ARDOUR::fft_planner_lock);
		fwd = fftwf_plan_dft_r2c_1d (n, time, freq, FFTW_ESTIMATE);
		inv = fftwf_plan_dft_c2r_1d (n, freq, time, FFTW_ESTIMATE);
	}
	~FFT ()
	{
		{
			PBD::Mutex::Lock lk (ARDOUR::fft_planner_lock);
			fftwf_destroy_plan (fwd);
			fftwf_destroy_plan (inv);
		}
		fftwf_free (time);
		fftwf_free (freq);
	}
	void forward (std::vector<float> const& d)
	{
		const size_t n = std::min<size_t> (d.size (), size);
		std::copy (d.begin (), d.begin () + n, time);
		std::fill (time + n, time + size, 0.f);
		fftwf_execute (fwd);
	}

	uint32_t       size;
	float*         time;
	fftwf_complex* freq;
	fftwf_plan     fwd;
	fftwf_plan     inv;
};

uint32_t
power_of_two (size_t n)
{
	uint32_t p = 1;
	while (p < n) {
		p <<= 1;
	}
	return p;
}

} // namespace

float
ArtesaIR::loudness_gain (std::vector<std::vector<float> const*> const& irs, double sample_rate)
{
	size_t len = 0;
	for (auto const& i : irs) {
		len = std::max (len, i->size ());
	}
	if (len == 0) {
		return 1.f;
	}

	FFT    fft (std::max<uint32_t> (8192, power_of_two (len)));
	double sum  = 0;
	double norm = 0;
	for (auto const& ir : irs) {
		fft.forward (*ir);
		for (uint32_t b = 1; b <= fft.size / 2; ++b) {
			const double f = b * sample_rate / fft.size;
			if (f < 60 || f > 12000) {
				continue;
			}
			const double w = 1.0 / f;
			sum  += w * ((double)fft.freq[b][0] * fft.freq[b][0] + (double)fft.freq[b][1] * fft.freq[b][1]);
			norm += w;
		}
	}
	if (sum <= 0 || norm <= 0) {
		return 1.f;
	}
	const double g = sqrt (norm / sum);
	return (float) std::min (1000., std::max (.0001, g));
}

std::vector<std::complex<float>>
ArtesaIR::spectrum (std::vector<float> const& ir, uint32_t fft_size)
{
	FFT fft (fft_size);
	fft.forward (ir);
	std::vector<std::complex<float>> rv (fft_size / 2 + 1);
	for (uint32_t b = 0; b < rv.size (); ++b) {
		rv[b] = std::complex<float> (fft.freq[b][0], fft.freq[b][1]);
	}
	return rv;
}

Alignment
ArtesaIR::align (std::vector<float> const& a, std::vector<float> const& b, double sample_rate, double max_delay)
{
	Alignment rv = { false, 0, 0, false };
	if (a.empty () || b.empty ()) {
		return rv;
	}

	const int      max_lag = (int) floor (max_delay * sample_rate);
	const uint32_t n       = power_of_two (a.size () + b.size () + max_lag + 1);
	FFT            fft (std::max<uint32_t> (4096, n));

	fft.forward (a);
	std::vector<float> ar (fft.size / 2 + 1), ai (fft.size / 2 + 1);
	for (uint32_t k = 0; k <= fft.size / 2; ++k) {
		ar[k] = fft.freq[k][0];
		ai[k] = fft.freq[k][1];
	}

	fft.forward (b);
	for (uint32_t k = 0; k <= fft.size / 2; ++k) {
		/* A * conj (B), weighted like a guitar: pink, 80 Hz to 6 kHz */
		const double f  = k * sample_rate / fft.size;
		const float  w  = (f < 80 || f > 6000) ? 0.f : 1.f / f;
		const float  br = fft.freq[k][0];
		const float  bi = fft.freq[k][1];
		fft.freq[k][0]  = w * (ar[k] * br + ai[k] * bi);
		fft.freq[k][1]  = w * (ai[k] * br - ar[k] * bi);
	}
	fftwf_execute (fft.inv);

	/* time[lag]: how well B, moved by lag, matches A */
	auto at = [&] (int lag) -> float { return fft.time[lag < 0 ? lag + (int)fft.size : lag]; };

	int   best = 0;
	float peak = 0;
	for (int lag = -max_lag; lag <= max_lag; ++lag) {
		if (fabsf (at (lag)) > peak) {
			peak = fabsf (at (lag));
			best = lag;
		}
	}
	if (peak <= 0) {
		return rv;
	}

	double lag = best;
	if (best > -max_lag && best < max_lag) {
		/* parabola through the peak: finer than one sample */
		const double y0 = fabsf (at (best - 1)), y1 = fabsf (at (best)), y2 = fabsf (at (best + 1));
		const double d  = y0 - 2 * y1 + y2;
		if (d < 0) {
			lag += std::max (-.5, std::min (.5, .5 * (y0 - y2) / d));
		}
	}

	rv.valid    = true;
	rv.invert_b = at (best) < 0;
	rv.delay_a  = lag < 0 ? -lag / sample_rate : 0;
	rv.delay_b  = lag > 0 ? lag / sample_rate : 0;
	return rv;
}

/* ****************************************************************************
 * convolution
 */

static void*
probe_thread (void*)
{
	return 0;
}

/** zita-convolver waits forever for threads that the system did not allow to
 *  start, so check first whether realtime threads are allowed. */
static bool
realtime_threads_allowed (int prio)
{
	pthread_attr_t     attr;
	struct sched_param parm;
	pthread_t          t;

	memset (&parm, 0, sizeof (parm));
	parm.sched_priority = prio;
	pthread_attr_init (&attr);
	pthread_attr_setschedpolicy (&attr, PBD_SCHED_FIFO);
	pthread_attr_setschedparam (&attr, &parm);
	pthread_attr_setinheritsched (&attr, PTHREAD_EXPLICIT_SCHED);
	const bool ok = 0 == pthread_create (&t, &attr, probe_thread, 0);
	if (ok) {
		pthread_join (t, 0);
	}
	pthread_attr_destroy (&attr);
	return ok;
}

Engine::Engine (uint32_t n_in, uint32_t n_out, std::vector<Path> const& paths, uint32_t block_size, bool threads)
	: _n_in (n_in)
	, _n_out (n_out)
	, _length (0)
	, _block (64)
	, _offset (0)
	, _tail (false)
{
	while (_block < block_size && _block < 256) {
		_block <<= 1;
	}

	for (auto const& p : paths) {
		if (p.in >= n_in || p.out >= n_out || p.ir.empty ()) {
			continue;
		}
		_length = std::max<uint32_t> (_length, p.ir.size ());
		Head h;
		h.in  = p.in;
		h.out = p.out;
		h.ir.assign (p.ir.begin (), p.ir.begin () + std::min<size_t> (p.ir.size (), _block));
		_heads.push_back (h);
	}

	_history.resize (n_in);
	for (auto& h : _history) {
		h.assign (2 * _block, 0.f);
	}

	if (_length <= _block) {
		return;
	}

	using ArdourZita::Convproc;

	PBD::Mutex::Lock lk (ARDOUR::fft_planner_lock);

	const uint32_t max_part = threads ? (uint32_t) Convproc::MAXPART : _block;
	_proc.set_options (0);
	int rv = _proc.configure (n_in, n_out, _length - _block, _block, _block, max_part, 0);

	for (auto const& p : paths) {
		if (rv != 0) {
			break;
		}
		if (p.in >= n_in || p.out >= n_out || p.ir.size () <= _block) {
			continue;
		}
		std::vector<float> t (p.ir.begin () + _block, p.ir.end ());
		rv = _proc.impdata_create (p.in, p.out, 1, &t[0], 0, t.size ());
	}

	if (rv == 0) {
		const int prio = pbd_absolute_rt_priority (PBD_SCHED_FIFO, PBD_RT_PRI_PROC);
		if (!threads || realtime_threads_allowed (prio)) {
			rv = _proc.start_process (prio, PBD_SCHED_FIFO);
		} else {
			rv = _proc.start_process (0, SCHED_OTHER);
		}
	}
	if (rv != 0) {
		_proc.stop_process ();
		_proc.cleanup ();
		throw failed_constructor ();
	}
	_tail = true;
}

Engine::~Engine ()
{
	if (_tail) {
		_proc.stop_process ();
		PBD::Mutex::Lock lk (ARDOUR::fft_planner_lock);
		_proc.cleanup ();
	}
}

void
Engine::clear ()
{
	for (auto& h : _history) {
		std::fill (h.begin (), h.end (), 0.f);
	}
	if (_tail) {
		_proc.clear_history ();
	}
	/* _offset stays, it is the position in zita-convolver's block */
}

void
Engine::run (float const* const* in, float* const* out, uint32_t n_samples)
{
	uint32_t done = 0;

	while (done < n_samples) {
		const uint32_t n = std::min (n_samples - done, _block - _offset);

		/* the newest input goes to the second half of the history */
		for (uint32_t c = 0; c < _n_in; ++c) {
			memcpy (&_history[c][_block], &in[c][done], n * sizeof (float));
		}

		for (uint32_t c = 0; c < _n_out; ++c) {
			if (_tail) {
				memcpy (&out[c][done], _proc.outdata (c) + _offset, n * sizeof (float));
			} else {
				memset (&out[c][done], 0, n * sizeof (float));
			}
		}

		for (auto const& h : _heads) {
			float const* const x   = &_history[h.in][_block];
			float* const       o   = &out[h.out][done];
			const uint32_t     len = h.ir.size ();
			for (uint32_t k = 0; k < len; ++k) {
				const float        g = h.ir[k];
				float const* const y = x - k;
				for (uint32_t i = 0; i < n; ++i) {
					o[i] += g * y[i];
				}
			}
		}

		for (uint32_t c = 0; c < _n_in; ++c) {
			if (_tail) {
				memcpy (_proc.inpdata (c) + _offset, &in[c][done], n * sizeof (float));
			}
			memmove (&_history[c][0], &_history[c][n], _block * sizeof (float));
		}

		_offset += n;
		done    += n;

		if (_offset == _block) {
			if (_tail) {
				_proc.process ();
			}
			_offset = 0;
		}
	}
}

/* ****************************************************************************
 * filter
 */

void
Filter::set (double hz, double sample_rate)
{
	const double f = std::min (hz, sample_rate * .49);
	_g  = tan (M_PI * f / sample_rate);
	_a1 = 1.f / (1.f + _g * (_g + _k));
}

void
Filter::run_highpass (float* d, uint32_t n)
{
	for (uint32_t i = 0; i < n; ++i) {
		const float hp = (d[i] - (_g + _k) * _s1 - _s2) * _a1;
		const float bp = _g * hp + _s1;
		const float lp = _g * bp + _s2;
		_s1  = _g * hp + bp;
		_s2  = _g * bp + lp;
		d[i] = hp;
	}
}

void
Filter::run_lowpass (float* d, uint32_t n)
{
	for (uint32_t i = 0; i < n; ++i) {
		const float hp = (d[i] - (_g + _k) * _s1 - _s2) * _a1;
		const float bp = _g * hp + _s1;
		const float lp = _g * bp + _s2;
		_s1  = _g * hp + bp;
		_s2  = _g * bp + lp;
		d[i] = lp;
	}
}

/* ****************************************************************************
 * delay
 */

void
FineDelay::resize (uint32_t max_samples)
{
	const uint32_t n = power_of_two (max_samples + 8);
	_buf.assign (n, 0.f);
	_mask = n - 1;
	_pos  = 0;
}

void
FineDelay::clear ()
{
	std::fill (_buf.begin (), _buf.end (), 0.f);
}

void
FineDelay::reset (float samples)
{
	_cur = _next = samples;
	_fade = 0;
}

inline float
FineDelay::read (float d) const
{
	/* cubic interpolation between four samples; around the wanted one, or for
	 * less than a sample (the next one is not known yet) the last four */
	int   i = (int) d;
	float t = d - i;
	if (t == 0.f) {
		return _buf[(_pos - i) & _mask];
	}
	if (i > 0) {
		--i;
		t += 1.f;
	}
	const float x0 = _buf[(_pos - i) & _mask];
	const float x1 = _buf[(_pos - i - 1) & _mask];
	const float x2 = _buf[(_pos - i - 2) & _mask];
	const float x3 = _buf[(_pos - i - 3) & _mask];
	const float a = t - 1.f, b = t - 2.f, c = t - 3.f;
	return -x0 * a * b * c * (1.f / 6.f) + x1 * t * b * c * .5f - x2 * t * a * c * .5f + x3 * t * a * b * (1.f / 6.f);
}

void
FineDelay::run (float* buf, uint32_t n, float samples)
{
	const float max = (float) _mask - 6.f;
	samples         = std::max (0.f, std::min (max, samples));

	for (uint32_t s = 0; s < n; ++s) {
		_buf[_pos] = buf[s];
		if (_fade == 0 && samples != _cur) {
			_next = samples;
			_fade = fade_length;
		}
		if (_fade > 0) {
			const float g = (float) _fade / fade_length;
			buf[s]        = g * read (_cur) + (1.f - g) * read (_next);
			if (--_fade == 0) {
				_cur = _next;
			}
		} else {
			buf[s] = read (_cur);
		}
		_pos = (_pos + 1) & _mask;
	}
}
