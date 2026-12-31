/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "coord.h"

class HouseClass;
class KnowledgeClass;
class SuperWeaponTypeClass;


// Where the advanced computer player aims its superweapons, and which enemy it holds for the main one. All of it follows from the record
// of what it has seen. The places are CELL_NONE when it knows of none worth the shot.
namespace AdvancedAITargets
{

enum class AimType {
	STRIKE,			// Where a blast destroys the most, structures above all.
	UNITS,			// The most valuable crowd of units in sight now.
	SOLDIERS,		// The same for infantry alone.
	DROP,			// Beside the known enemy structure with the least guard.
	REVEAL,			// The part of the enemies' ground that was out of sight the longest.
	BASE,			// The closest known enemy structure.
	SHIELD,			// Where the most of its own vehicles fight side by side, for an Iron Curtain.
	HOME,			// The damaged structures of its own that enemies are at, for a Force Shield.
};

Cell Place_To_Aim(HouseClass const & house, KnowledgeClass const & knowledge, AimType aim);

// Where a power that helps friends covers the most of the house's own soldiers in a fight. It takes soldiers on foot, vehicles or both.
Cell Place_To_Support(HouseClass const & house, SuperWeaponTypeClass const & power, int reach, bool takes_infantry, bool takes_units);

// The enemy with the most known structures for the way to them, or NULL while none is known. The present one stays until another is
// clearly ahead.
HouseClass * Main_Enemy(HouseClass const & house, KnowledgeClass const & knowledge, HouseClass * present);

} // namespace AdvancedAITargets
