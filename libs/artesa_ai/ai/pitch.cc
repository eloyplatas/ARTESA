/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <map>
#include <mutex>

#include "ai/audio_util.h"
#include "ai/models.h"
#include "ai/pitch.h"

using namespace ArtesaAI;
namespace fs = std::filesystem;

PitchModelInfo::PitchModelInfo ()
	: rate (16000)
	, hop (160)
	, f0_min (32.70)
	, f0_max (1975.5)
	, bins (360)
	, threshold (0.006)
{
}

PitchOptions::PitchOptions ()
	: confidence (0.5)
	, gate_db (-50)
	, min_note_ms (60)
	, split_cents (70)
	, onset_db (6)
	, f0_low (0)
	, f0_high (0)
	, bends (false)
	, velocity_range_db (40)
{
}

namespace {

std::string const model_id = "pitch-fcpe";

std::mutex                                  session_lock;
std::map<std::string, std::shared_ptr<Session> > sessions; /* by device name */

bool
read_info (PitchModelInfo& m, std::string& error)
{
	std::string const json = (fs::path (Models::dir ()) / (model_id + ".json")).string ();
	std::map<std::string, std::string> v;
	if (!read_flat_json (json, v, error)) {
		return false;
	}
	auto txt = [&] (char const* k) { auto i = v.find (k); return i == v.end () ? std::string () : i->second; };
	auto num = [&] (char const* k, double d) { auto i = v.find (k); return i == v.end () ? d : atof (i->second.c_str ()); };
	if (txt ("kind") != "fcpe") {
		error = json + " is not an FCPE model";
		return false;
	}
	m.id        = txt ("id");
	m.title     = txt ("title");
	m.license   = txt ("license");
	m.file      = txt ("file");
	m.input     = txt ("input");
	m.output    = txt ("output");
	m.rate      = (int)num ("sample_rate", 16000);
	m.hop       = (int)num ("hop", 160);
	m.f0_min    = num ("f0_min", 32.70);
	m.f0_max    = num ("f0_max", 1975.5);
	m.bins      = (int)num ("bins", 360);
	m.threshold = num ("threshold", 0.006);
	m.onnx_path = (fs::path (Models::dir ()) / m.file).string ();
	if (m.file.empty () || m.input.empty () || m.output.empty () || m.bins < 9 || m.hop < 1) {
		error = json + ": incomplete model description";
		return false;
	}
	std::error_code ec;
	if (!fs::is_regular_file (m.onnx_path, ec)) {
		error = "missing " + m.onnx_path;
		return false;
	}
	return true;
}

double
median (std::vector<double> v)
{
	if (v.empty ()) {
		return 0;
	}
	size_t const n = v.size () / 2;
	std::nth_element (v.begin (), v.begin () + n, v.end ());
	double m = v[n];
	if (v.size () % 2 == 0) {
		m = (m + *std::max_element (v.begin (), v.begin () + n)) * 0.5;
	}
	return m;
}

} // namespace

bool
PitchEstimator::installed (PitchModelInfo* info, std::string* error)
{
	PitchModelInfo m;
	std::string    e;
	bool const     ok = read_info (m, e);
	if (info) {
		*info = m;
	}
	if (error) {
		*error = e;
	}
	return ok;
}

void
PitchEstimator::release_sessions ()
{
	std::lock_guard<std::mutex> lm (session_lock);
	sessions.clear ();
}

void
PitchEstimator::decode (float const* sal, size_t frames, PitchModelInfo const& m, double threshold,
                        std::vector<float>& f0, std::vector<float>& confidence)
{
	int const B = m.bins;
	/* torchfcpe's cent table: evenly spaced in cents from f0_min to f0_max */
	std::vector<double> cents ((size_t)B);
	double const        c0 = 1200.0 * std::log2 (m.f0_min / 10.0);
	double const        c1 = 1200.0 * std::log2 (m.f0_max / 10.0);
	for (int k = 0; k < B; ++k) {
		cents[k] = c0 + (c1 - c0) * (double)k / (double)(B - 1);
	}
	f0.assign (frames, 0.f);
	confidence.assign (frames, 0.f);
	for (size_t t = 0; t < frames; ++t) {
		float const* y  = sal + t * (size_t)B;
		int          mx = 0;
		for (int k = 1; k < B; ++k) {
			if (y[k] > y[mx]) {
				mx = k;
			}
		}
		confidence[t] = y[mx];
		if (!(y[mx] > threshold)) {
			continue;
		}
		/* the nine bins around the peak, clamped at the edges (repeats, as torch.gather) */
		double num = 0, den = 0;
		for (int j = -4; j <= 4; ++j) {
			int const k = std::min (B - 1, std::max (0, mx + j));
			num += cents[k] * y[k];
			den += y[k];
		}
		if (den <= 0) {
			continue;
		}
		double const hz = 10.0 * std::pow (2.0, num / den / 1200.0);
		f0[t]           = hz < m.f0_min ? 0.f : (float)hz;
	}
}

bool
PitchEstimator::track (Device device, Planar const& audio, double rate, std::function<bool (double)> progress,
                       PitchTrack& out, std::string& device_used, std::string& error)
{
	PitchModelInfo m;
	if (!read_info (m, error)) {
		return false;
	}
	if (audio.empty () || audio[0].empty ()) {
		error = "no audio";
		return false;
	}
	if (progress && !progress (0.02)) {
		error = "cancelled";
		return false;
	}

	/* mono at the model's rate */
	size_t const       N = audio[0].size ();
	std::vector<float> mono (N, 0.f);
	for (auto const& ch : audio) {
		for (size_t i = 0; i < N && i < ch.size (); ++i) {
			mono[i] += ch[i];
		}
	}
	for (auto& s : mono) {
		s /= (float)audio.size ();
	}
	long const         M = resampled_length ((long)N, rate, m.rate);
	std::vector<float> x;
	if (!resample (mono, rate, x, m.rate, M, error)) {
		return false;
	}
	/* the front end reflects 432 samples at each end: keep at least one window */
	size_t const real_len = x.size ();
	if (x.size () < 1024) {
		x.resize (1024, 0.f);
	}
	for (auto& s : x) {
		s = std::max (-1.f, std::min (1.f, s)); /* FCPE expects [-1, 1] */
	}
	if (progress && !progress (0.1)) {
		error = "cancelled";
		return false;
	}

	std::shared_ptr<Session> s;
	{
		std::lock_guard<std::mutex> lm (session_lock);
		auto                        i = sessions.find (device_name (device));
		if (i != sessions.end ()) {
			s = i->second;
		}
	}
	if (!s) {
		s = Runtime::instance ().open (m.onnx_path, device, error);
		if (!s) {
			return false;
		}
		std::lock_guard<std::mutex> lm (session_lock);
		sessions[device_name (device)] = s;
	}
	device_used = s->device ();

	/* the attention is global, so one run for the whole signal (FCPE's own
	 * use); very long material in parts of five minutes */
	size_t const       part   = (size_t)m.rate * 300;
	size_t const       frames = x.size () / (size_t)m.hop + 1;
	std::vector<float> sal (frames * (size_t)m.bins, 0.f);
	for (size_t a = 0; a < x.size (); a += part) {
		size_t       b = std::min (x.size (), a + part);
		if (x.size () - b < (size_t)m.rate * 10) {
			b = x.size (); /* no short tail on its own */
		}
		std::vector<float>   seg (x.begin () + a, x.begin () + b);
		if (seg.size () < 1024) {
			seg.resize (1024, 0.f);
		}
		std::vector<float>   o;
		std::vector<int64_t> shape;
		if (!s->run (m.input, { 1, (int64_t)seg.size () }, seg.data (), m.output, o, shape, error)) {
			return false;
		}
		if (shape.size () != 3 || shape[2] != m.bins) {
			error = "unexpected output shape from the pitch model";
			return false;
		}
		size_t const f0i = a / (size_t)m.hop;
		for (size_t t = 0; t < (size_t)shape[1] && f0i + t < frames; ++t) {
			std::copy (o.begin () + t * m.bins, o.begin () + (t + 1) * m.bins, sal.begin () + (f0i + t) * m.bins);
		}
		if (progress && !progress (0.1 + 0.8 * (double)b / (double)x.size ())) {
			error = "cancelled";
			return false;
		}
		if (b == x.size ()) {
			break;
		}
	}

	size_t const keep = std::min (frames, real_len / (size_t)m.hop + 1);
	out.hop_seconds   = (double)m.hop / (double)m.rate;
	decode (sal.data (), keep, m, m.threshold, out.f0, out.confidence);

	/* level around each frame (the analysis window, 1024 samples) */
	out.level_db.assign (keep, -120.f);
	for (size_t t = 0; t < keep; ++t) {
		long const a  = std::max (0L, (long)(t * m.hop) - 432);
		long const b  = std::min ((long)real_len, (long)(t * m.hop) + 592);
		double     e  = 0;
		for (long i = a; i < b; ++i) {
			e += (double)x[i] * x[i];
		}
		double const rms = b > a ? std::sqrt (e / (double)(b - a)) : 0;
		out.level_db[t] = rms > 1e-6 ? (float)(20.0 * std::log10 (rms)) : -120.f;
	}
	if (progress) {
		progress (1.0);
	}
	return true;
}

std::vector<PitchNote>
PitchEstimator::notes (PitchTrack const& tr, PitchOptions const& o)
{
	std::vector<PitchNote> notes;
	size_t const           n = tr.f0.size ();
	if (n == 0) {
		return notes;
	}
	float const loudest = *std::max_element (tr.level_db.begin (), tr.level_db.end ());

	std::vector<double> midi (n, 0);
	std::vector<char>   voiced (n, 0);
	for (size_t i = 0; i < n; ++i) {
		double const f = tr.f0[i];
		bool         v = f > 0 && tr.confidence[i] >= o.confidence && tr.level_db[i] >= loudest + o.gate_db;
		if (o.f0_low > 0 && f < o.f0_low) {
			v = false;
		}
		if (o.f0_high > 0 && f > o.f0_high) {
			v = false;
		}
		voiced[i] = v;
		if (v) {
			midi[i] = 69.0 + 12.0 * std::log2 (f / 440.0);
		}
	}
	/* a three-frame median over voiced frames: removes single-frame octave slips */
	std::vector<double> sm (midi);
	for (size_t i = 1; i + 1 < n; ++i) {
		if (voiced[i - 1] && voiced[i] && voiced[i + 1]) {
			double a = midi[i - 1], b = midi[i], c = midi[i + 1];
			sm[i]    = std::max (std::min (a, b), std::min (std::max (a, b), c));
		}
	}

	double const hop       = tr.hop_seconds;
	long const   min_len   = std::max (1L, (long)std::ceil (o.min_note_ms / 1000.0 / hop));
	long const   hold      = 3;  /* frames a pitch change must last (30 ms) */
	long const   max_gap   = 2;  /* unvoiced frames bridged inside a note */
	double const split     = o.split_cents / 100.0;

	auto finish = [&] (long a, long b) {
		/* frames [a, b) */
		std::vector<double> v;
		float               peak = -120.f;
		for (long i = a; i < b; ++i) {
			if (voiced[i]) {
				v.push_back (sm[i]);
				peak = std::max (peak, tr.level_db[i]);
			}
		}
		if (v.empty () || b - a < min_len) {
			return;
		}
		double const med = median (v);
		PitchNote    p;
		p.start    = (double)a * hop;
		p.end      = (double)b * hop;
		p.note     = (int)std::lround (med);
		p.cents    = (med - p.note) * 100.0;
		double const rel = (double)(peak - loudest);
		p.velocity = std::max (1, std::min (127, (int)std::lround (127.0 * (1.0 + rel / std::max (1.0, o.velocity_range_db)))));
		if (p.note < 0 || p.note > 127) {
			return;
		}
		if (o.bends) {
			double last = 1e9;
			for (long i = a; i < b; ++i) {
				if (!voiced[i]) {
					continue;
				}
				double const d = sm[i] - p.note;
				if (std::fabs (d - last) > 0.02) {
					p.bend.push_back (std::make_pair ((double)i * hop, d));
					last = d;
				}
			}
		}
		notes.push_back (p);
	};

	long   start = -1;   /* first frame of the current note */
	long   last  = -1;   /* last voiced frame of it */
	double ref   = 0;    /* its pitch: mean of its recent frames */
	long   moved = 0;    /* frames in a row away from ref */
	std::vector<double> recent;

	auto begin_note = [&] (long i) {
		start = i;
		last  = i;
		moved = 0;
		recent.assign (1, sm[i]);
		ref = sm[i];
	};

	for (long i = 0; i < (long)n; ++i) {
		if (!voiced[i]) {
			if (start >= 0 && i - last > max_gap) {
				finish (start, last + 1);
				start = -1;
			}
			continue;
		}
		if (start < 0) {
			begin_note (i);
			continue;
		}
		/* a re-attack on the same pitch: the level jumps */
		if (o.onset_db > 0 && i - start >= min_len && i >= 3) {
			float const before = std::min (tr.level_db[i - 3], std::min (tr.level_db[i - 2], tr.level_db[i - 1]));
			if (tr.level_db[i] - before >= o.onset_db && std::fabs (sm[i] - ref) <= split) {
				finish (start, i);
				begin_note (i);
				continue;
			}
		}
		if (std::fabs (sm[i] - ref) > split) {
			if (++moved >= hold) {
				long const at = i - hold + 1;
				finish (start, at);
				begin_note (at);
				for (long k = at + 1; k <= i; ++k) {
					if (voiced[k]) {
						recent.push_back (sm[k]);
						last = k;
					}
				}
				double sum = 0;
				for (double r : recent) {
					sum += r;
				}
				ref = sum / (double)recent.size ();
			}
			last = i;
			continue;
		}
		moved = 0;
		last  = i;
		recent.push_back (sm[i]);
		if (recent.size () > 10) {
			recent.erase (recent.begin ());
		}
		double sum = 0;
		for (double r : recent) {
			sum += r;
		}
		ref = sum / (double)recent.size ();
	}
	if (start >= 0) {
		finish (start, last + 1);
	}
	return notes;
}
