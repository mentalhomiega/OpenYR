/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "launcher_content.h"

#include <functional>
#include <string>

namespace launcher {

struct ContentWindowRequestType
{
	content::DataType const * Data = nullptr;
	content::PlacesType Places;

	// Where the sources are looked for; the window adds the folders the player browses to.
	content::DiscoverOptionsType Discover;

	// Receives a line for the launcher's log.
	std::function<void(std::wstring const &)> Log;

	// For the tests: save a picture of the window to this .bmp once it is drawn, then close it.
	std::wstring ScreenshotPath;

	// For the tests: install this mod (an id) from the zip or folder at InstallFilePath as soon as the
	// window is drawn, without the file dialog.
	std::wstring InstallFileMod;
	std::wstring InstallFilePath;

	// For the tests: open tall enough to show every section, even on a small screen.
	bool Tall = false;
};

struct ContentWindowResultType
{
	// The player pressed Play OpenYR, or Play on a mod.
	bool Play = false;

	// Set with a mod's Play: the folder name under Mods that the player chose.
	bool ModChosen = false;
	std::wstring Mod;
};

// Shows the content window and waits for it to close. The window works without the game: it lists the
// game packages, the sources on this PC and the community mods, and copies or installs what the player asks.
ContentWindowResultType Show_Content_Window(ContentWindowRequestType & request);

}
