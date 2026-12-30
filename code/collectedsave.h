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
