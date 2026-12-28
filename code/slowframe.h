/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once


// Adds to the packet record what each slow game frame spent its time on, from the phases perfstat.h times.
void Slow_Frame_Start(void);
void Slow_Frame_Stop(void);

// Call once at the end of each game frame, with the frame's number, the length it was meant to have, and the time
// its saves took, all in milliseconds.
void Slow_Frame_End(int frame, double target, double saving);
