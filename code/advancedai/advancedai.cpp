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

#include "advancedai/advancedai.h"

#include "autotest.h"
#include "dbgprint.h"
#include "globals.h"
#include "house.h"
#include "houstype.h"
#include "perfstat.h"
#include "super.h"
#include "suprtype.h"
#include "swrules.h"
#include "unittype.h"

#include <algorithm>


void AdvancedAIClass::AI(void)
{
	PerfScope scope(PERF_FRAME_ADVANCED_AI);
	// The houses take their turns in different frames, and each frame of a house has one duty at most.
	int const turn = Frame + House.HeapID * 5;
	int const round = turn / ROUND_FRAMES;
	switch (turn % ROUND_FRAMES) {
		case 0:
			Knowledge.Look(House);
			break;

		// The ore changes slowly, so every 16th round is enough.
		case 1:
			if (round % 16 == 0 || Frame < 2 * ROUND_FRAMES) {
				Planner.Look_For_Ore(House);
			}
			break;

		case 7:
			if (round % 16 == 1) {
				Fleet.Look_For_Waters(House, Knowledge, Army.Is_Marooned() || Army.Wants_Reach());
			}
			break;

		case 2:
			if (round % 16 == 0 || !Army.Is_In_Command()) {
				Army.Look_For_Ways(House, Knowledge);
			}
			break;

		case 3:
			if (round % 8 == 0) {
				Planner.Deploy_Base_Units(House);
			}
			break;

		case 4:
			Army.Defend(House, Knowledge);
			break;

		case 5:
			Planner.Search_On(House, Knowledge);
			break;

		case 6:
			Army.Lead_Attacks(House, Knowledge);
			break;

		case 8:
			if (round % AdvancedAISkillType::Of(House).Decision == 0) {
				Army.Prepare_Attack(House, Knowledge);
			}
			break;

		case 9:
			if (round % 12 == 0) {
				Planner.Sell_For_Army(House);
			}
			break;

		case 10:
			Army.Scout(House, Knowledge);
			break;

		case 11:
			if (round % 3 == 0) {
				Army.Take_Structures(House, Knowledge);
			}
			break;

		case 13:
			if (round % 4 == 1 && Army.Is_In_Command() && !Army.Is_Marooned()) {
				Spies.Send_Out(House, Knowledge, Army.Worth(House));
			}
			break;

		case 12:
			if (round % 5 < RecruiterClass::KIND_COUNT) {
				Recruiter.Rank(House, Knowledge, Army.Current_Plan(House), static_cast<RecruiterClass::KindType>(round % 5), Reach_Wanted());
			}
			break;

		case 14:
			if (round % 4 == 0) {
				Army.Fly(House, Knowledge);
			}
			Fleet.Sail(House, Knowledge);
			break;

		default:
			break;
	}
}


RecruiterClass::ReachType AdvancedAIClass::Reach_Wanted(void) const
{
	using enum RecruiterClass::ReachType;
	return(Army.Is_Marooned() ? OVERSEAS : Army.Wants_Reach() ? DISTANT : ANY);
}


void AdvancedAIClass::Plan_Structure(void)
{
	PerfScope scope(PERF_FRAME_ADVANCED_AI);
	Planner.Plan(House, Knowledge, {Fleet.Yards_Wanted(House.Available_Money()), Fleet.Is_Main_Force()}, Recruiter);
}


UnitTypeClass const * AdvancedAIClass::Base_Unit_To_Build(void)
{
	PerfScope scope(PERF_FRAME_ADVANCED_AI);
	UnitTypeClass const * const type = Planner.Base_Unit_To_Build(House);
	if (type != NULL) {
		AUTOTEST_LOG("aireason %s builds %s: %s, frame %d\n", House.Class->Name(), type->Name(), House.ConYards.Count() == 0 ? "no construction yard" : "much money for one yard", Frame);
	}
	return(type);
}


TechnoTypeClass const * AdvancedAIClass::Choose_Production(RecruiterClass::KindType kind)
{
	PerfScope scope(PERF_FRAME_ADVANCED_AI);
	if (Planner.Is_Saving(House)) {
		return(NULL);
	}
	if (kind == RecruiterClass::SHIPS && !Fleet.Wants_Ships(House, Knowledge)) {
		return(NULL);
	}
	if (kind == RecruiterClass::SOLDIERS) {
		TechnoTypeClass const * const hunter = Army.Hunter_To_Train(House);
		TechnoTypeClass const * const special = hunter != NULL ? hunter : Army.Engineer_To_Train(House);
		if (special != NULL) {
			return(special);
		}
		TechnoTypeClass const * const spy = Spies.Spy_To_Train(House);
		if (spy != NULL) {
			return(spy);
		}
	}
	return(Recruiter.Choose(House, kind, Reach_Wanted()));
}


Cell AdvancedAIClass::Place_To_Aim(AdvancedAITargets::AimType aim) const
{
	Cell const place = AdvancedAITargets::Place_To_Aim(House, Knowledge, aim);
	if (place != CELL_NONE) {
		AUTOTEST_LOG("aireason %s aims a superweapon of kind %d at %d,%d, frame %d\n", House.Class->Name(), static_cast<int>(aim), place.X, place.Y, Frame);
	}
	return(place);
}


Cell AdvancedAIClass::Place_To_Support(SuperWeaponTypeClass const & power) const
{
	// One that costs money is for a house that has twice the price.
	if (House.Available_Money() < -2 * power.Keys.MoneyAmount) {
		return(CELL_NONE);
	}
	constexpr int MOST_REACH = 10;
	SuperRules::Area const area = power.Keys.Target_Area_Or_Block(3, 3);
	unsigned const kinds = power.Keys.Affected_Targets(SuperRules::TARGET_INFANTRY | SuperRules::TARGET_UNITS);
	bool const takes_infantry = (kinds & SuperRules::TARGET_INFANTRY) != 0;
	bool const takes_units = (kinds & SuperRules::TARGET_UNITS) != 0;
	int const reach = std::clamp(SuperRules::Area_Reach(area, MOST_REACH) - 1, 1, MOST_REACH);
	Cell const place = AdvancedAITargets::Place_To_Support(House, power, reach, takes_infantry || !takes_units, takes_units || !takes_infantry);
	if (place != CELL_NONE) {
		AUTOTEST_LOG("aireason %s helps its soldiers at %d,%d with %s, frame %d\n", House.Class->Name(), place.X, place.Y, power.Name(), Frame);
	}
	return(place);
}


/// <summary>
/// Sends the most expensive vehicles that wait at home into an attack that fights far away.
/// </summary>
void AdvancedAIClass::Chronoshift(SuperClass const & sphere)
{
	SuperClass const * const warp = House.Find_Super(SUPER_CHRONO_WARP);
	Cell from(0, 0);
	Cell to(0, 0);
	if (warp == NULL || House.Power_Fraction() < 1.0 || !Army.Shift_To_Battle(House, from, to)) {
		return;
	}
	House.Place_Special_Blast(static_cast<SuperWeaponType>(sphere.Class->HeapID), from);
	House.Place_Special_Blast(static_cast<SuperWeaponType>(warp->Class->HeapID), to);
}
