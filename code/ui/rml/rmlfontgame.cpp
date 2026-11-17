/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "ui/rml/rmlfontgame.h"

#include "bitfont.h"


namespace
{

// The characters taken from the font, in order, as first and last code of each range: enough for every language the
// game ships, without the font's thousands of ideographs.
struct CodeRange
{
	char32_t First;
	char32_t Last;
};

constexpr CodeRange RANGES[] = {
	{0x20, 0x24F},		// Latin
	{0x370, 0x52F},		// Greek and Cyrillic
	{0x2010, 0x206F},	// General punctuation
};

}


bool UI_Game_Font_Strike(BitFontClass const & font, UIRasterStrike & strike)
{
	BitFontData const & data = *font.Font_Data();
	strike = UIRasterStrike();
	strike.Face = UI_GAME_FONT_FAMILY;
	strike.Height = data.Height();
	strike.Ascent = data.Height();

	for (CodeRange const & range : RANGES) {
		for (char32_t code = range.First; code <= range.Last; code++) {
			unsigned char const * glyph = data.Glyph(code);
			if (glyph == nullptr) {
				continue;
			}
			UIRasterGlyph picture;
			picture.Code = code;
			picture.Advance = glyph[0] + font.X_Spacing();
			picture.Coverage = data.Coverage(code, picture.Advance);
			strike.Glyphs.push_back(std::move(picture));
		}
	}
	return(strike.Height > 0 && strike.Advance(U'M') > 0);
}
