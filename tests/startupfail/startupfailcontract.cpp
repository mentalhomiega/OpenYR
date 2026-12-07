/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Exercises the start-up failure message: it names the missing file, the folder searched and the
// debug log, points to the launcher's content window, and the first missing file is the one kept.

#include <cstdio>
#include <string>

#include "startupfail.h"

namespace {

int Failures = 0;


void Check(bool condition, char const * what)
{
	std::printf("%-76s %s\n", what, condition ? "ok" : "FAILED");

	if (!condition) {
		Failures++;
	}
}


bool Has(std::string const & text, char const * part)
{
	return(text.find(part) != std::string::npos);
}

}


int main()
{
	Check(Startup_Failure_Missing_File().empty(), "no file is remembered before one is missing");

	Startup_Failure_Missing("RA2MD.MIX");
	Startup_Failure_Missing("LANGMD.MIX");
	Check(Startup_Failure_Missing_File() == "RA2MD.MIX", "the first missing file is the one kept");

	std::string const message = Startup_Failure_Message(Startup_Failure_Missing_File(), "C:/Games/OpenYR/", "C:/Games/OpenYR/DEBUG.LOG");
	Check(Has(message, "RA2MD.MIX"), "the message names the missing file");
	Check(Has(message, "C:/Games/OpenYR/"), "the message names the folder searched");
	Check(Has(message, "DEBUG.LOG"), "the message names the debug log");
	Check(Has(message, "content window"), "the message points to the content window");

	std::string const bare = Startup_Failure_Message("", "", "");
	Check(Has(bare, "content window") && !Has(bare, "It looked in") && !Has(bare, "debug log"), "a message with nothing to name leaves those lines out");

	Check(Has(Startup_Already_Running_Message(), "already running"), "a second start says OpenYR is already running");

	std::printf("%s\n", Failures == 0 ? "all passed" : "FAILED");
	return(Failures == 0 ? 0 : 1);
}
