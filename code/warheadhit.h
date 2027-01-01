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

class Coord;
class HouseClass;
class ObjectClass;
class TechnoClass;
class WarheadTypeClass;


// The distance of a place from a blast, measured on the ground for a warhead with CellSpread.Cylinder.
int Blast_Distance(WarheadTypeClass const * warhead, Coord const & blast, Coord const & where);

// Whether AffectsAir and AffectsGround let the warhead reach the object where it is now.
bool Warhead_Reaches_Height(WarheadTypeClass const * warhead, ObjectClass const * object);

// Whether the strength, rank and owner of the target let the warhead act on it, and AffectsInvokerOnly with the object that
// attacks, which can be null.
bool Warhead_Accepts_Target(WarheadTypeClass const * warhead, TechnoClass const * target, TechnoClass const * invoker);

// Whether the warhead also acts on the object that fired it (AllowDamageOnSelf).
bool Warhead_Hurts_Firer(WarheadTypeClass const * warhead);

// The damage after the multipliers for the owner of the target and for the strength of both sides. It never becomes 0.
int Warhead_Scaled_Damage(int damage, WarheadTypeClass const * warhead, TechnoClass const * target, TechnoClass const * source, HouseClass const * house);

bool Is_Building_Damage_Merged(WarheadTypeClass const * warhead);

// The force with which a blast of this much damage rocks vehicles.
double Warhead_Rocking_Force(WarheadTypeClass const * warhead, int damage);
