/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#pragma once

#include <array>
#include <atomic>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "pbd/controllable.h"
#include "pbd/id.h"
#include "pbd/signals.h"

#include "ardour/libardour_visibility.h"
#include "ardour/types.h"

class XMLNode;

namespace ARDOUR {

class AutomationControl;
class BufferSet;
class PluginInsert;
class Route;
class Session;

/** Artesa: what moves one control. Lives as long as the program, so that no
 * thread can hold a stale one; recycled. */
struct LIBARDOUR_API ArtesaModTarget {
	static const uint32_t grid       = 64;
	static const uint32_t max_points = 8192 / 64 + 2;

	ArtesaModTarget () : control (0), points (0) { offset.fill (0); }

	AutomationControl const*      control;
	uint32_t                      points; ///< valid ones, process thread
	std::array<float, max_points> offset; ///< process thread, for this cycle

	/** the value to use at grid point `k`, given the control's own */
	double apply (double base, uint32_t k) const;
};

typedef std::vector<ArtesaModTarget*> ArtesaModTargets;

/** Artesa: what is heard in a route, for modulators that listen. Same lifetime. */
struct LIBARDOUR_API ArtesaModTap {
	ArtesaModTap () { peak.fill (0); }

	struct Note { uint32_t point; bool on; };

	uint32_t                                       points = 0;
	std::array<float, ArtesaModTarget::max_points> peak;
	std::array<Note, 64>                           notes;
	uint32_t                                       n_notes   = 0;
	bool                                           midi_done = false; ///< in this cycle

	/* process thread */
	void start (pframes_t);
	void audio (BufferSet&, pframes_t);
	void midi (BufferSet&, pframes_t);
};

/** Artesa: modulators.
 *
 * LFOs, step patterns, envelopes, envelope followers and macros that move
 * parameters of plugins, faders, sends, trims and panners around the value
 * the user (or automation) has set. That value is never overwritten: what a
 * control reports, records and saves is always the user's.
 *
 * Values are computed once per process cycle on a grid of `grid` samples,
 * before any route runs. Everything here except the parts marked "process
 * thread" belongs to the GUI thread. */
class LIBARDOUR_API ArtesaModulation
{
public:
	static ArtesaModulation& instance ();

	static const uint32_t grid       = ArtesaModTarget::grid;
	static const uint32_t max_points = ArtesaModTarget::max_points;

	enum Type { LFO, Steps, Envelope, Follower, Macro };
	enum Shape { Sine, Triangle, SawUp, SawDown, Square, SampleHold, SmoothRandom };
	enum Trigger { TriggerNotes, TriggerLevel, TriggerTempo };

	struct Modulator {
		uint32_t    id      = 0;
		Type        type    = LFO;
		std::string name;
		bool        enabled = true;
		bool        bipolar = true;   ///< -1..1 around the parameter's value; else 0..1, one direction

		/* LFO, Steps; Envelope when triggered by the tempo */
		bool   sync  = true;
		double beats = 1.0;           ///< period in quarter notes, when synced (a step's, for Steps)
		double hz    = 1.0;           ///< otherwise
		double phase = 0.0;           ///< 0..1
		Shape  shape = Sine;
		double width = 0.5;           ///< of the square; how long the tempo holds an envelope

		std::vector<float> steps;     ///< 0..1
		double             glide = 0; ///< 0..1 of a step

		/* Envelope, Follower: seconds */
		double attack  = 0.01;
		double decay   = 0.2;
		double sustain = 0.5;
		double release = 0.2;

		Trigger  trigger = TriggerNotes;
		PBD::ID  source = PBD::ID (0);              ///< route that is listened to (Follower; Envelope by notes or level)
		double   threshold_db = -24;
		double   gain_db      = 0;    ///< Follower

		double value = 0;             ///< Macro, 0..1
	};

	struct Link {
		uint32_t                         modulator;
		std::weak_ptr<AutomationControl> control;
		PBD::ID                          control_id;
		double                           depth;   ///< -1..1 of the parameter's whole range
		std::string                      name;    ///< for display
		bool                             resolved = true; ///< false: its plugin is missing
	};

	typedef ArtesaModTarget       Target;
	typedef ArtesaModTap          Tap;
	typedef std::vector<Target*>  Targets;

	void set_session (Session*);
	Session* session () const { return _session; }

	std::vector<Modulator> const& modulators () const { return _modulators; }
	std::vector<Link> const&      links () const { return _links; }
	Modulator const*              get (uint32_t id) const;

	uint32_t add (Modulator);               ///< returns its id
	bool     change (Modulator const&);     ///< by id
	void     remove (uint32_t id);
	void     prune ();                      ///< forget controls that no longer exist; call now and then

	bool        can_modulate (std::shared_ptr<AutomationControl>) const;
	bool        link (uint32_t id, std::shared_ptr<AutomationControl>, double depth, std::string const& name); ///< or change the depth
	void        unlink (uint32_t id, PBD::ID const& control);
	uint32_t    count (PluginInsert const&) const; ///< links to its parameters

	float output (uint32_t id) const;       ///< last value, for meters

	/* settings as controls, for MIDI learn. They exist from when somebody
	 * asks for them, and keep their id with the session. */
	enum Setting { SValue, SSpeed, SPhase, SWidth, SGlide, SAttack, SDecay, SSustain, SRelease, SThreshold, SGain, SEnabled, SDepth };

	std::vector<Setting>               settings (Modulator const&) const; ///< the ones that matter for it; not SDepth
	static std::string                 setting_name (Setting);
	/** SDepth: of the link to `control` */
	std::shared_ptr<PBD::Controllable> setting (uint32_t id, Setting, PBD::ID const& control = PBD::ID (0));
	std::string                        describe (std::shared_ptr<PBD::Controllable>) const; ///< empty: not one of these
	/** settings were moved from another thread (which emits SettingMoved): take them over */
	void                               settings_moved ();
	PBD::Signal<void()>                SettingMoved;
	PBD::Signal<void()>                SettingsTaken; ///< instead of Changed: only numbers did

	PBD::Signal<void()> Changed; ///< modulators or links were added, changed or removed

	/** process thread: before the routes run */
	void begin_cycle (Session&, samplepos_t start, pframes_t nframes, bool rolling);

private:
	ArtesaModulation ();

	struct State {                      ///< of a running modulator; process thread
		double   phase    = -1e18;      ///< last period (envelope by tempo)
		double   env      = 0;
		int      stage    = 0;          ///< 0 idle/release, 1 attack, 2 decay/sustain
		int      held     = 0;
		bool     above    = false;
		double   macro    = -1;
		std::atomic<float> out { 0 };
	};

	struct RT {
		struct Item {
			Modulator m;
			State*    state;
			Tap*      tap;
			std::vector<std::pair<Target*, float> > links;
			std::array<float, max_points> v;
		};
		std::vector<Item>                      items;
		std::vector<Target*>                   targets;
		std::vector<std::unique_ptr<Targets> > sets;
	};

	void run_item (RT::Item&, uint32_t points, pframes_t nframes, double q0, double q1, double t0, double sr, bool rolling);

	class Knob;
	double knob_value (Knob const&) const; ///< 0..1, from the modulator or link
	bool   turn (Knob const&, double);
	void   drop_knobs (uint32_t id, PBD::ID const* control);
	void   sync_knobs ();

	void publish ();
	void retire ();
	void save ();
	Target* new_target ();

	Session*               _session;
	std::vector<Modulator> _modulators;
	std::vector<Link>      _links;
	uint32_t               _next_id;
	std::vector<std::shared_ptr<Knob> > _knobs;

	std::vector<std::pair<uint32_t, State*> >       _states;
	std::vector<std::pair<PBD::ID, Target*> >       _targets;
	std::vector<std::pair<uint64_t, Target*> >      _free_targets;
	std::vector<std::pair<int, std::weak_ptr<AutomationControl> > > _restore;
	std::vector<std::weak_ptr<PluginInsert> >       _with_set;
	std::vector<std::weak_ptr<Route> >              _with_tap;
	std::vector<std::pair<PBD::ID, Tap*> >          _taps;

	std::unique_ptr<RT>                                     _current;
	std::vector<std::pair<uint64_t, std::unique_ptr<RT> > > _old;
	std::atomic<RT*>                                        _rt;
	std::atomic<uint64_t>                                   _cycle;
	double                                                  _free_beats;   ///< process thread
	double                                                  _free_seconds;
};

} // namespace ARDOUR
