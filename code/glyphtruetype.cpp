/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "glyphtruetype.h"

#include "dbgprint.h"

#include <algorithm>
#include <cmath>
#include <ft2build.h>
#include FT_FREETYPE_H

#include <windows.h>


struct TrueTypeGlyphSource::State
{
	~State(void)
	{
		for (Open & face : Faces) {
			FT_Done_Face(face.Handle);
		}
		if (Library != nullptr) {
			FT_Done_FreeType(Library);
		}
	}

	struct Open
	{
		FT_Face Handle = nullptr;
		std::string Name;
	};

	std::vector<GlyphFace> Wanted;
	std::vector<Open> Faces;
	FT_Library Library = nullptr;
	bool Opened = false;
};


namespace {

// The line a glyph sits on, as rows from the top of a cell height rows tall, for a face drawn at a pixel size. A face whose
// ascent and descent together are taller than the cell has the cell shared out in their proportion.
int Baseline_Row(FT_Face face, int height)
{
	int const ascent = (int)((face->size->metrics.ascender + 63) >> 6);
	int const descent = (int)((-face->size->metrics.descender + 63) >> 6);
	int const total = std::max(1, ascent + descent);
	if (total <= height) {
		return((height - total) / 2 + ascent);
	}
	return((height * ascent + total / 2) / total);
}


bool Bit_Is_Set(FT_Bitmap const & bitmap, int x, int y)
{
	unsigned char const * row = bitmap.buffer + y * bitmap.pitch;
	if (bitmap.pixel_mode == FT_PIXEL_MODE_MONO) {
		return((row[x >> 3] & (0x80 >> (x & 7))) != 0);
	}
	return(row[x] >= 128);
}

}


TrueTypeGlyphSource::TrueTypeGlyphSource(std::vector<GlyphFace> faces) :
	Inner(std::make_unique<State>())
{
	Inner->Wanted = std::move(faces);
}


TrueTypeGlyphSource::~TrueTypeGlyphSource(void) = default;


/// <summary>
/// Draws a character from the first face that has it. The face is set a little under the cell's height so that the
/// ink of a Han character, which fills its square, fits between the top and bottom rows.
/// </summary>
bool TrueTypeGlyphSource::Render(char32_t code, int height, FallbackGlyph & glyph)
{
	if (code < 0x20 || (code >= 0x7F && code < 0xA0) || height < 4) {
		return(false);
	}

	if (!Inner->Opened) {
		Inner->Opened = true;
		if (FT_Init_FreeType(&Inner->Library) != 0) {
			return(false);
		}
		for (GlyphFace const & wanted : Inner->Wanted) {
			FT_Face face = nullptr;
			if (FT_New_Face(Inner->Library, wanted.Path.c_str(), wanted.Index, &face) != 0) {
				continue;
			}
			Inner->Faces.push_back({face, wanted.Path.substr(wanted.Path.find_last_of("\\/") + 1)});
			DebugString("Glyph fallback: %s answers for characters the game font lacks.\n", Inner->Faces.back().Name.c_str());
		}
	}

	int const pixels = std::max(6, height - 2);
	for (State::Open const & open : Inner->Faces) {
		FT_Face const face = open.Handle;
		FT_UInt const index = FT_Get_Char_Index(face, code);
		if (index == 0 || FT_Set_Pixel_Sizes(face, 0, pixels) != 0) {
			continue;
		}
		if (FT_Load_Glyph(face, index, FT_LOAD_TARGET_MONO | FT_LOAD_RENDER) != 0) {
			continue;
		}

		FT_GlyphSlot const slot = face->glyph;
		FT_Bitmap const & bitmap = slot->bitmap;
		int const advance = (int)((slot->advance.x + 32) >> 6);
		int const left = std::max(0, (int)slot->bitmap_left);
		int const width = std::clamp(std::max(advance, left + (int)bitmap.width), 1, 255);
		int const top = Baseline_Row(face, height) - (int)slot->bitmap_top;

		glyph.Stride = (width + 7) / 8;
		glyph.Bytes.assign(1 + (std::size_t)glyph.Stride * height, 0);
		glyph.Bytes[0] = (unsigned char)width;
		for (int row = 0; row < (int)bitmap.rows; row++) {
			int const y = top + row;
			if (y < 0 || y >= height) {
				continue;
			}
			for (int column = 0; column < (int)bitmap.width && left + column < width; column++) {
				if (Bit_Is_Set(bitmap, column, row)) {
					glyph.Bytes[1 + (std::size_t)y * glyph.Stride + ((left + column) >> 3)] |= (unsigned char)(0x80 >> ((left + column) & 7));
				}
			}
		}
		return(true);
	}
	return(false);
}


std::string System_Font_File_Path(char const * file)
{
	char directory[MAX_PATH];
	unsigned int const length = GetWindowsDirectoryA(directory, MAX_PATH);
	if (length == 0 || length >= MAX_PATH) {
		return(std::string());
	}

	std::string const path = std::string(directory) + "\\Fonts\\" + file;
	return(GetFileAttributesA(path.c_str()) == INVALID_FILE_ATTRIBUTES ? std::string() : path);
}
