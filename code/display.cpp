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

/* $Header: /CounterStrike/DISPLAY.CPP 3     3/09/97 8:04p Joe_bostic $ */
/***********************************************************************************************
 ***              C O N F I D E N T I A L  ---  W E S T W O O D  S T U D I O S               ***
 ***********************************************************************************************
 *                                                                                             *
 *                 Project Name : Command & Conquer                                            *
 *                                                                                             *
 *                    File Name : DISPLAY.CPP                                                  *
 *                                                                                             *
 *                   Programmer : Joe L. Bostic                                                *
 *                                                                                             *
 *                   Start Date : September 10, 1993                                           *
 *                                                                                             *
 *                  Last Update : October 20, 1996 [JLB]                                       *
 *                                                                                             *
 *---------------------------------------------------------------------------------------------*
 * Functions:                                                                                  *
 *   DisplayClass::Compute_Start_Pos -- Computes player's start pos from unit coords.          *
 *   DisplayClass::AI -- Handles the maintenance tasks for the map display.                    *
 *   DisplayClass::All_To_Look -- Direct all objects to look around for the player.            *
 *   DisplayClass::Calculated_Cell -- Fetch a map cell based on specified method.              *
 *   DisplayClass::Cell_Object -- Determines what has been clicked on.                         *
 *   DisplayClass::Cell_Shadow   -- Determine what shadow icon to use for the cell.            *
 *   DisplayClass::Center_Map -- Centers the map about the currently selected objects          *
 *   DisplayClass::Click_Cell_Calc -- Determines cell from screen X & Y.                       *
 *   DisplayClass::Closest_Free_Spot -- Finds the closest cell sub spot that is free.          *
 *   DisplayClass::Coord_To_Pixel -- Determines X and Y pixel coordinates.                     *
 *   DisplayClass::Cursor_Mark -- Set or resets the cursor display flag bits.                  *
 *   DisplayClass::DisplayClass -- Default constructor for display class.                      *
 *   DisplayClass::Draw_It -- Draws the tactical map.                                          *
 *   DisplayClass::Encroach_Shadow -- Causes the shadow to creep back by one cell.             *
 *   DisplayClass::Flag_Cell -- Flag the specified cell to be redrawn.                         *
 *   DisplayClass::Flag_To_Redraw -- Flags the display so that it will be redrawn as soon as poss*
 *   DisplayClass::Get_Occupy_Dimensions -- computes width & height of the given occupy list   *
 *   DisplayClass::Good_Reinforcement_Cell -- Checks cell for renforcement legality.           *
 *   DisplayClass::In_View -- Determines if cell is visible on screen.                         *
 *   DisplayClass::Init_Clear -- Clears the display to a known state.                          *
 *   DisplayClass::Init_IO -- Creates the map's button list                                    *
 *   DisplayClass::Init_Theater -- Theater-specific initialization                             *
 *   DisplayClass::Is_Spot_Free -- Determines if cell sub spot is free of occupation.          *
 *   DisplayClass::Map_Cell -- Mark specified cell as having been mapped.                      *
 *   DisplayClass::Mouse_Left_Held -- Handles the left button held down.                       *
 *   DisplayClass::Mouse_Left_Press -- Handles the left mouse button press.                    *
 *   DisplayClass::Mouse_Left_Release -- Handles the left mouse button release.                *
 *   DisplayClass::Mouse_Left_Up -- Handles the left mouse "cruising" over the map.            *
 *   DisplayClass::Mouse_Right_Press -- Handles the right mouse button press.                  *
 *   DisplayClass::Next_Object -- Searches for next object on display.                         *
 *   DisplayClass::One_Time -- Performs any special one time initializations.                  *
 *   DisplayClass::Passes_Proximity_Check -- Determines if building placement is near friendly sq*
 *   DisplayClass::Pixel_To_Coord -- converts screen coord to COORDINATE                       *
 *   DisplayClass::Prev_Object -- Searches for the previous object on the map.                 *
 *   DisplayClass::Read_INI -- Reads map control data from INI file.                           *
 *   DisplayClass::Redraw_Icons -- Draws all terrain icons necessary.                          *
 *   DisplayClass::Redraw_Shadow -- Draw the shadow overlay.                                   *
 *   DisplayClass::Refresh_Band -- Causes all cells under the rubber band to be redrawn.       *
 *   DisplayClass::Refresh_Cells -- Redraws all cells in list.                                 *
 *   DisplayClass::Remove -- Removes a game object from the rendering system.                  *
 *   DisplayClass::Repair_Mode_Control -- Controls the repair mode.                            *
 *   DisplayClass::Scroll_Map -- Scroll the tactical map in desired direction.                 *
 *   DisplayClass::Select_These -- All selectable objects in region are selected.              *
 *   DisplayClass::Sell_Mode_Control -- Controls the sell mode.                                *
 *   DisplayClass::Set_Cursor_Pos -- Controls the display and animation of the tac cursor.     *
 *   DisplayClass::Set_Cursor_Shape -- Changes the shape of the terrain square cursor.         *
 *   DisplayClass::Set_Tactical_Position -- Sets the tactical view position.                   *
 *   DisplayClass::Set_View_Dimensions -- Sets the tactical display screen coordinates.        *
 *   DisplayClass::Shroud_Cell -- Returns the specified cell into the shrouded condition.      *
 *   DisplayClass::Submit -- Adds a game object to the map rendering system.                   *
 *   DisplayClass::TacticalClass::Action -- Processes input for the tactical map.              *
 *   DisplayClass::Text_Overlap_List -- Creates cell overlap list for specified text string.   *
 *   DisplayClass::Write_INI -- Write the map data to the INI file specified.                  *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */

#include "always.h"
#include "mapparse.h"

#include "display.h"
#include "cameramoves.h"
#include "debugspawn.h"

#include "_alpha.h"
#include "_astar.h"
#include "_convert.h"
#include "_keyboar.h"
#include "_map.h"
#include "_mixfile.h"
#include "_palette.h"
#include "_rect.h"
#include "_rtti.h"
#include "_rules.h"
#include "_surface.h"
#include "_tactica.h"
#include "_tooltip.h"
#include "_zbuffer.h"
#include "abuffer.h"
#include "airctype.h"
#include "animtype.h"
#include "armortypes.h"
#include "astar.h"
#include "bsurface.h"
#include "building.h"
#include "builtype.h"
#include "infantry.h"
#include "ion.h"
#include "bullettype.h"
#include "cctooltip.h"
#include "cell.h"
#include "conquer.h"
#include "convert.h"
#include "data.h"
#include "dbgprint.h"
#include "debugmode.h"
#include "dsurface.h"
#include "effects.h"
#include "foot.h"
#include "globals.h"
#include "gpulayer.h"
#include "hud.h"
#include "goptions.h"
#include "gpumap.h"
#include "incdec.h"
#include "infatype.h"
#include "inline.h"
#include "isotype.h"
#include "keyboard.h"
#include "language/language.h"
#include "logic.h"
#include "messageboard.h"
#include "mixfile.h"
#include "overtype.h"
#include "phobostechno.h"
#include "palette.h"
#include "planning.h"
#include "queue.h"
#include "renderscene.h"
#include "replay.h"
#include "rules.h"
#include "saveload.h"
#include "savestream.h"
#include "session.h"
#include "smudtype.h"
#include "sidebar.h"
#include "suprtype.h"
#include "surface.h"
#include "tactical.h"
#include "tag.h"
#include "tagtype.h"
#include "terrtype.h"
#include "unittype.h"
#include "beacon.h"
#include "vein.h"
#include "vector3.h"
#include "viewzoom.h"
#include "voc.h"
#include "vox.h"
#include "waypoint.h"
#include "xpipe.h"
#include "xstraw.h"
#include "weapon.h"
#include "zbuffer.h"

#include "color.hh"
#include "super.hh"
#include "watchview.h"

#include <algorithm>
#include <cstddef>
#include <memory>
#include <utility>
#include <vector>

/*
**	These layer control elements are used to group the displayable objects
**	so that proper overlap can be obtained.
*/
LayerClass DisplayClass::Layer[LAYER_COUNT];


void const * DisplayClass::ShadowShapes;
void const * DisplayClass::PlacementShapes;


/*
**	The main button that intercepts user input to the map
*/
DisplayClass::TacticalClass DisplayClass::TacButton;

void Bandbox_Selection_Callback(ObjectClass *object);
static std::vector<ObjectClass *> BandCaught;
static void Select_Band_Caught(void);


/***********************************************************************************************
 * DisplayClass::DisplayClass -- Default constructor for display class.                        *
 *                                                                                             *
 *    This constructor for the display class just initializes some of the display settings.    *
 *    Most settings are initialized with the correct values at the time that the Init function *
 *    is called. There are some cases where default values are wise and this routine fills     *
 *    those particular ones in.                                                                *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   12/06/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
DisplayClass::DisplayClass(void) :
	ZoneCell(CELL_NONE),
	ZoneOffset(0,0),
	CursorSize(0),
	ProximityCheck(false),
	ShroudCheck(false),
	FollowingObject(false),
	FollowingObjectPtr(NULL),
	HoverObject(NULL),
	PendingObjectPtr(0),
	PendingObject(0),
	PendingHouse(HOUSE_NONE),
	IsRepairMode(false),
	IsSellMode(false),
	IsPowerMode(false),
	IsWaypointMode(false),
	IsPlanningMode(false),
	PlanningHoldKey(-1),
	IsPlaceBeaconMode(false),
	IsTargettingMode(SUPER_NONE),
	DraggedWaypoint(NULL),
	DraggedWaypointCoord(0,0,0),
	IsRubberBand(false),
	IsTentative(false),
	IsShadowPresent(false),
	BandX(0),
	BandY(0),
	NewX(0),
	NewY(0)
{
	ShadowShapes = NULL;
	PlacementShapes = NULL;
}


/***********************************************************************************************
 * DisplayClass::One_Time -- Performs any special one time initializations.                    *
 *                                                                                             *
 *    This routine is called from the game initialization process. It is to perform any one    *
 *    time initializations necessary for the map display system. It allocates the staging      *
 *    buffer needed for the radar map.                                                         *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   This routine must be called ONCE and only once.                                 *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/31/1994 JLB : Created.                                                                 *
 *   05/31/1994 JLB : Handles layer system now.                                                *
 *   06/02/1994 JLB : Takes care of misc display tables and data allocation.                   *
 *=============================================================================================*/
void DisplayClass::One_Time(void)
{
	BASECLASS::One_Time();

	Fetch_Shared_Shapes();

	Set_View_Dimensions(Tactical_View_Rect());
}


/// <summary>
/// Fetches the map's own shapes, at the start and again when other archives are searched.
/// </summary>
void DisplayClass::Fetch_Shared_Shapes(void)
{
	PlacementShapes = MFCD::Retrieve("PLACE.SHP");
	ShadowShapes = MFCD::Retrieve("SHADOW.SHP");
}


/***********************************************************************************************
 * DisplayClass::Init_Clear -- clears the display to a known state                             *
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
 *   03/17/1995 BRR : Created.                                                                 *
 *=============================================================================================*/
void DisplayClass::Init_Clear(void)
{
	BASECLASS::Init_Clear();

	/*
	**	Clear any object being placed
	*/
	PendingObjectPtr = 0;
	PendingObject = 0;
	PendingHouse = HOUSE_NONE;
	HoverObject = NULL;
	CursorSize = 0;
	IsTargettingMode = SUPER_NONE;
	IsRepairMode = false;
	IsRubberBand = false;
	IsTentative = false;
	IsSellMode = false;
	IsPowerMode = false;
	IsWaypointMode = false;
	IsPlaceBeaconMode = false;
	AttackMoveArmed = false;
	// The picked-up waypoint belongs to a path that went with the last game's houses. Picking it up hid the pointer.
	if (DraggedWaypoint != NULL) {
		DraggedWaypoint = NULL;
		Show_Mouse();
	}
	Reset_Planning_Mode();

	/*
	**	Empty all the display's layers
	*/
	for (LayerType layer = LAYER_FIRST; layer < LAYER_COUNT; layer++) {
		Layer[layer].Init();
	}
}


/***********************************************************************************************
 * DisplayClass::Init_IO -- clears & re-builds the map's button list                           *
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
 *   03/17/1995 BRR : Created.                                                                 *
 *=============================================================================================*/
void DisplayClass::Init_IO(void)
{
	BASECLASS::Init_IO();
	/*
	**	Re-attach our buttons to the main map button list, only in non-edit mode.
	*/
	if (!Debug_Map) {
		TacButton.Zap();
		Add_A_Button(TacButton);
	}
}


// Fits a depth or alpha buffer to TacticalRect, holding the kept part of its entries. A buffer is made for the largest view
// the zoom allows, so that a later change of the zoom alone reuses it when it can hold the view.
template <typename Buffer>
static void Fit_View_Buffer(Buffer *& buffer, KeptMapPicture const * kept, bool zoom_only)
{
	bool const keep = kept != nullptr && kept->From.Is_Valid();
	if (zoom_only && buffer != nullptr && buffer->Reframe(TacticalRect, keep ? kept->To - kept->From.Top_Left() : Point2D(0, 0), keep)) {
		return;
	}
	std::unique_ptr<Buffer> const old(std::exchange(buffer, nullptr));
	Point2D const capacity = Largest_Map_View();
	buffer = new Buffer(TacticalRect, capacity.X, capacity.Y);
	Count_Map_Buffer((std::size_t)buffer->Get_Buffer_Width() * buffer->Get_Buffer_Rows() * sizeof(unsigned short));
	if (keep && old != nullptr) {
		buffer->Copy_From(*old, kept->From, kept->To);
	}
}


/***********************************************************************************************
 * DisplayClass::Set_View_Dimensions -- Sets the tactical display screen coordinates.          *
 *                                                                                             *
 *    Use this routine to set the tactical map screen coordinates and dimensions. This routine *
 *    is typically used when the screen size or position changes as a result of the sidebar    *
 *    changing position or appearance.                                                         *
 *                                                                                             *
 * INPUT:   x,y   -- The X and Y pixel position on the screen for the tactical map upper left  *
 *                   corner.                                                                   *
 *                                                                                             *
 *          width -- The width of the tactical display (in icons). If this parameter is        *
 *                   omitted, then the width will be as wide as the screen will allow.         *
 *                                                                                             *
 *          height-- The height of the tactical display (in icons). If this parameter is       *
 *                   omitted, then the width will be as wide as the screen will allow.         *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   12/06/1994 JLB : Created.                                                                 *
 *   06/27/1995 JLB : Adjusts tactical map position if necessary.                              *
 *=============================================================================================*/
void DisplayClass::Set_View_Dimensions(Rect const & dimensions)
{
	DebugString("Set_View_Dimensions(%d,%d,%d,%d)\n", dimensions.X, dimensions.Y, dimensions.Width, dimensions.Height);

	// A change of the zoom alone keeps the map's drawn picture where the old view and the new one overlap.
	bool const zoom_only = dimensions == ScreenTacticalRect && TacticalMap != NULL;
	bool const keep = zoom_only && Map_Layers_Keepable();
	Rect const old_view = TacticalRect;
	MapViewStep const step = Begin_Map_View_Step();

	// The map view keeps its corner on screen; zooming out makes it larger than its screen area.
	ScreenTacticalRect = dimensions;
	TacticalRect = dimensions;
	if (!zoom_only) {
		Hold_View_Zoom_To_Limit();
	}
	if (ViewZoom != 1.0) {
		TacticalRect.Width = int(dimensions.Width / ViewZoom);
		TacticalRect.Height = int(dimensions.Height / ViewZoom);
	}
	if (TacticalMap != NULL) {
		TacticalMap->Set_View_Dimensions(TacticalRect);
	}

	KeptMapPicture kept{ Rect(), Point2D(0, 0) };
	if (keep) {
		Point2D const offset = TacticalMap->Drawn_Picture_Offset();
		Rect const shown = Intersect(TacticalMap->Drawn_Picture_Part(old_view.Width, old_view.Height) + offset, Rect(0, 0, TacticalRect.Width, TacticalRect.Height));
		if (shown.Is_Valid()) {
			kept = KeptMapPicture{ shown - offset, shown.Top_Left() };
		}
	}
	Allocate_Map_Surfaces(keep ? &kept : nullptr);

	if (TacticalMap != NULL) {
		Hide_Mouse();

		GpuMap_Release_References();
		Fit_View_Buffer(DepthBuffer, keep ? &kept : nullptr, zoom_only);
		Fit_View_Buffer(AlphaBuffer, keep ? &kept : nullptr, zoom_only);
		if (keep) {
			TacticalMap->Picture_Moved_To_View(Rect(kept.To.X, kept.To.Y, kept.From.Width, kept.From.Height));
		}
		GpuLayer_View_Changed(TacticalRect, kept.From, kept.To);

		Show_Mouse();
	}
	if (zoom_only) {
		End_Map_View_Step(step);
	}

	Map.Reposition_Sidebar();

	TacButton.X = ScreenTacticalRect.X;
	TacButton.Y = ScreenTacticalRect.Y;
	TacButton.Width = ScreenTacticalRect.Width;
	TacButton.Height = ScreenTacticalRect.Height;

	if (ToolTips != NULL) {
		ToolTip tooltip;
		tooltip.ID = 500;
		tooltip.Text = TXT_NONE;
		tooltip.Region = ScreenTacticalRect;
		ToolTips->Replace(&tooltip);
	}

	// A zoom leaves the screen area as it was, so the messages and the line being typed stay.
	if (!zoom_only) {
		Session.Messages.Init(
			ScreenTacticalRect.X, ScreenTacticalRect.Y, // x,y for messages
			HUD_MESSAGE_LINES,                  // max # msgs
			98,                                 // max msg length, as gamemd's message list (0x62)
			HUD_MESSAGE_LINE_HEIGHT,            // font height in pixels
			-1, -1,                             // x,y for edit line (appears above msgs)
			0,                                  /// enable edit overflow
			20,                                 // min,
			98,                                 // max for trimming overflow, as gamemd (0x62)
			ScreenTacticalRect.Width);          // Width in pixels of buffer

		Session.Messages.Set_Width(ScreenTacticalRect.Width);
	}

	DebugString("Set_View_Dimensions(exit)\n");
}


/***********************************************************************************************
 * DisplayClass::Set_Cursor_Shape -- Changes the shape of the terrain square cursor.           *
 *                                                                                             *
 *    This routine is used to set up the terrain cursor according to the size of the object    *
 *    that is to be placed down. The terrain cursor looks like an arbitrary collection of      *
 *    hatched square overlays. Typical use is when placing buildings.                          *
 *                                                                                             *
 * INPUT:   list  -- A pointer to the list that contains offsets to the cells that are to      *
 *                   be marked.                                                                *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/03/1994 JLB : Created.                                                                 *
 *   06/26/1995 JLB : Puts placement cursor into static buffer.                                *
 *=============================================================================================*/
void DisplayClass::Set_Cursor_Shape(Cell const * list)
{
	if (CursorSize) {
		Cursor_Mark(ZoneCell+ZoneOffset, false);
	}
	ZoneOffset = CELL_NONE;

	if (list) {
		//int	w,h;
		static Cell _list[120];

		memcpy(_list, list, sizeof(_list));
		CursorSize = _list;
		Cell dim = Get_Occupy_Dimensions (CursorSize);
		dim -= Cell(1,1);
		ZoneOffset = -dim / 2;
		Cursor_Mark(ZoneCell+ZoneOffset, true);
	} else {
		CursorSize = 0;
	}
}


/// <summary>
/// Reports whether a building already on the map can anchor a placement for the given house.
/// A house's own building anchors when its type is BaseNormal. An ally's building anchors only
/// when the match allows building off an ally and its type is EligibileForAllyBuilding.
/// </summary>
static bool Is_Adjacency_Anchor(BuildingClass const * base, HouseClass const * house)
{
	if (base->House == house) {
		return(base->Class->IsBase);
	}
	if (!Session.Options.BuildOffAlly) {
		return(false);
	}
	return(base->House->Is_Ally(house) && base->Class->IsEligibileForAllyBuilding);
}


/***********************************************************************************************
 * DisplayClass::Passes_Proximity_Check -- Determines if building placement is near friendly sq*
 *                                                                                             *
 *    This routine is used by the building placement cursor logic to determine whether the     *
 *    at the current cursor position if the building would be adjacent to another friendly     *
 *    building. In cases where this is not true, then the building cannot be placed at all.    *
 *    This determination is returned by the function.                                          *
 *                                                                                             *
 * INPUT:   object   -- The building object that the current placement system is examining.    *
 *                                                                                             *
 *          house    -- The house to base the proximity check upon. Typically this is the      *
 *                      player's house, but in multiplay, the computer needs to check for      *
 *                      proximity as well.                                                     *
 *                                                                                             *
 *          list     -- Pointer to the building's offset list.                                 *
 *                                                                                             *
 *          trycell  -- The cell to base the offset list on.                                   *
 *                                                                                             *
 * OUTPUT:  bool; Can the pending building object be placed at the present cursor location     *
 *                checking only for proximity to friendly buildings?  If this isn't for a      *
 *                building type object, then this routine always returns true.                 *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/06/1994 JLB : Created.                                                                 *
 *   06/07/1994 JLB : Handles concrete check.                                                  *
 *   10/11/1994 BWG : Added IsProximate check for ore refineries                               *
 *=============================================================================================*/
bool DisplayClass::Passes_Proximity_Check(ObjectTypeClass const * object, HousesType house, Cell const * list, Cell const & trycell) const
{
	if (house != PlayerPtr->HeapID) {
		return(true);
	}

	/*
	**	In editor mode, the proximity check always passes.
	*/
	if (Debug_Map) {
		return(true);
	}

	if (list == NULL || trycell == CELL_NONE) {
		return(true);
	}

	if (object == NULL || object->RTTI != RTTI_BUILDINGTYPE) {
		return(true);
	}

	BuildingTypeClass const * building = (BuildingTypeClass const *)object;

	int height = building->Height();
	int width = building->Width();

	// Adjacent.Disallowed.Prohibit (Phobos) keeps the structure away from others whatever else stands near.
	if (Is_Kept_Away(*building, trycell, *Houses[house])) {
		return(false);
	}

	int adj = (building->Adjacent + 1);

	int tryX = trycell.X;
	int tryY = trycell.Y;

	int xmin = tryX - adj;
	int ymin = tryY - adj;

	int xmax = xmin + ((2 * adj) + width);
	int ymax = ymin + ((2 * adj) + height);

	bool retval = false;

	/*
	**	Scan through all cells that the building foundation would cover. If any adjacent
	**	cells to these are of friendly persuasion, then consider the proximity check to
	**	have been a success.
	*/
	for (int x = xmin; x < xmax; x++) {
		for (int y = ymin; y < ymax; y++) {
			Cell newcell(x, y);

			if ((short)x < tryX || (short)x >= tryX + width || (short)y < tryY || (short)y >= tryY + height) {
				CellClass * cellptr = &Map[newcell];

				/*
				**	The special cell ownership flag allows building adjacent
				**	to friendly walls and bibs even though there is no official
				**	building located there.
				*/
				//BG: Modified so only walls can be placed next to walls - buildings can't.
				if (building->IsWall) {

					if (cellptr->Owner == house) {
						retval = true;
						//break;
					}
				}

				BuildingClass * newbase = cellptr->Cell_Building();

				// we've found a building...
				if (newbase != NULL && Is_Adjacency_Anchor(newbase, Houses[house]) && Serves_As_Neighbour(*building, *newbase, *Houses[house])) {
					retval = true;
					//break;
				}
			}
		}
	}

	return(retval);
}


/// <summary>
/// Determines if building placement is clear of the shroud.
/// This routine is used by the building placement cursor logic to determine whether the
/// building would sit upon ground that the player cannot currently see. Buildings that lay
/// their own tile down are allowed to build into the shroud regardless.
/// </summary>
/// <param name="object">The building object that the current placement system is examining.</param>
/// <param name="house">The house to base the shroud check upon.</param>
/// <param name="list">Pointer to the building's offset list.</param>
/// <param name="trycell">The cell to base the offset list on.</param>
/// <returns>bool; Can the pending building object be placed at the present cursor location
/// checking only for the shroud? If this isn't for a building type object, then this
/// routine always returns true.</returns>
bool DisplayClass::Passes_Shroud_Check(ObjectTypeClass const * object, HousesType house, Cell const * list, Cell const & trycell) const
{
	if (house != PlayerPtr->HeapID) {
		return(true);
	}

	/*
	**	In editor mode, the proximity check always passes.
	*/
	if (Debug_Map) {
		return(true);
	}

	if (list == NULL || trycell == CELL_NONE) {
		return(true);
	}

	if (object == NULL || object->RTTI != RTTI_BUILDINGTYPE) {
		return(true);
	}

	BuildingTypeClass const * building = (BuildingTypeClass const *)object;

	int height = building->Height();
	int width = building->Width();

	int tryX = trycell.X;
	int tryY = trycell.Y;

	for (int x = tryX; x < tryX + width; x++) {
		for (int y = tryY; y < tryY + height; y++) {
			Coord coord = Coord(Cell(x, y));
			coord.Z = Map.Get_Height_GL(coord);

			if (Map.Is_Shrouded(coord)) {
				if (building->ToTile == NULL) {
					return(false);
				}
				return(true);
			}
		}
	}

	return(true);
}


/***********************************************************************************************
 * DisplayClass::Set_Cursor_Pos -- Controls the display and animation of the tac cursor.       *
 *                                                                                             *
 *    This routine controls the location, display, and animation of the                        *
 *    tactical map cursor.                                                                     *
 *                                                                                             *
 * INPUT:   pos   -- Position to move the cursor do. If -1 is passed then                      *
 *                   the cursor will just be hidden. If the position                           *
 *                   passed is the same as the last position passed in,                        *
 *                   then animation could occur (based on timers).                             *
 *                                                                                             *
 * OUTPUT:     none                                                                            *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/22/1991 JLB : Created.                                                                 *
 *   06/02/1994 JLB : Converted to member function.                                            *
 *   06/08/1994 JLB : If position is -1, then follow mouse.                                    *
 *   02/28/1995 JLB : Forces placement cursor to fit on map.                                   *
 *=============================================================================================*/
Cell DisplayClass::Set_Cursor_Pos(Cell const & xpos)
{
	Cell	prevpos;			// Last position of cursor (for jump-back reasons).
	Cell	pos = xpos;

	/*
	**	Follow the mouse position if no cell number is provided.
	*/
	if (pos == CELL_NONE) {
		Point2D tl = TacticalRect.TopLeft;
		if (ScreenTacticalRect.Is_Point_Within(MouseCursor->Get_Mouse_Point())) {
			Point2D mouse = tl + Screen_To_View_Point(MouseCursor->Get_Mouse_Point());
			Cell click = Map.Click_Cell_Calc(mouse);
			if (click != CELL_NONE) {
				pos = click;
			}
		} else {
			Point2D mouse = Screen_To_View_Point(MouseCursor->Get_Mouse_Point());
			pos = TacticalMap->Pixel_To_Cell(mouse);
		}

	}

	if (CursorSize == NULL) {
		prevpos = ZoneCell;
		ZoneCell = pos;
		return(prevpos);
	}

	/*
	**	Adjusts the position so that the placement cursor is never part way off the
	**	tactical map.
	*/
	if (!Debug_Map) {
		pos = TacticalMap->Clamp_Cursor_To_Tactical(pos + ZoneOffset, CursorSize) - ZoneOffset;
	}

	/*
	**	This checks to see if NO animation or drawing is to occur and, if so,
	**	exits.
	*/
	if (pos == ZoneCell) return(pos);

	prevpos = ZoneCell;

	/*
	**	If the cursor is visible, then handle the graphic update.
	**	Otherwise, just update the global position of the cursor.
	*/
	if (CursorSize != NULL) {

		/*
		**	Erase the old cursor (if it exists) AND the cursor is moving.
		*/
		if (pos != ZoneCell && ZoneCell != CELL_NONE) {
			Cursor_Mark(ZoneCell+ZoneOffset, false);
		}

		/*
		**	Render the cursor (could just be animation).
		*/
		if (pos != CELL_NONE) {
			Cursor_Mark(pos+ZoneOffset, true);
		}
	}
	ZoneCell = pos;
	ProximityCheck = Passes_Proximity_Check(PendingObject, PendingHouse, CursorSize, ZoneCell+ZoneOffset);
	ShroudCheck = Passes_Shroud_Check(PendingObject, PendingHouse, CursorSize, ZoneCell+ZoneOffset);

	return(prevpos);
}


/***********************************************************************************************
 * DisplayClass::Get_Occupy_Dimensions -- computes width & height of the given occupy list     *
 *                                                                                             *
 * INPUT:                                                                                      *
 *      w      ptr to fill in with height                                                      *
 *      h      ptr to fill in with width                                                       *
 *                                                                                             *
 * OUTPUT:                                                                                     *
 *      none.                                                                                  *
 *                                                                                             *
 * WARNINGS:                                                                                   *
 *      none.                                                                                  *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   03/31/1995 BRR : Created.                                                                 *
 *=============================================================================================*/
Cell DisplayClass::Get_Occupy_Dimensions(Cell const * list) const
{
	int min_x = MAP_CELL_W;
	int max_x = -MAP_CELL_W;
	int min_y = MAP_CELL_H;
	int max_y = -MAP_CELL_H;
	int x,y;

	Cell cell(0, 0);

	if (list != NULL) {
		/*
		**	Loop through all cell offsets, accumulating max & min x- & y-coords
		*/
		while (*list != REFRESH_EOL) {
			/*
			**	Compute x & y coords of the current cell offset.  We can't use Cell_X()
			** & Cell_Y(), because they use shifts to compute the values, and if the
			**	offset is negative we'll get a bogus coordinate!
			*/
			x = list->X;
			y = list->Y;

			max_x = std::max(max_x, x);
			min_x = std::min(min_x, x);
			max_y = std::max(max_y, y);
			min_y = std::min(min_y, y);

			list++;
		}

		cell.X = std::max(1, max_x - min_x + 1);
		cell.Y = std::max(1, max_y - min_y + 1);
	}
	return(cell);
}


/***********************************************************************************************
 * DisplayClass::Cursor_Mark -- Set or resets the cursor display flag bits.                    *
 *                                                                                             *
 *    This routine will clear or set the cursor display bits on the map.                       *
 *    If the bit is set, then the cursor will be rendered on that map                          *
 *    icon.                                                                                    *
 *                                                                                             *
 * INPUT:   pos   -- Position of the upper left corner of the cursor.                          *
 *                                                                                             *
 *          on    -- Should the bit be turned on?                                              *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   Be sure that every call to set the bits is matched by a                         *
 *             corresponding call to clear the bits.                                           *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/04/1991 JLB : Created.                                                                 *
 *   06/02/1994 JLB : Converted to member function.                                            *
 *=============================================================================================*/
void DisplayClass::Cursor_Mark(Cell const &pos, bool on)
{
	Cell const * ptr;
	CellClass * cellptr;

	if (pos == CELL_NONE) return;

	/*
	**	For every cell in the CursorSize list, invoke its Redraw_Objects and
	**	toggle its IsCursorHere flag
	*/
	ptr = CursorSize;
	while (*ptr != REFRESH_EOL) {
		Cell cell = Cell(pos + *ptr++);
		if (In_Radar(cell)) {
			cellptr = &(*this)[cell];
			if (on) {
				cellptr->IsCursorHere = true;
			} else {
				cellptr->IsCursorHere = false;
			}
		}
	}
}


/***********************************************************************************************
 * DisplayClass::AI -- Handles the maintenance tasks for the map display.                      *
 *                                                                                             *
 *    This routine is called once per game display frame (15 times per second). It handles     *
 *    the mouse shape tracking and map scrolling as necessary.                                 *
 *                                                                                             *
 * INPUT:   input -- The next key just fetched from the input queue.                           *
 *                                                                                             *
 *          x,y   -- Mouse coordinates.                                                        *
 *                                                                                             *
 * OUTPUT:  Modifies the input code if necessary. When the input code is consumed, it gets     *
 *          set to 0.                                                                          *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/01/1994 JLB : Created.                                                                 *
 *   06/02/1994 JLB : Filters mouse click input.                                               *
 *   06/07/1994 JLB : Fixed so template click will behave right.                               *
 *   10/14/1994 JLB : Changing cursor shape over target.                                       *
 *   12/31/1994 JLB : Takes mouse coordinates as parameters.                                   *
 *   06/27/1995 JLB : Breaks out of rubber band mode if mouse leaves map.                      *
 *=============================================================================================*/
void DisplayClass::AI(KeyNumType & input, Point2D const & xy)
{
	BASECLASS::AI(input, xy);
}


/***********************************************************************************************
 * DisplayClass::Submit -- Adds a game object to the map rendering system.                     *
 *                                                                                             *
 *    This routine is used to add an arbitrary (but tangible) game object to the map. It will  *
 *    be rendered (made visible) once it is submitted to this function. This function builds   *
 *    the list of game objects that get rendered each frame as necessary. It is possible to    *
 *    submit the game object to different rendering layers. All objects in a layer get drawn   *
 *    at the same time. Using this layer method it becomes possible to have objects "below"    *
 *    other objects.                                                                           *
 *                                                                                             *
 * INPUT:   object   -- Pointer to the object to add.                                          *
 *                                                                                             *
 *          layer    -- The layer to add the object to.                                        *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/31/1994 JLB : Created.                                                                 *
 *   05/31/1994 JLB : Improved layer system.                                                   *
 *   05/31/1994 JLB : Sorts object position if this is for the ground layer.                   *
 *=============================================================================================*/
void DisplayClass::Submit(ObjectClass const * object)
{
	if (object) {
		if (object->Layer != LAYER_NONE) {
			Remove(object);
		}
		LayerType layer = object->In_Which_Layer();
		if (layer != LAYER_NONE) {
			if (Layer[layer].Submit(object, (layer == LAYER_GROUND))) {
				((ObjectClass *)object)->Layer = layer;
			}
		}
	}
}


/***********************************************************************************************
 * DisplayClass::Remove -- Removes a game object from the rendering system.                    *
 *                                                                                             *
 *    Every object that is to disappear from the map must be removed from the rendering        *
 *    system.                                                                                  *
 *                                                                                             *
 * INPUT:   object   -- The object to remove.                                                  *
 *                                                                                             *
 *          layer    -- The layer to remove it from.                                           *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/31/1994 JLB : Created.                                                                 *
 *   05/31/1994 JLB : Improved layer system.                                                   *
 *=============================================================================================*/
void DisplayClass::Remove(ObjectClass const * object)
{
	assert(object != 0);
	assert(object->IsActive);

	if (object) {
		if (object->Layer != LAYER_NONE) {
			if (Layer[object->Layer].Delete((ObjectClass *)object)) {
				((ObjectClass *)object)->Layer = LAYER_NONE;
			}

			if (object->Layer != LAYER_NONE) {
				for (int l = LAYER_FIRST; l < LAYER_COUNT; l++) {
					while (Layer[l].Delete((ObjectClass *)object)) { } // delete all instances
				}
				((ObjectClass *)object)->Layer = LAYER_NONE;
			}
		}
	}
}


/***********************************************************************************************
 * DisplayClass::Scroll_Map -- Scroll the tactical map in desired direction.                   *
 *                                                                                             *
 *    This routine is used to scroll the tactical map view in the desired                      *
 *    direction. It can also be used to determine if scrolling would be                        *
 *    legal without actually performing any scrolling action.                                  *
 *                                                                                             *
 * INPUT:   facing   -- The direction to scroll the tactical map.                              *
 *                                                                                             *
 *          distance -- The distance in leptons to scroll the map.                             *
 *                                                                                             *
 *          really   -- Should the map actually be scrolled?  If false,                        *
 *                      then only the legality of a scroll is checked.                         *
 *                                                                                             *
 * OUTPUT:  bool; Would scrolling in the desired direction be possible?                        *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   10/07/1992 JLB : Created.                                                                 *
 *   05/20/1994 JLB : Converted to member function.                                            *
 *   08/09/1995 JLB : Added distance parameter.                                                *
 *   08/10/1995 JLB : Any direction scrolling.                                                 *
 *=============================================================================================*/
bool DisplayClass::Scroll_Map(FacingType facing, int & distance, bool really)
{
	/*
	**	If the distance is invalid then no further checking is required. Bail
	**	with a no-can-do flag.
	*/
	if (distance == 0 && !really) return(false);

	if (!really) {
		return(TacticalMap->Scroll_Dir(facing) != FACING_NONE);
	}

	Camera_Note_Scroll();
	TacticalMap->Scroll_Map(facing, distance);
	return(true);
}


/***********************************************************************************************
 * DisplayClass::Map_Cell -- Mark specified cell as having been mapped.                        *
 *                                                                                             *
 *    This routine maps the specified cell. The cell must not already                          *
 *    have been mapped and the mapping player must be the human.                               *
 *    This routine will update any adjacent cell map icon as appropriate.                      *
 *                                                                                             *
 * INPUT:   cell  -- The cell to be mapped.                                                    *
 *                                                                                             *
 *          house -- The player that is doing the mapping.                                     *
 *                                                                                             *
 * OUTPUT:  bool; Was action taken to map this cell?                                           *
 *                                                                                             *
 * WARNINGS:   none.                                                                           *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   08/05/1992 JLB : Created.                                                                 *
 *   04/30/1994 JLB : Converted to member function.                                            *
 *   05/24/1994 JLB : Takes pointer to HouseClass.                                             *
 *   02/20/1996 JLB : Allied units reveal the map for the player.                              *
 *=============================================================================================*/
bool DisplayClass::Map_Cell(Cell const & cell, HouseClass * house)
{
	return(Uncover_Cell(cell, house, true, true));
}


/// <summary>
/// Lifts the fog from a cell for a house, leaving the shroud as it is.
/// </summary>
/// <returns>bool; Did anything change for that house?</returns>
bool DisplayClass::Fog_Map_Cell(Cell const & cell, HouseClass * house)
{
	return(Uncover_Cell(cell, house, false, true));
}


/// <summary>
/// Lifts the shroud from a cell for a house, leaving the fog as it is.
/// </summary>
/// <returns>bool; Did anything change for that house?</returns>
bool DisplayClass::Shadow_Map_Cell(Cell const & cell, HouseClass * house)
{
	return(Uncover_Cell(cell, house, true, false));
}


/// <summary>
/// Uncovers a cell for a house from the shroud, the fog, or both. The frames, redraw flags and radar follow only the house
/// whose view the screen shows, and the fogged stand-ins only the local player's house.
/// </summary>
/// <returns>bool; Did anything change for that house?</returns>
bool DisplayClass::Uncover_Cell(Cell const & cell, HouseClass * house, bool shroud, bool fog)
{
	CellClass * cellptr = &(*this)[cell];
	bool const view = Is_View_House(house);

	bool wasfogged = !cellptr->IsFogMapped[house];
	bool changed = (shroud && !cellptr->IsMapped[house]) || (fog && !cellptr->IsFogMapped[house]);
	bool newlymapped = changed;
	bool redraw = false;
	int oldshadow = shroud ? TacticalMap->Cell_Shadow(cell, false, house) : 0;
	int oldfog = fog ? TacticalMap->Cell_Shadow(cell, true, house) : 0;

	auto refresh_frames_around = [&](Cell const & center, bool isfog) {
		for (FacingType dir = FACING_FIRST; dir < FACING_COUNT; dir++) {
			CellClass * around = &(*this)[Adjacent_Cell(center, dir)];
			char frame = (char)TacticalMap->Cell_Shadow(around->CellID, isfog, house);
			char & cached = isfog ? around->FogFrame : around->ShadowFrame;
			if (frame != cached) {
				cached = frame;
				TacticalMap->Flag_Cell(*around);
			}
		}
	};

	/*
	**	Mark the cell as being mapped. This must be done first because
	**	if the IsVisible flag must be set, then it might affect the
	**	adjacent cell processing.
	*/
	if (fog) {
		cellptr->IsToFog.Clear(house);
		cellptr->IsFogMapped.Set(house);
	}
	if (shroud) {
		cellptr->IsMapped.Set(house);
		Note_Cell_Mapping(*cellptr);
	}

	if (shroud) {
		char sframe = (char)TacticalMap->Cell_Shadow(cell, false, house);
		if (sframe != oldshadow) {
			changed = true;
		}
		if (view && sframe != cellptr->ShadowFrame) {
			redraw = true;
			cellptr->ShadowFrame = sframe;
		}
		if (sframe == -1) {
			cellptr->IsVisible.Set(house);
		}
	}

	if (fog) {
		char fframe = (char)TacticalMap->Cell_Shadow(cell, true, house);
		if (fframe != oldfog) {
			changed = true;
		}
		if (view && fframe != cellptr->FogFrame) {
			redraw = true;
			cellptr->FogFrame = fframe;
		}
		if (fframe == -1) {
			cellptr->IsFogVisible.Set(house);
		}
	}

	if (view && (changed || redraw)) {
		TacticalMap->Flag_Cell(*cellptr);
	}

	/*
	**	Check out all adjacent cells to see if they need
	**	to be mapped as well. This is necessary because of the
	**	"unique" method of showing shadowed cells. Many combinations
	**	are not allowed, and to fix this, just map the cells until
	**	all is ok.
	*/
	for (FacingType dir = FACING_FIRST; dir < FACING_COUNT; dir++) {
		Cell c = Adjacent_Cell(cell, dir);
		if (c == cell) continue;
		CellClass * cptr = &(*this)[c];

		if (shroud && !cptr->IsVisible[house]) {
			int shadow = TacticalMap->Cell_Shadow(c, false, house);

			if (shadow == -1) {
				if (!cptr->IsMapped[house]) {
					Uncover_Cell(c, house, shroud, fog);
				} else {
					cptr->IsVisible.Set(house);
					if (view) {
						TacticalMap->Flag_Cell(*cptr);
						refresh_frames_around(c, false);
					}
				}
			} else if (shadow != -2 && !cptr->IsMapped[house]) {
				Uncover_Cell(c, house, shroud, fog);
			} else if (view && shadow >= 0 && shadow != cptr->ShadowFrame) {
				cptr->ShadowFrame = (char)shadow;
				TacticalMap->Flag_Cell(*cptr);
			}
		}

		if (fog && !cptr->IsFogVisible[house]) {
			int fogframe = TacticalMap->Cell_Shadow(c, true, house);

			if (fogframe == -1) {
				if (!cptr->IsFogMapped[house]) {
					Uncover_Cell(c, house, shroud, fog);
				} else {
					cptr->IsFogVisible.Set(house);
					if (view) {
						TacticalMap->Flag_Cell(*cptr);
						refresh_frames_around(c, true);
					}
				}
			} else if (fogframe != -2 && !cptr->IsFogMapped[house]) {
				Uncover_Cell(c, house, shroud, fog);
			} else if (view && fogframe >= 0 && fogframe != cptr->FogFrame) {
				cptr->FogFrame = (char)fogframe;
				TacticalMap->Flag_Cell(*cptr);
			}
		}
	}

	if (changed && (house->Is_Player_View() || view)) {
		Map.Reveal_Nearby_Technos(cellptr, house, newlymapped);
	}

	if (house == PlayerPtr && fog && wasfogged && Scen->Special.IsFogOfWar) {
		cellptr->Unfog_Cell();
	}

	return(changed);
}


/***********************************************************************************************
 * DisplayClass::Cell_Object -- Determines what has been clicked on.                           *
 *                                                                                             *
 *    This routine is used to determine what the player has clicked on.                        *
 *    It is passed the cell that the click was on and it then examines                         *
 *    the cell and returns with a pointer to the object that is there.                         *
 *                                                                                             *
 * INPUT:   cell  -- The cell that has been clicked upon.                                      *
 *                                                                                             *
 *          x,y   -- Optional offsets from the upper left corner of the cell to be used in     *
 *                   determining exactly which object in the cell is desired.                  *
 *                                                                                             *
 * OUTPUT:  Returns with a pointer to the object that is "clickable" in                        *
 *          the specified cell.                                                                *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/14/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
ObjectClass * DisplayClass::Cell_Object(Cell const & cell, Point2D const & point) const
{
	return(*this)[cell].Cell_Object(point);
}


// Whether the selection box and the next and previous object keys pass over the object.
static bool Is_Passed_Over(ObjectClass const * object)
{
	return(object->Is_Techno() && !static_cast<TechnoClass const *>(object)->Can_Be_Selected_Now());
}


/***********************************************************************************************
 * DisplayClass::Next_Object -- Searches for next object on display.                           *
 *                                                                                             *
 *    This utility routine is used to find the "next" object from the object specified. This   *
 *    is typically used when <TAB> is pressed and the current object shifts.                   *
 *                                                                                             *
 * INPUT:   object   -- The current object to base the "next" calculation off of.              *
 *                                                                                             *
 * OUTPUT:  Returns with a pointer to the next object. If there is no objects available,       *
 *          then NULL is returned.                                                             *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/20/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
ObjectClass * DisplayClass::Next_Object(ObjectClass * object) const
{
	ObjectClass * firstobj = NULL;
	bool foundmatch = false;

	if (object == NULL) {
		foundmatch = true;
	}

	static LayerType _layers[] = {
		LAYER_GROUND,
		LAYER_AIR,
		LAYER_TOP
	};

	for (int lindex = 0; lindex < ARRAY_SIZE(_layers); lindex++) {
		for (int uindex = 0; uindex < Layer[_layers[lindex]].Count(); uindex++) {
			ObjectClass * obj = Layer[_layers[lindex]][uindex];

			/*
			**	Verify that the object can be selected by and is owned by the player.
			*/
			if (obj != NULL && obj->Is_Players_Army() && !Is_Passed_Over(obj)) {
				if (firstobj == NULL) firstobj = obj;
				if (foundmatch) return(obj);
				if (object == obj) foundmatch = true;
			}
		}
	}
	return(firstobj);
}


/***********************************************************************************************
 * DisplayClass::Prev_Object -- Searches for the previous object on the map.                   *
 *                                                                                             *
 *    This routine will search for the previous object. Previous is defined as the one listed  *
 *    before the specified object in the ground layer. If there is no specified object, then   *
 *    the last object in the ground layer is returned.                                         *
 *                                                                                             *
 * INPUT:   object   -- Pointer to the object that "previous" is to be defined from.           *
 *                                                                                             *
 * OUTPUT:  Returns with a pointer to the object previous to the specified one.                *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   08/24/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
ObjectClass * DisplayClass::Prev_Object(ObjectClass * object)  const
{
	ObjectClass * firstobj = NULL;
	bool foundmatch = false;

	if (object == NULL) {
		foundmatch = true;
	}

	static LayerType _layers[] = {
		LAYER_TOP,
		LAYER_AIR,
		LAYER_GROUND
	};

	for (int lindex = 0; lindex < ARRAY_SIZE(_layers); lindex++) {
		for (int uindex = Layer[_layers[lindex]].Count()-1; uindex >= 0; uindex--) {
			ObjectClass * obj = Layer[_layers[lindex]][uindex];

			/*
			**	Verify that the object can be selected by and is owned by the player.
			*/
			if (obj != NULL && obj->Is_Players_Army() && !Is_Passed_Over(obj)) {
				if (firstobj == NULL) firstobj = obj;
				if (foundmatch) return(obj);
				if (object == obj) foundmatch = true;
			}
		}
	}

	return(firstobj);
}


/***********************************************************************************************
 * DisplayClass::Calculated_Cell -- Fetch a map cell based on specified method.                *
 *                                                                                             *
 *    Find a cell meeting the specified requirements. This function is                         *
 *    used for scenario reinforcements.                                                        *
 *                                                                                             *
 * INPUT:   dir   -- Method of picking a map cell.                                             *
 *                                                                                             *
 *          waypoint -- Closest waypoint to use for finding appropriate map edge.              *
 *                                                                                             *
 *          cell  -- Cell to find closest edge to if waypoint not specified.                   *
 *                                                                                             *
 *          loco  -- The locomotion of the reinforcements that are trying to enter.            *
 *                                                                                             *
 *          zonecheck   -- Is zone checking required?                                          *
 *                                                                                             *
 *          mzone    -- The movement zone type to check against (only if zone checking).       *
 *                                                                                             *
 * OUTPUT:  Returns with the calculated cell. If 0, then this indicates                        *
 *          that no legal cell was found.                                                      *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   10/07/1992 JLB : Created.                                                                 *
 *   04/11/1994 JLB : Revamped.                                                                *
 *   05/18/1994 JLB : Converted to member function.                                            *
 *   12/18/1995 JLB : Handles edge preference scan.                                            *
 *   06/24/1996 JLB : Removed Dune II legacy code.                                             *
 *   06/25/1996 JLB : Rewrote and greatly simplified.                                          *
 *   10/05/1996 JLB : Checks for zone and crushable status.                                    *
 *=============================================================================================*/
Cell DisplayClass::Calculated_Cell(SourceType dir, Cell const & waypoint, Cell const & cell, SpeedType loco, bool zonecheck, MZoneType mzone) const
{
	bool vert = false;
	bool horz = false;
	int x = 0;
	int y = 0;
	Cell punt;				// If all else fails, return this cell location.
	int zone = -1;			// Tentative zone for legality checking.
	int index;

	/*
	**	Waypoint edge detection for ground based reinforcements that have a waypoint origin are
	**	determined by finding the closest map edge to the waypoint. Reinforcement location
	**	scanning starts from that position.
	*/
	Cell trycell(0,0);
	if (waypoint != CELL_NONE) {
		trycell = waypoint;
	}
	if (trycell == CELL_NONE) {
		trycell = cell;
	}

	/*
	**	If zone checking is requested, then find the correct zone to use.
	*/
	if (zonecheck && trycell != CELL_NONE) {
		zone = Map.Get_Cell_Zone(trycell, mzone, true);
	}

	/*
	**	If the cell or waypoint specified as been detected as legal, then set up the map edge
	**	scanning values accordingly.
	*/
	Point2D trypoint = Cell_To_LocalRect_Point(Point2D(trycell.X, trycell.Y));
	if (trycell != CELL_NONE) {
		x = trypoint.X - LocalRect.X;
		x = std::min(x, (-trypoint.X + (LocalRect.X+LocalRect.Width)));
		x *= 2;

		y = trypoint.Y - 2 * LocalRect.Y;
		y = std::min(y, (-trypoint.Y + 2 * (LocalRect.Y+LocalRect.Height)));

		if (x < y) {
			vert = true;
			horz = false;
			if ((trypoint.X-LocalRect.X) < LocalRect.Width/2) {
				x = -1;
				dir = SOURCE_WEST;
			} else {
				x = LocalRect.Width;
				dir = SOURCE_EAST;
			}
			y = trypoint.Y - LocalRect.Y;

		} else {

			vert = false;
			horz = true;
			if ((trypoint.Y - 2 * LocalRect.Y) < (2 * LocalRect.Height)/2) {
				y = -1;
				dir = SOURCE_NORTH;
			} else {
				y = 2 * LocalRect.Height;
				dir = SOURCE_SOUTH;
			}
			x = trypoint.X - LocalRect.X;
		}

	} else {

		/*
		**	If no map edge can be inferred from the waypoint, then go with the
		**	map edge specified by the edge parameter.
		*/
		if (!vert && !horz) {
			switch (dir) {
				default:
				case SOURCE_NORTH:
					horz = true;
					y = 0;
					x = Random_Pick(1, LocalRect.Width) - 1;
					break;

				case SOURCE_SOUTH:
					horz = true;
					y = 2 * LocalRect.Height + 2;
					x = Random_Pick(1, LocalRect.Width) - 1;
					break;

				case SOURCE_EAST:
					vert = true;
					x = LocalRect.Width;
					y = Random_Pick(1, 2 * LocalRect.Height) - 1;
					break;

				case SOURCE_WEST:
					vert = true;
					x = 0;
					y = Random_Pick(0, 2 * LocalRect.Height) - 1;
					break;

			}
		}
	}

	/*
	**	Determine the default reinforcement cell if all else fails.
	*/
	punt = Cell(LocalRect_To_Cell_Point(Point2D(1, LocalRect.Width/2)));

	/*
	**	Scan through the vertical and horizontal edges of the map looking for
	**	a relatively clear cell for object placement. The cell scanned is
	**	from the edge position specified by the X and Y variables.
	*/
	if (vert) {
		int modifier = (dir != SOURCE_EAST) ? 1 : -1;

		for (index = 0; index < LocalRect.Height * 2; index++) {
			int yy = (y + index) % (LocalRect.Height * 2);

			Cell outcell(LocalRect_To_Cell_Point(Point2D(x, yy)));
			Cell incell(LocalRect_To_Cell_Point(Point2D(x + modifier, yy)));

			if (Good_Reinforcement_Cell(outcell, incell, loco, zone, mzone)) {
				return(outcell);
			}
		}
		return(punt);
	}

	if (horz) {
		int modifier = (dir == SOURCE_NORTH) ? 1 : -1;

		if (dir == SOURCE_SOUTH) {
			DynamicVectorClass<Cell> cells;

			for (x = 0; x < LocalRect.Width; x++) {
				for (y = 0; y < 15; y++) {
					Cell newcell(LocalRect_To_Cell_Point(Point2D(x, y + 2 * LocalRect.Height)));
					if (!In_Local_Radar(newcell, true) && Good_Reinforcement_Cell(newcell, trycell, loco, zone, mzone)) {
						cells.Add(newcell);
						break;
					}
				}
			}
			index = cells.Count();

			if (trycell == CELL_NONE) {
				if (index > 0) {
					punt = cells[Random_Pick(0, index - 1)];
				}
			} else {
				int dist = -1;
				Cell best = CELL_NONE;
				for (int i = 0; i < cells.Count(); i++) {
					int d = Gamemd_Length_2D(trycell.X - cells[i].X, trycell.Y - cells[i].Y);
					if (dist == -1 || d < dist) {
						best = cells[i];
						dist = d;
					}
				}
				punt = best;
			}

			return(punt);
		} else {
			for (index = 0; index < LocalRect.Width; index++) {
				int xx = (x + index) % LocalRect.Width;

				Cell outcell(LocalRect_To_Cell_Point(Point2D(xx, y)));
				Cell incell(LocalRect_To_Cell_Point(Point2D(xx, y + modifier)));

				if (Good_Reinforcement_Cell(outcell, incell, loco, zone, mzone)) {
					return(outcell);
				}
			}
		}
	}

	/*
	**	If there was no success in finding a suitable reinforcement edge cell, then return
	**	with the default 'punt' cell location.
	*/
	return(punt);
}


/***********************************************************************************************
 * DisplayClass::Good_Reinforcement_Cell -- Checks cell for renforcement legality.             *
 *                                                                                             *
 *    This routine will check the secified cell (given the specified conditions) and determine *
 *    if that is a good cell for reinforcement purposes. It checks for passability of the cell *
 *    as well as zone and whether blocking walls can be crushed.                               *
 *                                                                                             *
 * INPUT:   outcell  -- The cell that is just outside the edge of the map.                     *
 *                                                                                             *
 *          incell   -- The cell that is just inside the edge of the map.                      *
 *                                                                                             *
 *          loco     -- The locomotion type of the reinforcement.                              *
 *                                                                                             *
 *          zone     -- The zone that the eventual movement destination lies. A reinforcement  *
 *                      edge must fall within the same zone.                                   *
 *                                                                                             *
 *          mzone    -- The zone check type to check against (if zone checking required)       *
 *                                                                                             *
 * OUTPUT:  bool; Is the specified cell good for reinforcement purposes?                       *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   10/05/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
bool DisplayClass::Good_Reinforcement_Cell(Cell const & outcell, Cell const & incell, SpeedType loco, int zone, MZoneType mzone) const
{
	/*
	**	If the map edge location is not clear for object placement, then this is not
	**	a good cell for reinforcement purposes.
	*/
	if (!(*this)[outcell].Is_Clear_To_Move(loco, true, true)) {
		return(false);
	}

	/*
	**	If it looks like the on-map cell cannot be driven on to, then return with
	**	the failure code.
	*/
	if (!(*this)[incell].Is_Clear_To_Move(loco, true, true, zone, mzone)) {
		return(false);
	}

	/*
	**	If the reinforcement cell is already occupied, then return a failure code.
	*/
	if ((*this)[outcell].Cell_Techno() != NULL) {
		return(false);
	}
	if ((*this)[incell].Cell_Techno() != NULL) return(false);

	/*
	**	All tests have passed, return with success code.
	*/
//Mono_Printf("<%04X>\n", incell);Keyboard->Get();
	return(true);
}


/***********************************************************************************************
 * DisplayClass::TacticalClass::Action -- Processes input for the tactical map.                *
 *                                                                                             *
 *    This routine handles the input directed at the tactical map. Since input, in this        *
 *    regard, includes even the presence of the mouse over the tactical map, this routine      *
 *    is called nearly every game frame. It handles adjusting the mouse shape as well as       *
 *    giving orders to units.                                                                  *
 *                                                                                             *
 * INPUT:   flags -- The gadget event flags that triggered the call to this function.          *
 *                                                                                             *
 *          key   -- A reference to the keyboard event (if any).                               *
 *                                                                                             *
 * OUTPUT:  bool; Should processing be aborted on any succeeding buttons in the chain?         *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   02/17/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
int DisplayClass::TacticalClass::Action(unsigned flags, KeyNumType & key)
{
	int		x,y;					// Sub cell pixel coordinates.
	bool		fog, shadow;
	ObjectClass * object = 0;
	ActionType action = ACTION_NONE;		// Action possible with currently selected object.
	Point2D pixel(0, 0);

	/*
	**	Set some working variables that depend on the mouse position. For the press
	**	or release event, special mouse queuing storage variables are used. Other
	**	events must use the current mouse position globals.
	*/
	if (flags & (LEFTPRESS|RIGHTPRESS)) {
		Message_Board_Close();
	}
	if (flags & (LEFTPRESS|LEFTRELEASE|RIGHTPRESS|RIGHTRELEASE)) {
		x = Keyboard->MouseQX;
		y = Keyboard->MouseQY;
		pixel = Point2D(x, y);
	} else {
		x = Get_Mouse_X();
		y = Get_Mouse_Y();
		pixel = Get_Mouse_Point();
	}

	Coord coord;
	TacticalMap->Pixel_To_Coord(pixel);
	Cell cell;

	pixel = Screen_To_View_Point(pixel);

	Map.Resolve_Point(pixel, cell, coord, object, fog, shadow);

	/*
	**	Cause any displayed cursor to move along with the mouse cursor.
	*/
	if (cell != Map.ZoneCell) {
		Map.Set_Cursor_Pos(cell);
	}

	return(GadgetClass::Action(0, key));
}


/***********************************************************************************************
 * DisplayClass::Mouse_Right_Press -- Handles the right mouse button press.                    *
 *                                                                                             *
 *    This routine is called when the right mouse button is pressed. This action is supposed   *
 *    to cancel whatever mode or process is active. If there is nothing to cancel, then it     *
 *    will default to unselecting any units that might be currently selected.                  *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   02/24/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
void DisplayClass::Mouse_Right_Press(Point2D const & point)
{
	//nothing
}


/// <summary>
/// Handles the right mouse button being released.
/// This routine cancels whatever mode or process is currently active -- pending placement
/// first, then repair, sell, power, targetting and waypoint mode. If there is nothing at
/// all to cancel, then it falls back to unselecting whatever the player had selected.
/// </summary>
void DisplayClass::Mouse_Right_Release(Point2D const & point)
{
	if (Debug_Spawn_Cancel()) {
		Set_Default_Mouse(MOUSE_NORMAL, Map.IsSmall);
		return;
	}
	if (PendingObjectPtr && PendingObjectPtr->Is_Techno()) {
		//PendingObjectPtr->Transmit_Message(RADIO_OVER_OUT);
		PendingObjectPtr = NULL;
		PendingObject = NULL;
		PendingHouse = HOUSE_NONE;
		Set_Cursor_Shape(NULL);
	} else if (IsPlaceBeaconMode) {
		Place_Beacon_Mode_Control(0);
	} else if (IsPlanningMode) {
		// Planning mode issues no order on a right click and stays on (PlanningNodeClass::ResetPlanningState, 0x63AAC0).
	} else {
		if (IsRepairMode) {
			Repair_Mode_Control(0);
		} else {
			if (IsSellMode) {
				Sell_Mode_Control(0);
			} else {
				if (IsPowerMode) {
					Power_Mode_Control(0);
				} else {
					if (IsTargettingMode != SUPER_NONE) {
						IsTargettingMode = SUPER_NONE;
					} else {
						if (IsWaypointMode) {
							Waypoint_Mode_Control(0);
						} else {
							Unselect_All();
						}
					}
				}
			}
		}
	}

	// If it breaks... call 228.
	Set_Default_Mouse(MOUSE_NORMAL, Map.IsSmall);
}


/// <summary>
/// The cursor for a super weapon targeting action; any other action gets the plain cursor.
/// The Tiberian Sun weapons borrow the Yuri's Revenge cursor that uses the same frames.
/// </summary>
static MouseType Stock_Super_Weapon_Mouse(ActionType action)
{
	switch (action) {
		case ACTION_IRON_CURTAIN:		return(MOUSE_IRON_CURTAIN);
		case ACTION_LIGHTNING_STORM:	return(MOUSE_LIGHTNING_STORM);
		case ACTION_CHRONOSPHERE:
		case ACTION_CHRONO_WARP:		return(MOUSE_CHRONOSPHERE);
		case ACTION_PARA_DROP:
		case ACTION_AMER_PARA_DROP:		return(MOUSE_PARA_DROP);
		case ACTION_PSYCHIC_DOMINATOR:	return(MOUSE_PSYCHIC_DOMINATOR);
		case ACTION_SPY_PLANE:			return(MOUSE_SPY_PLANE);
		case ACTION_GENETIC_CONVERTER:	return(MOUSE_GENETIC_MUTATOR);
		case ACTION_FORCE_SHIELD:		return(MOUSE_FORCE_SHIELD);
		case ACTION_NO_FORCE_SHIELD:	return(MOUSE_NO_FORCE_SHIELD);
		case ACTION_PSYCHIC_REVEAL:		return(MOUSE_PSYCHIC_REVEAL);
		case ACTION_ION_CANNON:
		case ACTION_DROP_POD:			return(MOUSE_LIGHTNING_STORM);
		case ACTION_CHEM_BOMB:			return(MOUSE_DETONATE);
		case ACTION_EMPULSE:			return(MOUSE_CHRONOSPHERE);
		case ACTION_EMPULSE_RANGE:		return(MOUSE_DISALLOWED);
		default:						return(MOUSE_NORMAL);
	}
}


/// <summary>
/// The cursor a type names for an action in place of the stock one. A deploy, move or no-move cursor comes from
/// the first selected object's type, an enter or no-enter cursor from the object under the pointer, and a spy's
/// infiltration cursor from the structure under the pointer.
/// </summary>
/// <returns>Returns with the cursor the type names, or the stock one when the type names none that exists.</returns>
static MouseType Type_Cursor(MouseType stock, ActionType action, ObjectClass const * over)
{
	if (CurrentObject.Count() == 0 || CurrentObject[0] == NULL || !CurrentObject[0]->Is_Techno()) {
		return(stock);
	}
	TechnoClass const * selected = static_cast<TechnoClass const *>(CurrentObject[0]);
	TechnoTypeClass const * overtype = (over != NULL && over->Is_Techno()) ? static_cast<TechnoClass const *>(over)->TClass : NULL;

	std::string const * name = NULL;
	switch (action) {
		case ACTION_SELF:
			name = &selected->TClass->CursorDeploy;
			break;
		case ACTION_NO_DEPLOY:
			name = &selected->TClass->CursorNoDeploy;
			break;
		case ACTION_MOVE:
			name = &selected->TClass->CursorMove;
			break;
		case ACTION_NOMOVE:
			name = &selected->TClass->CursorNoMove;
			break;
		case ACTION_ENTER:
			if (overtype != NULL) name = &overtype->CursorEnter;
			break;
		case ACTION_NO_ENTER:
			if (overtype != NULL) name = &overtype->CursorNoEnter;
			break;
		case ACTION_CAPTURE:
			if (selected->RTTI == RTTI_INFANTRY && static_cast<InfantryClass const *>(selected)->Class->IsAgent && over != NULL && over->RTTI == RTTI_BUILDING) {
				name = &static_cast<BuildingClass const *>(over)->Class->CursorSpy;
			}
			break;
		default:
			break;
	}
	if (name == NULL || name->empty()) {
		return(stock);
	}
	MouseType const named = MouseClass::Find_Cursor(name->c_str());
	return((int)named >= 0 ? named : stock);
}


/// <summary>
/// The attack cursor a weapon names with Cursor.Attack, for a target in range, or Cursor.AttackOutOfRange, for one the
/// weapon cannot reach yet (Ares). The weapon is the one the first selected object would fire at the target, and the
/// out-of-range cursor is used only when a single object is selected.
/// </summary>
/// <returns>Returns with the cursor the weapon names, or the stock one when it names none that exists.</returns>
static MouseType Weapon_Cursor(MouseType stock, bool in_range, AbstractClass * target)
{
	if (CurrentObject.Count() == 0 || CurrentObject[0] == NULL || !CurrentObject[0]->Is_Techno() || target == NULL) {
		return(stock);
	}
	if (!in_range && CurrentObject.Count() != 1) {
		return(stock);
	}
	TechnoClass const * selected = static_cast<TechnoClass const *>(CurrentObject[0]);
	WeaponDataStruct const * data = selected->Get_Class_Weapon_Data(selected->What_Weapon_Should_I_Use(target));
	if (data == NULL || data->Weapon == NULL) {
		return(stock);
	}
	std::string const & name = in_range ? data->Weapon->CursorAttack : data->Weapon->CursorAttackOutOfRange;
	if (name.empty()) {
		return(stock);
	}
	MouseType const named = MouseClass::Find_Cursor(name.c_str());
	return((int)named >= 0 ? named : stock);
}


/// <summary>
/// The cursor for a super weapon targeting action. While a weapon is being aimed, its Cursor and
/// NoCursor keys decide; otherwise the stock cursor for the action stands.
/// </summary>
static MouseType Super_Weapon_Mouse(ActionType action)
{
	MouseType const stock = Stock_Super_Weapon_Mouse(action);
	if (Map.IsTargettingMode != SUPER_NONE && (unsigned)Map.IsTargettingMode < (unsigned)SuperWeaponTypes.Count()) {
		return(SuperWeaponTypes[Map.IsTargettingMode]->Mouse_For(action, stock));
	}
	return(stock);
}


/*
 * Whether the action is one of the waypoint actions that show MOUSE_DISALLOWED, over shadowed
 * terrain or in view.
 */
static bool Is_Disallowed_Waypoint_Action(ActionType action)
{
	switch (action) {
		case ACTION_TOTE:
		case ACTION_HEAL:
		case ACTION_TOGGLE_POWER:
		case ACTION_NO_TOGGLE_POWER:
		case ACTION_PLACE_WAYPOINT:
		case ACTION_NO_PLACE_WAYPOINT:
		case ACTION_ENTER_WAYPOINT_MODE:
		case ACTION_FOLLOW_WAYPOINT:
		case ACTION_SELECT_WAYPOINT:
		case ACTION_LOOP_WAYPOINT_PATH:
		case ACTION_ATTACK_WAYPOINT:
		case ACTION_ENTER_WAYPOINT:
		case ACTION_PATROL_WAYPOINT:
			return(true);

		default:
			return(false);
	}
}


/*
 * The cursor for an action over a visible cell.
 */
static MouseType Visible_Cursor_For_Action(ActionType action, AbstractClass * target, ObjectClass const * object)
{
	// Under Ares rules healing allied infantry shows the InfantryHeal cursor, where Yuri's Revenge shows the disallowed one.
	if (action == ACTION_HEAL && Are_Ares_Rules()) {
		return(MouseClass::Infantry_Heal_Cursor());
	}
	// The original game cannot switch a structure's power by hand, so its table has only the disallowed cursor here (Ares names both).
	if (action == ACTION_TOGGLE_POWER) {
		return(MouseClass::Rules_Cursor("TogglePower", MOUSE_POWER));
	}
	if (action == ACTION_NO_TOGGLE_POWER) {
		return(MouseClass::Rules_Cursor("NoTogglePower", MOUSE_DISALLOWED));
	}
	if (action == ACTION_TOTE && Are_Ares_Rules()) {
		return(MouseClass::Rules_Cursor("Tote", MOUSE_CURSOR_36));
	}
	if (Is_Disallowed_Waypoint_Action(action)) {
		return(MOUSE_DISALLOWED);
	}

	switch (action) {
		case ACTION_MOVE:
		case ACTION_RALLY_TO_POINT:
			return(Type_Cursor(MOUSE_CAN_MOVE, action, object));

		case ACTION_NOMOVE:
			return(Type_Cursor(MOUSE_NO_MOVE, action, object));

		case ACTION_CAPTURE:
			// Only a vehicle thief or a driver captures a vehicle.
			if (object != NULL && object->RTTI == RTTI_UNIT) {
				return(MouseClass::Rules_Cursor("TakeVehicle", MOUSE_ENTER));
			}
			return(Type_Cursor(MOUSE_ENTER, action, object));

		case ACTION_ENTER:
		case ACTION_ENTER_TUNNEL:
			return(Type_Cursor(MOUSE_ENTER, action, object));

		case ACTION_SELF:
			return(Type_Cursor(MOUSE_DEPLOY, action, object));

		case ACTION_ATTACK:
			if (target != NULL && CurrentObject.Count() == 1 && CurrentObject[0]->Is_Techno() && ((TechnoClass *)CurrentObject[0])->In_Range(target, 0)) {
				return(Weapon_Cursor(MOUSE_STAY_ATTACK, true, target));
			}
			return(Weapon_Cursor(MOUSE_CAN_ATTACK, false, target));

		case ACTION_HARVEST:
			return(MOUSE_CAN_ATTACK);

		case ACTION_TOGGLE_SELECT:
		case ACTION_SELECT:
			return(MOUSE_CAN_SELECT);

		case ACTION_REPAIR:
			return(MOUSE_REPAIR);

		case ACTION_SELL:
			return(MOUSE_SELL_BACK);

		case ACTION_SELL_UNIT:
			return(MOUSE_SELL_UNIT);

		case ACTION_NO_SELL:
			return(MOUSE_NO_SELL_BACK);

		case ACTION_NO_REPAIR:
		case ACTION_NO_GREPAIR:
			return(MOUSE_NO_REPAIR);

		case ACTION_SABOTAGE:
		case ACTION_DEMOLISH:
			return(MOUSE_DEMOLITIONS);

		case ACTION_AIR_STRIKE:
			return(MOUSE_AIR_STRIKE);

		case ACTION_IVAN_BOMB:
			return(MOUSE_IVAN_BOMB);

		case ACTION_NO_IVAN_BOMB:
			return(MOUSE_NO_MOVE);

		case ACTION_DISARM_BOMB:
			return(MOUSE_DISARM);

		case ACTION_DETONATE:
			return(MOUSE_DEMOLITIONS);

		case ACTION_NUKE_BOMB:
			return(MOUSE_NUCLEAR_BOMB);

		case ACTION_GUARD_AREA:
			return(MOUSE_AREA_GUARD);

		case ACTION_DAMAGE:
			// An engineer over a structure above EngineerCaptureLevel. Yuri's Revenge leaves the pointer as it was, which its own
			// rules never show; Ares gives the EngineerDamage cursor, by default Detonate.
			return(MouseClass::Rules_Cursor("EngineerDamage", MOUSE_DETONATE));

		case ACTION_GREPAIR:
			if (object != NULL && object->RTTI != RTTI_BUILDING) {
				return(MouseClass::Rules_Cursor("UnitRepair", MOUSE_GREPAIR));
			}
			return(MOUSE_GREPAIR);

		case ACTION_NO_DEPLOY:
			return(Type_Cursor(MOUSE_NO_DEPLOY, action, object));

		case ACTION_NO_ENTER:
			return(Type_Cursor(MOUSE_NO_ENTER, action, object));

		default:
			return(Super_Weapon_Mouse(action));
	}
}


/*
 * The cursor for an action over shadowed terrain. Most actions show the plain or a restricted
 * cursor, so the terrain stays a mystery.
 */
static MouseType Shadowed_Cursor_For_Action(ActionType action)
{
	if (Is_Disallowed_Waypoint_Action(action)) {
		return(MOUSE_DISALLOWED);
	}

	switch (action) {
		case ACTION_MOVE:
		case ACTION_ATTACK:
			return(MOUSE_CAN_MOVE);

		case ACTION_NOMOVE:
			if (CurrentObject.Count() && CurrentObject[0]->Is_Techno() && ((TechnoClass *)CurrentObject[0])->TClass->IsMoveToShroud) {
				return(MOUSE_CAN_MOVE);
			}
			return(MOUSE_NO_MOVE);

		case ACTION_NO_SELL:
		case ACTION_SELL:
		case ACTION_SELL_UNIT:
			return(MOUSE_NO_SELL_BACK);

		case ACTION_NO_GREPAIR:
		case ACTION_NO_REPAIR:
		case ACTION_REPAIR:
			return(MOUSE_NO_REPAIR);

		case ACTION_NUKE_BOMB:
			return(MOUSE_NUCLEAR_BOMB);

		case ACTION_GUARD_AREA:
			return(MOUSE_AREA_GUARD);

		case ACTION_NO_DEPLOY:
			return(MOUSE_NO_DEPLOY);

		case ACTION_NO_ENTER:
		case ACTION_NO_ENTER_TUNNEL:
			return(MOUSE_NO_ENTER);

		default:
			return(Super_Weapon_Mouse(action));
	}
}


/***********************************************************************************************
 * DisplayClass::Mouse_Left_Up -- Handles the left mouse "cruising" over the map.              *
 *                                                                                             *
 *    This routine is called continuously while the mouse is over the tactical map but there   *
 *    are no mouse buttons pressed. Typically, this adjusts the mouse shape and the pop-up     *
 *    help text.                                                                               *
 *                                                                                             *
 * INPUT:   shadow   -- Is the mouse hovering over shadowed terrain?                           *
 *                                                                                             *
 *          object   -- Pointer to the object that the mouse is currently over (may be NULL).  *
 *                                                                                             *
 *          action   -- This is the action that the currently selected object (if any) will    *
 *                      perform if the left mouse button were clicked at this location.        *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   02/24/1995 JLB : Created.                                                                 *
 *   07/05/1995 JLB : Removed pop up help text for shadow and terrain after #3.                *
 *=============================================================================================*/
void DisplayClass::Mouse_Left_Up(Cell const & cell, bool shadow, ObjectClass * object, ActionType action, bool wsmall)
{
	IsTentative = false;

	AbstractClass * target = NULL;
	if (object != NULL) {
		target = object;
	} else {
		if (cell != CELL_NONE) {
			target = &Map[cell];
		}
	}

	if (IsWaypointMode && DraggedWaypoint != NULL) {
		if (PlayerPtr->Waypoint_At(cell) == NULL && Map.In_Local_Radar(cell)) {
			DraggedWaypoint->Location = cell.As_Coord();
			DraggedWaypoint->Location.Z = Map.Get_Height_GL(DraggedWaypoint->Location) + (Map[cell].IsUnderBridge ? BRIDGE_LEPTON_HEIGHT : 0);
		}
	}

	ActionType waypoint_action = Action_To_Waypoint_Action(action, cell);

	if (WaypointColor == RGBClass(0, 0, 0)) {
		unsigned short color = ((unsigned short *)MouseDrawer->Get_Translate_Table())[1];
		WaypointColor = RGBClass((color >> DSurface::RedRight) << DSurface::RedLeft,
								(color >> DSurface::GreenRight) << DSurface::GreenLeft,
								(color >> DSurface::BlueRight) << DSurface::BlueLeft
								);
	}

	switch (waypoint_action) {
		case ACTION_PLACE_WAYPOINT:
		case ACTION_NO_PLACE_WAYPOINT:
		case ACTION_LOOP_WAYPOINT_PATH:
			Update_Waypoint_Color(PlayerPtr->SelectedPath);
			break;

		case ACTION_ENTER_WAYPOINT_MODE:
		case ACTION_FOLLOW_WAYPOINT:
		case ACTION_SELECT_WAYPOINT:
		case ACTION_ATTACK_WAYPOINT:
		case ACTION_ENTER_WAYPOINT:
		case ACTION_PATROL_WAYPOINT: {
			PathType path = PATH_NONE;
			char waypt_id;
			WaypointClass * waypt = PlayerPtr->Waypoint_At(cell);
			PlayerPtr->Fetch_Waypoint_Data(waypt, path, waypt_id);
			if (!IsWaypointMode) {
				PlayerPtr->SelectedPath = path;
			}
			Update_Waypoint_Color(path);
			break;
		}

		default: {
			unsigned short * table = (unsigned short *)MouseDrawer->Get_Translate_Table();
			table[1] = DSurface::Build_Hicolor_Pixel(WaypointColor.Get_Red(), WaypointColor.Get_Green(), WaypointColor.Get_Blue());
			Update_Waypoint_Color(-1);
			if (!IsWaypointMode) {
				PlayerPtr->SelectedPath = PATH_NONE;
			}
			break;
		}
	}

	/*
	**	Pick the cursor for the action, as Yuri's Revenge does (DisplayClass::ConvertAction,
	**	0x4AAE90). Under the shroud, most actions show the plain cursor and an attack shows
	**	the move cursor, to keep the shrouded ground a mystery.
	*/
	// An attack-move under the mouse shows MOUSE_CAN_ATTACK_2 over ground and over an object, shrouded or not. gamemd's ConvertAction
	// (0x4AAE90) maps a move or an attack to 0x3E or 0x3F while FUN_00731BF0 holds (the arm, or Ctrl with Shift), and both show cursor 71.
	if ((waypoint_action == ACTION_MOVE || waypoint_action == ACTION_ATTACK) && Attack_Move_Pending()) {
		Set_Default_Mouse(MOUSE_CAN_ATTACK_2, wsmall);
	} else if (shadow) {
		Set_Default_Mouse(Shadowed_Cursor_For_Action(waypoint_action), wsmall);
	} else {

		/*
		**	Change the mouse shape according to the default action that will occur
		**	if the mouse button were clicked at this location.
		*/
		Set_Default_Mouse(Visible_Cursor_For_Action(waypoint_action, target, object), wsmall);
	}
}


void Bandbox_Selection_Callback(ObjectClass *object);

/// <summary>
/// Tells whether an object at a view point lies under a part of the HUD that takes clicks.
/// A rubber band passes over such an object without selecting it, and catches one that shows through the
/// modern build panel's empty slots and background.
/// </summary>
/// <param name="view_point">The point in view coordinates.</param>
/// <returns>bool; Does the HUD hide the point? Always false while the classic sidebar stands beside the view.</returns>
static bool Under_Opaque_Panel(Point2D const & view_point)
{
	return(Map_Under_Hud() && !Point_Over_Map(View_To_Screen_Point(view_point)));
}

/***********************************************************************************************
 * DisplayClass::Mouse_Left_Release -- Handles the left mouse button release.                  *
 *                                                                                             *
 *    This routine is called when the left mouse button is released over the tactical map.     *
 *    The release event is the workhorse of the game. Most actions occur at the moment of      *
 *    mouse release.                                                                           *
 *                                                                                             *
 * INPUT:   cell     -- The cell that the mouse is over.                                       *
 *                                                                                             *
 *          x,y      -- The mouse pixel coordinate.                                            *
 *                                                                                             *
 *          object   -- Pointer to the object that the mouse is over.                          *
 *                                                                                             *
 *          action   -- The action that the currently selected object (if any) will            *
 *                      perform.                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   02/24/1995 JLB : Created.                                                                 *
 *   03/27/1995 JLB : Handles sell and repair actions.                                         *
 *=============================================================================================*/
void DisplayClass::Mouse_Left_Release(Coord const & coord, Cell const & cell, ObjectClass * object, ActionType action, bool wsmall)
{
	// The release that uses an armed attack-move, or is made while the attack-move key is held, makes its ground orders
	// attack-moves. The arm ends with the release; a held key lasts until it is let go.
	struct AttackMoveScope
	{
		AttackMoveScope(void)
		{
			AttackMoveOrdering = AttackMoveArmed || Attack_Move_Key_Held();
			AttackMoveArmed = false;
		}

		~AttackMoveScope(void)
		{
			AttackMoveOrdering = false;
		}
	} attack_move_scope;

	// The debug console's spawner takes the click while it has a type to place.
	if (Debug_Spawn_Armed() >= 0 && Debug_Spawn_Click(cell.X, cell.Y)) {
		IsTentative = false;
		return;
	}

	// A replay is watched, not played: a click selects and inspects, and places, sells, repairs and targets nothing.
	if (Replay_Is_Playing()) {
		if (PendingObjectPtr || IsPlaceBeaconMode) {
			IsTentative = false;
			return;
		}
		if (action != ACTION_SELECT && action != ACTION_TOGGLE_SELECT && action != ACTION_NONE) {
			action = ACTION_NONE;
		}
	}

	if (object != NULL && ScenarioActive && GameActive && !Debug_Map && object->Visual_Character() == VISUAL_HIDDEN) {
		object = NULL;
	}

	if (PendingObjectPtr) {

		if (PendingObject->RTTI == RTTI_BUILDINGTYPE) {
			ProximityCheck = Passes_Proximity_Check(PendingObject, PendingHouse, CursorSize, ZoneCell+ZoneOffset);
		}

		if (PendingObject->RTTI == RTTI_BUILDINGTYPE && object != NULL && object->RTTI == RTTI_BUILDING) {
			BuildingClass *building = (BuildingClass *)object;
			if (building->Can_Upgrade((const BuildingTypeClass *)PendingObject, PlayerPtr)) {
				ProximityCheck = true;
			}
		}

		/*
		**	Try to place the pending object onto the map.
		*/
		if (ProximityCheck && ShroudCheck) {
			OutList.push_back(EventClass(PlayerPtr->HeapID, EventClass::PLACE, PendingObjectPtr->RTTI, PendingObject->Fetch_Heap_ID(), cell + ZoneOffset));
			Map.Forget_Completed_Building(PendingObjectPtr);
		} else {
			Speak(VOX_DEPLOY);
		}

	} else {

		// A click in beacon placement mode places a beacon on the clicked cell and ends the mode.
		if (IsPlaceBeaconMode) {
			if (!PlayerPtr->Is_Watching() && Beacons.May_Place(PlayerPtr->HeapID)) {
				xCoord where;
				where = cell.As_Coord();
				OutList.push_back(EventClass(PlayerPtr->HeapID, EventClass::BEACON_PLACE, where));
			}
			Place_Beacon_Mode_Control(0);
			IsTentative = false;
			return;
		}

		// A click on a beacon selects it, ahead of any action the cell would give, as in Yuri's Revenge.
		if (!IsRubberBand && !IsSellMode && !IsRepairMode && !IsPowerMode && IsTargettingMode == SUPER_NONE && Beacons.Is_Available()) {
			BeaconClass * beacon = Beacons.Find_Near(cell);
			if (beacon != NULL) {
				Unselect_All();
				Beacons.Select(beacon);
				TacticalMap->IsToRedraw = true;
				IsTentative = false;
				return;
			}
		}

		bool const was_band = IsRubberBand;
		bool band_click = false;
		if (IsRubberBand) {
			TacticalMap->IsToRedraw = true;

			// Without Shift, a band that holds no object counts as a click as well, so a click made while the mouse moves
			// still gives its order (DisplayClass::LeftMouseButtonUp, 0x4ABA0B).
			if (!Keyboard->Down(KN_LSHIFT)) {
				if (TacticalMap->Rubber_Band_Catches_Any(Under_Opaque_Panel)) {
					Unselect_All();
				} else {
					band_click = true;
				}
			}

			BandCaught.clear();
			TacticalMap->Select_Rubber_Band(Bandbox_Selection_Callback, Under_Opaque_Panel);
			Select_Band_Caught();
			TechnoClass::Reset_Action_Line_Timer();

			IsRubberBand = false;
			Set_Default_Mouse(MOUSE_NORMAL, wsmall);
			IsTentative = false;
			drag_select_aborted = true;
		}

		if (!was_band || band_click) {

			/*
			**	Toggle the select state of the object.
			*/
			if (action == ACTION_TOGGLE_SELECT) {
				if (!object || !CurrentObject.Count() || !CurrentObject[0]->Owner_HouseClass()->Is_Player_Control()) {
					action = ACTION_SELECT;
				} else {
					bool const select = !object->IsSelected;
					if (Type_Select_Click(object, select)) {
						// The whole type changed with it.
					} else if (select) {
						object->Select();
					} else {
						object->Unselect();
					}
				}
			}

			/*
			**	Selection of other object action.
			*/
			if ((action == ACTION_SELECT && object != NULL) || (action == ACTION_NONE && object && object->Class_Of()->IsSelectable && !object->IsSelected)) {
				BuildingClass *building = (BuildingClass *)object;
				if (building->RTTI != RTTI_BUILDING || building->House->Is_Player_Control() || building->TranslucencyLevel != 15 || building->Is_Sensed_By_Player()) {
					Unselect_All();
					if (!Type_Select_Click(object, true)) {
						object->Select();
					}
					Set_Default_Mouse(MOUSE_NORMAL, wsmall);
					TechnoClass::Reset_Action_Line_Timer();
				}
			}

			/*
			**	If an action was detected as possible, then pass this action event
			**	to all selected objects.
			*/
			if (action != ACTION_NONE && action != ACTION_SELECT) {

				/*
				**	Pass the action to all the selected objects. But first, redetermine
				**	what action that object should perform. This, seemingly redundant
				**	process, is necessary since multiple objects could be selected and each
				**	might perform a different action when the click occurs.
				*/
				Active_Click(object, cell, action);
				TechnoClass::Reset_Action_Line_Timer();

				if (action == ACTION_TOGGLE_POWER) {
					if (object->RTTI == RTTI_BUILDING) {
						BuildingClass *building = ((BuildingClass *)object);
						if (building->IsOn) {
							OutList.push_back(EventClass(PlayerPtr->HeapID, EventClass::POWEROFF, TargetClass(building)));
						} else {
							OutList.push_back(EventClass(PlayerPtr->HeapID, EventClass::POWERON, TargetClass(building)));
						}
					}
				}

				if (action == ACTION_LOOP_WAYPOINT_PATH) {
					Coord coord = cell.As_Coord();
					coord.Z = (Map[cell].IsUnderBridge ? BRIDGE_LEPTON_HEIGHT : 0) + Map.Get_Height_GL(coord);
					PlayerPtr->Select_Waypoint(coord);
				}

				if (action == ACTION_DRAG_WAYPOINT) {
					if (DraggedWaypoint != NULL) {
						if (!PlayerPtr->Waypoint_At(cell) && Map.In_Local_Radar(cell)) {
							DraggedWaypoint->Location = cell;
							DraggedWaypoint->Location.Z = (Map[cell].IsUnderBridge ? BRIDGE_LEPTON_HEIGHT : 0) + Map.Get_Height_GL(DraggedWaypoint->Location);
						}
						DraggedWaypoint = NULL;
						Show_Mouse();
					}
				}

				if (action == ACTION_PLACE_WAYPOINT) {
					if (PlayerPtr->SelectedPath != PATH_NONE) {
						Coord coord = cell.As_Coord();
						coord.Z = (Map[cell].IsUnderBridge ? BRIDGE_LEPTON_HEIGHT : 0) + Map.Get_Height_GL(coord);
						PlayerPtr->Place_Waypoint(coord);
						if (!PlayerPtr->Can_Add_Waypoint_To_Path()) {
							Waypoint_Mode_Control(0, false);
						}
					}
				}

				if (action == ACTION_ENTER_WAYPOINT_MODE) {
					char dummy;
					WaypointClass * wp = PlayerPtr->Waypoint_At(cell);
					PlayerPtr->Fetch_Waypoint_Data(wp, PlayerPtr->SelectedPath, dummy);
					Waypoint_Mode_Control(1, true);
				}

				if (action == ACTION_SELECT_WAYPOINT) {
					char dummy;
					WaypointClass * wp = PlayerPtr->Waypoint_At(cell);
					PlayerPtr->Fetch_Waypoint_Data(wp, PlayerPtr->SelectedPath, dummy);
					Update_Waypoint_Color(PlayerPtr->SelectedPath);
					DraggedWaypoint = wp;
					DraggedWaypointCoord = wp->Location;
					Hide_Mouse();
				}

				if (action == ACTION_REPAIR && object->RTTI == RTTI_BUILDING) {
					OutList.push_back(EventClass(PlayerPtr->HeapID, EventClass::REPAIR, TargetClass(object)));
				}

				if (action == ACTION_SELL_UNIT && object) {
					switch ((RTTIType)object->RTTI) {
						case RTTI_AIRCRAFT:
						case RTTI_UNIT:
							OutList.push_back(EventClass(PlayerPtr->HeapID, EventClass::SELL, TargetClass(object)));
							break;

						default:
							break;
					}

				}
				if (action == ACTION_SELL) {
					if (object) {
						OutList.push_back(EventClass(PlayerPtr->HeapID, EventClass::SELL, TargetClass(object)));
					} else {
						OutList.push_back(EventClass(PlayerPtr->HeapID, EventClass::SELLCELL, cell));
					}
				}

				// The weapon being aimed fires when its own action is clicked; two weapons that share an action no longer fire the earlier one.
				SuperWeaponTypeClass * stype = NULL;
				if (IsTargettingMode != SUPER_NONE && (unsigned)IsTargettingMode < (unsigned)SuperWeaponTypes.Count() && SuperWeaponTypes[IsTargettingMode]->Action == action) {
					stype = SuperWeaponTypes[IsTargettingMode];
				} else if (action != ACTION_CUSTOM) {
					stype = SuperWeaponTypeClass::From_Action(action);
				}
				if (stype != NULL) {
					OutList.push_back(EventClass(PlayerPtr->HeapID, EventClass::SPECIAL_PLACE, stype->HeapID, cell));
				}
			}

			IsTentative = false;
		}
	}
}


/// <summary>
/// Selects an object that the rubber band has caught.
/// This routine is handed to the tactical map's rubber band scan so that it is called for
/// every object inside the band. Only the player's own selectable objects are taken, and
/// buildings are passed over unless they are of the sort that can undeploy into a unit. An object that
/// cannot take orders now is passed over too, as gamemd's rubber band callback (0x4AC2B0) refuses it.
/// The objects are only collected here; Select_Band_Caught selects them once the whole band is known.
/// For a watcher the band takes the units of every player that the view shows.
/// </summary>
/// <param name="object">The object that the rubber band has caught.</param>
void Bandbox_Selection_Callback(ObjectClass *object)
{
	HouseClass *house = object->Owner_HouseClass();
	BuildingClass *bptr = object->RTTI == RTTI_BUILDING ? (BuildingClass *)object : NULL;

	if (Is_Watching_Match()) {
		if (object->Is_Techno() && bptr == NULL && !object->IsInLimbo && object->Class_Of()->IsSelectable && static_cast<TechnoClass *>(object)->Is_Decoration_Visible()) {
			BandCaught.push_back(object);
		}
		return;
	}

	if (house != NULL && house->Is_Player_Control() && !Is_Passed_Over(object)) {
		if (object->Class_Of()->IsSelectable) {
			bool selectable = false;
			if (bptr != NULL) {
				if ((bptr->Class->UndeploysInto != NULL && !bptr->Class->IsConstructionYard && !bptr->Class->IsMobileWar) || bptr->Class->IsSelectableCombatant) {
					selectable = true;
				}
			} else {
				selectable = true;
			}
			if (selectable) {
				if (!object->IsInLimbo) {
					BandCaught.push_back(object);
				}
			}
		}
	}
}


/// <summary>
/// Selects the objects the rubber band caught.
/// Unarmed objects such as ore miners and engineers are left out when the band also caught a
/// combat unit and CombatSelectionFirst is on. Gamemd selects every object the band catches.
/// </summary>
static void Select_Band_Caught(void)
{
	std::vector<bool> const kept = Combat_Selection_Kept(BandCaught);
	for (size_t index = 0; index < BandCaught.size(); index++) {
		if (kept[index] && BandCaught[index]->Select()) {
			AllowVoice = false;
		}
	}
	BandCaught.clear();
	AllowVoice = true;
}


/***********************************************************************************************
 * DisplayClass::Mouse_Left_Press -- Handles the left mouse button press.                      *
 *                                                                                             *
 *    Handle the left mouse button press while over the tactical map. If it isn't is           *
 *    repair or sell mode, then a tentative transition to rubber band mode is flagged. If the  *
 *    mouse moves a sufficient distance from this recorded position, then rubber band mode     *
 *    is officially started.                                                                   *
 *                                                                                             *
 * INPUT:   x,y   -- The mouse coordinates at the time of the press.                           *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   02/24/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
void DisplayClass::Mouse_Left_Press(Point2D const & point)
{
	if (!IsRepairMode && !IsPowerMode && !IsSellMode && IsTargettingMode == SUPER_NONE && !PendingObject && !IsPlaceBeaconMode && Debug_Spawn_Armed() < 0) {
		IsTentative = true;
		BandX = point.X;
		BandY = point.Y;
		NewX = point.X;
		NewY = point.Y;
	}
}


/// <summary>
/// Clamps a value so that it lies within the specified range.
/// </summary>
/// <param name="original">The value that is to be clamped.</param>
/// <param name="minval">The lowest value that is allowed.</param>
/// <param name="maxval">One past the highest value that is allowed.</param>
/// <returns>Returns with the value forced into the range.</returns>
template<class T> inline
T Bound2(T original, T minval, T maxval)
{
	T ret = original;
	if (ret < minval) ret = minval;
	if (ret >= maxval) ret = maxval-1;
	return(ret);
};

/***********************************************************************************************
 * DisplayClass::Mouse_Left_Held -- Handles the left button held down.                         *
 *                                                                                             *
 *    This routine is called continuously while the left mouse button is held down over        *
 *    the tactical map. This handles the rubber band mode detection and dragging.              *
 *                                                                                             *
 * INPUT:   x,y   -- The mouse coordinate.                                                     *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   02/24/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
void DisplayClass::Mouse_Left_Held(Point2D const & point)
{
	if (IsRubberBand && !IsWaypointMode) {
		Rect rect = TacticalRect;
		Point2D npoint = point;

		int x = Bound2(npoint.X, 0, rect.Width);
		int y = Bound2(npoint.Y, 0, rect.Height);
		npoint.X = x;
		npoint.Y = y;
		if (npoint != (Point2D &)NewX) {
			TacticalMap->IsToRedraw = true;
			TacticalMap->Modify_Rubber_Band(npoint);
		}
	} else {

		/*
		**	If the mouse is still held down while a tentative extended select is possible, then
		**	check to see if the mouse has moved a sufficient distance in order to activate
		**	extended select mode.
		*/
		if (IsTentative) {

			// The system drag distance follows the display scale and accessibility settings.
			Point2D travel = point - (Point2D &)BandX;
			if (abs(travel.X) > GetSystemMetrics(SM_CXDRAG) || abs(travel.Y) > GetSystemMetrics(SM_CYDRAG)) {
				IsRubberBand = true;
				IsTentative = false;
				if (!IsWaypointMode) {
					TacticalMap->IsToRedraw = true;
					TacticalMap->Start_Rubber_Band((Point2D &)BandX);
					Map.Override_Mouse_Shape(MOUSE_NORMAL);
				}
			}
		}
	}
}


/***********************************************************************************************
 * DisplayClass::Compute_Start_Pos -- Computes player's start pos from unit coords.            *
 *                                                                                             *
 * Use this function in multiplayer games, to compute the scenario starting Tactical Pos.      *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   02/28/1995 JLB : Commented.                                                               *
 *   06/26/1995 JLB : Fixed building loop.                                                     *
 *   10/20/1996 JLB : Doesn't wrap.                                                            *
 *=============================================================================================*/
void DisplayClass::Compute_Start_Pos(void)
{
	/*
	**	Find the summation cell-x & cell-y for all the player's units, infantry,
	**	and buildings.  Buildings are weighted so that they count 16 times more
	**	than units or infantry.
	*/
	Coord coord(0,0,0);
	int num = 0;
	for (int i = 0; i < Technos.Count(); i++) {
		TechnoClass * tech = Technos[i];
		if (!tech->IsInLimbo && tech->IsOwnedByPlayer && !tech->TClass->TechnoKeys->IsIgnoredForBaseCenter) {
			coord += tech->PositionCoord;
			num++;
		}
	}

	coord.Z = 0;

	/*
	**	Divide each coord by 'num' to compute the average value
	*/
	if (num != 0) {
		coord /= num;
	} else if (PlayerPtr->IsObserver) {
		coord = PlayerPtr->Center;
		coord.Z = 0;
	}

	/*
	**	Tactical position is based on the cell of the upper left corner. Make adjustments
	**	and bound the calculated location to the map dimensions.
	*/
	Scen->Views[0] = Scen->Views[1] = Scen->Views[2] = Scen->Views[3] = Cell(coord);
	Scen->AltHome = Scen->Home;

	if (TacticalMap != NULL) {
		TacticalMap->Set_Tactical_Position(coord);
	}
}


/***********************************************************************************************
 * DisplayClass::Sell_Mode_Control -- Controls the sell mode.                                  *
 *                                                                                             *
 *    This routine will control the sell mode for the player.                                  *
 *                                                                                             *
 * INPUT:   control  -- The mode to set the sell state to.                                     *
 *                      0  = Turn sell mode off.                                               *
 *                      1  = Turn sell mode on.                                                *
 *                      -1 = Toggle sell mode.                                                 *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/08/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
void DisplayClass::Sell_Mode_Control(int control)
{
	bool mode = IsSellMode;
	switch (control) {
		case 0:
			mode = false;
			break;

		case -1:
			mode = (IsSellMode == false);
			break;

		case 1:
			mode = true;
			break;
	}

	if (mode != IsSellMode && !PendingObject) {
		Set_Default_Mouse(MOUSE_NORMAL, false);
		IsRepairMode = false;
		IsPowerMode = false;
		// A waypoint picked up is put back and the pointer shown again.
		Waypoint_Mode_Control(0);
		IsPlaceBeaconMode = false;
		if (mode && PlayerPtr->CurBuildings > 0) {
			IsSellMode = true;
			Unselect_All();
		} else {
			IsSellMode = false;
			Revert_Mouse_Shape();
		}
	}
}


/// <summary>
/// Controls the waypoint mode.
/// This routine will control the waypoint editing mode for the player. Turning the mode on
/// cancels the other special modes and starts a fresh path; turning it off puts any
/// waypoint that was being dragged back where it came from.
/// </summary>
/// <param name="control">The mode to set the waypoint state to. Zero turns waypoint mode
/// off, one turns it on, and -1 toggles it.</param>
/// <param name="edit_selected_path">Should the path already selected be edited rather than a new one
/// started?</param>
void DisplayClass::Waypoint_Mode_Control(int control, bool edit_selected_path)
{
	bool mode = IsWaypointMode;
	switch (control) {
		case 0:
			mode = false;
			break;

		case -1:
			mode = (mode == false);
			break;

		case 1:
			mode = true;
			break;
	}

	if (mode != IsWaypointMode && !PendingObject) {
		IsRepairMode = false;
		IsSellMode = false;
		IsPowerMode = false;
		IsPlaceBeaconMode = false;
		PathType path = PlayerPtr->New_Waypoint_Path();
		if (mode) {
			if (path == PATH_NONE && (!edit_selected_path || PlayerPtr->SelectedPath == PATH_NONE)) {
				IsWaypointMode = false;
				Revert_Mouse_Shape();
				DraggedWaypoint = NULL;
			} else {
				IsWaypointMode = true;
				if (!edit_selected_path) {
					PlayerPtr->SelectedPath = path;
				}
				Unselect_All();
			}
		} else {
			IsWaypointMode = false;
			Revert_Mouse_Shape();
			WaypointClass *wptr = DraggedWaypoint;
			if (wptr != NULL) {
				DraggedWaypoint->Location = DraggedWaypointCoord;
				DraggedWaypoint = NULL;
				MouseCursor->Show_Mouse();
			}
		}
	}
}


namespace {
	// The enter and exit hints each show once per scenario, as gamemd's DAT_00ac4bf8 and DAT_00ac4bfc slots do.
	bool Planning_Enter_Hint_Shown = false;
	bool Planning_Exit_Hint_Shown = false;

	// The loop hint shows once per scenario, as gamemd's DAT_00ac4c00 count allows.
	bool Planning_Loop_Hint_Shown = false;

	// A left press that the planning code took, and the node it was on when the selection can loop back to it.
	bool Planning_Press_Taken = false;
	PlanningNodeHit Planning_Press_Node;
}


/*
 * The state that a mode control call selects: 0 turns the mode off, 1 turns it on and -1 toggles it.
 * Any other control keeps the current state.
 */
static bool Resolve_Mode(int control, bool current)
{
	switch (control) {
		case 0:
			return(false);

		case -1:
			return(current == false);

		case 1:
			return(true);

		default:
			return(current);
	}
}


/// <summary>
/// Turns planning mode on or off.
/// Turning it on cancels the repair, sell, power and waypoint modes and keeps the selection.
/// Turning it off queues the commit that starts every unit's planned orders.
/// Each change plays its sound and shows its message, as PlanningNodeClass::EnterPlanningMode
/// and ExitPlanningMode do (0x6379C0 and 0x637A10).
/// </summary>
/// <param name="control">The mode to set. Zero turns planning mode off, one turns it on, and -1 toggles it.</param>
/// <param name="hold_key">The virtual key that started the mode, or -1 when a button started it.</param>
/// <remarks>Turning the mode on has no effect while a placement is pending or for a watching house
/// (see HouseClass::Is_Watching).</remarks>
void DisplayClass::Planning_Mode_Control(int control, int hold_key)
{
	bool const mode = Resolve_Mode(control, IsPlanningMode);
	if (mode == IsPlanningMode) {
		return;
	}

	if (!mode) {
		IsPlanningMode = false;
		PlanningHoldKey = -1;
		Planning_Press_Node = PlanningNodeHit();
		OutList.push_back(EventClass(PlayerPtr->HeapID, EventClass::PLAN_COMMIT));
		Revert_Mouse_Shape();
		Sound_Effect(Rule->EndPlanningModeSound);
		if (!PlayerPtr->IsObserver && !Planning_Exit_Hint_Shown) {
			Planning_Exit_Hint_Shown = true;
			Planning_Message(PLANNING_MSG_INTRO_EXIT);
		}
		return;
	}

	if (PendingObject || PlayerPtr->Is_Watching()) {
		return;
	}
	Cancel_Other_Modes();
	IsPlanningMode = true;
	PlanningHoldKey = hold_key;
	Revert_Mouse_Shape();
	Sound_Effect(Rule->StartPlanningModeSound);
	if (!Planning_Enter_Hint_Shown) {
		Planning_Enter_Hint_Shown = true;
		Planning_Message(PLANNING_MSG_INTRO_KEY);
	}
}


/// <summary>
/// Forgets the planning hints that have shown, so the next scenario shows them again.
/// </summary>
void DisplayClass::Reset_Planning_Hints(void)
{
	Planning_Enter_Hint_Shown = false;
	Planning_Exit_Hint_Shown = false;
	Planning_Loop_Hint_Shown = false;
}


/// <summary>
/// Ends planning mode once the key that started it is released.
/// </summary>
void DisplayClass::Planning_Hold_Check(void)
{
	if (IsPlanningMode && PlanningHoldKey >= 0 && !Keyboard->Down(KeyNumType(PlanningHoldKey))) {
		Planning_Mode_Control(0, -1);
	}
}


/// <summary>
/// Turns planning mode off at once, without queuing the commit that starts the plans.
/// </summary>
/// <remarks>Use it only where the plans are gone with the game state, such as a loaded save.</remarks>
void DisplayClass::Reset_Planning_Mode(void)
{
	IsPlanningMode = false;
	PlanningHoldKey = -1;
	Planning_Press_Taken = false;
	Planning_Press_Node = PlanningNodeHit();
}


/// <summary>
/// Takes a left press on the map in planning mode when it lands on a node of the local player's planned orders
/// and a selected unit has a plan (PlanningNodeClass press handler, 0x63A5A0).
/// </summary>
/// <param name="point">The press position in tactical view pixels.</param>
/// <returns>bool; True when the press was taken, so it starts no click or band. A node the selection can loop back
/// to waits for the release; any other node is refused with a message and the scold sound.</returns>
bool DisplayClass::Planning_Node_Press(Point2D const & point)
{
	Planning_Press_Taken = false;
	Planning_Press_Node = PlanningNodeHit();
	if (!IsPlanningMode || Replay_Is_Playing()) {
		return(false);
	}

	PlanningNodeHit const hit = Planning_Node_At(point);
	PlanningLoopCheck const check = Planning_Loop_Check(hit);
	if (check == PlanningLoopCheck::NO_PLAN) {
		return(false);
	}
	Planning_Press_Taken = true;
	if (check == PlanningLoopCheck::REFUSED) {
		Planning_Refusal(PLANNING_MSG_INVALID_NODE);
	} else {
		Planning_Press_Node = hit;
	}
	return(true);
}


/// <summary>
/// Finishes a left press that Planning_Node_Press took (PlanningNodeClass release handler, 0x63A8E0).
/// </summary>
/// <param name="point">The release position in tactical view pixels.</param>
/// <returns>bool; True when the press was taken, so the release gives no other order. When it is over the pressed
/// node and the selection can still loop back to it, the selection's plans close into loops there.</returns>
bool DisplayClass::Planning_Node_Release(Point2D const & point)
{
	if (!Planning_Press_Taken) {
		return(false);
	}
	Planning_Press_Taken = false;
	PlanningNodeHit const pressed = Planning_Press_Node;
	Planning_Press_Node = PlanningNodeHit();

	if (IsPlanningMode && pressed.Unit != NULL) {
		PlanningNodeHit const hit = Planning_Node_At(point);
		if (hit == pressed && Planning_Loop_Check(hit) == PlanningLoopCheck::OPEN) {
			Planning_Queue_Loop(hit);
			if (!Planning_Loop_Hint_Shown) {
				Planning_Loop_Hint_Shown = true;
				Planning_Message(PLANNING_MSG_LOOP_HELP);
			}
		}
	}
	return(true);
}


/// <summary>
/// Shows the plain pointer in planning mode over a node the selection can loop back to, and while a press on such
/// a node is held (PlanningNodeClass cursor check, 0x63AB60).
/// </summary>
/// <param name="point">The pointer position in tactical view pixels.</param>
/// <returns>bool; True when the pointer was set, so the hover sets no action cursor.</returns>
bool DisplayClass::Planning_Node_Hover(Point2D const & point)
{
	if (!IsPlanningMode) {
		return(false);
	}
	if (Planning_Press_Node.Unit == NULL && Planning_Loop_Check(Planning_Node_At(point)) != PlanningLoopCheck::OPEN) {
		return(false);
	}
	Set_Default_Mouse(MOUSE_NORMAL, false);
	return(true);
}


/// <summary>
/// Turns beacon placement mode on or off.
/// Turning it on cancels the repair, sell, power and waypoint modes and clears the selection.
/// It does nothing where beacons are not available, while a placement is pending, when no
/// slot is free or can be made free, or for a watching house (see HouseClass::Is_Watching).
/// </summary>
/// <param name="control">The mode to set. Zero turns the mode off, one turns it on, and -1 toggles it.</param>
void DisplayClass::Place_Beacon_Mode_Control(int control)
{
	bool const mode = Resolve_Mode(control, IsPlaceBeaconMode);
	if (mode == IsPlaceBeaconMode) {
		return;
	}

	if (!mode) {
		IsPlaceBeaconMode = false;
		Revert_Mouse_Shape();
		return;
	}

	if (PendingObject || !Beacons.Is_Available() || PlayerPtr->Is_Watching() || !Beacons.May_Place(PlayerPtr->HeapID)) {
		return;
	}
	if (!Beacons.Has_Free_Slot(PlayerPtr->HeapID)) {
		OutList.push_back(EventClass(PlayerPtr->HeapID, EventClass::BEACON_DELETE, int(Beacons.Earliest(PlayerPtr->HeapID)->Slot)));
	}
	Cancel_Other_Modes();
	Unselect_All();
	IsPlaceBeaconMode = true;
	Revert_Mouse_Shape();
}


// Turns off the power, waypoint, repair and sell modes, and beacon placement when with_beacon is true.
void DisplayClass::Cancel_Order_Modes(bool with_beacon)
{
	Power_Mode_Control(0);
	Waypoint_Mode_Control(0);
	Repair_Mode_Control(0);
	Sell_Mode_Control(0);
	if (with_beacon) {
		Place_Beacon_Mode_Control(0);
	}
}


// Clears the repair, sell and power flags directly and cancels waypoint mode, for a mode that is about to turn on.
void DisplayClass::Cancel_Other_Modes(void)
{
	IsRepairMode = false;
	IsSellMode = false;
	IsPowerMode = false;
	if (IsWaypointMode) {
		Waypoint_Mode_Control(0);
	}
}


/// <summary>
/// Controls the power mode.
/// This routine will control the power mode for the player. Turning the mode on cancels the
/// other special modes and unselects whatever the player had selected. The mode is refused
/// if the player has no buildings to redistribute power between.
/// </summary>
/// <param name="control">The mode to set the power state to. Zero turns power mode off, one
/// turns it on, and -1 toggles it.</param>
void DisplayClass::Power_Mode_Control(int control)
{
	bool mode = IsPowerMode;
	switch (control) {
		case 0:
			mode = false;
			break;

		case -1:
			mode = (IsPowerMode == false);
			break;

		case 1:
			mode = true;
			break;
	}

	if (mode != IsPowerMode && !PendingObject) {
		Set_Default_Mouse(MOUSE_NORMAL, false);
		IsRepairMode = false;
		IsSellMode = false;
		Waypoint_Mode_Control(0);
		IsPlaceBeaconMode = false;
		if (mode && PlayerPtr->CurBuildings > 0 && Rule->IsTogglePowerAllowed) {
			IsPowerMode = true;
			Unselect_All();
		} else {
			IsPowerMode = false;
			Revert_Mouse_Shape();
		}
	}
}


/***********************************************************************************************
 * DisplayClass::Repair_Mode_Control -- Controls the repair mode.                              *
 *                                                                                             *
 *    This routine is used to control the repair mode for the player.                          *
 *                                                                                             *
 * INPUT:   control  -- The mode to set the repair to.                                         *
 *                      0 = Turn repair off.                                                   *
 *                      1 = Turn repair on.                                                    *
 *                      -1= Toggle repair state.                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/08/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
void DisplayClass::Repair_Mode_Control(int control)
{
	bool mode = IsRepairMode;
	switch (control) {
		case 0:
			mode = false;
			break;

		case -1:
			mode = (IsRepairMode == false);
			break;

		case 1:
			mode = true;
			break;
	}

	if (mode != IsRepairMode && !PendingObject) {
		IsSellMode = false;
		IsPowerMode = false;
		Waypoint_Mode_Control(0);
		IsPlaceBeaconMode = false;
		Set_Default_Mouse(MOUSE_NORMAL, false);
		if (mode && PlayerPtr->CurBuildings > 0) {
			IsRepairMode = true;
			Unselect_All();
		} else {
			IsRepairMode = false;
			Revert_Mouse_Shape();
		}
	}
}


/***********************************************************************************************
 * DisplayClass::Closest_Free_Spot -- Finds the closest cell sub spot that is free.            *
 *                                                                                             *
 *    Use this routine to find the sub cell spot closest to the coordinate specified that is   *
 *    free from occupation. Typical use of this is for infantry destination calculation.       *
 *                                                                                             *
 * INPUT:   coord -- The coordinate to use as the starting point when finding the closest      *
 *                   free spot.                                                                *
 *                                                                                             *
 *          any   -- Ignore occupation and just return the closest sub cell spot?              *
 *                                                                                             *
 * OUTPUT:  Returns with the coordinate of the closest free (possibly) sub cell location.      *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/22/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
Coord DisplayClass::Closest_Free_Spot(Coord const & coord, bool any) const
{
	CellClass *cellptr = &Map[coord];
	return(cellptr->Closest_Free_Spot(coord, any, (cellptr->IsUnderBridge && coord.Z >= LEVEL_LEPTON_H * (cellptr->Height + BRIDGE_CELL_HEIGHT))));
}


/***********************************************************************************************
 * DisplayClass::Is_Spot_Free -- Determines if cell sub spot is free of occupation.            *
 *                                                                                             *
 *    Use this routine to determine if the coordinate (rounded to the nearest sub cell         *
 *    position) is free for placement. Typical use of this would be for infantry placement.    *
 *                                                                                             *
 * INPUT:   coord -- The coordinate to examine for "freeness". The coordinate is rounded to    *
 *          the nearest free sub cell spot.                                                    *
 *                                                                                             *
 * OUTPUT:  Is the sub spot indicated by the coordinate free from previous occupation?         *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/22/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
bool DisplayClass::Is_Spot_Free(Coord const & coord, bool bridge) const
{
	return(Map[coord].Is_Spot_Free(CellClass::Spot_Index(coord), bridge));
}


static HouseSet Regrowing_Houses(void)
{
	HouseSet houses;
	for (int index = 0; index < Houses.Count(); index++) {
		// The reveal cheat keeps the player's map uncovered, so its shroud and fog do not creep back.
		if (!Houses[index]->Sees_Whole_Map() && !Debug_Cheat_Active_For(DebugCheat::REVEAL_MAP, Houses[index])) {
			houses.Set(Houses[index]);
		}
	}
	return(houses);
}


/***********************************************************************************************
 * DisplayClass::Encroach_Shadow -- Causes the shadow to creep back by one cell.               *
 *                                                                                             *
 *    This routine will cause the shadow to creep back by one cell. Multiple calls to this     *
 *    routine will result in the shadow becoming more and more invasive until only the sight   *
 *    range of player controlled units will keep the shadow pushed back.                       *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   10/16/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
void DisplayClass::Encroach_Shadow(void)
{
	HouseSet regrow = Regrowing_Houses();
	if (!regrow.Any()) {
		return;
	}

	int x;
	int y;
	Cell cell;

	for (y = 0; y < MAP_CELL_H; y++) {
		for (x = 0; x < MAP_CELL_W; x++) {
			cell.X = x;
			cell.Y = y;
			if (!In_Radar(cell)) continue;
			Cell c;
			c.X = x;
			c.Y = y;
			CellClass * cellptr = &(*this)[c];
			cellptr->IsToShroud = cellptr->IsMapped & ~cellptr->IsVisible & regrow;
		}
	}

	/*
	**	Mark all shadow edge cells to be fully shrouded. All adjacent mapped
	**	cell should become partially shrouded.
	*/
	for (y = 0; y < MAP_CELL_H; y++) {
		for (x = 0; x < MAP_CELL_W; x++) {
			cell.X = x;
			cell.Y = y;
			if (!In_Radar(cell)) continue;

			CellClass * cellptr = &(*this)[cell];
			if (!cellptr->IsToShroud.Any()) continue;

			for (int index = 0; index < Houses.Count(); index++) {
				HouseClass * house = Houses[index];
				if (cellptr->IsToShroud[house]) {
					cellptr->IsToShroud.Clear(house);
					Shroud_Cell(cell, house);
				}
			}
		}
	}

	All_To_Look();

	Flag_To_Redraw(GS_REDRAW_TACTICAL);
}


/// <summary>
/// Lets the fog of war creep back by one cell for every house that does not see the whole
/// map. Cells that an object sharing the house's view can still see stay clear.
/// </summary>
void DisplayClass::Encroach_Fog(void)
{
	HouseSet regrow = Regrowing_Houses();
	if (!regrow.Any()) {
		return;
	}

	Reset_Iterator();
	CellClass *cellptr = Iterate();
	while (cellptr) {
		cellptr->IsToFog = cellptr->IsFogMapped & ~cellptr->IsFogVisible & regrow;
		cellptr = Iterate();
	}
	All_To_Look(false, true);
	Reset_Iterator();
	cellptr = Iterate();
	while (cellptr) {
		if (cellptr->IsToFog.Any()) {
			for (int index = 0; index < Houses.Count(); index++) {
				HouseClass * house = Houses[index];
				if (cellptr->IsToFog[house]) {
					cellptr->IsToFog.Clear(house);
					Fog_Cell(cellptr->Fetch_CellID(), house);
				}
			}
		}
		cellptr = Iterate();
	}
}


/// <summary>
/// Returns a cell to the fogged condition for a house. A neighbor whose partial fog piece
/// would have no legal artwork is fogged as well.
/// </summary>
void DisplayClass::Fog_Cell(Cell const & cell, HouseClass * house)
{
	if (!In_Radar(cell)) return;

	CellClass * cellptr = &(*this)[cell];
	bool const view = Is_View_House(house);
	bool wasuncovered = cellptr->IsFogMapped[house] || cellptr->IsFogVisible[house];

	cellptr->IsFogMapped.Clear(house);
	cellptr->IsFogVisible.Clear(house);

	if (view) {
		cellptr->FogFrame = -2;
		if (cellptr->IsMapped[house]) {
			TacticalMap->Flag_Cell(*cellptr);
		}
	}

	for (FacingType dir = FACING_FIRST; dir < FACING_COUNT; dir++) {
		Cell c = Adjacent_Cell(cell, dir);
		CellClass * cptr = &(*this)[c];
		bool uncovered = cptr->IsFogMapped[house] || cptr->IsFogVisible[house];
		if (!uncovered) continue;

		int fog = TacticalMap->Cell_Shadow(c, true, house);

		if (fog == -2) {
			Fog_Cell(c, house);
		} else if (fog >= 0) {
			bool wasvisible = cptr->IsFogVisible[house];
			cptr->IsFogMapped.Set(house);
			cptr->IsFogVisible.Clear(house);
			if (view && (wasvisible || fog != cptr->FogFrame)) {
				cptr->FogFrame = (char)fog;
				TacticalMap->Flag_Cell(*cptr);
			}
		}
	}

	if (house == PlayerPtr && wasuncovered) {
		cellptr->Fog_Cell();
	}
}


/***********************************************************************************************
 * DisplayClass::Shroud_Cell -- Returns the specified cell into the shrouded condition.        *
 *                                                                                             *
 *    This routine is called to add the shroud back to the cell specified. Typical of this     *
 *    would be when the shroud is to regenerate.                                               *
 *                                                                                             *
 * INPUT:   cell  -- The cell that the shroud is to be regenerated upon.                       *
 *                                                                                             *
 *          house -- The house the cell is shrouded for.                                       *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   Adjacent cells might be affected by this routine. The affect is determined      *
 *             according to the legality of the partial shadow artwork. In the illegal cases   *
 *             the adjacent cell might become shrouded as well.                                *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   10/17/1995 JLB : Created.                                                                 *
 *   06/17/1996 JLB : Modified to handle the new shadow pieces.                                *
 *=============================================================================================*/
void DisplayClass::Shroud_Cell(Cell const & cell, HouseClass * house)
{
	if (!In_Radar(cell)) return;

	CellClass * cellptr = &(*this)[cell];
	if (cellptr->IsMapped[house]) {
		bool const view = Is_View_House(house);

		// Flag_Cell passes over a cell the player has not mapped.
		if (view) {
			TacticalMap->Flag_Cell(*cellptr);
		}
		cellptr->IsMapped.Clear(house);
		Note_Cell_Mapping(*cellptr);
		cellptr->IsVisible.Clear(house);

		/*
		**	Check adjacent cells. There might be some weird combination of
		**	shrouded cells such that more cells must be shrouded in order for
		**	this to work.
		*/
		for (FacingType dir = FACING_FIRST; dir < FACING_COUNT; dir++) {
			Cell c = Adjacent_Cell(cell, dir);
			CellClass * cptr = &(*this)[c];

			/*
			**	If this adjacent cell must be completely shrouded as a result
			**	of the map change, yet it isn't already shrouded, then recursively
			**	shroud that cell.
			*/
			if (c != cell) {
				cptr->IsVisible.Clear(house);
				if (view) {
					TacticalMap->Flag_Cell(*cptr);
				}
			}
		}
	}
}


/***********************************************************************************************
 * DisplayClass::Read_INI -- Reads map control data from INI file.                             *
 *                                                                                             *
 *    This routine is used to read the map control data from the INI                           *
 *    file.                                                                                    *
 *                                                                                             *
 * INPUT:   buffer   -- Pointer to the loaded INI file data.                                   *
 *                                                                                             *
 * OUTPUT:  bool; Was the whole map read? False if a terrain pack was damaged.                 *
 *                                                                                             *
 * WARNINGS:   The TriggerClass INI data must have been read before calling this function.     *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/27/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
bool DisplayClass::Read_INI(CCINIClass const & ini)
{
	/*
	**	Read the map dimensions.
	*/
	char const * const name = "Map";

	Rect rect = ini.Get_Rect(name, "Size", Rect(1, 1, 50, 50));
	if (!MapParse::Size_Fits(rect.Width, rect.Height)) {
		char problem[96];
		snprintf(problem, sizeof(problem), "Size %d,%d,%d,%d does not fit the cell array", rect.X, rect.Y, rect.Width, rect.Height);
		MapParse::Begin_Line(name, "Size");
		MapParse::Report(problem);
		return(false);
	}

	Init_Cells();

	Set_Map_Dimensions(rect, true, 0, true);

	int cell_height = ini.Get_Int(name, "Level", 0);

	char fill[32];
	IsometricTileType ittype = IsometricTileTypeClass::ClearTile;
	ini.Get_String(name, "Fill", "Clear", fill, sizeof(fill));
	if (stricmp(fill, "Water") == 0) {
		ittype = IsometricTileTypeClass::WaterSet;
	}

	Reset_Iterator();
	CellClass *cptr = Iterate();
	while (cptr != NULL) {
		cptr->ITType = ittype;
		cptr->SubTile = 0;
		cptr->Height += cell_height;
		RenderScene_Terrain_Changed();
		cptr = Iterate();
	}

	/*
	**	The theater is determined at this point. There is specific data that
	**	is custom to this data. Load the custom data (as it related to terrain)
	**	at this point.
	*/
	Scen->Theater = ini.Get_TheaterType(name, "Theater", THEATER_FIRST);

	/*
	**	Now that the theater is known, init the entire map hierarchy
	*/
	Init(Scen->Theater);

	Session.Update_Progress(63);
	Call_Back();

	/*
	**	Special initializations occur when the theater is known.
	*/
	int uniqueid = Scen->UniqueID;
	TerrainTypeClass::Init(Scen->Theater);
	if (Scen->Theater != LastTheater) {
		IsometricTileTypeClass::Read_Control_File(Scen->Theater, true);
	} else {
		IsometricTileTypeClass::Clear_Use_Counts();
	}
	Scen->UniqueID = uniqueid + 10000;
	OverlayTypeClass::Init(Scen->Theater);
	UnitTypeClass::Init(Scen->Theater);
	InfantryTypeClass::Init(Scen->Theater);
	BuildingTypeClass::Init(Scen->Theater);
	BulletTypeClass::Init(Scen->Theater);
	AnimTypeClass::Init(Scen->Theater);
	AircraftTypeClass::Init(Scen->Theater);
	SmudgeTypeClass::Init(Scen->Theater);
	VeinholeMonsterClass::Init(Scen->Theater);

	// The type data above stays loaded even when the scenario is abandoned below, and the next
	// scenario decides what to reload by comparing against this.
	LastTheater = Scen->Theater;

	Session.Update_Progress(65);
	Call_Back();

	Scen->Flag_Waypoint_Cells();

	/*
	**	Set the starting position (do this after Init(), which clears the cells'
	**	IsWaypoint flags).
	*/
	if (!Scen->Is_Valid_Waypoint(Scen->Home)) {
		Scen->Set_Waypoint(Scen->Home, Cell((PlayRect.Width + PlayRect.Height) / 2, (PlayRect.Width + PlayRect.Height) / 2));
	}

	Cell homecell = Scen->Get_Waypoint_Cell(Scen->GlobalFlags[0].Value ? Scen->AltHome : Scen->Home);
	Scen->Views[0] = Scen->Views[1] = Scen->Views[2] = Scen->Views[3] = homecell;
	Coord homecoord = homecell;
	TacticalMap->Set_Tactical_Position(homecoord);

	/*
	 * Loop through all CellTags entries.
	 */
	char const * const celltags = "CellTags";
	int len = ini.Entry_Count(celltags);
	for (int index = 0; index < len; index++) {

		/*
		**	Get a cell trigger and cell assignment.
		*/
		char const * cellentry = ini.Get_Entry(celltags, index);
		TagTypeClass * tp;
		Cell cell;

		char buffer[128];
		if (ini.Get_String(celltags, cellentry, "", buffer, sizeof(buffer))) {
			tp = TagTypeClass::Find_Or_Make(buffer);
		} else {
			tp = NULL;
		}

		int val = atoi(cellentry);

		if (NewINIFormat >= 4) {
			cell = Cell(val % 1000, val / 1000);
		} else {
			cell = Cell(val % 128, val / 128);
		}

		if (tp != NULL && !(*this)[cell].Tag) {
			TagClass * tt = Find_Or_Make(tp);
			if (tt) {
				tt->Set_Position(cell);
				(*this)[cell].Attach_Tag(tt);
				TaggedCells.Add(cell);
			}
		}
	}
	Session.Update_Progress(67);
	Call_Back();

	/*
	**	Read the map template data.
	*/

	BSurface staging_buffer(640, 400, 2);

	int size = (staging_buffer.Width * staging_buffer.BBP) * staging_buffer.Height;

	char const * damaged_section = NULL;

	static char const * const ISOMAPPACK1 = "IsoMapPack";
	len = ini.Get_UUBlock(ISOMAPPACK1, staging_buffer.Lock(), size);
	if (len > 0) {
		BufferStraw bstraw(staging_buffer.Lock(), len);
		if (!Map.Read_Binary_1(bstraw)) { damaged_section = ISOMAPPACK1; }
		staging_buffer.Unlock();
	}
	staging_buffer.Unlock();

	static char const * const ISOMAPPACK2 = "IsoMapPack2";
	len = ini.Get_UUBlock(ISOMAPPACK2, staging_buffer.Lock(), size);
	if (len > 0) {
		BufferStraw bstraw(staging_buffer.Lock(), len);
		if (!Map.Read_Binary_2(bstraw)) { damaged_section = ISOMAPPACK2; }
		staging_buffer.Unlock();
	}
	staging_buffer.Unlock();

	static char const * const ISOMAPPACK3 = "IsoMapPack3";
	len = ini.Get_UUBlock(ISOMAPPACK3, staging_buffer.Lock(), size);
	if (len > 0) {
		BufferStraw bstraw(staging_buffer.Lock(), len);
		if (!Map.Read_Binary_3(bstraw)) { damaged_section = ISOMAPPACK3; }
		staging_buffer.Unlock();
	}
	staging_buffer.Unlock();

	static char const * const ISOMAPPACK4 = "IsoMapPack4";
	len = ini.Get_UUBlock(ISOMAPPACK4, staging_buffer.Lock(), size);
	if (len > 0) {
		BufferStraw bstraw(staging_buffer.Lock(), len);
		if (!Map.Read_Binary_4(bstraw)) { damaged_section = ISOMAPPACK4; }
		staging_buffer.Unlock();
	}
	staging_buffer.Unlock();

	static char const * const ISOMAPPACK5 = "IsoMapPack5";
	std::size_t const record_size = sizeof(Cell) + sizeof(BlubCell.ITType)
		+ sizeof(BlubCell.SubTile) + sizeof(BlubCell.Height)
		+ sizeof(BlubCell.IsIceGrowthAllowed);
	std::size_t const maximum_payload_size = static_cast<std::size_t>(MAP_CELL_TOTAL) * record_size + sizeof(Cell);
	std::size_t const lzo_block_size = 8 * 1024;
	std::size_t const maximum_block_count = (maximum_payload_size + lzo_block_size - 1) / lzo_block_size;
	// Each block carries two 16-bit counts and has compressed storage twice its input size.
	std::size_t const maximum_decoded_size = maximum_block_count * (2 * lzo_block_size + 2 * sizeof(unsigned short));
	if (ini.Entry_Count(ISOMAPPACK5) > 0) {
		std::vector<unsigned char> decoded(maximum_decoded_size + 1);
		len = ini.Get_UUBlock(ISOMAPPACK5, decoded.data(), static_cast<int>(decoded.size()));
		if (len > 0 && static_cast<std::size_t>(len) < decoded.size()) {
			BufferStraw bstraw(decoded.data(), len);
			if (!Map.Read_Binary_5(bstraw)) { damaged_section = ISOMAPPACK5; }
		} else if (len > 0) {
			DebugString("IsoMapPack5 exceeds the maximum terrain payload.\n");
			damaged_section = ISOMAPPACK5;
		}
	}

	if (damaged_section != NULL) {
		DebugString("Scenario %s: the terrain data in [%s] is damaged.\n",
			Scen->ScenarioName, damaged_section);
		return(false);
	}

	Session.Update_Progress(68);
	Call_Back();

	IsometricTileTypeClass::Load_Tiles(Debug_Map || Debug_ForceScenario, Scen->IsRandom);

	Session.Update_Progress(69);
	Call_Back();

	LocalRect = ini.Get_Rect(name, "LocalSize", PlayRect);

	Map.Set_Local_Dimensions(LocalRect);

	return(true);
}


/***********************************************************************************************
 * DisplayClass::Write_INI -- Write the map data to the INI file specified.                    *
 *                                                                                             *
 *    This routine will output all the data of this map to the INI database specified.         *
 *                                                                                             *
 * INPUT:   ini   -- Reference to the INI handler to store the map data to.                    *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   Any existing map data in the INI database will be replaced by this function.    *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/03/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
void DisplayClass::Write_INI(CCINIClass & ini)
{
	char entry[20];

	/*
	**	Save the map parameters.
	*/
	static char const * const NAME = "Map";
	ini.Clear(NAME);
	ini.Put_TheaterType(NAME, "Theater", Scen->Theater);
	ini.Put_Rect(NAME, "Size", PlayRect);
	ini.Put_Rect(NAME, "LocalSize", LocalRect);

	/*
	**	Save the Waypoint entries.
	*/
	Scen->Write_Waypoints(ini);

	/*
	**	Save the cell's triggers.
	*/
	static char const * const CELLTRIG = "CellTags";
	ini.Clear(CELLTRIG);
	for (int y = 0; y < MAP_CELL_H; y++) {
		for (int x = 0; x < MAP_CELL_W; x++) {
			if ((*this)[Cell(x,y)].Tag != NULL) {
				TagClass * tp = (*this)[Cell(x,y)].Tag;
				if (tp != NULL && tp->Class != NULL) {

					/*
					**	Generate entry name.
					*/
					snprintf(entry, sizeof(entry), "%d", x + (y * 1000));

					/*
					**	Save entry.
					*/
					ini.Put_String(CELLTRIG, entry, tp->Class->Name());
				}
			}
		}
	}

	/*
	**	Write the map template data out to the ini file.
	*/
	static char const * const MAPPACK1 = "IsoMapPack";
	static char const * const MAPPACK2 = "IsoMapPack2";
	static char const * const MAPPACK3 = "IsoMapPack3";
	static char const * const MAPPACK4 = "IsoMapPack4";
	static char const * const MAPPACK5 = "IsoMapPack5";
	BufferPipe bpipe(AlternateSurface->Lock(), AlternateSurface->Get_Width() * AlternateSurface->Get_Height() * AlternateSurface->Bytes_Per_Pixel());
	int len = Map.Write_Binary_5(bpipe);
	ini.Clear(MAPPACK1);
	ini.Clear(MAPPACK2);
	ini.Clear(MAPPACK3);
	ini.Clear(MAPPACK4);
	ini.Clear(MAPPACK5);
	if (len > 0) {
		ini.Put_UUBlock(MAPPACK5, AlternateSurface->Lock(), len);
		AlternateSurface->Unlock();
	}
	AlternateSurface->Unlock();
}


/// <summary>
/// Records the current state of the map into a buffer.
/// This routine takes a snapshot of the theater, the map bounds, the waypoint list and the
/// terrain of every cell, so that Restore_Map_State can put the map back the way it was.
/// </summary>
/// <param name="stash">The buffer to record the map state into.</param>
/// <returns>Returns with the number of bytes recorded into the buffer.</returns>
/// <remarks>Be sure that the buffer is big enough to hold an entry for every cell.</remarks>
int DisplayClass::Stash_Map_State(void * stash, int)
{
	unsigned char *data = (unsigned char *)stash;

	(*(unsigned int *)data) = Scen->Theater;
	data += sizeof(Scen->Theater);

	(*(Rect *)data) = PlayRect;
	data += sizeof(PlayRect);

	(*(Rect *)data) = LocalRect;
	data += sizeof(LocalRect);

	int *wcount = ((int *)data);
	data += sizeof(*wcount);

	int count = 0;

	for (WAYPOINT const i : Scen->Placed_Waypoints()) {
		(*(int *)data) = i;
		data += sizeof(i);

		int val = Scen->Get_Waypoint_Cell(i).X + Scen->Get_Waypoint_Cell(i).Y * 1000;
		(*(int *)data) = val;
		data += sizeof(val);

		count++;
	}

	int *nptr = (int *)data;

	*wcount = count;

	data += sizeof(*nptr);

	int cnum = 0;
	Reset_Iterator();
	CellClass * cptr = Iterate();
	while (cptr != NULL) {

		(*(Cell *)data) = cptr->CellID;
		data += sizeof(cptr->CellID);

		(*(IsometricTileType *)data) = cptr->ITType;
		data += sizeof(cptr->ITType);

		(*(unsigned char *)data) = cptr->SubTile;
		data += sizeof(cptr->SubTile);

		(*(unsigned char *)data) = cptr->Height;
		data += sizeof(cptr->Height);

		(*(unsigned char *)data) = cptr->Ramp;
		data += sizeof(cptr->Ramp);

		(*(OverlayType *)data) = cptr->Overlay;
		data += sizeof(cptr->Overlay);

		(*(unsigned char *)data) = cptr->OverlayData;
		data += sizeof(cptr->OverlayData);

		(*(unsigned char *)data) = cptr->IsIceGrowthAllowed;
		data += sizeof(cptr->IsIceGrowthAllowed);

		uintptr_t tag = 0;
		if (cptr->Tag != NULL) {
			if (cptr->Tag->Class != NULL) {
				tag = (uintptr_t)cptr->Tag->Class;
			}
		}

		(*(uintptr_t *)data) = tag;
		data += sizeof(tag);

		cnum++;
		cptr = Iterate();
	}
	*nptr = cnum;

	return(data - (unsigned char *)stash);
}


/// <summary>
/// Restores the map from a previously stashed state.
/// This routine puts back the theater, the map bounds, the waypoints and the terrain of
/// every cell as they were when the stash was taken, discarding whatever has happened to
/// the map since.
/// </summary>
/// <param name="stash">The buffer holding the stashed map state.</param>
/// <remarks>The buffer must have been filled by Stash_Map_State for this same map.</remarks>
void DisplayClass::Restore_Map_State(void * stash)
{
	unsigned char *data = (unsigned char *)stash;

	Scen->Theater = (TheaterType)(*(unsigned int *)data);
	data += sizeof(Scen->Theater);

	PlayRect = (*(Rect *)data);
	data += sizeof(PlayRect);

	LocalRect = (*(Rect *)data);
	data += sizeof(LocalRect);

	int wcount = (*(int *)data);
	data += sizeof(int);

	while (wcount > 0) {
		int wp = (*(int *)data);
		data += sizeof(wp);

		int val = (*(int *)data);
		data += sizeof(val);

		Cell cell(val % 1000, val / 1000);
		Scen->Set_Waypoint(wp, cell);
		wcount--;
	}

	int num = (*(int *)data);
	data += sizeof(num);

	Reset_Iterator();
	CellClass * cptr = Iterate();
	while (cptr != NULL) {

		//cptr->CellID = (*(Cell *)data);
		data += sizeof(cptr->CellID);

		RenderScene_Terrain_Changed();
		cptr->ITType = (*(IsometricTileType *)data);
		data += sizeof(cptr->ITType);

		cptr->SubTile = (*(unsigned char *)data);
		data += sizeof(cptr->SubTile);

		cptr->Height = (*(unsigned char *)data);
		data += sizeof(cptr->Height);

		cptr->Ramp = (*(unsigned char *)data);
		data += sizeof(cptr->Ramp);

		cptr->Overlay = (*(OverlayType *)data);
		data += sizeof(cptr->Overlay);

		cptr->OverlayData = (*(unsigned char *)data);
		data += sizeof(cptr->OverlayData);

		cptr->IsIceGrowthAllowed = (*(unsigned char *)data);
		data += sizeof(cptr->IsIceGrowthAllowed);

		uintptr_t tag = (*(uintptr_t *)data);
		data += sizeof(tag);

		cptr = Iterate();
	}
}


/***********************************************************************************************
 * DisplayClass::All_To_Look -- Direct all objects to look around for the player.              *
 *                                                                                             *
 *    This routine will scan through all objects and tell them to look if they are supposed    *
 *    to be able to reveal the map for the player. This routine may be necessary in cases      *
 *    of gap generator reshroud logic.                                                         *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/23/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
void DisplayClass::All_To_Look(bool units_only, bool is_fog, HouseClass const * house)
{
	for (int index = 0; index < Layer[LAYER_GROUND].Count(); index++) {
		TechnoClass * tech = Dynamic_Cast<TechnoClass *>(Layer[LAYER_GROUND][index]);
		if (tech != NULL) {
			if (tech->RTTI == RTTI_BUILDING && units_only) continue;
			if (house != NULL && tech->House != house) continue;

			// A campaign keeps the original sweep, which leaves an ally's vehicles and infantry out;
			// elsewhere every object looks for its own house.
			if (Session.Type != GAME_NORMAL) {
				tech->Look(false, is_fog);
			} else if (tech->House->Is_Player_Control()) {
				if (tech->DiscoveredBy[PlayerPtr]) {
					tech->Look(false, is_fog);
				}
			} else {
				if (tech->RTTI == RTTI_BUILDING && Rule->IsAllyReveal && tech->House->Is_Ally(PlayerPtr)) {
					tech->Look(is_fog, false);
				}
			}
		}
	}
}


/***********************************************************************************************
 * DisplayClass::Center_Map -- Centers the map about the currently selected objects            *
 *                                                                                             *
 *    This routine will average the position of all the selected objects and then center       *
 *    the map about those objects.                                                             *
 *                                                                                             *
 * INPUT:   center   -- The is an optional center about override coordinate. If specified,     *
 *                      then the map will be centered about that coordinate. Otherwise it      *
 *                      will center about the average location of all selected objects.        *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   The map position changes by this routine.                                       *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   08/22/1995 JLB : Created.                                                                 *
 *   09/16/1996 JLB : Takes coordinate to center about (as override).                          *
 *=============================================================================================*/
void DisplayClass::Center_Map(void)
{
	Camera_Note_Jump();

	int index;

	if (CurrentObject.Count() > 0) {

		Coord center(0,0,0);
		for (index = 0; index < CurrentObject.Count(); index++) {
			center += CurrentObject[index]->PositionCoord;
		}

		Coord coord = center;

		center /= CurrentObject.Count();

		if (CurrentObject.Count() > 2) {
			Coord bestc(0,0,0);
			int bestd = 0;
			for (index = 0; index < CurrentObject.Count(); index++) {
				int d = Distance(center, CurrentObject[index]->PositionCoord);
				if (d > bestd) {
					bestc = CurrentObject[index]->PositionCoord;
					bestd = d;
				}
			}

			center = (coord - bestc) / (CurrentObject.Count() - 1);
		}

		TacticalMap->Set_Tactical_Position(center);
	}
}


/// <summary>
/// Rebuilds the tile drawers for every cell on the map.
/// This routine is called when the drawing options change, since the drawer each cell holds
/// on to is no longer the correct one to use.
/// </summary>
void DisplayClass::Reinit_Cell_Drawers(void)
{
	IsometricTileTypeClass::Init_Drawers();
	Map.Reset_Iterator();
	CellClass * cptr = Map.Iterate();
	BlubCell.Drawer = NULL;
	while (cptr != NULL) {
		cptr->Init_Drawer();
		cptr = Map.Iterate();
	}
	Flag_To_Redraw(GS_REDRAW_TACTICAL);
}


/// <summary>
/// Recalculates the lighting of every cell on the map.
/// This routine is called when something changes the lighting of the whole world -- an ion
/// storm arriving or departing, or the lighting rules being altered.
/// </summary>
void DisplayClass::Update_Cell_Colors(void)
{
	int const ambient_light = (NORMAL_LIGHT * Scen->CurrentAmbientLight) / 100;
	int const level_light = IonStormClass::Level_Light();
	int const ground_light = IonStormClass::Ground_Light();

	Map.Reset_Iterator();
	CellClass * cptr = Map.Iterate();
	while (cptr != NULL) {
		cptr->Recalc_Light(ambient_light, level_light, ground_light);
		cptr = Map.Iterate();
	}
	RenderScene_Cells_Relit();
}


/// <summary>
/// Fetches the help text for whatever lies under the mouse.
/// This routine is called by the help system when the mouse lingers over the tactical map.
/// Enemy objects are described in generic terms so that the player learns nothing that
/// should not be visible, and cloaked or invisible objects yield no text at all.
/// </summary>
/// <param name="id">The identifier of the gadget that the mouse is over.</param>
/// <returns>Returns with a pointer to the help text to display, or NULL if there is nothing
/// worth saying about this spot.</returns>
char const * DisplayClass::Help_Text(int id)
{
	if (id < 500 || id > 900 || Is_Scrolling()) {
		return(NULL);
	}

	// A map object under the HUD is not hovered, so it gets no tooltip either (the same test as the hover cursor's).
	if (!Point_Over_Map(Get_Mouse_Point())) {
		return(NULL);
	}

	Cell cell;
	Coord coord;
	ObjectClass * object;
	bool fog, shadow;

	Map.Resolve_Point(Screen_To_View_Point(Get_Mouse_Point()), cell, coord, object, fog, shadow);

	/*
	**	Give a generic help message when over shadow terrain.
	*/
	if (!View_Has_Mapped(Map[coord]) && MainWindow) {
		return(Fetch_String(TXT_SHADOW));
	}

	TechnoClass * techno = Dynamic_Cast<TechnoClass *>(object);
	if (techno != NULL && !techno->Is_Owned_By_View()) {
		if (techno->Cloak == CLOAKED && !techno->Is_Sensed_By_Player()) {
			return(NULL);
		}
		if (techno->TClass->IsInvisible) {
			return(NULL);
		}
	}

	/*
	**	If the mouse is held over objects on the map, then help text may
	**	pop up that tells what the object is. This call informs the help
	**	system of the text name for the object under the mouse.
	*/
	if (object != NULL) {
		char const * text;

		/*
		**	Fetch the name of the object. If it is an enemy object, then
		**	the exact identity is glossed over with a generic text.
		*/
		text = object->Full_Name();

		if (techno != NULL) {
			if (object->RTTI != RTTI_BUILDING || !((BuildingClass *)object)->IsNominal) {
				if (!dynamic_cast<TechnoTypeClass const *>(object->Class_Of())->IsNominal) {

					// A type's EnemyUIName is the name an enemy sees; an observer, or a player who has infiltrated the structure, sees the real name (Ares).
					char const * const enemy_name = techno->TClass->Enemy_Full_Name();
					bool const revealed = Is_Watching_Match() || (object->RTTI == RTTI_BUILDING && ((BuildingClass *)object)->SpiedBy[PlayerPtr]);
					if (!techno->House->Shares_View_With(PlayerPtr) && enemy_name != NULL) {
						if (!revealed) {
							text = enemy_name;
						}
					} else if (!revealed && !techno->House->Shares_View_With(PlayerPtr)) {
						switch ((RTTIType)object->RTTI) {
							case RTTI_INFANTRY:
								text = Fetch_String(TXT_ENEMY_SOLDIER);
								break;

							case RTTI_UNIT:
							case RTTI_AIRCRAFT:
								text = Fetch_String(TXT_ENEMY_VEHICLE);
								break;

							case RTTI_BUILDING:
								text = Fetch_String(TXT_ENEMY_STRUCTURE);
								break;
						}
					}
				}
			}
		} else {
			/*
			 * This reports the tiberium in the cell instead of the object, so the tiberium
			 * name only ever appears when the cell holds a non-techno object such as a
			 * terrain object.
			 */
			text = ((*this)[cell].Tiberium_Name());
		}
		return(text);
	}

	return(NULL);
}


/// <summary>
/// Handles the sidebar being repositioned.
/// Each layer of the map overrides this routine so that it can move whatever gadgets it
/// owns to suit the sidebar's new location.
/// </summary>
void DisplayClass::Reposition_Sidebar(void)
{
}


/// <summary>
/// Handles a window message by handing it straight back to Windows.
/// </summary>
/// <returns>Returns with whatever the default window procedure decides.</returns>
LRESULT DisplayClass::Windows_Message_Proc(HWND hWnd, UINT Msg, WPARAM wParam, LPARAM lParam)
{
	return(DefWindowProcW(hWnd, Msg, wParam, lParam));
}


/// <summary>
/// Loads the display layers from the save game stream.
/// </summary>
/// <param name="stream">The stream to read the layers from.</param>
/// <returns>bool; Was the record read whole?</returns>
bool DisplayClass::Load(SaveStreamClass & stream)
{
	bool result = true;
	for (LayerType layer = LAYER_FIRST; layer < LAYER_COUNT; layer++) {
		result = Layer[layer].Load(stream);
		if (!result) break;
	}
	return(result);
}


/// <summary>
/// Saves the display layers to the save game stream.
/// </summary>
/// <param name="stream">The stream to write the layers to.</param>
/// <returns>bool; Was the record written whole?</returns>
bool DisplayClass::Save(SaveStreamClass & stream)
{
	bool result = true;
	for (LayerType layer = LAYER_FIRST; layer < LAYER_COUNT; layer++) {
		result = Layer[layer].Save(stream);
		if (!result) break;
	}
	return(result);
}


/// <summary>
/// Lists the members the display holds.
/// </summary>
/// <param name="stream">The stream carrying the members.</param>
void DisplayClass::Serialize(SaveStreamClass & stream)
{
	BASECLASS::Serialize(stream);

	// Layer -- the display layers are shared, and Load and Save carry them through their own
	// persistence.
	Dump_Mark(stream, "Display class");
	// The placement cursor is the player's view and no part of the game state.
	if (!stream.Is_Steady()) {
		stream.Serialize(ZoneCell);
		stream.Serialize(ZoneOffset);
	}

	// CursorSize -- it names a scratch list local to Set_Cursor_Shape whose address means nothing
	// in a fresh process, and the placement cursor is laid down again the moment the pending
	// object is next moved.
	stream.Serialize(ProximityCheck);
	stream.Serialize(ShroudCheck);
	stream.Serialize(FollowingObject);
	stream.Serialize(FollowingObjectPtr);
	// HoverObject -- the mouse position is not restored with the game, and the next input poll
	// names whatever the pointer has come to rest over.
	stream.Serialize(PendingObjectPtr);
	stream.Serialize(PendingObject);
	stream.Serialize(PendingHouse);
	stream.Serialize(IsRepairMode);
	stream.Serialize(IsSellMode);
	stream.Serialize(IsPowerMode);
	stream.Serialize(IsWaypointMode);
	stream.Serialize(IsTargettingMode);
	// DraggedWaypoint -- a waypoint drag cannot outlive the button that started it, and the load
	// abandons it outright.
	// DraggedWaypointCoord
	// WaypointColor
	// IsRubberBand -- likewise the rubber band selection, which no held button survives to
	// continue.
	// IsTentative
	// BandX
	// BandY
	// NewX
	// NewY
	// TacButton -- the tactical input gadget is reattached by Init_IO.
	// IsShadowPresent -- set afresh by each icon draw.
	// ShadowShapes -- artwork fetched by One_Time.
	// PlacementShapes
}


/// <summary>
/// Performs the player's order upon the currently selected objects.
/// This routine is called when the player clicks on the tactical map while something is
/// selected. Every selected object is told to act upon the target. A group ordered to move
/// is spread out around the destination so that the units do not all pile onto one cell. A planned move gives every unit the clicked cell.
/// </summary>
/// <param name="object">The object clicked upon, or NULL if the click landed on the ground.</param>
/// <param name="cell">The cell that was clicked upon.</param>
/// <param name="action">The action that the player intends to perform.</param>
void DisplayClass::Active_Click(ObjectClass * object, Cell cell, ActionType action)
{
	int index;

	PathType waypoint_path = PATH_NONE;
	char waypoint_id = 0;

	if (Debug_Map) {
		return;
	}

	// A replay runs the orders it recorded. A click on the map selects and inspects but gives no order.
	if (Replay_Is_Playing()) {
		return;
	}

	// Planning mode refuses the whole order when a selected object cannot take a plan (gamemd's FUN_0063A5A0, path B),
	// or when the selection would take the house past its planned unit limit (CanCreatePlanningNode, 0x639130).
	if (IsPlanningMode) {
		char const * label = Planning_Selection_Label();
		if (label != NULL) {
			Planning_Refusal(label);
			return;
		}
		if (Planning_Selection_Over_House_Limit()) {
			Planning_Refusal(PLANNING_MSG_PLANNER_MAXIMUM);
			return;
		}
	}

	// In planning mode the orders below are recorded for later instead of being issued.
	PlanningRecordScope const recording(IsPlanningMode);

	cell = Map.Clip_To_Map(cell);
	WaypointClass * waypoint = PlayerPtr->Waypoint_At(cell);
	if (waypoint != NULL) {
		PlayerPtr->Fetch_Waypoint_Data(waypoint, waypoint_path, waypoint_id);
	}

	// An attack on a waypoint is an attack on its path: the path starts at its first waypoint, so the legs before the attack run first.
	if (waypoint_path != PATH_NONE && action == ACTION_ATTACK && !IsPlanningMode && Rule->WaypointAttackFromFirst && PlayerPtr->Paths[waypoint_path]->Waypoint_Count() > 0) {
		cell = PlayerPtr->Paths[waypoint_path]->Get_Waypoint(0)->Location.As_Cell();
		waypoint_id = 0;
		object = NULL;
		action = ACTION_MOVE;
	}

	// Only the first selected object answers the order, whichever object is handled first (gamemd clears MoveFeedback after the first of the selection).
	VoiceSpeaker = CurrentObject.Count() > 0 ? CurrentObject[0] : NULL;

	for (index = 0; index < CurrentObject.Count(); index++) {
		// A planning click leaves each unit's house waypoint path alone.
		if (!IsPlanningMode) {
			CurrentObject[index]->Set_Waypoint_Path(waypoint_path, waypoint_id);
		}
		if (CurrentObject[index]->Is_Foot()) {
			((TechnoClass *)CurrentObject[index])->IsOnPatrol = false;
		}
	}

	if (object != NULL) {
		for (index = 0; index < CurrentObject.Count(); index++) {
			ObjectClass * tobject = CurrentObject[index];
			tobject->Active_Click_With(tobject->What_Action(object), object, false);
			AllowVoice = false;
		}
	} else if (action == ACTION_MOVE || action == ACTION_PATROL_WAYPOINT) {
		DynamicVectorClass<ObjectClass *> movers;

		for (index = 0; index < CurrentObject.Count(); index++) {
			if (CurrentObject[index]->Is_Foot()) {
				FootClass *foot = (FootClass *)CurrentObject[index];
				if (foot->CurrentTube >= 0) {
					foot->Active_Click_With(foot->What_Action(cell), cell, false);
					AllowVoice = false;
				} else {
					movers.Add(CurrentObject[index]);
				}
			} else {
				// A structure plans attacks alone, so a planning click on the ground gives it no other order (BuildingWaypoints, Phobos).
				ObjectClass * tobject = CurrentObject[index];
				ActionType const order = tobject->What_Action(cell);
				if (!IsPlanningMode || tobject->RTTI != RTTI_BUILDING || order == ACTION_ATTACK) {
					tobject->Active_Click_With(order, cell, false);
					AllowVoice = false;
				}
			}
		}

		if (movers.Count() > 0) {
			Coord center = Vector_Center(movers);
			ObjectClass * anchor = Vector_Closest_Object(movers, center);

			IndexClass<int, ObjectClass *> distance_sorted;

			for (index = 0; index < movers.Count(); index++) {
				distance_sorted.Add_Index(index + 1000 * Distance(movers[index]->Center_Coord(), anchor->PositionCoord), movers[index]);
				if (action == ACTION_PATROL_WAYPOINT) {
					((TechnoClass *)movers[index])->IsOnWaypointPatrol = true;
				}
			}

			movers.Clear();

			DynamicVectorClass<Cell> command_cells;
			DynamicVectorClass<bool> command_issued;

			for (index = 0; index < distance_sorted.Count(); index++) {
				movers.Add(distance_sorted.Fetch_By_Position(index));
				command_cells.Add(cell);
				command_issued.Add(false);
			}

			Cell closest_cell = anchor->PositionCell;
			int zone;
			int diff1, diff2;

			for (index = 0; index < movers.Count(); index++) {
				FootClass * mover = (FootClass *)movers[index];
				Cell assigned_cell = cell;

				// A planned move gives every unit the clicked cell, as gamemd does (0x4AE750), so each planned place is that cell.
				if (index == 0 || (IsPlanningMode && !command_issued[index])) {
					movers[index]->Active_Click_With(movers[index]->What_Action(cell), cell, false);
					Map[cell].IsToGrowVeins = true;
					command_issued[index] = true;
					AllowVoice = false;

				} else if (!command_issued[index]) {

					Coord const & dest = mover->Destination_Coord();
					Cell destcell(Lepton_To_Cell(dest.X), Lepton_To_Cell(dest.Y));

					int height = Map[cell].Height + BRIDGE_CELL_HEIGHT * Map[cell].IsUnderBridge;

					Vector3 pos(cell.X + 0.5, cell.Y + 0.5, 0);
					Vector3 dir(destcell.X - closest_cell.X, destcell.Y - closest_cell.Y, 0);
					float len = dir.Length();
					dir = (len != 0.0) ? dir / len : dir;

					int tries = 0;
					bool blocked = false;

					const TechnoTypeClass *ttype = mover->TClass;
					zone = Map.Get_Cell_Zone(cell, ttype->MZone, true);

					Cell trycell;
					Cell fallback_cell = cell;
					Cell * chosen;

					for (; tries < 6; tries++) {
						pos = pos + dir;
						trycell = Cell((int)pos.X, (int)pos.Y);
						CellClass * cptr = &Map[trycell];

						if (!In_Local_Radar(trycell, true)) {
							chosen = &fallback_cell;
							break;
						}

						int tryzone = Map.Get_Cell_Zone(trycell, ttype->MZone, cptr->IsUnderBridge);
						MoveType move = mover->Can_Enter_Cell(cptr, FACING_NONE, height);

						if (tryzone != zone) {
							blocked = true;
						} else if (cptr->IsToGrowVeins) {
							fallback_cell = trycell;
						} else {
							if (cptr->IsUnderBridge) {
								if (abs(height - cptr->Height - BRIDGE_CELL_HEIGHT) > 2) {
									chosen = &fallback_cell;
									break;
								}
							}
							if (!cptr->IsUnderBridge) {
								if (abs(height - cptr->Height) > 2) {
									chosen = &fallback_cell;
									break;
								}
							}
							if (move < MOVE_FRIENDLY_DESTROYABLE || move == MOVE_TEMP) {
								if (blocked) {
									diff1 = abs(trycell.X - cell.X);
									diff2 = abs(trycell.Y - cell.Y);
									if (diff1 > diff2) diff2 = diff1;
									zone = diff2 + 3;
									Search.Test_Cell_Walk(trycell, cell, mover, Map[trycell].IsUnderBridge, Map[cell].IsUnderBridge, MZONE_NONE);
									chosen = &fallback_cell;
								} else {
									trycell = Cell((int)pos.X, (int)pos.Y);
									chosen = &trycell;
								}
								break;
							}
							blocked = true;
						}
					}

					if (tries >= 6) {
						chosen = &fallback_cell;
					}

					assigned_cell = *chosen;
					command_cells[index] = assigned_cell;
					FootClass * foot = dynamic_cast<FootClass *>(mover);
					if (foot != NULL) {
						foot->WaypointOffsetCell = assigned_cell - cell;
					}
					mover->Active_Click_With(mover->What_Action(assigned_cell), assigned_cell, false);
					Map[assigned_cell].IsToGrowVeins = true;
					command_issued[index] = true;
				}

				for (int scan = index + 1; scan < movers.Count(); scan++) {
					if (!command_issued[scan]) {
						if (mover->PositionCell == movers[scan]->PositionCell) {
							movers[scan]->Active_Click_With(movers[scan]->What_Action(assigned_cell), assigned_cell, false);
							command_issued[scan] = true;
						}
					}
				}
			}

			for (index = 0; index < movers.Count(); index++) {
				((TechnoClass *)movers[index])->IsOnWaypointPatrol = false;
			}

			for (index = 0; index < command_cells.Count(); index++) {
				Map[command_cells[index]].IsToGrowVeins = false;
			}
		}
	} else {
		for (index = 0; index < CurrentObject.Count(); index++) {
			ObjectClass * tobject = CurrentObject[index];
			tobject->Active_Click_With(tobject->What_Action(cell), cell, false);
			AllowVoice = false;
		}
	}
	AllowVoice = true;
	VoiceSpeaker = NULL;
}


/// <summary>
/// Converts an action into its waypoint equivalent.
/// This routine is used when the mouse is over a cell that holds one of the player's
/// waypoints. The order that would normally be given is translated into the matching
/// waypoint order, so that the whole path is affected rather than just the one cell.
/// </summary>
/// <param name="action">The action that would apply if there were no waypoint here.</param>
/// <param name="cell">The cell that the action would be performed upon.</param>
/// <returns>Returns with the action to use. If there is no waypoint at the cell, then the
/// original action is returned unchanged.</returns>
ActionType DisplayClass::Action_To_Waypoint_Action(ActionType action, Cell const & cell)
{
	if (PlayerPtr->Waypoint_At(cell) != NULL) {
		switch (action) {
			case ACTION_MOVE:
			case ACTION_NOMOVE:
				return(ACTION_FOLLOW_WAYPOINT);
			case ACTION_ATTACK:
			case ACTION_HARVEST:
				return(ACTION_ATTACK_WAYPOINT);
			case ACTION_ENTER:
			case ACTION_CAPTURE:
				return(ACTION_ENTER_WAYPOINT);
			default:
				return(action);
		}
	}
	return(action);
}


/// <summary>
/// Sets the mouse cursor colors to match a waypoint path.
/// This routine is used by the waypoint mode so that the cursor is drawn in the same color
/// as the path the player is currently laying down.
/// </summary>
/// <param name="index">The waypoint path to take the color from, or -1 for the plain
/// cursor color.</param>
void DisplayClass::Update_Waypoint_Color(int index)
{
	int offset;
	if (index == -1) {
		offset = 0;
	} else {
		offset = 8 * (index % 12);
	}
	unsigned short * table = (unsigned short *)MouseDrawer->Get_Translate_Table();
	for (int i = 0; i < 8; i++) {
		const RGBClass rgb = WaypointPalette[i + offset];
		table[i + 1] = DSurface::Build_Hicolor_Pixel(rgb.Get_Red(), rgb.Get_Green(), rgb.Get_Blue());
	}
}


/// <summary>
/// Cancels any rubber band selection that is in progress.
/// This routine is called when the game must drop out of drag select without the player
/// completing it -- a scenario ending, a trigger taking control, or the mouse wandering off
/// of the tactical map. The derived map layers override it to abandon their own state too.
/// </summary>
void DisplayClass::Abort_Drag_Select(void)
{
	if (TacticalMap != NULL) {
		TacticalMap->End_Rubber_Band();
	}

	IsRubberBand = false;
	IsTentative = false;
	drag_select_aborted = true;
	Set_Default_Mouse(MOUSE_NORMAL, false);
}


/// <summary>
/// Fetches the object that the tactical view is following.
/// </summary>
/// <returns>Returns with a pointer to the object being followed. If follow mode is not
/// active, then NULL is returned.</returns>
ObjectClass * DisplayClass::Object_To_Follow(void) const
{
	if (FollowingObject && FollowingObjectPtr != NULL) {
		return(FollowingObjectPtr);
	}
	return(NULL);
}


/// <summary>
/// Sets the object that the tactical view is to follow.
/// This routine is used by the follow mode. Handing it NULL is how the caller turns
/// following back off.
/// </summary>
/// <param name="object">The object to follow, or NULL to follow nothing at all.</param>
void DisplayClass::Set_To_Follow(ObjectClass * object)
{
	FollowingObjectPtr = object;
	FollowingObject = object != NULL ? true : false;
}
