/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/


#include "startspots.h"

#include <algorithm>
#include <cstdlib>


int Start_Waypoint_Count(int declared)
{
	return(std::clamp(declared, 1, static_cast<int>(MAX_START_WAYPOINTS)));
}


int Pick_Start_Candidate(std::vector<StartCandidate> const & candidates, std::vector<StartCandidate> const & held, int min_gap)
{
	int best = -1;
	bool best_ore = false;
	long long best_distance = -1;

	for (size_t index = 0; index < candidates.size(); index++) {
		StartCandidate const & spot = candidates[index];

		bool crowded = false;
		long long nearest = -1;
		for (StartCandidate const & other : held) {
			int const dx = std::abs(spot.X - other.X);
			int const dy = std::abs(spot.Y - other.Y);
			crowded = crowded || std::max(dx, dy) < min_gap;
			long long const distance = static_cast<long long>(dx) * dx + static_cast<long long>(dy) * dy;
			nearest = nearest < 0 ? distance : std::min(nearest, distance);
		}
		if (crowded) {
			continue;
		}
		if (nearest < 0) {
			nearest = 0;
		}

		bool const better = best < 0 || (spot.Ore && !best_ore) || (spot.Ore == best_ore && nearest > best_distance);
		if (better) {
			best = static_cast<int>(index);
			best_ore = spot.Ore;
			best_distance = nearest;
		}
	}
	return(best);
}


SeatCounts Seat_Counts(int numbered_starts, int extra_asked, int rules_players, int people, bool humans_only)
{
	SeatCounts counts;
	int const limit = std::clamp(rules_players, 1, static_cast<int>(MAX_MATCH_HOUSES));
	int const starts = numbered_starts >= 0 ? numbered_starts : DEFAULT_START_WAYPOINTS;

	counts.ExtraMax = std::max(0, limit - starts);
	counts.Extra = std::clamp(extra_asked, 0, counts.ExtraMax);
	counts.Total = std::min(limit, starts + counts.Extra);
	counts.HumansOnly = humans_only;
	counts.ComputersMax = humans_only ? 0 : std::max(0, counts.Total - people);
	return(counts);
}


int Open_Ground_Starts(int numbered_starts, int playing)
{
	return(numbered_starts > 0 && playing > numbered_starts ? playing - numbered_starts : 0);
}


int Random_Map_Side(int players, bool largest)
{
	// The original sizes by player count, 2 to 8, then the 8-player side times the square root of players / 8, rounded.
	static const int _min[] = {50, 65, 75, 85, 100, 120, 135, 143, 151, 158, 165, 172, 179, 185, 191};
	static const int _max[] = {100, 115, 128, 140, 160, 170, 175, 186, 196, 205, 214, 223, 232, 240, 247};

	int const index = std::clamp(players, 2, static_cast<int>(RANDOM_MAP_MAX_PLAYERS)) - 2;
	return(largest ? _max[index] : _min[index]);
}


bool Random_Map_Fits(int width, int height)
{
	return(width > 0 && height > 0 && width + height <= RANDOM_MAP_MAX_SIDE_SUM);
}


int Random_Map_Declared_Starts(int players)
{
	return(players > DEFAULT_START_WAYPOINTS ? std::min(players, static_cast<int>(MAX_START_WAYPOINTS)) : -1);
}