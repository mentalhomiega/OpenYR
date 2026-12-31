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

#include "advancedai/spies.h"

#include "_map.h"
#include "_rtti.h"
#include "_rules.h"
#include "advancedai/airules.h"
#include "advancedai/forces.h"
#include "advancedai/knowledge.h"
#include "advancedai/roles.h"
#include "autotest.h"
#include "building.h"
#include "builtype.h"
#include "cell.h"
#include "dbgprint.h"
#include "globals.h"
#include "house.h"
#include "houstype.h"
#include "infantry.h"
#include "infatype.h"
#include "rules.h"

#include <algorithm>

using AdvancedAIRules::Cells_Between;

// The time between two spies. Most of them do not come back.
constexpr int SPY_FRAMES = 4 * TICKS_PER_MINUTE;


// What a spy gains the house in a structure, 0 for nothing. What it has gained once it does not need again.
static int Gain_From(HouseClass const & house, BuildingTypeClass const & type)
{
	if (!type.IsSpyable) {
		return(0);
	}
	if (type.IsSpyEffectCustom) {
		return(3);
	}
	if (type.IsRadar) {
		return(0);
	}
	if (type.Power > 0) {
		return(1);
	}
	if (Rule->BuildTech.Is_In_List(&type)) {
		bool const has_it = type.AIBasePlanningSide == 0 ? house.IsSide0TechStolen : type.AIBasePlanningSide == 1 ? house.IsSide1TechStolen : house.IsSide2TechStolen;
		return(has_it ? 0 : 5);
	}
	if (type.SuperWeapon != SUPER_NONE) {
		return(5);
	}
	if (type.Capacity > 0) {
		return(3);
	}
	if (type.ToBuild == RTTI_UNITTYPE) {
		return(house.IsWarFactoryInfiltrated ? 0 : 6);
	}
	return(type.ToBuild == RTTI_INFANTRYTYPE && !house.IsBarracksInfiltrated ? 4 : 0);
}


TechnoTypeClass const * SpiesClass::Spy_To_Train(HouseClass & house) const
{
	constexpr int SPARE = 3000;			// Credits that have to be left.

	if (!HasTarget || Spy != 0 || Frame - LastFrame < SPY_FRAMES) {
		return(NULL);
	}
	InfantryTypeClass const * choice = NULL;
	for (int index = 0; index < InfantryTypes.Count(); index++) {
		InfantryTypeClass const & type = *InfantryTypes[index];
		if (type.IsAgent && !AdvancedAIRoles::Is_Fighter(type) && house.IQuantity.Value(type.HeapID) == 0 && type.Raw_Cost() + SPARE <= house.Available_Money() && (choice == NULL || type.Raw_Cost() < choice->Raw_Cost()) && house.Can_Build_By_The_Rules(type)) {
			choice = &type;
		}
	}
	return(choice);
}


void SpiesClass::Send_Out(HouseClass const & house, KnowledgeClass const & knowledge, int army_worth)
{
	constexpr int LARGE_ARMY = 15000;		// Credits. A smaller one misses the soldiers it could have instead of a spy.
	constexpr int DOGS = 8;
	constexpr int DOOR = 6;

	InfantryClass * spy = NULL;
	for (int index = 0; index < Infantry.Count(); index++) {
		InfantryClass & soldier = *Infantry[index];
		if (soldier.House == &house && soldier.IsActive && !soldier.IsInLimbo && soldier.Strength > 0 && soldier.Class->IsAgent && soldier.Team == NULL && !AdvancedAIRoles::Is_Fighter(*soldier.Class) && (spy == NULL || soldier.ID < spy->ID)) {
			spy = &soldier;
		}
	}
	if (Spy != 0 && (spy == NULL || static_cast<int>(spy->ID) != Spy)) {
		AUTOTEST_LOG("aireason %s has its spy no more, frame %d\n", house.Class->Name(), Frame);
		Spy = 0;
	}
	bool const is_known = std::any_of(knowledge.Sightings().begin(), knowledge.Sightings().end(), [&](SightingType const & sighting) { return(sighting.ID == Target); });
	if (Spy != 0 && is_known && (spy->CurrentMission == MISSION_CAPTURE || spy->MissionQueue == MISSION_CAPTURE)) {
		return;
	}

	Cell const from = spy != NULL ? spy->Get_Cell() : house.Base.PlacementCenter;
	int const zone = Map.Get_Cell_Zone(Map.Nearby_Location(from, SPEED_FOOT), MZONE_NORMAL, false);
	SightingType const * choice = NULL;
	int best = 0;
	for (SightingType const & sighting : knowledge.Sightings()) {
		int const gain = sighting.Is_Building() && sighting.IsPlaceKnown ? Gain_From(house, static_cast<BuildingTypeClass const &>(*sighting.Type)) : 0;
		if (gain == 0) {
			continue;
		}
		int dogs = 0;
		for (SightingType const & other : knowledge.Sightings()) {
			dogs += !other.Is_Building() && other.IsPlaceKnown && AdvancedAIRoles::Is_Biter(*other.Type) && Cells_Between(other.Place, sighting.Place) <= DOGS ? 1 : 0;
		}
		int const value = gain * 100000 / (Cells_Between(sighting.Place, from) + 40) / (1 + dogs);
		if (value <= best) {
			continue;
		}
		Cell const door = Map.Nearby_Location(sighting.Place, SPEED_FOOT, zone, MZONE_NORMAL);
		if (door != Cell(0, 0) && Cells_Between(door, sighting.Place) <= DOOR) {
			best = value;
			choice = &sighting;
		}
	}
	HasTarget = choice != NULL && army_worth >= LARGE_ARMY;
	BuildingClass * const building = choice != NULL ? AdvancedAIForces::Building_By_ID(choice->ID) : NULL;
	if (spy == NULL || building == NULL || building->IsInLimbo) {
		return;
	}
	if (Spy == 0) {
		LastFrame = Frame;
	}
	Spy = spy->ID;
	Target = choice->ID;
	spy->Clear_Navigation_List();
	spy->Assign_Mission(MISSION_CAPTURE);
	spy->Assign_Target(building);
	spy->Assign_Destination(building);
	AUTOTEST_LOG("aireason %s sends %s into %s at %d,%d, frame %d\n", house.Class->Name(), spy->Class->Name(), choice->Type->Name(), choice->Place.X, choice->Place.Y, Frame);
}
