/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Holds the engineer rules to what manual/content/systems/capture.md says: which rule a match has, when a
// structure is too sound to be taken, and how many engineers it takes.
//
// Needs no game data.

#include "engineerrules.h"

#include <cstdio>

using namespace EngineerRules;

namespace {

constexpr float STOCK_LEVEL = 1.0f;
constexpr float STOCK_DAMAGE = 0.0f;
constexpr double STOCK_RED = 0.25;

int Failures = 0;
int Checked = 0;


void Check(bool passed, char const * what)
{
	Checked++;
	if (!passed) {
		Failures++;
		std::printf("FAILED: %s\n", what);
	}
}


void Test_Rule_Of_Match(void)
{
	Check(Rule_Of_Match(true, false, STOCK_LEVEL, STOCK_DAMAGE) == RuleType::CAPTURE, "a stock campaign captures at once");
	Check(Rule_Of_Match(true, true, STOCK_LEVEL, STOCK_DAMAGE) == RuleType::CAPTURE, "the option means nothing in a campaign");
	Check(Rule_Of_Match(false, false, STOCK_LEVEL, STOCK_DAMAGE) == RuleType::CAPTURE, "stock rules, option off");
	Check(Rule_Of_Match(false, true, STOCK_LEVEL, STOCK_DAMAGE) == RuleType::CONDITION_RED, "stock rules, option on");
	Check(Rule_Of_Match(true, false, .35f, .34f) == RuleType::CAPTURE, "the values do not apply in a campaign");
	Check(Rule_Of_Match(false, false, .35f, .34f) == RuleType::CAPTURE, "the option switches the values off");
	Check(Rule_Of_Match(false, true, .35f, .34f) == RuleType::CAPTURE_LEVEL, "the values replace the ConditionRed rule");
	Check(Rule_Of_Match(false, true, 1.0f, .34f) == RuleType::CAPTURE_LEVEL, "a map that raises the level to 100% keeps the values in force");
}


void Test_Levels(void)
{
	Check(Is_Too_Sound(RuleType::CAPTURE_LEVEL, .36, .35f, STOCK_RED), "36% is above 35%");
	Check(!Is_Too_Sound(RuleType::CAPTURE_LEVEL, 350.0 / 1000, .35f, STOCK_RED), "35% is not above 35%");
	Check(!Is_Too_Sound(RuleType::CAPTURE_LEVEL, 1.0, 1.0f, STOCK_RED), "nothing is above 100%");
	Check(Is_Too_Sound(RuleType::CONDITION_RED, .26, STOCK_LEVEL, STOCK_RED), "26% is above ConditionRed");
	Check(!Is_Too_Sound(RuleType::CONDITION_RED, .25, STOCK_LEVEL, STOCK_RED), "ConditionRed itself can be taken");
	Check(!Is_Too_Sound(RuleType::CAPTURE, 1.0, .35f, STOCK_RED), "without a rule nothing is too sound");
}


void Test_Engineers(void)
{
	Check(Damage_Dealt(RuleType::CAPTURE_LEVEL, 1000, 1000, .34f, STOCK_RED) == 340, "34% of 1000");
	Check(Damage_Dealt(RuleType::CAPTURE_LEVEL, 100, 1000, .34f, STOCK_RED) == 340, "the damage goes by the full strength");
	Check(Damage_Dealt(RuleType::CONDITION_RED, 1000, 1000, STOCK_DAMAGE, STOCK_RED) == 437, "the first engineer of the option");
	Check(Damage_Dealt(RuleType::CONDITION_RED, 563, 1000, STOCK_DAMAGE, STOCK_RED) == 437, "the second engineer of the option");
	Check(Damage_Dealt(RuleType::CONDITION_RED, 300, 1000, STOCK_DAMAGE, STOCK_RED) == 175, "the option leaves half of ConditionRed");

	Check(Engineers_Needed(RuleType::CAPTURE_LEVEL, 1000, 1000, .35f, .34f, STOCK_RED) == 3, "three engineers take a whole structure");
	Check(Engineers_Needed(RuleType::CAPTURE_LEVEL, 600, 1000, .35f, .34f, STOCK_RED) == 2, "two take one at 60%");
	Check(Engineers_Needed(RuleType::CAPTURE_LEVEL, 350, 1000, .35f, .34f, STOCK_RED) == 1, "one takes it at the level");
	Check(Engineers_Needed(RuleType::CAPTURE_LEVEL, 1000, 1000, .35f, 0.0f, STOCK_RED) == 0, "engineers that do no damage never take it");
	Check(Engineers_Needed(RuleType::CAPTURE_LEVEL, 400, 1000, .35f, .5f, STOCK_RED) == 0, "engineers that destroy it never take it");
	Check(Engineers_Needed(RuleType::CONDITION_RED, 1000, 1000, STOCK_LEVEL, STOCK_DAMAGE, STOCK_RED) == 3, "three engineers under the option");
	Check(Engineers_Needed(RuleType::CAPTURE, 1000, 1000, .35f, .34f, STOCK_RED) == 1, "one engineer without a rule");
}

}


int main(void)
{
	Test_Rule_Of_Match();
	Test_Levels();
	Test_Engineers();

	std::printf("%d checks, %d failures\n", Checked, Failures);
	return(Failures == 0 ? 0 : 1);
}
