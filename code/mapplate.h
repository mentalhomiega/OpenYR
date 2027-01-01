/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-only
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "rect.h"
#include "rgb.h"

class Surface;

/*
 * See-through plates that the interface draws over the map. The presenter draws the map under the frame on most systems, and
 * the frame then holds the layer key there instead of map pixels. A plate turns those pixels into a tint key, whose colour
 * and opacity the presenter blends over the map, and mixes its colour into every other pixel itself.
 */

// The tint keys of VIDEO_LAYER_TINT_KEYS that the plates use; the build panel has the first two. Each plate that can be on
// the screen beside another has its own.
enum class MapPlateType {
	TOOLTIP = 2,
	MESSAGES = 3,
	CLOCK = 4
};

// Fills the box with the colour at the opacity, in percent. Returns true when the surface itself held every pixel under the
// box, so that an effect on those pixels, such as a blur, shows.
bool Fill_Map_Plate(Surface & surface, Rect const & box, RGBClass const & color, int opacity, MapPlateType type);

// The map area on the screen without the part that the modern build panel covers.
Rect Uncovered_Map_Area(void);
