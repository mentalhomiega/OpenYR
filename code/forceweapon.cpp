/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "forceweapon.h"

#include "_rules.h"
#include "building.h"
#include "builtype.h"
#include "phobosrules.h"
#include "rules.h"
#include "techno.h"
#include "techtype.h"
#include "unit.h"
#include "weapon.h"


namespace {

// Set while Forced_Weapon asks for the usual weapon choice, which must not force a weapon in turn.
bool IsChoosingUsualWeapon = false;


bool Is_Disguised(TechnoClass const * techno)
{
	UnitClass const * const unit = techno->As_UnitClass();
	return(techno->DisguiseType != NULL || (unit != NULL && unit->MirageType != NULL));
}


bool Is_Weapon_Slot(int which)
{
	return(which >= 0 && which < TechnoTypeClass::WEAPON_SLOT_COUNT);
}


/*
 * The ForceWeapon.InRange or ForceAAWeapon.InRange choice. An entry's decision range is its override, or with
 * ApplyRangeModifiers the weapon's own range, and ApplyRangeModifiers then adds the firer's attached effect range
 * modifiers. With neither the decision range is 0, as in the Phobos source. A -1 entry stands for the usual weapon.
 */
int In_Range_Weapon(TechnoClass const * techno, AbstractClass * target, std::vector<int> const & weapons, std::vector<double> const & overrides, bool apply_modifiers)
{
	IsChoosingUsualWeapon = true;
	int const usual = techno->What_Weapon_Should_I_Use(target);
	IsChoosingUsualWeapon = false;
	int const distance = techno->Distance(target->Center_Coord());
	std::vector<int> ranges;
	for (size_t index = 0; index < weapons.size(); index++) {
		int range = index < overrides.size() && overrides[index] > 0.0 ? (int)(overrides[index] * 256.0) : 0;
		int const which = weapons[index] >= 0 ? weapons[index] : usual;
		WeaponTypeClass const * const weapon = Is_Weapon_Slot(which) ? techno->Get_Class_Weapon_Data(which)->Weapon : NULL;
		if (weapon != NULL && (range > 0 || apply_modifiers)) {
			if (range <= 0) {
				range = weapon->Range;
			}
			if (apply_modifiers) {
				range = techno->AttachedEffects.Phobos.Weapon_Range(range, weapon);
			}
		}
		ranges.push_back(range);
	}
	return(PhobosRules::Force_In_Range_Choice(weapons, ranges, distance));
}

}


/// <summary>
/// The weapon the object's ForceWeapon.* and ForceAAWeapon.* keys make it use against the target, or -1 to leave the
/// usual choice. The tests run in the Phobos order: an uncloaked naval target, a cloaked, disguised or EMP-stunned
/// one, the in-range lists, then the target's kind. A forced number outside the weapon slots is ignored.
/// </summary>
int Forced_Weapon(TechnoClass const * techno, AbstractClass * target)
{
	ForceWeaponRules const & rules = techno->TClass->ForceWeapon;
	if (IsChoosingUsualWeapon || target == NULL || !rules.Is_Set()) {
		return(-1);
	}
	TechnoClass const * const other = target->As_TechnoClass();
	int forced = -1;
	if (other != NULL) {
		TechnoTypeClass const * const type = other->TClass;
		if (rules.NavalDecloaked >= 0 && type->IsCloakable && type->IsNaval && other->Cloak == UNCLOAKED) {
			forced = rules.NavalDecloaked;
		} else if (rules.Cloaked >= 0 && other->Cloak == CLOAKED) {
			forced = rules.Cloaked;
		} else if (rules.Disguised >= 0 && Is_Disguised(other)) {
			forced = rules.Disguised;
		} else if (rules.UnderEMP >= 0 && other->StunDuration > 0) {
			forced = rules.UnderEMP;
		}
	}

	bool const technos_only = PhobosRules::Set_Or(rules.InRangeTechnoOnly, Rule->IsForceWeaponInRangeTechnoOnly);
	if (forced < 0 && (other != NULL || !technos_only) && (!rules.InRange.empty() || !rules.AAInRange.empty())) {
		if (!rules.AAInRange.empty() && target->In_Air()) {
			forced = In_Range_Weapon(techno, target, rules.AAInRange, rules.AAInRangeOverrides,
				PhobosRules::Set_Or(rules.AAInRangeApplyRangeModifiers, Rule->IsForceAAWeaponInRangeApplyRangeModifiers));
		} else {
			forced = In_Range_Weapon(techno, target, rules.InRange, rules.InRangeOverrides,
				PhobosRules::Set_Or(rules.InRangeApplyRangeModifiers, Rule->IsForceWeaponInRangeApplyRangeModifiers));
		}
	}

	if (forced < 0 && other != NULL) {
		bool const air = target->In_Air();
		switch (other->RTTI) {
			case RTTI_BUILDING:
				forced = rules.Buildings;
				if (rules.Defenses >= 0 && static_cast<BuildingClass const *>(other)->Class->BuildCat == BUILDCAT_COMBAT) {
					forced = rules.Defenses;
				}
				break;
			case RTTI_INFANTRY:
				forced = rules.AAInfantry >= 0 && air ? rules.AAInfantry : rules.Infantry;
				break;
			case RTTI_UNIT:
				forced = rules.AAUnits >= 0 && air ? rules.AAUnits : (rules.NavalUnits >= 0 && other->TClass->IsNaval ? rules.NavalUnits : rules.Units);
				break;
			case RTTI_AIRCRAFT:
				forced = rules.AAAircraft >= 0 && air ? rules.AAAircraft : rules.Aircraft;
				break;
			default:
				break;
		}
	}
	return(Is_Weapon_Slot(forced) ? forced : -1);
}
