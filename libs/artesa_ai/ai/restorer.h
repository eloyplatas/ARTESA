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
#include <string>
#include <vector>

#include "ai/runtime.h"
#include "ai/stem_separator.h"
#include "ai/visibility.h"

namespace ArtesaAI {

/** An AI restoration model prepared on this machine: <models dir>/<id>.json
 * describes <id>.onnx (written by tools/artesa/ai/export_*.py). */
struct LIBARTESA_AI_API RestoreModelInfo {
	RestoreModelInfo ();
	std::string id, kind, title, license, file, input, output, target;
	int         rate;      ///< the model's sample rate
	int         channels;  ///< 1: each channel on its own; 2: stereo
	long        segment;   ///< samples per run
	long        overlap;   ///< (wave) crossfade between runs, samples
	double      step;      ///< (roformer) hop between segments, fraction of a segment
	int         n_fft, hop, win;
	bool        custom_ops;
	bool        random_weights; ///< a test export: not for real use
	std::string onnx_path;
};

/** The AI restoration models Artesa knows how to prepare. */
struct LIBARTESA_AI_API RestoreModelEntry {
	std::string id;
	std::string title;
	std::string description;
	std::string license;
	std::string download; ///< approximate download, for the UI
	std::string script;   ///< exporter in tools/artesa/ai
};

class LIBARTESA_AI_API RestoreModels
{
public:
	static std::vector<RestoreModelEntry> catalog ();
	static RestoreModelEntry const* find (std::string const& id);
	/** Prepared (json + onnx present and readable)? */
	static bool installed (std::string const& id, RestoreModelInfo* info = 0, std::string* error = 0);
	/** Read a model description. */
	static bool read_info (std::string const& json_path, RestoreModelInfo& info, std::string& error);
};

/** Runs a prepared restoration model over planar audio (any rate, any
 * number of channels), in place. `mix` 0..1 blends the result with the
 * input. Resampling, segmenting and overlap-add are done here: the STFT and
 * iSTFT for "roformer" models (torch.stft-compatible), the crossfaded chunks
 * of the Voice Isolator for "wave" models. */
class LIBARTESA_AI_API Restorer
{
public:
	static bool run (std::string const& id, Device device, Planar& audio, double rate, double mix,
	                 std::function<bool (double)> progress, std::string& report, std::string& error);

	/** One model segment on the model's own terms (tests): input
	 * [channels][segment] at the model rate. */
	static bool run_segment (RestoreModelInfo const&, Device, Planar const& in, Planar& out, std::string& error);

	/** Whole-signal processing at the model rate (tests). */
	static bool process (RestoreModelInfo const&, Device, Planar const& in, Planar& out,
	                     std::function<bool (double)> progress, std::string& error);

	static void release_sessions ();
};

} // namespace ArtesaAI
