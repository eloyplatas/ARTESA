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

/* Artesa: Cincel, the equalizer of Eloy Platas, built in. */

#ifndef _ardour_artesa_cincel_plugin_h_
#define _ardour_artesa_cincel_plugin_h_

#include <atomic>
#include <memory>
#include <set>
#include <string>
#include <vector>

#include "pbd/mutex.h"

#include "ardour/plugin.h"

namespace ARDOUR {

namespace ArtesaCincel {
class Canvas;
class Engine;
struct State;
}

/** The parameters are the sliders of the JSFX that can be heard, with frequencies in Hz and Q as it is.
 * What only changes the display, and what the JSFX keeps without a slider, is in the state, which is the same
 * as that of the JSFX. The window changes both.
 *
 * The engine is made when the plugin is turned on, or its window opened, for the first time: one that is never used costs nothing.
 */
class LIBARDOUR_API ArtesaCincelPlugin : public ARDOUR::Plugin
{
public:
	ArtesaCincelPlugin (AudioEngine&, Session&);
	ArtesaCincelPlugin (const ArtesaCincelPlugin&);
	~ArtesaCincelPlugin ();

	static const char* id () { return "artesa:cincel"; }

	std::string unique_id () const { return id (); }
	const char* label () const { return name (); }
	const char* name () const { return "Cincel"; }
	const char* maker () const { return "Eloy Platas"; }
	std::string get_docs () const;

	uint32_t    parameter_count () const;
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

	IOPortDescription describe_io_port (DataType, bool input, uint32_t id) const;

	bool has_editor () const { return true; }

	/** One frame of the window, in the GUI's thread. False if nothing was drawn.
	 * @param held a mouse button is down: what changes is being touched */
	bool draw (ArtesaCincel::Canvas&, bool held);

	/** the parameter of one of the JSFX's sliders (1...), or -1 */
	static int parameter_of_slider (int slider);

private:
	struct Param;
	static const uint32_t n_side = 6;
	typedef std::shared_ptr<ArtesaCincel::Engine> EnginePtr;

	static std::vector<Param> const& params ();
	static std::string preset_dir ();
	static std::string preset_file (std::string const& name);

	samplecnt_t plugin_latency () const { return _latency; }
	void        find_presets ();
	void        add_state (XMLNode*) const;

	void      init ();
	void      apply_changes (ArtesaCincel::Engine&) const;
	EnginePtr make_engine (ArtesaCincel::State const&) const;
	void      use_engine (EnginePtr);
	void      settle (ArtesaCincel::Engine&, samplecnt_t) const;
	void      name_engine ();
	void      current_state (ArtesaCincel::State&) const;
	void      show_values_of (ArtesaCincel::State const&);

	std::unique_ptr<std::atomic<float>[]>        _values; ///< as shown
	mutable std::unique_ptr<std::atomic<bool>[]> _dirty;  ///< not in the engine yet
	mutable std::atomic<bool>                    _any_dirty;
	PluginOutputConfiguration                    _output_configs;
	std::atomic<uint32_t>                        _n_channels;
	std::atomic<samplecnt_t>                     _latency;
	std::atomic<bool>                            _ran;  ///< since the engine was made, or silent
	std::atomic<uint32_t>                        _runs; ///< blocks played
	double                                       _rate;

	/** Held by the audio thread while it runs. The others hold it for some microseconds: engines are made,
	 * loaded and deleted without it. */
	mutable PBD::Mutex                           _lock;
	EnginePtr                                    _dsp;

	/* the window */
	uint32_t                                     _runs_seen;
	bool                                         _held;
	std::set<uint32_t>                           _touched;
	std::vector<double>                          _sliders; ///< before a frame
	std::string                                  _data;    ///< the state after the last touch
	std::string                                  _track_name;
	std::string                                  _name; ///< while there is no engine
	mutable std::unique_ptr<ArtesaCincel::State> _state; ///< while there is no engine
};

class LIBARDOUR_API ArtesaCincelPluginInfo : public PluginInfo
{
public:
	ArtesaCincelPluginInfo ();
	~ArtesaCincelPluginInfo () {}

	PluginPtr load (Session& session);
	std::vector<Plugin::PresetRecord> get_presets (bool user_only) const;

	bool     reconfigurable_io () const { return true; }
	uint32_t max_configurable_outputs () const { return 2; }
};

} // namespace ARDOUR

#endif
