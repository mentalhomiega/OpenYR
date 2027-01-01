/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "phobosglobals.h"

#include "ccini.h"
#include "optionalkeys.h"
#include "phobosgeneral.h"
#include "phobostarget.h"
#include "savestream.h"


void PhobosGlobalKeys::Read(CCINIClass const & ini)
{
	static char const * const GENERAL = "General";

	AISuperWeaponDelay = ini.Get_Int(GENERAL, "AISuperWeaponDelay", AISuperWeaponDelay);
	BunkerStateUpdateDelay = ini.Get_Int(GENERAL, "BunkerStateUpdateDelay", BunkerStateUpdateDelay);
	IsAIAutoDeployMCV = ini.Get_Bool("AI", "AIAutoDeployMCV", IsAIAutoDeployMCV);
	IsAISetBaseCenter = ini.Get_Bool("AI", "AISetBaseCenter", IsAISetBaseCenter);
	IsAIBiasSpawnCell = ini.Get_Bool("AI", "AIBiasSpawnCell", IsAIBiasSpawnCell);
	IsAIForbidConYard = ini.Get_Bool("AI", "AIForbidConYard", IsAIForbidConYard);
	IsAINodeWallsOnly = ini.Get_Bool("AI", "AINodeWallsOnly", IsAINodeWallsOnly);
	IsAICleanWallNode = ini.Get_Bool("AI", "AICleanWallNode", IsAICleanWallNode);
	IsNoAlphaImageOnBuildup = ini.Get_Bool("AudioVisual", "NoAlphaImageOnBuildup", IsNoAlphaImageOnBuildup);
	BuildingGuardRetryDelay = Get_Int_Vector(ini, GENERAL, "BuildingGuardRetryDelay", BuildingGuardRetryDelay);
	if (ini.Is_Present(GENERAL, "BuildingStartFacing")) {
		BuildingStartFacing = ini.Get_Int(GENERAL, "BuildingStartFacing", 0);
	}
	IsBuildingStartFacingRandom = ini.Get_Bool(GENERAL, "BuildingStartFacing.Random", IsBuildingStartFacingRandom);
	IsSyncLinkedOwner = ini.Get_Bool(GENERAL, "BuildingRadioLink.SyncOwner", IsSyncLinkedOwner);
	OptionalKeys::Read(ini, GENERAL, "NoQueueUpToEnter.Buildings", NoQueueUpToEnterBuildings);
	OptionalKeys::Read(ini, GENERAL, "NoQueueUpToUnload.Buildings", NoQueueUpToUnloadBuildings);
	IsUnlimitedColors = ini.Get_Bool(GENERAL, "SkirmishUnlimitedColors", IsUnlimitedColors);
	IsBuildingWaypoints = ini.Get_Bool(GENERAL, "BuildingWaypoints", IsBuildingWaypoints);
	IsAIAirTargetingFixed = ini.Get_Bool(GENERAL, "AIAirTargetingFix", IsAIAirTargetingFixed);
	IsFallingTargetingFixed = ini.Get_Bool(GENERAL, "FallingDownTargetingFix", IsFallingTargetingFixed);
	IsBalloonHoverPathingFixed = ini.Get_Bool(GENERAL, "BalloonHoverPathingFix", IsBalloonHoverPathingFixed);
	OptionalKeys::Read(ini, GENERAL, "ReadyToNextMission.MovingCheck", ReadyMovingCheck);
	OptionalKeys::Read(ini, "CombatDamage", "MissileSpawnAttackCell", MissileSpawnAttackCell);
	IsPowerSurplusEnabled = ini.Get_Bool("AI", "EnablePowerSurplus", IsPowerSurplusEnabled);
	PowerSurplusScale = ini.Get_Int("AI", "PowerSurplus.ScaleToDrainAmount", PowerSurplusScale);
	TimerBlinkScheme = ini.Get_String("AudioVisual", "TimerBlinkColorScheme", TimerBlinkScheme.c_str());
	if (ini.Is_Present("AudioVisual", "AircraftDockingDir.DefaultToPoseDir")) {
		DockingDefaultToPoseDir = ini.Get_Bool("AudioVisual", "AircraftDockingDir.DefaultToPoseDir", true);
	}
}


void PhobosGlobalKeys::Serialize(SaveStreamClass & stream)
{
	stream.Serialize(AISuperWeaponDelay);
	stream.Serialize(BunkerStateUpdateDelay);
	stream.Serialize(IsAIAutoDeployMCV);
	stream.Serialize(IsAISetBaseCenter);
	stream.Serialize(IsAIBiasSpawnCell);
	stream.Serialize(IsAIForbidConYard);
	stream.Serialize(IsAINodeWallsOnly);
	stream.Serialize(IsAICleanWallNode);
	stream.Serialize(IsNoAlphaImageOnBuildup);
	stream.Serialize(BuildingGuardRetryDelay);
	stream.Serialize(BuildingStartFacing);
	stream.Serialize(IsBuildingStartFacingRandom);
	stream.Serialize(IsSyncLinkedOwner);
	stream.Serialize(DockingDefaultToPoseDir);
	stream.Serialize(NoQueueUpToEnterBuildings);
	stream.Serialize(NoQueueUpToUnloadBuildings);
	stream.Serialize(IsUnlimitedColors);
	stream.Serialize(IsBuildingWaypoints);
	stream.Serialize(IsAIAirTargetingFixed);
	stream.Serialize(IsFallingTargetingFixed);
	stream.Serialize(IsBalloonHoverPathingFixed);
	stream.Serialize(ReadyMovingCheck);
	stream.Serialize(MissileSpawnAttackCell);
	stream.Serialize(IsPowerSurplusEnabled);
	stream.Serialize(PowerSurplusScale);
	stream.Serialize(TimerBlinkScheme);
}


bool PhobosGlobalKeys::Is_Ready_Moving_Checked(void) const
{
	return(ReadyMovingCheck.value_or(!Are_Phobos_Rules()));
}


bool PhobosGlobalKeys::Is_Missile_Sent_To_Cell(void) const
{
	return(MissileSpawnAttackCell.value_or(Are_Phobos_Rules()));
}
