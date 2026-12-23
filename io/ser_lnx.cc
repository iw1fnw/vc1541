/*
 *  VC1541 - Commodore 1541 Emulator
 *
 *  Copyright (C) 2026 Alberto Busso
 *
 *  This file is part of VC1541, the Commodore Floppy 1541 Emulator.
 *
 *  VC1541 is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License, version 3
 *  or (at your option) any later version.
 *
 *  See the LICENSE file for details.
 */

#ifdef LINUX

#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <string.h>
#include <termios.h>
#include <unistd.h>
#include <sys/ioctl.h>

#include "misc/debug.h"
#include "vc1541/ser_lnx.h"

Serial_Linux::Serial_Linux(const char *name, int baud)
{
	_fd = open(name, O_RDWR | O_NOCTTY | O_NONBLOCK);
	if (_fd < 0) {
		*debug << "* Error: can't open " << name << ": " << strerror(errno) << endl;
		return;
	}
	if (setup(baud) < 0) {
		*debug << "* Error: can't configure " << name << endl;
		close(_fd);
		_fd = -1;
		return;
	}
	*debug << "+ serial port " << name << ", " << baud << " baud." << endl;
}

Serial_Linux::~Serial_Linux()
{
	if (_fd >= 0) {
		flushOutput();		/* or close() may wait for CTS */
		close(_fd);
	}
}

int Serial_Linux::setup(int baud)
{
	speed_t speed;
	struct termios t;
	int lines = TIOCM_DTR | TIOCM_RTS;

	switch (baud) {
	case 9600:   speed = B9600;   break;
	case 19200:  speed = B19200;  break;
	case 38400:  speed = B38400;  break;
	case 57600:  speed = B57600;  break;
	case 115200: speed = B115200; break;
	default:     return -1;
	}

	if (tcgetattr(_fd, &t) < 0) return -1;
	cfmakeraw(&t);
	t.c_iflag |= IGNBRK | IGNPAR;
	t.c_cflag &= ~CSTOPB;
	t.c_cflag |= CREAD | CLOCAL | HUPCL | CRTSCTS;
	t.c_cc[VMIN]  = 0;
	t.c_cc[VTIME] = 0;
	cfsetispeed(&t, speed);
	cfsetospeed(&t, speed);
	if (tcsetattr(_fd, TCSANOW, &t) < 0) return -1;

	ioctl(_fd, TIOCEXCL);
	ioctl(_fd, TIOCMBIS, &lines);	/* DTR may power the adapter */
	tcflush(_fd, TCIOFLUSH);
	return 0;
}

/*
 *  the port has disappeared (e.g. USB adapter unplugged)
 */
int Serial_Linux::lost(void)
{
	*debug << "* Error: serial port lost: " << (errno ? strerror(errno) : "hang-up") << endl;
	close(_fd);
	_fd = -1;
	return -1;
}

int Serial_Linux::ok(void)
{
	return _fd >= 0;
}

int Serial_Linux::read(byte_t *buf, int size, int ms)
{
	int n;
	struct pollfd p;

	if (_fd < 0) return -1;

	p.fd      = _fd;
	p.events  = POLLIN;
	p.revents = 0;
	n = poll(&p, 1, ms);
	if (n == 0) return 0;
	if (n < 0) return (errno == EINTR) ? 0 : lost();

	errno = 0;
	n = ::read(_fd, buf, size);
	if (n > 0) return n;
	if ((n < 0) && ((errno == EAGAIN) || (errno == EINTR))) return 0;
	return lost();			/* readable but no data: hang-up */
}

int Serial_Linux::write(const byte_t *buf, int size)
{
	int n;

	if (_fd < 0) return -1;

	n = ::write(_fd, buf, size);
	if (n >= 0) return n;
	if ((errno == EAGAIN) || (errno == EINTR)) return 0;
	return lost();
}

void Serial_Linux::flushOutput(void)
{
	if (_fd >= 0) tcflush(_fd, TCOFLUSH);
}

#endif /* LINUX */
