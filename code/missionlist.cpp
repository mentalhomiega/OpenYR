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
#include <cctype>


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
/// Turns a LongDescription= into text with paragraphs. The client's @ is a line break. The files were also wrapped by hand, so
/// an @ inside a sentence (the next word starts in lower case) is a space when joining is on; a line starts without the spaces
/// that follow its @, and any run of blank lines is one blank line, which is the paragraph break.
/// </summary>
std::string Format_Description(std::string const & raw, bool join_wraps)
{
	std::string text;
	for (std::size_t at = 0; at < raw.size(); at++) {
		if (raw[at] != '@') {
			text.push_back(raw[at]);
			continue;
		}
		bool const wrapped = join_wraps && at + 1 < raw.size() && std::islower((unsigned char)raw[at + 1])
			&& (at == 0 || raw[at - 1] != '@');
		if (wrapped) {
			if (!text.empty() && text.back() != ' ') {
				text.push_back(' ');
			}
		} else {
			text.push_back('\n');
		}
	}

	std::string result;
	int blank = 0;
	for (std::string_view line : Split_Views(text, '\n')) {
		line = Trim_Chars(line, " \t\r");
		if (line.empty()) {
			blank++;
			continue;
		}
		if (!result.empty()) {
			result += (blank > 0) ? "\n\n" : "\n";
		}
		blank = 0;
		result += line;
	}
	return(result);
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
MissionListType Read_List(LobbyIniClass const & ini, bool join_wraps)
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
		mission.Description = Format_Description(ini.Get(entry.Value, "LongDescription"), join_wraps);
		mission.Heading = heading;
		mission.Enabled = Enabled_Value(ini.Get(entry.Value, "Enabled"));
		list.Missions.push_back(mission);
	}
	return(list);
}

}


MissionListType Mission_List_Parse(std::string_view text, bool join_wraps)
{
	LobbyIniClass ini;
	ini.Parse(text);
	return(Read_List(ini, join_wraps));
}


MissionListType Mission_List_Load(std::string const & path, bool join_wraps)
{
	LobbyIniClass ini;
	if (!ini.Load(path)) {
		return(MissionListType());
	}
	return(Read_List(ini, join_wraps));
}


namespace
{

/// <summary>
/// Reads a mod's grouping file. [Groups] values are the headings in the order of their keys; a key of [Missions] is a map file
/// and its value the key of a heading in [Groups], and a map whose value names no heading is passed over. An [Epilogues] key is a
/// map file, its value the movie file, optionally followed by | and the name the Movies list shows. A map with no movie after the = is
/// a scripted cinematic: it is left out of the missions and has no entry in the Movies list.
/// </summary>
MissionGroupsType Read_Groups(LobbyIniClass const & ini)
{
	MissionGroupsType groups;
	LobbyIniClass::SectionType const * const headings = ini.Find("Groups");
	LobbyIniClass::SectionType const * const missions = ini.Find("Missions");
	if (headings != nullptr) {
		for (LobbyIniClass::EntryType const & entry : headings->Entries) {
			groups.Groups.Headings.push_back(entry.Value);
		}
	}

	if (headings != nullptr && missions != nullptr) {
		for (LobbyIniClass::EntryType const & entry : missions->Entries) {
			auto const heading = std::find_if(headings->Entries.begin(), headings->Entries.end(),
				[&entry](LobbyIniClass::EntryType const & found) { return(Equals_No_Case(found.Key, entry.Value)); });
			if (heading == headings->Entries.end()) {
				continue;
			}
			MissionListMissionType mission;
			mission.Scenario = entry.Key;
			mission.Heading = (int)(heading - headings->Entries.begin());
			groups.Groups.Missions.push_back(mission);
		}
	}

	if (LobbyIniClass::SectionType const * const epilogues = ini.Find("Epilogues")) {
		for (LobbyIniClass::EntryType const & entry : epilogues->Entries) {
			MissionEpilogueType epilogue;
			epilogue.Scenario = entry.Key;
			std::size_t const bar = entry.Value.find('|');
			epilogue.Movie = Trimmed(entry.Value.substr(0, bar), TRIM_SPACE_TAB);
			if (bar != std::string::npos) {
				epilogue.Title = Trimmed(entry.Value.substr(bar + 1), TRIM_SPACE_TAB);
			}
			groups.Epilogues.push_back(epilogue);
		}
	}
	return(groups);
}

}


MissionGroupsType Mission_Groups_Parse(std::string_view text)
{
	LobbyIniClass ini;
	ini.Parse(text);
	return(Read_Groups(ini));
}


MissionGroupsType Mission_Groups_Load(std::string const & path)
{
	LobbyIniClass ini;
	if (!ini.Load(path)) {
		return(MissionGroupsType());
	}
	return(Read_Groups(ini));
}
