/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "computerseats.h"

#include "diff.hh"
#include "playercolor.h"
#include "playerlimits.h"

#include <algorithm>
#include <random>


namespace
{

// A number from 0 is one of these characters, and a random selector counts from the last one back.
constexpr std::string_view DIGITS = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";
constexpr int SELECTORS = 10;
constexpr int COUNTRIES = static_cast<int>(DIGITS.size()) - SELECTORS;
constexpr char NONE = '-';
constexpr std::size_t FIELDS = 5;


char Digit_Of(int value)
{
	if (value < -1) {
		int const selector = -2 - value;
		return(selector < SELECTORS ? DIGITS[DIGITS.size() - 1 - selector] : NONE);
	}
	return(value >= 0 && value < COUNTRIES ? DIGITS[value] : NONE);
}


bool Read_Digit(char digit, int limit, bool selectors, int & value)
{
	if (digit == NONE) {
		value = -1;
		return(true);
	}
	std::size_t const place = DIGITS.find(digit);
	if (place == std::string_view::npos) {
		return(false);
	}
	value = static_cast<int>(place);
	if (value >= COUNTRIES) {
		value = -2 - (static_cast<int>(DIGITS.size()) - 1 - value);
		return(selectors);
	}
	return(value < limit);
}


bool Holds(std::vector<int> const & values, int value)
{
	return(std::find(values.begin(), values.end(), value) != values.end());
}

}


std::string Computer_Seats_Text(ComputerSeatListType const & seats)
{
	std::size_t count = std::min<std::size_t>(seats.size(), MAX_MATCH_HOUSES);
	while (count > 0 && seats[count - 1] == ComputerSeatType()) {
		count--;
	}
	std::string text;
	for (std::size_t seat = 0; seat < count; seat++) {
		for (int value : {seats[seat].Level, seats[seat].Country, seats[seat].Color, seats[seat].Team, seats[seat].Start}) {
			text += Digit_Of(value);
		}
	}
	return(text);
}


bool Computer_Seats_From_Text(std::string_view text, ComputerSeatListType & seats)
{
	seats.clear();
	if (text.size() % FIELDS != 0 || text.size() / FIELDS > MAX_MATCH_HOUSES) {
		return(false);
	}
	ComputerSeatListType read;
	for (std::size_t at = 0; at < text.size(); at += FIELDS) {
		ComputerSeatType seat;
		if (!Read_Digit(text[at], DIFF_COUNT, false, seat.Level)
			|| !Read_Digit(text[at + 1], COUNTRIES, true, seat.Country)
			|| !Read_Digit(text[at + 2], PLAYER_COLOR_LISTED_MAX, false, seat.Color)
			|| !Read_Digit(text[at + 3], MAX_ROOM_TEAMS, false, seat.Team)
			|| !Read_Digit(text[at + 4], MAX_START_WAYPOINTS, false, seat.Start)) {
			return(false);
		}
		read.push_back(seat);
	}
	seats = read;
	return(true);
}


ComputerSeatType Computer_Seat_At(ComputerSeatListType const & seats, int seat)
{
	return(seat >= 0 && seat < static_cast<int>(seats.size()) ? seats[seat] : ComputerSeatType());
}


bool Computer_Seats_Settle(ComputerSeatListType & seats, ComputerSeatLimitsType const & limits)
{
	std::vector<int> colors = limits.HeldColors;
	std::vector<int> starts = limits.HeldStarts;
	bool changed = false;
	for (ComputerSeatType & seat : seats) {
		if (seat.Color >= 0 && (seat.Color >= limits.Colors || Holds(colors, seat.Color))) {
			seat.Color = ComputerSeatType::RANDOM;
			changed = true;
		}
		if (seat.Start >= 0 && (!Holds(limits.Starts, seat.Start) || Holds(starts, seat.Start))) {
			seat.Start = ComputerSeatType::RANDOM;
			changed = true;
		}
		colors.push_back(seat.Color);
		starts.push_back(seat.Start);
	}
	return(changed);
}


void Computer_Seats_Draw(ComputerSeatListType & seats, unsigned int seed, ComputerSeatLimitsType const & limits,
	std::function<int(int value, unsigned int roll)> const & pick)
{
	std::mt19937 random(seed);
	std::vector<int> held = limits.HeldColors;
	for (ComputerSeatType const & seat : seats) {
		held.push_back(seat.Color);
	}
	bool const chosen = std::any_of(seats.begin(), seats.end(), [](ComputerSeatType const & seat) { return(seat.Color >= 0); });

	for (ComputerSeatType & seat : seats) {
		if (chosen && seat.Color < 0) {
			std::vector<int> free;
			for (int color = 0; color < limits.Colors; color++) {
				if (!Holds(held, color)) {
					free.push_back(color);
				}
			}
			if (!free.empty()) {
				seat.Color = free[random() % free.size()];
				held.push_back(seat.Color);
			}
		}
		if (seat.Country < ComputerSeatType::RANDOM) {
			seat.Country = pick(seat.Country, static_cast<unsigned int>(random()));
		}
	}
}
