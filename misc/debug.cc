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

#include <string.h>
#ifdef MSDOS
#include <pc.h>
#include <dos.h>
#endif /* MSDOS */

#include "misc/debug.h"

ostream *debug = &cerr;


#ifdef MSDOS
static unsigned int videoseg = 0xb8010;

void DPRINT(const void *s)
{
	unsigned short a = 0x0f00 | (*((char *)s) & 0xff);

	asm (
		"movw %%ax, %%gs:(%%ebx)\n\t"
		: /* no output */
		: "a" ((unsigned short)a), "b" (videoseg)
	);
	videoseg = (videoseg + 2) & 0xb807f;
}

void IDLE(void)
{
	static char s[] = "|/-\\";
	static int count = 0;
	unsigned short a = 0x0f00 | s[count];

        asm (
		"movw %%ax, %%gs:(%%ebx)\n\t"
		: /* no output */
		: "a" ((unsigned short)a), "b" (videoseg)
	);
	if (++count > 3) count = 0;
}

void MODE(void)
{
	union REGS r;

	/*
	 *  get video mode
	 *
	 *  if we get r.h.al == 7 we are displaying on MDA
	 */
	r.w.ax = 0x0f00;
	int86(0x10, &r, &r);

	if ((r.h.al != 7) && (inportb(0x3cc) & 1)) {
		videoseg = 0xb8010;
		// col      = 0x03;
		// colxor   = 0x0f;
		*debug << "+ using color display." << endl;
	} else {
		videoseg = 0xb0010;
		// col      = 0x03;
		// colxor   = 0x7f;
		*debug << "+ using monochrome display." << endl;
	}
}
#endif /* MSDOS */


#ifdef LINUX
void DPRINT(const void * /* s */)
{
}

void IDLE(void)
{
}

void MODE(void)
{
}
#endif /* LINUX */
