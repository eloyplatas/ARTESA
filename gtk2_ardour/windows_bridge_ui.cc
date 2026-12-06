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

#include <ctime>

#include <glibmm/markup.h>

#include "pbd/compose.h"

#include "ardour/rc_configuration.h"
#include "ardour/windows_bridge.h"

#include "ardour_message.h"
#include "gui_thread.h"
#include "plugin_scan_dialog.h"
#include "widgets/tooltips.h"
#include "windows_bridge_ui.h"

#include "pbd/i18n.h"

using namespace ARDOUR;
using namespace ArdourWidgets;
using std::string;

static string
verdict_markup (WindowsBridge::Verdict v)
{
	char const* color;
	switch (v) {
		case WindowsBridge::Bad:         color = "#e05555"; break;
		case WindowsBridge::Warning:     color = "#e0a030"; break;
		case WindowsBridge::Ok:          color = "#5cb85c"; break;
		case WindowsBridge::Recommended: color = "#5cb85c"; break;
		default:                         color = "#999999"; break;
	}
	return string_compose ("<span foreground=\"%1\"><b>%2</b></span>", color,
	                       Glib::Markup::escape_text (WindowsBridge::verdict_name (v)));
}

WindowsBridgeStatusPanel::WindowsBridgeStatusPanel ()
	: _box (false, 6)
	, _btn_detect (_("Detect again"))
	, _btn_sync (_("Sync now"))
	, _btn_scan (_("Scan for new plugins"))
{
	_status.set_alignment (0, 0.5);
	_status.set_line_wrap (true);
	_status.set_size_request (560, -1);
	_status.set_selectable (true);

	_sync_info.set_alignment (0, 0.5);
	_sync_info.set_line_wrap (true);
	_sync_info.set_size_request (560, -1);

	Gtk::HBox* buttons = Gtk::manage (new Gtk::HBox (false, 6));
	buttons->pack_start (_btn_detect, false, false);
	buttons->pack_start (_btn_sync, false, false);
	buttons->pack_start (_btn_scan, false, false);

	_btn_detect.signal_clicked.connect (sigc::mem_fun (*this, &WindowsBridgeStatusPanel::detect_clicked));
	_btn_sync.signal_clicked.connect (sigc::mem_fun (*this, &WindowsBridgeStatusPanel::sync_clicked));
	_btn_scan.signal_clicked.connect (sigc::mem_fun (*this, &WindowsBridgeStatusPanel::scan_clicked));

	set_tooltip (_btn_sync, _("Run 'yabridgectl sync --prune' now: set up newly installed Windows plugins and remove leftovers of uninstalled ones."));
	set_tooltip (_btn_scan, _("Look for new plugins in all plugin folders, including the ones set up by yabridge."));

	_model = Gtk::TreeStore::create (_columns);
	_view.set_model (_model);
	_view.append_column (_("Folder / plugin"), _columns.name);
	_view.append_column (_("Format"), _columns.format);
	_view.append_column (_("Arch"), _columns.arch);
	_view.append_column (_("State"), _columns.state);
	_view.get_column (0)->set_expand (true);
	_view.set_headers_visible (true);

	_scroller.add (_view);
	_scroller.set_policy (Gtk::POLICY_AUTOMATIC, Gtk::POLICY_AUTOMATIC);
	_scroller.set_size_request (560, 220);
	_scroller.set_shadow_type (Gtk::SHADOW_IN);

	_box.pack_start (_status, false, false);
	_box.pack_start (*buttons, false, false);
	_box.pack_start (_sync_info, false, false);
	_box.pack_start (_scroller, true, true);
	_box.show_all ();

	WindowsBridge::instance ().Changed.connect (_changed_connection, invalidator (*this),
	                                            std::bind (&WindowsBridgeStatusPanel::update, this), gui_context ());
	update ();
}

void
WindowsBridgeStatusPanel::add_to_page (OptionEditorPage* p)
{
	add_widget_to_page (p, &_box);
}

void
WindowsBridgeStatusPanel::set_state_from_config ()
{
	update ();
}

void
WindowsBridgeStatusPanel::parameter_changed (std::string const& p)
{
	if (p == "use-windows-bridge" || p == "windows-bridge-wine" || p == "windows-bridge-wineprefix" || p == "windows-bridge-yabridgectl") {
		WindowsBridge::instance ().apply_environment ();
		WindowsBridge::instance ().refresh (false, false);
	}
}

void
WindowsBridgeStatusPanel::detect_clicked ()
{
	WindowsBridge::instance ().apply_environment ();
	WindowsBridge::instance ().refresh (false, false);
	update ();
}

void
WindowsBridgeStatusPanel::sync_clicked ()
{
	WindowsBridge::instance ().apply_environment ();
	WindowsBridge::instance ().refresh (false, true);
	update ();
}

void
WindowsBridgeStatusPanel::scan_clicked ()
{
	PluginScanDialog psd (false, true, dynamic_cast<Gtk::Window*> (_box.get_toplevel ()));
	psd.start ();
}

void
WindowsBridgeStatusPanel::update ()
{
	WindowsBridge&               wb = WindowsBridge::instance ();
	WindowsBridge::Status const s  = wb.status ();
	bool const                   busy = wb.busy ();

	string m;

	if (!Config->get_use_windows_bridge ()) {
		m = _("Windows plugin support is disabled.");
		_status.set_markup (Glib::Markup::escape_text (m));
	} else if (s.verdict == WindowsBridge::NotChecked) {
		_status.set_markup (Glib::Markup::escape_text (busy ? _("Detecting Wine and yabridge...") : _("Not checked yet.")));
	} else {
		string wine;
		if (s.wine_found) {
			wine = string_compose ("%1  <small>(%2%3)</small>", Glib::Markup::escape_text (s.wine_version), Glib::Markup::escape_text (s.wine_path),
			                       Glib::Markup::escape_text (s.wine_custom ? _(", Artesa's own Wine") : _(", system")));
		} else {
			wine = Glib::Markup::escape_text (_("not found"));
		}
		string yb;
		if (s.yabridge_found) {
			yb = string_compose ("%1%2  <small>(%3)</small>", Glib::Markup::escape_text (s.yabridge_version),
			                     s.yb_commits > 0 ? string (Glib::Markup::escape_text (_(" - development build"))) : string (),
			                     Glib::Markup::escape_text (s.yabridgectl_path));
		} else {
			yb = Glib::Markup::escape_text (_("not found"));
		}
		string prefix = Glib::Markup::escape_text (s.wineprefix.empty () ? string (_("the prefix each plugin is installed in")) : s.wineprefix);

		m  = string_compose ("<b>%1</b> %2\n", Glib::Markup::escape_text (_("Wine:")), wine);
		m += string_compose ("<b>%1</b> %2\n", Glib::Markup::escape_text (_("yabridge:")), yb);
		m += string_compose ("<b>%1</b> %2\n\n", Glib::Markup::escape_text (_("Wine prefix:")), prefix);
		m += verdict_markup (s.verdict) + "  " + Glib::Markup::escape_text (s.verdict_text);
		_status.set_markup (m);
	}

	/* sync state */
	string si;
	if (s.syncing) {
		si = _("Syncing with yabridgectl...");
	} else if (s.has_synced) {
		char buf[64];
		struct tm tmv;
		localtime_r (&s.last_sync_time, &tmv);
		strftime (buf, sizeof (buf), "%H:%M:%S", &tmv);
		if (s.last_sync_ok) {
			si = string_compose (_("Last sync at %1: %2 plugin(s) added or removed."), buf, s.last_sync_changes);
		} else {
			string log = s.last_sync_log;
			string::size_type n = log.find ('\n');
			if (n != string::npos) {
				log = log.substr (0, n);
			}
			si = string_compose (_("Last sync at %1 failed: %2"), buf, log);
		}
	} else if (Config->get_windows_bridge_auto_sync ()) {
		si = _("Plugin folders are watched; new Windows plugins are set up automatically.");
	}
	if (!s.status_error.empty ()) {
		si += (si.empty () ? "" : "\n") + string_compose (_("yabridgectl status: %1"), s.status_error);
	}
	_sync_info.set_text (si);

	_btn_sync.set_sensitive (s.yabridge_found && !busy);
	_btn_detect.set_sensitive (!busy);

	/* folders and plugins */
	_model->clear ();
	for (auto const& f : s.folders) {
		Gtk::TreeModel::Row row = *_model->append ();
		size_t synced = 0;
		for (auto const& p : f.plugins) {
			if (p.synced) {
				++synced;
			}
		}
		row[_columns.name]   = f.path;
		row[_columns.format] = "";
		row[_columns.arch]   = "";
		row[_columns.state]  = string_compose (_("%1 of %2 synced"), synced, f.plugins.size ());
		for (auto const& p : f.plugins) {
			Gtk::TreeModel::Row c = *_model->append (row.children ());
			c[_columns.name]   = p.name;
			c[_columns.format] = p.format + (p.format == "CLAP" ? _(" (not loaded by Artesa)") : "");
			c[_columns.arch]   = p.arch;
			c[_columns.state]  = p.synced ? _("synced") : _("not yet synced");
		}
	}
	_view.expand_all ();
}

/* ****************************************************************************/

namespace {

PBD::ScopedConnectionList bridge_connections;
bool                      bridge_started = false;
bool                      bridge_warned  = false;
int                       bridge_poll_tick = 0;

void
bridge_changed ()
{
	WindowsBridge::Status const s = WindowsBridge::instance ().status ();

	/* remember the folder state after any sync attempt, so a failing sync
	 * is not retried until something changes again */
	if (!s.syncing && s.has_synced && !s.signature.empty () && s.signature != Config->get_windows_bridge_signature ()) {
		Config->set_windows_bridge_signature (s.signature);
	}

	if (!bridge_warned && s.verdict == WindowsBridge::Bad && Config->get_use_windows_bridge () && Config->get_windows_bridge_warn_bad ()) {
		bridge_warned = true;
		ArdourMessageDialog d (string_compose (_("Windows plugins: the installed Wine and yabridge do not work together.\n\n"
		                                         "Wine: %1\nyabridge: %2\n\n%3\n\n"
		                                         "See Preferences > Plugins > Windows (yabridge)."),
		                                       s.wine_version, s.yabridge_version, s.verdict_text),
		                       false, Gtk::MESSAGE_WARNING);
		d.set_title (_("Windows plugins"));
		d.run ();
	}
}

void
bridge_synced (int changes)
{
	if (changes <= 0) {
		return;
	}
	/* new or removed Windows plugins: make them show up without a manual scan */
	PluginScanDialog psd (false, false);
	psd.start ();
}

} // anon namespace

void
ArtesaWindowsBridge::tick ()
{
	if (!Config->get_use_windows_bridge ()) {
		return;
	}

	WindowsBridge& wb = WindowsBridge::instance ();

	if (!bridge_started) {
		bridge_started = true;
		wb.Changed.connect (bridge_connections, MISSING_INVALIDATOR, &bridge_changed, gui_context ());
		wb.PluginsSynced.connect (bridge_connections, MISSING_INVALIDATOR, std::bind (&bridge_synced, std::placeholders::_1), gui_context ());
		wb.refresh (Config->get_windows_bridge_auto_sync (), false, Config->get_windows_bridge_signature ());
		return;
	}

	if (Config->get_windows_bridge_auto_sync () && ++bridge_poll_tick >= 15) {
		bridge_poll_tick = 0;
		wb.poll (Config->get_windows_bridge_signature ());
	}
}
