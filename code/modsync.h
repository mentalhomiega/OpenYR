/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "gamedirs.h"
#include "mods.h"

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

/*
 * A mod signature names the mod folders in force, in order, each with a hash of what its mod.ini sets for a match and
 * the overlay files that mod.ini names. A joining player sends his signature to the host, who
 * refuses a player whose signature differs from his own. The empty signature means no mods, and
 * is what a build that predates this check sends.
 *
 * The text form is "folder=hhhhhhhh,folder=hhhhhhhh", the hash in eight hexadecimal digits. A
 * list too long for the packet is sent as "#count=hhhhhhhh", one hash of the whole list, which
 * still shows that two lists differ but cannot say which mods differ.
 */
namespace ModSync
{
	// The room the text form has in a packet, terminating zero included.
	constexpr std::size_t CAPACITY = 384;

	struct Entry
	{
		std::string Name;
		std::uint32_t Hash = 0;
	};

	struct Signature
	{
		std::vector<Entry> Mods;

		// Set when the list was too long to send, so that DigestCount and DigestHash stand in for the entries.
		bool IsDigest = false;
		std::uint32_t DigestCount = 0;
		std::uint32_t DigestHash = 0;
	};

	struct Difference
	{
		// Mods only this machine has, mods only the other machine has, and mods both have under
		// different contents.
		std::vector<std::string> OnlyHere;
		std::vector<std::string> OnlyThere;
		std::vector<std::string> Changed;

		// Both have the same mods but read them in a different order.
		bool OrderDiffers = false;

		// The lists differ but cannot be told apart by name.
		bool IsOpaque = false;

		bool Same(void) const;
	};

	std::uint32_t Hash_Bytes(std::uint32_t seed, void const * data, std::size_t length);
	std::uint32_t Hash_Mod(ModClass const & mod);

	Signature Describe(std::vector<ModClass> const & mods);

	// The signature of the mods in force now.
	inline Signature Describe_Active(void)
	{
		return(Describe(Active_Mods()));
	}

	std::string Encode(Signature const & signature);

	// Reads the text form. Text that is not a signature gives false, and counts as a signature
	// of no mods in the result.
	bool Decode(std::string_view text, Signature & signature);

	Difference Compare(Signature const & here, Signature const & there);

	// The names of the mods, in order, or "none". A mod found in installed goes by its title, any other by its folder's name.
	std::string List_Names(Signature const & signature, std::vector<ModClass> const & installed = {});

	// The mods of another machine's game as a game list shows them: their names, "No mods" when only this machine runs any, or
	// empty when neither does.
	std::string Game_Tag(Signature const & there, Signature const & here, std::vector<ModClass> const & installed = {});

	// Tells a player how the mods of who, such as "The host", differ from his own, naming them as List_Names does.
	std::string Describe_Difference(Difference const & difference, Signature const & here, Signature const & there, std::string const & who, std::vector<ModClass> const & installed = {});

	// The same for a message on the screen: the mods in this machine's Mods folders go by their titles.
	inline std::string Difference_Message(Signature const & here, Signature const & there, std::string const & who)
	{
		return(Describe_Difference(Compare(here, there), here, there, who, Find_Mods(Data_Directory())));
	}
}
