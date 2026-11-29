/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "phobosobject.h"

#include "anim.h"
#include "building.h"
#include "house.h"
#include "rules.h"
#include "scenario.h"
#include "techno.h"
#include "techtype.h"
#include "warhead.h"
#include "warheadrules.h"


bool Warhead_Affects_House(WarheadTypeClass const * warhead, TechnoClass const * owner, HouseClass const * attacker)
{
	if (attacker == NULL) {
		return(true);
	}
	bool const allied = owner->House->Is_Ally(attacker);
	if (WarheadRules::Warhead_Spares_House(owner->House == attacker, allied, warhead->IsAffectsOwner, warhead->IsAffectsAllies)) {
		return(false);
	}
	return(warhead->IsAffectsEnemies || allied);
}


void Play_Random_Anim(TypeList<AnimTypeClass const *> const & anims, TechnoClass const * owner)
{
	if (anims.Count() > 0) {
		new AnimClass(anims[Scen->RandomNumber(0, anims.Count() - 1)], owner->Center_Coord());
	}
}


double Damage_Armor_Multiplier(TechnoClass const * owner)
{
	double multiplier = owner->House->Country_Armor_Multiplier(owner->TClass) * owner->ArmorBias * owner->AttachedEffects.Armor_Multiplier();
	if (owner->Has_Ability(ABILITY_STRONGER)) {
		multiplier *= Rule->VeteranArmor;
	}
	return(multiplier);
}


double Firer_Damage_Multiplier(TechnoClass const * firer)
{
	double multiplier = firer->House->FirepowerBias * firer->FirepowerBias * firer->AttachedEffects.Firepower_Multiplier();
	if (firer->Has_Ability(ABILITY_FIREPOWER)) {
		multiplier *= Rule->VeteranCombat;
	}
	return(multiplier);
}


bool Phobos_Powered_Online(TechnoClass const * owner)
{
	bool online = !owner->IsDeactivated && owner->StunDuration <= 0;
	BuildingClass const * const building = owner->As_BuildingClass();
	if (online && building != NULL) {
		online = building->Is_Powered_On();
	}
	return(online);
}
