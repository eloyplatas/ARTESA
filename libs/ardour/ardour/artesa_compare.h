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
#include <vector>

#include "ardour/libardour_visibility.h"
#include "ardour/types.h"

namespace ARDOUR {

class BufferSet;

/** Artesa: hear what a plugin does.
 *
 * Delta: only the difference between its output and its input. Matched: the
 * input instead of the output, at the loudness of the output, so that louder
 * does not pass for better. The input is delayed by the plugin's latency.
 * Meant for listening: PluginInsert never applies it to exports or bounces. */
class LIBARDOUR_API ArtesaCompare
{
public:
	enum Mode { Normal, Delta, Matched, Dry };

	ArtesaCompare (uint32_t channels, samplecnt_t max_latency, double rate);

	/** Not while processing. */
	void configure (uint32_t channels, samplecnt_t max_latency);

	/* GUI */
	void  set_mode (Mode m) { _mode = m; }
	Mode  mode () const { return _mode; }
	void  arm (bool yn) { _armed += yn ? 1 : -1; } ///< measure, so that Matched is ready; counted
	void  changed () { _changed = true; }          ///< a parameter has: trust what comes more than what was
	float gain_db () const { return _gain_db; }    ///< of the input to match the output
	bool  ready () const { return _ready; }        ///< there was enough signal to measure

	/* for whole tracks (ArtesaFXBypass): remember the last gain, use it at once,
	 * and begin with silence instead of the plugins' output */
	void set_keep () { _keep = true; }
	bool known (float& db) const { db = _known_db; return _known; }
	void set_known (float db) { _known_db = db; _known = true; }

	/* process thread */
	bool wanted ();                                ///< false: nothing to do in this cycle
	void input (BufferSet&, int const* source, pframes_t); ///< source: per output, which buffer is its input (-1: none)
	/** hold: go by the gain that is known, do not measure; cut: no fade */
	void output (BufferSet&, samplecnt_t latency, pframes_t, bool hold = false, bool cut = false);
	void idle () { _running = false; }

private:
	struct KFilter {
		double z[4] = { 0, 0, 0, 0 };
	};
	double weigh (KFilter&, double) const;

	double               _rate;
	double               _c[2][5];
	uint32_t             _channels;
	std::vector<std::vector<float> > _ring;
	uint64_t             _mask;
	uint64_t             _w;
	uint64_t             _filled;
	bool                 _running;
	std::vector<KFilter> _fw, _fd;
	double               _sum_wet, _sum_dry, _measured;
	float                _a, _b;

	std::atomic<Mode>  _mode;
	std::atomic<int>   _armed;
	std::atomic<float> _gain_db;
	std::atomic<bool>  _ready;
	std::atomic<bool>  _changed;
	std::atomic<float> _known_db;
	std::atomic<bool>  _known;
	bool               _keep;
};

} // namespace ARDOUR
