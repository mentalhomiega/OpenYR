/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "font.h"
#include "glyphfallback.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>


/*
**	The glyphs of a Yuri's Revenge Unicode font (GAME.FNT). Each glyph is a width byte followed by
**	one bit per pixel rows, most significant bit first.
*/
class BitFontData
{
	public:
		static std::shared_ptr<BitFontData const> Parse(void const * data, std::size_t size);

		int Height(void) const {return(FontHeight);}
		int Max_Width(void) const {return(FontWidth);}
		int Row_Stride(void) const {return(Stride);}
		unsigned char const * Glyph(char32_t code) const;

		// The glyph's picture, a byte for each pixel (255 where it is set) in Height() rows of columns pixels. A character
		// the font lacks, and the columns past the glyph's width, are clear.
		std::vector<std::uint8_t> Coverage(char32_t code, int columns) const;
		// The widths of the printable ASCII glyphs added up, which tells one font from another in the log.
		int Ascii_Width_Sum(void) const;

	private:
		int FontWidth = 0;
		int Stride = 0;
		int FontHeight = 0;
		int GlyphSize = 0;
		std::vector<std::uint16_t> Symbols;
		std::vector<unsigned char> Bitmaps;

		friend class BitFontClass;
};


// Calls each(start, end) for every run of set pixels in columns first to last - 1 of one glyph row,
// whose bits run most significant first. A run ends at an unset pixel or at last.
template<class F>
inline void For_Each_Glyph_Run(unsigned char const * bits, int first, int last, F each)
{
	auto const is_set = [bits](int column) {return((bits[column >> 3] & (0x80 >> (column & 7))) != 0);};
	int column = first;
	while (column < last) {
		if ((column & 7) == 0 && bits[column >> 3] == 0) {
			column += 8;
			continue;
		}
		if (!is_set(column)) {
			column++;
			continue;
		}
		int const start = column;
		while (column < last && is_set(column)) {
			column++;
		}
		each(start, column);
	}
}


/*
**	Draws text with a Yuri's Revenge Unicode font. Set bits take the remap table's foreground
**	colour (index 1); a shadow colour at index 2 is drawn one pixel down and right first.
*/
class BitFontClass : public FontClass
{
	public:
		// fallback, when there is one, draws the characters the font lacks (see Resolve_Glyph); fonts share one so that a glyph is made once.
		explicit BitFontClass(std::shared_ptr<BitFontData const> data, std::shared_ptr<GlyphFallbackClass> fallback = nullptr);
		virtual ~BitFontClass(void) override {}

		virtual int Char_Pixel_Width(char32_t code) const override;
		virtual int String_Pixel_Width(char const * string) const override;
		virtual void String_Pixel_Bounds(const char * string, Rect & bounds) const override;
		virtual int Get_Width(void) const override;
		virtual int Get_Height(void) const override;
		virtual Point2D Print(char const * string, Surface & surface, Rect const & cliprect, Point2D const & point, ConvertClass const & converter, unsigned char const * remap=NULL) const override;
		virtual int Set_XSpacing(int x) override;
		virtual int Set_YSpacing(int y) override;

		std::shared_ptr<BitFontData const> const & Font_Data(void) const {return(Data);}
		int X_Spacing(void) const {return(XSpacing);}
		// Where the glyph drawn for a character comes from, for the tests.
		GlyphOrigin Glyph_Origin(char32_t code) const;

	private:
		ResolvedGlyph Resolve(char32_t code) const;
		void Draw_Glyph(ResolvedGlyph const & glyph, void * buffer, Surface & surface, Rect const & cliprect, int x, int y, int pixel) const;

		std::shared_ptr<BitFontData const> Data;
		std::shared_ptr<GlyphFallbackClass> Fallback;
		int XSpacing = 1;
		int YSpacing = 0;
};
