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
#include "autotest.h"
#include "building.h"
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
#include "suprkeys.h"
#include "techtype.h"
#include "voc.h"
#include "weapon.h"

#include <algorithm>


bool PhobosBuildingKeys::EnhancersExist = false;
bool PhobosBuildingKeys::ExcludedFactoriesExist = false;


namespace {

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
	stream.Serialize(TurretFrames);
	stream.Serialize(IsRefineryNormalActiveAnim);
	stream.Serialize(IsZShapeMovedOnBuildup);
	stream.Serialize(IsAnimDelayedBurst);
	stream.Serialize(SellBuildupLength);
	stream.Serialize(NoAlphaImageOnBuildup);
	stream.Serialize(IsDamageSoundDisabled);
}


void PhobosBuildingKeys::Compute_CRC(CRCEngine & crc) const
{
	crc(IsGrindingAllowOwner);
	crc(GrindingAllowTypes.Count());
	crc(GrindingDisallowTypes.Count());
	crc(GrindingWeaponCredits);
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
}


void PhobosBuildingState::Serialize(SaveStreamClass & stream)
{
	stream.Serialize(GrindingCredits);
	stream.Serialize(GrindingShotFrame);
	stream.Serialize(PadRepairFrame);
	stream.Serialize(TurretAnim);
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
