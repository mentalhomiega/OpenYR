/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/


// Pins what counts as one move of the view and when the number is sent.

#include "cameramoves.h"

#include <cstdio>


namespace {

int Failures = 0;


void Check(bool condition, char const * what)
{
	if (!condition) {
		std::printf("FAILED: %s\n", what);
		Failures++;
	}
}

}


int main(void)
{
	CameraMoveCounter moves;
	Check(moves.Take(1000) == 0, "nothing to send without a move");

	moves.Scroll(5000);
	moves.Scroll(5016);
	moves.Scroll(5300);
	Check(moves.Take(1000) == 1, "a scroll over many passes is one move");
	moves.Scroll(5600);
	Check(moves.Take(1100) == 0, "a scroll that goes on after the number was sent is still the same one");
	moves.Scroll(6100);
	Check(moves.Take(1200) == 1, "a scroll after a pause is another");

	moves.Jump();
	moves.Jump();
	Check(moves.Take(1210) == 0, "the next number waits its frames");
	Check(moves.Take(1260) == 2 && moves.Take(1400) == 0, "each jump is a move, and a move is sent once");

	for (int count = 0; count < 500; count++) {
		moves.Jump();
	}
	Check(moves.Take(2000) == CameraMoveCounter::MOST_SENT && moves.Take(3000) == 0, "a number is never larger than the event allows");

	CameraMoveCounter wrapped;
	wrapped.Scroll(0xFFFFFFF0u);
	wrapped.Scroll(0x00000010u);
	Check(wrapped.Take(100) == 1, "the clock's wrap does not split a scroll");

	std::printf("cameramoves: %d failures\n", Failures);
	return(Failures == 0 ? 0 : 1);
}
