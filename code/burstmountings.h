/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
#pragma once

#include "point.h"

#include <vector>


// The mountings of the single shots of a burst: for each weapon slot the list of a normal object, then that of an elite one.
struct BurstMountings
{
	std::vector<std::vector<TPoint3D<int>>> Places;

	TPoint3D<int> const * Shot(int which, bool is_elite, int burst) const;
};
