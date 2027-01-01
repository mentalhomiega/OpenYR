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

#pragma once

#include "ui/screens/netlobby/uinetlobby.h"
#include "win.h"

#include <string>

struct GlobalPacketType;
class IPXAddressClass;


enum Net2LobbyPhaseType
{
	NET2_LOBBY_NONE,
	NET2_LOBBY_GAME_LIST,
	NET2_LOBBY_HOST,
	NET2_LOBBY_GUEST
};

extern Net2LobbyPhaseType Net2LobbyPhase;

void Net2_Show_Lobby(Net2LobbyPhaseType phase);
void Net2_Close_Lobby(void);
// Tells the players of the LAN room that this one is gone, for a game that ends without closing the lobby or coming back to it.
void Net2_Leave_Lobby_Now(void);

UINetChoice Net2Response(void);
int Net2CurrentGame(void);

bool Net2_Service_Lobby(void);

int Net2Country_At(int index);

void Net2Select_Game(int index);
void Net2Host_Take_Color(int color, unsigned int custom = 0);
// Asks for a team (from 0, -1 for none) and a start waypoint (-1 for any): the host takes them, a guest asks the host.
void Net2Take_Team_Start(int team, int start);
// Takes back a team or start that a watcher holds, that the map has no place for, or that the mode does not allow, all of
// them on a co-op map, and gives a team to everyone who plays where the mode asks for one, the computer players as well.
// Returns whether a row changed.
// The host's.
bool Net2_Settle_Teams_Starts(LobbyLayoutType const & layout);
// What the LAN room leaves its computer players.
struct ComputerSeatLimitsType Net2_Seat_Limits(void);
void Net2Request_House_And_Color(int house, int color, unsigned int custom = 0);
void Net2Send_Chat(char const * text);
void Net2Set_Handle(char const * name);
void Net2Kick(char const * name);
void Net2Pick_Map(void);
// Puts the map at this place in Session.Scenarios on the hosted game, as picking it does.
void Net2_Set_Map(int index);
// Joins the open game that is picked, or leaves the lobby to watch a running one whose host allows it.
void Net2Join_Game(void);
bool Net2Can_Watch_Game(void);
// Whether the picked game is running, or about to, so that nobody can join it.
bool Net2Game_Closed(void);
std::string Net2Game_Mods(int index);

// Whether the player left the lobby to watch a match, and where its host is. Asking forgets it.
bool Net2Take_Watched_Game(std::string & host, unsigned short & port);
void Net2Host_Game(void);
// Whether people may join the match to watch (the host's choice), how many of the roster play, and whether the person at a
// roster index watches. Net2Take_Spectators keeps what a guest was told.
bool Net2Spectators_Allowed(void);
void Net2Take_Spectators(bool allowed);
int Net2Playing_Count(void);
// Host only: sets whether the host's own row watches. False when that is not allowed, or when no seat is free to play.
bool Net2_Host_Watch(bool watching);
bool Net2Is_Watching(int index);
// Whether the host can start. With allow_unaccepted the guests who have not pressed Accept do not hold it back (the host's
// Force start), but one that reported it cannot play (Net2SetAccept status 2) still does.
bool Net2Can_Start(bool allow_unaccepted = false);
// Room_Sides_Problem for the people and computer players of the LAN room.
std::string Net2_Sides_Problem(void);
// The guests who have not pressed Accept, in list order, and whether any of them has reported that it cannot play.
std::vector<std::string> Net2_Unaccepted(void);
std::string Net2_Cannot_Play(void);
// Why this machine cannot play the match of the LAN host it joined, in words; empty when it can. The host is told, and
// cannot start while it is so.
std::string Net2_Guest_Problem(void);
// Takes the names of the people in the host's room, this player's included, from its game options.
void Net2_Take_Room_Names(std::vector<std::string> const & names);

// After a match everybody comes back to the LAN room it was started from (docs/NETCODE.md). Whether the player at a roster
// index is still missing there, and whether this player is back before the host.
bool Net2Is_Away(int index);
bool Net2_Waits_For_Host(void);
// The names of those the host waits for, in the text that tells the guests, and a guest's reading of it.
std::string Net2_Away_Text(void);
void Net2_Take_Away_Text(char const * text);
// Hears the room word in Session.GPacket, in a lobby or a match.
void Net2_Hear_Room_Word(void);
// Forgets the LAN room, once another kind of game is played.
void Net2_Forget_Room(void);

int Net2FirstFreeColor(int reqcolor, int index);
bool Net2Callback(void);
bool Net2Init_Network(void);
// Writes the options string, and returns the second one when the players do not all fit (GameoptRules::Split_Roster).
std::string Net2EncodeGameopt(char *out, int size);
// Status 0 is not accepted, 1 accepted, and 2 not accepted and unable to play the host's map or game mode (kept as 0 in the
// player's status, with the report kept apart).
void Net2SetAccept(char *who, int status);
int Net2GetAccept(char *who);
int Net2SetHouseAndColor(char *who, int house, int color, unsigned int custom, int team, int start);
bool Net2Remote_Connect(void);
bool Process_Global_Packet(GlobalPacketType *packet, IPXAddressClass *address);
