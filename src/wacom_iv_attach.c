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

#include "wacom_iv_attach_internal.h"
#include "wacom_iv_attach.h"

static uint8_t WACOM_GLOBAL_LOG_LEVEL = 1; /* Default: dev_err and dev_msg. */
static uint8_t WACOM_GLOBAL_IS_FAULTED = -1;

uint32_t wacom_get_api_version() {
	return WACOM_IV_ATTACH_API_VERSION;
}

void wacom_get_build_version(uint32_t * major, uint32_t * minor, uint32_t * patch) {
	if (major != NULL) {
		*major = WACOM_IV_ATTACH_VERSION_MAJOR;
	}
	if (minor != NULL) {
		*minor = WACOM_IV_ATTACH_VERSION_MINOR;
	}
	if (patch != NULL) {
		*patch = WACOM_IV_ATTACH_VERSION_PATCH;
	}

	return;
}

uint8_t wacom_get_log_level() {
	return WACOM_GLOBAL_LOG_LEVEL;
}

void wacom_set_log_level(const uint8_t level) {
	dev_info(wacom, "%s - called.\n", __func__);

	WACOM_GLOBAL_LOG_LEVEL = level;

	return;
}

uint8_t wacom_is_process_faulted() {
	return WACOM_GLOBAL_IS_FAULTED;
}

void wacom_exit_process_fault() {
	/* Set kill flag. */
	WACOM_GLOBAL_IS_FAULTED = 0;

	/* Kill the current process. */
	abort();

	/* Last resort. Infinite loop. */
	while (1) {
		os_sleep(10 * 100);
	}
}

static void wacom_handle_model_response(struct wacom *wacom)
{
	int32_t major_v, minor_v, r = 0;
	char *p = NULL;

	dev_pkt_dbg(wacom, "%s - called.\n", __func__);

	if (wacom != NULL) {
		p = strrchr(wacom->data, 'V');
		if (p)
			r = sscanf(p + 1, "%u.%u", &major_v, &minor_v);
		if (r != 2)
			major_v = minor_v = 0;
		else {
			wacom->os_input_dev->id.rom_major_ver = major_v;
			wacom->os_input_dev->id.rom_minor_ver = minor_v;
		}

		switch (wacom->data[2] << 8 | wacom->data[3]) {
			case MODEL_CINTIQ:	/* UNTESTED */
			case MODEL_CINTIQ2:
				if ((wacom->data[2] << 8 | wacom->data[3]) == MODEL_CINTIQ) {
					wacom->os_input_dev->id.name = "Wacom Cintiq";
					wacom->os_input_dev->id.version = MODEL_CINTIQ;
				} else {
					wacom->os_input_dev->id.name = "Wacom Cintiq II";
					wacom->os_input_dev->id.version = MODEL_CINTIQ2;
				}
				wacom->res_x = 508;
				wacom->res_y = 508;

				switch (wacom->data[5] << 8 | wacom->data[6]) {
					case 0x3731: /* PL-710 */
						wacom->res_x = 2540;
						wacom->res_y = 2540;
					case 0x3535: /* PL-550 */
					case 0x3830: /* PL-800 */
						wacom->extra_z_bits = 2;
				};

				wacom->flags = F_COVERS_SCREEN;
				wacom->result = ESUCCESS;
				break;

			case MODEL_PENPARTNER:
				wacom->os_input_dev->id.name = "Wacom Penpartner";
				wacom->os_input_dev->id.version = MODEL_PENPARTNER;
				wacom->res_x = 1000;
				wacom->res_y = 1000;
				wacom->result = ESUCCESS;
				break;

			case MODEL_GRAPHIRE:
				wacom->os_input_dev->id.name = "Wacom Graphire";
				wacom->os_input_dev->id.version = MODEL_GRAPHIRE;
				wacom->res_x = 1016;
				wacom->res_y = 1016;
				wacom->max_x = 5103;
				wacom->max_y = 3711;
				wacom->extra_z_bits = 2;
				wacom->eraser_mask = 0x08;
				wacom->flags = F_HAS_STYLUS2 | F_HAS_SCROLLWHEEL;
				wacom->result = ESUCCESS;
				break;

			case MODEL_ARTPAD_II:
				wacom->os_input_dev->id.name = "Wacom ArtPad II";
				wacom->os_input_dev->id.version = MODEL_ARTPAD_II;
				if (major_v == 1 && minor_v <= 2) {
					wacom->extra_z_bits = 0; /* UNTESTED */
				}
				wacom->result = ESUCCESS;
				break;

			case MODEL_DIGITIZER_II:
				wacom->os_input_dev->id.name = "Wacom Digitizer II";
				wacom->os_input_dev->id.version = MODEL_DIGITIZER_II;
				if (major_v == 1 && minor_v <= 2) {
					wacom->extra_z_bits = 0; /* UNTESTED */
				}
				wacom->result = ESUCCESS;
				break;

			default:
				dev_err(wacom, "%s - Unsupported Wacom model [%s].\n",
						__func__,
						wacom->data);
				wacom->result = EUNKNOWNDEV;
				return;
		};

		dev_msg(wacom, "%s - Detected %s tablet, ROM version %u.%u\n",
				__func__,
				wacom->os_input_dev->id.name,
				wacom->os_input_dev->id.rom_major_ver,
				wacom->os_input_dev->id.rom_minor_ver);
	}

	return;
}

static void wacom_handle_configuration_response(struct wacom *wacom)
{
	int32_t r = 0;
	int32_t skip = 0;

	dev_pkt_dbg(wacom, "%s - called.\n", __func__);

	if (wacom != NULL) {
		dev_dbg(wacom, "%s %s\n", "Configuration string:", wacom->data);
		r = sscanf(wacom->data, "~R%x,%u,%u,%u,%u", &skip, &skip, &skip,
					&wacom->res_x, &wacom->res_y);
		if (r != 5) {
			dev_warn(wacom, "%s\n", "could not get resolution.");
		}
	}

	return;
}

static void wacom_handle_coordinates_response(struct wacom *wacom)
{
	int32_t r = 0;

	dev_pkt_dbg(wacom, "%s - called.\n", __func__);

	if (wacom != NULL) {
		dev_dbg(wacom, "Coordinates string: %s\n", wacom->data);
		r = sscanf(wacom->data, "~C%u,%u", &wacom->max_x, &wacom->max_y);
		if (r != 2) {
			dev_warn(wacom, "%s\n", "could not get max coordinates.");
		}
	}

	return;
}

/*
	int32_t wacom_handle_response(struct wacom * wacom)

	Handles tablet command responses.

	Returns 0 on success.
	Returns -1 on failure.
 */
static int32_t wacom_handle_response(struct wacom *wacom)
{
	int32_t ret = -1;

	dev_pkt_dbg(wacom, "%s - called.\n", __func__);

	if (wacom != NULL) {
		if (wacom->data[0] != '~' || wacom->data[1] != wacom->expect) {
			dev_err(wacom,
					"Wacom got an unexpected response: %s\n", wacom->data);
			wacom->result = ERESPONSE;
		} else {
			wacom->result = ESUCCESS;
			ret = 0;

			switch (wacom->data[1]) {
			case '#':
				wacom_handle_model_response(wacom);
				break;
			case 'R':
				wacom_handle_configuration_response(wacom);
				break;
			case 'C':
				wacom_handle_coordinates_response(wacom);
				break;
			default:
				dev_err(wacom,
						"Wacom got an unknown response: %s\n", wacom->data);
				wacom->result = EUNKRESPONSE;
				ret = -1;
				break;
			};
		}

		if (wacom->result == ESUCCESS) {
			/* Set cmd_done. */
			wacom->cmd_done = 1;
		}
	}

	return ret;
}

/*
	void wacom_clear_data_buf(struct wacom * wacom)

	Clears the internal data buffer for processing packets / command responses
	from the tablet.
 */
static void wacom_clear_data_buf(struct wacom *wacom)
{
	dev_pkt_dbg(wacom, "%s - called.\n", __func__);

	if (wacom != NULL) {
		memset(wacom->data, 0, DATA_SIZE);
		wacom->idx = 0;
	}

	return;
}

/*
	int32_t wacom_handle_packet(struct wacom * wacom)

	Handles tablet status packets, and calls os_input_submit_input_event() if needed.

	Returns 0 on success.
	Returns -1 on failure.
 */
static int32_t wacom_handle_packet(struct wacom *wacom)
{
	int32_t ret = -1;
	uint8_t in_proximity_p, stylus_p, button = 0;
	uint32_t tool = 0;
	int32_t x, y, z = 0;

	dev_pkt_dbg(wacom, "%s - called.\n", __func__);

	if (wacom != NULL && wacom->os_input_dev != NULL) {
		/*
		 * Translation loop.
		 *
		 * This is meant to handle converting the tablet data into an internal
		 * representation that can be used by the OS specific backends.
		 *
		 */

		/* Get tool status. */
		in_proximity_p = wacom->data[0] & 0x40;
		stylus_p = wacom->data[0] & 0x20;
		button = (wacom->data[3] & 0x78) >> 3;

		/* Get tool position. */
		x = (wacom->data[0] & 3) << 14 | wacom->data[1]<<7 | wacom->data[2];
		y = (wacom->data[3] & 3) << 14 | wacom->data[4]<<7 | wacom->data[5];

		/* Run pressure calculation. */
		if (in_proximity_p && stylus_p) {
			z = wacom->data[6] & 0x7f;
			if (wacom->extra_z_bits >= 1) {
				z = z << 1 | (wacom->data[3] & 0x4) >> 2;
			}
			if (wacom->extra_z_bits > 1) {
				z = z << 1 | (wacom->data[0] & 0x4) >> 2;
			}
			z = z ^ (0x40 << wacom->extra_z_bits);
		} else {
			z = -1;
		}

		/* Determine tool type, and report immediately if changed.
		   (We don't change the other values until after this report is made.) */
		if (stylus_p) {
			tool = (button & wacom->eraser_mask) ? ERASER : STYLUS;
		} else {
			tool = CURSOR;
		}
		if (tool != wacom->os_input_dev->tool_active && wacom->os_input_dev->tool_active != 0) {
			wacom->os_input_dev->tool_pending = tool;
			ret = os_input_submit_input_event(wacom);
			if (ret != 0) {
				return ret;
			}
		}
		wacom->os_input_dev->tool_active = tool;

		/* Set tool position and proximity. */
		wacom->os_input_dev->tool_in_proximity = in_proximity_p;
		wacom->os_input_dev->tool_abs_x = x;
		wacom->os_input_dev->tool_abs_y = y;

		/* Set pressure data for pen tool, and calculate relative wheel for cursor tool. */
		wacom->os_input_dev->tool_abs_pressure = z;
		if (wacom->os_input_dev->tool_active == CURSOR) {
			/* handle relative wheel for non-stylus device */
			z = (wacom->data[6] & 0x30) >> 4;
			if (wacom->data[6] & 0x40) {
				z = -z;
			}
			wacom->os_input_dev->tool_rel_wheel = z;
		}

		/* Determine button state. */
		wacom->os_input_dev->button_1 = button & 1;
		wacom->os_input_dev->button_2 = button & 2;
		wacom->os_input_dev->button_4 = button & 4;

		/* TODO: Tilt data.
		if (wacom->flags & F_HAS_TILT) {
			
		}*/

		/* TODO: Menu strip buttons. */
		

		/* Submit report to OS. */
		ret = os_input_submit_input_event(wacom);
	} else {
		dev_err(wacom, "%s - wacom structure is not set up yet.\n",
				__func__);
	}

	return ret;
}

static int32_t _internal_wacom_interrupt(struct wacom * wacom) {
	int32_t ret = -1;
	int32_t call_ret = 0;
	uint8_t data = 0;

	dev_dbg(wacom, "%s - called.\n", __func__);

	/* Check args. */
	if (wacom_is_process_faulted() != 0 &&
		wacom != NULL &&
		wacom->serio != NULL &&
		wacom->serio->serial_device != NULL &&
		wacom->serio->serial_device_len > 0 &&
		wacom->os_input_dev != NULL) {

		/* Read tablet data from serial port. */
		call_ret = os_read_from_serial_port(wacom->serio, 10, &data);
		if (call_ret == 0) {

			/* No data available. */
			ret = 0;
		} else {
			if (call_ret == 1) {

				/* Process the data. */
				if (data & 0x80) {
					wacom->idx = 0;
				}

				/*
				 * We're either expecting a carriage return-terminated ASCII
	 			 * response string, or a seven-byte packet with the MSB set on
				 * the first byte.
				 *
				 * Note however that some tablets (the PenPartner, for
				 * example) don't send a carriage return at the end of a
	 			 * command.  We handle these by waiting for timeout.
				 */
				if (data == '\r' && !(wacom->data[0] & 0x80)) {
					ret = wacom_handle_response(wacom);
					wacom_clear_data_buf(wacom);
				} else {

					/* Leave place for 0 termination, and add the data to the buffer. */
					if (wacom->idx > (DATA_SIZE - 2)) {
						dev_dbg(wacom,
								"throwing away %d bytes of garbage\n", wacom->idx);
						wacom_clear_data_buf(wacom);
					}
					wacom->data[wacom->idx++] = data;

					/* Done processing this data byte. */
					ret = 0;

					/* Check if this was the last byte for a packet. */
					if (wacom->idx == PACKET_LENGTH && (wacom->data[0] & 0x80)) {
						ret = wacom_handle_packet(wacom);
						wacom_clear_data_buf(wacom);
					}
				}
			} else {

				/* Failure. */
				dev_err(wacom, "%s - Failed to read data from tablet's serial port [%s].\n", __func__, wacom->serio->serial_device);
			}
		}
	} else {
		dev_err(wacom, "%s - wacom structure is not set up yet.\n",
				__func__);
	}

	return ret;
}

int32_t wacom_interrupt(struct wacom * wacom) {
	int32_t ret = -1;
	int32_t call_ret = 0;
	uint8_t data = 0;

	dev_dbg(wacom, "%s - called.\n", __func__);

	/* Check args. */
	if (wacom_is_process_faulted() != 0 &&
		wacom != NULL &&
		wacom->serio != NULL &&
		wacom->serio->serial_device != NULL &&
		wacom->serio->serial_device_len > 0 &&
		wacom->os_input_dev != NULL) {

		call_ret = os_acquire_mutex_indefinite(&(wacom->mutex_lck));
		if (call_ret == 0) {

			/* Call real function. */
			ret =_internal_wacom_interrupt(wacom);

			/* Release mutex. */
			call_ret = os_release_mutex(&(wacom->mutex_lck));
			if (call_ret != 0) {
				dev_err(wacom, "%s - failed to release mutex.\n", __func__);
				ret = -1;
				wacom_exit_process_fault();
			}
		} else {
			dev_err(wacom, "%s - Unable to acquire mutex.\n", __func__);
		}
	} else {
		dev_err(wacom, "%s - wacom structure is not set up yet.\n",
				__func__);
	}

	return ret;
}

static int32_t wacom_send(struct wacom *wacom, const uint8_t *cmd, const uint8_t cmd_length, const char *desc) {
	int err = 0;
	int ret = -1;

	dev_dbg(wacom, "%s - called.\n", __func__);

	if (wacom_is_process_faulted() != 0 && wacom != NULL && wacom->os_input_dev != NULL) {

		if (cmd != NULL && *cmd != '\0') {

			err = os_send_to_serial_port(wacom->serio, cmd, cmd_length);
			if (err == cmd_length) {

				ret = 0;

			} else {
				dev_err(wacom, "%s - unable to send [%s] CMD to device. Status: %d.\n",
						__func__, (desc != NULL ? desc : "data"), err);
			}
		} else {
			dev_dbg(wacom, "%s CMD invalid!\n", __func__);
			ret = -1;
		}
	} else {
		dev_dbg(wacom, "%s wacom structure invalid!\n", __func__);
		ret = -1;
	}

	return ret;
}

static int32_t wacom_send_and_wait(struct wacom *wacom, const uint8_t *cmd, const uint8_t cmd_length, const char *desc)
{
	int err = 0;
	int ret = -1;
	int call_ret = 0;
	unsigned long u = 0;

	dev_dbg(wacom, "%s - called.\n", __func__);

	if (wacom_is_process_faulted() != 0 && wacom != NULL && wacom->os_input_dev != NULL) {

		if (cmd != NULL && *cmd != '\0') {

			wacom->expect = (cmd[0] == '\r') ? cmd[2] : cmd[1];
			wacom->cmd_done = 0; /* This function holds the lock when called. */

			err = os_time_get(&(wacom->cmd_start_time));
			if (err == 0) {

				err = os_send_to_serial_port(wacom->serio, cmd, cmd_length);
				if (err == cmd_length) {
					do {
						call_ret = _internal_wacom_interrupt(wacom);
						if (call_ret == 0) {
							if (wacom->cmd_done == 0) {
								err = os_time_compare_lapsed((&(wacom->cmd_start_time)), CMD_TIMEOUT);
							}
						}
					} while ((wacom->cmd_done == 0) && (err == 1) && (call_ret == 0));

					if (err == 0 && wacom->cmd_done == 0) {
						/* Timeout and not signaled, process what we've received. */
						wacom_handle_response(wacom);
					}

					ret = os_time_destroy(&(wacom->cmd_start_time));
					if (ret != 0) {
						dev_err(wacom, "%s - unable to destroy time object.\n", __func__);
						wacom_exit_process_fault();
					}

					ret = ((wacom->result == 0) ? 0 : -1);
					wacom->expect = 0;

				} else {
					dev_err(wacom, "%s - unable to send [%s] CMD to device. Status: %d.\n",
							__func__, (desc != NULL ? desc : "data"), err);
				}
			} else {
				dev_err(wacom, "%s - unable to get current time.\n", __func__);
			}
		} else {
			dev_dbg(wacom, "%s CMD invalid!\n", __func__);
			ret = -1;
		}
	} else {
		dev_dbg(wacom, "%s wacom structure invalid!\n", __func__);
		ret = -1;
	}

	return ret;
}

static int32_t wacom_send_setup_string(struct wacom *wacom)
{
	const uint8_t *cmd;
	uint8_t cmd_length = 0;

	dev_info(wacom, "%s - called.\n", __func__);

	if (wacom == NULL || wacom->os_input_dev == NULL || wacom->os_input_dev->id.version == 0) {
		dev_err(wacom, "%s - %s.\n", __func__, "Invalid wacom structure");
		return -1;
	}

	switch (wacom->os_input_dev->id.version) {
	case MODEL_CINTIQ:	/* UNTESTED */
		cmd = COMMAND_ORIGIN_IN_UPPER_LEFT
			COMMAND_TRANSMIT_AT_MAX_RATE
			COMMAND_ENABLE_CONTINUOUS_MODE
			COMMAND_START_SENDING_PACKETS;

		cmd_length = COMMAND_ORIGIN_IN_UPPER_LEFT_LEN +
					COMMAND_TRANSMIT_AT_MAX_RATE_LEN +
					COMMAND_ENABLE_CONTINUOUS_MODE_LEN +
					COMMAND_START_SENDING_PACKETS_LEN;
		break;

	case MODEL_PENPARTNER:
		cmd = COMMAND_ENABLE_PRESSURE_MODE
			COMMAND_START_SENDING_PACKETS;

		cmd_length = COMMAND_ENABLE_PRESSURE_MODE_LEN +
			COMMAND_START_SENDING_PACKETS_LEN;
		break;

	default:
		cmd = COMMAND_ENABLE_MULTI_MODE_INPUT
			COMMAND_ORIGIN_IN_UPPER_LEFT
			COMMAND_ENABLE_ALL_MACRO_BUTTONS
			COMMAND_DISABLE_GROUP_1_MACRO_BUTTONS
			COMMAND_TRANSMIT_AT_MAX_RATE
			COMMAND_DISABLE_INCREMENTAL_MODE
			COMMAND_ENABLE_CONTINUOUS_MODE
			COMMAND_Z_FILTER
			COMMAND_START_SENDING_PACKETS;

		cmd_length = COMMAND_ENABLE_MULTI_MODE_INPUT_LEN +
			COMMAND_ORIGIN_IN_UPPER_LEFT_LEN +
			COMMAND_ENABLE_ALL_MACRO_BUTTONS_LEN +
			COMMAND_DISABLE_GROUP_1_MACRO_BUTTONS_LEN +
			COMMAND_TRANSMIT_AT_MAX_RATE_LEN +
			COMMAND_DISABLE_INCREMENTAL_MODE_LEN +
			COMMAND_ENABLE_CONTINUOUS_MODE_LEN +
			COMMAND_Z_FILTER_LEN +
			COMMAND_START_SENDING_PACKETS_LEN;
		break;
	}

	return wacom_send(wacom, cmd, cmd_length, "set configuration string");
}

/*
	int32_t wacom_setup(struct wacom * wacom)

	Handles device detection and configuration after reset negotiation.
	When this call returns success, the given wacom structure will contain valid
	information about the attached tablet.

	Returns 0 on success.
	Returns -1 on failure.
 */
static int32_t wacom_setup(struct wacom * wacom)
{
	int err = 0;

	dev_info(wacom, "%s - called.\n", __func__);

	if (wacom == NULL && wacom->os_input_dev != NULL && wacom->serio != NULL) {
		dev_err(wacom, "%s - %s.\n", __func__, "Invalid wacom structure");
		return -1;
	}

	/* Reset wacom structure. */
	wacom->result = ESUCCESS;
	wacom->expect = 0;
	wacom->cmd_done = 0;
	wacom->eraser_mask = 0x04;
	wacom->extra_z_bits = 1;
	wacom->flags = 0;
	wacom->res_x = wacom->res_y = 0;
	wacom->max_x = wacom->max_y = 0;
	memset(wacom->data, '\0', DATA_SIZE);
	wacom->os_input_dev->id.version = 0;
	wacom->os_input_dev->id.rom_major_ver = 0;
	wacom->os_input_dev->id.rom_minor_ver = 0;

	/* Note that setting the link speed is the job of wacom_reset() below.
	 * We assume that reset negotiation has already happened,
	 * here. */
	err = wacom_send_and_wait(wacom, REQUEST_MODEL_AND_ROM_VERSION,
					REQUEST_MODEL_AND_ROM_VERSION_LEN,
					"get model and version");
	if (err)
		return err;

	if (!(wacom->res_x && wacom->res_y)) {
		err = wacom_send_and_wait(wacom,
					REQUEST_CONFIGURATION_STRING,
					REQUEST_CONFIGURATION_STRING_LEN,
					"get configuration string");
		if (err)
			return err;
	}

	if (!(wacom->max_x && wacom->max_y)) {
		err = wacom_send_and_wait(wacom,
					REQUEST_MAX_COORDINATES,
					REQUEST_MAX_COORDINATES_LEN,
					"get coordinates string");
		if (err)
			return err;
	}

	return wacom_send_setup_string(wacom);
}

/*
	int32_t wacom_reset(struct wacom * wacom)

	Handles raw reset negotiation with the tablet after the serial port is opened.

	Returns 0 on success.
	Returns -1 on failure.
 */
static int32_t wacom_reset(struct wacom * wacom) {
	int32_t ret = -1;
	int32_t err = 0;

	dev_info(wacom, "%s - called.\n", __func__);

	if (wacom == NULL || wacom->serio == NULL) {
		dev_err(wacom, "%s - %s.\n", __func__, "Invalid wacom structure");
		return ret;
	}

	/*
	  Handle reset negotiation with tablet.
	
	  Step down from top speed of fastest device to lowest common denominator.
	  Stop sending input packets.
	*/
	if (os_setline_serial_port(wacom->serio, 38400) == 0) {
		if (os_send_to_serial_port(wacom->serio, REQUEST_RESET_BAUD, REQUEST_RESET_BAUD_LEN) != REQUEST_RESET_BAUD_LEN) {
			dev_err(wacom->serio, "%s - %s [%s].\n", __func__, "Unable to send reset baud command", wacom->serio->serial_device);
		}
		os_sleep(250 * 1000);
		if (os_send_to_serial_port(wacom->serio, REQUEST_RESET_TO_PROTOCOL_IV, REQUEST_RESET_TO_PROTOCOL_IV_LEN) != REQUEST_RESET_TO_PROTOCOL_IV_LEN) {
			dev_err(wacom->serio, "%s - %s [%s].\n", __func__, "Unable to send reset command", wacom->serio->serial_device);
		}
		os_sleep(75 * 1000);
	}

	if (os_setline_serial_port(wacom->serio, 19200) == 0) {
		if (os_send_to_serial_port(wacom->serio, REQUEST_RESET_BAUD, REQUEST_RESET_BAUD_LEN) != REQUEST_RESET_BAUD_LEN) {
			dev_err(wacom->serio, "%s - %s [%s].\n", __func__, "Unable to send reset baud command", wacom->serio->serial_device);
		}
		os_sleep(250 * 1000);
		if (os_send_to_serial_port(wacom->serio, REQUEST_RESET_TO_PROTOCOL_IV, REQUEST_RESET_TO_PROTOCOL_IV_LEN) != REQUEST_RESET_TO_PROTOCOL_IV_LEN) {
			dev_err(wacom->serio, "%s - %s [%s].\n", __func__, "Unable to send reset command", wacom->serio->serial_device);
		}
		os_sleep(75 * 1000);
	}

	if (os_setline_serial_port(wacom->serio, 9600) == 0) {
		if (os_send_to_serial_port(wacom->serio, REQUEST_RESET_BAUD, REQUEST_RESET_BAUD_LEN) != REQUEST_RESET_BAUD_LEN) {
			dev_err(wacom->serio, "%s - %s [%s].\n", __func__, "Unable to send reset baud command", wacom->serio->serial_device);
		}
		os_sleep(250 * 1000);
		if (os_send_to_serial_port(wacom->serio, REQUEST_RESET_TO_PROTOCOL_IV, REQUEST_RESET_TO_PROTOCOL_IV_LEN) != REQUEST_RESET_TO_PROTOCOL_IV_LEN) {
			dev_err(wacom->serio, "%s - %s [%s].\n", __func__, "Unable to send reset command", wacom->serio->serial_device);
		}
		os_sleep(75 * 1000);
		if (os_send_to_serial_port(wacom->serio, COMMAND_STOP_SENDING_PACKETS, COMMAND_STOP_SENDING_PACKETS_LEN) == COMMAND_STOP_SENDING_PACKETS_LEN) {
			ret = 0;
		} else {
			dev_err(wacom->serio, "%s - %s [%s].\n", __func__, "Unable to send stop TX command to device", wacom->serio->serial_device);
		}
	}

	return ret;
}

int32_t wacom_disconnect(struct wacom ** wacom_out) {
	int32_t ret = -1;
	struct wacom * wacom = NULL;

	dev_info(wacom, "%s - called.\n", __func__);

	if (wacom_is_process_faulted() != 0 || wacom_out != NULL && *wacom_out != NULL) {
		wacom = *wacom_out;

		ret = os_acquire_mutex_indefinite((&wacom->mutex_lck));
		if (ret == 0) {

			if (wacom->serio != NULL) {
				/* Try to put the device back into a known good state.
					(so that inputattach --dump will output data from the device.) 

					Note: the digitizer ii doesn't always respond to start cmds, so use reset
					here.
				*/
				os_send_to_serial_port(wacom->serio, REQUEST_RESET_TO_PROTOCOL_IV, REQUEST_RESET_TO_PROTOCOL_IV_LEN);
			}

			/* Clean up device structures and release resources. */
			os_input_free_device(wacom);
			os_close_serial_port(&(wacom->serio));
			os_time_destroy(&(wacom->cmd_start_time));
			os_free_mutex(&(wacom->mutex_lck));
			free(wacom);
			wacom = NULL;
			*wacom_out = NULL;
		} else {
			dev_err(wacom, "%s - Unable to acquire mutex.\n", __func__);
			wacom_exit_process_fault();
		}
	}

	return ret;
}

int32_t wacom_connect(const char * serial_device, struct wacom ** wacom_out)
{
	struct wacom * wacom = NULL;
	int32_t err = 0;
	int32_t ret = -1;

	dev_info(wacom, "%s - called.\n", __func__);

	if (wacom_is_process_faulted() != 0 || serial_device != NULL && wacom_out != NULL) {

		/* Allocate main struct. */
		wacom = calloc(1, sizeof(*wacom));
		if (wacom != NULL &&
			((SIZE_MAX - UINT32_MAX) > sizeof(*wacom))) {
			wacom->struct_size = (uint32_t)sizeof(*wacom);

			/* Allocate mutex object. */
			err = os_allocate_mutex(&(wacom->mutex_lck));
			if (err == 0) {

				/* Acquire mutex. */
				err = os_acquire_mutex_indefinite(&(wacom->mutex_lck));
				if (err == 0) {

					/* Handle serial device setup. */
					wacom->serio = (void*)os_open_serial_port(serial_device);
					if (wacom->serio != NULL) {

						/* Reset tablet. */
						if (wacom_reset(wacom) == 0) {

							/* Allocate OS virtual input device. */
							err = os_input_allocate_device(wacom);
							if (err == 0) {

								/* Configure tablet and setup wacom struct with data from tablet. */
								if (wacom_setup(wacom) == 0) {

									/* Register OS virtual input device. */
									err = os_input_register_device(wacom);
									if (err == 0) {
										ret = 0;
										*wacom_out = wacom;
									} else {
										dev_err(wacom, "%s - failed virtual input device registration with status: %d.\n",
												__func__, err);
									}
								} else {
									dev_err(wacom, "%s - Unable to setup tablet on serial device [%s].\n", __func__, serial_device);
								}
							} else {
								dev_err(wacom, "%s - failed virtual input device allocation with status: %d.\n",
										__func__, err);
							}
						} else {
							dev_err(wacom, "%s - Unable to reset tablet on serial device [%s].\n", __func__, serial_device);
						}
					} else {
						dev_err(wacom, "%s - failed to open serial port with status: %d.\n", __func__, err);
					}

					/* Release mutex. */
					err = os_release_mutex(&(wacom->mutex_lck));
					if (err != 0) {
						dev_err(wacom, "%s - failed to release mutex with status: %d.\n", __func__, err);
						ret = -1;
						wacom_exit_process_fault();
					}
				} else {
					dev_err(wacom, "%s - failed to obtain mutex with status: %d.\n", __func__, err);
				}
			} else {
				dev_err(wacom, "%s - failed to allocate os mutex object with status: %d.\n", __func__, err);
			}
		} else {
			dev_err(wacom, "%s - failed to allocate wacom structure with status: %d.\n", __func__, err);
		}

		if (ret != 0) {
			if (wacom != NULL && wacom->serio != NULL) {
				/* Try to put the device back into a known good state.
					(so that inputattach --dump will output data from the device.) 

					Note: the digitizer ii doesn't always respond to start cmds, so use reset
					here.
				*/
				os_send_to_serial_port(wacom->serio, REQUEST_RESET_TO_PROTOCOL_IV, REQUEST_RESET_TO_PROTOCOL_IV_LEN);
			}
		}
	} else {
		dev_err(wacom, "%s - Invalid arguments.\n", __func__);
	}

	return ret;
}

