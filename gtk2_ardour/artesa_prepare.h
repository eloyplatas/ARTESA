/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#pragma once

#include <string>

#include "artesa_job.h"

/** Preparing an AI model on this machine: share/artesa_ai/prepare.py (a
 * Python environment of Artesa's own, the original weights, their conversion). */
namespace ArtesaPrepare {

/** python3 and prepare.py; false with a message for the user if one is missing. */
bool find (std::string& python, std::string& script, std::string& error);

/** Run prepare.py for one model (blocking: on ArtesaJob's worker). Its
 * progress goes to `p` and its lines to the job's text; cancelling stops it
 * and everything it started. On failure, `err` holds its last lines. */
bool run (std::string const& python, std::string const& script, std::string const& id, std::string const& out_dir,
          ArtesaJob& job, ArtesaJob::Progress const& p, std::string& err);

} // namespace ArtesaPrepare
