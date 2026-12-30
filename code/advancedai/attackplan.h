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

#include "advancedai/airules.h"
#include "advancedai/roles.h"

#include <array>
#include <string>
#include <vector>

class CCINIClass;


// One kind of attack of the advanced computer player. [AdvancedAIPlans] in the rules lists them; the built-in ones apply without it.
struct AttackPlanType {
	enum class TargetType {
		BASE,			// The enemy structures that are cheapest to reach.
		ECONOMY,		// Refineries and harvesters.
		FACTORIES,		// War factories, barracks and construction yards.
		DEFENSES,		// Base defenses, from the outside in.

		COUNT
	};

	std::string Name;
	TargetType Target = TargetType::BASE;
	int Weight = 100;				// How readily the plan is picked over others.
	int MinTime = 0;				// Seconds of match time from which it can be picked.
	int MaxTime = 0;				// Seconds after which it is no longer picked, 0 for never.
	int MinValue = 4000;			// Credits of army to gather.
	int MaxValue = 0;				// Credits of army it takes along at most, 0 for all.
	int MinSpeed = 0;				// The slowest Speed= that may come along.
	int Odds = 130;					// Percent the force must be worth against what is known at the target.
	int Retreat = 45;				// Percent of the same at which it withdraws.
	int Patience = 240;				// Seconds to wait for the odds before it settles for even ones.
	int Pause = 30;					// Seconds until the next attack may be prepared.
	int Engineers = 0;				// Engineers that follow the attack and take the factories it reaches.
	std::array<int, static_cast<int>(AdvancedAIRoles::RoleType::COUNT)> Mix = {};	// Extra percent for each role when the army is built.

	int Mix_For(AdvancedAIRoles::RoleType role) const {return(Mix[static_cast<int>(role)]);}
	bool Is_Raid(void) const {return(MaxValue > 0);}

	bool operator==(AttackPlanType const &) const = default;

	template<typename S>
	void Serialize(S & stream)
	{
		stream.Serialize(Name);
		stream.Serialize(Target);
		stream.Serialize(Weight);
		stream.Serialize(MinTime);
		stream.Serialize(MaxTime);
		stream.Serialize(MinValue);
		stream.Serialize(MaxValue);
		stream.Serialize(MinSpeed);
		stream.Serialize(Odds);
		stream.Serialize(Retreat);
		stream.Serialize(Patience);
		stream.Serialize(Pause);
		stream.Serialize(Engineers);
		stream.Serialize(Mix);
		if (stream.Is_Loading()) {
			Target = static_cast<TargetType>(AdvancedAIRules::Saved_Choice(static_cast<int>(Target), static_cast<int>(TargetType::COUNT)));
		}
	}
};


std::vector<AttackPlanType> Built_In_Attack_Plans(void);

// Reads [AdvancedAIPlans] and the section of each plan it lists. A listed plan starts from the one of that name so far, or else from
// the defaults of AttackPlanType. Without the section the plans stay as they are.
void Read_Attack_Plans(CCINIClass const & ini, std::vector<AttackPlanType> & plans);
