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

class AnimClass;
class AnimTypeClass;
class Coord;
class HouseClass;
class TechnoClass;
class WarheadTypeClass;

// Whether the warhead does anything to the object's owner, judged by its AffectsAllies, AffectsOwner and
// AffectsEnemies, with the alliances of the attacker (Phobos). A null attacker passes.
bool Warhead_Affects_House(WarheadTypeClass const * warhead, TechnoClass const * owner, HouseClass const * attacker);

// Plays one entry of an animation list, picked with the sync generator, at the object's centre.
void Play_Random_Anim(TypeList<AnimTypeClass const *> const & anims, TechnoClass const * owner);

// The same at a place, for a house, and fixed to an object when one is given. Returns null for an empty list.
AnimClass * Play_Random_Anim(TypeList<AnimTypeClass const *> const & anims, Coord const & where, HouseClass const * house, TechnoClass * attach_to = nullptr);

// The armor multiplier of the object for ApplyArmorMult: its house's for its kind, its ArmorBias, its attached effects
// and its veteran armor.
double Damage_Armor_Multiplier(TechnoClass const * owner);

// The firer's damage multiplier from its house, its own bias, attached effects and veteran firepower.
double Firer_Damage_Multiplier(TechnoClass const * firer);

// Whether a Phobos Powered shield or effect works on the object: it is not shut down or stunned by EMP, and a
// structure has power.
bool Phobos_Powered_Online(TechnoClass const * owner);

// The tint the local player sees on the object from its Phobos shield and attached effects: empty when it has neither
// or none is visible to the player's house.
PhobosRules::TintAmount Phobos_Tint(TechnoClass const * owner);

// Whether the local player's view shows a tint that is limited to the houses in the list.
bool Phobos_Tint_Visible(unsigned houses, TechnoClass const * owner);

// The object's brightness after the Phobos tint intensity; the brightness itself when there is none.
int Phobos_Tinted_Brightness(TechnoClass const * owner, int brightness);

// Brings the animations a structure draws in step with its tint after the tint changes; other objects draw it afresh.
void Phobos_Tint_Changed(TechnoClass * owner);
