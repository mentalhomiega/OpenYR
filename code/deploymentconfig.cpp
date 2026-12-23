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
#include "strutil.h"

#include <algorithm>
#include <cstdio>

static char const * const ConfigName = "OPENTS.INI";

// The colour of a mod's tint as 0xRRGGBB, written #rrggbb or as red,green,blue from 0 to 255.
std::optional<unsigned> Parse_Accent(std::string const & text)
{
	unsigned hex = 0;
	int red = 0;
	int green = 0;
	int blue = 0;
	if (text.size() == 7 && text[0] == '#' && std::sscanf(text.c_str() + 1, "%6x", &hex) == 1) {
		return(hex);
	}
	if (std::sscanf(text.c_str(), "%d , %d , %d", &red, &green, &blue) == 3 && red >= 0 && red <= 255 && green >= 0 && green <= 255 && blue >= 0 && blue <= 255) {
		return((unsigned)(red << 16 | green << 8 | blue));
	}
	return(std::nullopt);
}

namespace {

// Adds the tints a mod's [Menu] Tints= names, or changes the ones an earlier mod added.
void Read_Menu_Tints(INIClass const & ini, std::vector<DeploymentConfigClass::MenuTintConfig> & tints)
{
	for (std::string const & id : Split_List(ini.Get_String("Menu", "Tints", ""), ',', TRIM_SPACE_TAB, true)) {
		std::string const section = "MenuTint." + id;
		DeploymentConfigClass::MenuTintConfig tint;
		auto known = std::find_if(tints.begin(), tints.end(), [&](auto const & other) { return(Equals_No_Case(other.Id, id)); });
		if (known != tints.end()) {
			tint = *known;
		}
		tint.Id = id;
		tint.Name = ini.Get_String(section.c_str(), "Name", tint.Name.empty() ? id.c_str() : tint.Name.c_str());
		tint.Logo = ini.Get_String(section.c_str(), "Logo", tint.Logo.c_str());
		if (ini.Is_Present(section.c_str(), "Accent")) {
			tint.Accent = Parse_Accent(Trimmed(ini.Get_String(section.c_str(), "Accent", ""), TRIM_SPACE_TAB));
			if (!tint.Accent.has_value()) {
				DebugString("[DeploymentConfig] Menu tint %s: Accent must be #rrggbb or red,green,blue.\n", id.c_str());
			}
		}
		if (known != tints.end()) {
			*known = tint;
		} else {
			tints.push_back(tint);
		}
	}
}

}	// namespace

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
	Read_Menu_Tints(ini, MenuTints);
	if (ini.Is_Present("Display", "OriginalGameFont")) {
		OriginalGameFont = ini.Get_Bool("Display", "OriginalGameFont", true);
	}
	if (ini.Is_Present("Display", "SidebarOpacity")) {
		SidebarOpacity = std::clamp(ini.Get_Int("Display", "SidebarOpacity", 0), 0, 100);
	}
	if (ini.Is_Present("Display", "GlyphFallback")) {
		GlyphFallback = ini.Get_Bool("Display", "GlyphFallback", true);
	}
	if (ini.Is_Present("Lobby", "Sounds")) {
		LobbySounds = ini.Get_Bool("Lobby", "Sounds", true);
	}
	if (ini.Is_Present("Lobby", "MapFavorites")) {
		MapFavorites = ini.Get_Bool("Lobby", "MapFavorites", true);
	}
	LoadScreenSideFill = ini.Get_Bool("LoadScreen", "SideFill", LoadScreenSideFill);
	LoadScreenFillBlur = std::clamp(ini.Get_Int("LoadScreen", "SideFillBlur", LoadScreenFillBlur), 1, 25);
	LoadScreenFillBrightness = std::clamp(ini.Get_Int("LoadScreen", "SideFillBrightness", LoadScreenFillBrightness), 0, 100);
	LoadScreenHiRes = ini.Get_Bool("LoadScreen", "HiResPictures", LoadScreenHiRes);
	LoadScreenNativeBars = ini.Get_Bool("LoadScreen", "NativeBars", LoadScreenNativeBars);
	LoadScreenNativeFlags = ini.Get_Bool("LoadScreen", "NativeFlags", LoadScreenNativeFlags);
	if (ini.Is_Present("Missions", "Progress")) {
		MissionProgress = ini.Get_Bool("Missions", "Progress", true);
	}
	if (ini.Is_Present("Missions", "RedAlert2")) {
		RA2Missions = ini.Get_Bool("Missions", "RedAlert2", true);
	}
	if (ini.Is_Present("Missions", "YurisRevenge")) {
		YRMissions = ini.Get_Bool("Missions", "YurisRevenge", true);
	}
	if (ini.Is_Present("Missions", "RedAlert2Rules")) {
		RA2MissionRules = ini.Get_Bool("Missions", "RedAlert2Rules", true);
	}
	if (ini.Is_Present("Lobby", "Spectators")) {
		LobbySpectators = ini.Get_Bool("Lobby", "Spectators", true);
	}
	LateSpectatorDelay = std::clamp(ini.Get_Int("Lobby", "LateSpectatorDelay", LateSpectatorDelay), 0, LATE_SPECTATOR_DELAY_MAX);
	if (ini.Is_Present("Lobby", "Presets")) {
		LobbyPresets = ini.Get_Bool("Lobby", "Presets", true);
	}
	static char const * const cue_keys[4] = {"SoundJoin", "SoundLeave", "SoundMessage", "SoundStart"};
	for (int cue = 0; cue < 4; cue++) {
		if (ini.Is_Present("Lobby", cue_keys[cue])) {
			LobbySoundNames[cue] = ini.Get_String("Lobby", cue_keys[cue], "");
		}
	}
}


// Whether the game reads the rules file Yuri's Revenge ships, which a total conversion replaces with its own.
static bool Reads_Stock_Rules(DeploymentConfigClass const & config)
{
	return(Equals_No_Case(config.RulesFile, DeploymentConfigClass().RulesFile));
}


static bool Reads_Stock_Campaigns(DeploymentConfigClass const & config)
{
	return(Reads_Stock_Rules(config) && Equals_No_Case(config.BattleFile, DeploymentConfigClass().BattleFile));
}


bool DeploymentConfigClass::Offers_RA2_Missions(void) const
{
	return(RA2Missions.value_or(Reads_Stock_Campaigns(*this)));
}


bool DeploymentConfigClass::Offers_YR_Missions(void) const
{
	return(YRMissions.value_or(Reads_Stock_Campaigns(*this)));
}


bool DeploymentConfigClass::Gives_RA2_Mission_Rules(void) const
{
	return(RA2MissionRules.value_or(Reads_Stock_Rules(*this)));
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
