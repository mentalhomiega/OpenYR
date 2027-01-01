/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "phobosrules.h"
#include "typelist.h"

class AnimTypeClass;
class Coord;
class TechnoClass;
class WarheadTypeClass;
struct WarheadBurst;


// The Crit.* keys of a warhead (Phobos): chance-based extra damage or a warhead detonation on the objects it hits.
struct CritRules
{
	// A fraction from 0 to 1; 0 gives no critical hits and no random rolls.
	double Chance = 0.0;
	// 1 or 0 when the warhead sets the key, -1 to follow [CombatDamage].
	int ApplyChancePerTarget = -1;
	int ExtraDamage = 0;
	int ExtraDamageApplyFirepowerMult = -1;
	WarheadTypeClass * Warhead = nullptr;
	bool IsWarheadFullDetonation = true;
	unsigned AffectsTarget = PhobosRules::TARGET_ALL;
	unsigned AffectsHouses = PhobosRules::HOUSE_ALL;
	double AffectsBelowPercent = 1.0;
	double AffectsAbovePercent = 0.0;
	TypeList<AnimTypeClass const *> AnimList;
	// 1 or 0 when set, -1 for no.
	int AnimListPickRandom = -1;
	int AnimListCreateAll = -1;
	TypeList<AnimTypeClass const *> ActiveChanceAnims;
	// 1 or 0 when the warhead sets the key, -1 to follow [CombatDamage].
	int AnimOnAffectedTargets = -1;
	int SuppressWhenIntercepted = -1;

	// Whether the warhead has anything a critical hit does: Crit.ExtraDamage above 0, Crit.Warhead or an animation
	// list. Without it the warhead deals no critical hits whatever its chance.
	bool Can_Crit(void) const {return(ExtraDamage > 0 || Warhead != nullptr || ActiveChanceAnims.Count() > 0 || AnimList.Count() > 0);}
	bool Anim_On_Targets(void) const;
	// Whether a critical hit replaces the warhead's AnimList with Crit.AnimList for the blast animation.
	bool Replaces_Blast_Anim(void) const;

	template<class STREAM>
	void Serialize(STREAM & stream)
	{
		stream.Serialize(Chance);
		stream.Serialize(ApplyChancePerTarget);
		stream.Serialize(ExtraDamage);
		stream.Serialize(ExtraDamageApplyFirepowerMult);
		stream.Serialize(Warhead);
		stream.Serialize(IsWarheadFullDetonation);
		stream.Serialize(AffectsTarget);
		stream.Serialize(AffectsHouses);
		stream.Serialize(AffectsBelowPercent);
		stream.Serialize(AffectsAbovePercent);
		stream.Serialize(AnimList);
		stream.Serialize(AnimListPickRandom);
		stream.Serialize(AnimListCreateAll);
		stream.Serialize(ActiveChanceAnims);
		stream.Serialize(AnimOnAffectedTargets);
		stream.Serialize(SuppressWhenIntercepted);
	}
};


// The critical hit chance of the warhead when the firer, which may be null, shoots it: Crit.Chance, then the firer's
// VeteranCritChance, then the Crit.Multiplier and Crit.ExtraChance of the firer's Phobos attached effects.
double Crit_Chance(WarheadTypeClass const * warhead, TechnoClass const * firer);

// Plays one of Crit.ActiveChanceAnims where the warhead goes off.
void Play_Crit_Chance_Anim(WarheadBurst const & burst);

// Whether critical hits of the warhead are being dealt right now.
bool Crit_In_Progress(WarheadTypeClass const * warhead);

// One critical hit of the burst on an object, when the roll lands and the object can take it. Returns whether it landed.
bool Apply_Critical_Hit(WarheadBurst const & burst, TechnoClass * target, double chance, double roll);

// With Crit.AnimList.CreateAll, plays the rest of Crit.AnimList beside the chosen blast animation of a critical hit.
void Create_Crit_Blast_Anims(WarheadTypeClass const * warhead, AnimTypeClass const * chosen, Coord const & coord);
