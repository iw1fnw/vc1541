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
#include <dos.h>
#include <go32.h>
#include <dpmi.h>
#include <unistd.h>
#include <signal.h>
#include <iostream>
#include <iomanip>

#include "misc/debug.h"
#include "vc1541/io_dos.h"

#include "misc/profile.h"

#include "vc1541/lptdetct.h"

static volatile unsigned long counter;

static _go32_dpmi_seginfo irq_handler_old;
static _go32_dpmi_seginfo irq_handler_new;

static void
irq_handler_8h(void)
{
        disable();
	counter++;
        outportb(0x20, 0x20);
}

static void
irq_init(void)
{
        disable();
        _go32_dpmi_get_protected_mode_interrupt_vector(8, &irq_handler_old);
        irq_handler_new.pm_offset = (int)irq_handler_8h;
	irq_handler_new.pm_selector = _go32_my_cs();
        _go32_dpmi_chain_protected_mode_interrupt_vector(8, &irq_handler_new);
        enable();
}

static void
irq_done(void)
{
        disable();
        _go32_dpmi_set_protected_mode_interrupt_vector(8, &irq_handler_old);
        enable();
}

static long
calibrate(void)
{
	int a, inc;
	unsigned long counter_val;

	*debug << "- calibrating delay loop." << flush;

        irq_init();

        a = 32768;
        do {
                a *= 2;
	        counter = 0;
	        while (counter == 0);
	        asm (
			"movl  %%eax, %%ecx		\n\t"
	                "0:decl	%%ecx			\n\t"
	                "jnz	0b			\n\t"
	                :
	                : "a" (a)
			: "ecx", "cc"
	        );
                *debug << "." << flush;
	} while (counter < 2);

        *debug << "o" << flush;

        a /= 2;
        inc = a / 2;
        do {
	        counter = 0;
	        while (counter == 0);
	        asm (
			"movl  %%eax, %%ecx		\n\t"
	                "0:decl	%%ecx			\n\t"
	                "jnz	0b			\n\t"
	                :
	                : "a" (a + inc)
			: "ecx", "cc"
	        );
                *debug << "." << flush;
                if (counter >= 2) {
                	inc /= 2;
                } else {
                	a += inc;
                }
	} while ((a / inc) < 100);

        irq_done();

	counter_val = (unsigned long)((a * 20) / 1000);

        *debug << " done.\n";

	return counter_val;
}

IO_DOS::IO_DOS(int mhz, word_t port, int extended_cable, byte_t atn, byte_t data, byte_t clock) :
	IO(port, extended_cable, atn, data, clock)
{
        _mhz = 0;
	_val = 0xc4;

	if (mhz != 0) {
		_mhz = mhz;
		*debug << "+ processor speed index set to " << _mhz << endl;
		return;
	}

        _mhz = calibrate();
        *debug << "+ processor has speed index " << _mhz << endl;
}

void
IO_DOS::set(byte_t bits, byte_t val)
{
	outportb(_port, _val = ((~bits & _val) | val));
}

byte_t
IO_DOS::get(byte_t bits)
{
	return ((inportb(_port + _offset) >> _shift) ^ _xor) & bits;
}

byte_t
IO_DOS::wait(byte_t bits, byte_t val, int check_atn)
{
	byte_t b;
	unsigned long count = 64 * _mhz;

	for (;;) {
		b = get(bits | ATN);
		if (check_atn && (b & ATN)) {
			set(DATA | CLOCK, DATA);
			_timeout = 1;
			return 1;
		}
		if ((b & bits) == val) return 0;
		if (--count == 0) break;
	}
	_timeout = 1;
	return 1;
}

byte_t
IO_DOS::waitEOI(byte_t bits, byte_t val, int check_atn)
{
	byte_t b;
	unsigned long count = _mhz / 16;

	for (;;) {
		b = get(bits | ATN);
		if (check_atn && (b & ATN)) {
			set(DATA | CLOCK, DATA);
			_timeout = 1;
			return 0;
		}
		if ((b & bits) == val) return 0;
		if (--count == 0) break;
	}
	return 1;
}

int
IO_DOS::microSleep(word_t val, int check_atn)
{
	unsigned long x =  (_mhz * val) / 1000;
	asm (
		"movl  %%eax, %%ecx	\n\t"
		"0:decl  %%ecx	\n\t"
		"jnz     0b	\n\t"
                : /* no output */
	        : "a" (x)
		: "ecx", "cc"
        );

	if (check_atn && get(ATN)) {
		set(DATA | CLOCK, DATA);
		_timeout = 1;
		return 1;
	}
	return 0;
}

#endif /* MSDOS */
