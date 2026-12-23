/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "gpudraw.h"
#include "layerfade.h"

#include "_alpha.h"
#include "_rect.h"
#include "_surface.h"
#include "_tactica.h"
#include "_voxel.h"
#include "_zbuffer.h"
#include "abuffer.h"
#include "alphalighting.h"
#include "bgfxbackend.h"
#include "blit.h"
#include "coord.h"
#include "dbgprint.h"
#include "dsurface.h"
#include "emissive.h"
#include "fnv.h"
#include "globals.h"
#include "gpulayer.h"
#include "gpumap.h"
#include "gpumapvoxel.h"
#include "keptcopy.h"
#include "objtype.h"
#include "ovrlight.h"
#include "perfstat.h"
#include "shapememory.h"
#include "slowdraw.h"
#include "surface.h"
#include "terrain.h"
#include "tilediff.h"
#include "tactical.h"
#include "convert.h"
#include "unittype.h"
#include "viewzoom.h"
#include "voxlib.h"
#include "wave.h"
#include "xsurface.h"
#include "zbuffer.h"

#include <typeinfo>
#include <cstdlib>
#include <cstdio>
#include <windows.h>
#if defined(_MSC_VER) || defined(__SSE2__)
#include <emmintrin.h>
#endif

#include <algorithm>
#include <bit>
#include <cstdint>
#include <cstring>
#include <iterator>
#include <map>
#include <string>
#include <unordered_map>


static bool _ReplayCheck = false;
static bool _GpuCheck = false;
static bool _RefuseTranslucent = false;
// The passes handed to the software part way since the gpurefuse step was turned on.
static int _RefusedPasses = 0;
static bool _Render = false;
// Set when the pass began as one the GPU draws and Leave_Pass_To_Software handed it to the software part way.
static bool _LeftToSoftware = false;
static bool _Voxels = false;
static bool _VoxelsSmooth = false;
static bool _KeptFrames = true;
static bool _KeptDraws = false;
// The part in GpuDrawList::Voxels the next blit from its source (the voxel buffer, or the scratch surface for
// a composite) shows, or -1, and whether a blit has shown it yet.
static int _PendingPart = -1;
static bool _PendingCloaked = false;
static int _PendingPredator = -1;
static bool _PartShown = false;
// The composite of a turreted vehicle that is being put together, and where the scratch surface's pixels are.
static int _Composite = -1;
static bool _CompositeRenders = false;
// The first blit recorded after the open composite was shown.
static std::size_t _CompositeFirstBlit = 0;
static unsigned char const * _ScratchBase = NULL;
static int _ScratchWidth = 0;
static int _ScratchHeight = 0;
static Surface * _Target = NULL;
static Rect _Area;
static std::vector<unsigned short> _Before;
static GpuDrawList _List;
static int _Locks = 0;
static int _LockedBlits = 0;
// The blits of the pass just recorded that no blitter could describe.
static int _Undescribed = 0;
static bool _TilesLeft = false;
// Passes in a row the GPU drew whole; the terrain copy is left out only after a run of them, since
// a pass that falls back without it loses the draws the record does not hold.
static int _CleanPasses = 0;
// The terrain surface and its change count when the base picture was last read from it; NULL
// while the base holds anything else.
static DSurface const * _BaseTiles = NULL;
static unsigned _BaseTilesCount = 0;


static GpuAtlas _Atlas;

// One decoded image in the atlas. A shape frame also keeps its compressed rows in _AtlasKept, since
// the shape's memory can be freed and reused for another shape; Kept is NO_KEPT for a voxel image and
// PLAIN_KEPT for an uncompressed picture. A frame in registered shape memory (shapememory.h) is compared with
// its source only under the upload check; a spot light picture after the tables have changed (keptcopy.h);
// any other shape frame once a pass.
struct AtlasImage
{
	std::uint32_t Offset;
	int Width;
	int Height;
	std::uint32_t Kept;
	unsigned Checked;
	// The table generation at which a spot light picture equalled its atlas bytes.
	unsigned Generation;
	// The serial of the registered shape memory the frame lies in, or 0, and the shape memory generation at
	// which that was last looked up.
	unsigned Serial;
	unsigned Verified;
};
static constexpr std::uint32_t NO_KEPT = 0xFFFFFFFFu;
static constexpr std::uint32_t PLAIN_KEPT = 0xFFFFFFFEu;

static std::unordered_map<void const *, AtlasImage> _AtlasImages;
static std::vector<unsigned char> _AtlasKept;
static unsigned _AtlasGeneration = 0;
// Counts the passes; a shape frame is compared with its kept rows once a pass.
static unsigned _AtlasPass = 1;
// Set when the atlas filled during the pass; it takes no new image until the next pass empties it.
static bool _AtlasStale = false;
// The most bytes the atlas takes, which only the gpuatlas autotest step lowers.
static std::size_t _AtlasLimit = GPU_ATLAS_BYTES;


// Writes the columns from leftmargin on, width texels a row, into out. Returns the end of the compressed rows.
static unsigned char const * Decode_RLE_Rows(unsigned char * out, void const * rows, int leftmargin, int width, int height);


// Decodes the whole RLE source image into out, Width bytes a row, and returns the size of its compressed rows.
static std::size_t Decode_Image(BlitRecordSource const & source, unsigned char * out)
{
	unsigned char const * const rowsend = Decode_RLE_Rows(out, source.Base, 0, source.Width, source.Height);
	return((std::size_t)(rowsend - (unsigned char const *)source.Base));
}


// Whether the rows at source are the ones kept for the image. Each row's length is compared before
// its bytes are read, so a source that is another shape is never read past its own rows.
static bool Rows_Match(BlitRecordSource const & source, AtlasImage const & image)
{
	unsigned char const * live = (unsigned char const *)source.Base;
	unsigned char const * kept = &_AtlasKept[image.Kept];
	for (int r = 0; r < source.Height; r++) {
		unsigned short const length = *(unsigned short const *)live;
		if (length != *(unsigned short const *)kept || std::memcmp(live, kept, length) != 0) {
			return(false);
		}
		live += length;
		kept += length;
	}
	return(true);
}


static bool Upload_Check_Is_On(void)
{
	return(Kept_Copy_Needs_Compare(Kept_Table_Generation()));
}


static void Look_Up_Registration(AtlasImage & image, void const * base)
{
	unsigned const generation = Shape_Memory_Generation();
	if (image.Verified != generation) {
		image.Serial = Shape_Memory_Serial(base);
		image.Verified = generation;
	}
}


// Whether the frame at base still lies in the registered shape memory it was decoded from.
static bool Still_Registered(AtlasImage & image, void const * base)
{
	if (!_KeptFrames || image.Serial == 0) {
		return(false);
	}
	if (image.Verified != Shape_Memory_Generation()) {
		unsigned const serial = image.Serial;
		Look_Up_Registration(image, base);
		if (image.Serial != serial) {
			// The memory was retired, so the image must equal its source again before it counts as registered.
			image.Serial = 0;
			image.Verified = 0;
			return(false);
		}
	}
	return(true);
}


static void Note_Registered_Difference(void)
{
	if (Kept_Copy_Unannounced()) {
		DebugString("UPLOAD_CHECK DIFFERENCE kept shape frame changed in registered shape memory\n");
	}
}


// Returns the atlas offset of the whole source image of the RLE blit being recorded, decoding it on first
// use, or -1 when the atlas cannot take it. A shape frame is looked up by address. One in registered shape
// memory is taken as unchanged; any other is compared with the rows kept from when it was decoded.
static std::int64_t Atlas_Image(void)
{
	BlitRecordSource const & source = Blit_Record_Source;
	if (source.Width <= 0 || source.Height <= 0) {
		return(-1);
	}
	bool const voxel = VoxelStaticBuffer.Contains(source.Base);
	if (voxel && ObjectTypeClass::VoxelIndexGeneration != _AtlasGeneration) {
		return(-1);
	}
	auto found = _AtlasImages.find(source.Base);
	if (found != _AtlasImages.end()) {
		AtlasImage & image = found->second;
		if (image.Kept != PLAIN_KEPT && (image.Kept == NO_KEPT || image.Checked == _AtlasPass)) {
			return(image.Offset);
		}
		if (image.Kept != PLAIN_KEPT && image.Width == source.Width && image.Height == source.Height) {
			bool const registered = Still_Registered(image, source.Base);
			if (registered && !Upload_Check_Is_On()) {
				return(image.Offset);
			}
			Perf_Count(PERF_COUNT_GPU_FRAME_COMPARES);
			if (Rows_Match(source, image)) {
				image.Checked = _AtlasPass;
				Look_Up_Registration(image, source.Base);
				return(image.Offset);
			}
			if (registered) {
				Note_Registered_Difference();
			}
		}
		_AtlasImages.erase(found);
	}
	std::size_t const size = (std::size_t)source.Width * source.Height;
	// A full atlas is emptied at the next pass; until then it takes no image, and a new one is copied into the arena.
	if (_AtlasStale || _Atlas.Bytes.size() + size > _AtlasLimit) {
		if (!_AtlasStale) {
			Slow_Draw_Note(SLOW_DRAW_ATLAS_FULL);
		}
		_AtlasStale = true;
		return(-1);
	}
	std::uint32_t const offset = (std::uint32_t)_Atlas.Bytes.size();
	_Atlas.Bytes.resize(_Atlas.Bytes.size() + size);
	std::size_t const compressed = Decode_Image(source, &_Atlas.Bytes[offset]);
	AtlasImage image = { offset, source.Width, source.Height, NO_KEPT, _AtlasPass, 0, 0, 0 };
	if (!voxel) {
		image.Kept = (std::uint32_t)_AtlasKept.size();
		_AtlasKept.insert(_AtlasKept.end(), (unsigned char const *)source.Base, (unsigned char const *)source.Base + compressed);
		Look_Up_Registration(image, source.Base);
	}
	_AtlasImages.emplace(source.Base, image);
	return(offset);
}


// Whether the picture of width by height bytes at pixels, pitch bytes a row, equals the atlas bytes at offset.
static bool Plain_Matches(unsigned char const * pixels, int pitch, int width, int height, std::uint32_t offset)
{
	for (int r = 0; r < height; r++) {
		if (std::memcmp(pixels + (std::size_t)r * pitch, &_Atlas.Bytes[offset + (std::size_t)r * width], (std::size_t)width) != 0) {
			return(false);
		}
	}
	return(true);
}


// Returns the atlas offset of the uncompressed picture at pixels, copying it in on first use and whenever its bytes
// have changed, or -1 when the atlas cannot take it. The picture is looked up by address. Its owner must call
// Kept_Tables_Changed() when it writes or frees the picture, because the picture is compared again only after that.
static std::int64_t Atlas_Plain_Image(unsigned char const * pixels, int pitch, int width, int height)
{
	if (width <= 0 || height <= 0) {
		return(-1);
	}
	auto found = _AtlasImages.find(pixels);
	if (found != _AtlasImages.end()) {
		AtlasImage & image = found->second;
		if (image.Kept == PLAIN_KEPT && image.Serial == 0 && image.Width == width && image.Height == height) {
			if (image.Checked == _AtlasPass || !Kept_Copy_Needs_Compare(image.Generation)) {
				return(image.Offset);
			}
			if (Plain_Matches(pixels, pitch, width, height, image.Offset)) {
				image.Checked = _AtlasPass;
				image.Generation = Kept_Table_Generation();
				return(image.Offset);
			}
			GpuMap_Note_Kept_Difference(image.Generation, "picture");
		}
		_AtlasImages.erase(found);
	}
	std::size_t const size = (std::size_t)width * height;
	if (_AtlasStale || _Atlas.Bytes.size() + size > _AtlasLimit) {
		if (!_AtlasStale) {
			Slow_Draw_Note(SLOW_DRAW_ATLAS_FULL);
		}
		_AtlasStale = true;
		return(-1);
	}
	std::uint32_t const offset = (std::uint32_t)_Atlas.Bytes.size();
	_Atlas.Bytes.resize(_Atlas.Bytes.size() + size);
	for (int r = 0; r < height; r++) {
		std::memcpy(&_Atlas.Bytes[offset + (std::size_t)r * width], pixels + (std::size_t)r * pitch, (std::size_t)width);
	}
	_AtlasImages.emplace(pixels, AtlasImage{ offset, width, height, PLAIN_KEPT, _AtlasPass, Kept_Table_Generation(), 0, 0 });
	return(offset);
}


// Returns the atlas offset of the whole uncompressed source picture of the blit being recorded, copying it in on
// first use, or -1 when the picture is not in registered shape memory or the atlas cannot take it.
static std::int64_t Atlas_Bit_Image(void)
{
	BlitRecordSource const & source = Blit_Record_Source;
	if (!_KeptFrames || source.Base == NULL || source.Width <= 0 || source.Height <= 0) {
		return(-1);
	}
	unsigned char const * const pixels = (unsigned char const *)source.Base;
	auto found = _AtlasImages.find(source.Base);
	if (found != _AtlasImages.end()) {
		AtlasImage & image = found->second;
		if (image.Kept == PLAIN_KEPT && image.Width == source.Width && image.Height == source.Height && Still_Registered(image, source.Base)) {
			if (!Upload_Check_Is_On() || image.Checked == _AtlasPass || Plain_Matches(pixels, source.Pitch, source.Width, source.Height, image.Offset)) {
				image.Checked = _AtlasPass;
				return(image.Offset);
			}
			Note_Registered_Difference();
		}
	}
	unsigned const serial = Shape_Memory_Serial(source.Base);
	std::size_t const size = (std::size_t)source.Width * source.Height;
	if (serial == 0 || serial != Shape_Memory_Serial(pixels + (std::size_t)(source.Height - 1) * source.Pitch + source.Width - 1)) {
		return(-1);
	}
	if (_AtlasStale || _Atlas.Bytes.size() + size > _AtlasLimit) {
		if (!_AtlasStale) {
			Slow_Draw_Note(SLOW_DRAW_ATLAS_FULL);
		}
		_AtlasStale = true;
		return(-1);
	}
	std::uint32_t const offset = (std::uint32_t)_Atlas.Bytes.size();
	_Atlas.Bytes.resize(_Atlas.Bytes.size() + size);
	for (int r = 0; r < source.Height; r++) {
		std::memcpy(&_Atlas.Bytes[offset + (std::size_t)r * source.Width], pixels + (std::size_t)r * source.Pitch, (std::size_t)source.Width);
	}
	_AtlasImages.insert_or_assign(source.Base, AtlasImage{ offset, source.Width, source.Height, PLAIN_KEPT, _AtlasPass, 0, serial, Shape_Memory_Generation() });
	return(offset);
}


struct LockTrace
{
	void * Frames[12];
	int Count;
	int Kind;
};
static std::vector<LockTrace> _LockTraces;

// OPENYR_GPU_WHY=1 logs, for some of the passes the GPU could not draw, the call stacks of the
// surface locks no recorded blit accounts for (kind 0) and of the blits no blitter could describe
// (kind 1), as addresses relative to the module base for the linker map.
static bool Why_Is_On(void)
{
	static int on = -1;
	if (on < 0) {
		char const * value = std::getenv("OPENYR_GPU_WHY");
		on = (value != NULL && value[0] == '1') ? 1 : 0;
	}
	return(on == 1);
}

static void Trace_Lock(int kind)
{
	if (Why_Is_On() && _LockTraces.size() < 4000) {
		LockTrace trace;
		trace.Count = CaptureStackBackTrace(1, 12, trace.Frames, NULL);
		trace.Kind = kind;
		_LockTraces.push_back(trace);
	}
}

static void Mark_Lock_Recorded(void)
{
	if (!_LockTraces.empty() && _LockTraces.back().Kind == 0) {
		_LockTraces.back().Kind = 2;
	}
}

static void Log_Why(bool drawfailed)
{
	static int fallbacks = 0;
	if (!Why_Is_On() || fallbacks++ % 150 != 3) {
		return;
	}
	int unrecorded = 0;
	int describe = 0;
	for (LockTrace const & trace : _LockTraces) {
		unrecorded += trace.Kind == 0;
		describe += trace.Kind == 1;
	}
	DebugString("GPU_WHY frame %d locks %d lockedblits %d unsupported %d backend %d drawfailed %d blits %d unrecorded %d describe %d area %dx%d\n", Frame, _Locks, _LockedBlits, _List.Unsupported, (int)Backend_Is_Running(), (int)drawfailed, (int)_List.Blits.size(), unrecorded, describe, _Area.Width, _Area.Height);
	char const * const base = (char const *)GetModuleHandleA(NULL);
	int shown = 0;
	bool first = true;
	for (LockTrace const & trace : _LockTraces) {
		if (trace.Kind == 2) {
			continue;
		}
		// The first unrecorded lock is the one around the whole pass.
		if (trace.Kind == 0 && first) {
			first = false;
			continue;
		}
		char text[400];
		int at = 0;
		for (int index = 0; index < trace.Count && at < 360; index++) {
			at += snprintf(text + at, sizeof(text) - at, " %X", (unsigned)((char const *)trace.Frames[index] - base));
		}
		DebugString("GPU_WHY kind %d rva%s\n", trace.Kind, text);
		if (++shown >= 12) {
			break;
		}
	}
}

static void Log_Undescribed(char const * name)
{
	static int shown = 0;
	if (Why_Is_On() && shown++ < 12) {
		DebugString("GPU_WHY blitter %s\n", name);
	}
}

static void Count_Lock(Surface const * surface)
{
	if (surface == _Target) {
		_Locks++;
		Trace_Lock(0);
	}
}


static GpuBlit & Add_Blit(BlitDesc const & desc, int x, int y, int width, int height, int z, int zfraction, int znumerator, int zdenominator, int zwrap, int alpha, std::int64_t atlas = -1, int pitch = 0)
{
	GpuBlit blit;
	blit.Desc = desc;
	blit.X = x;
	blit.Y = y;
	blit.Width = width;
	blit.Height = height;
	blit.Pixels = (std::uint32_t)_List.PixelArena.size();
	blit.ZShape = -1;
	blit.ZFirst = z;
	blit.ZFraction = zfraction;
	blit.ZNumerator = znumerator;
	blit.ZDenominator = zdenominator;
	blit.ZWrap = zwrap;
	blit.AlphaLevel = alpha;
	blit.Colour = -1;
	blit.Slant = 0;
	blit.Brighten = -1;
	blit.Line = -1;
	blit.LineKind = GPU_LINE_SHADED;
	blit.Fade = 256;
	blit.Pitch = width;
	blit.InAtlas = atlas >= 0;
	blit.Voxel = -1;
	blit.VoxelX = 0;
	blit.VoxelY = 0;
	blit.NoPixels = false;
	blit.Cloaked = false;
	blit.Predator = -1;
	if (blit.InAtlas) {
		blit.Pixels = (std::uint32_t)atlas;
		blit.Pitch = pitch;
	} else {
		_List.PixelArena.resize(_List.PixelArena.size() + (std::size_t)width * height);
	}
	_List.Blits.push_back(blit);
	return(_List.Blits.back());
}


// A blit with no picture behind it: a brighten, line or fill. With arena false it reserves no arena
// pixels, so a fill does not grow the arena.
static GpuBlit & Add_Special_Blit(int x, int y, int width, int height, bool arena)
{
	BlitDesc desc = {};
	GpuBlit & blit = Add_Blit(desc, x, y, arena ? width : 0, arena ? height : 0, 0, 0, 1, 0, 0, 0);
	blit.Width = width;
	blit.Height = height;
	return(blit);
}


static void Add_Z_Shape(GpuBlit & blit, signed char const * zshape, int zshapepitch, int width, int height)
{
	blit.ZShape = (std::int32_t)_List.ZShapeArena.size();
	for (int r = 0; r < height; r++) {
		_List.ZShapeArena.insert(_List.ZShapeArena.end(), zshape + r * zshapepitch, zshape + r * zshapepitch + width);
	}
}


static unsigned char const * Decode_RLE_Rows(unsigned char * out, void const * rows, int leftmargin, int width, int height)
{
	unsigned char const * row = (unsigned char const *)rows;
	int const end = leftmargin + width;
	for (int r = 0; r < height; r++) {
		unsigned char const * data = row + sizeof(unsigned short);
		int position = 0;
		while (position < end) {
			int count;
			if (*data == 0) {
				count = data[1];
				int const first = std::max(position, leftmargin);
				int const last = std::min(position + count, end);
				if (last > first) {
					std::memset(out + (first - leftmargin), 0, (std::size_t)(last - first));
				}
				data += 2;
			} else {
				// A literal span runs until the next transparent run or the end of the drawn width.
				count = 1;
				while (position + count < end && data[count] != 0) {
					count++;
				}
				int const first = std::max(position, leftmargin);
				int const last = position + count;
				if (last > first) {
					std::memcpy(out + (first - leftmargin), data + (first - position), (std::size_t)(last - first));
				}
				data += count;
			}
			position += count;
		}
		out += width;
		row += *(unsigned short const *)row;
	}
	return(row);
}


static bool Finish_Render(Surface & target);
static void Defer_Flush(void);


// Called before a draw the list cannot hold writes the target of a pass the GPU was to draw: draws what the pass
// recorded so far into the target in software and leaves the rest of the pass to the software, so that the draw
// lands over the draws made before it. A voxel part or composite that is open ends first, and the pass then falls
// back when it ends.
static void Leave_Pass_To_Software(void)
{
	if (!_Render || _Composite >= 0 || _PendingPart >= 0) {
		return;
	}
	_Undescribed = _List.Unsupported;
	Defer_Flush();
	Finish_Render(*_Target);
	_Render = false;
	_LeftToSoftware = true;
	_RefusedPasses += _RefuseTranslucent;
}


// Whether the list takes a blit of that description; the gpurefuse step turns the translucent ones away.
static bool Is_Recordable(BlitDesc const & desc)
{
	bool const translucent = desc.Kind == BlitDesc::LUCENT25 || desc.Kind == BlitDesc::LUCENT50 || desc.Kind == BlitDesc::LUCENT75;
	return(!(_RefuseTranslucent && translucent));
}


// Counts a blit no blitter could describe, which its caller then draws into the target itself.
static void Note_Undescribed(char const * blitter)
{
	_List.Unsupported++;
	Trace_Lock(1);
	Log_Undescribed(blitter);
	Leave_Pass_To_Software();
}


static bool Record_RLE(Surface const & dest, RLEBlitter const & blitter, int x, int y, int width, int height, void const * rows, int leftmargin, int z, int zfraction, int znumerator, int zdenominator, int zwrap, signed char const * zshape, int zshapepitch, int alpha)
{
	if (&dest != _Target) {
		return(false);
	}
	BlitDesc desc;
	if (!blitter.Describe(desc) || !Is_Recordable(desc) || width <= 0 || height <= 0) {
		Note_Undescribed(typeid(blitter).name());
		return(false);
	}
	// A cached image is read from the atlas at the clipped corner, so no colour indices are copied.
	std::int64_t const image = Atlas_Image();
	std::int64_t atlas = -1;
	int pitch = 0;
	if (image >= 0) {
		BlitRecordSource const & source = Blit_Record_Source;
		atlas = image + (std::int64_t)source.Top * source.Width + leftmargin;
		pitch = source.Width;
	}
	GpuBlit & blit = Add_Blit(desc, x, y, width, height, z, zfraction, znumerator, zshape != NULL ? 0 : zdenominator, zwrap, alpha, atlas, pitch);
	_LockedBlits++;
	Mark_Lock_Recorded();
	if (image < 0) {
		Decode_RLE_Rows(&_List.PixelArena[blit.Pixels], rows, leftmargin, width, height);
	}
	if (zshape != NULL) {
		Add_Z_Shape(blit, zshape, zshapepitch, width, height);
	}
	return(_Render);
}


static bool Record_Bit(Surface const & dest, Blitter const & blitter, int x, int y, int width, int height, unsigned char const * pixels, int pitch, int z, int zfraction, int znumerator, int zdenominator, int zwrap, int alpha)
{
	if (&dest != _Target) {
		return(false);
	}
	BlitDesc desc;
	if (!blitter.Describe(desc) || !Is_Recordable(desc) || width <= 0 || height <= 0) {
		Note_Undescribed(typeid(blitter).name());
		return(false);
	}
	// A picture in registered shape memory is read from the atlas at the clipped corner, as an RLE frame is.
	bool const rendered = VoxelDrawBuffer != NULL && pixels >= VoxelDrawBuffer && pixels < VoxelDrawBuffer + VOXEL_BITMAP_WIDTH * VOXEL_BITMAP_HEIGHT;
	std::int64_t const image = _PendingPart < 0 && !rendered ? Atlas_Bit_Image() : -1;
	if (image >= 0) {
		BlitRecordSource const & source = Blit_Record_Source;
		Add_Blit(desc, x, y, width, height, z, zfraction, znumerator, zdenominator, zwrap, alpha, image + (std::int64_t)source.Top * source.Width + source.Left, source.Width);
		_LockedBlits++;
		Mark_Lock_Recorded();
		return(_Render);
	}
	GpuBlit & blit = Add_Blit(desc, x, y, width, height, z, zfraction, znumerator, zdenominator, zwrap, alpha);
	_LockedBlits++;
	Mark_Lock_Recorded();
	if (_PendingPart >= 0) {
		GpuVoxelPart const & part = _List.Voxels[_PendingPart];
		unsigned char const * const base = part.Scratch ? _ScratchBase : VoxelDrawBuffer;
		int const source_width = part.Scratch ? _ScratchWidth : VOXEL_BITMAP_WIDTH;
		int const source_size = part.Scratch ? _ScratchWidth * _ScratchHeight : VOXEL_BITMAP_WIDTH * VOXEL_BITMAP_HEIGHT;
		if (base != NULL && pixels >= base && pixels < base + source_size) {
			blit.Voxel = _PendingPart;
			blit.Cloaked = _PendingCloaked;
			blit.Predator = _PendingPredator;
			blit.VoxelX = (int)(pixels - base) % source_width - part.Area.X;
			blit.VoxelY = (int)(pixels - base) / source_width - part.Area.Y;
			_PartShown = true;
			if (_Render) {
				// The software did not render the image; the GPU draws it, and the fallback renders it if needed.
				_List.PixelArena.resize(blit.Pixels);
				blit.NoPixels = true;
				return(true);
			}
		}
	}
	unsigned char * out = &_List.PixelArena[blit.Pixels];
	for (int r = 0; r < height; r++) {
		std::memcpy(out + r * width, pixels + r * pitch, width);
	}
	return(_Render);
}


static unsigned short Blend(GpuBlit const & blit, unsigned short dest, unsigned char index, unsigned short alpha)
{
	BlitDesc const & desc = blit.Desc;
	if (desc.Kind == BlitDesc::DARKEN) {
		return((unsigned short)((dest >> 1) & desc.Mask));
	}
	unsigned short band = 0;
	if (desc.AlphaRemap != NULL) {
		band = desc.AlphaRemap->Get_Table(blit.AlphaLevel)[alpha];
	}
	unsigned short const source = desc.Translator[index | band];
	switch (desc.Kind) {
		case BlitDesc::LUCENT50:
			return((unsigned short)(((dest >> 1) & desc.Mask) + ((source >> 1) & desc.Mask)));
		case BlitDesc::LUCENT25: {
			unsigned short const quarter = (unsigned short)((source >> 2) & desc.Mask);
			return((unsigned short)(((dest >> 2) & desc.Mask) + quarter + quarter + quarter));
		}
		case BlitDesc::LUCENT75: {
			unsigned short const quarter = (unsigned short)((dest >> 2) & desc.Mask);
			return((unsigned short)(quarter + quarter + quarter + ((source >> 2) & desc.Mask)));
		}
		default:
			return(source);
	}
}


// The picture pixel at (x, y), or NULL when the point lies outside the area the picture covers.
static unsigned short * Picture_At(std::vector<unsigned short> & picture, int x, int y)
{
	if (!_Area.Is_Point_Within(Point2D(x, y))) {
		return(NULL);
	}
	return(&picture[(y - _Area.Y) * _Area.Width + (x - _Area.X)]);
}


// Brightens the picture under a spot light the way Brighten_Color does, each enabled channel by
// its own value times the shape's over 256.
static void Replay_Brighten(GpuBlit const & blit, std::vector<unsigned short> & picture)
{
	unsigned char const * shape = blit.InAtlas ? &_Atlas.Bytes[blit.Pixels] : &_List.PixelArena[blit.Pixels];
	for (int r = 0; r < blit.Height; r++) {
		for (int i = 0; i < blit.Width; i++) {
			int const x = blit.X + i;
			int const y = blit.Y + r;
			int const multiplier = shape[r * blit.Pitch + i];
			unsigned short * const target = Picture_At(picture, x, y);
			if (multiplier == 0 || target == NULL) {
				continue;
			}
			unsigned short & pixel = *target;
			RGBClass const rgb = DSurface::Deconstruct_Hicolor_Pixel(pixel);
			int red = rgb.Get_Red();
			int green = rgb.Get_Green();
			int blue = rgb.Get_Blue();
			if (!(blit.Brighten & SpotLightClass::DISABLE_RED)) red = std::min(255, red + ((red * multiplier) >> 8));
			if (!(blit.Brighten & SpotLightClass::DISABLE_GREEN)) green = std::min(255, green + ((green * multiplier) >> 8));
			if (!(blit.Brighten & SpotLightClass::DISABLE_BLUE)) blue = std::min(255, blue + ((blue * multiplier) >> 8));
			pixel = (unsigned short)DSurface::Build_Hicolor_Pixel(red, green, blue);
		}
	}
}


// Moves the picture under an ion blast the way IonBlastClass::Draw_It does.
static void Replay_Ion_Blast(GpuBlit const & blit, std::vector<unsigned short> & picture)
{
	unsigned char const * const shifts = &_List.PixelArena[blit.Pixels];
	std::vector<unsigned short> const before = picture;
	for (int r = 0; r < blit.Height; r++) {
		unsigned short const wave = (unsigned short)(blit.ZFirst - r);
		for (int i = 0; i < blit.Width; i++) {
			int const x = blit.X + i;
			int const y = blit.Y + r;
			int const shift = shifts[r * blit.Width + i];
			unsigned short * const target = Picture_At(picture, x, y);
			if (shift == 0 || target == NULL || x - _Area.X >= blit.Tint[0] || y + shift - _Area.Y >= std::min(blit.Tint[1], _Area.Height)) {
				continue;
			}
			if (*DepthBuffer->Get_Buffer_Offset(Point2D(x, y - DepthBuffer->Get_Bounds().Y + blit.ZFraction)) > wave) {
				*target = before[(y + shift - _Area.Y) * _Area.Width + (x - _Area.X)];
			}
		}
	}
}


static void Replay_Line(GpuBlit const & blit, std::vector<unsigned short> & picture)
{
	if (blit.LineKind == GPU_LINE_ION) {
		Replay_Ion_Blast(blit, picture);
		return;
	}
	unsigned char const * values = &_List.PixelArena[blit.Pixels];
	if (blit.LineKind == GPU_LINE_SONIC) {
		// The wave lifts its pixels from the picture as it stood before the wave, as the GPU does.
		std::vector<unsigned short> const before = picture;
		FacingType const facing = (FacingType)(blit.Line & 7);
		for (int r = 0; r < blit.Height; r++) {
			for (int i = 0; i < blit.Width; i++) {
				int const x = blit.X + i;
				int const y = blit.Y + r;
				int const value = values[r * blit.Width + i];
				if (value == 0 || !_Area.Is_Point_Within(Point2D(x, y))) {
					continue;
				}
				Point2D const shift = WaveClass::Sonic_Shift(value - 1, facing);
				Point2D source(x, y);
				if (_Area.Is_Point_Within(Point2D(x + shift.X, y + shift.Y))) {
					source = Point2D(x + shift.X, y + shift.Y);
				}
				unsigned short const color = before[(source.Y - _Area.Y) * _Area.Width + (source.X - _Area.X)];
				unsigned short & out = picture[(y - _Area.Y) * _Area.Width + (x - _Area.X)];
				if (blit.Line >= GPU_WAVE_CUSTOM) {
					out = WaveClass::Custom_Tint(color, blit.Fade + (value - 1) * 8, blit.Tint);
				} else {
					out = WaveClass::Sonic_Tint(color, value - 1, blit.Line >= 8);
				}
			}
		}
		return;
	}
	for (int r = 0; r < blit.Height; r++) {
		for (int i = 0; i < blit.Width; i++) {
			int const x = blit.X + i;
			int const y = blit.Y + r;
			int const value = values[r * blit.Width + i];
			unsigned short * const target = Picture_At(picture, x, y);
			if (value == 0 || target == NULL) {
				continue;
			}
			unsigned short & pixel = *target;
			int const red = (blit.Line >> 16) & 0xFF;
			int const green = (blit.Line >> 8) & 0xFF;
			int const blue = blit.Line & 0xFF;
			if (blit.LineKind == GPU_LINE_SHADED) {
				pixel = DSurface::Shade_Line_Pixel(pixel, (unsigned)blit.Line, value, blit.Fade);
			} else if (blit.LineKind == GPU_LINE_ADDITIVE) {
				pixel = DSurface::Add_Beam_Light(pixel, (value * red) >> 7, (value * green) >> 7, (value * blue) >> 7);
			} else {
				// The software line blends each pixel from its neighbour's colour on some slopes; this
				// blends it from its own.
				int const cov = AlphaBuffer != NULL ? *AlphaBuffer->Get_Buffer_Offset(Point2D(x, y - AlphaBuffer->Get_Bounds().Y)) : 0;
				int const weight = DSurface::Antialiased_Line_Weight(value - 1);
				int const back = DSurface::Antialiased_Line_Weight(256 - (value - 1));
				RGBClass const under = DSurface::Deconstruct_Hicolor_Pixel(pixel);
				int r = under.Get_Red();
				int g = under.Get_Green();
				int b = under.Get_Blue();
				if (blit.Fade & GPU_LINE_RED) r = std::min(255, (cov * (red * weight + r * back)) >> 15);
				if (blit.Fade & GPU_LINE_GREEN) g = std::min(255, (cov * (green * weight + g * back)) >> 15);
				if (blit.Fade & GPU_LINE_BLUE) b = std::min(255, (cov * (blue * weight + b * back)) >> 15);
				pixel = (unsigned short)DSurface::Build_Hicolor_Pixel(r, g, b);
			}
		}
	}
}


// Draws the list over picture, which holds the area's pixels, the way the software blitters do.
static void Replay(std::vector<unsigned short> & picture)
{
	for (GpuBlit const & blit : _List.Blits) {
		GpuBlitClass const blitclass = blit.Class();
		if (blitclass == GPU_BLIT_FILL && blit.Slant != 0) {
			int x0, y0, x1, y1;
			LineStrip const strip = blit.Slant_Strip(x0, y0, x1, y1);
			for (int index = strip.First; index < strip.First + strip.Count; index++) {
				int x, y;
				Line_Pixel(x0, y0, x1, y1, index, x, y);
				if (unsigned short * const target = Picture_At(picture, x, y)) {
					*target = (unsigned short)blit.Colour;
				}
			}
			continue;
		}
		if (blitclass == GPU_BLIT_FILL) {
			Rect const fill = Intersect(_Area, Rect(blit.X, blit.Y, blit.Width, blit.Height));
			for (int y = fill.Y; y < fill.Y + fill.Height; y++) {
				for (int x = fill.X; x < fill.X + fill.Width; x++) {
					picture[(y - _Area.Y) * _Area.Width + (x - _Area.X)] = (unsigned short)blit.Colour;
				}
			}
			continue;
		}
		if (blitclass == GPU_BLIT_LIGHT) {
			Replay_Brighten(blit, picture);
			continue;
		}
		if (blitclass == GPU_BLIT_LINE) {
			Replay_Line(blit, picture);
			continue;
		}
		unsigned char const * pixels = blit.InAtlas ? &_Atlas.Bytes[blit.Pixels] : &_List.PixelArena[blit.Pixels];
		for (int r = 0; r < blit.Height; r++) {
			int const y = blit.Y + r;
			if (y < _Area.Y || y >= _Area.Y + _Area.Height) {
				continue;
			}
			int z = blit.ZFirst;
			if (blit.ZDenominator != 0) {
				z += blit.ZWrap * ((blit.ZFraction + r * blit.ZDenominator) / blit.ZNumerator);
			}
			unsigned short * zp = NULL;
			if (blit.Desc.ZRead && DepthBuffer != NULL) {
				zp = DepthBuffer->Get_Buffer_Offset(Point2D(blit.X, y - DepthBuffer->Get_Bounds().Y));
			}
			unsigned short * ap = NULL;
			if (blit.Desc.AlphaRemap != NULL && AlphaBuffer != NULL) {
				ap = AlphaBuffer->Get_Buffer_Offset(Point2D(blit.X, y - AlphaBuffer->Get_Bounds().Y));
			}
			for (int i = 0; i < blit.Width; i++) {
				unsigned char const index = pixels[r * blit.Pitch + i];
				int const x = blit.X + i;
				bool visible = index != 0 && x >= _Area.X && x < _Area.X + _Area.Width;
				if (visible && zp != NULL) {
					int const offset = blit.ZShape >= 0 ? _List.ZShapeArena[blit.ZShape + r * blit.Width + i] : 0;
					visible = (z - offset) < (int)*zp;
				}
				if (visible) {
					unsigned short & dest = picture[(y - _Area.Y) * _Area.Width + (x - _Area.X)];
					dest = Blend(blit, dest, index, ap != NULL ? *ap : 0);
				}
				if (zp != NULL) {
					zp = DepthBuffer->Wrap_Overflow(zp + 1);
				}
				if (ap != NULL) {
					ap = AlphaBuffer->Wrap_Overflow(ap + 1);
				}
			}
		}
	}
}


// Unwraps the ring buffer's values under the area into rows; a missing buffer reads as zero.
template<class T>
static void Read_Ring(T * buffer, std::vector<unsigned short> & values)
{
	if (buffer == NULL) {
		values.assign((std::size_t)_Area.Width * _Area.Height, 0);
		return;
	}
	values.resize((std::size_t)_Area.Width * _Area.Height);
	for (int r = 0; r < _Area.Height; r++) {
		unsigned short * p = buffer->Get_Buffer_Offset(Point2D(_Area.X, _Area.Y + r - buffer->Get_Bounds().Y));
		unsigned short * out = &values[(std::size_t)r * _Area.Width];
		int left = _Area.Width;
		while (left > 0) {
			int const run = std::min(left, (int)(buffer->Get_Buffer_End() - p));
			std::memcpy(out, p, run * sizeof(unsigned short));
			out += run;
			left -= run;
			p = buffer->Wrap_Overflow(p + run);
		}
	}
}


// The ring of a watched tile layer's block, starting at the top left pixel of area.
static GpuRing Tile_Layer_Ring(DSurface const & tiles, Rect const & area)
{
	int const stride = tiles.Stride() / (int)sizeof(unsigned short);
	unsigned short const * const block = (unsigned short const *)tiles.Get_Block();
	int const start = (int)((unsigned short const *)tiles.Get_Buffer() - block) + area.Y * stride + area.X;
	return(GpuRing{ block, stride, (int)(tiles.Get_Block_Size() / tiles.Stride()), start, &tiles.Written_Rects() });
}


void GpuDraw_Preload_Tile_Layer(DSurface const & tiles)
{
	if (tiles.Get_Block() != NULL) {
		GpuMap_Preload_Base(Tile_Layer_Ring(tiles, Rect()));
	}
}


// The ring buffer as it is stored, for the GPU to read in place; a missing buffer reads as zeros
// held in fallback.
template<class T>
static GpuRing Ring_Of(T * buffer, std::vector<unsigned short> & fallback)
{
	if (buffer == NULL) {
		fallback.assign((std::size_t)_Area.Width * _Area.Height, 0);
		return(GpuRing{ fallback.data(), _Area.Width, _Area.Height, 0 });
	}
	int const width = (int)buffer->Get_Buffer_Width();
	int const height = buffer->Get_Buffer_Rows();
	unsigned short const * start = buffer->Get_Buffer_Start();
	unsigned short const * first = buffer->Get_Buffer_Offset(Point2D(_Area.X, _Area.Y - buffer->Get_Bounds().Y));
	return(GpuRing{ start, width, height, (int)(first - start), &buffer->Written });
}


static bool Read_Area(Surface & surface, Rect const & area, std::vector<unsigned short> & pixels)
{
	pixels.resize((std::size_t)area.Width * area.Height);
	SurfaceLock lock(surface, Point2D(area.X, area.Y));
	char const * base = lock.As<char const>();
	if (base == NULL) {
		return(false);
	}
	for (int r = 0; r < area.Height; r++) {
		std::memcpy(&pixels[(std::size_t)r * area.Width], base + r * surface.Stride(), area.Width * sizeof(unsigned short));
	}
	return(true);
}


// Copies row into copy when the two differ, and sets changed to 1 in that case.
static void Sync_Row(void * copy, void const * row, std::size_t bytes, unsigned char & changed)
{
	if (!Bytes_Equal(copy, row, bytes)) {
		std::memcpy(copy, row, bytes);
		changed = 1;
	}
}


// Brings pixels up to the area's pixels, flagging in changed each row that differed; a picture of
// another size is read whole with every row flagged. With written, the byte ranges of the surface
// written since pixels last matched it, only the rows they touch are compared.
static bool Read_Changes(Surface & surface, Rect const & area, std::vector<unsigned short> & pixels, std::vector<unsigned char> & changed, std::vector<std::pair<std::size_t, std::size_t>> const * written = NULL)
{
	std::size_t const width = (std::size_t)area.Width;
	if (pixels.size() != width * area.Height || (int)changed.size() != area.Height) {
		changed.assign(area.Height, 1);
		return(Read_Area(surface, area, pixels));
	}
	static std::vector<unsigned char> touched;
	if (written != NULL) {
		touched.assign(area.Height, 0);
		std::size_t const stride = (std::size_t)surface.Stride();
		for (auto const & run : *written) {
			int const first = std::max(0, (int)(run.first / stride) - area.Y);
			int const end = std::min(area.Height, (int)((run.second + stride - 1) / stride) - area.Y);
			for (int r = first; r < end; r++) {
				touched[r] = 1;
			}
		}
	}
	SurfaceLock lock(surface, Point2D(area.X, area.Y));
	char const * base = lock.As<char const>();
	if (base == NULL) {
		return(false);
	}
	for (int r = 0; r < area.Height; r++) {
		if (written != NULL && touched[r] == 0) {
			continue;
		}
		void const * row = base + r * surface.Stride();
		Sync_Row(&pixels[r * width], row, width * sizeof(unsigned short), changed[r]);
	}
	return(true);
}


// Brings values up to the plane under area, flagging in changed each row that differed; the part
// of area outside the plane reads as zero. lit keeps a byte per row of values that is zero only
// where that row is all zero.
static void Read_Plane(EmissivePlane const & plane, Rect const & area, std::vector<unsigned char> & values, std::vector<unsigned char> & changed, std::vector<unsigned char> & lit)
{
	std::size_t const width = (std::size_t)area.Width;
	if (values.size() != width * area.Height || (int)changed.size() != area.Height || (int)lit.size() != area.Height) {
		values.assign(width * area.Height, 0);
		changed.assign(area.Height, 1);
		lit.assign(area.Height, 0);
	}
	int const left = std::max(area.X, 0);
	int const right = std::min(area.X + area.Width, plane.Width);
	if (left == area.X && right == area.X + area.Width && area.Y >= 0 && area.Y + area.Height <= plane.Height) {
		for (int r = 0; r < area.Height; r++) {
			unsigned char * copy = &values[r * width];
			if (!Emissive_Row_Lit(plane, area.Y + r)) {
				if (lit[r] != 0) {
					std::memset(copy, 0, width);
					changed[r] = 1;
					lit[r] = 0;
				}
				continue;
			}
			lit[r] = 1;
			unsigned char const * row = plane.Pixels + (std::size_t)(area.Y + r) * plane.Pitch + area.X;
			Sync_Row(copy, row, width, changed[r]);
		}
		return;
	}
	std::vector<unsigned char> row(width);
	for (int r = 0; r < area.Height; r++) {
		int const y = area.Y + r;
		std::fill(row.begin(), row.end(), 0);
		if (y >= 0 && y < plane.Height && left < right) {
			std::memcpy(&row[left - area.X], plane.Pixels + (std::size_t)y * plane.Pitch + left, right - left);
		}
		unsigned char * copy = &values[r * width];
		lit[r] = 1;
		Sync_Row(copy, row.data(), width, changed[r]);
	}
}


// Whether two tile rows of TileGridClass::TileWidth bytes, or count bytes at the right edge, are the same.
static bool Tile_Row_Equal(unsigned char const * a, unsigned char const * b, std::size_t count)
{
#if defined(_MSC_VER) || defined(__SSE2__)
	if (count == 32) {
		__m128i const low = _mm_xor_si128(_mm_loadu_si128((__m128i const *)a), _mm_loadu_si128((__m128i const *)b));
		__m128i const high = _mm_xor_si128(_mm_loadu_si128((__m128i const *)(a + 16)), _mm_loadu_si128((__m128i const *)(b + 16)));
		return(_mm_movemask_epi8(_mm_cmpeq_epi8(_mm_or_si128(low, high), _mm_setzero_si128())) == 0xFFFF);
	}
#endif
	return(Bytes_Equal(a, b, count));
}


// Brings values up to the plane under area as Read_Plane does, and marks in tiles each tile whose values
// changed. A tile grid or a values copy of another size is made again with every tile marked.
static void Read_Plane_Tiles(EmissivePlane const & plane, Rect const & area, std::vector<unsigned char> & values, TileGridClass & tiles, std::vector<unsigned char> & lit)
{
	std::size_t const width = (std::size_t)area.Width;
	int const tilewidth = TileGridClass::TileWidth;
	if (values.size() != width * area.Height || (int)lit.size() != area.Height || tiles.Tiles_X() != (area.Width + tilewidth - 1) / tilewidth
		|| tiles.Tiles_Y() != (area.Height + TileGridClass::TileHeight - 1) / TileGridClass::TileHeight) {
		values.assign(width * area.Height, 0);
		lit.assign(area.Height, 0);
		tiles.Resize(area.Width, area.Height);
		tiles.Mark_All();
	}
	int const left = std::max(area.X, 0);
	int const right = std::min(area.X + area.Width, plane.Width);
	bool const inside = left == area.X && right == area.X + area.Width && area.Y >= 0 && area.Y + area.Height <= plane.Height;
	static std::vector<unsigned char> padded;
	for (int r = 0; r < area.Height; r++) {
		int const y = area.Y + r;
		unsigned char * copy = &values[r * width];
		std::uint8_t * const marks = tiles.Row(r / TileGridClass::TileHeight);
		unsigned char const * row = NULL;
		if (inside) {
			if (Emissive_Row_Lit(plane, y)) {
				row = plane.Pixels + (std::size_t)y * plane.Pitch + area.X;
			}
		} else {
			padded.assign(width, 0);
			if (y >= 0 && y < plane.Height && left < right) {
				std::memcpy(&padded[left - area.X], plane.Pixels + (std::size_t)y * plane.Pitch + left, right - left);
			}
			row = padded.data();
		}
		if (row == NULL) {
			if (lit[r] != 0) {
				for (std::size_t x = 0; x < width; x += tilewidth) {
					std::size_t const count = std::min<std::size_t>(tilewidth, width - x);
					if (!Bytes_Are_Zero(copy + x, count)) {
						std::memset(copy + x, 0, count);
						marks[x / tilewidth] = 1;
					}
				}
				lit[r] = 0;
			}
			continue;
		}
		lit[r] = 1;
		if (Bytes_Equal(copy, row, width)) {
			continue;
		}
		for (std::size_t x = 0; x < width; x += tilewidth) {
			std::size_t const count = std::min<std::size_t>(tilewidth, width - x);
			if (!Tile_Row_Equal(copy + x, row + x, count)) {
				std::memcpy(copy + x, row + x, count);
				marks[x / tilewidth] = 1;
			}
		}
	}
}


static void Write_Area(Surface & surface, Rect const & area, std::vector<unsigned short> const & pixels)
{
	SurfaceLock lock(surface, Point2D(area.X, area.Y));
	char * base = lock.As<char>();
	if (base == NULL) {
		return;
	}
	for (int r = 0; r < area.Height; r++) {
		std::memcpy(base + r * surface.Stride(), &pixels[(std::size_t)r * area.Width], area.Width * sizeof(unsigned short));
	}
}


/// <summary>
/// Records a spot light that brightens dest, clipped to clip and the surface, by the 8-bit shape. True
/// means the GPU draws it and the caller must not touch the surface.
/// </summary>
bool GpuDraw_Brighten(Surface const & surface, Rect const & clip, Rect const & dest, Surface & shape, int disable)
{
	if (&surface != _Target) {
		return(false);
	}
	Rect const area = Intersect(Intersect(clip, surface.Get_Rect()), dest);
	if (!area.Is_Valid()) {
		return(_Render);
	}
	unsigned char const * const whole = (unsigned char const *)shape.Lock();
	if (whole == NULL) {
		return(false);
	}
	int const pitch = shape.Stride();
	Point2D const corner(area.X - dest.X, area.Y - dest.Y);
	// The atlas holds each light shape whole, and a light's blit reads its clipped part.
	std::int64_t const image = Atlas_Plain_Image(whole, pitch, shape.Get_Width(), shape.Get_Height());
	GpuBlit & blit = Add_Special_Blit(area.X, area.Y, area.Width, area.Height, image < 0);
	if (image >= 0) {
		blit.InAtlas = true;
		blit.Pixels = (std::uint32_t)(image + (std::int64_t)corner.Y * shape.Get_Width() + corner.X);
		blit.Pitch = shape.Get_Width();
	} else {
		unsigned char * out = &_List.PixelArena[blit.Pixels];
		for (int r = 0; r < area.Height; r++) {
			std::memcpy(out + r * area.Width, whole + (std::size_t)(corner.Y + r) * pitch + corner.X, area.Width);
		}
	}
	shape.Unlock();
	blit.Brighten = disable;
	return(_Render);
}


bool GpuDraw_Ion_Blast(Surface const & surface, Rect const & dest, unsigned char const * shifts, int depth)
{
	if (&surface != _Target || DepthBuffer == NULL) {
		return(false);
	}
	_Locks--;
	Mark_Lock_Recorded();
	GpuBlit & blit = Add_Special_Blit(dest.X, dest.Y, dest.Width, dest.Height, true);
	blit.Line = 0;
	blit.LineKind = GPU_LINE_ION;
	blit.ZFirst = depth;
	// The blast reads the depth of the surface row as a row of the view, and keeps the pixels it takes inside a
	// rectangle of the view's size at the surface's corner.
	blit.ZFraction = DepthBuffer->Get_Bounds().Y;
	blit.Tint[0] = TacticalRect.Width - _Area.X;
	blit.Tint[1] = TacticalRect.Height - _Area.Y;
	std::memcpy(&_List.PixelArena[blit.Pixels], shifts, (std::size_t)dest.Width * dest.Height);
	return(_Render);
}


struct LinePixel
{
	int X;
	int Y;
	int Value;
};

static std::vector<LinePixel> _LinePixels;
static GpuLineKind _LineKind = GPU_LINE_SHADED;
static int _LineColour = -1;
static int _LineFade = 256;
static int _LineTint[6] = {};


bool GpuDraw_Is_Rendering(Surface const & surface)
{
	return(_Render && &surface == _Target);
}


bool GpuDraw_Is_Recording(Surface const & surface)
{
	return(&surface == _Target);
}


static void Start_Line_Pixels(GpuLineKind kind, int colour, int extra, int const * tint)
{
	_LinePixels.clear();
	_LineKind = kind;
	_LineColour = colour + (tint != NULL ? GPU_WAVE_CUSTOM : 0);
	_LineFade = extra;
	std::fill(_LineTint, _LineTint + 6, 0);
	if (tint != NULL) {
		std::copy(tint, tint + 6, _LineTint);
	}
}


/// <summary>
/// Starts recording a line that surface has just been locked for; the lock is not counted as an
/// unsupported draw. Returns false when surface is not the recorded target.
/// </summary>
bool GpuDraw_Line_Begin(Surface const & surface, GpuLineKind kind, int colour, int extra, int const * tint)
{
	if (&surface != _Target) {
		return(false);
	}
	_Locks--;
	Mark_Lock_Recorded();
	Start_Line_Pixels(kind, colour, extra, tint);
	return(true);
}


/// <summary>
/// Accounts for the lock a text print has just taken on surface, whose glyph runs go to GpuDraw_Fill; the lock is not
/// counted as an unsupported draw. Returns false when surface is not the recorded target.
/// </summary>
bool GpuDraw_Text_Begin(Surface const & surface)
{
	if (&surface != _Target) {
		return(false);
	}
	_Locks--;
	Mark_Lock_Recorded();
	return(true);
}


bool GpuDraw_Line_Pixel(int x, int y, int value)
{
	if (value > 0) {
		_LinePixels.push_back(LinePixel{ x, y, std::min(value, 255) });
	}
	return(_Render);
}


/// <summary>
/// Ends the line GpuDraw_Line_Begin started, adding its pixels to the list in runs of up to 64 so
/// each run's rectangle stays small. A sonic wave is added as one run, because the GPU copies the
/// target once for each.
/// </summary>
void GpuDraw_Line_End(void)
{
	std::size_t const RUN = _LineKind == GPU_LINE_SONIC ? std::max<std::size_t>(_LinePixels.size(), 1) : 64;
	for (std::size_t first = 0; first < _LinePixels.size(); first += RUN) {
		std::size_t const last = std::min(first + RUN, _LinePixels.size());
		int left = _LinePixels[first].X;
		int top = _LinePixels[first].Y;
		int right = left;
		int bottom = top;
		for (std::size_t i = first; i < last; i++) {
			left = std::min(left, _LinePixels[i].X);
			right = std::max(right, _LinePixels[i].X);
			top = std::min(top, _LinePixels[i].Y);
			bottom = std::max(bottom, _LinePixels[i].Y);
		}
		GpuBlit & blit = Add_Special_Blit(left, top, right - left + 1, bottom - top + 1, true);
		if (_LineKind == GPU_LINE_GLOW) {
			blit.Brighten = 0;
		} else {
			blit.Line = _LineColour;
			blit.LineKind = _LineKind;
			blit.Fade = _LineFade;
			std::copy(_LineTint, _LineTint + 6, blit.Tint);
		}
		unsigned char * out = &_List.PixelArena[blit.Pixels];
		std::memset(out, 0, (std::size_t)blit.Width * blit.Height);
		for (std::size_t i = first; i < last; i++) {
			out[(_LinePixels[i].Y - top) * blit.Width + (_LinePixels[i].X - left)] = (unsigned char)_LinePixels[i].Value;
		}
	}
	_LinePixels.clear();
}


static bool Record_Plain_Line(Surface const & surface, int color, std::vector<Point2D> const & pixels)
{
	if (!GpuDraw_Line_Begin(surface, GPU_LINE_SHADED, (unsigned short)color, 256)) {
		return(false);
	}
	for (Point2D const & pixel : pixels) {
		GpuDraw_Line_Pixel(pixel.X, pixel.Y, 127);
	}
	GpuDraw_Line_End();
	return(_Render);
}


// Adds the pixels first to last - 1 of a sloped line as plain line pixels.
static void Add_Line_Pixels(int colour, Point2D const & start, Point2D const & end, int first, int last)
{
	Start_Line_Pixels(GPU_LINE_SHADED, colour, 256, NULL);
	for (int index = first; index < last; index++) {
		int x, y;
		Line_Pixel(start.X, start.Y, end.X, end.Y, index, x, y);
		GpuDraw_Line_Pixel(x, y, 127);
	}
	GpuDraw_Line_End();
}


// Records a sloped line as one slanted fill over its strip, with the few pixels before and after the strip as
// line pixels, so a long line takes no room in the pixel arena.
static bool Record_Sloped_Line(Surface const & surface, int color, Point2D const & start, Point2D const & end, bool & drawn)
{
	LineStrip strip;
	if (&surface != _Target || !Line_Strip(start.X, start.Y, end.X, end.Y, strip)) {
		return(false);
	}
	_Locks--;
	Mark_Lock_Recorded();
	Add_Line_Pixels(color, start, end, 0, strip.First);
	GpuBlit & blit = Add_Special_Blit(start.X, std::min(start.Y, end.Y), end.X - start.X + 1, std::abs(end.Y - start.Y) + 1, false);
	blit.Colour = (unsigned short)color;
	blit.Slant = end.Y > start.Y ? 1 : -1;
	Add_Line_Pixels(color, start, end, strip.First + strip.Count, Line_Pixel_Count(start.X, start.Y, end.X, end.Y));
	drawn = _Render;
	return(true);
}


// The passes that fell back to software since GpuDraw_Log_Fallbacks was last called, by reason.
static std::map<std::string, int> _FallbacksSinceLog;

// Logs a GPU_RENDER line every 600 passes: how many the GPU drew, how many fell back to software, with the count
// of each reason, and the voxel blits. Reason is why this pass fell back, or NULL for a pass the GPU drew.
static void Count_Render(char const * reason)
{
	static int _Drawn = 0;
	static int _Fallback = 0;
	static int _VoxelBlits = 0;
	static std::vector<std::pair<char const *, int>> _Reasons;
	if (reason == NULL) {
		_Drawn++;
	} else {
		_Fallback++;
		Slow_Draw_Note(SLOW_DRAW_FALLBACK, reason);
		_FallbacksSinceLog[reason]++;
		auto found = std::find_if(_Reasons.begin(), _Reasons.end(), [reason](auto const & counted) { return(std::strcmp(counted.first, reason) == 0); });
		if (found == _Reasons.end()) {
			found = _Reasons.insert(_Reasons.end(), std::make_pair(reason, 0));
		}
		found->second++;
	}
	_VoxelBlits += (int)std::count_if(_List.Blits.begin(), _List.Blits.end(), [](GpuBlit const & blit) { return(blit.Voxel >= 0); });
	if (_Drawn + _Fallback >= 600) {
		std::string reasons;
		for (auto const & counted : _Reasons) {
			reasons += (reasons.empty() ? ": " : ", ") + std::string(counted.first) + " " + std::to_string(counted.second);
		}
		DebugString("GPU_RENDER frame %d drawn %d fallback %d voxels %d%s\n", Frame, _Drawn, _Fallback, _VoxelBlits, reasons.c_str());
		_Drawn = 0;
		_Fallback = 0;
		_VoxelBlits = 0;
		_Reasons.clear();
	}
}


// Copies the emissive mask the software drawers just wrote for part into its MaskReference.
static void Copy_Voxel_Mask(GpuVoxelPart & part)
{
	Rect const & area = part.Area;
	part.MaskReference.resize((std::size_t)area.Width * area.Height);
	int x = area.X, y = area.Y, width = area.Width, height = area.Height;
	VoxelDrawSystem::Clip_To_Buffer(x, y, width, height);
	for (int r = 0; r < height; r++) {
		std::memcpy(&part.MaskReference[(std::size_t)(y - area.Y + r) * area.Width + (x - area.X)], VoxelMaskBuffer + (y + r) * VOXEL_BITMAP_WIDTH + x, width);
	}
}


// Calls visit(x, y, mask) for each target pixel under the blit of a voxel part that has a MaskReference, with the
// part's mask value there, latest blit first, so the first visit of a pixel is the part drawn last over it.
template <class Visit>
static void For_Each_Voxel_Mask_Pixel(Visit visit)
{
	for (auto blit = _List.Blits.rbegin(); blit != _List.Blits.rend(); ++blit) {
		if (blit->Voxel < 0 || _List.Voxels[blit->Voxel].MaskReference.empty()) {
			continue;
		}
		GpuVoxelPart const & part = _List.Voxels[blit->Voxel];
		for (int r = 0; r < blit->Height; r++) {
			unsigned char const * values = &part.MaskReference[(std::size_t)(blit->VoxelY + r) * part.Area.Width + blit->VoxelX];
			for (int c = 0; c < blit->Width; c++) {
				visit(blit->X + c, blit->Y + r, values[c]);
			}
		}
	}
}


// The part's pixels as the software composes them: each piece is rendered into the voxel buffer, and its
// drawn pixels replace those below, through the scratch surface's colour translation for a composite.
static std::vector<unsigned char> Render_Part(GpuVoxelPart const & part)
{
	std::vector<unsigned char> image((std::size_t)part.Area.Width * part.Area.Height, 0);
	unsigned char const * const translator = part.Scratch && EightBitDrawer != NULL ? (unsigned char const *)EightBitDrawer->Get_Translate_Table() : NULL;
	for (GpuVoxelPiece const & piece : part.Pieces) {
		std::memcpy(VoxelNormalTranslateTable, piece.Prepared->Lighting, sizeof(piece.Prepared->Lighting));
		VoxelDrawSystem::Clear_Buffer();
		for (VoxelShadowRenderStruct shadow : piece.Prepared->Scene.Shadows) {
			Vector3 center = piece.Prepared->Scene.Center;
			shadow.VoxLib->Render_Shadow(shadow, center);
		}
		for (VoxelRenderStruct object : piece.Prepared->Scene.Objects) {
			Vector3 center = piece.Prepared->Scene.Center;
			object.VoxLib->Render_Object(object, center);
		}
		Rect const & bounds = piece.Prepared->Scene.Region.Bounds;
		Rect const covered = Intersect(Rect(piece.Dest.X, piece.Dest.Y, bounds.Width, bounds.Height), part.Area);
		for (int y = covered.Y; y < covered.Y + covered.Height; y++) {
			for (int x = covered.X; x < covered.X + covered.Width; x++) {
				unsigned char const index = VoxelDrawBuffer[(bounds.Y + y - piece.Dest.Y) * VOXEL_BITMAP_WIDTH + bounds.X + x - piece.Dest.X];
				if (index != 0) {
					image[(std::size_t)(y - part.Area.Y) * part.Area.Width + x - part.Area.X] = translator != NULL ? translator[index] : index;
				}
			}
		}
	}
	return(image);
}


// Renders in software the images of the voxel blits that were left to the GPU, so a pass the GPU
// cannot draw can be drawn from the list.
static void Render_Voxel_Pixels(void)
{
	int rendered = -1;
	std::vector<unsigned char> image;
	for (GpuBlit & blit : _List.Blits) {
		if (!blit.NoPixels) {
			continue;
		}
		if (rendered != blit.Voxel) {
			image = Render_Part(_List.Voxels[blit.Voxel]);
			rendered = blit.Voxel;
			GpuVoxelPart & part = _List.Voxels[blit.Voxel];
			if (Emissive_Is_Enabled() && !part.Scratch) {
				Copy_Voxel_Mask(part);
			} else if (Emissive_Is_Enabled()) {
				// The software composite has no highlights, so the marks Mark_Composite_Mask left become 0.
				part.MaskReference.assign((std::size_t)part.Area.Width * part.Area.Height, 0);
			}
		}
		int const width = _List.Voxels[blit.Voxel].Area.Width;
		blit.Pixels = (std::uint32_t)_List.PixelArena.size();
		_List.PixelArena.resize(_List.PixelArena.size() + (std::size_t)blit.Width * blit.Height);
		for (int r = 0; r < blit.Height; r++) {
			std::memcpy(&_List.PixelArena[blit.Pixels + (std::size_t)r * blit.Width], &image[(std::size_t)(blit.VoxelY + r) * width + blit.VoxelX], blit.Width);
		}
		blit.NoPixels = false;
	}
}


// The emissive plane of the target while the pass lists its writes (docs/EMISSIVE_MASK.md); NULL when none.
static EmissivePlane * _MaskPlane = NULL;
// Set while _List.MaskOps holds writes that the target's plane does not show yet.
static bool _MaskListed = false;
// The maskcheck step: every listed write is also made at once, and _MaskBefore keeps the plane as the pass found it.
static bool _MaskCheck = false;
static std::vector<unsigned char> _MaskBefore;
// The passes the check compared and those that differed.
static int _MaskChecked = 0;
static int _MaskDiffered = 0;
static int _MaskEndedEarly = 0;


// Whether a rectangle lies inside the area the GPU draws.
// The count of listed writes when the last object draw began or ended: a write joins no write made before it, so
// that a draw's writes are its own.
static std::size_t _MaskJoinFloor = 0;


static bool Inside_Area(int x, int y, int width, int height)
{
	return(x >= _Area.X && y >= _Area.Y && x + width <= _Area.X + _Area.Width && y + height <= _Area.Y + _Area.Height);
}


// Lists a write. A one-pixel-high fill that continues the row of the fill before it, with the same value, joins it.
static void Add_Mask_Op(GpuMaskOp const & op)
{
	if (op.Kind == GPU_MASK_FILL && op.Height == 1 && _List.MaskOps.size() > _MaskJoinFloor) {
		GpuMaskOp & last = _List.MaskOps.back();
		if (last.Kind == GPU_MASK_FILL && last.Height == 1 && last.Y == op.Y && last.Value == op.Value && last.X + last.Width == op.X) {
			last.Width += op.Width;
			return;
		}
	}
	_List.MaskOps.push_back(op);
}


// Writes the strength at each pixel of a recorded RLE blit's shape that passes the depth test, as RLE_Blit does.
static void Apply_Mask_Shape(GpuMaskOp const & op, EmissivePlane & plane)
{
	GpuBlit const & blit = _List.Blits[op.Blit];
	if (op.Value != 0) {
		Emissive_Mark_Rows(plane, blit.Y, blit.Height, blit.X, blit.X + blit.Width);
	}
	unsigned char const * pixels = blit.InAtlas ? &_Atlas.Bytes[blit.Pixels] : &_List.PixelArena[blit.Pixels];
	for (int r = 0; r < blit.Height; r++) {
		int const y = blit.Y + r;
		// A row without a value already holds what a zero strength writes.
		if (op.Value == 0 && !Emissive_Row_Lit(plane, y)) {
			continue;
		}
		int z = blit.ZFirst;
		if (blit.ZDenominator != 0) {
			z += blit.ZWrap * ((blit.ZFraction + r * blit.ZDenominator) / blit.ZNumerator);
		}
		unsigned short * zp = NULL;
		if (op.Depth && DepthBuffer != NULL) {
			zp = DepthBuffer->Get_Buffer_Offset(Point2D(blit.X, y - DepthBuffer->Get_Bounds().Y));
		}
		signed char const * zshape = blit.ZShape >= 0 ? &_List.ZShapeArena[blit.ZShape + (std::size_t)r * blit.Width] : NULL;
		unsigned char const * row = pixels + (std::size_t)r * blit.Pitch;
		unsigned char * out = plane.Pixels + (std::size_t)y * plane.Pitch + blit.X;
		for (int i = 0; i < blit.Width; i++) {
			if (row[i] != 0 && (zp == NULL || (z - (zshape != NULL ? zshape[i] : 0)) < (int)*zp)) {
				out[i] = op.Value;
			}
			if (zp != NULL) {
				zp = DepthBuffer->Wrap_Overflow(zp + 1);
			}
		}
	}
}


// Makes one listed write on plane, which must not be deferred.
static void Apply_Mask_Op(GpuMaskOp const & op, EmissivePlane & plane)
{
	if (op.Kind == GPU_MASK_SHAPE) {
		Apply_Mask_Shape(op, plane);
	} else if (op.Kind == GPU_MASK_FILL) {
		Emissive_Fill_Rect(plane, op.X, op.Y, op.Width, op.Height, op.Value);
	} else {
		EmissivePlane values = { &_List.MaskValues[op.Values], op.Width, op.Height, op.Width };
		Emissive_Copy_Rect(plane, op.X, op.Y, values, 0, 0, op.Width, op.Height);
	}
}


// Makes the listed writes on plane in order. A write that was also made at once is made again, which leaves the same
// values, since every pixel ends with the last write that covers it.
static void Apply_Mask_Ops(EmissivePlane & plane)
{
	EmissivePlane const * const deferred = Emissive_Deferral.Plane;
	Emissive_Deferral.Plane = NULL;
	for (GpuMaskOp const & op : _List.MaskOps) {
		Apply_Mask_Op(op, plane);
	}
	Emissive_Deferral.Plane = deferred;
}


// Also makes a listed write at once when the GPU does not draw all of it, or while the check is on.
static void Apply_Now(GpuMaskOp const & op)
{
	if (_MaskCheck || !Inside_Area(op.X, op.Y, op.Width, op.Height)) {
		EmissivePlane const * const deferred = Emissive_Deferral.Plane;
		Emissive_Deferral.Plane = NULL;
		Apply_Mask_Op(op, *_MaskPlane);
		Emissive_Deferral.Plane = deferred;
	}
}


static void Defer_Fill(int x, int y, int width, int height, unsigned char value)
{
	GpuMaskOp const op = { GPU_MASK_FILL, x, y, width, height, -1, 0, value, false };
	Add_Mask_Op(op);
	Apply_Now(op);
}


// A copy keeps the source's values, which can change before the list is made; one value throughout is kept as a fill.
static void Defer_Copy(int x, int y, EmissivePlane const & source, int sourcex, int sourcey, int width, int height)
{
	auto const row = [&](int r) { return(source.Pixels + (std::size_t)(sourcey + r) * source.Pitch + sourcex); };
	unsigned char const first = Emissive_Row_Lit(source, sourcey) ? *row(0) : 0;
	bool same = true;
	for (int r = 0; same && r < height; r++) {
		same = Emissive_Row_Lit(source, sourcey + r) ? Bytes_Are_All(row(r), (std::size_t)width, first) : first == 0;
	}
	GpuMaskOp op = { GPU_MASK_FILL, x, y, width, height, -1, 0, first, false };
	if (!same) {
		op.Kind = GPU_MASK_VALUES;
		op.Values = (std::uint32_t)_List.MaskValues.size();
		op.Value = 0;
		_List.MaskValues.resize(_List.MaskValues.size() + (std::size_t)width * height);
		unsigned char * out = &_List.MaskValues[op.Values];
		for (int r = 0; r < height; r++) {
			if (Emissive_Row_Lit(source, sourcey + r)) {
				std::memcpy(out + (std::size_t)r * width, row(r), (std::size_t)width);
			} else {
				std::memset(out + (std::size_t)r * width, 0, (std::size_t)width);
			}
		}
	}
	Add_Mask_Op(op);
	Apply_Now(op);
}


// Makes every listed write and ends the listing for the rest of the pass.
static void Defer_Flush(void)
{
	Emissive_Deferral = EmissiveDeferral();
	if (_MaskListed && _MaskPlane != NULL) {
		Apply_Mask_Ops(*_MaskPlane);
		_MaskEndedEarly += _MaskCheck;
	}
	_List.MaskOps.clear();
	_List.MaskValues.clear();
	_MaskListed = false;
	_MaskJoinFloor = 0;
}


static bool Record_Mask(EmissivePlane const & plane, bool recorded, unsigned char strength, bool depth)
{
	if (!Emissive_Is_Deferred(plane)) {
		return(false);
	}
	// A blit the list does not hold writes the plane itself, after the writes listed before it.
	if (!recorded || _List.Blits.empty()) {
		Defer_Flush();
		return(false);
	}
	GpuBlit const & blit = _List.Blits.back();
	GpuMaskOp const op = { GPU_MASK_SHAPE, blit.X, blit.Y, blit.Width, blit.Height, (int)_List.Blits.size() - 1, 0, strength, depth };
	Add_Mask_Op(op);
	return(!_MaskCheck && Inside_Area(op.X, op.Y, op.Width, op.Height));
}


// Starts listing the writes to the target's emissive plane, for a pass the GPU draws.
static void Begin_Mask_List(Surface & target)
{
	_MaskPlane = _Render && Emissive_Is_Enabled() ? Emissive_Plane_For(&target) : NULL;
	if (_MaskPlane == NULL) {
		return;
	}
	if (_MaskCheck) {
		_MaskBefore.assign(_MaskPlane->Pixels, _MaskPlane->Pixels + (std::size_t)_MaskPlane->Pitch * _MaskPlane->Height);
	}
	_MaskListed = true;
	Emissive_Deferral.Plane = _MaskPlane;
	Emissive_Deferral.Fill = Defer_Fill;
	Emissive_Deferral.Copy = Defer_Copy;
	Emissive_Deferral.Flush = Defer_Flush;
	Blit_Record_Mask = Record_Mask;
}


// Stops listing; the listed writes stay in _List.MaskOps.
static void End_Mask_List(void)
{
	Emissive_Deferral = EmissiveDeferral();
	Blit_Record_Mask = NULL;
}


// The plane as the pass found it, for the maskcheck step.
static EmissivePlane Mask_Before(void)
{
	EmissivePlane before = *_MaskPlane;
	before.Pixels = _MaskBefore.data();
	before.Lit = NULL;
	before.LitLeft = NULL;
	before.LitRight = NULL;
	return(before);
}


// The maskcheck step's MASK_LIST line: the listed writes made over the plane as the pass found it, against the plane
// that every write reached at once.
static void Check_Mask_List(void)
{
	std::vector<unsigned char> replayed = _MaskBefore;
	EmissivePlane plane = Mask_Before();
	plane.Pixels = replayed.data();
	Apply_Mask_Ops(plane);
	int differing = 0;
	for (int y = _Area.Y; y < _Area.Y + _Area.Height; y++) {
		bool const lit = Emissive_Row_Lit(*_MaskPlane, y);
		std::size_t const at = (std::size_t)y * plane.Pitch + _Area.X;
		for (int x = 0; x < _Area.Width; x++) {
			differing += replayed[at + x] != (lit ? _MaskPlane->Pixels[at + x] : 0);
		}
	}
	int counts[3] = {};
	for (GpuMaskOp const & op : _List.MaskOps) {
		counts[op.Kind]++;
	}
	DebugString("MASK_LIST frame %d writes %d shapes %d fills %d values %d bytes %d differing %d\n", Frame, (int)_List.MaskOps.size(), counts[GPU_MASK_SHAPE], counts[GPU_MASK_FILL], counts[GPU_MASK_VALUES], (int)_List.MaskValues.size(), differing);
	_MaskChecked++;
	_MaskDiffered += differing != 0;
}


static bool Finish_Render(Surface & target)
{
	// The kept pass reads these until it is drawn at the present or the next pass begins. Base
	// keeps the last pass's picture, so only the rows that changed since the GPU took them go up.
	static std::vector<unsigned short> upload[3];
	static std::vector<unsigned char> changed;
	static std::vector<unsigned short> fade;
	static std::vector<unsigned char> emissivevalues;
	static TileGridClass emissivetiles;
	static std::vector<unsigned char> emissivelit;
	static Rect changedarea;
	std::vector<unsigned short> & base = upload[0];
	if (changedarea.X != _Area.X || changedarea.Y != _Area.Y) {
		changed.clear();
		emissivevalues.clear();
		changedarea = _Area;
		_BaseTiles = NULL;
	}
	bool const tilesleft = _TilesLeft;
	_TilesLeft = false;
	DSurface const * tiles = tilesleft ? dynamic_cast<DSurface const *>(TileSurface) : NULL;
	// A watched tile layer left for the GPU is read in place, so no copy of it is kept.
	bool const inplace = tiles != NULL && tiles->Get_Block() != NULL;
	bool const same = tiles != NULL && tiles == _BaseTiles && tiles->Change_Count() == _BaseTilesCount
		&& (inplace || (base.size() == (std::size_t)_Area.Width * _Area.Height && (int)changed.size() == _Area.Height));
	if (inplace) {
		_BaseTiles = tiles;
		_BaseTilesCount = tiles->Change_Count();
	} else if (!same) {
		// Base matches the watched tile layer as of the last read, so only what was written since needs comparing.
		static std::vector<std::pair<std::size_t, std::size_t>> written;
		bool const listed = tiles != NULL && tiles->Written_Runs(written) && tiles == _BaseTiles;
		_BaseTiles = NULL;
		if (!Read_Changes(tilesleft ? *TileSurface : target, _Area, base, changed, listed ? &written : NULL)) {
			return(false);
		}
		if (tiles != NULL) {
			_BaseTiles = tiles;
			_BaseTilesCount = tiles->Change_Count();
		}
	}
	bool const voxelmask = _Voxels && Emissive_Is_Enabled();
	EmissivePlane * emissive = voxelmask ? Emissive_Plane_For(&target) : NULL;
	static std::vector<unsigned char> maskexpected;
	if (_MaskCheck && _MaskListed) {
		Check_Mask_List();
	}
	// Until the GPU target has settled at the area's size, the CPU makes the listed writes.
	if (_MaskListed && !GpuMap_Plane_Ready(_Area, !_List.Voxels.empty())) {
		if (!_MaskCheck) {
			Apply_Mask_Ops(*_MaskPlane);
		}
		_List.MaskOps.clear();
		_List.MaskValues.clear();
		_MaskListed = false;
	}
	// A listed plane still holds what the pass found; the GPU makes the listed writes over it.
	bool const listed = _MaskListed && emissive == _MaskPlane;
	if (emissive != NULL) {
		// Under the check the plane took every write at once, so the GPU starts from the copy of the plane as the pass found it.
		Read_Plane_Tiles(listed && _MaskCheck ? Mask_Before() : *emissive, _Area, emissivevalues, emissivetiles, emissivelit);
		if (listed && _MaskCheck) {
			static std::vector<unsigned char> changed;
			static std::vector<unsigned char> lit;
			Read_Plane(*emissive, _Area, maskexpected, changed, lit);
		}
	}
	if (_List.Unsupported == 0 && Backend_Is_Running()) {
		bool const alpharead = std::any_of(_List.Blits.begin(), _List.Blits.end(), [](GpuBlit const & blit) {
			GpuBlitClass const blitclass = blit.Class();
			if (blitclass == GPU_BLIT_LINE) {
				return(blit.LineKind == GPU_LINE_ANTIALIASED);
			}
			return(blitclass == GPU_BLIT_IMAGE && blit.Desc.AlphaRemap != NULL);
		});
		GpuMapPass pass;
		pass.Area = _Area;
		pass.Frame = Frame;
		pass.Base = &base;
		if (inplace) {
			pass.BaseRing = Tile_Layer_Ring(*tiles, _Area);
		}
		pass.DepthRing = Ring_Of(DepthBuffer, upload[1]);
		// The tile layer's draws read the alpha buffer for their lighting.
		pass.AlphaRing = alpharead || GpuLayer_Enabled() ? Ring_Of(AlphaBuffer, upload[2]) : GpuRing{};
		pass.List = &_List;
		pass.Persistent = true;
		pass.BaseChanged = &changed;
		pass.Emissive = emissive != NULL ? &emissivevalues : NULL;
		pass.EmissiveTiles = emissive != NULL ? &emissivetiles : NULL;
		pass.Mask = emissive != NULL;
		pass.MaskListed = listed;
		pass.MaskExpected = listed && _MaskCheck ? &maskexpected : NULL;
		if (LayerFade_Fill(fade, pass.FadeWidth, pass.FadeHeight, _Area, pass.FadeVersion)) {
			pass.Fade = &fade;
		}
		if (GpuMap_Draw(pass)) {
			Count_Render(NULL);
			_CleanPasses++;
			return(true);
		}
		Log_Why(true);
		Count_Render(GpuMap_Refusal());
	} else {
		Log_Why(false);
		Count_Render(!Backend_Is_Running() ? "backend not running" : _Undescribed > 0 ? "blit not described" : "target locked outside a blit");
	}
	_CleanPasses = 0;
	if (_MaskListed && !_MaskCheck) {
		Apply_Mask_Ops(*_MaskPlane);
	}
	_MaskListed = false;
	if (inplace && !Read_Area(*TileSurface, _Area, base)) {
		return(false);
	}
	Render_Voxel_Pixels();
	if (voxelmask && emissive != NULL) {
		For_Each_Voxel_Mask_Pixel([&](int x, int y, unsigned char mask) {
			unsigned char & value = emissive->Pixels[(std::size_t)y * emissive->Pitch + x];
			if (value == GPU_VOXEL_MASK_MARK) {
				value = mask;
			}
		});
	}
	Replay(base);
	Write_Area(target, _Area, base);
	std::fill(changed.begin(), changed.end(), 1);
	_BaseTiles = NULL;
	return(false);
}


bool GpuDraw_Voxels_Wanted(void)
{
	return(_Voxels && _Target != NULL && VoxelDrawSystem::EnableLighting && !VoxelDrawSystem::EnableZBuffer);
}


static float _VoxelShiftX = 0.0f;
static float _VoxelShiftY = 0.0f;


void GpuDraw_Set_Voxel_Shift(float x, float y)
{
	_VoxelShiftX = x;
	_VoxelShiftY = y;
}


bool GpuDraw_Voxels_Smooth(void)
{
	return(_VoxelsSmooth && GpuDraw_Voxels_Wanted());
}


double GpuDraw_Facing_Radian(DirType const & facing)
{
	return(GpuDraw_Voxels_Smooth() ? facing.As_Radian_Smooth() : facing.As_Radian32());
}


ShapeFlags_Type GpuDraw_Voxel_Blit_Flags(ShapeFlags_Type flags)
{
	return(GpuDraw_Voxels_Wanted() ? ShapeFlags_Type(flags & ~SHAPE_PREDATOR) : flags);
}


void GpuDraw_Voxel_Cloak(bool cloaked, int predator)
{
	_PendingCloaked = cloaked;
	_PendingPredator = predator;
}


GpuVoxelPreparedRef GpuDraw_Capture_Prepared(void)
{
	std::shared_ptr<GpuVoxelPrepared> prepared = std::make_shared<GpuVoxelPrepared>();
	prepared->Scene = VoxelDrawSystem::Capture();
	std::memcpy(prepared->Lighting, VoxelNormalTranslateTable, sizeof(prepared->Lighting));
	return(prepared);
}


GpuVoxelPrepKey GpuDraw_Prep_Key(VoxelLibrary const & voxlib, MotionLibrary const * motion, int frame, Matrix3D const & matrix, Vector3 const & light, float specular, float shade, GpuVoxelPrepKind kind)
{
	GpuVoxelPrepKey key;
	std::memset(&key, 0, sizeof(key));
	key.Serial = voxlib.Get_Serial();
	key.Frame = frame;
	key.Motion = motion;
	key.Transform = matrix;
	key.Camera = VoxelCameraMatrix;
	key.Light = light;
	key.Specular = specular;
	key.Shade = shade;
	key.Kind = kind;
	return(key);
}


namespace
{
	struct KeptPrepared
	{
		GpuVoxelPrepKey Key;
		GpuVoxelPreparedRef Prepared;
	};

	// Enough for every type at every facing of a game; a larger set starts again.
	std::size_t const KEPT_PREPARED_LIMIT = 16384;

	std::unordered_map<std::uint64_t, KeptPrepared> _KeptPrepared;
	unsigned _KeptPreparedGeneration = 0;
}


// Hashes the key four bytes at a time in two 32-bit halves; a 64-bit multiply for each byte is slow in a 32-bit build.
std::uint64_t GpuDraw_Prep_Key_Hash(GpuVoxelPrepKey const & key)
{
	static_assert(sizeof(GpuVoxelPrepKey) % sizeof(std::uint32_t) == 0);
	std::uint32_t words[sizeof(GpuVoxelPrepKey) / sizeof(std::uint32_t)];
	std::memcpy(words, &key, sizeof(key));
	std::uint32_t low = FNV_BASIS;
	std::uint32_t high = 0x9E3779B9u;
	for (std::uint32_t const word : words) {
		low = (low ^ word) * FNV_PRIME;
		high = (std::rotl(high, 5) ^ word) * 0x85EBCA6Bu;
	}
	return(((std::uint64_t)high << 32) | low);
}


GpuVoxelPreparedRef GpuDraw_Find_Prepared(GpuVoxelPrepKey const & key)
{
	if (_KeptPreparedGeneration != ObjectTypeClass::VoxelIndexGeneration) {
		_KeptPrepared.clear();
		_KeptPreparedGeneration = ObjectTypeClass::VoxelIndexGeneration;
		return(GpuVoxelPreparedRef());
	}
	auto const found = _KeptPrepared.find(GpuDraw_Prep_Key_Hash(key));
	if (found == _KeptPrepared.end() || std::memcmp(&found->second.Key, &key, sizeof(key)) != 0) {
		return(GpuVoxelPreparedRef());
	}
	return(found->second.Prepared);
}


void GpuDraw_Keep_Prepared(GpuVoxelPrepKey const & key, GpuVoxelPreparedRef const & prepared)
{
	if (_KeptPrepared.size() >= KEPT_PREPARED_LIMIT) {
		_KeptPrepared.clear();
	}
	_KeptPrepared[GpuDraw_Prep_Key_Hash(key)] = KeptPrepared{ key, prepared };
}


void GpuDraw_Voxel_Part(GpuVoxelPreparedRef const & prepared, bool software)
{
	_PendingPart = -1;
	_PartShown = false;
	// While the GPU renders the pass, the software draws a part only for another surface.
	if (!GpuDraw_Voxels_Wanted() || (_Render && software)) {
		return;
	}
	GpuVoxelPart part;
	Rect const bounds = prepared->Scene.Region.Bounds;
	GpuVoxelPiece piece;
	piece.Prepared = prepared;
	piece.Dest = Point2D(bounds.X, bounds.Y);
	part.Pieces.push_back(std::move(piece));
	part.Area = bounds;
	part.Scratch = false;
	part.ShiftX = _VoxelShiftX;
	part.ShiftY = _VoxelShiftY;
	if (software) {
		if (Emissive_Is_Enabled()) {
			Copy_Voxel_Mask(part);
		}
	} else if (Emissive_Is_Enabled()) {
		// The blit copies these marks into the target's plane, and the GPU replaces each one that survives the pass.
		VoxelDrawSystem::Fill_Mask(bounds, GPU_VOXEL_MASK_MARK);
	}
	_List.Voxels.push_back(std::move(part));
	_PendingPart = (int)_List.Voxels.size() - 1;
}


SurfaceRegion GpuDraw_Show_Prepared(GpuVoxelPreparedRef const & prepared)
{
	GpuDraw_Voxel_Part(prepared, false);
	return(prepared->Scene.Region);
}


SurfaceRegion GpuDraw_Render_Prepared(GpuVoxelPrepKey const * keep)
{
	if (!GpuDraw_Voxels_Wanted()) {
		return(VoxelDrawSystem::Render());
	}
	GpuVoxelPreparedRef const prepared = GpuDraw_Capture_Prepared();
	if (GpuDraw_Is_Rendering(*LogicalSurface)) {
		if (keep != NULL) {
			GpuDraw_Keep_Prepared(*keep, prepared);
		}
		return(GpuDraw_Show_Prepared(prepared));
	}
	SurfaceRegion const region = VoxelDrawSystem::Render();
	GpuDraw_Voxel_Part(prepared, true);
	return(region);
}


void GpuDraw_Voxel_End(void)
{
	// A part no blit showed was clipped away, so the GPU need not draw it.
	if (_PendingPart >= 0 && !_PartShown && _PendingPart == (int)_List.Voxels.size() - 1) {
		_List.Voxels.pop_back();
	}
	_PendingPart = -1;
	_PendingCloaked = false;
	_PendingPredator = -1;
	_PartShown = false;
}


void GpuDraw_Composite_Begin(Surface const & dest)
{
	_Composite = -1;
	_CompositeRenders = false;
	// While the GPU renders the pass, a composite blitted to another surface is the software's alone.
	if (!GpuDraw_Voxels_Wanted() || (_Render && !GpuDraw_Is_Rendering(dest))) {
		return;
	}
	GpuVoxelPart part;
	part.Area = Rect();
	part.Scratch = true;
	part.ShiftX = _VoxelShiftX;
	part.ShiftY = _VoxelShiftY;
	_List.Voxels.push_back(std::move(part));
	_Composite = (int)_List.Voxels.size() - 1;
	_CompositeRenders = GpuDraw_Is_Rendering(dest);
}


bool GpuDraw_Composite_Open(void)
{
	return(_Composite >= 0);
}


bool GpuDraw_Composite_Rendering(void)
{
	return(_Composite >= 0 && _CompositeRenders);
}


void GpuDraw_Composite_Piece(GpuVoxelPreparedRef const & prepared, Point2D const & dest)
{
	if (_Composite < 0) {
		return;
	}
	GpuVoxelPiece piece;
	piece.Prepared = prepared;
	piece.Dest = dest;
	_List.Voxels[_Composite].Pieces.push_back(std::move(piece));
}


void GpuDraw_Composite_Show(Surface const & scratch, Rect const & dirty)
{
	if (_Composite < 0) {
		return;
	}
	GpuVoxelPart & part = _List.Voxels[_Composite];
	part.Area = Intersect(dirty, scratch.Get_Rect());
	if (part.Area.Width <= 0 || part.Area.Height <= 0 || part.Pieces.empty()) {
		return;
	}
	_ScratchBase = (unsigned char const *)scratch.Lock();
	scratch.Unlock();
	_ScratchWidth = scratch.Get_Width();
	_ScratchHeight = scratch.Get_Height();
	_PendingPart = _Composite;
	_PartShown = false;
	_CompositeFirstBlit = _List.Blits.size();
}


// The scratch surface has no emissive plane, so a composite's blit zeroes the target's plane under it. The GPU gives a
// composite highlights (docs/GPU_DIRECT_VOXELS.md, stage 5), so the blits of one it draws leave the mark instead.
static void Mark_Composite_Mask(void)
{
	if (!_CompositeRenders || !Emissive_Is_Enabled()) {
		return;
	}
	EmissivePlane * plane = Emissive_Plane_For(_Target);
	if (plane == NULL) {
		return;
	}
	for (std::size_t i = _CompositeFirstBlit; i < _List.Blits.size(); i++) {
		GpuBlit const & blit = _List.Blits[i];
		if (blit.Voxel == _Composite) {
			Emissive_Fill_Rect(*plane, blit.X, blit.Y, blit.Width, blit.Height, GPU_VOXEL_MASK_MARK);
		}
	}
}


void GpuDraw_Composite_End(void)
{
	if (_Composite >= 0 && _PendingPart == _Composite) {
		Mark_Composite_Mask();
	}
	if (_Composite >= 0 && _PendingPart != _Composite && _Composite == (int)_List.Voxels.size() - 1) {
		_List.Voxels.pop_back();
	}
	GpuDraw_Voxel_End();
	_Composite = -1;
}


void GpuDraw_Set_Voxels(bool enabled, bool smooth)
{
	_Voxels = enabled;
	_VoxelsSmooth = smooth;
}


void GpuDraw_Set_Kept_Frames(bool enabled)
{
	_KeptFrames = enabled;
}


void GpuDraw_Set_Kept_Draws(bool enabled)
{
	_KeptDraws = enabled;
}


// The passes of the keptdrawcheck step still to come.
enum KeptCheckStage
{
	KEPT_CHECK_IDLE,
	KEPT_CHECK_FIRST,
	KEPT_CHECK_KEPT,
	KEPT_CHECK_FRESH,
	KEPT_CHECK_AGAIN
};
static KeptCheckStage _KeptCheck = KEPT_CHECK_IDLE;
// The pass that took the kept draws: its list values, click list and count of kept draws, and the values of each
// kept draw by its object.
static std::vector<std::uint64_t> _KeptCheckValues;
static std::vector<unsigned char> _KeptCheckSelectables;
static int _KeptCheckDraws = 0;
static int _KeptCheckKept = 0;
static std::unordered_map<ObjectClass const *, std::vector<std::uint64_t>> _KeptCheckObjects;
// The kept draws that the pass after it made differently, and the first of them.
static int _KeptCheckDiffering = 0;
static std::string _KeptCheckFirst;
// What the pass after the kept draws found against it: click list entries and list values that differ.
static int _KeptCheckClicks = 0;
static int _KeptCheckPassDiffering = 0;
// The pass replayed in software, and the pixels in which the pass with kept draws differs from the one after it.
static std::vector<unsigned short> _KeptCheckPicture;
static int _KeptCheckPixels = -1;


void GpuDraw_Check_Kept_Draws(void)
{
	_KeptCheck = KEPT_CHECK_FIRST;
}


bool GpuDraw_Kept_Check_Pending(void)
{
	return(_KeptCheck != KEPT_CHECK_IDLE);
}


static std::vector<unsigned char> Selectable_Bytes(void)
{
	unsigned char const * const entries = (unsigned char const *)Tactical::SelectableObjects.data();
	return(std::vector<unsigned char>(entries, entries + Tactical::SelectableObjects.size() * sizeof(Tactical::Selectable)));
}


// The values that one of the two lists holds more often than the other, whatever their order.
static int Values_Differing(std::vector<std::uint64_t> a, std::vector<std::uint64_t> b)
{
	std::sort(a.begin(), a.end());
	std::sort(b.begin(), b.end());
	std::vector<std::uint64_t> only;
	std::set_symmetric_difference(a.begin(), a.end(), b.begin(), b.end(), std::back_inserter(only));
	return((int)only.size());
}


// The list replayed in software over an even grey, or nothing when the list holds a voxel blit without pixels.
static std::vector<unsigned short> Replayed_Picture(void)
{
	std::vector<unsigned short> picture;
	if (std::none_of(_List.Blits.begin(), _List.Blits.end(), [](GpuBlit const & blit) { return(blit.NoPixels); })) {
		picture.assign((std::size_t)_Area.Width * _Area.Height, 0x8410);
		Replay(picture);
	}
	return(picture);
}


// The pixels in which two replayed pictures differ, or -1 when one is missing.
static int Pixels_Differing(std::vector<unsigned short> const & a, std::vector<unsigned short> const & b)
{
	if (a.empty() || a.size() != b.size()) {
		return(-1);
	}
	int differing = 0;
	for (std::size_t index = 0; index < a.size(); index++) {
		differing += a[index] != b[index];
	}
	return(differing);
}


// Moves the keptdrawcheck step on by the pass that has just been recorded.
static void Step_Kept_Check(void)
{
	if (_KeptCheck == KEPT_CHECK_FIRST) {
		_KeptCheck = KEPT_CHECK_KEPT;
	} else if (_KeptCheck == KEPT_CHECK_KEPT) {
		_KeptCheckValues = DrawKey_List_Values(_List);
		_KeptCheckPicture = Replayed_Picture();
		_KeptCheckSelectables = Selectable_Bytes();
		_KeptCheckKept = _KeptCheckDraws;
		_KeptCheck = KEPT_CHECK_FRESH;
	} else if (_KeptCheck == KEPT_CHECK_FRESH) {
		std::vector<std::uint64_t> values = DrawKey_List_Values(_List);
		std::vector<unsigned char> const selectables = Selectable_Bytes();
		_KeptCheckPassDiffering = Values_Differing(values, _KeptCheckValues);
		_KeptCheckValues = std::move(values);
		std::vector<unsigned short> picture = Replayed_Picture();
		_KeptCheckPixels = Pixels_Differing(picture, _KeptCheckPicture);
		_KeptCheckPicture = std::move(picture);
		std::size_t const entry = sizeof(Tactical::Selectable);
		std::size_t const common = std::min(selectables.size(), _KeptCheckSelectables.size()) / entry;
		_KeptCheckClicks = (int)(std::max(selectables.size(), _KeptCheckSelectables.size()) / entry - common);
		for (std::size_t index = 0; index < common; index++) {
			_KeptCheckClicks += std::memcmp(&selectables[index * entry], &_KeptCheckSelectables[index * entry], entry) != 0;
		}
		_KeptCheck = KEPT_CHECK_AGAIN;
	} else if (_KeptCheck == KEPT_CHECK_AGAIN) {
		// Two passes that both make every draw differ where a draw reads a clock or the frame rate; that count is the
		// measure for the difference between the pass with kept draws and the one after it.
		int const control = Values_Differing(DrawKey_List_Values(_List), _KeptCheckValues);
		int const pixels = Pixels_Differing(Replayed_Picture(), _KeptCheckPicture);
		_KeptCheckPicture.clear();
		DebugString("GPU_KEPT frame %d blits %d writes %d kept draws %d differing %d click entries %d differing %d pass values differing %d control %d pixels differing %d control %d%s\n", Frame, (int)_List.Blits.size(), (int)_List.MaskOps.size(),
			_KeptCheckKept, _KeptCheckDiffering, (int)(_KeptCheckSelectables.size() / sizeof(Tactical::Selectable)), _KeptCheckClicks, _KeptCheckPassDiffering, control, _KeptCheckPixels, pixels, _KeptCheckFirst.c_str());
		_KeptCheck = KEPT_CHECK_IDLE;
		_KeptCheckObjects.clear();
		_KeptCheckDiffering = 0;
		_KeptCheckFirst.clear();
	}
	_KeptCheckDraws = 0;
}


// Where the object draw that a GpuDrawObjectScope opened began in the list and in the pass's other records.
struct ObjectMark
{
	DrawKeyMark Key;
	std::size_t Pixels;
	std::size_t ZShapes;
	std::size_t MaskValues;
	std::size_t Selectables;
	int Locks;
	int LockedBlits;
};
static ObjectMark _ObjectMark;
static bool _ObjectOpen = false;
// Where the open draw's record is kept when the draw ends, or NULL.
static GpuKeptDraw * _ObjectKept = NULL;
static ObjectClass const * _ObjectDrawn = NULL;
// Set by GpuDraw_Note_Unkept for the open draw.
static bool _ObjectUnkept = false;


void GpuDraw_Note_Unkept(void)
{
	_ObjectUnkept = true;
}


// True for the draws GpuKeptDraws keeps: the bodies of the objects whose draws make picture and shadow blits only.
static bool Is_Kept_Kind(ObjectClass const & object, DrawKeyPart part)
{
	if (part != DRAW_KEY_BODY) {
		return(false);
	}
	if (object.RTTI == RTTI_TERRAIN) {
		return(static_cast<TerrainClass const &>(object).Is_Animating());
	}
	return(object.RTTI == RTTI_INFANTRY || object.RTTI == RTTI_UNIT || object.RTTI == RTTI_ANIM);
}


template <typename T, typename A>
static void Take_From(std::vector<T> & out, std::vector<T, A> const & from, std::size_t first)
{
	out.assign(from.begin() + (std::ptrdiff_t)first, from.end());
}


// Copies what the pass recorded since the mark into kept. Leaves kept unusable when the draw did anything that
// the copy does not hold: a line, fill, light or unrecorded draw, a lock no blit accounts for, or an emissive
// write made at once.
static void Keep_Draw(GpuKeptDraw & kept)
{
	ObjectMark const & mark = _ObjectMark;
	kept.Usable = false;
	bool const whole = !_ObjectUnkept && _Render && _Composite < 0 && _PendingPart < 0 && !_MaskCheck
		&& _List.Unsupported == mark.Key.Unsupported
		&& _Locks - mark.Locks == _LockedBlits - mark.LockedBlits
		&& _MaskListed == mark.Key.MasksListed && (_MaskListed || _MaskPlane == NULL)
		&& _List.MaskOps.size() >= mark.Key.MaskOps && _List.MaskValues.size() >= mark.MaskValues
		&& Tactical::SelectableObjects.size() >= mark.Selectables;
	if (!whole) {
		return;
	}
	Take_From(kept.Blits, _List.Blits, mark.Key.Blits);
	for (GpuBlit & blit : kept.Blits) {
		GpuBlitClass const kind = blit.Class();
		if (kind != GPU_BLIT_IMAGE && kind != GPU_BLIT_SHADOW) {
			return;
		}
		if (!blit.InAtlas) {
			blit.Pixels -= (std::uint32_t)mark.Pixels;
		}
		if (blit.ZShape >= 0) {
			blit.ZShape -= (std::int32_t)mark.ZShapes;
		}
		if (blit.Voxel >= 0) {
			if (blit.Voxel < (int)mark.Key.Voxels) {
				return;
			}
			blit.Voxel -= (int)mark.Key.Voxels;
		}
	}
	Take_From(kept.MaskOps, _List.MaskOps, mark.Key.MaskOps);
	for (GpuMaskOp & op : kept.MaskOps) {
		if (!Inside_Area(op.X, op.Y, op.Width, op.Height) || (op.Blit >= 0 && op.Blit < (int)mark.Key.Blits)) {
			return;
		}
		if (op.Blit >= 0) {
			op.Blit -= (int)mark.Key.Blits;
		}
		if (op.Kind == GPU_MASK_VALUES) {
			op.Values -= (std::uint32_t)mark.MaskValues;
		}
	}
	Take_From(kept.Pixels, _List.PixelArena, mark.Pixels);
	Take_From(kept.ZShapes, _List.ZShapeArena, mark.ZShapes);
	Take_From(kept.Voxels, _List.Voxels, mark.Key.Voxels);
	Take_From(kept.MaskValues, _List.MaskValues, mark.MaskValues);
	unsigned char const * const entries = (unsigned char const *)Tactical::SelectableObjects.data();
	kept.Selectables.assign(entries + mark.Selectables * sizeof(Tactical::Selectable), entries + Tactical::SelectableObjects.size() * sizeof(Tactical::Selectable));
	kept.AtlasEpoch = _Atlas.Epoch;
	kept.MasksListed = _MaskListed;
	kept.Usable = true;
}


// Adds a kept draw to the pass as the object's draw would record it again. False means the pass cannot take it.
static bool Add_Kept_Draw(GpuKeptDraw const & kept)
{
	if (!kept.Usable || !_Render || _MaskCheck || kept.AtlasEpoch != _Atlas.Epoch || kept.MasksListed != _MaskListed || (!_MaskListed && _MaskPlane != NULL)) {
		return(false);
	}
	std::uint32_t const pixels = (std::uint32_t)_List.PixelArena.size();
	std::int32_t const zshapes = (std::int32_t)_List.ZShapeArena.size();
	int const voxels = (int)_List.Voxels.size();
	int const blits = (int)_List.Blits.size();
	std::uint32_t const values = (std::uint32_t)_List.MaskValues.size();
	for (GpuBlit blit : kept.Blits) {
		if (!blit.InAtlas) {
			blit.Pixels += pixels;
		}
		if (blit.ZShape >= 0) {
			blit.ZShape += zshapes;
		}
		if (blit.Voxel >= 0) {
			blit.Voxel += voxels;
		}
		_List.Blits.push_back(blit);
	}
	_List.PixelArena.insert(_List.PixelArena.end(), kept.Pixels.begin(), kept.Pixels.end());
	_List.ZShapeArena.insert(_List.ZShapeArena.end(), kept.ZShapes.begin(), kept.ZShapes.end());
	_List.Voxels.insert(_List.Voxels.end(), kept.Voxels.begin(), kept.Voxels.end());
	_List.MaskValues.insert(_List.MaskValues.end(), kept.MaskValues.begin(), kept.MaskValues.end());
	for (GpuMaskOp op : kept.MaskOps) {
		if (op.Blit >= 0) {
			op.Blit += blits;
		}
		if (op.Kind == GPU_MASK_VALUES) {
			op.Values += values;
		}
		_List.MaskOps.push_back(op);
	}
	_MaskJoinFloor = _List.MaskOps.size();
	std::size_t const count = kept.Selectables.size() / sizeof(Tactical::Selectable);
	for (std::size_t index = 0; index < count && (int)Tactical::SelectableObjects.size() < View_Selectables_Limit(); index++) {
		Tactical::Selectable entry;
		std::memcpy(&entry, &kept.Selectables[index * sizeof(Tactical::Selectable)], sizeof(entry));
		Tactical::SelectableObjects.push_back(entry);
	}
	Perf_Count(PERF_COUNT_GPU_KEPT_DRAWS);
	_KeptCheckDraws++;
	return(true);
}


// For the keptdrawcheck step: compares the draw the object has just made with the draw the pass before kept for it.
static void Compare_Kept_Draw(ObjectClass const & object)
{
	auto const found = _KeptCheckObjects.find(&object);
	if (found == _KeptCheckObjects.end()) {
		return;
	}
	if (found->second != DrawKey_List_Values(_List, _ObjectMark.Key.Blits, _ObjectMark.Key.MaskOps)) {
		if (_KeptCheckDiffering++ == 0) {
			ObjectTypeClass const * const type = object.Class_Of();
			_KeptCheckFirst = std::string(", first ") + (type != NULL ? type->Name() : "?");
		}
	}
}


bool GpuDrawObjectScope::Wanted = false;


// Whether the pass that begins checks or keeps object draws.
static bool Pass_Wants_Scopes(void)
{
	return(DrawKey_Check_Is_On() || (_Render && (_KeptCheck != KEPT_CHECK_IDLE || (_KeptDraws && DrawKey_Pass_Repeats_Frame()))));
}


void GpuDrawObjectScope::Open(ObjectClass const & object, DrawKeyPart part)
{
	if (_Target == NULL || _ObjectOpen) {
		return;
	}
	bool const checking = DrawKey_Check_Is_On();
	bool const keeping = !checking && _Render && Is_Kept_Kind(object, part);
	if (!checking && !keeping) {
		return;
	}
	GpuKeptDraw * kept = NULL;
	bool const same = DrawKey_Begin_Object(object, part, keeping, kept);
	if (!checking && kept == NULL) {
		return;
	}
	std::size_t const first_blit = _List.Blits.size();
	std::size_t const first_write = _List.MaskOps.size();
	if (same && _KeptCheck != KEPT_CHECK_FRESH && _KeptCheck != KEPT_CHECK_AGAIN && Add_Kept_Draw(*kept)) {
		DrawKey_Keep_Object();
		WasKept = true;
		if (_KeptCheck == KEPT_CHECK_KEPT) {
			_KeptCheckObjects[&object] = DrawKey_List_Values(_List, first_blit, first_write);
		}
		return;
	}
	_ObjectDrawn = &object;
	_ObjectUnkept = false;
	_ObjectMark = { { _List.Blits.size(), _List.MaskOps.size(), _List.Voxels.size(), _List.Unsupported, _MaskListed },
		_List.PixelArena.size(), _List.ZShapeArena.size(), _List.MaskValues.size(), Tactical::SelectableObjects.size(), _Locks, _LockedBlits };
	_MaskJoinFloor = _List.MaskOps.size();
	_ObjectOpen = true;
	_ObjectKept = kept;
	Opened = true;
}


void GpuDrawObjectScope::Close(void)
{
	if (_ObjectOpen) {
		_ObjectOpen = false;
		if (_ObjectKept != NULL) {
			Keep_Draw(*_ObjectKept);
			_ObjectKept = NULL;
		}
		if (_KeptCheck == KEPT_CHECK_FRESH) {
			Compare_Kept_Draw(*_ObjectDrawn);
		}
		_MaskJoinFloor = _List.MaskOps.size();
		DrawKey_End_Object(_List, _ObjectMark.Key, _MaskListed);
	}
}


void GpuDraw_Plan(bool render)
{
	_TilesLeft = render && _CleanPasses >= 30 && Backend_Is_Running();
}


bool GpuDraw_Tiles_Left(void)
{
	return(_TilesLeft);
}


bool GpuDraw_Steady(void)
{
	return(_CleanPasses >= 30 && Backend_Is_Running());
}


// Copies the terrain the background pass left out, for a pass that will not read it from TileSurface.
static void Restore_Tiles(Surface & target)
{
	if (_TilesLeft && TileSurface != NULL) {
		target.Blit_From(TacticalRect, *TileSurface, TacticalRect);
	}
	_TilesLeft = false;
}


/// <summary>
/// Records one pixel the object pass puts into surface. True means the GPU draws it and the caller
/// must not write it.
/// </summary>
bool GpuDraw_Pixel(Surface const & surface, Point2D const & pixel, unsigned short colour)
{
	return(GpuDraw_Fill(surface, Rect(pixel.X, pixel.Y, 1, 1), colour));
}


/// <summary>
/// Records a solid fill the object pass puts into surface, clipped to it. True means the GPU draws
/// it and the caller must not write it.
/// </summary>
bool GpuDraw_Fill(Surface const & surface, Rect const & rect, unsigned short colour)
{
	if (&surface != _Target) {
		return(false);
	}
	Rect const fill = Intersect(surface.Get_Rect(), rect);
	if (!fill.Is_Valid()) {
		return(_Render);
	}
	GpuBlit & blit = Add_Special_Blit(fill.X, fill.Y, fill.Width, fill.Height, false);
	blit.Colour = colour;
	return(_Render);
}


/// <summary>
/// Records the blits into the target until GpuDraw_End when a check is on or render is set. With
/// render set, recorded blits and pixels write no colour to the target.
/// </summary>
void GpuDraw_Begin(Surface & target, Rect const & area, bool render)
{
	GpuMap_Drop();
	End_Mask_List();
	_AtlasPass++;
	if (_AtlasStale) {
		_Atlas.Bytes.clear();
		_AtlasKept.clear();
		_AtlasImages.clear();
		_Atlas.Epoch++;
		_AtlasStale = false;
	}
	if (ObjectTypeClass::VoxelIndexGeneration != _AtlasGeneration) {
		for (auto it = _AtlasImages.begin(); it != _AtlasImages.end();) {
			it = it->second.Kept == NO_KEPT ? _AtlasImages.erase(it) : std::next(it);
		}
		_AtlasGeneration = ObjectTypeClass::VoxelIndexGeneration;
	}
	_List.Blits.clear();
	_List.PixelArena.clear();
	_List.ZShapeArena.clear();
	_List.MaskOps.clear();
	_List.MaskValues.clear();
	_MaskListed = false;
	_MaskJoinFloor = 0;
	_List.Unsupported = 0;
	_List.Voxels.clear();
	_PendingPart = -1;
	_PartShown = false;
	_Composite = -1;
	_Render = render;
	_LeftToSoftware = false;
	_Area = Intersect(area, target.Get_Rect());
	if (!_Render || target.Bytes_Per_Pixel() != 2 || _Area.Width <= 0 || _Area.Height <= 0 || TileSurface == NULL) {
		Restore_Tiles(target);
	}
	if ((!_ReplayCheck && !_GpuCheck && !_Render) || target.Bytes_Per_Pixel() != 2) {
		return;
	}
	if (_Area.Width <= 0 || _Area.Height <= 0) {
		return;
	}
	// While rendering, the pass writes no colour to the target, so the base picture is read at the end.
	if (!_Render && !Read_Area(target, _Area, _Before)) {
		return;
	}
	_Target = &target;
	_ObjectOpen = false;
	DrawKey_Next_Pass();
	GpuDrawObjectScope::Wanted = Pass_Wants_Scopes();
	_Locks = 0;
	_LockedBlits = 0;
	_LockTraces.clear();
	Surface_Lock_Hook = Count_Lock;
	Blit_Record_RLE = Record_RLE;
	Blit_Record_Bit = Record_Bit;
	Draw_Line_Record = Record_Plain_Line;
	Draw_Slope_Record = Record_Sloped_Line;
	Begin_Mask_List(target);
}


/// <summary>
/// Stops recording. Returns true when the GPU drew the pass, which happens only with render set; a
/// rendered pass the GPU could not draw is drawn into the target in software. With the replay check
/// on, logs how far the replayed list is from the target.
/// </summary>
bool GpuDraw_End(void)
{
	if (_Target == NULL) {
		return(false);
	}
	GpuDrawObjectScope::Wanted = false;
	Blit_Record_RLE = NULL;
	Blit_Record_Bit = NULL;
	Draw_Line_Record = NULL;
	Draw_Slope_Record = NULL;
	Surface_Lock_Hook = NULL;
	End_Mask_List();
	// Each blit locks the target once and the object pass locks it once around the whole pass.
	_Undescribed = _List.Unsupported;
	_List.Unsupported += std::max(0, _Locks - _LockedBlits - _List.Unsupported - 1);
	Surface & target = *_Target;
	_Target = NULL;
	if (_Render) {
		Step_Kept_Check();
		return(Finish_Render(target));
	}
	if (_LeftToSoftware) {
		Step_Kept_Check();
		return(false);
	}

	std::vector<unsigned short> after;
	if (!Read_Area(target, _Area, after)) {
		return(false);
	}
	if (_GpuCheck && Backend_Is_Running()) {
		std::vector<unsigned short> depth;
		std::vector<unsigned short> alpha;
		Read_Ring(DepthBuffer, depth);
		Read_Ring(AlphaBuffer, alpha);
		GpuMapPass pass;
		pass.Area = _Area;
		pass.Frame = Frame;
		pass.Base = &_Before;
		pass.Depth = &depth;
		pass.Alpha = &alpha;
		pass.List = &_List;
		pass.Persistent = false;
		// Compared with the software replay, so draws the record does not hold do not count.
		std::vector<unsigned short> replayed = _Before;
		Replay(replayed);
		// The software mask is compared with the GPU's, whose plane marks the pixels the voxel parts left.
		std::vector<unsigned char> softwaremask;
		std::vector<unsigned char> maskchanged;
		std::vector<unsigned char> masklit;
		EmissivePlane const * emissive = _Voxels && Emissive_Is_Enabled() ? Emissive_Plane_For(&target) : NULL;
		std::vector<unsigned char> marked;
		TileGridClass masktiles;
		if (emissive != NULL) {
			Read_Plane(*emissive, _Area, softwaremask, maskchanged, masklit);
			marked = softwaremask;
			std::vector<unsigned char> seen(softwaremask.size(), 0);
			For_Each_Voxel_Mask_Pixel([&](int x, int y, unsigned char mask) {
				if (x < _Area.X || y < _Area.Y || x >= _Area.X + _Area.Width || y >= _Area.Y + _Area.Height) {
					return;
				}
				std::size_t const at = (std::size_t)(y - _Area.Y) * _Area.Width + (x - _Area.X);
				if (seen[at] == 0) {
					seen[at] = 1;
					marked[at] = softwaremask[at] == mask ? GPU_VOXEL_MASK_MARK : softwaremask[at];
				}
			});
			masktiles.Resize(_Area.Width, _Area.Height);
			masktiles.Mark_All();
			pass.Emissive = &marked;
			pass.EmissiveTiles = &masktiles;
			pass.Mask = true;
		}
		GpuMap_Check(pass, replayed, emissive != NULL ? &softwaremask : NULL);
	}
	if (!_ReplayCheck) {
		return(false);
	}
	Replay(_Before);
	int differing = 0;
	int first = -1;
	for (std::size_t i = 0; i < after.size(); i++) {
		if (after[i] != _Before[i]) {
			if (first < 0) {
				first = (int)i;
			}
			differing++;
		}
	}
	DebugString("GPU_REPLAY frame %d blits %d unsupported %d differing %d first %d,%d\n", Frame, (int)_List.Blits.size(), _List.Unsupported, differing,
		first < 0 ? -1 : _Area.X + first % _Area.Width, first < 0 ? -1 : _Area.Y + first / _Area.Width);
	return(false);
}


void GpuDraw_Set_Atlas_Limit(std::size_t bytes)
{
	_AtlasLimit = bytes == 0 ? GPU_ATLAS_BYTES : std::min(bytes, GPU_ATLAS_BYTES);
	_AtlasStale = true;
}


void GpuDraw_Log_Arena(void)
{
	int images = 0;
	int kept = 0;
	for (GpuBlit const & blit : _List.Blits) {
		GpuBlitClass const blitclass = blit.Class();
		if (blitclass == GPU_BLIT_IMAGE || blitclass == GPU_BLIT_SHADOW) {
			images++;
			kept += blit.InAtlas;
		}
	}
	DebugString("GPU_ARENA image blits %d from the atlas %d arena %d bytes atlas %d bytes full %d\n", images, kept, (int)_List.PixelArena.size(), (int)_Atlas.Bytes.size(), (int)_AtlasStale);
}


void GpuDraw_Log_Fallbacks(void)
{
	int total = 0;
	std::string reasons;
	for (auto const & counted : _FallbacksSinceLog) {
		total += counted.second;
		reasons += (reasons.empty() ? ": " : ", ") + counted.first + " " + std::to_string(counted.second);
	}
	DebugString("GPU_FALLBACKS %d%s\n", total, reasons.c_str());
	_FallbacksSinceLog.clear();
}


void GpuDraw_Set_Replay_Check(bool enabled)
{
	_ReplayCheck = enabled;
}


void GpuDraw_Set_Gpu_Check(bool enabled)
{
	_GpuCheck = enabled;
}


void GpuDraw_Set_Refuse_Translucent(bool enabled)
{
	if (_RefuseTranslucent && !enabled) {
		DebugString("GPU_REFUSE passes handed to the software %s\n", _RefusedPasses > 0 ? "yes" : "no");
	}
	_RefuseTranslucent = enabled;
	_RefusedPasses = 0;
}


void GpuDraw_Set_Mask_Check(bool enabled)
{
	if (_MaskCheck && !enabled) {
		int planes = 0;
		int planesdiffered = 0;
		GpuMap_Plane_Check_Counts(planes, planesdiffered);
		DebugString("MASK_CHECK lists checked %s, lists differing %d, lists ended early %d, planes checked %s, planes differing %d\n", _MaskChecked > 0 ? "yes" : "no", _MaskDiffered, _MaskEndedEarly, planes > 0 ? "yes" : "no", planesdiffered);
	}
	_MaskCheck = enabled;
	_MaskChecked = 0;
	_MaskDiffered = 0;
	_MaskEndedEarly = 0;
}


GpuAtlas const & GpuDraw_Atlas(void)
{
	return(_Atlas);
}
