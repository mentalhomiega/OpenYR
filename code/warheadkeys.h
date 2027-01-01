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
#include "typeconvert.h"

class AnimTypeClass;
class ParticleSystemTypeClass;
class TechnoTypeClass;
class WarheadTypeClass;
class WeaponTypeClass;


// The [CombatDamage] keys that a warhead without its own value follows.
struct WarheadCombatDefaults
{
	template<class SELF, class VISIT>
	static void Each(SELF && self, VISIT && visit)
	{
		visit("AffectsInvokerOnly.IgnoreInvokerState", self.IsInvokerStateIgnored);
		visit("ApplyPerTargetEffectsOnDetonate", self.IsPerTargetAtBurst);
		visit("ReturnWarhead.ApplyChancePerTarget", self.IsReturnChancePerTarget);
		visit("PenetratesTransport.Level", self.TransportLevel);
		visit("Temporal.ApplyVersus", self.IsWarpByVersus);
		visit("Temporal.ApplyMultiplier", self.IsWarpMultiplied);
		visit("Psychedelic.StackingMode", self.BerzerkStacking);
		visit("Parasite.DisableParticleSystem", self.IsParasiteSparkless);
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
	bool IsPerTargetAtBurst = true;
	bool IsReturnChancePerTarget = false;
	// The protection of a transport and a passenger that set no PenetratesTransport.Level.
	int TransportLevel = 10;
	bool IsWarpByVersus = false;
	bool IsWarpMultiplied = false;
	KeyTable::Choice<PhobosRules::STACKING_NAMES> BerzerkStacking;
	bool IsParasiteSparkless = false;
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
		visit("CreateAnimsOnZeroDamage", self.IsAnimWithoutDamage);
		visit("Conventional.IgnoreUnits", self.IsShipsIgnored);
		visit("Debris.Conventional", self.IsDebrisConventional);
		visit("ShakeIsLocal", self.IsShakeLocal);
		visit("MindControl.ThreatDelay", self.ThreatDelay);
		visit("ApplyModifiersOnNegativeDamage", self.IsHealingModified);
	}

	bool IsFirerHurt = false;
	int ThreatDelay = 0;
	bool IsHealingModified = false;
	bool IsAnimWithoutDamage = false;
	// Without the key a hit on a ship shows an explosion, as in gamemd.
	bool IsShipsIgnored = false;
	bool IsDebrisConventional = false;
	bool IsShakeLocal = false;
};


// The [AudioVisual] keys that a warhead without its own value follows.
struct WarheadVisualDefaults
{
	template<class SELF, class VISIT>
	static void Each(SELF && self, VISIT && visit)
	{
		visit("WarheadAnimZAdjust", self.AnimZAdjust);
		visit("Parasite.GrappleAnim", self.GrappleAnim);
		visit("CombatLightDetailLevel", self.LightDetailLevel);
		visit("CombatLightDetailLevel.CheckColored", self.IsLightDetailForColored);
		visit("WarheadParticleAlphaImageIsLightFlash", self.IsParticleAlphaFlash);
		visit("LightFlashAlphaImageDetailLevel", self.FlashAlphaDetailLevel);
	}

	// Whether the AlphaImage of a warhead's Particle counts as a flash of light, which a player can hide, and the detail
	// level such an image needs.
	bool IsParticleAlphaFlash = false;
	int FlashAlphaDetailLevel = 0;
	int AnimZAdjust = -15;
	// The animation named SQDG without the key.
	AnimTypeClass const * GrappleAnim = nullptr;
	// Without the key a flash needs a detail level above 0.
	int LightDetailLevel = 1;
	bool IsLightDetailForColored = false;
};


struct WarheadDefaults
{
	void Read(CCINIClass const & ini);

	template<class S>
	void Serialize(S & stream)
	{
		KeyTable::Serialize(Combat, stream);
		KeyTable::Serialize(General, stream);
		KeyTable::Serialize(Visual, stream);
	}

	WarheadCombatDefaults Combat;
	WarheadGeneralDefaults General;
	WarheadVisualDefaults Visual;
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
		visit("AirstrikeTargets", self.AirstrikeTargets);
		visit("ApplyModifiersOnNegativeDamage", self.IsHealingModified);
	}

	// Do Verses and the falloff with distance count for negative damage?
	std::optional<bool> IsHealingModified;

	// Which objects a blast reaches.
	bool IsAffectsAir = true;
	bool IsAffectsGround = true;
	bool IsAffectsUnderground = false;
	bool IsCylinder = false;

	// Which of them the warhead acts on.
	bool IsAffectsNeutral = true;
	KeyTable::Choices<PhobosRules::RANK_NAMES> AffectsVeterancy;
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

	// The kinds of object an Airstrike warhead can be aimed at.
	KeyTable::TargetFlags AirstrikeTargets = {PhobosRules::TARGET_BUILDINGS};
};


/*
 * What a Phobos warhead does beside its damage, at the place where it bursts and to each object it reaches. Every default does
 * nothing.
 */
struct WarheadEffectKeys
{
	template<class SELF, class VISIT>
	static void Each(SELF && self, VISIT && visit)
	{
		visit("CreateGap", self.GapRange);
		visit("Reveal", self.RevealRange);
		visit("ApplyPerTargetEffectsOnDetonate", self.IsPerTargetAtBurst);
		visit("ChangeOwner", self.IsChangeOwner);
		visit("ChangeOwner.SetAsMindControl", self.IsOwnerMindControl);
		visit("ChangeOwner.MindControlAnim", self.OwnerAnim);
		visit("BuildingSell", self.IsSell);
		visit("BuildingSell.IgnoreUnsellable", self.IsSellForced);
		visit("BuildingUndeploy", self.IsUndeploy);
		visit("BuildingUndeploy.Leave", self.IsUndeployLeaving);
		visit("Ammo", self.Ammo);
		visit("ReverseEngineer", self.IsReverseEngineer);
		visit("ReturnWarhead", self.ReturnWarhead);
		visit("ReturnWarhead.Damage", self.ReturnDamage);
		visit("ReturnWarhead.Chance", self.ReturnChance);
		visit("ReturnWarhead.ApplyChancePerTarget", self.IsReturnChancePerTarget);
		visit("ReturnWarhead.FullDetonation", self.IsReturnFull);
		visit("ReturnWarhead.AffectsTarget", self.ReturnTargets);
		visit("ReturnWarhead.AffectsHouse", self.ReturnHouses);
		visit("PenetratesTransport.Level", self.TransportLevel);
		visit("PenetratesTransport.PassThrough", self.TransportPassThrough);
		visit("PenetratesTransport.FatalRate", self.TransportFatalRate);
		visit("PenetratesTransport.DamageMultiplier", self.TransportDamageMultiplier);
		visit("PenetratesTransport.DamageAll", self.IsTransportDamageAll);
		visit("PenetratesTransport.CleanSound", self.TransportCleanSound);
		visit("Taunt", self.IsTaunt);
		visit("IvanBomb.Detonate", self.IsSetOffBombs);
		visit("IvanBomb.Detonate.SameInvokerOnly", self.IsSetOffOwnOnly);
		visit("IvanBomb.Detonate.PenetratesTransport", self.IsSetOffInTransports);
		visit("IvanBomb.Detonate.PenetratesGarrison", self.IsSetOffInGarrisons);
		visit("IvanBomb.Detonate.AffectsParasite", self.IsSetOffOnParasites);
		visit("IvanBomb.Detonate.AffectTypes", self.SetOffPlanters);
	}

	// Reads the table, the Convert pairs and the SpawnsCrate entries.
	void Read(CCINIClass const & ini, char const * section);

	template<class S>
	void Serialize(S & stream)
	{
		KeyTable::Serialize(*this, stream);
		stream.Serialize(CrateTypes);
		stream.Serialize(CrateWeights);
		Convert.Serialize(stream);
	}

	void Compute_CRC(CRCEngine & crc) const;

	// Whether the warhead does anything to the objects it reaches, and whether it does anything else where it bursts.
	bool Acts_On_Targets(void) const;
	bool Acts_On_Place(void) const {return(GapRange != 0 || RevealRange != 0 || !CrateTypes.empty());}

	// Cells around the burst, or every cell below zero.
	int GapRange = 0;
	int RevealRange = 0;

	// The crates a burst can leave, and the weight of each.
	std::vector<int> CrateTypes;
	std::vector<int> CrateWeights;

	// Whether the effects on objects come where the projectile bursts, or with the damage each object takes.
	std::optional<bool> IsPerTargetAtBurst;

	bool IsChangeOwner = false;
	bool IsOwnerMindControl = false;
	AnimTypeClass const * OwnerAnim = nullptr;

	TypeConvertRules Convert;

	bool IsSell = false;
	bool IsSellForced = false;
	bool IsUndeploy = false;
	bool IsUndeployLeaving = false;

	int Ammo = 0;
	bool IsReverseEngineer = false;
	bool IsTaunt = false;

	WarheadTypeClass const * ReturnWarhead = nullptr;
	int ReturnDamage = 0;
	double ReturnChance = 1.0;
	std::optional<bool> IsReturnChancePerTarget;
	bool IsReturnFull = true;
	KeyTable::TargetFlags ReturnTargets;
	KeyTable::HouseFlags ReturnHouses;

	int TransportLevel = 0;
	double TransportPassThrough = 1.0;
	double TransportFatalRate = 0.0;
	double TransportDamageMultiplier = 1.0;
	bool IsTransportDamageAll = false;
	KeyTable::Sound TransportCleanSound;

	bool IsSetOffBombs = false;
	bool IsSetOffOwnOnly = true;
	bool IsSetOffInTransports = false;
	bool IsSetOffInGarrisons = false;
	bool IsSetOffOnParasites = false;
	TypeList<TechnoTypeClass const *> SetOffPlanters;
};


// What a Phobos warhead does to the objects it destroys.
struct WarheadKillKeys
{
	template<class SELF, class VISIT>
	static void Each(SELF && self, VISIT && visit)
	{
		visit("KillWeapon", self.Weapon);
		visit("KillWeapon.AffectsHouse", self.Houses);
		visit("KillWeapon.AffectsTarget", self.Targets);
		visit("KillWeapon.OnFirer", self.FirerWeapon);
		visit("KillWeapon.OnFirer.AffectsHouse", self.FirerHouses);
		visit("KillWeapon.OnFirer.AffectsTarget", self.FirerTargets);
		visit("PreventCrewEscape", self.IsCrewTrapped);
		visit("PreventPassengerEscape", self.IsPassengersTrapped);
		visit("PreventOccupantEscape", self.IsOccupantsTrapped);
		visit("NotHuman.DeathSequence", self.NotHumanSequence);
	}

	// Reads the table and the former names of its keys, which a present name of today overrides.
	void Read(CCINIClass const & ini, char const * section);

	bool Is_Set(void) const {return(Weapon != nullptr || FirerWeapon != nullptr || IsPassengersTrapped);}

	WeaponTypeClass const * Weapon = nullptr;
	KeyTable::HouseFlags Houses;
	KeyTable::TargetFlags Targets;
	WeaponTypeClass const * FirerWeapon = nullptr;
	KeyTable::HouseFlags FirerHouses;
	KeyTable::TargetFlags FirerTargets;

	bool IsCrewTrapped = false;
	bool IsPassengersTrapped = false;
	bool IsOccupantsTrapped = false;

	// The death sequence from 1 to 5 of a NotHuman soldier, or -1 for the usual one.
	int NotHumanSequence = -1;
};


// How the pieces of a warhead or of a destroyed object are shared out over its DebrisTypes. Any of these keys makes the count run up
// to MaxDebris itself rather than to one below it.
struct DebrisKeys
{
	template<class SELF, class VISIT>
	static void Each(SELF && self, VISIT && visit)
	{
		visit("DebrisTypes.Limit", self.IsLimited);
		visit("DebrisMinimums", self.Minimums);
	}

	bool Is_Set(void) const {return(IsLimited.has_value() || !Minimums.empty());}

	// Whether each type is thrown once at most, which is the rule for more than one type.
	std::optional<bool> IsLimited;
	std::vector<int> Minimums;
};


// The animations, the flash, the shake and the pieces of a blast.
struct WarheadBlastKeys
{
	template<class SELF, class VISIT>
	static void Each(SELF && self, VISIT && visit)
	{
		visit("AnimList.PickRandom", self.Anims.IsRandom);
		visit("AnimList.CreateAll", self.Anims.IsAll);
		visit("AnimList.CreationInterval", self.Anims.Interval);
		visit("AnimList.ScatterMin", self.Anims.ScatterMin);
		visit("AnimList.ScatterMax", self.Anims.ScatterMax);
		visit("SplashList", self.Splashes);
		visit("SplashList.PickRandom", self.Splash.IsRandom);
		visit("SplashList.CreateAll", self.Splash.IsAll);
		visit("SplashList.CreationInterval", self.Splash.Interval);
		visit("SplashList.ScatterMin", self.Splash.ScatterMin);
		visit("SplashList.ScatterMax", self.Splash.ScatterMax);
		visit("CreateAnimsOnZeroDamage", self.IsAnimWithoutDamage);
		visit("Conventional.IgnoreUnits", self.IsShipsIgnored);
		visit("PlayAnimUnderground", self.IsAnimUnderground);
		visit("PlayAnimAboveSurface", self.IsAnimRaised);
		visit("AnimZAdjust", self.AnimZAdjust);
		visit("ShakeIsLocal", self.IsShakeLocal);
		visit("CombatLightDetailLevel", self.LightDetailLevel);
		visit("CombatLightDetailLevel.CheckColored", self.IsLightDetailForColored);
		visit("CombatLightChance", self.LightChance);
		visit("Particle.AlphaImageIsLightFlash", self.IsParticleAlphaFlash);
		visit("CLIsBlack", self.IsLightBlack);
		visit("Debris.Conventional", self.IsDebrisConventional);
		visit("DebrisAnims", self.DebrisAnims);
	}

	bool Changes_Anims(void) const {return(Anims.Is_Set() || Splash.Is_Set() || !IsAnimUnderground || IsAnimRaised || AnimZAdjust.has_value());}
	bool Changes_Light(void) const {return(LightChance < 1.0 || LightDetailLevel.has_value() || IsLightBlack);}

	struct AnimRules
	{
		bool Is_Set(void) const {return(IsRandom || IsAll || Interval > 0 || Has_Scatter());}

		// The scatter in cells, or below zero for none of its own.
		bool Has_Scatter(void) const {return(ScatterMin >= 0.0 || ScatterMax >= 0.0);}

		bool IsRandom = false;
		bool IsAll = false;
		int Interval = 0;
		double ScatterMin = -1.0;
		double ScatterMax = -1.0;
	};

	AnimRules Anims;
	AnimRules Splash;
	TypeList<AnimTypeClass const *> Splashes;
	std::optional<bool> IsAnimWithoutDamage;
	std::optional<bool> IsShipsIgnored;
	bool IsAnimUnderground = true;
	bool IsAnimRaised = false;
	std::optional<int> AnimZAdjust;
	std::optional<bool> IsShakeLocal;
	std::optional<bool> IsParticleAlphaFlash;
	std::optional<int> LightDetailLevel;
	std::optional<bool> IsLightDetailForColored;
	double LightChance = 1.0;
	bool IsLightBlack = false;
	std::optional<bool> IsDebrisConventional;
	TypeList<AnimTypeClass const *> DebrisAnims;
};


/*
 * The keys of warheads that take hold of their target: mind control, parasites, temporal warheads, Psychedelic ones and those that
 * lift vehicles.
 */
struct WarheadHoldKeys
{
	template<class SELF, class VISIT>
	static void Each(SELF && self, VISIT && visit)
	{
		visit("MindControl.Anim", self.ControlAnim);
		visit("MindControl.ThreatDelay", self.ThreatDelay);
		visit("RemoveParasite", self.IsParasiteRemoved);
		visit("RemoveParasite.Allow", self.RemovedParasites);
		visit("RemoveParasite.Disallow", self.KeptParasites);
		visit("Parasite.DisableParticleSystem", self.IsParasiteSparkless);
		visit("Parasite.ParticleSystem", self.ParasiteSystem);
		visit("Parasite.CullingTarget", self.ParasiteCulls);
		visit("Parasite.GrappleAnim", self.GrappleAnim);
		visit("Temporal.ApplyVersus", self.IsWarpByVersus);
		visit("Temporal.ApplyMultiplier", self.IsWarpMultiplied);
		visit("Psychedelic.StackingMode", self.BerzerkStacking);
		visit("JumpjetTurnRate", self.JumpjetTurnRate);
		visit("JumpjetSpeed", self.JumpjetSpeed);
		visit("JumpjetClimb", self.JumpjetClimb);
		visit("JumpjetCrash", self.JumpjetCrash);
		visit("JumpjetHeight", self.JumpjetHeight);
		visit("JumpjetAccel", self.JumpjetAccel);
		visit("JumpjetWobbles", self.JumpjetWobbles);
		visit("JumpjetNoWobbles", self.IsJumpjetNoWobbles);
		visit("JumpjetDeviation", self.JumpjetDeviation);
	}

	AnimTypeClass const * ControlAnim = nullptr;
	std::optional<int> ThreatDelay;

	// Without the key a hit that heals the victim drives the parasite out.
	std::optional<bool> IsParasiteRemoved;
	TypeList<TechnoTypeClass const *> RemovedParasites;
	TypeList<TechnoTypeClass const *> KeptParasites;

	std::optional<bool> IsParasiteSparkless;
	ParticleSystemTypeClass const * ParasiteSystem = nullptr;
	KeyTable::TargetFlags ParasiteCulls = {PhobosRules::TARGET_INFANTRY};
	AnimTypeClass const * GrappleAnim = nullptr;

	std::optional<bool> IsWarpByVersus;
	std::optional<bool> IsWarpMultiplied;
	KeyTable::Choice<PhobosRules::STACKING_NAMES> BerzerkStacking = {PhobosRules::STACKING_NONE};

	// How a vehicle flies that the warhead has lifted. The keys of its type count without these.
	std::optional<int> JumpjetTurnRate;
	std::optional<int> JumpjetSpeed;
	std::optional<double> JumpjetClimb;
	std::optional<double> JumpjetCrash;
	std::optional<int> JumpjetHeight;
	std::optional<double> JumpjetAccel;
	std::optional<double> JumpjetWobbles;
	std::optional<bool> IsJumpjetNoWobbles;
	std::optional<int> JumpjetDeviation;
};


// The keys that make a shot burst on every object of the map at once, or put its firer down where it bursts.
struct WarheadShotKeys
{
	template<class SELF, class VISIT>
	static void Each(SELF && self, VISIT && visit)
	{
		visit("DetonateOnAllMapObjects", self.IsEverywhere);
		visit("DetonateOnAllMapObjects.Full", self.IsEverywhereFull);
		visit("DetonateOnAllMapObjects.AffectsTarget", self.EverywhereTargets);
		visit("DetonateOnAllMapObjects.AffectsHouse", self.EverywhereHouses);
		visit("DetonateOnAllMapObjects.AffectTypes", self.EverywhereTypes);
		visit("DetonateOnAllMapObjects.IgnoreTypes", self.EverywhereSpared);
		visit("DetonateOnAllMapObjects.RequireVerses", self.IsEverywhereByVerses);
		visit("UnlimboDetonate", self.IsFirerLanded);
		visit("UnlimboDetonate.ForceLocation", self.IsFirerForced);
		visit("UnlimboDetonate.KeepTarget", self.IsFirerTargetKept);
		visit("UnlimboDetonate.KeepSelected", self.IsFirerSelectionKept);
	}

	// Reads the table and the former names of its keys, which a present name of today overrides.
	void Read(CCINIClass const & ini, char const * section);

	bool IsEverywhere = false;
	bool IsEverywhereFull = true;
	KeyTable::TargetFlags EverywhereTargets = {PhobosRules::TARGET_NONE};
	KeyTable::HouseFlags EverywhereHouses = {PhobosRules::HOUSE_NONE};
	TypeList<TechnoTypeClass const *> EverywhereTypes;
	TypeList<TechnoTypeClass const *> EverywhereSpared;
	bool IsEverywhereByVerses = false;

	bool IsFirerLanded = false;
	bool IsFirerForced = false;
	bool IsFirerTargetKept = true;
	bool IsFirerSelectionKept = true;
};


// How an object type stands up to Phobos warheads.
struct WarheadVictimKeys
{
	template<class SELF, class VISIT>
	static void Each(SELF && self, VISIT && visit)
	{
		visit("PenetratesTransport.Level", self.TransportLevel);
		visit("PenetratesTransport.PassThroughMultiplier", self.TransportPassThroughMultiplier);
		visit("PenetratesTransport.FatalRateMultiplier", self.TransportFatalRateMultiplier);
		visit("PenetratesTransport.DamageMultiplier", self.TransportDamageMultiplier);
		visit("SuppressKillWeapons", self.IsKillWeaponsSuppressed);
		visit("SuppressKillWeapons.Types", self.SuppressedKillWeapons);
	}

	// Whether the type sets off no KillWeapon: none at all, or none of those listed.
	bool Suppresses_Kill_Weapon(WeaponTypeClass const * weapon) const
	{
		return(IsKillWeaponsSuppressed && (SuppressedKillWeapons.Count() == 0 || SuppressedKillWeapons.Is_In_List(weapon)));
	}

	std::optional<int> TransportLevel;
	double TransportPassThroughMultiplier = 1.0;
	double TransportFatalRateMultiplier = 1.0;
	double TransportDamageMultiplier = 1.0;

	bool IsKillWeaponsSuppressed = false;
	TypeList<WeaponTypeClass const *> SuppressedKillWeapons;
};
