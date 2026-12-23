/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// The beta update offer on the title menus. The check reads the same release feed as the launcher,
// on a worker thread, and the menus ask for the result every frame. docs/LAUNCHER.md describes the flow.

#pragma once

#include <string>


struct UpdateOfferType
{
	// Whether the title menus show the offer panel.
	bool Visible = false;

	// "Beta 34 is available" and "You have Beta 33", with ", 3.1 MB download" when the feed gives the size.
	std::string Title;
	std::string Line;

	// Set for a pre-release. Title then reads "Beta 35 (experimental) is available" and Note says what that means.
	bool Experimental = false;

	// Also says so when the release's file list gives another saved-game revision than this build's.
	std::string Note;

	// Whether the release feed lists the running build as a pre-release; the menus mark the version.
	bool InstalledExperimental = false;

	// Why the last press of Update did nothing; empty when none has failed.
	std::string Error;

	// The offered release's page, for the What's New link; empty when the feed gives no https address.
	std::string Page;
};


// Starts the check once per run, from the install record beside OpenYRGame.exe and [Update] in OPENTS.INI.
// Nothing happens without a record, with [Update] Check=no, or after the first call.
void Update_Check_Begin(void);

// Starts the check for the given installed build and feed, whatever the files say. A feed that starts with
// '{' is the release text itself. For the tests.
void Update_Check_Begin(std::string const & build, std::string const & feed);

// Finishes a check that has ended and returns what the title menus show. Call it from the main thread.
UpdateOfferType Update_Offer(void);

// Opens the offered release's page in the browser. An unattended run only logs the address.
void Update_Open_Notes(void);

// Hides the offer until the game is started again.
void Update_Later(void);

// Starts the launcher, which updates once this game has closed. True when it started; the caller then
// ends the game. False leaves the reason in the offer's Error.
bool Update_Now(void);

// Whether OpenYR.exe is beside the game, as it is in an installed copy.
bool Content_Window_Available(void);

// Starts the launcher's content window (OpenYR.exe /CONTENT /NOGAME) beside OpenYRGame.exe and leaves the game
// running. False when the launcher is missing or does not start.
bool Content_Window_Open(void);
