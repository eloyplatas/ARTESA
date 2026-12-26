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

/* Artesa: the built-in impulse-response effects.
 *
 *  - Pantalla:  guitar and bass cabinets, two microphones
 *  - Reverb IR: rooms, plates, halls
 */

#ifndef _ardour_artesa_ir_plugin_h_
#define _ardour_artesa_ir_plugin_h_

#include <atomic>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#include "pbd/mutex.h"
#include "pbd/ringbuffer.h"
#include "pbd/semutils.h"

#include "ardour/artesa_ir_dsp.h"
#include "ardour/plugin.h"

namespace ARDOUR {

class LIBARDOUR_API ArtesaIRPlugin : public ARDOUR::Plugin
{
public:
	enum Kind {
		Pantalla,
		Reverb
	};

	/** parameters of one microphone; the second one's follow the first one's */
	enum MicParameter {
		MicLevel,
		MicPan,
		MicDelay,
		MicInvert,
		MicMute,
		MicSolo,
		N_MicParameters
	};

	enum PantallaParameter {
		PantallaLowCut = 2 * N_MicParameters,
		PantallaHighCut,
		PantallaOutput,
		PantallaMatch,
		N_PantallaParameters
	};

	enum ReverbParameter {
		ReverbMix,
		ReverbPreDelay,
		ReverbWidth,
		ReverbLowCut,
		ReverbHighCut,
		ReverbWet,
		ReverbOutput,
		/* these change the impulse response itself: not automatable */
		ReverbStart,
		ReverbLength,
		ReverbFade,
		ReverbReverse,
		ReverbMatch,
		N_ReverbParameters
	};

	ArtesaIRPlugin (AudioEngine&, Session&, Kind);
	ArtesaIRPlugin (const ArtesaIRPlugin&);
	~ArtesaIRPlugin ();

	Kind kind () const { return _kind; }

	/* Plugin interface */
	std::string unique_id () const { return kind_id (_kind); }
	const char* label () const { return name (); }
	const char* name () const { return kind_name (_kind); }
	const char* maker () const { return "Artesa"; }
	std::string get_docs () const;
	std::string get_parameter_docs (uint32_t) const;

	uint32_t    parameter_count () const { return _desc.size (); }
	float       default_value (uint32_t port);
	void        set_parameter (uint32_t port, float val, sampleoffset_t);
	float       get_parameter (uint32_t port) const;
	int         get_parameter_descriptor (uint32_t which, ParameterDescriptor&) const;
	uint32_t    nth_parameter (uint32_t port, bool& ok) const;
	std::string describe_parameter (Evoral::Parameter);
	std::set<Evoral::Parameter> automatable () const;
	bool        print_parameter (uint32_t, std::string&) const;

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

	/* the impulse responses are also properties (paths), so that generic
	 * controls and scripts can set them */
	const PropertyDescriptors& get_supported_properties (bool readonly = false) const;
	const ParameterDescriptor& get_property_descriptor (uint32_t id) const;
	void                       set_property (uint32_t key, const Variant& value);
	Variant                    get_property_value (uint32_t) const;
	void                       announce_property_values ();

	/* Impulse responses. Pantalla: slot 0 is microphone A, slot 1 is B.
	 * Reverb IR: slot 0 is the response; slot 1, optional, that of the
	 * right input (true stereo in two stereo files).
	 * None of these may be called from the audio thread. */

	static constexpr uint32_t n_slots = 2;

	struct IRInfo {
		bool        loaded;  /**< there is a response in memory */
		bool        missing; /**< the state names a file that is not there */
		std::string name;    /**< file name */
		std::string origin;  /**< where the user loaded it from */
		std::string path;    /**< the file in use */
		uint32_t    channels;
		double      seconds;
		double      file_sample_rate;
	};

	IRInfo ir_info (uint32_t slot) const;
	std::shared_ptr<ArtesaIR::IRData const> ir_data (uint32_t slot) const;

	/** @return false, and why in err, if the file cannot be used (what was loaded stays) */
	bool load_ir (uint32_t slot, std::string const& path, std::string& err);
	void clear_ir (uint32_t slot);
	/** next (1) or previous (-1) file of the folder the response came from */
	bool step_ir (uint32_t slot, int direction, std::string& err);

	/** gain that ::PantallaMatch or ::ReverbMatch apply to a slot, 1 if off */
	float match_gain (uint32_t slot) const;

	/** Reverb IR: the response after start, length, fade and reverse */
	void shaped_response (std::vector<float>&, uint32_t channel) const;

	/** Pantalla: delay and polarity with which both microphones add up best.
	 *  The caller sets the parameters (so that they are recorded as such). */
	ArtesaIR::Alignment find_alignment () const;

	/** emitted, not in the audio thread, when a slot changed */
	PBD::Signal<void()> IRChanged;

	static const char* kind_id (Kind);
	static const char* kind_name (Kind);
	static uint32_t    mic_parameter (uint32_t mic, MicParameter p) { return mic * N_MicParameters + p; }

private:
	struct Slot {
		std::shared_ptr<ArtesaIR::IRData const> data;
		std::string name;
		std::string origin;       /**< where the user loaded it from */
		std::string hash;
		std::string session_path; /**< the copy in the session's folder "irs" */
	};

	/** what the audio thread uses, prepared elsewhere */
	struct Kernel {
		std::unique_ptr<ArtesaIR::Engine> engine; /**< null: no response, sound passes */
	};

	samplecnt_t plugin_latency () const { return 0; }
	samplecnt_t plugin_tailtime () const;
	void        find_presets ();
	void        add_state (XMLNode*) const;

	void    init ();
	void    describe (uint32_t, std::string const& symbol, std::string const& label, float lower, float upper, float normal, std::string const& fmt, bool logarithmic = false);
	void    describe_toggle (uint32_t, std::string const& symbol, std::string const& label, bool normal);
	bool    parameter_shapes_ir (uint32_t) const;
	float   value (uint32_t p) const { return _values[p].load (std::memory_order_relaxed); }
	double  max_seconds () const { return _kind == Pantalla ? 1.0 : 30.0; }
	double  sample_rate () const;
	std::string session_dir () const;
	void    copy_to_session (Slot&) const;
	static std::string file_in_use (Slot const&);
	bool    restore_slot (Slot&, XMLNode const&) const;
	void    shape (std::vector<float>&) const;
	std::string preset_dir () const;
	std::string preset_file (std::string const& name) const;

	Kernel* build () const;
	void    publish (Kernel*);
	void    rebuild_now ();
	void    drain ();
	void    worker ();

	void run_chunk (float const* const* in, float* const* out, uint32_t n);
	void convolve (Kernel&, float const* const* in, float* const* out, uint32_t n_out, uint32_t n);
	void run_pantalla (float const* const* in, float* const* wet, float* const* out, float through, uint32_t n);
	void run_reverb (float const* const* in, float* const* wet, float* const* out, float through, uint32_t n);
	void run_cuts (float* const* buf, float low, float high, uint32_t n);
	void run_output (float* const* buf, float db, uint32_t n);
	void jump_to_values ();
	uint32_t conv_outputs () const { return _kind == Pantalla ? 2 * _n_in : _n_out; }

	Kind                             _kind;
	std::vector<ParameterDescriptor> _desc;
	std::vector<std::string>         _symbol;
	std::unique_ptr<std::atomic<float>[]> _values;
	PropertyDescriptors              _properties;
	PluginOutputConfiguration        _output_configs;

	mutable PBD::Mutex _slot_lock;
	mutable Slot       _slot[n_slots];

	/* serialises build () and publish () */
	PBD::Mutex _build_lock;

	/* held by the audio thread (try) and while the channels change */
	PBD::Mutex _run_lock;
	uint32_t   _n_in;
	uint32_t   _n_out;

	std::atomic<Kernel*>     _pending;
	PBD::RingBuffer<Kernel*> _retired;
	std::atomic<bool>        _clear_request;
	std::atomic<uint32_t>    _tail; /**< samples, of the kernel published last */

	/* audio thread only */
	Kernel*  _cur;
	Kernel*  _next;
	uint32_t _fade_pos;
	uint32_t _fade_len;
	bool     _ran;

	/** a value that follows its parameter without steps */
	struct Ramp {
		float cur = 0;
		float inc = 0;
		void  to (float target, uint32_t n) { inc = (target - cur) / n; }
		float next () { return cur += inc; }
		void  done (float target) { cur = target; inc = 0; }
	};

	static constexpr uint32_t chunk = 64;

	Ramp                _mic_gain[2][2]; /* mic, output */
	Ramp                _through;
	Ramp                _dry;
	Ramp                _wet;
	Ramp                _width;
	Ramp                _output;
	Ramp                _hp_mix;
	Ramp                _lp_mix;
	float               _hp_freq;
	float               _lp_freq;
	ArtesaIR::Filter    _hp[2];
	ArtesaIR::Filter    _lp[2];
	ArtesaIR::FineDelay _delay[4];

	std::vector<float> _buf_in[2];
	std::vector<float> _buf_wet[4];
	std::vector<float> _buf_old[4];
	std::vector<float> _buf_out[2];

	/* background thread that prepares kernels and frees used ones */
	PBD::Semaphore    _wake;
	std::atomic<bool> _rebuild;
	std::atomic<bool> _quit;
	std::thread       _worker;
};

class LIBARDOUR_API ArtesaIRPluginInfo : public PluginInfo
{
public:
	ArtesaIRPluginInfo (ArtesaIRPlugin::Kind);
	~ArtesaIRPluginInfo () {}

	PluginPtr load (Session& session);
	std::vector<Plugin::PresetRecord> get_presets (bool user_only) const;

	bool     reconfigurable_io () const { return true; }
	uint32_t max_configurable_outputs () const { return 2; }

	ArtesaIRPlugin::Kind kind;
};

} // namespace ARDOUR

#endif
