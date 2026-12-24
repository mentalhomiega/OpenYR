/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "gpulayer.h"

#include "_tactica.h"
#include "blit.h"
#include "blitter.h"
#include "dbgprint.h"
#include "ftimer.h"
#include "globals.h"
#include "isotype.h"
#include "keptcopy.h"
#include "layerfade.h"
#include "rlerle.h"
#include "surface.h"
#include "tactical.h"
#include "zbuffer.h"

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <typeinfo>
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
static std::vector<GpuLayerTable> _Tables;
static std::size_t _LastTable = 0;
static GpuAtlasClass _Pictures(GPU_LAYER_PICTURE_BYTES, true);
static std::vector<unsigned char> _Arena;
// True from the end of a pass that recorded draws until the GPU takes them.
static bool _PassWaits = false;
// True once the GPU has taken a record of the whole layer, until the record ends.
static bool _Taken = false;
// True during a pass whose recorded draws the software leaves out, and while its layer misses any.
static bool _GpuOnly = false;
static bool _Misses = false;
// True during a whole redraw for the software's layer, and when only that layer gets it.
static bool _MakingWhole = false;
static bool _SoftwareOnly = false;
static bool _KeepSoftware = false;
static int _MadeWhole = 0;
static char const * const WHOLE_FOR_FRAME = "a frame that reads it";
static char const * _WholeFor = WHOLE_FOR_FRAME;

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


static void Forget_Ops(void)
{
	_Ops.clear();
	_Tables.clear();
	_Arena.clear();
	_PassWaits = false;
}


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
		_Taken = false;
		Forget_Ops();
	}
}


bool GpuLayer_Enabled(void)
{
	return(_Enabled);
}


void GpuLayer_Invalidate(char const * reason)
{
	if (!_Enabled || _SoftwareOnly) {
		return;
	}
	static char const * logged = NULL;
	if (_Valid || reason != logged) {
		DebugString("GPU_LAYER invalid: %s\n", reason);
		logged = reason;
	}
	_Valid = false;
	_Taken = false;
	Forget_Ops();
}


void GpuLayer_Alpha_Changes(void)
{
	if (_PassWaits) {
		GpuLayer_Invalidate("the alpha buffer changed before the draws were taken");
	}
}


static void Empty_Store(void)
{
	_Images.clear();
	_Store.clear();
	_StoreEpoch++;
}


// True after a view change until the pass or scroll that names the tile layer of the new area.
static bool _AdoptTiles = false;


static bool Recording(Surface const & surface)
{
	if (_AdoptTiles) {
		_AdoptTiles = false;
		_Tiles = &surface;
	}
	return(_Enabled && _Valid && !_SoftwareOnly && &surface == _Tiles);
}


// Says whether the software leaves out the draw just recorded.
static bool Left_To_Gpu(void)
{
	_Misses = _Misses || _GpuOnly;
	return(_GpuOnly);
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


// The index in _Tables of the pair, which most draws share with the one before.
static int Table_Index(unsigned short const * translator, AlphaLightingRemapClass * remap)
{
	auto const same = [&](GpuLayerTable const & table) { return(table.Translator == translator && table.Remap == remap); };
	if (_LastTable < _Tables.size() && same(_Tables[_LastTable])) {
		return((int)_LastTable);
	}
	_LastTable = (std::size_t)(std::find_if(_Tables.begin(), _Tables.end(), same) - _Tables.begin());
	if (_LastTable == _Tables.size()) {
		_Tables.push_back(GpuLayerTable{ translator, remap });
	}
	return((int)_LastTable);
}


static GpuLayerOp::BlendType Blend_Of(BlitDesc::KindType kind)
{
	switch (kind) {
		case BlitDesc::DARKEN:
			return(GpuLayerOp::DARKEN);
		case BlitDesc::LUCENT25:
			return(GpuLayerOp::LUCENT25);
		case BlitDesc::LUCENT50:
			return(GpuLayerOp::LUCENT50);
		case BlitDesc::LUCENT75:
			return(GpuLayerOp::LUCENT75);
		default:
			return(GpuLayerOp::COPY);
	}
}


// Adds the blit as an op with no picture yet, or ends the record and returns NULL when it cannot hold the blit.
template<class BlitterType>
static GpuLayerOp * Add_Blit(BlitterType const & blitter, int x, int y, int width, int height, int z, int zfraction, int znumerator, int zdenominator, int zwrap, int alpha)
{
	BlitDesc desc;
	bool const writes = blitter.Describe_Depth_Write(desc);
	if (!writes && !blitter.Describe(desc)) {
		DebugString("GPU_LAYER blitter not recorded: %s\n", typeid(blitter).name());
		GpuLayer_Invalidate("a blit the record cannot hold");
		return(NULL);
	}
	if (zfraction < 0 || zfraction >= GPU_LAYER_Z_STEP_LIMIT || znumerator >= GPU_LAYER_Z_STEP_LIMIT) {
		GpuLayer_Invalidate("a blit whose depth step the record cannot hold");
		return(NULL);
	}
	GpuLayerOp & op = Add_Op(GpuLayerOp::BLIT);
	op.X = x - _Area.X;
	op.Y = y - _Area.Y;
	op.Width = width;
	op.Height = height;
	op.DepthTest = desc.ZRead;
	op.DepthWrite = writes;
	op.Blend = Blend_Of(desc.Kind);
	op.Table = op.Blend == GpuLayerOp::DARKEN ? -1 : Table_Index(desc.Translator, desc.AlphaRemap);
	op.Level = alpha;
	op.ZFirst = z;
	op.ZFraction = zfraction;
	op.ZNumerator = std::max(znumerator, 1);
	op.ZDenominator = zdenominator;
	op.ZWrap = zwrap;
	op.ZShape = -1;
	return(&op);
}


// Names the blit's picture, whose clipped corner lies left pixels into its row, in the picture store when image is its
// offset there. Otherwise the picture's width by height bytes go into the arena, and the caller writes them where this
// points.
static unsigned char * Set_Image(GpuLayerOp & op, std::int64_t image, int left)
{
	if (image >= 0) {
		op.Image = (std::uint32_t)(image + (std::int64_t)Blit_Record_Source.Top * Blit_Record_Source.Width + left);
		op.Pitch = Blit_Record_Source.Width;
		return(NULL);
	}
	op.Image = (std::uint32_t)_Arena.size();
	op.Pitch = op.Width;
	op.ImageInArena = true;
	_Arena.resize(_Arena.size() + (std::size_t)op.Width * op.Height);
	return(&_Arena[op.Image]);
}


// Gives the op the depth shape an RLE blit reads from zshape on. rows and leftmargin are the blit's own.
static void Set_Z_Shape(GpuLayerOp & op, signed char const * zshape, int zshapepitch, void const * rows, int leftmargin)
{
	BlitRecordSource const & source = Blit_Record_Source;
	op.ZDenominator = 0;
	if (source.ZShapeBase != NULL && !op.ImageInArena) {
		std::int64_t const shape = _Pictures.Picture(BlitRecordSource{ source.ZShapeBase, source.ZShapeWidth, source.ZShapeHeight, 0, 0, source.ZShapeWidth });
		if (shape >= 0) {
			op.ZShape = (std::int32_t)(shape + (zshape - source.ZShapeBase));
			op.ZShapePitch = source.ZShapeWidth;
			return;
		}
	}
	op.ZShape = (std::int32_t)_Arena.size();
	op.ZShapePitch = op.Width;
	op.ZShapeInArena = true;
	_Arena.resize(_Arena.size() + (std::size_t)op.Width * op.Height);
	unsigned char * out = &_Arena[op.ZShape];
	unsigned char const * row = (unsigned char const *)rows;
	for (int r = 0; r < op.Height; r++) {
		// The blitters do not step the depth shape over a see-through run that the left clip edge cuts, so the rest of
		// that row reads the shape that many pixels to the left. The shader does the same for a stored image.
		unsigned char const * data = row + sizeof(unsigned short);
		int const lag = op.ImageInArena && leftmargin > 0 ? std::min(Skip_Leading_Pixels(data, leftmargin), op.Width) : 0;
		std::memset(out, 0, (std::size_t)lag);
		std::memcpy(out + lag, zshape + r * zshapepitch, (std::size_t)(op.Width - lag));
		out += op.Width;
		row += *(unsigned short const *)row;
	}
}


// Records a shape blit into the layer. True means only the GPU draws it.
static bool Record_RLE(Surface const & dest, RLEBlitter const & blitter, int x, int y, int width, int height, void const * rows, int leftmargin, int z, int zfraction, int znumerator, int zdenominator, int zwrap, signed char const * zshape, int zshapepitch, int alpha)
{
	if (!Recording(dest) || width <= 0 || height <= 0) {
		return(false);
	}
	GpuLayerOp * const op = Add_Blit(blitter, x, y, width, height, z, zfraction, znumerator, zdenominator, zwrap, alpha);
	if (op == NULL) {
		return(false);
	}
	if (unsigned char * const out = Set_Image(*op, _Pictures.Frame(Blit_Record_Source), leftmargin)) {
		Decode_RLE_Rows(out, rows, leftmargin, width, height);
	}
	if (zshape != NULL) {
		Set_Z_Shape(*op, zshape, zshapepitch, rows, leftmargin);
	}
	return(Left_To_Gpu());
}


// Records a plain blit into the layer, such as a bridge's shadow.
static bool Record_Bit(Surface const & dest, Blitter const & blitter, int x, int y, int width, int height, unsigned char const * pixels, int pitch, int z, int zfraction, int znumerator, int zdenominator, int zwrap, int alpha)
{
	if (!Recording(dest) || width <= 0 || height <= 0) {
		return(false);
	}
	if (pixels == NULL || Blit_Record_Source.Base == NULL) {
		GpuLayer_Invalidate("a plain blit without colour indices");
		return(false);
	}
	GpuLayerOp * const op = Add_Blit(blitter, x, y, width, height, z, zfraction, znumerator, zdenominator, zwrap, alpha);
	if (op == NULL) {
		return(false);
	}
	if (unsigned char * const out = Set_Image(*op, _Pictures.Picture(Blit_Record_Source), Blit_Record_Source.Left)) {
		for (int r = 0; r < height; r++) {
			std::memcpy(out + (std::size_t)r * width, pixels + r * pitch, (std::size_t)width);
		}
	}
	return(Left_To_Gpu());
}


// Starts the record again at a pass that draws every pixel of the map in the area, so what was recorded before it
// is not needed.
static void Start_Whole_Record(void)
{
	Forget_Ops();
	_Valid = true;
	_Epoch++;
	Add_Op(GpuLayerOp::DEPTH_CLEAR);
	Blit_Record_RLE = Record_RLE;
	Blit_Record_Bit = Record_Bit;
}


// Counts a whole redraw that the software's layer gets.
static void Note_Whole(void)
{
	if (_Misses) {
		DebugString("GPU_LAYER frame %d: the software's layer is made whole for %s\n", Frame, _WholeFor);
		_MadeWhole++;
		_Misses = false;
	}
}


void GpuLayer_Begin_Pass(Surface const & tiles, Rect const & area, bool fullredraw, bool gpu_only)
{
	_GpuOnly = _Enabled && _Taken && gpu_only && !_MakingWhole && !_KeepSoftware;
	if (fullredraw && !_GpuOnly) {
		Note_Whole();
	}
	if (!_Enabled || _SoftwareOnly) {
		return;
	}
	_Pass++;
	if (_AdoptTiles && area == _Area) {
		_AdoptTiles = false;
		_Tiles = &tiles;
	}
	if (&tiles != _Tiles || area != _Area) {
		GpuLayer_Invalidate("another layer or area");
		_Tiles = &tiles;
		_Area = area;
	}
	if (_Ops.size() > OPS_LIMIT) {
		GpuLayer_Invalidate("the draws were not taken");
	}
	_InPass = true;
	_Pictures.Begin_Pass(!fullredraw && !_Ops.empty());
	if (fullredraw) {
		Start_Whole_Record();
	} else if (_Valid) {
		Blit_Record_RLE = Record_RLE;
		Blit_Record_Bit = Record_Bit;
	}
}


static Rect _CheckPart;


static void Copy_Expected(void)
{
	Rect const whole(0, 0, _Area.Width, _Area.Height);
	_CheckPart = TacticalMap != NULL ? Intersect(TacticalMap->Drawn_Picture_Part(whole.Width, whole.Height), whole) : whole;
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
	if (_InPass && _Enabled) {
		Blit_Record_RLE = NULL;
		Blit_Record_Bit = NULL;
		_PassWaits = !_Ops.empty();
	}
	_InPass = false;
	_GpuOnly = false;
}


bool GpuLayer_Software_Is_Whole(void)
{
	return(!_Misses);
}


bool GpuLayer_Needs_Whole(bool gpu_only)
{
	return(_Misses && !(gpu_only && _Enabled && _Valid && !_KeepSoftware));
}


GpuLayerWholeScope::GpuLayerWholeScope(char const * reason)
{
	_WholeFor = reason;
	// A light fade that waits (layerfade.h) starts again at a whole redraw, so the GPU's layer must start again too.
	_MakingWhole = true;
	_SoftwareOnly = _Enabled && _Valid && !LayerFade_Active();
}


GpuLayerWholeScope::~GpuLayerWholeScope(void)
{
	_WholeFor = WHOLE_FOR_FRAME;
	_MakingWhole = false;
	_SoftwareOnly = false;
}


void GpuLayer_Keep_Software(bool keep)
{
	_KeepSoftware = keep;
}


void GpuLayer_Log_Whole(void)
{
	DebugString("GPU_LAYER software layer made whole %d times\n", _MadeWhole);
	_MadeWhole = 0;
}


void GpuLayer_View_Changed(Rect const & area, Rect const & from, Point2D const & to)
{
	if (!_Enabled || !_Valid) {
		return;
	}
	if (!from.Is_Valid()) {
		GpuLayer_Invalidate("the view changed and kept no picture");
		return;
	}
	if (!_Ops.empty()) {
		GpuLayer_Invalidate("the view changed before the draws were taken");
		return;
	}
	GpuLayerOp & op = Add_Op(GpuLayerOp::RESIZE);
	op.X = to.X;
	op.Y = to.Y;
	op.Width = from.Width;
	op.Height = from.Height;
	op.SourceX = from.X;
	op.SourceY = from.Y;
	_Area = area;
	_AdoptTiles = true;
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
	if (!_Enabled || !_InPass) {
		return;
	}
	Rect const whole(0, 0, _Area.Width, _Area.Height);
	Rect const clipped = Intersect(rect, whole);
	if (clipped == whole) {
		// A zoom step redraws the layer as one area over the whole view.
		Start_Whole_Record();
		return;
	}
	if (!_Valid || !clipped.Is_Valid()) {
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


bool GpuLayer_Tile(Surface const & surface, IsoTileRecord const & record, bool extra, int x, int y, Rect const & clip, bool depth, bool wipe, unsigned short base, unsigned short const * translator, AlphaLightingRemapClass * remap, int level)
{
	if (!Recording(surface)) {
		return(false);
	}
	int const width = extra ? record.ExtraWidth : ISO_TILE_PIXEL_W;
	// The last row of a diamond is empty and never drawn.
	int const height = extra ? record.ExtraHeight : ISO_TILE_PIXEL_H - 1;
	Rect const shown = Intersect(Intersect(Rect(x, y, width, height), clip), _Area);
	if (!shown.Is_Valid()) {
		return(false);
	}
	std::uint32_t image = 0;
	if (!Stored_Image(record, extra, image)) {
		GpuLayer_Invalidate("the tile store was emptied");
		return(false);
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
	op.Table = Table_Index(translator, remap);
	op.Level = level;
	return(Left_To_Gpu());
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
	state.Tables = &_Tables;
	state.Pictures = &_Pictures.Contents();
	state.Arena = &_Arena;
	return(state);
}


void GpuLayer_Taken(void)
{
	Forget_Ops();
	_Taken = _Valid;
}


void GpuLayer_Request_Check(void)
{
	_CheckRequested = true;
	_CheckReady = false;
}


bool GpuLayer_Check_Requested(void)
{
	return(_CheckRequested);
}


bool GpuLayer_Check_Expected(std::vector<unsigned short> & colour, std::vector<unsigned short> & depth, int & frame, Rect & part)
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
	part = _CheckPart;
	return(true);
}
