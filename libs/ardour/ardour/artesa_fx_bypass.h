/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#pragma once

#include <atomic>
#include <list>
#include <memory>
#include <string>
#include <vector>

#include "pbd/signals.h"

#include "ardour/artesa_compare.h"
#include "ardour/libardour_visibility.h"
#include "ardour/types.h"

namespace ARDOUR {

class BufferSet;
class PluginInsert;
class Processor;
class Session;

/** Artesa: hear a track or bus without its plugins, at once and at the same loudness.
 *
 * The plugins go on running, so there is no click, no change of latency, and
 * their loudness is known. What was before them takes the place of what comes
 * out of them. The fader, sends and inserts stay as they are; an instrument
 * and what is before it, too: there are several parts if there is something
 * between plugins.
 *
 * What is heard is also what is exported and bounced. */
class LIBARDOUR_API ArtesaFXBypass
{
public:
	typedef std::list<std::shared_ptr<Processor> > ProcessorList;

	struct Part {
		Processor*                                   first = 0;
		Processor*                                   last  = 0;
		std::vector<std::shared_ptr<PluginInsert> >  plugins;
		std::vector<int>                             source; ///< per output, which input is it without plugins
		std::shared_ptr<ArtesaCompare>               compare;
		samplecnt_t                                  capacity = 0;
	};
	typedef std::vector<Part> Parts;

	ArtesaFXBypass (Session&);

	/* GUI */
	void set_bypassed (bool yn)
	{
		_bypassed = yn;
		_touched  = true; /* go on measuring: it will be wanted again */
	}
	bool bypassed () const { return _bypassed; }
	void arm (bool yn) { _armed += yn ? 1 : -1; } ///< measure, to be ready; counted
	bool used () const { return _used; }
	void use () { _used = true; }                 ///< from now on, build() makes what it takes

	/** @return the parts for these processors; keeps what can be kept. */
	Parts build (ProcessorList const&) const;
	/** the process and processor locks are held; hands back the old ones */
	void swap (Parts&);

	bool any () const { return _any; }            ///< there are plugins to bypass
	bool gain_db (float&) const;                  ///< all parts together; false if not known

	std::string gains () const;
	void        set_gains (std::string const&);

	/* process thread, or what bounces instead of it */
	void begin (bool offline, samplepos_t start, pframes_t);
	void before (Processor*, BufferSet&, pframes_t);
	void after (Processor*, BufferSet&, pframes_t); ///< with the number of buffers that it left

private:
	Session&                  _session;
	Parts                     _parts;
	std::vector<float>        _saved; ///< gains from the session file
	bool                      _used;
	bool                      _any;
	bool                      _offline;
	bool                      _on; ///< in this cycle
	samplepos_t               _next;
	std::atomic<bool>         _bypassed;
	std::atomic<bool>         _touched;
	std::atomic<int>          _armed;
	std::atomic<bool>         _changed;
	PBD::ScopedConnectionList _params;
};

} // namespace ARDOUR
