/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// The CnCNet ignore list of this player: CnCNetIgnore.ini in the user folder, with an [Ignored] section of numbered
// nicks. The lobby and the rooms read it through the session, which hides the chat of every nick on it.

#pragma once

#include "cncnet/cncnetignore.h"

#include <string>

class CnCNetSessionClass;


/// The list, read from the user folder on first use. A change is written back by UI_CnCNet_Ignore_Save.
CnCNetIgnoreListClass & UI_CnCNet_Ignored(void);
void UI_CnCNet_Ignore_Save(void);

/// Ignores the nick, or shows its chat again, and keeps the list in the file and in the session. Returns whether the nick is
/// ignored now.
bool UI_CnCNet_Set_Ignored(CnCNetSessionClass & session, std::string const & nick, bool ignored);
