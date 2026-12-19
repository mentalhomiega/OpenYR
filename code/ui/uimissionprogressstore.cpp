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
#include "cdfile.h"
#include "dbgprint.h"
#include "deploymentconfig.h"
#include "ui/uimissionprogress.h"

#include <string>


namespace
{

char const FILE_NAME[] = "MissionProgress.ini";

std::string Path(void)
{
	return(CDFileClass::Write_Path_For(FILE_NAME));
}

void Save_Record(UIMissionProgressClass const & progress)
{
	UI_User_File_Write(Path(), progress.Save());
}

UIMissionProgressClass & Progress(void)
{
	static UIMissionProgressClass progress;
	static bool loaded = false;
	if (!loaded) {
		loaded = true;
		std::string aside;
		UIUserFileLoad const load = UI_User_File_Load_Record(Path(), progress, aside);
		if (load == UIUserFileLoad::SET_ASIDE || load == UIUserFileLoad::SET_ASIDE_FAILED) {
			DebugString("%s could not be read; it was set aside as %s\n", FILE_NAME, aside.empty() ? "(not moved)" : aside.c_str());
		}
	}
	return(progress);
}

}


bool UI_Mission_Progress_In_Force(void)
{
	return(DeploymentConfig.MissionProgress.value_or(true));
}


bool UI_Mission_Is_Won(char const * map_file)
{
	return(map_file != nullptr && Progress().Is_Won(map_file));
}


int UI_Mission_Won_Level(char const * map_file)
{
	return(map_file == nullptr ? UIMissionProgressClass::LEVEL_UNKNOWN : Progress().Level(map_file));
}


void UI_Mission_Won(char const * map_file, int level)
{
	if (map_file != nullptr && Progress().Note_Won(map_file, level)) {
		Save_Record(Progress());
	}
	if (map_file != nullptr) {
		DebugString("Mission progress: %s won on level %d, the hardest on record is %d.\n", map_file, level, Progress().Level(map_file));
	}
}


void UI_Mission_Progress_Forget(void)
{
	Progress().Clear();
	Save_Record(Progress());
}
