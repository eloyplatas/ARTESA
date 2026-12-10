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
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <mutex>
#include <sstream>

#include <csignal>
#include <deque>

#include <sys/wait.h>
#include <unistd.h>

#include <glibmm/fileutils.h>
#include <glibmm/miscutils.h>
#include <glibmm/spawn.h>

#include <samplerate.h>

#include "restore/fft.h"

#include "ai/models.h"
#include "ai/restorer.h"

using namespace ArtesaAI;
namespace fs = std::filesystem;

RestoreModelInfo::RestoreModelInfo ()
	: rate (44100)
	, channels (2)
	, segment (0)
	, overlap (0)
	, step (0.5)
	, n_fft (2048)
	, hop (441)
	, win (2048)
	, custom_ops (false)
	, random_weights (false)
{
}

/* ****************************************************************************/
/* catalog */

std::vector<RestoreModelEntry>
RestoreModels::catalog ()
{
	std::vector<RestoreModelEntry> c;
	c.push_back (RestoreModelEntry{ "voice-isolator", "Voice isolation",
	                                "Inworld Voice Isolator v1 (48 kHz): keeps the foreground voice, removes noise, music and background talkers.",
	                                "Apache-2.0", "~260 MB", "export_voice_isolator.py" });
	c.push_back (RestoreModelEntry{ "denoise", "Music denoise",
	                                "Mel-Band RoFormer by aufr33 (44.1 kHz stereo): removes broadband noise from music.",
	                                "MIT", "~900 MB", "export_roformer.py" });
	c.push_back (RestoreModelEntry{ "denoise-aggr", "Music denoise (aggressive)",
	                                "The aggressive variant of aufr33's denoise model: removes more, can dull the top end.",
	                                "MIT", "~900 MB", "export_roformer.py" });
	c.push_back (RestoreModelEntry{ "dereverb", "De-reverb (music and voice)",
	                                "Mel-Band RoFormer by anvuew: removes reverb, keeps the dry signal.",
	                                "GPL-3.0", "~900 MB", "export_roformer.py" });
	c.push_back (RestoreModelEntry{ "dereverb-room", "De-reverb (voice in a room)",
	                                "BS-RoFormer by anvuew (mono): a voice recorded in a room, made dry.",
	                                "GPL-3.0", "~120 MB", "export_roformer.py" });
	return c;
}

RestoreModelEntry const*
RestoreModels::find (std::string const& id)
{
	static std::vector<RestoreModelEntry> const cat = catalog ();
	for (auto const& e : cat) {
		if (e.id == id) {
			return &e;
		}
	}
	return 0;
}

namespace {

/** Values of a flat JSON object (strings, numbers, booleans, arrays of strings). */
bool
parse_flat_json (std::string const& s, std::map<std::string, std::string>& out, std::string& error)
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

} // namespace

bool
RestoreModels::read_info (std::string const& json_path, RestoreModelInfo& info, std::string& error)
{
	std::ifstream f (json_path);
	if (!f) {
		error = "cannot read " + json_path;
		return false;
	}
	std::stringstream ss;
	ss << f.rdbuf ();
	std::map<std::string, std::string> v;
	if (!parse_flat_json (ss.str (), v, error)) {
		error = json_path + ": " + error;
		return false;
	}
	auto num = [&] (char const* k, double def) { auto i = v.find (k); return i == v.end () ? def : atof (i->second.c_str ()); };
	auto txt = [&] (char const* k) { auto i = v.find (k); return i == v.end () ? std::string () : i->second; };
	info.id       = txt ("id");
	info.kind     = txt ("kind");
	info.title    = txt ("title");
	info.license  = txt ("license");
	info.file     = txt ("file");
	info.input    = txt ("input");
	info.output   = txt ("output");
	info.target   = txt ("target");
	info.rate     = (int)num ("sample_rate", 44100);
	info.channels = (int)num ("channels", 2);
	info.segment  = (long)num ("segment", 0);
	info.overlap  = (long)num ("overlap", 0);
	info.step     = num ("step", 0.5);
	info.n_fft    = (int)num ("n_fft", 2048);
	info.hop      = (int)num ("hop", 441);
	info.win      = (int)num ("win", info.n_fft);
	info.custom_ops     = !txt ("custom_ops").empty ();
	info.random_weights = txt ("random_weights") == "true";
	info.residual       = txt ("residual");
	info.python         = txt ("python");
	info.runner         = txt ("runner");
	info.stems.clear ();
	{
		std::string const s = txt ("stems");
		size_t            b = 0;
		while (b < s.size ()) {
			size_t const e = s.find (',', b);
			std::string  w = s.substr (b, e == std::string::npos ? std::string::npos : e - b);
			if (!w.empty ()) {
				info.stems.push_back (w);
			}
			if (e == std::string::npos) {
				break;
			}
			b = e + 1;
		}
	}
	if (info.stems.empty ()) {
		info.stems.push_back (info.target.empty () ? std::string ("target") : info.target);
	}
	if (info.input.empty ()) {
		info.input = info.kind == "roformer" ? "mix_spec" : "audio";
	}
	if (info.output.empty ()) {
		info.output = info.kind == "roformer" ? "stems_spec" : "voice";
	}
	info.onnx_path = (fs::path (json_path).parent_path () / info.file).string ();
	if ((info.kind != "roformer" && info.kind != "wave" && info.kind != "python") || info.segment <= 0 || info.channels < 1 ||
	    info.channels > 2 || (info.kind == "python" && (info.python.empty () || info.runner.empty ()))) {
		error = json_path + ": unknown model description";
		return false;
	}
	return true;
}

bool
RestoreModels::installed (std::string const& id, RestoreModelInfo* info, std::string* error)
{
	std::string const json = (fs::path (Models::dir ()) / (id + ".json")).string ();
	std::error_code   ec;
	if (!fs::is_regular_file (json, ec)) {
		if (error) *error = "not prepared";
		return false;
	}
	RestoreModelInfo i;
	std::string      err;
	if (!read_info (json, i, err)) {
		if (error) *error = err;
		return false;
	}
	if (i.kind == "python") {
		std::string const r = (fs::path (i.onnx_path) / i.runner).string ();
		if (!fs::is_regular_file (r, ec) || !fs::exists (i.python, ec)) {
			if (error) *error = (fs::exists (i.python, ec) ? r : i.python) + " is missing";
			return false;
		}
	} else if (!fs::is_regular_file (i.onnx_path, ec)) {
		if (error) *error = i.onnx_path + " is missing";
		return false;
	}
	if (info) *info = i;
	return true;
}

/* ****************************************************************************/
/* DSP helpers */

namespace {

using ArtesaRestore::Complex;
using ArtesaRestore::FFT;

std::mutex                                      cache_lock;
std::map<std::string, std::shared_ptr<Session>> session_cache;

std::shared_ptr<Session>
get_session (RestoreModelInfo const& m, Device d, std::string& error)
{
	std::string const key = m.onnx_path + "|" + device_name (d);
	{
		std::lock_guard<std::mutex> lm (cache_lock);
		auto i = session_cache.find (key);
		if (i != session_cache.end ()) {
			return i->second;
		}
	}
	OpenOptions oo;
	oo.optimize   = true;
	oo.custom_ops = m.custom_ops;
	oo.low_memory = m.kind == "roformer";
	std::shared_ptr<Session> s = Runtime::instance ().open (m.onnx_path, d, error, oo);
	if (s) {
		std::lock_guard<std::mutex> lm (cache_lock);
		session_cache[key] = s;
	}
	return s;
}

/** torch.hann_window (periodic), centred in n_fft when shorter. */
std::vector<float>
stft_window (int n_fft, int win)
{
	std::vector<float> w (n_fft, 0.f);
	int const off = (n_fft - win) / 2;
	for (int i = 0; i < win; ++i) {
		w[off + i] = (float)(0.5 - 0.5 * cos (2.0 * M_PI * i / win));
	}
	return w;
}

/** numpy/torch "reflect" index (edge not repeated). */
inline long
reflect (long i, long n)
{
	if (n == 1) return 0;
	long const p = 2 * (n - 1);
	i %= p;
	if (i < 0) i += p;
	return i < n ? i : p - i;
}

/** torch.stft (center=True, reflect, onesided, not normalised) of one
 * channel into out[re/im][f][t] (two planes of F*T). */
void
stft (float const* x, long L, int n_fft, int hop, std::vector<float> const& w, FFT const& fft,
      float* re, float* im, long T)
{
	int const   F   = n_fft / 2 + 1;
	long const  pad = n_fft / 2;
	std::vector<float>   buf (n_fft);
	std::vector<Complex> sp (F);
	for (long t = 0; t < T; ++t) {
		long const s = t * hop - pad;
		for (int i = 0; i < n_fft; ++i) {
			buf[i] = x[reflect (s + i, L)] * w[i];
		}
		fft.forward_real (buf.data (), sp.data ());
		for (int f = 0; f < F; ++f) {
			re[(size_t)f * T + t] = sp[f].real ();
			im[(size_t)f * T + t] = sp[f].imag ();
		}
	}
}

/** torch.istft (center=True, length L) of out[re/im][f][t]. */
void
istft (float const* re, float const* im, long T, int n_fft, int hop, std::vector<float> const& w, FFT const& fft,
       float* y, long L)
{
	int const  F     = n_fft / 2 + 1;
	long const total = (long)n_fft + (long)hop * (T - 1);
	std::vector<double>  acc (total, 0.0), env (total, 0.0);
	std::vector<Complex> sp (F);
	std::vector<float>   fr (n_fft);
	for (long t = 0; t < T; ++t) {
		for (int f = 0; f < F; ++f) {
			sp[f] = Complex (re[(size_t)f * T + t], im[(size_t)f * T + t]);
		}
		fft.inverse_real (sp.data (), fr.data ());
		long const s = t * hop;
		for (int i = 0; i < n_fft; ++i) {
			acc[s + i] += (double)fr[i] * w[i];
			env[s + i] += (double)w[i] * w[i];
		}
	}
	long const pad = n_fft / 2;
	for (long i = 0; i < L; ++i) {
		long const j = i + pad;
		y[i] = (j < total && env[j] > 1e-11) ? (float)(acc[j] / env[j]) : 0.f;
	}
}

bool
resample_channel (std::vector<float> const& in, double from, std::vector<float>& out, double to, long out_len, std::string& error)
{
	if (fabs (from - to) < 0.5) {
		out = in;
		out.resize ((size_t)out_len, 0.f);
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
	out.resize ((size_t)out_len, 0.f);
	return true;
}

std::vector<double>
linspace (double a, double b, long n)
{
	std::vector<double> v ((size_t)std::max (0L, n));
	for (long i = 0; i < n; ++i) {
		v[i] = n > 1 ? a + (b - a) * (double)i / (double)(n - 1) : a;
	}
	return v;
}

} // namespace

/* ****************************************************************************/

void
Restorer::release_sessions ()
{
	std::lock_guard<std::mutex> lm (cache_lock);
	session_cache.clear ();
}

bool
Restorer::run_segment (RestoreModelInfo const& m, Device d, Planar const& in, Planar& out, std::string& error)
{
	std::shared_ptr<Session> s = get_session (m, d, error);
	if (!s) {
		return false;
	}
	long const L = m.segment;
	int const  C = m.channels;
	if ((int)in.size () != C) {
		error = "wrong channel count";
		return false;
	}
	std::vector<float>   result;
	std::vector<int64_t> rshape;

	if (m.kind == "wave") {
		std::vector<float> x ((size_t)C * L, 0.f);
		for (int c = 0; c < C; ++c) {
			std::copy (in[c].begin (), in[c].begin () + std::min<long> (L, (long)in[c].size ()), x.begin () + (size_t)c * L);
		}
		std::vector<int64_t> shape = { C == 1 ? 1 : 1, C == 1 ? (int64_t)L : (int64_t)C * L };
		if (C > 1) {
			shape = { 1, (int64_t)C, (int64_t)L };
		}
		if (!s->run (m.input, shape, x.data (), m.output, result, rshape, error)) {
			return false;
		}
		if ((long)result.size () < (long)C * L) {
			error = "unexpected model output";
			return false;
		}
		out.assign (C, std::vector<float> ((size_t)L));
		for (int c = 0; c < C; ++c) {
			std::copy (result.begin () + (size_t)c * L, result.begin () + (size_t)(c + 1) * L, out[c].begin ());
		}
		return true;
	}

	/* roformer: STFT in, STFT out */
	std::vector<Planar> outs;
	if (!segment_stems (m, *s, in, { 0 }, outs, 0, error)) {
		return false;
	}
	out = std::move (outs[0]);
	return true;
}

bool
Restorer::segment_stems (RestoreModelInfo const& m, Session& s, Planar const& in, std::vector<size_t> const& keep,
                         std::vector<Planar>& outs, Planar* total, std::string& error)
{
	/* STFT in [1, 2C, F, T], every stem's STFT out [1, S·2C, F, T] */
	long const L = m.segment;
	int const  C = m.channels;
	int const  F = m.n_fft / 2 + 1;
	long const T = 1 + L / m.hop;
	size_t const S = m.stems.size ();
	FFT const  fft ((size_t)m.n_fft);
	std::vector<float> const w = stft_window (m.n_fft, m.win);
	std::vector<float> spec ((size_t)2 * C * F * T);
	for (int c = 0; c < C; ++c) {
		float* re = spec.data () + (size_t)(2 * c) * F * T;
		float* im = spec.data () + (size_t)(2 * c + 1) * F * T;
		stft (in[c].data (), L, m.n_fft, m.hop, w, fft, re, im, T);
	}
	std::vector<float>   result;
	std::vector<int64_t> rshape;
	std::vector<int64_t> shape = { 1, (int64_t)(2 * C), (int64_t)F, (int64_t)T };
	if (!s.run (m.input, shape, spec.data (), m.output, result, rshape, error)) {
		return false;
	}
	if (result.size () < S * spec.size ()) {
		error = "unexpected model output";
		return false;
	}
	size_t const plane = (size_t)F * T;
	auto         rebuild = [&] (size_t k, Planar& o) {
		o.assign (C, std::vector<float> ((size_t)L));
		for (int c = 0; c < C; ++c) {
			float const* re = result.data () + (k * 2 * C + 2 * c) * plane;
			float const* im = result.data () + (k * 2 * C + 2 * c + 1) * plane;
			istft (re, im, T, m.n_fft, m.hop, w, fft, o[c].data (), L);
		}
	};
	outs.assign (keep.size (), Planar ());
	for (size_t i = 0; i < keep.size (); ++i) {
		if (keep[i] >= S) {
			error = "no such stem";
			return false;
		}
		rebuild (keep[i], outs[i]);
	}
	if (total) {
		/* the iSTFT is linear: one of the summed spectra */
		for (size_t k = 1; k < S; ++k) {
			float const* a = result.data () + k * 2 * C * plane;
			for (size_t j = 0; j < 2 * C * plane; ++j) {
				result[j] += a[j];
			}
		}
		rebuild (0, *total);
	}
	return true;
}

bool
Restorer::process (RestoreModelInfo const& m, Device d, Planar const& in, Planar& out,
                   std::function<bool (double)> progress, std::string& error)
{
	int const  C = m.channels;
	long const N = in.empty () ? 0 : (long)in[0].size ();
	long const L = m.segment;
	out.assign (C, std::vector<float> ((size_t)N, 0.f));
	if (N == 0) {
		return true;
	}

	if (m.kind == "wave") {
		/* the Voice Isolator's enhance(): windows of L every L - overlap,
		 * the last one ending at the end, linear crossfades */
		long const ov = std::min (m.overlap, L / 2);
		if (N <= L) {
			Planar seg (C, std::vector<float> ((size_t)L, 0.f)), y;
			for (int c = 0; c < C; ++c) {
				std::copy (in[c].begin (), in[c].end (), seg[c].begin ());
			}
			if (!run_segment (m, d, seg, y, error)) {
				return false;
			}
			for (int c = 0; c < C; ++c) {
				std::copy (y[c].begin (), y[c].begin () + N, out[c].begin ());
			}
			if (progress) progress (1.0);
			return true;
		}
		std::vector<long> starts;
		for (long s = 0; s < N - L; s += L - ov) {
			starts.push_back (s);
		}
		starts.push_back (N - L);
		std::vector<double> acc ((size_t)C * N, 0.0), wsum ((size_t)N, 0.0);
		for (size_t k = 0; k < starts.size (); ++k) {
			long const s = starts[k], e = s + L;
			std::vector<double> wt ((size_t)L, 1.0);
			if (k > 0) {
				long const fade_in = std::max (0L, std::min (L, starts[k - 1] + L - ov - s));
				std::fill (wt.begin (), wt.begin () + fade_in, 0.0);
				std::vector<double> ramp = linspace (0, 1, ov);
				for (long i = 0; i < ov && fade_in + i < L; ++i) wt[fade_in + i] = ramp[i];
			}
			if (ov > 0 && e < N) {
				std::vector<double> ramp = linspace (1, 0, ov);
				for (long i = 0; i < ov; ++i) wt[L - ov + i] = ramp[i];
			}
			Planar seg (C), y;
			for (int c = 0; c < C; ++c) {
				seg[c].assign (in[c].begin () + s, in[c].begin () + e);
			}
			if (!run_segment (m, d, seg, y, error)) {
				return false;
			}
			for (int c = 0; c < C; ++c) {
				for (long i = 0; i < L; ++i) {
					acc[(size_t)c * N + s + i] += y[c][i] * wt[i];
				}
			}
			for (long i = 0; i < L; ++i) {
				wsum[s + i] += wt[i];
			}
			if (progress && !progress ((double)(k + 1) / (double)starts.size ())) {
				error = "cancelled";
				return false;
			}
		}
		for (int c = 0; c < C; ++c) {
			for (long i = 0; i < N; ++i) {
				out[c][i] = (float)(acc[(size_t)c * N + i] / std::max (wsum[i], 1e-6));
			}
		}
		return true;
	}

	std::vector<Planar> outs;
	if (!process_stems (m, d, in, { 0 }, outs, 0, progress, error)) {
		return false;
	}
	out = std::move (outs[0]);
	return true;
}

bool
Restorer::process_stems (RestoreModelInfo const& m, Device d, Planar const& in, std::vector<size_t> const& keep,
                         std::vector<Planar>& out, Planar* total,
                         std::function<bool (double)> progress, std::string& error)
{
	int const  C = m.channels;
	long const N = in.empty () ? 0 : (long)in[0].size ();
	long const L = m.segment;
	if ((int)in.size () != C) {
		error = "wrong channel count";
		return false;
	}
	for (size_t k : keep) {
		if (k >= m.stems.size ()) {
			error = "no such stem";
			return false;
		}
	}
	if (m.kind == "python") {
		return run_python (m, in, keep, out, total, progress, error);
	}
	if (m.kind != "roformer") {
		error = "the model has no stems";
		return false;
	}
	out.assign (keep.size (), Planar (C, std::vector<float> ((size_t)N, 0.f)));
	if (total) {
		total->assign (C, std::vector<float> ((size_t)N, 0.f));
	}
	if (N == 0) {
		return true;
	}
	std::shared_ptr<Session> session = get_session (m, d, error);
	if (!session) {
		return false;
	}

	/* ZFTurbo's demix() (utils/model_utils.py): segments every step * L,
	 * fades of L/10, the input reflected L - hop out on each side */
	long const hop    = std::max (1L, (long)(L * m.step));
	long const border = L - hop;
	bool const wide   = N > 2 * border && border > 0;
	long const M      = wide ? N + 2 * border : N;
	Planar     x (C, std::vector<float> ((size_t)M));
	for (int c = 0; c < C; ++c) {
		for (long i = 0; i < M; ++i) {
			x[c][i] = wide ? in[c][reflect (i - border, N)] : in[c][i];
		}
	}
	long const fade = L / 10;
	long const nseg = std::max (1L, (M - L + hop - 1) / hop + 1);
	/* float accumulators (six stems of a long region add up), the weights in double */
	size_t const        nacc = keep.size () + (total ? 1 : 0);
	std::vector<Planar> acc (nacc, Planar (C, std::vector<float> ((size_t)M, 0.f)));
	std::vector<double> wsum ((size_t)M, 0.0);
	std::vector<double> const fin = linspace (0, 1, fade), fout = linspace (1, 0, fade);
	for (long k = 0; k < nseg; ++k) {
		long const s = k * hop;
		long const n = std::min (L, M - s);
		Planar     seg (C, std::vector<float> ((size_t)L, 0.f));
		for (int c = 0; c < C; ++c) {
			for (long i = 0; i < n; ++i) seg[c][i] = x[c][s + i];
			if (n < L && n > L / 2) {
				/* numpy reflect past the end */
				for (long i = n; i < L; ++i) seg[c][i] = x[c][s + reflect (i, n)];
			}
		}
		std::vector<Planar> ys;
		Planar              ysum;
		if (!segment_stems (m, *session, seg, keep, ys, total ? &ysum : 0, error)) {
			return false;
		}
		if (total) {
			ys.push_back (std::move (ysum));
		}
		std::vector<double> wt ((size_t)L, 1.0);
		if (k > 0) {
			for (long i = 0; i < fade; ++i) wt[i] = fin[i];
		}
		if (k < nseg - 1) {
			for (long i = 0; i < fade; ++i) wt[L - fade + i] = fout[i];
		}
		for (size_t j = 0; j < nacc; ++j) {
			for (int c = 0; c < C; ++c) {
				float*       a = acc[j][c].data () + s;
				float const* y = ys[j][c].data ();
				for (long i = 0; i < n; ++i) {
					a[i] += (float)(y[i] * wt[i]);
				}
			}
		}
		for (long i = 0; i < n; ++i) {
			wsum[s + i] += wt[i];
		}
		if (progress && !progress ((double)(k + 1) / (double)nseg)) {
			error = "cancelled";
			return false;
		}
	}
	long const off = wide ? border : 0;
	for (size_t j = 0; j < nacc; ++j) {
		Planar& o = j < keep.size () ? out[j] : *total;
		for (int c = 0; c < C; ++c) {
			for (long i = 0; i < N; ++i) {
				double const ws = wsum[off + i];
				o[c][i] = (float)(acc[j][c][off + i] / (ws > 0 ? ws : 1.0));
			}
			acc[j][c].clear ();
			acc[j][c].shrink_to_fit ();
		}
	}
	return true;
}

bool
Restorer::run (std::string const& id, Device device, Planar& audio, double rate, double mix,
               std::function<bool (double)> progress, std::string& report, std::string& error)
{
	auto const t0 = std::chrono::steady_clock::now ();
	RestoreModelInfo m;
	if (!RestoreModels::installed (id, &m, &error)) {
		error = id + ": " + error;
		return false;
	}
	if (audio.empty () || audio[0].empty ()) {
		return true;
	}
	if (!Runtime::instance ().loaded () && !Runtime::instance ().load ()) {
		error = Runtime::instance ().info ().error;
		return false;
	}
	size_t const nch = audio.size ();
	long const   N   = (long)audio[0].size ();
	long const   Nm  = (long)llround ((double)N * m.rate / rate);

	/* the model's channels: mono models see each channel on its own,
	 * stereo models a mono input twice */
	std::vector<Planar> jobs;
	if (m.channels == 1) {
		for (size_t c = 0; c < nch; ++c) {
			jobs.push_back (Planar (1, audio[c]));
		}
	} else if (nch == 1) {
		jobs.push_back (Planar (2, audio[0]));
	} else {
		for (size_t c = 0; c + 1 < nch; c += 2) {
			jobs.push_back (Planar{ audio[c], audio[c + 1] });
		}
		if (nch % 2) {
			jobs.push_back (Planar (2, audio[nch - 1]));
		}
	}

	std::string device_used;
	Planar      result (nch);
	for (size_t j = 0; j < jobs.size (); ++j) {
		Planar in (jobs[j].size ()), out;
		for (size_t c = 0; c < jobs[j].size (); ++c) {
			if (!resample_channel (jobs[j][c], rate, in[c], m.rate, Nm, error)) {
				return false;
			}
		}
		auto sub = [&] (double f) { return progress ? progress (((double)j + f) / (double)jobs.size ()) : true; };
		if (!process (m, device, in, out, sub, error)) {
			return false;
		}
		Planar back (out.size ());
		for (size_t c = 0; c < out.size (); ++c) {
			if (!resample_channel (out[c], m.rate, back[c], rate, N, error)) {
				return false;
			}
		}
		/* place the results */
		if (m.channels == 1) {
			result[j] = back[0];
		} else if (nch == 1) {
			result[0].assign ((size_t)N, 0.f);
			for (long i = 0; i < N; ++i) result[0][i] = 0.5f * (back[0][i] + back[1][i]);
		} else if (2 * j + 1 < nch) {
			result[2 * j]     = back[0];
			result[2 * j + 1] = back[1];
		} else {
			result[2 * j].assign ((size_t)N, 0.f);
			for (long i = 0; i < N; ++i) result[2 * j][i] = 0.5f * (back[0][i] + back[1][i]);
		}
	}
	{
		std::string e;
		std::shared_ptr<Session> s = get_session (m, device, e);
		device_used = s ? s->device () : std::string ("?");
	}

	double const g = std::max (0.0, std::min (1.0, mix));
	for (size_t c = 0; c < nch; ++c) {
		for (long i = 0; i < N; ++i) {
			audio[c][i] = audio[c][i] + (float)g * (result[c][i] - audio[c][i]);
		}
	}

	double const secs = std::chrono::duration<double> (std::chrono::steady_clock::now () - t0).count ();
	char buf[64];
	snprintf (buf, sizeof (buf), "%.1f s", secs);
	report = "AI " + (m.title.empty () ? id : m.title) + ": " + buf + " on " + device_used;
	if (g < 0.999) {
		snprintf (buf, sizeof (buf), ", mix %d %%", (int)lround (g * 100));
		report += buf;
	}
	if (m.random_weights) {
		report += " (TEST EXPORT, random weights)";
	}
	return true;
}

/* ****************************************************************************/
/* models run by PyTorch in Artesa's Python environment (share/artesa_ai/run_hf_separator.py) */

bool
Restorer::run_python (RestoreModelInfo const& m, Planar const& in, std::vector<size_t> const& keep,
                      std::vector<Planar>& out, Planar* total, std::function<bool (double)> progress, std::string& error)
{
	int const    C = m.channels;
	long const   N = in.empty () ? 0 : (long)in[0].size ();
	size_t const S = m.stems.size ();
	out.assign (keep.size (), Planar (C, std::vector<float> ((size_t)N, 0.f)));
	if (total) {
		total->assign (C, std::vector<float> ((size_t)N, 0.f));
	}
	if (N == 0) {
		return true;
	}

	/* the signal to a file, planar float32 */
	std::string tmpl = Glib::build_filename (Glib::get_tmp_dir (), "artesa-ai-XXXXXX");
	std::vector<char> dir (tmpl.begin (), tmpl.end ());
	dir.push_back ('\0');
	if (!mkdtemp (dir.data ())) {
		error = "cannot create a temporary folder";
		return false;
	}
	std::string const tmp      = dir.data ();
	std::string const in_path  = Glib::build_filename (tmp, "in.f32");
	std::string const out_path = Glib::build_filename (tmp, "out.f32");
	struct Cleanup {
		std::string a, b, d;
		~Cleanup () { ::unlink (a.c_str ()); ::unlink (b.c_str ()); ::rmdir (d.c_str ()); }
	} cleanup{ in_path, out_path, tmp };
	{
		FILE* f = fopen (in_path.c_str (), "wb");
		bool  ok = f != 0;
		for (int c = 0; ok && c < C; ++c) {
			ok = fwrite (in[c].data (), sizeof (float), (size_t)N, f) == (size_t)N;
		}
		if (f && fclose (f) != 0) {
			ok = false;
		}
		if (!ok) {
			error = "cannot write " + in_path;
			return false;
		}
	}

	std::vector<std::string> argv = {
		m.python, "-u", Glib::build_filename (m.onnx_path, m.runner),
		"--model-dir", m.onnx_path, "--input", in_path, "--output", out_path,
		"--channels", std::to_string (C), "--frames", std::to_string (N),
		"--segment", std::to_string (m.segment), "--step", std::to_string (m.step)
	};
	GPid pid    = 0;
	int  out_fd = -1;
	try {
		Glib::spawn_async_with_pipes (m.onnx_path, argv, Glib::SPAWN_DO_NOT_REAP_CHILD,
		                              [] () {
			                              setpgid (0, 0);
			                              dup2 (STDOUT_FILENO, STDERR_FILENO);
		                              },
		                              &pid, 0, &out_fd, 0);
	} catch (Glib::Error const& e) {
		error = e.what ();
		return false;
	}
	FILE*                   f = fdopen (out_fd, "r");
	std::deque<std::string> tail;
	char                    line[4096];
	bool                    cancelled = false;
	while (f && fgets (line, sizeof (line), f)) {
		std::string l (line);
		while (!l.empty () && (l.back () == '\n' || l.back () == '\r')) {
			l.pop_back ();
		}
		if (l.compare (0, 9, "PROGRESS ") == 0) {
			if (progress && !progress (atof (l.c_str () + 9)) && !cancelled) {
				cancelled = true;
				kill (-pid, SIGTERM);
			}
		} else if (!l.empty ()) {
			tail.push_back (l);
			if (tail.size () > 8) {
				tail.pop_front ();
			}
		}
	}
	if (f) {
		fclose (f);
	}
	int status = 0;
	waitpid (pid, &status, 0);
	Glib::spawn_close_pid (pid);
	if (cancelled) {
		error = "cancelled";
		return false;
	}
	if (!WIFEXITED (status) || WEXITSTATUS (status) != 0) {
		error = m.id + " (Python) failed:";
		for (auto const& t : tail) {
			error += "\n" + t;
		}
		return false;
	}

	/* stems x channels x frames */
	FILE* r = fopen (out_path.c_str (), "rb");
	if (!r) {
		error = "the model wrote no output";
		return false;
	}
	std::vector<float> buf ((size_t)N);
	bool               ok = true;
	for (size_t k = 0; ok && k < S; ++k) {
		for (int c = 0; ok && c < C; ++c) {
			if (fread (buf.data (), sizeof (float), (size_t)N, r) != (size_t)N) {
				ok = false;
				break;
			}
			for (size_t i = 0; i < keep.size (); ++i) {
				if (keep[i] == k) {
					out[i][c] = buf;
				}
			}
			if (total) {
				float* t = (*total)[c].data ();
				for (long j = 0; j < N; ++j) {
					t[j] += buf[j];
				}
			}
		}
	}
	fclose (r);
	if (!ok) {
		error = "the model's output is short";
		return false;
	}
	return true;
}

/* ****************************************************************************/
/* stem separation */

bool
Restorer::separate (std::string const& id, Device device, Planar const& input, double rate,
                    std::vector<std::string> const& wanted_in, std::function<bool (double)> progress,
                    std::map<std::string, Planar>& stems, std::string& device_used, std::string& error)
{
	RestoreModelInfo m;
	if (!RestoreModels::installed (id, &m, &error)) {
		error = id + ": " + error;
		return false;
	}
	if (input.empty () || input[0].empty ()) {
		error = "no audio";
		return false;
	}
	if (m.kind != "python" && !Runtime::instance ().loaded () && !Runtime::instance ().load ()) {
		error = Runtime::instance ().info ().error;
		return false;
	}

	/* which network outputs, and the residual */
	std::vector<std::string> wanted = wanted_in;
	if (wanted.empty ()) {
		wanted = m.stems;
		if (!m.residual.empty ()) {
			wanted.push_back (m.residual);
		}
	}
	std::vector<size_t> keep;
	bool                residual = false;
	for (auto const& w : wanted) {
		auto const i = std::find (m.stems.begin (), m.stems.end (), w);
		if (i != m.stems.end ()) {
			keep.push_back ((size_t)(i - m.stems.begin ()));
		} else if (!m.residual.empty () && w == m.residual) {
			residual = true;
		} else {
			error = "the model has no stem '" + w + "'";
			return false;
		}
	}

	/* stereo (or mono) at the model's rate */
	long const N  = (long)input[0].size ();
	long const Nm = (long)llround ((double)N * m.rate / rate);
	Planar     src (m.channels);
	for (int c = 0; c < m.channels; ++c) {
		std::vector<float> ch = input[std::min<size_t> ((size_t)c, input.size () - 1)];
		if (m.channels == 1 && input.size () > 1) {
			for (long i = 0; i < N; ++i) {
				ch[i] = 0.5f * (input[0][i] + input[1][i]);
			}
		}
		if (!resample_channel (ch, rate, src[c], m.rate, Nm, error)) {
			return false;
		}
	}

	std::vector<Planar> outs;
	Planar              sum;
	if (!process_stems (m, device, src, keep, outs, residual ? &sum : 0, progress, error)) {
		return false;
	}
	if (residual) {
		for (int c = 0; c < m.channels; ++c) {
			for (long i = 0; i < Nm; ++i) {
				sum[c][i] = src[c][i] - sum[c][i];
			}
		}
	}
	src.clear ();

	/* back to the input's rate, stereo */
	auto place = [&] (std::string const& name, Planar& o) -> bool {
		Planar p (2);
		for (int c = 0; c < 2; ++c) {
			if (!resample_channel (o[std::min (c, m.channels - 1)], m.rate, p[c], rate, N, error)) {
				return false;
			}
		}
		o.clear ();
		stems[name] = std::move (p);
		return true;
	};
	for (size_t i = 0; i < keep.size (); ++i) {
		if (!place (m.stems[keep[i]], outs[i])) {
			return false;
		}
	}
	if (residual && !place (m.residual, sum)) {
		return false;
	}

	if (m.kind == "python") {
		device_used = "CPU (PyTorch)";
	} else {
		std::string              e;
		std::shared_ptr<Session> s = get_session (m, device, e);
		device_used = s ? s->device () : std::string ("?");
	}
	if (m.random_weights) {
		device_used += " - TEST EXPORT, random weights";
	}
	return true;
}
