/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "crit.h"

#include "_rules.h"
#include "anim.h"
#include "autotest.h"
#include "bullet.h"
#include "ccrand.h"
#include "combat.h"
#include "dbgprint.h"
#include "globals.h"
#include "house.h"
#include "interceptor.h"
#include "phobosobject.h"
#include "phobostarget.h"
#include "rules.h"
#include "techno.h"
#include "techtype.h"
#include "warhead.h"
#include "warheadeffects.h"

#include <algorithm>
#include <vector>


namespace {

// The warheads whose critical hits are being dealt, so that a Crit.Warhead chain that comes back to one deals none.
std::vector<WarheadTypeClass const *> CritsInProgress;


struct CritScope {
	explicit CritScope(WarheadTypeClass const * warhead) { CritsInProgress.push_back(warhead); }
	~CritScope() { CritsInProgress.pop_back(); }
};


void Create_Owned_Anim(AnimTypeClass const * type, Coord const & coord, HouseClass const * house)
{
	AnimClass * anim = new AnimClass(type, coord);
	if (anim != NULL && house != NULL) {
		anim->OwnerHouse = (HousesType)house->HeapID;
	}
}

}


bool Crit_In_Progress(WarheadTypeClass const * warhead)
{
	return(std::find(CritsInProgress.begin(), CritsInProgress.end(), warhead) != CritsInProgress.end());
}


bool CritRules::Anim_On_Targets(void) const
{
	return(PhobosRules::Set_Or(AnimOnAffectedTargets, Rule->IsCritAnimOnAffectedTargets));
}


bool CritRules::Replaces_Blast_Anim(void) const
{
	return(AnimList.Count() > 0 && !Anim_On_Targets());
}


double Crit_Chance(WarheadTypeClass const * warhead, TechnoClass const * firer)
{
	CritRules const & crit = warhead->Crit;
	if (!crit.Can_Crit()) {
		return(0.0);
	}
	if (firer == NULL) {
		return(crit.Chance);
	}
	double const multiplier = firer->TClass->VeteranCritChance.value_or(Rule->VeteranCritChance);
	double const chance = PhobosRules::Crit_Chance_For_Firer(crit.Chance, firer->Has_Ability(ABILITY_CRIT_CHANCE), multiplier);
	return(firer->AttachedEffects.Phobos.Crit_Chance(chance, warhead));
}


void Create_Crit_Blast_Anims(WarheadTypeClass const * warhead, AnimTypeClass const * chosen, Coord const & coord)
{
	CritRules const & crit = warhead->Crit;
	if (!crit.Replaces_Blast_Anim() || !PhobosRules::Set_Or(crit.AnimListCreateAll, false) || !crit.AnimList.Is_In_List(chosen)) {
		return;
	}
	bool skipped = false;
	for (int index = 0; index < crit.AnimList.Count(); index++) {
		AnimTypeClass const * const type = crit.AnimList[index];
		if (type == chosen && !skipped) {
			skipped = true;
			continue;
		}
		new AnimClass(type, coord, 0, 1, ShapeFlags_Type(SHAPE_ZGRAD|SHAPE_WIN_REL|SHAPE_CENTER), Get_Explosion_Z(coord));
	}
}


void Play_Crit_Chance_Anim(WarheadBurst const & burst)
{
	TypeList<AnimTypeClass const *> const & anims = burst.Warhead->Crit.ActiveChanceAnims;
	if (anims.Count() > 0) {
		Create_Owned_Anim(anims[anims.Count() > 1 ? Random_Pick(0, anims.Count() - 1) : 0], burst.Where, burst.House);
	}
}


/// <summary>
/// One critical hit on an object, when the roll lands and the object can take it: not ImmuneToCrit, by its type or
/// the CRITIMMUNE ability, or behind an active ImmuneToCrit shield, and within the Crit.Affects* limits. The hit adds
/// Crit.ExtraDamage through Crit.Warhead, or through the projectile's own warhead without one, and plays
/// Crit.AnimList on the object with Crit.AnimOnAffectedTargets.
/// </summary>
/// <returns>bool; Did the critical hit land?</returns>
bool Apply_Critical_Hit(WarheadBurst const & burst, TechnoClass * target, double chance, double roll)
{
	WarheadTypeClass const * const warhead = burst.Warhead;
	CritRules const & crit = warhead->Crit;
	if (!PhobosRules::Crit_Roll_Lands(chance, roll)) {
		return(false);
	}
	if (target->TClass->IsImmuneToCrit || target->Has_Ability(ABILITY_CRIT_IMMUNE)) {
		return(false);
	}
	if (target->Shield.Is_Active() && target->Shield.Type()->IsImmuneToCrit) {
		return(false);
	}
	if (!PhobosRules::Health_In_Threshold(target->Get_Health_Ratio(), crit.AffectsAbovePercent, crit.AffectsBelowPercent)) {
		return(false);
	}
	HouseClass * const house = burst.House;
	if (house != NULL && !Phobos_House_Allowed(crit.AffectsHouses, house, target->House)) {
		return(false);
	}
	if (!Phobos_Cell_Allowed(target->Get_Cell_Ptr(), crit.AffectsTarget, false) || !Phobos_Techno_Allowed(target, crit.AffectsTarget)) {
		return(false);
	}

	CritScope const scope(warhead);
	if (crit.Anim_On_Targets() && crit.AnimList.Count() > 0) {
		if (PhobosRules::Set_Or(crit.AnimListCreateAll, false)) {
			for (int index = 0; index < crit.AnimList.Count(); index++) {
				Create_Owned_Anim(crit.AnimList[index], target->PositionCoord, house);
			}
		} else {
			bool const random = warhead->IsEMEffect || PhobosRules::Set_Or(crit.AnimListPickRandom, false);
			Create_Owned_Anim(crit.AnimList[random ? Random_Pick(0, crit.AnimList.Count() - 1) : 0], target->PositionCoord, house);
		}
	}

	bool const apply_firepower = burst.Firer != NULL && PhobosRules::Set_Or(crit.ExtraDamageApplyFirepowerMult, Rule->IsCritExtraDamageApplyFirepowerMult);
	int damage = PhobosRules::Crit_Damage(crit.ExtraDamage, apply_firepower, apply_firepower ? Firer_Damage_Multiplier(burst.Firer) : 1.0);
	AUTOTEST_LOG("critical hit %s on %s damage %d roll %.4f chance %.4f\n", warhead->Name(), target->TClass->Name(), damage, roll, chance);

	if (crit.Warhead != NULL) {
		Detonate_Warhead_At(target->Center_Coord(), target, crit.Warhead, damage, burst.Firer, house, crit.IsWarheadFullDetonation, false, burst.Projectile);
	} else {
		target->Take_Damage(damage, 0, warhead, burst.Firer, false, false, house);
	}
	return(true);
}
