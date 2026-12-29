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

#include <cstring>
#include <stdexcept>
#include <vector>

#include "ysfx.hpp"
#include "ysfx_api_eel.hpp"
#include "ysfx_api_gfx.hpp"
#include "WDL/eel2/ns-eel-int.h"

#include "ardour/artesa_cincel_window.h"

/* from nseel-compiler.c, where the functions are registered: how to call one */
#define N_PARAMS_MASK     0x00000ff
#define RETURNS_ON_STACK  0x0000100
#define TAKES_VARPARM     0x0400000
#define TAKES_EXACTLY     0x0800000

namespace ARDOUR { namespace ArtesaCincel {

struct Canvas::Functions {
	struct F {
		int   n; ///< how many, or -1 for any number
		bool  array; ///< takes how many and an array
		bool  value; ///< not a pointer to it
		void* f;
	};
	std::vector<std::vector<F> > all; ///< each name can have some, with other numbers of arguments
	double                       ext_flags;
	std::vector<double*>         variables;
};

Canvas::Canvas ()
	: _fx (0)
	, _functions (new Functions)
{
	ysfx_config_t* config = ysfx_config_new ();
	_fx = ysfx_new (config);
	ysfx_config_free (config);

	/* what loading a JSFX would do */
	_fx->gfx.ready        = true;
	_fx->gfx.wants_retina = true;
	*_fx->var.gfx_a = *_fx->var.gfx_a2 = 1;
	*_fx->var.gfx_dest = -1;

	for (auto const& name : functions ()) {
		std::vector<Functions::F> v;
		int           after = 0; ///< how many come after the first one with this name
		functionType* f     = nseel_getFunctionByName (0, name, &after);
		for (int i = 0; f && i <= after && !strcasecmp (f[i].name, name); ++i) {
			Functions::F x;
			x.array = f[i].nParams & TAKES_VARPARM;
			x.n     = x.array && !(f[i].nParams & TAKES_EXACTLY) ? -1 : (f[i].nParams & N_PARAMS_MASK);
			x.value = f[i].nParams & RETURNS_ON_STACK;
			x.f     = f[i].replptrs[0];
			v.push_back (x);
		}
		if (v.empty ()) {
			ysfx_free (_fx);
			throw std::runtime_error (std::string ("no function ") + name);
		}
		_functions->all.push_back (v);
	}

	_functions->ext_flags = 0;
	for (auto const& name : variables ()) {
		_functions->variables.push_back (strcmp (name, "gfx_ext_flags") ? NSEEL_VM_regvar (_fx->vm.get (), name) : &_functions->ext_flags);
	}

	int n = first_text ();
	for (auto const& t : texts ()) {
		set_text (n++, t);
	}
}

Canvas::~Canvas ()
{
	leave ();
	ysfx_free (_fx);
}

void
Canvas::leave ()
{
	if (std::shared_ptr<Engine> e = _engine.lock ()) {
		e->set_window (0);
	}
	_engine.reset ();
}

bool
Canvas::draw (std::shared_ptr<Engine> e)
{
	ysfx_scoped_gfx_t scope (_fx, false);
	if (_engine.lock () != e) {
		leave ();
		_engine = e;
		e->set_window (this);
	}
	ysfx_gfx_prepare (_fx);
	e->draw ();
	return ysfx_gfx_state_is_dirty (_fx->gfx.state.get ());
}

bool
Canvas::typing () const
{
	std::shared_ptr<Engine> e = _engine.lock ();
	return e && e->typing ();
}

double
Canvas::call (int function, int n, double** a)
{
	for (auto const& f : _functions->all[function]) {
		if (f.n >= 0 && f.n != n) {
			continue;
		}
		if (f.array) {
			return ((double (*) (void*, INT_PTR, double**)) f.f) (_fx, n, a);
		}
		if (f.value) {
			switch (n) {
				case 1: return ((double (*) (void*, double*)) f.f) (_fx, a[0]);
				case 2: return ((double (*) (void*, double*, double*)) f.f) (_fx, a[0], a[1]);
				case 3: return ((double (*) (void*, double*, double*, double*)) f.f) (_fx, a[0], a[1], a[2]);
			}
		} else {
			switch (n) {
				case 1: return *((double* (*) (void*, double*)) f.f) (_fx, a[0]);
				case 2: return *((double* (*) (void*, double*, double*)) f.f) (_fx, a[0], a[1]);
				case 3: return *((double* (*) (void*, double*, double*, double*)) f.f) (_fx, a[0], a[1], a[2]);
			}
		}
	}
	return 0;
}

double*
Canvas::variable (int i)
{
	return _functions->variables[i];
}

std::string
Canvas::text (int i)
{
	std::string s;
	ysfx_string_get (_fx, i, s);
	return s;
}

void
Canvas::set_text (int i, std::string const& s)
{
	ysfx_string_set (_fx, i, s);
}

} } // namespace
