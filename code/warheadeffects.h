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

#include "coord.h"

class AbstractClass;
class BulletTypeClass;
class HouseClass;
class TechnoClass;
class WarheadTypeClass;


// One warhead going off. Every pointer but the warhead can be null.
struct WarheadBurst
{
	WarheadTypeClass const * Warhead = nullptr;
	Coord Where;

	// The damage of the projectile that bursts, or 0 when area damage goes off without one.
	int Damage = 0;

	// Who fired it, and the house it counts for.
	TechnoClass * Firer = nullptr;
	HouseClass * House = nullptr;

	// What it was fired at, for a warhead without CellSpread.
	AbstractClass * Target = nullptr;

	BulletTypeClass const * Projectile = nullptr;
	bool IsIntercepted = false;
};


// Whether the warhead has any effect that Apply_Burst_Effects deals with, so that most blasts can leave it out.
bool Has_Burst_Effects(WarheadTypeClass const * warhead);

// Everything a Phobos warhead does where it goes off beside its damage: shroud, money, crates and superweapons, and then its
// effects on each object it reaches. Returns whether a critical hit landed.
bool Apply_Burst_Effects(WarheadBurst const & burst);

// The effects on one object, for a warhead with ApplyPerTargetEffectsOnDetonate=no, as the object takes the damage.
void Apply_Effects_With_Damage(WarheadTypeClass const * warhead, TechnoClass * target, int damage, int distance, TechnoClass * firer, HouseClass * house);
