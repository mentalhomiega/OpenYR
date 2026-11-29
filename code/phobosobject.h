/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "typelist.h"

class AnimTypeClass;
class HouseClass;
class TechnoClass;
class WarheadTypeClass;

// Whether the warhead does anything to the object's owner, judged by its AffectsAllies, AffectsOwner and
// AffectsEnemies. A null attacker passes.
bool Warhead_Affects_House(WarheadTypeClass const * warhead, TechnoClass const * owner, HouseClass const * attacker);

// Plays one entry of an animation list, picked with the sync generator, at the object's centre.
void Play_Random_Anim(TypeList<AnimTypeClass const *> const & anims, TechnoClass const * owner);

// The armor multiplier of the object for ApplyArmorMult: its house's for its kind, its ArmorBias, its attached effects
// and its veteran armor.
double Damage_Armor_Multiplier(TechnoClass const * owner);

// The firer's damage multiplier from its house, its own bias, attached effects and veteran firepower.
double Firer_Damage_Multiplier(TechnoClass const * firer);

// Whether a Phobos Powered shield or effect works on the object: it is not shut down or stunned by EMP, and a
// structure has power.
bool Phobos_Powered_Online(TechnoClass const * owner);
