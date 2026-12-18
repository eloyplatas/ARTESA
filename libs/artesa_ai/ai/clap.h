/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#pragma once

#include <cstdint>
#include <functional>
#include <mutex>
#include <string>
#include <vector>

#include "ai/runtime.h"
#include "ai/stem_separator.h"
#include "ai/visibility.h"

namespace ArtesaAI {

/** LAION's CLAP prepared on this machine by share/artesa_ai/export_clap.py:
 * <models dir>/clap-music.json, the audio and text graphs, the tokenizer. */
struct LIBARTESA_AI_API ClapModelInfo {
	ClapModelInfo ();
	std::string id, title, license, audio_path, text_path, vocab_path, merges_path;
	int         rate;       ///< 48000
	long        window;     ///< samples per audio window (10 s)
	int         dim;        ///< embedding size
	int         max_tokens; ///< text length limit, with <s> and </s>
	bool        random_weights;
};

/** Audio and text in one embedding space (unit vectors: the dot product is
 * the cosine similarity). Blocking calls: use a worker thread. */
class LIBARTESA_AI_API Clap
{
public:
	static bool installed (ClapModelInfo* info = 0, std::string* error = 0);

	/** Any rate and channels (mixed to mono). Up to 10 s: one window, repeated
	 * to fill it (CLAP's "repeatpad"). Longer: the mean of up to three
	 * windows spread over the audio. */
	static bool embed_audio (Device, Planar const& audio, double rate, std::vector<float>& embedding,
	                         std::string& device_used, std::string& error);

	static bool embed_text (Device, std::string const& text, std::vector<float>& embedding, std::string& error);

	/** One window exactly as the audio graph takes it (tests). */
	static std::vector<float> window (std::vector<float> const& mono48k, long window);

	static void release_sessions ();
};

/** The sample library: the embeddings of the audio files in some folders,
 * kept in a cache file and updated incrementally (new or changed files only). */
class LIBARTESA_AI_API SampleIndex
{
public:
	struct Entry {
		std::string        path;
		int64_t            mtime;
		int64_t            size;
		double             seconds;
		std::vector<float> embedding;
	};

	struct Hit {
		std::string path;
		double      score;   ///< cosine similarity, -1..1
		double      seconds;
	};

	static SampleIndex& instance ();

	/** ~/.local/share/artesa/sample-index-<model>.bin */
	static std::string cache_path (std::string const& model_id);

	/** Audio files this index reads (by extension). */
	static bool is_audio_file (std::string const& path);

	/** Read part of an audio file (libsndfile): `from` and `seconds` in
	 * seconds (seconds <= 0: to the end). */
	static bool read_audio (std::string const& path, double from, double seconds, Planar& out, double& rate,
	                        double& duration, std::string& error);

	/** Load the cache for the installed model (no-op if loaded). */
	bool load (std::string& error);

	/** Scan `folders` (recursively), embed new or changed files, forget the
	 * ones that are gone or outside the folders, save. progress (fraction,
	 * file); return false to stop (what was done is kept). */
	bool update (std::vector<std::string> const& folders, Device device,
	             std::function<bool (double, std::string const&)> progress,
	             size_t& added, size_t& removed, size_t& failed, std::string& error);

	/** The best `max` matches; `within`: only files under this folder ("" all). */
	std::vector<Hit> search (std::vector<float> const& query, size_t max, std::string const& within = "") const;

	size_t size () const;
	std::vector<std::string> folders () const; ///< folders indexed by the last update
	std::string model () const;

	/** The stored embedding of a file, if indexed. */
	bool embedding_of (std::string const& path, std::vector<float>& out) const;

private:
	SampleIndex () : _loaded (false) {}
	bool save (std::string& error) const;

	mutable std::mutex       _lock;
	std::vector<Entry>       _entries;
	std::vector<std::string> _folders;
	std::string              _model;
	int                      _dim;
	bool                     _loaded;
};

} // namespace ArtesaAI
