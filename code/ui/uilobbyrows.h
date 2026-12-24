/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// The game options a mod declares for a lobby (docs/LOBBY_MODES.md) as setting rows, for the skirmish screen and a
// network room.

#pragma once

#include "lobbymodes.h"
#include "ui/uisettingrows.h"

#include <string>
#include <string_view>
#include <vector>


// Builds the shown options as rows from the choice and the map. A value the mode or the map sets is locked, and its
// note and tip name who set it; with read_only every row is locked, as a guest's are. Hidden options keep their values
// in the choice but have no row. A row's key is key_prefix and the option's name. Returns how many rows the mode or
// the map locks.
int UI_Lobby_Build_Rows(LobbyDeclarationsClass const & lobby, LobbyChoiceType const & choice, std::string_view map_file,
	std::string_view key_prefix, bool read_only, std::vector<UISettingRow> & rows);

// Puts the values of the rows a person can change back into the choice.
void UI_Lobby_Take_Rows(std::vector<UISettingRow> const & rows, std::string_view key_prefix, LobbyChoiceType & choice);

// What a mode list shows for a mode: its name, and "(unavailable)" after it when its Problem is set.
std::string UI_Lobby_Mode_Label(LobbyModeType const & mode);

// The line under the mode list: what the mode is, the locked-option count, and the modes that cannot be picked with their
// reason.
std::string UI_Lobby_Mode_Tip(LobbyDeclarationsClass const & lobby, int mode, int locked);

// The line under the mode list that says how many options the mode or the map sets; empty for none.
std::string UI_Lobby_Locked_Tip(int locked);
