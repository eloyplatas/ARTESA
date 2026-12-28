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
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "ardour/artesa_console.h"
#include "ardour/automation_control.h"
#include "ardour/processor.h"

namespace ARDOUR {

/** Artesa: the controls of one channel strip of the console, for every model */
struct LIBARDOUR_API ArtesaConsoleParam
{
	enum Id {
		In, ///< off: as if everything was at its default

		/* ConsoleMC */
		MCTreble, MCMidFreq, MCMidPeak, MCBass,
		MCMaster, ///< the master bus only has this one

		/* ConsoleR */
		RHighpass, RDrive,
		RComp, RAttack, RRelease,
		RHigh, RHighF, RHighQ,
		RMid, RMidF, RMidQ,
		RLow, RLowF, RLowQ,

		/* ConsoleX3 */
		XInput, XMore,
		XHigh, XHMid, XLMid, XBass,
		XHighF, XHMidF, XLMidF, XBassF,
		XThresh, XAttack, XRelease, XInvWet,
		XLowpass, XLowpassQ, XHighpass, XHighpassQ,

		N
	};

	char const*          symbol; ///< for the session file and for scripts
	char const*          name;   ///< with the model
	char const*          label;  ///< without it
	char const*          tip;
	ArtesaConsole::Model model;
	float                normal; ///< all of them are 0..1

	static ArtesaConsoleParam const& get (uint32_t);
	static int                       by_symbol (std::string const&); ///< -1: none
	static std::string               text (uint32_t, float);         ///< value for the user
	static bool                      available (uint32_t, ArtesaConsole::Model, bool master);
};

/** The sound of the channel strips; all channels of a track together */
class LIBARDOUR_API ArtesaConsoleStripDSP
{
public:
	ArtesaConsoleStripDSP ();

	void set_channels (uint32_t);
	void reset ();

	/** process in place; @p values are ArtesaConsoleParam::N */
	void run (ArtesaConsole::Model, double rate, float const* values, float* const* buf, uint32_t n);

	/** of the compressor, during the last run (); 1: none. More than that: ConsoleX3 expands */
	float gain () const { return _gain; }

	/** what filters and EQ do to a quiet signal, in dB at @p freq */
	static std::vector<float> response (ArtesaConsole::Model, double rate, float const* values, std::vector<float> const& freq);

private:
	struct Smooth {
		double a, b, c, v;
	};

	struct Bip {
		double a, b, c, d;
		inline double run (double);
	};

	static uint32_t const n_smooth = 20;
	static uint32_t const n_poles  = 28;
	static uint32_t const n_ring   = 2001;

	struct Channel {
		double sub_bass;      ///< ConsoleR's highpass
		double mbp[18];       ///< and its EQ
		double mbp_last;
		double eq[3][3][4];   ///< ConsoleX3's: stage, split, points of the curve
		double hp[2 * n_poles];
		double lp[2 * n_poles];
		Bip    bip_low, bip_tape;

		double treble[8], mid[10], avg[3], sub[2]; ///< ConsoleMC
		std::vector<double> ring;
	};

	void run_r (double rate, float const* v, float* const* buf, uint32_t n);
	void run_x3 (double rate, float const* v, float* const* buf, uint32_t n);
	void run_mc (double rate, float const* v, float* const* buf, uint32_t n);

	inline void smooth (uint32_t count, double const* target, double step, double trim);

	std::vector<Channel> _ch;
	std::vector<double>  _x;    ///< one sample of each channel
	std::vector<double>  _dry;
	Smooth               _smooth[n_smooth];
	double               _smooth_pos;
	bool                 _fresh;
	bool                 _idle;

	/* compressor */
	double _comp_a, _comp_b, _comp_c, _comp_sum, _comp_pos, _comp_min, _comp;
	float  _gain;

	double _eq_pos[3][3];

	/* ConsoleMC */
	double   _mc[4];
	double   _kernel[64];
	uint32_t _kernel_size;
	double   _kernel_freq, _kernel_amount;
	int      _ring_pos;
	uint32_t _grid; ///< samples since the last multiple of 64
};

/** What a track, bus or the master has of the console before its output: the
 * strips of all models, each with its own settings. Only that of the model of
 * the session is heard.
 *
 * It comes right before the fader, on the master before the plugins. Only
 * ConsoleMC has the fader first (see run_post_fader ()). */
class LIBARDOUR_API ArtesaConsoleChannel : public Processor
{
public:
	ArtesaConsoleChannel (Session&, Temporal::TimeDomainProvider const&, bool master);

	bool        display_to_user () const { return false; }
	std::string display_name () const;
	bool        can_support_io_configuration (const ChanCount& in, ChanCount& out);
	bool        configure_io (ChanCount in, ChanCount out);
	std::string describe_parameter (Evoral::Parameter);

	void run (BufferSet&, samplepos_t, samplepos_t, double, pframes_t, bool);
	void run_post_fader (BufferSet&, pframes_t);

	std::shared_ptr<AutomationControl> control_for (uint32_t param) const { return _controls[param]; }
	float                              value (uint32_t param) const;

	bool master () const { return _master; }
	bool available (uint32_t param) const; ///< in the current model
	bool touched () const;                 ///< something of the current model is not at its default
	void set_defaults ();                  ///< of the current model

	/** the audio of the track already went through it */
	void set_frozen (bool yn) { _frozen = yn; }
	bool frozen () const { return _frozen; }

	float gain_reduction () { return _reduction.exchange (1.f); } ///< the most since the last call

	int set_state (XMLNode const&, int version);

	static bool is_ours (AutomationControl const*);

protected:
	XMLNode& state () const;

private:
	void process (BufferSet&, pframes_t, bool post_fader);

	bool const                                      _master;
	std::vector<std::shared_ptr<AutomationControl>> _controls;
	float                                           _values[ArtesaConsoleParam::N];
	std::atomic<bool>                               _frozen;
	std::atomic<float>                              _reduction;

	ArtesaConsoleStripDSP _dsp[ArtesaConsole::NModels];
	uint32_t              _epoch[ArtesaConsole::NModels];
	std::vector<float>    _tmp[2]; ///< all channels, one after the other
	uint32_t              _tmp_size;
};

} // namespace ARDOUR
