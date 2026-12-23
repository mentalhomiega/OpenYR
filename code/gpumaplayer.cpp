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

enum
{
	MODE_TILE,
	MODE_FLAT,
	MODE_FAR
};

static bool _Started = false;
static bool _Failed = false;
static bgfx::ProgramHandle _Program = BGFX_INVALID_HANDLE;
static bgfx::ProgramHandle _ReadProgram = BGFX_INVALID_HANDLE;
static bgfx::UniformHandle _TilesSampler = BGFX_INVALID_HANDLE;
static bgfx::UniformHandle _LayerSampler = BGFX_INVALID_HANDLE;
static bgfx::UniformHandle _LayerDepthSampler = BGFX_INVALID_HANDLE;
static bgfx::UniformHandle _LayerUniform = BGFX_INVALID_HANDLE;

// The layer: a colour and a depth target of the map area's size, addressed as a ring in both directions, so that a
// scroll moves _OriginX, _OriginY, the texel of the area's top left pixel, and copies nothing.
static bgfx::TextureHandle _Colour = BGFX_INVALID_HANDLE;
static bgfx::TextureHandle _Depth = BGFX_INVALID_HANDLE;
static bgfx::FrameBufferHandle _Target = BGFX_INVALID_HANDLE;
static int _Width = 0;
static int _Height = 0;
static int _OriginX = 0;
static int _OriginY = 0;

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


// A run of quads that one draw call takes.
struct LayerDraw
{
	int Mode;
	bool Depth;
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
static void Add_Quad(int mode, bool depth, int x, int y, int width, int height, int sx, int sy, float const * t1, float value)
{
	if (_Draws.empty() || _Draws.back().Mode != mode || _Draws.back().Depth != depth) {
		_Draws.push_back(LayerDraw{ mode, depth, (int)_Vertices.size(), 0 });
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
			v.T2[0] = value;
			v.T2[1] = (float)mode;
			_Vertices.push_back(v);
		}
		_Draws.back().Count += 6;
	}
}


static void Add_Far(int x, int y, int width, int height)
{
	static float const none[4] = { 0.0f, 1.0f, 0.0f, -1.0f };
	if (width > 0 && height > 0) {
		Add_Quad(MODE_FAR, true, x, y, width, height, 0, 0, none, 65535.0f);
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
			case GpuLayerOp::TILE: {
				float t1[4] = { (float)op.Image, (float)op.Pitch, 0.0f, -1.0f };
				tables.Rows(op.Translator, op.Remap, op.Level, t1[2], t1[3]);
				Add_Quad(op.DepthOnly ? MODE_FLAT : MODE_TILE, op.Depth, op.X, op.Y, op.Width, op.Height, op.SourceX, op.SourceY, t1, (float)op.Value);
				break;
			}
		}
	}
}


static uint64_t State_Of(LayerDraw const & draw)
{
	if (draw.Mode == MODE_FAR || draw.Mode == MODE_FLAT) {
		return(BGFX_STATE_WRITE_Z | BGFX_STATE_DEPTH_TEST_ALWAYS);
	}
	uint64_t const colour = BGFX_STATE_WRITE_RGB | BGFX_STATE_WRITE_A;
	return(draw.Depth ? colour | BGFX_STATE_WRITE_Z | BGFX_STATE_DEPTH_TEST_LEQUAL : colour);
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
		bgfx::setVertexBuffer(0, &buffer, (uint32_t)draw.First, (uint32_t)draw.Count);
		bgfx::setState(State_Of(draw));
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
	if (GpuLayer_Check_Expected(colour, depth, frame)) {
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
	if (!GpuLayer_Check_Expected(_ExpectedColour, _ExpectedDepth, frame)) {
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
		if (op.Kind == GpuLayerOp::TILE) {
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
	if (!Start() || !Size_Targets(state.Width, state.Height)) {
		GpuLayer_Invalidate("the GPU has no layer targets");
		return;
	}
	bool const fresh = state.Epoch != _Epoch || !_Complete;
	if (fresh && (state.Ops->empty() || state.Ops->front().Kind != GpuLayerOp::DEPTH_CLEAR)) {
		// The targets miss draws that are no longer in the record.
		GpuLayer_Invalidate("the GPU's layer missed draws");
		_Complete = false;
		return;
	}
	Build_Draws(*state.Ops, tables);
	if (!Send_Store(state) || !Submit_Draws(tables)) {
		GpuLayer_Invalidate("the layer's draws do not fit the frame");
		_Complete = false;
		return;
	}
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
	for (std::size_t i = 0; i < pixels; i++) {
		unsigned char const * const read = &_ReadPixels[i * 4];
		// The readback is BGRA or RGBA by renderer; Direct3D 11 gives RGBA for an RGBA8 texture.
		unsigned const colour = (unsigned)read[0] << 8 | read[1];
		unsigned const depth = (unsigned)read[2] << 8 | read[3];
		bool const colourdiffers = colour != _ExpectedColour[i];
		bool const depthdiffers = depth != _ExpectedDepth[i];
		colours += colourdiffers;
		depths += depthdiffers;
		if ((colourdiffers || depthdiffers) && first == pixels) {
			first = i;
		}
	}
	if (first == pixels) {
		DebugString("GPU_LAYER frame %d: %dx%d, colour differing 0, depth differing 0\n", _ExpectedFrame, _ReadWidth, _ReadHeight);
		return;
	}
	unsigned char const * const read = &_ReadPixels[first * 4];
	DebugString("GPU_LAYER frame %d: %dx%d, colour differing %d, depth differing %d, first at %d,%d: colour %04x for %04x, depth %04x for %04x\n",
		_ExpectedFrame, _ReadWidth, _ReadHeight, colours, depths, (int)(first % _ReadWidth), (int)(first / _ReadWidth),
		(unsigned)read[0] << 8 | read[1], _ExpectedColour[first], (unsigned)read[2] << 8 | read[3], _ExpectedDepth[first]);
}


void GpuMapLayer_Shutdown(void)
{
	Destroy_Targets();
	Release_Handle(_Store);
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
	for (bgfx::UniformHandle * uniform : { &_TilesSampler, &_LayerSampler, &_LayerDepthSampler, &_LayerUniform }) {
		Release_Handle(*uniform);
	}
	_Started = false;
	_Failed = false;
}
