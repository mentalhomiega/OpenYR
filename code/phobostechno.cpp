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
#include "overtype.h"
#include "phoboseffect.h"
#include "phobosoreeater.h"
#include "bullettype.h"
#include "phobostarget.h"
#include "psystype.h"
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


// A list of types of any kind that the rules have.
void Read_Any_Types(CCINIClass const & ini, char const * section, char const * entry, TypeList<TechnoTypeClass const *> & list)
{
	std::string const value = ini.Get_String(section, entry);
	if (value.empty()) {
		return;
	}
	list.Clear();
	for (std::string const & name : Split_List(value, ',', " \t", true)) {
		if (TechnoTypeClass const * const type = TechnoTypeClass::From_Name(name.c_str())) {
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

	void operator()(std::string const & value) const {CRC((int)value.size());}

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


bool PhobosTechnoKeys::BuildGroupsExist = false;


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
	visit(keys.SelectsWeaponForWalls);
	visit(keys.IsSecondWeaponHeldBack);
	visit(keys.IsSecondWeaponFreeForAir);
	visit(keys.GattlingRateDownDelay);
	visit(keys.IsGattlingResetWithTarget);
	visit(keys.GattlingCoverValue);
	visit(keys.GattlingCoverAmmo);
	visit(keys.RecountsBurst);
	visit(keys.StopsRearmUnderEMP);
	visit(keys.StopsRearmWarped);
	visit(keys.StopsReloadUnderEMP);
	visit(keys.StopsReloadWarped);
	visit(keys.ReloadsInTransport);
	visit(keys.VeteranReload);
	visit(keys.VeteranEmptyReload);
	visit(keys.VeteranRange);
	visit(keys.IsAmmoShared);
	visit(keys.AmmoSharedGroup);
	visit(keys.OverloadCount);
	visit(keys.OverloadDamage);
	visit(keys.OverloadFrames);
	visit(keys.OverloadDeathSound);
	visit(keys.OverloadSparks);
	visit(keys.OverloadSparkCount);
	visit(keys.VeteranAnims);
	visit(keys.EliteAnims);
	visit(keys.CloakAnims);
	visit(keys.DecloakAnims);
	visit(keys.CloakKicksParasite);
	visit(keys.EvaSold);
	visit(keys.SellSound);
	visit(keys.CreatedVoice);
	visit(keys.Healing);
	visit(keys.IronCurtainEffect);
	visit(keys.ForceShieldEffect);
	visit(keys.IronCurtainWarhead);
	visit(keys.ForceShieldWarhead);
	visit(keys.WarpOutWeapon);
	visit(keys.WarpInWeapon);
	visit(keys.WarpInNearWeapon);
	visit(keys.IsWarpDamageDistance);
	visit(keys.YellowImage);
	visit(keys.RedImage);
	visit(keys.OreEater.Delay);
	visit(keys.OreEater.Cells);
	visit(keys.OreEater.Multiplier);
	visit(keys.OreEater.AmountPerCell);
	visit(keys.OreEater.IsShown);
	visit(keys.OreEater.ShownHouses);
	visit(keys.OreEater.ShownOffset);
	visit(keys.OreEater.Anims);
	for (auto & anims : keys.OreEater.KindAnims) {
		visit(anims);
	}
	visit(keys.OreEater.IsAnimMoving);
	visit(keys.OreEater.IsWorkingUnderEMP);
	visit(keys.PronePrimaryFLH);
	visit(keys.ProneSecondaryFLH);
	visit(keys.DeployedPrimaryFLH);
	visit(keys.DeployedSecondaryFLH);
	visit(keys.ProneBurstFLH.Places);
	visit(keys.DeployedBurstFLH.Places);
	visit(keys.SequenceRates.Rates);
	visit(keys.SequenceRates.SpeedFlags);
	visit(keys.RadarJamHouses);
	visit(keys.RadarJamDelay);
	visit(keys.RadarJamTypes);
	visit(keys.RadarJamSpares);
	visit(keys.BuildGroupTypes);
	visit(keys.BuildGroupLimits);
	visit(keys.BuildGroupFactor);
	visit(keys.IsBuildGroupAnyMatch);
	visit(keys.IsBuildGroupQueueMatch);
	visit(keys.BuildGroupExtraTypes);
	visit(keys.BuildGroupExtraLimits);
	visit(keys.BuildGroupExtraCounts);
	visit(keys.BuildGroupExtraMaximum);
	visit(keys.IsIgnoredForBaseCenter);
	visit(keys.DropCrate);
	visit(keys.MovesLikeDisguise);
	visit(keys.IsLowDeployPriority);
	visit(keys.IsHighDeployPriority);
	visit(keys.DeployForbidTypes);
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
	visit(keys.IsSelectingWeaponForWalls);
	visit(keys.IsRecountingBurst);
	visit(keys.IsRearmStoppedUnderEMP);
	visit(keys.IsRearmStoppedWarped);
	visit(keys.IsReloadStoppedUnderEMP);
	visit(keys.IsReloadStoppedWarped);
	visit(keys.IsReloadingInTransport);
	visit(keys.VeteranReload);
	visit(keys.VeteranEmptyReload);
	visit(keys.VeteranRange);
	visit(keys.OverloadSparkCount);
	visit(keys.BerserkTargetHouses);
	visit(keys.VeteranAnims);
	visit(keys.EliteAnims);
	visit(keys.CloakAnims);
	visit(keys.DecloakAnims);
	visit(keys.IsCloakKickingParasite);
	visit(keys.IsCreatedVoiceGlobal);
	visit(keys.RadarJamHouses);
	visit(keys.RadarJamDelay);
	visit(keys.IsMovingLikeDisguise);
	visit(keys.IsBuildGroupAnyMatch);
	visit(keys.IsBuildGroupQueueMatch);
	visit(keys.InfantryHealingCap);
	visit(keys.UnitHealingCap);
	visit(keys.IsPassiveHouseHealing);
	visit(keys.IronCurtainEffect);
	visit(keys.ForceShieldEffect);
	visit(keys.IronCurtainWarhead);
	visit(keys.ForceShieldWarhead);
	visit(keys.SequenceRates.Rates);
	visit(keys.SequenceRates.SpeedFlags);
	visit(keys.IsHealingFromPlayerControl);
	visit(keys.IsHealingFromAllies);
	visit(keys.InfantryHealingPips);
	visit(keys.UnitHealingPips);
	visit(keys.BuildingHealingPips);
	visit(keys.InfantryHealingOffset);
	visit(keys.UnitHealingOffset);
	visit(keys.BuildingHealingOffset);
}


static void Read_Curtain_Effect(CCINIClass const & ini, char const * section, char const * entry, std::optional<CurtainEffect> & effect)
{
	static constexpr PhobosRules::FlagName EFFECTS[] = {{"kill", CURTAIN_KILLS}, {"invulnerable", CURTAIN_PROTECTS}, {"ignore", CURTAIN_PASSES}};
	if (ini.Is_Present(section, entry)) {
		effect = (CurtainEffect)Get_Phobos_Choice(ini, section, entry, effect.value_or(CURTAIN_KILLS), EFFECTS);
	}
}


void OreEaterKeys::Read(CCINIClass const & ini, char const * section)
{
	Delay = ini.Get_Int(section, "TiberiumEater.TransDelay", Delay);
	if (Delay < 0) {
		return;
	}
	char key[40];
	for (int index = 0; ; index++) {
		snprintf(key, sizeof(key), "TiberiumEater.Cell%d", index);
		bool const is_present = ini.Is_Present(section, key);
		if (index >= (int)Cells.size()) {
			if (!is_present) {
				break;
			}
			Cells.push_back(TPoint2D<int>(0, 0));
		}
		if (is_present) {
			Cells[index] = ini.Get_Point(section, key, Cells[index]);
		}
	}
	Multiplier = ini.Get_Double(section, "TiberiumEater.CashMultiplier", Multiplier);
	AmountPerCell = ini.Get_Int(section, "TiberiumEater.AmountPerCell", AmountPerCell);
	IsShown = ini.Get_Bool(section, "TiberiumEater.Display", IsShown);
	ShownHouses = Get_Phobos_Flags(ini, section, "TiberiumEater.Display.Houses", ShownHouses, PhobosRules::HOUSE_NAMES);
	ShownHouses = Get_Phobos_Flags(ini, section, "TiberiumEater.DisplayToHouse", ShownHouses, PhobosRules::HOUSE_NAMES);
	ShownOffset = ini.Get_Point(section, "TiberiumEater.DisplayOffset", ShownOffset);
	Read_Types(ini, section, "TiberiumEater.Anims", Anims);
	for (int kind = 0; kind < (int)KindAnims.size(); kind++) {
		snprintf(key, sizeof(key), "TiberiumEater.Anims.Tiberium%d", kind);
		Read_Types(ini, section, key, KindAnims[kind]);
	}
	IsAnimMoving = ini.Get_Bool(section, "TiberiumEater.AnimMove", IsAnimMoving);
	IsWorkingUnderEMP = ini.Get_Bool(section, "TiberiumEater.UnderEMP", IsWorkingUnderEMP);
}


CurtainEffect Curtain_Effect(TechnoTypeClass const & type, bool is_force_shield)
{
	PhobosTechnoKeys const & keys = *type.TechnoKeys;
	PhobosTechnoGlobals const & rules = *Rule->TechnoKeys;
	return(is_force_shield ? keys.ForceShieldEffect.value_or(rules.ForceShieldEffect) : keys.IronCurtainEffect.value_or(rules.IronCurtainEffect));
}


WarheadTypeClass const * Curtain_Warhead(TechnoTypeClass const & type, bool is_force_shield)
{
	WarheadTypeClass const * const of_type = is_force_shield ? type.TechnoKeys->ForceShieldWarhead : type.TechnoKeys->IronCurtainWarhead;
	WarheadTypeClass const * const of_rules = is_force_shield ? Rule->TechnoKeys->ForceShieldWarhead : Rule->TechnoKeys->IronCurtainWarhead;
	return(of_type != NULL ? of_type : (of_rules != NULL ? of_rules : Rule->C4Warhead));
}


AircraftTypeClass & Drawn_Aircraft_Type(AircraftClass const & aircraft)
{
	PhobosTechnoKeys const & keys = *aircraft.Class->TechnoKeys;
	TechnoTypeClass const * image = NULL;
	if (keys.YellowImage != NULL || keys.RedImage != NULL) {
		double const health = aircraft.HealthRatio;
		if (health <= Rule->ConditionRed && keys.RedImage != NULL) {
			image = keys.RedImage;
		} else if (health <= Rule->ConditionYellow) {
			image = keys.YellowImage;
		}
	}
	return(image != NULL ? static_cast<AircraftTypeClass &>(const_cast<TechnoTypeClass &>(*image)) : *aircraft.Class);
}


static void Fire_Warp_Weapon(FootClass & foot, WeaponTypeClass const * weapon, int damage)
{
	AUTOTEST_LOG("warp weapon %s of %s goes off for %d at %d,%d\n", weapon->Name(), foot.TClass->Name(), damage, foot.Get_Cell().X, foot.Get_Cell().Y);
	foot.Detonate_Weapon_On_Self(const_cast<WeaponTypeClass *>(weapon), damage);
}


void Fire_Warp_Out_Weapon(FootClass & foot)
{
	if (WeaponTypeClass const * const weapon = foot.TClass->TechnoKeys->WarpOutWeapon) {
		Fire_Warp_Weapon(foot, weapon, weapon->Attack);
	}
}


void Fire_Warp_In_Weapon(FootClass & foot, int distance)
{
	PhobosTechnoKeys const & keys = *foot.TClass->TechnoKeys;
	bool const is_near = distance < Rule->ChronoRangeMinimum && keys.WarpInNearWeapon != NULL;
	if (WeaponTypeClass const * const weapon = is_near ? keys.WarpInNearWeapon : keys.WarpInWeapon) {
		Fire_Warp_Weapon(foot, weapon, keys.IsWarpDamageDistance ? distance / CELL_LEPTON_W : weapon->Attack);
	}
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

	OptionalKeys::Read(ini, section, "AllowWeaponSelectAgainstWalls", SelectsWeaponForWalls);
	IsSecondWeaponHeldBack = ini.Get_Bool(section, "NoSecondaryWeaponFallback", IsSecondWeaponHeldBack);
	IsSecondWeaponFreeForAir = ini.Get_Bool(section, "NoSecondaryWeaponFallback.AllowAA", IsSecondWeaponFreeForAir);
	GattlingRateDownDelay = ini.Get_Int(section, "RateDown.Delay", GattlingRateDownDelay);
	IsGattlingResetWithTarget = ini.Get_Bool(section, "RateDown.Reset", IsGattlingResetWithTarget);
	GattlingCoverValue = ini.Get_Int(section, "RateDown.Cover.Value", GattlingCoverValue);
	GattlingCoverAmmo = ini.Get_Int(section, "RateDown.Cover.AmmoBelow", GattlingCoverAmmo);
	OptionalKeys::Read(ini, section, "RecountBurst", RecountsBurst);
	OptionalKeys::Read(ini, section, "NoRearm.UnderEMP", StopsRearmUnderEMP);
	OptionalKeys::Read(ini, section, "NoRearm.Temporal", StopsRearmWarped);
	OptionalKeys::Read(ini, section, "NoReload.UnderEMP", StopsReloadUnderEMP);
	OptionalKeys::Read(ini, section, "NoReload.Temporal", StopsReloadWarped);
	OptionalKeys::Read(ini, section, "ReloadInTransport", ReloadsInTransport);
	OptionalKeys::Read(ini, section, "VeteranReload", VeteranReload);
	OptionalKeys::Read(ini, section, "VeteranEmptyReload", VeteranEmptyReload);
	OptionalKeys::Read(ini, section, "VeteranRange", VeteranRange);
	IsAmmoShared = ini.Get_Bool(section, "Ammo.Shared", IsAmmoShared);
	AmmoSharedGroup = ini.Get_Int(section, "Ammo.Shared.Group", AmmoSharedGroup);
	OverloadCount = ini.Get_IntList(section, "Overload.Count", OverloadCount);
	OverloadDamage = ini.Get_IntList(section, "Overload.Damage", OverloadDamage);
	OverloadFrames = ini.Get_IntList(section, "Overload.Frames", OverloadFrames);
	OverloadDeathSound = ini.Get_VocType(section, "Overload.DeathSound", OverloadDeathSound);
	OverloadSparks = TGet_Class(ini, section, "Overload.ParticleSys", OverloadSparks);
	OptionalKeys::Read(ini, section, "Overload.ParticleSysCount", OverloadSparkCount);

	Read_Types(ini, section, "Promote.VeteranAnimation", VeteranAnims);
	Read_Types(ini, section, "Promote.EliteAnimation", EliteAnims);
	Read_Types(ini, section, "CloakAnims", CloakAnims);
	Read_Types(ini, section, "DecloakAnims", DecloakAnims);
	OptionalKeys::Read(ini, section, "Cloak.KickOutParasite", CloakKicksParasite);
	EvaSold = ini.Get_String(section, "EVA.Sold", EvaSold.c_str());
	SellSound = ini.Get_VocType(section, "SellSound", SellSound);
	CreatedVoice = ini.Get_VocType(section, "VoiceCreated", CreatedVoice);

	static constexpr PhobosRules::FlagName HEALING_TYPES[] = {{"noheal", HEALING_NONE}, {"infantry", HEALING_INFANTRY}, {"units", HEALING_UNITS}};
	Healing = (HealingType)Get_Phobos_Choice(ini, section, "SelfHealGainType", Healing, HEALING_TYPES);

	if (ini.Is_Present(section, "RadarJamHouses")) {
		RadarJamHouses = Get_Phobos_Flags(ini, section, "RadarJamHouses", PhobosRules::HOUSE_ENEMIES, PhobosRules::HOUSE_NAMES);
	}
	OptionalKeys::Read(ini, section, "RadarJamDelay", RadarJamDelay);
	Read_Types(ini, section, "RadarJamAffect", RadarJamTypes);
	Read_Types(ini, section, "RadarJamIgnore", RadarJamSpares);
	Read_Any_Types(ini, section, "BuildLimitGroup.Types", BuildGroupTypes);
	BuildGroupLimits = Get_Int_Vector(ini, section, "BuildLimitGroup.Nums", BuildGroupLimits);
	BuildGroupFactor = ini.Get_Int(section, "BuildLimitGroup.Factor", BuildGroupFactor);
	OptionalKeys::Read(ini, section, "BuildLimitGroup.ContentIfAnyMatch", IsBuildGroupAnyMatch);
	OptionalKeys::Read(ini, section, "BuildLimitGroup.NotBuildableIfQueueMatch", IsBuildGroupQueueMatch);
	Read_Any_Types(ini, section, "BuildLimitGroup.ExtraLimit.Types", BuildGroupExtraTypes);
	BuildGroupExtraLimits = Get_Int_Vector(ini, section, "BuildLimitGroup.ExtraLimit.Nums", BuildGroupExtraLimits);
	BuildGroupExtraCounts = Get_Int_Vector(ini, section, "BuildLimitGroup.ExtraLimit.MaxCount", BuildGroupExtraCounts);
	BuildGroupExtraMaximum = ini.Get_Int(section, "BuildLimitGroup.ExtraLimit.MaxNum", BuildGroupExtraMaximum);

	Read_Curtain_Effect(ini, section, "IronCurtain.Effect", IronCurtainEffect);
	Read_Curtain_Effect(ini, section, "ForceShield.Effect", ForceShieldEffect);
	IronCurtainWarhead = TGet_Class(ini, section, "IronCurtain.KillWarhead", IronCurtainWarhead);
	ForceShieldWarhead = TGet_Class(ini, section, "ForceShield.KillWarhead", ForceShieldWarhead);
	WarpOutWeapon = TGet_Class(ini, section, "WarpOutWeapon", WarpOutWeapon);
	WarpInWeapon = TGet_Class(ini, section, "WarpInWeapon", WarpInWeapon);
	WarpInNearWeapon = TGet_Class(ini, section, "WarpInMinRangeWeapon", WarpInNearWeapon);
	IsWarpDamageDistance = ini.Get_Bool(section, "WarpInWeapon.UseDistanceAsDamage", IsWarpDamageDistance);
	if (kind == RTTI_AIRCRAFTTYPE || kind == RTTI_UNITTYPE) {
		YellowImage = Read_Type_Of_Kind(ini, section, "Image.ConditionYellow", YellowImage, kind);
		RedImage = Read_Type_Of_Kind(ini, section, "Image.ConditionRed", RedImage, kind);
	}
	OreEater.Read(ini, section);
	BuildGroupsExist = BuildGroupsExist || BuildGroupTypes.Count() > 0;
	IsIgnoredForBaseCenter = ini.Get_Bool(section, "IgnoreForBaseCenter", IsIgnoredForBaseCenter);
	if (ini.Is_Present(section, "DropCrate")) {
		DropCrate = ini.Get_CrateType(section, "DropCrate", CRATE_MONEY);
	}
	OptionalKeys::Read(ini, section, "UseDisguiseMovementSpeed", MovesLikeDisguise);
	IsLowDeployPriority = ini.Get_Bool(section, "LowDeployPriority", IsLowDeployPriority);
	IsHighDeployPriority = ini.Get_Bool(section, "HighDeployPriority", IsHighDeployPriority);
	Read_Any_Types(ini, section, "DeployForbidTypes", DeployForbidTypes);
}


void PhobosTechnoKeys::Serialize(SaveStreamClass & stream)
{
	Visit(*this, [&stream](auto & value) {stream.Serialize(value);});
	BuildGroupsExist = BuildGroupsExist || BuildGroupTypes.Count() > 0;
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

	IsSelectingWeaponForWalls = ini.Get_Bool(COMBAT, "AllowWeaponSelectAgainstWalls", IsSelectingWeaponForWalls);
	IsRecountingBurst = ini.Get_Bool(GENERAL, "RecountBurst", IsRecountingBurst);
	IsRearmStoppedUnderEMP = ini.Get_Bool(GENERAL, "NoRearm.UnderEMP", IsRearmStoppedUnderEMP);
	IsRearmStoppedWarped = ini.Get_Bool(GENERAL, "NoRearm.Temporal", IsRearmStoppedWarped);
	IsReloadStoppedUnderEMP = ini.Get_Bool(GENERAL, "NoReload.UnderEMP", IsReloadStoppedUnderEMP);
	IsReloadStoppedWarped = ini.Get_Bool(GENERAL, "NoReload.Temporal", IsReloadStoppedWarped);
	IsReloadingInTransport = ini.Get_Bool(GENERAL, "ReloadInTransport", IsReloadingInTransport);
	VeteranReload = ini.Get_Double(GENERAL, "VeteranReload", VeteranReload);
	OptionalKeys::Read(ini, GENERAL, "VeteranEmptyReload", VeteranEmptyReload);
	VeteranRange = ini.Get_Double(GENERAL, "VeteranRange", VeteranRange);
	OverloadSparkCount = ini.Get_Int(COMBAT, "Overload.ParticleSysCount", OverloadSparkCount);
	BerserkTargetHouses = Get_Phobos_Flags(ini, COMBAT, "BerzerkTargeting", BerserkTargetHouses, PhobosRules::HOUSE_NAMES);

	static char const * const AUDIOVISUAL = "AudioVisual";
	Read_Types(ini, AUDIOVISUAL, "Promote.VeteranAnimation", VeteranAnims);
	Read_Types(ini, AUDIOVISUAL, "Promote.EliteAnimation", EliteAnims);
	Read_Types(ini, AUDIOVISUAL, "CloakAnims", CloakAnims);
	Read_Types(ini, AUDIOVISUAL, "DecloakAnims", DecloakAnims);
	OptionalKeys::Read(ini, GENERAL, "Cloak.KickOutParasite", IsCloakKickingParasite);
	IsCreatedVoiceGlobal = ini.Get_Bool(AUDIOVISUAL, "IsVoiceCreatedGlobal", IsCreatedVoiceGlobal);
	RadarJamHouses = Get_Phobos_Flags(ini, GENERAL, "RadarJamHouses", RadarJamHouses, PhobosRules::HOUSE_NAMES);
	OptionalKeys::Read(ini, GENERAL, "RadarJamDelay", RadarJamDelay);
	IsMovingLikeDisguise = ini.Get_Bool(GENERAL, "UseDisguiseMovementSpeed", IsMovingLikeDisguise);

	IsBuildGroupAnyMatch = ini.Get_Bool(GENERAL, "BuildLimitGroup.ContentIfAnyMatch", IsBuildGroupAnyMatch);
	IsBuildGroupQueueMatch = ini.Get_Bool(GENERAL, "BuildLimitGroup.NotBuildableIfQueueMatch", IsBuildGroupQueueMatch);
	OptionalKeys::Read(ini, GENERAL, "InfantryGainSelfHealCap", InfantryHealingCap);
	OptionalKeys::Read(ini, GENERAL, "UnitsGainSelfHealCap", UnitHealingCap);
	static char const * const COMBAT_DAMAGE = "CombatDamage";
	std::optional<CurtainEffect> effect;
	Read_Curtain_Effect(ini, COMBAT_DAMAGE, "IronCurtain.EffectOnOrganics", effect);
	IronCurtainEffect = effect.value_or(IronCurtainEffect);
	effect.reset();
	Read_Curtain_Effect(ini, COMBAT_DAMAGE, "ForceShield.EffectOnOrganics", effect);
	ForceShieldEffect = effect.value_or(ForceShieldEffect);
	IronCurtainWarhead = TGet_Class(ini, COMBAT_DAMAGE, "IronCurtain.KillOrganicsWarhead", IronCurtainWarhead);
	ForceShieldWarhead = TGet_Class(ini, COMBAT_DAMAGE, "ForceShield.KillOrganicsWarhead", ForceShieldWarhead);
	SequenceRates.Read(ini, AUDIOVISUAL, "Sequence.", ".DefaultRate", ".DefaultNormalized");

	IsPassiveHouseHealing = ini.Get_Bool(GENERAL, "GainSelfHealAllowMultiplayPassive", IsPassiveHouseHealing);
	IsHealingFromPlayerControl = ini.Get_Bool(GENERAL, "GainSelfHealFromPlayerControl", IsHealingFromPlayerControl);
	IsHealingFromAllies = ini.Get_Bool(GENERAL, "GainSelfHealFromAllies", IsHealingFromAllies);
	InfantryHealingPips = ini.Get_Point(AUDIOVISUAL, "Pips.SelfHeal.Infantry", InfantryHealingPips);
	UnitHealingPips = ini.Get_Point(AUDIOVISUAL, "Pips.SelfHeal.Units", UnitHealingPips);
	BuildingHealingPips = ini.Get_Point(AUDIOVISUAL, "Pips.SelfHeal.Buildings", BuildingHealingPips);
	if (ini.Is_Present(AUDIOVISUAL, "Pips.SelfHeal.Infantry.Offset")) {
		InfantryHealingOffset = ini.Get_Point(AUDIOVISUAL, "Pips.SelfHeal.Infantry.Offset", TPoint2D<int>(25, -35));
	}
	if (ini.Is_Present(AUDIOVISUAL, "Pips.SelfHeal.Units.Offset")) {
		UnitHealingOffset = ini.Get_Point(AUDIOVISUAL, "Pips.SelfHeal.Units.Offset", TPoint2D<int>(33, -32));
	}
	BuildingHealingOffset = ini.Get_Point(AUDIOVISUAL, "Pips.SelfHeal.Buildings.Offset", BuildingHealingOffset);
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
	stream.Serialize(GattlingIdleFrames);
	stream.Serialize(IsGattlingSlowing);
	stream.Serialize(GattlingTargetID);
	stream.Serialize(OreEaterWait);
	stream.Serialize(BurstWeapon);
	stream.Serialize(DisguiseFrame);
}


// The first or second weapon the object fires now, as its turret or its gattling stage gives it, or -1 when it has none.
static int Current_Weapon_Slot(TechnoClass const & object, bool is_second)
{
	if (object.TClass->Fires_Turret_Weapon()) {
		return(is_second ? -1 : std::max(object.CurrentWeaponNumber, 0));
	}
	return((object.TClass->IsGattling ? object.CurrentGattlingStage * 2 : 0) + (is_second ? 1 : 0));
}


static bool Selects_Weapon_For_Walls(TechnoTypeClass const & type)
{
	return(type.TechnoKeys->SelectsWeaponForWalls.value_or(Rule->TechnoKeys->IsSelectingWeaponForWalls));
}


static bool Breaks_Wall(WeaponTypeClass const * weapon, OverlayTypeClass const & wall)
{
	return(weapon != NULL && weapon->WarheadPtr != NULL
		&& (weapon->WarheadPtr->IsWallDestroyer || (weapon->WarheadPtr->IsWoodDestroyer && wall.Armor == ARMOR_WOOD)));
}


// Do the attached effects of the object itself forbid it this weapon?
static bool Effects_Forbid_Weapon(TechnoClass const & object, WeaponTypeClass const * weapon)
{
	return(weapon != NULL && weapon->EffectRequire.IsCheckOnFirer
		&& !Effect_Requirements_Allow(weapon->EffectRequire, weapon->WarheadPtr, &object, &object));
}


// Is the weapon the one an object without ammunition still fires, or may it fire any?
static bool Is_No_Ammo_Weapon(TechnoClass const & object, int slot)
{
	TechnoTypeClass const & type = *object.TClass;
	return(type.MaxAmmo > 0 && object.Ammo <= type.NoAmmoAmount && (type.NoAmmoWeapon == slot || type.NoAmmoWeapon == -1));
}


static int Wall_Weapon_Slot(TechnoClass const & object, OverlayTypeClass const & wall)
{
	int const first_slot = Current_Weapon_Slot(object, false);
	int const second_slot = Current_Weapon_Slot(object, true);
	if (second_slot < 0) {
		return(first_slot);
	}
	WeaponTypeClass const * const first = object.Get_Class_Weapon_Data(first_slot)->Weapon;
	bool const is_first_forbidden = Effects_Forbid_Weapon(object, first);
	if (Breaks_Wall(first, wall) && !Is_No_Ammo_Weapon(object, 1) && !is_first_forbidden) {
		return(first_slot);
	}
	WeaponTypeClass const * const second = object.Get_Class_Weapon_Data(second_slot)->Weapon;
	if (Breaks_Wall(second, wall) && !Effects_Forbid_Weapon(object, second)
		&& (!object.TClass->TechnoKeys->IsSecondWeaponHeldBack || is_first_forbidden)) {
		return(second_slot);
	}
	return(first_slot);
}


WeaponTypeClass const * Weapon_For_Wall(TechnoClass const & object, OverlayTypeClass const & wall, WeaponTypeClass const * otherwise)
{
	if (!Selects_Weapon_For_Walls(*object.TClass)) {
		return(otherwise);
	}
	WeaponTypeClass const * const weapon = object.Get_Class_Weapon_Data(Wall_Weapon_Slot(object, wall))->Weapon;
	return(weapon != NULL ? weapon : otherwise);
}


int Weapon_Slot_For_Wall(TechnoClass const & object, CellClass const & cell)
{
	if (!Selects_Weapon_For_Walls(*object.TClass) || cell.Overlay == OVERLAY_NONE) {
		return(-1);
	}
	OverlayTypeClass const & wall = *OverlayTypes[cell.Overlay];
	if (!wall.IsWall || cell.OverlayData / 16 == wall.DamageLevels) {
		return(-1);
	}
	return(Wall_Weapon_Slot(object, wall));
}


bool Keeps_First_Weapon(TechnoClass const & object, WeaponTypeClass const & first, WeaponTypeClass const & second, AbstractClass const * target)
{
	PhobosTechnoKeys const & keys = *object.TClass->TechnoKeys;
	if (!keys.IsSecondWeaponHeldBack || Is_No_Ammo_Weapon(object, 1)) {
		return(false);
	}
	TechnoClass const * const techno = target->As_TechnoClass();
	if (keys.IsSecondWeaponFreeForAir && techno != NULL && second.Bullet != NULL && Is_Shot_At_Layer(*second.Bullet, *techno)) {
		return(false);
	}
	return(Effect_Requirements_Allow(first.EffectRequire, first.WarheadPtr, &object, target));
}


std::optional<int> Gattling_Drop(TechnoClass & object, int frames)
{
	TechnoTypeClass const & type = *object.TClass;
	PhobosTechnoKeys const & keys = *type.TechnoKeys;
	if (keys.GattlingRateDownDelay < 0) {
		return(std::nullopt);
	}
	PhobosTechnoState & state = *object.TechnoState;
	state.GattlingIdleFrames += frames;
	int const due = state.GattlingIdleFrames - (state.IsGattlingSlowing ? 0 : keys.GattlingRateDownDelay);
	if (due <= 0 && frames != 0) {
		return(std::nullopt);
	}
	state.GattlingIdleFrames = 0;
	state.IsGattlingSlowing = true;
	return(frames != 0 ? (object.Ammo <= keys.GattlingCoverAmmo ? keys.GattlingCoverValue : type.RateDown) * due : 0);
}


// RateDown.Reset: a gattling weapon without a target, or with another one, starts again at its first stage.
static void Reset_Gattling_With_Target(TechnoClass & object)
{
	PhobosTechnoState & state = *object.TechnoState;
	int const target = object.TarCom != NULL ? object.TarCom->Fetch_ID() : -1;
	if (object.TarCom != NULL && target == state.GattlingTargetID) {
		return;
	}
	state.GattlingTargetID = target;
	state.GattlingIdleFrames = 0;
	state.IsGattlingSlowing = false;
	if (object.CurrentGattlingStage != 0) {
		object.Reset_Gattling();
	}
	object.GattlingValue = 0;
}


bool Recount_Burst(TechnoClass & object, WeaponTypeClass const & weapon)
{
	if (!object.TClass->TechnoKeys->RecountsBurst.value_or(Rule->TechnoKeys->IsRecountingBurst)) {
		return(false);
	}
	WeaponTypeClass const * const last = object.TechnoState->BurstWeapon;
	object.TechnoState->BurstWeapon = &weapon;
	if (object.BurstIndex == 0 || last == &weapon) {
		return(false);
	}
	int const shots = object.BurstIndex;
	object.BurstIndex = 0;
	if (last == NULL || last->Burst <= 0) {
		return(false);
	}
	int const wait = PhobosRules::Burst_Part_Delay(shots, last->Burst, last->ROF, object.AttachedEffects.ROF_Multiplier()) - (Frame - object.LastFireFrame);
	if (wait <= 0) {
		return(false);
	}
	object.ChargeTurretDelay = wait;
	object.Arm = wait;
	AUTOTEST_LOG("burst of %s ends after %d shots, %d frames to wait\n", object.TClass->Name(), shots, wait);
	return(true);
}


void Share_Ammunition(TechnoClass & transport)
{
	TechnoTypeClass const & type = *transport.TClass;
	if (!type.TechnoKeys->IsAmmoShared || !type.IsOpenTopped || type.MaxAmmo <= 0) {
		return;
	}
	int const group = type.TechnoKeys->AmmoSharedGroup;
	transport.Cargo.For_Each_Attached([&](FootClass * passenger) {
		PhobosTechnoKeys const & keys = *passenger->TClass->TechnoKeys;
		if (keys.IsAmmoShared && (group < 0 || group == keys.AmmoSharedGroup) && transport.Ammo > 0 && passenger->Ammo < passenger->TClass->MaxAmmo) {
			transport.Ammo--;
			passenger->Ammo++;
			AUTOTEST_LOG("%s takes a shot from %s: %d and %d left\n", passenger->TClass->Name(), type.Name(), passenger->Ammo, transport.Ammo);
		}
	});
}


int Veteran_Reload_Delay(TechnoClass const & object, int delay, bool is_empty)
{
	if (delay <= 0 || !object.Has_Ability(is_empty ? ABILITY_EMPTY_RELOAD : ABILITY_RELOAD)) {
		return(delay);
	}
	PhobosTechnoKeys const & keys = *object.TClass->TechnoKeys;
	PhobosTechnoGlobals const & rules = *Rule->TechnoKeys;
	double const multiplier = is_empty
		? keys.VeteranEmptyReload.value_or(rules.VeteranEmptyReload.value_or(rules.VeteranReload))
		: keys.VeteranReload.value_or(rules.VeteranReload);
	return(std::max(1, (int)(delay * multiplier)));
}


int Veteran_Weapon_Range(TechnoClass const & object, int range)
{
	// A range of -512 reaches everywhere.
	if (range == -512 || !object.Has_Ability(ABILITY_RANGE)) {
		return(range);
	}
	return((int)(range * std::max(object.TClass->TechnoKeys->VeteranRange.value_or(Rule->TechnoKeys->VeteranRange), 0.0)));
}


bool Reloads_In_Transport(TechnoTypeClass const & type)
{
	return(type.MaxAmmo > 0 && type.TechnoKeys->ReloadsInTransport.value_or(Rule->TechnoKeys->IsReloadingInTransport));
}


// NoRearm and NoReload: gives a timer back the frame that has just passed.
static void Hold_Timers(TechnoClass & object)
{
	bool const is_warped = object.IsBeingWarpedOut;
	if (!is_warped && object.StunDuration <= 0 && !object.IsDeactivated) {
		return;
	}
	PhobosTechnoKeys const & keys = *object.TClass->TechnoKeys;
	PhobosTechnoGlobals const & rules = *Rule->TechnoKeys;
	bool const holds_arm = is_warped ? keys.StopsRearmWarped.value_or(rules.IsRearmStoppedWarped) : keys.StopsRearmUnderEMP.value_or(rules.IsRearmStoppedUnderEMP);
	bool const holds_reload = is_warped ? keys.StopsReloadWarped.value_or(rules.IsReloadStoppedWarped) : keys.StopsReloadUnderEMP.value_or(rules.IsReloadStoppedUnderEMP);
	if (holds_arm && object.Arm.Value() > 0) {
		object.Arm = object.Arm.Value() + 1;
	}
	if (holds_reload && object.Reload.Value() > 0) {
		object.Reload = object.Reload.Value() + 1;
	}
}


// ReloadInTransport: the passengers of a transport on the map count their reload timers as they do outside.
static void Reload_Passengers(TechnoClass & carrier)
{
	carrier.Cargo.For_Each_Attached([](FootClass * passenger) {
		if (passenger->RTTI != RTTI_AIRCRAFT && Reloads_In_Transport(*passenger->TClass)) {
			passenger->Reload_Ammunition();
		}
	});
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
	if (object.TClass->IsGattling && object.TClass->TechnoKeys->IsGattlingResetWithTarget) {
		Reset_Gattling_With_Target(object);
	}
	Hold_Timers(object);
	Reload_Passengers(object);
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
	if (foot.TClass->TechnoKeys->OreEater.Delay >= 0) {
		Ore_Eater_AI(foot);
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
