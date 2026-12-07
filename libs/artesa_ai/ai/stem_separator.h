/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#pragma once

#include <functional>
#include <map>
#include <string>
#include <vector>

#include "ai/models.h"
#include "ai/runtime.h"
#include "ai/visibility.h"

namespace ArtesaAI {

/** Planar audio: one vector per channel. */
typedef std::vector<std::vector<float>> Planar;

struct LIBARTESA_AI_API SeparationResult {
	std::map<std::string, Planar> stems;     ///< stereo, same rate and length as the input
	std::string                   device;    ///< where it ran ("CPU", "CUDA", ...)
	std::string                   fallback;  ///< why a requested GPU was not used
	double                        seconds;   ///< processing time
};

/** Music source separation (Demucs v4 ONNX). Blocking: run it on a worker thread. */
class LIBARTESA_AI_API StemSeparator
{
public:
	/** @param input 1 or 2 channels at any sample rate
	 *  @param wanted stems to return (empty = all the model has)
	 *  @param progress fraction 0..1; return false to cancel */
	static bool separate (ModelInfo const& model, Device device,
	                      Planar const& input, int sample_rate,
	                      std::vector<std::string> const& wanted,
	                      std::function<bool (double)> progress,
	                      SeparationResult& result, std::string& error);

	/** Drop cached model sessions (frees their memory). */
	static void release_sessions ();
};

} // namespace ArtesaAI
