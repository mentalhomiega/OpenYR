/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "cncnet/watchrequest.h"

#include "cncnet/cncnetsha1.h"
#include "strutil.h"

#include <algorithm>
#include <charconv>
#include <cstdio>
#include <vector>


namespace {

// Bump when a message changes. A message of another revision is not answered.
constexpr std::string_view REVISION = "1";

constexpr std::size_t PROOF_LENGTH = 40;
constexpr std::size_t MOST_CHANNEL = 100;
constexpr std::size_t MOST_HOST = 100;

// The number of a room, and the digits that follow from it.
constexpr std::size_t ROOM_DIGITS = 7;
constexpr std::size_t CHECK_DIGITS = 3;


std::string Hex(uint32_t value)
{
	char text[9];
	std::snprintf(text, sizeof(text), "%08x", static_cast<unsigned>(value));
	return(text);
}


template<class T>
bool Read_Number(std::string_view text, T & value, int base)
{
	auto const result = std::from_chars(text.data(), text.data() + text.size(), value, base);
	return(!text.empty() && result.ec == std::errc() && result.ptr == text.data() + text.size());
}


std::string Request_Digest(std::string_view purpose, CnCNetWatchRequestType const & request, std::string_view nick, std::string_view password)
{
	std::string text;
	for (std::string_view const part : {purpose, std::string_view(request.Channel), nick, password}) {
		text.append(std::to_string(part.size())).append(":").append(part);
	}
	return(CnCNet_SHA1_Hex(text + Hex(request.TunnelId) + Hex(request.Nonce)));
}


std::string Check_Digits(std::string_view digits)
{
	uint32_t number = 0;
	Read_Number(std::string_view(CnCNet_SHA1_Hex("watch" + std::string(digits))).substr(0, 7), number, 16);
	char text[CHECK_DIGITS + 1];
	std::snprintf(text, sizeof(text), "%03u", static_cast<unsigned>(number % 1000));
	return(text);
}

}


std::string CnCNet_Format_Watch_Request(CnCNetWatchRequestType const & request)
{
	return(std::string(REVISION) + ";" + request.Channel + ";" + Hex(request.TunnelId) + ";" + Hex(request.Nonce) + ";" + request.Proof);
}


std::optional<CnCNetWatchRequestType> CnCNet_Parse_Watch_Request(std::string_view text)
{
	std::vector<std::string_view> const fields = Split_Views(text, ';');
	CnCNetWatchRequestType request;
	if (fields.size() != 5 || fields[0] != REVISION || fields[1].empty() || fields[1].size() > MOST_CHANNEL
			|| !Read_Number(fields[2], request.TunnelId, 16) || request.TunnelId == 0
			|| !Read_Number(fields[3], request.Nonce, 16) || fields[4].size() != PROOF_LENGTH) {
		return(std::nullopt);
	}
	request.Channel = fields[1];
	request.Proof = fields[4];
	return(request);
}


std::string CnCNet_Format_Watch_Answer(CnCNetWatchAnswerType const & answer)
{
	std::string text = std::string(REVISION) + ";" + Hex(answer.Nonce) + ";" + std::to_string(static_cast<int>(answer.Verdict));
	if (answer.Verdict == CnCNetWatchVerdict::WELCOME) {
		text += ";" + answer.TunnelHost + ";" + std::to_string(answer.TunnelPort) + ";" + Hex(answer.TunnelId);
	}
	return(text);
}


std::optional<CnCNetWatchAnswerType> CnCNet_Parse_Watch_Answer(std::string_view text)
{
	std::vector<std::string_view> const fields = Split_Views(text, ';');
	CnCNetWatchAnswerType answer;
	int verdict = 0;
	if (fields.size() < 3 || fields[0] != REVISION || !Read_Number(fields[1], answer.Nonce, 16)
			|| !Read_Number(fields[2], verdict, 10) || verdict < 0 || verdict >= static_cast<int>(CnCNetWatchVerdict::COUNT)) {
		return(std::nullopt);
	}
	answer.Verdict = static_cast<CnCNetWatchVerdict>(verdict);
	if (answer.Verdict != CnCNetWatchVerdict::WELCOME) {
		return(answer);
	}
	if (fields.size() != 6 || fields[3].empty() || fields[3].size() > MOST_HOST || !Read_Number(fields[4], answer.TunnelPort, 10) || answer.TunnelPort == 0
			|| !Read_Number(fields[5], answer.TunnelId, 16) || answer.TunnelId == 0) {
		return(std::nullopt);
	}
	answer.TunnelHost = fields[3];
	return(answer);
}


std::string CnCNet_Watch_Proof(CnCNetWatchRequestType const & request, std::string_view nick, std::string_view password)
{
	return(Request_Digest("proof", request, nick, password));
}


uint64_t CnCNet_Watch_Key(CnCNetWatchRequestType const & request, std::string_view password)
{
	uint64_t key = 0;
	std::string const digest = Request_Digest("key", request, "", password);
	Read_Number(std::string_view(digest).substr(0, 16), key, 16);
	return(key);
}


std::string CnCNet_Watch_Refusal(CnCNetWatchVerdict verdict)
{
	switch (verdict) {
		case CnCNetWatchVerdict::WRONG_PASSWORD:
			return("The password is wrong.");
		case CnCNetWatchVerdict::FULL:
			return("The match has no room for another spectator.");
		case CnCNetWatchVerdict::REMOVED:
			return("The host removed you from this match.");
		case CnCNetWatchVerdict::IN_MATCH:
			return("A player of this match cannot watch it.");
		default:
			return("This match cannot be watched.");
	}
}


std::string CnCNet_Watch_Room_Digits(uint32_t random)
{
	char digits[ROOM_DIGITS + 1];
	std::snprintf(digits, sizeof(digits), "%07u", static_cast<unsigned>(random % 10000000u));
	return(digits + Check_Digits(digits));
}


bool CnCNet_Is_Watch_Room(std::string_view channel)
{
	std::size_t const begin = channel.find_last_not_of("0123456789") + 1;
	std::string_view const digits = channel.substr(begin);
	return(digits.size() == ROOM_DIGITS + CHECK_DIGITS && digits.substr(ROOM_DIGITS) == Check_Digits(digits.substr(0, ROOM_DIGITS)));
}
