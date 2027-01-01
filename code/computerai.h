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
#include <array>
#include <cstdlib>
#include <string>
#include <string_view>
#include <vector>

#include "advancedai/style.h"
#include "playerlimits.h"
#include "strutil.h"


// How the computer players of a match think. The numbers are saved and sent between machines, so a new one goes last.
enum class ComputerAIType : int {
	CLASSIC,	// As in Yuri's Revenge.
	IMPROVED,	// The same computer player, which also sees aircraft and follows what its enemies own.
	ADVANCED,	// Plays from what it has seen, with decisions of its own (advancedai/advancedai.h).
	COUNT
};


// The first save revision that holds the setting; an earlier save plays Classic.
constexpr int COMPUTER_AI_REVISION = 191;

// The first save revision that holds the members added with the rest of the Phobos keys.
constexpr int PHOBOS_KEYS_REVISION = 191;

constexpr int COMPUTER_AI_COUNT = static_cast<int>(ComputerAIType::COUNT);


// The name players see for ComputerAIType::ADVANCED. It may still change, so nothing is stored or sent under it.
inline constexpr char const * ADVANCED_AI_NAME = "Tactician";


// The word for it in rules, launch files and test scripts.
constexpr char const * Computer_AI_Key(ComputerAIType ai)
{
	return(ai == ComputerAIType::ADVANCED ? "Advanced" : ai == ComputerAIType::IMPROVED ? "Improved" : "Classic");
}


// The name players see in rooms, matches and replays.
constexpr char const * Computer_AI_Name(ComputerAIType ai)
{
	return(ai == ComputerAIType::ADVANCED ? ADVANCED_AI_NAME : Computer_AI_Key(ai));
}


// A number this build does not know, such as one a later build sends, gives Classic.
constexpr ComputerAIType Computer_AI_From_Number(int number)
{
	return(number >= 0 && number < COMPUTER_AI_COUNT ? static_cast<ComputerAIType>(number) : ComputerAIType::CLASSIC);
}


// Any other word gives the fallback.
inline ComputerAIType Computer_AI_From_Key(std::string_view key, ComputerAIType fallback)
{
	for (int index = 0; index < COMPUTER_AI_COUNT; index++) {
		if (Equals_No_Case(key, Computer_AI_Key(static_cast<ComputerAIType>(index)))) {
			return(static_cast<ComputerAIType>(index));
		}
	}
	return(fallback);
}


// Numbers the names that more than one of the list has, in its order: "Classic 1", "Classic 2" and "Improved".
inline std::vector<std::string> Number_Shared_Names(std::vector<std::string> const & names)
{
	std::vector<std::string> numbered = names;
	for (std::size_t index = 0; index < names.size(); index++) {
		if (std::count(names.begin(), names.end(), names[index]) > 1) {
			numbered[index] += " " + std::to_string(std::count(names.begin(), names.begin() + index + 1, names[index]));
		}
	}
	return(numbered);
}


// The names of a match's computer players in seat order: the name of the AI, with a number after it when several share it.
inline std::vector<std::string> Computer_Player_Names(std::vector<ComputerAIType> const & seats)
{
	std::vector<std::string> names;
	for (ComputerAIType const seat : seats) {
		names.push_back(Computer_AI_Name(seat));
	}
	return(Number_Shared_Names(names));
}


// How each computer player of a match thinks: one value for all of them, and for a seat that differs its own.
struct ComputerAIChoiceType {
	static constexpr int FOLLOW_ALL = -1;

	ComputerAIType All;
	// By computer player, from the first: the number of its ComputerAIType, or FOLLOW_ALL.
	std::array<int, MAX_MATCH_HOUSES> Seats;
	// By computer player as well: the number of its PlayStyleType, or PLAY_STYLE_RANDOM. Balanced for every AI without styles, and in anything
	// written before there were styles.
	std::array<int, MAX_MATCH_HOUSES> Styles;

	ComputerAIChoiceType(ComputerAIType all = ComputerAIType::CLASSIC) : All(all) {Seats.fill(FOLLOW_ALL); Styles.fill(static_cast<int>(PlayStyleType::BALANCED));}

	bool operator == (ComputerAIChoiceType const &) const = default;

	bool Is_Classic(void) const {return(*this == ComputerAIChoiceType());}

	ComputerAIType For_Seat(int seat) const
	{
		bool const own = seat >= 0 && seat < MAX_MATCH_HOUSES && Seats[seat] != FOLLOW_ALL;
		return(own ? Computer_AI_From_Number(Seats[seat]) : All);
	}

	int Style_For_Seat(int seat) const
	{
		return(seat >= 0 && seat < MAX_MATCH_HOUSES ? Play_Style_Choice(Styles[seat]) : static_cast<int>(PlayStyleType::BALANCED));
	}

	// Only the advanced AI has styles; for a seat that plays another one this does nothing. Set the seat's AI first.
	void Set_Style(int seat, int style)
	{
		if (seat >= 0 && seat < MAX_MATCH_HOUSES && For_Seat(seat) == ComputerAIType::ADVANCED) {
			Styles[seat] = Play_Style_Choice(style);
		}
	}

	// The choice that gives each computer player, in seat order, the AI listed. The people's own seats play whichever AI is
	// All when a computer takes one over: the one every computer shares, or usual when they differ or there are none.
	static ComputerAIChoiceType From_Seats(std::vector<ComputerAIType> const & seats, ComputerAIType usual)
	{
		bool const shared = !seats.empty() && std::all_of(seats.begin(), seats.end(), [&](ComputerAIType ai) { return(ai == seats[0]); });
		ComputerAIChoiceType choice(shared ? seats[0] : usual);
		for (std::size_t seat = 0; seat < seats.size() && seat < choice.Seats.size(); seat++) {
			choice.Seats[seat] = seats[seat] == choice.All ? FOLLOW_ALL : static_cast<int>(seats[seat]);
		}
		return(choice);
	}

	// What each of the first count computer players plays.
	std::vector<ComputerAIType> To_Seats(int count) const
	{
		std::vector<ComputerAIType> seats;
		for (int seat = 0; seat < count; seat++) {
			seats.push_back(For_Seat(seat));
		}
		return(seats);
	}

	// The form the rooms send: the number for all, then one for each seat, such as "0/1/-1/1". Seats at the end that follow are left out.
	// A style that is not balanced comes after the seat's number, as in "0/2:1/-1", where a build without styles skips it and plays balanced.
	std::string To_Text(void) const
	{
		int count = MAX_MATCH_HOUSES;
		while (count > 0 && Seats[count - 1] == FOLLOW_ALL && !Has_Style(count - 1)) {
			count--;
		}
		std::string text = std::to_string(static_cast<int>(All));
		for (int seat = 0; seat < count; seat++) {
			text += "/" + std::to_string(Seats[seat]);
			if (Has_Style(seat)) {
				text += ":" + std::to_string(Style_For_Seat(seat));
			}
		}
		return(text);
	}

	// Whatever else follows a seat's number is skipped, so a later build may say more about a seat.
	static ComputerAIChoiceType From_Text(std::string const & text)
	{
		ComputerAIChoiceType choice(Computer_AI_From_Number(std::atoi(text.c_str())));
		std::size_t at = text.find('/');
		for (int seat = 0; seat < MAX_MATCH_HOUSES && at != std::string::npos; seat++, at = text.find('/', at + 1)) {
			int const number = std::atoi(text.c_str() + at + 1);
			choice.Seats[seat] = number < 0 ? FOLLOW_ALL : static_cast<int>(Computer_AI_From_Number(number));
			std::size_t const style = text.find_first_of(":/", at + 1);
			if (style != std::string::npos && text[style] == ':') {
				choice.Set_Style(seat, std::atoi(text.c_str() + style + 1));
			}
		}
		return(choice);
	}

	// Such as "Improved", or "Classic, computer 2 Improved, computer 3 Advanced Rusher".
	std::string Describe(void) const
	{
		std::string text = Computer_AI_Key(All);
		for (int seat = 0; seat < MAX_MATCH_HOUSES; seat++) {
			if (Seats[seat] != FOLLOW_ALL || Has_Style(seat)) {
				text += ", computer " + std::to_string(seat + 1) + " " + Computer_AI_Key(For_Seat(seat));
			}
			if (Has_Style(seat)) {
				text += std::string(" ") + Play_Style_Choice_Key(Style_For_Seat(seat));
			}
		}
		return(text);
	}

	bool Has_Style(int seat) const {return(Style_For_Seat(seat) != static_cast<int>(PlayStyleType::BALANCED));}
};
