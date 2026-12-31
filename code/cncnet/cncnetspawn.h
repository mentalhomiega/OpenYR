/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Turns a started CnCNet room into the SPAWN.INI the game reads with -SPAWN.
// The host settles every random choice and every tunnel number before the
// start, so each player writes the same match from the same start message.

#pragma once

#include "cncnet/cncnetroom.h"
#include "computerai.h"
#include "computerseats.h"
#include "nettiming.h"

#include <cstdint>
#include <map>
#include <random>
#include <string>
#include <vector>


// The names of the room options. The room sends them as keys of its options map, so the spelling is part of the room protocol.
inline constexpr char const * CNCNET_OPTION_MAP = "Map";
inline constexpr char const * CNCNET_OPTION_MAP_NAME = "MapName";
inline constexpr char const * CNCNET_OPTION_MAP_SHA1 = "MapSHA1";
inline constexpr char const * CNCNET_OPTION_BASES = "Bases";
inline constexpr char const * CNCNET_OPTION_CRATES = "Crates";
inline constexpr char const * CNCNET_OPTION_SHORT_GAME = "ShortGame";
inline constexpr char const * CNCNET_OPTION_ALLIES = "Allies";
inline constexpr char const * CNCNET_OPTION_HARV_TRUCE = "HarvTruce";
inline constexpr char const * CNCNET_OPTION_FOG_OF_WAR = "FogOfWar";
inline constexpr char const * CNCNET_OPTION_BRIDGES = "Bridges";
inline constexpr char const * CNCNET_OPTION_MULTI_ENGINEER = "MultiEngineer";
inline constexpr char const * CNCNET_OPTION_MCV_REDEPLOY = "MCVRedeploy";
inline constexpr char const * CNCNET_OPTION_SUPERWEAPONS = "SuperWeapons";
inline constexpr char const * CNCNET_OPTION_BUILD_OFF_ALLY = "BuildOffAlly";
inline constexpr char const * CNCNET_OPTION_GAME_SPEED = "GameSpeed";
inline constexpr char const * CNCNET_OPTION_AI_PLAYERS = "AIPlayers";
inline constexpr char const * CNCNET_OPTION_AI_DIFFICULTY = "AIDifficulty";
inline constexpr char const * CNCNET_OPTION_UNIT_COUNT = "UnitCount";
inline constexpr char const * CNCNET_OPTION_TECH_LEVEL = "TechLevel";
inline constexpr char const * CNCNET_OPTION_CREDITS = "Credits";
// The Computer AI setting as ComputerAIChoiceType text; absent for Classic, so such a room sends the text it always has.
inline constexpr char const * CNCNET_OPTION_COMPUTER_AI = "ComputerAI";
// The computer players' difficulties, countries, colors, teams and starts as Computer_Seats_Text; absent when all are at the default.
inline constexpr char const * CNCNET_OPTION_COMPUTER_SEATS = "AISeats";
// The seats the host added past the map's numbered starts; absent when none, so a room that adds none sends the text it always has.
inline constexpr char const * CNCNET_OPTION_EXTRA_SEATS = "ExtraSeats";
// 0 when the host keeps spectators out of the room; absent (the text a room always had) allows them.
inline constexpr char const * CNCNET_OPTION_SPECTATORS = "Spectators";
// Late_Spectator_Text of the host's choice; absent when nobody may watch the running match.
inline constexpr char const * CNCNET_OPTION_LATE_SPECTATORS = "LateSpectators";
// The frames between the match's timed saves, from the host's Autosave setting; absent when the host makes none.
inline constexpr char const * CNCNET_OPTION_AUTOSAVE = "AutoSave";
// A mod's declared lobby (docs/LOBBY_MODES.md): the chosen mode's name, the choice by name (a token for each option the
// host set), and the declaration's signature and counts for the log. LobbyValues is the earlier, positional form.
inline constexpr char const * CNCNET_OPTION_LOBBY_MODE = "LobbyMode";
inline constexpr char const * CNCNET_OPTION_LOBBY_VALUES = "LobbyValues";
inline constexpr char const * CNCNET_OPTION_LOBBY_CHOICE = "LobbyChoice";
inline constexpr char const * CNCNET_OPTION_LOBBY_SIGNATURE = "LobbySig";

// The longest player name a start message may hold, in bytes: the most the game keeps of a name.
inline constexpr std::size_t CNCNET_MAX_SEAT_NAME = 63;


// The Computer AI setting of the room's options, which is Classic without one.
inline ComputerAIChoiceType CnCNet_Computer_AI(std::map<std::string, std::string> const & options)
{
	auto const found = options.find(CNCNET_OPTION_COMPUTER_AI);
	return(found == options.end() ? ComputerAIChoiceType() : ComputerAIChoiceType::From_Text(found->second));
}


// What a mod's declared lobby adds to a match: the launch keys the host's choice writes for the map, which replace the
// room's own values of the same keys, and the choice itself, which the match's [LobbyChoice] section carries so that
// the mode's overlays apply when the scenario is read.
struct CnCNetLobbyLaunchType
{
	std::vector<std::pair<std::string, std::string>> Keys;
	std::string Mode;
	std::vector<std::pair<std::string, int>> Values;
	// The computer players as the match plays them, on a co-op or challenge map the ones it fixes, the people's allies
	// first. The launch file seats them after the people, in place of the room's AI players.
	ComputerSeatListType Computers;
};


struct CnCNetMatchSeatType
{
	std::string Name;
	int Side = 0;           // Country index in the rules.
	int Color = 0;
	int Start = -1;         // -1 lets the game place the player.
	int Team = -1;
	uint32_t TunnelId = 0;
};


struct CnCNetMatchType
{
	int Seed = 0;
	std::string TunnelHost;
	uint16_t TunnelPort = 0;
	// The host's estimate of the players' round trip in milliseconds, for the start look-ahead; 0 when it has none.
	int RoundTripMS = 0;
	std::vector<CnCNetMatchSeatType> Seats;     // In the room's player order; the host is first.
};


// The computer players' own choices in the room's options.
inline ComputerSeatListType CnCNet_Computer_Seats(std::map<std::string, std::string> const & options)
{
	ComputerSeatListType seats;
	auto const found = options.find(CNCNET_OPTION_COMPUTER_SEATS);
	if (found != options.end()) {
		Computer_Seats_From_Text(found->second, seats);
	}
	return(seats);
}


// Settles the room's random sides, colours and starts, none of them one a computer player holds, and draws a seed and a
// tunnel number per player. sides lists the countries a random side may
// become; starts lists the map's start positions.
// side_weights, when it has one entry for each side, weights the pick for a Random seat (Ares RandomSelectionWeight).
CnCNetMatchType CnCNet_Settle_Match(std::vector<CnCNetRoomPlayerType> const & players, std::vector<int> const & sides,
	int colors, std::vector<int> const & starts, std::string const & tunnel_host, uint16_t tunnel_port, std::mt19937 & random,
	std::vector<int> const & side_weights = {}, ComputerSeatListType const & computers = {});

std::map<std::string, std::string> CnCNet_Match_Info(CnCNetMatchType const & match);

// Reads a start message. False when a field is missing or the seat lists differ in length.
bool CnCNet_Read_Match(std::map<std::string, std::string> const & info, CnCNetMatchType & match);

// The SPAWN.INI text for one player of the match, with the room's options.
// bridge_port is the loopback port of that player's tunnel bridge. Numeric options are held to the lobby's ranges,
// with credits and tech level capped by limits. adaptive_timing picks the adaptive network timing; false plays gamemd's.
// A host who chose a send period and no look-ahead gets the measured look-ahead (MeasuredMaxAhead=yes), started from
// the match's RoundTripMS when it has one.
std::string CnCNet_Spawn_Ini(CnCNetMatchType const & match, std::map<std::string, std::string> const & options,
	std::string const & own_name, uint16_t bridge_port, CnCNetRuleLimitsType const & limits, bool adaptive_timing = true,
	CnCNetLobbyLaunchType const & lobby = CnCNetLobbyLaunchType());

// The network choices in a room's options (FrameSendRate, MaxAhead and Protocol). A key that is absent or out of
// range is no choice, so a room that never set one gives the defaults.
NetTiming::HostNetworkOptions CnCNet_Network_Options(std::map<std::string, std::string> const & options);

// True when the host's choice leaves the look-ahead to the measured round trip: a send period, no look-ahead, protocol 2.
bool CnCNet_Measured_Max_Ahead(NetTiming::HostNetworkOptions const & network);

// The room option keys that hold these choices; a default value has no key.
std::map<std::string, std::string> CnCNet_Network_Option_Values(NetTiming::HostNetworkOptions const & network);
