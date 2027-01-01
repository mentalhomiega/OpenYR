/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
// Parts adapted from Phobos (https://github.com/Phobos-developers/Phobos), GPL-3.0-only.

#include "always.h"

#include "warheadhit.h"

#include "_rules.h"
#include "autotest.h"
#include "globals.h"
#include "house.h"
#include "houstype.h"
#include "rules.h"
#include "techno.h"
#include "techtype.h"
#include "warhead.h"
#include "warheadrules.h"

#include <algorithm>


int Blast_Distance(WarheadTypeClass const * warhead, Coord const & blast, Coord const & where)
{
	Coord offset = where - blast;
	if (warhead->Keys.IsCylinder) {
		offset.Z = 0;
	}
	return(offset.Gamemd_Length());
}


bool Warhead_Reaches_Height(WarheadTypeClass const * warhead, ObjectClass const * object)
{
	WarheadKeys const & keys = warhead->Keys;
	if (keys.IsAffectsAir && keys.IsAffectsGround) {
		return(true);
	}
	return(object->In_Air() ? keys.IsAffectsAir : keys.IsAffectsGround);
}


bool Warhead_Accepts_Target(WarheadTypeClass const * warhead, TechnoClass const * target, TechnoClass const * invoker)
{
	WarheadKeys const & keys = warhead->Keys;
	if (!keys.IsAffectsNeutral && target->House->Class->IsMultiplayPassive) {
		return(false);
	}
	if ((keys.AffectsAbovePercent > 0.0 || keys.AffectsBelowPercent < 1.0)
		&& !PhobosRules::Health_In_Threshold(target->Get_Health_Ratio(), keys.AffectsAbovePercent, keys.AffectsBelowPercent)) {
		return(false);
	}
	if (((1u << target->Veterancy.Rank()) & keys.AffectsVeterancy.Value) == 0) {
		return(false);
	}
	if (keys.IsAffectsInvokerOnly) {
		if (invoker == NULL) {
			return(!keys.IsInvokerStateIgnored.value_or(Rule->WarheadDefault.Combat.IsInvokerStateIgnored));
		}
		return((target == invoker) != keys.IsAffectsInvokerOnlyReversed);
	}
	return(true);
}


bool Warhead_Hurts_Firer(WarheadTypeClass const * warhead)
{
	return(warhead->Keys.IsFirerHurt.value_or(Rule->WarheadDefault.General.IsFirerHurt));
}


int Warhead_Scaled_Damage(int damage, WarheadTypeClass const * warhead, TechnoClass const * target, TechnoClass const * source, HouseClass const * house)
{
	WarheadKeys const & keys = warhead->Keys;
	WarheadCombatDefaults const & rules = Rule->WarheadDefault.Combat;

	double multiplier = 1.0;
	if (source != NULL && keys.SourceHealthMultiplier != 0.0) {
		multiplier += keys.SourceHealthMultiplier * source->Get_Health_Ratio();
	}
	if (keys.TargetHealthMultiplier != 0.0) {
		multiplier += keys.TargetHealthMultiplier * target->Get_Health_Ratio();
	}

	bool const berzerk = source != NULL && source->IsBerzerk;
	HouseClass const * const attacker = source != NULL ? source->House : house;
	if (attacker == NULL || !attacker->Is_Ally(target->House)) {
		multiplier *= berzerk ? keys.BerzerkEnemiesMultiplier.value_or(rules.BerzerkEnemiesMultiplier.value_or(rules.EnemiesMultiplier))
			: keys.EnemiesMultiplier.value_or(rules.EnemiesMultiplier);
	} else {
		bool const own = attacker == target->House;
		double fallback = own ? rules.OwnerMultiplier : rules.AlliesMultiplier;
		if (!warhead->IsAffectsEnemies) {
			fallback = (own ? rules.SparingOwnerMultiplier : rules.SparingAlliesMultiplier).value_or(fallback);
		}
		if (berzerk) {
			fallback = (own ? rules.BerzerkOwnerMultiplier : rules.BerzerkAlliesMultiplier).value_or(fallback);
			multiplier *= (own ? keys.BerzerkOwnerMultiplier : keys.BerzerkAlliesMultiplier).value_or(fallback);
		} else {
			multiplier *= (own ? keys.OwnerMultiplier : keys.AlliesMultiplier).value_or(fallback);
		}
	}

	int const scaled = WarheadRules::Scaled_Damage(damage, multiplier);
	if (scaled != damage) {
		AUTOTEST_LOG("damage of %s on %s %s scaled %d to %d\n", warhead->Name(), target->TClass->Name(), target->House->Class->Name(), damage, scaled);
	}
	return(scaled);
}


bool Is_Building_Damage_Merged(WarheadTypeClass const * warhead)
{
	return(warhead->Keys.IsBuildingDamageMerged.value_or(Rule->WarheadDefault.Combat.IsBuildingDamageMerged));
}


double Warhead_Rocking_Force(WarheadTypeClass const * warhead, int damage)
{
	WarheadKeys const & keys = warhead->Keys;
	double const force = std::min(keys.RockerAmplitudeOverride.value_or(damage) * (0.01 * keys.RockerAmplitudeMultiplier), 4.0);
	if (warhead->IsRocker && (keys.RockerAmplitudeOverride || keys.RockerAmplitudeMultiplier != 1.0)) {
		AUTOTEST_LOG("warhead %s rocks with a force of %.2f\n", warhead->Name(), force);
	}
	return(force);
}
