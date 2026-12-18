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
	bool Presets = true;			// A choice shows a button for each of its values.
	bool Stepper = true;			// A choice shows minus and plus buttons.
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


// One entry of a tab's list: the number the tab's code knows it by, the name shown and the line under it.
struct DebugListEntry
{
	int Id = 0;
	std::string Label;
	std::string Detail;
	bool StopBuild = false;			// An AI row: the player's building is stopped.
	bool StopAttack = false;
};


// One shown entry of the list's page, and the slot of the cameo sheet that holds its picture.
struct DebugViewRow
{
	int Id = 0;
	int Slot = 0;
	std::string Label;
	std::string Detail;
	bool StopBuild = false;
	bool StopAttack = false;

	bool operator==(DebugViewRow const &) const = default;
};


// The page of a tab's list that is shown. A tab without a list has Shown false.
struct DebugViewList
{
	bool Shown = false;
	std::string Title;
	std::vector<DebugViewRow> Rows;
	std::string PageText;			// "1 / 3".
	bool Ai = false;				// The rows are computer players, shown with their own switches.
	std::string Empty;				// What to say when the list has no row.
	bool Searchable = false;
	std::string Search;				// What the search box holds.
	bool Typing = false;			// Keys go to the search box.
	int Count = 0;					// Rows.size(), for the document's slots.
	bool Paged = false;

	bool operator==(DebugViewList const &) const = default;
};


struct DebugView
{
	DebugViewList List;
	std::vector<DebugViewTab> Tabs;
	std::vector<DebugViewGroup> Groups;
	std::string Active;				// "Active: ..." line of the footer, or the answer to the last click on a list.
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
// (Text is the id of a choice, Value the number or the step), "yes" and "no" (answer a confirmation), "alloff" (Reset All),
// "page" (Value is 1 or -1), "pick" (Value is the id of a list entry), "search" (starts typing in the search box), "aibuild", "aiattack" and "aigive" (Value is the id of a computer player's row) and "close". Returns false for a name it does not know.
bool Debug_Console_Act(std::string const & name, int value, std::string const & text);

// The number of entries of a list the window shows at once, and the size of a cameo in the sheet the window draws them on.
constexpr int DEBUG_LIST_SLOTS = 8;
constexpr int DEBUG_AI_SLOTS = 4;
constexpr int DEBUG_CAMEO_WIDTH = 64;
constexpr int DEBUG_CAMEO_HEIGHT = 48;

// What the game gives the console for the tab's list. They are defined in debuglists.cpp; a test supplies its own.
std::vector<DebugListEntry> Debug_List_Entries(DebugTab tab, std::string const & search);
void Debug_List_Draw(DebugTab tab, int id, class Surface & surface, class Point2D const & at);
std::string Debug_List_Pick(DebugTab tab, int id);

// The AI tab's row controls: what is "build", "attack" or "give", and the id of the row's entry. Returns the answer for the footer.
std::string Debug_Ai_Act(std::string const & what, int id);

// The search box of the Unit spawner tab. Keys go to it from a click on it until Enter, Escape or another click; Debug_Console_Type
// takes one character and Debug_Console_Backspace removes the last.
bool Debug_Console_Typing(void);
void Debug_Console_Type(int character);
void Debug_Console_Backspace(void);
void Debug_Console_End_Typing(void);
std::string const & Debug_Console_Search(void);

// Gives the console a window event while it has the keys. True when it used the event.
bool Debug_Console_Take(struct WindowEvent const & event);

// Puts the text in the footer in place of the "Active:" line until the next click on the window.
void Debug_Console_Say(std::string const & text);

// The names of the switches that are on, and the multiplier when it is not 1, as the footer lists them.
std::string Debug_Console_Active_Text(void);
