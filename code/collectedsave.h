/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "savefile.h"
#include "saveparts.h"

#include <chrono>


/// <summary>
/// The running game as Collect_Save took it, which is not a save file yet.
/// </summary>
struct CollectedSave
{
	// Makes the save file, once. It reads nothing of the game, so any thread may call it.
	SaveFileClass Finish(void);

	SaveFileClass File;
	SavePartsClass Parts;
};

bool Collect_Save(CollectedSave & save, char const * descr);

// The same a slice at a time, for a game that has something else to do in between but does not run a frame of the match.
// Begin_Save divides the running game into parts. Collect_Save_Until begins no part after that time but collects at least one;
// save.Parts.Is_Collected() tells when none is left. False when the game could not be taken.
void Begin_Save(CollectedSave & save, char const * descr);
bool Collect_Save_Until(CollectedSave & save, std::chrono::steady_clock::time_point until);
