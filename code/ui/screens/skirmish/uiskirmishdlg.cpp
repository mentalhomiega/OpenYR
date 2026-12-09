/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "_rules.h"
#include "_ui.h"
#include "csf.h"
#include "lobbycolor.h"
#include "autotest.h"
#include "ccfile.h"
#include "data.h"
#include "dbgprint.h"
#include "globals.h"
#include "goptions.h"
#include "houstype.h"
#include "objectkeyrules.h"
#include "language/language.h"
#include "mapgen.h"
#include "modlobby.h"
#include "mplayer.h"
#include "msgbox.h"
#include "netshare.h"
#include "preview.h"
#include "rules.h"
#include "scenario.h"
#include "session.h"
#include "spawner.h"
#include "strutil.h"
#include "ui/screens/colorpick/uicolorpick.h"
#include "ui/screens/scenario/uiscenario.h"
#include "ui/screens/skirmish/uiskirmish.h"
#include "ui/uiclamp.h"
#include "ui/uienginehost.h"
#include "ui/uilobbyrows.h"
#include "ui/uipreview.h"
#include "ui/uishell.h"
#include "ui/uiview.h"
#include "utf8.h"
#include "win.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <random>
#include <string>
#include <utility>
#include <vector>


static int const UI_SKIRMISH_MIN_MONEY = 2500;

static char const * const SKIRMISH_SECTION = "Skirmish";

// Set once a match is started from this screen; until then its match options show the rules' values.
static bool Options_Started = false;

/// <summary>
/// The setup the player last left the skirmish lobby with. The lobby takes it from here, not from
/// the game's session or world, so a finished game or a menu battle cannot change what the next
/// lobby shows. It is read from the settings file the first time the lobby opens in a run, and
/// written back to the settings file on every exit, which keeps it across launches.
/// </summary>
struct SkirmishMemory
{
	bool Loaded = false;
	std::string Map;
	std::string Slots[UI_SKIRMISH_MAX_SLOTS];

	// Each option is -1 when the settings file does not hold it, so the rules' value stays. A
	// switch is 0 or 1.
	int Units = -1;
	int Credits = -1;
	int TechLevel = -1;
	int GameSpeed = -1;
	int Bases = -1;
	int Crates = -1;
	int Fog = -1;
	int Bridges = -1;
	int Redeploy = -1;
	int ShortGame = -1;
	int MultiEngineer = -1;
	int SuperWeapons = -1;
	int BuildOffAlly = -1;

	// The declared lobby's mode and options, as LobbyChoiceType text; empty when the settings file holds none.
	std::string Lobby;
};

static SkirmishMemory Memory;

static void Refresh_Preview(void)
{
	int index = Session.Options.ScenarioIndex;

	if (index < 0 || index >= Session.Scenarios.Count()
		|| stricmp(Session.Scenarios[index]->Get_Filename(), RANDOM_MAP_FILE_NAME) != 0) {
		Update_Network_Dialog_Preview();
		return;
	}

	Show_Random_Map_Preview();
}


static int Slot_Start(UISkirmishState const & state, UISkirmishSlot const & slot)
{
	// A numbered start is the map's waypoint of that number plus one; none leaves the game to draw.
	return(slot.Start > 0 && slot.Start < (int)state.Starts.size() ? state.Starts[slot.Start].Value - 1 : -1);
}


static int Slot_Side(UISkirmishState const & state, UISkirmishSlot const & slot)
{
	return(Index_In_Range(slot.Side, state.Sides.size()) ? state.Sides[slot.Side].Value : -1);
}


// The values of the country list: -1 is Random, a value below it names one of the mod's random selectors (-2 the first), and
// a country is its house number.
static constexpr int FIRST_SELECTOR_VALUE = -2;


/// <summary>
/// The countries a Random or selector choice may land on, as house numbers: every country the list allows for Random, the
/// selector's own for a selector.
/// </summary>
static std::vector<int> Side_Pool(UISkirmishState const & state, int value)
{
	std::vector<UISkirmishOption const *> countries;
	for (UISkirmishOption const & option : state.Sides) {
		if (option.Value >= 0) {
			countries.push_back(&option);
		}
	}

	// A selector counts the countries from the list's first, the ones a co-op map bars included.
	std::vector<int> places;
	std::vector<LobbySelectorType> const & selectors = Mod_Lobby().Selectors;
	int const selector = FIRST_SELECTOR_VALUE - value;
	if (value >= -1) {
		for (int place = 0; place < (int)countries.size(); place++) {
			places.push_back(place);
		}
	} else if (selector < (int)selectors.size()) {
		places = selectors[selector].Sides;
	}

	std::vector<int> pool;
	for (int place : places) {
		if (Index_In_Range(place, countries.size()) && !countries[place]->Disabled) {
			pool.push_back(countries[place]->Value);
		}
	}
	return(pool);
}


/// <summary>
/// Appends the mod's random country selectors to the country list, each as one name that stands for several countries.
/// </summary>
static void Add_Random_Selectors(std::vector<UISkirmishOption> & sides)
{
	std::vector<std::string> names;
	for (UISkirmishOption const & option : sides) {
		if (option.Value >= 0) {
			names.push_back(option.Label);
		}
	}
	std::vector<LobbySelectorType> const & selectors = Mod_Lobby().Selectors;
	for (std::size_t index = 0; index < selectors.size(); index++) {
		std::string members;
		for (int place : selectors[index].Sides) {
			if (Index_In_Range(place, names.size())) {
				members += (members.empty() ? "" : ", ") + names[place];
			}
		}
		if (!members.empty()) {
			UISkirmishOption option;
			option.Label = selectors[index].Name;
			option.Value = FIRST_SELECTOR_VALUE - (int)index;
			option.Tip = "One of these countries, picked at random: " + members + ".";
			sides.push_back(option);
		}
	}
}


/// <summary>
/// Settles a Random or selector choice into a country, with std::random_device so that the game's own random numbers stay
/// as they were. An empty pool gives back fallback.
/// </summary>
static int Pick_Side(UISkirmishState const & state, int value, int fallback)
{
	std::vector<int> const pool = Side_Pool(state, value);
	if (pool.empty()) {
		return(fallback);
	}
	std::vector<int> weights;
	for (int house : pool) {
		// RandomSelectionWeight (Ares) weights the pick; with every weight 0 it is unweighted.
		weights.push_back(house < HouseTypes.Count() ? HouseTypes[house]->RandomSelectionWeight : 1);
	}
	std::random_device source;
	int const total = ObjectKeyRules::Weight_Total(weights);
	return(total > 0 ? pool[ObjectKeyRules::Weighted_Index(weights, (int)(source() % (unsigned)total))] : pool[source() % pool.size()]);
}


// One remembered option: the settings key it is saved under, the memory field that holds it, how the lobby
// state yields its value, and how a saved value that is not -1 is applied to the state.
struct SkirmishOption
{
	char const * Key;
	int SkirmishMemory::* Saved;
	int (*Read)(UISkirmishState const & state);
	void (*Restore)(UISkirmishState & state, int saved);
};


// The options in the order the settings file writes them. An On/Off option is saved as 0 or 1.
static SkirmishOption const SKIRMISH_OPTIONS[] = {
	{ "Units", &SkirmishMemory::Units,
		[](UISkirmishState const & state) { return state.UnitCount; },
		[](UISkirmishState & state, int saved) { state.UnitCount = std::clamp(saved, state.UnitCountMin, state.UnitCountMax); } },
	{ "Credits", &SkirmishMemory::Credits,
		[](UISkirmishState const & state) { return state.Credits; },
		[](UISkirmishState & state, int saved) { state.Credits = std::clamp(saved, state.CreditsMin, state.CreditsMax); } },
	{ "Tech", &SkirmishMemory::TechLevel,
		[](UISkirmishState const & state) { return state.TechLevel; },
		[](UISkirmishState & state, int saved) { state.TechLevel = std::clamp(saved, 1, state.TechLevelMax); } },
	{ "Speed", &SkirmishMemory::GameSpeed,
		[](UISkirmishState const & state) { return state.GameSpeed; },
		[](UISkirmishState & state, int saved) { state.GameSpeed = std::clamp(saved, 0, 6); } },
	{ "Bases", &SkirmishMemory::Bases,
		[](UISkirmishState const & state) { return state.Bases ? 1 : 0; },
		[](UISkirmishState & state, int saved) { state.Bases = saved != 0; } },
	{ "Crates", &SkirmishMemory::Crates,
		[](UISkirmishState const & state) { return state.Crates ? 1 : 0; },
		[](UISkirmishState & state, int saved) { state.Crates = saved != 0; } },
	{ "Fog", &SkirmishMemory::Fog,
		[](UISkirmishState const & state) { return state.Fog ? 1 : 0; },
		[](UISkirmishState & state, int saved) { state.Fog = saved != 0; } },
	{ "Bridges", &SkirmishMemory::Bridges,
		[](UISkirmishState const & state) { return state.Bridges ? 1 : 0; },
		[](UISkirmishState & state, int saved) { state.Bridges = saved != 0; } },
	{ "Redeploy", &SkirmishMemory::Redeploy,
		[](UISkirmishState const & state) { return state.Redeploy ? 1 : 0; },
		[](UISkirmishState & state, int saved) { state.Redeploy = saved != 0; } },
	{ "ShortGame", &SkirmishMemory::ShortGame,
		[](UISkirmishState const & state) { return state.ShortGame ? 1 : 0; },
		[](UISkirmishState & state, int saved) { state.ShortGame = saved != 0; } },
	{ "Engineer", &SkirmishMemory::MultiEngineer,
		[](UISkirmishState const & state) { return state.MultiEngineer ? 1 : 0; },
		[](UISkirmishState & state, int saved) { state.MultiEngineer = saved != 0; } },
	{ "SuperWeapons", &SkirmishMemory::SuperWeapons,
		[](UISkirmishState const & state) { return state.SuperWeapons ? 1 : 0; },
		[](UISkirmishState & state, int saved) { state.SuperWeapons = saved != 0; } },
	{ "BuildOffAlly", &SkirmishMemory::BuildOffAlly,
		[](UISkirmishState const & state) { return state.BuildOffAlly ? 1 : 0; },
		[](UISkirmishState & state, int saved) { state.BuildOffAlly = saved != 0; } },
};


/// <summary>
/// Reads the remembered setup from the settings file the first time it is needed in a run. A key
/// that is absent leaves that part of the setup to the rules' defaults.
/// </summary>
static void Load_Memory(void)
{
	if (Memory.Loaded) {
		return;
	}
	Memory.Loaded = true;

	Memory.Map = ConfigINI.Get_String(SKIRMISH_SECTION, "Map", "");
	for (int row = 0; row < UI_SKIRMISH_MAX_SLOTS; row++) {
		char key[16];
		std::snprintf(key, sizeof(key), "Slot%d", row + 1);
		Memory.Slots[row] = ConfigINI.Get_String(SKIRMISH_SECTION, key, "");
	}

	for (SkirmishOption const & option : SKIRMISH_OPTIONS) {
		Memory.*option.Saved = ConfigINI.Get_Int(SKIRMISH_SECTION, option.Key, -1);
	}
	Memory.Lobby = ConfigINI.Get_String(SKIRMISH_SECTION, "Lobby", "");
}


/// The state with the person's own rows in place of a co-op map's seats, for what the settings file keeps.
static UISkirmishState Own_State(UISkirmishState const & state)
{
	UISkirmishState own = state;
	own.Slots = state.OwnSlots;
	return(own);
}


/// <summary>
/// Records the lobby's setup as the remembered one and writes it to the settings file. The map is
/// the session's file name, which the lobby's own map choice sets.
/// </summary>
static void Remember_Preferences(UISkirmishState const & state)
{
	UTF8::Copy(Session.Handle, sizeof(Session.Handle), state.Handle.c_str());

	if (!state.Slots.empty()) {
		int const side = Slot_Side(state, state.Slots[0]);
		Session.Set_Local_Look(side >= 0 ? side : Session.House, state.Slots[0].Color, state.Slots[0].Custom);
	}

	Memory.Loaded = true;
	Memory.Map = Session.ScenarioFileName;
	for (SkirmishOption const & option : SKIRMISH_OPTIONS) {
		Memory.*option.Saved = option.Read(state);
	}

	// Written to the settings file by the Session.Write_MultiPlayer_Settings call that follows.
	ConfigINI.Put_String(SKIRMISH_SECTION, "Map", Memory.Map.c_str());
	// A co-op map's seats are its own; the settings keep the rows the person set up.
	UISkirmishState const & own = state.OwnKept ? Own_State(state) : state;
	for (int row = 0; row < (int)state.Slots.size(); row++) {
		char key[16];
		std::snprintf(key, sizeof(key), "Slot%d", row + 1);
		Memory.Slots[row] = UI_Skirmish_Slot_Text(own, row);
		ConfigINI.Put_String(SKIRMISH_SECTION, key, Memory.Slots[row].c_str());
	}
	for (SkirmishOption const & option : SKIRMISH_OPTIONS) {
		ConfigINI.Put_Int(SKIRMISH_SECTION, option.Key, Memory.*option.Saved);
	}

	// A game without declarations leaves the remembered choice for the next run of the mod.
	if (state.Declared) {
		Memory.Lobby = state.Lobby.To_Text();
		ConfigINI.Put_String(SKIRMISH_SECTION, "Lobby", Memory.Lobby.c_str());
	}
}


/// <summary>
/// Seats the people and computers the player list holds. The human takes house 0 and the
/// computers the houses after it, in row order, which is the numbering a team's mask uses.
/// </summary>
static void Seat_Players(UISkirmishState const & state)
{
	int seat[UI_SKIRMISH_MAX_SLOTS];
	int seats = 0;
	for (int row = 0; row < UI_SKIRMISH_MAX_SLOTS; row++) {
		seat[row] = state.Is_Active(row) ? seats++ : -1;
	}

	unsigned mask[UI_SKIRMISH_MAX_SLOTS];
	for (int row = 0; row < UI_SKIRMISH_MAX_SLOTS; row++) {
		mask[row] = 0;
		if (seat[row] < 0 || state.Slots[row].Team == 0) {
			continue;
		}

		for (int other = 0; other < UI_SKIRMISH_MAX_SLOTS; other++) {
			if (other != row && seat[other] >= 0 && state.Slots[other].Team == state.Slots[row].Team) {
				mask[row] |= 1u << seat[other];
			}
		}
	}

	NodeNameType * who = new NodeNameType;
	if (who) {
		std::strcpy(who->Name, Session.Handle);

		// The choice of a country at random is made here, away from the game's own random numbers.
		int side = Slot_Side(state, state.Slots[0]);
		if (side < 0) {
			side = Pick_Side(state, side, Session.House);
		}
		Session.House = side;

		who->Player.House = side;
		who->Player.Color = Session.ColorIdx;
		who->Player.CustomColor = Session.CustomColor;
		who->Player.ProcessTime = -1;
		who->Player.SpawnChoice = Slot_Start(state, state.Slots[0]);
		who->Player.AlliesMask = mask[0];
		Session.Players.Add(who);
	}

	int first = -1;
	for (int row = 1; row < state.Rows; row++) {
		UISkirmishSlot const & slot = state.Slots[row];
		if (seat[row] < 0) {
			continue;
		}

		NodeNameType * node = new NodeNameType;
		if (node == NULL) {
			continue;
		}

		int const level = slot.Kind - UI_SKIRMISH_SLOT_EASY;
		if (first < 0) {
			first = level;
		}

		std::snprintf(node->Name, sizeof(node->Name), "%s", state.Kinds[slot.Kind].Label.c_str());

		// A Random country stays -1 for the game to pick, and a selector is settled here; the list has already kept colors apart.
		node->Player.House = Slot_Side(state, slot);
		if (node->Player.House < -1) {
			node->Player.House = Pick_Side(state, node->Player.House, -1);
		}
		node->Player.Color = slot.Color;
		node->Player.CustomColor = slot.Custom;
		node->Player.Handicap = DIFF_HARD - level;
		node->Player.SpawnChoice = Slot_Start(state, slot);
		node->Player.AlliesMask = mask[row];
		Session.Computers.Add(node);
	}

	Session.Options.AIPlayers = Session.Computers.Count();
	Session.Options.AIDifficulty = (DiffType)(first < 0 ? DIFF_NORMAL : first);
}


static void Commit(UISkirmishState const & state)
{
	Options_Started = true;
	Remember_Preferences(state);

	// Restoring the lobby leaves the loaded scenario alone, so the lobby's map is named for the game here.
	if (Session.ScenarioFileName[0] != '\0') {
		strcpy(Scen->ScenarioName, Session.ScenarioFileName);
	}

	Session.Options.UnitCount = state.UnitCount;
	BuildLevel = state.TechLevel;
	Session.Options.Credits = state.Credits;
	Session.Options.GameSpeed = OptionsClass::Speed_From_Slider(state.GameSpeed);
	Options.GameSpeed = Session.Options.GameSpeed;

	Seat_Players(state);

	Session.Options.Bases = state.Bases;
	Session.Options.Goodies = state.Crates;
	Session.Options.FogOfWar = state.Fog;
	Session.Options.BridgeDestruction = state.Bridges;
	Session.Options.MCVRedeploy = state.Redeploy;
	Session.Options.ShortGame = state.ShortGame;
	Session.Options.HarvTruce = false;
	Session.Options.CrapEngineers = state.MultiEngineer;
	Session.Options.SWAllowed = state.SuperWeapons;
	Session.Options.BuildOffAlly = state.BuildOffAlly;

	// A declared lobby's options replace the screen's own, as the launch file the client writes would.
	Session.Options.LobbyChoice.clear();
	if (state.Declared) {
		Spawner_Commit_Lobby_Choice(state.Lobby, Session.ScenarioFileName);
	}

	delete MultiplayerMapPreview;
	MultiplayerMapPreview = NULL;
}


static void Fill_Starts(UISkirmishState & state)
{
	state.Starts.clear();

	UISkirmishOption random;
	random.Label = "Random";
	state.Starts.push_back(random);

	for (int waypoint : RandomMapStartPositions(Session.Options.ScenarioIndex)) {
		UISkirmishOption option;
		option.Label = std::to_string(waypoint + 1);
		option.Value = waypoint + 1;
		state.Starts.push_back(option);
	}
}


/// The place in the declarations of the mode the lobby shows, or -1 without one.
static int Declared_Mode(UISkirmishState const & state)
{
	return(state.Declared && Index_In_Range(state.Mode, state.Modes.size()) ? state.Modes[state.Mode].Value : -1);
}


static void Show_Session_Map(UISkirmishState & state)
{
	state.MapName = Session.Options.ScenarioDescription;
	Fill_Starts(state);
	UI_Map_Preview_Image(state.Preview);
}


/// <summary>
/// Moves the lobby to the first map on hand that the mode offers, unless the mode offers the map it shows. With no
/// such map the lobby keeps its map, and the log says so.
/// </summary>
static void Move_To_Mode_Map(UISkirmishState & state, int mode)
{
	LobbyDeclarationsClass const & lobby = Mod_Lobby();
	int const index = Mod_Lobby_Map_For_Mode(lobby, mode);
	if (index == Session.Options.ScenarioIndex) {
		return;
	}
	if (index >= 0 && Set_Scenario_Info_From_Index(index)) {
		Session.Options.ScenarioIndex = index;
		Refresh_Preview();
		Show_Session_Map(state);
		return;
	}
	DebugString("[Lobby] No map on hand is offered in %s; the lobby keeps %s.\n", lobby.Modes[mode].Name.c_str(), Session.ScenarioFileName);
}


/// Logs the seats once for each distinct layout, so an autotest can check what the rows showed.
static void Log_Layout(UISkirmishState const & state)
{
	std::string text = state.Layout.Describe() + " map " + Session.ScenarioFileName;
	for (int row = 0; row < state.Rows && row < (int)state.Slots.size(); row++) {
		UISkirmishSlot const & slot = state.Slots[row];
		text += "|row " + std::to_string(row) + " " + UI_Skirmish_Slot_Text(state, row) + (slot.Locked ? " locked" : "");
	}
	static std::string logged;
	if (text != logged) {
		logged = text;
		for (std::string_view line : Split_Views(text, '|')) {
			DebugString("AUTOTEST lobby layout %.*s\n", (int)line.size(), line.data());
		}
	}
}


/// The row kind a computer seat of the given handicap plays at: handicap 0 is the hardest.
static int Seat_Kind(int handicap)
{
	return(handicap < 0 ? UI_SKIRMISH_SLOT_MEDIUM : UI_SKIRMISH_SLOT_EASY + (DIFF_HARD - handicap));
}


/// Puts the person's row inside what a co-op map allows: a country and color it bars give way to the first it allows, the
/// team is the shared one, and a start a computer seat holds is left to the game.
static void Seat_Co_Op_Person(UISkirmishState & state, LobbyLayoutType const & layout)
{
	UISkirmishSlot & person = state.Slots[0];
	person.Team = 1;
	person.Custom = 0;
	if (!Index_In_Range(person.Side, state.Sides.size()) || state.Sides[person.Side].Disabled) {
		auto const allowed = std::find_if(state.Sides.begin(), state.Sides.end(),
			[](UISkirmishOption const & side) { return(side.Value >= 0 && !side.Disabled); });
		person.Side = allowed != state.Sides.end() ? (int)(allowed - state.Sides.begin()) : 0;
	}
	for (int color = 0; !layout.Color_Allowed(person.Color) && color < (int)state.Colors.size(); color++) {
		person.Color = layout.Color_Allowed(color) ? color : person.Color;
	}
	if (person.Start > 0 && state.Starts[person.Start].Disabled) {
		person.Start = 0;
	}
}


/// Lays a co-op or challenge map's seats over the rows: the person on team 1, one locked computer row for each of the
/// map's computer seats with the country, color and start it names, and the rows left over closed.
static void Seat_Co_Op_Rows(UISkirmishState & state, LobbyLayoutType const & layout)
{
	Seat_Co_Op_Person(state, layout);

	for (int row = 1; row < UI_SKIRMISH_MAX_SLOTS; row++) {
		UISkirmishSlot slot;
		slot.Locked = true;
		slot.Kind = UI_SKIRMISH_SLOT_CLOSED;
		slot.Note = "Closed by the map";
		slot.Color = row;

		if (row - 1 < (int)layout.Enemies.size()) {
			LobbyEnemyType const & enemy = layout.Enemies[row - 1];
			slot.Kind = Seat_Kind(layout.Difficulty);
			slot.Side = std::max(0, UI_Skirmish_Option_Index(state.Sides, enemy.Side));
			slot.Color = enemy.Color;
			slot.Start = std::max(0, UI_Skirmish_Option_Index(state.Starts, enemy.Start + 1));
			slot.Team = layout.EnemiesAllied ? 2 : 0;
			slot.Note = "Set by the map";
		}
		state.Slots[row] = slot;
	}
}


/// <summary>
/// Brings the player rows in line with what the chosen mode and map fix, as a CnCNet client's lobby does. A co-op or
/// challenge map seats its computer players itself and puts the people on one team, with only the countries and colors
/// it allows; a mode can also take the team and start choices away. The person's own rows are kept for the next mode.
/// </summary>
static void Apply_Layout(UISkirmishState & state)
{
	int const mode = Declared_Mode(state);
	LobbyLayoutType const layout = mode >= 0 ? Mod_Lobby().Layout(mode, Session.ScenarioFileName) : LobbyLayoutType();
	state.Layout = layout;
	state.TeamsLocked = layout.Coop || layout.NoTeams;
	state.StartsLocked = layout.RandomStarts;

	for (UISkirmishOption & side : state.Sides) {
		side.Disabled = layout.Coop && !layout.Side_Allowed(side.Value);
	}
	for (std::size_t start = 1; start < state.Starts.size(); start++) {
		state.Starts[start].Disabled = layout.Coop && layout.Start_Reserved(state.Starts[start].Value - 1);
	}

	state.Slots.resize(UI_SKIRMISH_MAX_SLOTS);
	if (layout.Coop && !state.OwnKept) {
		state.OwnSlots = state.Slots;
		state.OwnKept = true;
	} else if (!layout.Coop && state.OwnKept) {
		state.Slots = state.OwnSlots;
		state.OwnKept = false;
	}

	if (layout.Coop) {
		Seat_Co_Op_Rows(state, layout);
	}
	for (UISkirmishSlot & slot : state.Slots) {
		if (!layout.Coop) {
			slot.Locked = false;
			slot.Note.clear();
		}
		slot.Team = layout.NoTeams ? 0 : slot.Team;
		slot.Start = layout.RandomStarts ? 0 : slot.Start;
	}

	if (AutoTest_Active()) {
		Log_Layout(state);
	}
}


/// <summary>
/// Builds the declared game options as rows from the choice and the map: a value the mode or the map sets is
/// locked, and its note and tip name who set it. Hidden options keep their values in the choice but have no row.
/// </summary>
static void Settle_Lobby(UISkirmishState & state, bool mode_changed)
{
	int const mode = Declared_Mode(state);
	if (mode < 0) {
		return;
	}
	LobbyDeclarationsClass const & lobby = Mod_Lobby();
	state.Lobby.Mode = lobby.Modes[mode].Name;
	if (mode_changed) {
		Move_To_Mode_Map(state, mode);
	}

	int const locked = UI_Lobby_Build_Rows(lobby, state.Lobby, Session.ScenarioFileName, UI_SKIRMISH_LOBBY_KEY, false, state.LobbyRows);
	state.ModeTip = UI_Lobby_Mode_Tip(lobby, locked);
	Apply_Layout(state);
	// The lobby settles again on every redraw's change event; the log lists each distinct result once.
	static std::string logged;
	std::string const now = lobby.Modes[mode].Name + "|" + Session.ScenarioFileName + "|" + std::to_string(locked);
	if (AutoTest_Active() && now != logged) {
		logged = now;
		DebugString("AUTOTEST lobby settled mode %s map %s offered %d locked %d\n", lobby.Modes[mode].Name.c_str(), Session.ScenarioFileName,
			Mod_Lobby_Maps_Offered(lobby, mode), locked);
	}
}


/// <summary>
/// Offers the modes a mod declares, apart from those only a network match offers, and takes the remembered choice.
/// </summary>
static void Fill_Lobby(UISkirmishState & state)
{
	LobbyDeclarationsClass const & lobby = Mod_Lobby();
	state.Declared = false;
	state.Modes.clear();
	for (std::size_t index = 0; index < lobby.Modes.size(); index++) {
		if (!lobby.Modes[index].MultiplayerOnly) {
			UISkirmishOption mode;
			mode.Label = UI_Lobby_Mode_Label(lobby.Modes[index]);
			mode.Value = (int)index;
			mode.Disabled = !lobby.Mode_Is_Playable((int)index);
			state.Modes.push_back(mode);
		}
	}
	if (state.Modes.empty()) {
		return;
	}

	state.Declared = true;
	state.Lobby = LobbyChoiceType::From_Text(Memory.Lobby);
	state.Mode = 0;
	for (std::size_t index = 0; index < state.Modes.size(); index++) {
		if (Equals_No_Case(lobby.Modes[state.Modes[index].Value].Name, state.Lobby.Mode) && !state.Modes[index].Disabled) {
			state.Mode = (int)index;
		}
	}
	// A remembered mode that cannot be played gives way to the first one that can.
	for (std::size_t index = 0; index < state.Modes.size() && state.Modes[state.Mode].Disabled; index++) {
		state.Mode = (int)index;
	}
	if (AutoTest_Active()) {
		for (UISkirmishOption const & mode : state.Modes) {
			if (mode.Disabled) {
				DebugString("AUTOTEST lobby mode unavailable %s\n", lobby.Modes[mode.Value].Name.c_str());
			}
		}
	}
	Settle_Lobby(state, true);
}


static void Pick_Map(UISkirmishState & state)
{
	int old = Session.Options.ScenarioIndex;

	int const mode = Declared_Mode(state);
	if (mode >= 0) {
		UI_Scenario_Dialog_Filter([mode](std::string const & file) { return(Mod_Lobby().Map_In_Mode(file, mode)); });
	}
	bool const picked = Scenario_Dialog();
	UI_Scenario_Dialog_Filter(nullptr);

	if (!picked) {
		Session.Options.ScenarioIndex = old;
		Set_Scenario_Info_From_Index(old);
		Refresh_Preview();
	} else if (Set_Scenario_Info_From_Index(Session.Options.ScenarioIndex)) {
		Refresh_Preview();
	} else {
		Session.Options.ScenarioIndex = old;
	}

	Show_Session_Map(state);
	Settle_Lobby(state, false);
}


namespace
{

class UISkirmishEngineServiceClass : public UISkirmishServiceClass
{
	public:
		virtual void Pick_Map(UISkirmishState & state) override
		{
			::Pick_Map(state);
		}

		virtual void Settle_Lobby(UISkirmishState & state, bool mode_changed) override
		{
			::Settle_Lobby(state, mode_changed);
		}

		virtual bool Can_Start(UISkirmishState const & state) override
		{
			int waypoints = RandomMapWaypointCount(Session.Options.ScenarioIndex);
			if (waypoints >= state.Computer_Count() + 1) {
				return(true);
			}

			char buffer[256];
			std::snprintf(buffer, sizeof(buffer), Fetch_String(TXT_SCENARIO_TOO_SMALL), waypoints);
			WWMessageBox().Process(buffer, TXT_OK);
			return(false);
		}
};

}


static void Fill_Choice_Tables(UISkirmishState & state)
{
	static char const * const kinds[UI_SKIRMISH_SLOT_KINDS] = {
		"Open", "Closed", Computer_Difficulty_Name(DIFF_EASY), Computer_Difficulty_Name(DIFF_NORMAL), Computer_Difficulty_Name(DIFF_HARD)};
	state.Kinds.clear();
	for (int kind = 0; kind < UI_SKIRMISH_SLOT_KINDS; kind++) {
		UISkirmishOption option;
		option.Label = kinds[kind];
		option.Value = kind;
		state.Kinds.push_back(option);
	}

	state.Teams.clear();
	for (int team = 0; team <= UI_SKIRMISH_MAX_TEAMS; team++) {
		UISkirmishOption option;
		option.Label = team == 0 ? "None" : std::to_string(team);
		option.Value = team;
		state.Teams.push_back(option);
	}

	state.Sides.clear();
	UISkirmishOption random;
	random.Label = "Random";
	random.Value = -1;
	state.Sides.push_back(random);
	UI_Fill_Multiplay_Sides(state.Sides, -1);
	Add_Random_Selectors(state.Sides);

	UI_Color_Pick_Build_Presets(state.Picker);
	UI_Fill_Stock_Colors(state.Colors, UI_Stock_Color_Count());
}


static void Fill_Rule_Options(UISkirmishState & state)
{
	state.UnitCountMin = SessionClass::CountMin[1];
	state.UnitCountMax = SessionClass::CountMax[1];
	state.UnitCount = Session.Options.UnitCount;

	state.TechLevelMax = MPLAYER_BUILD_LEVEL_MAX;
	state.TechLevel = BuildLevel;

	state.CreditsMin = UI_SKIRMISH_MIN_MONEY;
	state.CreditsMax = Rule->MPMaxMoney;
	state.CreditsStep = 250;
	state.Credits = Session.Options.Credits;

	// Until a match starts from this screen, these options take the values of [MultiplayerDialogSettings].
	bool const rules_defaults = !Options_Started;
	state.GameSpeed = OptionsClass::Slider_From_Speed(rules_defaults ? Rule->MPGameSpeed : Session.Options.GameSpeed);

	state.Bases = Session.Options.Bases;
	state.Crates = Session.Options.Goodies;
	state.Fog = rules_defaults ? Rule->IsMPFogOfWar : Session.Options.FogOfWar;
	state.Bridges = Session.Options.BridgeDestruction;
	state.Redeploy = rules_defaults ? Rule->IsMPMCVRedeploys : Session.Options.MCVRedeploy;
	state.ShortGame = rules_defaults ? Rule->IsMPShortGame : Session.Options.ShortGame;
	state.MultiEngineer = rules_defaults ? Rule->IsMPMultiEngineer : Session.Options.CrapEngineers;
	state.SuperWeapons = rules_defaults ? Rule->IsMPSuperWeapons : Session.Options.SWAllowed;
	state.BuildOffAlly = rules_defaults ? Rule->IsMPBuildOffAlly : Session.Options.BuildOffAlly;
}


static void Restore_Remembered_Options(UISkirmishState & state)
{
	// The remembered setup comes back as it was left. Its options replace the rules' values, and its
	// map is used only while the map's file is on hand; the first map that is on hand takes its place.
	Load_Memory();
	for (SkirmishOption const & option : SKIRMISH_OPTIONS) {
		int const saved = Memory.*option.Saved;
		if (saved >= 0) {
			option.Restore(state, saved);
		}
	}

	// Only the session takes the map here. The loaded scenario is named when the game starts.
	int index = Find_Available_Scenario(Memory.Map.c_str());
	if (index < 0) {
		index = First_Available_Scenario();
	}
	Session.Options.ScenarioIndex = index;
	Select_Scenario_Session(index);
	state.MapName = Session.Options.ScenarioDescription;
	Fill_Starts(state);
}


static void Fill_Slots(UISkirmishState & state)
{
	// The last setup comes back from the remembered copy; a first run has one opponent.
	state.Slots.assign(UI_SKIRMISH_MAX_SLOTS, UISkirmishSlot());
	for (int row = 0; row < UI_SKIRMISH_MAX_SLOTS; row++) {
		state.Slots[row].Kind = row == 1 ? UI_SKIRMISH_SLOT_MEDIUM : UI_SKIRMISH_SLOT_OPEN;
		state.Slots[row].Color = row;
	}

	bool remembered = false;
	for (int row = 0; row < UI_SKIRMISH_MAX_SLOTS; row++) {
		UI_Skirmish_Slot_Parse(state, row, Memory.Slots[row]);
		remembered = remembered || !Memory.Slots[row].empty();
	}

	// The player's own country and color are the multiplayer preferences, which the network lobby
	// changes too; the list keeps only a choice of Random for the country.
	if (state.Slots[0].Side != 0 || !remembered) {
		for (int index = 0; index < (int)state.Sides.size(); index++) {
			if (state.Sides[index].Value == Session.House) {
				state.Slots[0].Side = index;
			}
		}
	}
	state.Slots[0].Color = Index_In_Range(Session.PrefColor, state.Colors.size()) ? Session.PrefColor : 0;
	state.Slots[0].Custom = Player_Color_Is_Custom(Session.PrefCustomColor) ? Session.PrefCustomColor : 0;
	state.Slots[0].Kind = UI_SKIRMISH_SLOT_OPEN;
}


void UI_Skirmish_State(UISkirmishState & state)
{
	state.Handle = Session.Handle;

	Fill_Choice_Tables(state);
	Fill_Rule_Options(state);
	Restore_Remembered_Options(state);
	Fill_Lobby(state);
	Fill_Slots(state);
	Apply_Layout(state);

	Clear_Vector(&Session.Players);
	Clear_Vector(&Session.Computers);

	Update_Network_Dialog_Preview();
	UI_Map_Preview_Image(state.Preview);
}


/// <summary>
/// Writes the lobby's setup to the debug log, one line for the options and one for each row, so an
/// autotest run can check what the lobby showed when it opened.
/// </summary>
static void Log_Lobby_Setup(UISkirmishState const & state)
{
	DebugString("AUTOTEST lobby map %s rows %d units %d credits %d tech %d speed %d bases %d crates %d fog %d bridges %d redeploy %d shortgame %d engineer %d superweapons %d buildoffally %d\n",
		Session.ScenarioFileName, state.Rows, state.UnitCount, state.Credits, state.TechLevel, state.GameSpeed,
		state.Bases, state.Crates, state.Fog, state.Bridges, state.Redeploy, state.ShortGame, state.MultiEngineer,
		state.SuperWeapons, state.BuildOffAlly);
	if (state.Declared) {
		DebugString("AUTOTEST lobby mode %s choice %s\n", state.Lobby.Mode.c_str(), state.Lobby.To_Text().c_str());
	}
	for (int row = 0; row < state.Rows && row < (int)state.Slots.size(); row++) {
		DebugString("AUTOTEST lobby row %d active %d %s\n", row, state.Is_Active(row) ? 1 : 0, UI_Skirmish_Slot_Text(state, row).c_str());
	}
}


bool UI_Skirmish_Dialog(void)
{
	UISkirmishState state;
	UI_Skirmish_State(state);

	UISkirmishEngineServiceClass service;
	UISkirmishPresenterClass presenter(service, std::move(state));
	if (AutoTest_Active()) {
		Log_Lobby_Setup(presenter.State);
	}
	std::unique_ptr<UIViewClass> view = UI_Skirmish_View(presenter);

	UIResult result = UI_Run_Modal(*view);
	if (result == UI_RESULT_FAILED_TO_OPEN) {
		return(false);
	}

	if (result != UI_RESULT_ACCEPTED || presenter.Choice != UI_SKIRMISH_START) {
		Remember_Preferences(presenter.State);
		return(false);
	}

	Commit(presenter.State);
	return(true);
}
