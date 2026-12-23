/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "rect.h"

#include <cstdint>
#include <vector>

class AlphaLightingRemapClass;
class Surface;
struct IsoTileRecord;


// The record of what the map view's background pass draws into the tile layer, which the GPU repeats into a
// layer of its own (docs/GPU_DRAW_ALL.md, stage 1). Coordinates are pixels of the map area, whose top left is 0, 0.

// One draw of the background pass.
struct GpuLayerOp
{
	enum KindType : unsigned char
	{
		// Every depth of the area becomes the far value.
		DEPTH_CLEAR,
		// The picture and its depths move by X, Y; the strips that come into the area get the far depth.
		SCROLL,
		// The depths of the rectangle become the far value.
		DEPTH_RECT,
		// A tile image of the store: Width by Height pixels at X, Y, from pixel SourceX, SourceY of the image.
		TILE
	};

	KindType Kind;

	// A tile pixel is drawn where the layer's depth is no nearer than its own, and writes its depth.
	bool Depth;

	// The tile writes Value as its depth, untested, and no colour.
	bool DepthOnly;

	int X;
	int Y;
	int Width;
	int Height;
	int SourceX;
	int SourceY;

	// The image's first texel in the store and its row length.
	std::uint32_t Image;
	int Pitch;

	// The depth of the tile, which each pixel's depth byte is added to in 16 bits.
	unsigned short Value;

	// The translator and lighting of the tile, as IsometricTileTypeClass::Draw_Tile reads them.
	unsigned short const * Translator;
	AlphaLightingRemapClass * Remap;
	int Level;
};


// The texels of a store row, and the bytes of a texel: colour index, depth byte, 255 where the image has a pixel, 0.
inline constexpr int GPU_LAYER_STORE_WIDTH = 4096;
inline constexpr int GPU_LAYER_TEXEL_BYTES = 4;


// The parts of the tile layer other than the ground tiles.
enum GpuLayerPart
{
	GPU_LAYER_SMUDGES,
	GPU_LAYER_FOGGED,
	GPU_LAYER_OVERLAYS,
	GPU_LAYER_TERRAIN,
	GPU_LAYER_SHADOWS,
	GPU_LAYER_BUILDINGS,
	GPU_LAYER_PART_COUNT
};

// False for a part that OPENYR_LAYER_PARTS in the environment leaves out of the software's tile layer, so that a check
// can compare a layer of the named parts alone: a list of smudges, fogged, overlays, terrain, shadows and buildings,
// or none. Without the variable every part is drawn.
bool GpuLayer_Software_Draws(GpuLayerPart part);

// With enabled (GpuTerrain=yes), the background pass is recorded.
void GpuLayer_Set_Enabled(bool enabled);
bool GpuLayer_Enabled(void);

// Brackets the background pass of the map view. area is the map area on tiles, the tile layer the pass draws into,
// and fullredraw says the pass draws the whole area. Between the two calls the draws below are recorded.
void GpuLayer_Begin_Pass(Surface const & tiles, Rect const & area, bool fullredraw);
void GpuLayer_End_Pass(void);

// The layer and its depths moved by x, y without a redraw.
void GpuLayer_Scroll(Surface const & tiles, int x, int y);

// Every depth of the layer was reset.
void GpuLayer_Depth_Clear(Surface const & tiles);

// The depths of rect, in area pixels, were reset.
void GpuLayer_Depth_Rect(Rect const & rect);

// A tile image was drawn at x, y on surface, clipped to clip: the diamond of record, or its extra image with extra.
// depth says its pixels test and write depth, which is base plus each pixel's depth byte; with wipe it writes the
// far depth and no colour.
void GpuLayer_Tile(Surface const & surface, IsoTileRecord const & record, bool extra, int x, int y, Rect const & clip, bool depth, bool wipe, unsigned short base, unsigned short const * translator, AlphaLightingRemapClass * remap, int level);

// Something the record cannot hold was drawn into the layer; the GPU's layer is wrong until the next full redraw.
void GpuLayer_Invalidate(char const * reason);

// What the GPU side takes when it draws a frame.
struct GpuLayerState
{
	// False while the record misses draws since the last full redraw; the GPU's layer is then not to be shown.
	bool Valid;

	// Counts the full redraws recorded. The ops of a new one start with a DEPTH_CLEAR.
	unsigned Epoch;

	int Width;
	int Height;

	// The draws recorded since the last Taken call, oldest first.
	std::vector<GpuLayerOp> const * Ops;

	// The store, and how many of its texels the GPU holds already.
	std::vector<unsigned char> const * Store;
	std::uint32_t StoreEpoch;
};

GpuLayerState GpuLayer_State(void);

// The GPU has drawn the ops and holds the store's texels; the ops are forgotten.
void GpuLayer_Taken(void);

// Asks for one comparison of the GPU's layer with the software's (the layercheck autotest step). The next
// GpuLayer_Check_Expected call copies the software layer and its depths as they stand and returns true.
void GpuLayer_Request_Check(void);
bool GpuLayer_Check_Expected(std::vector<unsigned short> & colour, std::vector<unsigned short> & depth, int & frame);
