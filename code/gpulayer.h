/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "gpuatlas.h"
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
		TILE,
		// A shape blit: Width by Height colour indices from Image, index 0 see-through.
		BLIT,
		// The area took another size, which State gives: Width by Height pixels of the picture and its depths at
		// SourceX, SourceY now lie at X, Y, and the rest of the area is undrawn. Only ever the first op.
		RESIZE
	};

	// What a BLIT does to the colour under a pixel it draws, with every halved or quartered channel rounded down.
	enum BlendType : unsigned char
	{
		COPY,
		// Halves it, as the shadow blitters do.
		DARKEN,
		// Keeps a quarter, a half or three quarters of it and adds the rest from the blit's colour.
		LUCENT25,
		LUCENT50,
		LUCENT75
	};

	KindType Kind;

	// A tile pixel is drawn where the layer's depth is no nearer than its own, and writes its depth.
	bool Depth;

	// The tile writes Value as its depth, untested, and no colour.
	bool DepthOnly;

	// A BLIT pixel is drawn where its depth is nearer than the layer's (DepthTest), and then writes it (DepthWrite).
	bool DepthTest;
	bool DepthWrite;
	BlendType Blend;

	int X;
	int Y;
	int Width;
	int Height;
	int SourceX;
	int SourceY;

	// The image's first texel in the tile store, or a BLIT's first colour index in the picture store, or in the arena
	// with ImageInArena, and the image's row length.
	std::uint32_t Image;
	int Pitch;
	bool ImageInArena;

	// The depth of the tile, which each pixel's depth byte is added to in 16 bits.
	unsigned short Value;

	// The index in GpuLayerState::Tables of what the tile or blit draws its colours through, or -1 for a DARKEN blit,
	// and the lighting level.
	int Table;
	int Level;

	// A BLIT's depth, as GpuBlit holds it: row r lies at ZFirst + ZWrap * ((ZFraction + r * ZDenominator) / ZNumerator),
	// less each pixel's signed offset from ZShape on, ZShapePitch a row, or -1 for none. The offsets are in the picture
	// store, or in the arena with ZShapeInArena. A row of a stored image whose left edge the clip cuts inside a
	// see-through run reads its offsets as many pixels to the left as GpuAtlas::Skips has at the row's first pixel.
	int ZFirst;
	int ZFraction;
	int ZNumerator;
	int ZDenominator;
	int ZWrap;
	std::int32_t ZShape;
	int ZShapePitch;
	bool ZShapeInArena;
};


// A translator and lighting remap that recorded draws go through; a blit may have no Remap.
struct GpuLayerTable
{
	unsigned short const * Translator;
	AlphaLightingRemapClass * Remap;
};


// The texels of a store row, and the bytes of a texel: colour index, depth byte, 255 where the image has a pixel, 0.
inline constexpr int GPU_LAYER_STORE_WIDTH = 4096;
// The most bytes the picture store takes: the rows of the largest texture.
inline constexpr std::size_t GPU_LAYER_PICTURE_BYTES = (std::size_t)16384 * GPU_LAYER_STORE_WIDTH;
// A BLIT's ZFraction and ZNumerator are below this, so that one float carries both to the shader.
inline constexpr int GPU_LAYER_Z_STEP_LIMIT = 4096;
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

// Call it before a pass that is no whole redraw writes the alpha buffer. The GPU lights the recorded draws by that
// buffer as it is when it takes them, so draws still waiting from an earlier pass end the record.
void GpuLayer_Alpha_Changes(void);

// Brackets the background pass of the map view. area is the map area on tiles, the tile layer the pass draws into,
// and fullredraw says the pass draws the whole area. Between the two calls the draws below are recorded. With gpu_only,
// nothing of this frame reads the software's layer, so the recorded draws are left out of it once the GPU holds the
// record. The software's layer then misses them until GpuLayer_Software_Is_Whole.
void GpuLayer_Begin_Pass(Surface const & tiles, Rect const & area, bool fullredraw, bool gpu_only);
void GpuLayer_End_Pass(void);

// False while the software's tile layer and its depths miss draws that only the GPU made.
bool GpuLayer_Software_Is_Whole(void);

// True when the software's layer misses draws and something is about to read it: the pass is not gpu_only, or the record
// has ended and the GPU cannot show the layer either. The caller then redraws the whole layer.
bool GpuLayer_Needs_Whole(bool gpu_only);

// While one lives, the background pass draws the whole layer in software: without a record when the GPU's layer is good
// as it is, so that it stays, and with a new record otherwise. reason goes to the log.
class GpuLayerWholeScope
{
	public:
		explicit GpuLayerWholeScope(char const * reason);
		~GpuLayerWholeScope(void);
		GpuLayerWholeScope(GpuLayerWholeScope const &) = delete;
		GpuLayerWholeScope & operator=(GpuLayerWholeScope const &) = delete;
};

// With keep, the software draws its layer beside the GPU's, so that layercheck can compare the two draw for draw (the
// layerkeep autotest step).
void GpuLayer_Keep_Software(bool keep);

// Logs how often the software's layer was made whole since the last call.
void GpuLayer_Log_Whole(void);

// The map area changed to area, as a zoom step does. With a valid from, the layers kept that part of the picture, in
// pixels of the old area, with its corner at to in the new one; otherwise they kept nothing.
void GpuLayer_View_Changed(Rect const & area, Rect const & from, Point2D const & to);

// The layer and its depths moved by x, y without a redraw.
void GpuLayer_Scroll(Surface const & tiles, int x, int y);

// Every depth of the layer was reset.
void GpuLayer_Depth_Clear(Surface const & tiles);

// The depths of rect, in area pixels, were reset.
void GpuLayer_Depth_Rect(Rect const & rect);

// A tile image was drawn at x, y on surface, clipped to clip: the diamond of record, or its extra image with extra.
// depth says its pixels test and write depth, which is base plus each pixel's depth byte; with wipe it writes the
// far depth and no colour. True means only the GPU draws it and the caller must not.
bool GpuLayer_Tile(Surface const & surface, IsoTileRecord const & record, bool extra, int x, int y, Rect const & clip, bool depth, bool wipe, unsigned short base, unsigned short const * translator, AlphaLightingRemapClass * remap, int level);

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

	std::vector<GpuLayerTable> const * Tables;

	// The whole pictures and depth shapes that BLIT ops read, and the bytes of those the store could not take.
	GpuAtlas const * Pictures;
	std::vector<unsigned char> const * Arena;
};

GpuLayerState GpuLayer_State(void);

// The GPU has drawn the ops and holds the store's texels; the ops are forgotten.
void GpuLayer_Taken(void);

// Asks for one comparison of the GPU's layer with the software's (the layercheck autotest step). The next
// GpuLayer_Check_Expected call copies the software layer and its depths as they stand and returns true.
void GpuLayer_Request_Check(void);
bool GpuLayer_Check_Requested(void);
// part is the part of the area the layer holds drawn, which is all a comparison may cover.
bool GpuLayer_Check_Expected(std::vector<unsigned short> & colour, std::vector<unsigned short> & depth, int & frame, Rect & part);
