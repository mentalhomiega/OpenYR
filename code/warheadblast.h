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

#include "land.hh"

class AnimTypeClass;
class Coord;
class HouseClass;
class TechnoClass;
class VoxelAnimTypeClass;
class WarheadTypeClass;
struct DebrisKeys;
template<class T> class TypeList;


// The SplashList of a warhead, or that of the rules.
TypeList<AnimTypeClass const *> const & Splash_List(WarheadTypeClass const * warhead);

// The land a burst counts as, which is none over a ship for a warhead with Conventional.IgnoreUnits=no.
LandType Burst_Land_Type(WarheadTypeClass const * warhead, Coord const & coord, LandType land);

// Plays the animations of a burst: the one chosen for it, or the whole list with a CreateAll key. Returns whether
// any played.
bool Create_Blast_Anims(TechnoClass * firer, WarheadTypeClass const * warhead, AnimTypeClass const * chosen, Coord const & coord, bool splashed, bool critical);

// Whether a burst there shakes the screen of this player.
bool Shakes_Screen(WarheadTypeClass const * warhead, Coord const & coord);

// Whether the detail settings and CombatLightChance leave a flash its light, and whether the flash is black.
bool Combat_Light_Shows(WarheadTypeClass const * warhead, bool is_colored);

// The number of pieces a warhead or a destroyed object throws.
int Debris_Count(DebrisKeys const & keys, int least, int most);

// Throws pieces of the voxel types by the keys and takes them off the number remaining. Returns how many it threw.
int Throw_Counted_Debris(DebrisKeys const & keys, TypeList<VoxelAnimTypeClass const *> const & types, TypeList<int> const & maximums, int & remaining, Coord const & origin, HouseClass * house);
