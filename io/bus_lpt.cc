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

#ifdef MSDOS
#include <pc.h>
#endif /* MSDOS */

#include "misc/debug.h"
#include "vc1541/bus_lpt.h"

#if 1
#ifdef MSDOS
#define USE_CLI
#endif /* MSDOS */
#endif

IECBus_LPT::IECBus_LPT(IO *io)
{
	_io = io;
}

int IECBus_LPT::atnAsserted(void)
{
	return _io->get(_io->ATN);
}

void IECBus_LPT::idle(void)
{
	_io->microSleep(100);
}

void IECBus_LPT::atnBegin(void)
{
#ifdef USE_CLI
	asm ("cli\n\t");
#endif /* USE_CLI */
	_io->set(_io->CLOCK, 0);				/* [$e86d] */
	_io->set(_io->DATA, _io->DATA);				/* [$e870] */
	_io->wait(_io->CLOCK, 0);				/* [$e882] */
	DPRINT("a");
}

int IECBus_LPT::getCommand(byte_t *b)
{
	_io->microSleep(200);
	return get(b, 0);
}

int IECBus_LPT::atnEnd(void)
{
	if (_io->wait(_io->ATN, 0)) return 1;			/* [$e907] */
	DPRINT("A");
	return 0;
}

int IECBus_LPT::atnDone(void)
{
	int esc = 0;

#ifdef MSDOS
	esc = (inportb(0x60) == 1);				/* check ESC key */
#endif /* MSDOS */
#ifdef USE_CLI
	asm("sti\n\t");
#endif /* USE_CLI */
	return esc;
}

void IECBus_LPT::releaseBus(void)
{
	DPRINT("-");
	_io->set(_io->DATA | _io->CLOCK, 0);			/* [$e8ff] */
}

int IECBus_LPT::get(byte_t *ret, int check_atn)
{
	int eoi;
	byte_t b;
	byte_t DATA     = _io->DATA;
	byte_t CLOCK    = _io->CLOCK;
	byte_t DATA_BIT = _io->DATA_BIT;

#ifdef USE_CLI
	//asm ("cli\n\t");
#endif /* USE_CLI */

	eoi = 0;
	if (_io->wait(CLOCK, 0)) return 0;                    	       /* [$e9d5] */

	_io->set(DATA, 0);                                    	       /* [$e9d7] */
	if (_io->wait(DATA, 0)) return 0;   /* [$ff25] (patch called from $e9dc) */

	/*
	 *  check for eoi
	 */
	if (_io->waitEOI(CLOCK, CLOCK)) {  		                       /* [$e9ee] */
		eoi = 1;
		DPRINT("*");
		_io->set(_io->DATA, _io->DATA);                        	       /* [$e9f2] */
		if (check_atn) {
			if (_io->microSleepATN(80)) return 1;                  /* [$e9f8] */
		} else {
			_io->microSleep(80);
		}
		_io->set(_io->DATA, 0);                                        /* [$e9fa] */
		if (_io->wait(CLOCK, CLOCK)) return 0;               /* [$ea05] */
	}

	if (_io->wait(CLOCK, 0)) return 0;                    /* [$ea13] */
	b = (_io->get(DATA) >> DATA_BIT);
	if (_io->wait(CLOCK, CLOCK)) return 0;           /* [$ea22] */

	if (_io->wait(CLOCK, 0)) return 0;                    /* [$ea13] */
	b |= (_io->get(DATA) >> DATA_BIT) << 1;
	if (_io->wait(CLOCK, CLOCK)) return 0;           /* [$ea22] */

	if (_io->wait(CLOCK, 0)) return 0;                    /* [$ea13] */
	b |= (_io->get(DATA) >> DATA_BIT) << 2;
	if (_io->wait(CLOCK, CLOCK)) return 0;           /* [$ea22] */

	if (_io->wait(CLOCK, 0)) return 0;                    /* [$ea13] */
	b |= (_io->get(DATA) >> DATA_BIT) << 3;
	if (_io->wait(CLOCK, CLOCK)) return 0;           /* [$ea22] */

	if (_io->wait(CLOCK, 0)) return 0;                    /* [$ea13] */
	b |= (_io->get(DATA) >> DATA_BIT) << 4;
	if (_io->wait(CLOCK, CLOCK)) return 0;           /* [$ea22] */

	if (_io->wait(CLOCK, 0)) return 0;                    /* [$ea13] */
	b |= (_io->get(DATA) >> DATA_BIT) << 5;
	if (_io->wait(CLOCK, CLOCK)) return 0;           /* [$ea22] */

	if (_io->wait(CLOCK, 0)) return 0;                    /* [$ea13] */
	b |= (_io->get(DATA) >> DATA_BIT) << 6;
	if (_io->wait(CLOCK, CLOCK)) return 0;           /* [$ea22] */

	if (_io->wait(CLOCK, 0)) return 0;                    /* [$ea13] */
	b |= (_io->get(DATA) >> DATA_BIT) << 7;
	if (_io->wait(CLOCK, CLOCK)) return 0;           /* [$ea22] */

	_io->set(DATA, DATA);                                    /* [$ea28] */

	*ret = ~b;  	                   /* all bits we got need to be inverted */

	DPRINT(ret);

	if (eoi) {
		_io->set(CLOCK, CLOCK);                              /* c64: [$ee0d] */
		_io->set(DATA, DATA);                                /* c64: [$ee10] */
	}
	if (check_atn) {
		if (_io->microSleepATN(100)) return 1;               /* c64: [$ee0a] */
	} else {
		_io->microSleep(100);
	}

#ifdef USE_CLI
	//asm("sti\n\t");
#endif

	return eoi;
}

int IECBus_LPT::put(byte_t b, int eoi, int check_atn)
{
	int a;
	byte_t tmp;
	int flag = 0;

	/*
	 *  DELAY c64: [$ee1b]
	 */

#ifdef USE_CLI
	//asm ("cli\n\t");
#endif /* USE_CLI */

	DPRINT(&b);
	_io->_timeout = 0;
	if (check_atn) {
		if (_io->microSleepATN(100)) return 1;
	} else {
		_io->microSleepATN(100);
	}

	tmp = _io->get(_io->DATA);                               /* [$e919] */
	_io->set(_io->CLOCK, 0);                    		 /* [$e91f] */

    	if (tmp) {                     			         /* [$e923] */
		if (_io->wait(_io->DATA, 0)) return 0;	         /* [$e92d] */
		flag = eoi;
		if (eoi) DPRINT("e");
	} else {
		DPRINT("=");
		DPRINT("1");
		flag = 1;			       /* [$e923] force eoi */
	}
	if (flag) {
		DPRINT("=");
		DPRINT("2");
		if (_io->wait(_io->DATA, 0)) return 0;		 /* [$e93f] */
		if (_io->wait(_io->DATA, _io->DATA)) return 0;	 /* [$e949] */
	}

	_io->set(_io->CLOCK, _io->CLOCK);        		 /* [$e94b] */
	if (_io->wait(_io->DATA, 0)) return 0; 		         /* [$e956] */

	for (a = 0;a < 8;a++) {

		/*
 		 *  DELAY c64: [$ee5a]
 		 */
		if (check_atn) {
			if (_io->microSleepATN(70)) return 1;
		} else {
			_io->microSleep(70);
		}

		if (_io->get(_io->DATA)) {
			DPRINT("~");
			return 1;			         /* [$e961] */
		}
		if (b & (1 << a)) {
			_io->set(_io->DATA, 0);     	         /* [$e973] */
		} else {
		        _io->set(_io->DATA, _io->DATA);          /* [$e96e] */
		}
		_io->set(_io->CLOCK, 0);     		         /* [$e976] */
		_io->microSleep(70);     /* [$e97d -> $fef3] delay for 1541 */

		/*
		 *  DELAY c64: [$ee67]
		 */

		_io->set(_io->CLOCK, _io->CLOCK);       /* [$e980 -> $fefb] */
		_io->set(_io->DATA, 0);   	        /* [$e980 -> $fefb] */
	}

	if (check_atn) {
		if (_io->microSleepATN(100)) return 1;
	} else {
		//_io->microSleep(100);
	}

	if (_io->wait(_io->DATA, _io->DATA)) return 0;		 /* [$e98f] */

#ifdef USE_CLI
	//asm("sti\n\t");
#endif

	return flag;
}

void IECBus_LPT::startTalker(void)
{
	_io->set(_io->DATA | _io->CLOCK, 0);			/* [$e8ff] */
	atnEnd();
	_io->microSleep(200); /* FIXME */
	_io->set(_io->DATA, 0);					/* [$e8f1] */
	_io->set(_io->CLOCK, _io->CLOCK);			/* [$e8f4] */
	_io->microSleep(200); /* FIXME */
}

void IECBus_LPT::endTalker(int /* sent */)
{
	_io->set(_io->DATA | _io->CLOCK, 0);
}

int IECBus_LPT::timeout(void)
{
	return _io->_timeout;
}

void IECBus_LPT::clearTimeout(void)
{
	_io->_timeout = 0;
}

IO *IECBus_LPT::lineIO(void)
{
	return _io;
}
