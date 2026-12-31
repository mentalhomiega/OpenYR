/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * Follows ideas of the Advanced AI by Rampastring in Vinifera (GPL-3.0-or-later).
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "builtype.h"
#include "typelist.h"
#include "vector.h"

#include <vector>

class HouseClass;
class TechnoTypeClass;


// What stands between the advanced computer player and an object it cannot build yet.
namespace AdvancedAIBuildSteps
{

// What the house has standing or under way.
struct HoldingsType {
	DynamicVectorClass<BuildingTypeClass const *> Owned;
	std::vector<int> InProduction;		// Structure types the yards work on.
	int Defenses = 0;

	int Count(TypeList<BuildingTypeClass const *> const & list) const
	{
		int count = 0;
		for (int index = 0; index < Owned.Count(); index++) {
			count += list.Is_In_List(Owned[index]) ? 1 : 0;
		}
		return(count);
	}

	bool Has(BuildingTypeClass const & type) const {return(Owned.ID(&type) >= 0);}
};

HoldingsType Holdings(HouseClass const & house);

// The structure to start now for the prerequisites of a type, NULL when none is missing or the house cannot have it. A prerequisite counts
// even when the rules leave it out of AIBuildThis.
BuildingTypeClass const * Missing_Step_To(HouseClass const & house, TechnoTypeClass const & wanted, HoldingsType const & holdings, int depth = 0);

// The structure to start now on the way to a wanted one: the wanted one itself, or a missing prerequisite of it.
BuildingTypeClass const * First_Step_To(HouseClass const & house, BuildingTypeClass const * wanted, HoldingsType const & holdings);

} // namespace AdvancedAIBuildSteps
