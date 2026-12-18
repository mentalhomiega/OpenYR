/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// The table of the debug console's actions (docs/INGAME_UI.md, "Debug console"). The console and the tests read it, so adding a
// cheat to the console is one row in debugactions.cpp.

#pragma once

#include <span>
#include <string>


// The tabs of the debug console, in the order they are shown.
enum class DebugTab
{
	GENERAL,
	COMBAT,
	SUPERWEAPONS,
	SPAWNER,
	AI,
	COUNT
};


enum class DebugActionKind
{
	SWITCH,		// Is_On says whether it is on; Run(1) turns it on and Run(0) off.
	BUTTON,		// Run(Argument) does it once.
	CHOICE		// Value gives the number it holds; Run(number) sets it, from the Choices or in steps of one.
};


// One row of the table. Rows of one tab with the same Group stand under one heading, in the order the table lists them.
struct DebugAction
{
	char const * Id;				// Stable, for autotests: no two rows share it.
	DebugTab Tab;
	char const * Group;
	char const * Label;
	char const * Tip;
	DebugActionKind Kind;
	bool Wide;						// Takes a whole row of the window, not half.
	bool Confirm;					// The console asks before it runs.
	int Argument;					// What a button passes to Run.
	std::span<int const> Choices;	// The numbers a choice offers as buttons, and the range it holds.
	bool (*Is_On)(void);			// Switches only.
	void (*Run)(int);
	int (*Value)(void);				// Choices only.
	std::string (*Text)(int);		// Choices only: the words for a value, or null for the value and an x.
	int (*Top)(void);				// Choices only: the highest value, or null for the highest of the Choices.
	bool No_Presets;				// Choices only: no row of buttons, one for each of the Choices.
	bool No_Stepper;				// Choices only: no minus and plus buttons.
};


std::span<DebugAction const> Debug_Actions(void);

// The row with the id, or null.
DebugAction const * Debug_Action_Find(char const * id);

char const * Debug_Tab_Label(DebugTab tab);
