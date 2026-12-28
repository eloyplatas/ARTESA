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

#ifndef _ardour_artesa_previo_dsp_h_
#define _ardour_artesa_previo_dsp_h_

#include <cstdint>
#include <memory>

#include "ardour/libardour_visibility.h"

namespace ARDOUR { namespace ArtesaPrevio {

enum Kind {
	Brit = 1,
	NType,
	FSF,
	AType
};

enum Engine {
	Standard,  ///< waveshapers
	Reduced,   ///< "Circuit": a simplified circuit
	CircuitHQ, ///< every component, at 2x or more
};

/** What needs another Core when it changes */
struct LIBARDOUR_API Setup {
	int  kind         = Brit;
	int  engine       = Standard;
	int  oversampling = 1; ///< 1, 2, 4 or 8, as chosen
	bool linear       = false;

	/** what is used */
	int factor () const { return engine == CircuitHQ && oversampling < 2 ? 2 : oversampling; }

	bool operator== (Setup const& o) const
	{
		return kind == o.kind && engine == o.engine && oversampling == o.oversampling && linear == o.linear;
	}
	bool operator!= (Setup const& o) const { return !(*this == o); }
};

/** Delay in samples. It designs all the filters of a sample rate the first
 *  time (some milliseconds), afterwards it is realtime safe. */
LIBARDOUR_API uint32_t latency (double sample_rate, int factor, bool linear);

/** A preamp with its oversampling, for one or two channels. Creating one is
 *  not for the audio thread, and takes up to a second for a circuit that is
 *  used for the first time. Everything else is realtime safe. */
class LIBARDOUR_API Core
{
public:
	static constexpr uint32_t max_samples = 64;

	Core (double sample_rate, Setup const&);
	~Core ();

	Setup const& setup () const;

	/** forget what was heard, and start with this much gain */
	void reset (float drive_db);

	/** @param wet the input, replaced by the output of the preamp
	 *  @param dry the same input, replaced by what the preamp was given, with its
	 *  delay and the phase of the oversampling filters
	 *  @param drive_db gain into the preamp, it is followed smoothly
	 *  @param n up to max_samples */
	void run (float* const* wet, float* const* dry, uint32_t n_channels, uint32_t n, float drive_db);

private:
	struct Impl;
	std::unique_ptr<Impl> _p;
};

} } // namespace

#endif
