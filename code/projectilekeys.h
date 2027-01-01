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

#include <optional>

class AbstractClass;
class AnimTypeClass;
class CCINIClass;
class CellClass;
class CRCEngine;
class SaveStreamClass;
class WeaponTypeClass;


/*
 * Keys Phobos adds to a projectile. One that is not set takes its value from ProjectileDefaults or another general key.
 */
struct ProjectileKeys
{
	// Shrapnel.UseWeaponTargeting: the ShrapnelWeapon's own rules pick its targets, allies among them.
	std::optional<bool> ShrapnelUseWeaponTargeting;
	// Shrapnel.IgnoreHitBuildings: a structure takes one piece, however many of its cells are in reach.
	std::optional<bool> ShrapnelIgnoreHitBuildings;

	// AirburstWeapon.UseFiringEffects: each bomblet starts with the weapon's Anim and Report.
	std::optional<bool> AirburstUseFiringEffects;
	// AirburstWeapon.HeadToTarget: a bomblet starts toward its target, not straight down.
	std::optional<bool> AirburstHeadToTarget;
	// AirburstWeapon.RadialFireSegments: the bomblets fan out over half a circle in this many directions.
	int AirburstRadialFireSegments = 0;

	// ReturnWeapon: fired back at the firer from where the projectile bursts.
	WeaponTypeClass * ReturnWeapon = nullptr;
	std::optional<bool> ReturnWeaponApplyFirepowerMult;

	// SubjectToLand and SubjectToWater: no shot is fired across such a cell, and with .Detonate a shot that gets there
	// anyway bursts. Setting either one, even to no, also ends the rule that a Level projectile stops outside water.
	std::optional<bool> IsSubjectToLand;
	std::optional<bool> IsSubjectToWater;
	bool IsSubjectToLandDetonate = true;
	bool IsSubjectToWaterDetonate = true;

	// Parachuted: a dropped projectile sinks on a parachute.
	bool IsParachuted = false;
	int ParachutedFallRate = 1;
	std::optional<int> ParachutedMaxFallRate;
	AnimTypeClass * BombParachute = nullptr;

	// MissileKeepTargetCoord: a missile that loses its target flies on to where the target was.
	std::optional<bool> MissileKeepTargetCoord;
	std::optional<int> MissileSafetyAltitude;

	// VerticalInitialFacing: whether the projectile starts nose down.
	std::optional<bool> VerticalInitialFacing;

	// ZAdjust of the art section: a negative number draws the picture nearer to the viewer, as for an animation.
	int ZAdjust = 0;

	void Read_INI(CCINIClass const & ini, char const * section);
	void Read_Art_INI(CCINIClass const & ini, char const * section);
	void Compute_CRC(CRCEngine & crc) const;
	void Serialize(SaveStreamClass & stream);
	void Detach(AbstractClass const * target);

	// Whether either of the terrain keys is set.
	bool Has_Terrain_Rule(void) const {return(IsSubjectToLand.has_value() || IsSubjectToWater.has_value());}
	// Whether the cell keeps a shot from being fired across it, or bursts a projectile that is over it.
	bool Is_Shot_Blocked(CellClass const & cell) const;
	bool Is_Burst_Over(CellClass const & cell) const;
};


/*
 * The keys of the general sections that stand in for a projectile's own.
 */
struct ProjectileDefaults
{
	bool IsShrapnelUseWeaponTargeting = false;
	bool IsShrapnelIgnoreHitBuildings = false;
	bool IsAirburstUseFiringEffects = false;
	bool IsAirburstHeadToTarget = false;
	bool IsReturnWeaponApplyFirepowerMult = false;
	bool IsMissileKeepTargetCoord = false;

	void Read_CombatDamage(CCINIClass const & ini, char const * section);
	void Read_General(CCINIClass const & ini, char const * section);
	void Serialize(SaveStreamClass & stream);
};
