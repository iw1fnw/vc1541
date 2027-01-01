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

#ifndef __misc_cmdline_h
#define __misc_cmdline_h

typedef bool (*ConstrainFunc)(const char *, const char *);

struct _CmdArguments
{
	const char *name;
	bool has_arg;
	bool is_given;
	const char *arg;
	ConstrainFunc func;
	const char *desc;
};
typedef struct _CmdArguments CmdArguments;

class CmdLineArgs
{
private:
	static CmdLineArgs *_self;
	static char *_program;
	static CmdArguments _arg[];

	int _lpt;
protected:
	const CmdArguments * findArg(const char *arg);
public:
	CmdLineArgs(int *argc, char ***argv);
	virtual ~CmdLineArgs(void);

	const char * programName(void);
	bool isGiven(const char *name);
	int getIntValue(const char *name);
	int getIntValue(const char *name, int def);
	const char * getStringValue(const char *name);
	const char * getStringValue(const char *name, const char *def);

	void showArgs(void);

	static const CmdLineArgs * getInstance(void);
};

#endif /* __misc_cmdline_h */

