/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#include <cctype>
#include <cmath>
#include <cstring>
#include <fstream>
#include <sstream>

#include <samplerate.h>

#include "ai/audio_util.h"

/** Values of a flat JSON object (strings, numbers, booleans, arrays of strings). */
bool
ArtesaAI::parse_flat_json (std::string const& s, std::map<std::string, std::string>& out, std::string& error)
{
	size_t i = 0;
	auto ws = [&] () { while (i < s.size () && isspace ((unsigned char)s[i])) ++i; };
	auto str = [&] (std::string& v) -> bool {
		if (i >= s.size () || s[i] != '"') return false;
		++i;
		v.clear ();
		while (i < s.size () && s[i] != '"') {
			if (s[i] == '\\' && i + 1 < s.size ()) {
				char e = s[++i];
				v += e == 'n' ? '\n' : e == 't' ? '\t' : e;
				++i;
				continue;
			}
			v += s[i++];
		}
		if (i >= s.size ()) return false;
		++i;
		return true;
	};
	ws ();
	if (i >= s.size () || s[i] != '{') { error = "not a JSON object"; return false; }
	++i;
	for (;;) {
		ws ();
		if (i < s.size () && s[i] == '}') return true;
		std::string key, val;
		if (!str (key)) { error = "bad key"; return false; }
		ws ();
		if (i >= s.size () || s[i] != ':') { error = "missing ':'"; return false; }
		++i;
		ws ();
		if (i < s.size () && s[i] == '"') {
			if (!str (val)) { error = "bad string"; return false; }
		} else if (i < s.size () && s[i] == '[') {
			++i;
			for (;;) {
				ws ();
				if (i < s.size () && s[i] == ']') { ++i; break; }
				std::string item;
				if (!str (item)) { error = "bad array"; return false; }
				val += (val.empty () ? "" : ",") + item;
				ws ();
				if (i < s.size () && s[i] == ',') ++i;
			}
		} else {
			size_t b = i;
			while (i < s.size () && s[i] != ',' && s[i] != '}' && !isspace ((unsigned char)s[i])) ++i;
			val = s.substr (b, i - b);
		}
		out[key] = val;
		ws ();
		if (i < s.size () && s[i] == ',') { ++i; continue; }
		if (i < s.size () && s[i] == '}') return true;
		error = "bad JSON";
		return false;
	}
}


bool
ArtesaAI::read_flat_json (std::string const& path, std::map<std::string, std::string>& out, std::string& error)
{
	std::ifstream f (path);
	if (!f) {
		error = "cannot read " + path;
		return false;
	}
	std::stringstream ss;
	ss << f.rdbuf ();
	if (!parse_flat_json (ss.str (), out, error)) {
		error = path + ": " + error;
		return false;
	}
	return true;
}

long
ArtesaAI::resampled_length (long len, double from, double to)
{
	if (std::fabs (from - to) < 0.5) {
		return len;
	}
	return (long)std::llround ((double)len * to / from);
}

bool
ArtesaAI::resample (std::vector<float> const& in, double from, std::vector<float>& out, double to, long out_len, std::string& error)
{
	if (std::fabs (from - to) < 0.5 || in.empty ()) {
		out = in;
		out.resize ((size_t)std::max (0L, out_len), 0.f);
		return true;
	}
	double const ratio = to / from;
	out.assign ((size_t)(in.size () * ratio + 64), 0.f);
	SRC_DATA d;
	memset (&d, 0, sizeof (d));
	d.data_in       = in.data ();
	d.input_frames  = (long)in.size ();
	d.data_out      = out.data ();
	d.output_frames = (long)out.size ();
	d.src_ratio     = ratio;
	d.end_of_input  = 1;
	int const rc = src_simple (&d, SRC_SINC_BEST_QUALITY, 1);
	if (rc) {
		error = std::string ("resampling failed: ") + src_strerror (rc);
		return false;
	}
	out.resize ((size_t)std::max (0L, out_len), 0.f);
	return true;
}

std::vector<std::string>
ArtesaAI::split_list (std::string const& s)
{
	std::vector<std::string> v;
	size_t                   b = 0;
	while (b <= s.size () && !s.empty ()) {
		size_t const e = s.find (',', b);
		v.push_back (s.substr (b, e == std::string::npos ? std::string::npos : e - b));
		if (e == std::string::npos) {
			break;
		}
		b = e + 1;
	}
	return v;
}
