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

#include <optional>

#include "keytable.h"


inline constexpr PhobosRules::FlagName RANK_NAMES[] = {
	{"all", 7}, {"none", 0}, {"rookie", 1}, {"veteran", 2}, {"elite", 4}
};


// The [CombatDamage] keys that a warhead without its own value follows.
struct WarheadCombatDefaults
{
	template<class SELF, class VISIT>
	static void Each(SELF && self, VISIT && visit)
	{
		visit("AffectsInvokerOnly.IgnoreInvokerState", self.IsInvokerStateIgnored);
		visit("MergeBuildingDamage", self.IsBuildingDamageMerged);
		visit("DamageOwnerMultiplier", self.OwnerMultiplier);
		visit("DamageAlliesMultiplier", self.AlliesMultiplier);
		visit("DamageEnemiesMultiplier", self.EnemiesMultiplier);
		visit("DamageOwnerMultiplier.NotAffectsEnemies", self.SparingOwnerMultiplier);
		visit("DamageAlliesMultiplier.NotAffectsEnemies", self.SparingAlliesMultiplier);
		visit("DamageOwnerMultiplier.Berzerk", self.BerzerkOwnerMultiplier);
		visit("DamageAlliesMultiplier.Berzerk", self.BerzerkAlliesMultiplier);
		visit("DamageEnemiesMultiplier.Berzerk", self.BerzerkEnemiesMultiplier);
	}

	bool IsInvokerStateIgnored = true;
	bool IsBuildingDamageMerged = false;

	// The Sparing ones are for a warhead with AffectsEnemies=no, the Berzerk ones for a berzerk attacker.
	double OwnerMultiplier = 1.0;
	double AlliesMultiplier = 1.0;
	double EnemiesMultiplier = 1.0;
	std::optional<double> SparingOwnerMultiplier;
	std::optional<double> SparingAlliesMultiplier;
	std::optional<double> BerzerkOwnerMultiplier;
	std::optional<double> BerzerkAlliesMultiplier;
	std::optional<double> BerzerkEnemiesMultiplier;
};


// The [General] keys that a warhead without its own value follows.
struct WarheadGeneralDefaults
{
	template<class SELF, class VISIT>
	static void Each(SELF && self, VISIT && visit)
	{
		visit("AllowDamageOnSelf", self.IsFirerHurt);
	}

	bool IsFirerHurt = false;
};


struct WarheadDefaults
{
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

	WarheadCombatDefaults Combat;
	WarheadGeneralDefaults General;
};


/*
 * The keys Phobos adds to warheads. Every default leaves the warhead as it is without the key, and an unset optional key follows
 * the one of the same name in WarheadDefaults.
 */
struct WarheadKeys
{
	template<class SELF, class VISIT>
	static void Each(SELF && self, VISIT && visit)
	{
		visit("AffectsAir", self.IsAffectsAir);
		visit("AffectsGround", self.IsAffectsGround);
		visit("AffectsUnderground", self.IsAffectsUnderground);
		visit("CellSpread.Cylinder", self.IsCylinder);
		visit("AffectsNeutral", self.IsAffectsNeutral);
		visit("AffectsVeterancy", self.AffectsVeterancy);
		visit("AffectsAbovePercent", self.AffectsAbovePercent);
		visit("AffectsBelowPercent", self.AffectsBelowPercent);
		visit("AffectsInvokerOnly", self.IsAffectsInvokerOnly);
		visit("AffectsInvokerOnly.Reverse", self.IsAffectsInvokerOnlyReversed);
		visit("AffectsInvokerOnly.IgnoreInvokerState", self.IsInvokerStateIgnored);
		visit("AllowDamageOnSelf", self.IsFirerHurt);
		visit("MergeBuildingDamage", self.IsBuildingDamageMerged);
		visit("DamageOwnerMultiplier", self.OwnerMultiplier);
		visit("DamageAlliesMultiplier", self.AlliesMultiplier);
		visit("DamageEnemiesMultiplier", self.EnemiesMultiplier);
		visit("DamageOwnerMultiplier.Berzerk", self.BerzerkOwnerMultiplier);
		visit("DamageAlliesMultiplier.Berzerk", self.BerzerkAlliesMultiplier);
		visit("DamageEnemiesMultiplier.Berzerk", self.BerzerkEnemiesMultiplier);
		visit("DamageSourceHealthMultiplier", self.SourceHealthMultiplier);
		visit("DamageTargetHealthMultiplier", self.TargetHealthMultiplier);
		visit("CanKill", self.IsDeadly);
		visit("Rocker.AmplitudeMultiplier", self.RockerAmplitudeMultiplier);
		visit("Rocker.AmplitudeOverride", self.RockerAmplitudeOverride);
		visit("Nonprovocative", self.IsNonprovocative);
	}

	// Which objects a blast reaches.
	bool IsAffectsAir = true;
	bool IsAffectsGround = true;
	bool IsAffectsUnderground = false;
	bool IsCylinder = false;

	// Which of them the warhead acts on.
	bool IsAffectsNeutral = true;
	KeyTable::Choices<RANK_NAMES> AffectsVeterancy;
	double AffectsAbovePercent = 0.0;
	double AffectsBelowPercent = 1.0;
	bool IsAffectsInvokerOnly = false;
	bool IsAffectsInvokerOnlyReversed = false;
	std::optional<bool> IsInvokerStateIgnored;
	std::optional<bool> IsFirerHurt;

	// How much damage it does.
	std::optional<bool> IsBuildingDamageMerged;
	std::optional<double> OwnerMultiplier;
	std::optional<double> AlliesMultiplier;
	std::optional<double> EnemiesMultiplier;
	std::optional<double> BerzerkOwnerMultiplier;
	std::optional<double> BerzerkAlliesMultiplier;
	std::optional<double> BerzerkEnemiesMultiplier;
	double SourceHealthMultiplier = 0.0;
	double TargetHealthMultiplier = 0.0;
	bool IsDeadly = true;

	double RockerAmplitudeMultiplier = 1.0;
	std::optional<int> RockerAmplitudeOverride;
	bool IsNonprovocative = false;
};
