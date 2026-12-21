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

#ifndef __misc_profile_h
#define __misc_profile_h

#include <stdio.h>

typedef union
{
	long long ll;
	struct {
		long	lo;
		long	hi;
	} lh;
} profile_value;

inline void tsc_read(profile_value *val)
{
	__asm__ __volatile__ (
		".byte 0x0f, 0x31\n\t"
		/*"rdtsc\n\t"*/           /* .byte 0x0f, 0x31 */
		: "=a" (val->lh.lo),  /* EAX, 0 */
		  "=d" (val->lh.hi)   /* EDX, 1 */
		: /* no inputs */
		: /* no clobbers (outputs are considered clobbers by default) */
          );
}

inline void tsc_diff(FILE *stream, char *fmt, profile_value *val1, profile_value *val2)
{
	long long l;

	l = val2->ll - val1->ll;
	fprintf(stream, fmt, l);
}

#endif /* __misc_profile_h */
