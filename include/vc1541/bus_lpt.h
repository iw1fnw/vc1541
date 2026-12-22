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

#ifndef __vc1541_bus_lpt_h
#define __vc1541_bus_lpt_h

#include "vc1541/io.h"
#include "vc1541/iecbus.h"

class IECBus_LPT : public IECBus
{
private:
	IO *_io;

public:
	IECBus_LPT(IO *io);

	virtual int  atnAsserted(void);
	virtual void idle(void);
	virtual void atnBegin(void);
	virtual int  getCommand(byte_t *b);
	virtual int  atnEnd(void);
	virtual int  atnDone(void);
	virtual void releaseBus(void);
	virtual int  get(byte_t *ret, int check_atn);
	virtual int  put(byte_t b, int eoi, int check_atn);
	virtual void startTalker(void);
	virtual void endTalker(int sent);
	virtual int  timeout(void);
	virtual void clearTimeout(void);
	virtual IO  *lineIO(void);
};

#endif /* __vc1541_bus_lpt_h */
