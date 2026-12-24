/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// The game's own multiplayer modes (MPModesMD.ini) as lobby declarations, so the lobbies offer them with the control a
// mod's modes use (docs/LOBBY_MODES.md, "The stock modes").

#pragma once

#include "lobbymodes.h"
#include "mpmode.h"

#include <functional>
#include <string>
#include <string_view>
#include <vector>


struct StockMapType
{
	// The map's file name, such as XMP15MW.MAP.
	std::string File;
	// The map filters the map's own GameMode= list names, or empty for a map that lists none.
	std::string Filters;
	// A map file from a folder, as opposed to one a packet of the game lists.
	bool Loose = false;
};


// The declarations for these modes and maps. text gives the string table's text for a label, and present whether a rules
// file is on hand. Cooperative and Siege are left out, as is any mode whose text is missing. random_map is the file name
// of the generated map.
LobbyDeclarationsClass Stock_Lobby_Build(std::vector<MPModeType> const & modes, std::vector<StockMapType> const & maps,
	std::string_view random_map, std::function<std::string(std::string const & label)> const & text,
	std::function<bool(std::string const & file)> const & present);
