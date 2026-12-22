/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "startupfail.h"

namespace
{

std::string MissingFile;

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


std::string Startup_Failure_Message(std::string const & missing, std::string const & folder, std::string const & log, bool window)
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
	if (!log.empty()) {
		text += "\nThe debug log has the details: " + log + "\n";
	}
	return(text);
}


std::string Startup_Already_Running_Message(void)
{
	return("OpenYR is already running. The window that is open has been brought to the front.");
}
