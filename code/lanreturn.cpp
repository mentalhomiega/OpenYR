/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "lanreturn.h"

#include <utility>


namespace LanReturn
{

void RoomClass::Enter(std::uint32_t id)
{
	if (id == RoomID) {
		return;
	}
	Leave();
	RoomID = id;
	Left.erase(id);
}


std::uint32_t RoomClass::Leave(void)
{
	if (RoomID != 0) {
		Left.insert(RoomID);
	}
	End_Match();
	HostLeft = false;
	HostName.clear();
	Removed.clear();
	return(std::exchange(RoomID, 0u));
}


std::optional<Word> RoomClass::Answer(std::uint32_t asked, Word own) const
{
	if (asked == 0) {
		return(std::nullopt);
	}
	if (asked == RoomID) {
		return(own);
	}
	return(Left.contains(asked) ? std::optional<Word>(Word::LEFT) : std::nullopt);
}


void RoomClass::Start_Match(std::string const & host, std::vector<Seat> seats)
{
	HostName = host;
	HostLeft = false;
	Seats = std::move(seats);
}


void RoomClass::Hear(std::uint32_t id, std::string_view name, Word word)
{
	if (id != RoomID || word != Word::LEFT || !Has_Match() || name == Seats.front().Name) {
		return;
	}
	if (name == HostName) {
		HostLeft = true;
	}
	std::erase_if(Seats, [name](Seat const & seat) {return(seat.Name == name);});
}

}
