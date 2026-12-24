/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "spectators.h"

#include "forcestart.h"
#include "strutil.h"

#include <algorithm>
#include <set>


int Room_People_Cap(int seats, bool spectators_allowed)
{
	return(spectators_allowed ? std::max(seats, MAX_ROOM_PEOPLE) : seats);
}


JoinRole Join_Role(int playing, int watching, int seats, bool spectators_allowed)
{
	if (playing < seats) {
		return(JoinRole::PLAY);
	}
	if (spectators_allowed && playing + watching < MAX_ROOM_PEOPLE) {
		return(JoinRole::WATCH);
	}
	return(JoinRole::FULL);
}


bool Seat_Free(int others_playing, int seats)
{
	return(others_playing < seats);
}


int Fighting_Sides(std::vector<int> const & player_teams, int computers)
{
	std::set<int> teams;
	int sides = std::max(computers, 0);
	for (int team : player_teams) {
		if (team < 0) {
			sides++;
		} else if (teams.insert(team).second) {
			sides++;
		}
	}
	return(sides);
}


std::string Sides_Problem(int sides, int watching)
{
	if (sides >= 2) {
		return(std::string());
	}
	std::string text = "A match needs at least two sides that can fight; ";
	text += sides == 1 ? "there is only one." : "there are none.";
	if (watching > 0) {
		text += std::string(" People who watch do not count: ") + std::to_string(watching) + (watching == 1 ? " is" : " are") + " watching.";
	}
	return(text);
}


std::string Room_Sides_Problem(std::vector<int> const & player_teams, int computers, int watching)
{
	if (watching == 0 && static_cast<int>(player_teams.size()) + std::max(computers, 0) < 2) {
		return(std::string());
	}
	return(Sides_Problem(Fighting_Sides(player_teams, computers), watching));
}


std::string Watching_Line(std::vector<std::string> const & names)
{
	return(names.empty() ? std::string() : "Watching: " + Force_Start_Names(names));
}


bool Spectators_Allowed(std::optional<bool> forced, bool host_choice)
{
	return(forced.value_or(host_choice));
}


SpectatorCommandType Spectator_Command(std::string_view line, bool & allow)
{
	SpectatorCommandType result;
	line = Trim_Chars(line, " \t");
	std::size_t const space = line.find_first_of(" \t");
	if (line.empty() || line.front() != '/' || !Equals_No_Case(line.substr(1, space == std::string_view::npos ? line.npos : space - 1), "spectators")) {
		return(result);
	}
	result.Recognised = true;
	std::string_view const argument = space == std::string_view::npos ? std::string_view() : Trim_Chars(line.substr(space), " \t");
	if (Equals_No_Case(argument, "on") || Equals_No_Case(argument, "off")) {
		bool const wanted = Equals_No_Case(argument, "on");
		result.Changed = wanted != allow;
		allow = wanted;
		result.Message = wanted ? "Spectators are allowed in this room." : "Spectators are not allowed in this room.";
	} else {
		result.Message = std::string("Syntax: /spectators on or off. Now: ") + (allow ? "on." : "off.");
	}
	return(result);
}
