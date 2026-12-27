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

class Coord;
class ShapeSet;

/*
 * Keeps explosions, fire, gas and smoke whole over a building.
 * A building's body is drawn with a depth shape that is nearest to the camera along one column and falls away to both
 * sides of it. An upright picture has one depth for a whole row, so the original game hides the columns of an effect
 * on the building that come too close to that column, and the effect ends in a straight upright line.
 * With EffectsOverBuildings=yes (the default), an effect whose cell the building stands on is drawn just in front of
 * the building's body. Only drawing reads this. An effect on a cell beside or behind the building is drawn as before.
 */

/// Whether effects on a building are drawn whole: a mod's [AudioVisual] EffectsOverBuildings when it forces it, else the player's option.
bool Effects_Over_Buildings(void);

/// The depth offset to draw a frame of an upright, centred picture with. coord is where it is drawn, offset the pixels it is moved
/// by from there, and zadjust the depth offset it has otherwise, which is also the result when no building is in its way.
int Effect_Depth_Offset(Coord const & coord, Point2D const & offset, ShapeSet const & shape, int frame, int zadjust);
