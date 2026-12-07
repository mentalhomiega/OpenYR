/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "dbgprint.h"
#include "typelookup.h"

// A rules file that lacks a hard-coded type makes From_Name return -1. Find_Type must then give
// null, log the name once, and never index the list.

static std::vector<std::string> Logged;

void __cdecl DebugString(char const * format, ...)
{
	char text[256];
	va_list args;
	va_start(args, format);
	std::vsnprintf(text, sizeof(text), format, args);
	va_end(args);
	Logged.push_back(text);
}

struct FakeType
{
	char const * Name;
	static FakeType * Known[2];
	static int From_Name(char const * name)
	{
		for (int index = 0; index < 2; index++) {
			if (std::strcmp(Known[index]->Name, name) == 0) {
				return(index);
			}
		}
		return(-1);
	}
};

static FakeType Fire = {"FIRE3"};
static FakeType Smoke = {"SMOKEY"};
FakeType * FakeType::Known[2] = {&Fire, &Smoke};

// Reads like DynamicVectorClass: it asserts on an index outside the list.
struct FakeList
{
	std::vector<FakeType *> Items;
	int Count() const { return((int)Items.size()); }
	FakeType * const & operator[](int index) const
	{
		if (index < 0 || index >= Count()) {
			std::printf("  list indexed with %d\n", index);
			std::abort();
		}
		return(Items[index]);
	}
};

static int Failures = 0;

static void Expect(char const * what, bool passed)
{
	std::printf("  %-52s %s\n", what, passed ? "ok" : "FAILED");
	if (!passed) {
		Failures++;
	}
}

int main()
{
	FakeList full;
	full.Items = {&Fire, &Smoke};
	Expect("a defined type is returned", Find_Type<FakeType>(full, "SMOKEY") == &Smoke);
	Expect("a defined type logs nothing", Logged.empty());

	FakeList lacking;
	lacking.Items = {&Fire};
	Expect("a name the rules lack gives null", Find_Type<FakeType>(lacking, "GASPUFF") == nullptr);
	Expect("the missing name is logged once", Logged.size() == 1 && Logged[0].find("GASPUFF") != std::string::npos);
	Expect("a repeat lookup gives null again", Find_Type<FakeType>(lacking, "GASPUFF") == nullptr);
	Expect("the repeat is not logged again", Logged.size() == 1);
	Expect("another missing name is logged", Find_Type<FakeType>(lacking, "FLAME") == nullptr && Logged.size() == 2);

	FakeList empty;
	Expect("an empty list gives null", Find_Type<FakeType>(empty, "FIRE3") == nullptr);
	Expect("a name found only past the list's end gives null", Find_Type<FakeType>(lacking, "SMOKEY") == nullptr);

	std::printf("%s\n", Failures ? "FAILED" : "all ok");
	return Failures ? 1 : 0;
}
