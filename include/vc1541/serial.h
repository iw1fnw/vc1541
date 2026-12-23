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

#ifndef __vc1541_serial_h
#define __vc1541_serial_h

#include "libvfs/common.h"

#define SERIAL_BAUD	38400		/* must match the adapter */

/*
 *  Serial port, 8N1 with RTS/CTS flow control.
 */
class Serial
{
public:
	virtual ~Serial() {}
	virtual int  ok(void) = 0;				/* 0 if not open or lost */
	virtual int  read(byte_t *buf, int size, int ms) = 0;	/* wait up to ms, returns count, -1 on error */
	virtual int  write(const byte_t *buf, int size) = 0;	/* never waits, returns count, -1 on error */
	virtual void flushOutput(void) = 0;			/* drop the data not sent yet */
};

#endif /* __vc1541_serial_h */
