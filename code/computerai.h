/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include <array>
#include <cstdlib>
#include <string>
#include <string_view>

#include "playerlimits.h"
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


// How each computer player of a match thinks: one value for all of them, and for a seat that differs its own.
struct ComputerAIChoiceType {
	static constexpr int FOLLOW_ALL = -1;

	ComputerAIType All;
	// By computer player, from the first: the number of its ComputerAIType, or FOLLOW_ALL.
	std::array<int, MAX_MATCH_HOUSES> Seats;

	ComputerAIChoiceType(ComputerAIType all = ComputerAIType::CLASSIC) : All(all) {Seats.fill(FOLLOW_ALL);}

	bool operator == (ComputerAIChoiceType const &) const = default;

	bool Is_Classic(void) const {return(*this == ComputerAIChoiceType());}

	ComputerAIType For_Seat(int seat) const
	{
		bool const own = seat >= 0 && seat < MAX_MATCH_HOUSES && Seats[seat] != FOLLOW_ALL;
		return(own ? Computer_AI_From_Number(Seats[seat]) : All);
	}

	// The form the rooms send: the number for all, then one for each seat, such as "0/1/-1/1". Seats at the end that follow are left out.
	std::string To_Text(void) const
	{
		int count = MAX_MATCH_HOUSES;
		while (count > 0 && Seats[count - 1] == FOLLOW_ALL) {
			count--;
		}
		std::string text = std::to_string(static_cast<int>(All));
		for (int seat = 0; seat < count; seat++) {
			text += "/" + std::to_string(Seats[seat]);
		}
		return(text);
	}

	// Whatever follows a seat's number is skipped, so a later build may say more about a seat.
	static ComputerAIChoiceType From_Text(std::string const & text)
	{
		ComputerAIChoiceType choice(Computer_AI_From_Number(std::atoi(text.c_str())));
		std::size_t at = text.find('/');
		for (int seat = 0; seat < MAX_MATCH_HOUSES && at != std::string::npos; seat++, at = text.find('/', at + 1)) {
			int const number = std::atoi(text.c_str() + at + 1);
			choice.Seats[seat] = number < 0 ? FOLLOW_ALL : static_cast<int>(Computer_AI_From_Number(number));
		}
		return(choice);
	}

	// Such as "Improved", or "Classic, computer 2 Improved".
	std::string Describe(void) const
	{
		std::string text = Computer_AI_Name(All);
		for (int seat = 0; seat < MAX_MATCH_HOUSES; seat++) {
			if (Seats[seat] != FOLLOW_ALL) {
				text += ", computer " + std::to_string(seat + 1) + " " + Computer_AI_Name(For_Seat(seat));
			}
		}
		return(text);
	}
};
