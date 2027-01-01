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

#include "keytable.h"

#include <optional>
#include <vector>

class AnimTypeClass;
class TechnoTypeClass;
class WeaponTypeClass;

/*
 * The Phobos keys of infantry, vehicles, aircraft and structures, and the sections of the rules that hold their defaults. An
 * optional key that is absent takes its default from those sections, or leaves the game as it is without the key.
 */

// SpawnFromEdge and RetreatToEdge: the map edge a reinforcement plane comes from and leaves over.
enum PlaneEdgeType : unsigned {
	PLANE_EDGE_DEFAULT,
	PLANE_EDGE_OWNER,
	PLANE_EDGE_CLOSEST,
	PLANE_EDGE_RANDOM
};

inline constexpr PhobosRules::FlagName PLANE_EDGE_NAMES[] = {
	{"default", PLANE_EDGE_DEFAULT}, {"owner", PLANE_EDGE_OWNER}, {"closest", PLANE_EDGE_CLOSEST}, {"random", PLANE_EDGE_RANDOM}
};


// Aircraft, and what they drop.
struct PlaneKeys
{
	template<class SELF, class VISIT>
	static void Each(SELF && self, VISIT && visit)
	{
		visit("ParadropDelay", self.ParadropDelay);
		visit("ParadropEndDelay", self.ParadropEndDelay);
		visit("ParadropMission", self.ParadropMission);
		visit("AIParadropMission", self.AIParadropMission);
		visit("FiringForceScatter", self.IsScatteringTarget);
		visit("IsALoaner", self.IsALoaner);
		visit("ExtendedAircraftMissions.FastScramble", self.IsFastScramble);
		visit("LandingDir", self.LandingDir);
		visit("SpawnFromEdge", self.SpawnEdge);
		visit("RetreatToEdge", self.RetreatEdge);
		visit("SpawnDistanceFromTarget", self.SpawnDistance);
		visit("SpawnHeight", self.SpawnHeight);
		visit("VoicePickup", self.VoicePickup);
		visit("Powered.KillSpawns", self.IsKillingSpawnsWithoutPower);
	}

	// The frames between two paratroopers, and after the last one. Below zero the plane then flies straight on off the map.
	std::optional<int> ParadropDelay;
	std::optional<int> ParadropEndDelay;
	// What an object does after its drop, for a human player and for a computer player.
	KeyTable::Mission ParadropMission;
	KeyTable::Mission AIParadropMission;
	// Whether the objects around the target scatter when the aircraft fires.
	std::optional<bool> IsScatteringTarget;
	std::optional<bool> IsALoaner;
	// Whether the aircraft takes off when its airfield is destroyed.
	std::optional<bool> IsFastScramble;
	// The facing it lands at. Below zero, an aircraft without AirportBound keeps the one it has.
	std::optional<int> LandingDir;
	KeyTable::Choice<PLANE_EDGE_NAMES> SpawnEdge;
	KeyTable::Choice<PLANE_EDGE_NAMES> RetreatEdge;
	KeyTable::Distance SpawnDistance;
	std::optional<int> SpawnHeight;
	// The reply of a Carryall sent to pick up a vehicle.
	KeyTable::Sound VoicePickup;
	// A structure without power gives up its target and loses the spawned aircraft that are in the air.
	bool IsKillingSpawnsWithoutPower = false;
};


// A pod that falls from orbit with the object inside.
struct DropPodKeys
{
	template<class SELF, class VISIT>
	static void Each(SELF && self, VISIT && visit)
	{
		visit("DropPod.Angle", self.Angle);
		visit("DropPod.AtmosphereEntry", self.EntryAnim);
		visit("DropPod.GroundAnim", self.GroundAnims);
		visit("DropPod.AirImage", self.AirImage);
		visit("DropPod.Height", self.Height);
		visit("DropPod.Puff", self.PuffAnim);
		visit("DropPod.Speed", self.Speed);
		visit("DropPod.Trailer", self.TrailerAnim);
		visit("DropPod.Trailer.Attached", self.IsTrailerAttached);
		visit("DropPod.Trailer.SpawnDelay", self.TrailerDelay);
		visit("DropPod.Weapon", self.Weapon);
		visit("DropPod.Weapon.HitLandOnly", self.IsWeaponForLanding);
	}

	// Whether the type sets any of the keys. Its pods then fall as those of Phobos do.
	bool IsSet = false;
	std::optional<double> Angle;
	KeyTable::Named<AnimTypeClass> EntryAnim;
	// One for a pod that falls from the east, and one for a pod that falls from the west.
	TypeList<AnimTypeClass const *> GroundAnims;
	KeyTable::ShapeName AirImage;
	std::optional<int> Height;
	KeyTable::Named<AnimTypeClass> PuffAnim;
	std::optional<int> Speed;
	KeyTable::Named<AnimTypeClass> TrailerAnim;
	bool IsTrailerAttached = false;
	int TrailerDelay = 6;
	KeyTable::Named<WeaponTypeClass> Weapon;
	// The weapon goes off once, where the pod lands.
	bool IsWeaponForLanding = false;
};


// How the object moves, sinks, falls and crushes.
struct MotionKeys
{
	template<class SELF, class VISIT>
	static void Each(SELF && self, VISIT && visit)
	{
		visit("Sinkable", self.IsSinkable);
		visit("SinkSpeed", self.SinkSpeed);
		visit("Sinkable.SquidGrab", self.IsSunkBySquid);
		visit("SubterraneanHeight", self.TunnelHeight);
		visit("SubterraneanSpeed", self.TunnelSpeed);
		visit("CrushSlowdownMultiplier", self.CrushSlowdown);
		visit("SkipCrushSlowdown", self.IsSkippingCrushSlowdown);
		visit("TiltsWhenCrushes.Vehicles", self.IsTiltingOnVehicles);
		visit("TiltsWhenCrushes.Overlays", self.IsTiltingOnOverlays);
		visit("CrushForwardTiltPerFrame", self.CrushTilt);
		visit("CrushOverlayExtraForwardTilt", self.CrushOverlayTilt);
		visit("HoverDrownable", self.IsHoverDrownable);
		visit("FallingDownDamage", self.FallDamage);
		visit("FallingDownDamage.Water", self.FallDamageOnWater);
		visit("FallingDownDamage.AllowEMP", self.IsFallDamageUnderEMP);
		visit("DamagedSpeed", self.DamagedSpeed);
		visit("ProneSpeed", self.ProneSpeed);
		visit("CrashSpin.Multiplier", self.CrashSpin);
		visit("LandingAnim", self.LandingAnim);
		visit("FlyNoWobbles", self.IsFlyingSteady);
		visit("Parasite.AllowWaterExit", self.IsLeavingVictimOnWater);
	}

	std::optional<bool> IsSinkable;
	std::optional<int> SinkSpeed;
	std::optional<bool> IsSunkBySquid;
	std::optional<int> TunnelHeight;
	KeyTable::Speed TunnelSpeed;
	// The share of its speed a vehicle that crushes everything keeps while it crushes.
	std::optional<double> CrushSlowdown;
	std::optional<bool> IsSkippingCrushSlowdown;
	std::optional<bool> IsTiltingOnVehicles;
	std::optional<bool> IsTiltingOnOverlays;
	std::optional<double> CrushTilt;
	double CrushOverlayTilt = 0.02f;
	std::optional<bool> IsHoverDrownable;
	// From 0 to 1 a share of the full strength, below 0 a share of the strength left, above 1 points.
	std::optional<double> FallDamage;
	std::optional<double> FallDamageOnWater;
	std::optional<bool> IsFallDamageUnderEMP;
	std::optional<double> DamagedSpeed;
	std::optional<double> ProneSpeed;
	double CrashSpin = 1.0;
	KeyTable::Named<AnimTypeClass> LandingAnim;
	std::optional<bool> IsFlyingSteady;
	std::optional<bool> IsLeavingVictimOnWater;
};


// How a vehicle deploys, and what its ammunition has to do with it.
struct DeployKeys
{
	template<class SELF, class VISIT>
	static void Each(SELF && self, VISIT && visit)
	{
		visit("Ammo.AutoDeployMinimumAmount", self.AutoMinimum);
		visit("Ammo.AutoDeployMaximumAmount", self.AutoMaximum);
		visit("Ammo.DeployUnlockMinimumAmount", self.UnlockMinimum);
		visit("Ammo.DeployUnlockMaximumAmount", self.UnlockMaximum);
		visit("Ammo.AddOnDeploy", self.AddedAmmo);
		visit("IsSimpleDeployer.ConsiderPathfinding", self.IsPathChecked);
		visit("IsSimpleDeployer.DisallowedLandTypes", self.RefusedLands);
		visit("DeployDir", self.Facing);
		visit("DeployingAnims", self.Anims);
		visit("DeployingAnim.KeepUnitVisible", self.IsVisibleInAnim);
		visit("DeployingAnim.ReverseForUndeploy", self.IsUndeployReversed);
		visit("DeployingAnim.UseUnitDrawer", self.IsAnimInUnitColors);
		visit("Deploy.SkipPassengerUnload", self.IsKeepingPassengers);
		visit("Deploy.NoPassenger", self.IsDeployingEmpty);
		visit("Deploy.NoTiberium", self.IsBlockedByTiberium);
		visit("InfantryAutoDeploy", self.IsAutoDeployingInfantry);
	}

	// Below zero there is no limit.
	int AutoMinimum = -1;
	int AutoMaximum = -1;
	int UnlockMinimum = -1;
	int UnlockMaximum = -1;
	int AddedAmmo = 0;
	// Whether a simple deployer, or the type it becomes, has to be able to stand on the cell.
	bool IsPathChecked = false;
	KeyTable::LandFlags RefusedLands;
	// One of the eight facings, or below zero for any.
	std::optional<int> Facing;
	TypeList<AnimTypeClass const *> Anims;
	bool IsVisibleInAnim = false;
	bool IsUndeployReversed = true;
	bool IsAnimInUnitColors = true;
	// The deploy order never unloads the passengers, or does something else once they are all out.
	bool IsKeepingPassengers = false;
	bool IsDeployingEmpty = false;
	bool IsBlockedByTiberium = false;
	// Whether the soldiers of a computer player deploy when their target is in reach of the deployed weapon.
	std::optional<bool> IsAutoDeployingInfantry;
};


// How an object picks its weapon and its target, and how it turns to fire.
struct ArmamentKeys
{
	template<class SELF, class VISIT>
	static void Each(SELF && self, VISIT && visit)
	{
		visit("MultiWeapon", self.IsMultiWeapon);
		visit("MultiWeapon.IsSecondary", self.SecondSlots);
		visit("MultiWeapon.SelectCount", self.SelectCount);
		visit("NoAmmoWeapons", self.NoAmmoSlots);
		visit("NoAmmoWeapons.IgnoreNeverUse", self.IsNeverUseIgnored);
		visit("AllowAirstrike", self.IsAirstrikeAllowed);
		visit("KeepTargetOnMove", self.IsKeepingTarget);
		visit("KeepTargetOnMove.Weapon", self.KeptTargetSlot);
		visit("KeepTargetOnMove.NoMorePursuit", self.IsPursuitOver);
		visit("KeepTargetOnMove.ExtraDistance", self.KeptTargetExtra);
		visit("NoTurret.TrackTarget", self.IsTrackingTarget);
		visit("TurretResponse", self.IsTurretReturning);
		visit("DefaultToGuardArea.Modes", self.GuardAreaModes);
		visit("DefaultToGuardArea.AIModes", self.AIGuardAreaModes);
	}

	// Whether the type has the numbered weapons of a vehicle with several turrets and picks one of them for each target. The slots
	// listed count as second weapons, or every slot but the first. Slots from SelectCount on are never picked.
	bool IsMultiWeapon = false;
	std::vector<int> SecondSlots;
	int SelectCount = 2;
	// The slots tried while the ammunition is low, before NoAmmoWeapon.
	std::vector<int> NoAmmoSlots;
	bool IsNeverUseIgnored = true;
	// Whether an Airstrike warhead can be aimed at it. Not set, a structure needs CanC4.
	std::optional<bool> IsAirstrikeAllowed;
	// Whether a vehicle sent elsewhere goes on firing at its target as long as the weapon reaches it. Below zero the slot is the one
	// it would pick.
	bool IsKeepingTarget = false;
	int KeptTargetSlot = -1;
	bool IsPursuitOver = true;
	KeyTable::Distance KeptTargetExtra;
	// Whether a vehicle without a turret turns to its target while the weapon reloads.
	std::optional<bool> IsTrackingTarget;
	// Whether the turret turns back to the hull when the target is gone.
	std::optional<bool> IsTurretReturning;
	// The weapon slots with which a Gunner vehicle guards an area when it has no orders. A single -1 stands for all.
	std::vector<int> GuardAreaModes;
	std::vector<int> AIGuardAreaModes;

	// VoiceWeapon<n>Attack and VoiceEliteWeapon<n>Attack, for each numbered weapon.
	std::vector<int> Voices;
	std::vector<int> EliteVoices;
};


// Slaved.OwnerWhenMasterKilled: whose the slaves of a destroyed miner are.
enum SlaveFateType : unsigned {
	SLAVES_TO_KILLER,
	SLAVES_STAY,
	SLAVES_TO_NEUTRAL,
	SLAVES_DIE
};

inline constexpr PhobosRules::FlagName SLAVE_FATE_NAMES[] = {
	{"killer", SLAVES_TO_KILLER}, {"master", SLAVES_STAY}, {"neutral", SLAVES_TO_NEUTRAL}, {"suicide", SLAVES_DIE}
};


// What an object does for its owner, who sees it, and what is left of it.
struct ServiceKeys
{
	template<class SELF, class VISIT>
	static void Each(SELF && self, VISIT && visit)
	{
		visit("RevealHouses", self.RevealHouses);
		visit("RadarInvisibleToHouse", self.RadarHiddenFrom);
		visit("PsychicDetectable", self.IsPsychicDetectable);
		visit("Slaved.OwnerWhenMasterKilled", self.SlaveFate);
		visit("TeamMember.ConsideredAs", self.TeamTypes);
		visit("ForbidParallelAIQueues", self.IsBuiltAlone);
		visit("Power", self.Power);
		visit("ExitThroughRoof", self.IsExitByRoof);
		visit("VoiceEnterGrinder", self.VoiceEnterGrinder);
		visit("Explodes.DuringBuildup", self.IsExplodingInBuildup);
		visit("DestroyAnim.Random", self.IsDestroyAnimRandom);
		visit("CrateGoodie.RerollChance", self.CrateReroll);
		visit("HarvesterDumpAmount", self.DumpAmount);
		visit("Harvester.CanGuardArea", self.IsGuardingMiner);
		visit("Harvester.CanGuardArea.RequireTarget", self.IsGuardingMinerWithTarget);
		visit("JumpjetClimbIgnoreBuilding", self.IsClimbIgnoringBuildings);
		visit("JumpjetRotateOnCrash", self.IsSpinningInCrash);
	}

	// The houses that see what the object sees. Not set, the key of the country decides.
	KeyTable::MaybeHouses RevealHouses;
	// The houses on whose radar a RadarInvisible object does not show.
	KeyTable::MaybeHouses RadarHiddenFrom;
	bool IsPsychicDetectable = true;
	KeyTable::Choice<SLAVE_FATE_NAMES> SlaveFate;
	// The types in whose place a team can recruit this one.
	TypeList<TechnoTypeClass const *> TeamTypes;
	// A computer player builds it in one factory at a time.
	bool IsBuiltAlone = false;
	// What a unit makes, or below zero uses, with UnitPowerDrain.
	int Power = 0;
	std::optional<bool> IsExitByRoof;
	KeyTable::Sound VoiceEnterGrinder;
	std::optional<bool> IsExplodingInBuildup;
	std::optional<bool> IsDestroyAnimRandom;
	double CrateReroll = 0.0;
	// How much ore a harvester unloads at a time. Zero is all of one kind.
	std::optional<double> DumpAmount;
	// Whether the harvester of a person can guard an area, always or only with a target in reach.
	bool IsGuardingMiner = false;
	bool IsGuardingMinerWithTarget = false;
	std::optional<bool> IsClimbIgnoringBuildings;
	std::optional<bool> IsSpinningInCrash;
};


// A unit that teleports, by itself or through a Chronosphere.
struct TeleportKeys
{
	template<class SELF, class VISIT>
	static void Each(SELF && self, VISIT && visit)
	{
		visit("WarpOut", self.OutAnims);
		visit("WarpIn", self.InAnims);
		visit("WarpAway", self.AwayAnims);
		visit("Chronoshift.WarpOut", self.ShiftOutAnims);
		visit("Chronoshift.WarpIn", self.ShiftInAnims);
		visit("ChronoTrigger", self.IsDelayByDistance);
		visit("ChronoDistanceFactor", self.DistanceFactor);
		visit("ChronoMinimumDelay", self.MinimumDelay);
		visit("ChronoRangeMinimum", self.MinimumRange);
		visit("ChronoDelay", self.MovedLandingDelay);
		visit("ChronoSpherePreDelay", self.SpherePreDelay);
		visit("ChronoSphereDelay", self.SphereDelay);
	}

	TypeList<AnimTypeClass const *> OutAnims;
	TypeList<AnimTypeClass const *> InAnims;
	TypeList<AnimTypeClass const *> AwayAnims;
	TypeList<AnimTypeClass const *> ShiftOutAnims;
	TypeList<AnimTypeClass const *> ShiftInAnims;
	std::optional<bool> IsDelayByDistance;
	std::optional<int> DistanceFactor;
	std::optional<int> MinimumDelay;
	std::optional<int> MinimumRange;
	std::optional<int> MovedLandingDelay;
	// The frames before the jump of a Chronosphere, and after it.
	std::optional<int> SpherePreDelay;
	std::optional<int> SphereDelay;
};


// The [General] keys for types that do not set their own value.
struct UnitGeneralDefaults
{
	template<class SELF, class VISIT>
	static void Each(SELF && self, VISIT && visit)
	{
		visit("ParadropDelay", self.ParadropDelay);
		visit("ParadropEndDelay", self.ParadropEndDelay);
		visit("ParadropMission", self.ParadropMission);
		visit("AIParadropMission", self.AIParadropMission);
		visit("AircraftFiringForceScatter", self.IsAircraftScatteringTarget);
		visit("AircraftSpawnFromEdge", self.SpawnEdge);
		visit("AircraftRetreatToEdge", self.RetreatEdge);
		visit("Sinkable", self.IsSinkable);
		visit("SinkSpeed", self.SinkSpeed);
		visit("Sinkable.SquidGrab", self.IsSunkBySquid);
		visit("SubterraneanHeight", self.TunnelHeight);
		visit("SubterraneanSpeed", self.TunnelSpeed);
		visit("CrushSlowdownMultiplier", self.CrushSlowdown);
		visit("SkipCrushSlowdown", self.IsSkippingCrushSlowdown);
		visit("HoverDrownable", self.IsHoverDrownable);
		visit("DamagedSpeed", self.DamagedSpeed);
		visit("ProneSpeed.Crawls", self.CrawlSpeed);
		visit("ProneSpeed.NoCrawls", self.DuckedSpeed);
		visit("InfantryAutoDeploy", self.IsAutoDeployingInfantry);
		visit("Parasite.AllowWaterExit", self.IsLeavingVictimOnWater);
		visit("NoTurret.TrackTarget", self.IsTrackingTarget);
		visit("UnitPowerDrain", self.IsUnitPowerCounted);
		visit("Explodes.DuringBuildup", self.IsExplodingInBuildup);
		visit("DestroyAnim.Random", self.IsDestroyAnimRandom);
		visit("HarvesterDumpAmount", self.DumpAmount);
		visit("JumpjetClimbPredictHeight", self.IsClimbPredicted);
		visit("JumpjetClimbWithoutCutOut", self.IsClimbWithoutStop);
		visit("JumpjetClimbIgnoreBuilding", self.IsClimbIgnoringBuildings);
		visit("ChronoSpherePreDelay", self.SpherePreDelay);
		visit("ChronoSphereDelay", self.SphereDelay);
		visit("TypeSelectUseIFVMode", self.IsSelectByGunnerMode);
	}

	int ParadropDelay = 5;
	int ParadropEndDelay = 5;
	KeyTable::Mission ParadropMission;
	KeyTable::Mission AIParadropMission;
	bool IsAircraftScatteringTarget = true;
	KeyTable::Choice<PLANE_EDGE_NAMES> SpawnEdge;
	KeyTable::Choice<PLANE_EDGE_NAMES> RetreatEdge;

	std::optional<bool> IsSinkable;
	int SinkSpeed = 5;
	bool IsSunkBySquid = true;
	int TunnelHeight = -256;
	KeyTable::Speed TunnelSpeed;
	std::optional<double> CrushSlowdown;
	bool IsSkippingCrushSlowdown = false;
	bool IsHoverDrownable = true;
	double DamagedSpeed = 0.75;
	// The pace of a prone soldier that crawls, and of one that runs ducked. Not set, a third slower and half as fast again.
	std::optional<double> CrawlSpeed;
	std::optional<double> DuckedSpeed;
	bool IsAutoDeployingInfantry = false;
	std::optional<bool> IsLeavingVictimOnWater;
	bool IsTrackingTarget = false;

	bool IsUnitPowerCounted = false;
	bool IsExplodingInBuildup = true;
	bool IsDestroyAnimRandom = true;
	double DumpAmount = 0.0;
	// A jumpjet climbs for what is up to five cells ahead, never stops to climb, or takes no notice of structures.
	bool IsClimbPredicted = false;
	bool IsClimbWithoutStop = false;
	bool IsClimbIgnoringBuildings = false;
	int SpherePreDelay = 60;
	int SphereDelay = 0;
	// Selecting all of a type takes only the Gunner vehicles that have the same weapon.
	bool IsSelectByGunnerMode = false;
};


// The [GlobalControls] keys: the kinds of factory of which a computer player works only one at a time.
struct UnitControlDefaults
{
	template<class SELF, class VISIT>
	static void Each(SELF && self, VISIT && visit)
	{
		visit("ForbidParallelAIQueues.Infantry", self.IsInfantryBuiltAlone);
		visit("ForbidParallelAIQueues.Vehicle", self.IsVehicleBuiltAlone);
		visit("ForbidParallelAIQueues.Navy", self.IsShipBuiltAlone);
		visit("ForbidParallelAIQueues.Aircraft", self.IsAircraftBuiltAlone);
		visit("ForbidParallelAIQueues.Building", self.IsBuildingBuiltAlone);
	}

	bool IsInfantryBuiltAlone = false;
	bool IsVehicleBuiltAlone = false;
	bool IsShipBuiltAlone = false;
	bool IsAircraftBuiltAlone = false;
	bool IsBuildingBuiltAlone = false;
};


// The [JumpjetControls] keys.
struct UnitJumpjetDefaults
{
	template<class SELF, class VISIT>
	static void Each(SELF && self, VISIT && visit)
	{
		visit("RotateOnCrash", self.IsSpinningInCrash);
	}

	bool IsSpinningInCrash = true;
};


// The [CombatDamage] keys for types that do not set their own value.
struct UnitCombatDefaults
{
	template<class SELF, class VISIT>
	static void Each(SELF && self, VISIT && visit)
	{
		visit("FallingDownDamage", self.FallDamage);
		visit("FallingDownDamage.AllowEMP", self.IsFallDamageUnderEMP);
	}

	double FallDamage = 1.0;
	bool IsFallDamageUnderEMP = true;
};


// The [AudioVisual] keys for types that do not set their own value.
struct UnitVisualDefaults
{
	template<class SELF, class VISIT>
	static void Each(SELF && self, VISIT && visit)
	{
		visit("DefaultLandingAnim", self.LandingAnim);
		visit("DefaultLandingAnim.Dropship", self.DropshipLandingAnim);
		visit("DefaultLandingAnim.Carryall", self.CarryallLandingAnim);
		visit("FlyNoWobbles", self.IsFlyingSteady);
		visit("RevealHouses", self.RevealHouses);
	}

	AnimTypeClass const * LandingAnim = nullptr;
	KeyTable::Named<AnimTypeClass> DropshipLandingAnim;
	KeyTable::Named<AnimTypeClass> CarryallLandingAnim;
	std::optional<bool> IsFlyingSteady;
	KeyTable::MaybeHouses RevealHouses;
};


struct UnitKeys
{
	void Read(CCINIClass const & ini, char const * section, char const * art_section);
	void Compute_CRC(CRCEngine & crc) const;

	template<class S>
	void Serialize(S & stream)
	{
		KeyTable::Serialize(Plane, stream);
		stream.Serialize(Pod.IsSet);
		KeyTable::Serialize(Pod, stream);
		KeyTable::Serialize(Motion, stream);
		KeyTable::Serialize(Deploy, stream);
		KeyTable::Serialize(Armament, stream);
		stream.Serialize(Armament.Voices);
		stream.Serialize(Armament.EliteVoices);
		KeyTable::Serialize(Service, stream);
		KeyTable::Serialize(Teleport, stream);
	}

	PlaneKeys Plane;
	DropPodKeys Pod;
	MotionKeys Motion;
	DeployKeys Deploy;
	ArmamentKeys Armament;
	ServiceKeys Service;
	TeleportKeys Teleport;
};


struct UnitDefaults
{
	void Read(CCINIClass const & ini);

	template<class S>
	void Serialize(S & stream)
	{
		KeyTable::Serialize(General, stream);
		KeyTable::Serialize(Combat, stream);
		KeyTable::Serialize(Visual, stream);
		KeyTable::Serialize(Control, stream);
		KeyTable::Serialize(Jumpjet, stream);
	}

	UnitGeneralDefaults General;
	UnitCombatDefaults Combat;
	UnitVisualDefaults Visual;
	UnitControlDefaults Control;
	UnitJumpjetDefaults Jumpjet;
};


// What the keys above have to remember of one object.
struct UnitState
{
	template<class S>
	void Serialize(S & stream)
	{
		stream.Serialize(IsHoverDown);
		stream.Serialize(IsTargetKept);
		stream.Serialize(IsHeldByChronosphere);
	}

	// It falls because its hover engine stopped over water.
	bool IsHoverDown = false;
	// It fires at its old target on the way to somewhere else (KeepTargetOnMove).
	bool IsTargetKept = false;
	// It has landed from a Chronosphere and waits for ChronoSphereDelay to end.
	bool IsHeldByChronosphere = false;
};
