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
#include "warheadhit.h"

#include <algorithm>
#include <vector>


namespace {

// The warheads whose critical hits are being dealt, so that a Crit.Warhead chain that comes back to one deals none.
std::vector<WarheadTypeClass const *> CritsInProgress;


struct CritScope {
	explicit CritScope(WarheadTypeClass const * warhead) { CritsInProgress.push_back(warhead); }
	~CritScope() { CritsInProgress.pop_back(); }
};


bool Crit_In_Progress(WarheadTypeClass const * warhead)
{
	return(std::find(CritsInProgress.begin(), CritsInProgress.end(), warhead) != CritsInProgress.end());
}


void Create_Owned_Anim(AnimTypeClass const * type, Coord const & coord, HouseClass const * house)
{
	AnimClass * anim = new AnimClass(type, coord);
	if (anim != NULL && house != NULL) {
		anim->OwnerHouse = (HousesType)house->HeapID;
	}
}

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


/// <summary>
/// Applies the warhead's per-object Phobos effects where the projectile bursts, before its own damage: to each object
/// it reaches, first its AttachEffect.* keys and then its critical hits. An object is reached when it is on the map,
/// alive and not being warped out, the warhead's AffectsAllies, AffectsOwner and AffectsEnemies allow its owner, and,
/// with EffectsRequireVerses, the warhead's Verses against its armor are not 0%. A warhead with neither kind of
/// effect does nothing, and one with no critical hit chance makes no random rolls. Otherwise one roll decides the
/// critical hits of every object, or one roll per object with Crit.ApplyChancePerTarget.
/// </summary>
/// <returns>bool; Did a critical hit land on any object, so that Crit.AnimList takes over the blast animation?</returns>
bool BulletClass::Apply_Target_Effects(Coord const & coord)
{
	CritRules const & crit = Warhead->Crit;
	EffectAttachRules const & attach = Warhead->EffectAttach;
	double const chance = Crit_Chance(Warhead, Payback);
	bool const attaches = attach.Is_Set();
	bool const shields = Warhead->Has_Shield_Modifiers();
	if (chance <= 0.0 && !attaches && !shields) {
		return(false);
	}

	bool crits = chance > 0.0;
	bool const per_target = PhobosRules::Set_Or(crit.ApplyChancePerTarget, Rule->IsCritApplyChancePerTarget);
	double shared_roll = 0.0;
	if (crits) {
		shared_roll = per_target ? 0.0 : Random_Double(0.0, 1.0);
		if (crit.ActiveChanceAnims.Count() > 0) {
			int const index = crit.ActiveChanceAnims.Count() > 1 ? Random_Pick(0, crit.ActiveChanceAnims.Count() - 1) : 0;
			Create_Owned_Anim(crit.ActiveChanceAnims[index], coord, Owner_House());
		}
		if ((InterceptFlags & INTERCEPT_INTERCEPTED) != 0 && PhobosRules::Set_Or(crit.SuppressWhenIntercepted, Rule->IsCritSuppressWhenIntercepted)) {
			crits = false;
		}
	}

	HouseClass * const house = Payback != NULL ? Payback->House : CreditedHouse;
	bool landed = false;
	for (TechnoClass * const target : Detonation_Targets(coord)) {
		if (!target->IsActive || target->IsInLimbo || target->Strength <= 0 || target->IsBeingWarpedOut
			|| !Warhead_Affects_House(Warhead, target, house) || !Warhead_Accepts_Target(Warhead, target, Payback)
			|| (Warhead->IsEffectsRequireVerses && (!Warhead_Reaches_Height(Warhead, target) || Warhead->Versus(target->TClass->Armor) == 0.0))) {
			continue;
		}
		if (shields) {
			target->Shield.Apply_Modifiers(target, Warhead);
		}
		if (attaches) {
			target->AttachedEffects.Phobos.Apply_Hit(target, attach, Payback, house, Warhead);
		}
		// An attached effect's ExpireWeapon can have removed the object.
		if (!crits || !target->IsActive || target->IsInLimbo || Crit_In_Progress(Warhead)) {
			continue;
		}
		double const roll = per_target ? Random_Double(0.0, 1.0) : shared_roll;
		landed = Apply_Critical_Hit(target, chance, roll) || landed;
	}
	return(landed);
}


static bool Is_In_Spread(WarheadTypeClass const * warhead, Coord where, Coord const & blast, double reach)
{
	if (warhead->Keys.IsCylinder) {
		where.Z = blast.Z;
	}
	return((double)where.Distance_Squared(blast) <= reach * reach);
}


// The objects the warhead's per-object Phobos effects can reach: every one in its CellSpread, or without CellSpread
// only its target, within 64 leptons of the burst.
std::vector<TechnoClass *> BulletClass::Detonation_Targets(Coord const & coord) const
{
	std::vector<TechnoClass *> targets;
	if (Warhead->CellSpread > 0) {
		double const reach = (double)Warhead->CellSpread * CELL_LEPTON_W;
		for (int index = 0; index < Technos.Count(); index++) {
			TechnoClass * const techno = Technos[index];
			if (techno->IsActive && !techno->IsInLimbo && techno->Strength > 0 && Is_In_Spread(Warhead, techno->Center_Coord(), coord, reach)) {
				targets.push_back(techno);
			}
		}
	} else if (TarCom != NULL && TarCom->As_TechnoClass() != NULL) {
		TechnoClass * const techno = TarCom->As_TechnoClass();
		if (techno->Center_Coord().Distance_Squared(coord) <= 64 * 64) {
			targets.push_back(techno);
		}
	}
	return(targets);
}


/// <summary>
/// One critical hit on an object, when the roll lands and the object can take it: not ImmuneToCrit, by its type or
/// the CRITIMMUNE ability, or behind an active ImmuneToCrit shield, and within the Crit.Affects* limits. The hit adds
/// Crit.ExtraDamage through Crit.Warhead, or through the projectile's own warhead without one, and plays
/// Crit.AnimList on the object with Crit.AnimOnAffectedTargets.
/// </summary>
/// <returns>bool; Did the critical hit land?</returns>
bool BulletClass::Apply_Critical_Hit(TechnoClass * target, double chance, double roll)
{
	CritRules const & crit = Warhead->Crit;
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
	HouseClass const * const house = Owner_House();
	if (house != NULL && !Phobos_House_Allowed(crit.AffectsHouses, house, target->House)) {
		return(false);
	}
	if (!Phobos_Cell_Allowed(target->Get_Cell_Ptr(), crit.AffectsTarget, false) || !Phobos_Techno_Allowed(target, crit.AffectsTarget)) {
		return(false);
	}

	CritScope const scope(Warhead);
	if (crit.Anim_On_Targets() && crit.AnimList.Count() > 0) {
		if (PhobosRules::Set_Or(crit.AnimListCreateAll, false)) {
			for (int index = 0; index < crit.AnimList.Count(); index++) {
				Create_Owned_Anim(crit.AnimList[index], target->PositionCoord, house);
			}
		} else {
			bool const random = Warhead->IsEMEffect || PhobosRules::Set_Or(crit.AnimListPickRandom, false);
			Create_Owned_Anim(crit.AnimList[random ? Random_Pick(0, crit.AnimList.Count() - 1) : 0], target->PositionCoord, house);
		}
	}

	bool const apply_firepower = Payback != NULL && PhobosRules::Set_Or(crit.ExtraDamageApplyFirepowerMult, Rule->IsCritExtraDamageApplyFirepowerMult);
	int damage = PhobosRules::Crit_Damage(crit.ExtraDamage, apply_firepower, apply_firepower ? Firer_Damage_Multiplier(Payback) : 1.0);
	AUTOTEST_LOG("critical hit %s on %s damage %d roll %.4f chance %.4f\n", Warhead->Name(), target->TClass->Name(), damage, roll, chance);

	HouseClass * const source_house = Payback != NULL ? Payback->House : CreditedHouse;
	if (crit.Warhead != NULL) {
		Detonate_Lone_Warhead(target->Center_Coord(), target, crit.Warhead, damage, crit.IsWarheadFullDetonation, false);
	} else {
		target->Take_Damage(damage, 0, Warhead, Payback, false, false, source_house);
	}
	return(true);
}
