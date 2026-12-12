/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "deploymentconfig.h"

#include "dbgprint.h"
#include "ini.h"
#include "rawfile.h"

#include <algorithm>

static char const * const ConfigName = "OPENTS.INI";

/*
 * The folders the file itself is looked for in, relative to the data directory.
 */
static char const * const ConfigProbes[] = {"", "INI\\", "MIX\\"};


void DeploymentConfigClass::Read_INI(INIClass const & ini)
{
	SearchPaths = ini.Get_String("Paths", "SearchPaths", SearchPaths.c_str());
	Mods = ini.Get_String("Paths", "Mods", Mods.c_str());
	DataDirectory = ini.Get_String("Paths", "DataDirectory", DataDirectory.c_str());
	UserDirectory = ini.Get_String("Paths", "UserDirectory", UserDirectory.c_str());
	CarryScenarioFile = ini.Get_Bool("Saves", "CarryScenarioFile", CarryScenarioFile);
	Read_Mod_INI(ini);
	SettingsFile = ini.Get_String("Files", "Settings", SettingsFile.c_str());
}


void DeploymentConfigClass::Read_Mod_INI(INIClass const & ini)
{
	RulesFile = ini.Get_String("Files", "Rules", RulesFile.c_str());
	RulesExpansionFile = ini.Get_String("Files", "RulesExpansion", RulesExpansionFile.c_str());
	ArtFile = ini.Get_String("Files", "Art", ArtFile.c_str());
	ArtExpansionFile = ini.Get_String("Files", "ArtExpansion", ArtExpansionFile.c_str());
	RA2ArtFile = ini.Get_String("Files", "RA2Art", RA2ArtFile.c_str());
	RA2RulesFile = ini.Get_String("Files", "RA2Rules", RA2RulesFile.c_str());
	RA2EvaFile = ini.Get_String("Files", "RA2Eva", RA2EvaFile.c_str());
	RA2AudioFile = ini.Get_String("Files", "RA2Audio", RA2AudioFile.c_str());
	AIFile = ini.Get_String("Files", "AI", AIFile.c_str());
	AIExpansionFile = ini.Get_String("Files", "AIExpansion", AIExpansionFile.c_str());
	SoundFile = ini.Get_String("Files", "Sound", SoundFile.c_str());
	SoundExpansionFile = ini.Get_String("Files", "SoundExpansion", SoundExpansionFile.c_str());
	ThemeFile = ini.Get_String("Files", "Theme", ThemeFile.c_str());
	ThemeExpansionFile = ini.Get_String("Files", "ThemeExpansion", ThemeExpansionFile.c_str());
	EvaFile = ini.Get_String("Files", "Eva", EvaFile.c_str());
	BattleFile = ini.Get_String("Files", "Battle", BattleFile.c_str());
	BattleExpansionFile = ini.Get_String("Files", "BattleExpansion", BattleExpansionFile.c_str());
	LanguageRulesFile = ini.Get_String("Files", "LanguageRules", LanguageRulesFile.c_str());
	LanguageRulesExpansionFile = ini.Get_String("Files", "LanguageRulesExpansion", LanguageRulesExpansionFile.c_str());
	MultiplayerRulesFile = ini.Get_String("Files", "MultiplayerRules", MultiplayerRulesFile.c_str());
	MultiplayerRulesExpansionFile = ini.Get_String("Files", "MultiplayerRulesExpansion", MultiplayerRulesExpansionFile.c_str());
	TutorialFile = ini.Get_String("Files", "Tutorial", TutorialFile.c_str());
	UIFile = ini.Get_String("Files", "UI", UIFile.c_str());
	MissionFile = ini.Get_String("Files", "Mission", MissionFile.c_str());
	MapSelectFile = ini.Get_String("Files", "MapSelect", MapSelectFile.c_str());
	TheaterSuffix = ini.Get_String("Files", "TheaterSuffix", TheaterSuffix.c_str());
	KeyboardFile = ini.Get_String("Files", "Keyboard", KeyboardFile.c_str());
	SchemePaletteFile = ini.Get_String("Palettes", "Scheme", SchemePaletteFile.c_str());
	GamePaletteFile = ini.Get_String("Palettes", "Game", GamePaletteFile.c_str());
	ExpandPrefixes = ini.Get_String("Archives", "ExpandPrefix", ExpandPrefixes.c_str());
	CachePrefixes = ini.Get_String("Archives", "CachePrefix", CachePrefixes.c_str());
	ThemeArchive = ini.Get_String("Archives", "Theme", ThemeArchive.c_str());
	FollowMenuButtons = ini.Get_Bool("Menu", "FollowMenuButtons", FollowMenuButtons);
	if (ini.Is_Present("Display", "OriginalGameFont")) {
		OriginalGameFont = ini.Get_Bool("Display", "OriginalGameFont", true);
	}
	if (ini.Is_Present("Display", "SidebarOpacity")) {
		SidebarOpacity = std::clamp(ini.Get_Int("Display", "SidebarOpacity", 0), 0, 100);
	}
	if (ini.Is_Present("Display", "GlyphFallback")) {
		GlyphFallback = ini.Get_Bool("Display", "GlyphFallback", true);
	}
}


/// <summary>
/// Reads the deployment's file. It is read from the disk rather than through the game's
/// file system, so a deployment cannot hide the description of its own layout inside an
/// archive.
/// </summary>
/// <returns>bool; Was a file found?</returns>
bool DeploymentConfigClass::Read_File(char const * directory)
{
	*this = DeploymentConfigClass();

	if (directory == NULL) {
		directory = "";
	}

	for (char const * probe : ConfigProbes) {
		std::string const name = std::string(directory) + probe + ConfigName;
		RawFileClass file(name.c_str());

		if (!file.Is_Available()) {
			continue;
		}

		INIClass ini;
		ini.Load(file);
		Read_INI(ini);

		DebugString("[DeploymentConfig] Read %s.\n", name.c_str());
		return(true);
	}

	return(false);
}
