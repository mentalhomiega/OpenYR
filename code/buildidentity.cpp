/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "buildidentity.h"

#include "hexformat.h"
#include "strutil.h"

#include <charconv>
#include <vector>

namespace {

constexpr std::size_t MAX_ID = 56;
constexpr std::size_t MAX_NAME = 56;

// The id, two separators, ten digits, the name and the terminator.
static_assert(MAX_ID + MAX_NAME + 2 + 10 + 1 <= BUILD_IDENTITY_MAX);


std::string Printable(std::string_view text, std::size_t limit)
{
	std::string clean;
	for (char const letter : text) {
		if (letter >= ' ' && letter <= '~' && letter != ';' && clean.size() < limit) {
			clean.push_back(letter);
		}
	}
	return(clean);
}


// A build as the player reads it. The name alone does not tell two dev builds apart, so the parts of the
// id that do are added when the names are equal.
std::string Label(BuildIdentity const & build, BuildIdentity const & other)
{
	if (!build.Name.empty() && build.Name != other.Name) {
		return(build.Name);
	}
	std::string const commit = Build_Id_Commit(build.Id);
	if (commit.empty()) {
		return("an older version of OpenYR");
	}
	std::string const name = build.Name.empty() ? std::string("OpenYR") : build.Name;
	return(name + " (" + (commit != Build_Id_Commit(other.Id) ? commit : build.Id) + ")");
}

}


std::string Build_Id(std::string_view commit, bool modified, std::string_view architecture, std::uint32_t packed_version)
{
	std::string id(commit);
	if (modified) {
		id += "-modified";
	}
	return(id + "/" + std::string(architecture) + "/" + Hex_Text(packed_version, 1, true));
}


std::string Build_Id_Commit(std::string_view id)
{
	std::size_t const slash = id.find('/');
	return(slash == std::string_view::npos ? std::string() : std::string(id.substr(0, slash)));
}


std::string Build_Identity_Encode(BuildIdentity const & identity)
{
	return(Printable(identity.Id, MAX_ID) + ";" + std::to_string(identity.Time) + ";" + Printable(identity.Name, MAX_NAME));
}


BuildIdentity Build_Identity_Decode(std::string_view text)
{
	BuildIdentity identity;
	std::vector<std::string_view> const parts = Split_Views(text, ';');
	if (!parts.empty()) {
		identity.Id = Printable(parts[0], MAX_ID);
	}
	if (parts.size() > 1) {
		std::from_chars(parts[1].data(), parts[1].data() + parts[1].size(), identity.Time);
	}
	if (parts.size() > 2) {
		identity.Name = Printable(parts[2], MAX_NAME);
	}
	return(identity);
}


std::string Build_Difference_Text(BuildIdentity const & here, BuildIdentity const & there, std::string const & who)
{
	std::string const text = who + " has " + Label(there, here) + ". You have " + Label(here, there) + ". ";
	if (there.Time < here.Time) {
		return(text + who + " must update OpenYR.");
	}
	if (there.Time > here.Time) {
		return(text + "Update OpenYR to play together.");
	}
	return(text + "You both need the same version.");
}
