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
#include <stdlib.h>
#include <iostream>
#include <iomanip>

#include "misc/util.h"
#include "misc/debug.h"
#include "misc/cmdline.h"

char * CmdLineArgs::_program = NULL;
CmdLineArgs * CmdLineArgs::_self = NULL;

CmdLineArgs::CmdLineArgs(int *argc, char ***argv)
{
	int a, b;
	bool found;

	if (_self != NULL) {
		cerr << "*** ERROR ***" << endl << endl
		     << "constructor for class CmdLineArgs called twice!" << endl;
		exit(1);
	}

	_self = this;

	_program = util_strdup((*argv)[0]);

	a = 1;
	while (a < *argc) {
		found = false;
		for (b = 0;_arg[b].name != NULL;b++) {
			if (strcmp(_arg[b].name, (*argv)[a]) != 0) continue;
			found = true;
			_arg[b].is_given = true;
			if (!_arg[b].has_arg) break;
			a++;
			if (a >= *argc) {
				*debug << "* Warning: missing parameter for option '" << _arg[b].name << "'!" << endl;
				*debug << "           ignoring this option." << endl;
				_arg[b].is_given = false;
				break;
			}
			if ((_arg[b].func == NULL)
 			    || (_arg[b].func(_arg[b].name, (*argv)[a]))) {
				_arg[b].arg = (*argv)[a];
			} else {
				_arg[b].is_given = false;
				_arg[b].arg = NULL;
			}
			break;
		}
		if (!found) {
			*debug << "* Warning: unknown option '" << (*argv)[a] << "'!" << endl;
			*debug << "           ignoring this option." << endl;
		}
		a++;
	}

	return;
}

CmdLineArgs::~CmdLineArgs(void)
{
	delete[] _program;
}

const CmdLineArgs * CmdLineArgs::getInstance(void)
{
	if (_self == NULL) {
		cerr << "*** ERROR ***" << endl << endl
		     << "constructor for class CmdLineArgs not called!" << endl;
		exit(1);
	}
	return _self;
}

const CmdArguments * CmdLineArgs::findArg(const char *arg)
{
	int a;

	for (a = 0;_arg[a].name != NULL;a++) {
		if (strcmp(_arg[a].name, arg) == 0) {
			if (_arg[a].is_given) return &_arg[a];
			return NULL;
		}
	}

	return NULL;
}

const char * CmdLineArgs::programName(void)
{
	return _program;
}

bool CmdLineArgs::isGiven(const char *name)
{
	const CmdArguments *arg = findArg(name);

	if (arg == NULL) return false;
	return arg->is_given;
}

int CmdLineArgs::getIntValue(const char *name)
{
	return getIntValue(name, 0);
}

int CmdLineArgs::getIntValue(const char *name, int def)
{
	const CmdArguments *arg = findArg(name);

	if (arg == NULL) return def;
	return strtol(arg->arg, NULL, 0);
}

const char * CmdLineArgs::getStringValue(const char *name)
{
	return getStringValue(name, NULL);
}

const char * CmdLineArgs::getStringValue(const char *name, const char *def)
{
	const CmdArguments *arg = findArg(name);

	if (arg == NULL) return def;
	return arg->arg;
}

void CmdLineArgs::showArgs(void)
{
	int a;
	int max, len;

	max = 0;
	for (a = 0;_arg[a].name != NULL;a++) {
		len = strlen(_arg[a].name);
		if (len > max) max = len;
	}
	cout << "Command line options:" << endl;
 	cout << endl;
	for (a = 0;_arg[a].name != NULL;a++) {
		cout.setf(ios::left);
		cout << "    " << setw(max) << _arg[a].name;
		if (_arg[a].desc != NULL) cout << "  " << _arg[a].desc;
		cout << endl;
	}
}

