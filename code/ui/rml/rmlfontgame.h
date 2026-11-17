/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "ui/rml/rmlfontfon.h"

class BitFontClass;


// The font family a document names to draw text in the glyphs of the game's own bitmap font.
constexpr char const * UI_GAME_FONT_FAMILY = "hud-game";


// Makes a raster strike of the game's bitmap font (GAME.FNT): the Latin, Greek, Cyrillic and punctuation glyphs, each as
// wide as the font advances after it, in rows as high as the font. The strike's face is UI_GAME_FONT_FAMILY. Returns false
// when the font holds none of them.
bool UI_Game_Font_Strike(BitFontClass const & font, UIRasterStrike & strike);
