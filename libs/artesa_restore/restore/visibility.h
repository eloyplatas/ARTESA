/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#pragma once

#if defined(COMPILER_MSVC)
#  define LIBARTESA_RESTORE_DLL_IMPORT __declspec(dllimport)
#  define LIBARTESA_RESTORE_DLL_EXPORT __declspec(dllexport)
#  define LIBARTESA_RESTORE_DLL_LOCAL
#else
#  define LIBARTESA_RESTORE_DLL_IMPORT __attribute__ ((visibility ("default")))
#  define LIBARTESA_RESTORE_DLL_EXPORT __attribute__ ((visibility ("default")))
#  define LIBARTESA_RESTORE_DLL_LOCAL  __attribute__ ((visibility ("hidden")))
#endif

#ifdef LIBARTESA_RESTORE_DLL_EXPORTS
#  define LIBARTESA_RESTORE_API LIBARTESA_RESTORE_DLL_EXPORT
#else
#  define LIBARTESA_RESTORE_API LIBARTESA_RESTORE_DLL_IMPORT
#endif
#define LIBARTESA_RESTORE_LOCAL LIBARTESA_RESTORE_DLL_LOCAL
