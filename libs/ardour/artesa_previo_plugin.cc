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
#include <list>
#include <mutex>
#include <thread>

#include <glib.h>
#include <glib/gstdio.h>

#include <glibmm/fileutils.h>
#include <glibmm/miscutils.h>

#include "pbd/compose.h"
#include "pbd/error.h"
#include "pbd/failed_constructor.h"
#include "pbd/mutex.h"
#include "pbd/pthread_utils.h"
#include "pbd/semutils.h"
#include "pbd/xml++.h"

#include "ardour/artesa_previo_plugin.h"
#include "ardour/audio_buffer.h"
#include "ardour/audioengine.h"
#include "ardour/buffer_set.h"
#include "ardour/dB.h"
#include "ardour/filesystem_paths.h"
#include "ardour/session.h"
#include "ardour/utils.h"

#include "pbd/i18n.h"

using namespace ARDOUR;
using namespace PBD;

/* ****************************************************************************
 * the thread that makes the preamps, one for all instances
 */

namespace ARDOUR {

class ArtesaPrevioBuilder
{
public:
	static ArtesaPrevioBuilder& instance ()
	{
		/* never deleted, plugins can outlive static objects */
		static ArtesaPrevioBuilder* b = new ArtesaPrevioBuilder;
		return *b;
	}

	void add (ArtesaPrevioPlugin* p)
	{
		PBD::Mutex::Lock lm (_lock);
		_plugins.push_back (p);
	}

	/** waits if something is being made */
	void remove (ArtesaPrevioPlugin* p)
	{
		PBD::Mutex::Lock lm (_lock);
		_plugins.remove (p);
	}

	/** realtime safe */
	void wake () { _wake.signal (); }

private:
	ArtesaPrevioBuilder ()
		: _wake ("artesa-previo", 0)
	{
		std::thread (&ArtesaPrevioBuilder::run, this).detach ();
	}

	void run ()
	{
		pthread_set_name ("ArtesaPrevio");
		while (true) {
			_wake.wait ();
			PBD::Mutex::Lock lm (_lock);
			for (auto const& p : _plugins) {
				p->build_core ();
			}
		}
	}

	PBD::Mutex                     _lock;
	std::list<ArtesaPrevioPlugin*> _plugins;
	PBD::Semaphore                 _wake;
};

} // namespace ARDOUR

/* ****************************************************************************/

static const char* const symbols[] = {
	"type", "engine", "pad", "gain", "comp", "output", "mix", "delta", "invert", "os", "osfilter", "match"
};

static const float pad_gain[] = { -20, 0, 10 };

ParameterDescriptor const*
ArtesaPrevioPlugin::descriptors ()
{
	static ParameterDescriptor d[N_Parameters];
	static std::once_flag      once;

	std::call_once (once, [] () {
		auto range = [] (Parameter p, std::string const& label, float lower, float upper, float normal, const char* fmt) {
			d[p].label     = label;
			d[p].lower     = lower;
			d[p].upper     = upper;
			d[p].normal    = normal;
			d[p].print_fmt = fmt;
			d[p].update_steps ();
		};
		auto choice = [] (Parameter p, std::string const& label, float normal, std::vector<std::string> const& names) {
			d[p].label        = label;
			d[p].lower        = 0;
			d[p].upper        = names.size () - 1;
			d[p].normal       = normal;
			d[p].integer_step = true;
			d[p].enumeration  = true;
			d[p].scale_points = std::shared_ptr<ScalePoints> (new ScalePoints);
			for (size_t i = 0; i < names.size (); ++i) {
				d[p].scale_points->insert (std::make_pair (names[i], (float)i));
			}
			d[p].update_steps ();
		};
		auto toggle = [] (Parameter p, std::string const& label) {
			d[p].label   = label;
			d[p].lower   = 0;
			d[p].upper   = 1;
			d[p].normal  = 0;
			d[p].toggled = true;
			d[p].update_steps ();
		};
		choice (Type, _("Type"), 0, { "Brit", "N-Type", "FSF", "A-Type" });
		choice (Engine, _("Engine"), 0, { "Standard", "Circuit" });
		choice (Pad, _("Pad"), 1, { "-20 dB", "Unity", "+10 dB" });
		range (Gain, _("Gain"), -12, 24, 0, "%.1f dB");
		toggle (Comp, _("Gain Comp"));
		range (Output, _("Output"), -24, 24, 0, "%.1f dB");
		range (Mix, _("Dry/Wet"), 0, 100, 100, "%.0f %%");
		toggle (Delta, _("Delta"));
		toggle (Invert, _("Invert Phase"));
		choice (Oversampling, _("Oversampling"), 0, { "1x", "2x", "4x", "8x" });
		choice (Filter, _("Oversampling Filter"), 0, { "IIR", "FIR" });
		range (Match, _("Match Gain"), -36, 36, 0, "%+.1f dB");
	});
	return d;
}

ArtesaPrevioPlugin::ArtesaPrevioPlugin (AudioEngine& engine, Session& session)
	: Plugin (engine, session)
	, _retired (32)
{
	init ();
}

ArtesaPrevioPlugin::ArtesaPrevioPlugin (const ArtesaPrevioPlugin& other)
	: Plugin (other)
	, _retired (32)
{
	init ();
	for (uint32_t i = 0; i < N_Parameters; ++i) {
		_values[i] = other.value (i);
	}
}

ArtesaPrevioPlugin::~ArtesaPrevioPlugin ()
{
	ArtesaPrevioBuilder::instance ().remove (this);
	Core* c;
	while (_retired.read (&c, 1) == 1) {
		delete c;
	}
	delete _pending.exchange (0);
	delete _next;
	delete _cur;
}

void
ArtesaPrevioPlugin::init ()
{
	for (uint32_t i = 0; i < N_Parameters; ++i) {
		_values[i] = descriptors ()[i].normal;
	}
	for (auto& p : _peak) {
		p[0] = p[1] = 0;
	}
	_n_channels = 0;
	_output_configs.insert (1);
	_output_configs.insert (2);

	_used = _dirty = _building = _clear_request = false;
	_pending                                    = 0;
	_cur = _next = 0;
	_have_built  = false;
	_ran         = false;
	_fade_pos    = 0;
	_comp        = 0;
	_match_state    = Idle;
	_match_db       = 0;
	_match_progress = 0;

	_rate        = _session.nominal_sample_rate ();
	_fade_len    = _rate * .02;
	_comp_coef   = 1. - exp (-1. / (.04 * _rate));
	_loudness[0].design (_rate);
	_loudness[1].design (_rate);
	match_restart ();
	_max_latency = 0;
	for (int i = 0; i < 4; ++i) {
		for (int linear = 0; linear < 2; ++linear) {
			_latency[i][linear] = ArtesaPrevio::latency (_rate, 1 << i, linear);
			_max_latency        = std::max (_max_latency, _latency[i][linear]);
		}
	}
	ArtesaPrevioBuilder::instance ().add (this);
}

/* ****************************************************************************
 * parameters
 */

std::string
ArtesaPrevioPlugin::get_docs () const
{
	return _("Four preamps with transformers: gain, colour and saturation. Type picks the preamp, Engine how much of its circuit is simulated.");
}

std::string
ArtesaPrevioPlugin::get_parameter_docs (uint32_t p) const
{
	switch (p) {
		case Type:
			return _("Brit: clean until it clips. N-Type: transistors and transformers, more harmonics. FSF: transformers, thick. A-Type: forward, with punch.");
		case Engine:
			return _("Standard: the lightest one. Circuit: a simplified circuit, light too.");
		case Pad:
			return _("Added to the gain into the preamp.");
		case Gain:
			return _("How hard the preamp is driven.");
		case Comp:
			return _("Takes gain and pad off again after the preamp, so that you hear the colour and not the level. Match Gain adds what is lost when it saturates.");
		case Output:
			return _("Level of the processed sound. The dry one does not change.");
		case Mix:
			return _("0 %: dry only. 100 %: processed only.");
		case Delta:
			return _("Hear only what the preamp adds or takes away.");
		case Invert:
			return _("Inverts the polarity of the processed sound, not of the dry one.");
		case Oversampling:
			return _("Less aliasing with a lot of gain, for more CPU.");
		case Filter:
			return _("IIR: some samples of latency. FIR: keeps the phase, with more latency.");
		case Match:
			return _("Measures some seconds of sound and sets Gain Comp so that the processed sound is as loud as the dry one. It does not move afterwards: measure again when you change type, engine or gain.");
		default:
			break;
	}
	return "";
}

float
ArtesaPrevioPlugin::default_value (uint32_t p)
{
	return p < N_Parameters ? descriptors ()[p].normal : 0;
}

void
ArtesaPrevioPlugin::set_parameter (uint32_t p, float val, sampleoffset_t when)
{
	if (p >= N_Parameters) {
		return;
	}
	ParameterDescriptor const& d = descriptors ()[p];
	/* also false for NaN */
	if (!(val >= d.lower)) {
		val = d.lower;
	}
	val = std::min (val, d.upper);
	if (d.integer_step) {
		val = rintf (val);
	}
	if (_values[p].exchange (val) == val) {
		return;
	}
	if (p == Type || p == Engine || p == Oversampling || p == Filter) {
		want_core ();
	}
	Plugin::set_parameter (p, val, when);
}

float
ArtesaPrevioPlugin::get_parameter (uint32_t p) const
{
	return p < N_Parameters ? value (p) : 0;
}

int
ArtesaPrevioPlugin::get_parameter_descriptor (uint32_t p, ParameterDescriptor& desc) const
{
	if (p >= N_Parameters) {
		return -1;
	}
	desc = descriptors ()[p];
	return 0;
}

uint32_t
ArtesaPrevioPlugin::nth_parameter (uint32_t p, bool& ok) const
{
	ok = p < N_Parameters;
	return ok ? p : 0;
}

std::string
ArtesaPrevioPlugin::describe_parameter (Evoral::Parameter which)
{
	if (which.type () == PluginAutomation && which.id () < N_Parameters) {
		return descriptors ()[which.id ()].label;
	}
	return "??";
}

std::shared_ptr<ScalePoints>
ArtesaPrevioPlugin::get_scale_points (uint32_t p) const
{
	return p < N_Parameters ? descriptors ()[p].scale_points : std::shared_ptr<ScalePoints> ();
}

std::set<Evoral::Parameter>
ArtesaPrevioPlugin::automatable () const
{
	/* not what changes the latency, nor what is measured */
	std::set<Evoral::Parameter> rv;
	for (uint32_t i = 0; i < N_Parameters; ++i) {
		if (i != Engine && i != Oversampling && i != Filter && i != Match) {
			rv.insert (rv.end (), Evoral::Parameter (PluginAutomation, 0, i));
		}
	}
	return rv;
}

float
ArtesaPrevioPlugin::drive () const
{
	return value (Gain) + pad_gain[(int)value (Pad)];
}

ArtesaPrevio::Setup
ArtesaPrevioPlugin::wanted () const
{
	ArtesaPrevio::Setup s;
	s.kind         = ArtesaPrevio::Brit + (int)value (Type);
	s.engine       = value (Engine);
	s.oversampling = 1 << (int)value (Oversampling);
	s.linear       = on (Filter);
	return s;
}

samplecnt_t
ArtesaPrevioPlugin::plugin_latency () const
{
	int const f = factor ();
	return _latency[f >= 8 ? 3 : f >= 4 ? 2 : f >= 2 ? 1 : 0][on (Filter)];
}

/* ****************************************************************************
 * cores
 */

/** Realtime safe */
void
ArtesaPrevioPlugin::want_core ()
{
	if (_used) {
		_dirty = true;
		ArtesaPrevioBuilder::instance ().wake ();
	}
}

/** In the thread of the builder */
void
ArtesaPrevioPlugin::build_core ()
{
	Core* c;
	while (_retired.read (&c, 1) == 1) {
		delete c;
	}
	_building = true;
	if (_dirty.exchange (false)) {
		ArtesaPrevio::Setup const s = wanted ();
		if (!_have_built || s != _built) {
			_built      = s;
			_have_built = true;
			c           = new Core (_rate, s);
			c->reset (drive ());
			/* one that the audio thread did not take is not needed any more */
			delete _pending.exchange (c);
		}
	}
	_building = false;
}

void
ArtesaPrevioPlugin::activate ()
{
	/* start without what was heard before it was turned off */
	_clear_request = true;
	if (!_used.exchange (true)) {
		want_core ();
	}
}

/** Audio thread: change to a new core, if there is one */
void
ArtesaPrevioPlugin::take_core ()
{
	if (_dirty || _building || !_cur) {
		/* what is not live gets the sound that it asked for from the start */
		bool const live = _engine.in_process_thread () && !_engine.freewheeling ();
		if (!live) {
			for (int i = 0; i < 5000 && (_dirty || _building); ++i) {
				g_usleep (1000);
			}
		}
	}
	if (_next) {
		return;
	}
	if (Core* c = _pending.exchange (0)) {
		if (_cur && _ran) {
			_next     = c;
			_fade_pos = 0;
		} else {
			if (_cur) {
				_retired.write (&_cur, 1);
				ArtesaPrevioBuilder::instance ().wake ();
			}
			_cur = c;
		}
	}
}

/* ****************************************************************************
 * audio
 */

bool
ArtesaPrevioPlugin::match_variable_io (ChanCount& in, ChanCount& aux_in, ChanCount& out)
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
ArtesaPrevioPlugin::reconfigure_io (ChanCount in, ChanCount /*aux_in*/, ChanCount out)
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

int
ArtesaPrevioPlugin::connect_and_run (BufferSet& bufs,
                                     samplepos_t start, samplepos_t end, double speed,
                                     ChanMapping const& in_map, ChanMapping const& out_map,
                                     pframes_t nframes, samplecnt_t offset)
{
	Plugin::connect_and_run (bufs, start, end, speed, in_map, out_map, nframes, offset);

	uint32_t const nc = _n_channels;
	if (nc == 0) {
		return 0;
	}
	if (!_used) {
		activate ();
	}
	take_core ();

	if (_clear_request.exchange (false) && _ran) {
		if (_next) {
			_retired.write (&_cur, 1);
			_cur  = _next;
			_next = 0;
			ArtesaPrevioBuilder::instance ().wake ();
		}
		if (_cur) {
			_cur->reset (drive ());
		}
		_ran = false;
	}

	float const mix      = value (Mix) / 100.f;
	float const delta    = on (Delta) ? 1.f : 0.f;
	float const polarity = on (Invert) ? -1.f : 1.f;

	if (!_ran) {
		_comp = comp_target ();
		_output.done (value (Output));
		_mix.done (mix);
		_delta.done (delta);
		_polarity.done (polarity);
	}
	_output.to (value (Output), _rate * .05);
	_mix.to (mix, _rate * .03);
	_delta.to (delta, _rate * .02);
	_polarity.to (polarity, _rate * .02);
	float const comp = comp_target ();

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

	uint32_t const chunk = Core::max_samples;
	float          wet_buf[2][chunk], dry_buf[2][chunk], wet_new[2][chunk], dry_new[2][chunk];
	float* const   wet[2] = { wet_buf[0], wet_buf[1] };
	float* const   dry[2] = { dry_buf[0], dry_buf[1] };
	float* const   wn[2]  = { wet_new[0], wet_new[1] };
	float* const   dn[2]  = { dry_new[0], dry_new[1] };
	float          in_peak[2] = { 0, 0 }, out_peak[2] = { 0, 0 };

	for (pframes_t done = 0; done < nframes;) {
		uint32_t const n = std::min<uint32_t> (chunk, nframes - done);

		for (uint32_t c = 0; c < nc; ++c) {
			for (uint32_t i = 0; i < n; ++i) {
				/* inf or NaN would stay in the filters */
				float const x = src[c] ? src[c][done + i] : 0.f;
				wet[c][i] = dry[c][i] = std::isfinite (x) ? x : 0.f;
				in_peak[c]            = std::max (in_peak[c], fabsf (wet[c][i]));
			}
		}

		if (_next) {
			for (uint32_t c = 0; c < nc; ++c) {
				memcpy (wn[c], wet[c], n * sizeof (float));
				memcpy (dn[c], wet[c], n * sizeof (float));
			}
		}
		if (_cur) {
			_cur->run (wet, dry, nc, n, drive ());
			_ran = true;
		} else {
			/* it is being made: the sound passes */
			for (uint32_t c = 0; c < nc; ++c) {
				if (dst[c]) {
					memcpy (dst[c] + done, wet[c], n * sizeof (float));
				}
				out_peak[c] = in_peak[c];
			}
			done += n;
			continue;
		}
		if (_next) {
			_next->run (wn, dn, nc, n, drive ());
			for (uint32_t i = 0; i < n; ++i) {
				float const g = std::min (1.f, (_fade_pos + i) / (float)_fade_len);
				for (uint32_t c = 0; c < nc; ++c) {
					wet[c][i] += g * (wn[c][i] - wet[c][i]);
					dry[c][i] += g * (dn[c][i] - dry[c][i]);
				}
			}
			_fade_pos += n;
			if (_fade_pos >= _fade_len) {
				_retired.write (&_cur, 1);
				_cur  = _next;
				_next = 0;
				ArtesaPrevioBuilder::instance ().wake ();
			}
		}

		if (measuring ()) {
			match_run (wet, dry, nc, n);
		}

		for (uint32_t i = 0; i < n; ++i) {
			_comp += (comp - _comp) * _comp_coef;
			float const g = dB_to_coefficient (_comp + _output.next ());
			float const m = _mix.next ();
			float const d = _delta.next ();
			float const p = _polarity.next ();
			for (uint32_t c = 0; c < nc; ++c) {
				/* delta and phase are for the processed sound only */
				float const x      = dry[c][i];
				float const branch = (wet[c][i] * g - d * x) * p;
				float       y      = x + m * (branch - x);
				if (!(fabsf (y) >= 1e-30f) || !std::isfinite (y)) {
					y = 0;
				}
				out_peak[c] = std::max (out_peak[c], fabsf (y));
				if (dst[c]) {
					dst[c][done + i] = y;
				}
			}
		}
		done += n;
	}

	for (uint32_t c = 0; c < 2; ++c) {
		uint32_t const s = std::min (c, nc - 1);
		if (in_peak[s] > _peak[0][c]) {
			_peak[0][c] = in_peak[s];
		}
		if (out_peak[s] > _peak[1][c]) {
			_peak[1][c] = out_peak[s];
		}
	}
	return 0;
}

/* ****************************************************************************
 * Match Gain
 */

void
ArtesaPrevioPlugin::Loudness::design (double rate)
{
	{
		double const G = 3.999843853973347, Q = 0.7071752369554196, f = 1681.974450955533;
		double const K = tan (M_PI * f / rate), Vh = pow (10., G / 20.), Vb = pow (Vh, 0.4996667741545416);
		double const a0 = 1 + K / Q + K * K;
		c[0][0]         = (Vh + Vb * K / Q + K * K) / a0;
		c[0][1]         = 2 * (K * K - Vh) / a0;
		c[0][2]         = (Vh - Vb * K / Q + K * K) / a0;
		c[0][3]         = 2 * (K * K - 1) / a0;
		c[0][4]         = (1 - K / Q + K * K) / a0;
	}
	{
		double const Q = 0.5003270373238773, f = 38.13547087602444;
		double const K = tan (M_PI * f / rate), a0 = 1 + K / Q + K * K;
		c[1][0]        = 1;
		c[1][1]        = -2;
		c[1][2]        = 1;
		c[1][3]        = 2 * (K * K - 1) / a0;
		c[1][4]        = (1 - K / Q + K * K) / a0;
	}
}

double
ArtesaPrevioPlugin::Loudness::weigh (int which, double x)
{
	for (int s = 0; s < 2; ++s) {
		double const* const k = c[s];
		double* const       q = z[which] + 2 * s;
		double const        y = k[0] * x + q[0];
		q[0]                  = k[1] * x - k[3] * y + q[1];
		q[1]                  = k[2] * x - k[4] * y;
		x                     = y;
	}
	return x;
}

void
ArtesaPrevioPlugin::match_restart ()
{
	for (auto& l : _loudness) {
		std::fill (&l.z[0][0], &l.z[0][0] + 8, 0);
	}
	_match_sum[0] = _match_sum[1] = _match_block[0] = _match_block[1] = 0;
	_match_pos = _match_len = 0;
	_match_wait             = _rate * .2; /* until gain and preamp have settled */
	_match_drive            = drive ();
	_match_progress         = 0;
}

/** Audio thread: the loudness of the preamp and of the dry sound. Quiet parts
 *  (below -60) do not count; a change of the preamp starts again. */
void
ArtesaPrevioPlugin::match_run (float* const* wet, float* const* dry, uint32_t nc, uint32_t n)
{
	int asked = Asked;
	if (_match_state.compare_exchange_strong (asked, Measuring) || _next || _dirty || _building || _match_drive != drive ()) {
		match_restart ();
	}
	uint32_t const block = _rate * .1;
	for (uint32_t i = 0; i < n; ++i) {
		for (uint32_t c = 0; c < nc; ++c) {
			double const w = _loudness[c].weigh (0, wet[c][i] + 1e-20);
			double const d = _loudness[c].weigh (1, dry[c][i] + 1e-20);
			_match_block[0] += w * w;
			_match_block[1] += d * d;
		}
		if (_match_wait > 0) {
			if (--_match_wait == 0) {
				_match_block[0] = _match_block[1] = 0;
			}
			continue;
		}
		if (++_match_pos < block) {
			continue;
		}
		if (_match_block[1] > 1e-6 * block * nc && _match_block[0] > 0) {
			_match_sum[0] += _match_block[0];
			_match_sum[1] += _match_block[1];
			++_match_len;
		}
		_match_block[0] = _match_block[1] = 0;
		_match_pos                        = 0;
		_match_progress                   = std::min (1.f, _match_len * .1f / match_time);
		if (_match_len >= rintf (match_time * 10)) {
			/* _match_sum[0] is without the compensation */
			float const db = 10 * log10 (_match_sum[1] / _match_sum[0]) + _match_drive;
			_match_db      = std::max (-36.f, std::min (36.f, db));
			int now        = Measuring; /* or it was given up, or asked for again */
			_match_state.compare_exchange_strong (now, Done);
			return;
		}
	}
}

/* ****************************************************************************
 * state
 */

void
ArtesaPrevioPlugin::add_state (XMLNode* root) const
{
	for (uint32_t i = 0; i < N_Parameters; ++i) {
		XMLNode* c = new XMLNode (X_("Parameter"));
		c->set_property (X_("symbol"), symbols[i]);
		c->set_property (X_("value"), value (i));
		root->add_child_nocopy (*c);
	}
}

int
ArtesaPrevioPlugin::set_state (const XMLNode& node, int version)
{
	if (node.name () != state_node_name ()) {
		error << string_compose (_("%1: bad node sent to set_state"), name ()) << endmsg;
		return -1;
	}
	_values[Match] = 0; /* not in older ones */
	for (auto const& c : node.children ()) {
		std::string symbol;
		float       v;
		if (c->name () != X_("Parameter") || !c->get_property (X_("symbol"), symbol) || !c->get_property (X_("value"), v)) {
			continue;
		}
		for (uint32_t p = 0; p < N_Parameters; ++p) {
			ParameterDescriptor const& d = descriptors ()[p];
			if (p == Engine && symbol == symbols[p] && v == 2) {
				v = ArtesaPrevio::Reduced; /* there was Circuit HQ */
			}
			if (symbol == symbols[p] && v >= d.lower && v <= d.upper) {
				_values[p] = d.integer_step ? rintf (v) : v;
			}
		}
	}
	want_core ();
	return Plugin::set_state (node, version);
}

/* presets: one XML file for each */

std::string
ArtesaPrevioPlugin::preset_dir ()
{
	return Glib::build_filename (ARDOUR::user_config_directory (), X_("presets"), X_("artesa"), X_("previo"));
}

std::string
ArtesaPrevioPlugin::preset_file (std::string const& name)
{
	return Glib::build_filename (preset_dir (), legalize_for_path (name) + ".xml");
}

void
ArtesaPrevioPlugin::find_presets ()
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
ArtesaPrevioPlugin::load_preset (PresetRecord r)
{
	if (r.uri.compare (0, 7, X_("artesa:")) != 0) {
		return false;
	}
	XMLTree t;
	if (!t.read (r.uri.substr (7)) || set_state (*t.root (), Stateful::loading_state_version)) {
		return false;
	}
	for (uint32_t i = 0; i < N_Parameters; ++i) {
		PresetPortSetValue (i, value (i)); /* EMIT SIGNAL */
	}
	return Plugin::load_preset (r);
}

std::string
ArtesaPrevioPlugin::do_save_preset (std::string name)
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
ArtesaPrevioPlugin::do_remove_preset (std::string name)
{
	g_unlink (preset_file (name).c_str ());
}

/* ****************************************************************************/

ArtesaPrevioPluginInfo::ArtesaPrevioPluginInfo ()
{
	type      = ARDOUR::ArtesaFX;
	name      = "Previo";
	unique_id = ArtesaPrevioPlugin::id ();
	creator   = "Eloy Platas";
	path      = "/NOPATH";
	category  = "Distortion";
	n_inputs  = ChanCount (DataType::AUDIO, 2);
	n_outputs = ChanCount (DataType::AUDIO, 2);
}

PluginPtr
ArtesaPrevioPluginInfo::load (Session& session)
{
	try {
		PluginPtr plugin (new ArtesaPrevioPlugin (session.engine (), session));
		plugin->set_info (PluginInfoPtr (new ArtesaPrevioPluginInfo (*this)));
		return plugin;
	} catch (failed_constructor&) {
	}
	return PluginPtr ();
}

std::vector<Plugin::PresetRecord>
ArtesaPrevioPluginInfo::get_presets (bool /*user_only*/) const
{
	/* known once there is an instance */
	return std::vector<Plugin::PresetRecord> ();
}
