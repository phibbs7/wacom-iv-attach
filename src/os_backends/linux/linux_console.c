// SPDX-License-Identifier: GPL-2.0-or-later

/*
 * wacom protocol 4 serial tablet user mode driver
 *
 * Copyright 2026      Patrick Hibbs <30446633+phibbs7@users.noreply.github.com>
 *
 */

#ifdef ENABLE_SYSTEMD_SUPPORT
#define _GNU_SOURCE
#include <sys/types.h>
#include <unistd.h>
#include <systemd/sd-daemon.h>
#endif /* ENABLE_SYSTEMD_SUPPORT */

#include "wacom_iv_attach.h"
#include <signal.h>
#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

static int done = 0;

void usage() {
	printf("%s\n", "Usage:");
	printf("%s\n", "wacom_iv_attach [-v] [-d<0-6>] </path/to/port>");
	printf("%s\n", "-d<0-6> : Set log level.");
	printf("%s\n", "-v : Print build version number.");
	return;
}

void sig_handler(int arg) {
	done = 1;

	return;
}

int main(int argc, char** argv) {
	int ret = 0;
	struct wacom * wac = NULL;
	struct sigaction act = { 0 };
	char * path = NULL;
	uint8_t level = 0;
	uint8_t bad_option = 0;
	uint32_t major, minor, patch = 0;

	/* Handle args. */
	if (argc > 1) {
		for (size_t x = 1; ((x < argc) && bad_option == 0); x++) {
			if (argv[x][0] == '-') {
				if (argv[x][1] == 'd') {
					switch(argv[x][2]) {
						case '0':
							level = 0;
							break;
						case '1':
							level = 1;
							break;
						case '2':
							level = 2;
							break;
						case '3':
							level = 3;
							break;
						case '4':
							level = 4;
							break;
						case '5':
							level = 5;
							break;
						case '6':
							level = 6;
							break;
						default:
							printf("%s\n", "Unsupported log level.");
							bad_option = 1;
							break;
					};
					if (bad_option == 0) {
						wacom_set_log_level(level);
					}
				} else {
					if (argv[x][1] == 'v') {
						wacom_get_build_version(&major, &minor, &patch);
						printf("wacom-iv-attach Version %d.%d.%d\n", major, minor, patch);
						return 0;
					}
				}
			} else {
				path = argv[x];
			}
		}
	}

	if (path != NULL && bad_option == 0) {
		act.sa_handler = &sig_handler;
		if (sigaction(SIGHUP, &act, NULL) == 0) {
			if (wacom_get_api_version() == WACOM_IV_ATTACH_API_VERSION) {
				ret = wacom_connect(path, &wac);
				if (ret == 0) {
#ifdef ENABLE_SYSTEMD_SUPPORT
					sd_notifyf(0, "READY=1\nSTATUS=Processing data from tablet...\nMAINPID=%lu", (unsigned long) getpid());
#endif /* ENABLE_SYSTEMD_SUPPORT */
					while (!done) {
						ret = wacom_interrupt(wac);
						if (ret != 0) {
							printf("%s %d.\n", "wacom_interrupt() failed. Result:", ret);
							done = 1;
						}
					}
					ret = wacom_disconnect(&wac);
					if (ret != 0) {
						printf("%s %d.\n", "wacom_disconnect() failed. Result:", ret);
					}
				} else {
					printf("%s %d.\n", "wacom_connect() failed. Result:", ret);
				}
			} else {
				printf("Unknown API version [%d]. Was expecting [%d].", wacom_get_api_version(), WACOM_IV_ATTACH_API_VERSION);
			}
		} else {
			printf("%s %d.\n", "Failed to register signal handler. Result:", errno);
		}
	} else {
		usage();
		ret = -1;
	}

	return ret;
}

