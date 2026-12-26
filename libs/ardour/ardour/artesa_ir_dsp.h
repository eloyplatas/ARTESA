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

/* Artesa: signal processing of the impulse-response effects (Pantalla and
 * Reverb IR). Nothing here knows about sessions or plugins. */

#ifndef _ardour_artesa_ir_dsp_h_
#define _ardour_artesa_ir_dsp_h_

#include <complex>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "zita-convolver/zita-convolver.h"

#include "ardour/libardour_visibility.h"

namespace ARDOUR { namespace ArtesaIR {

/** An impulse response file in memory, at the session's sample rate */
struct LIBARDOUR_API IRData {
	std::vector<std::vector<float>> channels;
	double                          sample_rate      = 0;
	double                          file_sample_rate = 0;
	std::string                     hash; /**< of the file's contents */

	size_t length () const { return channels.empty () ? 0 : channels.front ().size (); }

	/** Read a file. Longer than max_seconds: the rest is left out.
	 *  Returns null, and sets err, if it cannot be read. */
	static std::shared_ptr<IRData> load (std::string const& path, double sample_rate, double max_seconds, std::string& err);

	/** contents hash of a file, empty if it cannot be read */
	static std::string file_hash (std::string const& path);
};

/** Gain that makes pink noise between 60 Hz and 12 kHz as loud after the
 *  convolution as before it. The kernels share the gain. */
LIBARDOUR_API float loudness_gain (std::vector<std::vector<float> const*> const&, double sample_rate);

/** Spectrum with fft_size / 2 + 1 bins (a power of two; longer responses are cut) */
LIBARDOUR_API std::vector<std::complex<float>> spectrum (std::vector<float> const&, uint32_t fft_size);

struct LIBARDOUR_API Alignment {
	bool   valid;
	double delay_a; /**< seconds to add to A */
	double delay_b; /**< seconds to add to B */
	bool   invert_b;
};

/** Delay (up to max_delay seconds) and polarity with which two impulse
 *  responses add up best over the range of a guitar. */
LIBARDOUR_API Alignment align (std::vector<float> const& a, std::vector<float> const& b, double sample_rate, double max_delay);

/** One path of a convolution matrix */
struct Path {
	uint32_t           in;
	uint32_t           out;
	std::vector<float> ir;
};

/** Convolution without latency, for any number of samples per call.
 *
 *  The first samples of the impulse response are convolved directly, and the
 *  rest with zita-convolver, whose one block of latency is hidden by starting
 *  it that one block later in the impulse response. */
class LIBARDOUR_API Engine
{
public:
	/** @param threads compute long blocks in background threads (long responses) */
	Engine (uint32_t n_in, uint32_t n_out, std::vector<Path> const&, uint32_t block_size, bool threads);
	~Engine ();

	uint32_t n_in () const { return _n_in; }
	uint32_t n_out () const { return _n_out; }
	uint32_t length () const { return _length; }

	/** in and out may not overlap */
	void run (float const* const* in, float* const* out, uint32_t n_samples);
	/** forget past input (realtime safe) */
	void clear ();

private:
	Engine (Engine const&) = delete;

	struct Head {
		uint32_t           in;
		uint32_t           out;
		std::vector<float> ir;
	};

	uint32_t                        _n_in;
	uint32_t                        _n_out;
	uint32_t                        _length;
	uint32_t                        _block;
	uint32_t                        _offset;
	bool                            _tail;
	std::vector<Head>               _heads;
	std::vector<std::vector<float>> _history;
	ArdourZita::Convproc            _proc;
};

/** Second order state variable filter (topology preserving), Butterworth */
class LIBARDOUR_API Filter
{
public:
	Filter () { clear (); }
	void clear () { _s1 = _s2 = 0; }
	void set (double hz, double sample_rate);
	void run_highpass (float*, uint32_t);
	void run_lowpass (float*, uint32_t);

private:
	float _g = 0, _k = 1.41421356f, _a1 = 1;
	float _s1, _s2;
};

/** Delay with a resolution finer than one sample and, at 0, no latency.
 *  Changes are crossfaded. */
class LIBARDOUR_API FineDelay
{
public:
	/** not realtime safe */
	void resize (uint32_t max_samples);
	void clear ();
	/** jump to a value without a crossfade */
	void reset (float samples);
	void run (float* buf, uint32_t n_samples, float samples);

private:
	float read (float d) const;

	std::vector<float> _buf;
	uint32_t           _mask = 0;
	uint32_t           _pos  = 0;
	float              _cur  = 0;
	float              _next = 0;
	uint32_t           _fade = 0;

	static constexpr uint32_t fade_length = 480;
};

} } /* namespace */

#endif
