/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// What a late spectator and the host of a running CnCNet match say to each other over the chat network, in private messages
// that only these two get. The match itself goes through the tunnel (watchrelay.h). docs/REPLAYS.md describes the whole way.

#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>


inline constexpr char const * CNCNET_WATCH_REQUEST = "OYRWATCH";
inline constexpr char const * CNCNET_WATCH_ANSWER = "OYRWATCHA";


struct CnCNetWatchRequestType
{
	std::string Channel;		// The room's.
	uint32_t TunnelId = 0;		// The number the spectator has at the tunnel.
	uint32_t Nonce = 0;			// Drawn anew for each request.
	std::string Proof;			// That the sender knows the room's password.

	bool operator==(CnCNetWatchRequestType const &) const = default;
};


enum class CnCNetWatchVerdict : uint8_t
{
	WELCOME,
	NOT_SERVED,			// No match runs in the room, or the host lets nobody in.
	WRONG_PASSWORD,
	FULL,
	REMOVED,
	IN_MATCH,			// A player of the match may not watch it.
	COUNT
};


struct CnCNetWatchAnswerType
{
	uint32_t Nonce = 0;			// The request's.
	CnCNetWatchVerdict Verdict = CnCNetWatchVerdict::NOT_SERVED;

	// With WELCOME, the tunnel of the match and the host's number there.
	std::string TunnelHost;
	uint16_t TunnelPort = 0;
	uint32_t TunnelId = 0;

	bool operator==(CnCNetWatchAnswerType const &) const = default;
};


std::string CnCNet_Format_Watch_Request(CnCNetWatchRequestType const & request);
std::string CnCNet_Format_Watch_Answer(CnCNetWatchAnswerType const & answer);

// Nothing for a message of another revision or one that makes no sense.
std::optional<CnCNetWatchRequestType> CnCNet_Parse_Watch_Request(std::string_view text);
std::optional<CnCNetWatchAnswerType> CnCNet_Parse_Watch_Answer(std::string_view text);

// The proof of a request from that nick, which nobody else can use, and the key of the spectator's link. Neither tells the password.
std::string CnCNet_Watch_Proof(CnCNetWatchRequestType const & request, std::string_view nick, std::string_view password);
uint64_t CnCNet_Watch_Key(CnCNetWatchRequestType const & request, std::string_view password);

// What to tell a spectator who is not let in.
std::string CnCNet_Watch_Refusal(CnCNetWatchVerdict verdict);

// The digits that end the name of a room's channel. They mark the room as one of a version that serves late spectators, which
// nothing else in the game list tells. Other clients see a number.
std::string CnCNet_Watch_Room_Digits(uint32_t random);
bool CnCNet_Is_Watch_Room(std::string_view channel);
