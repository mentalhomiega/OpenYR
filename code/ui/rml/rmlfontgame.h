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

// The family of the same glyphs enlarged and smoothed, for text larger than the font, such as the loading notice's.
constexpr char const * UI_SMOOTH_GAME_FONT_FAMILY = "game-smooth";


// Makes a raster strike of the game's bitmap font (GAME.FNT): the Latin, Greek, Cyrillic and punctuation glyphs, each as
// wide as the font advances after it, in rows as high as the font. The strike's face is UI_GAME_FONT_FAMILY. Returns false
// when the font holds none of them. A height other than the font's makes the strike that many rows high, its glyphs enlarged by
// PixelScale::Enlarged, for text drawn at that size: the document engine draws a strike at another size without smoothing.
bool UI_Game_Font_Strike(BitFontClass const & font, UIRasterStrike & strike, char const * face = UI_GAME_FONT_FAMILY, int height = 0);
