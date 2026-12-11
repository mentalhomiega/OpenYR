/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Pins Wait_Once: a wait that times out is paid for once, however many callers follow.

#include <atomic>
#include <cstdio>

#include "waitonce.h"

namespace {

int Failures = 0;


void Check(bool condition, char const * what)
{
	std::printf("%-76s %s\n", what, condition ? "ok" : "FAILED");

	if (!condition) {
		Failures++;
	}
}

}


int main()
{
	int waits = 0;

	std::atomic<bool> stuck { false };
	auto never = [&]() { waits++; return(false); };
	Check(!Wait_Once(stuck, never), "a wait that times out reports failure");
	Check(waits == 1 && stuck.load(), "the timeout is remembered");
	for (int call = 0; call < 10; call++) {
		Wait_Once(stuck, never);
	}
	Check(waits == 1, "later callers do not wait again");

	waits = 0;
	std::atomic<bool> healthy { false };
	auto finishes = [&]() { waits++; return(true); };
	Check(Wait_Once(healthy, finishes), "a wait that completes reports success");
	Check(Wait_Once(healthy, finishes) && waits == 2 && !healthy.load(), "a completed wait does not stop later waits");

	std::printf("%s\n", Failures == 0 ? "All checks passed." : "Some checks FAILED.");
	return(Failures == 0 ? 0 : 1);
}
