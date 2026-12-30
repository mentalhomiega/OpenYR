/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * Follows ideas of the Advanced AI by Rampastring in Vinifera (GPL-3.0-or-later).
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "advancedai/attackplan.h"

#include "advancedai/style.h"
#include "ccini.h"
#include "strutil.h"

#include <algorithm>

using AdvancedAIRoles::RoleType;


std::vector<AttackPlanType> Built_In_Attack_Plans(void)
{
	std::vector<AttackPlanType> plans(3);

	AttackPlanType & raid = plans[0];
	raid.Name = "Raid";
	raid.Target = AttackPlanType::TargetType::ECONOMY;
	raid.Weight = 0;		// What a raid loses is missed in the next attack. The raider alone sends them.
	raid.MinTime = 240;
	raid.MaxTime = 1500;
	raid.MinValue = 2500;
	raid.MaxValue = 5000;
	raid.MinSpeed = 6;
	raid.Odds = 150;
	raid.Retreat = 80;
	raid.Patience = 120;
	raid.Mix[static_cast<int>(RoleType::RAIDER)] = 25;

	AttackPlanType & push = plans[1];
	push.Name = "Push";
	push.Weight = 100;
	push.MinTime = 360;
	push.MinValue = 9000;
	push.Odds = 150;
	push.Engineers = 3;

	AttackPlanType & strike = plans[2];
	strike.Name = "Strike";
	strike.Target = AttackPlanType::TargetType::FACTORIES;
	strike.Weight = 70;
	strike.MinTime = 720;
	strike.MinValue = 12000;
	strike.Odds = 150;
	strike.Engineers = 3;
	strike.Mix[static_cast<int>(RoleType::SIEGE)] = 25;
	return(plans);
}


AttackPlanType Styled_Plan(AttackPlanType plan, PlayStyleWeightsType const & style)
{
	if (plan.Is_Raid()) {
		plan.Weight = plan.Weight * style.RaidWeight / 100 + style.RaidExtra;
		plan.MaxTime = plan.MaxTime * style.RaidEnd / 100;
	}
	plan.MinTime = plan.MinTime * style.StartTime / 100;
	plan.MinValue = plan.MinValue * style.ArmyValue / 100;
	plan.Odds = plan.Odds * style.Odds / 100;
	plan.Retreat = plan.Retreat * style.Retreat / 100;
	plan.Patience = plan.Patience * style.Patience / 100;
	plan.Pause = plan.Pause * style.Pause / 100;
	return(plan);
}


static AttackPlanType::TargetType Target_From_Name(std::string const & name, AttackPlanType::TargetType fallback)
{
	static char const * const _names[] = {"Base", "Economy", "Factories", "Defenses"};
	static_assert(ARRAY_SIZE(_names) == static_cast<int>(AttackPlanType::TargetType::COUNT));
	for (int index = 0; index < ARRAY_SIZE(_names); index++) {
		if (Equals_No_Case(name, _names[index])) {
			return(static_cast<AttackPlanType::TargetType>(index));
		}
	}
	return(fallback);
}


static void Read_Plan(CCINIClass const & ini, AttackPlanType & plan)
{
	static char const * const _mixes[] = {"Mix.AntiArmor", "Mix.AntiInfantry", "Mix.AntiAir", "Mix.Siege", "Mix.Raider"};
	static_assert(ARRAY_SIZE(_mixes) == static_cast<int>(RoleType::COUNT));
	char const * const section = plan.Name.c_str();

	auto read = [&](char const * entry, int & value) {
		value = std::clamp(ini.Get_Int(section, entry, value), 0, 1000000);
	};
	plan.Target = Target_From_Name(ini.Get_String(section, "Target"), plan.Target);
	read("Weight", plan.Weight);
	read("MinTime", plan.MinTime);
	read("MaxTime", plan.MaxTime);
	read("MinValue", plan.MinValue);
	read("MaxValue", plan.MaxValue);
	read("MinSpeed", plan.MinSpeed);
	read("Odds", plan.Odds);
	read("Retreat", plan.Retreat);
	read("Patience", plan.Patience);
	read("Pause", plan.Pause);
	read("Engineers", plan.Engineers);
	for (int index = 0; index < ARRAY_SIZE(_mixes); index++) {
		read(_mixes[index], plan.Mix[index]);
	}
}


void Read_Attack_Plans(CCINIClass const & ini, std::vector<AttackPlanType> & plans)
{
	char const * const LIST = "AdvancedAIPlans";
	if (!ini.Is_Present(LIST)) {
		return;
	}
	std::vector<AttackPlanType> const before = plans;
	plans.clear();
	for (int index = 0; index < ini.Entry_Count(LIST); index++) {
		std::string const name = ini.Get_String(LIST, ini.Get_Entry(LIST, index));
		if (name.empty()) {
			continue;
		}
		auto const known = std::find_if(before.begin(), before.end(), [&](AttackPlanType const & plan) { return(Equals_No_Case(plan.Name, name)); });
		AttackPlanType plan = known != before.end() ? *known : AttackPlanType();
		plan.Name = name;
		Read_Plan(ini, plan);
		plans.push_back(plan);
	}
}
