/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Pins FrameLag, including a 32-bit millisecond clock that wraps to zero between two readings.

#include <cstdio>

#include "framelag.h"

namespace {

int Failures = 0;


void Check(bool condition, char const * what)
{
	std::printf("%-76s %s\n", what, condition ? "ok" : "FAILED");

	if (!condition) {
		Failures++;
	}
}


int Frames_Owed(FrameLag & lag, double step)
{
	int frames = 0;
	while (frames < 100 && lag.Take(step)) {
		frames++;
	}
	return(frames);
}

}


int main()
{
	double const step = 33.0;

	FrameLag lag;
	lag.Tick(1000);
	Check(lag.Lag == 0.0, "the first reading owes nothing");
	lag.Tick(1100);
	Check(lag.Lag == 100.0, "later readings add the elapsed time");
	Check(Frames_Owed(lag, step) == 3, "100 ms at 33 ms a step is three frames");
	Check(lag.Lag > 0.9 && lag.Lag < 1.1, "the remainder stays owed");

	FrameLag wrapped;
	wrapped.Tick(0xFFFFFFF0u);
	wrapped.Tick(0x00000030u);
	Check(wrapped.Lag == 64.0, "a clock wrapping to zero adds only the time that passed");
	Check(Frames_Owed(wrapped, step) == 1, "the wrap owes one frame, not a negative lag");
	wrapped.Tick(0x00000052u);
	Check(wrapped.Lag > 0.0 && wrapped.Lag < 100.0, "the lag keeps accumulating after the wrap");

	FrameLag stalled;
	stalled.Tick(5);
	stalled.Tick(5 + 1000);
	stalled.Drop_If_Over(step, 3.0);
	Check(stalled.Lag == 0.0, "a long stall is dropped");
	FrameLag brief;
	brief.Tick(5);
	brief.Tick(5 + 90);
	brief.Drop_If_Over(step, 3.0);
	Check(brief.Lag == 90.0, "a short lag is kept");

	stalled.Tick(10000);
	stalled.Reset();
	stalled.Tick(20000);
	Check(stalled.Lag == 0.0, "a reset starts again from the next reading");

	std::printf("%s\n", Failures == 0 ? "All checks passed." : "Some checks FAILED.");
	return(Failures == 0 ? 0 : 1);
}
