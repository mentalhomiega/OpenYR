/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "gpumaplayer.h"

#include "bgfxbackend.h"
#include "dbgprint.h"
#include "gpulayer.h"
#include "perfstat.h"
#include "slowdraw.h"

#include <algorithm>
#include <bgfx/embedded_shader.h>
#include "bgfxviews.hh"
#include <cstring>
#include <utility>
#include <vector>

#include "shaders/mapdraw/fs_maplayer.bin.h"
#include "shaders/mapdraw/fs_maplayerread.bin.h"
#include "shaders/mapdraw/vs_mapdraw.bin.h"

static const bgfx::EmbeddedShader _LayerShaders[] = {
	BGFX_EMBEDDED_SHADER_D3D11(vs_mapdraw),
	BGFX_EMBEDDED_SHADER_D3D11(fs_maplayer),
	BGFX_EMBEDDED_SHADER_D3D11(fs_maplayerread),
	BGFX_EMBEDDED_SHADER_END()
};

static uint64_t const POINT_CLAMP = BGFX_SAMPLER_MIN_POINT | BGFX_SAMPLER_MAG_POINT | BGFX_SAMPLER_MIP_POINT | BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP;

// The store grows by this many rows of texels at a time.
static int const STORE_ROW_STEP = 256;
// A blit arena grows by this many rows of bytes at a time.
static int const ARENA_ROW_STEP = 1024;

enum
{
	MODE_TILE,
	MODE_FLAT,
	MODE_FAR,
	MODE_BLIT,
	MODE_MOVE
};

static uint64_t const STATE_COLOUR = BGFX_STATE_WRITE_RGB | BGFX_STATE_WRITE_A;
static uint64_t const STATE_DEPTH_ONLY = BGFX_STATE_WRITE_Z | BGFX_STATE_DEPTH_TEST_ALWAYS;
// A blit's alpha is the share of the colour under the pixel that stays: none for a copy, one half below a pixel that
// darkens. Both kinds have this one state, so that a run of them is one draw.
static uint64_t const STATE_BLIT = BGFX_STATE_WRITE_RGB | BGFX_STATE_BLEND_FUNC(BGFX_STATE_BLEND_ONE, BGFX_STATE_BLEND_SRC_ALPHA);

static bool _Started = false;
static bool _Failed = false;
static bgfx::ProgramHandle _Program = BGFX_INVALID_HANDLE;
static bgfx::ProgramHandle _ReadProgram = BGFX_INVALID_HANDLE;
static bgfx::UniformHandle _TilesSampler = BGFX_INVALID_HANDLE;
static bgfx::UniformHandle _LayerSampler = BGFX_INVALID_HANDLE;
static bgfx::UniformHandle _LayerDepthSampler = BGFX_INVALID_HANDLE;
static bgfx::UniformHandle _LayerUniform = BGFX_INVALID_HANDLE;
static bgfx::UniformHandle _PixelSampler = BGFX_INVALID_HANDLE;
static bgfx::UniformHandle _ZShapeSampler = BGFX_INVALID_HANDLE;

// The colour indices and depth shapes of the shape blits a frame repeats, in rows of GPU_LAYER_STORE_WIDTH bytes.
struct Arena
{
	bgfx::TextureHandle Texture = BGFX_INVALID_HANDLE;
	int Rows = 0;
};

static Arena _PixelArena;
static Arena _ZShapeArena;

// The layer: a colour and a depth target of the map area's size, addressed as a ring in both directions, so that a
// scroll moves _OriginX, _OriginY, the texel of the area's top left pixel, and copies nothing.
static bgfx::TextureHandle _Colour = BGFX_INVALID_HANDLE;
static bgfx::TextureHandle _Depth = BGFX_INVALID_HANDLE;
static bgfx::FrameBufferHandle _Target = BGFX_INVALID_HANDLE;
static int _Width = 0;
static int _Height = 0;
static int _OriginX = 0;
static int _OriginY = 0;

// The targets of the size before a view change, for the frame that moves their picture into the new ones, and their
// origin and size.
static bgfx::TextureHandle _OldColour = BGFX_INVALID_HANDLE;
static bgfx::TextureHandle _OldDepth = BGFX_INVALID_HANDLE;
static bgfx::FrameBufferHandle _OldTarget = BGFX_INVALID_HANDLE;
static float _OldLayer[4] = {};

// True while the targets hold every draw recorded since the full redraw _Epoch counts.
static bool _Complete = false;
static unsigned _Epoch = 0;

static bgfx::TextureHandle _Store = BGFX_INVALID_HANDLE;
static int _StoreRows = 0;
static std::size_t _StoreSent = 0;
static std::uint32_t _StoreEpoch = 0;

// The layercheck step's read of the targets.
static bgfx::TextureHandle _ReadColour = BGFX_INVALID_HANDLE;
static bgfx::FrameBufferHandle _ReadTarget = BGFX_INVALID_HANDLE;
static bgfx::TextureHandle _Readback = BGFX_INVALID_HANDLE;
static int _ReadWidth = 0;
static int _ReadHeight = 0;
static bool _ReadPending = false;
static std::uint32_t _ReadFrame = 0;
static std::vector<unsigned char> _ReadPixels;
static std::vector<unsigned short> _ExpectedColour;
static std::vector<unsigned short> _ExpectedDepth;
static Rect _ExpectedPart;
static int _ExpectedFrame = 0;


static bool Start(void)
{
	if (_Started || _Failed) {
		return(_Started);
	}
	_Failed = true;
	if (bgfx::getRendererType() != bgfx::RendererType::Direct3D11) {
		return(false);
	}
	_Program = Create_Embedded_Program(_LayerShaders, "vs_mapdraw", _LayerShaders, "fs_maplayer");
	_ReadProgram = Create_Embedded_Program(_LayerShaders, "vs_mapdraw", _LayerShaders, "fs_maplayerread");
	if (!bgfx::isValid(_Program) || !bgfx::isValid(_ReadProgram)) {
		DebugString("GPU_LAYER unavailable: the layer programs did not build\n");
		return(false);
	}
	_TilesSampler = bgfx::createUniform("s_tiles", bgfx::UniformType::Sampler);
	_LayerSampler = bgfx::createUniform("s_layer", bgfx::UniformType::Sampler);
	_LayerDepthSampler = bgfx::createUniform("s_layerz", bgfx::UniformType::Sampler);
	_LayerUniform = bgfx::createUniform("u_layer", bgfx::UniformType::Vec4);
	_PixelSampler = bgfx::createUniform("s_layerpix", bgfx::UniformType::Sampler);
	_ZShapeSampler = bgfx::createUniform("s_zshape", bgfx::UniformType::Sampler);
	_Failed = false;
	_Started = true;
	return(true);
}


static void Destroy_Targets(void)
{
	Release_Handle(_Target);
	Release_Handle(_Colour);
	Release_Handle(_Depth);
	_Width = 0;
	_Height = 0;
	_Complete = false;
}


static void Release_Old_Targets(void)
{
	Release_Handle(_OldTarget);
	Release_Handle(_OldColour);
	Release_Handle(_OldDepth);
}


static bool Size_Targets(int width, int height);


// Makes targets of the new size and keeps the ones in use as the old targets, which the first draws of the frame
// read. False leaves no targets.
static bool Move_Targets(int width, int height)
{
	if (!bgfx::isValid(_Target)) {
		return(false);
	}
	Release_Old_Targets();
	_OldLayer[0] = (float)_OriginX;
	_OldLayer[1] = (float)_OriginY;
	_OldLayer[2] = (float)_Width;
	_OldLayer[3] = (float)_Height;
	_OldColour = std::exchange(_Colour, bgfx::TextureHandle(BGFX_INVALID_HANDLE));
	_OldDepth = std::exchange(_Depth, bgfx::TextureHandle(BGFX_INVALID_HANDLE));
	_OldTarget = std::exchange(_Target, bgfx::FrameBufferHandle(BGFX_INVALID_HANDLE));
	if (!Size_Targets(width, height)) {
		Release_Old_Targets();
		return(false);
	}
	return(true);
}


static bool Size_Targets(int width, int height)
{
	if (bgfx::isValid(_Target) && width == _Width && height == _Height) {
		return(true);
	}
	Destroy_Targets();
	_Colour = Create_Texture(width, height, bgfx::TextureFormat::RGBA16, BGFX_TEXTURE_RT | POINT_CLAMP);
	_Depth = Create_Texture(width, height, bgfx::TextureFormat::D16, BGFX_TEXTURE_RT | POINT_CLAMP);
	if (bgfx::isValid(_Colour) && bgfx::isValid(_Depth)) {
		bgfx::TextureHandle const attachments[2] = { _Colour, _Depth };
		_Target = bgfx::createFrameBuffer(2, attachments, false);
	}
	if (!bgfx::isValid(_Target)) {
		Destroy_Targets();
		return(false);
	}
	Slow_Draw_Note(SLOW_DRAW_TEXTURE_MADE);
	_Width = width;
	_Height = height;
	_OriginX = 0;
	_OriginY = 0;
	return(true);
}


// Makes the store texture hold the store's texels, sending only the rows that gained texels.
static bool Send_Store(GpuLayerState const & state)
{
	std::vector<unsigned char> const & bytes = *state.Store;
	std::size_t const rowbytes = (std::size_t)GPU_LAYER_STORE_WIDTH * GPU_LAYER_TEXEL_BYTES;
	int const rows = (int)((bytes.size() + rowbytes - 1) / rowbytes);
	if (state.StoreEpoch != _StoreEpoch) {
		_StoreEpoch = state.StoreEpoch;
		_StoreSent = 0;
	}
	if (!bgfx::isValid(_Store) || rows > _StoreRows) {
		Release_Handle(_Store);
		_StoreRows = std::max((rows + STORE_ROW_STEP - 1) / STORE_ROW_STEP, 1) * STORE_ROW_STEP;
		_Store = Create_Texture(GPU_LAYER_STORE_WIDTH, _StoreRows, bgfx::TextureFormat::RGBA8, POINT_CLAMP);
		_StoreSent = 0;
		if (!bgfx::isValid(_Store)) {
			_StoreRows = 0;
			return(false);
		}
		Slow_Draw_Note(SLOW_DRAW_TEXTURE_MADE);
	}
	if (bytes.size() <= _StoreSent) {
		return(true);
	}
	int const first = (int)(_StoreSent / rowbytes);
	bgfx::Memory const * const memory = bgfx::alloc((uint32_t)((rows - first) * rowbytes));
	std::memset(memory->data, 0, memory->size);
	std::memcpy(memory->data, &bytes[first * rowbytes], bytes.size() - first * rowbytes);
	bgfx::updateTexture2D(_Store, 0, 0, 0, (uint16_t)first, GPU_LAYER_STORE_WIDTH, (uint16_t)(rows - first), memory);
	_StoreSent = bytes.size();
	return(true);
}


// Makes the arena's texture hold bytes, which a frame's blits read by offset.
static bool Send_Arena(Arena & arena, void const * bytes, std::size_t size)
{
	std::size_t const rowsneeded = (size + GPU_LAYER_STORE_WIDTH - 1) / GPU_LAYER_STORE_WIDTH;
	if (rowsneeded > bgfx::getCaps()->limits.maxTextureSize) {
		return(false);
	}
	int const rows = (int)rowsneeded;
	if (!bgfx::isValid(arena.Texture) || rows > arena.Rows) {
		Release_Handle(arena.Texture);
		arena.Rows = std::min(std::max((rows + ARENA_ROW_STEP - 1) / ARENA_ROW_STEP, 1) * ARENA_ROW_STEP, (int)bgfx::getCaps()->limits.maxTextureSize);
		arena.Texture = Create_Texture(GPU_LAYER_STORE_WIDTH, arena.Rows, bgfx::TextureFormat::R8, POINT_CLAMP);
		if (!bgfx::isValid(arena.Texture)) {
			arena.Rows = 0;
			return(false);
		}
		Slow_Draw_Note(SLOW_DRAW_TEXTURE_MADE);
	}
	if (size == 0) {
		return(true);
	}
	bgfx::Memory const * const memory = bgfx::alloc((uint32_t)rows * GPU_LAYER_STORE_WIDTH);
	std::memcpy(memory->data, bytes, size);
	std::memset(memory->data + size, 0, memory->size - size);
	bgfx::updateTexture2D(arena.Texture, 0, 0, 0, 0, GPU_LAYER_STORE_WIDTH, (uint16_t)rows, memory);
	return(true);
}


// A run of quads that one draw call takes.
struct LayerDraw
{
	uint64_t State;
	int First;
	int Count;
};

static std::vector<MapVertex> _Vertices;
static std::vector<LayerDraw> _Draws;


static int Wrapped(int value, int size)
{
	int const rest = value % size;
	return(rest < 0 ? rest + size : rest);
}


// Adds the quad of width by height area pixels at x, y, which shows the image from sx, sy, split where it crosses
// the edges of the targets' ring.
static void Add_Quad(uint64_t state, int x, int y, int width, int height, int sx, int sy, float const * t1, float const * t2, float const * t3)
{
	if (_Draws.empty() || _Draws.back().State != state) {
		_Draws.push_back(LayerDraw{ state, (int)_Vertices.size(), 0 });
	}
	int const left = Wrapped(x + _OriginX, _Width);
	int const top = Wrapped(y + _OriginY, _Height);
	int const widths[2] = { std::min(width, _Width - left), width - std::min(width, _Width - left) };
	int const heights[2] = { std::min(height, _Height - top), height - std::min(height, _Height - top) };
	static int const order[6] = { 0, 1, 2, 0, 2, 3 };
	for (int piece = 0; piece < 4; piece++) {
		int const pw = widths[piece & 1];
		int const ph = heights[piece >> 1];
		if (pw <= 0 || ph <= 0) {
			continue;
		}
		int const dx = (piece & 1) ? widths[0] : 0;
		int const dy = (piece >> 1) ? heights[0] : 0;
		float const tx = (float)((piece & 1) ? 0 : left);
		float const ty = (float)((piece >> 1) ? 0 : top);
		float const corners[4][2] = { { 0.0f, 0.0f }, { (float)pw, 0.0f }, { (float)pw, (float)ph }, { 0.0f, (float)ph } };
		for (int i = 0; i < 6; i++) {
			float const * corner = corners[order[i]];
			MapVertex v = {};
			v.X = tx + corner[0];
			v.Y = ty + corner[1];
			v.T0[0] = (float)(sx + dx) + corner[0];
			v.T0[1] = (float)(sy + dy) + corner[1];
			v.T0[2] = (float)(x + dx) + corner[0];
			v.T0[3] = (float)(y + dy) + corner[1];
			std::memcpy(v.T1, t1, sizeof(v.T1));
			std::memcpy(v.T2, t2, sizeof(v.T2));
			std::memcpy(v.T3, t3, sizeof(v.T3));
			_Vertices.push_back(v);
		}
		_Draws.back().Count += 6;
	}
}


static void Add_Far(int x, int y, int width, int height)
{
	static float const none[4] = { 0.0f, 1.0f, 0.0f, -1.0f };
	static float const far[4] = { 65535.0f, (float)MODE_FAR, 0.0f, 0.0f };
	if (width > 0 && height > 0) {
		Add_Quad(STATE_DEPTH_ONLY, x, y, width, height, 0, 0, none, far, none);
	}
}


// Moves the picture by x, y and gives the strips that come into the area the far depth, as RingBuffer16::Pan does.
static void Add_Scroll(int x, int y)
{
	_OriginX = Wrapped(_OriginX - x, _Width);
	_OriginY = Wrapped(_OriginY - y, _Height);
	int const strip = std::min(std::abs(x), _Width);
	Add_Far(x > 0 ? 0 : _Width - strip, 0, strip, _Height);
	int const band = std::min(std::abs(y), _Height);
	Add_Far(0, y > 0 ? 0 : _Height - band, _Width, band);
}


static void Build_Draws(std::vector<GpuLayerOp> const & ops, GpuMapLayerTables const & tables)
{
	_Vertices.clear();
	_Draws.clear();
	for (GpuLayerOp const & op : ops) {
		switch (op.Kind) {
			case GpuLayerOp::DEPTH_CLEAR:
				Add_Far(0, 0, _Width, _Height);
				break;
			case GpuLayerOp::SCROLL:
				Add_Scroll(op.X, op.Y);
				break;
			case GpuLayerOp::DEPTH_RECT:
				Add_Far(op.X, op.Y, op.Width, op.Height);
				break;
			case GpuLayerOp::RESIZE: {
				static float const move[4] = { 0.0f, (float)MODE_MOVE, 0.0f, 0.0f };
				static float const none[4] = { 0.0f, 0.0f, -1.0f, 0.0f };
				Add_Far(0, 0, _Width, _Height);
				Add_Quad(STATE_COLOUR | STATE_DEPTH_ONLY, op.X, op.Y, op.Width, op.Height, op.SourceX, op.SourceY, _OldLayer, move, none);
				break;
			}
			case GpuLayerOp::TILE: {
				float t1[4] = { (float)op.Image, (float)op.Pitch, 0.0f, -1.0f };
				tables.Rows(op.Translator, op.Remap, op.Level, t1[2], t1[3]);
				float const t2[4] = { (float)op.Value, (float)(op.DepthOnly ? MODE_FLAT : MODE_TILE), 0.0f, 0.0f };
				static float const t3[4] = { 0.0f, 0.0f, -1.0f, 0.0f };
				uint64_t const state = op.DepthOnly ? STATE_DEPTH_ONLY : op.Depth ? STATE_COLOUR | BGFX_STATE_WRITE_Z | BGFX_STATE_DEPTH_TEST_LEQUAL : STATE_COLOUR;
				Add_Quad(state, op.X, op.Y, op.Width, op.Height, op.SourceX, op.SourceY, t1, t2, t3);
				break;
			}
			case GpuLayerOp::BLIT: {
				float t1[4] = { (float)op.Image, (float)op.Pitch, 0.0f, -1.0f };
				if (op.Translator != NULL) {
					tables.Rows(op.Translator, op.Remap, op.Level, t1[2], t1[3]);
				}
				// The arenas outgrow the whole numbers a float holds, so an offset goes as a row and a column.
				t1[0] = (float)(op.Image / GPU_LAYER_STORE_WIDTH);
				float const t2[4] = { (float)op.ZFirst, (float)(MODE_BLIT + (op.Blend == GpuLayerOp::DARKEN ? 8 : 0)), (float)(op.ZFraction + GPU_LAYER_Z_STEP_LIMIT * op.ZNumerator), (float)(op.Image % GPU_LAYER_STORE_WIDTH) };
				float const t3[4] = { (float)op.ZDenominator, (float)op.ZWrap, op.ZShape < 0 ? -1.0f : (float)(op.ZShape / GPU_LAYER_STORE_WIDTH), op.ZShape < 0 ? 0.0f : (float)(op.ZShape % GPU_LAYER_STORE_WIDTH) };
				uint64_t state = STATE_BLIT;
				if (op.DepthTest) {
					// The blitters draw a pixel whose depth is below the layer's.
					state |= BGFX_STATE_DEPTH_TEST_LESS | (op.DepthWrite ? BGFX_STATE_WRITE_Z : 0);
				}
				Add_Quad(state, op.X, op.Y, op.Width, op.Height, 0, 0, t1, t2, t3);
				break;
			}
		}
	}
}


static bool Submit_Draws(GpuMapLayerTables const & tables)
{
	if (_Vertices.empty()) {
		return(true);
	}
	uint32_t const count = (uint32_t)_Vertices.size();
	if (bgfx::getAvailTransientVertexBuffer(count, *tables.Layout) < count) {
		return(false);
	}
	bgfx::TransientVertexBuffer buffer;
	bgfx::allocTransientVertexBuffer(&buffer, count, *tables.Layout);
	std::memcpy(buffer.data, _Vertices.data(), count * sizeof(MapVertex));

	float projection[16];
	Backend_Build_Ortho_Projection(projection, _Width, _Height);
	bgfx::setViewFrameBuffer(VIEW_MAPLAYER, _Target);
	bgfx::setViewRect(VIEW_MAPLAYER, 0, 0, (uint16_t)_Width, (uint16_t)_Height);
	bgfx::setViewTransform(VIEW_MAPLAYER, NULL, projection);
	bgfx::setViewMode(VIEW_MAPLAYER, bgfx::ViewMode::Sequential);
	bgfx::setViewClear(VIEW_MAPLAYER, BGFX_CLEAR_NONE);
	for (LayerDraw const & draw : _Draws) {
		if (draw.Count == 0) {
			continue;
		}
		tables.Bind();
		bgfx::setTexture(0, _TilesSampler, _Store);
		bgfx::setTexture(5, _ZShapeSampler, _ZShapeArena.Texture);
		bgfx::setTexture(7, _PixelSampler, _PixelArena.Texture);
		if (bgfx::isValid(_OldColour)) {
			bgfx::setTexture(8, _LayerSampler, _OldColour);
			bgfx::setTexture(9, _LayerDepthSampler, _OldDepth);
		}
		bgfx::setVertexBuffer(0, &buffer, (uint32_t)draw.First, (uint32_t)draw.Count);
		bgfx::setState(draw.State);
		bgfx::submit(VIEW_MAPLAYER, _Program);
	}
	Perf_Count(PERF_COUNT_GPU_LAYER_QUADS, count / 6);
	return(true);
}


static void Log_Unchecked(char const * why)
{
	std::vector<unsigned short> colour;
	std::vector<unsigned short> depth;
	int frame = 0;
	Rect part;
	if (GpuLayer_Check_Expected(colour, depth, frame, part)) {
		DebugString("GPU_LAYER frame %d: not compared, %s\n", frame, why);
	}
}


// Starts the layercheck step's read of the targets when the software layer to compare them with is waiting.
static void Start_Check(GpuMapLayerTables const & tables)
{
	if (_ReadPending) {
		return;
	}
	int frame = 0;
	if (!GpuLayer_Check_Expected(_ExpectedColour, _ExpectedDepth, frame, _ExpectedPart)) {
		return;
	}
	_ExpectedFrame = frame;
	if (_ReadWidth != _Width || _ReadHeight != _Height || !bgfx::isValid(_ReadTarget)) {
		Release_Handle(_ReadTarget);
		Release_Handle(_ReadColour);
		Release_Handle(_Readback);
		_ReadColour = Create_Texture(_Width, _Height, bgfx::TextureFormat::RGBA8, BGFX_TEXTURE_RT | POINT_CLAMP);
		_Readback = Create_Texture(_Width, _Height, bgfx::TextureFormat::RGBA8, BGFX_TEXTURE_BLIT_DST | BGFX_TEXTURE_READ_BACK | POINT_CLAMP);
		if (bgfx::isValid(_ReadColour)) {
			_ReadTarget = bgfx::createFrameBuffer(1, &_ReadColour, false);
		}
		_ReadWidth = _Width;
		_ReadHeight = _Height;
	}
	uint32_t const count = 6;
	if (!bgfx::isValid(_ReadTarget) || !bgfx::isValid(_Readback) || bgfx::getAvailTransientVertexBuffer(count, *tables.Layout) < count) {
		DebugString("GPU_LAYER frame %d: not compared, no read target\n", frame);
		return;
	}
	bgfx::TransientVertexBuffer buffer;
	bgfx::allocTransientVertexBuffer(&buffer, count, *tables.Layout);
	MapVertex * const vertex = (MapVertex *)buffer.data;
	std::memset(vertex, 0, count * sizeof(MapVertex));
	float const corners[4][2] = { { 0.0f, 0.0f }, { (float)_Width, 0.0f }, { (float)_Width, (float)_Height }, { 0.0f, (float)_Height } };
	static int const order[6] = { 0, 1, 2, 0, 2, 3 };
	for (int i = 0; i < 6; i++) {
		vertex[i].X = vertex[i].T0[2] = corners[order[i]][0];
		vertex[i].Y = vertex[i].T0[3] = corners[order[i]][1];
	}
	float projection[16];
	Backend_Build_Ortho_Projection(projection, _Width, _Height);
	bgfx::setViewFrameBuffer(VIEW_MAPLAYERREAD, _ReadTarget);
	bgfx::setViewRect(VIEW_MAPLAYERREAD, 0, 0, (uint16_t)_Width, (uint16_t)_Height);
	bgfx::setViewTransform(VIEW_MAPLAYERREAD, NULL, projection);
	bgfx::setViewClear(VIEW_MAPLAYERREAD, BGFX_CLEAR_NONE);
	float const layer[4] = { (float)_OriginX, (float)_OriginY, (float)_Width, (float)_Height };
	bgfx::setUniform(_LayerUniform, layer);
	bgfx::setTexture(0, _LayerSampler, _Colour);
	bgfx::setTexture(1, _LayerDepthSampler, _Depth);
	bgfx::setVertexBuffer(0, &buffer, 0, count);
	bgfx::setState(BGFX_STATE_WRITE_RGB | BGFX_STATE_WRITE_A);
	bgfx::submit(VIEW_MAPLAYERREAD, _ReadProgram);
	_ReadPixels.assign((std::size_t)_Width * _Height * 4, 0);
	bgfx::blit(VIEW_MAPREAD, _Readback, 0, 0, _ReadColour);
	_ReadFrame = bgfx::readTexture(_Readback, _ReadPixels.data());
	_ReadPending = true;
}


void GpuMapLayer_For_Each_Table(std::function<void(unsigned short const *, AlphaLightingRemapClass const *)> const & visit)
{
	GpuLayerState const state = GpuLayer_State();
	if (!state.Valid) {
		return;
	}
	for (GpuLayerOp const & op : *state.Ops) {
		if ((op.Kind == GpuLayerOp::TILE || op.Kind == GpuLayerOp::BLIT) && op.Translator != NULL) {
			visit(op.Translator, op.Remap);
		}
	}
}


void GpuMapLayer_Submit(GpuMapLayerTables const & tables)
{
	GpuLayerState const state = GpuLayer_State();
	if (!state.Valid) {
		_Complete = false;
		Log_Unchecked("the record is not whole since the last full redraw");
		return;
	}
	bool const fresh = state.Epoch != _Epoch || !_Complete;
	bool const moved = !fresh && !state.Ops->empty() && state.Ops->front().Kind == GpuLayerOp::RESIZE;
	if (!Start() || !(moved ? Move_Targets(state.Width, state.Height) : Size_Targets(state.Width, state.Height))) {
		GpuLayer_Invalidate("the GPU has no layer targets");
		_Complete = false;
		return;
	}
	if (fresh && (state.Ops->empty() || state.Ops->front().Kind != GpuLayerOp::DEPTH_CLEAR)) {
		// The targets miss draws that are no longer in the record.
		GpuLayer_Invalidate("the GPU's layer missed draws");
		_Complete = false;
		return;
	}
	Build_Draws(*state.Ops, tables);
	if (!Send_Store(state) || !Send_Arena(_PixelArena, state.Pixels->data(), state.Pixels->size())
		|| !Send_Arena(_ZShapeArena, state.ZShapes->data(), state.ZShapes->size()) || !Submit_Draws(tables)) {
		GpuLayer_Invalidate("the layer's draws do not fit the frame");
		Release_Old_Targets();
		_Complete = false;
		return;
	}
	Release_Old_Targets();
	_Epoch = state.Epoch;
	_Complete = true;
	GpuLayer_Taken();
	Start_Check(tables);
}


void GpuMapLayer_After_Frame(std::uint32_t frame)
{
	if (!_ReadPending || frame < _ReadFrame) {
		return;
	}
	_ReadPending = false;
	std::size_t const pixels = _ExpectedColour.size();
	if (_ReadPixels.size() != pixels * 4 || _ExpectedDepth.size() != pixels) {
		DebugString("GPU_LAYER frame %d: not compared, the area changed\n", _ExpectedFrame);
		return;
	}
	int colours = 0;
	int depths = 0;
	std::size_t first = pixels;
	Rect box;
	for (std::size_t i = 0; i < pixels; i++) {
		if (!_ExpectedPart.Is_Overlapping(Rect((int)(i % _ReadWidth), (int)(i / _ReadWidth), 1, 1))) {
			continue;
		}
		unsigned char const * const read = &_ReadPixels[i * 4];
		// The readback is BGRA or RGBA by renderer; Direct3D 11 gives RGBA for an RGBA8 texture.
		unsigned const colour = (unsigned)read[0] << 8 | read[1];
		unsigned const depth = (unsigned)read[2] << 8 | read[3];
		bool const colourdiffers = colour != _ExpectedColour[i];
		bool const depthdiffers = depth != _ExpectedDepth[i];
		colours += colourdiffers;
		depths += depthdiffers;
		if (colourdiffers || depthdiffers) {
			first = std::min(first, i);
			box = Union(box, Rect((int)(i % _ReadWidth), (int)(i / _ReadWidth), 1, 1));
		}
	}
	if (first == pixels) {
		DebugString("GPU_LAYER frame %d: %dx%d, colour differing 0, depth differing 0\n", _ExpectedFrame, _ExpectedPart.Width, _ExpectedPart.Height);
		return;
	}
	unsigned char const * const read = &_ReadPixels[first * 4];
	DebugString("GPU_LAYER frame %d: %dx%d, colour differing %d, depth differing %d, within %dx%d at %d,%d, first at %d,%d: colour %04x for %04x, depth %04x for %04x\n",
		_ExpectedFrame, _ExpectedPart.Width, _ExpectedPart.Height, colours, depths, box.Width, box.Height, box.X, box.Y, (int)(first % _ReadWidth), (int)(first / _ReadWidth),
		(unsigned)read[0] << 8 | read[1], _ExpectedColour[first], (unsigned)read[2] << 8 | read[3], _ExpectedDepth[first]);
}


void GpuMapLayer_Shutdown(void)
{
	Destroy_Targets();
	Release_Old_Targets();
	Release_Handle(_Store);
	Release_Handle(_PixelArena.Texture);
	Release_Handle(_ZShapeArena.Texture);
	_PixelArena.Rows = 0;
	_ZShapeArena.Rows = 0;
	_StoreRows = 0;
	_StoreSent = 0;
	Release_Handle(_ReadTarget);
	Release_Handle(_ReadColour);
	Release_Handle(_Readback);
	_ReadWidth = 0;
	_ReadHeight = 0;
	_ReadPending = false;
	Release_Handle(_Program);
	Release_Handle(_ReadProgram);
	for (bgfx::UniformHandle * uniform : { &_TilesSampler, &_LayerSampler, &_LayerDepthSampler, &_LayerUniform, &_PixelSampler, &_ZShapeSampler }) {
		Release_Handle(*uniform);
	}
	_Started = false;
	_Failed = false;
}
