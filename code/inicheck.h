/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include <istream>
#include <map>
#include <set>
#include <stop_token>
#include <string>
#include <string_view>
#include <utility>
#include <vector>


/*
 * Checks INI text against the catalog of keys the engine reads and reports keys it does not
 * read and values it cannot parse. It only reports: it never changes how the engine reads a
 * value. It needs no engine state, so a tool or a test can run it on its own.
 */
namespace IniCheck
{
	// The value forms the checker can test. Other forms, such as names of other types, are not
	// checked.
	enum class ValueKind {
		OTHER,
		BOOLEAN,
		INTEGER,
		FLOAT,
		POINT2,
		POINT3,
		COLOR,
		INTEGER_LIST,
		SEQUENCE,
	};

	ValueKind Kind_From_Name(std::string_view value_type);
	bool Value_Fits(ValueKind kind, std::string_view value);

	// Where the engine reads one key. A literal section has a Section name; an object section
	// has none and lists the type kinds whose sections hold the key, such as "UnitType".
	struct KeyScope {
		std::string File;
		std::string Section;
		std::vector<std::string> AppliesTo;
		ValueKind Kind = ValueKind::OTHER;
	};

	// A key name the engine builds from a number, written as "Weapon{1-18}" or "DockingOffset{0-}"
	// with an open upper end. A key the engine builds from a name it reads elsewhere, such as an
	// armor type, is written "Versus.{*}": the star stands for one or more characters other than a dot. It matches the number as the engine prints it, so "Weapon01" does
	// not match "Weapon{1-18}". A lower bound written with leading zeros, as in "Tile{01-}Anim",
	// stands for a number the engine prints with that many digits at least ("%02d"): it matches
	// "Tile01Anim" and "Tile12Anim" but not "Tile1Anim".
	struct KeyPattern {
		std::string Prefix;
		std::string Suffix;
		long Low = 0;
		long High = -1;
		int Width = 0;
		bool Any = false;

		static bool Parse(std::string const & text, KeyPattern & pattern);
		bool Matches(std::string_view key) const;
	};

	class Catalog
	{
		public:
			bool Load(std::istream & in, std::string & error);
			void Add(std::string const & key, KeyScope scope);
			std::vector<KeyScope> const * Find(std::string const & key) const;
			std::vector<KeyScope const *> Find_All(std::string const & key) const;
			std::string Find_Other_Case(std::string const & key) const;
			bool Has_Section(std::string const & file, std::string const & section) const;
			std::size_t Count(void) const { return(Keys.size() + Patterns.size()); }

		private:
			std::map<std::string, std::vector<KeyScope>> Keys;
			std::vector<std::pair<KeyPattern, KeyScope>> Patterns;
			std::set<std::string> Sections;
	};

	enum class FindingType {
		UNKNOWN_KEY,
		WRONG_CASE,
		BAD_VALUE,
	};

	struct Finding {
		FindingType Type = FindingType::UNKNOWN_KEY;
		int Line = 0;
		std::string Section;
		std::string Key;
		std::string Value;
		std::string Detail;

		// The type kinds the checker placed the section as, such as "UnitType" or "WarheadType", and
		// empty for a literal section such as [General].
		std::string Kinds;
	};

	struct Report {
		std::vector<Finding> Findings;
		std::vector<std::string> UncheckedSections;
	};

	// A check asked to stop gives the report as far as it came.
	Report Check_Rules(Catalog const & catalog, std::string_view text, std::string const & file = "rules.ini", std::stop_token stop = {});
	Report Check_Rules_Overlay(Catalog const & catalog, std::string_view text, std::string_view rules, std::stop_token stop = {});
	Report Check_Map(Catalog const & catalog, std::string_view text, std::string_view rules, std::stop_token stop = {});
	Report Check_Art(Catalog const & catalog, std::string_view text, std::string_view rules, std::stop_token stop = {});
	Report Check_Theater(Catalog const & catalog, std::string_view text);
	std::string Format(Finding const & finding);
}
