/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-only
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
// Parts adapted from Phobos (https://github.com/Phobos-developers/Phobos), src/Ext/Building and src/Ext/BuildingType, GPL-3.0-only.

#include "always.h"

#include "phobosbuilding.h"

#include "_map.h"
#include "_rules.h"
#include "animtype.h"
#include "autotest.h"
#include "building.h"
#include "autotest.h"
#include "builtype.h"
#include "ccini.h"
#include "cell.h"
#include "crc.h"
#include "foot.h"
#include "globals.h"
#include "house.h"
#include "mouse.h"
#include "phobostarget.h"
#include "rules.h"
#include "savestream.h"
#include "scenario.h"
#include "suprkeys.h"
#include "suprtype.h"
#include "techtype.h"
#include "voc.h"
#include "weapon.h"

#include <algorithm>


bool PhobosBuildingKeys::EnhancersExist = false;
bool PhobosBuildingKeys::ExcludedFactoriesExist = false;


namespace {

SuperWeaponType Super_Named(std::string const & name, SuperWeaponType fallback)
{
	return(name.empty() ? fallback : SuperWeaponTypeClass::From_Name(name.c_str()));
}


std::optional<bool> Get_Switch(CCINIClass const & ini, char const * section, char const * entry, std::optional<bool> fallback)
{
	return(ini.Is_Present(section, entry) ? std::optional<bool>(ini.Get_Bool(section, entry, fallback.value_or(false))) : fallback);
}


std::optional<int> Get_Number(CCINIClass const & ini, char const * section, char const * entry, std::optional<int> fallback)
{
	return(ini.Is_Present(section, entry) ? std::optional<int>(ini.Get_Int(section, entry, fallback.value_or(0))) : fallback);
}


std::optional<double> Get_Decimal(CCINIClass const & ini, char const * section, char const * entry, std::optional<double> fallback)
{
	return(ini.Is_Present(section, entry) ? std::optional<double>(ini.Get_Double(section, entry, fallback.value_or(0.0))) : fallback);
}

}


void PhobosBuildingKeys::Read(CCINIClass const & ini, char const * section)
{
	IsGrindingAllowOwner = ini.Get_Bool(section, "Grinding.AllowOwner", IsGrindingAllowOwner);
	GrindingAllowAllies = Get_Switch(ini, section, "Grinding.AllowAllies", GrindingAllowAllies);
	SuperKeyParse::Techno_List(ini.Get_String(section, "Grinding.AllowTypes"), GrindingAllowTypes);
	SuperKeyParse::Techno_List(ini.Get_String(section, "Grinding.DisallowTypes"), GrindingDisallowTypes);
	IsGrindingPlayDieSound = ini.Get_Bool(section, "Grinding.PlayDieSound", IsGrindingPlayDieSound);
	GrindingSound = ini.Get_VocType(section, "Grinding.Sound", GrindingSound);
	GrindingWeapon = SuperKeyParse::Weapon_Made(ini.Get_String(section, "Grinding.Weapon"), GrindingWeapon);
	GrindingWeaponCredits = ini.Get_Int(section, "Grinding.Weapon.RequiredCredits", GrindingWeaponCredits);
	IsZeroDamageAllowed = ini.Get_Bool(section, "CanC4.AllowZeroDamage", IsZeroDamageAllowed);
	IsSoldUndeployed = ini.Get_Bool(section, "UndeploysInto.Sellable", IsSoldUndeployed);
	SuperKeyParse::Building_List(ini.Get_String(section, "PowerPlantEnhancer.PowerPlants"), EnhancedPlants);
	EnhancerRange = ini.Get_Double(section, "PowerPlantEnhancer.Range", EnhancerRange);
	EnhancerAmount = ini.Get_Int(section, "PowerPlantEnhancer.Amount", EnhancerAmount);
	EnhancerFactor = ini.Get_Float(section, "PowerPlantEnhancer.Factor", EnhancerFactor);
	EnhancerMaxCount = ini.Get_Int(section, "PowerPlantEnhancer.MaxCount", EnhancerMaxCount);
	PowerDamageFactor = ini.Get_Double(section, "PowerPlant.DamageFactor", PowerDamageFactor);
	SuperKeyParse::Techno_List(ini.Get_String(section, "FactoryPlant.AllowTypes"), PlantAllowTypes);
	SuperKeyParse::Techno_List(ini.Get_String(section, "FactoryPlant.DisallowTypes"), PlantDisallowTypes);
	PlantMaxCount = ini.Get_Int(section, "FactoryPlant.MaxCount", PlantMaxCount);
	CloningPowered = Get_Switch(ini, section, "Cloning.Powered", CloningPowered);
	IsExcludedFromFactoryBonus = ini.Get_Bool(section, "ExcludeFromMultipleFactoryBonus", IsExcludedFromFactoryBonus);
	EnhancersExist = EnhancersExist || Is_Enhancer();
	ExcludedFactoriesExist = ExcludedFactoriesExist || IsExcludedFromFactoryBonus;
	OccupyDamageMultiplier = Get_Decimal(ini, section, "OccupyDamageMultiplier", OccupyDamageMultiplier);
	OccupyROFMultiplier = Get_Decimal(ini, section, "OccupyROFMultiplier", OccupyROFMultiplier);
	BunkerDamageMultiplier = Get_Decimal(ini, section, "BunkerDamageMultiplier", BunkerDamageMultiplier);
	// The doubled Mult is how Phobos spells the key.
	BunkerROFMultiplier = Get_Decimal(ini, section, "BunkerROFMultMultiplier", BunkerROFMultiplier);
	BunkerWallsUpSound = ini.Get_VocType(section, "BunkerWallsUpSound", BunkerWallsUpSound);
	BunkerWallsDownSound = ini.Get_VocType(section, "BunkerWallsDownSound", BunkerWallsDownSound);
	BunkerStateUpdateDelay = Get_Number(ini, section, "BunkerStateUpdateDelay", BunkerStateUpdateDelay);
	UnitsRepairRate = Get_Decimal(ini, section, "Units.RepairRate", UnitsRepairRate);
	UnitsRepairStep = Get_Number(ini, section, "Units.RepairStep", UnitsRepairStep);
	UnitsRepairPercent = Get_Decimal(ini, section, "Units.RepairPercent", UnitsRepairPercent);
	UnitsUseRepairCost = Get_Switch(ini, section, "Units.UseRepairCost", UnitsUseRepairCost);
	BuildingRepairedSound = ini.Get_VocType(section, "BuildingRepairedSound", BuildingRepairedSound);
	CloneStrength = Get_Percent_List(ini, section, "InitialStrength.Cloning", CloneStrength);
	OverpowerKeepOnline = ini.Get_Int(section, "Overpower.KeepOnline", OverpowerKeepOnline);
	OverpowerChargeWeapon = ini.Get_Int(section, "Overpower.ChargeWeapon", OverpowerChargeWeapon);
	SuperKeyParse::Building_List(ini.Get_String(section, "Adjacent.Allowed"), AdjacentAllowed);
	SuperKeyParse::Building_List(ini.Get_String(section, "Adjacent.Disallowed"), AdjacentDisallowed);
	IsAdjacentProhibited = ini.Get_Bool(section, "Adjacent.Disallowed.Prohibit", IsAdjacentProhibited);
	AdjacentProhibitDistance = ini.Get_Int(section, "Adjacent.Disallowed.ProhibitDistance", AdjacentProhibitDistance);
	IsNoBuildAreaOnBuildup = ini.Get_Bool(section, "NoBuildAreaOnBuildup", IsNoBuildAreaOnBuildup);
	SuperKeyParse::Building_List(ini.Get_String(section, "PowersUp.Buildings"), UpgradedBuildings);
	UpgradedOwner = Get_Affected_Houses(ini, section, "PowersUp.Owner", UpgradedOwner);
	TurretFrames.Idle = ini.Get_Int(section, "TurretAnim.IdleFrames", TurretFrames.Idle);
	TurretFrames.LowPowerIdle = ini.Get_Int(section, "TurretAnim.LowPowerIdleFrames", TurretFrames.LowPowerIdle);
	TurretFrames.Firing = ini.Get_Int(section, "TurretAnim.FiringFrames", TurretFrames.Firing);
	TurretFrames.LowPowerFiring = ini.Get_Int(section, "TurretAnim.LowPowerFiringFrames", TurretFrames.LowPowerFiring);
	TurretFrames.IdleRate = ini.Get_Int(section, "TurretAnim.IdleRate", TurretFrames.IdleRate);
	TurretFrames.FiringRate = ini.Get_Int(section, "TurretAnim.FiringRate", TurretFrames.FiringRate);
	SellBuildupLength = ini.Get_Int(section, "SellBuildupLength", SellBuildupLength);
	NoAlphaImageOnBuildup = Get_Switch(ini, section, "NoAlphaImageOnBuildup", NoAlphaImageOnBuildup);
	IsDamageSoundDisabled = ini.Get_Bool(section, "DisableDamageSound", IsDamageSoundDisabled);
	if (ini.Is_Present(section, "BarracksExitCell")) {
		BarracksExitCell = ini.Get_Point(section, "BarracksExitCell", BarracksExitCell.value_or(TPoint2D<int>(0, 0)));
	}
	int const docks = std::max(1, ini.Get_Int(section, "NumberOfDocks", (int)DockingDirs.size()));
	DockingDirs.resize(docks, -1);
	DockingDirs[0] = ini.Get_Int(section, "AircraftDockingDir", DockingDirs[0]);
	for (int dock = 0; dock < docks; dock++) {
		char entry[32];
		snprintf(entry, sizeof(entry), "AircraftDockingDir%d", dock);
		DockingDirs[dock] = ini.Get_Int(section, entry, DockingDirs[dock]);
	}
	IsConsideredVehicle = Get_Switch(ini, section, "ConsideredVehicle", IsConsideredVehicle);
	IsDestroyableObstacle = ini.Get_Bool(section, "IsDestroyableObstacle", IsDestroyableObstacle);
	SyncLinkedOwner = Get_Switch(ini, section, "BuildingRadioLink.SyncOwner", SyncLinkedOwner);
	RevealToAllRadius = Get_Number(ini, section, "RevealToAll.Radius", RevealToAllRadius);
	DeployFireDelay = Get_Number(ini, section, "DeployFireDelay", DeployFireDelay);
	GuardRetryDelay = Get_Int_Vector(ini, section, "GuardRetryDelay", GuardRetryDelay);
	StartFacing = Get_Number(ini, section, "StartFacing", StartFacing);
	StartFacingRandom = Get_Switch(ini, section, "StartFacing.Random", StartFacingRandom);
	SpyVictimSuperWeapon = Super_Named(ini.Get_String(section, "SpyEffect.VictimSuperWeapon"), SpyVictimSuperWeapon);
	SpyInfiltratorSuperWeapon = Super_Named(ini.Get_String(section, "SpyEffect.InfiltratorSuperWeapon"), SpyInfiltratorSuperWeapon);
}


void PhobosBuildingKeys::Read_Art(CCINIClass const & art, char const * section)
{
	RoofAnim = SuperKeyParse::Anim_Named(art.Get_String(section, "RoofProductionAnim"), RoofAnim);
	RoofAnimDamaged = SuperKeyParse::Anim_Named(art.Get_String(section, "RoofProductionAnimDamaged"), RoofAnimDamaged);
	RoofAnimGarrisoned = SuperKeyParse::Anim_Named(art.Get_String(section, "RoofProductionAnimGarrisoned"), RoofAnimGarrisoned);
	RoofAnimX = Get_Number(art, section, "RoofProductionAnimX", RoofAnimX);
	RoofAnimY = Get_Number(art, section, "RoofProductionAnimY", RoofAnimY);
	RoofAnimYSort = Get_Number(art, section, "RoofProductionAnimYSort", RoofAnimYSort);
	RoofAnimZAdjust = Get_Number(art, section, "RoofProductionAnimZAdjust", RoofAnimZAdjust);
	RoofAnimPowered = Get_Switch(art, section, "RoofProductionAnimPowered", RoofAnimPowered);
	RoofAnimPoweredLight = Get_Switch(art, section, "RoofProductionAnimPoweredLight", RoofAnimPoweredLight);
	RoofAnimPoweredEffect = Get_Switch(art, section, "RoofProductionAnimPoweredEffect", RoofAnimPoweredEffect);
	RoofAnimPoweredSpecial = Get_Switch(art, section, "RoofProductionAnimPoweredSpecial", RoofAnimPoweredSpecial);
	IsRefineryNormalActiveAnim = art.Get_Bool(section, "Refinery.UseNormalActiveAnim", IsRefineryNormalActiveAnim);
	IsZShapeMovedOnBuildup = art.Get_Bool(section, "ZShapePointMove.OnBuildup", IsZShapeMovedOnBuildup);
	IsAnimDelayedBurst = art.Get_Bool(section, "IsAnimDelayedBurst", IsAnimDelayedBurst);
	DockingDefaultToPoseDir = Get_Switch(art, section, "AircraftDockingDir.DefaultToPoseDir", DockingDefaultToPoseDir);
}


void PhobosBuildingKeys::Serialize(SaveStreamClass & stream)
{
	stream.Serialize(IsGrindingAllowOwner);
	stream.Serialize(GrindingAllowAllies);
	stream.Serialize(GrindingAllowTypes);
	stream.Serialize(GrindingDisallowTypes);
	stream.Serialize(IsGrindingPlayDieSound);
	stream.Serialize(GrindingSound);
	stream.Serialize(GrindingWeapon);
	stream.Serialize(GrindingWeaponCredits);
	stream.Serialize(IsZeroDamageAllowed);
	stream.Serialize(IsSoldUndeployed);
	stream.Serialize(EnhancedPlants);
	stream.Serialize(EnhancerRange);
	stream.Serialize(EnhancerAmount);
	stream.Serialize(EnhancerFactor);
	stream.Serialize(EnhancerMaxCount);
	stream.Serialize(PowerDamageFactor);
	stream.Serialize(PlantAllowTypes);
	stream.Serialize(PlantDisallowTypes);
	stream.Serialize(PlantMaxCount);
	stream.Serialize(CloningPowered);
	stream.Serialize(IsExcludedFromFactoryBonus);
	if (stream.Is_Loading()) {
		EnhancersExist = EnhancersExist || Is_Enhancer();
		ExcludedFactoriesExist = ExcludedFactoriesExist || IsExcludedFromFactoryBonus;
	}
	stream.Serialize(OccupyDamageMultiplier);
	stream.Serialize(OccupyROFMultiplier);
	stream.Serialize(BunkerDamageMultiplier);
	stream.Serialize(BunkerROFMultiplier);
	stream.Serialize(BunkerWallsUpSound);
	stream.Serialize(BunkerWallsDownSound);
	stream.Serialize(BunkerStateUpdateDelay);
	stream.Serialize(UnitsRepairRate);
	stream.Serialize(UnitsRepairStep);
	stream.Serialize(UnitsRepairPercent);
	stream.Serialize(UnitsUseRepairCost);
	stream.Serialize(BuildingRepairedSound);
	stream.Serialize(CloneStrength);
	stream.Serialize(OverpowerKeepOnline);
	stream.Serialize(OverpowerChargeWeapon);
	stream.Serialize(AdjacentAllowed);
	stream.Serialize(AdjacentDisallowed);
	stream.Serialize(IsAdjacentProhibited);
	stream.Serialize(AdjacentProhibitDistance);
	stream.Serialize(IsNoBuildAreaOnBuildup);
	stream.Serialize(UpgradedBuildings);
	stream.Serialize(UpgradedOwner);
	stream.Serialize(RoofAnim);
	stream.Serialize(RoofAnimDamaged);
	stream.Serialize(RoofAnimGarrisoned);
	stream.Serialize(RoofAnimX);
	stream.Serialize(RoofAnimY);
	stream.Serialize(RoofAnimYSort);
	stream.Serialize(RoofAnimZAdjust);
	stream.Serialize(RoofAnimPowered);
	stream.Serialize(RoofAnimPoweredLight);
	stream.Serialize(RoofAnimPoweredEffect);
	stream.Serialize(RoofAnimPoweredSpecial);
	stream.Serialize(TurretFrames.Idle);
	stream.Serialize(TurretFrames.LowPowerIdle);
	stream.Serialize(TurretFrames.Firing);
	stream.Serialize(TurretFrames.LowPowerFiring);
	stream.Serialize(TurretFrames.IdleRate);
	stream.Serialize(TurretFrames.FiringRate);
	stream.Serialize(IsRefineryNormalActiveAnim);
	stream.Serialize(IsZShapeMovedOnBuildup);
	stream.Serialize(IsAnimDelayedBurst);
	stream.Serialize(SellBuildupLength);
	stream.Serialize(NoAlphaImageOnBuildup);
	stream.Serialize(IsDamageSoundDisabled);
	stream.Serialize(BarracksExitCell);
	stream.Serialize(DockingDirs);
	stream.Serialize(DockingDefaultToPoseDir);
	stream.Serialize(IsConsideredVehicle);
	stream.Serialize(IsDestroyableObstacle);
	stream.Serialize(SyncLinkedOwner);
	stream.Serialize(RevealToAllRadius);
	stream.Serialize(DeployFireDelay);
	stream.Serialize(GuardRetryDelay);
	stream.Serialize(StartFacing);
	stream.Serialize(StartFacingRandom);
	stream.Serialize(SpyVictimSuperWeapon);
	stream.Serialize(SpyInfiltratorSuperWeapon);
}


void PhobosBuildingKeys::Compute_CRC(CRCEngine & crc) const
{
	crc(IsGrindingAllowOwner);
	crc(GrindingAllowTypes.Count());
	crc(GrindingDisallowTypes.Count());
	crc(GrindingWeaponCredits);
	if (IsZeroDamageAllowed) crc(IsZeroDamageAllowed);
	if (IsSoldUndeployed) crc(IsSoldUndeployed);
	crc(EnhancedPlants.Count());
	crc(EnhancerAmount);
	crc(EnhancerMaxCount);
	crc(PlantAllowTypes.Count());
	crc(PlantDisallowTypes.Count());
	crc(PlantMaxCount);
	crc(IsExcludedFromFactoryBonus);
	crc(OverpowerKeepOnline);
	crc(OverpowerChargeWeapon);
	crc(UpgradedBuildings.Count());
	crc((int)UpgradedOwner);
	crc(SellBuildupLength);
	crc(IsAnimDelayedBurst);
	crc(IsDestroyableObstacle);
	crc((int)SpyVictimSuperWeapon);
	crc((int)SpyInfiltratorSuperWeapon);
}


void Weaken_Clone(BuildingClass const & vat, TechnoClass & clone)
{
	std::vector<double> const & range = vat.Class->PhobosKeys.CloneStrength;
	if (range.empty()) {
		return;
	}
	double share = range[0];
	if (range.size() > 1 && range[0] < range[1]) {
		share = Scen->RandomNumber((int)(range[0] * 100), (int)(range[1] * 100)) / 100.0;
	}
	int const full = clone.TClass->MaxStrength;
	clone.Strength = std::clamp((int)(full * share), 1, full);
	clone.EstimatedHealth = clone.Strength;
	AUTOTEST_LOG("clone %s leaves with %d of %d\n", clone.TClass->Name(), (int)clone.Strength, full);
}


void PhobosBuildingState::Serialize(SaveStreamClass & stream)
{
	stream.Serialize(GrindingCredits);
	stream.Serialize(GrindingShotFrame);
	stream.Serialize(PadRepairFrame);
	stream.Serialize(TurretAnim.IdleFrame);
	stream.Serialize(TurretAnim.FiringFrame);
	stream.Serialize(TurretAnim.Tick);
	stream.Serialize(StartFacing);
}


RepairStepType Repair_Step_By(BuildingClass const & building, TechnoClass const & object, int step, int cost)
{
	PhobosBuildingKeys const & keys = building.Class->PhobosKeys;
	if (!keys.UnitsRepairStep && !keys.UnitsRepairPercent && !keys.UnitsUseRepairCost) {
		return{step, cost};
	}
	step = std::max(1, keys.UnitsRepairStep.value_or(step));
	if (!keys.UnitsUseRepairCost.value_or(object.RTTI != RTTI_INFANTRY)) {
		return{step, 0};
	}
	double const steps = object.TClass->MaxStrength / (double)step;
	return{step, std::max(1, (int)(object.TClass->Raw_Cost() / steps * keys.UnitsRepairPercent.value_or(Rule->RepairPercent)))};
}


double Bunker_Multiplier(TechnoClass const & bunkered, std::optional<double> PhobosBuildingKeys::* key, double fallback)
{
	BuildingClass const * const bunker = bunkered.BunkerLinkedItem != NULL ? bunkered.BunkerLinkedItem->As_BuildingClass() : NULL;
	return(bunker != NULL ? (bunker->Class->PhobosKeys.*key).value_or(fallback) : fallback);
}


bool PhobosBuildingKeys::Has_Roof_Anim(void) const
{
	return(RoofAnim != NULL || RoofAnimDamaged != NULL || RoofAnimGarrisoned != NULL || RoofAnimX || RoofAnimY || RoofAnimYSort || RoofAnimZAdjust
		|| RoofAnimPowered || RoofAnimPoweredLight || RoofAnimPoweredEffect || RoofAnimPoweredSpecial);
}


int PhobosBuildingKeys::Docking_Dir(int dock) const
{
	if (DockingDirs.empty()) {
		return(-1);
	}
	return(DockingDirs[dock >= 0 && dock < (int)DockingDirs.size() ? dock : 0]);
}


bool PhobosBuildingKeys::Makes_Cheaper(TechnoTypeClass const * type) const
{
	return((PlantAllowTypes.Count() == 0 || PlantAllowTypes.Is_In_List(type)) && !PlantDisallowTypes.Is_In_List(type));
}


bool Serves_As_Neighbour(BuildingTypeClass const & type, BuildingClass const & neighbour, HouseClass const & house)
{
	if (neighbour.Class->PhobosKeys.IsNoBuildAreaOnBuildup && neighbour.CurrentMission == MISSION_CONSTRUCTION) {
		return(false);
	}
	PhobosBuildingKeys const & keys = type.PhobosKeys;
	if (keys.AdjacentAllowed.Count() > 0 && !keys.AdjacentAllowed.Is_In_List(neighbour.Class)) {
		return(false);
	}
	return(neighbour.House != &house || !keys.AdjacentDisallowed.Is_In_List(neighbour.Class));
}


bool Is_Kept_Away(BuildingTypeClass const & type, Cell const & cell, HouseClass const & house)
{
	PhobosBuildingKeys const & keys = type.PhobosKeys;
	if (!keys.IsAdjacentProhibited || keys.AdjacentDisallowed.Count() == 0) {
		return(false);
	}
	int const reach = (keys.AdjacentProhibitDistance > 0 ? keys.AdjacentProhibitDistance : type.Adjacent) + 1;
	for (int y = cell.Y - reach; y < cell.Y + type.Height() + reach; y++) {
		for (int x = cell.X - reach; x < cell.X + type.Width() + reach; x++) {
			BuildingClass const * const building = Map[Cell(x, y)].Cell_Building();
			if (building != NULL && building->House == &house && keys.AdjacentDisallowed.Is_In_List(building->Class)) {
				return(true);
			}
		}
	}
	return(false);
}


void Update_Obstacle(BuildingClass const & obstacle, bool gone)
{
	if (!obstacle.Class->PhobosKeys.IsDestroyableObstacle) {
		return;
	}
	Cell const origin = obstacle.Get_Cell();
	for (Cell const * offset = obstacle.Class->Occupy_List(false); *offset != REFRESH_EOL; offset++) {
		Cell const cell = origin + *offset;
		if (!Map.In_Radar(cell)) {
			continue;
		}
		Map[cell].Recalc_Attributes();
		if (gone) {
			Map.Update_Cell_Zone(cell);
		} else {
			Map.Update_Cell_Zone_Constructively(cell);
		}
		Map.Update_Cell_Subzones(cell);
		AUTOTEST_LOG("obstacle %s at %d,%d passability %d\n", obstacle.Class->Name(), (int)cell.X, (int)cell.Y, (int)Map[cell].Passability);
	}
}


bool Grinder_Takes(BuildingClass const & grinder, FootClass const & object)
{
	PhobosBuildingKeys const & keys = grinder.Class->PhobosKeys;
	if (grinder.House == object.House) {
		if (!keys.IsGrindingAllowOwner) {
			return(false);
		}
	} else if (!keys.GrindingAllowAllies.value_or(true) && grinder.House->Is_Ally(object.House)) {
		return(false);
	}
	if (keys.GrindingAllowTypes.Count() > 0 && !keys.GrindingAllowTypes.Is_In_List(object.TClass)) {
		return(false);
	}
	return(!keys.GrindingDisallowTypes.Is_In_List(object.TClass));
}


bool Offers_To_Grind(BuildingClass const & grinder, FootClass const & object)
{
	return((grinder.House == object.House || grinder.Class->PhobosKeys.GrindingAllowAllies.value_or(false)) && Grinder_Takes(grinder, object));
}


bool After_Grinding(BuildingClass & grinder, FootClass const & object, int refund)
{
	PhobosBuildingKeys const & keys = grinder.Class->PhobosKeys;
	if (keys.GrindingWeapon != NULL) {
		PhobosBuildingState & state = grinder.PhobosState;
		state.GrindingCredits += refund;
		if (Frame >= state.GrindingShotFrame + keys.GrindingWeapon->ROF && state.GrindingCredits >= keys.GrindingWeaponCredits) {
			AUTOTEST_LOG("grinding weapon %s of %s after %d credits\n", keys.GrindingWeapon->Name(), grinder.Class->Name(), state.GrindingCredits);
			state.GrindingShotFrame = Frame;
			state.GrindingCredits = 0;
			grinder.Detonate_Weapon_On_Self(const_cast<WeaponTypeClass *>(keys.GrindingWeapon), keys.GrindingWeapon->Attack);
		}
	}
	if (keys.GrindingSound == VOC_NONE) {
		return(false);
	}
	Sound_Effect(keys.GrindingSound, object.Center_Coord());
	return(true);
}


PlantPowerType Enhanced_Power(BuildingTypeClass const & type, int output, BuildingClass const & plant)
{
	if (!PhobosBuildingKeys::EnhancersExist) {
		return{output, 0};
	}
	float factor = 1.0f;
	int bonus = 0;
	std::vector<BuildingTypeClass const *> applied;
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass const * const enhancer = Buildings[index];
		PhobosBuildingKeys const & keys = enhancer->Class->PhobosKeys;
		if (enhancer->House != plant.House || !keys.Is_Enhancer() || !keys.EnhancedPlants.Is_In_List(&type) || !enhancer->IsActive
				|| !enhancer->Is_In_Service() || enhancer->Strength <= 0 || !enhancer->IsOn || enhancer->StunDuration > 0 || enhancer->IsBeingWarpedOut) {
			continue;
		}
		if (keys.EnhancerRange > 0.0 && (enhancer->IsInLimbo || plant.IsInLimbo || enhancer->Distance(&plant) > keys.EnhancerRange * CELL_LEPTON)) {
			continue;
		}
		if (keys.EnhancerMaxCount > 0) {
			if (std::count(applied.begin(), applied.end(), enhancer->Class) >= keys.EnhancerMaxCount) {
				continue;
			}
			applied.push_back(enhancer->Class);
		}
		factor *= keys.EnhancerFactor;
		bonus += keys.EnhancerAmount;
	}
	float const raised = output * factor;
	return{raised < 0.0f ? -(int)(0.5f - raised) : (int)(raised + 0.5f), bonus};
}


int Factories_Without_Bonus(HouseClass const & house, RTTIType product, bool naval)
{
	int count = 0;
	if (PhobosBuildingKeys::ExcludedFactoriesExist) {
		int const * const counter = const_cast<HouseClass &>(house).Factory_Counter(product, naval);
		for (int index = 0; index < Buildings.Count(); index++) {
			BuildingClass const * const building = Buildings[index];
			if (building->House == &house && building->Class->PhobosKeys.IsExcludedFromFactoryBonus && building->IsActive && !building->IsInLimbo
					&& const_cast<HouseClass &>(house).Factory_Counter(building->Class->ToBuild, building->Class->IsNaval) == counter) {
				count++;
			}
		}
	}
	return(count);
}
