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
#include "autotest.h"
#include "bullet.h"
#include "bullettype.h"
#include "cell.h"
#include "fnv.h"
#include "foot.h"
#include "globals.h"
#include "house.h"
#include "overtype.h"
#include "savestream.h"
#include "simmath.h"
#include "techno.h"
#include "warhead.h"

#include <algorithm>
#include <cmath>


// A rise of the ground that counts as a cliff: four levels, with room for an error.
static int const CLIFF_RISE = 4 * LEVEL_LEPTON_H - 32;


// Whether a projectile at this height meets a cliff on entering the cell from ground of the other height.
static bool Is_Cliff_Ahead(CellClass const & cell, int height, int ground_before)
{
	int const ground = cell.Height * LEVEL_LEPTON_H;
	return(height < ground && ground - ground_before > CLIFF_RISE);
}


void ParabolaTrajectoryClass::Init_Launch(void)
{
	BouncesLeft = Rules().Parabola.BounceTimes;

	// A negative DetonationDistance aims at the ground below a moving target.
	AbstractClass * const target = Bullet.TarCom;
	if (Rules().DetonationDistance < 0 && target != NULL && target->As_FootClass() != NULL && Map.Holds_Cell(target->Center_Coord())) {
		CellClass & cell = Map[target->Center_Coord()];
		Bullet.Assign_Target(&cell);
		Bullet.TargetCoord = cell.Center_Coord();
	}
}


TrajMath::ParabolaShot ParabolaTrajectoryClass::Shot(void) const
{
	TrajectoryRules const & rules = Rules();
	TrajMath::ParabolaShot shot;
	shot.Mode = rules.Parabola.OpenFireMode;
	shot.Speed = rules.Speed;
	if (rules.Parabola.ThrowHeight > 0) {
		shot.ThrowHeight = rules.Parabola.ThrowHeight;
	}
	shot.Degrees = rules.Parabola.LaunchAngle;
	shot.Gravity = Gravity();
	return(shot);
}


void ParabolaTrajectoryClass::Open_Fire(void)
{
	bool const leads = Rules().IsLeadTimeCalculate && Bullet.TarCom != NULL;
	Coord const target = leads ? Bullet.TarCom->Center_Coord() : Bullet.TargetCoord;
	Coord const source = leads ? Coord(Bullet.PositionCoord) : Bullet.Source_Coord();
	double const angle = Direction_Of_Fire(source, target);
	Bullet.TargetCoord = Adjusted_Aim(source, target, angle);

	TrajMath::ParabolaShot const shot = Shot();
	if (shot.Gravity <= TrajMath::TINY || Bullet.TargetCoord == source) {
		IsToDetonate = true;
		return;
	}

	TrajMath::Place aim = Bullet.TargetCoord;
	TrajMath::Vector velocity(0.0, 0.0, 0.0);
	if (leads && target != LastTargetCoord && shot.Meet(source, target, LastTargetCoord, aim, velocity)) {
		Bullet.TargetCoord = aim;
	} else {
		velocity = shot.Velocity(source, Bullet.TargetCoord);
	}
	Set_Velocity(velocity);

	bool const has_level_speed = shot.Mode == TrajMath::ParabolaMode::SPEED || shot.Mode == TrajMath::ParabolaMode::SPEED_AND_HEIGHT || shot.Mode == TrajMath::ParabolaMode::SPEED_AND_ANGLE;
	IsFast = (has_level_speed ? shot.Speed : TrajMath::Flat_Length(velocity.X, velocity.Y)) > CELL_LEPTON;
	Turn_For_Burst(angle);
}


bool ParabolaTrajectoryClass::Flight_AI(void)
{
	if (Has_Arrived() || !Map.Holds_Cell(Bullet.PositionCoord)) {
		return(true);
	}
	bool const bounces = IsToBounce;
	if (bounces && !Bounce(Map[Bullet.PositionCoord])) {
		return(true);
	}
	return(Fall_AI(bounces));
}


bool ParabolaTrajectoryClass::Has_Arrived(void) const
{
	if (IsToDetonate) {
		return(true);
	}
	TrajectoryRules const & rules = Rules();
	bool const sinks = Bullet.Velocity.Z < TrajMath::TINY;
	if (rules.DetonationHeight >= 0 && sinks && Bullet.PositionCoord.Z - Bullet.Source_Coord().Z < rules.DetonationHeight) {
		return(true);
	}

	double const limit = rules.Parabola.DetonationAngle;
	if (std::abs(limit) < TrajMath::TINY) {
		if (sinks) {
			return(true);
		}
	} else if (std::abs(limit) < 90.0) {
		double const flat = TrajMath::Flat_Length(Bullet.Velocity.X, Bullet.Velocity.Y);
		if (flat > TrajMath::TINY ? Bullet.Velocity.Z / flat < Sim_Tan(DEG_TO_RAD(limit)) : limit > TrajMath::TINY || sinks) {
			return(true);
		}
	}
	return(TrajMath::Distance(Bullet.TargetCoord, Bullet.PositionCoord) < rules.DetonationDistance);
}


// Throws the projectile back from the ground it has met. False when it goes off there, on water.
bool ParabolaTrajectoryClass::Bounce(CellClass const & cell)
{
	TrajectoryRules::ParabolaRules const & parabola = Rules().Parabola;
	if (cell.Land_Type() == LAND_WATER && !parabola.IsBounceOnWater) {
		return(false);
	}
	BouncesLeft--;
	IsToBounce = false;
	Set_Velocity(TrajMath::Bounced(ImpactVelocity, Ground_Normal(cell), parabola.BounceCoefficient));
	AUTOTEST_LOG("trajectory %s bounces at %d,%d,%d damage %d left %d frame %d\n", Bullet.Class->Name(), Bullet.PositionCoord.X, Bullet.PositionCoord.Y, Bullet.PositionCoord.Z, Bullet.Strength, BouncesLeft, (int)Frame);

	if (parabola.IsBounceDetonate) {
		Detonate_Warhead_At(Bullet.PositionCoord, NULL, Bullet.Warhead, Bullet.Strength, Bullet.Firer(), Owner(), true, Bullet.Warhead->IsBright);
	}
	// At least one point of damage stays, even with an attenuation of 0.
	int const left = TrajMath::To_Int(Bullet.Strength * parabola.BounceAttenuation);
	Bullet.Strength = left != 0 ? left : TrajMath::Sign(Bullet.Strength);
	return(true);
}


// The direction straight away from the surface the projectile has met: up from the ground or a ramp, or sideways from
// a cliff, whose run is judged from the cells beside it.
TrajMath::Vector ParabolaTrajectoryClass::Ground_Normal(CellClass const & cell) const
{
	TrajMath::Vector const up(0.0, 0.0, 1.0);
	if (cell.Ramp != 0) {
		return(TrajMath::Slope_Normal(cell.Ramp));
	}

	// The way back is no longer than a cell's diagonal.
	constexpr double DIAGONAL = 362.1;
	double const flat = TrajMath::Flat_Length(Bullet.Velocity.X, Bullet.Velocity.Y);
	TrajMath::Vector const back = flat > DIAGONAL ? TrajMath::Vector(Velocity() * (DIAGONAL / flat)) : Velocity();
	int const height = Bullet.PositionCoord.Z;
	int const ground_before = Map.Get_Height_GL(Bullet.PositionCoord - TrajMath::To_Place(back));
	if (!Is_Cliff_Ahead(cell, height, ground_before)) {
		return(up);
	}

	int const away_x = Bullet.Velocity.X > 0.0 ? -1 : 1;
	int const away_y = Bullet.Velocity.Y > 0.0 ? -1 : 1;
	auto const is_cliff = [&](int x, int y) {
		Coord const place = Cell(cell.CellID.X + x, cell.CellID.Y + y).As_Coord();
		return(Map.Holds_Cell(place) && Is_Cliff_Ahead(Map[place], height, ground_before));
	};

	enum {DIAGONAL_RUN, FLATTER_X, FLATTER_Y} run = DIAGONAL_RUN;
	if (is_cliff(away_x, 0)) {
		if (!is_cliff(0, away_y)) {
			if (!is_cliff(-away_x, away_y)) {
				return(TrajMath::Vector(0.0, away_y, 0.0));
			}
			run = FLATTER_Y;
		}
	} else if (is_cliff(away_x, -away_y)) {
		if (is_cliff(0, away_y)) {
			run = FLATTER_X;
		} else if (!is_cliff(-away_x, away_y)) {
			run = FLATTER_Y;
		}
	} else if (is_cliff(0, away_y)) {
		return(TrajMath::Vector(away_x, 0.0, 0.0));
	} else if (is_cliff(-away_x, away_y)) {
		run = FLATTER_X;
	}

	TrajMath::Vector const normal(run == FLATTER_X ? 2.0 * away_x : away_x, run == FLATTER_Y ? 2.0 * away_y : away_y, 0.0);
	return(TrajMath::With_Length(normal, 1.0));
}


// Lets gravity pull for a frame and looks where the step leads. True when the projectile goes off where it is, because
// it has bounced straight into the ground.
bool ParabolaTrajectoryClass::Fall_AI(bool has_bounced)
{
	Bullet.Velocity.Z -= Gravity();
	Coord const place = Bullet.PositionCoord;
	Coord const next = Next_Position();

	if (!IsFast) {
		int const ground = Map.Get_Height_GL(next);
		if (ground < next.Z) {
			return(false);
		}
		if (has_bounced) {
			return(true);
		}
		double const sink = std::abs(Bullet.Velocity.Z);
		Meet_Ground(sink > TrajMath::TINY ? std::abs(place.Z - ground) / sink : 1.0);
		return(false);
	}

	// A fast projectile may cross several cells in a frame.
	Cell const first = place.As_Cell();
	Cell const last = next.As_Cell();
	int const paces = std::max(std::abs(first.X - last.X), std::abs(first.Y - last.Y));
	if (paces == 0) {
		return(false);
	}
	Coord const step = TrajMath::To_Place(TrajMath::To_Vector(next - place) * (1.0 / paces));
	Coord at = place;
	for (int pace = 1; pace <= paces; pace++) {
		at += step;
		if (at.Z < Map.Get_Height_GL(at)) {
			if (has_bounced) {
				return(true);
			}
			Meet_Ground((pace - 0.5) / paces);
			return(false);
		}
		CellClass const & cell = Map[at];
		if (Bullet.Class->IsSubjectToWalls && cell.Overlay != OVERLAY_NONE && OverlayTypes[cell.Overlay]->IsWall) {
			Scale_Velocity((double)pace / paces);
			IsToDetonate = true;
			return(false);
		}
	}
	return(false);
}


// Ends the coming step at the ground, a share of the way along it. There the projectile bounces or goes off.
void ParabolaTrajectoryClass::Meet_Ground(double share)
{
	ImpactVelocity = Velocity();
	if (share < 1.0) {
		Scale_Velocity(share);
	}
	(BouncesLeft > 0 ? IsToBounce : IsToDetonate) = true;
}


void ParabolaTrajectoryClass::Prepare_Detonation(void)
{
	if (Rules().TargetSnapDistance > 0 && Snap_To_Target()) {
		return;
	}
	// A fast projectile may have gone through the ground.
	Coord place = Bullet.PositionCoord;
	int const ground = Map.Get_Height_GL(place);
	if (place.Z < ground) {
		place.Z = ground;
		Bullet.PositionCoord = place;
	}
}


void ParabolaTrajectoryClass::Serialize(SaveStreamClass & stream)
{
	BASECLASS::Serialize(stream);
	stream.Serialize(BouncesLeft);
	stream.Serialize(IsToDetonate);
	stream.Serialize(IsToBounce);
	stream.Serialize(IsFast);
	stream.Serialize(ImpactVelocity);
}


unsigned int ParabolaTrajectoryClass::Add_To_Hash(unsigned int hash) const
{
	hash = BASECLASS::Add_To_Hash(hash);
	hash = Fnv_Add_U32(hash, BouncesLeft);
	return(Fnv_Add_U32(hash, (IsToDetonate ? 1 : 0) | (IsToBounce ? 2 : 0) | (IsFast ? 4 : 0)));
}
