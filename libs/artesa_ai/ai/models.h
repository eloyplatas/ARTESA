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
#include <string>
#include <vector>

#include "ai/visibility.h"

namespace ArtesaAI {

struct LIBARTESA_AI_API ModelFile {
	std::string name;     ///< file name on disk
	std::string url;      ///< where to download it from
	uint64_t    size;     ///< approximate size in bytes (for the UI)
	std::string stem;     ///< for specialist bags: the stem this network is trusted for
};

/** A model Artesa knows how to use. Not downloaded until the user asks. */
struct LIBARTESA_AI_API ModelInfo {
	enum Kind {
		StemsSingle,     ///< one network, all stems (htdemucs, htdemucs_6s)
		StemsSpecialist, ///< one network per stem (htdemucs_ft bag)
		StemsPrepared,   ///< converted on this machine by share/artesa_ai/prepare.py; run by Restorer
	};

	std::string              id;          ///< "htdemucs"
	std::string              title;       ///< for menus
	std::string              description;
	std::string              license;
	Kind                     kind;
	std::vector<std::string> sources;     ///< stems in the network's output order
	std::vector<ModelFile>   files;
	int                      sample_rate; ///< rate the network works at
	int64_t                  segment;     ///< samples per inference call (fixed in the exported graph)
	std::string              input;       ///< tensor names
	std::string              output;
	std::string              download;    ///< (prepared) approximate download, for the UI

	uint64_t total_size () const;
};

class LIBARTESA_AI_API Models
{
public:
	static std::vector<ModelInfo> const& catalog ();
	static ModelInfo const*              find (std::string const& id);

	/** Folder holding the model files. Default ~/.local/share/artesa/models */
	static std::string dir ();
	static void        set_dir (std::string const&); ///< "" = default

	static std::string path (ModelFile const&);
	static bool        installed (ModelInfo const&);
	static bool        remove (ModelInfo const&);

	/** Download the files that are missing. Blocking: call from a worker
	 * thread. @param progress fraction 0..1; return false to cancel. */
	static bool download (ModelInfo const&, std::function<bool (double)> progress, std::string& error);
};

} // namespace ArtesaAI
