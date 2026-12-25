/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#include <algorithm>
#include <atomic>
#include <vector>

#include "pbd/compose.h"
#include "pbd/controllable.h"
#include "pbd/microseconds.h"
#include "pbd/mutex.h"

#include "ardour/artesa_midi_bindings.h"

#include "pbd/i18n.h"

using namespace ARDOUR;

PBD::Signal<void()> ArtesaMidiBindings::BindingsChanged;

ArtesaMidiBindings::~ArtesaMidiBindings ()
{
}

uint64_t
ArtesaMidiBindings::new_key ()
{
	static std::atomic<uint64_t> n (0);
	return ++n;
}

std::string
ArtesaMidiBinding::midi_name () const
{
	switch (event) {
		case 0x80:
		case 0x90:
			return string_compose (_("Note %1, channel %2"), number, channel + 1);
		case 0xb0:
			return string_compose (_("CC %1, channel %2"), number, channel + 1);
		case 0xc0:
			return string_compose (_("Program %1, channel %2"), number, channel + 1);
		case 0xe0:
			return string_compose (_("Pitch bend, channel %1"), channel + 1);
		default:
			return _("Other");
	}
}

typedef std::weak_ptr<PBD::Controllable> Weak;

static bool
same (Weak const& a, Weak const& b)
{
	return !a.owner_before (b) && !b.owner_before (a);
}

static PBD::Mutex                                         last_lock;
static Weak                                               last;
static Weak                                               candidates[16]; ///< since the last confirm()
static size_t                                             n_candidates = 0;
static bool                                               sure         = false; ///< since the mouse button went down
static std::vector<std::pair<Weak, PBD::microseconds_t> > restless;     ///< change by themselves; confirm() only

std::shared_ptr<PBD::Controllable>
ArtesaLastMoved::get ()
{
	PBD::Mutex::Lock lm (last_lock);
	return last.lock ();
}

void
ArtesaLastMoved::set (Weak c)
{
	PBD::Mutex::Lock lm (last_lock);
	last = c;
	sure = true;
}

void
ArtesaLastMoved::maybe (Weak const& c)
{
	PBD::Mutex::Lock lm (last_lock, PBD::Mutex::TryLock);
	if (!lm.locked () || n_candidates == 16) {
		return;
	}
	for (size_t i = 0; i < n_candidates; ++i) {
		if (same (candidates[i], c)) {
			return;
		}
	}
	candidates[n_candidates++] = c;
}

void
ArtesaLastMoved::confirm (bool by_user)
{
	PBD::microseconds_t const now = PBD::get_microseconds ();
	PBD::Mutex::Lock          lm (last_lock);

	restless.erase (std::remove_if (restless.begin (), restless.end (), [now] (auto const& r) { return now - r.second > 3000000 || r.first.expired (); }), restless.end ());

	for (size_t i = 0; i < n_candidates; ++i) {
		Weak const c = candidates[i];
		candidates[i].reset ();
		auto r = std::find_if (restless.begin (), restless.end (), [&c] (auto const& x) { return same (x.first, c); });
		if (r != restless.end ()) {
			r->second = now;
		} else if (!by_user) {
			restless.push_back (std::make_pair (c, now));
		} else if (!sure && !c.expired ()) {
			last = c;
		}
	}
	n_candidates = 0;
	if (!by_user) {
		sure = false;
	}
}
