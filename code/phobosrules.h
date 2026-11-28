/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include <cctype>
#include <string_view>


/*
 * Decisions behind the Phobos keys that depend on numbers and flags only, apart from the objects involved, so a test
 * can run them on their own. Each key does nothing unless a mod sets it.
 */
namespace PhobosRules
{
	// The frames after this many shots of a burst under Burst.Delays: the entry for that shot, or the last entry for a
	// shot beyond the list, and 0 before the first shot. -1 keeps the stock delay, for an empty list or a negative entry.
	inline int Burst_Delay(int const * delays, int count, int shots_fired)
	{
		if (delays == nullptr || count <= 0) {
			return(-1);
		}
		if (shots_fired < 1) {
			return(0);
		}
		int const index = (shots_fired < count ? shots_fired : count) - 1;
		return(delays[index] < 0 ? -1 : delays[index]);
	}

	// The kinds of target a Phobos affected-target list names (CanTarget and its kin).
	enum AffectedTarget : unsigned {
		TARGET_NONE = 0x00,
		TARGET_LAND = 0x01,
		TARGET_WATER = 0x02,
		TARGET_EMPTY = 0x04,
		TARGET_INFANTRY = 0x08,
		TARGET_UNITS = 0x10,
		TARGET_BUILDINGS = 0x20,
		TARGET_AIRCRAFT = 0x40,
		TARGET_CELLS = TARGET_LAND | TARGET_WATER,
		TARGET_CONTENTS = TARGET_EMPTY | TARGET_INFANTRY | TARGET_UNITS | TARGET_BUILDINGS | TARGET_AIRCRAFT,
		TARGET_ALL = 0xFF
	};

	// The houses a Phobos affected-house list names, as seen from the house that acts.
	enum AffectedHouse : unsigned {
		HOUSE_NONE = 0x0,
		HOUSE_OWNER = 0x1,
		HOUSE_ALLIES = 0x2,
		HOUSE_ENEMIES = 0x4,
		HOUSE_NEUTRAL = 0x8,
		HOUSE_ALL = 0xF
	};

	struct FlagName {
		char const * Name;
		unsigned Value;
	};

	inline constexpr FlagName TARGET_NAMES[] = {
		{"land", TARGET_LAND}, {"water", TARGET_WATER}, {"empty", TARGET_EMPTY}, {"infantry", TARGET_INFANTRY},
		{"units", TARGET_UNITS}, {"buildings", TARGET_BUILDINGS}, {"aircraft", TARGET_AIRCRAFT},
		{"all", TARGET_ALL}, {"none", TARGET_NONE}
	};

	inline constexpr FlagName HOUSE_NAMES[] = {
		{"owner", HOUSE_OWNER}, {"self", HOUSE_OWNER}, {"allies", HOUSE_ALLIES}, {"ally", HOUSE_ALLIES},
		{"enemies", HOUSE_ENEMIES}, {"enemy", HOUSE_ENEMIES}, {"neutral", HOUSE_NEUTRAL},
		{"team", HOUSE_OWNER | HOUSE_ALLIES}, {"others", HOUSE_ALLIES | HOUSE_ENEMIES},
		{"all", HOUSE_ALL}, {"none", HOUSE_NONE}
	};

	inline bool Same_Name(std::string_view text, char const * name)
	{
		std::string_view const other(name);
		if (text.size() != other.size()) {
			return(false);
		}
		for (size_t i = 0; i < text.size(); i++) {
			if (std::tolower((unsigned char)text[i]) != std::tolower((unsigned char)other[i])) {
				return(false);
			}
		}
		return(true);
	}

	// The flags a comma-separated list of names sets, the names matched without regard to case. A name the table
	// lacks adds nothing and clears ok; an empty item is skipped.
	template<size_t N>
	unsigned Parse_Flags(std::string_view text, FlagName const (&names)[N], bool & ok)
	{
		unsigned flags = 0;
		ok = true;
		while (!text.empty()) {
			size_t const comma = text.find(',');
			std::string_view item = text.substr(0, comma);
			text = comma == std::string_view::npos ? std::string_view() : text.substr(comma + 1);
			while (!item.empty() && std::isspace((unsigned char)item.front())) {
				item.remove_prefix(1);
			}
			while (!item.empty() && std::isspace((unsigned char)item.back())) {
				item.remove_suffix(1);
			}
			if (item.empty()) {
				continue;
			}
			bool matched = false;
			for (FlagName const & entry : names) {
				if (Same_Name(item, entry.Name)) {
					flags |= entry.Value;
					matched = true;
					break;
				}
			}
			if (!matched) {
				ok = false;
			}
		}
		return(flags);
	}

	// Whether an affected-target list allows a cell. An empty cell needs empty when explicit_empty is set. Land or
	// water in the list limits the cell to that kind; a list with neither allows any cell it allows at all.
	inline bool Cell_Allowed(unsigned allowed, bool has_techno, bool water, bool explicit_empty)
	{
		if (allowed == TARGET_ALL) {
			return(true);
		}
		if (explicit_empty && !has_techno && (allowed & TARGET_EMPTY) == 0) {
			return(false);
		}
		if ((allowed & TARGET_CELLS) != 0) {
			return((allowed & (water ? TARGET_WATER : TARGET_LAND)) != 0);
		}
		return(allowed != TARGET_NONE);
	}

	// The kinds of object Techno_Allowed tells apart.
	enum TargetKind {
		KIND_INFANTRY,
		KIND_UNIT,
		KIND_AIRCRAFT,
		KIND_BUILDING
	};

	// Whether an affected-target list allows an object of this kind. An aircraft counts as a unit unless
	// aircraft_separately is set.
	inline bool Techno_Allowed(unsigned allowed, TargetKind kind, bool aircraft_separately)
	{
		if (allowed == TARGET_ALL) {
			return(true);
		}
		switch (kind) {
			case KIND_INFANTRY:
				return((allowed & TARGET_INFANTRY) != 0);
			case KIND_UNIT:
				return((allowed & TARGET_UNITS) != 0);
			case KIND_AIRCRAFT:
				return((allowed & (aircraft_separately ? TARGET_AIRCRAFT : TARGET_UNITS)) != 0);
			case KIND_BUILDING:
				return((allowed & TARGET_BUILDINGS) != 0);
		}
		return(false);
	}

	// Whether an affected-house list allows a target house. neutral allows a MultiplayPassive house whatever else it
	// is; otherwise the target is the owner, an ally or an enemy, in that order.
	inline bool House_Allowed(unsigned flags, bool same_house, bool target_neutral, bool allied)
	{
		if (flags == HOUSE_ALL) {
			return(true);
		}
		if (same_house) {
			return((flags & HOUSE_OWNER) != 0);
		}
		if (target_neutral && (flags & HOUSE_NEUTRAL) != 0) {
			return(true);
		}
		if (allied) {
			return((flags & HOUSE_ALLIES) != 0);
		}
		return((flags & HOUSE_ENEMIES) != 0);
	}
}
