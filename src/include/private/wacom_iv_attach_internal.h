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

/* Include guard. */
#ifdef WACOM_IV_ATTACH_H
#ifndef WACOM_IV_ATTACH_INTERNAL_H
#error "ERROR: You must include wacom_iv_attach_internal.h before wacom_iv_attach_h."
#endif /* WACOM_IV_ATTACH_INTERNAL_H */
#endif /* WACOM_IV_ATTACH_H */

#ifndef WACOM_IV_ATTACH_INTERNAL_H
#define WACOM_IV_ATTACH_INTERNAL_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stddef.h>

#ifndef UINT32_MAX
#define UINT32_MAX 4294967295
#endif /* UINT32_MAX */

#include "wacom_iv_attach_dll.h"

/* Tablet commands. */
#define REQUEST_MODEL_AND_ROM_VERSION	"\r~#"
#define REQUEST_MAX_COORDINATES		"~C\r"
#define REQUEST_CONFIGURATION_STRING	"~R\r"
#define REQUEST_RESET_TO_PROTOCOL_IV	"\r#"
#define REQUEST_RESET_BAUD "\r$"
enum {
 REQUEST_MODEL_AND_ROM_VERSION_LEN = 3 ,
 REQUEST_MAX_COORDINATES_LEN = 3,
 REQUEST_CONFIGURATION_STRING_LEN = 3,
 REQUEST_RESET_TO_PROTOCOL_IV_LEN = 2,
 REQUEST_RESET_BAUD_LEN = 2,
};

#define COMMAND_START_SENDING_PACKETS		"ST\r"
#define COMMAND_STOP_SENDING_PACKETS		"SP\r"
#define COMMAND_ENABLE_MULTI_MODE_INPUT		"MU1\r"
#define COMMAND_DISABLE_MULTI_MODE_INPUT	"MU0\r"
#define COMMAND_ORIGIN_IN_UPPER_LEFT		"OC1\r"
#define COMMAND_ENABLE_ALL_MACRO_BUTTONS	"~M0\r"
#define COMMAND_DISABLE_GROUP_1_MACRO_BUTTONS	"~M1\r"
#define COMMAND_TRANSMIT_AT_MAX_RATE		"IT0\r"
#define COMMAND_DISABLE_INCREMENTAL_MODE	"IN0\r"
#define COMMAND_ENABLE_CONTINUOUS_MODE		"SR\r"
#define COMMAND_ENABLE_PRESSURE_MODE		"PH1\r"
#define COMMAND_Z_FILTER					"ZF1\r"
#define COMMAND_ENABLE_TILT_MODE			"FM1\r"
#define COMMAND_DISABLE_TILT_MODE			"FM0\r"

enum {
 COMMAND_START_SENDING_PACKETS_LEN = 3,
 COMMAND_STOP_SENDING_PACKETS_LEN = 3,
 COMMAND_ENABLE_MULTI_MODE_INPUT_LEN = 4,
 COMMAND_DISABLE_MULTI_MODE_INPUT_LEN = 4,
 COMMAND_ORIGIN_IN_UPPER_LEFT_LEN = 4,
 COMMAND_ENABLE_ALL_MACRO_BUTTONS_LEN = 4,
 COMMAND_DISABLE_GROUP_1_MACRO_BUTTONS_LEN = 4,
 COMMAND_TRANSMIT_AT_MAX_RATE_LEN = 4,
 COMMAND_DISABLE_INCREMENTAL_MODE_LEN = 4,
 COMMAND_ENABLE_CONTINUOUS_MODE_LEN = 3,
 COMMAND_ENABLE_PRESSURE_MODE_LEN = 4,
 COMMAND_Z_FILTER_LEN = 4,
 COMMAND_ENABLE_TILT_MODE_LEN = 4,
 COMMAND_DISABLE_TILT_MODE_LEN = 4,
};

/* In usecs. (Multiple of minimum baud rate.) */
#define CMD_TIMEOUT 100 * 9600

/* Note that this is a protocol 4 packet without tilt information. */
#define PACKET_LENGTH		7
#define DATA_SIZE		32

/* flags */
#define F_COVERS_SCREEN		0x01
#define F_HAS_STYLUS2		0x02
#define F_HAS_SCROLLWHEEL	0x04
#define F_HAS_TILT			0x08

/* device IDs */
#define STYLUS_DEVICE_ID	0x02
#define CURSOR_DEVICE_ID	0x06
#define ERASER_DEVICE_ID	0x0A

enum { STYLUS = 1, ERASER, CURSOR };

/* wacom->result defs. */
enum { ESUCCESS = 0, EUNKNOWNERR = 1, EUNKNOWNDEV = 2, ERESPONSE = 3, EUNKRESPONSE = 4, ECOMMIO = 5 };

WAC_LOCAL struct serial_dev {
	void * dev; /* Abstraction for OS specific structures. */
	char * serial_device; /* OS path string for accessing the Serial Port. */
	uint64_t serial_device_len; /* Length of the serial_device string. */
};

WAC_LOCAL struct ident {
	uint32_t version;
	uint8_t rom_major_ver;
	uint8_t rom_minor_ver;
	char * name;
};

WAC_LOCAL struct input_dev {
	void * dev; /* Abstraction for OS specific structures. */
	struct ident id; /* Tablet Hardware IDs. */

	/* Generic interface for tablet data. */
	int32_t tool_active; /* Tool previously reported to the OS: STYLUS, ERASER, CURSOR. */
	int32_t tool_pending; /* Tool currently being reported by the tablet: STYLUS, ERASER, CURSOR. */
	int8_t tool_in_proximity; /* Whether or not the tool is within the detection range of the tablet. */
	int32_t tool_abs_x; /* Absolute X-axis position of the tool. */
	int32_t tool_abs_y; /* Absolute Y-axis position of the tool. */
	int32_t tool_abs_pressure; /* Reported pressure of the tool against the tablet's surface. */
	int32_t tool_rel_wheel; /* Relative wheel for cursor tool. (Only valid if tool_active is CURSOR.) */
	int32_t tool_tilt_x; /* Tilt of the tool on the X-axis. Only valid if F_HAS_TILT is set in wacom->flags. (TODO Not implemented currently.) */
	int32_t tool_tilt_y; /* Tilt of the tool on the Y-axis. Only valid if F_HAS_TILT is set in wacom->flags. (TODO Not implemented currently.) */

	int8_t button_1; /* BTN_TOUCH for pen tool, BTN_LEFT for cursor tool. */
	int8_t button_2; /* BTN_STYLUS for pen tool, BTN_RIGHT for cursor tool. */
	int8_t button_4; /* BTN_STYLUS2 for pen tool, BTN_MIDDLE for cursor tool. */
	
	/* TODO: Macro Strip buttons. */
};

WAC_LOCAL struct os_mutex {
	void * sync_object; /* Abstraction for OS specific structures. */

	uint8_t sync_allocated; /* Whether or not sync_object has ever been allocated.

								Note: This MUST only set by os_allocate_mutex() once the object is ready for use,
								and _NEVER_ cleared.

								(It's read by other functions only, and often in a non-atomic manner.)
							 */

	uint8_t sync_destroy; /* Whether or not we are destroying the sync object.

							 Note: This should only be set by the os_free_mutex() function
							 __AFTER__ it has gained an internal lock on the object to prevent
							 concurrent access to the sync_object.

							 (It's read by other functions only, and often in a non-atomic manner.)
							*/
};

WAC_LOCAL struct os_time {
	void * time_object; /* Abstraction for OS specific structures. */
};

WAC_LOCAL struct wacom {
	/* Our additions. */
	uint32_t struct_size;
	struct serial_dev * serio;
	struct input_dev * os_input_dev;
	struct os_mutex mutex_lck;
	struct os_time cmd_start_time;
	uint8_t cmd_done;

	/* Stuff from the original Linux kernel module structure. */
	int32_t result;
	uint8_t expect;
	uint8_t eraser_mask;
	uint32_t extra_z_bits;
	uint32_t flags;
	uint32_t res_x, res_y;
	uint32_t max_x, max_y;
	uint32_t idx;
	uint8_t data[DATA_SIZE];
};

enum {
	MODEL_CINTIQ		= 0x504C, /* PL */
	MODEL_CINTIQ2		= 0x4454, /* DT */
	MODEL_DIGITIZER_II	= 0x5544, /* UD */
	MODEL_GRAPHIRE		= 0x4554, /* ET */
	MODEL_PENPARTNER	= 0x4354, /* CT */
	MODEL_ARTPAD_II		= 0x4B54, /* KT */
};

/* dev_*() logging redefs. */
#define dev_gen(lvl, ...) if (wacom_get_log_level() >= lvl) { fprintf(stderr, __VA_ARGS__); }
#define dev_err(discard, ...) dev_gen(0, __VA_ARGS__)
#define dev_msg(discard, ...) dev_gen(1, __VA_ARGS__)
#define dev_warn(discard, ...) dev_gen(2, __VA_ARGS__)
#define dev_info(discard, ...) dev_gen(3, __VA_ARGS__)
#define dev_pkt_dbg(discard, ...) dev_gen(4, __VA_ARGS__)
#define dev_dbg(discard, ...) dev_gen(5, __VA_ARGS__)

/*
 *
 *
 *		OS Specific functions. 
 *
 *		These functions are specific to a given host OS, and are defined by
 *		their respective backend implementations.
 *
 *		The function signatures and their comments below, define the expected behavior of these
 *		functions by the driver.
 *
 *
 */

/*
	int32_t os_sleep(const uint32_t usecs)

	Blocks the calling thread for the given number of milliseconds.

	Note: The actual amount of time spent blocked may vary depending on the underlying system,
	and it's current load, but the _minimal_ amount of time spent blocked will _always_ be the given amount.

	Returns 0 on success.
	Returns -1 on failure.
 */
WAC_LOCAL int32_t os_sleep(const uint32_t usecs);

/*
	int32_t os_time_get(struct os_time * time_out)

	Returns the current time in the given os_time object.

	Note:
		This function must _NOT_ overwrite an existing time object. If *time_out is non-NULL,
		this function _MUST_ return failure.

		This function must use a clock that does not go backwards, and supports _AT LEAST_
		microseconds (usecs) granularity.
		(An example would be POSIX's CLOCK_MONOTONIC.)

	Returns 0 on success.
	Returns -1 on failure.
 */
WAC_LOCAL int32_t os_time_get(struct os_time * time_out);

/*
	int32_t os_time_destroy(struct os_time * time_in)

	Destroys the given os_time object.

	The memory associated with the given structure will be considered invalid
	by the OS after this call returns, and should not be reused by the caller.

	Returns 0 on success.
	Returns -1 on failure.
 */
WAC_LOCAL int32_t os_time_destroy(struct os_time * time_in);

/*
	int32_t os_time_compare_lapsed(struct os_time * time_start, const uint32_t usecs)

	Checks if the given number of milliseconds has passed since the given start time.

	Returns 0 if the given amount of usecs has passed.
	Returns 1 if the given amount of usecs has yet to pass.
	Returns -1 on failure.
 */
WAC_LOCAL int32_t os_time_compare_lapsed(struct os_time * time_start, const uint32_t usecs);

/*
	int32_t os_tid_get_current_tid(void ** tid_out)

	Returns the caller's thread ID (TID) object for this OS.

	Give the returned TID object to os_destroy_tid() when you are done with it.

	Returns 0 on success.
	Returns -1 on failure.
 */
WAC_LOCAL int32_t os_tid_get_current_tid(void ** tid_out);

/*
	int32_t os_tid_deep_copy(const void * in, void * out)

	Copies the given input thread ID object (TID) to the output thread ID (TID) object.

	Note: This function _MUST_NOT_ deallocate the given thread ID (TID) objects.
	I.e. The given in and out pointers _MUST_ be the same after this function returns.

	Note: out is required.

	If in is NULL, then out will be set to a copy of the OS's invalid thread ID object.

	If in is NON-NULL, then out will be set to a copy of the thread ID object pointed to by in.

	In both cases, in is _NOT_ altered upon return from this function.

	Returns 0 on success.
	Returns -1 on failure.
*/
WAC_LOCAL int32_t os_tid_deep_copy(const void * in, void * out);

/*
	int32_t os_tid_destroy(void ** tid)

	Destroys the given thread ID object.

	The memory associated with the given structure will be considered invalid
	by the OS after this call returns, and should not be reused by the caller.

	Returns 0 on success.
	Returns -1 on failure.
 */
WAC_LOCAL int32_t os_tid_destroy(void ** tid);

/*
	int32_t os_tid_compare(const void * a, const void * b, uint8_t * cmp_ret)

	Compares the two given thread ID (TID) objects, and returns the result in cmp_ret.

	Note: cmp_ret contains the actual comparison result, the int32_t value returned by the
	function itself is just whether or not the comparison was able to be performed.
	I.e. *a == *b _ONLY_ if *cmp_ret == 0 _AND_ retval == 0.

	Note: In the event that cmp_ret is invalid, and a and b are valid, ensure the comparison
	can be performed, then return failure. (I.e. cmp_ret being invalid doesn't absolve the function
	of checking for whether or not the two objects can be compared.)

	Note: In the event the comparison cannot be performed for whatever reason, but cmp_ret is valid,
	this function _MUST_ assume the result of the comparison is false, and set *cmp_ret
	accordingly. This is to force consistent results when a failure is detected. Different results in
	*cmp_ret for failures are not permitted.

	Note: In the event the comparison cannot be performed for whatever reason, and the given a object
	is valid, it must remember the failure against 

	Note: a and cmp_ret are required.

	If b is NULL, then a will be compared to the OS's invalid thread ID object.

	If b is NON-NULL, then a will be compared to the thread ID object pointed to by b.

	Returns 0 on success. cmp_ret will contain the comparison result. (*cmp_ret == 0: *a == *b, *cmp_ret != 0: *a != *b.)
	Returns -1 on failure. cmp_ret (If cmp_ret is valid, it will be set to != 0, just like it would be if *a != *b.)
 */
WAC_LOCAL int32_t os_tid_compare(const void * a, const void * b, uint8_t * cmp_ret);

/*
	int32_t os_allocate_mutex(struct os_mutex * comp)

	Allocates the memory for retaining the OS specific mutex object.

	Returns 0 on success.
	Returns -1 on failure.
 */
WAC_LOCAL int32_t os_allocate_mutex(struct os_mutex * comp);

/*
	int32_t os_free_mutex(struct os_mutex * comp)

	Releases the memory used for retaining the OS specific mutex object.

	The memory associated with the given structure will be considered invalid
	by the OS after this call returns, and should not be reused by the caller.

	Returns 0 on success.
	Returns -1 on failure.
 */
WAC_LOCAL int32_t os_free_mutex(struct os_mutex * comp);

/*
	int32_t os_acquire_mutex(struct os_mutex * comp, const uint32_t usecs)

	Attempts to obtain ownership of the given os_mutex object for the given number of usecs.

	Note:
		The given number of usecs _MUST_ be greater than or equal to the value
		defined by WACOM_IV_ATTACH_GENERIC_MUTEX_TIMEOUT_MINIMUM_USECS, _OR_ zero.

		If usecs is zero, this fuction will only attempt to obtain ownership of
		the given os_mutex object once before returning.

		If usecs is greater than or equal to the value defined by
		WACOM_IV_ATTACH_GENERIC_MUTEX_TIMEOUT_MINIMUM_USECS, this function will
		attempt to obtain ownership of the given os_mutex object
		(usecs / WACOM_IV_ATTACH_GENERIC_MUTEX_TIMEOUT_MINIMUM_USECS) times if
		unsuccessful before returning.

	Returns 0 if successful and ownership of the given os_mutex object is obtained.
	Returns 1 if the given timeout lapses before ownership of the given os_mutex object can be obtained.
	Returns -1 on failure.
 */
WAC_LOCAL int32_t os_acquire_mutex(struct os_mutex * comp, const uint32_t usecs);

/*
	int32_t os_acquire_mutex_indefinite(struct os_mutex * comp)

	Attempts to obtain ownership of the given os_mutex object without a timeout.

	Returns 0 if successful and ownership of the given os_mutex object is obtained.
	Returns -1 on failure.
 */
WAC_LOCAL int32_t os_acquire_mutex_indefinite(struct os_mutex * comp);

/*
	int32_t os_release_mutex(struct os_mutex * comp)

	Attempts to release ownership of the given os_mutex object.

	Note:
		This _may_ block the caller until an ownership check of the given
		os_mutex objectcan be performed.

	Returns 0 if successful and ownership of the given os_mutex object was released.
	Returns 1 if the given thread ID does not have ownership of the given os_mutex object.
	Returns -1 on failure.
 */
WAC_LOCAL int32_t os_release_mutex(struct os_mutex * comp);

/*
	struct serial_dev * os_open_serial_port(const char * serial_device)

	Allocates a serial_dev structure with the given serial port for use by other functions.

	The serial_device string is a system-specific path / port identifier, and is used in
	debugging output. It must be NULL terminated, byte encoded, and cannot be
	longer than UINT64_MAX characters.

	The given serial port is opened in read/write non-blocking mode, without becoming the controlling console.

	If successful, a pointer to the created serial_dev structure is returned.

	If the function fails, NULL is returned.
 */
WAC_LOCAL struct serial_dev * os_open_serial_port(const char * serial_device);

/*
	int32_t os_close_serial_port(struct serial_dev ** dev)

	Closes the given serial port and frees the given data structure, setting it's
	pointer to NULL.

	This called by wacom_disconnect(), and other functions for error handling during device set up.
	As such, this function should be able to handle cleaning up incomplete
	OS specific serial port structures.

	The memory associated with the given structure will be considered invalid
	by the OS after this call returns, and should not be reused by the caller.
 */
WAC_LOCAL int32_t os_close_serial_port(struct serial_dev ** dev);

/*
	int32_t os_setline_serial_port(struct serial_dev * dev, const uint32_t baud)

	Attempts to set the given baud rate on the given serial port. (Along with the proper flags. See below.)

	If successful, this function returns 0.

	If the attempt fails this function returns a negative value, and the port should
	be considered invalid and closed by the caller. (Reopen if needed.)

	Note: The proper flags for the tablet's use with a serial port are (on a Linux system, adapt for other systems):
			CS8 (8 data bits.)
			CRTSCTS (Enable Request to Send / Clear to Send)
			CREAD (Enable reading)
			HUPCL (Hang up when the last open file descriptor for the port is closed.)
			CLOCAL (Ignore modem control lines (DCD signal))
			IGNBRK (Ignore line break)
			IGNPAR (Ignore parity errors)
			VMIN == 1 (Minimal one byte, for read() to return data.)
			VTIME == 0 (No minimum required time delay, for read() to return data.)
			TIOCSETD == N_MOUSE
			SPIOCSTYPE == 0
 */
WAC_LOCAL int32_t os_setline_serial_port(struct serial_dev * dev, const uint32_t baud);

/*
	int32_t os_write_to_serial_port(struct serial_dev * dev, const uint8_t * cmd, const uint8_t cmd_length)

	Attempts to write a byte string of the given length to the given serial port.

	If successful, this function returns the number of bytes written to the port,
	and is ready to be called again immediately. (Note: The data is considered fully
	written to the port only when the returned value equals the given string length.)

	If the attempt fails due to an error, this function returns -1, and the port should
	be considered invalid and closed by the caller. (Reopen if needed.)
 */
WAC_LOCAL int32_t os_send_to_serial_port(struct serial_dev * dev, const uint8_t * cmd, const uint8_t cmd_length);

/*
	int32_t os_read_from_serial_port(struct serial_dev * dev, uint8_t usecs, uint8_t * out)

	Attempts to reads a single byte from the given serial port for the given
	amount of microseconds.

	If successful, this function returns 1, the read byte is returned in the given out buffer,
	and this function is ready to be called again immediately.

	If the attempt times out, this function returns 0, and is ready to be called
	again immediately.

	If the attempt fails due to an error, this function returns -1, and the port should
	be considered invalid and closed by the caller. (Reopen if needed.)
 */
WAC_LOCAL int32_t os_read_from_serial_port(struct serial_dev * dev, uint8_t usecs, uint8_t * out);

/*
	int32_t os_input_allocate_device(struct wacom * wacom)

	Allocates the memory for retaining the OS specific virtual input device data.

	This is called by wacom_connect() after wacom_reset(), but before wacom_setup().
	As such the specific tablet device is _UNKNOWN_ at this point.

	If the OS must know this information prior to allocating structures, this call should be made a
	no-op on that OS. (Note: os_input_free_device() must still clean up structures successfully
	regardless of this case.)

	Returns 0 on success.
	Returns -1 on failure.
 */
WAC_LOCAL int32_t os_input_allocate_device(struct wacom * wacom);

/*
	int32_t os_input_free_device(struct wacom * wacom)

	Unregisters the OS specific virtual input device from the OS, and
	releases the memory used for retaining the OS specific virtual input device data.

	This called by wacom_disconnect(), and other functions for error handling during device set up.
	As such, this function should be able to handle cleaning up incomplete
	OS specific virtual device structures.

	After this call completes, the wacom->os_input_dev pointer should be NULL, and
	no further processing should be performed for the OS's virtual input device.

	Returns 0 on success
	Returns -1 on failure.
 */
WAC_LOCAL int32_t os_input_free_device(struct wacom * wacom);

/*
	int32_t os_input_register_device(struct wacom * wacom)

	Handles registration of the OS specific virtual input device with the OS.
	Upon return, the OS should be ready to receive input from the tablet.

	Returns 0 on success.
	Returns -1 on failure.
 */
WAC_LOCAL int32_t os_input_register_device(struct wacom * wacom);

/*
	int32_t os_input_submit_input_event(struct wacom * wacom)

	Reads the given wacom structure and submits the current tablet status,
	(pen position, tilt, button status, etc.), to the OS's virtual input device.

	Upon return, the OS should be ready to immediately receive more input from this function.
	(I.e. This function is called repeatedly in a loop to process data from the tablet,
		and _MUST_ _NOT_ block future calls without returning an error status.)

	If the active tool changes, this *should* be reported as a separate single event to the OS.
	(I.e. No changes are reported to the OS except the previous tool being out of proximity of the tablet.)
	wacom_handle_packet() calls this function with wacom->os_input_dev->tool_active != wacom->os_input_dev->tool_pending, in this case,
	and will set wacom->os_input_dev->tool_active to the new tool upon return from this function.
	If the OS cannot handle such a change, it's up to this function to buffer the tool change until the next full report can be made.

	Returns 0 on success.
	Returns -1 if the OS cannot process future data.
		(Note: This error status is fatal, wacom_disconnect() will be called after returning this value.)
 */
WAC_LOCAL int32_t os_input_submit_input_event(struct wacom * wacom);

#endif /* WACOM_IV_ATTACH_INTERNAL_H */

