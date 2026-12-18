/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// The debug console's unit spawner (docs/INGAME_UI.md, "Debug console"): what the list is filtered to, who gets the objects, how
// many, and the type that waits for a click on the map. Debug_Spawn_Owner_Count, Debug_Spawn_Owner_Name and Debug_Spawn_Click are
// the game's part and are defined in debuglists.cpp.

#pragma once

#include <string>


enum class DebugSpawnFilter
{
	ALL,
	INFANTRY,
	VEHICLES,
	AIRCRAFT,
	SHIPS,
	BUILDINGS,
	COUNT
};


DebugSpawnFilter Debug_Spawn_Filter(void);
void Debug_Spawn_Set_Filter(int filter);
char const * Debug_Spawn_Filter_Label(int filter);

// The owner as a number: 0 is the player, and 1 and up are the other houses in the game's order, neutral among them.
int Debug_Spawn_Owner(void);
void Debug_Spawn_Set_Owner(int owner);
int Debug_Spawn_Owner_Count(void);
std::string Debug_Spawn_Owner_Name(int owner);

int Debug_Spawn_Count(void);
void Debug_Spawn_Set_Count(int count);

// The type that the next click on the map places, as the list's entry id, or -1 when no click places.
int Debug_Spawn_Armed(void);
void Debug_Spawn_Arm(int entry);

// Ends the placing. True when it was on, so that the key or the click that ended it is not used for anything else.
bool Debug_Spawn_Cancel(void);

// Places the armed type on the map cell and the cells around it, as many as the count says and the ground allows, and says what
// happened or why not in the console's footer. True when the click was used.
bool Debug_Spawn_Click(int cell_x, int cell_y);

// Forgets the filter, the owner, the count and the armed type, as a new game does.
void Debug_Spawn_Reset(void);
