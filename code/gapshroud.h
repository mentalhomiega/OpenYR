/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// The shroud of the gap generators. A gap covers its cells for the human houses it shrouds, except where an object of theirs
// has the cell in sight. Any look uncovers cells in a gap, and every GAP_CLOSE_FRAMES frames the cells nobody watches are
// covered again. gamemd counts the watchers of each cell; here they are worked out from the objects on the map, so nothing
// about them is saved, and every copy of a network game finds the same ones.

#pragma once

#include "coord.h"

class HouseClass;


constexpr int GAP_CLOSE_FRAMES = 120;

void Close_Unwatched_Gap_Cells(void);
void Lift_Gaps_For(HouseClass const * house);
void Restore_Gaps_For(HouseClass const * house);
// Whether a working gap generator of an enemy keeps the cell from a house that has no object looking at it.
bool Is_Gap_Hiding(Cell const & cell, HouseClass const * house);
bool Is_Under_Friendly_Gap(Coord const & coord);
void Invalidate_Friendly_Gaps(void);
void Gap_Post_Load_Game(void);
