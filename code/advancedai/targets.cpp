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
#include "advancedai/roles.h"
#include "building.h"
#include "builtype.h"
#include "globals.h"
#include "house.h"
#include "rules.h"
#include "scenario.h"
#include "suprtype.h"
#include "techno.h"
#include "techtype.h"
#include "waypoint.hh"

#include <algorithm>
#include <climits>
#include <map>
#include <vector>

using AdvancedAIRules::Cells_Between;

namespace AdvancedAITargets
{

constexpr int BLAST = 4;				// The reach of a blast, in cells.
constexpr int GUARD = 12;				// A guard this near to a place defends it.
constexpr int LEAST_CROWD = 2500;		// Credits of units that are worth a shot.
constexpr int CURTAIN = 1;				// The reach of an Iron Curtain, in cells.
constexpr int LEAST_COVERED = 1700;		// Credits of vehicles that are worth it. In a fight they rarely stand closer than two or three together.
constexpr int FIGHT = 12;				// A target this near is being fought, and not only headed for.
constexpr int NOW = 2 * TICKS_PER_SECOND;	// A unit seen this lately is where it was seen.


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
	for (int index = 0; index < Start_Waypoint_Limit(); index++) {
		Cell const start = Scen->Get_Waypoint_Cell(index);
		if (start != CELL_NONE && index != house.SpawnWaypoint && knowledge.Looked_At(start) < oldest) {
			oldest = knowledge.Looked_At(start);
			best_place = start;
		}
	}
	return(best_place);
}


// The place among the house's own vehicles in a fight that covers the most of them. Soldiers do not survive the curtain, so they count against it.
static Cell Place_To_Shield(HouseClass const & house)
{
	std::vector<TechnoClass const *> fighters;
	std::vector<TechnoClass const *> soldiers;
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass const & techno = *Technos[index];
		if (!techno.IsActive || techno.IsInLimbo || (techno.House != &house && !house.Is_Ally(techno.House))) {
			continue;
		}
		if (techno.RTTI == RTTI_INFANTRY) {
			soldiers.push_back(&techno);
		} else if (techno.RTTI == RTTI_UNIT && techno.House == &house && techno.TarCom != NULL && !techno.Is_Iron_Curtained() && AdvancedAIRoles::Is_Fighter(*techno.TClass)
			&& Cells_Between(techno.Get_Cell(), techno.TarCom->Center_Coord().As_Cell()) <= FIGHT) {
			fighters.push_back(&techno);
		}
	}
	auto const worth_around = [](std::vector<TechnoClass const *> const & group, Cell const & cell) {
		int worth = 0;
		for (TechnoClass const * member : group) {
			worth += Cells_Between(member->Get_Cell(), cell) <= CURTAIN ? member->TClass->Raw_Cost() : 0;
		}
		return(worth);
	};
	Cell best_place = CELL_NONE;
	int best = LEAST_COVERED;
	for (TechnoClass const * fighter : fighters) {
		Cell const place = fighter->Get_Cell();
		int const worth = worth_around(fighters, place) - 2 * worth_around(soldiers, place);
		if (worth > best) {
			best = worth;
			best_place = place;
		}
	}
	return(best_place);
}


Cell Place_To_Support(HouseClass const & house, SuperWeaponTypeClass const & power, int reach, bool takes_infantry, bool takes_units)
{
	std::vector<std::pair<Cell, int>> fighters;
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass const & techno = *Technos[index];
		bool const is_taken = techno.RTTI == RTTI_INFANTRY ? takes_infantry : techno.RTTI == RTTI_UNIT && takes_units;
		if (is_taken && techno.House == &house && techno.IsActive && !techno.IsInLimbo && techno.TarCom != NULL && AdvancedAIRoles::Is_Fighter(*techno.TClass)
			&& Cells_Between(techno.Get_Cell(), techno.TarCom->Center_Coord().As_Cell()) <= FIGHT) {
			fighters.emplace_back(techno.Get_Cell(), techno.TClass->Raw_Cost());
		}
	}
	Cell best_place = CELL_NONE;
	int best = std::max(LEAST_COVERED, 1000 * std::min(reach, 5));
	for (auto const & [place, price] : fighters) {
		int worth = 0;
		for (auto const & [other, value] : fighters) {
			worth += Cells_Between(other, place) <= reach ? value : 0;
		}
		if (worth > best && power.Can_Fire_At(&house, place, NULL)) {
			best = worth;
			best_place = place;
		}
	}
	return(best_place);
}


// The structures enemies are at: the most expensive ones around a damaged one that makes things or that others depend on.
static Cell Place_At_Home(HouseClass const & house, KnowledgeClass const & knowledge)
{
	constexpr int DAMAGED = 60;
	constexpr int LEAST_PRICE = 1500;
	constexpr int LEAST_ENEMIES = 3000;
	constexpr int CLOSE_BY = 9;

	Cell best_place = CELL_NONE;
	int best = LEAST_PRICE - 1;
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass const & building = *Buildings[index];
		if (building.House != &house || !building.IsActive || building.IsInLimbo || building.Is_Iron_Curtained() || building.Class->Raw_Cost() <= best || building.Strength * 100 > building.Class->MaxStrength * DAMAGED || building.Class->IsBaseDefense) {
			continue;
		}
		Cell const place = building.Center_Coord().As_Cell();
		int enemies = 0;
		for (SightingType const & sighting : knowledge.Sightings()) {
			enemies += !sighting.Is_Building() && sighting.Is_Armed() && sighting.IsPlaceKnown && Frame - sighting.SeenFrame <= NOW && Cells_Between(sighting.Place, place) <= CLOSE_BY ? sighting.Worth() : 0;
		}
		if (enemies >= LEAST_ENEMIES) {
			best = building.Class->Raw_Cost();
			best_place = place;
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

		case AimType::HOME:
			return(Place_At_Home(house, knowledge));

		case AimType::SHIELD:
			return(Place_To_Shield(house));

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
