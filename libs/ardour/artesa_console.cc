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

/* The sound is that of these plugins by Chris Johnson, at their default
 * settings (https://github.com/airwindows/airwindows):
 *
 *   ConsoleMCChannel, ConsoleMCBuss, ConsoleR, ConsoleX3
 *   Copyright (c) airwindows, Airwindows uses the MIT license
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */

#include <algorithm>
#include <cmath>
#include <cstring>
#include <map>

#include "ardour/artesa_console.h"
#include "ardour/audio_buffer.h"
#include "ardour/audio_port.h"
#include "ardour/audioengine.h"
#include "ardour/buffer_set.h"
#include "ardour/io.h"
#include "ardour/route.h"
#include "ardour/track.h"

#include "pbd/i18n.h"

using namespace ARDOUR;

static bool
is_silent (float const* b, uint32_t n)
{
	for (uint32_t i = 0; i < n; ++i) {
		if (b[i] != 0.f) {
			return false;
		}
	}
	return true;
}

static float
peak (float const* b, uint32_t n)
{
	float p = 0;
	for (uint32_t i = 0; i < n; ++i) {
		p = std::max (p, fabsf (b[i]));
	}
	return p;
}

/* ****************************************************************************
 * DSP
 */

void
ArtesaConsoleDSP::reset ()
{
	_curve = Bip {0, 0, 0, 0};
	_tape  = Bip {0, 0, 0, 0};
	std::fill (std::begin (_treble), std::end (_treble), 0.);
	std::fill (std::begin (_mid), std::end (_mid), 0.);
	std::fill (std::begin (_avg), std::end (_avg), 0.);
	std::fill (std::begin (_sub), std::end (_sub), 0.);
	_last  = 0;
	_quiet = true;
}

inline double
ArtesaConsoleDSP::Bip::run (double pos)
{
	const double vel  = a - pos;
	a = pos;
	const double acc  = b - vel;
	b = vel;
	const double jerk = c - acc;
	c = acc;
	const double snap = d - jerk;
	d = jerk;
	return 1.0 + fabs (acc) * 0.0618 - fabs (jerk) * 0.05982 + fabs (snap) * 0.0206;
}

/** ConsoleR and ConsoleX3: 1 - (1 - x)^phi, and its inverse */
template <bool encoding>
inline double
ArtesaConsoleDSP::curve (double x)
{
	const double k   = encoding ? 1.618033988749895 : 0.6180339887498949;
	const double dry = x;
	const double m   = std::min (fabs (x), 1.0);

	if (m >= 1.0) {
		x = std::copysign (1.0, x);
	} else {
		x = std::copysign (-expm1 (log1p (-m) * k), x);
	}
	return x * _curve.run (dry - x);
}

/** TapeHack: about sin (), always on in ConsoleR */
inline double
ArtesaConsoleDSP::tape (double x)
{
	const double dry = x;
	x = std::max (std::min (x, 2.305929007734908), -2.305929007734908);
	const double x2 = x * x;
	double       p  = x * x2;
	double       y  = x - p / 6.0;
	p *= x2;
	y += p / 69.0;
	p *= x2;
	y -= p / 2530.08;
	p *= x2;
	y += p / 224985.6;
	p *= x2;
	y -= p / 9979200.0;
	return y * _tape.run (dry - y);
}

void
ArtesaConsoleDSP::encode (ArtesaConsole::Model m, double rate, float const* in, float* out, uint32_t n)
{
	const bool silent = is_silent (in, n);

	if (silent && _quiet) {
		memset (out, 0, n * sizeof (float));
		return;
	}

	switch (m) {
		case ArtesaConsole::MC:
			mc_channel (rate, in, out, n);
			break;
		case ArtesaConsole::R:
			for (uint32_t i = 0; i < n; ++i) {
				out[i] = curve<true> (tape (in[i]));
			}
			break;
		case ArtesaConsole::X3:
			for (uint32_t i = 0; i < n; ++i) {
				out[i] = curve<true> (in[i]);
			}
			break;
		default:
			memcpy (out, in, n * sizeof (float));
			return;
	}

	_quiet = false;
	if (silent && n >= 8 && peak (out, n) < 1e-9f) {
		reset ();
	}
}

void
ArtesaConsoleDSP::decode (ArtesaConsole::Model m, double rate, float* buf, uint32_t n)
{
	const bool silent = is_silent (buf, n);

	if (silent && _quiet) {
		return;
	}

	switch (m) {
		case ArtesaConsole::MC:
			mc_bus (rate, buf, n);
			break;
		case ArtesaConsole::R:
			for (uint32_t i = 0; i < n; ++i) {
				buf[i] = tape (curve<false> (buf[i]));
			}
			break;
		case ArtesaConsole::X3:
			for (uint32_t i = 0; i < n; ++i) {
				buf[i] = curve<false> (buf[i]);
			}
			break;
		default:
			return;
	}

	_quiet = false;
	if (silent && n >= 8 && peak (buf, n) < 1e-9f) {
		reset ();
	}
}

/* "Pear" lowpass */
static inline double
pear (double x, double* p, int stages, double f)
{
	for (int s = 0; s < stages; ++s, p += 2) {
		const double slew = ((x - p[0]) + p[1]) * f * 0.5;
		p[0] = x = (f * x) + ((1.0 - f) * (p[0] + p[1]));
		p[1] = slew;
	}
	return x;
}

/* "SubTight": what to take away from the lows */
static inline double
sub_tight (double x, double* p, int stages)
{
	for (int s = 0; s < stages; ++s) {
		const double scale = 0.5 + fabs (x * 0.5);
		x    = p[s] + (sin (p[s] - x) * scale);
		p[s] = x * scale;
	}
	return std::max (std::min (x, 0.25), -0.25) * 16.0;
}

void
ArtesaConsoleDSP::mc_channel (double rate, float const* in, float* out, uint32_t n)
{
	const double scale  = rate / 44100.0;
	const int    tier   = std::max (1, std::min (3, (int) floor (scale)));
	const double f_high = tier == 1 ? 0.853 : (tier == 2 ? 0.4265 : 0.21325);
	const double f_mid  = tier == 1 ? 0.026912 : (tier == 2 ? 0.013456 : 0.006728);
	const double trim   = 0.0046999 / scale;

	for (uint32_t i = 0; i < n; ++i) {
		const double x       = in[i];
		const double low_mid = pear (x, _treble, 4, f_high);
		double       bass    = pear (low_mid, _mid, 5, f_mid);
		double       treble  = x - low_mid;
		const double mid     = low_mid - bass;

		if (scale > 1.1) {
			double avg = (treble + _avg[0]) * 0.5;
			_avg[0]    = treble;
			treble     = avg;
			if (scale > 2.1) {
				avg     = (treble + _avg[1]) * 0.5;
				_avg[1] = treble;
				treble  = avg;
			}
			avg     = (treble + _avg[2]) * 0.5;
			_avg[2] = treble;
			treble  = avg;
		}

		bass = std::max (std::min (bass, 1.0), -1.0);
		bass -= sub_tight (bass * trim, _sub, 2);

		const double y = bass + mid + treble;
		out[i] = sin (std::max (std::min (y, 1.57079633), -1.57079633));
	}
}

void
ArtesaConsoleDSP::mc_bus (double rate, float* buf, uint32_t n)
{
	const double scale  = rate / 44100.0;
	const double thresh = 0.5171104 / scale;
	const double trim   = 0.001 / scale;

	for (uint32_t i = 0; i < n; ++i) {
		double x = buf[i];
		x -= sub_tight (x * trim, _sub, 4);

		/* Console7Buss */
		x = std::max (std::min (x, 1.0), -1.0);
		const double a = fabs (x);
		x = (asin (x * a) / (a == 0.0 ? 1 : a)) * 0.618033988749894848 + asin (x) * 0.381966011250105;

		/* limit the slew rate, more so when it is loud */
		const double step  = x - _last;
		_last = std::max (std::min (_last, 1.0), -1.0);
		const double sinew = thresh * cos (_last);
		if (step > sinew) {
			x = _last + sinew;
		} else if (-step > sinew) {
			x = _last - sinew;
		}
		_last  = x;
		buf[i] = x;
	}
}

/* ****************************************************************************
 * Strip
 */

struct ArtesaConsoleStrip::Channel {
	Channel (uint32_t block_size)
	{
		clean.resize (block_size, 0.f);
		rest.resize (block_size, 0.f);
		sent[0].resize (block_size, 0.f);
		sent[1].resize (block_size, 0.f);
		mix[0].resize (block_size, 0.f);
		mix[1].resize (block_size, 0.f);
	}

	/* sending */
	std::vector<float> clean;
	std::vector<float> sent[2];
	ArtesaConsoleDSP   encoder[2];

	/* receiving */
	std::vector<float> rest;
	std::vector<float> mix[2];
	ArtesaConsoleDSP   other[2]; ///< encodes what does not come from a route
	ArtesaConsoleDSP   decoder[2];
};

struct ArtesaConsoleStrip::Channels {
	uint32_t                              block_size = 0;
	std::vector<std::shared_ptr<Channel>> channel;
	std::atomic<uint64_t>                 sent {0};              ///< ID of the cycle
	uint32_t                              epoch_out[2] = {0, 0};
	uint32_t                              epoch_in[2]  = {0, 0};

	Channels () {}
	Channels (Channels const& o) /* RCU makes a copy to be modified */
		: block_size (o.block_size)
		, channel (o.channel)
	{}
};

ArtesaConsoleStrip::ArtesaConsoleStrip ()
	: _wiring (new Wiring)
	, _channels (new Channels)
{
}

ArtesaConsoleStrip::~ArtesaConsoleStrip ()
{
}

bool
ArtesaConsoleStrip::Wiring::operator== (Wiring const& o) const
{
	return feeds == o.feeds && decodes == o.decodes && others == o.others
	       && sources.size () == o.sources.size ()
	       && std::equal (sources.begin (), sources.end (), o.sources.begin (), [] (Source const& a, Source const& b) {
		          return a.strip == b.strip && a.from == b.from && a.to == b.to;
	          });
}

void
ArtesaConsoleStrip::set_wiring (Wiring const& w)
{
	if (!(*_wiring.reader () == w)) {
		RCUWriter<Wiring> writer (_wiring);
		*writer.get_copy () = w;
	}
	_wiring.flush ();
}

void
ArtesaConsoleStrip::set_size (uint32_t n, uint32_t block_size)
{
	{
		std::shared_ptr<Channels const> c = _channels.reader ();
		if (c->channel.size () == n && c->block_size >= block_size) {
			return;
		}
	}
	{
		RCUWriter<Channels>       writer (_channels);
		std::shared_ptr<Channels> c = writer.get_copy ();
		c->block_size = std::max (c->block_size, block_size);
		c->channel.clear ();
		for (uint32_t i = 0; i < n; ++i) {
			c->channel.push_back (std::make_shared<Channel> (c->block_size));
		}
	}
	_channels.flush ();
}

uint32_t
ArtesaConsoleStrip::n_channels () const
{
	return _channels.reader ()->channel.size ();
}

uint32_t
ArtesaConsoleStrip::block_size () const
{
	return _channels.reader ()->block_size;
}

void
ArtesaConsoleStrip::send (ArtesaConsole const& console, IO& io, pframes_t nframes)
{
	ArtesaConsole::Cycle const& cy (console.cycle ());

	if (cy.idle () || !_wiring.reader ()->feeds) {
		return;
	}

	/* only this thread uses the contents, for now */
	std::shared_ptr<Channels> c = std::const_pointer_cast<Channels> (_channels.reader ());

	if (nframes > c->block_size) {
		return;
	}

	const uint32_t n = std::min<uint32_t> (io.n_ports ().n_audio (), c->channel.size ());

	for (int s = 0; s < 2; ++s) {
		if (c->epoch_out[s] != cy.epoch[s]) {
			c->epoch_out[s] = cy.epoch[s];
			for (auto const& ch : c->channel) {
				ch->encoder[s].reset ();
			}
		}
	}

	for (uint32_t i = 0; i < n; ++i) {
		Channel& ch (*c->channel[i]);
		memcpy (ch.clean.data (), io.audio (i)->get_audio_buffer (nframes).data (), nframes * sizeof (float));
		for (int s = 0; s < 2; ++s) {
			if (s == cy.cur || cy.both) {
				ch.encoder[s].encode (cy.model[s], cy.rate, ch.clean.data (), ch.sent[s].data (), nframes);
			}
		}
	}

	for (uint32_t i = n; i < c->channel.size (); ++i) {
		Channel& ch (*c->channel[i]);
		memset (ch.clean.data (), 0, nframes * sizeof (float));
		memset (ch.sent[0].data (), 0, nframes * sizeof (float));
		memset (ch.sent[1].data (), 0, nframes * sizeof (float));
	}

	c->sent.store (cy.id, std::memory_order_release);
}

void
ArtesaConsoleStrip::receive (ArtesaConsole const& console, IO& io, BufferSet& bufs, pframes_t nframes)
{
	ArtesaConsole::Cycle const& cy (console.cycle ());

	if (cy.idle ()) {
		return;
	}

	std::shared_ptr<Wiring const> w = _wiring.reader ();
	std::shared_ptr<Channels>     c = std::const_pointer_cast<Channels> (_channels.reader ());

	if (!w->decodes || nframes > c->block_size) {
		return;
	}

	const uint32_t n = std::min<uint32_t> (std::min<uint32_t> (io.n_ports ().n_audio (), bufs.count ().n_audio ()), c->channel.size ());

	for (int s = 0; s < 2; ++s) {
		if (c->epoch_in[s] != cy.epoch[s]) {
			c->epoch_in[s] = cy.epoch[s];
			for (auto const& ch : c->channel) {
				ch->other[s].reset ();
				ch->decoder[s].reset ();
			}
		}
	}

	for (uint32_t i = 0; i < n; ++i) {
		Channel& ch (*c->channel[i]);
		memset (ch.mix[0].data (), 0, nframes * sizeof (float));
		memset (ch.mix[1].data (), 0, nframes * sizeof (float));
		memcpy (ch.rest.data (), bufs.get_audio (i).data (), nframes * sizeof (float));
	}

	for (auto const& src : w->sources) {
		/* a port that also gets a signal from outside of Artesa is read before
		 * the routes are run: what is there cannot be told apart */
		if (src.to >= n || io.audio (src.to)->externally_connected ()) {
			continue;
		}
		std::shared_ptr<Channels const> from = src.strip->_channels.reader ();
		if (from->sent.load (std::memory_order_acquire) != cy.id || src.from >= from->channel.size () || from->block_size < nframes) {
			continue; /* it was not run: silent */
		}
		Channel const& o (*from->channel[src.from]);
		Channel&       ch (*c->channel[src.to]);

		float*       rest  = ch.rest.data ();
		float const* clean = o.clean.data ();
		for (pframes_t k = 0; k < nframes; ++k) {
			rest[k] -= clean[k];
		}
		for (int s = 0; s < 2; ++s) {
			if ((s != cy.cur && !cy.both) || cy.model[s] == ArtesaConsole::Off) {
				continue;
			}
			float*       mix  = ch.mix[s].data ();
			float const* sent = o.sent[s].data ();
			for (pframes_t k = 0; k < nframes; ++k) {
				mix[k] += sent[k];
			}
		}
	}

	for (uint32_t i = 0; i < n; ++i) {
		Channel& ch (*c->channel[i]);
		Sample*  buf = bufs.get_audio (i).data ();

		/* Everything else (hardware, other JACK clients...) counts as one more
		 * channel. Also when it is not known where it comes from: connections
		 * may have changed just now. Otherwise it is but rounding errors. */
		const bool known = (i < w->others.size () && !w->others[i]) && !io.audio (i)->externally_connected ();
		const bool other = !known || peak (ch.rest.data (), nframes) > 1e-5f;

		for (int s = 0; s < 2; ++s) {
			if (s != cy.cur && !cy.both) {
				continue;
			}
			float* mix = ch.mix[s].data ();
			if (cy.model[s] == ArtesaConsole::Off) {
				memcpy (mix, buf, nframes * sizeof (float));
				continue;
			}
			if (other) {
				/* the buffer of this slot of our own output is written only later in this cycle */
				float* tmp = ch.sent[s].data ();
				ch.other[s].encode (cy.model[s], cy.rate, ch.rest.data (), tmp, nframes);
				for (pframes_t k = 0; k < nframes; ++k) {
					mix[k] += tmp[k];
				}
			}
			ch.decoder[s].decode (cy.model[s], cy.rate, mix, nframes);
		}

		float const* from = ch.mix[cy.cur].data ();

		if (cy.both && cy.pos + nframes > cy.warm) {
			float const* to = ch.mix[1 - cy.cur].data ();
			for (pframes_t k = 0; k < nframes; ++k) {
				const double g = std::max (0., std::min (1., (cy.pos + (int64_t) k - cy.warm) / (double) cy.fade));
				buf[k] = from[k] + g * (to[k] - from[k]);
			}
		} else {
			memcpy (buf, from, nframes * sizeof (float));
		}
	}
}

/* ****************************************************************************
 * Session wide
 */

ArtesaConsole::ArtesaConsole ()
	: _wanted (Off)
	, _last_nframes (0)
{
}

char const*
ArtesaConsole::id (Model m)
{
	switch (m) {
		case MC: return "console-mc";
		case R:  return "console-r";
		case X3: return "console-x3";
		default: return "off";
	}
}

char const*
ArtesaConsole::label (Model m)
{
	switch (m) {
		case MC: return X_("ConsoleMC");
		case R:  return X_("ConsoleR");
		case X3: return X_("ConsoleX3");
		default: return _("Off");
	}
}

ArtesaConsole::Model
ArtesaConsole::from_id (std::string const& s)
{
	for (int m = Off; m < NModels; ++m) {
		if (s == id (Model (m))) {
			return Model (m);
		}
	}
	return Off;
}

void
ArtesaConsole::begin_cycle (samplecnt_t rate, pframes_t nframes)
{
	Cycle&      c (_cycle);
	const Model wanted = _wanted.load ();

	++c.id;
	c.rate = rate;

	if (c.both) {
		c.pos += _last_nframes;
		if (c.pos >= c.warm + c.fade) {
			c.cur  = 1 - c.cur;
			c.both = false;
		}
	}

	if (!c.both && wanted != c.model[c.cur]) {
		if (c.id == 1) {
			c.model[c.cur] = wanted;
		} else {
			/* let the filters of ConsoleMC settle before it is heard */
			c.model[1 - c.cur] = wanted;
			++c.epoch[1 - c.cur];
			c.both = true;
			c.pos  = 0;
			c.warm = rate * (wanted == MC ? 0.25 : 0.01);
			c.fade = rate * 0.03;
		}
	}

	_last_nframes = nframes;
}

void
ArtesaConsole::rewire (RouteList const& routes, uint32_t block_size)
{
	struct Output {
		std::shared_ptr<ArtesaConsoleStrip> strip;
		uint32_t                            channel;
	};

	std::map<std::string, Output>                                     outputs;
	std::map<ArtesaConsoleStrip*, ArtesaConsoleStrip::Wiring>         wiring;

	for (auto const& r : routes) {
		std::shared_ptr<ArtesaConsoleStrip> strip = r->console_strip ();

		wiring[strip.get ()]; /* nothing, unless something is found below */

		strip->set_size (std::max (r->input ()->n_ports ().n_audio (), r->output ()->n_ports ().n_audio ()), block_size);

		if (r->is_master () || r->is_monitor () || r->is_auditioner () || r->is_surround_master ()) {
			continue;
		}
		for (uint32_t i = 0; i < r->output ()->n_ports ().n_audio (); ++i) {
			std::string const name = AudioEngine::instance ()->make_port_name_non_relative (r->output ()->audio (i)->name ());
			outputs[name] = Output {strip, i};
		}
	}

	for (auto const& r : routes) {
		if (std::dynamic_pointer_cast<Track> (r) || r->is_monitor () || r->is_auditioner () || r->is_surround_master () || r->is_foldbackbus ()) {
			continue;
		}

		ArtesaConsoleStrip::Wiring& w (wiring[r->console_strip ().get ()]);
		w.decodes = true;

		for (uint32_t i = 0; i < r->input ()->n_ports ().n_audio (); ++i) {
			std::vector<std::string> connections;
			r->input ()->audio (i)->get_connections (connections);
			w.others.push_back (0);
			for (auto const& c : connections) {
				auto o = outputs.find (AudioEngine::instance ()->make_port_name_non_relative (c));
				if (o == outputs.end ()) {
					w.others.back () = 1;
				} else {
					w.sources.push_back (ArtesaConsoleStrip::Source {o->second.strip, o->second.channel, i});
					wiring[o->second.strip.get ()].feeds = true;
				}
			}
		}
	}

	for (auto const& r : routes) {
		r->console_strip ()->set_wiring (wiring[r->console_strip ().get ()]);
	}
}
