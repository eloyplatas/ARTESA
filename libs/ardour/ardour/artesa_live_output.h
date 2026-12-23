/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#pragma once

#include <atomic>
#include <cstdint>
#include <memory>
#include <string>

#include "ardour/libardour_visibility.h"
#include "ardour/types.h"

namespace ARDOUR {

class Route;
class Session;

/** Artesa: save what the master bus delivers to a file, in real time and for
 * as long as wanted, whatever the transport does (after REAPER's "Save live
 * output to disk").
 *
 * The process thread hands the audio to a writer thread. It is the mix that
 * is saved, not a reference being heard in its place. Except run(), call
 * everything from the GUI thread. */
class LIBARDOUR_API ArtesaLiveOutput
{
public:
	static ArtesaLiveOutput& instance ();

	enum Format { WAV, W64, AIFF, CAF, FLAC, Vorbis, Opus, MP3 };
	enum Marks { NoMarks, MarkersRegions, MarkersRegionsHash, Markers, MarkersHash, Regions, RegionsHash };

	struct Config {
		std::string path;                  ///< without extension; may contain $wildcards
		Format      format   = WAV;
		int         bits     = 24;         ///< 16, 24, 32 (float); FLAC: 16 or 24
		int         kbps     = 320;        ///< MP3; Vorbis and Opus: about
		int         rate     = 0;          ///< 0: the session's
		int         channels = 2;          ///< 1, 2 or 0 (all that the master has)
		bool        only_rolling = false;  ///< save only while playing or recording
		bool        stop_on_stop = false;  ///< finish the first time the transport stops
		bool        gate     = false;      ///< do not save when below...
		double      gate_db  = -60;
		int         gate_ms  = 1000;       ///< ...for longer than this
		Marks       marks    = NoMarks;    ///< markers and regions as cues; WAV only
	};

	static char const* extension (Format);
	static bool        available (Format);
	static std::string expand (Session&, std::string const&); ///< $project, $date...

	bool start (Session&, Config const&, std::string& error);
	void stop (); ///< finish the file

	bool        active () const { return (bool)_owner; }
	Session*    session () const;   ///< whose output is being saved
	bool        finished () const;  ///< the transport stopped or the disk failed: call stop()
	bool        paused () const;    ///< nothing is being saved right now, because of the options
	double      seconds () const;   ///< saved
	uint64_t    dropped () const;   ///< samples lost because the disk was too slow
	std::string path () const;      ///< of the current or last file
	std::string error () const { return _error; }
	double      last_seconds () const { return _last_seconds; }

	/** realtime: called by the master bus once it has delivered its output */
	void run (Route&, samplepos_t start, pframes_t nframes);

private:
	ArtesaLiveOutput ();
	~ArtesaLiveOutput ();

	struct Job;
	std::unique_ptr<Job> _owner;
	std::atomic<Job*>    _job;
	std::string          _path;
	std::string          _error;
	double               _last_seconds;
};

} // namespace ARDOUR
