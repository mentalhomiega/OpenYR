/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "bitfont.h"

#include "convert.h"
#include "emissive_surface.h"
#include "gpudraw.h"
#include "surface.h"
#include "utf8.h"

#include <algorithm>


BitFontClass::BitFontClass(std::shared_ptr<BitFontData const> data, std::shared_ptr<GlyphFallbackClass> fallback) :
	Data(std::move(data)),
	Fallback(std::move(fallback))
{
}


/// <summary>
/// Fetches the distance the print position advances for a character, including the spacing.
/// A character the font lacks advances by its fallback glyph, or by its question mark when it has none, as it is drawn as one.
/// </summary>
int BitFontClass::Char_Pixel_Width(char32_t code) const
{
	ResolvedGlyph const glyph = Resolve(code);
	return(glyph.Bytes != NULL ? glyph.Bytes[0] + XSpacing : 0);
}


int BitFontClass::String_Pixel_Width(char const * string) const
{
	Rect bounds(0, 0, 0, 0);
	String_Pixel_Bounds(string, bounds);
	return(bounds.Width);
}


ResolvedGlyph BitFontClass::Resolve(char32_t code) const
{
	return(Resolve_Glyph(*Data, Fallback.get(), code));
}


GlyphOrigin BitFontClass::Glyph_Origin(char32_t code) const
{
	return(Resolve(code).Origin);
}


void BitFontClass::String_Pixel_Bounds(const char * string, Rect & bounds) const
{
	bounds = Rect(0, 0, 0, 0);
	if (string == NULL) return;

	int width = 0;
	int height = Get_Height();
	while (*string != '\0') {
		char32_t code = UTF8::Decode(string);
		if (code == '\r' || code == '\n') {
			height += Get_Height();
			bounds.Width = std::max(bounds.Width, width);
			width = 0;
		} else {
			width += Char_Pixel_Width(code);
		}
	}
	bounds.Width = std::max(bounds.Width, width);
	bounds.Height = height;
}


int BitFontClass::Get_Width(void) const
{
	return(Data->Max_Width() + XSpacing);
}


int BitFontClass::Get_Height(void) const
{
	return(Data->Height() + YSpacing);
}


int BitFontClass::Set_XSpacing(int x)
{
	int old = XSpacing;
	XSpacing = x;
	return(old);
}


int BitFontClass::Set_YSpacing(int y)
{
	int old = YSpacing;
	YSpacing = y;
	return(old);
}


void BitFontClass::Draw_Glyph(ResolvedGlyph const & resolved, void * buffer, Surface & surface, Rect const & cliprect, int x, int y, int pixel) const
{
	unsigned char const * glyph = resolved.Bytes;
	int const width = glyph[0];
	int const bbp = surface.Bytes_Per_Pixel();
	unsigned char const * rows = glyph + 1;
	int const first = std::max(0, cliprect.X - x);
	int const last = std::min(width, cliprect.X + cliprect.Width - x);
	int const top = std::max(0, cliprect.Y - y);
	int const bottom = std::min(Data->FontHeight, cliprect.Y + cliprect.Height - y);

	for (int row = top; row < bottom; row++) {
		int const py = y + row;
		char * line = static_cast<char *>(buffer) + py * surface.Stride();
		For_Each_Glyph_Run(rows + row * resolved.Stride, first, last, [&](int start, int end) {
			// A recorded map pass takes each run as a fill; the GPU draws it when it renders the pass.
			if (bbp != 2 || !GpuDraw_Fill(surface, Rect(x + start, py, end - start, 1), (unsigned short)pixel)) {
				for (int at = x + start; at < x + end; at++) {
					if (bbp == 2) {
						*(short *)(line + at * 2) = (short)pixel;
					} else {
						*(line + at) = (char)pixel;
					}
				}
			}
		});
	}
}


/// <summary>
/// Prints a string. A carriage return goes back to the starting column and a line feed to the
/// clipping rectangle's left edge, each moving down one line, as the older fonts do.
/// </summary>
/// <returns>The print position after the last character, relative to the clipping rectangle.</returns>
Point2D BitFontClass::Print(char const * string, Surface & surface, Rect const & cliprect, Point2D const & drawpoint, ConvertClass const & converter, unsigned char const * remap) const
{
	if (string == NULL) return(drawpoint);

	static unsigned char const plainpalette[16] = {0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15};
	if (remap == NULL) {
		remap = plainpalette;
	}

	int xpos = Bias_To(drawpoint, cliprect).X;
	int ypos = Bias_To(drawpoint, cliprect).Y;
	if (xpos >= cliprect.X + cliprect.Width || ypos >= cliprect.Y + cliprect.Height) {
		return(drawpoint);
	}

	SurfaceLock lock(surface);
	void * buffer = lock.As<void>();
	if (buffer == NULL) {
		return(drawpoint);
	}
	GpuDraw_Text_Begin(surface);

	int const foreground = converter.Convert_Pixel(remap[1]);
	int const shadow = converter.Convert_Pixel(remap[2]);
	int const startx = xpos;

	while (*string != '\0') {
		char32_t code = UTF8::Decode(string);

		if (code == '\r' || code == '\n') {
			xpos = (code == '\r') ? startx : cliprect.X;
			ypos += Get_Height();
			continue;
		}

		ResolvedGlyph const resolved = Resolve(code);
		if (resolved.Bytes == NULL) {
			continue;
		}
		unsigned char const * glyph = resolved.Bytes;

		// Text is drawn over the picture, so the emissive mask under the character goes to zero.
		Rect const crect = Intersect(Rect(xpos, ypos, glyph[0] + XSpacing, Get_Height()), cliprect);
		if (crect.Is_Valid()) {
			Planes_After_Fill(surface, crect);
			if (remap[0] != 0) {
				surface.Fill_Rect(crect, converter.Convert_Pixel(remap[0]));
			}
		}
		if (remap[2] != 0 && remap[2] != remap[0]) {
			Draw_Glyph(resolved, buffer, surface, cliprect, xpos + 1, ypos + 1, shadow);
		}
		Draw_Glyph(resolved, buffer, surface, cliprect, xpos, ypos, foreground);

		xpos += glyph[0] + XSpacing;
	}

	return(Point2D(xpos - cliprect.X, ypos - cliprect.Y));
}
