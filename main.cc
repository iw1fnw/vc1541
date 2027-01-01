/*
 *  VC1541 - Commodore 1541 Emulator
 *
 *  Original version:
 *  Copyright (C) 1997 Torsten Paul
 *
 *  Modifications and maintenance:
 *  Copyright (C) 2026 Alberto Busso
 *
 *  This file is part of VC1541, the Commodore Floppy 1541 Emulator.
 *
 *  VC1541 is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License, version 3
 *  or (at your option) any later version.
 *
 *  See the LICENSE file for details.
 *
 *  Modified from the original version in 2026.
 */

#include <stdio.h>
#include <unistd.h>
#include <setjmp.h>
#include <signal.h>
#ifdef MSDOS
#include <dpmi.h>
#endif /* MSDOS */

#include "misc/cmdline.h"

#include "gui/gui.h"
#include "misc/debug.h"
#include "misc/assert.h"
#include "vc1541/version.h"

#include "vc1541/cable.h"
#ifdef MSDOS
#include "vc1541/io_dos.h"
#include "vc1541/ser_dos.h"
#endif /* MSDOS */
#ifdef LINUX
#include "vc1541/io_linux.h"
#include "vc1541/ser_lnx.h"
#endif /* LINUX */
#include "vc1541/bus_lpt.h"
#include "vc1541/bus_ser.h"
#include "vc1541/protocol.h"
#include "libvfs/device.h"
#include "libvfs/fs_fact.h"

#ifdef LINUX
#define stricmp strcasecmp
#endif /* LINUX */

static const char *abort_str = NULL;
static jmp_buf jmp_buf_sigill;
static volatile int have_tsc = 1;

static CmdLineArgs *args = NULL;

static bool constrain_lpt(const char *name, const char *arg)
{
	char *endp;

	int val = strtol(arg, &endp, 0);

	if ((val >= 1) && (val <= 4) && (endp[0] == '\0')) return true;
	*debug << "* Warning: invalid argument (" << arg << ") for option '" << name << "'!" << endl;
	*debug << "           ignoring this option." << endl;
	*debug << "           valid arguments: 1 - 4." << endl;
	return false;
}

#ifdef MSDOS
static bool constrain_com(const char *name, const char *arg)
{
	char *endp;

	int val = strtol(arg, &endp, 0);

	if ((val >= 1) && (val <= 4) && (endp[0] == '\0')) return true;
	*debug << "* Warning: invalid argument (" << arg << ") for option '" << name << "'!" << endl;
	*debug << "           ignoring this option." << endl;
	*debug << "           valid arguments: 1 - 4." << endl;
	return false;
}
#endif /* MSDOS */

static bool constrain_cable(const char *name, const char *arg)
{
	if (stricmp(arg, "X1541") == 0) return true;
	if (stricmp(arg, "XE1541") == 0) return true;
	*debug << "* Warning: invalid argument (" << arg << ") for option '" << name << "'!" << endl;
	*debug << "           ignoring this option." << endl;
	*debug << "           valid arguments: X1541, XE1541" << endl;
	return false;
}

static bool constrain_mhz(const char *name, const char *arg)
{
	char *endp;

	int val = strtol(arg, &endp, 0);

	if ((val >= 33) && (val <= 1000) && (endp[0] == '\0')) return true;
	*debug << "* Warning: invalid argument (" << arg << ") for option '" << name << "'!" << endl;
	*debug << "           ignoring this option." << endl;
	*debug << "           valid arguments: 33 - 1000." << endl;
	return false;
}

static bool constrain_speed(const char *name, const char *arg)
{
	char *endp;

	int val = strtol(arg, &endp, 0);

	if ((val >= 50) && (val <= 1000000) && (endp[0] == '\0')) return true;
	*debug << "* Warning: invalid argument (" << arg << ") for option '" << name << "'!" << endl;
	*debug << "           ignoring this option." << endl;
	*debug << "           valid arguments: 50 - 1000000." << endl;
	return false;
}

static bool constrain_dev(const char *name, const char *arg)
{
	char *endp;

	int val = strtol(arg, &endp, 0);

	if ((val >= 8) && (val <= 11) && (endp[0] == '\0')) return true;
	*debug << "* Warning: invalid argument (" << arg << ") for option '" << name << "'!" << endl;
	*debug << "           ignoring this option." << endl;
	*debug << "           valid arguments: 8 - 11." << endl;
	return false;
}

CmdArguments CmdLineArgs::_arg[] = {
	/*
	 *  name,  has_arg,  is_given,  arg, constrain_func
	 */
	{ "-h",       false,    false, NULL, NULL,
	  "show this help" },
	{ "-help",    false,    false, NULL, NULL,
	  "same as -h" },
	{ "-dev",      true,    false, NULL, constrain_dev,
	  "set device number" },
	{ "-dir",      true,    false, NULL, NULL,
	  "set startup directory" },
	{ "-lpt",      true,    false, NULL, constrain_lpt,
	  "set printer port" },
#ifdef MSDOS
	{ "-com",      true,    false, NULL, constrain_com,
	  "use the serial adapter on this COM port (1 - 4)" },
#endif /* MSDOS */
#ifdef LINUX
	{ "-com",      true,    false, NULL, NULL,
	  "use the serial adapter on this port (e.g. /dev/ttyUSB0)" },
#endif /* LINUX */
	{ "-cable",    true,    false, NULL, constrain_cable,
	  "force cable type (X1541 or XE1541)" },
	{ "-mhz",      true,    false, NULL, constrain_mhz,
	  "set processor speed to x MHz" },
	{ "-speed",    true,    false, NULL, constrain_speed,
	  "set processor speed index" },
	{ "-notsc",   false,    false, NULL, NULL,
	  "disable usage of the pentium timestamp counter (TSC)" },
	{ "-noabout", false,    false, NULL, NULL,
	  "suppress display of about dialog" },
	{ "-guionly", false,    false, NULL, NULL,
	  "run only the user interface (this is for debugging)" },
	{ NULL,       false,    false, NULL, NULL }
};

void signal_handler_SIGSEGV(int /* sig */)
{
	sleep(2);
	abort_str = "Oops, caught signal SEGV!\nBye bye...";
	exit(1);
}

void signal_handler_SIGILL(int /* sig */)
{
	*debug << " *** SIGILL ***";
	have_tsc = 0;
	longjmp(jmp_buf_sigill, 0);
}

#ifdef MSDOS
static int check_tsc(void)
{
	signal(SIGILL, signal_handler_SIGILL);
	setjmp(jmp_buf_sigill);

	if (have_tsc) {
		*debug << "- checking for 'rdtsc' instruction..." << flush;
		asm("rdtsc");
		*debug << " ok.\n";
	} else {
		*debug << " failed!\n";
	}

	signal(SIGILL, SIG_DFL);

	return have_tsc;
}
#endif /* MSDOS */

/*
 *  Open the port of the serial adapter given with '-com'.
 *  Returns NULL if it can't be used.
 */
static Serial *open_serial(void)
{
	Serial *ser;

#ifdef MSDOS
	ser = new Serial_DOS(args->getIntValue("-com"));
#endif /* MSDOS */
#ifdef LINUX
	ser = new Serial_Linux(args->getStringValue("-com"));
#endif /* LINUX */
	if (!ser->ok()) {
		delete ser;
		return NULL;
	}
	return ser;
}

/*
 *  Find the cable on the parallel port and prepare the access to it.
 *  Returns NULL if there is no cable.
 */
#ifdef MSDOS
static IO *open_lpt(GUI *gui)
{
	int port;
	int extended_cable;
	LPT ports;
	Cable cable(gui, &ports);

	port = cable.detect(args->getIntValue("-lpt"), args->getStringValue("-cable"));
	if (port == 0) return NULL;

	extended_cable = (cable.get_type(port) == CABLE_XE1541);

	if (!args->isGiven("-notsc") && check_tsc()) {
		if (args->isGiven("-speed")) {
			*debug << "* Warning: option '-speed' is ignored, use '-mhz' instead." << endl;
		}
		return new IO_DOS_TSC(args->getIntValue("-mhz"), port, extended_cable);
	}

	if (args->isGiven("-mhz")) {
		*debug << "* Warning: option '-mhz' is ignored, use '-speed' instead." << endl;
	}
	return new IO_DOS(args->getIntValue("-speed"), port, extended_cable);
}
#endif /* MSDOS */
#ifdef LINUX
static IO *open_lpt(GUI * /* gui */)
{
	/* IO_Linux is not working yet */
	*debug << "* parallel port not supported on Linux, file transfer disabled!" << endl;
	*debug << "  use '-com' for the serial adapter." << endl;
	return NULL;
}
#endif /* LINUX */

void showWarranty(void)
{
	cout << endl
	     << PROG_LONG_NAME " " PROG_VERSION ", " PROG_COPYRIGHT << endl
	     << endl
	     << PROG_NAME " comes with ABSOLUTELY NO WARRANTY, to the extent" << endl
	     << "permitted by applicable law. This is free software, and you" << endl
	     << "are welcome to redistribute it under certain conditions; see" << endl
	     << "the file 'COPYING' for details." << endl
	     << endl;
}

void showCredits(void)
{
	cout << "Credits:" << endl
	     << endl
	     << "\tWolfgang Moser, Nicolas Welte, Joe Forster/STA" << endl
	     << "\tPeter Schepers, Leopoldo Ghielmetti" << endl;
}

void main_exit(void)
{
	if (abort_str) {
		cerr << abort_str << endl;
	} else {
		showWarranty();
		if (args != NULL) {
			args->showArgs();
			delete args;
		} else {
			showCredits();
		}
		cout << endl;
	}
}

int main(int argc, char **argv)
{
	int devno;
	bool noabout;
	bool guionly;
	const char *dir;
	FSFactory fs_factory;

	signal(SIGSEGV, signal_handler_SIGSEGV);

	GUI *gui = new App();
	args = new CmdLineArgs(&argc, &argv);

	if (args->isGiven("-h") || args->isGiven("-help")) {
		delete gui;
		exit(0);
	}

	noabout = args->isGiven("-noabout");
	if (!noabout) ((App *)gui)->about();

	devno   = args->getIntValue("-dev", 8);
	guionly = args->isGiven("-guionly");
#ifdef MSDOS
	dir = args->getStringValue("-dir", "C:");
#endif /* MSDOS */
#ifdef LINUX
	dir = getenv("HOME");
	if (dir == NULL) dir = "/";
	dir = args->getStringValue("-dir", dir);
#endif /* LINUX */

	IO     *io  = NULL;
	Serial *ser = NULL;
	IECBus *bus = NULL;
	if (!guionly) {
		if (args->isGiven("-com")) {
			ser = open_serial();
			if (ser != NULL) bus = new IECBus_Serial(ser);
		} else {
			io = open_lpt(gui);
			if (io != NULL) bus = new IECBus_LPT(io);
		}
	}

	*debug << "+ device number is " << devno << endl;
	Device *dev = new Device(gui, &fs_factory, devno);
	dev->chdir(dir);

	((App *)gui)->newWindow(dev);
	if (bus != NULL) {
		Protocol prot(bus, gui, dev);
		prot.execute();
	} else {
		((App *)gui)->run();
	}

	delete dev;
	delete bus;
	delete ser;
	delete io;
	delete args;
	delete gui;

	args = NULL;

	return 0;
}
