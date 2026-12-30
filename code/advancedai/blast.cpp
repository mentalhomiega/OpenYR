/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "advancedai/blast.h"

#include "_map.h"
#include "advancedai/airules.h"
#include "advancedai/roles.h"
#include "bullettype.h"
#include "cell.h"
#include "combat.h"
#include "house.h"
#include "techno.h"
#include "techtype.h"
#include "warhead.h"
#include "warheadrules.h"
#include "weapon.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace AdvancedAIBlasts
{

// What one shot takes from an object at a distance from it, in credits.
static long long Toll(WeaponTypeClass const & weapon, TechnoClass const & victim, int distance)
{
	int const damage = Modify_Damage(weapon.Attack * std::max(1, weapon.Burst), weapon.WarheadPtr, victim.TClass->Armor, distance);
	return(static_cast<long long>(victim.TClass->Raw_Cost()) * std::clamp(damage, 0, std::max(0, victim.Strength)) / std::max(1, victim.TClass->MaxStrength));
}


bool Is_Unwise(TechnoClass const & shooter, TechnoClass const & target)
{
	WeaponTypeClass const * const weapon = shooter.Get_Class_Weapon_Data(shooter.What_Weapon_Should_I_Use(const_cast<TechnoClass *>(&target)))->Weapon;
	if (weapon == NULL || weapon->WarheadPtr == NULL || weapon->WarheadPtr->CellSpread < 1.0f || (!weapon->WarheadPtr->IsAffectsAllies && !weapon->WarheadPtr->IsAffectsOwner) || target.In_Air()) {
		return(false);
	}

	int const reach = static_cast<int>(std::ceil(weapon->WarheadPtr->CellSpread));
	int const spread = static_cast<int>(weapon->WarheadPtr->CellSpread * CELL_LEPTON_W);
	Coord const center = target.Center_Coord();
	Cell const middle = center.As_Cell();
	long long gain = 0;
	long long harm = 0;
	std::vector<TechnoClass const *> counted;
	for (int y = middle.Y - reach; y <= middle.Y + reach; y++) {
		for (int x = middle.X - reach; x <= middle.X + reach; x++) {
			Cell const cell(x, y);
			if (!Map.In_Local_Radar(cell)) {
				continue;
			}
			for (ObjectClass const * object = Map[cell].Cell_Occupier(); object != NULL; object = object->Next) {
				TechnoClass const * const techno = object->As_TechnoClass();
				if (techno == NULL || techno == &shooter || (techno->Cloak == CLOAKED && techno->House != shooter.House) || std::find(counted.begin(), counted.end(), techno) != counted.end()) {
					continue;
				}
				// A structure is hit at the cell of it that is closest to the blast.
				int const distance = techno->RTTI == RTTI_BUILDING ? AdvancedAIRules::Cells_Between(cell, middle) * CELL_LEPTON_W : Distance(techno->Center_Coord(), center);
				if (distance > spread) {
					continue;
				}
				counted.push_back(techno);
				bool const is_own = techno->House == shooter.House;
				bool const is_friend = is_own || shooter.House->Is_Ally(techno->House);
				if (WarheadRules::Warhead_Spares_House(is_own, is_friend, weapon->WarheadPtr->IsAffectsOwner, weapon->WarheadPtr->IsAffectsAllies)) {
					continue;
				}
				// Nobody knows a disguised enemy for one, unless it is what he shoots at.
				if (!is_friend && techno->DisguiseType != NULL && techno != &target) {
					continue;
				}
				(is_friend ? harm : gain) += Toll(*weapon, *techno, distance);
			}
		}
	}
	// Who shoots from afar or from the air can always take another target. Who is in the middle of a fight cannot.
	bool const has_choice = shooter.TClass->Is_Flyer() || AdvancedAIRoles::Has_Role(*shooter.TClass, AdvancedAIRoles::RoleType::SIEGE);
	return(AdvancedAIRules::Is_Shot_Unwise(gain, harm, has_choice));
}

} // namespace AdvancedAIBlasts
