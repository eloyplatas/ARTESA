/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#pragma once

#include <complex>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

#include "restore/visibility.h"

namespace ArtesaRestore {

typedef std::complex<float> Complex;

/** Small self-contained radix-2 FFT (power-of-two sizes).
 * Each instance owns its tables and scratch, so one instance per thread;
 * no global planner state (unlike FFTW), which keeps worker threads safe. */
class LIBARTESA_RESTORE_API FFT
{
public:
	explicit FFT (size_t n);

	size_t size () const { return _n; }

	/** In place, unscaled. */
	void forward (Complex* data) const;
	/** In place, scaled by 1/n. */
	void inverse (Complex* data) const;

	/** Real input of n samples -> n/2+1 bins (unscaled). */
	void forward_real (float const* in, Complex* out) const;
	/** n/2+1 bins (hermitian half spectrum) -> n real samples (scaled by 1/n). */
	void inverse_real (Complex const* in, float* out) const;

	static size_t next_pow2 (size_t v);

private:
	void transform (Complex* a, bool inv) const;

	size_t                      _n;
	std::vector<Complex>        _tw;
	std::vector<uint32_t>       _rev;
	mutable std::vector<Complex> _tmp;
	std::unique_ptr<FFT>        _half; ///< n/2 complex transform for real input
};

/** Periodic Hann window. */
LIBARTESA_RESTORE_API std::vector<float> hann (size_t n);

} // namespace ArtesaRestore
