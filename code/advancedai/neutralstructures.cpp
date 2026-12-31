/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * Follows ideas of the Advanced AI by Rampastring in Vinifera (GPL-3.0-or-later).
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "advancedai/neutralstructures.h"

#include "_map.h"
#include "advancedai/airules.h"
#include "advancedai/forces.h"
#include "advancedai/knowledge.h"
#include "autotest.h"
#include "building.h"
#include "builtype.h"
#include "cell.h"
#include "dbgprint.h"
#include "foot.h"
#include "globals.h"
#include "house.h"
#include "houstype.h"

#include <algorithm>

using AdvancedAIRules::Cells_Between;

// How long a structure is left alone after an engineer did not reach it.
constexpr int TRY_AGAIN = 4 * TICKS_PER_MINUTE;


// Whether a known armed enemy may stop an engineer at a place.
static bool Is_Watched(KnowledgeClass const & knowledge, Cell const & cell)
{
	constexpr int CLOSE_BY = 10;
	constexpr int LATELY = 30 * TICKS_PER_SECOND;
	return(std::any_of(knowledge.Sightings().begin(), knowledge.Sightings().end(), [&](SightingType const & sighting) {
		return(sighting.Is_Armed() && sighting.IsPlaceKnown && (sighting.Is_Building() || Frame - sighting.SeenFrame <= LATELY) && Cells_Between(sighting.Place, cell) <= CLOSE_BY);
	}));
}


bool NeutralStructuresClass::Is_Under_Way(int engineer) const
{
	return(std::any_of(Trips.begin(), Trips.end(), [&](TripType const & trip) { return(trip.Engineer == engineer); }));
}


// What a structure is worth to the house: those that make money the most, and the nearer ones more. 0 when it cannot or should not have it.
// Its place has to have been looked at once. Whether it still stands and is neutral is read as it is now, which a person sees only while
// looking there.
int NeutralStructuresClass::Value_Of(HouseClass const & house, KnowledgeClass const & knowledge, BuildingClass const & building) const
{
	constexpr int FAR_OFF = 60;
	constexpr int FAR_WITHOUT_MONEY = 35;

	BuildingTypeClass const & type = *building.Class;
	if (!building.IsActive || building.IsInLimbo || building.Strength <= 0 || !building.House->Class->IsMultiplayPassive || !type.IsCaptureable || !type.IsNeedsEngineer
		|| building.Engineer_Rule() != EngineerRules::RuleType::CAPTURE) {
		return(0);
	}
	Cell const place = building.Get_Cell();
	bool const has_failed = std::any_of(Failed.begin(), Failed.end(), [&](FailureType const & failure) { return(failure.Building == building.ID); });
	if (has_failed || knowledge.Looked_At(place) < 0 || Is_Watched(knowledge, place)) {
		return(0);
	}
	bool const makes_money = type.ProduceCashAmount > 0 || type.ProduceCashStartup > 0;
	int const distance = Cells_Between(place, house.Base.PlacementCenter);
	// On the enemies' side of the map an engineer rarely arrives.
	if (std::any_of(knowledge.Sightings().begin(), knowledge.Sightings().end(), [&](SightingType const & sighting) { return(sighting.Is_Building() && Cells_Between(sighting.Place, place) < distance); })) {
		return(0);
	}
	return(distance <= (makes_money ? FAR_OFF : FAR_WITHOUT_MONEY) ? (makes_money ? 3000 : 1000) / (distance + 20) : 0);
}


// Sends an engineer into a structure. One that just left its barracks may get another order from the game, so this is repeated as needed.
static void Order_Capture(FootClass & engineer, BuildingClass & building)
{
	if (engineer.CurrentMission == MISSION_CAPTURE || engineer.MissionQueue == MISSION_CAPTURE) {
		return;
	}
	engineer.Clear_Navigation_List();
	engineer.Assign_Mission(MISSION_CAPTURE);
	engineer.Assign_Target(&building);
	engineer.Assign_Destination(&building);
}


void NeutralStructuresClass::Take(HouseClass const & house, KnowledgeClass const & knowledge, std::vector<FootClass *> const & free)
{
	constexpr int MOST_TRIPS = 2;
	constexpr int TRIP_FRAMES = 3 * TICKS_PER_MINUTE;

	std::erase_if(Trips, [&](TripType const & trip) {
		BuildingClass * const building = AdvancedAIForces::Building_By_ID(trip.Building);
		if (building != NULL && building->House == &house) {
			AUTOTEST_LOG("aireason %s has taken %s at %d,%d, frame %d\n", house.Class->Name(), building->Class->Name(), building->Get_Cell().X, building->Get_Cell().Y, Frame);
			return(true);
		}
		TechnoClass * const engineer = AdvancedAIForces::Techno_By_ID(trip.Engineer);
		bool const is_on = engineer != NULL && AdvancedAIForces::Takes_Orders(house, *engineer) && building != NULL && building->House->Class->IsMultiplayPassive && Frame - trip.StartFrame <= TRIP_FRAMES && !Is_Watched(knowledge, building->Get_Cell());
		if (is_on) {
			Order_Capture(static_cast<FootClass &>(*engineer), *building);
		} else {
			Failed.push_back({trip.Building, Frame});
		}
		return(!is_on);
	});

	std::erase_if(Failed, [](FailureType const & failure) { return(Frame - failure.Frame >= TRY_AGAIN); });

	IsEngineerWanted = false;
	if (static_cast<int>(Trips.size()) >= MOST_TRIPS) {
		return;
	}
	BuildingClass * choice = NULL;
	int best = 0;
	int const zone = Map.Get_Cell_Zone(Map.Nearby_Location(house.Base.PlacementCenter, SPEED_FOOT), MZONE_NORMAL, false);
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass & building = *Buildings[index];
		int const value = Value_Of(house, knowledge, building);
		if (value <= best || std::any_of(Trips.begin(), Trips.end(), [&](TripType const & trip) { return(trip.Building == building.ID); })) {
			continue;
		}
		constexpr int DOOR = 5;
		Cell const door = Map.Nearby_Location(building.Get_Cell(), SPEED_FOOT, zone, MZONE_NORMAL);
		if (door != Cell(0, 0) && Cells_Between(door, building.Get_Cell()) <= DOOR) {
			best = value;
			choice = &building;
		}
	}
	if (choice == NULL) {
		return;
	}
	if (free.empty()) {
		IsEngineerWanted = true;
		return;
	}
	Cell const place = choice->Get_Cell();
	FootClass & engineer = **std::min_element(free.begin(), free.end(), [&](FootClass const * left, FootClass const * right) { return(Cells_Between(left->Get_Cell(), place) < Cells_Between(right->Get_Cell(), place)); });
	Order_Capture(engineer, *choice);
	Trips.push_back({static_cast<int>(engineer.ID), static_cast<int>(choice->ID), Frame});
	AUTOTEST_LOG("aireason %s sends an engineer to take %s at %d,%d, frame %d\n", house.Class->Name(), choice->Class->Name(), place.X, place.Y, Frame);
}
