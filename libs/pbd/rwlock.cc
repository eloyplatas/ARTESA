/*
 * Copyright (C) 2026 Robin Gareus <robin@gareus.org>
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

#include <utility>
#include <vector>

#include "pbd/rwlock.h"

using namespace PBD;

namespace {

/** The locks that this thread holds for reading, and how many times. They are few. */
struct Held : public std::vector<std::pair<void const*, unsigned int> > {
	Held () { reserve (32); }

	iterator find (void const* l)
	{
		iterator i = begin ();
		while (i != end () && i->first != l) {
			++i;
		}
		return i;
	}
};

thread_local Held held;

} // namespace

void
RWLock::shared_recursive_mutex::lock_shared ()
{
	Held::iterator i = held.find (this);
	if (i != held.end ()) {
		++i->second;
		return;
	}
	std::shared_mutex::lock_shared ();
	held.push_back (std::make_pair (this, 1));
}

bool
RWLock::shared_recursive_mutex::try_lock_shared ()
{
	Held::iterator i = held.find (this);
	if (i != held.end ()) {
		++i->second;
		return true;
	}
	if (!std::shared_mutex::try_lock_shared ()) {
		return false;
	}
	held.push_back (std::make_pair (this, 1));
	return true;
}

void
RWLock::shared_recursive_mutex::unlock_shared ()
{
	Held::iterator i = held.find (this);
	if (i == held.end ()) {
		/* taken by another thread */
		std::shared_mutex::unlock_shared ();
		return;
	}
	if (--i->second == 0) {
		*i = held.back ();
		held.pop_back ();
		std::shared_mutex::unlock_shared ();
	}
}

RWLock::RWLock ()
{
}

RWLock::~RWLock ()
{
}

RWLock::ReaderLock::ReaderLock (RWLock& rwlock, RWLock::LockFlags m)
	: _rwlock (rwlock)
	, _locked (false)
{
	switch (m) {
		case Lock:
			acquire ();
			break;
		case TryLock:
			try_acquire ();
			break;
		case NotLock:
			break;
	}
}

RWLock::ReaderLock::~ReaderLock ()
{
	if (_locked) {
		_rwlock.reader_unlock ();
	}
}

RWLock::WriterLock::WriterLock (RWLock& rwlock, RWLock::LockFlags m)
	: _rwlock (rwlock)
	, _locked (false)
{
	switch (m) {
		case Lock:
			acquire ();
			break;
		case TryLock:
			try_acquire ();
			break;
		case NotLock:
			break;
	}
}

RWLock::WriterLock::~WriterLock ()
{
	if (_locked) {
		_rwlock.writer_unlock ();
	}
}
