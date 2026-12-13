/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "ccini.h"
#include "cncnet/cncnetsession.h"
#include "ui/uicncnetignore.h"
#include "ui/uiuserini.h"

#include <vector>


namespace
{

char const FILE_NAME[] = "CnCNetIgnore.ini";
char const SECTION[] = "Ignored";

}


CnCNetIgnoreListClass & UI_CnCNet_Ignored(void)
{
	static CnCNetIgnoreListClass list;
	static bool loaded = false;
	if (!loaded) {
		loaded = true;
		CCINIClass ini;
		if (UI_User_Ini_Load(ini, FILE_NAME)) {
			std::vector<std::string> names;
			for (int index = 0; index < ini.Entry_Count(SECTION); index++) {
				names.push_back(ini.Get_String(SECTION, ini.Get_Entry(SECTION, index), ""));
			}
			list.Assign(names);
		}
	}
	return(list);
}


void UI_CnCNet_Ignore_Save(void)
{
	CCINIClass ini;
	// A file with no entry at all would be a write of nothing, which keeps the old file; the format number keeps it a write.
	ini.Put_Int("Format", "Version", 1);
	int number = 0;
	for (std::string const & nick : UI_CnCNet_Ignored().Names()) {
		ini.Put_String(SECTION, std::to_string(++number).c_str(), nick.c_str());
	}
	UI_User_Ini_Save(ini, FILE_NAME);
}


bool UI_CnCNet_Set_Ignored(CnCNetSessionClass & session, std::string const & nick, bool ignored)
{
	CnCNetIgnoreListClass & list = UI_CnCNet_Ignored();
	if (ignored) {
		list.Add(nick);
	} else {
		list.Remove(nick);
	}
	UI_CnCNet_Ignore_Save();
	session.Set_Ignored(list);
	return(list.Contains(nick));
}
