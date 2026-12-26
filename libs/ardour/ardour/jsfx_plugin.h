/*
 * Copyright (C) 2026 Eloy Platas
 *
 * Artesa: JSFX (REAPER JS effects) host, based on ysfx.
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
#include <set>
#include <string>
#include <vector>

#include "pbd/mutex.h"
#include "pbd/ringbuffer.h"
#include "pbd/signals.h"

#include "ardour/libardour_visibility.h"
#include "ardour/plugin.h"
#include "ardour/types.h"

struct ysfx_s;
struct ysfx_config_s;

namespace ARDOUR {

class AudioEngine;
class Session;

class LIBARDOUR_API JSFXPlugin : public ARDOUR::Plugin
{
public:
	JSFXPlugin (AudioEngine&, Session&, std::string const& path, std::string const& root = "");
	JSFXPlugin (const JSFXPlugin&);
	~JSFXPlugin ();

	/* Plugin interface */
	std::string unique_id () const;
	const char* label () const { return name (); }
	const char* name () const;
	const char* maker () const;
	std::string get_docs () const { return _docs; }

	uint32_t    parameter_count () const;
	float       default_value (uint32_t port);
	void        set_parameter (uint32_t port, float val, sampleoffset_t);
	float       get_parameter (uint32_t port) const;
	int         get_parameter_descriptor (uint32_t which, ParameterDescriptor&) const;
	uint32_t    nth_parameter (uint32_t port, bool& ok) const;
	std::string describe_parameter (Evoral::Parameter);
	std::set<Evoral::Parameter> automatable () const;
	std::shared_ptr<ScalePoints> get_scale_points (uint32_t port) const;
	bool        print_parameter (uint32_t, std::string&) const;

	bool parameter_is_audio (uint32_t) const { return false; }
	bool parameter_is_control (uint32_t) const { return true; }
	bool parameter_is_input (uint32_t) const { return true; }
	bool parameter_is_output (uint32_t) const { return false; }

	void activate ();
	void deactivate () {}
	void cleanup () {}
	int  set_block_size (pframes_t);

	int connect_and_run (BufferSet& bufs,
	                     samplepos_t start, samplepos_t end, double speed,
	                     ChanMapping const& in, ChanMapping const& out,
	                     pframes_t nframes, samplecnt_t offset);

	IOPortDescription describe_io_port (DataType dt, bool input, uint32_t id) const;

	std::string state_node_name () const { return "jsfx"; }
	void        add_state (XMLNode*) const;
	int         set_state (const XMLNode&, int version);

	bool        load_preset (PresetRecord);
	std::string do_save_preset (std::string);
	void        do_remove_preset (std::string);

	/** true if the effect has a @gfx section (custom GUI) */
	bool has_editor () const { return _has_gfx; }

	bool can_oversample () const;

	/* JSFX specific, for the GUI */
	ysfx_s*            ysfx () const { return _fx; }
	std::string const& path () const { return _path; }
	void               gfx_dim (uint32_t& w, uint32_t& h) const;
	/** Deliver slider changes made by the JSFX code itself
	 *  (sliderchange(), slider_automate()) to Ardour's controls.
	 *  Must be called from the GUI thread. */
	void               flush_slider_changes ();
	/** recompile the effect from disk, keeping its state.
	 *  Fails (and keeps the running version) if the code does not
	 *  compile or if the I/O or slider layout changed. */
	bool               reload ();
	/** true if the JSFX file or one of its imports changed on disk */
	bool               source_changed () const;
	std::string const& root () const { return _root; }
	/** false for REAPER-hidden sliders ('-' prefix): not shown in the generic GUI */
	bool               parameter_is_visible (uint32_t p) const { return p < _visible.size () && _visible[p]; }

	/** GUI thread: reload every instance whose source changed on disk */
	static void reload_changed_sources ();
	/** emitted (GUI thread) after an instance was reloaded; arg: success */
	PBD::Signal<void(bool)> Reloaded;

private:
	samplecnt_t plugin_latency () const;
	void        find_presets ();

	void        init ();
	bool        apply_oversampling (uint32_t);
	bool        load_and_compile ();
	ysfx_s*     compile_new (std::string& name, std::string& author) const;
	void        update_watch_list ();
	void        apply_metadata ();
	void        scan_sliders ();
	std::string user_bank_path () const;

	AudioEngine&   _engine;
	std::string    _path;
	std::string    _root;
	std::string    _name;
	std::string    _author;
	std::string    _docs;
	ysfx_config_s* _config;
	ysfx_s*        _fx;
	bool           _has_gfx;
	uint32_t       _n_audio_in;
	uint32_t       _n_audio_out;

	/* Ardour parameter index -> ysfx slider index */
	std::vector<uint32_t>               _sliders;
	std::map<uint32_t, uint32_t>        _slider_to_param;
	std::vector<ParameterDescriptor>    _desc;
	std::vector<bool>                   _visible;

	/* parameter values as seen by Ardour; written from any thread,
	 * applied to ysfx in the process thread */
	std::unique_ptr<std::atomic<float>[]> _values;
	std::unique_ptr<std::atomic<bool>[]>  _dirty;

	/* set in the process thread when the effect produced inf/NaN */
	std::atomic<bool> _bad_output;
	bool              _bad_output_reported;
	/* the plugin was (re)activated: forget what is in the oversampling filters */
	std::atomic<bool> _os_reset;
	std::atomic<bool>                     _any_dirty;

	/* changes made by the JSFX itself; RT -> GUI */
	struct SliderChange {
		uint32_t param;
		float    value;
	};
	PBD::RingBuffer<SliderChange>* _changes;

	/* protects _fx against concurrent non-RT access
	 * (state, presets, reload) */
	mutable PBD::Mutex _lock;

	std::vector<float*> _ins;
	std::vector<float*> _outs;

	samplecnt_t _block_size;
	double      _sample_rate;
	bool        _initialized;

	/* files to watch for hot-reload: path -> mtime */
	std::map<std::string, int64_t> _watch;

	static std::set<JSFXPlugin*> _instances;
	static PBD::Mutex            _instances_lock;
};

class LIBARDOUR_API JSFXPluginInfo : public PluginInfo
{
public:
	JSFXPluginInfo ();
	~JSFXPluginInfo () {}

	PluginPtr load (Session& session);

	/** the search root this JSFX was found in (import root) */
	std::string root;
	std::vector<Plugin::PresetRecord> get_presets (bool user_only) const;

	/** read the header of a JSFX file. Returns null if the file
	 *  is not a usable JSFX. @param root is the search root, used
	 *  to compute the (portable) unique-id. */
	static std::shared_ptr<JSFXPluginInfo> scan (std::string const& path, std::string const& root);

	/** default/configured JSFX search path */
	static std::string search_path ();
};

typedef std::shared_ptr<JSFXPluginInfo> JSFXPluginInfoPtr;

} // namespace ARDOUR
