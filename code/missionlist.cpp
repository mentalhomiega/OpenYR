/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "missionlist.h"

#include "lobbymodes.h"
#include "strutil.h"

#include <algorithm>


namespace
{

// The client reads a boolean as true, yes or 1 in any case; Enabled= defaults to true.
bool Enabled_Value(std::string const & text)
{
	if (text.empty()) {
		return(true);
	}
	return(Equals_No_Case(text, "true") || Equals_No_Case(text, "yes") || text == "1");
}


// The client's files draw a heading as ---- Title ----; the browser's header does not need the dashes.
std::string Heading_Text(std::string const & description)
{
	return(Trimmed(description, " \t-"));
}


/// <summary>
/// Reads the [Battles] list as the CnCNet client's campaign selector does (CampaignSelector.ParseBattleIni and
/// Mission in DXMainClient of CnCNet/xna-cncnet-client). Each value of [Battles] names a section, in key order; a
/// value that names no section is passed over. A section without Scenario= is a heading, whose Description= is its
/// text, and a blank one is a spacer. Any other section is a mission: Description= is its name (the client's
/// fallback is "Undefined mission"), LongDescription= its text with @ for a line break, and Enabled=no keeps it
/// from starting. The missions after a heading belong to it; those before the first heading get the heading
/// "Missions".
/// </summary>
MissionListType Read_List(LobbyIniClass const & ini)
{
	MissionListType list;
	LobbyIniClass::SectionType const * const battles = ini.Find("Battles");
	if (battles == nullptr) {
		return(list);
	}

	int heading = -1;
	for (LobbyIniClass::EntryType const & entry : battles->Entries) {
		if (ini.Find(entry.Value) == nullptr) {
			continue;
		}

		std::string const scenario = Trimmed(ini.Get(entry.Value, "Scenario"), TRIM_SPACE_TAB);
		std::string const title = Trimmed(ini.Get(entry.Value, "Description", "Undefined mission"), TRIM_SPACE_TAB);
		if (scenario.empty()) {
			std::string const heading_text = Heading_Text(title);
			if (!heading_text.empty()) {
				list.Headings.push_back(heading_text);
				heading = (int)list.Headings.size() - 1;
			}
			continue;
		}

		if (heading < 0) {
			list.Headings.push_back("Missions");
			heading = 0;
		}

		MissionListMissionType mission;
		mission.Scenario = scenario;
		mission.Title = title;
		mission.Description = ini.Get(entry.Value, "LongDescription");
		std::replace(mission.Description.begin(), mission.Description.end(), '@', '\n');
		mission.Heading = heading;
		mission.Enabled = Enabled_Value(ini.Get(entry.Value, "Enabled"));
		list.Missions.push_back(mission);
	}
	return(list);
}

}


MissionListType Mission_List_Parse(std::string_view text)
{
	LobbyIniClass ini;
	ini.Parse(text);
	return(Read_List(ini));
}


MissionListType Mission_List_Load(std::string const & path)
{
	LobbyIniClass ini;
	if (!ini.Load(path)) {
		return(MissionListType());
	}
	return(Read_List(ini));
}
