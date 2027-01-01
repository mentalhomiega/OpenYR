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
#include "typelist.h"
#include "voc.hh"

class AnimTypeClass;
class BuildingClass;
class BuildingTypeClass;
class CCINIClass;
class CRCEngine;
class FootClass;
class HouseClass;
class SaveStreamClass;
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
};


// Does the grinder take the object, by its Grinding.* keys? An ally's object is refused only by Grinding.AllowAllies=no.
bool Grinder_Takes(BuildingClass const & grinder, FootClass const & object);

// Does a soldier's pointer over the grinder offer to send it in? An ally's grinder offers it with Grinding.AllowAllies=yes.
bool Offers_To_Grind(BuildingClass const & grinder, FootClass const & object);

// Plays the grinder's sound for what it has just ground up, and fires Grinding.Weapon once the refunds add up to
// Grinding.Weapon.RequiredCredits and the weapon has reloaded. Returns whether the grinder has a sound of its own.
bool After_Grinding(BuildingClass & grinder, FootClass const & object, int refund);


/*
 * What a structure on the map remembers for these keys.
 */
struct PhobosBuildingState
{
	void Serialize(SaveStreamClass & stream);

	// Grinding.Weapon: what the grinder earned since its last shot, and the frame of that shot.
	int GrindingCredits = 0;
	int GrindingShotFrame = INT_MIN / 2;
};
