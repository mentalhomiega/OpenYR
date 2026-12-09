/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

// Time owed to a fixed-step loop, measured from 32-bit millisecond clock readings such as timeGetTime().
// The readings are subtracted as unsigned numbers, so the clock wrapping to zero adds no error.
struct FrameLag
{
	// Adds the time since the previous reading. The first reading after a reset adds nothing.
	void Tick(unsigned int now)
	{
		if (Started) {
			Lag += static_cast<double>(now - Previous);
		}
		Started = true;
		Previous = now;
	}

	// Pays one step off the lag and returns true when at least one step was owed.
	bool Take(double step)
	{
		if (Lag < step) {
			return(false);
		}
		Lag -= step;
		return(true);
	}

	// Forgets the lag when it has grown to steps or more, as after a load or a dragged window.
	void Drop_If_Over(double step, double steps)
	{
		if (Lag >= step * steps) {
			Lag = 0.0;
		}
	}

	void Reset(void)
	{
		Started = false;
		Lag = 0.0;
	}

	double Lag = 0.0;

private:
	unsigned int Previous = 0;
	bool Started = false;
};
