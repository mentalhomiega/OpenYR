/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "effectdepth.h"

#include "_map.h"
#include "_rules.h"
#include "_tactica.h"
#include "building.h"
#include "cell.h"
#include "goptions.h"
#include "mouse.h"
#include "rules.h"
#include "shapeset.h"
#include "tactical.h"
#include "uicontrol.h"


bool Effects_Over_Buildings(void)
{
	int const force = Rule != NULL ? Rule->EffectsOverBuildingsForce : FORCE_NONE;
	return(force == FORCE_NONE ? Options.EffectsOverBuildings : force != 0);
}


int Effect_Depth_Offset(Coord const & coord, Point2D const & offset, ShapeSet const & shape, int frame, int zadjust)
{
	if (!Effects_Over_Buildings() || frame < 0 || frame >= shape.Get_Count()) {
		return(zadjust);
	}
	BuildingClass const * const building = Map[coord.As_Cell()].Cell_Building();
	if (building == NULL) {
		return(zadjust);
	}
	Rect picture = shape.Get_Rect(frame);
	picture += TacticalMap->Coord_To_Pixel_Absolute(coord) + offset - Point2D(shape.Get_Width() / 2, shape.Get_Height() / 2);
	return(building->Depth_Before_Body(picture, zadjust));
}
