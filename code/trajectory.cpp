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
#include "_rules.h"
#include "animtype.h"
#include "bullet.h"
#include "bullettype.h"
#include "ccini.h"
#include "ccrand.h"
#include "crc.h"
#include "findmake.h"
#include "fnv.h"
#include "foot.h"
#include "globals.h"
#include "house.h"
#include "phobostarget.h"
#include "rules.h"
#include "savestream.h"
#include "simmath.h"
#include "techno.h"
#include "warhead.h"
#include "weapon.h"

#include <algorithm>
#include <cmath>
#include <cstdio>


namespace {

// The names of the kinds, as the Trajectory key and the names of the keys spell them.
constexpr PhobosRules::FlagName KIND_NAMES[] = {
	{"Straight", (unsigned)TrajectoryKind::STRAIGHT}, {"Bombard", (unsigned)TrajectoryKind::BOMBARD}, {"Parabola", (unsigned)TrajectoryKind::PARABOLA}
};

constexpr PhobosRules::FlagName FIRE_MODE_NAMES[] = {
	{"Speed", (unsigned)TrajMath::ParabolaMode::SPEED}, {"Height", (unsigned)TrajMath::ParabolaMode::HEIGHT},
	{"Angle", (unsigned)TrajMath::ParabolaMode::ANGLE}, {"SpeedAndHeight", (unsigned)TrajMath::ParabolaMode::SPEED_AND_HEIGHT},
	{"HeightAndAngle", (unsigned)TrajMath::ParabolaMode::HEIGHT_AND_ANGLE}, {"SpeedAndAngle", (unsigned)TrajMath::ParabolaMode::SPEED_AND_ANGLE}
};


// A distance in cells that may be negative, which CCINIClass::Get_Lepton takes for a missing key at -1.
int Get_Signed_Lepton(CCINIClass const & ini, char const * section, char const * entry, int fallback)
{
	return(ini.Is_Present(section, entry) ? TrajMath::To_Int(ini.Get_Double(section, entry, 0.0) * CELL_LEPTON) : fallback);
}


void Add_Place(CRCEngine & crc, TrajMath::Place const & place)
{
	crc(place.X);
	crc(place.Y);
	crc(place.Z);
}


void Add_Warhead(CRCEngine & crc, WarheadTypeClass const * warhead)
{
	crc(warhead != NULL ? warhead->Fetch_Heap_ID() : -1);
}

}


double TrajectoryRules::Fall_Speed(void) const
{
	return(std::abs(Bombard.FallSpeed) < TrajMath::TINY ? Speed : Bombard.FallSpeed);
}


void TrajectoryRules::Read_INI(std::optional<TrajectoryRules> & rules, CCINIClass const & ini, char const * section)
{
	constexpr unsigned NO_KIND = ~0u;
	unsigned const kind = Get_Phobos_Choice(ini, section, "Trajectory", NO_KIND, KIND_NAMES);
	if (kind != NO_KIND && (!rules || rules->Kind != (TrajectoryKind)kind)) {
		rules.emplace();
		rules->Kind = (TrajectoryKind)kind;
	}
	if (!rules) {
		return;
	}
	rules->Speed = std::max(ini.Get_Double(section, "Trajectory.Speed", rules->Speed), 0.001);
	rules->Read_Common(ini, section);
	switch (rules->Kind) {
		case TrajectoryKind::STRAIGHT:
			rules->Read_Straight(ini, section);
			break;
		case TrajectoryKind::BOMBARD:
			rules->Read_Bombard(ini, section);
			break;
		case TrajectoryKind::PARABOLA:
			rules->Read_Parabola(ini, section);
			break;
	}
}


void TrajectoryRules::Read_Common(CCINIClass const & ini, char const * section)
{
	char const * const kind = KIND_NAMES[(int)Kind].Name;
	char name[64];
	auto const key = [&](char const * format) {
		snprintf(name, sizeof(name), format, kind);
		return((char const *)name);
	};

	DetonationDistance = Get_Signed_Lepton(ini, section, key("Trajectory.%s.DetonationDistance"), DetonationDistance);
	TargetSnapDistance = Get_Signed_Lepton(ini, section, key("Trajectory.%s.TargetSnapDistance"), TargetSnapDistance);
	IsLeadTimeCalculate = ini.Get_Bool(section, key("Trajectory.%s.LeadTimeCalculate"), IsLeadTimeCalculate);
	OffsetCoord = ini.Get_Point(section, key("Trajectory.%s.OffsetCoord"), OffsetCoord);
	RotateCoord = ini.Get_Double(section, key("Trajectory.%s.RotateCoord"), RotateCoord);
	IsMirrorCoord = ini.Get_Bool(section, key("Trajectory.%s.MirrorCoord"), IsMirrorCoord);
	IsUseDisperseBurst = ini.Get_Bool(section, key("Trajectory.%s.UseDisperseBurst"), IsUseDisperseBurst);
	AxisOfRotation = ini.Get_Point(section, key("Trajectory.%s.AxisOfRotation"), AxisOfRotation);
	if (Kind != TrajectoryKind::PARABOLA) {
		IsSubjectToGround = ini.Get_Bool(section, key("Trajectory.%s.SubjectToGround"), IsSubjectToGround);
	}
	if (Kind != TrajectoryKind::STRAIGHT) {
		DetonationHeight = ini.Get_Int(section, key("Trajectory.%s.DetonationHeight"), DetonationHeight);
	}
}


void TrajectoryRules::Read_Straight(CCINIClass const & ini, char const * section)
{
	StraightRules & straight = Straight;
	straight.IsApplyRangeModifiers = ini.Get_Bool(section, "Trajectory.Straight.ApplyRangeModifiers", straight.IsApplyRangeModifiers);
	straight.IsPassThrough = ini.Get_Bool(section, "Trajectory.Straight.PassThrough", straight.IsPassThrough);
	straight.IsPassDetonate = ini.Get_Bool(section, "Trajectory.Straight.PassDetonate", straight.IsPassDetonate);
	straight.PassDetonateWarhead = TGet_Class(ini, section, "Trajectory.Straight.PassDetonateWarhead", straight.PassDetonateWarhead);
	straight.PassDetonateDamage = ini.Get_Int(section, "Trajectory.Straight.PassDetonateDamage", straight.PassDetonateDamage);
	straight.PassDetonateDelay = ini.Get_Int(section, "Trajectory.Straight.PassDetonateDelay", straight.PassDetonateDelay);
	straight.PassDetonateInitialDelay = ini.Get_Int(section, "Trajectory.Straight.PassDetonateInitialDelay", straight.PassDetonateInitialDelay);
	straight.IsPassDetonateLocal = ini.Get_Bool(section, "Trajectory.Straight.PassDetonateLocal", straight.IsPassDetonateLocal);
	straight.ProximityImpact = ini.Get_Int(section, "Trajectory.Straight.ProximityImpact", straight.ProximityImpact);
	straight.ProximityWarhead = TGet_Class(ini, section, "Trajectory.Straight.ProximityWarhead", straight.ProximityWarhead);
	straight.ProximityDamage = ini.Get_Int(section, "Trajectory.Straight.ProximityDamage", straight.ProximityDamage);
	straight.ProximityRadius = ini.Get_Lepton(section, "Trajectory.Straight.ProximityRadius", straight.ProximityRadius);
	straight.IsProximityDirect = ini.Get_Bool(section, "Trajectory.Straight.ProximityDirect", straight.IsProximityDirect);
	straight.IsProximityMedial = ini.Get_Bool(section, "Trajectory.Straight.ProximityMedial", straight.IsProximityMedial);
	straight.IsProximityAllies = ini.Get_Bool(section, "Trajectory.Straight.ProximityAllies", straight.IsProximityAllies);
	straight.IsProximityFlight = ini.Get_Bool(section, "Trajectory.Straight.ProximityFlight", straight.IsProximityFlight);
	straight.IsThroughVehicles = ini.Get_Bool(section, "Trajectory.Straight.ThroughVehicles", straight.IsThroughVehicles);
	straight.IsThroughBuilding = ini.Get_Bool(section, "Trajectory.Straight.ThroughBuilding", straight.IsThroughBuilding);
	straight.ConfineAtHeight = ini.Get_Int(section, "Trajectory.Straight.ConfineAtHeight", straight.ConfineAtHeight);
	straight.EdgeAttenuation = std::max(ini.Get_Double(section, "Trajectory.Straight.EdgeAttenuation", straight.EdgeAttenuation), 0.0);
	straight.CountAttenuation = std::max(ini.Get_Double(section, "Trajectory.Straight.CountAttenuation", straight.CountAttenuation), 0.0);
}


void TrajectoryRules::Read_Bombard(CCINIClass const & ini, char const * section)
{
	BombardRules & bombard = Bombard;
	bombard.Height = std::max(ini.Get_Double(section, "Trajectory.Bombard.Height", bombard.Height), 0.0);
	bombard.FallPercent = ini.Get_Double(section, "Trajectory.Bombard.FallPercent", bombard.FallPercent);
	bombard.FallPercentShift = ini.Get_Double(section, "Trajectory.Bombard.FallPercentShift", bombard.FallPercentShift);
	bombard.FallScatterMax = ini.Get_Lepton(section, "Trajectory.Bombard.FallScatter.Max", bombard.FallScatterMax);
	bombard.FallScatterMin = ini.Get_Lepton(section, "Trajectory.Bombard.FallScatter.Min", bombard.FallScatterMin);
	bombard.IsFallScatterLinear = ini.Get_Bool(section, "Trajectory.Bombard.FallScatter.Linear", bombard.IsFallScatterLinear);
	bombard.FallSpeed = ini.Get_Double(section, "Trajectory.Bombard.FallSpeed", bombard.FallSpeed);
	bombard.IsEarlyDetonation = ini.Get_Bool(section, "Trajectory.Bombard.EarlyDetonation", bombard.IsEarlyDetonation);
	bombard.IsFreeFallOnTarget = ini.Get_Bool(section, "Trajectory.Bombard.FreeFallOnTarget", bombard.IsFreeFallOnTarget);
	bombard.IsNoLaunch = ini.Get_Bool(section, "Trajectory.Bombard.NoLaunch", bombard.IsNoLaunch);
	bombard.TurningPointAnims = TGet_TypeList<AnimTypeClass>(ini, section, "Trajectory.Bombard.TurningPointAnims", bombard.TurningPointAnims);
}


void TrajectoryRules::Read_Parabola(CCINIClass const & ini, char const * section)
{
	ParabolaRules & parabola = Parabola;
	if (ini.Is_Present(section, "Trajectory.Parabola.OpenFireMode")) {
		parabola.OpenFireMode = (TrajMath::ParabolaMode)Get_Phobos_Choice(ini, section, "Trajectory.Parabola.OpenFireMode", (unsigned)TrajMath::ParabolaMode::SPEED, FIRE_MODE_NAMES);
	}
	parabola.ThrowHeight = ini.Get_Int(section, "Trajectory.Parabola.ThrowHeight", parabola.ThrowHeight);
	parabola.LaunchAngle = ini.Get_Double(section, "Trajectory.Parabola.LaunchAngle", parabola.LaunchAngle);
	parabola.DetonationAngle = ini.Get_Double(section, "Trajectory.Parabola.DetonationAngle", parabola.DetonationAngle);
	parabola.BounceTimes = ini.Get_Int(section, "Trajectory.Parabola.BounceTimes", parabola.BounceTimes);
	parabola.IsBounceOnWater = ini.Get_Bool(section, "Trajectory.Parabola.BounceOnWater", parabola.IsBounceOnWater);
	parabola.IsBounceDetonate = ini.Get_Bool(section, "Trajectory.Parabola.BounceDetonate", parabola.IsBounceDetonate);
	parabola.BounceAttenuation = ini.Get_Double(section, "Trajectory.Parabola.BounceAttenuation", parabola.BounceAttenuation);
	parabola.BounceCoefficient = ini.Get_Double(section, "Trajectory.Parabola.BounceCoefficient", parabola.BounceCoefficient);
}


// Submits every rule to the check that the machines of a match play by the same rules.
void TrajectoryRules::Compute_CRC(CRCEngine & crc) const
{
	crc((int)Kind);
	crc(Speed);
	crc(DetonationDistance);
	crc(TargetSnapDistance);
	crc(IsLeadTimeCalculate);
	Add_Place(crc, OffsetCoord);
	crc(RotateCoord);
	crc(IsMirrorCoord);
	crc(IsUseDisperseBurst);
	Add_Place(crc, AxisOfRotation);
	crc(IsSubjectToGround);
	crc(DetonationHeight);
	switch (Kind) {
		case TrajectoryKind::STRAIGHT:
			crc(Straight.IsApplyRangeModifiers);
			crc(Straight.IsPassThrough);
			crc(Straight.IsPassDetonate);
			Add_Warhead(crc, Straight.PassDetonateWarhead);
			crc(Straight.PassDetonateDamage);
			crc(Straight.PassDetonateDelay);
			crc(Straight.PassDetonateInitialDelay);
			crc(Straight.IsPassDetonateLocal);
			crc(Straight.ProximityImpact);
			Add_Warhead(crc, Straight.ProximityWarhead);
			crc(Straight.ProximityDamage);
			crc(Straight.ProximityRadius);
			crc(Straight.IsProximityDirect);
			crc(Straight.IsProximityMedial);
			crc(Straight.IsProximityAllies);
			crc(Straight.IsProximityFlight);
			crc(Straight.IsThroughVehicles);
			crc(Straight.IsThroughBuilding);
			crc(Straight.ConfineAtHeight);
			crc(Straight.EdgeAttenuation);
			crc(Straight.CountAttenuation);
			break;
		case TrajectoryKind::BOMBARD:
			crc(Bombard.Height);
			crc(Bombard.FallPercent);
			crc(Bombard.FallPercentShift);
			crc(Bombard.FallScatterMax);
			crc(Bombard.FallScatterMin);
			crc(Bombard.IsFallScatterLinear);
			crc(Bombard.FallSpeed);
			crc(Bombard.IsEarlyDetonation);
			crc(Bombard.IsFreeFallOnTarget);
			crc(Bombard.IsNoLaunch);
			crc(Bombard.TurningPointAnims.Count());
			break;
		case TrajectoryKind::PARABOLA:
			crc((int)Parabola.OpenFireMode);
			crc(Parabola.ThrowHeight);
			crc(Parabola.LaunchAngle);
			crc(Parabola.DetonationAngle);
			crc(Parabola.BounceTimes);
			crc(Parabola.IsBounceOnWater);
			crc(Parabola.IsBounceDetonate);
			crc(Parabola.BounceAttenuation);
			crc(Parabola.BounceCoefficient);
			break;
	}
}


void TrajectoryRules::Serialize(SaveStreamClass & stream)
{
	stream.Serialize(Kind);
	stream.Serialize(Speed);
	stream.Serialize(DetonationDistance);
	stream.Serialize(TargetSnapDistance);
	stream.Serialize(IsLeadTimeCalculate);
	stream.Serialize(OffsetCoord);
	stream.Serialize(RotateCoord);
	stream.Serialize(IsMirrorCoord);
	stream.Serialize(IsUseDisperseBurst);
	stream.Serialize(AxisOfRotation);
	stream.Serialize(IsSubjectToGround);
	stream.Serialize(DetonationHeight);
	stream.Serialize(Straight.IsApplyRangeModifiers);
	stream.Serialize(Straight.IsPassThrough);
	stream.Serialize(Straight.IsPassDetonate);
	stream.Serialize(Straight.PassDetonateWarhead);
	stream.Serialize(Straight.PassDetonateDamage);
	stream.Serialize(Straight.PassDetonateDelay);
	stream.Serialize(Straight.PassDetonateInitialDelay);
	stream.Serialize(Straight.IsPassDetonateLocal);
	stream.Serialize(Straight.ProximityImpact);
	stream.Serialize(Straight.ProximityWarhead);
	stream.Serialize(Straight.ProximityDamage);
	stream.Serialize(Straight.ProximityRadius);
	stream.Serialize(Straight.IsProximityDirect);
	stream.Serialize(Straight.IsProximityMedial);
	stream.Serialize(Straight.IsProximityAllies);
	stream.Serialize(Straight.IsProximityFlight);
	stream.Serialize(Straight.IsThroughVehicles);
	stream.Serialize(Straight.IsThroughBuilding);
	stream.Serialize(Straight.ConfineAtHeight);
	stream.Serialize(Straight.EdgeAttenuation);
	stream.Serialize(Straight.CountAttenuation);
	stream.Serialize(Bombard.Height);
	stream.Serialize(Bombard.FallPercent);
	stream.Serialize(Bombard.FallPercentShift);
	stream.Serialize(Bombard.FallScatterMax);
	stream.Serialize(Bombard.FallScatterMin);
	stream.Serialize(Bombard.IsFallScatterLinear);
	stream.Serialize(Bombard.FallSpeed);
	stream.Serialize(Bombard.IsEarlyDetonation);
	stream.Serialize(Bombard.IsFreeFallOnTarget);
	stream.Serialize(Bombard.IsNoLaunch);
	stream.Serialize(Bombard.TurningPointAnims);
	stream.Serialize(Parabola.OpenFireMode);
	stream.Serialize(Parabola.ThrowHeight);
	stream.Serialize(Parabola.LaunchAngle);
	stream.Serialize(Parabola.DetonationAngle);
	stream.Serialize(Parabola.BounceTimes);
	stream.Serialize(Parabola.IsBounceOnWater);
	stream.Serialize(Parabola.IsBounceDetonate);
	stream.Serialize(Parabola.BounceAttenuation);
	stream.Serialize(Parabola.BounceCoefficient);
}


static std::unique_ptr<TrajectoryClass> New_Trajectory(BulletClass & bullet, TrajectoryKind kind)
{
	switch (kind) {
		case TrajectoryKind::STRAIGHT:
			return(std::make_unique<StraightTrajectoryClass>(bullet));
		case TrajectoryKind::BOMBARD:
			return(std::make_unique<BombardTrajectoryClass>(bullet));
		case TrajectoryKind::PARABOLA:
			return(std::make_unique<ParabolaTrajectoryClass>(bullet));
	}
	return(nullptr);
}


std::unique_ptr<TrajectoryClass> TrajectoryClass::Create(BulletClass & bullet)
{
	return(New_Trajectory(bullet, bullet.Class->Trajectory->Kind));
}


void TrajectoryClass::Serialize_For(BulletClass & bullet, SaveStreamClass & stream)
{
	constexpr int NO_KIND = -1;
	int kind = bullet.Trajectory != nullptr && !stream.Is_Loading() ? (int)bullet.Class->Trajectory->Kind : NO_KIND;
	stream.Serialize(kind);
	if (stream.Is_Loading()) {
		bullet.Trajectory = kind != NO_KIND ? New_Trajectory(bullet, (TrajectoryKind)kind) : nullptr;
	}
	if (bullet.Trajectory != nullptr) {
		bullet.Trajectory->Serialize(stream);
	}
}


void TrajectoryClass::Serialize(SaveStreamClass & stream)
{
	stream.Serialize(IsSnappedToTarget);
	stream.Serialize(OffsetCoord);
	stream.Serialize(LastTargetCoord);
	stream.Serialize(CurrentBurst);
	stream.Serialize(CountOfBurst);
	stream.Serialize(LaunchWait);
}


unsigned int TrajectoryClass::Add_To_Hash(unsigned int hash) const
{
	hash = Fnv_Add_Bytes(hash, &Bullet.Velocity.X, sizeof(double));
	hash = Fnv_Add_Bytes(hash, &Bullet.Velocity.Y, sizeof(double));
	hash = Fnv_Add_Bytes(hash, &Bullet.Velocity.Z, sizeof(double));
	for (Coord const & coord : {Coord(Bullet.PositionCoord), Bullet.TargetCoord, LastTargetCoord}) {
		hash = Fnv_Add_U32(hash, coord.X);
		hash = Fnv_Add_U32(hash, coord.Y);
		hash = Fnv_Add_U32(hash, coord.Z);
	}
	hash = Fnv_Add_U32(hash, Bullet.Strength);
	return(Fnv_Add_U32(hash, LaunchWait));
}


unsigned int Hash_Trajectories(unsigned int hash)
{
	for (int index = 0; index < Bullets.Count(); index++) {
		if (Bullets[index]->Trajectory != nullptr) {
			hash = Bullets[index]->Trajectory->Add_To_Hash(hash);
		}
	}
	return(hash);
}


void TrajectoryClass::Launch(void)
{
	LastTargetCoord = Bullet.TargetCoord;
	OffsetCoord = Rules().OffsetCoord;
	Bullet.Velocity.Set(0.0, 0.0, 0.0);
	if (Bullet.Weapon != NULL) {
		CountOfBurst = Bullet.Weapon->Burst;
	}
	if (TechnoClass const * const firer = Bullet.Firer()) {
		CurrentBurst = firer->BurstIndex;
		if (Rules().IsMirrorCoord && CurrentBurst % 2 == 1) {
			OffsetCoord.Y = -OffsetCoord.Y;
		}
	}
	Init_Launch();

	if (Waits_For_Lead()) {
		LaunchWait = 2;
	} else {
		Open_Fire();
	}
}


bool TrajectoryClass::AI(void)
{
	if (LaunchWait != 0) {
		// An object still moves after a shot at it in the same frame, so its speed is known only in the second frame.
		if (LaunchWait == 2 && Bullet.TarCom != NULL) {
			LastTargetCoord = Bullet.TarCom->Center_Coord();
			LaunchWait = 1;
			return(false);
		}
		LaunchWait = 0;
		Open_Fire();
	}
	return(Flight_AI());
}


bool TrajectoryClass::Waits_For_Lead(void) const
{
	return(Rules().IsLeadTimeCalculate && Bullet.TarCom != NULL && Bullet.TarCom->As_FootClass() != NULL);
}


TrajectoryRules const & TrajectoryClass::Rules(void) const
{
	return(*Bullet.Class->Trajectory);
}


HouseClass * TrajectoryClass::Owner(void) const
{
	return(Bullet.Firer() != NULL ? Bullet.Firer()->House : Bullet.CreditedHouse);
}


double TrajectoryClass::Gravity(void) const
{
	return(Bullet.Class->Pull());
}


double TrajectoryClass::Direction_Of_Fire(Coord const & source, Coord const & target) const
{
	// A projectile that starts at its target, as a piece of another one may, flies away from the firer.
	Coord const from = !Rules().IsLeadTimeCalculate && target == source && Bullet.Firer() != NULL ? Bullet.Firer()->Center_Coord() : source;
	return(Sim_Atan2((double)(target.Y - from.Y), (double)(target.X - from.X)));
}


Coord TrajectoryClass::Adjusted_Aim(Coord const & source, Coord const & target, double angle) const
{
	Coord aim = target + TrajMath::Turned_Offset(OffsetCoord, angle);
	if (Bullet.Class->IsInaccurate) {
		BulletTypeClass const & type = *Bullet.Class;
		double const share = 0.0004 * TrajMath::Distance(source, aim);
		int const least = TrajMath::To_Int(share * std::max(type.BallisticScatterMin, 0));
		int const most = TrajMath::To_Int(share * (type.BallisticScatterMax >= 0 ? type.BallisticScatterMax : Rule->BallisticScatter));
		aim = Coord_Scatter(aim, Random_Pick(least, most));
	}
	return(aim);
}


TrajMath::Vector TrajectoryClass::Velocity(void) const
{
	return(TrajMath::Vector(Bullet.Velocity.X, Bullet.Velocity.Y, Bullet.Velocity.Z));
}


void TrajectoryClass::Set_Velocity(TrajMath::Vector const & velocity)
{
	Bullet.Velocity.Set(velocity.X, velocity.Y, velocity.Z);
}


void TrajectoryClass::Scale_Velocity(double share)
{
	Bullet.Velocity *= share;
}


void TrajectoryClass::Turn_For_Burst(double angle, double degrees_per_half_turn)
{
	TrajectoryRules const & rules = Rules();
	if (rules.IsUseDisperseBurst) {
		return;
	}
	TrajMath::BurstSpread spread;
	spread.Degrees = rules.RotateCoord;
	spread.IsMirrored = rules.IsMirrorCoord;
	spread.Axis = rules.AxisOfRotation;
	spread.Burst = CurrentBurst;
	spread.Count = CountOfBurst;
	Set_Velocity(TrajMath::Spread_Burst(Velocity(), spread, angle, degrees_per_half_turn));
}


Coord TrajectoryClass::Next_Position(void) const
{
	return(Bullet.PositionCoord + TrajMath::To_Place(Velocity()));
}


bool TrajectoryClass::Snap_To_Target(void)
{
	ObjectClass const * const target = Bullet.TarCom != NULL ? Bullet.TarCom->As_ObjectClass() : NULL;
	Coord const place = target != NULL ? target->Center_Coord() : Bullet.Fuse_Coord();
	if (TrajMath::Distance(place, Bullet.PositionCoord) > Rules().TargetSnapDistance) {
		return(false);
	}
	IsSnappedToTarget = true;
	Bullet.PositionCoord = place;
	return(true);
}
