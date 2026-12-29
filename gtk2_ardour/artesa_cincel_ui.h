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

#ifndef __gtk2_ardour_artesa_cincel_ui_h__
#define __gtk2_ardour_artesa_cincel_ui_h__

#include "ardour/artesa_cincel_window.h"

#include "jsfx_plugin_ui.h"

namespace ARDOUR {
	class ArtesaCincelPlugin;
}

/** The window of Cincel: that of the JSFX, drawn by the C++ made from it */
class ArtesaCincelUI : public JSFXPluginUI
{
public:
	ArtesaCincelUI (std::shared_ptr<ARDOUR::PlugInsertBase>, std::shared_ptr<ARDOUR::ArtesaCincelPlugin>);
	~ArtesaCincelUI ();

private:
	ysfx_t* fx () const { return _canvas.ysfx (); }
	void    gfx_dim (uint32_t&, uint32_t&) const;
	bool    draw ();
	void    before_draw () {}
	uint32_t frames_per_second () const { return 0; }
	bool    has_code () const { return false; }
	bool    typing () const { return _canvas.typing (); }

	std::shared_ptr<ARDOUR::ArtesaCincelPlugin> _cincel;
	ARDOUR::ArtesaCincel::Canvas                _canvas;
};

#endif
