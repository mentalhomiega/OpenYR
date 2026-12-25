/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include <cstring>
#include <string>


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
}
