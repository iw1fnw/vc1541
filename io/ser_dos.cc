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

#ifdef MSDOS

#include <pc.h>
#include <dos.h>
#include <go32.h>
#include <dpmi.h>
#include <stdlib.h>
#include <time.h>
#include <sys/farptr.h>

#include "misc/debug.h"
#include "vc1541/ser_dos.h"

/*
 *  UART registers
 */
#define UART_DATA	0		/* DLAB = 1: divisor low */
#define UART_IER	1		/* DLAB = 1: divisor high */
#define UART_IIR	2		/* read */
#define UART_FCR	2		/* write */
#define UART_LCR	3
#define UART_MCR	4
#define UART_LSR	5
#define UART_MSR	6

#define IER_RX		0x01
#define IER_TX		0x02
#define IER_LINE	0x04
#define IER_MODEM	0x08
#define IER_BASE	(IER_RX | IER_LINE | IER_MODEM)

#define FCR_ON		0x81		/* FIFO on, rx interrupt at 8 bytes */
#define FCR_CLR_RX	0x02
#define FCR_CLR_TX	0x04

#define LCR_8N1		0x03
#define LCR_DLAB	0x80

#define MCR_DTR		0x01
#define MCR_RTS		0x02
#define MCR_OUT2	0x08		/* enables the interrupt on a PC */
#define MCR_LOOP	0x10
#define MCR_BASE	(MCR_DTR | MCR_OUT2)

#define LSR_DATA	0x01
#define LSR_OVERRUN	0x02
#define LSR_THRE	0x20
#define MSR_CTS		0x10

/*
 *  Buffers: the sizes must be a power of two. RTS is released when
 *  the input has RX_HIGH bytes and asserted again below RX_LOW.
 */
#define RX_SIZE		1024
#define RX_HIGH		768
#define RX_LOW		256
#define TX_SIZE		1024
#define TX_BURST	8		/* sent anyway if CTS is released */

#define LOCK_SIZE	4096		/* more than any function below */

/*
 *  Everything used by the interrupt handler
 */
static struct {
	int base;
	int irq;
	int burst;
	int rts;
	int lost;
	int rx_head, rx_tail;
	int tx_head, tx_tail;
	byte_t rx[RX_SIZE];
	byte_t tx[TX_SIZE];
} s;

static int old_mask;
static _go32_dpmi_seginfo irq_handler_old;
static _go32_dpmi_seginfo irq_handler_new;

/*
 *  Move the data between UART and buffers. Called with interrupts
 *  disabled, by the interrupt handler and by read() and write().
 */
static void service(void)
{
	int a, lsr, next;
	int limit = 64;

	do {
		while ((lsr = inportb(s.base + UART_LSR)) & LSR_DATA) {
			if (lsr & LSR_OVERRUN) s.lost = 1;
			s.rx[s.rx_head] = inportb(s.base + UART_DATA);
			next = (s.rx_head + 1) & (RX_SIZE - 1);
			if (next == s.rx_tail) {
				s.lost = 1;
			} else {
				s.rx_head = next;
			}
		}
		if (s.rts && (((s.rx_head - s.rx_tail) & (RX_SIZE - 1)) >= RX_HIGH)) {
			s.rts = 0;
			outportb(s.base + UART_MCR, MCR_BASE);
		}

		a = inportb(s.base + UART_MSR) & MSR_CTS;
		if (a && (s.tx_head != s.tx_tail)) {
			if (lsr & LSR_THRE) {
				for (a = 0;a < s.burst;a++) {
					if (s.tx_head == s.tx_tail) break;
					outportb(s.base + UART_DATA, s.tx[s.tx_tail]);
					s.tx_tail = (s.tx_tail + 1) & (TX_SIZE - 1);
				}
			}
			outportb(s.base + UART_IER, IER_BASE | IER_TX);
		} else {
			/*
			 *  nothing to send, or wait for CTS (modem interrupt)
			 */
			outportb(s.base + UART_IER, IER_BASE);
		}
	} while (!(inportb(s.base + UART_IIR) & 1) && --limit);
}

static void irq_handler(void)
{
	service();
	outportb(0x20, 0x20);
}

/*
 *  Also called by exit(): a handler left there would hang the PC.
 */
static void port_close(void)
{
	if (s.base == 0) return;

	disable();
	outportb(s.base + UART_IER, 0);
	outportb(s.base + UART_MCR, 0);
	outportb(s.base + UART_FCR, 0);
	outportb(0x21, (inportb(0x21) & ~(1 << s.irq)) | old_mask);
	_go32_dpmi_set_protected_mode_interrupt_vector(8 + s.irq, &irq_handler_old);
	s.base = 0;
	enable();
	_go32_dpmi_free_iret_wrapper(&irq_handler_new);
}

Serial_DOS::Serial_DOS(int com, int baud)
{
	static const int def_base[] = { 0x3f8, 0x2f8, 0x3e8, 0x2e8 };
	static int first = 1;
	int base;

	_ok = 0;
	if ((com < 1) || (com > 4) || (baud <= 0) || (115200 % baud) || (s.base != 0)) {
		*debug << "* Error: can't use COM" << com << " at " << baud << " baud." << endl;
		return;
	}

	base = _farpeekw(_dos_ds, 0x400 + 2 * (com - 1));	/* BIOS table */
	if (base == 0) base = def_base[com - 1];
	if (!detect(base)) {
		*debug << "* Error: COM" << com << " not found." << endl;
		return;
	}

	s.irq  = (base & 0x100) ? 4 : 3;
	s.rts  = 1;
	s.lost = 0;
	s.rx_head = s.rx_tail = 0;
	s.tx_head = s.tx_tail = 0;

	/*
	 *  no page fault is allowed in the interrupt handler
	 */
	_go32_dpmi_lock_data(&s, sizeof(s));
	_go32_dpmi_lock_code((void *)service, LOCK_SIZE);
	_go32_dpmi_lock_code((void *)irq_handler, LOCK_SIZE);

	irq_handler_new.pm_offset   = (int)irq_handler;
	irq_handler_new.pm_selector = _go32_my_cs();
	if (_go32_dpmi_allocate_iret_wrapper(&irq_handler_new) != 0) {
		*debug << "* Error: can't install the serial interrupt." << endl;
		return;
	}
	if (first) atexit(port_close);
	first = 0;

	disable();
	s.base = base;
	_go32_dpmi_get_protected_mode_interrupt_vector(8 + s.irq, &irq_handler_old);
	_go32_dpmi_set_protected_mode_interrupt_vector(8 + s.irq, &irq_handler_new);
	setup(baud);
	old_mask = inportb(0x21) & (1 << s.irq);
	outportb(0x21, inportb(0x21) & ~(1 << s.irq));
	enable();

	_ok = 1;
	*debug << "+ serial port COM" << com << ", " << baud << " baud"
	       << ((s.burst == 1) ? " (no FIFO)." : ".") << endl;
}

Serial_DOS::~Serial_DOS()
{
	if (_ok) port_close();
}

/*
 *  loopback test: RTS and OUT2 must come back as CTS and DCD
 */
int Serial_DOS::detect(int base)
{
	int mcr, msr;

	mcr = inportb(base + UART_MCR);
	outportb(base + UART_MCR, MCR_LOOP | MCR_OUT2 | MCR_RTS);
	msr = inportb(base + UART_MSR) & 0xf0;
	outportb(base + UART_MCR, mcr);
	return msr == 0x90;
}

void Serial_DOS::setup(int baud)
{
	int divisor = 115200 / baud;

	outportb(s.base + UART_IER, 0);
	outportb(s.base + UART_LCR, LCR_DLAB);
	outportb(s.base + UART_DATA, divisor & 0xff);
	outportb(s.base + UART_IER, divisor >> 8);
	outportb(s.base + UART_LCR, LCR_8N1);
	outportb(s.base + UART_FCR, FCR_ON | FCR_CLR_RX | FCR_CLR_TX);
	s.burst = ((inportb(s.base + UART_IIR) & 0xc0) == 0xc0) ? TX_BURST : 1;
	inportb(s.base + UART_LSR);
	inportb(s.base + UART_DATA);
	inportb(s.base + UART_MSR);
	outportb(s.base + UART_MCR, MCR_BASE | MCR_RTS);	/* DTR may power the adapter */
	outportb(s.base + UART_IER, IER_BASE);
}

int Serial_DOS::ok(void)
{
	return _ok;
}

int Serial_DOS::read(byte_t *buf, int size, int ms)
{
	int n = 0;
	int lost;
	uclock_t start = 0;

	if (!_ok) return -1;

	while (1) {
		disable();
		service();		/* normally there is nothing to do */
		while ((n < size) && (s.rx_head != s.rx_tail)) {
			buf[n++] = s.rx[s.rx_tail];
			s.rx_tail = (s.rx_tail + 1) & (RX_SIZE - 1);
		}
		if (!s.rts && (((s.rx_head - s.rx_tail) & (RX_SIZE - 1)) < RX_LOW)) {
			s.rts = 1;
			outportb(s.base + UART_MCR, MCR_BASE | MCR_RTS);
		}
		lost = s.lost;
		s.lost = 0;
		enable();

		if (lost) *debug << "* Error: serial data lost." << endl;
		if ((n > 0) || (ms <= 0)) return n;

		if (start == 0) {
			start = uclock();
		} else if (uclock() - start >= (uclock_t)ms * UCLOCKS_PER_SEC / 1000) {
			return 0;
		}
		__dpmi_yield();
	}
}

int Serial_DOS::write(const byte_t *buf, int size)
{
	int n = 0;
	int next;

	if (!_ok) return -1;

	disable();
	while (n < size) {
		next = (s.tx_head + 1) & (TX_SIZE - 1);
		if (next == s.tx_tail) break;
		s.tx[s.tx_head] = buf[n++];
		s.tx_head = next;
	}
	service();
	enable();
	return n;
}

void Serial_DOS::flushOutput(void)
{
	if (!_ok) return;

	disable();
	s.tx_tail = s.tx_head;
	if (s.burst > 1) outportb(s.base + UART_FCR, FCR_ON | FCR_CLR_TX);
	service();
	enable();
}

#endif /* MSDOS */
