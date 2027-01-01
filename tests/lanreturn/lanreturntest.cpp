/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Pins how a LAN room is kept through its matches: who is expected back, what a machine answers about its own room and the
// ones it left, and what it hears during a match.

#include "lanreturn.h"

#include <cstdio>

using namespace LanReturn;

namespace {

int Failures = 0;


void Check(bool condition, char const * what)
{
	std::printf("%-76s %s\n", what, condition ? "ok" : "FAILED");
	if (!condition) {
		Failures++;
	}
}


std::vector<Seat> People(void)
{
	return(std::vector<Seat>{{"Ann", 1, 2, 0, 0, 3, false}, {"Bob", 4, 5, 0x808080u, 1, -1, false}, {"Cid", 0, 6, 0, -1, -1, true}});
}

}


int main(void)
{
	RoomClass room;
	Check(room.ID() == 0 && !room.Has_Match() && !room.Is_Host(), "no room at first");
	Check(!room.Answer(0, Word::OPEN) && !room.Answer(7, Word::OPEN), "a room nobody entered gets no answer");
	Check(room.Leave() == 0, "no room to leave");

	room.Enter(7);
	Check(!room.Has_Match(), "a room before its first match has none to come back from");
	room.Start_Match("Ann", People());
	Check(room.Has_Match() && room.Is_Host() && room.People() == People(), "a match keeps everybody's seat");
	Check(room.Answer(7, Word::PLAYING) == Word::PLAYING, "the room's own match answers for it");

	room.Hear(8, "Bob", Word::LEFT);
	room.Hear(7, "Bob", Word::PLAYING);
	room.Hear(7, "Ann", Word::LEFT);
	Check(room.People() == People(), "another room, another word and the player's own name change nothing");
	room.Hear(7, "Bob", Word::LEFT);
	Check(room.People().size() == 2 && room.People()[1].Name == "Cid", "a player who left during the match is not expected");
	Check(!room.Is_Host_Gone(), "the host is still there");

	room.End_Match();
	Check(!room.Has_Match() && room.ID() == 7, "the room stays after the match is over");
	room.Enter(7);
	room.Start_Match("Ann", People());
	Check(room.People().size() == 3 && room.ID() == 7, "the next match starts from the same room");

	room.Remove("Bob");
	Check(room.Is_Removed("Bob") && !room.Is_Removed("Cid"), "the host's removal is kept");
	Check(room.Leave() == 7 && room.ID() == 0 && !room.Has_Match() && !room.Is_Removed("Bob"), "leaving forgets the room");
	Check(room.Answer(7, Word::OPEN) == Word::LEFT, "a room left is answered for as left");

	RoomClass guest;
	guest.Enter(9);
	guest.Start_Match("Bob", People());
	Check(!guest.Is_Host(), "a guest is not the host");
	guest.Hear(9, "Bob", Word::LEFT);
	Check(guest.Is_Host_Gone() && guest.Has_Match(), "a guest learns that the host is gone");
	guest.Enter(10);
	Check(guest.ID() == 10 && !guest.Is_Host_Gone() && guest.Answer(9, Word::OPEN) == Word::LEFT, "another room takes the place of the first");
	guest.Enter(9);
	Check(guest.Answer(9, Word::WAITING) == Word::WAITING, "a room entered again is not left");

	Check(Is_Word(1) && Is_Word(4) && !Is_Word(0) && !Is_Word(5) && !Is_Word(-1), "only the four words are words");

	std::printf("%d failure(s)\n", Failures);
	return(Failures == 0 ? 0 : 1);
}
