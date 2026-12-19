/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Pins the Force start question: its text for one, two, three and many names, which players a start may name, and how the
// open question follows the list of players who are not ready.

#include "forcestart.h"

#include <cstdio>

namespace {

int Failures = 0;


void Check(bool condition, char const * what)
{
	std::printf("%-76s %s\n", what, condition ? "ok" : "FAILED");
	if (!condition) {
		Failures++;
	}
}

using Names = std::vector<std::string>;

}


int main(void)
{
	Check(Force_Start_Question({"Player_"}) == "Player_ is not ready. Start anyway?", "one name");
	Check(Force_Start_Question({"Player_", "Other_"}) == "Player_ and Other_ are not ready. Start anyway?", "two names");
	Check(Force_Start_Question({"A", "B", "C"}) == "A, B and C are not ready. Start anyway?", "three names");
	Check(Force_Start_Question({"A", "B", "C", "D"}) == "A, B and 2 others are not ready. Start anyway?", "four names count the rest");
	Check(Force_Start_Question({"A", "B", "C", "D", "E", "F", "G"}) == "A, B and 5 others are not ready. Start anyway?", "seven names count the rest");

	Check(Force_Start_Covers({"A", "B"}, {"A"}), "a player who got ready is still covered");
	Check(Force_Start_Covers({"A", "B"}, {}), "nobody left is covered");
	Check(Force_Start_Covers({"Alpha"}, {"ALPHA"}), "the match ignores case");
	Check(!Force_Start_Covers({"A"}, {"A", "B"}), "a player the question did not name is not covered");
	Check(!Force_Start_Covers({}, {"A"}), "an empty question covers nobody");

	ForceStartAskClass ask;
	Check(!ask.Is_Open(), "closed at first");
	ask.Open({});
	Check(!ask.Is_Open(), "nobody to ask about stays closed");
	ask.Open({"A", "B"});
	Check(ask.Is_Open() && ask.Text() == "A and B are not ready. Start anyway?", "opens with the names");
	Check(!ask.Update({"A", "B"}, true), "an unchanged list changes nothing");
	Check(ask.Update({"A"}, true) && ask.Text() == "A is not ready. Start anyway?", "a player getting ready shortens the question");
	Check(ask.Update({"A", "C"}, true) && ask.Names() == Names({"A", "C"}) && ask.Text() == "A and C are not ready. Start anyway?",
		"a new player not ready is named");
	Check(ask.Update({"A", "C"}, false) && !ask.Is_Open(), "closes when the start can no longer be forced");
	ask.Open({"A"});
	Check(ask.Update({}, true) && !ask.Is_Open() && ask.Text().empty(), "closes when everybody is ready");
	Check(!ask.Update({"A"}, true) && !ask.Is_Open(), "a closed question stays closed");

	std::printf("%s\n", Failures == 0 ? "PASS" : "FAIL");
	return(Failures == 0 ? 0 : 1);
}
