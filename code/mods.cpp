/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "mods.h"

#include "cdfile.h"
#include "deploymentconfig.h"
#include "dbgprint.h"
#include "gamedirs.h"
#include "ini.h"
#include "lobbymodes.h"
#include "rawfile.h"
#include "strutil.h"

#include <algorithm>
#include <iterator>
#include <filesystem>
#include <initializer_list>
#include <system_error>

static char const * const ModsFolder = "Mods";
static char const * const ManifestName = "mod.ini";

static std::vector<std::string> CommandLineMods;
static std::vector<ModClass> Mods;


std::string const & ModClass::Overlay(ModOverlayType type) const
{
	switch (type) {
		case ModOverlayType::ART:
			return(ArtFile);

		case ModOverlayType::AI:
			return(AIFile);

		case ModOverlayType::HUD:
			return(HudFile);

		case ModOverlayType::RULES:
		default:
			return(RulesFile);
	}
}


/// <summary>
/// The folders whose Mods folder is searched, first one first: the game's own folder, then the
/// data directory when it is a different one. The game's own folder is written empty, as
/// everything the game names beside itself is.
/// </summary>
static std::vector<std::string> Mod_Roots(std::string const & datadirectory)
{
	std::vector<std::string> roots;
	roots.push_back(std::string());
	if (!datadirectory.empty()) {
		roots.push_back(datadirectory);
	}
	return(roots);
}


static std::string Mods_Path(std::string const & root, std::string const & trimmed)
{
	return(Terminate_Path(root + ModsFolder + (char)std::filesystem::path::preferred_separator + trimmed));
}


/// <summary>
/// Names the folder a mod is read from. A path with a drive or a root is used as written. Anything
/// else names a folder inside a Mods folder: the one in the game's own folder when it holds the
/// mod, otherwise the one in the data directory, found or not. A mod that sits in both places is
/// read from the game's own folder, so the folder that holds the game wins over an older copy.
/// </summary>
/// <param name="name">The mod as the list or the command line names it.</param>
/// <param name="datadirectory">The data directory, empty or ending in a separator.</param>
/// <returns>The folder, ending in a separator.</returns>
std::string Mod_Folder_Name(std::string const & name, std::string const & datadirectory)
{
	std::string const trimmed = Trimmed(name, TRIM_SPACE_TAB);

	if (std::filesystem::path(trimmed).has_root_path()) {
		return(Terminate_Path(trimmed));
	}

	std::vector<std::string> const roots = Mod_Roots(datadirectory);
	for (std::string const & root : roots) {
		std::string const folder = Mods_Path(root, trimmed);
		std::error_code error;
		if (std::filesystem::is_directory(folder, error)) {
			return(folder);
		}
	}

	return(Mods_Path(roots.back(), trimmed));
}


/// <summary>
/// The folder of the same name in a later place that the one Mod_Folder_Name picked hides, or an
/// empty string when there is none.
/// </summary>
static std::string Hidden_Mod_Folder(std::string const & name, std::string const & datadirectory)
{
	std::string const trimmed = Trimmed(name, TRIM_SPACE_TAB);
	if (std::filesystem::path(trimmed).has_root_path() || datadirectory.empty()) {
		return(std::string());
	}

	std::string const first = Mods_Path(std::string(), trimmed);
	std::string const second = Mods_Path(datadirectory, trimmed);
	std::error_code error;
	if (std::filesystem::is_directory(first, error) && std::filesystem::is_directory(second, error)) {
		return(second);
	}
	return(std::string());
}


void Add_Command_Line_Mod(char const * name)
{
	if (name != NULL) {
		CommandLineMods.push_back(name);
	}
}


std::vector<std::string> const & Command_Line_Mods(void)
{
	return(CommandLineMods);
}


void Clear_Command_Line_Mods(void)
{
	CommandLineMods.clear();
}


static std::string Overlay_Path(INIClass const & ini, std::string const & folder, char const * key, char const * section = "Mod")
{
	std::string const file = Trimmed(ini.Get_String(section, key), TRIM_SPACE_TAB);
	return(file.empty() ? file : folder + file);
}


/// <summary>
/// A mission file of a mod: the path [Missions] gives under key, nothing for no, or else the first of the default file names
/// the folder holds. The mission list defaults to the client's own file name, INI\BattleClient.ini (Mental Omega) or
/// INI\Battle.ini, and the grouping to INI\MissionGroups.ini.
/// </summary>
static std::string Mission_File_Path(INIClass const & ini, std::string const & folder, char const * key, std::initializer_list<char const *> defaults)
{
	std::string const named = Trimmed(ini.Get_String("Missions", key), TRIM_SPACE_TAB);
	if (Equals_No_Case(named, "no") || Equals_No_Case(named, "off") || Equals_No_Case(named, "false")) {
		return(std::string());
	}
	if (!named.empty()) {
		return(folder + named);
	}

	for (char const * file : defaults) {
		std::error_code error;
		if (std::filesystem::is_regular_file(std::filesystem::path(folder + file), error)) {
			return(folder + file);
		}
	}
	return(std::string());
}


static void Read_Manifest(ModClass & mod)
{
	mod.Name = Mod_Folder_Own_Name(mod.Folder);

	std::string const manifest = mod.Folder + ManifestName;
	RawFileClass file(manifest.c_str());
	if (!file.Is_Available()) {
		return;
	}

	mod.ManifestFile = manifest;

	INIClass ini;
	ini.Load(file, false);

	std::string const name = Trimmed(ini.Get_String("Mod", "Name"), TRIM_SPACE_TAB);
	if (!name.empty()) {
		mod.Name = name;
	}
	mod.Description = ini.Get_String("Mod", "Description");
	mod.Version = Trimmed(ini.Get_String("Mod", "Version"), TRIM_SPACE_TAB);
	std::string const type = Trimmed(ini.Get_String("Mod", "Type"), TRIM_SPACE_TAB);
	std::string const parent = Trimmed(ini.Get_String("Mod", "For"), TRIM_SPACE_TAB);
	mod.Declared = !type.empty();
	mod.Kind = Mod_Kind_From_Text(type);
	if (mod.Kind == ModKindType::SUBMOD || mod.Kind == ModKindType::MISSIONS) {
		mod.For = parent;
	}
	mod.RulesFile = Overlay_Path(ini, mod.Folder, "Rules");
	mod.ArtFile = Overlay_Path(ini, mod.Folder, "Art");
	mod.AIFile = Overlay_Path(ini, mod.Folder, "AI");
	mod.HudFile = Overlay_Path(ini, mod.Folder, "Hud");
	mod.LobbyMapsFile = Overlay_Path(ini, mod.Folder, "Maps", "Lobby");
	mod.LobbyOptionsFile = Overlay_Path(ini, mod.Folder, "Options", "Lobby");
	mod.LobbyCustomMapModes = ini.Get_String("Lobby", "CustomMapModes");
	mod.LobbyLegacyMapCode = ini.Get_Bool("Lobby", "LegacyMapCode", true);
	mod.LobbyHideUnplayableModes = Equals_No_Case(ini.Get_String("Lobby", "UnplayableModes"), "hide");
	mod.LobbyCoopEnemiesAllied = ini.Get_Bool("Lobby", "CoopEnemiesAllied", true);
	mod.LobbyCoopMinPlayers = ini.Get_Bool("Lobby", "CoopMinPlayers", true);
	mod.LobbyTidyMapNames = ini.Get_Bool("Lobby", "TidyMapNames", true);
	mod.MissionListFile = Mission_File_Path(ini, mod.Folder, "List", {"INI/BattleClient.ini", "INI/Battle.ini"});
	mod.MissionListJoinWraps = ini.Get_Bool("Missions", "JoinWrappedLines", true);
	mod.MissionGroupsFile = Mission_File_Path(ini, mod.Folder, "Groups", {"INI/MissionGroups.ini"});
	std::string const battle = Trimmed(ini.Get_String("Files", "Battle"), TRIM_SPACE_TAB);
	std::error_code battle_error;
	mod.BattleFile = !battle.empty() && std::filesystem::is_regular_file(std::filesystem::path(mod.Folder + battle), battle_error)
		? mod.Folder + battle : mod.MissionListFile;
	mod.MenuTheme = UI_Mod_Theme_Read(ini, mod.Folder);
}


/// <summary>
/// Describes the mod in a folder from its mod.ini. Without mod.ini, or for a folder that does
/// not exist, the mod takes the folder's own name and has no description or overlays.
/// </summary>
/// <param name="folder">The folder, ending in a separator.</param>
ModClass Read_Mod(std::string const & folder)
{
	ModClass mod;
	mod.Folder = folder;
	Read_Manifest(mod);
	return(mod);
}


/// <summary>
/// Lists every folder in the Mods folders, the game's own first and then the data directory's, ordered
/// by folder name without regard to case, each described as Read_Mod describes it. A name found in both
/// places is listed once, from the game's own folder. Files in a Mods folder are passed over, and a
/// missing Mods folder gives an empty list.
/// </summary>
/// <param name="datadirectory">The data directory, empty or ending in a separator.</param>
std::vector<ModClass> Find_Mods(std::string const & datadirectory)
{
	std::vector<ModClass> mods;

	for (std::string const & root : Mod_Roots(datadirectory)) {
		std::error_code error;
		std::filesystem::directory_iterator entry(root + ModsFolder, error);
		std::filesystem::directory_iterator const end;

		for (; !error && entry != end; entry.increment(error)) {
			std::error_code kind;
			if (!entry->is_directory(kind)) {
				continue;
			}

			std::string const own = entry->path().filename().string();
			if (Is_Mod_Staging_Folder(own)) {
				continue;
			}
			bool const listed = std::any_of(mods.begin(), mods.end(), [&](ModClass const & mod) {
				return(_stricmp(Mod_Folder_Own_Name(mod.Folder).c_str(), own.c_str()) == 0);
			});
			if (!listed) {
				mods.push_back(Read_Mod(Terminate_Path(entry->path().string())));
			}
		}
	}

	std::sort(mods.begin(), mods.end(), [](ModClass const & left, ModClass const & right) {
		return(_stricmp(Mod_Folder_Own_Name(left.Folder).c_str(), Mod_Folder_Own_Name(right.Folder).c_str()) < 0);
	});

	return(mods);
}


static ModChoiceType Choice_Of(ModClass const & mod, std::string const & entry)
{
	ModChoiceType choice;
	choice.Entry = entry;
	choice.Folder = mod.Folder;
	choice.Name = mod.Name;
	choice.Description = mod.Description;
	choice.Kind = mod.Kind;
	choice.For = mod.For;
	choice.Declared = mod.Declared;
	choice.ChangesRules = !mod.RulesFile.empty();
	return(choice);
}


static std::vector<ModChoiceType> Named_Choices(std::vector<std::string> const & names, std::string const & datadirectory)
{
	std::vector<ModChoiceType> choices;

	for (std::string const & name : names) {
		std::string const entry = Trimmed(name, TRIM_SPACE_TAB);
		if (entry.empty()) {
			continue;
		}

		std::string const folder = Mod_Folder_Name(entry, datadirectory);
		ModChoiceType choice = Choice_Of(Read_Mod(folder), entry);

		std::error_code error;
		choice.Found = std::filesystem::is_directory(folder, error);
		choices.push_back(choice);
	}

	return(choices);
}


static char const * const SettingsSection = "Options";
static char const * const SettingsKey = "Mods";


bool Has_Mod_List(INIClass const & settings)
{
	return(settings.Is_Present(SettingsSection, SettingsKey));
}


void Clear_Mod_List(INIClass & settings)
{
	settings.Clear(SettingsSection, SettingsKey);
}


/// <summary>
/// Gives the mod list in force before the command line adds to it: the player's Mods= in
/// [Options] of their settings when it is present, otherwise the deployment's own list.
/// </summary>
std::string Configured_Mod_List(INIClass const & settings, char const * deploymentlist)
{
	return(settings.Get_String(SettingsSection, SettingsKey, deploymentlist != NULL ? deploymentlist : ""));
}


/// <summary>
/// Sets the player's Mods= in the settings, leaving every other key as it is. An empty list
/// is stored as a lone comma, since the file cannot carry an empty value, so that the key
/// stays and an empty choice still overrides the deployment's list.
/// </summary>
void Put_Mod_List(INIClass & settings, std::string const & list)
{
	settings.Put_String(SettingsSection, SettingsKey, Mod_List_Setting(list).c_str());
}


std::vector<ModChoiceType> Found_Mod_Choices(std::string const & datadirectory)
{
	std::vector<ModChoiceType> found;
	for (ModClass const & mod : Find_Mods(datadirectory)) {
		found.push_back(Choice_Of(mod, Mod_Folder_Own_Name(mod.Folder)));
	}
	return(found);
}


/// <summary>
/// Gathers what the Mods screen offers: the mods the list names, those the command line
/// names, and every folder in the Mods folder of the data directory. A folder found there
/// that neither names is offered by its folder's own name.
/// </summary>
/// <param name="list">The comma separated mod list Mods= holds.</param>
/// <param name="datadirectory">The data directory, empty or ending in a separator.</param>
ModChoiceClass Mod_Choices(char const * list, std::string const & datadirectory)
{
	return(ModChoiceClass(Named_Choices(Parse_Mod_List(list), datadirectory), Named_Choices(CommandLineMods, datadirectory), Found_Mod_Choices(datadirectory)));
}


static bool Is_Listed(std::string const & folder)
{
	for (ModClass const & mod : Mods) {
		if (_stricmp(mod.Folder.c_str(), folder.c_str()) == 0) {
			return(true);
		}
	}

	return(false);
}


static void Log_Overlay(char const * what, std::string const & path)
{
	if (!path.empty()) {
		DebugString("[Mods]   %s overlay %s\n", what, path.c_str());
	}
}


/// <summary>
/// Adds the folders the mod's lobby map list names to the search, such as Mental Omega's MapsMO\Standard. A map is
/// opened by its file name alone, so a map below the top of the mod folder is found only this way.
/// </summary>
static void Add_Map_Folders(ModClass const & mod)
{
	LobbyIniClass maps;
	if (mod.LobbyMapsFile.empty() || !maps.Load(mod.LobbyMapsFile)) {
		return;
	}

	for (std::string const & relative : Lobby_Map_Folders(maps)) {
		std::string folder = mod.Folder + relative;
		std::replace(folder.begin(), folder.end(), '/', (char)std::filesystem::path::preferred_separator);
		std::error_code error;
		if (std::filesystem::is_directory(folder, error)) {
			CDFileClass::Add_Priority_Drive(folder.c_str());
			DebugString("[Mods] Maps are also read from %s\n", folder.c_str());
		}
	}
}


/// <summary>
/// Makes the mods the list names, followed by those the command line names, the mods in force.
/// Each mod's folder is searched for game files ahead of the game's own directories, a later
/// mod's ahead of an earlier one's. A mod whose folder does not exist is logged and skipped,
/// and a folder named a second time keeps its first place.
/// </summary>
/// <param name="list">The comma separated mod list from the deployment's configuration.</param>
void Apply_Mod_Kinds(std::vector<ModKindEntryType> const & data)
{
	for (ModClass & mod : Mods) {
		if (mod.Declared) {
			continue;
		}
		std::string const own = Mod_Folder_Own_Name(mod.Folder);
		auto const same = std::find_if(data.begin(), data.end(), [&own](ModKindEntryType const & entry) { return(_stricmp(entry.Folder.c_str(), own.c_str()) == 0); });
		if (same != data.end()) {
			mod.Kind = same->Kind;
			mod.For = same->For;
		}
	}
}


// The search order the mods gave, kept while Use_Campaign_Files changes it.
static std::vector<std::string> FileOrder;
static bool FileOrderAltered = false;


void Init_Mods(char const * list)
{
	std::vector<std::string> names = Parse_Mod_List(list);
	names.insert(names.end(), CommandLineMods.begin(), CommandLineMods.end());

	std::string const datadirectory = Data_Directory();

	for (std::string const & name : names) {
		if (Trimmed(name, TRIM_SPACE_TAB).empty()) {
			continue;
		}

		std::string const folder = Mod_Folder_Name(name, datadirectory);

		if (Is_Listed(folder)) {
			DebugString("[Mods] %s is listed more than once; only its first place counts.\n", folder.c_str());
			continue;
		}

		std::error_code error;
		if (!std::filesystem::is_directory(folder, error)) {
			DebugString("[Mods] Mod folder %s not found; mod %s skipped.\n", folder.c_str(), name.c_str());
			continue;
		}

		std::string const hidden = Hidden_Mod_Folder(name, datadirectory);
		if (!hidden.empty()) {
			DebugString("[Mods] %s is in %s and in %s; the game's own folder is used.\n", name.c_str(), folder.c_str(), hidden.c_str());
		}

		ModClass const mod = Read_Mod(folder);

		// The last folder added is searched first, so a map at the top of the mod folder is found before one in a map folder.
		Add_Map_Folders(mod);
		CDFileClass::Add_Priority_Drive(mod.Folder.c_str());
		Mods.push_back(mod);

		DebugString("[Mods] Mod %d: %s, folder %s\n", (int)Mods.size(), mod.Name.c_str(), mod.Folder.c_str());
		Log_Overlay("rules", mod.RulesFile);
		Log_Overlay("art", mod.ArtFile);
		Log_Overlay("AI", mod.AIFile);
		Log_Overlay("HUD", mod.HudFile);
	}

	if (!names.empty()) {
		DebugString("[Mods] %d mods active.\n", (int)Mods.size());
	}
	FileOrder = CDFileClass::Priority_Drives();
	FileOrderAltered = false;
}


/// <summary>
/// Applies each active mod's [Files], [Palettes] and [Archives] to the configuration, in mod
/// order. A key a mod does not write leaves the value an earlier mod or the deployment gave.
/// </summary>
void Apply_Mod_Files(DeploymentConfigClass & config)
{
	for (ModClass const & mod : Mods) {
		if (mod.ManifestFile.empty()) {
			continue;
		}

		RawFileClass file(mod.ManifestFile.c_str());
		if (!file.Is_Available()) {
			continue;
		}

		INIClass ini;
		ini.Load(file, false);
		// A mission pack's campaigns are read from its own folder, so its battle files do not replace the main game's.
		std::string const battle = config.BattleFile;
		std::string const expansion = config.BattleExpansionFile;
		config.Read_Mod_INI(ini);
		if (mod.Kind == ModKindType::MISSIONS) {
			config.BattleFile = battle;
			config.BattleExpansionFile = expansion;
		}
	}

	if (!Mods.empty()) {
		DebugString("[Mods] Files: rules %s, art %s, AI %s; archives %s, caches %s.\n",
			config.RulesFile.c_str(), config.ArtFile.c_str(), config.AIFile.c_str(), config.ExpandPrefixes.c_str(), config.CachePrefixes.c_str());
	}
}


/// <summary>
/// Forgets the mods in force and those the command line named. The directories already
/// added to the file search stay there until CDFileClass::Clear_Search_Drives removes them.
/// </summary>
void Clear_Mods(void)
{
	Mods.clear();
	FileOrder.clear();
	FileOrderAltered = false;
	CommandLineMods.clear();
}


std::vector<ModClass> const & Active_Mods(void)
{
	return(Mods);
}


std::vector<ModClass> Active_Mission_Packs(void)
{
	std::vector<ModClass> packs;
	std::copy_if(Mods.begin(), Mods.end(), std::back_inserter(packs), [](ModClass const & mod) { return(mod.Kind == ModKindType::MISSIONS); });
	return(packs);
}


ModClass const * Active_Mission_Pack(std::string const & folder)
{
	for (ModClass const & mod : Mods) {
		if (mod.Kind == ModKindType::MISSIONS && Equals_No_Case(mod.Folder, folder)) {
			return(&mod);
		}
	}
	return(nullptr);
}


void Use_Campaign_Files(std::string const & pack_folder)
{
	std::vector<ModClass> const packs = Active_Mission_Packs();
	if (packs.empty()) {
		return;
	}

	auto const in_pack = [&packs](std::string const & path) {
		return(std::any_of(packs.begin(), packs.end(), [&path](ModClass const & pack) { return(Starts_With_No_Case(path, pack.Folder)); }));
	};

	std::vector<std::string> order;
	if (!pack_folder.empty()) {
		std::copy_if(FileOrder.begin(), FileOrder.end(), std::back_inserter(order), [&pack_folder](std::string const & path) {
			return(Starts_With_No_Case(path, pack_folder));
		});
	}
	std::copy_if(FileOrder.begin(), FileOrder.end(), std::back_inserter(order), [&in_pack](std::string const & path) { return(!in_pack(path)); });
	CDFileClass::Set_Priority_Drives(order);
	FileOrderAltered = true;
}


void Restore_Mod_File_Order(void)
{
	if (FileOrderAltered) {
		CDFileClass::Set_Priority_Drives(FileOrder);
		FileOrderAltered = false;
	}
}


/// <summary>
/// The mission list of the last active mod that has one, which is the list the mission browser shows. A mission pack's own
/// list is not it; the browser reads that for the pack's missions.
/// </summary>
std::string Active_Mission_List_File(void)
{
	std::string file;
	for (ModClass const & mod : Mods) {
		if (mod.Kind != ModKindType::MISSIONS && !mod.MissionListFile.empty()) {
			file = mod.MissionListFile;
		}
	}
	return(file);
}


/// <summary>
/// Whether the mod that gave the mission list wants its wrapped description lines joined.
/// </summary>
bool Active_Mission_List_Joins_Wraps(void)
{
	bool joins = true;
	for (ModClass const & mod : Mods) {
		if (mod.Kind != ModKindType::MISSIONS && !mod.MissionListFile.empty()) {
			joins = mod.MissionListJoinWraps;
		}
	}
	return(joins);
}


/// <summary>
/// The grouping file of the last active mod that has one.
/// </summary>
std::string Active_Mission_Groups_File(void)
{
	std::string file;
	for (ModClass const & mod : Mods) {
		if (mod.Kind != ModKindType::MISSIONS && !mod.MissionGroupsFile.empty()) {
			file = mod.MissionGroupsFile;
		}
	}
	return(file);
}


std::vector<MissionEpilogueType> Active_Mission_Epilogues(void)
{
	std::string const file = Active_Mission_Groups_File();
	return(file.empty() ? std::vector<MissionEpilogueType>() : Mission_Groups_Load(file).Epilogues);
}


bool Mission_Is_Epilogue(char const * scenario, std::string const & pack_folder)
{
	// The file is read once for each path, since the campaign lists ask about every campaign.
	static std::string cached_file;
	static std::vector<MissionEpilogueType> cached;
	ModClass const * const pack = pack_folder.empty() ? nullptr : Active_Mission_Pack(pack_folder);
	std::string const file = pack != nullptr ? pack->MissionGroupsFile : Active_Mission_Groups_File();
	if (file != cached_file) {
		cached = file.empty() ? std::vector<MissionEpilogueType>() : Mission_Groups_Load(file).Epilogues;
		cached_file = file;
	}
	return(scenario != nullptr && std::any_of(cached.begin(), cached.end(), [scenario](MissionEpilogueType const & epilogue) {
		return(Equals_No_Case(epilogue.Scenario, scenario));
	}));
}


/// <summary>
/// Names the mods in force by their folders' own names, in the order they are read, in the
/// comma separated form the Mods= list takes. A save records this so that a load can tell
/// whether the same mods are in force.
/// </summary>
std::string Active_Mod_Titles(void)
{
	std::string titles;

	for (ModClass const & mod : Mods) {
		if (!titles.empty()) {
			titles += ", ";
		}
		titles += mod.Version.empty() ? mod.Name : mod.Name + " " + mod.Version;
	}

	return(titles);
}


std::string Active_Mod_List(void)
{
	std::string list;

	for (ModClass const & mod : Mods) {
		if (!list.empty()) {
			list += ", ";
		}
		list += Mod_Folder_Own_Name(mod.Folder);
	}

	return(list);
}
