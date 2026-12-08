/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#include <algorithm>

#include <glibmm/main.h>
#include <ytkmm/progressbar.h>

#include "pbd/compose.h"

#include "artesa_job.h"

ArtesaJob::ArtesaJob ()
	: _running (false)
	, _done (false)
	, _cancel (false)
	, _fraction (0)
	, _ok (false)
	, _bar (0)
{
}

ArtesaJob::~ArtesaJob ()
{
	_cancel = true;
	_poll.disconnect ();
	if (_thread.joinable ()) {
		_thread.join ();
	}
}

bool
ArtesaJob::start (Work work, Done done, Gtk::ProgressBar* bar)
{
	if (_running) {
		return false;
	}
	if (_thread.joinable ()) {
		_thread.join ();
	}
	_running  = true;
	_done     = false;
	_cancel   = false;
	_fraction = 0;
	_on_done  = done;
	_bar      = bar;
	{
		std::lock_guard<std::mutex> lm (_lock);
		_text.clear ();
	}
	if (_bar) {
		_bar->set_fraction (0);
		_bar->set_text ("0%");
	}
	_thread = std::thread ([this, work] () {
		std::string err;
		bool ok = work ([this] (double f) { _fraction = f; return !_cancel; }, err);
		if (!ok && _cancel && err.empty ()) {
			err = "cancelled";
		}
		{
			std::lock_guard<std::mutex> lm (_lock);
			_ok    = ok;
			_error = err;
		}
		_done = true;
	});
	_poll = Glib::signal_timeout ().connect (sigc::mem_fun (*this, &ArtesaJob::poll), 100);
	return true;
}

void
ArtesaJob::set_text (std::string const& t)
{
	std::lock_guard<std::mutex> lm (_lock);
	_text = t;
}

bool
ArtesaJob::poll ()
{
	double const f = std::max (0.0, std::min (1.0, (double)_fraction));
	if (_bar) {
		std::string t;
		{
			std::lock_guard<std::mutex> lm (_lock);
			t = _text;
		}
		_bar->set_fraction (f);
		_bar->set_text (t.empty () ? string_compose ("%1%%", (int)(100 * f)) : string_compose ("%1%% - %2", (int)(100 * f), t));
	}
	if (!_done) {
		return true;
	}
	if (_thread.joinable ()) {
		_thread.join ();
	}
	bool ok;
	std::string err;
	{
		std::lock_guard<std::mutex> lm (_lock);
		ok  = _ok;
		err = _error;
	}
	_running = false;
	Done d = _on_done;
	_on_done = Done ();
	if (d) {
		d (ok, err); /* may start the next job */
	}
	return false;
}
