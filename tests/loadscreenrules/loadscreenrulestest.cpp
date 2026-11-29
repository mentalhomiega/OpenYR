/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Pins the loading screen text colours that Ares picks by a campaign mission's ID and for the
// Yuri side, from loadscreenrules.h.
//
// Needs no game data.

#include "loadscreenrules.h"

#include <cstdio>
#include <cstring>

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


bool Same(char const * a, char const * b)
{
	return(std::strcmp(a, b) == 0);
}


void Test_Campaign_Scheme(void)
{
	using LoadScreenRules::Ares_Campaign_Scheme;
	Check(Same(Ares_Campaign_Scheme("SOV01UMD.MAP"), "SovietLoad"), "a SOV mission prints in SovietLoad");
	Check(Same(Ares_Campaign_Scheme("sov04umd.map"), "SovietLoad"), "the prefix ignores case");
	Check(Same(Ares_Campaign_Scheme("YUR01.MAP"), "YuriLoad"), "a YUR mission prints in YuriLoad");
	Check(Same(Ares_Campaign_Scheme("TUT01.MAP"), "LightGrey"), "a TUT mission prints in LightGrey");
	Check(Same(Ares_Campaign_Scheme("ALL01UMD.MAP"), "AlliedLoad"), "an ALL mission prints in AlliedLoad");
	Check(Same(Ares_Campaign_Scheme("TRN01.MAP"), "AlliedLoad"), "any other prefix prints in AlliedLoad");
	Check(Same(Ares_Campaign_Scheme("SO"), "AlliedLoad"), "an ID shorter than a prefix prints in AlliedLoad");
	Check(Same(Ares_Campaign_Scheme(""), "AlliedLoad"), "an empty ID prints in AlliedLoad");
}


void Test_Yuri_Scheme(void)
{
	Check(Same(LoadScreenRules::Yuri_Load_Scheme(true), "YuriLoad"), "Yuri's side uses YuriLoad when it exists");
	Check(Same(LoadScreenRules::Yuri_Load_Scheme(false), "Purple"), "Yuri's side falls back to Purple");
}

}


int main(void)
{
	Test_Campaign_Scheme();
	Test_Yuri_Scheme();

	std::printf("%d of %d checks passed\n", Checked - Failures, Checked);
	return(Failures == 0 ? 0 : 1);
}
