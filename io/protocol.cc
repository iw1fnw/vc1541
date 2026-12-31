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

#include <ctype.h>
#include <iostream>
#include <iomanip>

#include "vc1541/io.h"
#include "vc1541/protocol.h"

#include "misc/util.h"
#include "misc/debug.h"

#include "libvfs/dir.h"

Protocol::Protocol(IECBus *bus, GUI *gui, Device *dev)
{
	_bus = bus;
	_gui = gui;
	_dev = dev;
	_sent = 0;
	_bus->setDevice(_dev->id());
	_update = NULL;
        _deferred_delete = NULL;

	MODE();		// Set video mode for debug messages
}

int Protocol::getIEC(byte_t *ret)
{
	return _bus->get(ret);
}

void Protocol::putIEC(byte_t b, int eoi)
{
	_sent = 1;
	_bus->put(b, eoi);
}

void Protocol::sendDirLine(word_t *addr, DirectoryEntry *de)
{
	word_t blocks;
	byte_t a, b, len;
	char name[19];	// 16 + 2 quotes + '\0'
        const char *type;

	type   = de->type();
	blocks = de->blocks();
	snprintf(name, sizeof(name), "\"%.16s\"", de->name());

	b = 1;
	if (blocks < 100) b++;
	if (blocks <  10) b++;
	len = strlen(name);
	*addr += 26 + b;

	putIEC(*addr);
	putIEC(*addr >> 8);
	putIEC(blocks);
	putIEC(blocks >> 8);
	if (_bus->timeout()) return;
	for (a = 0;a < b;a++)        putIEC(' ');
	if (_bus->timeout()) return;
	for (a = 0;a < len;a++)	     putIEC(name[a]);
	if (_bus->timeout()) return;
	for (a = 0;a < 18 - len;a++) putIEC(' ');
	if (_bus->timeout()) return;
	for (a = 0;a < 5;a++)	     putIEC(type[a]);
	putIEC(0x00);
}

void Protocol::sendDir(Directory *dir, const char *pattern)
{
	byte_t c;
	word_t a, len, addr;

        *debug << "sending directory..." << endl;

	addr = 0x0801;
	putIEC(addr);				// load address low
	putIEC(addr >> 8);			// load address hi
	if (_bus->timeout()) return;

	len = strlen(dir->title());
	addr += len + 5;
	putIEC(addr);				// link pointer low
	putIEC(addr >> 8);			// link pointer high
	putIEC(0x00);				// line number low
	putIEC(0x00);				// line number high
	if (_bus->timeout()) return;

	putIEC('\x12');				// reverse
	putIEC('"');				// "
	for (a = 0;a < len;a++) {
		c = toupper(dir->title()[a]);
		if (c == '\\') c = '/';
		putIEC(c);			// directory name
		if (_bus->timeout()) return;
	}
	putIEC('"');				// "
	putIEC(0x00);				// end of line
	if (_bus->timeout()) return;

	for (Directory::iterator it = dir->begin();it != dir->end();it++) {
		if (pattern != NULL) {
			/*
			 *  if pattern is given we emulate the original
			 *  floppy behaviour and send only matching
			 *  directory entries
			 */
			if (!util_glob(pattern, (*it)->name())) {
				continue;
			}
		}
		sendDirLine(&addr, *it);
		if (_bus->timeout()) return;
	}

	putIEC(addr);				// link pointer low
	putIEC(addr >> 8);			// link pointer high
        /*
         *  we can't have more than 65535 blocks free
         */
        if (dir->free() > 0xffff) {
        	putIEC(0xff);			// blocks free low
                putIEC(0xff);			// blocks free high
        } else {
	        putIEC(dir->free() & 0xff);
	        putIEC((dir->free() >> 8) & 0xff);
        }
        for (a = 0;a < 12;a++) {
        	putIEC("BLOCKS FREE."[a]);
        }
	putIEC(0x00);				// end of line

	putIEC(0x00);
	putIEC(0x00, 1);			// basic end, send with eoi
}

void Protocol::sendFile(File *file)
{
	int c2;
	byte_t c1;
        word_t b, c;

	if (file == NULL) return;

        *debug << "sending file (" << file->path() << ")..." << endl;

	c2 = file->getc();
	if (c2 == EOF) return;

        b = c = 0;
	while (1) {
		c1 = (byte_t)c2;
		c2 = file->getc();
		if (c2 == EOF) {
			if ((c % 8) != 0) *debug << endl;
			DPRINT("-");
			DPRINT("E");
			DPRINT("O");
			DPRINT("F");
			DPRINT("-");
			putIEC(c1, 1);
			break;
		} else {
			putIEC(c1);
			if (_bus->timeout()) return;
		}
		if ((b++ % 254) == 0) {
			c++;
			if ((c % 8) == 0)
				*debug << "[" << setw(3) << c << "]" << endl;
			else
				*debug << "[" << setw(3) << c << "] ";
		}
	}
}

/*
 *  Returns one of the RECV_... values, RECV_OK (0) if the file was received
 *  completely.
 */
int Protocol::receiveFile(Device *dev, char *name)
{
	int eoi = 0;
	int ret;
	byte_t b;
	File *f;

	*debug << "Protocol::receiveFile() -> " << name << endl;

	f = dev->open_write(name);
	if (f == NULL) {
		*debug << "Protocol::receiveFile(): write not supported!" << endl;
		return RECV_ERROR;
	}

	if (!f->ok()) {
		*debug << "Protocol::receiveFile(): can't write file!" << endl;
		ret = RECV_ERROR;
		if (f->is_regular()) {
			dev->error("63, FILE EXISTS,00,00");
			ret = RECV_FILE_EXISTS;
		}
		delete f;
		return ret;
	}

	do {
		if (_bus->atnAsserted()) {
			DPRINT("*");
			DPRINT("A");
			DPRINT("*");
			break;
		}
		eoi = getIEC(&b);
		if (_bus->timeout()) break;
		f->putc(b);
	} while (!eoi);

	delete f;		/* before reading the directory again */
	return eoi ? RECV_OK : RECV_INTERRUPTED;
}

/*
 *  [$ea2e]
 *
 *  Handles the data sent by the C64 after LISTEN: the file contents
 *  for a SAVE (secondary address 1) or a command (15).
 *  iobuf contains the name received before by handleOPEN(), it is
 *  needed only for the SAVE.
 *
 */
void Protocol::handleLISTEN(Device *dev, int sec_addr, char *iobuf)
{
	size_t a;
	int eoi;
	byte_t b;
	char command[1024]; // If input is longer than buffer, 'SYNTAX ERROR' is generated

	switch (sec_addr) {
	case 0:
		*debug << "Protocol::handleLISTEN(): open -> " << (iobuf?iobuf:"<null>") << endl;
		break;
	case 1: /* save */
		*debug << "Protocol::handleLISTEN(): save -> " << (iobuf?iobuf:"<null>") << endl;
		switch (receiveFile(dev, iobuf)) {
		case RECV_OK:
		case RECV_INTERRUPTED:
			delete[] _update;
			_update = util_strdup(iobuf);
			break;
		default:
			break;		/* nothing written, no update */
		}
		/*
		a = 0;
		do {
			if (_bus->atnAsserted()) {
				DPRINT("*");
				DPRINT("A");
				DPRINT("*");
				return;
			}
			eoi = getIEC(&b);
			if (iobuf) {
				iobuf[a++] = b;
				iobuf[a] = '\0';
			}
			if (_bus->timeout()) return;
		} while (!eoi);
		*/
		break;
	case 15:
		*debug << "Protocol::handleLISTEN(): command channel" << endl;

		/*
		 *  need a little pause here !?!
		 */

		a = 0;
		do {
			if (_bus->atnAsserted()) {
				DPRINT("*");
				DPRINT("A");
				DPRINT("*");
				return;
			}
			eoi = getIEC(&b);
			if (_bus->timeout()) return;
			if (a < sizeof(command))
				command[a++] = b;
		} while (!eoi);

		if (a < sizeof(command)) {
			command[a] = '\0';
			dev->handle_command(command);
		} else {
			dev->error("32, SYNTAX ERROR,00,00");
		}
		/*
		for (size_t x = 0;x < strlen(iobuf);x++) {
			*debug << hex << setfill('0') << setw(2) << (iobuf[x] & 0xff) << dec << setfill(' ') << ' ';
		}
		*debug << endl;
		*/
		break;
	default:
		*debug << "Protocol::handleLISTEN(): secondary address " << sec_addr << " -> '" << (iobuf?iobuf:"<null>") << "'";
		break;
	}
}

void Protocol::handleTALK(Device *dev, int sec_addr, char *s)
{
	File *f;
	char c;
	ChannelState ch_state;

	switch (sec_addr) {
	case 15:
		*debug << "Protocol::handleTALK(): command channel" << endl;

		while ((c = dev->error_char()) != '\0') {
			putIEC(c);
			if (_bus->timeout()) return;
			dev->error_next();
		}
		putIEC(0x0d);			/* no eoi here! */
		if (_bus->timeout()) return;	/* ATN or timeout: not sent */
		dev->error("00, OK,00,00");
		break;
	default:
		ch_state = dev->get_channel_state(sec_addr);
		switch (ch_state) {
		case CHANNEL_DIRECT_ACCESS:
			while (1) {
				c = dev->channel_char(sec_addr);
				putIEC(c);
				if (_bus->timeout()) return;
				dev->channel_next(sec_addr);
			}
			break;
		default:
			dev->error("00, OK,00,00");
			*debug << "Protocol::handleTALK(): sec_addr = " << sec_addr << endl;
			if (s[0] == '$') {
				if (s[1] != '$') {
					if (strlen(s) > 1) {
						/*
						 *  LOAD"$xx",8
						 */
						sendDir(dev->readdir(), s + 1);
					} else {
						/*
						 *  only LOAD"$",8
						 */
						sendDir(dev->readdir());
					}
				} else {
					if (strlen(s) > 2) {
						/*
						 *  emulate old behavior where LOAD"$dir",8
						 *  does a chdir into dir first
						 *  the only difference is that now two '$'
						 *  are needed, e.g. LOAD"$$dir",8
						 */
						_gui->chdir(s + 2);
					}
					sendDir(dev->readdir());
				}
			} else {
				f = NULL;
				if (strcmp(s, "*") == 0) {
					/*
					 *  when opening "*" use the highlighted entry
					 */
					f = dev->open(_gui->get_selected());
				}
				if (!f) f = dev->open(s);
				if (f) {
					if (_deferred_delete) delete _deferred_delete;
					_deferred_delete = f;
					if (f->is_directory()) {
						_gui->chdir(f->name());
						sendDir(dev->readdir());
					} else {
						sendFile(f);
					}
				} else {
					*debug << "Protocol::handleTALK(): file not found! [" << s << "]"<< endl;
					dev->error("62, FILE NOT FOUND,00,00");
				}
			}
			break;
		}
	}
}

void Protocol::handleOPEN(Device *dev, int sec_addr, char *iobuf, size_t len_iobuf)
{
	size_t a;
	int eoi;
	byte_t b;

	*debug << "Protocol::handleOPEN(): sec_addr = " << sec_addr << endl;
	a = 0;
	do {
		if (_bus->atnAsserted()) {
			DPRINT("*");
			DPRINT("A");
			DPRINT("*");
			return;
		}
		eoi = getIEC(&b);
		if (_bus->timeout()) break;
		if (a < (len_iobuf - 1))
			iobuf[a++] = b;
	} while (!eoi);
	iobuf[a] = '\0';

	// *debug << "Protocol::handleOPEN(): -> " << iobuf << endl;
	switch (sec_addr) {
	case 0:
	case 1:
		break;
	case 15:
		break;
	default:
		dev->close_direct_access(sec_addr);	// Make sure it's closed before opening it again
		if (iobuf[0] == '#') {
			dev->open_direct_access(sec_addr, -1);
		}
		break;
	}
}

void Protocol::handleCLOSE(Device *dev, int sec_addr)
{
	int a;

	if (sec_addr == 15) {
		/* closing the command channel closes all the others too */
		for (a = 0;a < 15;a++) dev->close_direct_access(a);
	} else {
		dev->close_direct_access(sec_addr);
	}
}

void Protocol::putFL(byte_t val)
{
	int a;
	byte_t b;

	IO *_io = _bus->lineIO();

	_io->set(_io->CLOCK, 0);
	_io->set(_io->DATA, _io->DATA);
/* sleep(1); */
	_io->microSleep(200);
	_io->microSleep(200);
	_io->microSleep(200);

	b = val >> 4; if (b > 9) b = 'A' + b - 10; else b += '0';
	DPRINT(&b);
	b = val & 0x0f; if (b > 9) b = 'A' + b - 10; else b += '0';
	DPRINT(&b);
	DPRINT("-");

	DPRINT("~"); DPRINT("1"); DPRINT("~");

	while (_io->get(_io->CLOCK));

	DPRINT("~"); DPRINT("2"); DPRINT("~");
/* sleep(2); */
	_io->set(_io->DATA, 0);

	DPRINT("~"); DPRINT("3"); DPRINT("~");
	while (!_io->get(_io->CLOCK));

	DPRINT("~"); DPRINT("4"); DPRINT("~");

	for (a = 0;a < 8;a++) {
		_io->microSleep(200);
		b = (val & 0x80) ? 0 : _io->DATA;
		b |= (a & 1) ? 0 : _io->CLOCK;
		_io->set(_io->DATA | _io->CLOCK, b);
		val <<= 1;
	}

	_io->microSleep(200);
	_io->microSleep(200);
	_io->microSleep(200);
	_io->microSleep(200);
	_io->microSleep(200);
	_io->microSleep(200);
	_io->microSleep(200);
	_io->microSleep(200);
}

void Protocol::handleFASTLOAD(Device *dev, int /* sec_addr */)
{
	int a;
	File *f;
	long size;
 	word_t val;
	byte_t b, c;

	IO *_io = _bus->lineIO();

	DPRINT("=");
	DPRINT(">");
	_io->microSleep(200);
	_io->set(_io->CLOCK, 0);

	do {
		val = 0;
		c = 0;
		for (a = 0;a < 8;a++) {
			c ^= _io->CLOCK;
			do {
				b = _io->get(_io->CLOCK | _io->ATN);
				if (b & _io->ATN) return;
			} while ((b & _io->CLOCK) != c);
			b = _io->get(_io->DATA);
			/*
			if (b) {
				DPRINT("1");
			} else {
				DPRINT("0");
			}
			*/
			val <<= 1;
			val |= b;
		}
		val >>= _io->DATA_BIT;
		val = (val >> 3) | (val << 5);
		val &= 0xff;
		DPRINT(&val);
	} while (val != 0);
	DPRINT("+");
	DPRINT("+");
	DPRINT("+");
/* sleep(3); */
	_io->set(_io->CLOCK, _io->CLOCK);				/* CLOCK low */
	_io->microSleep(200);

	/*
	 *  send
	 */

	f = dev->open("XXX.BAS");
	if (f == NULL) {
		*debug << "Protocol::handleFASTLOAD(): file not found!" << endl;
		return;
	}

	size = f->size() - 3;
	if (size > 0xffff) {
		val = 0xffff;
	} else {
		val = size;
	}

	DPRINT("*");
	DPRINT("*");
	DPRINT("*");
/* sleep(3); */
	_io->set(_io->CLOCK, 0);
	_io->microSleep(100);

	/*
	 *  send size
	 */
	putFL(val & 0xff);
	putFL(val >> 8);

	/*
	 *  send start address
	 */
	putFL(f->getc());
	putFL(f->getc());

	/*
	 *  send file
	 */
	while ((a = f->getc()) != EOF) {
		putFL(a);
	}

	_io->microSleep(200);

	delete f;
}

/*
 *  [$e85b]
 */
void Protocol::handleATN(void)
{
	byte_t b, c;
	static char iobuf[256];	// File name from OPEN : 256 bytes should be enough
	byte_t mode, sec_addr;

	_bus->getCommand(&b);	  					     /* get device number */
	if (_bus->timeout()) return;

	mode = b & IEC_COMMAND;
	switch (mode) {
	case IEC_UNLISTEN:
		DPRINT("L");
		_bus->atnEnd();
		return;
	case IEC_UNTALK:
		DPRINT("T");
		_bus->atnEnd();
		return;
	case IEC_LISTEN:
		DPRINT("l");
		/*
		 *  release bus if an other device is addressed
		 */
		if (_dev->id() != (b & IEC_DEVICE)) {
			_bus->releaseBus();			       /* [$e8ff] */
			while (_bus->atnEnd());			       /* [$e907] */
			return;
		}
		break;
	case IEC_TALK:
		DPRINT("t");
		/*
		 *  release bus if an other device is addressed
		 */
		if (_dev->id() != (b & IEC_DEVICE)) {
			_bus->releaseBus();			       /* [$e8ff] */
			while (_bus->atnEnd());			       /* [$e907] */
			return;
		}
		break;
	}

	_bus->getCommand(&c);              		 /* get secondary address */

	if (_bus->timeout()) return;

	switch (c & IEC_MODE) {
	case IEC_OPEN:
		_bus->atnEnd();						/* [$e907] */
		DPRINT("o");
		sec_addr = c & IEC_ADDRESS;
		handleOPEN(_dev, sec_addr, iobuf, sizeof(iobuf));	/* [$e8e7 -> $ea2e] */
		DPRINT("O");
		break;
	case IEC_CLOSE:
		// _bus->atnEnd();					/* [$e907] */
		DPRINT("c");
		sec_addr = c & IEC_ADDRESS;
		handleCLOSE(_dev, sec_addr);				/* [$e8ce -> $dac0] */
		DPRINT("C");
		break;
	case IEC_DATA:
		DPRINT("d");
		sec_addr = c & IEC_ADDRESS;
		switch (mode) {
		case IEC_LISTEN:
			_bus->atnEnd();					/* [$e907] */
			handleLISTEN(_dev, sec_addr, iobuf);		/* [$e8e7 -> $ea2e] */
			break;
		case IEC_TALK:
			_sent = 0;
			_bus->startTalker();
			handleTALK(_dev, sec_addr, iobuf);		/* [$e8f7 -> $e909] */
			_bus->endTalker(_sent);
			break;
		}
		DPRINT("D");
		break;
	case IEC_FASTLOAD:
		IO *_io = _bus->lineIO();
		if (_io == NULL) {
			_bus->atnEnd();
			return;
		}
		_io->set(_io->DATA, 0);
		_io->set(_io->CLOCK, _io->CLOCK);
		_bus->atnEnd();

		DPRINT(" ");
		DPRINT(">");
		DPRINT("F");
		DPRINT("A");
		DPRINT("S");
		DPRINT("T");
		DPRINT("L");
		DPRINT("O");
		DPRINT("A");
		DPRINT("D");
		DPRINT("<");
		DPRINT(" ");
		sec_addr = c & IEC_ADDRESS;
		handleFASTLOAD(_dev, sec_addr);
		return;
	}

	if (!_bus->timeout()) return;
	DPRINT("*");
	DPRINT("T");
	DPRINT("*");
}

void Protocol::doPending(void)
{
	if (_deferred_delete) delete _deferred_delete;
	_deferred_delete = NULL;
	if (_update) {
		_dev->update();
		_gui->set_selected(_update);
		delete[] _update;
		_update = NULL;
	}
}

void Protocol::execute(void)
{
	bool done = false;

	_bus->releaseBus();
	DPRINT(">");
	DPRINT(" ");

	while (!done) {

		_bus->idle();
		IDLE();
		done = !_gui->poll();
		if (!_bus->atnAsserted()) continue;

		while (_bus->atnAsserted() && !done) {
			_bus->clearTimeout();
			_bus->atnBegin();		/* the C64 waits from here */
			doPending();
			handleATN();
			done = _bus->atnDone();
		}
		_bus->releaseBus();			/* only when ATN is not active */
		DPRINT(">");
		DPRINT(" ");
	}
	doPending();
}

