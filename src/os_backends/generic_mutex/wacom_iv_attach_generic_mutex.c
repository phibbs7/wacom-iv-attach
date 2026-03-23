// SPDX-License-Identifier: GPL-2.0-or-later

/*
 * wacom protocol 4 serial tablet user mode driver
 *
 * Copyright 2026      Patrick Hibbs <30446633+phibbs7@users.noreply.github.com>
 *
 */

#include <stdatomic.h>
#include <stdbool.h>
#include "wacom_iv_attach_generic_mutex.h"
#include "wacom_iv_attach_internal.h"
#include "wacom_iv_attach.h"

WAC_LOCAL struct generic_mutex {
	atomic_bool mutex;
	void * owner;
};

int32_t generic_mutex_init_mutex(struct os_mutex * comp) {
	int32_t ret = -1;
	atomic_bool test = false;
	bool test_ret = false;
	struct generic_mutex * gm = NULL;

	dev_info(comp, "%s - called.\n", __func__);

	if (comp != NULL &&
		comp->sync_allocated == 0 &&
		comp->sync_destroy == 0 &&
		comp->sync_object == NULL) {

		/* Get object. */
		gm = calloc(1, sizeof(*gm));
		if (gm != NULL) {
			ret = os_tid_get_current_tid(&(gm->owner));
			if (ret == 0) {
				ret = os_tid_deep_copy(NULL, gm->owner);
				if (ret == 0) {
					comp->sync_object = (void*)gm;
					comp->sync_allocated = 1;
				} else {
					dev_err(comp, "%s - Failed to copy thread ID.\n", __func__);
					free(gm);
					gm = NULL;
				}
			} else {
				dev_err(comp, "%s - Failed to get current thread ID.\n", __func__);
				free(gm);
				gm = NULL;
			}
		} else {
			dev_err(comp, "%s - Failed to allocate structure.\n", __func__);
		}
	} else {
		dev_err(comp, "%s - Invalid arguments.\n", __func__);
	}

	return ret;
}

int32_t generic_mutex_free_mutex(struct os_mutex * comp) {
	int32_t ret = -1;
	int32_t call_ret = -1;
	uint8_t cmp_ret = 0;
	atomic_bool test = false;
	bool test_ret = false;
	bool delete_me = false;
	struct generic_mutex * gm = NULL;

	dev_info(comp, "%s - called.\n", __func__);

	if (comp != NULL &&
		comp->sync_allocated != 0 &&
		comp->sync_destroy == 0 &&
		comp->sync_object != NULL) {

		/* Get object. */
		gm = (struct generic_mutex *)comp->sync_object;

		do {
			if (comp->sync_allocated != 0 &&
				comp->sync_destroy == 0 &&
				comp->sync_object != NULL &&
				gm == comp->sync_object) {
				test_ret = atomic_compare_exchange_strong(&(gm->mutex), &test, true);
				if (test_ret == true) {
					call_ret = os_tid_compare(gm->owner, NULL, &cmp_ret);
					if (call_ret == 0) {
						if (cmp_ret == 0) {

							/* Delete time. */
							delete_me = true;
						} else {
							/* Try again. */
							test_ret = false;
							atomic_store(&(gm->mutex), false);
						}
					} else {
						if (gm->owner == NULL) {

							/*
								Delete time. 
								(This can never result in a valid comparison.)
							*/
							delete_me = true;
						} else {
							/* Welp, corruption. */
							wacom_exit_process_fault();
						}
					}
				}
			} else {
				/* Object destroyed by another thread? */
				test_ret = true;
				ret = -1;
			}
		} while (test_ret == false);

		/* Time to delete? */
		if (delete_me == true &&
			gm == comp->sync_object) {
			/* Set destroy flag. */
			comp->sync_destroy = 1;

			/*
				Wait for the minimum timeout * 5.

				This allows the scheduler to catch up,
				and abort any pending checks against
				comp->sync_object->mutex.

				(After comp->sync_destroy is set, no other function of
				 our code will dereference comp->sync_object, after that
				 time has passed.

				 Anything else dereferencing it is an unsupported use case.)
			*/
			os_sleep(WACOM_IV_ATTACH_GENERIC_MUTEX_TIMEOUT_MINIMUM_USECS * 5);

			os_tid_destroy(&(gm->owner));
			free(comp->sync_object);
			comp->sync_object = NULL;

			/* Done. */
			ret = 0;
		}
	} else {
		dev_err(comp, "%s - Invalid arguments.\n", __func__);
	}

	return ret;
}

int32_t generic_mutex_acquire_mutex(struct os_mutex * comp, const void * our_tid, const uint32_t usecs) {
	int32_t ret = -1;
	int32_t call_ret = 0;
	uint8_t cmp_ret = 0;
	atomic_bool test = false;
	bool test_ret = false;
	struct generic_mutex * gm = NULL;
	uint32_t sleeps = 0;

	dev_dbg(comp, "%s - called.\n", __func__);

	if (comp != NULL &&
		comp->sync_allocated != 0 &&
		comp->sync_destroy == 0 &&
		comp->sync_object != NULL &&
		our_tid != NULL &&
		(usecs == 0 || (usecs >= WACOM_IV_ATTACH_GENERIC_MUTEX_TIMEOUT_MINIMUM_USECS))) {

		/* Get object. */
		gm = (struct generic_mutex *)comp->sync_object;

		/* Calculate sleeps timer. */
		sleeps = ((usecs >= WACOM_IV_ATTACH_GENERIC_MUTEX_TIMEOUT_MINIMUM_USECS) ? (usecs / WACOM_IV_ATTACH_GENERIC_MUTEX_TIMEOUT_MINIMUM_USECS) : 0);

		do {
			if (comp->sync_allocated != 0 &&
				comp->sync_destroy == 0 &&
				comp->sync_object != NULL &&
				gm == comp->sync_object) {
				test_ret = atomic_compare_exchange_strong(&(gm->mutex), &test, true);
				if (test_ret == true) {
					call_ret = os_tid_compare(gm->owner, NULL, &cmp_ret);
					if (call_ret == 0) {
						if (cmp_ret == 0) {
							if (os_tid_deep_copy(our_tid, gm->owner) == 0) {
								ret = 0; /* Newly acquired. */
							} else {
								dev_err(comp, "%s - Failed to set mutex owner.\n", __func__);
							}
						} else {
							call_ret = os_tid_compare(gm->owner, our_tid, &cmp_ret);
							if (call_ret == 0) {
								if (cmp_ret == 0) {
									ret = 0; /* Already owned. */
								} else {
									/* Try again. */
									test_ret = false;
								}
							} else {
								dev_err(comp, "%s - Failed to compare mutex owner.\n", __func__);
							}
						}
					} else {
						dev_err(comp, "%s - Failed to compare mutex owner.\n", __func__);
					}
					atomic_store(&(gm->mutex), false);
				}

				/* Check if we should try again. */
				if (ret != 0 &&
					test_ret == false) {
					if (sleeps > 0) {
						sleeps = sleeps - 1;
						os_sleep(WACOM_IV_ATTACH_GENERIC_MUTEX_TIMEOUT_MINIMUM_USECS);
						dev_dbg(comp, "%s - test_ret: [%s] ret: [%d] Sleeps remaining [%d].\n", __func__, ((test_ret == true) ? "TRUE" : "FALSE"), ret, sleeps);
					} else {
						/* Timeout. */
						ret = 1;
						test_ret = true;
						dev_dbg(comp, "%s - Timeout.\n", __func__);
					}
				}
			} else {
				/* Object destroyed. */
				test_ret = true;
				ret = -1;
				dev_dbg(comp,
						"%s - Object destroyed. Sync Allocated: [%s] Sync Destroyed: [%s] Sync Object Valid [%s] Same object: [%s].\n",
						__func__,
						((comp->sync_allocated != 0) ? "TRUE" : "FALSE"),
						((comp->sync_destroy == 0) ? "TRUE" : "FALSE"),
						((comp->sync_object != NULL) ? "TRUE" : "FALSE"),
						((gm == comp->sync_object) ? "TRUE" : "FALSE"));
			}
		} while (test_ret == false);
	} else {
		dev_err(comp, "%s - Invalid arguments.\n", __func__);
	}

	return ret;
}

int32_t generic_mutex_acquire_mutex_indefinite(struct os_mutex * comp, const void * our_tid) {
	int32_t ret = -1;

	dev_dbg(comp, "%s - called.\n", __func__);

	do {
		ret = generic_mutex_acquire_mutex(comp, our_tid, WACOM_IV_ATTACH_GENERIC_MUTEX_TIMEOUT_MINIMUM_USECS * 100);
	} while (ret > 0);

	return ret;
}

int32_t generic_mutex_release_mutex(struct os_mutex * comp, const void * our_tid) {
	int32_t ret = -1;
	int32_t call_ret = 0;
	uint8_t cmp_ret = 0;
	atomic_bool test = false;
	bool test_ret = false;
	struct generic_mutex * gm = NULL;

	dev_dbg(comp, "%s - called.\n", __func__);

	if (comp != NULL &&
		comp->sync_allocated != 0 &&
		comp->sync_destroy == 0 &&
		comp->sync_object != NULL &&
		our_tid != NULL) {

		/* Get object. */
		gm = (struct generic_mutex *)comp->sync_object;

		do {
			if (comp->sync_allocated != 0 &&
				comp->sync_destroy == 0 &&
				comp->sync_object != NULL &&
				gm == comp->sync_object) {
				test_ret = atomic_compare_exchange_strong(&(gm->mutex), &test, true);
				if (test_ret == true) {
					call_ret = os_tid_compare(gm->owner, our_tid, &cmp_ret);
					if (call_ret == 0) {
						if (cmp_ret == 0) {
							if (os_tid_deep_copy(NULL, gm->owner) == 0) {
								ret = 0;
							} else {
								dev_err(comp, "%s - Failed to set mutex owner.\n", __func__);
							}
						} else {
							/* Not the owner. */
							ret = 1;
						}
					} else {
						dev_err(comp, "%s - Failed to compare mutex owner.\n", __func__);
					}
					atomic_store(&(gm->mutex), false);
				} else {
					/* Not the owner. */
					ret = 1;
					test_ret = true;
				}
			} else {
				/* Object destroyed. */
				test_ret = true;
				ret = -1;
			}
		} while (test_ret == false);
	} else {
		dev_err(comp, "%s - Invalid arguments.\n", __func__);
	}

	return ret;
}

