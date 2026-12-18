/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// What the debug console window shows and does (docs/INGAME_UI.md, "Debug console"): which tab is up, the rows the table gives it,
// the state each row shows, and what a click on a row does. The window's document only draws the view and queues the clicks.

#pragma once

#include "debugactions.h"

#include <string>
#include <vector>


struct DebugViewTab
{
	int Index = 0;
	std::string Label;
	bool Active = false;

	bool operator==(DebugViewTab const &) const = default;
};


// One preset button of a choice row.
struct DebugViewChoice
{
	int Value = 0;
	std::string Label;
	bool On = false;

	bool operator==(DebugViewChoice const &) const = default;
};


// One row of the shown tab. Kind is "switch", "button" or "choice". A switch says ON or OFF in State, and so does the position of
// the lit half of its badge, so that the state never shows by colour alone.
struct DebugViewItem
{
	std::string Id;
	std::string Label;
	std::string Tip;
	std::string Kind;
	std::string State;
	bool On = false;
	bool Wide = false;
	bool Asking = false;			// The console waits for a yes to this button.
	int Value = 0;
	std::string ValueText;
	std::vector<DebugViewChoice> Choices;

	bool operator==(DebugViewItem const &) const = default;
};


struct DebugViewGroup
{
	std::string Title;
	std::vector<DebugViewItem> Items;

	bool operator==(DebugViewGroup const &) const = default;
};


struct DebugView
{
	std::vector<DebugViewTab> Tabs;
	std::vector<DebugViewGroup> Groups;
	std::string Active;				// "Active: ..." line of the footer.
	std::string Question;			// The question of a confirmation, or empty.

	bool operator==(DebugView const &) const = default;
};


// Is the window open? It is open only while Debug_Mode_Active() holds, and every game start closes it.
bool Debug_Console_Open(void);

// Opens the window, or closes it when it is open. Opening does nothing unless Debug_Mode_Active().
void Debug_Console_Toggle(void);
void Debug_Console_Close(void);

DebugTab Debug_Console_Tab(void);
void Debug_Console_Set_Tab(DebugTab tab);

// Where the window's top left corner is, in frame pixels, and where the player last put it. The place is kept for the session,
// not for a game. It is -1,-1 until the window is first placed.
void Debug_Console_Place(int & x, int & y);
void Debug_Console_Move(int x, int y);

// The box the window covers, in frame pixels, as the window reports it each frame; empty while it is closed. The map takes no click
// inside it.
void Debug_Console_Set_Cover(int x, int y, int width, int height);
bool Debug_Console_Covers(int x, int y);

// The tab's rows as the window shows them, with the state of each now.
DebugView Debug_Console_View(void);

// Does what a click on the window queued: "show" (Value is the tab number), "run" (Text is an action id), "choose" and "step"
// (Text is the id of a choice, Value the number or the step), "yes" and "no" (answer a confirmation), "alloff" (Reset All) and
// "close". Returns false for a name it does not know.
bool Debug_Console_Act(std::string const & name, int value, std::string const & text);

// The names of the switches that are on, and the multiplier when it is not 1, as the footer lists them.
std::string Debug_Console_Active_Text(void);
