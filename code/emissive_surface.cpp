/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Connects the emissive planes to the surfaces the blitters draw into. Every entry point here
// returns at once when no plane is bound, which is the case whenever masks are off.

#include "always.h"
#include "blit.h"
#include "_alpha.h"
#include "_zbuffer.h"

#include "emissive.h"
#include "emissive_surface.h"

#include "point.h"
#include "rect.h"
#include "rlerle.h"
#include "surface.h"
#include "zbuffer.h"


/// <summary>
/// Binds planes to the surfaces the presenter reads and releases any other plane. Surfaces
/// that are NULL are skipped.
/// </summary>
void Emissive_Sync(Surface const * composite, Surface const * tile, Surface const * map_composite, Surface const * map_tile, Surface const * visible)
{
	Surface const * surfaces[5] = {composite, tile, map_composite, map_tile, visible};
	void const * keep[5] = {NULL, NULL, NULL, NULL, NULL};
	int count = 0;

	if (Emissive_Is_Enabled()) {
		for (Surface const * surface : surfaces) {
			if (surface != NULL) {
				keep[count++] = surface;
			}
		}
	}
	Emissive_Retain(keep, count);

	for (int index = 0; index < count; index++) {
		Point2D const size = ((Surface const *)keep[index])->Get_Capacity();
		Emissive_Bind(keep[index], size.X, size.Y);
	}
}


/// <summary>
/// Copies the emissive values of the source rectangle to the destination after a Bit_Blit, or
/// clears the destination when the source has no plane.
/// </summary>
void Emissive_After_Bit_Blit(Surface & dest, int destx, int desty, Surface const & source, int sourcex, int sourcey, int width, int height)
{
	EmissivePlane * dplane = Emissive_Plane_For(&dest);
	if (dplane == NULL) {
		return;
	}
	EmissivePlane const * splane = Emissive_Plane_For(&source);
	if (splane != NULL) {
		Emissive_Copy_Rect(*dplane, destx, desty, *splane, sourcex, sourcey, width, height);
	} else {
		Emissive_Fill_Rect(*dplane, destx, desty, width, height, 0);
	}
}


/// <summary>
/// Clears the emissive values under a rectangle that was filled with a plain colour.
/// </summary>
void Emissive_After_Fill(Surface & dest, Rect const & rect)
{
	EmissivePlane * dplane = Emissive_Plane_For(&dest);
	if (dplane != NULL) {
		Emissive_Fill_Rect(*dplane, rect.X, rect.Y, rect.Width, rect.Height, 0);
	}
}


void Planes_After_Fill(Surface & dest, Rect const & rect)
{
	if (Emissive_Is_Enabled()) {
		Emissive_After_Fill(dest, rect);
	}
}


void Planes_After_Bit_Blit(Surface & dest, int destx, int desty, Surface const & source, int sourcex, int sourcey, int width, int height)
{
	if (Emissive_Is_Enabled()) {
		Emissive_After_Bit_Blit(dest, destx, desty, source, sourcex, sourcey, width, height);
	}
}


/// <summary>
/// Writes the draw strength to the pixels of one RLE row that the blitter draws. The row starts
/// at mask and the source is the RLE data after the row's length word. zbuf and zshape follow
/// the blitter's depth test and are NULL when the surface has no depth buffer.
/// </summary>
void Emissive_RLE_Row(unsigned char * mask, void const * source, int length, int leadskip, unsigned char strength, unsigned short * zbuf, signed char const * zshape, int zmin)
{
	unsigned char const * sptr = (unsigned char const *)source;

	if (leadskip > 0) {
		int transcount = Skip_Leading_Pixels(sptr, leadskip);
		mask += transcount;
		length -= transcount;
		if (zbuf != NULL) {
			zbuf = Blit_Wrap_Z_Buffer(zbuf + transcount);
		}
		if (zshape != NULL) {
			zshape += transcount;
		}
	}

	// A row whose depth entries do not run past the end of the depth buffer is indexed directly. A pixel
	// that a zero draw would set to zero again is not depth tested.
	if (zbuf == NULL || length <= 0 || Blit_Wrap_Z_Buffer(zbuf + (length - 1)) == zbuf + (length - 1)) {
		bool const clear = strength == 0;
		int x = 0;
		while (x < length) {
			unsigned char const value = *sptr++;
			if (value == 0) {
				x += *sptr++;
				continue;
			}
			if (!clear || mask[x] != 0) {
				int const offset = zshape != NULL ? zshape[x] : 0;
				if (zbuf == NULL || (zmin - offset) < (int)zbuf[x]) {
					mask[x] = strength;
				}
			}
			x++;
		}
		return;
	}

	while (length > 0) {
		unsigned char value = *sptr++;
		if (value == 0) {
			value = *sptr++;
			length -= value;
			mask += value;
			if (zbuf != NULL) {
				zbuf = Blit_Wrap_Z_Buffer(zbuf + value);
			}
			if (zshape != NULL) {
				zshape += value;
			}
			continue;
		}

		// The blitter draws an opaque pixel only where its depth passes the depth buffer.
		bool drawn = true;
		if (zbuf != NULL) {
			int const offset = zshape != NULL ? *zshape : 0;
			drawn = (zmin - offset) < (int)*zbuf;
		}
		if (drawn) {
			*mask = strength;
		}

		length--;
		mask++;
		if (zbuf != NULL) {
			zbuf = Blit_Wrap_Z_Buffer(zbuf + 1);
		}
		if (zshape != NULL) {
			zshape++;
		}
	}
}


/// <summary>
/// Writes the emissive values of the pixels an uncompressed picture draws: those that are not transparent and pass the
/// depth test. Each takes the strength, or its value in values, read from (valuesx, valuesy) on, when that is given.
/// </summary>
/// <param name="area">Where the picture is drawn on the plane.</param>
/// <param name="pixels">The colour indices of the picture's first drawn row, each row pitch bytes after the one before.</param>
void Emissive_Bit_Rows(EmissivePlane & plane, Rect const & area, unsigned char const * pixels, int pitch, EmissivePlane const * values, int valuesx, int valuesy, unsigned char strength, EmissiveRowDepth const & depth)
{
	if (values == NULL && strength == 0 && !Emissive_Rect_Lit(plane, area.X, area.Y, area.Width, area.Height)) {
		return;
	}
	Emissive_Mark_Rows(plane, area.Y, area.Height, area.X, area.X + area.Width);
	int z = depth.First;
	int fraction = depth.Fraction;
	unsigned short * zrow = depth.Buffer;
	for (int y = 0; y < area.Height; y++) {
		unsigned char * const out = plane.Pixels + (std::ptrdiff_t)(area.Y + y) * plane.Pitch + area.X;
		unsigned char const * const row = pixels + (std::ptrdiff_t)y * pitch;
		bool const is_lit = values != NULL && Emissive_Row_Lit(*values, valuesy + y);
		unsigned char const * const lit = is_lit ? values->Pixels + (std::ptrdiff_t)(valuesy + y) * values->Pitch + valuesx : NULL;
		unsigned char const plain = values != NULL ? (unsigned char)0 : strength;
		unsigned short * zp = zrow;
		for (int x = 0; x < area.Width; x++) {
			if (row[x] != 0 && (zp == NULL || z < (int)*zp)) {
				out[x] = lit != NULL ? lit[x] : plain;
			}
			if (zp != NULL) {
				zp = Blit_Wrap_Z_Buffer(zp + 1);
			}
		}
		if (zrow != NULL) {
			zrow = DepthBuffer->Wrap_Overflow(zrow + depth.Pitch);
			fraction += depth.Denominator;
			if (fraction >= depth.Numerator) {
				z += depth.Wrap;
				fraction -= depth.Numerator;
			}
		}
	}
}


/// <summary>
/// Writes the draw strength along a line of pixels, for effects that draw lines rather than
/// shapes. The line is clipped to the rectangle.
/// </summary>
void Emissive_Stamp_Line_On(Surface & surface, Rect const & clip, Point2D const & start, Point2D const & end, unsigned char strength)
{
	EmissivePlane * plane = Emissive_Plane_For(&surface);
	if (plane != NULL) {
		Emissive_Stamp_Segment(*plane, clip.X, clip.Y, clip.Width, clip.Height, start.X, start.Y, end.X, end.Y, strength);
	}
}
