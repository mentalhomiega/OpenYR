/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "modchoice.h"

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

	// What the mod is for, and for a submod or mission pack the folder of the mod it goes on (empty when it names none).
	ModKindType Kind = ModKindType::ORDINARY;
	std::string For;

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

	// A mod of that folder name is installed, and the install would replace it or add to it.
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

// A mod of the Browse list. Installed and Update compare the list with the Mods folder.
struct ModListEntryType
{
	std::string Id;
	std::string Name;
	std::string Author;
	std::string Version;
	std::string Description;

	// "3.3 MB", or empty when the list gives no size.
	std::string Size;

	// The labels of its links, "Website, ModDB".
	std::string Links;

	// What the mod is for; for a submod or mission pack, the mod it goes on by folder and name, and whether that is installed.
	ModKindType Kind = ModKindType::ORDINARY;
	std::string For;
	std::string ForName;
	bool ForInstalled = false;
	bool Tested = false;
	bool Installed = false;
	bool Update = false;

	// A direct download (https address and SHA-256 in the list), and a page that Get opens otherwise.
	bool CanDownload = false;
	bool HasPage = false;
	bool HasWebsite = false;
};

struct ModListViewType
{
	// The entries that match the search words, in the list's order.
	std::vector<ModListEntryType> Entries;

	// How many entries the list has before the search.
	int Total = 0;

	// The online list is still being fetched.
	bool Loading = false;

	// Which copy is shown: "online list", "saved copy of the list" or "list that came with the game"; empty when none.
	std::string Source;

	// Why the online list was not used; empty when it was, or while it loads.
	std::string Problem;
};

// What the Downloads folder holds that was finished since Mod_Downloads_Begin.
struct ModDownloadType
{
	enum KindType { NONE, ZIP, PACKED, INSTALLER };

	// A browser's unfinished file is in the folder.
	bool Active = false;
	KindType Kind = NONE;
	std::string Path;
	std::string Name;
	std::string Size;
};

std::vector<ModOfferType> Mod_Offers(void);

// The kind and parent folder of every mod content.ini and the mod list know, for a mod installed without a Type in its mod.ini.
std::vector<ModKindEntryType> Mod_Kinds(void);

// Starts reading the Browse list: the shipped and saved copies at once, the online copy on a thread.
void Mod_List_Begin(void);

// The list as it stands now, narrowed by the search words. Picks up the online copy when it has arrived. It reads the
// Mods folder, so call it when something changes, not every frame; ModListViewType::Loading says when to look again.
ModListViewType Mod_List_View(std::string const & search);

// Opens the page of a list entry (its ModDB page, else its first link), or its website. False when it has none.
bool Mod_List_Open(std::string const & id, bool website);

// Installs the direct download of a list entry. False when it has none or the mod is in use.
bool Mod_Install_Listed(std::string const & id);

// Starts watching the player's Downloads folder for a file finished from now on, and stops the watch.
void Mod_Downloads_Begin(void);
void Mod_Downloads_End(void);

// The newest finished file the player has not turned down; Kind is NONE when there is none yet.
ModDownloadType Mod_Downloads_Poll(void);

// Leaves the file out of later polls.
void Mod_Downloads_Dismiss(std::string const & path);

// For the tests: the list address replaces the one in content.ini (and links are logged, not opened), and the folder
// replaces the Downloads folder. An empty text restores the normal one. After a list address is set, "forget" deletes the
// test copy of the saved list.
void Mod_List_Test(std::string const & url);
void Mod_Downloads_Test(std::string const & folder);

// Opens a web address or a folder with whatever Windows uses for it. An unattended run, and a test list address, only
// log it. False when nothing could open it.
bool Open_Link(std::wstring const & url);

// Opens the mod's page in the browser. False when it has none or the browser does not start.
bool Mod_Open_Page(std::string const & id);

// Asks the player for a zip, or for a folder. Empty when they cancel.
std::string Mod_Pick_Source(bool folder);

// The next Mod_Pick_Source returns this path without asking. For the tests.
void Mod_Pick_Next(std::string const & path);

// Looks into a zip or folder. When it holds more than one known mod, the one with the preferred id is taken.
ModSourceType Mod_Identify_Source(std::string const & path, std::string const & preferred);

// Starts an install from a path, or a known mod's download. False when one is running or there is nothing to install.
// With add the path's files go on top of the installed mod.
bool Mod_Install_From(std::string const & path, std::string const & preferred, bool add);
bool Mod_Install_Download(std::string const & id);

void Mod_Install_Cancel(void);
ModInstallStateType Mod_Install_State(void);

// Gives the result of an install that has ended, once. False while one runs and when there is none to give.
bool Mod_Install_Take_Result(ModInstallResultType & result);
