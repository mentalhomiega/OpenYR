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

class TechnoClass;
class TechnoTypeClass;
class WeaponTypeClass;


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

// How an object stands while it fights. Most types only know the first way.
enum class ModeType {
	WALKING,
	DUG_IN,
	EITHER,							// Changes between both as the fight goes.
};

struct ForceType {
	TechnoTypeClass const * Type;
	ModeType Mode;
	int Amount;						// Hundredths of an object at full strength.
};
using ForceList = std::vector<ForceType>;

void Add_Force(ForceList & force, TechnoTypeClass const & type, int amount, ModeType mode = ModeType::EITHER);

ModeType Mode_Of(TechnoClass const & techno);

// Whether a soldier of the type fires another weapon once it is dug in, and stays dug in until it is told to pack up.
bool Can_Dig_In(TechnoTypeClass const & type);

// Whether the weapon of a dug-in soldier strikes the ground around it, and with it everyone who stands there.
bool Is_Blast_When_Dug_In(TechnoTypeClass const & type);

// Whether vehicles can crush the soldier as it walks, but not once it is dug in.
bool Is_Safe_From_Tanks_Dug_In(TechnoTypeClass const & type);

// How far that blast reaches, in cells.
int Blast_Reach(TechnoTypeClass const & type);

// Whether the type can be ordered into a battle: it moves by itself, and has a weapon that does ordinary damage.
bool Is_Fighter(TechnoTypeClass const & type);
// Whether the rules allow a house only one of it, as with a hero.
bool Is_Champion(TechnoTypeClass const & type);

// Whether the type moves over land and water alike by itself.
bool Crosses_Water(TechnoTypeClass const & type);

// Whether a weapon of the type harms structures, which a dog's bite does not.
bool Harms_Structures(TechnoTypeClass const & type);

// Whether the type belongs to a fleet: it is made in a naval yard, and never fights on land.
bool Is_Ship(TechnoTypeClass const & type);

// Whether the type kills soldiers with a bite, as a dog does, and nothing else.
bool Is_Biter(TechnoTypeClass const & type);

// How well a soldier keeps those out who walk into structures, for its price: it has to be there in time and kill at once.
int Hunter_Value(TechnoTypeClass const & type);

bool Has_Role(TechnoTypeClass const & type, RoleType role);

// How far the type shoots at the ground, in cells; 0 when it does not.
int Ground_Reach(TechnoTypeClass const & type, ModeType mode = ModeType::EITHER);

// The weapon the type fires at the target, or NULL when it has none that does ordinary damage to it.
WeaponTypeClass const * Weapon_Against(TechnoTypeClass const & type, ModeType mode, TechnoTypeClass const & target);

// The strength one object of the first type takes off the second in a second, in hundredths; 0 when it cannot hit it.
int Damage_Rate(TechnoTypeClass const & type, TechnoTypeClass const & target, ModeType mode = ModeType::EITHER, ModeType target_mode = ModeType::EITHER);

// How well money spent on the type trades against the force, 100 for an even trade.
int Trade_Value(TechnoTypeClass const & type, ForceList const & enemies);

// The odds of the first force against the second, 100 when they are even.
int Odds(ForceList const & own, ForceList const & enemies);

} // namespace AdvancedAIRoles
