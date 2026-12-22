/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "_map.h"
#include "_rules.h"
#include "cell.h"
#include "point.h"
#include "rules.h"

#include <algorithm>
#include <cstdlib>


constexpr int SIGHT_RANGE_MAX = 10;


/// <summary>
/// Calls the function with each cell a look from the coordinate uncovers, and the cell's location. The range is cut to
/// SIGHT_RANGE_MAX, and a look from outside the map sees nothing.
/// </summary>
/// <param name="incremental">Leave out the inner rings, which RevealByHeight=yes overrides.</param>
/// <param name="byheight">Leave out cells behind ground more than three levels higher, under RevealByHeight=yes.</param>
template<typename Fn>
void MapClass::For_Each_Sight_Cell(Coord const & from, int range, bool incremental, bool byheight, Fn && fn) const
{
	int const from_height = from.Z / LEVEL_LEPTON_H;
	Cell const center = Sight_Center_Cell(from);
	Cell const hoffset = center - from.As_Cell() - Cell(2, 2);		// Between the real and the apparent cells.

	if (range <= 0 || !In_Radar(center)) {
		return;
	}
	range = std::min(range, SIGHT_RANGE_MAX);

	int const first = (!Rule->IsRevealByHeight && incremental && range > 2) ? RadiusCount[range - 3] : 0;
	for (int index = first; index < RadiusCount[range]; index++) {
		Cell const cell = center + RadiusOffset[index];
		if (!In_Radar(cell) || std::abs(cell.X - center.X) > range || Gamemd_Distance(cell, center) > range) {
			continue;
		}
		CellClass & cellptr = (*this)[cell];
		if (byheight && Rule->IsRevealByHeight && (*this)[cell - hoffset + OcclusionOffset[index]].Height > from_height + 3) {
			continue;
		}
		fn(cell, cellptr);
	}
}
