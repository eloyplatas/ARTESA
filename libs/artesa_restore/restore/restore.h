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

#include "restore/visibility.h"

/** Artesa audio restoration (offline DSP, CPU).
 *
 * All modules work in place on planar float audio (one vector per channel,
 * equal lengths) at the material's own sample rate, and keep the length and
 * the alignment unchanged, so a restored region can replace the original.
 */
namespace ArtesaRestore {

typedef std::vector<std::vector<float> > Planar;

/** Progress callback: fraction 0..1 of the current module. Return false to cancel. */
typedef std::function<bool (double)> Progress;

/* ---------------------------------------------------------------- params */

struct LIBARTESA_RESTORE_API HumParams {
	enum Base { Auto = 0, Hz50, Hz60, Custom };
	Base   base        = Auto;
	double custom_hz   = 50.0;
	int    harmonics   = 16;    ///< highest harmonic considered (1 = fundamental only)
	bool   odd_only    = false; ///< only odd harmonics (classic transformer buzz)
	bool   present_only = true; ///< skip harmonics that are not above the floor
	/** true: estimate the steady hum (amplitude/phase per harmonic, ~1 s
	 * windows) and subtract it, which leaves music at the same frequencies
	 * (a kick at 50 Hz) untouched; false: zero-phase notches (for hum whose
	 * level changes quickly) */
	bool   subtract    = true;
	double width_hz    = 1.5;   ///< notch bandwidth (notch mode), same for every harmonic
	double depth_db    = 40.0;  ///< attenuation at the hum frequencies
	bool   adaptive    = true;  ///< follow slow drift of the mains frequency
};

struct LIBARTESA_RESTORE_API ClickParams {
	double sensitivity  = 5.0;  ///< 1 (only obvious) .. 10 (very sensitive)
	double max_len_ms   = 1.5;  ///< longer events are not treated as clicks
	bool   link_channels = true; ///< repair a click in every channel if found in one
	bool   protect_transients = true; ///< leave percussive onsets alone
	int    passes       = 2;
};

struct LIBARTESA_RESTORE_API CrackleParams {
	double sensitivity  = 5.0;
	bool   protect_transients = true;
};

struct LIBARTESA_RESTORE_API ClipParams {
	double threshold_db = 0.0;  ///< 0 = auto (detect the clip level); else level below peak treated as clipped
	int    quality      = 1;    ///< 0 fast, 1 normal, 2 high
};

/** Average noise power spectrum, used by the de-hiss module. */
struct LIBARTESA_RESTORE_API NoiseProfile {
	double             rate = 0;
	size_t             fft_size = 0;
	std::vector<float> psd;      ///< fft_size/2+1 bins
	double             seconds = 0;
	bool valid () const { return rate > 0 && fft_size > 0 && psd.size () == fft_size / 2 + 1; }
};

struct LIBARTESA_RESTORE_API HissParams {
	enum Noise { AutoProfile = 0, Learned, Adaptive };
	Noise  noise         = AutoProfile;
	double reduction_db  = 12.0; ///< maximum attenuation of noise
	double sensitivity_db = 0.0; ///< scales the noise estimate (+ removes more)
	double smoothing     = 0.3;  ///< 0..1, less musical noise but softer transients
	NoiseProfile profile;        ///< used when noise == Learned
};

struct LIBARTESA_RESTORE_API WowParams {
	double amount  = 1.0;   ///< 0..1 how much of the measured speed variation to undo
	bool   flutter = false; ///< also correct fast variations (flutter), not just wow
};

struct LIBARTESA_RESTORE_API WindParams {
	double sensitivity = 5.0;   ///< 1..10
	double max_cutoff  = 250.0; ///< Hz, highest cut-off of the adaptive high-pass
};

struct LIBARTESA_RESTORE_API PlosiveParams {
	double sensitivity   = 5.0;   ///< 1..10
	double crossover     = 150.0; ///< Hz
	double max_reduction = 18.0;  ///< dB
};

struct LIBARTESA_RESTORE_API ChainSettings {
	bool dc = true;
	bool declip = false;    ClipParams    clip;
	bool declick = false;   ClickParams   click;
	bool decrackle = false; CrackleParams crackle;
	bool dehum = false;     HumParams     hum;
	bool deplosive = false; PlosiveParams plosive;
	bool dewind = false;    WindParams    wind;
	bool dehiss = false;    HissParams    hiss;
	bool dewow = false;     WowParams     wow;

	/** AI models, run after de-hum and before de-plosive (set by the GUI,
	 * which links the AI library): processes the audio in place, adds
	 * report lines; `ai_steps` is how many models it runs (for progress). */
	std::function<bool (Planar&, double rate, Progress const&, std::vector<std::string>& reports)> ai;
	int ai_steps = 0;

	int enabled_count () const;
};

/* --------------------------------------------------------------- modules */
/* Each returns false only when cancelled; `report` gets a short summary. */

LIBARTESA_RESTORE_API bool remove_dc (Planar&, double rate, Progress const&, std::string& report);
LIBARTESA_RESTORE_API bool declip    (Planar&, double rate, ClipParams const&, Progress const&, std::string& report);
LIBARTESA_RESTORE_API bool declick   (Planar&, double rate, ClickParams const&, Progress const&, std::string& report);
LIBARTESA_RESTORE_API bool decrackle (Planar&, double rate, CrackleParams const&, Progress const&, std::string& report);
LIBARTESA_RESTORE_API bool dehum     (Planar&, double rate, HumParams const&, Progress const&, std::string& report);
LIBARTESA_RESTORE_API bool deplosive (Planar&, double rate, PlosiveParams const&, Progress const&, std::string& report);
LIBARTESA_RESTORE_API bool dewind    (Planar&, double rate, WindParams const&, Progress const&, std::string& report);
LIBARTESA_RESTORE_API bool dehiss    (Planar&, double rate, HissParams const&, Progress const&, std::string& report);
LIBARTESA_RESTORE_API bool dewow     (Planar&, double rate, WowParams const&, Progress const&, std::string& report);

/** FFT size used by the de-hiss module at this sample rate. */
LIBARTESA_RESTORE_API size_t hiss_fft_size (double rate);
/** Learn a noise profile from a stretch of noise alone (all channels averaged). */
LIBARTESA_RESTORE_API NoiseProfile learn_noise_profile (Planar const&, double rate);

/** Run the enabled modules in a fixed order chosen so each one sees what it
 * expects: DC, de-clip, de-click, de-crackle, de-hum, de-plosive, de-wind,
 * de-hiss, de-wow (last: it resamples, and the earlier ones assume the
 * playback chain's hum and clicks are stable in time).
 * Returns false when cancelled. `reports` gets one line per module. */
LIBARTESA_RESTORE_API bool process (Planar&, double rate, ChainSettings const&, Progress const&, std::vector<std::string>& reports);

} // namespace ArtesaRestore
