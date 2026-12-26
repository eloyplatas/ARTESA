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

#include <algorithm>
#include <cmath>
#include <cstring>

#include <glib.h>
#include <glib/gstdio.h>
#include <sndfile.h>

#include <glibmm/fileutils.h>
#include <glibmm/miscutils.h>

#include "pbd/compose.h"
#include "pbd/error.h"
#include "pbd/failed_constructor.h"
#include "pbd/file_utils.h"
#include "pbd/natsort.h"
#include "pbd/pthread_utils.h"
#include "pbd/xml++.h"

#include "ardour/artesa_ir_plugin.h"
#include "ardour/audio_buffer.h"
#include "ardour/buffer_set.h"
#include "ardour/dB.h"
#include "ardour/filesystem_paths.h"
#include "ardour/session.h"
#include "ardour/utils.h"

#include "pbd/i18n.h"

using namespace ARDOUR;
using namespace ARDOUR::ArtesaIR;
using namespace PBD;

/* the end of the ranges of the filters means "off" */
static const float LowCutOff  = 20.f;
static const float HighCutOff = 20000.f;

static const char* const irs_dir_name = X_("irs");

const char*
ArtesaIRPlugin::kind_id (Kind k)
{
	return k == Pantalla ? "artesa:pantalla" : "artesa:reverb-ir";
}

const char*
ArtesaIRPlugin::kind_name (Kind k)
{
	return k == Pantalla ? "Pantalla" : "Reverb IR";
}

ArtesaIRPlugin::ArtesaIRPlugin (AudioEngine& engine, Session& session, Kind kind)
	: Plugin (engine, session)
	, _kind (kind)
	, _n_in (0)
	, _n_out (0)
	, _pending (0)
	, _retired (32)
	, _clear_request (false)
	, _tail (0)
	, _cur (0)
	, _next (0)
	, _fade_pos (0)
	, _fade_len (1)
	, _ran (false)
	, _hp_freq (0)
	, _lp_freq (0)
	, _wake ("artesa-ir", 0)
	, _rebuild (false)
	, _quit (false)
{
	init ();
}

ArtesaIRPlugin::ArtesaIRPlugin (const ArtesaIRPlugin& other)
	: Plugin (other)
	, _kind (other._kind)
	, _n_in (0)
	, _n_out (0)
	, _pending (0)
	, _retired (32)
	, _clear_request (false)
	, _tail (0)
	, _cur (0)
	, _next (0)
	, _fade_pos (0)
	, _fade_len (1)
	, _ran (false)
	, _hp_freq (0)
	, _lp_freq (0)
	, _wake ("artesa-ir", 0)
	, _rebuild (false)
	, _quit (false)
{
	init ();

	for (uint32_t i = 0; i < _desc.size (); ++i) {
		_values[i] = other._values[i].load ();
	}
	PBD::Mutex::Lock lm (other._slot_lock);
	for (uint32_t s = 0; s < n_slots; ++s) {
		_slot[s] = other._slot[s];
	}
}

ArtesaIRPlugin::~ArtesaIRPlugin ()
{
	_quit = true;
	_wake.signal ();
	if (_worker.joinable ()) {
		_worker.join ();
	}
	drain ();
	delete _pending.exchange (0);
	delete _next;
	delete _cur;
}

void
ArtesaIRPlugin::init ()
{
	if (_kind == Pantalla) {
		_desc.resize (N_PantallaParameters);
		_symbol.resize (N_PantallaParameters);
		for (uint32_t m = 0; m < 2; ++m) {
			const std::string l = m == 0 ? _("Mic A") : _("Mic B");
			const std::string s = m == 0 ? "a_" : "b_";
			describe (mic_parameter (m, MicLevel), s + "level", l + " " + _("Level"), -30, 12, 0, "%.1f dB");
			describe (mic_parameter (m, MicPan), s + "pan", l + " " + _("Pan"), -100, 100, 0, "%.0f");
			describe (mic_parameter (m, MicDelay), s + "delay", l + " " + _("Delay"), 0, 10, 0, "%.3f ms");
			describe_toggle (mic_parameter (m, MicInvert), s + "invert", l + " " + _("Invert Phase"), false);
			describe_toggle (mic_parameter (m, MicMute), s + "mute", l + " " + _("Mute"), false);
			describe_toggle (mic_parameter (m, MicSolo), s + "solo", l + " " + _("Solo"), false);
		}
		describe (PantallaLowCut, "low_cut", _("Low Cut"), LowCutOff, 500, LowCutOff, "%.0f Hz", true);
		describe (PantallaHighCut, "high_cut", _("High Cut"), 1000, HighCutOff, HighCutOff, "%.0f Hz", true);
		describe (PantallaOutput, "output", _("Output"), -24, 24, 0, "%.1f dB");
		describe_toggle (PantallaMatch, "match", _("Match IR Levels"), true);
	} else {
		_desc.resize (N_ReverbParameters);
		_symbol.resize (N_ReverbParameters);
		describe (ReverbMix, "mix", _("Dry/Wet"), 0, 100, 30, "%.0f %%");
		describe (ReverbPreDelay, "predelay", _("Pre-Delay"), 0, 500, 0, "%.1f ms");
		describe (ReverbWidth, "width", _("Width"), 0, 200, 100, "%.0f %%");
		describe (ReverbLowCut, "low_cut", _("Low Cut"), LowCutOff, 1000, LowCutOff, "%.0f Hz", true);
		describe (ReverbHighCut, "high_cut", _("High Cut"), 1000, HighCutOff, HighCutOff, "%.0f Hz", true);
		describe (ReverbWet, "wet", _("Reverb Level"), -30, 12, 0, "%.1f dB");
		describe (ReverbOutput, "output", _("Output"), -24, 24, 0, "%.1f dB");
		describe (ReverbStart, "start", _("Start"), 0, 500, 0, "%.1f ms");
		describe (ReverbLength, "length", _("Length"), 1, 100, 100, "%.0f %%");
		describe (ReverbFade, "fade", _("Fade Out"), 0, 100, 0, "%.0f %%");
		describe_toggle (ReverbReverse, "reverse", _("Reverse"), false);
		describe_toggle (ReverbMatch, "match", _("Match IR Levels"), true);
	}

	_values.reset (new std::atomic<float>[_desc.size ()]);
	for (uint32_t i = 0; i < _desc.size (); ++i) {
		_values[i] = _desc[i].normal;
	}

	for (uint32_t s = 0; s < n_slots; ++s) {
		ParameterDescriptor d;
		d.key      = s;
		d.datatype = Variant::PATH;
		if (_kind == Pantalla) {
			d.label = s == 0 ? _("Mic A IR") : _("Mic B IR");
		} else {
			d.label = s == 0 ? _("IR") : _("IR of the Right Input");
		}
		_properties[s] = d;
	}

	_output_configs.insert (1);
	_output_configs.insert (2);

	const double sr = sample_rate ();
	for (uint32_t i = 0; i < 4; ++i) {
		_delay[i].resize (ceil ((_kind == Pantalla ? .010 : .500) * sr) + 1);
		_buf_wet[i].resize (chunk);
		_buf_old[i].resize (chunk);
	}
	for (uint32_t i = 0; i < 2; ++i) {
		_buf_in[i].resize (chunk);
		_buf_out[i].resize (chunk);
	}
	_fade_len = std::max<uint32_t> (chunk, (_kind == Pantalla ? .020 : .080) * sr);

	_worker = std::thread (&ArtesaIRPlugin::worker, this);
}

double
ArtesaIRPlugin::sample_rate () const
{
	return _session.nominal_sample_rate ();
}

/* ****************************************************************************
 * parameters
 */

void
ArtesaIRPlugin::describe (uint32_t p, std::string const& symbol, std::string const& label, float lower, float upper, float normal, std::string const& fmt, bool logarithmic)
{
	ParameterDescriptor d;
	d.label       = label;
	d.lower       = lower;
	d.upper       = upper;
	d.normal      = normal;
	d.print_fmt   = fmt;
	d.logarithmic = logarithmic;
	d.update_steps ();
	_desc[p]   = d;
	_symbol[p] = symbol;
}

void
ArtesaIRPlugin::describe_toggle (uint32_t p, std::string const& symbol, std::string const& label, bool normal)
{
	ParameterDescriptor d;
	d.label   = label;
	d.lower   = 0;
	d.upper   = 1;
	d.normal  = normal ? 1 : 0;
	d.toggled = true;
	d.update_steps ();
	_desc[p]   = d;
	_symbol[p] = symbol;
}

bool
ArtesaIRPlugin::parameter_shapes_ir (uint32_t p) const
{
	return _kind == Pantalla ? p == PantallaMatch : p >= ReverbStart;
}

std::string
ArtesaIRPlugin::get_docs () const
{
	if (_kind == Pantalla) {
		return _("Speaker cabinet for guitar and bass, from impulse responses. Two microphones with level, pan, phase and a delay to align them. No latency.");
	}
	return _("Convolution reverb. Impulse responses in mono, stereo or true stereo (one file with four channels, or two stereo files). No latency.");
}

std::string
ArtesaIRPlugin::get_parameter_docs (uint32_t p) const
{
	if (_kind == Pantalla) {
		if (p == PantallaMatch) {
			return _("Bring every impulse response to the same loudness. Off: the levels in the files.");
		}
		if (p < 2 * N_MicParameters) {
			switch (p % N_MicParameters) {
				case MicDelay:
					return _("Moves this microphone back in time: 1 ms is 34 cm.");
				case MicInvert:
					return _("Inverts the polarity of this microphone.");
				default:
					break;
			}
		}
		return "";
	}
	switch (p) {
		case ReverbMix:
			return _("0 %: dry only. 50 %: both at full level. 100 %: reverb only, for a bus.");
		case ReverbStart:
			return _("Leave out the beginning of the impulse response.");
		case ReverbLength:
			return _("How much of the impulse response is used.");
		case ReverbFade:
			return _("How much of the length is a fade out.");
		case ReverbMatch:
			return _("Bring every impulse response to the same loudness. Off: the levels in the files.");
		default:
			break;
	}
	return "";
}

float
ArtesaIRPlugin::default_value (uint32_t port)
{
	return port < _desc.size () ? _desc[port].normal : 0;
}

void
ArtesaIRPlugin::set_parameter (uint32_t port, float val, sampleoffset_t when)
{
	if (port >= _desc.size ()) {
		return;
	}
	/* also false for NaN */
	if (!(val >= _desc[port].lower)) {
		val = _desc[port].lower;
	}
	val = std::min (val, _desc[port].upper);

	if (_values[port].exchange (val) == val) {
		return;
	}
	if (parameter_shapes_ir (port)) {
		_rebuild = true;
		_wake.signal ();
	}
	Plugin::set_parameter (port, val, when);
}

float
ArtesaIRPlugin::get_parameter (uint32_t port) const
{
	return port < _desc.size () ? _values[port].load () : 0;
}

int
ArtesaIRPlugin::get_parameter_descriptor (uint32_t which, ParameterDescriptor& desc) const
{
	if (which >= _desc.size ()) {
		return -1;
	}
	desc = _desc[which];
	return 0;
}

uint32_t
ArtesaIRPlugin::nth_parameter (uint32_t port, bool& ok) const
{
	ok = port < _desc.size ();
	return ok ? port : 0;
}

std::string
ArtesaIRPlugin::describe_parameter (Evoral::Parameter which)
{
	if (which.type () == PluginAutomation && which.id () < _desc.size ()) {
		return _desc[which.id ()].label;
	}
	if (which.type () == PluginPropertyAutomation && _properties.find (which.id ()) != _properties.end ()) {
		return _properties[which.id ()].label;
	}
	return "??";
}

std::set<Evoral::Parameter>
ArtesaIRPlugin::automatable () const
{
	std::set<Evoral::Parameter> rv;
	for (uint32_t i = 0; i < _desc.size (); ++i) {
		if (!parameter_shapes_ir (i)) {
			rv.insert (rv.end (), Evoral::Parameter (PluginAutomation, 0, i));
		}
	}
	return rv;
}

bool
ArtesaIRPlugin::print_parameter (uint32_t p, std::string& rv) const
{
	if (p >= _desc.size ()) {
		return false;
	}
	const float v = _values[p].load ();
	char        buf[64];

	const uint32_t low  = _kind == Pantalla ? (uint32_t) PantallaLowCut : (uint32_t) ReverbLowCut;
	const uint32_t high = _kind == Pantalla ? (uint32_t) PantallaHighCut : (uint32_t) ReverbHighCut;

	if ((p == low && v <= LowCutOff) || (p == high && v >= HighCutOff)) {
		rv = _("Off");
		return true;
	}
	if (p == high && v >= 1000) {
		snprintf (buf, sizeof (buf), "%.1f kHz", v / 1000.f);
		rv = buf;
		return true;
	}
	if (_kind == Pantalla && p < 2 * N_MicParameters && p % N_MicParameters == MicPan) {
		const int i = rintf (v);
		if (i == 0) {
			rv = _("Center");
		} else {
			snprintf (buf, sizeof (buf), "%s %d", i < 0 ? "L" : "R", abs (i));
			rv = buf;
		}
		return true;
	}
	return false;
}

/* ****************************************************************************
 * properties
 */

const Plugin::PropertyDescriptors&
ArtesaIRPlugin::get_supported_properties (bool readonly) const
{
	static const PropertyDescriptors nothing;
	return readonly ? nothing : _properties;
}

const ParameterDescriptor&
ArtesaIRPlugin::get_property_descriptor (uint32_t id) const
{
	static const ParameterDescriptor nothing;
	PropertyDescriptors::const_iterator i = _properties.find (id);
	return i == _properties.end () ? nothing : i->second;
}

void
ArtesaIRPlugin::set_property (uint32_t key, const Variant& value)
{
	if (key >= n_slots || value.type () != Variant::PATH) {
		return;
	}
	if (value.get_path ().empty ()) {
		clear_ir (key);
		return;
	}
	std::string err;
	if (!load_ir (key, value.get_path (), err)) {
		error << string_compose (_("%1: cannot load \"%2\": %3"), name (), value.get_path (), err) << endmsg;
	}
}

Variant
ArtesaIRPlugin::get_property_value (uint32_t key) const
{
	if (key >= n_slots) {
		return Variant ();
	}
	return Variant (Variant::PATH, ir_info (key).path);
}

void
ArtesaIRPlugin::announce_property_values ()
{
	for (uint32_t s = 0; s < n_slots; ++s) {
		PropertyChanged (s, get_property_value (s)); /* EMIT SIGNAL */
	}
}

/* ****************************************************************************
 * impulse responses
 */

std::string
ArtesaIRPlugin::file_in_use (Slot const& s)
{
	if (!s.session_path.empty () && Glib::file_test (s.session_path, Glib::FILE_TEST_IS_REGULAR)) {
		return s.session_path;
	}
	return s.origin;
}

ArtesaIRPlugin::IRInfo
ArtesaIRPlugin::ir_info (uint32_t slot) const
{
	IRInfo rv;
	rv.loaded = rv.missing = false;
	rv.channels            = 0;
	rv.seconds = rv.file_sample_rate = 0;
	if (slot >= n_slots) {
		return rv;
	}

	PBD::Mutex::Lock lm (_slot_lock);
	Slot const&      s = _slot[slot];
	rv.loaded          = (bool) s.data;
	rv.missing         = !s.data && !s.name.empty ();
	rv.name            = s.name;
	rv.origin          = s.origin;
	rv.path            = file_in_use (s);
	if (s.data) {
		rv.channels         = s.data->channels.size ();
		rv.seconds          = s.data->length () / s.data->sample_rate;
		rv.file_sample_rate = s.data->file_sample_rate;
	}
	return rv;
}

std::shared_ptr<IRData const>
ArtesaIRPlugin::ir_data (uint32_t slot) const
{
	if (slot >= n_slots) {
		return std::shared_ptr<IRData const> ();
	}
	PBD::Mutex::Lock lm (_slot_lock);
	return _slot[slot].data;
}

bool
ArtesaIRPlugin::load_ir (uint32_t slot, std::string const& path, std::string& err)
{
	if (slot >= n_slots) {
		err = _("there is no such slot");
		return false;
	}
	std::shared_ptr<IRData> d = IRData::load (path, sample_rate (), max_seconds (), err);
	if (!d) {
		return false;
	}
	{
		PBD::Mutex::Lock lm (_slot_lock);
		Slot&            s = _slot[slot];
		s                  = Slot ();
		s.data             = d;
		s.name             = Glib::path_get_basename (path);
		s.origin           = path;
		s.hash             = d->hash;
	}
	rebuild_now ();
	state_changed ();
	PropertyChanged (slot, Variant (Variant::PATH, path)); /* EMIT SIGNAL */
	IRChanged ();                                          /* EMIT SIGNAL */
	return true;
}

void
ArtesaIRPlugin::clear_ir (uint32_t slot)
{
	if (slot >= n_slots) {
		return;
	}
	{
		PBD::Mutex::Lock lm (_slot_lock);
		if (!_slot[slot].data && _slot[slot].name.empty ()) {
			return;
		}
		_slot[slot] = Slot ();
	}
	rebuild_now ();
	state_changed ();
	PropertyChanged (slot, Variant (Variant::PATH, "")); /* EMIT SIGNAL */
	IRChanged ();                                        /* EMIT SIGNAL */
}

static bool
is_ir_file (std::string const& name)
{
	static const char* const ext[] = { ".wav", ".wave", ".aif", ".aiff", ".aifc", ".flac", ".caf", ".w64", ".rf64", ".ogg", 0 };
	if (name.empty () || name[0] == '.') {
		return false;
	}
	const std::string::size_type dot = name.rfind ('.');
	if (dot == std::string::npos) {
		return false;
	}
	for (int i = 0; ext[i]; ++i) {
		if (0 == g_ascii_strcasecmp (name.c_str () + dot, ext[i])) {
			return true;
		}
	}
	return false;
}

bool
ArtesaIRPlugin::step_ir (uint32_t slot, int direction, std::string& err)
{
	const IRInfo i = ir_info (slot);
	if (i.name.empty ()) {
		err = _("load an impulse response first");
		return false;
	}

	std::vector<std::string> names;
	const std::string        dir = Glib::path_get_dirname (i.origin);
	try {
		Glib::Dir d (dir);
		for (Glib::DirIterator f = d.begin (); f != d.end (); ++f) {
			if (is_ir_file (*f)) {
				names.push_back (*f);
			}
		}
	} catch (Glib::FileError const&) {
		err = string_compose (_("the folder \"%1\" cannot be read"), dir);
		return false;
	}
	if (names.empty ()) {
		err = string_compose (_("there are no impulse responses in \"%1\""), dir);
		return false;
	}

	std::sort (names.begin (), names.end (), [] (std::string const& a, std::string const& b) { return PBD::naturally_less (a.c_str (), b.c_str ()); });
	const std::string cur = Glib::path_get_basename (i.origin);
	const int         n   = names.size ();
	int               p   = std::find (names.begin (), names.end (), cur) - names.begin ();
	if (p == n) {
		p = direction > 0 ? -1 : n;
	}

	/* skip files that cannot be used */
	for (int k = 0; k < n; ++k) {
		p = (p + (direction > 0 ? 1 : n - 1)) % n;
		if (names[p] == cur && n > 1) {
			break;
		}
		if (load_ir (slot, Glib::build_filename (dir, names[p]), err)) {
			return true;
		}
	}
	if (err.empty ()) {
		err = _("there is no other impulse response in this folder");
	}
	return false;
}

Alignment
ArtesaIRPlugin::find_alignment () const
{
	std::shared_ptr<IRData const> a = ir_data (0);
	std::shared_ptr<IRData const> b = ir_data (1);
	if (!a || !b) {
		Alignment none = { false, 0, 0, false };
		return none;
	}
	return ArtesaIR::align (a->channels[0], b->channels[0], sample_rate (), _desc[MicDelay].upper / 1000.);
}

void
ArtesaIRPlugin::shape (std::vector<float>& ir) const
{
	const double sr    = sample_rate ();
	const size_t start = std::min<size_t> (ir.size () - 1, rint (value (ReverbStart) * sr / 1000.));
	ir.erase (ir.begin (), ir.begin () + start);

	const size_t len = std::max<size_t> (1, rint (ir.size () * (double) value (ReverbLength) / 100.));
	const bool   cut = len < ir.size ();
	ir.resize (len);

	/* a cut always ends in a short fade, there would be a click otherwise */
	size_t fade = rint (len * (double) value (ReverbFade) / 100.);
	if (cut) {
		fade = std::max<size_t> (fade, .005 * sr);
	}
	fade = std::min (fade, len);
	for (size_t i = 0; i < fade; ++i) {
		const float g = cosf (.5 * M_PI * (i + 1) / (fade + 1));
		ir[len - fade + i] *= g * g;
	}

	if (value (ReverbReverse) > .5f) {
		std::reverse (ir.begin (), ir.end ());
	}
}

void
ArtesaIRPlugin::shaped_response (std::vector<float>& rv, uint32_t channel) const
{
	std::shared_ptr<IRData const> d = ir_data (0);
	if (!d) {
		d = ir_data (1);
	}
	rv.clear ();
	if (!d) {
		return;
	}
	rv = d->channels[std::min<uint32_t> (channel, d->channels.size () - 1)];
	if (_kind == Reverb) {
		shape (rv);
	}
}

float
ArtesaIRPlugin::match_gain (uint32_t slot) const
{
	if (value (_kind == Pantalla ? (uint32_t) PantallaMatch : (uint32_t) ReverbMatch) < .5f) {
		return 1.f;
	}
	std::shared_ptr<IRData const> d = ir_data (slot);
	if (!d) {
		return 1.f;
	}
	std::vector<std::vector<float> const*> v;
	v.push_back (&d->channels[0]);
	return loudness_gain (v, sample_rate ());
}

/* ****************************************************************************
 * kernels
 */

/** Prepare what the audio thread needs, from the slots and parameters as they
 *  are now. The caller holds _build_lock. */
ArtesaIRPlugin::Kernel*
ArtesaIRPlugin::build () const
{
	std::unique_ptr<Kernel> k (new Kernel);
	if (_n_in == 0 || _n_out == 0) {
		return k.release ();
	}

	std::shared_ptr<IRData const> d[n_slots] = { ir_data (0), ir_data (1) };
	if (!d[0] && !d[1]) {
		return k.release ();
	}

	std::vector<Path> paths;
	const uint32_t    block = _session.get_block_size ();

	if (_kind == Pantalla) {
		const bool match = value (PantallaMatch) > .5f;
		for (uint32_t m = 0; m < n_slots; ++m) {
			if (!d[m]) {
				continue;
			}
			/* a microphone is one channel */
			std::vector<float> ir = d[m]->channels[0];
			const size_t       n  = ir.size ();
			if (n >= (size_t) floor (max_seconds () * sample_rate ())) {
				/* a longer file, cut */
				const size_t f = std::min<size_t> (n, .050 * sample_rate ());
				for (size_t i = 0; i < f; ++i) {
					ir[n - 1 - i] *= (float) i / f;
				}
			}
			if (match) {
				std::vector<std::vector<float> const*> v (1, &ir);
				const float g = loudness_gain (v, sample_rate ());
				for (float& s : ir) {
					s *= g;
				}
			}
			for (uint32_t c = 0; c < _n_in; ++c) {
				Path p;
				p.in  = c;
				p.out = 2 * c + m;
				p.ir  = ir;
				paths.push_back (p);
			}
		}
	} else {
		/* responses from inputs L, R to outputs L, R: LL LR RL RR */
		std::vector<float> const* m[4] = { 0, 0, 0, 0 };

		std::shared_ptr<IRData const> l = d[0] ? d[0] : d[1];
		std::shared_ptr<IRData const> r = d[0] ? d[1] : std::shared_ptr<IRData const> ();

		const uint32_t nl = l->channels.size ();
		if (nl >= 4) {
			for (uint32_t i = 0; i < 4; ++i) {
				m[i] = &l->channels[i];
			}
		} else if (r) {
			m[0] = &l->channels[0];
			m[1] = &l->channels[nl > 1 ? 1 : 0];
			m[2] = &r->channels[0];
			m[3] = &r->channels[r->channels.size () > 1 ? 1 : 0];
		} else {
			m[0] = &l->channels[0];
			m[3] = &l->channels[nl > 1 ? 1 : 0];
		}

		std::vector<float> ir[4];
		for (uint32_t i = 0; i < 4; ++i) {
			if (m[i]) {
				ir[i] = *m[i];
				shape (ir[i]);
			}
		}

		if (_n_in == 1) {
			/* the input goes to both sides of the room */
			if (m[1]) {
				for (uint32_t o = 0; o < 2; ++o) {
					std::vector<float>&       a = ir[o];
					std::vector<float> const& b = ir[2 + o];
					a.resize (std::max (a.size (), b.size ()), 0.f);
					for (size_t i = 0; i < b.size (); ++i) {
						a[i] += b[i];
					}
				}
			} else {
				ir[1].swap (ir[3]);
			}
			ir[2].clear ();
			ir[3].clear ();
			if (_n_out == 1) {
				ir[1].clear ();
			}
		}

		if (value (ReverbMatch) > .5f) {
			/* per output, the sum of what comes from the inputs */
			std::vector<std::vector<float> const*> v;
			for (uint32_t i = 0; i < 4; ++i) {
				if (!ir[i].empty ()) {
					v.push_back (&ir[i]);
				}
			}
			const float g = loudness_gain (v, sample_rate ()) / sqrtf ((float) v.size () / _n_out);
			for (uint32_t i = 0; i < 4; ++i) {
				for (float& s : ir[i]) {
					s *= g;
				}
			}
		}

		for (uint32_t i = 0; i < 4; ++i) {
			if (ir[i].empty ()) {
				continue;
			}
			Path p;
			p.in  = i / 2;
			p.out = i % 2;
			p.ir.swap (ir[i]);
			paths.push_back (p);
		}
	}

	try {
		k->engine.reset (new ArtesaIR::Engine (_n_in, conv_outputs (), paths, block, _kind == Reverb));
	} catch (failed_constructor const&) {
		error << string_compose (_("%1: cannot start the convolution"), name ()) << endmsg;
	}
	return k.release ();
}

/** Hand a kernel over to the audio thread */
void
ArtesaIRPlugin::publish (Kernel* k)
{
	_tail = k && k->engine ? k->engine->length () : 0;
	/* one that the audio thread did not take is not needed any more */
	delete _pending.exchange (k);
	drain ();
}

void
ArtesaIRPlugin::rebuild_now ()
{
	PBD::Mutex::Lock lm (_build_lock);
	_rebuild = false;
	publish (build ());
}

/** Free the kernels that the audio thread is done with. The caller holds
 *  _build_lock. */
void
ArtesaIRPlugin::drain ()
{
	Kernel* k;
	while (_retired.read (&k, 1) == 1) {
		delete k;
	}
}

void
ArtesaIRPlugin::worker ()
{
	pthread_set_name ("ArtesaIR");
	while (true) {
		_wake.wait ();
		if (_quit) {
			return;
		}
		if (_rebuild) {
			/* a knob being turned sends many changes */
			g_usleep (40000);
		}
		PBD::Mutex::Lock lm (_build_lock);
		if (_rebuild.exchange (false)) {
			publish (build ());
		} else {
			drain ();
		}
	}
}

/* ****************************************************************************
 * channels
 */

bool
ArtesaIRPlugin::match_variable_io (ChanCount& in, ChanCount& aux_in, ChanCount& out)
{
	const uint32_t n = in.n_audio ();
	if (n == 0) {
		return false;
	}
	const uint32_t preferred = out.n_audio ();

	_output_configs.clear ();
	uint32_t nin, nout;
	if (n == 1) {
		nin  = 1;
		nout = preferred >= 2 ? 2 : 1;
		_output_configs.insert (1);
		_output_configs.insert (2);
	} else {
		nin  = 2;
		nout = 2;
		_output_configs.insert (2);
	}

	in     = ChanCount (DataType::AUDIO, nin);
	aux_in = ChanCount ();
	out    = ChanCount (DataType::AUDIO, nout);
	return true;
}

bool
ArtesaIRPlugin::reconfigure_io (ChanCount in, ChanCount /*aux_in*/, ChanCount out)
{
	const uint32_t nin  = in.n_audio ();
	const uint32_t nout = out.n_audio ();

	if (nin < 1 || nin > 2 || nout < nin || nout > 2) {
		return false;
	}

	if (_info) {
		_info->n_inputs  = ChanCount (DataType::AUDIO, nin);
		_info->n_outputs = ChanCount (DataType::AUDIO, nout);
	}

	if (nin == _n_in && nout == _n_out) {
		return true;
	}

	PBD::Mutex::Lock bl (_build_lock);
	Kernel*          k;
	{
		PBD::Mutex::Lock lm (_run_lock);
		_n_in  = nin;
		_n_out = nout;
		/* made for other channels */
		delete _pending.exchange (0);
		delete _next;
		delete _cur;
		_next = _cur = 0;
		_ran         = false;
		for (uint32_t i = 0; i < 4; ++i) {
			_delay[i].clear ();
		}
		_rebuild = false;
	}
	k = build ();
	publish (k);
	return true;
}

/* ****************************************************************************
 * audio
 */

void
ArtesaIRPlugin::activate ()
{
	/* start without what was heard before the plugin was turned off */
	_clear_request = true;
}

samplecnt_t
ArtesaIRPlugin::plugin_tailtime () const
{
	/* can be called in the audio thread */
	const uint32_t n = _tail;
	if (n == 0) {
		return 0;
	}
	return n + ceil ((_kind == Pantalla ? .010 : value (ReverbPreDelay) / 1000.) * sample_rate ());
}

void
ArtesaIRPlugin::convolve (Kernel& k, float const* const* in, float* const* out, uint32_t n_out, uint32_t n)
{
	if (k.engine) {
		k.engine->run (in, out, n);
	} else {
		for (uint32_t c = 0; c < n_out; ++c) {
			memset (out[c], 0, n * sizeof (float));
		}
	}
}

int
ArtesaIRPlugin::connect_and_run (BufferSet& bufs,
                                 samplepos_t start, samplepos_t end, double speed,
                                 ChanMapping const& in_map, ChanMapping const& out_map,
                                 pframes_t nframes, samplecnt_t offset)
{
	Plugin::connect_and_run (bufs, start, end, speed, in_map, out_map, nframes, offset);

	PBD::Mutex::Lock lm (_run_lock, PBD::Mutex::TryLock);

	if (!lm.locked () || _n_in == 0) {
		/* the channels are being changed */
		for (uint32_t i = 0; i < 2; ++i) {
			bool     valid;
			uint32_t idx = out_map.get (DataType::AUDIO, i, &valid);
			if (valid) {
				bufs.get_audio (idx).silence (nframes, offset);
			}
		}
		return 0;
	}

	if (!_next) {
		if (Kernel* k = _pending.exchange (0)) {
			if (_cur && _ran) {
				_next     = k;
				_fade_pos = 0;
			} else {
				/* nothing was heard yet, there is nothing to fade from */
				if (_cur) {
					_retired.write (&_cur, 1);
					_wake.signal ();
				}
				_cur = k;
			}
		}
	}

	if (_clear_request.exchange (false) && _ran) {
		if (_cur && _cur->engine) {
			_cur->engine->clear ();
		}
		if (_next && _next->engine) {
			_next->engine->clear ();
		}
		for (uint32_t i = 0; i < 4; ++i) {
			_delay[i].clear ();
		}
		for (uint32_t i = 0; i < 2; ++i) {
			_hp[i].clear ();
			_lp[i].clear ();
		}
	}

	if (!_ran) {
		jump_to_values ();
		_ran = true;
	}

	float const* src[2] = { 0, 0 };
	float*       dst[2] = { 0, 0 };
	for (uint32_t i = 0; i < _n_in; ++i) {
		bool     valid;
		uint32_t idx = in_map.get (DataType::AUDIO, i, &valid);
		if (valid) {
			src[i] = bufs.get_audio (idx).data (offset);
		}
	}
	for (uint32_t i = 0; i < _n_out; ++i) {
		bool     valid;
		uint32_t idx = out_map.get (DataType::AUDIO, i, &valid);
		if (valid) {
			dst[i] = bufs.get_audio (idx).data (offset);
		}
	}

	float const* in[2]  = { &_buf_in[0][0], &_buf_in[1][0] };
	float*       out[2] = { &_buf_out[0][0], &_buf_out[1][0] };

	for (pframes_t done = 0; done < nframes;) {
		const uint32_t n = std::min<uint32_t> (chunk, nframes - done);

		for (uint32_t c = 0; c < _n_in; ++c) {
			float* const b = &_buf_in[c][0];
			if (!src[c]) {
				memset (b, 0, n * sizeof (float));
				continue;
			}
			for (uint32_t i = 0; i < n; ++i) {
				/* inf or NaN would stay for as long as the response is */
				uint32_t u;
				memcpy (&u, &src[c][done + i], sizeof (u));
				b[i] = ((u & 0x7f800000u) == 0x7f800000u) ? 0.f : src[c][done + i];
			}
		}

		run_chunk (in, out, n);

		for (uint32_t c = 0; c < _n_out; ++c) {
			if (dst[c]) {
				memcpy (dst[c] + done, out[c], n * sizeof (float));
			}
		}
		done += n;
	}
	return 0;
}

void
ArtesaIRPlugin::run_chunk (float const* const* in, float* const* out, uint32_t n)
{
	const uint32_t nc     = conv_outputs ();
	float*         wet[4] = { &_buf_wet[0][0], &_buf_wet[1][0], &_buf_wet[2][0], &_buf_wet[3][0] };

	/* without a response the sound passes */
	float through = 1.f;

	if (_cur) {
		convolve (*_cur, in, wet, nc, n);
		through = _cur->engine ? 0.f : 1.f;
	} else {
		for (uint32_t c = 0; c < nc; ++c) {
			memset (wet[c], 0, n * sizeof (float));
		}
	}

	if (_next) {
		float* old[4] = { &_buf_old[0][0], &_buf_old[1][0], &_buf_old[2][0], &_buf_old[3][0] };
		for (uint32_t c = 0; c < nc; ++c) {
			memcpy (old[c], wet[c], n * sizeof (float));
		}
		convolve (*_next, in, wet, nc, n);
		for (uint32_t c = 0; c < nc; ++c) {
			for (uint32_t i = 0; i < n; ++i) {
				const float g = std::min (1.f, (_fade_pos + i) / (float) _fade_len);
				wet[c][i]     = g * wet[c][i] + (1.f - g) * old[c][i];
			}
		}
		_fade_pos += n;
		const float g = std::min (1.f, _fade_pos / (float) _fade_len);
		through       = through * (1.f - g) + (_next->engine ? 0.f : 1.f) * g;
		if (_fade_pos >= _fade_len) {
			_retired.write (&_cur, 1);
			_cur  = _next;
			_next = 0;
			_wake.signal ();
		}
	}

	if (_kind == Pantalla) {
		run_pantalla (in, wet, out, through, n);
	} else {
		run_reverb (in, wet, out, through, n);
	}
}

static inline float
cut_mix (float hz, float off, bool low)
{
	return (low ? hz > off : hz < off) ? 1.f : 0.f;
}

/** what the ramps, filters and delays are heading for */
void
ArtesaIRPlugin::jump_to_values ()
{
	const double sr   = sample_rate ();
	const bool   pan  = _kind == Pantalla;
	const float  low  = value (pan ? (uint32_t) PantallaLowCut : (uint32_t) ReverbLowCut);
	const float  high = value (pan ? (uint32_t) PantallaHighCut : (uint32_t) ReverbHighCut);

	_hp_freq = low;
	_lp_freq = high;
	for (uint32_t i = 0; i < 2; ++i) {
		_hp[i].clear ();
		_lp[i].clear ();
		_hp[i].set (low, sr);
		_lp[i].set (high, sr);
	}
	_hp_mix.done (cut_mix (low, LowCutOff, true));
	_lp_mix.done (cut_mix (high, HighCutOff, false));
	_output.done (dB_to_coefficient (value (pan ? (uint32_t) PantallaOutput : (uint32_t) ReverbOutput)));
	_through.done (_cur && _cur->engine ? 0.f : 1.f);

	if (pan) {
		for (uint32_t c = 0; c < 2; ++c) {
			for (uint32_t m = 0; m < 2; ++m) {
				_delay[2 * c + m].reset (value (mic_parameter (m, MicDelay)) * sr / 1000.);
			}
		}
		const bool solo = value (mic_parameter (0, MicSolo)) > .5f || value (mic_parameter (1, MicSolo)) > .5f;
		for (uint32_t m = 0; m < 2; ++m) {
			const bool  on = value (mic_parameter (m, MicMute)) < .5f && (!solo || value (mic_parameter (m, MicSolo)) > .5f);
			const float g  = on ? dB_to_coefficient (value (mic_parameter (m, MicLevel))) * (value (mic_parameter (m, MicInvert)) > .5f ? -1.f : 1.f) : 0.f;
			const float p  = _n_out == 2 ? value (mic_parameter (m, MicPan)) / 100.f : 0.f;
			_mic_gain[m][0].done (g * std::min (1.f, 1.f - p));
			_mic_gain[m][1].done (g * std::min (1.f, 1.f + p));
		}
	} else {
		for (uint32_t c = 0; c < 2; ++c) {
			_delay[c].reset (value (ReverbPreDelay) * sr / 1000.);
		}
		const float mix = value (ReverbMix) / 100.f;
		_dry.done (std::min (1.f, 2.f * (1.f - mix)));
		_wet.done (std::min (1.f, 2.f * mix) * dB_to_coefficient (value (ReverbWet)));
		_width.done (value (ReverbWidth) / 100.f);
	}
}

void
ArtesaIRPlugin::run_pantalla (float const* const* in, float* const* wet, float* const* out, float through, uint32_t n)
{
	const double sr   = sample_rate ();
	const bool   solo = value (mic_parameter (0, MicSolo)) > .5f || value (mic_parameter (1, MicSolo)) > .5f;

	for (uint32_t c = 0; c < _n_out; ++c) {
		memset (out[c], 0, n * sizeof (float));
	}

	for (uint32_t m = 0; m < 2; ++m) {
		const bool  on  = value (mic_parameter (m, MicMute)) < .5f && (!solo || value (mic_parameter (m, MicSolo)) > .5f);
		const float g   = on ? dB_to_coefficient (value (mic_parameter (m, MicLevel))) * (value (mic_parameter (m, MicInvert)) > .5f ? -1.f : 1.f) : 0.f;
		const float p   = _n_out == 2 ? value (mic_parameter (m, MicPan)) / 100.f : 0.f;
		const float t[2] = { g * std::min (1.f, 1.f - p), g * std::min (1.f, 1.f + p) };
		const float d   = value (mic_parameter (m, MicDelay)) * sr / 1000.;

		for (uint32_t c = 0; c < _n_in; ++c) {
			_delay[2 * c + m].run (wet[2 * c + m], n, d);
		}
		for (uint32_t c = 0; c < _n_out; ++c) {
			float const* const s = wet[2 * std::min (c, _n_in - 1) + m];
			Ramp&              r = _mic_gain[m][c];
			r.to (t[c], n);
			for (uint32_t i = 0; i < n; ++i) {
				out[c][i] += r.next () * s[i];
			}
			r.done (t[c]);
		}
	}

	_through.to (through, n);
	for (uint32_t i = 0; i < n; ++i) {
		const float g = _through.next ();
		for (uint32_t c = 0; c < _n_out; ++c) {
			out[c][i] += g * in[std::min (c, _n_in - 1)][i];
		}
	}
	_through.done (through);

	run_cuts (out, value (PantallaLowCut), value (PantallaHighCut), n);
	run_output (out, value (PantallaOutput), n);
}

void
ArtesaIRPlugin::run_cuts (float* const* buf, float low, float high, uint32_t n)
{
	const double sr = sample_rate ();
	float        tmp[chunk];

	if (low != _hp_freq) {
		_hp_freq = low;
		_hp[0].set (low, sr);
		_hp[1].set (low, sr);
	}
	if (high != _lp_freq) {
		_lp_freq = high;
		_lp[0].set (high, sr);
		_lp[1].set (high, sr);
	}
	const float hm = cut_mix (low, LowCutOff, true);
	const float lm = cut_mix (high, HighCutOff, false);
	for (uint32_t c = 0; c < _n_out; ++c) {
		Ramp r = _hp_mix;
		r.to (hm, n);
		memcpy (tmp, buf[c], n * sizeof (float));
		_hp[c].run_highpass (tmp, n);
		for (uint32_t i = 0; i < n; ++i) {
			buf[c][i] += r.next () * (tmp[i] - buf[c][i]);
		}
		r = _lp_mix;
		r.to (lm, n);
		memcpy (tmp, buf[c], n * sizeof (float));
		_lp[c].run_lowpass (tmp, n);
		for (uint32_t i = 0; i < n; ++i) {
			buf[c][i] += r.next () * (tmp[i] - buf[c][i]);
		}
	}
	_hp_mix.done (hm);
	_lp_mix.done (lm);
}

void
ArtesaIRPlugin::run_output (float* const* buf, float db, uint32_t n)
{
	const float t = dB_to_coefficient (db);
	_output.to (t, n);
	for (uint32_t i = 0; i < n; ++i) {
		const float g = _output.next ();
		for (uint32_t c = 0; c < _n_out; ++c) {
			buf[c][i] *= g;
		}
	}
	_output.done (t);
}

void
ArtesaIRPlugin::run_reverb (float const* const* in, float* const* wet, float* const* out, float through, uint32_t n)
{
	const float pre = value (ReverbPreDelay) * sample_rate () / 1000.;
	for (uint32_t c = 0; c < _n_out; ++c) {
		_delay[c].run (wet[c], n, pre);
	}

	run_cuts (wet, value (ReverbLowCut), value (ReverbHighCut), n);

	const float width = value (ReverbWidth) / 100.f;
	_width.to (width, n);
	if (_n_out == 2) {
		for (uint32_t i = 0; i < n; ++i) {
			const float w = _width.next ();
			const float m = .5f * (wet[0][i] + wet[1][i]);
			const float s = .5f * (wet[0][i] - wet[1][i]) * w;
			wet[0][i]     = m + s;
			wet[1][i]     = m - s;
		}
	}
	_width.done (width);

	/* 50 %: both at full level. Without a response, the sound as it is */
	const float mix = value (ReverbMix) / 100.f;
	const float d   = std::min (1.f, 2.f * (1.f - mix));
	const float tw  = std::min (1.f, 2.f * mix) * dB_to_coefficient (value (ReverbWet));
	const float td  = d + through * (1.f - d);
	_dry.to (td, n);
	_wet.to (tw, n);
	for (uint32_t i = 0; i < n; ++i) {
		const float gd = _dry.next ();
		const float gw = _wet.next ();
		for (uint32_t c = 0; c < _n_out; ++c) {
			out[c][i] = gd * in[std::min (c, _n_in - 1)][i] + gw * wet[c][i];
		}
	}
	_dry.done (td);
	_wet.done (tw);

	run_output (out, value (ReverbOutput), n);
}

/* ****************************************************************************
 * state
 */

std::string
ArtesaIRPlugin::session_dir () const
{
	return Glib::build_filename (_session.path (), irs_dir_name);
}

/** Keep the file with the session, so that it can be moved, archived or saved
 *  as another one. The caller holds _slot_lock. */
void
ArtesaIRPlugin::copy_to_session (Slot& s) const
{
	if (!s.data || !_session.writable ()) {
		return;
	}
	const std::string dir = session_dir ();

	if (!s.session_path.empty () && Glib::path_get_dirname (s.session_path) == dir && Glib::file_test (s.session_path, Glib::FILE_TEST_IS_REGULAR)) {
		return;
	}
	if (g_mkdir_with_parents (dir.c_str (), 0755) != 0) {
		warning << string_compose (_("%1: cannot create the folder \"%2\""), name (), dir) << endmsg;
		return;
	}

	/* the same name can be another file */
	std::string base = s.name;
	std::string ext;
	const std::string::size_type dot = base.rfind ('.');
	if (dot != std::string::npos && dot > 0) {
		ext  = base.substr (dot);
		base = base.substr (0, dot);
	}

	const std::string from = file_in_use (s);
	const bool        have = Glib::file_test (from, Glib::FILE_TEST_IS_REGULAR) && IRData::file_hash (from) == s.hash;

	for (int i = 1; i < 1000; ++i) {
		const std::string to = Glib::build_filename (dir, i == 1 ? base + ext : string_compose ("%1-%2%3", base, i, ext));
		if (Glib::file_test (to, Glib::FILE_TEST_EXISTS)) {
			if (IRData::file_hash (to) == s.hash) {
				s.session_path = to;
				return;
			}
			continue;
		}
		if (have) {
			if (!PBD::copy_file (from, to)) {
				warning << string_compose (_("%1: cannot copy \"%2\" to the session"), name (), s.name) << endmsg;
				return;
			}
		} else {
			/* the file was removed or changed since; write what is in use */
			SF_INFO info;
			memset (&info, 0, sizeof (info));
			info.channels   = s.data->channels.size ();
			info.samplerate = rint (s.data->sample_rate);
			info.format     = SF_FORMAT_WAV | SF_FORMAT_FLOAT;
			const std::string wav = Glib::build_filename (dir, i == 1 ? base + ".wav" : string_compose ("%1-%2.wav", base, i));
			if (Glib::file_test (wav, Glib::FILE_TEST_EXISTS)) {
				continue;
			}
			SNDFILE* sf = sf_open (wav.c_str (), SFM_WRITE, &info);
			if (!sf) {
				warning << string_compose (_("%1: cannot copy \"%2\" to the session"), name (), s.name) << endmsg;
				return;
			}
			std::vector<float> frames (s.data->length () * info.channels);
			for (int c = 0; c < info.channels; ++c) {
				for (size_t f = 0; f < s.data->length (); ++f) {
					frames[f * info.channels + c] = s.data->channels[c][f];
				}
			}
			const bool ok = sf_writef_float (sf, &frames[0], s.data->length ()) == (sf_count_t) s.data->length ();
			sf_close (sf);
			if (!ok) {
				g_unlink (wav.c_str ());
				warning << string_compose (_("%1: cannot copy \"%2\" to the session"), name (), s.name) << endmsg;
				return;
			}
			s.session_path = wav;
			s.hash         = IRData::file_hash (wav);
			return;
		}
		s.session_path = to;
		return;
	}
}

void
ArtesaIRPlugin::add_state (XMLNode* root) const
{
	for (uint32_t i = 0; i < _desc.size (); ++i) {
		XMLNode* c = new XMLNode (X_("Parameter"));
		c->set_property (X_("symbol"), _symbol[i]);
		c->set_property (X_("value"), _values[i].load ());
		root->add_child_nocopy (*c);
	}

	PBD::Mutex::Lock lm (_slot_lock);
	for (uint32_t i = 0; i < n_slots; ++i) {
		Slot& s = _slot[i];
		if (s.name.empty ()) {
			continue;
		}
		copy_to_session (s);

		XMLNode* c = new XMLNode (X_("IR"));
		c->set_property (X_("slot"), i);
		c->set_property (X_("name"), s.name);
		c->set_property (X_("origin"), s.origin);
		c->set_property (X_("sha1"), s.hash);
		if (!s.session_path.empty ()) {
			c->set_property (X_("file"), Glib::path_get_basename (s.session_path));
			/* for presets and templates, which are used in other sessions */
			c->set_property (X_("path"), s.session_path);
		}
		root->add_child_nocopy (*c);
	}
}

/** @return false if the file is not there any more */
bool
ArtesaIRPlugin::restore_slot (Slot& s, XMLNode const& node) const
{
	std::string file, path;
	s = Slot ();
	node.get_property (X_("name"), s.name);
	node.get_property (X_("origin"), s.origin);
	node.get_property (X_("sha1"), s.hash);
	node.get_property (X_("file"), file);
	node.get_property (X_("path"), path);

	if (s.name.empty ()) {
		return true;
	}

	std::vector<std::string> candidates;
	if (!file.empty ()) {
		candidates.push_back (Glib::build_filename (session_dir (), Glib::path_get_basename (file)));
	}
	if (!s.origin.empty ()) {
		candidates.push_back (s.origin);
	}
	if (!path.empty ()) {
		candidates.push_back (path);
	}

	/* first the very same file, or else one with its name */
	for (int same = 1; same >= 0; --same) {
		for (auto const& c : candidates) {
			if (!Glib::file_test (c, Glib::FILE_TEST_IS_REGULAR)) {
				continue;
			}
			if (same && !s.hash.empty () && IRData::file_hash (c) != s.hash) {
				continue;
			}
			std::string             err;
			std::shared_ptr<IRData> d = IRData::load (c, sample_rate (), max_seconds (), err);
			if (!d) {
				continue;
			}
			s.data = d;
			s.hash = d->hash;
			if (Glib::path_get_dirname (c) == session_dir ()) {
				s.session_path = c;
			} else if (c != s.origin) {
				s.origin = c;
			}
			return true;
		}
	}
	/* keep what the state says: the file can come back */
	s.session_path = path;
	return false;
}

int
ArtesaIRPlugin::set_state (const XMLNode& node, int version)
{
	if (node.name () != state_node_name ()) {
		error << string_compose (_("%1: bad node sent to set_state"), name ()) << endmsg;
		return -1;
	}

	Slot slot[n_slots];

	for (auto const& c : node.children ()) {
		if (c->name () == X_("Parameter")) {
			std::string symbol;
			float       v;
			if (!c->get_property (X_("symbol"), symbol) || !c->get_property (X_("value"), v)) {
				continue;
			}
			const uint32_t p = std::find (_symbol.begin (), _symbol.end (), symbol) - _symbol.begin ();
			if (p < _desc.size () && v >= _desc[p].lower && v <= _desc[p].upper) {
				_values[p] = v;
			}
		} else if (c->name () == X_("IR")) {
			uint32_t i;
			if (!c->get_property (X_("slot"), i) || i >= n_slots) {
				continue;
			}
			if (!restore_slot (slot[i], *c)) {
				warning << string_compose (_("%1: the impulse response \"%2\" was not found"), name (), slot[i].name) << endmsg;
			}
		}
	}

	{
		PBD::Mutex::Lock lm (_slot_lock);
		for (uint32_t i = 0; i < n_slots; ++i) {
			_slot[i] = slot[i];
		}
	}
	rebuild_now ();
	announce_property_values ();
	IRChanged (); /* EMIT SIGNAL */

	return Plugin::set_state (node, version);
}

/* ****************************************************************************
 * presets: one XML file for each
 */

std::string
ArtesaIRPlugin::preset_dir () const
{
	return Glib::build_filename (ARDOUR::user_config_directory (), X_("presets"), X_("artesa"), _kind == Pantalla ? "pantalla" : "reverb-ir");
}

std::string
ArtesaIRPlugin::preset_file (std::string const& name) const
{
	return Glib::build_filename (preset_dir (), legalize_for_path (name) + ".xml");
}

void
ArtesaIRPlugin::find_presets ()
{
	std::vector<std::string> files;
	try {
		Glib::Dir d (preset_dir ());
		for (Glib::DirIterator f = d.begin (); f != d.end (); ++f) {
			const std::string n = *f;
			if (n.size () > 4 && n.compare (n.size () - 4, 4, ".xml") == 0) {
				files.push_back (Glib::build_filename (preset_dir (), n));
			}
		}
	} catch (Glib::FileError const&) {
		return;
	}
	for (auto const& f : files) {
		XMLTree     t;
		std::string label;
		if (!t.read (f) || !t.root ()->get_property (X_("preset-name"), label)) {
			continue;
		}
		PresetRecord r (std::string (X_("artesa:")) + f, label, true);
		_presets.insert (std::make_pair (r.uri, r));
	}
}

bool
ArtesaIRPlugin::load_preset (PresetRecord r)
{
	if (r.uri.compare (0, 7, X_("artesa:")) != 0) {
		return false;
	}
	XMLTree t;
	if (!t.read (r.uri.substr (7))) {
		return false;
	}
	if (set_state (*t.root (), Stateful::loading_state_version)) {
		return false;
	}
	for (uint32_t i = 0; i < _desc.size (); ++i) {
		PresetPortSetValue (i, _values[i].load ()); /* EMIT SIGNAL */
	}
	return Plugin::load_preset (r);
}

std::string
ArtesaIRPlugin::do_save_preset (std::string name)
{
	if (g_mkdir_with_parents (preset_dir ().c_str (), 0755) != 0) {
		return "";
	}
	XMLNode& state = get_state ();
	state.set_property (X_("preset-name"), name);
	const std::string f = preset_file (name);
	XMLTree           t;
	t.set_root (&state);
	return t.write (f) ? std::string (X_("artesa:")) + f : "";
}

void
ArtesaIRPlugin::do_remove_preset (std::string name)
{
	g_unlink (preset_file (name).c_str ());
}

/* ****************************************************************************/

ArtesaIRPluginInfo::ArtesaIRPluginInfo (ArtesaIRPlugin::Kind k)
	: kind (k)
{
	type      = ARDOUR::ArtesaFX;
	name      = ArtesaIRPlugin::kind_name (k);
	unique_id = ArtesaIRPlugin::kind_id (k);
	creator   = "Artesa";
	path      = "/NOPATH";
	category  = k == ArtesaIRPlugin::Pantalla ? "Simulator" : "Reverb";
	n_inputs  = ChanCount (DataType::AUDIO, 2);
	n_outputs = ChanCount (DataType::AUDIO, 2);
}

PluginPtr
ArtesaIRPluginInfo::load (Session& session)
{
	try {
		PluginPtr plugin (new ArtesaIRPlugin (session.engine (), session, kind));
		plugin->set_info (PluginInfoPtr (new ArtesaIRPluginInfo (*this)));
		return plugin;
	} catch (failed_constructor&) {
	}
	return PluginPtr ();
}

std::vector<Plugin::PresetRecord>
ArtesaIRPluginInfo::get_presets (bool /*user_only*/) const
{
	/* known once there is an instance */
	return std::vector<Plugin::PresetRecord> ();
}
