/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include <memory>
#include <mutex>
#include <unordered_map>
#include <vector>

class BitFontData;


/*
**	Glyphs for the characters a bitmap font (GAME.FNT) lacks. A fallback glyph has the layout of a font's own:
**	a width byte, then one bit per pixel rows of Stride bytes, most significant bit first, as tall as the font.
*/
struct FallbackGlyph
{
	int Stride = 0;
	std::vector<unsigned char> Bytes;
};


/// <summary>
/// Draws one character into a bitmap as tall as the font. A TrueType face does it in the game; a test uses a table.
/// </summary>
class GlyphSource
{
	public:
		virtual ~GlyphSource(void) {}

		// Fills the glyph and returns true, or returns false when no face has the character.
		virtual bool Render(char32_t code, int height, FallbackGlyph & glyph) = 0;
};


/// <summary>
/// The glyphs a source made, kept by character so that each is drawn once. A character the source has no glyph for
/// is remembered too. A found glyph keeps its address for the life of the cache, so a caller may hold on to it.
/// </summary>
class GlyphFallbackClass
{
	public:
		GlyphFallbackClass(int height, std::unique_ptr<GlyphSource> source);

		FallbackGlyph const * Find(char32_t code);

		int Height(void) const {return(FontHeight);}
		int Cached_Count(void) const;

	private:
		int FontHeight;
		std::unique_ptr<GlyphSource> Source;
		mutable std::mutex Lock;
		std::unordered_map<char32_t, std::unique_ptr<FallbackGlyph>> Cache;
};


// Where the glyph drawn for a character came from.
enum class GlyphOrigin
{
	Original,		// The font's own glyph.
	Fallback,		// Drawn from a TrueType face.
	Question,		// The font's question mark, for a character nothing has.
	None
};

char const * Glyph_Origin_Name(GlyphOrigin origin);


struct ResolvedGlyph
{
	unsigned char const * Bytes = nullptr;
	int Stride = 0;
	GlyphOrigin Origin = GlyphOrigin::None;
};


// The glyph to draw for a character: the font's own when it has one, so that the original look stays, then the
// fallback's when there is a fallback, then the font's question mark. fallback may be NULL.
ResolvedGlyph Resolve_Glyph(BitFontData const & font, GlyphFallbackClass * fallback, char32_t code);
