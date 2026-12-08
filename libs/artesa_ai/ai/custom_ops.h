/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#pragma once

#include <string>

struct OrtApi;
struct OrtCustomOpDomain;

namespace ArtesaAI {

/** Artesa's custom ONNX operators, in domain "ai.onnx.contrib":
 *
 *  ArtesaSelectiveScan (u, delta, a, b, c, d, z) -> y
 *    Mamba's selective state-space scan, float32:
 *      u, delta, z [B, T, C]; a [C, N]; b, c [B, T, N]; d [C]
 *      h_t = exp (delta_t a) h_{t-1} + delta_t u_t b_t   (h_0 = 0)
 *      y_t = (c_t . h_t + d u_t) * silu (z_t)
 *    A recurrence over T that plain ONNX could only unroll; here it runs on
 *    all CPU cores. Used by tools/artesa/ai/export_voice_isolator.py.
 *
 * The domain is created once and lives as long as the process.
 * Returns 0 (and sets error) on failure. */
OrtCustomOpDomain* custom_op_domain (OrtApi const* api, int api_version, std::string& error);

/** The scan itself, for tests. */
void selective_scan (float const* u, float const* delta, float const* a, float const* b, float const* c,
                     float const* d, float const* z, float* y, long B, long T, long C, long N);

} // namespace ArtesaAI
