/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// A CnCNet game room shown on the multiplayer setup screen.

#pragma once

#include <string>

class CnCNetSessionClass;
class CnCNetTunnelChoiceClass;


struct UICnCNetRoomSetupType
{
	bool Host = false;
	std::string Nick;
	std::string Channel;
	std::string HostNick;           // Guests only.
	std::string Password;
	std::string RoomName;           // The name the game list shows; the room screen's title. Guests take it from the listing they joined.
	std::string GameVersion;
	std::string BroadcastChannel;
	std::string Tunnel;             // A relay to use whatever the tunnel list says, as host:port; hosts only unless it is on this machine, which guests accept too. Empty picks one from the list.
	CnCNetTunnelChoiceClass const * Choice = nullptr;   // The tunnels from the list; guests accept a match only on one of these.
	std::string Map;                // Hosts only; a map file to start the room on, or empty for the last one.
	std::string Notice;             // Hosts only; said in the room when players join, once for those who join together.
	std::string MatchArguments;     // Added to the command line of the copy that plays the match.
};


struct UICnCNetRoomResult
{
	bool Started = false;
	std::string Reason;             // Why the room closed or how the match went, for the lobby chat.
};


// Joins or hosts the room and runs the setup screen until the room closes, the
// player leaves it, or a match the host starts has ended. The session must be
// connected.
UICnCNetRoomResult UI_CnCNet_Room_Dialog(CnCNetSessionClass & session, UICnCNetRoomSetupType const & setup);


// Asks the host of a running match to let us watch it, and shows it in a second copy of the game until the player leaves.
// Setup names the host, the room and its password. Returns the line for the lobby chat, empty when the player cancelled.
std::string UI_CnCNet_Watch(CnCNetSessionClass & session, UICnCNetRoomSetupType const & setup);
