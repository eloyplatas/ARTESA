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
#include <vector>

#include "pbd/signals.h"

#include "temporal/beats.h"

#include "ardour/libardour_visibility.h"
#include "ardour/types.h"

namespace ARDOUR {

class Session;

/** Artesa: Ableton Link. Tempo, beat and (optionally) start and stop shared
 * with other programs and devices of the local network.
 *
 * - Start: when there are peers, the transport waits (as a pre-roll) until
 *   the shared phase is that of the playhead in its bar.
 * - While rolling, the difference between the audio clock and the shared one
 *   is made up with a tiny varispeed.
 * - Tempo, sessions with a single tempo: it is changed from either side. While
 *   rolling, changes are added to the tempo map from the next beat on, so
 *   that what has been played does not move; when the transport stops, they
 *   become a single tempo again, unless something was recorded.
 * - Tempo, sessions with tempo changes of their own: Artesa leads.
 *
 * Inactive with external sync, while exporting and in reverse or varispeed.
 *
 * Except cycle() and start_delay(), call everything from the GUI thread. */
class LIBARDOUR_API ArtesaLink
{
public:
	static ArtesaLink& instance ();

	enum Align { AlignBeat = 0, AlignBar = 1, Align2Bars = 2, Align4Bars = 4 };

	/** the options are those saved with the session (0: none; leave the network) */
	void     set_session (Session*);
	Session* session () const { return _session; }

	bool enabled () const { return _enabled.load (); }
	void set_enabled (bool);
	bool start_stop_sync () const { return _start_stop; }
	void set_start_stop_sync (bool);
	Align align () const { return (Align)_align.load (); }
	void  set_align (Align);

	struct Status {
		int    peers    = 0;
		double tempo    = 0;     ///< shared
		bool   playing  = false; ///< shared, with start/stop sync
		bool   paused   = false; ///< not in use: external sync
		bool   leading  = false; ///< the session has its own tempo changes
		bool   waiting  = false; ///< the transport is waiting for the others
		bool   locked   = false; ///< rolling, in time with the shared beat
		double error_ms = 0;     ///< > 0: the session is late
	};
	Status status () const;

	/** Change the shared tempo; the session follows. False if Link is not in
	 * use, or if the session has tempo changes of its own. */
	bool set_tempo (double quarters_per_minute);

	/** To be called some 50 times per second. */
	void poll ();

	PBD::Signal<void ()> Changed; ///< options

	/** realtime: at the start of each process cycle.
	 * @return speed, 1.0 or very close to it */
	double cycle (Session&, pframes_t nframes);

	/** realtime: the transport is about to roll from `pos`, `min_delay` samples
	 * after the start of the cycle. @return the delay to use instead */
	samplecnt_t start_delay (Session&, samplepos_t pos, samplecnt_t min_delay);

private:
	ArtesaLink ();
	~ArtesaLink ();

	struct Impl;
	std::unique_ptr<Impl> _impl; ///< created the first time it is needed, and kept

	bool in_use () const;
	void save ();
	void follow (double tempo, bool rolling);
	void follow_rolling (double tempo);
	bool collapse (double tempo);

	Session*          _session;
	std::atomic<bool> _enabled;
	std::atomic<bool> _start_stop;
	std::atomic<int>  _align;

	double _tempo;                        ///< that both sides last agreed on
	std::vector<Temporal::Beats> _points; ///< tempo changes added while rolling
	std::atomic<bool> _recorded;          ///< since the transport started
	std::atomic<bool> _leading;

	bool    _was_rolling;
	int     _not_rolling;                 ///< polls
	bool    _playing;                     ///< last known shared state
	int64_t _settle_until;                ///< do not obey start/stop before
	int64_t _last_change;
	int64_t _last_realign;
};

} // namespace ARDOUR
