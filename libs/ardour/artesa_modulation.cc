/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */


#include <algorithm>
#include <cmath>

#include "pbd/types_convert.h"
#include "pbd/xml++.h"

#include "temporal/tempo.h"

#include "ardour/amp.h"
#include "ardour/artesa_console_channel.h"
#include "ardour/artesa_modulation.h"
#include "ardour/audio_buffer.h"
#include "ardour/automation_control.h"
#include "ardour/buffer_set.h"
#include "ardour/dB.h"
#include "ardour/gain_control.h"
#include "ardour/io.h"
#include "ardour/midi_buffer.h"
#include "ardour/pannable.h"
#include "ardour/panner_shell.h"
#include "ardour/plugin_insert.h"
#include "ardour/route.h"
#include "ardour/send.h"
#include "ardour/session.h"

#include "pbd/i18n.h"

using namespace ARDOUR;
using namespace PBD;
using std::shared_ptr;
using std::string;

static const char* const state_node = "ArtesaModulation";

static shared_ptr<AutomationControl>
find_control (Session* s, PBD::ID const& id)
{
	shared_ptr<AutomationControl> ac = s->automation_control_by_id (id);
	if (!ac) {
		/* panners of sends */
		ac = std::dynamic_pointer_cast<AutomationControl> (Controllable::by_id (id));
	}
	return ac;
}

static uint32_t
points_for (pframes_t nframes)
{
	return std::min<uint32_t> (ArtesaModTarget::max_points, (nframes + ArtesaModTarget::grid - 1) / ArtesaModTarget::grid + 1);
}

/* ----------------------------------------------------------- process thread */

double
ArtesaModTarget::apply (double base, uint32_t k) const
{
	float const o = offset[std::min (k, points > 0 ? points - 1 : 0)];
	if (o == 0) {
		return base;
	}
	ParameterDescriptor const& d (control->desc ());
	return d.from_interface (std::max (0.f, std::min (1.f, d.to_interface (base) + o)));
}

void
ArtesaModTap::start (pframes_t nframes)
{
	points    = points_for (nframes) - 1;
	n_notes   = 0;
	midi_done = false;
	std::fill_n (peak.begin (), points, 0.f);
}

void
ArtesaModTap::audio (BufferSet& bufs, pframes_t nframes)
{
	for (BufferSet::audio_iterator i = bufs.audio_begin (); i != bufs.audio_end (); ++i) {
		Sample const* const s = i->data ();
		for (uint32_t k = 0; k < points; ++k) {
			pframes_t const e = std::min<pframes_t> (nframes, (k + 1) * ArtesaModTarget::grid);
			float           p = peak[k];
			for (pframes_t n = k * ArtesaModTarget::grid; n < e; ++n) {
				p = std::max (p, fabsf (s[n]));
			}
			peak[k] = p;
		}
	}
}

void
ArtesaModTap::midi (BufferSet& bufs, pframes_t nframes)
{
	if (midi_done) {
		return;
	}
	midi_done = true;
	for (BufferSet::midi_iterator i = bufs.midi_begin (); i != bufs.midi_end (); ++i) {
		for (MidiBuffer::iterator e = i->begin (); e != i->end () && n_notes < notes.size (); ++e) {
			Evoral::Event<MidiBuffer::TimeType> ev (*e, false);
			if (ev.size () != 3 || !ev.is_note ()) {
				continue;
			}
			Note& n = notes[n_notes++];
			n.point = std::min<uint32_t> (points ? points - 1 : 0, std::max<int64_t> (0, ev.time ()) / ArtesaModTarget::grid);
			n.on    = ev.is_note_on () && ev.velocity () > 0;
		}
	}
}

/** the same for the same modulator and step: a mix sounds the same each time */
static float
random_step (uint32_t id, int64_t step)
{
	uint64_t x = (uint64_t)step * 0x9E3779B97F4A7C15ull + id * 0xD1B54A32D192ED03ull + 0x632BE59BD9B4E019ull;
	x ^= x >> 32;
	x *= 0xD6E8FEB86659FD93ull;
	x ^= x >> 32;
	x *= 0xD6E8FEB86659FD93ull;
	x ^= x >> 32;
	return (x & 0xffffff) / (float)0xffffff;
}

static float
wave (ArtesaModulation::Modulator const& m, double total)
{
	double const step = floor (total);
	double const p    = total - step;
	switch (m.shape) {
		case ArtesaModulation::Sine:
			return .5 + .5 * sin (2 * M_PI * p);
		case ArtesaModulation::Triangle:
			return p < .5 ? 2 * p : 2 - 2 * p;
		case ArtesaModulation::SawUp:
			return p;
		case ArtesaModulation::SawDown:
			return 1 - p;
		case ArtesaModulation::Square:
			return p < m.width ? 1 : 0;
		case ArtesaModulation::SampleHold:
			return random_step (m.id, step);
		case ArtesaModulation::SmoothRandom: {
			float const a = random_step (m.id, step);
			float const c = random_step (m.id, step + 1);
			return a + (c - a) * (.5 - .5 * cos (M_PI * p));
		}
	}
	return 0;
}

static float
pattern (ArtesaModulation::Modulator const& m, double total)
{
	int64_t const n = m.steps.size ();
	if (n == 0) {
		return 0;
	}
	int64_t const step = floor (total);
	double const  p    = total - step;
	int64_t const i    = ((step % n) + n) % n;
	float const   v    = m.steps[i];
	if (p < m.glide) {
		float const was = m.steps[(i + n - 1) % n];
		return was + (v - was) * (p / m.glide);
	}
	return v;
}

void
ArtesaModulation::run_item (RT::Item& it, uint32_t points, pframes_t nframes, double q0, double q1, double t0, double sr, bool rolling)
{
	Modulator const& m  = it.m;
	State&           s  = *it.state;
	double const     dt = grid / sr;
	auto coeff = [dt] (double seconds) { return 1.0 - exp (-dt / std::max (seconds, 1e-4)); };

	double const beats = std::max (m.beats, 1. / 256);
	auto total = [&] (uint32_t k) {
		double const n = std::min<double> (k * (double)grid, nframes);
		return m.phase + (m.sync ? (q0 + (q1 - q0) * n / nframes) / beats : (t0 + n / sr) * m.hz);
	};

	switch (m.type) {
		case LFO:
			for (uint32_t k = 0; k < points; ++k) {
				it.v[k] = wave (m, total (k));
			}
			break;

		case Steps:
			for (uint32_t k = 0; k < points; ++k) {
				it.v[k] = pattern (m, total (k));
			}
			break;

		case Macro: {
			if (s.macro < 0) {
				s.macro = m.value;
			}
			double const c = coeff (0.01);
			for (uint32_t k = 0; k < points; ++k) {
				it.v[k] = s.macro;
				if (k + 1 < points) {
					s.macro += (m.value - s.macro) * c;
				}
			}
			if (fabs (s.macro - m.value) < 1e-5) {
				s.macro = m.value;
			}
			break;
		}

		case Follower: {
			double const a = coeff (m.attack);
			double const r = coeff (m.release);
			double const g = dB_to_coefficient (m.gain_db);
			uint32_t const have = it.tap ? it.tap->points : 0;
			it.v[0]        = std::min (1.0, s.env * g);
			for (uint32_t k = 0; k + 1 < points; ++k) {
				double const x = have ? it.tap->peak[std::min (k, have - 1)] : 0;
				s.env += (x - s.env) * (x > s.env ? a : r);
				it.v[k + 1] = std::min (1.0, s.env * g);
			}
			break;
		}

		case Envelope: {
			double const   dc   = coeff (m.decay / 3);
			double const   rc   = coeff (m.release / 3);
			double const   up   = dt / std::max (m.attack, dt);
			double const   on   = dB_to_coefficient (m.threshold_db);
			uint32_t const have = it.tap ? it.tap->points : 0;
			it.v[0]             = s.env;
			for (uint32_t k = 0; k + 1 < points; ++k) {
				switch (m.trigger) {
					case TriggerNotes:
						for (uint32_t n = 0; it.tap && n < it.tap->n_notes; ++n) {
							ArtesaModTap::Note const& e = it.tap->notes[n];
							if (e.point != k && !(k + 2 == points && e.point > k)) {
								continue;
							}
							if (e.on) {
								++s.held;
								s.stage = 1;
							} else if (s.held > 0 && --s.held == 0) {
								s.stage = 0;
							}
						}
						break;
					case TriggerLevel: {
						double const x = have ? it.tap->peak[std::min (k, have - 1)] : 0;
						if (!s.above && x > on) {
							s.above = true;
							s.stage = 1;
						} else if (s.above && x < on * .5) {
							s.above = false;
							s.stage = 0;
						}
						break;
					}
					case TriggerTempo: {
						double const p = total (k);
						double const f = floor (p);
						if (f != s.phase) {
							s.phase = f;
							s.stage = 1;
						} else if (s.stage && p - f >= m.width) {
							s.stage = 0;
						}
						break;
					}
				}
				if (s.stage == 1) {
					s.env += up;
					if (s.env >= 1) {
						s.env   = 1;
						s.stage = 2;
					}
				} else if (s.stage == 2) {
					s.env += (m.sustain - s.env) * dc;
				} else {
					s.env += (0 - s.env) * rc;
					if (s.env < 1e-5) {
						s.env = 0;
					}
				}
				it.v[k + 1] = s.env;
			}
			break;
		}
	}
	(void)rolling;

	if (m.bipolar) {
		for (uint32_t k = 0; k < points; ++k) {
			it.v[k] = 2 * it.v[k] - 1;
		}
	}
	s.out.store (it.v[points - 1], std::memory_order_relaxed);
}

void
ArtesaModulation::begin_cycle (Session& session, samplepos_t start, pframes_t nframes, bool rolling)
{
	_cycle.fetch_add (1);

	RT* const rt = _rt.load ();
	if (!rt || rt->items.empty () || nframes == 0) {
		return;
	}

	double const   sr     = session.nominal_sample_rate ();
	uint32_t const points = points_for (nframes);

	double q0, q1, t0;
	Temporal::TempoMap::SharedPtr map (Temporal::TempoMap::use ());
	if (rolling && !session.bounce_processing ()) {
		/* Tracks run ahead of what is heard by the latency of what comes
		 * after them. This is it for whatever feeds the master bus. */
		if (std::shared_ptr<Route> master = session.master_out ()) {
			start += master->signal_latency () + master->output ()->latency ();
		}
	}
	if (rolling) {
		q0 = Temporal::DoubleableBeats (map->quarters_at_sample (start)).to_double ();
		q1 = Temporal::DoubleableBeats (map->quarters_at_sample (start + nframes)).to_double ();
		t0 = start / sr;
		/* go on from here when it stops */
		_free_beats   = q1;
		_free_seconds = t0 + nframes / sr;
	} else {
		double const qpm = map->metric_at (Temporal::timepos_t (std::max<samplepos_t> (0, start))).tempo ().quarter_notes_per_minute ();
		q0               = _free_beats;
		q1               = q0 + nframes / sr * qpm / 60.0;
		t0               = _free_seconds;
		_free_beats      = q1;
		_free_seconds    = t0 + nframes / sr;
	}

	for (auto& t : rt->targets) {
		std::fill_n (t->offset.begin (), points, 0.f);
		t->points = points;
	}
	for (auto& i : rt->items) {
		if (!i.m.enabled) {
			continue;
		}
		run_item (i, points, nframes, q0, q1, t0, sr, rolling);
		for (auto const& l : i.links) {
			for (uint32_t k = 0; k < points; ++k) {
				l.first->offset[k] += l.second * i.v[k];
			}
		}
	}
	/* heard: the routes write it again in this cycle, if they run */
	for (auto& i : rt->items) {
		if (i.tap) {
			i.tap->n_notes = 0;
			std::fill_n (i.tap->peak.begin (), i.tap->points, 0.f);
		}
	}
}

/* ---------------------------------------------------------------- settings */

/** A setting of a modulator as a control from 0 to 1. The value may be set from
 * any thread; the GUI thread puts it into the modulator. */
class ArtesaModulation::Knob : public PBD::Controllable
{
public:
	Knob (uint32_t i, Setting s, PBD::ID const& c, double v)
		: PBD::Controllable (setting_name (s), s == SEnabled ? Toggle : Flag (0))
		, id (i)
		, setting (s)
		, control (c)
		, moved (false)
		, _v (v)
	{}

	void set_value (double v, GroupControlDisposition)
	{
		_v    = std::isfinite (v) ? std::max (0.0, std::min (1.0, v)) : 0;
		moved = true;
		ArtesaModulation::instance ().SettingMoved (); /* EMIT SIGNAL */
	}
	double get_value () const { return _v; }
	void   follow (double v) { _v = v; }

	uint32_t const    id;
	Setting const     setting;
	PBD::ID const     control; ///< SDepth: what the link moves
	std::atomic<bool> moved;

private:
	std::atomic<double> _v;
};

/* what a synced modulator's speed goes through, slow to fast */
static double const speeds[] = { 32, 16, 8, 4, 3, 2, 1.5, 4. / 3, 1, .75, 2. / 3, .5, .375, 1. / 3, .25, 1. / 6, .125 };
static int const    n_speeds = sizeof (speeds) / sizeof (speeds[0]);

static double
seconds_to_knob (double s)
{
	return cbrt (std::max (0.0, std::min (1.0, s / 5)));
}

string
ArtesaModulation::setting_name (Setting s)
{
	switch (s) {
		case SValue:     return _("Value");
		case SSpeed:     return _("Speed");
		case SPhase:     return _("Start");
		case SWidth:     return _("On for");
		case SGlide:     return _("Glide");
		case SAttack:    return _("Attack");
		case SDecay:     return _("Decay");
		case SSustain:   return _("Sustain");
		case SRelease:   return _("Release");
		case SThreshold: return _("Threshold");
		case SGain:      return _("Gain");
		case SEnabled:   return _("On/off");
		case SDepth:     return _("Amount");
	}
	return string ();
}

std::vector<ArtesaModulation::Setting>
ArtesaModulation::settings (Modulator const& m) const
{
	std::vector<Setting> v;
	bool const           osc = m.type == LFO || m.type == Steps || (m.type == Envelope && m.trigger == TriggerTempo);
	if (m.type == Macro) {
		v.push_back (SValue);
	}
	if (osc) {
		v.push_back (SSpeed);
		v.push_back (SPhase);
	}
	if ((m.type == LFO && m.shape == Square) || (m.type == Envelope && osc)) {
		v.push_back (SWidth);
	}
	if (m.type == Steps) {
		v.push_back (SGlide);
	}
	if (m.type == Envelope) {
		if (m.trigger == TriggerLevel) {
			v.push_back (SThreshold);
		}
		v.insert (v.end (), { SAttack, SDecay, SSustain, SRelease });
	}
	if (m.type == Follower) {
		v.insert (v.end (), { SAttack, SRelease, SGain });
	}
	v.push_back (SEnabled);
	return v;
}

double
ArtesaModulation::knob_value (Knob const& k) const
{
	if (k.setting == SDepth) {
		for (auto const& l : _links) {
			if (l.modulator == k.id && l.control_id == k.control) {
				return (l.depth + 1) / 2;
			}
		}
		return .5;
	}
	Modulator const* m = get (k.id);
	if (!m) {
		return 0;
	}
	switch (k.setting) {
		case SValue:     return m->value;
		case SSpeed: {
			if (!m->sync) {
				return std::max (0.0, std::min (1.0, log (m->hz / .01) / log (2000.))); /* 0.01..20 Hz */
			}
			int best = 0;
			for (int i = 1; i < n_speeds; ++i) {
				if (fabs (speeds[i] - m->beats) < fabs (speeds[best] - m->beats)) {
					best = i;
				}
			}
			return best / double (n_speeds - 1);
		}
		case SPhase:     return m->phase;
		case SWidth:     return m->width;
		case SGlide:     return m->glide;
		case SAttack:    return seconds_to_knob (m->attack);
		case SDecay:     return seconds_to_knob (m->decay);
		case SSustain:   return m->sustain;
		case SRelease:   return seconds_to_knob (m->release);
		case SThreshold: return std::max (0.0, std::min (1.0, (m->threshold_db + 60) / 60));
		case SGain:      return (m->gain_db + 40) / 100;
		case SEnabled:   return m->enabled;
		default:         return 0;
	}
}

/** GUI thread. Only the numbers: the caller publishes */
bool
ArtesaModulation::turn (Knob const& k, double v)
{
	if (k.setting == SDepth) {
		for (auto& l : _links) {
			if (l.modulator == k.id && l.control_id == k.control) {
				l.depth = v * 2 - 1;
				return true;
			}
		}
		return false;
	}
	for (auto& m : _modulators) {
		if (m.id != k.id) {
			continue;
		}
		double const seconds = v * v * v * 5;
		switch (k.setting) {
			case SValue:     m.value        = v; break;
			case SSpeed:
				if (m.sync) {
					m.beats = speeds[(int)lrint (v * (n_speeds - 1))];
				} else {
					m.hz = .01 * pow (2000., v);
				}
				break;
			case SPhase:     m.phase        = v; break;
			case SWidth:     m.width        = std::max (.01, std::min (.99, v)); break;
			case SGlide:     m.glide        = v; break;
			case SAttack:    m.attack       = seconds; break;
			case SDecay:     m.decay        = seconds; break;
			case SSustain:   m.sustain      = v; break;
			case SRelease:   m.release      = seconds; break;
			case SThreshold: m.threshold_db = v * 60 - 60; break;
			case SGain:      m.gain_db      = v * 100 - 40; break;
			case SEnabled:   m.enabled      = v >= .5; break;
			default: break;
		}
		return true;
	}
	return false;
}

void
ArtesaModulation::settings_moved ()
{
	bool any = false;
	for (auto const& k : _knobs) {
		if (k->moved.exchange (false)) {
			any |= turn (*k, k->get_value ());
		}
	}
	if (any) {
		publish ();
		save ();
		SettingsTaken (); /* EMIT SIGNAL */
	}
}

/** the settings were changed in some other way */
void
ArtesaModulation::sync_knobs ()
{
	for (auto const& k : _knobs) {
		double const     v       = knob_value (*k);
		Modulator const* m       = get (k->id);
		bool const       rounded = k->setting == SSpeed && m && m->sync;
		if (k->moved || fabs (v - k->get_value ()) < (rounded ? .5 / (n_speeds - 1) : k->setting == SEnabled ? .5 : 1e-6)) {
			continue; /* the knob knows better than what it was rounded to */
		}
		k->follow (v);
		k->Changed (true, PBD::Controllable::NoGroup); /* EMIT SIGNAL */
	}
}

void
ArtesaModulation::drop_knobs (uint32_t id, PBD::ID const* control)
{
	for (auto i = _knobs.begin (); i != _knobs.end ();) {
		if ((*i)->id == id && (!control || ((*i)->setting == SDepth && (*i)->control == *control))) {
			(*i)->drop_references ();
			i = _knobs.erase (i);
		} else {
			++i;
		}
	}
}

shared_ptr<PBD::Controllable>
ArtesaModulation::setting (uint32_t id, Setting s, PBD::ID const& control)
{
	bool ok = get (id) != 0;
	if (s == SDepth) {
		ok = std::any_of (_links.begin (), _links.end (), [&] (Link const& l) { return l.modulator == id && l.control_id == control; });
	}
	if (!ok) {
		return shared_ptr<PBD::Controllable> ();
	}
	for (auto const& k : _knobs) {
		if (k->id == id && k->setting == s && (s != SDepth || k->control == control)) {
			return k;
		}
	}
	shared_ptr<Knob> k (new Knob (id, s, control, 0));
	k->follow (knob_value (*k));
	_knobs.push_back (k);
	save ();
	return k;
}

string
ArtesaModulation::describe (shared_ptr<PBD::Controllable> c) const
{
	for (auto const& k : _knobs) {
		if (k != c) {
			continue;
		}
		Modulator const* m = get (k->id);
		string           d = string_compose ("%1 / %2", m ? m->name : string (), setting_name (k->setting));
		for (auto const& l : _links) {
			if (k->setting == SDepth && l.modulator == k->id && l.control_id == k->control) {
				d += " / " + l.name;
			}
		}
		return d;
	}
	return string ();
}

/* --------------------------------------------------------------- GUI thread */

ArtesaModulation&
ArtesaModulation::instance ()
{
	/* never destroyed: controls may outlive any static */
	static ArtesaModulation* m = new ArtesaModulation;
	return *m;
}

ArtesaModulation::ArtesaModulation ()
	: _session (0)
	, _next_id (1)
	, _rt (0)
	, _cycle (0)
	, _free_beats (0)
	, _free_seconds (0)
{
}

void
ArtesaModulation::retire ()
{
	uint64_t const now = _cycle.load ();
	_old.erase (std::remove_if (_old.begin (), _old.end (), [now] (auto const& o) { return now > o.first + 2; }), _old.end ());
}

ArtesaModTarget*
ArtesaModulation::new_target ()
{
	uint64_t const now = _cycle.load ();
	for (auto i = _free_targets.begin (); i != _free_targets.end (); ++i) {
		if (now > i->first + 2) {
			Target* t = i->second;
			_free_targets.erase (i);
			t->offset.fill (0);
			t->points = 0;
			return t;
		}
	}
	return new Target;
}

/** Rebuild what the process thread uses, and tell controls, plugins and
 * routes about it. */
void
ArtesaModulation::publish ()
{
	std::unique_ptr<RT>                                 n (new RT);
	std::vector<std::pair<PBD::ID, Target*> >           targets;
	std::vector<std::pair<shared_ptr<PluginInsert>, Targets*> > sets;
	std::vector<std::weak_ptr<Route> >                  with_tap;

	for (auto const& m : _modulators) {
		RT::Item it;
		it.m     = m;
		it.tap   = 0;
		it.state = 0;
		for (auto const& s : _states) {
			if (s.first == m.id) {
				it.state = s.second;
			}
		}
		if (!it.state) {
			it.state = new State; /* one per modulator ever made: small, and never freed under the process thread */
			_states.push_back (std::make_pair (m.id, it.state));
		}
		it.v.fill (0);

		bool const listens = m.type == Follower || (m.type == Envelope && m.trigger != TriggerTempo);
		if (listens && _session) {
			if (shared_ptr<Route> r = _session->route_by_id (m.source)) {
				for (auto const& t : _taps) {
					if (t.first == r->id ()) {
						it.tap = t.second;
					}
				}
				if (!it.tap) {
					it.tap = new Tap;
					_taps.push_back (std::make_pair (r->id (), it.tap));
				}
				r->set_mod_tap (it.tap);
				with_tap.push_back (r);
			}
		}

		for (auto const& l : _links) {
			if (l.modulator != m.id) {
				continue;
			}
			shared_ptr<AutomationControl> ac = l.control.lock ();
			if (!ac) {
				continue;
			}
			Target* t = 0;
			for (auto const& x : targets) {
				if (x.first == ac->id ()) {
					t = x.second;
				}
			}
			if (!t) {
				for (auto const& x : _targets) {
					if (x.first == ac->id () && x.second->control == ac.get ()) {
						t = x.second;
					}
				}
				if (!t) {
					t          = new_target ();
					t->control = ac.get ();
				}
				targets.push_back (std::make_pair (ac->id (), t));
				n->targets.push_back (t);

				shared_ptr<PlugInsertBase::PluginControl> pc = std::dynamic_pointer_cast<PlugInsertBase::PluginControl> (ac);
				PluginInsert*                             pi = pc ? dynamic_cast<PluginInsert*> (pc->insert ()) : 0;
				if (pi) {
					shared_ptr<PluginInsert> sp = pi->weak_ptr ().lock ();
					Targets*                 set = 0;
					for (auto const& x : sets) {
						if (x.first == sp) {
							set = x.second;
						}
					}
					if (!set) {
						n->sets.push_back (std::unique_ptr<Targets> (new Targets));
						set = n->sets.back ().get ();
						sets.push_back (std::make_pair (sp, set));
					}
					set->push_back (t);
				}
			}
			it.links.push_back (std::make_pair (t, (float)l.depth));
		}
		n->items.push_back (std::move (it));
	}

	_rt.store (n.get ());

	for (auto const& w : _with_set) {
		shared_ptr<PluginInsert> pi = w.lock ();
		if (pi && std::find_if (sets.begin (), sets.end (), [&pi] (auto const& x) { return x.first == pi; }) == sets.end ()) {
			pi->set_mod_targets (0);
		}
	}
	_with_set.clear ();
	for (auto const& x : sets) {
		x.first->set_mod_targets (x.second);
		_with_set.push_back (x.first);
	}
	for (auto const& w : _with_tap) {
		shared_ptr<Route> r = w.lock ();
		if (r && std::find_if (with_tap.begin (), with_tap.end (), [&r] (auto const& x) { return x.lock () == r; }) == with_tap.end ()) {
			r->set_mod_tap (0);
		}
	}
	_with_tap = with_tap;

	uint64_t const now = _cycle.load ();
	for (auto const& x : _targets) {
		if (std::find (targets.begin (), targets.end (), x) == targets.end ()) {
			_free_targets.push_back (std::make_pair (now, x.second));
		}
	}
	_targets = targets;

	if (_current) {
		_old.push_back (std::make_pair (now, std::move (_current)));
	}
	_current = std::move (n);
	retire ();
}

void
ArtesaModulation::set_session (Session* s)
{
	for (auto const& l : _links) {
		if (shared_ptr<AutomationControl> ac = l.control.lock ()) {
			ac->set_mod_target (0);
		}
	}
	for (auto const& k : _knobs) {
		k->drop_references ();
	}
	_knobs.clear ();
	_modulators.clear ();
	_links.clear ();
	_restore.clear ();
	_next_id = 1;
	_session = s;
	for (auto const& x : _states) {
		/* ids start again: do not go on from another session's values */
		x.second->env = 0, x.second->phase = -1e18, x.second->stage = 0, x.second->held = 0, x.second->macro = -1, x.second->above = false;
	}

	XMLNode* const n = s ? s->extra_xml (state_node) : 0;
	if (n) {
		for (auto const& c : n->children ()) {
			if (c->name () == X_("Modulator")) {
				Modulator m;
				int       type = 0, shape = 0, trigger = 0;
				string    steps, source;
				if (!c->get_property (X_("id"), m.id)) {
					continue;
				}
				c->get_property (X_("type"), type);
				c->get_property (X_("name"), m.name);
				c->get_property (X_("enabled"), m.enabled);
				c->get_property (X_("bipolar"), m.bipolar);
				c->get_property (X_("sync"), m.sync);
				c->get_property (X_("beats"), m.beats);
				c->get_property (X_("hz"), m.hz);
				c->get_property (X_("phase"), m.phase);
				c->get_property (X_("shape"), shape);
				c->get_property (X_("width"), m.width);
				c->get_property (X_("glide"), m.glide);
				c->get_property (X_("attack"), m.attack);
				c->get_property (X_("decay"), m.decay);
				c->get_property (X_("sustain"), m.sustain);
				c->get_property (X_("release"), m.release);
				c->get_property (X_("trigger"), trigger);
				c->get_property (X_("threshold"), m.threshold_db);
				c->get_property (X_("gain"), m.gain_db);
				c->get_property (X_("value"), m.value);
				c->get_property (X_("source"), m.source);
				if (c->get_property (X_("steps"), steps)) {
					size_t at = 0;
					while (at < steps.size () && m.steps.size () < 64) {
						m.steps.push_back (std::max (0, std::min (1000, atoi (steps.c_str () + at))) / 1000.f);
						at = steps.find (' ', at);
						if (at == string::npos) {
							break;
						}
						++at;
					}
				}
				m.type    = (Type)std::max (0, std::min ((int)Macro, type));
				m.shape   = (Shape)std::max (0, std::min ((int)SmoothRandom, shape));
				m.trigger = (Trigger)std::max (0, std::min ((int)TriggerTempo, trigger));
				_next_id  = std::max (_next_id, m.id + 1);
				_modulators.push_back (m);
			} else if (c->name () == X_("Link")) {
				Link l;
				if (!c->get_property (X_("modulator"), l.modulator) || !c->get_property (X_("control"), l.control_id) || !c->get_property (X_("depth"), l.depth)) {
					continue;
				}
				c->get_property (X_("name"), l.name);
				shared_ptr<AutomationControl> ac = find_control (s, l.control_id);
				l.control                        = ac;
				l.resolved                       = (bool)ac;
				_links.push_back (l);
			} else if (c->name () == X_("Knob")) {
				uint32_t id = 0;
				int      setting = 0;
				PBD::ID  control (0), self (0);
				if (c->get_property (X_("modulator"), id) && c->get_property (X_("setting"), setting) && c->get_property (X_("control"), control)
				    && c->get_property (X_("id"), self) && setting >= SValue && setting <= SDepth) {
					shared_ptr<Knob> k (new Knob (id, (Setting)setting, control, 0));
					k->set_id (self.to_s ());
					_knobs.push_back (k);
				}
			}
		}
		for (auto const& k : _knobs) {
			k->follow (knob_value (*k));
		}
	}
	publish ();
	for (auto const& x : _targets) {
		if (shared_ptr<AutomationControl> ac = find_control (s, x.first)) {
			ac->set_mod_target (x.second);
		}
	}
	Changed (); /* EMIT SIGNAL */
}

void
ArtesaModulation::save ()
{
	if (!_session) {
		return;
	}
	XMLNode* n = new XMLNode (state_node);
	for (auto const& m : _modulators) {
		XMLNode* c = n->add_child (X_("Modulator"));
		c->set_property (X_("id"), m.id);
		c->set_property (X_("type"), (int)m.type);
		c->set_property (X_("name"), m.name);
		c->set_property (X_("enabled"), m.enabled);
		c->set_property (X_("bipolar"), m.bipolar);
		c->set_property (X_("sync"), m.sync);
		c->set_property (X_("beats"), m.beats);
		c->set_property (X_("hz"), m.hz);
		c->set_property (X_("phase"), m.phase);
		c->set_property (X_("shape"), (int)m.shape);
		c->set_property (X_("width"), m.width);
		c->set_property (X_("glide"), m.glide);
		c->set_property (X_("attack"), m.attack);
		c->set_property (X_("decay"), m.decay);
		c->set_property (X_("sustain"), m.sustain);
		c->set_property (X_("release"), m.release);
		c->set_property (X_("trigger"), (int)m.trigger);
		c->set_property (X_("threshold"), m.threshold_db);
		c->set_property (X_("gain"), m.gain_db);
		c->set_property (X_("value"), m.value);
		c->set_property (X_("source"), m.source);
		string steps;
		for (auto const& v : m.steps) {
			steps += (steps.empty () ? "" : " ") + std::to_string ((int)lrintf (v * 1000));
		}
		c->set_property (X_("steps"), steps);
	}
	for (auto const& l : _links) {
		XMLNode* c = n->add_child (X_("Link"));
		c->set_property (X_("modulator"), l.modulator);
		c->set_property (X_("control"), l.control_id);
		c->set_property (X_("depth"), l.depth);
		c->set_property (X_("name"), l.name);
	}
	for (auto const& k : _knobs) {
		XMLNode* c = n->add_child (X_("Knob"));
		c->set_property (X_("modulator"), k->id);
		c->set_property (X_("setting"), (int)k->setting);
		c->set_property (X_("control"), k->control);
		c->set_property (X_("id"), k->PBD::Stateful::id ());
	}
	sync_knobs ();
	_session->add_extra_xml (*n);
	_session->set_dirty ();
}

ArtesaModulation::Modulator const*
ArtesaModulation::get (uint32_t id) const
{
	for (auto const& m : _modulators) {
		if (m.id == id) {
			return &m;
		}
	}
	return 0;
}

static ArtesaModulation::Modulator
sane (ArtesaModulation::Modulator m)
{
	auto clamp = [] (double& v, double lo, double hi) { v = std::isfinite (v) ? std::max (lo, std::min (hi, v)) : lo; };
	clamp (m.beats, 1. / 64, 256);
	clamp (m.hz, 0.001, 100);
	clamp (m.phase, 0, 1);
	clamp (m.width, 0.01, 0.99);
	clamp (m.glide, 0, 1);
	clamp (m.attack, 0, 30);
	clamp (m.decay, 0, 30);
	clamp (m.sustain, 0, 1);
	clamp (m.release, 0, 30);
	clamp (m.threshold_db, -90, 6);
	clamp (m.gain_db, -40, 60);
	clamp (m.value, 0, 1);
	if (m.steps.size () > 64) {
		m.steps.resize (64);
	}
	for (auto& v : m.steps) {
		v = std::isfinite (v) ? std::max (0.f, std::min (1.f, v)) : 0;
	}
	if (m.type == ArtesaModulation::Steps && m.steps.empty ()) {
		m.steps = { 1, .5f, .75f, .25f, 1, 0, .5f, .25f };
	}
	return m;
}

uint32_t
ArtesaModulation::add (Modulator m)
{
	m.id = _next_id++;
	_modulators.push_back (sane (m));
	publish ();
	save ();
	Changed (); /* EMIT SIGNAL */
	return m.id;
}

bool
ArtesaModulation::change (Modulator const& m)
{
	for (auto& x : _modulators) {
		if (x.id == m.id) {
			x = sane (m);
			publish ();
			save ();
			Changed (); /* EMIT SIGNAL */
			return true;
		}
	}
	return false;
}

void
ArtesaModulation::remove (uint32_t id)
{
	std::vector<PBD::ID> controls;
	for (auto const& l : _links) {
		if (l.modulator == id) {
			controls.push_back (l.control_id);
		}
	}
	for (auto const& c : controls) {
		unlink (id, c);
	}
	drop_knobs (id, 0);
	_modulators.erase (std::remove_if (_modulators.begin (), _modulators.end (), [id] (auto const& m) { return m.id == id; }), _modulators.end ());
	publish ();
	save ();
	Changed (); /* EMIT SIGNAL */
}

bool
ArtesaModulation::can_modulate (shared_ptr<AutomationControl> ac) const
{
	if (!ac || !_session) {
		return false;
	}
	if (shared_ptr<PlugInsertBase::PluginControl> pc = std::dynamic_pointer_cast<PlugInsertBase::PluginControl> (ac)) {
		return dynamic_cast<PluginInsert*> (pc->insert ()) != 0;
	}
	if (ArtesaConsoleChannel::is_ours (ac.get ())) {
		return true;
	}
	/* controls that end up in an Amp or a panner */
	std::shared_ptr<RouteList const> rl = _session->get_routes ();
	for (auto const& r : *rl) {
		if (r->is_auditioner ()) {
			continue;
		}
		if (r->gain_control () == ac || r->trim_control () == ac || r->volume_control () == ac) {
			return true;
		}
		if (shared_ptr<Pannable> p = r->pannable ()) {
			if (p->pan_azimuth_control == ac || p->pan_width_control == ac) {
				return true;
			}
		}
		bool found = false;
		r->foreach_processor ([&] (std::weak_ptr<Processor> w) {
			shared_ptr<Send> s = std::dynamic_pointer_cast<Send> (w.lock ());
			if (!s) {
				return;
			}
			found |= s->gain_control () == ac;
			if (shared_ptr<Pannable> p = s->panner_shell () ? s->panner_shell ()->pannable () : shared_ptr<Pannable> ()) {
				found |= p->pan_azimuth_control == ac || p->pan_width_control == ac;
			}
		});
		if (found) {
			return true;
		}
	}
	return false;
}

bool
ArtesaModulation::link (uint32_t id, shared_ptr<AutomationControl> ac, double depth, string const& name)
{
	if (!get (id) || !can_modulate (ac) || !std::isfinite (depth)) {
		return false;
	}
	depth      = std::max (-1.0, std::min (1.0, depth));
	bool found = false;
	for (auto& l : _links) {
		if (l.modulator == id && l.control_id == ac->id ()) {
			l.depth = depth;
			found   = true;
		}
	}
	if (!found) {
		if (!ac->modulated () && std::dynamic_pointer_cast<PlugInsertBase::PluginControl> (ac)) {
			/* from here on the control answers with its own copy of the value */
			double const v = ac->get_value ();
			ac->set_value (v, Controllable::NoGroup);
		}
		Link l;
		l.modulator  = id;
		l.control    = ac;
		l.control_id = ac->id ();
		l.depth      = depth;
		l.name       = name.empty () ? ac->name () : name;
		_links.push_back (l);
	}
	publish ();
	for (auto const& x : _targets) {
		if (x.first == ac->id ()) {
			ac->set_mod_target (x.second);
		}
	}
	save ();
	Changed (); /* EMIT SIGNAL */
	return true;
}

void
ArtesaModulation::unlink (uint32_t id, PBD::ID const& control)
{
	shared_ptr<AutomationControl> ac;
	bool                          more = false;
	for (auto i = _links.begin (); i != _links.end ();) {
		if (i->control_id == control && i->modulator == id) {
			ac = i->control.lock ();
			i  = _links.erase (i);
		} else {
			more |= i->control_id == control;
			++i;
		}
	}
	if (ac && !more) {
		ac->set_mod_target (0);
	}
	drop_knobs (id, &control);
	publish ();
	if (ac && !more) {
		/* give the plugin its own value back, once the process thread is done with the old list */
		_restore.push_back (std::make_pair (2, ac));
	}
	save ();
	Changed (); /* EMIT SIGNAL */
}

void
ArtesaModulation::prune ()
{
	for (auto i = _restore.begin (); i != _restore.end ();) {
		shared_ptr<PlugInsertBase::PluginControl> pc = std::dynamic_pointer_cast<PlugInsertBase::PluginControl> (i->second.lock ());
		if (pc && !pc->modulated ()) {
			pc->set_plugin_value ();
		}
		if (--i->first <= 0 || !pc) {
			i = _restore.erase (i);
		} else {
			++i;
		}
	}
	retire ();

	size_t const n = _links.size ();
	_links.erase (std::remove_if (_links.begin (), _links.end (), [] (auto const& l) { return l.resolved && l.control.expired (); }), _links.end ());
	if (_links.size () != n) {
		for (auto i = _knobs.begin (); i != _knobs.end ();) {
			Knob const& k = **i;
			if (k.setting == SDepth && std::none_of (_links.begin (), _links.end (), [&] (Link const& l) { return l.modulator == k.id && l.control_id == k.control; })) {
				(*i)->drop_references ();
				i = _knobs.erase (i);
			} else {
				++i;
			}
		}
		publish ();
		save ();
		Changed (); /* EMIT SIGNAL */
	}
}

uint32_t
ArtesaModulation::count (PluginInsert const& pi) const
{
	uint32_t n = 0;
	for (auto const& l : _links) {
		shared_ptr<PlugInsertBase::PluginControl> pc = std::dynamic_pointer_cast<PlugInsertBase::PluginControl> (l.control.lock ());
		if (pc && dynamic_cast<PluginInsert*> (pc->insert ()) == &pi) {
			++n;
		}
	}
	return n;
}

float
ArtesaModulation::output (uint32_t id) const
{
	for (auto const& s : _states) {
		if (s.first == id) {
			return s.second->out.load (std::memory_order_relaxed);
		}
	}
	return 0;
}

/* needed by builds without optimisation, where these are used by reference */
const uint32_t ARDOUR::ArtesaModTarget::grid;
const uint32_t ARDOUR::ArtesaModTarget::max_points;
