/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2025 Electronic Arts Inc.
 * Copyright 2026 OpenTS contributors
 *
 * Contains material derived from Electronic Arts source code.
 * Modified by OpenTS contributors, 2026.
 * EA's GPLv3 Section 7 additional terms and supplemental warranty
 * disclaimers apply; see LICENSE.md.
 ******************************************************************************/

/***********************************************************************************************
 ***              C O N F I D E N T I A L  ---  W E S T W O O D  S T U D I O S               ***
 ***********************************************************************************************
 *                                                                                             *
 *                 Project Name : Command & Conquer                                            *
 *                                                                                             *
 *                     $Archive:: /Commando/Code/wwlib/blit.h                                 $*
 *                                                                                             *
 *                      $Author:: Jani_p                                                      $*
 *                                                                                             *
 *                     $Modtime:: 5/04/01 7:49p                                               $*
 *                                                                                             *
 *                    $Revision:: 3                                                           $*
 *                                                                                             *
 *---------------------------------------------------------------------------------------------*
 * Functions:                                                                                  *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */

#pragma once

#include "blitblit.h"
#include "rect.h"
#include "surface.h"

#include "zgrad.hh"

struct EmissivePlane;

// Called for each clipped blit with its destination, blitter type name and pixel area while set; the drawprobe step sets it.
extern void (*Blit_Probe_Hook)(Surface const * dest, char const * kind, int pixels);

// Called with each blit's clipped destination, source rows and depth state just before it is drawn,
// while set; the GPU draw recorder (gpudraw.cpp) sets them. A true result means the GPU draws the
// blit, and the blit writes no colour to dest.
// The whole source image of the blit being recorded and the corner the blit starts at. RLE_Blit sets it just before
// it calls Blit_Record_RLE, with Left and Pitch unused. Bit_Blit sets it before a Blit_Record_Bit call that passes
// pixels, with Base NULL when the source is not one byte a pixel.
// The depth shape an RLE blit reads is ZShapeWidth by ZShapeHeight values from ZShapeBase, or ZShapeBase is NULL when it
// reads none or reads a copy.
struct BlitRecordSource
{
	void const * Base;
	int Width;
	int Height;
	int Top;
	int Left;
	int Pitch;
	signed char const * ZShapeBase = NULL;
	int ZShapeWidth = 0;
	int ZShapeHeight = 0;
};
extern BlitRecordSource Blit_Record_Source;
extern bool (*Blit_Record_RLE)(Surface const & dest, RLEBlitter const & blitter, int x, int y, int width, int height, void const * rows, int leftmargin, int z, int zfraction, int znumerator, int zdenominator, int zwrap, signed char const * zshape, int zshapepitch, int alpha);
extern bool (*Blit_Record_Bit)(Surface const & dest, Blitter const & blitter, int x, int y, int width, int height, unsigned char const * pixels, int pitch, int z, int zfraction, int znumerator, int zdenominator, int zwrap, int alpha);
// Called for each picture blitted into a surface with an emissive plane, after the recorder above, with whether that recorded
// the blit; true means the recorder has seen to the blit's emissive write and the blit must not make it. A drawn pixel takes
// the strength, or its value in values, read from (valuesx, valuesy) on, when that is given.
extern bool (*Blit_Record_Mask)(EmissivePlane & plane, bool recorded, unsigned char strength, bool depth, EmissivePlane const * values, int valuesx, int valuesy);

bool Bit_Blit(Surface & dest, Rect const & destrect, Surface const & source, Rect const & sourcerect, Blitter const & blitter, int zdepth = 0, ZGradientType zgrad = ZGRAD_135DEG, int alpha = 1000, int = 0);
bool RLE_Blit(Surface & dest, Rect const & destrect, Surface const & source, Rect const & sourcerect, RLEBlitter const & blitter, int zdepth = 0, ZGradientType zgrad = ZGRAD_135DEG, int alpha = 1000, int = 0);

bool Bit_Blit(Surface & dest, Rect const & dcliprect, Rect const & ddrect, Surface const & source, Rect const & scliprect, Rect const & ssrect, Blitter const & blitter, int zdepth = 0, ZGradientType zgrad = ZGRAD_135DEG, int alpha = 1000, int = 0);
bool RLE_Blit(Surface & dest, Rect const & dcliprect, Rect const & ddrect, Surface const & source, Rect const & scliprect, Rect const & ssrect, RLEBlitter const & blitter, int zdepth = 0, ZGradientType zgrad = ZGRAD_135DEG, int alpha = 1000, int = 0, Surface * zshape = NULL, Point2D zpoint = Point2D(0, 0));


int Buffer_Size(Surface & surface, int width, int height);
bool To_Buffer(Surface const & surface, Rect const & rect, Buffer & buffer);
bool From_Buffer(Surface & surface, Rect const & rect, Buffer const & buffer);
