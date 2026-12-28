/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "modlobby.h"

#include "autotest.h"
#include "ccfile.h"
#include "csf.h"
#include "dbgprint.h"
#include "diff.hh"
#include "houstype.h"
#include "ini.h"
#include "mapgen.h"
#include "mods.h"
#include "mpmode.h"
#include "objectkeyrules.h"
#include "scenario.h"
#include "session.h"
#include "shellmap.h"
#include "spawner.h"
#include "stocklobby.h"
#include "strutil.h"

#include <algorithm>
#include <filesystem>
#include <random>


namespace
{

// The lobby sections of the options file whose check boxes and drop-downs the skirmish screen and a network room show.
char const * const SKIRMISH_LOBBY = "SkirmishLobby";
char const * const NETWORK_LOBBY = "MultiplayerGameLobby";

struct DeclaredType
{
	LobbyDeclarationsClass Declarations;
	bool Read = false;
};

DeclaredType Skirmish;
DeclaredType Network;
DeclaredType Stock;
// The declaring mod's folder, ending in a separator, which the declarations' file paths are taken from.
std::string Folder;
// [Lobby] TidyMapNames= of the declaring mod.
bool TidyMapNames = true;


// Says which overlay files the declarations name that the mod's folder lacks, so a mode that would play without its map code
// is not a silent one.
void Log_Missing_Overlays(LobbyDeclarationsClass const & lobby, std::string const & folder)
{
	int missing = 0;
	auto const check = [&](std::string const & path, std::string const & owner) {
		LobbyIniClass probe;
		if (!path.empty() && !probe.Load(folder + path)) {
			DebugString("[Lobby] %s names %s, which %s lacks.\n", owner.c_str(), path.c_str(), folder.c_str());
			missing++;
		}
	};
	for (LobbyModeType const & mode : lobby.Modes) {
		check(mode.MapCode, "The mode " + mode.Name);
	}
	for (LobbyOptionType const & option : lobby.Options) {
		check(option.Overlay, "The option " + option.Name);
		if (option.WriteMode == LobbyWriteMode::MAPCODE) {
			for (std::string const & item : option.Items) {
				check(item, "The option " + option.Name);
			}
		}
	}
	DebugString("[Lobby] %d overlay files are missing.\n", missing);
}


bool File_Exists_In(std::string const & folder, std::string const & path)
{
	std::string portable = folder + path;
	std::replace(portable.begin(), portable.end(), '\\', '/');
	std::error_code error;
	return(std::filesystem::is_regular_file(std::filesystem::path(portable), error));
}


void Read_Declarations(DeclaredType & declared, char const * lobby)
{
	declared.Read = true;

	ModClass const * declaring = nullptr;
	for (ModClass const & mod : Active_Mods()) {
		if (!mod.LobbyMapsFile.empty()) {
			declaring = &mod;
		}
	}
	if (declaring == nullptr) {
		return;
	}

	LobbyIniClass maps;
	LobbyIniClass options;
	if (!maps.Load(declaring->LobbyMapsFile)) {
		DebugString("[Lobby] %s: %s cannot be read; the lobby has no game modes.\n", declaring->Name.c_str(), declaring->LobbyMapsFile.c_str());
		return;
	}
	if (!declaring->LobbyOptionsFile.empty() && !options.Load(declaring->LobbyOptionsFile)) {
		DebugString("[Lobby] %s: %s cannot be read; the lobby has no game options.\n", declaring->Name.c_str(), declaring->LobbyOptionsFile.c_str());
	}

	declared.Declarations.Read(maps, options, lobby);
	declared.Declarations.CustomMapModes = Split_List(declaring->LobbyCustomMapModes, ',', TRIM_SPACE_TAB, true);
	declared.Declarations.CoopEnemiesAllied = declaring->LobbyCoopEnemiesAllied;
	declared.Declarations.CoopMinPlayers = declaring->LobbyCoopMinPlayers;
	declared.Declarations.Drop_Duplicate_Modes();
	declared.Declarations.Check_Map_Codes([&declaring](std::string const & path) { return(File_Exists_In(declaring->Folder, path)); },
		declaring->LobbyLegacyMapCode);
	Log_Missing_Overlays(declared.Declarations, declaring->Folder);
	declared.Declarations.Check_Map_Files([](std::string const & file) { return(CCFileClass(file.c_str()).Is_Available()); });
	if (lobby == SKIRMISH_LOBBY) {
		// The room's declarations share the modes and maps, so only the skirmish lobby's are logged.
		for (std::string const & line : declared.Declarations.Availability_Lines(declaring->LobbyHideUnplayableModes)) {
			DebugString("[Lobby] %s\n", line.c_str());
		}
	}
	if (declaring->LobbyHideUnplayableModes) {
		declared.Declarations.Drop_Unplayable_Modes();
	}
	Folder = declaring->Folder;
	TidyMapNames = declaring->LobbyTidyMapNames;
	DebugString("[Lobby] %s declares %d game modes, %d game options and %d maps for the %s lobby.\n", declaring->Name.c_str(),
		(int)declared.Declarations.Modes.size(), (int)declared.Declarations.Options.size(), (int)declared.Declarations.Maps.size(), lobby);
}


bool Load_Overlay(std::string const & path, LobbyIniClass & ini)
{
	return(ini.Load(Folder + path));
}

}


LobbyDeclarationsClass const & Mod_Lobby(void)
{
	if (!Skirmish.Read) {
		Read_Declarations(Skirmish, SKIRMISH_LOBBY);
	}
	return(Skirmish.Declarations);
}


LobbyDeclarationsClass const & Mod_Lobby_Network(void)
{
	if (!Network.Read) {
		Read_Declarations(Network, NETWORK_LOBBY);
	}
	return(Network.Declarations);
}


LobbyDeclarationsClass const & Stock_Lobby(void)
{
	if (Stock.Read) {
		return(Stock.Declarations);
	}
	Stock.Read = true;
	Stock.Declarations = LobbyDeclarationsClass();
	if (!Mod_Lobby().Is_Empty() || !Mod_Lobby_Network().Is_Empty() || !MPMode_Load()) {
		return(Stock.Declarations);
	}

	std::vector<StockMapType> maps;
	for (int index = 0; index < Session.Scenarios.Count(); index++) {
		MultiMission const & mission = *Session.Scenarios[index];
		maps.push_back({mission.Get_Filename(), mission.Game_Modes(), mission.Is_Loose()});
	}
	Stock.Declarations = Stock_Lobby_Build(MPMode_Table(), maps, RANDOM_MAP_FILE_NAME,
		[](std::string const & label) { return(StringTable.Find_UTF8(label.c_str())); },
		[](std::string const & file) { return(CCFileClass(file.c_str()).Is_Available()); });
	DebugString("[Lobby] The game offers %d modes for %d maps.\n", (int)Stock.Declarations.Modes.size(), (int)maps.size());
	return(Stock.Declarations);
}


void Stock_Lobby_Forget(void)
{
	Stock.Read = false;
}


LobbyDeclarationsClass const & Match_Lobby(bool network)
{
	LobbyDeclarationsClass const & declared = network ? Mod_Lobby_Network() : Mod_Lobby();
	return(declared.Is_Empty() ? Stock_Lobby() : declared);
}


int Stock_Lobby_Mode(std::string_view choice)
{
	int const mode = choice.empty() ? -1 : Stock_Lobby().Find_Mode(LobbyChoiceType::From_Text(choice).Mode);
	return(mode > 0 ? mode : -1);
}


bool Stock_Lobby_Allies_Computers(void)
{
	int const mode = Session.Type == GAME_SKIRMISH || Session.ComputersFromLobby ? -1 : Stock_Lobby_Mode(Session.Options.LobbyChoice);
	return(mode >= 0 && Stock_Lobby().Modes[mode].Teams == LobbyTeamRule::REQUIRED);
}


std::vector<LobbyKeyValueType> Mod_Lobby_Launch_Keys(LobbyChoiceType const & choice, char const * map, bool network)
{
	return(Match_Lobby(network).Launch_Keys(choice, map != nullptr ? map : ""));
}


std::string Mod_Lobby_Map_Name(char const * file, char const * own)
{
	LobbyDeclarationsClass const & lobby = Mod_Lobby();
	if (lobby.Is_Empty()) {
		return(own != nullptr ? own : "");
	}
	int const map = lobby.Find_Map(file);
	return(Lobby_Map_Name(map >= 0 ? lobby.Maps[map].Description : std::string(), own != nullptr ? own : "", file, TidyMapNames));
}


int Mod_Lobby_Map_For_Mode(LobbyDeclarationsClass const & lobby, int mode, bool opening)
{
	if ((opening && lobby.Stock && mode == 0) || lobby.Map_In_Mode(Session.ScenarioFileName, mode)) {
		return(Session.Options.ScenarioIndex);
	}
	int first = -1;
	for (int index = 0; index < Session.Scenarios.Count(); index++) {
		char const * file = Session.Scenarios[index]->Get_Filename();
		if (lobby.Map_In_Mode(file, mode) && CCFileClass(file).Is_Available()) {
			// The game ships a map again under the same name for each mode that needs its own copy.
			if (!lobby.Stock || Equals_No_Case(Session.Scenarios[index]->Description(), Session.Options.ScenarioDescription)) {
				return(index);
			}
			first = first < 0 ? index : first;
		}
	}
	return(first);
}


int Mod_Lobby_Maps_Offered(LobbyDeclarationsClass const & lobby, int mode)
{
	int offered = 0;
	for (int index = 0; index < Session.Scenarios.Count(); index++) {
		char const * file = Session.Scenarios[index]->Get_Filename();
		offered += lobby.Find_Map(file) >= 0 && lobby.Map_In_Mode(file, mode) && CCFileClass(file).Is_Available();
	}
	return(offered);
}


std::vector<LobbySelectorRowType> Mod_Lobby_Selector_Rows(std::vector<std::string> const & names)
{
	std::vector<LobbySelectorRowType> rows;
	std::vector<LobbySelectorType> const & selectors = Mod_Lobby().Selectors;
	for (std::size_t index = 0; index < selectors.size(); index++) {
		std::string members;
		for (int place : selectors[index].Sides) {
			if (place >= 0 && place < (int)names.size()) {
				members += (members.empty() ? "" : ", ") + names[place];
			}
		}
		if (!members.empty()) {
			rows.push_back({selectors[index].Name, LOBBY_FIRST_SELECTOR_VALUE - (int)index,
				"One of these countries, picked at random: " + members + "."});
		}
	}
	return(rows);
}


std::vector<int> Mod_Lobby_Selector_Pool(int value, std::vector<int> const & houses, std::vector<bool> const & barred)
{
	std::vector<LobbySelectorType> const & selectors = Mod_Lobby().Selectors;
	int const selector = LOBBY_FIRST_SELECTOR_VALUE - value;
	std::vector<int> pool;
	if (value > LOBBY_FIRST_SELECTOR_VALUE || selector >= (int)selectors.size()) {
		return(pool);
	}
	for (int place : selectors[selector].Sides) {
		if (place >= 0 && place < (int)houses.size() && !(place < (int)barred.size() && barred[place])) {
			pool.push_back(houses[place]);
		}
	}
	return(pool);
}


int Mod_Lobby_Weighted_House(std::vector<int> const & pool, int fallback, unsigned int roll, bool computer)
{
	if (pool.empty()) {
		return(fallback);
	}
	std::vector<int> weights;
	for (int house : pool) {
		// RandomSelectionWeight (Ares) weights the pick; with every weight 0 it is unweighted.
		HouseTypeClass const * type = house < HouseTypes.Count() ? HouseTypes[house] : nullptr;
		weights.push_back(type == nullptr ? 1 : (computer && type->AIRandomSelectionWeight >= 0 ? type->AIRandomSelectionWeight : type->RandomSelectionWeight));
	}
	int const total = ObjectKeyRules::Weight_Total(weights);
	return(total > 0 ? pool[ObjectKeyRules::Weighted_Index(weights, (int)(roll % (unsigned)total))] : pool[roll % pool.size()]);
}


int Mod_Lobby_Pick_House(std::vector<int> const & pool, int fallback, bool computer)
{
	if (pool.empty()) {
		return(fallback);
	}
	// An autotest run draws from a fixed sequence, so a test's countries do not change between runs.
	static std::mt19937 scripted(1);
	std::random_device real;
	return(Mod_Lobby_Weighted_House(pool, fallback, AutoTest_Active() ? (unsigned)scripted() : real(), computer));
}


void Mod_Lobby_Settle_Computers(LobbyLayoutType const & layout)
{
	Session.Options.AIPlayers = (int)layout.Computers().size();
	// The map's own triggers lead these computer players, as a mission's do.
	Session.Options.ComputerAI = ComputerAIType::CLASSIC;
	if (layout.Difficulty >= 0) {
		Session.Options.AIDifficulty = (DiffType)Opposite_Difficulty(layout.Difficulty);
	}
}


static LobbyLayoutType Chosen_Layout(LobbyDeclarationsClass const & lobby, char const * map)
{
	if (Session.Options.LobbyChoice.empty()) {
		return(LobbyLayoutType());
	}
	return(lobby.Layout(lobby.Find_Mode(LobbyChoiceType::From_Text(Session.Options.LobbyChoice).Mode), map));
}


LobbyLayoutType Mod_Lobby_Session_Layout(void)
{
	return(Session.Type == GAME_SKIRMISH ? LobbyLayoutType() : Chosen_Layout(Mod_Lobby_Network(), Session.ScenarioFileName));
}


bool Mod_Lobby_Is_Person_Start(int start)
{
	// A loaded game restores the scenario's name but not the session's.
	LobbyLayoutType const layout = Chosen_Layout(Session.Type == GAME_SKIRMISH ? Mod_Lobby() : Mod_Lobby_Network(), Scen->ScenarioName);
	return(layout.Coop && !layout.Start_Reserved(start));
}


bool Mod_Lobby_Apply_To_Scenario(INIClass & scenario, char const * map)
{
	if (Session.Options.LobbyChoice.empty() || Shellmap_In_Scope()) {
		return(true);
	}
	if (Session.Type != GAME_SKIRMISH && Session.Type != GAME_IPX && !Spawner_Is_Active()) {
		return(true);
	}
	if (Stock_Lobby_Mode(Session.Options.LobbyChoice) >= 0) {
		return(true);
	}
	// A skirmish took its choice from the skirmish lobby; a network match, from the room's or the LAN lobby's.
	LobbyDeclarationsClass const & lobby = Session.Type == GAME_SKIRMISH ? Mod_Lobby() : Mod_Lobby_Network();
	LobbyChoiceType const choice = LobbyChoiceType::From_Text(Session.Options.LobbyChoice);
	if (lobby.Is_Empty() || lobby.Find_Mode(choice.Mode) < 0) {
		DebugString("[Lobby] No mod declares the game mode %s; %s is played as it is.\n", choice.Mode.c_str(), map);
		return(true);
	}

	// A game never starts without a file its mode or options name; GlobalCode.ini alone may be absent.
	if (!lobby.Mode_Is_Playable(lobby.Find_Mode(choice.Mode))) {
		DebugString("[Lobby] %s is not started: the game mode %s cannot be played. %s\n", map, choice.Mode.c_str(),
			lobby.Modes[lobby.Find_Mode(choice.Mode)].Problem.c_str());
		return(false);
	}
	for (std::string const & path : lobby.Overlays(choice, map, false)) {
		LobbyIniClass probe;
		if (!Load_Overlay(path, probe)) {
			DebugString("[Lobby] %s is not started: %s is not in %s.\n", map, path.c_str(), Folder.c_str());
			return(false);
		}
	}

	for (std::string const & path : lobby.Overlays(choice, map)) {
		LobbyIniClass code;
		if (!Load_Overlay(path, code)) {
			DebugString("[Lobby] %s is not in %s; skipped.\n", path.c_str(), Folder.c_str());
			continue;
		}
		Lobby_Apply_Map_Code(scenario, code, choice.Mode, Load_Overlay);
		DebugString("[Lobby] Applied %s over %s.\n", path.c_str(), map);
	}
	return(true);
}
