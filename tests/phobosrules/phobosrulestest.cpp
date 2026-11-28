/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Holds the Phobos decisions in phobosrules.h to what the manual pages describe.
//
// Needs no game data.

#include "phobosrules.h"

#include <cstdio>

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


void Test_Burst_Delay(void)
{
	int const one[] = {10};
	Check(PhobosRules::Burst_Delay(one, 1, 1) == 10, "one delay applies after the first shot");
	Check(PhobosRules::Burst_Delay(one, 1, 4) == 10, "the last delay repeats for later shots");
	Check(PhobosRules::Burst_Delay(one, 1, 0) == 0, "a list gives no wait before the first shot");

	int const list[] = {2, -1, 7};
	Check(PhobosRules::Burst_Delay(list, 3, 1) == 2, "the first entry follows the first shot");
	Check(PhobosRules::Burst_Delay(list, 3, 2) == -1, "a negative entry keeps the stock delay for its shot");
	Check(PhobosRules::Burst_Delay(list, 3, 3) == 7, "the third entry follows the third shot");
	Check(PhobosRules::Burst_Delay(list, 3, 9) == 7, "a shot beyond the list uses the last entry");

	Check(PhobosRules::Burst_Delay(nullptr, 0, 1) == -1, "an empty list keeps the stock delay");

	int const zero[] = {0};
	Check(PhobosRules::Burst_Delay(zero, 1, 1) == 0, "a delay of 0 is kept");
}


void Test_Affected_Lists(void)
{
	using namespace PhobosRules;
	bool ok = false;
	Check(Parse_Flags("units, Infantry", TARGET_NAMES, ok) == (TARGET_UNITS | TARGET_INFANTRY) && ok, "a target list joins its names, in any case");
	Check(Parse_Flags("all", TARGET_NAMES, ok) == TARGET_ALL, "all names every target");
	Check(Parse_Flags("none", TARGET_NAMES, ok) == TARGET_NONE && ok, "none names nothing");
	Check(Parse_Flags("land,tanks", TARGET_NAMES, ok) == TARGET_LAND && !ok, "an unknown name adds nothing and is reported");
	Check(Parse_Flags("team", HOUSE_NAMES, ok) == (HOUSE_OWNER | HOUSE_ALLIES), "team is the owner and its allies");
	Check(Parse_Flags("others", HOUSE_NAMES, ok) == (HOUSE_ALLIES | HOUSE_ENEMIES), "others is allies and enemies");
	Check(Parse_Flags("self,enemy", HOUSE_NAMES, ok) == (HOUSE_OWNER | HOUSE_ENEMIES), "self and enemy are aliases");
}


void Test_Target_Filters(void)
{
	using namespace PhobosRules;
	unsigned const units_infantry = TARGET_UNITS | TARGET_INFANTRY;
	Check(!Cell_Allowed(units_infantry, false, false, true), "a list without empty refuses an empty cell");
	Check(Cell_Allowed(units_infantry, true, false, true), "a list without land or water allows an occupied cell");
	Check(Cell_Allowed(units_infantry, true, true, true), "a list without land or water allows an occupied water cell");
	Check(!Cell_Allowed(TARGET_LAND | TARGET_UNITS, true, true, true), "land alone refuses a water cell");
	Check(Cell_Allowed(TARGET_WATER | TARGET_EMPTY, false, true, true), "water and empty allow an empty water cell");
	Check(!Cell_Allowed(TARGET_NONE, true, false, false), "none refuses every cell");

	Check(Techno_Allowed(units_infantry, KIND_INFANTRY, false), "infantry is allowed by infantry");
	Check(!Techno_Allowed(units_infantry, KIND_BUILDING, false), "a structure needs buildings");
	Check(Techno_Allowed(units_infantry, KIND_AIRCRAFT, false), "an aircraft counts as a unit");
	Check(!Techno_Allowed(units_infantry, KIND_AIRCRAFT, true), "an aircraft counted apart needs aircraft");
	Check(!Techno_Allowed(TARGET_LAND, KIND_UNIT, false), "a list of cells only refuses every object");

	Check(House_Allowed(HOUSE_ENEMIES, false, false, false), "enemies allows an enemy");
	Check(!House_Allowed(HOUSE_ENEMIES, false, false, true), "enemies refuses an ally");
	Check(!House_Allowed(HOUSE_ENEMIES, true, false, true), "enemies refuses the owner");
	Check(House_Allowed(HOUSE_NEUTRAL, false, true, true), "neutral allows a neutral house even when allied");
	Check(House_Allowed(HOUSE_ENEMIES, false, true, false), "a neutral enemy is still an enemy");
	Check(House_Allowed(HOUSE_OWNER, true, true, true), "owner allows the owner");
}

}


int main(void)
{
	Test_Burst_Delay();
	Test_Affected_Lists();
	Test_Target_Filters();

	std::printf("%d of %d checks passed\n", Checked - Failures, Checked);
	return(Failures == 0 ? 0 : 1);
}
