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

#include "projectilekeys.h"

#include "animtype.h"
#include "ccini.h"
#include "cell.h"
#include "crc.h"
#include "findmake.h"
#include "savestream.h"
#include "weapon.h"


namespace {

void Read_Switch(CCINIClass const & ini, char const * section, char const * entry, std::optional<bool> & value)
{
	if (ini.Is_Present(section, entry)) {
		value = ini.Get_Bool(section, entry, value.value_or(false));
	}
}


void Read_Number(CCINIClass const & ini, char const * section, char const * entry, std::optional<int> & value)
{
	if (ini.Is_Present(section, entry)) {
		value = ini.Get_Int(section, entry, value.value_or(0));
	}
}


template<class T>
void Add_If_Set(CRCEngine & crc, std::optional<T> const & value)
{
	if (value) crc(*value);
}


bool Is_Water(CellClass const & cell)
{
	LandType const land = cell.Land_Type();
	return(land == LAND_WATER || land == LAND_BEACH);
}

}


void ProjectileKeys::Read_INI(CCINIClass const & ini, char const * section)
{
	Read_Switch(ini, section, "Shrapnel.UseWeaponTargeting", ShrapnelUseWeaponTargeting);
	Read_Switch(ini, section, "Shrapnel.IgnoreHitBuildings", ShrapnelIgnoreHitBuildings);
	Read_Switch(ini, section, "AirburstWeapon.UseFiringEffects", AirburstUseFiringEffects);
	Read_Switch(ini, section, "AirburstWeapon.HeadToTarget", AirburstHeadToTarget);
	AirburstRadialFireSegments = ini.Get_Int(section, "AirburstWeapon.RadialFireSegments", AirburstRadialFireSegments);
	ReturnWeapon = TGet_Class(ini, section, "ReturnWeapon", ReturnWeapon);
	Read_Switch(ini, section, "ReturnWeapon.ApplyFirepowerMult", ReturnWeaponApplyFirepowerMult);
	Read_Switch(ini, section, "SubjectToLand", IsSubjectToLand);
	IsSubjectToLandDetonate = ini.Get_Bool(section, "SubjectToLand.Detonate", IsSubjectToLandDetonate);
	Read_Switch(ini, section, "SubjectToWater", IsSubjectToWater);
	IsSubjectToWaterDetonate = ini.Get_Bool(section, "SubjectToWater.Detonate", IsSubjectToWaterDetonate);
	IsParachuted = ini.Get_Bool(section, "Parachuted", IsParachuted);
	ParachutedFallRate = ini.Get_Int(section, "Parachuted.FallRate", ParachutedFallRate);
	Read_Number(ini, section, "Parachuted.MaxFallRate", ParachutedMaxFallRate);
	BombParachute = TGet_Class(ini, section, "BombParachute", BombParachute);
	Read_Switch(ini, section, "MissileKeepTargetCoord", MissileKeepTargetCoord);
	Read_Number(ini, section, "MissileSafetyAltitude", MissileSafetyAltitude);
	Read_Switch(ini, section, "VerticalInitialFacing", VerticalInitialFacing);
}


void ProjectileKeys::Read_Art_INI(CCINIClass const & ini, char const * section)
{
	ZAdjust = ini.Get_Int(section, "ZAdjust", ZAdjust);
}


// Only a key that is set takes part, so the rules without them keep the value they had.
void ProjectileKeys::Compute_CRC(CRCEngine & crc) const
{
	Add_If_Set(crc, ShrapnelUseWeaponTargeting);
	Add_If_Set(crc, ShrapnelIgnoreHitBuildings);
	Add_If_Set(crc, AirburstUseFiringEffects);
	Add_If_Set(crc, AirburstHeadToTarget);
	if (AirburstRadialFireSegments != 0) crc(AirburstRadialFireSegments);
	if (ReturnWeapon != nullptr) crc(ReturnWeapon->Fetch_ID());
	Add_If_Set(crc, ReturnWeaponApplyFirepowerMult);
	Add_If_Set(crc, IsSubjectToLand);
	Add_If_Set(crc, IsSubjectToWater);
	if (!IsSubjectToLandDetonate) crc(IsSubjectToLandDetonate);
	if (!IsSubjectToWaterDetonate) crc(IsSubjectToWaterDetonate);
	if (IsParachuted) {
		crc(IsParachuted);
		crc(ParachutedFallRate);
		Add_If_Set(crc, ParachutedMaxFallRate);
	}
	Add_If_Set(crc, MissileKeepTargetCoord);
	Add_If_Set(crc, MissileSafetyAltitude);
	Add_If_Set(crc, VerticalInitialFacing);
}


void ProjectileKeys::Serialize(SaveStreamClass & stream)
{
	stream.Serialize(ShrapnelUseWeaponTargeting);
	stream.Serialize(ShrapnelIgnoreHitBuildings);
	stream.Serialize(AirburstUseFiringEffects);
	stream.Serialize(AirburstHeadToTarget);
	stream.Serialize(AirburstRadialFireSegments);
	stream.Serialize(ReturnWeapon);
	stream.Serialize(ReturnWeaponApplyFirepowerMult);
	stream.Serialize(IsSubjectToLand);
	stream.Serialize(IsSubjectToWater);
	stream.Serialize(IsSubjectToLandDetonate);
	stream.Serialize(IsSubjectToWaterDetonate);
	stream.Serialize(IsParachuted);
	stream.Serialize(ParachutedFallRate);
	stream.Serialize(ParachutedMaxFallRate);
	stream.Serialize(BombParachute);
	stream.Serialize(MissileKeepTargetCoord);
	stream.Serialize(MissileSafetyAltitude);
	stream.Serialize(VerticalInitialFacing);
	stream.Serialize(ZAdjust);
}


void ProjectileKeys::Detach(AbstractClass const * target)
{
	if (target == ReturnWeapon) {
		ReturnWeapon = nullptr;
	}
	if (target == BombParachute) {
		BombParachute = nullptr;
	}
}


bool ProjectileKeys::Is_Shot_Blocked(CellClass const & cell) const
{
	return((Is_Water(cell) ? IsSubjectToWater : IsSubjectToLand).value_or(false));
}


bool ProjectileKeys::Is_Burst_Over(CellClass const & cell) const
{
	return(Is_Shot_Blocked(cell) && (Is_Water(cell) ? IsSubjectToWaterDetonate : IsSubjectToLandDetonate));
}


void ProjectileDefaults::Read_CombatDamage(CCINIClass const & ini, char const * section)
{
	IsShrapnelUseWeaponTargeting = ini.Get_Bool(section, "Shrapnel.UseWeaponTargeting", IsShrapnelUseWeaponTargeting);
	IsShrapnelIgnoreHitBuildings = ini.Get_Bool(section, "Shrapnel.IgnoreHitBuildings", IsShrapnelIgnoreHitBuildings);
	IsAirburstUseFiringEffects = ini.Get_Bool(section, "AirburstWeapon.UseFiringEffects", IsAirburstUseFiringEffects);
	IsAirburstHeadToTarget = ini.Get_Bool(section, "AirburstWeapon.HeadToTarget", IsAirburstHeadToTarget);
	IsReturnWeaponApplyFirepowerMult = ini.Get_Bool(section, "ReturnWeapon.ApplyFirepowerMult", IsReturnWeaponApplyFirepowerMult);
}


void ProjectileDefaults::Read_General(CCINIClass const & ini, char const * section)
{
	IsMissileKeepTargetCoord = ini.Get_Bool(section, "MissileKeepTargetCoord", IsMissileKeepTargetCoord);
}


void ProjectileDefaults::Serialize(SaveStreamClass & stream)
{
	stream.Serialize(IsShrapnelUseWeaponTargeting);
	stream.Serialize(IsShrapnelIgnoreHitBuildings);
	stream.Serialize(IsAirburstUseFiringEffects);
	stream.Serialize(IsAirburstHeadToTarget);
	stream.Serialize(IsReturnWeaponApplyFirepowerMult);
	stream.Serialize(IsMissileKeepTargetCoord);
}
