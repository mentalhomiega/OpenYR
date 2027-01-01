/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-only
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
// Parts adapted from Phobos (https://github.com/Phobos-developers/Phobos), src/Ext/Building and src/Ext/BuildingType, GPL-3.0-only.

#pragma once

#include <climits>
#include <optional>
#include <string>
#include <vector>

#include "phobosrules.h"
#include "point.h"
#include "rtti.hh"
#include "typelist.h"
#include "super.hh"
#include "voc.hh"

class AnimTypeClass;
class BuildingClass;
class BuildingTypeClass;
class CCINIClass;
class Cell;
class CRCEngine;
class FootClass;
class HouseClass;
class SaveStreamClass;
class TechnoClass;
class TechnoTypeClass;
class WeaponTypeClass;


/*
 * The structure keys that Phobos adds, as one structure type reads them. Every default keeps the structure as it is
 * without the key. An optional value that is not set follows the key's [General], [AudioVisual] or [CombatDamage] value.
 */
struct PhobosBuildingKeys
{
	void Read(CCINIClass const & ini, char const * section);
	void Read_Art(CCINIClass const & art, char const * section);
	void Serialize(SaveStreamClass & stream);
	void Compute_CRC(CRCEngine & crc) const;

	// Grinding: which objects the grinder takes, what it plays, and the weapon it fires at itself as it earns. Without
	// Grinding.AllowAllies an ally's objects are treated as before.
	bool IsGrindingAllowOwner = true;
	std::optional<bool> GrindingAllowAllies;
	TypeList<TechnoTypeClass const *> GrindingAllowTypes;
	TypeList<TechnoTypeClass const *> GrindingDisallowTypes;
	bool IsGrindingPlayDieSound = true;
	VocType GrindingSound = VOC_NONE;
	WeaponTypeClass const * GrindingWeapon = nullptr;
	int GrindingWeaponCredits = 0;

	// CanC4.AllowZeroDamage: a CanC4=no structure takes no damage from a hit its armor reduces to nothing, where it takes one point.
	bool IsZeroDamageAllowed = false;
	// UndeploysInto.Sellable: the structure is sold as any other, and packs up only when it is sent somewhere.
	bool IsSoldUndeployed = false;

	// PowerPlantEnhancer: adds to what its owner's listed power plants make, within the range in cells, or anywhere for 0.
	TypeList<BuildingTypeClass const *> EnhancedPlants;
	double EnhancerRange = 0.0;
	int EnhancerAmount = 0;
	float EnhancerFactor = 1.0f;
	int EnhancerMaxCount = -1;
	bool Is_Enhancer(void) const {return(EnhancedPlants.Count() > 0 && (EnhancerAmount != 0 || EnhancerFactor != 1.0f));}

	// How much of the plant's output follows its health, from 0 to 1.
	double PowerDamageFactor = 1.0;

	// Which types a factory plant makes cheaper, and how many plants of this type count. Below zero is no limit.
	TypeList<TechnoTypeClass const *> PlantAllowTypes;
	TypeList<TechnoTypeClass const *> PlantDisallowTypes;
	int PlantMaxCount = -1;
	bool Makes_Cheaper(TechnoTypeClass const * type) const;

	// Cloning.Powered: whether the cloning vats need power to release a copy. Unset keeps them working without.
	std::optional<bool> CloningPowered;
	bool IsExcludedFromFactoryBonus = false;

	// Is there any type with these keys? They spare the searches for such structures in a game without one.
	static bool EnhancersExist;
	static bool ExcludedFactoriesExist;

	// The structure's own garrison and bunker multipliers of [CombatDamage], its bunker sounds of [AudioVisual], and the
	// frames between the steps in which a bunker takes a vehicle in.
	std::optional<double> OccupyDamageMultiplier;
	std::optional<double> OccupyROFMultiplier;
	std::optional<double> BunkerDamageMultiplier;
	std::optional<double> BunkerROFMultiplier;
	VocType BunkerWallsUpSound = VOC_NONE;
	VocType BunkerWallsDownSound = VOC_NONE;
	std::optional<int> BunkerStateUpdateDelay;

	// Units: how a hospital, depot or reloading pad repairs. The rate is in minutes; below zero a pad repairs nothing.
	std::optional<double> UnitsRepairRate;
	std::optional<int> UnitsRepairStep;
	std::optional<double> UnitsRepairPercent;
	std::optional<bool> UnitsUseRepairCost;
	VocType BuildingRepairedSound = VOC_NONE;

	// InitialStrength.Cloning: the share of its strength a soldier has that leaves this cloning vat, or the two ends of a range.
	std::vector<double> CloneStrength;

	// Overpower: the charge that keeps the structure running without power, and the charge that lets it fire its second
	// weapon with power. Without power that takes both. Below zero the charge never does so.
	int OverpowerKeepOnline = 2;
	int OverpowerChargeWeapon = 1;

	// Adjacent: which structures this one may stand near. A disallowed one is no neighbour to build from, and with Prohibit it
	// keeps this structure out of its reach, which ProhibitDistance sets in place of Adjacent.
	TypeList<BuildingTypeClass const *> AdjacentAllowed;
	TypeList<BuildingTypeClass const *> AdjacentDisallowed;
	bool IsAdjacentProhibited = false;
	int AdjacentProhibitDistance = 0;
	bool IsNoBuildAreaOnBuildup = false;

	// PowersUp: the structures this upgrade fits besides the one of PowersUpBuilding, and whose they may be.
	TypeList<BuildingTypeClass const *> UpgradedBuildings;
	unsigned UpgradedOwner = PhobosRules::HOUSE_OWNER;

	// RoofProductionAnim (art): replaces ProductionAnim while a flying unit leaves through the roof. Unset values follow the
	// ProductionAnim keys.
	AnimTypeClass const * RoofAnim = nullptr;
	AnimTypeClass const * RoofAnimDamaged = nullptr;
	AnimTypeClass const * RoofAnimGarrisoned = nullptr;
	std::optional<int> RoofAnimX;
	std::optional<int> RoofAnimY;
	std::optional<int> RoofAnimYSort;
	std::optional<int> RoofAnimZAdjust;
	std::optional<bool> RoofAnimPowered;
	std::optional<bool> RoofAnimPoweredLight;
	std::optional<bool> RoofAnimPoweredEffect;
	std::optional<bool> RoofAnimPoweredSpecial;
	bool Has_Roof_Anim(void) const;

	// TurretAnim: how many frames the turret animation has for each facing, and the game frames each one shows.
	PhobosRules::TurretFramesType TurretFrames;

	bool IsRefineryNormalActiveAnim = false;	// Refinery.UseNormalActiveAnim (art)
	bool IsZShapeMovedOnBuildup = false;		// ZShapePointMove.OnBuildup (art)
	bool IsAnimDelayedBurst = true;			// Does every shot of a burst wait for the animation of IsAnimDelayedFire? (art)
	int SellBuildupLength = 23;					// The buildup frames a structure that can undeploy plays as it is sold.
	std::optional<bool> NoAlphaImageOnBuildup;
	bool IsDamageSoundDisabled = false;

	// BarracksExitCell: the cell, from the structure's own, that soldiers leave by.
	std::optional<TPoint2D<int>> BarracksExitCell;

	// AircraftDockingDir: the facing of an aircraft on each dock, 0 to 255, or -1 for a dock without one.
	std::vector<int> DockingDirs;
	std::optional<bool> DockingDefaultToPoseDir;
	int Docking_Dir(int dock) const;

	std::optional<bool> IsConsideredVehicle;	// ConsideredVehicle
	bool IsDestroyableObstacle = false;
	std::optional<bool> SyncLinkedOwner;		// BuildingRadioLink.SyncOwner
	std::optional<int> RevealToAllRadius;
	std::optional<int> DeployFireDelay;
	std::vector<int> GuardRetryDelay;			// One number of frames, or the lowest and the highest.

	// StartFacing: the facing, from 0 to 255, that the turret has once the structure is placed.
	std::optional<int> StartFacing;
	std::optional<bool> StartFacingRandom;

	// SpyEffect: the superweapons that an infiltration fires at the structure, for its owner and for the spy's house.
	SuperWeaponType SpyVictimSuperWeapon = SUPER_NONE;
	SuperWeaponType SpyInfiltratorSuperWeapon = SUPER_NONE;
};


// What a power plant of the house makes with the enhancers that reach it. Output and bonus are kept apart, since the
// plant's damage lowers the first alone.
struct PlantPowerType
{
	int Output;
	int Bonus;
};
PlantPowerType Enhanced_Power(BuildingTypeClass const & type, int output, BuildingClass const & plant);

// The house's working factories that count for no MultipleFactory bonus.
int Factories_Without_Bonus(HouseClass const & house, RTTIType product, bool naval);

// What one repair step by the structure gives and costs, in place of the object's own step and cost.
struct RepairStepType
{
	int Step;
	int Cost;
};
RepairStepType Repair_Step_By(BuildingClass const & building, TechnoClass const & object, int step, int cost);

// The multiplier of the bunker that holds the object, which its type sets or else the rules.
double Bunker_Multiplier(TechnoClass const & bunkered, std::optional<double> PhobosBuildingKeys::* key, double fallback);

// Can the placed structure stand beside this one by the Adjacent.* keys of its type and the other's NoBuildAreaOnBuildup?
bool Serves_As_Neighbour(BuildingTypeClass const & type, BuildingClass const & neighbour, HouseClass const & house);

// Is one of the house's Adjacent.Disallowed structures too near to the spot for a type with Adjacent.Disallowed.Prohibit?
bool Is_Kept_Away(BuildingTypeClass const & type, Cell const & cell, HouseClass const & house);

// Tells the pathfinder that an IsDestroyableObstacle structure now stands on its cells, or has left them.
void Update_Obstacle(BuildingClass const & obstacle, bool gone);

// Does the grinder take the object, by its Grinding.* keys? An ally's object is refused only by Grinding.AllowAllies=no.
bool Grinder_Takes(BuildingClass const & grinder, FootClass const & object);

// Does a soldier's pointer over the grinder offer to send it in? An ally's grinder offers it with Grinding.AllowAllies=yes.
bool Offers_To_Grind(BuildingClass const & grinder, FootClass const & object);

// Plays the grinder's sound for what it has just ground up, and fires Grinding.Weapon once the refunds add up to
// Grinding.Weapon.RequiredCredits and the weapon has reloaded. Returns whether the grinder has a sound of its own.
bool After_Grinding(BuildingClass & grinder, FootClass const & object, int refund);


// Gives a soldier that leaves a cloning vat the health of InitialStrength.Cloning.
void Weaken_Clone(BuildingClass const & vat, TechnoClass & clone);


/*
 * What a structure on the map remembers for these keys.
 */
struct PhobosBuildingState
{
	void Serialize(SaveStreamClass & stream);

	// Grinding.Weapon: what the grinder earned since its last shot, and the frame of that shot.
	int GrindingCredits = 0;
	int GrindingShotFrame = INT_MIN / 2;

	// Units.RepairRate: the frame on which a reloading pad next repairs what stands on it.
	int PadRepairFrame = 0;

	// TurretAnim: how far the turret's idle or firing frames have run.
	PhobosRules::TurretAnimType TurretAnim;

	// StartFacing: the facing drawn for this structure or given by its map, or -1.
	int StartFacing = -1;
};
