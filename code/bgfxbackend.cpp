/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// The bgfx side of the presenter. This is the only translation unit that includes bgfx,
// which keeps the library's headers and build settings away from the rest of the engine.

#include "perfstat.h"
#include "slowdraw.h"
#include "bgfxbackend.h"

#include "dbgprint.h"
#include "except.h"
#include "framepipe.h"
#include "gpumap.h"

#include "hdrcolour.h"
#include "png.h"
#include "rawfile.h"
#include "rendererorder.h"
#include "renderthread.h"
#include "rgb565.h"
#include "strutil.h"
#include "tilediff.h"
#include "winehost.h"

#ifdef _WIN32
#include <windows.h>
#include <dxgi1_6.h>
#pragma comment(lib, "dxgi.lib")
#endif

#include <algorithm>
#include <atomic>
#include <cmath>
#include <bgfx/bgfx.h>
#include <bgfx/embedded_shader.h>
#include "bgfxviews.hh"
#include <bx/allocator.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <iterator>
#include <mutex>
#include <string>
#include <vector>
#include <fs_ocornut_imgui.bin.h>
#include <malloc.h>
#include <vs_ocornut_imgui.bin.h>
#include "shaders/fs_composite.bin.h"


static const bgfx::EmbeddedShader _EmbeddedShaders[] = {
	BGFX_EMBEDDED_SHADER(vs_ocornut_imgui),
	BGFX_EMBEDDED_SHADER(fs_ocornut_imgui),
	BGFX_EMBEDDED_SHADER_END()
};


// The composite shader ships for Direct3D 11 only. Other renderers get no program, so HDR output
// falls back to SDR and the colour adjustment has no effect.
static const bgfx::EmbeddedShader _CompositeShaders[] = {
	BGFX_EMBEDDED_SHADER_D3D11(fs_composite),
	BGFX_EMBEDDED_SHADER_END()
};


static bool _Initialized = false;

static bgfx::TextureHandle _FrameTexture = BGFX_INVALID_HANDLE;
static bgfx::ProgramHandle _Program = BGFX_INVALID_HANDLE;
static bgfx::UniformHandle _TextureSampler = BGFX_INVALID_HANDLE;
static bgfx::FrameBufferHandle _PrescaleTarget = BGFX_INVALID_HANDLE;
static bgfx::FrameBufferHandle _JoinTarget = BGFX_INVALID_HANDLE;
static bgfx::VertexLayout _VertexLayout;

static int _FrameWidth = 0;
static int _FrameHeight = 0;

static bool _FrameUploaded = false;

static bool _FramePending = false;
static bool _FramePointSampled = false;
static bool _FramePixelArt = false;

static int _PrescaleWidth = 0;
static int _PrescaleHeight = 0;
static int _JoinWidth = 0;
static int _JoinHeight = 0;
static int _DrawableWidth = 0;
static int _DrawableHeight = 0;
static unsigned int _ResetFlags = BGFX_RESET_FLIP_AFTER_RENDER;

// True while the frame texture holds the game's own 565 layout. When the hardware cannot
// sample that format the frame is widened to 32 bits on the way in instead.
static bool _FrameIs565 = false;
// Set once the widening tables are built. They are never cleared, so the flag holds for the life of the process.
static bool _ConvertTablesBuilt = false;
static unsigned int _ConvertTable[65536];
// The keyed frame's widening: the layer key is see-through and the tint keys are their tints.
static unsigned int _KeyedTable[65536];
static unsigned int _LayerTints[std::size(BACKEND_LAYER_TINT_KEYS)];

// The layer under the frame, and the frame copy with see-through key pixels drawn over it.
static bgfx::TextureHandle _LayerTexture = BGFX_INVALID_HANDLE;
static int _LayerWidth = 0;
static int _LayerHeight = 0;
static bool _LayerUploaded = false;
static bool _KeyedFrameUploaded = false;
static bgfx::TextureHandle _KeyedFrameTexture = BGFX_INVALID_HANDLE;

// What each texture holds, kept so a present sends only the tiles that changed. The picture copies hold
// the 565 source; the keyed mask copy holds the frame's emissive mask.
static TileDiffClass _FrameDiff;
static TileDiffClass _LayerDiff;
static TileDiffClass _KeyedDiff;
static TileDiffClass _KeyedMaskDiff;
static TileGridClass _Grid;
static TileGridClass _KeyedGrid;
static TileGridClass _MaskGrid;
static std::vector<TileRect> _Rects;
static std::vector<unsigned char> _KeyedMaskEffective;

// The rows of the frame's mask that may have held a value when the keyed mask copy was last compared, and the
// rows to compare this time. A row in neither is zero now and was zero then, so the copy already holds it.
static std::vector<unsigned char> _KeyedMaskLit;
static std::vector<unsigned char> _KeyedMaskRows;
static bool _KeyedMaskLitKnown = false;

// The rows of the picture that changed since a frame texture's copy was last compared with it. Known is
// false when any row may have changed.
struct ChangedRows {
	std::vector<unsigned char> Rows;
	bool Known = false;

	void Note(unsigned char const * rows, int count)
	{
		if (rows == NULL || count <= 0 || (Known && (int)Rows.size() != count)) {
			Known = false;
			return;
		}
		if (!Known) {
			return;
		}
		for (int y = 0; y < count; y++) {
			Rows[y] |= rows[y];
		}
	}

	// The rows to pass to a compare of a picture height rows high; null when every row must be read.
	unsigned char const * For(int height) const
	{
		return((Known && (int)Rows.size() == height) ? Rows.data() : NULL);
	}

	void Restart(int height)
	{
		Rows.assign((size_t)std::max(height, 0), 0);
		Known = true;
	}
};
static ChangedRows _FrameRows;
static ChangedRows _KeyedRows;

// True when the keyed mask texture was brought up to date with the keyed frame texture in the same present,
// and whether that present had a mask.
static bool _KeyedMaskCurrent = false;
static bool _KeyedMaskMasked = false;

static bool _VerifyUploads = false;
static unsigned int _VerifyChecks = 0;
// Textures made through Create_Texture and their bytes, for the gpumemory autotest step.
static long long _TexturesMade = 0;

// A map pass takes six vertices of 72 bytes for each blit, and bgfx's own 6 MB hold under 14,000 blits, fewer than
// the health pips of 1,500 selected units. A pass that does not fit is drawn in software.
constexpr uint32_t TRANSIENT_VERTEX_BYTES = 32u << 20;
// The most draw calls bgfx takes in a frame (BGFX_CONFIG_MAX_DRAW_CALLS).
constexpr uint32_t BGFX_DRAW_CALLS = (64u << 10) - 1;
static long long _TextureBytesMade = 0;
static unsigned int _VerifyMismatches = 0;
// The keyed mask texture as the sent rectangles build it. It is empty until checking has seen a full upload.
static std::vector<unsigned int> _VerifyMaskMirror;

// HDR output and the colour adjustment. Frames are routed through the scene target when HDR10 output
// is on or the colour adjustment is not the identity; the composite pass then draws them to the window.
static bool _HdrActive = false;
static bool _Routed = false;
static bool _ShotRequested = false;
static bgfx::TextureHandle _ReadbackTexture = BGFX_INVALID_HANDLE;
static std::vector<unsigned char> _ReadbackPixels;
static std::string _ReadbackPath;
static bool _ReadbackPending = false;
static uint32_t _ReadbackFrame = 0;
static uint32_t _LastFrame = 0;
static bgfx::FrameBufferHandle _SceneTarget = BGFX_INVALID_HANDLE;
static bgfx::FrameBufferHandle _ShotTarget = BGFX_INVALID_HANDLE;
static bgfx::ProgramHandle _CompositeProgram = BGFX_INVALID_HANDLE;
static bgfx::UniformHandle _CompositeLevels = BGFX_INVALID_HANDLE;
static bgfx::UniformHandle _ColourMatrix = BGFX_INVALID_HANDLE;
static bgfx::UniformHandle _ColourTone = BGFX_INVALID_HANDLE;
static float _PaperWhiteNits = (float)HDR_PAPER_WHITE_DEFAULT;
static float _PeakNits = (float)HDR_PEAK_FALLBACK_NITS;
static HDRColourAdjust _ColourAdjust = {{1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f}, 1.0f, 1.0f};

// An emissive mask uploaded as an R8 texture. Uploaded says whether the texture holds a mask for
// the picture it follows, so the presenter draws it only then.
struct BackendMask
{
	bgfx::TextureHandle Handle;
	int Width;
	int Height;
	bool Uploaded;
	TileDiffClass Diff;
	std::vector<unsigned char> Effective;
};

static BackendMask _FrameMask = {BGFX_INVALID_HANDLE, 0, 0, false};
static BackendMask _LayerMask = {BGFX_INVALID_HANDLE, 0, 0, false};
static bool _MaskView = false;

// The emissive mask target is drawn at the drawable size, in the same places as the colour, so the
// composite reads the mask at its own UV. The keyed mask is the frame mask with alpha zero where the
// frame has the layer key, so the layer mask shows through there, as the layer colour does.
static bgfx::FrameBufferHandle _MaskTarget = BGFX_INVALID_HANDLE;
static bgfx::UniformHandle _MaskSampler = BGFX_INVALID_HANDLE;
static bgfx::UniformHandle _MaskLevels = BGFX_INVALID_HANDLE;
static bgfx::TextureHandle _KeyedMaskTexture = BGFX_INVALID_HANDLE;
static bool _KeyedMaskUploaded = false;
// Set by any mask draw this frame. Without one the composite reads no mask.
static bool _MaskDrawn = false;
// The autotest probe: keeps the mask target without HDR output and shows it as the picture, so a test reads the
// final mask, UI zeroes included, from a capture. See Backend_Set_Mask_Probe.
static int _MaskProbe = 0;

// A 1x1 mask of 255, for the probe's lit mode.
static bgfx::TextureHandle _ProbeLit = BGFX_INVALID_HANDLE;

/// True when the emissive mask target is kept: under HDR output, or while the autotest probe is on.
static bool Masks_Wanted(void)
{
	return(_HdrActive || _MaskProbe != 0);
}


struct BackendVertex
{
	float X;
	float Y;
	float U;
	float V;
	unsigned int Color;
};


// Writes the 18-byte header of an uncompressed 32-bit TGA. yflip sets a bottom-left origin in the
// header; otherwise the header marks a top-left origin.
static void Write_Tga_Header(FILE * file, uint32_t width, uint32_t height, bool yflip)
{
	unsigned char header[18] = {};
	header[2] = 2;
	header[12] = (unsigned char)(width & 0xFF);
	header[13] = (unsigned char)(width >> 8);
	header[14] = (unsigned char)(height & 0xFF);
	header[15] = (unsigned char)(height >> 8);
	header[16] = 32;
	header[17] = yflip ? 0x08 : 0x28;
	std::fwrite(header, 1, sizeof(header), file);
}


// Writes a capture of the window: a PNG when the path ends in .png, otherwise a 32-bit TGA. The pixels are BGRA. A picture
// that cannot be written whole leaves no file. With the path FRAME_PIPE_CAPTURE the pixels go to the frame pipe, the top row first.
static void Write_Capture_File(char const * path, uint32_t width, uint32_t height, uint32_t pitch, void const * pixels, bool yflip)
{
	if (std::strcmp(path, FRAME_PIPE_CAPTURE) == 0) {
		if (pitch == width * 4 && !yflip) {
			Frame_Pipe_Write(pixels, (size_t)pitch * height);
			return;
		}
		bool is_delivered = true;
		for (uint32_t row = 0; row < height && is_delivered; row++) {
			is_delivered = Frame_Pipe_Write((unsigned char const *)pixels + (size_t)(yflip ? height - 1 - row : row) * pitch, (size_t)width * 4);
		}
		return;
	}
	if (Ends_With_No_Case(path, ".png")) {
		RawFileClass file(path);
		if (!Write_PNG_File(file, (int)width, (int)height, (int)pitch, (unsigned char const *)pixels, yflip)) {
			file.Delete();
		}
		return;
	}
	FILE * file = std::fopen(path, "wb");
	if (file == NULL) {
		return;
	}
	Write_Tga_Header(file, width, height, yflip);
	for (uint32_t y = 0; y < height; y++) {
		std::fwrite((unsigned char const *)pixels + (size_t)y * pitch, 4, width, file);
	}
	std::fclose(file);
}


// A window capture can measure a rectangle instead of being saved: the request names it with this path, and the
// captures arrive in the order they were asked for.
static char const MeasurePath[] = "window-measure";
struct MeasureRequest
{
	Rect Area;
	std::string Label;
	bool Red;
};
static std::deque<MeasureRequest> _Measures;
static std::mutex _MeasuresLock;

// Captures asked for whose result has not been written or logged yet.
static std::atomic<int> _CapturesPending{0};


// Logs the mean and the darkest value of the red, green and blue average of the pixels of a 32-bit BGRA capture
// inside the oldest request's area, counted from the top of the window. A red request logs each colour's mean and
// the count of pixels whose red is 192 or more and exceeds both green and blue by 64 or more instead.
static void Log_Measure(unsigned char const * data, uint32_t width, uint32_t height, uint32_t pitch, bool yflip)
{
	MeasureRequest request;
	{
		std::lock_guard<std::mutex> lock(_MeasuresLock);
		if (_Measures.empty()) {
			return;
		}
		request = _Measures.front();
		_Measures.pop_front();
	}
	char const * const name = request.Red ? "windowred" : "windowdark";
	Rect const area = Intersect(request.Area, Rect(0, 0, (int)width, (int)height));
	if (!area.Is_Valid()) {
		DebugString("AUTOTEST %s %s outside the %ux%u window\n", name, request.Label.c_str(), width, height);
		return;
	}
	unsigned long long total = 0;
	unsigned long long channel[3] = {0, 0, 0};
	int darkest = 255;
	int reddish = 0;
	for (int y = area.Y; y < area.Y + area.Height; y++) {
		unsigned char const * row = data + (size_t)(yflip ? height - 1 - y : y) * pitch;
		for (int x = area.X; x < area.X + area.Width; x++) {
			int const blue = row[x * 4];
			int const green = row[x * 4 + 1];
			int const red = row[x * 4 + 2];
			int const value = (red + green + blue) / 3;
			total += value;
			darkest = std::min(darkest, value);
			channel[0] += red;
			channel[1] += green;
			channel[2] += blue;
			if (red >= 192 && red >= green + 64 && red >= blue + 64) {
				reddish++;
			}
		}
	}
	double const pixels = (double)area.Width * area.Height;
	if (request.Red) {
		DebugString("AUTOTEST windowred %s %d,%d %dx%d red %.2f green %.2f blue %.2f reddish %d\n", request.Label.c_str(), area.X, area.Y, area.Width, area.Height,
			(double)channel[0] / pixels, (double)channel[1] / pixels, (double)channel[2] / pixels, reddish);
		return;
	}
	DebugString("AUTOTEST windowdark %s %d,%d %dx%d mean %.2f darkest %d\n", request.Label.c_str(), area.X, area.Y, area.Width, area.Height, (double)total / pixels, darkest);
}


// Set when the renderer reports a lost device, on whichever thread presents; the main thread then restarts the
// renderer (Backend_Release_Lost_Device, Backend_Restart). The reason is written before the flag is set.
static std::atomic<bool> _DeviceLost{false};
static char _LostReason[512] = "";


static void Note_Device_Lost(char const * reason)
{
	if (_DeviceLost.load()) {
		return;
	}
	std::snprintf(_LostReason, sizeof(_LostReason), "%s", reason != NULL ? reason : "no reason given");
	_DeviceLost.store(true);
}


// bgfx reports lost devices and shader failures through this rather than a return code,
// so the engine would otherwise present to a black window with no explanation.
class BackendCallback : public bgfx::CallbackI
{
	public:
		virtual ~BackendCallback(void) override {}

		virtual void fatal(const char * filepath, uint16_t line, bgfx::Fatal::Enum code, const char * str) override
		{
			// A debug check is the library's own assertion, not a renderer failure. The ones it
			// runs while shutting down compare reference counts on interfaces that an overlay
			// or the Direct3D debug layer is free to hold, so ending the process over one would
			// report somebody else's reference as a crash.
			if (code == bgfx::Fatal::DebugCheck) {
				DebugString("Renderer check failed at %s(%u): %s\n",
							filepath != NULL ? filepath : "", (unsigned)line, str != NULL ? str : "");
				return;
			}

			// bgfx carries on with its no-op renderer after a lost device, so the game keeps running until the
			// main thread restarts the renderer.
			if (code == bgfx::Fatal::DeviceLost) {
				Note_Device_Lost(str);
				return;
			}

			Fatal("Renderer error %d at %s(%u): %s", (int)code,
						filepath != NULL ? filepath : "", (unsigned)line, str != NULL ? str : "");
		}

		virtual void traceVargs(const char * filepath, uint16_t line, const char * format, va_list argList) override
		{
			char message[1024];
			vsnprintf(message, sizeof(message), format, argList);
			OutputDebugString(message);
		}

		virtual void profilerBegin(const char *, uint32_t, const char *, uint16_t) override {}
		virtual void profilerBeginLiteral(const char *, uint32_t, const char *, uint16_t) override {}
		virtual void profilerEnd(void) override {}
		virtual uint32_t cacheReadSize(uint64_t) override { return(0); }
		virtual bool cacheRead(uint64_t, void *, uint32_t) override { return(false); }
		virtual void cacheWrite(uint64_t, const void *, uint32_t) override {}
		virtual void screenShot(const char * filepath, uint32_t width, uint32_t height, uint32_t pitch, bgfx::TextureFormat::Enum, const void * data, uint32_t, bool yflip) override
		{
			if (std::strcmp(filepath, MeasurePath) == 0) {
				Log_Measure((unsigned char const *)data, width, height, pitch, yflip);
				_CapturesPending--;
				return;
			}
			Write_Capture_File(filepath, width, height, pitch, data, yflip);
			_CapturesPending--;
		}
		virtual void captureBegin(uint32_t, uint32_t, uint32_t, bgfx::TextureFormat::Enum, bool) override {}
		virtual void captureEnd(void) override {}
		virtual void captureFrame(const void *, uint32_t) override {}
};

static BackendCallback _Callback;


// bgfx contains cache-line-aligned render records but requests their backing arrays with
// the allocator's default alignment. The Win32 CRT only guarantees eight-byte alignment,
// which is insufficient when clang-cl copies those records with aligned SSE instructions.
class BackendAllocator : public bx::AllocatorI
{
	public:
		virtual ~BackendAllocator(void) override {}

		virtual void * realloc(void * ptr, size_t size, size_t alignment, const char *, uint32_t) override
		{
			if (size == 0) {
				_aligned_free(ptr);
				return(NULL);
			}

			const size_t cachelinealignment = BX_CACHE_LINE_SIZE;
			alignment = std::max(alignment, cachelinealignment);
			return(_aligned_realloc(ptr, size, alignment));
		}
};

static BackendAllocator _Allocator;


/// <summary>
/// Builds the table that widens a 565 pixel to the 32 bit color the fallback path uploads.
/// </summary>
static void Build_Convert_Table(void)
{
	for (int pixel = 0; pixel < 65536; pixel++) {
		std::uint8_t red;
		std::uint8_t green;
		std::uint8_t blue;
		Rgb565_Widen((std::uint16_t)pixel, red, green, blue);

		_ConvertTable[pixel] = 0xFF000000 | (red << 16) | (green << 8) | blue;
	}
	std::copy(std::begin(_ConvertTable), std::end(_ConvertTable), _KeyedTable);
	_KeyedTable[BACKEND_LAYER_KEY] = 0;
	for (size_t index = 0; index < std::size(_LayerTints); index++) {
		_KeyedTable[BACKEND_LAYER_TINT_KEYS[index]] = _LayerTints[index];
	}
}


static void Ensure_Convert_Tables(void)
{
	if (!_ConvertTablesBuilt) {
		Build_Convert_Table();
		_ConvertTablesBuilt = true;
	}
}


// Where the next presents draw the picture and the map layer, in window pixels from their usual place.
static float _PresentShiftX = 0.0f;
static float _PresentShiftY = 0.0f;


/// <summary>
/// Submits one textured rectangle from (left, top) to (right, bottom). The texture's top left
/// corner maps to (u0, v0) and its bottom right corner to (u1, v1). False means the transient
/// vertex memory ran out and nothing was submitted.
/// </summary>
static bool Submit_Quad_Mapped(bgfx::ViewId view, bgfx::TextureHandle texture, float left, float top, float right, float bottom, float u0, float v0, float u1, float v1, unsigned int samplerflags, bool blend, bgfx::ProgramHandle program, unsigned int colour)
{
	bgfx::TransientVertexBuffer buffer;

	if (bgfx::getAvailTransientVertexBuffer(6, _VertexLayout) < 6) {
		return(false);
	}

	bgfx::allocTransientVertexBuffer(&buffer, 6, _VertexLayout);

	BackendVertex * vertex = (BackendVertex *)buffer.data;

	vertex[0] = { left, top, u0, v0, colour };
	vertex[1] = { right, top, u1, v0, colour };
	vertex[2] = { right, bottom, u1, v1, colour };
	vertex[3] = { left, top, u0, v0, colour };
	vertex[4] = { right, bottom, u1, v1, colour };
	vertex[5] = { left, bottom, u0, v1, colour };

	bgfx::setVertexBuffer(0, &buffer);
	bgfx::setTexture(0, _TextureSampler, texture, samplerflags);
	bgfx::setState(BGFX_STATE_WRITE_RGB | BGFX_STATE_WRITE_A | (blend ? BGFX_STATE_BLEND_ALPHA : 0));
	bgfx::submit(view, bgfx::isValid(program) ? program : _Program);
	return(true);
}


// The part of a texture a quad shows, as the texture coordinates of the quad's edges.
struct QuadSource {
	float U0 = 0.0f;
	float V0 = 0.0f;
	float U1 = 1.0f;
	float V1 = 1.0f;
};


/// <summary>
/// Submits one textured rectangle covering the given destination. False means the
/// transient vertex memory ran out and nothing was submitted.
/// </summary>
static bool Submit_Quad(bgfx::ViewId view, bgfx::TextureHandle texture, float x, float y, float width, float height, unsigned int samplerflags, bool flipv = false, bool blend = false, bgfx::ProgramHandle program = BGFX_INVALID_HANDLE, unsigned int colour = 0xFFFFFFFF, QuadSource const & source = QuadSource())
{
	const float vtop = flipv ? source.V1 : source.V0;
	const float vbottom = flipv ? source.V0 : source.V1;
	return(Submit_Quad_Mapped(view, texture, x, y, x + width, y + height, source.U0, vtop, source.U1, vbottom, samplerflags, blend, program, colour));
}


/// <summary>
/// Submits a picture covering the given destination, with the picture moved inside it by the present shift. The clamping
/// sampler fills the strip the shift uncovers with the pixels beside it, so the picture is not stretched. Without a shift
/// this is Submit_Quad.
/// </summary>
static bool Submit_Shifted_Quad(bgfx::ViewId view, bgfx::TextureHandle texture, float x, float y, float width, float height, unsigned int samplerflags, bool flipv = false, bool blend = false, QuadSource const & source = QuadSource())
{
	// The part shown moves the other way than the picture.
	float const du = _PresentShiftX / width * (source.U1 - source.U0);
	float const dv = _PresentShiftY / height * (source.V1 - source.V0) * (flipv ? -1.0f : 1.0f);
	QuadSource const moved{ source.U0 - du, source.V0 - dv, source.U1 - du, source.V1 - dv };
	return(Submit_Quad(view, texture, x, y, width, height, samplerflags, flipv, blend, BGFX_INVALID_HANDLE, 0xFFFFFFFF, moved));
}


/// <summary>
/// True while the present shift is not a whole number of pixels. Such a picture is drawn with
/// linear sampling, because point sampling would snap it back to whole pixels.
/// </summary>
static bool Present_Shift_Is_Fractional(void)
{
	return(_PresentShiftX != std::floor(_PresentShiftX) || _PresentShiftY != std::floor(_PresentShiftY));
}


/// <summary>
/// Builds an orthographic projection over a target measured in pixels, with the origin in
/// its top left corner.
/// </summary>
void Backend_Build_Ortho_Projection(float * result, int width, int height)
{
	const float depthnear = 0.0f;
	const float depthfar = 1000.0f;
	const bool homogeneous = bgfx::getCaps()->homogeneousDepth;

	memset(result, 0, sizeof(float) * 16);

	result[0] = 2.0f / (float)width;
	result[5] = -2.0f / (float)height;
	result[10] = homogeneous ? 2.0f / (depthfar - depthnear) : 1.0f / (depthfar - depthnear);
	result[12] = -1.0f;
	result[13] = 1.0f;
	result[14] = homogeneous ? -(depthfar + depthnear) / (depthfar - depthnear) : -depthnear / (depthfar - depthnear);
	result[15] = 1.0f;
}


/// <summary>
/// Sets a view to draw into a target of the given size using pixel coordinates.
/// </summary>
static void Set_View_Transform(bgfx::ViewId view, int width, int height)
{
	float projection[16];
	bgfx::setViewRect(view, 0, 0, (uint16_t)width, (uint16_t)height);
	Backend_Build_Ortho_Projection(projection, width, height);
	bgfx::setViewTransform(view, NULL, projection);
}


/// <summary>
/// Discards the intermediate target the pixel art filter magnifies through.
/// </summary>
static void Destroy_Prescale_Target(void)
{
	Release_Handle(_PrescaleTarget);
	_PrescaleWidth = 0;
	_PrescaleHeight = 0;
}


static void Destroy_Join_Target(void)
{
	Release_Handle(_JoinTarget);
	_JoinWidth = 0;
	_JoinHeight = 0;
}


/// <summary>
/// Makes sure an intermediate target of the presenter has the requested size. A target of another size is made again.
/// </summary>
/// <returns>bool; Is a target of that size ready to render into?</returns>
static bool Ensure_Picture_Target(bgfx::FrameBufferHandle & target, int & targetwidth, int & targetheight, int width, int height)
{
	if (bgfx::isValid(target) && targetwidth == width && targetheight == height) {
		return(true);
	}

	Release_Handle(target);
	targetwidth = 0;
	targetheight = 0;

	const bgfx::Caps * caps = bgfx::getCaps();
	if (width <= 0 || height <= 0 || width > caps->limits.maxTextureSize || height > caps->limits.maxTextureSize) {
		return(false);
	}

	target = bgfx::createFrameBuffer((uint16_t)width, (uint16_t)height, bgfx::TextureFormat::BGRA8, BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP);
	if (!bgfx::isValid(target)) {
		return(false);
	}

	targetwidth = width;
	targetheight = height;
	return(true);
}


/// <summary>
/// Makes sure the pixel art filter has an intermediate target of the requested size.
/// </summary>
/// <returns>bool; Is a target of that size ready to render into?</returns>
static bool Ensure_Prescale_Target(int width, int height)
{
	return(Ensure_Picture_Target(_PrescaleTarget, _PrescaleWidth, _PrescaleHeight, width, height));
}


static void Destroy_Mask(BackendMask & mask)
{
	Release_Handle(mask.Handle);
	mask.Width = 0;
	mask.Height = 0;
	mask.Uploaded = false;
	mask.Diff.Invalidate();
}


// Counts one texture upload of the given bytes for the perf log.
static void Count_Upload(std::uint64_t bytes)
{
	Perf_Count(PERF_COUNT_UPLOAD_BYTES, bytes);
	Perf_Count(PERF_COUNT_UPLOADS);
	Slow_Draw_Note_Upload(bytes);
}


/// <summary>
/// While upload checking is on, counts a check and a mismatch when the copy kept for a texture differs from the
/// picture it was brought up to date with.
/// </summary>
static void Verify_Diff(TileDiffClass const & diff, void const * pixels, int pitch, int width, int height, int bytesperpixel)
{
	if (!_VerifyUploads || diff.Copy() == NULL) {
		return;
	}
	_VerifyChecks++;
	size_t const rowbytes = (size_t)width * bytesperpixel;
	for (int y = 0; y < height; y++) {
		if (std::memcmp(diff.Copy() + (size_t)y * rowbytes, (unsigned char const *)pixels + (ptrdiff_t)y * pitch, rowbytes) != 0) {
			_VerifyMismatches++;
			DebugString("Backend: upload copy differs from the picture at row %d\n", y);
			return;
		}
	}
}


/// <summary>
/// Sends the marked tiles of a picture to a texture as rectangles. Fill writes one rectangle's texels into the
/// memory it is given, rows packed at the pitch it is given.
/// </summary>
template <class Fill>
static void Send_Tiles(bgfx::TextureHandle texture, TileGridClass const & grid, int texelbytes, Fill fill)
{
	grid.Rects(_Rects);
	if (_Rects.empty()) {
		return;
	}
	std::uint64_t total = 0;
	for (TileRect const & rect : _Rects) {
		uint32_t const pitch = (uint32_t)(rect.Width * texelbytes);
		bgfx::Memory const * memory = bgfx::alloc(pitch * (uint32_t)rect.Height);
		fill(memory->data, (int)pitch, rect);
		bgfx::updateTexture2D(texture, 0, 0, (uint16_t)rect.X, (uint16_t)rect.Y, (uint16_t)rect.Width, (uint16_t)rect.Height, memory, (uint16_t)pitch);
		total += (std::uint64_t)pitch * rect.Height;
	}
	Count_Upload(total);
}


static void Copy_Tile(unsigned char * dest, int destpitch, unsigned char const * source, int sourcepitch, TileRect const & rect, int texelbytes)
{
	for (int y = 0; y < rect.Height; y++) {
		std::memcpy(dest + (ptrdiff_t)y * destpitch, source + (ptrdiff_t)(rect.Y + y) * sourcepitch + (ptrdiff_t)rect.X * texelbytes, (size_t)rect.Width * texelbytes);
	}
}


/// <summary>
/// Widens a rectangle of 565 pixels to 32 bits. With keyed set, the layer key pixels become zero, which is
/// see-through, and the tint key pixels become their tints.
/// </summary>
static void Widen_Tile(unsigned char * dest, int destpitch, unsigned char const * source, int sourcepitch, TileRect const & rect, bool keyed)
{
	for (int y = 0; y < rect.Height; y++) {
		unsigned short const * in = (unsigned short const *)(source + (ptrdiff_t)(rect.Y + y) * sourcepitch) + rect.X;
		unsigned int * out = (unsigned int *)(dest + (ptrdiff_t)y * destpitch);
		if (keyed) {
			for (int x = 0; x < rect.Width; x++) {
				out[x] = _KeyedTable[in[x]];
			}
		} else {
			for (int x = 0; x < rect.Width; x++) {
				out[x] = _ConvertTable[in[x]];
			}
		}
	}
}


// Sends the marked tiles of a picture. A keyed picture is always widened to 32 bits with its key pixels
// applied; a plain one is copied as 565 when the frame texture is 565 and widened to 32 bits otherwise.
static void Send_Picture(bgfx::TextureHandle texture, TileGridClass const & grid, unsigned char const * source, int pitch, bool keyed)
{
	if (!keyed && _FrameIs565) {
		Send_Tiles(texture, grid, 2, [&](unsigned char * dest, int destpitch, TileRect const & rect) {
			Copy_Tile(dest, destpitch, source, pitch, rect, 2);
		});
	} else {
		Send_Tiles(texture, grid, 4, [&](unsigned char * dest, int destpitch, TileRect const & rect) {
			Widen_Tile(dest, destpitch, source, pitch, rect, keyed);
		});
	}
}


// Returns the mask as width by height texels. A mask whose readable part is smaller is copied into scratch,
// zero outside the readable part, and outpitch is then width; otherwise mask itself is returned with pitch.
static unsigned char const * Pad_Mask(std::vector<unsigned char> & scratch, unsigned char const * mask, int pitch, int readwidth, int readheight, int width, int height, int & outpitch)
{
	outpitch = pitch;
	if (readwidth >= width && readheight >= height) {
		return(mask);
	}
	scratch.assign((size_t)width * height, 0);
	int const copywidth = std::min(width, readwidth);
	int const copyheight = std::min(height, readheight);
	for (int y = 0; y < copyheight; y++) {
		std::memcpy(&scratch[(size_t)y * width], mask + (ptrdiff_t)y * pitch, (size_t)copywidth);
	}
	outpitch = width;
	return(scratch.data());
}


/// <summary>
/// Uploads one mask, making its R8 texture first when the size changed. Only the readable part of the
/// source is used; texels beyond it are zero. Only the tiles that changed since the last upload are sent.
/// False means nothing was uploaded: the mask is not available, such as when the hardware cannot sample
/// R8, or the source has no readable pixels.
/// </summary>
static bool Upload_Mask(BackendMask & mask, unsigned char const * pixels, int pitch, int readwidth, int readheight, int width, int height)
{
	if (pixels == NULL || readwidth <= 0 || readheight <= 0 || width <= 0 || height <= 0) {
		return(false);
	}
	if (!bgfx::isValid(mask.Handle) || mask.Width != width || mask.Height != height) {
		Destroy_Mask(mask);
		const bgfx::Caps * caps = bgfx::getCaps();
		if ((caps->formats[bgfx::TextureFormat::R8] & BGFX_CAPS_FORMAT_TEXTURE_2D) == 0) {
			return(false);
		}
		if (width > caps->limits.maxTextureSize || height > caps->limits.maxTextureSize) {
			return(false);
		}
		mask.Handle = Create_Texture(width, height, bgfx::TextureFormat::R8);
		if (!bgfx::isValid(mask.Handle)) {
			return(false);
		}
		mask.Width = width;
		mask.Height = height;
		mask.Diff.Reset(width, height, 1);
	}

	// A source smaller than the texture is padded with zero, since the pitch of a mask may be wider than the picture.
	int sourcepitch = pitch;
	unsigned char const * source = Pad_Mask(mask.Effective, pixels, pitch, readwidth, readheight, width, height, sourcepitch);

	_MaskGrid.Resize(width, height);
	mask.Diff.Compare(source, sourcepitch, _MaskGrid);
	Verify_Diff(mask.Diff, source, sourcepitch, width, height, 1);
	Send_Tiles(mask.Handle, _MaskGrid, 1, [&](unsigned char * dest, int destpitch, TileRect const & rect) {
		Copy_Tile(dest, destpitch, source, sourcepitch, rect, 1);
	});
	mask.Uploaded = true;
	return(true);
}


/// <summary>
/// Sets the mask target as the view the emissive masks are drawn into. It is cleared to zero first, so a
/// pixel that no mask covers reads zero in the composite.
/// </summary>
static void Begin_Mask_View(void)
{
	bgfx::setViewFrameBuffer(VIEW_MASK, _MaskTarget);
	bgfx::setViewClear(VIEW_MASK, BGFX_CLEAR_COLOR, 0x00000000);
	bgfx::setViewMode(VIEW_MASK, bgfx::ViewMode::Sequential);
	Set_View_Transform(VIEW_MASK, _DrawableWidth, _DrawableHeight);
}


/// <summary>
/// Draws a mask into the mask target over a rectangle of the window, where the colour picture is drawn.
/// The texture is an R8 mask or a keyed mask, and the draw reads its red channel. A zero draw writes zero
/// over the rectangle instead, using the texture only for its shape. The mask is point sampled.
/// </summary>
static bool Submit_Mask(bgfx::TextureHandle texture, float x, float y, float width, float height, bool blend, bool zero, QuadSource const & source = QuadSource())
{
	unsigned int const sampler = BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP | BGFX_SAMPLER_POINT;
	_MaskDrawn = true;
	return(Submit_Quad(VIEW_MASK, texture, x, y, width, height, sampler, false, blend, BGFX_INVALID_HANDLE, zero ? 0x00000000u : 0xFFFFFFFFu, source));
}


static bgfx::FrameBufferHandle Frame_Target(void);


/// <summary>
/// Draws the finished mask target over the frame's target, as the picture, once every mask draw of the frame is in.
/// The autotest probe uses it, so a capture holds the mask in its red channel.
/// </summary>
static void Show_Mask_Probe(bool lit)
{
	// With lit, the scene is taken to be a light everywhere: a mask of 255 over the window, in the view of the scene's
	// masks, before any overlay zeroes it. That makes a test independent of what the scene draws.
	if (lit) {
		if (!bgfx::isValid(_ProbeLit)) {
			unsigned char const full = 255;
			_ProbeLit = Create_Texture(1, 1, bgfx::TextureFormat::R8);
			if (bgfx::isValid(_ProbeLit)) {
				bgfx::updateTexture2D(_ProbeLit, 0, 0, 0, 0, 1, 1, bgfx::copy(&full, 1));
			}
		}
		if (bgfx::isValid(_ProbeLit)) {
			Submit_Mask(_ProbeLit, 0.0f, 0.0f, (float)_DrawableWidth, (float)_DrawableHeight, false, false);
		}
	}

	bgfx::setViewFrameBuffer(VIEW_MASK_SHOW, Frame_Target());
	bgfx::setViewMode(VIEW_MASK_SHOW, bgfx::ViewMode::Sequential);
	Set_View_Transform(VIEW_MASK_SHOW, _DrawableWidth, _DrawableHeight);
	unsigned int const sampler = BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP | BGFX_SAMPLER_POINT;
	Submit_Quad(VIEW_MASK_SHOW, bgfx::getTexture(_MaskTarget), 0.0f, 0.0f, (float)_DrawableWidth, (float)_DrawableHeight, sampler);
}


static void Destroy_Layer(void)
{
	Destroy_Mask(_LayerMask);
	Release_Handle(_LayerTexture);
	Release_Handle(_KeyedFrameTexture);
	Release_Handle(_KeyedMaskTexture);
	_LayerWidth = 0;
	_LayerHeight = 0;
	_LayerUploaded = false;
	_KeyedFrameUploaded = false;
	_KeyedMaskUploaded = false;
	_KeyedMaskCurrent = false;
	_LayerDiff.Invalidate();
	_KeyedDiff.Invalidate();
	_KeyedMaskDiff.Invalidate();
}


/// <summary>
/// Uploads a new layer picture, making its texture first when the size changed. False means the
/// layer cannot be drawn.
/// </summary>
static bool Upload_Layer(BackendLayer const & layer)
{
	if (layer.Width <= 0 || layer.Height <= 0) {
		return(false);
	}

	if (!bgfx::isValid(_LayerTexture) || _LayerWidth != layer.Width || _LayerHeight != layer.Height) {
		Release_Handle(_LayerTexture);
		Destroy_Mask(_LayerMask);

		const bgfx::Caps * caps = bgfx::getCaps();
		if (layer.Width > caps->limits.maxTextureSize || layer.Height > caps->limits.maxTextureSize) {
			_LayerTexture = BGFX_INVALID_HANDLE;
			return(false);
		}
		_LayerTexture = Create_Texture(layer.Width, layer.Height, _FrameIs565 ? bgfx::TextureFormat::B5G6R5 : bgfx::TextureFormat::BGRA8);
		if (!bgfx::isValid(_LayerTexture)) {
			return(false);
		}
		_LayerWidth = layer.Width;
		_LayerHeight = layer.Height;
		_LayerUploaded = false;
		_LayerDiff.Reset(layer.Width, layer.Height, 2);
	}

	unsigned char const * source = (unsigned char const *)layer.Pixels;
	int const sourcepitch = layer.Pitch;
	_Grid.Resize(layer.Width, layer.Height);
	_LayerDiff.Compare(source, sourcepitch, _Grid);
	Verify_Diff(_LayerDiff, source, sourcepitch, layer.Width, layer.Height, 2);
	Send_Picture(_LayerTexture, _Grid, source, sourcepitch, false);
	_LayerUploaded = true;
	return(true);
}


/// <summary>
/// Uploads the frame with its key pixels made see-through. False means it could not be.
/// </summary>
static bool Upload_Keyed_Frame(void const * pixels, int pitch)
{
	if (!bgfx::isValid(_KeyedFrameTexture)) {
		_KeyedFrameTexture = Create_Texture(_FrameWidth, _FrameHeight, bgfx::TextureFormat::BGRA8);
		if (!bgfx::isValid(_KeyedFrameTexture)) {
			return(false);
		}
		_KeyedDiff.Reset(_FrameWidth, _FrameHeight, 2);
	}
	Ensure_Convert_Tables();

	unsigned char const * source = (unsigned char const *)pixels;
	_KeyedGrid.Resize(_FrameWidth, _FrameHeight);
	_KeyedDiff.Compare(source, pitch, _KeyedGrid, _KeyedRows.For(_FrameHeight));
	_KeyedRows.Restart(_FrameHeight);
	Verify_Diff(_KeyedDiff, source, pitch, _FrameWidth, _FrameHeight, 2);
	Send_Picture(_KeyedFrameTexture, _KeyedGrid, source, pitch, true);
	return(true);
}


/// <summary>
/// Uploads the keyed mask for a frame: the frame's emissive mask in the red channel, and alpha zero where
/// the frame has the layer key. Red is zero wherever no mask is given or the mask's readable size does
/// not reach. False means it could not be made.
/// </summary>
static bool Upload_Keyed_Mask(void const * pixels, int pitch, unsigned char const * mask, int maskpitch, int maskwidth, int maskheight, unsigned char const * lit)
{
	_KeyedMaskUploaded = false;
	bool const wascurrent = _KeyedMaskCurrent;
	_KeyedMaskCurrent = false;
	if (!bgfx::isValid(_KeyedMaskTexture)) {
		_KeyedMaskTexture = Create_Texture(_FrameWidth, _FrameHeight, bgfx::TextureFormat::BGRA8);
		if (!bgfx::isValid(_KeyedMaskTexture)) {
			return(false);
		}
		_KeyedMaskDiff.Reset(_FrameWidth, _FrameHeight, 1);
	}

	// The texture follows the keyed frame texture: it changes where the frame changed, and where the mask changed.
	// Without a keyed upload beside it, or when the mask appears or goes, every tile is sent.
	bool const masked = (mask != NULL && maskwidth > 0 && maskheight > 0);
	bool const full = !wascurrent || masked != _KeyedMaskMasked;
	_MaskGrid.Resize(_FrameWidth, _FrameHeight);
	unsigned char const * value = NULL;
	int valuepitch = 0;
	if (masked) {
		value = Pad_Mask(_KeyedMaskEffective, mask, maskpitch, maskwidth, maskheight, _FrameWidth, _FrameHeight, valuepitch);
		if (full) {
			_KeyedMaskDiff.Invalidate();
		}
		bool const listed = lit != NULL && value == mask;
		unsigned char const * rows = NULL;
		if (listed && _KeyedMaskDiff.Is_Valid() && _KeyedMaskLitKnown && (int)_KeyedMaskLit.size() == _FrameHeight) {
			_KeyedMaskRows.resize((size_t)_FrameHeight);
			for (int y = 0; y < _FrameHeight; y++) {
				_KeyedMaskRows[y] = (lit[y] | _KeyedMaskLit[y]) != 0 ? TILE_ROW_ALL : 0;
			}
			rows = _KeyedMaskRows.data();
		}
		_KeyedMaskDiff.Compare(value, valuepitch, _MaskGrid, rows);
		Verify_Diff(_KeyedMaskDiff, value, valuepitch, _FrameWidth, _FrameHeight, 1);
		if (listed) {
			_KeyedMaskLit.assign(lit, lit + _FrameHeight);
		}
		_KeyedMaskLitKnown = listed;
	} else {
		_KeyedMaskDiff.Invalidate();
		_KeyedMaskLitKnown = false;
	}
	if (full) {
		_MaskGrid.Mark_All();
	} else {
		_MaskGrid.Add(_KeyedGrid);
	}

	// A BGRA8 pixel is blue, green, red, alpha from its lowest byte up, so red sits at bit 16 and alpha at bit 24.
	unsigned char const * frame = (unsigned char const *)pixels;
	auto fill = [&](unsigned char * dest, int destpitch, TileRect const & rect) {
		for (int y = 0; y < rect.Height; y++) {
			unsigned short const * in = (unsigned short const *)(frame + (ptrdiff_t)(rect.Y + y) * pitch) + rect.X;
			unsigned char const * red = (value != NULL) ? value + (ptrdiff_t)(rect.Y + y) * valuepitch + rect.X : NULL;
			unsigned int * out = (unsigned int *)(dest + (ptrdiff_t)y * destpitch);
			for (int x = 0; x < rect.Width; x++) {
				unsigned int const alpha = (in[x] == BACKEND_LAYER_KEY) ? 0u : 255u;
				out[x] = (alpha << 24) | ((red != NULL ? (unsigned int)red[x] : 0u) << 16);
			}
		}
	};
	Send_Tiles(_KeyedMaskTexture, _MaskGrid, 4, fill);

	// With checking on, the sent rectangles are also applied to a copy of the texture, which must equal the whole
	// picture's conversion.
	if (_VerifyUploads) {
		std::vector<unsigned int> & mirror = _VerifyMaskMirror;
		// A texture that was already current when checking began cannot be rebuilt from the rectangles, so the
		// first check after that has no copy to compare and starts one.
		bool const unseeded = mirror.size() != (size_t)_FrameWidth * _FrameHeight;
		if (unseeded || !wascurrent) {
			mirror.assign((size_t)_FrameWidth * _FrameHeight, 0);
		}
		for (TileRect const & rect : _Rects) {
			fill((unsigned char *)&mirror[(size_t)rect.Y * _FrameWidth + rect.X], _FrameWidth * 4, rect);
		}
		TileRect const whole = {0, 0, _FrameWidth, _FrameHeight};
		std::vector<unsigned int> expected((size_t)_FrameWidth * _FrameHeight);
		fill((unsigned char *)expected.data(), _FrameWidth * 4, whole);
		if (unseeded && wascurrent) {
			mirror = expected;
		}
		_VerifyChecks++;
		if (std::memcmp(mirror.data(), expected.data(), expected.size() * 4) != 0) {
			_VerifyMismatches++;
			DebugString("Backend: keyed mask copy differs from the picture\n");
		}
	}
	_KeyedMaskMasked = masked;
	_KeyedMaskCurrent = true;
	_KeyedMaskUploaded = true;
	return(true);
}


/// <summary>
/// Reports whether the renderer can present an HDR10 back buffer.
/// </summary>
/// <returns>bool; Can the renderer present RGB10A2 with HDR10 metadata?</returns>
static bool HDR_Caps_Available(void)
{
	bgfx::Caps const * caps = bgfx::getCaps();
	if ((caps->supported & BGFX_CAPS_HDR10) == 0) {
		DebugString("HDR: the renderer reports no HDR10 support\n");
		return(false);
	}
	if ((caps->formats[bgfx::TextureFormat::RGB10A2] & BGFX_CAPS_FORMAT_TEXTURE_BACKBUFFER) == 0) {
		DebugString("HDR: RGB10A2 is not a back buffer format on this renderer\n");
		return(false);
	}
	return(true);
}


/// <summary>
/// Builds the reset flags, which carry HDR10 when the back buffer is HDR10.
/// </summary>
static unsigned int Reset_Flags(bool vsync, bool hdr)
{
	return(BGFX_RESET_FLIP_AFTER_RENDER | (vsync ? BGFX_RESET_VSYNC : BGFX_RESET_NONE) | (hdr ? BGFX_RESET_HDR10 : BGFX_RESET_NONE));
}


/// <summary>
/// Frees the scene and shot targets. The next Ensure_Targets makes them again at the current size. A
/// capture still being read keeps its readback texture until it is written.
/// </summary>
static void Destroy_Targets(void)
{
	Release_Handle(_SceneTarget);
	Release_Handle(_ShotTarget);
	Release_Handle(_MaskTarget);
	Release_Handle(_ProbeLit);
	if (!_ReadbackPending && bgfx::isValid(_ReadbackTexture)) {
		Release_Handle(_ReadbackTexture);
		_ReadbackPixels.clear();
	}
}


// Creates a BGRA8 target the size of the drawable area. A failure is logged under the name what.
static bool Make_Drawable_Target(bgfx::FrameBufferHandle & target, char const * what)
{
	target = bgfx::createFrameBuffer((uint16_t)_DrawableWidth, (uint16_t)_DrawableHeight, bgfx::TextureFormat::BGRA8, BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP);
	if (!bgfx::isValid(target)) {
		DebugString("Video: could not create the %s at %dx%d\n", what, _DrawableWidth, _DrawableHeight);
		return(false);
	}
	return(true);
}


/// <summary>
/// Makes the targets the current routing needs, at the drawable size.
/// </summary>
/// <returns>bool; Does every target the routing needs exist?</returns>
static bool Ensure_Targets(void)
{
	if (_Routed && !bgfx::isValid(_SceneTarget) && !Make_Drawable_Target(_SceneTarget, "scene target")) {
		return(false);
	}
	if (Masks_Wanted() && !bgfx::isValid(_MaskTarget) && !Make_Drawable_Target(_MaskTarget, "emissive mask target")) {
		return(false);
	}
	if (_HdrActive && !bgfx::isValid(_ShotTarget) && !Make_Drawable_Target(_ShotTarget, "screenshot target")) {
		return(false);
	}
	if (_HdrActive && !bgfx::isValid(_ReadbackTexture)) {
		uint64_t const flags = BGFX_TEXTURE_BLIT_DST | BGFX_TEXTURE_READ_BACK | BGFX_SAMPLER_MIN_POINT | BGFX_SAMPLER_MAG_POINT | BGFX_SAMPLER_MIP_POINT | BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP;
		_ReadbackTexture = Create_Texture(_DrawableWidth, _DrawableHeight, bgfx::TextureFormat::BGRA8, flags);
		if (!bgfx::isValid(_ReadbackTexture)) {
			DebugString("Video: could not create the screenshot readback at %dx%d\n", _DrawableWidth, _DrawableHeight);
			return(false);
		}
		_ReadbackPixels.assign((size_t)_DrawableWidth * (size_t)_DrawableHeight * 4, 0);
	}
	return(true);
}


/// <summary>
/// Decides whether frames reach the window through the scene target. They do under HDR10 output and
/// whenever the colour adjustment is not the identity.
/// </summary>
static void Update_Routing(void)
{
	_Routed = _Initialized && bgfx::isValid(_CompositeProgram) && (_HdrActive || !HDR_Colour_Adjust_Is_Identity(_ColourAdjust));
}


/// <summary>
/// Returns the target the frame is drawn into: the scene target when frames are routed, else the window.
/// </summary>
static bgfx::FrameBufferHandle Frame_Target(void)
{
	bgfx::FrameBufferHandle const window = BGFX_INVALID_HANDLE;
	if (_Routed) {
		return(_SceneTarget);
	}
	return(window);
}


/// <summary>
/// Draws the scene target into a target through the composite shader, applying the colour adjustment.
/// </summary>
/// <param name="view">The view to draw with.</param>
/// <param name="target">The target to draw into; the window when invalid.</param>
/// <param name="hdr">True to encode ST.2084 with Rec.2020 primaries; false to encode sRGB.</param>
static void Submit_Composite(bgfx::ViewId view, bgfx::FrameBufferHandle target, bool hdr)
{
	bgfx::setViewFrameBuffer(view, target);
	bgfx::setViewClear(view, BGFX_CLEAR_COLOR, 0x000000FF);
	Set_View_Transform(view, _DrawableWidth, _DrawableHeight);

	float const levels[4] = {
		_PaperWhiteNits / HDR_PQ_PEAK_NITS,
		_PeakNits / HDR_PQ_PEAK_NITS,
		hdr ? 1.0f : 0.0f,
		HDR_Colour_Adjust_Is_Identity(_ColourAdjust) ? 0.0f : 1.0f,
	};
	bgfx::setUniform(_CompositeLevels, levels);

	float rows[12];
	for (int row = 0; row < 3; row++) {
		for (int column = 0; column < 3; column++) {
			rows[row * 4 + column] = _ColourAdjust.Matrix[row * 3 + column];
		}
		rows[row * 4 + 3] = 0.0f;
	}
	bgfx::setUniform(_ColourMatrix, rows, 3);

	float const tone[4] = {_ColourAdjust.Brightness, _ColourAdjust.Gamma, 0.0f, 0.0f};
	bgfx::setUniform(_ColourTone, tone);

	// The mask is bound only to an HDR composite that has masks this frame. SDR never reads it.
	bool const masked = hdr && _MaskDrawn && bgfx::isValid(_MaskTarget);
	if (masked) {
		bgfx::setTexture(1, _MaskSampler, bgfx::getTexture(_MaskTarget), BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP | BGFX_SAMPLER_POINT);
	}
	float const maskflags[4] = {masked ? 1.0f : 0.0f, 0.0f, 0.0f, 0.0f};
	bgfx::setUniform(_MaskLevels, maskflags);

	unsigned int const sampler = BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP | BGFX_SAMPLER_POINT;
	Submit_Quad(view, bgfx::getTexture(_SceneTarget), 0.0f, 0.0f, (float)_DrawableWidth, (float)_DrawableHeight, sampler, false, false, _CompositeProgram);
}


/// <summary>
/// Writes the capture of the drawable area that the readback has finished.
/// </summary>
static void Write_Capture(void)
{
	_ReadbackPending = false;
	if (_ReadbackPath == MeasurePath) {
		Log_Measure(_ReadbackPixels.data(), (uint32_t)_DrawableWidth, (uint32_t)_DrawableHeight, (uint32_t)_DrawableWidth * 4, false);
		_CapturesPending--;
		return;
	}
	Write_Capture_File(_ReadbackPath.c_str(), (uint32_t)_DrawableWidth, (uint32_t)_DrawableHeight, (uint32_t)_DrawableWidth * 4, _ReadbackPixels.data(), false);
	_CapturesPending--;
}


/// <summary>
/// Copies the SDR picture of the frame into the readback texture and starts reading it back. The picture is
/// the scene target, or a composite of it when a colour adjustment applies.
/// </summary>
static void Start_Capture(void)
{
	bgfx::TextureHandle source = bgfx::getTexture(_SceneTarget);
	if (!HDR_Colour_Adjust_Is_Identity(_ColourAdjust)) {
		Submit_Composite(VIEW_SHOT, _ShotTarget, false);
		source = bgfx::getTexture(_ShotTarget);
	}
	bgfx::blit(VIEW_READBACK, _ReadbackTexture, 0, 0, source);
	_ReadbackFrame = bgfx::readTexture(_ReadbackTexture, _ReadbackPixels.data());
	_ReadbackPending = true;
	_ShotRequested = false;
}


static bool _ViewTimes = false;

static void Add_Map_View_Times(bgfx::Stats const & stats)
{
	if (stats.gpuTimerFreq <= 0) {
		return;
	}
	for (int i = 0; i < stats.numViews; i++) {
		bgfx::ViewStats const & view = stats.viewStats[i];
		if (view.gpuTimeEnd <= view.gpuTimeBegin) {
			continue;
		}
		double const milliseconds = (double)(view.gpuTimeEnd - view.gpuTimeBegin) * 1000.0 / (double)stats.gpuTimerFreq;
		if (view.view == VIEW_MAPSHADOW) {
			Perf_Add_Time(PERF_GPU_MAP_SHADOW, milliseconds);
		} else if (view.view >= VIEW_MAPDRAW && view.view <= VIEW_MAPWAVE_LAST) {
			Perf_Add_Time(PERF_GPU_MAP_DRAW, milliseconds);
		} else if (view.view == VIEW_MAPPLANE || view.view == VIEW_MAPMASK) {
			Perf_Add_Time(PERF_GPU_MAP_MASK, milliseconds);
		}
	}
}


static uint32_t Submit_Frame(void)
{
	uint32_t const frame = bgfx::frame();
	RenderThread_Note_Frame();
	return(frame);
}


/// <summary>
/// Waits for a pending capture to finish reading and writes it, so its buffer is free before the targets change size.
/// </summary>
static void Finish_Capture(void)
{
	for (int attempt = 0; attempt < 4 && _ReadbackPending; attempt++) {
		_LastFrame = Submit_Frame();
		if (_LastFrame >= _ReadbackFrame) {
			Write_Capture();
		}
	}
}


static void Stop_Renderer(void)
{
	bgfx::shutdown();
	RenderThread_Stop();
}


// The vendor and device numbers and the name of the graphics card Windows ranks fastest. False means
// the system does not rank its cards, and the numbers are left as they were.
static bool Fastest_Graphics_Card(uint16_t & vendor, uint16_t & device, char * name, int namesize)
{
#ifdef _WIN32
	IDXGIFactory6 * factory = NULL;
	if (FAILED(CreateDXGIFactory1(__uuidof(IDXGIFactory6), (void **)&factory))) {
		return(false);
	}
	bool found = false;
	IDXGIAdapter1 * adapter = NULL;
	if (SUCCEEDED(factory->EnumAdapterByGpuPreference(0, DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE, __uuidof(IDXGIAdapter1), (void **)&adapter))) {
		DXGI_ADAPTER_DESC1 desc;
		if (SUCCEEDED(adapter->GetDesc1(&desc)) && (desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) == 0) {
			vendor = (uint16_t)desc.VendorId;
			device = (uint16_t)desc.DeviceId;
			WideCharToMultiByte(CP_UTF8, 0, desc.Description, -1, name, namesize, NULL, NULL);
			found = true;
		}
		adapter->Release();
	}
	factory->Release();
	return(found);
#else
	(void)vendor;
	(void)device;
	(void)name;
	(void)namesize;
	return(false);
#endif
}


/// <summary>
/// Starts the renderer on the window, with an HDR10 back buffer when hdr is set. With fallback, a graphics API
/// that does not start gives way to the next one bgfx ranks; without it only the API asked for is tried.
/// </summary>
/// <returns>bool; Did the renderer start with the back buffer asked for? Nothing is left running on false.</returns>
static bool Start_Renderer(NativeWindow const & window, int drawablewidth, int drawableheight, BackendRenderer renderer, bool vsync, bool hdr, bool renderthread, bool fastestgpu, bool fallback)
{
	_HdrActive = false;
	_Routed = false;
	_ResetFlags = Reset_Flags(vsync, hdr);

	bgfx::Init init;
	init.platformData.ndt = window.Display;
	init.platformData.nwh = window.Handle;
	init.platformData.type = window.Type == NATIVE_WINDOW_WAYLAND
		? bgfx::NativeWindowHandleType::Wayland
		: bgfx::NativeWindowHandleType::Default;
	init.resolution.width = (uint32_t)drawablewidth;
	init.resolution.height = (uint32_t)drawableheight;
	init.resolution.reset = _ResetFlags;
	if (hdr) {
		init.resolution.formatColor = bgfx::TextureFormat::RGB10A2;
	}
	init.callback = &_Callback;
	init.allocator = &_Allocator;
	// With fallback, an API that fails to start is struck off for the rest of the process and another one starts.
	init.fallback = fallback;
	init.limits.maxTransientVbSize = TRANSIENT_VERTEX_BYTES;
	// bgfx sizes its draw lists by the last frames and drops the draws of a frame that needs more, so a quiet game
	// lost the end of its first busy frame. A fixed size of bgfx's most drops none.
	init.limits.numDrawCalls = BGFX_DRAW_CALLS;
	init.limits.numDrawCallPeakFrames = 0;

	switch (renderer) {
		case BACKEND_RENDERER_D3D11:
			init.type = bgfx::RendererType::Direct3D11;
			break;

		case BACKEND_RENDERER_D3D12:
			init.type = bgfx::RendererType::Direct3D12;
			break;

		case BACKEND_RENDERER_VULKAN:
			init.type = bgfx::RendererType::Vulkan;
			break;

		case BACKEND_RENDERER_OPENGL:
			init.type = bgfx::RendererType::OpenGL;
			break;

		default:
			init.type = bgfx::RendererType::Count;
			break;
	}

	// Left alone, the renderer takes the first graphics card the system lists, which on a machine with
	// two is often the slower one built into the processor.
	char card[128] = "";
	if (fastestgpu && Fastest_Graphics_Card(init.vendorId, init.deviceId, card, sizeof(card))) {
		DebugString("Video: asking for the graphics card %s\n", card);
	}

	if (renderthread) {
		RenderThread_Start();
	}
	if (!bgfx::init(init)) {
		RenderThread_Stop();
		if (hdr) {
			DebugString("HDR: the renderer did not start with an RGB10A2 back buffer\n");
		}
		return(false);
	}
	RenderThread_After_Init();

	if (hdr && !HDR_Caps_Available()) {
		Stop_Renderer();
		return(false);
	}

	_VertexLayout = Make_Ui_Vertex_Layout();

	_Program = Create_Embedded_Program(_EmbeddedShaders, "vs_ocornut_imgui", _EmbeddedShaders, "fs_ocornut_imgui");
	if (!bgfx::isValid(_Program)) {
		Stop_Renderer();
		return(false);
	}

	_TextureSampler = bgfx::createUniform("s_tex", bgfx::UniformType::Sampler);

	if (!bgfx::isValid(_Program) || !bgfx::isValid(_TextureSampler)) {
		Stop_Renderer();
		return(false);
	}

	// The composite pass draws the scene target to the window. Renderers without its shader keep the direct path.
	_CompositeProgram = Create_Embedded_Program(_EmbeddedShaders, "vs_ocornut_imgui", _CompositeShaders, "fs_composite");
	_CompositeLevels = bgfx::createUniform("u_compositeLevels", bgfx::UniformType::Vec4);
	_ColourMatrix = bgfx::createUniform("u_colourMatrix", bgfx::UniformType::Vec4, 3);
	_ColourTone = bgfx::createUniform("u_colourTone", bgfx::UniformType::Vec4);
	_MaskSampler = bgfx::createUniform("s_mask", bgfx::UniformType::Sampler);
	_MaskLevels = bgfx::createUniform("u_maskLevels", bgfx::UniformType::Vec4);

	if (hdr && !bgfx::isValid(_CompositeProgram)) {
		DebugString("HDR: the composite shader is not available for this renderer\n");
		Stop_Renderer();
		return(false);
	}

	_Initialized = true;
	_HdrActive = hdr;
	Update_Routing();
	if (!Ensure_Targets()) {
		Backend_Shutdown();
		return(false);
	}
	return(true);
}


// Starts the renderer with an HDR10 back buffer when hdr is set and the renderer can give one, and SDR otherwise.
static bool Init_Renderer(NativeWindow const & window, int drawablewidth, int drawableheight, BackendRenderer renderer, bool vsync, bool hdr, bool renderthread, bool fastestgpu, bool fallback)
{
	if (!renderthread) {
		bgfx::renderFrame();
	}

	_DrawableWidth = drawablewidth;
	_DrawableHeight = drawableheight;

	if (hdr && Start_Renderer(window, drawablewidth, drawableheight, renderer, vsync, true, renderthread, fastestgpu, fallback)) {
		return(true);
	}
	if (hdr) {
		DebugString("HDR: starting the SDR back buffer instead\n");
	}
	return(Start_Renderer(window, drawablewidth, drawableheight, renderer, vsync, false, renderthread, fastestgpu, fallback));
}


static BackendRenderer Running_Renderer(void)
{
	switch (bgfx::getRendererType()) {
		case bgfx::RendererType::Direct3D11:
			return(BACKEND_RENDERER_D3D11);
		case bgfx::RendererType::Direct3D12:
			return(BACKEND_RENDERER_D3D12);
		case bgfx::RendererType::Vulkan:
			return(BACKEND_RENDERER_VULKAN);
		case bgfx::RendererType::OpenGL:
			return(BACKEND_RENDERER_OPENGL);
		default:
			return(BACKEND_RENDERER_AUTO);
	}
}


// What the renderer runs with, kept so a restart after a lost device asks for the same graphics API and back buffer.
struct StartRequest
{
	NativeWindow Window;
	BackendRenderer Renderer;
	bool Hdr;
	bool RenderThread;
	bool FastestGpu;
};
static StartRequest _Started = { {NATIVE_WINDOW_DEFAULT, NULL, NULL}, BACKEND_RENDERER_AUTO, false, false, false };

// Set from Backend_Release_Lost_Device until a restart succeeds, with the frame size the restart makes again.
static bool _Down = false;
static int _DownFrameWidth = 0;
static int _DownFrameHeight = 0;

// The devicelost autotest step: a loss reported after the next frame, and the restarts to refuse after it.
static bool _SimulateLoss = false;
static int _RefusedRestarts = 0;


/// <summary>
/// Starts the renderer on an existing window. An HDR10 request that the renderer cannot honour starts
/// the SDR back buffer instead.
/// </summary>
/// <param name="window">The window the frame is presented into.</param>
/// <param name="drawablewidth">The drawable area's width in physical pixels.</param>
/// <param name="drawableheight">The drawable area's height in physical pixels.</param>
/// <param name="renderer">Which graphics API to ask for, or auto to let bgfx decide.</param>
/// <param name="vsync">Should presents wait for the display's refresh?</param>
/// <param name="hdr">Should the back buffer be HDR10?</param>
/// <param name="renderthread">Should the graphics device run on its own thread (docs/RENDER_THREAD.md)?</param>
/// <param name="fastestgpu">Should the renderer run on the graphics card Windows ranks fastest, instead of the first one listed?</param>
/// <returns>bool; Did the renderer start?</returns>
bool Backend_Init(NativeWindow const & window, int drawablewidth, int drawableheight, BackendRenderer renderer, bool vsync, bool hdr, bool renderthread, bool fastestgpu)
{
	if (_Initialized) {
		return(true);
	}

	if (Running_On_Wine()) {
		for (BackendRenderer const api : Wine_Renderer_Order(renderer)) {
			// Only Direct3D 11 is run on a thread of its own, as in Video_Init.
			bool const threaded = renderthread && api == BACKEND_RENDERER_D3D11;
			if (Init_Renderer(window, drawablewidth, drawableheight, api, vsync, hdr && api == BACKEND_RENDERER_D3D11, threaded, fastestgpu, false)) {
				_Started = { window, Running_Renderer(), _HdrActive, threaded, fastestgpu };
				return(true);
			}
			DebugString("Video: graphics API %d did not start on %s\n", (int)api, Wine_Description());
		}
		return(false);
	}

	if (!Init_Renderer(window, drawablewidth, drawableheight, renderer, vsync, hdr, renderthread, fastestgpu, true)) {
		return(false);
	}
	_Started = { window, Running_Renderer(), _HdrActive, renderthread, fastestgpu };
	return(true);
}


bool Backend_Device_Lost(void)
{
	return(_DeviceLost.load() || _Down);
}


bool Backend_Waits_For_Hdr(void)
{
	return(_Initialized && _Started.Hdr && !_HdrActive);
}


void Backend_Ask_For_Restart(char const * reason)
{
	std::snprintf(_LostReason, sizeof(_LostReason), "%s", reason);
	_DeviceLost.store(true);
}


char const * Backend_Lost_Reason(void)
{
	return(_LostReason);
}


void Backend_Release_Lost_Device(void)
{
	if (_Down) {
		return;
	}
	_DownFrameWidth = _FrameWidth;
	_DownFrameHeight = _FrameHeight;
	// A capture waiting for the lost device's pixels is dropped; a step that asked for one fails on its timeout.
	_ReadbackPending = false;
	{
		std::lock_guard<std::mutex> lock(_MeasuresLock);
		_Measures.clear();
	}
	Backend_Shutdown();
	_DeviceLost.store(false);
	_Down = true;
}


bool Backend_Restart(void)
{
	if (!_Down) {
		return(true);
	}
	if (_RefusedRestarts > 0) {
		_RefusedRestarts--;
		DebugString("Video: a test refuses this restart; %d more will be refused\n", _RefusedRestarts);
		return(false);
	}
	bool const vsync = (_ResetFlags & BGFX_RESET_VSYNC) != 0;
	if (!Init_Renderer(_Started.Window, _DrawableWidth, _DrawableHeight, _Started.Renderer, vsync, _Started.Hdr, _Started.RenderThread, _Started.FastestGpu, false)) {
		return(false);
	}
	_Down = false;
	if (_DownFrameWidth > 0 && _DownFrameHeight > 0 && !Backend_Set_Frame_Size(_DownFrameWidth, _DownFrameHeight)) {
		Backend_Shutdown();
		_Down = true;
		return(false);
	}
	return(true);
}


void Backend_Simulate_Device_Loss(int refusals)
{
	_SimulateLoss = true;
	_RefusedRestarts = std::max(refusals, 0);
}


/// <summary>
/// Shuts the renderer down and releases everything it created.
/// </summary>
void Backend_Shutdown(void)
{
	if (!_Initialized) {
		return;
	}

	Finish_Capture();
	GpuMap_Shutdown();
	Destroy_Prescale_Target();
	Destroy_Join_Target();
	Destroy_Layer();
	Destroy_Targets();
	Destroy_Mask(_FrameMask);

	Release_Handle(_FrameTexture);
	Release_Handle(_TextureSampler);
	Release_Handle(_Program);
	Release_Handle(_CompositeProgram);
	Release_Handle(_CompositeLevels);
	Release_Handle(_ColourMatrix);
	Release_Handle(_ColourTone);
	Release_Handle(_MaskSampler);
	Release_Handle(_MaskLevels);

	Stop_Renderer();

	_FrameWidth = 0;
	_FrameHeight = 0;
	_FrameUploaded = false;
	_FramePending = false;
	_HdrActive = false;
	_Routed = false;
	_ShotRequested = false;
	_ReadbackPending = false;
	_CapturesPending = 0;
	// bgfx::shutdown frees the readback texture, so a later Backend_Init must not reuse its handle.
	_ReadbackTexture = BGFX_INVALID_HANDLE;
	_ReadbackPixels.clear();
	_Initialized = false;
}


/// <summary>
/// Points the renderer at a frame of the given size, replacing any earlier one.
/// </summary>
/// <returns>bool; Is a texture of that size ready to receive frames?</returns>
bool Backend_Set_Frame_Size(int width, int height)
{
	if (_Down && width > 0 && height > 0) {
		_DownFrameWidth = width;
		_DownFrameHeight = height;
		return(true);
	}
	if (!_Initialized || width <= 0 || height <= 0) {
		return(false);
	}

	if (bgfx::isValid(_FrameTexture) && _FrameWidth == width && _FrameHeight == height) {
		return(true);
	}

	Release_Handle(_FrameTexture);
	Destroy_Layer();
	Destroy_Mask(_FrameMask);

	// bgfx names packed formats from their low bits up, so its B5G6R5 is the layout the
	// game already draws in. Emulated support would convert every upload on the way
	// through, which is what the fallback below does more cheaply.
	const bgfx::Caps * caps = bgfx::getCaps();
	_FrameIs565 = (caps->formats[bgfx::TextureFormat::B5G6R5] & BGFX_CAPS_FORMAT_TEXTURE_2D) != 0;

	_FrameTexture = Create_Texture(width, height, _FrameIs565 ? bgfx::TextureFormat::B5G6R5 : bgfx::TextureFormat::BGRA8);
	_FrameUploaded = false;
	if (!bgfx::isValid(_FrameTexture)) {
		return(false);
	}
	_FrameDiff.Reset(width, height, 2);

	if (!_FrameIs565) {
		Ensure_Convert_Tables();
	}

	_FrameWidth = width;
	_FrameHeight = height;
	return(true);
}


/// <summary>
/// Tells the renderer the drawable area changed size.
/// </summary>
void Backend_On_Resize(int drawablewidth, int drawableheight)
{
	if (drawablewidth <= 0 || drawableheight <= 0) {
		return;
	}
	if (_Down) {
		_DrawableWidth = drawablewidth;
		_DrawableHeight = drawableheight;
		return;
	}
	if (!_Initialized) {
		return;
	}

	if (_DrawableWidth == drawablewidth && _DrawableHeight == drawableheight) {
		return;
	}

	_DrawableWidth = drawablewidth;
	_DrawableHeight = drawableheight;
	Finish_Capture();
	bgfx::reset((uint32_t)drawablewidth, (uint32_t)drawableheight, _ResetFlags);

	// The targets are sized to the drawable area, so they are made again at the new size.
	Destroy_Targets();
	Ensure_Targets();
}


void Backend_Set_VSync(bool vsync)
{
	unsigned int const flags = Reset_Flags(vsync, _HdrActive);
	if (flags == _ResetFlags) {
		return;
	}

	_ResetFlags = flags;
	if (_Initialized) {
		bgfx::reset((uint32_t)_DrawableWidth, (uint32_t)_DrawableHeight, _ResetFlags);
	}
}


// Keeps the next quad inside the frame's part of the window. The screen shake moves the layer past an edge of the frame, where
// a window of another shape shows its bars.
static void Clip_Layer_To_Frame(Rect const & frame)
{
	int const left = std::max(frame.X, 0);
	int const top = std::max(frame.Y, 0);
	int const right = std::min(frame.X + frame.Width, _DrawableWidth);
	int const bottom = std::min(frame.Y + frame.Height, _DrawableHeight);
	bgfx::setScissor((uint16_t)left, (uint16_t)top, (uint16_t)std::max(right - left, 0), (uint16_t)std::max(bottom - top, 0));
}


/// <summary>
/// Draws a moving layer that is shown larger than its own size at a scale that is not a whole number. It is magnified
/// to the next whole multiple with point sampling and drawn with linear sampling, as the pixel art filter does for the
/// frame, so its pixels do not differ in size. False means nothing was submitted and the layer should be drawn the
/// plain way, as a layer at a whole multiple of its size is.
/// </summary>
static bool Submit_Moving_Layer(bgfx::TextureHandle texture, BackendLayer const & layer, int texturewidth, int textureheight, QuadSource const & shown, unsigned int clamp, Rect const & frame)
{
	double const shownwidth = double(layer.ShownWidth) * texturewidth / layer.Width;
	double const shownheight = double(layer.ShownHeight) * textureheight / layer.Height;
	if (shownwidth <= 0.0 || shownheight <= 0.0) {
		return(false);
	}
	double const scalex = layer.DestWidth / shownwidth;
	double const scaley = layer.DestHeight / shownheight;
	if (std::fabs(scalex - std::round(scalex)) < 0.001 && std::fabs(scaley - std::round(scaley)) < 0.001) {
		return(false);
	}

	int const multiple = (int)std::ceil(std::max(scalex, scaley));
	int const width = (int)std::lround(shownwidth) * multiple;
	int const height = (int)std::lround(shownheight) * multiple;
	if (!Ensure_Prescale_Target(width, height)) {
		return(false);
	}
	bgfx::setViewFrameBuffer(VIEW_PRESCALE, _PrescaleTarget);
	bgfx::setViewClear(VIEW_PRESCALE, BGFX_CLEAR_COLOR, 0x000000FF);
	Set_View_Transform(VIEW_PRESCALE, _PrescaleWidth, _PrescaleHeight);
	if (!Submit_Quad(VIEW_PRESCALE, texture, 0.0f, 0.0f, (float)width, (float)height, clamp | BGFX_SAMPLER_POINT, false, false, BGFX_INVALID_HANDLE, 0xFFFFFFFF, shown)) {
		return(false);
	}
	bool const flipv = bgfx::getCaps()->originBottomLeft;
	Clip_Layer_To_Frame(frame);
	return(Submit_Shifted_Quad(VIEW_PRESENT, bgfx::getTexture(_PrescaleTarget), (float)layer.DestX, (float)layer.DestY, (float)layer.DestWidth, (float)layer.DestHeight, clamp, flipv));
}


static bool Submit_Scaled_Picture(bgfx::TextureHandle picture, int destx, int desty, int destwidth, int destheight, BackendScaleMode mode);


/// <summary>
/// Puts the layer and the frame together at the frame's size and scales the result to the window as a frame without a
/// layer is, so that both keep the look of the chosen filter. False means nothing was submitted.
/// </summary>
static bool Submit_Joined_Frame(bgfx::TextureHandle layertexture, BackendLayer const & layer, QuadSource const & shown, int destx, int desty, int destwidth, int destheight, BackendScaleMode mode)
{
	if (!Ensure_Picture_Target(_JoinTarget, _JoinWidth, _JoinHeight, _FrameWidth, _FrameHeight)) {
		return(false);
	}
	bgfx::setViewFrameBuffer(VIEW_JOIN, _JoinTarget);
	bgfx::setViewClear(VIEW_JOIN, BGFX_CLEAR_COLOR, 0x000000FF);
	bgfx::setViewMode(VIEW_JOIN, bgfx::ViewMode::Sequential);
	Set_View_Transform(VIEW_JOIN, _JoinWidth, _JoinHeight);
	// The shift that steadies a moving layer would move the interface too.
	Backend_Set_Present_Shift(0.0f, 0.0f);
	unsigned int const sampler = BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP | BGFX_SAMPLER_POINT;
	return(Submit_Quad(VIEW_JOIN, layertexture, (float)layer.Joined.X, (float)layer.Joined.Y, (float)layer.Joined.Width, (float)layer.Joined.Height, sampler, false, false, BGFX_INVALID_HANDLE, 0xFFFFFFFF, shown)
		&& Submit_Quad(VIEW_JOIN, _KeyedFrameTexture, 0.0f, 0.0f, (float)_JoinWidth, (float)_JoinHeight, sampler, false, true)
		&& Submit_Scaled_Picture(bgfx::getTexture(_JoinTarget), destx, desty, destwidth, destheight, mode));
}


/// <summary>
/// Submits the layer and then the frame over it, with the frame's key pixels see-through. False
/// means nothing was submitted and the frame should be presented without the layer.
/// </summary>
static bool Present_With_Layer(void const * pixels, int pitch, int destx, int desty, int destwidth, int destheight, BackendScaleMode mode, BackendLayer const & layer, BackendEmissive const * emissive)
{
	bgfx::TextureHandle layertexture = BGFX_INVALID_HANDLE;
	int layerwidth = 0;
	int layerheight = 0;
	// The map pass has no picture between a restart after a lost device and the next map draw. The frame then holds the
	// key colour over the map, so it is still drawn keyed, over black.
	bool layer_missing = false;
	if (layer.Gpu) {
		layertexture.idx = GpuMap_Texture();
		layer_missing = !bgfx::isValid(layertexture);
		// A pass drawn at a finer scale is smoothed when it is shown smaller than its own size.
		layerwidth = layer.Width * GpuMap_Scale();
		layerheight = layer.Height * GpuMap_Scale();
		_LayerMask.Uploaded = false;
	} else if (layer.Pixels != NULL) {
		if (!Upload_Layer(layer)) {
			return(false);
		}
		_LayerMask.Uploaded = false;
		if (emissive != NULL && emissive->Layer != NULL && (Masks_Wanted() || _MaskView)) {
			Upload_Mask(_LayerMask, emissive->Layer, emissive->LayerPitch, emissive->LayerWidth, emissive->LayerHeight, layer.Width, layer.Height);
		}
	} else if (!_LayerUploaded) {
		return(false);
	}
	if (!layer.Gpu) {
		// Read after the upload, which makes a new texture when the layer's size changed. The old one would show the old picture.
		layertexture = _LayerTexture;
		layerwidth = _LayerWidth;
		layerheight = _LayerHeight;
	}

	if (pixels != NULL) {
		if (!Upload_Keyed_Frame(pixels, pitch)) {
			return(false);
		}
		_KeyedFrameUploaded = true;
		// The plain frame texture now holds an older picture than the screen shows.
		_FrameUploaded = false;
		// The keyed mask is made from the same pixels, so it keys out exactly where the keyed frame does.
		if (Masks_Wanted()) {
			Upload_Keyed_Mask(pixels, pitch, emissive != NULL ? emissive->Frame : NULL, emissive != NULL ? emissive->FramePitch : 0, emissive != NULL ? emissive->FrameWidth : 0, emissive != NULL ? emissive->FrameHeight : 0, emissive != NULL ? emissive->FrameLit : NULL);
		} else {
			_KeyedMaskCurrent = false;
		}
	} else if (!_KeyedFrameUploaded) {
		return(false);
	}

	bgfx::setViewFrameBuffer(VIEW_PRESENT, Frame_Target());
	bgfx::setViewClear(VIEW_PRESENT, BGFX_CLEAR_COLOR, 0x000000FF);
	bgfx::setViewMode(VIEW_PRESENT, bgfx::ViewMode::Sequential);
	Set_View_Transform(VIEW_PRESENT, _DrawableWidth, _DrawableHeight);

	unsigned int const clamp = BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP;

	QuadSource const shown{ float(layer.ShownX) / layer.Width, float(layer.ShownY) / layer.Height, float(layer.ShownX + layer.ShownWidth) / layer.Width, float(layer.ShownY + layer.ShownHeight) / layer.Height };
	// The map keeps whole pixels while it is drawn at its own size or larger, and is smoothed when shrunk.
	bool const layer_shrunk = layer.DestWidth * layer.Width < layerwidth * layer.ShownWidth || layer.DestHeight * layer.Height < layerheight * layer.ShownHeight;
	// The debug view shows the layer's mask alone, since it covers the same area as the frame.
	// Masks follow the colour in the same order: the layer's mask, or zero, over the layer, then the
	// keyed mask over the frame, which blends so that keyed pixels keep the layer's mask.
	bool const masks = Masks_Wanted() && emissive != NULL;
	bgfx::TextureHandle layermask = _LayerMask.Uploaded ? _LayerMask.Handle : bgfx::TextureHandle{ bgfx::kInvalidHandle };
	if (layer.Gpu) {
		layermask.idx = GpuMap_Mask_Texture();
	}
	if (masks) {
		Begin_Mask_View();
		if (bgfx::isValid(layermask)) {
			Submit_Mask(layermask, (float)layer.DestX, (float)layer.DestY, (float)layer.DestWidth, (float)layer.DestHeight, false, false, shown);
		} else {
			Submit_Mask(_FrameTexture, (float)layer.DestX, (float)layer.DestY, (float)layer.DestWidth, (float)layer.DestHeight, false, true);
		}
	}

	Rect const frame(destx, desty, destwidth, destheight);
	bool const layer_masked = _MaskView && bgfx::isValid(layermask);
	bool const joined = !layer_missing && !layer_masked && layer.Joined.Is_Valid() && layerwidth == layer.Width
		&& Submit_Joined_Frame(layertexture, layer, shown, destx, desty, destwidth, destheight, mode);
	bool layer_drawn = joined || layer_missing;
	if (!layer_drawn && !layer_masked && !layer_shrunk && layer.Moving) {
		layer_drawn = Submit_Moving_Layer(layertexture, layer, layerwidth, layerheight, shown, clamp, frame);
	}
	if (!layer_drawn) {
		Clip_Layer_To_Frame(frame);
	}
	if (!layer_drawn && !Submit_Shifted_Quad(VIEW_PRESENT, layer_masked ? layermask : layertexture, (float)layer.DestX, (float)layer.DestY, (float)layer.DestWidth, (float)layer.DestHeight, clamp | (layer_shrunk ? 0 : BGFX_SAMPLER_POINT), false, false, shown)) {
		return(false);
	}
	if (layer_masked) {
		return(true);
	}

	if (masks && _KeyedMaskUploaded) {
		Submit_Mask(_KeyedMaskTexture, (float)destx, (float)desty, (float)destwidth, (float)destheight, true, false);
	}
	if (joined) {
		return(true);
	}
	unsigned int const framesampler = clamp | (mode == BACKEND_SCALE_LINEAR ? 0 : BGFX_SAMPLER_POINT);
	_FramePointSampled = (framesampler & BGFX_SAMPLER_POINT) != 0;
	_FramePixelArt = (mode == BACKEND_SCALE_PIXELART);
	return(Submit_Quad(VIEW_PRESENT, _KeyedFrameTexture, (float)destx, (float)desty, (float)destwidth, (float)destheight, framesampler, false, true));
}


// The pixel art filter keeps whole pixels whole. An exact multiple needs nothing but
// point sampling; anything else is magnified to the next whole multiple with point
// sampling and then shrunk to the window smoothly, which keeps edges sharp without
// the uneven pixel sizes that point sampling alone would give. Returns the texture to draw:
// picture itself unless the picture was magnified, in which case from_prescale is set.
static bgfx::TextureHandle Prescale_Picture(bgfx::TextureHandle picture, int destwidth, int destheight, unsigned int & samplerflags, bool & from_prescale)
{
	bgfx::TextureHandle source = picture;
	if (destwidth > _FrameWidth && destheight > _FrameHeight) {
		if ((destwidth % _FrameWidth) == 0 && (destheight % _FrameHeight) == 0) {
			samplerflags |= BGFX_SAMPLER_POINT;
		} else {
			int scale = (destwidth + _FrameWidth - 1) / _FrameWidth;
			int scaley = (destheight + _FrameHeight - 1) / _FrameHeight;
			if (scaley > scale) {
				scale = scaley;
			}

			if (Ensure_Prescale_Target(_FrameWidth * scale, _FrameHeight * scale)) {
				bgfx::setViewFrameBuffer(VIEW_PRESCALE, _PrescaleTarget);
				bgfx::setViewClear(VIEW_PRESCALE, BGFX_CLEAR_COLOR, 0x000000FF);
				Set_View_Transform(VIEW_PRESCALE, _PrescaleWidth, _PrescaleHeight);
				if (Submit_Quad(VIEW_PRESCALE, picture, 0.0f, 0.0f, (float)_PrescaleWidth, (float)_PrescaleHeight, BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP | BGFX_SAMPLER_POINT)) {
					source = bgfx::getTexture(_PrescaleTarget);
					from_prescale = true;
				}
			}
		}
	}
	return(source);
}


/// <summary>
/// Submits a picture of the frame's size to the window through the chosen filter. False means nothing was submitted.
/// </summary>
static bool Submit_Scaled_Picture(bgfx::TextureHandle picture, int destx, int desty, int destwidth, int destheight, BackendScaleMode mode)
{
	bgfx::TextureHandle source = picture;
	unsigned int samplerflags = BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP;
	bool from_prescale = false;

	if (mode == BACKEND_SCALE_NEAREST) {
		samplerflags |= BGFX_SAMPLER_POINT;
	}

	if (mode == BACKEND_SCALE_PIXELART) {
		source = Prescale_Picture(picture, destwidth, destheight, samplerflags, from_prescale);
	}

	// Clearing the whole window is what paints the bars beside a frame that does not
	// share the window's shape.
	bgfx::setViewFrameBuffer(VIEW_PRESENT, Frame_Target());
	bgfx::setViewClear(VIEW_PRESENT, BGFX_CLEAR_COLOR, 0x000000FF);
	Set_View_Transform(VIEW_PRESENT, _DrawableWidth, _DrawableHeight);

	_FramePointSampled = (samplerflags & BGFX_SAMPLER_POINT) != 0;
	_FramePixelArt = (mode == BACKEND_SCALE_PIXELART);

	bool const flipv = from_prescale && bgfx::getCaps()->originBottomLeft;
	if (Present_Shift_Is_Fractional()) {
		samplerflags &= ~BGFX_SAMPLER_POINT;
	}
	return(Submit_Shifted_Quad(VIEW_PRESENT, source, (float)destx, (float)desty, (float)destwidth, (float)destheight, samplerflags, flipv));
}


/// <summary>
/// Submits the frame to the window, uploading new pixels first when given any.
/// The frame reaches the screen when Backend_End_Frame runs; whatever is submitted in
/// between draws over it.
/// </summary>
/// <param name="pixels">The frame's top left pixel, in 16 bit 565, or NULL to present the
/// frame uploaded last.</param>
/// <param name="pitch">The bytes between one row of that frame and the next.</param>
/// <param name="destx">Where the left edge of the frame lands in the window.</param>
/// <param name="desty">Where the top edge of the frame lands in the window.</param>
/// <param name="destwidth">How wide the frame is drawn.</param>
/// <param name="destheight">How tall the frame is drawn.</param>
/// <param name="mode">How the frame is filtered when it is drawn larger than it is.</param>
/// <param name="layer">A picture to draw under the frame, or NULL for none.</param>
/// <returns>bool; Was a frame submitted? When not, the window is unchanged and nothing should
/// be drawn over it.</returns>
bool Backend_Present(void const * pixels, int pitch, int destx, int desty, int destwidth, int destheight, BackendScaleMode mode, BackendLayer const * layer, BackendEmissive const * emissive)
{
	if (!_Initialized || !bgfx::isValid(_FrameTexture)) {
		return(false);
	}

	// While the map is drawn as a layer, the frame lives in the keyed texture, so a present that
	// only redraws the overlay, such as a menu opened over a zoomed-out map, uses that one.
	bool const keyed = layer != NULL && _KeyedFrameUploaded;
	if (pixels == NULL && !_FrameUploaded && !keyed) {
		return(false);
	}

	// A minimized window has no client area to present into.
	if (_DrawableWidth <= 0 || _DrawableHeight <= 0) {
		return(false);
	}

	if (!Ensure_Targets()) {
		return(false);
	}

	_FramePending = true;

	// A frame with no mask this present leaves the frame mask cleared, so the debug view shows nothing stale.
	if (pixels != NULL) {
		_FrameMask.Uploaded = false;
	}

	// Masks are drawn only for an HDR composite that has emissive planes this present.
	bool const masks = Masks_Wanted() && emissive != NULL;

	if (layer != NULL && Present_With_Layer(pixels, pitch, destx, desty, destwidth, destheight, mode, *layer, emissive)) {
		return(true);
	}

	if (pixels == NULL && !_FrameUploaded) {
		return(false);
	}

	if (pixels != NULL) {
		// The mask is drawn only into an HDR composite, or shown by the debug view.
		if (emissive != NULL && emissive->Frame != NULL && (Masks_Wanted() || _MaskView)) {
			Upload_Mask(_FrameMask, emissive->Frame, emissive->FramePitch, emissive->FrameWidth, emissive->FrameHeight, _FrameWidth, _FrameHeight);
		}

		unsigned char const * source = (unsigned char const *)pixels;
		_Grid.Resize(_FrameWidth, _FrameHeight);
		_FrameDiff.Compare(source, pitch, _Grid, _FrameRows.For(_FrameHeight));
		_FrameRows.Restart(_FrameHeight);
		Verify_Diff(_FrameDiff, source, pitch, _FrameWidth, _FrameHeight, 2);
		Send_Picture(_FrameTexture, _Grid, source, pitch, false);
		_FrameUploaded = true;
	}

	// The debug view draws the frame mask where the picture would be.
	bgfx::TextureHandle const picture = (_MaskView && _FrameMask.Uploaded) ? _FrameMask.Handle : _FrameTexture;
	bool const shown = Submit_Scaled_Picture(picture, destx, desty, destwidth, destheight, mode);

	// The frame mask covers the rectangle the picture covers. Without one, that rectangle is zeroed.
	if (masks) {
		Begin_Mask_View();
		if (_FrameMask.Uploaded) {
			Submit_Mask(_FrameMask.Handle, (float)destx, (float)desty, (float)destwidth, (float)destheight, false, false);
		} else {
			Submit_Mask(_FrameTexture, (float)destx, (float)desty, (float)destwidth, (float)destheight, false, true);
		}
	}
	return(shown);
}


void Backend_Set_Present_Shift(float x, float y)
{
	_PresentShiftX = x;
	_PresentShiftY = y;
}


void Backend_Set_Layer_Tint(int index, unsigned char red, unsigned char green, unsigned char blue, unsigned char opacity)
{
	if (index < 0 || index >= (int)std::size(_LayerTints)) {
		return;
	}
	unsigned int const tint = ((unsigned int)opacity << 24) | ((unsigned int)red << 16) | ((unsigned int)green << 8) | blue;
	if (_LayerTints[index] == tint) {
		return;
	}
	_LayerTints[index] = tint;
	if (_ConvertTablesBuilt) {
		_KeyedTable[BACKEND_LAYER_TINT_KEYS[index]] = tint;
	}
	// The keyed frame texture holds the old tint wherever the frame did not change.
	_KeyedDiff.Invalidate();
}


void Backend_Set_Emissive_View(bool masks)
{
	_MaskView = masks;
}


void Backend_Set_Mask_Probe(int mode)
{
	_MaskProbe = mode;
}


bool Backend_Set_Mask_View_Target(unsigned short view)
{
	if (!Masks_Wanted() || !bgfx::isValid(_MaskTarget)) {
		return(false);
	}
	bgfx::setViewFrameBuffer((bgfx::ViewId)view, _MaskTarget);
	return(true);
}


bool Backend_Frame_Is_Point_Sampled(void)
{
	return(_FramePointSampled);
}


bool Backend_Frame_Is_Pixel_Art(void)
{
	return(_FramePixelArt);
}


bool Backend_Frame_Is_565(void)
{
	return(_FrameIs565);
}


void Backend_End_Frame(void)
{
	if (!_Initialized || !_FramePending) {
		return;
	}

	_FramePending = false;

	if (_ReadbackPending && _LastFrame >= _ReadbackFrame) {
		Write_Capture();
	}
	// The mask target is cleared on every HDR frame, even one with no masks, so the composite reads zero there.
	if (Masks_Wanted() && bgfx::isValid(_MaskTarget)) {
		Begin_Mask_View();
		bgfx::touch(VIEW_MASK);
		if (_MaskProbe != 0) {
			Show_Mask_Probe(_MaskProbe >= 2);
		}
	}
	if (_Routed) {
		Submit_Composite(VIEW_COMPOSITE, BGFX_INVALID_HANDLE, _HdrActive);
	}
	if (_ShotRequested && !_ReadbackPending) {
		Start_Capture();
	}
	_MaskDrawn = false;
	_LastFrame = Submit_Frame();
	// The test reports the loss through the callback at the point a failed present of this frame would.
	if (_SimulateLoss) {
		_SimulateLoss = false;
		_Callback.fatal(__FILE__, (uint16_t)__LINE__, bgfx::Fatal::DeviceLost, "Device is lost. FAILED HRESULT(887a0005) DXGI_ERROR_DEVICE_REMOVED (simulated)");
	}
	GpuMap_After_Frame(_LastFrame);
	if (Perf_Enabled) {
		bgfx::Stats const * stats = bgfx::getStats();
		if (stats->gpuTimerFreq > 0 && stats->gpuTimeEnd > stats->gpuTimeBegin) {
			Perf_Add_Time(PERF_PRESENT_GPU_TIME, (double)(stats->gpuTimeEnd - stats->gpuTimeBegin) * 1000.0 / (double)stats->gpuTimerFreq);
		}
		Add_Map_View_Times(*stats);
	}
	// bgfx times each view only with its profiler on, which the Perf lines' map pass rows need.
	if (_ViewTimes != Perf_Enabled) {
		_ViewTimes = Perf_Enabled;
		bgfx::setDebug(_ViewTimes ? BGFX_DEBUG_PROFILER : BGFX_DEBUG_NONE);
	}
}


bool Backend_Is_Running(void)
{
	return(_Initialized);
}


bool Backend_HDR_Active(void)
{
	return(_HdrActive);
}


void Backend_Set_HDR_Levels(float paperwhite, float peak)
{
	_PaperWhiteNits = paperwhite;
	_PeakNits = peak;
}


void Backend_Set_Colour_Adjust(float const * matrix, float brightness, float gamma)
{
	for (int index = 0; index < 9; index++) {
		_ColourAdjust.Matrix[index] = matrix[index];
	}
	_ColourAdjust.Brightness = brightness;
	_ColourAdjust.Gamma = gamma;

	if (!_Initialized) {
		return;
	}
	Update_Routing();
	Ensure_Targets();
}


void Backend_Set_View_Target(unsigned short view)
{
	bgfx::setViewFrameBuffer((bgfx::ViewId)view, Frame_Target());
}


bool Backend_Request_Window_Capture(char const * filepath)
{
	if (!_Initialized) {
		return(false);
	}
	_CapturesPending++;

	// Under HDR10 the window holds PQ values, so the capture reads the SDR picture back instead of the window.
	if (!_HdrActive) {
		bgfx::requestScreenShot(BGFX_INVALID_HANDLE, filepath);
		return(true);
	}
	_ReadbackPath = filepath;
	_ShotRequested = true;
	return(true);
}


bool Backend_Request_Window_Measure(Rect const & area, char const * label, bool red)
{
	if (!_Initialized) {
		return(false);
	}
	{
		std::lock_guard<std::mutex> lock(_MeasuresLock);
		_Measures.push_back({ area, label, red });
	}
	return(Backend_Request_Window_Capture(MeasurePath));
}


bool Backend_Window_Capture_Pending(void)
{
	return(_CapturesPending > 0);
}


/// <summary>
/// Names the graphics API the renderer settled on.
/// </summary>
char const * Backend_Renderer_Name(void)
{
	if (!_Initialized) {
		return("none");
	}
	return(bgfx::getRendererName(bgfx::getRendererType()));
}


/// <summary>
/// Logs the live texture, frame buffer and buffer counts and the memory they hold, tagged with a label.
/// </summary>
void Backend_Log_Resource_Counts(char const * when)
{
	if (!_Initialized) {
		return;
	}
	bgfx::Stats const * stats = bgfx::getStats();
	DebugString("GPU: %s; %u textures (%lld bytes), %u frame buffers, %u index buffers, %u vertex buffers, %u dynamic index buffers, %u dynamic vertex buffers, %lld bytes in render targets\n",
				when, (unsigned int)stats->numTextures, (long long)stats->textureMemoryUsed, (unsigned int)stats->numFrameBuffers,
				(unsigned int)stats->numIndexBuffers, (unsigned int)stats->numVertexBuffers, (unsigned int)stats->numDynamicIndexBuffers,
				(unsigned int)stats->numDynamicVertexBuffers, (long long)stats->rtMemoryUsed);
}


void Count_Texture_Made(long long bytes)
{
	_TexturesMade++;
	Slow_Draw_Note(SLOW_DRAW_TEXTURE_MADE);
	_TextureBytesMade += bytes;
}


long long Backend_Textures_Made(void)
{
	return(_TexturesMade);
}


void Backend_Log_Gpu_Memory(char const * label)
{
	if (!_Initialized) {
		return;
	}
	bgfx::Stats const * stats = bgfx::getStats();
	DebugString("AUTOTEST gpumemory %s: %u textures %.1f MB, render targets %.1f MB, GPU in use %.1f MB; made so far %lld textures, %.1f MB\n", label,
				(unsigned int)stats->numTextures, stats->textureMemoryUsed / 1048576.0, stats->rtMemoryUsed / 1048576.0, stats->gpuMemoryUsed / 1048576.0,
				_TexturesMade, _TextureBytesMade / 1048576.0);
}


void Backend_Note_Changed_Rows(unsigned char const * rows, int count)
{
	_FrameRows.Note(rows, count);
	_KeyedRows.Note(rows, count);
}


void Backend_Verify_Uploads(bool on)
{
	_VerifyUploads = on;
	_VerifyMaskMirror.clear();
	if (on) {
		_VerifyChecks = 0;
		_VerifyMismatches = 0;
	}
}


void Backend_Upload_Verify_Totals(unsigned int * checks, unsigned int * mismatches)
{
	*checks = _VerifyChecks;
	*mismatches = _VerifyMismatches;
}
