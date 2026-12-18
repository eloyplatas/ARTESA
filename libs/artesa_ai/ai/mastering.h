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

/** ITO-Master (Sony Research), prepared on this machine by
 * share/artesa_ai/export_ito_master.py: <models dir>/master-ito.json, its two
 * ONNX graphs and the EQ target (float64). */
struct LIBARTESA_AI_API MasteringModelInfo {
	MasteringModelInfo ();

	struct Param {
		std::string fx, name;
		double      lo, hi;
	};

	std::string id, title, license, encoder_path, predictor_path;
	int         rate;                ///< 44100
	std::vector<std::string> chain;  ///< eq, distortion, multiband_comp, gain, imager, limiter
	std::vector<Param>       params; ///< in the predictor's output order
	std::vector<double>      eq_target; ///< average magnitude spectrum, norm_fft / 2 + 1 bins

	int    norm_fft, norm_hop, norm_taps;
	double norm_eq_lufs, norm_min_db, norm_mono_threshold, norm_imager, norm_loudness;
	double output_lufs;
	bool   random_weights;
};

/** One predicted setting, normalised (0..1) and in its unit. */
struct LIBARTESA_AI_API MasteringSetting {
	std::string fx, name;
	double      norm, value;
};

struct LIBARTESA_AI_API MasteringOptions {
	MasteringOptions ();
	enum Loudness {
		ModelDefault,   ///< -14 LUFS, as ITO-Master does
		MatchReference, ///< the reference's integrated loudness
		Target,         ///< target_lufs
		None            ///< the chain's own output level
	};
	Loudness loudness;
	double   target_lufs;
	double   analysis_seconds;  ///< input excerpt the settings are predicted from (0: all)
	double   reference_seconds; ///< reference excerpt for its embedding (0: all)
};

struct LIBARTESA_AI_API MasteringResult {
	Planar                        audio;    ///< same channels, rate and length as the input
	std::vector<MasteringSetting> settings;
	std::string                   device, fallback;
	double                        seconds;
	double                        input_lufs, reference_lufs, output_lufs;
};

/** Mastering by reference: the input is normalised (EQ, stereo image,
 * loudness, as ITO-Master's Audio_Effects_Normalizer), the networks predict
 * the 46 settings of the chain from it and the reference's embedding, and the
 * chain (EQ, saturation, three-band compressor/expander, gain, stereo width,
 * limiter; the dasp-pytorch / torchcomp effects) runs here in C++. */
class LIBARTESA_AI_API Mastering
{
public:
	static bool installed (MasteringModelInfo* info = 0, std::string* error = 0);

	/** Blocking: run on a worker thread. Input and reference: 1 or 2 channels, any rate. */
	static bool run (Device device, Planar const& input, double rate, Planar const& reference, double ref_rate,
	                 MasteringOptions const& options, std::function<bool (double)> progress,
	                 MasteringResult& result, std::string& error);

	static void release_sessions ();

	/* ---- the parts, for tests (stereo at the model's rate) ---- */

	/** BS.1770 integrated loudness as pyloudnorm computes it (LUFS; -inf for silence). */
	static double integrated_loudness (Planar const& x, double rate);
	/** ITO-Master's lufs_normalize: gain to `lufs`, then scaled down if it peaks above 1. */
	static void lufs_normalize (Planar& x, double rate, double lufs);
	/** Audio_Effects_Normalizer.normalize_audio for a mix: the stages "eq",
	 * "imager", "loudness" (all of them, in this order, by default). */
	static void normalize_input (MasteringModelInfo const&, Planar& stereo, std::vector<std::string> const& stages = std::vector<std::string> ());
	/** The effects chain with normalised parameters (the predictor's output). */
	static void apply_chain (MasteringModelInfo const&, std::vector<double> const& norm, Planar& stereo);
	/** The parameters in their units. */
	static std::vector<MasteringSetting> settings (MasteringModelInfo const&, std::vector<double> const& norm);

	/** scipy.signal.firwin2 (Hamming window), for tests. */
	static std::vector<double> firwin2 (int numtaps, std::vector<double> const& freq, std::vector<double> const& gain);
	/** scipy.signal.filtfilt (b, 1, x) with odd padding, for tests. */
	static void filtfilt_fir (std::vector<double> const& b, std::vector<double>& x);
};

} // namespace ArtesaAI
