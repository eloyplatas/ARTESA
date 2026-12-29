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

#include <glibmm/fileutils.h>
#include <glibmm/miscutils.h>

#include "pbd/compose.h"
#include "pbd/error.h"
#include "pbd/failed_constructor.h"
#include "pbd/strsplit.h"
#include "pbd/xml++.h"

#include "ardour/artesa_cincel_dsp.h"
#include "ardour/artesa_cincel_plugin.h"
#include "ardour/audio_buffer.h"
#include "ardour/audioengine.h"
#include "ardour/buffer_set.h"
#include "ardour/filesystem_paths.h"
#include "ardour/session.h"
#include "ardour/utils.h"

#include "pbd/i18n.h"

using namespace ARDOUR;
using namespace PBD;

/* ****************************************************************************
 * parameters
 */

struct ArtesaCincelPlugin::Param {
	enum Scale {
		Plain,
		Hertz, ///< the slider is 100 for ten octaves and a bit up from 10 Hz
		Q      ///< the slider goes from 0.1 to 40
	};

	int                 slider;
	Scale               scale;
	bool                automatable;
	ParameterDescriptor desc;

	float shown (double v) const
	{
		switch (scale) {
			case Hertz: v = 10. * pow (2205., v / 100.); break;
			case Q:     v = .1 * pow (400., v / 100.); break;
			default:    break;
		}
		return v;
	}

	double to_slider (float v) const
	{
		switch (scale) {
			case Hertz: return 100. * log (v / 10.) / log (2205.);
			case Q:     return 100. * log (v / .1) / log (400.);
			default:    return v;
		}
	}
};

static bool
ends_with (std::string const& s, const char* e)
{
	size_t const n = strlen (e);
	return s.size () >= n && s.compare (s.size () - n, n, e) == 0;
}

std::vector<ArtesaCincelPlugin::Param> const&
ArtesaCincelPlugin::params ()
{
	/* the order is what sessions and automation refer to: only add at the end of Cincel's sliders */
	static std::vector<Param> const all = [] () {
		/* spectrum and window */
		static const int display[] = { 7, 8, 11, 12, 13, 14, 15, 16, 17, 57, 135 };
		/* these change the latency */
		static const int fixed[] = { 2, 233, 237, 238 };

		std::vector<Param> rv;
		for (auto const& s : ArtesaCincel::sliders ()) {
			if (std::find (std::begin (display), std::end (display), s.id) != std::end (display)) {
				continue;
			}
			Param p;
			p.slider      = s.id;
			p.scale       = Param::Plain;
			p.automatable = std::find (std::begin (fixed), std::end (fixed), s.id) == std::end (fixed);

			ParameterDescriptor& d (p.desc);
			std::string          label (s.label);
			if (label.compare (0, 6, "Filter") == 0) {
				/* "Filter12 Gain" */
				label = "Band " + label.substr (6);
				if (ends_with (label, " Frequency")) {
					p.scale = Param::Hertz;
				} else if (ends_with (label, " Q")) {
					p.scale = Param::Q;
				}
			}
			d.label = label;

			std::vector<std::string> names;
			split (s.choices, names, ',');
			if (s.lower == 0 && s.upper == 1 && s.step == 1 && (names.empty () || names[0] == "Off")) {
				d.toggled = true;
			} else if (!names.empty ()) {
				d.enumeration = d.integer_step = true;
				d.scale_points                 = std::shared_ptr<ScalePoints> (new ScalePoints);
				for (size_t i = 0; i < names.size (); ++i) {
					d.scale_points->insert (std::make_pair (names[i], (float)(s.lower + i)));
				}
			}
			d.lower  = p.shown (s.lower);
			d.upper  = p.shown (s.upper);
			d.normal = p.shown (s.normal);
			if (p.scale == Param::Hertz) {
				d.logarithmic = true;
				d.unit        = ParameterDescriptor::HZ;
				d.lower       = 10;
				d.upper       = 30000;
			} else if (p.scale == Param::Q) {
				d.logarithmic = true;
				d.print_fmt   = "%.2f";
				d.lower       = .1;
				d.upper       = 40;
			} else if (!d.toggled && !d.enumeration && (ends_with (label, "Gain") || ends_with (label, "Threshold") || ends_with (label, "Range"))) {
				d.print_fmt = "%.2f dB";
			}
			d.update_steps ();
			rv.push_back (p);
		}
		return rv;
	}();
	return all;
}

int
ArtesaCincelPlugin::parameter_of_slider (int slider)
{
	for (size_t i = 0; i < params ().size (); ++i) {
		if (params ()[i].slider == slider) {
			return i;
		}
	}
	return -1;
}

ArtesaCincelPlugin::ArtesaCincelPlugin (AudioEngine& engine, Session& session)
	: Plugin (engine, session)
{
	init ();
}

ArtesaCincelPlugin::ArtesaCincelPlugin (const ArtesaCincelPlugin& other)
	: Plugin (other)
{
	init ();
	other.current_state (*_state);
	show_values_of (*_state);
}

ArtesaCincelPlugin::~ArtesaCincelPlugin ()
{
}

void
ArtesaCincelPlugin::init ()
{
	size_t const n = params ().size ();
	_values.reset (new std::atomic<float>[n]);
	_dirty.reset (new std::atomic<bool>[n]);
	for (size_t i = 0; i < n; ++i) {
		_values[i] = params ()[i].desc.normal;
		_dirty[i]  = false;
	}
	_any_dirty  = false;
	_ran        = false;
	_n_channels = 0;
	_latency    = 0;
	_rate       = _engine.sample_rate ();
	_state.reset (new ArtesaCincel::State);
	_output_configs.insert (1);
	_output_configs.insert (2);
}

std::string
ArtesaCincelPlugin::get_docs () const
{
	return _("Equalizer with 16 bands, each one static or dynamic, in stereo, mid, side, left or right.");
}

uint32_t
ArtesaCincelPlugin::parameter_count () const
{
	return params ().size ();
}

float
ArtesaCincelPlugin::default_value (uint32_t p)
{
	return p < params ().size () ? params ()[p].desc.normal : 0;
}

void
ArtesaCincelPlugin::set_parameter (uint32_t p, float val, sampleoffset_t when)
{
	if (p >= params ().size ()) {
		return;
	}
	ParameterDescriptor const& d = params ()[p].desc;
	/* also false for NaN */
	if (!(val >= d.lower)) {
		val = d.lower;
	}
	val = std::min (val, d.upper);
	if (d.integer_step || d.toggled) {
		val = rintf (val);
	}
	if (_values[p].exchange (val) == val) {
		return;
	}
	_dirty[p]  = true;
	_any_dirty = true;
	Plugin::set_parameter (p, val, when);
}

float
ArtesaCincelPlugin::get_parameter (uint32_t p) const
{
	return p < params ().size () ? _values[p].load () : 0;
}

int
ArtesaCincelPlugin::get_parameter_descriptor (uint32_t p, ParameterDescriptor& desc) const
{
	if (p >= params ().size ()) {
		return -1;
	}
	desc = params ()[p].desc;
	return 0;
}

uint32_t
ArtesaCincelPlugin::nth_parameter (uint32_t p, bool& ok) const
{
	ok = p < params ().size ();
	return ok ? p : 0;
}

std::string
ArtesaCincelPlugin::describe_parameter (Evoral::Parameter which)
{
	if (which.type () == PluginAutomation && which.id () < params ().size ()) {
		return params ()[which.id ()].desc.label;
	}
	return "??";
}

std::shared_ptr<ScalePoints>
ArtesaCincelPlugin::get_scale_points (uint32_t p) const
{
	return p < params ().size () ? params ()[p].desc.scale_points : std::shared_ptr<ScalePoints> ();
}

std::set<Evoral::Parameter>
ArtesaCincelPlugin::automatable () const
{
	std::set<Evoral::Parameter> rv;
	for (size_t i = 0; i < params ().size (); ++i) {
		if (params ()[i].automatable) {
			rv.insert (rv.end (), Evoral::Parameter (PluginAutomation, 0, i));
		}
	}
	return rv;
}

/* ****************************************************************************
 * the engine
 */

/** Pass on what was set since the last time. Realtime safe. */
void
ArtesaCincelPlugin::apply_changes (ArtesaCincel::Engine& e) const
{
	if (!_any_dirty.exchange (false)) {
		return;
	}
	for (size_t i = 0; i < params ().size (); ++i) {
		if (_dirty[i].exchange (false)) {
			e.set (params ()[i].slider, params ()[i].to_slider (_values[i]));
		}
	}
}

ArtesaCincelPlugin::EnginePtr
ArtesaCincelPlugin::make_engine (ArtesaCincel::State const& s) const
{
	EnginePtr e (new ArtesaCincel::Engine (_rate));
	if (_dsp) {
		e->replaces (*_dsp);
	}
	if (!s.sliders.empty () || !s.data.empty ()) {
		e->load (s);
	}
	return e;
}

/** Change to a new engine */
void
ArtesaCincelPlugin::use_engine (EnginePtr e)
{
	/* some silence, for the latency to be known before anything is played */
	std::vector<float>  silence (512, 0.f), trash (512);
	float const*        in[ArtesaCincel::Engine::n_in] = { silence.data (), silence.data () };
	float*              out[2]                         = { trash.data (), trash.data () };
	apply_changes (*e);
	e->process (in, out, silence.size ());
	e->process (in, out, silence.size ());
	{
		PBD::Mutex::Lock lm (_lock);
		_dsp.swap (e);
		_latency = _dsp->latency ();
		_ran     = false;
	}
	/* the old one is deleted here, without the lock */
}

/** Everything as it is now */
void
ArtesaCincelPlugin::current_state (ArtesaCincel::State& s) const
{
	{
		PBD::Mutex::Lock lm (_lock);
		if (_dsp) {
			apply_changes (*_dsp);
			_dsp->save (s);
			return;
		}
	}
	if (_any_dirty) {
		/* an engine knows how the sliders go with the rest of the state */
		EnginePtr e (make_engine (*_state));
		apply_changes (*e);
		e->save (*_state);
	}
	s = *_state;
}

void
ArtesaCincelPlugin::activate ()
{
	double const rate = _engine.sample_rate ();
	if (_dsp && !_ran && rate == _rate) {
		return;
	}
	/* a new one each time: start without what was heard before it was turned off */
	ArtesaCincel::State s;
	current_state (s);
	_rate = rate;
	use_engine (make_engine (s));
}

/* ****************************************************************************
 * audio
 */

bool
ArtesaCincelPlugin::match_variable_io (ChanCount& in, ChanCount& aux_in, ChanCount& out)
{
	const uint32_t n = std::min<uint32_t> (in.n_audio (), 2);
	if (n == 0) {
		return false;
	}
	_output_configs.clear ();
	_output_configs.insert (n);
	in = out = ChanCount (DataType::AUDIO, n);
	aux_in   = ChanCount ();
	return true;
}

bool
ArtesaCincelPlugin::reconfigure_io (ChanCount in, ChanCount /*aux_in*/, ChanCount out)
{
	const uint32_t n = in.n_audio ();
	if (n < 1 || n > 2 || out.n_audio () != n) {
		return false;
	}
	if (_info) {
		_info->n_inputs = _info->n_outputs = ChanCount (DataType::AUDIO, n);
	}
	_n_channels = n;
	return true;
}

/** inf or NaN. A bit test, since the build uses -ffast-math */
static inline bool
invalid (float f)
{
	uint32_t u;
	memcpy (&u, &f, sizeof (u));
	return (u & 0x7f800000u) == 0x7f800000u;
}

int
ArtesaCincelPlugin::connect_and_run (BufferSet& bufs,
                                     samplepos_t start, samplepos_t end, double speed,
                                     ChanMapping const& in_map, ChanMapping const& out_map,
                                     pframes_t nframes, samplecnt_t offset)
{
	Plugin::connect_and_run (bufs, start, end, speed, in_map, out_map, nframes, offset);

	uint32_t const nc = _n_channels;
	if (nc == 0) {
		return 0;
	}
	if (!_dsp) {
		/* activate () always comes first; if it ever doesn't, late is better than not at all */
		activate ();
	}

	PBD::Mutex::Lock lm (_lock);
	ArtesaCincel::Engine& dsp (*_dsp);

	apply_changes (dsp);
	dsp.set_play_state (_session.actively_recording () ? 5 : speed != 0 ? 1 : 0);

	float const* src[2] = { 0, 0 };
	float*       dst[2] = { 0, 0 };
	for (uint32_t c = 0; c < nc; ++c) {
		bool     valid;
		uint32_t idx = in_map.get (DataType::AUDIO, c, &valid);
		if (valid) {
			src[c] = bufs.get_audio (idx).data (offset);
		}
		idx = out_map.get (DataType::AUDIO, c, &valid);
		if (valid) {
			dst[c] = bufs.get_audio (idx).data (offset);
		}
	}

	pframes_t const chunk = 1024;
	float           ib[2][chunk], ob[2][chunk];

	for (pframes_t done = 0; done < nframes;) {
		pframes_t const n = std::min<pframes_t> (chunk, nframes - done);
		for (uint32_t c = 0; c < nc; ++c) {
			for (pframes_t i = 0; i < n; ++i) {
				/* inf or NaN would stay in the filters */
				float const x = src[c] ? src[c][done + i] : 0.f;
				ib[c][i]      = invalid (x) ? 0.f : x;
			}
		}
		/* a mono track is a stereo one with the same on both sides */
		float const* in[ArtesaCincel::Engine::n_in] = { ib[0], ib[nc - 1] };
		float*       out[2]                         = { ob[0], ob[1] };
		dsp.process (in, out, n);
		for (uint32_t c = 0; c < nc; ++c) {
			if (!dst[c]) {
				continue;
			}
			for (pframes_t i = 0; i < n; ++i) {
				dst[c][done + i] = invalid (ob[c][i]) ? 0.f : ob[c][i];
			}
		}
		done += n;
	}

	_ran     = true;
	_latency = dsp.latency ();
	return 0;
}

/* ****************************************************************************
 * state
 */

void
ArtesaCincelPlugin::show_values_of (ArtesaCincel::State const& s)
{
	for (size_t i = 0; i < params ().size (); ++i) {
		float v = params ()[i].desc.normal;
		for (auto const& p : s.sliders) {
			if (p.first == params ()[i].slider) {
				v = params ()[i].shown (p.second);
				break;
			}
		}
		_values[i] = v;
		_dirty[i]  = false;
	}
	_any_dirty = false;
}

/* The same as JSFXPlugin writes, with the same numbers: slider 1 is index 0 */

void
ArtesaCincelPlugin::add_state (XMLNode* root) const
{
	ArtesaCincel::State s;
	current_state (s);

	XMLNode* sn = new XMLNode (X_("CincelState"));
	for (auto const& i : s.sliders) {
		XMLNode* c = new XMLNode (X_("Slider"));
		c->set_property (X_("index"), i.first - 1);
		c->set_property (X_("value"), i.second);
		sn->add_child_nocopy (*c);
	}
	if (!s.data.empty ()) {
		gchar*   b64 = g_base64_encode ((const guchar*)s.data.data (), s.data.size ());
		XMLNode* d   = new XMLNode (X_("Serialize"));
		d->add_content (b64);
		g_free (b64);
		sn->add_child_nocopy (*d);
	}
	root->add_child_nocopy (*sn);
}

int
ArtesaCincelPlugin::set_state (const XMLNode& node, int version)
{
	if (node.name () != state_node_name ()) {
		error << string_compose (_("%1: bad node sent to set_state"), name ()) << endmsg;
		return -1;
	}
	if (XMLNode const* sn = node.child (X_("CincelState"))) {
		ArtesaCincel::State s;
		for (auto const& c : sn->children ()) {
			if (c->name () == X_("Slider")) {
				int    index;
				double v;
				if (c->get_property (X_("index"), index) && c->get_property (X_("value"), v)) {
					s.sliders.push_back (std::make_pair (index + 1, v));
				}
			} else if (c->name () == X_("Serialize")) {
				gsize size = 0;
				if (guchar* buf = g_base64_decode (c->child_content ().c_str (), &size)) {
					s.data.assign ((const char*)buf, size);
					g_free (buf);
				}
			}
		}
		if (_dsp) {
			EnginePtr e (make_engine (s));
			/* what was set before belongs to the old state */
			show_values_of (s);
			use_engine (std::move (e));
		} else {
			*_state = s;
			show_values_of (s);
		}
	}
	return Plugin::set_state (node, version);
}

/* presets: one XML file for each */

std::string
ArtesaCincelPlugin::preset_dir ()
{
	return Glib::build_filename (ARDOUR::user_config_directory (), X_("presets"), X_("artesa"), X_("cincel"));
}

std::string
ArtesaCincelPlugin::preset_file (std::string const& name)
{
	return Glib::build_filename (preset_dir (), legalize_for_path (name) + ".xml");
}

void
ArtesaCincelPlugin::find_presets ()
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
ArtesaCincelPlugin::load_preset (PresetRecord r)
{
	if (r.uri.compare (0, 7, X_("artesa:")) != 0) {
		return false;
	}
	XMLTree t;
	if (!t.read (r.uri.substr (7)) || set_state (*t.root (), Stateful::loading_state_version)) {
		return false;
	}
	for (uint32_t i = 0; i < parameter_count (); ++i) {
		PresetPortSetValue (i, get_parameter (i)); /* EMIT SIGNAL */
	}
	return Plugin::load_preset (r);
}

std::string
ArtesaCincelPlugin::do_save_preset (std::string name)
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
ArtesaCincelPlugin::do_remove_preset (std::string name)
{
	g_unlink (preset_file (name).c_str ());
}

/* ****************************************************************************/

ArtesaCincelPluginInfo::ArtesaCincelPluginInfo ()
{
	type      = ARDOUR::ArtesaFX;
	name      = "Cincel";
	unique_id = ArtesaCincelPlugin::id ();
	creator   = "Eloy Platas";
	path      = "/NOPATH";
	category  = "EQ";
	n_inputs  = ChanCount (DataType::AUDIO, 2);
	n_outputs = ChanCount (DataType::AUDIO, 2);
}

PluginPtr
ArtesaCincelPluginInfo::load (Session& session)
{
	try {
		PluginPtr plugin (new ArtesaCincelPlugin (session.engine (), session));
		plugin->set_info (PluginInfoPtr (new ArtesaCincelPluginInfo (*this)));
		return plugin;
	} catch (failed_constructor&) {
	}
	return PluginPtr ();
}

std::vector<Plugin::PresetRecord>
ArtesaCincelPluginInfo::get_presets (bool /*user_only*/) const
{
	/* known once there is an instance */
	return std::vector<Plugin::PresetRecord> ();
}
