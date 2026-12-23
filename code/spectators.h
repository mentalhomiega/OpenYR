/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// A person who joins a match to watch it: the side that marks them in the LAN lobby, the CnCNet room and the skirmish
// screen, how they count in a room, and the words the lobbies use for them (docs/LOBBY_MODES.md).

#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <vector>


// The side a person picks to watch. It is no country: such a person takes no start, no colour and no team.
constexpr int LOBBY_SPECTATOR_SIDE = -3;

// The most people a LAN game or a CnCNet room holds, the people who play and the people who watch together.
constexpr int MAX_ROOM_PEOPLE = 16;


// How many people a room admits. Players take the seats the map has; a spectator takes none, so spectators fill the room
// up to MAX_ROOM_PEOPLE when the host allows them, and a room that does not allow them holds its seats and no more.
int Room_People_Cap(int seats, bool spectators_allowed);

// Whether a person joining now plays. The first people fill the seats; once those are taken a person who joins watches,
// when spectators are allowed, and a room with no place for either is full.
enum class JoinRole { PLAY, WATCH, FULL };
JoinRole Join_Role(int playing, int watching, int seats, bool spectators_allowed);

// Whether a person may take a seat as a player: their own seat is not counted while they are already playing.
bool Seat_Free(int others_playing, int seats);

// How many sides the players and computer players make. A team id of 0 or more joins everyone who shares it into one side;
// a negative id is a side of its own. Each computer player is a side of its own.
int Fighting_Sides(std::vector<int> const & player_teams, int computers);

// "A match needs at least two sides that can fight." with what is missing, or empty when there are enough. The count of
// people who watch is named so a room of spectators and one player is not left wondering.
std::string Sides_Problem(int sides, int watching);

// Why the teams and computer players of a LAN game or CnCNet room cannot start a match, or empty when they can. One person
// alone is left to the room's own message. A co-op map clears the teams, so its people count one by one.
std::string Room_Sides_Problem(std::vector<int> const & player_teams, int computers, int watching);

// "Watching: Alpha, Beta and 2 others", or empty for nobody. Reads like the Force start names.
std::string Watching_Line(std::vector<std::string> const & names);

// The row's word: "Spectator" for everyone, whoever reads it.
inline char const * Spectator_Word(void) { return("Spectator"); }

// Whether spectators are allowed: a mod's key ([Lobby] Spectators=yes or no) forces it, and without one the host's choice stands.
bool Spectators_Allowed(std::optional<bool> forced, bool host_choice);

// The host's chat command "/spectators on" or "/spectators off". Recognised is false for any other line. Without an
// argument the message says the current state; with one, allow is set and Changed says whether it differs from before.
struct SpectatorCommandType
{
	bool Recognised = false;
	bool Changed = false;
	std::string Message;
};
SpectatorCommandType Spectator_Command(std::string_view line, bool & allow);
