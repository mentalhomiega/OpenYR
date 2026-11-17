/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// The HUD layout file a mod ships (docs/INGAME_UI.md, "Restyling the HUD from a mod"): changes to the element table's
// placements, layers and tooltip rules, the elements' default settings and the frame colours. It is read once, when the
// mods are installed, and only the HudFramework path uses it.

#pragma once

#include "hudlayout.h"
#include "rgb.h"

#include <optional>
#include <span>


// The colours a layout file may set. The side colours are for the stock sides, numbered as in [Sides].
enum HudColorKey : int
{
	HUD_COLOR_FILL,
	HUD_COLOR_WELL,
	HUD_COLOR_WELL_LINE,
	HUD_COLOR_FLASH,
	HUD_COLOR_SIDE0_BORDER,
	HUD_COLOR_SIDE0_SHADE,
	HUD_COLOR_SIDE1_BORDER,
	HUD_COLOR_SIDE1_SHADE,
	HUD_COLOR_SIDE2_BORDER,
	HUD_COLOR_SIDE2_SHADE,
	HUD_COLOR_COUNT
};


// Reads the layout file of the game's data directory and then each active mod's, in mod order, over the built-in table.
// Call it once after Init_Mods. A file that cannot be read, or a key in it that is wrong, is logged as an INI check
// finding and leaves the built-in value.
void Hud_Mod_Load(void);

// The table with the files' changes applied, or nothing when no file was read.
std::span<HudElementType const> Hud_Mod_Elements(void);

// The default settings a file gives the element, or nothing when none does.
std::optional<HudElementSettings> Hud_Mod_Defaults(HudElementId id);

// The colour a file sets, while HudFramework is on.
std::optional<RGBClass> Hud_Mod_Color(HudColorKey key);
