/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// How a LAN host answers a player who asks to join its game.

#pragma once

#include "peercheck.h"

#include <span>
#include <string>
#include <string_view>


// A person in the host's room. The host is the first.
struct LanSeat
{
	std::string_view Name;
	bool IsJoiner = false;		// The request came from this person's address.
};


enum class LanJoinAnswer
{
	ACCEPT,
	REPEAT,			// The joiner is in the room already and sent the request again.
	NAME_TAKEN,
	ROOM_FULL,
	REFUSED,		// The two games differ; Verdict says how.
};


struct LanJoinDecision
{
	LanJoinAnswer Answer = LanJoinAnswer::ACCEPT;
	PeerCheck::Verdict Verdict;
};


// Judges a request against the room, which holds at most people_cap people, and against what the host runs.
// The verdict's text is for the host, calls the joiner by name and gives a mod found in installed its title.
LanJoinDecision Lan_Judge_Join(std::span<LanSeat const> room, int people_cap, std::string_view name,
	PeerCheck::Facts const & host, PeerCheck::Facts const & joiner, std::vector<ModClass> const & installed = {});
