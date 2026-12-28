/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * Follows ideas of the Advanced AI by Rampastring in Vinifera (GPL-3.0-or-later).
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include <vector>

class TechnoTypeClass;


// What a type is worth in a fight, from its weapons, armor, strength and price. No list of names is involved, so it holds for any mod.
namespace AdvancedAIRoles
{

enum class RoleType {
	ANTI_ARMOR,
	ANTI_INFANTRY,
	ANTI_AIR,
	SIEGE,
	RAIDER,

	COUNT
};

struct ForceType {
	TechnoTypeClass const * Type;
	int Amount;						// Hundredths of an object at full strength.
};
using ForceList = std::vector<ForceType>;

void Add_Force(ForceList & force, TechnoTypeClass const & type, int amount);

// Whether the type can be ordered into a battle: it moves by itself, and has a weapon that does ordinary damage.
bool Is_Fighter(TechnoTypeClass const & type);
bool Has_Role(TechnoTypeClass const & type, RoleType role);

// How far the type shoots at the ground, in cells; 0 when it does not.
int Ground_Reach(TechnoTypeClass const & type);

// The strength one object of the first type takes off the second in a second, in hundredths; 0 when it cannot hit it.
int Damage_Rate(TechnoTypeClass const & type, TechnoTypeClass const & target);

// How well money spent on the type trades against the force, 100 for an even trade.
int Trade_Value(TechnoTypeClass const & type, ForceList const & enemies);

// The odds of the first force against the second, 100 when they are even.
int Odds(ForceList const & own, ForceList const & enemies);

} // namespace AdvancedAIRoles
