/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Pins the escaping of a map description in the public game options string, which the host sends
// and every guest reads back. Needs no game data.

#include "gameoptrules.h"

#include <cstdio>
#include <string>

namespace {

int Failures = 0;
int Checked = 0;


void Check(bool passed, char const * what)
{
	Checked++;
	if (!passed) {
		Failures++;
		std::printf("FAILED: %s\n", what);
	}
}


void Test_Escape(void)
{
	using GameoptRules::Escape_Description;

	Check(Escape_Description("Battle Plan") == "Battle Plan", "a plain name is sent unchanged");
	Check(Escape_Description("Gate, North") == "Gate%2C North", "a comma is sent as %2C");
	Check(Escape_Description("50% Rule") == "50%25 Rule", "a percent sign is sent as %25");
	Check(Escape_Description("a;b") == "a;b", "a semicolon is sent unchanged");
	Check(Escape_Description("Gate, 50%") == "Gate%2C 50%25", "commas and percent signs are both escaped");
	Check(Escape_Description("") == "", "an empty name stays empty");
	Check(GameoptRules::Player_Name("Kim, J: 50%") == "Kim- J- 50%", "a player's name holds no comma or colon");
}


void Test_Unescape(void)
{
	using GameoptRules::Unescape_Description;

	Check(Unescape_Description("Gate%2C North") == "Gate, North", "%2C is read as a comma");
	Check(Unescape_Description("50%25 Rule") == "50% Rule", "%25 is read as a percent sign");
	Check(Unescape_Description("%252C") == "%2C", "an escaped percent sign before 2C is not read as a comma");
	Check(Unescape_Description("100%") == "100%", "a trailing percent sign is kept");
	Check(Unescape_Description("50%41") == "50%41", "a percent sign before other digits is kept");
	Check(Unescape_Description("Gate; North") == "Gate; North", "a semicolon from an older build is kept");
}


void Test_RoundTrip(void)
{
	char const * names[] = {"Gate, North", "100%, 2% more", "%2C", "plain", "Map,,,end,"};
	bool exact = true;
	for (char const * name : names) {
		std::string const field = GameoptRules::Escape_Description(name);
		exact = exact && field.find(',') == std::string::npos && GameoptRules::Unescape_Description(field.c_str()) == name;
	}
	Check(exact, "every name survives a round trip, and its field holds no comma");
}


void Test_Digest(void)
{
	using GameoptRules::Digest_Field;
	using GameoptRules::Field_Digest;

	Check(Digest_Field("") == "-", "a map with no digest is not sent as an empty field");
	Check(Digest_Field("fd/ldLFz+0=") == "fd/ldLFz+0=", "a digest is sent unchanged");
	Check(std::string(Field_Digest("-")).empty(), "the placeholder is read as no digest");
	Check(std::string(Field_Digest("fd/ldLFz+0=")) == "fd/ldLFz+0=", "a digest is read unchanged");
}


// Sixteen players with the longest names the lobby takes, 16 characters of three bytes each.
void Test_Roster(void)
{
	std::vector<std::string> names;
	std::vector<std::string> rows;
	for (int player = 0; player < 16; player++) {
		std::string name;
		for (int letter = 0; letter < 16; letter++) {
			name += player == letter ? "\xe7\x8e\x8b" : "\xe6\x9c\xac";
		}
		names.push_back(name);
		rows.push_back(name + ",10,15:ff00ff,3,15,");
	}
	GameoptRules::RosterText const text = GameoptRules::Split_Roster(rows, 899 - 250, 899);
	Check(text.First.size() <= 899 - 250 && text.More.size() <= 899 && !text.More.empty(), "a roster too long for one text is split in two that fit");
	std::string const tag = text.More.substr(1, 8);
	Check(text.More[0] == 'P' && text.First.ends_with("+" + tag), "both parts carry the tag of the whole");
	std::string all;
	for (std::string const & row : rows) {
		all += row;
	}
	Check(text.First.substr(0, text.First.size() - 9) + text.More.substr(10) == all, "no row is lost");

	std::size_t const length = all.size();
	GameoptRules::RosterText const whole = GameoptRules::Split_Roster(rows, length, 899);
	Check(whole.First == all && whole.More.empty(), "a roster that fits is sent as before");

	std::vector<std::string> const first(names.begin(), names.begin() + 9);
	std::vector<std::string> const more(names.begin() + 9, names.end());
	GameoptRules::RosterReaderClass reader;
	Check(!reader.Take_First(first, tag), "the first part alone is not the roster");
	Check(reader.Take_More(more, tag) && reader.Names() == names, "with the second part it is");
	Check(!reader.Take_First(first, "00000000"), "a second part of another roster does not complete it");
	Check(!reader.Take_More(more, tag) && reader.Take_More(more, "00000000"), "until its own arrives");
	Check(reader.Take_First(names, "") && reader.Names() == names && !reader.Take_More(more, tag), "a whole roster needs no second part");
	GameoptRules::RosterReaderClass late;
	Check(!late.Take_More(more, tag) && late.Take_First(first, tag) && late.Names() == names, "the parts may arrive in either order");
}

}


int main(void)
{
	Test_Escape();
	Test_Unescape();
	Test_RoundTrip();
	Test_Digest();
	Test_Roster();
	std::printf("%d checks, %d failed\n", Checked, Failures);
	return(Failures == 0 ? 0 : 1);
}
