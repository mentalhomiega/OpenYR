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
		LanSeatCounts const plain = Lan_Seat_Counts(8, 0, MAX_NETWORK_PLAYERS, 2, false);
		Check(plain.Total == 8 && plain.Extra == 0 && plain.ComputersMax == 6, "an eight-start map seats eight, six of them computers beside two people");
		LanSeatCounts const wide = Lan_Seat_Counts(8, 5, MAX_NETWORK_PLAYERS, 2, false);
		Check(wide.Total == 13 && wide.Extra == 5 && wide.ComputersMax == 11, "five added seats make thirteen");
		LanSeatCounts const most = Lan_Seat_Counts(8, 40, MAX_NETWORK_PLAYERS, 2, false);
		Check(most.Total == 16 && most.Extra == 8 && most.ExtraMax == 8 && most.ComputersMax == 14, "added seats stop at sixteen, two people and fourteen computers");
		LanSeatCounts const modded = Lan_Seat_Counts(8, 4, 8, 3, false);
		Check(modded.Total == 8 && modded.Extra == 0 && modded.ExtraMax == 0 && modded.ComputersMax == 5, "a mod that says 8 players keeps the match at 8");
		LanSeatCounts const small = Lan_Seat_Counts(4, 0, 8, 2, false);
		Check(small.Total == 4 && small.ComputersMax == 2 && small.ExtraMax == 4, "a four-start map seats four and may grow to the mod's 8");
		Check(Lan_Seat_Counts(-1, 0, 16, 2, false).Total == 8, "a map whose starts are unknown counts the default eight");
		Check(Lan_Seat_Counts(8, 3, 16, 2, true).ComputersMax == 0, "a humans-only mode seats no computer players");
		Check(Lan_Seat_Counts(8, -2, 16, 2, false).Extra == 0, "a negative ask adds nothing");
		Check(Open_Ground_Starts(8, 8) == 0 && Open_Ground_Starts(8, 11) == 3 && Open_Ground_Starts(0, 6) == 0, "open-ground starts are the players past the numbered ones");
	}
	return Failures == 0 ? 0 : 1;
}
