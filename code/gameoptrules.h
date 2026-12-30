/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "fnv.h"

#include <cstdio>
#include <cstring>
#include <string>
#include <string_view>
#include <utility>
#include <vector>


/*
 * The rules for the map description field of the public game options string. The string is a
 * comma-separated list, so a comma inside the description is written as %2C, and a percent sign
 * as %25. Other bytes, including UTF-8 text, pass through unchanged.
 */
namespace GameoptRules
{
	// The field text for a description, with every comma and percent sign escaped.
	inline std::string Escape_Description(char const * text)
	{
		std::string result;
		for (char const * cursor = text; *cursor != '\0'; cursor++) {
			if (*cursor == ',') {
				result += "%2C";
			} else if (*cursor == '%') {
				result += "%25";
			} else {
				result += *cursor;
			}
		}
		return(result);
	}

	// The name a player goes by in a LAN room. Names stand in the options string unescaped, where a comma or colon ends a field.
	inline std::string Player_Name(std::string name)
	{
		for (char & letter : name) {
			letter = letter == ',' || letter == ':' ? '-' : letter;
		}
		return(name);
	}

	// The field text for a map's digest. A loose map has none, and the readers skip an empty field, so it is sent as "-".
	inline std::string Digest_Field(char const * digest)
	{
		return(digest[0] == '\0' ? "-" : digest);
	}

	// The digest a field holds.
	inline char const * Field_Digest(char const * field)
	{
		return(std::strcmp(field, "-") == 0 ? "" : field);
	}

	// The fields of a private options packet's text: the text after its leading mark. A text with
	// no mark is empty and has no fields, so the result is still inside the terminated text.
	inline char const * Private_Fields(char const * text)
	{
		return(text[0] == '\0' ? text : text + 1);
	}

	// The description a field holds. Only %2C and %25 are decoded; any other percent sign is kept,
	// so a name from a build that does not escape still reads as it was sent.
	inline std::string Unescape_Description(char const * field)
	{
		std::string result;
		for (char const * cursor = field; *cursor != '\0'; cursor++) {
			if (cursor[0] == '%' && cursor[1] == '2' && cursor[2] == 'C') {
				result += ',';
				cursor += 2;
			} else if (cursor[0] == '%' && cursor[1] == '2' && cursor[2] == '5') {
				result += '%';
				cursor += 2;
			} else {
				result += *cursor;
			}
		}
		return(result);
	}

	// The player rows of the options string. Rows that do not fit in it go in a second string, More, which starts with 'P' and
	// the tag of all the rows. First then ends with '+' and the same tag, which a build that does not know it skips.
	struct RosterText
	{
		std::string First;
		std::string More;
	};

	// Splits the rows, each with the comma at its end, for strings that have room for first_room and more_room characters.
	// A row too long for either is left out.
	inline RosterText Split_Roster(std::vector<std::string> const & rows, std::size_t first_room, std::size_t more_room)
	{
		RosterText text;
		for (std::string const & row : rows) {
			text.First += row;
		}
		if (text.First.size() <= first_room) {
			return(text);
		}

		char tag[16];
		std::snprintf(tag, sizeof(tag), "%08x", Fnv_Add_Bytes(FNV_BASIS, text.First.data(), text.First.size()));
		std::string const mark = std::string("+") + tag;
		text.First.clear();
		text.More = std::string("P") + tag + ",";
		bool full = false;
		for (std::string const & row : rows) {
			full = full || text.First.size() + row.size() + mark.size() > first_room;
			if (!full) {
				text.First += row;
			} else if (text.More.size() + row.size() <= more_room) {
				text.More += row;
			}
		}
		text.First += mark.size() <= first_room ? mark : std::string();
		return(text);
	}

	// Puts the names of a split roster together again, in whichever order the two strings arrive.
	class RosterReaderClass
	{
		public:
			// The names of the options string, and the tag it ends with, which is empty for a whole roster.
			// True when all the names are known; they are then in Names.
			bool Take_First(std::vector<std::string> names, std::string_view tag)
			{
				First = std::move(names);
				FirstTag = tag;
				return(Is_Whole());
			}

			// The same for the names of the second string.
			bool Take_More(std::vector<std::string> names, std::string_view tag)
			{
				More = std::move(names);
				MoreTag = tag;
				return(!FirstTag.empty() && Is_Whole());
			}

			std::vector<std::string> Names(void) const
			{
				std::vector<std::string> names = First;
				if (!FirstTag.empty()) {
					names.insert(names.end(), More.begin(), More.end());
				}
				return(names);
			}

		private:
			bool Is_Whole(void) const {return(FirstTag.empty() || FirstTag == MoreTag);}

			std::vector<std::string> First;
			std::vector<std::string> More;
			std::string FirstTag;
			std::string MoreTag;
	};
}
