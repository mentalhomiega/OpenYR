/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// How the people of a LAN room meet in it again after their match (docs/NETCODE.md).

#pragma once

#include <cstdint>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <vector>


namespace LanReturn
{
	// What a machine says of a room. The numbers go over the wire.
	enum class Word
	{
		PLAYING = 1,	// In the room's match, or not back from it yet.
		OPEN = 2,		// Hosts the room, which is open.
		WAITING = 3,	// In the room as a guest, or back from the match and waiting for the host.
		LEFT = 4,		// Left the room for good.
	};

	constexpr bool Is_Word(int number) {return(number >= static_cast<int>(Word::PLAYING) && number <= static_cast<int>(Word::LEFT));}

	// A person's place in the room as the match started.
	struct Seat
	{
		std::string Name;
		int House = 0;
		int Color = 0;
		unsigned int CustomColor = 0;
		int Team = -1;
		int Start = -1;
		bool IsObserver = false;

		bool operator == (Seat const &) const = default;
	};


	// The room this machine is in, which stays the same through its matches, and the rooms it left in this run.
	class RoomClass
	{
		public:
			void Enter(std::uint32_t id);

			// Returns the number of the room left, or 0 when this machine was in none.
			std::uint32_t Leave(void);

			std::uint32_t ID(void) const {return(RoomID);}

			// The answer to a machine that asks about a room: what this one does in its own room, LEFT for one it left, and nothing
			// for a room it does not know.
			std::optional<Word> Answer(std::uint32_t asked, Word own) const;

			// Keeps the people of the room as its match starts, this player first.
			void Start_Match(std::string const & host, std::vector<Seat> seats);

			// Takes in what somebody said of a room, until this player is back in it: who left is not waited for.
			void Hear(std::uint32_t id, std::string_view name, Word word);

			// Is there a match to come back from, or to end? End_Match forgets it and keeps the room.
			bool Has_Match(void) const {return(!Seats.empty());}
			void End_Match(void) {Seats.clear();}

			bool Is_Host(void) const {return(Has_Match() && Seats.front().Name == HostName);}
			bool Is_Host_Gone(void) const {return(HostLeft);}
			std::string const & Host(void) const {return(HostName);}
			std::vector<Seat> const & People(void) const {return(Seats);}

			// The host removed a player who was not back yet, so the seat is not given back.
			void Remove(std::string_view name) {Removed.emplace(name);}
			bool Is_Removed(std::string_view name) const {return(Removed.contains(std::string(name)));}

		private:
			std::uint32_t RoomID = 0;
			std::string HostName;
			bool HostLeft = false;
			std::vector<Seat> Seats;
			std::set<std::string> Removed;
			std::set<std::uint32_t> Left;
	};

}
