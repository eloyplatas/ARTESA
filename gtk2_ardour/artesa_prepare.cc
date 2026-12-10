/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <vector>

#include <sys/wait.h>
#include <unistd.h>

#include <glibmm/miscutils.h>
#include <glibmm/spawn.h>

#include "pbd/file_utils.h"
#include "pbd/search_path.h"

#include "ardour/filesystem_paths.h"

#include "artesa_prepare.h"

#include "pbd/i18n.h"

using std::string;

bool
ArtesaPrepare::find (string& python, string& script, string& error)
{
	PBD::Searchpath sp (ARDOUR::ardour_data_search_path ());
	sp.add_subdirectory_to_paths ("artesa_ai");
	if (!PBD::find_file (sp, "prepare.py", script)) {
		error = _("Cannot find artesa_ai/prepare.py in Artesa's data folders.");
		return false;
	}
	python = Glib::find_program_in_path ("python3");
	if (python.empty ()) {
		error = _("Python 3 is needed to prepare the AI models: sudo apt install python3 python3-venv");
		return false;
	}
	return true;
}

bool
ArtesaPrepare::run (string const& python, string const& script, string const& id, string const& out_dir,
                    ArtesaJob& job, ArtesaJob::Progress const& p, string& err)
{
	std::vector<string> argv = { python, "-u", script, "--model", id, "--out-dir", out_dir };
	GPid pid    = 0;
	int  out_fd = -1;
	try {
		Glib::spawn_async_with_pipes (string (), argv, Glib::SPAWN_DO_NOT_REAP_CHILD,
		                              [] () {
			                              setpgid (0, 0); /* own group: cancel stops pip too */
			                              dup2 (STDOUT_FILENO, STDERR_FILENO);
		                              },
		                              &pid, 0, &out_fd, 0);
	} catch (Glib::Error const& e) {
		err = e.what ();
		return false;
	}
	FILE*              f = fdopen (out_fd, "r");
	std::deque<string> tail;
	char               line[4096];
	bool               cancelled = false;
	while (f && fgets (line, sizeof (line), f)) {
		string l (line);
		while (!l.empty () && (l.back () == '\n' || l.back () == '\r')) {
			l.pop_back ();
		}
		if (l.compare (0, 9, "PROGRESS ") == 0) {
			char*        end = 0;
			double const fr  = strtod (l.c_str () + 9, &end);
			string const txt = end && *end ? string (end + 1) : string ();
			job.set_text (txt);
			if (!p (fr) && !cancelled) {
				cancelled = true;
				kill (-pid, SIGTERM);
			}
		} else if (!l.empty ()) {
			tail.push_back (l);
			if (tail.size () > 12) {
				tail.pop_front ();
			}
		}
		if (!cancelled && job.cancel_requested ()) {
			cancelled = true;
			kill (-pid, SIGTERM);
		}
	}
	if (f) {
		fclose (f);
	}
	int status = 0;
	waitpid (pid, &status, 0);
	Glib::spawn_close_pid (pid);
	if (cancelled) {
		err = "cancelled";
		return false;
	}
	if (!WIFEXITED (status) || WEXITSTATUS (status) != 0) {
		for (auto const& t : tail) {
			err += t + "\n";
		}
		if (err.empty ()) {
			err = "prepare.py failed";
		}
		return false;
	}
	return true;
}
