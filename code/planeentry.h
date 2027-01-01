/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
// Parts adapted from Phobos (https://github.com/Phobos-developers/Phobos), GPL-3.0-only.

#pragma once

#include "cell.h"
#include "coord.h"

class AircraftTypeClass;


// The edge cell a reinforcement plane of the type comes in from, or leaves over when it retreats, for SpawnFromEdge and
// RetreatToEdge. The edge given is the one its house uses without the keys. The place is the target of a plane that comes in and
// the cell of one that leaves.
Cell Plane_Edge_Cell(AircraftTypeClass const * type, SourceType edge, Cell const & place, bool is_retreat);

// Where a plane that comes in over the edge cell starts: there, or SpawnDistanceFromTarget away from its target on that side.
Coord Plane_Start_Coord(AircraftTypeClass const * type, Cell const & edge, Coord const & target);
