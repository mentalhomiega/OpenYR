/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-only
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
// Parts adapted from Phobos (https://github.com/Phobos-developers/Phobos), src/Ext/Techno and src/Ext/TechnoType, GPL-3.0-only.

#include "always.h"

#include "phobostechno.h"

#include "_map.h"
#include "_rules.h"
#include "aircraft.h"
#include "airctype.h"
#include "animtype.h"
#include "ccini.h"
#include "cell.h"
#include "crc.h"
#include "optionalkeys.h"
#include "phobosrules.h"
#include "phobostarget.h"
#include "autotest.h"
#include "capture.h"
#include "findmake.h"
#include "foot.h"
#include "globals.h"
#include "house.h"
#include "inline.h"
#include "map.h"
#include "houstype.h"
#include "infatype.h"
#include "rules.h"
#include "savestream.h"
#include "strutil.h"
#include "suprkeys.h"
#include "techno.h"
#include "techtype.h"
#include "temporal.h"
#include "tracker.h"
#include "typeconvert.h"
#include "unittype.h"
#include "warhead.h"
#include "weapon.h"

#include <algorithm>
#include <type_traits>


namespace {

// A list of types; a name that no list mentions makes a new type, as for the original lists.
template<class T>
void Read_Types(CCINIClass const & ini, char const * section, char const * entry, TypeList<T const *> & list)
{
	std::string const value = ini.Get_String(section, entry);
	if (value.empty()) {
		return;
	}
	list.Clear();
	for (std::string const & name : Split_List(value, ',', " \t", true)) {
		if (T const * type = T::Find_Or_Make(name.c_str())) {
			list.Add(type);
		}
	}
}


// The type a key names, of the same kind as the type that has the key.
TechnoTypeClass const * Read_Type_Of_Kind(CCINIClass const & ini, char const * section, char const * entry, TechnoTypeClass const * fallback, RTTIType kind)
{
	switch (kind) {
		case RTTI_UNITTYPE:
			return(TGet_Class(ini, section, entry, static_cast<UnitTypeClass const *>(fallback)));
		case RTTI_INFANTRYTYPE:
			return(TGet_Class(ini, section, entry, static_cast<InfantryTypeClass const *>(fallback)));
		case RTTI_AIRCRAFTTYPE:
			return(TGet_Class(ini, section, entry, static_cast<AircraftTypeClass const *>(fallback)));
		default:
			return(fallback);
	}
}


// Adds one value of the rules to the check that the machines of a network game play by the same ones.
struct ChecksumAdder
{
	CRCEngine & CRC;

	void operator()(bool value) const {CRC(value);}
	void operator()(int value) const {CRC(value);}
	void operator()(unsigned value) const {CRC((int)value);}
	void operator()(double value) const {CRC(value);}
	void operator()(TPoint2D<int> const & value) const {CRC(value.X); CRC(value.Y);}
	void operator()(TPoint3D<int> const & value) const {CRC(value.X); CRC(value.Y); CRC(value.Z);}

	template<class T>
	void operator()(T * const & type) const {CRC(type != nullptr);}

	template<class T>
	void operator()(TypeList<T> const & list) const {CRC(list.Count());}

	template<class T>
	void operator()(std::vector<T> const & list) const
	{
		CRC((int)list.size());
		for (T const & value : list) {
			(*this)(value);
		}
	}

	template<class T>
	void operator()(std::optional<T> const & value) const
	{
		CRC(value.has_value());
		if (value) {
			(*this)(*value);
		}
	}
};

}


template<class KEYS, class VISITOR>
void PhobosTechnoKeys::Visit(KEYS & keys, VISITOR && visit)
{
	visit(keys.IsSpawnerRangeLimited);
	visit(keys.SpawnerExtraRange);
	visit(keys.SpawnerDelay);
	visit(keys.SpawnerAttacksAtOnce);
	visit(keys.SpawnerUsesTurretFacing);
	visit(keys.SpawnerRecycleRange);
	visit(keys.SpawnerRecycleAnims);
	visit(keys.SpawnerRecyclePoint);
	visit(keys.SpawnerRecyclesOnTurret);
	visit(keys.InitialSpawns);
	visit(keys.SpawnQueue);
	visit(keys.AmmoConvertMinimum);
	visit(keys.AmmoConvertMaximum);
	visit(keys.AmmoConvertType);
	visit(keys.HealthConvertAbove);
	visit(keys.HealthConvertBelow);
	visit(keys.HealthConvertType);
	visit(keys.ComputerOwnedType);
	visit(keys.HumanOwnedType);
	visit(keys.SoldierDeployType);
	visit(keys.SoldierUndeployType);
	visit(keys.ConvertResetsMindControl);
	visit(keys.PassengersFollowOwner);
	visit(keys.PassengersRevertOwner);
	visit(keys.AutoDeathSparesRevert);
	visit(keys.KeepsIronCurtain);
	visit(keys.KeepsForceShield);
	visit(keys.PassengersFireWhenDeactivated);
	visit(keys.PassengersFireWhenHeld);
	visit(keys.PassengersShareTarget);
	visit(keys.PassengersDecloakTransport);
	visit(keys.PassengersFireOnTheMove);
	visit(keys.PassengersMoveByDestination);
	visit(keys.FiresFromMovingTransport);
	visit(keys.DriverlessKeepsPassengers);
	visit(keys.DriverlessKillsPassengers);
	visit(keys.IsTargetingOwnPosition);
	visit(keys.IsTargetingItself);
	visit(keys.ExtraThreatOfDanger);
	visit(keys.ExtraThreatInRange);
	visit(keys.ExtraThreatByDistance);
	visit(keys.ExtraThreatByFacing);
	visit(keys.ExtraThreatByLastTarget);
	visit(keys.IsAlwaysDangerous);
	visit(keys.ComputerTargetingDelay);
	visit(keys.HumanTargetingDelay);
	visit(keys.ComputerAreaTargetingDelay);
	visit(keys.HumanAreaTargetingDelay);
	visit(keys.SpreadsTargeting);
	visit(keys.AreaGuardRange);
	visit(keys.MaxGuardRange);
	visit(keys.ZoneScan);
}


template<class KEYS, class VISITOR>
void PhobosTechnoGlobals::Visit(KEYS & keys, VISITOR && visit)
{
	visit(keys.IsSpawnerAttackingAtOnce);
	visit(keys.IsSpawnerUsingTurretFacing);
	visit(keys.SpawnerRecycleRange);
	visit(keys.IsSpawnerRecyclingOnTurret);
	visit(keys.IsAcquiringHarmless);
	visit(keys.IsComputerAcquiringHarmless);
	visit(keys.IsConvertResettingMindControl);
	visit(keys.IsPassengersFollowingOwner);
	visit(keys.IsPassengersRevertingOwner);
	visit(keys.IsAutoDeathSparingRevert);
	visit(keys.IsIronCurtainKept);
	visit(keys.IsForceShieldKept);
	visit(keys.IsPassengerFiringWhenDeactivated);
	visit(keys.IsPassengerFiringWhenHeld);
	visit(keys.IsPassengerSharingTarget);
	visit(keys.PassengersDecloakTransport);
	visit(keys.PassengersFireOnTheMove);
	visit(keys.IsPassengerMovingByDestination);
	visit(keys.FiresFromMovingTransport);
	visit(keys.IsDriverlessKeepingPassengers);
	visit(keys.IsDriverlessKillingPassengers);
	visit(keys.ExtraThreatOfDanger);
	visit(keys.ExtraThreatInRange);
	visit(keys.ExtraThreatByDistance);
	visit(keys.ExtraThreatByFacing);
	visit(keys.ExtraThreatByLastTarget);
	visit(keys.ComputerTargetingDelay);
	visit(keys.HumanTargetingDelay);
	visit(keys.ComputerAreaTargetingDelay);
	visit(keys.HumanAreaTargetingDelay);
	visit(keys.IsSpreadingTargeting);
	visit(keys.IsSpreadingComputerTargetingOnly);
	visit(keys.IsSearchingFullRange);
}


void PhobosTechnoKeys::Read(CCINIClass const & ini, char const * section, RTTIType kind)
{
	IsSpawnerRangeLimited = ini.Get_Bool(section, "Spawner.LimitRange", IsSpawnerRangeLimited);
	SpawnerExtraRange = ini.Get_Int(section, "Spawner.ExtraLimitRange", SpawnerExtraRange);
	OptionalKeys::Read(ini, section, "Spawner.DelayFrames", SpawnerDelay);
	OptionalKeys::Read(ini, section, "Spawner.AttackImmediately", SpawnerAttacksAtOnce);
	OptionalKeys::Read(ini, section, "Spawner.UseTurretFacing", SpawnerUsesTurretFacing);
	OptionalKeys::Read_Leptons(ini, section, "Spawner.RecycleRange", SpawnerRecycleRange);
	Read_Types(ini, section, "Spawner.RecycleAnim", SpawnerRecycleAnims);
	SpawnerRecyclePoint = ini.Get_Point(section, "Spawner.RecycleCoord", SpawnerRecyclePoint);
	OptionalKeys::Read(ini, section, "Spawner.RecycleOnTurret", SpawnerRecyclesOnTurret);
	OptionalKeys::Read(ini, section, "InitialSpawnsNumber", InitialSpawns);
	Read_Types(ini, section, "Spawns.Queue", SpawnQueue);

	AmmoConvertMinimum = ini.Get_Int(section, "Ammo.AutoConvertMinimumAmount", AmmoConvertMinimum);
	AmmoConvertMaximum = ini.Get_Int(section, "Ammo.AutoConvertMaximumAmount", AmmoConvertMaximum);
	AmmoConvertType = Read_Type_Of_Kind(ini, section, "Ammo.AutoConvertType", AmmoConvertType, kind);
	HealthConvertAbove = ini.Get_Double(section, "Convert.Health.AbovePercent", HealthConvertAbove);
	HealthConvertBelow = ini.Get_Double(section, "Convert.Health.BelowPercent", HealthConvertBelow);
	HealthConvertType = Read_Type_Of_Kind(ini, section, "Convert.Health", HealthConvertType, kind);
	ComputerOwnedType = Read_Type_Of_Kind(ini, section, "Convert.HumanToComputer", ComputerOwnedType, kind);
	HumanOwnedType = Read_Type_Of_Kind(ini, section, "Convert.ComputerToHuman", HumanOwnedType, kind);
	if (kind == RTTI_INFANTRYTYPE) {
		SoldierDeployType = Read_Type_Of_Kind(ini, section, "Convert.Deploy", SoldierDeployType, kind);
		SoldierUndeployType = Read_Type_Of_Kind(ini, section, "Convert.Undeploy", SoldierUndeployType, kind);
	}
	OptionalKeys::Read(ini, section, "Convert.ResetMindControl", ConvertResetsMindControl);
	OptionalKeys::Read(ini, section, "Passengers.SyncOwner", PassengersFollowOwner);
	OptionalKeys::Read(ini, section, "Passengers.SyncOwner.RevertOnExit", PassengersRevertOwner);
	OptionalKeys::Read(ini, section, "AutoDeath.OnOwnerChange.IgnoreRevertOnExit", AutoDeathSparesRevert);
	OptionalKeys::Read(ini, section, "IronCurtain.KeptOnDeploy", KeepsIronCurtain);
	OptionalKeys::Read(ini, section, "ForceShield.KeptOnDeploy", KeepsForceShield);

	OptionalKeys::Read(ini, section, "OpenTopped.AllowFiringIfDeactivated", PassengersFireWhenDeactivated);
	OptionalKeys::Read(ini, section, "OpenTopped.AllowFiringIfAttackedByLocomotor", PassengersFireWhenHeld);
	OptionalKeys::Read(ini, section, "OpenTopped.ShareTransportTarget", PassengersShareTarget);
	OptionalKeys::Read(ini, section, "OpenTopped.DecloakToFire", PassengersDecloakTransport);
	OptionalKeys::Read(ini, section, "OpenTopped.FireWhileMoving", PassengersFireOnTheMove);
	OptionalKeys::Read(ini, section, "OpenTopped.FireWhileMoving.BasedOnDestination", PassengersMoveByDestination);
	OptionalKeys::Read(ini, section, "OpenTransport.FireWhileMoving", FiresFromMovingTransport);
	OptionalKeys::Read(ini, section, "DriverKilled.KeptPassengers", DriverlessKeepsPassengers);
	OptionalKeys::Read(ini, section, "DriverKilled.KillPassengers", DriverlessKillsPassengers);

	// Phobos still reads the former names of these two.
	IsTargetingOwnPosition = ini.Get_Bool(section, "AutoFire", IsTargetingOwnPosition);
	IsTargetingOwnPosition = ini.Get_Bool(section, "AutoTargetOwnPosition", IsTargetingOwnPosition);
	IsTargetingItself = ini.Get_Bool(section, "AutoFire.TargetSelf", IsTargetingItself);
	IsTargetingItself = ini.Get_Bool(section, "AutoTargetOwnPosition.Self", IsTargetingItself);

	OptionalKeys::Read(ini, section, "ExtraThreat.IsThreat", ExtraThreatOfDanger);
	OptionalKeys::Read(ini, section, "ExtraThreat.InRange", ExtraThreatInRange);
	OptionalKeys::Read(ini, section, "ExtraThreatCoefficient.InRangeDistance", ExtraThreatByDistance);
	OptionalKeys::Read(ini, section, "ExtraThreatCoefficient.Facing", ExtraThreatByFacing);
	OptionalKeys::Read(ini, section, "ExtraThreatCoefficient.DistanceToLastTarget", ExtraThreatByLastTarget);
	IsAlwaysDangerous = ini.Get_Bool(section, "AlwaysConsideredThreat", IsAlwaysDangerous);

	OptionalKeys::Read(ini, section, "AINormalTargetingDelay", ComputerTargetingDelay);
	OptionalKeys::Read(ini, section, "PlayerNormalTargetingDelay", HumanTargetingDelay);
	OptionalKeys::Read(ini, section, "AIGuardAreaTargetingDelay", ComputerAreaTargetingDelay);
	OptionalKeys::Read(ini, section, "PlayerGuardAreaTargetingDelay", HumanAreaTargetingDelay);
	OptionalKeys::Read(ini, section, "DistributeTargetingFrame", SpreadsTargeting);
	OptionalKeys::Read_Leptons(ini, section, "AreaGuardRange", AreaGuardRange);
	MaxGuardRange = OptionalKeys::Get_Leptons(ini, section, "MaxGuardRange", MaxGuardRange);

	static constexpr PhobosRules::FlagName ZONE_SCANS[] = {{"same", ZONE_SCAN_SAME}, {"any", ZONE_SCAN_ANY}, {"inrange", ZONE_SCAN_IN_RANGE}};
	ZoneScan = (ZoneScanType)Get_Phobos_Choice(ini, section, "TargetZoneScanType", ZoneScan, ZONE_SCANS);
}


void PhobosTechnoKeys::Serialize(SaveStreamClass & stream)
{
	Visit(*this, [&stream](auto & value) {stream.Serialize(value);});
}


void PhobosTechnoKeys::Compute_CRC(CRCEngine & crc) const
{
	// Rules that set none of the keys keep the value they always had.
	auto const sum_of = [](PhobosTechnoKeys const & keys) {
		CRCEngine sum;
		Visit(keys, ChecksumAdder{sum});
		return(sum());
	};
	static int const unset = sum_of(PhobosTechnoKeys());
	int const sum = sum_of(*this);
	if (sum != unset) {
		crc(sum);
	}
}


void PhobosTechnoGlobals::Read(CCINIClass const & ini)
{
	static char const * const GENERAL = "General";
	static char const * const COMBAT = "CombatDamage";

	IsSpawnerAttackingAtOnce = ini.Get_Bool(GENERAL, "Spawner.AttackImmediately", IsSpawnerAttackingAtOnce);
	IsSpawnerUsingTurretFacing = ini.Get_Bool(GENERAL, "Spawner.UseTurretFacing", IsSpawnerUsingTurretFacing);
	SpawnerRecycleRange = OptionalKeys::Get_Leptons(ini, GENERAL, "Spawner.RecycleRange", SpawnerRecycleRange);
	IsSpawnerRecyclingOnTurret = ini.Get_Bool(GENERAL, "Spawner.RecycleOnTurret", IsSpawnerRecyclingOnTurret);
	IsAcquiringHarmless = ini.Get_Bool(GENERAL, "AutoTarget.NoThreatBuildings", IsAcquiringHarmless);
	IsComputerAcquiringHarmless = ini.Get_Bool(GENERAL, "AutoTargetAI.NoThreatBuildings", IsComputerAcquiringHarmless);
	IsConvertResettingMindControl = ini.Get_Bool(GENERAL, "Convert.ResetMindControl", IsConvertResettingMindControl);
	IsPassengersFollowingOwner = ini.Get_Bool(GENERAL, "Passengers.SyncOwner", IsPassengersFollowingOwner);
	IsPassengersRevertingOwner = ini.Get_Bool(GENERAL, "Passengers.SyncOwner.RevertOnExit", IsPassengersRevertingOwner);
	IsAutoDeathSparingRevert = ini.Get_Bool(COMBAT, "AutoDeath.OnOwnerChange.IgnoreRevertOnExit", IsAutoDeathSparingRevert);
	IsIronCurtainKept = ini.Get_Bool(COMBAT, "IronCurtain.KeptOnDeploy", IsIronCurtainKept);
	IsForceShieldKept = ini.Get_Bool(COMBAT, "ForceShield.KeptOnDeploy", IsForceShieldKept);
	IsPassengerFiringWhenDeactivated = ini.Get_Bool(GENERAL, "OpenTopped.AllowFiringIfDeactivated", IsPassengerFiringWhenDeactivated);
	IsPassengerFiringWhenHeld = ini.Get_Bool(GENERAL, "OpenTopped.AllowFiringIfAttackedByLocomotor", IsPassengerFiringWhenHeld);
	IsPassengerSharingTarget = ini.Get_Bool(GENERAL, "OpenTopped.ShareTransportTarget", IsPassengerSharingTarget);
	OptionalKeys::Read(ini, GENERAL, "OpenTopped.DecloakToFire", PassengersDecloakTransport);
	OptionalKeys::Read(ini, GENERAL, "OpenTopped.FireWhileMoving", PassengersFireOnTheMove);
	IsPassengerMovingByDestination = ini.Get_Bool(GENERAL, "OpenTopped.FireWhileMoving.BasedOnDestination", IsPassengerMovingByDestination);
	OptionalKeys::Read(ini, GENERAL, "OpenTransport.FireWhileMoving", FiresFromMovingTransport);
	IsDriverlessKeepingPassengers = ini.Get_Bool(COMBAT, "DriverKilled.KeptPassengers", IsDriverlessKeepingPassengers);
	IsDriverlessKillingPassengers = ini.Get_Bool(COMBAT, "DriverKilled.KillPassengers", IsDriverlessKillingPassengers);

	ExtraThreatOfDanger = ini.Get_Double(GENERAL, "ExtraThreat.IsThreat", ExtraThreatOfDanger);
	ExtraThreatInRange = ini.Get_Double(GENERAL, "ExtraThreat.InRange", ExtraThreatInRange);
	ExtraThreatByDistance = ini.Get_Double(GENERAL, "ExtraThreatCoefficient.InRangeDistance", ExtraThreatByDistance);
	ExtraThreatByFacing = ini.Get_Double(GENERAL, "ExtraThreatCoefficient.Facing", ExtraThreatByFacing);
	ExtraThreatByLastTarget = ini.Get_Double(GENERAL, "ExtraThreatCoefficient.DistanceToLastTarget", ExtraThreatByLastTarget);
	OptionalKeys::Read(ini, GENERAL, "AINormalTargetingDelay", ComputerTargetingDelay);
	OptionalKeys::Read(ini, GENERAL, "PlayerNormalTargetingDelay", HumanTargetingDelay);
	OptionalKeys::Read(ini, GENERAL, "AIGuardAreaTargetingDelay", ComputerAreaTargetingDelay);
	OptionalKeys::Read(ini, GENERAL, "PlayerGuardAreaTargetingDelay", HumanAreaTargetingDelay);
	IsSpreadingTargeting = ini.Get_Bool(GENERAL, "DistributeTargetingFrame", IsSpreadingTargeting);
	IsSpreadingComputerTargetingOnly = ini.Get_Bool(GENERAL, "DistributeTargetingFrame.AIOnly", IsSpreadingComputerTargetingOnly);
	IsSearchingFullRange = ini.Get_Bool(GENERAL, "DisableOveroptimizationInTargeting", IsSearchingFullRange);
}


void PhobosTechnoGlobals::Serialize(SaveStreamClass & stream)
{
	Visit(*this, [&stream](auto & value) {stream.Serialize(value);});
}


void PhobosTechnoState::Serialize(SaveStreamClass & stream)
{
	stream.Serialize(OwnerAshore);
	stream.Serialize(IsDeployConverted);
	stream.Serialize(IsUndeployConverted);
	stream.Serialize(HasLastTarget);
	stream.Serialize(LastTargetX);
	stream.Serialize(LastTargetY);
	stream.Serialize(LastTargetZ);
	stream.Serialize(LastTargetAge);
	stream.Serialize(IsTargetingSpread);
}


struct ExtraThreatValues
{
	double Danger;
	double InRange;
	double ByDistance;
	double ByFacing;
	double ByLastTarget;

	explicit ExtraThreatValues(TechnoTypeClass const & type) :
		Danger(type.TechnoKeys->ExtraThreatOfDanger.value_or(Rule->TechnoKeys->ExtraThreatOfDanger)),
		InRange(type.TechnoKeys->ExtraThreatInRange.value_or(Rule->TechnoKeys->ExtraThreatInRange)),
		ByDistance(type.TechnoKeys->ExtraThreatByDistance.value_or(Rule->TechnoKeys->ExtraThreatByDistance)),
		ByFacing(type.TechnoKeys->ExtraThreatByFacing.value_or(Rule->TechnoKeys->ExtraThreatByFacing)),
		ByLastTarget(type.TechnoKeys->ExtraThreatByLastTarget.value_or(Rule->TechnoKeys->ExtraThreatByLastTarget))
	{
	}
	bool Any(void) const {return(Danger != 0.0 || InRange != 0.0 || ByDistance != 0.0 || ByFacing != 0.0 || ByLastTarget != 0.0);}
};


// Could the other object hurt this one? A structure only counts while this object is in its range.
static bool Is_Danger_To(TechnoClass const & object, TechnoClass & other)
{
	if (other.TClass->TechnoKeys->IsAlwaysDangerous) {
		return(true);
	}
	AbstractClass * const target = const_cast<TechnoClass *>(&object);
	int const which = other.What_Weapon_Should_I_Use(target);
	if (other.Get_Class_Weapon_Data(which)->Weapon == NULL) {
		return(false);
	}
	FireErrorType const error = other.Can_Fire(target, which);
	return(error != FIRE_ILLEGAL && (error != FIRE_RANGE || other.RTTI != RTTI_BUILDING));
}


// How far the gun has to turn to face the target, from 0 to 32768 for half a turn.
static int Turn_To_Target(TechnoClass const & object, ObjectClass const & target)
{
	bool const has_turret = object.RTTI == RTTI_AIRCRAFT || (object.RTTI == RTTI_UNIT && object.TClass->IsTurretEquipped);
	DirType const facing = has_turret ? object.SecondaryFacing.Current() : object.PrimaryFacing.Current();
	return(PhobosRules::Turn_Between(object.Direction(&target).As_Int(), facing.As_Int()));
}


double Extra_Threat(TechnoClass const & object, ObjectClass & target)
{
	ExtraThreatValues const values(*object.TClass);
	if (!values.Any()) {
		return(0.0);
	}
	double threat = 0.0;
	if (values.Danger != 0.0 && target.Is_Techno() && Is_Danger_To(object, static_cast<TechnoClass &>(target))) {
		threat += values.Danger;
	}
	double const in_range = values.InRange + object.Center_Coord().Gamemd_Distance_To(target.Center_Coord()) / 256.0 * values.ByDistance;
	if (in_range != 0.0 && object.Is_Close_Enough_With_Selected_Weapon(&target)) {
		threat += in_range;
	}
	if (values.ByFacing != 0.0 && object.RTTI != RTTI_INFANTRY) {
		threat += Turn_To_Target(object, target) * values.ByFacing;
	}
	PhobosTechnoState const & state = *object.TechnoState;
	if (values.ByLastTarget != 0.0 && state.HasLastTarget) {
		Coord const last(state.LastTargetX, state.LastTargetY, state.LastTargetZ);
		threat += target.Center_Coord().Gamemd_Distance_To(last) / 256.0 * values.ByLastTarget;
	}
	return(threat);
}


// Keeps where the target is, and forgets it 45 frames after the object has lost it.
static void Remember_Last_Target(TechnoClass & object)
{
	PhobosTechnoState & state = *object.TechnoState;
	if (object.TarCom != NULL) {
		Coord const at = object.TarCom->Center_Coord();
		state.HasLastTarget = true;
		state.LastTargetX = at.X;
		state.LastTargetY = at.Y;
		state.LastTargetZ = at.Z;
		state.LastTargetAge = 0;
	} else if (state.HasLastTarget && ++state.LastTargetAge > 45) {
		state.HasLastTarget = false;
	}
}


int Targeting_Delay(TechnoClass const & object)
{
	bool const is_area = object.Mission == MISSION_GUARD_AREA;
	int const delay = is_area ? Rule->GuardAreaTargetingDelay : Rule->NormalTargetingDelay;
	if (object.Is_Attack_Moving()) {
		int const attack_move_delay = object.Attack_Move_Targeting_Delay();
		return(attack_move_delay >= 0 ? attack_move_delay : delay);
	}
	PhobosTechnoKeys const & keys = *object.TClass->TechnoKeys;
	PhobosTechnoGlobals const & rules = *Rule->TechnoKeys;
	if (object.House->Is_Human_Player()) {
		return(is_area ? keys.HumanAreaTargetingDelay.value_or(rules.HumanAreaTargetingDelay.value_or(delay))
			: keys.HumanTargetingDelay.value_or(rules.HumanTargetingDelay.value_or(delay)));
	}
	return(is_area ? keys.ComputerAreaTargetingDelay.value_or(rules.ComputerAreaTargetingDelay.value_or(delay))
		: keys.ComputerTargetingDelay.value_or(rules.ComputerTargetingDelay.value_or(delay)));
}


void Spread_Targeting(TechnoClass & object)
{
	PhobosTechnoGlobals const & rules = *Rule->TechnoKeys;
	if (object.TechnoState->IsTargetingSpread || !object.TClass->TechnoKeys->SpreadsTargeting.value_or(rules.IsSpreadingTargeting)
		|| (rules.IsSpreadingComputerTargetingOnly && object.House->Is_Human_Player())) {
		return;
	}
	object.TechnoState->IsTargetingSpread = true;
	object.TargetingTimer = 45 + Random_Pick(0, 15);
	AUTOTEST_LOG("first scan of %s in %d frames\n", object.TClass->Name(), (int)object.TargetingTimer.Value());
}


bool Zone_Allows_Target(TechnoClass const & object, TechnoClass const & target, int zone)
{
	if (zone == -1 || object.RTTI == RTTI_AIRCRAFT || object.TClass->TechnoKeys->ZoneScan == PhobosTechnoKeys::ZONE_SCAN_ANY) {
		return(true);
	}
	MZoneType const movement = object.TClass->MZone;
	Cell const target_cell = target.Center_Coord().As_Cell();
	if (Map.Get_Cell_Zone(target_cell, movement, target.IsOnBridge) == zone) {
		return(true);
	}
	if (object.TClass->TechnoKeys->ZoneScan == PhobosTechnoKeys::ZONE_SCAN_SAME) {
		return(false);
	}
	// In another zone, a target counts when the weapon reaches it from the nearest cell that the object can stand on.
	SpeedType const speed = object.TClass->Speed;
	Cell const near_by = Map.Nearby_Location(target_cell, speed, -1, movement, false, Point2D(1, 1), true, false, false, speed != SPEED_FLOAT);
	if (near_by == CELL_NONE) {
		return(false);
	}
	WeaponTypeClass const * const weapon = object.Get_Class_Weapon_Data(object.What_Weapon_Should_I_Use(const_cast<TechnoClass *>(&target)))->Weapon;
	return(weapon != NULL && Map[near_by].Center_Coord().Gamemd_Distance_To(target.Center_Coord()) <= weapon->Range);
}


static void Convert_By_Ammo(FootClass & object)
{
	PhobosTechnoKeys const & keys = *object.TClass->TechnoKeys;
	if (object.TClass->MaxAmmo <= 0 || (keys.AmmoConvertMinimum < 0 && keys.AmmoConvertMaximum < 0)) {
		return;
	}
	if (PhobosRules::Ammo_In_Limits(object.Ammo, keys.AmmoConvertMinimum, keys.AmmoConvertMaximum)) {
		Convert_Foot(&object, keys.AmmoConvertType);
	}
}


static void Convert_By_Health(FootClass & object)
{
	PhobosTechnoKeys const & keys = *object.TClass->TechnoKeys;
	if (keys.HealthConvertAbove < 0.0 && keys.HealthConvertBelow < 0.0) {
		return;
	}
	if (PhobosRules::Health_In_Threshold(object.HealthRatio, keys.HealthConvertAbove, keys.HealthConvertBelow)) {
		Convert_Foot(&object, keys.HealthConvertType);
	}
}


void Techno_Keys_AI(TechnoClass & object)
{
	if (ExtraThreatValues(*object.TClass).ByLastTarget != 0.0) {
		Remember_Last_Target(object);
	}
	if (!object.Is_Foot()) {
		return;
	}
	FootClass & foot = static_cast<FootClass &>(object);
	if (foot.TClass->TechnoKeys->AmmoConvertType != NULL) {
		Convert_By_Ammo(foot);
	}
	if (foot.TClass->TechnoKeys->HealthConvertType != NULL) {
		Convert_By_Health(foot);
	}
}


void Techno_Keys_Owner_Changing(TechnoClass & object, HouseClass const & newowner)
{
	PhobosTechnoKeys const & keys = *object.TClass->TechnoKeys;
	if ((keys.ComputerOwnedType == NULL && keys.HumanOwnedType == NULL) || !object.Is_Foot() || object.House == NULL) {
		return;
	}
	bool const was_human = object.House->Is_Human_Player();
	if (was_human != newowner.Is_Human_Player()) {
		Convert_Foot(static_cast<FootClass *>(&object), was_human ? keys.ComputerOwnedType : keys.HumanOwnedType);
	}
}


void Techno_Keys_Owner_Changed(TechnoClass & transport)
{
	PhobosTechnoKeys const & keys = *transport.TClass->TechnoKeys;
	if (!transport.Cargo.Is_Something_Attached() || !keys.PassengersFollowOwner.value_or(Rule->TechnoKeys->IsPassengersFollowingOwner)) {
		return;
	}
	bool const reverts = keys.PassengersRevertOwner.value_or(Rule->TechnoKeys->IsPassengersRevertingOwner);
	transport.Cargo.For_Each_Attached([&](FootClass * passenger) {
		if (reverts && passenger->TechnoState->OwnerAshore == NULL) {
			passenger->TechnoState->OwnerAshore = passenger->House;
		}
		passenger->Set_Owning_House(transport.House, false);
		AUTOTEST_LOG("syncowner %s in %s goes to %s\n", passenger->TClass->Name(), transport.TClass->Name(), passenger->House->Class->Name());
	});
}


void Revert_Passenger_Owner(FootClass & passenger, bool by_leaving)
{
	PhobosTechnoState & state = *passenger.TechnoState;
	if (state.OwnerAshore == NULL || ObjectTeardown::Is_Active()) {
		return;
	}
	HouseClass * const owner = state.OwnerAshore;
	state.OwnerAshore = NULL;
	state.IsRevertingOwner = by_leaving;
	passenger.Set_Owning_House(owner, false);
	state.IsRevertingOwner = false;
	AUTOTEST_LOG("syncowner %s returns to %s\n", passenger.TClass->Name(), passenger.House->Class->Name());
}


void Reset_Converted_Mind_Control(TechnoClass & object, TechnoTypeClass const & old_type)
{
	if (!object.CaptureManager || !old_type.TechnoKeys->ConvertResetsMindControl.value_or(Rule->TechnoKeys->IsConvertResettingMindControl)) {
		return;
	}
	int limit = 0;
	bool infinite = false;
	for (int slot = 0; slot < TechnoTypeClass::WEAPON_SLOT_COUNT; slot++) {
		WeaponTypeClass const * const weapon = object.Get_Class_Weapon_Data(slot)->Weapon;
		if (weapon != NULL && weapon->WarheadPtr != NULL && weapon->WarheadPtr->IsMindControl) {
			limit = std::max(limit, (int)weapon->Attack);
			infinite = infinite || weapon->IsInfiniteMindControl;
		}
	}
	if (limit > 0) {
		object.CaptureManager->Set_Limit(limit, infinite);
	} else {
		object.CaptureManager->Free_All();
		object.CaptureManager.reset();
	}
	AUTOTEST_LOG("converted %s controls %d of %d\n", object.TClass->Name(), object.CaptureManager ? object.CaptureManager->Controlled_Count() : 0, limit);
}


void Hand_Over_Protection(TechnoClass const & from, TechnoClass & to)
{
	if (!from.Is_Iron_Curtained()) {
		return;
	}
	PhobosTechnoKeys const & keys = *from.TClass->TechnoKeys;
	bool const kept = from.IsForceShielded
		? keys.KeepsForceShield.value_or(Rule->TechnoKeys->IsForceShieldKept)
		: keys.KeepsIronCurtain.value_or(Rule->TechnoKeys->IsIronCurtainKept);
	if (kept) {
		to.IronCurtainTimer = from.IronCurtainTimer;
		to.IronTintStage = from.IronTintStage;
		to.IsForceShielded = from.IsForceShielded;
	}
}


// Whether the passenger may not fire the weapon from the transport on the move. Rules that set neither FireWhileMoving key let
// every weapon fire, whatever its own FireWhileMoving says.
static bool Holds_Fire_On_The_Move(TechnoClass const & transport, TechnoClass const & passenger, WeaponTypeClass const * weapon)
{
	std::optional<bool> const & of_transport = transport.TClass->TechnoKeys->PassengersFireOnTheMove;
	std::optional<bool> const & of_passenger = passenger.TClass->TechnoKeys->FiresFromMovingTransport;
	PhobosTechnoGlobals const & rules = *Rule->TechnoKeys;
	if (!of_transport && !of_passenger && !rules.PassengersFireOnTheMove && !rules.FiresFromMovingTransport) {
		return(false);
	}
	return(!of_transport.value_or(rules.PassengersFireOnTheMove.value_or(true))
		|| !of_passenger.value_or(rules.FiresFromMovingTransport.value_or(true))
		|| (weapon != NULL && !weapon->IsFireWhileMoving));
}


bool Open_Transport_Holds_Fire(TechnoClass const & passenger, WeaponTypeClass const * weapon)
{
	if (!passenger.IsInOpenToppedTransport || passenger.Transporter == NULL) {
		return(false);
	}
	TechnoClass const & transport = *passenger.Transporter;
	PhobosTechnoKeys const & keys = *transport.TClass->TechnoKeys;
	PhobosTechnoGlobals const & rules = *Rule->TechnoKeys;
	if ((transport.IsDeactivated || transport.StunDuration > 0) && !keys.PassengersFireWhenDeactivated.value_or(rules.IsPassengerFiringWhenDeactivated)) {
		return(true);
	}
	if (!transport.Is_Foot()) {
		return(false);
	}
	FootClass const & carrier = static_cast<FootClass const &>(transport);
	if (carrier.IsAttackedByLocomotor && !keys.PassengersFireWhenHeld.value_or(rules.IsPassengerFiringWhenHeld)) {
		return(true);
	}
	if (!Holds_Fire_On_The_Move(transport, passenger, weapon)) {
		return(false);
	}
	if (!keys.PassengersMoveByDestination.value_or(rules.IsPassengerMovingByDestination)) {
		return(carrier.Locomotion->Is_Really_Moving_Now());
	}
	return(carrier.TClass->IsBalloonHover ? carrier.Locomotion->Is_Moving_Now() : carrier.NavCom != NULL);
}


bool Passenger_Decloaks_Transport(TechnoClass const & passenger)
{
	return(passenger.IsInOpenToppedTransport && passenger.Transporter != NULL
		&& passenger.Transporter->TClass->TechnoKeys->PassengersDecloakTransport.value_or(Rule->TechnoKeys->PassengersDecloakTransport.value_or(false)));
}


bool Passengers_Share_Target(TechnoClass const & transport)
{
	return(transport.TClass->TechnoKeys->PassengersShareTarget.value_or(Rule->TechnoKeys->IsPassengerSharingTarget));
}


void Let_Go_Before_Move(FootClass & transport)
{
	transport.Cargo.For_Each_Attached([&](FootClass * passenger) {
		if (passenger->LocomotorTarget != NULL) {
			WeaponTypeClass const * const weapon = passenger->Get_Class_Weapon_Data(passenger->What_Weapon_Should_I_Use(passenger->LocomotorTarget))->Weapon;
			if (Holds_Fire_On_The_Move(transport, *passenger, weapon)) {
				passenger->Release_Locomotor(true);
			}
		}
		if (passenger->TemporalImUsing && passenger->TemporalImUsing->Target != NULL) {
			WeaponTypeClass const * const weapon = passenger->Get_Class_Weapon_Data(passenger->What_Weapon_Should_I_Use(passenger->TemporalImUsing->Target))->Weapon;
			if (Holds_Fire_On_The_Move(transport, *passenger, weapon)) {
				passenger->TemporalImUsing->Let_Go();
			}
		}
	});
}


int Spawner_Range_Limit(TechnoClass const & carrier)
{
	TechnoTypeClass const & type = *carrier.TClass;
	if (!type.TechnoKeys->IsSpawnerRangeLimited) {
		return(-1);
	}
	int range = 0;
	int const count = type.TurretCount > 0 && type.WeaponCount > 0 ? type.WeaponCount : 2;
	for (int slot = 0; slot < count; slot++) {
		WeaponTypeClass const * const weapon = carrier.Get_Class_Weapon_Data(slot)->Weapon;
		if (weapon != NULL && weapon->IsSpawner) {
			range = std::max(range, weapon->Range);
		}
	}
	return(range + type.TechnoKeys->SpawnerExtraRange * CELL_LEPTON_W);
}


Coord Spawner_Recycle_Offset(TechnoClass const & carrier)
{
	PhobosTechnoKeys const & keys = *carrier.TClass->TechnoKeys;
	TPoint3D<int> const & point = keys.SpawnerRecyclePoint;
	if (point.X == 0 && point.Y == 0 && point.Z == 0) {
		return(Coord(0, 0, 0));
	}
	return(carrier.FLH_Coord(point, keys.SpawnerRecyclesOnTurret.value_or(Rule->TechnoKeys->IsSpawnerRecyclingOnTurret)) - carrier.Get_Coord());
}


bool Spawner_Recycles(TechnoClass const & carrier, AircraftClass const & spawn)
{
	int const range = carrier.TClass->TechnoKeys->SpawnerRecycleRange.value_or(Rule->TechnoKeys->SpawnerRecycleRange);
	Coord const from = carrier.Get_Coord() + Spawner_Recycle_Offset(carrier);
	Coord const at = spawn.Get_Coord();
	if (range < 0) {
		return(spawn.Get_Cell() == carrier.Get_Cell() && at.Z - from.Z < 20);
	}
	long long const dx = at.X - from.X;
	long long const dy = at.Y - from.Y;
	long long const dz = at.Z - from.Z;
	return(dx * dx + dy * dy + dz * dz <= (long long)range * range);
}
