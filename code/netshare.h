/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "ui/uimappins.h"
#include "dict.h"
#include "playercolor.h"
#include "globals.h"
#include "preview.h"
#include "wstring.h"

#include <string>
#include <vector>

class HouseClass;


struct NetChatLineType
{
	int Color;
	std::string Text;
};


bool Set_Scenario_Info_From_Index(int index);
void Select_Scenario_Session(int index);
int First_Available_Scenario(void);
// Whether everyone who plays this game with the same mods has the map: the file is in one of the game's archives or in an
// active mod's folder. False for a map of the player's own and for the random map, which each player makes anew.
bool Map_Is_Shipped(char const * filename);
int Find_Available_Scenario(char const * filename);
void Commit_Session_Specials(void);
void PregameSetup(void);
bool Update_Network_Dialog_Preview(void);
// Whether this machine holds the map the lobby shows, as the last Update_Network_Dialog_Preview found it. The host always does.
bool Room_Map_Is_Here(void);
// Shows the random map's picture as the network dialog preview. When the picture is missing, it calls
// Update_Network_Dialog_Preview instead.
void Show_Random_Map_Preview(void);
void Receive_Random_Map_Preview(void);
void Send_Preview_To_Guests(void);
int CountAliveTeams(HouseClass * house);

int RandomMapWaypointCount(int index);
std::vector<int> RandomMapStartPositions(int index, int limit = DEFAULT_START_WAYPOINTS);

/// Where each numbered start of the multiplayer scenario with that index lies on the map's preview picture, in numbered
/// order. Empty for a map that places none, such as a generated one, or that cannot be read.
std::vector<UIMapPinSpot> Scenario_Start_Spots(int index, int limit = DEFAULT_START_WAYPOINTS);

/// The same for the scenario with that file name, read again only when the name changes.
std::vector<UIMapPinSpot> const & Scenario_Start_Spots_Named(char const * file_name);
bool Scenario_Dialog(void);

unsigned int Wstring_Hash(Wstring & string);


void __cdecl PMessagePrintf(int color, const char * fmt, ...);

std::vector<NetChatLineType> const & Net2_Chat_Log(void);
void Net2_Clear_Chat_Log(void);

void PumpGameopts(bool, bool = false);
bool DecodePubGameopt(char * options, char * name);
void SendPublicGameopts(char const * options);
void SendPrivateGameopts(char const * player, char const * options);

// Eight hexadecimal digits, a terminator, and slack.
constexpr int RANDOM_MAP_DIGEST_SIZE = 12;

void CalcRandomMapDigest(char * digest, int bufsize);
int CreateRandomMap(void);

extern COLORREF PlayerColorTable[PLAYER_COLOR_SEATS];

/*
 * These are the predefined colors that PMessagePrintf displays its messages in.
 */
extern const COLORREF ColorSystem;
extern const COLORREF ColorUser;
extern const COLORREF ColorPriv;
extern const COLORREF ColorPrivAction;
extern const COLORREF ColorAction;
extern const COLORREF ColorOp;
extern const COLORREF ColorPaged;
extern const COLORREF ColorMe;
extern const COLORREF ColorNoJoin;


extern MapPreviewClass *MultiplayerMapPreview;

extern bool IsRandomMap;

extern int IsColorChangePending;
