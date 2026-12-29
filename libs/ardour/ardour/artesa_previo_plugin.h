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

/* Artesa: Previo, the preamp that every new audio track comes with.
 * The plugin of Eloy Platas, built in. */

#ifndef _ardour_artesa_previo_plugin_h_
#define _ardour_artesa_previo_plugin_h_

#include <atomic>
#include <memory>
#include <string>
#include <vector>

#include "pbd/ringbuffer.h"

#include "ardour/artesa_previo_dsp.h"
#include "ardour/plugin.h"

namespace ARDOUR {

/** Signal flow:
 *
 *   input - pad and gain - preamp, oversampled - compensation - output
 *         - delta (minus the input) - phase - dry/wet
 *
 * The compensation is what the gain says, and Match: what is still missing to
 * the loudness of the input. It is measured once, when asked to, and stays.
 *
 * The preamps themselves are made in a thread that all instances share, the
 * first time that the plugin is turned on: one that is never used costs nothing.
 */
class LIBARDOUR_API ArtesaPrevioPlugin : public ARDOUR::Plugin
{
public:
	enum Parameter {
		Type,
		Engine,
		Pad,
		Gain,
		Comp,
		Output,
		Mix,
		Delta,
		Invert,
		Oversampling,
		Filter,
		Match, ///< with Comp: dB, measured
		N_Parameters
	};

	ArtesaPrevioPlugin (AudioEngine&, Session&);
	ArtesaPrevioPlugin (const ArtesaPrevioPlugin&);
	~ArtesaPrevioPlugin ();

	static const char* id () { return "artesa:previo"; }

	std::string unique_id () const { return id (); }
	const char* label () const { return name (); }
	const char* name () const { return "Previo"; }
	const char* maker () const { return "Eloy Platas"; }
	std::string get_docs () const;
	std::string get_parameter_docs (uint32_t) const;

	uint32_t    parameter_count () const { return N_Parameters; }
	float       default_value (uint32_t port);
	void        set_parameter (uint32_t port, float val, sampleoffset_t);
	float       get_parameter (uint32_t port) const;
	int         get_parameter_descriptor (uint32_t which, ParameterDescriptor&) const;
	uint32_t    nth_parameter (uint32_t port, bool& ok) const;
	std::string describe_parameter (Evoral::Parameter);
	std::set<Evoral::Parameter> automatable () const;
	std::shared_ptr<ScalePoints> get_scale_points (uint32_t) const;

	bool parameter_is_audio (uint32_t) const { return false; }
	bool parameter_is_control (uint32_t) const { return true; }
	bool parameter_is_input (uint32_t) const { return true; }
	bool parameter_is_output (uint32_t) const { return false; }

	void activate ();
	void deactivate () {}
	int  set_block_size (pframes_t) { return 0; }

	bool match_variable_io (ChanCount& in, ChanCount& aux_in, ChanCount& out);
	bool reconfigure_io (ChanCount in, ChanCount aux_in, ChanCount out);
	PluginOutputConfiguration possible_output () const { return _output_configs; }

	int connect_and_run (BufferSet& bufs,
	                     samplepos_t start, samplepos_t end, double speed,
	                     ChanMapping const& in, ChanMapping const& out,
	                     pframes_t nframes, samplecnt_t offset);

	std::string state_node_name () const { return "artesafx"; }
	int         set_state (const XMLNode&, int version);

	bool        load_preset (PresetRecord);
	std::string do_save_preset (std::string);
	void        do_remove_preset (std::string);

	bool has_editor () const { return true; }

	samplecnt_t max_latency () const { return _max_latency; }

	/** gain into the preamp in dB, with the pad */
	float drive () const;
	int factor () const { return wanted ().oversampling; }
	/** what is taken off or added after the preamp, in dB */
	float compensation () const { return comp_target (); }

	/** highest sample since the last call. For one reader. */
	float peak (bool output, uint32_t channel) { return _peak[output ? 1 : 0][channel & 1].exchange (0); }

	uint32_t n_channels () const { return _n_channels; }

	/* Match, from the GUI */
	static constexpr float match_time = 3; ///< seconds of sound that are measured

	void  measure (bool yn) { _match_progress = 0; _match_state = yn ? Asked : Idle; }
	bool  measuring () const { int const s = _match_state; return s == Asked || s == Measuring; }
	float measured () const { return _match_progress; } ///< how much of it, 0 to 1
	/** once, when it is done: for the parameter Match */
	bool  take_match (float& db)
	{
		int done = Done;
		if (!_match_state.compare_exchange_strong (done, Idle)) {
			return false;
		}
		db = _match_db;
		return true;
	}

private:
	friend class ArtesaPrevioBuilder;

	typedef ArtesaPrevio::Core Core;

	samplecnt_t plugin_latency () const;
	void        find_presets ();
	void        add_state (XMLNode*) const;

	void  init ();
	float value (uint32_t p) const { return _values[p].load (std::memory_order_relaxed); }
	bool  on (uint32_t p) const { return value (p) > .5f; }
	ArtesaPrevio::Setup wanted () const;
	void  want_core ();
	void  build_core ();
	void  take_core ();
	float comp_target () const { return on (Comp) ? value (Match) - drive () : 0; }

	static ParameterDescriptor const* descriptors ();
	static std::string preset_dir ();
	static std::string preset_file (std::string const& name);

	std::atomic<float>        _values[N_Parameters];
	PluginOutputConfiguration _output_configs;
	std::atomic<uint32_t>     _n_channels;
	samplecnt_t               _latency[4][2]; ///< 1, 2, 4, 8 times; IIR, FIR
	samplecnt_t               _max_latency;

	std::atomic<bool>      _used;     ///< it was turned on
	std::atomic<bool>      _dirty;    ///< _values want another core than the latest
	std::atomic<bool>      _building;
	std::atomic<Core*>     _pending;
	PBD::RingBuffer<Core*> _retired;
	std::atomic<bool>      _clear_request;
	std::atomic<float>     _peak[2][2];

	enum MatchState { Idle, Asked, Measuring, Done };
	std::atomic<int>       _match_state;
	std::atomic<float>     _match_db;
	std::atomic<float>     _match_progress;

	/* the builder's */
	ArtesaPrevio::Setup _built;
	bool                _have_built;

	/** a value that takes a fixed time to go anywhere */
	struct Line {
		float    cur = 0, target = 0, inc = 0;
		uint32_t left = 0;

		void done (float v)
		{
			cur  = target = v;
			left = 0;
		}
		void to (float v, uint32_t n)
		{
			if (v != target) {
				target = v;
				left   = n;
				inc    = (v - cur) / n;
			}
		}
		float next ()
		{
			if (left > 0) {
				cur = --left > 0 ? cur + inc : target;
			}
			return cur;
		}
	};

	/** K-weighting (ITU-R BS.1770) */
	struct Loudness {
		double c[2][5];
		double z[2][4]; ///< wet, dry

		void   design (double rate);
		double weigh (int which, double);
	};

	void match_run (float* const* wet, float* const* dry, uint32_t n_channels, uint32_t n);
	void match_restart ();

	/* audio thread */
	Loudness _loudness[2];
	double   _match_sum[2];   ///< wet, dry
	double   _match_block[2]; ///< of the current 100 ms
	uint32_t _match_pos;
	uint32_t _match_wait;
	uint32_t _match_len;
	float    _match_drive;
	Core*    _cur;
	Core*    _next;
	uint32_t _fade_pos;
	uint32_t _fade_len;
	bool     _ran;
	float    _comp;
	float    _comp_coef;
	double   _rate;
	Line     _output;
	Line     _mix;
	Line     _delta;
	Line     _polarity;
};

class LIBARDOUR_API ArtesaPrevioPluginInfo : public PluginInfo
{
public:
	ArtesaPrevioPluginInfo ();
	~ArtesaPrevioPluginInfo () {}

	PluginPtr load (Session& session);
	std::vector<Plugin::PresetRecord> get_presets (bool user_only) const;

	bool     reconfigurable_io () const { return true; }
	uint32_t max_configurable_outputs () const { return 2; }
};

} // namespace ARDOUR

#endif
