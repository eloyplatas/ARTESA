/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

/* The original plugins, for artesa_console_test.cc. They are not part of
 * Artesa: the include path has to point to plugins/LinuxVST/src of
 * https://github.com/airwindows/airwindows, and "audioeffectx.h" is a stand-in
 * for the VST2 SDK that artesa_console_test.sh makes. */

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <set>
#include <string>
#include <vector>

#include "audioeffectx.h"

double reference_rate = 48000;

namespace RefMCChannel {
#include "ConsoleMCChannel/ConsoleMCChannel.h"
#include "ConsoleMCChannel/ConsoleMCChannel.cpp"
#include "ConsoleMCChannel/ConsoleMCChannelProc.cpp"
}
namespace RefMCBuss {
#include "ConsoleMCBuss/ConsoleMCBuss.h"
#include "ConsoleMCBuss/ConsoleMCBuss.cpp"
#include "ConsoleMCBuss/ConsoleMCBussProc.cpp"
}
namespace RefR {
#include "ConsoleR/ConsoleR.h"
#include "ConsoleR/ConsoleR.cpp"
#include "ConsoleR/ConsoleRProc.cpp"
}
namespace RefX3 {
#include "ConsoleX3/ConsoleX3.h"
#include "ConsoleX3/ConsoleX3.cpp"
#include "ConsoleX3/ConsoleX3Proc.cpp"
}

struct Reference {
	virtual ~Reference () {}
	virtual void run (std::vector<float>& l, std::vector<float>& r) = 0;
	virtual void set (std::string const& name, float) = 0;
};

struct Plugin : public Reference {
	Plugin (AudioEffectX* e, std::vector<char const*> const& n) : fx (e), names (n) {}
	~Plugin () { delete fx; }

	/** by the symbol in Artesa, in the order of the plugin; 0: not used there */
	void set (std::string const& name, float v)
	{
		for (size_t i = 0; i < names.size (); ++i) {
			if (names[i] && name == names[i]) {
				fx->setParameter (i, v);
			}
		}
	}

	void run (std::vector<float>& a, std::vector<float>& b)
	{
		std::vector<double> l (a.begin (), a.end ()), r (b.begin (), b.end ());
		for (size_t i = 0; i + 64 <= a.size (); i += 64) {
			double* p[2] = {&l[i], &r[i]};
			fx->processDoubleReplacing (p, p, 64);
		}
		a.assign (l.begin (), l.end ());
		b.assign (r.begin (), r.end ());
	}
	AudioEffectX*            fx;
	std::vector<char const*> names;
};

Reference*
new_reference (std::string const& n, double rate)
{
	reference_rate = rate;
	AudioEffectX* e = 0;
	if (n == "MC channel") {
		return new Plugin (new RefMCChannel::ConsoleMCChannel (0), {"mc-treble", "mc-mid-freq", "mc-mid-peak", "mc-bass"});
	} else if (n == "MC buss") {
		return new Plugin (new RefMCBuss::ConsoleMCBuss (0), {"mc-master"});
	} else if (n == "R channel" || n == "R buss") {
		e = new RefR::ConsoleR (0);
		e->setParameter (RefR::kParamMDE, n == "R buss");
		return new Plugin (e, {0, 0, "r-highpass", "r-drive", "r-comp", "r-attack", "r-release", "r-high", "r-high-freq", "r-high-q",
		                       "r-mid", "r-mid-freq", "r-mid-q", "r-low", "r-low-freq", "r-low-q"});
	}
	e = new RefX3::ConsoleX3 (0);
	e->setParameter (RefX3::kParamMDE, n == "X3 buss");
	return new Plugin (e, {"x3-high", "x3-hmid", "x3-lmid", "x3-bass", "x3-high-freq", "x3-hmid-freq", "x3-lmid-freq", "x3-bass-freq",
	                       "x3-thresh", "x3-attack", "x3-release", "x3-inv-wet", "x3-input", 0, 0, "x3-more",
	                       "x3-lowpass", "x3-lowpass-q", "x3-highpass", "x3-highpass-q"});
}
