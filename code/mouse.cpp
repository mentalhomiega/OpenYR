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

/* $Header: /CounterStrike/MOUSE.CPP 1     3/03/97 10:25a Joe_bostic $ */
/***********************************************************************************************
 ***              C O N F I D E N T I A L  ---  W E S T W O O D  S T U D I O S               ***
 ***********************************************************************************************
 *                                                                                             *
 *                 Project Name : Command & Conquer                                            *
 *                                                                                             *
 *                    File Name : MOUSE.CPP                                                    *
 *                                                                                             *
 *                   Programmer : Joe L. Bostic                                                *
 *                                                                                             *
 *                   Start Date : 12/15/94                                                     *
 *                                                                                             *
 *                  Last Update : September 21, 1995 [JLB]                                     *
 *                                                                                             *
 *---------------------------------------------------------------------------------------------*
 * Functions:                                                                                  *
 *   MouseClass::AI -- Process player input as it relates to the mouse                         *
 *   MouseClass::Init_Clear -- Sets the mouse system to a known state                          *
 *   MouseClass::MouseClass -- Default constructor for the mouse handler class.                *
 *   MouseClass::Mouse_Small -- Controls the sizing of the mouse.                              *
 *   MouseClass::One_Time -- Performs the one time initialization of the mouse system.         *
 *   MouseClass::Override_Mouse_Shape -- Alters the shape of the mouse.                        *
 *   MouseClass::Revert_Mouse_Shape -- Reverts the mouse shape to the non overridden shape.    *
 *   MouseClass::Set_Default_Mouse -- Sets the mouse to match the shape specified.             *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */

#include "always.h"

#include "mouse.h"

#include "_mixfile.h"
#include "animtype.h"
#include "armortypes.h"
#include "builtype.h"
#include "cell.h"
#include "ccini.h"
#include "dbgprint.h"
#include "data.h"
#include "isotype.h"
#include "mixfile.h"
#include "overtype.h"
#include "rawfile.h"
#include "saveload.h"
#include "savestream.h"
#include "scenario.h"
#include "shapeset.h"
#include "smudtype.h"
#include "terrtype.h"
#include "xmouse.h"

#include <algorithm>
#include <array>
#include <memory>


#define MOUSE_HOTSPOT_MIN 0
#define MOUSE_HOTSPOT_CENTER 12345
#define MOUSE_HOTSPOT_MAX 54321


/*
**	This points to the loaded mouse shapes.
*/
ShapeSet const * MouseClass::MouseShapes;

/*
**	This is the timer that controls the mouse animation. It is always at a fixed
**	rate so it uses the constant system timer.
*/
CDTimerClass<SystemTimerClass> MouseClass::Timer = 0;


/***********************************************************************************************
 * MouseClass::MouseClass -- Default constructor for the mouse handler class.                  *
 *                                                                                             *
 *    This is the default constructor for the mouse handling class. It merely sets up the      *
 *    mouse system to its default state.                                                       *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   12/24/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
MouseClass::MouseClass(void) :
	IsSmall(false),
	CurrentMouseShape(MOUSE_NORMAL),
	NormalMouseShape(MOUSE_NORMAL),
	Frame(0)
{
}


/***********************************************************************************************
 * MouseClass::Set_Default_Mouse -- Sets the mouse to match the shape specified.               *
 *                                                                                             *
 *    This routine is used to inform the display system as to which mouse shape is desired.    *
 *                                                                                             *
 * INPUT:   mouse -- The mouse shape number to set the mouse to.                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/19/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
void MouseClass::Set_Default_Mouse(MouseType mouse, bool size)
{
	assert((unsigned)mouse < MOUSE_COUNT + CustomControl.size());

	NormalMouseShape = mouse;
	Override_Mouse_Shape(mouse, size);
}


/***********************************************************************************************
 * MouseClass::Revert_Mouse_Shape -- Reverts the mouse shape to the non overridden shape.      *
 *                                                                                             *
 *    Use this routine to cancel the effects of Override_Mouse_Shape(). It will revert the     *
 *    mouse back to the original shape.                                                        *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   03/27/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
void MouseClass::Revert_Mouse_Shape(void)
{
	Override_Mouse_Shape(NormalMouseShape, false);
}


/***********************************************************************************************
 * MouseClass::Mouse_Small -- Controls the sizing of the mouse.                                *
 *                                                                                             *
 *    This routine is called to change the mouse sizing override. If the mouse can change      *
 *    size to that specified, then the mouse imagery will be changed. If a change of imagery   *
 *    cannot occur (due to lack of appropriate artwork), then no action will be performed.     *
 *                                                                                             *
 * INPUT:   small -- Should the mouse be made small? If not, then it will be made large.       *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/21/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
void MouseClass::Mouse_Small(bool wsmall)
{
	MouseStruct const * control = &Control_For(CurrentMouseShape);

	if (IsSmall == wsmall) {
		return;
	}

	IsSmall	= wsmall;

	int frame = Get_Mouse_Current_Frame(CurrentMouseShape, wsmall);
	Point2D hotspot = Get_Mouse_Hotspot(CurrentMouseShape);

	MouseCursor->Set_Cursor(hotspot, MouseShapes, frame);
}


/// <summary>
/// Fetches the shape frame to display for the mouse specified.
/// This routine takes the current animation stage into account, and will use the small
/// version of the cursor when small cursors are asked for and the shape has one.
/// </summary>
/// <param name="wsmall">Should the small version of the cursor be used?</param>
/// <returns>Returns with the shape frame number to display.</returns>
int MouseClass::Get_Mouse_Current_Frame(MouseType mouse, bool wsmall) const
{
	MouseStruct const * control = &Control_For(mouse);

	if (wsmall) {
		if (control->SmallFrame != -1) {
			return(control->SmallFrame + (control->SmallCount > 0 ? Frame % control->SmallCount : 0));
		}
	}

	return(control->StartFrame + Frame);
}


/// <summary>
/// Fetches the hotspot of the mouse shape specified.
/// This routine translates the symbolic hotspot values held in the mouse control table
/// into a real pixel offset within the cursor shape. It is used whenever the cursor
/// image changes, so that the mouse driver knows which pixel does the pointing.
/// </summary>
/// <returns>Returns with the hotspot offset from the upper left corner of the shape.</returns>
Point2D MouseClass::Get_Mouse_Hotspot(MouseType mouse) const
{
	Point2D hotspot(0,0);

	if (MouseShapes == NULL) {
		return(hotspot);
	}

	MouseStruct const * control = &Control_For(mouse);

	if (control->X == MOUSE_HOTSPOT_CENTER) {
		hotspot.X = MouseShapes->Get_Width() / 2;
	}
	if (control->X == MOUSE_HOTSPOT_MAX) {
		hotspot.X = MouseShapes->Get_Width();
	}

	if (control->Y == MOUSE_HOTSPOT_CENTER) {
		hotspot.Y = MouseShapes->Get_Height() / 2;
	}
	if (control->Y == MOUSE_HOTSPOT_MAX) {
		hotspot.Y = MouseShapes->Get_Height();
	}

	return(hotspot);
}


static unsigned _ShapeChanges = 0;


unsigned Mouse_Shape_Changes(void)
{
	return(_ShapeChanges);
}


/***********************************************************************************************
 * MouseClass::Override_Mouse_Shape -- Alters the shape of the mouse.                          *
 *                                                                                             *
 *    This routine is used to alter the shape of the mouse as needed.                          *
 *    Typical mouse shape change occurs when scrolling the map or                              *
 *    selecting targets.                                                                       *
 *                                                                                             *
 * INPUT:   mouse -- The mouse shape number to use.                                            *
 *                                                                                             *
 * OUTPUT:  bool; Was the mouse shape changed?                                                 *
 *                                                                                             *
 * WARNINGS:   This is not intended to be used as a means to hide the                          *
 *             mouse. Nor will it work correctly if the mouse shape                            *
 *             file hasn't been loaded.                                                        *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   03/10/1994 JLB : Created.                                                                 *
 *   06/03/1994 JLB : Made into member function.                                               *
 *   12/24/1994 JLB : Added small control parameter.                                           *
 *=============================================================================================*/
bool MouseClass::Override_Mouse_Shape(MouseType mouse, bool wsmall)
{
	assert((unsigned)mouse < MOUSE_COUNT + CustomControl.size());

	bool const is_scroll_arrow = mouse >= MOUSE_N && mouse <= MOUSE_NO_NW;
	if (!is_scroll_arrow && Edge_Scroll_Holds_Pointer()) {
		return(false);
	}

	MouseStruct const * control = &Control_For(mouse);
	static bool startup = false;

	/*
	**	Only certain mouse shapes have a small counterpart. If the requested mouse
	**	shape is not one of these, then force the small size override flag to false.
	*/
	if (control->SmallFrame == -1) {
		wsmall = false;
	}

	/*
	**	If the mouse shape is going to change, then inform the mouse driver of the
	**	change.
	*/
	if (!startup || (MouseShapes && ((mouse != CurrentMouseShape) || (wsmall != IsSmall)))) {
		startup = true;
		_ShapeChanges++;

		Timer = Frame_Rate(mouse);
		Frame = 0;

		MouseCursor->Set_Cursor(Get_Mouse_Hotspot(mouse), MouseShapes, Get_Mouse_Current_Frame(mouse, wsmall));
		CurrentMouseShape = mouse;
		IsSmall = wsmall;
		return(true);
	}
	return(false);
}


/***********************************************************************************************
 * MouseClass::AI -- Process player input as it relates to the mouse                           *
 *                                                                                             *
 *    This routine will is to be called once per game tick and is passed the player keyboard   *
 *    or mouse input code. It processes this code and updates the mouse shape as appropriate.  *
 *                                                                                             *
 * INPUT:   input -- The player input code as returned from Keyboard->Get().                   *
 *                                                                                             *
 *          x,y   -- The mouse coordinate values to use.                                       *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   12/24/1994 JLB : Created.                                                                 *
 *   12/31/1994 JLB : Uses mouse coordinate parameters.                                        *
 *   03/27/1995 JLB : New animation control.                                                   *
 *   05/28/1995 JLB : Moderates animation so is more steady regardless of speed.               *
 *   06/30/1995 JLB : Uses constant timer system.                                              *
 *=============================================================================================*/
void MouseClass::AI(KeyNumType &input, Point2D const & xy)
{
	int const rate = Frame_Rate(CurrentMouseShape);

	if (rate && Timer == 0) {

		Frame++;
		Frame %= Control_For(CurrentMouseShape).FrameCount;
		Timer = rate;

		MouseCursor->Set_Cursor(Get_Mouse_Hotspot(CurrentMouseShape), MouseShapes, Get_Mouse_Current_Frame(CurrentMouseShape, IsSmall));
	}

	BASECLASS::AI(input, xy);
}


/***********************************************************************************************
 * MouseClass::One_Time -- Performs the one time initialization of the mouse system.           *
 *                                                                                             *
 *    Use this routine to load the mouse data file and perform any other necessary one time    *
 *    preparations for the game.                                                               *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   Only call this routine ONCE.                                                    *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   12/24/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
void MouseClass::One_Time(void)
{
	BASECLASS::One_Time();
	Fetch_Shared_Shapes();
}


/// <summary>
/// Fetches the pointer's shapes and those of the map and the sidebar, at the start and again when other archives are searched.
/// </summary>
void MouseClass::Fetch_Shared_Shapes(void)
{
	BASECLASS::Fetch_Shared_Shapes();

	/*
	**	Override the mouse shape file with the one in the current directory, but only if there
	**	is an override file available.
	*/
	#ifdef _DEBUG
		RawFileClass file("MOUSE.SHA");
		if (file.Is_Available()) {
			MouseShapes = (ShapeSet const *)Load_Alloc_Data(file);
		} else {
			MouseShapes = (ShapeSet const *)MFCD::Retrieve("MOUSE.SHA");
		}
	#else
		MouseShapes = (ShapeSet const *)MFCD::Retrieve("MOUSE.SHA");
	#endif
}


/***********************************************************************************************
 * MouseClass::Init_Clear -- Sets the mouse system to a known state                            *
 *                                                                                             *
 *    This routine will reset the mouse handling system. Typically, this routine is called     *
 *    when preparing for the beginning of a new scenario.                                      *
 *                                                                                             *
 * INPUT:   theater  -- The theater that the scenario will take place.                         *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   12/24/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
void MouseClass::Init_Clear(void)
{
	BASECLASS::Init_Clear();
	IsSmall = false;
	NormalMouseShape = MOUSE_NORMAL;
}


/// <summary>
/// Loads the map layer from a save game stream.
/// This routine tears down the cell array and the zone tables, reads the members of the
/// whole display chain back, then reallocates the map and reads the cells and zone data
/// back into it. Object pointers within the restored state are remapped by the swizzle
/// manager, and the theater specific type data is reinitialized to match the scenario.
/// </summary>
/// <returns>bool; Was the record read whole?</returns>
bool MouseClass::Load(SaveStreamClass & stream)
{
	int i;

	bool result = BASECLASS::Load(stream);
	if (result) {
		int theater;
		stream.Serialize(theater);
		if (stream.Was_Error()) {
			return(false);
		}

		LastTheater = THEATER_NONE;

		/*
		**	Free the cell array, because we're about to overwrite its pointers
		*/
		Free_Cells();

		delete [] CellSubzones;
		CellSubzones = NULL;
		delete [] CellZones;
		CellZones = NULL;
		ZoneAdjacency.clear();

		for (i = 0; i < SUBZONE_COUNT; i++) {
			SubzoneTracking[i].Clear();
			SubzoneTrackingEntryCount[i] = 0;
		}

		for (i = 0; i < MZONE_COUNT; i++) {
			delete [] Zones[i];
			Zones[i] = NULL;
		}

		for (i = 0; i < SUBZONE_COUNT; i++) {
			SubzoneConnectionStaging[i].clear();
		}

		Array.Clear();
		Invalidate_Cell_Occupancy();

		stream.Set_Context("MouseClass");
		Serialize(stream);
		if (stream.Was_Error()) {
			return(false);
		}

		/*
		**	Reallocate the cell array
		*/
		Alloc_Cells();

		/*
		**	Init all cells to empty
		*/
		Init_Cells();

		Set_Map_Dimensions(PlayRect, 1, 0, false);

		CellSubzones = new CellSubzoneStruct[CellZoneCount]();
		CellZones = new CellZoneStruct[CellZoneCount];

		for (i = 0; i < SUBZONE_COUNT; i++) {
			int v = (1 << (i + 1));
			SubzoneTracking[i].Clear();
			SubzoneTrackingEntryCount[i] = 0;
			SubzoneTracking[i].Set_Growth_Step((4 * PlayRect.Width * PlayRect.Height) / (v * v));
		}

		/*
		 * These blocks are read raw, so a file whose records are a different size would drag
		 * the rest of the stream out of step.
		 */
		stream.Serialize_Bytes(CellZones, (int)(sizeof(*CellZones) * CellZoneCount));
		if (stream.Was_Error()) {
			return(false);
		}

		for (i = 0; i < MZONE_COUNT; i++) {
			Zones[i] = new int[ZoneCount];
			stream.Serialize_Bytes(Zones[i], (int)(sizeof(*Zones[i]) * ZoneCount));
			if (stream.Was_Error()) {
				return(false);
			}
		}

		stream.Serialize(ZoneConnections);
		if (stream.Was_Error()) {
			return(false);
		}

		for (i = 0; i < Array.Length(); i++) {
			delete Array[i];
			Array[i] = NULL;
		}
		int count;
		stream.Serialize(count);
		if (stream.Was_Error()) {
			return(false);
		}
		for (i = 0; i < count; i++) {
			std::unique_ptr<CellClass> cell = Load_Object_As<CellClass>(stream);
			if (cell == nullptr) {
				return(false);
			}
			// The save holds the passability of a cell with its zone, which copies it each time it changes.
			int const slot = Cell_Zone_Slot(cell->CellID);
			if (slot >= 0 && slot < CellZoneCount) {
				cell->Passability = (PassabilityType)CellZones[slot].Passability;
			}
			// The cell put itself into the map's array as it finished loading, and the map
			// is what deletes it from here on.
			cell.release();
		}

		TerrainTypeClass::Init(Scen->Theater);
		if (Scen->Theater != LastTheater) {
			IsometricTileTypeClass::Read_Control_File(Scen->Theater, true);
		} else {
			IsometricTileTypeClass::Clear_Use_Counts();
		}
		IsometricTileTypeClass::Load_Tiles(false, false);
		OverlayTypeClass::Init(Scen->Theater);
		BuildingTypeClass::Init(Scen->Theater);
		// The animation types fetched their art as they were read; AnimTypeClass::Init would also fill frame counts that the save holds as 0.
		SmudgeTypeClass::Init(Scen->Theater);
		DraggedWaypoint = NULL;
		LastTheater = Scen->Theater;

		result = true;
	}
	return(result);
}


/// <summary>
/// Saves the map layer to a save game stream.
/// This routine writes the theater, the members of the whole display chain, the zone tables
/// and zone connections, and then every valid cell, in the order that Load expects to find
/// them. Each cell writes its own contents as a record of its own.
/// </summary>
/// <returns>bool; Was the record written whole?</returns>
bool MouseClass::Save(SaveStreamClass & stream)
{
	std::vector<CellClass *> const cells = Saved_Cells();
	return(Save_Before_Cells(stream, (int)cells.size()) && Save_Cells(stream, cells));
}


// The cells a save holds, in the order it holds them.
std::vector<CellClass *> MouseClass::Saved_Cells(void)
{
	std::vector<CellClass *> cells;
	Reset_Iterator();
	for (CellClass * cell = Iterate(); cell != NULL; cell = Iterate()) {
		if (Is_Valid(cell->CellID)) {
			cells.push_back(cell);
		}
	}
	return(cells);
}


bool MouseClass::Save_Cells(SaveStreamClass & stream, std::span<CellClass * const> cells)
{
	for (CellClass * cell : cells) {
		Save_Object(stream, cell);
	}
	return(!stream.Was_Error());
}


bool MouseClass::Save_Before_Cells(SaveStreamClass & stream, int count)
{
	int i;

	bool result = BASECLASS::Save(stream);
	if (result) {
		int theater = Scen->Theater;
		stream.Serialize(theater);
		if (stream.Was_Error()) {
			return(false);
		}

		Dump_Mark(stream, "Map members");
		Serialize(stream);
		if (stream.Was_Error()) {
			return(false);
		}

		Dump_Mark(stream, "Map cell zones");
		stream.Serialize_Bytes(CellZones, (int)(sizeof(*CellZones) * CellZoneCount));
		if (stream.Was_Error()) {
			return(false);
		}

		Dump_Mark(stream, "Map zones");
		for (i = 0; i < MZONE_COUNT; i++) {
			stream.Serialize_Bytes(Zones[i], (int)(sizeof(*Zones[i]) * ZoneCount));
			if (stream.Was_Error()) {
				return(false);
			}
		}

		Dump_Mark(stream, "Map zone connections");
		stream.Serialize(ZoneConnections);
		if (stream.Was_Error()) {
			return(false);
		}

		Dump_Mark(stream, "Map cells");
		stream.Serialize(count);
		if (stream.Was_Error()) {
			return(false);
		}

		result = true;
	}
	return(result);
}


/// <summary>
/// Lists the members the mouse handler holds.
/// </summary>
/// <param name="stream">The stream carrying the members.</param>
void MouseClass::Serialize(SaveStreamClass & stream)
{
	BASECLASS::Serialize(stream);
	// MouseShapes -- the cursor artwork and the table that drives it, both established by
	// One_Time.
	// MouseControl
	// IsSmall -- the cursor the player is looking at, which the input pass chooses again from
	// whatever lies beneath it.
	// CurrentMouseShape
	// NormalMouseShape
	// Timer
	// Frame
}


/// <summary>
/// Fetches the first shape frame used by a mouse cursor.
/// This routine is used to locate a mouse shape's animation within the combined mouse
/// shape file.
/// </summary>
/// <returns>Returns with the starting frame number of the mouse shape specified.</returns>
int MouseClass::Get_Mouse_Start_Frame(MouseType mouse) const
{
	return(Control_For(mouse).StartFrame);
}


/// <summary>
/// Fetches the number of animation frames for a mouse shape.
/// </summary>
/// <returns>Returns with the frame count of the mouse shape specified.</returns>
int MouseClass::Get_Mouse_Frame_Count(MouseType mouse) const
{
	return(Control_For(mouse).FrameCount);
}


/*
**	This array of structures is used to control the mouse animation
**	sequences.
*/
#define	HSMIN	MOUSE_HOTSPOT_MIN
#define	HSMAX	MOUSE_HOTSPOT_MAX
#define	HSCNR	MOUSE_HOTSPOT_CENTER

MouseClass::MouseStruct MouseClass::MouseControl[MOUSE_COUNT] = {
	{0,	1,	0,	1,	1,	HSMIN,	HSMIN},	// MOUSE_NORMAL
	{2,	1,	0,	-1,	-1,	HSCNR,	HSMIN},	// MOUSE_N
	{3,	1,	0,	-1,	-1,	HSMAX,	HSMIN},	// MOUSE_NE
	{4,	1,	0,	-1,	-1,	HSMAX,	HSCNR},	// MOUSE_E
	{5,	1,	0,	-1,	-1,	HSMAX,	HSMAX},	// MOUSE_SE
	{6,	1,	0,	-1,	-1,	HSCNR,	HSMAX},	// MOUSE_S
	{7,	1,	0,	-1,	-1,	HSMIN,	HSMAX},	// MOUSE_SW
	{8,	1,	0,	-1,	-1,	HSMIN,	HSCNR},	// MOUSE_W
	{9,	1,	0,	-1,	-1,	HSMIN,	HSMIN},	// MOUSE_NW
	{10,	1,	0,	-1,	-1,	HSCNR,	HSMIN},	// MOUSE_NO_N
	{11,	1,	0,	-1,	-1,	HSMAX,	HSMIN},	// MOUSE_NO_NE
	{12,	1,	0,	-1,	-1,	HSMAX,	HSCNR},	// MOUSE_NO_E
	{13,	1,	0,	-1,	-1,	HSMAX,	HSMAX},	// MOUSE_NO_SE
	{14,	1,	0,	-1,	-1,	HSCNR,	HSMAX},	// MOUSE_NO_S
	{15,	1,	0,	-1,	-1,	HSMIN,	HSMAX},	// MOUSE_NO_SW
	{16,	1,	0,	-1,	-1,	HSMIN,	HSCNR},	// MOUSE_NO_W
	{17,	1,	0,	-1,	-1,	HSMIN,	HSMIN},	// MOUSE_NO_NW
	{18,	13,	4,	-1,	-1,	HSCNR,	HSCNR},	// MOUSE_CAN_SELECT
	{31,	10,	4,	42,	10,	HSCNR,	HSCNR},	// MOUSE_CAN_MOVE
	{41,	1,	0,	52,	1,	HSCNR,	HSCNR},	// MOUSE_NO_MOVE
	{53,	5,	4,	63,	5,	HSCNR,	HSCNR},	// MOUSE_STAY_ATTACK
	{58,	5,	4,	63,	5,	HSCNR,	HSCNR},	// MOUSE_CAN_ATTACK
	{68,	5,	4,	73,	5,	HSCNR,	HSCNR},	// MOUSE_AREA_GUARD
	{78,	10,	4,	-1,	10,	HSCNR,	HSCNR},	// MOUSE_DESOLATOR_DEPLOY
	{88,	1,	0,	-1,	1,	HSCNR,	HSCNR},	// MOUSE_CURSOR_18
	{89,	10,	4,	100,	10,	HSCNR,	HSCNR},	// MOUSE_ENTER
	{99,	1,	0,	63,	1,	HSCNR,	HSCNR},	// MOUSE_NO_ENTER
	{110,	9,	4,	-1,	-1,	HSCNR,	HSCNR},	// MOUSE_DEPLOY
	{119,	1,	0,	-1,	-1,	HSCNR,	HSCNR},	// MOUSE_NO_DEPLOY
	{120,	9,	4,	-1,	-1,	HSCNR,	HSCNR},	// MOUSE_UNDEPLOY
	{129,	10,	4,	-1,	-1,	HSCNR,	HSCNR},	// MOUSE_SELL_BACK
	{139,	10,	4,	-1,	-1,	HSCNR,	HSCNR},	// MOUSE_SELL_UNIT
	{149,	1,	0,	-1,	-1,	HSCNR,	HSCNR},	// MOUSE_NO_SELL_BACK
	{150,	20,	4,	-1,	-1,	HSCNR,	HSCNR},	// MOUSE_GREPAIR
	{170,	20,	4,	-1,	-1,	HSCNR,	HSCNR},	// MOUSE_REPAIR
	{190,	1,	0,	-1,	-1,	HSCNR,	HSCNR},	// MOUSE_NO_REPAIR
	{191,	7,	0,	-1,	-1,	HSCNR,	HSCNR},	// MOUSE_WAYPOINT
	{199,	5,	0,	-1,	-1,	HSCNR,	HSCNR},	// MOUSE_DISGUISE
	{204,	5,	0,	-1,	-1,	HSCNR,	HSCNR},	// MOUSE_IVAN_BOMB
	{209,	5,	0,	-1,	-1,	HSCNR,	HSCNR},	// MOUSE_MIND_CONTROL
	{214,	5,	0,	-1,	-1,	HSCNR,	HSCNR},	// MOUSE_REMOVE_SQUID
	{219,	5,	0,	-1,	-1,	HSCNR,	HSCNR},	// MOUSE_CRUSH
	{224,	5,	0,	-1,	-1,	HSCNR,	HSCNR},	// MOUSE_SPY_TECH
	{229,	5,	0,	-1,	-1,	HSCNR,	HSCNR},	// MOUSE_SPY_POWER
	{234,	5,	0,	-1,	-1,	HSCNR,	HSCNR},	// MOUSE_CURSOR_2C
	{239,	10,	0,	-1,	-1,	HSCNR,	HSCNR},	// MOUSE_GI_DEPLOY
	{249,	10,	0,	-1,	-1,	HSCNR,	HSCNR},	// MOUSE_CURSOR_2E
	{259,	10,	0,	516,	-1,	HSCNR,	HSCNR},	// MOUSE_PARA_DROP
	{269,	10,	0,	-1,	-1,	HSCNR,	HSCNR},	// MOUSE_RALLY_POINT
	{356,	1,	0,	-1,	-1,	HSCNR,	HSCNR},	// MOUSE_CLOSE_WAYPOINT
	{279,	20,	4,	514,	1,	HSCNR,	HSCNR},	// MOUSE_LIGHTNING_STORM
	{299,	10,	0,	-1,	-1,	HSCNR,	HSCNR},	// MOUSE_DETONATE
	{309,	10,	4,	-1,	-1,	HSCNR,	HSCNR},	// MOUSE_DEMOLITIONS
	{319,	10,	4,	513,	1,	HSCNR,	HSCNR},	// MOUSE_NUCLEAR_BOMB
	{329,	10,	0,	-1,	-1,	HSCNR,	HSCNR},	// MOUSE_CURSOR_36
	{339,	6,	0,	-1,	-1,	HSCNR,	HSCNR},	// MOUSE_POWER
	{345,	1,	0,	-1,	-1,	HSCNR,	HSCNR},	// MOUSE_CURSOR_38
	{346,	5,	0,	-1,	-1,	HSCNR,	HSCNR},	// MOUSE_IRON_CURTAIN
	{357,	12,	0,	-1,	-1,	HSCNR,	HSCNR},	// MOUSE_CHRONOSPHERE
	{369,	15,	0,	-1,	-1,	HSCNR,	HSCNR},	// MOUSE_DISARM
	{384,	1,	0,	-1,	-1,	HSCNR,	HSCNR},	// MOUSE_DISALLOWED
	{385,	1,	0,	-1,	-1,	HSCNR,	HSCNR},	// MOUSE_SCROLL_COASTING
	{386,	1,	0,	-1,	-1,	HSCNR,	HSCNR},	// MOUSE_SCROLL_COASTING_N
	{387,	1,	0,	-1,	-1,	HSCNR,	HSCNR},	// MOUSE_SCROLL_COASTING_NE
	{388,	1,	0,	-1,	-1,	HSCNR,	HSCNR},	// MOUSE_SCROLL_COASTING_E
	{389,	1,	0,	-1,	-1,	HSCNR,	HSCNR},	// MOUSE_SCROLL_COASTING_SE
	{390,	1,	0,	-1,	-1,	HSCNR,	HSCNR},	// MOUSE_SCROLL_COASTING_S
	{391,	1,	0,	-1,	-1,	HSCNR,	HSCNR},	// MOUSE_SCROLL_COASTING_SW
	{392,	1,	0,	-1,	-1,	HSCNR,	HSCNR},	// MOUSE_SCROLL_COASTING_W
	{393,	1,	0,	-1,	-1,	HSCNR,	HSCNR},	// MOUSE_SCROLL_COASTING_NW
	{394,	10,	4,	-1,	-1,	HSCNR,	HSCNR},	// MOUSE_AREA_GUARD_2
	{404,	9,	4,	63,	5,	HSCNR,	HSCNR},	// MOUSE_CAN_ATTACK_2
	{413,	9,	4,	-1,	-1,	HSCNR,	HSCNR},	// MOUSE_LEAVE_BUILDING
	{422,	9,	4,	-1,	-1,	HSCNR,	HSCNR},	// MOUSE_INFANTRY_ABSORB
	{431,	1,	0,	-1,	-1,	HSCNR,	HSCNR},	// MOUSE_NO_MIND_CONTROL
	{432,	1,	0,	-1,	-1,	HSCNR,	HSCNR},	// MOUSE_NO_RALLY_POINT
	{433,	1,	0,	-1,	-1,	HSCNR,	HSCNR},	// MOUSE_CURSOR_4C
	{434,	1,	0,	-1,	-1,	HSCNR,	HSCNR},	// MOUSE_CURSOR_4D
	{435,	15,	4,	-1,	-1,	HSCNR,	HSCNR},	// MOUSE_BEACON
	{450,	10,	4,	-1,	1,	HSCNR,	HSCNR},	// MOUSE_FORCE_SHIELD
	{460,	10,	4,	-1,	-1,	HSCNR,	HSCNR},	// MOUSE_NO_FORCE_SHIELD
	{470,	10,	4,	-1,	-1,	HSCNR,	HSCNR},	// MOUSE_GENETIC_MUTATOR
	{480,	8,	4,	-1,	-1,	HSCNR,	HSCNR},	// MOUSE_AIR_STRIKE
	{488,	8,	4,	516,	-1,	HSCNR,	HSCNR},	// MOUSE_PSYCHIC_DOMINATOR
	{496,	8,	4,	515,	1,	HSCNR,	HSCNR},	// MOUSE_PSYCHIC_REVEAL
	{504,	8,	4,	512,	1,	HSCNR,	HSCNR},	// MOUSE_SPY_PLANE
};


std::vector<MouseClass::MouseStruct> MouseClass::CustomControl;
std::vector<std::string> MouseClass::CustomNames;
std::array<int, MOUSE_COUNT> MouseClass::StockReplacement;


// The stock cursors by name. The names are those of the Ares list of the original cursors, then others that earlier versions took.
static struct { char const * Name; MouseType Mouse; } const _StockNames[] = {
	{"Default", MOUSE_NORMAL}, {"MoveN", MOUSE_N}, {"MoveNE", MOUSE_NE}, {"MoveE", MOUSE_E},
	{"MoveSE", MOUSE_SE}, {"MoveS", MOUSE_S}, {"MoveSW", MOUSE_SW}, {"MoveW", MOUSE_W},
	{"MoveNW", MOUSE_NW}, {"NoMoveN", MOUSE_NO_N}, {"NoMoveNE", MOUSE_NO_NE}, {"NoMoveE", MOUSE_NO_E},
	{"NoMoveSE", MOUSE_NO_SE}, {"NoMoveS", MOUSE_NO_S}, {"NoMoveSW", MOUSE_NO_SW}, {"NoMoveW", MOUSE_NO_W},
	{"NoMoveNW", MOUSE_NO_NW}, {"Select", MOUSE_CAN_SELECT}, {"Move", MOUSE_CAN_MOVE}, {"NoMove", MOUSE_NO_MOVE},
	{"Attack", MOUSE_STAY_ATTACK}, {"AttackOutOfRange", MOUSE_CAN_ATTACK}, {"DesolatorDeploy", MOUSE_DESOLATOR_DEPLOY},
	{"Enter", MOUSE_ENTER}, {"NoEnter", MOUSE_NO_ENTER}, {"Deploy", MOUSE_DEPLOY}, {"NoDeploy", MOUSE_NO_DEPLOY},
	{"Sell", MOUSE_SELL_BACK}, {"SellUnit", MOUSE_SELL_UNIT}, {"NoSell", MOUSE_NO_SELL_BACK}, {"Repair", MOUSE_GREPAIR},
	{"EngineerRepair", MOUSE_REPAIR}, {"NoRepair", MOUSE_NO_REPAIR}, {"Disguise", MOUSE_DISGUISE},
	{"IvanBomb", MOUSE_IVAN_BOMB}, {"MindControl", MOUSE_MIND_CONTROL}, {"RemoveSquid", MOUSE_REMOVE_SQUID},
	{"Crush", MOUSE_CRUSH}, {"SpyTech", MOUSE_SPY_TECH}, {"SpyPower", MOUSE_SPY_POWER}, {"GIDeploy", MOUSE_GI_DEPLOY},
	{"Paradrop", MOUSE_PARA_DROP}, {"LightningStorm", MOUSE_LIGHTNING_STORM}, {"Detonate", MOUSE_DETONATE},
	{"Demolish", MOUSE_DEMOLITIONS}, {"Nuke", MOUSE_NUCLEAR_BOMB}, {"Power", MOUSE_POWER},
	{"IronCurtain", MOUSE_IRON_CURTAIN}, {"Chronosphere", MOUSE_CHRONOSPHERE}, {"Disarm", MOUSE_DISARM},
	{"Disallowed", MOUSE_DISALLOWED}, {"AttackMove", MOUSE_CAN_ATTACK_2}, {"InfantryAbsorb", MOUSE_INFANTRY_ABSORB},
	{"NoMindControl", MOUSE_NO_MIND_CONTROL}, {"Beacon", MOUSE_BEACON}, {"ForceShield", MOUSE_FORCE_SHIELD},
	{"NoForceShield", MOUSE_NO_FORCE_SHIELD}, {"GeneticMutator", MOUSE_GENETIC_MUTATOR}, {"AirStrike", MOUSE_AIR_STRIKE},
	{"PsychicDominator", MOUSE_PSYCHIC_DOMINATOR}, {"PsychicReveal", MOUSE_PSYCHIC_REVEAL}, {"SpyPlane", MOUSE_SPY_PLANE},

	{"Normal", MOUSE_NORMAL}, {"Guard", MOUSE_AREA_GUARD}, {"Undeploy", MOUSE_UNDEPLOY}, {"GRepair", MOUSE_GREPAIR},
	{"Demolitions", MOUSE_DEMOLITIONS}, {"LeaveBuilding", MOUSE_LEAVE_BUILDING}, {"Absorb", MOUSE_INFANTRY_ABSORB}
};


static MouseType Stock_Cursor(char const * name)
{
	for (auto const & entry : _StockNames) {
		if (strcmpi(entry.Name, name) == 0) {
			return(entry.Mouse);
		}
	}
	return((MouseType)-1);
}


MouseClass::MouseStruct const & MouseClass::Control_For(MouseType mouse)
{
	if ((unsigned)mouse >= MOUSE_COUNT) {
		unsigned const index = (unsigned)mouse - MOUSE_COUNT;
		if (index < CustomControl.size()) {
			return(CustomControl[index]);
		}
		return(MouseControl[MOUSE_NORMAL]);
	}
	int const replacement = StockReplacement[mouse];
	return(replacement > 0 ? CustomControl[replacement - 1] : MouseControl[mouse]);
}


// Yuri's Revenge shows only the first frame of a few cursors that have more; under
// Ares rules those play through, as Ares does.
int MouseClass::Frame_Rate(MouseType mouse)
{
	if ((unsigned)mouse < MOUSE_COUNT && StockReplacement[mouse] > 0) {
		return(Control_For(mouse).FrameRate);
	}

	switch (mouse) {
		case MOUSE_PARA_DROP:
		case MOUSE_CHRONOSPHERE:
		case MOUSE_IRON_CURTAIN:
		case MOUSE_DETONATE:
		case MOUSE_IVAN_BOMB:
		case MOUSE_CURSOR_36:
			if (Are_Ares_Rules()) {
				return(4);
			}
			break;

		default:
			break;
	}
	return(Control_For(mouse).FrameRate);
}


MouseType MouseClass::Rules_Cursor(char const * name, MouseType fallback)
{
	for (size_t index = 0; index < CustomNames.size(); index++) {
		if (strcmpi(CustomNames[index].c_str(), name) == 0) {
			return((MouseType)(MOUSE_COUNT + (int)index));
		}
	}
	return(fallback);
}


/// <summary>
/// Fetches the cursor a rules file names. A cursor defined in [MouseCursors] wins over a stock cursor
/// of the same name.
/// </summary>
/// <returns>Returns with the cursor, or -1 when the name is neither defined nor a stock cursor.</returns>
MouseType MouseClass::Find_Cursor(char const * name)
{
	if (name == NULL || name[0] == '\0') {
		return((MouseType)-1);
	}

	MouseType const defined = Rules_Cursor(name, (MouseType)-1);
	if (defined != (MouseType)-1) {
		return(defined);
	}

	return(Stock_Cursor(name));
}


MouseType MouseClass::Infantry_Heal_Cursor(void)
{
	static char const * const NAME = "InfantryHeal";
	MouseType const named = Find_Cursor(NAME);
	if (named != (MouseType)-1) {
		return(named);
	}
	MouseStruct const fallback = {355, 1, 0, -1, 1, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_CENTER};
	CustomNames.push_back(NAME);
	CustomControl.push_back(fallback);
	return((MouseType)(MOUSE_COUNT + (int)CustomNames.size() - 1));
}


/// <summary>
/// Reads the [MouseCursors] section. Each entry is Name=Frame,Count,Interval,MiniFrame,MiniCount,
/// HotSpotX,HotSpotY, where the hot spot is Left, Center or Right and Top, Middle or Bottom. A
/// MiniFrame below zero means the cursor has no small version. An entry that is already defined is
/// replaced, and one that does not parse is skipped.
/// </summary>
void MouseClass::Read_Cursors(CCINIClass const & ini)
{
	static char const * const SECTION = "MouseCursors";
	int const count = ini.Entry_Count(SECTION);
	for (int index = 0; index < count; index++) {
		char const * name = ini.Get_Entry(SECTION, index);
		std::string const value = ini.Get_String(SECTION, name);

		int numbers[5] = {0, 1, 0, -1, 1};
		char hot_x[16] = "Center";
		char hot_y[16] = "Middle";
		int const found = sscanf(value.c_str(), " %d , %d , %d , %d , %d , %15[A-Za-z] , %15[A-Za-z]", &numbers[0], &numbers[1], &numbers[2], &numbers[3], &numbers[4], hot_x, hot_y);
		if (found < 2 || numbers[0] < 0 || numbers[1] < 1) {
			DebugString("[%s] %s=%s does not give a frame and a count; skipped.\n", SECTION, name, value.c_str());
			continue;
		}

		MouseStruct control;
		control.StartFrame = numbers[0];
		control.FrameCount = numbers[1];
		control.FrameRate = found >= 3 ? numbers[2] : 0;
		control.SmallFrame = found >= 4 ? numbers[3] : -1;
		control.SmallCount = found >= 5 ? numbers[4] : 1;
		control.X = strcmpi(hot_x, "Left") == 0 ? MOUSE_HOTSPOT_MIN : (strcmpi(hot_x, "Right") == 0 ? MOUSE_HOTSPOT_MAX : MOUSE_HOTSPOT_CENTER);
		control.Y = strcmpi(hot_y, "Top") == 0 ? MOUSE_HOTSPOT_MIN : (strcmpi(hot_y, "Bottom") == 0 ? MOUSE_HOTSPOT_MAX : MOUSE_HOTSPOT_CENTER);

		MouseType const known = Rules_Cursor(name, (MouseType)-1);
		if (known != (MouseType)-1) {
			CustomControl[known - MOUSE_COUNT] = control;
			continue;
		}
		CustomNames.push_back(name);
		CustomControl.push_back(control);

		// Defining a stock cursor changes it wherever the game shows it, except the plain pointer, which Ares does not let a mod change.
		MouseType const stock = Stock_Cursor(name);
		if (stock != (MouseType)-1 && stock != MOUSE_NORMAL) {
			StockReplacement[stock] = (int)CustomControl.size();
		}
	}
}
