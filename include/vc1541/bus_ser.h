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

#ifndef __vc1541_bus_ser_h
#define __vc1541_bus_ser_h

#include "vc1541/iecbus.h"
#include "vc1541/serial.h"

/*
 *  IEC bus through the serial adapter.
 *  The adapter handles lines and timing, here we only see bytes.
 */
class IECBus_Serial : public IECBus
{
private:
	Serial *_ser;
	int     _id;
	int     _timeout;
	int     _first;			/* next command byte is the first after ATN */
	int     _talking;		/* there may be talker data not sent yet */

	byte_t  _buf[256];		/* raw data from the adapter */
	int     _pos;
	int     _len;

	int     _esc;			/* previous raw byte was ESC */
	int     _full;			/* _byte, _atn and _eoi are valid */
	byte_t  _byte;
	int     _atn;
	int     _eoi;

	int  fetch(int ms);
	int  control(byte_t b);
	void event(int nr);
	int  isCommand(void);
	int  send(const byte_t *buf, int len);
	void sendDevice(void);
	void abortTalker(void);

public:
	IECBus_Serial(Serial *ser);

	virtual void setDevice(int id);
	virtual int  atnAsserted(void);
	virtual void idle(void);
	virtual void atnBegin(void);
	virtual int  getCommand(byte_t *b);
	virtual int  atnEnd(void);
	virtual void releaseBus(void);
	virtual int  get(byte_t *ret, int check_atn);
	virtual int  put(byte_t b, int eoi, int check_atn);
	virtual void startTalker(void);
	virtual void endTalker(int sent);
	virtual int  timeout(void);
	virtual void clearTimeout(void);
};

#endif /* __vc1541_bus_ser_h */
