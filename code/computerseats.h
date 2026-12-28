/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// What the host of a LAN game or CnCNet room chose for each computer player: difficulty, country, color, team and start. Which AI
// plays the seat is in ComputerAIChoiceType (computerai.h). The number of computer players stays the room's AI player count.

#pragma once

#include <functional>
#include <string>
#include <string_view>
#include <vector>


struct ComputerSeatType {
	static constexpr int RANDOM = -1;
	static constexpr int LEVEL_OF_MATCH = -1;

	// 0 is the easiest, or LEVEL_OF_MATCH for the difficulty the room gives every computer player.
	int Level = LEVEL_OF_MATCH;
	// A house number, RANDOM, or a value from LOBBY_FIRST_SELECTOR_VALUE down for one of a mod's random selectors (modlobby.h).
	int Country = RANDOM;
	int Color = RANDOM;
	// From 0, or -1 for a player without a team.
	int Team = -1;
	// The map's start from 0, or RANDOM.
	int Start = RANDOM;

	bool operator == (ComputerSeatType const &) const = default;
};

using ComputerSeatListType = std::vector<ComputerSeatType>;


// What a room lets a computer player have: how many colors it lists, the starts the map numbers, and the colors and starts its
// people hold.
struct ComputerSeatLimitsType {
	int Colors = 0;
	std::vector<int> Starts;
	std::vector<int> HeldColors;
	std::vector<int> HeldStarts;
};


// The form the rooms send: five characters a seat, one for each member in order. It is empty when no seat differs from the
// default. Reading leaves the list empty and returns false for any text this build does not write.
std::string Computer_Seats_Text(ComputerSeatListType const & seats);
bool Computer_Seats_From_Text(std::string_view text, ComputerSeatListType & seats);

// The seat's choices, or the defaults for a seat the list does not hold.
ComputerSeatType Computer_Seat_At(ComputerSeatListType const & seats, int seat);

// Makes every color and start one the room allows and nobody else holds: a person keeps theirs, then the first computer player,
// and a later one goes back to Random. Returns whether anything changed.
bool Computer_Seats_Settle(ComputerSeatListType & seats, ComputerSeatLimitsType const & limits);

// Gives every seat that left its color to chance, in a match where a computer player chose one, a color nobody holds, and every
// selector the country pick(value, roll) gives for the random number roll. The same seed gives the same result on every machine.
void Computer_Seats_Draw(ComputerSeatListType & seats, unsigned int seed, ComputerSeatLimitsType const & limits,
	std::function<int(int value, unsigned int roll)> const & pick);
