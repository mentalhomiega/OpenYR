/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "point.h"
#include "rect.h"

class Surface;

// The Phobos superweapon sidebar: the local player's superweapon cameos in columns at the left of the screen,
// drawn over the map in both the classic and the modern interface. It does nothing until uimd.ini sets
// SuperWeaponSidebar=yes in [Sidebar]. The layout arithmetic is in superbarlayout.h.

// Is the column on for this game: uimd.ini enabled it, a game is running and the sidebar is open?
bool Super_Bar_Enabled(void);

// Does the player see the cameos now: the column is on and the player has not hidden it?
bool Super_Bar_Shown(void);

// Hides the cameos, or shows them again. Only the toggle button stays while they are hidden.
void Super_Bar_Toggle(void);

// Draws the column and its toggle button onto the frame for this tick. Does nothing while the column is off.
void Super_Bar_Draw(Surface & surface);

// Draws the name of the cameo under the mouse. Call it after the messages, so the label is not covered by them.
void Super_Bar_Draw_Hover(Surface & surface);

// Does the column or its toggle button cover this screen point, so the map must not take a click there?
bool Super_Bar_Blocks_Point(Point2D const & screen_point);

// Fires the superweapon at the place (0 for the first) of the column's list, as a click on its cameo does.
// A place with no weapon does nothing.
void Super_Bar_Fire(int place);

// Puts the column's mouse gadget in the screen's button list, or takes it out. The sidebar calls this as it
// opens and closes.
void Super_Bar_Activate(bool on);

// The screen point at the middle of the cameo at the place, or of the toggle button for place -1, as drawn
// in the last frame. Returns false when nothing is drawn there.
bool Super_Bar_Center(int place, Point2D & center);

// The screen rectangle of the name printed for the cameo at the place while the mouse is over it, or an empty rectangle for
// a place with no cameo or no name. The name stays clear of the messages and the ShowFPS counts.
Rect Super_Bar_Label_Rect(int place);

// The screen row the column starts at, or -1 while the column draws nothing.
int Super_Bar_Top(void);

// The screen column just right of the column as drawn this frame (its toggle button included), or -1 while nothing is drawn.
int Super_Bar_Right(void);

// The gap between the column and the text beside it.
int const SUPERBAR_TEXT_GAP = 4;

// The left edge of top-left text (messages, ShowFPS counts) for a stock left edge: the stock edge while the column draws
// nothing, else just right of the column when that is further right.
int Super_Bar_Text_Left(int stock_left);

// The weapons the column lists for the local player, in order, as the autotests read them.
int Super_Bar_Count(void);
int Super_Bar_Weapon_At(int place);
