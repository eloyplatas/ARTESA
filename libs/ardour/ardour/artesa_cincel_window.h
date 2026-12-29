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

#pragma once

#include <memory>
#include <string>

#include "ardour/artesa_cincel_dsp.h"
#include "ardour/libardour_visibility.h"

typedef struct ysfx_s ysfx_t;

namespace ARDOUR { namespace ArtesaCincel {

/** What the window of Cincel draws with: the text and drawing functions of the JSFX host (ysfx), so that it looks
 * as the JSFX does. There is no JSFX in it.
 *
 * Its ysfx_t takes ysfx_gfx_setup (), ysfx_gfx_update_mouse (), ysfx_gfx_add_key () and
 * ysfx_gfx_set_window_state (), as that of a JSFX. draw () is what ysfx_gfx_run () would be.
 */
class LIBARDOUR_API Canvas : public Engine::Window
{
public:
	Canvas ();
	~Canvas ();

	ysfx_t* ysfx () const { return _fx; }

	/** draw a frame of an engine; it is a new window for one that had another. False if nothing was drawn. */
	bool draw (std::shared_ptr<Engine>);

	/** the keys are for the window, all of them */
	bool typing () const;

	/** before the engine goes to somebody else, or the canvas away */
	void leave ();

	double      call (int function, int n_args, double** args);
	double*     variable (int);
	std::string text (int);
	void        set_text (int, std::string const&);

private:
	struct Functions;
	ysfx_t*                    _fx;
	std::unique_ptr<Functions> _functions;
	std::weak_ptr<Engine>      _engine;
};

} } // namespace
