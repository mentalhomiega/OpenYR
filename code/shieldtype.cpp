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
#include "phobostarget.h"
#include "rules.h"
#include "savestream.h"
#include "techtype.h"
#include "weapon.h"



namespace {

NamedTypeList<ShieldTypeClass> ShieldTypes;

ShieldDefaults Defaults;

// Respawn.Rate and SelfHealing.Rate are game minutes of 900 frames.
int Get_Game_Minutes(CCINIClass const & ini, char const * section, char const * entry, int fallback)
{
	if (!ini.Is_Present(section, entry)) {
		return(fallback);
	}
	return((int)(ini.Get_Double(section, entry, 0.0) * 900.0));
}


// Reads one pips.shp frame for every condition, or a list of the frames for green, yellow and red.
PhobosRules::PipFrames Get_Pip_Frames(CCINIClass const & ini, char const * section, char const * entry, PhobosRules::PipFrames const & fallback)
{
	std::vector<int> const values = Get_Int_Vector(ini, section, entry, {});
	if (values.empty()) {
		return(fallback);
	}
	PhobosRules::PipFrames frames;
	frames.Green = values[0];
	if (values.size() > 1) {
		frames.Yellow = values[1];
	}
	if (values.size() > 2) {
		frames.Red = values[2];
	}
	return(frames);
}

}


void ShieldDefaults::Read_INI(CCINIClass const & ini)
{
	static char const * const AUDIOVISUAL = "AudioVisual";
	ConditionYellow = ini.Get_Double(AUDIOVISUAL, "Shield.ConditionYellow", ConditionYellow);
	ConditionRed = ini.Get_Double(AUDIOVISUAL, "Shield.ConditionRed", ConditionRed);
	Pips = Get_Pip_Frames(ini, AUDIOVISUAL, "Pips.Shield", Pips);
	PipsBuilding = Get_Pip_Frames(ini, AUDIOVISUAL, "Pips.Shield.Building", PipsBuilding);
	std::string const background = ini.Get_String(AUDIOVISUAL, "Pips.Shield.Background");
	if (!background.empty()) {
		PipsBackground = background;
	}
	PipsBuildingEmpty = ini.Get_Int(AUDIOVISUAL, "Pips.Shield.Building.Empty", PipsBuildingEmpty);
}


void ShieldDefaults::Serialize(SaveStreamClass & stream)
{
	stream.Serialize(ConditionYellow);
	stream.Serialize(ConditionRed);
	stream.Serialize(Pips);
	stream.Serialize(PipsBuilding);
	stream.Serialize(PipsBackground);
	stream.Serialize(PipsBuildingEmpty);
}


// Reads the keys that begin with prefix, such as Shield.Respawn., from a warhead section.
void ShieldModifierRules::Read_INI(CCINIClass const & ini, char const * section, char const * prefix, bool respawn)
{
	auto const key = [prefix](char const * name) {return(std::string(prefix) + name);};
	Duration = ini.Get_Int(section, key("Duration").c_str(), Duration);
	Amount = ini.Get_Double(section, key("Amount").c_str(), Amount);
	Rate = Get_Game_Minutes(ini, section, key("Rate").c_str(), Rate);
	if (ini.Is_Present(section, key("RestartInCombat").c_str())) {
		IsRestartInCombat = ini.Get_Bool(section, key("RestartInCombat").c_str(), true);
	}
	RestartInCombatDelay = ini.Get_Int(section, key("RestartInCombatDelay").c_str(), RestartInCombatDelay);
	IsRestartTimer = ini.Get_Bool(section, key("RestartTimer").c_str(), IsRestartTimer);
	if (respawn) {
		Anim = TGet_TypeList<AnimTypeClass>(ini, section, key("Anim").c_str(), Anim);
		Weapon = TGet_Class<WeaponTypeClass>(ini, section, key("Weapon").c_str(), Weapon);
	}
	Types = Get_Shield_Type_List(ini, section, key("Types").c_str(), Types);
}


void ShieldAttachRules::Read_INI(CCINIClass const & ini, char const * section)
{
	AttachTypes = Get_Shield_Type_List(ini, section, "Shield.AttachTypes", AttachTypes);
	RemoveTypes = Get_Shield_Type_List(ini, section, "Shield.RemoveTypes", RemoveTypes);
	IsRemoveAll = ini.Get_Bool(section, "Shield.RemoveAll", IsRemoveAll);
	IsReplaceOnly = ini.Get_Bool(section, "Shield.ReplaceOnly", IsReplaceOnly);
	IsReplaceNonRespawning = ini.Get_Bool(section, "Shield.ReplaceNonRespawning", IsReplaceNonRespawning);
	MinimumReplaceDelay = ini.Get_Int(section, "Shield.MinimumReplaceDelay", MinimumReplaceDelay);
	IsInheritStateOnReplace = ini.Get_Bool(section, "Shield.InheritStateOnReplace", IsInheritStateOnReplace);
}


double ShieldTypeClass::Condition_Yellow(void) const
{
	if (ConditionYellow >= 0.0) {
		return(ConditionYellow);
	}
	return(Defaults.ConditionYellow >= 0.0 ? Defaults.ConditionYellow : Rule->ConditionYellow);
}


double ShieldTypeClass::Condition_Red(void) const
{
	if (ConditionRed >= 0.0) {
		return(ConditionRed);
	}
	return(Defaults.ConditionRed >= 0.0 ? Defaults.ConditionRed : Rule->ConditionRed);
}


bool ShieldTypeClass::Allows_Transfer(bool attached, bool conversion) const
{
	int const set = conversion && AllowTransferConvert != -1 ? AllowTransferConvert : AllowTransfer;
	return(set != -1 ? set == 1 : attached);
}


AnimTypeClass * ShieldTypeClass::Idle_Anim_For(int condition, bool damaged) const
{
	if (damaged) {
		AnimTypeClass * const anim = PhobosRules::Condition_Entry(IdleAnimDamaged, IdleAnimDamagedYellow, IdleAnimDamagedRed, condition, (AnimTypeClass *)nullptr);
		if (anim != nullptr) {
			return(anim);
		}
	}
	return(PhobosRules::Condition_Entry(IdleAnim, IdleAnimYellow, IdleAnimRed, condition, (AnimTypeClass *)nullptr));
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

	ConditionYellow = ini.Get_Double(section, "ConditionYellow", ConditionYellow);
	ConditionRed = ini.Get_Double(section, "ConditionRed", ConditionRed);
	if (ini.Is_Present(section, "AllowTransfer")) {
		AllowTransfer = ini.Get_Bool(section, "AllowTransfer", false) ? 1 : 0;
	}
	if (ini.Is_Present(section, "AllowTransfer.Convert")) {
		AllowTransferConvert = ini.Get_Bool(section, "AllowTransfer.Convert", false) ? 1 : 0;
	}

	BracketDelta = ini.Get_Int(section, "BracketDelta", BracketDelta);
	Pips = Get_Pip_Frames(ini, section, "Pips", Pips);
	PipsBuilding = Get_Pip_Frames(ini, section, "Pips.Building", PipsBuilding);
	std::string const background = ini.Get_String(section, "Pips.Background");
	if (!background.empty()) {
		PipsBackground = background;
	}
	PipsBuildingEmpty = ini.Get_Int(section, "Pips.Building.Empty", PipsBuildingEmpty);
	IsPipsHideIfNoStrength = ini.Get_Bool(section, "Pips.HideIfNoStrength", IsPipsHideIfNoStrength);

	IdleAnim = TGet_Class<AnimTypeClass>(ini, section, "IdleAnim", IdleAnim);
	IdleAnimYellow = TGet_Class<AnimTypeClass>(ini, section, "IdleAnim.ConditionYellow", IdleAnimYellow);
	IdleAnimRed = TGet_Class<AnimTypeClass>(ini, section, "IdleAnim.ConditionRed", IdleAnimRed);
	IdleAnimDamaged = TGet_Class<AnimTypeClass>(ini, section, "IdleAnimDamaged", IdleAnimDamaged);
	IdleAnimDamagedYellow = TGet_Class<AnimTypeClass>(ini, section, "IdleAnimDamaged.ConditionYellow", IdleAnimDamagedYellow);
	IdleAnimDamagedRed = TGet_Class<AnimTypeClass>(ini, section, "IdleAnimDamaged.ConditionRed", IdleAnimDamagedRed);
	IdleAnimOfflineAction = Get_Phobos_Choice(ini, section, "IdleAnim.OfflineAction", IdleAnimOfflineAction, PhobosRules::EFFECT_ANIM_ACTION_NAMES);
	IdleAnimTemporalAction = Get_Phobos_Choice(ini, section, "IdleAnim.TemporalAction", IdleAnimTemporalAction, PhobosRules::EFFECT_ANIM_ACTION_NAMES);

	Read_Tint_Rules(ini, section, Tint);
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
	stream.Serialize(ConditionYellow);
	stream.Serialize(ConditionRed);
	stream.Serialize(AllowTransfer);
	stream.Serialize(AllowTransferConvert);
	stream.Serialize(BracketDelta);
	stream.Serialize(Pips);
	stream.Serialize(PipsBuilding);
	stream.Serialize(PipsBackground);
	stream.Serialize(PipsBuildingEmpty);
	stream.Serialize(IsPipsHideIfNoStrength);
	stream.Serialize(IdleAnim);
	stream.Serialize(IdleAnimYellow);
	stream.Serialize(IdleAnimRed);
	stream.Serialize(IdleAnimDamaged);
	stream.Serialize(IdleAnimDamagedYellow);
	stream.Serialize(IdleAnimDamagedRed);
	stream.Serialize(IdleAnimOfflineAction);
	stream.Serialize(IdleAnimTemporalAction);
	stream.Serialize(Tint);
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


ShieldDefaults const & Shield_Defaults(void)
{
	return(Defaults);
}


void Read_Shield_Types(CCINIClass const & ini)
{
	ShieldTypes.Read_All(ini);
	Defaults.Read_INI(ini);
}


void Clear_Shield_Types(void)
{
	ShieldTypes.Clear();
	Defaults = ShieldDefaults();
}


void Serialize_Shield_Types(SaveStreamClass & stream)
{
	ShieldTypes.Serialize(stream);
	Defaults.Serialize(stream);
}
