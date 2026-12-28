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
#include <cstdio>

#include "ardour/artesa_console_channel.h"
#include "ardour/artesa_modulation.h"
#include "ardour/audio_buffer.h"
#include "ardour/automation_list.h"
#include "ardour/buffer_set.h"
#include "ardour/session.h"

#include "pbd/i18n.h"

using namespace ARDOUR;

typedef ArtesaConsoleParam P;

/* ****************************************************************************
 * Parameters
 */

static ArtesaConsoleParam const params[P::N] = {
	{ "in",           N_("Console In"),    N_("In"),        N_("The controls of the console. Off: as if all of them were at their default"), ArtesaConsole::Off, 1.f },

	{ "mc-treble",    N_("MC Treble"),     N_("Treble"),    N_("To the right it boosts and saturates the treble, to the left it thins it out"), ArtesaConsole::MC, .5f },
	{ "mc-mid-freq",  N_("MC Mid Freq"),   N_("Freq"),      N_("Frequency of the mid boost"), ArtesaConsole::MC, .25f },
	{ "mc-mid-peak",  N_("MC Mid Peak"),   N_("Mid"),       N_("Boost of the mids; it cannot cut"), ArtesaConsole::MC, 0.f },
	{ "mc-bass",      N_("MC Bass"),       N_("Bass"),      N_("To the right it boosts and saturates the bass, to the left it thins it out"), ArtesaConsole::MC, .5f },
	{ "mc-master",    N_("MC Master"),     N_("Master"),    N_("Master level inside of the console. Lower: less drive, tighter lows and more open highs"), ArtesaConsole::MC, 1.f },

	{ "r-highpass",   N_("R Highpass"),    N_("Highpass"),  N_("Takes away lows, the more so the louder they are"), ArtesaConsole::R, 0.f },
	{ "r-drive",      N_("R Drive"),       N_("Drive"),     N_("Level into the saturation, which is always on"), ArtesaConsole::R, .1f },
	{ "r-comp",       N_("R Comp"),        N_("Comp"),      N_("Amount of compression"), ArtesaConsole::R, 0.f },
	{ "r-attack",     N_("R Attack"),      N_("Attack"),    N_("To the right: slower"), ArtesaConsole::R, .382f },
	{ "r-release",    N_("R Release"),     N_("Release"),   N_("To the right: slower"), ArtesaConsole::R, .618f },
	{ "r-high",       N_("R High"),        N_("High"),      N_("Boost of the highs; it cannot cut"), ArtesaConsole::R, 0.f },
	{ "r-high-freq",  N_("R High Freq"),   N_("Freq"),      N_("Frequency of the high boost"), ArtesaConsole::R, .5f },
	{ "r-high-q",     N_("R High Q"),      N_("Q"),         N_("To the right: narrower"), ArtesaConsole::R, .5f },
	{ "r-mid",        N_("R Mid"),         N_("Mid"),       N_("Boost of the mids; it cannot cut"), ArtesaConsole::R, 0.f },
	{ "r-mid-freq",   N_("R Mid Freq"),    N_("Freq"),      N_("Frequency of the mid boost"), ArtesaConsole::R, .5f },
	{ "r-mid-q",      N_("R Mid Q"),       N_("Q"),         N_("To the right: narrower"), ArtesaConsole::R, .5f },
	{ "r-low",        N_("R Low"),         N_("Low"),       N_("Boost of the lows; it cannot cut"), ArtesaConsole::R, 0.f },
	{ "r-low-freq",   N_("R Low Freq"),    N_("Freq"),      N_("Frequency of the low boost"), ArtesaConsole::R, .5f },
	{ "r-low-q",      N_("R Low Q"),       N_("Q"),         N_("To the right: narrower"), ArtesaConsole::R, .5f },

	{ "x3-input",     N_("X3 Input"),      N_("Input"),     N_("Level into the strip"), ArtesaConsole::X3, .5f },
	{ "x3-more",      N_("X3 More"),       N_("More"),      N_("Overdrive. As soon as it is on, it also gets louder"), ArtesaConsole::X3, 0.f },
	{ "x3-high",      N_("X3 High"),       N_("High"),      N_("Highs: boost or cut"), ArtesaConsole::X3, .5f },
	{ "x3-hmid",      N_("X3 High Mid"),   N_("H Mid"),     N_("Upper mids: boost or cut"), ArtesaConsole::X3, .5f },
	{ "x3-lmid",      N_("X3 Low Mid"),    N_("L Mid"),     N_("Lower mids: boost or cut"), ArtesaConsole::X3, .5f },
	{ "x3-bass",      N_("X3 Bass"),       N_("Bass"),      N_("Bass: boost or cut"), ArtesaConsole::X3, .5f },
	{ "x3-high-freq", N_("X3 High Freq"),  N_("Freq"),      N_("Moves the limits between the highs and their neighbour"), ArtesaConsole::X3, .5f },
	{ "x3-hmid-freq", N_("X3 High Mid Freq"), N_("Freq"),   N_("Moves the limits between the upper mids and their neighbours"), ArtesaConsole::X3, .5f },
	{ "x3-lmid-freq", N_("X3 Low Mid Freq"),  N_("Freq"),   N_("Moves the limits between the lower mids and their neighbours"), ArtesaConsole::X3, .5f },
	{ "x3-bass-freq", N_("X3 Bass Freq"),  N_("Freq"),      N_("Moves the limits between the bass and its neighbour"), ArtesaConsole::X3, .5f },
	{ "x3-thresh",    N_("X3 Threshold"),  N_("Threshold"), N_("To the left the compressor does more; all the way to the right it is off"), ArtesaConsole::X3, 1.f },
	{ "x3-attack",    N_("X3 Attack"),     N_("Attack"),    N_("To the right: slower"), ArtesaConsole::X3, .382f },
	{ "x3-release",   N_("X3 Release"),    N_("Release"),   N_("To the right: slower"), ArtesaConsole::X3, .618f },
	{ "x3-inv-wet",   N_("X3 Inv/Wet"),    N_("Inv/Wet"),   N_("To the right: compress. In the middle: dry. To the left: the opposite, expand"), ArtesaConsole::X3, 1.f },
	{ "x3-lowpass",   N_("X3 Lowpass"),    N_("Lowpass"),   N_("Takes away highs"), ArtesaConsole::X3, 1.f },
	{ "x3-lowpass-q", N_("X3 Lowpass Slope"), N_("Slope"),  N_("Number of poles of the lowpass"), ArtesaConsole::X3, 0.f },
	{ "x3-highpass",  N_("X3 Highpass"),   N_("Highpass"),  N_("Takes away lows"), ArtesaConsole::X3, 0.f },
	{ "x3-highpass-q", N_("X3 Highpass Slope"), N_("Slope"), N_("Number of poles of the highpass"), ArtesaConsole::X3, 0.f },
};

ArtesaConsoleParam const&
ArtesaConsoleParam::get (uint32_t p)
{
	return params[p < N ? p : 0];
}

int
ArtesaConsoleParam::by_symbol (std::string const& s)
{
	for (int p = 0; p < N; ++p) {
		if (s == params[p].symbol) {
			return p;
		}
	}
	return -1;
}

bool
ArtesaConsoleParam::available (uint32_t p, ArtesaConsole::Model m, bool master)
{
	if (p >= N || m == ArtesaConsole::Off) {
		return false;
	}
	if (p == MCMaster) {
		return m == ArtesaConsole::MC && master;
	}
	if (m == ArtesaConsole::MC && master) {
		return false;
	}
	return p == In || params[p].model == m;
}

/** frequencies as measured at 48 kHz, for every tenth of the way */
static std::string
frequency (float const* table, float v)
{
	float const x = std::max (0.f, std::min (1.f, v)) * 10;
	int const   i = std::min (9, (int) x);
	float const f = table[i] * powf (table[i + 1] / table[i], x - i);
	char        b[32];
	if (f >= 1000) {
		snprintf (b, sizeof (b), f >= 9950 ? "%.0f kHz" : "%.1f kHz", f / 1000);
	} else {
		snprintf (b, sizeof (b), "%.0f Hz", f);
	}
	return b;
}

#include "artesa_console_tables.inc.h"

std::string
ArtesaConsoleParam::text (uint32_t p, float v)
{
	char b[32];
	auto db = [&b] (double d) {
		if (d < -90) {
			return std::string ("-inf dB");
		}
		snprintf (b, sizeof (b), fabs (d) < .05 ? "0.0 dB" : "%+.1f dB", d);
		return std::string (b);
	};
	auto poles = [&b] (float x) {
		snprintf (b, sizeof (b), "x%d", (int) pow (x * 3.0, 3.0) + 1);
		return std::string (b);
	};

	switch (p) {
		case In:
			return v > .5f ? _("On") : _("Off");
		case MCTreble:
		case MCBass:
			snprintf (b, sizeof (b), "%+.0f", (v - .5f) * 200);
			return fabsf (v - .5f) < .0025f ? "0" : b;
		case MCMaster:
			return db (30 * log10 (std::max (v, 1e-6f)));
		case MCMidFreq:
			return frequency (mc_mid_freq, v);
		case RHighpass:
			return v < .005f ? _("Off") : frequency (r_highpass, v);
		case RDrive:
			return db (40 * log10 (std::max (v * 10, 1e-6f)));
		case RHighF:
			return frequency (r_high_freq, v);
		case RMidF:
			return frequency (r_mid_freq, v);
		case RLowF:
			return frequency (r_low_freq, v);
		case XInput:
			return db (20 * log10 (std::max (v * 2, 1e-6f)));
		case XMore:
			return v < .0001f ? _("Off") : db (20 * log10 (1.27 * (1 + 3 * v)));
		case XHigh:
		case XHMid:
		case XLMid:
		case XBass:
			return db (60 * log10 ((pow (v + .5, 3.0) + 3.0) * .25));
		case XThresh:
			if (v > .9999f) {
				return _("Off");
			}
			break;
		case XInvWet:
			if (fabsf (v - .5f) < .0025f) {
				return _("Dry");
			}
			snprintf (b, sizeof (b), "%s %.0f %%", v > .5f ? _("Comp") : _("Exp"), fabsf (v - .5f) * 200);
			return b;
		case XLowpass:
			return v > .9999f ? _("Off") : frequency (x_lowpass, v);
		case XHighpass:
			return v < .005f ? _("Off") : frequency (x_highpass, v);
		case XLowpassQ:
		case XHighpassQ:
			return poles (v);
		default:
			break;
	}
	snprintf (b, sizeof (b), "%.0f %%", v * 100);
	return b;
}

/* ****************************************************************************
 * Processor
 */

namespace {

class ConsoleControl : public AutomationControl
{
public:
	ConsoleControl (Session& s, Evoral::Parameter const& p, ParameterDescriptor const& d, std::shared_ptr<AutomationList> l, std::string const& name)
		: AutomationControl (s, p, d, l, name)
	{}

	std::string get_user_string () const
	{
		return ArtesaConsoleParam::text (parameter ().id (), get_value ());
	}
};

}

bool
ArtesaConsoleChannel::is_ours (AutomationControl const* ac)
{
	return dynamic_cast<ConsoleControl const*> (ac) != 0;
}

ArtesaConsoleChannel::ArtesaConsoleChannel (Session& s, Temporal::TimeDomainProvider const& tdp, bool master)
	: Processor (s, X_("Console"), tdp)
	, _master (master)
	, _frozen (false)
	, _reduction (1.f)
	, _tmp_size (0)
{
	for (uint32_t p = 0; p < P::N; ++p) {
		Evoral::Parameter const ep (PluginAutomation, 0, p);
		ParameterDescriptor     d;
		d.type    = PluginAutomation;
		d.label   = _(params[p].name);
		d.lower   = 0;
		d.upper   = 1;
		d.normal  = params[p].normal;
		d.toggled = p == P::In;
		d.update_steps ();

		std::shared_ptr<AutomationList> l (new AutomationList (ep, d, tdp));
		if (d.toggled) {
			l->set_interpolation (Evoral::ControlList::Discrete);
		}
		std::shared_ptr<AutomationControl> c (new ConsoleControl (s, ep, d, l, std::string ("console-") + params[p].symbol));
		c->set_value_unchecked (params[p].normal);
		can_automate (ep);
		add_control (c);
		_controls.push_back (c);
		_values[p] = params[p].normal;
	}
	for (int m = 0; m < ArtesaConsole::NModels; ++m) {
		_epoch[m] = 0;
	}
}

std::string
ArtesaConsoleChannel::display_name () const
{
	return _("Console");
}

std::string
ArtesaConsoleChannel::describe_parameter (Evoral::Parameter p)
{
	if (p.type () == PluginAutomation && p.id () < P::N) {
		return _(params[p.id ()].name);
	}
	return Automatable::describe_parameter (p);
}

float
ArtesaConsoleChannel::value (uint32_t p) const
{
	return _controls[p]->get_value ();
}

bool
ArtesaConsoleChannel::available (uint32_t p) const
{
	return P::available (p, _session.console ().model (), _master);
}

bool
ArtesaConsoleChannel::touched () const
{
	for (uint32_t p = 0; p < P::N; ++p) {
		if (available (p) && fabsf (value (p) - params[p].normal) > 1e-4f) {
			return true;
		}
	}
	return false;
}

void
ArtesaConsoleChannel::set_defaults ()
{
	for (uint32_t p = 0; p < P::N; ++p) {
		if (available (p)) {
			_controls[p]->set_value (params[p].normal, PBD::Controllable::NoGroup);
		}
	}
}

bool
ArtesaConsoleChannel::can_support_io_configuration (const ChanCount& in, ChanCount& out)
{
	out = in;
	return true;
}

bool
ArtesaConsoleChannel::configure_io (ChanCount in, ChanCount out)
{
	if (in != out) {
		return false;
	}
	/* the process lock is held */
	uint32_t const n    = in.n_audio ();
	uint32_t const size = std::max<uint32_t> (8192, _session.get_block_size ());
	if (n != _configured_input.n_audio () || size > _tmp_size) {
		for (auto& d : _dsp) {
			d.set_channels (n);
		}
		_tmp[0].assign (n * size, 0.f);
		_tmp[1].assign (n * size, 0.f);
		_tmp_size = size;
	}
	return Processor::configure_io (in, out);
}

void
ArtesaConsoleChannel::run (BufferSet& bufs, samplepos_t start, samplepos_t, double, pframes_t nframes, bool)
{
	automation_run (start, nframes);

	for (uint32_t p = 0; p < P::N; ++p) {
		double v = _controls[p]->get_value ();
		if (ArtesaModTarget const* t = _controls[p]->mod_target ()) {
			v = t->apply (v, 0);
		}
		_values[p] = std::max (0., std::min (1., v));
	}
	if (_values[P::In] < .5f) {
		for (uint32_t p = 0; p < P::N; ++p) {
			_values[p] = params[p].normal;
		}
	}

	process (bufs, nframes, false);
}

void
ArtesaConsoleChannel::run_post_fader (BufferSet& bufs, pframes_t nframes)
{
	if (!_master) {
		process (bufs, nframes, true);
	}
}

void
ArtesaConsoleChannel::process (BufferSet& bufs, pframes_t nframes, bool post_fader)
{
	ArtesaConsole::Cycle const& cy (_session.console ().cycle ());

	uint32_t const n = std::min (bufs.count ().n_audio (), _configured_input.n_audio ());

	if (cy.idle () || n == 0 || n != _configured_input.n_audio () || n > 64 || nframes > _tmp_size || _frozen.load ()) {
		return;
	}

	/* which models are here, for both slots of the crossfade */
	ArtesaConsole::Model model[2];
	for (int s = 0; s < 2; ++s) {
		ArtesaConsole::Model const m = s == cy.cur || cy.both ? cy.model[s] : ArtesaConsole::Off;
		model[s] = (m == ArtesaConsole::MC) == post_fader ? m : ArtesaConsole::Off;
	}
	if (model[0] == ArtesaConsole::Off && model[1] == ArtesaConsole::Off) {
		return;
	}

	float* io[64];
	float* out[2][64];
	for (uint32_t c = 0; c < n; ++c) {
		io[c] = bufs.get_audio (c).data ();
	}

	bool const fading = cy.both;
	for (int s = 0; s < 2; ++s) {
		if (model[s] != ArtesaConsole::Off) {
			ArtesaConsoleStripDSP& d (_dsp[model[s]]);
			if (_epoch[model[s]] != cy.epoch[s] + 1) {
				_epoch[model[s]] = cy.epoch[s] + 1;
				d.reset ();
			}
		}
		for (uint32_t c = 0; c < n; ++c) {
			out[s][c] = &_tmp[s][c * _tmp_size];
			if (fading) {
				std::copy (io[c], io[c] + nframes, out[s][c]);
			}
		}
	}

	for (int s = 0; s < 2; ++s) {
		if (model[s] == ArtesaConsole::Off) {
			continue;
		}
		ArtesaConsoleStripDSP& d (_dsp[model[s]]);
		d.run (model[s], cy.rate, _values, fading ? out[s] : io, nframes);
		if (s == cy.cur) {
			float const g = d.gain ();
			if (fabsf (logf (g)) > fabsf (logf (_reduction.load ()))) {
				_reduction.store (g);
			}
		}
	}

	if (fading) {
		for (uint32_t c = 0; c < n; ++c) {
			float const* const from = out[cy.cur][c];
			float const* const to   = out[1 - cy.cur][c];
			for (pframes_t k = 0; k < nframes; ++k) {
				double const g = std::max (0., std::min (1., (cy.pos + (int64_t) k - cy.warm) / (double) cy.fade));
				io[c][k] = from[k] + g * (to[k] - from[k]);
			}
		}
	}
}

XMLNode&
ArtesaConsoleChannel::state () const
{
	XMLNode& node (Processor::state ());
	node.set_property ("type", "console");
	node.set_property ("frozen", _frozen.load ());
	XMLNode* child = node.add_child ("Controls");
	for (auto const& c : _controls) {
		child->add_child_nocopy (c->get_state ());
	}
	return node;
}

int
ArtesaConsoleChannel::set_state (XMLNode const& node, int version)
{
	/* values first: automation that plays takes over from there */
	if (XMLNode* child = node.child ("Controls")) {
		for (auto const& n : child->children ()) {
			std::string name;
			if (!n->get_property ("name", name)) {
				continue;
			}
			for (auto const& c : _controls) {
				if (c->name () == name) {
					c->set_state (*n, version);
				}
			}
		}
	}
	bool yn = false;
	node.get_property ("frozen", yn);
	_frozen = yn;
	return Processor::set_state (node, version);
}
