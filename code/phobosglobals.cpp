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
}
