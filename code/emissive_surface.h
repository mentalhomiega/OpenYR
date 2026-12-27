/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Surface-facing side of the emissive mask. Each call returns at once when no plane is bound to
// the surface, which is always the case while masks are off.

#pragma once

#include "point.h"
#include "rect.h"
#include "surface.h"

struct EmissivePlane;


// Binds planes to the composite and tile pair, the map pair (or the spare pair while the map has none) and the presented
// surface while masks are on, and frees the others. A pan swaps the members of a pair, so both members of each pair need a plane.
void Emissive_Sync(Surface const * composite, Surface const * tile, Surface const * map_composite, Surface const * map_tile, Surface const * visible);

// Copies the emissive values behind a Bit_Blit, or clears them when the source has no plane.
void Emissive_After_Bit_Blit(Surface & dest, int destx, int desty, Surface const & source, int sourcex, int sourcey, int width, int height);

// Clears the emissive values under a rectangle that was filled with a plain colour.
void Emissive_After_Fill(Surface & dest, Rect const & rect);

// Runs Emissive_After_Fill when masks are on.
void Planes_After_Fill(Surface & dest, Rect const & rect);

// Runs Emissive_After_Bit_Blit when masks are on.
void Planes_After_Bit_Blit(Surface & dest, int destx, int desty, Surface const & source, int sourcex, int sourcey, int width, int height);

// Writes strength to each pixel of one RLE row that the blitter draws; zbuf and zshape are NULL without a depth buffer.
void Emissive_RLE_Row(unsigned char * mask, void const * source, int length, int leadskip, unsigned char strength, unsigned short * zbuf, signed char const * zshape, int zmin);

// The depth an uncompressed picture is drawn at: the depth buffer entry of its first pixel, or NULL for no depth test, the
// entries in a row of the buffer, the depth of the first row and the step from one row to the next, as Bit_Blit has them.
struct EmissiveRowDepth
{
	unsigned short * Buffer;
	int Pitch;
	int First;
	int Fraction;
	int Numerator;
	int Denominator;
	int Wrap;
};

// Writes the emissive values of the pixels an uncompressed picture draws; the pixels it leaves alone keep theirs.
void Emissive_Bit_Rows(EmissivePlane & plane, Rect const & area, unsigned char const * pixels, int pitch, EmissivePlane const * values, int valuesx, int valuesy, unsigned char strength, EmissiveRowDepth const & depth);

// Writes strength along a line that lies inside the clip rectangle.
void Emissive_Stamp_Line_On(Surface & surface, Rect const & clip, Point2D const & start, Point2D const & end, unsigned char strength);
