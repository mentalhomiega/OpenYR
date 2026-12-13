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

#include "dsurface.h"

#include <algorithm>
#include <cmath>


namespace NativePaint {

namespace {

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


void Draw_Image(Painter & painter, Rect const & clip, Point2D const & at, PixelScale::Image const & image, Colour const * tint)
{
	Rect const reach = Intersect(Intersect(clip, Rect(at.X, at.Y, image.Width, image.Height)), painter.Bounds());
	if (!reach.Is_Valid()) {
		return;
	}
	for (int y = reach.Y; y < reach.Y + reach.Height; y++) {
		for (int x = reach.X; x < reach.X + reach.Width; x++) {
			unsigned char const * pixel = &image.Rgba[((std::size_t)(y - at.Y) * image.Width + (x - at.X)) * 4];
			painter.Blend(x, y, tint != nullptr ? *tint : Colour{pixel[0], pixel[1], pixel[2]}, pixel[3] / 255.0f);
		}
	}
}

}
