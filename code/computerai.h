/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include <string_view>

#include "strutil.h"


// How the computer players of a match think. The numbers are saved and sent between machines, so a new one goes last.
enum class ComputerAIType : int {
	CLASSIC,	// As in Yuri's Revenge.
	IMPROVED,	// The same computer player, which also sees aircraft and follows what its enemies own.
	COUNT
};


// The first save revision that holds the setting; an earlier save plays Classic.
constexpr int COMPUTER_AI_REVISION = 191;

constexpr int COMPUTER_AI_COUNT = static_cast<int>(ComputerAIType::COUNT);


// The word for it in rules, launch files and lobbies.
constexpr char const * Computer_AI_Name(ComputerAIType ai)
{
	return(ai == ComputerAIType::IMPROVED ? "Improved" : "Classic");
}


// A number this build does not know, such as one a later build sends, gives Classic.
constexpr ComputerAIType Computer_AI_From_Number(int number)
{
	return(number >= 0 && number < COMPUTER_AI_COUNT ? static_cast<ComputerAIType>(number) : ComputerAIType::CLASSIC);
}


// Any other word gives the fallback.
inline ComputerAIType Computer_AI_From_Name(std::string_view name, ComputerAIType fallback)
{
	for (int index = 0; index < COMPUTER_AI_COUNT; index++) {
		if (Equals_No_Case(name, Computer_AI_Name(static_cast<ComputerAIType>(index)))) {
			return(static_cast<ComputerAIType>(index));
		}
	}
	return(fallback);
}
