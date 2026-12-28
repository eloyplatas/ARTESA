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
	virtual void run (std::vector<float>&) = 0;
};

struct Plugin : public Reference {
	Plugin (AudioEffectX* e) : fx (e) {}
	~Plugin () { delete fx; }
	void run (std::vector<float>& v)
	{
		std::vector<double> l (v.begin (), v.end ()), r (l);
		for (size_t i = 0; i + 256 <= v.size (); i += 256) {
			double* p[2] = {&l[i], &r[i]};
			fx->processDoubleReplacing (p, p, 256);
		}
		v.assign (l.begin (), l.end ());
	}
	AudioEffectX* fx;
};

Reference*
new_reference (std::string const& n, double rate)
{
	reference_rate = rate;
	AudioEffectX* e = 0;
	if (n == "MC channel") {
		e = new RefMCChannel::ConsoleMCChannel (0);
	} else if (n == "MC buss") {
		e = new RefMCBuss::ConsoleMCBuss (0);
	} else if (n == "R channel" || n == "R buss") {
		e = new RefR::ConsoleR (0);
		e->setParameter (RefR::kParamMDE, n == "R buss");
	} else {
		e = new RefX3::ConsoleX3 (0);
		e->setParameter (RefX3::kParamMDE, n == "X3 buss");
	}
	return new Plugin (e);
}
