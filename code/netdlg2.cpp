/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2025 Electronic Arts Inc.
 * Copyright 2026 OpenTS contributors
 *
 * Contains material derived from Electronic Arts source code.
 * Modified by OpenTS contributors, 2026.
 * EA's GPLv3 Section 7 additional terms and supplemental warranty
 * disclaimers apply; see LICENSE.md.
 ******************************************************************************/

#include "always.h"

#include "lobbycolor.h"

#include "netdlg2.h"

#include "_map.h"
#include "_rand.h"
#include "_rules.h"
#include "_deploymentconfig.h"
#include "deploymentconfig.h"
#include "_timer.h"
#include "addon.h"
#include "autosave.h"
#include "autotest.h"
#include "conquer.h"
#include "data.h"
#include "dbgprint.h"
#include "globals.h"
#include "goptions.h"
#include "gameoptrules.h"
#include "houstype.h"
#include "init.h"
#include "ipxmgr.h"
#include "lanjoin.h"
#include "lanlobbymode.h"
#include "lanreturn.h"
#include "language/language.h"
#include "mapgen.h"
#include "modsync.h"
#include "mods.h"
#include "mplayer.h"
#include "msgbox.h"
#include "netdlg.h"
#include "netglobal.h"
#include "netsemantic.h"
#include "netshare.h"
#include "startspots.h"
#include "playercolor.h"
#include "nettiming.h"
#include "newmenu.h"
#include "roomcomputers.h"
#include "rules.h"
#include "savemgr.h"
#include "scenario.h"
#include "sdl/sdlwindow.h"
#include "sendfile.h"
#include "spectators.h"
#include "stimer.h"
#include "strutil.h"
#include "timer.h"
#include "ui/screens/msgbox/uimsgbox.h"
#include "ui/screens/netlobby/uinetlobby.h"
#include "utf8.h"
#include "version.h"
#include "watchlive.h"
#include "winstub.h"
#include "wsproto.h"
#include "wspudp.h"

#include <algorithm>
#include <chrono>
#include <cstring>
#include <map>
#include <optional>
#include <random>
#include <set>
#include <string>
#include <utility>
#include <vector>

static_assert(ModSync::CAPACITY == MOD_SIGNATURE_MAX, "the packet field holds one mod signature");


/*
******************************** Prototypes *********************************
*/
static int Request_To_Join(int join_index);
static void Unjoin_Game(int game_index);
static void Host_Remove_Player(int index);
static void Say_Player_Left(NodeNameType const & player);
static void Leave_Lost_Host(char const * why);
static void Return_To_Room(void);
static void Keep_Room(void);
static void Leave_Room(void);
static void Ask_For_Room(void);
static void Take_Seat_Again(void);
static void Meet_Again(NodeNameType & player);
static bool Met_Returned_Player(void);
static void Confirm_Join(NodeNameType const & player);
static void Send_Join_Queries(int gamenow, int playernow, int chatnow, int init = 0);
static void Get_Join_Responses(void);

// The mods this machine runs, as the join packet carries them.
static ModSync::Signature Local_Mod_Signature(void)
{
	return(ModSync::Describe_Active());
}

// Reads the mods a packet field names. A field that is not a signature counts as no mods.
static ModSync::Signature Packet_Mod_Signature(char const (&field)[MOD_SIGNATURE_MAX])
{
	ModSync::Signature signature;
	ModSync::Decode(std::string_view(field, strnlen(field, sizeof(field))), signature);
	return(signature);
}

static void Put_Packet_Mod_Signature(char (&field)[MOD_SIGNATURE_MAX], ModSync::Signature const & signature)
{
	std::string const text = ModSync::Encode(signature);
	std::memset(field, 0, sizeof(field));
	std::memcpy(field, text.data(), std::min(text.size(), sizeof(field) - 1));
}

// Keeps the mods that the game answer in Session.GPacket names for its place in the list.
static void Keep_Game_Mods(NodeNameType & game)
{
	game.Game.NamesMods = Session.GPacket.GameInfo.NamesMods;
	UTF8::Copy(game.Game.Mods, sizeof(game.Game.Mods), Session.GPacket.GameInfo.Mods);
}

// Reads the build a packet field names. Beta 37 and older leave it empty.
static BuildIdentity Packet_Build(char const (&field)[BUILD_IDENTITY_MAX])
{
	return(Build_Identity_Decode(std::string_view(field, strnlen(field, sizeof(field)))));
}

static void Put_Packet_Build(char (&field)[BUILD_IDENTITY_MAX])
{
	UTF8::Copy(field, sizeof(field), Build_Identity_Encode(Running_Build()).c_str());
}

bool Net2ReadyToGo(int load_game);
static void Net2_Sign_Off(void);
void Net2ServiceGameList(void);

int CurGame;
UINetChoice _netresponse;
JoinStateType JoinState;
bool Net2IsGameListActive = true;
bool Net2GameStarted = false;

Net2LobbyPhaseType Net2LobbyPhase = NET2_LOBBY_NONE;

// The LAN room this machine is in, and what of it a match can change, as the match started.
static LanReturn::RoomClass Room;

struct KeptRoomType
{
	GameOptionsType Options;
	int BuildLevel = 0;
	int ExtraSeats = 0;
	ComputerSeatListType Computers;
	std::string Map;
	std::string Digest;
	unsigned int MapLength = 0;
	bool IsOfficial = false;
	std::map<std::string, IPXAddressClass> Addresses;
	MapPreviewClass * Preview = NULL;		// A guest's picture of the map, which may have come from the host.
};

static KeptRoomType Kept;

// This guest is back from the match before the host.
static bool WaitsForHost = false;

// The players that the host, as it last said, still waits for.
static std::set<std::string> AwayNames;

// The address of the host we asked to take us in. A guest acts on host-only packets only from it.
static IPXAddressClass Lobby_Host_Address;
static bool Lobby_Host_Known = false;

/// <summary>
/// Whether the packet in Session.GPacket may change our lobby, judged by its sender's address.
/// Checks the host-only commands against the host we joined and the player-speaking commands
/// against the roster entry with the packet's name.
/// </summary>
static bool Lobby_Packet_Allowed(void)
{
	NetGlobal::LobbySender sender;
	sender.WeAreHost = Net2LobbyPhase == NET2_LOBBY_HOST;
	sender.IsHost = Lobby_Host_Known && Session.GAddress == Lobby_Host_Address;
	sender.InRoom = JoinState == JOIN_CONFIRMED;
	sender.AcceptOnly = Session.GPacket.Options.Buf[0] == 'A';
	// A request for the preview carries no name.
	bool const is_named = Session.GPacket.Command != NET_REQ_PREVIEW;
	for (int index = 0; index < Session.Players.Count(); index++) {
		if (Session.Players[index]->Address == Session.GAddress
			&& (!is_named || strcmp(Session.Players[index]->Name, Session.GPacket.Name) == 0)) {
			sender.IsMember = true;
			break;
		}
	}
	return(NetGlobal::Lobby_Sender_Allowed(Session.GPacket.Command, sender));
}

int RulesID;
int ArtID;
int AIID;

int Net2_g_Col_Accept;
int Net2_g_Col_Name;
int Net2_g_Col_House;


/// <summary>
/// Returns the first color from reqcolor onward, wrapping, that no player other than the one
/// at index holds.
/// </summary>
int Net2FirstFreeColor(int reqcolor, int index)
{
	// Every color can be taken, which would never end the search. The attempts are bounded, and a
	// search that runs out returns the color it was asked for.
	int const requested = reqcolor;
	int color;
	for (int attempt = 0; attempt < 64; attempt++) {
		int taken = 0;
		color = reqcolor;
		for (int i = 0; i < Session.Players.Count(); i++) {
			if (i==index) {
				continue;
			}
			if (Session.Players[i]->Player.Color == reqcolor) {
				reqcolor++;
				taken=1;
			}
		}
		if (taken==0) {
			return(color);
		}
		reqcolor %= Lobby_Color_Count();
	}
	return(requested);
}


/// <summary>Returns the stock lobby color for a color index, as the lobby draws it.</summary>
static RGBClass Net2_Stock_RGB(int color)
{
	return(Lobby_Color_RGB(color));
}

/// <summary>
/// Tells whether a color would be too close to the color of any player other than the one at index.
/// Only a free color is measured: two stock colors are told apart by their indexes, as they always were.
/// Pass -1 to compare against every player.
/// </summary>
static bool Net2_Color_Clashes(int color, unsigned int custom, int index)
{
	bool const mine_custom = Player_Color_Is_Custom(custom);
	RGBClass const mine = mine_custom ? Player_Color_Preview(custom) : Net2_Stock_RGB(color);
	for (int i = 0; i < Session.Players.Count(); i++) {
		if (i == index) {
			continue;
		}
		NodeNameType const * other = Session.Players[i];
		bool const theirs_custom = Player_Color_Is_Custom(other->Player.CustomColor);
		if (!mine_custom && !theirs_custom) {
			continue;
		}
		RGBClass const theirs = theirs_custom ? Player_Color_Preview(other->Player.CustomColor) : Net2_Stock_RGB(other->Player.Color);
		if (Player_Color_Too_Close(mine, theirs)) {
			return(true);
		}
	}
	return(false);
}


UINetChoice Net2Response(void)
{
	return(_netresponse);
}


int Net2CurrentGame(void)
{
	return(CurGame);
}


/// <summary>
/// Returns the country at the given row of the lobby's country list, or -1 when there is no
/// such row.
/// </summary>
int Net2Country_At(int index)
{
	std::vector<int> const list = HouseTypeClass::Lobby_Countries();
	if (index >= 0 && index < (int)list.size()) {
		return(list[index]);
	}

	return(-1);
}


/// <summary>
/// Sets the local player's handle and sends it to the lobby.
/// </summary>
/// <remarks>A name longer than Session.Handle holds is cut to fit; read Session.Handle for the
/// name in use.</remarks>
void Net2Set_Handle(char const * name)
{
	std::string const fit = GameoptRules::Player_Name(name);
	if (fit == Session.Handle) {
		return;
	}

	UTF8::Copy(Session.Handle, sizeof(Session.Handle), fit.c_str());
	Send_Join_Queries(0, 0, 1, 0);
}


/// <summary>
/// Removes the named player from the game this machine hosts.
/// </summary>
void Net2Kick(char const * name)
{
	if (strcmp(name, Session.Handle) == 0) {
		return;
	}

	for (int index = 0; index < Session.Players.Count(); index++) {
		if (strcmp(name, Session.Players[index]->Name) == 0) {
			if (Session.Players[index]->Player.IsAway) {
				// The player hears it on coming back.
				Room.Remove(name);
				Host_Remove_Player(index);
				break;
			}
			memset(&Session.GPacket, 0, sizeof(Session.GPacket));
			Session.GPacket.Command = NET_REJECT_JOIN;
			Session.GPacket.Reject.Why = (int)REJECT_BY_OWNER;
			Ipx.Send_Global_Message(&Session.GPacket, sizeof(Session.GPacket), 1, &Session.Players[index]->Address);
			// The player's own sign-off tells the others, but one whose machine is gone sends none.
			Host_Remove_Player(index);
			break;
		}
	}
}


/// <summary>
/// Selects a game in the browser and requests its player list.
/// </summary>
void Net2Select_Game(int index)
{
	if (JoinState > JOIN_NOTHING || index < 0 || index >= Session.Games.Count()) {
		return;
	}

	int old = CurGame;
	CurGame = index;
	strcpy(Session.GameName, Session.Games[index]->Name);

	Clear_Vector(&Session.Players);
	if (old != CurGame) {
		Send_Join_Queries(1, 1, 1, 0);
	}
}


void Net2Host_Take_Color(int color, unsigned int custom)
{
	int old_color = Session.ColorIdx;
	unsigned int old_custom = Session.CustomColor;

	Session.ColorIdx = color;
	Session.PrefColor = color;
	Session.PrefCustomColor = custom;

	int resolved = Net2FirstFreeColor(color, 0);
	if (resolved != color || Net2_Color_Clashes(color, custom, 0)) {
		PMessagePrintf(ColorSystem, Fetch_String(TXT_COLOR_IN_USE));
		resolved = Net2FirstFreeColor(old_color, 0);
		custom = old_custom;
	}

	Session.ColorIdx = resolved;
	Session.CustomColor = custom;
	if (Session.Players.Count() > 0) {
		Session.Players[0]->Player.Color = resolved;
		Session.Players[0]->Player.CustomColor = custom;
	}

	PumpGameopts(1, 0);
}


/// <summary>
/// Asks the host for a country and a color. The host keeps the player's current color when the
/// requested one is taken, and sends any change to every player.
/// </summary>
void Net2Request_House_And_Color(int house, int color, unsigned int custom)
{
	Session.PrefColor = color;
	Session.PrefCustomColor = custom;

	char colortext[32];
	Player_Color_Text(colortext, sizeof(colortext), color, custom);

	char options[64];
	sprintf(options, "R%d,%s", house, colortext);
	SendPrivateGameopts(Session.GameName, options);
}


// Gives the person at index a team and a start, as the host decides it, and returns whether the row changed. A start
// another player holds or the map does not have is refused, and a watcher takes neither.
static bool Net2_Host_Take_Seat(int index, int team, int start)
{
	if (index < 0 || index >= Session.Players.Count() || Net2GameStarted == 1) {
		return(false);
	}
	NodeNameType * who = Session.Players[index];
	if (who->Player.IsObserver || team < -1 || team >= UI_NET_TEAMS) {
		return(false);
	}

	std::vector<int> const & starts = Map_Starts(Session.ScenarioFileName);
	bool free = start < 0 || std::find(starts.begin(), starts.end(), start) != starts.end();
	for (int other = 0; other < Session.Players.Count(); other++) {
		free = free && (other == index || start < 0 || Session.Players[other]->Player.SpawnChoice != start);
	}
	if (!free) {
		start = who->Player.SpawnChoice;
	}

	bool const changed = who->Player.Team != team || who->Player.SpawnChoice != start;
	who->Player.Team = team;
	who->Player.SpawnChoice = start < 0 ? -1 : start;
	return(changed);
}


void Net2Take_Team_Start(int team, int start)
{
	if (Net2LobbyPhase == NET2_LOBBY_HOST) {
		if (Net2_Host_Take_Seat(0, team, start)) {
			PumpGameopts(1, 0);
		}
		return;
	}

	// The row shows the choice at once; the host's next player list confirms it or restores the old one.
	if (Session.Players.Count() > 0) {
		Session.Players[0]->Player.Team = team;
		Session.Players[0]->Player.SpawnChoice = start;
	}
	char options[32];
	snprintf(options, sizeof(options), "T%d,%d", team, start);
	SendPrivateGameopts(Session.GameName, options);
}


bool Net2_Settle_Teams_Starts(LobbyLayoutType const & layout)
{
	std::vector<int> const & starts = Map_Starts(Session.ScenarioFileName);
	bool changed = false;
	for (int index = 0; index < Session.Players.Count(); index++) {
		NodeNameType * who = Session.Players[index];
		bool const chooses = !layout.Coop && !who->Player.IsObserver;
		std::vector<int> others;
		for (int other = 0; other < Session.Players.Count(); other++) {
			if (other != index) {
				others.push_back(Session.Players[other]->Player.Team);
			}
		}
		int const team = chooses ? layout.Settled_Team(who->Player.Team, others) : -1;
		if (who->Player.Team != team) {
			who->Player.Team = team;
			changed = true;
		}
		if (who->Player.SpawnChoice >= 0 && (!chooses || !layout.Start_Allowed(who->Player.SpawnChoice) || std::find(starts.begin(), starts.end(), who->Player.SpawnChoice) == starts.end())) {
			who->Player.SpawnChoice = -1;
			changed = true;
		}
	}
	return(Room_Computers_Settle(Net2_Seat_Limits(), layout) || changed);
}


// Allies the players who chose the same team. Houses are made for people in the order of their colours, so a player's
// house number, which an alliance mask counts in, is their place in that order. The computer players' houses follow.
static void Net2_Apply_Teams(void)
{
	struct SeatType {
		NodeNameType * Node;
		int House;
	};
	std::vector<SeatType> seats;
	for (int index = 0; index < Session.Players.Count(); index++) {
		int house = 0;
		for (int before = 0; before < Session.Players.Count(); before++) {
			house += Session.Players[before]->Player.Color < Session.Players[index]->Player.Color;
		}
		seats.push_back({Session.Players[index], house});
	}
	for (int index = 0; index < Session.Computers.Count(); index++) {
		seats.push_back({Session.Computers[index], Session.Players.Count() + index});
	}

	for (SeatType const & seat : seats) {
		seat.Node->Player.AlliesMask = 0;
		if (seat.Node->Player.IsObserver || seat.Node->Player.Team < 0) {
			continue;
		}
		for (SeatType const & mate : seats) {
			if (mate.House != seat.House && !mate.Node->Player.IsObserver && mate.Node->Player.Team == seat.Node->Player.Team) {
				seat.Node->Player.AlliesMask |= 1u << mate.House;
			}
		}
	}
}


ComputerSeatLimitsType Net2_Seat_Limits(void)
{
	ComputerSeatLimitsType limits;
	limits.Colors = Lobby_Color_Count();
	limits.Starts = Map_Starts(Session.ScenarioFileName);
	for (int index = 0; index < Session.Players.Count(); index++) {
		limits.HeldColors.push_back(Session.Players[index]->Player.Color);
		limits.HeldStarts.push_back(Session.Players[index]->Player.SpawnChoice);
	}
	return(limits);
}


// A guest's request for a team and a start.
static void Net2_Host_Team_Start_Request(void)
{
	int team = -1;
	int start = -1;
	if (sscanf(GameoptRules::Private_Fields(Session.GPacket.Options.Buf), "%d,%d", &team, &start) != 2
		|| team < -1 || team >= UI_NET_TEAMS || start < -1 || start >= MAX_START_WAYPOINTS) {
		DebugString("Private game options dropped: team or start out of range\n");
		return;
	}
	for (int index = 1; index < Session.Players.Count(); index++) {
		if (!strcmp(Session.Players[index]->Name, Session.GPacket.Name) && Session.Players[index]->Address == Session.GAddress) {
			Net2_Host_Take_Seat(index, team, start);
			// A refused request is answered too, so the guest's row goes back to what the host holds.
			PumpGameopts(true, 0);
			break;
		}
	}
}


// The host's network choices for the LAN game being set up. The host sets them with chat commands and sends them
// in NET_GO; a guest keeps what NET_GO carried. Every lobby that opens starts from the defaults.
static NetTiming::HostNetworkOptions Lan_Network_Options;

// Whether people may join the match to watch: the host's choice, with a mod's [Lobby] Spectators key over it. A guest
// keeps what the host last sent.
static bool Lan_Spectators_Host = true;
static bool Lan_Spectators_Guest = true;


bool Net2Spectators_Allowed(void)
{
	return(Net2LobbyPhase == NET2_LOBBY_GUEST ? Lan_Spectators_Guest : Spectators_Allowed(DeploymentConfig.LobbySpectators, Lan_Spectators_Host));
}


void Net2Take_Spectators(bool allowed)
{
	Lan_Spectators_Guest = allowed;
}


int Net2Playing_Count(void)
{
	int count = 0;
	for (int index = 0; index < Session.Players.Count(); index++) {
		count += !Session.Players[index]->Player.IsObserver;
	}
	return(count);
}


bool Net2Is_Watching(int index)
{
	return(index >= 0 && index < Session.Players.Count() && Session.Players[index]->Player.IsObserver);
}


/// <summary>
/// Whether the host's roster has a place for the person at index to play: the map's seats less the other players.
/// </summary>
static bool Net2_Seat_Free_For(int index)
{
	int others = 0;
	for (int each = 0; each < Session.Players.Count(); each++) {
		others += each != index && !Session.Players[each]->Player.IsObserver;
	}
	int const waypoints = RandomMapWaypointCount(Session.Options.ScenarioIndex);
	return(Seat_Free(others + Session.Options.AIPlayers, Seat_Counts(waypoints, Session.ExtraSeats, Session.MaxPlayers, others, false).Total));
}


/// <summary>
/// Sets whether the person at index watches, as the host decides it, and returns whether the row changed. Watching needs
/// spectators on, and playing again needs a free seat.
/// </summary>
static bool Net2_Host_Set_Watching(int index, bool watching)
{
	if (index < 0 || index >= Session.Players.Count() || Net2GameStarted == 1) {
		return(false);
	}
	NodeNameType * who = Session.Players[index];
	if (who->Player.IsObserver == watching) {
		return(false);
	}
	if (watching ? !Net2Spectators_Allowed() : !Net2_Seat_Free_For(index)) {
		return(false);
	}
	who->Player.IsObserver = watching;
	return(true);
}


bool Net2_Host_Watch(bool watching)
{
	return(Net2LobbyPhase == NET2_LOBBY_HOST && (Net2Is_Watching(0) == watching || Net2_Host_Set_Watching(0, watching)));
}


/// <summary>
/// Puts the LAN game's network choices into the session, after PregameSetup has reset the protocol.
/// </summary>
static void Net2Apply_Network_Options(void)
{
	Session.NetworkTimingChoice = Lan_Network_Options.Timing;
	Session.CommProtocol = Lan_Network_Options.Protocol == 0 ? COMM_PROTOCOL_SINGLE_NO_COMP : COMM_PROTOCOL_MULTI_E_COMP;
}


// Every player of the match saves it on the same frames, at the interval the host sent.
static void Set_Match_Autosave(int frames)
{
	SaveManager.Set_Match_Autosave(frames, AutosaveClass::SLOT_COUNT);
	DebugString("[Lobby] The match saves itself every %d frames\n", frames);
}


// Waits until every guest has received the texts sent so far, for three seconds at most.
static void Wait_For_Global_Sends(void)
{
	CDTimerClass<SystemTimerClass> timer = TIMER_SECOND * 3;
	while (Ipx.Global_Num_Send() > 0 && timer) {
		Call_Back();
		Sleep(1);
	}
}


static void Net2_Set_Start_Timing(void)
{
	PregameSetup();
	Net2Apply_Network_Options();

	if (Session.CommProtocol == COMM_PROTOCOL_MULTI_E_COMP) {
		NetTiming::TimingSettings const initial = Session.Network_Start_Timing();
		Session.FrameSendRate = initial.FrameSendRate;
		Session.MaxAhead = initial.MaxAhead;
	} else {
		Session.FrameSendRate = DEFAULT_FRAME_SEND_RATE;
		Session.MaxAhead = std::max(((int)Ipx.Global_Response_Time() / 8), NETWORK_MIN_MAX_AHEAD);
	}
}


/// <summary>
/// Shows a line of chat locally and sends it to the other players in the game this machine
/// hosts or has joined, or otherwise to every contact in the game browser.
/// </summary>
void Net2Send_Chat(char const * text)
{
	// The host's network commands set the match's timing and are not sent as chat.
	if (Net2LobbyPhase == NET2_LOBBY_HOST && text != NULL && text[0] == '/') {
		SpectatorCommandType const watch = Spectator_Command(text, Lan_Spectators_Host);
		if (watch.Recognised) {
			if (DeploymentConfig.LobbySpectators.has_value()) {
				PMessagePrintf(ColorSystem, "This mod sets spectators %s.", *DeploymentConfig.LobbySpectators ? "on" : "off");
			} else {
				PMessagePrintf(ColorSystem, "%s", watch.Message.c_str());
				if (watch.Changed && !Lan_Spectators_Host) {
					for (int index = 0; index < Session.Players.Count(); index++) {
						Session.Players[index]->Player.IsObserver = false;
					}
				}
				PumpGameopts(1, 0);
			}
			return;
		}
		NetTiming::HostCommandResult const result = NetTiming::Apply_Host_Command(text, Lan_Network_Options);
		if (result.Recognised) {
			PMessagePrintf(ColorSystem, "%s", result.Message.c_str());
			return;
		}
	}

	GlobalPacketType gpacket;
	memset(&gpacket, 0, sizeof(gpacket));

	gpacket.Command = NET_MESSAGE;
	strcpy(gpacket.Name, Session.Handle);
	UTF8::Copy(gpacket.Message.Buf, sizeof(gpacket.Message.Buf), text);

	PMessagePrintf(ColorMe, "[%s] %s", Session.Handle, gpacket.Message.Buf);

	gpacket.Message.Color = Session.ColorIdx;
	gpacket.Message.NameCRC = Compute_Name_CRC(Session.GameName);

	bool const in_room = JoinState == JOIN_CONFIRMED || WaitsForHost;
	DynamicVectorClass<NodeNameType *> & who = in_room ? Session.Players : Session.Chat;
	for (int index = 1; index < who.Count(); index++) {
		if (in_room && who[index]->Player.IsAway) {
			continue;
		}
		Ipx.Send_Global_Message(&gpacket, sizeof(gpacket), 1, &who[index]->Address);
		Call_Back();
	}
}


static void Net2Refresh_Preview(void)
{
	if (stricmp((char *)Session.Scenarios[Session.Options.ScenarioIndex] + DESCRIP_MAX, "RandMap.Sed") != 0) {
		Update_Network_Dialog_Preview();
		return;
	}

	Show_Random_Map_Preview();
}


// The map the host last picked in a LAN lobby, read from the settings file the first time a host
// lobby opens in a run and written back whenever a map is picked.
static bool Lan_Map_Loaded = false;
static std::string Lan_Map;


static void Load_Lan_Map(void)
{
	if (!Lan_Map_Loaded) {
		Lan_Map_Loaded = true;
		Lan_Map = ConfigINI.Get_String("LAN", "Map", "");
	}
}


static void Remember_Lan_Map(void)
{
	Lan_Map_Loaded = true;
	Lan_Map = Session.ScenarioFileName;
	ConfigINI.Put_String("LAN", "Map", Lan_Map.c_str());
}


/// <summary>
/// Gives a hosted LAN game the remembered map, or the first map on hand when that one is not. Only
/// the session takes the map, so the loaded scenario is left alone until the game starts.
/// </summary>
static void Restore_Lan_Map(void)
{
	Load_Lan_Map();

	int index = Find_Available_Scenario(Lan_Map.c_str());
	if (index < 0) {
		index = First_Available_Scenario();
	}
	if (index < 0) {
		index = 0;
	}

	Session.Options.ScenarioIndex = index;
	if (index < Session.Scenarios.Count()) {
		Select_Scenario_Session(index);
	}
}


void Net2Pick_Map(void)
{
	int old = Session.Options.ScenarioIndex;

	IsRandomMap = false;

	if (!Scenario_Dialog()) {
		Session.Options.ScenarioIndex = old;
		Set_Scenario_Info_From_Index(Session.Options.ScenarioIndex);
		Update_Network_Dialog_Preview();
		IsRandomMap = true;
		Net2Refresh_Preview();
		PumpGameopts(1, 0);
	} else {
		if (!Set_Scenario_Info_From_Index(Session.Options.ScenarioIndex)) {
			Session.Options.ScenarioIndex = old;
		} else {
			Remember_Lan_Map();
		}
		IsRandomMap = true;
		Net2Refresh_Preview();
	}
}


void Net2_Set_Map(int index)
{
	int const old = Session.Options.ScenarioIndex;
	Session.Options.ScenarioIndex = index;
	if (!Set_Scenario_Info_From_Index(index)) {
		Session.Options.ScenarioIndex = old;
		Set_Scenario_Info_From_Index(old);
		return;
	}
	Remember_Lan_Map();
	IsRandomMap = true;
	Net2Refresh_Preview();
	PumpGameopts(1, 0);
}


// The host of the match the player chose to watch, from the lobby's end until the menu starts it.
static std::string Watched_Host;
static unsigned short Watched_Port = 0;


/// <summary>
/// Whether the picked game is running and its host said a moment ago that people may watch it.
/// </summary>
bool Net2Can_Watch_Game(void)
{
	if (CurGame < 1 || CurGame >= Session.Games.Count()) {
		return(false);
	}
	NodeNameType const & game = *Session.Games[CurGame];
	return(!game.Game.IsOpen && game.Game.WatchTime != 0 && TickCount - game.Game.WatchTime < 15 * TIMER_SECOND);
}


bool Net2Game_Closed(void)
{
	return(CurGame >= 1 && CurGame < Session.Games.Count() && !Session.Games[CurGame]->Game.IsOpen);
}


/// <summary>
/// What the game list says about the mods of the game at that place: nothing when neither its host nor this machine runs
/// any, or when its host is an older build that does not say.
/// </summary>
std::string Net2Game_Mods(int index)
{
	NodeNameType const & game = *Session.Games[index];
	if (!game.Game.NamesMods) {
		return(std::string());
	}

	// The list is read again many times a second, and the mods installed and in force stay the same while it shows.
	static std::map<std::string, std::string> tags;
	auto const [entry, added] = tags.try_emplace(game.Game.Mods);
	if (added) {
		entry->second = ModSync::Game_Tag(Packet_Mod_Signature(game.Game.Mods), Local_Mod_Signature(), Find_Mods(Data_Directory()));
	}
	return(entry->second);
}


bool Net2Take_Watched_Game(std::string & host, unsigned short & port)
{
	host = Watched_Host;
	port = std::exchange(Watched_Port, static_cast<unsigned short>(0));
	return(port != 0);
}


void Net2Join_Game(void)
{
	if (Net2Can_Watch_Game()) {
		IPXAddressClass const & address = Session.Games[CurGame]->Address;
		Watched_Host = Address_Text(address.Get_IP());
		Watched_Port = Socket_Network_Port(address.Get_Port());
		_netresponse = UI_NET_CANCEL;
		return;
	}

	Session.NetStealth = false;
	Session.Write_MultiPlayer_Settings();

	if (Request_To_Join(CurGame)) {
		JoinState = JOIN_WAIT_CONFIRM;
	}
}


void Net2Host_Game(void)
{
	bool ok = true;

	if (strlen(Session.Handle) < 1) {
		UI_Network_Message_Box(Fetch_String(TXT_NAME_BLANK), UI_NETWORK_MESSAGE_OK, Net2Callback);
		ok = false;
	}

	for (int i = 0; i < Session.Games.Count(); i++) {
		if (ok && !strcmp(Session.Games[i]->Name, Session.Handle)) {
			UI_Network_Message_Box(Fetch_String(TXT_GAMENAME_MUSTBE_UNIQUE), UI_NETWORK_MESSAGE_OK, Net2Callback);
			ok = false;
			break;
		}
	}

	if (ok) {
		strcpy(Session.GameName, Session.Handle);

		Session.NetOpen = true;
		Session.NetStealth = false;
		Restore_Lan_Map();
		Session.PlayingAgainstVersion = VerNum.Version_Number();

		Clear_Vector(&Session.Players);

		NodeNameType * who = new NodeNameType;
		strcpy(who->Name, Session.Handle);
		who->Player.House = Session.House;
		who->Player.Color = Session.ColorIdx;
		who->Player.CustomColor = Session.CustomColor;
		Session.Players.Add(who);

		JoinState = JOIN_CONFIRMED;
		Room.Enter(std::random_device{}() | 1u);

		NodeNameType * game = new NodeNameType;
		strcpy(game->Name, Session.Handle);
		game->Address = Session.GAddress;
		game->Game.IsOpen = true;
		game->Game.LastTime = TickCount;
		game->Game.Addon = Addon_Enabled(ADDON_FIRESTORM);
		Session.Games.Add(game);

		CurGame = Session.Games.Count() - 1;

		Net2_Show_Lobby(NET2_LOBBY_HOST);
	}
}


// The guests who reported that they cannot play the host's game, by name; see Net2SetAccept.
static std::set<std::string> CannotPlayNames;


std::vector<std::string> Net2_Unaccepted(void)
{
	std::vector<std::string> names;
	for (int index = 0; index < Session.Players.Count(); index++) {
		NodeNameType const * who = Session.Players[index];
		if (who->Player.Status == 0 && std::strcmp(who->Name, Session.GameName) != 0) {
			names.push_back(who->Name);
		}
	}
	return(names);
}


std::string Net2_Cannot_Play(void)
{
	for (std::string const & name : Net2_Unaccepted()) {
		if (CannotPlayNames.count(name) != 0) {
			return(name);
		}
	}
	return(std::string());
}


std::string Net2_Sides_Problem(void)
{
	std::vector<int> teams;
	for (int index = 0; index < Session.Players.Count(); index++) {
		if (!Net2Is_Watching(index)) {
			teams.push_back(Session.Players[index]->Player.Team);
		}
	}
	int const watching = Session.Players.Count() - static_cast<int>(teams.size());
	for (RoomComputerType const & computer : Room_Computers()) {
		teams.push_back(computer.Seat.Team);
	}
	return(Room_Sides_Problem(teams, watching));
}


bool Net2Can_Start(bool allow_unaccepted)
{
	Session.Write_MultiPlayer_Settings();

	// The map is set on the session when the host lobby opens, so the loaded scenario is named here.
	if (Session.ScenarioFileName[0] != '\0') {
		strcpy(Scen->ScenarioName, Session.ScenarioFileName);
	}

	bool ok = true;
	int const playing = Net2Playing_Count();
	if (!Net2_Away_Text().empty()) {
		ok = false;
	} else if (std::string const one_side = Net2_Sides_Problem(); !one_side.empty()) {
		PMessagePrintf(-1, "%s", one_side.c_str());
		ok = false;
	} else if (Session.Players.Count() == 1 && Session.Options.AIPlayers == 0) {
		PMessagePrintf(-1, Fetch_String(TXT_ONLY_ONE));
		ok = false;
	} else if (std::string const too_few = Lan_Lobby_Layout(true).People_Problem(playing); !too_few.empty()) {
		PMessagePrintf(-1, "%s", too_few.c_str());
		ok = false;
	} else {
		for (int i = 0; i < Session.Players.Count(); i++) {
			if (Session.Players[i]->Player.Status == 0 && (!allow_unaccepted || !Net2_Cannot_Play().empty())) {
				PMessagePrintf(-1, Fetch_String(TXT_ACCEPTFIRST));
				ok = false;
				break;
			}
		}
	}

	int const waypoints = RandomMapWaypointCount(Session.Options.ScenarioIndex);
	int const seats = Seat_Counts(waypoints, Session.ExtraSeats, Session.MaxPlayers, playing, false).Total;
	if (seats < playing + Session.Options.AIPlayers) {
		PMessagePrintf(-1, Fetch_String(TXT_SCENARIO_TOO_SMALL));
		ok = false;
	}

	return(ok);
}


// Whether this guest neither has the host's map nor can get it from the host. The answer is kept until the host names
// another map, since the search reads map files.
static bool Net2_Map_Is_Out_Of_Reach(void)
{
	static std::string asked;
	static bool out_of_reach = false;

	if (Session.Options.ScenarioDescription[0] == '\0') {
		return(false);
	}
	std::string const map = std::string(Session.ScenarioFileName) + "|" + Session.ScenarioDigest + "|"
		+ std::to_string(Session.ScenarioFileLength) + "|" + std::to_string(Session.ScenarioIsOfficial);
	if (map != asked) {
		asked = map;
		out_of_reach = !NetGlobal::Map_Can_Be_Sent(Session.ScenarioFileName, Session.ScenarioIsOfficial)
			&& !Find_Local_Scenario(Session.ScenarioFileName, Session.ScenarioFileLength, Session.ScenarioDigest, Session.ScenarioIsOfficial);
		DebugString("[Lobby] The host's map is %s%s\n", Session.ScenarioFileName, out_of_reach ? "; this machine does not have it and the host cannot send it" : "");
	}
	return(out_of_reach);
}


// The people in the host's room, as its last game options list them.
static std::vector<std::string> RoomNames;


void Net2_Take_Room_Names(std::vector<std::string> const & names)
{
	if (Net2LobbyPhase != NET2_LOBBY_GUEST) {
		return;
	}
	RoomNames = names;

	// A player the host dropped, or one whose sign-off was lost, is gone here too. As after a sign-off, everyone accepts again.
	bool removed = false;
	for (int index = Session.Players.Count() - 1; index > 0; index--) {
		NodeNameType const * const player = Session.Players[index];
		if (std::find(names.begin(), names.end(), player->Name) == names.end()) {
			DebugString("[Lobby] %s is no longer in the host's room.\n", player->Name);
			Say_Player_Left(*player);
			delete player;
			Session.Players.Delete_Index(index);
			Sound_Effect(Rule->PlayerLeft);
			removed = true;
		}
	}
	for (int index = 0; index < Session.Players.Count() && removed; index++) {
		Session.Players[index]->Player.Status = 0;
	}
}


// The people in the host's room that this machine has not heard from. A match needs a connection to each.
static std::string Unmet_Names(void)
{
	std::vector<std::string> unmet;
	for (std::string const & name : RoomNames) {
		bool met = false;
		for (int index = 0; index < Session.Players.Count(); index++) {
			met = met || (name == Session.Players[index]->Name && (!Session.Players[index]->Player.IsAway || Net2Is_Away(index)));
		}
		if (!met) {
			unmet.push_back(name);
		}
	}
	return(Force_Start_Names(unmet));
}


std::string Net2_Guest_Problem(void)
{
	if (Net2LobbyPhase != NET2_LOBBY_GUEST) {
		return(std::string());
	}
	if (WaitsForHost) {
		return("Waiting for " + std::string(Session.GameName) + " to come back from the match.");
	}
	std::string const unmet = Unmet_Names();
	if (!unmet.empty()) {
		return("No connection to " + unmet + " yet.");
	}
	if (!Lan_Lobby_Guest_Problem().empty()) {
		return(Lan_Lobby_Guest_Problem());
	}
	return(Net2_Map_Is_Out_Of_Reach() ? "You do not have this map, and the host cannot send it. Copy the map file from the host, or ask for another map." : "");
}


/// <summary>
/// A guest that has not accepted tells the host every two seconds whether it can play the host's game, so the host knows
/// before it forces a start whether this machine would refuse (accept status 2, see Net2SetAccept).
/// </summary>
static void Net2_Report_Playable(void)
{
	static std::chrono::steady_clock::time_point next_report;
	if (Net2LobbyPhase != NET2_LOBBY_GUEST || JoinState != JOIN_CONFIRMED || Session.Players.Count() == 0 || Session.Players[0]->Player.Status != 0) {
		return;
	}
	auto const now = std::chrono::steady_clock::now();
	if (now < next_report) {
		return;
	}
	next_report = now + std::chrono::seconds(2);
	SendPublicGameopts(Net2_Guest_Problem().empty() ? "A0" : "A2");
}


bool Net2_Service_Lobby(void)
{
	Ipx.Service();
	Sleep(0);
	Call_Back();
	Ipx.Service();
	Title_Screen_Restore();

	Main_Window_Pump_Events();

	Call_Back();
	if (_netresponse != UI_NET_NONE) {
		return(false);
	}

	if (Net2LobbyPhase != NET2_LOBBY_NONE) {
		Net2_Report_Playable();
		Ask_For_Room();
		Send_Join_Queries(false, false, false, false);
		Get_Join_Responses();
		if (Net2LobbyPhase == NET2_LOBBY_HOST) {
			PumpGameopts(false);
		}
		Net2ServiceGameList();
	}

	return(false);
}


static void Net2_Enter_Lobby(Net2LobbyPhaseType phase)
{
	switch (phase) {
		case NET2_LOBBY_GAME_LIST: {
			CurGame = 0;
			Net2IsGameListActive = 1;
			Session.Options.ScenarioDescription[0] = '\0';
			Session.ColorIdx = Session.PrefColor;
			Session.CustomColor = Session.PrefCustomColor;

			Clear_Vector(&Session.Games);
			Clear_Vector(&Session.Players);
			Clear_Vector(&Session.Chat);

			NodeNameType * who = new NodeNameType;
			strcpy(who->Name, Session.Handle);
			who->Chat.LastTime = 0;
			who->Chat.LastChance = 0;
			who->Chat.Color = Session.GPacket.PlayerInfo.Color;
			Session.Chat.Add(who);

			NodeNameType * game = new NodeNameType;
			strcpy(game->Name, "");
			game->Game.IsOpen = 0;
			game->Game.LastTime = 0;
			Session.Games.Add(game);

			Send_Join_Queries(true, false, true, true);
			break;
		}

		case NET2_LOBBY_HOST:
			VerNum.Init_Clipping();

			srand(NonCriticalRandomNumber(1, 0x7FFF));
			Seed = rand();

			Restore_Lan_Map();
			AUTOTEST_LOG("lan host map %s\n", Session.ScenarioFileName);
			Update_Network_Dialog_Preview();

			if (Session.Players.Count() > 0) {
				Session.Players[0]->Player.House = Session.House;
			}
			PumpGameopts(1, 0);
			Net2Host_Take_Color(Session.ColorIdx, Session.CustomColor);
			break;

		case NET2_LOBBY_GUEST: {
			RoomNames.clear();
			int self = -1;
			for (int index = 0; index < Session.Players.Count(); index++) {
				if (strcmp(Session.Players[index]->Name, Session.Handle) == 0) {
					self = index;
				}
			}
			if (self != -1) {
				Session.Players[self]->Player.Status = 0;
			}

			Session.Options.ScenarioDescription[0] = '\0';
			break;
		}

		default:
			break;
	}
}


// A guest's seats past the map's starts are the host's, so they end with the room.
static void Forget_Host_Seats(void)
{
	if (Net2LobbyPhase == NET2_LOBBY_GUEST) {
		Session.ExtraSeats = 0;
	}
}


void Net2_Show_Lobby(Net2LobbyPhaseType phase)
{
	Forget_Host_Seats();
	Net2_Clear_Chat_Log();
	if (phase == NET2_LOBBY_HOST || phase == NET2_LOBBY_GUEST) {
		Lan_Network_Options = NetTiming::HostNetworkOptions();
		Lan_Spectators_Host = true;
		Lan_Spectators_Guest = true;
		Watch_Live_Allow(false);
	}

	Net2LobbyPhase = phase;
	Net2_Enter_Lobby(phase);
	if (phase == NET2_LOBBY_HOST || phase == NET2_LOBBY_GUEST) {
		Lan_Lobby_Forget_Guest();
	}
	if (phase == NET2_LOBBY_HOST) {
		Lan_Lobby_Settle_Host(true);
	}
}


void Net2_Close_Lobby(void)
{
	Forget_Host_Seats();
	Net2LobbyPhase = NET2_LOBBY_NONE;
}


bool Net2Callback(void)
{
	Call_Back();
	Get_Join_Responses();
	return(false);
}


/***********************************************************************************************
 * Init_Network -- initializes network stuff                                                   *
 *                                                                                             *
 * INPUT:                                                                                      *
 *      none.                                                                                  *
 *                                                                                             *
 * OUTPUT:                                                                                     *
 *      true = Initialization OK, false = error                                                *
 *                                                                                             *
 * WARNINGS:                                                                                   *
 *      none.                                                                                  *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   02/14/1995 BR : Created.                                                                  *
 *=============================================================================================*/
bool Net2Init_Network (void)
{
	assert ( PacketTransport != NULL );

	//------------------------------------------------------------------------
	// This call allocates all necessary queue buffers and commands the
	// transport to start listening on the Global Channel.
	//------------------------------------------------------------------------
	return(Ipx.Init() != 0);

}	/* end of Init_Network */


/// <summary>Says in the room's chat that a player is gone.</summary>
static void Say_Player_Left(NodeNameType const & player)
{
	PMessagePrintf(ColorSystem, "%s left the room.", player.Name);
}


/// <summary>Takes a player out of the room this machine hosts, and has the others accept again.</summary>
static void Host_Remove_Player(int index)
{
	delete Session.Players[index];
	Session.Players.Delete_Index(index);
	Sound_Effect(Rule->PlayerLeft);
	for (int other = 1; other < Session.Players.Count(); other++) {
		Session.Players[other]->Player.Status = 0;
	}
	PumpGameopts(1, 0);
}


static void Leave_Lost_Host(char const * why)
{
	WaitsForHost = false;
	JoinState = JOIN_REJECTED;
	UI_Network_Message_Box(why, UI_NETWORK_MESSAGE_OK, Net2Callback);
	_netresponse = UI_NET_CANCEL;
}


/// <summary>
/// Notices the machine that went away without a sign-off, as one that crashed or lost its network does. A guest asks for the
/// players and the game about once a second and the host answers, so a silence of LOST_TIME is a machine that is gone. The host
/// drops such a guest, and a guest leaves the room of such a host.
/// </summary>
static void Drop_Silent_Players(void)
{
	constexpr unsigned int LOST_TIME = 20 * TIMER_SECOND;
	// A machine can be busy for a while between a match and its room.
	constexpr unsigned int AWAY_TIME = 40 * TIMER_SECOND;
	static unsigned int last_pass = 0;

	// After a pause of our own, such as a map being made, nobody could be heard.
	unsigned int const now = TickCount;
	bool const paused = now - last_pass > 2 * TIMER_SECOND;
	last_pass = now;

	if (Net2LobbyPhase == NET2_LOBBY_HOST && !Net2GameStarted) {
		for (int index = Session.Players.Count() - 1; index > 0; index--) {
			NodeNameType & player = *Session.Players[index];
			if (paused || player.Player.LastTime == 0) {
				player.Player.LastTime = now;
			} else if (player.Player.IsAway && now - player.Player.LastTime > AWAY_TIME) {
				DebugString("[Lobby] %s has not been heard from since the match; the seat is open.\n", player.Name);
				PMessagePrintf(ColorSystem, "%s did not come back from the match.", player.Name);
				Host_Remove_Player(index);
			} else if (!player.Player.IsAway && now - player.Player.LastTime > LOST_TIME) {
				DebugString("[Lobby] %s has not been heard from and is dropped.\n", player.Name);
				PMessagePrintf(ColorSystem, "%s lost the connection.", player.Name);
				Net2Kick(std::string(player.Name).c_str());
			}
		}
	}

	if (Net2LobbyPhase == NET2_LOBBY_GUEST && (JoinState == JOIN_CONFIRMED || WaitsForHost) && NetSemantic::Index_Is_Valid(CurGame, Session.Games.Count())) {
		NodeNameType & game = *Session.Games[CurGame];
		if (paused) {
			game.Game.LastTime = now;
		} else if (WaitsForHost && Room.Is_Host_Gone()) {
			DebugString("[Lobby] The host left the room; leaving it too.\n");
			Leave_Lost_Host("The host closed the room.");
		} else if (now - game.Game.LastTime > (WaitsForHost ? AWAY_TIME : LOST_TIME)) {
			DebugString("[Lobby] The host has not been heard from; leaving its room.\n");
			Leave_Lost_Host("The connection to the host was lost.");
		}
	}
}


/// <summary>
/// Ages out the games and chatters that have gone quiet.
/// This routine is called regularly while the lobby is up. A host that has stopped
/// advertising has its game dropped from the list, and a silent chatter is prodded once
/// before it too is forgotten.
/// </summary>
void Net2ServiceGameList(void)
{
	int i;

	Drop_Silent_Players();

	for (i = 1; i < Session.Games.Count(); i++) {
		if (strcmp(Session.Games[i]->Name, Session.GameName) != 0) {
			if (TickCount - Session.Games[i]->Game.LastTime > 5 * TIMER_SECOND) {
				DebugString("Game '%s' has timed out\n", Session.Games[i]->Name);
				delete Session.Games[i];
				Session.Games.Delete(Session.Games[i]);

						if (i <= CurGame) {
									Send_Join_Queries(0, 1, 0, 0);
				}
			}
		}
	}

	for (i = 1; i < Session.Chat.Count(); i++) {
		if (Session.Chat[i]->Chat.LastTime == 0) {
			Session.Chat[i]->Chat.LastTime = TickCount;
		}
		if (TickCount - Session.Chat[i]->Chat.LastTime > 6 * TIMER_SECOND) {
			delete Session.Chat[i];
			Session.Chat.Delete(Session.Chat[i]);
				} else if (TickCount - Session.Chat[i]->Chat.LastTime > 5 * TIMER_SECOND &&
			Session.Chat[i]->Chat.LastChance == 0) {
			GlobalPacketType packet;
			memset (&packet, 0, sizeof(GlobalPacketType));
			strcpy(packet.Name, Session.Handle);
			packet.Command = NET_CHAT_REQUEST;
			Ipx.Send_Global_Message (&packet, sizeof(GlobalPacketType), 0, &(Session.Chat[i]->Address));
			Call_Back();
			Session.Chat[i]->Chat.LastChance = 1;
		}
	}
}


/// <summary>
/// Encodes the current game options into a text string.
/// This routine builds the blob the host broadcasts to the guests, so that every machine
/// agrees on the rules, the scenario, and who is playing what.
/// </summary>
/// <param name="out">Buffer to build the encoded option string within.</param>
/// <returns>The players that found no room in the buffer, as a second option string, or an empty string.</returns>
std::string Net2EncodeGameopt(char *out, int size)
{
	// A comma in the map's name would split its field and shift every field after it, so the name is escaped.
	std::string const description = GameoptRules::Escape_Description(Session.Options.ScenarioDescription);
	std::string const digest_field = GameoptRules::Digest_Field(Session.ScenarioDigest);

	int length = snprintf(out, size, "%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,"
		"%s,%d,%d,%s,%s:",
		Session.Options.UnitCount,
		BuildLevel,
		Session.Options.Credits,
		Session.Options.FogOfWar,
		Session.Options.BridgeDestruction,
		Session.Options.Goodies,
		Session.Options.MCVRedeploy,
		Session.Options.AlliesAllowed,
		Session.Options.HarvTruce,
		Session.Options.Bases,
		Session.Options.CTF,
		Seed,
		Options.GameSpeed,
		Session.Options.AIPlayers,
		Session.Options.AIDifficulty,
		Session.Options.ShortGame,
		Session.Options.CrapEngineers,
		Session.Options.GameSpeed,
		Session.Options.SWAllowed,
		Session.Options.BuildOffAlly,
		description.c_str(),
		Session.ScenarioIsOfficial,
		Session.ScenarioFileLength,
		Session.ScenarioFileName,
		digest_field.c_str());
	if (length < 0 || length >= size) {
		DebugString("Game options do not fit the packet\n");
		return(std::string());
	}

	std::vector<std::string> rows;

	for (int i = 0; i < Session.Players.Count(); i++) {
		char colortext[32];
		Player_Color_Text(colortext, sizeof(colortext), Session.Players[i]->Player.Color, Session.Players[i]->Player.CustomColor);
		rows.push_back(std::string(Session.Players[i]->Name) + ","
				+ std::to_string(Session.Players[i]->Player.IsObserver ? LOBBY_SPECTATOR_SIDE : Session.Players[i]->Player.House) + "," + colortext + ","
				+ std::to_string(Session.Players[i]->Player.Team) + "," + std::to_string(Session.Players[i]->Player.SpawnChoice) + ",");
	}

	GameoptRules::RosterText const roster = GameoptRules::Split_Roster(rows, size - length - 1, size - 1);
	strcpy(out + length, roster.First.c_str());
	return(roster.More);
}


/// <summary>
/// Sets the accept status of a player.
/// The player list is redisplayed afterwards, so that the ready markers beside the names
/// keep up with what the other machines have reported.
/// </summary>
/// <param name="who">The name of the player to adjust. NULL means this machine's own
/// player.</param>
/// <param name="status">The accept status to record against the player.</param>
void Net2SetAccept(char * who, int status)
{
	if (who == NULL) {
		who = Session.Handle;
	}

	int offset = -1;

	for (int i = 0; i < Session.Players.Count(); i++) {
		if (strcmp(Session.Players[i]->Name, who) == 0) {
			offset = i;
		}
	}

	if (offset != -1) {
		Session.Players[offset]->Player.Status = status == 2 ? 0 : status;
		if (status == 2) {
			CannotPlayNames.insert(who);
		} else {
			CannotPlayNames.erase(who);
		}
	}
}


/// <summary>
/// Fetches the accept status of a player.
/// </summary>
/// <param name="who">The name of the player to examine. NULL means this machine's own
/// player.</param>
/// <returns>Returns with the player's accept status, or -1 if no such player is in the
/// game.</returns>
int Net2GetAccept(char * who)
{
	if (who == NULL) {
		who = Session.Handle;
	}

	int offset = -1;

	for (int i = 0; i < Session.Players.Count(); i++) {
		if (strcmp(Session.Players[i]->Name, who) == 0) {
			offset = i;
		}
	}

	if (offset != -1) {
		return (Session.Players[offset]->Player.Status);
	}
	return (-1);
}


/// <summary>
/// Sets the house and color of a player in the game.
/// This routine is called as the option packets arrive from the other machines. The
/// player list is redisplayed, and when it is this machine's own entry that changed, the
/// color combo box is nudged along to agree with it.
/// </summary>
/// <param name="who">The name of the player to adjust.</param>
/// <returns>Returns with TRUE if the player's house, team or start actually changed.</returns>
int Net2SetHouseAndColor(char *who, int house, int color, unsigned int custom, int team, int start)
{
	int offset = -1;
	int retval = 0;

	for (int i = 0; i < Session.Players.Count(); i++) {
		if (strcmp(Session.Players[i]->Name, who) == 0) {
			offset = i;
		}
	}

	bool const watching = house == LOBBY_SPECTATOR_SIDE;
	if (offset != -1) {
		if (watching != Session.Players[offset]->Player.IsObserver || (!watching && Session.Players[offset]->Player.House != house)) {
			retval = TRUE;
		}

		// A spectator keeps the country it had; the row names none.
		Session.Players[offset]->Player.IsObserver = watching;
		if (!watching) {
			Session.Players[offset]->Player.House = house;
		}
		Session.Players[offset]->Player.Color = color;
		Session.Players[offset]->Player.CustomColor = custom;
		if (Session.Players[offset]->Player.Team != team || Session.Players[offset]->Player.SpawnChoice != start) {
			retval = TRUE;
		}
		Session.Players[offset]->Player.Team = team;
		Session.Players[offset]->Player.SpawnChoice = start;
		}

	if (offset == 0) {
		Session.Set_Local_Look(watching ? Session.House : house, color, custom);
	}

	return(retval);
}


/***********************************************************************************************
 * Remote_Connect -- handles connecting this user to others                                    *
 *                                                                                             *
 * INPUT:                                                                                      *
 *      none.                                                                                  *
 *                                                                                             *
 * OUTPUT:                                                                                     *
 *      true = connections established; false = not                                            *
 *                                                                                             *
 * WARNINGS:                                                                                   *
 *      none.                                                                                  *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   02/14/1995 BR : Created.                                                                  *
 *=============================================================================================*/
bool Net2Remote_Connect(void)
{
	UTF8::Copy(Session.Handle, sizeof(Session.Handle), GameoptRules::Player_Name(Session.Handle).c_str());
	RulesID = RulesClass::Get_Rule_Unique_ID();
	RulesClass::Load_Art_INI();
	ArtID = RulesClass::Get_Art_Unique_ID();
	AIID = RulesClass::Get_AI_Unique_ID();

	//------------------------------------------------------------------------
	//	Init network timing parameters; these values should work for both a
	// "real" network, and a simulated modem network (ie Kali)
	//------------------------------------------------------------------------
	Ipx.Set_Timing (TIMER_SECOND / 2,    // retry 2 times per second
					-1,                  // ignore max retries
					10 * TIMER_SECOND);  // give up after 10 seconds


	//------------------------------------------------------------------------
	// The game is now "open" for joining.  Close it as soon as we exit this
	// routine.
	//------------------------------------------------------------------------
	Session.NetOpen = true;

	//------------------------------------------------------------------------
	// Save the original value of the NetStealth flag, so we can turn stealth
	//	off for now (during this portion of the dialogs, we must show ourselves)
	//------------------------------------------------------------------------
	Session.NetStealth = false;

	//------------------------------------------------------------------------
	// Init my game name to 0-length, since I haven't joined any game yet.
	//------------------------------------------------------------------------
	Session.GameName[0] = '\0';

	Net2GameStarted = false;

	Net2_Show_Lobby(NET2_LOBBY_GAME_LIST);

	_netresponse = UI_NET_NONE;
	CurGame = 0;
	JoinState = JOIN_NOTHING;
	Net2IsGameListActive = true;
	WaitsForHost = false;

	if (Room.Has_Match()) {
		Return_To_Room();
	}

	while (true) {
		UINetChoice choice = UI_Net_Lobby_Run();

		UINetChoice const answer = (choice != UI_NET_NONE) ? choice : _netresponse;
		_netresponse = UI_NET_NONE;

		if (answer == UI_NET_CANCEL) {
			Session.Write_MultiPlayer_Settings();
			if (Net2LobbyPhase == NET2_LOBBY_GAME_LIST) {
				if (JoinState > JOIN_NOTHING) {
					Unjoin_Game(CurGame);
					Ipx.Service();
				}
				Net2_Close_Lobby();
				Clear_Vector(&Session.Players);
				Clear_Vector(&Session.Games);
				Clear_Vector(&Session.Chat);
				Session.NetOpen = false;
				Ipx.Service();
				return(false);
			}

			Leave_Room();
			if (Net2LobbyPhase == NET2_LOBBY_HOST) {
				Lan_Lobby_Give_Back_Computers();
				Unjoin_Game(CurGame);
				JoinState = JOIN_NOTHING;
				delete MultiplayerMapPreview;
				MultiplayerMapPreview = NULL;
				Net2_Show_Lobby(NET2_LOBBY_GAME_LIST);
				Send_Join_Queries(false, false, true, false);
			}

			if (Net2LobbyPhase == NET2_LOBBY_GUEST) {
				if (JoinState == JOIN_CONFIRMED) {
					Unjoin_Game(CurGame);
					JoinState = JOIN_NOTHING;
				} else {
					GlobalPacketType gpacket;
					memset(&gpacket, 0, sizeof(gpacket));
					gpacket.Command = NET_SIGN_OFF;
					strcpy(gpacket.Name, Session.Handle);
					for (int i = 1; i < Session.Chat.Count(); i++) {
						Ipx.Send_Global_Message(&gpacket, sizeof(gpacket), 1, &Session.Chat[i]->Address);
						Call_Back();
					}

					Ipx.Send_Global_Message(&gpacket, sizeof(gpacket), 0, 0);
				}

				CDTimerClass<SystemTimerClass> timeout = TIMER_SECOND * 10;
				while (Ipx.Global_Num_Send() > 0) {
					if (Ipx.Service() == 0) {
						break;
					}
					if (timeout == 0) {
						break;
					}
					Call_Back();
				}

				Session.GameName[0] = '\0';
				JoinState = JOIN_NOTHING;
				Net2_Close_Lobby();
				CurGame = 0;
				Clear_Vector(&Session.Players);
				Net2_Show_Lobby(NET2_LOBBY_GAME_LIST);
			}
		}

		if (answer == UI_NET_STARTED && Net2LobbyPhase == NET2_LOBBY_GUEST) {
			Net2_Close_Lobby();
			Kept.Preview = MultiplayerMapPreview;
			MultiplayerMapPreview = NULL;

			Net2_Set_Start_Timing();
			Lan_Lobby_Commit(false);
			Net2_Apply_Teams();

			break;
		}

		if (answer == UI_NET_GO) {
			Net2GameStarted = 1;

			// The global channel keeps no order: a text that is sent again after a loss can arrive after one that was sent later.
			// So every text from before the start reaches the guests first, then the settings of the match, and then the start
			// order, after which a guest ignores options.
			Wait_For_Global_Sends();
			PumpGameopts(true, true);
			Wait_For_Global_Sends();

			if (MultiplayerMapPreview != NULL) {
				delete MultiplayerMapPreview;
				MultiplayerMapPreview = NULL;
			}

			Keep_Room();
			Net2_Set_Start_Timing();
			Lan_Lobby_Commit(true);
			Net2_Apply_Teams();

			Ipx.Set_Timing(std::max<unsigned>(TIMER_SECOND / 2, (unsigned int)Ipx.Global_Response_Time() + 2), (unsigned int)-1, 10 * TIMER_SECOND);

			GlobalPacketType gpacket;
			memset(&gpacket, 0, sizeof(gpacket));
			gpacket.Command = NET_GO;
			gpacket.ResponseTime.OneWay = Session.MaxAhead;
			gpacket.ResponseTime.Options = NetTiming::Pack_Host_Options(Lan_Network_Options);
			gpacket.ResponseTime.AutosaveFrames = AutosaveClass::Match_Interval(Options.AutoSaveMinutes, NetTiming::Game_Speed_Frame_Rate(Session.Options.GameSpeed));
			gpacket.ResponseTime.RoomID = Room.ID();
			Set_Match_Autosave(gpacket.ResponseTime.AutosaveFrames);
			for (int i = 1; i < Session.Players.Count(); i++) {
				Ipx.Send_Global_Message(&gpacket, sizeof(gpacket), 1, &(Session.Players[i]->Address));
			}

			int responses[MAX_NETWORK_PLAYERS];
			memset(responses, 0, sizeof(responses));
			int num_responses = 0;
			bool send_scenario = false;
			DebugString("About to wait for 'GO' response.\n");
			CDTimerClass<SystemTimerClass> response_timer;    // timeout timer for waiting for responses
			response_timer = TIMER_SECOND * 10;               // Wait for 10 seconds. If we dont hear by then assume someone crashed

			do {
				Call_Back();
				int retcode = Ipx.Get_Global_Message(&Session.GPacket, sizeof(Session.GPacket), &Session.GPacketlen, &Session.GAddress, &Session.GProductID);
				if (retcode && Session.GProductID == IPXGlobalConnClass::COMMAND_AND_CONQUER2) {
					for (int i = 1; i < Session.Players.Count() && i < MAX_NETWORK_PLAYERS; i++) {
						if (Session.Players[i]->Address == Session.GAddress) {
							if (!responses[i]) {
								if (Session.GPacket.Command == NET_REQ_SCENARIO) {
									DebugString("Received REQ_SCENARIO packet.\n");
									responses[i] = Session.GPacket.Command;
									send_scenario = true;
									num_responses++;
								}
								if (Session.GPacket.Command == NET_READY_TO_GO) {
									DebugString("Received READY_TO_GO packet.\n");
									responses[i] = Session.GPacket.Command;
									num_responses++;
								}
								if (Session.GPacket.Command == NET_SIGN_OFF) {
									// A guest that cannot play the match leaves; the others are told which one.
									DebugString("Received SIGN_OFF packet.\n");
									responses[i] = Session.GPacket.Command;
									num_responses++;
									PMessagePrintf(ColorSystem, "%s could not start the match and left it.", Session.Players[i]->Name);
									Room.Hear(Room.ID(), Session.Players[i]->Name, LanReturn::Word::LEFT);
								}
							}
						}
					}
				}
			} while (num_responses < Session.Players.Count() - 1 && response_timer);

			if (send_scenario) {
				memset(Session.ScenarioRequests, 0, sizeof(Session.ScenarioRequests));
				Session.RequestCount = 0;
				for (int i = 1; i < Session.Players.Count() && i < MAX_NETWORK_PLAYERS; i++) {
					if (responses[i] == NET_REQ_SCENARIO) {
						Session.ScenarioRequests[Session.RequestCount++] = i;
					}
				}
				if (Session.ScenarioFileName[0] != '\0') {
					strcpy(Scen->ScenarioName, Session.ScenarioFileName);
				}
				Send_Remote_File(Scen->ScenarioName, false, true);
			}

			Ipx.Set_Timing(std::max<unsigned>(Ipx.Global_Response_Time() + 2, TIMER_SECOND / 2), (unsigned int)-1, std::max<unsigned>(2 * TIMER_SECOND, Ipx.Global_Response_Time() * 8));

			Hide_Mouse();
			Draw_Menu_Background();
			Show_Mouse();
			Net2_Close_Lobby();
			break;
		}
	}

	Session.NetOpen = false;
	Session.Write_MultiPlayer_Settings();
	return(true);

} /* end of Remote_Connect */


/***************************************************************************
 * Request_To_Join -- Sends a JOIN request packet to game owner            *
 *                                                                         *
 * Regardless of the return code, the Join Dialog will need to be redrawn  *
 * after calling this routine.                                             *
 *                                                                         *
 * INPUT:                                                                  *
 *      playername      player's name                                      *
 *      join_index      index of game we're joining                        *
 *      house            requested house                                   *
 *      color            requested color                                   *
 *                                                                         *
 * OUTPUT:                                                                 *
 *      1 = Packet sent, 0 = wasn't                                        *
 *                                                                         *
 * WARNINGS:                                                               *
 *      none.                                                              *
 *                                                                         *
 * HISTORY:                                                                *
 *=========================================================================*/
static int Request_To_Join(int join_index)
{
	//------------------------------------------------------------------------
	// Validate join_index
	//------------------------------------------------------------------------
	if (CurGame < 1) {
		PMessagePrintf(ColorSystem, Fetch_String(TXT_MUST_SELECT_GAME));
		Sound_Effect(Rule->SystemError);
		return(false);
	}
	if ( (Session.Games.Count()<=1) || CurGame > Session.Games.Count()) {
		PMessagePrintf(ColorSystem, Fetch_String(TXT_NOTHING_TO_JOIN));
		Sound_Effect(Rule->SystemError);
		return(false);
	}

	//------------------------------------------------------------------------
	// Force user to enter a name
	//------------------------------------------------------------------------
	if (strlen(Session.Handle)==0) {
		PMessagePrintf(ColorSystem, Fetch_String(TXT_NAME_ERROR));
		Sound_Effect(Rule->SystemError);
		return(false);
	}

	//------------------------------------------------------------------------
	// The game must be open
	//------------------------------------------------------------------------
	if (!Session.Games[CurGame]->Game.IsOpen) {
		PMessagePrintf(ColorSystem, Fetch_String(TXT_GAME_IS_CLOSED));
		Sound_Effect(Rule->SystemError);
		return(false);
	}

	if (Session.Games[CurGame]->Game.Addon == ADDON_FIRESTORM && Addon_Enabled(ADDON_FIRESTORM) == false) {
		if (Addon_Installed(ADDON_FIRESTORM) != true) {
			PMessagePrintf(ColorSystem, Fetch_String(TXT_FIRESTORM_REQUIRED));
			Sound_Effect(Rule->SystemError);
			return(false);
		} else {
			PMessagePrintf(ColorSystem, Fetch_String(TXT_FIRESTORM_MUST_ENABLE));
			Sound_Effect(Rule->SystemError);
			return(false);
		}
	}

	if (Session.Games[CurGame]->Game.Addon == ADDON_BASE_GAME && Addon_Enabled(ADDON_FIRESTORM) == true) {
		PMessagePrintf(ColorSystem, Fetch_String(TXT_FIRESTORM_NO_JOIN_TS));
		Sound_Effect(Rule->SystemError);
		return(false);
	}

	//------------------------------------------------------------------------
	// Send packet to game's owner
	//------------------------------------------------------------------------
	memset (&Session.GPacket, 0, sizeof(GlobalPacketType));

	Session.GPacket.Command = NET_QUERY_JOIN;
	strcpy (Session.GPacket.Name, Session.Handle);
	Session.GPacket.PlayerInfo.House = Session.House;
	Session.GPacket.PlayerInfo.Color = Session.ColorIdx;
	Session.GPacket.PlayerInfo.CustomColor = Session.CustomColor;
	Session.GPacket.PlayerInfo.MinVersion = VerNum.Min_Version();
	Session.GPacket.PlayerInfo.MaxVersion = VerNum.Max_Version();
	Session.GPacket.PlayerInfo.CheatCheck = RulesID;
	Session.GPacket.PlayerInfo.ArtCheatCheck = ArtID;
	Session.GPacket.PlayerInfo.AICheatCheck = AIID;
	Session.GPacket.PlayerInfo.BuildNumber = Build_Number();
	Put_Packet_Build(Session.GPacket.PlayerInfo.Build);
	Put_Packet_Mod_Signature(Session.GPacket.PlayerInfo.Mods, Local_Mod_Signature());

	DebugString("RulesID = %lX\n", RulesID);
	DebugString("ArtID = %lX\n", ArtID);
	DebugString("AIID = %lX\n", AIID);
	DebugString("Build = %s\n", Running_Build().Id.c_str());
	DebugString("RuleINI ID = %lX\n", RuleINI->Get_Unique_ID());
	DebugString("FSRuleINI = %lX\n", FSRuleINI.Get_Unique_ID());
	DebugString("MPRuleINI = %lX\n", MPRuleINI.Get_Unique_ID());
	DebugString("FSMPRuleINI = %lX\n", FSMPRuleINI.Get_Unique_ID());

	Lobby_Host_Address = Session.Games[CurGame]->Address;
	Lobby_Host_Known = true;
	Ipx.Send_Global_Message(&Session.GPacket, sizeof(GlobalPacketType), 1, &(Session.Games[CurGame]->Address));

	return(true);

} /* end of Request_To_Join */


/***************************************************************************
 * Unjoin_Game -- Cancels joining a game                                   *
 *                                                                         *
 * INPUT:                                                                  *
 *      namebuf         current player name                                *
 *      joinstate      current join state                                  *
 *      gamelist         ListBox of game names                             *
 *      playerlist      ListBox of player names                            *
 *      game_index      index in 'gamelist' of game we're leaving          *
 *      goto_lobby      true = we're going to the lobby                    *
 *      msg_x            message system x-coord                            *
 *      msg_y            message system y-coord                            *
 *      msg_h            message system char height                        *
 *      send_x         message system send x-coord                         *
 *      send_y         message system send y-coord                         *
 *      msg_len         message system max msg length                      *
 *                                                                         *
 * OUTPUT:                                                                 *
 *                                                                         *
 * WARNINGS:                                                               *
 *                                                                         *
 * HISTORY:                                                                *
 *   12/12/1995 BRR : Created.                                             *
 *=========================================================================*/
static void Unjoin_Game(int game_index)
{
	int i;
	GlobalPacketType packet;

	//------------------------------------------------------------------------
	// Fill in a SIGN_OFF packet
	//------------------------------------------------------------------------
	memset (&packet, 0, sizeof(GlobalPacketType));
	packet.Command = NET_SIGN_OFF;
	strcpy(packet.Name,Session.Handle);

	//------------------------------------------------------------------------
	// If we're joined to a game, make extra sure the other players in
	//	that game know I'm exiting; send my SIGN_OFF as an ack-required
	// packet.  Don't send this to myself (index 0).
	//------------------------------------------------------------------------
	for (i = 1; i < Session.Players.Count(); i++) {
		Ipx.Send_Global_Message (&packet, sizeof(packet), 1,
			&(Session.Players[i]->Address));
		Call_Back();
	}

	if (JoinState == JOIN_WAIT_CONFIRM || JoinState == JOIN_CONFIRMED) {
		if (!Session.Games[game_index]->Address.Is_Broadcast()) {
			Ipx.Send_Global_Message (&packet, sizeof(packet), 1,
				&(Session.Games[game_index]->Address));
		}
	}
#if 0
	//------------------------------------------------------------------------
	// Re-init the message system to its new larger size
	//------------------------------------------------------------------------
	Session.Messages.Init (msg_x + 1, msg_y + 1, 14,
		msg_len, msg_h, send_x + 1, send_y + 1, 1,
		20, msg_len - 5);
	Session.Messages.Add_Edit((Session.ColorIdx == PCOLOR_DIALOG_BLUE) ?
											PCOLOR_REALLY_BLUE : Session.ColorIdx,
											TPF_TEXT, NULL, '_');
#endif

	Ipx.Send_Global_Message (&packet, sizeof(packet), 0,NULL);

	//------------------------------------------------------------------------
	// Remove myself from the player list, and reset my game name
	//------------------------------------------------------------------------
	Clear_Vector (&Session.Players);

	Session.GameName[0] = 0;

#if 0
	//------------------------------------------------------------------------
	// Highlight "Lobby" on the Game list, Announce I'm ready to chat
	//------------------------------------------------------------------------
	if (goto_lobby) {
		gamelist->Set_Selected_Index(0);
		Send_Join_Queries (game_index, joinstate, 0, 0, 1, namebuf);
	}
#endif
}	// end of Unjoin_Game


/***********************************************************************************************
 * Send_Join_Queries -- sends queries for the Join Dialog                                      *
 *                                                                                             *
 * This routine [re]sends the queries related to the Join Dialog:                              *
 * - NET_QUERY_GAME                                                                            *
 * - NET_QUERY_PLAYER for the game currently selected (if there is one)                        *
 *                                                                                             *
 * The queries are "staggered" in time so they aren't all sent at once; otherwise, we'd        *
 * be inundated with reply packets & we'd miss some (even though the replies will require      *
 * ACK's).                                                                                     *
 *                                                                                             *
 * INPUT:                                                                                      *
 *      curgame      index of currently-selected game; -1 = none                               *
 *      joinstate   our current joinstate                                                      *
 *      gamenow      if 1, will immediately send the game query                                *
 *      playernow   if 1, will immediately send the player query for currently-selected game   *
 *      chatnow      if 1, will immediately send the chat announcement                         *
 *      myname      user's name                                                                *
 *      init         initialize the timers                                                     *
 *                                                                                             *
 * OUTPUT:                                                                                     *
 *      none.                                                                                  *
 *                                                                                             *
 * WARNINGS:                                                                                   *
 *      none.                                                                                  *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   02/14/1995 BR : Created.                                                                  *
 *   04/15/1995 BRR : Created.                                                                 *
 *=============================================================================================*/
static void Send_Join_Queries(int gamenow, int playernow, int chatnow, int init)
{
	GlobalPacketType packet = {};

	//........................................................................
	// These values control the timeouts for sending various types of packets;
	// they're designed such that they'll rarely occur simultaneously.
	//........................................................................
	enum {
		GAME_QUERY_TIME = 2 * TIMER_SECOND,
		PLAYER_QUERY_TIME = 35,
		CHAT_ANNOUNCE_TIME = 83,
	};
	static CDTimerClass<SystemTimerClass> game_timer;   // time between NET_QUERY_GAME's
	static CDTimerClass<SystemTimerClass> player_timer; // time between NET_QUERY_PLAYERS's
	static CDTimerClass<SystemTimerClass> chat_timer;   // time between NET_CHAT_ANNOUNCE's


	//------------------------------------------------------------------------
	// Initialize timers
	//------------------------------------------------------------------------
	if (init) {
		game_timer = GAME_QUERY_TIME;
		player_timer = PLAYER_QUERY_TIME;
		chat_timer = CHAT_ANNOUNCE_TIME;
	}

	//------------------------------------------------------------------------
	// Send the game-name query if the time has expired, or we're told to do
	// it right now
	//------------------------------------------------------------------------
	if (!game_timer || gamenow) {

		game_timer = GAME_QUERY_TIME;
		if ((Net2LobbyPhase != NET2_LOBBY_HOST) || gamenow) {
			memset (&packet, 0, sizeof(GlobalPacketType));

			packet.Command = NET_QUERY_GAME;

			strcpy (packet.Name, Session.Handle);

			Ipx.Send_Global_Message (&packet,
				sizeof(GlobalPacketType), 0, NULL);
		}
	}

	//------------------------------------------------------------------------
	// Send the player query for the game currently clicked on, if the time has
	// expired and there is a currently-selected game, or we're told to do it
	// right now
	//------------------------------------------------------------------------
	// The selected game can be the one just taken off the end of the list.
	if (NetSemantic::Index_Is_Valid(CurGame, Session.Games.Count()) && ((CurGame > 0 && !player_timer) || playernow)) {

		player_timer = PLAYER_QUERY_TIME;

		memset (&packet, 0, sizeof(GlobalPacketType));

		packet.Command = NET_QUERY_PLAYER;
		strcpy (packet.Name, Session.Games[CurGame]->Name);

		Ipx.Send_Global_Message (&packet,
			sizeof(GlobalPacketType), 0, NULL);
	}

	//------------------------------------------------------------------------
	// Send the chat announcement
	//------------------------------------------------------------------------
	if ((!chat_timer && JoinState<JOIN_CONFIRMED && !WaitsForHost) || chatnow) {

		chat_timer = CHAT_ANNOUNCE_TIME;

		memset (&packet, 0, sizeof(GlobalPacketType));

		packet.Command = NET_CHAT_ANNOUNCE;
		strcpy (packet.Name, Session.Handle);
		packet.Chat.ID = Session.UniqueID;
		packet.Chat.Color = Session.ColorIdx;

		Ipx.Send_Global_Message (&packet,
			sizeof(GlobalPacketType), 0, NULL);
	}

}	/* end of Send_Join_Queries */


// The name other machines list this machine's game under. A game goes by its host's name, but once the host has left the running
// match it needs that name to host again, so the match then goes by the first player still in it.
static char const * Answered_Game_Name(void)
{
	if (Session.NetOpen || !ScenarioActive || Session.Players.Count() == 0) {
		return(Session.GameName);
	}
	NodeNameType const * first = Session.Players[0];
	for (int index = 0; index < Session.Players.Count(); index++) {
		NodeNameType const * const player = Session.Players[index];
		if (strcmp(player->Name, Session.GameName) == 0) {
			return(Session.GameName);
		}
		if (player->Player.ID < first->Player.ID) {
			first = player;
		}
	}
	return(first->Name);
}


/***********************************************************************************************
 * Process_Global_Packet -- responds to remote queries                                         *
 *                                                                                             *
 * The only commands from other systems this routine responds to are NET_QUERY_GAME            *
 * and NET_QUERY_PLAYER.  The other commands are too context-specific to be able               *
 * to handle here, such as joining the game or signing off; but this routine handles           *
 * the majority of the program's needs.                                                        *
 *                                                                                             *
 * INPUT:                                                                                      *
 *      packet      ptr to packet to process                                                   *
 *      address      source address of sender                                                  *
 *                                                                                             *
 * OUTPUT:                                                                                     *
 *      true = packet was processed, false = wasn't                                            *
 *                                                                                             *
 * WARNINGS:                                                                                   *
 *      Session.GameName must have been filled in before this function can be called.          *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   02/15/1995 BR : Created.                                                                  *
 *=============================================================================================*/
bool Process_Global_Packet(GlobalPacketType *packet, IPXAddressClass *address)
{
	GlobalPacketType mypacket = {};
#if 0
	//------------------------------------------------------------------------
	// If our Players vector is empty, just return.
	//------------------------------------------------------------------------
	if (Session.Players.Count()==0) {
		return(true);
	}
#endif
	//------------------------------------------------------------------------
	// Another system asking what game this is
	//------------------------------------------------------------------------
	if (packet->Command==NET_QUERY_GAME && Session.NetStealth==0) {

		//.....................................................................
		// If the game is closed, let every player respond, and let the sender of
		// the query sort it all out.  This way, if the game's host exits the game,
		// the game still shows up on other players' dialogs.
		// If the game is open, only the game owner may respond.
		//.....................................................................
		if (strlen(Session.GameName) > 0 &&
			(!Session.NetOpen || !strcmp(Session.Handle,Session.GameName)) &&
			(!strcmp(Session.Handle,Session.GameName) || ScenarioActive)) {

			memset (&mypacket, 0, sizeof(GlobalPacketType));

			mypacket.Command = NET_ANSWER_GAME;
			strcpy(mypacket.Name, Answered_Game_Name());
			mypacket.GameInfo.IsOpen = Session.NetOpen;
			mypacket.GameInfo.IsFirestorm = Addon_Enabled(ADDON_FIRESTORM);
			mypacket.GameInfo.IsWatchable = !Session.NetOpen && ScenarioActive && Watch_Live_Is_Serving();
			// The mods in force stay the same for the whole run, and a query can arrive during a match.
			static ModSync::Signature const mods = Local_Mod_Signature();
			mypacket.GameInfo.NamesMods = true;
			Put_Packet_Mod_Signature(mypacket.GameInfo.Mods, mods);

			Ipx.Send_Global_Message (&mypacket, sizeof(GlobalPacketType), 1,
				address);
		}
		return(true);
	}

	//------------------------------------------------------------------------
	// Another system asking what player I am
	//------------------------------------------------------------------------
	else if (packet->Command==NET_QUERY_PLAYER &&
		!strcmp (packet->Name, Answered_Game_Name()) &&
			(strlen(Session.GameName) > 0) && Session.NetStealth==0 && JoinState >= JOIN_CONFIRMED) {

		memset (&mypacket, 0, sizeof(GlobalPacketType));		// changed DRD 9/26

		mypacket.Command = NET_ANSWER_PLAYER;
		strcpy(mypacket.Name, Session.Handle);
		mypacket.PlayerInfo.House = Session.House;
		mypacket.PlayerInfo.Color = Session.ColorIdx;
		mypacket.PlayerInfo.CustomColor = Session.CustomColor;
		mypacket.PlayerInfo.NameCRC = Compute_Name_CRC(Answered_Game_Name());

		Ipx.Send_Global_Message (&mypacket, sizeof(GlobalPacketType), 1, address);
		return(true);
	}

	return(false);

}	/* end of Process_Global_Packet */


/// <summary>
/// Turns down the join request in Session.GPacket and names our build, so the player can be told which of the
/// two is older.
/// </summary>
static void Refuse_Join(RejectType why)
{
	GlobalPacketType packet = {};
	packet.Command = NET_REJECT_JOIN;
	packet.Reject.Why = (int)why;
	if (why == REJECT_MODS) {
		Put_Packet_Mod_Signature(packet.Reject.Mods, Local_Mod_Signature());
	}
	Put_Packet_Build(packet.Reject.Build);
	Ipx.Send_Global_Message(&packet, sizeof(packet), 1, &Session.GAddress);
}


/// <summary>
/// The reason to refuse a player whose game differs from ours. An older build has its own words for each
/// reason, so one that is out of date gets the reason that says so.
/// </summary>
static RejectType Refusal_Reason(PeerCheck::Level differs, BuildIdentity const & theirs)
{
	if (differs == PeerCheck::Level::MODS) {
		return(REJECT_MODS);
	}
	if (differs == PeerCheck::Level::BUILD && theirs.Time != Running_Build().Time) {
		return(theirs.Time < Running_Build().Time ? REJECT_VERSION_TOO_OLD : REJECT_VERSION_TOO_NEW);
	}
	return(REJECT_MISMATCH);
}


/// <summary>
/// Says which builds met and who has to update, when a host on another build refused us for how our games
/// differ. Empty for any other refusal.
/// </summary>
static std::string Refused_For_Build(RejectType why, BuildIdentity const & host)
{
	switch (why) {
		case REJECT_VERSION_TOO_OLD:
		case REJECT_VERSION_TOO_NEW:
		case REJECT_MISMATCH:
		case REJECT_DUPLICATE_SERIAL:
		case REJECT_MODS:
			return(host.Same_Build(Running_Build()) ? std::string() : Build_Difference_Text(Running_Build(), host, "The host"));

		default:
			return(std::string());
	}
}


// The seat that waits for the player who sent the join request in Session.GPacket, or -1.
static int Held_Seat(void)
{
	for (int index = 1; index < Session.Players.Count(); index++) {
		NodeNameType const & player = *Session.Players[index];
		if (player.Player.IsAway && strcmp(player.Name, Session.GPacket.Name) == 0 && player.Address.Get_IP() == Session.GAddress.Get_IP()) {
			return(index);
		}
	}
	return(-1);
}


/// <summary>
/// Judges the join request in Session.GPacket against our room and what we run. The seat held for the player who asks does
/// not count as taken.
/// </summary>
static LanJoinDecision Judge_Join_Request(void)
{
	std::vector<LanSeat> room;
	int const held = Held_Seat();
	for (int i = 0; i < Session.Players.Count(); i++) {
		if (i != held) {
			room.push_back({Session.Players[i]->Name, i > 0 && Session.Players[i]->Address == Session.GAddress});
		}
	}

	// Spectators fill the room past its seats.
	int const seats = Seat_Counts(RandomMapWaypointCount(Session.Options.ScenarioIndex), Session.ExtraSeats, Session.MaxPlayers, Session.Players.Count(), false).Total;
	int const people_cap = std::min(Room_People_Cap(seats, Net2Spectators_Allowed()), static_cast<int>(MAX_NETWORK_PLAYERS));

	PeerCheck::Facts host;
	host.Build = Build_Number();
	host.Identity = Running_Build();
	host.Rules = RulesID;
	host.Art = ArtID;
	host.AI = RulesClass::Get_AI_Unique_ID();
	host.Mods = Local_Mod_Signature();

	PeerCheck::Facts joiner;
	joiner.Build = Session.GPacket.PlayerInfo.BuildNumber;
	joiner.Identity = Packet_Build(Session.GPacket.PlayerInfo.Build);
	joiner.Rules = Session.GPacket.PlayerInfo.CheatCheck;
	joiner.Art = Session.GPacket.PlayerInfo.ArtCheatCheck;
	joiner.AI = Session.GPacket.PlayerInfo.AICheatCheck;
	joiner.Mods = Packet_Mod_Signature(Session.GPacket.PlayerInfo.Mods);

	return(Lan_Judge_Join(room, people_cap, Session.GPacket.Name, host, joiner, Find_Mods(Data_Directory())));
}


/***********************************************************************************************
 * Get_Join_Responses -- sends queries for the Join Dialog                                     *
 *                                                                                             *
 * This routine polls the Global Channel to see if there are any incoming packets;             *
 * if so, it processes them.  This routine can change the state of the Join Dialog, or         *
 * the contents of the list boxes, based on what the packet is.                                *
 *                                                                                             *
 * The list boxes are passed in as pointers; they can't be made globals, because they          *
 * can't be constructed, because they require shape pointers to the arrow buttons, and         *
 * the mix files won't have been initialized when the global variables' constructors are       *
 * called.                                                                                     *
 *                                                                                             *
 * This routine sets the globals                                                               *
 *      Session.House               (from NET_CONFIRM_JOIN)                                    *
 *      Session.ColorIdx            (from NET_CONFIRM_JOIN)                                    *
 *      Session.Options.Bases      (from NET_GAME_OPTIONS)                                     *
 *      Session.Options.Tiberium   (from NET_GAME_OPTIONS)                                     *
 *      Session.Options.Goodies      (from NET_GAME_OPTIONS)                                   *
 *      Session.Options.Ghosts      (from NET_GAME_OPTIONS)                                    *
 *      ScenarioIdx            (from NET_GAME_OPTIONS; -1 = scenario not found)                *
 *                                                                                             *
 * INPUT:                                                                                      *
 *      joinstate      current state of Join Dialog                                            *
 *      gamelist         list box containing game names                                        *
 *      playerlist      list box containing player names for the currently-selected game       *
 *      join_index      index of the game we've joined or are asking to join                   *
 *      my_name         name of local system                                                   *
 *      why            ptr: filled in with reason for rejection from a game                    *
 *                                                                                             *
 * OUTPUT:                                                                                     *
 *      Event that occurred                                                                    *
 *                                                                                             *
 * WARNINGS:                                                                                   *
 *      none.                                                                                  *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   02/14/1995 BR : Created.                                                                  *
 *   04/15/1995 BRR : Created.                                                                 *
 *=============================================================================================*/
static void Get_Join_Responses(void)
{
	int rc;
	NodeNameType *who;				// node to add to Games or Players
	int i;
	int found;
	RejectType why;
	char txt[80];
	unsigned int version;              // version # to use

	//------------------------------------------------------------------------
	// If there is no incoming packet, just return
	//------------------------------------------------------------------------
	for (Call_Back(); (rc = Ipx.Get_Global_Message (&Session.GPacket, sizeof(Session.GPacket),
		&Session.GPacketlen, &Session.GAddress, &Session.GProductID)) != 0; Call_Back()) {
		if (Session.GProductID != IPXGlobalConnClass::COMMAND_AND_CONQUER2) {
			continue;
		}

		for (i = 1; i < Session.Players.Count(); i++) {
			if (Session.Players[i]->Address == Session.GAddress) {
				Session.Players[i]->Player.LastTime = TickCount;
			}
		}

		//------------------------------------------------------------------------
		//	If we're joined in a game, handle the packet in a standard way; otherwise,
		// don't answer standard queries.
		//------------------------------------------------------------------------
		if (Process_Global_Packet(&Session.GPacket,&Session.GAddress)!=0) {
			continue;
		}

		// A house index must name a house type before anything stores it or looks it up.
		bool const carries_house = Session.GPacket.Command==NET_QUERY_JOIN || Session.GPacket.Command==NET_CONFIRM_JOIN
			|| Session.GPacket.Command==NET_ANSWER_PLAYER;
		if (carries_house && (Session.GPacket.PlayerInfo.House < 0 || Session.GPacket.PlayerInfo.House >= HouseTypes.Count())) {
			DebugString("Dropped a join packet with house %d; there are %d house types.\n", Session.GPacket.PlayerInfo.House, HouseTypes.Count());
			continue;
		}

		if (Session.GPacket.Command==NET_REJECT_JOIN && (Session.GPacket.Reject.Why < 0 || Session.GPacket.Reject.Why > REJECT_MODS)) {
			DebugString("Dropped a reject packet with reason %d.\n", Session.GPacket.Reject.Why);
			continue;
		}

		if (Session.GPacket.Command==NET_PREVIEW_MODE) {
			if (Net2LobbyPhase == NET2_LOBBY_GUEST && Lobby_Packet_Allowed()) {
				Receive_Random_Map_Preview();
			}
			continue;
		}

		if (Session.GPacket.Command==NET_ROOM_WORD) {
			Net2_Hear_Room_Word();
			continue;
		}

		if (Session.GPacket.Command==NET_REQ_PREVIEW) {
			if (Net2LobbyPhase == NET2_LOBBY_HOST && Lobby_Packet_Allowed()) {
				Send_Preview_To_Guests();
			}
			continue;
		}
		//------------------------------------------------------------------------
		// NET_ANSWER_GAME:  Another system is answering our GAME query, so add that
		// system to our list box if it's new.
		//------------------------------------------------------------------------
		if (Session.GPacket.Command==NET_ANSWER_GAME) {

			// Every player of a running game answers for it, and only its host serves spectators.
			bool const watchable = !Session.GPacket.GameInfo.IsOpen && Session.GPacket.GameInfo.IsWatchable;

			//.....................................................................
			// See if this name is unique
			//.....................................................................
			found = 0;
			for (i = 1; i < Session.Games.Count(); i++) {
				if (!strcmp(Session.Games[i]->Name, Session.GPacket.Name)) {
					found = 1;
					if (watchable) {
						Session.Games[i]->Address = Session.GAddress;
						Session.Games[i]->Game.WatchTime = TickCount;
					}

					//...............................................................
					// If name was found, update the node's time stamp & IsOpen flag.
					//...............................................................
					Session.Games[i]->Game.LastTime = TickCount;
					Keep_Game_Mods(*Session.Games[i]);
					if (Session.Games[i]->Game.IsOpen != Session.GPacket.GameInfo.IsOpen) {
						Session.Games[i]->Game.IsOpen = Session.GPacket.GameInfo.IsOpen;

						//............................................................
						// If this game has gone from closed to open, copy the
						// responder's address into our Game slot, since the guy
						// responding to this must be game owner.
						//............................................................
						if (Session.Games[i]->Game.IsOpen) {
							Session.Games[i]->Address = Session.GAddress;
						}

						//............................................................
						// If we're in chat mode, print a message that the state of
						// this game has changed.
						//............................................................
						if (JoinState < JOIN_CONFIRMED && !WaitsForHost) {
							if (Session.Games[i]->Game.IsOpen) {
								snprintf(txt, sizeof(txt), Fetch_String(TXT_S_FORMED_NEW_GAME),
									Session.GPacket.Name);
								Sound_Effect(Rule->GameForming);
							}
							else {
								snprintf(txt, sizeof(txt), Fetch_String(TXT_GAME_NOW_IN_PROGRESS),
									Session.GPacket.Name);
								Sound_Effect(Rule->GameClosed);
							}
							PMessagePrintf(ColorSystem, "%s", txt);
						}
					}
					break;
				}
			}

			//.....................................................................
			//	name not found (or addresses are different); add it to 'Games'
			//.....................................................................
			if (found==0) {

				//..................................................................
				// Create a new node structure, fill it in, add it to 'Games'
				//..................................................................
				who = new NodeNameType;
				UTF8::Copy(who->Name, sizeof(who->Name), Session.GPacket.Name);
				who->Address = Session.GAddress;
				who->Game.IsOpen = Session.GPacket.GameInfo.IsOpen;
				who->Game.Addon = Session.GPacket.GameInfo.IsFirestorm;
				who->Game.LastTime = TickCount;
				who->Game.WatchTime = watchable ? static_cast<unsigned int>(TickCount) : 0;
				Keep_Game_Mods(*who);
				Session.Games.Add (who);

				//..................................................................
				// If this player's in the Chat vector, remove him from there
				//..................................................................
				for (i = 1; i < Session.Chat.Count(); i++) {
					if (Session.Chat[i]->Address==Session.GAddress) {
						delete Session.Chat[i];
						Session.Chat.Delete(Session.Chat[i]);
						break;
					}
				}

				//..................................................................
				// If this game is open, display a message stating that it's
				// now available.
				//..................................................................
				if (Session.GPacket.GameInfo.IsOpen && JoinState < JOIN_CONFIRMED && !WaitsForHost) {
					snprintf(txt, sizeof(txt), Fetch_String(TXT_S_FORMED_NEW_GAME),
						Session.GPacket.Name);
					PMessagePrintf(ColorSystem, "%s", txt);
					Sound_Effect(Rule->GameForming);
				}

			}
			continue;
		}

		//------------------------------------------------------------------------
		// NET_ANSWER_PLAYER: Another system is answering our PLAYER query, so add
		// it to our player list box & the Player Vector if it's new
		//------------------------------------------------------------------------
		if (Session.GPacket.Command==NET_ANSWER_PLAYER) {
			if (Met_Returned_Player()) {
				continue;
			}

			//.....................................................................
			// See if this name is unique
			//.....................................................................
			found = 0;
			for (i = 0; i < Session.Players.Count(); i++) {

				//..................................................................
				// If the address is already present, re-copy their name, color &
				// house into the existing entry, in case they've changed it without
				//	our knowledge; set the 'found' flag so we won't create a new entry.
				//..................................................................
				if (Session.Players[i]->Address==Session.GAddress) {
					found = 1;
					break;
				}
			}

			//.....................................................................
			// Don't add this player if he's not part of the game that's selected.
			//.....................................................................
			if (Session.Games.Count() && Session.GPacket.PlayerInfo.NameCRC !=
				Compute_Name_CRC(Session.GameName)) {
				found = 1;
			}

			//.....................................................................
			// Don't add this player if it's myself.  (We must check the name
			// since the address of myself in 'Players' won't be valid.)
			//.....................................................................
			if (!strcmp (Session.Handle,Session.GPacket.Name)) {
				found = 1;
			}

			//.....................................................................
			// The roster is filled by the host's joins; an answer from a host's lobby is
			// ignored, as is one that reuses a listed name from another address or finds
			// the roster full.
			//.....................................................................
			if (Net2LobbyPhase == NET2_LOBBY_HOST || !NetGlobal::Roster_Has_Room(Session.Players.Count(), MAX_NETWORK_PLAYERS)) {
				found = 1;
			}
			for (i = 0; i < Session.Players.Count(); i++) {
				if (!strcmp(Session.Players[i]->Name, Session.GPacket.Name)) {
					found = 1;
				}
			}

			//.....................................................................
			//	name not found, or address didn't match; add to player list box
			// & Players Vector
			//.....................................................................
			if (found==0) {
				//..................................................................
				// Create & add a node to the Vector
				//..................................................................
				who = new NodeNameType;
				UTF8::Copy(who->Name, sizeof(who->Name), Session.GPacket.Name);
				who->Address = Session.GAddress;
				who->Player.House = Session.GPacket.PlayerInfo.House;
				who->Player.Color = Session.GPacket.PlayerInfo.Color;
				who->Player.CustomColor = Session.GPacket.PlayerInfo.CustomColor;
				Session.Players.Add (who);

				//..................................................................
				// If this player's in the Chat vector, remove him from there
				//..................................................................
				for (i = 1; i < Session.Chat.Count(); i++) {
					if (Session.Chat[i]->Address==Session.GAddress) {
						delete Session.Chat[i];
						Session.Chat.Delete(Session.Chat[i]);
						break;
					}
				}

				for (i = 0; i < Session.Players.Count(); i++) {
					NodeNameType * player = Session.Players[i];
					if (strcmp(player->Name,Session.GameName) && player->Player.Status != 0) {
						player->Player.Status = 0;
					}
				}

				DebugString("New Player");

				//..................................................................
				// If this player has joined our game, play a special sound.
				//..................................................................
				if (JoinState>=JOIN_CONFIRMED) {
					Sound_Effect(Rule->PlayerJoined);
				}
			}
			continue;
		}

		//------------------------------------------------------------------------
		//	NET_CONFIRM_JOIN: The game owner has confirmed our JOIN query; mark us
		// as being confirmed, and start answering queries from other systems
		//------------------------------------------------------------------------
		if (Session.GPacket.Command==NET_CONFIRM_JOIN) {
			if (WaitsForHost && Lobby_Packet_Allowed()) {
				Take_Seat_Again();
				continue;
			}
			if ( JoinState != JOIN_CONFIRMED && Lobby_Packet_Allowed()) {
				JoinState = JOIN_CONFIRMED;
				Session.HostAddress = Session.GAddress;
				strcpy (Session.GameName, Session.GPacket.Name);
				Session.House = Session.GPacket.PlayerInfo.House;
				Session.ColorIdx = Session.GPacket.PlayerInfo.Color;

				//...............................................................
				// Clear the player list, then add myself to the list.
				//...............................................................
				Clear_Vector(&Session.Players);

				who = new NodeNameType;
				strcpy(who->Name, Session.Handle);
				who->Player.House = Session.House;
				who->Player.Color = Session.ColorIdx;
				who->Player.CustomColor = Session.CustomColor;
				Session.Players.Add (who);

				Net2IsGameListActive = false;
				_netresponse = UI_NET_NONE;
				Net2_Show_Lobby(NET2_LOBBY_GUEST);

				Send_Join_Queries(1, 1, 1, 0);
			}
			continue;
		}

		//------------------------------------------------------------------------
		//	NET_REJECT_JOIN: The game owner has turned down our JOIN query; restore
		// the dialog state to its first pop-up state.
		//------------------------------------------------------------------------
		if (Session.GPacket.Command==NET_REJECT_JOIN) {
			if (!Lobby_Packet_Allowed()) {
				continue;
			}
			why = REJECT_DUPLICATE_NAME;
			//.....................................................................
			// If we're confirmed in a game, broadcast a sign-off to tell all other
			// systems that I'm no longer a part of any game; this way, I'll be
			// properly removed from their dialogs.
			//.....................................................................
			if ( JoinState == JOIN_CONFIRMED) {
				GlobalPacketType packet;

				memset (&packet, 0, sizeof(GlobalPacketType));
				packet.Command = NET_SIGN_OFF;
				strcpy (packet.Name,Session.Handle);

				for (i = 1; i < Session.Players.Count(); i++) {
					Ipx.Send_Global_Message (&packet,
						sizeof(GlobalPacketType), 1,
						&(Session.Players[i]->Address));
					Call_Back();
				}

				Ipx.Send_Global_Message (&packet,
					sizeof (GlobalPacketType), 0, NULL);

				while (Ipx.Global_Num_Send() > 0 && Ipx.Service() != 0) {
					Call_Back();
				}

				Session.GameName[0] = 0;

				//..................................................................
				// remove myself from the player list
				//..................................................................

				Clear_Vector(&Session.Players);
				Clear_Vector(&Session.Chat);
				CurGame = 0;
				Net2IsGameListActive = true;
				JoinState = JOIN_REJECTED;
				why = REJECT_BY_OWNER;
			}
			//.....................................................................
			// If we're waiting for confirmation & got rejected, tell the user why
			//.....................................................................
			else if (JoinState == JOIN_WAIT_CONFIRM) {
				why = (RejectType)Session.GPacket.Reject.Why;
				JoinState = JOIN_REJECTED;
				WaitsForHost = false;
			}
			//..................................................................
			// If we've been rejected, clear any messages we may have been
			// typing, add a message stating why we were rejected, and send a
			// chat announcement.
			//..................................................................
			if (JoinState == JOIN_REJECTED) {
				PMessagePrintf(ColorSystem, Fetch_String(TXT_REQUEST_DENIED));
				Sound_Effect(Rule->SystemError);

				char const * item = NULL;
				std::string const difference = Refused_For_Build(why, Packet_Build(Session.GPacket.Reject.Build));
				if (!difference.empty()) {
					item = difference.c_str();
				}
				else if (why==REJECT_DUPLICATE_NAME) {
					item = (char *)Fetch_String(TXT_NAME_MUSTBE_UNIQUE);
				}
				else if (why==REJECT_GAME_FULL) {
					item = (char *)Fetch_String(TXT_GAME_FULL);
				}
				else if (why==REJECT_VERSION_TOO_OLD) {
					item = (char *)Fetch_String(TXT_YOURGAME_OUTDATED);
				}
				else if (why==REJECT_VERSION_TOO_NEW) {
					item = (char *)Fetch_String(TXT_DESTGAME_OUTDATED);
				}
				else if (why==REJECT_MISMATCH) {
					item = (char *)Fetch_String(TXT_MISMATCH);
				}
				else if (why==REJECT_DISBANDED) {
					item = (char *)Fetch_String(TXT_GAME_CANCELLED);
				}
				else if (why==REJECT_BY_OWNER) {
					item = "The host removed you from the room.";
				}
				else if (why==REJECT_MODS) {
					static char modtext[640];
					ModSync::Signature const mine = Local_Mod_Signature();
					ModSync::Signature const theirs = Packet_Mod_Signature(Session.GPacket.Reject.Mods);
					std::string const text = "The host cannot take you in. " + ModSync::Difference_Message(mine, theirs, "The host");
					UTF8::Copy(modtext, sizeof(modtext), text.c_str());
					item = modtext;
				}
				if (item) {
					UI_Network_Message_Box(item, UI_NETWORK_MESSAGE_OK, Net2Callback);
				}
				if (Net2LobbyPhase != NET2_LOBBY_GAME_LIST) {
					_netresponse = UI_NET_CANCEL;
				}
				Send_Join_Queries (0, 0, 1, 0);
			}
			continue;
		}

		if (Session.GPacket.Command==NET_PUB_GAMEOPT) {
			if (!Net2GameStarted && Lobby_Packet_Allowed()) {
				DecodePubGameopt(Session.GPacket.Options.Buf, Session.GPacket.Name);
			}
			continue;
		}

		if (Session.GPacket.Command==NET_PRIV_GAMEOPT) {
			if (!Lobby_Packet_Allowed()) {
				continue;
			}
			if (Session.GPacket.Options.Buf[0] == 'T') {
				Net2_Host_Team_Start_Request();
				continue;
			}
			char *opts = strdup(GameoptRules::Private_Fields(Session.GPacket.Options.Buf));
			if (opts == NULL) {
				continue;
			}

			// The house and color index tables, so both are checked before either is applied.
			char * house_tok = strtok(opts, ",");
			char * color_tok = strtok(NULL, ",");
			int reqcolor = 0;
			unsigned int reqcustom = 0;
			bool const house_ok = house_tok == NULL || atol(house_tok) == LOBBY_SPECTATOR_SIDE || (atol(house_tok) >= 0 && atol(house_tok) < HouseTypes.Count());
			bool const color_ok = color_tok == NULL || (Player_Color_Parse(color_tok, reqcolor, reqcustom) && reqcolor >= 0 && reqcolor < Lobby_Color_Count());
			if (!house_ok || !color_ok) {
				DebugString("Private game options dropped: house or color out of range\n");
				free(opts);
				continue;
			}

			for (i = 1; i < Session.Players.Count(); i++) {
				if (!strcmp(Session.Players[i]->Name,Session.GPacket.Name) && Session.Players[i]->Address == Session.GAddress) {

					if (i != -1 && Net2GameStarted != 1) {
						int oldhouse = Session.Players[i]->Player.House;
						int oldcolor = Session.Players[i]->Player.Color;
						unsigned int oldcustom = Session.Players[i]->Player.CustomColor;
						int newcolor = 0;
						unsigned int newcustom = oldcustom;
						int newhouse = 0;

						bool watch_changed = false;
						if (house_tok && atol(house_tok) == LOBBY_SPECTATOR_SIDE) {
							newhouse = oldhouse;
							watch_changed = Net2_Host_Set_Watching(i, true);
						} else if (house_tok) {
							newhouse = atol(house_tok);
							watch_changed = Net2_Host_Set_Watching(i, false);
							if (!Session.Players[i]->Player.IsObserver) {
								Session.Players[i]->Player.House = newhouse;
							}
						}

						if (color_tok) {
							newcolor = Net2FirstFreeColor(reqcolor, i);
							newcustom = reqcustom;
							if (newcolor != reqcolor || Net2_Color_Clashes(newcolor, newcustom, i)) {
								newcolor = Net2FirstFreeColor(oldcolor, i);
								newcustom = oldcustom;
							}
							Session.Players[i]->Player.Color = newcolor;
							Session.Players[i]->Player.CustomColor = newcustom;
						}
						if (oldcolor != newcolor || oldhouse != newhouse || oldcustom != newcustom || watch_changed) {
							PumpGameopts(true, 0);
						}
					}
					break;
				}
			}
			free(opts);
			continue;
		}

		//------------------------------------------------------------------------
		// NET_GAME_OPTIONS: The game owner has changed the game options & is
		// sending us the new values.
		//------------------------------------------------------------------------
		if (Session.GPacket.Command==NET_GAME_OPTIONS) {
			/// Nothing in TS
			continue;
		}

		//------------------------------------------------------------------------
		// NET_SIGN_OFF: Another system is signing off: search for that system in
		// both the game list & player list, & remove it if found
		//------------------------------------------------------------------------
		if (Session.GPacket.Command==NET_SIGN_OFF) {
			// Whoever signs off from the match is still awaited in the room; a player who leaves that says so itself.
			bool from_match = false;
			for (i = 1; i < Session.Players.Count(); i++) {
				from_match = from_match || (Session.Players[i]->Player.IsAway && Session.Players[i]->Address == Session.GAddress);
			}
			if (WaitsForHost || from_match) {
				continue;
			}

			//.....................................................................
			// Remove this name from the list of games
			//.....................................................................
			for (i = 1; i < Session.Games.Count(); i++) {
				if (!strcmp(Session.Games[i]->Name, Session.GPacket.Name) &&
					Session.Games[i]->Address==Session.GAddress) {

					//...............................................................
					// If the system signing off is the currently-selected list
					// item, clear the player list since that game is no longer
					// forming.
					//...............................................................
					if (i==CurGame) {
						Clear_Vector (&Session.Players);
						if (Net2LobbyPhase == NET2_LOBBY_GUEST) {
							_netresponse = UI_NET_CANCEL;
						}
					}

					//...............................................................
					// If the system signing off was the owner of our game, mark
					// ourselves as rejected
					//...............................................................
					if ( JoinState > JOIN_NOTHING && i==CurGame) {
						JoinState = JOIN_REJECTED;
						why = REJECT_DISBANDED;
					}

					//...............................................................
					// Set my return code
					//...............................................................
					//if (retcode == EV_NONE) {
					//	if (i <= CurGame) {
					//		retcode = EV_GAME_SIGNOFF;
					//	}
					//	else {
					//		retcode = EV_PLAYER_SIGNOFF;
					//	}
					//}

					//...............................................................
					// Remove game name from game list
					//...............................................................
					delete Session.Games[i];
					Session.Games.Delete(Session.Games[i]);

					if (CurGame > i) {
						CurGame--;
					}
					Send_Join_Queries(0, 1, 1, 0);
				}
			}

			bool player_removed = false;
			//.....................................................................
			// Remove this name from the list of players
			//.....................................................................
			for (i = 0; i < Session.Players.Count(); i++) {

				//..................................................................
				//	Name found; remove it
				//..................................................................
				if (Session.Players[i]->Address==Session.GAddress) {

					if (JoinState >= JOIN_CONFIRMED) {
						Say_Player_Left(*Session.Players[i]);
					}

					delete Session.Players[i];
					Session.Players.Delete(Session.Players[i]);

					player_removed = true;

					//...............................................................
					// If this player has left our game, play a special sound.
					//...............................................................
					if (JoinState>=JOIN_CONFIRMED) {
						Sound_Effect(Rule->PlayerLeft);
					}

					//if (retcode == EV_NONE) {
					//	retcode = EV_PLAYER_SIGNOFF;
					//}
				}
			}

			//.....................................................................
			// Remove this name from the chat list
			//.....................................................................
			for (i = 1; i < Session.Chat.Count(); i++) {

				//..................................................................
				//	Name found; remove it
				//..................................................................
				if (Session.Chat[i]->Address==Session.GAddress) {

					delete Session.Chat[i];
					Session.Chat.Delete(Session.Chat[i]);

					//if (retcode == EV_NONE) {
					//	retcode = EV_PLAYER_SIGNOFF;
					//}
				}
			}

			if (player_removed) {
				for (i = 0; i < Session.Players.Count(); i++) {
					NodeNameType * player = Session.Players[i];
					if (strcmp(player->Name,Session.GameName) && player->Player.Status != 0) {
						player->Player.Status = 0;
					}
				}
			}

			continue;
		}

		//------------------------------------------------------------------------
		// NET_GO: The game's owner is signalling us to start playing.
		//------------------------------------------------------------------------
		else if (Session.GPacket.Command==NET_GO || Session.GPacket.Command==NET_LOADGAME) {
			if ( JoinState==JOIN_CONFIRMED && Lobby_Packet_Allowed()) {
				// A start from the host (Lobby_Packet_Allowed) plays even when this player has not accepted, since the host can force it.
				// A machine that cannot play the host's game leaves instead, so the host is not left waiting for it.
				std::string const problem = Net2_Guest_Problem();
				if (Session.GPacket.Command == NET_GO) {
					Room.Enter(Session.GPacket.ResponseTime.RoomID);
				}
				if (Session.GPacket.Command == NET_GO && !problem.empty()) {
					DebugString("[Lobby] The host started the match; this machine cannot play it: %s\n", problem.c_str());
					PMessagePrintf(ColorSystem, "The host started the match, but this machine cannot play it: %s", problem.c_str());
					Net2_Sign_Off();
					_netresponse = UI_NET_CANCEL;
					continue;
				}
				if (Session.GPacket.Command == NET_GO && Session.Players.Count() > 0 && Session.Players[0]->Player.Status == 0) {
					DebugString("[Lobby] The host started the match without waiting for this player to accept.\n");
					PMessagePrintf(ColorSystem, "The host started the match without waiting for you to accept.");
				}
				if (Session.GPacket.Command == NET_GO) {
					// A host that chose nothing sends the short packet, and the fields past its end are read as zeros, the defaults.
					std::optional<NetTiming::HostNetworkOptions> const unpacked = NetTiming::Unpack_Host_Options(Session.GPacket.ResponseTime.Options);
					if (!unpacked || !AutosaveClass::Match_Interval_Is_Valid(Session.GPacket.ResponseTime.AutosaveFrames)) {
						DebugString("Dropped a start packet with unreadable options.\n");
						continue;
					}
					Set_Match_Autosave(Session.GPacket.ResponseTime.AutosaveFrames);
					NetTiming::HostNetworkOptions const received_options = *unpacked;
					Lan_Network_Options = received_options;
					if (!received_options.Is_Default()) {
						PMessagePrintf(ColorSystem, "The host chose: %s.", NetTiming::Describe_Host_Options(received_options).c_str());
					}
					Net2Apply_Network_Options();
				}
				if (Session.GPacket.Command == NET_GO && Session.CommProtocol == COMM_PROTOCOL_MULTI_E_COMP) {
					int const max_ahead = Session.GPacket.ResponseTime.OneWay;
					if (max_ahead < 0) {
						continue;
					}

					NetTiming::TimingSettings const initial = Session.Network_Start_Timing();
					NetTiming::TimingSettings const received{initial.FrameSendRate, static_cast<unsigned int>(max_ahead)};
					if (!NetTiming::Timing_Settings_Are_Valid(received) || received != initial) {
						continue;
					}

					Session.FrameSendRate = received.FrameSendRate;
					Session.MaxAhead = received.MaxAhead;
				} else {
					// The largest lead NetSemantic::Timing_Values_Are_Valid accepts.
					int const lead = Session.GPacket.ResponseTime.OneWay;
					if (lead < 0 || static_cast<unsigned int>(lead) > NetSemantic::LEGACY_MAX_AHEAD_LIMIT) {
						DebugString("Dropped a start packet with a lead of %d frames.\n", lead);
						continue;
					}
					Session.MaxAhead = lead;
				}
				Session.HostAddress = Session.GAddress;
				Session.NumPlayers = Session.Players.Count();
				_netresponse = UI_NET_STARTED;
				bool const loads = Session.GPacket.Command == NET_LOADGAME;
				JoinState = loads ? JOIN_GAME_START_LOAD : JOIN_GAME_START;
				Keep_Room();
				bool const ready = Net2ReadyToGo(loads);
				if (!ready) {
					Room.End_Match();
					_netresponse = UI_NET_CANCEL;
				}
				if (!loads) {
					Net2GameStarted = ready;
				}
			}
			continue;
		}

		//------------------------------------------------------------------------
		// NET_CHAT_ANNOUNCE: Someone is ready to chat; add them to our list, if
		// they aren't already on it, and it's not myself.
		//------------------------------------------------------------------------
		if (Session.GPacket.Command==NET_CHAT_ANNOUNCE) {
			found = 0;
			//.....................................................................
			// If this packet is from myself, don't add it to the list
			//.....................................................................
			if (Session.GPacket.Chat.ID == Session.UniqueID) {
				found = 1;
				continue;
			}
			//.....................................................................
			// Otherwise, see if we already have this address stored in our list
			// If so, update that node's time values & name (in case the user
			// changed it), and return.
			//.....................................................................
			else {
				for (i = 0; i < Session.Chat.Count(); i++) {
					if (Session.Chat[i]->Address==Session.GAddress) {
						strcpy (Session.Chat[i]->Name, Session.GPacket.Name);
						Session.Chat[i]->Chat.LastTime = TickCount;
						Session.Chat[i]->Chat.LastChance = 0;
						Session.Chat[i]->Chat.Color = Session.GPacket.Chat.Color;
						found = 1;
						break;
					}
				}
			}
			//.....................................................................
			// Add a new node to the list
			//.....................................................................
			if (!found) {
				who = new NodeNameType;
				UTF8::Copy(who->Name, sizeof(who->Name), Session.GPacket.Name);
				who->Address = Session.GAddress;
				who->Chat.LastTime = TickCount;
				who->Chat.LastChance = 0;
				who->Chat.Color = Session.GPacket.Chat.Color;
				Session.Chat.Add (who);
			}

			if (found) {
				if (CurGame == 0) {
				}
			}

			continue;
		}

		//------------------------------------------------------------------------
		// NET_CHAT_REQUEST: Someone is requesting a CHAT_ANNOUNCE from us; send
		// one to him directly.
		//------------------------------------------------------------------------
		if (Session.GPacket.Command==NET_CHAT_REQUEST) {
			if (JoinState != JOIN_WAIT_CONFIRM && JoinState != JOIN_CONFIRMED) {
				GlobalPacketType packet;

				memset (&packet, 0, sizeof(GlobalPacketType));

				packet.Command = NET_CHAT_ANNOUNCE;
				strcpy(packet.Name, Session.Handle);
				packet.Chat.ID = Session.UniqueID;
				packet.Chat.Color = Session.ColorIdx;

				Ipx.Send_Global_Message (&packet,
					sizeof(GlobalPacketType), 1, &Session.GAddress);

				Call_Back();
			}
			continue;
		}

		//------------------------------------------------------------------------
		// NET_MESSAGE: Someone is sending us a message
		//------------------------------------------------------------------------
		if (Session.GPacket.Command==NET_MESSAGE) {
			//.....................................................................
			// If we're in a game, the sender must be in our game.
			//.....................................................................
			if (JoinState == JOIN_CONFIRMED || WaitsForHost) {
				if (Lobby_Packet_Allowed() && Session.GPacket.Message.NameCRC ==
					Compute_Name_CRC(Session.GameName)) {
					PMessagePrintf(ColorUser, "[%s] %s", Session.GPacket.Name, Session.GPacket.Message.Buf);
					Sound_Effect(Rule->IncomingMessage);
				}
			}
			//.....................................................................
			// Otherwise, we're in the chat room; display any old message.
			//.....................................................................
			else {
				PMessagePrintf(ColorUser, "[%s] %s", Session.GPacket.Name, Session.GPacket.Message.Buf);
				Sound_Effect(Rule->IncomingMessage);
			}
			continue;
		}

		//------------------------------------------------------------------------
		// NET_QUERY_JOIN:
		//------------------------------------------------------------------------
		if (Session.GPacket.Command==NET_QUERY_JOIN) {
			if (!Lobby_Packet_Allowed()) {
				continue;
			}

			if (!Session.Players.Count()) {
				Refuse_Join(REJECT_DISBANDED);
				continue;
			}

			int const held = Held_Seat();
			LanJoinDecision const decision = Judge_Join_Request();
			if (decision.Answer == LanJoinAnswer::REPEAT) {
				// The player must have received my CONFIRM_JOIN packet, since it was sent with an ACK required.
				continue;
			}
			if (decision.Answer == LanJoinAnswer::NAME_TAKEN) {
				Refuse_Join(REJECT_DUPLICATE_NAME);
				continue;
			}
			if (decision.Answer == LanJoinAnswer::ROOM_FULL) {
				Refuse_Join(REJECT_GAME_FULL);
				continue;
			}
			if (decision.Answer == LanJoinAnswer::REFUSED) {
				DebugString("[Lobby] %s was refused: %s\n", Session.GPacket.Name, decision.Verdict.Text.c_str());
				PMessagePrintf(ColorSystem, "%s was refused: %s", Session.GPacket.Name, decision.Verdict.Text.c_str());
				Refuse_Join(Refusal_Reason(decision.Verdict.Differs, Packet_Build(Session.GPacket.PlayerInfo.Build)));
				continue;
			}

			// Accept the player, with the requested color if possible.
			version = VerNum.Clip_Version(Session.GPacket.PlayerInfo.MinVersion, Session.GPacket.PlayerInfo.MaxVersion);
			Session.PlayingAgainstVersion = version;
			Session.CommProtocol = VerNum.Version_Protocol(version);

			if (held >= 0) {
				Session.Players[held]->Player.Status = 0;
				Meet_Again(*Session.Players[held]);
				Confirm_Join(*Session.Players[held]);
				continue;
			}

			//..................................................................
			// Add node to the Vector list
			//..................................................................
			who = new NodeNameType;
			UTF8::Copy(who->Name, sizeof(who->Name), Session.GPacket.Name);
			who->Address = Session.GAddress;
			who->Player.House = Session.GPacket.PlayerInfo.House;

			//..................................................................
			//	Set player's color; if requested color isn't used, give it to him;
			// otherwise, give him the 1st available color.  Mark the color we
			// give him as used.
			//..................................................................
			int oldcolor = who->Player.Color;
			int newcolor = Net2FirstFreeColor(Session.GPacket.PlayerInfo.Color, -1);
			if (newcolor != Session.GPacket.PlayerInfo.Color) {
				newcolor = Net2FirstFreeColor(oldcolor, -1);
			}
			who->Player.Color = newcolor;
			who->Player.CustomColor = Net2_Color_Clashes(newcolor, Session.GPacket.PlayerInfo.CustomColor, -1) ? 0 : Session.GPacket.PlayerInfo.CustomColor;
			Session.Players.Add (who);

			for (i = 0; i < Session.Players.Count(); i++) {
				if (strcmp(Session.Players[i]->Name, Session.GameName)) {
					Session.Players[i]->Player.Status = 0;
				}
			}

			Sound_Effect(Rule->PlayerJoined);
			Confirm_Join(*who);
		}

		//------------------------------------------------------------------------
		// NET_PING: Someone is pinging me to get a response time measure (will only
		//	happen after I've joined a game).  Do nothing; the IPX Manager will handle
		// sending an ACK, and updating the response time measurements.
		//------------------------------------------------------------------------
		else if (Session.GPacket.Command==NET_PING) {
		}

		//------------------------------------------------------------------------
		// Default case: nothing happened.  (This case will be hit every time I
		//	receive my own NET_QUERY_GAME or NET_QUERY_PLAYER packets.)
		//------------------------------------------------------------------------
		else {
		}
	}

}	/* end of Get_Join_Responses */


/// <summary>
/// Tells everybody this player is leaving the game, so the host and the others do not wait for it.
/// </summary>
static void Net2_Sign_Off(void)
{
	GlobalPacketType packet = {};
	packet.Command = NET_SIGN_OFF;
	strcpy(packet.Name, Session.Handle);

	// Not to myself.
	for (int i = 1; i < Session.Chat.Count(); i++) {
		Ipx.Send_Global_Message(&packet, sizeof(packet), 1, &(Session.Chat[i]->Address));
		Call_Back();
	}

	Ipx.Send_Global_Message(&packet, sizeof(packet), 0, NULL);
	while (Ipx.Global_Num_Send() > 0 && Ipx.Service() != 0) {
		Call_Back();
	}
}


void Net2_Leave_Lobby_Now(void)
{
	Leave_Room();
	if (Net2LobbyPhase == NET2_LOBBY_NONE) {
		Ipx.Service();
		return;
	}

	GlobalPacketType packet = {};
	packet.Command = NET_SIGN_OFF;
	strcpy(packet.Name, Session.Handle);

	// Not to myself.
	for (int i = 1; i < Session.Players.Count(); i++) {
		Ipx.Send_Global_Message(&packet, sizeof(packet), 1, &(Session.Players[i]->Address));
	}
	if (Net2LobbyPhase == NET2_LOBBY_GUEST && CurGame >= 0 && CurGame < Session.Games.Count() && !Session.Games[CurGame]->Address.Is_Broadcast()) {
		Ipx.Send_Global_Message(&packet, sizeof(packet), 1, &(Session.Games[CurGame]->Address));
	}
	Ipx.Send_Global_Message(&packet, sizeof(packet), 0, NULL);

	// The window is already gone for the player, so an answer is not waited for longer than this.
	CDTimerClass<SystemTimerClass> timeout = TIMER_SECOND;
	while (Ipx.Global_Num_Send() > 0 && Ipx.Service() != 0 && timeout != 0) {
		Sleep(1);
	}
}


/// <summary>
/// Determines if this machine is ready for the game to begin.
/// The scenario the host has chosen is located, and fetched from the host when this
/// machine does not already have it. A scenario that cannot be had at all is fatal to the
/// join -- the player signs off rather than sit in a game it could never play. The
/// network timing is primed from the measured response times before returning.
/// </summary>
/// <param name="load_game">Whether the host sent NET_LOADGAME rather than NET_GO. It is
/// ignored; both are handled alike.</param>
/// <returns>bool; Is this machine ready to go?</returns>
bool Net2ReadyToGo(int load_game)
{
	GlobalPacketType packet = {};
	int i;

	Ipx.Set_Timing(Ipx.Global_Response_Time() + 2 > 30 ? Ipx.Global_Response_Time () + 2 : 30, (unsigned int) -1, 1000);

	/*
	**	If the scenario that the host wants to play doesnt exist locally then we
	**	need to request that it is sent. If we can identify the scenario locally then
	**	we need to fix up the file name so we load the right one.
	*/
	if (Find_Local_Scenario (Session.ScenarioFileName, Session.ScenarioFileLength, Session.ScenarioDigest, Session.ScenarioIsOfficial) == true) {
		DebugString("Found local scenario, file name is %s\n", Session.ScenarioFileName);

		/*
		** We have the scenario. Tell the host that I am ready to go.
		*/
		memset (&packet, 0, sizeof (packet));
		packet.Command = NET_READY_TO_GO;
		Ipx.Send_Global_Message (&packet, sizeof (packet), 1, &Session.HostAddress);
		while (Ipx.Global_Num_Send() > 0 && Ipx.Service() != 0) {
			Call_Back();
		}

	} else {
		//.....................................................................
		// If the other guys are playing a scenario I don't have (sniff), I can't
		// play.  Try to bail gracefully.
		//.....................................................................
		DebugString("Failed to find local scenario, file name is %s\n", Session.ScenarioFileName);

		NetGlobal::ExpectedFile const expected = NetGlobal::Expected_Map(Session.ScenarioFileName, Session.ScenarioFileLength, Session.ScenarioDigest);
		bool other_file = false;
		if (!NetGlobal::Map_Can_Be_Sent(Session.ScenarioFileName, Session.ScenarioIsOfficial) || !Get_File_From_Host(expected, true, other_file)) {
			Session.Options.ScenarioIndex = -1;
			if (other_file) {
				WWMessageBox().Process("The host sent another map than the one of the room. It was not saved, and you left the match.", TXT_OK);
			} else {
				WWMessageBox().Process(TXT_UNABLE_PLAY_WAAUGH, TXT_OK);
			}
			Net2_Sign_Off();
			return(false);
		}
	}

	//---------------------------------------------------------------------
	// Prepare to load the scenario.
	//---------------------------------------------------------------------
	strcpy(Scen->ScenarioName, Session.ScenarioFileName);
	int retrydelta = Ipx.Global_Response_Time();
	if (retrydelta < 20) {
		DebugString("IPX.Global_Response_Time() == %d. Adjusting to 20\n", retrydelta);
		retrydelta = 20;
	}

	//------------------------------------------------------------------------
	// Init network timing values, using previous response times as a measure
	// of what our retry delta & timeout should be.
	//------------------------------------------------------------------------
	Ipx.Set_Timing(retrydelta, (unsigned int) -1, std::max(2 * TIMER_SECOND, (int)retrydelta * 8));
	Ipx.Set_External_Timing(TIMER_SECOND, -1, 10 * TIMER_SECOND);

	return(true);
}


/// <summary>Keeps the room as it is now, for everybody to come back to after the match that starts.</summary>
static void Keep_Room(void)
{
	std::vector<LanReturn::Seat> seats;
	Kept.Addresses.clear();
	for (int index = 0; index < Session.Players.Count(); index++) {
		NodeNameType const & player = *Session.Players[index];
		seats.push_back({player.Name, player.Player.House, player.Player.Color, player.Player.CustomColor, player.Player.Team, player.Player.SpawnChoice,
			player.Player.IsObserver});
		Kept.Addresses[player.Name] = player.Address;
	}
	Room.Start_Match(Session.GameName, std::move(seats));

	Kept.Options = Session.Options;
	Kept.BuildLevel = BuildLevel;
	Kept.ExtraSeats = Session.ExtraSeats;
	Kept.Computers = Session.ComputerSeats;
	Kept.Map = Session.ScenarioFileName;
	Kept.Digest = Session.ScenarioDigest;
	Kept.MapLength = Session.ScenarioFileLength;
	Kept.IsOfficial = Session.ScenarioIsOfficial;
	delete Kept.Preview;
	Kept.Preview = NULL;
}


/// <summary>
/// Opens the room the last match started from instead of the list of games, with its settings and everybody's seat. The host
/// holds the seats of the others until they are back, and a guest waits for the host.
/// </summary>
static void Return_To_Room(void)
{
	bool const hosts = Room.Is_Host();
	std::vector<LanReturn::Seat> const people = Room.People();

	Session.Options = Kept.Options;
	BuildLevel = Kept.BuildLevel;
	Session.ExtraSeats = Kept.ExtraSeats;
	Session.ComputerSeats = Kept.Computers;
	UTF8::Copy(Session.ScenarioFileName, sizeof(Session.ScenarioFileName), Kept.Map.c_str());
	UTF8::Copy(Session.ScenarioDigest, sizeof(Session.ScenarioDigest), Kept.Digest.c_str());
	Session.ScenarioFileLength = Kept.MapLength;
	Session.ScenarioIsOfficial = Kept.IsOfficial;

	LanReturn::Seat const & own = people.front();
	UTF8::Copy(Session.Handle, sizeof(Session.Handle), own.Name.c_str());
	UTF8::Copy(Session.GameName, sizeof(Session.GameName), Room.Host().c_str());
	Session.Set_Local_Look(own.House, own.Color, own.CustomColor);
	Session.PrefColor = own.Color;
	Session.PrefCustomColor = own.CustomColor;

	Clear_Vector(&Session.Players);
	for (LanReturn::Seat const & seat : people) {
		NodeNameType * const who = new NodeNameType;
		UTF8::Copy(who->Name, sizeof(who->Name), seat.Name.c_str());
		who->Address = Kept.Addresses[seat.Name];
		who->Player.House = seat.House;
		who->Player.Color = seat.Color;
		who->Player.CustomColor = seat.CustomColor;
		who->Player.Team = seat.Team;
		who->Player.SpawnChoice = seat.Start;
		who->Player.IsObserver = seat.IsObserver;
		who->Player.LastTime = TickCount;
		who->Player.IsAway = Session.Players.Count() > 0;
		Session.Players.Add(who);
	}

	NodeNameType * const game = new NodeNameType;
	strcpy(game->Name, Session.GameName);
	game->Game.IsOpen = hosts;
	game->Game.LastTime = TickCount;
	game->Game.Addon = Addon_Enabled(ADDON_FIRESTORM);
	Session.Games.Add(game);
	CurGame = Session.Games.Count() - 1;

	CannotPlayNames.clear();
	AwayNames.clear();
	RoomNames.clear();
	Net2IsGameListActive = false;
	DebugString("[Lobby] Back in the room of %s with %d people, map %s.\n", Session.GameName, Session.Players.Count(), Session.ScenarioFileName);

	if (hosts) {
		Room.End_Match();
		JoinState = JOIN_CONFIRMED;
		Net2LobbyPhase = NET2_LOBBY_HOST;
		Session.PlayingAgainstVersion = VerNum.Version_Number();
		VerNum.Init_Clipping();
		Seed = NonCriticalRandomNumber(1, 0x7FFF);

		// The list of maps can have changed since.
		int const index = Find_Available_Scenario(Session.ScenarioFileName);
		if (index >= 0) {
			Session.Options.ScenarioIndex = index;
			Select_Scenario_Session(index);
		} else {
			Restore_Lan_Map();
		}
		Net2Refresh_Preview();
		Lan_Lobby_Settle_Host();
		return;
	}

	JoinState = JOIN_WAIT_CONFIRM;
	Net2LobbyPhase = NET2_LOBBY_GUEST;
	WaitsForHost = true;
	if (Find_Local_Scenario(Session.ScenarioFileName, Session.ScenarioFileLength, Session.ScenarioDigest, Session.ScenarioIsOfficial)) {
		Update_Network_Dialog_Preview();
	} else {
		delete MultiplayerMapPreview;
		MultiplayerMapPreview = std::exchange(Kept.Preview, static_cast<MapPreviewClass *>(NULL));
	}
}


/// <summary>Tells the whole network what this machine does in a room, or one machine when an address is given.</summary>
static void Say_Room_Word(std::uint32_t id, LanReturn::Word word, IPXAddressClass * address = NULL, bool sure = false)
{
	GlobalPacketType packet = {};
	packet.Command = NET_ROOM_WORD;
	strcpy(packet.Name, Session.Handle);
	packet.Room.ID = id;
	packet.Room.Word = static_cast<int>(word);
	Ipx.Send_Global_Message(&packet, sizeof(packet), sure, address);
}


/// <summary>Leaves the LAN room for good and says so, so that nobody waits for this player after a match.</summary>
static void Leave_Room(void)
{
	std::uint32_t const id = Room.Leave();
	WaitsForHost = false;
	if (id == 0) {
		return;
	}
	for (int index = 1; index < Session.Players.Count() && Net2LobbyPhase == NET2_LOBBY_HOST; index++) {
		if (Session.Players[index]->Player.IsAway) {
			Say_Room_Word(id, LanReturn::Word::LEFT, &Session.Players[index]->Address, true);
		}
	}
	Say_Room_Word(id, LanReturn::Word::LEFT);
}


void Net2_Forget_Room(void)
{
	Room.Leave();
}


/// <summary>Asks the network once a second for those who are not back from the match.</summary>
static void Ask_For_Room(void)
{
	static CDTimerClass<SystemTimerClass> next_ask;
	bool const incomplete = WaitsForHost || (Net2LobbyPhase == NET2_LOBBY_HOST && !Net2_Away_Text().empty());
	if (!incomplete || next_ask) {
		return;
	}
	next_ask = TIMER_SECOND;
	Say_Room_Word(Room.ID(), WaitsForHost ? LanReturn::Word::WAITING : LanReturn::Word::OPEN);
}


/// <summary>A player of the room, whose packet is in Session.GPacket, is back from the match.</summary>
static void Meet_Again(NodeNameType & player)
{
	player.Address = Session.GAddress;
	player.Player.IsAway = false;
	player.Player.LastTime = TickCount;
	DebugString("[Lobby] %s is back in the room.\n", player.Name);
	PMessagePrintf(ColorSystem, "%s is back in the room.", player.Name);
	Sound_Effect(Rule->PlayerJoined);

	// Nobody accepts again for a player who comes back, so that player has to be told who has.
	if (Net2LobbyPhase == NET2_LOBBY_GUEST && Session.Players[0]->Player.Status == 1) {
		SendPublicGameopts("A1");
	}
}


/// <summary>
/// Takes the player answer in Session.GPacket for one from a player of this guest's room who has come back from the match,
/// if the host no longer waits for that player. Returns whether it was.
/// </summary>
static bool Met_Returned_Player(void)
{
	if (Net2LobbyPhase != NET2_LOBBY_GUEST || JoinState != JOIN_CONFIRMED || Session.GPacket.PlayerInfo.NameCRC != Compute_Name_CRC(Session.GameName)) {
		return(false);
	}
	for (int index = 1; index < Session.Players.Count(); index++) {
		NodeNameType & player = *Session.Players[index];
		if (player.Player.IsAway && strcmp(player.Name, Session.GPacket.Name) == 0 && AwayNames.count(player.Name) == 0) {
			Meet_Again(player);
			return(true);
		}
	}
	return(false);
}


/// <summary>Tells a player this machine, the host, has taken in, and sends everybody the room.</summary>
static void Confirm_Join(NodeNameType const & player)
{
	GlobalPacketType packet = {};
	packet.Command = NET_CONFIRM_JOIN;
	strcpy(packet.Name, Session.Handle);
	packet.PlayerInfo.House = player.Player.House;
	packet.PlayerInfo.Color = player.Player.Color;
	packet.PlayerInfo.CustomColor = player.Player.CustomColor;
	IPXAddressClass address = player.Address;
	Ipx.Send_Global_Message(&packet, sizeof(packet), 1, &address);
	PumpGameopts(true);
}


/// <summary>The host is back and has given this guest the seat again.</summary>
static void Take_Seat_Again(void)
{
	WaitsForHost = false;
	Room.End_Match();
	JoinState = JOIN_CONFIRMED;
	Session.HostAddress = Session.GAddress;
	for (int index = 1; index < Session.Players.Count(); index++) {
		NodeNameType & player = *Session.Players[index];
		if (strcmp(player.Name, Session.GameName) == 0) {
			Meet_Again(player);
		} else if (player.Player.IsAway) {
			// Until the host says who is back.
			AwayNames.insert(player.Name);
		}
	}
	Send_Join_Queries(1, 1, 1, 0);
}


// The host's answer to a guest or a passer-by who asks for the room, and what it makes of the words of those it waits for.
static void Host_Hear_Room_Word(LanReturn::Word word)
{
	if (word == LanReturn::Word::WAITING && Room.Is_Removed(Session.GPacket.Name)) {
		Refuse_Join(REJECT_BY_OWNER);
		return;
	}
	for (int index = Session.Players.Count() - 1; index > 0; index--) {
		NodeNameType & player = *Session.Players[index];
		if (!player.Player.IsAway || strcmp(player.Name, Session.GPacket.Name) != 0) {
			continue;
		}
		if (word == LanReturn::Word::LEFT) {
			Say_Player_Left(player);
			Host_Remove_Player(index);
			return;
		}
		player.Address = Session.GAddress;
		player.Player.LastTime = TickCount;
	}
	if (word == LanReturn::Word::WAITING) {
		Say_Room_Word(Room.ID(), LanReturn::Word::OPEN, &Session.GAddress);
	}
}


// What a guest who waits for the host makes of a word about the room.
static void Waiting_Guest_Hear_Room_Word(LanReturn::Word word)
{
	Room.Hear(Session.GPacket.Room.ID, Session.GPacket.Name, word);

	NodeNameType & game = *Session.Games[CurGame];
	if (strcmp(Session.GPacket.Name, Session.GameName) == 0) {
		game.Game.LastTime = TickCount;
		if (word == LanReturn::Word::OPEN) {
			game.Address = Session.GAddress;
			game.Game.IsOpen = true;
			Request_To_Join(CurGame);
		}
		return;
	}

	for (int index = Session.Players.Count() - 1; index > 0; index--) {
		NodeNameType & player = *Session.Players[index];
		if (strcmp(player.Name, Session.GPacket.Name) != 0) {
			continue;
		}
		if (word == LanReturn::Word::LEFT) {
			Say_Player_Left(player);
			delete &player;
			Session.Players.Delete_Index(index);
		} else if (word == LanReturn::Word::WAITING && player.Player.IsAway) {
			Meet_Again(player);
		}
	}
}


void Net2_Hear_Room_Word(void)
{
	using LanReturn::Word;
	std::uint32_t const id = Session.GPacket.Room.ID;
	Word const word = static_cast<Word>(Session.GPacket.Room.Word);
	bool const asks = word == Word::OPEN || word == Word::WAITING;
	if (strcmp(Session.GPacket.Name, Session.Handle) == 0) {
		return;
	}

	if (id != 0 && id == Room.ID() && Net2LobbyPhase == NET2_LOBBY_HOST) {
		Host_Hear_Room_Word(word);
	} else if (id != 0 && id == Room.ID() && WaitsForHost) {
		Waiting_Guest_Hear_Room_Word(word);
	} else if (id != Room.ID() || Net2LobbyPhase == NET2_LOBBY_NONE) {
		// Only the host answers for a match when a guest asks, and only a guest when the host does.
		bool const concerns = id != Room.ID() || Room.Is_Host() == (word == Word::WAITING);
		Room.Hear(id, Session.GPacket.Name, word);
		std::optional<Word> const answer = Room.Answer(id, Word::PLAYING);
		if (asks && concerns && answer.has_value()) {
			Say_Room_Word(id, *answer, &Session.GAddress);
		}
	}
}


bool Net2Is_Away(int index)
{
	if (!NetSemantic::Index_Is_Valid(index, Session.Players.Count())) {
		return(false);
	}
	NodeNameType const & player = *Session.Players[index];
	bool const known = Net2LobbyPhase == NET2_LOBBY_HOST || WaitsForHost;
	return(player.Player.IsAway && (known || AwayNames.count(player.Name) != 0));
}


bool Net2_Waits_For_Host(void)
{
	return(WaitsForHost);
}


std::string Net2_Away_Text(void)
{
	std::string text;
	for (int index = 1; index < Session.Players.Count(); index++) {
		if (Session.Players[index]->Player.IsAway) {
			text += std::string(text.empty() ? "" : ",") + Session.Players[index]->Name;
		}
	}
	return(text);
}


void Net2_Take_Away_Text(char const * text)
{
	if (Net2LobbyPhase != NET2_LOBBY_GUEST) {
		return;
	}
	AwayNames.clear();
	for (std::string_view name : Split_Views(text, ',')) {
		if (!name.empty()) {
			AwayNames.emplace(name);
		}
	}

	// A player who joins while others are still in the match has not met them; they get a row, which the host's next options fill.
	for (std::string const & name : AwayNames) {
		bool listed = false;
		for (int index = 0; index < Session.Players.Count(); index++) {
			listed = listed || name == Session.Players[index]->Name;
		}
		if (!listed && NetGlobal::Roster_Has_Room(Session.Players.Count(), MAX_NETWORK_PLAYERS)) {
			NodeNameType * const who = new NodeNameType;
			UTF8::Copy(who->Name, sizeof(who->Name), name.c_str());
			who->Player.IsAway = true;
			Session.Players.Add(who);
		}
	}
}
