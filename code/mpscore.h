/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

class HouseClass;

bool Single_Score_Presentation(HouseClass * house);
void Multi_Score_Presentation(bool won);

// The score the multiplayer score screen gives the house, before the screen orders the players: the house's points, and for a house
// that is still standing half the average points of the other players, at least 100.
int Round_Score_Of(HouseClass const * house);
