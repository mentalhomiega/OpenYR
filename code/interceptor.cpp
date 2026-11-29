/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "interceptor.h"

#include "autotest.h"
#include "bullet.h"
#include "bullettype.h"
#include "dbgprint.h"
#include "globals.h"
#include "house.h"
#include "phobostarget.h"
#include "rules.h"
#include "techno.h"
#include "techtype.h"
#include "warhead.h"
#include "weapon.h"


namespace {

// Whether an interceptor's CanTargetHouses allows a projectile of the house; one without a house counts as an enemy's.
bool Projectile_House_Allowed(unsigned flags, HouseClass const * interceptor, HouseClass const * owner)
{
	if (owner == NULL) {
		return(flags == PhobosRules::HOUSE_ALL || PhobosRules::House_Allowed(flags, false, false, false));
	}
	return(Phobos_House_Allowed(flags, interceptor, owner));
}


long long Distance_Squared(Coord const & a, Coord const & b)
{
	long long const dx = a.X - b.X;
	long long const dy = a.Y - b.Y;
	long long const dz = a.Z - b.Z;
	return(dx * dx + dy * dy + dz * dz);
}


BulletClass * As_Projectile(AbstractClass * target)
{
	return(target != NULL && target->Fetch_RTTI() == RTTI_BULLET ? static_cast<BulletClass *>(target) : NULL);
}

}


/// <summary>
/// An Interceptor object's look for a projectile to shoot at, every Interceptor.TargetingDelay frames. It picks the
/// first Interceptable projectile in its guard range that its interceptor weapon can hurt and its CanTargetHouses
/// allows, preferring one no other interceptor is shooting at. It keeps a target that is not a projectile, and a
/// projectile target until another interceptor's shot is on its way to it.
/// </summary>
void TechnoClass::Interceptor_AI(void)
{
	InterceptorRules const & rules = TClass->Interceptor;
	if (!rules.IsInterceptor || (Frame + ID) % rules.TargetingDelay != 0 || Bullets.Count() == 0 || !Is_Weapon_Equipped()) {
		return;
	}
	if (TarCom != NULL) {
		BulletClass const * const current = As_Projectile(TarCom);
		if (current == NULL || (current->InterceptFlags & INTERCEPT_LOCKED) == 0) {
			return;
		}
	}
	if (RTTI == RTTI_BUILDING && (Get_Mission() == MISSION_DECONSTRUCTION || Get_Mission() == MISSION_CONSTRUCTION)) {
		return;
	}

	WeaponTypeClass const * const weapon = Get_Class_Weapon_Data(rules.Weapon)->Weapon;
	if (weapon == NULL || weapon->WarheadPtr == NULL) {
		return;
	}
	int const rank = Veterancy.Is_Elite() ? 2 : (Veterancy.Is_Veteran() ? 1 : 0);
	bool const cylindrical = PhobosRules::Set_Or(rules.GuardRangeIsCylindrical, Rule->IsInterceptorGuardRangeCylindrical);

	BulletClass * chosen = NULL;
	BulletClass * taken_choice = NULL;
	for (int index = 0; index < Bullets.Count() && chosen == NULL; index++) {
		BulletClass * const bullet = Bullets[index];
		if (!bullet->Class->Is_Interceptable() || bullet->SpawnNextAnim) {
			continue;
		}
		bool const taken = (bullet->InterceptFlags & (INTERCEPT_TARGETED | INTERCEPT_LOCKED)) != 0;
		if (taken && taken_choice != NULL) {
			continue;
		}
		Coord where = bullet->PositionCoord;
		if (cylindrical) {
			where.Z = PositionCoord.Z;
		}
		if (!PhobosRules::In_Guard_Range(Distance_Squared(where, PositionCoord), rules.GuardRange[rank], rules.MinimumGuardRange[rank])) {
			continue;
		}
		if (bullet->Class->IsInterceptArmored && weapon->WarheadPtr->Versus(bullet->Class->Armor) == 0.0) {
			continue;
		}
		if (!Projectile_House_Allowed(rules.CanTargetHouses, House, bullet->Owner_House())) {
			continue;
		}
		if (taken) {
			taken_choice = bullet;
		} else {
			chosen = bullet;
		}
	}
	if (chosen == NULL) {
		chosen = taken_choice;
	}
	if (chosen == NULL) {
		return;
	}

	AUTOTEST_LOG("interceptor %s targets %s at %d,%d,%d\n", TClass->Name(), chosen->Class->Name(), chosen->PositionCoord.X, chosen->PositionCoord.Y, chosen->PositionCoord.Z);
	Assign_Target(chosen);
	// A structure starts its attack at once instead of waiting for its idle mission to notice the target.
	if (RTTI == RTTI_BUILDING) {
		Assign_Mission(MISSION_ATTACK);
		Commence();
	}
}


HouseClass const * BulletClass::Owner_House(void) const
{
	return(Payback != NULL ? Payback->House : CreditedHouse);
}


// Marks a shot an interceptor fired at a projectile, and that projectile, which other interceptors then pass over unless
// it has an Armor that can take more than one hit.
void BulletClass::Start_Intercept(TechnoClass const * firer, BulletClass * prey, WeaponTypeClass const * weapon)
{
	if (!prey->Class->IsInterceptArmored) {
		prey->InterceptFlags |= INTERCEPT_LOCKED;
	}
	InterceptorType = firer->TClass;
	InterceptFlags |= INTERCEPT_TARGETED;
	if (!PhobosRules::Set_Or(firer->TClass->Interceptor.ApplyFirepowerMult, Rule->IsInterceptorApplyFirepowerMult)) {
		Strength = weapon->Attack;
	}
}


/// <summary>
/// The interception step at the start of a projectile's frame. A shot down projectile bursts where it is, unless its
/// interceptor or its type deletes it on interception, and ends; an interceptor's invisible shot bursts at once.
/// </summary>
/// <returns>bool; Did the projectile end?</returns>
bool BulletClass::Intercept_AI(void)
{
	BulletClass * const prey = As_Projectile(TarCom);
	if ((InterceptFlags & INTERCEPT_TARGETED) != 0 && prey != NULL && !prey->Class->IsInterceptArmored) {
		prey->InterceptFlags |= INTERCEPT_LOCKED;
	}

	if ((InterceptFlags & INTERCEPT_INTERCEPTED) != 0) {
		AUTOTEST_LOG("intercepted %s at %d,%d,%d burst %d\n", Class->Name(), PositionCoord.X, PositionCoord.Y, PositionCoord.Z, (int)IsDetonateOnIntercept);
		if (prey != NULL) {
			prey->InterceptFlags &= ~INTERCEPT_LOCKED;
		}
		if (IsDetonateOnIntercept) {
			Detonate(PositionCoord);
		}
		Delete_Me();
		return(true);
	}

	if (InterceptorType != NULL && Class->IsInvisible) {
		Bullet_Explodes(true);
		Delete_Me();
		return(true);
	}
	return(false);
}


/// <summary>
/// Lets an interceptor's shot hit projectiles where it bursts: with no CellSpread, only the projectile it was fired at,
/// when that is within 32 leptons or the shot is invisible; with a CellSpread, every Interceptable projectile in it.
/// </summary>
void BulletClass::Intercept_Projectiles(Coord const & coord)
{
	if (InterceptorType == NULL || Warhead == NULL) {
		return;
	}
	if (Warhead->CellSpread == 0) {
		BulletClass * const prey = As_Projectile(TarCom);
		if (prey != NULL && prey->Class->Is_Interceptable() && (Class->IsInvisible || Distance_Squared(prey->PositionCoord, coord) <= 32 * 32)) {
			prey->Be_Intercepted(Payback, this);
		}
		return;
	}
	double const spread = (double)Warhead->CellSpread * CELL_LEPTON_W;
	for (int index = 0; index < Bullets.Count(); index++) {
		BulletClass * const bullet = Bullets[index];
		if (bullet != this && bullet->Class->Is_Interceptable() && !bullet->SpawnNextAnim && (double)Distance_Squared(bullet->PositionCoord, coord) <= spread * spread) {
			bullet->Be_Intercepted(Payback, this);
		}
	}
}


/// <summary>
/// One interceptor hit on this projectile. A projectile without an Armor is shot down by any hit; one with an Armor
/// loses the hit's damage times the warhead's Verses against that armor from its Strength and is shot down at 0.
/// Interceptor.KeepIntact leaves it flying either way. The interceptor's, or else the projectile's, WeaponOverride
/// then takes over its damage and warhead, and its projectile and speed with Interceptor.WeaponReplaceProjectile.
/// </summary>
void BulletClass::Be_Intercepted(TechnoClass * source, BulletClass const * interceptor)
{
	InterceptorRules const & rules = interceptor->InterceptorType->Interceptor;
	if (!Class->IsInterceptArmored) {
		if (!rules.IsKeepIntact) {
			InterceptFlags |= INTERCEPT_INTERCEPTED;
		}
	} else {
		double const versus = interceptor->Warhead->Versus(Class->Armor);
		if (versus == 0.0) {
			return;
		}
		if (InterceptStrength < 0) {
			InterceptStrength = Class->MaxStrength;
		}
		InterceptStrength = PhobosRules::Intercepted_Strength(InterceptStrength, interceptor->Strength, versus);
		if (InterceptStrength <= 0 && !rules.IsKeepIntact) {
			InterceptFlags |= INTERCEPT_INTERCEPTED;
		}
	}
	AUTOTEST_LOG("interception hit %s strength %d shot down %d\n", Class->Name(), InterceptStrength, (int)((InterceptFlags & INTERCEPT_INTERCEPTED) != 0));

	IsDetonateOnIntercept = !PhobosRules::Set_Or(rules.DeleteOnIntercept, Class->IsInterceptableDeleteOnIntercept);

	WeaponTypeClass * const override = rules.WeaponOverride != NULL ? rules.WeaponOverride : Class->InterceptableWeaponOverride;
	if (override == NULL) {
		return;
	}
	Weapon = override;
	Strength = rules.IsWeaponCumulativeDamage ? Strength + override->Attack : override->Attack;
	Warhead = const_cast<WarheadTypeClass *>(override->WarheadPtr);
	IsBright = override->IsBright;
	if (rules.IsWeaponReplaceProjectile && override->Bullet != NULL && override->Bullet != Class) {
		MaxSpeed = override->MaxSpeed;
		Class = const_cast<BulletTypeClass *>(override->Bullet);
		LaserTrails.Reset();
		// A projectile that is no longer one the interceptor can shoot at is dropped as its target.
		if (source != NULL && (!Class->Is_Interceptable() || (Class->IsInterceptArmored && interceptor->Warhead->Versus(Class->Armor) == 0.0))) {
			source->Assign_Target(NULL);
		}
	}
}
