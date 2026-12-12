/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Where the map favourites live: MapFavorites.ini in the user folder, with a [Favorites] and a [Recent] section of numbered
// file names.

#include "always.h"

#include "_deploymentconfig.h"
#include "ccini.h"
#include "deploymentconfig.h"
#include "goptions.h"
#include "ui/uimapfavs.h"
#include "ui/uiuserini.h"


namespace
{

char const FILE_NAME[] = "MapFavorites.ini";

std::vector<std::string> Read_List(CCINIClass const & ini, char const * section)
{
	std::vector<std::string> names;
	for (int index = 0; index < ini.Entry_Count(section); index++) {
		std::string const file = ini.Get_String(section, ini.Get_Entry(section, index), "");
		if (!file.empty()) {
			names.push_back(file);
		}
	}
	return(names);
}

void Write_List(CCINIClass & ini, char const * section, std::vector<std::string> const & names)
{
	for (size_t index = 0; index < names.size(); index++) {
		ini.Put_String(section, std::to_string(index + 1).c_str(), names[index].c_str());
	}
}

}


bool UI_Map_Favorites_In_Force(void)
{
	return(DeploymentConfig.MapFavorites.value_or(Options.MapFavorites));
}


UIMapFavoritesClass & UI_Map_Favorites(void)
{
	static UIMapFavoritesClass lists;
	static bool loaded = false;
	if (!loaded) {
		loaded = true;
		CCINIClass ini;
		if (UI_User_Ini_Load(ini, FILE_NAME)) {
			lists.Assign(Read_List(ini, "Favorites"), Read_List(ini, "Recent"));
		}
	}
	return(lists);
}


void UI_Map_Favorites_Save(void)
{
	UIMapFavoritesClass const & lists = UI_Map_Favorites();
	CCINIClass ini;
	// A file with no entry at all would be a write of nothing, which keeps the old file; the format number keeps it a write.
	ini.Put_Int("Format", "Version", 1);
	Write_List(ini, "Favorites", lists.Favorites());
	Write_List(ini, "Recent", lists.Recent());
	UI_User_Ini_Save(ini, FILE_NAME);
}


void UI_Map_Played(char const * file)
{
	if (file != nullptr && file[0] != '\0' && UI_Map_Favorites_In_Force()) {
		UI_Map_Favorites().Note_Played(file);
		UI_Map_Favorites_Save();
	}
}
