/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "phobosrules.h"
#include "typelist.h"

#include <optional>
#include <string>
#include <vector>

class AnimTypeClass;
class CCINIClass;
class SaveStreamClass;
class TechnoTypeClass;
class WarheadTypeClass;
class WeaponTypeClass;


// One Animation.DrawOffset<n> rule of an effect type: a pixel offset of its animation that applies while the object
// also holds every effect type in RequiredTypes.
struct EffectAnimOffset
{
	int X = 0;
	int Y = 0;
	std::vector<int> RequiredTypes;

	template<class STREAM>
	void Serialize(STREAM & stream)
	{
		stream.Serialize(X);
		stream.Serialize(Y);
		stream.Serialize(RequiredTypes);
	}
};


// A Phobos attached effect type: the keys of one section that [AttachEffectTypes] lists or an AttachEffect.*Types key names.
class EffectTypeClass
{
	public:
		EffectTypeClass(void) = default;
		explicit EffectTypeClass(char const * name) : Name(name) {}

		void Read_INI(CCINIClass const & ini);
		void Serialize(SaveStreamClass & stream);

		bool Is_In_Group(std::vector<int> const & groups) const;
		void Read_Draw_Offsets(CCINIClass const & ini, char const * section);
		// Whether an instance moves to the object's new type when the object changes type: by deploying or undeploying, or
		// by Ares conversion. Unset, an effect the object's own type attached stays behind and any other moves.
		bool Allows_Transfer(bool self_owned, bool conversion) const;

		std::string Name;

		// Frames the effect lasts; a negative duration lasts until the effect is removed.
		int Duration = 0;
		bool IsDurationApplyFirepowerMult = false;
		bool IsDurationApplyArmorMultOnTarget = false;
		bool IsCumulative = false;
		// -1 for no limit.
		int CumulativeMaxCount = -1;
		bool IsPowered = false;

		// PhobosRules::EffectDiscard flags.
		unsigned DiscardOn = 0;
		int DiscardOnAmmoMinimum = -1;
		int DiscardOnAmmoMaximum = -1;
		double DiscardOnHealthBelow = -1.0;
		double DiscardOnHealthAbove = -1.0;
		int DiscardOnFiringCount = 1;
		int DiscardOnReceivedDamageCount = 1;
		unsigned DiscardOnReceivedDamageHouses = PhobosRules::HOUSE_ALL;
		bool IsDiscardOnOwnerChangeHumanToComputer = true;
		bool IsDiscardOnOwnerChangeComputerToHuman = true;
		// MissionType values; DiscardOnAIMissions serves objects of a house no player controls, when set.
		std::vector<int> DiscardOnMissions;
		std::vector<int> DiscardOnAIMissions;
		bool IsDiscardOnAIMissionsSet = false;
		// A bit for each LandType.
		unsigned DiscardOnLandTypes = 0;
		// DoType values.
		std::vector<int> DiscardOnSequences;
		// In leptons, in place of the range of the weapon for the target.
		std::optional<int> DiscardOnRangeOverride;
		// 1 or 0 when set, -1 for the [General] value.
		int DiscardOnSequencesImmediate = -1;
		int DiscardOnMoveBasedOnDestination = -1;
		int DiscardOnConsiderHarvestingAsStationary = -1;

		bool IsPenetratesIronCurtain = false;
		// 1 or 0 when set, -1 to follow PenetratesIronCurtain.
		int PenetratesForceShield = -1;
		TypeList<TechnoTypeClass *> AffectTypes;
		TypeList<TechnoTypeClass *> IgnoreTypes;
		unsigned AffectsTarget = PhobosRules::TARGET_ALL;

		AnimTypeClass * Animation = nullptr;
		bool IsAnimationResetOnReapply = false;
		// PhobosRules::EffectAnimAction values.
		unsigned AnimationOfflineAction = PhobosRules::EFFECT_ANIM_HIDES;
		unsigned AnimationTemporalAction = PhobosRules::EFFECT_ANIM_NONE;
		bool IsAnimationUseInvokerAsOwner = false;
		// Effect type numbers whose presence on the object hides the animation.
		std::vector<int> AnimationHideIfAttachedWith;
		// The first rule whose required types are all present gives the animation its offset.
		std::vector<EffectAnimOffset> AnimationDrawOffsets;
		// For a cumulative effect: the animation that follows the number of active instances, in place of Animation.
		TypeList<AnimTypeClass const *> CumulativeAnimations;
		bool IsCumulativeAnimationsRestartOnChange = true;
		int CumulativeAnimationsCountIncrement = 1;

		// 1 or 0 when set, -1 for the default.
		int AllowTransfer = -1;
		int AllowTransferConvert = -1;

		PhobosRules::TintRules Tint;
		// Whether every active instance of a cumulative type adds its tint, or the type adds it once.
		bool IsTintCumulative = true;

		WeaponTypeClass * ExpireWeapon = nullptr;
		// PhobosRules::ExpireTrigger flags.
		unsigned ExpireWeaponTriggerOn = PhobosRules::EXPIRE_ON_EXPIRE;
		bool IsExpireWeaponCumulativeOnlyOnce = false;
		bool IsExpireWeaponUseInvokerAsOwner = false;

		// Set off on the object that destroys the one with the effect.
		WeaponTypeClass * RevengeWeapon = nullptr;
		unsigned RevengeWeaponHouses = PhobosRules::HOUSE_ALL;
		bool IsRevengeWeaponUseInvokerAsOwner = false;

		// Deals damage the object takes back to the object that dealt it.
		bool IsReflectDamage = false;
		// Rules C4Warhead when unset.
		WarheadTypeClass * ReflectDamageWarhead = nullptr;
		bool IsReflectDamageWarheadDetonate = false;
		double ReflectDamageMultiplier = 1.0;
		unsigned ReflectDamageHouses = PhobosRules::HOUSE_ALL;
		double ReflectDamageChance = 1.0;
		int ReflectDamageDelay = 0;
		// The damage dealt back, in place of the damage taken times the multiplier.
		std::optional<int> ReflectDamageOverride;
		bool IsReflectDamageUseInvokerAsOwner = false;

		double FirepowerMultiplier = 1.0;
		double ArmorMultiplier = 1.0;
		TypeList<WarheadTypeClass const *> ArmorMultiplierAllowWarheads;
		TypeList<WarheadTypeClass const *> ArmorMultiplierDisallowWarheads;
		double ArmorMultiplierChance = 1.0;
		int ArmorMultiplierDelay = 0;
		unsigned ArmorMultiplierHouses = PhobosRules::HOUSE_ALL;
		TypeList<AnimTypeClass const *> ArmorMultiplierHitAnim;
		double SpeedMultiplier = 1.0;
		double ROFMultiplier = 1.0;
		bool IsROFMultiplierApplyOnCurrentTimer = true;
		bool IsCloakable = false;
		bool IsForceDecloak = false;

		double WeaponRangeMultiplier = 1.0;
		// In cells.
		double WeaponRangeExtra = 0.0;
		TypeList<WeaponTypeClass const *> WeaponRangeAllowWeapons;
		TypeList<WeaponTypeClass const *> WeaponRangeDisallowWeapons;

		double CritMultiplier = 1.0;
		double CritExtraChance = 0.0;
		TypeList<WarheadTypeClass const *> CritAllowWarheads;
		TypeList<WarheadTypeClass const *> CritDisallowWarheads;

		bool IsDisableWeapons = false;
		bool IsUnkillable = false;
		// A laser trail type number, drawn from the object's centre while it holds the effect, or -1.
		int LaserTrailType = -1;
		// Numbers in the effect group name list.
		std::vector<int> Groups;

		// Whether the armor multiplier depends on the hit: a hit animation, or a multiplier other than 1 limited by
		// warhead, chance, delay or house.
		bool IsRestrictedArmorMultiplier = false;
};


/*
 * The AttachEffect.* keys of a techno type, a weapon or a warhead (Phobos): the effect types it attaches, with their
 * durations and delays, and the effects it removes. Lists hold effect type and group numbers.
 */
struct EffectAttachRules
{
	std::vector<int> AttachTypes;
	std::vector<int> DurationOverrides;
	// Techno types only.
	std::vector<int> Delays;
	std::vector<int> InitialDelays;
	std::vector<int> RecreationDelays;
	// Weapons and warheads only.
	int CumulativeSourceMaxCount = -1;
	bool IsCumulativeRefreshAll = false;
	bool IsCumulativeRefreshAllOnAttach = false;
	bool IsCumulativeRefreshSameSourceOnly = true;
	// 1 or 0 when set, -1 for [General] AttachEffect.ReplaceLongerDuration.
	int ReplaceLongerDuration = -1;
	std::vector<int> RemoveTypes;
	std::vector<int> RemoveGroups;
	std::vector<int> CumulativeRemoveMinCounts;
	std::vector<int> CumulativeRemoveMaxCounts;

	bool Is_Set(void) const {return(!AttachTypes.empty() || !RemoveTypes.empty() || !RemoveGroups.empty());}

	template<class STREAM>
	void Serialize(STREAM & stream)
	{
		stream.Serialize(AttachTypes);
		stream.Serialize(DurationOverrides);
		stream.Serialize(Delays);
		stream.Serialize(InitialDelays);
		stream.Serialize(RecreationDelays);
		stream.Serialize(CumulativeSourceMaxCount);
		stream.Serialize(IsCumulativeRefreshAll);
		stream.Serialize(IsCumulativeRefreshAllOnAttach);
		stream.Serialize(IsCumulativeRefreshSameSourceOnly);
		stream.Serialize(ReplaceLongerDuration);
		stream.Serialize(RemoveTypes);
		stream.Serialize(RemoveGroups);
		stream.Serialize(CumulativeRemoveMinCounts);
		stream.Serialize(CumulativeRemoveMaxCounts);
	}
};


/*
 * The AttachEffect.Required* and Disallowed* keys of a weapon (Phobos): the effect types and groups its target, or with
 * CheckOnFirer its firer, must have or must not have for the weapon to fire. Lists hold effect type and group numbers.
 */
struct EffectRequirementRules
{
	std::vector<int> RequiredTypes;
	std::vector<int> DisallowedTypes;
	std::vector<int> RequiredGroups;
	std::vector<int> DisallowedGroups;
	std::vector<int> RequiredMinCounts;
	std::vector<int> RequiredMaxCounts;
	std::vector<int> DisallowedMinCounts;
	std::vector<int> DisallowedMaxCounts;
	bool IsRequiredAny = false;
	bool IsDisallowedAny = true;
	unsigned RequiredHouses = PhobosRules::HOUSE_ALL;
	unsigned DisallowedHouses = PhobosRules::HOUSE_ALL;
	bool IsCheckOnFirer = false;
	bool IsIgnoreFromSameSource = false;
	bool IsSameSourceOnly = false;

	bool Is_Set(void) const {return(!RequiredTypes.empty() || !DisallowedTypes.empty() || !RequiredGroups.empty() || !DisallowedGroups.empty());}

	template<class STREAM>
	void Serialize(STREAM & stream)
	{
		stream.Serialize(RequiredTypes);
		stream.Serialize(DisallowedTypes);
		stream.Serialize(RequiredGroups);
		stream.Serialize(DisallowedGroups);
		stream.Serialize(RequiredMinCounts);
		stream.Serialize(RequiredMaxCounts);
		stream.Serialize(DisallowedMinCounts);
		stream.Serialize(DisallowedMaxCounts);
		stream.Serialize(IsRequiredAny);
		stream.Serialize(IsDisallowedAny);
		stream.Serialize(RequiredHouses);
		stream.Serialize(DisallowedHouses);
		stream.Serialize(IsCheckOnFirer);
		stream.Serialize(IsIgnoreFromSameSource);
		stream.Serialize(IsSameSourceOnly);
	}
};


// The keys of a warhead that stop the attached effect weapons a hit by it would set off (Phobos).
struct EffectSuppressRules
{
	bool IsSuppressRevengeWeapons = false;
	// An empty list with SuppressRevengeWeapons=yes stops every revenge weapon.
	TypeList<WeaponTypeClass const *> SuppressRevengeWeaponsTypes;
	bool IsSuppressReflectDamage = false;
	// Effect type and group numbers; with both lists empty, SuppressReflectDamage=yes stops every reflection.
	std::vector<int> SuppressReflectDamageTypes;
	std::vector<int> SuppressReflectDamageGroups;

	template<class STREAM>
	void Serialize(STREAM & stream)
	{
		stream.Serialize(IsSuppressRevengeWeapons);
		stream.Serialize(SuppressRevengeWeaponsTypes);
		stream.Serialize(IsSuppressReflectDamage);
		stream.Serialize(SuppressReflectDamageTypes);
		stream.Serialize(SuppressReflectDamageGroups);
	}

	// Whether a hit stops the revenge weapon.
	bool Suppresses_Revenge(WeaponTypeClass const * weapon) const
	{
		return(IsSuppressRevengeWeapons && (SuppressRevengeWeaponsTypes.Count() == 0 || SuppressRevengeWeaponsTypes.Is_In_List(weapon)));
	}
};


int Effect_Type_Count(void);
EffectTypeClass const * Effect_Type(int index);
// Whether any effect type is known, so that the effect upkeep has work to do.
bool Effect_Types_Exist(void);

// Read effect type names as numbers, adding a type for a name [AttachEffectTypes] does not list, as Phobos does.
std::vector<int> Get_Effect_Type_List(CCINIClass const & ini, char const * section, char const * entry, std::vector<int> const & fallback);
// The numbers of the effect types in any of the groups, in the order the types were added.
std::vector<int> Effect_Types_In_Groups(std::vector<int> const & groups);
// Reads a list of effect group names as numbers in the group name list.
std::vector<int> Get_Effect_Group_List(CCINIClass const & ini, char const * section, char const * entry, std::vector<int> const & fallback);

// Adds the types [AttachEffectTypes] lists, so keys read after it can name them.
void Declare_Effect_Types(CCINIClass const & ini);
// Reads the section of every known effect type. Call it after the object types are read.
void Read_Effect_Types(CCINIClass const & ini);
void Clear_Effect_Types(void);
void Serialize_Effect_Types(SaveStreamClass & stream);
