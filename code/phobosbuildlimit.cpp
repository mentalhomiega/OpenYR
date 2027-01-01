/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-only
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
// Parts adapted from Phobos (https://github.com/Phobos-developers/Phobos), src/Ext/House/Body.cpp, GPL-3.0-only.

#include "always.h"

#include "phobosbuildlimit.h"

#include "_map.h"
#include "_rules.h"
#include "autotest.h"
#include "building.h"
#include "builtype.h"
#include "factory.h"
#include "globals.h"
#include "house.h"
#include "map.h"
#include "phobosbuilding.h"
#include "phobostechno.h"
#include "rules.h"
#include "techno.h"
#include "techtype.h"

#include <algorithm>


// How many of the type the house has, with the one under construction. An upgrade counts once for every slot that holds it.
static int Owned_Of_Type(HouseClass const & house, TechnoTypeClass const & type)
{
	int const id = type.Fetch_Heap_ID();
	switch ((RTTIType)type.RTTI) {
		case RTTI_UNITTYPE: return(house.UQuantity.Value(id));
		case RTTI_INFANTRYTYPE: return(house.IQuantity.Value(id));
		case RTTI_AIRCRAFTTYPE: return(house.AQuantity.Value(id));
		case RTTI_BUILDINGTYPE: break;
		default: return(0);
	}
	BuildingTypeClass const & structure = static_cast<BuildingTypeClass const &>(type);
	if (structure.PowersUpBuilding.empty() && structure.PhobosKeys.UpgradedBuildings.Count() == 0) {
		return(house.BQuantity.Value(id));
	}
	int count = 0;
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass const & building = *Buildings[index];
		if (building.House == &house && !building.IsInLimbo) {
			count += (int)std::count(std::begin(building.Upgrades), std::end(building.Upgrades), &structure);
		}
	}
	return(count);
}


// How many of the type wait in the queue behind the one under construction.
static int Queued_Of_Type(HouseClass const & house, TechnoTypeClass const & type)
{
	FactoryClass * const factory = house.Fetch_Factory(type.RTTI, type.Fetch_Heap_ID());
	if (factory == NULL) {
		return(0);
	}
	TechnoClass const * const object = factory->Get_Object();
	return(factory->Total(&type) - (object != NULL && object->TClass == &type ? 1 : 0));
}


PhobosRules::BuildGroupResult Build_Group_Result(HouseClass const & house, TechnoTypeClass const & type, bool counts_queue)
{
	PhobosTechnoKeys const & keys = *type.TechnoKeys;
	if (keys.BuildGroupTypes.Count() == 0 || keys.BuildGroupLimits.empty()) {
		return(PhobosRules::BuildGroupResult());
	}

	std::vector<int> limits = keys.BuildGroupLimits;
	for (int index = 0; index < keys.BuildGroupExtraTypes.Count() && index < (int)keys.BuildGroupExtraLimits.size(); index++) {
		int const maximum = index < (int)keys.BuildGroupExtraCounts.size() ? keys.BuildGroupExtraCounts[index] : 0;
		PhobosRules::Raise_Build_Limits(limits, Owned_Of_Type(house, *keys.BuildGroupExtraTypes[index]), maximum,
			keys.BuildGroupExtraLimits[index], keys.BuildGroupExtraMaximum);
	}

	std::vector<PhobosRules::BuildGroupMember> members;
	for (int index = 0; index < keys.BuildGroupTypes.Count(); index++) {
		TechnoTypeClass const & member = *keys.BuildGroupTypes[index];
		int const factor = member.TechnoKeys->BuildGroupFactor;
		members.push_back({Owned_Of_Type(house, member) * factor, counts_queue ? Queued_Of_Type(house, member) * factor : 0, &member == &type});
	}
	return(PhobosRules::Build_Group(members, limits, keys.BuildGroupFactor,
		keys.IsBuildGroupAnyMatch.value_or(Rule->TechnoKeys->IsBuildGroupAnyMatch),
		keys.IsBuildGroupQueueMatch.value_or(Rule->TechnoKeys->IsBuildGroupQueueMatch)));
}


void Build_Group_AI(HouseClass & house)
{
	FactoryClass * const factories[] = {house.InfantryFactory, house.UnitFactory, house.ShipFactory, house.AircraftFactory, house.BuildingFactory, house.DefenseFactory};
	for (FactoryClass * const factory : factories) {
		if (factory == NULL) {
			continue;
		}
		for (int index = factory->Queued_Count() - 1; index >= 0; index--) {
			if (index >= factory->Queued_Count()) {
				continue;
			}
			TechnoTypeClass const & type = *factory->Queued_Type(index);
			int removed = Build_Group_Result(house, type).Removed;
			while (removed != 0 && factory->Remove_From_Queue(&type)) {
				removed--;
				AUTOTEST_LOG("build group of %s takes an order out of the queue\n", type.Name());
				if (&house == PlayerPtr) {
					Map.Flag_Strips_To_Redraw();
				}
			}
		}
	}
}
