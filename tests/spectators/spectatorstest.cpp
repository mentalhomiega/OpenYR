/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Pins how spectators count in a room, which sides can fight, the lobby text for people who watch and the host's command.

#include "spectators.h"

#include <cstdio>

namespace {

int Failures = 0;


void Check(bool condition, char const * what)
{
	std::printf("%-76s %s\n", what, condition ? "ok" : "FAILED");
	if (!condition) {
		Failures++;
	}
}

}


int main(void)
{
	Check(Room_People_Cap(4, true) == MAX_ROOM_PEOPLE && Room_People_Cap(4, false) == 4, "a room with spectators holds 16 people, one without holds its seats");
	Check(Room_People_Cap(16, true) == 16, "a 16-seat room holds 16 people");

	Check(Join_Role(3, 0, 4, true) == JoinRole::PLAY, "a free seat is played");
	Check(Join_Role(4, 0, 4, true) == JoinRole::WATCH, "once the seats are taken a joiner watches");
	Check(Join_Role(4, 0, 4, false) == JoinRole::FULL, "without spectators the room is full");
	Check(Join_Role(4, 11, 4, true) == JoinRole::WATCH && Join_Role(4, 12, 4, true) == JoinRole::FULL, "people in all stop at 16");
	Check(Seat_Free(3, 4) && !Seat_Free(4, 4), "a spectator takes a seat only when the other players leave one");

	Check(Fighting_Sides({-1, -1}, 0) == 2, "two players with no team are two sides");
	Check(Fighting_Sides({0, 0}, 0) == 1, "two players on one team are one side");
	Check(Fighting_Sides({0, 0, 1}, 0) == 2, "two teams are two sides");
	Check(Fighting_Sides({-1}, 3) == 4, "each computer player is a side");
	Check(Fighting_Sides({}, 0) == 0, "nobody is no side");

	Check(!Room_Sides_Problem({0, 0}, 0, 0).empty(), "a room of two on one team cannot start");
	Check(!Room_Sides_Problem({0, 0}, 0, 1).empty(), "a watcher does not make two allies two sides");
	Check(Room_Sides_Problem({0, 0}, 1, 0).empty(), "a computer player is the second side of a team");
	Check(Room_Sides_Problem({0, 1}, 0, 0).empty() && Room_Sides_Problem({-1, -1}, 0, 0).empty(), "two teams, or no teams, can start");
	Check(Room_Sides_Problem({-1}, 0, 0).empty() && Room_Sides_Problem({0}, 0, 0).empty(), "one person alone is left to the room's message");
	Check(!Room_Sides_Problem({-1}, 0, 1).empty() && !Room_Sides_Problem({}, 1, 1).empty(), "a watched room with one side cannot start");

	Check(Sides_Problem(2, 3).empty(), "two sides are enough");
	Check(Sides_Problem(1, 0) == "A match needs at least two sides that can fight; there is only one.", "one side, nobody watching");
	Check(Sides_Problem(0, 2) == "A match needs at least two sides that can fight; there are none. People who watch do not count: 2 are watching.",
		"no sides, two watching");
	Check(Sides_Problem(1, 1).find("1 is watching") != std::string::npos, "one watching is named in the singular");

	Check(Watching_Line({}).empty(), "nobody watching, no line");
	Check(Watching_Line({"A", "B", "C", "D"}) == "Watching: A, B and 2 others", "the names read like the force start names");
	Check(std::string(Spectator_Word()) == "Spectator", "the row's word is Spectator");

	Check(Spectators_Allowed(std::nullopt, true) && !Spectators_Allowed(std::nullopt, false), "without a key the host's choice stands");
	Check(!Spectators_Allowed(false, true) && Spectators_Allowed(true, false), "a mod's key forces it either way");

	bool allow = true;
	SpectatorCommandType command = Spectator_Command("/spectators off", allow);
	Check(command.Recognised && command.Changed && !allow && command.Message == "Spectators are not allowed in this room.", "/spectators off turns them off");
	command = Spectator_Command("  /SPECTATORS off", allow);
	Check(command.Recognised && !command.Changed, "the same choice again changes nothing");
	command = Spectator_Command("/spectators on", allow);
	Check(command.Recognised && command.Changed && allow, "/spectators on turns them on");
	command = Spectator_Command("/spectators", allow);
	Check(command.Recognised && !command.Changed && command.Message == "Syntax: /spectators on or off. Now: on.", "no argument says the state");
	Check(!Spectator_Command("/maxahead 4", allow).Recognised && !Spectator_Command("spectators off", allow).Recognised, "other lines are not the command");

	std::printf("%s\n", Failures == 0 ? "all ok" : "FAILURES");
	return(Failures == 0 ? 0 : 1);
}
