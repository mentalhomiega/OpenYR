/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include <vector>

// The layout of the superweapon sidebar (Phobos SuperWeaponSidebar): superweapon cameos in columns at the
// left of the screen. This unit holds only the arithmetic, so a test can check it without the game.

int const SUPERBAR_CAMEO_WIDTH = 60;
int const SUPERBAR_CAMEO_HEIGHT = 48;

// The [Sidebar] keys of uimd.ini that shape the columns.
struct SuperBarLayoutType
{
	bool Pyramid = true;	// SuperWeaponSidebar.Pyramid
	int Interval = 0;		// SuperWeaponSidebar.Interval: pixels between columns
	int LeftOffset = 0;		// SuperWeaponSidebar.LeftOffset: pixels from a column's left edge to its cameos
	int CameoHeight = 48;	// SuperWeaponSidebar.CameoHeight: pixels from one cameo's top to the next
	int Max = 0;			// SuperWeaponSidebar.Max: most cameos in the first column; 0 fills the height
	int MaxColumns = 0;		// SuperWeaponSidebar.MaxColumns: most columns; 0 fills the width
};

// Where one cameo goes. X and Y are the cameo's corner relative to the top left of the column area.
struct SuperBarPlace
{
	int Column;
	int Row;
	int X;
	int Y;
};

// The most cameos the first column holds in an area of this height: Max, held to what the height fits, or
// the height's rows when Max is 0. Never less than one.
int Super_Bar_Rows(SuperBarLayoutType const & layout, int area_height);

// The most columns an area of this width holds, held to MaxColumns when that is set. Never less than one.
int Super_Bar_Columns(SuperBarLayoutType const & layout, int area_width);

// How many cameos the column at the index holds: every column holds the first column's count in a
// rectangle, and one fewer than the column before it in a pyramid, down to none.
int Super_Bar_Column_Capacity(SuperBarLayoutType const & layout, int rows, int column);

// The places of up to count cameos, filled column by column from the first. A cameo that does not fit in
// the columns the area allows has no place, so the list may be shorter than count.
std::vector<SuperBarPlace> Super_Bar_Places(SuperBarLayoutType const & layout, int count, int area_width, int area_height);

// The index of the place whose cameo covers the point, in the same coordinates as the places, or -1. Where
// cameos overlap, the earlier one wins.
int Super_Bar_Hit(std::vector<SuperBarPlace> const & places, int x, int y);

// The width and height of the area the places cover, from the column area's top left.
void Super_Bar_Extent(std::vector<SuperBarPlace> const & places, int & width, int & height);
