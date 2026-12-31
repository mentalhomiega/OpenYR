/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "roomcomputers.h"

#include "_rules.h"
#include "data.h"
#include "diff.hh"
#include "globals.h"
#include "houstype.h"
#include "modlobby.h"
#include "mplayer.h"
#include "rules.h"
#include "session.h"

#include <cstdio>


std::vector<RoomComputerType> Room_Computers(void)
{
	std::vector<RoomComputerType> computers;
	for (int seat = 0; seat < Session.Options.AIPlayers; seat++) {
		RoomComputerType computer;
		computer.AI = Session.Options.ComputerAI.For_Seat(seat);
		if (computer.AI == ComputerAIType::ADVANCED) {
			computer.Style = Session.Options.ComputerAI.Style_For_Seat(seat);
		}
		computer.Seat = Computer_Seat_At(Session.ComputerSeats, seat);
		if (computer.Seat.Level == ComputerSeatType::LEVEL_OF_MATCH) {
			computer.Seat.Level = Session.Options.AIDifficulty;
		}
		computers.push_back(computer);
	}
	return(computers);
}


void Room_Computers_Take(std::vector<RoomComputerType> const & computers)
{
	Session.Options.AIPlayers = static_cast<int>(computers.size());
	if (!computers.empty()) {
		Session.Options.AIDifficulty = static_cast<DiffType>(computers.front().Seat.Level);
	}

	std::vector<ComputerAIType> ais;
	Session.ComputerSeats.clear();
	for (RoomComputerType const & computer : computers) {
		ais.push_back(computer.AI);
		ComputerSeatType seat = computer.Seat;
		if (seat.Level == Session.Options.AIDifficulty) {
			seat.Level = ComputerSeatType::LEVEL_OF_MATCH;
		}
		Session.ComputerSeats.push_back(seat);
	}
	Session.Options.ComputerAI = ComputerAIChoiceType::From_Seats(ais, Lobby_Rules().MPComputerAI);
	for (int seat = 0; seat < static_cast<int>(computers.size()); seat++) {
		Session.Options.ComputerAI.Set_Style(seat, computers[seat].Style);
	}
}


void Room_Computers_Add(SeatCounts const & seats)
{
	std::vector<RoomComputerType> computers = Room_Computers();
	if (static_cast<int>(computers.size()) >= seats.ComputersMax) {
		if (seats.HumansOnly || seats.Extra >= seats.ExtraMax) {
			return;
		}
		Session.ExtraSeats = seats.Extra + 1;
	}
	RoomComputerType added;
	added.AI = computers.empty() ? Lobby_Rules().MPComputerAI : computers.back().AI;
	added.Style = computers.empty() ? PLAY_STYLE_RANDOM : computers.back().Style;
	added.Seat.Level = computers.empty() ? static_cast<int>(Session.Options.AIDifficulty) : computers.back().Seat.Level;
	computers.push_back(added);
	Room_Computers_Take(computers);
}


void Room_Computers_Remove(int seat, SeatCounts const & seats)
{
	std::vector<RoomComputerType> computers = Room_Computers();
	if (seat < 0 || seat >= static_cast<int>(computers.size())) {
		return;
	}
	if (static_cast<int>(computers.size()) >= seats.ComputersMax && seats.Extra > 0) {
		Session.ExtraSeats = seats.Extra - 1;
	}
	computers.erase(computers.begin() + seat);
	Room_Computers_Take(computers);
}


bool Room_Computers_Settle(ComputerSeatLimitsType const & limits, LobbyLayoutType const & layout)
{
	if (layout.Coop) {
		bool const held = !Session.ComputerSeats.empty();
		Session.ComputerSeats.clear();
		return(held);
	}

	Session.ComputerSeats.resize(Session.Options.AIPlayers);
	bool changed = Computer_Seats_Settle(Session.ComputerSeats, limits);
	for (ComputerSeatType & seat : Session.ComputerSeats) {
		if (!layout.Team_Allowed(seat.Team)) {
			// As gamemd seats them, the computer players share the last team where everyone needs one.
			seat.Team = layout.Teams == LobbyTeamRule::REQUIRED ? MAX_ROOM_TEAMS - 1 : -1;
			changed = true;
		}
		if (!layout.Start_Allowed(seat.Start)) {
			seat.Start = ComputerSeatType::RANDOM;
			changed = true;
		}
	}
	return(changed);
}


void Room_Computers_Draw(ComputerSeatListType & seats, unsigned int seed, ComputerSeatLimitsType const & limits)
{
	Computer_Seats_Draw(seats, seed, limits, [](int value, unsigned int roll) {
		return(Mod_Lobby_Weighted_House(Mod_Lobby_Selector_Pool(value, HouseTypeClass::Lobby_Countries(), {}), ComputerSeatType::RANDOM, roll, true));
	});
}


void RoomOwnComputersClass::Note(void)
{
	IsNoted = true;
	Players = Session.Options.AIPlayers;
	Difficulty = Session.Options.AIDifficulty;
	AI = Session.Options.ComputerAI;
	Seats = Session.ComputerSeats;
}


bool RoomOwnComputersClass::Give_Back(bool humans_only)
{
	if (!IsNoted) {
		return(false);
	}
	IsNoted = false;
	Session.Options.AIPlayers = humans_only ? 0 : Players;
	Session.Options.AIDifficulty = Difficulty;
	Session.Options.ComputerAI = AI;
	Session.ComputerSeats = Seats;
	return(true);
}


void Room_Computers_Seat_Session(ComputerSeatLimitsType const & limits)
{
	Clear_Vector(&Session.Computers);
	std::vector<RoomComputerType> const computers = Room_Computers();
	ComputerSeatListType seats;
	for (RoomComputerType const & computer : computers) {
		seats.push_back(computer.Seat);
	}
	Room_Computers_Draw(seats, static_cast<unsigned int>(Seed), limits);
	for (int index = 0; index < static_cast<int>(seats.size()); index++) {
		NodeNameType * node = new NodeNameType;
		std::snprintf(node->Name, sizeof(node->Name), "%s", Computer_AI_Name(computers[index].AI));
		node->Player.House = seats[index].Country;
		node->Player.Color = seats[index].Color;
		node->Player.Handicap = Opposite_Difficulty(seats[index].Level);
		node->Player.SpawnChoice = seats[index].Start;
		node->Player.Team = seats[index].Team;
		node->Player.IsRandomHouse = computers[index].Seat.Country < ComputerSeatType::RANDOM;
		Session.Computers.Add(node);
	}
	Session.ComputersFromLobby = true;
}
