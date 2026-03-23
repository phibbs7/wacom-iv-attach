# wacom-iv-attach

 A user mode driver for digitizer tablets that implement the Wacom IV communications protocol.
 Structured to allow reuse in many OS environments.

# Supported devices

 - Wacom ArtPad II
 - Wacom Cintiq
 - Wacom Cintiq II
 - Wacom Digitizer II
 - Wacom Graphire
 - Wacom Penpartner

# Supported OSes

 - Debian / Ubuntu / Linux in general.
 - Other POSIX systems _may_ work, if they support evdev.

# Known Issues

 - Tilt data is not reported for supported devices.
    (Note: Tilt data is only supported on device models that support Wacom IVe and have ROM version 1.4 or later.)

 - Menu strip button status is not reported for supported devices.

# Dependencies

 - Under Debian:
    - Required: build-essential cmake libevdev-dev
    - Optional: libsystemd-dev (Needed for systemd notify support, can be disabled by setting `-DSYSTEMD_SUPPORT=FALSE` when calling CMake.)

# Building the binary package

 0) Install the needed dependencies.

 1) Clone this repo.

 2) Choose your build system below....

 Using CMake:

 0) Make a build directory in the root directory of this repo, and enter it.

 1) Run `cmake ../; make`

 2) Run `sudo make install`

 3) Create a new system user and system group for the driver: `sudo groupadd --system uinput; sudo useradd --system --ingroup uinput --no-create-home --home /nonexistent --disabled-password wacom-iv-attach; sudo usermod -c "wacom-iv-attach system user" -g uinput wacom-iv-attach; sudo usermod -a -G dialout wacom-iv-attach`

     If you get an error about the dialout group not existing, find out what group owns the serial port / character device, E.x. `ls -l /dev/ttyS0` and change the dialout in the previous command to that group.

 4) Reboot your system so the uinput rules and new user take effect.

 Under Debian:

 0) Copy or move the debian folder from the `redist/linux` subdirectory of this repo into the root of this repo.

 1) Figure out the version number to use.
    In `redist/linux/debian/changelog`, check the top of the file for the line that starts like `wacom-iv-attach (<VERSION_NUMBER>-<DEBIAN_REV>)`.
    The part you need is `<VERSION_NUMBER>`.
    E.x. `wacom-iv-attach (1.0.0-1)` The version number is `1.0.0`.

    (It should be the same as the version number in `src/include/wacom_iv_attach_version.h`, but `debuild` will only care about the version in the `redist/linux/debian/changelog`.)

 2) Create the source package using the version number you found (In the parent directory of the wacom-iv-attach repo.): `tar --exclude redist/linux/debian --exclude .git -cvJf ./wacom-iv-attach_<VERSION_NUMBER>.orig.tar.xz <wacom-iv-attach directory>`

 3) Run (In the wacom-iv-attach repo directory): `debuild -us -uc`

 4) Install the built packages.

# Running the driver

 Under Debian:
 0) Figure out what serial port / character device your tablet is on. E.x. `/dev/ttyS0`

 1) Turn on the tablet.
    
 2) Enable the systemd unit with that port name. E.x. `systemctl enable --now wacom-iv-attach@ttyS0.service`

 3) Use the tablet with any application that supports evdev input devices. (GIMP, Krita, etc.)

# Porting the driver

 To port the driver, you'll need to implement the backend functions in `wacom_iv_attach_internal.h` under the `OS Specific functions`
 comment block. (The os_*() functions.) The function declarations in that file document their expected behavior by the driver.

 We'd recommend that those looking to port the driver look at the existing linux backend in `src/os_backends/linux/`.

 Contributions / pull requests are welcome.

# Acknowledgments

 This driver is a user mode driver for wacom tablets that implement
 the wacom iv serial protocol. it is based off of the
 drivers/input/tablet/wacom_serial4.c kernel module for the Linux kernel.
 (Specifically linux-6.12.73.)

 For proper credit and attribution,
 the copyright information for that module is replicated below in it's
 entirety.

 Thanks to those who have worked tirelessly over the years
 to keep these old tablets running!

 ```Wacom protocol 4 serial tablet driver

 Copyright 2014      Hans de Goede <hdegoede@redhat.com>
 Copyright 2011-2012 Julian Squires <julian@cipht.net>

 Many thanks to Bill Seremetis, without whom PenPartner support
 would not have been possible. Thanks to Patrick Mahoney.

 This driver was developed with reference to much code written by others,
 particularly:
  - elo, gunze drivers by Vojtech Pavlik <vojtech@ucw.cz>;
  - wacom_w8001 driver by Jaya Kumar <jayakumar.lkml@gmail.com>;
  - the USB wacom input driver, credited to many people
    (see drivers/input/tablet/wacom.h);
  - new and old versions of linuxwacom / xf86-input-wacom credited to
    Frederic Lepied, France. <Lepied@XFree86.org> and
    Ping Cheng, Wacom. <pingc@wacom.com>;
  - and xf86wacom.c (a presumably ancient version of the linuxwacom code),
    by Frederic Lepied and Raph Levien <raph@gtk.org>.```



