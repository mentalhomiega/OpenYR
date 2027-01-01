/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
// Parts adapted from Phobos (https://github.com/Phobos-developers/Phobos), GPL-3.0-only.

#include "always.h"

#include "looseshot.h"

#include "_rules.h"
#include "anim.h"
#include "animtype.h"
#include "autotest.h"
#include "bullet.h"
#include "bullettype.h"
#include "ccrand.h"
#include "ebolt.h"
#include "house.h"
#include "laser.h"
#include "partsys.h"
#include "radbeam.h"
#include "rules.h"
#include "simmath.h"
#include "techno.h"
#include "trajmath.h"
#include "voc.h"
#include "warhead.h"
#include "weapon.h"

#include <algorithm>


BulletClass * LooseShot::Fire(void) const
{
	BulletClass * const bullet = Create_Bullet(Weapon->Bullet, Target, Firer, Damage, Weapon->WarheadPtr, Speed, IsBright);
	if (bullet == nullptr) {
		return(nullptr);
	}
	bullet->Weapon = Weapon;
	if (Firer == nullptr) {
		bullet->CreditedHouse = House;
	}
	TVelocity3D<double> velocity = Launch ? *Launch : Launch_Velocity(*bullet);
	AUTOTEST_LOG("loose shot %s from %d,%d,%d damage %d toward %.2f,%.2f,%.2f frame %d\n", Weapon->Name(), Source.X, Source.Y, Source.Z, Damage, velocity.X, velocity.Y, velocity.Z, (int)Frame);

	Coord const muzzle = Source;
	if (!bullet->Unlimbo(muzzle, velocity)) {
		delete bullet;
		return(nullptr);
	}
	if (HasMuzzleEffects) {
		Show_Muzzle(*bullet);
	}
	Show_Beam(*bullet);
	return(bullet);
}


// An arcing projectile is thrown so that it comes down on its target, as from a muzzle. Any other takes the weapon's
// speed, toward the target or straight down.
TVelocity3D<double> LooseShot::Launch_Velocity(BulletClass const & bullet) const
{
	TrajMath::Vector const way = TrajMath::To_Vector(Target->Center_Coord() - Source);
	TrajMath::Vector velocity(0.0, 0.0, 0.0);
	if (bullet.Class->IsArcing) {
		velocity = TrajMath::Arcing_Throw(way, bullet.Class->Pull(), Weapon->IsLobber);
	} else if (IsHeadToTarget) {
		velocity = TrajMath::With_Length(way, Speed);
	} else {
		// Phobos draws a facing for the fall, which a projectile that falls straight down never shows.
		Random_Pick(0, 31);
		velocity.Z = -Speed;
	}
	if (Segments > 0) {
		velocity = TrajMath::Fanned_Out(velocity, Direction, Segments, Segment);
	}

	TVelocity3D<double> launch;
	launch.Set(velocity.X, velocity.Y, velocity.Z);
	return(launch);
}


// The weapon's Anim stays where the shot started, and its Report sounds there.
void LooseShot::Show_Muzzle(BulletClass const & bullet) const
{
	int const count = Weapon->Anim.Count();
	if (count > 0) {
		// Anims in eights show a direction each.
		int const entry = count % 8 == 0 ? TrajMath::Direction_Entry(bullet.Velocity.X, bullet.Velocity.Y, count) : Random_Pick(0, count - 1);
		if (AnimTypeClass const * const type = Weapon->Anim[entry]) {
			AnimClass * const anim = new AnimClass(type, Source);
			if (House != nullptr) {
				anim->OwnerHouse = (HousesType)House->HeapID;
			}
			if (Firer != nullptr && Firer->RTTI == RTTI_BUILDING) {
				anim->ZAdjust = std::min((Source.Y - Firer->Render_Coord().Y) / -4, 0);
			}
		}
	}
	if (Weapon->Sound.Count() > 0) {
		unsigned const seed = Firer != nullptr ? Firer->SoundRandomSeed : (unsigned)Random_Pick(0, INT_MAX);
		Sound_Effect((VocType)Weapon->Sound.Pick(seed), Source);
	}
}


void LooseShot::Show_Beam(BulletClass const & bullet) const
{
	// An invisible flak shell has chosen where it bursts by now, and the beam ends there.
	Coord const end = bullet.Class->IsInvisible && bullet.Class->FlakScatter ? Coord(bullet.PositionCoord) : Beam_Coord(*Target);
	if (Weapon->IsLaser) {
		RGBClass inner;
		RGBClass outer;
		Weapon_Beam_Colors(Weapon, House, inner, outer);
		LaserDrawClass * const beam = new LaserDrawClass(Source, end, 0, inner, outer, Weapon->LaserOuterSpread, Weapon->LaserDuration, false, true, 1.0f, 0.0f);
		beam->IsHouseColor = Weapon->IsHouseColor;
		beam->EmissiveStrength = Weapon->EmissiveStrength;
		beam->CoreThickness = Weapon->LaserThickness;
		beam->Follow_Objects(nullptr, Target, 0, *Weapon);
	}
	if (Weapon->IsElectricBolt) {
		EBoltClass::Fire_For_Weapon(Weapon, Source, end, 0);
	}
	if (Weapon->IsRadBeam) {
		bool const temporal = Weapon->WarheadPtr != nullptr && Weapon->WarheadPtr->IsTemporal;
		RadBeamClass::Fire(Source, end, Rad_Beam_Color(Weapon, House, temporal ? Rule->ChronoBeamColor : Rule->RadColor), Weapon->BeamDuration, Weapon->BeamAmplitude);
	}
	if (Weapon->AttachedParticleSystem != nullptr) {
		new ParticleSystemClass(Weapon->AttachedParticleSystem, Source, Target, Firer, end);
	}
}
