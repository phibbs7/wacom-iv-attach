// SPDX-License-Identifier: GPL-2.0-or-later

/*
 * wacom protocol 4 serial tablet user mode driver
 *
 * Copyright 2026      Patrick Hibbs <30446633+phibbs7@users.noreply.github.com>
 *
 */

#define _GNU_SOURCE
#include <sys/types.h>
#include <unistd.h>

#include "wacom_iv_attach_internal.h"
#include "wacom_iv_attach.h"
#include "wacom_iv_attach_linux.h"
#include "wacom_iv_attach_generic_mutex.h"

#include <limits.h>
#include <fcntl.h>
#include <linux/serio.h>
#include <termios.h>
#include <libevdev/libevdev-uinput.h>
#include <time.h>

WAC_LOCAL struct linux_tid {
	pid_t tid;
};

WAC_LOCAL struct linux_serial_fd {
	int32_t fd;
};

WAC_LOCAL struct linux_input_device {
	struct libevdev * evdev_st;
	struct libevdev_uinput * uidev_st;
};

static const struct {
	int device_id;
	int input_id;
} tools[] = {
	{ 0, 0 },
	{ STYLUS_DEVICE_ID, BTN_TOOL_PEN },
	{ ERASER_DEVICE_ID, BTN_TOOL_RUBBER },
	{ CURSOR_DEVICE_ID, BTN_TOOL_MOUSE },
};

int32_t os_sleep(const uint32_t usecs) {
	usleep(usecs);

	return 0;
}

int32_t os_time_get(struct os_time * time_out) {
	int32_t ret = -1;
	struct timespec * tp = NULL;

	dev_dbg(a, "%s - called.\n", __func__);

	if (time_out != NULL &&
		time_out->time_object == NULL) {
		tp = calloc(1, sizeof(*tp));
		if (tp != NULL) {
			if (clock_gettime(CLOCK_MONOTONIC, tp) == 0) {
				time_out->time_object = (void*)tp;
				ret = 0;
			} else {
				dev_err(time_out, "%s - Unable to get current time.\n", __func__);
				free(tp);
				tp = NULL;
			}
		} else {
			dev_err(time_out, "%s - Unable to allocate time struct.\n", __func__);
		}
	} else {
		dev_err(time_out, "%s - Invalid arguments.\n", __func__);
	}

	return ret;
}

int32_t os_time_destroy(struct os_time * time_in) {
	int32_t ret = -1;

	dev_dbg(a, "%s - called.\n", __func__);

	if (time_in != NULL &&
		time_in->time_object != NULL) {
		free(time_in->time_object);
		time_in->time_object = NULL;
		ret = 0;
	} else {
		dev_err(time_in, "%s - Invalid arguments.\n", __func__);
	}

	return ret;
}

int32_t os_time_compare_lapsed(struct os_time * time_start, const uint32_t usecs) {
	int32_t ret = -1;
	struct timespec tp = {0};

	dev_dbg(a, "%s - called. usecs: [%d].\n", __func__, usecs);

	if (time_start != NULL &&
		time_start->time_object != NULL) {
		if (clock_gettime(CLOCK_MONOTONIC, &tp) == 0) {
			ret = (((((struct timespec *)(time_start->time_object))->tv_nsec / 1000) <= ((tp.tv_nsec / 1000) - usecs)) ? 0 : 1);
		} else {
			dev_err(time_out, "%s - Unable to get current time.\n", __func__);
		}
	} else {
		dev_err(time_start, "%s - Invalid arguments.\n", __func__);
	}

	return ret;
}

int32_t os_tid_get_current_tid(void ** tid_out) {
	int32_t ret = -1;
	struct linux_tid * lt = NULL;

	dev_dbg(a, "%s - called.\n", __func__);

	if (tid_out != NULL) {
		lt = calloc(1, sizeof(*lt));
		if (lt != NULL) {
			lt->tid = gettid();
			*tid_out = (void*)lt;
			ret = 0;
		} else {
			dev_err(tid_out, "%s - Unable to allocate OS specific structure for current TID.\n", __func__);
		}
	}

	return ret;
}

int32_t os_tid_deep_copy(const void * in, void * out) {
	int32_t ret = -1;
	struct linux_tid * lt = NULL;

	dev_dbg(a, "%s - called.\n", __func__);

	if (out != NULL) {
		((struct linux_tid *)out)->tid = ((in != NULL) ? ((const struct linux_tid *)in)->tid : 0);
		ret = 0;
	} else {
		dev_err(out, "%s - Unable to deep copy OS specific structure for given TID.\n", __func__);
	}

	return ret;
}

int32_t os_tid_destroy(void ** tid) {
	int32_t ret = -1;
	struct linux_tid * lt = NULL;

	dev_dbg(a, "%s - called.\n", __func__);

	if (tid != NULL &&
		*tid != NULL) {
		lt = (struct linux_tid *)*tid;

		lt->tid = 0;

		free(lt);
		lt = NULL;
		*tid = NULL;
		ret = 0;
	} else {
		dev_err(tid, "%s - Invalid arguments.\n", __func__);
	}

	return ret;
}

int32_t os_tid_compare(const void * a, const void * b, uint8_t * cmp_ret) {
	int32_t ret = -1;

	dev_dbg(a, "%s - called.\n", __func__);

	if (a != NULL &&
		cmp_ret != NULL) {
		*cmp_ret = ((((const struct linux_tid *)a)->tid == ((b != NULL) ? ((const struct linux_tid *)b)->tid : 0)) ? 0 : 1);
		ret = 0;
	} else {
		if (cmp_ret != NULL) {
			*cmp_ret = 1;
		}
		dev_err(a, "%s - Invalid arguments.\n", __func__);
	}

	return ret;
}

int32_t os_allocate_mutex(struct os_mutex * comp) {
	dev_dbg(a, "%s - called.\n", __func__);
	return generic_mutex_init_mutex(comp);
}

int32_t os_free_mutex(struct os_mutex * comp) {
	dev_dbg(a, "%s - called.\n", __func__);
	return generic_mutex_free_mutex(comp);
}

int32_t os_acquire_mutex(struct os_mutex * comp, const uint32_t usecs) {
	int32_t ret = -1;
	void * our_tid = NULL;

	dev_dbg(a, "%s - called.\n", __func__);

	ret = os_tid_get_current_tid(&our_tid);
	if (ret == 0) {
		ret = generic_mutex_acquire_mutex(comp, our_tid, usecs);
		if (os_tid_destroy(&our_tid) != 0) {
			dev_err(wacom, "%s - Unable to release thread ID structure.\n", __func__);
			wacom_exit_process_fault();
		}
	} else {
		dev_err(wacom, "%s - Unable to get current thread ID structure.\n", __func__);
		wacom_exit_process_fault();
	}

	return ret;
}

int32_t os_acquire_mutex_indefinite(struct os_mutex * comp) {
	int32_t ret = -1;
	void * our_tid = NULL;

	dev_dbg(a, "%s - called.\n", __func__);

	ret = os_tid_get_current_tid(&our_tid);
	if (ret == 0) {
		ret = generic_mutex_acquire_mutex_indefinite(comp, our_tid);
		if (os_tid_destroy(&our_tid) != 0) {
			dev_err(wacom, "%s - Unable to release thread ID structure.\n", __func__);
			wacom_exit_process_fault();
		}
	} else {
		dev_err(wacom, "%s - Unable to get current thread ID structure.\n", __func__);
		wacom_exit_process_fault();
	}

	return ret;
}

int32_t os_release_mutex(struct os_mutex * comp) {
	int32_t ret = -1;
	void * our_tid = NULL;

	dev_dbg(a, "%s - called.\n", __func__);

	ret = os_tid_get_current_tid(&our_tid);
	if (ret == 0) {
		ret = generic_mutex_release_mutex(comp, our_tid);
		if (os_tid_destroy(&our_tid) != 0) {
			dev_err(wacom, "%s - Unable to release thread ID structure.\n", __func__);
			wacom_exit_process_fault();
		}
	} else {
		dev_err(wacom, "%s - Unable to get current thread ID structure.\n", __func__);
		wacom_exit_process_fault();
	}

	return ret;
}

struct serial_dev * os_open_serial_port(const char * serial_device) {
	struct serial_dev * ret = NULL;
	struct linux_serial_fd * lsfd = NULL;
	size_t len = 0;

	dev_dbg(a, "%s - called.\n", __func__);

	if (serial_device != NULL) {
		ret = calloc(1, sizeof(*ret));
		if (ret != NULL) {

			len = strlen(serial_device);
			if (len < UINT64_MAX) {
				ret->serial_device_len = (uint64_t)len;
				ret->serial_device = calloc(1, ret->serial_device_len);
				if (ret->serial_device != NULL) {
					memcpy(ret->serial_device, serial_device, ret->serial_device_len);

					lsfd = calloc(1, sizeof(*lsfd));
					if (lsfd != NULL) {

						lsfd->fd = open(ret->serial_device, O_RDWR | O_NOCTTY | O_NONBLOCK);
						if (lsfd->fd >= 0) {
							ret->dev = lsfd;
						} else {
							dev_err(serial_device, "%s - Unable to open serial device [%s].\n", __func__, serial_device);

							lsfd->fd = -1;
							free(lsfd);
							lsfd = NULL;
							free(ret->serial_device);
							ret->serial_device = NULL;
							ret->serial_device_len = 0;
							free(ret);
							ret = NULL;
						}
					} else {
						dev_err(serial_device, "%s - Unable to allocate OS specific structure for device [%s].\n", __func__, serial_device);

						free(ret->serial_device);
						ret->serial_device = NULL;
						ret->serial_device_len = 0;
						free(ret);
						ret = NULL;
					}
				} else {
					dev_err(serial_device, "%s - Unable to allocate serial device string for device [%s].\n", __func__, serial_device);

					ret->serial_device_len = 0;
					free(ret);
					ret = NULL;
				}
			} else {
				dev_err(serial_device, "%s - Unable to allocate serial device string for device [%s]. String too long.\n", __func__, serial_device);

				free(ret);
				ret = NULL;
			}
		} else {
			dev_err(serial_device, "%s - Unable to allocate serial device structure for device [%s].\n", __func__, serial_device);
		}
	}

	return ret;
}

int32_t os_close_serial_port(struct serial_dev ** dev) {
	int32_t ret = -1;
	struct linux_serial_fd * fd = NULL;

	dev_dbg(a, "%s - called.\n", __func__);

	if (dev != NULL && *dev != NULL) {
		fd = (struct linux_serial_fd *)(*dev)->dev;

		if (fd != NULL) {
			if (fd->fd != 0) {
				close(fd->fd);
				fd->fd = 0;
			}
			free((*dev)->dev);
			(*dev)->dev = NULL;
		}

		if ((*dev)->serial_device != NULL) {
			free((*dev)->serial_device);
			(*dev)->serial_device = NULL;
		}
		(*dev)->serial_device_len = 0;

		free(*dev);
		*dev = NULL;

		ret = 0;
	}

	return ret;
}

int32_t os_setline_serial_port(struct serial_dev * dev, const uint32_t baud) {
	int32_t ret = -1;
	int32_t ioctl_arg = 0;
	struct termios t;
	struct linux_serial_fd * fd = NULL;

	dev_dbg(a, "%s - called.\n", __func__);

	if (dev != NULL && dev->serial_device != NULL && dev->serial_device_len > 0) {
		fd = (struct linux_serial_fd *)dev->dev;
		if (fd != NULL && fd->fd != 0) {
			tcgetattr(fd->fd, &t);
			t.c_cflag = CS8 | CRTSCTS | CREAD | HUPCL | CLOCAL;
			t.c_iflag = IGNBRK | IGNPAR;
			t.c_oflag = 0;
			t.c_lflag = 0;
			t.c_cc[VMIN] = 1;
			t.c_cc[VTIME] = 0;
			switch (baud) {
				case 38400:
					cfsetispeed(&t, B38400);
					cfsetospeed(&t, B38400);
					break;
				case 19200:
					cfsetispeed(&t, B19200);
					cfsetospeed(&t, B19200);
					break;
				case 9600:
					cfsetispeed(&t, B9600);
					cfsetospeed(&t, B9600);
					break;
				default:
					ret = -2;
					break;
			};
			if (ret == -1) {
				tcsetattr(fd->fd, TCSANOW, &t);

				ret = 0;
			}
		} else {
			dev_err(dev, "%s - %s [%s].\n", __func__, "Invalid OS specific serial port structure", dev->serial_device);
		}
	} else {
		dev_err(dev, "%s - %s.\n", __func__, "Invalid serial port structure");
	}

	return ret;
}

int32_t os_send_to_serial_port(struct serial_dev * dev, const uint8_t * cmd, const uint8_t cmd_length) {
	int32_t ret = -1;
	int32_t err = 0;
	uint8_t retry = 0;
	const uint8_t * command = cmd;
	uint8_t x = 0;
	struct linux_serial_fd * fd = NULL;

	dev_dbg(a, "%s - called.\n", __func__);

	if (dev != NULL &&
		dev->serial_device != NULL &&
		dev->serial_device_len > 0 &&
		dev->dev != NULL &&
		cmd != NULL &&
		cmd_length > 0 &&
		*cmd != '\0') {
		fd = (struct linux_serial_fd *)dev->dev;
		if (fd != NULL && fd->fd != 0) {

			for (; err != -1 && *command; command++) {
				for (retry = 0; (retry == 0 || (retry < 5 && err == -1)); retry++) {
					err = write(fd->fd, ((const uint8_t *)command), 1);
					dev_dbg(dev, "%s - Attempted to send [0x%x] to device [%s]. Result: %d, Attempt: %d.\n",
							__func__, ((const uint8_t)*command), dev->serial_device, err, retry);
					if (err == 1) {
						/*
							This _should_ work, but at the very least my serial device
							(Keyspan USA-19hs) doesn't actually drain under Linux, even 
							if this call is successful.
						 */
						err = tcdrain(fd->fd);
						if (err == 0) {
							if ((UINT_MAX - x) > 0) {
								x = x + 1;
							}
						} else {
							/* Give a little more time for the underlying UART driver to catch up.... (fallback) */
							os_sleep(10 * 1000);
						}
					} else {
						/* Give a little more time for the underlying UART driver to catch up.... */
						os_sleep(5 * 1000);
					}
				}
			}
			if (x > 0) {
				ret = x;
			} else {
				ret = -1;
			}
		} else {
			ret = -1;
			dev_dbg(dev, "%s - Invalid file descriptor for given serial port structure.\n", __func__);
		}
	} else {
		ret = -1;
		dev_dbg(dev, "%s - Invalid arguments.\n", __func__);
	}

	return ret;
}

int32_t os_read_from_serial_port(struct serial_dev * dev, uint8_t usecs, uint8_t * out) {
	uint8_t byte = 0;
	int32_t ret = -1;
	int32_t call_ret = -1;
	struct linux_serial_fd * fd = NULL;
	struct pollfd pd;

	if (dev != NULL &&
		dev->serial_device != NULL &&
		dev->serial_device_len > 0 &&
		dev->dev != NULL &&
		out != NULL) {
		fd = (struct linux_serial_fd *)dev->dev;
		if (fd != NULL && fd->fd != 0) {
			pd.fd = fd->fd;
			pd.events = POLLIN;
			pd.revents = 0;

			call_ret = poll(&pd, 1, usecs);
			dev_dbg(dev, "%s - Attempted to poll device [%s]. Result: %d, revents: 0x%x.\n",
					__func__, dev->serial_device, call_ret, pd.revents);
			if (call_ret == 0 || (call_ret == 1 && pd.revents == POLLIN)) {
				if (call_ret == 1) {
					call_ret = read(fd->fd, &byte, sizeof(byte));
					dev_dbg(dev, "%s - Attempted to read from device [%s]. Result: %d, Data: [0x%x].\n",
							__func__, dev->serial_device, call_ret, byte);
					if (call_ret == 1) {
						*out = byte;
						ret = 1;
					} else {
						if (call_ret == 0) {
							ret = 0;
						} else {
							ret = -1;
						}
					}
				} else {
					ret = 0;
				}
			} else {
				ret = -1;
			}
		}
	}

	return ret;
}

int32_t os_input_allocate_device(struct wacom * wacom) {
	int32_t ret = -1;
	struct input_dev * dev_st = NULL;
	struct linux_input_device * linux_st = NULL;

	dev_dbg(a, "%s - called.\n", __func__);

	if (wacom != NULL && wacom->os_input_dev == NULL) {
		dev_st = calloc(1, sizeof(*dev_st));
		if (dev_st != NULL) {
			linux_st = calloc(1, sizeof(*linux_st));
			if (linux_st != NULL) {
				dev_st->dev = (void*)linux_st;
				wacom->os_input_dev = dev_st;
				ret = 0;
			} else {
				free(dev_st);
				dev_st = NULL;
			}
		}
	}

	return ret;
}

int32_t os_input_free_device(struct wacom * wacom) {
	int32_t ret = -1;
	struct linux_input_device * linux_st = NULL;

	dev_dbg(a, "%s - called.\n", __func__);

	if (wacom != NULL && wacom->os_input_dev != NULL) {
		linux_st = (struct linux_input_device *)wacom->os_input_dev;
		if (linux_st != NULL) {
			/* linux_st->evdev_st Closed by evdev due to the use of LIBEVDEV_UINPUT_OPEN_MANAGED. */
			if (linux_st->uidev_st != NULL) {
				libevdev_uinput_destroy(linux_st->uidev_st);
				linux_st->uidev_st = NULL;
			}
			linux_st->evdev_st = NULL;
		}
		free(wacom->os_input_dev);
		wacom->os_input_dev = NULL;
		ret = 0;
	}

	return ret;
}

int32_t os_input_register_device(struct wacom * wacom) {
	int32_t ret = -1;
	int32_t call_ret = -1;
	struct input_dev * dev_st = NULL;
	struct linux_input_device * linux_st = NULL;
	struct libevdev * evdev_st = NULL;
	struct libevdev_uinput * uidev_st = NULL;
	struct input_absinfo abs_st = {0};

	dev_dbg(a, "%s - called.\n", __func__);

	if (wacom != NULL &&
		wacom->os_input_dev != NULL &&
		wacom->os_input_dev->id.name != NULL &&
		wacom->os_input_dev->id.version != 0 &&
		wacom->os_input_dev->id.rom_major_ver != 0 &&
		wacom->os_input_dev->dev != NULL) {

		linux_st = (struct linux_input_device *)wacom->os_input_dev->dev;

		if (linux_st != NULL && linux_st->evdev_st == NULL && linux_st->uidev_st == NULL) {
			evdev_st = libevdev_new();
			if (evdev_st != NULL) {
				/* Set up device. */
				libevdev_set_name(evdev_st, wacom->os_input_dev->id.name);
				libevdev_set_id_product(evdev_st, wacom->os_input_dev->id.version);
				libevdev_set_id_version(evdev_st, ((wacom->os_input_dev->id.rom_major_ver << 1) | wacom->os_input_dev->id.rom_minor_ver));

				libevdev_enable_event_type(evdev_st, EV_ABS);

				/* X-Axis. (Note: ABS Resolution is reported in units per millimeter. (units/mm). */
				abs_st.value = 0;
				abs_st.minimum = 0;
				abs_st.maximum = wacom->max_x;
				abs_st.fuzz = 0;
				abs_st.flat = 0;
				abs_st.resolution = wacom->res_x;
				libevdev_enable_event_code(evdev_st, EV_ABS, ABS_X, &abs_st);

				/* Y-Axis. (Note: ABS Resolution is reported in units per millimeter.) (units/mm). */
				abs_st.value = 0;
				abs_st.minimum = 0;
				abs_st.maximum = wacom->max_y;
				abs_st.fuzz = 0;
				abs_st.flat = 0;
				abs_st.resolution = wacom->res_y;
				libevdev_enable_event_code(evdev_st, EV_ABS, ABS_Y, &abs_st);

				/* Pressure. (Note: ABS Resolution is reported in units per millimeter.) (units/mm). */
				abs_st.value = 0;
				abs_st.minimum = -1;
				abs_st.maximum = ((1 << (7 + wacom->extra_z_bits)) - 1);
				abs_st.fuzz = 0;
				abs_st.flat = 0;
				abs_st.resolution = 0;
				libevdev_enable_event_code(evdev_st, EV_ABS, ABS_PRESSURE, &abs_st);

				/* TODO: Tilt support. */
				if (wacom->flags & F_HAS_TILT) {
					libevdev_enable_event_code(evdev_st, EV_ABS, ABS_TILT_X, NULL);
					libevdev_enable_event_code(evdev_st, EV_ABS, ABS_TILT_Y, NULL);
				}

				libevdev_enable_event_code(evdev_st, EV_ABS, ABS_MISC, NULL);

				libevdev_enable_event_type(evdev_st, EV_REL);
				if (wacom->flags & F_HAS_SCROLLWHEEL) {
					/* Scrollwheel. (Note: REL Resolution is reported in units per radian.) */
					libevdev_enable_event_code(evdev_st, EV_REL, REL_WHEEL, NULL);
				}

				libevdev_enable_event_type(evdev_st, EV_KEY);
				libevdev_enable_event_code(evdev_st, EV_KEY, BTN_TOOL_PEN, NULL);
				libevdev_enable_event_code(evdev_st, EV_KEY, BTN_TOOL_RUBBER, NULL);
				libevdev_enable_event_code(evdev_st, EV_KEY, BTN_TOOL_MOUSE, NULL);
				libevdev_enable_event_code(evdev_st, EV_KEY, BTN_TOUCH, NULL);
				libevdev_enable_event_code(evdev_st, EV_KEY, BTN_STYLUS, NULL);
				libevdev_enable_event_code(evdev_st, EV_KEY, BTN_LEFT, NULL);
				libevdev_enable_event_code(evdev_st, EV_KEY, BTN_RIGHT, NULL);
				libevdev_enable_event_code(evdev_st, EV_KEY, BTN_MIDDLE, NULL);
				if (wacom->flags & F_HAS_STYLUS2) {
					libevdev_enable_event_code(evdev_st, EV_KEY, BTN_STYLUS2, NULL);
				}

				libevdev_enable_property(evdev_st, INPUT_PROP_DIRECT);
				if (!(wacom->flags & F_COVERS_SCREEN)) {
					libevdev_enable_property(evdev_st, INPUT_PROP_POINTER);
				}

				/* Register device. */
				call_ret = libevdev_uinput_create_from_device(evdev_st, LIBEVDEV_UINPUT_OPEN_MANAGED, &uidev_st);
				if (call_ret == 0) {
					ret = 0;
					linux_st->uidev_st = uidev_st;
					linux_st->evdev_st = evdev_st;
				} else {
					dev_err(wacom, "%s - failed libevdev_uinput_create_from_device() with status: %d. %s\n",
							__func__,
							call_ret,
							((call_ret * -1) == EPERM || (call_ret * -1) == EACCES) ? "Permission denied." : "");
					libevdev_free(evdev_st);
					uidev_st = NULL;
					linux_st->uidev_st = NULL;
					evdev_st = NULL;
					linux_st->evdev_st = NULL;
				}
			} else {
				dev_err(wacom, "%s - failed libevdev_new().\n",
						__func__);
				linux_st->evdev_st = NULL;
			}
		} else {
			dev_err(wacom, "%s - wacom->os_input_dev structure already set up.\n",
					__func__);
		}
	} else {
		dev_err(wacom, "%s - wacom structure is not set up yet.\n",
				__func__);
	}

	return ret;
}

int32_t os_input_submit_input_event(struct wacom * wacom) {
	int32_t ret = -1;
	int32_t call_ret = 0;
	struct linux_input_device * linux_st = NULL;

	if (wacom != NULL &&
		wacom->os_input_dev != NULL &&
		wacom->os_input_dev->id.name != NULL &&
		wacom->os_input_dev->id.version != 0 &&
		wacom->os_input_dev->id.rom_major_ver != 0 &&
		wacom->os_input_dev->dev != NULL) {

		linux_st = (struct linux_input_device *)wacom->os_input_dev->dev;

		if (linux_st != NULL && linux_st->evdev_st != NULL && linux_st->uidev_st != NULL) {
			/* Set sentinel. */
			ret = -2;

			/* If the current tool has changed, we only report the tool change and return. */
			if (wacom->os_input_dev->tool_active != wacom->os_input_dev->tool_pending && wacom->os_input_dev->tool_pending != 0) {
				call_ret = libevdev_uinput_write_event(linux_st->uidev_st, EV_KEY, tools[wacom->os_input_dev->tool_active].input_id, 0);
				if (call_ret != 0) {
					ret = -1;
					dev_err(wacom, "%s - Unable to report status of tool change. Result: %d.\n",
							__func__, call_ret);
				}
			} else {

				/* Get status from wacom structure, and build report. */
				call_ret = libevdev_uinput_write_event(linux_st->uidev_st, EV_KEY, tools[wacom->os_input_dev->tool_active].input_id, wacom->os_input_dev->tool_in_proximity);
				if (call_ret != 0) {
					ret = -1;
					dev_err(wacom, "%s - Unable to report status of key proximity. Result: %d.\n",
							__func__, call_ret);
				}
				call_ret = libevdev_uinput_write_event(linux_st->uidev_st, EV_ABS, ABS_MISC, wacom->os_input_dev->tool_in_proximity ? tools[wacom->os_input_dev->tool_active].device_id : 0);
				if (call_ret != 0) {
					ret = -1;
					dev_err(wacom, "%s - Unable to report status of abs misc. Result: %d.\n",
							__func__, call_ret);
				}
				call_ret = libevdev_uinput_write_event(linux_st->uidev_st, EV_ABS, ABS_X, wacom->os_input_dev->tool_abs_x);
				if (call_ret != 0) {
					ret = -1;
					dev_err(wacom, "%s - Unable to report status of abs x. Result: %d.\n",
							__func__, call_ret);
				}
				call_ret = libevdev_uinput_write_event(linux_st->uidev_st, EV_ABS, ABS_Y, wacom->os_input_dev->tool_abs_y);
				if (call_ret != 0) {
					ret = -1;
					dev_err(wacom, "%s - Unable to report status of abs y. Result: %d.\n",
							__func__, call_ret);
				}
				call_ret = libevdev_uinput_write_event(linux_st->uidev_st, EV_ABS, ABS_PRESSURE, wacom->os_input_dev->tool_abs_pressure);
				if (call_ret != 0) {
					ret = -1;
					dev_err(wacom, "%s - Unable to report status of abs pressure. Result: %d.\n",
							__func__, call_ret);
				}

				if (wacom->os_input_dev->tool_active != CURSOR) {
					call_ret = libevdev_uinput_write_event(linux_st->uidev_st, EV_KEY, BTN_TOUCH, wacom->os_input_dev->button_1);
					if (call_ret != 0) {
						ret = -1;
						dev_err(wacom, "%s - Unable to report status of button touch. Result: %d.\n",
								__func__, call_ret);
					}
					call_ret = libevdev_uinput_write_event(linux_st->uidev_st, EV_KEY, BTN_STYLUS, wacom->os_input_dev->button_2);
					if (call_ret != 0) {
						ret = -1;
						dev_err(wacom, "%s - Unable to report status of button stylus. Result: %d.\n",
								__func__, call_ret);
					}
					call_ret = libevdev_uinput_write_event(linux_st->uidev_st, EV_KEY, BTN_STYLUS2, wacom->os_input_dev->button_4);
					if (call_ret != 0) {
						ret = -1;
						dev_err(wacom, "%s - Unable to report status of button stylus2. Result: %d.\n",
								__func__, call_ret);
					}
				} else {
					call_ret = libevdev_uinput_write_event(linux_st->uidev_st, EV_KEY, BTN_LEFT, wacom->os_input_dev->button_1);
					if (call_ret != 0) {
						ret = -1;
						dev_err(wacom, "%s - Unable to report status of button left. Result: %d.\n",
								__func__, call_ret);
					}
					call_ret = libevdev_uinput_write_event(linux_st->uidev_st, EV_KEY, BTN_RIGHT, wacom->os_input_dev->button_2);
					if (call_ret != 0) {
						ret = -1;
						dev_err(wacom, "%s - Unable to report status of button right. Result: %d.\n",
								__func__, call_ret);
					}
					call_ret = libevdev_uinput_write_event(linux_st->uidev_st, EV_KEY, BTN_MIDDLE, wacom->os_input_dev->button_4);
					if (call_ret != 0) {
						ret = -1;
						dev_err(wacom, "%s - Unable to report status of button middle. Result: %d.\n",
								__func__, call_ret);
					}
					/* handle relative wheel for non-stylus device */
					call_ret = libevdev_uinput_write_event(linux_st->uidev_st, EV_REL, REL_WHEEL, wacom->os_input_dev->tool_rel_wheel);
					if (call_ret != 0) {
						ret = -1;
						dev_err(wacom, "%s - Unable to report status of rel_wheel. Result: %d.\n",
								__func__, call_ret);
					}
				}

				/* TODO: Tilt. 
				if (wacom->flags & F_HAS_TILT) {
					
				}*/

				/* TODO: Menu strip buttons. */

			}

			/* Final call to make report submission to the OS. */
			if (ret != -1) {
				ret = -1;
				call_ret = libevdev_uinput_write_event(linux_st->uidev_st, EV_SYN, SYN_REPORT, 0);
				if (call_ret == 0) {
					ret = 0;
				} else {
					dev_err(wacom, "%s - Unable to submit virtual input device report to OS. Result: %d.\n",
							__func__, call_ret);
				}
			} else {
				dev_err(wacom, "%s - Unable to construct virtual input device report.\n",
						__func__);
			}
		} else {
			dev_err(wacom, "%s - wacom->os_input_dev structure is not set up yet.\n",
					__func__);
		}
	} else {
		dev_err(wacom, "%s - wacom structure is not set up yet.\n",
				__func__);
	}

	return ret;
}

