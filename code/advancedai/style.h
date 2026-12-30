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

#include "strutil.h"

#include <array>
#include <random>
#include <string_view>

struct AttackPlanType;
class HouseClass;


// What an advanced computer player prefers: the third choice beside its AI and its difficulty. The numbers are saved, so a new one goes last.
enum class PlayStyleType : int {
	BALANCED,
	RUSHER,			// Attacks early and in small numbers, and lives with fewer defenses.
	DEFENDER,		// Builds more defenses, and attacks late with a large army.
	RAIDER,			// Sends small, fast groups after harvesters and refineries for the whole match.
	COUNT
};


// The numbers behind a style, in percent of what the balanced one does. They weigh choices only: money, strength, speed, sight and reactions
// stay the same.
struct PlayStyleWeightsType {
	char const * Key;			// Its name in test scripts and launch files.
	int Defenses = 100;			// The base defenses it wants.
	int Garrison = 100;			// The part of the reserve that stays at home.
	int RaidWeight = 100;		// How readily it picks plans that take a part of the army.
	int RaidExtra = 0;			// What it adds to the weight of such plans, not in percent.
	int RaidEnd = 100;			// Until when it picks them, 0 for the whole match.
	int StartTime = 100;		// From when on it picks a plan.
	int ArmyValue = 100;		// The army it gathers first.
	int Odds = 100;				// The odds it asks for before it attacks.
	int Retreat = 100;			// The odds at which it turns back.
	int Patience = 100;			// How long it waits for its odds.
	int Pause = 100;			// The time between two attacks.
	bool IsFactoryFirst = false;	// Whether the second war factory comes before the third refinery.
};


inline constexpr std::array<PlayStyleWeightsType, static_cast<int>(PlayStyleType::COUNT)> PLAY_STYLES = {{
	{.Key = "Balanced"},
	{.Key = "Rusher", .Defenses = 60, .Garrison = 50, .StartTime = 60, .ArmyValue = 60, .Odds = 85, .Retreat = 80, .Patience = 60, .Pause = 70, .IsFactoryFirst = true},
	{.Key = "Defender", .Defenses = 200, .Garrison = 150, .RaidWeight = 30, .StartTime = 150, .ArmyValue = 150, .Odds = 115, .Retreat = 120, .Patience = 130},
	{.Key = "Raider", .RaidWeight = 400, .RaidExtra = 240, .RaidEnd = 0, .StartTime = 75, .Pause = 60},
}};

constexpr PlayStyleWeightsType const & Play_Style_Weights(PlayStyleType style)
{
	int const index = static_cast<int>(style);
	return(PLAY_STYLES[index >= 0 && index < static_cast<int>(PLAY_STYLES.size()) ? index : 0]);
}


// The style of a saved number, or balanced for a number this build does not know.
constexpr PlayStyleType Play_Style_From_Number(int number)
{
	return(number >= 0 && number < static_cast<int>(PlayStyleType::COUNT) ? static_cast<PlayStyleType>(number) : PlayStyleType::BALANCED);
}


// The style of a name, or the fallback for a name this build does not know.
inline PlayStyleType Play_Style_From_Key(std::string_view key, PlayStyleType fallback)
{
	for (int index = 0; index < static_cast<int>(PlayStyleType::COUNT); index++) {
		if (Equals_No_Case(key, Play_Style_Weights(static_cast<PlayStyleType>(index)).Key)) {
			return(static_cast<PlayStyleType>(index));
		}
	}
	return(fallback);
}


// What a room, a launch file or a save says about a computer player's style: the number of a style, or this for one that each match draws.
inline constexpr int PLAY_STYLE_RANDOM = -1;
inline constexpr char const * PLAY_STYLE_RANDOM_KEY = "Random";


// A saved or sent choice, or balanced for a number this build does not know.
constexpr int Play_Style_Choice(int number)
{
	return(number == PLAY_STYLE_RANDOM ? number : static_cast<int>(Play_Style_From_Number(number)));
}


constexpr char const * Play_Style_Choice_Key(int choice)
{
	return(choice == PLAY_STYLE_RANDOM ? PLAY_STYLE_RANDOM_KEY : Play_Style_Weights(Play_Style_From_Number(choice)).Key);
}


inline int Play_Style_Choice_From_Key(std::string_view key)
{
	return(Equals_No_Case(key, PLAY_STYLE_RANDOM_KEY) ? PLAY_STYLE_RANDOM : static_cast<int>(Play_Style_From_Key(key, PlayStyleType::BALANCED)));
}


// The style a computer player plays in a match. A random one comes from the match's seed and the seat alone, so every machine and a replay draw
// the same, and the game's own random numbers stay as they were.
inline PlayStyleType Play_Style_Drawn(int choice, unsigned int seed, int seat)
{
	if (choice != PLAY_STYLE_RANDOM) {
		return(Play_Style_From_Number(choice));
	}
	std::seed_seq mix{seed, static_cast<unsigned int>(seat)};
	std::mt19937 random(mix);
	return(static_cast<PlayStyleType>(random() % static_cast<unsigned int>(PlayStyleType::COUNT)));
}


// An attack plan as a player of a style carries it out.
AttackPlanType Styled_Plan(AttackPlanType plan, PlayStyleWeightsType const & style);
