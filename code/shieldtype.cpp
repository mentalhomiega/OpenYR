/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "shieldtype.h"

#include "animtype.h"
#include "builtype.h"
#include "ccini.h"
#include "findmake.h"
#include "savestream.h"
#include "strutil.h"
#include "techtype.h"
#include "weapon.h"

#include <cstring>


namespace {

std::vector<ShieldTypeClass> ShieldTypes;

// Respawn.Rate and SelfHealing.Rate are game minutes of 900 frames.
int Get_Game_Minutes(CCINIClass const & ini, char const * section, char const * entry, int fallback)
{
	if (!ini.Is_Present(section, entry)) {
		return(fallback);
	}
	return((int)(ini.Get_Double(section, entry, 0.0) * 900.0));
}

}


ArmorType ShieldTypeClass::Armor_On(TechnoTypeClass const * type) const
{
	if (IsInheritArmorFromTechno && type != nullptr) {
		TechnoTypeClass * const listed = const_cast<TechnoTypeClass *>(type);
		bool const allowed = InheritArmorAllowed.Count() == 0 || InheritArmorAllowed.Is_In_List(listed);
		if (allowed && !InheritArmorDisallowed.Is_In_List(listed)) {
			return(type->Armor);
		}
	}
	return(Armor);
}


/// <summary>
/// Reads the keys of the type's section; a key the section leaves out keeps its value, so a map can change one key.
/// </summary>
void ShieldTypeClass::Read_INI(CCINIClass const & ini)
{
	char const * const section = Name.c_str();
	if (!ini.Is_Present(section)) {
		return;
	}

	Strength = ini.Get_Int(section, "Strength", Strength);
	InitialStrength = ini.Get_Int(section, "InitialStrength", InitialStrength);
	Armor = ini.Get_ArmorType(section, "Armor", Armor);
	IsInheritArmorFromTechno = ini.Get_Bool(section, "InheritArmorFromTechno", IsInheritArmorFromTechno);
	InheritArmorAllowed = ini.Get_TechnoType_List(section, "InheritArmor.Allowed", InheritArmorAllowed);
	InheritArmorDisallowed = ini.Get_TechnoType_List(section, "InheritArmor.Disallowed", InheritArmorDisallowed);
	if (ini.Is_Present(section, "ApplyArmorMult")) {
		ApplyArmorMult = ini.Get_Bool(section, "ApplyArmorMult", false) ? 1 : 0;
	}
	IsPowered = ini.Get_Bool(section, "Powered", IsPowered);
	IsAbsorbOverDamage = ini.Get_Bool(section, "AbsorbOverDamage", IsAbsorbOverDamage);

	SelfHealing = ini.Get_Double(section, "SelfHealing", SelfHealing);
	SelfHealingRate = Get_Game_Minutes(ini, section, "SelfHealing.Rate", SelfHealingRate);
	IsSelfHealingRestartInCombat = ini.Get_Bool(section, "SelfHealing.RestartInCombat", IsSelfHealingRestartInCombat);
	SelfHealingRestartInCombatDelay = ini.Get_Int(section, "SelfHealing.RestartInCombatDelay", SelfHealingRestartInCombatDelay);
	SelfHealingEnabledBy = TGet_TypeList<BuildingTypeClass>(ini, section, "SelfHealing.EnabledBy", SelfHealingEnabledBy);
	Respawn = ini.Get_Double(section, "Respawn", Respawn);
	RespawnRate = Get_Game_Minutes(ini, section, "Respawn.Rate", RespawnRate);
	IsRespawnRestartInCombat = ini.Get_Bool(section, "Respawn.RestartInCombat", IsRespawnRestartInCombat);
	RespawnRestartInCombatDelay = ini.Get_Int(section, "Respawn.RestartInCombatDelay", RespawnRestartInCombatDelay);
	RespawnAnim = TGet_TypeList<AnimTypeClass>(ini, section, "Respawn.Anim", RespawnAnim);
	RespawnWeapon = TGet_Class<WeaponTypeClass>(ini, section, "Respawn.Weapon", RespawnWeapon);

	BreakAnim = TGet_TypeList<AnimTypeClass>(ini, section, "BreakAnim", BreakAnim);
	HitAnim = TGet_TypeList<AnimTypeClass>(ini, section, "HitAnim", HitAnim);
	BreakWeapon = TGet_Class<WeaponTypeClass>(ini, section, "BreakWeapon", BreakWeapon);
	IsHitFlash = ini.Get_Bool(section, "HitFlash", IsHitFlash);
	HitFlashFixedSize = ini.Get_Int(section, "HitFlash.FixedSize", HitFlashFixedSize);
	IsHitFlashRed = ini.Get_Bool(section, "HitFlash.Red", IsHitFlashRed);
	IsHitFlashGreen = ini.Get_Bool(section, "HitFlash.Green", IsHitFlashGreen);
	IsHitFlashBlue = ini.Get_Bool(section, "HitFlash.Blue", IsHitFlashBlue);
	IsHitFlashBlack = ini.Get_Bool(section, "HitFlash.Black", IsHitFlashBlack);

	AbsorbPercent = ini.Get_Double(section, "AbsorbPercent", AbsorbPercent);
	PassPercent = ini.Get_Double(section, "PassPercent", PassPercent);
	ReceivedDamageMinimum = ini.Get_Int(section, "ReceivedDamage.Minimum", ReceivedDamageMinimum);
	ReceivedDamageMaximum = ini.Get_Int(section, "ReceivedDamage.Maximum", ReceivedDamageMaximum);
	IsImmuneToBerserk = ini.Get_Bool(section, "ImmuneToBerserk", IsImmuneToBerserk);
}


void ShieldTypeClass::Serialize(SaveStreamClass & stream)
{
	stream.Serialize(Name);
	stream.Serialize(Strength);
	stream.Serialize(InitialStrength);
	stream.Serialize(Armor);
	stream.Serialize(IsInheritArmorFromTechno);
	stream.Serialize(InheritArmorAllowed);
	stream.Serialize(InheritArmorDisallowed);
	stream.Serialize(ApplyArmorMult);
	stream.Serialize(IsPowered);
	stream.Serialize(IsAbsorbOverDamage);
	stream.Serialize(SelfHealing);
	stream.Serialize(SelfHealingRate);
	stream.Serialize(IsSelfHealingRestartInCombat);
	stream.Serialize(SelfHealingRestartInCombatDelay);
	stream.Serialize(SelfHealingEnabledBy);
	stream.Serialize(Respawn);
	stream.Serialize(RespawnRate);
	stream.Serialize(IsRespawnRestartInCombat);
	stream.Serialize(RespawnRestartInCombatDelay);
	stream.Serialize(RespawnAnim);
	stream.Serialize(RespawnWeapon);
	stream.Serialize(BreakAnim);
	stream.Serialize(HitAnim);
	stream.Serialize(BreakWeapon);
	stream.Serialize(IsHitFlash);
	stream.Serialize(HitFlashFixedSize);
	stream.Serialize(IsHitFlashRed);
	stream.Serialize(IsHitFlashGreen);
	stream.Serialize(IsHitFlashBlue);
	stream.Serialize(IsHitFlashBlack);
	stream.Serialize(AbsorbPercent);
	stream.Serialize(PassPercent);
	stream.Serialize(ReceivedDamageMinimum);
	stream.Serialize(ReceivedDamageMaximum);
	stream.Serialize(IsImmuneToBerserk);
}


int Shield_Type_Count(void)
{
	return((int)ShieldTypes.size());
}


ShieldTypeClass const * Shield_Type(int index)
{
	if (index < 0 || index >= (int)ShieldTypes.size()) {
		return(nullptr);
	}
	return(&ShieldTypes[index]);
}


int Find_Or_Add_Shield_Type(char const * name)
{
	if (name == nullptr || *name == '\0' || stricmp(name, "none") == 0 || stricmp(name, "<none>") == 0) {
		return(-1);
	}
	for (int index = 0; index < (int)ShieldTypes.size(); index++) {
		if (stricmp(ShieldTypes[index].Name.c_str(), name) == 0) {
			return(index);
		}
	}
	ShieldTypes.emplace_back(name);
	return((int)ShieldTypes.size() - 1);
}


int Get_Shield_Type(CCINIClass const & ini, char const * section, char const * entry, int fallback)
{
	std::string const value = ini.Get_String(section, entry);
	if (value.empty()) {
		return(fallback);
	}
	return(Find_Or_Add_Shield_Type(value.c_str()));
}


std::vector<int> Get_Shield_Type_List(CCINIClass const & ini, char const * section, char const * entry, std::vector<int> const & fallback)
{
	std::string const value = ini.Get_String(section, entry);
	if (value.empty()) {
		return(fallback);
	}
	std::vector<int> list;
	for (std::string const & name : Split_List(value, ',', TRIM_SPACE_TAB, true)) {
		int const index = Find_Or_Add_Shield_Type(name.c_str());
		if (index >= 0) {
			list.push_back(index);
		}
	}
	return(list);
}


void Declare_Shield_Types(CCINIClass const & ini)
{
	static char const * const SECTION = "ShieldTypes";
	int const count = ini.Entry_Count(SECTION);
	for (int index = 0; index < count; index++) {
		char const * const entry = ini.Get_Entry(SECTION, index);
		if (entry == nullptr) {
			continue;
		}
		Find_Or_Add_Shield_Type(ini.Get_String(SECTION, entry).c_str());
	}
}


void Read_Shield_Types(CCINIClass const & ini)
{
	for (ShieldTypeClass & type : ShieldTypes) {
		type.Read_INI(ini);
	}
}


void Clear_Shield_Types(void)
{
	ShieldTypes.clear();
}


void Serialize_Shield_Types(SaveStreamClass & stream)
{
	stream.Serialize(ShieldTypes);
}
