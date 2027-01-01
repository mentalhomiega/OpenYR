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

/* $Header: /CounterStrike/RADAR.CPP 3     3/12/97 2:35p Joe_bostic $ */
/***********************************************************************************************
 ***              C O N F I D E N T I A L  ---  W E S T W O O D  S T U D I O S               ***
 ***********************************************************************************************
 *                                                                                             *
 *                 Project Name : Command & Conquer                                            *
 *                                                                                             *
 *                    File Name : RADAR.CPP                                                    *
 *                                                                                             *
 *                   Programmer : Joe L. Bostic                                                *
 *                                                                                             *
 *                   Start Date : 12/15/94                                                     *
 *                                                                                             *
 *                  Last Update : September 16, 1996 [JLB]                                     *
 *                                                                                             *
 *---------------------------------------------------------------------------------------------*
 * Functions:                                                                                  *
 *   Get_Multi_Color -- Get the multi color offset number                                      *
 *   RadarClass::AI -- Processes radar input (non-tactical).                                   *
 *   RadarClass::Cell_On_Radar -- Determines if a cell is currently visible on radar.          *
 *   RadarClass::Click_Cell_Calc -- Determines what cell the pixel coordinate is over.         *
 *   RadarClass::Click_In_Radar -- Check to see if a click is in radar map                     *
 *   RadarClass::Click_In_Radar -- Converts a radar click into cell X and Y coordinate.        *
 *   RadarClass::Draw_It -- Displays the radar map of the terrain.                             *
 *   RadarClass::Draw_Names -- draws players' names on the radar map                           *
 *   RadarClass::Get_Jammed -- Fetch the current radar jammed state for the player.            *
 *   RadarClass::Init_Clear -- Sets the radar map to a known state                             *
 *   RadarClass::Is_Radar_Active -- Determines if the radar map is currently being displayed.  *
 *   RadarClass::Is_Radar_Existing -- Queries to see if radar map is available.                *
 *   RadarClass::Is_Zoomable -- Determines if the map can be zoomed.                           *
 *   RadarClass::Map_Cell -- Updates radar map when a cell becomes mapped.                     *
 *   RadarClass::One_Time -- Handles one time processing for the radar map.                    *
 *   RadarClass::Player_Names -- toggles the Player-Names mode of the radar map                *
 *   RadarClass::Plot_Radar_Pixel -- Updates the radar map with a terrain pixel.               *
 *   RadarClass::RTacticalClass::Action -- I/O function for the radar map.                     *
 *   RadarClass::RadarClass -- Default constructor for RadarClass object.                      *
 *   RadarClass::Radar_Activate -- Controls radar activation.                                  *
 *   RadarClass::Radar_Anim -- Renders current frame of radar animation                        *
 *   RadarClass::Radar_Cursor -- Adjust the position of the radar map cursor.                  *
 *   RadarClass::Radar_Pixel -- Mark a cell to be rerendered on the radar map.                 *
 *   RadarClass::Radar_Position -- Returns with the current position of the radar map.         *
 *   RadarClass::Refresh_Cells -- Intercepts refresh request and updates radar if needed       *
 *   RadarClass::Render_Infantry -- Displays objects on the radar map.                         *
 *   RadarClass::Render_Overlay -- Renders an icon for given overlay                           *
 *   RadarClass::Render_Terrain -- Render the terrain over the given cell                      *
 *   RadarClass::Set_Map_Dimensions -- Sets the tactical map dimensions.                       *
 *   RadarClass::Set_Radar_Position -- Sets the radar position to center around specified cell.*
 *   RadarClass::Set_Tactical_Position -- Called when setting the tactical display position.   *
 *   RadarClass::Set_Tactical_Position -- Called when setting the tactical display position.   *
 *   RadarClass::Set_Tactical_Position -- Sets the map's tactical position and adjusts radar to*
 *   RadarClass::Zoom_Mode(void) -- Handles toggling zoom on the map                           *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */

#include "always.h"

#include "playerdisplay.h"
#include "radar.h"
#include "radarnames.h"
#include "viewzoom.h"

#include "_command.h"
#include "_convert.h"
#include "_keyboar.h"
#include "_map.h"
#include "_mixfile.h"
#include "_rect.h"
#include "_rules.h"
#include "_surface.h"
#include "_tactica.h"
#include "beacon.h"
#include "bsurface.h"
#include "shapeset.h"
#include "builtype.h"
#include "cameramoves.h"
#include "cell.h"
#include "convert.h"
#include "dbgprint.h"
#include "dialog.h"
#include "draw.h"
#include "audio/audioengine.h"
#include "autotest.h"
#include "building.h"
#include "dsurface.h"
#include "font.h"
#include "gapshroud.h"
#include "goptions.h"
#include "house.h"
#include "houstype.h"
#include "hud.h"
#include "incdec.h"
#include "infantry.h"
#include "infatype.h"
#include "init.h"
#include "side.h"
#include "language/language.h"
#include "lightcon.h"
#include "mixfile.h"
#include "movies.h"
#include "revent.h"
#include "rules.h"
#include "saveload.h"
#include "savestream.h"
#include "scheme.h"
#include "session.h"
#include "suprtype.h"
#include "tactical.h"
#include "unitservice.h"
#include "voc.h"
#include "vox.h"
#include "vqa.h"

#include <algorithm>
#include <cmath>
#include <vector>


RadarClass::RTacticalClass RadarClass::RadarButton;

void const * RadarClass::RadarAnim  = NULL;
ConvertClass * RadarClass::RadarAnimDrawer = NULL;
void const * RadarClass::TopShape  = NULL;

// True while the radar's movies hold the announcer paused and the other sound at half level.
static bool MovieHoldsSound = false;


static void Duck_For_Movie(float level)
{
	int const FADE_MS = 250;
	for (AudioGroupType const group : {AUDIO_GROUP_SFX, AUDIO_GROUP_SPEECH, AUDIO_GROUP_MUSIC, AUDIO_GROUP_UNIT_VOICE}) {
		AudioEngine.Set_Duck(group, level, FADE_MS);
	}
}


static void Hold_Sound_For_Movie(void)
{
	if (!MovieHoldsSound) {
		MovieHoldsSound = true;
		Pause_Speech();
		Duck_For_Movie(0.5f);
	}
}


static void Release_Movie_Sound(void)
{
	if (MovieHoldsSound) {
		MovieHoldsSound = false;
		Resume_Speech();
		Duck_For_Movie(1.0f);
	}
}


/***********************************************************************************************
 * RadarClass::RadarClass -- Default constructor for RadarClass object.                        *
 *                                                                                             *
 *    This default constructor merely sets the radar specific values to default settings. The  *
 *    radar must be deliberately activated in order for it to be displayed.                    *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   12/16/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
RadarClass::RadarClass(void) :
	RadX(0),
	RadY(0),
	RadWidth(0),
	RadHeight(0),
	RadOffX(0),
	RadOffY(0),
	RadIWidth(0),
	RadIHeight(0),
	RadPWidth(0),
	RadPHeight(0),
	LastDrawRect(RECT_NONE),
	RadarSurface(0),
	BackgroundSurface(0),
	BackgroundColors(NULL),
	RadarCellWidth(0),
	RadarCellHeight(0),
	CellRedrawRect(0,0,0,0),
	PixelFlags(0),
	ZoomFactor(0),
	RadarScale(1),
	RadarX(0),
	field_149C(0),
	RadarY(0),
	RadarRect(RECT_NONE),
	RadarState(0),
	RadarMode(0),
	SuspendedRadarMode(0),
	DoesRadarExist(false),
	IsToRedraw(0),
	FullRedraw(0),
	RadarViewRect(RECT_NONE),
	RadarAnimFrame(0)
{
	Init_Radar();
	PixelStack.Set_Growth_Step(500);
}


/// <summary>
/// Destroys the radar map, releasing its surfaces and dropping its object tracking.
/// </summary>
RadarClass::~RadarClass(void)
{
	Clear_Radar();
	delete ScreenSurface;
}


/***********************************************************************************************
 * RadarClass::One_Time -- Handles one time processing for the radar map.                      *
 *                                                                                             *
 *    This routine handles any one time processing required in order for the radar map to      *
 *    function. This actually only requires an allocation of the radar staging buffer. This    *
 *    buffer is needed for those cases where the radar area of the page is being destroyed     *
 *    and it needs to be destroyed.                                                            *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   Be sure to call this routine only ONCE.                                         *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   12/22/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
void RadarClass::One_Time(void)
{
	DebugString("RadarClass::One_Time()\n");
	Lay_Out_Radar();

	BASECLASS::One_Time();

	RadarButton.Set_Flags(GadgetClass::FlagEnum(GadgetClass::FlagEnum::LEFTPRESS |
														GadgetClass::FlagEnum::LEFTHELD |
														GadgetClass::FlagEnum::LEFTRELEASE |
														GadgetClass::FlagEnum::LEFTUP |
														GadgetClass::FlagEnum::RIGHTPRESS |
														GadgetClass::FlagEnum::RIGHTRELEASE |
														GadgetClass::FlagEnum::RIGHTUP));
}


/// <summary>
/// Sizes the radar for the running interface style and the sidebar surface. A map already
/// shown keeps its old scale until the next scenario sets the map dimensions.
/// </summary>
void RadarClass::Lay_Out_Radar(void)
{
	RadX				 = 0;
	RadY				 = TOP_Y + 32;
	RadWidth			 = SidebarSurface->Get_Width();
	RadHeight			 = 110;
	RadOffX				 = 16;
	RadOffY				 = 1;
	RadPWidth			 = 70 * 2/*RESFACTOR*/;
	RadPHeight			 = 54 * 2/*RESFACTOR*/;
	RadIWidth			 = 70 * 2/*RESFACTOR*/;
	RadIHeight			 = 54 * 2/*RESFACTOR*/;

	// The modern build panel's radar box takes the map's shape; the housing is the box and the picture fills it inside a border.
	if (Modern_Interface()) {
		Rect const box = Hud_Layout().Radar;
		RadX = box.X;
		RadY = box.Y;
		RadWidth = box.Width;
		RadHeight = box.Height;
		RadOffX = 1;
		RadOffY = 1;
		RadPWidth = RadIWidth = box.Width - 2;
		RadPHeight = RadIHeight = box.Height - 2;
	}

	RadarButton.X		= RadX + SidebarRect.X;
	RadarButton.Y 		= RadY + Sidebar_Screen_Y();
	RadarButton.Width 	= RadWidth;
	RadarButton.Height 	= RadHeight;
}


/// <summary>
/// Draws a frame of the radar's housing art: the side's emblem, or a step of the shutter opening or closing over it. The
/// classic sidebar shows it at its own size; the modern panel's box has the map's shape, so there the box is cleared and
/// the art is shown as large as fits.
/// </summary>
void RadarClass::Draw_Housing_Art(int frame)
{
	ShapeSet const * const art = (ShapeSet const *)RadarAnim;
	ConvertClass & drawer = RadarAnimDrawer != NULL ? *RadarAnimDrawer : *SidebarDrawer;
	if (!Modern_Interface()) {
		HousingArtRect = Rect(RadX, RadY, art->Get_Width(), art->Get_Height());
		Draw_Shape(*SidebarSurface, drawer, art, frame, Point2D(RadX, RadY), SidebarSurface->Get_Rect());
		return;
	}

	DSurface picture(art->Get_Width(), art->Get_Height());
	Draw_Hud_Well(picture, picture.Get_Rect());
	Draw_Shape(picture, drawer, art, frame, Point2D(0, 0), picture.Get_Rect());
	Draw_Hud_Well(*SidebarSurface, Hud_Layout().Radar);
	HousingArtRect = Movie_Area(art->Get_Width(), art->Get_Height());
	SidebarSurface->Blit_From(HousingArtRect, picture, picture.Get_Rect());
}


/// <summary>
/// Draws the radar's housing fully open, the backdrop the radar picture and the player names
/// draw over. The modern panel's radar picture fills its box, so there it is an empty well.
/// </summary>
void RadarClass::Draw_Open_Housing(void)
{
	if (Modern_Interface()) {
		Draw_Hud_Well(*SidebarSurface, Hud_Layout().Radar);
	} else {
		Draw_Housing_Art(MAX_RADAR_FRAMES);
	}
}


/// <summary>
/// Asks for the radar picture at screen resolution, for a document that shows the radar in a box of width by height window
/// pixels (docs/INGAME_UI.md, "The radar at screen resolution"). The radar switches to it at the start of its next draw, in
/// the modern interface style only. A size of 0 by 0 hands the radar back to the sidebar surface.
/// </summary>
/// <returns>The surface that holds the whole radar well at that size, or NULL while the radar has not been drawn at it.</returns>
Surface * RadarClass::Screen_Picture(int width, int height)
{
	ScreenWidth = std::max(0, width);
	ScreenHeight = std::max(0, height);
	if (ScreenSurface != NULL && ScreenSurface->Get_Width() == ScreenWidth && ScreenSurface->Get_Height() == ScreenHeight) {
		return(ScreenSurface);
	}
	return(NULL);
}


Surface * Radar_Screen_Picture(int width, int height)
{
	return(Map.Screen_Picture(width, height));
}


/// <summary>
/// Moves the radar to the surface Screen_Picture asked for, or back to the sidebar surface, and builds its picture again at
/// the new size when the size changed.
/// </summary>
void RadarClass::Apply_Screen_Size(void)
{
	bool const wanted = ScreenWidth > 0 && ScreenHeight > 0 && Modern_Interface();
	if (wanted == (ScreenSurface != NULL) && (!wanted || (ScreenSurface->Get_Width() == ScreenWidth && ScreenSurface->Get_Height() == ScreenHeight))) {
		return;
	}

	delete ScreenSurface;
	ScreenSurface = NULL;
	ScreenLine = 1;
	ScreenScale = 1.0f;
	UnitBlipExtra.Clear();

	if (wanted) {
		Rect const box = Hud_Layout().Radar;
		ScreenSurface = new DSurface(ScreenWidth, ScreenHeight);
		ScreenScale = std::min(ScreenWidth / (float)std::max(1, box.Width), ScreenHeight / (float)std::max(1, box.Height));
		ScreenLine = std::max(1, (int)std::lround(ScreenScale));

		// A unit's blip is a square as wide as the outlines, so that it stands as large on the screen as on the sidebar surface.
		for (int y = 0; y < ScreenLine; y++) {
			for (int x = 0; x < ScreenLine; x++) {
				if (x != 0 || y != 0) {
					UnitBlipExtra.Add(Point2D(x, y));
				}
			}
		}
		DebugString("Radar: drawn at screen resolution, %dx%d\n", ScreenWidth, ScreenHeight);
	} else {
		DebugString("Radar: drawn on the sidebar surface\n");
	}

	if (RadarSurface != NULL && RadarRect.Is_Valid()) {
		Refit_Radar();
	}
	IsToRedraw = true;
	FullRedraw = true;
}


// A structure keeps the radar position it was placed with, so it is measured again when the radar picture changes.
void RadarClass::Place_Structure_Blips(void)
{
	for (int i = 0; i < Buildings.Count(); i++) {
		Buildings[i]->RadarPos = Coord_To_Radar_Pixel(Buildings[i]->PositionCoord, false);
	}
}


/// <summary>
/// Builds the radar picture again for the surface the radar now draws on, and tracks every object that was tracked at its
/// place in the new picture.
/// </summary>
void RadarClass::Refit_Radar(void)
{
	std::vector<TechnoClass *> tracked;
	for (int i = 0; i < Technos.Count(); i++) {
		if (Technos[i]->IsRadarTracked) {
			tracked.push_back(Technos[i]);
		}
	}
	float const old_zoom = ZoomFactor;

	// Reset_Radar would also set the map's local area again, which locks objects and has them look around: that belongs
	// to the game's own passes, never to a draw.
	PixelStack.Clear();
	Init_Radar();
	Fit_Radar_To_Local();
	Compute_Radar_Image();
	for (TechnoClass * techno : tracked) {
		techno->IsRadarTracked = false;
	}
	Place_Structure_Blips();

	Rect const surface_rect = RadarSurface->Get_Rect();
	for (TechnoClass * techno : tracked) {
		Point2D point = Coord_To_Radar_Pixel(techno->PositionCoord, false);
		if (!surface_rect.Is_Point_Within(point)) {
			point = Coord_To_Radar_Pixel(techno->Get_Coord(), true);
		}
		techno->RadarPos = point;
		techno->Radar_Track();
	}
	Complete_Radar_Refresh();
	RadarEventClass::Refit_All(old_zoom > 0.0f ? ZoomFactor / old_zoom : 1.0f);
}


/// <summary>
/// The surface the radar map and its outlines are drawn on: the screen picture, or the sidebar surface.
/// </summary>
Surface & RadarClass::Radar_Target(void) const
{
	return(ScreenSurface != NULL ? *ScreenSurface : *SidebarSurface);
}


Rect RadarClass::Radar_Well_Rect(void) const
{
	return(ScreenSurface != NULL ? ScreenSurface->Get_Rect() : Rect(RadX, RadY, RadWidth, RadHeight));
}


/// <summary>
/// The rectangle of the surface the radar draws on that the radar picture is fitted into and centred in.
/// </summary>
Rect RadarClass::Image_Area(void) const
{
	if (ScreenSurface != NULL) {
		return(Rect(ScreenLine, ScreenLine, ScreenSurface->Get_Width() - 2 * ScreenLine, ScreenSurface->Get_Height() - 2 * ScreenLine));
	}
	return(Rect(RadX + RadOffX, RadY + RadOffY, RadIWidth, RadIHeight));
}


/// <summary>
/// Converts a point of the sidebar surface into the surface the radar draws on, at the top left corner of the sidebar pixel as
/// the radar's own pixels are taken.
/// </summary>
Point2D RadarClass::Target_Point(Point2D const & point) const
{
	if (ScreenSurface == NULL) {
		return(point);
	}
	Rect const box = Hud_Layout().Radar;
	int const width = std::max(1, box.Width);
	int const height = std::max(1, box.Height);
	return(Point2D((point.X - box.X) * ScreenSurface->Get_Width() / width, (point.Y - box.Y) * ScreenSurface->Get_Height() / height));
}


/// <summary>
/// Converts a screen point into a point of the surface the radar draws on, the way the radar's input gadget reads the mouse.
/// </summary>
Point2D RadarClass::Radar_Surface_Point(Point2D const & screen_point) const
{
	Point2D const at = Hud_Panel_Input_Point(screen_point);
	return(Target_Point(Point2D(at.X - Sidebar_Screen_X(), at.Y - Sidebar_Screen_Y())));
}


/// <summary>
/// Is the screen point on the active radar map, where the radar's input gadget sets the pointer's shape?
/// The tactical map leaves the pointer alone there, so the radar is its only owner.
/// </summary>
bool RadarClass::Pointer_Over_Radar(Point2D const & screen_point)
{
	if (!Is_Radar_Tactical()) {
		return(false);
	}
	return(RadarRect.Is_Valid() && RadarRect.Is_Point_Within(Radar_Surface_Point(screen_point)));
}


/// <summary>
/// Draws the empty radar well over the whole screen picture, its outline as wide as the radar's outlines.
/// </summary>
void RadarClass::Draw_Screen_Well(void)
{
	ScreenSurface->Fill(DSurface::Build_Hicolor_Pixel(Hud_Well_Color()));
	Draw_Outline(ScreenSurface->Get_Rect(), DSurface::Build_Hicolor_Pixel(Hud_Well_Line_Color()));
}


/// <summary>
/// Draws an outline ScreenLine pixels wide on the inside of a rectangle of the surface the radar draws on.
/// </summary>
void RadarClass::Draw_Outline(Rect const & rect, int color)
{
	Surface & target = Radar_Target();
	for (int inset = 0; inset < ScreenLine; inset++) {
		target.Draw_Rect(Rect(rect.X + inset, rect.Y + inset, rect.Width - 2 * inset, rect.Height - 2 * inset), color);
	}
}


namespace {

// The last frames of the opening animation, and the first of the closing one, in which the map wipes in or out from the centre
// line, and the system ticks each frame lasts: 16 ticks, about 270 ms.
constexpr int WIPE_FRAMES = 4;
constexpr int WIPE_FRAME_TICKS = 4;
constexpr int WIPE_STEPS = WIPE_FRAMES * WIPE_FRAME_TICKS;

}


/// <summary>
/// The radar animation's clock, in 16 ms ticks: the system clock, or in an unattended test run four ticks per game frame
/// (the 15 frames a second the game runs at), so the animation's state at a frame is the same on every run.
/// </summary>
int RadarClockClass::operator () (void) const
{
	if (AutoTest_Active()) {
		return(Frame * 4);
	}
	return(SystemTimerClass()());
}



char const * Radar_Well_Name(RadarWellType well)
{
	switch (well) {
		case RadarWellType::MAP: return("map");
		case RadarWellType::NONE: return("none");
		case RadarWellType::OPENING: return("opening");
		case RadarWellType::CLOSING: return("closing");
		case RadarWellType::OTHER: break;
	}
	return("other");
}


/// <summary>
/// What the radar well shows now. A radar that is up but shows neither the map, the player names nor a movie shows nothing.
/// </summary>
RadarWellType RadarClass::Radar_Well(void) const
{
	switch (RadarState) {
		case RSTATE_INACTIVE:
			return(RadarWellType::NONE);
		case RSTATE_ACTIVATING:
			return(RadarWellType::OPENING);
		case RSTATE_DEACTIVATING:
			return(RadarWellType::CLOSING);
		case RSTATE_ACTIVE:
			if (RadarMode == RMODE_TACTICAL) {
				return(RadarWellType::MAP);
			}
			if (RadarMode == RMODE_PLAYER_NAMES || RadarMode == RMODE_MOVIE) {
				return(RadarWellType::OTHER);
			}
			return(RadarWellType::NONE);
	}
	return(RadarWellType::OTHER);
}


/// <summary>
/// Whether the screen picture shows the code-drawn well (docs/INGAME_UI.md, "The radar well"): the radar draws at screen
/// resolution and shows no map, or is opening or closing.
/// </summary>
bool RadarClass::Draws_Screen_Transition(void) const
{
	RadarWellType const well = Radar_Well();
	return(ScreenSurface != NULL && (well == RadarWellType::NONE || well == RadarWellType::OPENING || well == RadarWellType::CLOSING));
}


/// <summary>
/// How far the map has wiped in, from 0 (none of it) to WIPE_STEPS (all of it), during the last frames of the opening
/// animation or the first of the closing one. The animation's own frames and timer pace it, so the radar becomes usable when
/// it did before. Always 0 with ReduceMotion.
/// </summary>
int RadarClass::Wipe_Step(void) const
{
	int const first = MAX_RADAR_FRAMES - WIPE_FRAMES;
	if (Options.ReduceMotion || RadarAnimFrame < first) {
		return(0);
	}
	int const ticks = std::clamp((int)RadarAnimTimer, 0, WIPE_FRAME_TICKS);
	int step = 0;
	if (RadarState == RSTATE_ACTIVATING) {
		step = (RadarAnimFrame - first) * WIPE_FRAME_TICKS + (WIPE_FRAME_TICKS - ticks);
	} else if (RadarState == RSTATE_DEACTIVATING) {
		step = (RadarAnimFrame - first) * WIPE_FRAME_TICKS + ticks;
	}
	return(std::clamp(step, 0, WIPE_STEPS));
}


char const * RadarClass::Screen_Well_Label(void) const
{
	if (!Draws_Screen_Transition() || Wipe_Step() > 0) {
		return(NULL);
	}
	return(Radar_Well() == RadarWellType::OPENING ? "Radar starting" : "No radar");
}


/// <summary>
/// Draws the radar well of the screen picture while it shows no map: the empty well with the mark, or the map wiping in or out
/// between two white lines that meet at the centre line.
/// </summary>
void RadarClass::Draw_Screen_Transition(void)
{
	Draw_Screen_Well();
	int const step = Wipe_Step();
	if (step == 0 || RadarSurface == NULL || !RadarRect.Is_Valid()) {
		Draw_No_Radar_Mark(Radar_Well() == RadarWellType::OPENING);
		return;
	}

	int const half = (RadarRect.Height * step + WIPE_STEPS) / (2 * WIPE_STEPS);
	int const middle = RadarRect.Y + RadarRect.Height / 2;
	Rect const band = Intersect(Rect(RadarRect.X, middle - half, RadarRect.Width, 2 * half), RadarRect);
	if (band.Is_Valid()) {
		ScreenSurface->Blit_From(band, *RadarSurface, band - RadarRect.TopLeft);
	}
	Rect const picture = ScreenSurface->Get_Rect();
	int const white = DSurface::Build_Hicolor_Pixel(255, 255, 255);
	ScreenSurface->Fill_Rect(picture, Rect(RadarRect.X, middle - half - ScreenLine, RadarRect.Width, ScreenLine), white);
	ScreenSurface->Fill_Rect(picture, Rect(RadarRect.X, middle + half, RadarRect.Width, ScreenLine), white);
}


/// <summary>
/// Draws the radar mark in the empty well: a ring with a dot at its centre, struck through while there is no radar, or with a
/// sweep line and a bar that fills as the animation runs while the radar opens. The ring and the line through it are two
/// ScreenLine pixels wide, the bar's outline one.
/// </summary>
void RadarClass::Draw_No_Radar_Mark(bool opening)
{
	Rect const well = ScreenSurface->Get_Rect();
	int const ink = DSurface::Build_Hicolor_Pixel(170, 176, 188);
	int const cx = well.Width / 2;
	int const cy = well.Height * 2 / 5;
	int const radius = std::max(4, std::min(well.Width, well.Height) / 6);

	int const points = 16 * radius;
	for (int inset = 0; inset < 2 * ScreenLine; inset++) {
		for (int index = 0; index < points; index++) {
			double const angle = index * 6.283185307179586 / points;
			ScreenSurface->Put_Pixel(Point2D(cx + (int)std::lround((radius - inset) * std::cos(angle)), cy + (int)std::lround((radius - inset) * std::sin(angle))), ink); // sim-math-ok
		}
	}
	ScreenSurface->Fill_Rect(well, Rect(cx - ScreenLine, cy - ScreenLine, 2 * ScreenLine, 2 * ScreenLine), ink);

	int const reach = (int)std::lround(radius * 0.72);
	for (int offset = -ScreenLine; offset < ScreenLine + 1; offset++) {
		if (opening) {
			ScreenSurface->Draw_Line(well, Point2D(cx + offset, cy), Point2D(cx + offset + reach, cy - reach), ink);
		} else {
			ScreenSurface->Draw_Line(well, Point2D(cx - reach + offset, cy - reach), Point2D(cx + reach + offset, cy + reach), ink);
		}
	}

	if (opening) {
		int const first = MAX_RADAR_FRAMES - WIPE_FRAMES;
		Rect const track(cx - well.Width / 4, well.Height * 31 / 50, well.Width / 2, 6 * ScreenLine);
		Draw_Outline(track, ink);
		int const inside = track.Width - 4 * ScreenLine;
		int const filled = inside * std::clamp(RadarAnimFrame, 0, first) / first;
		if (filled > 0) {
			ScreenSurface->Fill_Rect(well, Rect(track.X + 2 * ScreenLine, track.Y + 2 * ScreenLine, filled, 2 * ScreenLine), DSurface::Build_Hicolor_Pixel(235, 235, 235));
		}
	}
}


/***********************************************************************************************
 * RadarClass::Init_Clear -- Sets the radar map to a known state.                              *
 *                                                                                             *
 *    This routine is used to initialize the radar map at the start of the scenario. It        *
 *    sets the radar map position and starts it in the disabled state.                         *
 *                                                                                             *
 * INPUT:   theater  -- The theater that the scenario is starting (unused by this routine).    *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   12/22/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
void RadarClass::Init_Clear(void)
{
	BASECLASS::Init_Clear();
	DebugString("RadarClass::Init_Clear\n");

	RadarState 				= RSTATE_INACTIVE;
	RadarMode 				= RMODE_UNAVAILABLE;
	RadarAnimFrame 			= 0;
	RadarAnimTimer 			= 0;
	DoesRadarExist 			= false;
	IsToRedraw 				= true;
	BackgroundStack.Clear();
	PixelStack.Clear();

	DebugString("RadarClass::Init_Clear done\n");
}


/// <summary>
/// Handles the radar initialization required for the player's house.
/// This routine fetches the radar frame artwork, which is drawn from whichever mix files the
/// player's side has mounted.
/// </summary>
void RadarClass::Init_For_House(void)
{
	DebugString("RadarClass::Init_For_House()\n");
	RadarAnim = NULL;
	delete RadarAnimDrawer;
	RadarAnimDrawer = NULL;

	// A side that uses the Yuri file names draws its radar logo from RADARY.SHP in the colors of
	// RADARYURI.PAL; one whose archives lack either file keeps the RADAR.SHP logo.
	if (Prepared_Side_Uses_Yuri_Names()) {
		void const * shape = MFCD::Retrieve("RADARY.SHP");
		void const * colors = MFCD::Retrieve("RADARYURI.PAL");
		if (shape != NULL && colors != NULL) {
			PaletteClass pal;
			memmove(&pal, colors, sizeof(pal));
			for (int i = 0; i < PaletteClass::COLOR_COUNT; i++) {
				pal[i] = RGBClass(pal[i].Get_Red() * 4, pal[i].Get_Green() * 4, pal[i].Get_Blue() * 4);
			}
			RadarAnim = shape;
			RadarAnimDrawer = new ConvertClass(pal, pal, *VisibleSurface, 1, false);
		}
	}
	if (RadarAnim == NULL) {
		RadarAnim = MFCD::Retrieve("RADAR.SHP");
	}
	TopShape = MFCD::Retrieve("TOP.SHP");
}


/// <summary>
/// Drops the artwork Init_For_House fetched, so that nothing points into the side's archives
/// once they are released. The map must not be drawn until Init_For_House runs again.
/// </summary>
void RadarClass::Clear_For_House(void)
{
	RadarAnim = NULL;
	delete RadarAnimDrawer;
	RadarAnimDrawer = NULL;
	TopShape = NULL;
}


/***********************************************************************************************
 * RadarClass::Draw_It -- Displays the radar map of the terrain.                               *
 *                                                                                             *
 *    This is used to display the radar map that appears in the lower                          *
 *    right corner. The main changes to this map are the vehicles and                          *
 *    structure pixels.                                                                        *
 *                                                                                             *
 * INPUT:      none                                                                            *
 *                                                                                             *
 * OUTPUT:     none                                                                            *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   04/24/1991 JLB : Created.                                                                 *
 *   05/08/1994 JLB : Converted to member function.                                            *
 *=============================================================================================*/
void RadarClass::Draw_It(bool forced)
{
	BASECLASS::Draw_It(forced);

	if (Debug_Map) {
		FullRedraw = false;
		IsToRedraw = false;
		return;
	}

	Apply_Screen_Size();

	FullRedraw = FullRedraw == true || forced == true;
	IsToRedraw = IsToRedraw == true || FullRedraw == true;

	if (FullRedraw && TopShape != NULL && !Modern_Interface()) {
		Draw_Shape(*SidebarSurface, *SidebarDrawer, (ShapeSet const *)TopShape, 0, Point2D(RadX, TOP_Y), SidebarSurface->Get_Rect());
	}

	if (RadarState != RSTATE_ACTIVE) {

		if (RadarState != RSTATE_INACTIVE) {
			if (!RadarAnimTimer) {
				RadarAnimTimer = 4;
				IsToRedraw = true;

				if (RadarState == RSTATE_DEACTIVATING) {
					RadarAnimFrame--;
					if (RadarAnimFrame == 0) {
						RadarState = RSTATE_INACTIVE;
					}
				} else {
					RadarAnimFrame++;
					if (RadarAnimFrame == MAX_RADAR_FRAMES) {
						RadarState = RSTATE_ACTIVE;
						FullRedraw = true;
					}
				}
			}
		}

		if (IsToRedraw == true) {
			IsToRedraw = (FullRedraw == true);
			Draw_Housing_Art(RadarAnimFrame);
			LastDrawRect = Rect(RadX, RadY, RadWidth, RadHeight);
		}
	}

	Process_Radar_Events();
	Render_Radar();

	if (RadarState == RSTATE_ACTIVE) {
		switch (RadarMode) {
			case RMODE_TACTICAL:
				break;

			case RMODE_PLAYER_NAMES:
				if (IsToRedraw == true) {
					IsToRedraw = false;
					if (FullRedraw) {
						Draw_Open_Housing();
						Draw_Names();
						LastDrawRect = Rect(RadX, RadY, RadWidth, RadHeight);
					} else {
						Draw_Names();
						LastDrawRect = Rect(RadX + RadOffX, RadY + RadOffY, RadPWidth, RadPHeight);
					}
				}
			break;

			case RMODE_MOVIE:
				Play_Movie();
				break;

			default:
				if (IsToRedraw == true) {
					IsToRedraw = false;
					Draw_Housing_Art(0);
					LastDrawRect = Rect(RadX, RadY, RadWidth, RadHeight);
				}
				break;
		}
	}

	// On the screen picture the well without a map, opening and closing is drawn by code, again only when what it shows
	// changes; the player names and a movie are drawn on the sidebar surface and shown scaled up.
	if (Draws_Screen_Transition()) {
		RadarWellType const well = Radar_Well();
		int const frame = well == RadarWellType::OPENING ? RadarAnimFrame : 0;
		int const key = ((int)well * 100 + frame) * 100 + Wipe_Step();
		if (key != ScreenWellKey || FullRedraw) {
			ScreenWellKey = key;
			Draw_Screen_Transition();
		}
	} else {
		ScreenWellKey = -1;
		if (ScreenSurface != NULL && !Is_Radar_Tactical() && LastDrawRect.Is_Valid()) {
			ScreenSurface->Blit_From(ScreenSurface->Get_Rect(), *SidebarSurface, Hud_Layout().Radar);
		}
	}

	if (FullRedraw == true) {
		FullRedraw = false;
		Map.OptionsButton.Draw_Me(true);
		if (!Modern_Interface()) {
			Map.DiplomacyButton.Draw_Me(true);
		}
		Map.Repair.Draw_Me(true);
		Map.Upgrade.Draw_Me(true);
	}
}


void RadarClass::Noop(int, int)
{

}


/***********************************************************************************************
 * RadarClass::Click_Cell_Calc -- Determines what cell the pixel coordinate is over.           *
 *                                                                                             *
 *    This routine will examine the pixel coordinate provided and determine what cell it       *
 *    represents. If the radar map is not active or the coordinates are not positioned over    *
 *    the radar map, then it will fall into the base class corresponding routine.              *
 *                                                                                             *
 * INPUT:   x,y   -- The pixel coordinate to convert into a cell number.                       *
 *                                                                                             *
 * OUTPUT:  Returns with the cell number that the coordinate is over or -1 if not over any     *
 *          cell.                                                                              *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   12/22/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
Cell RadarClass::Click_Cell_Calc(Point2D const & point) const
{
	Point2D pixel = point;
	Coord coord = TacticalMap->Pixel_To_Coord(pixel);

	if (coord != COORD_NONE) {
		if (Debug_Map) {
			return(TacticalMap->Pixel_To_Cell(pixel));
		} else {
			return(TacticalMap->Pixel_To_Cell(pixel));
		}
	}

	return(CELL_NONE);
}


/***********************************************************************************************
 * RadarClass::Map_Cell -- Updates radar map when a cell becomes mapped.                       *
 *                                                                                             *
 *    This routine will update the radar map if a cell becomes mapped.                         *
 *                                                                                             *
 * INPUT:   cell  -- The cell that is being mapped.                                            *
 *                                                                                             *
 *          house -- The house that is doing the mapping.                                      *
 *                                                                                             *
 * OUTPUT:  bool; Was the cell mapped (for the first time) by this routine?                    *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   12/22/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
bool RadarClass::Map_Cell(Cell const & cell, HouseClass * house)
{
	if (BASECLASS::Map_Cell(cell, house)) {
		return(true);
	}
	return(false);
}


/***********************************************************************************************
 * RadarClass::AI -- Processes radar input (non-tactical).                                     *
 *                                                                                             *
 *    This routine intercepts any player input that concerns the radar map, but not those      *
 *    areas that represent the tactical map. These are handled by the tactical map AI          *
 *    processor. Primarily, this routine handles the little buttons that border the radar      *
 *    map.                                                                                     *
 *                                                                                             *
 * INPUT:   input -- The player input code.                                                    *
 *                                                                                             *
 *          x,y   -- Mouse coordinate parameters to use.                                       *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   12/23/1994 JLB : Created.                                                                 *
 *   12/26/1994 JLB : Moves tactical map with click or drag.                                   *
 *   12/31/1994 JLB : Uses mouse coordinate parameters.                                        *
 *=============================================================================================*/
void RadarClass::AI(KeyNumType & input, Point2D const & xy)
{
	BASECLASS::AI(input, xy);

	if (IngameVQ.Count() > 0 && RadarMode != RMODE_MOVIE && !Is_Speaking()) {
		Speak(VOX_INCOMING_TRANSMISSION, true);
		// Until the movie starts, gamemd drops every other announcer line (0x6579c0).
		Block_Speech();
		SuspendedRadarMode = RadarMode;
		Radar_Activate(3);
	}

	// gamemd's radar lifts the announcer's block each frame that neither a radar movie nor the chronoshift screen
	// effect holds it (RadarClass::Update, 0x653850).
	if (RadarMode != RMODE_MOVIE && !Chrono_Screen_Effect_Is_Running()) {
		Unblock_Speech();
	}
}


/// <summary>
/// Moves the tactical view so that it centers on the cell, or as close to it as the edges of the playable area allow.
/// </summary>
/// <param name="cell">The cell a click on the radar picked. The map's corner cell stands for none and moves nothing.</param>
void RadarClass::Center_View_On(Cell cell)
{
	if (cell.X == 0 && cell.Y == 0) {
		return;
	}

	/*
	 * The tactical map is isometric, so the click is kept on the playable
	 * area by clamping the diagonal coordinates rather than X and Y directly:
	 * (cell.X - cell.Y) is the horizontal screen axis (side_edge) and
	 * (cell.X + cell.Y) is the vertical axis (top_edge/bottom_edge). Each
	 * limit is the play area pulled in by half the tactical view, so the view
	 * stays on the map.
	 */
	int side_edge = Map.PlayRect.Width - (TacticalRect.Width / ISO_TILE_PIXEL_W + 2) / 2 - 1;
	int half_view_height = TacticalRect.Height / (2 * ISO_TILE_PIXEL_H);
	int top_edge = half_view_height + Map.PlayRect.Width + 1;
	int bottom_edge = 2 * Map.PlayRect.Height - half_view_height + Map.PlayRect.Width - 1;

	int adjust;

	if ((cell.Y - cell.X) > side_edge) {
		adjust = (cell.Y - cell.X) - side_edge;
		cell.Y -= adjust;
		cell.X += adjust;
	}

	if ((cell.X - cell.Y) > side_edge - 1) {
		adjust = (cell.X - cell.Y) - side_edge + 1;
		cell.Y += adjust;
		cell.X -= adjust;
	}

	if ((cell.X + cell.Y) < top_edge) {
		adjust = top_edge - cell.Y - cell.X;
		cell.X += adjust;
		cell.Y += adjust;
	}

	if ((cell.X + cell.Y) > bottom_edge) {
		adjust = (cell.X + cell.Y) - bottom_edge;
		cell.X -= adjust;
		cell.Y -= adjust;
	}

	Coord coord = Map[cell].Cell_Coord();
	Camera_Note_Jump();
	Map.Set_Tactical_Position(coord);
	Map.Flag_To_Redraw(GS_REDRAW_TACTICAL);
}


// Does a right click on the radar move the view? It always does in the Classic control scheme, as in gamemd
// (RadarClass::RTacticalClass::Action, 0x6539D0).
static bool Right_Click_Moves_View(void)
{
	return(HotkeyScheme == KEYBOARD_SCHEME_CLASSIC || Options.MinimapRightClick);
}


/***********************************************************************************************
 * RadarClass::RTacticalClass::Action -- I/O function for the radar map.                       *
 *                                                                                             *
 *    This is the main action function for handling player I/O on the radar map. It processes  *
 *    mouse clicks as well as mouse moves.                                                     *
 *                                                                                             *
 * INPUT:   flags -- The event flags that trigger this function call.                          *
 *                                                                                             *
 *          key   -- Reference the keyboard event that applies to the trigger event.           *
 *                                                                                             *
 * OUTPUT:  Should further processing of the input list be aborted?                            *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/08/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
int RadarClass::RTacticalClass::Action(unsigned flags, KeyNumType & key)
{
	if (flags & (RIGHTHELD|LEFTHELD)) {
		return(false);
	}

	if (Map.Is_Playing_Movie()) {
		return(false);
	}

	if (!Map.Is_Radar_Tactical()) {
		return(false);
	}

	int			x,y;							// Sub cell pixel coordinates.

	/*
	**	Set some working variables that depend on the mouse position. For the press
	**	or release event, special mouse queuing storage variables are used. Other
	**	events must use the current mouse position globals.
	*/
	if (flags & (LEFTPRESS|LEFTRELEASE|RIGHTPRESS|RIGHTRELEASE)) {
		x = Keyboard->MouseQX;
		y = Keyboard->MouseQY;
	} else {
		x = Get_Mouse_X();
		y = Get_Mouse_Y();
	}

	Point2D const on_radar = Map.Radar_Surface_Point(Point2D(x, y));
	x = on_radar.X;
	y = on_radar.Y;

	/*
	**	See if the mouse is over the radar general area, but not yet
	**	over the active region of the radar map. In such a case, the
	**	mouse is overridden to be the normal cursor and no other
	**	action is performed.
	*/
	if (x < Map.RadarRect.X || x >= Map.RadarRect.X+Map.RadarRect.Width || y < Map.RadarRect.Y || y >= Map.RadarRect.Y+Map.RadarRect.Height) {
		Map.Override_Mouse_Shape(MOUSE_NORMAL);
		return(false);
	}

	Point2D click(x,y);

	Cell			cell(0,0);                  // cell num click happened over
	bool			shadow;                     // is the cell in shadow or not
	ObjectClass * object = NULL;                // what object is in the cell
	ActionType 	action = ACTION_NONE;           // Action possible with currently selected object.

	Map.Resolve_Radar_Point(click, cell, object);
	if (cell != CELL_NONE) {
		Coord coord = cell.As_Coord();
		coord.Z = Map.Get_Height_GL(coord);
		shadow	= (Map.Is_Shrouded(coord) && MainWindow);

		// The press moves the view, and neither it nor the release touches the selection or a pending mode.
		if ((flags & (RIGHTPRESS|RIGHTRELEASE)) != 0 && Right_Click_Moves_View()) {
			if (flags & RIGHTPRESS) {
				Map.Center_View_On(cell);
			}
			GadgetClass::Action(0, key);
			return(true);
		}

		/*
		**	If there is a currently selected object, then the action to perform if
		**	the left mouse button were clicked must be determined.
		*/
		if (Map.IsTargettingMode != SUPER_NONE) {
			// A super weapon being aimed takes the radar click ahead of the selected objects (RadarClass::RTacticalClass::Action, 0x653A60).
			action = SuperWeaponTypes[Map.IsTargettingMode]->What_Action(cell, object);
		} else if (CurrentObject.Count()) {
			if (object) {
				action = Best_Selected_Object()->What_Action(object);
			} else {
				action = Best_Selected_Object()->What_Action(cell);
			}
		}

		if (action != ACTION_NONE) {

			/*
			**	If this is not a valid radar map action then we are not going to do
			**	anything.
			*/
			switch (action) {
				case ACTION_MOVE:
				case ACTION_NOMOVE:
				case ACTION_ATTACK:
				case ACTION_ENTER:
				case ACTION_CAPTURE:
				case ACTION_SABOTAGE:
				case ACTION_HARVEST:
				case ACTION_GUARD_AREA:
				case ACTION_NUKE_BOMB:
				case ACTION_LIGHTNING_STORM:
				case ACTION_PARA_DROP:
				case ACTION_AMER_PARA_DROP:
				case ACTION_PSYCHIC_DOMINATOR:
				case ACTION_SPY_PLANE:
				case ACTION_PSYCHIC_REVEAL:
					break;

				default:
					action = ACTION_NONE;
					object = NULL;
					break;
			}
		}

		if (action != ACTION_NONE) {

			/*
			**	When the mouse buttons aren't pressed, only the mouse cursor shape is processed.
			**	The shape changes depending on what object the mouse is currently over and what
			**	object is currently selected.
			*/
			if (flags & LEFTUP) {
				Map.Mouse_Left_Up(cell, shadow, object, action, true);
			}

				/*
				**	Normal actions occur when the mouse button is released. The press event is
				**	intercepted and possible rubber-band mode is flagged.
				*/
				if (flags & LEFTRELEASE && !drag_select_aborted) {
					Map.Mouse_Left_Release(Coord(cell), cell, object, action, true);
				}

			if (flags & RIGHTRELEASE) {
				Map.Mouse_Right_Release(Point2D(0,0));
			}

		} else {

			Map.Set_Default_Mouse(MOUSE_NORMAL, true);

			if (flags & LEFTPRESS) {
				Map.Center_View_On(cell);
			}
		}
	}
	GadgetClass::Action(0, key);
	return(true);
}


/***********************************************************************************************
 * RadarClass::Set_Map_Dimensions -- Sets the tactical map dimensions.                         *
 *                                                                                             *
 *    This routine is called when the tactical map changes its dimensions. This occurs when    *
 *    the tactical map moves and when the sidebar pops on or off.                              *
 *                                                                                             *
 * INPUT:   x,y   -- The cell coordinate of the upper left corner of the tactical map.         *
 *                                                                                             *
 *          w,y   -- The cell width and height of the tactical map.                            *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/08/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
void RadarClass::Set_Map_Dimensions(Rect const & size, bool reset_cells, int cell_height, bool refresh_map)
{
	BASECLASS::Set_Map_Dimensions(size, reset_cells, cell_height, refresh_map);
}


/***********************************************************************************************
 * RadarClass::Set_Tactical_Position -- Sets the map's tactical position and adjusts radar to  *
 *                                                                                             *
 *    This routine is called when the tactical map is to change position. The radar map might  *
 *    be adjusted as well by this routine.                                                     *
 *                                                                                             *
 * INPUT:   coord -- The new coordinate to use for the upper left corner of the tactical       *
 *                   map.                                                                      *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   08/17/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
void RadarClass::Set_Tactical_Position(Coord const & coord)
{
	TacticalMap->Set_Tactical_Position(coord);
}


/***********************************************************************************************
 * RadarClass::Cell_On_Radar -- Determines if a cell is currently visible on radar.            *
 *                                                                                             *
 *    This routine will examine the specified cell number and return whether it is visible     *
 *    on the radar map. This depends on the radar map position.                                *
 *                                                                                             *
 * INPUT:   cell  -- The cell number to check.                                                 *
 *                                                                                             *
 * OUTPUT:  Is the specified cell visible on the radar map currently?                          *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/03/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
bool RadarClass::Cell_On_Radar(Cell const & cell)
{
	return(In_Local_Radar(cell));
}


/***********************************************************************************************
 * Draw_Names -- draws players' names on the radar map                                         *
 *                                                                                             *
 * INPUT:                                                                                      *
 *      none.                                                                                  *
 *                                                                                             *
 * OUTPUT:                                                                                     *
 *      none.                                                                                  *
 *                                                                                             *
 * WARNINGS:                                                                                   *
 *      none.                                                                                  *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/07/1995 BRR : Created.                                                                 *
 *=============================================================================================*/
void RadarClass::Draw_Names(void)
{
	int c_idx;
	HousesType house;
	HouseClass * ptr;
	int y;
	char txt[40];
	HousesType h;
	int kills;
	ColorScheme * color;
	TextPrintType style;

	/*
	**	Do nothing if the sidebar isn't there
	*/
	if (!Map.IsSidebarActive) {
		return;
	}

	Draw_Open_Housing();

	y = RadY + RadOffY+(2);

	std::vector<HouseClass *> players;
	for (house = HOUSE_FIRST; house < Houses.Count(); house++) {
		ptr = Houses[house];
		if (ptr && ptr->Class->IsMultiplay && !ptr->IsObserver) {
			players.push_back(ptr);
		}
	}

	int const header_height = 6 + 1 + 2*2/*RESFACTOR*/;
	int const row_height = 8 + 1;
	RadarNameLayoutType const layout = Radar_Name_Layout((int)players.size(), RadY + RadOffY + RadIHeight - y, header_height, row_height);
	int const column_width = RadIWidth / layout.Columns;

	if (layout.Header) {
		Fancy_Text_Print(TXT_NAME_COLON, *SidebarSurface, SidebarSurface->Get_Rect(), Point2D(RadX + RadOffX, y), Fetch_Scheme_By_Name(DEFAULT_GADGET_SCHEME), TBLACK, TextPrintType(TPF_EFNT | TPF_NOSHADOW));
		Fancy_Text_Print(TXT_KILLS_COLON, *SidebarSurface, SidebarSurface->Get_Rect(), Point2D(RadX + RadOffX + RadIWidth - 2, y), Fetch_Scheme_By_Name(DEFAULT_GADGET_SCHEME), TBLACK, TextPrintType(TPF_RIGHT | TPF_EFNT | TPF_NOSHADOW));
		SidebarSurface->Draw_Line(Point2D(RadX + RadOffX, y + 6+1), Point2D(RadX + RadOffX + RadIWidth - 1, y + 6+1), SidebarDrawer->Convert_Pixel(LTGREY));
		y += header_height;
	}

	int const top = y;
	int const kills_width = Font_From_TPF(TextPrintType(TPF_EFNT | TPF_NOSHADOW))->String_Pixel_Width("000");
	for (int place = 0; place < (int)players.size(); place++) {
		ptr = players[place];
		int const x = RadX + RadOffX + (place / layout.Rows) * column_width;
		y = top + (place % layout.Rows) * row_height;

		/*
		**	Decode this house's color
		*/
		c_idx = House_Display_Scheme(ptr);

		if (ptr->IsDefeated) {
			color = Fetch_Scheme_By_Name(DEFAULT_GADGET_SCHEME);
			style = TextPrintType(TPF_EFNT | TPF_NOSHADOW);
		} else {
			color = ColorSchemes[c_idx];
			style = TextPrintType(TPF_EFNT | TPF_USE_GRAD_PAL | TPF_NOSHADOW);
		}

		/*
		**	Initialize our message
		*/
		txt[0] = 0;
		snprintf(txt, sizeof(txt), "%s", Session.Shown_Name(ptr).c_str());

		if (strlen(txt) == 0) {
			strcpy(txt,"________");
		}

		/*
		**	Print the player name, and the # of kills
		*/
		if (strlen(txt) > 18) {
			txt[18] = '.';
			txt[19] = '\0';
		}
		// Beside other columns a long name is cut at the kills of its own column.
		Rect name_area = SidebarSurface->Get_Rect();
		if (layout.Columns > 1) {
			name_area.Width = x + column_width - 2 - kills_width;
		}
		Fancy_Text_Print(txt, *SidebarSurface, name_area, Point2D(x, y), color, TBLACK, style);

		kills = 0;
		for (h = HOUSE_FIRST; h < ARRAY_SIZE(ptr->UnitsKilled); h++) {
			kills += ptr->UnitsKilled[h];
			kills += ptr->BuildingsKilled[h];
		}
		sprintf(txt, "%2d", kills);
		Fancy_Text_Print(txt, *SidebarSurface, SidebarSurface->Get_Rect(), Point2D(x + column_width - 2, y), color, TBLACK, TextPrintType(style | TPF_RIGHT));
	}
}


/// <summary>
/// Handles the sidebar moving to the other side of the screen.
/// This routine drags the radar's click region along with the sidebar and forces the radar to
/// redraw itself in its new home.
/// </summary>
void RadarClass::Reposition_Sidebar(void)
{
	BASECLASS::Reposition_Sidebar();

	// The modern panel's radar box follows the map's shape, so the radar is laid out again and its picture built again when the box changed.
	if (Modern_Interface() && SidebarSurface != NULL) {
		int const width = RadPWidth;
		int const height = RadPHeight;
		Lay_Out_Radar();
		if ((RadPWidth != width || RadPHeight != height) && RadarSurface != NULL && RadarRect.Is_Valid()) {
			Refit_Radar();
		}
	}
	RadarButton.Set_Position(RadX + Sidebar_Screen_X(), RadY + Sidebar_Screen_Y());
	RadarButton.Flag_To_Redraw();
	FullRedraw = true;
}


/// <summary>
/// Sets the local map dimensions and refits the radar to them.
/// The radar shows the local map rather than the whole playfield, so this routine works out
/// where the visible portion lands in radar cell space and how large a rectangle it needs.
/// </summary>
/// <param name="size">The new local map rectangle.</param>
void RadarClass::Set_Local_Dimensions(Rect const & size)
{
	BASECLASS::Set_Local_Dimensions(size);
	Fit_Radar_To_Local();
}


/// <summary>
/// Works out the radar cell space and the radar rectangle of the local map. It changes nothing but the radar.
/// </summary>
void RadarClass::Fit_Radar_To_Local(void)
{
	RadarRect.Y = 10000;
	RadarRect.X = 10000;
	RadarRect.Height = 0;
	RadarRect.Width = 0;

	Cell corner(LocalRect.Y + LocalRect.X + 1, LocalRect.Y + PlayRect.Width - LocalRect.X);
	Cell corner2(corner);
	int x = LocalRect.Width - 1;
	int y = 1 - LocalRect.Width;
	Cell opposite = corner + Cell(x, y);

	RadarX = corner2.Y - corner.X;
	field_149C = opposite.X - opposite.Y;
	RadarY = -1;

	Map.Reset_Iterator();
	CellClass * iter = Iterate();

	while (iter != NULL) {
		Cell cell = iter->CellID;

		if (In_Local_Radar(cell)) {

			if (RadarY == -1) {
				RadarY = iter->CellID.X + iter->CellID.Y;
			}

			cell = iter->CellID;
			Rect r = Cell_Radar_Rect(cell);

			if (r.X < RadarRect.X) {
				RadarRect.X = r.X;
			} else if (r.X + r.Width > RadarRect.X + RadarRect.Width) {
				RadarRect.Width = r.X + r.Width - RadarRect.X;
			}

			if (r.Y < RadarRect.Y) {
				RadarRect.Y = r.Y;
			} else if (r.Y + r.Height > RadarRect.Y + RadarRect.Height) {
				RadarRect.Height = r.Y + r.Height - RadarRect.Y;
			}
		}
		iter = Iterate();
	}

	ShapeWidth = std::max(0, RadarRect.Width);
	ShapeHeight = std::max(0, RadarRect.Height);
}


/// <summary>
/// Builds the radar image for the current map.
/// This routine discards any radar surfaces already in hand and creates fresh ones sized to
/// fit the map into the radar pane, centering the picture when the map is too small to fill
/// it. The building footprints are recomputed to suit the new zoom.
/// </summary>
void RadarClass::Compute_Radar_Image(void)
{
	if (!RadarRect.Is_Valid()) {
		return;
	}

	RadarRect.Y = 0;
	RadarRect.X = 0;

	if (BackgroundSurface != NULL) {
		delete BackgroundSurface;
		BackgroundSurface = NULL;
	}
	if (BackgroundColors != NULL) {
		delete BackgroundColors;
		BackgroundColors = NULL;
	}
	if (PixelFlags != NULL) {
		delete [] PixelFlags;
		PixelFlags = NULL;
	}

	Compute_Background(RadarRect, RadarRect, true);

	RadarRect.Width = BackgroundSurface->Get_Width();
	RadarRect.Height = BackgroundSurface->Get_Height();

	Rect const area = Image_Area();
	RadarRect.X = area.X;
	if (RadarRect.Width < area.Width) {
		RadarRect.X += (area.Width - RadarRect.Width) / 2;
	}

	RadarRect.Y = area.Y;
	if (RadarRect.Height < area.Height) {
		RadarRect.Y += (area.Height - RadarRect.Height) / 2;
	}

	if (RadarSurface != NULL) {
		delete RadarSurface;
		RadarSurface = NULL;
	}

	RadarSurface = new DSurface(BackgroundSurface->Get_Width(), BackgroundSurface->Get_Height());
	RadarSurface->Fill(TBLACK);

	Compute_Foundations();
}


/// <summary>
/// Builds the scaled down radar picture from the map's cell colors.
/// On its first pass this routine allocates the radar background surface and settles on a
/// zoom factor that fits the whole map into the radar pane. It then resamples the requested
/// region of the background color array onto that surface, averaging together the cells that
/// have to share a radar pixel.
/// </summary>
/// <param name="cell_rect">The extent of the radar background color array.</param>
/// <param name="update_rect">The region to resample. When filling in, an invalid rectangle is
/// widened to cover the entire map.</param>
/// <param name="fill_in">Should the background colors be gathered from the map first?</param>
/// <returns>Returns with the region of the radar surface that was rewritten.</returns>
Rect RadarClass::Compute_Background(Rect const & cell_rect, Rect & update_rect, bool fill_in)
{
	if (fill_in && !update_rect.Is_Valid()) {

		/*
		 * If we need to fill in the colors and the update rect is invalid, fill in the entire map.
		 */
		update_rect = cell_rect;
	}

	if (BackgroundColors == NULL) {

		/*
		 * Allocate and initialize the background color array.
		 */
		BackgroundColors = new RGBClass[cell_rect.Height * cell_rect.Width];
		memset(BackgroundColors, 0, cell_rect.Height * cell_rect.Width * sizeof(RGBClass));	/// Redundant; the array elements are already cleared by their constructor.
		RadarCellWidth = cell_rect.Width;
		RadarCellHeight = cell_rect.Height;
	}

	if (fill_in) {

		/*
		 * Fill in the background colors for the specified update rectangle.
		 */
		Fill_In_Background(cell_rect, update_rect);
	}

	int rect1_width = cell_rect.Width;
	float zoom_scale = ZoomFactor;
	int surface_width;
	int surface_height;

	if (BackgroundSurface == NULL) {

		/*
		 * If the drawing surface does not exist, calculate zoom and surface size.
		 */
		Rect const area = Image_Area();
		zoom_scale = area.Width / (float)rect1_width;
		float scaled_height = cell_rect.Height * zoom_scale;
		if (scaled_height < area.Height) {

			/*
			 * Height fits within limit.
			 */
			surface_width = area.Width;
			surface_height = scaled_height;
		} else {

			/*
			 * Otherwise scale to fit height and adjust width.
			 */
			zoom_scale = area.Height / (float)cell_rect.Height;
			float scaled_width = rect1_width * zoom_scale;
			surface_width = scaled_width;
			surface_height = area.Height;
		}
		ZoomFactor = zoom_scale;

		/*
		 * Create the radar drawing surface with calculated dimensions.
		 */
		BackgroundSurface = new BSurface(surface_width, surface_height, 2);
		BackgroundSurface->Fill(TBLACK);
	} else {

		/*
		 * If surface already exists, use its current dimensions.
		 */
		surface_width = BackgroundSurface->Get_Width();
		surface_height = BackgroundSurface->Get_Height();
	}

	/*
	 * Compute scaling ratios from cell space to surface space.
	 */
	float pixels_per_cell_x = (float)cell_rect.Width / (float)surface_width;
	float pixels_per_cell_y = (float)cell_rect.Height / (float)surface_height;
	float inv_area = 1.0 / (pixels_per_cell_x * pixels_per_cell_y);

	unsigned short *data = (unsigned short *)BackgroundSurface->Lock();

	/*
	 * Calculate the pixel rectangle on the surface corresponding to the update rectangle.
	 */
	int surf_left = (int)(update_rect.X * zoom_scale);
	int surf_right = (int)((update_rect.X + update_rect.Width) * zoom_scale);
	surf_right = std::min(surf_right + 1, surface_width);

	int surf_top = (int)(update_rect.Y * zoom_scale);
	int surf_bottom = (int)((update_rect.Y + update_rect.Height) * zoom_scale);
	surf_bottom = std::min(surf_bottom + 1, surface_height);

	float src_x = surf_left / zoom_scale;
	float src_y = surf_top / zoom_scale;

	if (surf_top < surf_bottom) {

		unsigned short *row_data = data + surf_left + surface_width * surf_top;
		for (int surfy = surf_top; surfy < surf_bottom; ++surfy) {

			/*
			 * Compute vertical source range for this surface row.
			 */
			int src_y_min = std::min(RadarCellHeight, (int)src_y);
			float src_y_end = src_y + pixels_per_cell_y;
			int src_y_max = std::min(RadarCellHeight, (int)src_y_end + 1);

			if (surf_left < surf_right) {

				unsigned short *pixel_data = row_data;

				for (int surfx = surf_left; surfx < surf_right; ++surfx) {

					/*
					 * Accumulate RGB values for the surface pixel.
					 */
					float accum_r = 0.0f;
					float accum_g = 0.0f;
					float accum_b = 0.0f;

					int src_x_min = std::min(RadarCellWidth, (int)src_x);
					float src_x_end = src_x + pixels_per_cell_x;
					int src_x_max = std::min(RadarCellWidth, (int)src_x_end + 1);

					for (int srcy = src_y_min; srcy < src_y_max; ++srcy) {

						/*
						 * Compute vertical weighting for partial pixels.
						 */
						float y_weight;
						if (src_y_max - src_y_min <= 1) {
							y_weight = pixels_per_cell_y;
						} else if (srcy == src_y_min) {
							y_weight = (float)(srcy + 1) - src_y;
						} else if (srcy == src_y_max - 1) {
							y_weight = src_y_end - (float)srcy;
						} else {
							y_weight = 1.0f;
						}

						int idx = src_x_min + srcy * rect1_width;

						for (int srcx = src_x_min; srcx < src_x_max; ++srcx, ++idx) {

							/*
							 * Compute horizontal weighting for partial pixels.
							 */
							float x_weight;
							if (src_x_max - src_x_min <= 1) {
								x_weight = pixels_per_cell_x;
							} else if (srcx == src_x_min) {
								x_weight = (float)(srcx + 1) - src_x;
							} else if (srcx == src_x_max - 1) {
								x_weight = src_x_end - (float)srcx;
							} else {
								x_weight = 1.0f;
							}

							float weight = x_weight * y_weight * inv_area;

							/*
							 * Add weighted contribution of the source cell color.
							 */
							if (idx < RadarCellHeight * RadarCellWidth) {
								RGBClass &color = BackgroundColors[idx];
								accum_r += (float)color.Get_Red() * weight;
								accum_g += (float)color.Get_Green() * weight;
								accum_b += (float)color.Get_Blue() * weight;
							}
						}
					}

					/*
					 * Clamp final color values to 0-255 and write to surface.
					 */
					*pixel_data++ = DSurface::Build_Hicolor_Pixel(std::min(255, (int)(accum_r + 0.5)), std::min(255, (int)(accum_g + 0.5)), std::min(255, (int)(accum_b + 0.5)));
					src_x = src_x_end;
				}
			}

			src_x = surf_left / zoom_scale;
			src_y = src_y_end;
			row_data += surface_width;
		}
	}

	BackgroundSurface->Unlock();

	/*
	 * Initialize pixel redraw flags if not already done.
	 */
	int pixel_count = (surface_width * surface_height) / 8 + 1;
	if (PixelFlags == NULL) {
		PixelFlags = new unsigned char[pixel_count];
		memset(PixelFlags, 0, pixel_count);
	}

	/*
	 * Return the rectangle of the surface that was updated.
	 */
	return(Rect(surf_left, surf_top, surf_right - surf_left, surf_bottom - surf_top));
}


/// <summary>
/// Fills in the radar background colors for a region of the map.
/// This routine asks every visible cell for its low and high terrain colors and stores them
/// into the radar background color array. That array is the source data the radar image is
/// scaled down from.
/// </summary>
/// <param name="cell_rect">The extent of the radar background color array.</param>
/// <param name="update_rect">The region of that array to fill in.</param>
void RadarClass::Fill_In_Background(Rect const & cell_rect, Rect const & update_rect)
{
	Reset_Iterator();
	CellClass * iter = Map.Iterate();

	int a = 2 * Map.LocalRect.X - Map.PlayRect.Width + 1;

	while (iter != NULL) {

		int x = iter->CellID.X;
		int y = iter->CellID.Y;

		if (x + y >= RadarY) {
			int origx = x - y - a;
			int origy = x + y - RadarY;
			Rect mrect(origx, origy, 2, 1);
			mrect = Intersect(mrect, update_rect);
			if (mrect.Is_Valid()) {
				int idx = mrect.X + mrect.Y * cell_rect.Width;
				RGBClass const color = iter->Cell_Color();
				if (origx == update_rect.X - 1) {
					BackgroundColors[idx] = color;
				} else if (origx == update_rect.Width + update_rect.X - 1) {
					BackgroundColors[idx] = color;
				} else {
					BackgroundColors[idx] = color;
					BackgroundColors[idx+1] = color;
				}
			}
		}
		iter = Map.Iterate();
	}
}


/// <summary>
/// Converts a map cell into its place in radar cell space.
/// The radar flattens the isometric map into a rectangular grid of background colors, two
/// entries wide for every cell. This routine is what maps a cell onto that grid, narrowing
/// the half cells that hang off the left and right edges.
/// </summary>
/// <returns>Returns with the rectangle the cell occupies in the background color
/// array.</returns>
Rect RadarClass::Cell_Radar_Rect(Cell const & cell)
{
	int cellx = cell.X;
	int celly = cell.Y;
	int x = cellx - celly + RadarX;
	int y = cellx + celly - RadarY;
	int width = 2;
	if (x == -1) {
		x = 0;
		width = 1;
	} else if (x == width * LocalRect.Width - 1) {
		width = 1;
	}
	return(Rect(x, y, width, 1));
}


/// <summary>
/// Converts a map cell into its position on the radar.
/// </summary>
/// <returns>Returns with the single pixel rectangle that the cell occupies on the
/// radar.</returns>
Rect RadarClass::Cell_To_Radar_Pixel(Cell const & cell)
{
	int cellx = cell.X;
	int celly = cell.Y;
	int x = (cellx - celly + RadarX) * ZoomFactor + RadarRect.X;
	int y = (cellx + celly - RadarY) * ZoomFactor + RadarRect.Y;
	if (x == RadarRect.X - 1) x++;
	return(Rect(x, y, 1, 1));
}


/// <summary>
/// Converts a radar pixel position back into a map cell.
/// </summary>
/// <returns>Returns with the map cell that the radar pixel stands for.</returns>
Cell RadarClass::Radar_Pixel_To_Cell(Point2D const& point)
{
	float x = (point.X / ZoomFactor) - RadarX;
	float y = (point.Y / ZoomFactor) + RadarY;

	Cell cell;
	cell.X = int(((x + y) / 2) + 0.5);
	cell.Y = int(((y - x) / 2) + 0.5);

	return(cell);
}


/// <summary>
/// Flags a cell's radar background color to be recomputed.
/// The cell is only queued here -- Plot_Radar_Background does the recoloring when the radar
/// next redraws. Use this routine whenever the terrain of a cell changes appearance.
/// </summary>
void RadarClass::Radar_Background(Cell const & cell)
{
	for (int i = BackgroundStack.Count() - 1; i >= 0; i--) {
		if (BackgroundStack[i] == cell) {
			return;
		}
	}
	BackgroundStack.Add(cell);
	IsToRedraw = true;
}


/// <summary>
/// Flushes the pending radar background updates.
/// This routine recolors the radar background for every cell that Radar_Background queued up
/// and remembers the region of the radar image that will need blitting as a result.
/// </summary>
void RadarClass::Plot_Radar_Background(void)
{
	Rect r(0, 0, 0, 0);
	for (int i = BackgroundStack.Count() - 1; i >= 0; i--) {

		Cell cell = BackgroundStack[i];
		if (In_Local_Radar(cell)) {
			Rect update_rect = Cell_Radar_Rect(cell);

			int x = update_rect.X;
			update_rect = Intersect(update_rect, Rect(0, 0, RadarCellWidth, RadarCellHeight));

			if (update_rect.Is_Valid()) {
				CellClass * cptr = &Map[cell];
				int idx = update_rect.X + update_rect.Y * RadarCellWidth;
				RGBClass const color = cptr->Cell_Color();

				if (x == 0 && update_rect.Width == 1) {
					BackgroundColors[idx+1] = color;
				} else if (update_rect.Width == 1) {
					BackgroundColors[idx] = color;
				} else {
					BackgroundColors[idx] = color;
					BackgroundColors[idx+1] = color;
				}

				Rect radarcellrect(0, 0, RadarCellWidth, RadarCellHeight);
				Rect rr = Compute_Background(radarcellrect, update_rect, false);
				r = Union(r, rr);
			}
		}
	}

	BackgroundStack.Clear();
	CellRedrawRect = r;
}


/// <summary>
/// Adds an object to the radar tracking.
/// This routine registers the object at a radar pixel so that it will be drawn as a blip on
/// the next radar render. A unit that lands outside the radar surface is pulled back to the
/// nearest edge pixel; a building in that position is simply not tracked.
/// </summary>
/// <param name="point">The radar pixel to track the object at.</param>
void RadarClass::Radar_Track(TechnoClass * techno, Point2D point)
{
	Rect surfacerect = RadarSurface->Get_Rect();

	if (!surfacerect.Is_Point_Within(point)) {
		if (techno->RTTI == RTTI_BUILDING) return;

		if (point.X < surfacerect.X) {
			point.X = surfacerect.X;
		}
		if (point.X >= surfacerect.X + surfacerect.Width) {
			point.X = surfacerect.X + surfacerect.Width - 1;
		}
		if (point.Y < surfacerect.Y) {
			point.Y = surfacerect.Y;
		}
		if (point.Y >= surfacerect.Y + surfacerect.Height) {
			point.Y = surfacerect.Y + surfacerect.Height - 1;
		}
		techno->RadarPos = point;
	}

	// The radar draws only the head of a pixel's list, so the local player's own objects go
	// there and win the blip.
	if (RadarTracking.Track(point, techno, techno->House == PlayerPtr)) {
		Radar_Pixel(point);
		IsToRedraw = true;
	}
}


void RadarClass::Radar_Track_Pixel(TechnoClass * techno, Point2D const & point)
{
	if (RadarSurface->Get_Rect().Is_Point_Within(point) && RadarTracking.Track(point, techno, techno->House == PlayerPtr)) {
		Radar_Pixel(point);
		IsToRedraw = true;
	}
}


/// <summary>
/// Removes an object from the radar tracking.
/// This routine is called when a tracked object moves off a radar pixel or leaves the game.
/// The vacated pixel is flagged for redraw so that whatever lies beneath it shows through
/// again.
/// </summary>
/// <param name="point">The radar pixel the object was being tracked at.</param>
void RadarClass::Radar_Untrack(TechnoClass * techno, Point2D point)
{
	if (RadarTracking.Untrack(point, techno)) {
		Radar_Pixel(point);
		IsToRedraw = true;
	}
}


/// <summary>
/// Converts a map coordinate into a position on the radar.
/// </summary>
/// <param name="clip">Should the result be pulled back inside the radar rectangle?</param>
/// <returns>Returns with the radar pixel that the coordinate falls on.</returns>
Point2D RadarClass::Coord_To_Radar_Pixel(Coord const & coord, bool clip)
{
	Point2D pt = coord;
	int x = (pt.X - pt.Y + (RadarX * CELL_LEPTON_W)) * ZoomFactor / CELL_LEPTON_W;
	int y = (pt.X + pt.Y - (RadarY * CELL_LEPTON_H)) * ZoomFactor / CELL_LEPTON_H;
	if (clip) {
		if (x < 0) {
			x = 0;
		}
		if (x >= RadarRect.Width) {
			x = RadarRect.Width - 1;
		}
		if (y < 0) {
			y = 0;
		}
		if (y >= RadarRect.Height) {
			y = RadarRect.Height - 1;
		}
	}
	return(Point2D(x, y));
}


bool RadarTrackingClass::Track(Point2D const & pixel, TechnoClass * object, bool head)
{
	std::vector<TechnoClass *> & objects = Blips[std::pair<int, int>(pixel.X, pixel.Y)];

	if (std::find(objects.begin(), objects.end(), object) != objects.end()) {
		return(false);
	}

	if (head) {
		objects.insert(objects.begin(), object);
	} else {
		objects.push_back(object);
	}
	return(true);
}


bool RadarTrackingClass::Untrack(Point2D const & pixel, TechnoClass * object)
{
	auto found = Blips.find(std::pair<int, int>(pixel.X, pixel.Y));
	if (found == Blips.end()) {
		return(false);
	}

	std::vector<TechnoClass *> & objects = found->second;
	auto entry = std::find(objects.begin(), objects.end(), object);
	if (entry == objects.end()) {
		return(false);
	}

	objects.erase(entry);
	if (objects.empty()) {
		Blips.erase(found);
	}
	return(true);
}


TechnoClass * RadarTrackingClass::First(Point2D const & pixel) const
{
	auto found = Blips.find(std::pair<int, int>(pixel.X, pixel.Y));
	return(found == Blips.end() ? NULL : found->second.front());
}


TechnoClass * RadarTrackingClass::Last(Point2D const & pixel) const
{
	auto found = Blips.find(std::pair<int, int>(pixel.X, pixel.Y));
	return(found == Blips.end() ? NULL : found->second.back());
}


TechnoClass * RadarTrackingClass::First_Drawn(Point2D const & pixel, bool shrouded) const
{
	auto found = Blips.find(std::pair<int, int>(pixel.X, pixel.Y));
	if (found == Blips.end()) {
		return(NULL);
	}
	for (TechnoClass * object : found->second) {
		TechnoTypeClass const * type = object->TClass;
		if (shrouded && !object->House->Is_Player_Control()) {
			continue;
		}
		if (type->IsStealthy && Is_Hidden_On_Radar(*object)) {
			continue;
		}
		if (type->IsInsignificant && !type->IsRadarVisible && object->House->Class->IsMultiplayPassive) {
			continue;
		}
		return(object);
	}
	return(NULL);
}


/// <summary>
/// Empties the radar's object tracking.
/// </summary>
void RadarClass::Init_Radar(void)
{
	RadarTracking.Clear();
}


/// <summary>
/// Resets the radar map back to a blank slate.
/// This routine throws the object tracking away and rebuilds the radar image from the
/// current local map bounds. Every object is marked as untracked so that it registers itself
/// again on its next logic pass.
/// </summary>
void RadarClass::Reset_Radar(void)
{
	Init_Radar();
	Map.Set_Local_Dimensions(Map.LocalRect);
	Compute_Radar_Image();

	for (int i = 0; i < Technos.Count(); i++) {
		Technos[i]->IsRadarTracked = false;
	}
}


/// <summary>
/// Frees everything the radar map has allocated.
/// </summary>
void RadarClass::Clear_Radar(void)
{
	if (RadarSurface != NULL) {
		delete RadarSurface;
		RadarSurface = NULL;
	}
	if (BackgroundSurface != NULL) {
		delete BackgroundSurface;
		BackgroundSurface = NULL;
	}
	if (BackgroundColors != NULL) {
		delete BackgroundColors;
		BackgroundColors = NULL;
	}
	ShapeWidth = 0;
	ShapeHeight = 0;
	RadarTracking.Clear();
	if (PixelFlags != NULL) {
		delete [] PixelFlags;
		PixelFlags = NULL;
	}
}


/// <summary>
/// Handles the radar repairs needed after a save game is loaded.
/// The radar's surfaces and object tracking are never saved, so this routine releases
/// the ones the previous scenario left behind and builds fresh ones from the loaded map.
/// Every object is marked as untracked so that it registers itself again as the game resumes.
/// </summary>
void RadarClass::Post_Load_Radar_Fixup(void)
{
	Clear_Radar();

	Init_Radar();

	// Only the radar is fitted: the objects keep the lock to the map area that the save holds, so an aircraft outside it can come back.
	Fit_Radar_To_Local();
	Compute_Radar_Image();

	// The saved radar pixels belong to the picture the game was saved with, which may have had another size (the radar at
	// screen resolution, or another window). Complete_Radar_Refresh draws every pixel after the load, and a structure's blip
	// is placed from its radar position, so that is measured again on this picture.
	PixelStack.Clear();
	for (int i = 0; i < Technos.Count(); i++) {
		Technos[i]->IsRadarTracked = false;
	}
	Place_Structure_Blips();
	RadarEventClass::Refit_All(1.0f);
	End_Movies();
}


/// <summary>
/// Whether the cell under a radar pixel is shrouded for the local player. Without a game window nothing counts as shrouded.
/// </summary>
bool RadarClass::Is_Radar_Pixel_Shrouded(Point2D const & point)
{
	return(MainWindow && Map.Is_Shrouded(Radar_Pixel_Ground(point)));
}


Coord RadarClass::Radar_Pixel_Ground(Point2D const & point)
{
	Coord coord = Radar_Pixel_To_Cell(point);
	coord.Z = Map.Get_Height_GL(coord);
	return(coord);
}


/// <summary>
/// The object whose blip the radar draws at a pixel, or NULL when the pixel shows the ground or the shroud.
/// </summary>
TechnoClass * RadarClass::Radar_Blip_At(Point2D const & point)
{
	return(RadarTracking.First_Drawn(point, Is_Radar_Pixel_Shrouded(point)));
}


/***********************************************************************************************
 * RadarClass::Plot_Radar_Pixel -- Updates the radar map with a terrain pixel.                 *
 *                                                                                             *
 *    This will update the radar map with a pixel. It is used to display                       *
 *    vehicle positions on the radar map.                                                      *
 *                                                                                             *
 * INPUT:   unit  -- Pointer to unit to render at the given position. If                       *
 *                   NULL is passed in, then the underlying terrain is                         *
 *                   displayed instead.                                                        *
 *                                                                                             *
 *          pos   -- Position on the map to update.                                            *
 *                                                                                             *
 * OUTPUT:     none                                                                            *
 *                                                                                             *
 * WARNINGS:   This routine does NOT hide the mouse. It is up to you to                        *
 *             do so.                                                                          *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/04/1991 JLB : Created.                                                                 *
 *   06/21/1991 JLB : Large blips for units & buildings.                                       *
 *   02/14/1994 JLB : Revamped.                                                                *
 *   04/17/1995 PWG : Created.                                                                 *
 *   04/18/1995 PWG : Created.                                                                 *
 *=============================================================================================*/
void RadarClass::Plot_Radar_Pixel(Point2D const & point)
{
	if (PlayerPtr != NULL && RadarSurface->Get_Rect().Is_Point_Within(point)) {

		bool shadow = Is_Radar_Pixel_Shrouded(point);
		TechnoClass *tech = RadarTracking.First_Drawn(point, shadow);

		if (tech != NULL) {
			HouseClass *house = tech->House;

			if (tech->RTTI == RTTI_INFANTRY) {
				InfantryClass *inf = ((InfantryClass *)tech);
				if (inf->Class->IsDisguised) {
					house = (HouseClass *)PlayerPtr;
				}
			}

			RGBClass const remap = House_Display_RGB(house);
			int color = DSurface::Build_Hicolor_Pixel(remap.Get_Red(), remap.Get_Green(), remap.Get_Blue());

			int v = tech->RadarFlashTimer;
			if (v > 0 && (v - 1) / Rule->FlashFrameTime % 2 == 1 && tech->House == PlayerPtr) {
				RadarSurface->Put_Pixel(point, ~color);
			} else {
				RadarSurface->Put_Pixel(point, color);
			}

		} else {

			if (MainWindow != NULL && Is_Under_Friendly_Gap(Radar_Pixel_Ground(point))) {
				RGBClass const ground = DSurface::Deconstruct_Hicolor_Pixel(BackgroundSurface->Get_Pixel(point));
				RadarSurface->Put_Pixel(point, DSurface::Build_Hicolor_Pixel(ground.Get_Red() / 2, ground.Get_Green() / 2, ground.Get_Blue() / 2));
			} else if (!shadow) {
				RadarSurface->Put_Pixel(point, BackgroundSurface->Get_Pixel(point));
			} else {
				RadarSurface->Put_Pixel(point, Shroud_Pixel(point));
			}
		}

		LastDrawRect = Union(LastDrawRect, Rect(point, 1, 1) + RadarRect.Top_Left());
	}
}


/// <summary>
/// The pixel a shrouded cell gets at that point of the radar picture: black on the sidebar surface, as in gamemd. On the
/// screen picture it is near black with faint diagonal lines every sixth line width, so a map still under the shroud reads
/// as covered ground and not as an empty well.
/// </summary>
int RadarClass::Shroud_Pixel(Point2D const & point) const
{
	if (ScreenSurface == NULL) {
		return(0);
	}
	bool const line = ((point.X + point.Y) / ScreenLine) % SHROUD_LINE_STEP == 0;
	return(line ? DSurface::Build_Hicolor_Pixel(26, 30, 38) : DSurface::Build_Hicolor_Pixel(9, 11, 14));
}


/// <summary>
/// Draws every tracked object onto the radar surface.
/// This routine plots one blip per tracked object in the bright color of the owning house.
/// Disguised infantry are drawn in the local player's colors so that the disguise holds up on
/// the radar as well. Where several objects claim the same radar pixel, only the first one
/// found is drawn.
/// </summary>
void RadarClass::Render_Tracked_Objects(void)
{
	memset(PixelFlags, 0, RadarSurface->Get_Width() * RadarSurface->Get_Height() / 8 + 1);

	RadarTracking.For_Each_Pixel([this](Point2D const & pixel, TechnoClass * tech) {
		int id = pixel.X + pixel.Y * RadarSurface->Get_Width();
		int i = id >> 3;
		int bit = 1 << (id & 7);

		if ((PixelFlags[i] & bit) == 0) {
			PixelFlags[i] |= bit;

			ColorScheme *scheme = ColorSchemes[House_Display_Scheme(tech->House)];

			if (tech->RTTI == RTTI_INFANTRY) {
				InfantryClass *inf = (InfantryClass *)tech;
				if (inf->Class->IsDisguised) {
					scheme = ColorSchemes[House_Display_Scheme(PlayerPtr)];
				}
			}

			int color = scheme->Bright;
			ConvertClass *drawer = scheme->Converter;
			if (drawer->Bytes_Per_Pixel() == 1) {
				unsigned char *translator = (unsigned char *)drawer->Get_Translate_Table();
				color = translator[color];
			} else {
				unsigned short *translator = (unsigned short *)drawer->Get_Translate_Table();
				color = translator[color];
			}

			RadarSurface->Put_Pixel(pixel, color);
		}
	});
}


/***********************************************************************************************
 * RadarClass::Radar_Pixel -- Mark a point to be rerendered on the radar map.                  *
 *                                                                                             *
 *    This routine is used to inform the system that a pixel needs to be                       *
 *    rerendered on the radar map. The pixel(s) will be rendered the                           *
 *    next time the map is refreshed.                                                          *
 *                                                                                             *
 * INPUT:   point  -- The map point to be rerendered.                                          *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/12/1992 JLB : Created.                                                                 *
 *   05/08/1994 JLB : Converted to member function.                                            *
 *=============================================================================================*/
void RadarClass::Radar_Pixel(Point2D const & point)
{
	if (point.X >= 0 && point.X < RadarSurface->Get_Width() && point.Y >= 0 && point.Y < RadarSurface->Get_Height()) {
		int id = point.X + point.Y * RadarSurface->Get_Width();
		int i = id >> 3;
		int bit = 1 << (id & 7);
		if ((PixelFlags[i] & bit) == 0) {
			PixelFlags[i] |= bit;
			PixelStack.Add(point);
			IsToRedraw = true;
		}
	}
}


static void Compute_Foundation(FOUNDATION_LIST & foundation, int bwidth, int bheight, float ZoomFactor)
{
	foundation.Clear();

	int zw;
	if (bwidth == 1) {
		zw = std::max(1.0, ZoomFactor + 0.5);
	} else {
		zw = std::max(2.0, bwidth * ZoomFactor + 0.5);
	}

	int zh;
	if (bheight == 1) {
		zh = std::max(1.0, ZoomFactor + 0.5);
	} else {
		zh = std::max(2.0, bheight * ZoomFactor + 0.5);
	}

	int fy = 0;
	int zs = zh + zw - 1;

	if (zs > 0) {
		int left_edge = 0;
		while (true) {
			int xbegin;
			if (fy < zh) {
				xbegin = left_edge;
			} else {
				xbegin = fy - 2 * zh + 2;
			}
			int xend;
			if (fy < zw) {
				xend = fy;
			} else {
				xend = 2 * zw - fy - 2;
			}
			int fx = xbegin;

			while ( fx <= xend )
			{
				foundation.Add(Point2D(fx, fy));
				++fx;
			}
			++fy;
			--left_edge;
			if (fy >= zs) {
				break;
			}
		}
	}
}


/// <summary>
/// Computes the radar footprint of every building size.
/// This routine works out the diamond of radar pixels that a building of each size covers, so
/// that the radar can stamp a building down without recomputing the shape every time.
/// </summary>
/// <remarks>The footprints are measured in radar pixels, so this routine must be run again
/// whenever the radar zoom changes.</remarks>
void RadarClass::Compute_Foundations(void)
{
	for (int i = 0; i < BSIZE_COUNT; i++) {
		Compute_Foundation(Foundation[i], BuildingTypeClass::SizeWidth[i], BuildingTypeClass::SizeHeight[i], ZoomFactor);
	}
	CustomFoundation.clear();
}


/// <summary>
/// Fetches the radar footprint for a building type.
/// </summary>
/// <returns>Returns with the list of radar pixels a building of that type's size
/// covers.</returns>
FOUNDATION_LIST const& RadarClass::Get_Foundation(BuildingTypeClass * btype)
{
	if (btype->IsCustomFoundation) {
		std::pair<int, int> key(btype->CustomWidth, btype->CustomHeight);
		auto found = CustomFoundation.find(key);
		if (found == CustomFoundation.end()) {
			found = CustomFoundation.emplace(key, FOUNDATION_LIST()).first;
			Compute_Foundation(found->second, key.first, key.second, ZoomFactor);
		}
		return(found->second);
	}
	return(Foundation[btype->Size]);
}


/***********************************************************************************************
 * RadarClass::Radar_Pixel -- Mark a cell to be rerendered on the radar map.                   *
 *                                                                                             *
 *    This routine is used to inform the system that a cell needs to be                        *
 *    rerendered on the radar map. The pixel(s) will be rendered the                           *
 *    next time the map is refreshed.                                                          *
 *                                                                                             *
 * INPUT:   cell  -- The map cell to be rerendered.                                            *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/12/1992 JLB : Created.                                                                 *
 *   05/08/1994 JLB : Converted to member function.                                            *
 *=============================================================================================*/
void RadarClass::Radar_Cell(Cell const & cell)
{
	if (RadarSurface != NULL) {
		Rect r1 = Cell_Radar_Rect(cell);
		r1 = Intersect(r1, Rect(0, 0, RadarCellWidth, RadarCellHeight));
		int swidth = RadarSurface->Get_Width();
		int sheight = RadarSurface->Get_Height();

		if (r1.Is_Valid()) {

			int zx = (int)(r1.X * ZoomFactor);
			int startx = (zx - 1) & ((zx - 1 < 0) - 1);
			int width = std::min((int)((double)(r1.X + r1.Width) * ZoomFactor) + 1, swidth);

			int zy = (int)(r1.Y * ZoomFactor);
			int starty = (zy - 1) & ((zy - 1 < 0) - 1);
			int height = std::min((int)((double)(r1.Y + r1.Height) * ZoomFactor) + 1, sheight);

			for (int y = starty; y < height; y++) {
				for (int x = startx; x < width; x++) {
					Radar_Pixel(Point2D(x, y));
				}
			}
		}
	}
}


/// <summary>
/// Determines what lies underneath a point on the radar map.
/// This routine is used to turn a click on the radar into something actionable -- the tracked
/// object sitting on that radar pixel if there is one, otherwise the map cell that the pixel
/// stands for.
/// </summary>
/// <param name="point">The point on the radar, in screen coordinates.</param>
/// <param name="cell">Set to the map cell that the point refers to.</param>
/// <param name="object">Set to the tracked object under the point, or NULL if the point is
/// bare terrain.</param>
void RadarClass::Resolve_Radar_Point(Point2D const & point, Cell & cell, ObjectClass *& object)
{
	Point2D pt = point - RadarRect.TopLeft;

	// A click takes the object at the tail of the pixel's list, which is the last one to have
	// been tracked there that did not go to the head.
	object = RadarTracking.Last(pt);

	if (object != NULL) {
		cell = object->Destination_Coord();
	} else {
		cell = Radar_Pixel_To_Cell(pt);
	}
}


/// <summary>
/// Lists the members the radar map holds.
/// Only the pending update lists and the state of the radar display itself travel. The radar
/// surfaces, the object tracking and the picture geometry are all rebuilt from the
/// loaded map by Post_Load_Radar_Fixup.
/// </summary>
/// <param name="stream">The stream carrying the members.</param>
void RadarClass::Serialize(SaveStreamClass & stream)
{
	BASECLASS::Serialize(stream);

	// The radar picture is the player's and drawing moves it on, so it is no part of the game state.
	if (stream.Is_Steady()) {
		return;
	}

	// RadX -- the radar pane's place on the screen, which One_Time measures from the sidebar of
	// the display the game is running on now.
	// RadY
	// RadWidth
	// RadHeight
	// RadOffX
	// RadOffY
	// RadIWidth
	// RadIHeight
	// RadPWidth
	// RadPHeight
	// LastDrawRect -- the region still owed to the visible page by the last render.
	// RadarSurface -- the radar pictures, thrown away and built again by Post_Load_Radar_Fixup.
	// BackgroundSurface
	Dump_Mark(stream, "Radar background stack");
	stream.Serialize(BackgroundStack);

	// BackgroundColors -- part of the same radar picture, rebuilt by Post_Load_Radar_Fixup.
	// RadarButton -- the radar input gadget is reattached by Init_IO.
	// RadarCellWidth -- measured again while the radar background is resampled.
	// RadarCellHeight
	// CellRedrawRect
	// RadarTracking -- rebuilt by Post_Load_Radar_Fixup, which also marks every object
	// untracked so that it registers itself again.
	Dump_Mark(stream, "Radar pixel stack");
	stream.Serialize(PixelStack);

	// PixelFlags -- all derived from the radar picture that Compute_Radar_Image builds after the
	// load.
	// Foundation
	// ZoomFactor
	stream.Serialize(RadarScale);

	// RadarX -- the radar picture's origin and extent, recomputed by Set_Local_Dimensions and
	// Compute_Radar_Image.
	// field_149C
	// RadarY
	// RadarRect
	stream.Serialize(RadarState);
	stream.Serialize(RadarMode);
	stream.Serialize(SuspendedRadarMode);
	stream.Serialize(DoesRadarExist);

	// IsToRedraw -- redraw flags; Complete_Radar_Refresh asks for a complete one after the load.
	// FullRedraw
	// RadarViewRect -- the tactical view outline, recomputed from the tactical position every
	// render.
	// OldRadarViewRect
	stream.Serialize(RadarAnimFrame);
	// RadarAnimTimer -- it paces the activation animation off the system clock, so a saved value
	// would carry the time of the save into the loaded game.
	if (stream.Is_Loading()) {
		RadarAnimTimer = 0;
	}
	// RadarAnim -- artwork fetched by Init_For_House.
}


/// <summary>
/// Sets the radar display into its activating or deactivating state.
/// This routine starts the radar opening or closing and plays the matching sound effect. The
/// display does not change over instantly -- the radar state machine carries it the rest of
/// the way.
/// </summary>
/// <param name="on">Should the radar display be brought up?</param>
void RadarClass::Set_Radar_State(bool on)
{
	if (on == true) {
		if (RadarState == RSTATE_INACTIVE || RadarState == RSTATE_DEACTIVATING) {
			RadarState = RSTATE_ACTIVATING;
			Sound_Effect(Rule->RadarOn);
			DebugString("Radar: ACTIVATING\n");
		}
	} else {
		RadarState = RSTATE_DEACTIVATING;
		Sound_Effect(Rule->RadarOff);
		DebugString("Radar: DEACTIVING\n");
	}
}


/***********************************************************************************************
 * RadarClass::Is_Radar_Active -- Determines if the radar map is currently being displayed.    *
 *                                                                                             *
 *    Determines if the radar map is currently being displayed.                                *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  bool; Is the radar map currently being displayed as active?                        *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   08/12/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
bool RadarClass::Is_Radar_Active(void)
{
	return(RadarState == RSTATE_ACTIVE);
}


/***********************************************************************************************
 * RadarClass::Radar_Activate -- Controls radar activation.                                    *
 *                                                                                             *
 *    Use this routine to turn the radar map on or off.                                        *
 *                                                                                             *
 * INPUT:   control  -- What to do with the radar map:                                         *
 *                      0 = Turn radar off.                                                    *
 *                      1 = Turn radar on.                                                     *
 *                      2 = Remove Radar Gadgets                                               *
 *                      3 = Add Radar Gadgets                                                  *
 *                      4 = Remove radar.                                                      *
 *                      -1= Toggle radar on or off.                                            *
 *                                                                                             *
 * OUTPUT:  bool; Was the radar map already on?                                                *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   12/11/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
void RadarClass::Radar_Activate(int control)
{
	if (RadarMode == control) {
		return;
	}

	if (RadarMode == RMODE_MOVIE && RadarState != RSTATE_MOVIE_DONE) {
		SuspendedRadarMode = control;
		return;
	}

	switch (control) {

		/*
		**	Turn the radar map off properly.
		*/
		case 0:
			Set_Radar_State(false);
			break;

		case 1:
			if ((RadarState == RSTATE_ACTIVE || RadarState == RSTATE_MOVIE_DONE) && DoesRadarExist == true) {
				Queue_Next_Movie();
				break;
			}

			Set_Radar_State(DoesRadarExist);
			break;

		default:
			if (RadarState == RSTATE_ACTIVE || RadarState == RSTATE_MOVIE_DONE) {
				Queue_Next_Movie();
				break;
			}

			Set_Radar_State(true);
			break;
	}
	RadarMode = control;
}


/// <summary>
/// Determines if the radar pane is showing the tactical map.
/// </summary>
/// <returns>bool; Is the radar map itself currently displayed?</returns>
bool RadarClass::Is_Radar_Tactical(void)
{
	return(RadarMode == RMODE_TACTICAL && RadarState == RSTATE_ACTIVE);
}


/***********************************************************************************************
 * RadarClass::Is_Radar_Existing -- Queries to see if radar map is available.                  *
 *                                                                                             *
 *    This will determine if the radar map is available. If available, the radar will show     *
 *    representations of terrain, units, and buildings.                                        *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  bool; Is the radar map available to be displayed?                                  *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   08/12/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
bool RadarClass::Is_Radar_Existing(void)
{
	return(DoesRadarExist);
}


/// <summary>
/// Sets whether the player has radar coverage at all.
/// This routine is used when a radar facility is gained or lost. Losing coverage shuts the
/// radar display down; regaining it brings the display back up.
/// </summary>
/// <param name="on">Does the player have a working radar facility?</param>
void RadarClass::Toggle_Radar(bool on)
{
	if (DoesRadarExist != on) {

		DoesRadarExist = on;
		char const * txt = on ? "on" : "off";
		DebugString("Radar: TacticalMap availability is %s\n", txt);

		if (RadarMode == RMODE_TACTICAL) {
			Set_Radar_State(on);
		} else {
			Radar_Activate(1);
		}
	}
}


/// <summary>
/// Shows the radar map at once, without the opening animation and its sound.
/// </summary>
void RadarClass::Show_Map_Now(void)
{
	DoesRadarExist = true;
	RadarMode = RMODE_TACTICAL;
	RadarState = RSTATE_ACTIVE;
	RadarAnimFrame = MAX_RADAR_FRAMES;
	Complete_Radar_Refresh();
}


/// <summary>
/// Determines if the radar pane is showing the player name list.
/// </summary>
/// <returns>bool; Is the player name list currently displayed?</returns>
bool RadarClass::Is_Player_Names(void)
{
	return(RadarMode == RMODE_PLAYER_NAMES && RadarState == RSTATE_ACTIVE);
}


/// <summary>
/// Determines if the radar pane is showing a movie.
/// </summary>
/// <returns>bool; Is a movie currently playing in the radar pane?</returns>
bool RadarClass::Is_Playing_Movie(void)
{
	return(RadarMode == RMODE_MOVIE && RadarState == RSTATE_ACTIVE);
}


/// <summary>
/// Flags the radar map to be redrawn.
/// </summary>
/// <param name="complete">Should the entire radar face be redrawn rather than just the
/// pending updates?</param>
void RadarClass::Redraw_Radar(bool complete)
{
	IsToRedraw = true;
	FullRedraw = FullRedraw || complete;
}


/// <summary>
/// Draws the blinking marker of each beacon the local player can see onto the sidebar's radar.
/// Each cycle is four times the marker's frame count; the marker shows its first frame count of them.
/// </summary>
void RadarClass::Draw_Beacon_Blips(void)
{
	ShapeSet const * shapes = (ShapeSet const *)MixFileClass::Retrieve("RDRBEACN.SHP");
	if (shapes == NULL || shapes->Get_Count() < 1) {
		return;
	}

	int const count = shapes->Get_Count();
	int const phase = Frame % (count * 4);
	if (phase >= count) {
		return;
	}

	if (ScreenLine <= 1) {
		Beacons.For_Each_Visible([&](int, BeaconClass & beacon) {
			Rect const pixel = Cell_To_Radar_Pixel(beacon.Where.As_Cell());
			Draw_Shape(Radar_Target(), *SidebarDrawer, shapes, phase, Point2D(pixel.X, pixel.Y), Radar_Target().Get_Rect(), (ShapeFlags_Type)SHAPE_CENTER);
		});
		return;
	}

	// On the screen picture each pixel of the marker becomes a square ScreenLine pixels wide, so that the marker stands as
	// large on the screen as on the sidebar surface. The marker is drawn once on a small surface keyed with a colour the
	// shape does not use.
	int const width = shapes->Get_Width();
	int const height = shapes->Get_Height();
	DSurface marker(width, height);
	int const key = DSurface::Build_Hicolor_Pixel(255, 0, 255);
	marker.Fill(key);
	Draw_Shape(marker, *SidebarDrawer, shapes, phase, Point2D(width / 2, height / 2), marker.Get_Rect(), (ShapeFlags_Type)SHAPE_CENTER);
	Rect const target = ScreenSurface->Get_Rect();
	Beacons.For_Each_Visible([&](int, BeaconClass & beacon) {
		Rect const pixel = Cell_To_Radar_Pixel(beacon.Where.As_Cell());
		int const left = pixel.X - width / 2 * ScreenLine;
		int const top = pixel.Y - height / 2 * ScreenLine;
		for (int y = 0; y < height; y++) {
			for (int x = 0; x < width; x++) {
				int const color = marker.Get_Pixel(Point2D(x, y));
				if (color != key) {
					ScreenSurface->Fill_Rect(target, Rect(left + x * ScreenLine, top + y * ScreenLine, ScreenLine, ScreenLine), color);
				}
			}
		}
	});
}


/// <summary>
/// Draws the radar map into the sidebar.
/// This routine tracks the tactical view rectangle across the radar face, flushes any pending
/// background and pixel updates, lets the radar events draw themselves, and then blits the
/// dirty portion of the radar surface onto the sidebar.
/// </summary>
void RadarClass::Render_Radar(void)
{
	int i;
	Rect prev_rect = LastDrawRect;
	bool is_tactical = Is_Radar_Tactical();
	if (ScreenSurface != NULL) {
		LastDrawRect = RECT_NONE;
	}

	Cell center = Map[TacticalMap->Pixel_To_Cell(Point2D(TacticalRect.X + TacticalRect.Width / 2, TacticalRect.Y + TacticalRect.Height / 2))].Fetch_CellID();

	RadarViewRect = Cell_To_Radar_Pixel(center);
	RadarViewRect.Width = ((2 * TacticalRect.Width) / (ISO_TILE_PIXEL_W / ZoomFactor) + 1.0f);
	RadarViewRect.Height = ((2 * TacticalRect.Height) / (ISO_TILE_PIXEL_H / ZoomFactor));
	RadarViewRect -= Point2D(TacticalRect.Width / (ISO_TILE_PIXEL_W / ZoomFactor), (2 * TacticalRect.Height) / (ISO_TILE_PIXEL_H / ZoomFactor) * 0.5f);

	if (RadarViewRect.Width > RadarRect.Width) {
		RadarViewRect.Width = RadarRect.Width;
	}

	if (RadarViewRect.Height > RadarRect.Height) {
		RadarViewRect.Height = RadarRect.Height;
	}

	if (RadarViewRect.X < RadarRect.X) {
		RadarViewRect.X = RadarRect.X;
	} else {
		if (RadarViewRect.X + RadarViewRect.Width >= RadarRect.X + RadarRect.Width) {
			RadarViewRect.X = RadarRect.X - (RadarViewRect.Width - RadarRect.Width) - 1;
			if (RadarViewRect.X < RadarRect.X) {
				RadarViewRect.X = RadarRect.X;
			}
		}
	}

	if (RadarViewRect.Y < RadarRect.Y) {
		RadarViewRect.Y = RadarRect.Y;
	} else {
		if (RadarViewRect.Y + RadarViewRect.Height >= RadarRect.Y + RadarRect.Height) {
			RadarViewRect.Y = RadarRect.Y - (RadarViewRect.Height - RadarRect.Height) - 1;
			if (RadarViewRect.Y < RadarRect.Y) {
				RadarViewRect.Y = RadarRect.Y;
			}
		}
	}

	if (FullRedraw) {
		OldRadarViewRect = RadarViewRect;
	}

	if (IsToRedraw || OldRadarViewRect != RadarViewRect || !No_Radar_Events_Submitted() || PixelStack.Count() > 0 || BackgroundStack.Count() > 0 || Beacons.Has_Visible()) {
		if (is_tactical) {
			IsToRedraw = false;
		}

		Plot_Radar_Background();

		bool moved = false;
		if (OldRadarViewRect != RadarViewRect) {
			Point2D pt;
			// The outline is ScreenLine pixels wide, drawn inward from the view rectangle.
			for (int inset = 0; inset < ScreenLine; inset++) {
				Rect const old(OldRadarViewRect.X + inset, OldRadarViewRect.Y + inset, OldRadarViewRect.Width - 2 * inset, OldRadarViewRect.Height - 2 * inset);
				for (i = 0; i < old.Height; i++) {
					pt.Y = i + old.Y;
					pt.X = old.X - RadarRect.X;
					pt.Y -= RadarRect.Y;
					Radar_Pixel(pt);
					pt.X = old.X + old.Width - 1;
					pt.Y = i + old.Y;
					pt.X -= RadarRect.X;
					pt.Y -= RadarRect.Y;
					Radar_Pixel(pt);
				}
				for (i = 0; i < old.Width; i++) {
					pt.X = i + old.X;
					pt.Y = old.Y - RadarRect.Y;
					pt.X -= RadarRect.X;
					Radar_Pixel(pt);
					pt.X = i + old.X;
					pt.Y = old.Y + old.Height - 1;
					pt.X -= RadarRect.X;
					pt.Y -= RadarRect.Y;
					Radar_Pixel(pt);
				}
			}
			moved = true;
		}

		if (CellRedrawRect.Is_Valid()) {
			RadarSurface->Blit_From(CellRedrawRect, *BackgroundSurface, CellRedrawRect);
			LastDrawRect = Union(CellRedrawRect, LastDrawRect + RadarRect.TopLeft);

			for (int x = CellRedrawRect.X; x < CellRedrawRect.X + CellRedrawRect.Width; x++) {
				for (int y = CellRedrawRect.Y; y < CellRedrawRect.Y + CellRedrawRect.Height; y++) {
					Plot_Radar_Pixel(Point2D(x, y));
				}
			}
			CellRedrawRect = Rect(0, 0, 0, 0);
		}

		/*
		**	Render all pixels in the "to redraw" stack.
		*/
		for (i = PixelStack.Count() - 1; i >= 0; i--) {
			Plot_Radar_Pixel(PixelStack[i]);
		}
		PixelStack.Clear();

		RadarEventClass::Draw_Events();

		if (is_tactical) {
			Surface & target = Radar_Target();
			if (FullRedraw) {
				LastDrawRect = RadarRect;
				if (ScreenSurface != NULL) {
					Draw_Screen_Well();
				} else {
					Draw_Open_Housing();
				}
			}

			if (LastDrawRect.Is_Valid()) {
				target.Blit_From(LastDrawRect, *RadarSurface, LastDrawRect - RadarRect.TopLeft);
			}

			// The blips are drawn over the radar, so the radar is copied again before them each pass.
			if (Beacons.Has_Visible()) {
				target.Blit_From(RadarRect, *RadarSurface, RadarRect - RadarRect.TopLeft);
				Draw_Beacon_Blips();
			}

			Draw_Outline(RadarViewRect, DSurface::Build_Hicolor_Pixel(255, 255, 255));
			Rect r = RadarRect;
			Rect rr = Rect(r.X - ScreenLine, r.Y - ScreenLine, r.Width + 2 * ScreenLine, r.Height + 2 * ScreenLine);
			// On the screen picture the panel's own frame stands round the map, so the outline is dim and the view's stays the brightest line.
			Draw_Outline(rr, ScreenSurface != NULL ? DSurface::Build_Hicolor_Pixel(92, 100, 114) : DSurface::Build_Hicolor_Pixel(255, 255, 255));
		}

		if (moved) {
			LastDrawRect = Union(RadarViewRect, Union(OldRadarViewRect, LastDrawRect));
		}

		OldRadarViewRect = RadarViewRect;
		RadarEventClass::Remove_Finished();
	}

	if (PixelFlags != NULL) {
		memset(PixelFlags, 0, RadarSurface->Get_Height() * RadarSurface->Get_Width() / 8 + 1);
	}

	// LastDrawRect is the sidebar surface's; the screen picture is compared row by row instead.
	if (!is_tactical || ScreenSurface != NULL) {
		LastDrawRect = prev_rect;
	}
}


/// <summary>
/// Handles the movie playing in the radar pane.
/// This routine ducks the game volume for the duration, advances the current movie to the
/// frame due now, and moves on to the next queued movie. Once the queue drains, the volume is
/// restored and the radar is handed back to whatever mode the movie interrupted.
/// </summary>
/// <remarks>Call this routine once per frame for as long as the radar is in movie
/// mode.</remarks>
void RadarClass::Play_Movie(void)
{
	VQHandle * handle = IngameVQ.Count() > 0 ? IngameVQ[0] : NULL;

	if (!MovieHoldsSound && !Is_Speaking()) {
		// As gamemd does when its radar movie starts (0x657922), the announcer may queue lines again but starts none
		// until the movies end.
		Unblock_Speech();
		Hold_Sound_For_Movie();
	}

	if (FullRedraw == true) {
		Draw_Open_Housing();
		LastDrawRect = Rect(RadX, RadY, RadWidth, RadHeight);
		Movie_Redraw_Ingame(handle);
		DebugString("Radar: Movie full redrawn\n");
	}

	bool finished = false;
	if (MovieHoldsSound && handle != NULL) {
		if (handle->IsInitialized == true) {
			if (!Movie_Is_Paused(handle)) {
				if (Movie_Advance_Frame(handle, finished) == true) {
					LastDrawRect = Rect(RadX, RadY, RadWidth, RadHeight);
				}
			} else {
				DebugString("Radar: Movie paused\n");
			}
		} else {
			finished = true;
		}
	}

	if (finished) {
		Movie_Destroy(handle);
		IngameVQ.Delete(handle);
		delete handle;

		if (IngameVQ.Count() == 0) {
			DebugString("Radar: Movie done.\n");
			End_Movies();
		} else {
			DebugString("Radar: Next movie.\n");
			RadarState = RSTATE_NEXT_MOVIE;
			RadarAnimFrame = 25;
		}
	}
	IsToRedraw = false;
}


/// <summary>
/// Gives the radar back to what it showed before its movies, and the sound its level and its announcer. A radar
/// that shows no movie is left alone.
/// </summary>
void RadarClass::End_Movies(void)
{
	Release_Movie_Sound();
	if (RadarMode == RMODE_MOVIE) {
		RadarState = RSTATE_MOVIE_DONE;
		Radar_Activate(SuspendedRadarMode);
	}
}


/// <summary>
/// Where on the sidebar surface a radar movie of a size is drawn, and the modern panel's housing art. The classic housing
/// shows a movie at its own size, at the place gamemd gives it (0x5bf3d0); the modern panel's box, which has the map's
/// shape, shows it as large as fits.
/// </summary>
Rect RadarClass::Movie_Area(int width, int height) const
{
	if (!Modern_Interface()) {
		return(Rect(RadX + RadOffX - 3, RadY + RadOffY - 1, width, height));
	}
	double const scale = std::min((double)RadIWidth / std::max(width, 1), (double)RadIHeight / std::max(height, 1));
	int const shown_width = (int)(width * scale);
	int const shown_height = (int)(height * scale);
	return(Rect(RadX + RadOffX + (RadIWidth - shown_width) / 2, RadY + RadOffY + (RadIHeight - shown_height) / 2, shown_width, shown_height));
}


/// <summary>
/// Redraws the whole radar map from the background image.
/// Use this routine when the radar contents can no longer be patched up piecemeal and
/// must be rebuilt in their entirety.
/// </summary>
void RadarClass::Complete_Radar_Refresh(void)
{
	if (MainWindow == NULL) {
		RadarSurface->Blit_From(RadarSurface->Get_Rect(), *BackgroundSurface, BackgroundSurface->Get_Rect());
		Render_Tracked_Objects();
	} else {
		int width = RadarSurface->Get_Width();
		int height = RadarSurface->Get_Height();
		for (int y = 0; y < height; y++) {
			for (int x = 0; x < width; x++) {
				Plot_Radar_Pixel(Point2D(x, y));
			}
		}
	}
}
