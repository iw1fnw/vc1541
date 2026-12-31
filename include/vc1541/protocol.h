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

#ifndef __io_protocol_h
#define __io_protocol_h

#include "vc1541/iecbus.h"
#ifndef __KERNEL__
#include "gui/gui.h"
#endif
#include "libvfs/device.h"

class Protocol
{
private:
	char   *_update;
	File   *_deferred_delete;
	IECBus *_bus;
	int     _sent;
#ifndef __KERNEL__
	GUI    *_gui;
	Device *_dev;
#endif
protected:
	int  getIEC(byte_t *ret);
	void putIEC(byte_t b, int eoi = 0);
	void putFL(byte_t val);
	void sendFile(File *file);
	int  receiveFile(Device *dev, char *name);
	void sendDir(Directory *dir, const char *pattern = NULL);
	void sendDirLine(word_t *addr, DirectoryEntry *de);
	void handleATN(void);
	void handleTALK(Device *dev, int sec_addr, char *s);
	void handleLISTEN(Device *dev, int sec_addr, char *iobuf);
	void handleOPEN(Device *dev, int sec_addr, char *iobuf, size_t len_iobuf);
	void handleCLOSE(Device *dev, int sec_addr);
	void handleFASTLOAD(Device *dev, int sec_addr);
	void doPending(void);
public:
	static const byte_t IEC_COMMAND  = 0xf0;
	static const byte_t IEC_DEVICE   = 0x0f;
	static const byte_t IEC_UNTALK   = 0x50;
	static const byte_t IEC_UNLISTEN = 0x30;
	static const byte_t IEC_LISTEN   = 0x20;
	static const byte_t IEC_TALK     = 0x40;
	static const byte_t IEC_MODE     = 0xf0;
	static const byte_t IEC_ADDRESS  = 0x0f;
	static const byte_t IEC_OPEN     = 0xf0;
	static const byte_t IEC_CLOSE    = 0xe0;
	static const byte_t IEC_FASTLOAD = 0xd0;
	static const byte_t IEC_DATA     = 0x60;

	/* return values of receiveFile() */
	static const int RECV_OK          = 0;	/* received completely */
	static const int RECV_INTERRUPTED = 1;	/* partial file on the disk */
	static const int RECV_FILE_EXISTS = 2;	/* nothing written */
	static const int RECV_ERROR       = 3;	/* file can't be created */

	Protocol(IECBus *bus
#ifndef __KERNEL__
		, GUI *gui, Device *dev
#endif
	);
	void execute(void);
};

#endif /* __io_protocol_h */

