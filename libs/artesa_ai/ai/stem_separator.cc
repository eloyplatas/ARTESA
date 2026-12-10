/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#include <algorithm>
#include <chrono>
#include <cstring>
#include <memory>
#include <mutex>

#include <samplerate.h>

#include "ai/restorer.h"
#include "ai/stem_separator.h"

using namespace ArtesaAI;

namespace {

std::mutex                                                cache_lock;
std::map<std::string, std::shared_ptr<Session>>           session_cache;

std::shared_ptr<Session>
get_session (std::string const& path, Device d, std::string& error)
{
	std::string const key = path + "|" + device_name (d);
	{
		std::lock_guard<std::mutex> lm (cache_lock);
		auto i = session_cache.find (key);
		if (i != session_cache.end ()) {
			return i->second;
		}
	}
	std::shared_ptr<Session> s = Runtime::instance ().open (path, d, error);
	if (s) {
		std::lock_guard<std::mutex> lm (cache_lock);
		session_cache[key] = s;
	}
	return s;
}

/** Resample interleaved stereo. Returns false on error. */
bool
resample (std::vector<float> const& in, int in_rate, std::vector<float>& out, int out_rate, int64_t out_frames, std::string& error)
{
	if (in_rate == out_rate) {
		out = in;
		out.resize ((size_t)out_frames * 2, 0.f);
		return true;
	}
	int64_t const in_frames = (int64_t)in.size () / 2;
	double const  ratio     = (double)out_rate / (double)in_rate;
	out.assign ((size_t)(in_frames * ratio + 64) * 2, 0.f);

	SRC_DATA d;
	memset (&d, 0, sizeof (d));
	d.data_in       = in.data ();
	d.input_frames  = (long)in_frames;
	d.data_out      = out.data ();
	d.output_frames = (long)(out.size () / 2);
	d.src_ratio     = ratio;
	d.end_of_input  = 1;

	int const rc = src_simple (&d, SRC_SINC_BEST_QUALITY, 2);
	if (rc) {
		error = std::string ("resampling failed: ") + src_strerror (rc);
		return false;
	}
	out.resize ((size_t)out_frames * 2, 0.f);
	return true;
}

} // namespace

void
StemSeparator::release_sessions ()
{
	{
		std::lock_guard<std::mutex> lm (cache_lock);
		session_cache.clear ();
	}
	Restorer::release_sessions ();
}

bool
StemSeparator::separate (ModelInfo const& model, Device device,
                         Planar const& input, int sample_rate,
                         std::vector<std::string> const& wanted_in,
                         std::function<bool (double)> progress,
                         SeparationResult& result, std::string& error)
{
	auto const t0 = std::chrono::steady_clock::now ();

	if (input.empty () || input[0].empty ()) {
		error = "no audio";
		return false;
	}
	if (!Models::installed (model)) {
		error = "the model is not installed";
		return false;
	}
	if (model.kind == ModelInfo::StemsPrepared) {
		result.stems.clear ();
		result.fallback.clear ();
		if (!Restorer::separate (model.id, device, input, (double)sample_rate, wanted_in, progress,
		                         result.stems, result.device, error)) {
			return false;
		}
		result.seconds = std::chrono::duration<double> (std::chrono::steady_clock::now () - t0).count ();
		return true;
	}

	std::vector<std::string> wanted = wanted_in.empty () ? model.sources : wanted_in;
	for (auto const& w : wanted) {
		if (std::find (model.sources.begin (), model.sources.end (), w) == model.sources.end ()) {
			error = "the model has no stem '" + w + "'";
			return false;
		}
	}

	/* 1. interleaved stereo at the model's rate */
	int64_t const in_frames = (int64_t)input[0].size ();
	std::vector<float> inter ((size_t)in_frames * 2);
	for (int64_t i = 0; i < in_frames; ++i) {
		inter[2 * i]     = input[0][i];
		inter[2 * i + 1] = input.size () > 1 ? input[1][i] : input[0][i];
	}

	int const     rate   = model.sample_rate;
	int64_t const frames = (int64_t)((double)in_frames * rate / sample_rate + 0.5);
	std::vector<float> mix;
	if (!resample (inter, sample_rate, mix, rate, frames, error)) {
		return false;
	}
	inter.clear ();
	inter.shrink_to_fit ();

	/* 2. sessions (one, or one per stem for specialist bags) */
	struct Net {
		std::shared_ptr<Session> session;
		std::vector<std::string> stems; ///< stems taken from this network
	};
	std::vector<Net> nets;
	for (auto const& f : model.files) {
		Net n;
		if (model.kind == ModelInfo::StemsSpecialist) {
			if (std::find (wanted.begin (), wanted.end (), f.stem) == wanted.end ()) {
				continue; /* not needed: skip the whole network */
			}
			n.stems = { f.stem };
		} else {
			n.stems = wanted;
		}
		n.session = get_session (Models::path (f), device, error);
		if (!n.session) {
			return false;
		}
		result.device   = n.session->device ();
		result.fallback = n.session->fallback_reason ();
		nets.push_back (n);
	}

	/* 3. overlap-add over fixed-size segments (quarter overlap, triangular
	 * fades: the scheme Demucs uses itself) */
	int64_t const seg     = model.segment;
	int64_t const overlap = seg / 4;
	int64_t const stride  = seg - overlap;
	int64_t const chunks  = std::max<int64_t> (1, (frames + stride - 1) / stride);

	std::vector<float> window ((size_t)seg, 1.f);
	for (int64_t i = 0; i < overlap; ++i) {
		float const v              = (float)i / (float)(overlap - 1);
		window[i]                  = v;
		window[(size_t)(seg - 1 - i)] = v;
	}

	std::map<std::string, std::vector<float>> acc; /* planar L|R, model rate */
	for (auto const& w : wanted) {
		acc[w].assign ((size_t)frames * 2, 0.f);
	}
	std::vector<float> weight ((size_t)frames, 0.f);

	std::vector<float>   chunk ((size_t)seg * 2);
	std::vector<float>   out;
	std::vector<int64_t> out_shape;
	std::vector<int64_t> const shape = { 1, 2, seg };

	size_t const steps = (size_t)chunks * nets.size ();
	size_t       step  = 0;

	for (int64_t c = 0; c < chunks; ++c) {
		int64_t const start = c * stride;
		int64_t const len   = std::min (seg, frames - start);

		/* planar (1, 2, seg), zero padded */
		std::fill (chunk.begin (), chunk.end (), 0.f);
		for (int64_t i = 0; i < len; ++i) {
			chunk[(size_t)i]       = mix[(size_t)(2 * (start + i))];
			chunk[(size_t)(seg + i)] = mix[(size_t)(2 * (start + i) + 1)];
		}

		for (auto& n : nets) {
			if (!n.session->run (model.input, shape, chunk.data (), model.output, out, out_shape, error)) {
				return false;
			}
			/* (1, S, 2, seg) */
			if (out_shape.size () != 4 || out_shape[1] != (int64_t)model.sources.size () || out_shape[2] != 2 || out_shape[3] != seg) {
				error = "unexpected model output shape";
				return false;
			}
			for (auto const& s : n.stems) {
				size_t const row = std::find (model.sources.begin (), model.sources.end (), s) - model.sources.begin ();
				float const* L   = out.data () + (row * 2 + 0) * seg;
				float const* R   = out.data () + (row * 2 + 1) * seg;
				float*       aL  = acc[s].data ();
				float*       aR  = acc[s].data () + frames;
				for (int64_t i = 0; i < len; ++i) {
					aL[start + i] += L[i] * window[i];
					aR[start + i] += R[i] * window[i];
				}
			}
			++step;
			if (progress && !progress ((double)step / (double)steps)) {
				error = "cancelled";
				return false;
			}
		}
		for (int64_t i = 0; i < len; ++i) {
			weight[(size_t)(start + i)] += window[i];
		}
	}

	/* 4. normalise, back to the original rate and length */
	result.stems.clear ();
	for (auto& a : acc) {
		std::vector<float> st ((size_t)frames * 2);
		float const*       L = a.second.data ();
		float const*       R = a.second.data () + frames;
		for (int64_t i = 0; i < frames; ++i) {
			float const w = std::max (weight[(size_t)i], 1e-8f);
			st[(size_t)(2 * i)]     = L[i] / w;
			st[(size_t)(2 * i + 1)] = R[i] / w;
		}
		a.second.clear ();
		a.second.shrink_to_fit ();

		std::vector<float> back;
		if (!resample (st, rate, back, sample_rate, in_frames, error)) {
			return false;
		}
		Planar p (2, std::vector<float> ((size_t)in_frames));
		for (int64_t i = 0; i < in_frames; ++i) {
			p[0][(size_t)i] = back[(size_t)(2 * i)];
			p[1][(size_t)i] = back[(size_t)(2 * i + 1)];
		}
		result.stems[a.first] = std::move (p);
	}

	result.seconds = std::chrono::duration<double> (std::chrono::steady_clock::now () - t0).count ();
	return true;
}
