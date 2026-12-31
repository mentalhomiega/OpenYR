/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "ui/screens/cncnetlobby/uicncnetroom.h"
#include "ui/screens/cncnetlobby/uicncnetmatch.h"

#include "_rules.h"
#include "_ui.h"
#include "_deploymentconfig.h"
#include "deploymentconfig.h"
#include "autosave.h"
#include "autotest.h"
#include "ccfile.h"
#include "cncnet/cncnetgame.h"
#include "cncnet/cncnetlobby.h"
#include "cncnet/cncnetnative.h"
#include "cncnet/cncnetroom.h"
#include "cncnet/cncnetsession.h"
#include "cncnet/cncnetsha1.h"
#include "cncnet/cncnetspawn.h"
#include "cncnet/cncnettext.h"
#include "cncnet/cncnettunnel.h"
#include "cncnet/cncnettunnelchoice.h"
#include "cncnet/cncnettunnellist.h"
#include "cncnet/tcpstream.h"
#include "cncnet/watchrelay.h"
#include "cncnet/watchrequest.h"
#include "conquer.h"
#include "data.h"
#include "diff.hh"
#include "diskfile.h"
#include "gamedirs.h"
#include "globals.h"
#include "goptions.h"
#include "houstype.h"
#include "language/language.h"
#include "lobbycolor.h"
#include "lobbymodes.h"
#include "mapgen.h"
#include "misc.h"
#include "modlobby.h"
#include "mods.h"
#include "monotonic.h"
#include "netshare.h"
#include "nettiming.h"
#include "playercolor.h"
#include "roomcomputers.h"
#include "rules.h"
#include "sdl/sdlwindow.h"
#include "spawner.h"
#include "spectators.h"
#include "session.h"
#include "shellmap.h"
#include "startspots.h"
#include "strutil.h"
#include "theme.h"
#include "ui/screens/netlobby/uinetlobby.h"
#include "ui/screens/room/uiroomdlg.h"
#include "ui/uicncnetignore.h"
#include "ui/uiclamp.h"
#include "ui/screens/scenario/uiscenario.h"
#include "ui/uienginehost.h"
#include "ui/uilobbyrows.h"
#include "ui/uipreview.h"
#include "ui/uishell.h"
#include "ui/uiview.h"
#include "version.h"
#include "watchlive.h"
#include "win.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <optional>
#include <random>
#include <string>


namespace
{

char const PLAIN[] = "#70ff00";

int Option_Int(std::map<std::string, std::string> const & options, char const * key, int fallback)
{
	auto const found = options.find(key);
	return(found == options.end() ? fallback : std::atoi(found->second.c_str()));
}


bool Option_Bool(std::map<std::string, std::string> const & options, char const * key, bool fallback)
{
	return(Option_Int(options, key, fallback ? 1 : 0) != 0);
}


int Find_Scenario(std::string const & file)
{
	std::vector<std::string> names;
	for (int index = 0; index < Session.Scenarios.Count(); index++) {
		names.emplace_back(Session.Scenarios[index]->Get_Filename());
	}
	return(CnCNet_Find_Local_Map(file, names));
}


std::string File_SHA1(char const * name)
{
	CCFileClass file(name);
	if (!file.Is_Available() || !file.Open()) {
		return(std::string());
	}
	CnCNetSHA1Class sha;
	char buffer[4096];
	for (;;) {
		long const read = file.Read(buffer, sizeof(buffer));
		if (read <= 0) {
			break;
		}
		sha.Update(buffer, static_cast<std::size_t>(read));
	}
	file.Close();

	return(CnCNet_Hex_Digest(sha.Finish()));
}


// The map file's SHA-1, read again only when the file name changes.
std::string Map_SHA1(char const * name)
{
	static std::string last_name;
	static std::string last_hash;
	if (last_name != name) {
		last_name = name;
		last_hash = File_SHA1(name);
	}
	return(last_hash);
}


// Map_Is_Shipped for the map, looked up again only when the file name changes.
bool Is_Shipped(char const * name)
{
	static std::string last_name;
	static bool last_shipped = false;
	if (last_name != name) {
		last_name = name;
		last_shipped = Map_Is_Shipped(name);
	}
	return(last_shipped);
}


// The local file for the map in the host's options, or empty when this machine lacks it or holds a different copy.
std::string Playable_Map(std::map<std::string, std::string> const & options)
{
	auto const map = options.find(CNCNET_OPTION_MAP);
	int const index = map == options.end() ? -1 : Find_Scenario(map->second);
	if (index < 0) {
		return(std::string());
	}
	std::string const file = Session.Scenarios[index]->Get_Filename();
	if (!CCFileClass(file.c_str()).Is_Available()) {
		return(std::string());
	}
	auto const hash = options.find(CNCNET_OPTION_MAP_SHA1);
	if (hash != options.end() && !hash->second.empty() && hash->second != Map_SHA1(file.c_str())) {
		return(std::string());
	}
	return(file);
}


// The seats of the current map: its numbered starts and the seats the host added, within the rules' limit. The people
// count only decides how many computer players fit beside them.
SeatCounts Room_Seat_Counts(int people, bool humans_only)
{
	std::vector<int> const & starts = Map_Starts(Session.ScenarioFileName);
	SeatCounts counts = Seat_Counts(starts.empty() ? -1 : static_cast<int>(starts.size()), Session.ExtraSeats, Session.MaxPlayers, people, humans_only);
	counts.ComputersMax = std::min(counts.ComputersMax, CnCNet_Max_AI_Players(counts.Total));
	return(counts);
}


// How many players, human and computer, the current map holds.
int Map_Player_Limit(void)
{
	return(Room_Seat_Counts(0, false).Total);
}


// A room above MAX_CNCNET_PLAYERS seats offers all sixteen colors, since its people need one each.
int Room_Color_Count(void)
{
	return(Map_Player_Limit() > MAX_CNCNET_PLAYERS ? std::min(PLAYER_COLOR_LISTED_MAX, UI_Stock_Color_Count()) : std::min(MAX_MPLAYER_COLORS, UI_Stock_Color_Count()));
}


// The text colour of a room color: the stock table's for the first eight, which the host's mods may recolour, and the
// lobby's swatch for the rest.
std::string Room_Color_Text(int color)
{
	return(color < MAX_MPLAYER_COLORS ? UI_Color_Text(PlayerColorTable[color]) : UI_Color_Text(Lobby_Color_Ref(color)));
}


// Puts the guest's or host's seat state back as a new room found it when the room screen ends.
class RoomSeatGuardClass
{
	public:
		RoomSeatGuardClass(void) { Session.ExtraSeats = 0; }
		~RoomSeatGuardClass(void)
		{
			Session.ExtraSeats = 0;
			Lobby_Colors_Widen(false);
		}
};


// The host's choice of mode and options in a mod's declared lobby, kept for as long as the game runs so that a new room
// starts where the last one left off.
LobbyChoiceType HostLobbyChoice;


bool Lobby_Offered(void)
{
	return(!Match_Lobby(true).Is_Empty());
}


std::string Lobby_Signature_Text(LobbyDeclarationsClass const & lobby)
{
	char text[48];
	std::snprintf(text, sizeof(text), "%s", lobby.Declared_Text().c_str());
	return(text);
}


// Puts the host's lobby choice into the room's options. A declared lobby's options set the match's own, so the room's
// stock switches and sliders it replaces are not sent, which keeps the options line short.
void Add_Lobby_Options(std::map<std::string, std::string> & options)
{
	if (!Lobby_Offered()) {
		return;
	}
	if (Match_Lobby(true).Stock) {
		// The first mode is the match a room without the option plays, so its options stay as they always were.
		if (Stock_Lobby_Mode(HostLobbyChoice.Mode) >= 0) {
			options[CNCNET_OPTION_LOBBY_MODE] = HostLobbyChoice.Mode;
		}
		return;
	}
	for (char const * stock : {CNCNET_OPTION_BASES, CNCNET_OPTION_CRATES, CNCNET_OPTION_SHORT_GAME, CNCNET_OPTION_ALLIES, CNCNET_OPTION_HARV_TRUCE,
			CNCNET_OPTION_FOG_OF_WAR, CNCNET_OPTION_BRIDGES, CNCNET_OPTION_MULTI_ENGINEER, CNCNET_OPTION_MCV_REDEPLOY, CNCNET_OPTION_SUPERWEAPONS,
			CNCNET_OPTION_BUILD_OFF_ALLY, CNCNET_OPTION_GAME_SPEED,
			CNCNET_OPTION_UNIT_COUNT, CNCNET_OPTION_TECH_LEVEL, CNCNET_OPTION_CREDITS}) {
		options.erase(stock);
	}
	LobbyDeclarationsClass const & lobby = Match_Lobby(true);
	options[CNCNET_OPTION_LOBBY_MODE] = HostLobbyChoice.Mode;
	options[CNCNET_OPTION_LOBBY_CHOICE] = lobby.Choice_Tokens(HostLobbyChoice);
	options[CNCNET_OPTION_LOBBY_SIGNATURE] = Lobby_Signature_Text(lobby);
}


// The host's lobby choice in the room's options, read against this machine's declarations: by name, or, from a host
// that sends the earlier digits, by position when both declare the same files. Empty when read, or why not.
std::string Read_Lobby_Choice(std::map<std::string, std::string> const & options, LobbyDeclarationsClass const & lobby, LobbyChoiceType & choice)
{
	choice = LobbyChoiceType();
	auto const mode = options.find(CNCNET_OPTION_LOBBY_MODE);
	auto const names = options.find(CNCNET_OPTION_LOBBY_CHOICE);
	if (mode == options.end()) {
		return(std::string());
	}
	if (names != options.end() || lobby.Stock) {
		return(lobby.Choice_From_Tokens(mode->second, names != options.end() ? names->second : std::string(), choice));
	}
	auto const signature = options.find(CNCNET_OPTION_LOBBY_SIGNATURE);
	auto const values = options.find(CNCNET_OPTION_LOBBY_VALUES);
	if (signature == options.end() || signature->second.substr(0, 8) != Lobby_Signature_Text(lobby).substr(0, 8)
		|| values == options.end() || !lobby.Choice_From_Digits(mode->second, values->second, choice)) {
		return("Your game mode and option files differ from the host's. Install the same mod files as the host.");
	}
	return(std::string());
}


// Why this machine cannot play the lobby choice in the host's options, in plain words, or empty when it can, or when
// the host declares none.
std::string Lobby_Problem(std::map<std::string, std::string> const & options)
{
	auto const mode = options.find(CNCNET_OPTION_LOBBY_MODE);
	if (mode == options.end()) {
		return(std::string());
	}
	LobbyDeclarationsClass const & lobby = Match_Lobby(true);
	LobbyChoiceType choice;
	if (lobby.Is_Empty()) {
		return("The host plays a game mode (" + mode->second + ") that your copy of the game does not have. Install the host's mod files.");
	}
	std::string const problem = Read_Lobby_Choice(options, lobby, choice);
	if (!problem.empty()) {
		auto const host = options.find(CNCNET_OPTION_LOBBY_SIGNATURE);
		DebugString("[CnCNet] Lobby files: the host declares %s, this machine %s; %s\n", host == options.end() ? "nothing" : host->second.c_str(),
			lobby.Declared_Text().c_str(), problem.c_str());
		return(problem);
	}
	int const place = lobby.Find_Mode(choice.Mode);
	if (!lobby.Mode_Is_Playable(place)) {
		return("The host's game mode " + choice.Mode + " cannot be played here. " + lobby.Modes[place].Problem);
	}
	return(std::string());
}


// The mode a choice names, or -1.
int Lobby_Mode_Of(LobbyChoiceType const & choice)
{
	return(Match_Lobby(true).Find_Mode(choice.Mode));
}


// Takes the lobby's first mode when the host has none yet, and a map the mode offers.
void Settle_Host_Lobby(bool opening)
{
	LobbyDeclarationsClass const & lobby = Match_Lobby(true);
	if (lobby.Is_Empty()) {
		return;
	}
	if (!lobby.Mode_Is_Playable(Lobby_Mode_Of(HostLobbyChoice))) {
		HostLobbyChoice.Mode = lobby.Modes[std::max(0, lobby.Playable_Mode(0))].Name;
	}
	int const mode = Lobby_Mode_Of(HostLobbyChoice);
	int const index = Mod_Lobby_Map_For_Mode(lobby, mode, opening);
	if (index >= 0 && index != Session.Options.ScenarioIndex && Set_Scenario_Info_From_Index(index)) {
		Session.Options.ScenarioIndex = index;
	}
	if (lobby.Modes[mode].HumanPlayersOnly) {
		Session.Options.AIPlayers = 0;
	}
}


// The room's computer players with their random colors and selectors settled, the same on every machine of the match.
ComputerSeatListType Drawn_Computers(std::map<std::string, std::string> const & options, CnCNetMatchType const & match)
{
	ComputerSeatListType const chosen = CnCNet_Computer_Seats(options);
	ComputerSeatListType seats;
	for (int seat = 0; seat < CnCNet_Option_Number(options, CNCNET_OPTION_AI_PLAYERS, 0, 0, CNCNET_MAX_AI_PLAYERS); seat++) {
		seats.push_back(Computer_Seat_At(chosen, seat));
	}
	ComputerSeatLimitsType limits;
	limits.Colors = Room_Color_Count();
	for (CnCNetMatchSeatType const & seat : match.Seats) {
		limits.HeldColors.push_back(seat.Color);
	}
	Room_Computers_Draw(seats, static_cast<unsigned int>(match.Seed), limits);
	return(seats);
}


// The computer players of a match, with the launch keys and the choice it plays for the lobby choice in the room's options.
CnCNetLobbyLaunchType Lobby_Launch(std::map<std::string, std::string> const & options, CnCNetMatchType const & match)
{
	CnCNetLobbyLaunchType launch;
	launch.Computers = Drawn_Computers(options, match);
	LobbyDeclarationsClass const & lobby = Match_Lobby(true);
	auto const mode = options.find(CNCNET_OPTION_LOBBY_MODE);
	auto const map = options.find(CNCNET_OPTION_MAP);
	LobbyChoiceType choice;
	if (mode == options.end() || map == options.end() || !Read_Lobby_Choice(options, lobby, choice).empty()) {
		return(launch);
	}
	launch.Keys.emplace_back("UIGameMode", lobby.Stock ? lobby.Modes[lobby.Find_Mode(choice.Mode)].UIName : choice.Mode);
	for (LobbyKeyValueType const & key : Mod_Lobby_Launch_Keys(choice, map->second.c_str(), true)) {
		launch.Keys.emplace_back(key.Key, key.Value);
	}
	launch.Mode = choice.Mode;
	launch.Values = choice.Values;
	LobbyLayoutType const layout = lobby.Layout(lobby.Find_Mode(choice.Mode), map->second);
	if (layout.Coop) {
		launch.Computers.clear();
		for (LobbyEnemyType const & enemy : layout.Computers()) {
			ComputerSeatType seat;
			seat.Level = layout.Difficulty >= 0 ? Opposite_Difficulty(layout.Difficulty) : ComputerSeatType::LEVEL_OF_MATCH;
			seat.Country = enemy.Side;
			seat.Color = enemy.Color;
			seat.Start = enemy.Start;
			launch.Computers.push_back(seat);
		}
	}
	return(launch);
}


std::map<std::string, std::string> Session_Options(void);


// A guest's own game setup, put back when the guest leaves the room, since the host's options are copied over it.
class GuestSetupGuardClass
{
	public:
		GuestSetupGuardClass(void) :
			Options(Session.Options),
			Computers(Session.ComputerSeats),
			Level(BuildLevel),
			Length(Session.ScenarioFileLength),
			Official(Session.ScenarioIsOfficial)
		{
			std::memcpy(File, Session.ScenarioFileName, sizeof(File));
			std::memcpy(Digest, Session.ScenarioDigest, sizeof(Digest));
		}

		~GuestSetupGuardClass(void)
		{
			Session.Options = Options;
			Session.ComputerSeats = Computers;
			BuildLevel = Level;
			Session.ScenarioFileLength = Length;
			Session.ScenarioIsOfficial = Official;
			std::memcpy(Session.ScenarioFileName, File, sizeof(File));
			std::memcpy(Session.ScenarioDigest, Digest, sizeof(Digest));
		}

		GuestSetupGuardClass(GuestSetupGuardClass const &) = delete;
		GuestSetupGuardClass & operator=(GuestSetupGuardClass const &) = delete;

	private:
		GameOptionsType Options;
		ComputerSeatListType Computers;
		int Level;
		char File[sizeof(Session.ScenarioFileName)];
		char Digest[sizeof(Session.ScenarioDigest)];
		unsigned int Length;
		bool Official;
};


// Runs one game room for the setup screen. The host keeps the options in
// Session.Options and publishes them; a guest copies what the host sends into
// Session.Options so the screen and the map preview show it.
class CnCNetRoomServiceClass : public UINetLobbyServiceClass
{
	public:
		CnCNetRoomServiceClass(CnCNetSessionClass & session, CnCNetRoomClass room, UICnCNetRoomSetupType const & setup);

		bool Service(void);
		std::string const & Closed_Reason(void) const { return(ClosedReason); }
		CnCNetRoomClass const & Room(void) const { return(TheRoom); }
		void Close(std::string const & reason);
		bool Begin_Match(std::string & error, std::vector<std::string> const & named);
		std::string Play_Match(void);
		void Return_To_Room(std::string const & outcome);
		std::string Relay_Refusal(std::string const & host, uint16_t port, bool own);
		void Note(std::string const & text) { Network.Note(TheRoom.Channel(), text); }

		virtual void Read(UINetLobbyState & state) override;
		virtual void Set_Handle(char const *) override {}
		virtual void Select_Game(int) override {}
		virtual void Say(char const * text) override;
		virtual void Set_Side(int index) override;
		virtual int Resolve_Side(UINetLobbyState & state, int row) override { return(UI_Net_Resolve_Side(state, row)); }
		virtual void Set_Color(int index, unsigned int) override;
		virtual void Set_Team(int index) override;
		virtual void Set_Start(int index) override;
		virtual void Set_Options(UIRoomOptions const & options) override;
		virtual void Set_Computers(std::vector<RoomComputerType> const & computers) override;
		virtual void Add_Computer(void) override;
		virtual void Remove_Computer(int seat) override;
		virtual void Set_Lobby_Mode(int index) override;
		virtual void Set_Lobby_Rows(std::vector<UISettingRow> const & rows) override;
		virtual void Kick(std::vector<std::string> const & names) override;
		virtual void Ban(std::vector<std::string> const & names) override;
		virtual void Set_Locked(bool locked) override;
		virtual void Set_Auto_Start(bool on) override;
		virtual void Set_Ignored(std::string const & name, bool ignored) override;
		virtual void Accept(void) override;
		virtual void Pick_Map(void) override;
		virtual void Join(void) override {}
		virtual void Host(void) override {}
		virtual bool Can_Start(void) override;

	private:
		void Take_Options(std::map<std::string, std::string> const & options);
		bool Host_Command(char const * text);
		void Publish(void);
		void Broadcast(bool closed);
		void Flush(void);
		void Fill_Sides(UINetLobbyState & state, CnCNetRoomPlayerType const * self);
		void Fill_Colors_Teams_Starts(UINetLobbyState & state, CnCNetRoomPlayerType const * self);
		void Fill_Players(UINetLobbyState & state, CnCNetRoomPlayerType const * self);
		void Fill_Chat(UINetLobbyState & state);
		bool Fill_Map_Status(UINetLobbyState & state);
		void Fill_Lobby(UINetLobbyState & state);
		SeatCounts Seats(void) const;
		// The seats the mode and the map fix, as this machine declares them; not Coop when they fix none.
		LobbyLayoutType Room_Layout(void) const { return(Match_Lobby(true).Layout(Lobby_Mode_Of(Lobby_Choice()), Session.ScenarioFileName)); }
		ComputerSeatLimitsType Seat_Limits(void) const;
		void Change_Setup(std::function<void(void)> const & change);
		void Restore_Own_Computers(void);
		LobbyChoiceType const & Lobby_Choice(void) const { return(TheRoom.Is_Host() ? HostLobbyChoice : GuestLobby); }
		void Own_Setup(int side, int color, int start, int team);
		int Playing_Count(void) const;
		int Match_Size(void) const { return(Playing_Count() + Session.Options.AIPlayers); }
		std::string Start_Note(CnCNetRoomPlayerType const * self, bool map_ready) const;
		std::string Force_Block(void) const;
		std::string Map_Block(void) const;
		bool Seats_Fit(void) const;
		void Serve_Watchers(std::string const & relay_address, CnCNetMatchType const & match);
		bool Take_Watch_Request(IRCEventType const & event, uint64_t now);
		CnCNetWatchVerdict Judge_Watch_Request(std::string const & nick);
		bool Spectators_Open(void) const { return(Spectators_Allowed(DeploymentConfig.LobbySpectators, SpectatorsHost)); }
#if defined(_WIN32)
		std::string Run_Child(CnCNetTunnelBridgeClass & bridge, CnCNetMatchType const & match);
#endif

		CnCNetSessionClass & Network;
		CnCNetRoomClass TheRoom;
		UICnCNetRoomSetupType Setup;

		// The match that late spectators may ask to watch, while it runs here: its tunnel as they are told it and our number there.
		struct ServedMatchType
		{
			CnCNetWatchAnswerType Place;
			std::vector<std::string> Players;
		};
		std::optional<ServedMatchType> ServedMatch;
		WatchRelayHostClass WatchRelay;
		uint16_t WatchPort = 0;
		uint64_t NextWatchAnswer = 0;
		uint64_t NextWatchRefusal = 0;
		CnCNetLobbyClass Lobby;
		uint64_t LobbyRevision = 0;
		uint64_t OptionsRevision = 0;
		uint64_t NextBroadcast = 0;
		bool AskedSetup = false;
		bool MapMissing = false;
		// The host's choice of whether people may watch; a mod's [Lobby] Spectators key overrides it.
		bool SpectatorsHost = true;
		// The host's own computer players, given back after a map that seats its own.
		int OwnAIPlayers;
		DiffType OwnAIDifficulty;
		ComputerAIChoiceType OwnComputerAI;
		ComputerSeatListType OwnComputerSeats;
		// The map, mode and fixed seats the room's limits were last made from.
		std::string SeatLayout;
		std::string ClosedReason;
		CnCNetRelayCheckClass RelayCheck;
		std::string PreviewMap;
		int StartLimit = -1;
		int PlayerLimit = -1;
		// A guest's copy of the host's choice in the declared lobby, and why this machine cannot play it; empty when it can.
		LobbyChoiceType GuestLobby;
		std::string LobbyProblem;
		// The host's choices for the match's send period, look-ahead and protocol. The host sets them with chat
		// commands; a guest copies what the host sent.
		NetTiming::HostNetworkOptions NetworkOptions;
		UIMapPreviewImage Preview;
};


CnCNetRoomServiceClass::CnCNetRoomServiceClass(CnCNetSessionClass & session, CnCNetRoomClass room, UICnCNetRoomSetupType const & setup) :
	Network(session),
	TheRoom(std::move(room)),
	Setup(setup),
	OwnAIPlayers(Session.Options.AIPlayers),
	OwnAIDifficulty(Session.Options.AIDifficulty),
	OwnComputerAI(Session.Options.ComputerAI),
	OwnComputerSeats(Session.ComputerSeats)
{
	NextBroadcast = CnCNet_Clock() + CNCNET_GAME_BROADCAST_FIRST * 1000ull;
	// What is left from before this room, such as an earlier lost connection, is not about it.
	Network.Take_Room_Messages();
	Network.Join(TheRoom.Channel(), TheRoom.Key());
}


/// <summary>
/// Moves room messages in and our sends out. Returns false once the room has closed.
/// </summary>
bool CnCNetRoomServiceClass::Service(void)
{
	uint64_t const now = CnCNet_Clock();
	for (IRCEventType const & event : Network.Take_Room_Messages()) {
		if (!Take_Watch_Request(event, now)) {
			TheRoom.Apply(event, now);
		}
	}
	TheRoom.Tick(now);

	// A message the room could not send whole is shown to the host in the room's chat.
	std::string const problem = TheRoom.Take_Problem();
	if (!problem.empty()) {
		Note(problem);
	}

	if (!TheRoom.Is_Host() && TheRoom.Revision() != OptionsRevision) {
		OptionsRevision = TheRoom.Revision();
		Take_Options(TheRoom.Options());
		// The request keeps the color the host seated us with, so it waits for the player list that holds our row.
		CnCNetRoomPlayerType const * self = TheRoom.Find_Player(Setup.Nick);
		if (TheRoom.Status() == CnCNetRoomStatus::IN_ROOM && !AskedSetup && self != nullptr) {
			AskedSetup = true;
			TheRoom.Request_Setup(Session.House, self->Color, -1, -1);
		}
	}

	// A room that opens on a map with fixed seats sets them before anybody joins.
	if (TheRoom.Is_Host() && TheRoom.Status() == CnCNetRoomStatus::IN_ROOM && SeatLayout.empty() && Room_Layout().Coop) {
		Publish();
	}

	// Somebody who joins or changes their row can take the color or the start of a computer player.
	if (TheRoom.Is_Host() && TheRoom.Status() == CnCNetRoomStatus::IN_ROOM && Room_Computers_Settle(Seat_Limits(), Room_Layout())) {
		Publish();
	}

	// A match that late spectators may watch stays in the list, as a locked game.
	if (TheRoom.Is_Host() && (TheRoom.Status() == CnCNetRoomStatus::IN_ROOM || ServedMatch.has_value()) && now >= NextBroadcast) {
		NextBroadcast = now + CNCNET_GAME_BROADCAST_INTERVAL * 1000ull;
		Broadcast(false);
	}

	Flush();
	LobbyRevision = Network.Read(Lobby, LobbyRevision);

	if (TheRoom.Status() == CnCNetRoomStatus::CLOSED && ClosedReason.empty()) {
		ClosedReason = TheRoom.Status_Text();
	}
	return(TheRoom.Status() != CnCNetRoomStatus::CLOSED);
}


void CnCNetRoomServiceClass::Close(std::string const & reason)
{
	if (TheRoom.Is_Host()) {
		Broadcast(true);
		if (Room_Layout().Coop) {
			Restore_Own_Computers();
		}
	}
	TheRoom.Leave();
	Flush();
	if (ClosedReason.empty()) {
		ClosedReason = reason;
	}
}


void CnCNetRoomServiceClass::Flush(void)
{
	for (CnCNetRoomSendType const & send : TheRoom.Take_Outgoing()) {
		switch (send.Kind) {
			case CnCNetRoomSendKind::CTCP:
				Network.Send_CTCP(send.Target, send.Command, send.Text, 60, send.QueueKey);
				break;

			case CnCNetRoomSendKind::MODE:
				Network.Set_Mode(send.Target, send.Modes);
				break;

			case CnCNetRoomSendKind::KICK:
				Network.Kick(send.Target, send.Command, send.Text);
				break;

			case CnCNetRoomSendKind::PART:
				Network.Part(send.Target);
				break;

			case CnCNetRoomSendKind::SAY:
				Network.Say(send.Target, send.Text);
				break;
		}
	}
}


/// <summary>
/// Announces the room in the broadcast channel the way the CnCNet client does,
/// so stock clients list it as a private game.
/// </summary>
void CnCNetRoomServiceClass::Broadcast(bool closed)
{
	CnCNetGameListingType listing;
	listing.GameVersion = Setup.GameVersion;
	// The seats a map gives its own computer players are not there to join.
	listing.MaxPlayers = Map_Player_Limit() - static_cast<int>(Room_Layout().Computers().size());
	listing.RoomChannel = TheRoom.Channel();
	listing.RoomName = Setup.RoomName;
	listing.CustomPassword = true;
	listing.Locked = TheRoom.Locked() || TheRoom.Status() == CnCNetRoomStatus::STARTING;
	listing.Closed = closed;
	for (CnCNetRoomPlayerType const & player : TheRoom.Players()) {
		listing.Players.push_back(player.Name);
	}
	listing.MapName = Session.Options.ScenarioDescription;
	LobbyDeclarationsClass const & lobby = Match_Lobby(true);
	int const stock_mode = Stock_Lobby_Mode(HostLobbyChoice.Mode);
	listing.GameMode = "Standard";
	if (TheRoom.Is_Host() && !HostLobbyChoice.Mode.empty() && !lobby.Is_Empty() && (!lobby.Stock || stock_mode >= 0)) {
		// A client lists the game's own modes by the names players see.
		listing.GameMode = lobby.Stock ? lobby.Modes[stock_mode].UIName : HostLobbyChoice.Mode;
	}
	listing.DynamicTunnel = true;
	listing.MapSHA1 = Map_SHA1(Session.ScenarioFileName);
	// A listing line the chat server would cut loses names from the end, down to the eight a room always listed.
	while (listing.Players.size() > MAX_CNCNET_PLAYERS
			&& CnCNet_Room_Line_Length(Setup.BroadcastChannel, "GAME", CnCNet_Format_Game_Listing(listing)) > CNCNET_ROOM_LINE_LIMIT) {
		listing.Players.pop_back();
	}
	Network.Send_CTCP(Setup.BroadcastChannel, "GAME", CnCNet_Format_Game_Listing(listing), 40, "game:" + TheRoom.Channel());
}


std::map<std::string, std::string> Session_Options(void)
{
	GameOptionsType const & options = Session.Options;
	std::map<std::string, std::string> values{
		{CNCNET_OPTION_MAP, Session.ScenarioFileName},
		{CNCNET_OPTION_MAP_NAME, options.ScenarioDescription},
		{CNCNET_OPTION_MAP_SHA1, Map_SHA1(Session.ScenarioFileName)},
		{CNCNET_OPTION_BASES, std::to_string(options.Bases)},
		{CNCNET_OPTION_CRATES, std::to_string(options.Goodies)},
		{CNCNET_OPTION_SHORT_GAME, std::to_string(options.ShortGame)},
		{CNCNET_OPTION_ALLIES, std::to_string(options.AlliesAllowed)},
		{CNCNET_OPTION_HARV_TRUCE, std::to_string(options.HarvTruce)},
		{CNCNET_OPTION_FOG_OF_WAR, std::to_string(options.FogOfWar)},
		{CNCNET_OPTION_BRIDGES, std::to_string(options.BridgeDestruction)},
		{CNCNET_OPTION_MULTI_ENGINEER, std::to_string(options.CrapEngineers)},
		{CNCNET_OPTION_MCV_REDEPLOY, std::to_string(options.MCVRedeploy)},
		{CNCNET_OPTION_SUPERWEAPONS, std::to_string(options.SWAllowed)},
		{CNCNET_OPTION_BUILD_OFF_ALLY, std::to_string(options.BuildOffAlly)},
		{CNCNET_OPTION_GAME_SPEED, std::to_string(options.GameSpeed)},
		{CNCNET_OPTION_AI_PLAYERS, std::to_string(options.AIPlayers)},
		{CNCNET_OPTION_AI_DIFFICULTY, std::to_string(options.AIDifficulty)},
		{CNCNET_OPTION_UNIT_COUNT, std::to_string(options.UnitCount)},
		{CNCNET_OPTION_TECH_LEVEL, std::to_string(BuildLevel)},
		{CNCNET_OPTION_CREDITS, std::to_string(options.Credits)},
	};
	if (!options.ComputerAI.Is_Classic()) {
		values[CNCNET_OPTION_COMPUTER_AI] = options.ComputerAI.To_Text();
	}
	std::string const seats = Computer_Seats_Text(Session.ComputerSeats);
	if (!seats.empty()) {
		values[CNCNET_OPTION_COMPUTER_SEATS] = seats;
	}
	if (Session.ExtraSeats > 0) {
		values[CNCNET_OPTION_EXTRA_SEATS] = std::to_string(Session.ExtraSeats);
	}
	Add_Lobby_Options(values);
	return(values);
}


void CnCNetRoomServiceClass::Take_Options(std::map<std::string, std::string> const & values)
{
	GameOptionsType & options = Session.Options;
	auto const map = values.find(CNCNET_OPTION_MAP);
	if (map != values.end()) {
		int const index = Find_Scenario(map->second);
		if (index < 0) {
			if (!MapMissing || Session.ScenarioFileName[0] != '\0') {
				Select_Scenario_Session(-1);
			}
			MapMissing = true;
		} else {
			MapMissing = false;
			if (!CnCNet_Equals_No_Case(Session.Scenarios[index]->Get_Filename(), Session.ScenarioFileName)) {
				Session.Options.ScenarioIndex = index;
				Select_Scenario_Session(index);
			}
		}
	}
	auto const name = values.find(CNCNET_OPTION_MAP_NAME);
	if (name != values.end()) {
		std::snprintf(options.ScenarioDescription, sizeof(options.ScenarioDescription), "%s", name->second.c_str());
	}
	options.Bases = Option_Bool(values, CNCNET_OPTION_BASES, options.Bases);
	options.Goodies = Option_Bool(values, CNCNET_OPTION_CRATES, options.Goodies);
	options.ShortGame = Option_Bool(values, CNCNET_OPTION_SHORT_GAME, options.ShortGame);
	options.AlliesAllowed = Option_Bool(values, CNCNET_OPTION_ALLIES, options.AlliesAllowed);
	options.HarvTruce = Option_Bool(values, CNCNET_OPTION_HARV_TRUCE, options.HarvTruce);
	options.FogOfWar = Option_Bool(values, CNCNET_OPTION_FOG_OF_WAR, options.FogOfWar);
	options.BridgeDestruction = Option_Bool(values, CNCNET_OPTION_BRIDGES, options.BridgeDestruction);
	options.CrapEngineers = Option_Bool(values, CNCNET_OPTION_MULTI_ENGINEER, options.CrapEngineers);
	options.MCVRedeploy = Option_Bool(values, CNCNET_OPTION_MCV_REDEPLOY, options.MCVRedeploy);
	options.SWAllowed = Option_Bool(values, CNCNET_OPTION_SUPERWEAPONS, options.SWAllowed);
	options.BuildOffAlly = Option_Bool(values, CNCNET_OPTION_BUILD_OFF_ALLY, options.BuildOffAlly);
	options.GameSpeed = CnCNet_Option_Number(values, CNCNET_OPTION_GAME_SPEED, options.GameSpeed, 0, CNCNET_MAX_GAME_SPEED);
	Session.ExtraSeats = CnCNet_Option_Number(values, CNCNET_OPTION_EXTRA_SEATS, 0, 0, MAX_MATCH_HOUSES);
	options.AIPlayers = CnCNet_Option_Number(values, CNCNET_OPTION_AI_PLAYERS, options.AIPlayers, 0, CNCNET_MAX_AI_PLAYERS);
	options.AIDifficulty = static_cast<DiffType>(CnCNet_Option_Number(values, CNCNET_OPTION_AI_DIFFICULTY, options.AIDifficulty, 0, CNCNET_MAX_AI_DIFFICULTY));
	options.ComputerAI = CnCNet_Computer_AI(values);
	Session.ComputerSeats = CnCNet_Computer_Seats(values);
	options.UnitCount = CnCNet_Option_Number(values, CNCNET_OPTION_UNIT_COUNT, options.UnitCount, CNCNET_MIN_UNIT_COUNT, CNCNET_MAX_UNIT_COUNT);
	BuildLevel = CnCNet_Option_Number(values, CNCNET_OPTION_TECH_LEVEL, BuildLevel, CNCNET_MIN_TECH_LEVEL, MPLAYER_BUILD_LEVEL_MAX);
	options.Credits = CnCNet_Option_Number(values, CNCNET_OPTION_CREDITS, options.Credits, CNCNET_MIN_CREDITS, std::max(CNCNET_MIN_CREDITS, Lobby_Rules().MPMaxMoney));

	std::string const before = GuestLobby.To_Text();
	GuestLobby = LobbyChoiceType();
	LobbyProblem = Lobby_Problem(values);
	if (values.find(CNCNET_OPTION_LOBBY_MODE) != values.end() && LobbyProblem.empty()) {
		Read_Lobby_Choice(values, Match_Lobby(true), GuestLobby);
	} else if (LobbyProblem.empty() && Match_Lobby(true).Stock) {
		GuestLobby.Mode = Match_Lobby(true).Modes.front().Name;
	}
	if (GuestLobby.To_Text() != before || !LobbyProblem.empty()) {
		DebugString("[CnCNet] The host's game mode is \"%s\", choice %s%s%s\n", GuestLobby.Mode.c_str(), GuestLobby.To_Text().c_str(),
			LobbyProblem.empty() ? "" : "; problem: ", LobbyProblem.c_str());
	}

	NetGlobal::LateSpectators late;
	auto const watch = values.find(CNCNET_OPTION_LATE_SPECTATORS);
	if (watch == values.end() || NetGlobal::Read_Late_Spectator_Text(watch->second.c_str(), late)) {
		Watch_Live_Hear(late);
	}

	NetTiming::HostNetworkOptions const network = CnCNet_Network_Options(values);
	if (!(network == NetworkOptions)) {
		NetworkOptions = network;
		Note("The host set the network options: " + NetTiming::Describe_Host_Options(NetworkOptions) + ".");
	}
}


/// <summary>
/// Runs a chat line that starts with a slash. Returns true when it was one of the network commands, whether
/// or not it changed anything. A guest is told that only the host can use them.
/// </summary>
bool CnCNetRoomServiceClass::Host_Command(char const * text)
{
	SpectatorCommandType const watch = Spectator_Command(text, SpectatorsHost);
	if (watch.Recognised) {
		if (!TheRoom.Is_Host()) {
			Note("Only the host can allow or refuse spectators. Now: " + std::string(TheRoom.Spectators_On() ? "on." : "off."));
			SpectatorsHost = TheRoom.Spectators_On();
		} else if (DeploymentConfig.LobbySpectators.has_value()) {
			Note("This mod sets spectators " + std::string(*DeploymentConfig.LobbySpectators ? "on." : "off."));
		} else {
			Note(watch.Message);
			Publish();
		}
		return(true);
	}
	NetTiming::HostNetworkOptions trial = NetworkOptions;
	NetTiming::HostCommandResult const result = NetTiming::Apply_Host_Command(text, trial);
	if (!result.Recognised) {
		return(false);
	}
	if (!TheRoom.Is_Host()) {
		Note("Only the host can set the network options. Now: " + NetTiming::Describe_Host_Options(NetworkOptions) + ".");
		return(true);
	}
	Note(result.Message);
	if (result.Changed) {
		NetworkOptions = trial;
		if (!trial.Is_Default()) {
			Note(CnCNet_Measured_Max_Ahead(trial)
				? "A chosen send period plays gamemd's timing, with the look-ahead set from the measured round trip."
				: "A chosen option plays gamemd's timing for the whole match, with no adaptive changes.");
		}
		Publish();
	}
	return(true);
}


// What the room leaves its computer players.
ComputerSeatLimitsType CnCNetRoomServiceClass::Seat_Limits(void) const
{
	ComputerSeatLimitsType limits;
	limits.Colors = Room_Color_Count();
	limits.Starts = Map_Starts(Session.ScenarioFileName);
	for (CnCNetRoomPlayerType const & player : TheRoom.Players()) {
		limits.HeldColors.push_back(player.Color);
		limits.HeldStarts.push_back(player.Start);
	}
	return(limits);
}


void CnCNetRoomServiceClass::Publish(void)
{
	if (TheRoom.Is_Host()) {
		LobbyLayoutType const layout = Room_Layout();
		if (layout.Coop) {
			Mod_Lobby_Settle_Computers(layout);
		}
		std::vector<int> const & starts = Map_Starts(Session.ScenarioFileName);
		Session.ExtraSeats = Room_Seat_Counts(Playing_Count(), false).Extra;
		int const limit = starts.empty() ? MAX_CNCNET_PLAYERS : starts.back() + 1;
		Lobby_Colors_Widen(Map_Player_Limit() > MAX_CNCNET_PLAYERS);
		std::string const seats = std::string(Session.ScenarioFileName) + " " + HostLobbyChoice.Mode + " " + layout.Describe();
		if (limit != StartLimit || Map_Player_Limit() != PlayerLimit || seats != SeatLayout) {
			SeatLayout = seats;
			StartLimit = limit;
			PlayerLimit = Map_Player_Limit();
			CnCNetRoomLimitsType limits;
			limits.Starts = limit;
			limits.MaxPlayers = std::max(1, PlayerLimit - static_cast<int>(layout.Computers().size()));
			limits.Colors = Room_Color_Count();
			limits.Layout = layout;
			limits.Countries = HouseTypeClass::Lobby_Countries();
			TheRoom.Set_Limits(limits);
		}
		Room_Computers_Settle(Seat_Limits(), layout);
		std::map<std::string, std::string> options = Session_Options();
		if (!Spectators_Open()) {
			options[CNCNET_OPTION_SPECTATORS] = "0";
		}
		for (auto const & entry : CnCNet_Network_Option_Values(NetworkOptions)) {
			options[entry.first] = entry.second;
		}
		if (Watch_Live_Choice().Allowed) {
			options[CNCNET_OPTION_LATE_SPECTATORS] = NetGlobal::Late_Spectator_Text(Watch_Live_Choice());
		}
		int const autosave = AutosaveClass::Match_Interval(Options.AutoSaveMinutes, NetTiming::Game_Speed_Frame_Rate(Session.Options.GameSpeed));
		if (autosave != 0) {
			options[CNCNET_OPTION_AUTOSAVE] = std::to_string(autosave);
		}
		TheRoom.Set_Options(options);
		Flush();
	}
}


// Adds a line in the plain colour, for notices the room writes itself.
static void Add_Notice(UINetLobbyState & state, std::string const & text)
{
	UINetChatLine line;
	line.Text = text;
	line.Color = PLAIN;
	state.Chat.push_back(line);
}


void CnCNetRoomServiceClass::Read(UINetLobbyState & state)
{
	bool const open = TheRoom.Status() != CnCNetRoomStatus::CLOSED && TheRoom.Status() != CnCNetRoomStatus::STARTING;
	state.Kind = !open ? UI_NET_LOBBY_NONE : TheRoom.Is_Host() ? UI_NET_LOBBY_HOST : UI_NET_LOBBY_GUEST;
	state.Host = TheRoom.Is_Host();
	state.Answered = false;
	state.Handle = Setup.Nick;
	state.Games.clear();
	state.Game = 0;

	CnCNetRoomPlayerType const * self = TheRoom.Find_Player(Setup.Nick);
	Lobby_Colors_Widen(Map_Player_Limit() > MAX_CNCNET_PLAYERS);
	Fill_Sides(state, self);
	Fill_Colors_Teams_Starts(state, self);
	Fill_Players(state, self);
	Fill_Chat(state);
	bool const map_ready = Fill_Map_Status(state);
	Fill_Lobby(state);
	UI_Net_Fill_Options(state, CNCNET_MIN_CREDITS);
	UI_Net_Fill_Late_Spectators(state, "People who know the password", false);
	std::vector<int> const & starts = Map_Starts(Session.ScenarioFileName);
	UI_Net_Fill_Seats(state, Seats(), starts.empty() ? -1 : static_cast<int>(starts.size()), Playing_Count());
	state.SeatFree = state.SeatFree && !TheRoom.Locked();
	UI_Net_Show_Layout(state, Room_Layout(), "room");

	state.CanAccept = !TheRoom.Is_Host() && TheRoom.Status() == CnCNetRoomStatus::IN_ROOM && self != nullptr && !self->Ready && !TheRoom.Ready_Asked() && map_ready
		&& LobbyProblem.empty() && !TheRoom.Build_Differs_From_Host();
	state.NotReady = TheRoom.Not_Ready();
	state.GoForces = TheRoom.Is_Host() && !state.NotReady.empty() && Force_Block().empty();
	state.CanGo = Can_Start();
	state.RoomTools = true;
	state.HostTools = TheRoom.Is_Host();
	state.Locked = TheRoom.Locked();
	state.AutoStart = TheRoom.Auto_Start();
	state.AutoStartDue = state.CanGo && TheRoom.Auto_Start_Due();

	state.RoomTitle = Setup.RoomName.empty() ? (TheRoom.Is_Host() ? Setup.Nick : Setup.HostNick) + "'s game" : Setup.RoomName;
	state.RoomTip = "Room channel " + TheRoom.Channel();
	state.StartNote = Start_Note(self, map_ready);
	state.LeaveLabel = TheRoom.Is_Host() ? "Close Room" : "Leave Room";
	state.LeaveTip = TheRoom.Is_Host() ? "Close this room and go back to the CnCNet lobby. Everyone in it is sent back too."
		: "Leave this room and go back to the CnCNet lobby.";
}


void CnCNetRoomServiceClass::Fill_Sides(UINetLobbyState & state, CnCNetRoomPlayerType const * self)
{
	state.Sides.clear();
	state.Side = 0;
	UINetOption random;
	random.Label = "Random";
	random.Value = -1;
	state.Sides.push_back(random);
	UI_Fill_Multiplay_Sides(state.Sides, self != nullptr ? self->Side : -1, &state.Side);
	UI_Net_Bar_Sides(state, Room_Layout());
	UINetOption watch;
	watch.Label = Spectator_Word();
	watch.Value = CNCNET_SPECTATOR_SIDE;
	watch.Watch = true;
	state.Watching = self != nullptr && self->Side == CNCNET_SPECTATOR_SIDE;
	if (state.Watching) {
		state.Side = static_cast<int>(state.Sides.size());
	}
	// The row stays listed with the choice off, greyed, so the box keeps its places.
	watch.Disabled = !TheRoom.Spectators_On();
	state.Sides.push_back(watch);
	UI_Net_Add_Selectors(state);
}


void CnCNetRoomServiceClass::Fill_Colors_Teams_Starts(UINetLobbyState & state, CnCNetRoomPlayerType const * self)
{
	UI_Fill_Stock_Colors(state.Colors, Room_Color_Count());
	state.Color = (self != nullptr && self->Color >= 0 && self->Color < static_cast<int>(state.Colors.size())) ? self->Color : -1;
	state.CustomColor = 0;
	state.ListedColorsOnly = true;
	state.Rivals.clear();

	UI_Net_Fill_Teams_Starts(state, self != nullptr ? self->Team : -1, self != nullptr ? self->Start : -1);
}


void CnCNetRoomServiceClass::Fill_Players(UINetLobbyState & state, CnCNetRoomPlayerType const * self)
{
	state.Players.clear();
	for (CnCNetRoomPlayerType const & player : TheRoom.Players()) {
		UINetPlayerRow row;
		row.Name = player.Name;
		row.Note = TheRoom.Build_Problem(player);
		row.Kickable = !player.Host;
		row.Own = CnCNetLobbyClass::Same_Nick(player.Name, Setup.Nick);
		row.Ignored = !row.Own && UI_CnCNet_Ignored().Contains(player.Name);
		if (row.Ignored) {
			row.Note += (row.Note.empty() ? "Ignored: their chat is hidden" : "; ignored");
		}
		row.RandomColor = player.Side != CNCNET_SPECTATOR_SIDE && !Index_In_Range(player.Color, state.Colors.size());
		row.ColorName = row.RandomColor ? std::string("Random") : player.Side != CNCNET_SPECTATOR_SIDE ? state.Colors[player.Color].Label : std::string();
		row.Set_Standing(player.Host, player.Ready || (row.Own && TheRoom.Ready_Asked()));
		row.Color = (player.Color >= 0 && player.Color < Room_Color_Count()) ? Room_Color_Text(player.Color) : std::string(PLAIN);
		if (player.Side == CNCNET_SPECTATOR_SIDE) {
			row.Hint = Spectator_Word();
		} else if (player.Side >= 0 && player.Side < HouseTypes.Count()) {
			row.Hint = HouseTypes[player.Side]->Full_Name();
		} else {
			row.Hint = "Random";
		}
		row.Team = player.Side == CNCNET_SPECTATOR_SIDE ? -1 : player.Team;
		row.Start = player.Start + 1;
		state.Players.push_back(row);

		if (&player != self && player.Color >= 0) {
			UIColorPickRival rival;
			rival.Color = UI_Stock_Color_RGB(player.Color);
			state.Rivals.push_back(rival);
		}
	}
}


void CnCNetRoomServiceClass::Fill_Chat(UINetLobbyState & state)
{
	state.Chat.clear();
	state.LastSaid.clear();
	if (TheRoom.Status() == CnCNetRoomStatus::WAITING_HOST || TheRoom.Status() == CnCNetRoomStatus::JOINING) {
		Add_Notice(state, "Waiting for the host to answer...");
	}
	if (TheRoom.Is_Host() && TheRoom.Status() == CnCNetRoomStatus::IN_ROOM) {
		// The CnCNet admins' terms: the host tells players who join that this is an OpenYR game.
		Add_Notice(state, "Reminder: this is an OpenYR game. Tell anyone who joins; a stock Yuri's Revenge client cannot play in it.");
		if (Map_Player_Limit() > MAX_CNCNET_PLAYERS) {
			Add_Notice(state, "This room seats " + std::to_string(Map_Player_Limit()) + " players. More than " + std::to_string(MAX_CNCNET_PLAYERS)
				+ " people can join only while everyone in the room is on your OpenYR build.");
		}
		if (std::any_of(TheRoom.Players().begin(), TheRoom.Players().end(),
				[&](CnCNetRoomPlayerType const & player) { return(!TheRoom.Build_Problem(player).empty()); })) {
			Add_Notice(state, "The game cannot start until every player is on your OpenYR build. Remove the players with a note under their name.");
			for (CnCNetRoomPlayerType const & player : TheRoom.Players()) {
				if (player.OpenYR && !TheRoom.Build_Problem(player).empty()) {
					Add_Notice(state, TheRoom.Build_Difference(player));
				}
			}
		}
	}
	// The match's network options are one line above the chat, not a chat line, so they stay in view and in one row. It and
	// the commands that change them are for developers and show in debug mode only.
	state.NetworkLine.clear();
	state.NetworkTip.clear();
	if (Options.DebugMode && TheRoom.Status() == CnCNetRoomStatus::IN_ROOM) {
		std::string const described = NetTiming::Describe_Host_Options(NetworkOptions);
		state.NetworkLine = "Network: " + described;
		state.NetworkTip = "Network options for this match: " + described + "."
			+ (TheRoom.Is_Host() ? " Change them with the chat commands /FrameSendRate, /MaxAhead and /ProtocolVersion." : " The host sets them.");
		if (TheRoom.Is_Host()) {
			Add_Notice(state, "Host commands: /FrameSendRate, /MaxAhead, /ProtocolVersion.");
		}
	}
	if (TheRoom.Is_Host() && TheRoom.Status() == CnCNetRoomStatus::IN_ROOM && Session.ScenarioFileName[0] != '\0' && !Is_Shipped(Session.ScenarioFileName)) {
		Add_Notice(state, "This map is one of your own. The room cannot send it, so only players who have the same file can get ready.");
	}
	if (!TheRoom.Is_Host() && TheRoom.Build_Differs_From_Host()) {
		Add_Notice(state, TheRoom.Host_Build_Difference());
	}
	if (CnCNetChannelType const * channel = Lobby.Find_Channel(TheRoom.Channel())) {
		for (CnCNetChatLineType const & entry : channel->Lines) {
			UINetChatLine line;
			if (entry.Kind == CnCNetLineKind::SYSTEM || entry.Nick.empty()) {
				line.Text = entry.Text;
			} else if (entry.Kind == CnCNetLineKind::ACTION) {
				line.Text = "* " + entry.Nick + " " + entry.Text;
			} else {
				line.Text = entry.Nick + ": " + entry.Text;
			}
			CnCNetRoomPlayerType const * speaker = entry.Nick.empty() ? nullptr : TheRoom.Find_Player(entry.Nick);
			line.Color = (speaker != nullptr && speaker->Color >= 0 && speaker->Color < Room_Color_Count())
				? Room_Color_Text(speaker->Color) : std::string(PLAIN);
			state.Chat.push_back(line);
			if (entry.Kind != CnCNetLineKind::SYSTEM && !entry.Nick.empty() && !CnCNetLobbyClass::Same_Nick(entry.Nick, Setup.Nick)) {
				state.LastSaid = line.Text;
			}
		}
	}
	state.Starting = TheRoom.Status() == CnCNetRoomStatus::STARTING;
}


bool CnCNetRoomServiceClass::Fill_Map_Status(UINetLobbyState & state)
{
	// A guest whose map is missing or differs from the host's cannot get ready: the match would not start or would go out of sync.
	state.MapName = Session.Options.ScenarioDescription;
	bool map_ready = true;
	if (MapMissing || (Session.ScenarioFileName[0] != '\0' && !CCFileClass(Session.ScenarioFileName).Is_Available())) {
		state.MapName += " (you do not have this map)";
		map_ready = false;
	} else if (!TheRoom.Is_Host()) {
		auto const hash = TheRoom.Options().find(CNCNET_OPTION_MAP_SHA1);
		if (hash != TheRoom.Options().end() && !hash->second.empty() && hash->second != Map_SHA1(Session.ScenarioFileName)) {
			state.MapName += " (your copy differs from the host's)";
			map_ready = false;
		}
	}
	if (Match_Size() > Map_Player_Limit()) {
		state.MapName += " (holds " + std::to_string(Map_Player_Limit()) + " players)";
	}
	if (PreviewMap != Session.ScenarioFileName) {
		PreviewMap = Session.ScenarioFileName;
		// The view redraws only when the picture's generation changes, so a new map continues the count.
		if (!PreviewMap.empty()) {
			UI_Map_File_Preview_Image(PreviewMap.c_str(), Preview);
		} else {
			int const generation = Preview.Generation + 1;
			Preview = UIMapPreviewImage();
			Preview.Generation = generation;
		}
	}
	state.Preview = Preview;
	state.PinSpots = Scenario_Start_Spots_Named(Session.ScenarioFileName);
	return(map_ready);
}


// The room's seats now, with those the host added past the map's numbered starts.
SeatCounts CnCNetRoomServiceClass::Seats(void) const
{
	int const mode = Lobby_Offered() ? Lobby_Mode_Of(Lobby_Choice()) : -1;
	return(Room_Seat_Counts(Playing_Count(), mode >= 0 && Match_Lobby(true).Modes[mode].HumanPlayersOnly));
}


/// <summary>
/// Shows the declared lobby: its modes, the mode the host chose, and the options as rows, which only the host can change.
/// A guest who cannot play the host's choice sees the room as it was and is told why in the start note.
/// </summary>
void CnCNetRoomServiceClass::Fill_Lobby(UINetLobbyState & state)
{
	UI_Net_Fill_Lobby(state, Match_Lobby(true), Lobby_Choice(), !TheRoom.Is_Host());
}


/// <summary>
/// One line that says why Start or Accept is off, or what happens next, so a disabled button is never a mystery.
/// </summary>
std::string CnCNetRoomServiceClass::Start_Note(CnCNetRoomPlayerType const * self, bool map_ready) const
{
	auto const list = [](std::vector<std::string> const & names) {
		std::string text;
		for (std::size_t index = 0; index < names.size(); ++index) {
			text += (index == 0 ? "" : index + 1 == names.size() ? " and " : ", ") + names[index];
		}
		return(text);
	};

	if (!TheRoom.Is_Host()) {
		if (TheRoom.Status() == CnCNetRoomStatus::JOINING || TheRoom.Status() == CnCNetRoomStatus::WAITING_HOST) {
			return("Waiting for the host to let you in...");
		}
		if (TheRoom.Build_Differs_From_Host()) {
			return(TheRoom.Host_Build_Difference());
		}
		if (!LobbyProblem.empty()) {
			return(LobbyProblem);
		}
		if (!Map_Block().empty()) {
			return(Map_Block());
		}
		if (!map_ready) {
			return(MapMissing ? "You do not have this map, and the room cannot send it. Ask the host to pick another map."
				: "Your copy of this map differs from the host's. Ask the host to pick another map.");
		}
		if (self != nullptr && self->Ready) {
			return("You are ready. Waiting for the host to start the game.");
		}
		if (TheRoom.Ready_Asked()) {
			return("You are ready. Telling the host...");
		}
		return("Press Accept when you are ready to play.");
	}

	if (TheRoom.Status() != CnCNetRoomStatus::IN_ROOM) {
		return("Opening the room...");
	}
	if (!Map_Block().empty()) {
		return(Map_Block());
	}
	std::vector<std::string> unready;
	std::vector<std::string> blocked;
	for (CnCNetRoomPlayerType const & player : TheRoom.Players()) {
		if (player.Host) {
			continue;
		}
		if (!TheRoom.Build_Problem(player).empty()) {
			blocked.push_back(player.Name);
		} else if (!player.Ready) {
			unready.push_back(player.Name);
		}
	}
	if (TheRoom.Players().size() < 2) {
		return("Waiting for another player to join this room. Start needs at least two players.");
	}
	if (TheRoom.Pending_Count() > 0) {
		return("Waiting for " + std::to_string(TheRoom.Pending_Count()) + (TheRoom.Pending_Count() == 1 ? " person" : " people")
			+ " who just joined to answer.");
	}
	if (!blocked.empty()) {
		// More names than this fill the lines the other notes need; each player's row says it too.
		std::string const who = blocked.size() > 3 ? std::to_string(blocked.size()) + " players" : list(blocked);
		return("Cannot start: " + who + (blocked.size() == 1 ? " is" : " are") + " not on your OpenYR build. Remove them to go on.");
	}
	if (!unready.empty()) {
		std::string const waiting = unready.size() > 3 ? "Waiting for " + std::to_string(unready.size()) + " players to get ready."
			: "Waiting for " + list(unready) + " to get ready.";
		std::string const why = Force_Block();
		return(waiting + (why.empty() ? " Force Start goes ahead without them." : " Force Start is off: " + why));
	}
	if (!TheRoom.Sides_Note().empty()) {
		return(TheRoom.Sides_Note());
	}
	if (Match_Size() == 0) {
		return("Everyone in the room is a spectator. At least one player has to pick a country, or the host adds a computer player.");
	}
	if (Match_Size() > Map_Player_Limit()) {
		return("This map holds " + std::to_string(Map_Player_Limit()) + " players. Remove players, or start more on open ground with Extra Seats in the game options.");
	}
	return(TheRoom.Auto_Start() ? "Everyone is ready. The game starts now." : "Everyone is ready. Press Start.");
}


void CnCNetRoomServiceClass::Say(char const * text)
{
	if (text != nullptr && text[0] == '/' && Host_Command(text)) {
		return;
	}
	if (text != nullptr && text[0] != '\0') {
		Network.Say(TheRoom.Channel(), text);
	}
}


void CnCNetRoomServiceClass::Own_Setup(int side, int color, int start, int team)
{
	TheRoom.Request_Setup(side, color, start, team);
	Flush();
}


void CnCNetRoomServiceClass::Set_Side(int index)
{
	if (index == 0) {
		if (CnCNetRoomPlayerType const * self = TheRoom.Find_Player(Setup.Nick)) {
			Own_Setup(-1, self->Color, self->Start, self->Team);
		}
		return;
	}
	int const house = UI_Multiplay_House_At(index - 1);
	if (house >= 0) {
		Session.House = house;
		if (CnCNetRoomPlayerType const * self = TheRoom.Find_Player(Setup.Nick)) {
			Own_Setup(house, self->Color, self->Start, self->Team);
		}
		return;
	}
	if (index == UI_Multiplay_House_Count() + 1) {
		if (CnCNetRoomPlayerType const * self = TheRoom.Find_Player(Setup.Nick)) {
			Own_Setup(CNCNET_SPECTATOR_SIDE, self->Color, -1, -1);
		}
	}
}


int CnCNetRoomServiceClass::Playing_Count(void) const
{
	int count = 0;
	for (CnCNetRoomPlayerType const & player : TheRoom.Players()) {
		count += player.Side != CNCNET_SPECTATOR_SIDE;
	}
	return(count);
}


void CnCNetRoomServiceClass::Set_Color(int index, unsigned int)
{
	if (index < 0 || index >= Room_Color_Count()) {
		return;
	}
	if (CnCNetRoomPlayerType const * self = TheRoom.Find_Player(Setup.Nick)) {
		Own_Setup(self->Side, index, self->Start, self->Team);
	}
}


void CnCNetRoomServiceClass::Set_Team(int index)
{
	if (index < 0 || index > UI_NET_TEAMS) {
		return;
	}
	CnCNetRoomPlayerType const * self = TheRoom.Find_Player(Setup.Nick);
	if (self != nullptr && self->Side != CNCNET_SPECTATOR_SIDE) {
		Own_Setup(self->Side, self->Color, self->Start, index - 1);
	}
}


void CnCNetRoomServiceClass::Set_Start(int index)
{
	std::vector<int> const & starts = Map_Starts(Session.ScenarioFileName);
	if (index < 0 || index > static_cast<int>(starts.size())) {
		return;
	}
	CnCNetRoomPlayerType const * self = TheRoom.Find_Player(Setup.Nick);
	if (self != nullptr && self->Side != CNCNET_SPECTATOR_SIDE) {
		Own_Setup(self->Side, self->Color, index == 0 ? -1 : starts[index - 1], self->Team);
	}
}


void CnCNetRoomServiceClass::Set_Options(UIRoomOptions const & options)
{
	if (TheRoom.Is_Host()) {
		UI_Room_Write_Session(options);
		Session.ExtraSeats = options.ExtraSeats;
		if (Watch_Live_Choice().Allowed != options.LateSpectators) {
			Watch_Live_Allow(options.LateSpectators);
		}
		Publish();
	}
}


void CnCNetRoomServiceClass::Set_Computers(std::vector<RoomComputerType> const & computers)
{
	if (TheRoom.Is_Host()) {
		Room_Computers_Take(computers);
		Publish();
	}
}


void CnCNetRoomServiceClass::Add_Computer(void)
{
	if (TheRoom.Is_Host()) {
		Room_Computers_Add(Seats());
		Publish();
	}
}


void CnCNetRoomServiceClass::Remove_Computer(int seat)
{
	if (TheRoom.Is_Host()) {
		Room_Computers_Remove(seat, Seats());
		Publish();
	}
}


void CnCNetRoomServiceClass::Set_Lobby_Mode(int index)
{
	LobbyDeclarationsClass const & lobby = Match_Lobby(true);
	if (!TheRoom.Is_Host() || index < 0 || index >= static_cast<int>(lobby.Modes.size())) {
		return;
	}
	if (!lobby.Mode_Is_Playable(index)) {
		return;
	}
	Change_Setup([&lobby, index](void) {
		HostLobbyChoice.Mode = lobby.Modes[index].Name;
		Settle_Host_Lobby(false);
	});
	DebugString("[CnCNet] Room game mode %s on %s, %d maps offered.\n", HostLobbyChoice.Mode.c_str(), Session.ScenarioFileName,
		AutoTest_Active() ? Mod_Lobby_Maps_Offered(lobby, index) : -1);
}


void CnCNetRoomServiceClass::Set_Lobby_Rows(std::vector<UISettingRow> const & rows)
{
	if (!TheRoom.Is_Host()) {
		return;
	}
	UI_Lobby_Take_Rows(rows, UI_NET_LOBBY_KEY, HostLobbyChoice);
	Publish();
}


void CnCNetRoomServiceClass::Kick(std::vector<std::string> const & names)
{
	for (std::string const & name : names) {
		TheRoom.Remove_Player(name, "The host removed you from the room.");
	}
	Flush();
}


void CnCNetRoomServiceClass::Ban(std::vector<std::string> const & names)
{
	for (std::string const & name : names) {
		TheRoom.Ban_Player(name, "The host banned you from this room.");
		Note(name + " was banned from this room.");
	}
	Flush();
}


void CnCNetRoomServiceClass::Set_Locked(bool locked)
{
	TheRoom.Set_Locked(locked);
	Note(locked ? "The room is locked. Nobody new can join." : "The room is open again.");
	Flush();
	Broadcast(false);
}


void CnCNetRoomServiceClass::Set_Auto_Start(bool on)
{
	TheRoom.Set_Auto_Start(on);
}


void CnCNetRoomServiceClass::Set_Ignored(std::string const & name, bool ignored)
{
	UI_CnCNet_Set_Ignored(Network, name, ignored);
	Note(ignored ? "You ignore " + name + ". Their chat is hidden." : "You no longer ignore " + name + ".");
}


void CnCNetRoomServiceClass::Accept(void)
{
	TheRoom.Set_Ready(true);
	Flush();
}


/// <summary>
/// Changes the host's mode or map and publishes it. A map that seats its own computer players replaces the host's,
/// which come back with the next map that does not.
/// </summary>
void CnCNetRoomServiceClass::Change_Setup(std::function<void(void)> const & change)
{
	bool const was_fixed = Room_Layout().Coop;
	if (!was_fixed) {
		OwnAIPlayers = Session.Options.AIPlayers;
		OwnAIDifficulty = Session.Options.AIDifficulty;
		OwnComputerAI = Session.Options.ComputerAI;
		OwnComputerSeats = Session.ComputerSeats;
	}
	change();
	if (was_fixed && !Room_Layout().Coop) {
		Restore_Own_Computers();
	}
	Publish();
}


void CnCNetRoomServiceClass::Restore_Own_Computers(void)
{
	LobbyDeclarationsClass const & lobby = Match_Lobby(true);
	int const mode = Lobby_Mode_Of(Lobby_Choice());
	Session.Options.AIPlayers = mode >= 0 && lobby.Modes[mode].HumanPlayersOnly ? 0 : OwnAIPlayers;
	Session.Options.AIDifficulty = OwnAIDifficulty;
	Session.Options.ComputerAI = OwnComputerAI;
	Session.ComputerSeats = OwnComputerSeats;
}


void CnCNetRoomServiceClass::Pick_Map(void)
{
	if (!TheRoom.Is_Host()) {
		return;
	}
	Change_Setup([this](void) {
		int const old = Session.Options.ScenarioIndex;
		// The lobby offers only the maps its mode lists. No guest could have the host's random map.
		int const mode = Lobby_Offered() ? Lobby_Mode_Of(HostLobbyChoice) : -1;
		UI_Scenario_Dialog_Mode(true, mode);
		UI_Scenario_Dialog_Random(false);
		// The room goes on answering the people who join it and stays in the game list while the host picks.
		bool const picked = UI_Scenario_Dialog([this](void) { return(!Service()); });
		UI_Scenario_Dialog_Mode(true, -1);
		UI_Scenario_Dialog_Random(true);
		if (!picked || !Set_Scenario_Info_From_Index(Session.Options.ScenarioIndex)) {
			Session.Options.ScenarioIndex = old;
			Set_Scenario_Info_From_Index(old);
		}
	});
}


/// <summary>
/// Why the people in the room cannot play the host's map, in words, or empty when they can: a co-op map's fewest people.
/// </summary>
std::string CnCNetRoomServiceClass::Map_Block(void) const
{
	LobbyLayoutType const layout = Room_Layout();
	return(layout.Coop ? layout.People_Problem(Playing_Count()) : std::string());
}


bool CnCNetRoomServiceClass::Seats_Fit(void) const
{
	return(Map_Block().empty() && Match_Size() > 0 && Match_Size() <= Map_Player_Limit()
		&& TheRoom.Sides_Note().empty());
}


/// <summary>
/// Why the host cannot force a start with the players who are not ready, in words, or empty when it can: the room's
/// reasons (a player joining, another build, missing files, one colour twice) and a map too small for the players.
/// </summary>
std::string CnCNetRoomServiceClass::Force_Block(void) const
{
	std::string const room = TheRoom.Force_Problem();
	if (!room.empty()) {
		return(room);
	}
	if (!Map_Block().empty()) {
		return(Map_Block());
	}
	if (!Seats_Fit()) {
		if (!TheRoom.Sides_Note().empty()) {
			return(TheRoom.Sides_Note());
		}
		return("This map holds " + std::to_string(Map_Player_Limit()) + " players. Remove players, or raise Extra Seats in the game options.");
	}
	return(std::string());
}


bool CnCNetRoomServiceClass::Can_Start(void)
{
	if (!TheRoom.Is_Host()) {
		return(false);
	}
	bool const forced = !TheRoom.Not_Ready().empty() && TheRoom.Force_Problem().empty();
	return((TheRoom.Can_Start() || forced) && Seats_Fit());
}


// Why this machine will not play through the relay host:port, in plain words, or empty when it will.
std::string CnCNetRoomServiceClass::Relay_Refusal(std::string const & host, uint16_t port, bool own)
{
	std::string const problem = RelayCheck.Refusal(Setup, host, port, own ? "Your relay" : "The host's relay");
	return(problem.empty() ? problem : problem + ", so the match did not start.");
}


/// <summary>
/// Settles the host's match and tells the room it has started. False with the
/// reason in error when the tunnel setting cannot be read or the room cannot start.
/// </summary>
bool CnCNetRoomServiceClass::Begin_Match(std::string & error, std::vector<std::string> const & named)
{
	// Tunnel= in the settings wins; otherwise the nearest tunnel from the master list.
	std::string tunnel = Setup.Tunnel;
	int tunnel_ping = 0;
	if (tunnel.empty()) {
		CnCNetTunnelChoiceType const choice = Setup.Choice != nullptr ? Setup.Choice->Poll(static_cast<int>(TheRoom.Players().size())) : CnCNetTunnelChoiceType();
		if (!choice.Found) {
			error = Setup.Choice == nullptr ? std::string("No tunnel is set.") : choice.Text;
			return(false);
		}
		tunnel = choice.Host + ":" + std::to_string(choice.Port);
		tunnel_ping = choice.PingMS;
		Note(choice.Text);
	}
	std::optional<HostPortText> const address = Split_Host_Port(tunnel);
	int const port = address ? std::atoi(std::string(address->Port).c_str()) : 0;
	if (!address || address->Host.empty() || port <= 0 || port > 65535) {
		error = "The tunnel setting \"" + tunnel + "\" is not host:port.";
		return(false);
	}
	if (!Setup.Tunnel.empty()) {
		error = Relay_Refusal(std::string(address->Host), static_cast<uint16_t>(port), true);
		if (!error.empty()) {
			return(false);
		}
	}

	std::vector<int> sides;
	std::vector<int> weights;
	for (int index = 0; index < HouseTypes.Count(); index++) {
		if (HouseTypes[index]->IsMultiplay) {
			sides.push_back(index);
			weights.push_back(HouseTypes[index]->RandomSelectionWeight);
		}
	}
	std::vector<int> starts = Map_Starts(Session.ScenarioFileName);
	LobbyLayoutType const layout = Room_Layout();
	std::erase_if(starts, [&layout](int start) { return(layout.Coop && layout.Start_Reserved(start)); });
	std::mt19937 random{std::random_device{}()};
	CnCNetMatchType match = CnCNet_Settle_Match(TheRoom.Players(), sides, Room_Color_Count(),
		starts,
		std::string(address->Host), static_cast<uint16_t>(port), random, weights, Session.ComputerSeats);
	// Only the host's ping to the tunnel is known, so the guests' legs are taken to be as long as the host's.
	if (tunnel_ping > 0) {
		match.RoundTripMS = std::min(2 * tunnel_ping, static_cast<int>(NetTiming::MAXIMUM_START_ROUND_TRIP));
	}
	if (!TheRoom.Start(CnCNet_Match_Info(match), named)) {
		error = TheRoom.Take_Problem();
		if (error.empty()) {
			error = "The match could not start: every guest must be ready and on your OpenYR build.";
		}
		return(false);
	}
	Broadcast(!Watch_Live_Choice().Allowed);
	Flush();
	return(true);
}


// A port of this machine that nothing uses now, for the match that is about to start.
uint16_t Free_Local_Port(void)
{
	TCPListenerClass probe;
	return(probe.Open(htonl(INADDR_LOOPBACK), 0, 1) ? probe.Port() : 0);
}


/// <summary>
/// Lets people watch the match that starts, through its own tunnel. The match serves them on a port of this machine, and the
/// relay carries that to them. They get in one by one, with Take_Watch_Request.
/// </summary>
void CnCNetRoomServiceClass::Serve_Watchers(std::string const & relay_address, CnCNetMatchType const & match)
{
	// The number must differ from those of the players, whose upper half comes from the seed.
	CnCNetWatchAnswerType place;
	place.TunnelHost = match.TunnelHost;
	place.TunnelPort = match.TunnelPort;
	place.TunnelId = std::random_device{}() | 1u;
	std::optional<uint32_t> const address = CnCNet_Resolve_IPv4(relay_address, 3000);
	if (WatchPort == 0 || !address || !WatchRelay.Start(Address_Text(*address), place.TunnelPort, place.TunnelId, WatchPort)) {
		DebugString("[CnCNet] The match cannot be watched: no way to the tunnel %s.\n", relay_address.c_str());
		Broadcast(true);
		return;
	}
	ServedMatch.emplace();
	ServedMatch->Place = place;
	for (CnCNetMatchSeatType const & seat : match.Seats) {
		ServedMatch->Players.push_back(seat.Name);
	}
	NextBroadcast = CnCNet_Clock() + CNCNET_GAME_BROADCAST_INTERVAL * 1000ull;
	DebugString("[CnCNet] Late spectators can watch: tunnel id %08x, match port %u.\n", place.TunnelId, static_cast<unsigned>(WatchPort));
}


// What somebody who knows the password is told.
CnCNetWatchVerdict CnCNetRoomServiceClass::Judge_Watch_Request(std::string const & nick)
{
	auto const is_nick = [&nick](std::string const & name) { return(CnCNetLobbyClass::Same_Nick(name, nick)); };
	if (!ServedMatch) {
		return(CnCNetWatchVerdict::NOT_SERVED);
	}
	if (std::any_of(ServedMatch->Players.begin(), ServedMatch->Players.end(), is_nick)) {
		return(CnCNetWatchVerdict::IN_MATCH);
	}
	if (WatchRelay.Was_Removed(nick)) {
		return(CnCNetWatchVerdict::REMOVED);
	}
	std::vector<std::string> const watching = WatchRelay.Watching();
	if (std::none_of(watching.begin(), watching.end(), is_nick) && watching.size() >= WatchStream::WATCHER_LIMIT) {
		return(CnCNetWatchVerdict::FULL);
	}
	return(CnCNetWatchVerdict::WELCOME);
}


/// <summary>
/// Answers somebody who asks to watch. One request in three seconds is answered, whoever sends it, so that nobody can fill
/// the queue of our own lines; a spectator asks again. Those who do not know the password cannot keep out those who do.
/// </summary>
/// <returns>bool; Was the message such a request?</returns>
bool CnCNetRoomServiceClass::Take_Watch_Request(IRCEventType const & event, uint64_t now)
{
	if (event.Kind != IRCEventKind::CTCP || event.Command != CNCNET_WATCH_REQUEST || event.Channel.starts_with('#')) {
		return(false);
	}
	std::optional<CnCNetWatchRequestType> const request = CnCNet_Parse_Watch_Request(event.Text);
	if (!TheRoom.Is_Host() || !request || !CnCNetLobbyClass::Same_Nick(request->Channel, TheRoom.Channel()) ) {
		return(true);
	}
	bool const knows_password = request->Proof == CnCNet_Watch_Proof(*request, event.Nick, TheRoom.Key());
	uint64_t & next = knows_password ? NextWatchAnswer : NextWatchRefusal;
	if (now < next) {
		return(true);
	}
	next = now + (knows_password ? 3000 : 6000);

	CnCNetWatchAnswerType answer;
	answer.Verdict = knows_password ? Judge_Watch_Request(event.Nick) : CnCNetWatchVerdict::WRONG_PASSWORD;
	if (answer.Verdict == CnCNetWatchVerdict::WELCOME) {
		answer = ServedMatch->Place;
		answer.Verdict = CnCNetWatchVerdict::WELCOME;
		WatchRelay.Admit(request->TunnelId, CnCNet_Watch_Key(*request, TheRoom.Key()), event.Nick);
	}
	answer.Nonce = request->Nonce;
	DebugString("[CnCNet] %s asks to watch: verdict %d.\n", event.Nick.c_str(), static_cast<int>(answer.Verdict));
	Network.Send_CTCP(event.Nick, CNCNET_WATCH_ANSWER, CnCNet_Format_Watch_Answer(answer), 60, "watch:" + event.Nick);
	return(true);
}


void CnCNetRoomServiceClass::Return_To_Room(std::string const & outcome)
{
	Service();
	TheRoom.Return_To_Room();
	Flush();
	if (TheRoom.Is_Host() && TheRoom.Status() == CnCNetRoomStatus::IN_ROOM) {
		Broadcast(false);
		NextBroadcast = CnCNet_Clock() + CNCNET_GAME_BROADCAST_INTERVAL * 1000ull;
	}
	Note(outcome);
}


static_assert(CNCNET_MAX_SEAT_NAME < MPLAYER_NAME_MAX, "a start message may hold a name the match cannot keep");


// Writes SPAWN.INI for the game to read at launch. False when the file cannot be written.
bool Write_Spawn_Ini(std::string const & path, std::string const & ini)
{
	return(Write_Disk_File(path, ini));
}


/// <summary>
/// Plays the started match in a second copy of the game and waits for it to
/// end, keeping the room and the window serviced. Returns the line for the
/// lobby chat.
/// </summary>
std::string CnCNetRoomServiceClass::Play_Match(void)
{
	// A failure from here on leaves the others in a match that is missing us, so the room is told and cancels it.
	auto const fail = [this](std::string const & reason) {
		TheRoom.Decline_Start(reason);
		return(reason);
	};
	if (TheRoom.Started_Forced()) {
		Note("The host started the match without waiting for you to get ready.");
	}
	CnCNetMatchType match;
	if (!CnCNet_Read_Match(TheRoom.Start_Info(), match)) {
		return(fail("The host's start message could not be read."));
	}
	CnCNetMatchSeatType const * own = nullptr;
	std::vector<uint32_t> peers;
	// A tunnel serves many matches at once and knows players by this number alone. The game's own number is
	// 16 bits, so the match adds 16 more, the same for every player and drawn from its seed, to keep other
	// matches on the tunnel from taking a seat.
	uint32_t const match_key = (((static_cast<uint32_t>(match.Seed) * 2654435761u) >> 12) & 0xFFFFu) | 1u;
	for (CnCNetMatchSeatType const & seat : match.Seats) {
		if (CnCNetLobbyClass::Same_Nick(seat.Name, Setup.Nick)) {
			own = &seat;
		} else {
			peers.push_back((match_key << 16) | seat.TunnelId);
		}
	}
	if (own == nullptr) {
		return(fail("The host started the match without you."));
	}
	uint32_t const own_id = (match_key << 16) | own->TunnelId;
	std::map<std::string, std::string> options = TheRoom.Start_Options();
	if (!TheRoom.Is_Host()) {
		std::string const file = Playable_Map(options);
		if (file.empty()) {
			return(fail("You do not have the host's map, or your copy differs from the host's."));
		}
		options[CNCNET_OPTION_MAP] = file;
	}

	CnCNetTunnelBridgeClass bridge;
	std::string error;
	// A guest plays through the address its check found, not through a second lookup of the host's name.
	std::string const relay_host = !TheRoom.Is_Host() && !RelayCheck.Address().empty() ? RelayCheck.Address() : match.TunnelHost;
	if (!bridge.Start(relay_host, match.TunnelPort, own_id, peers, error)) {
		return(fail(error));
	}

	DebugString("[CnCNet] Match via tunnel %s:%u, own tunnel id %08x, %zu peers, bridge port %u.\n", relay_host.c_str(),
		static_cast<unsigned>(match.TunnelPort), own_id, peers.size(), static_cast<unsigned>(bridge.Game_Port()));
	// [CnCNet] TimingPolicy=Gamemd plays gamemd's online timing, which schedules every order 30 frames ahead or more.
	char policy[32];
	ConfigINI.Get_String("CnCNet", "TimingPolicy", "Adaptive", policy, sizeof(policy));
	bool const adaptive = _stricmp(policy, "Gamemd") != 0;
	CnCNetRuleLimitsType const limits{Lobby_Rules().MPMaxMoney, MPLAYER_BUILD_LEVEL_MAX};
	CnCNetLobbyLaunchType lobby = Lobby_Launch(options, match);
	if (!lobby.Mode.empty()) {
		DebugString("[CnCNet] Match in the declared game mode %s with %d launch keys.\n", lobby.Mode.c_str(), static_cast<int>(lobby.Keys.size()));
	}
	bool const serves = TheRoom.Is_Host() && Watch_Live_Choice().Allowed;
	WatchRelay.Stop();
	if (serves) {
		WatchPort = Free_Local_Port();
		lobby.Keys.emplace_back(Spawner_Late_Spectator_Key(), std::to_string(WatchPort));
	}
	std::string const ini = CnCNet_Spawn_Ini(match, options, Setup.Nick, bridge.Game_Port(), limits, adaptive, lobby);
	std::string const spawn_path = User_Directory() + "SPAWN.INI";
	if (!Write_Spawn_Ini(spawn_path, ini)) {
		return(fail("SPAWN.INI could not be written to " + spawn_path + "."));
	}

#if defined(_WIN32)
	if (serves) {
		Serve_Watchers(relay_host, match);
	}
	return(Run_Child(bridge, match));
#else
	bridge.Stop();
	return("Starting a match from the built-in lobby needs Windows for now.");
#endif
}


#if defined(_WIN32)
std::string CnCNetRoomServiceClass::Run_Child(CnCNetTunnelBridgeClass & bridge, CnCNetMatchType const & match)
{
	// The match runs in its own process. The room keeps its connection served until it ends.
	bool relay_failed = false;
	bool cancelled = false;
	CnCNetGameCopyType const copy = CnCNet_Run_Game_Copy("-SPAWN", Setup.MatchArguments, [&](void) {
		Service();
		relay_failed = relay_failed || bridge.Relay_Failed();
		// A player who cannot play the match cancels it for everybody while it is young (see CnCNetRoomClass::Match_Aborted).
		cancelled = cancelled || TheRoom.Match_Aborted();
		return(!relay_failed && !cancelled);
	});
	WatchRelay.End_Match();
	ServedMatch.reset();
	if (!copy.Started) {
		std::string const reason = "The match could not start (error " + std::to_string(copy.Code) + ").";
		TheRoom.Decline_Start(reason);
		return(reason);
	}
	DebugString("[CnCNet] Match ended with code %lu; the bridge sent %llu and received %llu datagrams.\n", copy.Code,
		static_cast<unsigned long long>(bridge.Sent()), static_cast<unsigned long long>(bridge.Received()));
	bridge.Stop();
	if (cancelled) {
		return("The match was canceled: " + TheRoom.Abort_Reason());
	}
	if (relay_failed) {
		return("The tunnel " + match.TunnelHost + " could not be found.");
	}
	return(copy.Code == 0 ? "The match has ended." : "The match closed because of an error.");
}
#endif

}


UICnCNetRoomResult UI_CnCNet_Room_Dialog(CnCNetSessionClass & session, UICnCNetRoomSetupType const & setup)
{
	CnCNetRoomConfigType config;
	config.OwnNick = setup.Nick;
	config.Channel = setup.Channel;
	config.Key = setup.Password;
	config.HostNick = setup.HostNick;
	config.Build = Running_Build();
	DebugString("[CnCNet] Room build id %s.\n", config.Build.Id.c_str());
	// The guest's start check needs the service, which is built from this config; messages arrive only after it exists.
	CnCNetRoomServiceClass * service_for_start = nullptr;
	if (setup.Host) {
		config.Notice = setup.Notice;
	} else {
		config.Files_Problem = [](std::map<std::string, std::string> const & options) {
			if (Playable_Map(options).empty()) {
				return(std::string("does not have the room's map, or has a different copy of it"));
			}
			return(Lobby_Problem(options).empty() ? std::string() : std::string("cannot play the room's game mode or options"));
		};
		config.Options_Playable = [](std::map<std::string, std::string> const & options) { return(!Playable_Map(options).empty() && Lobby_Problem(options).empty()); };
		config.Start_Refusal = [&service_for_start](std::map<std::string, std::string> const & info) {
			CnCNetMatchType match;
			if (!CnCNet_Read_Match(info, match)) {
				return(std::string("The host's start message could not be read, so the match did not start."));
			}
			return(service_for_start->Relay_Refusal(match.TunnelHost, match.TunnelPort, false));
		};
	}

	if (setup.Host && (Session.ScenarioFileName[0] == '\0' || Equals_No_Case(Session.ScenarioFileName, RANDOM_MAP_FILE_NAME)
			|| !CCFileClass(Session.ScenarioFileName).Is_Available())) {
		int const index = First_Available_Scenario();
		if (index >= 0) {
			Session.Options.ScenarioIndex = index;
			Select_Scenario_Session(index);
		}
	}

	// HostMap= names a map file the host's room starts on, for testers who always play one map.
	if (setup.Host && !setup.Map.empty()) {
		int const index = Find_Scenario(setup.Map);
		if (index >= 0) {
			Session.Options.ScenarioIndex = index;
			Select_Scenario_Session(index);
		} else {
			DebugString("[CnCNet] HostMap=%s is not a map in the list.\n", setup.Map.c_str());
		}
	}

	RoomSeatGuardClass seat_guard;
	std::optional<GuestSetupGuardClass> guest_setup;
	if (!setup.Host) {
		guest_setup.emplace();
	} else {
		Settle_Host_Lobby(true);
	}

	uint64_t const now = CnCNet_Clock();
	CnCNetRoomServiceClass service(session, setup.Host
		? CnCNetRoomClass::Host(config, Session_Options(), now)
		: CnCNetRoomClass::Guest(config, now), setup);
	service_for_start = &service;
	if (setup.Host) {
		service.Service();
	}

	Watch_Live_Allow(false);

	// The outer screen's service keeps the window answering messages while the room runs.
	UIServiceCallback const * outer = UIShell.Running_Service();
	UICnCNetRoomResult result;
	for (;;) {
		UINetLobbyState state;
		service.Read(state);
		state.Kind = setup.Host ? UI_NET_LOBBY_HOST : UI_NET_LOBBY_GUEST;
		UINetLobbyPresenterClass presenter(service, std::move(state));
		std::unique_ptr<UIViewClass> view = UI_Net_Room_View(presenter);

		// A guest's screen closes when the host's start message arrives.
		UIShell.Run_Modal(*view, [&service, outer](void) {
			bool const ended = outer != nullptr ? (*outer)() : UI_Service_Game();
			return(!service.Service() || ended || service.Room().Status() == CnCNetRoomStatus::STARTING);
		});
		view.reset();
		DebugString("[CnCNet] Room screen closed: choice %d, room status %d, screen kind %d, reason \"%s\".\n",
			static_cast<int>(presenter.Choice), static_cast<int>(service.Room().Status()), static_cast<int>(presenter.State.Kind),
			service.Room().Status_Text().c_str());

		if (presenter.Choice == UI_NET_GO && setup.Host) {
			std::string error;
			if (!service.Begin_Match(error, presenter.Forced)) {
				service.Note(error);
				continue;
			}
		}
		if (service.Room().Status() != CnCNetRoomStatus::STARTING) {
			break;
		}

		// After a match the same players are back in the room, unless the room closed meanwhile.
		result.Started = true;
		std::string const outcome = service.Play_Match();
		service.Return_To_Room(outcome);
		if (service.Room().Status() != CnCNetRoomStatus::IN_ROOM) {
			result.Reason = service.Closed_Reason().empty() ? outcome : outcome + " " + service.Closed_Reason();
			break;
		}
	}

	service.Close("You left the room.");
	if (result.Reason.empty()) {
		result.Reason = service.Closed_Reason();
	}
	return(result);
}
