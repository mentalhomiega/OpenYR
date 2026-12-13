/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "nativecolour.h"
#include "point.h"
#include "rect.h"
#include "surface.h"

#include <functional>
#include <memory>
#include <string>
#include <vector>


// Drawing at the screen's own resolution on the 16-bit surface: anti-aliased shapes, alpha blending and text from a TrueType face.
// The loading screen's modern style draws its bars and flags with it, so they stay sharp at any resolution, where the layout art
// is drawn at 800x600 and enlarged.
namespace NativePaint {

// One colour with how much of it shows, from 0 (nothing) to 1.
struct Shade {
	Colour Tone;
	float Alpha = 0.0f;
};

// Writes pixels of a 16-bit surface, blending each over what is there and ordering the rounding with a small dither so that a
// gradient shows no bands. Lives only while its surface is locked.
class Painter
{
	public:
		explicit Painter(Surface & dest);

		bool Is_Ready(void) const {return(Row0 != nullptr);}
		Rect Bounds(void) const {return(Dest.Get_Rect());}
		void Blend(int x, int y, Colour const & colour, float alpha);

		// Blends one colour over a rectangle of whole pixels.
		void Fill(Rect const & region, Colour const & colour, float alpha = 1.0f);

		// Calls shade for each pixel centre (x + 0.5, y + 0.5) of the region and blends what it returns.
		void Paint(Rect const & region, std::function<Shade(float, float)> const & shade);

	private:
		Surface & Dest;
		SurfaceLock Lock;
		char * Row0 = nullptr;
};

// A frame in the Bracket style: a box with the top right and bottom left corners cut, a line round it, a fill that fades from
// top to bottom, and optionally a solid bar down its left side. Lengths are in screen pixels.
struct FrameType {
	Rect Box;
	float Cut = 0.0f;
	float Line = 1.0f;
	Colour Edge;
	Colour FillTop;
	Colour FillBottom;
	float FillAlpha = 1.0f;
	float Bar = 0.0f;
	Colour BarColour;
};

// How far inside the frame's shape a point is: zero on its outline, positive within, negative outside, in pixels.
float Frame_Depth(Rect const & box, float cut, float x, float y);

// The shade of a frame at a pixel centre.
Shade Frame_Shade(FrameType const & frame, float x, float y);

void Draw_Frame(Painter & painter, Rect const & clip, FrameType const & frame);

// A TrueType face that prints anti-aliased text. It reads the interface face the menus use, so it needs the game's file system.
class TextFace
{
	public:
		TextFace(void);
		~TextFace(void);

		bool Is_Ready(void) const;

		// The width of the text in pixels at the pixel size given.
		int Width(std::string const & text, int pixels);

		// The distance from the top of a line to its baseline at the pixel size.
		int Ascent(int pixels);

		// Prints one line with its left end at x and its baseline at y, never beyond the clip.
		void Print(Painter & painter, Rect const & clip, std::string const & text, int pixels, int x, int baseline, Colour const & colour);

		// False when the face has no glyph for some character of the text, so a caller keeps its bitmap font for it.
		bool Has_Glyphs(std::string const & text);

	private:
		struct State;
		std::unique_ptr<State> Inner;
};

TextFace & Interface_Face(void);

}
