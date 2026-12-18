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

/** The FCPE pitch model, prepared on this machine by
 * share/artesa_ai/export_fcpe.py: <models dir>/pitch-fcpe.{json,onnx}. */
struct LIBARTESA_AI_API PitchModelInfo {
	PitchModelInfo ();
	std::string id, title, license, file, input, output, onnx_path;
	int         rate;      ///< 16000
	int         hop;       ///< 160 (10 ms)
	double      f0_min;    ///< Hz of the first bin
	double      f0_max;    ///< Hz of the last bin
	int         bins;      ///< 360
	double      threshold; ///< torchfcpe's voicing threshold (0.006)
};

/** A pitch curve: one value per hop. */
struct LIBARTESA_AI_API PitchTrack {
	PitchTrack () : hop_seconds (0.01) {}
	double             hop_seconds;
	std::vector<float> f0;         ///< Hz, 0 where unvoiced
	std::vector<float> confidence; ///< the salience peak, 0..1
	std::vector<float> level_db;   ///< RMS of the input around each frame, dBFS
};

/** One note found in a pitch curve. */
struct LIBARTESA_AI_API PitchNote {
	double start;    ///< seconds from the start of the audio
	double end;
	int    note;     ///< MIDI note number
	int    velocity; ///< 1..127
	double cents;    ///< median deviation from the note, cents
	/** (seconds, semitones from `note`) when the pitch moves; for pitch bend */
	std::vector<std::pair<double, double> > bend;
};

/** How a pitch curve becomes notes. */
struct LIBARTESA_AI_API PitchOptions {
	PitchOptions ();
	double confidence;  ///< frames below this salience are unvoiced (0..1)
	double gate_db;     ///< frames this far below the loudest frame are unvoiced (dB, negative)
	double min_note_ms; ///< shorter notes are dropped
	double split_cents; ///< a pitch move larger than this, held, starts a new note
	double onset_db;    ///< an energy rise this large within 30 ms re-attacks a held note (0: off)
	double f0_low;      ///< Hz: ignore pitch below (0: model limit)
	double f0_high;     ///< Hz: ignore pitch above (0: model limit)
	bool   bends;       ///< collect pitch bend data per note
	double velocity_range_db; ///< dynamic range mapped to velocities 1..127
};

class LIBARTESA_AI_API PitchEstimator
{
public:
	/** Prepared and readable? */
	static bool installed (PitchModelInfo* info = 0, std::string* error = 0);

	/** The pitch curve of audio (any rate, any channels: mixed to mono).
	 * Blocking: run on a worker thread. */
	static bool track (Device device, Planar const& audio, double rate, std::function<bool (double)> progress,
	                   PitchTrack& out, std::string& device_used, std::string& error);

	/** torchfcpe's local-argmax decoder: f0 (Hz, 0 unvoiced) and the peak
	 * salience of each frame of `salience` [frames][bins]. */
	static void decode (float const* salience, size_t frames, PitchModelInfo const& m, double threshold,
	                    std::vector<float>& f0, std::vector<float>& confidence);

	/** Segment a pitch curve into notes. */
	static std::vector<PitchNote> notes (PitchTrack const&, PitchOptions const&);

	static void release_sessions ();
};

} // namespace ArtesaAI
