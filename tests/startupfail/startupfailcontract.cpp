/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Exercises the start-up failure message: it names the missing file, the folder searched and the
// debug log, mentions the game files window only when the box offers it, and the first missing file is
// the one kept.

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

	Check(Startup_Missing_Archive([](char const *) { return(true); }).empty(), "no archive is named when all are there");
	Check(Startup_Missing_Archive([](char const * name) { return(std::string(name) != "LANGUAGE.MIX"); }) == "LANGUAGE.MIX", "an absent archive is named");
	Check(Startup_Missing_Archive([](char const *) { return(false); }) == "RA2MD.MIX", "the main archive is named first");

	std::string const message = Startup_Failure_Message(Startup_Failure_Missing_File(), "C:/Games/OpenYR/", "C:/Games/OpenYR/DEBUG.LOG", true, true);
	Check(Has(message, "RA2MD.MIX"), "the message names the missing file");
	Check(Has(message, "C:/Games/OpenYR/"), "the message names the folder searched");
	Check(Has(message, "DEBUG.LOG"), "the message names the debug log");
	Check(Has(message, "game files window"), "the message names the window it offers");

	Check(Has(message, "turn the mods off"), "a start with mods says the next one offers to turn them off");

	std::string const bare = Startup_Failure_Message("", "", "", false, false);
	Check(!Has(bare, "game files window") && !Has(bare, "It looked in") && !Has(bare, "debug log") && !Has(bare, "mod"), "a message with nothing to name leaves those lines out");
	Check(Has(bare, "start OpenYR again"), "a copy without the window still says what to do");

	Check(Has(Startup_Already_Running_Message(true), "brought to the front"), "a second start says the open window was brought forward");
	Check(Has(Startup_Already_Running_Message(false), "already running") && !Has(Startup_Already_Running_Message(false), "front"), "it does not say so when no window was found");

	std::filesystem::path const mark = std::filesystem::temp_directory_path() / "openyr-startupfail-mark.txt";
	Startup_Mods_Mark(mark, {});
	Check(Startup_Mods_Marked(mark).empty() && !Startup_Mods_Pending(), "a start without mods leaves no mark");

	Startup_Mods_Mark(mark, {"Broken Mod", "Second Mod"});
	std::vector<std::string> const marked = Startup_Mods_Marked(mark);
	Check(marked.size() == 2 && marked[0] == "Broken Mod" && marked[1] == "Second Mod", "the mark of an unfinished start names its mods");
	Check(Startup_Mods_Pending(), "the mark stands until the start is over");

	std::string const offer = Startup_Mods_Offer_Message(marked);
	Check(Has(offer, "Broken Mod") && Has(offer, "Second Mod") && Has(offer, "Start without mods?"), "the offer names the mods and asks");
	Check(Has(offer, "Nothing is deleted"), "the offer says nothing is deleted");

	Startup_Mods_Done();
	Check(Startup_Mods_Marked(mark).empty() && !Startup_Mods_Pending() && !std::filesystem::exists(mark), "a finished start removes the mark");

	std::printf("%s\n", Failures == 0 ? "all passed" : "FAILED");
	return(Failures == 0 ? 0 : 1);
}
