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

#include <algorithm>
#include <cmath>
#include <list>
#include <thread>

#include <glib/gstdio.h>

#include <glibmm/fileutils.h>
#include <glibmm/miscutils.h>

#include "pbd/compose.h"
#include "pbd/error.h"
#include "pbd/failed_constructor.h"
#include "pbd/pthread_utils.h"
#include "pbd/semutils.h"
#include "pbd/xml++.h"

#include "ardour/artesa_prensa_plugin.h"
#include "ardour/audio_buffer.h"
#include "ardour/audioengine.h"
#include "ardour/buffer_set.h"
#include "ardour/filesystem_paths.h"
#include "ardour/session.h"
#include "ardour/utils.h"

#include "pbd/i18n.h"

using namespace ARDOUR;
using namespace PBD;

using ArtesaPrensa::Param;
using ArtesaPrensa::params;

/* ****************************************************************************
 * the thread that makes engines while others play
 */

namespace ARDOUR {

class ArtesaPrensaBuilder
{
public:
	static ArtesaPrensaBuilder& instance ()
	{
		/* never deleted, plugins can outlive static objects */
		static ArtesaPrensaBuilder* b = new ArtesaPrensaBuilder;
		return *b;
	}

	void add (ArtesaPrensaPlugin* p)
	{
		PBD::Mutex::Lock lm (_lock);
		_plugins.push_back (p);
	}

	/** waits if something is being made */
	void remove (ArtesaPrensaPlugin* p)
	{
		PBD::Mutex::Lock lm (_lock);
		_plugins.remove (p);
	}

	/** realtime safe */
	void wake () { _wake.signal (); }

private:
	ArtesaPrensaBuilder ()
		: _wake ("artesa-prensa", 0)
	{
		std::thread (&ArtesaPrensaBuilder::run, this).detach ();
	}

	void run ()
	{
		pthread_set_name ("ArtesaPrensa");
		while (true) {
			_wake.wait ();
			for (bool more = true; more;) {
				g_usleep (10000);
				more = false;
				PBD::Mutex::Lock lm (_lock);
				for (auto const& p : _plugins) {
					more |= !p->rebuild ();
				}
			}
		}
	}

	PBD::Mutex                     _lock;
	std::list<ArtesaPrensaPlugin*> _plugins;
	PBD::Semaphore                 _wake;
};

} // namespace ARDOUR

/* ****************************************************************************
 * parameters
 */

static uint32_t
os_index () /* Plugin has an oversampling () of its own */
{
	static uint32_t const i = ArtesaPrensa::find_param ("os");
	return i;
}

std::vector<ParameterDescriptor> const&
ArtesaPrensaPlugin::descriptors ()
{
	static std::vector<ParameterDescriptor> const all = [] () {
		std::vector<ParameterDescriptor> rv;
		for (Param const& p : params ()) {
			ParameterDescriptor d;
			d.label  = p.label;
			d.lower  = p.lower;
			d.upper  = p.upper;
			d.normal = p.normal;
			if (p.kind == Param::Toggle) {
				d.toggled = true;
			} else if (p.kind == Param::Choice) {
				d.enumeration = d.integer_step = true;
				d.scale_points                 = std::shared_ptr<ScalePoints> (new ScalePoints);
				for (size_t i = 0; i < p.choices.size (); ++i) {
					d.scale_points->insert (std::make_pair (p.choices[i], (float)i));
				}
			} else {
				d.logarithmic = p.centre > p.lower && p.lower > 0;
				switch (p.text) {
					case Param::Decibel:
					case Param::SignedDecibel: d.print_fmt = "%.1f dB"; break;
					case Param::HighPass:
					case Param::LowPass:       d.unit = ParameterDescriptor::HZ; break;
					case Param::Milliseconds:  d.print_fmt = p.upper < 1 ? "%.2f ms" : "%.1f ms"; break;
					case Param::Hold:          d.print_fmt = "%.1f ms"; break;
					case Param::Ratio:         d.print_fmt = "%.1f:1"; break;
					case Param::Percent:       d.print_fmt = "%.2f"; break;
					case Param::Tenths:        d.print_fmt = "%.1f"; break;
				}
			}
			d.update_steps ();
			rv.push_back (d);
		}
		return rv;
	}();
	return all;
}

ArtesaPrensaPlugin::ArtesaPrensaPlugin (AudioEngine& engine, Session& session)
	: Plugin (engine, session)
{
	init ();
}

ArtesaPrensaPlugin::ArtesaPrensaPlugin (const ArtesaPrensaPlugin& other)
	: Plugin (other)
{
	init ();
	for (size_t i = 0; i < params ().size (); ++i) {
		_values[i] = other._values[i].load ();
	}
	_edits_side = other._edits_side.load ();
	_match      = other.match_state ();
}

ArtesaPrensaPlugin::~ArtesaPrensaPlugin ()
{
	ArtesaPrensaBuilder::instance ().remove (this);
}

void
ArtesaPrensaPlugin::init ()
{
	size_t const n = params ().size ();
	_values.reset (new std::atomic<float>[n]);
	for (size_t i = 0; i < n; ++i) {
		_values[i] = params ()[i].normal;
	}
	_n_channels = 0;
	_latency    = 0;
	_silence    = false;
	_edits_side = false;
	_rate       = 0;
	_asked      = 0;
	_output_configs.insert (1);
	_output_configs.insert (2);
	ArtesaPrensaBuilder::instance ().add (this);
}

std::string
ArtesaPrensaPlugin::get_docs () const
{
	return _("Compressor with nine modes: Clean, FET, Diode, Opto, Vari-Mu, Bus, Glue, Distressor and Brickwall. Left/right or mid/side.");
}

std::string
ArtesaPrensaPlugin::get_parameter_docs (uint32_t p) const
{
	return p < params ().size () ? ArtesaPrensa::help (params ()[p].id) : "";
}

uint32_t
ArtesaPrensaPlugin::parameter_count () const
{
	return params ().size ();
}

float
ArtesaPrensaPlugin::default_value (uint32_t p)
{
	return p < params ().size () ? params ()[p].normal : 0;
}

void
ArtesaPrensaPlugin::set_parameter (uint32_t p, float val, sampleoffset_t when)
{
	if (p >= params ().size ()) {
		return;
	}
	Param const& d (params ()[p]);
	/* also false for NaN */
	if (!(val >= d.lower)) {
		val = d.lower;
	}
	val = std::min (val, d.upper);
	if (d.kind != Param::Dial) {
		val = rintf (val);
	}
	if (_values[p].exchange (val) == val) {
		return;
	}
	if (p == os_index ()) {
		_asked = g_get_monotonic_time ();
		ArtesaPrensaBuilder::instance ().wake ();
	}
	Plugin::set_parameter (p, val, when);
}

float
ArtesaPrensaPlugin::get_parameter (uint32_t p) const
{
	return p < params ().size () ? _values[p].load () : 0;
}

std::vector<float>
ArtesaPrensaPlugin::values () const
{
	std::vector<float> v (params ().size ());
	for (size_t i = 0; i < v.size (); ++i) {
		v[i] = _values[i];
	}
	return v;
}

int
ArtesaPrensaPlugin::get_parameter_descriptor (uint32_t p, ParameterDescriptor& desc) const
{
	if (p >= params ().size ()) {
		return -1;
	}
	desc = descriptors ()[p];
	return 0;
}

uint32_t
ArtesaPrensaPlugin::nth_parameter (uint32_t p, bool& ok) const
{
	ok = p < params ().size ();
	return ok ? p : 0;
}

std::string
ArtesaPrensaPlugin::describe_parameter (Evoral::Parameter which)
{
	if (which.type () == PluginAutomation && which.id () < params ().size ()) {
		return params ()[which.id ()].label;
	}
	return "??";
}

bool
ArtesaPrensaPlugin::print_parameter (uint32_t p, std::string& s) const
{
	if (p >= params ().size ()) {
		return false;
	}
	s = params ()[p].print (_values[p]);
	return true;
}

std::shared_ptr<ScalePoints>
ArtesaPrensaPlugin::get_scale_points (uint32_t p) const
{
	return p < params ().size () ? descriptors ()[p].scale_points : std::shared_ptr<ScalePoints> ();
}

std::set<Evoral::Parameter>
ArtesaPrensaPlugin::automatable () const
{
	std::set<Evoral::Parameter> rv;
	for (size_t i = 0; i < params ().size (); ++i) {
		if (i != os_index ()) {
			rv.insert (rv.end (), Evoral::Parameter (PluginAutomation, 0, i));
		}
	}
	return rv;
}

/* ****************************************************************************
 * the engine
 */

ArtesaPrensaPlugin::EnginePtr
ArtesaPrensaPlugin::engine () const
{
	PBD::Mutex::Lock lm (_lock);
	return _dsp;
}

std::string
ArtesaPrensaPlugin::match_state () const
{
	EnginePtr const e (engine ());
	return e ? e->match_state () : _match;
}

/** With _make_lock */
void
ArtesaPrensaPlugin::make_engine (bool fade_in)
{
	std::vector<float> const v (values ());
	EnginePtr                e (new ArtesaPrensa::Engine (_rate, &v[0], fade_in));
	e->set_match_state (match_state ());
	e->silence (); /* Match, if it is on, starts with its gain */
	samplecnt_t const l = e->latency (&v[0]);
	{
		PBD::Mutex::Lock lm (_lock);
		_now.resize (v.size ());
		for (auto& b : _buf) {
			b.resize (chunk);
		}
		_dsp.swap (e);
		_latency = l;
		_silence = false;
	}
	/* the old one is deleted here, without the lock, or when the window is done with it */
}

void
ArtesaPrensaPlugin::activate ()
{
	if (!ArtesaPrensa::Engine::cpu_ok ()) {
		return;
	}
	PBD::Mutex::Lock lm (_make_lock);
	double const             rate = _engine.sample_rate ();
	std::vector<float> const v (values ());
	if (_dsp && rate == _rate && _dsp->fits (&v[0])) {
		/* without what was heard before it was turned off */
		_latency = _dsp->latency (&v[0]);
		_silence = true;
		return;
	}
	_rate = rate;
	make_engine (false);
}

/** From the builder's thread.
 * @return false if it is too soon: the old engine sees the change too, and needs a moment to go quiet */
bool
ArtesaPrensaPlugin::rebuild ()
{
	PBD::Mutex::Lock lm (_make_lock);
	if (!_dsp || _dsp->fits (&values ()[0])) {
		return true;
	}
	if (g_get_monotonic_time () - _asked < 60000) {
		return false;
	}
	make_engine (true);
	return true;
}

void
ArtesaPrensaPlugin::match_measured ()
{
	_session.set_dirty ();
}

/* ****************************************************************************
 * audio
 */

bool
ArtesaPrensaPlugin::match_variable_io (ChanCount& in, ChanCount& aux_in, ChanCount& out)
{
	const uint32_t n = std::min<uint32_t> (in.n_audio (), 2);
	if (n == 0) {
		return false;
	}
	_output_configs.clear ();
	_output_configs.insert (n);
	in = out = ChanCount (DataType::AUDIO, n);
	return true;
}

bool
ArtesaPrensaPlugin::reconfigure_io (ChanCount in, ChanCount /*aux_in*/, ChanCount out)
{
	const uint32_t n = in.n_audio ();
	if (n < 1 || n > 2 || out.n_audio () != n) {
		return false;
	}
	if (_info) {
		_info->n_outputs = ChanCount (DataType::AUDIO, n);
		_info->n_inputs  = ChanCount (DataType::AUDIO, n + n_side);
	}
	_n_channels = n;
	return true;
}

Plugin::IOPortDescription
ArtesaPrensaPlugin::describe_io_port (DataType dt, bool input, uint32_t id) const
{
	uint32_t const nc = _n_channels ? _n_channels.load () : 2;
	if (dt == DataType::AUDIO && input && id >= nc) {
		uint32_t const c = id - nc;
		return IOPortDescription (c ? _("Sidechain right") : _("Sidechain left"), true, _("Sidechain"), c, 1);
	}
	return Plugin::describe_io_port (dt, input, id);
}

int
ArtesaPrensaPlugin::connect_and_run (BufferSet& bufs,
                                     samplepos_t start, samplepos_t end, double speed,
                                     ChanMapping const& in_map, ChanMapping const& out_map,
                                     pframes_t nframes, samplecnt_t offset)
{
	Plugin::connect_and_run (bufs, start, end, speed, in_map, out_map, nframes, offset);

	uint32_t const nc = _n_channels;
	float const*   src[2 + n_side];
	float*         dst[2] = { 0, 0 };
	for (uint32_t c = 0; c < nc + n_side; ++c) {
		bool           valid;
		uint32_t const idx = in_map.get (DataType::AUDIO, c, &valid);
		src[c]             = valid ? bufs.get_audio (idx).data (offset) : 0;
	}
	for (uint32_t c = 0; c < nc; ++c) {
		bool           valid;
		uint32_t const idx = out_map.get (DataType::AUDIO, c, &valid);
		dst[c]             = valid ? bufs.get_audio (idx).data (offset) : 0;
	}

	PBD::Mutex::Lock lm (_lock);
	if (nc == 0 || !_dsp) {
		/* no engine: this processor cannot run it, and the sound goes through as it is */
		return 0;
	}
	if (_silence.exchange (false)) {
		_dsp->silence ();
	}
	for (size_t i = 0; i < _now.size (); ++i) {
		_now[i] = _values[i];
	}

	/* a sidechain in mono is for both sides */
	float const* const key[2] = { src[nc] ? src[nc] : src[nc + 1], src[nc + 1] ? src[nc + 1] : src[nc] };

	for (pframes_t done = 0; done < nframes;) {
		pframes_t const n = std::min<pframes_t> (chunk, nframes - done);
		for (uint32_t c = 0; c < 2; ++c) {
			/* a mono track is a stereo one with the same on both sides */
			if (float const* s = src[std::min (c, nc - 1)]) {
				std::copy (s + done, s + done + n, _buf[c].begin ());
			} else {
				std::fill (_buf[c].begin (), _buf[c].begin () + n, 0.f);
			}
			if (key[c]) {
				std::copy (key[c] + done, key[c] + done + n, _buf[2 + c].begin ());
			}
		}
		_dsp->process (&_now[0], &_buf[0][0], &_buf[1][0], key[0] ? &_buf[2][0] : 0, key[1] ? &_buf[3][0] : 0, n);
		for (uint32_t c = 0; c < nc; ++c) {
			if (dst[c]) {
				std::copy (_buf[c].begin (), _buf[c].begin () + n, dst[c] + done);
			}
		}
		done += n;
	}
	_latency = _dsp->latency (&_now[0]);
	return 0;
}

/* ****************************************************************************
 * state
 */

void
ArtesaPrensaPlugin::add_state (XMLNode* root) const
{
	XMLNode* sn = new XMLNode (X_("PrensaState"));
	for (size_t i = 0; i < params ().size (); ++i) {
		XMLNode* c = new XMLNode (X_("Control"));
		c->set_property (X_("id"), params ()[i].id);
		c->set_property (X_("value"), _values[i].load ());
		sn->add_child_nocopy (*c);
	}
	std::string const m = match_state ();
	if (!m.empty ()) {
		sn->set_property (X_("match"), m);
	}
	if (_edits_side) {
		sn->set_property (X_("edits-side"), true);
	}
	root->add_child_nocopy (*sn);
}

int
ArtesaPrensaPlugin::set_state (const XMLNode& node, int version)
{
	if (node.name () != state_node_name ()) {
		error << string_compose (_("%1: bad node sent to set_state"), name ()) << endmsg;
		return -1;
	}
	if (XMLNode const* sn = node.child (X_("PrensaState"))) {
		std::vector<float> v;
		for (auto const& p : params ()) {
			v.push_back (p.normal);
		}
		for (auto const& c : sn->children ()) {
			std::string id;
			float       x;
			if (c->name () != X_("Control") || !c->get_property (X_("id"), id) || !c->get_property (X_("value"), x)) {
				continue;
			}
			int const p = ArtesaPrensa::find_param (id);
			if (p >= 0 && x >= params ()[p].lower && x <= params ()[p].upper) {
				v[p] = params ()[p].kind == Param::Dial ? x : rintf (x);
			}
		}
		for (size_t i = 0; i < v.size (); ++i) {
			_values[i] = v[i];
		}
		bool side = false;
		sn->get_property (X_("edits-side"), side);
		_edits_side = side;

		std::string m;
		sn->get_property (X_("match"), m);
		{
			PBD::Mutex::Lock lm (_make_lock);
			if (_dsp) {
				_dsp->set_match_state (m);
				if (!_dsp->fits (&v[0])) {
					_asked = g_get_monotonic_time ();
					ArtesaPrensaBuilder::instance ().wake ();
				}
			}
			_match = m;
		}
	}
	return Plugin::set_state (node, version);
}

/* presets: one XML file for each */

std::string
ArtesaPrensaPlugin::preset_dir ()
{
	return Glib::build_filename (ARDOUR::user_config_directory (), X_("presets"), X_("artesa"), X_("prensa"));
}

std::string
ArtesaPrensaPlugin::preset_file (std::string const& name)
{
	return Glib::build_filename (preset_dir (), legalize_for_path (name) + ".xml");
}

void
ArtesaPrensaPlugin::find_presets ()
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
ArtesaPrensaPlugin::load_preset (PresetRecord r)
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
ArtesaPrensaPlugin::do_save_preset (std::string name)
{
	if (g_mkdir_with_parents (preset_dir ().c_str (), 0755) != 0) {
		return "";
	}
	XMLNode& state = get_state ();
	if (XMLNode* sn = state.child (X_("PrensaState"))) {
		/* that was measured with this music */
		sn->remove_property (X_("match"));
	}
	state.set_property (X_("preset-name"), name);
	const std::string f = preset_file (name);
	XMLTree           t;
	t.set_root (&state);
	return t.write (f) ? std::string (X_("artesa:")) + f : "";
}

void
ArtesaPrensaPlugin::do_remove_preset (std::string name)
{
	g_unlink (preset_file (name).c_str ());
}

/* ****************************************************************************/

ArtesaPrensaPluginInfo::ArtesaPrensaPluginInfo ()
{
	type      = ARDOUR::ArtesaFX;
	name      = "Prensa";
	unique_id = ArtesaPrensaPlugin::id ();
	creator   = "Eloy Platas";
	path      = "/NOPATH";
	category  = "Dynamics";
	n_inputs  = ChanCount (DataType::AUDIO, 2 + 2); // with the sidechain
	n_outputs = ChanCount (DataType::AUDIO, 2);
}

PluginPtr
ArtesaPrensaPluginInfo::load (Session& session)
{
	try {
		PluginPtr plugin (new ArtesaPrensaPlugin (session.engine (), session));
		plugin->set_info (PluginInfoPtr (new ArtesaPrensaPluginInfo (*this)));
		return plugin;
	} catch (failed_constructor&) {
	}
	return PluginPtr ();
}

std::vector<Plugin::PresetRecord>
ArtesaPrensaPluginInfo::get_presets (bool /*user_only*/) const
{
	/* known once there is an instance */
	return std::vector<Plugin::PresetRecord> ();
}
