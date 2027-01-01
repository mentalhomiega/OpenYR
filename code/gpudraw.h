/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "blitter.h"
#include "draw.hh"
#include "drawkey.h"
#include "gpuatlas.h"
#include "linestrip.h"
#include "point.h"
#include "rect.h"
#include "voxdrsys.h"

#include <cstdint>
#include <memory>
#include <new>
#include <utility>
#include <vector>

class DirType;
class MotionLibrary;
class VoxelLibrary;
struct GpuVoxelPrepKey;


class Coord;
class DSurface;
class Surface;


// One blit of the map view's object pass, in the form a GPU renderer draws it.
// Added to the facing in GpuBlit::Line of a sonic wave that takes its tint from GpuBlit::Tint.
inline constexpr int GPU_WAVE_CUSTOM = 16;

enum GpuLineKind
{
	GPU_LINE_SHADED,
	GPU_LINE_ADDITIVE,
	GPU_LINE_ANTIALIASED,
	GPU_LINE_SONIC,
	// An ion blast's shockwave (GpuDraw_Ion_Blast).
	GPU_LINE_ION,
	// The glow of a RING1 animation (GpuDraw_Ring_Glow).
	GPU_LINE_RING,
	// A depth glow line. Its pixels are added to the list as a light blit of the line's strength, not as a line.
	GPU_LINE_GLOW
};

// The channels an antialiased line blends.
enum
{
	GPU_LINE_RED = 1,
	GPU_LINE_GREEN = 2,
	GPU_LINE_BLUE = 4
};


// What a GpuBlit draws. Fills, spot lights and lines are recorded with a default BlitDesc, so the
// special classes never carry the DARKEN kind and GpuBlit::Class() tests them in this order.
enum GpuBlitClass
{
	GPU_BLIT_FILL,
	GPU_BLIT_LIGHT,
	GPU_BLIT_LINE,
	GPU_BLIT_SHADOW,
	GPU_BLIT_IMAGE
};


struct GpuBlit
{
	BlitDesc Desc;

	// The destination on the target surface, already clipped.
	int X;
	int Y;
	int Width;
	int Height;

	// Offset of Width * Height colour indices in the pixel arena; index 0 is transparent.
	std::uint32_t Pixels;

	// Offset of Width * Height signed depth offsets in the depth-shape arena, or -1 for none.
	std::int32_t ZShape;

	// Row r is drawn at depth ZFirst + ZWrap * ((ZFraction + r * ZDenominator) / ZNumerator);
	// ZDenominator is 0 when every row has depth ZFirst.
	int ZFirst;
	int ZFraction;
	int ZNumerator;
	int ZDenominator;
	int ZWrap;

	// For a blit that plots line pixels with Desc.ZRead: the depth buffer is read this far from each pixel.
	int ZColumn;
	int ZRow;

	int AlphaLevel;

	// The 565 colour of a solid fill, which the GPU writes untested; -1 for a blit.
	int Colour;

	// For a solid fill that is a sloped line in place of a rectangle: 1 when the line runs down from the
	// left end of the box X, Y, Width, Height to its right end, -1 when it runs up, 0 for a rectangle.
	// The fill then covers the pixels of the line's strip (linestrip.h) and nothing else.
	int Slant;

	// For a spot light, the channels it leaves alone as SpotLightClass disable flags; Pixels then
	// holds its brightness shape. -1 for anything else.
	int Brighten;

	// For a run of line pixels, the line's colour: 565 for a shaded line, 0xRRGGBB for the others,
	// and for a sonic wave its facing plus 8 when it is a magnetron beam. Pixels then holds a value
	// for each pixel, 0 where the line does not plot: the alpha buffer value for a shaded or additive
	// line, the colour weight plus 1 for an antialiased one, and the wave amplitude plus 1 for a
	// sonic wave, which shifts and tints the pixels the target held before it. -1 otherwise.
	// An ion blast holds 0. Pixels then holds, for each pixel, how many rows below it the target pixel lies whose
	// colour it takes, from the target as it stood before the blast; 0 leaves the pixel alone. A pixel in row r is
	// replaced where the depth buffer value under it, ZFraction rows further down, is above ZFirst - r as a 16-bit
	// number, and where the pixel it takes lies left of area column Tint[0] and above area row Tint[1].
	// With Desc.ZRead a line pixel is drawn where ZFirst less its ZShape offset is below the depth buffer value, a sonic
	// wave's in row r where ZFirst - r is, as a 16-bit number, and a ring glow's where that number is not above it. A ring
	// glow holds its colour as 0xRRGGBB, and Pixels its brightness at each pixel.
	int Line;
	GpuLineKind LineKind;

	// A shaded line's fade (256 for none), an antialiased line's GPU_LINE_* channel flags, or a sonic
	// wave's tint at amplitude 0.
	int Fade;

	// For a sonic wave with a custom colour, which adds GPU_WAVE_CUSTOM to Line: the three channel scales and
	// the three channel constants of WaveClass::Custom_Tint.
	int Tint[6];

	// The row length of the colour indices: Width in the arena, the source image's width in the atlas.
	int Pitch;

	// Set when Pixels is an offset into GpuDraw_Atlas rather than into the pass's arena.
	bool InAtlas;

	// The index in GpuDrawList::Voxels of the voxel image this blit shows, or -1. The blit's source
	// starts VoxelX, VoxelY pixels into the part's Region.Bounds. NoPixels means the arena holds no
	// copy of the image, which the software fallback renders when it needs it.
	int Voxel;
	int VoxelX;
	int VoxelY;
	bool NoPixels;

	// For a voxel blit of a cloaked object, Cloaked; and Predator, the object's predator offset (0 to 399), while the
	// software would draw it with the ripple, else -1.
	bool Cloaked;
	int Predator;

	GpuBlitClass Class() const
	{
		if (Colour >= 0) {
			return(GPU_BLIT_FILL);
		}
		if (Brighten >= 0) {
			return(GPU_BLIT_LIGHT);
		}
		if (Line >= 0) {
			return(GPU_BLIT_LINE);
		}
		return(Desc.Kind == BlitDesc::DARKEN ? GPU_BLIT_SHADOW : GPU_BLIT_IMAGE);
	}

	// The strip of a slanted fill's line and the line's ends, left end first.
	LineStrip Slant_Strip(int & x0, int & y0, int & x1, int & y1) const
	{
		x0 = X;
		x1 = X + Width - 1;
		y0 = Slant > 0 ? Y : Y + Height - 1;
		y1 = Slant > 0 ? Y + Height - 1 : Y;
		LineStrip strip = {};
		Line_Strip(x0, y0, x1, y1, strip);
		return(strip);
	}
};


// The most bytes the atlas holds; the GPU keeps it in the top rows of the index texture. A blit may start at any byte of
// it, and the shader reads the place as a float, which holds every whole number only up to this one.
inline constexpr std::size_t GPU_ATLAS_BYTES = 4096 * 4096;

// The pictures in a pass's pixel arena start at multiples of this, so that a float holds their places beyond the atlas.
inline constexpr std::size_t GPU_ARENA_ALIGN = 4;

// A voxel object prepared for the GPU, which identical objects can share.
struct GpuVoxelPrepared
{
	// The prepared layers, the point they are projected about and the part of the 256 by 256 voxel buffer drawn.
	VoxelScene Scene;

	// VoxelNormalTranslateTable as it stood when the object was prepared.
	unsigned char Lighting[VOXEL_PALETTE_SIZE];
};

using GpuVoxelPreparedRef = std::shared_ptr<GpuVoxelPrepared const>;


// One prepared voxel object inside a part.
struct GpuVoxelPiece
{
	GpuVoxelPreparedRef Prepared;

	// Where Scene.Region.Bounds lands in the source the part's blits read, which is the voxel buffer itself
	// for one object and the scratch surface for a composite.
	Point2D Dest;
};


// What the GPU draws from voxels instead of from a picture the software rendered: one voxel object blitted
// straight to the map, or the hull, turret and barrel of a vehicle composed on the scratch surface, whose
// pieces are listed in the order they are drawn.
struct GpuVoxelPart
{
	std::vector<GpuVoxelPiece> Pieces;

	// The pixels of the source (the voxel buffer or the scratch surface) the part's blits read.
	Rect Area;

	// Set for a composite: its pixels take the scratch surface's colour translation.
	bool Scratch;

	// The emissive mask the software gives Area, or empty while the mask is off or the software did not render the part.
	std::vector<unsigned char> MaskReference;

	// How far from its whole map pixel the part's object is drawn, in map pixels (GpuDraw_Set_Voxel_Shift).
	float ShiftX = 0.0f;
	float ShiftY = 0.0f;
};


// An allocator whose resize leaves new bytes unset, for an arena whose every recorded draw writes all of its pixels.
template <typename T>
struct GpuArenaAllocator : std::allocator<T>
{
	template <typename U>
	struct rebind { using other = GpuArenaAllocator<U>; };

	GpuArenaAllocator() = default;
	template <typename U>
	GpuArenaAllocator(GpuArenaAllocator<U> const &) noexcept {}

	template <typename U>
	void construct(U * pointer) noexcept { ::new ((void *)pointer) U; }
	template <typename U, typename... Args>
	void construct(U * pointer, Args &&... args) { ::new ((void *)pointer) U(std::forward<Args>(args)...); }
};


// What one write to the emissive plane of a pass the GPU draws sets.
enum GpuMaskOpKind
{
	// Value at each pixel the shape of blit Blit draws, depth tested when Depth is set.
	GPU_MASK_SHAPE,
	// Value over the rectangle.
	GPU_MASK_FILL,
	// The rectangle's values, Width a row, from offset Values of GpuDrawList::MaskValues.
	GPU_MASK_VALUES,
	// As GPU_MASK_SHAPE, but each pixel takes its value from the rectangle's values.
	GPU_MASK_SHAPE_VALUES,
	// Value, the voxel mark, at each pixel where the voxels of blit Blit, which the GPU renders, are the ones the picture shows.
	GPU_MASK_VOXEL,
	GPU_MASK_KIND_COUNT
};

// Whether the write reads GpuDrawList::MaskValues.
inline bool Mask_Has_Values(GpuMaskOpKind kind) { return(kind == GPU_MASK_VALUES || kind == GPU_MASK_SHAPE_VALUES); }

// One write to the emissive plane, in the order the pass made it (docs/EMISSIVE_MASK.md). X, Y, Width and Height
// are the rectangle written, clipped to the plane.
struct GpuMaskOp
{
	GpuMaskOpKind Kind;
	int X;
	int Y;
	int Width;
	int Height;
	int Blit;
	std::uint32_t Values;
	unsigned char Value;
	bool Depth;
};


// The blits recorded during one object pass.
struct GpuDrawList
{
	std::vector<GpuBlit> Blits;
	std::vector<unsigned char, GpuArenaAllocator<unsigned char>> PixelArena;
	std::vector<signed char> ZShapeArena;

	// While the pass the GPU draws keeps its emissive plane writes, they are listed here instead of made.
	std::vector<GpuMaskOp> MaskOps;
	std::vector<unsigned char, GpuArenaAllocator<unsigned char>> MaskValues;

	// The voxel objects of the pass; the GPU draws those a blit shows.
	std::vector<GpuVoxelPart> Voxels;

	// Draws into the target this pass that the list does not hold: blits of other kinds and
	// any other lock of the target.
	int Unsupported;
};


// Called before the map's background pass with the render flag the next GpuDraw_Begin will get.
// While GpuDraw_Tiles_Left is true, the background pass must not copy the cached terrain into the
// target: the GPU pass reads it from TileSurface, and GpuDraw_Begin copies it when it cannot.
void GpuDraw_Plan(bool render);
bool GpuDraw_Tiles_Left(void);

// True when also nothing else of the pass being planned reads the software's tile layer.
bool GpuDraw_Layer_Is_Gpus(void);

// Gets the GPU map pass ready to read a watched tile layer, such as the zoomed map's, from the first pass that does.
// Call it when the layer is made, before anything is drawn into it.
void GpuDraw_Preload_Tile_Layer(DSurface const & tiles);

// True between frames while the GPU has drawn the last 30 map passes, which is when a pass leaves the terrain in the tile layer.
bool GpuDraw_Steady(void);

// Starts recording the blits into target until GpuDraw_End. Area is the part of the target the
// checks compare and the GPU draws. With render set, recorded draws write no colour to target.
void GpuDraw_Begin(Surface & target, Rect const & area, bool render = false);

// Stops recording; true means the GPU drew the pass into the GpuMap_Texture picture. A rendered pass
// the GPU could not draw is drawn into the target in software. The checks log their lines here.
bool GpuDraw_End(void);

// Records a pixel of the object pass that shows where depth is below the depth buffer's value under it; true means the
// GPU tests and draws it and the caller must not.
bool GpuDraw_Pixel(Surface const & surface, Point2D const & pixel, unsigned short colour, int depth);

// Records a solid fill of the object pass, clipped to the surface; true means the GPU draws it and
// the caller must not.
bool GpuDraw_Fill(Surface const & surface, Rect const & rect, unsigned short colour);

// Records a spot light brightening dest, clipped to clip and the surface, by the 8-bit shape; true
// means the GPU draws it and the caller must not. The pass keeps a copy of the shape, so its owner
// calls Kept_Tables_Changed() (keptcopy.h) when it writes or frees the shape.
bool GpuDraw_Brighten(Surface const & surface, Rect const & clip, Rect const & dest, Surface & shape, int disable);

// Records an ion blast's shockwave over dest, which the caller has clipped to the map view and locked surface for.
// shifts holds a value for each pixel of dest, row after row, and depth the wave's depth in the first row, as
// GpuBlit::Line describes them. True means the GPU draws it and the caller must not touch the surface.
bool GpuDraw_Ion_Blast(Surface const & surface, Rect const & dest, unsigned char const * shifts, int depth);

// Records the glow of a RING1 animation over dest, which the caller has clipped to the depth buffer and locked surface
// for. values holds the brightness of each pixel of dest, row after row, colour is 0xRRGGBB, and depth the glow's depth in
// the first row. True means the GPU draws it and the caller must not touch the surface.
bool GpuDraw_Ring_Glow(Surface const & surface, Rect const & dest, unsigned char const * values, int colour, unsigned short depth);

// True while a pass records and GpuVoxels is on: a voxel object prepared now should be handed to
// GpuDraw_Voxel_Part.
bool GpuDraw_Voxels_Wanted(void);

// Sets how far from their whole map pixel the voxel parts recorded from now on are drawn, in map pixels; a draw into
// a target at a scale above 1 moves them by that many target pixels. Set it around an object's draw and back to 0.
void GpuDraw_Set_Voxel_Shift(float x, float y);

// True while GpuDraw_Voxels_Wanted and GpuVoxelSmooth is on: a voxel object turns to its exact facing.
bool GpuDraw_Voxels_Smooth(void);

// The angle to draw a voxel object's body or turret at: the nearest of the 32 facings the voxel art is drawn at,
// or the exact facing while GpuDraw_Voxels_Smooth.
double GpuDraw_Facing_Radian(DirType const & facing);

// The flags to blit a voxel object through while GpuDraw_Voxels_Wanted: without SHAPE_PREDATOR, because Bit_Blit
// passes no warp offset, so a predator blend is the plain translucent one, which the GPU can draw.
ShapeFlags_Type GpuDraw_Voxel_Blit_Flags(ShapeFlags_Type flags);

// Marks the voxel blits recorded from now until GpuDraw_Voxel_End as those of a cloaked object. predator is its
// predator offset when the software draws it with SHAPE_PREDATOR, which GpuDraw_Voxel_Blit_Flags drops, else -1.
void GpuDraw_Voxel_Cloak(bool cloaked, int predator);

// Hands the pass the voxel object VoxelDrawSystem prepared, drawn with the lighting table now in
// VoxelNormalTranslateTable. software says VoxelDrawSystem::Render drew it into the voxel buffer. The next blit
// from the voxel buffer shows the part; GpuDraw_Voxel_End closes the offer.
void GpuDraw_Voxel_Part(GpuVoxelPreparedRef const & prepared, bool software);
void GpuDraw_Voxel_End(void);

// Finishes the scene VoxelDrawSystem prepared for a blit straight to the logical surface: renders it into the voxel
// buffer, unless the GPU draws this pass, and offers it as a part. The caller blits the returned region from the
// voxel buffer and then calls GpuDraw_Voxel_End. With keep, a pass the GPU draws keeps the preparation under that
// key for GpuDraw_Show_Prepared.
SurfaceRegion GpuDraw_Render_Prepared(GpuVoxelPrepKey const * keep = NULL);

// Offers a preparation kept from an earlier GpuDraw_Render_Prepared as a part, for a pass the GPU draws; the caller
// goes on as it does after GpuDraw_Render_Prepared.
SurfaceRegion GpuDraw_Show_Prepared(GpuVoxelPreparedRef const & prepared);

// A turreted vehicle composes its hull, turret and barrel on the scratch surface and blits that once to dest.
// Begin opens such a composite when GpuDraw_Voxels_Wanted; GpuDraw_Composite_Rendering says whether the GPU
// draws the pieces, so the software neither renders them nor writes them to the scratch surface. Each
// piece the software would blit into the scratch surface at dest is offered with GpuDraw_Composite_Piece.
// Show is called with the scratch surface and its dirty rectangle just before the blit to dest, and End after it.
void GpuDraw_Composite_Begin(Surface const & dest);
bool GpuDraw_Composite_Open(void);
bool GpuDraw_Composite_Rendering(void);
void GpuDraw_Composite_Piece(GpuVoxelPreparedRef const & prepared, Point2D const & dest);
void GpuDraw_Composite_Show(Surface const & scratch, Rect const & dirty);
void GpuDraw_Composite_End(void);

// What VoxelDrawSystem prepared, with VoxelNormalTranslateTable as it stands.
GpuVoxelPreparedRef GpuDraw_Capture_Prepared(void);

// Everything an object's preparation and lighting table are made from. Two objects with equal keys prepare the same.
struct GpuVoxelPrepKey
{
	unsigned Serial;
	int Frame;
	MotionLibrary const * Motion;
	Matrix3D Transform;
	Matrix3D Camera;
	Vector3 Light;
	float Specular;
	float Shade;
	int Kind;
};

// What a prepared object is, for its key: a shadow, or a body lit from the object's own axis or from the view.
enum GpuVoxelPrepKind
{
	GPU_VOXEL_PREP_BODY,
	GPU_VOXEL_PREP_BODY_FROM_VIEW,
	GPU_VOXEL_PREP_BODY_FIXED,
	GPU_VOXEL_PREP_SHADOW
};

// A key for preparing voxlib with motion at frame through matrix. Unused bytes are zero, so two keys compare by bytes.
GpuVoxelPrepKey GpuDraw_Prep_Key(VoxelLibrary const & voxlib, MotionLibrary const * motion, int frame, Matrix3D const & matrix, Vector3 const & light, float specular, float shade, GpuVoxelPrepKind kind);
std::uint64_t GpuDraw_Prep_Key_Hash(GpuVoxelPrepKey const & key);

// The objects prepared while the GPU drew, kept so that one drawn again with the same inputs is not prepared afresh.
// They are forgotten when the voxel data changes.
GpuVoxelPreparedRef GpuDraw_Find_Prepared(GpuVoxelPrepKey const & key);
void GpuDraw_Keep_Prepared(GpuVoxelPrepKey const & key, GpuVoxelPreparedRef const & prepared);

// True while the GPU draws the object pass into surface.
bool GpuDraw_Is_Rendering(Surface const & surface);

// True while the draws into surface are recorded, whether the GPU or the software draws them.
bool GpuDraw_Is_Recording(Surface const & surface);

// The maskcheck autotest step: each pass the GPU draws also writes its emissive plane at once, and logs how far the
// kept list and the plane the GPU builds from it are from that plane.
void GpuDraw_Set_Mask_Check(bool enabled);

// Starts recording a line drawn into surface after its lock, with the colour and extra GpuBlit::Line
// and GpuBlit::Fade describe; true means each pixel the line plots goes to GpuDraw_Line_Pixel, until
// GpuDraw_Line_End.
// tint, for a sonic wave with a custom colour, holds the six values of GpuBlit::Tint.
bool GpuDraw_Line_Begin(Surface const & surface, GpuLineKind kind, int colour, int extra, int const * tint = NULL);

// Records a pixel the line plots with its GpuBlit::Pixels value; a value of 0 or less records
// nothing. True means the GPU draws it and the caller must not.
bool GpuDraw_Line_Pixel(int x, int y, int value);

// Records a pixel that the line plots where depth is below the depth buffer's value, which is read zcolumn, zrow pixels
// from it. The caller records every pixel the line covers: true means the GPU tests and draws it.
bool GpuDraw_Line_Pixel(int x, int y, int value, unsigned short depth, int zcolumn = 0, int zrow = 0);

void GpuDraw_Line_End(void);

// Accounts for the lock a text print has just taken on surface, whose glyph runs it records with GpuDraw_Fill.
bool GpuDraw_Text_Begin(Surface const & surface);

// The gpureplay autotest step.
void GpuDraw_Set_Replay_Check(bool enabled);

// The gpuatlas autotest step: the atlas takes at most bytes, or its full size for 0, and is emptied at the next pass.
void GpuDraw_Set_Atlas_Limit(std::size_t bytes);

// The gpuarena autotest step: logs a GPU_ARENA line for the pass recorded last.
void GpuDraw_Log_Arena(void);

// Logs GPU_FALLBACKS <n>[: <reason> <n>, ...]: the map passes drawn in software since the last call, by reason.
void GpuDraw_Log_Fallbacks(void);

// The gpucheck autotest step: each pass is also drawn on the GPU and compared (code/gpumap.h).
void GpuDraw_Set_Gpu_Check(bool enabled);

// The gpurefuse autotest step: the list takes no translucent blit, as it takes none whose blitter has no description,
// so a pass the GPU was to draw with one is handed to the software.
void GpuDraw_Set_Refuse_Translucent(bool enabled);

// Turns the GPU drawing of voxel objects (GpuVoxels) on or off for the passes that follow, and with
// smooth (GpuVoxelSmooth) the turning of hull-only objects to their exact facing.
void GpuDraw_Set_Voxels(bool enabled, bool smooth = false);

// One object's draw as a pass the GPU draws recorded it, kept to be added to a later pass in place of drawing the
// object again (GpuKeptDraws). Offsets and indices count from the draw's own first blit, pixel, part and write.
struct GpuKeptDraw
{
	std::vector<GpuBlit> Blits;
	std::vector<unsigned char> Pixels;
	std::vector<signed char> ZShapes;
	std::vector<GpuVoxelPart> Voxels;
	std::vector<GpuMaskOp> MaskOps;
	std::vector<unsigned char> MaskValues;

	// The click list entries the draw added, as Tactical::SelectableObjects holds them.
	std::vector<unsigned char> Selectables;

	// The atlas emptying count the blits' atlas offsets belong to, and whether the pass listed its emissive writes.
	unsigned AtlasEpoch = 0;
	bool MasksListed = false;

	// False when the draw did more than the members hold, so it must be made again.
	bool Usable = false;
};

// Marks what the pass records while it lives as one draw of the object (drawkey.h): for the draw key check, and
// with GpuKeptDraws to keep the draw for the passes that follow. While Kept() is true the scope has added the draw
// the pass before recorded for the object, with its click list entries, and the caller must not draw the object.
// Does nothing while no pass is recorded.
class GpuDrawObjectScope
{
	public:
		GpuDrawObjectScope(ObjectClass const & object, DrawKeyPart part)
		{
			if (Wanted) {
				Open(object, part);
			}
		}
		~GpuDrawObjectScope(void)
		{
			if (Opened) {
				Close();
			}
		}
		GpuDrawObjectScope(GpuDrawObjectScope const &) = delete;
		GpuDrawObjectScope & operator=(GpuDrawObjectScope const &) = delete;

		bool Kept(void) const {return(WasKept);}

		// Set for the passes that check or keep object draws, so that a scope costs one test in any other pass.
		static bool Wanted;

	private:
		void Open(ObjectClass const & object, DrawKeyPart part);
		void Close(void);

		bool WasKept = false;
		bool Opened = false;
};

// Call from a draw that does something a later pass cannot repeat from the pass's list, such as queueing a picture
// for later in the frame: the object draw that is open is then not kept.
void GpuDraw_Note_Unkept(void);

// With enabled (GpuKeptDraws), a pass the GPU draws takes the body draw of an infantry object, vehicle, animation or
// terrain object from the pass before while the game frame, the object's draw key and its place are the same.
void GpuDraw_Set_Kept_Draws(bool enabled);

// The keptdrawcheck autotest step: the next four passes the GPU draws record the scene with every draw made, then
// with the draws kept from that pass, then twice with every draw made again. A GPU_KEPT line gives the kept draws
// that differ from the same object's draw in the third pass, the click list entries and the blits and emissive
// writes in which the second and third pass differ as wholes, and as a control the blits and writes in which the
// third and fourth differ. The caller keeps the scene as it is until GpuDraw_Kept_Check_Pending() is false.
void GpuDraw_Check_Kept_Draws(void);
bool GpuDraw_Kept_Check_Pending(void);

// With enabled (GpuKeptFrames), the passes that follow take a shape frame in registered shape memory (shapememory.h)
// from the atlas without comparing it with its source, and keep uncompressed frames there as well.
void GpuDraw_Set_Kept_Frames(bool enabled);

GpuAtlas const & GpuDraw_Atlas(void);
