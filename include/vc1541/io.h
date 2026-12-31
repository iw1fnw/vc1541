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

#ifndef __io_io_h
#define __io_io_h

#include "libvfs/common.h"

class IO
{
protected:
	word_t _port;
	byte_t _val;
	int    _offset;
	int    _shift;
	int    _xor;

public:
        static const int NR_OF_PORTS = 6;

	int _timeout;

public:
	byte_t ATN;
	byte_t DATA;
	byte_t CLOCK;
	byte_t ATN_BIT;
	byte_t DATA_BIT;
	byte_t CLOCK_BIT;

	IO(word_t port,	int extended_cable = 0,
 		byte_t atn = 0, byte_t data = 3, byte_t clock = 1);


	virtual ~IO() {}
	virtual void setPort(word_t port);

	virtual byte_t get(byte_t bits) = 0;
	virtual void set(byte_t bits, byte_t val) = 0;

	virtual byte_t wait(byte_t bits, byte_t val, int check_atn) = 0;
	virtual byte_t waitEOI(byte_t bits, byte_t val, int check_atn) = 0;
	virtual int microSleep(word_t val, int check_atn = 0) = 0;
};

#endif /* __io_io_h */

