/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "_deploymentconfig.h"
#include "ccini.h"
#include "deploymentconfig.h"
#include "goptions.h"
#include "strutil.h"
#include "ui/uimissionprogress.h"
#include "ui/uiuserini.h"

#include <set>
#include <string>


namespace
{

char const FILE_NAME[] = "MissionProgress.ini";

std::set<std::string> & Won_Maps(void)
{
	static std::set<std::string> won;
	static bool loaded = false;
	if (!loaded) {
		loaded = true;
		CCINIClass ini;
		if (UI_User_Ini_Load(ini, FILE_NAME)) {
			for (int index = 0; index < ini.Entry_Count("Won"); index++) {
				won.insert(Lower(ini.Get_String("Won", ini.Get_Entry("Won", index), "")));
			}
		}
	}
	return(won);
}

}


bool UI_Mission_Progress_In_Force(void)
{
	return(DeploymentConfig.MissionProgress.value_or(Options.MissionProgress));
}


bool UI_Mission_Is_Won(char const * map_file)
{
	return(map_file != nullptr && Won_Maps().count(Lower(map_file)) != 0);
}


void UI_Mission_Won(char const * map_file)
{
	if (map_file == nullptr || map_file[0] == '\0' || !Won_Maps().insert(Lower(map_file)).second) {
		return;
	}
	CCINIClass ini;
	ini.Put_Int("Format", "Version", 1);
	int number = 0;
	for (std::string const & map : Won_Maps()) {
		ini.Put_String("Won", std::to_string(++number).c_str(), map.c_str());
	}
	UI_User_Ini_Save(ini, FILE_NAME);
}


void UI_Mission_Progress_Forget(void)
{
	Won_Maps().clear();
	CCINIClass ini;
	ini.Put_Int("Format", "Version", 1);
	UI_User_Ini_Save(ini, FILE_NAME);
}
