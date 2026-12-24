/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "gpumaplayer.h"

#include "alphalighting.h"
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
#include "shaders/mapdraw/vs_maplayer.bin.h"

static const bgfx::EmbeddedShader _LayerShaders[] = {
	BGFX_EMBEDDED_SHADER_D3D11(vs_mapdraw),
	BGFX_EMBEDDED_SHADER_D3D11(vs_maplayer),
	BGFX_EMBEDDED_SHADER_D3D11(fs_maplayer),
	BGFX_EMBEDDED_SHADER_D3D11(fs_maplayerread),
	BGFX_EMBEDDED_SHADER_END()
};

static uint64_t const POINT_CLAMP = BGFX_SAMPLER_MIN_POINT | BGFX_SAMPLER_MAG_POINT | BGFX_SAMPLER_MIP_POINT | BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP;

// The fewest rows a store or the arena has; one that is full is made again with twice the rows.
static int const STORE_ROWS = 512;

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
// A blit's alpha is the share of the colour under the pixel that stays, from none for a copy to one half below a pixel
// that darkens. All kinds have this one state, so that a run of them is one draw. The colour under the pixel is not
// rounded down first: what is left of it below the lowest bit of a 565 channel never reaches that bit.
static uint64_t const STATE_BLIT = BGFX_STATE_WRITE_RGB | BGFX_STATE_BLEND_FUNC(BGFX_STATE_BLEND_ONE, BGFX_STATE_BLEND_SRC_ALPHA);

static bool _Started = false;
static bool _Failed = false;
static bgfx::ProgramHandle _Program = BGFX_INVALID_HANDLE;
static bgfx::ProgramHandle _ReadProgram = BGFX_INVALID_HANDLE;
static bgfx::UniformHandle _TilesSampler = BGFX_INVALID_HANDLE;
static bgfx::UniformHandle _LayerSampler = BGFX_INVALID_HANDLE;
static bgfx::UniformHandle _LayerDepthSampler = BGFX_INVALID_HANDLE;
static bgfx::UniformHandle _LayerUniform = BGFX_INVALID_HANDLE;
static bgfx::UniformHandle _ArenaSampler = BGFX_INVALID_HANDLE;
static bgfx::UniformHandle _PictureSampler = BGFX_INVALID_HANDLE;
static bgfx::UniformHandle _SkipSampler = BGFX_INVALID_HANDLE;
static bgfx::VertexBufferHandle _Corners = BGFX_INVALID_HANDLE;

// A texture of GPU_LAYER_STORE_WIDTH texels a row that holds a growing list of bytes, of which Sent are up to date.
struct ByteStore
{
	bgfx::TextureFormat::Enum Format;
	int TexelBytes;
	bgfx::TextureHandle Texture = BGFX_INVALID_HANDLE;
	int Rows = 0;
	std::size_t Sent = 0;
	std::uint32_t Epoch = 0;
};

static ByteStore _Store = { bgfx::TextureFormat::RGBA8, GPU_LAYER_TEXEL_BYTES };
static ByteStore _PictureStore = { bgfx::TextureFormat::R8, 1 };
static ByteStore _SkipStore = { bgfx::TextureFormat::R8, 1 };
// The bytes of the blits whose pictures the picture store could not take, sent whole each frame.
static ByteStore _ArenaStore = { bgfx::TextureFormat::R8, 1 };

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

// The copy of the colour target that a blit reads which rounds the colour under it down before it scales it.
static bgfx::TextureHandle _Snapshot = BGFX_INVALID_HANDLE;

// True while the targets hold every draw recorded since the full redraw _Epoch counts.
static bool _Complete = false;
static unsigned _Epoch = 0;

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
	_Program = Create_Embedded_Program(_LayerShaders, "vs_maplayer", _LayerShaders, "fs_maplayer");
	_ReadProgram = Create_Embedded_Program(_LayerShaders, "vs_mapdraw", _LayerShaders, "fs_maplayerread");
	if (!bgfx::isValid(_Program) || !bgfx::isValid(_ReadProgram)) {
		DebugString("GPU_LAYER unavailable: the layer programs did not build\n");
		return(false);
	}
	_TilesSampler = bgfx::createUniform("s_tiles", bgfx::UniformType::Sampler);
	_LayerSampler = bgfx::createUniform("s_layer", bgfx::UniformType::Sampler);
	_LayerDepthSampler = bgfx::createUniform("s_layerz", bgfx::UniformType::Sampler);
	_LayerUniform = bgfx::createUniform("u_layer", bgfx::UniformType::Vec4);
	_ArenaSampler = bgfx::createUniform("s_layerarena", bgfx::UniformType::Sampler);
	_PictureSampler = bgfx::createUniform("s_layerpics", bgfx::UniformType::Sampler);
	_SkipSampler = bgfx::createUniform("s_layerskips", bgfx::UniformType::Sampler);
	static float const corners[6][2] = { { 0.0f, 0.0f }, { 1.0f, 0.0f }, { 1.0f, 1.0f }, { 0.0f, 0.0f }, { 1.0f, 1.0f }, { 0.0f, 1.0f } };
	bgfx::VertexLayout layout;
	layout.begin().add(bgfx::Attrib::Position, 2, bgfx::AttribType::Float).end();
	_Corners = bgfx::createVertexBuffer(bgfx::makeRef(corners, sizeof(corners)), layout);
	_Failed = false;
	_Started = true;
	return(true);
}


static void Destroy_Targets(void)
{
	Release_Handle(_Target);
	Release_Handle(_Colour);
	Release_Handle(_Depth);
	Release_Handle(_Snapshot);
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


// Makes the store hold the bytes, sending only the rows that gained some. Another epoch means they started afresh.
static bool Send_Store(ByteStore & store, std::vector<unsigned char> const & bytes, std::uint32_t epoch)
{
	std::size_t const rowbytes = (std::size_t)GPU_LAYER_STORE_WIDTH * store.TexelBytes;
	std::size_t const rows = (bytes.size() + rowbytes - 1) / rowbytes;
	std::size_t const limit = bgfx::getCaps()->limits.maxTextureSize;
	if (rows > limit) {
		return(false);
	}
	if (store.Epoch != epoch) {
		store.Epoch = epoch;
		store.Sent = 0;
	}
	if (!bgfx::isValid(store.Texture) || (int)rows > store.Rows) {
		Release_Handle(store.Texture);
		store.Rows = (int)std::min(std::max({ rows, (std::size_t)store.Rows * 2, (std::size_t)STORE_ROWS }), limit);
		store.Texture = Create_Texture(GPU_LAYER_STORE_WIDTH, store.Rows, store.Format, POINT_CLAMP);
		store.Sent = 0;
		if (!bgfx::isValid(store.Texture)) {
			store.Rows = 0;
			return(false);
		}
		Slow_Draw_Note(SLOW_DRAW_TEXTURE_MADE);
	}
	if (bytes.size() <= store.Sent) {
		return(true);
	}
	std::size_t const first = store.Sent / rowbytes;
	bgfx::Memory const * const memory = bgfx::alloc((uint32_t)((rows - first) * rowbytes));
	std::size_t const size = bytes.size() - first * rowbytes;
	std::memcpy(memory->data, &bytes[first * rowbytes], size);
	std::memset(memory->data + size, 0, memory->size - size);
	Perf_Count(PERF_COUNT_UPLOAD_BYTES, memory->size);
	Perf_Count(PERF_COUNT_UPLOADS);
	bgfx::updateTexture2D(store.Texture, 0, 0, 0, (uint16_t)first, GPU_LAYER_STORE_WIDTH, (uint16_t)(rows - first), memory);
	store.Sent = bytes.size();
	return(true);
}


static bool Send_Stores(GpuLayerState const & state)
{
	_ArenaStore.Sent = 0;
	return(Send_Store(_Store, *state.Store, state.StoreEpoch)
		&& Send_Store(_PictureStore, state.Pictures->Bytes, state.Pictures->Epoch)
		&& Send_Store(_SkipStore, state.Pictures->Skips, state.Pictures->Epoch)
		&& Send_Store(_ArenaStore, *state.Arena, 0));
}


// A quad of the layer as the instance data vs_maplayer.sc reads: the target rectangle, the top left corner in the
// image and in the map area, and what fs_maplayer.sc takes as v_texcoord1 to v_texcoord3.
struct LayerQuad
{
	float Place[4];
	float Corner[4];
	float T1[4];
	float T2[4];
	float T3[4];
};

// A run of quads that one draw call takes, in the view this many after VIEW_MAPLAYER.
struct LayerDraw
{
	uint64_t State;
	int First;
	int Count;
	int View;
};

// Where a view copies the colour target into _Snapshot before its draws.
struct LayerCopy
{
	int View;
	Rect Part;
};

static std::vector<LayerQuad> _Quads;
static std::vector<LayerDraw> _Draws;
static std::vector<LayerCopy> _Copies;
// The last view of the layer that the draws use, as an offset from VIEW_MAPLAYER.
static int _View = 0;

// The translucent blits since the last GPU_LAYER line, and those of them that read the colour under them.
static int _Translucent = 0;
static int _ReadsUnder = 0;


static int Wrapped(int value, int size)
{
	int const rest = value % size;
	return(rest < 0 ? rest + size : rest);
}


// Calls visit for each part of the area's rectangle that lies whole in the targets' ring, with its place in the targets
// and its offset from the rectangle's corner.
template<class Visit>
static void For_Each_Piece(int x, int y, int width, int height, Visit visit)
{
	int const left = Wrapped(x + _OriginX, _Width);
	int const top = Wrapped(y + _OriginY, _Height);
	int const right = std::min(width, _Width - left);
	int const bottom = std::min(height, _Height - top);
	visit(Rect(left, top, right, bottom), 0, 0);
	if (right < width) {
		visit(Rect(0, top, width - right, bottom), right, 0);
	}
	if (bottom < height) {
		visit(Rect(left, 0, right, height - bottom), 0, bottom);
	}
	if (right < width && bottom < height) {
		visit(Rect(0, 0, width - right, height - bottom), right, bottom);
	}
}


// Adds the quad of width by height area pixels at x, y, which shows the image from sx, sy, split where it crosses
// the edges of the targets' ring.
static void Add_Quad(uint64_t state, int x, int y, int width, int height, int sx, int sy, float const * t1, float const * t2, float const * t3)
{
	if (_Draws.empty() || _Draws.back().State != state || _Draws.back().View != _View) {
		_Draws.push_back(LayerDraw{ state, (int)_Quads.size(), 0, _View });
	}
	For_Each_Piece(x, y, width, height, [&](Rect const & piece, int dx, int dy) {
		LayerQuad & quad = _Quads.emplace_back();
		quad.Place[0] = (float)piece.X;
		quad.Place[1] = (float)piece.Y;
		quad.Place[2] = (float)piece.Width;
		quad.Place[3] = (float)piece.Height;
		quad.Corner[0] = (float)(sx + dx);
		quad.Corner[1] = (float)(sy + dy);
		quad.Corner[2] = (float)(x + dx);
		quad.Corner[3] = (float)(y + dy);
		std::memcpy(quad.T1, t1, sizeof(quad.T1));
		std::memcpy(quad.T2, t2, sizeof(quad.T2));
		std::memcpy(quad.T3, t3, sizeof(quad.T3));
		_Draws.back().Count++;
	});
}


static void Add_Far(int x, int y, int width, int height)
{
	static float const none[4] = { 0.0f, 1.0f, 0.0f, -1.0f };
	static float const flat[4] = { 65535.0f, (float)MODE_FAR, 0.0f, 0.0f };
	if (width > 0 && height > 0) {
		Add_Quad(STATE_DEPTH_ONLY, x, y, width, height, 0, 0, none, flat, none);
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


// Has the view that holds op number index copy the colours under it first. first is the number of the first op in the
// view; when an op since then may have changed those colours, the next view starts at index. False means there is no view left.
static bool Read_Under(std::vector<GpuLayerOp> const & ops, std::size_t & first, std::size_t index)
{
	GpuLayerOp const & op = ops[index];
	Rect const place(op.X, op.Y, op.Width, op.Height);
	bool const fresh = std::none_of(ops.begin() + first, ops.begin() + index, [&](GpuLayerOp const & before) {
		bool const moves = before.Kind == GpuLayerOp::SCROLL || before.Kind == GpuLayerOp::RESIZE;
		bool const colours = (before.Kind == GpuLayerOp::TILE && !before.DepthOnly) || before.Kind == GpuLayerOp::BLIT;
		return(moves || (colours && place.Is_Overlapping(Rect(before.X, before.Y, before.Width, before.Height))));
	});
	if (!fresh) {
		if (VIEW_MAPLAYER + _View == VIEW_MAPLAYER_LAST) {
			return(false);
		}
		_View++;
		first = index;
	}
	For_Each_Piece(op.X, op.Y, op.Width, op.Height, [](Rect const & piece, int, int) {
		_Copies.push_back(LayerCopy{ _View, piece });
	});
	return(true);
}


// Turns the record into quads, draws and copies. False means the blits that read the colour under them need more views
// than there are.
static bool Build_Draws(GpuLayerState const & state, GpuMapLayerTables const & tables)
{
	_Quads.clear();
	_Draws.clear();
	_Copies.clear();
	_View = 0;
	static std::vector<GpuMapLayerTables::RowsType> rows;
	rows.clear();
	for (GpuLayerTable const & table : *state.Tables) {
		rows.push_back(tables.Rows(table.Translator, table.Remap));
	}
	auto const set_table = [](GpuLayerOp const & op, float * t1) {
		if (op.Table >= 0) {
			GpuMapLayerTables::RowsType const & placed = rows[op.Table];
			t1[2] = (float)placed.Translator;
			t1[3] = placed.Remap < 0 ? -1.0f : (float)(placed.Remap + AlphaLightingRemapClass::Level_Row(op.Level));
		}
	};
	std::vector<GpuLayerOp> const & ops = *state.Ops;
	std::size_t first = 0;
	for (std::size_t index = 0; index < ops.size(); index++) {
		GpuLayerOp const & op = ops[index];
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
				set_table(op, t1);
				float const t2[4] = { (float)op.Value, (float)(op.DepthOnly ? MODE_FLAT : MODE_TILE), 0.0f, 0.0f };
				static float const t3[4] = { 0.0f, 0.0f, -1.0f, 0.0f };
				uint64_t const blend = op.DepthOnly ? STATE_DEPTH_ONLY : op.Depth ? STATE_COLOUR | BGFX_STATE_WRITE_Z | BGFX_STATE_DEPTH_TEST_LEQUAL : STATE_COLOUR;
				Add_Quad(blend, op.X, op.Y, op.Width, op.Height, op.SourceX, op.SourceY, t1, t2, t3);
				break;
			}
			case GpuLayerOp::BLIT: {
				_Translucent += op.Blend >= GpuLayerOp::LUCENT25;
				if (op.Blend == GpuLayerOp::LUCENT75) {
					_ReadsUnder++;
					if (!Read_Under(ops, first, index)) {
						return(false);
					}
				}
				// The stores outgrow the whole numbers a float holds, so an offset goes as a row and a column.
				float t1[4] = { (float)(op.Image / GPU_LAYER_STORE_WIDTH), (float)op.Pitch, 0.0f, -1.0f };
				set_table(op, t1);
				int const flags = MODE_BLIT + 8 * op.Blend + 64 * op.ImageInArena + 128 * op.ZShapeInArena;
				float const t2[4] = { (float)op.ZFirst, (float)flags, (float)(op.ZFraction + GPU_LAYER_Z_STEP_LIMIT * op.ZNumerator), (float)(op.Image % GPU_LAYER_STORE_WIDTH) };
				float t3[4] = { (float)op.ZDenominator, (float)op.ZWrap, -1.0f, 0.0f };
				if (op.ZShape >= 0) {
					t3[0] = (float)op.ZShapePitch;
					t3[2] = (float)(op.ZShape / GPU_LAYER_STORE_WIDTH);
					t3[3] = (float)(op.ZShape % GPU_LAYER_STORE_WIDTH);
				}
				uint64_t blend = STATE_BLIT;
				if (op.DepthTest) {
					// The blitters draw a pixel whose depth is below the layer's.
					blend |= BGFX_STATE_DEPTH_TEST_LESS | (op.DepthWrite ? BGFX_STATE_WRITE_Z : 0);
				}
				Add_Quad(blend, op.X, op.Y, op.Width, op.Height, 0, 0, t1, t2, t3);
				break;
			}
		}
	}
	return(true);
}


static void Set_Layer_View(bgfx::ViewId view)
{
	float projection[16];
	Backend_Build_Ortho_Projection(projection, _Width, _Height);
	bgfx::setViewFrameBuffer(view, _Target);
	bgfx::setViewRect(view, 0, 0, (uint16_t)_Width, (uint16_t)_Height);
	bgfx::setViewTransform(view, NULL, projection);
	bgfx::setViewMode(view, bgfx::ViewMode::Sequential);
	bgfx::setViewClear(view, BGFX_CLEAR_NONE);
}


static bool Submit_Draws(GpuMapLayerTables const & tables)
{
	if (_Quads.empty()) {
		return(true);
	}
	uint32_t const count = (uint32_t)_Quads.size();
	if (bgfx::getAvailInstanceDataBuffer(count, sizeof(LayerQuad)) < count) {
		return(false);
	}
	if (!_Copies.empty() && !bgfx::isValid(_Snapshot)) {
		_Snapshot = Create_Texture(_Width, _Height, bgfx::TextureFormat::RGBA16, BGFX_TEXTURE_BLIT_DST | POINT_CLAMP);
		if (!bgfx::isValid(_Snapshot)) {
			return(false);
		}
	}
	bgfx::InstanceDataBuffer buffer;
	bgfx::allocInstanceDataBuffer(&buffer, count, sizeof(LayerQuad));
	std::memcpy(buffer.data, _Quads.data(), count * sizeof(LayerQuad));

	for (int view = 0; view <= _View; view++) {
		Set_Layer_View((bgfx::ViewId)(VIEW_MAPLAYER + view));
	}
	// A view's copies run before its draws, so they hold what the views before it drew.
	for (LayerCopy const & copy : _Copies) {
		bgfx::blit((bgfx::ViewId)(VIEW_MAPLAYER + copy.View), _Snapshot, (uint16_t)copy.Part.X, (uint16_t)copy.Part.Y, _Colour, (uint16_t)copy.Part.X, (uint16_t)copy.Part.Y, (uint16_t)copy.Part.Width, (uint16_t)copy.Part.Height);
	}
	for (LayerDraw const & draw : _Draws) {
		tables.Bind();
		bgfx::setTexture(0, _TilesSampler, _Store.Texture);
		bgfx::setTexture(7, _ArenaSampler, _ArenaStore.Texture);
		bgfx::setTexture(10, _PictureSampler, _PictureStore.Texture);
		bgfx::setTexture(11, _SkipSampler, _SkipStore.Texture);
		if (draw.State == (STATE_COLOUR | STATE_DEPTH_ONLY)) {
			bgfx::setTexture(8, _LayerSampler, _OldColour);
			bgfx::setTexture(9, _LayerDepthSampler, _OldDepth);
		} else if (bgfx::isValid(_Snapshot)) {
			bgfx::setTexture(8, _LayerSampler, _Snapshot);
		}
		bgfx::setVertexBuffer(0, _Corners);
		bgfx::setInstanceDataBuffer(&buffer, (uint32_t)draw.First, (uint32_t)draw.Count);
		bgfx::setState(draw.State);
		bgfx::submit((bgfx::ViewId)(VIEW_MAPLAYER + draw.View), _Program);
	}
	Perf_Count(PERF_COUNT_GPU_LAYER_QUADS, count);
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
	for (GpuLayerTable const & table : *state.Tables) {
		visit(table.Translator, table.Remap);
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
	if (!Build_Draws(state, tables) || !Send_Stores(state) || !Submit_Draws(tables)) {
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


bool GpuMapLayer_Held(int width, int height, GpuMapLayerSource & source)
{
	if (!_Complete || width != _Width || height != _Height) {
		return(false);
	}
	source = GpuMapLayerSource{ _Colour.idx, _Depth.idx, _OriginX, _OriginY };
	return(true);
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
		DebugString("GPU_LAYER frame %d: %dx%d, colour differing 0, depth differing 0, translucent blits %d, of them reading back %d\n", _ExpectedFrame, _ExpectedPart.Width, _ExpectedPart.Height, _Translucent, _ReadsUnder);
		_Translucent = 0;
		_ReadsUnder = 0;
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
	for (ByteStore * store : { &_Store, &_PictureStore, &_SkipStore, &_ArenaStore }) {
		Release_Handle(store->Texture);
		store->Rows = 0;
		store->Sent = 0;
	}
	Release_Handle(_Corners);
	Release_Handle(_ReadTarget);
	Release_Handle(_ReadColour);
	Release_Handle(_Readback);
	_ReadWidth = 0;
	_ReadHeight = 0;
	_ReadPending = false;
	Release_Handle(_Program);
	Release_Handle(_ReadProgram);
	for (bgfx::UniformHandle * uniform : { &_TilesSampler, &_LayerSampler, &_LayerDepthSampler, &_LayerUniform, &_ArenaSampler, &_PictureSampler, &_SkipSampler }) {
		Release_Handle(*uniform);
	}
	_Started = false;
	_Failed = false;
}
