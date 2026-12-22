/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// How the players of a network game tell their builds apart. The LAN lobby, the peer check of a
// launch-file match and the CnCNet room all compare the same id; docs/NETCODE.md describes the rule.

#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>


struct BuildIdentity
{
	std::string Id;				// Build_Id's text; empty for a build that sends none, which is Beta 37 or older.
	std::uint32_t Time = 0;		// When the commit was made, in seconds since 1970; 0 for a build that sends none, which is Beta 37 or older.
	std::string Name;			// What a player calls the build, such as "Beta 37.1".

	bool Same_Build(BuildIdentity const & other) const {return(Id == other.Id);}
};


// The room a network packet gives to an encoded identity, terminating zero included.
constexpr std::size_t BUILD_IDENTITY_MAX = 128;

// The build id players compare: "<commit>/<architecture>/<packed version in hex>", with "-modified" after
// the commit when tracked files differ from it.
std::string Build_Id(std::string_view commit, bool modified, std::string_view architecture, std::uint32_t packed_version);

// The commit of a build id, with its "-modified" mark. Empty for any other text, such as the display version
// that builds before the id announced.
std::string Build_Id_Commit(std::string_view id);

// The identity as "<id>;<time>;<name>", always shorter than BUILD_IDENTITY_MAX.
std::string Build_Identity_Encode(BuildIdentity const & identity);

// Reads an encoded identity, whose time and name may be missing. Anything but printable ASCII is dropped, since
// the text comes from another player.
BuildIdentity Build_Identity_Decode(std::string_view text);

// Tells the player of `here` which two builds met and who has to update. `who` begins a sentence, such as
// "The host" or a player's name. A build that sent no time counts as the older one.
std::string Build_Difference_Text(BuildIdentity const & here, BuildIdentity const & there, std::string const & who);
