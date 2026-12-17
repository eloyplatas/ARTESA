/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#include <algorithm>
#include <mutex>

#include "ardour/artesa_remote.h"

using namespace ARDOUR;

namespace {
std::mutex                      _lock;
std::vector<ArtesaRemote::Tool> _tools;
}

std::string
ArtesaRemote::normalize_name (std::string const& n)
{
	std::string r (n);
	std::replace (r.begin (), r.end (), '/', '_');
	std::replace (r.begin (), r.end (), '.', '_');
	return r;
}

void
ArtesaRemote::register_tool (Tool const& t)
{
	std::lock_guard<std::mutex> lm (_lock);
	std::string const           key = normalize_name (t.name);
	for (auto& x : _tools) {
		if (normalize_name (x.name) == key) {
			x = t;
			return;
		}
	}
	_tools.push_back (t);
}

void
ArtesaRemote::unregister_all ()
{
	std::lock_guard<std::mutex> lm (_lock);
	_tools.clear ();
}

std::vector<ArtesaRemote::Tool>
ArtesaRemote::tools ()
{
	std::lock_guard<std::mutex> lm (_lock);
	return _tools;
}

bool
ArtesaRemote::find (std::string const& name, Tool& out)
{
	std::string const           key = normalize_name (name);
	std::lock_guard<std::mutex> lm (_lock);
	for (auto const& x : _tools) {
		if (normalize_name (x.name) == key) {
			out = x;
			return true;
		}
	}
	return false;
}
