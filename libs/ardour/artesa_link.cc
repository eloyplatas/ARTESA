/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

/* before anything of ours: Asio does not expect other people's macros */
#define LINK_PLATFORM_LINUX 1
#define ASIO_STANDALONE 1
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wmultichar"
#pragma GCC diagnostic ignored "-Wpragmas"
#include <ableton/Link.hpp>
#pragma GCC diagnostic pop

#include <algorithm>
#include <cmath>

#include "pbd/xml++.h"

#include "temporal/tempo.h"

#include "ardour/artesa_link.h"
#include "ardour/audioengine.h"
#include "ardour/port.h"
#include "ardour/session.h"
#include "ardour/triggerbox.h"

using namespace ARDOUR;
using Temporal::Beats;
using Temporal::TempoMap;
using std::chrono::microseconds;

namespace {

char const* const link_node = "ArtesaLink";

double const tempo_tolerance = 0.002; ///< bpm; Link rounds the length of a beat to microseconds
double const max_drift       = 0.025; ///< seconds; beyond this, start again in time

/** x to -m/2 .. m/2 */
double
wrap (double x, double m)
{
	return x - m * floor (x / m + .5);
}

/** quarter notes at a sample, without rounding them to ticks */
double
quarters (Temporal::TempoMetric const& m, samplepos_t pos)
{
	Temporal::TempoPoint const& tp = m.tempo ();
	if (tp.ramped ()) {
		return Temporal::DoubleableBeats (tp.quarters_at_sample (pos)).to_double ();
	}
	double const sc = (double)(Temporal::samples_to_superclock (pos, TEMPORAL_SAMPLE_RATE) - tp.sclock ());
	return Temporal::DoubleableBeats (tp.beats ()).to_double () + sc / (double)tp.superclocks_per_quarter_note ();
}

/** The cycle of beats that has to match (Link's quantum), in quarter notes,
 * and where in it a position is. */
struct Phase {
	double unit;    ///< a beat of the meter
	double quantum;
	double phase;

	Phase (TempoMap::SharedPtr const& map, samplepos_t pos, int align)
	{
		Temporal::TempoMetric const m   = map->metric_at (Temporal::timepos_t (pos));
		double const                q   = quarters (m, pos);
		Temporal::BBT_Time const    bbt = map->bbt_at (Temporal::timepos_t (pos));
		double const                bar = Temporal::DoubleableBeats (m.quarters_at (Temporal::BBT_Time (bbt.bars, 1, 0))).to_double ();
		double const                len = m.meter ().divisions_per_bar () * 4. / m.meter ().note_value ();

		unit = 4. / m.meter ().note_value ();
		if (align == ArtesaLink::AlignBeat) {
			quantum = unit;
			phase   = q - bar;
		} else {
			int const b = ((bbt.bars - 1) % align + align) % align;
			quantum     = len * align;
			phase       = b * len + q - bar;
		}
		phase = fmod (fmod (phase, quantum) + quantum, quantum);
	}
};

double
round3 (double bpm)
{
	return round (bpm * 1000.) / 1000.;
}

Temporal::Tempo
with_quarters (Temporal::Tempo const& like, double qpm)
{
	return Temporal::Tempo (qpm * like.note_type () / 4., like.note_type ());
}

} // namespace

struct ArtesaLink::Impl {
	Impl ()
		: link (120.)
	{
	}

	int64_t now () { return link.clock ().micros ().count (); }

	ableton::Link link;

	/* process thread */
	bool        running  = false; ///< the clock below is valid
	double      t0       = 0;     ///< when this cycle started (microseconds)
	double      t1       = 0;     ///< when the next one should
	double      period   = 0;
	bool        related  = false; ///< `offset` is valid
	double      offset   = 0;     ///< shared beat - quarter notes of the session
	double      quantum  = 4;     ///< when the transport started
	samplepos_t prev_pos = -1;
	double      ratio    = 1;
	double      late_for = 0;     ///< seconds out of time
	double      last_set = 0;

	/* from the process thread */
	std::atomic<bool>        started { false };
	std::atomic<bool>        waiting { false };
	std::atomic<bool>        rolling { false };
	std::atomic<bool>        realign { false };
	std::atomic<double>      error { 0 }; ///< seconds
	std::atomic<uint32_t>    seq { 0 };
	std::atomic<samplepos_t> when_pos { 0 };
	std::atomic<double>      when_time { 0 };

	/* to the process thread */
	std::atomic<double> leave_until { 0 }; ///< a tempo change is under way
	std::atomic<bool>   forget { true };

	void publish (samplepos_t pos, double t)
	{
		seq.fetch_add (1);
		when_pos.store (pos);
		when_time.store (t);
		seq.fetch_add (1);
	}

	/** a position of the playhead and its time */
	void position (samplepos_t& pos, double& t) const
	{
		uint32_t a;
		do {
			a   = seq.load ();
			pos = when_pos.load ();
			t   = when_time.load ();
		} while ((a & 1) || a != seq.load ());
	}

	/** steady time of the start of the cycle (a delay-locked loop) */
	void tick (pframes_t nframes, double rate)
	{
		double const t   = now ();
		double const nom = nframes * 1e6 / rate;
		double const e   = t - t1;
		if (!running || fabs (e) > std::max (5000., 0.75 * nom) || fabs (period - nom) > 0.01 * nom) {
			running = true;
			t0      = t;
			period  = nom;
			t1      = t + nom;
			return;
		}
		double const w = std::min (.5, 2 * M_PI * 0.1 * nom * 1e-6); /* 0.1 Hz */
		t0 = t1;
		t1 += period + M_SQRT2 * w * e;
		period += w * w * e;
	}
};

ArtesaLink&
ArtesaLink::instance ()
{
	static ArtesaLink l;
	return l;
}

ArtesaLink::ArtesaLink ()
	: _session (0)
	, _enabled (false)
	, _start_stop (false)
	, _align (AlignBar)
	, _tempo (120)
	, _recorded (false)
	, _leading (false)
	, _was_rolling (false)
	, _not_rolling (0)
	, _playing (false)
	, _settle_until (0)
	, _last_change (0)
	, _last_realign (0)
{
}

ArtesaLink::~ArtesaLink ()
{
	_enabled = false;
}

void
ArtesaLink::set_session (Session* s)
{
	if (_session == s) {
		return;
	}
	_enabled = false;
	if (_impl) {
		_impl->link.enable (false);
	}
	_points.clear ();
	_leading     = false;
	_recorded    = false;
	_was_rolling = false;
	_session     = s;
	_start_stop  = false;
	_align       = AlignBar;

	if (s) {
		if (XMLNode* n = s->extra_xml (link_node)) {
			bool on = false;
			bool ss = false;
			int  a  = AlignBar;
			n->get_property ("enabled", on);
			n->get_property ("start-stop", ss);
			n->get_property ("align", a);
			_start_stop = ss;
			_align      = (a == AlignBeat || a == Align2Bars || a == Align4Bars) ? a : AlignBar;
			if (on) {
				set_enabled (true);
			}
		}
	}
	Changed (); /* EMIT SIGNAL */
}

void
ArtesaLink::save ()
{
	if (!_session) {
		return;
	}
	XMLNode* n = _session->extra_xml (link_node);
	if (!n) {
		_session->add_extra_xml (*new XMLNode (link_node));
		n = _session->extra_xml (link_node);
	}
	n->set_property ("enabled", _enabled.load ());
	n->set_property ("start-stop", _start_stop.load ());
	n->set_property ("align", _align.load ());
	_session->set_dirty ();
}

void
ArtesaLink::set_enabled (bool yn)
{
	if (_enabled == yn || !_session) {
		return;
	}
	if (yn) {
		if (!_impl) {
			_impl.reset (new Impl);
		}
		_impl->link.enableStartStopSync (_start_stop);

		/* alone in the network, the session's tempo is the shared one */
		TempoMap::SharedPtr map (TempoMap::fetch ());
		_tempo   = map->metric_at (Temporal::timepos_t (_session->transport_sample ())).tempo ().quarter_notes_per_minute ();
		auto st  = _impl->link.captureAppSessionState ();
		st.setTempo (_tempo, _impl->link.clock ().micros ());
		st.setIsPlaying (_start_stop && _session->transport_state_rolling (), _impl->link.clock ().micros ());
		_impl->link.commitAppSessionState (st);

		_impl->link.enable (true);
		_playing      = st.isPlaying ();
		_settle_until = _impl->now () + 2500000;
		_impl->forget = true;
		_enabled      = true;
	} else {
		_enabled = false;
		_impl->link.enable (false);
	}
	save ();
	Changed (); /* EMIT SIGNAL */
}

void
ArtesaLink::set_start_stop_sync (bool yn)
{
	if (_start_stop == yn) {
		return;
	}
	_start_stop = yn;
	if (_impl) {
		_impl->link.enableStartStopSync (yn);
		_settle_until = _impl->now () + 1000000;
	}
	save ();
	Changed (); /* EMIT SIGNAL */
}

void
ArtesaLink::set_align (Align a)
{
	if (_align == a) {
		return;
	}
	_align = a;
	save ();
	Changed (); /* EMIT SIGNAL */
}

bool
ArtesaLink::in_use () const
{
	return _enabled && _session && !_session->config.get_external_sync ();
}

ArtesaLink::Status
ArtesaLink::status () const
{
	Status r;
	if (!_enabled || !_impl) {
		return r;
	}
	auto st    = _impl->link.captureAppSessionState ();
	r.peers    = _impl->link.numPeers ();
	r.tempo    = round3 (st.tempo ());
	r.playing  = st.isPlaying ();
	r.paused   = !in_use ();
	r.leading  = _leading;
	r.waiting  = _impl->waiting;
	r.error_ms = _impl->rolling ? _impl->error * 1e3 : 0;
	r.locked   = _impl->rolling && fabs (r.error_ms) < 3;
	return r;
}

bool
ArtesaLink::set_tempo (double bpm)
{
	if (!in_use () || _leading || bpm < 20 || bpm > 999) {
		return false;
	}
	auto st = _impl->link.captureAppSessionState ();
	st.setTempo (bpm, _impl->link.clock ().micros ());
	_impl->link.commitAppSessionState (st);
	return true;
}

/* ------------------------------------------------------------------------ */

void
ArtesaLink::poll ()
{
	if (!_session || _session->loading () || _session->deletion_in_progress () || _session->exporting ()) {
		return;
	}
	if (!_enabled && _points.empty ()) {
		return;
	}

	bool const rolling = _session->transport_state_rolling ();
	_not_rolling       = (rolling || _session->locate_pending ()) ? 0 : _not_rolling + 1;
	bool const stopped = _not_rolling >= 5; /* and not just locating */

	if (stopped && !_points.empty ()) {
		if (!_recorded) {
			collapse (_tempo);
		}
		/* else: what was recorded goes with these changes */
		_points.clear ();
	}
	if (stopped) {
		_recorded = false;
	}

	if (!in_use ()) {
		_was_rolling = rolling;
		return;
	}

	int64_t const now = _impl->now ();
	auto          st  = _impl->link.captureAppSessionState ();

	/* tempo */

	TempoMap::SharedPtr map (TempoMap::fetch ());
	_leading = map->n_tempos () > 1 + _points.size () || map->tempos ().front ().ramped ();

	if (!_leading) {
		double const mine   = map->tempos ().back ().quarter_notes_per_minute ();
		double const shared = round3 (st.tempo ());
		if (fabs (mine - _tempo) > tempo_tolerance) {
			/* changed here */
			_tempo = mine;
			st.setTempo (mine, microseconds (now));
			_impl->link.commitAppSessionState (st);
		} else if (fabs (shared - _tempo) > tempo_tolerance && (rolling || (stopped && now - _last_change > 100000))) {
			_last_change = now;
			_tempo       = shared;
			follow (shared, rolling);
		}
	} else if (stopped && _impl->link.numPeers () == 0) {
		double const mine = map->metric_at (Temporal::timepos_t (_session->transport_sample ())).tempo ().quarter_notes_per_minute ();
		if (fabs (mine - st.tempo ()) > tempo_tolerance) {
			st.setTempo (mine, microseconds (now));
			_impl->link.commitAppSessionState (st);
		}
	}

	/* start and stop */

	if (_impl->started.exchange (false)) {
		/* the process thread has told the others; it takes a moment to be seen here */
		_playing      = true;
		_settle_until = std::max (_settle_until, now + 300000);
	}
	if (_start_stop) {
		bool const shared = st.isPlaying ();
		if (_was_rolling && stopped) {
			if (shared) {
				st.setIsPlaying (false, microseconds (now));
				_impl->link.commitAppSessionState (st);
			}
			_playing = false;
		} else if (now < _settle_until) {
			_playing = shared || _playing;
		} else if (shared != _playing) {
			_playing = shared;
			if (shared && !rolling) {
				_session->request_roll ();
			} else if (!shared && rolling) {
				_session->request_stop ();
			}
		}
	}
	if (rolling) {
		_was_rolling = true;
	} else if (stopped) {
		_was_rolling = false;
	}

	/* out of time, for instance because we joined others that were playing */

	if (_impl->realign.exchange (false) && rolling && now - _last_realign > 2000000) {
		_last_realign = now;
		_session->request_locate (_session->transport_sample (), true, MustRoll);
	}
}

/** The session has a single tempo (besides those that we added): make it `tempo` */
void
ArtesaLink::follow (double tempo, bool rolling)
{
	if (rolling) {
		follow_rolling (tempo);
	} else {
		collapse (tempo);
		_points.clear ();
	}
}

bool
ArtesaLink::collapse (double tempo)
{
	samplepos_t const            pos = _session->transport_sample ();
	TempoMap::WritableSharedPtr  map = TempoMap::write_copy ();
	Temporal::BBT_Argument const at  = map->bbt_at (Temporal::timepos_t (pos));

	for (auto const& b : _points) {
		for (auto const& t : map->tempos ()) {
			if (t.beats () == b && t.sclock () != 0) {
				map->remove_tempo (t);
				break;
			}
		}
	}
	Temporal::TempoPoint const& first = map->tempos ().front ();
	map->change_tempo (const_cast<Temporal::TempoPoint&> (first), with_quarters (first, tempo));

	/* the playhead stays in its bar and beat */
	samplepos_t const to = map->sample_at (at);
	TempoMap::update (map);
	if (to != pos) {
		_session->request_locate (to, false, MustStop);
	}
	return true;
}

/** Change the tempo from the next beat on. What went by until then, and until
 * we got here, is made up during that beat, so that the following one is in time. */
void
ArtesaLink::follow_rolling (double tempo)
{
	samplepos_t pos;
	double      t;
	_impl->position (pos, t);

	double const now  = _impl->now ();
	double const rate = _session->sample_rate ();

	TempoMap::WritableSharedPtr map = TempoMap::write_copy ();

	/* changes of ours that have not been reached yet are no longer needed */
	/* (tracks are read ahead of the playhead, by their latency) */
	samplepos_t const from = pos + (samplepos_t)(std::max (0., now - t) * 1e-6 * rate + 0.08 * rate) + 2 * _session->get_block_size () + _session->worst_latency_preroll ();
	Beats const       qf   = map->quarters_at_sample (from);

	for (auto p = _points.begin (); p != _points.end ();) {
		if (*p > qf) {
			for (auto const& tp : map->tempos ()) {
				if (tp.beats () == *p && tp.sclock () != 0) {
					map->remove_tempo (tp);
					break;
				}
			}
			p = _points.erase (p);
		} else {
			++p;
		}
	}

	Temporal::TempoMetric const m    = map->metric_at (Temporal::timepos_t (from));
	Beats const                 unit = Beats::from_double (4. / m.meter ().note_value ());
	Beats const                 bar  = m.quarters_at (Temporal::BBT_Time (map->bbt_at (Temporal::timepos_t (from)).bars, 1, 0));
	Beats                       b1   = bar;
	while (b1 <= qf) {
		b1 += unit;
	}
	Beats const           b2   = b1 + unit;
	Temporal::Tempo const like = m.tempo ();
	double const          u    = Temporal::DoubleableBeats (unit).to_double ();

	/* where the shared beat will be when we reach b1 */
	samplepos_t const s1  = map->sample_at (b1);
	double const      t1  = t + (s1 - pos) * 1e6 / rate;
	auto              st  = _impl->link.captureAppSessionState ();
	Phase const       ph (map, s1, AlignBeat);
	double            err = 0;
	if (_impl->link.numPeers () > 0) {
		err = wrap (st.phaseAtTime (microseconds (llround (t1)), ph.quantum) - ph.phase, ph.quantum);
	}
	double const dur = (u - err) * 60. / tempo; /* seconds from b1 to b2 */

	if (fabs (err) * 60. / tempo > 0.0005) {
		map->set_tempo (with_quarters (like, u * 60. / dur), Temporal::timepos_t (b1));
		_points.push_back (b1);
		map->set_tempo (with_quarters (like, tempo), Temporal::timepos_t (b2));
		_points.push_back (b2);
	} else {
		map->set_tempo (with_quarters (like, tempo), Temporal::timepos_t (b1));
		_points.push_back (b1);
	}
	_impl->leave_until = t1 + (dur + 0.2) * 1e6;
	TempoMap::update (map);
}

/* ---- process thread ---------------------------------------------------- */

double
ArtesaLink::cycle (Session& s, pframes_t nframes)
{
	if (!_enabled || &s != _session) {
		return 1.;
	}
	Impl&        p    = *_impl;
	double const rate = s.sample_rate ();

	p.tick (nframes, rate);

	if (p.forget.exchange (false)) {
		p.related = false;
	}

	bool const usable = !s.config.get_external_sync () && !s.exporting () && s.actual_speed () == 1.;

	if (!usable || !s.transport_state_rolling ()) {
		p.related = false;
		p.waiting = false;
		p.rolling = false;
		p.ratio   = 1.;
		return 1.;
	}

	samplepos_t const pos  = s.transport_sample ();
	samplecnt_t const wait = s.remaining_latency_preroll ();
	p.publish (pos, p.t0 + wait * 1e6 / rate);

	if (wait > 0) {
		p.ratio = 1.;
		return 1.;
	}
	p.waiting = false;
	if (s.locate_pending ()) {
		p.ratio = 1.;
		return 1.;
	}
	p.rolling = true;

	if (s.actively_recording () || TriggerBox::cue_recording ()) {
		_recorded = true;
	}

	TempoMap::SharedPtr         map (TempoMap::fetch ());
	Temporal::TempoMetric const m   = map->metric_at (Temporal::timepos_t (pos));
	double const                q   = quarters (m, pos);
	microseconds const          t (llround (p.t0));
	auto                        st  = p.link.captureAudioSessionState ();

	if (_leading) {
		double const tempo = m.tempo ().ramped () ? m.tempo ().note_types_per_minute_at_DOUBLE (Temporal::timepos_t (pos)) * 4. / m.tempo ().note_type () : m.tempo ().quarter_notes_per_minute ();
		if (fabs (tempo - st.tempo ()) > tempo_tolerance && p.t0 - p.last_set > 40000) {
			p.last_set = p.t0;
			st.setTempo (tempo, t);
			p.link.commitAudioSessionState (st);
		}
	}

	if (!p.related) {
		/* turned on while rolling: be where the bars match */
		Phase const ph (map, pos, _align);
		p.quantum  = ph.quantum;
		p.offset   = st.beatAtTime (t, p.quantum) - q - wrap (st.phaseAtTime (t, p.quantum) - ph.phase, p.quantum);
		p.related  = true;
		p.prev_pos = -1;
		p.late_for = 0;
	} else if (p.prev_pos >= 0 && pos < p.prev_pos && s.get_play_loop ()) {
		/* back to the start of the loop: go on counting */
		samplepos_t const expected = p.prev_pos + Port::cycle_nframes ();
		p.offset += quarters (map->metric_at (Temporal::timepos_t (expected)), expected) - q;
	}
	p.prev_pos = pos;

	double const err = st.beatAtTime (t, p.quantum) - q - p.offset; /* > 0: we are late */

	if (p.link.numPeers () == 0) {
		/* nobody to disturb: our beat is the shared one */
		if (fabs (err) > 0.0005 && p.t0 - p.last_set > 40000) {
			p.last_set = p.t0;
			st.forceBeatAtTime (q + p.offset, t, p.quantum);
			p.link.commitAudioSessionState (st);
		}
		p.error = 0;
		p.ratio = 1.;
		return 1.;
	}

	double const sec = err * 60. / st.tempo ();
	p.error          = sec;

	if (p.t0 < p.leave_until) {
		p.late_for = 0;
		p.ratio    = 1.;
		return 1.;
	}
	if (fabs (sec) > max_drift) {
		p.late_for += nframes / rate;
		if (p.late_for > 0.25 && !s.actively_recording ()) {
			p.late_for = 0;
			p.realign  = true;
		}
		p.ratio = 1.;
		return 1.;
	}
	p.late_for = 0;

	/* begin at 1 ms, and go on until it is as good as gone. 0.3 % is some 5 cents */
	if (fabs (sec) > (p.ratio == 1. ? 0.001 : 0.0001)) {
		double const r = std::max (-0.003, std::min (0.003, sec * 0.5));
		p.ratio        = 1. + (r < 0 ? std::min (r, -0.00005) : std::max (r, 0.00005));
	} else {
		p.ratio = 1.;
	}
	return p.ratio;
}

samplecnt_t
ArtesaLink::start_delay (Session& s, samplepos_t pos, samplecnt_t min_delay)
{
	if (!_enabled || &s != _session || s.config.get_external_sync () || s.exporting () || !_impl->running) {
		return min_delay;
	}
	Impl&               p    = *_impl;
	double const        rate = s.sample_rate ();
	TempoMap::SharedPtr map (TempoMap::use ());
	Phase const         ph (map, pos, _align);
	double const        q    = quarters (map->metric_at (Temporal::timepos_t (pos)), pos);
	double              t    = p.t0 + min_delay * 1e6 / rate;
	auto                st   = p.link.captureAudioSessionState ();
	bool                commit = false;
	samplecnt_t         extra  = 0;

	if (p.link.numPeers () == 0) {
		st.forceBeatAtTime (ceil (std::max (0., q) / ph.quantum) * ph.quantum + ph.phase, microseconds (llround (t)), ph.quantum);
		commit = true;
	} else {
		double d = ph.phase - st.phaseAtTime (microseconds (llround (t)), ph.quantum);
		d        = fmod (d + 2 * ph.quantum, ph.quantum);
		if ((ph.quantum - d) * 60. / st.tempo () > 0.0015) {
			extra = llround (d * 60. / st.tempo () * rate);
			t += extra * 1e6 / rate;
		}
	}
	if (_start_stop && !st.isPlaying ()) {
		st.setIsPlaying (true, microseconds (llround (t)));
		commit    = true;
		p.started = true;
	}
	if (commit) {
		p.link.commitAudioSessionState (st);
	}

	microseconds const tt (llround (t));
	p.quantum  = ph.quantum;
	p.offset   = st.beatAtTime (tt, p.quantum) - q - wrap (st.phaseAtTime (tt, p.quantum) - ph.phase, p.quantum);
	p.related  = true;
	p.prev_pos = -1;
	p.late_for = 0;
	p.ratio    = 1.;
	p.waiting  = extra > 0;

	return min_delay + extra;
}
