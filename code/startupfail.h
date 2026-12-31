/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include <filesystem>
#include <functional>
#include <string>
#include <vector>

/*
 * What the player is told when the game cannot start. The start-up records the first game file it
 * finds missing, and the message names that file, the folder searched and the debug log. An
 * installed copy offers to open the launcher's game files window from that message.
 *
 * A start with mods leaves a mark in the user directory until it reaches the title menu or a match,
 * or the player closes the game. A start that finds the mark offers to turn the mods off.
 */

// Remembers the first game file the start-up could not find, such as "RA2MD.MIX". Later calls change nothing.
void Startup_Failure_Missing(char const * file);

// The file remembered, or an empty string when none was.
std::string const & Startup_Failure_Missing_File(void);

// The first of the four archives every install holds that available does not find, or an empty string.
std::string Startup_Missing_Archive(std::function<bool(char const *)> const & available);

// The words of the message box. An empty folder or log leaves that line out, window says the box
// offers the game files window, and mods says the next start offers to turn the mods off.
std::string Startup_Failure_Message(std::string const & missing, std::string const & folder, std::string const & log, bool window, bool mods);

// A second copy was started while the first runs; shown says the first one's window was brought forward.
std::string Startup_Already_Running_Message(bool shown);

// Writes the mark naming this start's mods; no names removes it.
void Startup_Mods_Mark(std::filesystem::path const & mark, std::vector<std::string> const & names);

// The mods a mark names, or none when there is no mark.
std::vector<std::string> Startup_Mods_Marked(std::filesystem::path const & mark);

// Whether a mark written by Startup_Mods_Mark still stands.
bool Startup_Mods_Pending(void);

// The start is over: removes the mark Startup_Mods_Mark wrote. Does nothing without one.
void Startup_Mods_Done(void);

// The question asked when the last start with these mods did not finish.
std::string Startup_Mods_Offer_Message(std::vector<std::string> const & names);
