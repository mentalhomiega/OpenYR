/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "nativepaint.h"

#include "ccfile.h"
#include "data.h"
#include "dbgprint.h"
#include "dsurface.h"
#include "utf8.h"

#include <algorithm>
#include <cmath>
#include <map>

#include <ft2build.h>
#include FT_FREETYPE_H


namespace NativePaint {

namespace {

// The shipped interface face, found through the game's file system like the menus' own fonts.
char const * const FACE_FILE = "Arimo.ttf";

// The smallest and largest pixel size a glyph is drawn at.
int const MIN_PIXELS = 6;
int const MAX_PIXELS = 400;

float Clamp01(float value)
{
	return(std::clamp(value, 0.0f, 1.0f));
}

// A pixel's share covered by a shape whose edge is the given distance inside the pixel's centre: 0 well outside, 1 well inside.
float Coverage(float depth)
{
	return(Clamp01(depth + 0.5f));
}

}


Painter::Painter(Surface & dest) :
	Dest(dest),
	Lock(dest)
{
	if (dest.Bytes_Per_Pixel() == 2) {
		Row0 = Lock.As<char>();
	}
}


void Painter::Blend(int x, int y, Colour const & colour, float alpha)
{
	if (Row0 == nullptr || alpha <= 0.0f || x < 0 || y < 0 || x >= Dest.Get_Width() || y >= Dest.Get_Height()) {
		return;
	}

	static float const BAYER[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
	static int const SHIFT[3] = {DSurface::RedRight, DSurface::GreenRight, DSurface::BlueRight};
	static int const DROPPED[3] = {DSurface::RedLeft, DSurface::GreenLeft, DSurface::BlueLeft};
	int const wanted[3] = {colour.Red, colour.Green, colour.Blue};

	unsigned short * pixel = (unsigned short *)(Row0 + y * Dest.Stride()) + x;
	float const dither = (BAYER[y & 3][x & 3] + 0.5f) / 16.0f;
	float const share = Clamp01(alpha);
	int result = 0;
	for (int index = 0; index < 3; index++) {
		int const bits = 8 - DROPPED[index];
		int const maximum = (1 << bits) - 1;
		int const stored = (*pixel >> SHIFT[index]) & maximum;
		float const current = (float)((stored << DROPPED[index]) | (stored >> (bits - DROPPED[index])));
		float const value = current + (wanted[index] - current) * share;
		float const step = (float)(1 << DROPPED[index]);
		result |= std::min((int)((value + dither * step) / step), maximum) << SHIFT[index];
	}
	*pixel = (unsigned short)result;
}


void Painter::Fill(Rect const & region, Colour const & colour, float alpha)
{
	Rect const reach = Intersect(region, Dest.Get_Rect());
	if (!reach.Is_Valid()) {
		return;
	}
	for (int y = reach.Y; y < reach.Y + reach.Height; y++) {
		for (int x = reach.X; x < reach.X + reach.Width; x++) {
			Blend(x, y, colour, alpha);
		}
	}
}


void Painter::Paint(Rect const & region, std::function<Shade(float, float)> const & shade)
{
	Rect const reach = Intersect(region, Dest.Get_Rect());
	if (Row0 == nullptr || !reach.Is_Valid() || reach.Width <= 0 || reach.Height <= 0) {
		return;
	}
	for (int y = reach.Y; y < reach.Y + reach.Height; y++) {
		for (int x = reach.X; x < reach.X + reach.Width; x++) {
			Shade const here = shade(x + 0.5f, y + 0.5f);
			Blend(x, y, here.Tone, here.Alpha);
		}
	}
}


float Frame_Depth(Rect const & box, float cut, float x, float y)
{
	float const left = (float)box.X;
	float const top = (float)box.Y;
	float const right = (float)(box.X + box.Width);
	float const bottom = (float)(box.Y + box.Height);
	float depth = std::min({x - left, right - x, y - top, bottom - y});
	if (cut > 0.0f) {
		float const root = 0.70710678f;
		depth = std::min(depth, ((right - x) + (y - top) - cut) * root);
		depth = std::min(depth, ((x - left) + (bottom - y) - cut) * root);
	}
	return(depth);
}


Shade Frame_Shade(FrameType const & frame, float x, float y)
{
	float const depth = Frame_Depth(frame.Box, frame.Cut, x, y);
	float const outer = Coverage(depth);
	if (outer <= 0.0f) {
		return(Shade());
	}

	float const inner = Coverage(depth - frame.Line);
	float const rise = frame.Box.Height > 0 ? Clamp01((y - frame.Box.Y) / frame.Box.Height) : 0.0f;
	Colour fill = Mix(frame.FillTop, frame.FillBottom, rise);
	float fill_alpha = frame.FillAlpha;
	if (frame.Bar > 0.0f) {
		float const bar = Coverage(frame.Box.X + frame.Bar - x + 0.5f);
		fill = Mix(fill, frame.BarColour, bar);
		fill_alpha = fill_alpha + (1.0f - fill_alpha) * bar;
	}

	// The line lies over the fill, and the fill over nothing, so the outline's own edge carries the shape's anti-aliasing.
	float const line_alpha = (outer - inner);
	float const fill_share = inner * fill_alpha;
	float const alpha = line_alpha + fill_share * (1.0f - line_alpha);
	if (alpha <= 0.0f) {
		return(Shade());
	}
	Colour const tone = Mix(fill, frame.Edge, line_alpha / alpha);
	return(Shade{tone, alpha});
}


void Draw_Frame(Painter & painter, Rect const & clip, FrameType const & frame)
{
	painter.Paint(Intersect(clip, Rect(frame.Box.X - 1, frame.Box.Y - 1, frame.Box.Width + 2, frame.Box.Height + 2)), [&](float x, float y) {
		return(Frame_Shade(frame, x, y));
	});
}


namespace {

// One glyph's coverage, drawn at one pixel size.
struct Glyph {
	int Width = 0;
	int Height = 0;
	int Left = 0;
	int Top = 0;
	int Advance = 0;
	std::vector<unsigned char> Alpha;
};

}


struct TextFace::State
{
	~State(void)
	{
		if (Face != nullptr) {
			FT_Done_Face(Face);
		}
		if (Library != nullptr) {
			FT_Done_FreeType(Library);
		}
	}

	bool Open(void)
	{
		if (Tried) {
			return(Face != nullptr);
		}
		Tried = true;
		CCFileClass file(FACE_FILE);
		if (!file.Is_Available() || !Read_File_Bytes(file, Bytes) || FT_Init_FreeType(&Library) != 0
			|| FT_New_Memory_Face(Library, Bytes.data(), (FT_Long)Bytes.size(), 0, &Face) != 0) {
			DebugString("Native text: the face %s cannot be opened, so the bitmap font is used.\n", FACE_FILE);
			Face = nullptr;
		}
		return(Face != nullptr);
	}

	Glyph const * Find(char32_t code, int pixels)
	{
		pixels = std::clamp(pixels, MIN_PIXELS, MAX_PIXELS);
		unsigned long long const key = ((unsigned long long)code << 16) | (unsigned)pixels;
		auto found = Cache.find(key);
		if (found != Cache.end()) {
			return(&found->second);
		}
		if (!Open() || FT_Set_Pixel_Sizes(Face, 0, pixels) != 0 || FT_Get_Char_Index(Face, code) == 0 || FT_Load_Char(Face, code, FT_LOAD_RENDER) != 0) {
			return(nullptr);
		}

		FT_GlyphSlot const slot = Face->glyph;
		Glyph glyph;
		glyph.Width = (int)slot->bitmap.width;
		glyph.Height = (int)slot->bitmap.rows;
		glyph.Left = slot->bitmap_left;
		glyph.Top = slot->bitmap_top;
		glyph.Advance = (int)((slot->advance.x + 32) >> 6);
		glyph.Alpha.assign((std::size_t)glyph.Width * glyph.Height, 0);
		for (int row = 0; row < glyph.Height; row++) {
			std::copy_n(slot->bitmap.buffer + row * slot->bitmap.pitch, glyph.Width, glyph.Alpha.begin() + (std::size_t)row * glyph.Width);
		}
		return(&Cache.emplace(key, std::move(glyph)).first->second);
	}

	FT_Library Library = nullptr;
	FT_Face Face = nullptr;
	std::vector<unsigned char> Bytes;
	std::map<unsigned long long, Glyph> Cache;
	bool Tried = false;
};


TextFace::TextFace(void) :
	Inner(std::make_unique<State>())
{
}


TextFace::~TextFace(void) = default;


bool TextFace::Is_Ready(void) const
{
	return(Inner->Open());
}


bool TextFace::Has_Glyphs(std::string const & text)
{
	char const * cursor = text.c_str();
	while (*cursor != '\0') {
		char32_t const code = UTF8::Decode(cursor);
		if (code >= 0x20 && Inner->Find(code, 16) == nullptr) {
			return(false);
		}
	}
	return(true);
}


int TextFace::Width(std::string const & text, int pixels)
{
	int width = 0;
	char const * cursor = text.c_str();
	while (*cursor != '\0') {
		Glyph const * glyph = Inner->Find(UTF8::Decode(cursor), pixels);
		width += glyph != nullptr ? glyph->Advance : pixels / 3;
	}
	return(width);
}


int TextFace::Ascent(int pixels)
{
	if (!Inner->Open() || FT_Set_Pixel_Sizes(Inner->Face, 0, std::clamp(pixels, MIN_PIXELS, MAX_PIXELS)) != 0) {
		return(pixels);
	}
	return((int)((Inner->Face->size->metrics.ascender + 63) >> 6));
}


void TextFace::Print(Painter & painter, Rect const & clip, std::string const & text, int pixels, int x, int baseline, Colour const & colour)
{
	char const * cursor = text.c_str();
	while (*cursor != '\0') {
		Glyph const * glyph = Inner->Find(UTF8::Decode(cursor), pixels);
		if (glyph == nullptr) {
			x += pixels / 3;
			continue;
		}
		for (int row = 0; row < glyph->Height; row++) {
			int const y = baseline - glyph->Top + row;
			if (y < clip.Y || y >= clip.Y + clip.Height) {
				continue;
			}
			for (int column = 0; column < glyph->Width; column++) {
				int const px = x + glyph->Left + column;
				if (px >= clip.X && px < clip.X + clip.Width) {
					painter.Blend(px, y, colour, glyph->Alpha[(std::size_t)row * glyph->Width + column] / 255.0f);
				}
			}
		}
		x += glyph->Advance;
	}
}


TextFace & Interface_Face(void)
{
	static TextFace face;
	return(face);
}

}
