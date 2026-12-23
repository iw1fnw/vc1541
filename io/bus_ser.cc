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

#include <unistd.h>

#include "misc/debug.h"
#include "vc1541/bus_ser.h"

/*
 *  Control bytes: they follow ESC, code in the low nibble and
 *  value in the high nibble. ESC is never a control byte: ESC after
 *  ESC means that the first sequence was cut, and starts a new one.
 */
#define ESC		0xfe

#define CTL_LITERAL	0x00		/* both: data byte equal to ESC */
#define CTL_EOI		0x01		/* both: next byte has EOI */
#define CTL_ATN		0x02		/* from adapter: next byte sent under ATN */
#define CTL_EVENT	0x05		/* from adapter: value = event */
#define CTL_NODATA	0x02		/* to adapter: nothing to send */
#define CTL_DEVICE	0x03		/* to adapter: value = device number - 4 */
#define CTL_ARM		0x04		/* to adapter: start of talker data */

#define EVT_BANNER	0
#define EVT_RESET	1
#define EVT_TXTMO	2
#define EVT_DEVSET	3
#define EVT_FIFOOVF	5
#define EVT_UARTERR	6

/*
 *  Time limits in ms
 */
#define WAIT_IDLE	10
#define WAIT_COMMAND	500		/* secondary address after LISTEN/TALK */
#define WAIT_DATA	2000		/* next byte from the C64 */
#define WAIT_ROOM	10		/* output full: time between two tries */
#define WAIT_SEND	5000		/* output full: give up */

IECBus_Serial::IECBus_Serial(Serial *ser)
{
	_ser     = ser;
	_id      = 8;
	_timeout = 0;
	_first   = 0;
	_talking = 0;
	_pos     = 0;
	_len     = 0;
	_esc     = 0;
	_full    = 0;
	_byte    = 0;
	_atn     = 0;
	_eoi     = 0;
}

/* ------------------------------------------------------------------ */
/*  from the adapter                                                  */
/* ------------------------------------------------------------------ */

/*
 *  Get the next bus byte in _byte, _atn and _eoi, waiting up to ms.
 *  It stays there until _full is cleared. Returns 0 if there is none.
 */
int IECBus_Serial::fetch(int ms)
{
	byte_t b;

	while (!_full) {
		if (_pos >= _len) {
			_pos = 0;
			_len = _ser->read(_buf, sizeof(_buf), ms);
			if (_len < 0) _timeout = 1;
			if (_len <= 0) return 0;
		}
		b = _buf[_pos++];
		if (b == ESC) {
			_esc = 1;
		} else if (_esc) {
			_esc = 0;
			if (!control(b)) return 0;
		} else {
			_byte = b;
			_full = 1;
		}
	}
	return 1;
}

/*
 *  Returns 0 if the current operation has to stop.
 */
int IECBus_Serial::control(byte_t b)
{
	switch (b & 0x0f) {
	case CTL_LITERAL:
		_byte = ESC;
		_full = 1;
		break;
	case CTL_EOI:
		_eoi = 1;
		break;
	case CTL_ATN:
		_atn = 1;
		break;
	case CTL_EVENT:
		event(b >> 4);
		return !_timeout;
	}
	return 1;
}

void IECBus_Serial::event(int nr)
{
	switch (nr) {
	case EVT_BANNER:
		*debug << "+ IEC adapter ready." << endl;
		_atn = 0;
		_eoi = 0;
		_timeout = 1;
		abortTalker();
		sendDevice();			/* it restarts with its default */
		break;
	case EVT_RESET:
		*debug << "+ IEC bus reset." << endl;
		_timeout = 1;
		abortTalker();
		break;
	case EVT_TXTMO:
		*debug << "* IEC adapter: byte not acknowledged." << endl;
		_timeout = 1;
		abortTalker();
		break;
	case EVT_DEVSET:
		*debug << "+ IEC adapter: device number set." << endl;
		break;
	case EVT_FIFOOVF:
		*debug << "* IEC adapter: FIFO overflow, data lost." << endl;
		break;
	case EVT_UARTERR:
		*debug << "* IEC adapter: UART overrun, data lost." << endl;
		break;
	}
}

/*
 *  LISTEN, UNLISTEN, TALK and UNTALK are 0x20 - 0x5f, the
 *  secondary addresses are above.
 */
int IECBus_Serial::isCommand(void)
{
	return _atn && (_byte >= 0x20) && (_byte < 0x60);
}

/*
 *  A secondary address found here belongs to another device.
 */
int IECBus_Serial::atnAsserted(void)
{
	while (fetch(0)) {
		if (!_atn) return 0;
		if (isCommand()) return 1;
		_full = _atn = _eoi = 0;
	}
	return 0;
}

/*
 *  Data still here was not read by Protocol: nobody needs it.
 */
void IECBus_Serial::idle(void)
{
	if (!_ser->ok()) {
		usleep(WAIT_IDLE * 1000);
		return;
	}
	while (fetch(WAIT_IDLE)) {
		if (_atn) return;
		_full = _atn = _eoi = 0;
	}
}

void IECBus_Serial::atnBegin(void)
{
	abortTalker();
	_first = 1;
	DPRINT("a");
}

/*
 *  The first byte is a command, the second a secondary address.
 *  Anything else is left there for the next atnAsserted().
 */
int IECBus_Serial::getCommand(byte_t *b)
{
	*b = 0;
	if (!fetch(WAIT_COMMAND) || !_atn || (isCommand() != _first)) {
		_timeout = 1;
		return 0;
	}
	_first = 0;
	*b = _byte;
	_full = _atn = _eoi = 0;
	DPRINT(b);
	return 0;
}

/*
 *  Nothing to wait for: the command bytes tell where ATN ends.
 */
int IECBus_Serial::atnEnd(void)
{
	DPRINT("A");
	return 0;
}

/*
 *  Done by the adapter. Data for the C64 may still be on its way,
 *  don't drop it here.
 */
void IECBus_Serial::releaseBus(void)
{
	DPRINT("-");
}

int IECBus_Serial::get(byte_t *ret, int /* check_atn */)
{
	int eoi;

	*ret = 0;
	if (_timeout) return 0;
	if (!fetch(WAIT_DATA) || _atn) {
		_timeout = 1;
		return 0;
	}
	*ret = _byte;
	eoi  = _eoi;
	_full = _atn = _eoi = 0;
	if (eoi) DPRINT("*");
	DPRINT(ret);
	return eoi;
}

/* ------------------------------------------------------------------ */
/*  to the adapter                                                    */
/* ------------------------------------------------------------------ */

/*
 *  Returns 1 if not sent, because of ATN or timeout.
 */
int IECBus_Serial::send(const byte_t *buf, int len)
{
	int n;
	int wait = 0;

	while (!_timeout) {
		if (fetch(wait ? WAIT_ROOM : 0)) {
			if (_atn) break;
			_full = _atn = _eoi = 0;
			continue;
		}
		if (_timeout) break;

		n = _ser->write(buf, len);
		if (n < 0) break;
		buf += n;
		len -= n;
		if (len == 0) return 0;

		if (n > 0) wait = 0;
		wait += WAIT_ROOM;
		if (wait > WAIT_SEND) break;
	}
	_timeout = 1;
	abortTalker();
	return 1;
}

void IECBus_Serial::sendDevice(void)
{
	byte_t buf[2];

	buf[0] = ESC;
	buf[1] = ((_id - 4) << 4) | CTL_DEVICE;
	_ser->write(buf, 2);
}

void IECBus_Serial::setDevice(int id)
{
	_id = id;
	sendDevice();
}

/*
 *  The adapter ignores the data until the next ARM.
 */
void IECBus_Serial::abortTalker(void)
{
	if (_talking) _ser->flushOutput();
	_talking = 0;
}

void IECBus_Serial::startTalker(void)
{
	static const byte_t arm[] = { ESC, CTL_ARM };

	atnEnd();
	_talking = 1;
	send(arm, sizeof(arm));
}

int IECBus_Serial::put(byte_t b, int eoi, int /* check_atn */)
{
	byte_t buf[4];
	int len = 0;

	if (eoi) {
		DPRINT("e");
		buf[len++] = ESC;
		buf[len++] = CTL_EOI;
	}
	buf[len++] = b;
	if (b == ESC) buf[len++] = CTL_LITERAL;

	DPRINT(&b);
	if (send(buf, len)) return 1;
	return eoi;
}

void IECBus_Serial::endTalker(int sent)
{
	static const byte_t nodata[] = { ESC, CTL_NODATA };

	if (!sent) send(nodata, sizeof(nodata));
}

int IECBus_Serial::timeout(void)
{
	return _timeout;
}

void IECBus_Serial::clearTimeout(void)
{
	_timeout = 0;
}
