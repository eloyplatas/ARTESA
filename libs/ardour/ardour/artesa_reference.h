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

#include "ardour/libardour_visibility.h"
#include "ardour/types.h"

namespace ARDOUR {

class LUFSMeter;
class Route;

/** Artesa: compare the mix with a reference track (A/B).
 *
 * The reference replaces what the master bus delivers, after all its
 * processing and its fader, so nothing of the mix touches it; a monitor
 * section still applies to both. The mix goes on being processed and
 * measured underneath. Never active while exporting.
 *
 * One reference is loaded at a time, in memory, at the session's rate.
 * Except run(), call everything from the GUI thread. */
class LIBARDOUR_API ArtesaReference
{
public:
	static ArtesaReference& instance ();

	/** audio of the reference: one or two channels at the engine's rate */
	typedef std::vector<std::vector<float> > Audio;

	void set_audio (std::shared_ptr<Audio>, samplecnt_t rate); ///< null: unload (and switch to the mix)
	bool loaded () const { return (bool)_audio; }

	void set_active (bool yn) { _active = yn && loaded (); }   ///< true: B, the reference is heard
	bool active () const { return _active; }

	void  set_gain (gain_t g) { _gain = g; }
	gain_t gain () const { return _gain; }

	/** follow: the reference plays from the playhead's position, with the
	 * transport. Otherwise it plays on its own, looping its range. */
	void set_follow (bool yn) { _follow = yn; }
	bool follow () const { return _follow; }

	void        set_range (samplepos_t start, samplepos_t end);
	samplepos_t range_start () const { return _start; }
	samplepos_t range_end () const { return _end; }

	void        seek (samplepos_t p) { _seek = p; }
	samplepos_t position () const { return _pos; }

	/** loudness of the mix (master output) since the last reset; measured
	 * while the transport rolls. -200 when there is nothing yet. */
	float mix_integrated () const;
	float mix_short_term () const;
	void  reset_mix ();
	void  set_rate (samplecnt_t); ///< prepare the meter

	/** realtime: called by the master bus once it has delivered its output */
	void run (Route&, samplepos_t start, pframes_t nframes);

private:
	ArtesaReference ();
	~ArtesaReference ();

	void retire (); ///< free what the process thread no longer uses

	struct RT {
		std::shared_ptr<Audio>     audio;
		std::shared_ptr<LUFSMeter> meter;
	};

	std::shared_ptr<Audio>     _audio;
	std::shared_ptr<LUFSMeter> _meter;
	samplecnt_t                _rate;

	std::atomic<RT*>                                   _rt;
	std::atomic<uint64_t>                              _cycle;
	std::vector<std::pair<uint64_t, std::unique_ptr<RT> > > _old;
	std::unique_ptr<RT>                                _current;
	void publish ();

	std::atomic<bool>        _active;
	std::atomic<bool>        _follow;
	std::atomic<gain_t>      _gain;
	std::atomic<samplepos_t> _start;
	std::atomic<samplepos_t> _end;
	std::atomic<samplepos_t> _seek;
	std::atomic<samplepos_t> _pos;

	/* process thread only */
	float _mix;  ///< 0: mix, 1: reference
	float _cur_gain;
};

} // namespace ARDOUR
