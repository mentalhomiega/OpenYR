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

/*
 * What the player is told when the game cannot start. The start-up records the first game file it
 * finds missing, and the message names that file, the folder searched and the debug log. An
 * installed copy offers to open the launcher's game files window from that message.
 */

// Remembers the first game file the start-up could not find, such as "RA2MD.MIX". Later calls change nothing.
void Startup_Failure_Missing(char const * file);

// The file remembered, or an empty string when none was.
std::string const & Startup_Failure_Missing_File(void);

// The words of the message box. An empty folder or log leaves that line out, and window says the box
// offers the game files window.
std::string Startup_Failure_Message(std::string const & missing, std::string const & folder, std::string const & log, bool window);

// A second copy was started while the first runs.
std::string Startup_Already_Running_Message(void);
