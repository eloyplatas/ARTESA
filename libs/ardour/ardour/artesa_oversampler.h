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

#pragma once

#include <cstdint>
#include <vector>

#include "ardour/libardour_visibility.h"

namespace ARDOUR {

/** Runs a plugin at 2 or 4 times the sample rate of the session.
 *
 * Linear-phase half-band FIR stages (some 100 dB of rejection, flat up to
 * 20 kHz at 44.1 kHz). The delay of the way up and down is a whole number
 * of samples of the session, whatever the latency of the plugin in between:
 * a remainder is padded at the high rate, so that delay compensation is exact.
 *
 * configure() allocates, everything else is realtime safe. The owner
 * serializes the calls.
 */
class LIBARDOUR_API ArtesaOversampler
{
public:
	ArtesaOversampler (uint32_t factor, uint32_t n_in, uint32_t n_out, uint32_t block_size);

	static bool valid_factor (uint32_t f) { return f == 1 || f == 2 || f == 4; }

	/** delay of the filters (up and down), in samples of the session */
	static uint32_t filter_latency (uint32_t factor);

	/** the same plus that of a plugin which reports @p plugin_latency samples at the high rate */
	static uint32_t total_latency (uint32_t factor, uint32_t plugin_latency)
	{
		return filter_latency (factor) + (plugin_latency + factor - 1) / factor;
	}

	uint32_t factor () const { return _factor; }
	uint32_t block_size () const { return _block_size; }

	void set_block_size (uint32_t);
	void reset ();

	/** @return the inputs at the high rate, n_samples * factor () long */
	float** upsample (float const* const* in, uint32_t n_samples);

	/** where the plugin has to write its outputs, at the high rate */
	float** outputs () { return _out_ptr.data (); }

	/** bring outputs () back to the rate of the session */
	void downsample (float* const* out, uint32_t n_samples, uint32_t plugin_latency);

private:
	/** a signal and what came before it */
	struct Line {
		std::vector<float> buf;
		uint32_t           history = 0;

		void   setup (uint32_t h, uint32_t n);
		float* data () { return buf.data () + history; }
		void   advance (uint32_t n);
		void   clear ();
	};

	struct In {
		Line               x1; ///< at the rate of the session
		Line               x2; ///< at twice the rate (only for 4x)
		std::vector<float> top;
	};

	struct Out {
		Line top;          ///< what the plugin wrote; its history aligns the latency
		Line e4, o4;       ///< even and odd samples at 4x
		Line e2, o2;       ///< even and odd samples at 2x
	};

	static void up (std::vector<float> const& taps, float const* x, float* y, uint32_t n);
	static void down (std::vector<float> const& taps, float const* even, float const* odd, float* y, uint32_t n);

	uint32_t const   _factor;
	uint32_t         _block_size;
	std::vector<In>  _in;
	std::vector<Out> _out;

	std::vector<float*> _in_ptr;
	std::vector<float*> _out_ptr;
};

} // namespace ARDOUR
