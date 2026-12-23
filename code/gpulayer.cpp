/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "gpulayer.h"

#include "dbgprint.h"
#include "ftimer.h"
#include "globals.h"
#include "isotype.h"
#include "keptcopy.h"
#include "surface.h"
#include "zbuffer.h"

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <unordered_map>


// More ops than a few full redraws of the largest view record; past it the GPU is not taking them.
static std::size_t const OPS_LIMIT = 400000;

// The store's offsets reach the shader as floats, which hold whole numbers up to 2^24.
static std::size_t const STORE_TEXEL_LIMIT = std::size_t(1) << 24;

static bool _Enabled = false;
static bool _Valid = false;
static bool _InPass = false;
static unsigned _Epoch = 0;
static Surface const * _Tiles = NULL;
static Rect _Area;
static std::vector<GpuLayerOp> _Ops;
// The count of drawing table changes (keptcopy.h) when the oldest op in _Ops was recorded.
static unsigned _OpsGeneration = 0;

struct StoredImage
{
	std::uint32_t Offset;
	std::uint32_t Texels;
	// The pass that last compared the image with its record.
	unsigned Checked;
	// The record's bytes the image was made from.
	std::vector<unsigned char> Source;
};

// Keyed by the record's address, plus one for its extra image.
static std::unordered_map<std::uintptr_t, StoredImage> _Images;
static std::vector<unsigned char> _Store;
static std::uint32_t _StoreEpoch = 0;
static unsigned _Pass = 0;

static bool _CheckRequested = false;
static bool _CheckReady = false;
static std::vector<unsigned short> _CheckColour;
static std::vector<unsigned short> _CheckDepth;
static int _CheckFrame = 0;


bool GpuLayer_Software_Draws(GpuLayerPart part)
{
	static char const * const names[GPU_LAYER_PART_COUNT] = { "smudges", "fogged", "overlays", "terrain", "shadows", "buildings" };
	static char const * const parts = std::getenv("OPENYR_LAYER_PARTS");
	return(parts == NULL || std::strstr(parts, names[part]) != NULL);
}


void GpuLayer_Set_Enabled(bool enabled)
{
	if (enabled != _Enabled) {
		_Enabled = enabled;
		_Valid = false;
		_Ops.clear();
	}
}


bool GpuLayer_Enabled(void)
{
	return(_Enabled);
}


void GpuLayer_Invalidate(char const * reason)
{
	if (_Valid) {
		DebugString("GPU_LAYER invalid: %s\n", reason);
	}
	_Valid = false;
	_Ops.clear();
}


static void Empty_Store(void)
{
	_Images.clear();
	_Store.clear();
	_StoreEpoch++;
}


static bool Recording(Surface const & surface)
{
	return(_Enabled && _Valid && &surface == _Tiles);
}


static GpuLayerOp & Add_Op(GpuLayerOp::KindType kind)
{
	if (_Ops.empty()) {
		_OpsGeneration = Kept_Table_Generation();
	}
	GpuLayerOp op = {};
	op.Kind = kind;
	_Ops.push_back(op);
	return(_Ops.back());
}


void GpuLayer_Begin_Pass(Surface const & tiles, Rect const & area, bool fullredraw)
{
	if (!_Enabled) {
		return;
	}
	_Pass++;
	if (&tiles != _Tiles || area != _Area) {
		GpuLayer_Invalidate("another layer or area");
		_Tiles = &tiles;
		_Area = area;
	}
	if (_Ops.size() > OPS_LIMIT) {
		GpuLayer_Invalidate("the draws were not taken");
	}
	if (fullredraw) {
		// A full redraw draws every pixel of the map in the area, so what was recorded before it is not needed.
		_Ops.clear();
		_Valid = true;
		_Epoch++;
		Add_Op(GpuLayerOp::DEPTH_CLEAR);
	}
	_InPass = true;
}


static void Copy_Expected(void)
{
	Surface & tiles = const_cast<Surface &>(*_Tiles);
	_CheckColour.assign((std::size_t)_Area.Width * _Area.Height, 0);
	_CheckDepth.assign((std::size_t)_Area.Width * _Area.Height, 0);
	char const * const base = (char const *)tiles.Lock(Point2D(_Area.X, _Area.Y));
	if (base == NULL) {
		return;
	}
	for (int row = 0; row < _Area.Height; row++) {
		std::memcpy(&_CheckColour[(std::size_t)row * _Area.Width], base + row * tiles.Stride(), _Area.Width * sizeof(unsigned short));
		unsigned short * depth = DepthBuffer->Get_Buffer_Offset(Point2D(_Area.X, _Area.Y + row - DepthBuffer->Get_Bounds().Y));
		unsigned short * out = &_CheckDepth[(std::size_t)row * _Area.Width];
		for (int left = _Area.Width; left > 0;) {
			int const run = std::min(left, (int)(DepthBuffer->Get_Buffer_End() - depth));
			std::memcpy(out, depth, run * sizeof(unsigned short));
			out += run;
			left -= run;
			depth = DepthBuffer->Wrap_Overflow(depth + run);
		}
	}
	tiles.Unlock();
	_CheckFrame = Frame;
	_CheckReady = true;
}


void GpuLayer_End_Pass(void)
{
	_InPass = false;
}


void GpuLayer_Scroll(Surface const & tiles, int x, int y)
{
	if (!Recording(tiles)) {
		return;
	}
	GpuLayerOp & op = Add_Op(GpuLayerOp::SCROLL);
	op.X = x;
	op.Y = y;
}


void GpuLayer_Depth_Clear(Surface const & tiles)
{
	if (Recording(tiles)) {
		Add_Op(GpuLayerOp::DEPTH_CLEAR);
	}
}


void GpuLayer_Depth_Rect(Rect const & rect)
{
	if (!_Enabled || !_Valid) {
		return;
	}
	Rect const clipped = Intersect(rect, Rect(0, 0, _Area.Width, _Area.Height));
	if (!clipped.Is_Valid()) {
		return;
	}
	GpuLayerOp & op = Add_Op(GpuLayerOp::DEPTH_RECT);
	op.X = clipped.X;
	op.Y = clipped.Y;
	op.Width = clipped.Width;
	op.Height = clipped.Height;
}


// Appends the diamond of record to the store as 60 by 30 texels.
static void Store_Diamond(IsoTileRecord const & record)
{
	unsigned char const * mask = Iso_Tile_Mask();
	unsigned char const * pixel = (unsigned char const *)(&record + 1);
	unsigned char const * depth = record.IsHasZData ? (unsigned char const *)&record + record.ZDataOffset : NULL;
	std::size_t const first = _Store.size();
	_Store.resize(first + (std::size_t)ISO_TILE_PIXEL_W * ISO_TILE_PIXEL_H * GPU_LAYER_TEXEL_BYTES, 0);
	unsigned char * out = &_Store[first];
	for (int i = 0; i < ISO_TILE_PIXEL_W * ISO_TILE_PIXEL_H; i++, out += GPU_LAYER_TEXEL_BYTES) {
		if (mask[i] == 0x20) {
			continue;
		}
		out[0] = *pixel++;
		out[1] = depth != NULL ? *depth++ : 0;
		out[2] = 255;
	}
}


// Appends the extra image of record to the store; colour index 0 is see-through.
static void Store_Extra(IsoTileRecord const & record)
{
	unsigned char const * pixel = (unsigned char const *)&record + record.ExtraOffset;
	unsigned char const * depth = record.IsHasZData ? (unsigned char const *)&record + record.ExtraZOffset : NULL;
	int const count = record.ExtraWidth * record.ExtraHeight;
	std::size_t const first = _Store.size();
	_Store.resize(first + (std::size_t)count * GPU_LAYER_TEXEL_BYTES, 0);
	unsigned char * out = &_Store[first];
	for (int i = 0; i < count; i++, out += GPU_LAYER_TEXEL_BYTES) {
		out[0] = pixel[i];
		out[1] = depth != NULL ? depth[i] : 0;
		out[2] = pixel[i] != 0 ? 255 : 0;
	}
}


// The bytes of the record that its stored image is made from.
static std::vector<unsigned char> Source_Bytes(IsoTileRecord const & record, bool extra)
{
	unsigned char const * const base = (unsigned char const *)&record;
	std::vector<unsigned char> bytes(base, base + sizeof(IsoTileRecord));
	auto append = [&bytes](unsigned char const * from, std::size_t count) {
		bytes.insert(bytes.end(), from, from + count);
	};
	if (extra) {
		std::size_t const count = (std::size_t)record.ExtraWidth * record.ExtraHeight;
		append(base + record.ExtraOffset, count);
		if (record.IsHasZData) {
			append(base + record.ExtraZOffset, count);
		}
	} else {
		// A diamond holds 900 pixels: its 29 drawn rows of 4 to 60.
		std::size_t const count = (ISO_TILE_PIXEL_W * ISO_TILE_PIXEL_H) / 2;
		append((unsigned char const *)(&record + 1), count);
		if (record.IsHasZData) {
			append(base + record.ZDataOffset, count);
		}
	}
	return(bytes);
}


// The store offset of the record's image, adding it when the store lacks it; false when the store was emptied to
// make room or because a record's memory holds another tile now, which leaves the recorded draws without their images.
static bool Stored_Image(IsoTileRecord const & record, bool extra, std::uint32_t & offset)
{
	std::uintptr_t const key = (std::uintptr_t)&record + (extra ? 1 : 0);
	auto found = _Images.find(key);
	if (found != _Images.end()) {
		StoredImage & image = found->second;
		if (image.Checked != _Pass) {
			image.Checked = _Pass;
			if (image.Source != Source_Bytes(record, extra)) {
				Empty_Store();
				return(false);
			}
		}
		offset = image.Offset;
		return(true);
	}
	std::size_t const texels = extra ? (std::size_t)record.ExtraWidth * record.ExtraHeight : (std::size_t)ISO_TILE_PIXEL_W * ISO_TILE_PIXEL_H;
	if (_Store.size() / GPU_LAYER_TEXEL_BYTES + texels > STORE_TEXEL_LIMIT) {
		Empty_Store();
		return(false);
	}
	StoredImage image;
	image.Offset = (std::uint32_t)(_Store.size() / GPU_LAYER_TEXEL_BYTES);
	image.Texels = (std::uint32_t)texels;
	image.Checked = _Pass;
	image.Source = Source_Bytes(record, extra);
	if (extra) {
		Store_Extra(record);
	} else {
		Store_Diamond(record);
	}
	offset = image.Offset;
	_Images.emplace(key, std::move(image));
	return(true);
}


void GpuLayer_Tile(Surface const & surface, IsoTileRecord const & record, bool extra, int x, int y, Rect const & clip, bool depth, bool wipe, unsigned short base, unsigned short const * translator, AlphaLightingRemapClass * remap, int level)
{
	if (!Recording(surface)) {
		return;
	}
	int const width = extra ? record.ExtraWidth : ISO_TILE_PIXEL_W;
	// The last row of a diamond is empty and never drawn.
	int const height = extra ? record.ExtraHeight : ISO_TILE_PIXEL_H - 1;
	Rect const shown = Intersect(Intersect(Rect(x, y, width, height), clip), _Area);
	if (!shown.Is_Valid()) {
		return;
	}
	std::uint32_t image = 0;
	if (!Stored_Image(record, extra, image)) {
		GpuLayer_Invalidate("the tile store was emptied");
		return;
	}
	GpuLayerOp & op = Add_Op(GpuLayerOp::TILE);
	op.Depth = depth;
	op.DepthOnly = wipe;
	op.X = shown.X - _Area.X;
	op.Y = shown.Y - _Area.Y;
	op.Width = shown.Width;
	op.Height = shown.Height;
	op.SourceX = shown.X - x;
	op.SourceY = shown.Y - y;
	op.Image = image;
	op.Pitch = width;
	op.Value = wipe ? 0xFFFF : base;
	op.Translator = translator;
	op.Remap = remap;
	op.Level = level;
}


GpuLayerState GpuLayer_State(void)
{
	// An op names its translator and lighting remap by address, and a table freed since then would be read after its end.
	if (_Valid && !_Ops.empty() && _OpsGeneration != Kept_Table_Generation()) {
		GpuLayer_Invalidate("a drawing table changed before the draws were taken");
	}
	GpuLayerState state = {};
	state.Valid = _Enabled && _Valid;
	state.Epoch = _Epoch;
	state.Width = _Area.Width;
	state.Height = _Area.Height;
	state.Ops = &_Ops;
	state.Store = &_Store;
	state.StoreEpoch = _StoreEpoch;
	return(state);
}


void GpuLayer_Taken(void)
{
	_Ops.clear();
}


void GpuLayer_Request_Check(void)
{
	_CheckRequested = true;
	_CheckReady = false;
}


bool GpuLayer_Check_Expected(std::vector<unsigned short> & colour, std::vector<unsigned short> & depth, int & frame)
{
	if (_CheckRequested && _Enabled && _Tiles != NULL && DepthBuffer != NULL) {
		_CheckRequested = false;
		Copy_Expected();
	}
	if (!_CheckReady) {
		return(false);
	}
	_CheckReady = false;
	colour.swap(_CheckColour);
	depth.swap(_CheckDepth);
	frame = _CheckFrame;
	return(true);
}
