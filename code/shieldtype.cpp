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
#include "namedtypes.h"
#include "savestream.h"
#include "techtype.h"
#include "weapon.h"



namespace {

NamedTypeList<ShieldTypeClass> ShieldTypes;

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
	IsImmuneToCrit = ini.Get_Bool(section, "ImmuneToCrit", IsImmuneToCrit);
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
	stream.Serialize(IsImmuneToCrit);
}


int Shield_Type_Count(void)
{
	return(ShieldTypes.Count());
}


ShieldTypeClass const * Shield_Type(int index)
{
	return(ShieldTypes.Get(index));
}


int Find_Or_Add_Shield_Type(char const * name)
{
	return(ShieldTypes.Find_Or_Add(name));
}


int Get_Shield_Type(CCINIClass const & ini, char const * section, char const * entry, int fallback)
{
	return(ShieldTypes.Get_One(ini, section, entry, fallback));
}


std::vector<int> Get_Shield_Type_List(CCINIClass const & ini, char const * section, char const * entry, std::vector<int> const & fallback)
{
	return(ShieldTypes.Get_List(ini, section, entry, fallback));
}


void Declare_Shield_Types(CCINIClass const & ini)
{
	ShieldTypes.Declare(ini, "ShieldTypes");
}


void Read_Shield_Types(CCINIClass const & ini)
{
	ShieldTypes.Read_All(ini);
}


void Clear_Shield_Types(void)
{
	ShieldTypes.Clear();
}


void Serialize_Shield_Types(SaveStreamClass & stream)
{
	ShieldTypes.Serialize(stream);
}
