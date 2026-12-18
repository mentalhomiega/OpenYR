/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include <string>
#include <vector>

/*
 * Installing mods from inside the game, with the launcher's install code (tools/launcher/launcher_content.h). One
 * install runs at a time, on a thread of its own, and goes on when the Mods page closes. All text is UTF-8 unless
 * noted. Call these from the main thread.
 */

// A mod that content.ini, the data file beside OpenYR.exe, knows how to install.
struct ModOfferType
{
	std::string Id;
	std::string Name;
	std::string Description;

	// Its folder in the Mods folder, as the file layer writes it (ANSI).
	std::string Folder;

	// How to get it, in one sentence.
	std::string Note;

	bool Installed = false;
	bool Update = false;
	bool CanDownload = false;
	bool HasPage = false;
};

// What a zip or folder the player chose holds. Error is set when it cannot be installed.
struct ModSourceType
{
	std::string Path;
	std::string Name;
	std::string Error;

	// A mod of that folder name is installed, and the install would replace it.
	bool Replaces = false;
};

struct ModInstallStateType
{
	bool Busy = false;

	// "Unpacking Mental Omega", and how far it is in percent, or -1 when that is not known.
	std::string Stage;
	int Percent = -1;
};

struct ModInstallResultType
{
	enum ResultType { DONE, CANCELLED, FAILED };

	ResultType Result = FAILED;
	std::string Name;

	// The mod's folder name (ANSI).
	std::string Folder;
	std::string Error;

	// The names of mods it needs that are not installed, separated by commas.
	std::string MissingNeeds;
};

std::vector<ModOfferType> Mod_Offers(void);

// Opens the mod's page in the browser. False when it has none or the browser does not start.
bool Mod_Open_Page(std::string const & id);

// Asks the player for a zip, or for a folder. Empty when they cancel.
std::string Mod_Pick_Source(bool folder);

// The next Mod_Pick_Source returns this path without asking. For the tests.
void Mod_Pick_Next(std::string const & path);

// Looks into a zip or folder. When it holds more than one known mod, the one with the preferred id is taken.
ModSourceType Mod_Identify_Source(std::string const & path, std::string const & preferred);

// Starts an install from a path, or a known mod's download. False when one is running or there is nothing to install.
bool Mod_Install_From(std::string const & path, std::string const & preferred);
bool Mod_Install_Download(std::string const & id);

void Mod_Install_Cancel(void);
ModInstallStateType Mod_Install_State(void);

// Gives the result of an install that has ended, once. False while one runs and when there is none to give.
bool Mod_Install_Take_Result(ModInstallResultType & result);
