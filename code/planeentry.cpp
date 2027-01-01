/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
// Parts adapted from Phobos (https://github.com/Phobos-developers/Phobos), GPL-3.0-only.

#include "always.h"

#include "planeentry.h"

#include "_map.h"
#include "_rules.h"
#include "airctype.h"
#include "ccrand.h"
#include "inline.h"
#include "mouse.h"
#include "rules.h"


Cell Plane_Edge_Cell(AircraftTypeClass const * type, SourceType edge, Cell const & place, bool is_retreat)
{
	UnitGeneralDefaults const & rules = Rule->UnitDefault.General;
	unsigned mode = is_retreat ? type->Unit.Plane.RetreatEdge.Value : type->Unit.Plane.SpawnEdge.Value;
	if (mode == PLANE_EDGE_DEFAULT) {
		mode = is_retreat ? rules.RetreatEdge.Value : rules.SpawnEdge.Value;
	}

	Cell nearby = CELL_NONE;
	if (mode == PLANE_EDGE_CLOSEST && place != CELL_NONE) {
		// Planes sent at the same target would otherwise all start in the same cell.
		int const x = Random_Pick(-5, 5);
		int const y = Random_Pick(-5, 5);
		nearby = Cell(place.X + x, place.Y + y);
		edge = SOURCE_NONE;
	} else if (mode == PLANE_EDGE_RANDOM) {
		edge = (SourceType)Random_Pick((int)SOURCE_NORTH, (int)SOURCE_WEST);
	}
	return(Map.Calculated_Cell(edge, nearby, CELL_NONE, SPEED_WINGED));
}


Coord Plane_Start_Coord(AircraftTypeClass const * type, Cell const & edge, Coord const & target)
{
	Coord const start(edge, 0);
	std::optional<int> const & distance = type->Unit.Plane.SpawnDistance.Leptons;
	if (!distance) {
		return(start);
	}
	DirType outward;
	outward.Direction(target, start);
	Coord place = Move_Coord(target, outward, *distance);
	place.Z = 0;
	return(place);
}
