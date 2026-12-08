/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#include "restore/dsp_util.h"

using namespace ArtesaRestore;
using namespace ArtesaRestore::Util;

int
ChainSettings::enabled_count () const
{
	return (int)dc + declip + declick + decrackle + dehum + deplosive + dewind + dehiss + dewow + (ai ? ai_steps : 0);
}

bool
ArtesaRestore::process (Planar& a, double rate, ChainSettings const& cs, Progress const& prog, std::vector<std::string>& reports)
{
	reports.clear ();
	int const n = std::max (1, cs.enabled_count ());
	int i = 0;
	std::string r;

	auto step = [&] (bool on, std::function<bool (Progress const&, std::string&)> fn) {
		if (!on) {
			return true;
		}
		SubProgress sp (prog, (double)i / n, 1.0 / n);
		Progress pp = [&sp] (double f) { return sp (f); };
		r.clear ();
		bool ok = fn (pp, r);
		if (ok && !r.empty ()) {
			reports.push_back (r);
		}
		++i;
		return ok;
	};

	if (!step (cs.dc,        [&] (Progress const& p, std::string& rr) { return remove_dc (a, rate, p, rr); })) return false;
	if (!step (cs.declip,    [&] (Progress const& p, std::string& rr) { return declip (a, rate, cs.clip, p, rr); })) return false;
	if (!step (cs.declick,   [&] (Progress const& p, std::string& rr) { return declick (a, rate, cs.click, p, rr); })) return false;
	if (!step (cs.decrackle, [&] (Progress const& p, std::string& rr) { return decrackle (a, rate, cs.crackle, p, rr); })) return false;
	if (!step (cs.dehum,     [&] (Progress const& p, std::string& rr) { return dehum (a, rate, cs.hum, p, rr); })) return false;
	if (cs.ai && cs.ai_steps > 0) {
		SubProgress sp (prog, (double)i / n, (double)cs.ai_steps / n);
		Progress pp = [&sp] (double f) { return sp (f); };
		std::vector<std::string> ar;
		if (!cs.ai (a, rate, pp, ar)) {
			return false;
		}
		reports.insert (reports.end (), ar.begin (), ar.end ());
		i += cs.ai_steps;
	}
	if (!step (cs.deplosive, [&] (Progress const& p, std::string& rr) { return deplosive (a, rate, cs.plosive, p, rr); })) return false;
	if (!step (cs.dewind,    [&] (Progress const& p, std::string& rr) { return dewind (a, rate, cs.wind, p, rr); })) return false;
	if (!step (cs.dehiss,    [&] (Progress const& p, std::string& rr) { return dehiss (a, rate, cs.hiss, p, rr); })) return false;
	if (!step (cs.dewow,     [&] (Progress const& p, std::string& rr) { return dewow (a, rate, cs.wow, p, rr); })) return false;
	if (prog) {
		prog (1.0);
	}
	return true;
}
