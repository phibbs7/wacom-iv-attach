// SPDX-License-Identifier: GPL-2.0-or-later

/*
 * wacom protocol 4 serial tablet user mode driver
 *
 * Copyright 2026      Patrick Hibbs <30446633+phibbs7@users.noreply.github.com>
 *
 */

#ifndef WACOM_IV_ATTACH_DLL_H
#define WACOM_IV_ATTACH_DLL_H

#ifdef _WIN32
#define WAC_DLL_IMPORT __declspec(dllimport)
#define WAC_DLL_EXPORT __declspec(dllexport)
#define WAC_DLL_LOCAL 
#else /* _WIN32 */
#define WAC_DLL_IMPORT __attribute__ ((visibility ("default")))
#define WAC_DLL_EXPORT __attribute__ ((visibility ("default")))
#define WAC_DLL_LOCAL __attribute__ ((visibility ("hidden")))
#endif /* _WIN32 */

#ifdef WAC_DLL
#ifdef WAC_DYN_DLL
#define WAC_API WAC_DLL_EXPORT
#else /* WAC_DYN_DLL */
#define WAC_API WAC_DLL_IMPORT
#endif /* WAC_DYN_DLL */
#define WAC_LOCAL WAC_DLL_LOCAL
#else /* WAC_DLL */
#define WAC_API 
#define WAC_LOCAL 
#endif /* WAC_DLL */

#endif /* WACOM_IV_ATTACH_DLL_H */

