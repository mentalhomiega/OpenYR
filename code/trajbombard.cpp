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

#include "trajectory.h"

#include "_map.h"
#include "anim.h"
#include "autotest.h"
#include "bullet.h"
#include "bullettype.h"
#include "ccrand.h"
#include "fnv.h"
#include "globals.h"
#include "house.h"
#include "savestream.h"
#include "simmath.h"
#include "techno.h"

#include <algorithm>
#include <cmath>


// How far below the ground a falling projectile may be before it counts as buried.
static constexpr int GROUND_MARGIN = 15;
// The shots of a burst that start above the target are turned by twice the angle.
static constexpr double FALLING_HALF_TURN = 90.0;


void BombardTrajectoryClass::Init_Launch(void)
{
	TrajectoryRules::BombardRules const & bombard = Rules().Bombard;
	Height = bombard.Height + Bullet.TargetCoord.Z;
	// The generator deals in whole numbers, so the shift is drawn in hundredths.
	FallPercent = bombard.FallPercent + Random_Pick(0, TrajMath::To_Int(200 * bombard.FallPercentShift)) / 100.0;
	InitialTargetCoord = Bullet.TargetCoord;
}


// Only a projectile that starts above its target needs to know at the launch how the target moves.
bool BombardTrajectoryClass::Waits_For_Lead(void) const
{
	return(Rules().Bombard.IsNoLaunch && BASECLASS::Waits_For_Lead());
}


void BombardTrajectoryClass::Open_Fire(void)
{
	TrajectoryRules const & rules = Rules();
	Aim();

	if (!rules.Bombard.IsNoLaunch) {
		Coord const turn = Turning_Point();
		Coord const source = Bullet.Source_Coord();
		Set_Velocity(TrajMath::With_Length(TrajMath::To_Vector(turn - source), rules.Speed));
		Turn_For_Burst(FireAngle);
		RemainingDistance += TrajMath::To_Int(TrajMath::Distance(turn, source) + rules.Speed);
		return;
	}

	IsFalling = true;
	Coord start(Bullet.TargetCoord.X, Bullet.TargetCoord.Y, TrajMath::To_Int(Height));
	if (!rules.Bombard.IsFreeFallOnTarget) {
		start = Turning_Point();
		Set_Velocity(TrajMath::With_Length(TrajMath::To_Vector(Bullet.TargetCoord - start), rules.Fall_Speed()));
		Turn_For_Burst(FireAngle, FALLING_HALF_TURN);
		RemainingDistance += TrajMath::To_Int(TrajMath::Distance(Bullet.TargetCoord, start) + rules.Fall_Speed());
	}
	Turn_At(start);
}


void BombardTrajectoryClass::Aim(void)
{
	Coord const source = Bullet.Source_Coord();
	Coord target = Bullet.TargetCoord;
	if (Rules().Bombard.IsNoLaunch) {
		target += Lead_Offset();
	}
	FireAngle = Direction_Of_Fire(source, target);
	Bullet.TargetCoord = Adjusted_Aim(source, target, FireAngle);
}


// The point at Height where the projectile begins to fall: FallPercent of the way to the target, moved by FallScatter
// in any direction or, with FallScatter.Linear, to one side.
Coord BombardTrajectoryClass::Turning_Point(void)
{
	TrajectoryRules::BombardRules const & bombard = Rules().Bombard;
	Coord const source = Bullet.Source_Coord();
	int const scatter = Random_Pick(bombard.FallScatterMin, bombard.FallScatterMax);
	double const way_x = (Bullet.TargetCoord.X - source.X) * FallPercent;
	double const way_y = (Bullet.TargetCoord.Y - source.Y) * FallPercent;
	double scatter_x = 0.0;
	double scatter_y = 0.0;
	if (!bombard.IsFallScatterLinear) {
		double const angle = Random_Double(0.0, 1.0) * DEG_TO_RAD(360);
		scatter_x = scatter * Sim_Cos(angle);
		scatter_y = scatter * Sim_Sin(angle);
	} else {
		int const side = Random_Pick(0, 1) != 0 ? -1 : 1;
		double const way = TrajMath::Flat_Length(way_x, way_y);
		if (way > TrajMath::TINY) {
			scatter_x = way_y / way * scatter * side;
			scatter_y = -(way_x / way * scatter) * side;
		}
	}
	return(Coord(source.X + TrajMath::To_Int(way_x + scatter_x), source.Y + TrajMath::To_Int(way_y + scatter_y), TrajMath::To_Int(Height)));
}


// How far the target goes until the projectile has come down to it.
Coord BombardTrajectoryClass::Lead_Offset(void) const
{
	TrajectoryRules const & rules = Rules();
	if (!rules.IsLeadTimeCalculate || Bullet.TarCom == NULL) {
		return(Coord(0, 0, 0));
	}
	Coord const target = Bullet.TarCom->Center_Coord();
	Coord const step = target - LastTargetCoord;
	double const drop = std::max(Height - target.Z, 0.0);
	int frames = 0;
	if (rules.Bombard.IsFreeFallOnTarget) {
		double const gravity = Gravity();
		frames = gravity > TrajMath::TINY ? TrajMath::To_Int(Sim_Sqrt(2 * drop / gravity)) + 1 : 1;
	} else if (rules.Bombard.IsNoLaunch) {
		frames = TrajMath::To_Int(drop / rules.Fall_Speed()) + 1;
	} else {
		frames = TrajMath::Lead_Frames(Bullet.PositionCoord, target, LastTargetCoord, rules.Fall_Speed());
	}
	return(step * frames);
}


bool BombardTrajectoryClass::Flight_AI(void)
{
	if (Has_Arrived()) {
		return(true);
	}
	if (!IsFalling) {
		Climb_AI();
	} else if (Rules().Bombard.IsFreeFallOnTarget) {
		Bullet.Velocity.Z -= Gravity();
	}
	return(IsFalling && !Rules().Bombard.IsFreeFallOnTarget && Has_Fallen());
}


bool BombardTrajectoryClass::Has_Arrived(void) const
{
	TrajectoryRules const & rules = Rules();
	Coord const place = Bullet.PositionCoord;
	if (TrajMath::Distance(Bullet.TargetCoord, place) < rules.DetonationDistance) {
		return(true);
	}
	if (rules.DetonationHeight >= 0) {
		int const height = place.Z - Bullet.Source_Coord().Z;
		if ((rules.Bombard.IsEarlyDetonation && height > rules.DetonationHeight) || (IsFalling && height < rules.DetonationHeight)) {
			return(true);
		}
	}
	bool const meets_ground = rules.IsSubjectToGround || (IsFalling && rules.Bombard.IsFreeFallOnTarget);
	return(meets_ground && Map.Get_Height_GL(place) >= place.Z + GROUND_MARGIN);
}


// Whether a projectile that falls in a straight line has come to the end of it. The last step is cut short to end there.
bool BombardTrajectoryClass::Has_Fallen(void)
{
	double const speed = Rules().Fall_Speed();
	RemainingDistance -= TrajMath::To_Int(speed);
	if (RemainingDistance < 0) {
		return(true);
	}
	if (RemainingDistance < speed) {
		Scale_Velocity(RemainingDistance / speed);
		RemainingDistance = 0;
	}
	return(false);
}


// The last step of the climb is cut short to end at the turning point, and the fall starts a frame later.
void BombardTrajectoryClass::Climb_AI(void)
{
	TrajectoryRules const & rules = Rules();
	int const speed = TrajMath::To_Int(rules.Speed);
	RemainingDistance -= speed;
	if (RemainingDistance >= speed) {
		return;
	}
	if (IsToFall) {
		Start_Fall();
		return;
	}
	IsToFall = true;
	if (rules.IsLeadTimeCalculate && Bullet.TarCom != NULL) {
		LastTargetCoord = Bullet.TarCom->Center_Coord();
	}
	Scale_Velocity(RemainingDistance / rules.Speed);
}


void BombardTrajectoryClass::Start_Fall(void)
{
	TrajectoryRules const & rules = Rules();
	IsFalling = true;
	RemainingDistance = 1;
	if (rules.IsLeadTimeCalculate && Bullet.TarCom != NULL) {
		Bullet.TargetCoord += Bullet.TarCom->Center_Coord() - InitialTargetCoord + Lead_Offset();
	}

	Coord place = Bullet.PositionCoord;
	if (rules.Bombard.IsFreeFallOnTarget) {
		place.X = Bullet.TargetCoord.X;
		place.Y = Bullet.TargetCoord.Y;
		Bullet.Velocity.Set(0.0, 0.0, 0.0);
	} else {
		Set_Velocity(TrajMath::With_Length(TrajMath::To_Vector(Bullet.TargetCoord - place), rules.Fall_Speed()));
		Turn_For_Burst(FireAngle, FALLING_HALF_TURN);
		RemainingDistance += TrajMath::To_Int(TrajMath::Distance(Bullet.TargetCoord, place) + rules.Fall_Speed());
	}
	Turn_At(place);
}


// Puts the projectile where its fall begins. Its trails start again there, or they would mark the jump.
void BombardTrajectoryClass::Turn_At(Coord const & place)
{
	TypeList<AnimTypeClass const *> const & anims = Rules().Bombard.TurningPointAnims;
	AUTOTEST_LOG("trajectory %s falls from %d,%d,%d frame %d\n", Bullet.Class->Name(), place.X, place.Y, place.Z, (int)Frame);
	Bullet.LaserTrails.Reset();
	Bullet.Restart_Line_Trail();
	Bullet.PositionCoord = place;
	if (anims.Count() > 0) {
		AnimClass * const anim = new AnimClass(anims[Random_Pick(0, anims.Count() - 1)], place);
		if (HouseClass const * const owner = Owner()) {
			anim->OwnerHouse = (HousesType)owner->HeapID;
		}
	}
}


void BombardTrajectoryClass::Serialize(SaveStreamClass & stream)
{
	BASECLASS::Serialize(stream);
	stream.Serialize(Height);
	stream.Serialize(FallPercent);
	stream.Serialize(IsFalling);
	stream.Serialize(IsToFall);
	stream.Serialize(RemainingDistance);
	stream.Serialize(InitialTargetCoord);
	stream.Serialize(FireAngle);
}


unsigned int BombardTrajectoryClass::Add_To_Hash(unsigned int hash) const
{
	hash = BASECLASS::Add_To_Hash(hash);
	hash = Fnv_Add_U32(hash, RemainingDistance);
	return(Fnv_Add_U32(hash, (IsFalling ? 1 : 0) | (IsToFall ? 2 : 0)));
}
