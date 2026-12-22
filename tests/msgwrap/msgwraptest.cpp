/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "msgwrap.h"

#include <cstdio>
#include <string>
#include <vector>

namespace {

int Failures = 0;


void Check(bool condition, char const * what)
{
	std::printf("%-76s %s\n", what, condition ? "ok" : "FAILED");
	if (!condition) {
		Failures++;
	}
}


// Every character is one unit wide.
int Width_One(char32_t)
{
	return(1);
}


// The lines the message list makes of "name: text", as MessageListClass::Add_Message repeats the break.
std::vector<std::string> Lines(char const * name, std::string text, int width)
{
	std::vector<std::string> lines;
	while (!text.empty() && lines.size() < 1000) {
		std::size_t const prefix = name != nullptr ? std::string(name).size() + 2 : 0;
		std::string line = name != nullptr ? std::string(name) + ": " + text : text;
		MessageBreakType const wrap = Message_Line_Break(line, prefix, width, Width_One);
		text = line.substr(wrap.Next);
		if (wrap.Next <= prefix) {
			name = nullptr;
		}
		lines.push_back(line.substr(0, wrap.Length));
	}
	return(lines);
}

}


int main(void)
{
	Check(Lines("Bob", "hello", 20) == std::vector<std::string>({"Bob: hello"}), "a line that fits is left whole");
	Check(Lines("Bob", "hello big world", 14) == std::vector<std::string>({"Bob: hello big", "Bob: world"}),
		"a long line breaks at its last space that fits");
	Check(Lines(nullptr, "abcdefgh", 3) == std::vector<std::string>({"abc", "def", "gh"}), "a word wider than the line is cut");

	std::vector<std::string> lines = Lines("Bob", std::string(12, 'W'), 10);
	Check(lines == std::vector<std::string>({"Bob: WWWWW", "Bob: WWWWW", "Bob: WW"}),
		"a text without spaces is not broken at the space after the name");
	lines = Lines("Yuri Prime", std::string(6, 'W'), 15);
	Check(lines == std::vector<std::string>({"Yuri Prime: WWW", "Yuri Prime: WWW"}), "a name with a space is not broken");
	lines = Lines("LongPlayerName1", "WWWWW", 10);
	Check(lines == std::vector<std::string>({"LongPlayerName1:", "WWWWW"}), "a name as wide as the line stands on its own");

	// Three bytes each, the first of which is negative as a signed char.
	std::string const han = "\xE4\xB8\xAD\xE6\x96\x87\xE6\xB6\x88\xE6\x81\xAF\xE5\xBE\x88";
	lines = Lines(nullptr, han, 2);
	std::string joined;
	for (std::string const & line : lines) {
		joined += line;
	}
	Check(lines.size() == 3 && joined == han, "no character is lost at a break without a space");

	std::printf("%s\n", Failures == 0 ? "PASS" : "FAIL");
	return(Failures == 0 ? 0 : 1);
}
