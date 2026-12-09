/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include <atomic>

// Runs a timed wait unless an earlier one has already timed out. The wait returns true when what it waited for
// happened. The first timeout sets gave_up, and every later call returns false at once, so a thing that never
// finishes costs one timeout in total rather than one per caller.
template<typename WaitFunction>
bool Wait_Once(std::atomic<bool> & gave_up, WaitFunction wait)
{
	if (gave_up.load()) {
		return(false);
	}
	if (wait()) {
		return(true);
	}
	gave_up.store(true);
	return(false);
}
