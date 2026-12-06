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

#include <ytkmm/box.h>
#include <ytkmm/label.h>
#include <ytkmm/liststore.h>
#include <ytkmm/scrolledwindow.h>
#include <ytkmm/treestore.h>
#include <ytkmm/treeview.h>

#include "pbd/signals.h"

#include "widgets/ardour_button.h"

#include "option_editor.h"

/** Artesa: Preferences > Plugins > Windows (yabridge): versions, verdict on
 * the Wine/yabridge combination, synced folders and bridged plugins. */
class WindowsBridgeStatusPanel : public OptionEditorComponent, public sigc::trackable
{
public:
	WindowsBridgeStatusPanel ();

	void parameter_changed (std::string const&);
	void set_state_from_config ();
	void add_to_page (OptionEditorPage*);
	Gtk::Widget& tip_widget () { return _status; }

private:
	void update ();
	void detect_clicked ();
	void sync_clicked ();
	void scan_clicked ();

	Gtk::VBox                  _box;
	Gtk::Label                 _status;
	Gtk::Label                 _sync_info;
	ArdourWidgets::ArdourButton _btn_detect;
	ArdourWidgets::ArdourButton _btn_sync;
	ArdourWidgets::ArdourButton _btn_scan;
	Gtk::ScrolledWindow        _scroller;
	Gtk::TreeView              _view;

	struct Columns : public Gtk::TreeModel::ColumnRecord {
		Columns () {
			add (name);
			add (format);
			add (arch);
			add (state);
		}
		Gtk::TreeModelColumn<std::string> name;
		Gtk::TreeModelColumn<std::string> format;
		Gtk::TreeModelColumn<std::string> arch;
		Gtk::TreeModelColumn<std::string> state;
	};
	Columns                      _columns;
	Glib::RefPtr<Gtk::TreeStore> _model;

	PBD::ScopedConnection _changed_connection;
};

namespace ArtesaWindowsBridge {
	/** Called from ARDOUR_UI::every_second(): first call starts detection
	 * (and an initial sync if the folders changed), then polls the plugin
	 * folders every 15 s when auto-sync is on. */
	void tick ();
}
