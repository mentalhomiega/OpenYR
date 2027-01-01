/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2025 Electronic Arts Inc.
 * Copyright 2026 OpenTS contributors
 *
 * Contains material derived from Electronic Arts source code.
 * Modified by OpenTS contributors, 2026.
 * EA's GPLv3 Section 7 additional terms and supplemental warranty
 * disclaimers apply; see LICENSE.md.
 ******************************************************************************/

#include "always.h"
#include "perfstat.h"
#include "slowdraw.h"

#include "playerdisplay.h"
#include "gpudraw.h"
#include "gpulayer.h"
#include "shadowonce.h"
#include "tactical.h"
#include "keptground.h"
#include "layerfade.h"
#include "flyingtext.h"
#include "utf16.h"

#include "_alpha.h"
#include "_convert.h"
#include "_font.h"
#include "_map.h"
#include "_rect.h"
#include "_rtti.h"
#include "_rules.h"
#include "_surface.h"
#include "_tactica.h"
#include "_zbuffer.h"
#include "alphashp.h"
#include "anim.h"
#include "autotest.h"
#include "beacon.h"
#include "animtype.h"
#include "building.h"
#include "builtype.h"
#include "actionline.h"
#include "_uicontrol.h"
#include "interfaceoverlay.h"
#include "objectdisplay.h"
#include "phobosplayer.h"
#include "uicontrol.h"
#include "ccrand.h"
#include "cell.h"
#include "convert.h"
#include "coord.h"
#include "data.h"
#include "dialog.h"
#include "display.h"
#include "draw.h"
#include "dsurface.h"
#include "ebolt.h"
#include "emissive.h"
#include "emissive_surface.h"
#include "linetrail.h"
#include "radbeam.h"
#include "rendercheck.h"
#include "infantry.h"
#include "renderscene.h"
#include "fog.h"
#include "font.h"
#include "foot.h"
#include "planning.h"
#include "prefetch.h"
#include "globals.h"
#include "gmmath.h"
#include "goptions.h"
#include "objectkeyrules.h"
#include "techtype.h"
#include "house.h"
#include "houstype.h"
#include "hud.h"
#include "hudlayout.h"
#include "super.h"
#include "suprtype.h"
#include "incdec.h"
#include "inline.h"
#include "ionblast.h"
#include "isotype.h"
#include "laser.h"
#include "layer.h"
#include "lightcon.h"
#include "mixfile.h"
#include "mouse.h"
#include "overtype.h"
#include "ovrlight.h"
#include "ringglow.h"
#include "rules.h"
#include "savestream.h"
#include "csf.h"
#include "custompalette.h"
#include "scheme.h"
#include "session.h"
#include "side.h"
#include "strutil.h"
#include "shellmap.h"
#include "shapeset.h"
#include "sidebar.h"
#include "stimer.h"
#include "sun.h"
#include "viewzoom.h"
#include "terrain.h"
#include "terrtype.h"
#include "utf8.h"
#include "vector.h"
#include "vein.h"
#include "vox.h"
#include "waypoint.h"
#include "zbuffer.h"

#include "ramp.hh"
#include "scrspeed.hh"
#include "simmath.h"
#include "watchview.h"

#include <cstdlib>
#include <algorithm>
#include <cmath>
#include <memory>
#include <string>
#include <utility>
#include <vector>


extern Point2D Lerp(Point2D const & a, Point2D const & b, float t);

#ifdef _DEBUG
bool DrawOccupierLinks = false;
bool OccupationBitPrint = false;
bool PassabilityPrint = false;
#endif


Rect TacticalDimensions(0,0,0,0);	/// the rectangle the tactical view occupies, set by Set_View_Dimensions
std::vector<Tactical::Selectable> Tactical::SelectableObjects;


DynamicVectorClass<DirtyAreaStruct> Tactical::DirtyAreas;
int Tactical::TileCellsDrawn = 0;

DynamicVectorClass<ShadowControlClass *> Tactical::ShadowControls;


/// <summary>
/// Constructs the tactical map and prepares its coordinate transforms.
/// This routine builds the forward and inverse isometric projections that the view uses to
/// move between world coordinates and screen pixels, and publishes the new object as the
/// global tactical map that the rest of the game talks to.
/// </summary>
Tactical::Tactical(void) :
	LastAIFrame(-1),
	field_58(0),
	field_59(0),
	TacPixelX(0),
	TacPixelY(0),
	LastTacPixelX(0),
	LastTacPixelY(0),
	ZoomFactor(1.0),
	MoveFrom(COORD_NONE),
	MoveTo(COORD_NONE),
	MoveSpeed(0),
	MoveFactor(0),
	TacticalCoord(0,0),
	LastTacticalCoord(0,0),
	DesiredTacticalCoord(0,0),
	IsFirstRender(true),
	IsToRedraw(false),
	UnusedBool(false),
	VisibleCellRect(RECT_NONE),
	RubberBandStart(0,0),
	RubberBandEnd(0,0),
	WaypointAnimCounter(0),
	WaypointAnimTimer()
{
	ScreenText[0] = L'\0';
	CaptionStyle = CAPTION_NONE;
	CaptionArtTried = false;

	CoordToPixelMatrix.Make_Identity();
	CoordToPixelMatrix.Rotate_X(RAD_60);
	CoordToPixelMatrix.Rotate_Z(RAD_45);
	CoordToPixelMatrix.Scale(ISO_TILE_PIXEL_W / CELL_LEPTON_DIAG);

	/*
	 * PixelToCoordMatrix is the inverse isometric projection: it maps a screen-pixel offset
	 * (relative to the tactical view origin) back to world-lepton XY. Pixel X is scaled by the
	 * cell-height ratio and pixel Y by the cell-width ratio; the first row sums the two terms
	 * (world X) and the second row takes their difference (world Y).
	 */
	float x_scale = (float)CELL_LEPTON_W / CELL_PIXEL_W;
	float y_scale = (float)CELL_LEPTON_H / CELL_PIXEL_H;
	PixelToCoordMatrix.Set(
		 y_scale, x_scale, 0.0f, 0.0f,
		-y_scale, x_scale, 0.0f, 0.0f,
		 0.0f,    0.0f,    1.0f, 0.0f);

	TacticalMap = this;
}


/// <summary>
/// Destroys the tactical map and drops the global pointer to it.
/// </summary>
Tactical::~Tactical(void)
{
	TacticalMap = NULL;
}


/*
 * Coordinate conversion pipeline.
 * The tactical view maps between four spaces:
 * Cell             - integer map grid cell.
 * Coord            - world position in leptons (CELL_LEPTON per cell); Z is height.
 * Pixel            - screen pixel relative to the visible view (TacPixel subtracted).
 * Pixel (absolute) - pixel in the full virtual-map space (no TacPixel offset).
 * Forward (world -> screen):
 * Coord --Rectangular_To_Isometric--> iso-leptons --/CELL_LEPTON-->
 * absolute pixel --(Z lift)--> --(- TacPixel)--> screen pixel
 * Rectangular_To_Isometric  - pure 45-degree grid->diamond rotation (no scale/offset).
 * Coord_To_Pixel_Absolute   - Coord -> absolute pixel (rotation + lepton->pixel + Z lift).
 * Coord_To_Pixel            - Coord -> screen pixel (+ visibility test); subtracts TacPixel.
 * Z_Lepton_To_Pixel         - height lepton -> vertical pixel lift.
 * Inverse (screen -> world):
 * Pixel_To_Lepton           - absolute pixel -> world-lepton XY (applies PixelToCoordMatrix).
 * Pixel_To_Coord(_Absolute) - pixel -> Coord; the non-absolute form adds TacPixel first.
 * Pixel_To_Cell             - screen pixel -> Cell.
 * Pixel_To_Z_Lepton         - vertical pixel -> height lepton.
 * Coord_To_Cell - height-aware coord -> cell (picking).
 * Only the inverse uses a matrix (PixelToCoordMatrix); the forward path uses the integer
 * Rectangular_To_Isometric. CoordToPixelMatrix is the forward matrix; only the screen-relative
 * damage smoke offset (TechnoTypeClass::Particle_System_Offset) applies it.
 */


/// <summary>
/// Rotates a rectangular grid point onto the isometric axes.
/// This is the low level projection routine that the Coord to pixel conversions are built
/// from. The result keeps whatever scale went in, so leptons come back as leptons.
/// </summary>
/// <param name="point">The rectangular grid point, in lepton or cell units.</param>
/// <returns>Returns with the point rotated onto the isometric screen axes.</returns>
Point2D Tactical::Rectangular_To_Isometric(Point2D point)
{
	Point2D iso;
	iso.X = point.X * ISO_TILE_PIXEL_W / 2;
	iso.Y = point.X * ISO_TILE_PIXEL_H / 2;
	iso.X += point.Y * ISO_TILE_PIXEL_W / -2;
	iso.Y += point.Y * ISO_TILE_PIXEL_H / 2;
	return(iso);
}


/// <summary>
/// Projects a world Coord to an absolute (virtual-space) screen pixel: isometric rotation,
/// lepton-to-pixel divide, then a Z-height lift. Unlike Coord_To_Pixel it does not subtract the
/// tactical-view origin, so the result is in absolute pixel space.
/// </summary>
/// <param name="coord">World coordinate in leptons (X, Y, Z).</param>
/// <returns>Absolute screen-pixel position.</returns>
Point2D Tactical::Coord_To_Pixel_Absolute(Coord const & coord)
{
	Point2D pixel = Rectangular_To_Isometric(Point2D(coord.X, coord.Y));
	pixel.X /= CELL_LEPTON;
	pixel.Y /= CELL_LEPTON;
	pixel.Y -= Z_Lepton_To_Pixel(coord.Z);
	return(pixel);
}


/// <summary>
/// Projects a height-less world point to an absolute screen pixel.
/// This is the flat companion to the Coord form, for callers that have no height to lift by.
/// The tactical view origin is not subtracted, so the result is in absolute pixel space.
/// </summary>
/// <param name="point">The world point, in leptons.</param>
/// <returns>Returns with the absolute screen-pixel position.</returns>
Point2D Tactical::Coord_To_Pixel_Absolute(Point2D const & point)
{
	Point2D pixel = Rectangular_To_Isometric(point);
	pixel /= CELL_LEPTON;
	int lift = Z_Lepton_To_Pixel(0);
	return(pixel);
}


/// <summary>
/// Inverse projection primitive: maps an absolute screen pixel back to world-lepton XY by applying
/// PixelToCoordMatrix. Drops Z. Backs Pixel_To_Coord and Pixel_To_Coord_Absolute.
/// </summary>
/// <param name="pixel">Absolute screen-pixel position.</param>
/// <returns>World-lepton XY (no height).</returns>
Point2D Tactical::Pixel_To_Lepton(Point2D const & pixel)
{
	Vector3 vector(pixel.X, pixel.Y, 0.0);
	vector = PixelToCoordMatrix * vector;
	return(Point2D(vector.X, vector.Y));
}


/// <summary>
/// Converts a height in leptons into a vertical pixel lift.
/// This routine is used by the coordinate conversions to raise an object off the ground plane
/// of the isometric view by its height.
/// </summary>
/// <returns>Returns with the number of pixels the object should be lifted by.</returns>
int Tactical::Z_Lepton_To_Pixel(LEPTON lepton)
{
	return(Gamemd_Lepton_To_Pixel(lepton));
}


/// <summary>
/// Converts a vertical pixel lift back into a height in leptons.
/// This is the reverse of Z_Lepton_To_Pixel.
/// </summary>
/// <returns>Returns with the height that the pixel lift stands for.</returns>
LEPTON Tactical::Pixel_To_Z_Lepton(int pixel)
{
	static double z_leptons_per_pixel = CELL_LEPTON_DIAG / (Sim_Sin(RAD_60) * ISO_TILE_PIXEL_W);

	return(LEPTON(z_leptons_per_pixel * (pixel - 0.5)));
}


/***********************************************************************************************
 * DisplayClass::Coord_To_Pixel -- Determines X and Y pixel coordinates.                       *
 *                                                                                             *
 *    This is the routine that figures out the location on the screen for                      *
 *    a specified coordinate. It is one of the fundamental routines                            *
 *    necessary for rendering the game objects. It performs some quick                         *
 *    tests to see if the coordinate is in a visible region and returns                        *
 *    this check as a boolean value.                                                           *
 *                                                                                             *
 * INPUT:   coord -- The coordinate to check.                                                  *
 *                                                                                             *
 *          x,y   -- Reference to the pixel coordinates that this                              *
 *                   coordinate would be when rendered.                                        *
 *                                                                                             *
 * OUTPUT:  bool; Is this coordinate in a visible portion of the map?                          *
 *                                                                                             *
 * WARNINGS:   If the coordinate is not in a visible portion of the                            *
 *             map, then this X and Y parameters are not set.                                  *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/14/1994 JLB : Created.                                                                 *
 *   12/15/1994 JLB : Converted to member function.                                            *
 *   01/07/1995 JLB : Uses inline functions to extract coord components.                       *
 *   08/09/1995 JLB : Uses new coordinate system.                                              *
 *=============================================================================================*/
#define	EDGE_ZONE_W (ISO_TILE_PIXEL_W*6)
#define	EDGE_ZONE_H	(ISO_TILE_PIXEL_H*6)
bool Tactical::Coord_To_Pixel(Coord const & coord, Point2D & pixel)
{
	pixel = Coord_To_Pixel_Absolute(coord);
	pixel -= Point2D(TacPixelX, TacPixelY);

	if (pixel.X < -EDGE_ZONE_W) {
		return(false);
	}

	if (pixel.X > TacticalDimensions.Width + EDGE_ZONE_W) {
		return(false);
	}

	if (pixel.Y < -EDGE_ZONE_H) {
		return(false);
	}

	if (pixel.Y > TacticalDimensions.Height + EDGE_ZONE_H) {
		return(false);
	}

	return(true);
}


/***********************************************************************************************
 * DisplayClass::Pixel_To_Coord -- converts screen coord to COORDINATE                         *
 *                                                                                             *
 * INPUT:                                                                                      *
 *      x,y      pixel coordinates to convert                                                  *
 *                                                                                             *
 * OUTPUT:                                                                                     *
 *      COORDINATE of pixel                                                                    *
 *                                                                                             *
 * WARNINGS:                                                                                   *
 *      none.                                                                                  *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   11/09/1994 BR : Created.                                                                  *
 *   12/06/1994 JLB : Uses map dimension variables in display class.                           *
 *   12/10/1994 JLB : Uses union to speed building coordinate value.                           *
 *=============================================================================================*/
Coord Tactical::Pixel_To_Coord(Point2D const & pixel)
{
	/*
	**	If pixel coordinate is over the tactical map, then translate it into a coordinate
	**	value. If not, then just return with NULL.
	*/
	if (pixel.X < TacticalDimensions.Width && pixel.Y < TacticalDimensions.Height + TacticalDimensions.Y) {

		/*
		**	Normalize the pixel coordinates to be relative to the upper left corner
		**	of the tactical map. The coordinates are expressed in leptons.
		*/
		Point2D lepton = Pixel_To_Lepton(pixel + Point2D(TacPixelX, TacPixelY));
		return(Coord(lepton.X, lepton.Y, 0));
	}

	return(COORD_NONE);
}


/// <summary>
/// Converts an absolute screen pixel into a world coordinate.
/// Unlike Pixel_To_Coord, the pixel is taken to already be in absolute (virtual map) space,
/// so the tactical view origin is not added to it first.
/// </summary>
/// <param name="pixel">The absolute pixel position to convert.</param>
/// <returns>Returns with the world coordinate. Otherwise, COORD_NONE is returned if the pixel
/// lies outside the tactical view.</returns>
Coord Tactical::Pixel_To_Coord_Absolute(Point2D const & pixel)
{
	/*
	**	If pixel coordinate is over the tactical map, then translate it into a coordinate
	**	value. If not, then just return with NULL.
	*/
	if (pixel.X < TacticalDimensions.Width && pixel.Y < TacticalDimensions.Height) {

		Point2D lepton = Pixel_To_Lepton(pixel);
		return(Coord(lepton.X, lepton.Y, 0));
	}

	return(COORD_NONE);
}


/// <summary>
/// Starts a smooth scroll of the tactical view toward a coordinate.
/// This routine is used by the trigger system to pan the view to a point of interest. Only
/// the destination and rate are recorded here; the AI routine walks the view there a step at
/// a time over the following frames.
/// </summary>
/// <param name="coord">The coordinate to scroll the view to.</param>
/// <param name="speed">The scroll speed setting to travel at.</param>
void Tactical::Setup_Trigger_Scroll(Coord const & coord, int speed)
{
	static float _speeds[SCROLL_SPEED_COUNT] = {
		0.0015f,
		0.0030f,
		0.0075f,
		0.0300f,
		0.0600f
	};

	MoveFactor = 0;
	MoveSpeed = _speeds[speed];

	Point2D to;
	Coord_To_Pixel(coord, to);
	to.X += TacPixelX;
	to.Y += TacPixelY;
	MoveTo = to;
	MoveFrom = TacticalCoord;
}


/// <summary>
/// Handles the per-frame housekeeping of the tactical view.
/// This routine carries a trigger-driven scroll one step closer to its destination, ticks the
/// waypoint path animation along, and applies any view position that was asked for since the
/// last frame.
/// </summary>
/// <remarks>It is harmless to call this routine more than once in a game frame; only the
/// first call moves anything.</remarks>
void Tactical::AI(void)
{
	bool coordchanged = false;

	if (Session.Play) {
		return;
	}

	Map.Planning_Hold_Check();

	if (LastAIFrame != Frame) {
		if (ScenarioActive) {
			if (MoveTo != COORD_NONE && MoveSpeed != 0) {
				MoveFactor += MoveSpeed;
				if (MoveFactor > 1.0) {
					MoveFactor = 1.0;
				}

				Point2D move = Lerp(MoveFrom, MoveTo, MoveFactor);

				if (MoveFactor >= 1.0) {
					MoveTo = Point2D(0,0);
					MoveFrom = Point2D(0,0);
					MoveSpeed = 0;
					MoveFactor = 0;
				}

				Set_Tactical_Position(move);
				coordchanged = true;
			}
		}

		if (WaypointAnimTimer == 0) {
			WaypointAnimTimer = Rule->WaypointAnimationSpeed;
			WaypointAnimCounter++;
		}
	}

	LastAIFrame = Frame;

	if (DesiredTacticalCoord != TacticalCoord && !coordchanged) {
		Set_Tactical_Position(DesiredTacticalCoord);
	}
}


/// <summary>
/// Registers a region of the tactical view as needing a redraw.
/// This routine is called by anything that changes the look of the map. Where an area already
/// on the list can absorb the new one more cheaply than tracking both, the two are merged, so
/// that the render passes have as few regions to walk over as possible.
/// </summary>
/// <param name="area">The region of the view, as it is now, that has to be redrawn.</param>
/// <param name="refresh_shroud">Does the shroud and alpha lighting over the area need refreshing too?</param>
void Tactical::Register_Dirty_Area(Rect area, bool refresh_shroud)
{
	// The areas are kept where the last drawn picture had them, and the pan of the next draw moves them on.
	Add_Dirty_Area(area - Drawn_Picture_Offset(), refresh_shroud);
}


// Adds an area given where the last drawn picture had it.
void Tactical::Add_Dirty_Area(Rect area, bool refresh_shroud, bool only_buildings)
{
	int best_index = -1;
	int best = 0x7FFFFFFF;

	for (int i = 0; i < DirtyAreas.Count(); i++) {

		Rect rect = DirtyAreas[i].Area;
		Rect inter = Intersect(rect, area);
		Rect whole = Union(rect, area);

		if (inter.Is_Valid()) {
			if (inter == area) {
				if (!refresh_shroud || DirtyAreas[i].IsToRefreshShroud) {
					DirtyAreas[i].IsOnlyBuildings &= only_buildings;
					return;
				}
			} else if (inter == rect) {
				if (refresh_shroud || !DirtyAreas[i].IsToRefreshShroud) {
					only_buildings &= DirtyAreas[i].IsOnlyBuildings;
					DirtyAreas.Delete_Index(i);
					i--;
				}
			} else {
				int size = whole.Size();
				if (size < (rect.Size() + area.Size()) && size < best) {
					best = size;
					best_index = i;
				}
			}
		}

	}

	if (best_index == -1) {
		DirtyAreas.Add(DirtyAreaStruct(area, refresh_shroud, only_buildings));
	} else {
		DirtyAreas[best_index] = DirtyAreaStruct(Union(area, DirtyAreas[best_index].Area), refresh_shroud || DirtyAreas[best_index].IsToRefreshShroud, only_buildings && DirtyAreas[best_index].IsOnlyBuildings);
	}
}


void Tactical_noop(int,int,int,int)
{

}


// Shifts the dirty areas by the scroll offset, clips them to the view and discards those that scrolled out of it.
void Tactical::Clip_Dirty_Areas(int xoff, int yoff)
{
	for (int i = DirtyAreas.Count() - 1; i >= 0; i--) {
		DirtyAreas[i].Area = Intersect(TacticalRect - TacticalRect.TopLeft, DirtyAreas[i].Area + Point2D(xoff, yoff));
		if (!DirtyAreas[i].Area.Is_Valid()) {
			DirtyAreas.Delete_Index(i);
		}
	}
}


// The redraw of one cell draws the tiles of higher ground over it as well, with their extra pictures. This is further
// than any of them reaches from the cell.
static int const CELL_REDRAW_REACH = 256;

static KeptGroundList _KeptGround;

// The areas of this pass that take their ground from a copy, out of DirtyAreas until Put_Kept_Ground, and the areas
// whose ground is copied then.
static std::vector<std::pair<DirtyAreaStruct, KeptGround *>> _GroundFromCopy;
static std::vector<KeptGround *> _GroundToKeep;


// Whether the ground of the tile layer can be copied and put back: nothing records its draws and no light fade is deferred.
static bool Can_Keep_Ground(bool fullredraw)
{
	return(!fullredraw && !Debug_Map && !GpuLayer_Enabled() && !LayerFade_Active() && TileSurface->Bytes_Per_Pixel() == 2);
}


/// <summary>
/// Takes the dirty areas whose ground can come from a copy out of the list, so that the passes below the buildings
/// skip them. Put_Kept_Ground must follow those passes.
/// </summary>
/// <param name="xpanrect">The strip that scrolled in horizontally, if there is one.</param>
/// <param name="ypanrect">The strip that scrolled in vertically, if there is one.</param>
/// <param name="offset">How far the picture moved since the last pass.</param>
/// <param name="fullredraw">Is the whole view being redrawn?</param>
void Tactical::Take_Kept_Ground(Rect const & xpanrect, Rect const & ypanrect, Point2D const & offset, bool fullredraw)
{
	static Surface const * layer = NULL;
	static Rect view;
	_GroundFromCopy.clear();
	_GroundToKeep.clear();
	if (layer != TileSurface || view != TacticalRect || !Can_Keep_Ground(fullredraw)) {
		layer = TileSurface;
		view = TacticalRect;
		_KeptGround.Clear();
		return;
	}
	_KeptGround.Begin_Pass(offset, TacticalRect.Width, TacticalRect.Height);

	// Everything redrawn in this pass for another reason than a building's picture.
	std::vector<Rect> others;
	Point2D const corner = TacticalRect.Top_Left();
	for (Rect const & strip : {xpanrect, ypanrect}) {
		if (strip.Is_Valid()) {
			others.push_back(strip - corner);
		}
	}
	for (CellClass * cell : CellRedraw) {
		Point2D pixel;
		Coord_To_Pixel(Coord_Whole(Coord(cell->Fetch_CellID())), pixel);
		others.push_back(Rect(pixel.X - CELL_REDRAW_REACH, pixel.Y - CELL_REDRAW_REACH, 2 * CELL_REDRAW_REACH, 2 * CELL_REDRAW_REACH));
	}
	for (int i = 0; i < DirtyAreas.Count(); i++) {
		if (!DirtyAreas[i].IsOnlyBuildings) {
			others.push_back(DirtyAreas[i].Area);
		}
	}
	for (Rect const & rect : others) {
		_KeptGround.Drop_Touching(rect);
	}

	// Where two areas overlap, the shadows of the ground are drawn twice, so such an area is drawn as it is without copies.
	std::vector<bool> alone(DirtyAreas.Count());
	for (int i = 0; i < DirtyAreas.Count(); i++) {
		Rect const & area = DirtyAreas[i].Area;
		alone[i] = DirtyAreas[i].IsOnlyBuildings && !DirtyAreas[i].IsToRefreshShroud
			&& std::none_of(others.begin(), others.end(), [&](Rect const & rect) {return(rect.Is_Overlapping(area));});
		for (int j = 0; j < DirtyAreas.Count() && alone[i]; j++) {
			alone[i] = i == j || !DirtyAreas[j].Area.Is_Overlapping(area);
		}
	}

	for (int i = DirtyAreas.Count() - 1; i >= 0; i--) {
		if (!alone[i]) {
			continue;
		}
		bool is_new;
		KeptGround & entry = _KeptGround.Entry_Of(DirtyAreas[i].Area, is_new);
		if (Kept_Ground_Is_Current(entry)) {
			_GroundFromCopy.emplace_back(DirtyAreas[i], &entry);
			if (!Kept_Ground_Is_Checked()) {
				DirtyAreas.Delete_Index(i);
			}
		} else if (!is_new) {
			_GroundToKeep.push_back(&entry);
		}
	}
}


/// <summary>
/// Puts the copies Take_Kept_Ground chose into the tile layer, returns their areas to the dirty list for the building
/// pass, and copies the ground of the areas that came up again without a copy.
/// </summary>
void Tactical::Put_Kept_Ground(void)
{
	for (auto const & [area, entry] : _GroundFromCopy) {
		Kept_Ground_Use(*entry);
		if (!Kept_Ground_Is_Checked()) {
			DirtyAreas.Add(area);
		}
	}
	for (KeptGround * entry : _GroundToKeep) {
		Kept_Ground_Fill(*entry);
	}
}


/// <summary>
/// Clears the depth buffer over the parts of the view that are about to be redrawn.
/// This routine is called by Render before the background pass, after Clip_Dirty_Areas.
/// </summary>
/// <param name="fullredraw">Is the whole view being redrawn anyway?</param>
/// <param name="cliprect">The clipping rectangle for the per-cell depth wipes.</param>
void Tactical::Wipe_Depth(bool fullredraw, Rect const & cliprect)
{
	if (!fullredraw) {
		for (int i = DirtyAreas.Count() - 1; i >= 0; i--) {
			DepthBuffer->Update(DirtyAreas[i].Area);
			GpuLayer_Depth_Rect(DirtyAreas[i].Area);
		}
	}

	if (!CellRedraw.empty() && !fullredraw) {
		for (int i = 0; i < (int)CellRedraw.size(); i++) {
			Coord coord = CellRedraw[i]->Cell_Coord();
			coord.Z = 0;
			Point2D pixel;
			Coord_To_Pixel(coord, pixel);
			pixel += Point2D(ISO_TILE_PIXEL_W, ISO_TILE_PIXEL_H) / -2;
			pixel += TacticalRect.TopLeft;

			if (MainWindow) {
				CellRedraw[i]->Wipe_Depth(pixel, cliprect);
			}
		}
	}
}


/// <summary>
/// Renders the iso tiles that need refreshing this frame.
/// This routine is called by Render as part of the background pass. The cells flagged for
/// redraw and the registered dirty areas are refreshed, along with either the whole view or
/// only the strips that have just scrolled into it.
/// </summary>
/// <param name="xpanrect">The strip that scrolled in horizontally, if there is one.</param>
/// <param name="ypanrect">The strip that scrolled in vertically, if there is one.</param>
/// <param name="fullredraw">Redraw the whole view rather than just the scrolled strips?</param>
void Tactical::Render_Tiles(Rect const & xpanrect, Rect const & ypanrect, bool fullredraw)
{
	/*
	 * Either the whole view, or just the strips the pan exposed.
	 */
	if (fullredraw) {
		Collect_Lit_Tiles();
		Draw_Tiles(TacticalRect, TacticalRect);
		End_Lit_Tiles();
	} else {
		if (xpanrect.Is_Valid()) {
			Draw_Tiles(xpanrect, xpanrect);
		}
		if (ypanrect.Is_Valid()) {
			Draw_Tiles(ypanrect, ypanrect);
		}
	}

	/*
	 * The cells that were flagged for redraw.
	 */
	if (!CellRedraw.empty() && !fullredraw) {
		for (int i = 0; i < (int)CellRedraw.size(); i++) {
			Coord coord = Coord_Whole(Coord(CellRedraw[i]->Fetch_CellID()));
			Point2D pixel;
			Coord_To_Pixel(coord, pixel);

			Rect rect;
			rect.X = pixel.X - ISO_TILE_PIXEL_W / 2;
			rect.Y = pixel.Y;
			rect.Width = ISO_TILE_PIXEL_W;
			rect.Height = ISO_TILE_PIXEL_H;
			rect.Y += TacticalRect.Y;

			Rect inter = Intersect(TacticalRect, rect);

			if (inter.Is_Valid()) {
				Draw_Tiles(CellRedraw[i]->Fetch_CellID(), rect);
			}
		}
	}

	/*
	 * The areas that were registered as dirty.
	 */
	if (DirtyAreas.Count() && !fullredraw) {
		for (int j = DirtyAreas.Count() - 1; j >= 0; j--) {
			Rect redraw = DirtyAreas[j].Area;
			redraw.Y += TacticalRect.Y;
			redraw = Intersect(TacticalRect, redraw);

			if (redraw.Is_Valid()) {
				Draw_Tiles(redraw, redraw);
			}
		}
	}
}


/// <summary>
/// Renders the iso tile shadows that need refreshing this frame.
/// This routine is called by Render as part of the background pass. The cells flagged for
/// redraw and the registered dirty areas are refreshed, along with either the whole view or
/// only the strips that have just scrolled into it.
/// </summary>
/// <param name="xpanrect">The strip that scrolled in horizontally, if there is one.</param>
/// <param name="ypanrect">The strip that scrolled in vertically, if there is one.</param>
/// <param name="fullredraw">Redraw the whole view rather than just the scrolled strips?</param>
void Tactical::Render_Tile_Shadows(Rect const & xpanrect, Rect const & ypanrect, bool fullredraw)
{
	/*
	 * Either the whole view, or just the strips the pan exposed.
	 */
	if (fullredraw) {
		Draw_Tile_Shadows(TacticalRect, TacticalRect);
	} else {
		if (xpanrect.Is_Valid()) {
			Draw_Tile_Shadows(xpanrect, xpanrect);
		}
		if (ypanrect.Is_Valid()) {
			Draw_Tile_Shadows(ypanrect, ypanrect);
		}
	}

	/*
	 * The cells that were flagged for redraw.
	 */
	if (!CellRedraw.empty() && !fullredraw) {
		for (int i = 0; i < (int)CellRedraw.size(); i++) {
			Coord coord = Coord_Whole(Coord(CellRedraw[i]->Fetch_CellID()));
			Point2D pixel;
			Coord_To_Pixel(coord, pixel);

			Rect rect;
			rect.X = pixel.X - ISO_TILE_PIXEL_W / 2;
			rect.Y = pixel.Y;
			rect.Width = ISO_TILE_PIXEL_W;
			rect.Height = ISO_TILE_PIXEL_H;
			rect.Y += TacticalRect.Y;

			Rect inter = Intersect(TacticalRect, rect);

			if (inter.Is_Valid()) {
				Draw_Tile_Shadows(inter, inter);
			}
		}
	}

	/*
	 * The areas that were registered as dirty.
	 */
	if (DirtyAreas.Count()) {
		for (int j = DirtyAreas.Count() - 1; j >= 0; j--) {
			Rect redraw = DirtyAreas[j].Area;
			redraw.Y += TacticalRect.Y;
			redraw = Intersect(TacticalRect, redraw);

			if (redraw.Is_Valid()) {
				Draw_Tile_Shadows(redraw, redraw);
			}
		}
	}
}


/// <summary>
/// Renders the cell overlays that need refreshing this frame.
/// This routine is called by Render as part of the background pass. The cells flagged for
/// redraw and the registered dirty areas are refreshed, along with either the whole view or
/// only the strips that have just scrolled into it.
/// </summary>
/// <param name="xpanrect">The strip that scrolled in horizontally, if there is one.</param>
/// <param name="ypanrect">The strip that scrolled in vertically, if there is one.</param>
/// <param name="fullredraw">Redraw the whole view rather than just the scrolled strips?</param>
void Tactical::Render_Overlays(Rect const & xpanrect, Rect const & ypanrect, bool fullredraw)
{
	/*
	 * Either the whole view, or just the strips the pan exposed.
	 */
	if (fullredraw) {
		Draw_Overlays(TacticalRect);
	} else {
		if (xpanrect.Is_Valid()) {
			Draw_Overlays(xpanrect);
		}
		if (ypanrect.Is_Valid()) {
			Draw_Overlays(ypanrect);
		}
	}

	/*
	 * The cells that were flagged for redraw.
	 */
	if (!CellRedraw.empty() && !fullredraw) {
		for (int i = 0; i < (int)CellRedraw.size(); i++) {
			Coord coord = Coord_Whole(Coord(CellRedraw[i]->Fetch_CellID()));
			Point2D pixel;
			Coord_To_Pixel(coord, pixel);

			Rect rect;
			rect.X = pixel.X - ISO_TILE_PIXEL_W / 2;
			rect.Y = pixel.Y;
			rect.Width = ISO_TILE_PIXEL_W;
			rect.Height = ISO_TILE_PIXEL_H;
			rect.Y += TacticalRect.Y;

			Draw_Overlays(rect);
		}
	}

	/*
	 * The areas that were registered as dirty.
	 */
	if (DirtyAreas.Count()) {
		for (int i = DirtyAreas.Count() - 1; i >= 0; i--) {
			Rect redraw = DirtyAreas[i].Area;
			redraw.Y += TacticalRect.Y;
			redraw = Intersect(TacticalRect, redraw);

			if (redraw.Is_Valid()) {
				Draw_Overlays(redraw);
			}
		}
	}
}


/// <summary>
/// Renders the fogged object images that need refreshing this frame.
/// This routine is called by Render as part of the background pass. The cells flagged for
/// redraw and the registered dirty areas are refreshed, along with either the whole view or
/// only the strips that have just scrolled into it.
/// </summary>
/// <param name="xpanrect">The strip that scrolled in horizontally, if there is one.</param>
/// <param name="ypanrect">The strip that scrolled in vertically, if there is one.</param>
/// <param name="fullredraw">Redraw the whole view rather than just the scrolled strips?</param>
void Tactical::Render_Fogged_Objects(Rect const & xpanrect, Rect const & ypanrect, bool fullredraw)
{
	/*
	 * Either the whole view, or just the strips the pan exposed.
	 */
	if (fullredraw) {
		Draw_Fogged_Objects(TacticalRect);
	} else {
		if (xpanrect.Is_Valid()) {
			Draw_Fogged_Objects(xpanrect);
		}
		if (ypanrect.Is_Valid()) {
			Draw_Fogged_Objects(ypanrect);
		}
	}

	/*
	 * The cells that were flagged for redraw.
	 */
	if (!CellRedraw.empty() && !fullredraw) {
		for (int i = 0; i < (int)CellRedraw.size(); i++) {
			Coord coord = Coord_Whole(Coord(CellRedraw[i]->Fetch_CellID()));
			Point2D pixel;
			Coord_To_Pixel(coord, pixel);

			Rect rect;
			rect.X = pixel.X - ISO_TILE_PIXEL_W / 2;
			rect.Y = pixel.Y + TacticalRect.Y;
			rect.Width = ISO_TILE_PIXEL_W;
			rect.Height = ISO_TILE_PIXEL_H;

			Draw_Fogged_Objects(rect);
		}
	}

	/*
	 * The areas that were registered as dirty.
	 */
	if (DirtyAreas.Count()) {
		for (int i = DirtyAreas.Count() - 1; i >= 0; i--) {
			Rect redraw = DirtyAreas[i].Area;
			redraw.Y += TacticalRect.Y;
			redraw = Intersect(TacticalRect, redraw);

			if (redraw.Is_Valid()) {
				Draw_Fogged_Objects(redraw);
			}
		}
	}
}


/// <summary>
/// Renders the shroud and fog over the view.
/// This routine is called by Render alongside the other layer renderers. The cells flagged
/// for redraw and the registered dirty areas are covered again, along with either the whole
/// view or only the strips that have just scrolled into it.
/// </summary>
/// <param name="xpanrect">The strip that scrolled in horizontally, if there is one.</param>
/// <param name="ypanrect">The strip that scrolled in vertically, if there is one.</param>
/// <param name="cliprect">The clipping rectangle for the per-cell shroud and fog draws.</param>
/// <param name="fullredraw">Redraw the whole view rather than just the scrolled strips?</param>
void Tactical::Render_Shroud(Rect const & xpanrect, Rect const & ypanrect, Rect const & cliprect, bool fullredraw)
{
	/*
	 * The cells that were flagged for redraw.
	 */
	if (!CellRedraw.empty() && !fullredraw) {
		GpuLayer_Alpha_Changes();
		for (int i = 0; i < (int)CellRedraw.size(); i++) {
			Coord coord = CellRedraw[i]->Cell_Coord();
			coord.Z = 0;
			Point2D pixel;
			Coord_To_Pixel(coord, pixel);
			pixel += Point2D(ISO_TILE_PIXEL_W, ISO_TILE_PIXEL_H) / -2;
			pixel += TacticalRect.TopLeft;

			if (MainWindow) {
				CellRedraw[i]->Draw_Shroud_And_Fog(pixel, cliprect);
			}
			AlphaShapeClass::Draw_In_Area(pixel, cliprect);
		}
	} else if (fullredraw) {
		Draw_Shroud(TacticalRect);
	}

	/*
	 * The strips the pan exposed. A full redraw has already covered them.
	 */
	if (xpanrect.Is_Valid() && !fullredraw) {
		Draw_Shroud(xpanrect);
	}
	if (ypanrect.Is_Valid() && !fullredraw) {
		Draw_Shroud(ypanrect);
	}

	/*
	 * The areas that were registered as dirty.
	 */
	for (int i = 0; i < DirtyAreas.Count(); i++) {
		Rect redraw = DirtyAreas[i].Area + TacticalRect.TopLeft;
		Rect inter = Intersect(redraw, cliprect);

		if (DirtyAreas[i].IsToRefreshShroud) {
			GpuLayer_Alpha_Changes();
			AlphaBuffer->Update(inter);
			Draw_Shroud(inter);
		}
	}
}


// The areas the buildings and terrain objects of the tile layer are redrawn in: the cells flagged for redraw, the
// dirty areas, and the whole view or the strips the pan exposed.
std::vector<Rect> Tactical::Redraw_Areas(Rect const & xpanrect, Rect const & ypanrect, bool fullredraw)
{
	std::vector<Rect> areas;
	for (CellClass * cell : CellRedraw) {
		Point2D pixel;
		Coord_To_Pixel(Coord_Whole(Coord(cell->Fetch_CellID())), pixel);
		areas.push_back(Rect(pixel.X - ISO_TILE_PIXEL_W / 2, pixel.Y + TacticalRect.Y, ISO_TILE_PIXEL_W, ISO_TILE_PIXEL_H));
	}
	for (int i = DirtyAreas.Count() - 1; i >= 0; i--) {
		Rect redraw = DirtyAreas[i].Area;
		redraw.Y += TacticalRect.Y;
		Rect const inter = Intersect(TacticalRect, redraw);
		if (inter.Is_Valid()) {
			areas.push_back(inter);
		}
	}
	if (fullredraw) {
		areas.push_back(TacticalRect);
	} else {
		if (xpanrect.Is_Valid()) {
			areas.push_back(xpanrect);
		}
		if (ypanrect.Is_Valid()) {
			areas.push_back(ypanrect);
		}
	}
	return(areas);
}


/// <summary>
/// Collects the structures and terrain objects of the tile layer that this background pass may draw, with the place of
/// their pictures, so that the draw of each area tests these and not the whole ground layer.
/// </summary>
/// <param name="areas">The areas the pass redraws, by Redraw_Areas, and those whose ground comes from a copy.</param>
/// <param name="terrain">Receives the terrain objects over the bounds of the areas, in layer order.</param>
/// <param name="buildings">Receives the structures over the bounds of the areas, in layer order.</param>
void Tactical::Ground_Objects_In(std::vector<Rect> const & areas, std::vector<LayerObject> & terrain, std::vector<LayerObject> & buildings) const
{
	Rect bounds;
	for (Rect const & area : areas) {
		bounds = Union(bounds, area);
	}
	if (!bounds.Is_Valid()) {
		return;
	}
	LayerClass & layer = DisplayClass::Layer[LAYER_GROUND];
	int const count = layer.Count();
	for (int i = 0; i < count; i++) {
		if (i + WALK_LOADS_AHEAD < count) {
			Prefetch_Object_Start(layer[i + WALK_LOADS_AHEAD]);
		}
		ObjectClass * const obj = layer[i];
		RTTIType const rtti = obj->RTTI;
		if (rtti != RTTI_BUILDING && rtti != RTTI_TERRAIN) {
			continue;
		}
		TerrainRenderItem const * const item = rtti == RTTI_TERRAIN ? RenderScene_Terrain(*obj) : NULL;
		Rect const place = item != NULL && RenderScene_Draws_Items() ? TerrainClass::Item_Render_Rect(*item) : obj->Get_Render_Rect();
		Rect const picture = place + TacticalRect.Top_Left();
		if (picture.Is_Overlapping(bounds)) {
			(rtti == RTTI_TERRAIN ? terrain : buildings).push_back(LayerObject{obj, item, picture});
		}
	}
}


static void Fill_Outside_Map(Surface & surface, Rect const & rect)
{
	if (!GpuDraw_Fill(surface, rect, TBLACK)) {
		surface.Fill_Rect(rect, TBLACK);
	}
}


/// <summary>
/// Blacks out the parts of the tactical view that the map does not reach.
/// </summary>
/// <param name="surface">The composite surface to paint on. It must already be locked.</param>
void Tactical::Render_Outside_Map(Surface & surface)
{
	Point2D minimum;
	Point2D maximum;
	Tactical_Position_Limits(minimum, maximum);

	// The box spans everything the view can show across the whole legal scroll range.
	int left = minimum.X - TacticalRect.Width / 2 - TacPixelX;
	int right = maximum.X + TacticalRect.Width / 2 - TacPixelX;
	int top = TacticalRect.Y + minimum.Y - TacticalRect.Height / 2 - TacPixelY;
	int bottom = TacticalRect.Y + maximum.Y + TacticalRect.Height / 2 - TacPixelY;

	if (left > TacticalRect.X) {
		Fill_Outside_Map(surface, Rect(TacticalRect.X, TacticalRect.Y, left - TacticalRect.X, TacticalRect.Height));
	}

	if (right < TacticalRect.X + TacticalRect.Width) {
		Fill_Outside_Map(surface, Rect(right, TacticalRect.Y, TacticalRect.X + TacticalRect.Width - right, TacticalRect.Height));
	}

	if (top > TacticalRect.Y) {
		Fill_Outside_Map(surface, Rect(TacticalRect.X, TacticalRect.Y, TacticalRect.Width, top - TacticalRect.Y));
	}

	if (bottom < TacticalRect.Y + TacticalRect.Height) {
		Fill_Outside_Map(surface, Rect(TacticalRect.X, bottom, TacticalRect.Width, TacticalRect.Y + TacticalRect.Height - bottom));
	}
}


// Names a rectangle of the tile layer that the background pass draws into, for the GPU pass's uploads.
static void Note_Layer_Write(Rect const & rect)
{
	Rect const inside = Intersect(TacticalRect, rect);
	if (!inside.Is_Valid()) {
		return;
	}
	if (DSurface * const tiles = dynamic_cast<DSurface *>(TileSurface)) {
		tiles->Note_Written(inside);
	}
	DepthBuffer->Note_Written(inside);
	AlphaBuffer->Note_Written(inside);
}


static bool _NamingCellDraws = false;
// The rectangles Note_Cell_Draw named in this background pass. Neighbouring cells redraw the same tiles.
static std::vector<Rect> _CellDrawsNamed;


void Note_Cell_Draw(Rect const & rect)
{
	if (_NamingCellDraws && rect.Is_Valid() && std::find(_CellDrawsNamed.begin(), _CellDrawsNamed.end(), rect) == _CellDrawsNamed.end()) {
		_CellDrawsNamed.push_back(rect);
		Note_Layer_Write(rect);
	}
}


// Moves the tile layer's picture and planes by the pan without copying the picture, when the layer
// can scroll; false means nothing moved. The rectangles are the kept part before and after the move.
static bool Scroll_Tile_Layer(int xoffset, int yoffset, Rect const & destrect, Rect const & sourcerect)
{
	DSurface * const tiles = dynamic_cast<DSurface *>(TileSurface);
	static bool const off = std::getenv("OPENYR_NO_TILE_SCROLL") != NULL;
	if (off || tiles == NULL || !tiles->Scroll(xoffset, yoffset)) {
		return(false);
	}
	if (EmissivePlane * const plane = Emissive_Plane_For(TileSurface)) {
		Emissive_Copy_Rect(*plane, destrect.X, destrect.Y, *plane, sourcerect.X, sourcerect.Y, sourcerect.Width, sourcerect.Height);
	}
	return(true);
}


// Names the rectangles the layer renderers of the background pass clip their draws to.
void Tactical::Note_Layer_Writes(Rect const & xpanrect, Rect const & ypanrect, bool fullredraw)
{
	_CellDrawsNamed.clear();
	if (fullredraw) {
		Note_Layer_Write(TacticalRect);
		return;
	}
	Note_Layer_Write(xpanrect);
	Note_Layer_Write(ypanrect);
	for (CellClass * cell : CellRedraw) {
		Point2D pixel;
		Coord_To_Pixel(Coord_Whole(Coord(cell->Fetch_CellID())), pixel);
		Note_Layer_Write(Rect(pixel.X - ISO_TILE_PIXEL_W / 2, pixel.Y + TacticalRect.Y, ISO_TILE_PIXEL_W, ISO_TILE_PIXEL_H));
	}
	for (int index = 0; index < DirtyAreas.Count(); index++) {
		Rect area = DirtyAreas[index].Area;
		area.Y += TacticalRect.Y;
		Note_Layer_Write(area);
	}
}


/// <summary>
/// Draws the tile layer: the ground and whatever stays in it between frames.
/// This is the drawing part of the background pass. A pan has moved the layer already.
/// </summary>
/// <param name="xoffset">How far the pan moved the layer right.</param>
/// <param name="yoffset">How far the pan moved the layer down.</param>
/// <param name="fullredraw">Redraw the whole view rather than just the scrolled strips?</param>
void Tactical::Render_Layer(int xoffset, int yoffset, bool fullredraw)
{
	unsigned const panwidth = abs(xoffset);
	unsigned const panheight = abs(yoffset);
	Surface * prevlogical = LogicalSurface;
	LogicalSurface = TileSurface;
	LogicalSurface->Lock();

	PerfScope terrain_scope(PERF_DRAW_TERRAIN);
	if (fullredraw) {
		Slow_Draw_Note(SLOW_DRAW_LAYER_REDRAW);
	}

	/*
	 * Build the two redraw strips that the pan exposed. 'xpanrect' is the full-height strip
	 * revealed by horizontal scrolling (left edge if scrolled right, right edge if scrolled
	 * left), 'ypanrect' the strip revealed by vertical scrolling. 'bounds' is the region
	 * that the blit above preserved, used to clip the depth wipe and shroud.
	 */
	bool scrolled_left = LastTacPixelX > TacPixelX;
	bool scrolled_right = LastTacPixelX < TacPixelX;
	bool scrolled_up = LastTacPixelY > TacPixelY;
	bool scrolled_down = LastTacPixelY < TacPixelY;

	Rect leftstrip(TacticalRect.X, TacticalRect.Y, panwidth, TacticalRect.Height);
	Rect rightstrip(TacticalRect.X + TacticalRect.Width - panwidth, TacticalRect.Y, panwidth, TacticalRect.Height);
	Rect leftclip = Intersect(leftstrip, TacticalRect);
	Rect rightclip = Intersect(rightstrip, TacticalRect);

	Rect topstrip;
	Rect bottomstrip;
	if (scrolled_left || scrolled_right) {
		int stripx = scrolled_left ? TacticalRect.X + panwidth : TacticalRect.X;
		topstrip = Rect(stripx, TacticalRect.Y, TacticalRect.Width - panwidth, panheight);
		bottomstrip = Rect(stripx, TacticalRect.Y + TacticalRect.Height - panheight, TacticalRect.Width - panwidth, panheight);
	} else {
		topstrip = Rect(TacticalRect.X, TacticalRect.Y, TacticalRect.Width, panheight);
		bottomstrip = Rect(TacticalRect.X, TacticalRect.Y + TacticalRect.Height - panheight, TacticalRect.Width, panheight);
	}
	Rect topclip = Intersect(topstrip, TacticalRect);
	Rect bottomclip = Intersect(bottomstrip, TacticalRect);

	Rect bounds(TacticalRect.X + (scrolled_left ? panwidth : 0),
			TacticalRect.Y + (scrolled_up ? panheight : 0),
			TacticalRect.Width - panwidth, TacticalRect.Height - panheight);

	Rect xpanrect(0, 0, 0, 0);
	Rect ypanrect(0, 0, 0, 0);
	if (scrolled_left) {
		xpanrect = leftclip;
	} else if (scrolled_right) {
		xpanrect = rightclip;
	}
	if (scrolled_up) {
		ypanrect = topclip;
	} else if (scrolled_down) {
		ypanrect = bottomclip;
	}

	// The strip draws repaint colour without touching the emissive mask, so the mask in each strip starts clear.
	// Whatever is drawn into the tile layer while a light fade is deferred takes the light the layer's picture has.
	static std::vector<CellClass *> fade_cells;
	fade_cells.clear();
	if (LayerFade_Active() && !fullredraw) {
		if (xpanrect.Is_Valid()) {
			Cells_Under(xpanrect, fade_cells);
		}
		if (ypanrect.Is_Valid()) {
			Cells_Under(ypanrect, fade_cells);
		}
		for (int index = 0; index < DirtyAreas.Count(); index++) {
			// The pan moves the areas in Clip_Dirty_Areas below, and they are drawn where it puts them.
			Rect redraw = DirtyAreas[index].Area + Point2D(xoffset, yoffset);
			redraw.Y += TacticalRect.Y;
			redraw = Intersect(TacticalRect, redraw);
			if (redraw.Is_Valid()) {
				Cells_Under(redraw, fade_cells);
			}
		}
		for (CellClass * cell : CellRedraw) {
			Cells_Under(cell->Cell_Render_Rect(), fade_cells);
		}
	}
	LayerFadeDrawScope fade_scope(fullredraw, fade_cells);

	Emissive_After_Fill(*LogicalSurface, xpanrect);
	Emissive_After_Fill(*LogicalSurface, ypanrect);
	GpuLayer_Begin_Pass(*TileSurface, TacticalRect, fullredraw, GpuDraw_Layer_Is_Gpus());
	if (fullredraw) {
		// The whole view covers them.
		CellRedraw.clear();
		DirtyAreas.Clear();
	} else {
		Clip_Dirty_Areas(xoffset, yoffset);
	}
	Note_Layer_Writes(xpanrect, ypanrect, fullredraw);
	Take_Kept_Ground(xpanrect, ypanrect, Point2D(xoffset, yoffset), fullredraw);
	Wipe_Depth(fullredraw, bounds);
	{
		PerfScope shroud_scope(PERF_DRAW_SHROUD);
		Render_Shroud(xpanrect, ypanrect, bounds, fullredraw);
	}
	Render_Tiles(xpanrect, ypanrect, fullredraw);
	std::vector<Rect> const areas = Redraw_Areas(xpanrect, ypanrect, fullredraw);
	std::vector<Rect> reach = areas;
	for (auto const & [area, entry] : _GroundFromCopy) {
		// Only the building pass draws these; Put_Kept_Ground returns them to the dirty areas before it.
		reach.push_back(area.Area + Point2D(0, TacticalRect.Y));
	}
	std::vector<LayerObject> terrain;
	std::vector<LayerObject> buildings;
	Ground_Objects_In(reach, terrain, buildings);
	if (GpuLayer_Software_Draws(GPU_LAYER_FOGGED)) {
		Render_Fogged_Objects(xpanrect, ypanrect, fullredraw);
	}
	if (GpuLayer_Software_Draws(GPU_LAYER_OVERLAYS)) {
		Render_Overlays(xpanrect, ypanrect, fullredraw);
	}
	if (GpuLayer_Software_Draws(GPU_LAYER_TERRAIN)) {
		for (Rect const & area : areas) {
			Draw_Terrain(true, area, area, terrain);
		}
	}
	if (GpuLayer_Software_Draws(GPU_LAYER_SHADOWS)) {
		Render_Tile_Shadows(xpanrect, ypanrect, fullredraw);
	}
	Put_Kept_Ground();
	if (GpuLayer_Software_Draws(GPU_LAYER_BUILDINGS)) {
		for (Rect const & area : Redraw_Areas(xpanrect, ypanrect, fullredraw)) {
			Draw_Buildings(true, area, area, buildings);
		}
	}
	GpuLayer_End_Pass();

	for (int index = DirtyAreas.Count() - 1; index >= 0; index--) {
		DirtyAreas.Delete_Index(index);
	}

	LogicalSurface->Unlock();
	LogicalSurface = prevlogical;
	CellRedraw.clear();
}


/// <summary>
/// Draws the whole tile layer again in software after draws that only the GPU made (gpulayer.h).
/// It leaves the areas registered for the next background pass alone.
/// </summary>
/// <param name="reason">What is about to read the layer, for the log.</param>
void Tactical::Make_Layer_Whole(char const * reason)
{
	GpuLayerWholeScope whole_scope(reason);
	std::vector<DirtyAreaStruct> areas;
	for (int index = 0; index < DirtyAreas.Count(); index++) {
		areas.push_back(DirtyAreas[index]);
	}
	DirtyAreas.Clear();
	std::vector<CellClass *> cells;
	cells.swap(CellRedraw);

	// The depths keep their bias, which the objects recorded so far were placed by; Fill would reset it.
	Rect const whole(0, 0, TacticalRect.Width, TacticalRect.Height);
	DepthBuffer->Update(whole);
	AlphaBuffer->Update(whole);
	Emissive_After_Fill(*TileSurface, TacticalRect);
	Render_Layer(0, 0, true);

	for (DirtyAreaStruct const & area : areas) {
		DirtyAreas.Add(area);
	}
	cells.swap(CellRedraw);
}


/// <summary>
/// Renders the tactical map for one display pass.
/// A frame is assembled from several passes. The pan pass scrolls the cached surfaces, the
/// background pass rebuilds the terrain layers into them, and the foreground pass draws the
/// objects and overlays on top. A caller with no reason to split the work asks for
/// DRAW_PASS_FULL and gets all of it in one call.
/// </summary>
/// <param name="surface">The composite surface the foreground objects are drawn onto.</param>
/// <param name="fullredraw">Redraw the whole view rather than just the scrolled strips?</param>
/// <param name="drawpass">Which rendering pass to perform. See DrawPassType.</param>
void Tactical::Render(Surface & surface, bool fullredraw, int drawpass)
{
	/*
	 * Set true when the view scrolled further than one screen, so the still-valid region can no
	 * longer be blitted and a full redraw is forced. It persists across the passes of a frame.
	 */
	static bool scrolled_off_screen = false;

	/*
	 * The composite surface to draw the foreground objects onto. This tracks the front buffer
	 * across the surface swap performed during the pan pass.
	 */
	Surface * composite = &surface;

	SelectableObjects.clear();
	bool has_selectable_buildings = Contains_Selectable_Buildings(TacticalRect);

	if (drawpass == DRAW_PASS_PAN || drawpass == DRAW_PASS_FULL) {
		Register_Undrawn_Edges(fullredraw);
	}

	/*
	 * Work out how far the view has panned since the last frame. A pan smaller than the view can be
	 * satisfied by blitting the still-valid region and only redrawing the strips that scrolled in;
	 * a larger pan forces a full redraw.
	 */
	int xoffset = LastTacPixelX - TacPixelX;
	int yoffset = LastTacPixelY - TacPixelY;

	if (drawpass == DRAW_PASS_PAN) {
		if (abs(xoffset) < TacticalRect.Width && abs(yoffset) < TacticalRect.Height) {
			scrolled_off_screen = false;
		} else {
			fullredraw = true;
			scrolled_off_screen = true;
		}
	} else {
		if (scrolled_off_screen) {
			fullredraw = true;
		}
	}

	/*
	 * Either the whole view, or just the strips the pan exposed.
	 */
	if (fullredraw) {
		xoffset = 0;
		yoffset = 0;
	}

	/*
	 * Decide whether the cached layers actually need to be rebuilt this pass. A pending redraw,
	 * selectable buildings, dirty areas or a pixel pan all force a rebuild; but once the first
	 * frame has been rendered, a pan is only honoured if the world coordinate also changed. The
	 * foreground pass never rebuilds the cached layers.
	 */
	bool render;
	/*
	 * Either the whole view, or just the strips the pan exposed.
	 */
	if (fullredraw) {
		render = true;
	} else if (IsFirstRender) {
		if (has_selectable_buildings) {
			render = true;
		} else {
			render = IsToRedraw || DirtyAreas.Count() != 0 || TacPixelX != LastTacPixelX || TacPixelY != LastTacPixelY;
		}
	} else if (has_selectable_buildings) {
		render = true;
	} else if (DirtyAreas.Count() == 0 && IsToRedraw) {
		render = true;
	} else if (DirtyAreas.Count() == 0 && TacticalCoord.X == LastTacticalCoord.X && TacticalCoord.Y == LastTacticalCoord.Y) {
		render = false;
	} else {
		render = IsToRedraw || DirtyAreas.Count() != 0 || TacPixelX != LastTacPixelX || TacPixelY != LastTacPixelY;
	}

	if (drawpass != DRAW_PASS_FOREGROUND && render) {

		/*
		 * The magnitude of the pan, and the source/destination rectangles for shifting the
		 * still-valid portion of the cached surface across by that amount.
		 */
		unsigned panwidth = abs(xoffset);
		unsigned panheight = abs(yoffset);
		int ystart = (yoffset >= 0) ? 0 : -yoffset;
		int xstart = (xoffset >= 0) ? 0 : -xoffset;

		Rect sourcerect(TacticalDimensions.X + xstart, TacticalDimensions.Y + ystart,
					TacticalDimensions.Width - panwidth, TacticalDimensions.Height - panheight);
		Rect destrect(TacticalDimensions.X + ((xoffset <= 0) ? 0 : xoffset),
					TacticalDimensions.Y + ((yoffset <= 0) ? 0 : yoffset),
					TacticalDimensions.Width - panwidth, TacticalDimensions.Height - panheight);

		if (xoffset != 0 || yoffset != 0) {
			bool scrolled = false;
			if (drawpass == DRAW_PASS_PAN || drawpass == DRAW_PASS_FULL) {
				scrolled = Scroll_Tile_Layer(xoffset, yoffset, destrect, sourcerect);
				if (scrolled) {
					GpuLayer_Scroll(*TileSurface, xoffset, yoffset);
				} else {
					GpuLayer_Invalidate("the layer was copied on a scroll");
					CompositeSurface->Blit_From(destrect, *TileSurface, sourcerect);
				}
			}
			if (drawpass == DRAW_PASS_PAN || drawpass == DRAW_PASS_FULL) {
				DepthBuffer->Pan(-xoffset, -yoffset, 0xFFFFu);
			}
			if (drawpass == DRAW_PASS_PAN || drawpass == DRAW_PASS_FULL) {
				AlphaBuffer->Pan(-xoffset, -yoffset, 0x7Fu);
			}
			if ((drawpass == DRAW_PASS_PAN || drawpass == DRAW_PASS_FULL) && !scrolled) {

				/*
				 * Swap the composite and tile surfaces so the freshly-panned image becomes the
				 * render target.
				 */
				Surface * oldcomp = CompositeSurface;
				CompositeSurface = TileSurface;
				TileSurface = oldcomp;
				composite = CompositeSurface;
				LogicalSurface = CompositeSurface;
			}
		} else {
			if (fullredraw && (drawpass == DRAW_PASS_PAN || drawpass == DRAW_PASS_FULL)) {
				DepthBuffer->Fill(0xFFFFu);
				AlphaBuffer->Fill(127u);
			}
		}

		if (drawpass == DRAW_PASS_PAN) {
			return;
		}

		if (!Debug_Map) {
			Register_Dirty_Buildings(Rect(TacticalRect.X - 64, TacticalRect.Y - 64, TacticalRect.Width + 128, TacticalRect.Height + 128));
		}

		if (drawpass == DRAW_PASS_BACKGROUND || drawpass == DRAW_PASS_FULL) {
			Render_Layer(xoffset, yoffset, fullredraw);
		}
	}

	/*
	 * Remember this frame's position for the next pan calculation.
	 */
	LastTacticalCoord.X = TacticalCoord.X;
	LastTacticalCoord.Y = TacticalCoord.Y;
	LastTacPixelX = TacPixelX;
	LastTacPixelY = TacPixelY;

	if (drawpass == DRAW_PASS_BACKGROUND) {
		if (GpuLayer_Needs_Whole(GpuDraw_Layer_Is_Gpus())) {
			Make_Layer_Whole("a record that ended");
		} else if (GpuLayer_Check_Requested() && !GpuLayer_Software_Is_Whole()) {
			Make_Layer_Whole("layercheck");
		}
	}

	if ((drawpass == DRAW_PASS_BACKGROUND && !GpuDraw_Tiles_Left()) || drawpass == DRAW_PASS_FULL) {
		PerfScope tilecopy_scope(PERF_DRAW_TILECOPY);
		LogicalSurface->Blit_From(TacticalRect, *TileSurface, TacticalRect);
	} else if (drawpass == DRAW_PASS_BACKGROUND && Emissive_Is_Enabled()) {
		// The pixels stay behind for the GPU pass, but the emissive values the last frame's objects left must go.
		Emissive_After_Bit_Blit(*LogicalSurface, TacticalRect.X, TacticalRect.Y, *TileSurface, TacticalRect.X, TacticalRect.Y, TacticalRect.Width, TacticalRect.Height);
	}

	if (drawpass == DRAW_PASS_FOREGROUND || drawpass == DRAW_PASS_FULL) {
		Render_Foreground(*composite);
	}
}


void Tactical::Render_Foreground(Surface & composite)
{
	int i;

	ShadowOnce_Next_Frame();

	Add_Buildings_To_Selectable(TacticalRect);
	composite.Lock();
	Surface * savedlogical = LogicalSurface;
	LogicalSurface = &composite;
	{
		PerfScope overlay_scope(PERF_DRAW_OVERLAY);
		Draw_Waypoints(false);
		Draw_Rally_Points(false);
		Draw_Placement(false);
	}

#ifdef _DEBUG
	if (DrawOccupierLinks) Debug_Draw_Occupier_Links();
	if (OccupationBitPrint) Debug_Draw_Occupation_Flags();
#endif

	{
		PerfScope fx_scope(PERF_DRAW_FX);
		VeinholeMonsterClass::Draw_All();
		IonBlastClass::Draw_All();
	}
	{
		PerfScope objects_scope(PERF_DRAW_OBJECTS);
		Draw_Objects(true);
	}
	{
		PerfScope fx_scope(PERF_DRAW_FX);
		SpotLightClass::Draw_All();
		LaserDrawClass::Draw_All();
		EBoltClass::Draw_All();
		LineTrailClass::Update_And_Draw_All();
		RadBeamClass::Draw_All();
		Draw_Mind_Control_Links();
		Draw_Psychic_Lines();
		Draw_Airstrike_Lines();
		Draw_Hidden_Markers();
		Draw_Beacons();
	}

	for (i = 0; i < CurrentObject.Count(); i++) {
		ObjectClass * object = CurrentObject[i];
		if (object->Class_Of() != NULL && object->Class_Of()->IsHasRadialIndicator) {
			object->Draw_Radial_Indicator();
		}
	}

	for (i = 0; i < CurrentObject.Count(); i++) {
		ObjectClass * object = CurrentObject[i];
		if (object->Fetch_RTTI() == RTTI_BUILDING) {
			static_cast<BuildingClass *>(object)->Draw_Defence_Range();
		}
	}

	{
		PerfScope overlay_scope(PERF_DRAW_OVERLAY);
		Draw_Rubber_Band();
		Draw_Waypoints(true);
		Draw_Planned_Orders();
		Draw_Rally_Points(true);
		Draw_Placement(true);
		Draw_Placement_Range();
		Draw_Super_Range();
		Draw_Chrono_Screen_Effect();
		Draw_Flying_Texts();

		for (i = 0; i < CurrentObject.Count(); i++) {
			ObjectClass * object = CurrentObject[i];
			if (object->Is_Techno() && ((TechnoClass*)object)->IsSelected) {
				if (TechnoClass::ActionLines == true && ((TechnoClass*)object)->House->Is_Player_Control()) {
					((TechnoClass*)object)->Draw_Action_Line();
				}
			}
		}

		Render_Outside_Map(composite);
		Ring_Glow_Flush(composite);
	}

	LogicalSurface = savedlogical;
	composite.Unlock();
	Draw_Screen_Text(ScreenText);

	IsFirstRender = false;
	IsToRedraw = false;
}


/// <summary>
/// Sets the caption shown over the tactical view.
/// A caption is the text from the string table and the frame of the caption art that goes
/// with it, as gamemd keeps them (0x6d4db0). A null text takes the text down.
/// </summary>
/// <param name="text">The caption text, or NULL for none.</param>
/// <param name="style">The frame of GRFXTXT.SHP that is drawn in place of the text, or -1 for none.</param>
void Tactical::Set_Caption_Text(wchar_t const * text, int style)
{
	if (text == NULL) {
		ScreenText[0] = L'\0';
	} else {
		wcsncpy(ScreenText, text, ARRAY_SIZE(ScreenText) - 1);
		ScreenText[ARRAY_SIZE(ScreenText) - 1] = L'\0';
	}
	CaptionStyle = style;
}


/// <summary>
/// Clears the caption shown over the tactical view.
/// </summary>
void Tactical::Clear_Caption_Text(void)
{
	Set_Caption_Text(NULL, CAPTION_NONE);
}


// The side of the local player's country, or NULL when there is no player or the country has no side.
static SideClass const * Caption_Side(void)
{
	if (PlayerPtr == NULL || PlayerPtr->Class == NULL) {
		return(NULL);
	}
	SideType const side = PlayerPtr->Class->Side;
	return(side != SIDE_NONE && side < Sides.Count() ? Sides[side] : NULL);
}


/// <summary>
/// Fetches the caption art, GRFXTXT.SHP, which the game reads when it is first wanted, as
/// gamemd reads it at start up (0x52ba60, GRFXTXT_SHP) when the file exists. The local
/// player's side can name another file with GraphicalText.Image (Ares), read again when the
/// player's side changes.
/// </summary>
/// <returns>The shape, or NULL when the game has no such file.</returns>
ShapeSet const * Tactical::Caption_Art(void)
{
	std::string name = "GRFXTXT.SHP";
	SideClass const * side = Caption_Side();
	if (side != NULL && !side->GraphicalTextImage.empty()) {
		name = side->GraphicalTextImage;
	}
	if (!CaptionArtTried || !Equals_No_Case(CaptionArtName, name)) {
		CaptionArtTried = true;
		CaptionArtName = name;
		CaptionArtData.reset();
		CCFileClass file(name.c_str());
		if (file.Is_Available()) {
			CaptionArtData.reset((char *)Load_Alloc_Data(file));
		}
	}
	return((ShapeSet const *)CaptionArtData.get());
}


/// <summary>
/// Draws the caption across the middle of the tactical view.
/// As gamemd does (0x6d4e20), the caption art, frame CaptionStyle of GRFXTXT.SHP, is centred in
/// the area of the view that is not under the sidebar. Without the art or its palette, or when
/// the style names no frame of it, the text is printed centred in the view in the interface's text
/// colour instead. Nothing is drawn while the map editor is running.
/// </summary>
/// <param name="text">The text to display. A NULL or empty string draws nothing.</param>
void Tactical::Draw_Screen_Text(wchar_t const * text)
{
	if (Debug_Map) {
		return;
	}
	if ((text == NULL || !wcslen(text)) && CaptionStyle == CAPTION_NONE) {
		return;
	}

	// GraphicalText.Palette (Ares) of the local player's side replaces GRFXTXT.PAL when its file can be read.
	ConvertClass * drawer = GrfxTxtDrawer;
	SideClass const * side = Caption_Side();
	if (side != NULL && !side->GraphicalTextPalette.empty()) {
		ConvertClass * custom = Custom_Palette_Drawer(side->GraphicalTextPalette);
		if (custom != NULL) {
			drawer = custom;
		}
	}

	if (CaptionStyle != CAPTION_NONE && drawer != NULL) {
		ShapeSet const * art = Caption_Art();
		if (art != NULL && CaptionStyle < art->Get_Count()) {
			// gamemd centres the art in its view, which has no sidebar in it. Horizontally this is the
			// map area left of the modern panel, or the classic layout's view; vertically it is the whole view.
			Rect const view = Tactical_View_Rect();
			int const right = Modern_Interface() ? Hud_Panel_Place().Shown.X : view.X + view.Width;
			Point2D const centre = Screen_To_View_Offset(Point2D(view.X + (right - view.X) / 2 - ScreenTacticalRect.X, 0));
			Point2D point(TacticalRect.X + centre.X - art->Get_Width() / 2, TacticalRect.Y + (TacticalRect.Height - art->Get_Height()) / 2);
			Draw_Shape(*CompositeSurface, *drawer, art, CaptionStyle, point, TacticalRect, SHAPE_NORMAL);
			return;
		}
	}

	if (text == NULL || !wcslen(text)) {
		return;
	}
	std::string const line = Wide_To_UTF8(text);
	Point2D const point(TacticalRect.X + TacticalRect.Width / 2, TacticalRect.Y + TacticalRect.Height / 2);
	Simple_Text_Print(line.c_str(), *CompositeSurface, TacticalRect, point, ColorSchemes[GadgetClass::Get_Color_Scheme()], 0, (TextPrintType)(TPF_CENTER | TPF_EFNT | TPF_FULLSHADOW), 1);
}


/// <summary>
/// The height level the placement squares are drawn at when they ignore the terrain, or -1 when
/// each square follows its own cell as in gamemd.
/// The squares are flat in the modern interface style while FlatPlacementGrid is on; they then all
/// sit at the height of the cell under the pointer.
/// </summary>
int Tactical::Placement_Flat_Level(void) const
{
	if (!Modern_Interface() || !Options.FlatPlacementGrid || Map.ZoneCell == CELL_NONE || !Map.In_Radar(Map.ZoneCell)) {
		return(-1);
	}
	return(Map[Map.ZoneCell].Height);
}


/// <summary>
/// The height level a placement square on the cell is drawn at.
/// </summary>
int Tactical::Placement_Mark_Level(Cell const & cell) const
{
	int const flat_level = Placement_Flat_Level();
	return(flat_level >= 0 ? flat_level : Map[cell].Height);
}


/// <summary>
/// Draws the placement cursor for the object waiting to be built.
/// This routine is used while a pending object is being positioned under the mouse. Every
/// cell of its footprint is marked to show whether it will accept the object, and a wall,
/// fence or firestorm post also previews the run it would connect into.
/// </summary>
/// <param name="drawtrans">Should the placement cursor be drawn translucent?</param>
void Tactical::Draw_Placement(bool drawtrans)
{
	Cell start = Cell(0, 0);

	if (Map.PendingObject == NULL) {
		return;
	}

	// The pointer is in screen pixels, so it is tested against the view's screen rectangle, not the zoomed map rectangle.
	Point2D mouse = MouseCursor->Get_Mouse_Point();
	if (!ScreenTacticalRect.Is_Point_Within(mouse)) {
		return;
	}

	/*
	 * Work out the footprint to mark. A gate reaches a cell further out on every side
	 * than the cells it actually occupies, so that the player can see what it will join.
	 */
	Cell dims;
	if (Map.PendingObject->Fetch_RTTI() == RTTI_BUILDINGTYPE && ((BuildingTypeClass *)Map.PendingObject)->IsGate) {
		dims = Cell(3, 3);
		start = Cell(-1, -1);
	} else {
		dims = Map.Get_Occupy_Dimensions(Map.CursorSize);
	}

	/*
	 * Mark every cell of the footprint, remembering whether they all accepted the object.
	 */
	int const flat_level = Placement_Flat_Level();
	bool all_valid = true;
	for (int cx = start.X; cx < dims.X; cx++) {
		for (int cy = start.Y; cy < dims.Y; cy++) {
			Cell cell = Cell(cx, cy) + Map.ZoneCell + Map.ZoneOffset;
			Coord coord = Coord_Whole(Coord(cell));
			Point2D pixel;
			Coord_To_Pixel(coord, pixel);
			pixel.X = ISO_TILE_PIXEL_W / -2 + pixel.X;
			if (Map.In_Radar(cell)) {
				CellClass * cellptr = &Map[cell];
				all_valid = cellptr->Draw_Placement_Cursor(pixel, TacticalRect, drawtrans, flat_level) && all_valid;
			}
		}
	}

	RTTIType rtti = Map.PendingObject->Fetch_RTTI();
	if (drawtrans) {
		Draw_Placement_Preview();
	}

	/*
	 * The map editor moves the real object under the cursor and draws it there, so that
	 * the designer sees the artwork rather than just the cursor.
	 */
	if (Debug_Map && Map.PendingObjectPtr != NULL) {
		Coord coord = Coord(start + Map.ZoneCell + Map.ZoneOffset, 0);
		if (rtti == RTTI_BUILDINGTYPE) {
			coord = Coord_Whole(coord);
		}
		coord.Z = Map.Get_Height_GL(coord);
		Map.PendingObjectPtr->Set_Coord(coord);
		Point2D pixel;
		Coord_To_Pixel(coord, pixel);
		if (rtti != RTTI_ISOTILETYPE) {
			Map.PendingObjectPtr->Editor_Draw_It(pixel, TacticalRect);
		}
	}

	/*
	 * A wall, a fence or a firestorm post joins up with its neighbours, so the run it
	 * would connect into is previewed as well. Only do so where the object could
	 * actually be placed.
	 */
	if (all_valid && Map.PendingObjectPtr != NULL && Map.PendingObjectPtr->Fetch_RTTI() == RTTI_BUILDING) {
		BuildingClass * bptr = (BuildingClass *)Map.PendingObjectPtr;
		if (bptr->Class->IsLaserFencePost) {
			Draw_Fence_Placement(drawtrans, Cell(start.X, start.Y) + Map.ZoneCell + Map.ZoneOffset);
		} else if (bptr->Class->IsFirestormWall) {
			Draw_Firestorm_Wall_Placement(drawtrans, Cell(start.X, start.Y) + Map.ZoneCell + Map.ZoneOffset);
		} else if (bptr->Class->ToOverlay != NULL && bptr->Class->ToOverlay->IsWall) {
			Draw_Wall_Placement(drawtrans, Cell(start.X, start.Y) + Map.ZoneCell + Map.ZoneOffset);
		}
	}
}


/// <summary>
/// Fetches the horizontal radius, in pixels, of a range ring that spans a number of cells, as
/// Game::DrawRadialIndicator (0x456980) sizes it. The vertical radius is half of it.
/// </summary>
/// <param name="cells">The radius in cells.</param>
/// <returns>Returns with the radius in pixels.</returns>
int Tactical::Radial_Ring_Radius(double cells)
{
	return((int)(((double)cells + 0.5) / Sim_Sqrt(2.0) * 60.0));
}


/// <summary>
/// Draws the outline of a range ring centred on a world coordinate.
/// Nothing is drawn for a ring under one cell, or one that lies wholly outside the tactical view.
/// </summary>
/// <param name="center">The world coordinate at the centre of the ring.</param>
/// <param name="cells">The radius of the ring, in cells.</param>
/// <param name="color">The colour of the outline.</param>
void Tactical::Draw_Range_Ring(Coord const & center, double cells, RGBClass const & color)
{
	if (cells < 1) {
		return;
	}
	Draw_Range_Ring_Pixels(center, Radial_Ring_Radius(cells), color);
}


/// <summary>
/// Draws a range ring of a horizontal radius in pixels, two pixels thick, as
/// Game::DrawRadialIndicator (0x456980) draws it. Nothing is drawn for a radius under one
/// pixel, or a ring that lies wholly outside the tactical view.
/// </summary>
/// <param name="center">The world coordinate at the centre of the ring.</param>
/// <param name="radius">The horizontal radius in pixels; the vertical radius is half of it.</param>
/// <param name="color">The colour of the outline.</param>
void Tactical::Draw_Range_Ring_Pixels(Coord const & center, int radius, RGBClass const & color)
{
	if (radius < 1) {
		return;
	}

	Point2D point;
	Coord_To_Pixel(center, point);
	point += TacticalRect.TopLeft;

	Rect bounds = Rect(Point2D(point.X - radius, point.Y - radius / 2), 2 * radius, radius);
	if (Intersect(bounds, TacticalRect).Is_Valid()) {
		unsigned const pixel = DSurface::Build_Hicolor_Pixel(color.Get_Red(), color.Get_Green(), color.Get_Blue());
		LogicalSurface->Draw_Ellipse(point, radius, radius / 2, TacticalRect, pixel);
		LogicalSurface->Draw_Ellipse(point, radius - 1, radius / 2 - 1, TacticalRect, pixel);
	}
}


/// <summary>
/// Draws the range ring of the structure being placed, and the rings of the player's nearest
/// structures of the same type.
/// Nothing is drawn unless unit action lines are on. A nearby structure gets a ring only when it
/// lies within twice the range of the cursor cell, and only the nearest ones of that distance do.
/// </summary>
void Tactical::Draw_Placement_Range(void)
{
	if (!TechnoClass::ActionLines || Map.PendingObject == NULL || Map.PendingObject->Fetch_RTTI() != RTTI_BUILDINGTYPE) {
		return;
	}

	// The pointer is in screen pixels, so it is tested against the view's screen rectangle, not the zoomed map rectangle.
	Point2D mouse = MouseCursor->Get_Mouse_Point();
	if (!ScreenTacticalRect.Is_Point_Within(mouse) || !Map.In_Radar(Map.ZoneCell)) {
		return;
	}

	BuildingTypeClass const * type = (BuildingTypeClass const *)Map.PendingObject;
	Draw_Enhancer_Ranges(*type);
	double const range = type->Radial_Indicator_Range();
	if (range < 1) {
		return;
	}

	Draw_Range_Ring(Map[Map.ZoneCell].Center_Coord(), range, House_Display_RGB(PlayerPtr));

	Cell cursor = Map.ZoneCell;
	auto is_same_type = [&](BuildingClass * building) {
		return building->House == PlayerPtr && building->Class == type && !building->IsInLimbo && building->IsActive;
	};
	auto distance_to = [&](BuildingClass * building) {
		Cell cell = Cell(building->Center_Coord());
		int dx = cell.X - cursor.X;
		int dy = cell.Y - cursor.Y;
		return((int)Sim_Sqrt((double)(dx * dx + dy * dy)));
	};

	int nearest = -1;
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass * building = Buildings[index];
		if (is_same_type(building)) {
			int distance = distance_to(building);
			if (distance <= 2 * range && (nearest < 0 || distance < nearest)) {
				nearest = distance;
			}
		}
	}
	if (nearest < 0) {
		return;
	}

	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass * building = Buildings[index];
		if (is_same_type(building) && distance_to(building) == nearest && building->IsOn && building->House->Is_Player_Control()) {
			Draw_Range_Ring(building->Center_Coord(), range, House_Display_RGB(building->House));
		}
	}
}


/// <summary>
/// Draws the target radius of the super weapon being aimed, centred on the cell under the pointer.
/// Nothing is drawn unless unit action lines are on, a super weapon is aimed, and the pointer is over
/// the tactical view. A weapon with LineMultiplier of at least one gets a ring for each step of
/// 1/LineMultiplier cell up to its radius, each ring at its whole-cell radius (DrawUnitAndSuperRadialIndicators, 0x6DBE20).
/// </summary>
void Tactical::Draw_Super_Range(void)
{
	if (!TechnoClass::ActionLines || Map.IsTargettingMode == SUPER_NONE) {
		return;
	}

	Point2D mouse = MouseCursor->Get_Mouse_Point();
	if (!ScreenTacticalRect.Is_Point_Within(mouse)) {
		return;
	}

	SuperWeaponTypeClass const * type = SuperWeaponTypes[Map.IsTargettingMode];
	Draw_Designator_Ranges(*type);
	if (type->Range <= 0.0f) {
		return;
	}

	// Pixel_To_Cell takes a map pixel, so the screen pointer goes through the zoom first, as a click does (ScrollClass::Resolve_Point).
	Point2D const view = TacticalRect.Top_Left() + Screen_To_View_Point(mouse);
	Cell cell = Pixel_To_Cell(view);
	if (!Map.In_Radar(cell)) {
		return;
	}

	RGBClass const color = House_Display_RGB(PlayerPtr);
	Coord const center = Map[cell].Center_Coord();
	if (type->LineMultiplier < 1) {
		Draw_Range_Ring(center, (int)type->Range, color);
		return;
	}

	int const steps = (int)(type->LineMultiplier * type->Range);
	int last = -1;
	for (int step = 0; step <= steps; step++) {
		int const radius = (int)((float)step / (float)type->LineMultiplier);
		if (radius != last) {
			Draw_Range_Ring(center, radius, color);
			last = radius;
		}
	}
}


/// <summary>
/// Lays the placement preview shape over the count cells next to cell in the facing direction.
/// </summary>
void Tactical::Draw_Placement_Run(bool drawtrans, Cell cell, FacingType facing, int count)
{
	int flags = drawtrans ? (SHAPE_ZERO_ALPHA | SHAPE_WIN_REL | SHAPE_CENTER | SHAPE_TRANSLUCENT75)
						  : (SHAPE_NONZERO_ALPHA | SHAPE_WIN_REL | SHAPE_CENTER | SHAPE_TRANSLUCENT75);
	Cell drawcell = Adjacent_Cell(cell, facing);
	for (int i = count; i > 0; i--) {
		int yoff = -1 - LEVEL_PIXEL_H_1 * Placement_Mark_Level(drawcell);
		int zoff = -2 - LEVEL_PIXEL_H_1 * Placement_Mark_Level(drawcell);
		Coord coord = Coord_Whole(Coord(drawcell));
		Point2D pixel;
		Coord_To_Pixel(coord, pixel);
		Point2D point;
		point.X = ISO_TILE_PIXEL_W / -2 + pixel.X + ISO_TILE_PIXEL_W / 2;
		point.Y = pixel.Y + yoff;
		Draw_Shape(*LogicalSurface, *NormalDrawer, (ShapeSet const *)DisplayClass::PlacementShapes, 0, point, TacticalRect, (ShapeFlags_Type)flags, 0, zoff);
		drawcell = Adjacent_Cell(drawcell, facing);
	}
}


/// <summary>
/// Draws the placement preview for a laser-fence connecting from the pending fence to any
/// player-owned laser fence posts in the four cardinal directions, up to the fence's range.
/// </summary>
/// <param name="drawtrans">Draw the preview translucent (valid) or opaque (invalid)?</param>
/// <param name="cell">The cell the fence is being placed on.</param>
void Tactical::Draw_Fence_Placement(bool drawtrans, Cell cell)
{
	for (int index = 0; index < FACING_COUNT; index += FACING_COUNT / 4) {
		Cell scan = cell;
		int count = 0;
		int range = ((BuildingClass *)Map.PendingObjectPtr)->Class->ThreatRange >> 8;
		if (range <= 0) {
			continue;
		}

		/*
		 * Walk outward until a building is met, or the run is broken by terrain, a
		 * ramp, impassable ground, or the limit of the fence's reach.
		 */
		FacingType facing = (FacingType)index;
		BuildingClass * building = NULL;
		bool found = false;
		while (true) {
			scan = Adjacent_Cell(scan, facing);
			building = Map[scan].Cell_Building();
			if (building != NULL) {
				found = true;
				break;
			}
			CellClass * cellptr = &Map[scan];
			if (cellptr->Cell_Terrain(false) != NULL && Buildable_Terrain(*cellptr) == NULL) {
				break;
			}
			if (cellptr->Ramp > 0) {
				break;
			}
			if (cellptr->Passability != 0) {
				break;
			}
			if (++count >= range) {
				break;
			}
		}

		/*
		 * Lay the preview shape over every cell of the run that was walked.
		 */
		if (found && building->Class->IsLaserFencePost && building->House->Is_Player_Control() && count > 0) {
			Draw_Placement_Run(drawtrans, cell, facing, count);
		}
	}
}


/// <summary>
/// Draws the placement preview for a firestorm wall connecting from the pending wall to any
/// player-owned firestorm wall in the four cardinal directions, up to the wall's range.
/// </summary>
/// <param name="drawtrans">Draw the preview translucent (valid) or opaque (invalid)?</param>
/// <param name="cell">The cell the wall is being placed on.</param>
void Tactical::Draw_Firestorm_Wall_Placement(bool drawtrans, Cell cell)
{
	for (int index = 0; index < FACING_COUNT; index += FACING_COUNT / 4) {
		Cell scan = cell;
		int count = 0;
		BuildingTypeClass * cls = ((BuildingClass *)Map.PendingObjectPtr)->Class;
		int range = cls->ThreatRange >> 8;
		if (range <= 0) {
			continue;
		}

		/*
		 * Walk outward until a matching wall is met, or the run is broken by a cell
		 * that could not be built on, or the limit of the wall's reach.
		 */
		FacingType facing = (FacingType)index;
		bool found = false;
		while (true) {
			scan = Adjacent_Cell(scan, facing);
			BuildingClass * building = Map[scan].Cell_Building();
			if (building != NULL && building->Class->IsFirestormWall && building->House->Is_Player_Control()) {
				found = true;
				break;
			}
			if (Map[scan].Is_Clear_To_Build(cls->Speed, cls, PlayerPtr)) {
				if (++count < range) {
					continue;
				}
			}
			break;
		}

		/*
		 * Lay the preview shape over every cell of the run that was walked.
		 */
		if (found && count > 0) {
			Draw_Placement_Run(drawtrans, cell, facing, count);
		}
	}
}

/// <summary>
/// Draws the placement preview for a wall connecting from the pending wall to any player-owned
/// matching wall overlay in the four cardinal directions, up to the wall's range.
/// </summary>
/// <param name="drawtrans">Draw the preview translucent (valid) or opaque (invalid)?</param>
/// <param name="cell">The cell the wall is being placed on.</param>
void Tactical::Draw_Wall_Placement(bool drawtrans, Cell cell)
{
	OverlayTypeClass const * to_overlay = ((BuildingClass *)Map.PendingObjectPtr)->Class->ToOverlay;
	if (to_overlay == NULL) {
		return;
	}

	for (int index = 0; index < FACING_COUNT; index += FACING_COUNT / 4) {
		Cell scan = cell;
		int count = 0;
		BuildingTypeClass * cls = ((BuildingClass *)Map.PendingObjectPtr)->Class;
		int range = cls->ThreatRange >> 8;
		if (range <= 0) {
			continue;
		}

		/*
		 * Walk outward until a matching wall overlay is met, or the run is broken by a
		 * cell that could not be built on, or the limit of the wall's reach.
		 */
		FacingType facing = (FacingType)index;
		bool found = false;
		while (true) {
			scan = Adjacent_Cell(scan, facing);
			CellClass * cellptr = &Map[scan];
			if (cellptr->Overlay != OVERLAY_NONE && to_overlay->HeapID == cellptr->Overlay && PlayerPtr->HeapID == Map[scan].Owner) {
				found = true;
				break;
			}
			if (Map[scan].Is_Clear_To_Build(cls->Speed, cls, PlayerPtr)) {
				if (++count < range) {
					continue;
				}
			}
			break;
		}

		/*
		 * Lay the preview shape over every cell of the run that was walked.
		 */
		if (found && count > 0) {
			Draw_Placement_Run(drawtrans, cell, facing, count);
		}
	}
}


/// <summary>
/// Copies the cached terrain surface onto the logical surface.
/// This routine is used by the render passes to lay down the terrain that was drawn into the
/// tile cache, before the dynamic objects are composited over the top of it.
/// </summary>
/// <returns>bool; Was the terrain copied across?</returns>
bool Tactical::Blit_Tiles(void)
{
	return(LogicalSurface->Blit_From(TacticalRect, *TileSurface, TacticalRect));
}


/// <summary>
/// Where the corner of the last drawn picture lies in the view as it is now, in pixels from the view's corner.
/// </summary>
Point2D Tactical::Drawn_Picture_Offset(void) const
{
	return(Point2D(LastTacPixelX - TacPixelX, LastTacPixelY - TacPixelY));
}


// Whether a zoom change left part of the view undrawn, and the part, in pixels from the view's corner, that the layers
// hold drawn (invalid when none). The rest is drawn as a glide shows it (Register_Undrawn_Edges).
static bool _EdgesUndrawn = false;
static Rect _DrawnPart;


/// <summary>
/// The part of the last drawn picture that the layers hold drawn, in pixels from the corner of the view it was drawn
/// for, which was width by height pixels.
/// </summary>
Rect Tactical::Drawn_Picture_Part(int width, int height) const
{
	return(_EdgesUndrawn ? _DrawnPart : Rect(0, 0, width, height));
}


/// <summary>
/// Registers the parts of the view that a zoom change left undrawn as dirty, as far as the next draw needs them: what
/// the presenter shows during a glide, with a margin for draws that read the pixels around the ones they change, or all of them
/// once the glide has ended, at a full redraw, a scroll or a deferred light fade.
/// </summary>
void Tactical::Register_Undrawn_Edges(bool fullredraw)
{
	if (!_EdgesUndrawn) {
		return;
	}
	// A sonic wave reads pixels a few map pixels from the ones it changes; the margin leaves room for that.
	int const MARGIN = 64;
	Rect const view(0, 0, TacticalDimensions.Width, TacticalDimensions.Height);
	Rect wanted = view;
	bool const panned = TacPixelX != LastTacPixelX || TacPixelY != LastTacPixelY;
	if (!fullredraw && !panned && Map_Layers_Keepable()) {
		Rect const shown = Shown_Map_Rect() - TacticalRect.Top_Left();
		Rect const needed(shown.X - MARGIN, shown.Y - MARGIN, shown.Width + 2 * MARGIN, shown.Height + 2 * MARGIN);
		wanted = Intersect(view, Union(_DrawnPart, Intersect(view, needed)));
	}
	if (!fullredraw) {
		For_Each_Rect_Outside(wanted, _DrawnPart, [this](Rect const & strip) {
			Add_Dirty_Area(strip, true);
		});
	}
	_DrawnPart = wanted;
	_EdgesUndrawn = wanted != view;
}


/// <summary>
/// Takes the layers as holding the last drawn picture moved to Drawn_Picture_Offset, as a zoom change copies it into
/// new layers, with only the kept part of the view still valid. The next passes draw what the pending dirty areas
/// cover, without a scroll, and the rest of the view as Register_Undrawn_Edges asks for it.
/// </summary>
/// <param name="kept">The part of the view the layers still hold, in pixels from the view's corner.</param>
void Tactical::Picture_Moved_To_View(Rect const & kept)
{
	Point2D const offset = Drawn_Picture_Offset();
	for (int index = 0; index < DirtyAreas.Count(); index++) {
		DirtyAreas[index].Area += offset;
	}
	LastTacPixelX = TacPixelX;
	LastTacPixelY = TacPixelY;
	_KeptGround.Clear();

	Rect const view(0, 0, TacticalDimensions.Width, TacticalDimensions.Height);
	_DrawnPart = Intersect(view, kept);
	_EdgesUndrawn = _DrawnPart != view;
}


/// <summary>
/// Sets the dimensions of the tactical view.
/// This routine is called whenever the screen layout changes -- the sidebar sliding out, for
/// example. The tactical position is reapplied so that the new dimensions cannot leave the
/// view sitting off the edge of the map.
/// </summary>
/// <param name="dimensions">The new rectangle the tactical view occupies.</param>
void Tactical::Set_View_Dimensions(Rect const & dimensions)
{
	TacticalDimensions = dimensions;

	/*
	**	Adjust the tactical cell if it is now in an invalid position
	**	because of the changed dimensions.
	*/
	Set_Tactical_Position(DesiredTacticalCoord);
}


/// <summary>
/// Sets the position of the tactical view.
/// The position is first kept on the map, then the list of visible cells is brought up to
/// date and the view is flagged for a redraw.
/// </summary>
/// <param name="point">The desired view position, in absolute pixels.</param>
void Tactical::Set_Tactical_Position(Point2D const & point)
{
	Point2D clamped = Clamp_Pixel_To_Tactical(point);
	TacticalCoord = clamped;
	DesiredTacticalCoord = clamped;
	Update_Visible_Cells();
	IsToRedraw = true;
}


/// <summary>
/// Sets the tactical view position from a world coordinate.
/// This routine converts the coordinate into an absolute pixel position and hands it to the
/// pixel form, so the view is clamped and refreshed in the usual way.
/// </summary>
/// <param name="coord">The world coordinate to move the view to.</param>
void Tactical::Set_Tactical_Position(Coord const & coord)
{
	Point2D pixel = Coord_To_Pixel_Absolute(coord);

	pixel -= Point2D(TacPixelX, TacPixelY);
	pixel += Point2D(TacPixelX, TacPixelY);

	Set_Tactical_Position(pixel);
}


/// <summary>
/// Fetches the current position of the tactical view.
/// </summary>
/// <returns>Returns with the absolute pixel position the view is showing.</returns>
Point2D Tactical::Get_Tactical_Position(void)
{
	return(TacticalCoord);
}


/// <summary>
/// Fetches the tactical view position relative to the visible view.
/// </summary>
/// <returns>Returns with the view position with the tactical pixel origin removed.</returns>
Point2D Tactical::Get_Relative_Tactical_Position(void)
{
	Point2D tac_offset = Point2D(TacPixelX, TacPixelY);
	return(TacticalCoord - tac_offset);
}


/// <summary>
/// Rotates a rectangular world position onto the isometric screen axes.
/// This is the forward half of the tactical map's coordinate pipeline. No scaling and no view
/// offset are applied, so the result comes back in whatever units it was given.
/// </summary>
void Tactical::Rectangular_To_Isometric(int xin, int yin, int & xout, int & yout)
{
	xout = xin * ISO_TILE_PIXEL_W / 2;
	yout = xin * ISO_TILE_PIXEL_H / 2;
	xout += yin * ISO_TILE_PIXEL_W / -2;
	yout += yin * ISO_TILE_PIXEL_H / 2;
}


/*
 * Inverse of Rectangular_To_Isometric: given (xin,yin) in screen-pixel units, outputs
 * world-space rectangular coordinates, biased by -/+65536.
 */

/// <summary>
/// Converts an isometric screen position back onto the rectangular world axes.
/// This is the reverse of Rectangular_To_Isometric and is the integer counterpart of the
/// matrix-based Pixel_To_Lepton.
/// </summary>
void Tactical::Isometric_To_Rectangular(int xin, int yin, int & xout, int & yout)
{
	xout = ((ISO_TILE_PIXEL_W / 2) * yin + (ISO_TILE_PIXEL_H / 2) * xin) / (ISO_TILE_PIXEL_W * ISO_TILE_PIXEL_H / 2) - 65536;
	yout = ((ISO_TILE_PIXEL_W / 2) * yin - (ISO_TILE_PIXEL_H / 2) * xin) / (ISO_TILE_PIXEL_W * ISO_TILE_PIXEL_H / 2) + 65536;
}


/// <summary>
/// Converts an isometric position into rectangular world coordinates.
/// This routine works the same way as Isometric_To_Rectangular, except that the incoming
/// position is scaled up from cells to leptons before the conversion is applied.
/// </summary>
void Tactical::Cell_To_Rectangular(int xin, int yin, int & xout, int & yout)
{
	int xsh = xin << 8;
	int ysh = yin << 8;
	int y = ((ISO_TILE_PIXEL_W / 2) * ysh - (ISO_TILE_PIXEL_H / 2) * xsh) / 576 + 65536;
	int x = ((ISO_TILE_PIXEL_W / 2) * ysh + (ISO_TILE_PIXEL_H / 2) * xsh) / 576 - 65536;
	xout = x;
	yout = y;
}


/// <summary>
/// Converts a rectangular world position into isometric coordinates measured in cells.
/// This routine rotates onto the isometric axes the way Rectangular_To_Isometric does, then
/// reduces the result from leptons to cells and shifts it clear of the map origin.
/// </summary>
void Tactical::Lepton_To_Map_Pixel(int xin, int yin, int & xout, int & yout)
{
	Rectangular_To_Isometric(xin, yin, xout, yout);

	xout = xout / CELL_LEPTON_W;
	yout = yout / CELL_LEPTON_H;

	xout += (ISO_TILE_PIXEL_W / 2) * MAP_CELL_H;
}


/// <summary>
/// Converts a screen position into rectangular world coordinates about the map center.
/// This routine performs the plain inverse conversion and then removes the map-center bias
/// that conversion carries, leaving coordinates measured from the middle of the map.
/// </summary>
void Tactical::Cell_To_Rectangular_Centered(int xin, int yin, int & xout, int & yout)
{
	static int xoff = -1;
	static int yoff = -1;

	int x, y;
	Cell_To_Rectangular(xin, yin, x, y);

	if (xoff == -1 && yoff == -1) {
		xoff = -65536;
		yoff = 65536;
	}

	x -= xoff;
	y -= yoff;

	xout = x;
	yout = y;
}


/// <summary>
/// Resolves a world Coord to the map cell whose rendered footprint contains it, accounting for
/// terrain height (and bridges). Walks back along the isometric axis from a point below the cell,
/// comparing height-adjusted projections, until one lands on or before the source cell. This is
/// the height-aware coord->cell used for picking; it is not the trivial Coord::As_Cell.
/// </summary>
/// <param name="coord">World coordinate in leptons.</param>
/// <returns>The cell visually under the coord; the source cell if none is found.</returns>
Cell Tactical::Coord_To_Cell(Coord const & coord)
{
	Cell cell = coord;
	Coord center = cell.As_Coord();

	bool isbridge = Map[cell].IsBridgeSurface;
	int baseheight = Map[cell].Height;

	Coord scan = center;
	scan.X += CELL_LEPTON_W * 6;
	scan.Y += CELL_LEPTON_H * 6;
	scan.Z = 0;

	Cell scancell = cell;
	while (true) {
		scan -= Coord(8, 8, 0);
		scancell = scan;

		CellClass *cellptr = &Map[scancell];
		int heightdiff = cellptr->Height - baseheight;
		if (isbridge) {
			heightdiff += BRIDGE_CELL_HEIGHT * cellptr->IsUnderBridge;
		}

		Cell projected = Coord(scan - Coord(heightdiff * (CELL_LEPTON_H / 2), heightdiff * (CELL_LEPTON_H / 2)));
		if (projected.X <= cell.X && projected.Y <= cell.Y) {
			return(scancell);
		}
		if (scancell == cell) {
			return(cell);
		}
	}
}


/// <summary>
/// Converts a screen pixel to the map cell the player perceives under it, accounting for terrain
/// height and bridges. Projects the pixel back to a base cell, then walks down the iso axis until
/// a cell's height-adjusted footprint reaches the pixel; bridge cells nudge the result to the
/// adjacent cell that the bridge surface visually belongs to.
/// </summary>
/// <param name="pixel">Screen pixel (relative to the tactical view).</param>
/// <returns>The apparent cell under the pixel.</returns>
Cell Tactical::Pixel_To_Cell(Point2D const & pixel)
{
	Point2D lepton = Pixel_To_Lepton(Point2D(TacPixelX + pixel.X - TacticalRect.X, pixel.Y + TacPixelY - TacticalRect.Y));

	Coord frac = Coord_Fraction(Coord(lepton.X, lepton.Y, 0));
	Cell fallback(lepton.X / CELL_LEPTON, lepton.Y / CELL_LEPTON);

	int count = 0;

	/*
	 * This result is never used.
	 */
	Point2D abspixel = Coord_To_Pixel_Absolute(frac);

	int y = pixel.Y - TacticalRect.Y;
	int x = pixel.X - TacticalRect.X;

	int span = 12 * (ISO_TILE_PIXEL_H / 2);
	int scany = span + y;

	while (count < span) {
		abspixel.X = x + TacPixelX;
		abspixel.Y = scany + TacPixelY;

		Point2D scanlepton = Pixel_To_Lepton(abspixel);
		Cell cell(scanlepton.X / CELL_LEPTON, scanlepton.Y / CELL_LEPTON);

		CellClass * cellptr = &Map[cell];
		int celly = scany - cellptr->Height * (ISO_TILE_PIXEL_H / 2);

		if (cellptr->IsUnderBridge) {
			CellClass & east = cellptr->Adjacent_Cell(FACING_E);
			CellClass & south = cellptr->Adjacent_Cell(FACING_S);

			bool bridge1 = cellptr->IsBridgeEastWest && !cellptr->Adjacent_Cell(FACING_N).IsUnderBridge;
			bool bridge2 = !cellptr->IsBridgeEastWest && !cellptr->Adjacent_Cell(FACING_W).IsUnderBridge;
			bool bridge3 = cellptr->IsBridgeEastWest && !south.IsUnderBridge;
			bool bridge4 = !cellptr->IsBridgeEastWest && !east.IsUnderBridge;
			bool bridge5 = cellptr->IsBridgeEastWest && abs(cellptr->Height - east.Height) <= 1 && !east.IsUnderBridge;
			bool bridge6 = !cellptr->IsBridgeEastWest && abs(cellptr->Height - south.Height) <= 1 && !south.IsUnderBridge;

			Coord topcoord = Coord_Whole(Coord(cellptr->CellID, 0));
			Point2D top;
			Coord_To_Pixel(topcoord, top);
			int topy = ISO_TILE_PIXEL_H * cellptr->Height / -2 + top.Y;

			if (topy <= y) {
				if (bridge3 || bridge6) {
					return(Cell(cell.X, cell.Y + 1));
				}
				if (bridge4 || bridge5) {
					return(Cell(cell.X + 1, cell.Y));
				}
			}

			if (bridge1 || bridge2) {
				int dx = x - top.X;
				int dy = y - topy;
				if ((bridge1 && dy - dx / 2 > ISO_TILE_PIXEL_H / 2) ||
					(bridge2 && dx / 2 + dy > ISO_TILE_PIXEL_H / 2)) {
					celly -= (cellptr->IsUnderBridge ? BRIDGE_CELL_HEIGHT * (ISO_TILE_PIXEL_H / 2) : 0);
				}
			} else {
				celly -= (cellptr->IsUnderBridge ? BRIDGE_CELL_HEIGHT * (ISO_TILE_PIXEL_H / 2) : 0);
			}
		}

		if (celly <= y) {
			return(cell);
		}

		scany--;
		count++;
	}

	return(fallback);
}


/// <summary>
/// Fetches the ground height at the given world coordinate.
/// The height is asked of the cell the coordinate falls in, so any ramp or bridge at that
/// spot is taken into account.
/// </summary>
/// <returns>Returns with the height of the ground beneath the coordinate.</returns>
int Tactical::Get_Cell_Height(Coord const & coord)
{
	CellClass *cellptr = &Map[coord];
	return(cellptr->Get_Height(coord));
}


/// <summary>
/// Fetches the ramp type of the cell the coordinate falls in.
/// </summary>
/// <returns>Returns with the ramp index of the cell.</returns>
int Tactical::Get_Cell_Ramp(Coord const & coord)
{
	return(Map[coord].Ramp);
}


/// <summary>
/// Adds a shadow control to the tactical map.
/// The control supplied is copied onto the heap, so the caller's object does not have to
/// outlive the call.
/// </summary>
/// <param name="control">The shadow control to copy and add.</param>
void Tactical::Add_Shadow_Control(ShadowControlClass control)
{
	ShadowControlClass *ctrl = new ShadowControlClass(control);
	ShadowControls.Add(ctrl);
}


/// <summary>
/// Finds the bridge deck cell that covers the given cell.
/// This routine is used when something sits underneath a bridge and the caller needs the deck
/// cell that owns the span above it. Both east-west and north-south bridges are considered.
/// </summary>
/// <param name="cell">The cell to find the covering bridge deck for.</param>
/// <returns>Returns with a pointer to the owning bridge deck cell. Otherwise, NULL is
/// returned.</returns>
CellClass * Tactical::Find_Bridge_Owner_Cell(Cell const & cell)
{
	CellClass * cellptr;
	Cell scan;
	int i;

	/*
	 * Scan south along the two columns an east-west span could reach this cell from.
	 */
	scan = cell + Cell(2, 0);
	for (i = 0; i < 5; ++i) {
		cellptr = &Map[scan];
		if (cellptr->IsBridgeDeck && cellptr->Overlay && cellptr->IsBridgeEastWest) {
			return(cellptr);
		}
		scan.Y++;
	}

	scan = cell + Cell(1, 0);
	for (i = 0; i < 5; ++i) {
		cellptr = &Map[scan];
		if (cellptr->IsBridgeDeck && cellptr->Overlay && cellptr->IsBridgeEastWest) {
			return(cellptr);
		}
		scan.Y++;
	}

	/*
	 * Then scan east along the two rows a north-south span could reach it from.
	 */
	scan = cell + Cell(0, 2);
	for (i = 0; i < 5; ++i) {
		cellptr = &Map[scan];
		if (cellptr->IsBridgeDeck && cellptr->Overlay && !cellptr->IsBridgeEastWest) {
			return(cellptr);
		}
		scan.X++;
	}

	scan = cell + Cell(0, 1);
	for (i = 0; i < 5; ++i) {
		cellptr = &Map[scan];
		if (cellptr->IsBridgeDeck && cellptr->Overlay && !cellptr->IsBridgeEastWest) {
			return(cellptr);
		}
		scan.X++;
	}

	return(NULL);
}


/// <summary>
/// Draws the cell overlays that fall within the given region of the view.
/// This routine is called by Render_Overlays for each part of the tactical view that needs
/// refreshing. The overlay graphics are laid down first and their cast shadows afterwards.
/// </summary>
/// <param name="area">The region of the tactical view to draw the overlays within.</param>
void Tactical::Draw_Overlays(Rect const & area)
{
	Coord lepton = Coord(Pixel_To_Lepton(Point2D(TacPixelX, TacPixelY) + area.Top_Left() - TacticalRect.Top_Left()), 0);
	Cell origin = lepton.As_Cell();

	int ycount = area.Height / (ISO_TILE_PIXEL_H / 2) + 20;
	int xcount = area.Width / ISO_TILE_PIXEL_W + 4;

	Rect cliprect = Intersect(TacticalRect, area);
	Cell base(origin.X - 2, origin.Y);

	/*
	 * The overlay graphics first...
	 */
	int ix, iy;
	for (iy = ycount - 1; iy >= 0; iy--) {
		Cell step(iy / 2, (iy + 1) / 2);
		Cell cell = base + step;

		for (ix = xcount; ix > 0; ix--) {
			if (Map.In_Radar(cell)) {
				CellClass * cellptr = &Map[cell];
				if (cellptr->Overlay != OVERLAY_NONE) {
					Rect render = cellptr->Overlay_Render_Rect();
					if (Intersect(cliprect, render).Is_Valid()) {
						Point2D pixel;
						Coord_To_Pixel(Coord_Whole(cell), pixel);
						pixel.X += ISO_TILE_PIXEL_W / -2;
						cellptr->Draw_Overlay(pixel, cliprect);
					}
				}
			}
			cell += Cell(1, -1);
		}
	}

	/*
	 * ...and the shadows they cast over the same band afterwards.
	 */
	for (iy = ycount - 1; iy >= 0; iy--) {
		Cell step(iy / 2, (iy + 1) / 2);
		Cell cell = base + step;

		for (ix = xcount; ix > 0; ix--) {
			if (Map.In_Radar(cell)) {
				CellClass * cellptr = &Map[cell];
				if (cellptr->Overlay != OVERLAY_NONE) {
					Rect shadow = cellptr->Overlay_Shadow_Render_Rect();
					if (Intersect(cliprect, shadow).Is_Valid()) {
						Point2D pixel;
						Coord_To_Pixel(Coord_Whole(cell), pixel);
						pixel.X += ISO_TILE_PIXEL_W / -2;
						cellptr->Draw_Overlay_Shadow(pixel, cliprect);
					}
				}
			}
			cell += Cell(1, -1);
		}
	}
}


// The shroud frame that covers a whole cell, as Draw_Shroud_And_Fog draws it for a cell with no mapped neighbour.
static int const FULL_SHROUD_FRAME = 15;


// Whether a cell just outside the map's cells borders the map only where the player has mapped nothing, so that it takes the
// full shroud: the shroud shapes of the map's edge cells stop a pixel short of the tiles there, which would leave a line of ground.
static bool Edge_Cell_Shrouded(Cell const & cell)
{
	bool borders = false;
	for (int dy = -1; dy <= 1; dy++) {
		for (int dx = -1; dx <= 1; dx++) {
			Cell const next = cell + Cell(dx, dy);
			if ((dx != 0 || dy != 0) && Map.In_Radar(next)) {
				if (View_Has_Mapped(Map[next])) {
					return(false);
				}
				borders = true;
			}
		}
	}
	return(borders);
}


/// <summary>
/// Draws the shroud and fog for the iso tiles whose visual footprint falls within the given
/// clip rectangle. The rectangle origin is projected back into cell space to find the start
/// cell, then the resulting diagonal band of cells is scanned and each cell that is in the
/// radar window and clips against the tactical rectangle has its shroud and fog drawn. Finishes
/// by drawing all alpha shapes within the clip rectangle.
/// </summary>
/// <param name="area">The region of the tactical view to draw the shroud and fog within.</param>
void Tactical::Draw_Shroud(Rect const & area)
{
	Coord lepton = Coord(Pixel_To_Lepton(Point2D(TacPixelX, TacPixelY) + area.Top_Left() - TacticalRect.Top_Left()), 0);
	Cell origin = lepton.As_Cell();

	int ycount = area.Height / (ISO_TILE_PIXEL_H / 2) + 17;
	int xcount = area.Width / ISO_TILE_PIXEL_W + 4;

	Cell base(origin.X - 2, origin.Y);

	for (int iy = 0; MainWindow != NULL && iy < ycount; iy++) {
		Cell cell = base + Cell(iy / 2, (iy + 1) / 2);
		for (int ix = xcount; ix > 0; ix--, cell += Cell(1, -1)) {
			bool const inside = Map.In_Radar(cell);
			if (!inside && !Edge_Cell_Shrouded(cell)) {
				continue;
			}
			Point2D pixel;
			Coord_To_Pixel(Coord_Whole(Coord(cell)), pixel);
			pixel.X += ISO_TILE_PIXEL_W / -2;

			Rect const cellrect(pixel.X, TacticalRect.Y + pixel.Y, ISO_TILE_PIXEL_W, ISO_TILE_PIXEL_H);
			Rect const drawrect = Intersect(TacticalRect, Intersect(cellrect, area));
			if (!drawrect.Is_Valid()) {
				continue;
			}
			if (inside) {
				Map[cell].Draw_Shroud_And_Fog(pixel + TacticalRect.Top_Left(), drawrect);
			} else {
				CellClass::Draw_Shroud_Or_Fog_Shape(pixel + TacticalRect.Top_Left(), drawrect, FULL_SHROUD_FRAME);
			}
		}
	}

	AlphaShapeClass::Draw_All(area);
}


// How far above its cell's place at level 0 a tile is drawn at most: the highest ground we found in a map, 14 levels in Mental
// Omega's ETOTAL, with the tallest extra picture we found, 89 pixels.
static int const TILE_REACH = 14 * LEVEL_PIXEL_H + 90;


// How many rows of cells a rectangle this high can show tiles of, from the row that starts two above its top corner's cell.
// That row starts less than four rows above the rectangle. gamemd (0x6D7560) walks 17 rows more than the rectangle has, which
// leaves out high ground at the bottom of a scrolled strip.
static int Tile_Rows(int height)
{
	int const row = ISO_TILE_PIXEL_H / 2;
	return((height + TILE_REACH + row - 1) / row + 4);
}


/// <summary>
/// Draws the iso tiles whose visual footprint falls within the given pixel rectangle. The
/// rectangle origin is projected back into cell space to find the start cell, then the resulting
/// diagonal band of cells is scanned and each cell whose render rect clips against the area has
/// its tile drawn.
/// </summary>
/// <param name="area">The pixel rectangle to draw tiles within.</param>
/// <param name="cliprect">The clip rectangle passed to each cell's Draw_It.</param>
void Tactical::Draw_Tiles(Rect const & area, Rect const & cliprect)
{
	Coord lepton = Coord(Pixel_To_Lepton(Point2D(TacPixelX, TacPixelY) + area.Top_Left() - TacticalRect.Top_Left()), 0);
	Cell origin = lepton.As_Cell();
	Cell base(origin.X - 2, origin.Y);

	int const ycount = Tile_Rows(area.Height);
	int xcount = area.Width / ISO_TILE_PIXEL_W + 4;

	int ix, iy;
	for (iy = 0; iy < ycount; iy++) {
		Cell step(iy / 2, (iy + 1) / 2);
		Cell cell = base + step;

		for (ix = xcount; ix > 0; ix--) {
			if (Map.In_Radar(cell)) {
				CellClass * cellptr = &Map[cell];
				Rect render = cellptr->Cell_Render_Rect();
				Rect inter = Intersect(area, render);
				Coord coord = Coord_Whole(Coord(cell));
				Point2D pixel;
				Coord_To_Pixel(coord, pixel);
				pixel.X += ISO_TILE_PIXEL_W / -2;
				if (render.Is_Valid() && inter.Is_Valid()) {
					++TileCellsDrawn;
					cellptr->Draw_It(pixel, cliprect, 0);
				}
			}
			cell += Cell(1, -1);
		}
	}
}


void Tactical::Cells_Under(Rect const & area, std::vector<CellClass *> & cells)
{
	// Draw_Tiles starts two cells to the left and walks 17 rows past the rectangle for high ground. The margin
	// here is wider on every side, for a building whose picture reaches into the rectangle from outside it.
	int const MARGIN = 8;
	Coord lepton = Coord(Pixel_To_Lepton(Point2D(TacPixelX, TacPixelY) + area.Top_Left() - TacticalRect.Top_Left()), 0);
	Cell origin = lepton.As_Cell();
	Cell base(origin.X - 2 - 2 * MARGIN, origin.Y - MARGIN);

	int const ycount = area.Height / (ISO_TILE_PIXEL_H / 2) + 17 + 4 * MARGIN;
	int const xcount = area.Width / ISO_TILE_PIXEL_W + 4 + 2 * MARGIN;
	for (int iy = 0; iy < ycount; iy++) {
		Cell cell = base + Cell(iy / 2, (iy + 1) / 2);
		for (int ix = xcount; ix > 0; ix--) {
			if (Map.In_Radar(cell)) {
				cells.push_back(&Map[cell]);
			}
			cell += Cell(1, -1);
		}
	}
}


/// <summary>
/// Draws the cast shadows for the iso tiles whose visual footprint falls within the given
/// pixel rectangle. The rectangle is projected back into cell space (the start cell is
/// computed twice; the first result is unused), and the resulting diagonal band of cells is
/// scanned ascending so each cell's tile shadow caster is drawn into the clip rectangle.
/// </summary>
/// <param name="area">The pixel rectangle to draw shadows within.</param>
/// <param name="cliprect">The clip rectangle passed to each cell's shadow caster.</param>
void Tactical::Draw_Tile_Shadows(Rect const & area, Rect const & cliprect)
{
	Coord lepton = Coord(Pixel_To_Lepton(Point2D(TacPixelX, TacPixelY) + area.Top_Left() - TacticalRect.Top_Left()), 0);
	Cell origin = lepton.As_Cell();
	Cell base(origin.X - 2, origin.Y);

	lepton = Coord(Pixel_To_Lepton(Point2D(TacPixelX, TacPixelY) + area.Top_Left() - TacticalRect.Top_Left()), 0);
	origin = Map[lepton].CellID;
	base = Cell(origin.X - 2, origin.Y + 3);

	int ycount = area.Height / (ISO_TILE_PIXEL_H / 2) + 20;
	int xcount = area.Width / ISO_TILE_PIXEL_W + 7;

	int ix, iy;
	for (iy = 0; iy < ycount; iy++) {
		Cell step(iy / 2, (iy + 1) / 2);
		Cell cell = base + step;

		for (ix = xcount; ix > 0; ix--) {
			if (Map.In_Radar(cell)) {
				Coord coord = Coord_Whole(Coord(cell));
				Point2D pixel;
				Coord_To_Pixel(coord, pixel);
				pixel.X += ISO_TILE_PIXEL_W / -2;
				Map[cell].Draw_Shadow_Cast(pixel, cliprect);
			}
			cell += Cell(1, -1);
		}
	}
}


/// <summary>
/// Draws the iso tile of a cell along with any taller tiles that overhang it.
/// This routine is used to refresh a single dirty cell of the terrain. Artwork standing on
/// higher ground hangs down over the cells in front of it, so those tiles have to be redrawn
/// as well or the repaired cell punches a hole through the cliff face above it.
/// </summary>
/// <param name="cell">The cell whose tile needs refreshing.</param>
/// <param name="cliprect">Not referenced; the tiles clip to the tactical rectangle.</param>
void Tactical::Draw_Tiles(Cell const & cell, Rect const & cliprect)
{
	// The tiles below clip to the whole view, past the rectangle Note_Layer_Writes names for the cell, so each names its own.
	_NamingCellDraws = true;
	CellClass * basecell = &Map[cell];

	Coord coord = Coord_Whole(Coord(cell));
	Point2D screen = Coord_To_Pixel_Absolute(coord);
	if (basecell->Height < 2) {
		Point2D pixel = screen - Point2D(TacPixelX, TacPixelY);
		pixel.X -= ISO_TILE_PIXEL_W / 2;
		basecell->Draw_It(pixel, TacticalRect, 0);
	}

	int x = cell.X;
	int y = cell.Y;
	for (int level = 0; level < 24; level += 2) {
		for (int col = 0; col < 3; col++) {
			int cx = x + ((col + 1) >> 1);
			int cy = y - (col >> 1) + 1;
			if (Map.In_Radar(Cell(cx, cy))) {
				CellClass * cellptr = &Map[Cell(cx, cy)];
				bool draw = false;
				int height = cellptr->Height;
				bool overlap = false;

				if (col != 1) {
					if (height == level + 1) {
						draw = true;
						overlap = true;
					}
				} else if (height > level && height < level + 4) {
					draw = true;
					overlap = true;
				}

				if (cellptr->Elevation > 0 && !draw) {
					int diff = height - level - 1;
					if (col != 1) {
						if (diff < 0 && cellptr->Elevation + diff >= 0) {
							draw = true;
						} else {
							draw = overlap;
						}
					} else if (height - level > 0) {
						draw = overlap;
					} else {
						draw = true;
						if (cellptr->Elevation + height - level <= 0) {
							draw = overlap;
						}
					}
				}

				if (height == level) {
					if (!draw) {

						/*
						 * Same height and not already flagged for redraw: the tile only needs
						 * redrawing if its iso tile carries extra (overhanging) image data.
						 */
						int subtile = cellptr->SubTile;
						int ittype = cellptr->ITType;
						if (ittype == ISOTILE_NONE || ittype == ISOTILE_NONE_LEGACY) {
							continue;
						}
						IsometricTileTypeClass * type = IsometricTileTypes[ittype];
						if (type == NULL) {
							continue;
						}
						IsoTileSet const * set = (IsoTileSet const *)type->Get_Image_Data();
						if (set == NULL) {
							continue;
						}
						if (subtile >= set->Tile_Count() - 1) {
							subtile = set->Tile_Count() - 1;
						}
						IsoTileRecord const * record = set->Fetch_Record_Pointer_Unsafe(subtile);
						if (record == NULL || !record->IsHasExtraData) {
							continue;
						}
					}
				} else if (!draw) {
					continue;
				}

				Cell above(cx, cy);
				coord = Coord_Whole(Coord(above));
				Point2D pixel;
				Coord_To_Pixel(coord, pixel);
				pixel.X -= ISO_TILE_PIXEL_W / 2;
				Map[above].Draw_It(pixel, TacticalRect, 0);
			}
		}
		x++;
		y++;
	}
	_NamingCellDraws = false;
}


/// <summary>
/// Draws the shadows cast by the iso tiles over a region of the view.
/// This routine differs from its sibling only in clipping the casters against the same
/// region it scans instead of against a clip rectangle of its own.
/// </summary>
/// <param name="area">The area of the view to draw the tile shadows within.</param>
void Tactical::Draw_Tile_Shadows(int, Rect const & area)
{
	Coord lepton = Coord(Pixel_To_Lepton(Point2D(TacPixelX, TacPixelY) + area.Top_Left() - TacticalRect.Top_Left()), 0);
	if (lepton.Y < 0) {
		lepton.X -= lepton.Y;
		lepton.Y = 0;
	}
	if (lepton.X < 0) {
		lepton.Y -= lepton.X;
		lepton.X = 0;
	}

	Cell origin = Map[lepton].CellID;
	Cell base(origin.X - 2, origin.Y + 3);

	int xcount = area.Width / ISO_TILE_PIXEL_W + 7;
	int ycount = area.Height / (ISO_TILE_PIXEL_H / 2) + 20;

	int ix, iy;
	for (iy = 0; iy < ycount; iy++) {
		Cell step(iy / 2, (iy + 1) / 2);
		Cell cell = base + step;

		for (ix = xcount; ix > 0; ix--) {
			if (Map.In_Radar(cell)) {
				Point2D pixel;
				Coord_To_Pixel(Coord_Whole(cell), pixel);
				pixel.X += ISO_TILE_PIXEL_W / -2;
				Map[cell].Draw_Shadow_Cast(pixel, area);
			}
			cell += Cell(1, -1);
		}
	}
}


/// <summary>
/// Keeps a tactical view position from wandering off the map.
/// This routine is used by Set_Tactical_Position before the new view position is committed.
/// While the map editor is running the position is passed through untouched, so the view is
/// free to roam past the edge of the map.
/// </summary>
/// <param name="pixel">The desired view position, in absolute pixels.</param>
/// <returns>Returns with the clamped position, or the position as supplied if it was not
/// clamped.</returns>
Point2D Tactical::Clamp_Pixel_To_Tactical(Point2D const & pixel)
{
	Point2D clamped = pixel;
	if (Clamp_To_Tactical_Rect(clamped) && !Debug_Map) {
		return(clamped);
	} else {
		return(pixel);
	}
}


/// <summary>Scrolls the tactical map in the direction specified.
/// This routine moves the desired view position rather than the view itself; the tactical AI
/// commits the view to it on its next pass.</summary>
/// <param name="facing">The direction to scroll the view in.</param>
/// <param name="distance">The number of pixels to scroll by.</param>
void Tactical::Scroll_Map(FacingType facing, int distance)
{
	static Point2D _scroll[FACING_COUNT] = 	{
		Point2D(0, -1),
		Point2D(1, -1),
		Point2D(1, 0),
		Point2D(1, 1),
		Point2D(0, 1),
		Point2D(-1, 1),
		Point2D(-1, 0),
		Point2D(-1, -1)
	};

	int & old_x = TacticalCoord.X;
	int & old_y = TacticalCoord.Y;

	int new_x = old_x + distance * _scroll[facing].X;
	int new_y = old_y + distance * _scroll[facing].Y;

	if (old_x != new_x || old_y != new_y) {
		new_x = new_x - old_x;
		new_y = new_y - old_y;
		DesiredTacticalCoord.X += new_x;
		DesiredTacticalCoord.Y += new_y;
	}
}


/// <summary>
/// Returns the area of absolute pixels that the scroll limits keep a tactical view inside.
/// A view no wider or taller than the area fits on the local map. The view stops at the map's
/// edges in every layout, so the modern panel covers the top right of the map rather than
/// letting the view show past the edge.
/// </summary>
Rect Tactical_Visible_Map_Area(void)
{
	int const left = -(ISO_TILE_PIXEL_W >> 1) * (Map.PlayRect.Width - 2 * Map.LocalRect.X);
	int const top = (ISO_TILE_PIXEL_H >> 1) * (Map.PlayRect.Width + 2 * Map.LocalRect.Y - 5);
	int const width = ISO_TILE_PIXEL_W * Map.LocalRect.Width;
	int const height = ISO_TILE_PIXEL_H * (2 * Map.LocalRect.Height + 9) / 2;
	return(Rect(left, top, width, height));
}


/// <summary>
/// Works out the limits a tactical view position may take.
/// An axis whose playable area is smaller than the view comes back with its maximum below its
/// minimum.
/// </summary>
void Tactical::Tactical_Position_Limits(Point2D & minimum, Point2D & maximum)
{
	Rect const area = Tactical_Visible_Map_Area();

	minimum.X = area.X + TacticalRect.Width / 2;
	maximum.X = minimum.X + area.Width - TacticalRect.Width;

	minimum.Y = area.Y + TacticalRect.Height / 2;
	maximum.Y = minimum.Y + area.Height - TacticalRect.Height;
}


/// <summary>
/// Clamps a tactical view position to the limits of the map.
/// This routine is used by the scroll logic to keep the view from wandering off the edge of
/// the playable area. The position is adjusted in place.
/// </summary>
/// <param name="pixel">The tactical view position to clamp; adjusted in place.</param>
/// <returns>bool; Did the position have to be pulled back?</returns>
bool Tactical::Clamp_To_Tactical_Rect(Point2D & pixel)
{
	Point2D minimum;
	Point2D maximum;
	Tactical_Position_Limits(minimum, maximum);

	if (maximum.X < minimum.X) {
		minimum.X = maximum.X = (minimum.X + maximum.X) / 2;
	}

	if (maximum.Y < minimum.Y) {
		minimum.Y = maximum.Y = (minimum.Y + maximum.Y) / 2;
	}

	bool clamped = false;

	if (pixel.Y < minimum.Y) {
		clamped = true;
		pixel.Y = minimum.Y;
	} else if (pixel.Y > maximum.Y) {
		pixel.Y = maximum.Y;
		clamped = true;
	}

	if (pixel.X < minimum.X) {
		pixel.X = minimum.X;
		clamped = true;
	} else if (pixel.X > maximum.X) {
		pixel.X = maximum.X;
		clamped = true;
	}

	return(clamped);
}


/***********************************************************************************************
 * DisplayClass::Cell_Shadow   -- Determine what shadow icon to use for the cell.              *
 *                                                                                             *
 *    This routine will examine the specified cell and adjacent cells to                       *
 *    determine what shadow icon to use.                                                       *
 *                                                                                             *
 * INPUT:   cell     -- The cell to examine.                                                   *
 *                                                                                             *
 *          house    -- The house whose shroud or fog is examined.                             *
 *                                                                                             *
 * OUTPUT:  Returns with the shadow icon to use. -2= all black.                                *
 *                                                -1= map cell.                                *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   03/01/1994 JLB : Created.                                                                 *
 *   04/04/1994 JLB : Revamped for new shadow icon method.                                     *
 *   04/30/1994 JLB : Converted to member function.                                            *
 *=============================================================================================*/
int Tactical::Cell_Shadow(Cell const & cell, bool fog, HouseClass const * house)
{
	static char const _shadow[1 << FACING_COUNT]={
		-1,33, 2, 2,34,37, 2, 2,
		 4,26, 6, 6, 4,26, 6, 6,
		35,45,17,17,38,41,17,17,
		 4,26, 6, 6, 4,26, 6, 6,
		 8,21,10,10,27,31,10,10,
		12,23,14,14,12,23,14,14,
		 8,21,10,10,27,31,10,10,
		12,23,14,14,12,23,14,14,

		32,36,25,25,44,40,25,25,
		19,30,20,20,19,30,20,20,
		39,43,29,29,42,46,29,29,
		19,30,20,20,19,30,20,20,
		 8,21,10,10,27,31,10,10,
		12,23,14,14,12,23,14,14,
		 8,21,10,10,27,31,10,10,
		12,23,14,14,12,23,14,14,

		 1, 1, 3, 3,16,16, 3, 3,
		 5, 5, 7, 7, 5, 5, 7, 7,
		24,24,18,18,28,28,18,18,
		 5, 5, 7, 7, 5, 5, 7, 7,
		 9, 9,11,11,22,22,11,11,
		13,13,-2,-2,13,13,-2,-2,
		 9, 9,11,11,22,22,11,11,
		13,13,-2,-2,13,13,-2,-2,

		 1, 1, 3, 3,16,16, 3, 3,
		 5, 5, 7, 7, 5, 5, 7, 7,
		24,24,18,18,28,28,18,18,
		 5, 5, 7, 7, 5, 5, 7, 7,
		 9, 9,11,11,22,22,11,11,
		13,13,-2,-2,13,13,-2,-2,
		 9, 9,11,11,22,22,11,11,
		13,13,-2,-2,13,13,-2,-2
	};

	int index = 0, value = -1;

	CellClass const * cellptr = &Map[cell];

	if (fog) {
		/*
		**	Presume solid black if that is what is here already.
		*/
		if (!cellptr->IsFogVisible[house] && !cellptr->IsFogMapped[house]) value = -2;

		if (cellptr->IsFogMapped[house] /*&& !cellptr->IsFogVisible*/) {
			/*
			**	Build an index into the lookup table using all 8 surrounding cells.
			**	We're mapping a revealed cell and we only care about the existence
			**	of black cells.  Bit numbering starts at the upper-right corner and
			**	goes around the cell clockwise, so 0x80 = directly north.
			*/
			Cell c;
			c = cell + Cell(-1, -1);
			if (!Map[c].IsFogMapped[house]) index |= 0x40;
			c = cell + Cell(+0, -1);
			if (!Map[c].IsFogMapped[house]) index |= 0x80;
			c = cell + Cell(+1, -1);
			if (!Map[c].IsFogMapped[house]) index |= 0x01;
			c = cell + Cell(-1, +0);
			if (!Map[c].IsFogMapped[house]) index |= 0x20;
			c = cell + Cell(+1, +0);
			if (!Map[c].IsFogMapped[house]) index |= 0x02;
			c = cell + Cell(-1, +1);
			if (!Map[c].IsFogMapped[house]) index |= 0x10;
			c = cell + Cell(+0, +1);
			if (!Map[c].IsFogMapped[house]) index |= 0x08;
			c = cell + Cell(+1, +1);
			if (!Map[c].IsFogMapped[house]) index |= 0x04;

			value = _shadow[index];
		}
	} else {

		/*
		**	Presume solid black if that is what is here already.
		*/
		if (!cellptr->IsVisible[house] && !cellptr->IsMapped[house]) value = -2;

		if (cellptr->IsMapped[house] /*&& !cellptr->IsVisible*/) {
			/*
			**	Build an index into the lookup table using all 8 surrounding cells.
			**	We're mapping a revealed cell and we only care about the existence
			**	of black cells.  Bit numbering starts at the upper-right corner and
			**	goes around the cell clockwise, so 0x80 = directly north.
			*/
			Cell c;
			c = cell + Cell(-1, -1);
			if (!Map[c].IsMapped[house]) index |= 0x40;
			c = cell + Cell(+0, -1);
			if (!Map[c].IsMapped[house]) index |= 0x80;
			c = cell + Cell(+1, -1);
			if (!Map[c].IsMapped[house]) index |= 0x01;
			c = cell + Cell(-1, +0);
			if (!Map[c].IsMapped[house]) index |= 0x20;
			c = cell + Cell(+1, +0);
			if (!Map[c].IsMapped[house]) index |= 0x02;
			c = cell + Cell(-1, +1);
			if (!Map[c].IsMapped[house]) index |= 0x10;
			c = cell + Cell(+0, +1);
			if (!Map[c].IsMapped[house]) index |= 0x08;
			c = cell + Cell(+1, +1);
			if (!Map[c].IsMapped[house]) index |= 0x04;

			value = _shadow[index];
		}
	}
	return(value);
}


/// <summary>
/// Is the cell within the visible portion of the tactical map?
/// </summary>
/// <returns>bool; Does the cell lie within the visible cell rectangle?</returns>
bool Tactical::Is_Cell_Visible(Cell const & cell)
{
	Point2D point = Point2D(cell.X, cell.Y);
	if (VisibleCellRect.Is_Point_Within(point)) {
		return(true);
	}
	return(false);
}


/// <summary>
/// Recalculates the range of cells the tactical view covers.
/// The render passes and Is_Cell_Visible both work from the cell rectangle this routine
/// produces, rather than testing every cell on the map.
/// </summary>
/// <remarks>Call this routine whenever the view scrolls or its dimensions change.</remarks>
void Tactical::Update_Visible_Cells(void)
{
	TacPixelX = TacticalCoord.X;
	TacPixelY = TacticalCoord.Y;
	TacPixelX -= TacticalDimensions.Width / 2;
	TacPixelY -= TacticalDimensions.Height / 2;

	Point2D lepton = Pixel_To_Lepton(Point2D(TacPixelX - ISO_TILE_PIXEL_W, TacPixelY - ISO_TILE_PIXEL_H));

	VisibleCellRect.X = lepton.X / CELL_LEPTON;
	VisibleCellRect.Y = lepton.Y / CELL_LEPTON;
	VisibleCellRect.Width = TacticalDimensions.Width / ISO_TILE_PIXEL_W + 2;
	VisibleCellRect.Height = TacticalDimensions.Height / (ISO_TILE_PIXEL_H / 2) + 4;
}


static bool Fog_Hides(bool fogged)
{
	return(MainWindow && !Debug_Map && fogged);
}


// A terrain object's turn in the object pass as Tactical::Draw_Objects takes it from the object: only an
// animating one is drawn there, and the fog hides it.
static void Render_Animating_Terrain(TerrainClass const & terrain, bool forced)
{
	if (terrain.Is_Animating() && !Fog_Hides(Map.Is_Fogged(terrain.PositionCoord))) {
		terrain.Render(TacticalRect, forced, false);
	}
}


// The same turn taken from the render item.
static void Render_Animating_Terrain_Item(TerrainRenderItem const & item, bool forced)
{
	if (item.IsAnimating && !Fog_Hides(item.IsFogged)) {
		TerrainClass::Render_Item(item, TacticalRect, forced);
	}
}


// An animation's turn in the object pass as Tactical::Draw_Objects takes it from the animation. One that lifts
// the fog is held back while its cell is under the fog, unless it belongs to a building.
static void Render_Anim(AnimClass const & anim, bool forced)
{
	if (!(Fog_Hides(Map.Is_Fogged(anim.Center_Coord())) && !anim.IsBuildingAnim && anim.Class->IsShouldFogRemove)) {
		anim.Render(TacticalRect, forced, false);
	}
}


// The same turn taken from the render item.
static void Render_Anim_Item(AnimRenderItem const & item, bool forced)
{
	if (!Fog_Hides(item.IsHeldByFog)) {
		AnimClass::Render_Item(item, TacticalRect, forced);
	}
}


// A soldier's turn in the object pass as Tactical::Draw_Objects takes it from the soldier: its body is drawn
// between the pre-render hook, which a soldier has nothing for, and the post-render hook that runs later.
static void Render_Infantry(InfantryClass const & soldier, bool forced)
{
	if (MainWindow && !Debug_Map && Scen->Special.IsFogOfWar && Map.Is_Fogged(soldier.PositionCoord)) {
		return;
	}
	Point2D pixel;
	if (TacticalMap->Coord_To_Pixel(soldier.Center_Coord(), pixel)) {
		pixel += soldier.Render_Blend_Offset();
		soldier.Draw_Pre_Render(pixel, TacticalRect);
		soldier.Render(TacticalRect, forced, false);
	}
}


// The same turn taken from the render item.
static void Render_Infantry_Item(InfantryRenderItem const & item, bool forced)
{
	if (!Fog_Hides(item.IsFogged)) {
		InfantryClass::Render_Item(item, TacticalRect, forced);
	}
}


// The same step of a draw pass taken from the object's render item and from the object, for the render item
// check.
template <typename Object, typename Item, typename FromObject, typename FromItem>
static void Check_Item_Draw(char const * pass, Object const & object, Item const & item, FromObject && from_object, FromItem && from_item)
{
	RenderCheck_Compare(pass, object, item, from_object, from_item, [&] {
		Item fresh;
		fresh.IsToDisplay = object.IsToDisplay;
		object.Fill_Render(fresh);
		return(fresh);
	});
}


/// <summary>
/// Renders every object in each display layer (and, after the ground layer, the overlay sprites
/// of placed buildings). Each object kind takes a slightly different path: buildings and static
/// terrain run their pre-render hook here and buildings render their attached extras, animating
/// terrain and animations render normally unless fog hides them, and mobile objects run their
/// pre-render hook, then render their body. Every object that was drawn then has its post-render
/// hook run after all layers, so selection brackets, health bars and pips sit over every body.
/// </summary>
/// <param name="forced">Forwarded to each object's Render to force a full redraw.</param>
void Tactical::Draw_Objects(bool forced)
{
	/*
	 * Each entry is an object whose post-render hook is due, with the pixel it was drawn at. The
	 * entries stay in layer order, as gamemd's second pass (Tactical::Draw_Objects, 0x6D8DB0) runs them.
	 */
	// Kept between draws so that a draw allocates only when the list grows; nothing draws objects re-entrantly.
	static std::vector<std::pair<ObjectClass *, Point2D>> post_render;
	post_render.clear();

	for (int layer = LAYER_FIRST; layer < LAYER_COUNT; layer++) {
		for (int index = 0; index < DisplayClass::Layer[layer].Count(); index++) {
			if (index + WALK_LOADS_AHEAD < DisplayClass::Layer[layer].Count()) {
				Prefetch_Object_Start(DisplayClass::Layer[layer][index + WALK_LOADS_AHEAD]);
			}
			ObjectClass * obj = DisplayClass::Layer[layer][index];
			RTTIType rtti = obj->RTTI;
			if (rtti != RTTI_TERRAIN) {
				Perf_Count(PERF_COUNT_OBJECTS);
			}

			// A terrain object with a render item is drawn from the item (docs/PERF_REWORKS.md, rework C).
			TerrainRenderItem const * const terrain_item = rtti == RTTI_TERRAIN ? RenderScene_Terrain(*obj) : NULL;
			if (terrain_item != NULL) {
				TerrainClass const & terrain = *(TerrainClass *)obj;
				Check_Item_Draw("object pass", terrain, *terrain_item,
					[&] {Render_Animating_Terrain(terrain, forced);},
					[&](TerrainRenderItem const & item) {Render_Animating_Terrain_Item(item, forced);});
			}
			bool const from_item = terrain_item != NULL && RenderScene_Draws_Items();
			bool const animating_terrain = rtti == RTTI_TERRAIN && (from_item ? terrain_item->IsAnimating : ((TerrainClass *)obj)->Is_Animating());

			if (rtti == RTTI_BUILDING || (rtti == RTTI_TERRAIN && !animating_terrain)) {

				/*
				 * Buildings and terrain that is standing still get their pre-render hook here.
				 * A building's body was laid into the cached tile surface by the background
				 * pass, so only its attached extras render here. Terrain that never moves is
				 * not drawn a second time, as that would merely cost time.
				 */
				GpuDrawObjectScope const scope(*obj, DRAW_KEY_BODY);
				Point2D pixel;
				if (TacticalMap->Coord_To_Pixel(from_item ? terrain_item->Place : obj->Center_Coord(), pixel)) {
					// A terrain object has neither hook; its entry keeps the draw key counts of the post-render pass.
					if (!from_item) {
						obj->Draw_Pre_Render(pixel, TacticalRect);
					}
					post_render.emplace_back(obj, pixel);
				}
				if (rtti == RTTI_BUILDING) {
					obj->Render(TacticalRect, forced, true);
				}
			}
			else if (rtti == RTTI_TERRAIN) {

				/*
				 * Terrain that is animating changes from frame to frame, so it cannot be
				 * cached and must render here. Under the fog it stays hidden -- the fog
				 * layer shows it as the player last saw it.
				 */
				if (Fog_Hides(from_item ? terrain_item->IsFogged : Map.Is_Fogged(obj->PositionCoord))) {
					continue;
				}
				GpuDrawObjectScope const scope(*obj, DRAW_KEY_BODY);
				if (!scope.Kept()) {
					if (from_item) {
						Render_Animating_Terrain_Item(*terrain_item, forced);
					} else {
						obj->Render(TacticalRect, forced, false);
					}
				}
			}
			else if (rtti == RTTI_ANIM) {

				/*
				 * Animations render like anything else, with one exception. An animation
				 * that lifts the fog when it plays is held back while its cell is still
				 * fogged, so that it cannot betray what is standing underneath it. The
				 * animations that belong to a building are exempt, since the building has
				 * already given itself away.
				 */
				AnimClass * anim = (AnimClass *)obj;
				AnimRenderItem const * const anim_item = RenderScene_Anim(*obj);
				if (anim_item != NULL) {
					Check_Item_Draw("object pass", *anim, *anim_item,
						[&] {Render_Anim(*anim, forced);},
						[&](AnimRenderItem const & item) {Render_Anim_Item(item, forced);});
				}
				bool const anim_from_item = anim_item != NULL && RenderScene_Draws_Items();
				bool const held_by_fog = anim_from_item ? anim_item->IsHeldByFog : !anim->IsBuildingAnim && anim->Class->IsShouldFogRemove && Map.Is_Fogged(anim->Center_Coord());
				if (Fog_Hides(held_by_fog)) {
					continue;
				}
				GpuDrawObjectScope const scope(*obj, DRAW_KEY_BODY);
				if (!scope.Kept()) {
					if (anim_from_item) {
						AnimClass::Render_Item(*anim_item, TacticalRect, forced);
					} else {
						anim->Render(TacticalRect, forced, false);
					}
				}
			}
			else {

				/*
				 * Everything else is a mobile object, and mobile objects are drawn between
				 * their two decoration hooks so that the shadow and the selection box end
				 * up on the correct side of the body.
				 */
				// A soldier with a render item is drawn from the item (docs/PERF_REWORKS.md, rework C).
				InfantryRenderItem const * const soldier_item = rtti == RTTI_INFANTRY ? RenderScene_Infantry(*obj) : NULL;
				if (soldier_item != NULL) {
					InfantryClass const & soldier = *(InfantryClass *)obj;
					Check_Item_Draw("object pass", soldier, *soldier_item,
						[&] {Render_Infantry(soldier, forced);},
						[&](InfantryRenderItem const & item) {Render_Infantry_Item(item, forced);});
				}
				bool const soldier_from_item = soldier_item != NULL && RenderScene_Draws_Items();

				if (rtti == RTTI_UNIT || rtti == RTTI_AIRCRAFT || rtti == RTTI_INFANTRY) {

					/*
					 * A unit that has slipped back under the fog of war is not drawn at
					 * all. What the player remembers of it is drawn by the fog layer.
					 */
					if (Fog_Hides(soldier_from_item ? soldier_item->IsFogged : Scen->Special.IsFogOfWar && Map.Is_Fogged(obj->PositionCoord))) {
						continue;
					}
				}

				if (obj->IsSelected && PhobosPlayer.IsSelectBox && obj->Is_Techno()) {
					Point2D below;
					if (Coord_To_Pixel(obj->Center_Coord(), below)) {
						Draw_Select_Box(*(TechnoClass *)obj, below + obj->Render_Blend_Offset(), TacticalRect, false);
					}
				}

				GpuDrawObjectScope const scope(*obj, DRAW_KEY_BODY);
				Point2D pixel;
				if (TacticalMap->Coord_To_Pixel(soldier_from_item ? soldier_item->Place : obj->Center_Coord(), pixel)) {
					pixel += soldier_from_item ? ObjectClass::Render_Blend_Offset_Between(soldier_item->Place, soldier_item->PreviousPlace) : obj->Render_Blend_Offset();
					if (!scope.Kept()) {
						if (soldier_from_item) {
							InfantryClass::Render_Item(*soldier_item, TacticalRect, forced);
						} else {
							obj->Draw_Pre_Render(pixel, TacticalRect);
							obj->Render(TacticalRect, forced, false);
						}
					}
					post_render.emplace_back(obj, pixel);
				}
			}
		}

		if (layer == LAYER_GROUND) {

			/*
			 * The ground layer is finished, so the pieces that hang off a building -- its
			 * turret, its sand bags, whatever art is attached to it -- are laid over the
			 * top of it now, before the layers above the ground are drawn.
			 */
			for (int bindex = 0; bindex < Buildings.Count(); bindex++) {
				BuildingClass * bptr = Buildings[bindex];
				if (bptr->IsDown) {
					Point2D pixel;
					if (Coord_To_Pixel(bptr->Render_Coord(), pixel)) {
						GpuDrawObjectScope const scope(*bptr, DRAW_KEY_OVERLAYS);
						Rect rect = TacticalRect;
						bptr->Draw_Overlays(pixel, rect);
					}
				}
			}
		}
	}

	/*
	 * Runs after every layer, so no body drawn later covers an indicator.
	 */
	for (std::pair<ObjectClass *, Point2D> const & entry : post_render) {
		GpuDrawObjectScope const scope(*entry.first, DRAW_KEY_POST);
		entry.first->Draw_Post_Render(entry.second, TacticalRect);
	}
}


/// <summary>
/// Draws the terrain objects that fall within the region specified.
/// This routine is one of the tactical map's render passes. Terrain that is currently
/// animating is left to the animation layer to draw.
/// </summary>
/// <param name="forced">Is this redraw forced by outside circumstances?</param>
/// <param name="area">The screen region that has been disturbed.</param>
/// <param name="cliprect">The clipping rectangle to render within.</param>
/// <param name="terrain">The terrain objects to test against the region, in ground layer order.</param>
void Tactical::Draw_Terrain(bool forced, Rect const & area, Rect const & cliprect, std::vector<LayerObject> const & terrain)
{
	Rect inter = Intersect(area, cliprect);
	auto const from_object = [&](ObjectClass * obj) {
		if (!obj->Is_Inactive() && !((TerrainClass*)obj)->Is_Animating()) {
			Rect clip = cliprect;
			obj->Render(clip, forced, false);
			obj->IsToDisplay = false;
		}
	};
	auto const from_item = [&](TerrainRenderItem const & item) {
		if (item.IsActive && !item.IsAnimating) {
			Rect clip = cliprect;
			TerrainClass::Render_Item(item, clip, forced);
		}
	};

	for (auto at = terrain.rbegin(); at != terrain.rend(); ++at) {
		if (!at->Picture.Is_Overlapping(inter)) {
			continue;
		}
		ObjectClass * const obj = at->Object;
		TerrainRenderItem const * const item = at->Item;
		if (item != NULL) {
			Check_Item_Draw("tile layer", *(TerrainClass *)obj, *item, [&] {from_object(obj);}, from_item);
		}
		if (item != NULL && RenderScene_Draws_Items()) {
			from_item(*item);
		} else {
			from_object(obj);
		}
	}
}


/// <summary>
/// Draws the fogged (last-seen) objects within the given screen rectangle by
/// forwarding to the global fog-rendering routine.
/// </summary>
/// <param name="area">Screen rectangle to draw the fogged objects within.</param>
void Tactical::Draw_Fogged_Objects(Rect const & area)
{
	::Draw_Fogged_Objects(area);
}


/// <summary>
/// Draws the buildings that fall within the region specified.
/// This routine is one of the tactical map's render passes. Fogged buildings are left
/// alone, since the fog layer draws them in their remembered state instead.
/// </summary>
/// <param name="forced">Is this redraw forced by outside circumstances?</param>
/// <param name="area">The screen region that has been disturbed.</param>
/// <param name="cliprect">The clipping rectangle to render within.</param>
/// <param name="buildings">The buildings to test against the region, in ground layer order.</param>
void Tactical::Draw_Buildings(bool forced, Rect const & area, Rect const & cliprect, std::vector<LayerObject> const & buildings)
{
	Rect inter = Intersect(area, cliprect);
	for (LayerObject const & building : buildings) {
		ObjectClass * const obj = building.Object;
		if (building.Picture.Is_Overlapping(inter) && (!((BuildingClass*)obj)->IsFogged || Debug_Map)) {
			Rect clip = cliprect;
			obj->Render(clip, forced, false);
			obj->IsToDisplay = false;
		}
	}
}


/// <summary>
/// Registers the buildings overlapping the region for redraw.
/// This routine folds any building that still wants to be drawn into the dirty rectangle
/// list, so that the next render pass repaints it.
/// </summary>
/// <param name="area">The screen region that has been disturbed.</param>
void Tactical::Register_Dirty_Buildings(Rect area)
{
	for (int i = 0; i < DisplayClass::Layer[LAYER_GROUND].Count(); i++) {
		ObjectClass * obj = DisplayClass::Layer[LAYER_GROUND][i];
		if (obj->RTTI == RTTI_BUILDING && obj->IsToDisplay) {
			Rect render = obj->Get_Render_Rect();
			if (area.Is_Overlapping(render + Point2D(TacticalRect.X, TacticalRect.Y))) {
				Add_Dirty_Area(render - Drawn_Picture_Offset(), false, true);
				obj->IsToDisplay = false;
			}
		}
	}
}


/// <summary>
/// Is there a building the player could click on in this region?
/// </summary>
/// <param name="rect">The tactical view region to examine.</param>
/// <returns>bool; Was a selectable building found within the region?</returns>
bool Tactical::Contains_Selectable_Buildings(Rect rect)
{
	Point2D top_left;
	Point2D bottom_right;
	top_left.X = rect.X + TacPixelX;
	top_left.Y = rect.Y + TacPixelY;
	bottom_right.X = rect.X + TacPixelX + rect.Width;
	bottom_right.Y = rect.Y + TacPixelY + rect.Height;

	for (int i = 0; i < Buildings.Count(); i++) {
		BuildingClass * bptr = Buildings[i];
		if (bptr->IsActive && bptr->IsToDisplay && bptr->IsDown) {
			Point2D point = Coord_To_Pixel_Absolute(bptr->Render_Coord());
			if (point.X >= top_left.X && point.X <= bottom_right.X && point.Y >= top_left.Y && point.Y <= bottom_right.Y) {
				return(true);
			}
		}
	}
	return(false);
}


/// <summary>
/// Adds the buildings within the region to the clickable list.
/// Buildings do not register themselves as they render, so this routine sweeps the building
/// list on their behalf. Buildings that are invisible in game are passed over.
/// </summary>
/// <param name="rect">The tactical view region to gather buildings from.</param>
void Tactical::Add_Buildings_To_Selectable(Rect rect)
{
	Point2D top_left;
	Point2D bottom_right;
	top_left.X = rect.X + TacPixelX;
	top_left.Y = rect.Y + TacPixelY;
	bottom_right.X = rect.X + TacPixelX + rect.Width;
	bottom_right.Y = rect.Y + TacPixelY + rect.Height;

	for (int i = 0; i < Buildings.Count(); i++) {
		BuildingClass *bptr = Buildings[i];
		if (bptr->IsActive  && bptr->IsDown && !bptr->Class->IsInvisibleInGame) {
			Point2D point = Coord_To_Pixel_Absolute(bptr->PositionCoord);
			if (point.X >= top_left.X && point.X <= bottom_right.X && point.Y >= top_left.Y && point.Y <= bottom_right.Y) {
				Add_To_Selectables(bptr, point - Point2D(TacPixelX, TacPixelY));
			}
		}
	}
}


/// <summary>
/// Adds an object to the list of clickable objects.
/// Objects register themselves here as they render, which gives the click handler a cheap
/// list of what is on screen and where. An object drawn well outside the tactical view is
/// turned away, and so is any object once the list holds 500 entries at a zoom of 1, as gamemd's
/// TacticalSelectables array does (0x6D9E5C); a view of more map holds more (View_Selectables_Limit).
/// </summary>
/// <param name="object">The object that has just been drawn.</param>
/// <param name="point">The pixel, relative to the tactical view, it was drawn at.</param>
/// <returns>bool; Was the object added to the list?</returns>
bool Tactical::Add_To_Selectables(ObjectClass * object, Point2D point)
{
	// The render item check draws an object twice with nothing drawn, and it is listed once.
	if (RenderCheck_Capturing || (int)SelectableObjects.size() >= View_Selectables_Limit()) {
		return(false);
	}
	if (point.X >= -32 && point.X <= TacticalRect.Width + 32 && point.Y >= -32 && point.Y <= TacticalRect.Height + 32) {
		SelectableObjects.push_back({object, point + Point2D(TacPixelX, TacPixelY), Rect(0, 0, 0, 0)});
		return(true);
	}
	return(false);
}


/// <summary>
/// Records the screen area an object's body was drawn over, for the most recently added entry of that object.
/// The rectangle is relative to the tactical view, as the body draw reports it.
/// </summary>
/// <param name="object">The object whose body was drawn.</param>
/// <param name="rect">The area the body covered, relative to the tactical view.</param>
void Tactical::Note_Selectable_Body(ObjectClass const * object, Rect const & rect)
{
	for (int index = (int)SelectableObjects.size() - 1; index >= 0; index--) {
		Selectable & sel = SelectableObjects[index];
		if (sel.Object == object) {
			Rect const area(rect.X + TacPixelX, rect.Y + TacPixelY, rect.Width, rect.Height);
			sel.Body = (sel.Body.Width > 0 && sel.Body.Height > 0) ? Union(sel.Body, area) : area;
			return;
		}
	}
}


/// <summary>
/// Begins a rubber band selection at the point specified.
/// This routine is called when the player presses the mouse button down over the tactical
/// map. A band that is already in progress is left undisturbed.
/// </summary>
/// <param name="point">The pixel the drag started at.</param>
void Tactical::Start_Rubber_Band(Point2D const & point)
{
	if (RubberBandStart == Point2D(0, 0)) {
		RubberBandStart = point;
		RubberBandEnd = point;
	}
}


/// <summary>
/// Drags the loose corner of the rubber band to a new point.
/// This routine is called as the mouse moves. It is ignored unless a band is in progress.
/// </summary>
/// <param name="point">The pixel the mouse has been dragged to.</param>
void Tactical::Modify_Rubber_Band(Point2D const & point)
{
	if (RubberBandStart != Point2D(0, 0)) {
		RubberBandEnd = point;
	}
}


/// <summary>
/// Selects every object caught within the rubber band.
/// This routine is called when the player finishes the drag. The band is normalized into a
/// proper screen rectangle, handed to the region selector, and then cleared.
/// </summary>
/// <param name="select_callback">Routine to call for each object the band caught.</param>
/// <param name="blocked">Tells whether an object at a view point lies under an opaque part of the modern build panel, which the band passes over; NULL for none.</param>
void Tactical::Select_Rubber_Band(void (*select_callback)(ObjectClass * object), bool (*blocked)(Point2D const & view_point))
{
	if (RubberBandStart != Point2D(0, 0)) {
		Select_These(Rubber_Band_Rect(), select_callback, blocked);
		RubberBandStart = Point2D(0, 0);
	}
}


/// <summary>
/// Tells whether the rubber band holds any active object that a band can select, whoever owns it
/// (DisplayClass::IsAnySelectableInDragRect, 0x6DA080).
/// </summary>
/// <param name="blocked">Tells whether an object at a view point lies under an opaque part of the modern build panel; NULL for none.</param>
/// <returns>bool; False when no band is in progress.</returns>
bool Tactical::Rubber_Band_Catches_Any(bool (*blocked)(Point2D const & view_point)) const
{
	if (RubberBandStart == Point2D(0, 0)) {
		return(false);
	}
	Rect const rect = Rubber_Band_Rect();
	for (Selectable const & sel : SelectableObjects) {
		if (sel.Object == NULL || !sel.Object->IsActive) {
			continue;
		}
		Point2D const pos = sel.Position - Point2D(TacPixelX, TacPixelY);
		if (rect.Is_Point_Within(pos) && (blocked == NULL || !blocked(pos))) {
			return(true);
		}
	}
	return(false);
}


// The band as a rectangle whose corners are in order, including both end points.
Rect Tactical::Rubber_Band_Rect(void) const
{
	Point2D start = RubberBandStart;
	Point2D end = RubberBandEnd;
	if (start.X > end.X) {
		std::swap(start.X, end.X);
	}
	if (start.Y > end.Y) {
		std::swap(start.Y, end.Y);
	}
	return(Rect(start, end.X - start.X + 1, end.Y - start.Y + 1));
}


/// <summary>
/// Abandons the rubber band selection.
/// This routine throws the band away without selecting anything. Use Select_Rubber_Band
/// instead when the player has completed the drag in earnest.
/// </summary>
void Tactical::End_Rubber_Band(void)
{
	RubberBandStart = Point2D(0, 0);
	RubberBandEnd = Point2D(0, 0);
}


/// <summary>
/// Draws the rubber band selection rectangle.
/// This routine is called during the render pass while the player is dragging out a
/// multi-select box. Nothing is drawn if no band is being dragged.
/// </summary>
void Tactical::Draw_Rubber_Band(void)
{
	if (RubberBandStart != Point2D(0, 0)) {

		Point2D start = RubberBandStart;
		Point2D end = RubberBandEnd;

		/*
		**	Ensure that coordinate number one represents the upper left corner
		**	and coordinate number two represents the lower right corner.
		*/
		if (end.X < start.X) {
			std::swap(start.X, end.X);
		}
		if (end.Y < start.Y) {
			std::swap(start.Y, end.Y);
		}

		int w = (end.X - start.X) + 1;
		int h = (end.Y - start.Y) + 1;
		int color = NormalDrawer->Convert_Pixel(15);
		Rect rect(start, w, h);
		LogicalSurface->Draw_Rect(TacticalRect, rect, color);
	}
}


/*
 * FACING_N		-> FACING_N
 * FACING_NE	-> FACING_N
 * FACING_E		-> FACING_E
 * FACING_SE	-> FACING_SE
 * FACING_S		-> FACING_S
 * FACING_SW	-> FACING_SW
 * FACING_W		-> FACING_N
 * FACING_NW	-> FACING_N
 * no move		-> FACING_NONE
 */

/// <summary>
/// Determines the direction the map is actually able to scroll in.
/// This routine is used by the scroll handler so that the view slides along the edge of the
/// map rather than stopping dead when only part of the requested movement is possible.
/// </summary>
/// <param name="dir">The direction the view has been asked to scroll in.</param>
/// <returns>Returns with the direction the view can scroll in, or FACING_NONE if it cannot
/// move at all.</returns>
FacingType Tactical::Scroll_Dir(FacingType dir)
{
	static Point2D _scroll[FACING_COUNT] = 	{
		Point2D(0, -1),
		Point2D(1, -1),
		Point2D(1, 0),
		Point2D(1, 1),
		Point2D(0, 1),
		Point2D(-1, 1),
		Point2D(-1, 0),
		Point2D(-1, -1)
	};

	static FacingType _newdir[9] = {
		FACING_NW, FACING_N, FACING_NE,
		FACING_W, FACING_NONE, FACING_E,
		FACING_SW, FACING_S, FACING_SE
	};

	Point2D oldpos = TacticalCoord;
	Point2D newpos = oldpos + _scroll[dir];

	if (newpos != oldpos) {
		Point2D diff = TacticalCoord - Clamp_Pixel_To_Tactical(newpos);
		return(_newdir[(diff.Y + 1) * 3 + diff.X + 1]);
	}
	return(dir);
}


/// This is a stub that hands back the cell it was given.

/// <summary>
/// Fetches the cell that the mouse cursor should settle on.
/// This routine is called by the cursor placement code with the cell under the mouse and a
/// list of candidates to consider alongside it.
/// </summary>
/// <returns>Returns with the cell chosen.</returns>
Cell Tactical::Clamp_Cursor_To_Tactical(Cell const & cell, Cell const * list)
{
	return(cell);
}


void Tactical::Noop(int)
{

}


/// <summary>
/// Tells whether the click search may pick a clickable entry, as Get_Selectable_Object checks it.
/// An active object that is not in limbo and is not cloaked from the player may be picked; a vein
/// hole may be picked as terrain. Anything else may not.
/// </summary>
static bool Selectable_Is_Pickable(ObjectClass * obj)
{
	TechnoClass const * tech = Dynamic_Cast<TechnoClass const *>((AbstractClass const *)obj);
	if (tech != NULL) {
		return(obj->IsActive && !tech->IsInLimbo && (tech->Is_Owned_By_View() || tech->Cloak != CLOAKED || tech->Is_Sensed_By_Player()));
	}
	if (obj->Class_Of() != NULL && obj->Class_Of()->RTTI == RTTI_TERRAINTYPE) {
		TerrainTypeClass * type = (TerrainTypeClass *)obj->Class_Of();
		return(type->IsVeinhole);
	}
	return(false);
}


/// <summary>
/// Fetches the object that the player has clicked on.
/// This routine picks the closest eligible object to the pixel specified. Objects in limbo
/// are ignored, as is any cloaked object the player has no business seeing. When nothing
/// suitable is near enough, the occupier of the cell under the pixel is returned instead.
/// </summary>
/// <param name="point">The pixel, relative to the tactical view, that was clicked on.</param>
/// <returns>Returns with a pointer to the object found, or NULL if there is nothing
/// there.</returns>
ObjectClass * Tactical::Get_Selectable_Object(Point2D const & point)
{
	ObjectClass * best = NULL;
	unsigned int bestdist = -1;
	int const pick_limit = View_Pick_Distance_Limit();

	Point2D pixel;
	pixel.X = point.X + TacPixelX;
	pixel.Y = point.Y + TacPixelY;

	/*
	 * With the aircraft body pick on, an aircraft whose drawn body covers the click is picked
	 * ahead of anything beneath it. The body drawn last is on top, so it is taken first.
	 */
	if (Options.AircraftBodyPick) {
		for (int index = (int)SelectableObjects.size() - 1; index >= 0; index--) {
			Selectable const & sel = SelectableObjects[index];
			if (sel.Object != NULL && sel.Body.Width > 0 && sel.Body.Height > 0
				&& pixel.X >= sel.Body.X && pixel.X < sel.Body.X + sel.Body.Width
				&& pixel.Y >= sel.Body.Y && pixel.Y < sel.Body.Y + sel.Body.Height
				&& Selectable_Is_Pickable(sel.Object)) {
				return(sel.Object);
			}
		}
	}

	for (int index = 0; index < (int)SelectableObjects.size(); index++) {
		Selectable & sel = SelectableObjects[index];
		ObjectClass * obj = sel.Object;

		if (obj != NULL && Selectable_Is_Pickable(obj)) {
			Point2D pos = sel.Position - pixel;
			unsigned int dist = int(double(pos.X * pos.X) + double(pos.Y * pos.Y) * 0.5);
			if (dist < bestdist && dist < (unsigned int)pick_limit) {
				bestdist = dist;
				best = obj;
			}
		}
	}
	if (best != NULL) {
		return(best);
	}

	/// nothing is in selectables so get whatever is on the cell
	Cell cell = Pixel_To_Cell(TacticalRect.Top_Left() + point);
	return(Map[cell].Cell_Occupier());
}


/// <summary>
/// Removes the target from the list of clickable objects.
/// This routine is called when an object leaves the game, so that the click handler cannot
/// hand back a pointer to something that no longer exists.
/// </summary>
void Tactical::Detach(AbstractClass const * target, bool all)
{
	for (int index = 0; index < (int)SelectableObjects.size(); index++) {
		Selectable & sel = SelectableObjects[index];
		if (sel.Object == (ObjectClass *)target) {
			sel.Object = NULL;
		}
	}
}


std::vector<bool> Combat_Selection_Kept(std::vector<ObjectClass *> const & caught)
{
	std::vector<bool> noncombat;
	for (ObjectClass const * object : caught) {
		noncombat.push_back(Options.CombatSelectionFirst && !(object->Is_Techno() && static_cast<TechnoClass const *>(object)->Is_Combat_Unit()));
	}
	return(ObjectKeyRules::Selection_Kept(noncombat));
}


/***********************************************************************************************
 * DisplayClass::Select_These -- All selectable objects in region are selected.                *
 *                                                                                             *
 *    Use this routine to simultaneously select all objects within the coordinate region       *
 *    specified. This routine is used by the multi-select rubber band handler.                 *
 *                                                                                             *
 * INPUT:   coord1   -- Coordinate of one corner of the selection region.                      *
 *                                                                                             *
 *          coord2   -- The opposite corner of the selection region.                           *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   01/19/1995 JLB : Created.                                                                 *
 *   04/25/1995 JLB : Limited to non-building type.                                            *
 *   03/06/1996 JLB : Allows selection of aircraft with bounding box.                          *
 *=============================================================================================*/
void Tactical::Select_These(Rect const & rect, void (*select_callback)(ObjectClass * object), bool (*blocked)(Point2D const & view_point))
{
	// A callback's selection decides for itself whether its objects speak.
	if (select_callback == NULL) {
		AllowVoice = true;
	}

	if (rect.Is_Valid()) {

		/*
		 * Sweep through all selectable objects and select the ones within the
		 * bounding box. An object with LowSelectionPriority is held back until the
		 * sweep is done, and left out if the box caught any object without the flag.
		 */
		std::vector<ObjectClass *> picks;
		std::vector<bool> low_priority;
		for (int index = 0; index < (int)SelectableObjects.size(); index++) {
			Selectable & sel = SelectableObjects[index];
			ObjectClass * obj = sel.Object;

			if (obj == NULL || !obj->IsActive) {
				continue;
			}

			Point2D pos = sel.Position - Point2D(TacPixelX, TacPixelY);

			/*
			**	Only try to select objects that are owned by the player, are allowed to be
			**	selected, and are within the bounding box.
			*/
			if (!rect.Is_Point_Within(pos)) {
				continue;
			}

			// An object under an opaque part of the panel is not caught, even where the region covers it.
			if (blocked != NULL && blocked(pos)) {
				continue;
			}

			if (select_callback == NULL) {

				bool force = false;

				if (obj->RTTI == RTTI_BUILDING) {
					BuildingTypeClass * type = ((BuildingClass *)obj)->Class;
					if ((type->UndeploysInto && !type->IsConstructionYard) || type->IsSelectableCombatant) {
						force = true;
					}
					// MassSelectable=yes puts a structure in a drag selection, and no keeps it out (Ares).
					if (type->MassSelectable >= 0) {
						force = type->MassSelectable != 0;
					}
				}

				HouseClass * hptr = obj->Owner_HouseClass();
				if (hptr != NULL && hptr->Is_Player_Control() &&
					obj->Class_Of()->IsSelectable &&
					(obj->RTTI != RTTI_BUILDING || force)) {
					picks.push_back(obj);
					low_priority.push_back(Options.PrioritySelectionFiltering && obj->Is_Techno() && static_cast<TechnoClass *>(obj)->TClass->IsLowSelectionPriority);
				}
			} else {
				select_callback(sel.Object);
			}
		}

		// Unarmed objects go first, then the low priority ones among the objects left.
		std::vector<bool> const fighters = Combat_Selection_Kept(picks);
		std::vector<bool> low_of_fighters;
		for (size_t index = 0; index < picks.size(); index++) {
			if (fighters[index]) {
				low_of_fighters.push_back(low_priority[index]);
			}
		}
		std::vector<bool> const kept = ObjectKeyRules::Selection_Kept(low_of_fighters);
		size_t next = 0;
		for (size_t index = 0; index < picks.size(); index++) {
			if (fighters[index] && kept[next++] && picks[index]->Select()) {
				AllowVoice = false;
			}
		}
	}
	AllowVoice = true;
}


/***********************************************************************************************
 * DisplayClass::Flag_Cell -- Flag the specified cell to be redrawn.                           *
 *                                                                                             *
 *    This will flag the cell to be redrawn.                                                   *
 *                                                                                             *
 * INPUT:   cell  -- The cell to be flagged.                                                   *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   10/20/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
void Tactical::Flag_Cell(CellClass & cell)
{
	if (Map.Is_Map_Picture_Kept() && cell.LastRedrawFrame != Frame && View_Has_Mapped(cell)) {
		cell.LastRedrawFrame = Frame;

		Coord coord = cell.Cell_Coord();

		Coord ground = Coord(coord.X, coord.Y, 0);

		Point2D pixel;
		if (View_Sees_Cell(cell)) {
			Coord_To_Pixel(ground, pixel);
		} else {
			pixel = Coord_To_Pixel_Absolute(ground);
			pixel -= Point2D(TacPixelX, TacPixelY);
		}

		if (pixel.X >= TacticalRect.X - ISO_TILE_PIXEL_W / 2
			&& pixel.Y >= -ISO_TILE_PIXEL_H
			&& pixel.X <= TacticalRect.X + TacticalRect.Width + ISO_TILE_PIXEL_W / 2
			&& pixel.Y <= TacticalRect.Y + TacticalRect.Height + ISO_TILE_PIXEL_H / 2) {

			CellRedraw.push_back(&cell);
			IsToRedraw = true;
		}
	}
}


/// <summary>
/// Discards every registered dirty rectangle.
/// This routine is called when a new map is being brought up, so that nothing left over
/// from the previous one is repainted over it.
/// </summary>
void Tactical::Reset_Dirty_Rectangles(void)
{
	while (DirtyAreas.Count() > 0) {
		DirtyAreas.Delete_Index(0);
	}
}


// A beacon message wraps at this width in pixels (BeaconClass::Draw, 0x430250, passes 200 to the text measure).
static constexpr int BEACON_LABEL_WIDTH = 200;


/// <summary>
/// Splits a beacon message into lines no wider than the label width. A line ends at the last space
/// that fits, or before the character that overflows when the line holds no space.
/// </summary>
static std::vector<std::string> Split_Beacon_Label(char const * text, FontClass const & font)
{
	std::vector<std::string> lines;
	char const * start = text;

	while (*start != '\0') {
		int width = 0;
		char const * pos = start;
		char const * space = NULL;
		char const * after_space = NULL;
		bool overflow = false;

		while (*pos != '\0') {
			char const * next = pos;
			int const advance = font.Char_Pixel_Width(UTF8::Decode(next));
			if (width + advance > BEACON_LABEL_WIDTH && pos > start) {
				overflow = true;
				break;
			}
			width += advance;
			if (*pos == ' ') {
				space = pos;
				after_space = next;
			}
			pos = next;
		}

		char const * end = pos;
		char const * next_start = pos;
		if (overflow && space != NULL && space > start) {
			end = space;
			next_start = after_space;
		}
		lines.emplace_back(start, end);
		start = next_start;
	}
	return(lines);
}


/// <summary>
/// Draws a beacon message in a black box, outlined in the house colour, whose top is 32 pixels below
/// the beacon's point. The text is left-aligned in the box, inset by four pixels.
/// </summary>
/// <param name="clip">The view rectangle that the box and text are clipped to.</param>
static void Draw_Beacon_Label(char const * text, Point2D const & point, ColorScheme * scheme, Rect const & clip)
{
	FontClass const * font = Font_From_TPF(TPF_EFNT);
	std::vector<std::string> const lines = Split_Beacon_Label(text, *font);
	if (lines.empty()) {
		return;
	}

	int width = 0;
	for (std::string const & line : lines) {
		width = std::max(width, font->String_Pixel_Width(line.c_str()));
	}
	int const line_height = font->Get_Height();

	Rect const box(point.X - width / 2 - 4, point.Y + 32, width + 8, int(lines.size()) * line_height + 8);
	Rect const shown = Intersect(box, clip);
	if (!shown.Is_Valid()) {
		return;
	}

	scheme = Text_Scheme(scheme);
	LogicalSurface->Fill_Rect(shown, scheme->Converter->Convert_Pixel(TBLACK));
	LogicalSurface->Draw_Rect(shown, scheme->Converter->Convert_Pixel(scheme->Color));

	for (int row = 0; row < int(lines.size()); row++) {
		Point2D const at(box.X + 4, box.Y + 4 + row * line_height);
		Simple_Text_Print(lines[row].c_str(), *LogicalSurface, clip, at, scheme, 0, (TextPrintType)(TPF_EFNT | TPF_NOSHADOW), 1);
	}
}


/// <summary>
/// Draws each beacon the local player can see: its marker, then its message below the marker.
/// </summary>
void Tactical::Draw_Beacons(void)
{
	if (Debug_Map || !Beacons.Is_Available()) {
		return;
	}

	ShapeSet const * shapes = (ShapeSet const *)MixFileClass::Retrieve("PBEACON.SHP");
	if (shapes == NULL || shapes->Get_Count() < 2) {
		return;
	}
	int const half = shapes->Get_Count() / 2;

	Beacons.For_Each_Visible([&](int house, BeaconClass & beacon) {
		Point2D pixel;
		Coord_To_Pixel(beacon.Where, pixel);
		pixel.Y += TacticalRect.Y;

		// A selected beacon draws from the second half of its frames.
		int const frame = (beacon.IsSelected ? half : 0) + Frame % half;

		// Without alpha lighting, shroud does not darken the marker, as in gamemd's beacon draw (0x430250, flags 0x600).
		Draw_Shape(*LogicalSurface, *AnimDrawer, shapes, frame, pixel, TacticalRect, (ShapeFlags_Type)(SHAPE_CENTER | SHAPE_WIN_REL));

		if (beacon.Text[0] != '\0') {
			Draw_Beacon_Label(beacon.Text, pixel, ColorSchemes[House_Display_Scheme(Houses[house])], TacticalRect);
		}
	});
}


// Five on, three off: the marching lines of rally points and waypoint paths, as the tables at 0x842930 and 0x842940 read.
static LineDashPattern const PATH_DASH_PATTERN = {
	true, true, true, true, true, false, false, false,
	true, true, true, true, true, false, false, false
};


/// <summary>
/// Draws rally point lines for the player's selected production buildings, as gamemd's
/// TacticalClass::RenderLinkLines (0x6DA9D0) does. For every selected, player-owned factory that
/// has a rally point assigned, a dashed line runs from the building's center to its rally point
/// cell, two pixels thick in the owner's color with a black line under it. Rally points that fall
/// under a high bridge are raised by the bridge height so the line ends at the correct screen
/// position.
/// </summary>
/// <param name="inshroud">Should the line be drawn through shrouded/unmapped cells?</param>
void Tactical::Draw_Rally_Points(bool inshroud)
{
	int phase = (0x7FFFFFFF - Frame) % TICKS_PER_SECOND;

	for (int index = CurrentObject.Count() - 1; index >= 0; index--) {

		ObjectClass * object = CurrentObject[index];

		/*
		 * Only player-owned, selected, factory buildings with an assigned rally
		 * point should display a rally line.
		 */
		if (object->What_Am_I() != RTTI_BUILDING) {
			continue;
		}

		BuildingClass * building = (BuildingClass *)object;

		if (!building->IsActive) {
			continue;
		}

		if (!building->IsSelected) {
			continue;
		}

		if (building->House != PlayerPtr) {
			continue;
		}

		if (!building->Is_Move_Override()) {
			continue;
		}

		if (building->ArchiveTarget == NULL) {
			continue;
		}

		/*
		 * Compute the screen-space start point at the building's center.
		 */
		Point2D start;
		Coord_To_Pixel(building->Center_Coord(), start);
		start += Point2D(TacticalRect.X, TacticalRect.Y);

		/*
		 * Compute the screen-space end point at the rally point. Snap the rally
		 * coordinate to the ground height and lift it onto the bridge if needed.
		 */
		Coord rally = building->ArchiveTarget->Center_Coord();
		rally.Z = Map.Get_Height_GL(rally);
		if (Map[rally].IsUnderBridge) {
			rally.Z += BRIDGE_LEPTON_HEIGHT;
		}

		Point2D end;
		Coord_To_Pixel(rally, end);
		end += Point2D(TacticalRect.X, TacticalRect.Y);

		/*
		 * Draw the line three times, each clipped to the tactical view and each with the same
		 * dash phase: black two pixels below the center line, then the owner's color one pixel
		 * below it and on it.
		 */
		int const shadow = DSurface::Build_Hicolor_Pixel(0, 0, 0);
		int const color = DSurface::Build_Hicolor_Pixel(House_Display_RGB(building->House));
		for (int pass = 0; pass < 3; pass++) {
			Point2D from = start + Point2D(0, 2 - pass);
			Point2D to = end + Point2D(0, 2 - pass);
			if (Clip_Line_To_Rect(from, to, TacticalRect)) {
				LogicalSurface->Draw_Masked_Dashed_Line(from, to, pass == 0 ? shadow : color, PATH_DASH_PATTERN, phase, inshroud);
			}
		}
	}
}


/*
 * The path marker is cursor entry 0x3C, MouseCursorType::Disallowed, so MOUSE.SHA frame 384 is the
 * no-entry ring that gamemd draws at each waypoint (TacticalClass::RenderPlanningPaths, 006dad60).
 * The entry has one frame and does not animate.
 */
static int const WAYPOINT_MARKER_FRAME = 384;


/*
 * The animated dashed-line drawer cycles a few entries near the start of the mouse drawer's
 * translation table to make the line "march". The guard keeps those entries as they were before
 * the overlay and restores them when it goes out of scope, so the mouse cursor is drawn unchanged.
 */
class Dash_Table_Restore
{
	public:
		Dash_Table_Restore(void) : Table((int *)((unsigned short *)MouseDrawer->Get_Translate_Table() + 1))
		{
			for (int i = 0; i < 4; i++) {
				Saved[i] = Table[i];
			}
		}

		~Dash_Table_Restore(void)
		{
			for (int i = 0; i < 4; i++) {
				Table[i] = Saved[i];
			}
		}

		Dash_Table_Restore(Dash_Table_Restore const &) = delete;
		Dash_Table_Restore & operator = (Dash_Table_Restore const &) = delete;

	private:
		int * Table;
		int Saved[4];
};


/// <summary>
/// Draws the local player's waypoint paths over the tactical view, as gamemd's
/// TacticalClass::RenderPlanningPaths (006dad60) does for every path the player owns.
/// Each waypoint on screen is marked with the MOUSE.SHA waypoint frame and its number within
/// the path, and consecutive waypoints are joined by a line in the path's colour. The selected
/// path's line is dashed and animated; the other paths' lines are solid.
/// </summary>
/// <param name="inshroud">Draw the waypoints under shroud rather than the visible ones?</param>
void Tactical::Draw_Waypoints(bool inshroud)
{
	int phase = (0x7FFFFFFF - Frame) % TICKS_PER_SECOND;

	if (Debug_Map) {
		return;
	}

	Dash_Table_Restore const dashtable;

	ShapeSet const * mouseshapes = MouseClass::MouseShapes;

	// The number is printed in color scheme 2, or 0 on a snow theater, as gamemd does (0x6DAD60). Each [Colors]
	// entry makes two schemes, so scheme 2 is the plain one of the second entry (Gold) and scheme 0 the first
	// entry's (LightGold) in the stock rules.
	int coloridx = TheaterClass::As_Reference(Scen->Theater).IsArctic ? 0 : 2;
	if (coloridx >= ColorSchemes.Count()) {
		coloridx = 0;
	}

	for (PathType path = PATH_FIRST; path < PATH_COUNT; path++) {
		PlayerPtr->Ensure_Path(path);

		int count = PlayerPtr->Paths[path]->Waypoint_Count();
		if (count != 0) {
			Map.Update_Waypoint_Color(path);
		}

		for (int index = 0; index < count; index++) {
			WaypointClass * waypoint = PlayerPtr->Paths[path]->Get_Waypoint(index);

			Point2D pixel;

			/*
			 * The waypoint cursor itself is drawn only when the waypoint lies within the
			 * (generously padded) view and on the requested side of the shroud.
			 */
			bool onscreen = false;
			if (Coord_To_Pixel(waypoint->Location, pixel)) {
				if (inshroud) {
					onscreen = Map.Is_Shrouded(waypoint->Location);
				} else {
					onscreen = !Map.Is_Shrouded(waypoint->Location);
				}
			}

			pixel.Y += TacticalRect.Y;

			if (onscreen) {
				Point2D cursor(pixel.X, pixel.Y - (TacticalRect.Y + 1));
				Draw_Shape(*LogicalSurface, *MouseDrawer, mouseshapes, WAYPOINT_MARKER_FRAME, cursor, TacticalRect, (ShapeFlags_Type)(SHAPE_CENTER | SHAPE_WIN_REL));

				// Holds any int, since MaxWaypointPathLength lets a path exceed 999 waypoints.
				static char buffer[12];
				std::snprintf(buffer, sizeof(buffer), "%d", index);
				Point2D label(pixel.X - 1, pixel.Y - (TacticalRect.Y + 1) - 25);
				Simple_Text_Print(buffer, *LogicalSurface, TacticalRect, label, ColorSchemes[coloridx], 0, (TextPrintType)(TPF_CENTER | TPF_EFNT), 1);
			}

			/*
			 * Join this waypoint to the next one in the path with a clipped line.
			 */
			WaypointClass * next = PlayerPtr->Paths[path]->Get_Next_Waypoint(waypoint);
			if (next != NULL) {
				Point2D nextpixel;
				Coord_To_Pixel(next->Location, nextpixel);
				nextpixel.Y += TacticalRect.Y;

				if (Clip_Line_To_Rect(pixel, nextpixel, TacticalRect)) {
					// Translate entry 3 holds this path's colour, set by Update_Waypoint_Color above.
					unsigned color = ((unsigned short *)MouseDrawer->Get_Translate_Table())[3];
					if (path == PlayerPtr->SelectedPath) {
						phase = LogicalSurface->Draw_Masked_Dashed_Line(pixel, nextpixel, color, PATH_DASH_PATTERN, phase, inshroud);
					} else {
						LogicalSurface->Draw_Masked_Line(pixel, nextpixel, color, inshroud);
					}
				}
			}
		}
	}

}


/// <summary>
/// Blends a color toward another by factor / 256, as gamemd's color blend (0x6612C0) does: each
/// channel moves by the distance to the target times the factor, divided by 256 and truncated.
/// </summary>
static RGBClass Planned_Blend(RGBClass const & from, RGBClass const & toward, int factor)
{
	auto channel = [factor](int value, int target) {
		int const step = (target - value) * factor;
		return(value + ((step + (step < 0 ? 255 : 0)) >> 8));
	};
	return(RGBClass(channel(from.Get_Red(), toward.Get_Red()), channel(from.Get_Green(), toward.Get_Green()), channel(from.Get_Blue(), toward.Get_Blue())));
}


struct Leg
{
	Point2D From;
	Point2D To;
	MissionType Mission;
	bool IsSelected;
	bool IsRunning;
	RGBClass Owner;
};


static void Collect_Planned_Legs(Tactical & tactical, std::vector<Leg> & legs)
{
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass const * building = Buildings[index];
		if (building->House != PlayerPtr || building->IsInLimbo) {
			continue;
		}
		// Each shot of a structure leaves from where it stands.
		for (int order = 0; order < building->Plan.Orders.Count(); order++) {
			Coord to;
			if (Planned_Place_Coord(building->Plan.Orders[order].Place(), to)) {
				Leg leg;
				tactical.Coord_To_Pixel(building->Center_Coord(), leg.From);
				tactical.Coord_To_Pixel(to, leg.To);
				leg.From += Point2D(TacticalRect.X, TacticalRect.Y);
				leg.To += Point2D(TacticalRect.X, TacticalRect.Y);
				leg.Mission = building->Plan.Orders[order].Mission;
				leg.IsSelected = building->IsSelected;
				leg.IsRunning = building->Plan.IsRunning;
				leg.Owner = House_Display_RGB(building->House);
				legs.push_back(leg);
			}
		}
	}

	for (int footindex = 0; footindex < Feet.Count(); footindex++) {
		FootClass * foot = Feet[footindex];
		if (foot->House != PlayerPtr || !foot->IsActive || foot->IsInLimbo) {
			continue;
		}
		if (!foot->PlannedLeg.Is_Valid() && foot->PlannedOrders.Count() == 0) {
			continue;
		}

		auto add_leg = [&](Coord const & from, Coord const & to, MissionType mission) {
			Leg leg;
			tactical.Coord_To_Pixel(from, leg.From);
			tactical.Coord_To_Pixel(to, leg.To);
			leg.From += Point2D(TacticalRect.X, TacticalRect.Y);
			leg.To += Point2D(TacticalRect.X, TacticalRect.Y);
			leg.Mission = mission;
			leg.IsSelected = foot->IsSelected;
			leg.IsRunning = foot->IsPlanRunning;
			leg.Owner = House_Display_RGB(foot->House);
			legs.push_back(leg);
		};

		Coord from = foot->Center_Coord();
		Coord to;
		if (Planned_Place_Coord(foot->PlannedLeg, to)) {
			add_leg(from, to, foot->HasPlannedRunningOrder ? foot->PlannedRunningOrder.Mission : MISSION_NONE);
			from = to;
		}

		for (int index = 0; index < foot->PlannedOrders.Count(); index++) {
			PlannedOrderClass const & order = foot->PlannedOrders[index];
			if (Planned_Place_Coord(order.Place(), to)) {
				add_leg(from, to, order.Mission);
				from = to;
			}
		}

		// A loop's last leg returns to its first order. While a loop order runs, its copy at the end of the plan already closes the loop.
		int const loop = foot->PlannedLoopLead;
		if (loop >= 0 && loop < foot->PlannedOrders.Count() && !(loop == 0 && foot->IsPlannedRunningInLoop)) {
			PlannedOrderClass const & order = foot->PlannedOrders[loop];
			if (Planned_Place_Coord(order.Place(), to)) {
				add_leg(from, to, order.Mission);
			}
		}
	}
}


static void Draw_Planned_Legs(std::vector<Leg> const & legs)
{
	// Four on, four off, as the table at 0x836880 reads.
	static LineDashPattern const pattern = {
		true, true, true, true, false, false, false, false,
		true, true, true, true, false, false, false, false
	};

	if (legs.empty()) {
		return;
	}

	RGBClass const black(0, 0, 0);
	RGBClass const white(255, 255, 255);
	int const phase = (((int)(0u - (unsigned)timeGetTime())) >> 5) & 0xf;

	// A line is moved sideways by the offset: up or down when it runs more across than down, otherwise left or right.
	auto draw_line = [&](Leg const & leg, int offset, unsigned color, bool animated) {
		Point2D start = leg.From;
		Point2D end = leg.To;
		Point2D const shift = abs(end.X - start.X) > abs(end.Y - start.Y) ? Point2D(0, offset) : Point2D(offset, 0);
		start += shift;
		end += shift;
		if (Clip_Line_To_Rect(start, end, TacticalRect)) {
			if (animated) {
				LogicalSurface->Draw_Dashed_Line(start, end, color, pattern, phase);
			} else {
				LogicalSurface->Draw_Line(TacticalRect, start, end, color);
			}
		}
	};

	// The cursor frame of a leg's order, or -1 for none: area guard and attack move legs carry one.
	auto icon_frame = [](Leg const & leg) {
		if (leg.Mission == MISSION_GUARD_AREA) {
			return(Map.Get_Mouse_Start_Frame(MOUSE_CURSOR_4C));
		}
		if (leg.Mission == MISSION_ATTACK_MOVE) {
			return(Map.Get_Mouse_Start_Frame(MOUSE_CURSOR_4D));
		}
		return(-1);
	};

	// The middle of a leg, rounded toward zero; a leg has a box when it is longer than 36 pixels.
	auto has_box = [](Leg const & leg, Point2D & middle) {
		double const dx = leg.From.X - leg.To.X;
		double const dy = leg.From.Y - leg.To.Y;
		middle = Point2D((leg.From.X + leg.To.X) / 2, (leg.From.Y + leg.To.Y) / 2);
		return((int)Sim_Sqrt(dx * dx + dy * dy) > 36);
	};

	auto pixel = [](RGBClass const & rgb) {
		return((unsigned)DSurface::Build_Hicolor_Pixel(rgb));
	};

	for (Leg const & leg : legs) {
		unsigned const node = pixel(leg.IsSelected ? white : black);
		for (int offset = -1; offset <= 2; offset++) {
			draw_line(leg, offset, node, false);
		}

		Point2D middle;
		if (icon_frame(leg) != -1 && has_box(leg, middle)) {
			LogicalSurface->Draw_Rect(TacticalRect, Rect(middle.X - 10, middle.Y - 10, 21, 21), node);
		}
	}

	ShapeSet const * mouseshapes = MouseClass::MouseShapes;
	for (Leg const & leg : legs) {
		unsigned const node = pixel(leg.IsSelected ? white : black);
		unsigned const branch = pixel(leg.IsRunning ? Planned_Blend(leg.Owner, white, 0x64) : Planned_Blend(leg.Owner, black, 0x50));
		for (int offset = 0; offset <= 1; offset++) {
			draw_line(leg, offset, branch, true);
		}

		int const frame = icon_frame(leg);
		Point2D middle;
		if (frame != -1 && has_box(leg, middle)) {
			Rect box(middle.X - 9, middle.Y - 9, 19, 19);
			LogicalSurface->Draw_Rect(TacticalRect, box, branch);
			LogicalSurface->Fill_Rect(TacticalRect, Rect(box.X + 1, box.Y + 1, box.Width - 2, box.Height - 2), node);

			// The cursor is centred by hand, one pixel left of the middle, in window coordinates.
			Point2D corner(middle.X - TacticalRect.X - mouseshapes->Get_Width() / 2 - 1, middle.Y - TacticalRect.Y - mouseshapes->Get_Height() / 2);
			Draw_Shape(*LogicalSurface, *MouseDrawer, mouseshapes, frame, corner, TacticalRect, SHAPE_WIN_REL);
		}
	}

	for (Leg const & leg : legs) {
		unsigned const mark = pixel(Planned_Blend(leg.Owner, black, 0x50));
		LogicalSurface->Fill_Rect(TacticalRect, Rect(leg.To.X - 3, leg.To.Y - 3, 6, 6), mark);
	}
}


/// <summary>
/// Draws the planned orders of the local player's units over the tactical view, while planning mode
/// is on, as gamemd's planning overlay (0x63B0A0, 0x63B150) does. Each plan runs from its unit
/// through the destination of each leg still to run.
/// </summary>
/// <remarks>
/// The overlay is drawn once, over the finished view, in three passes over every leg. The first
/// is four solid lines in black, or in white for a selected unit, with an outline square at
/// the middle of an area guard or attack move leg (0x63C690). The second is an animated line two
/// pixels thick in the owner's color, dim before the plan runs and bright once it does, with a
/// box holding that order's cursor on such a leg (0x63CAE0). The third is a square at each
/// destination. A leg shorter than 37 pixels gets no box. The dashes march with the wall clock
/// (timeGetTime), which only moves the picture and never the game state.
/// </remarks>
void Tactical::Draw_Planned_Orders(void)
{
	if (Debug_Map || !Map.IsPlanningMode) {
		return;
	}

	std::vector<Leg> legs;
	Collect_Planned_Legs(*this, legs);
	Draw_Planned_Legs(legs);
}


/// <summary>
/// Draws a mind control link from each controller to every unit it holds, while either one is
/// selected and for MindControlAttackLineFrames after the capture (CaptureManagerClass::DrawLinks,
/// 0x472160). Each link starts at the controller's firing point for burst index -1 - (node % 5),
/// and ends LeptonMindControlOffset above the unit. The newest link is drawn first.
/// </summary>
void Tactical::Draw_Mind_Control_Links(void)
{
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass const * techno = Technos[index];
		if (!techno->CaptureManager || techno->CaptureManager->Controlled_Count() == 0 || techno->IsInLimbo || !techno->CaptureManager->Is_Link_Visible_To(PlayerPtr)) {
			continue;
		}
		CaptureManagerClass const & manager = *techno->CaptureManager;
		RGBClass const rgb = House_Display_RGB(techno->House);
		for (int node = manager.Controlled_Count() - 1; node >= 0; node--) {
			TechnoClass const * unit = manager.Controlled(node);
			if (unit == NULL || unit->IsInLimbo || (!techno->IsSelected && !unit->IsSelected && !manager.Is_Link_Shown(node))) {
				continue;
			}
			Coord from = techno->Turret_Coord(-1 - (node % 5));
			Coord to = unit->PositionCoord;
			to.Z += unit->TClass->LeptonMindControlOffset;
			Draw_Mind_Control_Link(from, to, rgb);
		}
	}
}


/// <summary>
/// Draws one mind control link as an arc (CaptureManagerClass::DrawLink, 0x704E40). The arc is
/// 32 segments long. Its height is 512 leptons above the straight line at the middle and zero at
/// both ends. A band of segments brightens toward white and moves from the controller toward the
/// unit as time passes. Both ends get a 3x3 square, drawn in the plain house color.
/// </summary>
/// <param name="from">The controller's firing point, in leptons.</param>
/// <param name="to">The unit's point to link to, in leptons, already lifted above its center.</param>
/// <param name="rgb">The house color the link is drawn in.</param>
void Tactical::Draw_Mind_Control_Link(Coord const & from, Coord const & to, RGBClass const & rgb)
{
	int const color = DSurface::Build_Hicolor_Pixel(rgb);

	Point2D start;
	Point2D end;
	Coord_To_Pixel(from, start);
	Coord_To_Pixel(to, end);
	LogicalSurface->Fill_Rect(TacticalRect, Rect(start - Point2D(2, 2), 3, 3), color);
	LogicalSurface->Fill_Rect(TacticalRect, Rect(end - Point2D(2, 2), 3, 3), color);

	// The band advances 8 index units per 16 ms, and each segment is 8 index units apart.
	unsigned const phase = (timeGetTime() >> 4) << 3;
	Point2D previous_pixel = start;
	for (int step = 1; step <= 32; step++) {
		// Step k sits k/32 of the way to the unit. Integer division truncates toward zero, as gamemd's
		// shifts do. The height uses u = (k - 16) / 16, which is exact in double precision.
		Coord point((from.X * (32 - step) + to.X * step) / 32, (from.Y * (32 - step) + to.Y * step) / 32, 0);
		double const u = (step - 16) * 0.0625;
		point.Z = int((from.Z * (32 - step) + to.Z * step) / 32 + 512.0 * (1.0 - u * u));

		Point2D pixel;
		Coord_To_Pixel(point, pixel);

		RGBClass segment = rgb;
		unsigned const band = (8u * step - phase) & 0x1f8u;
		if (band != 0 && band <= 0xf8) {
			// Blends the channel toward 255 by band / 256, as gamemd's color blend (0x6612C0) does.
			segment = Planned_Blend(rgb, RGBClass(255, 255, 255), int(band));
		}
		LogicalSurface->Draw_Line(TacticalRect, previous_pixel, pixel, DSurface::Build_Hicolor_Pixel(segment));

		previous_pixel = pixel;
	}
}


/// <summary>
/// Draws the cell occupier and object list links.
/// This routine is a debugging aid that joins each cell to the object occupying it, on the
/// ground and on any bridge above it, and chains together the objects that share a cell.
/// </summary>


void Tactical::Debug_Draw_Occupier_Links(void)
{
	Map.Reset_Iterator();
	CellClass *cellptr = Map.Iterate();
	int ocolor1 = DSurface::Build_Hicolor_Pixel(255, 255, 0);
	int lcolor = DSurface::Build_Hicolor_Pixel(255, 0, 255);
	int ocolor2 = DSurface::Build_Hicolor_Pixel(0, 255, 255);
	while (cellptr != NULL) {
		ObjectClass *object;

		/*
		 * Join the cell to whatever stands on the ground within it...
		 */
		object = cellptr->Cell_Occupier(false);
		if (object != NULL) {
			Coord coord1 = cellptr->Cell_Coord();
			Point2D start;
			Coord_To_Pixel(coord1, start);
			Coord coord2 = object->Center_Coord();
			Point2D end;
			Coord_To_Pixel(coord2, end);
			Rect rect(start - Point2D(1, 1), 3, 3);
			LogicalSurface->Fill_Rect(TacticalRect, rect, ocolor1);
			LogicalSurface->Draw_Line(TacticalRect, start, end, ocolor1);
		}

		/*
		 * ...and to whatever stands on the bridge deck above it.
		 */
		object = cellptr->Cell_Occupier(true);
		if (object != NULL) {
			Coord coord1 = cellptr->Cell_Coord();
			Point2D start;
			Coord_To_Pixel(coord1, start);
			start.Y -= CELL_PIXEL_H;
			Coord coord2 = object->Center_Coord();
			Point2D end;
			Coord_To_Pixel(coord2, end);
			Rect rect(start - Point2D(1, 1), 3, 3);
			LogicalSurface->Fill_Rect(TacticalRect, rect, ocolor2);
			LogicalSurface->Draw_Line(TacticalRect, start, end, ocolor2);
		}
		cellptr = Map.Iterate();
	}

	/*
	 * Chain together the objects that share a cell.
	 */
	for (int i = Objects.Count() - 1; i >= 0; i--) {
		ObjectClass *object = Objects[i];
		if (object->Next != NULL) {
			Coord coord1 = object->Center_Coord();
			Point2D start;
			Coord_To_Pixel(coord1, start);
			Coord coord2 = object->Next->Center_Coord();
			Point2D end;
			Coord_To_Pixel(coord2, end);
			LogicalSurface->Draw_Line(TacticalRect, start, end, lcolor);
		}
	}
}


/// <summary>
/// Draws the occupation flags of the visible cells.
/// This routine is a debugging aid that plots a small block for each occupation bit a cell
/// carries, both for the ground and for any bridge deck above it.
/// </summary>
void Tactical::Debug_Draw_Occupation_Flags(void)
{
	Map.Reset_Iterator();
	CellClass *cellptr = Map.Iterate();
	int color = DSurface::Build_Hicolor_Pixel(255, 255, 0);
	while (cellptr != NULL) {
		Rect render = cellptr->Cell_Render_Rect();
		Rect inter = Intersect(render, TacticalRect);
		if (inter.Is_Valid()) {
			Coord coord = cellptr->Cell_Coord();
			Point2D abspixel = Coord_To_Pixel_Absolute(coord);

			Rect rect(Point2D(0, TacticalRect.Y) + (abspixel - Point2D(TacPixelX + 2, TacPixelY + 2)), 4, 4);

			/*
			 * The occupation bits of the ground...
			 */
			if (cellptr->Flag.Occupy.NE) {
				LogicalSurface->Fill_Rect(rect + Point2D(10, 0), color);
			}
			if (cellptr->Flag.Occupy.SE) {
				LogicalSurface->Fill_Rect(rect + Point2D(0, 6), color);
			}
			if (cellptr->Flag.Occupy.SW) {
				LogicalSurface->Fill_Rect(rect + Point2D(-10, 0), color);
			}
			if (cellptr->Flag.Occupy.Building || cellptr->Flag.Occupy.Monolith || cellptr->Flag.Occupy.Vehicle) {
				LogicalSurface->Fill_Rect(rect, color);
			}

			/*
			 * ...and those of the bridge deck above it, plotted a level higher.
			 */
			if (cellptr->BridgeFlag.Occupy.NE) {
				LogicalSurface->Fill_Rect(rect + Point2D(10, -(CELL_PIXEL_H / 4) * BRIDGE_CELL_HEIGHT), color);
			}
			if (cellptr->BridgeFlag.Occupy.SE) {
				LogicalSurface->Fill_Rect(rect + Point2D(0, 6 - (CELL_PIXEL_H / 4) * BRIDGE_CELL_HEIGHT), color);
			}
			if (cellptr->BridgeFlag.Occupy.SW) {
				LogicalSurface->Fill_Rect(rect + Point2D(-10, -(CELL_PIXEL_H / 4) * BRIDGE_CELL_HEIGHT), color);
			}
			if (cellptr->BridgeFlag.Occupy.Building || cellptr->BridgeFlag.Occupy.Monolith || cellptr->BridgeFlag.Occupy.Vehicle) {
				LogicalSurface->Fill_Rect(rect + Point2D(0, -(CELL_PIXEL_H / 4) * BRIDGE_CELL_HEIGHT), color);
			}
		}
		cellptr = Map.Iterate();
	}
}


/// <summary>
/// Draws a depth shaded line between two world coordinates.
/// This routine converts both endpoints into screen pixels and hands them to the surface's
/// depth shaded line drawer, so the line is hidden where terrain stands in front of it.
/// </summary>
/// <param name="color">The raw color value to draw the line with.</param>
bool Tactical::Draw_3D_Line(Coord const & coord1, Coord const & coord2, int color, bool write_depth)
{
	Point2D start;
	Coord_To_Pixel(coord1, start);
	Point2D end;
	Coord_To_Pixel(coord2, end);

	LogicalSurface->Draw_Depth_Shaded_Line(TacticalRect, start, end, color,
		14 - Z_Lepton_To_Pixel(coord1.Z), 14 - Z_Lepton_To_Pixel(coord2.Z), write_depth);
	return(true);
}


ClassID Tactical::Class_ID(void) const
{
	return(ClassID_TacticalMapClass);
}


/// <summary>
/// Lists the members the tactical map carries.
/// </summary>
/// <param name="stream">The stream carrying the members.</param>
void Tactical::Serialize(SaveStreamClass & stream)
{
	BASECLASS::Serialize(stream);

	// The view is the player's and drawing moves it on, so it is no part of the game state.
	if (stream.Is_Steady()) {
		return;
	}

	// The caption is saved as UTF-16 code units, so the layout is the same on every platform.
	char16_t caption[ARRAY_SIZE(ScreenText)] = {};
	if (stream.Is_Saving()) {
		UTF16::From_Wide(ScreenText, caption);
	}
	stream.Serialize(caption);
	if (stream.Is_Loading() && !stream.Was_Error()) {
		UTF16::To_Wide(caption, ScreenText);
	}
	stream.Serialize(CaptionStyle);
	stream.Serialize(LastAIFrame);
	stream.Serialize(field_58);
	stream.Serialize(field_59);
	stream.Serialize(TacPixelX);
	stream.Serialize(TacPixelY);
	stream.Serialize(LastTacPixelX);
	stream.Serialize(LastTacPixelY);
	stream.Serialize(ZoomFactor);
	// SelectableObjects -- the click list is built afresh by the next render pass.
	stream.Serialize(MoveFrom);
	stream.Serialize(MoveTo);
	stream.Serialize(MoveSpeed);
	stream.Serialize(MoveFactor);
	stream.Serialize(CellRedraw);
	stream.Serialize(TacticalCoord);
	stream.Serialize(LastTacticalCoord);
	stream.Serialize(DesiredTacticalCoord);
	stream.Serialize(IsFirstRender);
	stream.Serialize(IsToRedraw);
	stream.Serialize(UnusedBool);
	stream.Serialize(VisibleCellRect);
	stream.Serialize(RubberBandStart);
	stream.Serialize(RubberBandEnd);
	stream.Serialize(WaypointAnimCounter);
	stream.Serialize(WaypointAnimTimer);
	// CoordToPixelMatrix -- the isometric projections, built from constants as the map is
	// constructed.
	// PixelToCoordMatrix
	// DirtyAreas -- redraw work outstanding for the running session rather than state the map
	// owns.
	// ShadowControls
}


static void Format_Timer_Line(char * buffer, std::size_t size, char const * label, int seconds)
{
	if (seconds >= 3600) {
		std::snprintf(buffer, size, "%s  %d:%02d:%02d", label, seconds / 3600, (seconds / 60) % 60, seconds % 60);
	} else {
		std::snprintf(buffer, size, "%s  %02d:%02d", label, seconds / 60, seconds % 60);
	}
}


/// <summary>
/// Writes the line of the mission timer, in the form a trigger action chose for it.
/// </summary>
static void Format_Mission_Timer_Line(char * buffer, std::size_t size, char const * label, int seconds)
{
	using LookType = ScenarioClass::MissionTimerLookType;
	LookType const & look = Scen->MissionTimerLook;
	int const other_way = look.Base - seconds;

	switch (look.Form) {
		case LookType::PERCENT: {
			int const part = look.IsReversed ? seconds : other_way;
			std::snprintf(buffer, size, "%s  %.2f%%", label, look.Base > 0 ? part * 100.0 / look.Base : 100.0);
			break;
		}

		case LookType::SECONDS:
			std::snprintf(buffer, size, "%s  %d", label, look.IsReversed ? other_way : seconds);
			break;

		case LookType::LOCAL_VARIABLE:
		case LookType::GLOBAL_VARIABLE: {
			int value = 0;
			Scen->Fetch_Variable(look.Form == LookType::GLOBAL_VARIABLE, look.Base, value);
			std::snprintf(buffer, size, "%s  %d", label, value);
			break;
		}

		default:
			Format_Timer_Line(buffer, size, label, look.IsReversed ? other_way : seconds);
			break;
	}
}


/// <summary>
/// Gives where the timer list stands, from the HUD layout's timers element with the default settings. The timers are
/// screen-space text at a fixed size, not part of the zoomed battlefield. The modern interface's build panel covers the
/// bottom right, so its list stands in the bottom left above the command bar instead.
/// </summary>
Tactical::SuperTimerLayout Tactical::Super_Timer_Layout(void)
{
	HudLayoutInput input;
	input.Modern = Modern_Interface();
	// The classic layout counts the sidebar, which the visible map leaves out.
	int const side = input.Modern ? 0 : SidebarClass::SIDE_WIDTH;
	input.Width = VisibleRect.Width + side;
	input.Height = VisibleRect.Height;
	HudLayoutClass layout(input);

	bool const right = Hud_Placement_Rule(HUD_TIMERS, input.Modern).X.Edge == HudEdge::END;
	int const x = layout.Anchor(HUD_TIMERS, false);
	int const bottom = layout.Anchor(HUD_TIMERS, true);
	return(SuperTimerLayout{right, right ? input.Width - side - x : x, input.Height - bottom, HUD_TIMER_LINE_HEIGHT});
}


/// <summary>
/// Lists the countdown of every ShowTimer superweapon a house holds, where SW.TimerVisibility lets the player see it, one line each in the owner's colors, as "name  minutes:seconds", with hours
/// in front once there are any (TacticalClass::DrawTimer, 0x6D4B50). Weapons
/// of passive houses are left out, as is a suspended weapon that is still fully uncharged in a
/// campaign. The mission timer leads the list, and each house in a power blackout ends it with the time left.
/// </summary>
std::vector<Tactical::SuperTimerLine> Tactical::Super_Timer_Lines(void) const
{
	std::vector<SuperTimerLine> lines;

	/*
	**	The mission timer leads the list, under the label a trigger action gave it, and turns red
	**	once it runs down to the warning time.
	*/
	if (Scen->MissionTimer.Is_Active() && PlayerPtr != NULL) {
		int const seconds = Timer_Seconds(Scen->MissionTimer);
		std::string const label = Scen->MissionTimerText[0] != '\0' ? StringTable.Find_UTF8(Scen->MissionTimerText) : std::string();
		char buffer[160];
		Format_Mission_Timer_Line(buffer, sizeof(buffer), label.c_str(), seconds);
		bool const urgent = (int)Scen->MissionTimer < TICKS_PER_MINUTE * Rule->TimerWarning;
		ColorScheme * scheme = urgent ? Fetch_Scheme_By_Name("Red") : NULL;
		if (scheme == NULL) scheme = ColorSchemes[House_Display_Scheme(PlayerPtr)];
		lines.push_back({buffer, scheme});
	}

	// The lines of a weapon with a higher ShowTimer.Priority come first.
	struct WeaponLine
	{
		int Priority;
		SuperTimerLine Line;
	};
	std::vector<WeaponLine> weapons;
	for (int h = 0; h < Houses.Count(); h++) {
		HouseClass * house = Houses[h];
		if (house == NULL || house->Class->IsMultiplayPassive) continue;
		for (int s = 0; s < house->SuperWeapon.Count(); s++) {
			SuperClass const * super = house->SuperWeapon[s];
			if (super == NULL || !super->Is_Present() || super->Class == NULL || !super->Class->IsShowTimer || super->Class->PhobosKeys.IsWeedUsed) continue;
			if (!super->Is_Timer_Visible_To(PlayerPtr)) continue;
			int const left = super->Control;
			if (super->Is_Suspended() && Session.Type == GAME_NORMAL && left == super->Get_Recharge_Time()) continue;

			int const seconds = Timer_Seconds(left);
			char buffer[96];
			char const * name = super->Class->Full_Name() != NULL && super->Class->Full_Name()[0] != '\0' ? super->Class->Full_Name() : super->Class->Name();
			if (super->Class->InterfaceKeys.IsTimerPercentage.value_or(Rule->InterfaceKeys.Visual.IsTimerPercentage)) {
				int const whole = super->Get_Recharge_Time();
				std::snprintf(buffer, sizeof(buffer), "%s  %.2f%%", name, whole > 0 ? std::min((whole - left) * 100.0 / whole, 100.0) : 100.0);
			} else {
				Format_Timer_Line(buffer, sizeof(buffer), name, seconds);
			}
			// A ready weapon's timer blinks once a second between the house colour and a grey (the original blinks
			// between the house colour and a palette entry of its scheme).
			ColorScheme * scheme = ColorSchemes[House_Display_Scheme(house)];
			// TimerBlinkColorScheme (Phobos) names another scheme.
			std::string const & blink = Rule->PhobosKeys.TimerBlinkScheme;
			ColorScheme * const grey = Fetch_Scheme_By_Name(blink.empty() ? "Grey" : blink.c_str());
			if (left <= 0 && ((Frame / TICKS_PER_SECOND) & 1) && grey != NULL) {
				scheme = grey;
			}
			weapons.push_back({super->Class->InterfaceKeys.TimerPriority, {buffer, scheme}});
		}
	}
	std::ranges::stable_sort(weapons, std::ranges::greater(), &WeaponLine::Priority);
	for (WeaponLine const & weapon : weapons) {
		lines.push_back(weapon.Line);
	}

	// A house in a power blackout shows the time left to every player, above the superweapons (gamemd 0x6D4A7E).
	for (int h = 0; h < Houses.Count(); h++) {
		HouseClass const * house = Houses[h];
		if (house != NULL && house->Is_Power_Blackout()) {
			char buffer[96];
			Format_Timer_Line(buffer, sizeof(buffer), Fetch_String_UTF8("MSG:BlackoutTimer").c_str(), Timer_Seconds(house->PowerBlackout));
			lines.push_back({buffer, ColorSchemes[House_Display_Scheme(house)]});
		}
	}

	return(lines);
}


/// <summary>
/// Draws the timer list on the screen surface, the first line lowest. In the modern interface each line has a dark plate
/// behind it, in the color of the panel's wells, so it reads over light ground.
/// </summary>
void Tactical::Draw_Super_Timers(void)
{
	Rect const screen = LogicalSurface->Get_Rect();
	SuperTimerLayout const layout = Super_Timer_Layout();
	TextPrintType const align = layout.Right ? TPF_RIGHT : TextPrintType(0);
	bool const has_plates = Modern_Interface();
	int line = 0;
	for (SuperTimerLine const & timer : Super_Timer_Lines()) {
		int const x = layout.Right ? screen.Width - layout.Inset : layout.Inset;
		Point2D const at(x, screen.Height - layout.Bottom - layout.LineHeight * (line + 1));
		if (has_plates) {
			int const width = Font_From_TPF(TPF_EFNT)->String_Pixel_Width(timer.Text.c_str());
			Rect const plate(layout.Right ? x - width - HUD_TIP_PADDING : x - HUD_TIP_PADDING, at.Y, width + HUD_TIP_PADDING * 2, layout.LineHeight);
			LogicalSurface->Fill_Rect(Intersect(plate, screen), DSurface::Build_Hicolor_Pixel(Hud_Well_Color()));
		}
		Simple_Text_Print(timer.Text.c_str(), *LogicalSurface, screen, at, timer.Scheme, 0, (TextPrintType)(align | TPF_EFNT | TPF_FULLSHADOW), 1);
		line++;
	}
}


/*
**	The chronoshift screen effect a trigger action can start, as Yuri's Revenge draws it. The
**	picture as it stood at the start is twirled into a swirl that grows stronger and whitens over
**	the frames the action gives. The view then stays white for 45 frames. The picture as it then
**	stands is twirled back, unwinding and clearing from white over the same frames. The input is
**	locked while the effect runs, unless it was locked already. The effect is not saved.
*/
static int ChronoEffectStart = -1;
static int ChronoEffectFrames = 0;
static int const CHRONO_EFFECT_HOLD = 45;

// The picture the swirl is drawn from: the scene before the white, then the scene after it.
static std::unique_ptr<DSurface> ChronoPicture;
static int ChronoPictureTaken = 0;

// True when the effect locked the input and must unlock it when it ends.
static bool ChronoLockedInput = false;

// The looping sound of the swirl that is playing: the first swirl's, then the second's.
static AudioHandle ChronoSound;


/// <summary>
/// Starts the chronoshift screen effect, with the fades lasting the number of frames given.
/// </summary>
/// <param name="frames">How many frames each fade lasts; none or less does nothing.</param>
void Start_Chrono_Screen_Effect(int frames)
{
	if (frames <= 0) {
		return;
	}
	if (ChronoEffectStart < 0 && !Scen->IsInputLocked) {
		Lock_Scenario_Input();
		ChronoLockedInput = true;
	}
	ChronoEffectStart = Frame;
	ChronoEffectFrames = frames;
	ChronoPictureTaken = 0;
	if (Rule->LetsDoTheTimeWarpOutAgain != VOC_NONE) {
		Sound_Effect(Rule->LetsDoTheTimeWarpOutAgain, 1.0f, SOUND_PAN_CENTER, &ChronoSound);
	}
	Scripted_View_Zoom(true);
	// The radar lifts the block once the effect has ended.
	Block_Speech();
}


/// <summary>
/// Tells whether the chronoshift screen effect is running at the current frame. It runs from the
/// frame it started until the second fade ends, so the answer does not depend on it being drawn.
/// </summary>
bool Chrono_Screen_Effect_Is_Running(void)
{
	if (ChronoEffectStart < 0 || Frame < ChronoEffectStart) {
		return false;
	}
	return Frame - ChronoEffectStart < ChronoEffectFrames * 2 + CHRONO_EFFECT_HOLD;
}


bool Chrono_Screen_Effect_Locks_Input(void)
{
	return(ChronoLockedInput);
}


/// <summary>
/// Ends the chronoshift screen effect and returns the input to the player if the effect took it.
/// </summary>
static void End_Chrono_Screen_Effect(void)
{
	ChronoEffectStart = -1;
	ChronoPicture.reset();
	ChronoPictureTaken = 0;
	ChronoSound.End_Looping();
	ChronoSound.Clear();
	if (ChronoLockedInput) {
		ChronoLockedInput = false;
		Unlock_Scenario_Input();
		Release_Scene_View_Zoom();
	}
}


/// <summary>
/// Drops an effect that is still running when its scenario is cleared. The input lock and the zoom go with the scenario.
/// </summary>
void Forget_Chrono_Screen_Effect(void)
{
	ChronoLockedInput = false;
	End_Chrono_Screen_Effect();
}


/// <summary>
/// Copies the scene now on the logical surface, for the swirl to be drawn from.
/// </summary>
static void Take_Chrono_Picture(void)
{
	if (!ChronoPicture || ChronoPicture->Get_Width() != LogicalSurface->Get_Width() || ChronoPicture->Get_Height() != LogicalSurface->Get_Height()) {
		ChronoPicture = std::make_unique<DSurface>(LogicalSurface->Get_Width(), LogicalSurface->Get_Height());
	}
	ChronoPicture->Blit_From(*LogicalSurface);
}


/// <summary>
/// Draws the picture twirled into a swirl of the strength the count gives, with each pixel blended
/// toward white by the count out of the total. Only TacticalRect, the map view, is swirled; the rest of
/// the surface keeps the scene drawn before the swirl. Nothing is drawn when a surface is not 16 bits deep.
/// </summary>
static void Draw_Chrono_Swirl(Surface & dest, Surface const & picture, int count, int total)
{
	if (dest.Bytes_Per_Pixel() != 2 || picture.Bytes_Per_Pixel() != 2 || picture.Get_Width() != dest.Get_Width() || picture.Get_Height() != dest.Get_Height()) {
		return;
	}

	// The map surfaces share TacticalRect's coordinates while the map is zoomed, so one rect serves both.
	Rect const area = Intersect(TacticalRect, dest.Get_Rect());
	int const width = area.Width;
	int const height = area.Height;
	if (width <= 0 || height <= 0 || total <= 0) {
		return;
	}

	// The centre and the radius come from the halves of the area, rounded down as the original does.
	double const cx = width / 2;
	double const cy = height / 2;
	double const radius2 = cx * cx + cy * cy;
	double const strength = 0.001 * count * (count + 1);
	int const alpha = std::clamp(count * 255 / total, 0, 255);

	struct ChannelType {
		int Shift;
		int Max;
	};
	ChannelType const channel[3] = {
		{DSurface::RedRight, (1 << (8 - DSurface::RedLeft)) - 1},
		{DSurface::GreenRight, (1 << (8 - DSurface::GreenLeft)) - 1},
		{DSurface::BlueRight, (1 << (8 - DSurface::BlueLeft)) - 1}};

	SurfaceLock picture_lock(picture);
	SurfaceLock dest_lock(dest);
	char const * spixels = picture_lock.As<char const>();
	char * dpixels = dest_lock.As<char>();
	if (spixels != NULL && dpixels != NULL) {
		for (int y = 0; y < height; y++) {
			double const dy = y - cy;
			unsigned short * drow = (unsigned short *)(dpixels + (area.Y + y) * dest.Stride()) + area.X;
			for (int x = 0; x < width; x++) {
				double const dx = x - cx;
				double angle = (1.0 - (dx * dx + dy * dy) / radius2) * 5.0;
				angle = angle * angle * strength;
				double const s = Sim_Sin(angle);
				double const c = Sim_Cos(angle);

				int const sx = std::clamp((int)std::floor(s * dx + c * dy + cx + 0.5), 0, width - 1);
				int const sy = std::clamp((int)std::floor(s * dy - c * dx + cy + 0.5), 0, height - 1);
				unsigned short const source = ((unsigned short const *)(spixels + (area.Y + sy) * picture.Stride()))[area.X + sx];

				int pixel = 0;
				for (int index = 0; index < 3; index++) {
					int const value = (source >> channel[index].Shift) & channel[index].Max;
					pixel |= (value + (((channel[index].Max - value) * alpha) >> 8)) << channel[index].Shift;
				}
				drow[x] = (unsigned short)pixel;
			}
		}
	}
}


/// <summary>
/// Ends the chronoshift screen effect when its time is up. This is done once a game frame, so the player gets the input back even
/// when no picture is drawn.
/// </summary>
void Chrono_Screen_Effect_AI(void)
{
	// A scenario restarts the frame count, which leaves a leftover start in the future.
	if (ChronoEffectStart >= 0 && !Chrono_Screen_Effect_Is_Running()) {
		End_Chrono_Screen_Effect();
	}
}


/// <summary>
/// Draws the chronoshift screen effect over the frame while it runs: the swirl of the scene
/// before, the white, and the swirl of the scene after.
/// </summary>
void Tactical::Draw_Chrono_Screen_Effect(void)
{
	Chrono_Screen_Effect_AI();
	if (!Chrono_Screen_Effect_Is_Running()) {
		return;
	}

	int const fade = ChronoEffectFrames;
	int const t = Frame - ChronoEffectStart;

	if (t < fade) {
		if (ChronoPictureTaken != 1) {
			Take_Chrono_Picture();
			ChronoPictureTaken = 1;
		}
		Draw_Chrono_Swirl(*LogicalSurface, *ChronoPicture, t, fade);
	} else if (t < fade + CHRONO_EFFECT_HOLD) {
		LogicalSurface->Fill_Rect_Trans(TacticalRect, RGBClass(255, 255, 255), 100);
	} else {
		if (ChronoPictureTaken != 2) {
			Take_Chrono_Picture();
			ChronoPictureTaken = 2;
			ChronoSound.End_Looping();
			if (Rule->LetsDoTheTimeWarpInAgain != VOC_NONE) {
				Sound_Effect(Rule->LetsDoTheTimeWarpInAgain, 1.0f, SOUND_PAN_CENTER, &ChronoSound);
			}
		}
		Draw_Chrono_Swirl(*LogicalSurface, *ChronoPicture, fade - (t - fade - CHRONO_EFFECT_HOLD), fade);
	}
}


/// <summary>
/// Draws the laser line from each airstrike designator to the structure its airstrike marks
/// (TacticalClass::Render, 0x6D47FB). Every player sees every line, whatever the shroud, fog or
/// owner, except in planning mode. The structure's end moves up to 15 leptons in X and Z on the
/// wall clock, to a new place every 128 ms, and each line takes its brightness from the
/// non-critical generator every time it is drawn, so drawing never touches the game's random numbers.
/// With the airstrike recharge cue on, a designator of the player's that lases a target its recharging
/// airstrike refuses gets a steady red line to that target; gamemd draws none.
/// </summary>
void Tactical::Draw_Airstrike_Lines(void)
{
	constexpr int AIRSTRIKE_RECHARGE_LINE_BRIGHTNESS = 200;

	if (Map.IsPlanningMode) {
		return;
	}
	bool const recharge_cue = Show_Airstrike_Recharge_Cue();
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass const * techno = Technos[index];
		TechnoClass const * target = techno->AirstrikeMarkedTarget;
		if (target == NULL && (!recharge_cue || !techno->Shows_Airstrike_Recharge_Line())) {
			continue;
		}
		unsigned tick = timeGetTime() >> 7;
		int brightness = 0;
		bool const pinned = AutoTest_Airstrike_Line_Pin(tick, brightness);
		if (target == NULL) {
			target = techno->TarCom->As_TechnoClass();
			brightness = AIRSTRIKE_RECHARGE_LINE_BRIGHTNESS;
		} else if (!pinned) {
			brightness = Sim_Random_Pick(190, 270);
		}
		Coord to = target->Center_Coord();
		to.X = int(Gamemd_Cosine(tick * 0.37) * 15.0 + to.X);
		to.Z = int(Gamemd_Sine(double(tick)) * 15.0 + to.Z);
		Draw_Airstrike_Line(techno->Turret_Coord(0), to, brightness, Airstrike_Line_Color(*techno->TClass));
	}
}


/// <summary>
/// Draws one airstrike laser line (0x705860): three pixels wide, in four quarters that fade from
/// the designator toward the target. A small solid red dot marks the target end when
/// it is higher on the screen than the designator's end. The line is hidden where the depth buffer
/// holds something nearer; the dot is not.
/// </summary>
/// <param name="from">The designator's firing point for weapon 0, in leptons.</param>
/// <param name="to">The point on the target the line ends at, in leptons.</param>
/// <param name="brightness">Up to 255 draws the line in red at that brightness; 256 to 270 turns it orange.</param>
/// <param name="color">The color of the line and the dot (Phobos). One that is not red goes from 745 to 1000 thousandths of itself.</param>
void Tactical::Draw_Airstrike_Line(Coord const & from, Coord const & to, int brightness, RGBClass const & color)
{
	Point2D start;
	Point2D end;
	Coord_To_Pixel(from, start);
	Coord_To_Pixel(to, end);

	int const over = brightness - 256;
	bool const is_red = color.Get_Red() == 255 && color.Get_Green() == 0 && color.Get_Blue() == 0;
	int const share = 745 + (std::clamp(brightness, 190, 270) - 190) * 255 / 80;
	RGBClass const rgb = !is_red ? RGBClass(color.Get_Red() * share / 1000, color.Get_Green() * share / 1000, color.Get_Blue() * share / 1000) : over < 0 ? RGBClass(brightness, 0, 0) : RGBClass(255, 110 * over / 14, 30 * over / 14);

	if (end.Y < start.Y) {
		int const dot = DSurface::Build_Hicolor_Pixel(color);
		LogicalSurface->Fill_Rect(TacticalRect, Rect(end.X - 2, end.Y, 4, 2), dot);
		LogicalSurface->Fill_Rect(TacticalRect, Rect(end.X - 1, end.Y - 1, 2, 4), dot);
	}

	unsigned const pixel = DSurface::Build_Hicolor_Pixel(rgb);
	Point2D const delta = end - start;
	Point2D const side = std::abs(delta.X) > std::abs(delta.Y) ? Point2D(0, 1) : Point2D(1, 0);
	int const start_depth = -32 - Z_Lepton_To_Pixel(from.Z);
	int const depth_delta = (-32 - Z_Lepton_To_Pixel(to.Z)) - start_depth;
	Point2D previous = start;
	int previous_depth = start_depth;
	for (int quarter = 1; quarter <= 4; quarter++) {
		Point2D const next = start + Point2D(delta.X * quarter / 4, delta.Y * quarter / 4);
		// gamemd adds each quarter's whole depth offset to the last quarter's end, so the depth runs on to 2.5 times the span.
		int const next_depth = previous_depth + depth_delta * quarter / 4;
		int const core_fade = 255 - (255 * (quarter - 1)) / 4;
		int const side_fade = 125 - 25 * quarter;
		LogicalSurface->Draw_Depth_Shaded_Line(TacticalRect, previous, next, pixel, previous_depth, next_depth, false, true, core_fade);
		LogicalSurface->Draw_Depth_Shaded_Line(TacticalRect, previous + side, next + side, pixel, previous_depth, next_depth, false, true, side_fade);
		LogicalSurface->Draw_Depth_Shaded_Line(TacticalRect, previous - side, next - side, pixel, previous_depth, next_depth, false, true, side_fade);
		previous = next;
		previous_depth = next_depth;
	}
}


/// <summary>
/// Marks each visible object that a building screens from view (FUN_0070F1D0, called from
/// TechnoClass::Update, 0x6F9E50). With a Behind animation in the rules, its frames are drawn
/// over the object, and only while the ShowHidden option is on. Without one, blinking corner
/// brackets are drawn around the object instead.
/// </summary>
void Tactical::Draw_Hidden_Markers(void)
{
	AnimTypeClass const * behind = Rule->Behind;
	if (behind != NULL && !Options.ShowHidden) {
		return;
	}

	ShapeSet const * shapes = NULL;
	if (behind != NULL) {
		shapes = (ShapeSet const *)behind->Get_Image_Data();
		if (shapes == NULL) {
			return;
		}
	}

	// The original's second bracket colour is not recovered; white stands in for it.
	int const color = NormalDrawer->Convert_Pixel(12);
	int const highlight = NormalDrawer->Convert_Pixel(WHITE);

	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass const * techno = Technos[index];
		if (!techno->Is_Hidden_Behind_Building() || !techno->Is_Decoration_Visible()) {
			continue;
		}
		if (techno->RTTI != RTTI_BUILDING && Scen->Special.IsFogOfWar && Map.Is_Fogged(techno->PositionCoord)) {
			continue;
		}
		Point2D center;
		if (!Coord_To_Pixel(techno->Center_Coord(), center)) {
			continue;
		}

		if (shapes != NULL) {
			// The frames repeat from LoopStart to LoopEnd, as the looping animation would play them.
			int const loop = std::max(behind->LoopEnd - behind->LoopStart, 1);
			int const frame = behind->Start + behind->LoopStart + (Frame / std::max(behind->Delay, 1)) % loop;
			Draw_Shape(*LogicalSurface, *AnimDrawer, shapes, frame, center, TacticalRect, ShapeFlags_Type(SHAPE_CENTER|SHAPE_WIN_REL|SHAPE_ALPHA));
			continue;
		}

		// The brackets grow every eight frames; a second copy is drawn one pixel down and to the right.
		int const outer = (Frame & 8) ? 12 : 10;
		int const inner = (Frame & 8) ? 8 : 6;
		for (int pass = 0; pass < 2; pass++) {
			int const pen = (pass == 0) ? color : highlight;
			int const x = center.X + pass;
			int const y = center.Y + pass;
			for (int sx = -1; sx <= 1; sx += 2) {
				for (int sy = -1; sy <= 1; sy += 2) {
					Point2D const corner(x + sx * outer, y + sy * outer);
					LogicalSurface->Draw_Line(TacticalRect, corner, Point2D(x + sx * inner, corner.Y), pen);
					LogicalSurface->Draw_Line(TacticalRect, corner, Point2D(corner.X, y + sy * inner), pen);
				}
			}
		}
	}
}


namespace {

bool Is_Working_Psychic_Detector(BuildingClass const & building)
{
	return(building.House == PlayerPtr && building.Class->PsychicDetectionRadius > 0 && !building.IsInLimbo && building.Is_Powered_On());
}


// Can the player see this foot's order lines at all, whatever the detectors cover?
bool Is_Psychic_Candidate(FootClass const & foot)
{
	return(PlayerPtr != NULL && foot.TClass->Unit.Service.IsPsychicDetectable && !PlayerPtr->Is_Ally(foot.House) && !foot.House->Is_Player_Control() && !foot.IsInLimbo);
}


bool Psychic_Detector_Covers(BuildingClass const & detector, FootClass const & foot)
{
	AbstractClass const * const queued = foot.NavQueue.Count() > 0 ? foot.NavQueue[foot.NavQueue.Count() - 1] : foot.NavCom;
	Coord const center = detector.Center_Coord();
	int const reach = detector.Class->PsychicDetectionRadius * CELL_LEPTON_W;
	AbstractClass const * const goals[2] = {foot.TarCom, queued};
	for (AbstractClass const * goal : goals) {
		if (goal == NULL || (goal->RTTI != RTTI_CELL && !goal->Is_Techno())) {
			continue;
		}
		Coord const place = goal->Center_Coord();
		double const dx = center.X - place.X;
		double const dy = center.Y - place.Y;
		double const dz = center.Z - place.Z;
		if ((int)Sim_Sqrt(dx * dx + dy * dy + dz * dz) <= reach) {
			return(true);
		}
	}
	return(false);
}


int PsychicLinesDrawn = 0;

}


/// <summary>
/// Does one of the player's working psychic detectors cover what this enemy soldier or vehicle is
/// ordered to go to or attack (BuildingClass psychic range test, 0x43B150)? The player's allies and
/// houses the player controls are never shown. The object's target counts, and so does a foot's
/// last queued destination, or its destination when none is queued. A detector covers a place
/// within PsychicDetectionRadius cells of its center, in three dimensions.
/// </summary>
bool Tactical::Is_Psychic_Seen(FootClass const & foot)
{
	if (!Is_Psychic_Candidate(foot)) {
		return(false);
	}
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass const * detector = Buildings[index];
		if (Is_Working_Psychic_Detector(*detector) && Psychic_Detector_Covers(*detector, foot)) {
			return(true);
		}
	}
	return(false);
}


/// <summary>
/// Shows the player the orders of enemy vehicles, infantry and aircraft that a psychic detector
/// covers, by drawing each order line (Tactical::Render, 0x6D4766).
/// </summary>
void Tactical::Draw_Psychic_Lines(void)
{
	PsychicLinesDrawn = 0;

	// Most games have no detector, so the walk over every soldier and vehicle is skipped.
	static std::vector<BuildingClass const *> detectors;
	detectors.clear();
	if (PlayerPtr != NULL) {
		for (int index = 0; index < Buildings.Count(); index++) {
			if (Is_Working_Psychic_Detector(*Buildings[index])) {
				detectors.push_back(Buildings[index]);
			}
		}
	}
	if (detectors.empty()) {
		return;
	}
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass const * techno = Technos[index];
		if (!techno->Is_Foot()) {
			continue;
		}
		FootClass const & foot = *static_cast<FootClass const *>(techno);
		if (!Is_Psychic_Candidate(foot)) {
			continue;
		}
		for (BuildingClass const * detector : detectors) {
			if (Psychic_Detector_Covers(*detector, foot)) {
				foot.Draw_Order_Line(*LogicalSurface);
				PsychicLinesDrawn++;
				break;
			}
		}
	}
}


/// <summary>
/// The number of order lines the last Draw_Psychic_Lines drew.
/// </summary>
int Tactical::Psychic_Lines_Drawn(void)
{
	return(PsychicLinesDrawn);
}
