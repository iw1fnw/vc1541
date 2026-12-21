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

#ifdef LINUX

#include <iostream>
#include <iomanip>

#include "misc/debug.h"
#include "libvfs/dev_unx.h"

FileSystemDevUNIX::FileSystemDevUNIX(void) : FileSystem(NULL, "UNIX Device")
{
	diremu_init();
	_dir->set_title("UNIX Devices", 0);
	diremu_set_title("UNIX Devices", 0);
	_dir->add("/", 0, " DEV ");
	diremu_add_entry("/", 0, " DEV ");
}

FileSystemDevUNIX::~FileSystemDevUNIX(void)
{
}

#endif /* LINUX */
