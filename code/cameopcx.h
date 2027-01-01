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
#include "rect.h"

#include <string>

class ShapeSet;
class SuperWeaponTypeClass;
class Surface;
class TechnoTypeClass;

/*
 * The PCX picture of that name as a hicolor surface for drawing a sidebar cameo, loaded on first
 * use and kept until the game exits. Null for an empty name or a file that is missing or is not
 * a PCX picture.
 */
Surface const * PCX_Cameo(std::string const & filename);

// Has every picture loaded again at its next use, for archives that may hold others. The ones given out stay valid.
void Forget_PCX_Cameos(void);

// The shape of a type whose own cameo is missing: the one MissingCameo names, or XXICON.SHP. Where the key names a PCX picture
// and the type has none, the picture becomes the type's.
ShapeSet const * Missing_Cameo(std::string & pcx);

// Draws a cameo from PCX_Cameo with its corner at point, relative to cliprect and clipped to it.
void Draw_PCX_Cameo(Surface & surface, Surface const & cameo, Point2D const & point, Rect const & cliprect);

// Draws a type's cameo, its PCX picture or its shape, with its corner at the point of any hicolor surface. False when it has neither.
bool Draw_Type_Cameo(Surface & surface, TechnoTypeClass const & type, Point2D const & at);

// The same for a superweapon's cameo, as the sidebar draws it.
bool Draw_Super_Type_Cameo(Surface & surface, SuperWeaponTypeClass const & type, Point2D const & at);
