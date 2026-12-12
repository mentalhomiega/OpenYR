/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Small INI files of the player's own, kept beside the settings file in the user folder: the map favourites and the lobby
// presets.

#pragma once

class CCINIClass;


/// Reads the named file of the user folder into ini. Returns false, with ini left empty, when the file is not there.
bool UI_User_Ini_Load(CCINIClass & ini, char const * name);

/// Writes ini to the named file of the user folder in one piece, so a crash keeps the old file. Returns whether it was written.
bool UI_User_Ini_Save(CCINIClass const & ini, char const * name);
