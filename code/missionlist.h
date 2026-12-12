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
/// <param name="join_wraps">True to join a line that the client's file wrapped inside a sentence (an @ followed by a lower case
/// letter) into one line, so a briefing shows its sentences whole; false keeps every @ as a line break.</param>
MissionListType Mission_List_Parse(std::string_view text, bool join_wraps = true);

/// <summary>
/// Reads the mission list from a file. Returns an empty list when the file cannot be read.
/// </summary>
MissionListType Mission_List_Load(std::string const & path, bool join_wraps = true);


/// <summary>
/// An epilogue the mod declares: a map that only ends the game, which the game offers as a movie to watch rather than a mission.
/// </summary>
struct MissionEpilogueType
{
	/// The epilogue's map file, from the key; the browser leaves the campaign that starts it out.
	std::string Scenario;

	/// The movie file the Movies list plays for it, extension included; empty for a map with no movie, which is listed nowhere.
	std::string Movie;

	/// The name the Movies list shows; empty when the file gives none.
	std::string Title;
};


/// <summary>
/// A mod's own grouping of its missions, read from the file mod.ini's [Missions] Groups= names (INI/MissionGroups.ini by
/// default). [Groups] numbers the group headings in order, [Missions] gives each map file its heading's number and keeps the
/// order of the keys, and [Epilogues] lists the maps that are not missions.
/// </summary>
struct MissionGroupsType
{
	/// The headings and the missions that name one, as a mission list with no names or descriptions of its own.
	MissionListType Groups;
	std::vector<MissionEpilogueType> Epilogues;

	bool Is_Empty(void) const {return(Groups.Missions.empty() && Epilogues.empty());}
};

MissionGroupsType Mission_Groups_Parse(std::string_view text);

/// <summary>
/// Reads the grouping from a file. Returns an empty one when the file cannot be read.
/// </summary>
MissionGroupsType Mission_Groups_Load(std::string const & path);
