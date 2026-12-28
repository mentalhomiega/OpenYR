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
#include "rect.h"
#include "watchtable.h"

#include <string>
#include <vector>

enum class WatchMenu
{
	NONE,
	PAGES,		// The list of pages under the picker.
	VIEWS		// The list of views under the minimap.
};

// The buttons of a replay, left to right. TIME asks for the time to go to, and cancels while a skip runs.
enum class WatchSkip
{
	BACK,
	ONE,
	FIVE,
	TIME,
	COUNT
};

struct WatchSkipButton
{
	WatchSkip Skip;
	char const * Name;
	char const * Label;
	Rect Box;			// In frame pixels.
};

// The lengths of a button and of the gap to the next one, in frame pixels at a HUD size of 100.
constexpr int WATCH_SKIP_BUTTON_WIDTH = 58;
constexpr int WATCH_SKIP_BUTTON_GAP = 4;

// The room for the time played and for the length of the match, at the ends of a replay's timeline.
constexpr int WATCH_TIMELINE_SIDE = 56;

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

// The buttons shown: none outside a replay, once a live match has ended, or in a frame too narrow for them. The last is the last
// to go, and a live match has none that goes back.
std::vector<WatchSkipButton> Watch_Skip_Buttons(void);
void Watch_Hud_Press_Skip(WatchSkip skip);

// The timeline of a recording, which a click or a drag sends to another moment. Its track is an empty rectangle, in frame pixels,
// while there is none: outside a replay, in a match watched live and in a frame too narrow for it.
Rect Watch_Timeline_Track(void);

// Takes the marker in hand at the mouse, which it then follows, and lets it go at the moment it is over.
void Watch_Timeline_Grab(void);
void Watch_Timeline_Drop(void);

// The time of the match the marker is held over, or the mouse points at. -1 for neither.
int Watch_Timeline_Held(void);
int Watch_Timeline_Pointed(void);

// The tooltip of a part of the spectator interface, or NULL when the region is none of its own.
char const * Watch_Hud_Tip(unsigned id);
bool Is_Watch_Hud_Tip(unsigned id);
