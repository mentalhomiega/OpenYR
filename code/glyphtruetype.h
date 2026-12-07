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

#include <string>
#include <vector>


struct GlyphFace
{
	std::string Path;
	int Index = 0;
};


/// <summary>
/// Draws glyphs from TrueType faces with FreeType, one bit per pixel so that they sit beside a bitmap font's own.
/// The faces are tried in order and opened when the first character asks for one.
/// </summary>
class TrueTypeGlyphSource : public GlyphSource
{
	public:
		explicit TrueTypeGlyphSource(std::vector<GlyphFace> faces);
		virtual ~TrueTypeGlyphSource(void) override;

		virtual bool Render(char32_t code, int height, FallbackGlyph & glyph) override;

	private:
		struct State;
		std::unique_ptr<State> Inner;
};


// The font files of the system's font folder, found by name; an empty string when the machine does not have it.
std::string System_Font_File_Path(char const * file);
