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

/* $Header: /CounterStrike/RADAR.H 1     3/03/97 10:25a Joe_bostic $ */
/***********************************************************************************************
 ***              C O N F I D E N T I A L  ---  W E S T W O O D  S T U D I O S               ***
 ***********************************************************************************************
 *                                                                                             *
 *                 Project Name : Command & Conquer                                            *
 *                                                                                             *
 *                    File Name : RADAR.H                                                      *
 *                                                                                             *
 *                   Programmer : Joe L. Bostic                                                *
 *                                                                                             *
 *                   Start Date : 12/15/94                                                     *
 *                                                                                             *
 *                  Last Update : December 15, 1994 [JLB]                                      *
 *                                                                                             *
 *---------------------------------------------------------------------------------------------*
 * Functions:                                                                                  *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */

#pragma once

#include "coord.h"
#include "display.h"
#include "stimer.h"
#include "timer.h"

#include <map>
#include <utility>
#include <vector>

#include "bsize.hh"

class DSurface;
class Surface;
class BSurface;
class ConvertClass;
template<class T> class DynamicVectorClass;

typedef DynamicVectorClass<Point2D> FOUNDATION_LIST;

/*
 * The clock the radar's open and close animation and the HUD's status cues run on: the system clock, in 16 ms ticks. In an unattended test run it
 * counts four ticks for each game frame instead, so the animation's state at a frame does not depend on how fast the
 * frames play. At the normal game speed the two agree.
 */
class RadarClockClass
{
	public:
		int operator () (void) const;
		operator int (void) const { return((*this)()); }
		// The same clock in milliseconds, for animations that are timed in them.
		long long Milliseconds(void) const { return((long long)(*this)() * 1000 / 60); }
};

/*
 * The objects that show up as blips on the radar, listed by the radar pixel each one occupies.
 * A building covers several pixels and is tracked once for each of them, and several objects
 * can stand on one pixel, so a pixel holds a list rather than a single object. The radar draws
 * only the object at the head of that list, and a click on the radar takes the one at its tail.
 */
class RadarTrackingClass
{
	public:
		// Places the object at the head of the pixel's list when head is set. One already
		// tracked at that pixel keeps its place.
		bool Track(Point2D const & pixel, TechnoClass * object, bool head);
		bool Untrack(Point2D const & pixel, TechnoClass * object);

		// The object the radar draws at a pixel, and the one a click there resolves to.
		TechnoClass * First(Point2D const & pixel) const;
		TechnoClass * Last(Point2D const & pixel) const;

		// The first object at the pixel that the radar draws, or NULL. Under shroud only an object whose house the local
		// player controls is drawn. A RadarInvisible object of a house not allied to the player, and an Insignificant
		// object of a MultiplayPassive house that is not RadarVisible, are never drawn (gamemd's radar pixel plot, 0x655C50).
		TechnoClass * First_Drawn(Point2D const & pixel, bool shrouded) const;

		void Clear(void) { Blips.clear(); }

		// Visits each pixel that shows an object once, with the object the radar draws on it, as First_Drawn picks it outside shroud.
		template<typename T>
		void For_Each_Pixel(T visit) const
		{
			for (auto const & [pixel, objects] : Blips) {
				Point2D const point(pixel.first, pixel.second);
				TechnoClass * drawn = First_Drawn(point, false);
				if (drawn != NULL) {
					visit(point, drawn);
				}
			}
		}

	private:
		std::map<std::pair<int, int>, std::vector<TechnoClass *>> Blips;
};


// What the radar well shows: the map, nothing (no radar, or the radar has no map to show), the radar opening or closing, or
// the player names or a movie.
enum class RadarWellType {
	MAP,
	NONE,
	OPENING,
	CLOSING,
	OTHER
};

char const * Radar_Well_Name(RadarWellType well);


class RadarClass: public DisplayClass
{
		typedef DisplayClass BASECLASS;
		friend class RadarEventClass;

	public:
		virtual void Serialize(SaveStreamClass & stream) override;

	public:
		RadarClass(void);
		virtual ~RadarClass(void) override;

		/*
		**	The dimensions and coordinates of the radar map.
		*/
		int RadX;
		int RadY;
		int RadWidth;
		int RadHeight;
		int RadOffX;
		int RadOffY;
		int RadIWidth;
		int RadIHeight;
		int RadPWidth;
		int RadPHeight;

		/*
		**	Initialization
		*/
		virtual void One_Time(void) override;   // One-time inits
		virtual void Init_Clear(void) override; // Clears all to known state
		void Lay_Out_Radar(void);

		void Post_Load_Radar_Fixup(void);

		virtual bool Map_Cell(Cell const & cell, HouseClass * house) override;
		virtual Cell Click_Cell_Calc(Point2D const & point) const;
		virtual void AI(KeyNumType & input, Point2D const & xy) override;
		virtual void Draw_It(bool complete=false) override;
		virtual void Reposition_Sidebar(void) override;
		virtual void Set_Map_Dimensions(Rect const & size, bool, int cell_height, bool) override;
		virtual void Set_Local_Dimensions(Rect const & size) override;
		virtual void Set_Tactical_Position(Coord const & coord);
		virtual void Init_For_House(void);
		virtual void Clear_For_House(void);

		void Radar_Activate(int control);
		void Radar_Background(Cell const & cell);
		Point2D Coord_To_Radar_Pixel(Coord const & coord, bool clip);
		bool Cell_On_Radar(Cell const & cell);
		bool Is_Radar_Active(void);
		bool Is_Radar_Tactical(void);
		bool Pointer_Over_Radar(Point2D const & screen_point);
		bool Is_Radar_Existing(void);

		void Flag_Background_Update(Cell const & cell) {Radar_Background(cell); }

		/*
		**	Toggles player names on & off
		*/
		//void Player_Names(bool on);
		bool Is_Player_Names(void);
		void Draw_Names(void);
		void Draw_Open_Housing(void);
		void Draw_Housing_Art(int frame);
		// Where the housing art was last drawn on the sidebar surface; tests read it.
		Rect Housing_Art_Rect(void) const {return(HousingArtRect);}
		void Noop(int, int);
		void Compute_Radar_Image(void);
		Rect Compute_Background(Rect const & cell_rect, Rect & update_rect, bool fill_in);
		void Fill_In_Background(Rect const & cell_rect, Rect const & update_rect);
		Rect Cell_Radar_Rect(Cell const & cell);
		Rect Cell_To_Radar_Pixel(Cell const & cell);
		Cell Radar_Pixel_To_Cell(Point2D const & point);
		void Plot_Radar_Background(void);
		void Radar_Track(TechnoClass * techno, Point2D point);
		void Radar_Untrack(TechnoClass * techno, Point2D point);
		void Init_Radar(void);
		void Reset_Radar(void);
		void Clear_Radar(void);
		void Plot_Radar_Pixel(Point2D const & point);
		bool Is_Radar_Pixel_Shrouded(Point2D const & point);
		Coord Radar_Pixel_Ground(Point2D const & point);
		TechnoClass * Radar_Blip_At(Point2D const & point);
		void Render_Tracked_Objects(void);
		void Radar_Pixel(Point2D const & point);

		void Compute_Foundations(void);
		FOUNDATION_LIST const & Get_Foundation(BuildingTypeClass * btype);

		void Radar_Cell(Cell const & cell);
		void Resolve_Radar_Point(Point2D const & point, Cell & cell, ObjectClass *& object);
		void Center_View_On(Cell cell);
		void Set_Radar_State(bool on);

		void Toggle_Radar(bool on);
		void Show_Map_Now(void);
		bool Is_Playing_Movie(void);
		void Redraw_Radar(bool complete);

		void Render_Radar(void);
		void Draw_Beacon_Blips(void);
		void Play_Movie(void);
		void End_Movies(void);
		Rect Movie_Area(int width, int height) const;
		void Complete_Radar_Refresh(void);

		void Queue_Next_Movie(void) {RadarState = RSTATE_NEXT_MOVIE; RadarAnimFrame = RADAR_ACTIVATED_FRAME;}

		void Clear_Background_Stack(void) { BackgroundStack.Clear(); }

		void Set_Radar_Scale(int scale) { RadarScale = scale; }

		// The screen rectangle that takes the radar's clicks.
		Rect Radar_Button_Rect(void) const { return(Rect(RadarButton.X, RadarButton.Y, RadarButton.Width, RadarButton.Height)); }

		// The shape of the radar picture of the local map, in radar cells, or zero by zero while there is no map. The modern
		// build panel's radar box takes this shape.
		void Radar_Shape(int & width, int & height) const { width = ShapeWidth; height = ShapeHeight; }

		Surface * Screen_Picture(int width, int height);
		bool Is_Screen_Radar(void) const { return(ScreenSurface != NULL); }

		RadarWellType Radar_Well(void) const;

		// How far the map has wiped in on the screen picture while the radar opens or closes, from 0 to 16.
		int Radar_Wipe_Step(void) const { return(Wipe_Step()); }

		// The text the document shows under the mark of the code-drawn well, or NULL while the well shows no mark.
		char const * Screen_Well_Label(void) const;

		// Puts the opening or closing animation at a frame for that many system ticks, for the autotest pictures.
		void Hold_Animation(int frame, int ticks) { RadarAnimFrame = frame; RadarAnimTimer = ticks; IsToRedraw = true; }

		// The width in pixels of the radar's outlines and blips on the surface the radar draws on: 1 on the sidebar surface.
		int Radar_Line_Width(void) const { return(ScreenLine); }

		// How many pixels of the surface the radar draws on stand for one pixel of the sidebar surface.
		float Radar_Pixel_Scale(void) const { return(ScreenScale); }

		// The pixels a unit's blip covers besides the one at its radar position, as offsets from it. Empty on the sidebar surface.
		FOUNDATION_LIST const & Unit_Blip_Extra(void) const { return(UnitBlipExtra); }

		// Tracks an object at one more pixel of its blip. A pixel off the radar picture is left out.
		void Radar_Track_Pixel(TechnoClass * techno, Point2D const & point);

		// The radar picture's place on the surface the radar draws on, and its cells per pixel across.
		Rect Radar_Picture_Rect(void) const { return(RadarRect); }
		float Radar_Zoom(void) const { return(ZoomFactor); }

		// The radar well on the surface the radar draws on: the whole screen picture, or the well of the sidebar surface.
		Rect Radar_Well_Rect(void) const;

	public:

		/*
		**	Radar map constant values.
		*/
		enum RadarClassEnums {
			RADAR_ACTIVATED_FRAME = 25,
			MAX_RADAR_FRAMES = 32,
			TOP_Y = 16				// The top of the panel piece above the radar; the radar sits below it.
		};

		/*
		 * This is the region of the sidebar that the radar has drawn into and that still
		 * needs copying to the visible page. It is RECT_NONE when nothing is outstanding.
		 */
		Rect LastDrawRect;

		Rect HousingArtRect;

		/*
		 * This is the composed radar picture -- the terrain background with the object blips
		 * and the view outline drawn over it. Its dirty portion is blitted to the sidebar.
		 */
		DSurface * RadarSurface;

	protected:

		/*
		 * This is the scaled down picture of the terrain alone, with no objects drawn over
		 * it. The radar surface begins as a copy, and a vacated pixel is redrawn from it.
		 */
		BSurface * BackgroundSurface;

		/*
		 * These are the cells whose radar background color has gone stale. The recoloring is
		 * put off until the radar renders, so a burst of terrain changes costs one resample.
		 */
		DynamicVectorClass<Cell> BackgroundStack;

		/*
		 * This is the unscaled radar picture -- the low and high terrain colors of every
		 * visible cell, two entries wide per cell. The radar background is resampled from
		 * here, so a cell that changes appearance need only have its two colors rewritten.
		 */
		RGBClass * BackgroundColors;

		/*
		**	This gadget class is used for capturing input to the tactical map. All mouse input
		**	will be routed through this gadget.
		*/
		class RTacticalClass : public GadgetClass {
			public:
				RTacticalClass(void) : GadgetClass(0,0,0,0,LEFTPRESS|LEFTRELEASE|LEFTHELD|LEFTUP|RIGHTPRESS|RIGHTUP,true) {};

			protected:
				virtual int Action(unsigned flags, KeyNumType & key) override;
			friend class RadarClass;
		};
		friend class RTacticalClass;

		/*
		**	This is the "button" that tracks all input to the tactical map.
		**	It must be available to derived classes, for Save/Load purposes.
		*/
		static RTacticalClass RadarButton;

	private:

		/*
		**	The width and height is controlled by the actual dimensions
		**	of the radar map display box (in pixels).
		*/
		int RadarCellWidth;
		int RadarCellHeight;
		int ShapeWidth = 0;
		int ShapeHeight = 0;
		Rect CellRedrawRect;

		// Kept so that drawing the blips and resolving a radar click never walk every object
		// in the game.
		RadarTrackingClass RadarTracking;

		/*
		**	This is the list of radar pixels that need to be updated. Only a partial
		**	list is maintained for maximum speed.
		*/
		DynamicVectorClass<Point2D> PixelStack;
		unsigned char * PixelFlags;

		/*
		 * These are the radar pixels covered by a building of each of the standard building
		 * sizes, measured relative to the building's own radar position. Precomputing the
		 * footprints spares the radar from deriving them again for every building it plots.
		 */
		FOUNDATION_LIST Foundation[BSIZE_COUNT];

		// Footprints of custom foundation sizes, keyed by width and height, made when first needed.
		std::map<std::pair<int, int>, FOUNDATION_LIST> CustomFoundation;

		/*
		**	This is the zoom factor to use. This value is the number of pixels wide
		**	each cell will occupy on the radar map. Completely zoomed out would be a
		**	value of 1.
		*/
		float ZoomFactor;

		/*
		**	The current radar position as the upper left corner cell for the
		**	radar map display.
		*/
		int RadarScale;
		int RadarX;

		/// Unused
		int field_149C;

		/*
		 * This is the row origin of the radar picture -- the smallest sum of X and Y among the
		 * cells of the local map. Subtracting it puts that corner on the radar's first row.
		 */
		int RadarY;

		/*
		**	This is the origin (pixel offsets) for the upper left corner
		**	of the radar map within the full radar map area of the screen.
		**	This is biased so that the radar map, when smaller than full
		**	size will appear centered.
		*/
		Rect RadarRect;

		enum RadarStateType {
			RSTATE_INACTIVE,
			RSTATE_ACTIVE,
			RSTATE_DEACTIVATING,
			RSTATE_ACTIVATING,
			RSTATE_NEXT_MOVIE,
			RSTATE_MOVIE_DONE,
		};

		/*
		 * This is how far along the radar display is in its opening or closing sequence. The
		 * radar only shows its contents while active; the intermediate states carry the
		 * activation animation forward a frame at a time. See RadarStateType for the choices.
		 */
		int RadarState;

		enum RadarModeType {
			RMODE_UNAVAILABLE,
			RMODE_TACTICAL,
			RMODE_PLAYER_NAMES,
			RMODE_MOVIE,
			RMODE_4,
			RMODE_5,
		};

		/*
		 * This is what the radar pane is presently showing -- the radar map itself, the list
		 * of player names, or a movie. See RadarModeType for the choices.
		 */
		int RadarMode;

		/*
		 * This is the mode that was interrupted in order to play a movie in the radar pane.
		 * The radar returns to it when the movie ends, so the interruption leaves no trace.
		 */
		int SuspendedRadarMode;

		/*
		**	If the radar map is visible then this flag is true.
		*/
		bool DoesRadarExist;

		/*
		**	If the radar map must be completely redrawn, then this flag will be true.
		**	Typical causes of this would be when the radar first appears, or when the
		**	screen has been damaged.
		*/
		bool IsToRedraw;
		bool FullRedraw;

		/*
		 * This is the outline drawn on the radar to show which part of the map the tactical
		 * view is looking at. It is recomputed from the center of the tactical view every
		 * time the radar renders and is clipped to stay within the radar picture.
		 */
		Rect RadarViewRect;

		/*
		 * This records where that outline was drawn on the previous render. When it no longer
		 * agrees with the current one, the pixels beneath the old outline are flagged for
		 * redraw so that the moving box does not leave a trail behind it.
		 */
		Rect OldRadarViewRect;

		/*
		 * This is the frame of the radar animation currently displayed. It counts up while
		 * the radar is opening and back down while it is closing, so that the radar appears
		 * to unfold and fold away rather than snapping between states.
		 */
		int RadarAnimFrame;

		/*
		 * This is the delay (expressed in system timer ticks) between frames of that
		 * animation. The animation only advances when this timer expires, which paces the
		 * radar opening and closing independently of the game frame rate.
		 */
		CDTimerClass<RadarClockClass> RadarAnimTimer;

		/*
		 * The surface the radar draws its picture on for a document that shows the radar at screen resolution: the whole
		 * radar well at the size the document asked for (ScreenWidth by ScreenHeight). It is NULL while the radar draws on
		 * the sidebar surface. Apply_Screen_Size switches between the two at the start of a draw.
		 */
		DSurface * ScreenSurface = NULL;
		int ScreenWidth = 0;
		int ScreenHeight = 0;
		int ScreenLine = 1;
		static constexpr int SHROUD_LINE_STEP = 6;
		float ScreenScale = 1.0f;
		FOUNDATION_LIST UnitBlipExtra;

		void Apply_Screen_Size(void);
		void Place_Structure_Blips(void);
		void Refit_Radar(void);
		void Fit_Radar_To_Local(void);
		Surface & Radar_Target(void) const;
		Rect Image_Area(void) const;
		Point2D Target_Point(Point2D const & point) const;
		Point2D Radar_Surface_Point(Point2D const & screen_point) const;
		void Draw_Screen_Well(void);
		int Shroud_Pixel(Point2D const & point) const;
		void Draw_Outline(Rect const & rect, int color);
		bool Draws_Screen_Transition(void) const;
		int Wipe_Step(void) const;
		void Draw_Screen_Transition(void);
		void Draw_No_Radar_Mark(bool opening);

		// What the code-drawn well last showed (well type, animation frame and wipe step), so it is drawn again only on a change.
		int ScreenWellKey = -1;

		static void const * RadarAnim;

		// The palette of the radar logo when it is not the sidebar's.
		static ConvertClass * RadarAnimDrawer;
		static void const * TopShape;
};

// The radar picture at screen resolution for a document's element (RadarClass::Screen_Picture on the map), as a HUD
// picture's screen source.
Surface * Radar_Screen_Picture(int width, int height);
