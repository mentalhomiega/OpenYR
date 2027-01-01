/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "effecttype.h"

#include "animtype.h"
#include "ccini.h"
#include "dbgprint.h"
#include "conquer.h"
#include "findmake.h"
#include "infatype.h"
#include "lasertrail.h"
#include "mission.h"
#include "namedtypes.h"
#include "phobostarget.h"
#include "savestream.h"
#include "strutil.h"
#include "techtype.h"
#include "warhead.h"
#include "weapon.h"

#include <algorithm>
#include <cstdio>


namespace {

NamedTypeList<EffectTypeClass> EffectTypes;

// The effect group names, numbered in the order the rules first name them.
std::vector<std::string> EffectGroups;


int Find_Or_Add_Group(std::string const & name)
{
	for (size_t index = 0; index < EffectGroups.size(); index++) {
		if (stricmp(EffectGroups[index].c_str(), name.c_str()) == 0) {
			return((int)index);
		}
	}
	EffectGroups.push_back(name);
	return((int)EffectGroups.size() - 1);
}


unsigned Get_Discard_Conditions(CCINIClass const & ini, char const * section, char const * entry, unsigned fallback)
{
	return(Get_Phobos_Flags(ini, section, entry, fallback, PhobosRules::DISCARD_NAMES));
}


// Reads a list of names as the numbers lookup gives them, logging and leaving out a name it does not know.
template<class LOOKUP>
std::vector<int> Get_Named_List(CCINIClass const & ini, char const * section, char const * entry, std::vector<int> const & fallback, LOOKUP lookup)
{
	std::string const value = ini.Get_String(section, entry);
	if (value.empty()) {
		return(fallback);
	}
	std::vector<int> numbers;
	for (std::string const & name : Split_List(value, ',', TRIM_SPACE_TAB, true)) {
		int const number = lookup(name.c_str());
		if (number >= 0) {
			numbers.push_back(number);
		} else if (stricmp(name.c_str(), "none") != 0) {
			DebugString("[%s] %s names %s, which is not known; it is left out.\n", section, entry, name.c_str());
		}
	}
	return(numbers);
}


std::vector<int> Get_Mission_List(CCINIClass const & ini, char const * section, char const * entry, std::vector<int> const & fallback)
{
	return(Get_Named_List(ini, section, entry, fallback, [](char const * name) {return((int)MissionClass::Mission_From_Name(name));}));
}


std::vector<int> Get_Sequence_List(CCINIClass const & ini, char const * section, char const * entry, std::vector<int> const & fallback)
{
	return(Get_Named_List(ini, section, entry, fallback, [](char const * name) {return((int)InfantryTypeClass::Sequence_From_Name(name));}));
}


unsigned Get_Land_Types(CCINIClass const & ini, char const * section, char const * entry, unsigned fallback)
{
	std::vector<int> const lands = Get_Named_List(ini, section, entry, {-1}, [](char const * name) {return((int)Land_From_Name(name));});
	if (lands.size() == 1 && lands[0] == -1) {
		return(fallback);
	}
	unsigned flags = 0;
	for (int land : lands) {
		flags |= 1u << land;
	}
	return(flags);
}


unsigned Get_Expire_Triggers(CCINIClass const & ini, char const * section, char const * entry, unsigned fallback)
{
	return(Get_Phobos_Flags(ini, section, entry, fallback, PhobosRules::EXPIRE_TRIGGER_NAMES));
}


unsigned Get_Effect_Anim_Action(CCINIClass const & ini, char const * section, char const * entry, unsigned fallback)
{
	return(Get_Phobos_Choice(ini, section, entry, fallback, PhobosRules::EFFECT_ANIM_ACTION_NAMES));
}

}


/// <summary>
/// Reads the keys of the type's section; a key the section leaves out keeps its value, so a map can change one key.
/// </summary>
void EffectTypeClass::Read_INI(CCINIClass const & ini)
{
	char const * const section = Name.c_str();
	if (!ini.Is_Present(section)) {
		return;
	}

	Duration = ini.Get_Int(section, "Duration", Duration);
	IsDurationApplyFirepowerMult = ini.Get_Bool(section, "Duration.ApplyFirepowerMult", IsDurationApplyFirepowerMult);
	IsDurationApplyArmorMultOnTarget = ini.Get_Bool(section, "Duration.ApplyArmorMultOnTarget", IsDurationApplyArmorMultOnTarget);
	IsCumulative = ini.Get_Bool(section, "Cumulative", IsCumulative);
	CumulativeMaxCount = ini.Get_Int(section, "Cumulative.MaxCount", CumulativeMaxCount);
	IsPowered = ini.Get_Bool(section, "Powered", IsPowered);

	DiscardOn = Get_Discard_Conditions(ini, section, "DiscardOn", DiscardOn);
	DiscardOnAmmoMinimum = ini.Get_Int(section, "DiscardOn.Ammo.MinimumAmount", DiscardOnAmmoMinimum);
	DiscardOnAmmoMaximum = ini.Get_Int(section, "DiscardOn.Ammo.MaximumAmount", DiscardOnAmmoMaximum);
	DiscardOnHealthBelow = ini.Get_Double(section, "DiscardOn.Health.BelowPercent", DiscardOnHealthBelow);
	DiscardOnHealthAbove = ini.Get_Double(section, "DiscardOn.Health.AbovePercent", DiscardOnHealthAbove);
	DiscardOnFiringCount = ini.Get_Int(section, "DiscardOn.Firing.Count", DiscardOnFiringCount);
	DiscardOnReceivedDamageCount = ini.Get_Int(section, "DiscardOn.ReceivedDamage.Count", DiscardOnReceivedDamageCount);
	DiscardOnReceivedDamageHouses = Get_Affected_Houses(ini, section, "DiscardOn.ReceivedDamage.AffectsHouse", DiscardOnReceivedDamageHouses);
	IsDiscardOnOwnerChangeHumanToComputer = ini.Get_Bool(section, "DiscardOn.OwnerChange.HumanToComputer", IsDiscardOnOwnerChangeHumanToComputer);
	IsDiscardOnOwnerChangeComputerToHuman = ini.Get_Bool(section, "DiscardOn.OwnerChange.ComputerToHuman", IsDiscardOnOwnerChangeComputerToHuman);
	IsDiscardOnOwnerChangeRevertIgnored = ini.Get_Bool(section, "DiscardOn.OwnerChange.IgnoreRevertOnExit", IsDiscardOnOwnerChangeRevertIgnored);
	DiscardOnMissions = Get_Mission_List(ini, section, "DiscardOn.Missions", DiscardOnMissions);
	std::vector<int> const ai_missions = Get_Mission_List(ini, section, "DiscardOn.AIMissions", {});
	if (!ai_missions.empty()) {
		DiscardOnAIMissions = ai_missions;
		IsDiscardOnAIMissionsSet = true;
	}
	DiscardOnLandTypes = Get_Land_Types(ini, section, "DiscardOn.LandTypes", DiscardOnLandTypes);
	DiscardOnSequences = Get_Sequence_List(ini, section, "DiscardOn.Sequences", DiscardOnSequences);
	if (ini.Is_Present(section, "DiscardOn.Sequences.Immediate")) {
		DiscardOnSequencesImmediate = ini.Get_Bool(section, "DiscardOn.Sequences.Immediate", false) ? 1 : 0;
	}
	if (ini.Is_Present(section, "DiscardOn.RangeOverride")) {
		DiscardOnRangeOverride = (int)ini.Get_Lepton(section, "DiscardOn.RangeOverride", 0);
	}
	if (ini.Is_Present(section, "DiscardOn.MoveBasedOnDestination")) {
		DiscardOnMoveBasedOnDestination = ini.Get_Bool(section, "DiscardOn.MoveBasedOnDestination", false) ? 1 : 0;
	}
	if (ini.Is_Present(section, "DiscardOn.ConsiderHarvestingAsStationary")) {
		DiscardOnConsiderHarvestingAsStationary = ini.Get_Bool(section, "DiscardOn.ConsiderHarvestingAsStationary", false) ? 1 : 0;
	}

	IsPenetratesIronCurtain = ini.Get_Bool(section, "PenetratesIronCurtain", IsPenetratesIronCurtain);
	if (ini.Is_Present(section, "PenetratesForceShield")) {
		PenetratesForceShield = ini.Get_Bool(section, "PenetratesForceShield", false) ? 1 : 0;
	}
	AffectTypes = ini.Get_TechnoType_List(section, "AffectTypes", AffectTypes);
	IgnoreTypes = ini.Get_TechnoType_List(section, "IgnoreTypes", IgnoreTypes);
	AffectsTarget = Get_Affected_Targets(ini, section, "AffectsTarget", AffectsTarget);

	Animation = TGet_Class<AnimTypeClass>(ini, section, "Animation", Animation);
	IsAnimationResetOnReapply = ini.Get_Bool(section, "Animation.ResetOnReapply", IsAnimationResetOnReapply);
	AnimationOfflineAction = Get_Effect_Anim_Action(ini, section, "Animation.OfflineAction", AnimationOfflineAction);
	AnimationTemporalAction = Get_Effect_Anim_Action(ini, section, "Animation.TemporalAction", AnimationTemporalAction);
	IsAnimationUseInvokerAsOwner = ini.Get_Bool(section, "Animation.UseInvokerAsOwner", IsAnimationUseInvokerAsOwner);
	AnimationHideIfAttachedWith = Get_Effect_Type_List(ini, section, "Animation.HideIfAttachedWith", AnimationHideIfAttachedWith);
	Read_Draw_Offsets(ini, section);
	CumulativeAnimations = TGet_TypeList<AnimTypeClass>(ini, section, "CumulativeAnimations", CumulativeAnimations);
	IsCumulativeAnimationsRestartOnChange = ini.Get_Bool(section, "CumulativeAnimations.RestartOnChange", IsCumulativeAnimationsRestartOnChange);
	CumulativeAnimationsCountIncrement = ini.Get_Int(section, "CumulativeAnimations.CountIncrement", CumulativeAnimationsCountIncrement);
	if (CumulativeAnimationsCountIncrement < 1) {
		DebugString("[%s] CumulativeAnimations.CountIncrement is below 1; it counts as 1.\n", section);
		CumulativeAnimationsCountIncrement = 1;
	}
	if (ini.Is_Present(section, "AllowTransfer")) {
		AllowTransfer = ini.Get_Bool(section, "AllowTransfer", false) ? 1 : 0;
	}
	if (ini.Is_Present(section, "AllowTransfer.Convert")) {
		AllowTransferConvert = ini.Get_Bool(section, "AllowTransfer.Convert", false) ? 1 : 0;
	}
	std::vector<int> const tint_color = Get_Int_Vector(ini, section, "Tint.Color", {});
	Tint.Set_Color(tint_color.data(), tint_color.size());
	Tint.Intensity = ini.Get_Double(section, "Tint.Intensity", Tint.Intensity);
	Tint.Houses = Get_Affected_Houses(ini, section, "Tint.VisibleToHouses", Tint.Houses);
	IsTintCumulative = ini.Get_Bool(section, "Tint.Cumulative", IsTintCumulative);

	ExpireWeapon = TGet_Class<WeaponTypeClass>(ini, section, "ExpireWeapon", ExpireWeapon);
	ExpireWeaponTriggerOn = Get_Expire_Triggers(ini, section, "ExpireWeapon.TriggerOn", ExpireWeaponTriggerOn);
	IsExpireWeaponCumulativeOnlyOnce = ini.Get_Bool(section, "ExpireWeapon.CumulativeOnlyOnce", IsExpireWeaponCumulativeOnlyOnce);
	IsExpireWeaponUseInvokerAsOwner = ini.Get_Bool(section, "ExpireWeapon.UseInvokerAsOwner", IsExpireWeaponUseInvokerAsOwner);

	RevengeWeapon = TGet_Class<WeaponTypeClass>(ini, section, "RevengeWeapon", RevengeWeapon);
	RevengeWeaponHouses = Get_Affected_Houses(ini, section, "RevengeWeapon.AffectsHouses", RevengeWeaponHouses);
	RevengeWeaponHouses = Get_Affected_Houses(ini, section, "RevengeWeapon.AffectsHouse", RevengeWeaponHouses);
	IsRevengeWeaponUseInvokerAsOwner = ini.Get_Bool(section, "RevengeWeapon.UseInvokerAsOwner", IsRevengeWeaponUseInvokerAsOwner);

	IsReflectDamage = ini.Get_Bool(section, "ReflectDamage", IsReflectDamage);
	ReflectDamageWarhead = TGet_Class<WarheadTypeClass>(ini, section, "ReflectDamage.Warhead", ReflectDamageWarhead);
	IsReflectDamageWarheadDetonate = ini.Get_Bool(section, "ReflectDamage.Warhead.Detonate", IsReflectDamageWarheadDetonate);
	ReflectDamageMultiplier = ini.Get_Double(section, "ReflectDamage.Multiplier", ReflectDamageMultiplier);
	ReflectDamageHouses = Get_Affected_Houses(ini, section, "ReflectDamage.AffectsHouses", ReflectDamageHouses);
	ReflectDamageHouses = Get_Affected_Houses(ini, section, "ReflectDamage.AffectsHouse", ReflectDamageHouses);
	ReflectDamageChance = ini.Get_Double(section, "ReflectDamage.Chance", ReflectDamageChance);
	ReflectDamageDelay = ini.Get_Int(section, "ReflectDamage.Delay", ReflectDamageDelay);
	if (ini.Is_Present(section, "ReflectDamage.Override")) {
		ReflectDamageOverride = ini.Get_Int(section, "ReflectDamage.Override", 0);
	}
	IsReflectDamageUseInvokerAsOwner = ini.Get_Bool(section, "ReflectDamage.UseInvokerAsOwner", IsReflectDamageUseInvokerAsOwner);

	FirepowerMultiplier = ini.Get_Double(section, "FirepowerMultiplier", FirepowerMultiplier);
	ArmorMultiplier = ini.Get_Double(section, "ArmorMultiplier", ArmorMultiplier);
	ArmorMultiplierAllowWarheads = TGet_TypeList<WarheadTypeClass>(ini, section, "ArmorMultiplier.AllowWarheads", ArmorMultiplierAllowWarheads);
	ArmorMultiplierDisallowWarheads = TGet_TypeList<WarheadTypeClass>(ini, section, "ArmorMultiplier.DisallowWarheads", ArmorMultiplierDisallowWarheads);
	ArmorMultiplierChance = ini.Get_Double(section, "ArmorMultiplier.Chance", ArmorMultiplierChance);
	ArmorMultiplierDelay = ini.Get_Int(section, "ArmorMultiplier.Delay", ArmorMultiplierDelay);
	ArmorMultiplierHouses = Get_Affected_Houses(ini, section, "ArmorMultiplier.AffectsHouse", ArmorMultiplierHouses);
	ArmorMultiplierHitAnim = TGet_TypeList<AnimTypeClass>(ini, section, "ArmorMultiplier.HitAnim", ArmorMultiplierHitAnim);
	SpeedMultiplier = ini.Get_Double(section, "SpeedMultiplier", SpeedMultiplier);
	ROFMultiplier = ini.Get_Double(section, "ROFMultiplier", ROFMultiplier);
	IsROFMultiplierApplyOnCurrentTimer = ini.Get_Bool(section, "ROFMultiplier.ApplyOnCurrentTimer", IsROFMultiplierApplyOnCurrentTimer);
	IsCloakable = ini.Get_Bool(section, "Cloakable", IsCloakable);
	IsForceDecloak = ini.Get_Bool(section, "ForceDecloak", IsForceDecloak);

	WeaponRangeMultiplier = ini.Get_Double(section, "WeaponRange.Multiplier", WeaponRangeMultiplier);
	WeaponRangeExtra = ini.Get_Double(section, "WeaponRange.ExtraRange", WeaponRangeExtra);
	WeaponRangeAllowWeapons = TGet_TypeList<WeaponTypeClass>(ini, section, "WeaponRange.AllowWeapons", WeaponRangeAllowWeapons);
	WeaponRangeDisallowWeapons = TGet_TypeList<WeaponTypeClass>(ini, section, "WeaponRange.DisallowWeapons", WeaponRangeDisallowWeapons);

	CritMultiplier = ini.Get_Double(section, "Crit.Multiplier", CritMultiplier);
	CritExtraChance = ini.Get_Double(section, "Crit.ExtraChance", CritExtraChance);
	CritAllowWarheads = TGet_TypeList<WarheadTypeClass>(ini, section, "Crit.AllowWarheads", CritAllowWarheads);
	CritDisallowWarheads = TGet_TypeList<WarheadTypeClass>(ini, section, "Crit.DisallowWarheads", CritDisallowWarheads);

	IsDisableWeapons = ini.Get_Bool(section, "DisableWeapons", IsDisableWeapons);
	IsUnkillable = ini.Get_Bool(section, "Unkillable", IsUnkillable);
	LaserTrailType = Get_Laser_Trail_Type(ini, section, "LaserTrail.Type", LaserTrailType);
	Groups = Get_Effect_Group_List(ini, section, "Groups", Groups);

	IsRestrictedArmorMultiplier = ArmorMultiplierHitAnim.Count() > 0 || (ArmorMultiplier != 1.0
		&& (ArmorMultiplierAllowWarheads.Count() > 0 || ArmorMultiplierDisallowWarheads.Count() > 0 || ArmorMultiplierChance < 1.0
			|| ArmorMultiplierDelay > 0 || ArmorMultiplierHouses != PhobosRules::HOUSE_ALL));
}


void EffectTypeClass::Serialize(SaveStreamClass & stream)
{
	stream.Serialize(Name);
	stream.Serialize(Duration);
	stream.Serialize(IsDurationApplyFirepowerMult);
	stream.Serialize(IsDurationApplyArmorMultOnTarget);
	stream.Serialize(IsCumulative);
	stream.Serialize(CumulativeMaxCount);
	stream.Serialize(IsPowered);
	stream.Serialize(DiscardOn);
	stream.Serialize(DiscardOnAmmoMinimum);
	stream.Serialize(DiscardOnAmmoMaximum);
	stream.Serialize(DiscardOnHealthBelow);
	stream.Serialize(DiscardOnHealthAbove);
	stream.Serialize(DiscardOnFiringCount);
	stream.Serialize(DiscardOnReceivedDamageCount);
	stream.Serialize(DiscardOnReceivedDamageHouses);
	stream.Serialize(IsDiscardOnOwnerChangeHumanToComputer);
	stream.Serialize(IsDiscardOnOwnerChangeComputerToHuman);
	stream.Serialize(IsDiscardOnOwnerChangeRevertIgnored);
	stream.Serialize(DiscardOnMissions);
	stream.Serialize(DiscardOnAIMissions);
	stream.Serialize(IsDiscardOnAIMissionsSet);
	stream.Serialize(DiscardOnLandTypes);
	stream.Serialize(DiscardOnSequences);
	stream.Serialize(DiscardOnRangeOverride);
	stream.Serialize(DiscardOnSequencesImmediate);
	stream.Serialize(DiscardOnMoveBasedOnDestination);
	stream.Serialize(DiscardOnConsiderHarvestingAsStationary);
	stream.Serialize(IsPenetratesIronCurtain);
	stream.Serialize(PenetratesForceShield);
	stream.Serialize(AffectTypes);
	stream.Serialize(IgnoreTypes);
	stream.Serialize(AffectsTarget);
	stream.Serialize(Animation);
	stream.Serialize(IsAnimationResetOnReapply);
	stream.Serialize(AnimationOfflineAction);
	stream.Serialize(AnimationTemporalAction);
	stream.Serialize(IsAnimationUseInvokerAsOwner);
	stream.Serialize(AnimationHideIfAttachedWith);
	stream.Serialize(AnimationDrawOffsets);
	stream.Serialize(CumulativeAnimations);
	stream.Serialize(IsCumulativeAnimationsRestartOnChange);
	stream.Serialize(CumulativeAnimationsCountIncrement);
	stream.Serialize(AllowTransfer);
	stream.Serialize(AllowTransferConvert);
	stream.Serialize(Tint);
	stream.Serialize(IsTintCumulative);
	stream.Serialize(ExpireWeapon);
	stream.Serialize(ExpireWeaponTriggerOn);
	stream.Serialize(IsExpireWeaponCumulativeOnlyOnce);
	stream.Serialize(IsExpireWeaponUseInvokerAsOwner);
	stream.Serialize(RevengeWeapon);
	stream.Serialize(RevengeWeaponHouses);
	stream.Serialize(IsRevengeWeaponUseInvokerAsOwner);
	stream.Serialize(IsReflectDamage);
	stream.Serialize(ReflectDamageWarhead);
	stream.Serialize(IsReflectDamageWarheadDetonate);
	stream.Serialize(ReflectDamageMultiplier);
	stream.Serialize(ReflectDamageHouses);
	stream.Serialize(ReflectDamageChance);
	stream.Serialize(ReflectDamageDelay);
	stream.Serialize(ReflectDamageOverride);
	stream.Serialize(IsReflectDamageUseInvokerAsOwner);
	stream.Serialize(FirepowerMultiplier);
	stream.Serialize(ArmorMultiplier);
	stream.Serialize(ArmorMultiplierAllowWarheads);
	stream.Serialize(ArmorMultiplierDisallowWarheads);
	stream.Serialize(ArmorMultiplierChance);
	stream.Serialize(ArmorMultiplierDelay);
	stream.Serialize(ArmorMultiplierHouses);
	stream.Serialize(ArmorMultiplierHitAnim);
	stream.Serialize(SpeedMultiplier);
	stream.Serialize(ROFMultiplier);
	stream.Serialize(IsROFMultiplierApplyOnCurrentTimer);
	stream.Serialize(IsCloakable);
	stream.Serialize(IsForceDecloak);
	stream.Serialize(WeaponRangeMultiplier);
	stream.Serialize(WeaponRangeExtra);
	stream.Serialize(WeaponRangeAllowWeapons);
	stream.Serialize(WeaponRangeDisallowWeapons);
	stream.Serialize(CritMultiplier);
	stream.Serialize(CritExtraChance);
	stream.Serialize(CritAllowWarheads);
	stream.Serialize(CritDisallowWarheads);
	stream.Serialize(IsDisableWeapons);
	stream.Serialize(IsUnkillable);
	stream.Serialize(LaserTrailType);
	stream.Serialize(Groups);
	stream.Serialize(IsRestrictedArmorMultiplier);
}


// Reads Animation.DrawOffset0, 1, ... and each one's RequiredTypes, stopping at the first missing offset or one of 0,0.
void EffectTypeClass::Read_Draw_Offsets(CCINIClass const & ini, char const * section)
{
	for (int index = 0; ; index++) {
		char key[64];
		std::snprintf(key, sizeof(key), "Animation.DrawOffset%d", index);
		std::vector<int> const offset = Get_Int_Vector(ini, section, key, {});
		if (offset.size() < 2 || (offset[0] == 0 && offset[1] == 0)) {
			break;
		}
		if (index == 0) {
			AnimationDrawOffsets.clear();
		}
		EffectAnimOffset rule;
		rule.X = offset[0];
		rule.Y = offset[1];
		std::snprintf(key, sizeof(key), "Animation.DrawOffset%d.RequiredTypes", index);
		rule.RequiredTypes = Get_Effect_Type_List(ini, section, key, {});
		AnimationDrawOffsets.push_back(rule);
	}
}


bool EffectTypeClass::Allows_Transfer(bool self_owned, bool conversion) const
{
	int const set = conversion && AllowTransferConvert != -1 ? AllowTransferConvert : AllowTransfer;
	return(set != -1 ? set == 1 : !self_owned);
}


bool EffectTypeClass::Is_In_Group(std::vector<int> const & groups) const
{
	return(std::any_of(Groups.begin(), Groups.end(), [&groups](int group) {
		return(std::find(groups.begin(), groups.end(), group) != groups.end());
	}));
}


EffectTypeClass const * Effect_Type(int index)
{
	return(EffectTypes.Get(index));
}


std::vector<int> Effect_Types_In_Groups(std::vector<int> const & groups)
{
	std::vector<int> types;
	for (int index = 0; index < EffectTypes.Count(); index++) {
		if (EffectTypes.Get(index)->Is_In_Group(groups)) {
			types.push_back(index);
		}
	}
	return(types);
}


std::vector<int> Get_Effect_Type_List(CCINIClass const & ini, char const * section, char const * entry, std::vector<int> const & fallback)
{
	return(EffectTypes.Get_List(ini, section, entry, fallback));
}


std::vector<int> Get_Effect_Group_List(CCINIClass const & ini, char const * section, char const * entry, std::vector<int> const & fallback)
{
	std::string const value = ini.Get_String(section, entry);
	if (value.empty()) {
		return(fallback);
	}
	std::vector<int> groups;
	for (std::string const & name : Split_List(value, ',', TRIM_SPACE_TAB, true)) {
		groups.push_back(Find_Or_Add_Group(name));
	}
	return(groups);
}


void Declare_Effect_Types(CCINIClass const & ini)
{
	EffectTypes.Declare(ini, "AttachEffectTypes");
}


void Read_Effect_Types(CCINIClass const & ini)
{
	EffectTypes.Read_All(ini);
}


void Clear_Effect_Types(void)
{
	EffectTypes.Clear();
	EffectGroups.clear();
}


void Serialize_Effect_Types(SaveStreamClass & stream)
{
	EffectTypes.Serialize(stream);
	stream.Serialize(EffectGroups);
}
