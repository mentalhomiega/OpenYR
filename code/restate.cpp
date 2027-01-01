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
#include "_uicontrol.h"
#include "addon.h"
#include "ccfile.h"
#include "ccini.h"
#include "csf.h"
#include "dbgprint.h"
#include "globals.h"
#include "goptions.h"
#include "keyboard.h"
#include "movie.h"
#include "restate.h"
#include "scenario.h"
#include "theme.h"
#include "uicontrol.h"
#include "ui/screens/briefing/uibriefing.h"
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


static bool Is_Blank(std::string const & text)
{
	return(text.find_first_not_of(" \t\r\n") == std::string::npos);
}


// The text of the page: a mission whose briefing is missing or blank says so instead of showing an empty page.
static std::string Page_Text(std::string const & briefing)
{
	return(Is_Blank(briefing) ? std::string("This mission has no briefing.") : briefing);
}


// Shows the text in the page of the menu style in force. The modern page stands over the mission in progress; the original
// one replaces it, so the mission does not count as running meanwhile.
static bool Show_Text(ScenarioClass const & scen, std::string const & text, bool video, UIBriefingButton const & button = {})
{
	if (!Options.IsClassicMenus) {
		return(UI_Briefing_Dialog(scen.Description, text, video, !ScenarioActive, button));
	}

	bool const was_active = ScenarioActive;
	ScenarioActive = false;
	bool const chose_video = UI_Restate_Mission(text.c_str(), video, button);
	ScenarioActive = was_active;
	return(chose_video);
}


static void Show_Page(ScenarioClass * scen, std::string const & text, UIBriefingButton const & button);


/***********************************************************************************************
 * Restate_Mission -- Handles restating the mission objective.                                 *
 *                                                                                             *
 *    This routine will display the mission objective (as text). It will also give the         *
 *    option to redisplay the mission briefing video.                                          *
 *                                                                                             *
 * INPUT:   name  -- The scenario name. This is the unique identifier for the scenario         *
 *                   briefing text as it appears in the "MISSION.INI" file.                    *
 *          skip_blank -- Show no page for a mission without a briefing?                       *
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
void Restate_Mission(ScenarioClass * scen, bool skip_blank)
{
	if (scen == NULL) {
		return;
	}

	// Mental Omega's epilogues have a blank briefing, and their start would wait on an empty page.
	std::string const briefing = Briefing_Text(scen);
	if (skip_blank && Is_Blank(briefing)) {
		return;
	}
	Show_Page(scen, Page_Text(briefing), {});
}


void Show_Starting_Briefing(ScenarioClass * scen)
{
	auto const text = [](std::string const & label) {return(Mission_UI_Text(label).value_or(std::string()));};
	Show_Page(scen, Page_Text(Briefing_Text(scen)), {text(UIControls.BriefingResumeLabel), text(UIControls.BriefingResumeStatusLabel)});
}


// Shows the page, and the briefing movie when the player asks for it.
static void Show_Page(ScenarioClass * scen, std::string const & text, UIBriefingButton const & button)
{
	if (Show_Text(*scen, text, scen->BriefMovie != VQ_NONE, button)) {
		bool const was_active = ScenarioActive;
		ScenarioActive = false;
		Theme.Pause();
		Play_Movie(scen->BriefMovie, THEME_NONE, 1, 1);
		Theme.Resume();
		ScenarioActive = was_active;
	}
	Keyboard->Clear();
}


// The sidebar's briefing button shows the text only, as gamemd's briefing dialog (0x65F520) does.
void Show_Mission_Briefing(ScenarioClass * scen)
{
	if (scen == NULL) {
		return;
	}

	Show_Text(*scen, Page_Text(Briefing_Text(scen)), false);
	Keyboard->Clear();
}
