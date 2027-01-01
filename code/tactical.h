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

#pragma once

#include "abstract.h"
#include "matrix3d.h"
#include "rect.h"
#include "rgb.h"
#include "stimer.h"
#include "timer.h"

#include <memory>
#include <span>
#include <string>
#include <vector>

template<class T> class DynamicVectorClass;
class CellClass;
class ColorScheme;
class Cell;
class FootClass;
class HouseClass;
class ObjectClass;
class RGBClass;
class ShadowControlClass;
class ShapeSet;
class Surface;
struct TerrainRenderItem;

/*
 * Identifies which rendering pass Tactical::Render() should perform. A frame is composed from a
 * sequence of passes: the view is scrolled and the cached surfaces swapped (DRAW_PASS_PAN), the
 * terrain/tile/building layers are redrawn into the cached surface (DRAW_PASS_BACKGROUND), and
 * finally the dynamic objects, units and tactical overlays are drawn on top (DRAW_PASS_FOREGROUND).
 * DRAW_PASS_FULL performs every step in a single call.
 */
enum DrawPassType {
	DRAW_PASS_PAN = 0,
	DRAW_PASS_BACKGROUND = 1,
	DRAW_PASS_FOREGROUND = 2,
	DRAW_PASS_FULL = 3
};

class ShadowControlClass
{
	public:
		ShadowControlClass(void) {}
		ShadowControlClass(ShadowControlClass const & that)
		{
			Unknown1 = that.Unknown1;
			Unknown2 = that.Unknown2;
			Unknown3 = that.Unknown3;
			Unknown4 = that.Unknown4;
			Unknown5 = that.Unknown5;
			Unknown6 = that.Unknown6;
			Unknown7 = that.Unknown7;
		}

		/// Unused
		int Unknown1;
		int Unknown2;
		int Unknown3;
		int Unknown4;
		int Unknown5;
		Rect Unknown6;
		int Unknown7;
};

// Which of the objects a selection box caught stay in the selection. With CombatSelectionFirst on, unarmed objects drop out
// when the box also caught a combat unit; otherwise every object stays.
std::vector<bool> Combat_Selection_Kept(std::vector<ObjectClass *> const & caught);

struct DirtyAreaStruct
{
	/*
	 * This is the region of the tactical view that has to be redrawn, expressed in pixels
	 * relative to the upper left corner of the view.
	 */
	Rect Area;

	/*
	 * If the shroud and the alpha lighting over the area have to be refreshed as well as the
	 * terrain beneath them, then this flag will be true. An area that only needs its terrain
	 * redrawn leaves them alone, which keeps that work off the common path.
	 */
	bool IsToRefreshShroud;

	// Whether nothing but the pictures of buildings changed in the area, so that the ground below them can be a copy.
	bool IsOnlyBuildings = false;

	DirtyAreaStruct(void) : Area(0,0,0,0), IsToRefreshShroud(false) {}
	DirtyAreaStruct(Rect const & area, bool refresh_shroud, bool only_buildings = false) : Area(area), IsToRefreshShroud(refresh_shroud), IsOnlyBuildings(only_buildings) {}

	bool operator == (DirtyAreaStruct const &that) const { return(IsToRefreshShroud == that.IsToRefreshShroud && Area == that.Area); }
	bool operator != (DirtyAreaStruct const &that) const { return(IsToRefreshShroud != that.IsToRefreshShroud || Area != that.Area); }

};


class Tactical : public AbstractClass
{
		typedef AbstractClass BASECLASS;

	public:
		/*
		 * Constructors, destructors, and persistence.
		 */
		Tactical(void);
		virtual ~Tactical(void) override;

		virtual ClassID Class_ID(void) const override;

		virtual RTTIType Fetch_RTTI(void) const override {return(RTTI_TACTICALMAP);}

		virtual void Serialize(SaveStreamClass & stream) override;

		/*
		 * Per frame processing and teardown.
		 */
		virtual void AI(void) override;
		virtual void Detach(AbstractClass const * target, bool all = true) override;

		/*
		 * Coordinate conversion.
		 */
		static int Z_Lepton_To_Pixel(LEPTON lepton);
		static LEPTON Pixel_To_Z_Lepton(int pixel);

		bool Coord_To_Pixel(Coord const & coord, Point2D & pixel);
		Coord Pixel_To_Coord(Point2D const & pixel);
		Coord Pixel_To_Coord_Absolute(Point2D const & pixel);
		Cell Pixel_To_Cell(Point2D const & pixel);

		static Point2D Rectangular_To_Isometric(Point2D point);
		Point2D Coord_To_Pixel_Absolute(Coord const & coord);
		Point2D Coord_To_Pixel_Absolute(Point2D const & point);
		Point2D Pixel_To_Lepton(Point2D const & pixel);

		static void Rectangular_To_Isometric(int xin, int yin, int & xout, int & yout);
		static void Isometric_To_Rectangular(int xin, int yin, int & xout, int & yout);
		void Cell_To_Rectangular(int xin, int yin, int & xout, int & yout);
		void Cell_To_Rectangular_Centered(int xin, int yin, int & xout, int & yout);
		void Lepton_To_Map_Pixel(int xin, int yin, int & xout, int & yout);

		Cell Coord_To_Cell(Coord const & coord);

		/*
		 * View position, dimensions, and scrolling.
		 */
		void Set_View_Dimensions(Rect const & dimensions);

		void Set_Tactical_Position(Point2D const & point);
		void Set_Tactical_Position(Coord const & coord);
		Point2D Get_Tactical_Position(void);
		Point2D Get_Relative_Tactical_Position(void);

		void Tactical_Position_Limits(Point2D & minimum, Point2D & maximum);
		bool Clamp_To_Tactical_Rect(Point2D & pixel);
		Point2D Clamp_Pixel_To_Tactical(Point2D const & pixel);

		void Scroll_Map(FacingType facing, int distance);
		FacingType Scroll_Dir(FacingType dir);
		void Setup_Trigger_Scroll(Coord const & coord, int speed);

		/*
		 * Redraw registration.
		 */
		void Register_Dirty_Area(Rect area, bool refresh_shroud = false);
		void Add_Dirty_Area(Rect area, bool refresh_shroud, bool only_buildings = false);
		Point2D Drawn_Picture_Offset(void) const;
		Rect Drawn_Picture_Part(int width, int height) const;
		void Picture_Moved_To_View(Rect const & kept);
		void Register_Undrawn_Edges(bool fullredraw);
		void Reset_Dirty_Rectangles(void);
		void Register_Dirty_Buildings(Rect area);
		void Flag_Cell(CellClass & cell);

		/*
		 * Object selection and the rubber band.
		 */
		void Select_These(Rect const & rect, void (*select_callback)(ObjectClass * object) = NULL, bool (*blocked)(Point2D const & view_point) = NULL);
		ObjectClass * Get_Selectable_Object(Point2D const & point);

		bool Contains_Selectable_Buildings(Rect rect);
		void Add_Buildings_To_Selectable(Rect rect);

		bool Add_To_Selectables(ObjectClass * object, Point2D point);

		/*
		 * Records the screen area an object's body was drawn over, relative to the view, for the object
		 * entry added most recently. Entries without a recorded body are picked by their draw point only.
		 */
		void Note_Selectable_Body(ObjectClass const * object, Rect const & rect);

		void Start_Rubber_Band(Point2D const & point);
		void Modify_Rubber_Band(Point2D const & point);
		void Select_Rubber_Band(void (*select_callback)(ObjectClass * object), bool (*blocked)(Point2D const & view_point) = NULL);
		bool Rubber_Band_Catches_Any(bool (*blocked)(Point2D const & view_point) = NULL) const;
		void End_Rubber_Band(void);
		void Draw_Rubber_Band(void);
		Rect Rubber_Band_Rect(void) const;
		void Draw_Mind_Control_Links(void);
		void Draw_Mind_Control_Link(Coord const & from, Coord const & to, RGBClass const & rgb);
		void Draw_Psychic_Lines(void);
		static bool Is_Psychic_Seen(FootClass const & foot);
		static int Psychic_Lines_Drawn(void);
		void Draw_Airstrike_Lines(void);
		void Draw_Airstrike_Line(Coord const & from, Coord const & to, int brightness, RGBClass const & color = RGBClass(255, 0, 0));
		void Draw_Hidden_Markers(void);
		void Draw_Beacons(void);
		void Draw_Super_Timers(void);

		// One line of the timer list: its text and the scheme it prints in.
		struct SuperTimerLine
		{
			std::string Text;
			ColorScheme * Scheme;
		};

		// Where the list stands on a screen of the logical surface's size: Bottom pixels above the screen's bottom edge,
		// Inset pixels from its left edge, or from its right edge with the text right aligned when Right is set.
		struct SuperTimerLayout
		{
			bool Right;
			int Inset;
			int Bottom;
			int LineHeight;
		};

		std::vector<SuperTimerLine> Super_Timer_Lines(void) const;
		static SuperTimerLayout Super_Timer_Layout(void);
		void Draw_Chrono_Screen_Effect(void);

		/*
		 * Terrain rendering passes.
		 */
		void Clip_Dirty_Areas(int xoff, int yoff);
		void Take_Kept_Ground(Rect const & xpanrect, Rect const & ypanrect, Point2D const & offset, bool fullredraw);
		void Put_Kept_Ground(void);
		void Render_Layer(int xoffset, int yoffset, bool fullredraw);
		void Wipe_Depth(bool fullredraw, Rect const & cliprect);
		void Note_Layer_Writes(Rect const & xpanrect, Rect const & ypanrect, bool fullredraw);
		void Render_Tiles(Rect const & xpanrect, Rect const & ypanrect, bool fullredraw);
		void Render_Tile_Shadows(Rect const & xpanrect, Rect const & ypanrect, bool fullredraw);
		void Render_Overlays(Rect const & xpanrect, Rect const & ypanrect, bool fullredraw);
		void Render_Fogged_Objects(Rect const & xpanrect, Rect const & ypanrect, bool fullredraw);
		void Render_Shroud(Rect const & xpanrect, Rect const & ypanrect, Rect const & cliprect, bool fullredraw);
		std::vector<Rect> Redraw_Areas(Rect const & xpanrect, Rect const & ypanrect, bool fullredraw);

		// A structure or terrain object of the tile layer, and where its picture lies on the surface.
		struct LayerObject {
			ObjectClass * Object;
			TerrainRenderItem const * Item;		// what a terrain object is drawn from; NULL for a structure
			Rect Picture;
		};
		void Ground_Objects_In(std::vector<Rect> const & areas, std::vector<LayerObject> & terrain, std::vector<LayerObject> & buildings) const;
		void Render_Outside_Map(Surface & surface);
		void Render(Surface & surface, bool fullredraw, int drawpass);
		void Render_Foreground(Surface & composite);
		void Make_Layer_Whole(char const * reason);
		bool Blit_Tiles(void);

		/*
		 * Map and object drawing.
		 */
		virtual bool Draw_3D_Line(Coord const & coord1, Coord const & coord2, int color, bool write_depth);
		void Draw_Overlays(Rect const & area);
		void Draw_Shroud(Rect const & area);
		void Draw_Tiles(Rect const & area, Rect const & cliprect);
		void Draw_Tile_Shadows(Rect const & area, Rect const & cliprect);
		void Draw_Tiles(Cell const & cell, Rect const & cliprect);
		void Draw_Tile_Shadows(int, Rect const & area);

		void Draw_Objects(bool forced);
		void Draw_Terrain(bool forced, Rect const & area, Rect const & cliprect, std::vector<LayerObject> const & terrain);
		void Draw_Fogged_Objects(Rect const & area);
		void Draw_Buildings(bool forced, Rect const & area, Rect const & cliprect, std::vector<LayerObject> const & buildings);

		/*
		 * Placement previews.
		 */
		void Draw_Placement(bool drawtrans);
		void Draw_Placement_Range(void);
		int Placement_Flat_Level(void) const;
		int Placement_Mark_Level(Cell const & cell) const;
		void Draw_Super_Range(void);
		void Draw_Range_Ring(Coord const & center, double cells, RGBClass const & color);
		void Draw_Range_Ring_Pixels(Coord const & center, int radius, RGBClass const & color);
		static int Radial_Ring_Radius(double cells);
		void Draw_Placement_Run(bool drawtrans, Cell cell, FacingType facing, int count);
		void Draw_Fence_Placement(bool drawtrans, Cell cell);
		void Draw_Firestorm_Wall_Placement(bool drawtrans, Cell cell);
		void Draw_Wall_Placement(bool drawtrans, Cell cell);

		/*
		 * Cell queries.
		 */
		int Get_Cell_Height(Coord const & coord);
		int Get_Cell_Ramp(Coord const & coord);
		CellClass *Find_Bridge_Owner_Cell(Cell const & cell);
		void Add_Shadow_Control(ShadowControlClass control);

		int Cell_Shadow(Cell const & cell, bool fog, HouseClass const * house);
		bool Is_Cell_Visible (Cell const & cell);
		void Update_Visible_Cells(void);

		// Adds to cells every map cell that can show in the rectangle of the map view, or whose buildings and
		// overlays can: the cells Draw_Tiles walks for it and a margin around them.
		void Cells_Under(Rect const & area, std::vector<CellClass *> & cells);

		/*
		 * Caption text and map overlays.
		 */
		void Set_Caption_Text(wchar_t const * text, int style);
		void Clear_Caption_Text(void);
		void Draw_Screen_Text(wchar_t const * text);
		ShapeSet const * Caption_Art(void);

		// The frame of GRFXTXT.SHP shown for each caption style.
		enum CaptionStyleType {
			CAPTION_NONE = -1,
			CAPTION_MISSION_ACCOMPLISHED = 0,
			CAPTION_MISSION_FAILED = 1,
			CAPTION_VICTORIOUS = 2,
			CAPTION_GAME_OVER = 3
		};

		void Draw_Rally_Points(bool inshroud);
		void Draw_Waypoints(bool inshroud);
		void Draw_Planned_Orders(void);

		/*
		 * Debug overlays.
		 */
		void Debug_Draw_Occupier_Links(void);
		void Debug_Draw_Occupation_Flags(void);

#ifdef _DEBUG
		void Debug_Draw_Waypoint_Markers(void);
		void Debug_Draw_Current_Mouse_Cell(void);
#endif

		Cell Clamp_Cursor_To_Tactical(Cell const & cell, Cell const * list);

		void Noop(int);

	public:
		/*
		 * The cells whose tiles the area scan of Draw_Tiles has drawn since the game started. The
		 * tilecells autotest step logs it, so a change in how much of the view a draw covers shows in a log.
		 */
		static int TileCellsDrawn;

		/*
		 * This is the caption text drawn across the middle of the tactical view. It is empty
		 * whenever there is no caption to show, which is how the message is taken down again.
		 * The scenario won and scenario lost announcements are put up through it. The text is
		 * what the string table gives, so it is wide, as gamemd keeps it (0x6d4db0).
		 */
		wchar_t ScreenText[64];

		/*
		 * This is the frame of the caption art (GRFXTXT.SHP) drawn in the middle of the view in
		 * place of the text, or -1 when there is none.
		 */
		int CaptionStyle;

		/*
		 * This is the caption art, GRFXTXT.SHP, once Caption_Art has read it. CaptionArtTried is
		 * set after the first attempt, so a missing file is not probed again.
		 */
		std::unique_ptr<char[]> CaptionArtData;
		bool CaptionArtTried;

		// The file CaptionArtData was read from, which the local player's side can change (Ares GraphicalText.Image).
		std::string CaptionArtName;

		/*
		 * This is the game frame the per-frame housekeeping was last done on. The AI routine
		 * may be called more than once in a frame, so this ensures that a trigger scroll and
		 * the waypoint animation only advance once per frame however often it is called.
		 */
		int LastAIFrame;

		/// Unused
		bool field_58;
		bool field_59;

		/*
		**	This is the pixel offset for the upper left corner of the tactical map.
		*/
		int TacPixelX;
		int TacPixelY;
		int LastTacPixelX;
		int LastTacPixelY;

		/*
		 * This is the magnification the tactical view is presented at. At 1.0 the map appears
		 * at its natural size; a larger factor takes a smaller region from the center of the
		 * rendered surface and stretches it to fill the tactical rectangle.
		 */
		double ZoomFactor;

		struct Selectable {

			/*
			 * Pointer to the object this entry was created for. The list is only as fresh as
			 * the last render, so an entry may name an object that is no longer active.
			 */
			ObjectClass * Object;

			/*
			 * This is the pixel the object was drawn at, expressed in absolute tactical
			 * pixels rather than relative to the view. The click search converts the click
			 * to match and then takes the entry nearest to it.
			 */
			Point2D Position;

			/*
			 * This is the screen area the object's drawn body covered in the last render, in absolute
			 * tactical pixels, or an empty rectangle when no body was drawn. A click inside it picks the
			 * object when the aircraft body pick option is on.
			 */
			Rect Body;
		};

		/*
		 * These are the objects that drew themselves during the last render pass and can
		 * therefore be clicked on, in the order they rendered. It is emptied at the start
		 * of every pass, since the objects build it up again as they draw.
		 */
		static std::vector<Selectable> SelectableObjects;

		/*
		 * These carry a trigger driven scroll of the view. The position is interpolated from
		 * MoveFrom to MoveTo as MoveFactor climbs from 0 to 1 by MoveSpeed each frame, and all
		 * four are cleared once it arrives. This is what makes the scroll glide, not jump.
		 */
		Point2D MoveFrom;
		Point2D MoveTo;
		float MoveSpeed;
		float MoveFactor;

		/*
		 * These are the cells flagged for redraw since the last render. A pass that is
		 * not a full redraw refreshes only these cells, which keeps an ordinary frame
		 * off the cost of redrawing the whole view.
		 */
		std::vector<CellClass *> CellRedraw;

		/*
		 * The tactical map display position is expressed in absolute pixels, taken about
		 * the center of the view. This should not be altered directly. Use the
		 * Set_Tactical_Position function instead.
		 */
		Point2D TacticalCoord;

		/*
		 * This is the position the tactical map was displaying when it was last rendered.
		 * Comparing it against TacticalCoord tells the render pass whether the view moved
		 * since then, so a pan that cancels itself out does not rebuild the cached layers.
		 */
		Point2D LastTacticalCoord;

		/*
		**	This is the coordinate that the tactical map should be in at next available opportunity.
		*/
		Point2D DesiredTacticalCoord;

		/*
		 * If the tactical map has yet to complete a render pass, then this flag will be true.
		 * Nothing has been drawn while it is set, so the LastTacticalCoord comparison means
		 * nothing yet and a bare pixel pan is enough to force the cached layers to rebuild.
		 */
		bool IsFirstRender;

		/*
		**	If something in the tactical map is to be redrawn, this flag is set to true.
		*/
		bool IsToRedraw;

		/// Unused
		bool UnusedBool;

		/*
		 * This is the range of cells the tactical view covers, expressed in cell coordinates
		 * and padded by a tile or two along each edge. The render passes and Is_Cell_Visible
		 * work from this rectangle rather than examining every cell on the map.
		 */
		Rect VisibleCellRect;

		/*
		 * These are the two corners of the "rubber band" the player is dragging out over the
		 * tactical map, expressed in pixels relative to the view. Both are reset to 0,0 when
		 * the band ends, and a start corner of 0,0 is what marks the band as not in progress.
		 */
		Point2D RubberBandStart;
		Point2D RubberBandEnd;

		/*
		 * These animate the waypoint path markers drawn over the map. The counter selects
		 * which frame of the waypoint cursor to draw and steps on every time the timer
		 * expires, which is then restarted from the WaypointAnimationSpeed rule.
		 */
		int WaypointAnimCounter;
		CDTimerClass<SystemTimerClass> WaypointAnimTimer;

		/*
		 * This is the forward isometric projection, built at construction from a 60 degree
		 * tilt, a 45 degree rotation and the tile-to-cell scale. The forward conversions work
		 * from the integer Rectangular_To_Isometric instead; TechnoTypeClass::Particle_System_Offset
		 * is the only reader of this matrix.
		 */
		Matrix3D CoordToPixelMatrix;

		/*
		 * This is the inverse isometric projection, which turns a screen pixel offset back
		 * into world lepton X and Y. It is built once at construction, and every screen to
		 * world conversion the tactical map makes runs through it.
		 */
		Matrix3D PixelToCoordMatrix;

		/*
		 * These are the regions of the tactical view that have to be refreshed on the next
		 * background pass. Overlapping regions are merged as they are registered, and the
		 * whole list is discarded once the cached layers have been brought up to date.
		 */
		static DynamicVectorClass<DirtyAreaStruct> DirtyAreas;

		/*
		 * These are the shadow controls handed to the tactical map. The list owns every control
		 * in it -- each is copied onto the heap as it is added.
		 */
		static DynamicVectorClass<ShadowControlClass *> ShadowControls;
};


// The area of absolute pixels the scroll limits keep a tactical view inside, from the map's local area.
// A view no wider or taller than the area fits on the local map, in every layout.
Rect Tactical_Visible_Map_Area(void);

// Starts the chronoshift screen effect, with each fade lasting the frames given.
void Start_Chrono_Screen_Effect(int frames);
void Forget_Chrono_Screen_Effect(void);

// Tells whether the chronoshift screen effect runs at the current frame. The answer does not wait for the effect to be drawn.
bool Chrono_Screen_Effect_Is_Running(void);

// Ends the effect when its time is up, once a game frame, whether or not the frame is drawn.
void Chrono_Screen_Effect_AI(void);

// Whether the input is locked by the effect, which gives it back when it ends.
bool Chrono_Screen_Effect_Locks_Input(void);

// Names a rectangle of the tile layer, in surface pixels, that a draw may write, for the GPU pass's uploads. It has an
// effect only while Tactical::Draw_Tiles redraws one cell; every other draw of the background pass stays inside a
// rectangle that Note_Layer_Writes names.
void Note_Cell_Draw(Rect const & rect);

#ifdef _DEBUG
extern bool DrawOccupierLinks;
extern bool OccupationBitPrint;
extern bool PassabilityPrint;
#endif
