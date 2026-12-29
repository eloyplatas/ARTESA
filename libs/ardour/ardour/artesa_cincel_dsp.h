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

/* Artesa: the sound of Cincel, without anything of a plugin (or of a JSFX) around it.
 *
 * The code itself is made from Cincel.jsfx by tools/cincel/jsfx2cpp.py; this is what holds it: memory, FFT, the
 * order things run in, and the state (the same bytes the JSFX saves, so either opens the other's).
 */

#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "ardour/libardour_visibility.h"

namespace ARDOUR { namespace ArtesaCincel {

struct Slider {
	int         id;      ///< the JSFX's slider number, 1...
	char const* var;
	double      normal, lower, upper, step;
	char const* label;
	char const* choices; ///< comma separated, or empty
};

std::vector<Slider> const& sliders ();

struct State {
	std::vector<std::pair<int, double> > sliders; ///< slider number, value
	std::string                          data;    ///< what @serialize writes
};

class Engine
{
public:
	explicit Engine (double rate);
	~Engine ();

	Engine (Engine const&) = delete;
	Engine& operator= (Engine const&) = delete;

	static const uint32_t n_in  = 8; ///< left, right and three stereo sidechains
	static const uint32_t n_out = 2;

	/** a missing input can be null */
	void process (float const* const* in, float* const* out, uint32_t n_samples);

	void   set (int slider, double value);
	double get (int slider) const;

	/** 0 stopped, 1 playing, 5 recording (as in REAPER) */
	void set_play_state (int);

	uint32_t latency () const;
	double   rate () const;

	void save (State&);
	void load (State const&);

	/** This one takes the place of another: before load (). Instances know each other by a number, and one
	 * that finds its own in use by somebody else takes a new one. */
	void replaces (Engine const&);

	/** Where the code of the window draws. The functions, the variables and the texts are those of the JSFX
	 * host: a text is known by its number. All of this is for the thread that draws. */
	class LIBARDOUR_API Window
	{
	public:
		virtual ~Window () {}
		virtual double      call (int function, int n_args, double** args) = 0;
		virtual double*     variable (int) = 0;
		virtual std::string text (int) = 0;
		virtual void        set_text (int, std::string const&) = 0;

		static std::vector<char const*> const& functions (); ///< their names, as call () wants them
		static std::vector<char const*> const& variables (); ///< their names, as variable () wants them
		static std::vector<char const*> const& texts ();     ///< to be set before set_window ()
		static int                             first_text ();
		static int                             width ();     ///< as it is made for, in points
		static int                             height ();
	};

	/** what set () changed since the last process (), worked out now: for when nobody calls process () */
	void update ();

	/** null: no window */
	void set_window (Window*);

	/** One frame. It can go on while another thread is in process (), as in the JSFX. */
	void draw ();

	/** a value or a name is being typed in the window */
	bool typing () const;

	/** what the other instances see */
	std::string name () const;
	void        set_name (std::string const&);

	/** for the tests: a variable of the code by its slider or array name, or null */
	double* memory (char const* array, uint32_t index);
	double* variable (char const* name);

private:
	struct Impl;
	std::unique_ptr<Impl> _impl;
};

} } // namespace
