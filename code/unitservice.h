/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
// Parts adapted from Phobos (https://github.com/Phobos-developers/Phobos), GPL-3.0-only.

#pragma once

#include "typelist.h"

#include <string>

class AnimTypeClass;
class HouseClass;
class TechnoClass;
class TechnoTypeClass;


// Whether the local player's radar leaves out a RadarInvisible object.
bool Is_Hidden_On_Radar(TechnoClass const & techno);

// Whether the object is a structure going up or being sold that does not explode yet (Explodes.DuringBuildup).
bool Is_Unfinished_Without_Blast(TechnoClass const & techno);

// The DestroyAnim of a vehicle: a random one, or with DestroyAnim.Random=no the one for its facing.
AnimTypeClass const * Wreck_Anim(TechnoClass const & techno);

// An entry of the first list that has any, drawn at random when there are several, or the fallback.
AnimTypeClass const * Warp_Anim(TypeList<AnimTypeClass const *> const & anims, TypeList<AnimTypeClass const *> const & others, AnimTypeClass const * fallback);

// Adds the Power of the house's units to what its structures make and use (UnitPowerDrain).
void Add_Unit_Power(HouseClass & house);

// Whether a jumpjet of the type flies over structures without climbing for them.
bool Ignores_Buildings_In_Climb(TechnoTypeClass const & type);

// The group that selecting a type goes by, which can hold the weapon of a Gunner vehicle (TypeSelectUseIFVMode).
std::string Select_Group_Of(TechnoClass const & techno);
