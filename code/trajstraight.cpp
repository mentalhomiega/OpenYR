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
#include "building.h"
#include "bullet.h"
#include "bullettype.h"
#include "cell.h"
#include "fnv.h"
#include "globals.h"
#include "house.h"
#include "overtype.h"
#include "phobosobject.h"
#include "savestream.h"
#include "simmath.h"
#include "techno.h"
#include "warhead.h"
#include "weapon.h"

#include <algorithm>
#include <climits>
#include <cmath>


namespace {

// How far below the ground a projectile may be before it counts as buried.
constexpr int GROUND_MARGIN = 16;
// Frames for which a projectile does not strike the same object again.
constexpr int STRIKE_PAUSE = 20;
// A rise of the ground that counts as a cliff: four levels, with room for an error.
int const CLIFF_RISE = 4 * LEVEL_LEPTON_H - 32;


int Cell_Ground(CellClass const & cell)
{
	return(cell.Height * LEVEL_LEPTON_H + (cell.IsUnderBridge ? BRIDGE_LEPTON_HEIGHT : 0));
}


bool Is_Hidden_Building(TechnoClass const * techno)
{
	BuildingClass const * const building = techno->As_BuildingClass();
	return(building != NULL && building->Class->IsInvisibleInGame);
}


// Whether ThroughVehicles=no or ThroughBuilding=no makes the object an obstacle. Infantry never are.
bool Stops_Projectile(TrajectoryRules::StraightRules const & rules, TechnoClass const * techno)
{
	BuildingClass const * const building = techno->As_BuildingClass();
	if (building != NULL) {
		return(building->Class->Is_Single_Cell_Vehicle() ? !rules.IsThroughVehicles : !rules.IsThroughBuilding);
	}
	return(!rules.IsThroughVehicles && techno->RTTI != RTTI_INFANTRY);
}

}


void StraightTrajectoryClass::Init_Launch(void)
{
	TrajectoryRules const & rules = Rules();
	TechnoClass const * const firer = Bullet.Firer();
	DetonationDistance = rules.DetonationDistance;
	PassDetonateDamage = rules.Straight.PassDetonateDamage;
	ProximityImpact = rules.Straight.ProximityImpact;
	ProximityDamage = rules.Straight.ProximityDamage;
	PassDetonateTimer.Start(Frame, std::max(rules.Straight.PassDetonateInitialDelay, 0));

	if (Bullet.Weapon != NULL) {
		AttenuationRange = Bullet.Weapon->Range;
		if (rules.Straight.IsApplyRangeModifiers && firer != NULL) {
			auto const & effects = firer->AttachedEffects.Phobos;
			int const distance = effects.Weapon_Range(std::abs(DetonationDistance), Bullet.Weapon);
			DetonationDistance = DetonationDistance >= 0 ? distance : -distance;
			AttenuationRange = effects.Weapon_Range(AttenuationRange, Bullet.Weapon);
		}
	}
	if (firer != NULL) {
		FirepowerMultiplier = Firer_Damage_Multiplier(firer);
	}
}


void StraightTrajectoryClass::Open_Fire(void)
{
	TrajectoryRules const & rules = Rules();
	Coord target = Bullet.TargetCoord;
	Coord source = Bullet.Source_Coord();
	if (rules.IsLeadTimeCalculate && Bullet.TarCom != NULL) {
		target = Bullet.TarCom->Center_Coord();
		source = Bullet.PositionCoord;
		target += (target - LastTargetCoord) * TrajMath::Lead_Frames(source, target, LastTargetCoord, rules.Speed);
	}

	double const angle = Direction_Of_Fire(source, target);
	target = Adjusted_Aim(source, target, angle);

	double const distance = TrajMath::Distance(source, target);
	if (!rules.Straight.IsPassThrough) {
		RemainingDistance += TrajMath::To_Int(distance + rules.Speed);
	} else if (DetonationDistance > 0) {
		RemainingDistance += TrajMath::To_Int(DetonationDistance + rules.Speed);
	} else if (DetonationDistance < 0) {
		RemainingDistance += TrajMath::To_Int(distance - DetonationDistance + rules.Speed);
	} else {
		RemainingDistance = INT_MAX;
	}

	Bullet.TargetCoord = target;
	bool const stays_level = rules.Straight.ConfineAtHeight > 0 && rules.Straight.IsPassDetonateLocal;
	Set_Velocity(TrajMath::Vector(target.X - source.X, target.Y - source.Y, stays_level ? 0.0 : Climb(Bullet.Source_Coord(), target)));
	Turn_For_Burst(angle);

	if (Velocity().Length() > TrajMath::TINY) {
		Set_Velocity(TrajMath::With_Length(Velocity(), rules.Speed));
	} else {
		RemainingDistance = 0;
	}
}


// How far the projectile climbs over the way to its target. One that flies on behind a target at the firer's own height
// is aimed so that it reaches the ground where its flight ends.
double StraightTrajectoryClass::Climb(Coord const & source, Coord const & target) const
{
	int const climb = target.Z - source.Z;
	if (!Rules().Straight.IsPassThrough) {
		return(climb);
	}
	int const source_ground = Bullet.Firer() != NULL ? Cell_Ground(Map[Bullet.Firer()->PositionCoord]) : source.Z;
	ObjectClass const * const object = Bullet.TarCom != NULL ? Bullet.TarCom->As_ObjectClass() : NULL;
	int const target_ground = object != NULL ? Cell_Ground(Map[object->PositionCoord]) : target.Z;
	if (source_ground != target_ground && std::abs(climb) > 32) {
		return(climb);
	}
	if (DetonationDistance == 0) {
		return(0.0);
	}
	double const distance = TrajMath::Flat_Length(target.X - source.X, target.Y - source.Y);
	double const whole = DetonationDistance < 0 ? distance - DetonationDistance : DetonationDistance;
	return(TrajMath::To_Int(climb * (distance / whole)));
}


bool StraightTrajectoryClass::Flight_AI(void)
{
	TrajectoryRules const & rules = Rules();
	if (Has_Arrived()) {
		return(true);
	}
	Slow_For_Obstacle();
	if (rules.Straight.IsPassDetonate) {
		Pass_Blast();
	}
	if (ProximityImpact != 0 && rules.Straight.ProximityRadius > 0) {
		Proximity_Blasts();
	}
	if (rules.Speed < CELL_LEPTON && rules.Straight.ConfineAtHeight > 0 && !Keep_Height()) {
		return(true);
	}
	if (Obstacle != NULL) {
		Strike_Obstacle();
		Obstacle = NULL;
	}
	return(false);
}


bool StraightTrajectoryClass::Has_Arrived(void)
{
	TrajectoryRules const & rules = Rules();
	if (IsBlocked) {
		return(true);
	}
	RemainingDistance -= TrajMath::To_Int(rules.Speed);
	if (RemainingDistance < 0) {
		return(true);
	}
	if (!rules.Straight.IsPassThrough && TrajMath::Distance(Bullet.TargetCoord, Bullet.PositionCoord) < DetonationDistance) {
		return(true);
	}
	if (rules.IsSubjectToGround && Map.Get_Height_GL(Bullet.PositionCoord) >= Bullet.PositionCoord.Z + GROUND_MARGIN) {
		return(true);
	}
	return(!Map.Holds_Cell(Bullet.PositionCoord));
}


// Shortens the coming step, so that the projectile neither passes its destination nor goes through an obstacle.
void StraightTrajectoryClass::Slow_For_Obstacle(void)
{
	TrajectoryRules const & rules = Rules();
	bool const checks_objects = !rules.Straight.IsThroughBuilding || !rules.Straight.IsThroughVehicles;
	double distance = RemainingDistance;
	bool slows = distance < rules.Speed;

	if (rules.Speed < CELL_LEPTON) {
		if (checks_objects && Is_Blocked_In(Map[Bullet.PositionCoord])) {
			distance = 0.0;
			slows = true;
		}
	} else if (checks_objects || rules.IsSubjectToGround || Bullet.Class->IsSubjectToWalls) {
		if (std::optional<double> const blocked = Obstacle_Distance(checks_objects)) {
			distance = *blocked;
			slows = true;
		}
	}

	if (slows) {
		RemainingDistance = 0;
		distance += 32.0;
		if (distance < rules.Speed) {
			Scale_Velocity(distance / rules.Speed);
		}
	}
}


// A fast projectile crosses more than a cell in a frame: the distance to what stops it on the way, if anything does.
std::optional<double> StraightTrajectoryClass::Obstacle_Distance(bool checks_objects)
{
	Coord const start = Bullet.PositionCoord;
	Coord const end = Next_Position();
	Cell const first = start.As_Cell();
	Cell const last = end.As_Cell();
	int const paces = std::max(std::abs(first.X - last.X), std::abs(first.Y - last.Y));
	if (paces == 0) {
		return(std::nullopt);
	}
	Coord const step = TrajMath::To_Place(TrajMath::To_Vector(end - start) * (1.0 / paces));
	Coord at = start;
	for (int pace = 0; pace < paces; pace++) {
		CellClass const & cell = Map[at];
		bool const is_wall = Bullet.Class->IsSubjectToWalls && cell.Overlay != OVERLAY_NONE && OverlayTypes[cell.Overlay]->IsWall;
		bool const is_ground = Rules().IsSubjectToGround && at.Z + GROUND_MARGIN < Map.Get_Height_GL(at);
		if (is_ground || is_wall || (checks_objects && Is_Blocked_In(cell))) {
			return(TrajMath::Distance(at, start));
		}
		at += step;
	}
	return(std::nullopt);
}


// Whether an object in the cell stops the projectile. The firer's friends do not, unless one is the target.
bool StraightTrajectoryClass::Is_Blocked_In(CellClass const & cell)
{
	HouseClass const * const owner = Owner();
	for (ObjectClass * object = cell.Cell_Occupier(cell.IsUnderBridge); object != NULL; object = object->Next) {
		TechnoClass * const techno = object->As_TechnoClass();
		if (techno == NULL || (owner != NULL && owner->Is_Ally(techno->House) && techno != Bullet.TarCom) || Is_Hidden_Building(techno)) {
			continue;
		}
		if (Stops_Projectile(Rules().Straight, techno)) {
			Obstacle = techno;
			IsBlocked = true;
			return(true);
		}
	}
	return(false);
}


// The object in the way becomes the target, and takes the proximity blast as well.
void StraightTrajectoryClass::Strike_Obstacle(void)
{
	Coord const place = Obstacle->Center_Coord();
	double const distance = TrajMath::Distance(place, Bullet.PositionCoord);
	double const speed = Velocity().Length();
	Bullet.Assign_Target(Obstacle);
	Bullet.TargetCoord = place;
	if (speed > TrajMath::TINY && distance < speed) {
		Scale_Velocity(distance / speed);
	}
	if (ProximityImpact != 0 && Rules().Straight.ProximityWarhead != NULL) {
		Strike(Obstacle);
	}
}


void StraightTrajectoryClass::Strike(TechnoClass * techno)
{
	TrajectoryRules::StraightRules const & straight = Rules().Straight;
	WarheadTypeClass const * const warhead = straight.ProximityWarhead;
	int damage = Damage_At(ProximityDamage, straight.IsProximityMedial ? NULL : techno, false);
	AUTOTEST_LOG("trajectory strike %s damage %d frame %d\n", techno->TClass->Name(), damage, (int)Frame);
	if (straight.IsProximityDirect) {
		techno->Take_Damage(damage, 0, warhead, Bullet.Firer(), false, false, Owner());
	} else if (straight.IsProximityMedial) {
		Detonate_Warhead_At(Bullet.PositionCoord, NULL, warhead, damage, Bullet.Firer(), Owner(), true, warhead->IsBright);
	} else {
		Detonate_Warhead_At(techno->Center_Coord(), techno, warhead, damage, Bullet.Firer(), Owner(), true, warhead->IsBright);
	}
	Lose_Damage();
}


// CountAttenuation: each blast on the way takes its share of all the damage that is left.
void StraightTrajectoryClass::Lose_Damage(void)
{
	double const ratio = Rules().Straight.CountAttenuation;
	Bullet.Strength = TrajMath::Damage_After_Hit(Bullet.Strength, ratio);
	ProximityDamage = TrajMath::Damage_After_Hit(ProximityDamage, ratio);
	PassDetonateDamage = TrajMath::Damage_After_Hit(PassDetonateDamage, ratio);
}


void StraightTrajectoryClass::Pass_Blast(void)
{
	TrajectoryRules::StraightRules const & straight = Rules().Straight;
	WarheadTypeClass const * const warhead = straight.PassDetonateWarhead;
	if (warhead == NULL || PassDetonateTimer.Time_Left(Frame) > 0) {
		return;
	}
	PassDetonateTimer.Start(Frame, std::max(straight.PassDetonateDelay, 1));
	Coord place = Bullet.PositionCoord;
	if (straight.IsPassDetonateLocal) {
		place.Z = Map.Get_Height_GL(place);
	}
	int const damage = Damage_At(PassDetonateDamage, NULL, false);
	AUTOTEST_LOG("trajectory pass blast %s damage %d at %d,%d,%d frame %d\n", warhead->Name(), damage, place.X, place.Y, place.Z, (int)Frame);
	Detonate_Warhead_At(place, NULL, warhead, damage, Bullet.Firer(), Owner(), true, warhead->IsBright);
	Lose_Damage();
}


// The objects within ProximityRadius of the way the projectile covers in the next frame.
std::vector<TechnoClass *> StraightTrajectoryClass::Objects_Beside_Path(void) const
{
	TrajectoryRules::StraightRules const & straight = Rules().Straight;
	HouseClass const * const owner = Owner();
	TrajMath::Vector const step = TrajMath::To_Vector(TrajMath::To_Place(Velocity()));
	double const step_squared = step.Dot_Product(step);
	std::vector<TechnoClass *> found;

	auto const consider = [&](TechnoClass * techno) {
		if (!techno->IsActive || techno->IsInLimbo || techno->Strength <= 0 || techno->IsSinking || Is_Hidden_Building(techno)) {
			return;
		}
		if (!straight.IsProximityAllies && owner != NULL && owner->Is_Ally(techno->House) && techno != Bullet.TarCom) {
			return;
		}
		// Only what lies between the present place and the next one counts.
		TrajMath::Vector const place = TrajMath::To_Vector(techno->Center_Coord());
		TrajMath::Vector const ahead = place - TrajMath::To_Vector(Bullet.PositionCoord);
		TrajMath::Vector const left = ahead - step;
		if ((place - TrajMath::To_Vector(Bullet.Source_Coord())).Dot_Product(step) < 0 || left.Dot_Product(step) > 0) {
			return;
		}
		double const distance = step_squared > TrajMath::TINY ? TrajMath::Vector(ahead.Cross_Product(left)).Length() / Sim_Sqrt(step_squared) : ahead.Length();
		if (distance > straight.ProximityRadius && (techno->RTTI != RTTI_BUILDING || techno->In_Air())) {
			return;
		}
		if (std::find(found.begin(), found.end(), techno) == found.end()) {
			found.push_back(techno);
		}
	};

	for (TrajMath::CellPoint const & point : TrajMath::Cells_Beside_Path(Bullet.PositionCoord, Velocity(), straight.ProximityRadius)) {
		Coord const middle = Cell(point.X, point.Y).As_Coord();
		if (point.X < 0 || point.Y < 0 || !Map.Holds_Cell(middle)) {
			continue;
		}
		CellClass const & cell = Map[middle];
		for (ObjectClass * object = cell.Cell_Occupier(cell.IsUnderBridge); object != NULL; object = object->Next) {
			if (TechnoClass * const techno = object->As_TechnoClass()) {
				consider(techno);
			}
		}
	}
	if (straight.IsProximityFlight) {
		for (int index = 0; index < Technos.Count(); index++) {
			if (Technos[index]->In_Air()) {
				consider(Technos[index]);
			}
		}
	}
	return(found);
}


// Strikes the objects beside the way, each one once. The last strike ProximityImpact allows ends the flight there.
void StraightTrajectoryClass::Proximity_Blasts(void)
{
	TrajectoryRules::StraightRules const & straight = Rules().Straight;
	if (straight.ProximityWarhead == NULL) {
		return;
	}
	std::vector<TechnoClass *> const beside = Objects_Beside_Path();

	if (Bullet.Firer() != NULL) {
		Struck[Bullet.Firer()->Fetch_ID()] = STRIKE_PAUSE;
	}
	std::erase_if(Struck, [](auto & entry) {return(entry.second-- <= 0);});

	std::vector<TechnoClass *> targets;
	for (TechnoClass * techno : beside) {
		int const id = techno->Fetch_ID();
		if (!Struck.contains(id)) {
			targets.push_back(techno);
		}
		Struck[id] = STRIKE_PAUSE;
	}

	if (ProximityImpact > 0 && (int)targets.size() > ProximityImpact) {
		Coord const source = Bullet.Source_Coord();
		std::sort(targets.begin(), targets.end(), [&source](TechnoClass const * one, TechnoClass const * other) {
			long long const near_one = one->Center_Coord().Distance_Squared(source);
			long long const near_other = other->Center_Coord().Distance_Squared(source);
			return(near_one != near_other ? near_one < near_other : one->Fetch_ID() < other->Fetch_ID());
		});
	}

	for (TechnoClass * techno : targets) {
		if (techno == Obstacle) {
			break;
		}
		if (ProximityImpact == 1) {
			Obstacle = techno;
			IsBlocked = true;
			break;
		}
		// An earlier blast may have destroyed it; an obstacle is dealt with when the projectile reaches it.
		if (!techno->IsActive || techno->IsInLimbo || Stops_Projectile(straight, techno)) {
			continue;
		}
		Strike(techno);
		if (ProximityImpact > 0) {
			ProximityImpact--;
		}
	}
}


// The damage after EdgeAttenuation at the object, or where the projectile is.
int StraightTrajectoryClass::Damage_At(int damage, TechnoClass const * techno, bool is_own) const
{
	double const edge = Rules().Straight.EdgeAttenuation;
	if (damage == 0 || edge == 1.0) {
		return(damage);
	}
	double const distance = TrajMath::Distance(techno != NULL ? techno->Center_Coord() : Coord(Bullet.PositionCoord), Bullet.Source_Coord());
	double const left = damage * (is_own ? 1.0 : FirepowerMultiplier) * TrajMath::Edge_Share(edge, distance, AttenuationRange);
	int const whole = TrajMath::To_Int(left);
	return(whole == 0 && edge > 0.0 ? TrajMath::Sign(left) : whole);
}


// ConfineAtHeight: bends the flight to that height above the ground or the bridge ahead. False at a cliff that stops
// the projectile.
bool StraightTrajectoryClass::Keep_Height(void)
{
	TrajectoryRules const & rules = Rules();
	Coord const next = Next_Position();
	int rise = Map.Get_Height_GL(next) - next.Z;
	if (Map[next].IsUnderBridge && std::abs(rise + BRIDGE_LEPTON_HEIGHT) < std::abs(rise)) {
		rise += BRIDGE_LEPTON_HEIGHT;
	}
	if (std::abs(rise) >= CLIFF_RISE && Bullet.Class->IsSubjectToCliffs) {
		return(false);
	}
	Bullet.Velocity.Z += rise + rules.Straight.ConfineAtHeight;
	if (!rules.Straight.IsPassDetonateLocal) {
		if (Velocity().Length() <= TrajMath::TINY) {
			return(false);
		}
		Set_Velocity(TrajMath::With_Length(Velocity(), rules.Speed));
	}
	return(true);
}


void StraightTrajectoryClass::Prepare_Detonation(void)
{
	TrajectoryRules const & rules = Rules();
	Bullet.Strength = Damage_At(Bullet.Strength, Bullet.TarCom != NULL ? Bullet.TarCom->As_TechnoClass() : NULL, true);
	if (rules.Straight.IsPassDetonateLocal) {
		Coord place = Bullet.PositionCoord;
		place.Z = Map.Get_Height_GL(place);
		Bullet.PositionCoord = place;
	}
	if (!rules.Straight.IsPassThrough && rules.TargetSnapDistance > 0) {
		Snap_To_Target();
	}
}


void StraightTrajectoryClass::Serialize(SaveStreamClass & stream)
{
	BASECLASS::Serialize(stream);
	stream.Serialize(DetonationDistance);
	stream.Serialize(PassDetonateDamage);
	stream.Serialize(PassDetonateTimer.StartFrame);
	stream.Serialize(PassDetonateTimer.Duration);
	stream.Serialize(ProximityImpact);
	stream.Serialize(ProximityDamage);
	stream.Serialize(RemainingDistance);
	stream.Serialize(IsBlocked);
	stream.Serialize(FirepowerMultiplier);
	stream.Serialize(AttenuationRange);

	std::vector<std::pair<int, int>> struck(Struck.begin(), Struck.end());
	stream.Serialize(struck);
	Struck = std::map<int, int>(struck.begin(), struck.end());
}


unsigned int StraightTrajectoryClass::Add_To_Hash(unsigned int hash) const
{
	hash = BASECLASS::Add_To_Hash(hash);
	for (int const value : {ProximityImpact, ProximityDamage, PassDetonateDamage, RemainingDistance, PassDetonateTimer.Time_Left(Frame), (int)IsBlocked}) {
		hash = Fnv_Add_U32(hash, value);
	}
	for (auto const & [id, frames] : Struck) {
		hash = Fnv_Add_U32(Fnv_Add_U32(hash, id), frames);
	}
	return(hash);
}
