/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#if defined(_MSC_VER) && defined(_M_X64)
#include <math.h>
#endif


// The Microsoft x64 runtime chooses between two implementations of sin, cos, tan, atan, atan2,
// exp, log and pow when the program starts, by whether the CPU has FMA3, and their results can
// differ in the last bit. Simulation code truncates those results to integers, so two machines
// could disagree on a coordinate or facing. Turning FMA3 off makes every x64 machine use the same
// implementation. Call this before any simulation maths runs, in the game and in test programs.
inline void Sim_Math_Init()
{
#if defined(_MSC_VER) && defined(_M_X64)
	_set_FMA3_enable(0);
#endif
}
