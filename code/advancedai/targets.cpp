/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "advancedai/targets.h"

#include "_map.h"
#include "_rules.h"
#include "advancedai/airules.h"
#include "advancedai/knowledge.h"
#include "builtype.h"
#include "globals.h"
#include "house.h"
#include "rules.h"
#include "scenario.h"
#include "techno.h"
#include "techtype.h"
#include "waypoint.hh"

#include <algorithm>
#include <climits>
#include <map>

using AdvancedAIRules::Cells_Between;

namespace AdvancedAITargets
{

constexpr int BLAST = 4;				// The reach of a blast, in cells.
constexpr int GUARD = 12;				// A guard this near to a place defends it.
constexpr int LEAST_CROWD = 2500;		// Credits of units that are worth a shot.
constexpr int NOW = 2 * TICKS_PER_SECOND;	// A unit seen this lately is where it was seen.
constexpr int START_WAYPOINTS = 8;


// What the loss of an object is worth to its enemies, in credits.
static int Prize(SightingType const & sighting)
{
	if (!sighting.Is_Building()) {
		return(sighting.Worth());
	}
	BuildingTypeClass const & type = static_cast<BuildingTypeClass const &>(*sighting.Type);
	int const share = type.ToBuild == RTTI_BUILDINGTYPE ? 400 : type.ToBuild != RTTI_NONE || Rule->BuildTech.Is_In_List(&type) ? 200 : 100;
	return(type.IsWall ? 0 : type.Raw_Cost() * share / 100);
}


// What the house and its allies have near a place, in credits.
static int Friends_Near(HouseClass const & house, Cell const & cell, int radius)
{
	int worth = 0;
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass const & techno = *Technos[index];
		if (techno.IsActive && !techno.IsInLimbo && (techno.House == &house || house.Is_Ally(techno.House)) && Cells_Between(techno.Get_Cell(), cell) <= radius) {
			worth += techno.TClass->Raw_Cost();
		}
	}
	return(worth);
}


// The place with the most to hit around it. Only what the filter takes counts.
template<typename F>
static Cell Richest_Place(HouseClass const & house, KnowledgeClass const & knowledge, int least, F && is_wanted)
{
	Cell best_place = CELL_NONE;
	int best = least;
	for (SightingType const & center : knowledge.Sightings()) {
		if (!is_wanted(center)) {
			continue;
		}
		int prize = 0;
		for (SightingType const & sighting : knowledge.Sightings()) {
			if (is_wanted(sighting) && Cells_Between(sighting.Place, center.Place) <= BLAST) {
				prize += Prize(sighting);
			}
		}
		if (prize > best && Map.In_Local_Radar(center.Place) && Friends_Near(house, center.Place, BLAST + 1) * 3 < prize) {
			best = prize;
			best_place = center.Place;
		}
	}
	return(best_place);
}


// The known enemy structure with the lowest score, or CELL_NONE.
template<typename F>
static Cell Best_Structure(KnowledgeClass const & knowledge, F && score)
{
	Cell best_place = CELL_NONE;
	int best = INT_MAX;
	for (SightingType const & sighting : knowledge.Sightings()) {
		if (sighting.Is_Building() && Prize(sighting) > 0) {
			int const value = score(sighting.Place);
			if (value < best) {
				best = value;
				best_place = sighting.Place;
			}
		}
	}
	return(best_place);
}


static Cell Place_To_Reveal(HouseClass const & house, KnowledgeClass const & knowledge)
{
	Cell const known = Best_Structure(knowledge, [&](Cell const & cell) { return(knowledge.Looked_At(cell)); });
	if (known != CELL_NONE) {
		return(known);
	}
	Cell best_place = CELL_NONE;
	int oldest = INT_MAX;
	for (int index = 0; index < START_WAYPOINTS; index++) {
		Cell const start = Scen->Get_Waypoint_Cell(index);
		if (start != CELL_NONE && start != Cell(0, 0) && index != house.SpawnWaypoint && knowledge.Looked_At(start) < oldest) {
			oldest = knowledge.Looked_At(start);
			best_place = start;
		}
	}
	return(best_place);
}


Cell Place_To_Aim(HouseClass const & house, KnowledgeClass const & knowledge, AimType aim)
{
	auto const is_unit_there = [](SightingType const & sighting) {
		return(!sighting.Is_Building() && !sighting.Type->Is_Flyer() && sighting.IsPlaceKnown && Frame - sighting.SeenFrame <= NOW);
	};
	switch (aim) {
		case AimType::STRIKE:
			return(Richest_Place(house, knowledge, 0, [&](SightingType const & sighting) { return(sighting.Is_Building() || is_unit_there(sighting)); }));

		case AimType::UNITS:
			return(Richest_Place(house, knowledge, LEAST_CROWD, is_unit_there));

		case AimType::SOLDIERS:
			return(Richest_Place(house, knowledge, LEAST_CROWD / 4, [&](SightingType const & sighting) { return(sighting.Type->RTTI == RTTI_INFANTRYTYPE && is_unit_there(sighting)); }));

		case AimType::DROP: {
			Cell const place = Best_Structure(knowledge, [&](Cell const & cell) {
				int guards = 0;
				for (SightingType const & sighting : knowledge.Sightings()) {
					guards += sighting.Is_Armed() && sighting.IsPlaceKnown && Cells_Between(sighting.Place, cell) <= GUARD ? sighting.Worth() : 0;
				}
				return(guards);
			});
			return(place != CELL_NONE ? Map.Nearby_Location(place, SPEED_FOOT, -1, MZONE_NORMAL, false, Point2D(5, 5)) : CELL_NONE);
		}

		case AimType::REVEAL:
			return(Place_To_Reveal(house, knowledge));

		default:
			return(Best_Structure(knowledge, [&](Cell const & cell) { return(Cells_Between(cell, house.Base.PlacementCenter)); }));
	}
}


HouseClass * Main_Enemy(HouseClass const & house, KnowledgeClass const & knowledge, HouseClass * present)
{
	std::map<int, long long> scores;
	for (SightingType const & sighting : knowledge.Sightings()) {
		if (sighting.Is_Building()) {
			scores[sighting.Owner->HeapID] += Prize(sighting) * 100LL / (Cells_Between(sighting.Place, house.Base.PlacementCenter) + 30);
		}
	}
	int const now = present != NULL ? present->HeapID : HOUSE_NONE;
	int best = HOUSE_NONE;
	long long most = 0;
	for (auto const & [owner, score] : scores) {
		long long const value = owner == now ? score * 3 / 2 : score;
		if (value > most) {
			most = value;
			best = owner;
		}
	}
	return(best != HOUSE_NONE ? Houses[best] : NULL);
}

} // namespace AdvancedAITargets
