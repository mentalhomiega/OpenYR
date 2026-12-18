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

	// For the tests: save a picture of the window to this .png once it is drawn, then close it. The window is not shown and never takes the focus.
	std::wstring ScreenshotPath;

	// For the tests: open tall enough to show every section, even on a small screen.
	bool Tall = false;
};

struct ContentWindowResultType
{
	// The player pressed Play OpenYR.
	bool Play = false;
};

// Shows the game files window and waits for it to close. The window works without the game: it lists the
// game packages and the sources on this PC, and copies what the player asks. Mods are installed in the game.
ContentWindowResultType Show_Content_Window(ContentWindowRequestType & request);

}
