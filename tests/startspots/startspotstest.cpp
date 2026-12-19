/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Pins how a match with more houses than numbered starts picks open ground, and how many start
// waypoints a map offers, with no engine and no game data.

#include <cstdio>
#include <vector>

#include "startspots.h"

namespace {

int Failures = 0;


void Check(bool condition, char const * what)
{
	std::printf("%-72s %s\n", what, condition ? "ok" : "FAILED");

	if (!condition) {
		Failures++;
	}
}

}


int main()
{
	Check(Start_Waypoint_Count(DEFAULT_START_WAYPOINTS) == 8, "a map that says nothing offers 8 start waypoints");
	Check(Start_Waypoint_Count(12) == 12 && Start_Waypoint_Count(16) == 16, "a map may declare 12 or 16");
	Check(Start_Waypoint_Count(99) == MAX_START_WAYPOINTS && Start_Waypoint_Count(0) == 1 && Start_Waypoint_Count(-3) == 1,
		"a declared count is kept within 1..16");

	std::vector<StartCandidate> const none;
	std::vector<StartCandidate> const held = {{0, 0, false}};

	Check(Pick_Start_Candidate(none, held, 8) == -1, "no candidates, no choice");

	{
		std::vector<StartCandidate> const spots = {{10, 0, false}, {40, 0, false}, {20, 0, false}};
		Check(Pick_Start_Candidate(spots, held, 8) == 1, "the candidate furthest from the held starts wins");
	}
	{
		std::vector<StartCandidate> const spots = {{3, 3, false}, {7, 0, false}};
		Check(Pick_Start_Candidate(spots, held, 8) == -1, "a candidate within the gap of a held start is never chosen");
	}
	{
		std::vector<StartCandidate> const spots = {{40, 0, false}, {20, 0, true}};
		Check(Pick_Start_Candidate(spots, held, 8) == 1, "ore beats distance");
	}
	{
		std::vector<StartCandidate> const spots = {{20, 0, false}, {0, 20, false}};
		Check(Pick_Start_Candidate(spots, held, 8) == 0, "equally far candidates go to the earlier one");
	}
	{
		std::vector<StartCandidate> const spots = {{5, 5, true}};
		Check(Pick_Start_Candidate(spots, none, 8) == 0, "with nothing held the first usable candidate is taken");
	}
	{
		// Spreading eight houses over a line of candidates never places two inside the gap and uses each cell once.
		std::vector<StartCandidate> spots;
		for (int x = 0; x < 100; x += 4) {
			spots.push_back({x, 0, false});
		}
		std::vector<StartCandidate> taken = {{0, 0, false}};
		bool ok = true;
		for (int house = 0; house < 8; house++) {
			int const pick = Pick_Start_Candidate(spots, taken, 8);
			ok = ok && pick >= 0;
			if (pick >= 0) {
				taken.push_back(spots[pick]);
			}
		}
		Check(ok && taken.size() == 9, "eight further houses all find ground on a long strip");
		bool apart = true;
		for (size_t a = 0; a < taken.size(); a++) {
			for (size_t b = a + 1; b < taken.size(); b++) {
				int const dx = taken[a].X - taken[b].X;
				apart = apart && (dx >= 8 || dx <= -8);
			}
		}
		Check(apart, "no two chosen starts lie inside the gap");
	}


	{
		SeatCounts const plain = Seat_Counts(8, 0, MAX_NETWORK_PLAYERS, 2, false);
		Check(plain.Total == 8 && plain.Extra == 0 && plain.ComputersMax == 6, "an eight-start map seats eight, six of them computers beside two people");
		SeatCounts const wide = Seat_Counts(8, 5, MAX_NETWORK_PLAYERS, 2, false);
		Check(wide.Total == 13 && wide.Extra == 5 && wide.ComputersMax == 11, "five added seats make thirteen");
		SeatCounts const most = Seat_Counts(8, 40, MAX_NETWORK_PLAYERS, 2, false);
		Check(most.Total == 16 && most.Extra == 8 && most.ExtraMax == 8 && most.ComputersMax == 14, "added seats stop at sixteen, two people and fourteen computers");
		SeatCounts const modded = Seat_Counts(8, 4, 8, 3, false);
		Check(modded.Total == 8 && modded.Extra == 0 && modded.ExtraMax == 0 && modded.ComputersMax == 5, "a mod that says 8 players keeps the match at 8");
		SeatCounts const small = Seat_Counts(4, 0, 8, 2, false);
		Check(small.Total == 4 && small.ComputersMax == 2 && small.ExtraMax == 4, "a four-start map seats four and may grow to the mod's 8");
		Check(Seat_Counts(-1, 0, 16, 2, false).Total == 8, "a map whose starts are unknown counts the default eight");
		Check(Seat_Counts(8, 3, 16, 2, true).ComputersMax == 0, "a humans-only mode seats no computer players");
		Check(Seat_Counts(8, -2, 16, 2, false).Extra == 0, "a negative ask adds nothing");
		Check(Open_Ground_Starts(8, 8) == 0 && Open_Ground_Starts(8, 11) == 3 && Open_Ground_Starts(0, 6) == 0, "open-ground starts are the players past the numbered ones");
	}
	{
		// The random map's size table: the original sizes up to 8 players, the same room each past them, and always inside the engine's map.
		Check(Random_Map_Side(2, false) == 50 && Random_Map_Side(2, true) == 100 && Random_Map_Side(8, false) == 135 && Random_Map_Side(8, true) == 175,
			"the 2 and 8 player sizes are the original ones");
		Check(Random_Map_Side(1, true) == 100 && Random_Map_Side(40, true) == Random_Map_Side(16, true), "a player count is kept within 2..16");
		bool grows = true;
		bool fits = true;
		bool room = true;
		for (int players = 3; players <= 16; players++) {
			grows = grows && Random_Map_Side(players, false) > Random_Map_Side(players - 1, false) && Random_Map_Side(players, true) > Random_Map_Side(players - 1, true);
			fits = fits && Random_Map_Fits(Random_Map_Side(players, true), Random_Map_Side(players, true));
			if (players > 8) {
				// Cells per player stay within 1% of what 8 players get.
				for (bool largest : {false, true}) {
					double const side = Random_Map_Side(players, largest);
					double const base = Random_Map_Side(8, largest);
					double const ratio = (side * side / players) / (base * base / 8);
					room = room && ratio > 0.99 && ratio < 1.01;
				}
			}
		}
		Check(grows, "each extra player makes the map larger");
		Check(fits, "the largest map of every player count fits the engine's 512 cell map");
		Check(room, "9 to 16 players each get the room an 8-player map gives");
		Check(!Random_Map_Fits(250, 250) && Random_Map_Fits(248, 248) && !Random_Map_Fits(0, 100), "the engine limit is width plus height 496");
		Check(Random_Map_Declared_Starts(8) == -1 && Random_Map_Declared_Starts(2) == -1 && Random_Map_Declared_Starts(9) == 9 && Random_Map_Declared_Starts(16) == 16 && Random_Map_Declared_Starts(30) == 16,
			"only a map past 8 players declares its start count");
	}
	return Failures == 0 ? 0 : 1;
}
