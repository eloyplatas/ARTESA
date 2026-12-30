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

/* Artesa: the parameters of Prensa and their texts. Here is nothing that needs a special processor. */

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

#include "ardour/artesa_prensa_dsp.h"

namespace ARDOUR {
namespace ArtesaPrensa {

using std::string;

bool
Engine::cpu_ok ()
{
#if defined __x86_64__
	static bool const ok = __builtin_cpu_supports ("avx2") && __builtin_cpu_supports ("fma");
	return ok;
#else
	return false;
#endif
}

/* ------------------------------------------------------------- parameters */

static std::vector<Param>
make_params ()
{
	std::vector<Param> all, twins;
	bool               bank = false;

	auto add = [&] (Param const& p) {
		all.push_back (p);
		if (bank) {
			/* what mid and side have apart: the same for side */
			twins.push_back (p);
			twins.back ().id    = "s_" + p.id;
			twins.back ().label = "Side " + p.label;
		}
	};
	auto dial = [&] (const char* id, const char* label, float lower, float upper, float normal, float centre, Param::Text text) {
		add ({ id, label, Param::Dial, text, lower, upper, normal, centre, {} });
	};
	auto choice = [&] (const char* id, const char* label, std::vector<string> const& names, float normal) {
		add ({ id, label, Param::Choice, Param::Tenths, 0, (float) names.size () - 1, normal, -99, names });
	};
	auto toggle = [&] (const char* id, const char* label, bool normal) {
		add ({ id, label, Param::Toggle, Param::Tenths, 0, 1, normal ? 1.f : 0.f, -99, { "Off", "On" } });
	};

	choice ("mode", "Mode", { "Clean", "FET", "Diode", "Opto", "Bus", "Distressor", "Brickwall", "Vari-Mu", "Glue" }, Distressor);
	bank = true;
	dial ("thr", "Threshold", -60, 0, -18, -99, Param::Decibel);
	dial ("drive", "Drive", -24, 24, 0, -99, Param::SignedDecibel);
	dial ("makeup", "Makeup", -24, 24, 0, -99, Param::SignedDecibel);
	bank = false;
	dial ("mix", "Mix", 0, 1, 1, -1, Param::Percent);
	dial ("schpf", "SC High-Pass", 20, 500, 20, 100, Param::HighPass);
	dial ("sclpf", "SC Low-Pass", 1000, 20000, 20000, 5000, Param::LowPass);
	toggle ("listen", "SC Listen", false);
	toggle ("link", "Stereo Link", true);
	toggle ("match", "Gain Match", false);
	toggle ("delta", "Delta", false);
	toggle ("bypass", "Bypass", false);
	choice ("os", "Oversampling", { "1x", "2x", "4x", "8x" }, 2);
	bank = true;
	dial ("cl_ratio", "Clean Ratio", 1, 20, 4, 4, Param::Ratio);
	dial ("cl_knee", "Clean Knee", 0, 36, 6, 12, Param::Decibel);
	dial ("cl_atk", "Clean Attack", .02f, 250, 10, 10, Param::Milliseconds);
	dial ("cl_rel", "Clean Release", 5, 2500, 150, 200, Param::Milliseconds);
	dial ("cl_hold", "Clean Hold", 0, 500, 0, 30, Param::Hold);
	choice ("cl_det", "Clean Detector", { "Peak", "RMS", "Peak+RMS" }, 0);
	toggle ("cl_auto", "Clean Auto Release", false);
	choice ("fet_ratio", "FET Ratio", { "4", "8", "12", "20", "All" }, 0);
	dial ("fet_atk", "FET Attack", .02f, .8f, .2f, .13f, Param::Milliseconds);
	dial ("fet_rel", "FET Release", 50, 1100, 300, 235, Param::Milliseconds);
	toggle ("fet_auto", "FET Program Release", true);
	choice ("di_ratio", "Diode Ratio", { "1.5", "2", "3", "4", "6" }, 1);
	choice ("di_atk", "Diode Attack", { "Fast", "Slow" }, 0);
	choice ("di_rel", "Diode Release", { ".1", ".4", ".8", "1.5", "A1", "A2" }, 1);
	choice ("op_mode", "Opto Mode", { "Compress", "Limit" }, 0);
	choice ("op_cell", "Opto Cell", { "Fast", "Medium", "Slow" }, 1);
	dial ("op_emph", "Opto HF Emphasis", 0, 1, 0, -1, Param::Percent);
	choice ("bus_ratio", "Bus Ratio", { "2", "4", "10" }, 1);
	choice ("bus_atk", "Bus Attack", { ".1", ".3", "1", "3", "10", "30" }, 4);
	choice ("bus_rel", "Bus Release", { ".1", ".3", ".6", "1.2", "Auto" }, 4);
	choice ("ds_ratio", "Distressor Ratio", { "1", "2", "3", "4", "6", "10 Opto", "20", "Nuke", "British" }, 4);
	dial ("ds_atk", "Distressor Attack", 0, 10, 5, -1, Param::Tenths);
	dial ("ds_rel", "Distressor Release", 0, 10, 4, -1, Param::Tenths);
	toggle ("ds_dhp", "Distressor Detector HP", false);
	toggle ("ds_dband", "Distressor Detector Band", false);
	choice ("ds_dist", "Distressor Audio", { "Clean", "Dist 2", "Dist 3" }, 0);
	toggle ("ds_ahp", "Distressor Audio HP", false);
	bank = false;
	dial ("bw_thr", "Brickwall Threshold", -40, 0, 0, -99, Param::Decibel);
	dial ("bw_ceil", "Brickwall Ceiling", -12, 0, -1, -99, Param::Decibel);
	dial ("bw_look", "Brickwall Lookahead", .5f, 5, 2, -1, Param::Milliseconds);
	dial ("bw_rel", "Brickwall Release", 1, 1000, 60, 80, Param::Milliseconds);
	choice ("bw_det", "Brickwall Detector", { "Sample", "True Peak" }, 1);
	toggle ("bw_auto", "Brickwall Auto Release", true);
	toggle ("ext", "External Sidechain", false);
	choice ("chan", "Channels", { "L/R", "M/S", "Mid", "Side" }, LeftRight);
	all.insert (all.end (), twins.begin (), twins.end ());
	twins.clear ();
	bank = true;
	dial ("mu_knee", "Vari-Mu Knee", 0, 10, 5, -1, Param::Tenths);
	choice ("mu_time", "Vari-Mu Time", { "1", "2", "3", "4", "5", "6" }, 1);
	dial ("gl_ratio", "Glue Ratio", 1.2f, 10, 2, 3, Param::Ratio);
	dial ("gl_speed", "Glue Speed", 20, 1000, 150, 150, Param::Milliseconds);
	bank = false;
	all.insert (all.end (), twins.begin (), twins.end ());
	return all;
}

std::vector<Param> const&
params ()
{
	static std::vector<Param> const all = make_params ();
	return all;
}

int
find_param (string const& id)
{
	for (size_t i = 0; i < params ().size (); ++i) {
		if (params ()[i].id == id) {
			return i;
		}
	}
	return -1;
}

static double
skew (Param const& p)
{
	return p.centre > p.lower ? log (.5) / log ((p.centre - p.lower) / (p.upper - p.lower)) : 1.;
}

float
Param::position (float v) const
{
	double const q = std::min (1., std::max (0., (double) (v - lower) / (upper - lower)));
	return pow (q, skew (*this));
}

float
Param::value (float q) const
{
	double const v = lower + (upper - lower) * pow (std::min (1.f, std::max (0.f, q)), 1. / skew (*this));
	return kind == Dial ? v : rint (v);
}

static string
number (double v, int decimals)
{
	char b[48];
	snprintf (b, sizeof (b), "%.*f", decimals, v);
	for (char* c = b; *c; ++c) {
		if (*c == ',') {
			*c = '.'; /* the locale's */
		}
	}
	return b;
}

static string
time_text (float v)
{
	return v < 1 ? number (v * 1000, 0) + " us" : v < 10 ? number (v, 1) + " ms" : v < 1000 ? number (v, 0) + " ms" : number (v / 1000, 2) + " s";
}

string
Param::print (float v) const
{
	if (kind != Dial) {
		return choices[std::min<size_t> (choices.size () - 1, std::max (0L, lrintf (v)))];
	}
	switch (text) {
		case Decibel:       return number (fabsf (v) < .05f ? 0 : v, 1) + " dB";
		case SignedDecibel: return (v > .04f ? "+" : "") + number (fabsf (v) < .05f ? 0 : v, 1) + " dB";
		case Percent:       return number (v * 100, 0) + "%";
		case Milliseconds:  return time_text (v);
		case Hold:          return v < .05f ? "Off" : number (v, v < 10 ? 1 : 0) + " ms";
		case HighPass:      return v < 20.5f ? "Off" : number (v, 0) + " Hz";
		case LowPass:       return v > 19900 ? "Off" : number (v / 1000, v < 10000 ? 2 : 1) + " kHz";
		case Ratio:         return number (v, v < 10 ? 1 : 0) + ":1";
		case Tenths:        break;
	}
	return number (v, 1);
}

/** What was typed: with or without a unit, with a decimal point or comma */
bool
Param::parse (string const& typed, float& value) const
{
	string t;
	for (size_t i = 0; i < typed.size (); ++i) {
		if (typed.compare (i, 3, "\xe2\x88\x92") == 0) { /* minus sign */
			t += '-';
			i += 2;
		} else {
			t += typed[i] == ',' ? '.' : (char) tolower ((unsigned char) typed[i]);
		}
	}
	bool const off = t.find ("off") != string::npos;
	float      v   = 0, unit = 1;
	bool       digits = false, dot = false, minus = false;
	size_t     i = t.find_first_of ("0123456789.-+");
	if (i == string::npos && !off) {
		return false;
	}
	/* not strtof (), which goes by the locale */
	for (; i < t.size (); ++i) {
		char const c = t[i];
		if (c >= '0' && c <= '9') {
			digits = true;
			if (dot) {
				unit /= 10;
				v += (c - '0') * unit;
			} else {
				v = v * 10 + (c - '0');
			}
		} else if (c == '.' && !dot) {
			dot = true;
		} else if ((c == '-' || c == '+') && !digits && !dot) {
			minus = c == '-';
		} else {
			break;
		}
	}
	if (!digits && !off) {
		return false;
	}
	if (minus) {
		v = -v;
	}
	auto has = [&] (const char* u) { return t.find (u) != string::npos; };
	switch (text) {
		case Percent:
			v /= 100;
			break;
		case Hold:
			if (off) {
				v = 0;
				break;
			}
			/* fallthrough */
		case Milliseconds:
			if (has ("us") || has ("\xc2\xb5")) {
				v /= 1000;
			} else if (!has ("ms") && has ("s")) {
				v *= 1000;
			} else if (!has ("s") && upper < 1 && v >= 1) {
				v /= 1000; /* 200 means 200 us in the FET's attack */
			}
			break;
		case HighPass:
			v = off ? lower : has ("k") ? v * 1000 : v;
			break;
		case LowPass:
			v = off ? upper : has ("k") || v < 100 ? v * 1000 : v; /* 5 means 5 kHz */
			break;
		default:
			break;
	}
	value = std::min (upper, std::max (lower, v));
	return true;
}

/* -------------------------------------------------------------------- help */

const char*
help (string const& id)
{
	static struct {
		const char* id;
		const char* text;
	} const all[] = {
		{ "thr", "Level where the reduction starts." },
		{ "bw_thr", "Lowering it raises the level by the same amount; nothing goes past CEILING." },
		{ "drive", "Pushes the circuit harder without changing the output level or the reduction: only the colour." },
		{ "makeup", "Output gain after the compressor." },
		{ "match", "Makes the output as loud as the input, to judge the compression and not the volume. It hears 3 seconds, sets the gain and leaves it there. Each mode keeps its own." },
		{ "measure", "Measure again: play the loudest part. The gain does not follow by itself when you change a setting." },
		{ "delta", "Hear only what the compressor changes. With Match on, both are compared at the same loudness." },
		{ "schpf", "High-pass on the detector: the bass stops pulling the reduction." },
		{ "cl_hold", "Waits before releasing. A few milliseconds keep the bass clean with fast releases." },
		{ "sclpf", "Low-pass on the detector: cymbals and hiss stop pulling the reduction." },
		{ "listen", "Hear what drives the reduction: the input through the detector's filters." },
		{ "link", "Both channels get the same reduction, so the image stays still." },
		{ "ext", "The reduction follows the signal on the sidechain, not the track itself." },
		{ "chan", "Compress left and right, or the middle and the sides of the image, each with its own controls." },
		{ "edit", "Which of the two the controls below show." },
		{ "copy", "Gives the other one the same settings as this one." },
		{ "fet_auto", "Program: short peaks release up to 8 times faster than the knob; held notes keep the knob's time." },
		{ "ds_ratio", "10 Opto releases in two stages with memory. Nuke has a logarithmic release. British lets the front through and clamps down." },
		{ "ds_dhp", "Detector high-pass at 100 Hz." },
		{ "ds_dband", "Detector boost at 6 kHz: tames harsh sounds." },
		{ "ds_ahp", "High-pass at 65 Hz on the audio itself." },
		{ "ds_dist", "Clean VCA, Dist 2 (second harmonic) or Dist 3 (third harmonic, tape-like). DRIVE sets how much." },
		{ "ds_atk", "0 is about 50 us, 10 about 30 ms, and each ratio stretches or shortens it. Hard overs are faster." },
		{ "ds_rel", "0 is about 50 ms, 10 about 3.5 s." },
		{ "os", "Runs detector, loop and gain at this multiple. Brickwall always runs at the project's rate." },
		{ "bw_det", "True Peak also catches the peaks between samples." },
		{ "op_cell", "How fast the T4 cell answers." },
		{ "mu_time", "How fast it recovers. The last two depend on the music: quick after a hit, slow after a dense passage." },
		{ "mu_knee", "0 is close to a limiter; 10 starts very gently. The ratio always grows with the level." },
		{ "gl_ratio", "The most it compresses, reached well over the threshold." },
		{ "gl_speed", "The attack takes about 0.6 times this, and the release about 2.5 times." },
		{ "op_emph", "Makes the detector less sensitive to bass (the LA-2A's rear trimmer)." },
	};
	string const base = id.compare (0, 2, "s_") == 0 ? id.substr (2) : id;
	for (auto const& i : all) {
		if (base == i.id) {
			return i.text;
		}
	}
	return "";
}

} // namespace ArtesaPrensa
} // namespace ARDOUR
