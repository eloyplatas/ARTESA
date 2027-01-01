/*
 * Copyright (C) 2021-2022 Paul Davis <paul@linuxaudiosystems.com>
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
 *
 * You should have received a copy of the GNU General Public License along
 * with this program; if not, write to the Free Software Foundation, Inc.,
 * 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA.
 */

#include <algorithm>
#include <iostream>
#include <fstream>
#include <cstdlib>
#include <memory>
#include <mutex>
#include <set>
#include <sstream>
#include <vector>

#include <glibmm.h>

#include <rubberband/RubberBandStretcher.h>

#include "pbd/basename.h"
#include "pbd/compose.h"
#include "pbd/failed_constructor.h"
#include "pbd/pthread_utils.h"
#include "pbd/types_convert.h"
#include "pbd/unwind.h"

#include "temporal/tempo.h"
#include "temporal/bbt_time.h"

#include "evoral/Curve.h"

#include "ardour/amp.h"
#include "ardour/async_midi_port.h"
#include "ardour/audio_track.h"
#include "ardour/audioengine.h"
#include "ardour/audioregion.h"
#include "ardour/auditioner.h"
#include "ardour/audio_buffer.h"
#include "ardour/debug.h"
#include "ardour/import_status.h"
#include "ardour/midi_buffer.h"
#include "ardour/midi_channel_filter.h"
#include "ardour/midi_cursor.h"
#include "ardour/midi_model.h"
#include "ardour/midi_state_tracker.h"
#include "ardour/midi_region.h"
#include "ardour/midi_track.h"
#include "ardour/minibpm.h"
#include "ardour/port.h"
#include "ardour/region_factory.h"
#include "ardour/runtime_functions.h"
#include "ardour/session.h"
#include "ardour/session_playlists.h"
#include "ardour/session_object.h"
#include "ardour/sidechain.h"
#include "ardour/source_factory.h"
#include "ardour/smf_source.h"
#include "ardour/sndfilesource.h"
#include "ardour/triggerbox.h"
#include "ardour/types_convert.h"

#include "pbd/i18n.h"

using namespace PBD;
using namespace ARDOUR;
using std::string;
using std::cerr;
using std::endl;

namespace ARDOUR {
	namespace Properties {
		PBD::PropertyDescriptor<bool> running;
		PBD::PropertyDescriptor<bool> legato;
		PBD::PropertyDescriptor<bool> use_follow_length;
		PBD::PropertyDescriptor<Temporal::BBT_Offset> quantization;
		PBD::PropertyDescriptor<Temporal::BBT_Offset> follow_length;
		PBD::PropertyDescriptor<Temporal::BBT_Offset> capture_duration;
		PBD::PropertyDescriptor<Trigger::LaunchStyle> launch_style;
		PBD::PropertyDescriptor<ARDOUR::FollowAction> follow_action0;
		PBD::PropertyDescriptor<ARDOUR::FollowAction> follow_action1;
		PBD::PropertyDescriptor<uint32_t> currently_playing;
		PBD::PropertyDescriptor<uint32_t> queued;
		PBD::PropertyDescriptor<uint32_t> follow_count;
		PBD::PropertyDescriptor<int> follow_action_probability;
		PBD::PropertyDescriptor<float> velocity_effect;
		PBD::PropertyDescriptor<gain_t> gain;
		PBD::PropertyDescriptor<bool> stretchable;
		PBD::PropertyDescriptor<bool> cue_isolated;
		PBD::PropertyDescriptor<bool> allow_patch_changes;
		PBD::PropertyDescriptor<Trigger::StretchMode> stretch_mode;
		PBD::PropertyDescriptor<bool> tempo_meter;  /* only to transmit updates, not storage */
		PBD::PropertyDescriptor<bool> patch_change;  /* only to transmit updates, not storage */
		PBD::PropertyDescriptor<bool> channel_map;  /* only to transmit updates, not storage */
		PBD::PropertyDescriptor<bool> used_channels;  /* only to transmit updates, not storage */
		PBD::PropertyDescriptor<bool> region;  /* only to transmit updates, not storage */
	}
}

PropertyChange
TriggerBox::all_trigger_props()
{
	PropertyChange all;
	all.add(Properties::name);
	all.add(Properties::color);
	all.add(Properties::legato);
	all.add(Properties::use_follow_length);
	all.add(Properties::quantization);
	all.add(Properties::follow_length);
	all.add(Properties::capture_duration);
	all.add(Properties::follow_count);
	all.add(Properties::launch_style);
	all.add(Properties::follow_action0);
	all.add(Properties::follow_action1);
	all.add(Properties::follow_action_probability);
	all.add(Properties::velocity_effect);
	all.add(Properties::gain);
	all.add(Properties::stretchable);
	all.add(Properties::cue_isolated);
	all.add(Properties::allow_patch_changes);
	all.add(Properties::stretch_mode);
	all.add(Properties::tempo_meter);
	all.add(Properties::stretchable);
	all.add(Properties::patch_change);
	all.add(Properties::channel_map);
	all.add(Properties::used_channels);
	all.add(Properties::region);

	return all;
}

std::string
ARDOUR::cue_marker_name (int32_t index)
{
	/* this somewhat weird code structure is intended to allow for easy and
	 * correct translation.
	 */

	using std::string;

	if (index == CueRecord::stop_all) {
		/* this is a reasonable "stop" icon */
		return string (X_(u8"\u25a1"));
	}

	switch (index) {
	case 0: return string (_("A"));
	case 1: return string (_("B"));
	case 2: return string (_("C"));
	case 3: return string (_("D"));
	case 4: return string (_("E"));
	case 5: return string (_("F"));
	case 6: return string (_("G"));
	case 7: return string (_("H"));
	case 8: return string (_("I"));
	case 9: return string (_("J"));
	case 10: return string (_("K"));
	case 11: return string (_("L"));
	case 12: return string (_("M"));
	case 13: return string (_("N"));
	case 14: return string (_("O"));
	case 15: return string (_("P"));
	case 16: return string (_("Q"));
	case 17: return string (_("R"));
	case 18: return string (_("S"));
	case 19: return string (_("T"));
	case 20: return string (_("U"));
	case 21: return string (_("V"));
	case 22: return string (_("W"));
	case 23: return string (_("X"));
	case 24: return string (_("Y"));
	case 25: return string (_("Z"));
	}

	/* Artesa: more than 26 scenes: AA, AB, ... */
	if (index >= 26 && index < 26 * 27) {
		string n;
		n += (char)('A' + index / 26 - 1);
		n += (char)('A' + index % 26);
		return n;
	}

	return string();
}

FollowAction::FollowAction (std::string const & str)
{
	std::string::size_type colon = str.find_first_of (':');

	if (colon == std::string::npos) {
		throw failed_constructor ();
	}

	type = FollowAction::Type (string_2_enum (str.substr (0, colon), type));

	/* We use the ulong representation of the bitset because the string
	   version is absurd.
	*/
	unsigned long ul;
	std::stringstream ss (str.substr (colon+1));
	ss >> ul;
	if (!ss) {
		throw failed_constructor();
	}
	targets = Targets (ul);
}

std::string
FollowAction::to_string () const
{
	/* We use the ulong representation of the bitset because the string
	   version is absurd.
	*/
	return string_compose ("%1:%2", enum_2_string (type), targets.to_ulong());
}


Trigger * const Trigger::MagicClearPointerValue = reinterpret_cast<Trigger*> (static_cast<uintptr_t>(0xfeedface));
PBD::Signal<void(PropertyChange,Trigger*)> Trigger::TriggerPropertyChange;
PBD::Signal<void(Trigger const *)> Trigger::TriggerArmChanged;

Trigger::Trigger (uint32_t n, TriggerBox& b)
	: _launch_style (Properties::launch_style, OneShot)
	, _follow_action0 (Properties::follow_action0, FollowAction (FollowAction::Again))
	, _follow_action1 (Properties::follow_action1, FollowAction (FollowAction::Stop))
	, _follow_action_probability (Properties::follow_action_probability, 0)
	, _follow_count (Properties::follow_count, 1)
	, _quantization (Properties::quantization, Temporal::BBT_Offset (1, 0, 0))
	, _follow_length (Properties::follow_length, Temporal::BBT_Offset (1, 0, 0))
	, _capture_duration (Properties::capture_duration, Temporal::BBT_Offset (1, 0, 0))
	, _use_follow_length (Properties::use_follow_length, false)
	, _legato (Properties::legato, false)
	, _gain (Properties::gain, 1.0)
	, _velocity_effect (Properties::velocity_effect, 0.)
	, _stretchable (Properties::stretchable, true)
	, _cue_isolated (Properties::cue_isolated, false)
	, _allow_patch_changes (Properties::allow_patch_changes, true)
	, _stretch_mode (Properties::stretch_mode, Trigger::Crisp)
	, _name (Properties::name, "")
	, _color (Properties::color, 0xBEBEBEFF)
	, process_index (0)
	, final_process_index (0)
	, _box (b)
	, _state (Stopped)
	, _playout (false)
	, _bang (0)
	, _unbang (0)
	, _index (n)
	, _loop_cnt (0)
	, _ui (0)
	, _explicitly_stopped (false)
	, _stop_pending (false)
	, _retrigger_pending (false)
	, _switching (false)
	, _natural_length (0)
	, _late_start (false)
	, _unattended (false)
	, _sounds_already (false)
	, _scene_switch (false)
	, _pending_velocity_gain (1.0)
	, _velocity_gain (1.0)
	, _cue_launched (false)
	, _armed (false)
	, _used_channels (Evoral::SMF::UsedChannels())
	, _estimated_tempo (0.)
	, _segment_tempo (0.)
	, _beatcnt (0.)
	, _meter (4, 4)
	, expected_end_sample (0)
	, _pending (nullptr)
	, last_property_generation (0)
	, pending_swap (nullptr)
{
	add_property (_launch_style);
	add_property (_follow_action0);
	add_property (_follow_action1);
	add_property (_follow_action_probability);
	add_property (_follow_count);
	add_property (_quantization);
	add_property (_follow_length);
	add_property (_capture_duration);
	add_property (_use_follow_length);
	add_property (_legato);
	add_property (_name);
	add_property (_gain);
	add_property (_velocity_effect);
	add_property (_stretchable);
	add_property (_allow_patch_changes);
	add_property (_cue_isolated);
	add_property (_color);
	add_property (_stretch_mode);

	copy_to_ui_state ();
}

std::shared_ptr<TriggerBox>
Trigger::boxptr() const
{
	return _box.shared_from_this();
}

/** Artesa: regions and notes tell their triggers about changes, in the thread that makes them. The
 * worker can be deleting that trigger at the same time. Not used by the process thread. */
static std::recursive_mutex signal_lock;
static std::set<Trigger const *> listening;

static void
stop_listening (Trigger const * t)
{
	std::lock_guard<std::recursive_mutex> lm (signal_lock);
	listening.erase (t);
}

template<typename Fn> static void
if_listening (Trigger const * t, Fn fn)
{
	std::lock_guard<std::recursive_mutex> lm (signal_lock);
	if (listening.count (t)) {
		fn ();
	}
}

void
Trigger::request_trigger_delete (Trigger* t)
{
	TriggerBox::worker->request_delete_trigger (t);
}

void
Trigger::_arm (Temporal::BBT_Offset const & duration)
{
	Track* trk = static_cast<Track*> (_box.owner());

	if (trk->rec_enable_control()->get_value()) {
		/* Cannot arm slots for recording if track is rec-enabled,
		   since that creates ambiguity about what the track is doing
		   during a process callback
		*/
		return;
	}

	if (_box.record_enabled() == Recording) {
		return;
	}

	/* trigger arming is mutually exclusive within a given TriggerBox */

	_box.disarm_all ();

	int chns;

	if (trk->data_type() == DataType::AUDIO) {
		chns = dynamic_cast<AudioTrack*> (trk)->input()->n_ports().n_audio();
	} else {
		chns = 0;
	}

	_box.arm_from_another_thread (*this, _box.session().transport_sample(), chns, duration);

	if (!_armed) {
		_armed = true;
		ArmChanged(); /* EMIT SIGNAL */
		TriggerArmChanged (this); /* EMIT SIGNAL */
	}
}

void
Trigger::disarm ()
{
	if (_armed) {
		_armed = false;
		// _box.disarm ();
		ArmChanged(); /* EMIT SIGNAL */
		TriggerArmChanged (this);
	}
}

void
Trigger::get_ui_state (Trigger::UIState &state) const
{
	/* this is used for operations like d&d when we want to query the current state */
	/* you can't return ui_state here because that struct is used to queue properties that are being input *to* the trigger */
	/* TODO: rename our member variable ui_state to _queued_ui_state or similar @paul ? */
	/* Artesa: with the changes that a playing trigger has not picked up yet */
	state.launch_style = launch_style ();
	state.follow_action0 = follow_action0 ();
	state.follow_action1 = follow_action1 ();
	state.follow_action_probability = follow_action_probability ();
	state.follow_count = follow_count ();
	state.quantization = quantization ();
	state.follow_length = follow_length ();
	state.capture_duration = capture_duration ();
	state.use_follow_length = use_follow_length ();
	state.legato = legato ();
	state.gain = gain ();
	state.velocity_effect = velocity_effect ();
	state.stretchable = stretchable ();
	state.allow_patch_changes = allow_patch_changes ();
	state.cue_isolated = cue_isolated ();
	state.stretch_mode = ui_state.stretch_mode;

	state.name = _name;
	state.color = _color;

	state.used_channels = used_channels();
	for (int i = 0; i<16; i++) {
		copy_patch_change (state.patch_change[i], ui_state.patch_change[i]);
	}

	/* tempo is currently not a property */
	state.tempo = segment_tempo();
}

void
Trigger::set_ui_state (Trigger::UIState &state)
{
	/* tempo is currently outside the scope of ui_state. Artesa: it goes first, because it
	 * also sets a follow length, and the one we are given is better */
	if (state.tempo > 0) {
		set_segment_tempo(state.tempo);
	}

	ui_state = state;

	if (state.used_channels.none ()) {
		/* Artesa: nothing about MIDI was given; keep what the clip has */
		ui_state.used_channels = _used_channels;
		for (int i = 0; i<16; i++) {
			copy_patch_change (ui_state.patch_change[i], _patch_change[i]);
		}
	}

	/* increment ui_state generation so vals will get loaded when the trigger stops */
	unsigned int g = ui_state.generation.load();
	while (!ui_state.generation.compare_exchange_strong (g, g+1));

	/* ui_state = state resets the generation: make sure that it counts as a change */
	last_property_generation = ui_state.generation.load() + 1;
}

void
Trigger::update_properties ()
{
	/* Don't update unless there is evidence of a change */

	unsigned int g;

	while ((g = ui_state.generation.load()) != last_property_generation) {

		StretchMode old_stretch = _stretch_mode;

		_launch_style = ui_state.launch_style;
		_follow_action0 = ui_state.follow_action0;
		_follow_action1 = ui_state.follow_action1;
		_follow_action_probability = ui_state.follow_action_probability;
		_follow_count = ui_state.follow_count;
		_quantization = ui_state.quantization;
		_follow_length = ui_state.follow_length;
		_capture_duration = ui_state.capture_duration;
		_use_follow_length = ui_state.use_follow_length;
		_legato = ui_state.legato;
		_gain = ui_state.gain;
		_velocity_effect = ui_state.velocity_effect;
		_stretchable = ui_state.stretchable;
		_allow_patch_changes = ui_state.allow_patch_changes;
		_cue_isolated = ui_state.cue_isolated;
		_stretch_mode = ui_state.stretch_mode;
		_color = ui_state.color;

		/* @paul: is this safe to do here ?*/
		/* the UI only allows changing stretch_mode when the clip is stopped,
		 * and you can't d+d or create a new clip while it's playing, so I think it's OK */
		if (_stretch_mode != old_stretch) {
			setup_stretcher ();
		}

		/* during construction of a new trigger, the ui_state.name is initialized and queued
		 *   ...but in the interim, we have likely been assigned a name in a separate thread (importing the region)
		 *   ...so don't overwrite our name if ui_state.name is empty
		 */
		if (ui_state.name != "" ) {
			_name = ui_state.name;
		}

		_used_channels = ui_state.used_channels;

		for (int chan = 0; chan<16; chan++) {
			copy_patch_change (_patch_change[chan], ui_state.patch_change[chan]);
		}

		last_property_generation = g;
	}

	/* we get here when we were able to copy the entire set of properties
	 * without the ui_state.generation value changing during the copy, or
	 * when no update appeared to be required.
	 */
}

void
Trigger::copy_to_ui_state ()
{
	/* usable only at object creation */

	ui_state.launch_style = _launch_style;
	ui_state.follow_action0 = _follow_action0;
	ui_state.follow_action1 = _follow_action1;
	ui_state.follow_action_probability = _follow_action_probability;
	ui_state.follow_count = _follow_count;
	ui_state.quantization = _quantization;
	ui_state.follow_length = _follow_length;
	ui_state.capture_duration = _capture_duration;
	ui_state.use_follow_length = _use_follow_length;
	ui_state.legato = _legato;
	ui_state.gain = _gain;
	ui_state.velocity_effect = _velocity_effect;
	ui_state.stretchable = _stretchable;
	ui_state.cue_isolated = _cue_isolated;
	ui_state.allow_patch_changes = _allow_patch_changes;
	ui_state.stretch_mode = _stretch_mode;
	ui_state.name = _name;
	ui_state.color = _color;

	ui_state.used_channels = _used_channels;
	for (int i = 0; i<16; i++) {
		copy_patch_change (ui_state.patch_change[i], _patch_change[i]);
	}
}

void
Trigger::send_property_change (PropertyChange pc)
{
	if (_box.fast_forwarding()) {
		return;
	}

	PropertyChanged (pc);
	/* emit static signal for global observers */
	TriggerPropertyChange (pc, this);
}

void
Trigger::set_pending (Trigger* t)
{
	Trigger* old = _pending.exchange (t);
	if (old && old != MagicClearPointerValue) {
		/* new pending trigger set before existing pending trigger was used.
		 * Artesa: the worker may be looking at it (::own_region()) */
		if (TriggerBox::worker) {
			request_trigger_delete (old);
		} else {
			delete old;
		}
	}
}

Trigger*
Trigger::swap_pending (Trigger* t)
{
	return _pending.exchange (t);
}

bool
Trigger::will_not_follow () const
{
	/* Artesa: what counts is the one that can be chosen, also if it is the right one */
	return (_follow_action0.val().type == FollowAction::None || _follow_action_probability >= 100) &&
		(_follow_action1.val().type == FollowAction::None || _follow_action_probability <= 0);
}

#define TRIGGER_UI_SET(name,type) \
void \
Trigger::set_ ## name (type val) \
{ \
	unsigned int g = ui_state.generation.load(); \
	do { ui_state.name = val; } while (!ui_state.generation.compare_exchange_strong (g, g+1)); \
	DEBUG_TRACE (DEBUG::Triggers, string_compose ("trigger %1 property& cas-set: %2 gen %3\n", index(), _ ## name.property_name(), ui_state.generation.load())); \
	send_property_change (Properties::name); /* EMIT SIGNAL */ \
	_box.session().set_dirty (); \
} \
type \
Trigger::name () const \
{ \
	unsigned int g = ui_state.generation.load (); \
	type val; \
\
	do { val = ui_state.name; } while (ui_state.generation.load () != g); \
\
	return val; \
}

#define TRIGGER_UI_SET_CONST_REF(name,type) \
void \
Trigger::set_ ## name (type const & val) \
{ \
	unsigned int g = ui_state.generation.load(); \
	do { ui_state.name = val; } while (!ui_state.generation.compare_exchange_strong (g, g+1)); \
	DEBUG_TRACE (DEBUG::Triggers, string_compose ("trigger %1 property& cas-set: %2 gen %3\n", index(), _ ## name.property_name(), ui_state.generation.load())); \
	send_property_change (Properties::name); /* EMIT SIGNAL */ \
	_box.session().set_dirty (); \
} \
type \
Trigger::name () const \
{ \
	unsigned int g = ui_state.generation.load (); \
	type val; \
\
	do { val = ui_state.name; } while (ui_state.generation.load () != g); \
\
	return val; \
}

/* these params are central to the triggerbox behavior and must only be applied at ::retrigger() via ::update_properties()  */
TRIGGER_UI_SET (cue_isolated,bool)
TRIGGER_UI_SET (stretchable, bool)
TRIGGER_UI_SET (velocity_effect, float)
TRIGGER_UI_SET (follow_count, uint32_t)
TRIGGER_UI_SET_CONST_REF (follow_action0, FollowAction)
TRIGGER_UI_SET_CONST_REF (follow_action1, FollowAction)
TRIGGER_UI_SET (launch_style, Trigger::LaunchStyle)
TRIGGER_UI_SET_CONST_REF (follow_length, Temporal::BBT_Offset)
TRIGGER_UI_SET_CONST_REF (capture_duration, Temporal::BBT_Offset)
TRIGGER_UI_SET (use_follow_length, bool)
TRIGGER_UI_SET (legato, bool)
TRIGGER_UI_SET (follow_action_probability, int)
TRIGGER_UI_SET_CONST_REF (quantization, Temporal::BBT_Offset)

#define TRIGGER_DIRECT_SET(name,type) \
void \
Trigger::set_ ## name (type val) \
{ \
	if (_ ## name == val) { return; } \
	_ ## name = val; \
	ui_state.name = val; \
	unsigned int g = ui_state.generation.load(); \
	do { ui_state.name = val; } while (!ui_state.generation.compare_exchange_strong (g, g+1)); \
	DEBUG_TRACE (DEBUG::Triggers, string_compose ("trigger %1 property& cas-set: %2 gen %3\n", index(), _ ## name.property_name(), ui_state.generation.load())); \
	send_property_change (Properties::name); /* EMIT SIGNAL */ \
	_box.session().set_dirty (); \
} \
type \
Trigger::name () const \
{ \
	return _ ## name; \
}

#define TRIGGER_DIRECT_SET_CONST_REF(name,type) \
void \
Trigger::set_ ## name (type const & val) \
{ \
	if (_ ## name == val) { return; } \
	_ ## name = val; \
	ui_state.name = val; \
	unsigned int g = ui_state.generation.load(); \
	do { ui_state.name = val; } while (!ui_state.generation.compare_exchange_strong (g, g+1)); \
	DEBUG_TRACE (DEBUG::Triggers, string_compose ("trigger %1 property& cas-set: %2 gen %3\n", index(), _ ## name.property_name(), ui_state.generation.load())); \
	send_property_change (Properties::name); /* EMIT SIGNAL */ \
	_box.session().set_dirty (); \
} \
type \
Trigger::name () const \
{ \
	return _ ## name; \
}

/* these params can take effect outside the scope of ::retrigger
 * BUT they still need to set the ui_state variables as well as the associated member variable
 * otherwise an incoming ui_state change will overwrite your changes
 * */
TRIGGER_DIRECT_SET_CONST_REF (name, std::string)
TRIGGER_DIRECT_SET (color, color_t)
TRIGGER_DIRECT_SET (gain, gain_t)
TRIGGER_DIRECT_SET (allow_patch_changes, bool)
/* patch_change[] is implemented manually but it needs to operate the same as above */

void
Trigger::set_ui (void* p)
{
	_ui = p;
}

void
Trigger::set_scene_switch (bool yn)
{
	_scene_switch = yn;
}

void
Trigger::bang (float velocity)
{
	if (!_region) {
		return;
	}
	_pending_velocity_gain = velocity;
	_bang.fetch_add (1);
	DEBUG_TRACE (DEBUG::Triggers, string_compose ("bang on %1\n", _index));
}

void
Trigger::unbang ()
{
	if (!_region) {
		return;
	}
	_unbang.fetch_add (1);
	DEBUG_TRACE (DEBUG::Triggers, string_compose ("un-bang on %1\n", _index));
}

XMLNode&
Trigger::get_state () const
{
	XMLNode* node = new XMLNode (X_("Trigger"));

	/* XXX possible locking problems here if trigger is active, because
	 * properties could be overwritten
	 */

	/* Artesa: what the user has set, also if the clip plays and only picks it up on the
	 * next pass */

#define SAVE_PROPERTY(name,type) PBD::Property<type> (Properties::name, name ()).get_value (*node)

	SAVE_PROPERTY (launch_style, LaunchStyle);
	SAVE_PROPERTY (follow_action0, FollowAction);
	SAVE_PROPERTY (follow_action1, FollowAction);
	SAVE_PROPERTY (follow_action_probability, int);
	SAVE_PROPERTY (follow_count, uint32_t);
	SAVE_PROPERTY (quantization, Temporal::BBT_Offset);
	SAVE_PROPERTY (follow_length, Temporal::BBT_Offset);
	SAVE_PROPERTY (capture_duration, Temporal::BBT_Offset);
	SAVE_PROPERTY (use_follow_length, bool);
	SAVE_PROPERTY (legato, bool);
	SAVE_PROPERTY (gain, gain_t);
	SAVE_PROPERTY (velocity_effect, float);
	SAVE_PROPERTY (stretchable, bool);
	SAVE_PROPERTY (cue_isolated, bool);
	SAVE_PROPERTY (allow_patch_changes, bool);
	PBD::Property<StretchMode> (Properties::stretch_mode, ui_state.stretch_mode).get_value (*node);
	SAVE_PROPERTY (name, std::string);
	SAVE_PROPERTY (color, color_t);

#undef SAVE_PROPERTY

	node->set_property (X_("index"), _index);

	node->set_property (X_("segment-tempo"), _segment_tempo);

	if (_region) {
		node->set_property (X_("region"), _region->id());
	}

	return *node;
}

int
Trigger::set_state (const XMLNode& node, int version)
{
	/* Set region first since set_region_in_worker_thread() will set some
	   values that may/will need to be overridden by XML
	*/

	PBD::ID rid;

	node.get_property (X_("region"), rid);

	std::shared_ptr<Region> r = RegionFactory::region_by_id (rid);

	if (r) {
		if (_box.session().loading ()) {
			/* Artesa: saved after duplicating a track, when both had the same region */
			if (_box.region_is_in_a_loaded_slot (r)) {
				try {
					std::shared_ptr<Region> copy = RegionFactory::create (r, true, r->data_type () == DataType::MIDI);
					if (copy) {
						copy->set_name (r->name ());
						r = copy;
					}
				} catch (...) {
				}
			}
		} else {
			/* a copy of a track: its clips are its own, too */
			r = _box.own_region (_index, r);
		}
		set_region (r, false);  //this results in a call to estimate_tempo()
	}

	double tempo;
	if (node.get_property (X_("segment-tempo"), tempo)) {
		/* this is the user-selected tempo which overrides estimated_tempo */
		set_segment_tempo(tempo);
	}

	node.get_property (X_("index"), _index);
	set_values (node);

	return 0;
}

bool
Trigger::internal_use_follow_length () const
{
	return _use_follow_length && (_follow_action0.val().type != FollowAction::None || !will_not_follow ());
}

void
Trigger::set_region (std::shared_ptr<Region> r, bool use_thread)
{
	/* Called from (G)UI thread */

	if (!r) {
		TriggerPtr cp (_box.currently_playing());
		if (!cp || cp.get() != this) {
			/* Artesa: also what was about to replace it */
			set_pending (nullptr);
			const bool held = TriggerBox::worker->hold_recording (*this, true);
			set_region_in_worker_thread (r);
			TriggerBox::worker->release_recording (held);
			_box.update_active_slots ();
		} else {
			/* clear operation, no need to talk to the worker thread */
			set_pending (Trigger::MagicClearPointerValue);
			request_stop ();
		}
	} else if (use_thread) {
		/* load data, do analysis in another thread */
		TriggerBox::worker->set_region (_box, index(), r);
	} else {
		/* despite the name, this runs in the current thread. The name
		   comes from the fact that this is normally called from a worker
		   thread. It executes in thread it was called in.
		*/
		set_region_in_worker_thread (r);
	}
}

void
Trigger::set_region_internal (std::shared_ptr<Region> r)
{
	region_connection.disconnect ();

	/* No whole file regions in the triggerbox, just like we do not allow
	 * them in playlists either.
	 */

	if (r && r->whole_file ()) {
		_region = RegionFactory::create (r, r->derive_properties ());
	} else {
		_region = r;
	}

	if (!_region) {
		set_name ("");
	}

	if (_region) {
		{
			std::lock_guard<std::recursive_mutex> lm (signal_lock);
			listening.insert (this);
		}
		_region->PropertyChanged.connect_same_thread (region_connection, [this] (PropertyChange const & pc) { if_listening (this, [&] () { region_property_change (pc); }); });
	}
}

void
Trigger::region_property_change (PropertyChange const & what_changed)
{
	if (!_region) {
		return;
	}

	/* Artesa: load_data() takes the level, the fades and the envelope, too */
	PropertyChange interesting;
	interesting.add (Properties::start);
	interesting.add (Properties::length);
	interesting.add (Properties::scale_amplitude);
	interesting.add (Properties::envelope_active);
	interesting.add (Properties::fade_in_active);
	interesting.add (Properties::fade_out_active);
	interesting.add (Properties::fade_in);
	interesting.add (Properties::fade_out);
	interesting.add (Properties::envelope);

	if (what_changed.contains (interesting)) {
		bounds_changed (_region->start(), _region->start() + _region->length(), _region->length());
	}
}

void
Trigger::bounds_changed (Temporal::timepos_t const & start, Temporal::timepos_t const & end, Temporal::timecnt_t const & len)
{
	PendingSwap* pending = pending_factory();
	assert (pending);

	pending->play_start = start;
	pending->play_end = end;
	pending->loop_start = pending->play_start;
	pending->loop_end = pending->play_end;
	pending->length = len;

	load_pending_data (*pending);

	/* And set it. RT thread will find this and do what needs to be done */

	DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1/%2 pushed pending swap @ %3 for bounds change\n", _box.order(), index(), pending));
	push_pending_swap (pending);
}

void
Trigger::push_pending_swap (PendingSwap* p)
{
	/* one trim changes several properties, and each of them gets here. If the process thread
	 * did not need the last one yet, it never will */
	delete pending_swap.exchange (p);
}

Trigger::~Trigger ()
{
	push_pending_swap (nullptr);
	set_pending (nullptr);
}

timepos_t
Trigger::current_pos() const
{
	return timepos_t (process_index);
}

double
Trigger::position_as_fraction () const
{
	if (!active()) {
		return 0.0;
	}

	return process_index / (double) final_process_index;
}

double
Trigger::clip_fraction () const
{
	const samplecnt_t len = _natural_length;

	if (!active() || len <= 0) {
		return 0.0;
	}

	return std::min (1.0, process_index / (double) len);
}

void
Trigger::retrigger ()
{
	process_index = 0;
	_playout = false;
}

void
Trigger::request_stop ()
{
	_requests.stop = true;
	DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1 asked to stop\n", name()));
}

void
Trigger::startup (BufferSet& bufs, pframes_t dest_offset, Temporal::BBT_Offset const & start_quantization)
{
	/* This is just a non-virtual wrapper with a default parameter that calls _startup() */
	_startup (bufs, dest_offset, start_quantization);
}

void
Trigger::startup_from_ffwd (BufferSet& bufs, uint32_t loop_cnt)
{
	_startup (bufs, 0, _quantization);
	_loop_cnt = loop_cnt;
	launched_by_scene ();
	/* if we just fast-forwarded, any pending stop request is irrelevant */
	_requests.stop = false;
}

void
Trigger::_startup (BufferSet& bufs, pframes_t dest_offset, Temporal::BBT_Offset const & start_quantization)
{
	_state = WaitingToStart;
	_playout = false;
	_loop_cnt = 0;
	_velocity_gain = _pending_velocity_gain;
	_explicitly_stopped = false;
	_stop_pending = false;
	_switching = false;
	_scene_switch = false;
	_retrigger_pending = false;
	_late_start = false;

	if (start_quantization == Temporal::BBT_Offset()) {
		/* negative quantization means "do not quantize */
		_start_quantization = Temporal::BBT_Offset (-1, 0, 0);
	} else {
		_start_quantization = _quantization;
	}

	retrigger ();

	DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1 starts up\n", name()));
	send_property_change (ARDOUR::Properties::running);
}

void
Trigger::shutdown_from_fwd ()
{
	if (_state == Stopped) {
		DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1/%2 [%3] already stopped\n", _box.order(), index(), name()));
		return;
	}
	_state = Stopped;
	_playout = false;
	_loop_cnt = 0;
	_cue_launched = false;
	_stop_pending = false;
	_switching = false;
	_retrigger_pending = false;
	_pending_velocity_gain = _velocity_gain = 1.0;
	_scene_switch = false;
	DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1/%2 [%3] shuts down\n", _box.order(), index(), name()));
	send_property_change (ARDOUR::Properties::running);
}

void
Trigger::shutdown (BufferSet& /*bufs*/, pframes_t /*dest_offset*/)
{
	shutdown_from_fwd ();
}

void
Trigger::jump_start()
{
	_state = Running;
	send_property_change (ARDOUR::Properties::running);
}

bool
Trigger::take_late_start (Temporal::Beats& origin)
{
	if (!_late_start) {
		return false;
	}
	_late_start = false;
	origin = _late_origin;
	return true;
}

bool
Trigger::place_at (Temporal::Beats const & origin, samplepos_t now)
{
	Temporal::TempoMap::SharedPtr tmap (Temporal::TempoMap::use());
	const Temporal::Beats now_beats = tmap->quarters_at_sample (now);
	Temporal::Beats from (origin);
	Temporal::Beats elen;

	while (true) {

		if (from < Temporal::Beats ()) {

			/* The transport loop starts near zero, and this began to play before that. There
			 * is no tempo map there: see how long it would be from zero on, and move it. */

			transition_beats   = Temporal::Beats ();
			transition_samples = 0;
			compute_end (tmap, tmap->bbt_at (Temporal::Beats ()), 0, elen);

			const Temporal::Beats len = last_end ();

			if (len <= Temporal::Beats ()) {
				return false;
			}
			if (from + len <= now_beats) {
				from += len;
				continue;
			}
			loop_wrapped (tmap->sample_at (-from), -from);
			break;
		}

		transition_beats   = from;
		transition_samples = std::min (now, tmap->sample_at (from));
		compute_end (tmap, tmap->bbt_at (from), transition_samples, elen);

		if (last_end () > now_beats) {
			break;
		}
		if (last_end () <= from) {
			return false;
		}
		from = last_end ();
	}

	process_index = now - transition_samples;
	_playout = false;
	skip_to (now, now_beats);
	return true;
}

void
Trigger::tempo_map_changed (BufferSet& bufs, samplepos_t now)
{
	/* the tempo before this point is another one: we are at another beat now. Be where we
	 * would be if it had always been so, in time with the bars and with the other tracks */

	if (!active () || !pass_in_beats ()) {
		return;
	}

	const Temporal::Beats now_beats = Temporal::TempoMap::use()->quarters_at_sample (now);
	const Temporal::Beats len       = last_end () - transition_beats;
	Temporal::Beats       origin (transition_beats);

	if (len <= Temporal::Beats ()) {
		return;
	}
	while (origin > now_beats) {
		origin -= len;
	}

	cut_notes (bufs, 0);
	place_at (origin, now);
}

void
Trigger::loop_wrapped (samplecnt_t samples, Temporal::Beats const & beats)
{
	transition_samples -= samples;
	transition_beats   -= beats;
	_transition_bbt     = Temporal::TempoMap::use()->bbt_at (std::max (transition_beats, Temporal::Beats ()));
}

void
AudioTrigger::loop_wrapped (samplecnt_t samples, Temporal::Beats const & beats)
{
	/* the rest is up to ::follow_tempo() */
	Trigger::loop_wrapped (samples, beats);
	expected_end_sample -= samples;
}

void
Trigger::start_from (BufferSet& bufs, pframes_t dest_offset, Temporal::Beats const & origin, samplepos_t now)
{
	startup (bufs, dest_offset, Temporal::BBT_Offset ());

	if (place_at (origin, now)) {
		_state = Running;
		send_property_change (ARDOUR::Properties::running);
	}
}

bool
Trigger::goes_round () const
{
	return held () ||
		(_follow_action0.val().type == FollowAction::Again && _follow_action_probability == 0) ||
		((_follow_action0.val().type != FollowAction::None || !will_not_follow ()) && _loop_cnt < _follow_count);
}

void
Trigger::jump_stop (BufferSet& bufs, pframes_t dest_offset)
{
	/* this is used when we start a new trigger in legato mode. We do not
	   wait for quantization.
	*/
	shutdown (bufs, dest_offset);
	DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1 jump_stop() requested state %2\n", index(), enum_2_string (_state)));
	send_property_change (ARDOUR::Properties::running);
}

void
Trigger::begin_stop (bool explicit_stop)
{
	if (_state == Stopped) {
		return;  /* nothing to do */
	}

	_switching = false;
	_retrigger_pending = false;

	if (_state == WaitingToStart) {
		/* Artesa: nothing of it has sounded yet. In WaitingToStop it would
		 * play from now to the next bar */
		if (starts_at_once ()) {
			/* a loop, between two passes: stop on the bar, as usual */
			_stop_pending = true;
			_explicitly_stopped = true; /* see TriggerBox::run_cycle() */
		} else {
			shutdown_from_fwd ();
		}
		return;
	}

	/* this is used when we start a tell a currently playing trigger to
	   stop, but wait for quantization first.
	*/
	_state = WaitingToStop;
	_explicitly_stopped = explicit_stop;
	DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1 begin_stop() explicit %2 requested state %3\n", index(), _explicitly_stopped, enum_2_string (_state)));
	send_property_change (ARDOUR::Properties::running);
}

void
Trigger::cancel_switch ()
{
	if (_state != WaitingToSwitch && !(_state == WaitingToStop && !_explicitly_stopped)) {
		return;
	}
	_state              = Running;
	_switching          = false;
	_explicitly_stopped = false;
	_scene_switch       = false;
	send_property_change (ARDOUR::Properties::running);
}

void
Trigger::stop_quantized ()
{
	begin_stop(true);
}

void
Trigger::begin_switch (TriggerPtr nxt)
{
	/* this is used when we start a tell a currently playing trigger to
	   stop, but wait for quantization first.
	*/
	_state = WaitingToSwitch;
	_switching = true;
	_explicitly_stopped = true;
	_nxt_quantization = nxt->_quantization;
	DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1 begin_switch() requested state %2\n", index(), enum_2_string (_state)));
	send_property_change (ARDOUR::Properties::running);
}

void
Trigger::process_state_requests (BufferSet& bufs, pframes_t dest_offset)
{
	bool stop = _requests.stop.exchange (false);

	if (stop) {

		/* This is for an immediate stop, not a quantized one */

		if (_state != Stopped) {
			shutdown (bufs, dest_offset);
			DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1 immediate stop implemented\n", name()));
		}

		/* Don't process bang/unbang requests since we're stopping */

		_bang = 0;
		_unbang = 0;

		return;
	}

	/* now check bangs/unbangs */

	int x;

	while ((x = _bang.load ())) {

		_bang.fetch_sub (1);

		DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1 handling bang with state = %2\n", index(), enum_2_string (_state)));

		if (launch_style() == Toggle && _box.active_scene() < 0) {
			/* Artesa: pressed again before it starts: not any more */
			if (_state == WaitingToStart && !starts_at_once ()) {
				shutdown (bufs, dest_offset);
				continue;
			}
			if (_state == Stopped && _box.cancel_next (index())) {
				continue;
			}
		}

		switch (_state) {
		case Running:
			switch (launch_style()) {
			case OneShot:
				/* do nothing, just let it keep playing */
				break;
			case ReTrigger:
				DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1 oneshot %2 => %3\n", index(), enum_2_string (Running), enum_2_string (WaitingForRetrigger)));
				_state = WaitingForRetrigger;
				_retrigger_pending = true;
				send_property_change (ARDOUR::Properties::running);
				break;
			case Toggle:
				stop_quantized ();
				break;
			case Gate:
			case Repeat:
				if (_box.active_scene() >= 0) {
#ifndef NDEBUG
					std::cerr << "should not happen, cue launching but launch_style() said " << enum_2_string (launch_style()) << std::endl;
#endif
				} else {
					DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1 %2 gate/repeat => %3\n", index(), enum_2_string (Running), enum_2_string (WaitingToStop)));
					stop_quantized ();
				}
			}
			break;

		case Stopped:
			DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1 %2 stopped => %3\n", index(), enum_2_string (Stopped), enum_2_string (WaitingToStart)));
			_box.queue_explict (index());
			_cue_launched = (_box.active_scene() >= 0);
			_unattended   = _cue_launched;
			break;

		case WaitingToStart:
			if (starts_at_once ()) {
				/* Artesa: it plays, and is between two passes right now: as in Running */
				if (launch_style() == ReTrigger) {
					_loop_cnt = 0;
				} else if (launch_style() == Toggle || (launch_style() != OneShot && _box.active_scene() < 0)) {
					stop_quantized ();
				}
			}
			break;
		case WaitingToStop:
		case WaitingToSwitch:
		case WaitingForRetrigger:
		case Stopping:
			break;
		}
	}

	while ((x = _unbang.load ())) {

		_unbang.fetch_sub (1);

		DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1 unbanged\n", index()));

		switch (_state) {
		case Running:
		case WaitingToStart:
			switch (launch_style()) {
			case OneShot:
			case ReTrigger:
			case Toggle:
				/* unbang does nothing, just let it keep playing */
				break;
			case Gate:
				request_stop ();  /* stop now */
				break;
			case Repeat:
				stop_quantized ();
				break;
			}
			break;

		case Stopped:
		case Stopping: /* theoretically not possible */
		case WaitingToStop:
		case WaitingToSwitch:
		case WaitingForRetrigger:
			/* do nothing */
			break;
		}
	}
}

Temporal::BBT_Argument
Trigger::compute_start (Temporal::TempoMap::SharedPtr const & tmap, samplepos_t start, samplepos_t end, Temporal::BBT_Offset const & q, samplepos_t& start_samples, bool& will_start)
{
	Temporal::Beats start_beats (tmap->quarters_at (timepos_t (start)));
	Temporal::Beats end_beats (tmap->quarters_at (timepos_t (end)));

	Temporal::BBT_Argument t_bbt;
	Temporal::Beats t_beats;

	if (!compute_quantized_transition (start, start_beats, end_beats, t_bbt, t_beats, start_samples, tmap, q)) {
		will_start = false;
		return Temporal::BBT_Argument ();
	}

	will_start = true;
	return t_bbt;
}

bool
Trigger::compute_quantized_transition (samplepos_t start_sample, Temporal::Beats const & start_beats, Temporal::Beats const & end_beats,
                                       Temporal::BBT_Argument& t_bbt, Temporal::Beats& t_beats, samplepos_t& t_samples,
                                       Temporal::TempoMap::SharedPtr const & tmap, Temporal::BBT_Offset const & q, Temporal::Beats const & offset)
{
	/* XXX need to use global grid here is quantization == zero */

	/* Given the value of @p start, determine, based on the
	 * quantization, the next time for a transition.
	 */

	Temporal::BBT_Argument possible_bbt;
	Temporal::Beats possible_beats;
	samplepos_t possible_samples;

	if (q < Temporal::BBT_Offset (0, 0, 0)) {

		/* negative quantization == do not quantize */

		possible_samples = start_sample;
		possible_beats = start_beats;
		possible_bbt = tmap->bbt_at (possible_beats);

	} else {

		/* Artesa: the grid is the one of the meter in effect here, not multiples
		 * of a bar counted from the start of the session: those are not where
		 * the bars are after a meter change
		 */

		Temporal::MeterPoint const & meter (tmap->meter_at (start_beats));

		if (q.bars > 0 && q.beats == 0 && q.ticks == 0) {

			const Temporal::BBT_Argument bbt (tmap->bbt_at (start_beats));
			int32_t bar = ((bbt.bars - 1) / q.bars) * q.bars + 1; /* the last one that was on the grid */

			if (bbt.bars < 1 || !(Temporal::BBT_Time (bar, 1, 0) == bbt)) {

				const int32_t next = (bbt.bars < 1) ? 1 : bar + q.bars;

				if (offset != Temporal::Beats() && bbt.bars >= 1) {
					/* count-in: the nearest one, to not wait for longer than needed */
					const Temporal::Beats before = tmap->quarters_at (Temporal::BBT_Argument (bbt.reference (), bar, 1, 0));
					const Temporal::Beats after  = tmap->quarters_at (Temporal::BBT_Argument (bbt.reference (), next, 1, 0));
					if (after - start_beats <= start_beats - before) {
						bar = next;
					}
				} else {
					bar = next;
				}
			}
			possible_beats = tmap->quarters_at (Temporal::BBT_Argument (bbt.reference (), bar, 1, 0)) + offset;

		} else {

			const Temporal::Beats qb     = q.bars ? meter.to_quarters (q) : Temporal::Beats (q.beats, q.ticks);
			const Temporal::Beats origin = meter.beats ();
			const int64_t         step   = qb.to_ticks ();
			const int64_t         from   = (start_beats - origin).to_ticks ();
			const int64_t         n      = from > 0 ? (from + step - 1) / step : 0;

			possible_beats = origin + Temporal::Beats::ticks (n * step);

			if (Temporal::MeterPoint const * nm = tmap->next_meter (meter)) {
				/* a new meter starts a bar: that is on the grid, whatever it is */
				possible_beats = std::min (possible_beats, nm->beats ());
			}
			possible_beats += offset;
		}

		possible_bbt = tmap->bbt_at (possible_beats);
		possible_samples = tmap->sample_at (possible_beats);
	}

	DEBUG_TRACE (DEBUG::Triggers, string_compose ("%6/%1 quantized with %5 and offset %9 transition at %2, sb %3 eb %4 (would be %7 aka %8)\n", index(), possible_samples, start_beats, end_beats, q, _box.order(), possible_bbt, possible_beats, offset));

	/* See if this time falls within the range of time given to us */

	if (possible_beats < start_beats || possible_beats > end_beats) {
		/* transition time not reached */
		return false;
	}

	t_bbt = possible_bbt;
	t_beats = possible_beats;
	t_samples = possible_samples;

	return true;
}

bool
Trigger::compute_next_transition (samplepos_t start_sample, Temporal::Beats const & start, Temporal::Beats const & end, pframes_t nframes,
                                  Temporal::BBT_Argument& t_bbt, Temporal::Beats& t_beats, samplepos_t& t_samples,
                                  Temporal::TempoMap::SharedPtr const & tmap)
{
	using namespace Temporal;

	/* In these states, we are not waiting for a transition */

	if (_state == Stopped || _state == Running || _state == Stopping) {
		/* no transition */
		return false;
	}

	BBT_Offset q (_start_quantization);

	/* Clips don't stop on their own quantize; in Live they stop on the Global Quantize setting; we will choose 1 bar (Live's default) for now */
#pragma GCC warning "when Global Quantize is implemented, use that instead of '1 bar' here"
	if (_state == WaitingToStop) {

		q = BBT_Offset(1,0,0);

	} else if (_state == WaitingToSwitch) {

		q = _nxt_quantization;

	} else if (_state == WaitingForRetrigger) {

		/* Artesa: _start_quantization is "at once" in all passes but the first */
		q = _quantization;
	}

	if (!compute_quantized_transition (start_sample, start, end, t_bbt, t_beats, t_samples, tmap, q)) {
		/* no transition */
		return false;
	}

	/* Artesa: beats and samples round differently, and this can fall a few samples
	 * outside of the buffer. Counting frames from there would wrap around, and write
	 * outside of it, too */
	t_samples = std::max<samplepos_t> (start_sample, std::min<samplepos_t> (t_samples, start_sample + nframes));

	return true;
}

void
Trigger::maybe_compute_next_transition (samplepos_t start_sample, Temporal::Beats const & start, Temporal::Beats const & end, pframes_t& nframes, pframes_t&  quantize_offset)
{
	using namespace Temporal;

	/* This should never be called by a stopped trigger */

	assert (_state != Stopped);

	/* In these states, we are not waiting for a transition */

	if ((_state == Running) || (_state == Stopping)) {
		/* will cover everything */
		return;
	}

	Temporal::BBT_Argument transition_bbt;
	TempoMap::SharedPtr tmap (TempoMap::use());

	Temporal::Beats t_beats;
	samplepos_t     t_samples;

	if (!compute_next_transition (start_sample, start, end, nframes, transition_bbt, t_beats, t_samples, tmap)) {
		return;
	}

	Temporal::Beats elen_ignored;

	/* transition time has arrived! let's figure out what're doing:
	 * stopping, starting, retriggering
	 */

	DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1 in range, should start/stop at %2 aka %3\n", index(), t_samples, t_beats));

	switch (_state) {

	case WaitingForRetrigger:
		/* Artesa: play on until there, and then ::when_stopped_during_run() starts again */
	case WaitingToStop:
	case WaitingToSwitch:
		stop_beats   = t_beats;
		stop_samples = t_samples;
		_state = Stopping;
		send_property_change (ARDOUR::Properties::running);

		/* trigger will reach it's end somewhere within this
		 * process cycle, so compute the number of samples it
		 * should generate.
		 */

		nframes = stop_samples - start_sample;

		DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1/%2 will stop somewhere in the middle of run(), specifically at %3 (%4) vs expected end at %5\n", index(), name(), stop_beats, stop_samples, expected_end_sample));

		/* offset within the buffer(s) for output remains
		   unchanged, since we will write from the first
		   location corresponding to start
		*/
		break;

	case WaitingToStart:
		transition_beats   = t_beats;
		transition_samples = t_samples;
		fresh_start        = true;

		if (starts_at_once ()) {
			/* Artesa: a loop goes round. Beats have a resolution of some
			 * samples: go on from where the last pass ended, or the
			 * rounding adds up */
			const Temporal::Beats e (last_end ());
			if (e != Temporal::Beats () && abs ((e - transition_beats).to_ticks ()) <= 2) {
				transition_beats = e;
				fresh_start      = false;
				transition_bbt   = tmap->bbt_at (e);
			}
		}
		retrigger ();
		_state = Running;
		if (_stop_pending) {
			_stop_pending       = false;
			_state              = WaitingToStop;
			_explicitly_stopped = true;
		} else if (_switching) {
			_state = WaitingToSwitch;
			_explicitly_stopped = true;
		} else if (_retrigger_pending) {
			_state = WaitingForRetrigger;
		}
		(void) compute_end (tmap, transition_bbt, transition_samples, elen_ignored);
		send_property_change (ARDOUR::Properties::running);

		/* trigger will start somewhere within this process
		 * cycle. Compute the sample offset where any audio
		 * should end up, and the number of samples it should generate.
		 */

		quantize_offset = std::max (samplepos_t (0), transition_samples - start_sample);
		nframes -= quantize_offset;

		break;

	default:
		fatal << string_compose (_("programming error: %1"), "impossible trigger state in ::maybe_compute_next_transition()") << endmsg;
		abort();
	}

	return;
}

void
Trigger::when_stopped_during_run (BufferSet& bufs, pframes_t dest_offset)
{
	switch (_state) {
	case Stopped:
	case Stopping:
	case WaitingToSwitch:
		break;
	default:
		return;
	}

	DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1 stopped during run, state %2 explicit %3 ls %4 lc %5 fc %6 ss %7\n",
	                                              index(),
	                                              enum_2_string (_state),
	                                              _explicitly_stopped,
	                                              enum_2_string (launch_style()),
	                                              _loop_cnt,
	                                              _follow_count,
	                                              _scene_switch));

	if (_retrigger_pending && !_scene_switch) {

		/* Artesa: its time has come, or else it finished before that */

		cut_notes (bufs, dest_offset);
		const bool now = _state == Stopping || abs ((last_end () - stop_beats).to_ticks ()) <= 2;

		if (!now && goes_round ()) {
			/* go on until then, as when another one waits */
			Temporal::TempoMap::SharedPtr tmap (Temporal::TempoMap::use());
			const Temporal::Beats end (last_end ());
			Temporal::BBT_Argument t_bbt;
			Temporal::Beats t_beats;
			samplepos_t t_samples;

			if (compute_quantized_transition (tmap->sample_at (end), end, std::numeric_limits<Temporal::Beats>::max(),
			                                  t_bbt, t_beats, t_samples, tmap, _quantization) && (t_beats - end).to_ticks () > 2) {
				_start_quantization = Temporal::BBT_Offset (-1, 0, 0);
				_state = WaitingToStart;
				retrigger ();
				return;
			}
		}

		_start_quantization = now ? Temporal::BBT_Offset (-1, 0, 0) : _quantization;
		_retrigger_pending = false;
		_loop_cnt = 0;
		_state = WaitingToStart;
		retrigger ();
		return;
	}

	if ((_state == Stopped) && _switching && goes_round ()) {

		/* Artesa: another clip waits, but its time has not come yet. It can
		 * have to wait for bars; go on until then, and not in silence */

		Temporal::TempoMap::SharedPtr tmap (Temporal::TempoMap::use());
		const Temporal::Beats now (last_end ());
		Temporal::BBT_Argument t_bbt;
		Temporal::Beats t_beats;
		samplepos_t t_samples;

		if (compute_quantized_transition (tmap->sample_at (now), now, std::numeric_limits<Temporal::Beats>::max(),
		                                  t_bbt, t_beats, t_samples, tmap, _nxt_quantization) && (t_beats - now).to_ticks () > 2) {
			cut_notes (bufs, dest_offset);
			_explicitly_stopped = false; /* that is for a stop. Once it has begun, it is set again */
			_start_quantization = Temporal::BBT_Offset (-1, 0, 0);
			_state = WaitingToStart;
			retrigger ();
			return;
		}
	}

	if ((_state == Stopped) && _scene_switch) {

		DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1 stopped by scene switch\n", index()));
		shutdown (bufs, dest_offset);

	} else if ((_state == Stopped) && !_explicitly_stopped && held () && replacement_ready ()) {

		/* Artesa: another file was loaded here: TriggerBox::handle_stopped_trigger() goes on with that */
		shutdown (bufs, dest_offset);

	} else if ((_state == Stopped) && !_explicitly_stopped && held ()) {

		/* Artesa: go round at once, through the usual start, which computes
		 * where this pass ends */
		cut_notes (bufs, dest_offset);
		_start_quantization = Temporal::BBT_Offset (-1, 0, 0);
		_state = WaitingToStart;
		retrigger ();
		DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1 was stopped, repeat/gate ret\n", index()));

	} else if ((_state == Stopped) && _explicitly_stopped && held ()) {

		/* released, and this pass is over */
		shutdown (bufs, dest_offset);

	} else {

		if (_state == Stopped && _explicitly_stopped) {

			/* Artesa: asked to stop, and this pass was over before the
			 * time for that came. Do not begin another one */
			shutdown (bufs, dest_offset);

		} else if (!held () && (_loop_cnt >= _follow_count)) {

			/* have played the specified number of times, we're done */

			DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1 loop cnt %2 satisfied, now stopped with ls %3\n", index(), _follow_count, enum_2_string (launch_style())));
			shutdown (bufs, dest_offset);

		} else if (_state == Stopping) {

			/* did not reach the end of the data. Presumably
			 * another trigger was explicitly queued, and we
			 * stopped
			 */

			DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1 not at end, but ow stopped\n", index()));
			shutdown (bufs, dest_offset);

		} else {

			/* reached the end, but we haven't done that enough
			 * times yet for a follow action/stop to take
			 * effect. Time to get played again.
			 */

			DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1 was stopping, now waiting to retrigger, loop cnt %2 fc %3\n", index(), _loop_cnt, _follow_count));
			/* we will "restart" at the beginning of the
			   next iteration of the trigger. Artesa: at once, as
			   with "Again"; if not, clips that do not last a
			   multiple of their quantization have gaps
			*/
			cut_notes (bufs, dest_offset);
			_start_quantization = Temporal::BBT_Offset (-1, 0, 0);
			_state = WaitingToStart;
			retrigger ();
		}

		send_property_change (ARDOUR::Properties::running);
	}
}

bool
Trigger::repeat_extent (Temporal::TempoMap::SharedPtr const & tmap, Temporal::BBT_Argument const & from, Temporal::Beats& extent) const
{
	const Temporal::BBT_Offset q (_quantization);

	if (launch_style() != Repeat || q < Temporal::BBT_Offset (0, 0, 0) || q == Temporal::BBT_Offset ()) {
		return false;
	}
	extent = q.bars ? tmap->bbtwalk_to_quarters (from, q) : Temporal::Beats (q.beats, q.ticks);
	return true;
}

template<typename TriggerType>
void
Trigger::start_and_roll_to (samplepos_t start_pos, samplepos_t end_position, TriggerType& trigger,
                            pframes_t (TriggerType::*run_method) (BufferSet& bufs, samplepos_t start_sample, samplepos_t end_sample,
                                                                  Temporal::Beats const & start_beats, Temporal::Beats const & end_beats,
                                                                  pframes_t nframes, pframes_t dest_offset, double bpm, pframes_t&), uint32_t cnt)
{
	const pframes_t block_size = AudioEngine::instance()->samples_per_cycle ();
	BufferSet bufs;

	/* no need to allocate any space for BufferSet because we call
	   audio_run<false>() which is guaranteed to never use the buffers.

	   AudioTrigger::_startup() also does not use BufferSet (MIDITrigger
	   does, and we use virtual functions so the argument list is the same
	   for both, even though only the MIDI case needs the BufferSet).
	*/

	startup_from_ffwd (bufs, 0);
	/* Artesa: start_pos is where it starts, on its grid or not */
	_start_quantization = Temporal::BBT_Offset (-1, 0, 0);
	_loop_cnt = cnt;
	_cue_launched = true;

	samplepos_t pos = start_pos;
	Temporal::TempoMap::SharedPtr tmap (Temporal::TempoMap::use());
	pframes_t quantize_offset = 0;

	while (pos < end_position) {
		pframes_t nframes = std::min (block_size, (pframes_t) (end_position - pos));
		Temporal::Beats start_beats = tmap->quarters_at (timepos_t (pos));
		Temporal::Beats end_beats = tmap->quarters_at (timepos_t (pos+nframes));
		const double bpm = tmap->quarters_per_minute_at (timepos_t (start_beats + Temporal::Beats::ticks (1)));

		pframes_t n = (trigger.*run_method) (bufs, pos, pos+nframes, start_beats, end_beats, nframes, 0, bpm, quantize_offset);

		/* We could have reached the end. Check and restart, because
		 * TriggerBox::fast_forward() already determined that we are
		 * the active trigger at @p end_position
		 */

		if (_state == Stopped) {
			retrigger ();
			_state = WaitingToStart;
			_cue_launched = true;
		}

		pos += n;
		pos += quantize_offset;
	}
}

/*--------------------*/

void
AudioTrigger::AudioData::drop ()
{
	for (auto& d : *this) {
		delete [] d;
	}

	clear ();
}

AudioTrigger::AudioData&
AudioTrigger::AudioData::operator= (AudioTrigger::AudioData& other)
{
	/* This is really implementing move semantics between two AudioData objects */

	drop ();

	reserve (other.size());
	for (auto & sample_ptr : other) {
		push_back (sample_ptr);
	}
	_length = other._length;
	capacity = other.capacity;
	read_offset = 0;

	other.clear (); /* Not drop, because we've stolen the data buffers */
	other._length = 0;
	other.capacity = 0;
	other.read_offset = 0;

	return *this;
}

AudioTrigger::AudioData::~AudioData ()
{
	for (auto & s : *this) {
		delete [] s;
	}
}

void
AudioTrigger::AudioData::exchange (AudioTrigger::AudioData& other)
{
	/* Artesa: frees nothing, for the process thread */
	swap (other);
	std::swap (_length, other._length);
	std::swap (capacity, other.capacity);
	read_offset = other.read_offset = 0;
}

void
AudioTrigger::AudioData::alloc (samplecnt_t cnt, uint32_t nchans)
{
	drop ();
	reserve (nchans);
	for (uint32_t n = 0; n < nchans; ++n) {
		push_back (new Sample[cnt]);
	}
	_length = 0;
	capacity = cnt;
	read_offset = 0;
}

samplecnt_t
AudioTrigger::AudioData::append (Sample const * src, samplecnt_t cnt, uint32_t chan)
{
	if (chan >= size()) {
		return -1;
	}
	if (_length >= capacity) {
		return -1;
	}
	samplecnt_t to_copy = std::min (cnt, (capacity - _length));
	if (src) {
		memcpy (at (chan) + _length, src, to_copy * sizeof (Sample));
	} else {
		memset (at (chan) + _length, 0, to_copy * sizeof (Sample));
	}
	return to_copy;
}

AudioTrigger::AudioTrigger (uint32_t n, TriggerBox& b)
	: Trigger (n, b)
	, _next_sample (-1)
	, _end_exact (true)
	, _stretched (0)
	, _fed_from (0)
	, _carry (false)
	, _pass_stretch (false)
	, _pass_by_beats (true)
	, _declick (0)
	, _stretcher (nullptr)
	, read_index (0)
	, last_readable_sample (0)
	, retrieved (0)
	, got_stretcher_padding (false)
	, to_pad (0)
	, to_drop (0)
{
}

AudioTrigger::~AudioTrigger ()
{
	stop_listening (this);
	data.drop ();
	delete _stretcher;
}

void
AudioTrigger::set_stretch_mode (Trigger::StretchMode sm)
{
	if (ui_state.stretch_mode == sm) {
		return;
	}

	/* Artesa: ::update_properties() takes it from here, and sets up the stretcher */
	unsigned int g = ui_state.generation.load();
	do { ui_state.stretch_mode = sm; } while (!ui_state.generation.compare_exchange_strong (g, g+1));

	send_property_change (Properties::stretch_mode);
	_box.session().set_dirty();
}

void
AudioTrigger::set_segment_tempo (double t)
{
	if (!_region) {
		_segment_tempo = 0;
		return;
	}

	if (t<=0.) {
		/*special case: we're told the file has no defined tempo.
		 * this can happen from crazy user input (0 beat length or somesuch), or if estimate_tempo() fails entirely
		 * in either case, we need to make a sensible _beatcnt, and that means we need a tempo */
		const double seconds = (double) data_length()  / _box.session().sample_rate();
		double beats = ceil(4. * 120. * (seconds/60.0));  //how many (rounded up) 16th-notes would this be at 120bpm?
		beats /= 4.;  //convert to quarter notes
		t = beats / (seconds/60); /* our operating tempo. note that _estimated_tempo probably retains the 0bpm */
	}

	if (_segment_tempo != t) {

		/*beatcnt is a derived property from segment tempo and the file's length.
		 * Artesa: first, because what was just recorded may play while this is found out */
		const double seconds = (double) data_length()  / _box.session().sample_rate();
		set_beatcnt (t * (seconds/60.0));
		_segment_tempo = t;

		send_property_change (ARDOUR::Properties::tempo_meter);
		_box.session().set_dirty();
	}

	/* TODO:  once we have a Region Trimmer, this could get more complicated:
	 *  this segment might overlap another SD (Coverage==Internal|Start|End)
	 *  in which case we might be setting both SDs, or not.  TBD*/
	if (_region) {
		SegmentDescriptor segment = get_segment_descriptor();
		for (auto & src : _region->sources()) {
			src->set_segment_descriptor (segment);
		}
	}
}

void
AudioTrigger::set_beatcnt (double count)
{
	/* Artesa: it comes from divisions; 3.9999999 beats are 4 */
	if (fabs (count - round (count)) < 1e-4) {
		count = round (count);
	}
	_beatcnt = count;

	/* initialize follow_length to match the length of the clip, unless it is in use */
	if (!ui_state.use_follow_length) {
		const Temporal::Beats b (Temporal::Beats::from_double (count));
		_follow_length = Temporal::BBT_Offset (0, b.get_beats(), b.get_ticks());
		ui_state.follow_length = _follow_length;
	}
}

void
AudioTrigger::set_segment_beatcnt (double count)
{
	//given a beatcnt from the user, we use the data length to re-calc tempo internally
	// ... TODO:  provide a graphical trimmer to give the user control of data_length() by dragging the start and end of the sample.
	const double seconds = (double) data_length()  / _box.session().sample_rate();
	double tempo = count / (seconds/60.0);

	set_segment_tempo(tempo);
}

bool
AudioTrigger::stretching() const
{
	return (_segment_tempo != .0) && _stretchable;
}

SegmentDescriptor
AudioTrigger::get_segment_descriptor () const
{
	SegmentDescriptor sd;

	sd.set_extent (_region->start_sample(), _region->length_samples());
	sd.set_tempo (Temporal::Tempo (_segment_tempo, 4));

	return sd;
}

void
AudioTrigger::_startup (BufferSet& bufs, pframes_t dest_offset, Temporal::BBT_Offset const & start_quantization)
{
	Trigger::_startup (bufs, dest_offset, start_quantization);
}

void
AudioTrigger::jump_start ()
{
	Trigger::jump_start ();
	retrigger ();
}

void
AudioTrigger::skip_to (samplepos_t now, Temporal::Beats const & now_beats)
{
	reset_stretcher ();

	if (_pass_stretch && _beatcnt > 0.) {
		read_index = llrint (data_length() * (Temporal::DoubleableBeats (now_beats - transition_beats).to_double() / _beatcnt));
	} else {
		read_index = process_index;
	}

	if (transition_beats < Temporal::Beats ()) {
		/* see ::place_at(): the end was counted from zero */
		_end_beats = Temporal::TempoMap::use()->quarters_at_sample (now + final_process_index - process_index);
		_end_exact = false;
	}

	read_index = std::max<samplecnt_t> (0, std::min<samplecnt_t> (read_index, last_readable_sample));
	_fed_from  = read_index;
	retrieved  = process_index;
	_stretched = process_index;
	_declick   = process_index > 0 ? _box.session().sample_rate() / 500 : 0;
}

void
AudioTrigger::jump_stop (BufferSet& bufs, pframes_t dest_offset)
{
	Trigger::jump_stop (bufs, dest_offset);
	retrigger ();
}

XMLNode&
AudioTrigger::get_state () const
{
	XMLNode& node (Trigger::get_state());
	return node;
}

int
AudioTrigger::set_state (const XMLNode& node, int version)
{
	timepos_t t;

	if (Trigger::set_state (node, version)) {
		return -1;
	}

	/* we've changed our internal values; we need to update our queued UIState or they will be lost when UIState is applied */
	copy_to_ui_state ();

	return 0;
}

void
AudioTrigger::start_and_roll_to (samplepos_t start_pos, samplepos_t end_position, uint32_t cnt)
{
	Trigger::start_and_roll_to<AudioTrigger> (start_pos, end_position, *this, &AudioTrigger::audio_run<false>, cnt);
}

static const samplecnt_t rb_blocksize = 1024;

/* Artesa: samples that a pass can be off without stretching, by rounding */
static const samplecnt_t close_enough = 32;

bool
AudioTrigger::flows_round () const
{
	/* Does the end of this clip lead to its start, as in a sound that is held? Or does it begin
	 * with an attack, that has to be where the bar is, and can not be blurred? */

	const samplecnt_t n = _box.session().sample_rate() / 100;

	if (data_length () < 16 * rb_blocksize || data_length () < 2 * n) {
		return false;
	}

	float start = 0;
	float end   = 0;

	for (uint32_t chn = 0; chn < data.n_channels (); ++chn) {
		start = compute_peak (audio_data (chn), n, start);
		end   = compute_peak (audio_data (chn) + data_length () - n, n, end);
	}

	return end > .001f && start < 2.f * end;
}

bool
AudioTrigger::tempo_is_ours (double bpm) const
{
	return fabs (_segment_tempo / bpm - 1.) * data_length () <= 2 * close_enough;
}

timepos_t
AudioTrigger::compute_end (Temporal::TempoMap::SharedPtr const & tmap, Temporal::BBT_Time const & transition_bbt, samplepos_t transition_sample, Temporal::Beats & effective_length)
{
	/* Our task here is to set:

	   expected_end_sample: (TIMELINE!) the sample position where the data for the clip should run out (taking stretch into account)
           last_readable_sample: (DATA RELATIVE!) the sample in the data where we stop reading
           final_process_index: (DATA RELATIVE!) the sample where the trigger stops and the follow action if any takes effect

           Things that affect these values:

           data_length : how many samples there are in the data  (AudioTime / samples)
           _follow_length : the (user specified) time after the start of the trigger when the follow action should take effect
           _use_follow_length : whether to use the follow_length value, or the clip's natural length
           _beatcnt : the expected duration of the trigger, based on analysis of its tempo .. can be overridden by the user later
	*/

	const Temporal::BBT_Argument transition_bba (superclock_t (0), transition_bbt);

	/* this could still blow up if the data is less than 1 tick long, but
	   we should handle that elsewhere.
	*/
	const Temporal::Beats bc (Temporal::Beats::from_double (_beatcnt));

	/* This is tempo-sensitive - we actually compute the sample position bc
	   beats after the transition sample, using either the follow length
	   or _beatcnt
	*/

	Temporal::Beats piece;
	const bool repeating = repeat_extent (tmap, transition_bba, piece);
	const Temporal::BBT_Offset beat_length = internal_use_follow_length() ? _follow_length : Temporal::BBT_Offset (0, bc.get_beats(), bc.get_ticks());
	/* Artesa: a length in beats is counted in quarters, and not in whatever a beat
	 * is in the meter there */
	const Temporal::Beats transition_q = tmap->quarters_at (transition_bba);
	if (repeating) {
		_end_beats = transition_q + piece;
	} else if (!internal_use_follow_length()) {
		_end_beats = transition_q + bc;
	} else {
		_end_beats = tmap->quarters_at (tmap->bbt_walk (transition_bba, beat_length));
	}
	samplepos_t end_by_beats = tmap->sample_at (_end_beats);

	/* Artesa: without stretching, the clip plays all it has. Unless told so, it is not cut
	 * because of a tempo that it does not follow. And a follow length longer than
	 * the clip ends in silence, stretched or not */
	_pass_stretch  = stretching ();
	_pass_by_beats = _pass_stretch || repeating || internal_use_follow_length();
	_natural_length = _pass_stretch ? tmap->sample_at (transition_q + bc) - transition_sample : data_length();

	_next_sample = -1;
	_end_exact   = true;

	/* These are non-tempo-sensitive, and represent data-centric sample counts. */
	samplepos_t end_by_data_length = transition_sample + data_length();

	DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1 computing end with fl %2 bc %3 dl %4 EDL %5\n", index(),
	                                              _follow_length, bc.str(), data_length(), end_by_data_length));

	DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1 @ %2 / %3 / %4 ends: FL %5 BC %6 from %7 DL %8\n",
	                                              index(), transition_sample, transition_beats, transition_bbt,
	                                              _follow_length, end_by_beats,
	                                              internal_use_follow_length() ? _follow_length : Temporal::BBT_Offset (0, bc.get_beats(), bc.get_ticks()),
	                                              end_by_data_length));

	if (_pass_by_beats) {
		expected_end_sample = end_by_beats;
		DEBUG_TRACE (DEBUG::Triggers, string_compose ("stretching, end up at %1\n", expected_end_sample));
	} else {
		expected_end_sample = end_by_data_length;
		_end_beats = tmap->quarters_at_sample (expected_end_sample);
		DEBUG_TRACE (DEBUG::Triggers, string_compose ("no-stretch, end up at %1\n", expected_end_sample));
	}

	final_process_index = expected_end_sample - transition_sample;

	if (_pass_stretch && tempo_is_ours (tmap->quarters_per_minute_at (timepos_t (transition_q + Temporal::Beats::ticks (1)))) &&
	    std::abs (_natural_length - data_length ()) <= close_enough) {
		/* Artesa: a clip at its own tempo, such as one that was just recorded. Play it as it
		 * is: the stretcher would only blur it. If the tempo changes, ::audio_run() notices */
		_pass_stretch = false;
	}

	samplecnt_t usable_length = end_by_data_length - transition_samples;
	DEBUG_TRACE (DEBUG::Triggers, string_compose ("usable length from end-by-samples %1 - transition @ %2 = %3\n", end_by_data_length, transition_samples, usable_length));

	/* where we stop reading. A pass that has to end before (Repeat, follow
	 * length) is cut by final_process_index.
	 */
	last_readable_sample = usable_length;

	effective_length = tmap->quarters_at_sample (transition_sample + final_process_index) - tmap->quarters_at_sample (transition_sample);

	_transition_bbt = transition_bbt;

	DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1: final process index %2 expected end (timeline) sample %3 final read index %4\n", index(), final_process_index, expected_end_sample, last_readable_sample));

	return timepos_t (expected_end_sample);
}

void
AudioTrigger::set_length (timecnt_t const & newlen)
{
	/* XXX what */
}

int
AudioTrigger::set_region_in_worker_thread_from_capture (std::shared_ptr<Region> r)
{
	return set_region_in_worker_thread_internal (r, true);
}

int
AudioTrigger::set_region_in_worker_thread (std::shared_ptr<Region> r)
{
	return set_region_in_worker_thread_internal (r, false);
}

int
AudioTrigger::set_region_in_worker_thread_internal (std::shared_ptr<Region> r, bool from_capture)
{
	DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1/%2 setting region from worker thread, from capture? %3\n", _box.order(), index(), from_capture));

	if (!from_capture) {
		assert (!active());
	}

	std::shared_ptr<AudioRegion> ar = std::dynamic_pointer_cast<AudioRegion> (r);

	if (r && !ar) {
		return -1;
	}

	set_region_internal (r);

	if (!r) {
		data.reset ();
		/* Artesa: or what is recorded here next would last as long as the old one, at first */
		_segment_tempo = 0;
		_estimated_tempo = 0;
		_beatcnt = 0;
		send_property_change (TriggerBox::all_trigger_props ()); /* with the region come its settings */
		return 0;
	}

	if (!from_capture) {
		load_data (ar, data);
	}

	set_name (ar->name());

	estimate_tempo ();  /* NOTE: if this is an existing clip (D+D copy) then it will likely have a SD tempo, and that short-circuits minibpm for us */

	/* given an initial tempo guess, we need to set our operating tempo and beat_cnt value.
	 *  this may be reset momentarily with user-settings (UIState) from a d+d operation */
	_segment_tempo = 0; /* Artesa: the beats have to be computed with the data there is now */
	set_segment_tempo (_estimated_tempo);

	if (!from_capture) {
		setup_stretcher ();
	}

	/* Given what we know about the tempo and duration, set the defaults
	 * for the trigger properties.
	 */

	if (_estimated_tempo == 0.) {
		_stretchable = false;
		_quantization = Temporal::BBT_Offset (1, 0, 0);
		_follow_action0 = FollowAction (FollowAction::None);
	} else {

		if (!from_capture && probably_oneshot()) {
			/* short trigger, treat as a one shot */
			_stretchable = false;
			_follow_action0 = FollowAction (FollowAction::None);
			_quantization = Temporal::BBT_Offset (-1, 0, 0);
		} else {
			_stretchable = true;
			_quantization = Temporal::BBT_Offset (1, 0, 0);
			_follow_action0 = FollowAction (FollowAction::Again);
		}
	}

	_follow_action_probability = 0; /* 100% left */

	/* we've changed our internal values; we need to update our queued UIState or they will be lost when UIState is applied */
	copy_to_ui_state ();

	send_property_change (TriggerBox::all_trigger_props ()); /* with the region come its settings */

	if (from_capture) {
		box().RegionCaptured (this);
	}

	return 0;
}

void
AudioTrigger::estimate_tempo ()
{
	ARDOUR::estimate_audio_tempo_region (_region, audio_data (0), data_length(), _box.session().sample_rate(), _estimated_tempo, _meter, _beatcnt);
}

bool
AudioTrigger::probably_oneshot () const
{
	assert (_segment_tempo != 0.);

	if (data_length() < (_box.session().sample_rate()/2)) { //less than 1/2 second
		return true;
	}

	/* Artesa: if the name says how fast it is, it is that fast. A loop
	 * has whole beats; less than a bar of anything else is a hit.
	 */
	if (tempo_from_name (_region->source()->name()) > 0) {
		return _beatcnt < 0.99 || (_beatcnt < 4. && fabs (_beatcnt - round (_beatcnt)) > 0.01);
	}

	/* minibpm thinks this is really slow */
	if (_segment_tempo < 59.9) {
		return true;
	}

	/* minibpm thinks this is really fast. Artesa: there are loops like that (jungle,
	 * hardcore), but they are longer than a bar */
	if (_segment_tempo > 200. || (_segment_tempo > 140.1 && _beatcnt < 7.5)) {
		return true;
	}

	return false;
}

void
AudioTrigger::io_change ()
{
	if (_stretcher) {
		setup_stretcher ();
	}
}

/* This exists so that we can play with the value easily. Currently, 1024 seems as good as any */

void
AudioTrigger::reset_stretcher ()
{
	_carry = false;
	_stretcher->reset ();
	got_stretcher_padding = false;
	to_pad = 0;
	to_drop = 0;
}

RubberBand::RubberBandStretcher*
AudioTrigger::alloc_stretcher (Trigger::StretchMode mode) const
{
	using namespace RubberBand;
	using namespace Temporal;

	AudioTrack const * trk = static_cast<AudioTrack*> (_box.owner());
	assert (trk);

	const uint32_t nchans = trk->input()->n_ports().n_audio();

	//map our internal enum to a rubberband option
	RubberBandStretcher::Option ro = RubberBandStretcher::Option (0);
	switch (mode) {
		case Trigger::Crisp  : ro = RubberBandStretcher::OptionTransientsCrisp; break;
		case Trigger::Mixed  : ro = RubberBandStretcher::OptionTransientsMixed; break;
		case Trigger::Smooth : ro = RubberBandStretcher::OptionTransientsSmooth; break;
	}

	RubberBandStretcher::Options options = RubberBandStretcher::Option (RubberBandStretcher::OptionProcessRealTime | ro);
	return new RubberBandStretcher (_box.session().sample_rate(), nchans, options, 1.0, 1.0);
}

void
AudioTrigger::setup_stretcher ()
{
	delete _stretcher;
	_stretcher = alloc_stretcher ();
	_stretcher->setMaxProcessSize (rb_blocksize);
}

void
AudioTrigger::captured (SlotArmInfo& ai)
{
	samplecnt_t front;
	samplecnt_t len;
	const samplecnt_t latency = _box.capture_latency ();

	if (!ai.extent (ai.audio_buf.raw_length(), latency, front, len)) {
		/* Nothing captured */
		disarm ();
		return;
	}

	data = ai.audio_buf; /* move semantics */
	data.set_length (front + len);
	data.set_read_offset (front);

	DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1/%2 captured a total of %3\n", _box.order(), _index, raw_data_length()));

	/* This AudioBuffer does not own any data, it is just a shell to make
	   using Amp::apply_gain() possible.
	*/
	AudioBuffer buf (0);
	const samplecnt_t fade_duration = std::min (_box.session().sample_rate()/1000, data_length()/2);
	const samplecnt_t data_len = data_length();

	DEBUG_TRACE (DEBUG::Triggers, string_compose ("apply fade in/out over %1 of %2\n", fade_duration, data_len));

	/* Artesa: what sounded right before the start leads to the start, so let the end become
	 * that. With a fade out and a fade in, every sound that is held has a hole in each pass */

	const samplecnt_t xfade = std::min (std::min<samplecnt_t> (_box.session().sample_rate()/200, front), data_len / 2);

	for (size_t chn = 0; chn < data.n_channels(); ++chn) {
		if (xfade >= fade_duration) {
			Sample*       d = data.writable_audio_data (chn) + data_len - xfade;
			Sample const* s = data.raw_audio_data (chn) + front - xfade;
			for (samplecnt_t i = 0; i < xfade; ++i) {
				const float a = (i + .5f) / xfade * M_PI_2;
				d[i] = d[i] * cosf (a) + s[i] * sinf (a);
			}
			continue;
		}
		buf.set_data (data.writable_audio_data (chn), data_len);
		Amp::apply_gain (buf,  _box.session().sample_rate(), fade_duration, 0., 1., 0);
		Amp::apply_gain (buf,  _box.session().sample_rate(), fade_duration, 1., 0., data_len - fade_duration);
	}

	/* follow length will get set when we build the region, and
	   call estimate_tempo(), which hopefully happens before
	   this finishes playing.
	*/
	set_length (timecnt_t (data_length()));

	/* Artesa: it has no tempo until the region is there; not that of what was here before */
	_segment_tempo = 0;
	_beatcnt = 0;

	/* adopt the previously allocated stretcher, with a ratio of 1.0 (no stretch) */

	std::swap (_stretcher, ai.stretcher);
	_stretcher->setMaxProcessSize (rb_blocksize);
	_stretcher->setTimeRatio (1.0);

	/* Artesa: what came late because of latency is over the end already */
	_late_start  = ai.rolling && ai.complete && !ai.off_grid;
	_sounds_already = ai.played_ahead;
	_late_origin = ai.end_beats;

	if (ai.rolling) {
		/* otherwise this would start the transport that was just stopped */
		_box.queue_explict (index());
	}

	/* Artesa: how many beats this lasted gives its tempo, even if that changed in between */
	Temporal::Beats first_beat;
	Temporal::Beats len_beats;
	ai.extent_in_beats (latency, first_beat, len_beats);

	TriggerBox::worker->request_build_source (this, timecnt_t (len_beats), timepos_t (std::max (Temporal::Beats (), ai.start_beats)), front);

	disarm ();
}

int
AudioTrigger::load_data (std::shared_ptr<AudioRegion> ar, AudioData& audio_data)
{
	/* Artesa: a clip with more channels than the track is mixed, not cut */
	const uint32_t n_src  = ar->n_channels();
	const uint32_t n_trk  = static_cast<Track*> (_box.owner())->input()->n_ports().n_audio();
	const uint32_t nchans = n_trk > 0 && n_trk < n_src ? n_trk : n_src;

	try {
		samplecnt_t len = ar->length_samples();

		audio_data.alloc (len, nchans);

		/* Note: alloc() reset read-offset for audio_data, so
		 * audio_data() and raw_audio_data() are the same at this
		 * point.
		 */

		for (uint32_t n = 0; n < nchans; ++n) {
			ar->read (audio_data.writable_audio_data (n), 0, len, n);
		}

		if (nchans < n_src) {
			std::vector<Sample> extra (len);
			for (uint32_t n = nchans; n < n_src; ++n) {
				ar->read (extra.data (), 0, len, n);
				Sample* d = audio_data.writable_audio_data (n % nchans);
				for (samplecnt_t i = 0; i < len; ++i) {
					d[i] += extra[i];
				}
			}
			for (uint32_t n = 0; n < nchans; ++n) {
				const float level = 1.f / ((n_src - n + nchans - 1) / nchans);
				Sample* d = audio_data.writable_audio_data (n);
				for (samplecnt_t i = 0; i < len; ++i) {
					d[i] *= level;
				}
			}
		}

		/* Artesa: a region from the timeline sounds here as it did there. The tiny
		 * fades that every region has are not for a loop, though */

		std::vector<gain_t> gain;
		const gain_t        level = ar->scale_amplitude ();

		if (ar->envelope_active ()) {
			gain.assign (len, 1.f);
			ar->envelope()->curve().get_vector (timepos_t (samplepos_t (0)), timepos_t (samplepos_t (len)), gain.data (), len);
		}

		const samplecnt_t tiny = std::max<samplecnt_t> (64, _box.session().sample_rate() / 200);

		for (int end = 0; end < 2; ++end) {
			if (!(end ? ar->fade_out_active () : ar->fade_in_active ())) {
				continue;
			}
			std::shared_ptr<AutomationList> fade (end ? ar->fade_out () : ar->fade_in ());
			const samplecnt_t flen = std::min (len, fade->when (false).samples ());
			if (flen <= tiny) {
				continue;
			}
			std::vector<gain_t> f (flen);
			fade->curve().get_vector (timepos_t (samplepos_t (0)), timepos_t (samplepos_t (flen)), f.data (), flen);
			gain.resize (len, 1.f);
			for (samplecnt_t i = 0; i < flen; ++i) {
				gain[(end ? len - flen : 0) + i] *= f[i];
			}
		}

		for (uint32_t n = 0; n < nchans; ++n) {
			Sample* d = audio_data.writable_audio_data (n);
			if (!gain.empty ()) {
				for (samplecnt_t i = 0; i < len; ++i) {
					d[i] *= gain[i] * level;
				}
			} else if (level != 1.f) {
				for (samplecnt_t i = 0; i < len; ++i) {
					d[i] *= level;
				}
			}
		}

		audio_data.set_length (len);

	} catch (...) {
		audio_data.drop ();
		return -1;
	}

	return 0;
}

void
AudioTrigger::retrigger ()
{
	Trigger::retrigger ();

	update_properties ();

	if (!_carry) {
		reset_stretcher ();
		read_index = 0;
		_stretched = 0;
		_fed_from = 0;
	}

	retrieved = 0;
	_declick = 0;

	DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1 retriggered to %2\n", _index, read_index));
}

/** Artesa: the end was computed when the clip started. If the tempo has changed
 * since, compute it again, so that the next iteration starts on the beat.
 */
void
AudioTrigger::follow_tempo (samplepos_t start_sample, Temporal::Beats const & start)
{
	if (_next_sample < 0 || process_index == 0 || _playout) {
		return;
	}
	switch (_state) {
	case Running:
	case WaitingToStop:
	case WaitingToSwitch:
	case WaitingForRetrigger:
		break;
	default:
		return;
	}

	/* did the position jump? (transport loop, or a tempo change before it) */
	const Temporal::Beats jump = start - _next_beats;
	if (start_sample != _next_sample || abs (jump.to_ticks ()) > 2) {
		_end_beats += jump;
		_end_exact = false;
	}

	Temporal::TempoMap::SharedPtr tmap (Temporal::TempoMap::use ());
	samplecnt_t left = std::max<samplecnt_t> (0, tmap->sample_at (_end_beats) - start_sample);

	if (!_pass_by_beats) {
		left = std::max<samplecnt_t> (0, data_length () - process_index);
		_end_beats = tmap->quarters_at_sample (start_sample + left);
	}

	const samplecnt_t was = final_process_index - process_index;
	if (std::abs (left - was) > (_end_exact ? 1 : 24)) {
		final_process_index = process_index + left;
		expected_end_sample = transition_samples + final_process_index;
	}
}

pframes_t
AudioTrigger::run (BufferSet& bufs, samplepos_t start_sample, samplepos_t end_sample, Temporal::Beats const & start, Temporal::Beats const & end,
                   pframes_t nframes, pframes_t dest_offset, double bpm, pframes_t& quantize_offset)
{
	follow_tempo (start_sample, start);

	const pframes_t n = audio_run<true> (bufs, start_sample, end_sample, start, end, nframes, dest_offset, bpm, quantize_offset);

	_next_sample = start_sample + quantize_offset + n;
	_next_beats  = Temporal::TempoMap::use ()->quarters_at_sample (_next_sample);

	return n;
}

static samplecnt_t
stretcher_delay (RubberBand::RubberBandStretcher const & s)
{
#ifdef HAVE_RUBBERBAND_3_0_0
	return 2 * s.getPreferredStartPad (); /* a whole window */
#else
	return 2 * s.getLatency ();
#endif
}

double
AudioTrigger::next_ratio (Temporal::TempoMap const & tmap, samplepos_t pass_start, samplecnt_t n, double nominal)
{
	if (_beatcnt <= 0. || data_length () <= 0) {
		return nominal;
	}

	/* ticks are some samples long. We need more than that */
	auto exact = [&] (double beats) {
		const double             ticks = beats * Temporal::ticks_per_beat;
		const double             whole = floor (ticks);
		const Temporal::Beats    b (Temporal::Beats::ticks ((int64_t) whole));
		const Temporal::superclock_t s = tmap.superclock_at (b);
		const Temporal::superclock_t e = tmap.superclock_at (b + Temporal::Beats::ticks (1));
		return (s + (ticks - whole) * (e - s)) * _box.session().sample_rate () / (double) Temporal::superclock_ticks_per_second ();
	};

	const double from = Temporal::DoubleableBeats (transition_beats).to_double ();
	const samplecnt_t where = read_index + n - stretcher_delay (*_stretcher);
	const double      to    = from + _beatcnt * where / data_length ();

	if (to < 0. || where < _fed_from) {
		return nominal;
	}

	/* the beat where the pass began is rounded to a tick, and the sample is not */
	double start = pass_start;
	if (from >= 0.) {
		const double s = exact (from);
		if (fabs (s - start) < 32.) {
			start = s;
		}
	}

	const double want = exact (to) - start - _stretched;
	const double diff = want - nominal * n;

	if (fabs (diff) < .5 || fabs (diff) > 8192.) {
		/* the tempo is the same all the time, or else the pass is not where it should be at all */
		return nominal;
	}

	return std::max (.75 * nominal, std::min (1.33 * nominal, want / n));
}

template<bool in_process_context>
pframes_t
AudioTrigger::audio_run (BufferSet& bufs, samplepos_t start_sample, samplepos_t end_sample,
                         Temporal::Beats const & start, Temporal::Beats const & end,
                         pframes_t nframes, pframes_t dest_offset, double bpm, pframes_t& quantize_offset)
{
	AudioTrack const * trk = static_cast<AudioTrack*> (_box.owner());
	assert (trk);
	uint32_t nchans = trk->input()->n_ports().n_audio();
	/* We do not modify the I/O of our parent route, so we process only min * (bufs.n_audio(), input_channels) */
	nchans = (in_process_context ? std::min (bufs.count().n_audio(), nchans) : nchans);
	int avail = 0;
	BufferSet* scratch;
	std::unique_ptr<BufferSet> scratchp;
	std::vector<Sample*> bufp(nchans);

	quantize_offset = 0;

	/* see if we're going to start or stop or retrigger in this run() call */
	maybe_compute_next_transition (start_sample, start, end, nframes, quantize_offset);
	const pframes_t orig_nframes = nframes;

	if (!_pass_stretch && _pass_by_beats && process_index > 0 && !_playout && stretching () && !tempo_is_ours (bpm)) {
		/* Artesa: there was nothing to stretch so far, but now there is */
		_pass_stretch = true;
		reset_stretcher ();
		_stretched = process_index;
		_fed_from  = read_index;
		_declick   = _box.session().sample_rate() / 500;
	}

	/* Artesa: the same for the whole pass. A clip that was just recorded gets its tempo
	 * while it already plays */
	const bool do_stretch = _pass_stretch && _segment_tempo > 1;

	DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1/%2 after checking for transition, state = %3, start = %9 will stretch %4, nf will be %5 of %6, dest_offset %7 q-offset %8\n",
	                                              index(), name(), enum_2_string (_state), do_stretch, nframes,  orig_nframes, dest_offset, quantize_offset, start_sample));

	dest_offset += quantize_offset;

	Temporal::TempoMap::SharedPtr tmap (Temporal::TempoMap::use());
	const samplepos_t pass_start = start_sample + quantize_offset - process_index;
	const pframes_t first_offset = dest_offset;

	switch (_state) {
	case Stopped:
	case WaitingToStart:
		/* did everything we could do */
		return nframes;
	case Running:
	case WaitingToStop:
	case WaitingToSwitch:
	case WaitingForRetrigger:
	case Stopping:
		/* stuff to do */
		break;
	}

	if (_carry && process_index == 0) {
		if (fresh_start || !do_stretch) {
			reset_stretcher ();
			read_index = 0;
			_stretched = 0;
			_fed_from = 0;
		}
		_carry = false;
	}

	/* Artesa: a clip that is launched, or stopped, in the middle of a sound clicks. One that
	 * begins with an attack has to keep it, though */
	const float audible = .02f;

	if (process_index == 0 && fresh_start && !_declick && !_playout && data_length () > 0) {
		bool cut = false;
		for (uint32_t chn = 0; chn < data.n_channels (); ++chn) {
			cut = cut || fabsf (audio_data (chn)[0]) > audible;
		}
		if (cut && flows_round ()) {
			_declick = _box.session().sample_rate() / 500;
		}
	}

	/* We use session scratch buffers for both padding the start of the
	 * input to RubberBand, and to hold the output. Because of this dual
	 * purpose, we use a generic variable name ('bufp') to refer to them.
	 */

	if (in_process_context) {
		scratch = &(_box.session().get_scratch_buffers (ChanCount (DataType::AUDIO, nchans)));
	} else {
		scratchp.reset (new BufferSet ());
		scratchp->ensure_buffers (DataType::AUDIO, nchans, nframes);
		/* have to set up scratch as a raw ptr so that the in_process_context
		   and !in_process_context case can use the same code syntax
		*/
		scratch = scratchp.get();
	}

	for (uint32_t chn = 0; chn < nchans; ++chn) {
		bufp[chn] = scratch->get_audio (chn).data();
	}

	/* tell the stretcher what we are doing for this ::run() call */

	double stretch = 1.;

	if (do_stretch && !_playout) {

		stretch = _segment_tempo / bpm;
		if (!got_stretcher_padding) {
			_stretcher->setTimeRatio (stretch);
		}

		DEBUG_TRACE (DEBUG::Triggers, string_compose ("clip tempo %1 bpm %2 ratio %3%4\n", _segment_tempo, bpm, std::setprecision (6), stretch));

		if ((avail = _stretcher->available()) < 0) {
			DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1/%2 stretcher->available() returned %3 - not configured!\n", index(), name(), avail));
			error << _("Could not configure rubberband stretcher") << endmsg;
			return 0;
		}

		/* We are using Rubberband in realtime mode, but this mdoe of
		 * operation has some issues. The first is that it will
		 * generate a certain number of samples of output at the start
		 * that are not based on the input, due to processing latency.
		 *
		 * In this context, we don't care about this output, because we
		 * have all the data available from the outset, and we can just
		 * wait until this "latency" period is over. So we will feed
		 * an initial chunk of data to the stretcher, and then throw
		 * away the corresponding data on the output.
		 *
		 * This code is modelled on the code for rubberband(1), part of
		 * the rubberband software.
		 */

		if (!got_stretcher_padding) {
#ifdef HAVE_RUBBERBAND_3_0_0
			to_pad  = _stretcher->getPreferredStartPad();
			to_drop = _stretcher->getStartDelay();
			DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1 requires padding of %2 dropping %3 (RB v3\n", name(), to_pad, to_drop));
#else
			to_pad = _stretcher->getLatency();
			to_drop = to_pad;
			DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1 requires padding of %2 dropping %3 (RB < v3\n", name(), to_pad, to_drop));
#endif
			got_stretcher_padding = true;

			/* Artesa: what it works on is this much before what it got last */
			_stretched -= stretcher_delay (*_stretcher) * stretch;
		}

		while (to_pad > 0) {
			/* It may seem wasteful to resilence each channel
			   buffer for each loop iteration here. But there's no
			   inherent guarantee that passing them to the
			   stretcher will leave them silent (logically, it
			   must, but that's not part of the stretcher API).

			   Also, in many cases, we only actually do this once
			   (depending on the ratio of the audioengine buffer
			   size and the stretcher's latency).
			*/
			const samplecnt_t limit = std::min ((samplecnt_t) scratch->get_audio (0).capacity(), to_pad);
			for (uint32_t chn = 0; chn < nchans; ++chn) {
				memset (bufp[chn], 0, sizeof (Sample) * limit);
			}

			_stretcher->process (&bufp[0], limit, false);
			to_pad -= limit;
			DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1 padded %2 left %3\n", name(), limit, to_pad));
		}
	}

	/* Artesa: how far from here it will be stopped; -1: it will not, or not soon */
	samplecnt_t stop_in = -1;

	if (_state == Stopping) {
		stop_in = nframes;
	} else if (in_process_context && (_state == WaitingToStop || _state == WaitingToSwitch || _state == WaitingForRetrigger)) {
		const samplecnt_t      ahead = _box.session().sample_rate() / 500;
		Temporal::BBT_Argument t_bbt;
		Temporal::Beats        t_beats;
		samplepos_t            t_samples;
		if (compute_next_transition (start_sample, start, tmap->quarters_at_sample (end_sample + ahead), nframes + ahead, t_bbt, t_beats, t_samples, tmap)) {
			stop_in = t_samples - start_sample;
		}
	}

	/* Artesa: after the end comes the start, also if it is about to be stopped there: with silence, the
	 * stretcher hears something new, and the end suffers */
	const bool round = do_stretch && (held () || (_follow_action0.val().type == FollowAction::Again && _follow_action_probability == 0) || _loop_cnt + 1 < _follow_count) &&
		std::abs (_natural_length - final_process_index) <= 2 * close_enough;

	float const ** in = (float const **)alloca (nchans * sizeof (float*));

	while (nframes && !_playout) {

		pframes_t to_stretcher;
		pframes_t from_stretcher;

		if (do_stretch) {

			/* Artesa: the pass ends here, not at the end of the buffer */
			from_stretcher = std::min<samplecnt_t> (nframes, std::max<samplecnt_t> (0, final_process_index - process_index));

			/* keep feeding the stretcher until there is that much available */

			while (avail < (int) from_stretcher) {

				static const Sample silence[rb_blocksize] = { 0 };

				if (read_index < last_readable_sample) {

					to_stretcher = (pframes_t) std::min (samplecnt_t (rb_blocksize), (last_readable_sample - read_index));

					for (uint32_t chn = 0; chn < nchans; ++chn) {
						in[chn] = audio_data (chn % data.n_channels ()) + read_index;
					}

				} else {

					/* Artesa: it needs to know what comes after the end, or it keeps the
					 * last part for itself. That is the start, if this goes round */

					const samplecnt_t over = read_index - last_readable_sample;

					to_stretcher = rb_blocksize;

					for (uint32_t chn = 0; chn < nchans; ++chn) {
						in[chn] = (round && over + rb_blocksize <= data_length ()) ? audio_data (chn % data.n_channels ()) + over : silence;
					}
				}

				/* Note: RubberBandStretcher's process() and retrieve() API's accepts Sample**
				 * as their first argument. This code may appear to only be processing the first
				 * channel, but actually processes them all in one pass.
				 */

				/* Artesa: what goes in now comes out later, when the tempo can be another
				 * one. Ask for the ratio that puts it where its beat is */
				const double ratio = next_ratio (*tmap, pass_start, to_stretcher, stretch);
				_stretcher->setTimeRatio (ratio);
				_stretched += ratio * to_stretcher;

				_stretcher->process (in, to_stretcher, false);

				read_index += to_stretcher;
				avail = _stretcher->available ();

				/* Artesa: all that there is, even if the buffers are smaller than
				 * the latency. What was left was played as silence, and the attack
				 * of the clip dropped instead */
				while (to_drop > 0 && avail > 0) {
					const samplecnt_t this_drop = std::min (std::min ((samplecnt_t) avail, to_drop), (samplecnt_t) scratch->get_audio (0).capacity());
					_stretcher->retrieve (&bufp[0], this_drop);
					to_drop -= this_drop;
					avail = _stretcher->available ();
				}

				DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1 process %2 (ri now %3) avail %4 of %5\n", name(), to_stretcher, read_index, avail, nframes));
			}

			/* fetch the stretch */
			from_stretcher = _stretcher->retrieve (&bufp[0], from_stretcher);
			retrieved += from_stretcher;

		} else {
			/* no stretch */
			/* Artesa: a clip trimmed while it plays can end before the position */
			from_stretcher = std::min<samplecnt_t> (nframes, std::max<samplecnt_t> (0, last_readable_sample - read_index));
			/* Artesa: the pass ends here, not at the end of the buffer */
			from_stretcher = std::min<samplecnt_t> (from_stretcher, std::max<samplecnt_t> (0, final_process_index - process_index));

		}

		DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1 ready with %2 ri %3 ls %4, will write %5\n", name(), avail, read_index, last_readable_sample, from_stretcher));

		/* deliver to buffers */

		if (in_process_context) { /* constexpr, will be handled at compile time */

			const samplecnt_t fade_len = _box.session().sample_rate() / 500;
			const samplecnt_t declick  = std::min<samplecnt_t> (_declick, from_stretcher);
			const uint32_t    n_fade   = std::min<uint32_t> (nchans, data.n_channels());
			bool              cut      = false;

			if (stop_in >= 0 && stop_in - (samplecnt_t) from_stretcher < fade_len) {
				/* not far from here it will be cut */
				for (uint32_t chn = 0; chn < n_fade && !cut; ++chn) {
					Sample const * src = do_stretch ? bufp[chn] : audio_data (chn) + read_index;
					cut = compute_peak (src, from_stretcher, 0) > audible;
				}
			}

			const bool faded = declick > 0 || cut;

			if (faded) {
				for (uint32_t chn = 0; chn < n_fade; ++chn) {
					if (!do_stretch) {
						memcpy (bufp[chn], audio_data (chn) + read_index, sizeof (Sample) * from_stretcher);
					}
					for (samplecnt_t i = 0; i < declick; ++i) {
						bufp[chn][i] *= 1.f - (_declick - i) / (float) fade_len;
					}
					for (samplecnt_t i = std::max<samplecnt_t> (0, stop_in - fade_len); cut && i < (samplecnt_t) from_stretcher; ++i) {
						bufp[chn][i] *= std::max<samplecnt_t> (0, stop_in - i) / (float) fade_len;
					}
				}
				_declick -= declick;
			}

			for (uint32_t chn = 0; chn < bufs.count().n_audio(); ++chn) {

				uint32_t channel = chn %  data.n_channels();
				AudioBuffer& buf (bufs.get_audio (chn));
				Sample const * src = (do_stretch || (faded && channel < nchans)) ? bufp[channel] : (audio_data (channel) + read_index);

				const gain_t gain = velocity_level () * _gain;

				if (gain != 1.0f) {
					buf.accumulate_with_gain_from (src, from_stretcher, gain, dest_offset);
				} else {
					buf.accumulate_from (src, from_stretcher, dest_offset);
				}
			}
		}

		if (stop_in >= 0) {
			stop_in -= from_stretcher;
		}

		process_index += from_stretcher;
		DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1 pi grew by %2 to %3\n", index(), from_stretcher, process_index));

		/* Move read_index, in the case that we are not using a
		 * stretcher
		 */

		if (!do_stretch) {
			read_index += from_stretcher;
		}

		nframes -= from_stretcher;
		avail = _stretcher->available ();
		dest_offset += from_stretcher;

		if (read_index >= last_readable_sample && !do_stretch) {

			if (process_index < final_process_index) {
				DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1 reached end, entering playout mode to cover %2 .. %3 avail = %4\n", index(), process_index, final_process_index, avail));
				_playout = true;
			} else {
				_state = Stopped;
				_loop_cnt++;
				DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1 reached end, now stopped, retrieved %2, avail %3 LC now %4\n", index(), retrieved, avail, _loop_cnt));
			}
			break;
		} else if (process_index >= final_process_index) {
			if (do_stretch && round && read_index >= last_readable_sample && flows_round ()) {
				/* Artesa: go on with what the stretcher has, without a seam */
				read_index -= last_readable_sample;
				_stretched -= final_process_index;
				_fed_from  -= last_readable_sample;
				_carry      = true;
			}
			_state = Stopped;
			_loop_cnt++;
			DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1 reached end via pi alone, now stopped, retrieved %2, avail %3 LC now %4\n", index(), retrieved, avail, _loop_cnt));
			break;
		}
	}

	pframes_t covered_frames =  orig_nframes - nframes;

	if (_playout) {

		if (nframes != orig_nframes) {
			/* we've already taken dest_offset into account, it plays no
			   role in a "playout" during the same ::run() call
			*/
			dest_offset = 0;
		}

		const pframes_t remaining_frames_for_run= orig_nframes - covered_frames;
		const pframes_t remaining_frames_till_final = final_process_index - process_index;
		const pframes_t to_fill = std::min (remaining_frames_till_final, remaining_frames_for_run);

		DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1 playout mode, remaining in run %2 till final %3 @ %5 ts %7 vs pi @ %6 to fill %4\n",
		                                              index(), remaining_frames_for_run, remaining_frames_till_final, to_fill, final_process_index, process_index, transition_samples));

		if (in_process_context && to_fill && !_pass_stretch && _pass_by_beats && read_index == last_readable_sample && read_index > 0 &&
		    final_process_index - last_readable_sample <= close_enough) {
			/* Artesa: the beats last some samples more than the clip. Do not fall to zero for that */
			for (uint32_t chn = 0; chn < bufs.count().n_audio(); ++chn) {
				const Sample last = audio_data (chn % data.n_channels())[read_index - 1] * velocity_level () * _gain;
				Sample*      d    = bufs.get_audio (chn).data (first_offset + covered_frames);
				for (pframes_t i = 0; i < to_fill; ++i) {
					d[i] += last;
				}
			}
		}

		if (remaining_frames_till_final != 0) {

			process_index += to_fill;
			covered_frames += to_fill;

			if (process_index < final_process_index && _state != Stopping) {
				/* more playout to be done */
				return covered_frames;
			}
		}

		if (process_index >= final_process_index) {
			_state = Stopped;
			_loop_cnt++;
		} /* Artesa: if not, its time to stop came in this silence. It would have gone on until
		   * the next bar, and the clip that waits with it */
		DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1 playout finished, LC now %4\n", index(), _loop_cnt));
	}

	DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1 run() finished, ri %2 pi %3 r/p %4\n", index(), read_index, process_index, (double) read_index / process_index));

	if (_state == Stopped || _state == Stopping) {
		/* note: neither argument is used in the audio case */
		when_stopped_during_run (bufs, dest_offset);
	}

	return covered_frames;
}

Trigger::PendingSwap*
AudioTrigger::pending_factory () const
{
	return new AudioPendingSwap;
}

int
AudioTrigger::load_pending_data (PendingSwap& ps)
{
	AudioPendingSwap* aps (dynamic_cast<AudioPendingSwap*> (&ps));
	assert (aps);
	std::shared_ptr<AudioRegion> ar (std::dynamic_pointer_cast<AudioRegion> (_region));
	load_data (ar, aps->audio_data);

	if (_segment_tempo > 0.) {
		/* Artesa: the tempo is known for this part of the file, too (the editor's ruler uses it) */
		SegmentDescriptor segment = get_segment_descriptor();
		for (auto & src : _region->sources()) {
			src->set_segment_descriptor (segment);
		}
	}
	return 0;
}

void
AudioTrigger::check_edit_swap (timepos_t const & time, bool playing, BufferSet& bufs)
{
	/* NOTE: this method runs synchronously with respect to the process
	   cycle. The trigger will not be in ::run() while we execute this.

	   On the other hand, another (UI) thread could be queing another
	   pending swap.
	*/

	PendingSwap* pending = pending_swap.exchange (nullptr);

	if (!pending) {
		return;
	}

	DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1/%2 noticed pending swap @ %3\n", _box.order(), index(), pending));

	/* Switch over data, which spans region->start() to the end of the region aka
	 * region->start() + region->length()
	 */

	AudioPendingSwap* aps (dynamic_cast<AudioPendingSwap*> (pending));
	assert (aps);
	data.exchange (aps->audio_data);

	if (_segment_tempo > 0.) {
		/* Artesa: the clip still has its own tempo; the map's is not the same */
		const double was = _beatcnt;
		set_beatcnt (_segment_tempo * data_length() / (60. * _box.session().sample_rate()));
		if (was != _beatcnt) {
			send_property_change (ARDOUR::Properties::tempo_meter);
		}
	}

	if (playing && active()) {

		/* go on from the same place, counted from the start of the pass. If
		 * the clip is shorter than that now, from where it would be
		 * if it had always been that short
		 */

		Temporal::Beats elen_ignored;
		if (transition_beats < Temporal::Beats ()) {
			place_at (transition_beats, time.samples());
		} else {
			compute_end (Temporal::TempoMap::use(), _transition_bbt, transition_samples, elen_ignored);
		}

		if (expected_end_sample <= time.samples()) {
			place_at (transition_beats, time.samples());
		}
	}

	/* with what we had until now, which is not to be freed here */
	TriggerBox::worker->request_delete_pending_swap (pending);
}

/*--------------------*/

MIDITrigger::MIDITrigger (uint32_t n, TriggerBox& b)
	: Trigger (n, b)
	, data_length (Temporal::Beats())
	, last_event_beats (Temporal::Beats())
	, last_event_samples (0)
	, _start_offset (0, 0, 0)
	, first_event_index (0)
	, last_event_index (0)
	, rt_midibuffer (nullptr)
{
	_channel_map.assign (16, -1);
}

MIDITrigger::~MIDITrigger ()
{
	stop_listening (this);
	delete rt_midibuffer.load ();
}

void
MIDITrigger::check_edit_swap (timepos_t const & time, bool playing, BufferSet& bufs)
{
	/* NOTE: this method runs synchronously with respect to the process
	   cycle. The trigger will not be in ::run() while we execute this.

	   On the other hand, another (UI) thread could be queing another
	   pending swap.
	*/

	MIDIPendingSwap* pending = dynamic_cast<MIDIPendingSwap*> (pending_swap.exchange (nullptr));
	RTMidiBufferBeats* old_rtmb = nullptr;

	if (!pending) {
		return;
	}

	DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1/%2 noticed pending swap @ %3\n", _box.order(), index(), pending));

	if (pending->rt_midibuffer) {
		if (pending->rt_midibuffer) {
			old_rtmb = rt_midibuffer.exchange (pending->rt_midibuffer);
		}

	}

	adjust_bounds (pending->play_start, pending->play_end, pending->length, pending->length, true);

	if (playing && active()) {

		/* Artesa: the end and the place in the buffer are other ones now.
		 * midi_run() skips what is before the current position */

		Temporal::Beats elen_ignored;
		if (transition_beats < Temporal::Beats ()) {
			place_at (transition_beats, time.samples());
		} else {
			compute_end (Temporal::TempoMap::use(), _transition_bbt, transition_samples, elen_ignored);
		}

		const Temporal::Beats now (time.beats());

		if (final_beat <= now) {
			place_at (transition_beats, time.samples());
		}

		iter = first_event_index;
		_playout = false;

		/* notes that sound, but would not if the clip had always been
		 * like this: nobody else would end them */

		MidiStateTracker should_be;
		rt_midibuffer.load()->track_state (_play_start + (now - transition_beats), should_be);

		for (int chn = 0; chn < 16; ++chn) {
			for (int note = 0; note < 128; ++note) {
				if (!_box.tracker->active (note, chn)) {
					continue;
				}
				bool on = false;
				for (int from = 0; from < 16 && !on; ++from) {
					on = (_channel_map[from] >= 0 ? _channel_map[from] : from) == chn && should_be.active (note, from);
				}
				if (!on && bufs.count().n_midi()) {
					uint8_t msg[3] = { uint8_t (MIDI_CMD_NOTE_OFF | chn), uint8_t (note), 64 };
					bufs.get_midi (0).insert_event (Evoral::Event<MidiBuffer::TimeType> (Evoral::MIDI_EVENT, 0, 3, msg, false));
					while (_box.tracker->active (note, chn)) {
						_box.tracker->track (msg);
					}
				}
			}
		}
	}

	pending->rt_midibuffer = old_rtmb;
	/* with what we had until now, which is not to be freed here */
	TriggerBox::worker->request_delete_pending_swap (pending);
}

void
MIDITrigger::setup_event_indices ()
{
	RTMidiBufferBeats* rt = rt_midibuffer.load ();

	if (rt->size() == 0) {
		first_event_index = 0;
		last_event_index = 0;
		return;
	}

	if (rt->size() == 1) {
		first_event_index = 0;
		last_event_index = 1;
		return;
	}

	first_event_index = std::numeric_limits<uint32_t>::max();
	last_event_index = 0;

	for (uint32_t n = 0; n < rt->size(); ++n) {
		if ((first_event_index == std::numeric_limits<uint32_t>::max()) && ((*rt)[n].timestamp >= _play_start)) {
			/* first one at or after the loop start */
			first_event_index = n;
		}

		if ((last_event_index == 0) && ((*rt)[n].timestamp > _play_end)) {
			/* first one at or after the loop end */
			last_event_index = n; /* exclusive end */
		}
	}

	if (last_event_index == 0) {
		last_event_index = rt->size();
	}

	DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1/%2 first index %3 last index %4 of %5\n", _box.order(), index(), first_event_index, last_event_index, rt->size()));
}

void
MIDITrigger::adjust_bounds (Temporal::timepos_t const & start, Temporal::timepos_t const & end, Temporal::timecnt_t const & length, Temporal::timecnt_t const & region_length, bool from_region)
{
	if (!from_region && _region) {
		_region->set_length (timecnt_t (region_length, timepos_t (start)));
	}

	_play_start = start.beats();
	_play_end = end.beats();

	/* Note that in theory we may be able to get loop start/end from the
	 * SMF and it could different from the data start/end
	 */

	_loop_start = _play_start;
	_loop_end = _play_end;

	/* Artesa: do not touch a follow length that is in use, nor one that was changed */
	if (data_length != region_length.beats() && !_use_follow_length && !ui_state.use_follow_length) {
		const Temporal::Beats b (region_length.beats());
		_follow_length = Temporal::BBT_Offset (0, b.get_beats(), b.get_ticks());
		ui_state.follow_length = _follow_length;
		send_property_change (Properties::follow_length);
	}

	data_length = region_length.beats();
	set_length (timecnt_t (length));

	setup_event_indices ();

	DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1/%2 new bounds %3..%4 %5..%6 len %7 of %7\n", _box.order(), index(), _play_start, _play_end, _loop_start, _loop_end, length, rt_midibuffer.load()->size()));
}

void
MIDITrigger::_arm (Temporal::BBT_Offset const & duration)
{
	Trigger::_arm (duration);
}

void
MIDITrigger::disarm ()
{
	Trigger::disarm ();
}

void
MIDITrigger::captured (SlotArmInfo& ai)
{
	if (ai.midi_buf->size() == 0) {
		disarm ();
		DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1/%2 captured but with no MIDI data\n", _box.order(), index()));
		return;
	}

	DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1/%2 captured %3 of MIDI\n", _box.order(), index(), ai.captured));

	samplecnt_t front;
	samplecnt_t len;
	const samplecnt_t latency = _box.capture_latency ();

	if (!ai.extent (ai.captured, latency, front, len)) {
		disarm ();
		return;
	}

	/* the events are in beats since we started to capture */
	Temporal::TempoMap::SharedPtr tmap (Temporal::TempoMap::use());
	Temporal::Beats first_beat;
	Temporal::Beats len_beats;
	ai.extent_in_beats (latency, first_beat, len_beats);

	if (len_beats <= Temporal::Beats ()) {
		disarm ();
		return;
	}

	if (!ai.played_ahead) {
		ai.midi_buf->hold_notes_over (first_beat);
	}

	/* Move ownership of the MIDI buffer from the SlotArmInfo (where it was
	 * captured) to our own rt_midibuffer pointer.
	 */

	ai.midi_buf = rt_midibuffer.exchange (ai.midi_buf);

	timecnt_t dur (tmap->quarters_at_sample (std::max<samplepos_t> (0, ai.pre_start_samples + ai.captured)) - ai.pre_start_beats);

	adjust_bounds (timepos_t (first_beat), timepos_t (first_beat + len_beats), timecnt_t (len_beats), timecnt_t (len_beats), false);

	iter = 0;
	_follow_action0 = FollowAction::Again;

	/* XXXX need a set of choices for what the next thing to do here is */

	_late_start  = ai.rolling && ai.complete && !ai.off_grid;
	_sounds_already = ai.played_ahead;
	_late_origin = ai.end_beats;

	/* start playing */
	if (ai.rolling) {
		_box.queue_explict (index());
	}

	/* Meanwhile, build a new source and region from the data now in rt_midibuffer */

	// std::cerr << "capture done, ask for a source of length " << dur.beats().str() << std::endl;
	TriggerBox::worker->request_build_source (this, timecnt_t (dur.beats()), timepos_t (ai.start_beats), front);

	disarm ();
}

void
MIDITrigger::set_used_channels (Evoral::SMF::UsedChannels used)
{
	if (ui_state.used_channels != used) {

		/* increment ui_state generation so vals will get loaded when the trigger stops */
		unsigned int g = ui_state.generation.load();
		while (!ui_state.generation.compare_exchange_strong (g, g+1));

		ui_state.used_channels = used;

		send_property_change (ARDOUR::Properties::used_channels);
		_box.session().set_dirty();
	}
}

void
MIDITrigger::set_channel_map (int channel, int target)
{
	if (channel < 0 || channel >= 16) {
		return;
	}

	if (target < 0 || target >= 16) {
		return;
	}

	if (_channel_map[channel] != target) {
		_channel_map[channel] = target;
		send_property_change (Properties::channel_map);
		_box.session().set_dirty();
	}
}

void
MIDITrigger::unset_channel_map (int channel)
{
	if (channel < 0 || channel >= 16) {
		return;
	}

	if (_channel_map[channel] >= 0) {
		_channel_map[channel] = -1;
		send_property_change (Properties::channel_map);
		_box.session().set_dirty();
	}
}

int
MIDITrigger::channel_map (int channel)
{
	if (channel < 0 || channel >= 16) {
		return -1;
	}
	return _channel_map[channel];
}

void
MIDITrigger::set_patch_change (Evoral::PatchChange<MidiBuffer::TimeType> const & pc)
{
	/* this must recreate the behavior of TRIGGER_SET, but it requires special handling because its an array */
	/* specifically, we need to make sure and set the ui_state as well as the internal property, so the triggerbox won't overwrite these changes when it loads the trigger state */
	assert (pc.is_set());

	ui_state.patch_change[pc.channel()] = pc;

	/* increment ui_state generation so vals will get loaded when the trigger stops */
	unsigned int g = ui_state.generation.load();
	while (!ui_state.generation.compare_exchange_strong (g, g+1));

	send_property_change (Properties::patch_change);
	_box.session().set_dirty();
}

void
MIDITrigger::unset_all_patch_changes ()
{
	/* this must recreate the behavior of TRIGGER_SET, but it requires special handling because its an array */
	/* specifically, we need to make sure and set the ui_state as well as the internal property, so the triggerbox won't overwrite these changes when it loads the trigger state */
	for (uint8_t chn = 0; chn < 16; ++chn) {
		if (ui_state.patch_change[chn].is_set ()) {
			ui_state.patch_change[chn].unset ();
		}
	}

	/* increment ui_state generation so vals will get loaded when the trigger stops */
	unsigned int g = ui_state.generation.load();
	while (!ui_state.generation.compare_exchange_strong (g, g+1));

	send_property_change (Properties::patch_change);
	_box.session().set_dirty();
}

void
MIDITrigger::unset_patch_change (uint8_t channel)
{
	/* this must recreate the behavior of TRIGGER_SET_DIRECT, but it requires special handling because its an array */
	/* specifically, we need to make sure and set the ui_state as well as the internal property, so the triggerbox won't overwrite these changes when it loads the trigger state */
	assert (channel < 16);

	/* increment ui_state generation so vals will get loaded when the trigger stops */
	unsigned int g = ui_state.generation.load();
	while (!ui_state.generation.compare_exchange_strong (g, g+1));

	if (ui_state.patch_change[channel].is_set()) {
		ui_state.patch_change[channel].unset ();
	}

	send_property_change (Properties::patch_change);
	_box.session().set_dirty();
}

bool
MIDITrigger::patch_change_set (uint8_t channel) const
{
	assert (channel < 16);
	return ui_state.patch_change[channel].is_set();
}

Evoral::PatchChange<MidiBuffer::TimeType> const
MIDITrigger::patch_change (uint8_t channel) const
{
	Evoral::PatchChange<MidiBuffer::TimeType> ret;

	assert (channel < 16);
	if (ui_state.patch_change[channel].is_set()) {
		ret = ui_state.patch_change[channel];
	}

	return ret;
}


bool
MIDITrigger::probably_oneshot () const
{
	/* XXX fix for short chord stabs */
	return false;
}

void
MIDITrigger::start_and_roll_to (samplepos_t start_pos, samplepos_t end_position, uint32_t cnt)
{
	Trigger::start_and_roll_to (start_pos, end_position, *this, &MIDITrigger::midi_run<false>, cnt);
}

timepos_t
MIDITrigger::compute_end (Temporal::TempoMap::SharedPtr const & tmap, Temporal::BBT_Time const & transition_bbt, samplepos_t, Temporal::Beats & effective_length)
{
	const Temporal::BBT_Argument transition_bba (superclock_t (0), transition_bbt);

	Temporal::Beats end_by_follow_length = tmap->quarters_at (tmap->bbt_walk (transition_bba, _follow_length));
	/* Artesa: the data is in quarters, whatever a beat is in the meter there */
	Temporal::Beats end_by_data_length = tmap->quarters_at (transition_bba) + data_length;

	DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1 ends: TB %2 FL %3 EBFL %4 DL %5 EBDL %6 tbbt %7 fl %8\n",
	                                              index(), transition_beats, _follow_length, end_by_follow_length, data_length, end_by_data_length, transition_bbt, _follow_length));
	if (repeat_extent (tmap, transition_bba, effective_length)) {
		final_beat = tmap->quarters_at (transition_bba) + effective_length;
	} else if (internal_use_follow_length()) {
		final_beat = end_by_follow_length;
		effective_length = tmap->bbtwalk_to_quarters (transition_bba, _follow_length);
	} else {
		final_beat = end_by_data_length;
		effective_length = data_length;
	}

	/* Artesa: tempo_map_changed() computes the end again from here */
	_transition_bbt = transition_bbt;

	timepos_t e (final_beat);

	final_process_index = e.samples() - transition_samples;
	_natural_length = tmap->sample_at (end_by_data_length) - transition_samples;

	return e;
}

SegmentDescriptor
MIDITrigger::get_segment_descriptor () const
{
	SegmentDescriptor sd;

	if (_region->tempo()) {
		sd.set_extent (Temporal::Beats(), _region->length().beats());
		sd.set_tempo (_region->tempo().value());
	}
	return sd;
}

void
MIDITrigger::_startup (BufferSet& bufs, pframes_t dest_offset, Temporal::BBT_Offset const & start_quantization)
{
	Trigger::_startup (bufs, dest_offset, start_quantization);

	MidiBuffer* mb  = 0;

	if (bufs.count().n_midi() != 0) {
		mb = &bufs.get_midi (0);
	}

	/* Possibly inject patch changes, if set */

	for (int chn = 0; chn < 16; ++chn) {
		if (_used_channels.test(chn) && allow_patch_changes() && _patch_change[chn].is_set()) {
			_patch_change[chn].set_time (dest_offset);
			DEBUG_TRACE (DEBUG::MidiTriggers, string_compose ("Injecting patch change c:%1 b:%2 p:%3\n", (uint32_t) _patch_change[chn].channel(), (uint32_t) _patch_change[chn].bank(), (uint32_t) _patch_change[chn].program()));
			for (int msg = 0; msg < _patch_change[chn].messages(); ++msg) {
				if (mb) {
					mb->insert_event (_patch_change[chn].message (msg));
					_box.tracker->track (_patch_change[chn].message (msg).buffer());
				}
			}
		}
	}
}

void
MIDITrigger::jump_start ()
{
	Trigger::jump_start ();
	retrigger ();
}

void
MIDITrigger::skip_to (samplepos_t, Temporal::Beats const &)
{
	/* midi_run() goes past the events that are before the current position */
	iter = first_event_index;
}

void
MIDITrigger::shutdown (BufferSet& bufs, pframes_t dest_offset)
{
	Trigger::shutdown (bufs, dest_offset);

	if (bufs.count().n_midi()) {
		MidiBuffer& mb (bufs.get_midi (0));
		DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1 shutdown, resolve notes @ %2\n", index(), dest_offset));
		_box.tracker->resolve_notes (mb, dest_offset);
	}

	_box.tracker->reset ();
}

void
MIDITrigger::cut_notes (BufferSet& bufs, pframes_t dest_offset)
{
	if (bufs.count().n_midi()) {
		_box.tracker->resolve_notes (bufs.get_midi (0), dest_offset);
	}
	_box.tracker->reset ();
}

void
MIDITrigger::jump_stop (BufferSet& bufs, pframes_t dest_offset)
{
	Trigger::jump_stop (bufs, dest_offset);

	MidiBuffer& mb (bufs.get_midi (0));
	DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1 jump stop, resolve notes @ %2\n", index(), dest_offset));
	_box.tracker->resolve_notes (mb, dest_offset);

	retrigger ();
}

XMLNode&
MIDITrigger::get_state () const
{
	XMLNode& node (Trigger::get_state());

	node.set_property (X_("start"), start_offset());

	std::string uchan = string_compose ("%1", ui_state.used_channels.to_ulong());
	node.set_property (X_("used-channels"), uchan);

	XMLNode* patches_node = 0;

	for (int chn = 0; chn < 16; ++chn) {
		if (ui_state.patch_change[chn].is_set()) {
			if (!patches_node) {
				patches_node = new XMLNode (X_("PatchChanges"));
			}
			XMLNode* patch_node = new XMLNode (X_("PatchChange"));
			patch_node->set_property (X_("channel"), ui_state.patch_change[chn].channel());
			patch_node->set_property (X_("bank"), ui_state.patch_change[chn].bank());
			patch_node->set_property (X_("program"), ui_state.patch_change[chn].program());

			patches_node->add_child_nocopy (*patch_node);
		}
	}

	if (patches_node) {
		node.add_child_nocopy (*patches_node);
	}

	std::string cmstr;

	for (int chn = 0; chn < 16; ++chn) {
		char buf[4];

		if (chn > 0) {
			cmstr += ',';
		}

		snprintf (buf, sizeof (buf), "%d", _channel_map[chn]);
		cmstr += buf;
	}

	node.set_property (X_("channel-map"), cmstr);

	return node;
}

int
MIDITrigger::set_state (const XMLNode& node, int version)
{
	timepos_t t;

	if (Trigger::set_state (node, version)) {
		return -1;
	}

	std::string uchan;
	if (node.get_property (X_("used-channels"), uchan)) {
		unsigned long ul;
		std::stringstream ss (uchan);
		ss >> ul;
		if (!ss) {
			return -1;
		}
		_used_channels = Evoral::SMF::UsedChannels(ul);
	}

	node.get_property (X_("start"), t);
	Temporal::Beats b (t.beats());
	/* XXX need to deal with bar offsets */
	_start_offset = Temporal::BBT_Offset (0, b.get_beats(), b.get_ticks());

	XMLNode* patches_node = node.child (X_("PatchChanges"));

	/* Artesa: loading the region has just set those of the file. What was saved is what
	 * the user wants, and that can be none */
	for (auto & pc : _patch_change) {
		pc.unset ();
	}

	if (patches_node) {
		XMLNodeList const & children = patches_node->children();
		for (auto const & child : children) {
			if (child->name() == X_("PatchChange")) {
				int c, p, b;
				if (child->get_property (X_("channel"), c) &&
				    child->get_property (X_("program"), p) &&
				    child->get_property (X_("bank"), b)) {
					_patch_change[c] = Evoral::PatchChange<MidiBuffer::TimeType> (0, c, p, b);
				}
			}
		}
	}

	std::string cmstr;

	if (node.get_property (X_("channel-map"), cmstr)) {
		std::stringstream ss (cmstr);
		char comma;
		for (int chn = 0; chn < 16; ++chn) {
			ss >> _channel_map[chn];
			if (!ss) {
				break;
			}
			ss >> comma;
			if (!ss) {
				break;
			}
		}
	}

	/* we've changed our internal values; we need to update our queued UIState or they will be lost when UIState is applied */
	copy_to_ui_state ();

	return 0;
}

void
MIDITrigger::set_start (timepos_t const & s)
{
	/* XXX need to handle bar offsets */
	Temporal::Beats b (s.beats());
	_start_offset = Temporal::BBT_Offset (0, b.get_beats(), b.get_ticks());
}

void
MIDITrigger::set_end (timepos_t const & e)
{
	/* XXX need to handle bar offsets */
	set_length (timecnt_t (e.beats() - Temporal::Beats (_start_offset.beats, _start_offset.ticks), start_offset()));
}

timepos_t
MIDITrigger::start_offset () const
{
	/* XXX single meter assumption */

	Temporal::Meter const &m = Temporal::TempoMap::use()->meter_at (Temporal::Beats (0, 0));
	return timepos_t (m.to_quarters (_start_offset));
}

void
MIDITrigger::set_length (timecnt_t const & newlen)
{

}

void
MIDITrigger::estimate_midi_patches ()
{
	/* Artesa: a clip without programs does not send any. It used to be bank 0, program 0,
	 * and that changes the sound of whatever synth is there */
	for (auto & pc : _patch_change) {
		pc.unset ();
	}

	std::shared_ptr<SMFSource> smfs = std::dynamic_pointer_cast<SMFSource> (_region->source(0));
	if (smfs) {
		/* second, apply any patches that the Auditioner has in its memory
		 * ...this handles the case where the user chose patches for a file that itself lacked patch-settings
		 * (it's possible that the user didn't audition the actual file they dragged in, but this is still the best starting-point we have)
		 * */
		std::shared_ptr<ARDOUR::Auditioner> aud = _box.session().the_auditioner();
		if (aud) {
			for (uint8_t chan = 0; chan < 16; ++chan) {
				if (aud->patch_change (chan).is_set()) {
					_patch_change[chan] = aud->patch_change (chan);
				}
			}
		}

		/* thirdly, apply the patches from the file itself (if it has any) */
		std::shared_ptr<MidiModel> model = smfs->model();
		for (auto const & patch : model->patch_changes()) {
			if (patch->is_set()) {
				int chan = patch->channel();  /* behavior is undefined for SMF's with multiple patch changes. I'm not sure that we care */
				_patch_change[chan] = Evoral::PatchChange<MidiBuffer::TimeType> (0, chan, patch->program(), patch->bank());
			}
		}

		/* finally, store the used_channels so the UI can show patches only for those chans actually used */
		DEBUG_TRACE (DEBUG::MidiTriggers, string_compose ("%1 estimate_midi_patches(), using channels %2\n", name(), smfs->used_channels().to_string().c_str()));
		_used_channels = smfs->used_channels();
	}

	//we've changed some of our internal values; the calling code must call copy_to_ui_state ... ::set_region_in_worker_thread  does it

}

int
MIDITrigger::set_region_in_worker_thread_from_capture (std::shared_ptr<Region> r)
{
	DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1/%2 setting region from worker thread, from capture\n", _box.order(), index()));

	assert (r);

	std::shared_ptr<MidiRegion> mr = std::dynamic_pointer_cast<MidiRegion> (r);

	if (!mr) {
		return -1;
	}

	set_region_internal (r);
	set_name (mr->name());

	/* We do not need to call adjust_bounds() here because the values were
	 * set (and have not changed) when ::captured() was called.
	 */

	_model = mr->model();
	_model->ContentsChanged.connect_same_thread (content_connection, [this] () { if_listening (this, [&] () { model_contents_changed (); }); });

	estimate_midi_patches ();

	/* we've changed some of our internal values; we need to update our queued UIState or they will be lost when UIState is applied */
	copy_to_ui_state ();

	DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1 loaded midi region, span is %2 rlen is  %3\n", name(), data_length, _region->length().beats().str()));

	send_property_change (TriggerBox::all_trigger_props ()); /* with the region come its settings */

	box().RegionCaptured (this);

	return 0;
}

int
MIDITrigger::set_region_in_worker_thread (std::shared_ptr<Region> r)
{
	if (!r) {
		set_region_internal (r);
		content_connection.disconnect ();
		RTMidiBufferBeats* old = rt_midibuffer.exchange (nullptr);
		delete old;
		_model.reset ();
		set_name ("");
		send_property_change (TriggerBox::all_trigger_props ()); /* with the region come its settings */
		return 0;
	}

	std::shared_ptr<MidiRegion> mr = std::dynamic_pointer_cast<MidiRegion> (r);

	if (!mr) {
		return -1;
	}

	set_region_internal (r);
	set_name (mr->name());

	_model = mr->model();
	_model->ContentsChanged.connect_same_thread (content_connection, [this] () { if_listening (this, [&] () { model_contents_changed (); }); });

	_play_start = _region->start().beats ();
	_play_end = _region->start().beats () + _region->length().beats();
	_loop_start = _play_start;
	_loop_end = _play_end;
	data_length = _play_end - _play_start;
	{
		const Temporal::Beats b (_play_end - _play_start);
		_follow_length = Temporal::BBT_Offset (0, b.get_beats(), b.get_ticks());
	}

	model_contents_changed ();

	/* bounds will be reset when pending request is swapped in from RT thread */

	estimate_midi_patches ();

	/* we've changed some of our internal values; we need to update our queued UIState or they will be lost when UIState is applied */
	copy_to_ui_state ();

	DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1 loaded midi region, span is %2\n", name(), data_length));

	send_property_change (TriggerBox::all_trigger_props ()); /* with the region come its settings */

	return 0;
}

void
MIDITrigger::retrigger ()
{
	Trigger::retrigger ();

	update_properties ();

	/* XXX need to deal with bar offsets */
	iter = first_event_index;
	last_event_beats = Temporal::Beats();
	last_event_samples = 0;
	DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1 retriggered to start, ts = %2\n", _index, transition_beats));
}

void
MIDITrigger::loop_wrapped (samplecnt_t samples, Temporal::Beats const & beats)
{
	Trigger::loop_wrapped (samples, beats);
	final_beat -= beats;
}

Trigger::PendingSwap*
MIDITrigger::pending_factory () const
{
	return new MIDIPendingSwap;
}

int
MIDITrigger::load_pending_data (PendingSwap& ps)
{
	MIDIPendingSwap* mps (dynamic_cast<MIDIPendingSwap*> (&ps));
	assert (mps);
	assert (mps->rt_midibuffer);
	_model->render (_model->read_lock(), *mps->rt_midibuffer);
	return 0;
}

MIDITrigger::MIDIPendingSwap::MIDIPendingSwap ()
	: rt_midibuffer (new RTMidiBufferBeats)
{
}

void
MIDITrigger::model_contents_changed ()
{
	MIDIPendingSwap* pending = new MIDIPendingSwap;

	pending->play_start = _play_start;
	pending->play_end = _play_end;
	pending->loop_start = _loop_start;
	pending->loop_end = _loop_end;
	pending->length = data_length;

	_model->render (_model->read_lock(), *pending->rt_midibuffer);

	/* And set it. RT thread will find this and do what needs to be done */

	DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1/%2 pushed pending swap @ %3 for model contents change\n", _box.order(), index(), pending));
	push_pending_swap (pending);
}

template<bool in_process_context>
pframes_t
MIDITrigger::midi_run (BufferSet& bufs, samplepos_t start_sample, samplepos_t end_sample,
                       Temporal::Beats const & start_beats, Temporal::Beats const & end_beats,
                       pframes_t nframes, pframes_t dest_offset, double bpm, pframes_t& quantize_offset)
{
	/* We can get here if our Triggerbox is in an inactive track, and some
	   transport operations (load, stop) are called. That's OK, but the
	   route must be inactive. A null rt_midibuffer value in any condition
	   is a coding error.
	*/

	quantize_offset = 0;

	if (!rt_midibuffer) {

		if (!_region) {
			/* Artesa: cleared after it was launched. If it stays, no other one can start */
			shutdown (bufs, dest_offset);
			return nframes;
		}

		Route* rt = static_cast<Route*> (box().owner());

		if (!rt || !rt->active()) {
			return nframes;
		}

		assert (false);
	}

	MidiBuffer* mb (in_process_context? &bufs.get_midi (0) : nullptr);
	typedef Evoral::Event<MidiModel::TimeType> MidiEvent;
	/* no region yet: just recorded, and still being written */
	const timepos_t region_start_time = _region ? _region->start() : timepos_t (_play_start);
	const Temporal::Beats region_start = region_start_time.beats();
	Temporal::TempoMap::SharedPtr tmap (Temporal::TempoMap::use());

	last_event_samples = end_sample;

	/* see if we're going to start or stop or retrigger in this run() call */
	quantize_offset = 0;
	maybe_compute_next_transition (start_sample, start_beats, end_beats, nframes, quantize_offset);
	const pframes_t orig_nframes = nframes;
	RTMidiBufferBeats* rtmb (rt_midibuffer.load());

	DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1 after checking for transition, state = %2 iter @ %3 total %4\n", name(), enum_2_string (_state), iter, rtmb->size()));

	switch (_state) {
	case Stopped:
	case WaitingToStart:
		return nframes;
	case Running:
	case WaitingToStop:
	case WaitingToSwitch:
	case WaitingForRetrigger:
	case Stopping:
		break;
	}

	/* Artesa: a pass can start a tick before this buffer, by rounding */
	const Temporal::Beats from_beats = (transition_beats < start_beats && (start_beats - transition_beats).to_ticks () <= 2) ? transition_beats : start_beats;
	Temporal::Beats last_event_timeline_beats = final_beat; /* will indicate "done" if there is nothing to do */

	while (iter < rtmb->size() && !_playout) {

		RTMidiBufferBeats::Item const & item ((*rtmb)[iter]);
		DEBUG_TRACE (DEBUG::TriggerStop, string_compose ("Looking at event #%1 transition @ %2 was %3 rs %4\n",  iter, item.timestamp, transition_beats, region_start));

		/* Event times are in beats, relative to start of source
		 * file. We need to conv+ert to region-relative time, and then
		 * a session timeline time, which is defined by the time at
		 * which we last transitioned (in this case, to being active)
		 */

		Temporal::Beats maybe_last_event_timeline_beats = transition_beats + (item.timestamp - region_start);

		/* check that the event is within the bounds for this run() call */

		if (maybe_last_event_timeline_beats < from_beats) {
			DEBUG_TRACE (DEBUG::TriggerStop, string_compose ("out1, mletb = %1 start @ %2, from tb %3 rs %4\n", maybe_last_event_timeline_beats, start_beats.str(), transition_beats.str(), region_start.str()));
			++iter;
			continue;
		}

		if (iter >= last_event_index) {
			iter = rtmb->size();
			DEBUG_TRACE (DEBUG::TriggerStop, "out2\n");
			break;
		}

		if (maybe_last_event_timeline_beats > final_beat) {
			iter = rtmb->size();
			DEBUG_TRACE (DEBUG::TriggerStop, "out3\n");
			break;
		}

		if (maybe_last_event_timeline_beats == final_beat) {
			/* Artesa: notes that end with the clip do, but one that starts
			 * there is not part of it */
			uint32_t sz;
			uint8_t const * b = rtmb->bytes (item, sz);
			if ((b[0] & 0xf0) == MIDI_CMD_NOTE_ON && sz > 2 && b[2] > 0) {
				++iter;
				continue;
			}
		}

		if (_state == Stopping && maybe_last_event_timeline_beats >= stop_beats) {
			break;
		}

		if (maybe_last_event_timeline_beats >= end_beats) {
			DEBUG_TRACE (DEBUG::TriggerStop, string_compose ("out4, mletb = %1 start @ %2, from tb %3 rs %4\n", maybe_last_event_timeline_beats, end_beats.str(), transition_beats.str(), region_start.str()));
			break;
		}

		/* Now get the sample position of the event, on the timeline */

		const samplepos_t timeline_samples = tmap->sample_at (maybe_last_event_timeline_beats);

		DEBUG_TRACE (DEBUG::TriggerStop, string_compose ("Plays at %1\n", timeline_samples));

		uint32_t evsize;
		uint8_t const * buf = rtmb->bytes (item, evsize);

		/* Artesa: change a copy: the buffer is played again on the next pass, and
		 * the notes that we track have to be the ones that we send */
		uint8_t msg[3];
		if (evsize <= sizeof (msg)) {
			memcpy (msg, buf, evsize);
			buf = msg;
		}
		const int chn = buf[0] & 0xf;
		if (_state == Stopping && evsize == 3 && (msg[0] & 0xf0) == MIDI_CMD_NOTE_ON && msg[2] > 0 && timeline_samples + 1 >= stop_samples) {
			/* it would begin where all notes are ended, and stay on */
			++iter;
			continue;
		}

		if (_channel_map[chn] >= 0 && evsize <= sizeof (msg)) {
			msg[0] = (msg[0] & 0xf0) | (_channel_map[chn] & 0xf);
		}

		if (in_process_context) { /* compile-time const expr */

			/* Now we have to convert to a position within the buffer we
			 * are writing to.
			 */
			samplepos_t buffer_samples;

			/* HACK time: in the argument list, we have

			   start_sample, end_sample: computed from Session::process()
			   adjusted by latency

			   start_beats, end_beats: computed from the above two
			   sample values, using the tempo map.

			   When we compute the buffer/sample offset for event, we are
			   converting from beats to samples, the opposite direction of
			   the computation of start/end_beats from
			   start/end_sample.

			   These conversions are not reversible (the precision
			   of audio time exceeds that of music time). As a
			   result, we may end up in a situation where the beat
			   position of the event confirms that it is to be
			   delivered within this ::run() call, but the sample
			   value says that it was to be delivered in the
			   previous call. As an example, given some tempo map
			   parameters, start_sample 6160 converts to 0:536, but
			   event time 0:536 converts to 6156 (earlier by 4
			   samples).

			   We consider the beat position to be "more canonical"
			   than the sample position, and so if this happens,
			   treat the event as occuring at start_sample, not
			   before it.

			   Note that before this test, we've already
			   established that the event time in beats is within range.
			*/


			if (timeline_samples < start_sample) {
				buffer_samples = dest_offset;
			} else {

				/* (timeline_samples - start_sample) gives us the
				 * sample offset from the start of our run() call. But
				 * since we may be executing after another trigger in
				 * the same process() cycle, we must take dest_offset
				 * into account to get an actual buffer position.
				 */

				buffer_samples = (timeline_samples - start_sample) + dest_offset;
			}

			assert (buffer_samples >= 0);

			Evoral::Event<MidiBuffer::TimeType> ev (Evoral::MIDI_EVENT, buffer_samples, evsize, const_cast<uint8_t*>(buf), false);
			const gain_t level = _gain * velocity_level ();

			if (level != 1.0f && ev.is_note_on() && msg[2] > 0) {
				/* velocity 0 would be a note off */
				ev.scale_velocity (level);
				if (level > 0 && msg[2] == 0) {
					msg[2] = 1;
				}
			}

			if (ev.is_pgm_change() || (ev.is_cc() && ((ev.cc_number() == MIDI_CTL_LSB_BANK) || (ev.cc_number() == MIDI_CTL_MSB_BANK)))) {
				if (!allow_patch_changes ()) {
					/* do not send ANY patch or bank messages, just skip them */
					DEBUG_TRACE (DEBUG::MidiTriggers, string_compose ("Ignoring patch change on chn:%1\n", (uint32_t) _patch_change[chn].channel()));
					++iter;
					continue;
				} else if ( _patch_change[chn].is_set() ) {
					/* from this context we don't know if a pgm message in the midi buffer is from the file or from triggerbox */
					/* so when a bank or pgm message is recognized, just replace it with the desired patch */
					DEBUG_TRACE (DEBUG::MidiTriggers, string_compose ("Replacing patch change c:%1 b:%2 p:%3\n", (uint32_t) _patch_change[chn].channel(), (uint32_t) _patch_change[chn].bank(), (uint32_t) _patch_change[chn].program()));
					if (ev.is_cc() && (ev.cc_number() == MIDI_CTL_MSB_BANK)) {
						ev.set_cc_value(_patch_change[chn].bank_msb());
					} else if (ev.is_cc() && (ev.cc_number() == MIDI_CTL_LSB_BANK)) {
						ev.set_cc_value(_patch_change[chn].bank_lsb());
					} else if (ev.is_pgm_change()) {
						ev.set_pgm_number(_patch_change[chn].program());
					}
				}
			}

			DEBUG_TRACE (DEBUG::Triggers, string_compose ("given et %1 TS %7 rs %8 ts %2 bs %3 ss %4 do %5, inserting %6\n", maybe_last_event_timeline_beats, timeline_samples, buffer_samples, start_sample, dest_offset, ev, transition_beats, region_start));
			mb->insert_event (ev);
		}

		_box.tracker->track (buf);

		last_event_beats = item.timestamp;
		last_event_timeline_beats = maybe_last_event_timeline_beats;

		++iter;
	}


	if (in_process_context && _state == Stopping) { /* first clause is a compile-time constexpr */
		DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1 was stopping, now stopped, resolving notes @ %2\n", index(), nframes-1));
		_box.tracker->resolve_notes (*mb, dest_offset + (nframes ? nframes - 1 : 0));
	}

	if (iter >= rtmb->size()) {

		/* We reached the end */

		DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1 reached end, leb %2 les %3 fb %4 dl %5\n", index(), last_event_timeline_beats, last_event_samples, final_beat, data_length));

		/* "final_beat" is an inclusive end of the trigger, not
		 * exclusive, so we must use <= here. That is, any last event
		 * (remember, iter == rt_midibuffer->size() here, so we have already read
		 * through the entire RTMidiBuffer) that is up to AND INCLUDING
		 * final_beat counts as "haven't reached the end".
		 */

		if (last_event_timeline_beats <= final_beat) {

			DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1 entering playout because ... leb %2 <= fb %3\n", index(), last_event_timeline_beats, final_beat));

			_playout = true;

			if (final_beat > end_beats) {
				/* no more events to come before final_beat,
				 * and that is beyond the end of this ::run()
				 * call. Not finished with playout yet, but
				 * all frames covered.
				 */
				nframes = 0;
				DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1 not done with playout, all frames covered\n", index()));
			} else {
				/* finishing up playout */
				samplepos_t final_process_index = tmap->sample_at (timepos_t (final_beat));

				/* Artesa: by rounding, the end can be a few samples before this
				 * buffer. Then none of it is ours, not all of it: that made
				 * the loop slip by a buffer now and then */
				nframes = orig_nframes - std::max<samplecnt_t> (0, std::min<samplecnt_t> (orig_nframes, final_process_index - start_sample));
				_loop_cnt++;
				_state = Stopped;
				DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1 playout done, nf = %2 fb %3 fs %4 %5 LC %6\n", index(), nframes, final_beat, final_process_index, start_sample, _loop_cnt));
			}

		} else {

			const samplepos_t final_process_index = tmap->sample_at (timepos_t (final_beat));
			nframes = orig_nframes - std::max<samplecnt_t> (0, std::min<samplecnt_t> (orig_nframes, final_process_index - start_sample));
			_loop_cnt++;
			_state = Stopped;
			DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1 reached final event, now stopped, nf = %2 fb %3 fs %4 %5 LC %6\n", index(), nframes, final_beat, final_process_index, start_sample, _loop_cnt));
		}

	} else {
		/* we didn't reach the end of the MIDI data, ergo we covered
		   the entire timespan passed into us.
		*/
		DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1 did not reach end, nframes left at %2, next event is %3\n", index(), nframes, iter));
		nframes = 0;
	}

	/* tempo map changes could lead to nframes > orig_nframes */

	const samplecnt_t covered_frames = nframes > orig_nframes ? orig_nframes : orig_nframes - nframes;

	if (_state == Stopped || _state == Stopping) {
		when_stopped_during_run (bufs, (dest_offset + covered_frames) ? (dest_offset + covered_frames - 1) : 0);
	}

	process_index += covered_frames;

	return covered_frames;
}

/**************/

void
Trigger::make_property_quarks ()
{
	/* Artesa: these only tell about changes, but without an ID of their own they are all the same
	 * one: a new tempo looked like a new region, and emptied the clip editor */
	Properties::tempo_meter.property_id = g_quark_from_static_string (X_("trigger-tempo-meter"));
	Properties::patch_change.property_id = g_quark_from_static_string (X_("trigger-patch-change"));
	Properties::channel_map.property_id = g_quark_from_static_string (X_("trigger-channel-map"));
	Properties::used_channels.property_id = g_quark_from_static_string (X_("trigger-used-channels"));
	Properties::region.property_id = g_quark_from_static_string (X_("trigger-region"));

	Properties::running.property_id = g_quark_from_static_string (X_("running"));
	DEBUG_TRACE (DEBUG::Properties, string_compose ("quark for running = %1\n", Properties::running.property_id));
	Properties::follow_count.property_id = g_quark_from_static_string (X_("follow-count"));
	DEBUG_TRACE (DEBUG::Properties, string_compose ("quark for follow_count = %1\n", Properties::follow_count.property_id));
	Properties::use_follow_length.property_id = g_quark_from_static_string (X_("use-follow-length"));
	DEBUG_TRACE (DEBUG::Properties, string_compose ("quark for use_follow_length = %1\n", Properties::use_follow_length.property_id));
	Properties::follow_length.property_id = g_quark_from_static_string (X_("follow-length"));
	DEBUG_TRACE (DEBUG::Properties, string_compose ("quark for follow_length = %1\n", Properties::follow_length.property_id));
	Properties::capture_duration.property_id = g_quark_from_static_string (X_("capture-duration"));
	DEBUG_TRACE (DEBUG::Properties, string_compose ("quark for capture_duration = %1\n", Properties::capture_duration.property_id));
	Properties::legato.property_id = g_quark_from_static_string (X_("legato"));
	DEBUG_TRACE (DEBUG::Properties, string_compose ("quark for legato = %1\n", Properties::legato.property_id));
	Properties::velocity_effect.property_id = g_quark_from_static_string (X_("velocity-effect"));
	DEBUG_TRACE (DEBUG::Properties, string_compose ("quark for velocity_effect = %1\n", Properties::velocity_effect.property_id));
	Properties::follow_action_probability.property_id = g_quark_from_static_string (X_("follow-action-probability"));
	DEBUG_TRACE (DEBUG::Properties, string_compose ("quark for follow_action_probability = %1\n", Properties::follow_action_probability.property_id));
	Properties::quantization.property_id = g_quark_from_static_string (X_("quantization"));
	DEBUG_TRACE (DEBUG::Properties, string_compose ("quark for quantization = %1\n", Properties::quantization.property_id));
	Properties::launch_style.property_id = g_quark_from_static_string (X_("launch-style"));
	DEBUG_TRACE (DEBUG::Properties, string_compose ("quark for quantization = %1\n", Properties::launch_style.property_id));
	Properties::follow_action0.property_id = g_quark_from_static_string (X_("follow-action-0"));
	DEBUG_TRACE (DEBUG::Properties, string_compose ("quark for follow-action-0 = %1\n", Properties::follow_action0.property_id));
	Properties::follow_action1.property_id = g_quark_from_static_string (X_("follow-action-1"));
	DEBUG_TRACE (DEBUG::Properties, string_compose ("quark for follow-action-1 = %1\n", Properties::follow_action1.property_id));
	Properties::gain.property_id = g_quark_from_static_string (X_("gain"));
	DEBUG_TRACE (DEBUG::Properties, string_compose ("quark for gain = %1\n", Properties::gain.property_id));
	Properties::stretchable.property_id = g_quark_from_static_string (X_("stretchable"));
	DEBUG_TRACE (DEBUG::Properties, string_compose ("quark for stretchable = %1\n", Properties::stretchable.property_id));
	Properties::cue_isolated.property_id = g_quark_from_static_string (X_("cue_isolated"));
	DEBUG_TRACE (DEBUG::Properties, string_compose ("quark for cue_isolated = %1\n", Properties::cue_isolated.property_id));
	Properties::allow_patch_changes.property_id = g_quark_from_static_string (X_("allow_patch_changes"));
	DEBUG_TRACE (DEBUG::Properties, string_compose ("quark for allow_patch_changes = %1\n", Properties::allow_patch_changes.property_id));
	Properties::stretch_mode.property_id = g_quark_from_static_string (X_("stretch_mode"));
	DEBUG_TRACE (DEBUG::Properties, string_compose ("quark for stretch_mode = %1\n", Properties::stretch_mode.property_id));
	Properties::patch_change.property_id = g_quark_from_static_string (X_("patch_change"));
	DEBUG_TRACE (DEBUG::Properties, string_compose ("quark for patch_change = %1\n", Properties::patch_change.property_id));
	Properties::channel_map.property_id = g_quark_from_static_string (X_("channel_map"));
	DEBUG_TRACE (DEBUG::Properties, string_compose ("quark for channel_map = %1\n", Properties::channel_map.property_id));
	Properties::currently_playing.property_id = g_quark_from_static_string (X_("currently_playing"));
	DEBUG_TRACE (DEBUG::Properties, string_compose ("quark for currently_playing = %1\n", Properties::currently_playing.property_id));
	Properties::queued.property_id = g_quark_from_static_string (X_("queued"));
	DEBUG_TRACE (DEBUG::Properties, string_compose ("quark for queued = %1\n", Properties::queued.property_id));
}

SlotArmInfo::SlotArmInfo ()
	: slot (nullptr)
	, extra (0)
	, limit_samples (0)
	, complete (false)
	, rolling (false)
	, pre_start_samples (0)
	, start_samples (0)
	, end_samples (0)
	, captured (0)
	, next_sample (-1)
	, off_grid (false)
	, played_ahead (false)
	, midi_buf (nullptr)
	, stretcher (nullptr)
{
}

SlotArmInfo::~SlotArmInfo()
{
	delete midi_buf;
	delete stretcher;
}

void
SlotArmInfo::reset (Trigger& s)
{
	slot = &s;
	delete midi_buf;
	midi_buf = nullptr;
	delete stretcher;
	stretcher = nullptr;
	count_in_beats = Temporal::Beats ();
	pre_start_beats = Temporal::Beats ();
	pre_start_samples = 0;
	start_samples = 0;
	end_samples = 0;
	start_beats = Temporal::Beats();
	end_beats = Temporal::Beats();
	captured = 0;
	next_sample = -1;
	off_grid = false;
	played_ahead = false;
	duration = Temporal::BBT_Offset ();
	extra = 0;
	limit_samples = 0;
	complete = false;
	rolling = false;
}

bool
SlotArmInfo::extent (samplecnt_t total, samplecnt_t latency, samplecnt_t& front, samplecnt_t& len) const
{
	front = std::max<samplecnt_t> (0, start_samples - pre_start_samples) + latency;
	len   = total - front;

	if (complete) {
		/* exactly what was asked for: a loop that is longer by the latency
		 * comes later in each pass */
		len = std::min<samplecnt_t> (len, end_samples - extra - start_samples);
	}

	return len > 0;
}

void
SlotArmInfo::extent_in_beats (samplecnt_t latency, Temporal::Beats& first, Temporal::Beats& len) const
{
	/* in a transport loop the start can be before zero, where there is no tempo map. Only
	 * the distances count */

	Temporal::TempoMap::SharedPtr tmap (Temporal::TempoMap::use());

	const samplepos_t     bs  = std::max<samplepos_t> (0, std::max (start_samples, pre_start_samples));
	const Temporal::Beats lat = latency ? tmap->quarters_at_sample (bs + latency) - tmap->quarters_at_sample (bs) : Temporal::Beats ();
	const Temporal::Beats b   = std::max (start_beats, pre_start_beats);

	first = b + lat - pre_start_beats;

	if (complete) {
		len = end_beats - b;
	} else {
		len = tmap->quarters_at_sample (std::max<samplepos_t> (0, pre_start_samples + captured)) - b - lat;
	}
}

void
SlotArmInfo::moved_back (samplecnt_t samples, Temporal::Beats const & beats)
{
	start_samples -= samples;
	pre_start_samples -= samples;
	if (end_samples) {
		end_samples -= samples;
	}
	if (limit_samples) {
		limit_samples -= samples;
	}
	beats_moved (Temporal::Beats () - beats);
}

void
SlotArmInfo::beats_moved (Temporal::Beats const & beats)
{
	start_beats += beats;
	pre_start_beats += beats;
	end_beats += beats;
}


Temporal::BBT_Offset TriggerBox::_assumed_trigger_duration (4, 0, 0);
TriggerBox::TriggerMidiMapMode TriggerBox::_midi_map_mode (TriggerBox::Custom);
int TriggerBox::_first_midi_note = 60;
std::atomic<int> TriggerBox::active_trigger_boxes (0);
TriggerBoxThread* TriggerBox::worker = 0;
CueRecords TriggerBox::cue_records (256);
uint32_t TriggerBox::_cue_serial = 0;
std::atomic<bool> TriggerBox::_cue_recording (false);
PBD::Signal<void()> TriggerBox::CueRecordingChanged;
ClipRecords TriggerBox::clip_records (8192);
std::atomic<bool> TriggerBox::_clip_recording (false);
PBD::Signal<void()> TriggerBox::ClipRecordingChanged;
PBD::Signal<void(Trigger const *)> TriggerBox::RegionCaptured;
PBD::Signal<void(Temporal::Beats)> TriggerBox::CountIn;
bool TriggerBox::roll_requested = false;
bool TriggerBox::_learning = false;
TriggerBox::CustomMidiMap TriggerBox::_custom_midi_map;
std::pair<int,int> TriggerBox::learning_for;
PBD::Signal<void()> TriggerBox::TriggerMIDILearned;

std::shared_ptr<MIDI::Parser> TriggerBox::input_parser;
PBD::ScopedConnectionList TriggerBox::static_connections;
PBD::ScopedConnection TriggerBox::midi_input_connection;
std::shared_ptr<MidiPort> TriggerBox::current_input;
PBD::Signal<void(PBD::PropertyChange,int)> TriggerBox::TriggerBoxPropertyChange;
PBD::Mutex TriggerBox::_bindings_mutex;

typedef std::map <std::shared_ptr<Region>, std::shared_ptr<Trigger::UIState>> RegionStateMap;
RegionStateMap enqueued_state_map;

void
TriggerBox::init ()
{
	worker = new TriggerBoxThread;
	TriggerBoxThread::init_request_pool ();
	init_pool ();
}

void
TriggerBox::static_init (Session & s)
{
	input_parser = std::shared_ptr<MIDI::Parser>(new MIDI::Parser); /* leak */
	Config->ParameterChanged.connect_same_thread (static_connections, std::bind (&TriggerBox::static_parameter_changed, _1));
	input_parser->any.connect_same_thread (midi_input_connection, std::bind (&TriggerBox::midi_input_handler, _1, _2, _3, _4));
	std::dynamic_pointer_cast<MidiPort> (s.trigger_input_port())->set_trace (input_parser);
	std::string const& dtip (Config->get_default_trigger_input_port());
	if (!dtip.empty () && s.engine().get_port_by_name (dtip)) {
		s.trigger_input_port()->connect (dtip);
	}
}

void
TriggerBox::send_property_change (PBD::PropertyChange pc)
{
	PropertyChanged (pc);
	TriggerBoxPropertyChange (pc, _order);
}

TriggerBox::TriggerBox (Session& s, DataType dt)
	: Processor (s, _("TriggerBox"), Temporal::TimeDomainProvider (Temporal::BeatTime))
	, tracker (dt == DataType::MIDI ? new MidiStateTracker : nullptr)
	, _data_type (dt)
	, _order (-1)
	, explicit_queue (64)
	, _currently_playing (0)
	, _stop_all (false)
	, _active_scene (-1)
	, _active_slots (0)
	, _locate_armed (false)
	, _cancel_locate_armed (false)
	, _ffwd_next (-1)
	, _cue_seen (_cue_serial)
	, _legato_at (-1)
	, _cycle_end_sample (-1)
	, _fast_forwarding (false)
	, _record_state (Disabled)
	, requests (1024)
	, _arm_info (nullptr)
	, _gui_feed_fifo (std::min<size_t> (64000, std::max<size_t> (s.sample_rate() / 10, 2 * AudioEngine::instance()->raw_buffer_size (DataType::MIDI))))
{
	_clip_rec_slot    = -1;
	_clip_rec_trigger = 0;
	set_display_to_user (false);

	/* default number of possible triggers. call ::add_trigger() to increase */

	if (_data_type == DataType::AUDIO) {
		for (uint32_t n = 0; n < TriggerBox::default_triggers_per_box; ++n) {
			all_triggers.push_back (std::make_shared<AudioTrigger> (n, *this));
		}
	} else {
		for (uint32_t n = 0; n < TriggerBox::default_triggers_per_box; ++n) {
			all_triggers.push_back (std::make_shared<MIDITrigger> (n, *this));
		}
	}

	while (pending.size() < all_triggers.size()) {
		pending.push_back (std::atomic<Trigger*>(0));
	}

	Config->ParameterChanged.connect_same_thread (*this, std::bind (&TriggerBox::parameter_changed, this, _1));
	_session.config.ParameterChanged.connect_same_thread (*this, std::bind (&TriggerBox::parameter_changed, this, _1));
}

void
TriggerBox::arm_from_another_thread (Trigger& slot, samplepos_t now, uint32_t chans, Temporal::BBT_Offset const & duration)
{

	SlotArmInfo* ai = &_the_arm_info;

	if (_arm_info.load ()) {
		/* Artesa: another slot was armed, and waits for the transport. The process thread can be
		 * looking at this right now */
		PBD::Mutex::Lock lm (AudioEngine::instance()->process_lock ());
		_arm_info = nullptr;
	}

	/* Delete any dangling RTMidiBuffer and Stretcher from previous capture
	 * passes
	 */

	_requests.finish_recording = false;

	ai->reset (slot);
	setup_arm_info_bounds (*ai, now, slot, duration);

	if (_data_type == DataType::MIDI) {
		ai->midi_buf = new RTMidiBufferBeats;
		ai->midi_buf->resize (Config->get_max_midi_clip_size());
	} else {
		/* Artesa: what was asked for has to fit, with the count-in */
		samplecnt_t cnt = round (_session.sample_rate() * Config->get_max_audio_clip_duration());
		if (ai->end_samples) {
			cnt = std::max<samplecnt_t> (cnt, ai->end_samples - now + 4 * _session.sample_rate());
		}
		ai->audio_buf.alloc (cnt, chans);
		compute_capture_limit (*ai, now);
		AudioTrigger* at = dynamic_cast<AudioTrigger*> (&slot);
		assert (at);
		ai->stretcher = at->alloc_stretcher ();
	}

	ai->captured = 0;

	_arm_info = ai;
}

/** Artesa: recording until stopped ends with the last bar that fits in the buffer */
samplecnt_t
TriggerBox::capture_latency () const
{
	/* Artesa: how much later what sounds together with us is captured */
	return static_cast<Track*> (_owner)->alignment_style() == ExistingMaterial ? _capture_offset + _playback_offset : 0;
}

void
TriggerBox::play_ahead (SlotArmInfo& ai, BufferSet& bufs, samplepos_t start_sample, samplepos_t end_sample, pframes_t offset)
{
	const samplepos_t end = ai.end_samples - ai.extra;

	if (!ai.end_samples || !ai.extra || ai.off_grid || end_sample <= end) {
		return;
	}

	if (!ai.played_ahead && (_currently_playing || explicit_queue.read_space ())) {
		/* there is another one to end first */
		return;
	}

	const samplecnt_t latency = capture_latency ();
	const samplecnt_t front   = std::max<samplecnt_t> (0, ai.start_samples - ai.pre_start_samples) + latency;
	const samplecnt_t len     = end - std::max (ai.start_samples, ai.pre_start_samples);
	const samplepos_t from    = std::max (start_sample, end);
	const samplecnt_t pos     = from - end;
	const samplecnt_t n       = std::min<samplecnt_t> (end_sample - from, len - pos);

	if (n <= 0) {
		return;
	}

	offset += from - start_sample;

	if (_data_type == DataType::AUDIO) {

		if (front + pos + n > ai.audio_buf.raw_length ()) {
			return;
		}

		const samplecnt_t fade  = std::min (_session.sample_rate() / 1000, len / 2);
		const gain_t      level = ai.slot->gain () * ai.slot->velocity_level ();

		for (uint32_t chn = 0; chn < bufs.count().n_audio(); ++chn) {
			Sample const * src = ai.audio_buf.raw_audio_data (chn % ai.audio_buf.n_channels ()) + front + pos;
			Sample*        dst = bufs.get_audio (chn).data (offset);
			for (samplecnt_t i = 0; i < n; ++i) {
				dst[i] += src[i] * level * (pos + i < fade ? (pos + i) / (float) fade : 1.f);
			}
		}

	} else if (bufs.count().n_midi()) {

		Temporal::TempoMap::SharedPtr tmap (Temporal::TempoMap::use());
		Temporal::Beats first;
		Temporal::Beats ignored;

		ai.extent_in_beats (latency, first, ignored);

		if (!ai.played_ahead) {
			ai.midi_buf->hold_notes_over (first);
		}

		const Temporal::Beats zero  = tmap->quarters_at_sample (end) - first;
		const gain_t          level = ai.slot->gain () * ai.slot->velocity_level ();

		for (size_t i = 0; i < ai.midi_buf->size (); ++i) {
			RTMidiBufferBeats::Item const & item ((*ai.midi_buf)[i]);
			if (item.timestamp < first) {
				continue;
			}
			const samplepos_t when = std::max (end, tmap->sample_at (zero + item.timestamp));
			if (when < from) {
				continue;
			}
			if (when >= from + n) {
				break;
			}
			uint32_t        sz;
			uint8_t const * b = ai.midi_buf->bytes (item, sz);
			if (sz != 3 || ((b[0] & 0xf0) != MIDI_CMD_NOTE_ON && (b[0] & 0xf0) != MIDI_CMD_NOTE_OFF)) {
				continue;
			}
			uint8_t msg[3] = { b[0], b[1], b[2] };
			if ((msg[0] & 0xf0) == MIDI_CMD_NOTE_ON && msg[2] > 0) {
				msg[2] = std::max (1, std::min (127, (int) lrintf (msg[2] * level)));
			}
			bufs.get_midi (0).insert_event (Evoral::Event<MidiBuffer::TimeType> (Evoral::MIDI_EVENT, offset + (when - from), sz, msg, false));
			tracker->track (msg);
		}
	}

	ai.played_ahead = true;
}

void
TriggerBox::compute_capture_limit (SlotArmInfo& ai, samplepos_t now)
{
	ai.limit_samples = 0;

	if (_data_type != DataType::AUDIO || ai.end_samples) {
		return;
	}

	Temporal::TempoMap::SharedPtr tmap (Temporal::TempoMap::use());
	const samplepos_t last = now + ai.audio_buf.size_allocated() - _capture_offset - _playback_offset - _session.sample_rate() / 2;
	Temporal::BBT_Argument bbt (tmap->bbt_at (ai.start_beats));

	while (true) {
		bbt = tmap->bbt_walk (bbt, Temporal::BBT_Offset (1, 0, 0));
		const samplepos_t s = tmap->sample_at (bbt);
		if (s > last) {
			break;
		}
		ai.limit_samples = s;
	}
}

void
TriggerBox::setup_arm_info_bounds (SlotArmInfo& ai, samplepos_t now, Trigger& slot, Temporal::BBT_Offset const & duration)
{
	using namespace Temporal;

	Beats start_b;
	Beats end_b;
	BBT_Argument t_bbt;
	Beats t_beats;
	samplepos_t t_samples;
	TempoMap::SharedPtr tmap (TempoMap::use());
	Beats now_beats = tmap->quarters_at (timepos_t (now));
	Meter const & m (tmap->meter_at (now));

	slot.compute_quantized_transition (now, now_beats, std::numeric_limits<Beats>::max(),
	                                   t_bbt, t_beats, t_samples, tmap, slot.quantization(), Temporal::Beats::beats (2 * m.divisions_per_bar()));


	ai.start_samples = t_samples;
	ai.start_beats = t_beats;
	ai.end_samples = 0;
	ai.extra = 0;
	ai.duration = duration;

	if (duration == Trigger::until_stopped ()) {

		/* Artesa: keep that, this is called again after a locate */

	} else if (duration == Temporal::BBT_Offset()) {

		/* not given, use slot's capture_duration */

		if (slot.capture_duration() != Temporal::BBT_Offset()) {
			timepos_t sb (ai.start_beats);
			sb += slot.capture_duration();
			ai.end_beats = sb.beats ();
			ai.end_samples = timepos_t (ai.end_beats).samples();
		}
	} else {
		/* explicitly given in this call to arm() so use it */
		timepos_t sb (ai.start_beats);
		sb += duration;
		ai.end_beats = sb.beats ();
		ai.end_samples = timepos_t (ai.end_beats).samples();
	}
	if (ai.end_samples) {
		/* Always record slightly more than we need to allow for alignment adjustment */
		ai.extra = _capture_offset + _playback_offset;
		ai.end_samples += ai.extra;
	}

	ReCountIn (&slot); /* EMIT SIGNAL */
}

void
TriggerBox::disarm_all ()
{
	for (auto & t : all_triggers) {
		t->disarm ();
	}
}

void
TriggerBox::disarm ()
{
	/* This must be called as an alternative to ::finish_recording() */

	_arm_info = nullptr;
}

void
TriggerBox::do_finish_recording (bool rolling, bool complete)
{
	SlotArmInfo* ai = _arm_info.load();
	assert (ai);

	ai->rolling = rolling;
	ai->complete = complete;

	/* This transfers responsibility for the SlotArmInfo object to the
	   trigger
	*/
	ai->slot->captured (*ai);
	_arm_info = nullptr;
	update_active_slots ();

	/* XXX this should likely be dependent on what the post-record action is */

	_record_state = Disabled;
	RecEnableChanged (); /* EMIT SIGNAL */
}

void
TriggerBox::maybe_capture (BufferSet& bufs, samplepos_t start_sample, samplepos_t end_sample, double speed, pframes_t nframes, pframes_t offset)
{
	using namespace Temporal;

	SlotArmInfo* ai = _arm_info.load();

	if (!ai) {
		return;
	}

	bool reached_end = false;
	bool full = false;

	if (_requests.finish_recording.exchange (false)) {
		do_finish_recording (speed > 0., false);
		return;
	}

	if (bufs.count().n_midi() && _record_state != Recording) {
		/* Keep track of notes that are turned on before we actually start recording */
		const MidiBuffer& buf = bufs.get_midi (0);
		ai->tracker.track (buf.begin(), buf.end());
	}

	TempoMap::SharedPtr tmap (TempoMap::use());
	Beats now_beats = tmap->quarters_at (timepos_t (start_sample));
	Meter const & m (tmap->meter_at (timepos_t (start_sample)));

	if (speed >= 0. && ai->next_sample >= 0) {

		/* Artesa: did the ground move? */

		Location const * const loop  = _loop_location;
		const samplecnt_t      jump  = start_sample - ai->next_sample;
		const Beats            bjump = now_beats - ai->next_beats;

		if (jump && loop && start_sample == loop->start_sample () && ai->next_sample == loop->end_sample ()) {

			/* the transport loop goes round, and the recording goes on */
			ai->moved_back (-jump, Beats () - bjump);

		} else if (jump || abs (bjump.to_ticks ()) > 2) {

			const bool begun = _record_state == Recording && ai->pre_start_samples + ai->captured > ai->start_samples;

			if (begun && std::abs (jump) > _session.sample_rate () / 2) {
				/* somebody moved the playhead: that was it */
				ai->off_grid = true;
				do_finish_recording (speed > 0., false);
				return;
			}

			/* what was captured so far came right before this */
			ai->pre_start_samples += jump;

			if (begun) {
				/* the tempo before this was changed (or the latency). As many beats as
				 * were asked for, but they do not end where the bars do */
				ai->beats_moved (bjump);
				ai->start_samples += jump;
				ai->off_grid = true;
			} else {
				ai->pre_start_beats += bjump;
				setup_arm_info_bounds (*ai, start_sample, *ai->slot, ai->duration);
				compute_capture_limit (*ai, start_sample);
			}
		}

		/* and where that is, with the tempo there is now */
		if (ai->end_samples) {
			ai->end_samples = tmap->sample_at (ai->end_beats) + ai->extra;
		}
		if (start_sample < ai->start_samples) {
			const samplepos_t s = tmap->sample_at (ai->start_beats);
			if (s > start_sample) {
				ai->start_samples = s;
			}
		}
	}

	if (speed > 0. && _record_state != Recording && start_sample > ai->start_samples) {
		/* we are late: the playhead moved after this was armed. The next time, then */
		setup_arm_info_bounds (*ai, start_sample, *ai->slot, ai->duration);
		compute_capture_limit (*ai, start_sample);
	}

	ai->next_sample = end_sample;
	ai->next_beats  = tmap->quarters_at (timepos_t (end_sample));

	if (!ai->slot->armed()) {
		/* since _arm_info is set, we have been capturing for a slot,
		   but now the slot is no longer armed.
		*/
		if (start_sample < ai->start_samples) {
			/* Artesa: still in the count-in: changed their mind. Nothing to keep */
			_arm_info = nullptr;
			_record_state = Enabled;
			RecEnableChanged (); /* EMIT SIGNAL */
			return;
		}

		/* the slot has been disarmed, so now compute where the end of
		 * recording will be (we are quantizating to the slot's own
		 * quantization setting here). Artesa: that can be before the
		 * end that was asked for at first
		 */
		BBT_Argument t_bbt;
		Beats t_beats;
		samplepos_t t_samples;

		if (ai->slot->compute_quantized_transition (start_sample, now_beats, std::numeric_limits<Beats>::max(),
		                                            t_bbt, t_beats, t_samples, tmap, ai->slot->quantization())) {
			/* Always record slightly more than we need to allow for alignment adjustment */
			const samplecnt_t extra = _capture_offset + _playback_offset;
			if (!ai->end_samples || t_samples + extra < ai->end_samples) {
				ai->end_beats   = t_beats;
				ai->extra       = extra;
				ai->end_samples = t_samples + extra;
			}
		}
	}

	if (speed <= 0.) {
		if (_record_state == Recording) {
			/* We stopped the transport, so just stop immediately (no quantization) */
			if (ai->played_ahead && bufs.count().n_midi()) {
				tracker->resolve_notes (bufs.get_midi (0), offset);
			}
			do_finish_recording (false, false);
		}
		/* we stopped or reversed, but were not recording. Nothing to do here */
		return;
	}

	if (!ai->end_samples && ai->limit_samples && end_sample >= ai->limit_samples) {
		/* Artesa: until stopped, but no more fits */
		ai->end_beats = tmap->quarters_at (timepos_t (ai->limit_samples));
		ai->extra = _capture_offset + _playback_offset;
		ai->end_samples = ai->limit_samples + ai->extra;
	}

	if (ai->end_samples != 0 && (start_sample > ai->end_samples)) {
		if (_record_state == Recording) {
			do_finish_recording (true, true);
		}
		return;
	}

	bool did_start_recording = (_record_state != Recording);

	_record_state = Recording;

	if (did_start_recording) {
		ai->pre_start_samples = start_sample;
		ai->pre_start_beats = now_beats;
	}

	Temporal::Beats count_in_beats = ai->start_beats - now_beats;

	count_in_beats = count_in_beats.round_down_to_beat ();

	if (count_in_beats < Temporal::Beats()) {

		if (ai->count_in_beats > Temporal::Beats()) {
			/* last time was positive, so this is the final countdown */
			count_in_beats = Temporal::Beats::beats (m.divisions_per_bar());
		} else if (count_in_beats > Temporal::Beats::beats (-1)) {
			/* still haven't reached the first beat *after* the
			   start, so do nothing
			*/
			count_in_beats = ai->count_in_beats;
		} else {
			/* we're negative by more than 1 beat, so we're totally
			   done. Tell the UI (or whoever is listening
			*/
			count_in_beats = Temporal::Beats ();
		}

	} else if (count_in_beats == Temporal::Beats ()) {

		/* do nothing, we'll send zero, and the signal listener(s) will be done */

	} else {

		/* Convert count-in to count-up order ("3 4 1 2 3 4") */

		int rem  = count_in_beats.get_beats() % m.divisions_per_bar();
		if (!rem) {
			count_in_beats = 1;
		} else {
			count_in_beats = Temporal::Beats::beats (1 + (m.divisions_per_bar() - rem));
		}
	}

	if (ai->count_in_beats != count_in_beats) {
		CountIn (count_in_beats); /* EMIT SIGNAL */
		ai->count_in_beats = count_in_beats;
	}

	if (ai->start_samples >= start_sample && ai->start_samples < end_sample) {
		/* Only send signal as we pass through the "real" start */
		RecEnableChanged(); /* EMIT SIGNAL */
		// std::cerr << "Hit start @ " << ai->start_samples << " within " << start_sample << " ... " << end_sample << " nf " << nframes << std::endl;
	}

	/* Artesa: also if it is at the very end of this buffer. A transport loop may end there, too */
	if ((ai->end_samples != 0) && (start_sample <= ai->end_samples && ai->end_samples <= end_sample)) {
		/* we're going to stop */
		nframes -= (end_sample - ai->end_samples);
		reached_end = true;
		// std::cerr << "Hit end @ " << ai->end_samples << " within " << start_sample << " ... " << end_sample << " nf " << nframes << std::endl;
	}

	/* Audio */

	size_t n_buffers = bufs.count().n_audio();

	if (_data_type == DataType::AUDIO) {

		/* AUDIO */

		if (nframes >= ai->audio_buf.space()) {
			nframes = ai->audio_buf.space();
			full = !reached_end;
		}

		/* Artesa: every channel at the same place, and then go on */
		for (size_t n = 0; n < ai->audio_buf.n_channels(); ++n) {
			ai->audio_buf.append (n < n_buffers ? bufs.get_audio (n).data (offset) : nullptr, nframes, n);
		}
		ai->audio_buf.advance (nframes);
		DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1: append another %2 frames to reach %3\n", _order, nframes, ai->audio_buf.length()));
	}

	n_buffers = bufs.count().n_midi();

	if (n_buffers) {

		/* MIDI */

		MidiBuffer& buf    = bufs.get_midi (0);
		Track* trk = static_cast<Track*> (_owner);
		MidiTrack* mt = dynamic_cast<MidiTrack*>(trk);
		MidiChannelFilter* filter = mt ? &mt->capture_filter() : 0;
		TempoMap::SharedPtr tmap (TempoMap::use());

		if (did_start_recording) {
			/* Catch any notes that are already on as we start recording */
			ai->tracker.flush_notes<Beats> (*ai->midi_buf, Beats(), false);
			ai->tracker.flush_notes<samplepos_t> (_gui_feed_fifo, 0, true);
		}

		for (MidiBuffer::iterator i = buf.begin(); i != buf.end(); ++i) {
			Evoral::Event<MidiBuffer::TimeType> ev (*i, false);
			if (ev.time() < offset) {
				continue;
			}
			if (ev.time() >= offset + nframes) {
				break;
			}

			bool skip_event = false;

			if (mt) {
				/* skip injected immediate/out-of-band events */
				for (auto const & ime : mt->immediate_event_buffer()) {
					if (ime == ev) {
						skip_event = true;
					}
				}
			}

			if (!skip_event && (!filter || !filter->filter(ev.buffer(), ev.size()))) {

				const samplepos_t event_time (start_sample + ev.time() - offset);
				const Temporal::Beats event_beats (tmap->quarters_at_sample (event_time) - ai->pre_start_beats);

				if (!ai->end_samples || (event_time < ai->end_samples)) {
					/* First write (to an RTMidiBufferBeats) uses beat time.
					 * Second write (to a FIFO) uses sample time.
					 *
					 * Both are relative to where we
					 * started capturing.
					 */
					ai->midi_buf->write (event_beats, ev.event_type(), ev.size(), ev.buffer());
					_gui_feed_fifo.write (event_time - ai->start_samples, Evoral::MIDI_EVENT, ev.size(), ev.buffer());
				}
			}
		}
	}

	ai->captured += nframes;
	// std::cerr << "Captured " << nframes << " total " << ai->captured << " notes? " << capture_tracker.on() << std::endl;

	if (_record_state == Recording) {
		/* Artesa: without the count-in */
		Captured (std::max<samplecnt_t> (0, ai->pre_start_samples + ai->captured - ai->start_samples)); /* EMIT SIGNAL */
	}

	if (reached_end || full) {
		do_finish_recording (true, reached_end);
	} else {
		play_ahead (*ai, bufs, start_sample, end_sample, offset);
	}
}

bool
TriggerBox::rec_enabled() const
{
	return _record_state >= Enabled;
}

void
TriggerBox::set_record_enabled (bool yn)
{
	AudioTrack const * trk = static_cast<AudioTrack*> (_owner);
	if (yn && trk && trk->rec_enable_control()->get_value ()) {
		return;
	}

	_record_state = yn ? Enabled : Disabled;

	if (_record_state == Disabled) {
		for (auto & trig : all_triggers) {
			trig->disarm ();
		}
	}

	RecEnableChanged (); /* EMIT SIGNAL */
}

void
TriggerBox::set_clip_recording (bool yn)
{
	if (yn != _clip_recording) {
		_clip_recording = yn;
		ClipRecordingChanged (); /* EMIT SIGNAL */
	}
}

void
TriggerBox::note_clip_for_recording (samplepos_t start, samplepos_t end)
{
	/* process thread: log when the clip that sounds changes */
	if (!_clip_recording || !_session.actively_recording ()) {
		_clip_rec_slot    = -1;
		_clip_rec_trigger = 0;
		return;
	}

	Trigger* t    = _currently_playing.get ();
	int32_t  slot = -1;
	if (t) {
		switch (t->state ()) {
			case Trigger::Running:
			case Trigger::WaitingForRetrigger:
			case Trigger::WaitingToSwitch:
			case Trigger::WaitingToStop:
			case Trigger::Stopping:
				slot = (int32_t)t->index ();
				break;
			default:
				break;
		}
	}
	const bool launched = slot >= 0 && t->fresh_start;
	if (launched) {
		t->fresh_start = false;
	}
	if (slot == _clip_rec_slot && (slot < 0 || (t == _clip_rec_trigger && !launched))) {
		return;
	}

	/* the exact start (or stop) is where the trigger's transition fell */
	Trigger*    ref  = slot >= 0 ? t : _clip_rec_trigger;
	samplepos_t when = start;
	const samplepos_t exact = !ref ? -1 : slot >= 0 ? ref->transition_samples : ref->stop_samples;
	if (exact >= start && exact < end) {
		when = exact;
	}
	/* what sounds now can be replaced, or cleared, before this is put on the timeline */
	ClipRecord cr (this, slot, slot >= 0 ? t : 0, slot >= 0 && t->the_region () ? t->the_region ()->id () : PBD::ID (0), when, slot >= 0 ? t->transition_samples : when, slot >= 0 ? t->velocity_level () : 1.f);
	clip_records.write (&cr, 1);
	_clip_rec_slot    = slot;
	_clip_rec_trigger = slot >= 0 ? t : 0;
}

void
TriggerBox::set_cue_recording (bool yn)
{
	if (yn != _cue_recording) {
		_cue_recording = yn;
		CueRecordingChanged ();
	}
}

void
TriggerBox::input_port_check ()
{
	if (Config->get_default_trigger_input_port().empty()) {
		return;
	}

	Session* session = AudioEngine::instance()->session();

	if (!session) {
		return;
	}

#ifndef NDEBUG
	std::cerr << "Reconnect to "  << Config->get_default_trigger_input_port() << std::endl;
#endif
	session->trigger_input_port()->connect (Config->get_default_trigger_input_port());
}

void
TriggerBox::static_parameter_changed (std::string const & param)
{
	if (param == X_("default-trigger-input-port")) {
		input_port_check ();
	}
}

void
TriggerBox::parameter_changed (std::string const & param)
{
	if (param == "cue-behavior") {
		const bool follow = (_session.config.get_cue_behavior() & FollowCues);
		if (!follow) {
			cancel_locate_armed ();
		}
	}
}

void
TriggerBox::cancel_locate_armed ()
{
	_cancel_locate_armed = true;
}

void
TriggerBox::fast_forward_nothing_to_do ()
{
	cancel_locate_armed ();
	if (tracker) {
		tracker->reset ();
	}
}

void
TriggerBox::fast_forward (CueEvents const & cues, samplepos_t transport_position)
{
	DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1: ffwd to %2\n", order(), transport_position));

	if (!(_session.config.get_cue_behavior() & FollowCues)) {
		/* do absolutely nothing */
		return;
	}

	_ffwd_next = -1;

	if (cues.empty() || (cues.front().time >= transport_position)) {
		DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1: nothing to be done, cp = %2\n", order(), _currently_playing));
		fast_forward_nothing_to_do ();
		return;
	}

	using namespace Temporal;
	TempoMap::SharedPtr tmap (TempoMap::use());

	PBD::Unwinder<bool> uw (_fast_forwarding, true);

	/* Artesa: go through all that the cues before this position do, in the order in which they do
	 * it, as ::run_cycle() would. What sounds here can come from several of them: one clip goes on
	 * until the next one can start, and another follows that one. */

	TriggerPtr cur;             /* plays */
	Beats      cur_at;          /* the current pass began here */
	uint32_t   cnt = 0;         /* passes before that one */
	TriggerPtr next;            /* waits for its quantization */
	Beats      next_at;
	bool       stopping = false;
	Beats      stop_at;

	const Beats target = tmap->quarters_at_sample (transport_position);
	const Beats eps    = Beats::ticks (2);

	auto grid = [&] (TriggerPtr t, samplepos_t from, BBT_Offset const & q) {
		samplepos_t  s;
		bool         will_start;
		BBT_Argument bbt = t->compute_start (tmap, from, from + 600 * _session.sample_rate(), q, s, will_start);
		return will_start ? tmap->quarters_at (bbt) : tmap->quarters_at_sample (from);
	};

	auto advance = [&] (Beats const & until) {

		while (true) {

			if (!cur) {
				if (!next || next_at >= until) {
					return;
				}
				cur      = next;
				cur_at   = next_at;
				cnt      = 0;
				stopping = false;
				next.reset ();
				continue;
			}

			Beats length;
			(void) cur->compute_end (tmap, tmap->bbt_at (cur_at), tmap->sample_at (cur_at), length);
			const Beats end = cur->pass_end ();

			if (end <= cur_at) {
				cur.reset ();
				continue;
			}

			if (next && next_at <= end + eps) {
				if (next_at >= until) {
					return;
				}
				if (!next->legato ()) {
					cur_at = next_at;
				} /* otherwise it goes on from there, as if it had always played */
				cur      = next;
				cnt      = 0;
				stopping = false;
				next.reset ();
				continue;
			}

			if (stopping && stop_at <= end + eps) {
				if (stop_at > until) {
					return;
				}
				cur.reset ();
				continue;
			}

			if (end > until) {
				return;
			}

			++cnt;

			if (stopping) {
				cur.reset ();
				continue;
			}

			const bool again = cur->will_follow () && cur->follow_action0 ().type == FollowAction::Again && cur->follow_action_probability () == 0;

			if (next) {
				/* round again until that one can start, if it is one that goes round */
				if (next != cur && (again || next->legato () || (cur->will_follow () && cnt < cur->follow_count ()))) {
					cur_at = end;
				} else {
					cur.reset ();
				}
				continue;
			}

			if (cnt < cur->follow_count ()) {
				cur_at = end;
				continue;
			}

			const int n = cur->will_follow () ? determine_next_trigger (cur->index ()) : -1;

			if (n < 0) {
				cur.reset ();
			} else {
				/* they come in at once */
				cur    = all_triggers[n];
				cur_at = end;
				cnt    = 0;
			}
		}
	};

	samplepos_t last_cue = -1;

	for (auto const & c : cues) {

		if (c.time >= transport_position) {
			/* that one will be found when we get there */
			break;
		}

		if (c.time == last_cue) {
			/* of two in the same place the first one counts, as in Session::first_cue_within() */
			continue;
		}
		last_cue = c.time;

		advance (tmap->quarters_at_sample (c.time));

		TriggerPtr trig;

		if (c.cue != CueRecord::stop_all) {
			if (c.cue < 0 || c.cue >= (int32_t) all_triggers.size () || all_triggers[c.cue]->cue_isolated ()) {
				continue;
			}
			if (all_triggers[c.cue]->playable ()) {
				trig = all_triggers[c.cue];
			}
		}

		const bool stop_it = !trig || (trig == cur && !next && !stopping && trig->launch_style () == Trigger::Toggle);

		if (stop_it) {
			next.reset ();
			if (cur && !stopping) {
				stopping = true;
				stop_at  = grid (cur, c.time, BBT_Offset (1, 0, 0));
			}
		} else if (trig == cur) {
			if (next && next_at <= tmap->quarters_at_sample (c.time) + eps) {
				/* just when the other one was going to start */
				next    = trig;
				next_at = grid (trig, c.time, trig->quantization ());
			} else if (!next && !stopping && trig->launch_style () == Trigger::ReTrigger) {
				next    = trig;
				next_at = grid (trig, c.time, trig->quantization ());
			}
		} else if (trig == next) {
			if (trig->launch_style () == Trigger::Toggle && next_at <= tmap->quarters_at_sample (c.time) + eps) {
				/* on and off again, right where it starts */
				next.reset ();
				cur.reset ();
			}
		} else {
			next     = trig;
			next_at  = grid (trig, c.time, trig->quantization ());
			stopping = false;
		}
	}

	advance (target);

	if (cur && next && next_at <= target + eps && !next->legato ()) {
		/* that one starts right here */
		cur.reset ();
	}

	if (!cur && !next) {
		DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1: no trigger to be rolled at %2\n", order(), transport_position));
		_currently_playing = 0;
		fast_forward_nothing_to_do ();
		return;
	}

	if (cur) {

		/* We need to run it in a special mode that ensures that
		 *
		 * 1) for MIDI, we know the state at transport position
		 * 2) for audio, the stretcher is in the correct state
		 *
		 * Note that a MIDITrigger will have set a flag so that when we call
		 * ::run() again, it will dump its current MIDI state before anything
		 * else.
		 */

		if (std::dynamic_pointer_cast<MIDITrigger> (cur)) {
			std::dynamic_pointer_cast<MIDITrigger> (cur)->_transition_bbt = tmap->bbt_at (cur_at);
		}

		cur->start_and_roll_to (std::min (transport_position, tmap->sample_at (cur_at)), transport_position, cnt);

		if (stopping) {
			cur->begin_stop (true);
		}
		if (next == cur) {
			cur->bang (); /* Retrigger */
		} else if (next) {
			_ffwd_next = next->index ();
		}
		_currently_playing = cur;

	} else {

		DEBUG_TRACE (DEBUG::Triggers, string_compose ("trig %1 will start after transport position, so just start it up for now\n", next->index()));
		BufferSet bufs;
		next->startup_from_ffwd (bufs, 0);
		_currently_playing = next;
	}

	_locate_armed = true;
	_cancel_locate_armed = false;
	_stop_all = false;

	return;
}

void
TriggerBox::set_region (uint32_t slot, std::shared_ptr<Region> region)
{
	/* This is called from our worker thread */

	Trigger* t;

	switch (_data_type) {
	case DataType::AUDIO:
		t = new AudioTrigger (slot, *this);
		break;
	case DataType::MIDI:
		t = new MIDITrigger (slot, *this);
		break;
	default:
		return;
	}

	/* Artesa: a clip of its own. If the region is also in another slot, or on the timeline,
	 * trimming or editing it here would change it there, too */
	std::shared_ptr<Region> const asked_for (region);
	region = own_region (slot, region);

	if (worker->box_gone ()) {
		delete t;
		return;
	}

	/* set_region_in_worker_thread estimates a tempo, and makes some guesses about whether a clip is a one-shot or looping*/
	t->set_region_in_worker_thread (region);

	/* if we are the target of a drag&drop from another Trigger Slot, we need the name, color and other properties to carry over with the region */
	RegionStateMap::iterator rs;
	if ((rs = enqueued_state_map.find (asked_for)) != enqueued_state_map.end()) {
		Trigger::UIState copy; copy = *(rs->second);
		t->set_ui_state(*(rs->second));
		enqueued_state_map.erase(rs);
	}

	TriggerPtr const was (trigger (slot));

	//* always preserve the launch-style and cue_isolate status. It's likely to be right, but if it's wrong the user can "see" it's wrong anyway */
	t->set_launch_style(was->launch_style());
	t->set_cue_isolated(was->cue_isolated());

	//* if the existing slot seems to be part of a FA 'arrangement', preserve the settings */
	if (was->follow_action0().is_arrangement()) {
		t->set_follow_action0(was->follow_action0());
		t->set_follow_action1(was->follow_action1());
		t->set_follow_action_probability(was->follow_action_probability());
		t->set_quantization(was->quantization());
		//color ?

		t->set_follow_count(was->follow_count());
		if (was->use_follow_length ()) {
			/* Artesa: if it was not in use, it is the length of the old clip */
			t->set_follow_length(was->follow_length());
			t->set_use_follow_length(true);
		}
	}

	/* Artesa: allocate the stretcher and so on here, and not in the process thread */
	t->update_properties ();

	/* Artesa: the notes, too. If this gets into the slot and starts in the same
	 * process cycle, nobody else would do it before they are needed */
	{
		BufferSet unused;
		t->check_edit_swap (timepos_t (), false, unused);
	}

	/* XXX what happens if pending is already set? */

	set_pending (slot, t);
}

std::set<PBD::ID> TriggerBox::loaded_regions;

bool
TriggerBox::region_is_in_a_loaded_slot (std::shared_ptr<Region> const & r)
{
	/* only while a session is loaded, by one thread; its tracks cannot be found yet */
	return !loaded_regions.insert (r->id ()).second;
}

std::shared_ptr<Region>
TriggerBox::own_region (uint32_t slot, std::shared_ptr<Region> region) const
{
	bool region_used = _session.playlists()->region_use_count (region) > 0;
	bool source_used = false;

	const bool midi = region->data_type () == DataType::MIDI;

	if (midi) {
		source_used = _session.playlists()->source_use_count (region->source ()) > 0;
	}

	std::shared_ptr<RouteList const> rl = _session.get_routes ();

	for (auto const & r : *rl) {
		std::shared_ptr<TriggerBox> box = r->triggerbox ();
		if (!box) {
			continue;
		}
		for (uint32_t n = 0; n < box->all_triggers.size(); ++n) {
			if (box.get() == this && n == slot) {
				/* going to be replaced */
				continue;
			}
			TriggerPtr t = box->trigger (n);
			std::shared_ptr<Region> other = t->the_region ();
			/* only this thread sets and deletes them */
			if (t->replacement_ready ()) {
				other = t->pending ()->the_region ();
			}
			if (!other) {
				continue;
			}
			region_used = region_used || other == region;
			source_used = source_used || (midi && other->uses_source (region->source ()));
		}
	}

	if (!region_used && !source_used) {
		return region;
	}

	try {
		std::shared_ptr<Region> copy = RegionFactory::create (region, true, midi);
		if (copy) {
			copy->set_name (region->name ());
			return copy;
		}
	} catch (...) {
	}

	warning << string_compose (_("Cannot make a copy of %1 for the slot. Changes to it will show in both"), region->name ()) << endmsg;
	return region;
}

void
TriggerBox::set_pending (uint32_t slot, Trigger* t)
{
	trigger (slot)->set_pending (t);
}

void
TriggerBox::maybe_swap_pending (uint32_t slot)
{
	/* This is called synchronously with process() (i.e. in an RT process
	   thread) and so it is impossible for any Triggers in this TriggerBox
	   to be invoked while this executes.
	*/

	Trigger* const next = all_triggers[slot]->pending ();

	if (!next) {
		return;
	}

	if (next == Trigger::MagicClearPointerValue) {

		/* Artesa: if what was recorded here is still being written, not yet */

		if (!worker->hold_recording (*all_triggers[slot], false)) {
			return;
		}
		if (all_triggers[slot]->pending () == next) {
			(void) all_triggers[slot]->swap_pending (nullptr);
			all_triggers[slot]->set_region_in_worker_thread (nullptr);
		}
		worker->release_recording (true);
		update_active_slots ();
		return;
	}

	/* Artesa: others copy the pointers of the slots (see ::trigger()). If one of them does it
	 * right now, their count of users would be wrong for ever. We cannot wait: next time */

	PBD::RWLock::WriterLock lm (trigger_lock, PBD::RWLock::TryLock);

	if (!lm.locked ()) {
		return;
	}

	Trigger* p = 0;

	p = all_triggers[slot]->swap_pending (p);

	if (p) {

		if (p == Trigger::MagicClearPointerValue) {
			/* cleared in between: the next time */
			all_triggers[slot]->set_pending (p);
			lm.release ();
			return;
		} else {
			SlotArmInfo* ai = _arm_info.load ();
			if (ai && ai->slot == all_triggers[slot].get()) {
				/* Artesa: a file was loaded in the slot where we were going to
				 * record (or already did). That goes with the old trigger */
				_arm_info = nullptr;
				_record_state = Disabled;
				RecEnableChanged (); /* EMIT SIGNAL */
			}
			/* Note use of a custom delete function. We cannot
			   delete the old trigger from the RT context where the
			   trigger swap will happen, so we will ask the trigger
			   helper thread to take care of it.
			*/
			all_triggers[slot].reset (p, Trigger::request_trigger_delete);
			lm.release ();
			TriggerSwapped (slot); /* EMIT SIGNAL */
		}

		update_active_slots ();
	}
}

void
TriggerBox::update_active_slots ()
{
	int32_t n = 0;

	for (auto const & t : all_triggers) {
		if (t->playable ()) {
			++n;
		}
	}

	const int32_t old = _active_slots.exchange (n);

	if ((old == 0) != (n == 0)) {
		EmptyStatusChanged (); /* EMIT SIGNAL */
	}
}

void
TriggerBox::set_order (int32_t n)
{
	_order = n;
}

void
TriggerBox::queue_explict (uint32_t n)
{
	assert (n < all_triggers.size());

	/* Artesa: the last one that was launched is the one that comes next. Others that
	 * still wait, or the same one launched twice, would block the queue */
	explicit_queue.reset ();
	explicit_queue.write (&n, 1);

	send_property_change (ARDOUR::Properties::queued);

	DEBUG_TRACE (DEBUG::Triggers, string_compose ("explicit queue %1, EQ = %2\n", n, explicit_queue.read_space()));

	_legato_at = -1;

	if (_currently_playing && _currently_playing->active () && all_triggers[n]->legato ()) {
		/* Artesa: the new one goes on from where this one is, at any moment: this has to
		 * play until then, round again if need be */
		_currently_playing->set_scene_switch (false);
		return;
	}

	if (_currently_playing && !_currently_playing->starts_at_once()) {
		DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1 for explicit queue, stop %2\n", _order, _currently_playing->index()));
		_currently_playing->begin_stop (false);  /* @paul is this necessary/desired?  the current clip should stop (only) when the new one starts */
	}
}

TriggerPtr
TriggerBox::peek_next_trigger ()
{
	RingBuffer<uint32_t>::rw_vector rwv;
	explicit_queue.get_read_vector (&rwv);

	if (rwv.len[0] > 0) {

		/* peek at it without dequeing it */

		uint32_t n = *(rwv.buf[0]);
		return trigger (n);
	}

	return TriggerPtr();
}

bool
TriggerBox::cancel_next (uint32_t slot)
{
	RingBuffer<uint32_t>::rw_vector rwv;
	explicit_queue.get_read_vector (&rwv);

	if (rwv.len[0] == 0 || *(rwv.buf[0]) != slot) {
		return false;
	}

	explicit_queue.reset ();
	_legato_at = -1;

	if (_currently_playing) {
		_currently_playing->cancel_switch ();
	}

	send_property_change (ARDOUR::Properties::queued);
	return true;
}

TriggerPtr
TriggerBox::get_next_trigger ()
{
	uint32_t n;

	if (explicit_queue.read (&n, 1) == 1) {
		TriggerPtr r = trigger (n);
		DEBUG_TRACE (DEBUG::Triggers, string_compose ("next trigger from explicit queue = %1\n", r->index()));
		return r;
	}
	return TriggerPtr();
}

TriggerPtr
TriggerBox::trigger_by_id (PBD::ID check)
{
	for (uint64_t n = 0; n < all_triggers.size(); ++n) {
		if (trigger (n)->id() == check) {
			return trigger (n);
		}
	}
	return TriggerPtr();
}

void
TriggerBox::deep_sources (std::set<std::shared_ptr<Source> >& sources)
{
	PBD::RWLock::ReaderLock lm (trigger_lock);

	for (uint64_t n = 0; n < all_triggers.size(); ++n) {
		std::shared_ptr<Region> r (trigger(n)->the_region ());
		if (r) {
			r->deep_sources (sources);
		}
	}
}

void
TriggerBox::used_regions (std::set<std::shared_ptr<Region> >& regions)
{
	PBD::RWLock::ReaderLock lm (trigger_lock);

	for (uint64_t n = 0; n < all_triggers.size(); ++n) {
		std::shared_ptr<Region> r (trigger(n)->the_region ());
		if (r) {
			regions.insert (r);
		}
	}
}


void
TriggerBox::enqueue_trigger_state_for_region (std::shared_ptr<Region> region, std::shared_ptr<Trigger::UIState> state)
{
	enqueued_state_map.insert (std::make_pair(region, state));
}

bool
TriggerBox::set_from_selection (uint32_t slot, std::shared_ptr<Region> region)
{
	if (!region || slot >= all_triggers.size()) {
		return false;
	}

	DEBUG_TRACE (DEBUG::Triggers, string_compose ("load %1 into %2\n", region->name(), slot));

	if (region->data_type () != _data_type) {
		error << string_compose (_("Cannot use %1 in a slot of a %2 track"), region->name (), _data_type == DataType::MIDI ? "MIDI" : "audio") << endmsg;
		return false;
	}

	remember_clip (slot);
	trigger (slot)->set_region (region);
	return true;
}

void
TriggerBox::remember_clip (uint32_t slot)
{
	TriggerPtr t = trigger (slot);

	if (!t || !t->the_region ()) {
		return;
	}

	std::shared_ptr<Trigger::UIState> state (new Trigger::UIState ());
	t->get_ui_state (*state);
	_cleared[slot] = ClearedClip (t->the_region (), state);
}

void
TriggerBox::clear_slot (uint32_t slot)
{
	TriggerPtr t = trigger (slot);

	if (!t) {
		return;
	}

	if (!t->the_region ()) {
		/* just recorded, and not written yet? */
		t->set_region (std::shared_ptr<Region> ());
		return;
	}

	remember_clip (slot);
	t->set_region (std::shared_ptr<Region> ());
}

std::string
TriggerBox::cleared_clip (uint32_t slot) const
{
	auto c = _cleared.find (slot);
	return c == _cleared.end () ? std::string () : c->second.second->name.empty () ? c->second.first->name () : c->second.second->name;
}

void
TriggerBox::restore_slot (uint32_t slot)
{
	auto c = _cleared.find (slot);

	if (c == _cleared.end ()) {
		return;
	}

	ClearedClip clip (c->second);
	_cleared.erase (c);

	enqueue_trigger_state_for_region (clip.first, clip.second);
	set_from_selection (slot, clip.first);
}

bool
TriggerBox::set_from_path (uint32_t slot, std::string const & path)
{
	if (slot >= all_triggers.size()) {
		return false;
	}

	const DataType source_type = SMFSource::safe_midi_file_extension (path) ? DataType::MIDI : DataType::AUDIO;

	if (source_type != _data_type) {
		error << string_compose (_("Cannot use %1 files in %2 slots"),
		                         ((source_type == DataType::MIDI) ? "MIDI" : "audio"),
		                         ((source_type == DataType::MIDI) ? "audio" : "MIDI")) << endmsg;
		return false;
	}

	try {
		ImportStatus status;

		status.total = 1;
		status.quality = SrcBest;
		status.freeze = false;
		status.paths.push_back (path);
		status.replace_existing_source = false;
		status.split_midi_channels = false;
		status.import_markers = false;
		status.midi_track_name_source = ARDOUR::SMFFileAndTrackName;

		_session.import_files (status);

		if (status.cancel) {
			error << string_compose (_("Cannot create source from %1"), path) << endmsg;
			return false;
		}

		if (status.sources.empty()) {
			error << string_compose (_("Could not create source from %1"), path) << endmsg;
			return false;
		}

		SourceList src_list;

		for (auto& src : status.sources) {
			src_list.push_back (src);
		}

		/* take all the sources we have and package them up as a whole file region */

		std::string wf_region_name = region_name_from_path (path, false, false);

		/* we checked in import_sndfiles() that there were not too many */

		while (RegionFactory::region_by_name (wf_region_name)) {
			wf_region_name = bump_name_once (wf_region_name, '.');
		}

		PropertyList plist;

		plist.add (ARDOUR::Properties::start, timecnt_t (src_list[0]->type() == DataType::AUDIO ? Temporal::AudioTime : Temporal::BeatTime));
		plist.add (ARDOUR::Properties::length, src_list[0]->length ());
		plist.add (ARDOUR::Properties::name, wf_region_name);
		plist.add (ARDOUR::Properties::layer, 0);
		plist.add (ARDOUR::Properties::whole_file, true);
		plist.add (ARDOUR::Properties::external, true);
		plist.add (ARDOUR::Properties::opaque, true);

		std::shared_ptr<Region> r = RegionFactory::create (src_list, plist);

		if (std::dynamic_pointer_cast<AudioRegion>(r)) {
			std::dynamic_pointer_cast<AudioRegion>(r)->special_set_position(src_list[0]->natural_position());
		}

		/* Now create a non-whole-file region */

		PropertyList plist2;

		plist2.add (Properties::start, 0);
		plist2.add (Properties::length, src_list.front()->length ());
		plist2.add (Properties::name, basename_nosuffix (path));
		plist2.add (Properties::layer, 0);
		plist2.add (Properties::layering_index, 0);

		std::shared_ptr<Region> the_region (RegionFactory::create (src_list, plist2, true));

		remember_clip (slot);
		trigger (slot)->set_region (the_region);
		return true;

	} catch (std::exception& e) {
		error << string_compose ("loading sample from %1 failed (%2)\n", path, e.what()) << endmsg;
		return false;
	}
}

TriggerBox::~TriggerBox ()
{
	if (worker) {
		worker->forget (*this);
	}
}

void
TriggerBox::stop_all_immediately ()
{
	_requests.stop_all = true;
}

void
TriggerBox::clear_all_triggers ()
{
	for (uint64_t n = 0; n < all_triggers.size(); ++n) {
		clear_slot (n);
	}
}

void
TriggerBox::clear_cue (int cue)
{
	clear_slot (cue);
}

void
TriggerBox::set_all_launch_style (ARDOUR::Trigger::LaunchStyle ls)
{
	for (uint64_t n = 0; n < all_triggers.size(); ++n) {
		trigger (n)->set_launch_style (ls);
	}
}

void
TriggerBox::set_all_follow_action (ARDOUR::FollowAction const & fa, uint32_t fa_n)
{
	for (uint64_t n = 0; n < all_triggers.size(); ++n) {
		if (fa_n == 0) {
			trigger (n)->set_follow_action0 (fa);
		} else {
			trigger (n)->set_follow_action1 (fa);
		}
	}
}

void
TriggerBox::set_all_probability (int zero_to_hundred)
{
	for (uint64_t n = 0; n < all_triggers.size(); ++n) {
		trigger (n)->set_follow_action_probability (zero_to_hundred);
	}
}

void
TriggerBox::set_all_quantization (Temporal::BBT_Offset const& q)
{
	for (uint64_t n = 0; n < all_triggers.size(); ++n) {
		trigger (n)->set_quantization (q);
	}
}

void
TriggerBox::stop_all ()
{
	/* Stops all triggers as soon as possible */

	/* XXX needs to be done with mutex or via thread-safe queue */

	DEBUG_TRACE (DEBUG::Triggers, "stop-all request received\n");

	for (uint32_t n = 0; n < all_triggers.size(); ++n) {
		all_triggers[n]->request_stop ();
	}

	_stop_all = true;
	_requests.stop_all_quantized = false;

	explicit_queue.reset ();
}

void
TriggerBox::stop_all_quantized ()
{
	/* Artesa: the process thread does it: this also empties its queue */
	_requests.stop_all_quantized = true;
}

void
TriggerBox::do_stop_all_quantized ()
{
	/* or the clip that waits for its turn would still start */
	explicit_queue.reset ();

	for (uint32_t n = 0; n < all_triggers.size(); ++n) {
		all_triggers[n]->stop_quantized ();
	}
}

void
TriggerBox::bang_trigger_at (Triggers::size_type row, float velocity)
{
	TriggerPtr t = trigger(row);
	if (t && t->playable()) {
		t->bang (velocity);
	} else {
		/* by convention, an empty slot is effectively a STOP button */
		stop_all_quantized();
	}
}

void
TriggerBox::unbang_trigger_at (Triggers::size_type row)
{
	TriggerPtr t = trigger(row);
	if (t && t->playable()) {
		t->unbang();
	}
	/* Artesa: letting go of an empty slot does nothing. Pressing it already stopped the
	 * clips, and another one may have been launched since */
}

void
TriggerBox::drop_triggers ()
{
	PBD::RWLock::WriterLock lm (trigger_lock);
	all_triggers.clear ();
}

TriggerPtr
TriggerBox::currently_playing () const
{
	/* Artesa: not a copy of _currently_playing: the process thread may be changing that */
	Trigger const * const p = _currently_playing.get ();

	if (p) {
		PBD::RWLock::ReaderLock lm (trigger_lock);
		for (auto const & t : all_triggers) {
			if (t.get () == p) {
				return t;
			}
		}
	}

	return TriggerPtr ();
}

TriggerPtr
TriggerBox::trigger (Triggers::size_type n)
{
	PBD::RWLock::ReaderLock lm (trigger_lock);

	if (n >= all_triggers.size()) {
		return 0;
	}

	return all_triggers[n];
}

bool
TriggerBox::can_support_io_configuration (const ChanCount& in, ChanCount& out)
{
	/* if this is an audio trigger, let it be known that we have at least 1 audio output.
	*/
	if (_data_type == DataType::AUDIO) {
		out.set_audio (std::max (in.n_audio(), 1U));
	}
	/* if this is a MIDI trigger, let it be known that we have at least 1 MIDI output.
	*/
	if (_data_type == DataType::MIDI) {
		out.set_midi (std::max (in.n_midi(), 1U));
	}
	return true;
}

bool
TriggerBox::configure_io (ChanCount in, ChanCount out)
{
	bool ret = Processor::configure_io (in, out);

	if (ret) {
		for (uint32_t n = 0; n < all_triggers.size(); ++n) {
			all_triggers[n]->io_change ();
		}
	}
	return ret;
}

void
TriggerBox::add_trigger (TriggerPtr trigger)
{
	PBD::RWLock::WriterLock lm (trigger_lock);
	all_triggers.push_back (trigger);
}

void
TriggerBox::set_midi_map_mode (TriggerMidiMapMode m)
{
	_midi_map_mode = m;
}

void
TriggerBox::set_first_midi_note (int n)
{
	_first_midi_note = n;
}

bool
TriggerBox::lookup_custom_midi_binding (std::vector<uint8_t> const & msg, int& x, int& y)
{
	PBD::Mutex::Lock lm (_bindings_mutex, PBD::Mutex::TryLock);

	if (!lm.locked()) {
		return false;
	}

	CustomMidiMap::iterator i = _custom_midi_map.find (msg);

	if (i == _custom_midi_map.end()) {
		return false;
	}

	x = i->second.first;
	y = i->second.second;

	return true;
}

void
TriggerBox::midi_input_handler (MIDI::Parser&, MIDI::byte* buf, size_t sz, samplecnt_t)
{
	if (_learning) {

		/* Note on only */

		if ((buf[0] & 0xf0) == MIDI::on && sz > 2 && buf[2] > 0) {
			/* throw away velocity */
			std::vector<uint8_t> msg { buf[0], buf[1] };
			/* this could fail if the map is being manipulated */
			add_custom_midi_binding (msg, learning_for.first, learning_for.second);
			_learning = false;
			TriggerMIDILearned(); /* EMIT SIGNAL */
		}

		return;
	}

	Evoral::Event<samplepos_t> ev (Evoral::MIDI_EVENT, 0, sz, buf);

	if (ev.is_note()) {

		std::vector<uint8_t> msg { uint8_t (MIDI::on | ev.channel()), (uint8_t) ev.note() };
		int x;
		int y;

		if (lookup_custom_midi_binding (msg, x, y)) {
			Session* s = AudioEngine::instance()->session();
			if (!s) {
				return;
			}
			/* Artesa: a note on with velocity 0 is a note off. The gain of a launch goes from 0 to 1 */
			if (ev.is_note_on() && ev.velocity() > 0) {
				s->bang_trigger_at (x, y, ev.velocity() / 127.f);
			} else {
				s->unbang_trigger_at (x, y);
			}
		}
	}

	return;
}

void
TriggerBox::begin_midi_learn (int index)
{
	learning_for.first = order(); /* x */
	learning_for.second = index;  /* y */
	_learning = true;
}

void
TriggerBox::stop_midi_learn ()
{
	_learning = false;
	TriggerMIDILearned (); /* EMIT SIGNAL */
}

void
TriggerBox::midi_unlearn (int index)
{
	remove_custom_midi_binding (order(), index);
}

int
TriggerBox::save_custom_midi_bindings (std::string const & path)
{
	XMLTree tree;

	tree.set_root (get_custom_midi_binding_state());

	if (!tree.write (path)) {
		return -1;
	}

	return 0;
}

XMLNode*
TriggerBox::get_custom_midi_binding_state ()
{
	XMLTree tree;
	XMLNode* root = new XMLNode (X_("TriggerBindings"));
	PBD::Mutex::Lock lm (_bindings_mutex);

	for (auto const & b : _custom_midi_map) {

		XMLNode* n = new XMLNode (X_("Binding"));
		n->set_property (X_("col"), b.second.first);
		n->set_property (X_("row"), b.second.second);

		std::stringstream str;

		for (auto const & v : b.first) {
			str << std::hex << "0x" << (int) v << ' ';
		}

		n->set_property (X_("msg"), str.str());

		root->add_child_nocopy (*n);
	}

	return root;
}

int
TriggerBox::load_custom_midi_bindings (XMLNode const & root)
{
	if (root.name() != X_("TriggerBindings")) {
		return -1;
	}

	_custom_midi_map.clear ();

	for (auto const & n : root.children()) {
		int x;
		int y;

		if (n->name() != X_("Binding")) {
			continue;
		}

		if (!n->get_property (X_("col"), x)) {
			continue;
		}

		if (!n->get_property (X_("row"), y)) {
			continue;
		}

		std::string str;

		if (!n->get_property (X_("msg"), str)) {
			continue;
		}

		std::istringstream istr (str);
		std::vector<uint8_t> msg;

		do {
			int x;
			istr >> std::setbase (16) >> x;
			if (!istr) {
				break;
			}
			msg.push_back (uint8_t (x));

		} while (true);

		add_custom_midi_binding (msg, x, y);
	}

	return 0;
}

void
TriggerBox::add_custom_midi_binding (std::vector<uint8_t> const & msg, int x, int y)
{
	/* Called from realtime/MIDI thread, so cannot block */

	PBD::Mutex::Lock lm (_bindings_mutex, PBD::Mutex::TryLock);

	if (!lm.locked()) {
		return;
	}

	std::pair<CustomMidiMap::iterator,bool> res = _custom_midi_map.insert (std::make_pair (msg, std::make_pair (x, y)));

	if (!res.second) {
		_custom_midi_map[msg] = std::make_pair (x, y);
	}
}

void
TriggerBox::remove_custom_midi_binding (int x, int y)
{
	PBD::Mutex::Lock lm (_bindings_mutex);

	/* this searches the whole map in case there are multiple entries
	 *(keyed by note/channel) for the same pad (x,y)
	 */

	for (CustomMidiMap::iterator i = _custom_midi_map.begin(); i != _custom_midi_map.end(); ) {
		if (i->second.first == x && i->second.second == y) {
			i = _custom_midi_map.erase (i);
		} else {
			++i;
		}
	}
}

void
TriggerBox::move_custom_midi_bindings (std::map<int32_t,int32_t> const & to)
{
	PBD::Mutex::Lock lm (_bindings_mutex);

	for (CustomMidiMap::iterator i = _custom_midi_map.begin(); i != _custom_midi_map.end(); ) {
		std::map<int32_t,int32_t>::const_iterator c = to.find (i->second.first);
		if (c == to.end()) {
			i = _custom_midi_map.erase (i);
		} else {
			i->second.first = c->second;
			++i;
		}
	}
}

void
TriggerBox::clear_custom_midi_bindings ()
{
	PBD::Mutex::Lock lm (_bindings_mutex);
	_custom_midi_map.clear ();
}

void
TriggerBox::maybe_request_roll (Session& s)
{
	if (!roll_requested) {
		s.request_roll ();
	}
}

void
TriggerBox::begin_process_cycle ()
{
	roll_requested = false;
}


int
TriggerBox::handle_stopped_trigger (BufferSet& bufs, pframes_t dest_offset)
{
	/* Artesa: while Gate or Repeat are held, a new file goes on where the old one was */
	const bool replaced = _currently_playing->held () && _currently_playing->replacement_ready ();

	if (replaced || _currently_playing->will_follow()) {
		int n = replaced ? (int) _currently_playing->index () : determine_next_trigger (_currently_playing->index());
		Temporal::BBT_Offset start_quantization;
		if (n < 0) {
			DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1 finished, no next trigger\n", _currently_playing->name()));
			_currently_playing = 0;
			send_property_change (Properties::currently_playing);
			return 1; /* no triggers to come next, break out of nframes loop */
		}
		if ((int) _currently_playing->index() == n) {
			start_quantization = Temporal::BBT_Offset ();
			DEBUG_TRACE (DEBUG::Triggers, string_compose ("switching to next trigger %1, will use start immediately \n", all_triggers[n]->name()));
		} else {
			DEBUG_TRACE (DEBUG::Triggers, string_compose ("switching to next trigger %1\n", all_triggers[n]->name()));
		}

		/* Artesa: one that was loaded while this played comes in now, and not only
		 * after somebody stops it */
		if (all_triggers[n]->replacement_ready ()) {
			maybe_swap_pending (n);
		}

		const bool same = (int) _currently_playing->index() == n;
		const bool unattended = !same || _currently_playing->unattended ();
		_currently_playing = all_triggers[n];
		if (unattended) {
			_currently_playing->set_unattended ();
		}
		_currently_playing->startup (bufs, dest_offset, start_quantization);
		send_property_change (Properties::currently_playing);
	} else {
		_currently_playing = 0;
		send_property_change (Properties::currently_playing);
		DEBUG_TRACE (DEBUG::Triggers, "currently playing was stopped, no follow action set, leaving nf loop\n");
		/* leave nframes loop */
		return 1;
	}

	return 0;
}


void
TriggerBox::run (BufferSet& bufs, samplepos_t start_sample, samplepos_t end_sample, double speed, pframes_t nframes, bool result_required)
{
	/* XXX a test to check if we have no usable slots would be good
	   here. if so, we can just return.
	*/

	/* STEP ONE: are we actually active? */

	if (!check_active()) {
		return;
	}

	if (_session.transport_locating()) {
		/* nothing to do here at all. We do not run triggers while
		   locate is still taking place.
		*/
		return;
	}

	if (speed < 0.) {
		/* do absolutely nothing when in reverse playback */
		return;
	}

	/* STEP TWO: if latency compensation tells us that we haven't really
	 * started yet, do nothing, because we can't make sense of a negative
	 * start sample time w.r.t the tempo map.
	 */

	if (start_sample < 0) {
		return;
	}

	const Location* const loop_loc = _loop_location;

	DEBUG_TRACE (DEBUG::Triggers, string_compose ("**** Triggerbox::run(%1) from %2 to %3 nf = %4\n", order(), start_sample, end_sample, nframes));

	if (!loop_loc) {
		if (speed != 1.0 || end_sample - start_sample != (samplecnt_t) nframes || _session.next_cue_time (start_sample, end_sample) < 0) {
			run_cycle (bufs, start_sample, end_sample, speed, nframes, 0);
			note_clip_for_recording (start_sample, end_sample);
			return;
		}
		/* Artesa: a cue takes effect where it is, and not where the buffer starts */
		samplepos_t pos = start_sample;
		while (pos < end_sample) {
			const samplepos_t cue  = _session.next_cue_time (pos, end_sample);
			const samplepos_t next = cue < 0 ? end_sample : cue;
			run_cycle (bufs, pos, next, speed, next - pos, pos - start_sample);
			note_clip_for_recording (pos, next);
			pos = next;
		}
	} else {
		const samplepos_t loop_start = loop_loc->start_sample ();
		const samplepos_t loop_end   = loop_loc->end_sample ();
		const samplecnt_t looplen    = loop_end - loop_start;

		samplecnt_t remain    = nframes;
		samplepos_t start_pos = start_sample;

		while (remain > 0) {
			if (start_pos >= loop_end) {
				sampleoffset_t start_off = (start_pos - loop_start) % looplen;
				start_pos = loop_start + start_off;
			}

			samplecnt_t move = std::min (remain, loop_end - start_pos);

			if (speed == 1.0) {
				const samplepos_t cue = _session.next_cue_time (start_pos, start_pos + move);
				if (cue >= 0) {
					move = cue - start_pos;
				}
			}

			run_cycle (bufs, start_pos, start_pos + move, speed, move, nframes - remain);
			note_clip_for_recording (start_pos, start_pos + move);

			remain -= move;
			start_pos += move;
		}
	}
}

void
TriggerBox::run_cycle (BufferSet& bufs, samplepos_t start_sample, samplepos_t end_sample, double speed, pframes_t nframes, pframes_t offset)
{

#ifndef NDEBUG
	{
		Temporal::TempoMap::SharedPtr __tmap (Temporal::TempoMap::use());
		const Temporal::Beats __start_beats (timepos_t (start_sample).beats());
		const Temporal::Beats __end_beats (timepos_t (end_sample).beats());
		const double __bpm = __tmap->quarters_per_minute_at (timepos_t (__start_beats));

		DEBUG_TRACE (DEBUG::Triggers, string_compose ("**** Triggerbox::run_cycle() for %6, ss %1 es %2 sb %3 eb %4 bpm %5 nf %7\n", start_sample, end_sample, __start_beats, __end_beats, __bpm, order(), nframes));
	}
#endif

	maybe_capture (bufs, start_sample, end_sample, speed, nframes, offset);

	bool allstop = _requests.stop_all.exchange (false);

	if (_requests.stop_all_quantized.exchange (false)) {
		do_stop_all_quantized ();
	}

	bool    was_recorded;
	int32_t cue_bang = _session.first_cue_within (start_sample, end_sample, was_recorded);

	if (cue_bang >= 0 && !was_recorded) {
		if (_cue_seen == _cue_serial) {
			cue_bang = -1;
		}
		_cue_seen = _cue_serial;
	}

	if (!_cue_recording || !was_recorded) {

		if (cue_bang == CueRecord::stop_all) {

			DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1 sees STOP ALL!\n", order()));

			/* reached a "stop all cue-launched cues from playing"
			 * marker.The stop is quantized, not immediate.
			 */

			do_stop_all_quantized ();

			_locate_armed = false;

		} else if (cue_bang >= 0) {
			_active_scene = cue_bang;
			_locate_armed = false;
		}
	}

	/* if at this point there is an active cue, make it trigger
	 * our corresponding slot
	 */

	if (_active_scene >= 0) {
		DEBUG_TRACE (DEBUG::Triggers, string_compose ("tb noticed active scene %1\n", _active_scene));
		if (_active_scene < (int32_t) all_triggers.size()) {
			if (!all_triggers[_active_scene]->cue_isolated()) {
				if (all_triggers[_active_scene]->playable()) {
					if (_currently_playing && _currently_playing != all_triggers[_active_scene]) {
						_currently_playing->set_scene_switch (true);
					}
					all_triggers[_active_scene]->bang ();
				} else {
					do_stop_all_quantized ();  //empty slot, this should work as a Stop for the running clips

					//TODO:  can we set a flag so the UI reports that we are stopping?
				}
			}
		}
	}

	for (uint64_t n = 0; n < all_triggers.size(); ++n) {
		all_triggers[n]->check_edit_swap (timepos_t (start_sample), _currently_playing == all_triggers[n], bufs);
	}

	/* handle any incoming requests from the GUI or other
	 * non-MIDI UIs
	 */

	process_requests (bufs);

	/*  let each slot process any individual state requests
	 */

	bool launched = false;

	for (auto & trig : all_triggers) {
		launched = launched || trig->launch_requested ();
		trig->process_state_requests (bufs, offset + nframes - 1);
	}

	/* cue handling is over at this point, reset _active_scene to reflect this */

	_active_scene = -1;

	if (_currently_playing && _currently_playing->state() == Trigger::Stopped) {
		_currently_playing = 0;
		send_property_change (Properties::currently_playing);
	}

	for (uint32_t n = 0; n < all_triggers.size(); ++n) {
		if (all_triggers[n] != _currently_playing) {
			maybe_swap_pending (n);
		}
	}

	/* if there is no active slot, see if there any queued up
	 */

	if (!_currently_playing && !allstop) {
		if ((_currently_playing = get_next_trigger()) != 0) {
			const uint32_t n = _currently_playing->index();
			maybe_swap_pending (n);
			_currently_playing = trigger (n);
			Temporal::Beats origin;
			if (_currently_playing->take_late_start (origin) && speed != 0. && origin < timepos_t (start_sample).beats()) {
				/* just recorded: go on without a pause */
				const bool sounds = _currently_playing->sounds_already ();
				_currently_playing->start_from (bufs, offset, origin, start_sample);
				if (sounds) {
					_currently_playing->no_declick ();
				}
			} else {
				_currently_playing->startup (bufs, offset);
			}
			send_property_change (Properties::currently_playing);
			active_trigger_boxes.fetch_add (1);
		}
	}

	/* if we've been told to stop all slots, do so
	 */

	if (allstop) {
		stop_all ();
	}

	if (_locate_armed && _cancel_locate_armed) {
		if (_currently_playing) {
			_currently_playing->shutdown (bufs, offset);
			_currently_playing = 0;
			send_property_change (Properties::currently_playing);
		}

		/* Artesa: nothing is waiting for the transport any more. If this stays, no clip
		 * can start it */
		_locate_armed = false;
		_cancel_locate_armed = false;

	} else if (!_locate_armed) {

		_cancel_locate_armed = false;
	}

	/* nothing to do?
	 */

	if (!_currently_playing) {
		DEBUG_TRACE (DEBUG::Triggers, "nothing currently playing 1, reset stop_all to false\n");
		_stop_all = false;

		/* nobody is active, but we should catch up on changes
		 * requested by the UI
		 */

		for (auto & trig : all_triggers) {
			trig->update_properties();
		}

		return;
	}

	/* some trigger is active, but the others should catch up on changes
	 * requested by the UI
	 */

	for (auto & trig : all_triggers) {
		if (trig != _currently_playing) {
			trig->update_properties();
		}
	}

	/* transport must be active for triggers */

	if (!_locate_armed) {
		if (speed == 0.0 && !allstop) {
			// if (_currently_playing->state() != Trigger::WaitingToStart) {
			// std::cerr <<"transport not rolling and trigger in state " << enum_2_string (_currently_playing->state()) << std::endl;
			//}
			maybe_request_roll (_session);
			return;
		}
	} else {

		/* _locate_armed is true, so _currently_playing has been
		   fast-forwarded to our position, and is ready to
		   play. However, for MIDI triggers, we may need to dump a
		   bunch of state into our BufferSet to ensure that the state
		   of things matches the way it would have been had we actually
		   played the trigger/slot from the start.
		*/

		if (speed != 0.0) {
			if (tracker && bufs.count().n_midi()) {
				tracker->flush (bufs.get_midi (0), offset, true);
			}
			_locate_armed = false;
			{
				const int32_t next = _ffwd_next.exchange (-1);
				if (next >= 0 && next < (int32_t) all_triggers.size() && !explicit_queue.read_space ()) {
					const uint32_t n = next;
					all_triggers[n]->launched_by_scene ();
					explicit_queue.write (&n, 1);
				}
			}
		} else {
			if (launched) {
				/* Artesa: the clip that waits here goes on, and then comes the other */
				maybe_request_roll (_session);
			}
			return;
		}
	}

	/* now get the information we need related to the tempo map and the
	 * timeline
	 */

	const Temporal::Beats end_beats (timepos_t (end_sample).beats());
	Temporal::TempoMap::SharedPtr tmap (Temporal::TempoMap::use());
	uint32_t max_chans = 0;
	TriggerPtr nxt;
	pframes_t dest_offset = offset;

	{
		/* Artesa: did the ground move? */
		const Temporal::Beats now (timepos_t (start_sample).beats());
		Location const * const loop = _loop_location;

		if (start_sample == _cycle_end_sample) {
			if (abs ((now - _cycle_end_beats).to_ticks ()) > 2) {
				_currently_playing->tempo_map_changed (bufs, start_sample);
			}
		} else if (loop && start_sample == loop->start_sample () && _cycle_end_sample == loop->end_sample ()) {
			if (_currently_playing->active ()) {
				_currently_playing->loop_wrapped (_cycle_end_sample - start_sample, _cycle_end_beats - now);
			}
			if (_legato_at >= _cycle_end_sample) {
				_legato_at -= _cycle_end_sample - start_sample;
			}
		}
		_cycle_end_sample = end_sample;
		_cycle_end_beats  = end_beats;
	}

	int no_progress = 0;

	while (nframes) {

		/* start can move if we have to switch triggers in mid-process cycle */

		const Temporal::Beats start_beats (timepos_t (start_sample).beats());
		/* Artesa: in the middle. A tempo that begins at start_beats is not the one that we would get there */
		const double bpm = tmap->quarters_per_minute_at (timepos_t (start_beats + Temporal::Beats::ticks (std::max<int64_t> (1, (end_beats - start_beats).to_ticks () / 2))));

		DEBUG_TRACE (DEBUG::Triggers, string_compose ("nf loop, ss %1 es %2 sb %3 eb %4 bpm %5\n", start_sample, end_sample, start_beats, end_beats, bpm));

		pframes_t run_frames = nframes; /* Artesa: before something else has to happen */

		/* Artesa: between two passes of a loop, when its bar is right now: nothing of the next
		 * pass has sounded yet. What has to happen on this bar does not wait for the next one */

		auto from_now = [&] (TriggerPtr t, Temporal::BBT_Offset const & q) -> samplecnt_t {
			samplepos_t at;
			bool        will_start;
			if (q < Temporal::BBT_Offset (0, 0, 0)) {
				return 0;
			}
			(void) t->compute_start (tmap, start_sample, end_sample, q, at, will_start);
			return will_start ? std::max<samplecnt_t> (0, at - start_sample) : max_samplecnt;
		};

		if (_currently_playing->starts_at_once () && _currently_playing->explicitly_stopped () && from_now (_currently_playing, Temporal::BBT_Offset (1, 0, 0)) <= 1) {
			_currently_playing->shutdown (bufs, dest_offset);
			_currently_playing = 0;
			send_property_change (Properties::currently_playing);
			break;
		}

		 /* see if there's another trigger explicitly queued */

		RingBuffer<uint32_t>::rw_vector rwv;
		explicit_queue.get_read_vector (&rwv);

		if (rwv.len[0] > 0) {

			DEBUG_TRACE (DEBUG::Triggers, string_compose ("explicit queue rvec %1 + %2\n", rwv.len[0], rwv.len[1]));

			/* peek at it without dequeing it */

			uint32_t n = *(rwv.buf[0]);
			nxt = trigger (n);

			/* if user triggered same clip, that will have been handled as
			 * it processed bang requests. Nothing to do here otherwise.
			 */

			if (nxt != _currently_playing) {

				/* user has triggered a different slot than the currently waiting-to-play or playing slot */

				bool wait_for_scene = false;

				if (nxt->legato() && nxt->cue_launched()) {
					/* Artesa: the other tracks come in where their quantization says, and
					 * so does this one */
					if (_legato_at < 0) {
						samplepos_t at;
						bool        will_start;
						nxt->compute_start (tmap, start_sample, start_sample + 600 * _session.sample_rate(), nxt->quantization(), at, will_start);
						_legato_at = will_start ? std::max (at, start_sample) : start_sample;
					}
					wait_for_scene = start_sample < _legato_at;
					if (wait_for_scene) {
						run_frames = std::min<samplecnt_t> (run_frames, _legato_at - start_sample);
					}
				}

				const samplecnt_t due = (_currently_playing->starts_at_once () && !nxt->legato ()) ? from_now (nxt, nxt->quantization ()) : max_samplecnt;

				if (due <= 1) {

					explicit_queue.increment_read_idx (1); /* consume the entry we peeked at */
					maybe_swap_pending (n);
					nxt = trigger (n);

					_currently_playing->shutdown (bufs, dest_offset);
					nxt->startup (bufs, dest_offset);
					_currently_playing = nxt;
					send_property_change (Properties::currently_playing);

				} else if (due < (samplecnt_t) nframes) {

					/* until there, and then it is switched */
					run_frames = std::min<samplecnt_t> (run_frames, due);

				} else if (wait_for_scene && (_currently_playing->active() || _currently_playing->state() == Trigger::Stopped)) {

					/* goes on, round again if need be */

				} else if (nxt->legato() && _currently_playing->active()) {
					/* We want to start this trigger immediately, without
					 * waiting for quantization points, and it should start
					 * playing at the same internal offset as the current
					 * trigger.
					 */

					explicit_queue.increment_read_idx (1); /* consume the entry we peeked at */

					/* starting up next trigger, check for pending */

					maybe_swap_pending (n);
					nxt = trigger (n);

					/* Artesa: as if the other one had played since the current pass began */
					const Temporal::Beats origin = _currently_playing->transition_beats;
					_currently_playing->jump_stop (bufs, dest_offset);
					nxt->start_from (bufs, dest_offset, origin, start_sample);
					/* and switch */
					DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1 => %2 switched to in legato mode\n", _currently_playing->index(), nxt->index()));
					_currently_playing = nxt;
					send_property_change (Properties::currently_playing);

				} else {

					/* no legato-switch */

					if (_currently_playing->state() == Trigger::Stopped) {

						explicit_queue.increment_read_idx (1); /* consume the entry we peeked at */

						/* starting up next trigger, check for pending */
						maybe_swap_pending (n);
						nxt = trigger (n);

						nxt->startup (bufs, dest_offset);
						DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1 was finished, started %2\n", _currently_playing->index(), nxt->index()));
						_currently_playing = nxt;
						send_property_change (Properties::currently_playing);

					} else if (_currently_playing->state() != Trigger::WaitingToSwitch && _currently_playing->state() != Trigger::WaitingToStart) {

						/* Notice that this condition
						 * leaves the next trigger to
						 * run in the queue.
						 */

						/* but just begin stoppingthe currently playing slot */
						_currently_playing->begin_switch (nxt);
						DEBUG_TRACE (DEBUG::Triggers, string_compose ("start stop for %1 before switching to %2\n", _currently_playing->index(), nxt->index()));

					}

				}

			} else {
				/* it plays already: an entry that stays would block the queue */
				explicit_queue.increment_read_idx (1);
			}
		}

		DEBUG_TRACE (DEBUG::Triggers, string_compose ("currently playing: %1 (%4/%5), length %6 FL %7 state now %2 stop all ? %3\n",
		                                              _currently_playing->name(), enum_2_string (_currently_playing->state()), _stop_all, order(), _currently_playing->index(),
		                                              _currently_playing->the_region() ?
		                                              _currently_playing->the_region()->length().beats().str() : std::string ("??"),
		                                              _currently_playing->follow_length()));

		/* if we're not in the process of stopping all active triggers,
		 * but the current one has stopped, decide which (if any)
		 * trigger to play next.
		 */

		if (_currently_playing->state() == Trigger::Stopped) {
			if (!_stop_all && !_currently_playing->explicitly_stopped()) {
				DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1 has stopped, need next...\n", _currently_playing->name()));
				if (handle_stopped_trigger (bufs, dest_offset)) {
					break;
				}

			} else {

				_currently_playing = 0;
				send_property_change (Properties::currently_playing);
				DEBUG_TRACE (DEBUG::Triggers, "currently playing was stopped, but stop_all was set #2, leaving nf loop\n");
				/* leave nframes loop */
				break;
			}
		}

		pframes_t frames_covered;


		AudioTrack const * trk = static_cast<AudioTrack*> (_owner);
		if (trk) {
			max_chans = std::max (trk->input()->n_ports().n_audio(), max_chans);
		}

		/* Quantize offset will generally be zero, but if non-zero, it
		 * represents an initial "skip" in the output buffers required
		 * to align the trigger output with its quantization. This
		 * means that the total portion of the buffer covered by the
		 * trigger is the sum of the quantize offset and "frames
		 * covered".
		 *
		 * Quantize offset will only be non-zero for a trigger that is
		 * actually going to output its initial samples somewhere in
		 * this process cycle (but after the beginning of the cycle).
		 */

		pframes_t quantize_offset = 0;

		if (run_frames < nframes) {
			const samplepos_t until = start_sample + run_frames;
			frames_covered = _currently_playing->run (bufs, start_sample, until, start_beats, timepos_t (until).beats(), run_frames, dest_offset, bpm, quantize_offset);
		} else {
			frames_covered = _currently_playing->run (bufs, start_sample, end_sample, start_beats, end_beats, nframes, dest_offset, bpm, quantize_offset);
		}

		if (quantize_offset + frames_covered > nframes) {
			/* Artesa: never more than there is, or this goes on for hours */
			quantize_offset = std::min (quantize_offset, nframes);
			frames_covered  = nframes - quantize_offset;
		}

		nframes -= quantize_offset;
		nframes -= frames_covered;
		/* Artesa: a clip that starts here, and is over before the end of the buffer */
		start_sample += quantize_offset + frames_covered;
		dest_offset += quantize_offset + frames_covered;

		/* Artesa: a clip without any length left would keep us here for ever,
		 * and with us the audio of the whole program */
		if (frames_covered || quantize_offset) {
			no_progress = 0;
		} else if (++no_progress > 64) {
			_currently_playing->shutdown (bufs, offset);
			_currently_playing = 0;
			send_property_change (Properties::currently_playing);
			break;
		}

		DEBUG_TRACE (DEBUG::Triggers, string_compose ("trig %1 ran, covered %2 state now %3 nframes now %4\n",
		                                              _currently_playing->name(), frames_covered, enum_2_string (_currently_playing->state()), nframes));

		/* it is possible that the current trigger stopped right on our
		 * run() call boundary. If so, be sure to notice because
		 * otherwise we were already set to break from this
		 * nframes-testing while loop; _currently_playing
		 * will still be set, and we will never progress on subsequent
		 * calls to ::run()
		 */

		if (nframes == 0 && _currently_playing->state() == Trigger::Stopped) {
			if (!_stop_all && !_currently_playing->explicitly_stopped()) {
				(void) handle_stopped_trigger (bufs, dest_offset);
			} else {
				_currently_playing = 0;
				send_property_change (Properties::currently_playing);
			}
		}
	}

	if (!_currently_playing) {
		DEBUG_TRACE (DEBUG::Triggers, "nothing currently playing 2, reset stop_all to false\n");
		_stop_all = false;
	}

	/* audio buffer (channel) count determined by max of input and
	 * _currently_playing's channel count (if it was audio).
	 */

	ChanCount cc (DataType::AUDIO, max_chans);

	/* MIDI buffer count not changed */
	cc.set_midi (bufs.count().n_midi());

	bufs.set_count (cc);
}

int
TriggerBox::determine_next_trigger (uint32_t current)
{
	uint32_t n;
	uint32_t runnable = 0;
	std::vector<int32_t> possible_targets;

	possible_targets.reserve (TriggerBox::default_triggers_per_box);

	/* count number of triggers that can actually be run (i.e. they have a region) */

	for (uint32_t n = 0; n < all_triggers.size(); ++n) {
		if (all_triggers[n]->playable()) {
			runnable++;
		}
	}

	if (runnable == 0 || !all_triggers[current]->playable()) {
		return -1;
	}

	/* decide which of the two follow actions we're going to use (based on
	 * random number and the probability setting)
	 */

	int r = _pcg.rand (100); // 0 .. 99
	FollowAction fa;

	if (r >= all_triggers[current]->follow_action_probability()) {
		fa = all_triggers[current]->follow_action0 ();
	} else {
		fa = all_triggers[current]->follow_action1 ();
	}

	/* first switch: deal with the "special" cases where we either do
	 * nothing or just repeat the current trigger
	 */

	DEBUG_TRACE (DEBUG::Triggers, string_compose ("choose next trigger using follow action %1 given prob %2 and rnd %3\n", fa.to_string(), all_triggers[current]->follow_action_probability(), r));

	if (fa.type == FollowAction::Stop || fa.type == FollowAction::None) {
		return -1;
	}

	if (runnable == 1) {
		/* there's only 1 runnable trigger, so the "next" one
		   is the same as the current one.
		*/
		return current;
	}

	/* second switch: handle the "real" follow actions */

	switch (fa.type) {
	case FollowAction::None:
		return -1;

	case FollowAction::Again:
		return current;

	case FollowAction::ForwardTrigger:
		n = current;
		while (true) {
			++n;

			if (n >= all_triggers.size()) {
				n = 0;
			}

			if (n == current) {
				break;
			}

			if (all_triggers[n]->playable() && !all_triggers[n]->active()) {
				return n;
			}
		}
		break;

	case FollowAction::ReverseTrigger:
		n = current;
		while (true) {
			if (n == 0) {
				n = all_triggers.size() - 1;
			} else {
				n -= 1;
			}

			if (n == current) {
				break;
			}

			if (all_triggers[n]->playable() && !all_triggers[n]->active ()) {
				return n;
			}
		}
		break;

	case FollowAction::FirstTrigger:
		for (n = 0; n < all_triggers.size(); ++n) {
			if (all_triggers[n]->playable() && !all_triggers[n]->active ()) {
				return n;
			}
		}
		break;
	case FollowAction::LastTrigger:
		for (int i = all_triggers.size() - 1; i >= 0; --i) {
			if (all_triggers[i]->playable() && !all_triggers[i]->active ()) {
				return i;
			}
		}
		break;

	case FollowAction::JumpTrigger:
		for (std::size_t n = 0; n < TriggerBox::default_triggers_per_box; ++n) {
			if (fa.targets.test (n) && all_triggers[n]->playable()) {
				possible_targets.push_back (n);
			}
		}
		if (possible_targets.empty()) {
			/* nowhere to go */
			return -1;
		}
		return possible_targets[_pcg.rand (possible_targets.size())];


	/* NOTREACHED */
	case FollowAction::Stop:
		break;

	}

	return current;
}

XMLNode&
TriggerBox::get_state () const
{
	XMLNode& node (Processor::get_state ());

	node.set_property (X_("type"), X_("triggerbox"));
	node.set_property (X_("data-type"), _data_type.to_string());
	node.set_property (X_("order"), _order);
	XMLNode* trigger_child (new XMLNode (X_("Triggers")));

	{
		PBD::RWLock::ReaderLock lm (trigger_lock);
		for (auto const & t : all_triggers) {
			trigger_child->add_child_nocopy (t->get_state());
		}
	}

	node.add_child_nocopy (*trigger_child);

	return node;
}

int
TriggerBox::set_state (const XMLNode& node, int version)
{
	Processor::set_state (node, version);

	XMLNode* tnode (node.child (X_("Triggers")));
	if (!tnode) {
		return -1;
	}

	node.get_property (X_("data-type"), _data_type);
	if (_session.loading ()) {
		/* otherwise this is a copy of another track, with a column of its own */
		node.get_property (X_("order"), _order);
	}

	XMLNodeList const & tchildren (tnode->children());

	drop_triggers ();

	{
		PBD::RWLock::WriterLock lm (trigger_lock);

		for (auto const & tchild : tchildren) {
			TriggerPtr trig;

			/* Note use of a custom delete function. We cannot
			   delete the old trigger from the RT context where the
			   trigger swap will happen, so we will ask the trigger
			   helper thread to take care of it.
			*/

			if (_data_type == DataType::AUDIO) {
				trig.reset (new AudioTrigger (all_triggers.size(), *this), Trigger::request_trigger_delete);
				all_triggers.push_back (trig);
				trig->set_state (*tchild, version);
			} else if (_data_type == DataType::MIDI) {
				trig.reset (new MIDITrigger (all_triggers.size(), *this), Trigger::request_trigger_delete);
				all_triggers.push_back (trig);
				trig->set_state (*tchild, version);
			}
		}

		/* Artesa: sessions saved with fewer slots get the rest empty */
		while (all_triggers.size () < (size_t)default_triggers_per_box) {
			TriggerPtr trig;
			if (_data_type == DataType::MIDI) {
				trig.reset (new MIDITrigger (all_triggers.size (), *this), Trigger::request_trigger_delete);
			} else {
				trig.reset (new AudioTrigger (all_triggers.size (), *this), Trigger::request_trigger_delete);
			}
			all_triggers.push_back (trig);
		}
	}

	{
		int32_t n = 0;
		for (auto const & t : all_triggers) {
			n += t->playable () ? 1 : 0;
		}
		_active_slots = n;
	}

	/* Since _active_slots may have changed, we could consider sending
	 * EmptyStatusChanged, but for now we don't consider ::set_state() to
	 * be used except at session load.
	 */

	return 0;
}

MultiAllocSingleReleasePool* TriggerBox::Request::pool;

void
TriggerBox::init_pool ()
{
	/* "indirection" is because the Request struct is private, and so
	   nobody else can call its ::init_pool() static method.
	*/

	Request::init_pool ();
}

void
TriggerBox::Request::init_pool ()
{
	pool = new MultiAllocSingleReleasePool (X_("TriggerBoxRequests"), sizeof (TriggerBox::Request), 1024);
}

void*
TriggerBox::Request::operator new (size_t)
{
	return pool->alloc();
 }

void
TriggerBox::Request::operator delete (void *ptr, size_t /*size*/)
{
	return pool->release (ptr);
}

void
TriggerBox::process_requests (BufferSet& bufs)
{
	Request* r;

	while (requests.read (&r, 1) == 1) {
		process_request (bufs, r);
	}
}

void
TriggerBox::process_request (BufferSet& bufs, Request* req)
{
	switch (req->type) {
	case Request::Use:
		break;
	}

	delete req; /* back to the pool, RT-safe */
}

double
TriggerBox::position_as_fraction () const
{
	TriggerPtr cp = _currently_playing;
	if (!cp) {
		return -1;
	}
	return cp->position_as_fraction ();
}

void
TriggerBox::realtime_handle_transport_stopped ()
{
	Processor::realtime_handle_transport_stopped ();
	stop_all ();
	_currently_playing = 0;

	for (auto & trig : all_triggers) {
		trig->disarm ();
	}
}

void
TriggerBox::non_realtime_transport_stop (samplepos_t now, bool /*flush*/)
{
	DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1 (%3): non-realtime stop at %2 (lat-adjusted to %4) PO %5 OL %6\n", order(), now, this, now + playback_offset(), playback_offset(), output_latency()));

	for (auto & t : all_triggers) {
		t->shutdown_from_fwd ();
	}

	fast_forward (_session.cue_events(), now);
}

void
TriggerBox::non_realtime_locate (samplepos_t now)
{
	DEBUG_TRACE (DEBUG::Triggers, string_compose ("%1 (%3): non-realtime locate at %2 (lat-adjusted to %4) PO %5 OL %6\n", order(), now, this, now + playback_offset(), playback_offset(), output_latency()));

	for (auto & t : all_triggers) {
		if (!(t->armed() && _arm_info)) { /* Artesa: if it is, ::maybe_capture() notices, in the process thread */
			t->shutdown_from_fwd ();
		}
	}

	fast_forward (_session.cue_events(), now);
}

void
TriggerBox::tempo_map_changed ()
{
	/* Artesa: this is called by whatever thread changes the tempo, while the process thread
	 * may be using the clip. ::run_cycle() notices by itself */
}

void
TriggerBox::dump (std::ostream & ostr) const
{
	ostr << "TriggerBox " << order() << std::endl;
	for (auto const & t : all_triggers) {
		ostr << "\tTrigger " << t->index() << " state " << enum_2_string (t->state()) << std::endl;
	}
}

/* Thread */

MultiAllocSingleReleasePool* TriggerBoxThread::Request::pool = 0;

TriggerBoxThread::TriggerBoxThread ()
	: _incoming (nullptr)
	, _flushing_clips (false)
	, _xthread (true)
{
	if (pthread_create_and_store ("TriggerBox Worker", &thread, _thread_work, this)) {
		error << _("Session: could not create triggerbox thread") << endmsg;
		throw failed_constructor ();
	}
}

TriggerBoxThread::~TriggerBoxThread()
{
	void* status;
	char msg = (char) Quit;
	_xthread.deliver (msg);
	pthread_join (thread, &status);
}

void *
TriggerBoxThread::_thread_work (void* arg)
{
	SessionEvent::create_per_thread_pool ("tbthread events", 4096);
	return ((TriggerBoxThread *) arg)->thread_work ();
}

void *
TriggerBoxThread::thread_work ()
{
	while (true) {

		char msg;

		if (_xthread.receive (msg, true) >= 0) {

			if (msg == (char) Quit) {
				return (void *) 0;
				abort(); /*NOTREACHED*/
			}

			Temporal::TempoMap::fetch ();

			while (true) {
				PBD::Mutex::Lock lm (_todo_lock);
				fetch_requests ();
				if (_todo.empty ()) {
					break;
				}
				Request* req = _todo.front ();
				_todo.pop_front ();
				serve (*req);
				delete req; /* back to pool */
			}
		}
	}

	return (void *) 0;
}

void
TriggerBoxThread::fetch_requests ()
{
	std::list<Request*>::iterator const pos = _todo.end ();
	std::list<Request*> latest;
	for (Request* r = _incoming.exchange (nullptr); r; r = r->next) {
		latest.push_front (r);
	}
	_todo.splice (pos, latest);
}

void
TriggerBoxThread::serve (Request& req)
{
	switch (req.type) {
	case SetRegion:
		_current_box = req.box;
		req.box->set_region (req.slot, req.region);
		break;
	case DeleteTrigger:
		delete_trigger (req.trigger);
		break;
	case BuildSourceAndRegion:
		_current_box = &req.trigger->box ();
		build_source (req.trigger, req.duration, req.position, req.pre_capture);
		break;
	case DeletePendingSwap:
		delete req.swap;
		break;
	default:
		break;
	}
	_current_box = 0;
}

bool
TriggerBoxThread::hold_recording (Trigger& t, bool wait)
{
	if (pthread_equal (pthread_self (), thread)) {
		/* it holds the lock already, and does one thing at a time */
		return true;
	}

	if (wait) {
		_todo_lock.lock ();
	} else if (!_todo_lock.trylock ()) {
		return false;
	}

	fetch_requests ();

	for (std::list<Request*>::iterator i = _todo.begin (); i != _todo.end (); ) {
		Request* r = *i;
		if (r->type == BuildSourceAndRegion && r->trigger == &t) {
			i = _todo.erase (i);
			delete r;
		} else {
			++i;
		}
	}

	return true;
}

void
TriggerBoxThread::release_recording (bool held)
{
	if (held && !pthread_equal (pthread_self (), thread)) {
		_todo_lock.unlock ();
	}
}

void
TriggerBoxThread::forget (TriggerBox& box)
{
	/* a request can drop the last reference to a route, and we get here from there */
	const bool in_worker = pthread_equal (pthread_self (), thread);

	if (!in_worker) {
		_todo_lock.lock ();
	} else if (_current_box == &box) {
		_current_box = 0;
	}

	fetch_requests ();

	for (std::list<Request*>::iterator i = _todo.begin (); i != _todo.end (); ) {
		Request* r = *i;
		if ((r->type == SetRegion && r->box == &box) || (r->type == BuildSourceAndRegion && &r->trigger->box () == &box)) {
			i = _todo.erase (i);
			delete r;
		} else {
			++i;
		}
	}

	if (!in_worker) {
		_todo_lock.unlock ();
	}
}

void
TriggerBoxThread::clip_recording_flushed ()
{
	PBD::Mutex::Lock lm (_todo_lock);
	for (auto & t : _replaced) {
		delete t;
	}
	_replaced.clear ();
	_flushing_clips = false;
}

void
TriggerBoxThread::request_delete_pending_swap (Trigger::PendingSwap* p)
{
	TriggerBoxThread::Request* req = new TriggerBoxThread::Request (DeletePendingSwap);
	req->swap = p;
	queue_request (req);
}

void
TriggerBoxThread::queue_request (Request* req)
{
	char c = req->type;

	/* Quit is handled by simply delivering the request type (1 byte), with
	 * no payload in the FIFO. See ::thread_work() above.
	 */

	if (req->type != Quit) {
		req->next = _incoming.load ();
		while (!_incoming.compare_exchange_weak (req->next, req)) {}
	}

	_xthread.deliver (c);
}

void*
TriggerBoxThread::Request::operator new (size_t)
{
	return pool->alloc ();
}

void
TriggerBoxThread::Request::operator delete (void* ptr, size_t)
{
	pool->release (ptr);
}

void
TriggerBoxThread::Request::init_pool ()
{
	pool = new MultiAllocSingleReleasePool (X_("TriggerBoxThreadRequests"), sizeof (TriggerBoxThread::Request), 1024);
}

void
TriggerBoxThread::set_region (TriggerBox& box, uint32_t slot, std::shared_ptr<Region> r)
{
	TriggerBoxThread::Request* req = new TriggerBoxThread::Request (TriggerBoxThread::SetRegion);

	req->box = &box;
	req->slot = slot;
	req->region = r;

	queue_request (req);
}

void
TriggerBoxThread::request_delete_trigger (Trigger* t)
{
	TriggerBoxThread::Request* req = new TriggerBoxThread::Request (DeleteTrigger);
	req->trigger  = t;
	queue_request (req);
}

void
TriggerBoxThread::request_build_source (Trigger* t, Temporal::timecnt_t const & len, Temporal::timepos_t const & timeline_pos, samplecnt_t pre_capture)
{
	TriggerBoxThread::Request* req = new TriggerBoxThread::Request (BuildSourceAndRegion);
	req->trigger  = t;
	req->pre_capture = pre_capture;
	req->duration = len;
	req->position = timeline_pos;
	queue_request (req);
}

void
TriggerBoxThread::delete_trigger (Trigger* t)
{
	if (_flushing_clips || TriggerBox::clip_records.read_space ()) {
		/* Artesa: it may have played while recording clips. Those are put on the
		 * timeline when the transport stops, and what sounded was this one */
		_replaced.push_back (t);
		return;
	}
	delete t;
}

void
TriggerBoxThread::build_source (Trigger* t, Temporal::timecnt_t const & duration, Temporal::timepos_t const & pos, samplecnt_t pre_capture)
{
	MIDITrigger* mt = dynamic_cast<MIDITrigger*> (t);
	AudioTrigger* at;

	if (mt) {
		build_midi_source (mt, duration, pos, pre_capture);
	} else if ((at = dynamic_cast<AudioTrigger*> (t))) {
		build_audio_source (at, duration, pos, pre_capture);
	}
}

void
TriggerBoxThread::build_audio_source (AudioTrigger* t, Temporal::timecnt_t const & duration, Temporal::timepos_t const & pos, samplecnt_t pre_capture)
{
	Track* trk = static_cast<Track*> (t->box().owner());
	SourceList sources;

	for (uint32_t c = 0; c < t->channels(); ++c) {
		std::shared_ptr<AudioSource> as = t->box().session().create_audio_source_for_session (t->channels(), trk->name(), c);
		sources.push_back (as);
	}

	size_t n = 0;
	for (auto & src : sources) {
		std::dynamic_pointer_cast<AudioSource>(src)->write (t->raw_audio_data (n), t->raw_data_length());
		++n;
	}

	std::shared_ptr<FileSource> fs;

	SegmentDescriptor segment;
	Temporal::TempoMap::SharedPtr tmap (Temporal::TempoMap::use());
	segment.set_extent (0, t->raw_data_length());
	{
		/* Artesa: a tempo that begins right here is the one after this point */
		Temporal::Tempo tempo (tmap->tempo_at (timepos_t (pos.beats () + Temporal::Beats::ticks (1))));
		const double    len  = t->raw_data_length () - pre_capture;
		if (duration.beats () > Temporal::Beats () && len > 0) {
			const double qpm = Temporal::DoubleableBeats (duration.beats ()).to_double () * 60. * t->box().session().sample_rate () / len;
			if (fabs (qpm / tempo.quarter_notes_per_minute () - 1.) > 2e-4) {
				tempo = Temporal::Tempo (qpm, 4);
			}
		}
		segment.set_tempo (tempo);
	}
	segment.set_meter (tmap->meter_at (timepos_t (pos.beats () + Temporal::Beats::ticks (1))));

	for (auto & src : sources) {
		fs = std::dynamic_pointer_cast<FileSource> (src);
		fs->mark_immutable ();
		src->set_segment_descriptor (segment);
		SourceFactory::setup_peakfile (src, false);
	}

	fs = std::dynamic_pointer_cast<FileSource> (sources.front());
	assert (fs);

	/* now build the whole-file region */

	PropertyList plist;

	std::string region_name = region_name_from_path (fs->path(), true, false);

	plist.add (ARDOUR::Properties::start, samplepos_t (0));
	plist.add (ARDOUR::Properties::length, sources.front()->length ().samples());
	plist.add (ARDOUR::Properties::name, region_name);
	plist.add (ARDOUR::Properties::layer, 0);
	plist.add (ARDOUR::Properties::whole_file, true);
	plist.add (ARDOUR::Properties::external, false);
	plist.add (ARDOUR::Properties::opaque, true);

	std::shared_ptr<Region> whole = RegionFactory::create (sources, plist);
	/* ... and use a discrete copy as the region for the slot/trigger */
	PropertyList plist2;

	plist2.add (ARDOUR::Properties::start, pre_capture);
	plist2.add (ARDOUR::Properties::length, sources.front()->length ().samples() - pre_capture);
	plist2.add (ARDOUR::Properties::whole_file, false);

	std::shared_ptr<Region> copy (RegionFactory::create (whole, plist2));

	t->set_region_in_worker_thread_from_capture (copy);
	/* make it loop */
	t->set_follow_action0 (FollowAction::Again);
}

void
TriggerBoxThread::build_midi_source (MIDITrigger* t, Temporal::timecnt_t const & duration, Temporal::timepos_t const & pos, samplecnt_t pre_capture)
{
	Track* trk = static_cast<Track*> (t->box().owner());
	std::shared_ptr<MidiSource> ms = t->box().session().create_midi_source_for_session (trk->name());
	assert (ms);

	RTMidiBufferBeats const & rtmb = t->rt_midi_buffer();

	{
		MidiSource::WriterLock lock (ms->mutex());
		ms->mark_streaming_midi_write_started (lock, Sustained);
		size_t nevents = 0;
		for (size_t n = 0; n < rtmb.size(); ++n) {
			RTMidiBufferBeats::Item const & item (rtmb[n]);
			uint32_t sz;
			uint8_t const * const b = rtmb.bytes (item, sz);
			Evoral::Event<Temporal::Beats> ev (Evoral::MIDI_EVENT, item.timestamp, sz, b);

			ms->append_event_beats (lock, ev);
			nevents++;
		}
		ms->mark_streaming_write_completed (lock, duration);
		ms->load_model (lock);
	}

	/* now build region */

	PropertyList plist;
	SourceList sources;
	std::shared_ptr<FileSource> fs (std::dynamic_pointer_cast<FileSource> (ms));
	assert (fs);

	sources.push_back (ms);

	std::string region_name = region_name_from_path (fs->path(), true, false);

	plist.add (ARDOUR::Properties::start, timecnt_t (Temporal::BeatTime));
	plist.add (ARDOUR::Properties::length, ms->length ());
	plist.add (ARDOUR::Properties::name, region_name);
	plist.add (ARDOUR::Properties::layer, 0);
	plist.add (ARDOUR::Properties::whole_file, true);
	plist.add (ARDOUR::Properties::external, false);
	plist.add (ARDOUR::Properties::opaque, true);

	std::shared_ptr<Region> whole = RegionFactory::create (sources, plist);
	/* ... and insert a discrete copy into the playlist*/
	PropertyList plist2;

	/* the bounds that captured() has set */
	const Temporal::Beats cab (t->play_start());
	const Temporal::Beats lb (t->play_end() - t->play_start());

	plist2.add (ARDOUR::Properties::start, cab);
	plist2.add (ARDOUR::Properties::length, lb);
	plist2.add (ARDOUR::Properties::whole_file, false);

	std::shared_ptr<Region> copy (RegionFactory::create (whole, plist2));

	t->set_region_in_worker_thread_from_capture (copy);
}

std::shared_ptr<MidiBuffer>
TriggerBox::get_gui_feed_buffer () const
{
	PBD::Mutex::Lock lm (_gui_feed_reset_mutex);
	std::shared_ptr<MidiBuffer> b (new MidiBuffer (AudioEngine::instance()->raw_buffer_size (DataType::MIDI)));

	std::vector<MIDI::byte> buffer (_gui_feed_fifo.capacity());
	samplepos_t        time;
	Evoral::EventType  type;
	uint32_t           size;

	while (_gui_feed_fifo.read (&time, &type, &size, &buffer[0])) {
		b->push_back (time, type, size, &buffer[0]);
	}

	return b;
}

Temporal::Beats
TriggerBox::start_time (bool& is_set) const
{
	SlotArmInfo* ai = _arm_info.load ();
	if (!ai) {
		is_set = false;
		return Temporal::Beats();
	}

	is_set = true;
	return ai->start_beats;
}
