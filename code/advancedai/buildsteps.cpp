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

#include "advancedai/buildsteps.h"

#include "_rules.h"
#include "building.h"
#include "factory.h"
#include "globals.h"
#include "house.h"
#include "rules.h"

#include <algorithm>

namespace AdvancedAIBuildSteps
{

HoldingsType Holdings(HouseClass const & house)
{
	HoldingsType holdings;
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass const & building = *Buildings[index];
		if (building.House != &house || !building.IsActive || building.Strength <= 0) {
			continue;
		}
		if (building.IsInLimbo) {
			continue;
		}
		holdings.Owned.Add(building.Class);
		for (int level = 0; level < building.UpgradeLevel; level++) {
			if (building.Upgrades[level] != NULL) {
				holdings.Owned.Add(building.Upgrades[level]);
			}
		}
		holdings.Defenses += building.Class->IsBaseDefense ? 1 : 0;
		if (building.Factory != NULL && building.Class->ToBuild == RTTI_BUILDINGTYPE && building.Factory->Get_Object() != NULL) {
			holdings.InProduction.push_back(building.Factory->Get_Object()->TClass->Fetch_Heap_ID());
		}
	}
	return(holdings);
}


BuildingTypeClass const * Missing_Step_To(HouseClass const & house, TechnoTypeClass const & wanted, HoldingsType const & holdings, int depth)
{
	constexpr int MAX_DEPTH = 4;
	for (int index = 0; index < wanted.Prerequisite.Count(); index++) {
		int const entry = wanted.Prerequisite[index];
		TypeList<int> const * const group = entry < 0 ? Rule->Prerequisite_Group_Buildings(entry) : NULL;
		std::vector<BuildingTypeClass const *> choices;
		for (int member = 0; member < (group != NULL ? group->Count() : 1); member++) {
			int const type = group != NULL ? (*group)[member] : entry;
			if (type >= 0 && type < BuildingTypes.Count()) {
				choices.push_back(BuildingTypes[type]);
			}
		}
		if (std::any_of(choices.begin(), choices.end(), [&](BuildingTypeClass const * type) { return(holdings.Has(*type)); })) {
			continue;
		}
		BuildingTypeClass const * cheapest = NULL;
		for (BuildingTypeClass const * type : choices) {
			if (!house.Is_Acted_Candidate(type)) {
				continue;
			}
			BuildingTypeClass const * step = type;
			if (!house.Can_Build_By_The_Rules(*type)) {
				step = depth < MAX_DEPTH ? Missing_Step_To(house, *type, holdings, depth + 1) : NULL;
			}
			if (step != NULL && (cheapest == NULL || step->Raw_Cost() < cheapest->Raw_Cost())) {
				cheapest = step;
			}
		}
		return(cheapest);
	}
	return(NULL);
}


BuildingTypeClass const * First_Step_To(HouseClass const & house, BuildingTypeClass const * wanted, HoldingsType const & holdings)
{
	return(wanted == NULL || house.Can_Build_By_The_Rules(*wanted) ? wanted : Missing_Step_To(house, *wanted, holdings));
}

} // namespace AdvancedAIBuildSteps
