/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// The debug log, which the harness counts instead of writing.

#include "always.h"

#include "dbgprint.h"

#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

// The once-a-second Perf lines written: the window line and the lines of times and counts.
int Perf_Test_Second_Lines = 0;

// The game frame the slow sample log names in its lines.
int Frame = 0;


// The SLOW_DRAW and drawstats lines written, formatted.
std::vector<std::string> Perf_Test_Slow_Lines;


void __cdecl DebugString(char const * string, ...)
{
	if (std::strncmp(string, "SLOW_DRAW", 9) == 0 || std::strncmp(string, "AUTOTEST drawstats", 18) == 0) {
		char text[512];
		va_list arguments;
		va_start(arguments, string);
		std::vsnprintf(text, sizeof(text), string, arguments);
		va_end(arguments);
		Perf_Test_Slow_Lines.push_back(text);
	}
	if (std::strncmp(string, "Perf ", 5) == 0 || std::strncmp(string, "Perf: window", 12) == 0) {
		Perf_Test_Second_Lines++;
	}
}
