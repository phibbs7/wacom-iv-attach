// SPDX-License-Identifier: GPL-2.0-or-later

/*
 * wacom protocol 4 serial tablet user mode driver
 *
 * Copyright 2026      Patrick Hibbs <30446633+phibbs7@users.noreply.github.com>
 *
 */

#ifndef WACOM_IV_ATTACH_GENERIC_MUTEX_H
#define WACOM_IV_ATTACH_GENERIC_MUTEX_H

#define WACOM_IV_ATTACH_GENERIC_MUTEX_TIMEOUT_MINIMUM_USECS 100

#include "wacom_iv_attach_internal.h"

/*
	int32_t generic_mutex_init_mutex(struct os_mutex * comp)

	Allocates a mutex in the given os_mutex object and makes it ready for use.

	Note:
		This function can only be called _ONCE_ per os_mutex object.

		Calling generic_mutex_free_mutex() prior to this function with the
		same previously allocated os_mutex object will _NOT_ reinitialize
		nor reallocate the the given os_mutex object.

	Returns 0 on success.
	Returns -1 on failure.
 */
WAC_LOCAL int32_t generic_mutex_init_mutex(struct os_mutex * comp);

/*
	int32_t generic_mutex_free_mutex(struct os_mutex * comp)

	Destroys the mutex in the given os_mutex object. The given os_mutex
	object must _NOT_ be owned by any thread when this function is called.

	Note:
		Once this function is called for a given os_mutex object, and it
		returns successfully, that os_mutex object is rendered _PERMANENTLY_
		unusable.

		Only call this function once you are sure you no longer need the given
		os_mutex object.

		If this function cannot determine the ownership status of a given
		os_mutex object, it may call wacom_exit_process_fault(). Which
		does not return, and will abort() the calling process.

	Returns 0 on success.
	Returns -1 on failure.
 */
WAC_LOCAL int32_t generic_mutex_free_mutex(struct os_mutex * comp);

/*
	int32_t generic_mutex_acquire_mutex(struct os_mutex * comp, const void * our_tid, const uint32_t usecs)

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
WAC_LOCAL int32_t generic_mutex_acquire_mutex(struct os_mutex * comp, const void * our_tid, const uint32_t usecs);

/*
	int32_t generic_mutex_acquire_mutex_indefinite(struct os_mutex * comp, const void * our_tid)

	Attempts to obtain ownership of the given os_mutex object without a timeout.

	Returns 0 if successful and ownership of the given os_mutex object is obtained.
	Returns -1 on failure.
 */
WAC_LOCAL int32_t generic_mutex_acquire_mutex_indefinite(struct os_mutex * comp, const void * our_tid);

/*
	int32_t generic_mutex_release_mutex(struct os_mutex * comp, void * our_tid)

	Attempts to release ownership of the given os_mutex object.

	Note:
		This _may_ block the caller until an ownership check of the given
		os_mutex objectcan be performed.

	Returns 0 if successful and ownership of the given os_mutex object was released.
	Returns 1 if the given thread ID does not have ownership of the given os_mutex object.
	Returns -1 on failure.
 */
WAC_LOCAL int32_t generic_mutex_release_mutex(struct os_mutex * comp, const void * our_tid);

#endif /* WACOM_IV_ATTACH_GENERIC_MUTEX_H */

