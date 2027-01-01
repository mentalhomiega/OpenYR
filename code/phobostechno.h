/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-only
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
// Parts adapted from Phobos (https://github.com/Phobos-developers/Phobos), src/Ext/Techno and src/Ext/TechnoType, GPL-3.0-only.

#pragma once

#include <array>
#include <climits>
#include <optional>
#include <string>
#include <vector>

#include "_rtti.h"
#include "burstmountings.h"
#include "phobosrules.h"
#include "point.h"
#include "typelist.h"
#include "voc.hh"

class AircraftClass;
class AircraftTypeClass;
class AnimTypeClass;
class BuildingTypeClass;
class AircraftClass;
class CCINIClass;
class CRCEngine;
class Coord;
class SaveStreamClass;
class TechnoClass;
class CellClass;
class ObjectClass;
class OverlayTypeClass;
class ParticleSystemTypeClass;
class TechnoTypeClass;
class WarheadTypeClass;
class WeaponTypeClass;
class FootClass;
class HouseClass;


/*
 * The keys that Phobos adds for the objects of every kind, as one type reads them. Every default keeps the object as it is
 * without the key. An optional value that is not set follows the same key of the global sections, in PhobosTechnoGlobals.
 */
enum CurtainEffect {CURTAIN_KILLS, CURTAIN_PROTECTS, CURTAIN_PASSES};


// The TiberiumEater keys. A delay below zero turns them off.
struct OreEaterKeys
{
	int Delay = -1;
	// Cells forward of and beside the object. Without any it eats where it stands.
	std::vector<TPoint2D<int>> Cells;
	double Multiplier = 1.0;
	// The most that is eaten of a cell at once, or zero for all of it.
	int AmountPerCell = 0;
	bool IsShown = true;
	unsigned ShownHouses = PhobosRules::HOUSE_ALL;
	TPoint2D<int> ShownOffset = TPoint2D<int>(0, 0);
	TypeList<AnimTypeClass const *> Anims;
	std::array<TypeList<AnimTypeClass const *>, 4> KindAnims;
	bool IsAnimMoving = true;
	bool IsWorkingUnderEMP = false;

	void Read(CCINIClass const & ini, char const * section);
};


// Rates and speed flags of the soldiers' sequences in the order of DoType, -1 for none. Empty when no key is set.
struct SequenceRateKeys
{
	std::vector<int> Rates;
	std::vector<int> SpeedFlags;

	void Read(CCINIClass const & ini, char const * section, char const * prefix, char const * rate_suffix, char const * speed_suffix);
	int Rate(int sequence, int fallback) const {return(Rates.empty() || Rates[sequence] < 0 ? fallback : Rates[sequence]);}
	bool Follows_Speed(int sequence, bool fallback) const {return(SpeedFlags.empty() || SpeedFlags[sequence] < 0 ? fallback : SpeedFlags[sequence] != 0);}
};


struct PhobosTechnoKeys
{
	// A type that a key names is of the kind of the object itself.
	void Read(CCINIClass const & ini, char const * section, RTTIType kind);
	void Serialize(SaveStreamClass & stream);
	void Compute_CRC(CRCEngine & crc) const;

	// Spawner: how a carrier sends out its aircraft or missiles and takes them back.
	bool IsSpawnerRangeLimited = false;
	int SpawnerExtraRange = 0;
	std::optional<int> SpawnerDelay;
	std::optional<bool> SpawnerAttacksAtOnce;
	std::optional<bool> SpawnerUsesTurretFacing;
	std::optional<int> SpawnerRecycleRange;
	TypeList<AnimTypeClass const *> SpawnerRecycleAnims;
	TPoint3D<int> SpawnerRecyclePoint = TPoint3D<int>(0, 0, 0);
	std::optional<bool> SpawnerRecyclesOnTurret;

	// InitialSpawnsNumber and Spawns.Queue: how many spawns a new carrier has, and the type of each in place of Spawns.
	std::optional<int> InitialSpawns;
	TypeList<AircraftTypeClass const *> SpawnQueue;

	// Ammo.AutoConvert and Convert.Health: the type the object changes into while its ammunition or the share of its health it
	// has left is between two limits. An amount below zero is no limit.
	int AmmoConvertMinimum = -1;
	int AmmoConvertMaximum = -1;
	TechnoTypeClass const * AmmoConvertType = nullptr;
	double HealthConvertAbove = -1.0;
	double HealthConvertBelow = -1.0;
	TechnoTypeClass const * HealthConvertType = nullptr;

	// Convert.HumanToComputer and .ComputerToHuman: the type the object changes into as it goes from one kind of player to the other.
	TechnoTypeClass const * ComputerOwnedType = nullptr;
	TechnoTypeClass const * HumanOwnedType = nullptr;

	// Convert.Deploy and Convert.Undeploy of a soldier: the type it changes into at the end of that sequence.
	TechnoTypeClass const * SoldierDeployType = nullptr;
	TechnoTypeClass const * SoldierUndeployType = nullptr;

	// Convert.ResetMindControl: does a change of type bring the number of units the object controls to what its new weapons allow?
	std::optional<bool> ConvertResetsMindControl;

	// Passengers.SyncOwner: the passengers go to the new owner of their transport, and with RevertOnExit back to their own as they leave.
	std::optional<bool> PassengersFollowOwner;
	std::optional<bool> PassengersRevertOwner;
	// AutoDeath.OnOwnerChange.IgnoreRevertOnExit: does that way back not count as a change of owner?
	std::optional<bool> AutoDeathSparesRevert;

	// IronCurtain.KeptOnDeploy and ForceShield.KeptOnDeploy: does the protection stay as a vehicle deploys into a structure, or back?
	std::optional<bool> KeepsIronCurtain;
	std::optional<bool> KeepsForceShield;

	// OpenTopped and OpenTransport: when the passengers of an open transport fire. An unset DecloakToFire leaves a cloaked
	// transport cloaked and the passenger's own cloak to decide.
	std::optional<bool> PassengersFireWhenDeactivated;
	std::optional<bool> PassengersFireWhenHeld;
	std::optional<bool> PassengersShareTarget;
	std::optional<bool> PassengersDecloakTransport;
	std::optional<bool> PassengersFireOnTheMove;
	std::optional<bool> PassengersMoveByDestination;
	std::optional<bool> FiresFromMovingTransport;

	// DriverKilled: what becomes of the passengers of a vehicle that loses its driver. Otherwise they climb out.
	std::optional<bool> DriverlessKeepsPassengers;
	std::optional<bool> DriverlessKillsPassengers;

	// AutoTargetOwnPosition: the object takes its own cell for its target, or itself with .Self, instead of looking for one.
	bool IsTargetingOwnPosition = false;
	bool IsTargetingItself = false;

	// ExtraThreat: what a target gains for being able to hurt this object, for being in range, and by its distance, by the angle
	// the turret has to turn and by its distance from the last target.
	std::optional<double> ExtraThreatOfDanger;
	std::optional<double> ExtraThreatInRange;
	std::optional<double> ExtraThreatByDistance;
	std::optional<double> ExtraThreatByFacing;
	std::optional<double> ExtraThreatByLastTarget;
	// AlwaysConsideredThreat: this object counts as one that can hurt others.
	bool IsAlwaysDangerous = false;

	// The frames between two looks for a target, outside an attack-move.
	std::optional<int> ComputerTargetingDelay;
	std::optional<int> HumanTargetingDelay;
	std::optional<int> ComputerAreaTargetingDelay;
	std::optional<int> HumanAreaTargetingDelay;
	// DistributeTargetingFrame: do new objects start to look at different frames?
	std::optional<bool> SpreadsTargeting;

	// AreaGuardRange and MaxGuardRange, in leptons: the reach on area guard, and the most that twice the reach can be.
	std::optional<int> AreaGuardRange;
	int MaxGuardRange = DEFAULT_MAX_GUARD_RANGE;
	static constexpr int DEFAULT_MAX_GUARD_RANGE = 4096;

	// TargetZoneScanType: the targets that count by the zone of the map they are in.
	enum ZoneScanType : int {
		ZONE_SCAN_SAME,
		ZONE_SCAN_ANY,
		ZONE_SCAN_IN_RANGE
	};
	ZoneScanType ZoneScan = ZONE_SCAN_SAME;

	// Which of two weapons fires: at walls by what their warheads do to them, and with NoSecondaryWeaponFallback the second one
	// only when the first has no ammunition, or at aircraft with .AllowAA.
	std::optional<bool> SelectsWeaponForWalls;
	bool IsSecondWeaponHeldBack = false;
	bool IsSecondWeaponFreeForAir = false;

	// RateDown: the frames before a gattling weapon slows down, whether it stops as its target is lost or another one is chosen,
	// and the rate that replaces RateDown with no more than this much ammunition left.
	int GattlingRateDownDelay = 0;
	bool IsGattlingResetWithTarget = false;
	int GattlingCoverValue = 0;
	int GattlingCoverAmmo = INT_MIN; // never, unless set: a vehicle a team brings by chronoshift has -2 rounds

	// RecountBurst: does a change of weapon within a burst start a new burst, after the delay of the shots that were fired?
	std::optional<bool> RecountsBurst;

	// NoRearm and NoReload: what stands still under an EMP and while the object is being warped out.
	std::optional<bool> StopsRearmUnderEMP;
	std::optional<bool> StopsRearmWarped;
	std::optional<bool> StopsReloadUnderEMP;
	std::optional<bool> StopsReloadWarped;
	// ReloadInTransport: a passenger with ammunition reloads in its transport.
	std::optional<bool> ReloadsInTransport;

	// The RELOAD, EMPTY_RELOAD and RANGE abilities multiply the delays and the range by these.
	std::optional<double> VeteranReload;
	std::optional<double> VeteranEmptyReload;
	std::optional<double> VeteranRange;

	// Ammo.Shared: the passengers of an open transport load from its ammunition, those of its group when it has one.
	bool IsAmmoShared = false;
	int AmmoSharedGroup = -1;

	// Overload: the values of a mind controller for the rules' OverloadCount and its companions.
	TypeList<int> OverloadCount;
	TypeList<int> OverloadDamage;
	TypeList<int> OverloadFrames;
	VocType OverloadDeathSound = VOC_NONE;
	ParticleSystemTypeClass const * OverloadSparks = nullptr;
	std::optional<int> OverloadSparkCount;

	// Promote, Cloak and Decloak: the animations of a promotion and of a change of cloak, one of each list at random.
	TypeList<AnimTypeClass const *> VeteranAnims;
	TypeList<AnimTypeClass const *> EliteAnims;
	TypeList<AnimTypeClass const *> CloakAnims;
	TypeList<AnimTypeClass const *> DecloakAnims;
	std::optional<bool> CloakKicksParasite;

	// EVA.Sold, SellSound and VoiceCreated. An empty line and VOC_NONE leave the rules' own.
	std::string EvaSold;
	VocType SellSound = VOC_NONE;
	VocType CreatedVoice = VOC_NONE;

	// SelfHealGainType: the structures that mend the object. Otherwise infantry and organic vehicles are mended by those for
	// infantry, other vehicles by those for vehicles, and nothing else is.
	enum HealingType {HEALING_BY_KIND, HEALING_NONE, HEALING_INFANTRY, HEALING_UNITS};
	HealingType Healing = HEALING_BY_KIND;

	// IronCurtain and ForceShield on a soldier or an organic vehicle: the effect, and the warhead that kills it.
	std::optional<CurtainEffect> IronCurtainEffect;
	std::optional<CurtainEffect> ForceShieldEffect;
	WarheadTypeClass const * IronCurtainWarhead = nullptr;
	WarheadTypeClass const * ForceShieldWarhead = nullptr;

	// WarpOutWeapon, WarpInWeapon and WarpInMinRangeWeapon: what goes off where a teleporting object leaves and lands.
	WeaponTypeClass const * WarpOutWeapon = nullptr;
	WeaponTypeClass const * WarpInWeapon = nullptr;
	WeaponTypeClass const * WarpInNearWeapon = nullptr;
	bool IsWarpDamageDistance = false;

	// Image.ConditionYellow and Image.ConditionRed: the types whose images a damaged aircraft is drawn with.
	TechnoTypeClass const * YellowImage = nullptr;
	TechnoTypeClass const * RedImage = nullptr;

	// TiberiumEater: the ore under the object becomes credits.
	OreEaterKeys OreEater;

	// From the art section of a soldier: the mountings while it is prone or deployed, and the rates of its sequences.
	std::optional<TPoint3D<int>> PronePrimaryFLH;
	std::optional<TPoint3D<int>> ProneSecondaryFLH;
	std::optional<TPoint3D<int>> DeployedPrimaryFLH;
	std::optional<TPoint3D<int>> DeployedSecondaryFLH;
	BurstMountings ProneBurstFLH;
	BurstMountings DeployedBurstFLH;
	SequenceRateKeys SequenceRates;

	// RadarJam: whose radars the object jams, as PhobosRules::AffectedHouse flags, which types and which not.
	std::optional<unsigned> RadarJamHouses;
	std::optional<int> RadarJamDelay;
	TypeList<BuildingTypeClass const *> RadarJamTypes;
	TypeList<BuildingTypeClass const *> RadarJamSpares;

	// BuildLimitGroup: the types that share a limit for this type, the limit of their sum or of each, and what one of this
	// type counts. The extra types raise the limits.
	TypeList<TechnoTypeClass const *> BuildGroupTypes;
	std::vector<int> BuildGroupLimits;
	int BuildGroupFactor = 1;
	std::optional<bool> IsBuildGroupAnyMatch;
	std::optional<bool> IsBuildGroupQueueMatch;
	TypeList<TechnoTypeClass const *> BuildGroupExtraTypes;
	std::vector<int> BuildGroupExtraLimits;
	std::vector<int> BuildGroupExtraCounts;
	int BuildGroupExtraMaximum = 0;
	// Whether any type of the rules has such a group.
	static bool BuildGroupsExist;

	bool IsIgnoredForBaseCenter = false;
	// DropCrate: the powerup (CrateType) of the crate that a destroyed object leaves, or -1.
	int DropCrate = -1;
	std::optional<bool> MovesLikeDisguise;

	// The deploy order for a selection of several objects.
	bool IsLowDeployPriority = false;
	bool IsHighDeployPriority = false;
	TypeList<TechnoTypeClass const *> DeployForbidTypes;

	template<class KEYS, class VISITOR>
	static void Visit(KEYS & keys, VISITOR && visit);
};


/*
 * The same keys in [General], [AI], [AudioVisual] and [CombatDamage], which apply to the types that leave them out.
 */
struct PhobosTechnoGlobals
{
	void Read(CCINIClass const & ini);
	void Serialize(SaveStreamClass & stream);

	bool IsSpawnerAttackingAtOnce = false;
	bool IsSpawnerUsingTurretFacing = false;
	int SpawnerRecycleRange = -1;
	bool IsSpawnerRecyclingOnTurret = false;

	// AutoTarget.NoThreatBuildings and AutoTargetAI.NoThreatBuildings: whether the units of a player and of a computer
	// player pick structures on their own that cannot hurt them.
	bool IsAcquiringHarmless = false;
	bool IsComputerAcquiringHarmless = true;

	bool IsConvertResettingMindControl = false;
	bool IsPassengersFollowingOwner = false;
	bool IsPassengersRevertingOwner = true;
	bool IsAutoDeathSparingRevert = false;
	bool IsIronCurtainKept = false;
	bool IsForceShieldKept = false;

	bool IsPassengerFiringWhenDeactivated = true;
	bool IsPassengerFiringWhenHeld = true;
	bool IsPassengerSharingTarget = true;
	std::optional<bool> PassengersDecloakTransport;
	std::optional<bool> PassengersFireOnTheMove;
	bool IsPassengerMovingByDestination = false;
	std::optional<bool> FiresFromMovingTransport;
	bool IsDriverlessKeepingPassengers = false;
	bool IsDriverlessKillingPassengers = false;

	double ExtraThreatOfDanger = 0.0;
	double ExtraThreatInRange = 0.0;
	double ExtraThreatByDistance = 0.0;
	double ExtraThreatByFacing = 0.0;
	double ExtraThreatByLastTarget = 0.0;
	std::optional<int> ComputerTargetingDelay;
	std::optional<int> HumanTargetingDelay;
	std::optional<int> ComputerAreaTargetingDelay;
	std::optional<int> HumanAreaTargetingDelay;
	bool IsSpreadingTargeting = false;
	bool IsSpreadingComputerTargetingOnly = true;
	// DisableOveroptimizationInTargeting: a search goes on to its full range when it has found a target nearby.
	bool IsSearchingFullRange = false;

	bool IsSelectingWeaponForWalls = false;
	bool IsRecountingBurst = false;
	bool IsRearmStoppedUnderEMP = false;
	bool IsRearmStoppedWarped = false;
	bool IsReloadStoppedUnderEMP = false;
	bool IsReloadStoppedWarped = false;
	bool IsReloadingInTransport = false;
	double VeteranReload = 1.0;
	std::optional<double> VeteranEmptyReload;
	double VeteranRange = 1.0;
	int OverloadSparkCount = 5;
	// BerzerkTargeting: the houses a berserk object can fire at, as PhobosRules::AffectedHouse flags.
	unsigned BerserkTargetHouses = PhobosRules::HOUSE_ALL;

	TypeList<AnimTypeClass const *> VeteranAnims;
	TypeList<AnimTypeClass const *> EliteAnims;
	TypeList<AnimTypeClass const *> CloakAnims;
	TypeList<AnimTypeClass const *> DecloakAnims;
	std::optional<bool> IsCloakKickingParasite;
	// IsVoiceCreatedGlobal: VoiceCreated takes the place of the announcer's line.
	bool IsCreatedVoiceGlobal = false;
	unsigned RadarJamHouses = PhobosRules::HOUSE_ENEMIES;
	std::optional<int> RadarJamDelay;
	bool IsMovingLikeDisguise = false;

	bool IsBuildGroupAnyMatch = false;
	bool IsBuildGroupQueueMatch = false;

	CurtainEffect IronCurtainEffect = CURTAIN_KILLS;
	CurtainEffect ForceShieldEffect = CURTAIN_KILLS;
	WarheadTypeClass const * IronCurtainWarhead = nullptr;
	WarheadTypeClass const * ForceShieldWarhead = nullptr;
	SequenceRateKeys SequenceRates;

	// The caps of the healing points of InfantryGainSelfHeal and UnitsGainSelfHeal, and the houses that share in them.
	std::optional<int> InfantryHealingCap;
	std::optional<int> UnitHealingCap;
	bool IsPassiveHouseHealing = true;
	bool IsHealingFromPlayerControl = false;
	bool IsHealingFromAllies = false;
	// The frames of pips.shp for the structures for infantry and for vehicles, and where they are drawn.
	TPoint2D<int> InfantryHealingPips = TPoint2D<int>(13, 20);
	TPoint2D<int> UnitHealingPips = TPoint2D<int>(13, 20);
	TPoint2D<int> BuildingHealingPips = TPoint2D<int>(13, 20);
	std::optional<TPoint2D<int>> InfantryHealingOffset;
	std::optional<TPoint2D<int>> UnitHealingOffset;
	TPoint2D<int> BuildingHealingOffset = TPoint2D<int>(15, 10);

	template<class KEYS, class VISITOR>
	static void Visit(KEYS & keys, VISITOR && visit);
};


/*
 * What one object remembers for these keys.
 */
struct PhobosTechnoState
{
	void Serialize(SaveStreamClass & stream);

	// The house a passenger returns to as it leaves, while it follows the owner of its transport.
	HouseClass * OwnerAshore = nullptr;
	// Only during the change back to that house.
	bool IsRevertingOwner = false;

	// A soldier changes its type once for each time it deploys or undeploys.
	bool IsDeployConverted = false;
	bool IsUndeployConverted = false;

	// Where the last target was, for ExtraThreatCoefficient.DistanceToLastTarget, and the frames since it was lost.
	bool HasLastTarget = false;
	int LastTargetX = 0;
	int LastTargetY = 0;
	int LastTargetZ = 0;
	int LastTargetAge = 0;

	// DistributeTargetingFrame sets the first look for a target once.
	bool IsTargetingSpread = false;

	// RateDown.Delay: the frames since the gattling weapon stopped, and whether it has begun to slow down.
	int GattlingIdleFrames = 0;
	bool IsGattlingSlowing = false;
	// RateDown.Reset: the target the weapon turns for. Only compared, never followed.
	int GattlingTargetID = -1;

	// TiberiumEater.TransDelay: the frames until the object eats again.
	int OreEaterWait = 0;

	// RecountBurst: the weapon of the burst.
	WeaponTypeClass const * BurstWeapon = nullptr;

	// The game frame the object took its disguise on.
	int DisguiseFrame = 0;
};


// What the Iron Curtain or the force shield does to a soldier or an organic vehicle of the type, and the warhead it kills with.
CurtainEffect Curtain_Effect(TechnoTypeClass const & type, bool is_force_shield);
WarheadTypeClass const * Curtain_Warhead(TechnoTypeClass const & type, bool is_force_shield);

// Sets off the weapon of a teleporting object, as it leaves or after it has landed the distance away in leptons.
void Fire_Warp_Out_Weapon(FootClass & foot);
void Fire_Warp_In_Weapon(FootClass & foot, int distance);

// The type whose image the aircraft is drawn with, by the share of its health it has left.
AircraftTypeClass & Drawn_Aircraft_Type(AircraftClass const & aircraft);

// What an object of any kind does for these keys on every frame.
void Techno_Keys_AI(TechnoClass & object);

// The steps of a change of owner: the change of type just before it, and the passengers just after it.
void Techno_Keys_Owner_Changing(TechnoClass & object, HouseClass const & newowner);
void Techno_Keys_Owner_Changed(TechnoClass & transport);

// Gives a passenger back to the house it had before its transport changed hands.
void Revert_Passenger_Owner(FootClass & passenger, bool by_leaving);

// Brings the mind control of an object that has just changed its type in line with its new weapons, by Convert.ResetMindControl.
void Reset_Converted_Mind_Control(TechnoClass & object, TechnoTypeClass const & old_type);

// Passes the Iron Curtain or the force shield on to what the object deploys into.
void Hand_Over_Protection(TechnoClass const & from, TechnoClass & to);


// Whether a passenger of an open transport has to hold the weapon's fire for what happens to the transport.
bool Open_Transport_Holds_Fire(TechnoClass const & passenger, WeaponTypeClass const * weapon);

// Does the shot of a passenger bring its cloaked transport into the open?
bool Passenger_Decloaks_Transport(TechnoClass const & passenger);

// Do the passengers of the transport take over the target it is given?
bool Passengers_Share_Target(TechnoClass const & transport);

// The weapon the object uses against the wall, or the given one without AllowWeaponSelectAgainstWalls.
WeaponTypeClass const * Weapon_For_Wall(TechnoClass const & object, OverlayTypeClass const & wall, WeaponTypeClass const * otherwise);

// The slot of the weapon the object fires at the wall in the cell, or -1 when the usual selection applies.
int Weapon_Slot_For_Wall(TechnoClass const & object, CellClass const & cell);

// Does NoSecondaryWeaponFallback keep the first weapon for a target that both weapons allow?
bool Keeps_First_Weapon(TechnoClass const & object, WeaponTypeClass const & first, WeaponTypeClass const & second, AbstractClass const * target);

// How much a gattling weapon loses after this many frames without firing, or nothing while RateDown.Delay holds it.
std::optional<int> Gattling_Drop(TechnoClass & object, int frames);

// RecountBurst: the object is about to fire the weapon. True when it has to wait for the rest of a burst of another weapon first.
bool Recount_Burst(TechnoClass & object, WeaponTypeClass const & weapon);

// Gives each passenger with Ammo.Shared one shot from the ammunition of its transport.
void Share_Ammunition(TechnoClass & transport);

// The reload delay and the weapon range of an object whose rank has the ability for it.
// ReloadInTransport: does the type have ammunition that is reloaded in a transport?
bool Reloads_In_Transport(TechnoTypeClass const & type);
int Veteran_Reload_Delay(TechnoClass const & object, int delay, bool is_empty);
int Veteran_Weapon_Range(TechnoClass const & object, int range);


// The ExtraThreat keys: what the target is worth to the object beyond its usual threat.
double Extra_Threat(TechnoClass const & object, ObjectClass & target);

// The frames between two looks for a target, without the random part.
int Targeting_Delay(TechnoClass const & object);

// Delays the first look for a target of an object that is placed on the map (DistributeTargetingFrame).
void Spread_Targeting(TechnoClass & object);

// TargetZoneScanType: may the object pick the target, seen from the map zone it searches?
bool Zone_Allows_Target(TechnoClass const & object, TechnoClass const & target, int zone);

// Ends what passengers that hold their fire on the move do to another object as their transport gets an order to go somewhere.
void Let_Go_Before_Move(FootClass & transport);


// How far from the carrier its target may be under Spawner.LimitRange, in leptons: the longest range among its Spawner
// weapons plus Spawner.ExtraLimitRange, or -1 without the limit.
int Spawner_Range_Limit(TechnoClass const & carrier);

// The point a returning spawn flies to, by Spawner.RecycleCoord, as an offset from the carrier.
Coord Spawner_Recycle_Offset(TechnoClass const & carrier);

// Is the returning spawn close enough to its carrier to be taken in, by Spawner.RecycleRange? Without the key the spawn has to
// be in the carrier's cell and no more than 20 leptons above it.
bool Spawner_Recycles(TechnoClass const & carrier, AircraftClass const & spawn);
