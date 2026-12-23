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

#ifndef __vc1541_ser_dos_h
#define __vc1541_ser_dos_h

#include "vc1541/serial.h"

/*
 *  COM1 - COM4, interrupt driven. Only one port can be open.
 */
class Serial_DOS : public Serial
{
private:
	int _ok;

	int  detect(int base);
	void setup(int baud);

public:
	Serial_DOS(int com, int baud = SERIAL_BAUD);
	virtual ~Serial_DOS();

	virtual int  ok(void);
	virtual int  read(byte_t *buf, int size, int ms);
	virtual int  write(const byte_t *buf, int size);
	virtual void flushOutput(void);
};

#endif /* __vc1541_ser_dos_h */
