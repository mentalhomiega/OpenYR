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
	Check(PhobosRules::Burst_Delay(one, 1, 0) == -1, "no shot fired keeps the stock delay");

	int const list[] = {2, -1, 7};
	Check(PhobosRules::Burst_Delay(list, 3, 1) == 2, "the first entry follows the first shot");
	Check(PhobosRules::Burst_Delay(list, 3, 2) == -1, "a negative entry keeps the stock delay for its shot");
	Check(PhobosRules::Burst_Delay(list, 3, 3) == 7, "the third entry follows the third shot");
	Check(PhobosRules::Burst_Delay(list, 3, 9) == 7, "a shot beyond the list uses the last entry");

	Check(PhobosRules::Burst_Delay(nullptr, 0, 1) == -1, "an empty list keeps the stock delay");

	int const zero[] = {0};
	Check(PhobosRules::Burst_Delay(zero, 1, 1) == 0, "a delay of 0 is kept");
}

}


int main(void)
{
	Test_Burst_Delay();

	std::printf("%d of %d checks passed\n", Checked - Failures, Checked);
	return(Failures == 0 ? 0 : 1);
}
