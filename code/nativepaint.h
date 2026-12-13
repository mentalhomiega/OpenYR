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
#include "pixelscale.h"
#include "point.h"
#include "rect.h"
#include "surface.h"

#include <functional>


// Drawing at the screen's own resolution on the 16-bit surface: anti-aliased shapes, alpha blending and pictures.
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

// Blends a picture over the surface with its top left corner at a point, within the clip. With a tint, every pixel takes that
// colour and the picture only says how solid it is, as for a line of text.
void Draw_Image(Painter & painter, Rect const & clip, Point2D const & at, PixelScale::Image const & image, Colour const * tint = nullptr);

}
