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

class WeaponTypeClass;


// The Interceptor.* keys of a techno type (Phobos): an object that shoots down Interceptable projectiles.
struct InterceptorRules
{
	bool IsInterceptor = false;
	// The weapon slot the object intercepts with.
	int Weapon = 0;
	// Frames between scans for a projectile to shoot at; at least 1.
	int TargetingDelay = 1;
	unsigned CanTargetHouses = PhobosRules::HOUSE_ENEMIES;
	// In leptons, for a rookie, a veteran and an elite object.
	int GuardRange[3] = {0, 0, 0};
	int MinimumGuardRange[3] = {0, 0, 0};
	// 1 or 0 when the type sets the key, -1 to follow [CombatDamage] or the projectile.
	int GuardRangeIsCylindrical = -1;
	int ApplyFirepowerMult = -1;
	int DeleteOnIntercept = -1;
	WeaponTypeClass * WeaponOverride = nullptr;
	bool IsWeaponReplaceProjectile = false;
	bool IsWeaponCumulativeDamage = false;
	bool IsKeepIntact = false;

	template<class STREAM>
	void Serialize(STREAM & stream)
	{
		stream.Serialize(IsInterceptor);
		stream.Serialize(Weapon);
		stream.Serialize(TargetingDelay);
		stream.Serialize(CanTargetHouses);
		stream.Serialize(GuardRange);
		stream.Serialize(MinimumGuardRange);
		stream.Serialize(GuardRangeIsCylindrical);
		stream.Serialize(ApplyFirepowerMult);
		stream.Serialize(DeleteOnIntercept);
		stream.Serialize(WeaponOverride);
		stream.Serialize(IsWeaponReplaceProjectile);
		stream.Serialize(IsWeaponCumulativeDamage);
		stream.Serialize(IsKeepIntact);
	}
};


// The interception state of a projectile, as flags.
enum InterceptStatus : unsigned {
	// An interceptor fired this projectile at another.
	INTERCEPT_TARGETED = 0x1,
	// An interceptor's shot is on its way to this projectile, so other interceptors look for another first.
	INTERCEPT_LOCKED = 0x2,
	// This projectile has been shot down and ends on its next frame.
	INTERCEPT_INTERCEPTED = 0x4
};
