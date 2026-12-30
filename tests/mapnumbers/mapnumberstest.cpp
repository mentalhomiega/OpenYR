/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/


#include <cassert>

#include "mapnumbers.h"
#include "mapvariables.h"

#include "documentednumbers.h"

#include "taction.hh"
#include "tevent.hh"
#include "tmission.hh"

#include <climits>
#include <cstdio>
#include <span>


static int Failures = 0;


static void Expect(bool condition, char const * kind, int number, char const * what)
{
	if (!condition) {
		std::printf("FAIL: %s %d %s\n", kind, number, what);
		Failures++;
	}
}


static DocumentedType const * Find_Documented(std::span<DocumentedType const> documented, int number)
{
	for (DocumentedType const & range : documented) {
		if (number >= range.First && number <= range.Last) {
			return(&range);
		}
	}
	return(nullptr);
}


/// <summary>
/// Compares what the engine calls its own with the documented numbers, in both directions.
/// </summary>
/// <param name="own_count">The count of the engine's own enumeration, whose numbers all run.</param>
static void Compare(char const * kind, std::span<DocumentedType const> documented, std::span<MapNumbers::RangeType const> ranges, int own_count)
{
	for (DocumentedType const & entry : documented) {
		for (int number = entry.First; number <= entry.Last; number++) {
			if (number < own_count) {
				Expect(entry.Support == RUNS, kind, number, "runs, but the documented list calls it otherwise");
				continue;
			}
			MapNumbers::RangeType const * range = MapNumbers::Find(ranges, number);
			Expect(range != nullptr, kind, number, "is documented, but the engine does not name it");
			Expect(range == nullptr || range->Support == entry.Support, kind, number, "has another support in the engine than in the documented list");
		}
	}
	for (MapNumbers::RangeType const & range : ranges) {
		Expect(range.First >= own_count, kind, range.First, "lies in the engine's own enumeration as well");
		for (int number = range.First; number <= range.Last; number++) {
			Expect(Find_Documented(documented, number) != nullptr, kind, number, "is named by the engine, but not documented");
			Expect(MapNumbers::Find(ranges, number) == &range, kind, number, "is named twice");
		}
	}
}


static void Expect_Value(int operation, int value, int operand, int expected)
{
	Expect(MapVariables::Operate(operation, value, operand) == expected, "variable operation", operation, "gives another number");
}


static void Test_Variables(void)
{
	Expect_Value(0, 7, 3, 3);
	Expect_Value(1, 7, 3, 10);
	Expect_Value(2, 7, 9, -2);
	Expect_Value(3, 7, -3, -21);
	Expect_Value(4, -7, 2, -3);
	Expect_Value(5, -7, 2, -1);
	Expect_Value(6, 3, 4, 48);
	Expect_Value(7, -16, 2, -4);
	Expect_Value(8, 5, 0, -6);
	Expect_Value(9, 6, 3, 5);
	Expect_Value(10, 6, 3, 7);
	Expect_Value(11, 6, 3, 2);

	// The cases that would stop the program or differ between machines.
	Expect_Value(1, INT_MAX, 1, INT_MIN);
	Expect_Value(3, INT_MAX, 2, -2);
	Expect_Value(4, 7, 0, 7);
	Expect_Value(4, INT_MIN, -1, INT_MIN);
	Expect_Value(5, 7, 0, 7);
	Expect_Value(5, INT_MIN, -1, 0);
	Expect_Value(6, 1, 33, 2);
	Expect(!MapVariables::Is_Operation(12) && !MapVariables::Is_Operation(-1), "variable operation", 12, "is taken for one");

	bool const greater[] = {true, false, false, true, false, true};
	bool const equal[] = {false, false, true, true, true, true};
	for (int comparison = 0; comparison < MapVariables::COMPARISON_COUNT; comparison++) {
		Expect(MapVariables::Compare(comparison, 3, 1) == greater[comparison], "variable comparison", comparison, "of 3 and 1 is wrong");
		Expect(MapVariables::Compare(comparison, 3, 3) == equal[comparison], "variable comparison", comparison, "of 3 and 3 is wrong");
	}
	Expect(!MapVariables::Compare(5, 4, 3), "variable comparison", 5, "finds a common bit in 4 and 3");
}


int main(void)
{
	Compare("trigger action", DocumentedActions, MapNumbers::PhobosActions, TACTION_COUNT);
	Compare("trigger event", DocumentedEvents, MapNumbers::PhobosEvents, TEVENT_COUNT);
	Compare("script line", DocumentedScriptLines, MapNumbers::PhobosScriptLines, TMISSION_COUNT);
	Test_Variables();

	Expect(MapNumbers::Describe(MapNumbers::PhobosActions, 800) == "800 (Create Banner with Local Variable)", "trigger action", 800, "is described otherwise");
	Expect(MapNumbers::Describe(MapNumbers::PhobosActions, 9936) == "9936", "trigger action", 9936, "is described otherwise");

	if (Failures == 0) {
		std::printf("mapnumbers: ok\n");
	}
	return(Failures == 0 ? 0 : 1);
}
