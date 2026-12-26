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

#include <cstdio>
#include <cstring>
#include <fstream>

#include <glib.h>
#include <glib/gstdio.h>
#include <glibmm/fileutils.h>
#include <glibmm/miscutils.h>

#include "pbd/compose.h"
#include "pbd/error.h"
#include "pbd/failed_constructor.h"
#include "pbd/file_utils.h"
#include "pbd/pathexpand.h"
#include "pbd/replace_all.h"
#include "pbd/xml++.h"

#include "temporal/tempo.h"

#include "ardour/artesa_oversampler.h"
#include "ardour/audio_buffer.h"
#include "ardour/audioengine.h"
#include "ardour/buffer_set.h"
#include "ardour/filesystem_paths.h"
#include "ardour/jsfx_plugin.h"
#include "ardour/midi_buffer.h"
#include "ardour/rc_configuration.h"
#include "ardour/session.h"
#include "ardour/utils.h"

#include "ysfx.h"

#include "pbd/i18n.h"

using namespace ARDOUR;
using namespace PBD;
using std::string;

/* ****************************************************************************/

static void
jsfx_log (intptr_t /*userdata*/, ysfx_log_level level, const char* message)
{
	switch (level) {
		case ysfx_log_error:
			PBD::error << "JSFX: " << message << endmsg;
			break;
		case ysfx_log_warning:
			PBD::warning << "JSFX: " << message << endmsg;
			break;
		default:
			PBD::info << "JSFX: " << message << endmsg;
			break;
	}
}

static ysfx_config_t*
jsfx_new_config (string const& path, string const& root)
{
	ysfx_config_t* config = ysfx_config_new ();
	ysfx_register_builtin_audio_formats (config);

	if (!root.empty () && Glib::file_test (root, Glib::FILE_TEST_IS_DIR)) {
		/* imports are resolved relative to the search root the JSFX was
		 * found in (REAPER: the Effects folder). The Data folder is the
		 * sibling "Data" folder (REAPER layout), or a "Data" folder
		 * inside the root (Artesa's own jsfx folder). */
		ysfx_set_import_root (config, (root + G_DIR_SEPARATOR_S).c_str ());
		const string sibling = Glib::build_filename (Glib::path_get_dirname (root), "Data");
		const string inside  = Glib::build_filename (root, "Data");
		if (Glib::file_test (sibling, Glib::FILE_TEST_IS_DIR) && Glib::path_get_basename (root) == "Effects") {
			ysfx_set_data_root (config, (sibling + G_DIR_SEPARATOR_S).c_str ());
		} else {
			ysfx_set_data_root (config, (inside + G_DIR_SEPARATOR_S).c_str ());
		}
	}

	ysfx_guess_file_roots (config, path.c_str ());
	ysfx_set_log_reporter (config, &jsfx_log);
	return config;
}

static int64_t
jsfx_mtime (string const& path)
{
	GStatBuf sb;
	if (g_stat (path.c_str (), &sb) != 0) {
		return -1;
	}
	return (int64_t) sb.st_mtime * 1000000000LL + (int64_t) sb.st_size;
}

/* ****************************************************************************/

std::set<JSFXPlugin*> JSFXPlugin::_instances;
PBD::Mutex            JSFXPlugin::_instances_lock;

JSFXPlugin::JSFXPlugin (AudioEngine& engine, Session& session, string const& path, string const& root)
	: Plugin (engine, session)
	, _engine (engine)
	, _path (path)
	, _root (root)
	, _config (0)
	, _fx (0)
	, _has_gfx (false)
	, _n_audio_in (0)
	, _n_audio_out (0)
	, _any_dirty (false)
	, _bad_output (false)
	, _bad_output_reported (false)
	, _os_reset (false)
	, _changes (0)
	, _block_size (engine.samples_per_cycle ())
	, _sample_rate (engine.sample_rate ())
	, _initialized (false)
{
	init ();
}

JSFXPlugin::JSFXPlugin (const JSFXPlugin& other)
	: Plugin (other)
	, _engine (other._engine)
	, _path (other._path)
	, _root (other._root)
	, _config (0)
	, _fx (0)
	, _has_gfx (false)
	, _n_audio_in (0)
	, _n_audio_out (0)
	, _any_dirty (false)
	, _bad_output (false)
	, _bad_output_reported (false)
	, _os_reset (false)
	, _changes (0)
	, _block_size (other._block_size)
	, _sample_rate (other._sample_rate)
	, _initialized (false)
{
	init ();

	/* copy the complete state (sliders + @serialize data) */
	PBD::Mutex::Lock lm (other._lock);
	if (ysfx_state_t* st = ysfx_save_state (other._fx)) {
		ysfx_load_state (_fx, st);
		ysfx_state_free (st);
	}
	for (uint32_t i = 0; i < _sliders.size (); ++i) {
		_values[i] = (float) ysfx_slider_get_value (_fx, _sliders[i]);
	}
	lm.release ();
	copy_oversampling (other);
}

JSFXPlugin::~JSFXPlugin ()
{
	{
		PBD::Mutex::Lock lm (_instances_lock);
		_instances.erase (this);
	}
	if (_fx) {
		ysfx_free (_fx);
	}
	if (_config) {
		ysfx_config_free (_config);
	}
	delete _changes;
}

void
JSFXPlugin::init ()
{
	_config = jsfx_new_config (_path, _root);

	if (!load_and_compile ()) {
		throw failed_constructor ();
	}

	_changes = new PBD::RingBuffer<SliderChange> (512);

	scan_sliders ();
	update_watch_list ();

	_ins.resize (std::max<uint32_t> (_n_audio_in, 1));
	_outs.resize (std::max<uint32_t> (_n_audio_out, 1));

	PBD::Mutex::Lock lm (_instances_lock);
	_instances.insert (this);
}

ysfx_t*
JSFXPlugin::compile_new (std::string& name, std::string& author) const
{
	ysfx_t* fx = ysfx_new (_config);

	if (!ysfx_load_file (fx, _path.c_str (), 0)) {
		error << string_compose (_("JSFX: cannot load '%1'"), _path) << endmsg;
		ysfx_free (fx);
		return 0;
	}

	if (!ysfx_compile (fx, 0)) {
		error << string_compose (_("JSFX: cannot compile '%1'"), _path) << endmsg;
		ysfx_free (fx);
		return 0;
	}

	const char* n = ysfx_get_name (fx);
	name   = (n && *n) ? n : Glib::path_get_basename (_path);
	const char* a = ysfx_get_author (fx);
	author = (a && *a) ? a : "";

	ysfx_set_sample_rate (fx, _sample_rate * _os_active);
	ysfx_set_block_size (fx, _block_size * _os_active);
	ysfx_set_midi_capacity (fx, 4096, true);
	ysfx_init (fx);
	return fx;
}

void
JSFXPlugin::apply_metadata ()
{
	_has_gfx = ysfx_has_section (_fx, ysfx_section_gfx);

	const char* tags[16];
	uint32_t nt = ysfx_get_tags (_fx, tags, 16);
	_docs = _name;
	if (!_author.empty ()) {
		_docs += "\n" + string_compose (_("by %1"), _author);
	}
	for (uint32_t i = 0; i < nt; ++i) {
		_docs += (i == 0 ? "\n" : ", ");
		_docs += tags[i];
	}
	_docs += "\n" + _path;
}

bool
JSFXPlugin::load_and_compile ()
{
	_fx = compile_new (_name, _author);
	if (!_fx) {
		return false;
	}
	_n_audio_in  = ysfx_get_num_inputs (_fx);
	_n_audio_out = ysfx_get_num_outputs (_fx);
	apply_metadata ();
	_initialized = true;
	return true;
}

static void
jsfx_describe_slider (ysfx_t* fx, uint32_t s, ParameterDescriptor& d)
{
	ysfx_slider_curve_t curve;
	ysfx_slider_get_curve (fx, s, &curve);

	d = ParameterDescriptor ();
	const char* sn = ysfx_slider_get_name (fx, s);
	d.label        = (sn && *sn) ? sn : string_compose ("slider%1", s + 1);
	d.lower        = curve.min;
	d.upper        = curve.max;
	d.normal       = curve.def;
	d.logarithmic  = (curve.shape == 1 && curve.min > 0 && curve.max > curve.min);
	d.integer_step = curve.inc > 0 && curve.inc == (float)(int64_t)curve.inc && curve.min == (float)(int64_t)curve.min;

	if (d.upper < d.lower) {
		std::swap (d.upper, d.lower);
	}
	if (d.upper == d.lower) {
		d.upper = d.lower + 1;
	}

	if (ysfx_slider_is_enum (fx, s)) {
		const char* names[256];
		uint32_t ne = ysfx_slider_get_enum_names (fx, s, names, 256);
		std::shared_ptr<ScalePoints> sp (new ScalePoints);
		for (uint32_t e = 0; e < ne; ++e) {
			sp->insert (std::make_pair (std::string (names[e] ? names[e] : ""), (float)(d.lower + e)));
		}
		d.scale_points = sp;
		d.enumeration  = true;
		d.integer_step = true;
	} else if (d.lower == 0 && d.upper == 1 && curve.inc == 1) {
		d.toggled = true;
	}

	d.update_steps ();
	if (curve.inc > 0 && !d.toggled && !d.enumeration) {
		d.step = d.smallstep = curve.inc;
	}
}

void
JSFXPlugin::scan_sliders ()
{
	_sliders.clear ();
	_slider_to_param.clear ();
	_desc.clear ();
	_visible.clear ();

	for (uint32_t s = 0; s < ysfx_max_sliders; ++s) {
		if (!ysfx_slider_exists (_fx, s)) {
			continue;
		}
		ParameterDescriptor d;
		jsfx_describe_slider (_fx, s, d);

		_slider_to_param[s] = _sliders.size ();
		_sliders.push_back (s);
		_desc.push_back (d);
		_visible.push_back (ysfx_slider_is_initially_visible (_fx, s));
	}

	const size_t n = _sliders.size ();
	_values.reset (new std::atomic<float>[std::max<size_t> (n, 1)]);
	_dirty.reset (new std::atomic<bool>[std::max<size_t> (n, 1)]);
	for (size_t i = 0; i < n; ++i) {
		_values[i] = (float) ysfx_slider_get_value (_fx, _sliders[i]);
		_dirty[i]  = false;
	}
}

/* ****************************************************************************/
/* Hot reload */

static void
jsfx_collect_includes (std::string const& dir, int depth, std::map<std::string, int64_t>& watch)
{
	try {
		Glib::Dir d (dir);
		for (Glib::DirIterator i = d.begin (); i != d.end (); ++i) {
			const string f = *i;
			if (f.empty () || f[0] == '.') {
				continue;
			}
			const string fp = Glib::build_filename (dir, f);
			if (f.size () > 9 && f.compare (f.size () - 9, 9, ".jsfx-inc") == 0) {
				watch[fp] = jsfx_mtime (fp);
			} else if (depth > 0 && Glib::file_test (fp, Glib::FILE_TEST_IS_DIR)) {
				jsfx_collect_includes (fp, depth - 1, watch);
			}
		}
	} catch (...) {
	}
}

void
JSFXPlugin::update_watch_list ()
{
	_watch.clear ();
	_watch[_path] = jsfx_mtime (_path);

	/* imports (.jsfx-inc) next to the effect (and in sub-folders such as
	 * "Dependencies/"), and at the top of the import root */
	jsfx_collect_includes (Glib::path_get_dirname (_path), 2, _watch);
	if (!_root.empty () && _root != Glib::path_get_dirname (_path)) {
		jsfx_collect_includes (_root, 0, _watch);
	}
}

bool
JSFXPlugin::source_changed () const
{
	for (std::map<string, int64_t>::const_iterator i = _watch.begin (); i != _watch.end (); ++i) {
		const int64_t m = jsfx_mtime (i->first);
		if (m >= 0 && m != i->second) {
			return true;
		}
	}
	return false;
}

bool
JSFXPlugin::reload ()
{
	/* compile outside of the lock, the running version keeps processing */
	string name, author;
	ysfx_t* nfx = compile_new (name, author);

	/* do not retry the same broken file every second */
	update_watch_list ();

	if (!nfx) {
		warning << string_compose (_("JSFX: '%1' has errors, keeping the running version"), _name) << endmsg;
		return false;
	}

	bool same_layout = ysfx_get_num_inputs (nfx) == _n_audio_in && ysfx_get_num_outputs (nfx) == _n_audio_out;
	if (same_layout) {
		std::vector<uint32_t> sl;
		for (uint32_t s = 0; s < ysfx_max_sliders; ++s) {
			if (ysfx_slider_exists (nfx, s)) {
				sl.push_back (s);
			}
		}
		same_layout = (sl == _sliders);
	}

	if (!same_layout) {
		warning << string_compose (_("JSFX: the pins or sliders of '%1' changed; remove and insert the plugin again to use the new version"), _name) << endmsg;
		ysfx_free (nfx);
		return false;
	}

	ysfx_t* old;
	{
		PBD::Mutex::Lock lm (_lock);
		if (ysfx_state_t* st = ysfx_save_state (_fx)) {
			ysfx_load_state (nfx, st);
			ysfx_state_free (st);
		}
		old  = _fx;
		_fx  = nfx;
	}
	ysfx_free (old);

	_name   = name;
	_author = author;
	apply_metadata ();

	for (uint32_t i = 0; i < _sliders.size (); ++i) {
		jsfx_describe_slider (_fx, _sliders[i], _desc[i]);
		_visible[i] = ysfx_slider_is_initially_visible (_fx, _sliders[i]);
		_values[i]  = (float) ysfx_slider_get_value (_fx, _sliders[i]);
		_dirty[i]   = false;
	}

	info << string_compose (_("JSFX: reloaded '%1'"), _name) << endmsg;
	return true;
}

void
JSFXPlugin::reload_changed_sources ()
{
	PBD::Mutex::Lock lm (_instances_lock);
	for (std::set<JSFXPlugin*>::const_iterator i = _instances.begin (); i != _instances.end (); ++i) {
		if ((*i)->_bad_output.exchange (false) && !(*i)->_bad_output_reported) {
			(*i)->_bad_output_reported = true;
			warning << string_compose (_("JSFX: '%1' produced invalid samples (inf/NaN); the affected blocks were muted"), (*i)->_name) << endmsg;
		}
		if ((*i)->source_changed ()) {
			bool ok = (*i)->reload ();
			(*i)->Reloaded (ok); /* EMIT SIGNAL */
		}
	}
}

/* ****************************************************************************/

string
JSFXPlugin::unique_id () const
{
	if (get_info ()) {
		return get_info ()->unique_id;
	}
	return _path;
}

const char*
JSFXPlugin::name () const
{
	return _name.c_str ();
}

const char*
JSFXPlugin::maker () const
{
	return _author.c_str ();
}

uint32_t
JSFXPlugin::parameter_count () const
{
	return _sliders.size ();
}

float
JSFXPlugin::default_value (uint32_t port)
{
	if (port >= _desc.size ()) {
		return 0;
	}
	return _desc[port].normal;
}

void
JSFXPlugin::set_parameter (uint32_t port, float val, sampleoffset_t when)
{
	if (port >= _sliders.size ()) {
		return;
	}
	if (_values[port].load () == val) {
		return;
	}
	_values[port] = val;
	_dirty[port]  = true;
	_any_dirty    = true;
	Plugin::set_parameter (port, val, when);
}

float
JSFXPlugin::get_parameter (uint32_t port) const
{
	if (port >= _sliders.size ()) {
		return 0;
	}
	return _values[port].load ();
}

int
JSFXPlugin::get_parameter_descriptor (uint32_t which, ParameterDescriptor& desc) const
{
	if (which >= _desc.size ()) {
		return -1;
	}
	desc = _desc[which];
	return 0;
}

uint32_t
JSFXPlugin::nth_parameter (uint32_t port, bool& ok) const
{
	ok = port < _sliders.size ();
	return ok ? port : 0;
}

std::string
JSFXPlugin::describe_parameter (Evoral::Parameter which)
{
	if (which.type () == PluginAutomation && which.id () < _desc.size ()) {
		/* sliders whose name starts with '-' are hidden in REAPER: they are
		 * not shown in the generic GUI (see parameter_is_visible ()), but
		 * they remain automatable. */
		return _desc[which.id ()].label;
	}
	return "??";
}

std::set<Evoral::Parameter>
JSFXPlugin::automatable () const
{
	std::set<Evoral::Parameter> rv;
	for (uint32_t i = 0; i < _sliders.size (); ++i) {
		rv.insert (rv.end (), Evoral::Parameter (PluginAutomation, 0, i));
	}
	return rv;
}

std::shared_ptr<ScalePoints>
JSFXPlugin::get_scale_points (uint32_t port) const
{
	if (port >= _desc.size ()) {
		return std::shared_ptr<ScalePoints> ();
	}
	return _desc[port].scale_points;
}

bool
JSFXPlugin::print_parameter (uint32_t port, std::string& rv) const
{
	if (port >= _desc.size () || !_desc[port].enumeration) {
		return false;
	}
	uint32_t e = (uint32_t) rintf (_values[port].load () - _desc[port].lower);
	const char* n = ysfx_slider_get_enum_name (_fx, _sliders[port], e);
	if (!n) {
		return false;
	}
	rv = n;
	return true;
}

void
JSFXPlugin::gfx_dim (uint32_t& w, uint32_t& h) const
{
	uint32_t dim[2] = { 0, 0 };
	ysfx_get_gfx_dim (_fx, dim);
	w = dim[0] > 0 ? dim[0] : 640;
	h = dim[1] > 0 ? dim[1] : 400;
}

void
JSFXPlugin::flush_slider_changes ()
{
	if (_bad_output.exchange (false) && !_bad_output_reported) {
		_bad_output_reported = true;
		warning << string_compose (_("JSFX: '%1' produced invalid samples (inf/NaN); the affected blocks were muted"), _name) << endmsg;
	}

	SliderChange c;
	while (_changes->read (&c, 1) == 1) {
		Plugin::parameter_changed_externally (c.param, c.value);
	}
}

/* ****************************************************************************/

samplecnt_t
JSFXPlugin::plugin_latency () const
{
	if (!_fx) {
		return 0;
	}
	samplecnt_t const l = rint (ysfx_get_pdc_delay (_fx));
	uint32_t const    f = _os_active;
	return f > 1 ? ArtesaOversampler::total_latency (f, std::max<samplecnt_t> (0, l)) : l;
}

bool
JSFXPlugin::can_oversample () const
{
	return _n_audio_in > 0 && _n_audio_out > 0;
}

bool
JSFXPlugin::apply_oversampling (uint32_t factor)
{
	std::unique_ptr<ArtesaOversampler> os;
	if (factor > 1) {
		os.reset (new ArtesaOversampler (factor, _n_audio_in, _n_audio_out, _block_size));
	}

	PBD::Mutex::Lock lm (_lock);
	ysfx_state_t* st = ysfx_save_state (_fx);
	ysfx_set_sample_rate (_fx, _sample_rate * factor);
	ysfx_set_block_size (_fx, _block_size * factor);
	ysfx_init (_fx);
	if (st) {
		ysfx_load_state (_fx, st);
		ysfx_state_free (st);
	}
	{
		/* a block of silence: @slider and @block may set pdc_delay for the new
		 * rate, and an export asks for the latency before anything is played */
		uint32_t const                  n  = _block_size * factor;
		std::vector<float>              silence (n, 0.f);
		std::vector<std::vector<float>> trash (_n_audio_out, silence);
		std::vector<float const*>       in (_n_audio_in, silence.data ());
		std::vector<float*>             out;
		for (auto& o : trash) {
			out.push_back (o.data ());
		}
		ysfx_process_float (_fx, in.data (), out.data (), _n_audio_in, _n_audio_out, n);
	}
	_os.swap (os);
	_os_active = factor;
	return true;
}

void
JSFXPlugin::activate ()
{
	const double sr = _engine.sample_rate ();
	if (sr != _sample_rate) {
		PBD::Mutex::Lock lm (_lock);
		_sample_rate = sr;
		ysfx_set_sample_rate (_fx, _sample_rate * _os_active);
		ysfx_init (_fx);
	}
	_os_reset = true;
}

int
JSFXPlugin::set_block_size (pframes_t nframes)
{
	if ((samplecnt_t) nframes != _block_size) {
		PBD::Mutex::Lock lm (_lock);
		_block_size = nframes;
		if (_os) {
			_os->set_block_size (_block_size);
		}
		ysfx_set_block_size (_fx, _block_size * _os_active);
		ysfx_init (_fx);
	}
	return 0;
}

int
JSFXPlugin::connect_and_run (BufferSet& bufs,
                             samplepos_t start, samplepos_t end, double speed,
                             ChanMapping const& in, ChanMapping const& out,
                             pframes_t nframes, samplecnt_t offset)
{
	Plugin::connect_and_run (bufs, start, end, speed, in, out, nframes, offset);

	PBD::Mutex::Lock lm (_lock, PBD::Mutex::TryLock);

	if (!lm.locked ()) {
		/* state is being changed in the GUI thread, output silence */
		for (uint32_t i = 0; i < _n_audio_out; ++i) {
			bool valid;
			uint32_t idx = out.get (DataType::AUDIO, i, &valid);
			if (valid) {
				bufs.get_audio (idx).silence (nframes, offset);
			}
		}
		return 0;
	}

	uint32_t const os = _os_active;
	if (_os_reset.exchange (false) && _os) {
		_os->reset ();
	}

	/* 1. parameter changes from Ardour */
	if (_any_dirty.exchange (false)) {
		for (uint32_t i = 0; i < _sliders.size (); ++i) {
			if (_dirty[i].exchange (false)) {
				ysfx_slider_set_value (_fx, _sliders[i], _values[i].load (), true);
			}
		}
	}

	/* 2. transport/time info */
	{
		using namespace Temporal;
		TempoMap::SharedPtr tmap (TempoMap::use ());
		const TempoMetric&  metric (tmap->metric_at (timepos_t (start)));

		ysfx_time_info_t ti;
		ti.tempo             = metric.tempo ().quarter_notes_per_minute ();
		ti.time_position     = start / (double) _sample_rate;
		ti.beat_position     = DoubleableBeats (metric.tempo ().quarters_at_sample (start)).to_double ();
		ti.time_signature[0] = metric.meter ().divisions_per_bar ();
		ti.time_signature[1] = metric.meter ().note_value ();
		if (_session.actively_recording ()) {
			ti.playback_state = ysfx_playback_recording;
		} else if (speed != 0) {
			ti.playback_state = ysfx_playback_playing;
		} else {
			ti.playback_state = ysfx_playback_stopped;
		}
		ysfx_set_time_info (_fx, &ti);
	}

	/* 3. MIDI input */
	bool         midi_in_valid;
	uint32_t     midi_in_idx = in.get (DataType::MIDI, 0, &midi_in_valid);
	if (midi_in_valid) {
		MidiBuffer& mb (bufs.get_midi (midi_in_idx));
		for (MidiBuffer::iterator m = mb.begin (); m != mb.end (); ++m) {
			const Evoral::Event<samplepos_t> ev (*m, false);
			if (ev.time () < offset || ev.time () >= offset + nframes) {
				continue;
			}
			ysfx_midi_event_t yev;
			yev.bus    = 0;
			yev.offset = (ev.time () - offset) * os;
			yev.size   = ev.size ();
			yev.data   = ev.buffer ();
			ysfx_send_midi (_fx, &yev);
		}
	}

	/* 4. audio */
	BufferSet& silent_bufs  = _session.get_silent_buffers (ChanCount (DataType::AUDIO, 1));
	BufferSet& scratch_bufs = _session.get_scratch_buffers (ChanCount (DataType::AUDIO, 1));

	for (uint32_t i = 0; i < _n_audio_in; ++i) {
		bool valid;
		uint32_t idx = in.get (DataType::AUDIO, i, &valid);
		_ins[i] = valid ? bufs.get_audio (idx).data (offset) : silent_bufs.get_audio (0).data (0);
	}
	for (uint32_t i = 0; i < _n_audio_out; ++i) {
		bool valid;
		uint32_t idx = out.get (DataType::AUDIO, i, &valid);
		_outs[i] = valid ? bufs.get_audio (idx).data (offset) : scratch_bufs.get_audio (0).data (0);
	}

	/* what the effect writes to; not where it has to go in the end, if it is oversampled */
	float**         fx_outs   = _os ? _os->outputs () : _outs.data ();
	pframes_t const fx_frames = nframes * os;

	if (_os) {
		if (nframes > _os->block_size ()) {
			_os->set_block_size (nframes); /* never, if set_block_size () was called as it should */
			fx_outs = _os->outputs ();
		}
		ysfx_process_float (_fx, _os->upsample (_ins.data (), nframes), fx_outs, _n_audio_in, _n_audio_out, fx_frames);
	} else {
		ysfx_process_float (_fx, _ins.data (), fx_outs, _n_audio_in, _n_audio_out, nframes);
	}

	/* safety: never pass inf/NaN on (it would hit the bus and the speakers
	 * at full scale). Bit test, since the build uses -ffast-math. */
	for (uint32_t i = 0; i < _n_audio_out; ++i) {
		float* d = fx_outs[i];
		for (pframes_t n = 0; n < fx_frames; ++n) {
			uint32_t u;
			memcpy (&u, &d[n], sizeof (u));
			if ((u & 0x7f800000u) == 0x7f800000u) {
				memset (d, 0, sizeof (float) * fx_frames);
				_bad_output = true;
				break;
			}
		}
	}

	if (_os) {
		_os->downsample (_outs.data (), nframes, std::max (0., rint (ysfx_get_pdc_delay (_fx))));
	}

	/* 5. MIDI output */
	bool     midi_out_valid;
	uint32_t midi_out_idx = out.get (DataType::MIDI, 0, &midi_out_valid);
	if (midi_out_valid) {
		MidiBuffer& mb (bufs.get_midi (midi_out_idx));
		mb.silence (nframes, offset);
		ysfx_midi_event_t yev;
		while (ysfx_receive_midi (_fx, &yev)) {
			if (yev.bus != 0 || yev.offset >= fx_frames) {
				continue;
			}
			Evoral::Event<samplepos_t> ev (Evoral::MIDI_EVENT, yev.offset / os + offset, yev.size, const_cast<uint8_t*> (yev.data), false);
			mb.insert_event (ev);
		}
	} else {
		ysfx_midi_event_t yev;
		while (ysfx_receive_midi (_fx, &yev)) { ; }
	}

	/* 6. slider changes made by the JSFX itself */
	for (uint8_t g = 0; g < ysfx_max_slider_groups; ++g) {
		uint64_t mask = ysfx_fetch_slider_changes (_fx, g) | ysfx_fetch_slider_automations (_fx, g);
		while (mask) {
			const int      bit = __builtin_ctzll (mask);
			const uint32_t s   = g * 64 + bit;
			mask &= mask - 1;
			std::map<uint32_t, uint32_t>::const_iterator p = _slider_to_param.find (s);
			if (p == _slider_to_param.end ()) {
				continue;
			}
			const float v = (float) ysfx_slider_get_value (_fx, s);
			_values[p->second] = v;
			SliderChange c = { p->second, v };
			if (_changes->write_space () > 0) {
				_changes->write (&c, 1);
			}
		}
	}

	return 0;
}

Plugin::IOPortDescription
JSFXPlugin::describe_io_port (DataType dt, bool input, uint32_t id) const
{
	if (dt == DataType::AUDIO) {
		const char* n = input ? ysfx_get_input_name (_fx, id) : ysfx_get_output_name (_fx, id);
		if (n && *n) {
			return IOPortDescription (n);
		}
	}
	return Plugin::describe_io_port (dt, input, id);
}

/* ****************************************************************************/

void
JSFXPlugin::add_state (XMLNode* root) const
{
	root->set_property (X_("path"), _path);

	PBD::Mutex::Lock lm (_lock);
	ysfx_state_t* st = ysfx_save_state (_fx);
	if (!st) {
		return;
	}

	XMLNode* sn = new XMLNode (X_("JSFXState"));
	for (uint32_t i = 0; i < st->slider_count; ++i) {
		XMLNode* c = new XMLNode (X_("Slider"));
		c->set_property (X_("index"), st->sliders[i].index);
		c->set_property (X_("value"), (double) st->sliders[i].value);
		sn->add_child_nocopy (*c);
	}
	if (st->data_size > 0) {
		gchar*   b64 = g_base64_encode ((const guchar*) st->data, st->data_size);
		XMLNode* d   = new XMLNode (X_("Serialize"));
		d->add_content (b64);
		g_free (b64);
		sn->add_child_nocopy (*d);
	}
	root->add_child_nocopy (*sn);
	ysfx_state_free (st);
}

int
JSFXPlugin::set_state (const XMLNode& node, int version)
{
	restore_oversampling (node);

	XMLNode const* sn = node.child (X_("JSFXState"));
	if (!sn) {
		if (XMLNode const* jn = node.child (state_node_name ().c_str ())) {
			sn = jn->child (X_("JSFXState"));
		}
	}

	if (sn) {
		std::vector<ysfx_state_slider_t> sliders;
		std::string                      data;

		for (XMLNodeConstIterator i = sn->children ().begin (); i != sn->children ().end (); ++i) {
			if ((*i)->name () == X_("Slider")) {
				ysfx_state_slider_t s;
				double              v;
				if ((*i)->get_property (X_("index"), s.index) && (*i)->get_property (X_("value"), v)) {
					s.value = v;
					sliders.push_back (s);
				}
			} else if ((*i)->name () == X_("Serialize")) {
				gsize   size = 0;
				guchar* buf  = g_base64_decode ((*i)->child_content ().c_str (), &size);
				if (buf) {
					data.assign ((const char*) buf, size);
					g_free (buf);
				}
			}
		}

		ysfx_state_t st;
		st.sliders      = sliders.empty () ? 0 : &sliders[0];
		st.slider_count = sliders.size ();
		st.data         = data.empty () ? 0 : (uint8_t*) &data[0];
		st.data_size    = data.size ();

		PBD::Mutex::Lock lm (_lock);
		ysfx_load_state (_fx, &st);
		for (uint32_t i = 0; i < _sliders.size (); ++i) {
			_values[i] = (float) ysfx_slider_get_value (_fx, _sliders[i]);
			_dirty[i]  = false;
		}
	}

	return Plugin::set_state (node, version);
}

/* ****************************************************************************/

std::string
JSFXPlugin::user_bank_path () const
{
	string id = unique_id ();
	replace_all (id, "/", "_");
	replace_all (id, "\\", "_");
	replace_all (id, ":", "_");
	string dir = Glib::build_filename (ARDOUR::user_config_directory (), X_("presets"), X_("jsfx"));
	g_mkdir_with_parents (dir.c_str (), 0755);
	return Glib::build_filename (dir, id + ".rpl");
}

void
JSFXPlugin::find_presets ()
{
	/* factory presets: the .rpl bank next to the JSFX (REAPER format) */
	const char* bp = ysfx_get_bank_path (_fx);
	if (bp && *bp) {
		if (ysfx_bank_t* bank = ysfx_load_bank (bp)) {
			for (uint32_t i = 0; i < bank->preset_count; ++i) {
				string        uri = string_compose (X_("jsfx-factory:%1"), bank->presets[i].name);
				PresetRecord  r (uri, bank->presets[i].name, false);
				_presets.insert (make_pair (r.uri, r));
			}
			ysfx_bank_free (bank);
		}
	}

	/* user presets */
	if (ysfx_bank_t* bank = ysfx_load_bank (user_bank_path ().c_str ())) {
		for (uint32_t i = 0; i < bank->preset_count; ++i) {
			string       uri = string_compose (X_("jsfx-user:%1"), bank->presets[i].name);
			PresetRecord r (uri, bank->presets[i].name, true);
			_presets.insert (make_pair (r.uri, r));
		}
		ysfx_bank_free (bank);
	}
}

bool
JSFXPlugin::load_preset (PresetRecord r)
{
	string path;
	string name;
	if (r.uri.find (X_("jsfx-factory:")) == 0) {
		const char* bp = ysfx_get_bank_path (_fx);
		path = bp ? bp : "";
		name = r.uri.substr (13);
	} else if (r.uri.find (X_("jsfx-user:")) == 0) {
		path = user_bank_path ();
		name = r.uri.substr (10);
	} else {
		return false;
	}

	ysfx_bank_t* bank = path.empty () ? 0 : ysfx_load_bank (path.c_str ());
	if (!bank) {
		return false;
	}

	bool     ok    = false;
	uint32_t found = ysfx_preset_exists (bank, name.c_str ());
	if (found > 0) {
		PBD::Mutex::Lock lm (_lock);
		ok = ysfx_load_state (_fx, bank->presets[found - 1].state);
		for (uint32_t i = 0; i < _sliders.size (); ++i) {
			_values[i] = (float) ysfx_slider_get_value (_fx, _sliders[i]);
			_dirty[i]  = false;
		}
	}
	ysfx_bank_free (bank);

	if (!ok) {
		return false;
	}

	for (uint32_t i = 0; i < _sliders.size (); ++i) {
		PresetPortSetValue (i, _values[i].load ()); /* EMIT SIGNAL */
	}
	return Plugin::load_preset (r);
}

std::string
JSFXPlugin::do_save_preset (std::string name)
{
	ysfx_state_t* st;
	{
		PBD::Mutex::Lock lm (_lock);
		st = ysfx_save_state (_fx);
	}
	if (!st) {
		return "";
	}

	const string path = user_bank_path ();
	ysfx_bank_t* bank = ysfx_load_bank (path.c_str ());
	if (!bank) {
		bank = ysfx_create_empty_bank (_name.c_str ());
	}
	ysfx_bank_t* nb = ysfx_add_preset_to_bank (bank, name.c_str (), st); /* takes ownership of st */
	ysfx_bank_free (bank);
	bool ok = ysfx_save_bank (path.c_str (), nb);
	ysfx_bank_free (nb);

	return ok ? string_compose (X_("jsfx-user:%1"), name) : "";
}

void
JSFXPlugin::do_remove_preset (std::string name)
{
	const string path = user_bank_path ();
	ysfx_bank_t* bank = ysfx_load_bank (path.c_str ());
	if (!bank) {
		return;
	}
	ysfx_bank_t* nb = ysfx_delete_preset_from_bank (bank, name.c_str ());
	ysfx_bank_free (bank);
	ysfx_save_bank (path.c_str (), nb);
	ysfx_bank_free (nb);
}

/* ****************************************************************************/

JSFXPluginInfo::JSFXPluginInfo ()
{
	type = ARDOUR::JSFX;
}

PluginPtr
JSFXPluginInfo::load (Session& session)
{
	try {
		PluginPtr plugin (new JSFXPlugin (session.engine (), session, path, root));
		plugin->set_info (PluginInfoPtr (new JSFXPluginInfo (*this)));
		return plugin;
	} catch (failed_constructor&) {
		;
	}
	return PluginPtr ();
}

std::vector<Plugin::PresetRecord>
JSFXPluginInfo::get_presets (bool user_only) const
{
	std::vector<Plugin::PresetRecord> p;
	/* presets are only known once the plugin is instantiated
	 * (bank files are next to the JSFX and in the user config dir) */
	return p;
}

std::string
JSFXPluginInfo::search_path ()
{
	std::string p = Config->get_plugin_path_jsfx ();
	if (p.empty () || p == X_("@default@")) {
		p  = Glib::build_filename (ARDOUR::user_config_directory (), X_("jsfx"));
		p += G_SEARCHPATH_SEPARATOR_S;
		p += Glib::build_filename (Glib::get_user_config_dir (), X_("REAPER"), X_("Effects"));
		p += G_SEARCHPATH_SEPARATOR_S;
		p += Glib::build_filename (ARDOUR::ardour_data_search_path ().front (), X_("jsfx"));
	}
	return p;
}

static bool
jsfx_looks_like_jsfx (std::string const& path)
{
	/* skip known non-JSFX files quickly */
	const std::string base = Glib::path_get_basename (path);
	if (base.empty () || base[0] == '.') {
		return false;
	}
	const std::string::size_type dot = base.rfind ('.');
	if (dot != std::string::npos) {
		std::string ext = base.substr (dot + 1);
		for (auto& c : ext) { c = g_ascii_tolower (c); }
		if (ext != "jsfx" && ext != "txt" && ext != "eel") {
			return false; /* .jsfx-inc, .rpl, images, data, ... */
		}
	}

	GStatBuf sb;
	if (g_stat (path.c_str (), &sb) != 0 || sb.st_size == 0 || sb.st_size > 8 * 1024 * 1024) {
		return false;
	}

	/* a JSFX must contain a desc: line near the top */
	std::ifstream f (path.c_str ());
	if (!f) {
		return false;
	}
	std::string line;
	for (int n = 0; n < 200 && std::getline (f, line); ++n) {
		size_t p = line.find_first_not_of (" \t");
		if (p != std::string::npos && line.compare (p, 5, "desc:") == 0) {
			return true;
		}
		if (p != std::string::npos && line.compare (p, 1, "@") == 0) {
			return false;
		}
	}
	return false;
}

std::shared_ptr<JSFXPluginInfo>
JSFXPluginInfo::scan (std::string const& path, std::string const& root)
{
	if (!jsfx_looks_like_jsfx (path)) {
		return std::shared_ptr<JSFXPluginInfo> ();
	}

	ysfx_config_t* config = jsfx_new_config (path, root);
	ysfx_t*        fx     = ysfx_new (config);
	ysfx_config_free (config);

	std::shared_ptr<JSFXPluginInfo> info;

	if (ysfx_load_file (fx, path.c_str (), ysfx_load_ignoring_imports)) {
		info.reset (new JSFXPluginInfo);

		const char* n = ysfx_get_name (fx);
		info->name    = (n && *n) ? n : Glib::path_get_basename (path);
		const char* a = ysfx_get_author (fx);
		info->creator = (a && *a) ? a : "JSFX";
		info->path    = path;
		info->root    = root;

		/* portable id: path relative to the search root, like REAPER */
		std::string rel = path;
		if (!root.empty () && path.compare (0, root.size (), root) == 0) {
			rel = path.substr (root.size ());
			while (!rel.empty () && (rel[0] == '/' || rel[0] == '\\')) {
				rel = rel.substr (1);
			}
		}
		info->unique_id = rel;

		const uint32_t nin  = ysfx_get_num_inputs (fx);
		const uint32_t nout = ysfx_get_num_outputs (fx);
		info->n_inputs  = ChanCount (DataType::AUDIO, nin);
		info->n_outputs = ChanCount (DataType::AUDIO, nout);
		/* every JSFX can receive and send MIDI */
		info->n_inputs.set (DataType::MIDI, 1);
		info->n_outputs.set (DataType::MIDI, 1);

		const char* tags[4];
		uint32_t    nt = ysfx_get_tags (fx, tags, 4);
		if (nin == 0 && nout > 0) {
			info->category = X_("Instrument");
		} else if (nt > 0 && tags[0]) {
			std::string c = tags[0];
			if (!c.empty ()) {
				c[0] = g_ascii_toupper (c[0]);
			}
			info->category = c;
		} else {
			info->category = X_("JSFX");
		}
	}

	ysfx_free (fx);
	return info;
}
