/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "lanjoin.h"

#include "gameoptrules.h"

#include <algorithm>


LanJoinDecision Lan_Judge_Join(std::span<LanSeat const> room, int people_cap, std::string_view name,
	PeerCheck::Facts const & host, PeerCheck::Facts const & joiner, std::vector<ModClass> const & installed)
{
	// A comma or colon ends a field of the options text, so such a name would shift every field after it. Our own rooms send none.
	if (name.empty() || GameoptRules::Player_Name(std::string(name)) != name) {
		return{LanJoinAnswer::NAME_TAKEN, {}};
	}

	auto const same = std::find_if(room.begin(), room.end(), [name](LanSeat const & seat) {return(seat.Name == name);});
	if (same != room.end()) {
		bool const repeat = same != room.begin() && same->IsJoiner;
		return{repeat ? LanJoinAnswer::REPEAT : LanJoinAnswer::NAME_TAKEN, {}};
	}
	if (static_cast<int>(room.size()) >= people_cap) {
		return{LanJoinAnswer::ROOM_FULL, {}};
	}

	PeerCheck::Verdict const verdict = PeerCheck::Judge(host, joiner, std::string(name), installed);
	return{verdict.Differs == PeerCheck::Level::SAME ? LanJoinAnswer::ACCEPT : LanJoinAnswer::REFUSED, verdict};
}
