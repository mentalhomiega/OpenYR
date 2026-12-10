/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "gpumapvoxel.h"

#include "bgfxbackend.h"
#include "dbgprint.h"
#include "gpudraw.h"
#include "gpuvoxel.h"
#include "convert.h"
#include "emissive.h"
#include "fnv.h"
#include "perfstat.h"
#include "unittype.h"
#include "voxlib.h"

#include <algorithm>
#include <cmath>
#include <bgfx/embedded_shader.h>
#include "bgfxviews.hh"
#include <cfloat>
#include <cstring>
#include <iterator>
#include <unordered_map>
#include <utility>

#include "shaders/mapdraw/fs_voxelscene.bin.h"
#include "shaders/mapdraw/vs_voxelface.bin.h"
#include "shaders/mapdraw/vs_voxelscene.bin.h"


static const bgfx::EmbeddedShader _Shaders[] = {
	BGFX_EMBEDDED_SHADER_D3D11(vs_voxelscene),
	BGFX_EMBEDDED_SHADER_D3D11(vs_voxelface),
	BGFX_EMBEDDED_SHADER_D3D11(fs_voxelscene),
	BGFX_EMBEDDED_SHADER_END()
};

// The model texture holds two RGBA8 texels a voxel; voxelwalk.sh uses the same width.
static int const MODEL_WIDTH = 2048;
static int const MODEL_ROWS = 8192;
static int const VOXELS_PER_ROW = MODEL_WIDTH / 2;

// The face texture holds one RG32U texel a face; vs_voxelface.sc uses the same width.
static int const FACE_WIDTH = 2048;
static int const FACE_ROWS = 2048;

// At scale 1 a voxel is a horizontal line one or two pixels long. At a scale above 1 it is the outline of its
// cube, one triangle strip, with the first and last vertices doubled so the strips of successive voxels join,
// or, for a layer in the face texture, two triangles for each face turned toward the viewer.
static int const VERTICES_PER_LINE = 2;
static int const VERTICES_PER_CUBE = 8;
static int const VERTICES_PER_FACE = 6;

// One draw holds the walks of up to BATCH_LAYERS layers, each with VOX_ROWS rows of u_vox, DEPTH_ROWS of u_vdepth and
// BLIT_ROWS of u_vblit; vs_voxelscene.sc and fs_voxelscene.sc use the same numbers.
static int const BATCH_LAYERS = 64;
static int const VOX_ROWS = 4;
static int const DEPTH_ROWS = 4;
static int const BLIT_ROWS = 4;
// The shader finds a vertex's layer by comparing floats, which hold a whole number exactly up to 2^24.
static uint32_t const BATCH_VERTICES = 1u << 24;

static bool _Ready = false;
static bool _Failed = false;
static bool _UnfitLogged = false;
static bgfx::UniformHandle _VoxelUniform = BGFX_INVALID_HANDLE;
static bgfx::UniformHandle _ModelSampler = BGFX_INVALID_HANDLE;
static bgfx::UniformHandle _PaletteSampler = BGFX_INVALID_HANDLE;
static bgfx::TextureHandle _Model = BGFX_INVALID_HANDLE;
static bgfx::TextureHandle _Palette = BGFX_INVALID_HANDLE;

// The program that draws a layer's walk into the map pass, which reads the model and palette textures at these stages.
static bgfx::ProgramHandle _DirectProgram = BGFX_INVALID_HANDLE;
static bgfx::UniformHandle _DepthUniform = BGFX_INVALID_HANDLE;
static bgfx::UniformHandle _BlitUniform = BGFX_INVALID_HANDLE;
static uint8_t const DIRECT_MODEL_STAGE = 11;
static uint8_t const DIRECT_PALETTE_STAGE = 12;
static bool _SharedDepth = true;
static bool _CloakRipple = false;
static bool _CullHidden = true;
static bool _VisibleSets = true;

// The program that draws a layer's faces, valid only with the face texture, which it reads at the model's stage.
static bgfx::ProgramHandle _FaceProgram = BGFX_INVALID_HANDLE;
static bgfx::UniformHandle _FaceUniform = BGFX_INVALID_HANDLE;
static bgfx::UniformHandle _FaceSampler = BGFX_INVALID_HANDLE;
static bgfx::TextureHandle _FaceStore = BGFX_INVALID_HANDLE;

// The palette table the palette texture holds, kept to upload it again only when the game changes it.
static unsigned char _PaletteCopy[MAX_PALETTE_LOOKUP_ENTRIES * VOXEL_PALETTE_SIZE];
static unsigned char _TranslatorCopy[VOXEL_PALETTE_SIZE];
static bool _PaletteUploaded = false;
// The colours that keep an index other than 0 through every lighting row and the scratch translation.
// fs_voxelscene.sc draws nothing for index 0, so only a voxel of such a colour hides the voxel behind it
// (Gpu_Voxel_Cull_Hidden).
static bool _ColourDraws[VOXEL_PALETTE_SIZE];

// The palette texture holds the lighting rows and an identity row, then the same rows through the scratch
// surface's translation: PALETTE_BLOCK rows each.
static int const PALETTE_BLOCK = MAX_PALETTE_LOOKUP_ENTRIES + 1;

// The rows after the palette's hold lighting tables, a lighting row for each normal: first the table of a shadow or
// unlit layer, whose every entry is the identity row, then the tables of the pieces drawn lately.
static int const PALETTE_ROWS = 4096;
static int const IDENTITY_LIGHT_ROW = PALETTE_BLOCK * 2;
static int const LIGHT_FIRST = IDENTITY_LIGHT_ROW + 1;
static int const LIGHT_ROWS = PALETTE_ROWS - LIGHT_FIRST;

// The tables in the palette texture's rows from LIGHT_FIRST, in row order, and the rows that hold a table of each hash.
static std::vector<unsigned char> _Lights;
static std::unordered_multimap<std::uint64_t, int> _LightIndex;
// Counts the emptyings of the lighting rows, as _StoreEpoch does for the model texture.
static int _LightEpoch = 0;

// The place of a layer's voxels in the model texture, counted in voxels from its start.
struct ModelSlot
{
	int First;
	int Count;
};

static std::unordered_map<std::uint64_t, ModelSlot> _Models;
static int _ModelNext = 0;
static int const MODEL_VOXELS = VOXELS_PER_ROW * MODEL_ROWS;

// A layer's walk under one projection, cut down to the voxels that can show (Gpu_Voxel_Visible), in the model
// texture. A layer that stands still is drawn from it, which shows the same pixels as its whole walk.
struct VisibleSet
{
	// What the set was made for; a different layer or projection under the same hash makes it again.
	std::uint64_t Layer = 0;
	Vector3i16 Projection[4] = {};
	float Step[3] = { 0.0f, 0.0f, 0.0f };
	ModelSlot Slot = { 0, 0 };
	bool Made = false;
	// The pass that asked for it last, and how many passes have asked for it.
	int LastPass = -1;
	int Passes = 0;
};

static std::unordered_map<std::uint64_t, VisibleSet> _Visible;
static int _VisiblePass = 0;
// Counts the times sets were forgotten, so a set found in an earlier pass can be told from one that is gone.
static int _VisibleEpoch = 0;
static GpuVoxelDrawCount _DrawCount;
// Set when a set did not fit the model texture, which the next pass then empties, at most once in
// VISIBLE_KEEP_PASSES passes, so that sets no layer uses any more make room.
static bool _VisibleFull = false;
static int _VisibleEmptied = 0;

// A set is made once its layer has had its projection in this many passes, so a layer that turns a little in every
// pass makes none, and one whose animation comes back to the same projections makes one for each.
static int const VISIBLE_SETTLE_PASSES = 3;
// The voxels a pass may walk to make sets, which bounds the time a pass spends on them.
static int const VISIBLE_PASS_BUDGET = 100000;
// Past this many sets, those no pass asked for in the last VISIBLE_KEEP_PASSES are forgotten.
static std::size_t const VISIBLE_SETS = 8192;
static int const VISIBLE_KEEP_PASSES = 600;

// The voxel count of every layer walked so far. A pass whose layers are all measured and cannot fit the model
// texture is refused from these counts, without walking a layer.
static std::unordered_map<std::uint64_t, int> _ModelSizes;

// The passes refused so far, for the log line that says which store was too small.
static int _Refusals = 0;


// Counts the emptyings of the model texture, so a place in it kept from an earlier pass can be told from a stale one.
static int _StoreEpoch = 0;

// The walks that visible sets were made from, by model key. A layer that turns gets a set for each projection it
// rests at, and each is cut from the same walk. The walks are forgotten with the model texture's contents, since the
// colours that draw decide a culled walk, and when they hold more than WALKS_KEPT voxels.
static std::unordered_map<std::uint64_t, std::vector<GpuVoxelInstance>> _Walks;
static std::size_t _WalkVoxels = 0;
static std::size_t const WALKS_KEPT = 4 << 20;

// Forgets every walk and visible set in the model texture, so the next pass loads its layers again.
static void Empty_Model_Store(void)
{
	_Walks.clear();
	_WalkVoxels = 0;
	_Models.clear();
	_Visible.clear();
	_ModelNext = 0;
	_StoreEpoch++;
	_VisibleEpoch++;
}

// The place of a layer's faces in the face texture: its first face, and where each direction's faces start after it.
struct FaceSlot
{
	int First;
	int Start[GPU_VOXEL_DIRECTIONS + 1];
};

static std::unordered_map<std::uint64_t, FaceSlot> _Faces;
static int _FaceNext = 0;


static bool Start(void)
{
	if (_Ready || _Failed) {
		return(_Ready);
	}
	_Failed = true;
	if (bgfx::getRendererType() != bgfx::RendererType::Direct3D11 || !(bgfx::getCaps()->supported & BGFX_CAPS_VERTEX_ID)) {
		return(false);
	}
	_DirectProgram = Create_Embedded_Program(_Shaders, "vs_voxelscene", _Shaders, "fs_voxelscene");
	if (!bgfx::isValid(_DirectProgram)) {
		DebugString("GPU_VOXEL unavailable: the voxel program did not build\n");
		return(false);
	}
	uint64_t const face_flags = BGFX_SAMPLER_POINT | BGFX_SAMPLER_UVW_CLAMP;
	if (bgfx::isTextureValid(0, false, 1, bgfx::TextureFormat::RG32U, face_flags)) {
		_FaceStore = bgfx::createTexture2D(FACE_WIDTH, FACE_ROWS, false, 1, bgfx::TextureFormat::RG32U, face_flags);
		_FaceProgram = Create_Embedded_Program(_Shaders, "vs_voxelface", _Shaders, "fs_voxelscene");
	}
	if (!bgfx::isValid(_FaceStore) || !bgfx::isValid(_FaceProgram)) {
		Release_Handle(_FaceProgram);
		DebugString("GPU_VOXEL: no face store, so layers draw as cube outlines at every scale\n");
	}
	_FaceUniform = bgfx::createUniform("u_vface", bgfx::UniformType::Vec4, 2);
	_FaceSampler = bgfx::createUniform("s_vface", bgfx::UniformType::Sampler);
	_DepthUniform = bgfx::createUniform("u_vdepth", bgfx::UniformType::Vec4, DEPTH_ROWS * BATCH_LAYERS);
	_BlitUniform = bgfx::createUniform("u_vblit", bgfx::UniformType::Vec4, BLIT_ROWS * BATCH_LAYERS);
	_VoxelUniform = bgfx::createUniform("u_vox", bgfx::UniformType::Vec4, VOX_ROWS * BATCH_LAYERS);
	_ModelSampler = bgfx::createUniform("s_vmodel", bgfx::UniformType::Sampler);
	_PaletteSampler = bgfx::createUniform("s_vpal", bgfx::UniformType::Sampler);
	_Model = bgfx::createTexture2D(MODEL_WIDTH, MODEL_ROWS, false, 1, bgfx::TextureFormat::RGBA8, BGFX_SAMPLER_POINT | BGFX_SAMPLER_UVW_CLAMP);
	_Palette = bgfx::createTexture2D(VOXEL_PALETTE_SIZE, PALETTE_ROWS, false, 1, bgfx::TextureFormat::R8, BGFX_SAMPLER_POINT | BGFX_SAMPLER_UVW_CLAMP);
	if (!bgfx::isValid(_Model) || !bgfx::isValid(_Palette)) {
		GpuVoxel_Shutdown();
		_Failed = true;
		DebugString("GPU_VOXEL unavailable: the model or palette texture could not be made\n");
		return(false);
	}
	bgfx::Memory const * identity = bgfx::alloc(VOXEL_PALETTE_SIZE);
	std::memset(identity->data, MAX_PALETTE_LOOKUP_ENTRIES, identity->size);
	bgfx::updateTexture2D(_Palette, 0, 0, 0, IDENTITY_LIGHT_ROW, VOXEL_PALETTE_SIZE, 1, identity);
	_Failed = false;
	_Ready = true;
	return(true);
}


// The orientation a shadow's walk is stored under, which no object's orientation uses.
static int const SHADOW_WALK = 0xFF;

// Added to the orientation an object's walk is stored under when the walk is without its hidden voxels.
static int const CULLED_WALK = 0x10;

static std::uint64_t Model_Key(unsigned serial, int layer, int info, int orientation)
{
	return(((std::uint64_t)serial << 32) | ((std::uint64_t)(unsigned short)layer << 16) | ((std::uint64_t)(unsigned char)info << 8) | (unsigned char)orientation);
}


static int Rows_For(std::size_t items, int per_row)
{
	return((int)((items + per_row - 1) / per_row));
}


// Writes voxels into the model texture from the place first, counted in voxels: the rest of a started row, then
// whole rows, then the start of a last row.
static void Upload_Voxels(int first, std::vector<GpuVoxelInstance> const & voxels)
{
	std::size_t done = 0;
	while (done < voxels.size()) {
		int const column = (first + (int)done) % VOXELS_PER_ROW;
		int const row = (first + (int)done) / VOXELS_PER_ROW;
		std::size_t const left = voxels.size() - done;
		int rows = 1;
		std::size_t run = std::min<std::size_t>(left, (std::size_t)(VOXELS_PER_ROW - column));
		if (column == 0 && left >= (std::size_t)VOXELS_PER_ROW) {
			rows = (int)(left / VOXELS_PER_ROW);
			run = (std::size_t)rows * VOXELS_PER_ROW;
		}
		bgfx::Memory const * memory = bgfx::alloc((uint32_t)run * 8);
		std::memset(memory->data, 0, memory->size);
		for (std::size_t i = 0; i < run; i++) {
			GpuVoxelInstance const & voxel = voxels[done + i];
			unsigned char * texel = memory->data + i * 8;
			texel[0] = voxel.I;
			texel[1] = voxel.J;
			texel[2] = voxel.K;
			texel[3] = voxel.Colour;
			texel[4] = voxel.Normal;
		}
		int const width = run >= (std::size_t)VOXELS_PER_ROW ? MODEL_WIDTH : (int)run * 2;
		bgfx::updateTexture2D(_Model, 0, 0, (uint16_t)(column * 2), (uint16_t)row, (uint16_t)width, (uint16_t)rows, memory);
		done += run;
	}
}


// Writes a layer's voxels into the model texture right after the ones already there, so a small layer takes only
// its own voxels and not a whole row.
static void Upload_Model(std::uint64_t key, std::vector<GpuVoxelInstance> const & voxels)
{

	_Models[key] = ModelSlot{ _ModelNext, (int)voxels.size() };
	Upload_Voxels(_ModelNext, voxels);
	_ModelNext += (int)voxels.size();
}


static void Upload_Faces(std::uint64_t key, GpuVoxelFaceList const & list)
{
	FaceSlot slot;
	slot.First = _FaceNext;
	std::copy(std::begin(list.First), std::end(list.First), slot.Start);
	_Faces[key] = slot;
	int const rows = Rows_For(list.Faces.size(), FACE_WIDTH);
	if (rows == 0) {
		return;
	}
	bgfx::Memory const * memory = bgfx::alloc((uint32_t)rows * FACE_WIDTH * 8);
	std::memset(memory->data, 0, memory->size);
	for (std::size_t i = 0; i < list.Faces.size(); i++) {
		GpuVoxelFace const & face = list.Faces[i];
		// The bytes of the texel's two 32-bit channels, lowest first.
		unsigned char * texel = memory->data + i * 8;
		texel[0] = face.X;
		texel[1] = face.Y;
		texel[2] = face.Z;
		texel[3] = face.Direction;
		texel[4] = face.Colour;
		texel[5] = face.Normal;
	}
	bgfx::updateTexture2D(_FaceStore, 0, 0, 0, (uint16_t)(slot.First / FACE_WIDTH), (uint16_t)FACE_WIDTH, (uint16_t)rows, memory);
	_FaceNext = slot.First + rows * FACE_WIDTH;
}


// The scratch surface's translation from a voxel palette index to the index a composite keeps; the identity
// before the scratch drawer exists.
static void Read_Translator(unsigned char (&translator)[VOXEL_PALETTE_SIZE])
{
	unsigned char const * table = EightBitDrawer != NULL ? (unsigned char const *)EightBitDrawer->Get_Translate_Table() : NULL;
	for (int i = 0; i < VOXEL_PALETTE_SIZE; i++) {
		translator[i] = table != NULL ? table[i] : (unsigned char)i;
	}
}


static void Upload_Palette(void)
{
	unsigned char translator[VOXEL_PALETTE_SIZE];
	Read_Translator(translator);
	if (_PaletteUploaded && std::memcmp(_PaletteCopy, VoxelPaletteTranslateTable, sizeof(_PaletteCopy)) == 0 && std::memcmp(_TranslatorCopy, translator, sizeof(translator)) == 0) {
		return;
	}
	std::memcpy(_PaletteCopy, VoxelPaletteTranslateTable, sizeof(_PaletteCopy));
	std::memcpy(_TranslatorCopy, translator, sizeof(translator));
	bgfx::Memory const * memory = bgfx::alloc(VOXEL_PALETTE_SIZE * PALETTE_BLOCK * 2);
	bool draws[VOXEL_PALETTE_SIZE];
	std::fill(std::begin(draws), std::end(draws), true);
	for (int block = 0; block < 2; block++) {
		for (int row = 0; row < PALETTE_BLOCK; row++) {
			unsigned char * out = memory->data + (block * PALETTE_BLOCK + row) * VOXEL_PALETTE_SIZE;
			for (int colour = 0; colour < VOXEL_PALETTE_SIZE; colour++) {
				int const index = row < MAX_PALETTE_LOOKUP_ENTRIES ? _PaletteCopy[row * VOXEL_PALETTE_SIZE + colour] : colour;
				out[colour] = block == 0 ? (unsigned char)index : _TranslatorCopy[index];
				draws[colour] = draws[colour] && out[colour] != 0;
			}
		}
	}
	if (!std::equal(std::begin(draws), std::end(draws), std::begin(_ColourDraws))) {
		// The culled walks in the model store were made for the colours that drew before.
		std::copy(std::begin(draws), std::end(draws), std::begin(_ColourDraws));
		Empty_Model_Store();
		_ModelSizes.clear();
	}
	bgfx::updateTexture2D(_Palette, 0, 0, 0, 0, VOXEL_PALETTE_SIZE, PALETTE_BLOCK * 2, memory);
	_PaletteUploaded = true;
}


struct PreparedLayers;

// One layer of a part as the shader draws it.
struct LayerDraw
{
	VoxelDrawSetup Setup;
	std::uint64_t Key;
	bool Lit;
	bool Reversed;
	bool Shadow;
	// The layer draws its walk without the hidden voxels (Gpu_Voxel_Cull_Hidden), stored under a key of its own.
	bool Culled = false;
	// The index of the layer's piece in its part.
	int Piece;
	// The palette texture row that holds the layer's lighting table.
	int LightRow = IDENTITY_LIGHT_ROW;
	// The voxels the layer draws: its walk in the model store, or its visible set when FromSet is set.
	ModelSlot Slot = { 0, 0 };
	bool FromSet = false;
	// The prepared layer of an object, NULL for a shadow, and its place in the part's depth.
	VoxelRenderStruct const * Object = NULL;
	GpuVoxelLayerDepth Depth;
	// The layer's copy in the layers kept for its prepared object. In that copy, Slot is the layer's walk in the model
	// store while SlotEpoch is _StoreEpoch, and Set the place of its visible set while SetEpoch is _VisibleEpoch.
	PreparedLayers * Kept = NULL;
	int KeptIndex = 0;
	int SlotEpoch = -1;
	VisibleSet * Set = NULL;
	int SetEpoch = -1;
};

// The layers of one prepared object, kept from pass to pass with what a pass would otherwise work out again for each
// part that shows the object: the layers' setups, the lighting row of the object's table and the layers' places in the
// model store. A prepared object never changes, and objects that look the same share one.
struct PreparedLayers
{
	// Holding the object keeps its address from naming another one.
	GpuVoxelPreparedRef Prepared;
	std::vector<LayerDraw> Layers;
	// What the layers were made under: the scale, the cull and depth settings and the drawers' switches.
	int Scale = 0;
	int Settings = -1;
	bool Lighting = false;
	bool ZBuffer = false;
	// The palette texture row of the object's lighting table while LightEpoch is _LightEpoch.
	int LightRow = IDENTITY_LIGHT_ROW;
	int LightEpoch = -1;
	// The pass that asked for the layers last.
	int LastPass = 0;
};

static std::unordered_map<GpuVoxelPrepared const *, PreparedLayers> _Prepared;
// Counts the changes of the settings that decide a layer's key.
static int _LayerSettings = 0;
// Past this many prepared objects, those no pass asked for in the last PREPARED_KEEP_PASSES are forgotten. An object
// that turns is prepared anew for every pass, so the unused ones do not wait as long as visible sets do.
static std::size_t const PREPARED_KEPT = 2048;
static int const PREPARED_KEEP_PASSES = 8;

// The layers of each part of the pass GpuVoxel_Submit took last, in the list's order; empty for a part no blit shows.
static std::vector<std::vector<LayerDraw>> _DirectLayers;

static ModelSlot const * Find_Slot(std::uint64_t key)
{
	auto const found = _Models.find(key);
	return(found != _Models.end() ? &found->second : NULL);
}


// The layer's walk in the model store, or NULL while the store lacks it. The store is searched once for each of its
// emptyings; after that the kept layer answers.
static ModelSlot const * Walk_Slot(LayerDraw const & layer)
{
	LayerDraw & kept = layer.Kept->Layers[layer.KeptIndex];
	if (kept.SlotEpoch != _StoreEpoch) {
		ModelSlot const * const slot = Find_Slot(layer.Key);
		if (slot == NULL) {
			return(NULL);
		}
		kept.Slot = *slot;
		kept.SlotEpoch = _StoreEpoch;
	}
	return(&kept.Slot);
}


static void Walk_Layer(LayerDraw const & layer, std::vector<GpuVoxelInstance> & voxels)
{
	if (layer.Shadow) {
		Gpu_Voxel_Walk_Shadow(layer.Setup.Arg, voxels);
	} else {
		Gpu_Voxel_Walk(layer.Setup.Arg, layer.Reversed, layer.Lit, voxels);
		if (layer.Culled) {
			VoxelFuncArgumentStruct const & arg = layer.Setup.Arg;
			int const sizes[3] = { arg.XSize, arg.YSize, arg.ZSize };
			Gpu_Voxel_Cull_Hidden(voxels, sizes, _ColourDraws);
		}
	}
}


// The layer's walk, kept from the first time a visible set asked for it.
static std::vector<GpuVoxelInstance> const & Kept_Walk(LayerDraw const & layer)
{
	auto found = _Walks.find(layer.Key);
	if (found == _Walks.end()) {
		if (_WalkVoxels > WALKS_KEPT) {
			_Walks.clear();
			_WalkVoxels = 0;
		}
		found = _Walks.emplace(layer.Key, std::vector<GpuVoxelInstance>()).first;
		Walk_Layer(layer, found->second);
		found->second.shrink_to_fit();
		_WalkVoxels += found->second.size();
	}
	return(found->second);
}


// Says, for the first refused pass and then one in 600, which store was too small and by how much.
static void Log_Refusal(char const * store, long long needed, long long capacity)
{
	if (_Refusals++ % 600 == 0) {
		DebugString("GPU_VOXEL: the pass needs %lld %s and the store holds %lld, so the software draws it (%d passes refused)\n", needed, store, capacity, _Refusals);
	}
}


// Makes the model texture hold the layers, walking the ones it lacks. A layer set that does not fit what
// is left empties the texture first, and one that does not fit an empty texture is refused. A layer is walked to
// measure it only once, so a pass that is refused again and again costs no walk.
static bool Load_Models(std::vector<std::vector<LayerDraw>> const & parts)
{
	std::unordered_map<std::uint64_t, std::vector<GpuVoxelInstance>> walked;
	for (int attempt = 0; attempt < 2; attempt++) {
		std::unordered_map<std::uint64_t, LayerDraw const *> missing;
		long long needed = 0;
		for (std::vector<LayerDraw> const & part : parts) {
			for (LayerDraw const & layer : part) {
				if (Walk_Slot(layer) != NULL || !missing.emplace(layer.Key, &layer).second) {
					continue;
				}
				auto size = _ModelSizes.find(layer.Key);
				if (size == _ModelSizes.end()) {
					std::vector<GpuVoxelInstance> & voxels = walked[layer.Key];
					Walk_Layer(layer, voxels);
					size = _ModelSizes.emplace(layer.Key, (int)voxels.size()).first;
				}
				needed += size->second;
			}
		}
		if (_ModelNext + needed <= MODEL_VOXELS) {
			for (auto const & layer : missing) {
				auto found = walked.find(layer.first);
				if (found == walked.end()) {
					found = walked.emplace(layer.first, std::vector<GpuVoxelInstance>()).first;
					Walk_Layer(*layer.second, found->second);
				}
				Upload_Model(layer.first, found->second);
			}
			return(true);
		}
		if (attempt == 1 || _Models.empty()) {
			Log_Refusal("voxels", needed, MODEL_VOXELS);
			return(false);
		}
		Empty_Model_Store();
	}
	return(false);
}


// True when a part's object layers draw as faces at this scale; otherwise they draw as the model store's walk.
static bool Faces_Wanted(int scale)
{
	return(scale > 1 && _SharedDepth && bgfx::isValid(_FaceProgram));
}


// A layer's faces are the same in every orientation, so the face texture keeps one list for all of them.
static std::uint64_t Face_Key(LayerDraw const & layer)
{
	return(Model_Key(layer.Object->VoxLib->Get_Serial(), layer.Object->Layer, layer.Object->Info, layer.Lit ? 1 : 0));
}


// The layer's place in the face texture, or NULL when it draws as its walk.
static FaceSlot const * Find_Faces(LayerDraw const & layer, int scale)
{
	if (layer.Shadow || !Faces_Wanted(scale)) {
		return(NULL);
	}
	auto const found = _Faces.find(Face_Key(layer));
	return(found != _Faces.end() ? &found->second : NULL);
}


// Makes the face texture hold the object layers of the parts, listing the faces of the ones it lacks. A pass that does
// not fit what is left empties the texture first; one that does not fit an empty texture leaves it empty, and
// Find_Faces then finds none of its layers.
static void Load_Faces(std::vector<std::vector<LayerDraw>> const & parts)
{
	for (int attempt = 0; attempt < 2; attempt++) {
		std::unordered_map<std::uint64_t, GpuVoxelFaceList> fresh;
		int rows = 0;
		for (std::vector<LayerDraw> const & part : parts) {
			for (LayerDraw const & layer : part) {
				if (layer.Shadow) {
					continue;
				}
				std::uint64_t const key = Face_Key(layer);
				if (_Faces.find(key) == _Faces.end() && fresh.find(key) == fresh.end()) {
					GpuVoxelFaceList & list = fresh[key];
					Gpu_Voxel_Faces(layer.Setup.Arg, layer.Lit, list);
					rows += Rows_For(list.Faces.size(), FACE_WIDTH);
				}
			}
		}
		if (_FaceNext / FACE_WIDTH + rows <= FACE_ROWS) {
			for (auto const & faces : fresh) {
				Upload_Faces(faces.first, faces.second);
			}
			return;
		}
		_Faces.clear();
		_FaceNext = 0;
	}
}


void GpuVoxel_Set_Shared_Depth(bool shared)
{
	_LayerSettings += shared != _SharedDepth ? 1 : 0;
	_SharedDepth = shared;
}


void GpuVoxel_Set_Cloak_Ripple(bool ripple)
{
	_CloakRipple = ripple;
}


void GpuVoxel_Set_Cull_Hidden(bool cull)
{
	_LayerSettings += cull != _CullHidden ? 1 : 0;
	_CullHidden = cull;
}


void GpuVoxel_Set_Visible_Sets(bool visible)
{
	_VisibleSets = visible;
}


bool GpuVoxel_Cloak_Ripple(void)
{
	return(_CloakRipple);
}


static bool Objects_Only(GpuVoxelPart const & part)
{
	return(std::all_of(part.Pieces.begin(), part.Pieces.end(), [](GpuVoxelPiece const & piece) { return(piece.Prepared->Scene.Shadows.empty()); }));
}


static bool Shadows_Only(GpuVoxelPart const & part)
{
	return(!part.Scratch && part.Pieces.size() == 1 && part.Pieces[0].Prepared->Scene.Objects.empty());
}


bool GpuVoxel_Fits(GpuDrawList const & list)
{
	if (list.Voxels.empty()) {
		return(true);
	}
	if (!Start()) {
		return(false);
	}
	for (GpuBlit const & blit : list.Blits) {
		if (blit.Voxel < 0 || list.Voxels[blit.Voxel].Pieces.empty()) {
			continue;
		}
		GpuVoxelPart const & part = list.Voxels[blit.Voxel];
		GpuBlitClass const shown = blit.Class();
		if ((shown == GPU_BLIT_IMAGE && Objects_Only(part)) || (shown == GPU_BLIT_SHADOW && Shadows_Only(part))) {
			continue;
		}
		if (!_UnfitLogged) {
			_UnfitLogged = true;
			DebugString("GPU_VOXEL: a voxel part is shown in a way the GPU does not draw, so the software draws the pass\n");
		}
		return(false);
	}
	_UnfitLogged = false;
	return(true);
}


// Adds bytes to a hash eight at a time, because every part of a pass hashes a 256-byte lighting table.
static std::uint64_t Hash_Words(std::uint64_t hash, void const * data, std::size_t length)
{
	unsigned char const * bytes = static_cast<unsigned char const *>(data);
	for (; length >= sizeof(std::uint64_t); bytes += sizeof(std::uint64_t), length -= sizeof(std::uint64_t)) {
		std::uint64_t word;
		std::memcpy(&word, bytes, sizeof(word));
		hash = (hash ^ word) * FNV64_PRIME;
		hash ^= hash >> 32;
	}
	return(Fnv64_Add_Bytes(hash, bytes, length));
}


static int Find_Light(std::uint64_t hash, unsigned char const * table)
{
	auto const range = _LightIndex.equal_range(hash);
	for (auto found = range.first; found != range.second; ++found) {
		if (std::memcmp(&_Lights[(std::size_t)found->second * VOXEL_PALETTE_SIZE], table, VOXEL_PALETTE_SIZE) == 0) {
			return(found->second);
		}
	}
	return(-1);
}


// Gives each lit object layer the palette texture row of its piece's lighting table, adding the tables the texture
// lacks. Tables that do not fit the rows left empty the rows first; false when they do not fit empty rows either,
// which leaves the rows empty.
static bool Load_Lights(GpuDrawList const & list, std::vector<std::vector<LayerDraw>> & parts)
{
	for (int attempt = 0; attempt < 2; attempt++) {
		int const kept = (int)(_Lights.size() / VOXEL_PALETTE_SIZE);
		bool fits = true;
		for (std::size_t i = 0; i < parts.size() && fits; i++) {
			for (LayerDraw & layer : parts[i]) {
				if (layer.Shadow || !layer.Lit) {
					continue;
				}
				PreparedLayers & prepared = *layer.Kept;
				if (prepared.LightEpoch != _LightEpoch) {
					unsigned char const * table = prepared.Prepared->Lighting;
					std::uint64_t const hash = Hash_Words(FNV64_BASIS, table, VOXEL_PALETTE_SIZE);
					int index = Find_Light(hash, table);
					if (index < 0) {
						index = (int)(_Lights.size() / VOXEL_PALETTE_SIZE);
						if (index == LIGHT_ROWS) {
							fits = false;
							break;
						}
						_Lights.insert(_Lights.end(), table, table + VOXEL_PALETTE_SIZE);
						_LightIndex.emplace(hash, index);
					}
					prepared.LightRow = LIGHT_FIRST + index;
					prepared.LightEpoch = _LightEpoch;
				}
				layer.LightRow = prepared.LightRow;
			}
		}
		if (fits) {
			int const added = (int)(_Lights.size() / VOXEL_PALETTE_SIZE) - kept;
			if (added > 0) {
				bgfx::updateTexture2D(_Palette, 0, 0, 0, (uint16_t)(LIGHT_FIRST + kept), VOXEL_PALETTE_SIZE, (uint16_t)added, bgfx::copy(&_Lights[(std::size_t)kept * VOXEL_PALETTE_SIZE], (uint32_t)added * VOXEL_PALETTE_SIZE));
			}
			return(true);
		}
		_Lights.clear();
		_LightIndex.clear();
		_LightEpoch++;
		if (kept == 0) {
			break;
		}
	}
	Log_Refusal("lighting tables", (long long)LIGHT_ROWS + 1, LIGHT_ROWS);
	return(false);
}


// The drawer's projection matters through its I and J fields only; K is never written on the GPU path.
static bool Same_Projection(Vector3i16 const (&a)[4], Vector3i16 const (&b)[4])
{
	for (int row = 0; row < 4; row++) {
		if (a[row].I != b[row].I || a[row].J != b[row].J) {
			return(false);
		}
	}
	return(true);
}


static std::uint64_t Hash_Projection(std::uint64_t hash, Vector3i16 const (&projection)[4])
{
	unsigned short words[8];
	for (int row = 0; row < 4; row++) {
		words[row * 2] = projection[row].I;
		words[row * 2 + 1] = projection[row].J;
	}
	return(Hash_Words(hash, words, sizeof(words)));
}


// One answer of Gpu_Voxel_Cull_Holds, kept because most layers of a pass ask with a projection asked before.
struct CullAnswer
{
	Vector3i16 Projection[4];
	int Sizes[3];
	bool Lit;
	bool Known = false;
	bool Holds;
};

static CullAnswer _CullAnswers[1024];


// True when the object layer may be drawn without its hidden voxels and show the same picture: at scale 1, where a
// voxel is a line, under a projection that puts a neighbour's line on every pixel of a hidden voxel's line.
static bool Cull_Wanted(LayerDraw const & layer, VoxelRenderStruct const & object, int scale)
{
	// By view depth a neighbour wins the pixel only when it is as near; by drawing order it always does.
	if (!_CullHidden || scale != 1 || (_SharedDepth && !Gpu_Voxel_Walk_Nears(object))) {
		return(false);
	}
	VoxelFuncArgumentStruct const & arg = layer.Setup.Arg;
	int const sizes[3] = { arg.XSize, arg.YSize, arg.ZSize };
	std::uint64_t const hash = Hash_Words(Hash_Projection(FNV64_BASIS, arg.TransformMatrix), sizes, sizeof(sizes));
	CullAnswer & answer = _CullAnswers[(hash ^ (layer.Lit ? 1 : 0)) % std::size(_CullAnswers)];
	if (!answer.Known || answer.Lit != layer.Lit || !Same_Projection(answer.Projection, arg.TransformMatrix) || std::memcmp(answer.Sizes, sizes, sizeof(sizes)) != 0) {
		std::memcpy(answer.Projection, arg.TransformMatrix, sizeof(answer.Projection));
		std::memcpy(answer.Sizes, sizes, sizeof(sizes));
		answer.Lit = layer.Lit;
		answer.Holds = Gpu_Voxel_Cull_Holds(arg.TransformMatrix, layer.Lit, sizes);
		answer.Known = true;
	}
	return(answer.Holds);
}


// Lists the layers of a prepared object in drawing order: its shadows, then its objects.
static void List_Layers(PreparedLayers & prepared, int scale)
{
	VoxelScene const & scene = prepared.Prepared->Scene;
	prepared.Layers.clear();
	for (VoxelShadowRenderStruct const & shadow : scene.Shadows) {
		LayerDraw layer;
		layer.Setup = shadow.VoxLib->Setup_Shadow(shadow, scene.Center);
		layer.Key = Model_Key(shadow.VoxLib->Get_Serial(), shadow.Layer, shadow.Info, SHADOW_WALK);
		// A shadow stamps two pixels a column, as a lit voxel does, with no shading.
		layer.Lit = true;
		layer.Reversed = false;
		layer.Shadow = true;
		prepared.Layers.push_back(layer);
	}
	for (VoxelRenderStruct const & object : scene.Objects) {
		LayerDraw layer;
		layer.Setup = object.VoxLib->Setup_Object(object, scene.Center);
		layer.Lit = (layer.Setup.Function & 12) == 4;
		layer.Reversed = (layer.Setup.Function & 1) != 0;
		layer.Culled = Cull_Wanted(layer, object, scale);
		layer.Key = Model_Key(object.VoxLib->Get_Serial(), object.Layer, object.Info, object.AnchorCornerIndex | (layer.Culled ? CULLED_WALK : 0));
		layer.Shadow = false;
		layer.Object = &object;
		prepared.Layers.push_back(layer);
	}
	for (std::size_t i = 0; i < prepared.Layers.size(); i++) {
		prepared.Layers[i].Kept = &prepared;
		prepared.Layers[i].KeptIndex = (int)i;
	}
}


// The layers kept for a prepared object, listed again when the scale, a setting that decides a layer's key or a
// switch VoxelLibrary::Setup_Object reads is not what they were listed under.
static PreparedLayers const & Kept_Layers(GpuVoxelPreparedRef const & object, int scale)
{
	PreparedLayers & prepared = _Prepared[object.get()];
	bool const lighting = VoxelDrawSystem::EnableLighting != 0;
	bool const zbuffer = VoxelDrawSystem::EnableZBuffer != 0;
	if (prepared.Prepared != object || prepared.Scale != scale || prepared.Settings != _LayerSettings || prepared.Lighting != lighting || prepared.ZBuffer != zbuffer) {
		prepared.Prepared = object;
		prepared.Scale = scale;
		prepared.Settings = _LayerSettings;
		prepared.Lighting = lighting;
		prepared.ZBuffer = zbuffer;
		prepared.LightEpoch = -1;
		List_Layers(prepared, scale);
	}
	prepared.LastPass = _VisiblePass;
	return(prepared);
}


static void Forget_Old_Prepared(void)
{
	if (_Prepared.size() > PREPARED_KEPT) {
		std::erase_if(_Prepared, [](auto const & entry) { return(entry.second.LastPass < _VisiblePass - PREPARED_KEEP_PASSES); });
	}
}


// Adds the layers of a part to layers in drawing order: each piece's shadows, then its objects.
static void Add_Layers_Of(GpuVoxelPart const & part, int scale, std::vector<LayerDraw> & layers)
{
	for (std::size_t p = 0; p < part.Pieces.size(); p++) {
		PreparedLayers const & prepared = Kept_Layers(part.Pieces[p].Prepared, scale);
		for (LayerDraw const & kept : prepared.Layers) {
			layers.push_back(kept);
			layers.back().Piece = (int)p;
		}
	}
}


// Places each object layer in its part's depth: by view depth across the part with GpuVoxelLayerDepth=Shared, else in
// the drawing order of the voxels in the layers' slots.
static void Set_Layer_Depths(std::vector<LayerDraw> & layers)
{
	// A shadow part is all shadow layers, which neither test nor write depth.
	if (layers.empty() || layers[0].Shadow) {
		return;
	}
	if (_SharedDepth) {
		float nearest = -FLT_MAX;
		float farthest = FLT_MAX;
		for (LayerDraw const & layer : layers) {
			Gpu_Voxel_Widen_Depth_Range(*layer.Object, nearest, farthest);
		}
		for (LayerDraw & layer : layers) {
			layer.Depth = Gpu_Voxel_Shared_Depth(*layer.Object, layer.Setup.Arg, nearest, farthest);
		}
		return;
	}
	int total = 0;
	for (LayerDraw const & layer : layers) {
		total += layer.Slot.Count;
	}
	int first = 0;
	for (LayerDraw & layer : layers) {
		layer.Depth = Gpu_Voxel_Ordered_Depth(first, total);
		first += layer.Slot.Count;
	}
}


static void Forget_Old_Visible_Sets(void)
{
	if (_Visible.size() > VISIBLE_SETS) {
		std::erase_if(_Visible, [](auto const & entry) { return(entry.second.LastPass < _VisiblePass - VISIBLE_KEEP_PASSES); });
		_VisibleEpoch++;
	}
}


// Gives an object layer drawn as its walk at scale 1 its visible set in place of the whole walk, when the set exists
// and still holds for the layer's depth. A layer that has had its projection in VISIBLE_SETTLE_PASSES gets its set
// made, while budget, the voxels this pass may still walk, and the model texture have room. ordered names
// GpuVoxelLayerDepth=Ordered, where the set is the voxels drawn last on a pixel.
static void Use_Visible_Set(LayerDraw & layer, bool ordered, int & budget)
{
	Vector3i16 const (&projection)[4] = layer.Setup.Arg.TransformMatrix;
	LayerDraw & kept = layer.Kept->Layers[layer.KeptIndex];
	if (kept.SetEpoch != _VisibleEpoch) {
		unsigned char const flags[2] = { (unsigned char)(layer.Lit ? 1 : 0), (unsigned char)(ordered ? 1 : 0) };
		std::uint64_t hash = Hash_Words(FNV64_BASIS, &layer.Key, sizeof(layer.Key));
		hash = Hash_Projection(hash, projection);
		hash = Hash_Words(hash, flags, sizeof(flags));
		kept.Set = &_Visible[hash];
		kept.SetEpoch = _VisibleEpoch;
	}
	VisibleSet & set = *kept.Set;
	if (set.LastPass < 0 || set.Layer != layer.Key || !Same_Projection(set.Projection, projection)) {
		set = VisibleSet();
		set.Layer = layer.Key;
		std::memcpy(set.Projection, projection, sizeof(set.Projection));
	}
	if (set.LastPass != _VisiblePass) {
		set.Passes++;
	}
	set.LastPass = _VisiblePass;
	if (set.Made && (ordered || Gpu_Voxel_Visible_Holds(set.Step, layer.Depth.Step))) {
		layer.Slot = set.Slot;
		layer.FromSet = true;
		return;
	}
	// A layer larger than the whole budget is still walked, as the first of a pass.
	if (set.Passes < VISIBLE_SETTLE_PASSES || (layer.Slot.Count > budget && budget < VISIBLE_PASS_BUDGET)) {
		return;
	}
	budget -= layer.Slot.Count;
	static std::vector<GpuVoxelInstance> visible;
	std::vector<GpuVoxelInstance> const & walk = Kept_Walk(layer);
	if (ordered) {
		Gpu_Voxel_Visible(walk, projection, layer.Lit, Gpu_Voxel_Ordered_Depth(0, (int)walk.size()), 0.0f, visible);
	} else {
		Gpu_Voxel_Visible(walk, projection, layer.Lit, layer.Depth, GPU_VOXEL_VISIBLE_TOLERANCE, visible);
	}
	if (_ModelNext + (int)visible.size() > MODEL_VOXELS) {
		_VisibleFull = true;
		return;
	}
	set.Slot = ModelSlot{ _ModelNext, (int)visible.size() };
	Upload_Voxels(_ModelNext, visible);
	_ModelNext += (int)visible.size();
	std::copy(std::begin(layer.Depth.Step), std::end(layer.Depth.Step), set.Step);
	set.Made = true;
	layer.Slot = set.Slot;
	layer.FromSet = true;
	Perf_Count(PERF_COUNT_GPU_VOXEL_VISIBLE_MADE);
}


// Points each layer at its walk in the model store and then, at scale 1, at its visible set where it has one, and
// places the object layers in their part's depth.
static void Choose_Slots(std::vector<std::vector<LayerDraw>> & parts, int scale)
{
	_VisiblePass++;
	Forget_Old_Visible_Sets();
	bool const visible = _VisibleSets && scale == 1;
	int budget = VISIBLE_PASS_BUDGET;
	for (std::vector<LayerDraw> & layers : parts) {
		for (LayerDraw & layer : layers) {
			ModelSlot const * slot = Walk_Slot(layer);
			layer.Slot = slot != NULL ? *slot : ModelSlot{ 0, 0 };
		}
		// The shared depth of a layer decides its set; the ordered depth follows from the voxels the layers draw.
		if (_SharedDepth) {
			Set_Layer_Depths(layers);
		}
		for (LayerDraw & layer : layers) {
			if (visible && !layer.Shadow && layer.Slot.Count > 0) {
				Use_Visible_Set(layer, !_SharedDepth, budget);
			}
		}
		if (!_SharedDepth) {
			Set_Layer_Depths(layers);
		}
	}
}


// Writes the rows of u_vox for drawing a layer of part whose voxel buffer pixel (0, 0) lands at shift_x, shift_y in the
// target. The projection is for the axes the layer's records count along, and first is the place of its first voxel
// in the model store.
static void Fill_Layer_Rows(float * rows, GpuVoxelPart const & part, LayerDraw const & layer, Vector3i16 const (&steps)[4], int first, int shift_x, int shift_y, int scale)
{
	float const vox[VOX_ROWS * 4] = {
		(float)steps[0].I, (float)steps[0].J, (float)steps[1].I, (float)steps[1].J,
		(float)steps[2].I, (float)steps[2].J, (float)steps[3].I, (float)steps[3].J,
		(float)shift_x, (float)shift_y, layer.Lit ? 1.0f : 0.0f, part.Scratch ? (float)PALETTE_BLOCK : 0.0f,
		(float)first, (float)scale, layer.Shadow ? 0.0f : (float)EmissiveDefaults[EMISSIVE_VOXEL_SPECULAR].Strength, (float)layer.LightRow
	};
	std::memcpy(rows, vox, sizeof(vox));
}


static uint64_t Primitive_State(int scale)
{
	return(scale > 1 ? BGFX_STATE_PT_TRISTRIP : BGFX_STATE_PT_LINES);
}


static uint32_t Vertex_Count(ModelSlot const & slot, int scale)
{
	return((uint32_t)slot.Count * (scale > 1 ? VERTICES_PER_CUBE : VERTICES_PER_LINE));
}


bool GpuVoxel_Submit(GpuDrawList const & list, int scale)
{
	if (!Start()) {
		return(false);
	}
	std::vector<char> shown(list.Voxels.size(), 0);
	for (GpuBlit const & blit : list.Blits) {
		if (blit.Voxel >= 0) {
			shown[blit.Voxel] = 1;
		}
	}
	// The palette decides whether a layer may be drawn without its hidden voxels.
	Upload_Palette();
	// The last pass's layers point into the kept ones, so they go first. Each part's list keeps its memory for this pass.
	std::vector<std::vector<LayerDraw>> & parts = _DirectLayers;
	for (std::vector<LayerDraw> & layers : parts) {
		layers.clear();
	}
	parts.resize(list.Voxels.size());
	Forget_Old_Prepared();
	std::size_t shown_parts = 0;
	for (std::size_t i = 0; i < list.Voxels.size(); i++) {
		if (shown[i] != 0) {
			Add_Layers_Of(list.Voxels[i], scale, parts[i]);
			shown_parts++;
		}
	}
	Perf_Count(PERF_COUNT_GPU_VOXEL_PARTS, list.Voxels.size());
	Perf_Count(PERF_COUNT_GPU_VOXEL_DIRECT, shown_parts);

	_DrawCount = GpuVoxelDrawCount();
	if (_VisibleFull && _VisiblePass - _VisibleEmptied >= VISIBLE_KEEP_PASSES) {
		Empty_Model_Store();
		_VisibleEmptied = _VisiblePass;
	}
	_VisibleFull = false;
	if (!Load_Models(parts) || !Load_Lights(list, parts)) {
		for (std::vector<LayerDraw> & layers : parts) {
			layers.clear();
		}
		return(false);
	}
	if (Faces_Wanted(scale)) {
		Load_Faces(parts);
	}
	Choose_Slots(parts, scale);
	return(true);
}


// Writes the first three rows of u_vdepth for a layer of a direct blit. Only the walk's shader reads voxels, the number
// the layer's walk holds, and first_vertex, where the layer starts in its draw.
static void Fill_Depth_Rows(float * rows, GpuVoxelDirectBlit const & blit, GpuVoxelLayerDepth const & depth, int voxels, uint32_t first_vertex)
{
	float const values[12] = {
		(float)(GPU_VOXEL_SLICES - 1 - blit.Slice), 1.0f / GPU_VOXEL_SLICES, bgfx::getCaps()->homogeneousDepth ? 1.0f : 0.0f, depth.PerVoxel,
		depth.Origin, depth.Step[0], depth.Step[1], depth.Step[2],
		blit.LastFirst ? 1.0f : 0.0f, (float)voxels, (float)first_vertex, 0.0f
	};
	std::memcpy(rows, values, sizeof(values));
}


// The walks of the layers that go out in one draw: their uniform rows, vertices and the rectangle that holds every
// layer's clip, in target pixels, and the render state of the blits they belong to.
struct WalkBatch
{
	float Vox[BATCH_LAYERS * VOX_ROWS * 4];
	float Depth[BATCH_LAYERS * DEPTH_ROWS * 4];
	float Blit[BATCH_LAYERS * BLIT_ROWS * 4];
	std::uint64_t State = 0;
	std::uint32_t Blend = 0;
	std::uint32_t Stencil = 0;
	int Layers = 0;
	int Shadows = 0;
	int FromSets = 0;
	int Culled = 0;
	uint32_t Vertices = 0;
	int Left = 0;
	int Top = 0;
	int Right = 0;
	int Bottom = 0;
};


static void Set_Blit_State(float const * values, int layers, std::uint32_t stencil, std::function<void(void)> const & bind)
{
	bgfx::setUniform(_BlitUniform, values, (uint16_t)(layers * BLIT_ROWS));
	bind();
	bgfx::setTexture(DIRECT_PALETTE_STAGE, _PaletteSampler, _Palette);
	bgfx::setStencil(stencil);
}


// The draws GpuVoxel_Queue_Direct gathers layers into.
static WalkBatch _Open[GPU_VOXEL_OPEN_DRAWS];


static void Submit_Walks(WalkBatch & batch, int scale, std::uint16_t view, std::function<void(void)> const & bind)
{
	if (batch.Layers == 0) {
		return;
	}
	batch.Depth[2 * 4 + 3] = (float)batch.Layers;
	bgfx::setUniform(_VoxelUniform, batch.Vox, (uint16_t)(batch.Layers * VOX_ROWS));
	bgfx::setUniform(_DepthUniform, batch.Depth, (uint16_t)(batch.Layers * DEPTH_ROWS));
	bgfx::setTexture(DIRECT_MODEL_STAGE, _ModelSampler, _Model);
	bgfx::setVertexCount(batch.Vertices);
	bgfx::setState(batch.State | Primitive_State(scale), batch.Blend);
	Set_Blit_State(batch.Blit, batch.Layers, batch.Stencil, bind);
	bgfx::setScissor((uint16_t)batch.Left, (uint16_t)batch.Top, (uint16_t)(batch.Right - batch.Left), (uint16_t)(batch.Bottom - batch.Top));
	Perf_Count(PERF_COUNT_GPU_VOXEL_VERTICES, batch.Vertices);
	Perf_Count(PERF_COUNT_GPU_VOXEL_DRAWS);
	Perf_Count(PERF_COUNT_GPU_VOXEL_LAYERS, batch.Layers);
	Perf_Count(PERF_COUNT_GPU_VOXEL_SHADOW_LAYERS, batch.Shadows);
	_DrawCount.Layers += batch.Layers;
	_DrawCount.FromSets += batch.FromSets;
	_DrawCount.Culled += batch.Culled;
	_DrawCount.Draws++;
	_DrawCount.Vertices += batch.Vertices;
	bgfx::submit((bgfx::ViewId)view, _DirectProgram);
	batch.Layers = 0;
	batch.Shadows = 0;
	batch.FromSets = 0;
	batch.Culled = 0;
	batch.Vertices = 0;
}


void GpuVoxel_Flush_Direct(int draw, int scale, std::uint16_t view, std::function<void(void)> const & bind)
{
	Submit_Walks(_Open[draw], scale, view, bind);
}


void GpuVoxel_Draw_Direct(GpuDrawList const & list, GpuVoxelDirectBlit const & blit, int scale, std::uint16_t view, std::function<void(void)> const & bind)
{
	GpuVoxel_Flush_Direct(0, scale, view, bind);
	GpuVoxel_Queue_Direct(0, list, blit, scale, view, bind);
	GpuVoxel_Flush_Direct(0, scale, view, bind);
}


void GpuVoxel_Queue_Direct(int draw, GpuDrawList const & list, GpuVoxelDirectBlit const & blit, int scale, std::uint16_t view, std::function<void(void)> const & bind)
{
	if (!_Ready || blit.Part < 0 || blit.Part >= (int)_DirectLayers.size()) {
		return;
	}
	WalkBatch & batch = _Open[draw];
	if (batch.State != blit.State || batch.Blend != blit.Blend || batch.Stencil != blit.Stencil) {
		Submit_Walks(batch, scale, view, bind);
		batch.State = blit.State;
		batch.Blend = blit.Blend;
		batch.Stencil = blit.Stencil;
	}
	GpuVoxelPart const & part = list.Voxels[blit.Part];
	Rect const & area = part.Area;
	// An object drawn between whole map pixels (GpuDraw_Set_Voxel_Shift) moves by whole target pixels, which only a
	// scale above 1 makes finer than a map pixel. Its shadow stays on the ground, and its clip gains the pixel it may
	// move into.
	int const move_x = scale > 1 ? (int)std::lround(part.ShiftX * scale) : 0;
	int const move_y = scale > 1 ? (int)std::lround(part.ShiftY * scale) : 0;
	int const room = (move_x != 0 || move_y != 0) ? 1 : 0;
	Rect const shown = Intersect(Rect(blit.OriginX, blit.OriginY, area.Width, area.Height), blit.Clip);
	std::vector<LayerDraw> const & layers = _DirectLayers[blit.Part];
	// The layers that draw as their walks are gathered into draws of up to BATCH_LAYERS; the shader clips each to its
	// own rectangle. A layer that draws as faces is a draw of its own, which the walks gathered so far go out before.
	for (std::size_t i = 0; i < layers.size(); i++) {
		LayerDraw const & layer = layers[blit.LastFirst ? layers.size() - 1 - i : i];
		ModelSlot const & slot = layer.Slot;
		if (slot.Count == 0) {
			continue;
		}
		GpuVoxelPiece const & piece = part.Pieces[layer.Piece];
		Rect const & bounds = piece.Prepared->Scene.Region.Bounds;
		// The piece's top left corner in pass pixels, before the scale.
		int const left = blit.OriginX + piece.Dest.X - area.X;
		int const top = blit.OriginY + piece.Dest.Y - area.Y;
		Rect clip = Intersect(Rect(left, top, bounds.Width, bounds.Height), shown);
		if (clip.Width <= 0 || clip.Height <= 0) {
			continue;
		}
		bool const moved = room != 0 && !layer.Shadow;
		if (moved) {
			int const right = clip.X + clip.Width + room;
			int const bottom = clip.Y + clip.Height + room;
			clip.X = std::max(clip.X - room, 0);
			clip.Y = std::max(clip.Y - room, 0);
			clip.Width = right - clip.X;
			clip.Height = bottom - clip.Y;
		}
		int const shift_x = (left - bounds.X) * scale + (moved ? move_x : 0);
		int const shift_y = (top - bounds.Y) * scale + (moved ? move_y : 0);
		FaceSlot const * faces = Find_Faces(layer, scale);
		if (faces != NULL) {
			GpuVoxelModelView const model = Gpu_Voxel_Model_View(layer.Setup.Arg, layer.Reversed, layer.Depth);
			float face[8] = {};
			int total = 0;
			for (int axis = 0; axis < 3; axis++) {
				int const direction = model.Visible[axis];
				int const count = faces->Start[direction + 1] - faces->Start[direction];
				face[axis] = (float)(faces->First + faces->Start[direction]);
				face[4 + axis] = (float)count;
				total += count;
			}
			if (total == 0) {
				continue;
			}
			Submit_Walks(batch, scale, view, bind);
			float vox[VOX_ROWS * 4];
			float depth[12];
			Fill_Layer_Rows(vox, part, layer, model.Projection, 0, shift_x, shift_y, scale);
			Fill_Depth_Rows(depth, blit, model.Depth, 0, 0);
			bgfx::setUniform(_VoxelUniform, vox, VOX_ROWS);
			bgfx::setUniform(_DepthUniform, depth, 3);
			bgfx::setUniform(_FaceUniform, face, 2);
			bgfx::setTexture(DIRECT_MODEL_STAGE, _FaceSampler, _FaceStore);
			bgfx::setVertexCount((uint32_t)total * VERTICES_PER_FACE);
			bgfx::setState(blit.State, blit.Blend);
			Set_Blit_State(blit.Values, 1, blit.Stencil, bind);
			bgfx::setScissor((uint16_t)(clip.X * scale), (uint16_t)(clip.Y * scale), (uint16_t)(clip.Width * scale), (uint16_t)(clip.Height * scale));
			Perf_Count(PERF_COUNT_GPU_VOXEL_FACES, total);
			Perf_Count(PERF_COUNT_GPU_VOXEL_VERTICES, (std::uint64_t)total * VERTICES_PER_FACE);
			Perf_Count(PERF_COUNT_GPU_VOXEL_DRAWS);
			Perf_Count(PERF_COUNT_GPU_VOXEL_LAYERS);
			_DrawCount.Layers++;
			_DrawCount.Draws++;
			_DrawCount.Vertices += (long long)total * VERTICES_PER_FACE;
			bgfx::submit((bgfx::ViewId)view, _FaceProgram);
			continue;
		}
		if (batch.Layers == BATCH_LAYERS || batch.Vertices + Vertex_Count(slot, scale) > BATCH_VERTICES) {
			Submit_Walks(batch, scale, view, bind);
		}
		int const right = (clip.X + clip.Width) * scale;
		int const bottom = (clip.Y + clip.Height) * scale;
		float * const depth = batch.Depth + batch.Layers * DEPTH_ROWS * 4;
		Fill_Layer_Rows(batch.Vox + batch.Layers * VOX_ROWS * 4, part, layer, layer.Setup.Arg.TransformMatrix, slot.First, shift_x, shift_y, scale);
		Fill_Depth_Rows(depth, blit, layer.Depth, slot.Count, batch.Vertices);
		std::memcpy(batch.Blit + batch.Layers * BLIT_ROWS * 4, blit.Values, sizeof(blit.Values));
		depth[12] = (float)(clip.X * scale);
		depth[13] = (float)(clip.Y * scale);
		depth[14] = (float)right;
		depth[15] = (float)bottom;
		batch.Left = batch.Layers == 0 ? clip.X * scale : std::min(batch.Left, clip.X * scale);
		batch.Top = batch.Layers == 0 ? clip.Y * scale : std::min(batch.Top, clip.Y * scale);
		batch.Right = batch.Layers == 0 ? right : std::max(batch.Right, right);
		batch.Bottom = batch.Layers == 0 ? bottom : std::max(batch.Bottom, bottom);
		batch.Vertices += Vertex_Count(slot, scale);
		batch.Shadows += layer.Shadow ? 1 : 0;
		batch.FromSets += layer.FromSet ? 1 : 0;
		batch.Culled += layer.Culled ? 1 : 0;
		batch.Layers++;
	}
}


GpuVoxelDrawCount GpuVoxel_Draw_Count(void)
{
	return(_DrawCount);
}


// The voxels of a walk that win a pixel under the layer's projection and depth, without those whose colour draws
// nothing.
static std::vector<GpuVoxelInstance> Shown_Voxels(LayerDraw const & layer, std::vector<GpuVoxelInstance> walk)
{
	std::erase_if(walk, [](GpuVoxelInstance const & voxel) { return(!_ColourDraws[voxel.Colour]); });
	GpuVoxelLayerDepth const depth = _SharedDepth ? layer.Depth : Gpu_Voxel_Ordered_Depth(0, (int)walk.size());
	std::vector<GpuVoxelInstance> shown;
	Gpu_Voxel_Visible(walk, layer.Setup.Arg.TransformMatrix, layer.Lit, depth, 0.0f, shown);
	return(shown);
}


GpuVoxelCullCheck GpuVoxel_Check_Cull(void)
{
	GpuVoxelCullCheck check;
	for (std::vector<LayerDraw> const & layers : _DirectLayers) {
		for (LayerDraw const & drawn : layers) {
			if (drawn.Shadow) {
				continue;
			}
			check.Layers++;
			if (!drawn.Culled) {
				continue;
			}
			LayerDraw whole = drawn;
			whole.Culled = false;
			std::vector<GpuVoxelInstance> walk;
			std::vector<GpuVoxelInstance> culled;
			Walk_Layer(whole, walk);
			Walk_Layer(drawn, culled);
			check.Culled++;
			check.Voxels += (long long)walk.size();
			check.Kept += (long long)culled.size();
			// Every pixel shows the same voxel exactly when the same voxels win a pixel, because the culled walk is
			// a part of the whole one.
			std::vector<GpuVoxelInstance> const all = Shown_Voxels(drawn, std::move(walk));
			std::vector<GpuVoxelInstance> const part = Shown_Voxels(drawn, std::move(culled));
			if (all.size() != part.size() || (!all.empty() && std::memcmp(all.data(), part.data(), all.size() * sizeof(GpuVoxelInstance)) != 0)) {
				check.Differing++;
			}
		}
	}
	return(check);
}


void GpuVoxel_Shutdown(void)
{
	Release_Handle(_DirectProgram);
	Release_Handle(_DepthUniform);
	Release_Handle(_BlitUniform);
	Release_Handle(_VoxelUniform);
	Release_Handle(_ModelSampler);
	Release_Handle(_PaletteSampler);
	Release_Handle(_Model);
	Release_Handle(_Palette);
	Release_Handle(_FaceProgram);
	Release_Handle(_FaceUniform);
	Release_Handle(_FaceSampler);
	Release_Handle(_FaceStore);
	_Faces.clear();
	_FaceNext = 0;
	Empty_Model_Store();
	_VisibleFull = false;
	_Lights.clear();
	_LightIndex.clear();
	_LightEpoch++;
	_DirectLayers.clear();
	_Prepared.clear();
	_PaletteUploaded = false;
	std::fill(std::begin(_ColourDraws), std::end(_ColourDraws), false);
	_UnfitLogged = false;
	_Ready = false;
	_Failed = false;
}
