/*
 * Copyright (C) 2026 Eloy Platas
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

#ifdef WAF_BUILD
#include "gtk2ardour-config.h"
#endif

#include "ardour/artesa_cincel_plugin.h"

#include "artesa_cincel_ui.h"

using namespace ARDOUR;

ArtesaCincelUI::ArtesaCincelUI (std::shared_ptr<PlugInsertBase> pib, std::shared_ptr<ArtesaCincelPlugin> cincel)
	: JSFXPluginUI (pib)
	, _cincel (cincel)
{
	setup ();
}

ArtesaCincelUI::~ArtesaCincelUI ()
{
	close ();
}

void
ArtesaCincelUI::gfx_dim (uint32_t& w, uint32_t& h) const
{
	w = ArtesaCincel::Canvas::width ();
	h = ArtesaCincel::Canvas::height ();
}

bool
ArtesaCincelUI::draw ()
{
	return _cincel->draw (_canvas, buttons () != 0);
}
