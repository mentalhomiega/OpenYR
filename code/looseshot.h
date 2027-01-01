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
#include "velocity.h"

#include <optional>

class AbstractClass;
class BulletClass;
class HouseClass;
class TechnoClass;
class WeaponTypeClass;


/*
 * A shot that leaves from a point in place of a muzzle: a bomblet of an AirburstWeapon or a ReturnWeapon (Phobos). The
 * object that gets the credit may be gone by then.
 */
struct LooseShot
{
	WeaponTypeClass * Weapon = nullptr;
	AbstractClass * Target = nullptr;
	TechnoClass * Firer = nullptr;
	HouseClass * House = nullptr;
	int Damage = 0;
	int Speed = 0;
	bool IsBright = false;
	Coord Source;

	// Whether the projectile starts toward its target. Without it, it starts straight down.
	bool IsHeadToTarget = false;

	// With Segments above 0 the shots fan out over half a circle around the direction, in radians, each at its segment.
	int Segments = 0;
	int Segment = 0;
	double Direction = 0.0;

	// The velocity the projectile starts with, in place of the one the members above give.
	std::optional<TVelocity3D<double>> Launch;

	// Whether the weapon's Anim and Report come with the shot, as at a muzzle.
	bool HasMuzzleEffects = false;

	// Launches the projectile and draws the weapon's laser, bolt, beam or particles. Null when nothing was launched.
	BulletClass * Fire(void) const;

	private:
		TVelocity3D<double> Launch_Velocity(BulletClass const & bullet) const;
		void Show_Muzzle(BulletClass const & bullet) const;
		void Show_Beam(BulletClass const & bullet) const;
};
