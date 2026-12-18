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
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <mutex>
#include <set>

#include <sndfile.h>

#include "ai/audio_util.h"
#include "ai/bpe_tokenizer.h"
#include "ai/clap.h"
#include "ai/models.h"
#include "ai/runtime.h"

using namespace ArtesaAI;
namespace fs = std::filesystem;

ClapModelInfo::ClapModelInfo ()
	: rate (48000)
	, window (480000)
	, dim (512)
	, max_tokens (77)
	, random_weights (false)
{
}

namespace {

std::string const model_id = "clap-music";

bool
read_info (ClapModelInfo& m, std::string& error)
{
	std::string const dir  = Models::dir ();
	std::string const json = (fs::path (dir) / (model_id + ".json")).string ();
	std::map<std::string, std::string> v;
	if (!read_flat_json (json, v, error)) {
		return false;
	}
	auto txt = [&] (char const* k) { auto i = v.find (k); return i == v.end () ? std::string () : i->second; };
	auto num = [&] (char const* k, double d) { auto i = v.find (k); return i == v.end () ? d : atof (i->second.c_str ()); };
	if (txt ("kind") != "clap") {
		error = json + " is not a CLAP model";
		return false;
	}
	m.id             = txt ("id");
	m.title          = txt ("title");
	m.license        = txt ("license");
	m.audio_path     = (fs::path (dir) / txt ("audio_file")).string ();
	m.text_path      = (fs::path (dir) / txt ("text_file")).string ();
	m.vocab_path     = (fs::path (dir) / txt ("vocab")).string ();
	m.merges_path    = (fs::path (dir) / txt ("merges")).string ();
	m.rate           = (int)num ("sample_rate", 48000);
	m.window         = (long)num ("window", 480000);
	m.dim            = (int)num ("dim", 512);
	m.max_tokens     = (int)num ("max_tokens", 77);
	m.random_weights = txt ("random_weights") == "true";
	std::error_code ec;
	for (std::string const& p : { m.audio_path, m.text_path, m.vocab_path, m.merges_path }) {
		if (!fs::is_regular_file (p, ec)) {
			error = "missing " + p;
			return false;
		}
	}
	if (m.window < 1024 || m.dim < 1) {
		error = json + ": incomplete model description";
		return false;
	}
	return true;
}

std::mutex                                       session_lock;
std::map<std::string, std::shared_ptr<Session> > sessions; /* path|device */
std::shared_ptr<BPETokenizer>                    tokenizer;
std::string                                      tokenizer_from;

std::shared_ptr<Session>
session_for (std::string const& path, Device device, std::string& error)
{
	std::string const key = path + "|" + device_name (device);
	{
		std::lock_guard<std::mutex> lm (session_lock);
		auto                        i = sessions.find (key);
		if (i != sessions.end ()) {
			return i->second;
		}
	}
	std::shared_ptr<Session> s = Runtime::instance ().open (path, device, error);
	if (s) {
		std::lock_guard<std::mutex> lm (session_lock);
		sessions[key] = s;
	}
	return s;
}

void
normalize (std::vector<float>& v)
{
	double n = 0;
	for (float x : v) {
		n += (double)x * x;
	}
	n = std::sqrt (n);
	if (n > 0) {
		for (auto& x : v) {
			x = (float)(x / n);
		}
	}
}

} // namespace

bool
Clap::installed (ClapModelInfo* info, std::string* error)
{
	ClapModelInfo m;
	std::string   e;
	bool const    ok = read_info (m, e);
	if (info) {
		*info = m;
	}
	if (error) {
		*error = e;
	}
	return ok;
}

void
Clap::release_sessions ()
{
	std::lock_guard<std::mutex> lm (session_lock);
	sessions.clear ();
	tokenizer.reset ();
	tokenizer_from.clear ();
}

std::vector<float>
Clap::window (std::vector<float> const& x, long window)
{
	/* ClapFeatureExtractor's "repeatpad": tile int (max / len) times, zero-pad */
	std::vector<float> w;
	if (x.empty ()) {
		w.assign ((size_t)window, 0.f);
		return w;
	}
	if ((long)x.size () >= window) {
		w.assign (x.begin (), x.begin () + window);
		return w;
	}
	long const rep = window / (long)x.size ();
	w.reserve ((size_t)window);
	for (long r = 0; r < rep; ++r) {
		w.insert (w.end (), x.begin (), x.end ());
	}
	w.resize ((size_t)window, 0.f);
	return w;
}

bool
Clap::embed_audio (Device device, Planar const& audio, double rate, std::vector<float>& emb, std::string& device_used,
                   std::string& error)
{
	ClapModelInfo m;
	if (!read_info (m, error)) {
		return false;
	}
	if (audio.empty () || audio[0].empty ()) {
		error = "no audio";
		return false;
	}
	size_t const       N = audio[0].size ();
	std::vector<float> mono (N, 0.f);
	for (auto const& ch : audio) {
		for (size_t i = 0; i < N && i < ch.size (); ++i) {
			mono[i] += ch[i] / (float)audio.size ();
		}
	}
	std::vector<float> x;
	if (!resample (mono, rate, x, m.rate, resampled_length ((long)N, rate, m.rate), error)) {
		return false;
	}
	std::shared_ptr<Session> s = session_for (m.audio_path, device, error);
	if (!s) {
		return false;
	}
	device_used = s->device ();

	/* window starts */
	std::vector<long> starts;
	long const        L = (long)x.size ();
	if (L <= m.window) {
		starts.push_back (0);
	} else {
		int const n = (int)std::min<long> (3, (L + m.window - 1) / m.window);
		for (int k = 0; k < n; ++k) {
			starts.push_back (n > 1 ? (long)((double)k * (double)(L - m.window) / (double)(n - 1)) : 0);
		}
	}
	emb.assign ((size_t)m.dim, 0.f);
	for (long a : starts) {
		std::vector<float> seg (x.begin () + a, x.begin () + std::min (L, a + m.window));
		std::vector<float> w = window (seg, m.window);
		std::vector<float>   o;
		std::vector<int64_t> shape;
		if (!s->run ("audio", { 1, (int64_t)w.size () }, w.data (), "embedding", o, shape, error)) {
			return false;
		}
		if (o.size () != (size_t)m.dim) {
			error = "unexpected embedding size from the audio model";
			return false;
		}
		for (int i = 0; i < m.dim; ++i) {
			emb[i] += o[i];
		}
	}
	normalize (emb);
	return true;
}

bool
Clap::embed_text (Device device, std::string const& text, std::vector<float>& emb, std::string& error)
{
	ClapModelInfo m;
	if (!read_info (m, error)) {
		return false;
	}
	std::shared_ptr<BPETokenizer> tok;
	{
		std::lock_guard<std::mutex> lm (session_lock);
		if (!tokenizer || tokenizer_from != m.vocab_path) {
			std::shared_ptr<BPETokenizer> t (new BPETokenizer);
			if (!t->load (m.vocab_path, m.merges_path, error)) {
				return false;
			}
			tokenizer      = t;
			tokenizer_from = m.vocab_path;
		}
		tok = tokenizer;
	}
	std::vector<int64_t> ids = tok->encode (text, (size_t)m.max_tokens);
	std::vector<int64_t> mask (ids.size (), 1);

	std::shared_ptr<Session> s = session_for (m.text_path, device, error);
	if (!s) {
		return false;
	}
	std::vector<TensorOut> out;
	if (!s->run ({ Tensor ("input_ids", { 1, (int64_t)ids.size () }, ids.data ()),
	               Tensor ("attention_mask", { 1, (int64_t)mask.size () }, mask.data ()) },
	             { "embedding" }, out, error)) {
		return false;
	}
	emb = out[0].data;
	if (emb.size () != (size_t)m.dim) {
		error = "unexpected embedding size from the text model";
		return false;
	}
	normalize (emb);
	return true;
}

/* ****************************************************************************/

SampleIndex&
SampleIndex::instance ()
{
	static SampleIndex i;
	return i;
}

std::string
SampleIndex::cache_path (std::string const& model)
{
	return (fs::path (Runtime::install_dir ()) / ("sample-index-" + model + ".bin")).string ();
}

bool
SampleIndex::is_audio_file (std::string const& path)
{
	static std::set<std::string> const ext = { ".wav", ".wave", ".aif", ".aiff", ".aifc", ".flac", ".ogg", ".oga",
	                                           ".opus", ".mp3", ".w64", ".rf64", ".caf", ".bwf" };
	std::string e = fs::path (path).extension ().string ();
	std::transform (e.begin (), e.end (), e.begin (), ::tolower);
	return ext.count (e) > 0;
}

bool
SampleIndex::read_audio (std::string const& path, double from, double seconds, Planar& out, double& rate, double& duration,
                         std::string& error)
{
	SF_INFO info;
	memset (&info, 0, sizeof (info));
	SNDFILE* f = sf_open (path.c_str (), SFM_READ, &info);
	if (!f) {
		error = sf_strerror (0);
		return false;
	}
	rate     = info.samplerate;
	duration = info.samplerate > 0 ? (double)info.frames / info.samplerate : 0;
	if (info.channels < 1 || info.samplerate < 1 || info.frames < 1) {
		sf_close (f);
		error = "empty or unreadable audio";
		return false;
	}
	sf_count_t a = std::max<sf_count_t> (0, (sf_count_t)(from * rate));
	sf_count_t n = seconds > 0 ? (sf_count_t)(seconds * rate) : info.frames;
	a            = std::min (a, info.frames);
	n            = std::min (n, info.frames - a);
	if (a > 0 && sf_seek (f, a, SEEK_SET) < 0) {
		sf_close (f);
		error = "cannot seek";
		return false;
	}
	std::vector<float> inter ((size_t)(n * info.channels));
	sf_count_t const   got = sf_readf_float (f, inter.data (), n);
	sf_close (f);
	out.assign ((size_t)info.channels, std::vector<float> ((size_t)std::max<sf_count_t> (0, got)));
	for (sf_count_t i = 0; i < got; ++i) {
		for (int c = 0; c < info.channels; ++c) {
			out[c][i] = inter[(size_t)(i * info.channels + c)];
		}
	}
	if (got <= 0) {
		error = "no samples read";
		return false;
	}
	return true;
}

static uint32_t const index_magic   = 0x41525349; /* "ARSI" */
static uint32_t const index_version = 1;

bool
SampleIndex::load (std::string& error)
{
	ClapModelInfo m;
	if (!Clap::installed (&m, &error)) {
		return false;
	}
	std::lock_guard<std::mutex> lm (_lock);
	if (_loaded && _model == m.id) {
		return true;
	}
	_entries.clear ();
	_folders.clear ();
	_model  = m.id;
	_dim    = m.dim;
	_loaded = true;

	std::ifstream f (cache_path (m.id), std::ios::binary);
	if (!f) {
		return true; /* nothing indexed yet */
	}
	auto rd = [&] (void* p, size_t n) { f.read ((char*)p, (std::streamsize)n); return (size_t)f.gcount () == n; };
	auto rs = [&] (std::string& s) {
		uint32_t len = 0;
		if (!rd (&len, 4) || len > 65536) {
			return false;
		}
		s.resize (len);
		return len == 0 || rd (&s[0], len);
	};
	uint32_t magic = 0, version = 0, dim = 0, nf = 0;
	uint64_t count = 0;
	if (!rd (&magic, 4) || magic != index_magic || !rd (&version, 4) || version != index_version || !rd (&dim, 4) ||
	    (int)dim != m.dim || !rd (&nf, 4) || nf > 10000) {
		return true; /* another model or format: start again */
	}
	std::vector<std::string> folders (nf);
	for (auto& s : folders) {
		if (!rs (s)) {
			return true;
		}
	}
	if (!rd (&count, 8) || count > 10000000) {
		return true;
	}
	std::vector<Entry> entries ((size_t)count);
	for (auto& e : entries) {
		e.embedding.resize (dim);
		if (!rs (e.path) || !rd (&e.mtime, 8) || !rd (&e.size, 8) || !rd (&e.seconds, 8) || !rd (e.embedding.data (), dim * 4)) {
			return true;
		}
	}
	_folders.swap (folders);
	_entries.swap (entries);
	return true;
}

bool
SampleIndex::save (std::string& error) const
{
	std::string const path = cache_path (_model);
	std::error_code   ec;
	fs::create_directories (fs::path (path).parent_path (), ec);
	std::string const tmp = path + ".tmp";
	{
		std::ofstream f (tmp, std::ios::binary | std::ios::trunc);
		if (!f) {
			error = "cannot write " + tmp;
			return false;
		}
		auto wr = [&] (void const* p, size_t n) { f.write ((char const*)p, (std::streamsize)n); };
		auto ws = [&] (std::string const& s) { uint32_t l = (uint32_t)s.size (); wr (&l, 4); wr (s.data (), l); };
		uint32_t const dim = (uint32_t)_dim, nf = (uint32_t)_folders.size ();
		uint64_t const count = _entries.size ();
		wr (&index_magic, 4);
		wr (&index_version, 4);
		wr (&dim, 4);
		wr (&nf, 4);
		for (auto const& s : _folders) {
			ws (s);
		}
		wr (&count, 8);
		for (auto const& e : _entries) {
			ws (e.path);
			wr (&e.mtime, 8);
			wr (&e.size, 8);
			wr (&e.seconds, 8);
			wr (e.embedding.data (), dim * 4);
		}
		if (!f) {
			error = "cannot write " + tmp;
			return false;
		}
	}
	fs::rename (tmp, path, ec);
	if (ec) {
		error = "cannot replace " + path + ": " + ec.message ();
		return false;
	}
	return true;
}

bool
SampleIndex::update (std::vector<std::string> const& folders, Device device,
                     std::function<bool (double, std::string const&)> progress,
                     size_t& added, size_t& removed, size_t& failed, std::string& error)
{
	added = removed = failed = 0;
	if (!load (error)) {
		return false;
	}

	/* what is on disk now */
	struct File {
		std::string path;
		int64_t     mtime, size;
	};
	std::vector<File> files;
	std::vector<std::string> roots;
	for (std::string const& f : folders) {
		std::error_code ec;
		fs::path        p = fs::weakly_canonical (fs::path (f), ec);
		if (ec || !fs::is_directory (p, ec)) {
			continue;
		}
		roots.push_back (p.string ());
		for (fs::recursive_directory_iterator it (p, fs::directory_options::skip_permission_denied, ec), end; !ec && it != end;
		     it.increment (ec)) {
			if (!it->is_regular_file (ec) || !is_audio_file (it->path ().string ())) {
				continue;
			}
			auto const t = fs::last_write_time (it->path (), ec);
			int64_t    m = ec ? 0 : (int64_t)t.time_since_epoch ().count ();
			int64_t    s = (int64_t)it->file_size (ec);
			files.push_back (File{ it->path ().string (), m, ec ? 0 : s });
		}
	}

	std::map<std::string, Entry> kept;
	{
		std::lock_guard<std::mutex> lm (_lock);
		std::map<std::string, File const*> now;
		for (auto const& f : files) {
			now[f.path] = &f;
		}
		for (auto& e : _entries) {
			auto i = now.find (e.path);
			if (i == now.end ()) {
				++removed; /* gone, or outside the folders now */
			} else if (i->second->mtime == e.mtime && i->second->size == e.size) {
				kept[e.path] = e;
			}
			/* changed: embedded again below */
		}
	}
	std::vector<File const*> todo;
	for (auto const& f : files) {
		if (kept.find (f.path) == kept.end ()) {
			todo.push_back (&f);
		}
	}

	bool stopped = false;
	for (size_t k = 0; k < todo.size (); ++k) {
		File const& f = *todo[k];
		if (progress && !progress ((double)k / (double)std::max<size_t> (1, todo.size ()), f.path)) {
			stopped = true;
			break;
		}
		Planar      audio, part;
		double      rate = 0, dur = 0;
		std::string err;
		/* up to three 10 s windows, read where they are */
		if (!read_audio (f.path, 0, 10.0, audio, rate, dur, err)) {
			++failed;
			continue;
		}
		if (dur > 10.5) {
			double const mid = std::max (10.0, dur / 2 - 5);
			double const end = std::max (mid + 10.0, dur - 10.0);
			for (double at : { mid, end }) {
				if (at + 1.0 < dur && read_audio (f.path, at, 10.0, part, rate, dur, err)) {
					for (size_t c = 0; c < audio.size () && c < part.size (); ++c) {
						audio[c].insert (audio[c].end (), part[c].begin (), part[c].end ());
					}
				}
			}
		}
		Entry e;
		std::string dev;
		if (!Clap::embed_audio (device, audio, rate, e.embedding, dev, err)) {
			++failed;
			if (err.find ("model") != std::string::npos || err.find ("ONNX") != std::string::npos) {
				error = err; /* the model itself fails: no point going on */
				return false;
			}
			continue;
		}
		e.path    = f.path;
		e.mtime   = f.mtime;
		e.size    = f.size;
		e.seconds = dur;
		kept[f.path] = e;
		++added;
		/* save now and then: a long first scan is not lost */
		if (added % 200 == 0) {
			std::lock_guard<std::mutex> lm (_lock);
			_entries.clear ();
			for (auto const& i : kept) {
				_entries.push_back (i.second);
			}
			_folders = roots;
			std::string ignored;
			save (ignored);
		}
	}

	std::lock_guard<std::mutex> lm (_lock);
	_entries.clear ();
	for (auto const& i : kept) {
		_entries.push_back (i.second);
	}
	_folders = roots;
	if (progress && !stopped) {
		progress (1.0, "");
	}
	return save (error);
}

std::vector<SampleIndex::Hit>
SampleIndex::search (std::vector<float> const& q, size_t max, std::string const& within) const
{
	std::vector<Hit>            hits;
	std::lock_guard<std::mutex> lm (_lock);
	for (auto const& e : _entries) {
		if (!within.empty () && e.path.compare (0, within.size (), within) != 0) {
			continue;
		}
		if (e.embedding.size () != q.size ()) {
			continue;
		}
		double s = 0;
		for (size_t i = 0; i < q.size (); ++i) {
			s += (double)q[i] * e.embedding[i];
		}
		hits.push_back (Hit{ e.path, s, e.seconds });
	}
	size_t const n = std::min (max, hits.size ());
	std::partial_sort (hits.begin (), hits.begin () + n, hits.end (), [] (Hit const& a, Hit const& b) { return a.score > b.score; });
	hits.resize (n);
	return hits;
}

size_t
SampleIndex::size () const
{
	std::lock_guard<std::mutex> lm (_lock);
	return _entries.size ();
}

std::vector<std::string>
SampleIndex::folders () const
{
	std::lock_guard<std::mutex> lm (_lock);
	return _folders;
}

std::string
SampleIndex::model () const
{
	std::lock_guard<std::mutex> lm (_lock);
	return _model;
}

bool
SampleIndex::embedding_of (std::string const& path, std::vector<float>& out) const
{
	std::lock_guard<std::mutex> lm (_lock);
	for (auto const& e : _entries) {
		if (e.path == path) {
			out = e.embedding;
			return true;
		}
	}
	return false;
}
