/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

#pragma once

#include <atomic>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "pbd/rcu.h"

#include "ardour/libardour_visibility.h"
#include "ardour/types.h"

namespace ARDOUR {

class ArtesaConsoleStrip;
class AudioPort;
class BufferSet;
class IO;
class Route;

/** Artesa: analog console summing, built into every track, bus and the master.
 *
 * Three models, after Airwindows' ConsoleMC, ConsoleR and ConsoleX3 (Chris
 * Johnson, MIT license), at their default settings. In all of them every
 * channel is distorted by a curve and the bus undoes it: a single channel comes
 * back (nearly) as it was, several ones interact.
 *
 * The ports always carry the clean signal, so that hardware outputs, JACK
 * clients, meters and exported stems are not affected. What a route sends is
 * encoded aside (post fader, pan and mute), and a bus sums and decodes that in
 * place of what arrived at its input ports.
 */
class LIBARDOUR_API ArtesaConsole
{
public:
	enum Model { Off = 0, MC, R, X3, NModels };

	ArtesaConsole ();

	static char const* id (Model);    ///< for the session file
	static char const* label (Model); ///< for the user
	static Model from_id (std::string const&);

	/** any thread. It is faded into, unless nothing was processed yet */
	void  set_model (Model m) { _wanted.store (m); }
	Model model () const { return _wanted.load (); }

	/** find out who feeds whom; not realtime */
	void rewire (RouteList const&, uint32_t block_size);

	/** realtime, before the routes are processed */
	void begin_cycle (samplecnt_t rate, pframes_t nframes);

	/** what is processed during this cycle. There are two slots because the
	 * models are crossfaded, the new one is run for a while before that. */
	struct Cycle {
		uint64_t id       = 0;
		double   rate     = 48000;
		Model    model[2] = { Off, Off };
		uint32_t epoch[2] = { 0, 0 }; ///< changes when the slot is to start from scratch
		int      cur      = 0;        ///< the slot being heard
		bool     both     = false;    ///< the other one is coming
		int64_t  pos      = 0;        ///< samples since the change
		int64_t  warm     = 0;        ///< from here on it is faded
		int64_t  fade     = 1;

		bool idle () const { return !both && model[cur] == Off; }
	};

	Cycle const& cycle () const { return _cycle; }

private:
	std::atomic<Model> _wanted;
	Cycle              _cycle;
	pframes_t          _last_nframes;
};

/** One channel of audio through one model: either what is at the end of a
 * channel or at the start of a bus. */
class LIBARDOUR_API ArtesaConsoleDSP
{
public:
	ArtesaConsoleDSP () { reset (); }

	void reset ();

	void encode (ArtesaConsole::Model, double rate, float const* in, float* out, uint32_t n);
	void decode (ArtesaConsole::Model, double rate, float* buf, uint32_t n);

private:
	/* "derivative BIP" antialiasing: a gain out of what the distortion took away */
	struct Bip {
		double a, b, c, d;
		inline double run (double removed);
	};

	template <bool encoding>
	inline double curve (double);
	inline double tape (double);

	void mc_channel (double rate, float const* in, float* out, uint32_t n);
	void mc_bus (double rate, float* buf, uint32_t n);

	Bip    _curve;
	Bip    _tape;
	double _treble[8];
	double _mid[10];
	double _avg[3];
	double _sub[4];
	double _last;
	bool   _quiet; ///< nothing rings any more
};

/** What a route needs for it */
class LIBARDOUR_API ArtesaConsoleStrip
{
public:
	ArtesaConsoleStrip ();
	~ArtesaConsoleStrip ();

	/** realtime: the output ports have been written */
	void send (ArtesaConsole const&, IO&, pframes_t);

	/** realtime: @p bufs were just read from the input ports; replace them */
	void receive (ArtesaConsole const&, IO&, BufferSet& bufs, pframes_t);

	/* for ArtesaConsole::rewire() */

	struct Source {
		std::shared_ptr<ArtesaConsoleStrip> strip;
		uint32_t from; ///< output
		uint32_t to;   ///< input
	};

	struct Wiring {
		bool                 feeds   = false; ///< a bus wants what is sent
		bool                 decodes = false; ///< this is a bus
		std::vector<Source>  sources;
		std::vector<uint8_t> others; ///< per input: something else is connected

		bool operator== (Wiring const&) const;
	};

	void set_wiring (Wiring const&);
	void set_size (uint32_t n_channels, uint32_t block_size);
	uint32_t n_channels () const;
	uint32_t block_size () const;

private:
	struct Channel;
	struct Channels;

	SerializedRCUManager<Wiring>   _wiring;
	SerializedRCUManager<Channels> _channels;
};

} // namespace ARDOUR
