/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include <algorithm>
#include <cmath>


/*
 * What an engineer does to an enemy structure it enters, as numbers only, so a test can run it on
 * its own. BuildingClass::Engineer_Rule and its neighbours give these functions their values.
 */
namespace EngineerRules
{
	enum class RuleType {
		CAPTURE,				// One engineer takes the structure.
		CAPTURE_LEVEL,		// EngineerCaptureLevel and EngineerDamage of [General] (Ares).
		CONDITION_RED		// The Multi Engineer option of Yuri's Revenge, which goes by ConditionRed.
	};

	// The rule of a match. In a campaign one engineer captures: Yuri's Revenge tests for it (0x519630), the missions of Mental Omega
	// supply single engineers for whole structures, and the Ares pages do not mention campaigns. Drop is_campaign from the first
	// test to give campaigns the values of Ares. Those are in force when the rules change either of them.
	inline RuleType Rule_Of_Match(bool is_campaign, bool is_option_on, float capture_level, float damage)
	{
		if (is_campaign || !is_option_on) {
			return(RuleType::CAPTURE);
		}
		return(capture_level != 1.0f || damage != 0.0f ? RuleType::CAPTURE_LEVEL : RuleType::CONDITION_RED);
	}

	// Whether a structure is too sound to be taken. The level is a float in the rules, so a structure at exactly 35% counts as at the level of 35%.
	inline bool Is_Too_Sound(RuleType rule, double health, float capture_level, double condition_red)
	{
		switch (rule) {
			case RuleType::CAPTURE_LEVEL:
				return(static_cast<float>(health) > capture_level);
			case RuleType::CONDITION_RED:
				return(health > condition_red);
			default:
				return(false);
		}
	}

	// The strength one engineer takes off a structure that is too sound to be taken.
	inline int Damage_Dealt(RuleType rule, int strength, int max_strength, float damage, double condition_red)
	{
		if (rule == RuleType::CAPTURE_LEVEL) {
			return(static_cast<int>(std::lround(max_strength * static_cast<double>(damage))));
		}
		int const most = strength - int(max_strength * condition_red / 2);
		return(static_cast<int>(std::min<double>(max_strength * ((1 - condition_red / 2) / 2), most)));
	}

	// How many engineers it takes to have the structure, the one that captures it included. 0 when they never get it, because they
	// do no damage or destroy it first.
	inline int Engineers_Needed(RuleType rule, int strength, int max_strength, float capture_level, float damage, double condition_red)
	{
		int engineers = 1;
		while (Is_Too_Sound(rule, static_cast<double>(strength) / max_strength, capture_level, condition_red)) {
			int const dealt = Damage_Dealt(rule, strength, max_strength, damage, condition_red);
			if (dealt <= 0 || dealt >= strength) {
				return(0);
			}
			strength -= dealt;
			engineers++;
		}
		return(engineers);
	}
}
