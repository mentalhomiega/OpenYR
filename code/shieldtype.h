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
#include "typelist.h"

#include <climits>
#include <string>
#include <vector>

class AnimTypeClass;
class BuildingTypeClass;
class CCINIClass;
class SaveStreamClass;
class TechnoTypeClass;
class WeaponTypeClass;


// A Phobos shield type: the keys of one section that [ShieldTypes] lists, or that a ShieldType or Shield.*.Types key names.
class ShieldTypeClass
{
	public:
		ShieldTypeClass(void) = default;
		explicit ShieldTypeClass(char const * name) : Name(name) {}

		void Read_INI(CCINIClass const & ini);
		void Serialize(SaveStreamClass & stream);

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

// Reads the section of every known shield type that the file holds. Call it after the object types are read.
void Read_Shield_Types(CCINIClass const & ini);

void Clear_Shield_Types(void);
void Serialize_Shield_Types(SaveStreamClass & stream);
