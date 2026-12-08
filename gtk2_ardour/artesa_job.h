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
#include <functional>
#include <mutex>
#include <string>
#include <thread>

#include <sigc++/connection.h>

namespace Gtk {
	class ProgressBar;
}

/** Artesa: one background job for a dialog (AI, restoration, downloads).
 *
 * `work` runs on a worker thread and reports progress through the callback
 * it gets (which returns false once the user cancels). `done` is called on
 * the GUI thread when it has finished, with the result. The progress bar,
 * if given, is updated from the GUI thread. */
class ArtesaJob
{
public:
	typedef std::function<bool (double)> Progress;
	typedef std::function<bool (Progress const&, std::string& error)> Work;
	typedef std::function<void (bool ok, std::string const& error)> Done;

	ArtesaJob ();
	~ArtesaJob (); ///< cancels and waits for the worker

	/** False if a job is already running. */
	bool start (Work work, Done done, Gtk::ProgressBar* bar = 0);
	void cancel () { _cancel = true; }
	/** A line of text for the progress bar (any thread). */
	void set_text (std::string const&);
	bool running () const { return _running; }
	bool cancel_requested () const { return _cancel; }

private:
	bool poll ();

	std::thread         _thread;
	std::atomic<bool>   _running;
	std::atomic<bool>   _done;
	std::atomic<bool>   _cancel;
	std::atomic<double> _fraction;
	std::mutex          _lock;
	bool                _ok;
	std::string         _error;
	std::string         _text;
	Done                _on_done;
	Gtk::ProgressBar*   _bar;
	sigc::connection    _poll;
};
