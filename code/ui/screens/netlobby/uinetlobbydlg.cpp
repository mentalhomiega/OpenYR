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
#include "autotest.h"
#include "csf.h"
#include "lobbycolor.h"
#include "conquer.h"
#include "data.h"
#include "diff.hh"
#include "globals.h"
#include "houstype.h"
#include "ipxmgr.h"
#include "dbgprint.h"
#include "forcestart.h"
#include "lanlobbymode.h"
#include "language/language.h"
#include "mapgen.h"
#include "modlobby.h"
#include "netdlg.h"
#include "netdlg2.h"
#include "netshare.h"
#include "spectators.h"
#include "startspots.h"
#include "options.h"
#include "ui/uilobbyrows.h"
#include "rules.h"
#include "session.h"
#include "strutil.h"
#include "ui/screens/colorpick/uicolorpick.h"
#include "ui/screens/scenario/uiscenario.h"
#include "ui/screens/netlobby/uinetlobby.h"
#include "ui/uiclamp.h"
#include "ui/uienginehost.h"
#include "ui/uipreview.h"
#include "ui/uishell.h"
#include "ui/uiview.h"
#include "watchlive.h"
#include "win.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <string>
#include <string_view>
#include <utility>


static int const UI_NET_MIN_MONEY = 2500;

static char const UI_NET_PLAIN[] = "#70ff00";

static UINetLobbyKind Kind_Of(Net2LobbyPhaseType phase)
{
	switch (phase) {
		case NET2_LOBBY_GAME_LIST: return(UI_NET_LOBBY_GAMES);
		case NET2_LOBBY_HOST: return(UI_NET_LOBBY_HOST);
		case NET2_LOBBY_GUEST: return(UI_NET_LOBBY_GUEST);
		default: return(UI_NET_LOBBY_NONE);
	}
}


/// <summary>
/// Gives a player row the picture of the country's side and the name of the country.
/// </summary>
static void Show_House(UINetPlayerRow & row, int country)
{
	bool const known = country >= HOUSE_FIRST && country < HouseTypes.Count();
	SideType side = known ? HouseTypes[country]->Side : SIDE_NONE;
	row.House = side == SIDE_GDI ? "gdii.pcx" : "nodi.pcx";
	// The country, as the side drop-down and the room's side column name it.
	row.Hint = known ? (char const *)HouseTypes[country]->Full_Name() : Fetch_String(TXT_NOD);
}


static void Log_Layout(UINetLobbyState const & state, LobbyLayoutType const & layout, char const * room)
{
	if (!AutoTest_Active()) {
		return;
	}
	std::string text = layout.Describe() + " map " + Session.ScenarioFileName + " ai " + std::to_string(state.AIPlayers);
	for (UINetPlayerRow const & row : state.Players) {
		text += "|row " + row.Name + " color " + row.Color + " " + row.Hint + (row.Note.empty() ? "" : " " + row.Note);
	}
	static std::string logged;
	if (text != logged) {
		logged = text;
		for (std::string_view line : Split_Views(text, '|')) {
			DebugString("AUTOTEST %s layout %.*s\n", room, (int)line.size(), line.data());
		}
	}
}


/// <summary>
/// Writes a lobby switch into Session.Options and returns false for a switch that has no option.
/// The caller sends the change to the other machines.
/// </summary>
bool UI_Net_Apply_Switch(UINetSwitch which, bool on)
{
	switch (which) {
		case UI_NET_BASES: Session.Options.Bases = on; break;
		case UI_NET_CRATES: Session.Options.Goodies = on; break;
		case UI_NET_SHORT_GAME: Session.Options.ShortGame = on; break;
		case UI_NET_ALLIES: Session.Options.AlliesAllowed = on; break;
		case UI_NET_HARVESTER_TRUCE: Session.Options.HarvTruce = on; break;
		case UI_NET_FOG_OF_WAR: Session.Options.FogOfWar = on; break;
		case UI_NET_BRIDGES: Session.Options.BridgeDestruction = on; break;
		case UI_NET_ENGINEER: Session.Options.CrapEngineers = on; break;
		case UI_NET_REDEPLOY: Session.Options.MCVRedeploy = on; break;
		case UI_NET_SUPERWEAPONS: Session.Options.SWAllowed = on; break;
		case UI_NET_BUILD_OFF_ALLY: Session.Options.BuildOffAlly = on; break;
		default: return(false);
	}
	return(true);
}


/// <summary>
/// Writes a lobby slider into Session.Options (the tech level into BuildLevel) and returns false for a
/// slider that has no option. The caller sends the change to the other machines.
/// </summary>
bool UI_Net_Apply_Slider(UINetSlider which, int value)
{
	switch (which) {
		case UI_NET_SPEED: Session.Options.GameSpeed = OptionsClass::Speed_From_Slider(value); break;
		case UI_NET_AI_PLAYERS: Session.Options.AIPlayers = value; break;
		case UI_NET_AI_LEVEL: Session.Options.AIDifficulty = (DiffType)value; break;
		case UI_NET_COMPUTER_AI: Session.Options.ComputerAI = Computer_AI_From_Number(value); break;
		case UI_NET_UNITS: Session.Options.UnitCount = value; break;
		case UI_NET_TECH: BuildLevel = value; break;
		case UI_NET_CREDITS: Session.Options.Credits = value; break;
		default: return(false);
	}
	return(true);
}


/// <summary>
/// Fills the option switches and sliders of a lobby state from Session.Options. The most computer
/// players and the least credits the lobby offers are its own.
/// </summary>
void UI_Net_Add_Selectors(UINetLobbyState & state)
{
	std::vector<std::string> names;
	for (UINetOption const & side : state.Sides) {
		if (side.Value >= 0) {
			names.push_back(side.Label);
		}
	}
	int const current = state.Side >= 0 && state.Side < (int)state.Sides.size() ? state.Sides[state.Side].Value : -1;
	state.FirstSelector = (int)state.Sides.size();
	for (LobbySelectorRowType const & row : Mod_Lobby_Selector_Rows(names)) {
		UINetOption option;
		option.Label = row.Label;
		option.Value = row.Value;
		option.Tip = row.Tip;
		if (row.Value == state.PickedSelector && current == state.PickedHouse) {
			state.Side = (int)state.Sides.size();
		}
		state.Sides.push_back(option);
	}
}


int UI_Net_Resolve_Side(UINetLobbyState & state, int row)
{
	if (row >= state.FirstSelector && row == state.Side && state.Sides[row].Value == state.PickedSelector) {
		// The box repeating the choice it shows keeps the country picked.
		for (int country = 0; country < state.FirstSelector; country++) {
			if (state.Sides[country].Value == state.PickedHouse) {
				return(country);
			}
		}
	}
	state.PickedSelector = 0;
	if (row < state.FirstSelector) {
		return(row);
	}
	std::vector<int> houses;
	std::vector<bool> barred;
	for (UINetOption const & side : state.Sides) {
		if (side.Value >= 0) {
			houses.push_back(side.Value);
			barred.push_back(side.Disabled);
		}
	}
	int const house = Mod_Lobby_Pick_House(Mod_Lobby_Selector_Pool(state.Sides[row].Value, houses, barred), -1);
	for (int country = 0; country < state.FirstSelector; country++) {
		if (house >= 0 && state.Sides[country].Value == house) {
			state.PickedSelector = state.Sides[row].Value;
			state.PickedHouse = house;
			DebugString("[Lobby] The country selector %s settled on %s.\n",state.Sides[row].Label.c_str(), state.Sides[country].Label.c_str());
			return(country);
		}
	}
	return(-1);
}


// The map's start positions as waypoint numbers, read again only when the file name changes.
std::vector<int> const & Map_Starts(char const * name)
{
	static std::string last_name;
	static std::vector<int> last_starts;
	if (last_name != name) {
		last_name = name;
		last_starts.clear();
		for (int index = 0; index < Session.Scenarios.Count(); index++) {
			if (_stricmp(Session.Scenarios[index]->Get_Filename(), name) == 0) {
				last_starts = RandomMapStartPositions(index);
				break;
			}
		}
	}
	return(last_starts);
}


void UI_Net_Fill_Teams_Starts(UINetLobbyState & state, int team, int start)
{
	state.HasTeams = true;
	state.Teams.clear();
	for (int index = -1; index < UI_NET_TEAMS; index++) {
		UINetOption option;
		option.Label = index < 0 ? std::string("None") : std::string(1, static_cast<char>('A' + index));
		option.Value = index;
		state.Teams.push_back(option);
	}
	state.Team = (team >= 0 && team < UI_NET_TEAMS) ? team + 1 : 0;
	state.Starts.clear();
	state.Start = 0;
	UINetOption random_start;
	random_start.Label = "Random";
	random_start.Value = -1;
	state.Starts.push_back(random_start);
	for (int waypoint : Map_Starts(Session.ScenarioFileName)) {
		UINetOption option;
		option.Label = std::to_string(waypoint + 1);
		option.Value = waypoint;
		if (start == waypoint) {
			state.Start = static_cast<int>(state.Starts.size());
		}
		state.Starts.push_back(option);
	}
}


void UI_Net_Add_Team_Start(UINetPlayerRow & row, int team, int start)
{
	if (team >= 0 && team < UI_NET_TEAMS) {
		row.Detail = std::string(1, static_cast<char>('A' + team));
	}
	row.Start = start >= 0 ? start + 1 : 0;
	if (start >= 0) {
		row.Detail += (row.Detail.empty() ? "#" : " #") + std::to_string(start + 1);
	}
}


void UI_Net_Fill_Options(UINetLobbyState & state, int ai_players_max, int credits_min)
{
	GameOptionsType const & options = Session.Options;
	state.Bases = options.Bases;
	state.Crates = options.Goodies;
	state.ShortGame = options.ShortGame;
	state.Allies = options.AlliesAllowed;
	state.HarvesterTruce = options.HarvTruce;
	state.FogOfWar = options.FogOfWar;
	state.Bridges = options.BridgeDestruction;
	state.MultiEngineer = options.CrapEngineers;
	state.Redeploy = options.MCVRedeploy;
	state.SuperWeapons = options.SWAllowed;
	state.BuildOffAlly = options.BuildOffAlly;

	state.GameSpeed = OptionsClass::Slider_From_Speed(options.GameSpeed);
	state.AIPlayers = options.AIPlayers;
	state.AIPlayersMax = ai_players_max;
	state.AILevel = options.AIDifficulty;
	state.ComputerAI = static_cast<int>(options.ComputerAI.All);
	state.UnitCountMin = 1;
	state.UnitCountMax = 10;
	state.UnitCount = options.UnitCount;
	state.TechLevelMax = MPLAYER_BUILD_LEVEL_MAX;
	state.TechLevel = BuildLevel;
	state.CreditsMin = credits_min;
	state.CreditsMax = Rule->MPMaxMoney;
	state.CreditsStep = 100;
	state.Credits = options.Credits;
}


void UI_Net_Fill_Lobby(UINetLobbyState & state, LobbyDeclarationsClass const & lobby, LobbyChoiceType const & choice, bool read_only)
{
	state.Declared = false;
	state.HasModes = false;
	state.Modes.clear();
	state.LobbyRows.clear();
	int const mode = lobby.Find_Mode(choice.Mode);
	if (lobby.Is_Empty() || mode < 0) {
		return;
	}

	state.HasModes = true;
	state.Declared = !lobby.Stock;
	for (int index = 0; index < static_cast<int>(lobby.Modes.size()); index++) {
		UINetOption option;
		option.Label = UI_Lobby_Mode_Label(lobby.Modes[index]);
		option.Disabled = !lobby.Mode_Is_Playable(index);
		state.Modes.push_back(option);
	}
	state.Mode = mode;
	int const locked = UI_Lobby_Build_Rows(lobby, choice, Session.ScenarioFileName, UI_NET_LOBBY_KEY, read_only, state.LobbyRows);
	state.ModeTip = UI_Lobby_Mode_Tip(lobby, mode, locked);
}


void UI_Net_Bar_Sides(UINetLobbyState & state, LobbyLayoutType const & layout)
{
	for (UINetOption & side : state.Sides) {
		side.Disabled = layout.Coop && !layout.Side_Allowed(side.Value);
	}
}


/// <summary>
/// Greys the teams and locks the switches that one of the game's own modes rules.
/// Lists the computer players a co-op or challenge map seats after the people, as locked rows: the level, the country
/// and the color are the map's, and the note says which start each holds.
/// </summary>
void UI_Net_Show_Layout(UINetLobbyState & state, LobbyLayoutType const & layout, char const * room)
{
	state.BasesLocked = layout.ForceBases;
	state.Bases = state.Bases || layout.ForceBases;
	state.AlliesLocked = layout.Teams != LobbyTeamRule::FREE;
	if (state.AlliesLocked) {
		state.Allies = layout.Teams == LobbyTeamRule::REQUIRED;
	}
	for (UINetOption & team : state.Teams) {
		team.Disabled = !layout.Team_Allowed(team.Value);
	}
	for (UINetOption & start : state.Starts) {
		start.Disabled = !layout.Start_Allowed(start.Value);
	}
	if (!layout.Coop) {
		return;
	}
	std::size_t seat = 0;
	for (LobbyEnemyType const & enemy : layout.Computers()) {
		UINetPlayerRow row;
		int const level = Opposite_Difficulty(layout.Difficulty >= 0 ? layout.Difficulty : DIFF_NORMAL);
		row.Name = Computer_Difficulty_Name(level);
		row.Color = UI_Color_Text(Lobby_Color_Ref(enemy.Color));
		Show_House(row, enemy.Side);
		row.Note = std::string("Set by the map, ") + (seat++ < layout.Allies.size() ? "on your team, " : "") + "start " + std::to_string(enemy.Start + 1);
		row.Start = enemy.Start + 1;
		row.Kickable = false;
		row.Computer = true;
		state.Players.push_back(row);
	}
	state.AILocked = true;
	state.AIPlayersMax = (int)layout.Computers().size();
	state.ModeTip += (state.ModeTip.empty() ? "" : " ") + std::string("The people share a team against the computer players the map seats.");
	Log_Layout(state, layout, room);
}


namespace
{

class UINetLobbyEngineServiceClass : public UINetLobbyServiceClass
{
	public:
		virtual void Read(UINetLobbyState & state) override;

		virtual void Set_Handle(char const * name) override;
		virtual void Select_Game(int index) override;
		virtual void Say(char const * text) override;
		virtual void Set_Side(int index) override;
		virtual void Set_Team(int index) override;
		virtual void Set_Start(int index) override;
		virtual int Resolve_Side(UINetLobbyState & state, int row) override { return(UI_Net_Resolve_Side(state, row)); }
		virtual void Set_Color(int index, unsigned int custom) override;
		virtual void Set_Switch(UINetSwitch which, bool on) override;
		virtual void Set_Slider(UINetSlider which, int value) override;
		virtual void Set_Extra_Seats(int seats) override;
		virtual void Set_Lobby_Mode(int index) override;
		virtual void Set_Lobby_Rows(std::vector<UISettingRow> const & rows) override;
		virtual void Kick(std::vector<std::string> const & names) override;
		virtual void Accept(void) override;
		virtual void Pick_Map(void) override;
		virtual void Join(void) override;
		virtual void Host(void) override;
		virtual bool Can_Start(void) override;
};


// The start positions of the host's map, or -1 when they are not known without reading the generated map again.
// A guest's own scenario index is not the host's choice, so the map is found by the file name the host announced.
static int Map_Start_Count(void)
{
	int index = Session.Options.ScenarioIndex;
	for (int each = 0; each < Session.Scenarios.Count() && Session.ScenarioFileName[0] != '\0'; each++) {
		if (stricmp(Session.Scenarios[each]->Get_Filename(), Session.ScenarioFileName) == 0) {
			index = each;
			break;
		}
	}
	if (index < 0 || index >= Session.Scenarios.Count() || stricmp(Session.Scenarios[index]->Get_Filename(), RANDOM_MAP_FILE_NAME) == 0) {
		return(-1);
	}
	int const starts = RandomMapWaypointCount(index);
	return(starts > 0 ? starts : -1);
}


// Says why the host cannot start yet, as Net2Can_Start would complain in the chat, or keeps the note given when nothing blocks.
// can_force is set when the only thing holding the host back is guests who have not pressed Accept and the start can go ahead
// without them (Force start); the note then says so.
static std::string Host_Start_Problem(std::string const & note, int starts, SeatCounts const & seats, bool & can_force)
{
	can_force = false;
	int const people = Net2Playing_Count();
	int const computers = Session.Options.AIPlayers;
	std::string const one_side = Net2_Sides_Problem();
	if (!one_side.empty()) {
		return(one_side);
	}
	if (people < 2 && computers == 0) {
		return("Start waits for another player to join, or for AI Players above 0.");
	}
	std::string const too_few = Lan_Lobby_Layout(true).People_Problem(people);
	if (!too_few.empty()) {
		return(too_few);
	}
	if (starts >= 0 && people + computers > seats.Total) {
		std::string who = std::to_string(people) + (people == 1 ? " person" : " people");
		if (computers > 0) {
			who += " and " + std::to_string(computers) + (computers == 1 ? " computer player" : " computer players");
		}
		who += ". ";
		if (seats.Extra < seats.ExtraMax) {
			return("This map has " + std::to_string(starts) + " numbered start positions, too few for " + who
				+ "Add Seat starts more players on open ground, or pick a larger map.");
		}
		return("This map seats " + std::to_string(seats.Total) + " players, too few for " + who + "Pick a larger map.");
	}
	std::vector<std::string> const waiting = Net2_Unaccepted();
	if (!waiting.empty()) {
		std::string const names = Force_Start_Names(waiting);
		std::string const blocked = Net2_Cannot_Play();
		if (!blocked.empty()) {
			return("Waiting for " + names + " to press Accept. Force start is off: " + blocked + " cannot play this match yet. The map or game mode files are missing, or there is no connection to another player.");
		}
		can_force = true;
		return("Waiting for " + names + " to press Accept. Force start goes ahead without them.");
	}
	return(note);
}


static std::string Late_Spectator_Tip(void)
{
	NetGlobal::LateSpectators const choice = Watch_Live_Choice();
	int const delay = choice.Delay;
	char behind[32];
	if (delay % 60 == 0) {
		std::snprintf(behind, sizeof(behind), delay == 60 ? "%d minute" : "%d minutes", delay / 60);
	} else {
		std::snprintf(behind, sizeof(behind), "%d seconds", delay);
	}
	return(std::string("People on your network can watch the match once it runs, ") + behind + " behind. They cannot give orders."
		+ (choice.Unlimited ? "" : " At most " + std::to_string(WatchStream::WATCHER_LIMIT) + " can watch at a time."));
}


static std::string Unlimited_Spectator_Tip(void)
{
	std::string const tip = "Lets more than " + std::to_string(WatchStream::WATCHER_LIMIT) + " late spectators watch at a time. The game itself serves at most "
		+ std::to_string(WatchStream::WATCHER_CEILING) + ". Each takes a part of the network speed of the host.";
	return(Watch_Live_Choice().Allowed ? tip : tip + " Needs Late Spectators.");
}


void UINetLobbyEngineServiceClass::Read(UINetLobbyState & state)
{
	state.Kind = Kind_Of(Net2LobbyPhase);
	state.Host = state.Kind == UI_NET_LOBBY_HOST;
	state.Answered = Net2Response() != UI_NET_NONE;
	state.Handle = Session.Handle;

	state.Games.clear();
	for (int index = 0; index < Session.Games.Count(); index++) {
		char buffer[80];
		if (index == 0) {
			std::snprintf(buffer, sizeof(buffer), "%s", Fetch_String(TXT_LOBBY));
		} else {
			NodeNameType * node = Session.Games[index];
			std::snprintf(buffer, sizeof(buffer), node->Game.IsOpen ? Fetch_String(TXT_THATGUYS_GAME) : Fetch_String(TXT_THATGUYS_GAME_BRACKET), node->Name);
		}

		UINetOption option;
		option.Label = buffer;
		if (index > 0) {
			option.Note = Net2Game_Mods(index);
		}
		state.Games.push_back(option);
	}

	if (Net2CurrentGame() >= (int)state.Games.size()) {
		state.Game = (int)state.Games.size() - 1;
	} else {
		state.Game = Net2CurrentGame() < 0 ? 0 : Net2CurrentGame();
	}

	bool const watch = Net2Can_Watch_Game();
	bool const running = !watch && Net2Game_Closed();
	state.CanJoin = state.Game >= 1 && !running;
	state.JoinLabel = watch ? "Watch" : running ? "Running" : Fetch_String(TXT_JOIN);
	state.JoinTip = watch ? "This match is running. Watch it with a delay."
		: running ? "This match is running, so nobody can join it. Its host does not offer it to spectators."
		: state.CanJoin ? "Join the picked game." : "Pick a game from the list first.";
	state.LateRow = state.Kind == UI_NET_LOBBY_HOST || state.Kind == UI_NET_LOBBY_GUEST;
	NetGlobal::LateSpectators const late = Watch_Live_Choice();
	state.LateSpectators = late.Allowed;
	state.LateTip = Late_Spectator_Tip();
	state.UnlimitedSpectators = late.Unlimited;
	state.UnlimitedTip = Unlimited_Spectator_Tip();

	UI_Fill_Stock_Colors(state.Colors, UI_Stock_Color_Count());
	state.Players.clear();
	if (state.Kind == UI_NET_LOBBY_GAMES && Net2CurrentGame() == 0) {
		UINetPlayerRow row;
		row.Name = Session.Handle;
		row.Color = UI_NET_PLAIN;
		state.Players.push_back(row);

		for (int index = 1; index < Session.Chat.Count(); index++) {
			UINetPlayerRow other;
			other.Name = Session.Chat[index]->Name;
			other.Color = UI_NET_PLAIN;
			state.Players.push_back(other);
		}
	} else {
		for (int index = 0; index < Session.Players.Count(); index++) {
			NodeNameType * who = Session.Players[index];

			UINetPlayerRow row;
			row.Name = who->Name;
			row.Color = Player_Color_Is_Custom(who->Player.CustomColor) ? UI_Color_CSS(Player_Color_Preview(who->Player.CustomColor)) : UI_Color_Text(Lobby_Color_Ref(who->Player.Color));

			Show_House(row, who->Player.House);
			int const stock = who->Player.Color;
			row.ColorName = UI_Color_Button_Name(Index_In_Range(stock, state.Colors.size()) ? state.Colors[stock].Label : std::string(), who->Player.CustomColor);
			if (who->Player.IsObserver) {
				// A spectator holds a colour out of sight so the houses stay in the same order on every machine.
				row.Hint = Spectator_Word();
				row.Detail = Spectator_Word();
				row.ColorName.clear();
				row.Color = UI_NET_PLAIN;
			}

			bool const hosts = std::strcmp(who->Name, Session.GameName) == 0;
			if (hosts) {
				who->Player.Status = 1;
			}
			row.Set_Standing(hosts, who->Player.Status != 0);

			state.Players.push_back(row);
		}
	}

	LobbyLayoutType layout;
	bool const in_room = Lan_Lobby_Offered() && (state.Kind == UI_NET_LOBBY_HOST || state.Kind == UI_NET_LOBBY_GUEST);
	if (in_room) {
		if (state.Host && Lan_Lobby_Settle_Seats()) {
			PumpGameopts(1, 0);
		}
		layout = Lan_Lobby_Layout(state.Host);
	}

	// Teams and starts, as an online room has them. A co-op map settles both itself.
	state.HasTeams = false;
	if (state.Kind == UI_NET_LOBBY_HOST || state.Kind == UI_NET_LOBBY_GUEST) {
		if (state.Host && Net2_Settle_Teams_Starts(layout)) {
			PumpGameopts(1, 0);
		}
		if (!layout.Coop && Session.Players.Count() > 0) {
			NodeNameType const * self = Session.Players[0];
			UI_Net_Fill_Teams_Starts(state, self->Player.Team, self->Player.SpawnChoice);
		}
		for (int index = 0; index < static_cast<int>(state.Players.size()) && index < Session.Players.Count(); index++) {
			UI_Net_Add_Team_Start(state.Players[index], Session.Players[index]->Player.Team, Session.Players[index]->Player.SpawnChoice);
		}
	}

	state.Chat.clear();
	state.LastSaid.clear();
	for (NetChatLineType const & line : Net2_Chat_Log()) {
		UINetChatLine copy;
		copy.Text = line.Text;
		copy.Color = (line.Color == -1) ? UI_NET_PLAIN : UI_Color_Text((COLORREF)line.Color);
		state.Chat.push_back(copy);
		if (line.Color != -1 && !(state.Handle.size() > 0 && line.Text.rfind(state.Handle + ": ", 0) == 0)) {
			state.LastSaid = line.Text;
		}
	}
	state.Starting = Net2Response() == UI_NET_STARTED;

	state.Sides.clear();
	state.Side = 0;
	bool const watching = Net2Is_Watching(0);
	state.Watching = watching;
	UI_Fill_Multiplay_Sides(state.Sides, watching ? -1 : Session.House, &state.Side);
	UI_Net_Bar_Sides(state, layout);
	if (state.Kind == UI_NET_LOBBY_HOST || state.Kind == UI_NET_LOBBY_GUEST) {
		UINetOption watch;
		watch.Label = Spectator_Word();
		watch.Value = LOBBY_SPECTATOR_SIDE;
		watch.Disabled = !watching && !Net2Spectators_Allowed();
		if (watching) {
			state.Side = static_cast<int>(state.Sides.size());
		}
		state.Sides.push_back(watch);
	}
	UI_Net_Add_Selectors(state);

	state.Color = (Session.ColorIdx >= 0 && Session.ColorIdx < (int)state.Colors.size()) ? Session.ColorIdx : 0;
	state.CustomColor = Player_Color_Is_Custom(Session.CustomColor) ? Session.CustomColor : 0;
	state.Rivals.clear();
	for (int index = 0; index < Session.Players.Count(); index++) {
		NodeNameType const * who = Session.Players[index];
		if (strcmp(who->Name, Session.Handle) == 0) {
			continue;
		}
		UIColorPickRival rival;
		rival.Custom = Player_Color_Is_Custom(who->Player.CustomColor);
		rival.Color = rival.Custom ? Player_Color_Preview(who->Player.CustomColor) : UI_Stock_Color_RGB(who->Player.Color);
		state.Rivals.push_back(rival);
	}

	state.MapName = Session.Options.ScenarioDescription;
	UI_Map_Preview_Image(state.Preview);
	state.PinSpots = Scenario_Start_Spots_Named(Room_Map_Is_Here() ? Session.ScenarioFileName : "");

	// A mod's declared lobby: the host chooses, and a guest sees the host's choice, or why it cannot be played.
	bool humans_only = false;
	state.StartNote.clear();
	state.Declared = false;
	state.HasModes = false;
	state.Modes.clear();
	state.LobbyRows.clear();
	if (Lan_Lobby_Offered() && (state.Kind == UI_NET_LOBBY_HOST || state.Kind == UI_NET_LOBBY_GUEST)) {
		LobbyDeclarationsClass const & lobby = Match_Lobby(true);
		LobbyChoiceType const & choice = state.Host ? Lan_Lobby_Host_Choice() : Lan_Lobby_Guest_Choice();
		UI_Net_Fill_Lobby(state, lobby, choice, !state.Host);
		int const mode = lobby.Find_Mode(choice.Mode);
		humans_only = mode >= 0 && lobby.Modes[mode].HumanPlayersOnly;
	}
	if (state.Kind == UI_NET_LOBBY_GUEST) {
		state.StartNote = Net2_Guest_Problem();
	}
	// The computer players take start positions too, so the map's starts, with the seats the host added, less the people cap
	// them, and a mod's player limit caps the whole match.
	int const starts = Map_Start_Count();
	int const playing = Net2Playing_Count();
	int const watching_count = Session.Players.Count() - playing;
	SeatCounts const seats = Seat_Counts(starts, Session.ExtraSeats, Session.MaxPlayers, playing, humans_only);
	if (state.Host) {
		Session.ExtraSeats = seats.Extra;
	}
	int const computers_max = state.Host ? seats.ComputersMax : std::max(seats.ComputersMax, Session.Options.AIPlayers);
	state.SeatRow = true;
	state.ExtraSeats = seats.Extra;
	state.CanAddSeat = state.Host && seats.Extra < seats.ExtraMax;
	state.CanRemoveSeat = state.Host && seats.Extra > 0;
	state.SeatNote.clear();
	int const open_ground = Open_Ground_Starts(starts, playing + Session.Options.AIPlayers);
	if (open_ground > 0 && playing + Session.Options.AIPlayers <= seats.Total) {
		state.SeatNote = std::to_string(open_ground) + " of " + std::to_string(playing + Session.Options.AIPlayers)
			+ " players start on open ground: the map has " + std::to_string(starts) + " numbered starts.";
	}
	if (state.Host && !layout.Coop && Session.Options.AIPlayers > computers_max) {
		Session.Options.AIPlayers = computers_max;
		PumpGameopts(1, 0);
	}
	UI_Net_Fill_Options(state, computers_max, UI_NET_MIN_MONEY);
	state.AILocked = false;
	UI_Net_Show_Layout(state, layout, "lan");

	state.CanAccept = state.Kind == UI_NET_LOBBY_GUEST && Session.Players.Count() > 0 && Session.Players[0]->Player.Status == 0
		&& state.StartNote.empty();
	state.CanGo = true;
	if (state.Kind == UI_NET_LOBBY_GUEST && state.StartNote.empty() && Session.Players.Count() > 0) {
		// A generated map's picture comes from the host. Any other map the guest lacks has none until it is sent.
		bool const map_comes = !Room_Map_Is_Here() && stricmp(Session.ScenarioFileName, RANDOM_MAP_FILE_NAME) != 0;
		state.StartNote = (map_comes ? "The host sends you this map at the start. " : "The host sets the game options. ") + (Session.Players[0]->Player.Status == 0
			? std::string("Press Accept when you are ready.") : "Waiting for " + std::string(Session.GameName) + " to start the game.");
	}
	if (state.Kind == UI_NET_LOBBY_HOST) {
		bool can_force = false;
		state.StartNote = Host_Start_Problem(state.StartNote, starts, seats, can_force);
		state.CanGo = state.StartNote.empty() || can_force;
		state.GoForces = can_force;
		state.NotReady = Net2_Unaccepted();
	}
}


void UINetLobbyEngineServiceClass::Set_Handle(char const * name)
{
	Net2Set_Handle(name);
}


void UINetLobbyEngineServiceClass::Select_Game(int index)
{
	Net2Select_Game(index);
}


void UINetLobbyEngineServiceClass::Say(char const * text)
{
	Net2Send_Chat(text);
}


void UINetLobbyEngineServiceClass::Set_Side(int index)
{
	if (index == UI_Multiplay_House_Count() && (Net2LobbyPhase == NET2_LOBBY_HOST || Net2LobbyPhase == NET2_LOBBY_GUEST)) {
		if (Net2LobbyPhase == NET2_LOBBY_HOST) {
			if (Net2_Host_Watch(true)) {
				PumpGameopts(1, 0);
			}
		} else {
			// The row shows the choice at once; the host's next player list confirms it or restores the old one.
			if (Session.Players.Count() > 0 && Net2Spectators_Allowed()) {
				Session.Players[0]->Player.IsObserver = true;
			}
			Net2Request_House_And_Color(LOBBY_SPECTATOR_SIDE, Session.ColorIdx, Session.CustomColor);
		}
		return;
	}
	int country = Net2Country_At(index);
	if (country < 0 || !Lan_Lobby_Layout(Net2LobbyPhase == NET2_LOBBY_HOST).Side_Allowed(country)) {
		return;
	}

	if (Net2LobbyPhase == NET2_LOBBY_HOST) {
		if (!Net2_Host_Watch(false)) {
			return;
		}
		Session.House = country;
		if (Session.Players.Count() > 0) {
			Session.Players[0]->Player.House = Session.House;
		}
		PumpGameopts(1, 0);
	} else {
		Session.House = country;
		if (Session.Players.Count() > 0) {
			Session.Players[0]->Player.IsObserver = false;
		}
		Net2Request_House_And_Color(country, Session.ColorIdx, Session.CustomColor);
	}
}


void UINetLobbyEngineServiceClass::Set_Team(int index)
{
	if (index >= 0 && index <= UI_NET_TEAMS && Session.Players.Count() > 0 && !Net2Is_Watching(0)) {
		Net2Take_Team_Start(index - 1, Session.Players[0]->Player.SpawnChoice);
	}
}


void UINetLobbyEngineServiceClass::Set_Start(int index)
{
	std::vector<int> const & starts = Map_Starts(Session.ScenarioFileName);
	if (index >= 0 && index <= static_cast<int>(starts.size()) && Session.Players.Count() > 0 && !Net2Is_Watching(0)) {
		Net2Take_Team_Start(Session.Players[0]->Player.Team, index == 0 ? -1 : starts[index - 1]);
	}
}


void UINetLobbyEngineServiceClass::Set_Color(int index, unsigned int custom)
{
	if (index < 0 || index >= Lobby_Color_Count() || (custom != 0 && !Player_Color_Is_Custom(custom))) {
		return;
	}

	if (Net2LobbyPhase == NET2_LOBBY_HOST) {
		Net2Host_Take_Color(index, custom);
	} else {
		Session.PrefColor = index;
		Net2Request_House_And_Color(Net2Is_Watching(0) ? LOBBY_SPECTATOR_SIDE : Session.House, index, custom);
	}
}


void UINetLobbyEngineServiceClass::Set_Switch(UINetSwitch which, bool on)
{
	if (which == UI_NET_LATE_SPECTATORS || which == UI_NET_UNLIMITED_SPECTATORS) {
		if (Net2LobbyPhase == NET2_LOBBY_HOST) {
			if (which == UI_NET_LATE_SPECTATORS) {
				Watch_Live_Allow(on);
			} else {
				Watch_Live_Lift_Limit(on);
			}
			PumpGameopts(1, 0);
		}
		return;
	}
	if (!UI_Net_Apply_Switch(which, on)) {
		return;
	}

	PumpGameopts(1, 0);
}


void UINetLobbyEngineServiceClass::Set_Slider(UINetSlider which, int value)
{
	if (!UI_Net_Apply_Slider(which, value)) {
		return;
	}

	PumpGameopts(1, 0);
}


void UINetLobbyEngineServiceClass::Set_Extra_Seats(int seats)
{
	if (Net2LobbyPhase != NET2_LOBBY_HOST) {
		return;
	}
	Session.ExtraSeats = std::max(0, seats);
	PumpGameopts(1, 0);
}


void UINetLobbyEngineServiceClass::Set_Lobby_Mode(int index)
{
	LobbyDeclarationsClass const & lobby = Match_Lobby(true);
	if (Net2LobbyPhase != NET2_LOBBY_HOST || !lobby.Mode_Is_Playable(index)) {
		return;
	}
	Lan_Lobby_Host_Choice().Mode = lobby.Modes[index].Name;
	Lan_Lobby_Settle_Host();
	PumpGameopts(1, 0);
	DebugString("[Lobby] LAN game mode %s on %s, %d maps offered.\n", lobby.Modes[index].Name.c_str(), Session.ScenarioFileName,
		AutoTest_Active() ? Mod_Lobby_Maps_Offered(lobby, index) : -1);
}


void UINetLobbyEngineServiceClass::Set_Lobby_Rows(std::vector<UISettingRow> const & rows)
{
	if (Net2LobbyPhase != NET2_LOBBY_HOST) {
		return;
	}
	UI_Lobby_Take_Rows(rows, UI_NET_LOBBY_KEY, Lan_Lobby_Host_Choice());
	PumpGameopts(1, 0);
}


void UINetLobbyEngineServiceClass::Kick(std::vector<std::string> const & names)
{
	for (std::string const & name : names) {
		Net2Kick(name.c_str());
	}

}


void UINetLobbyEngineServiceClass::Accept(void)
{
	if (Session.Players.Count() == 0) {
		return;
	}

	Session.Players[0]->Player.Status = 1;
	SendPublicGameopts("A1");
}


void UINetLobbyEngineServiceClass::Pick_Map(void)
{
	// The lobby offers only the maps its mode lists.
	int const mode = Lan_Lobby_Offered() ? Match_Lobby(true).Find_Mode(Lan_Lobby_Host_Choice().Mode) : -1;
	UI_Scenario_Dialog_Mode(true, mode);
	Net2Pick_Map();
	UI_Scenario_Dialog_Mode(true, -1);
}


void UINetLobbyEngineServiceClass::Join(void)
{
	Net2Join_Game();
}


void UINetLobbyEngineServiceClass::Host(void)
{
	Net2Host_Game();
}


bool UINetLobbyEngineServiceClass::Can_Start(void)
{
	return(Net2Can_Start(!Net2_Unaccepted().empty()));
}

}


UINetLobbyServiceClass & UI_Net_Lobby_Service(void)
{
	static UINetLobbyEngineServiceClass service;
	return(service);
}


UINetChoice UI_Net_Lobby_Run(void)
{
	UINetLobbyState state;
	UI_Net_Lobby_Service().Read(state);

	if (state.Kind == UI_NET_LOBBY_NONE) {
		Net2_Service_Lobby();
		return(UI_NET_NONE);
	}

	UINetLobbyPresenterClass presenter(UI_Net_Lobby_Service(), std::move(state));
	std::unique_ptr<UIViewClass> view = (presenter.State.Kind == UI_NET_LOBBY_GAMES)
		? UI_Net_Browser_View(presenter)
		: UI_Net_Setup_View(presenter);

	if (UIShell.Run_Modal(*view, Net2_Service_Lobby) == UI_RESULT_FAILED_TO_OPEN) {
		return(UI_NET_CANCEL);
	}

	// The host agreed to start without the players the question named. A start without somebody it did not name does not
	// go ahead: the lobby shows the new list and the host presses again.
	if (presenter.Choice == UI_NET_GO && !Force_Start_Covers(presenter.Forced, Net2_Unaccepted())) {
		PMessagePrintf(-1, "The players who are not ready changed, so the match did not start. Press Force start again.");
		return(UI_NET_NONE);
	}
	return(presenter.Choice);
}
