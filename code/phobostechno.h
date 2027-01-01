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

#include <climits>
#include <optional>
#include <vector>

#include "_rtti.h"
#include "phobosrules.h"
#include "point.h"
#include "typelist.h"

class AircraftClass;
class AircraftTypeClass;
class AnimTypeClass;
class CCINIClass;
class CRCEngine;
class Coord;
class SaveStreamClass;
class TechnoClass;
class ObjectClass;
class TechnoTypeClass;
class WeaponTypeClass;
class FootClass;
class HouseClass;


/*
 * The keys that Phobos adds for the objects of every kind, as one type reads them. Every default keeps the object as it is
 * without the key. An optional value that is not set follows the same key of the global sections, in PhobosTechnoGlobals.
 */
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
};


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
