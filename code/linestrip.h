/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once


// A parallelogram whose rasterised pixels are a run of the pixels XSurface::Draw_Line plots for a
// sloped line, under the rule that a pixel is drawn when its centre lies inside.
struct LineStrip
{
	// The corners in 1/256 pixel, in order around the parallelogram. No pixel centre lies on an edge.
	int Corner[4][2];

	// The pixels the parallelogram holds, counted in the order the line plots them.
	int First;
	int Count;
};

// How many pixels XSurface::Draw_Line plots from x0, y0 to x1, y1, which must be clipped already,
// with x0 below x1 and y0 different from y1.
int Line_Pixel_Count(int x0, int y0, int x1, int y1);

// The pixel of that line with the given place in plot order.
void Line_Pixel(int x0, int y0, int x1, int y1, int index, int & x, int & y);

// Finds the strip of that line. False means the line has none and every pixel must be plotted singly.
bool Line_Strip(int x0, int y0, int x1, int y1, LineStrip & strip);
