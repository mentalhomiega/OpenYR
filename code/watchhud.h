/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// The state of the spectator interface: the page of the table, the menus and what the parts measure (docs/INGAME_UI.md,
// "Spectator view"). code/ui/hud/uihudwatch.cpp draws it.

#pragma once

#include "hudlayout.h"
#include "point.h"
#include "watchtable.h"

enum class WatchMenu
{
	NONE,
	PAGES,		// The list of pages under the picker.
	VIEWS		// The list of views under the minimap.
};

// Brings the parts' sizes up to date. Called before each interface pass, after the figures are read.
void Watch_Hud_Update(void);

// Closes the open menu when a mouse button goes down outside it, at a point in frame pixels.
void Watch_Hud_Note_Press(Point2D const & point);

HudWatchInput const & Watch_Hud_Input(void);

// The page shown, kept in RA2MD.INI. False, with nothing changed, for a person who does not watch.
WatchPage Watch_Hud_Page(void);
bool Watch_Hud_Set_Page(WatchPage page);

// Opens the menu, or closes it when it is open.
WatchMenu Watch_Hud_Menu(void);
void Watch_Hud_Toggle_Menu(WatchMenu menu);

WatchTableSize const & Watch_Hud_Table(void);
int Watch_Hud_Top_Row(void);
void Watch_Hud_Scroll(int rows);

// The part of the list of views that the open menu shows: the whole map, then the players.
int Watch_Hud_View_Rows(void);
int Watch_Hud_Top_View(void);
void Watch_Hud_Scroll_Views(int rows);
