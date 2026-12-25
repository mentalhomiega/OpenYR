/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2025 Electronic Arts Inc.
 * Copyright 2026 OpenTS contributors
 *
 * Contains material derived from Electronic Arts source code.
 * Modified by OpenTS contributors, 2026.
 * EA's GPLv3 Section 7 additional terms and supplemental warranty
 * disclaimers apply; see LICENSE.md.
 ******************************************************************************/

#include "always.h"

#include "_keyboar.h"
#include "addon.h"
#include "ccfile.h"
#include "ccini.h"
#include "csf.h"
#include "dbgprint.h"
#include "globals.h"
#include "keyboard.h"
#include "movie.h"
#include "restate.h"
#include "scenario.h"
#include "theme.h"
#include "ui/screens/restate/uirestate.h"

#include <cstdio>
#include <cstring>
#include <string>


/*
 * The scenario's briefing: the string table text its MISSIONMD.INI entry names, else the text
 * the scenario holds, else its text in the mission INI, else the string table text that MISSION.INI labels (Red Alert 2's
 * maps). When none of these gives text but
 * MISSIONMD.INI exists, the briefing is the text of the label Brief:Error.
 */
static std::string Briefing_Text(ScenarioClass * scen)
{
	bool has_database;
	std::string const label = Mission_Database_Briefing_Label(scen->ScenarioName, has_database);
	if (!label.empty()) {
		DebugString("Restate: Fetching briefing %s from MissionMD.ini\n", label.c_str());
		return(Mission_Label_Text(label.c_str(), true));
	}

	if (strlen(scen->BriefingText)) {
		DebugString("Restate: Fetching breifing text from %s\n", scen->ScenarioName);
		return(scen->BriefingText);
	}

	char text[sizeof(scen->BriefingText)] = "";
	char buffer[32];
	CCFileClass file;
	if (scen->RequiredAddOn > ADDON_BASE_GAME) {
		sprintf(buffer, "MISSION%1d.INI", scen->RequiredAddOn);
		file.Set_Name(buffer);
	} else {
		file.Set_Name("MISSION.INI");
	}

	if (file.Is_Available() == true) {
		CCINIClass ini;
		ini.Load(file, false);
		DebugString("Restate: Fetching breifing text from Mission.ini\n");

		if (ini.Is_Present(scen->ScenarioName, "Briefing")) {
			ini.Get_String(scen->ScenarioName, "Briefing", "", buffer, sizeof(buffer));
			if (strlen(buffer)) {
				ini.Get_TextBlock(buffer, text, sizeof(text));
			}
		}
	}

	if (text[0] == '\0') {
		std::string const labelled = Mission_Ini_Label_Briefing(scen->ScenarioName);
		if (!labelled.empty()) {
			DebugString("Restate: Fetching briefing label from Mission.ini\n");
			return(labelled);
		}
	}

	if (text[0] == '\0' && has_database) {
		return(Mission_Label_Text("Brief:Error", true));
	}
	return(text);
}


// The briefing text as the page shows it: a mission whose text is missing or blank says so, not an empty page.
static std::string Shown_Briefing_Text(ScenarioClass * scen)
{
	return(Has_Mission_Briefing(scen) ? Briefing_Text(scen) : std::string("This mission has no briefing."));
}


/// <summary>
/// Does the scenario have a briefing to read? A mission without one, such as Mental Omega's epilogues, whose briefing is blank, starts
/// with no briefing page.
/// </summary>
bool Has_Mission_Briefing(ScenarioClass * scen)
{
	return(scen != NULL && Briefing_Text(scen).find_first_not_of(" \t\r\n") != std::string::npos);
}


/***********************************************************************************************
 * Restate_Mission -- Handles restating the mission objective.                                 *
 *                                                                                             *
 *    This routine will display the mission objective (as text). It will also give the         *
 *    option to redisplay the mission briefing video.                                          *
 *                                                                                             *
 * INPUT:   name  -- The scenario name. This is the unique identifier for the scenario         *
 *                   briefing text as it appears in the "MISSION.INI" file.                    *
 *                                                                                             *
 * OUTPUT:  Returns the response from the dialog. This will either be 1 if the video was       *
 *          requested, or 0 if the return to game options button was selected.                 *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/23/1995 JLB : Created.                                                                 *
 *   08/06/1995 JLB : Uses preloaded briefing text.                                            *
 *=============================================================================================*/
void Restate_Mission(ScenarioClass * scen)
{
	if (scen == NULL) {
		return;
	}

	std::string const text = Shown_Briefing_Text(scen);

	bool save_started = ScenarioActive;
	ScenarioActive = false;
	if (UI_Restate_Mission(text.c_str(), scen->BriefMovie != VQ_NONE)) {
		Theme.Pause();
		Play_Movie(scen->BriefMovie, THEME_NONE, 1, 1);
		Theme.Resume();
	}
	ScenarioActive = save_started;
	Keyboard->Clear();
}


// The sidebar's briefing button shows the text only, as gamemd's briefing dialog (0x65F520) does.
void Show_Mission_Briefing(ScenarioClass * scen)
{
	if (scen == NULL) {
		return;
	}

	std::string const text = Shown_Briefing_Text(scen);

	bool save_started = ScenarioActive;
	ScenarioActive = false;
	UI_Restate_Mission(text.c_str(), false);
	ScenarioActive = save_started;
	Keyboard->Clear();
}
