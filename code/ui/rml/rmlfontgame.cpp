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
#include "pixelscale.h"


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

// A glyph's picture, a byte for each pixel, enlarged to the size given.
std::vector<std::uint8_t> Enlarged_Coverage(std::vector<std::uint8_t> const & coverage, int width, int height, int new_width, int new_height)
{
	PixelScale::Image image = PixelScale::Blank(width, height);
	for (std::size_t index = 0; index < coverage.size() && index * 4 < image.Rgba.size(); index++) {
		image.Rgba[index * 4 + 3] = coverage[index];
	}
	image = PixelScale::Enlarged(image, new_width, new_height);
	std::vector<std::uint8_t> result((std::size_t)new_width * new_height, 0);
	for (std::size_t index = 0; index * 4 < image.Rgba.size(); index++) {
		result[index] = image.Rgba[index * 4 + 3];
	}
	return(result);
}

}


bool UI_Game_Font_Strike(BitFontClass const & font, UIRasterStrike & strike, char const * face, int height)
{
	BitFontData const & data = *font.Font_Data();
	strike = UIRasterStrike();
	strike.Face = face;
	strike.Height = height > 0 ? height : data.Height();
	strike.Ascent = strike.Height;

	for (CodeRange const & range : RANGES) {
		for (char32_t code = range.First; code <= range.Last; code++) {
			unsigned char const * glyph = data.Glyph(code);
			if (glyph == nullptr) {
				continue;
			}
			UIRasterGlyph picture;
			picture.Code = code;
			int const advance = glyph[0] + font.X_Spacing();
			picture.Advance = (advance * strike.Height + data.Height() / 2) / data.Height();
			picture.Coverage = data.Coverage(code, advance);
			if (strike.Height != data.Height() && advance > 0) {
				picture.Coverage = Enlarged_Coverage(picture.Coverage, advance, data.Height(), picture.Advance, strike.Height);
			}
			strike.Glyphs.push_back(std::move(picture));
		}
	}
	return(strike.Height > 0 && strike.Advance(U'M') > 0);
}
