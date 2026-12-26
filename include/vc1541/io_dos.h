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

#ifndef __io_io_dos_h
#define __io_io_dos_h

#include "vc1541/io.h"

class IO_DOS : public IO
{
private:
	int _mhz;

public:
	IO_DOS(int mhz, word_t port, int extended_cable = 0,
 		byte_t atn = 0, byte_t data = 3, byte_t clock = 1);

	virtual byte_t get(byte_t bits);
	virtual void set(byte_t bits, byte_t val);
	virtual byte_t wait(byte_t bits, byte_t val, int check_atn);
	virtual byte_t waitEOI(byte_t bits, byte_t val, int check_atn);
	virtual int microSleep(word_t val, int check_atn);
};

class IO_DOS_TSC : public IO
{
private:
	int _mhz;

public:
	IO_DOS_TSC(int mhz, word_t port, int extended_cable = 0,
 		byte_t atn = 0, byte_t data = 3, byte_t clock = 1);

	virtual byte_t get(byte_t bits);
	virtual void set(byte_t bits, byte_t val);
	virtual byte_t wait(byte_t bits, byte_t val, int check_atn);
	virtual byte_t waitEOI(byte_t bits, byte_t val, int check_atn);
	virtual int microSleep(word_t val, int check_atn);
};

#endif /* __io_io_dos_h */
