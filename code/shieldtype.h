/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "armor.hh"
#include "phobosrules.h"
#include "typelist.h"

#include <climits>
#include <optional>
#include <string>
#include <vector>

class AnimTypeClass;
class BuildingTypeClass;
class CCINIClass;
class SaveStreamClass;
class TechnoTypeClass;
class WeaponTypeClass;


// The [AudioVisual] keys (Phobos) that a shield type without its own value follows.
struct ShieldDefaults
{
	// A negative threshold follows the object condition thresholds ConditionYellow and ConditionRed.
	double ConditionYellow = -1.0;
	double ConditionRed = -1.0;
	PhobosRules::PipFrames Pips;
	PhobosRules::PipFrames PipsBuilding;
	// The frame sheet drawn behind the bar of an object that is not a building; empty for PIPBRD.SHP.
	std::string PipsBackground;
	int PipsBuildingEmpty = 0;

	void Read_INI(CCINIClass const & ini);
	void Serialize(SaveStreamClass & stream);
};


/*
 * The Shield.Respawn.* or Shield.SelfHealing.* keys of a warhead: for Duration frames after a hit they replace the
 * shield type's amount, rate and combat restart. A negative Rate or RestartInCombatDelay, an Amount of 0 or less and an
 * empty Anim or Weapon leave the shield type's value.
 */
struct ShieldModifierRules
{
	int Duration = 0;
	double Amount = 0.0;
	// Frames.
	int Rate = -1;
	std::optional<bool> IsRestartInCombat;
	int RestartInCombatDelay = -1;
	bool IsRestartTimer = false;
	// Respawn only.
	TypeList<AnimTypeClass const *> Anim;
	WeaponTypeClass * Weapon = nullptr;
	// Shield type numbers; Shield.AffectTypes decides when empty.
	std::vector<int> Types;

	bool Is_Set(void) const {return(Duration > 0 || IsRestartTimer);}
	void Read_INI(CCINIClass const & ini, char const * section, char const * prefix, bool respawn);

	template<class STREAM>
	void Serialize(STREAM & stream)
	{
		stream.Serialize(Duration);
		stream.Serialize(Amount);
		stream.Serialize(Rate);
		stream.Serialize(IsRestartInCombat);
		stream.Serialize(RestartInCombatDelay);
		stream.Serialize(IsRestartTimer);
		stream.Serialize(Anim);
		stream.Serialize(Weapon);
		stream.Serialize(Types);
	}
};


// The Shield.AttachTypes, Shield.RemoveTypes and related keys of a warhead: the shields it gives to and takes from the
// objects it hits. Lists hold shield type numbers.
struct ShieldAttachRules
{
	std::vector<int> AttachTypes;
	std::vector<int> RemoveTypes;
	bool IsRemoveAll = false;
	bool IsReplaceOnly = false;
	bool IsReplaceNonRespawning = false;
	// Frames after a shield broke before a Shield.ReplaceNonRespawning attach may replace it.
	int MinimumReplaceDelay = 0;
	bool IsInheritStateOnReplace = false;

	bool Is_Set(void) const {return(!AttachTypes.empty() || !RemoveTypes.empty() || IsRemoveAll);}
	void Read_INI(CCINIClass const & ini, char const * section);

	template<class STREAM>
	void Serialize(STREAM & stream)
	{
		stream.Serialize(AttachTypes);
		stream.Serialize(RemoveTypes);
		stream.Serialize(IsRemoveAll);
		stream.Serialize(IsReplaceOnly);
		stream.Serialize(IsReplaceNonRespawning);
		stream.Serialize(MinimumReplaceDelay);
		stream.Serialize(IsInheritStateOnReplace);
	}
};


// A Phobos shield type: the keys of one section that [ShieldTypes] lists, or that a ShieldType or Shield.*.Types key names.
class ShieldTypeClass
{
	public:
		ShieldTypeClass(void) = default;
		explicit ShieldTypeClass(char const * name) : Name(name) {}

		void Read_INI(CCINIClass const & ini);
		void Serialize(SaveStreamClass & stream);

		// The thresholds under which the shield counts as yellow and red: the type's, else [AudioVisual] Shield.ConditionYellow
		// and Shield.ConditionRed, else the object thresholds.
		double Condition_Yellow(void) const;
		double Condition_Red(void) const;
		// Whether the shield moves to the object's new type when the object changes type: by deploying or undeploying, or
		// by Ares conversion. Unset, a shield attached by a warhead moves and the object's own does not.
		bool Allows_Transfer(bool attached, bool conversion) const;
		// The strength a new shield of this type starts with.
		int Initial_Strength(void) const {return(InitialStrength >= 0 ? InitialStrength : Strength);}
		// The armor the shield has on an object of this type: the shield's own, or the object's under InheritArmorFromTechno.
		ArmorType Armor_On(TechnoTypeClass const * type) const;

		std::string Name;

		// A type with a strength of 0, the default, gives no shield.
		int Strength = 0;
		// -1 starts a shield at its full strength.
		int InitialStrength = -1;
		ArmorType Armor = ARMOR_NONE;
		bool IsInheritArmorFromTechno = false;
		TypeList<TechnoTypeClass *> InheritArmorAllowed;
		TypeList<TechnoTypeClass *> InheritArmorDisallowed;
		// 1 or 0 when the type sets ApplyArmorMult, -1 to follow [CombatDamage] ShieldApplyArmorMult.
		int ApplyArmorMult = -1;
		bool IsPowered = false;
		bool IsAbsorbOverDamage = false;

		// Amounts are a share of Strength from -1 to 1 or a number of points (PhobosRules::Shield_Amount); rates are frames.
		double SelfHealing = 0.0;
		int SelfHealingRate = 0;
		bool IsSelfHealingRestartInCombat = true;
		int SelfHealingRestartInCombatDelay = 0;
		TypeList<BuildingTypeClass const *> SelfHealingEnabledBy;
		double Respawn = 0.0;
		int RespawnRate = 0;
		bool IsRespawnRestartInCombat = true;
		int RespawnRestartInCombatDelay = 0;
		TypeList<AnimTypeClass const *> RespawnAnim;
		WeaponTypeClass * RespawnWeapon = nullptr;

		TypeList<AnimTypeClass const *> BreakAnim;
		TypeList<AnimTypeClass const *> HitAnim;
		WeaponTypeClass * BreakWeapon = nullptr;
		bool IsHitFlash = false;
		// -1 sizes the flash by the damage the shield took.
		int HitFlashFixedSize = -1;
		bool IsHitFlashRed = true;
		bool IsHitFlashGreen = true;
		bool IsHitFlashBlue = true;
		bool IsHitFlashBlack = false;

		double AbsorbPercent = 1.0;
		double PassPercent = 0.0;
		int ReceivedDamageMinimum = INT_MIN;
		int ReceivedDamageMaximum = INT_MAX;
		bool IsImmuneToBerserk = false;
		bool IsImmuneToCrit = false;

		// -1 follows ConditionYellow and ConditionRed of [AudioVisual] Shield.* or the object thresholds.
		double ConditionYellow = -1.0;
		double ConditionRed = -1.0;
		// 1 or 0 when set, -1 for the default of a shield attached by a warhead.
		int AllowTransfer = -1;
		int AllowTransferConvert = -1;

		// Pixels added to the shield bar's height, not applied to buildings.
		int BracketDelta = 0;
		PhobosRules::PipFrames Pips;
		PhobosRules::PipFrames PipsBuilding;
		// A frame sheet name, or empty to follow [AudioVisual] Pips.Shield.Background.
		std::string PipsBackground;
		// -1 follows [AudioVisual] Pips.Shield.Building.Empty.
		int PipsBuildingEmpty = -1;
		bool IsPipsHideIfNoStrength = false;

		// The looping animation on the object while the shield is up, by the shield's condition and, for the Damaged
		// entries, while the object's own health is at or below its yellow threshold.
		AnimTypeClass * IdleAnim = nullptr;
		AnimTypeClass * IdleAnimYellow = nullptr;
		AnimTypeClass * IdleAnimRed = nullptr;
		AnimTypeClass * IdleAnimDamaged = nullptr;
		AnimTypeClass * IdleAnimDamagedYellow = nullptr;
		AnimTypeClass * IdleAnimDamagedRed = nullptr;
		// PhobosRules::EffectAnimAction values: what an off-line shield and a warped object do to the animation.
		unsigned IdleAnimOfflineAction = PhobosRules::EFFECT_ANIM_HIDES;
		unsigned IdleAnimTemporalAction = PhobosRules::EFFECT_ANIM_HIDES;

		PhobosRules::TintRules Tint;

		bool Has_Idle_Anim(void) const {return(IdleAnim != nullptr || IdleAnimYellow != nullptr || IdleAnimRed != nullptr || IdleAnimDamaged != nullptr || IdleAnimDamagedYellow != nullptr || IdleAnimDamagedRed != nullptr);}
		// The idle animation for the shield's condition (PhobosRules::Shield_Condition) and the object's health state.
		AnimTypeClass * Idle_Anim_For(int condition, bool damaged) const;
};


// The number of shield types known, and the type with a number, or null for -1 or a number out of range.
int Shield_Type_Count(void);
ShieldTypeClass const * Shield_Type(int index);

// The number of the shield type with the name, ignoring case, adding a new type with default keys when none has it.
// Returns -1 for an empty name or "none".
int Find_Or_Add_Shield_Type(char const * name);

// Reads a shield type name as its number, -1 for "none", or returns fallback when the key is absent or empty.
int Get_Shield_Type(CCINIClass const & ini, char const * section, char const * entry, int fallback);
// Reads a list of shield type names as their numbers, or returns fallback when the key is absent or empty.
std::vector<int> Get_Shield_Type_List(CCINIClass const & ini, char const * section, char const * entry, std::vector<int> const & fallback);

// Adds the types [ShieldTypes] lists, so type keys read after it can name them.
void Declare_Shield_Types(CCINIClass const & ini);

// The [AudioVisual] shield keys, read with the shield types.
ShieldDefaults const & Shield_Defaults(void);

// Reads the section of every known shield type that the file holds. Call it after the object types are read.
void Read_Shield_Types(CCINIClass const & ini);

void Clear_Shield_Types(void);
void Serialize_Shield_Types(SaveStreamClass & stream);
