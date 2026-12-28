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

#ifndef _ardour_artesa_previo_circuits_h_
#define _ardour_artesa_previo_circuits_h_

#include <memory>

namespace ARDOUR { namespace ArtesaPrevio {

/** One channel of a preamp, simulated component by component */
class Circuit
{
public:
	virtual ~Circuit () {}

	virtual Circuit* clone () const = 0;
	virtual double   max_gain () const = 0;

	/** back to rest, for another sample rate */
	virtual void   restore_dc_at (double sample_rate) = 0;
	virtual void   restore_dc () = 0;
	virtual void   set_gain (double) = 0;
	virtual double process (double) = 0;

	/** A circuit at rest, to be cloned. It takes up to half a second the first
	 *  time: not for the audio thread.
	 *  @param kind 1: Brit, 2: N-Type, 3: FSF, 4: A-Type
	 *  @return null if it has no operating point */
	static Circuit const* get (int kind);

	/** the rate the circuits run at, more or less */
	static constexpr double rate = 96000;
};

} } // namespace

#endif
