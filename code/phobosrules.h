/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once


/*
 * Decisions behind the Phobos keys that depend on numbers and flags only, apart from the objects involved, so a test
 * can run them on their own. Each key does nothing unless a mod sets it.
 */
namespace PhobosRules
{
	// The frames after this many shots of a burst under Burst.Delays: the entry for that shot, or the last entry for a
	// shot beyond the list. -1 keeps the stock delay, for no shot fired yet, an empty list or a negative entry.
	inline int Burst_Delay(int const * delays, int count, int shots_fired)
	{
		if (delays == nullptr || count <= 0 || shots_fired < 1) {
			return(-1);
		}
		int const index = (shots_fired < count ? shots_fired : count) - 1;
		return(delays[index] < 0 ? -1 : delays[index]);
	}
}
