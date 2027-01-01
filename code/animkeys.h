/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
// Parts adapted from Phobos (https://github.com/Phobos-developers/Phobos), GPL-3.0-only.

#pragma once

#include "keyframes.h"
#include "keytable.h"

#include <optional>
#include <vector>

class AnimTypeClass;

/*
 * The Phobos keys of an animation type (art.ini), and the sections of the rules that hold their defaults. An optional key that is
 * absent takes its default from those sections, or leaves the animation as it is without the key.
 */

// Who sees the animation.
struct AnimVisibilityKeys
{
	template<class SELF, class VISIT>
	static void Each(SELF && self, VISIT && visit)
	{
		visit("VisibleTo", self.VisibleTo);
		visit("VisibleTo.ConsiderInvokerAsOwner", self.IsInvokerOwner);
		visit("RestrictVisibilityIfCloaked", self.IsHiddenWithCloaked);
		visit("DetachOnCloak", self.IsDetachedOnCloak);
		visit("Translucency.Cloaked", self.CloakedTranslucency);
	}

	bool Is_For_All(void) const {return(VisibleTo.Flags == PhobosRules::HOUSE_ALL && !IsHiddenWithCloaked);}

	KeyTable::HouseFlags VisibleTo;
	bool IsInvokerOwner = false;
	bool IsHiddenWithCloaked = false;
	bool IsDetachedOnCloak = true;

	// Translucency and Translucency.Cloaked with their keyframes; the second replaces the first on a cloaked object. The single
	// number of Translucency is read by the type itself.
	Keyframes Translucency;
	Keyframes CloakedTranslucency;
};


// [CombatDamage] and [General]
struct AnimCombatDefaults
{
	template<class SELF, class VISIT>
	static void Each(SELF && self, VISIT && visit)
	{
		visit("AnimDamage.DealtByInvoker", self.IsDealtByInvoker);
		visit("AnimDamage.ApplyFirepowerMult", self.IsFirepowerUsed);
	}

	bool IsDealtByInvoker = false;
	bool IsFirepowerUsed = false;
};

struct AnimGeneralDefaults
{
	template<class SELF, class VISIT>
	static void Each(SELF && self, VISIT && visit)
	{
		visit("AnimCraterDestroyTiberium", self.IsTiberiumDestroyed);
	}

	bool IsTiberiumDestroyed = true;
};

struct AnimDefaults
{
	AnimCombatDefaults Combat;
	AnimGeneralDefaults General;

	void Read(CCINIClass const & ini)
	{
		KeyTable::Read(Combat, ini, "CombatDamage");
		KeyTable::Read(General, ini, "General");
	}

	template<class S>
	void Serialize(S & stream)
	{
		KeyTable::Serialize(Combat, stream);
		KeyTable::Serialize(General, stream);
	}
};


// Whose damage the animation deals, and how often.
struct AnimDamageKeys
{
	template<class SELF, class VISIT>
	static void Each(SELF && self, VISIT && visit)
	{
		visit("Damage.DealtByInvoker", self.IsDealtByInvoker);
		visit("Damage.ApplyOncePerLoop", self.IsOncePerLoop);
		visit("Damage.ApplyFirepowerMult", self.IsFirepowerUsed);
	}

	std::optional<bool> IsDealtByInvoker;
	bool IsOncePerLoop = false;
	std::optional<bool> IsFirepowerUsed;
};


// What a bouncing piece or a meteor does where it comes down, and the crater.
struct AnimImpactKeys
{
	template<class SELF, class VISIT>
	static void Each(SELF && self, VISIT && visit)
	{
		visit("ExplodeOnWater", self.IsExplodingOnWater);
		visit("Warhead.Detonate", self.IsWarheadDetonated);
		visit("WakeAnim", self.Wakes);
		visit("SplashAnims", self.Splashes);
		visit("SplashAnims.PickRandom", self.IsSplashRandom);
		visit("ExtraShadow", self.IsFlightShadowDrawn);
		visit("Crater.DestroyTiberium", self.IsTiberiumDestroyed);
		visit("DetachedReport", self.DetachedReport);
	}

	bool IsExplodingOnWater = false;
	bool IsWarheadDetonated = false;
	TypeList<AnimTypeClass const *> Wakes;
	TypeList<AnimTypeClass const *> Splashes;
	bool IsSplashRandom = false;
	bool IsFlightShadowDrawn = true;
	std::optional<bool> IsTiberiumDestroyed;
	KeyTable::Sound DetachedReport;
};


// The fires that a Flamer or Scorch animation lights. With any of these keys they are lit without [General] AnimationFires as well.
struct AnimFireKeys
{
	// The land types of FireAnimDisallowedLandTypes, a bit for each, and the bit of a key that is left out.
	static constexpr unsigned LANDS_DEFAULT = 1u << 31;
	static constexpr PhobosRules::FlagName LAND_NAMES[] = {
		{"default", LANDS_DEFAULT}, {"none", 0}, {"clear", 1u << 0}, {"road", 1u << 1}, {"water", 1u << 2}, {"rock", 1u << 3}, {"wall", 1u << 4},
		{"tiberium", 1u << 5}, {"beach", 1u << 6}, {"rough", 1u << 7}, {"ice", 1u << 8}, {"railroad", 1u << 9}, {"tunnel", 1u << 10}, {"weeds", 1u << 11},
	};

	template<class SELF, class VISIT>
	static void Each(SELF && self, VISIT && visit)
	{
		visit("ConstrainFireAnimsToCellSpots", self.IsOnCellSpots);
		visit("FireAnimDisallowedLandTypes", self.RefusedLands);
		visit("AttachFireAnimsToParent", self.IsAttached);
		visit("SmallFireCount", self.SmallCount);
		visit("SmallFireAnims", self.SmallAnims);
		visit("SmallFireChances", self.SmallChances);
		visit("SmallFireDistances", self.SmallDistances);
		visit("LargeFireCount", self.LargeCount);
		visit("LargeFireAnims", self.LargeAnims);
		visit("LargeFireChances", self.LargeChances);
		visit("LargeFireDistances", self.LargeDistances);
	}

	bool Is_Set(void) const;

	std::optional<bool> IsOnCellSpots;
	KeyTable::Choices<LAND_NAMES> RefusedLands;
	std::optional<bool> IsAttached;
	std::optional<int> SmallCount;
	TypeList<AnimTypeClass const *> SmallAnims;
	std::vector<double> SmallChances;
	std::vector<double> SmallDistances;
	std::optional<int> LargeCount;
	TypeList<AnimTypeClass const *> LargeAnims;
	std::vector<double> LargeChances;
	std::vector<double> LargeDistances;
};


// Where and through which palette the animation is drawn.
struct AnimPlaceKeys
{
	enum {
		PLACE_DEFAULT,
		PLACE_CENTER,
		PLACE_GROUND,
	};
	static constexpr PhobosRules::FlagName PLACE_NAMES[] = {{"default", PLACE_DEFAULT}, {"center", PLACE_CENTER}, {"centre", PLACE_CENTER}, {"ground", PLACE_GROUND}};

	template<class SELF, class VISIT>
	static void Each(SELF && self, VISIT && visit)
	{
		visit("XDrawOffset", self.XOffset);
		visit("XDrawOffset.ApplyBracketWidth", self.IsXFromBracket);
		visit("XDrawOffset.InvertBracketShift", self.IsXInverted);
		visit("XDrawOffset.BracketAdjust", self.XAdjust);
		visit("XDrawOffset.BracketAdjust.Buildings", self.XAdjustBuildings);
		visit("YDrawOffset.ApplyBracketHeight", self.IsYFromBracket);
		visit("YDrawOffset.InvertBracketShift", self.IsYInverted);
		visit("YDrawOffset.BracketAdjust", self.YAdjust);
		visit("YDrawOffset.BracketAdjust.Buildings", self.YAdjustBuildings);
		visit("AttachedAnimPosition", self.Attached);
		visit("Layer.UseObjectLayer", self.IsObjectLayer);
		visit("Tiled.Interval", self.TileInterval);
		visit("Tiled.AlignToCenter", self.IsTiledFromCenter);
		visit("TheaterPalette", self.IsTheaterPalette);
		visit("AltPalette.ApplyLighting", self.IsAltPaletteLit);
		visit("HideIfNoOre.Threshold", self.OreThreshold);
	}

	int XOffset = 0;
	bool IsXFromBracket = false;
	bool IsXInverted = false;
	int XAdjust = 0;
	std::optional<int> XAdjustBuildings;
	bool IsYFromBracket = false;
	bool IsYInverted = false;
	int YAdjust = 0;
	std::optional<int> YAdjustBuildings;
	KeyTable::Choice<PLACE_NAMES> Attached;
	std::optional<bool> IsObjectLayer;
	int TileInterval = 0;
	bool IsTiledFromCenter = false;
	std::optional<bool> IsTheaterPalette;
	std::optional<bool> IsAltPaletteLit;
	int OreThreshold = 0;
};
