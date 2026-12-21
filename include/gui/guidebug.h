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

#ifndef __gui_guidebug_h
#define __gui_guidebug_h

#define Uses_TRect
#define Uses_TWindow
#define Uses_TScroller
#define Uses_TScrollBar
#include <tv.h>

#include "misc/debug.h"
#include "misc/vector.h"

class TDebugScroller : public TScroller
{
private:
	static const int MAX_LINES = 200;

        int    _cur_line;
        int    _max_lines;
        int    _max_cols;
	char **_buf;
protected:
	void addToCurrent(const char *s, int len);
public:
	TDebugScroller(const TRect &bounds, TScrollBar *hsb, TScrollBar *vsb);
	virtual ~TDebugScroller(void);
        virtual void draw(void);

	std::streamsize addStr(const char *s, std::streamsize n);
};

class TDebugWindow : public streambuf, public TWindow
{
private:
	TDebugScroller *_interior;
protected:
	TDebugScroller *makeInterior(TRect bounds);
public:
	TDebugWindow(TRect bounds);
	virtual ~TDebugWindow(void);

	int sync(void);
	int overflow (int c);
         // Defining xsputn is an optional optimization.
         // (streamsize was recently added to ANSI C++, not portable yet.)
	std::streamsize xsputn(const char *s, std::streamsize n);
};

class debugstream : public ostream
{
public:
	debugstream(TDebugWindow *dw) : ostream(dw) {}
};

#endif /* __gui_guidebug_h */
