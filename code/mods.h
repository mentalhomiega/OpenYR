/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "dbgprint.h"
#include "missionlist.h"
#include "modchoice.h"
#include "rawfile.h"
#include "ui/uimodtheme.h"

#include <filesystem>
#include <string>
#include <vector>

class INIClass;

/*
 * Mod folders hold game files that are found ahead of the game's own. Each may carry a mod.ini
 * naming INI files that are read over the rules, art and AI files.
 */

enum class ModOverlayType {
	RULES,
	ART,
	AI,
	HUD,
};

class ModClass
{
	public:
		// The folder, ending in a separator.
		std::string Folder;

		// The name from mod.ini, or the folder's own name when mod.ini gives none.
		std::string Name;
		std::string Description;

		// [Mod] Version=, empty when mod.ini gives none.
		std::string Version;

		// [Mod] Type= and For=: what the mod is for and the folder name of the mod it goes on (see ModKindType). Declared
		// is set when mod.ini has a Type; a mod without one takes its kind from the mod list.
		ModKindType Kind = ModKindType::ORDINARY;
		std::string For;
		bool Declared = false;

		// The full paths of the files mod.ini names for each overlay; empty when it names none.
		std::string RulesFile;
		std::string ArtFile;
		std::string AIFile;

		// The HUD layout file mod.ini names under [Mod] Hud=, read by hudmod.cpp; not a rules overlay.
		std::string HudFile;

		// The full path of mod.ini; empty when the folder has none.
		std::string ManifestFile;

		// [Lobby] Maps= and Options=: the mod's game modes and game options in the CnCNet client's files, as full
		// paths, and CustomMapModes=, the modes that also offer maps those files do not list. Empty when not named.
		std::string LobbyMapsFile;
		std::string LobbyOptionsFile;
		std::string LobbyCustomMapModes;
		// [Lobby] LegacyMapCode=: whether a mode whose own map code file is missing uses the file its section's
		// CustomIniPath names. On by default.
		bool LobbyLegacyMapCode = true;
		// [Lobby] UnplayableModes=: "disable" lists a mode whose files are missing, greyed out with the reason;
		// "hide" leaves it out of the lobby. Disable by default.
		bool LobbyHideUnplayableModes = false;
		// [Lobby] CoopEnemiesAllied=: whether the computer seats a co-op or challenge map fixes are allies of each other.
		bool LobbyCoopEnemiesAllied = true;
		// [Lobby] CoopMinPlayers=: whether a co-op map needs as many people as its MinPlayers says before a host can start it.
		bool LobbyCoopMinPlayers = true;
		// [Lobby] TidyMapNames=: whether the lobby passes over placeholder map names and gives the words of a name in one
		// case, or made from a file name, capitals. On by default.
		bool LobbyTidyMapNames = true;

		// [Missions] List=: the full path of the client mission list the mission browser shows, or empty for none. Without
		// the key it is INI\BattleClient.ini or INI\Battle.ini in the folder when one is there; List=no turns it off.
		std::string MissionListFile;

		// [Missions] JoinWrappedLines=: whether the list's long descriptions join a line the client's file wrapped inside a sentence.
		// On by default.
		bool MissionListJoinWraps = true;

		// [Missions] Groups=: the full path of the mod's own grouping of its missions (MissionGroupsType in missionlist.h), or empty
		// for none. Without the key it is INI\MissionGroups.ini in the folder when one is there; Groups=no turns it off.
		std::string MissionGroupsFile;

		// For a mission pack, the file whose [Battles] section lists the campaigns it adds, as a full path: [Files] Battle=
		// in the pack's folder, else the pack's mission list when it has one. Empty when the pack names none.
		std::string BattleFile;

		// [MenuTheme]: the look the mod gives the modern menus; empty when the mod declares none.
		UIModTheme MenuTheme;

		std::string const & Overlay(ModOverlayType type) const;
};

std::string Mod_Folder_Name(std::string const & name, std::string const & datadirectory);

ModClass Read_Mod(std::string const & folder);
std::vector<ModClass> Find_Mods(std::string const & datadirectory);

// Records a mod the command line names; Init_Mods adds it after the configured list.
void Add_Command_Line_Mod(char const * name);
std::vector<std::string> const & Command_Line_Mods(void);
// Forgets them, for a start the player asked to run without mods.
void Clear_Command_Line_Mods(void);

/*
 * The mod list is a player's own choice, kept in their settings file as Mods= in [Options]. When
 * that key is present it replaces the list the deployment gives in [Paths] Mods= of OPENTS.INI;
 * when it is absent the deployment's list stands. An INI file cannot hold an empty value, so a
 * choice of no mods is written as a lone comma, which names no mod.
 */
std::string Configured_Mod_List(INIClass const & settings, char const * deploymentlist);
bool Has_Mod_List(INIClass const & settings);
void Put_Mod_List(INIClass & settings, std::string const & list);
void Clear_Mod_List(INIClass & settings);

ModChoiceClass Mod_Choices(char const * list, std::string const & datadirectory);

// The folders in the Mods folders as they are now, for ModChoiceClass::Add_Found.
std::vector<ModChoiceType> Found_Mod_Choices(std::string const & datadirectory);

void Init_Mods(char const * list);

// Gives the mods in force that have no Type in their mod.ini the kind and parent the data files give (Mod_Kinds in
// modinstall.h), and takes the mission packs out of the mods in force (see Installed_Mission_Packs). Call it after Init_Mods.
void Apply_Mod_Kinds(std::vector<ModKindEntryType> const & data);

// Looks for the mission packs of the running game again, after one was installed or removed.
void Find_Mission_Packs(std::vector<ModKindEntryType> const & data);
void Clear_Mods(void);

// The mods in force, in the order they are read; a later one overrides an earlier one. A mission pack is among them, as the
// last, only while its files are in use.
std::vector<ModClass> const & Active_Mods(void);

// The mission packs of the running game: those Mods= or the command line names, then every other one in the Mods folders
// whose For= is an active mod, or that has none while no total conversion runs. A pack's missions have a list of their own,
// and a pack's battle file, mission list and grouping are read apart from the other mods'.
std::vector<ModClass> const & Installed_Mission_Packs(void);

// The pack whose folder this is, or nothing when no installed mission pack has it.
ModClass const * Installed_Mission_Pack(std::string const & folder);

// Makes the pack with this folder the last of the mods in force and its folder the first that is searched, or no pack for an
// empty folder. Only packcontent.cpp calls it, which changes the archives with it.
void Use_Mission_Pack(std::string const & folder);
std::string const & Mission_Pack_In_Use(void);

// The client mission list of the last active mod that has one, other than a mission pack, or an empty string.
std::string Active_Mission_List_File(void);

// Whether the mod that gave the mission list wants its wrapped description lines joined.
bool Active_Mission_List_Joins_Wraps(void);

// The grouping file of the last active mod that has one, other than a mission pack, or an empty string.
std::string Active_Mission_Groups_File(void);

// The epilogues the active grouping file declares, which the Movies list offers; empty when there is none.
std::vector<MissionEpilogueType> Active_Mission_Epilogues(void);

// Whether the active grouping file declares the map as an epilogue, a map the Movies list offers and no mission list does.
// With the folder of a mission pack, the pack's own grouping file answers.
bool Mission_Is_Epilogue(char const * scenario, std::string const & pack_folder = std::string());

/*
 * Makes the file names and archive prefixes the active mods give in [Files], [Palettes] and
 * [Archives] of their mod.ini the ones in force, in mod order, so that a later mod's key wins.
 * Call it once, after Init_Mods.
 */
void Apply_Mod_Files(class DeploymentConfigClass & config);

// The mods in force as their folders' own names, comma separated in the order they are read.
std::string Active_Mod_List(void);
// The same form of a list, without the installed mission packs. Which of them were installed changes nothing outside a pack's
// own missions.
std::string Mod_List_Without_Packs(std::string const & list);
// The mods in force as the title screen names them, each with its version when its mod.ini gives one; empty when none is.
std::string Active_Mod_Titles(void);


/*
 * Reads each active mod's overlay of the type over the database, in mod order, and logs each
 * file read. An overlay is opened by its full path, so a mod that lacks the file never reads
 * a file of the same name from another directory or an archive.
 */
template<class INI>
void Load_Mod_Overlays(ModOverlayType type, INI & ini)
{
	for (ModClass const & mod : Active_Mods()) {
		std::string const & path = mod.Overlay(type);
		if (path.empty()) {
			continue;
		}

		RawFileClass file(path.c_str());
		if (!file.Is_Available()) {
			DebugString("[Mods] %s: %s not found.\n", mod.Name.c_str(), path.c_str());
			continue;
		}

		ini.Load(file, false);
		DebugString("[Mods] %s: read %s.\n", mod.Name.c_str(), path.c_str());
	}
}
