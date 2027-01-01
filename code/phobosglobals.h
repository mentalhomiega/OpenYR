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
};
