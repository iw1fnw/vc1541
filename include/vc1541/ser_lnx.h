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

#ifndef __vc1541_ser_lnx_h
#define __vc1541_ser_lnx_h

#include "vc1541/serial.h"

class Serial_Linux : public Serial
{
private:
	int _fd;

	int setup(int baud);
	int lost(void);

public:
	Serial_Linux(const char *name, int baud = SERIAL_BAUD);
	virtual ~Serial_Linux();

	virtual int  ok(void);
	virtual int  read(byte_t *buf, int size, int ms);
	virtual int  write(const byte_t *buf, int size);
	virtual void flushOutput(void);
};

#endif /* __vc1541_ser_lnx_h */
