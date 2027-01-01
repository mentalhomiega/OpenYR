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

#include "_rules.h"
#include "anim.h"
#include "building.h"
#include "globals.h"
#include "house.h"
#include "houstype.h"
#include "phobostarget.h"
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
	if (!warhead->Keys.IsAffectsNeutral && owner->House->Class->IsMultiplayPassive) {
		return(false);
	}
	bool const allied = attacker->Is_Ally(owner->House);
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


AnimClass * Play_Random_Anim(TypeList<AnimTypeClass const *> const & anims, Coord const & where, HouseClass const * house, TechnoClass * attach_to)
{
	if (anims.Count() == 0) {
		return(nullptr);
	}
	AnimClass * const anim = new AnimClass(anims[Scen->RandomNumber(0, anims.Count() - 1)], where);
	if (house != nullptr) {
		anim->OwnerHouse = house->HeapID;
	}
	if (attach_to != nullptr) {
		anim->Attach_To(attach_to);
	}
	return(anim);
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


bool Phobos_Tint_Visible(unsigned houses, TechnoClass const * owner)
{
	return(Phobos_House_Allowed(houses, PlayerPtr, owner->House));
}


PhobosRules::TintAmount Phobos_Tint(TechnoClass const * owner)
{
	PhobosRules::TintAmount total;
	owner->Shield.Add_Tint(owner, total);
	owner->AttachedEffects.Phobos.Add_Tint(owner, total);
	return(total);
}


int Phobos_Tinted_Brightness(TechnoClass const * owner, int brightness)
{
	int const intensity = Phobos_Tint(owner).Intensity;
	return(intensity != 0 ? PhobosRules::Tinted_Brightness(brightness, intensity) : brightness);
}


void Phobos_Tint_Changed(TechnoClass * owner)
{
	BuildingClass * const building = owner->As_BuildingClass();
	if (building != NULL && !building->IsInLimbo) {
		building->Update_Anim_Appearance();
	}
}
