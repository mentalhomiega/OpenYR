/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// The computer players of the LAN game or CnCNet room this machine hosts or has joined, kept in the session: how many there are
// (Options.AIPlayers), how each thinks (Options.ComputerAI) and what the host chose for each seat (ComputerSeats).

#pragma once

#include "computerai.h"
#include "computerseats.h"
#include "diff.hh"
#include "lobbymodes.h"
#include "startspots.h"

#include <vector>


struct RoomComputerType {
	ComputerAIType AI = ComputerAIType::CLASSIC;
	// The number of a PlayStyleType, or PLAY_STYLE_RANDOM, which it always is with an AI without styles.
	int Style = PLAY_STYLE_RANDOM;
	// Seat.Level is always the difficulty played, 0 the easiest.
	ComputerSeatType Seat;
};

// The computer players in seat order, one for each the room plays.
std::vector<RoomComputerType> Room_Computers(void);

// Makes the list the room's computer players, on the host.
void Room_Computers_Take(std::vector<RoomComputerType> const & computers);

// The host adds or removes one. An added player has the AI, style and difficulty of the last one, or the rules' own, and everything
// else at Random. With every seat taken it brings a seat past the map's numbered starts, which goes again with a player.
void Room_Computers_Add(SeatCounts const & seats);
void Room_Computers_Remove(int seat, SeatCounts const & seats);

// Brings the seats in line with the room and the mode's teams, on the host. Returns whether anything changed.
bool Room_Computers_Settle(ComputerSeatLimitsType const & limits, LobbyLayoutType const & layout);

// Draws a match's random colors and selectors with Computer_Seats_Draw and the loaded countries.
void Room_Computers_Draw(ComputerSeatListType & seats, unsigned int seed, ComputerSeatLimitsType const & limits);

// The host's own computer players, noted before a co-op map seats its own and given back after it.
class RoomOwnComputersClass
{
	public:
		void Note(void);
		// Does nothing when none are noted. A mode for people only (humans_only) gets none back.
		bool Give_Back(bool humans_only);
		bool Is_Noted(void) const { return(IsNoted); }

	private:
		bool IsNoted = false;
		int Players = 0;
		DiffType Difficulty = DIFF_NORMAL;
		ComputerAIChoiceType AI;
		ComputerSeatListType Seats;
};

// Seats the drawn computer players in the session as a LAN match starts, each named after its AI.
void Room_Computers_Seat_Session(ComputerSeatLimitsType const & limits);
