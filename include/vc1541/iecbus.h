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

#ifndef __vc1541_iecbus_h
#define __vc1541_iecbus_h

#include "libvfs/common.h"

class IO;

class IECBus
{
public:
	virtual ~IECBus() {}
	virtual void setDevice(int /* id */) {}			/* serial: FE v3; LPT: nothing */
	virtual int  atnAsserted(void) = 0;
	virtual void idle(void) = 0;
	virtual void atnBegin(void) = 0;			/* answer ATN, wait CLK */
	virtual int  getCommand(byte_t *b) = 0;			/* byte sent under ATN */
	virtual int  atnEnd(void) = 0;				/* wait end of ATN, != 0 on timeout */
	virtual int  atnDone(void) { return 0; }		/* ATN sequence completed, != 0 to quit */
	virtual void releaseBus(void) = 0;			/* release DATA and CLK only */
	virtual int  get(byte_t *b, int check_atn) = 0;		/* returns EOI */
	virtual int  put(byte_t b, int eoi, int check_atn) = 0;
	virtual void startTalker(void) = 0;			/* turnaround; serial: ARM code */
	virtual void endTalker(int sent) = 0;			/* serial: FE 02 if nothing sent */
	virtual int  timeout(void) = 0;
	virtual void clearTimeout(void) = 0;
	virtual IO  *lineIO(void) { return 0; }			/* fastload: LPT only */
};

#endif /* __vc1541_iecbus_h */
