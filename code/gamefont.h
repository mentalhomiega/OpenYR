/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "glyphfallback.h"

#include <memory>
#include <string>
#include <vector>

/*
 * Where the game's one Unicode font, GAME.FNT, comes from. A mod may ship a font of its own, and
 * Mental Omega does. The player's "Original game font" setting keeps the font Yuri's Revenge
 * ships, and a mod's [Display] OriginalGameFont= forces the setting on or off for every player.
 * The font only holds the characters of its own languages, so the "Glyph fallback" setting draws the others from a
 * system TrueType font. A mod's [Display] GlyphFallback= forces that on or off the same way.
 */

// Whether the original font is wanted: the active mods' force when they give one, else the player's setting.
bool Original_Game_Font_In_Force(void);

// Whether a mod decides it, so that the player's setting has no say.
bool Original_Game_Font_Forced(void);

// Reads the font image the game should use. With the original font wanted that is the copy in the base game's
// archives; a mod's archives and folders are passed over. When the base archives hold no copy, or the original
// is not wanted, it is the copy the game finds first. source names where the image came from, for the log.
bool Read_Game_Font(std::vector<unsigned char> & image, std::string & source);

// Whether characters the game font lacks are drawn from a system font: a mod's [Display] GlyphFallback= force, else the player's setting.
bool Glyph_Fallback_In_Force(void);

// Whether a mod decides it, so that the player's setting has no say.
bool Glyph_Fallback_Forced(void);

// The glyph cache for a game font cell height rows tall, drawing from the system's fonts, or NULL when the fallback is
// off. The fonts are opened when the first missing character is drawn.
std::shared_ptr<GlyphFallbackClass> Make_Glyph_Fallback(int height);
