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

#pragma once

#include <atomic>
#include <ctime>
#include <string>
#include <vector>

#include "pbd/mutex.h"
#include "pbd/signals.h"

#include "ardour/libardour_visibility.h"

namespace ARDOUR {

/** Artesa: bridge to Windows plugins through the system's Wine and yabridge.
 *
 * Nothing is bundled: Artesa finds `wine` and `yabridgectl`, reports their
 * versions, warns about known-bad combinations, keeps the yabridge plugin
 * folders in sync (`yabridgectl sync`) and can run Windows plugins with a
 * Wine build and prefix of its own (WINELOADER / WINEPREFIX), leaving the
 * system's setup untouched for other hosts.
 *
 * All slow work (spawning processes, walking plugin folders) happens on a
 * worker thread; the GUI reads a snapshot with status() and listens to
 * Changed.
 */
class LIBARDOUR_API WindowsBridge
{
public:
	struct Plugin {
		std::string name;
		std::string format; ///< VST2, VST3, CLAP
		std::string arch;   ///< 64-bit, 32-bit
		bool        synced;
	};

	struct Folder {
		std::string         path;
		std::vector<Plugin> plugins;
	};

	enum Verdict {
		NotChecked,
		Missing,     ///< wine and/or yabridge not found
		Bad,         ///< known not to work
		Warning,     ///< might not work, untested
		Ok,          ///< expected to work
		Recommended, ///< the combination yabridge itself is tested with
	};

	struct Status {
		Status ();

		bool        wine_found;
		std::string wine_path;     ///< binary that is used (WINELOADER or `wine` in PATH)
		std::string wine_version;  ///< as printed by `wine --version`
		bool        wine_staging;
		int         wine_major;
		int         wine_minor;
		bool        wine_custom;   ///< Artesa uses its own Wine, not the system's

		bool        yabridge_found;
		std::string yabridgectl_path;
		std::string yabridge_version; ///< as printed by `yabridgectl --version`
		int         yb_major;
		int         yb_minor;
		int         yb_micro;
		int         yb_commits;       ///< > 0 for development builds (git describe)

		std::string wineprefix;    ///< prefix forced by Artesa, empty = per plugin

		Verdict     verdict;
		std::string verdict_text;

		std::vector<Folder> folders;
		std::string         status_error;

		bool        syncing;
		bool        has_synced;
		bool        last_sync_ok;
		std::time_t last_sync_time;
		int         last_sync_changes; ///< new + removed plugins in the last sync
		std::string last_sync_log;
		std::string signature;         ///< of the plugin folders, after the last check
	};

	static WindowsBridge& instance ();

	/** Export WINELOADER / WINESERVER / PATH / WINEPREFIX according to the
	 * preferences, and make sure yabridge's VST2 folder is in the LXVST
	 * search path. Call from the GUI thread, at startup and when the
	 * preferences change. Affects plugins loaded afterwards. */
	void apply_environment ();

	/** Re-detect everything on the worker thread.
	 * @param sync_if_changed run `yabridgectl sync` when the plugin folders
	 *        differ from @p known_signature (auto-sync)
	 * @param force_sync always run `yabridgectl sync`
	 * @return false if the worker was busy
	 */
	bool refresh (bool sync_if_changed, bool force_sync, std::string const& known_signature = "");

	/** Cheap check (worker thread): have the plugin folders changed since
	 * the last refresh? Starts a refresh with sync if they did. */
	bool poll (std::string const& known_signature);

	Status status () const;
	bool   busy () const { return _busy.load (); }

	/** Emitted on the worker thread whenever status() changed. */
	PBD::Signal<void()> Changed;
	/** Emitted on the worker thread after a sync that added or removed
	 * plugins: the plugin list should be rescanned. */
	PBD::Signal<void(int)> PluginsSynced;

	static std::string verdict_name (Verdict);

private:
	WindowsBridge ();

	void worker (bool sync_if_changed, bool force_sync, std::string known_signature);
	void detect (Status&);
	void read_folders (Status&);
	bool run_sync (Status&);
	static std::string folders_signature (std::vector<std::string> const& dirs);
	static void judge (Status&);
	std::string find_yabridgectl () const;

	mutable PBD::Mutex _lock;
	Status             _status;
	std::atomic<bool>  _busy;
	std::vector<std::string> _dirs; ///< folders from the last `yabridgectl status`
	std::string        _system_path; ///< PATH before Artesa touched it
	bool               _env_saved;
};

} // namespace ARDOUR
