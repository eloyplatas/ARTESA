/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#include <ytkmm/actiongroup.h>
#include <ytkmm/toggleaction.h>

#include "pbd/compose.h"
#include "pbd/error.h"

#include "ardour/control_protocol_manager.h"
#include "ardour/session.h"

#include "control_protocol/control_protocol.h"

#include "actions.h"
#include "artesa_remote.h"
#include "gui_thread.h"
#include "mcp_toggle.h"

#include "pbd/i18n.h"

using namespace ARDOUR;

namespace {

Glib::RefPtr<Gtk::ToggleAction> mcp_action;
Session*                        mcp_session = 0;
bool                            mcp_ignore  = false;
PBD::ScopedConnection           mcp_status_connection;
PBD::ScopedConnection           mcp_session_connection;

/** protocol name of the MCP HTTP surface (libs/surfaces/mcp_http) */
const char* const mcp_protocol_name = "MCP";

/* CPDeviceIdentifier has no default constructor: hand it back in a vector */
bool
find_mcp (ControlProtocolInfo*& cpi, std::vector<CPDeviceIdentifier>& models)
{
	cpi = ControlProtocolManager::instance ().cpi_by_name (mcp_protocol_name);
	if (!cpi) {
		return false;
	}
	models = cpi->enumerate_device_models ();
	return !models.empty ();
}

bool
mcp_running ()
{
	ControlProtocolInfo*            cpi;
	std::vector<CPDeviceIdentifier> models;
	if (!mcp_session || !find_mcp (cpi, models)) {
		return false;
	}
	ControlProtocol* cp = cpi->get_instance (models.front ());
	return cp && cp->active ();
}

void
sync_action ()
{
	if (!mcp_action) {
		return;
	}
	mcp_ignore = true;
	mcp_action->set_active (mcp_running ());
	mcp_ignore = false;
}

void
toggled ()
{
	if (mcp_ignore) {
		return;
	}

	ControlProtocolInfo*            cpi;
	std::vector<CPDeviceIdentifier> models;

	if (!mcp_session || !find_mcp (cpi, models)) {
		if (mcp_session) {
			PBD::error << _("The MCP server is not available in this build (libwebsockets missing).") << endmsg;
		}
		sync_action ();
		return;
	}

	ControlProtocolManager&   cpm  = ControlProtocolManager::instance ();
	CPDeviceIdentifier const& cpdi = models.front ();

	if (mcp_action->get_active ()) {
		if (!mcp_running ()) {
			cpm.user_activate (cpdi);
		}
		if (mcp_running ()) {
			PBD::info << _("MCP server for Claude is on: http://127.0.0.1:4820/mcp (port configurable in Preferences > Control Surfaces)") << endmsg;
		} else {
			PBD::error << _("The MCP server could not be started (is port 4820 in use?)") << endmsg;
		}
	} else if (mcp_running ()) {
		cpm.user_deactivate (cpdi);
		PBD::info << _("MCP server for Claude is off") << endmsg;
	}

	sync_action ();
}

} // namespace

void
ArtesaMCP::register_actions (Glib::RefPtr<Gtk::ActionGroup> common)
{
	mcp_action = ActionManager::register_toggle_action (common, X_("toggle-mcp-server"), _("MCP Server for Claude"), sigc::ptr_fun (&toggled));
	ActionManager::session_sensitive_actions.push_back (mcp_action);
	/* the extra tools the MCP server offers (actions, parameters, automation, Lua, Artesa's own) */
	ArtesaRemoteGUI::init ();
}

void
ArtesaMCP::set_session (Session* s)
{
	mcp_session = s;
	mcp_status_connection.disconnect ();
	mcp_session_connection.disconnect ();

	if (s) {
		s->DropReferences.connect_same_thread (mcp_session_connection, [] () {
			mcp_session = 0;
			mcp_status_connection.disconnect ();
		});
		/* follow changes made elsewhere, e.g. Preferences > Control Surfaces */
		ControlProtocolManager::instance ().ProtocolStatusChange.connect (
		    mcp_status_connection, MISSING_INVALIDATOR, [] (CPDeviceIdentifier, bool) { sync_action (); }, gui_context ());
	}

	sync_action ();
}
