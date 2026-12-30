/*
 * Copyright (C) 2026 Eloy Platas
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

/* Artesa: what the rest of the program sees of the engine of Prensa. The engine (libs/ardour/prensa) is
 * compiled for AVX2 and FMA, so none of its headers may be included anywhere but in artesa_prensa_dsp.cc,
 * and nothing in that file may run without Engine::cpu_ok (). */

#ifndef _ardour_artesa_prensa_dsp_h_
#define _ardour_artesa_prensa_dsp_h_

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "ardour/libardour_visibility.h"

namespace ARDOUR {

namespace ArtesaPrensa {

enum Mode { Clean, Fet, Diode, Opto, Bus, Distressor, Brickwall, VariMu, Glue };
enum Channels { LeftRight, MidSide, OnlyMid, OnlySide };

/** A parameter, with the id, the name, the range and the text that it has in the VST3 */
struct LIBARDOUR_API Param {
	enum Kind { Dial, Choice, Toggle };
	enum Text { Decibel, SignedDecibel, Percent, Milliseconds, Hold, HighPass, LowPass, Ratio, Tenths };

	std::string              id;
	std::string              label;
	Kind                     kind;
	Text                     text;
	float                    lower, upper, normal;
	float                    centre; ///< in the middle of the dial; under `lower`: linear
	std::vector<std::string> choices;

	float       position (float value) const; ///< on the dial, 0 to 1
	float       value (float position) const;
	std::string print (float value) const;
	bool        parse (std::string const&, float& value) const;
};

/** In the order of the VST3. Sessions use the ids, automation the order: only add at the end. */
LIBARDOUR_API std::vector<Param> const& params ();
LIBARDOUR_API int                       find_param (std::string const& id); ///< or -1
LIBARDOUR_API const char*               help (std::string const& id);       ///< what it does, or ""

/** Peaks since the last look. In pairs called mid and side, the first is the left/right one unless it is M/S */
struct LIBARDOUR_API Meters {
	float in[2], out[2], mid_side[2], key;
	float reduction, reduction_side; ///< dB
	float distortion[2];             ///< Distressor, %
	float match;                     ///< dB
};

struct LIBARDOUR_API Frame { float in, out, reduction, reduction_side; }; ///< 5 ms

/** All functions that take values want those of all parameters, as shown */
class LIBARDOUR_API Engine
{
public:
	Engine (double rate, float const* values, bool fade_in = false);
	~Engine ();

	static bool cpu_ok ();

	/* realtime safe */

	/** @param values those at the end of the block, a dial that has moved goes there in steps of 64 samples
	 * @param key_l, key_r the sidechain, or 0 */
	void process (float const* values, float* l, float* r, float const* key_l, float const* key_r, uint32_t n);
	void silence (); ///< forget what sounded
	int  latency (float const* values) const;
	bool fits (float const* values) const; ///< false: it needs another engine, for another oversampling

	/* any thread */

	void        measure_match ();
	double      measuring () const;      ///< seconds of sound that Match still wants, or 0
	unsigned    measured () const;       ///< how many times it was done
	bool        match_stale (float const* values) const;
	std::string match_state () const;
	void        set_match_state (std::string const&);

	/* one reader */

	Meters   meters ();
	unsigned frames () const;            ///< written so far
	Frame    frame (unsigned) const;     ///< one of the latest 4000

private:
	struct Impl;
	std::unique_ptr<Impl> _i;
};

/** The curve of the window */
class LIBARDOUR_API Curve
{
public:
	Curve ();
	~Curve ();
	/** @return output in dB, for each input in dB */
	void run (float const* values, bool side, float const* in, float* out, int n);

private:
	struct Impl;
	std::unique_ptr<Impl> _i;
};

/** The times of the Distressor in ms, which depend on the ratio. 0: it varies */
LIBARDOUR_API void distressor_times (float attack, float release, int ratio, double& a, double& r);

} // namespace ArtesaPrensa
} // namespace ARDOUR

#endif
