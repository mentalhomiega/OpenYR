/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// A mod's mission list in the CnCNet client's format (INI/Battle.ini, or INI/BattleClient.ini for Mental Omega): the
// order of the missions, the group headings between them, and each mission's name and long description.

#pragma once

#include <string>
#include <string_view>
#include <vector>


struct MissionListMissionType
{
	/// The map file the mission starts, from Scenario=. The browser matches it to a campaign's map.
	std::string Scenario;

	/// The name the list shows, from Description=.
	std::string Title;

	/// LongDescription=, with each @ turned into a line break.
	std::string Description;

	/// An index into MissionListType::Headings.
	int Heading = 0;

	/// False for Enabled=no, which the list shows greyed out and cannot start.
	bool Enabled = true;
};


struct MissionListType
{
	/// The group headings in list order, without the dashes the client's file draws around them.
	std::vector<std::string> Headings;

	/// The missions in list order.
	std::vector<MissionListMissionType> Missions;

	bool Is_Empty(void) const {return(Missions.empty());}
};


/// <summary>
/// Reads the mission list from the text of a client's battle file.
/// </summary>
MissionListType Mission_List_Parse(std::string_view text);

/// <summary>
/// Reads the mission list from a file. Returns an empty list when the file cannot be read.
/// </summary>
MissionListType Mission_List_Load(std::string const & path);
