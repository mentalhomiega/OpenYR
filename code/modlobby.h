/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// The game modes and game options the mods in force declare for the lobby (docs/LOBBY_MODES.md).

#pragma once

#include "lobbymodes.h"

#include <string>
#include <string_view>
#include <vector>

class INIClass;


// The declarations of the last mod in force whose mod.ini names them, read on the first call. Empty when no mod
// names any, which leaves every lobby as it was.
LobbyDeclarationsClass const & Mod_Lobby(void);

// The same mod's declarations for a network room, which the client reads from the [MultiplayerGameLobby] section of
// its options file: the modes and maps are the skirmish lobby's, the options are the room's own.
LobbyDeclarationsClass const & Mod_Lobby_Network(void);

// The game's own modes and the maps each one offers, for a game whose mods declare no modes; empty when one does, or when
// MPModesMD.ini cannot be read. Stock_Lobby_Forget has them built again, for a map list that changed.
LobbyDeclarationsClass const & Stock_Lobby(void);
void Stock_Lobby_Forget(void);

// The modes a lobby offers: the mod's own for the skirmish or a network lobby, or the game's.
LobbyDeclarationsClass const & Match_Lobby(bool network);

// The place in Stock_Lobby of the mode a choice names, or -1 for the first mode, which is the match a lobby sets up
// without a choice, and for any other text.
int Stock_Lobby_Mode(std::string_view choice);

// Whether the running match keeps its computer players on one team, as Team Alliance does in a network match recorded by a
// build whose host could not give them teams.
bool Stock_Lobby_Allies_Computers(void);

// The launch keys a choice writes for a map, as the CnCNet client writes them into its launch file. A network room's
// choice is read against the room's declarations.
std::vector<LobbyKeyValueType> Mod_Lobby_Launch_Keys(LobbyChoiceType const & choice, char const * map, bool network = false);

// The name the lobbies show for a map file, in one format (Lobby_Map_Name), from the mod's declaration and the map's own
// name. The map's own name is returned as it is when no mod declares a lobby.
std::string Mod_Lobby_Map_Name(char const * file, char const * own);

// Where a lobby moves its map when the mode changes: the session's own map when the mode offers it, otherwise the
// first map on hand the mode offers, as an index in Session.Scenarios. -1 when no map on hand is offered in the mode.
// A lobby that opens in the first of the game's own modes keeps its map whatever the mode lists, so a remembered setup
// from before the modes is still there.
int Mod_Lobby_Map_For_Mode(LobbyDeclarationsClass const & lobby, int mode, bool opening = false);

// How many maps on hand the declaration names in the mode. A custom mode also offers every map the declaration lacks,
// such as the snapshots and dumps a test or a player leaves in the user's folder; those are left out, so the number
// does not change with the files in the folder.
int Mod_Lobby_Maps_Offered(LobbyDeclarationsClass const & lobby, int mode);

// A country list's value for the mod's first random selector, the next selector taking the next lower value: -1 is Random, so
// a selector is any value from here down.
inline constexpr int LOBBY_FIRST_SELECTOR_VALUE = -2;

struct LobbySelectorRowType
{
	std::string Label;
	int Value = 0;
	std::string Tip;
};

// The rows the mod's random selectors add to a country list, given the names of the list's countries in order.
std::vector<LobbySelectorRowType> Mod_Lobby_Selector_Rows(std::vector<std::string> const & names);

// The countries a selector value may land on: those of `houses` (house numbers in list order, Random left out) at the places
// the selector names, minus any that `barred` marks. Empty for a value that is no selector.
std::vector<int> Mod_Lobby_Selector_Pool(int value, std::vector<int> const & houses, std::vector<bool> const & barred);

// A country from the pool, weighted by RandomSelectionWeight, or for a computer seat by AIRandomSelectionWeight when the country
// sets one, as the game's own pick for a computer does. It uses std::random_device, so the game's own random numbers stay
// as they were. An empty pool gives back fallback.
int Mod_Lobby_Pick_House(std::vector<int> const & pool, int fallback, bool computer = false);

// The same pick for a random number the caller drew, so machines that share the number agree.
int Mod_Lobby_Weighted_House(std::vector<int> const & pool, int fallback, unsigned int roll, bool computer);

// Gives the session the computer players of a co-op or challenge map's layout: their number and their level.
void Mod_Lobby_Settle_Computers(LobbyLayoutType const & layout);

// The seats the session's lobby choice fixes on the map being played, for a network match: not Coop when the choice or
// the map fixes none.
LobbyLayoutType Mod_Lobby_Session_Layout(void);

// Whether the match, in any kind of session, is on a co-op or challenge map that keeps this start, counted from 0, for a
// person rather than for one of its own computer seats.
bool Mod_Lobby_Is_Person_Start(int start);

// Applies the overlays of the session's lobby choice over the scenario being read, in the client's order. Only a
// skirmish or a match a launch file started has a choice; any other game, and a game with no choice, is left alone.
// False, with nothing applied, when the choice's mode cannot be played or a file it needs is missing: the game must
// not start. GlobalCode.ini may be absent.
bool Mod_Lobby_Apply_To_Scenario(INIClass & scenario, char const * map);
