/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#pragma once

#include <map>
#include <string>
#include <vector>

#include "ai/visibility.h"

/* Helpers shared by Artesa's AI features. */
namespace ArtesaAI {

/** Values of a flat JSON object (strings, numbers, booleans, arrays of
 * strings joined with ','). Nested objects are not supported. */
LIBARTESA_AI_API bool parse_flat_json (std::string const& s, std::map<std::string, std::string>& out, std::string& error);

/** Read a flat JSON file (see parse_flat_json). */
LIBARTESA_AI_API bool read_flat_json (std::string const& path, std::map<std::string, std::string>& out, std::string& error);

/** Resample one channel (libsamplerate, best quality) to exactly out_len samples. */
LIBARTESA_AI_API bool resample (std::vector<float> const& in, double from, std::vector<float>& out, double to, long out_len,
                                std::string& error);

/** Number of samples a signal of `len` samples at `from` has at `to`. */
LIBARTESA_AI_API long resampled_length (long len, double from, double to);

/** A string list stored by parse_flat_json ("a,b,c"). */
LIBARTESA_AI_API std::vector<std::string> split_list (std::string const&);

} // namespace ArtesaAI
