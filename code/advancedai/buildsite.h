/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * Follows ideas of the Advanced AI by Rampastring in Vinifera (GPL-3.0-or-later).
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "coord.h"

class BuildingTypeClass;
class HouseClass;


// Where the Improved and the advanced computer player may put their structures.
namespace AdvancedAISites
{

// A weight of HouseClass::Where_To_Place_Building; the lowest wins.
using WeightType = int (*)(HouseClass const &, Cell const &, int, int);

// Brings the lanes of the base up to date for the calls that follow.
void Survey(HouseClass const & house);

// Whether a structure there would stand in a lane of the base, have no way out of its own door, or cut the ground beside it in two.
bool Is_In_The_Way(BuildingTypeClass const & type, Cell const & place);

// The best place beside the base without the free border the usual search asks for, or 0,0. Own units on it do not matter, as they
// make room.
Cell Tight_Place(HouseClass const & house, BuildingTypeClass const & type, WeightType weight, int context);

} // namespace AdvancedAISites
