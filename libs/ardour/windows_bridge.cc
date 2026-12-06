/*
 * Copyright (C) 2026 Artesa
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
 */

#include <cstdlib>
#include <filesystem>
#include <regex>
#include <sstream>
#include <thread>

#include <sys/wait.h>
#include <unistd.h>

#include <glibmm/miscutils.h>
#include <glibmm/spawn.h>
#include <glibmm/fileutils.h>

#include "pbd/compose.h"
#include "pbd/error.h"
#include "pbd/tokenizer.h"

#include "ardour/rc_configuration.h"
#include "ardour/windows_bridge.h"

#include "pbd/i18n.h"

using namespace ARDOUR;
using namespace PBD;
namespace fs = std::filesystem;

/* yabridge merged its fix for Wine >= 9.22 (editor embedding / mouse input)
 * 47 commits after the 5.1.1 tag (merge of branch 'new-wine10-embedding'). */
static const int yabridge_wine922_fix_commits = 47;

WindowsBridge::Status::Status ()
	: wine_found (false)
	, wine_staging (false)
	, wine_major (0)
	, wine_minor (0)
	, wine_custom (false)
	, yabridge_found (false)
	, yb_major (0)
	, yb_minor (0)
	, yb_micro (0)
	, yb_commits (0)
	, verdict (NotChecked)
	, syncing (false)
	, has_synced (false)
	, last_sync_ok (false)
	, last_sync_time (0)
	, last_sync_changes (0)
{
}

WindowsBridge&
WindowsBridge::instance ()
{
	static WindowsBridge* bridge = new WindowsBridge (); /* intentionally leaked: a detached worker may still run at exit */
	return *bridge;
}

WindowsBridge::WindowsBridge ()
	: _busy (false)
	, _env_saved (false)
{
}

std::string
WindowsBridge::verdict_name (Verdict v)
{
	switch (v) {
		case Missing:     return _("Not available");
		case Bad:         return _("Does not work");
		case Warning:     return _("Might not work");
		case Ok:          return _("Should work");
		case Recommended: return _("Recommended combination");
		default:          return _("Not checked yet");
	}
}

/* ****************************************************************************/

namespace {

struct SavedEnv {
	bool        had;
	std::string value;
	void save (char const* name) {
		char const* v = getenv (name);
		had = v != 0;
		value = v ? v : "";
	}
	void restore (char const* name) const {
		if (had) {
			setenv (name, value.c_str (), 1);
		} else {
			unsetenv (name);
		}
	}
};

SavedEnv saved_path, saved_wineloader, saved_wineserver, saved_wineprefix;
std::string configured_yabridgectl;

bool
is_executable (std::string const& p)
{
	return !p.empty () && Glib::file_test (p, Glib::FILE_TEST_IS_REGULAR) && access (p.c_str (), X_OK) == 0;
}

/** Run a program, capture stdout+stderr. Returns false if it could not be started. */
bool
run (std::vector<std::string> const& argv, std::string& out, int& exit_code)
{
	out.clear ();
	exit_code = -1;
	try {
		std::string err;
		int         wstatus = 0;
		Glib::spawn_sync ("", argv, Glib::SPAWN_SEARCH_PATH, Glib::SlotSpawnChildSetup (), &out, &err, &wstatus);
		out += err;
		exit_code = WIFEXITED (wstatus) ? WEXITSTATUS (wstatus) : -1;
		return true;
	} catch (Glib::SpawnError const& e) {
		out = e.what ();
		return false;
	}
}

std::string
first_line (std::string const& s)
{
	std::string::size_type n = s.find ('\n');
	std::string l = n == std::string::npos ? s : s.substr (0, n);
	while (!l.empty () && (l.back () == '\r' || l.back () == ' ')) {
		l.pop_back ();
	}
	return l;
}

/** Resolve the "Wine" preference: a wine binary, or a folder holding bin/wine or wine. */
std::string
resolve_wine (std::string const& cfg)
{
	if (cfg.empty ()) {
		return "";
	}
	std::string p = cfg;
	if (p.size () > 1 && p[0] == '~' && p[1] == '/') {
		p = Glib::build_filename (Glib::get_home_dir (), p.substr (2));
	}
	if (Glib::file_test (p, Glib::FILE_TEST_IS_DIR)) {
		std::string const c1 = Glib::build_filename (p, "bin", "wine");
		std::string const c2 = Glib::build_filename (p, "wine");
		if (is_executable (c1)) {
			return c1;
		}
		if (is_executable (c2)) {
			return c2;
		}
		return "";
	}
	return is_executable (p) ? p : "";
}

} // anon namespace

/* ****************************************************************************/

void
WindowsBridge::apply_environment ()
{
	if (!_env_saved) {
		saved_path.save ("PATH");
		saved_wineloader.save ("WINELOADER");
		saved_wineserver.save ("WINESERVER");
		saved_wineprefix.save ("WINEPREFIX");
		_env_saved = true;
	}

	saved_path.restore ("PATH");
	saved_wineloader.restore ("WINELOADER");
	saved_wineserver.restore ("WINESERVER");
	saved_wineprefix.restore ("WINEPREFIX");

	{
		Mutex::Lock lm (_lock);
		configured_yabridgectl = Config->get_windows_bridge_yabridgectl ();
	}

	if (!Config->get_use_windows_bridge ()) {
		return;
	}

	/* Artesa's own Wine for Windows plugins */
	std::string const wine = resolve_wine (Config->get_windows_bridge_wine ());
	if (!wine.empty ()) {
		std::string const bindir = Glib::path_get_dirname (wine);
		setenv ("WINELOADER", wine.c_str (), 1);
		std::string const server = Glib::build_filename (bindir, "wineserver");
		if (is_executable (server)) {
			setenv ("WINESERVER", server.c_str (), 1);
		}
		std::string path = bindir;
		if (saved_path.had && !saved_path.value.empty ()) {
			path += ":" + saved_path.value;
		}
		setenv ("PATH", path.c_str (), 1);
	} else if (!Config->get_windows_bridge_wine ().empty ()) {
		warning << string_compose (_("Windows plugins: the configured Wine '%1' was not found, using the system's Wine"),
		                           Config->get_windows_bridge_wine ())
		        << endmsg;
	}

	/* Artesa's own prefix (otherwise yabridge uses the prefix each plugin is installed in) */
	std::string prefix = Config->get_windows_bridge_wineprefix ();
	if (!prefix.empty ()) {
		if (prefix.size () > 1 && prefix[0] == '~' && prefix[1] == '/') {
			prefix = Glib::build_filename (Glib::get_home_dir (), prefix.substr (2));
		}
		setenv ("WINEPREFIX", prefix.c_str (), 1);
	}

	/* yabridgectl puts bridged VST2 plugins in ~/.vst/yabridge, which is not in
	 * the default LXVST search path. (~/.vst3 is always scanned for VST3.) */
	std::string lxvst = Config->get_plugin_path_lxvst ();
	if (lxvst != X_("@default@")) {
		std::string const ybvst = Glib::build_filename (Glib::get_home_dir (), ".vst", "yabridge");
		std::vector<std::string> parts;
		tokenize (lxvst, std::string (G_SEARCHPATH_SEPARATOR_S), std::back_inserter (parts), true);
		bool found = false;
		for (auto const& p : parts) {
			if (p == ybvst || p == "~/.vst/yabridge" || p == "~/.vst" || p == Glib::build_filename (Glib::get_home_dir (), ".vst")) {
				found = true;
				break;
			}
		}
		if (!found) {
			Config->set_plugin_path_lxvst (lxvst.empty () ? ybvst : lxvst + G_SEARCHPATH_SEPARATOR_S + ybvst);
		}
	}
}

/* ****************************************************************************/

WindowsBridge::Status
WindowsBridge::status () const
{
	Mutex::Lock lm (_lock);
	return _status;
}

bool
WindowsBridge::refresh (bool sync_if_changed, bool force_sync, std::string const& known_signature)
{
	bool expected = false;
	if (!_busy.compare_exchange_strong (expected, true)) {
		return false;
	}
	std::thread (&WindowsBridge::worker, this, sync_if_changed, force_sync, known_signature).detach ();
	return true;
}

bool
WindowsBridge::poll (std::string const& known_signature)
{
	bool expected = false;
	if (!_busy.compare_exchange_strong (expected, true)) {
		return false;
	}
	std::vector<std::string> dirs;
	{
		Mutex::Lock lm (_lock);
		dirs = _dirs;
	}
	std::thread ([this, dirs, known_signature] () {
		std::string const sig = folders_signature (dirs);
		if (sig == known_signature) {
			_busy = false;
			return;
		}
		/* something was installed or removed: re-detect and sync */
		worker (true, false, known_signature);
	}).detach ();
	return true;
}

void
WindowsBridge::worker (bool sync_if_changed, bool force_sync, std::string known_signature)
{
	Status s;
	{
		Mutex::Lock lm (_lock);
		s = _status;
	}

	detect (s);
	judge (s);
	read_folders (s);

	bool const do_sync = s.yabridge_found && (force_sync || (sync_if_changed && s.signature != known_signature));

	if (do_sync) {
		s.syncing = true;
		{
			Mutex::Lock lm (_lock);
			_status = s;
		}
		Changed (); /* EMIT SIGNAL */

		run_sync (s);
		read_folders (s);
		s.syncing = false;
	}

	{
		Mutex::Lock lm (_lock);
		_status = s;
	}

	_busy = false;

	Changed (); /* EMIT SIGNAL */

	if (do_sync && s.last_sync_changes > 0) {
		PluginsSynced (s.last_sync_changes); /* EMIT SIGNAL */
	}
}

std::string
WindowsBridge::find_yabridgectl () const
{
	std::string cfg;
	{
		Mutex::Lock lm (_lock);
		cfg = configured_yabridgectl;
	}
	if (!cfg.empty ()) {
		if (cfg.size () > 1 && cfg[0] == '~' && cfg[1] == '/') {
			cfg = Glib::build_filename (Glib::get_home_dir (), cfg.substr (2));
		}
		if (Glib::file_test (cfg, Glib::FILE_TEST_IS_DIR)) {
			cfg = Glib::build_filename (cfg, "yabridgectl");
		}
		if (is_executable (cfg)) {
			return cfg;
		}
	}
	/* where yabridge's own install instructions put it */
	std::string const local = Glib::build_filename (Glib::get_home_dir (), ".local", "share", "yabridge", "yabridgectl");
	if (is_executable (local)) {
		return local;
	}
	return Glib::find_program_in_path ("yabridgectl");
}

void
WindowsBridge::detect (Status& s)
{
	std::string out;
	int         rv;
	std::smatch m;

	/* Wine: yabridge uses WINELOADER if set and executable, else `wine` from PATH */
	s.wine_found   = false;
	s.wine_custom  = false;
	s.wine_version.clear ();
	s.wine_major = s.wine_minor = 0;
	s.wine_staging = false;

	char const* wl = getenv ("WINELOADER");
	if (wl && is_executable (wl)) {
		s.wine_path   = wl;
		s.wine_custom = Config->get_use_windows_bridge () && !Config->get_windows_bridge_wine ().empty ();
	} else {
		s.wine_path = Glib::find_program_in_path ("wine");
	}

	if (!s.wine_path.empty () && run ({ s.wine_path, "--version" }, out, rv) && rv == 0) {
		s.wine_version = first_line (out);
		static const std::regex re ("([0-9]+)\\.([0-9]+)");
		if (std::regex_search (s.wine_version, m, re)) {
			s.wine_found = true;
			s.wine_major = atoi (m[1].str ().c_str ());
			s.wine_minor = atoi (m[2].str ().c_str ());
		}
		s.wine_staging = s.wine_version.find ("Staging") != std::string::npos || s.wine_version.find ("staging") != std::string::npos;
	}

	char const* wp = getenv ("WINEPREFIX");
	s.wineprefix = wp ? wp : "";

	/* yabridge */
	s.yabridge_found = false;
	s.yabridge_version.clear ();
	s.yb_major = s.yb_minor = s.yb_micro = s.yb_commits = 0;
	s.yabridgectl_path = find_yabridgectl ();

	if (!s.yabridgectl_path.empty () && run ({ s.yabridgectl_path, "--version" }, out, rv) && rv == 0) {
		s.yabridge_version = first_line (out);
		/* "yabridgectl 5.1.1" or, for development builds, "yabridgectl 5.1.1-72-g7529c2d6" */
		static const std::regex re ("([0-9]+)\\.([0-9]+)\\.([0-9]+)(-([0-9]+)-g[0-9a-f]+)?");
		if (std::regex_search (s.yabridge_version, m, re)) {
			s.yabridge_found = true;
			s.yb_major = atoi (m[1].str ().c_str ());
			s.yb_minor = atoi (m[2].str ().c_str ());
			s.yb_micro = atoi (m[3].str ().c_str ());
			s.yb_commits = m[5].matched ? atoi (m[5].str ().c_str ()) : 0;
		}
	}
}

void
WindowsBridge::judge (Status& s)
{
	if (!s.wine_found && !s.yabridge_found) {
		s.verdict      = Missing;
		s.verdict_text = _("Neither Wine nor yabridge were found. Install both to use Windows plugins.");
		return;
	}
	if (!s.yabridge_found) {
		s.verdict      = Missing;
		s.verdict_text = _("yabridge was not found (looked for yabridgectl in ~/.local/share/yabridge and in PATH).");
		return;
	}
	if (!s.wine_found) {
		s.verdict      = Missing;
		s.verdict_text = _("Wine was not found (looked for 'wine' in PATH).");
		return;
	}

	int const yb = s.yb_major * 10000 + s.yb_minor * 100 + s.yb_micro;
	bool const release      = s.yb_commits == 0;
	bool const wine_ge_922  = s.wine_major > 9 || (s.wine_major == 9 && s.wine_minor >= 22);
	bool const has_922_fix  = yb > 50101 || (yb == 50101 && s.yb_commits >= yabridge_wine922_fix_commits);

	std::string staging_note;
	if (!s.wine_staging) {
		staging_note = _(" yabridge recommends Wine Staging.");
	}

	if (wine_ge_922) {
		if (yb <= 50101 && release) {
			s.verdict      = Bad;
			s.verdict_text = string_compose (
			    _("yabridge %1.%2.%3 does not work with Wine %4.%5: plugin windows do not respond to the mouse. "
			      "Use Wine Staging 9.21, or a yabridge development build (5.1.1-%6 or later)."),
			    s.yb_major, s.yb_minor, s.yb_micro, s.wine_major, s.wine_minor, yabridge_wine922_fix_commits);
		} else if (!has_922_fix) {
			s.verdict      = Warning;
			s.verdict_text = string_compose (
			    _("This yabridge development build may predate the fix for Wine 9.22 and later (included from 5.1.1-%1). "
			      "If plugin windows ignore the mouse, update yabridge."),
			    yabridge_wine922_fix_commits);
		} else {
			s.verdict      = Ok;
			s.verdict_text = _("This yabridge includes the fix for Wine 9.22 and later.");
			if (s.wine_major >= 11) {
				s.verdict_text += _(" Wine 11 still has open issues with some plugins (e.g. WebView2 editors, some VST3 editors on Wayland); keep a fallback.");
			}
			s.verdict_text += staging_note;
		}
		return;
	}

	/* Wine <= 9.21 */
	if (s.wine_major == 9 && s.wine_minor == 21 && s.wine_staging && yb == 50101 && release) {
		s.verdict      = Recommended;
		s.verdict_text = _("Wine Staging 9.21 with yabridge 5.1.1: the combination yabridge is tested with. "
		                   "Do not upgrade Wine past 9.21 with this yabridge.");
	} else if (release) {
		s.verdict      = Ok;
		s.verdict_text = _("This combination should work. Do not upgrade Wine past 9.21 with this yabridge release.") + staging_note;
	} else {
		s.verdict      = Ok;
		s.verdict_text = _("Should work: this yabridge development build also supports newer Wine, but it is less tested with Wine 9.21 and older.") + staging_note;
	}
}

void
WindowsBridge::read_folders (Status& s)
{
	s.folders.clear ();
	s.status_error.clear ();

	std::vector<std::string> dirs;

	if (s.yabridge_found) {
		std::string out;
		int         rv;
		if (!run ({ s.yabridgectl_path, "status" }, out, rv) || rv != 0) {
			s.status_error = first_line (out);
		} else {
			/* folder lines: "/path/to/folder/"
			 * plugin lines: "  Name.dll :: VST2, 64-bit, synced"
			 *               "  Name.vst3 :: VST3, bundle, 64-bit, not yet synced" */
			std::istringstream ss (out);
			std::string        line;
			while (std::getline (ss, line)) {
				if (!line.empty () && line.back () == '\r') {
					line.pop_back ();
				}
				if (line.size () > 1 && line[0] == '/' && line.back () == '/') {
					Folder f;
					f.path = line.substr (0, line.size () - 1);
					s.folders.push_back (f);
					dirs.push_back (f.path);
					continue;
				}
				if (s.folders.empty () || line.compare (0, 2, "  ") != 0) {
					continue;
				}
				std::string::size_type sep = line.find (" :: ");
				if (sep == std::string::npos) {
					continue;
				}
				Plugin p;
				p.name = line.substr (2, sep - 2);
				std::string const info = line.substr (sep + 4);
				p.synced = info.find ("not yet synced") == std::string::npos && info.find ("synced") != std::string::npos;
				std::vector<std::string> fields;
				tokenize (info, std::string (","), std::back_inserter (fields), true);
				for (auto& f : fields) {
					while (!f.empty () && f[0] == ' ') {
						f.erase (0, 1);
					}
				}
				if (!fields.empty ()) {
					p.format = fields[0];
				}
				for (auto const& f : fields) {
					if (f.find ("-bit") != std::string::npos) {
						p.arch = f;
					}
				}
				s.folders.back ().plugins.push_back (p);
			}
		}
	}

	s.signature = folders_signature (dirs);

	Mutex::Lock lm (_lock);
	_dirs = dirs;
}

bool
WindowsBridge::run_sync (Status& s)
{
	std::string out;
	int         rv;
	bool const  started = run ({ s.yabridgectl_path, "sync", "--prune" }, out, rv);

	s.has_synced        = true;
	s.last_sync_time    = time (0);
	s.last_sync_log     = out;
	/* the post-installation check may fail (e.g. Wine not set up yet) after
	 * the plugins have been set up; that is not a failed sync */
	s.last_sync_ok      = started && (rv == 0 || out.find ("Finished setting up") != std::string::npos);
	s.last_sync_changes = 0;

	std::smatch m;
	static const std::regex re_new ("\\(([0-9]+) new\\)");
	static const std::regex re_removed ("Removing ([0-9]+) leftover");
	if (std::regex_search (out, m, re_new)) {
		s.last_sync_changes += atoi (m[1].str ().c_str ());
	}
	if (std::regex_search (out, m, re_removed)) {
		s.last_sync_changes += atoi (m[1].str ().c_str ());
	}

	if (s.last_sync_ok) {
		info << string_compose (_("Windows plugins: yabridgectl sync done (%1 new or removed)"), s.last_sync_changes) << endmsg;
	} else {
		warning << string_compose (_("Windows plugins: yabridgectl sync failed: %1"), first_line (out)) << endmsg;
	}
	return s.last_sync_ok;
}

std::string
WindowsBridge::folders_signature (std::vector<std::string> const& dirs)
{
	/* FNV-1a over path, size and mtime of every plugin binary in the folders */
	uint64_t h     = 1469598103934665603ULL;
	size_t   count = 0;
	auto mix = [&h] (std::string const& str) {
		for (unsigned char c : str) {
			h ^= c;
			h *= 1099511628211ULL;
		}
	};

	for (auto const& d : dirs) {
		mix (d);
		std::error_code ec;
		fs::recursive_directory_iterator it (d, fs::directory_options::skip_permission_denied, ec);
		if (ec) {
			mix ("!");
			continue;
		}
		for (; it != fs::recursive_directory_iterator (); it.increment (ec)) {
			if (ec) {
				break;
			}
			if (it.depth () > 8) {
				it.disable_recursion_pending ();
				continue;
			}
			if (!it->is_regular_file (ec)) {
				continue;
			}
			std::string ext = it->path ().extension ().string ();
			for (auto& c : ext) {
				c = tolower (c);
			}
			if (ext != ".dll" && ext != ".vst3" && ext != ".clap") {
				continue;
			}
			std::error_code e2;
			auto const sz = it->file_size (e2);
			auto const mt = it->last_write_time (e2).time_since_epoch ().count ();
			mix (it->path ().string ());
			mix (std::to_string (sz));
			mix (std::to_string ((long long)mt));
			if (++count > 50000) {
				break;
			}
		}
	}
	char buf[32];
	snprintf (buf, sizeof (buf), "%016llx", (unsigned long long)h);
	return buf;
}
