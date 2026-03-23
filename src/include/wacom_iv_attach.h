// SPDX-License-Identifier: GPL-2.0-or-later

/*
 * wacom protocol 4 serial tablet user mode driver
 *
 * Copyright 2026      Patrick Hibbs <30446633+phibbs7@users.noreply.github.com>
 *
 * This driver is a user mode driver for wacom tablets that implement
 * the wacom iv serial protocol. it is based off of the
 * drivers/input/tablet/wacom_serial4.c kernel module for the Linux kernel.
 * (Specifically linux-6.12.73.)
 *
 * For proper credit and attribution,
 * the copyright information for that module is replicated below in it's
 * entirety.
 *
 * Thanks to those who have worked tirelessly over the years
 * to keep these old tablets running!
 *
 * Wacom protocol 4 serial tablet driver
 *
 * Copyright 2014      Hans de Goede <hdegoede@redhat.com>
 * Copyright 2011-2012 Julian Squires <julian@cipht.net>
 *
 * Many thanks to Bill Seremetis, without whom PenPartner support
 * would not have been possible. Thanks to Patrick Mahoney.
 *
 * This driver was developed with reference to much code written by others,
 * particularly:
 *  - elo, gunze drivers by Vojtech Pavlik <vojtech@ucw.cz>;
 *  - wacom_w8001 driver by Jaya Kumar <jayakumar.lkml@gmail.com>;
 *  - the USB wacom input driver, credited to many people
 *    (see drivers/input/tablet/wacom.h);
 *  - new and old versions of linuxwacom / xf86-input-wacom credited to
 *    Frederic Lepied, France. <Lepied@XFree86.org> and
 *    Ping Cheng, Wacom. <pingc@wacom.com>;
 *  - and xf86wacom.c (a presumably ancient version of the linuxwacom code),
 *    by Frederic Lepied and Raph Levien <raph@gtk.org>.
 */

#ifndef WACOM_IV_ATTACH_H
#define WACOM_IV_ATTACH_H

/* Includes */
#include <stdint.h>
#include "wacom_iv_attach_dll.h"
#include "wacom_iv_attach_version.h"

#ifndef WACOM_IV_ATTACH_INTERNAL_H
WAC_API struct wacom {
	uint32_t struct_size;
};
#endif /* WACOM_IV_ATTACH_INTERNAL_H */

/*
 *
 *
 *		Generic processing functions.
 *
 *		The functions below are implemented in wacom_iv_attach.c, and are basic
 *		high-level processing functions used by the driver to control the tablet
 *		and direct I/O to the OS.
 *
 *		The low-level OS specific functions are defined in wacom_iv_attach_internal.h
 *		under the "OS Specific functions" comment block.
 *
 *
 */

/*
	uint32_t wacom_get_api_version()

	Returns the library's API version number.

	If you import this library dynamically, you should check that this value
	matches what you are expecting before trying to use the library.

	The most basic check would be:
		`if (wacom_get_api_version() == WACOM_IV_ATTACH_API_VERSION) {
			....Do something....
		 } else {
			abort();
		 }`
 */
WAC_API uint32_t wacom_get_api_version();

/*
	void wacom_get_build_version(uint32_t * major, uint32_t * minor, uint32_t * patch)

	Returns the library's build number.

	Mainly useful for audits / software bill of materials purposes.
	Doesn't affect API usage.
 */
WAC_API void wacom_get_build_version(uint32_t * major, uint32_t * minor, uint32_t * patch);

/*
	uint8_t wacom_get_log_level()

	Returns the currently set log level.

	If the returned value is less than the one specified by a dev_*() logging call,
	then that call's message will not be printed to stderr.
 */
WAC_API uint8_t wacom_get_log_level();

/*
	void wacom_set_log_level(const uint8_t level)

	Sets the current log level.

	If the set value is less than the one specified by a dev_*() logging call,
	then that call's message will not be printed to stderr.
 */
WAC_API void wacom_set_log_level(const uint8_t level);

/*
	uint_8 wacom_is_process_faulted()

	Returns zero if wacom_exit_process_fault() has been called by the current
	process. Otherwise returns non-zero.

	It's intended to be used as an indication to the caller that it should
	abort what ever it's doing, as the process is going to exit abruptly.
 */
WAC_API uint8_t wacom_is_process_faulted();

/*
	void wacom_exit_process_fault()

	Forces the calling process to exit immediately.
	(By calling the C standard library's abort().)

	This function does not return to the caller.

	It's intended to be used as a unrecoverable failure indication to the
	library, when it's unsafe to continue. (For example, a corrupt os_mutex
	object was found.)

	In the event the process cannot exit, this function still won't return to the caller.
	As a last resort, it will enter an indefinite loop to block the caller.
 */
WAC_API void wacom_exit_process_fault();

/*
	int32_t wacom_interrupt(struct wacom * wacom)

	Primary function for processing data from the attached tablet.
	Reads data from the tablet and forwards any results to the OS specific
	virtual input device.

	This function should be called in a loop after a successful call to
	wacom_connect().

	To shut down the tablet, and OS specific virtual input device,
	call wacom_disconnect().

	Upon return, this function is ready to be called again immediately.

	Returns 0 on success.
	Returns -1 on failure.
 */
WAC_API int32_t wacom_interrupt(struct wacom * wacom);

/*
	int32_t wacom_disconnect(struct wacom ** wacom_out)

	Generic function that shuts down the driver and tablet device.

	Upon return, the wacom_out pointer will be set to NULL.
	The memory associated with the given structure will be considered invalid
	by the OS after this call returns, and should not be reused by the caller.

	Returns 0 on success.
	Returns -1 on failure.
 */
WAC_API int32_t wacom_disconnect(struct wacom ** wacom_out);

/*
	int32_t wacom_connect(const char * serial_device, struct wacom ** wacom_out)

	Generic function that initializes the driver and tablet device.

	The serial_device string is a system-specific path / port identifier, and is used in
	debugging output. It must be NULL terminated, byte encoded, and cannot be
	longer than UINT64_MAX characters.

	Upon returning success, the returned wacom structure will be ready to process input from the tablet
	by calling wacom_interrupt().

	Returns 0 on success.
	Returns -1 on failure.
 */
WAC_API int32_t wacom_connect(const char * serial_device, struct wacom ** wacom_out);

#endif /* WACOM_IV_ATTACH_H */

