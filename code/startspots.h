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
	bool HumansOnly = false;	// The mode takes no computer players.
};

// numbered_starts is the map's count, or -1 when it is not known. rules_players is the Rules/Session MaxPlayers limit
// a mod or map may lower, and people the players now in the room. A mod's limit caps people and computer players together.
SeatCounts Seat_Counts(int numbered_starts, int extra_asked, int rules_players, int people, bool humans_only);

// How many of the playing houses start on open ground, which is none unless more play than the map has starts.
int Open_Ground_Starts(int numbered_starts, int playing);

// The random map generator's size limits. A map's cells are indexed X + Y * 512, and the playfield's furthest
// cell reaches X = Y = (width + height) - 1 once the generator's border (4 cells across, 12 down) is counted, so
// the width plus the height of the local area may not pass this.
#define	RANDOM_MAP_MAX_SIDE_SUM			496

// The most players a random map holds.
#define	RANDOM_MAP_MAX_PLAYERS			MAX_START_WAYPOINTS

// A side of a random map's local area for this many players, the smallest or the largest the width and height
// settings give. Up to 8 players these are the original table; past 8 each player gets the room an 8-player map
// gives, so the side grows with the square root of the player count. players is kept within 2..16.
int Random_Map_Side(int players, bool largest);

// Does a local area of this size fit the engine's map?
bool Random_Map_Fits(int width, int height);

// The value a random map writes as [Basic] StartWaypoints: -1 (write nothing) up to 8 players, which is the default, else the player count.
int Random_Map_Declared_Starts(int players);