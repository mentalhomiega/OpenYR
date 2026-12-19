/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/


#pragma once

#include <vector>

#include "playerlimits.h"

// A cell where a house could start, and whether ore lies within reach of it.
struct StartCandidate
{
	int X = 0;
	int Y = 0;
	bool Ore = false;
};

// How many numbered start waypoints a map offers, from the [Basic] StartWaypoints value it wrote
// (or DEFAULT_START_WAYPOINTS when it wrote none): 1 up to MAX_START_WAYPOINTS.
int Start_Waypoint_Count(int declared);

// The cells (x, y) that houses already hold. Chooses among candidates for the next house the one
// furthest from them, preferring ore. A candidate within min_gap cells (the larger of the two axes) of a held cell is
// never chosen. Ties go to the earlier candidate, so every machine reaches the same choice.
// Returns an index into candidates, or -1 when none is left.
int Pick_Start_Candidate(std::vector<StartCandidate> const & candidates, std::vector<StartCandidate> const & held, int min_gap);

// The seats of a LAN game or a CnCNet room, which a host may widen past the map's numbered starts. A seat past them starts on open ground.
struct SeatCounts
{
	int Total = 0;			// People and computer players the match may hold.
	int Extra = 0;			// Seats added past the numbered starts, as the host asked, kept within what the limit allows.
	int ExtraMax = 0;		// The most seats the host may add.
	int ComputersMax = 0;	// The computer players the host may seat beside the people.
};

// numbered_starts is the map's count, or -1 when it is not known. rules_players is the Rules/Session MaxPlayers limit
// a mod or map may lower, and people the players now in the room. A mod's limit caps people and computer players together.
SeatCounts Seat_Counts(int numbered_starts, int extra_asked, int rules_players, int people, bool humans_only);

// How many of the playing houses start on open ground, which is none unless more play than the map has starts.
int Open_Ground_Starts(int numbered_starts, int playing);
