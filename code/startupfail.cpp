/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "startupfail.h"

#include "diskfile.h"
#include "strutil.h"

#include <system_error>

namespace
{

std::string MissingFile;
std::filesystem::path PendingMark;

}


void Startup_Failure_Missing(char const * file)
{
	if (MissingFile.empty() && file != nullptr) {
		MissingFile = file;
	}
}


std::string const & Startup_Failure_Missing_File(void)
{
	return(MissingFile);
}


std::string Startup_Missing_Archive(std::function<bool(char const *)> const & available)
{
	for (char const * name : {"RA2MD.MIX", "RA2.MIX", "LANGMD.MIX", "LANGUAGE.MIX"}) {
		if (!available(name)) {
			return(name);
		}
	}
	return("");
}


std::string Startup_Failure_Message(std::string const & missing, std::string const & folder, std::string const & log, bool window, bool mods)
{
	std::string text;
	if (missing.empty()) {
		text = "OpenYR cannot start. A game file it needs could not be read.\n";
	} else {
		text = "OpenYR cannot start. This game file is missing: " + missing + "\n";
	}
	if (!folder.empty()) {
		text += "\nIt looked in: " + folder + "\n";
	}
	text += "\nCheck that your Yuri's Revenge game files are there and complete, then start OpenYR again.\n";
	if (window) {
		text += "The game files window copies missing files from your own copy.\n";
	}
	if (mods) {
		text += "\nIf a mod is the cause, start OpenYR again to turn the mods off.\n";
	}
	if (!log.empty()) {
		text += "\nThe debug log has the details: " + log + "\n";
	}
	return(text);
}


std::string Startup_Already_Running_Message(bool shown)
{
	if (!shown) {
		return("OpenYR is already running.");
	}
	return("OpenYR is already running. The window that is open has been brought to the front.");
}


void Startup_Mods_Mark(std::filesystem::path const & mark, std::vector<std::string> const & names)
{
	if (names.empty()) {
		std::error_code error;
		std::filesystem::remove(mark, error);
		PendingMark.clear();
		return;
	}

	std::string lines;
	for (std::string const & name : names) {
		lines += name + "\n";
	}
	Write_Disk_File(mark, lines);
	PendingMark = mark;
}


std::vector<std::string> Startup_Mods_Marked(std::filesystem::path const & mark)
{
	std::string lines;
	if (!Read_Disk_File(mark, lines)) {
		return(std::vector<std::string>());
	}
	return(Split_List(lines, '\n', TRIM_SPACE_TAB_EOL, true));
}


bool Startup_Mods_Pending(void)
{
	return(!PendingMark.empty());
}


void Startup_Mods_Done(void)
{
	if (!PendingMark.empty()) {
		Startup_Mods_Mark(std::filesystem::path(PendingMark), std::vector<std::string>());
	}
}


std::string Startup_Mods_Offer_Message(std::vector<std::string> const & names)
{
	std::string text = "OpenYR did not finish starting last time.\n\nMods turned on:\n";
	for (std::string const & name : names) {
		text += "  " + name + "\n";
	}
	text += "\nStart without mods? Nothing is deleted, and Options > Mods turns them on again.";
	return(text);
}
