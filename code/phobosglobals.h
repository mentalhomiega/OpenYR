/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include <climits>
#include <optional>
#include <string>
#include <vector>

class CCINIClass;
class SaveStreamClass;


/*
 * The [General], [AI] and [AudioVisual] keys that Phobos adds for superweapons and structures. Every default keeps the
 * game as it is without the key.
 */
struct PhobosGlobalKeys
{
	void Read(CCINIClass const & ini);
	void Serialize(SaveStreamClass & stream);

	// The values of the keys that Phobos rules change even when they are not set.
	bool Is_Ready_Moving_Checked(void) const;
	bool Is_Missile_Sent_To_Cell(void) const;

	// The frames between the computer player's looks for a superweapon to fire, 0 and below for every frame. INT_MIN
	// keeps the look with its other decisions.
	int AISuperWeaponDelay = INT_MIN;

	// BunkerStateUpdateDelay: the frames between the steps in which a tank bunker takes a vehicle in.
	int BunkerStateUpdateDelay = 15;

	// [AI]: how a computer player handles more than one construction yard, and where it puts walls.
	bool IsAIAutoDeployMCV = true;
	bool IsAISetBaseCenter = true;
	bool IsAIBiasSpawnCell = false;
	bool IsAIForbidConYard = false;
	bool IsAINodeWallsOnly = false;
	bool IsAICleanWallNode = false;

	// [AudioVisual] NoAlphaImageOnBuildup: a structure shows its AlphaImage only once it is built.
	bool IsNoAlphaImageOnBuildup = false;

	// BuildingGuardRetryDelay: the frames between two looks of an armed structure for a target, one number or a range.
	std::vector<int> BuildingGuardRetryDelay;

	// BuildingStartFacing: the facing of a placed structure's turret, when a rule sets it.
	std::optional<int> BuildingStartFacing;
	bool IsBuildingStartFacingRandom = false;

	// BuildingRadioLink.SyncOwner: does what docks with a structure change hands with it?
	bool IsSyncLinkedOwner = true;

	// NoQueueUpToEnter.Buildings and NoQueueUpToUnload.Buildings: NoQueueUpToEnter and NoQueueUpToUnload for structures.
	// Unset, each takes the key without .Buildings.
	std::optional<bool> NoQueueUpToEnterBuildings;
	std::optional<bool> NoQueueUpToUnloadBuildings;

	// SkirmishUnlimitedColors: a launch file's color index counts the entries of [Colors].
	bool IsUnlimitedColors = false;

	// BuildingWaypoints: planning mode takes attack orders for structures.
	bool IsBuildingWaypoints = false;

	// AIAirTargetingFix: a search of the whole map finds the aircraft and jumpjets that are in the air.
	bool IsAIAirTargetingFixed = false;
	// FallingDownTargetingFix: a weapon for air targets alone finds what is falling, paratroopers for one.
	bool IsFallingTargetingFixed = false;
	// BalloonHoverPathingFix: the ground does not stop a BalloonHover unit in the air.
	bool IsBalloonHoverPathingFixed = false;
	// ReadyToNextMission.MovingCheck: does a player's unit end its move before it takes up the next order? Unset, it
	// does except in Phobos rules.
	std::optional<bool> ReadyMovingCheck;
	// [CombatDamage] MissileSpawnAttackCell: a launched missile flies at the cell of a target that is no structure. Unset,
	// it does in Phobos rules only.
	std::optional<bool> MissileSpawnAttackCell;

	// [AI] EnablePowerSurplus: a computer player builds power until it has PowerSurplus to spare, which
	// PowerSurplus.ScaleToDrainAmount multiplies by its drain divided by this number.
	bool IsPowerSurplusEnabled = false;
	int PowerSurplusScale = 0;

	// [AudioVisual] TimerBlinkColorScheme: the color scheme a timer that has run out blinks in.
	std::string TimerBlinkScheme;

	// [AudioVisual] AircraftDockingDir.DefaultToPoseDir: does a docked aircraft turn to PoseDir? Unset, it turns as its dock.
	std::optional<bool> DockingDefaultToPoseDir;
};
