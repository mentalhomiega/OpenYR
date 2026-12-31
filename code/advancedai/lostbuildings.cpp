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

#include "advancedai/lostbuildings.h"

#include "_rules.h"
#include "advancedai/airules.h"
#include "advancedai/knowledge.h"
#include "advancedai/roles.h"
#include "building.h"
#include "builtype.h"
#include "globals.h"
#include "house.h"
#include "infatype.h"
#include "rules.h"
#include "techno.h"
#include "techtype.h"

#include <algorithm>
#include <climits>

using AdvancedAIRules::Cells_Between;


// How far a cell is from the nearest cell a structure stands on.
static int Cells_To(BuildingClass const & building, Cell const & cell)
{
	Cell const corner = building.Get_Cell();
	int const x = std::clamp(static_cast<int>(cell.X), static_cast<int>(corner.X), corner.X + building.Class->Width() - 1);
	int const y = std::clamp(static_cast<int>(cell.Y), static_cast<int>(corner.Y), corner.Y + building.Class->Height() - 1);
	return(Cells_Between(cell.X, cell.Y, x, y));
}


// The strength a soldier or defense of the house can take off an enemy before so many frames have passed, in hundredths.
static long long Harm_In_Time(TechnoClass const & guard, SightingType const & enemy, int frames)
{
	TechnoTypeClass const & type = *guard.TClass;
	int const speed = guard.RTTI == RTTI_BUILDING ? 0 : static_cast<int>(type.MaxSpeed);
	int const distance = Cells_Between(guard.Get_Cell(), enemy.Place);
	if (AdvancedAIRoles::Is_Biter(type)) {
		// A bite kills at once.
		return(distance * CELL_LEPTON_W <= speed * frames ? enemy.Type->MaxStrength * 100LL : 0);
	}
	int const way = std::max(0, distance - AdvancedAIRoles::Ground_Reach(type)) * CELL_LEPTON_W;
	if (way > 0 && way >= speed * frames) {
		return(0);
	}
	int const left = frames - (way > 0 ? way / speed : 0);
	return(static_cast<long long>(AdvancedAIRoles::Damage_Rate(type, *enemy.Type)) * left / TICKS_PER_SECOND);
}


BuildingClass * AdvancedAILostBuildings::Sure_To_Be_Taken(HouseClass const & house, SightingType const & engineer)
{
	constexpr int AT_THE_DOOR = 2;				// Cells. From farther away it may still go somewhere else.
	constexpr int DOOR_FRAMES = 10;		// The last steps inside.

	if (engineer.Type->RTTI != RTTI_INFANTRYTYPE || !static_cast<InfantryTypeClass const *>(engineer.Type)->IsEngineer || !engineer.IsPlaceKnown || Frame - engineer.SeenFrame >= TICKS_PER_SECOND) {
		return(NULL);
	}
	BuildingClass * choice = NULL;
	int nearest = INT_MAX;
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass & building = *Buildings[index];
		int const distance = building.House == &house && !building.IsInLimbo && building.Class->IsCaptureable ? Cells_To(building, engineer.Place) : INT_MAX;
		if (distance < nearest) {
			nearest = distance;
			choice = &building;
		}
	}
	// Where a damaged structure alone can be taken, a sound one is only hurt.
	if (choice == NULL || nearest > AT_THE_DOOR || choice->Engineer_Rule() != EngineerRules::RuleType::CAPTURE || Cells_To(*choice, engineer.Before) <= nearest || choice->Is_Iron_Curtained()) {
		return(NULL);
	}
	int const frames = nearest * CELL_LEPTON_W / std::max(1, static_cast<int>(engineer.Type->MaxSpeed)) + DOOR_FRAMES;
	long long const strength = engineer.Type->MaxStrength * static_cast<long long>(engineer.Health);
	// Twice what it takes leaves no doubt.
	long long const needed = strength / 2;
	long long harm = 0;
	for (int index = 0; index < Technos.Count() && harm < needed; index++) {
		TechnoClass const & guard = *Technos[index];
		if (guard.IsActive && !guard.IsInLimbo && guard.Strength > 0 && (guard.House == &house || house.Is_Ally(guard.House))) {
			harm += Harm_In_Time(guard, engineer, frames);
		}
	}
	return(harm < needed ? choice : NULL);
}
