/*
 * Copyright (C) 2026 Eloy Platas
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

/* Artesa: Prensa, the compressor of Eloy Platas, built in. */

#ifndef _ardour_artesa_prensa_plugin_h_
#define _ardour_artesa_prensa_plugin_h_

#include <atomic>
#include <memory>
#include <string>
#include <vector>

#include "pbd/mutex.h"

#include "ardour/artesa_prensa_dsp.h"
#include "ardour/plugin.h"

namespace ARDOUR {

/** The parameters are those of the VST3, in the same order.
 *
 * What Match measured is not a parameter: it is in the state, a gain for each mode.
 *
 * The engine is made when the plugin is turned on for the first time: one that is never used costs nothing.
 * Another oversampling needs another engine, which a thread that all instances share makes meanwhile.
 */
class LIBARDOUR_API ArtesaPrensaPlugin : public ARDOUR::Plugin
{
public:
	typedef std::shared_ptr<ArtesaPrensa::Engine> EnginePtr;

	ArtesaPrensaPlugin (AudioEngine&, Session&);
	ArtesaPrensaPlugin (const ArtesaPrensaPlugin&);
	~ArtesaPrensaPlugin ();

	static const char* id () { return "artesa:prensa"; }

	std::string unique_id () const { return id (); }
	const char* label () const { return name (); }
	const char* name () const { return "Prensa"; }
	const char* maker () const { return "Eloy Platas"; }
	std::string get_docs () const;
	std::string get_parameter_docs (uint32_t) const;

	uint32_t    parameter_count () const;
	float       default_value (uint32_t port);
	void        set_parameter (uint32_t port, float val, sampleoffset_t);
	float       get_parameter (uint32_t port) const;
	int         get_parameter_descriptor (uint32_t which, ParameterDescriptor&) const;
	uint32_t    nth_parameter (uint32_t port, bool& ok) const;
	std::string describe_parameter (Evoral::Parameter);
	bool        print_parameter (uint32_t, std::string&) const;
	std::set<Evoral::Parameter> automatable () const;
	std::shared_ptr<ScalePoints> get_scale_points (uint32_t) const;

	bool parameter_is_audio (uint32_t) const { return false; }
	bool parameter_is_control (uint32_t) const { return true; }
	bool parameter_is_input (uint32_t) const { return true; }
	bool parameter_is_output (uint32_t) const { return false; }

	void activate ();
	void deactivate () {}
	void flush () { _silence = true; }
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

	IOPortDescription describe_io_port (DataType, bool input, uint32_t id) const;

	bool has_editor () const { return true; }

	/* for the window */

	EnginePtr          engine () const; ///< 0 until it is turned on
	std::vector<float> values () const;
	bool               edits_side () const { return _edits_side; }
	void               edit_side (bool yn) { _edits_side = yn; }
	void               match_measured (); ///< there is something new to save

private:
	friend class ArtesaPrensaBuilder;

	static const uint32_t  n_side = 2;
	static const pframes_t chunk  = 8192;

	static std::string preset_dir ();
	static std::string preset_file (std::string const& name);
	static std::vector<ParameterDescriptor> const& descriptors ();

	samplecnt_t plugin_latency () const { return _latency; }
	void        find_presets ();
	void        add_state (XMLNode*) const;

	void        init ();
	std::string match_state () const;
	void        make_engine (bool fade_in);
	bool        rebuild ();

	std::unique_ptr<std::atomic<float>[]> _values;
	PluginOutputConfiguration             _output_configs;
	std::atomic<uint32_t>                 _n_channels;
	std::atomic<samplecnt_t>              _latency;
	std::atomic<bool>                     _silence;
	std::atomic<bool>                     _edits_side;
	std::atomic<int64_t>                  _asked; ///< when another oversampling was, in us
	double                                _rate;

	/** Held by the audio thread while it runs. The others hold it for some microseconds: engines are made
	 * and deleted without it. */
	mutable PBD::Mutex                    _lock;
	EnginePtr                             _dsp;
	mutable PBD::Mutex                    _make_lock; ///< one at a time
	std::string                           _match;     ///< while there is no engine

	/* audio thread */
	std::vector<float>                    _now;
	std::vector<float>                    _buf[2 + n_side];
};

class LIBARDOUR_API ArtesaPrensaPluginInfo : public PluginInfo
{
public:
	ArtesaPrensaPluginInfo ();
	~ArtesaPrensaPluginInfo () {}

	PluginPtr load (Session& session);
	std::vector<Plugin::PresetRecord> get_presets (bool user_only) const;

	bool     reconfigurable_io () const { return true; }
	uint32_t max_configurable_outputs () const { return 2; }
};

} // namespace ARDOUR

#endif
