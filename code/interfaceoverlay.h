/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-only
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
// Adapted from Phobos (https://github.com/Phobos-developers/Phobos), GPL-3.0-only.
#pragma once

#include <array>

class BuildingTypeClass;
class ObjectClass;
class SuperWeaponTypeClass;
class Surface;

// Draws the structure that waits to be placed over the grid under the pointer, when the rules and the player's file ask for it.
void Draw_Placement_Preview(void);

// The translucency bits that the rules add to the placement grid.
int Placement_Grid_Flags(void);

// Draws the ranges of the player's designators for the superweapon being aimed, and of the inhibitors the player can see.
void Draw_Designator_Ranges(SuperWeaponTypeClass const & type);

// Draws the ranges of the player's power plant enhancers that are near the pointer and work on the structure being placed.
void Draw_Enhancer_Ranges(BuildingTypeClass const & type);

// Draws the length of the match at the top right of the map, when the player's file asks for it.
void Draw_Game_Time(Surface & surface);

// Draws how far each tab's production is onto the classic sidebar, with the shapes TAB00PP.SHP to TAB03PP.SHP.
// It is called on every frame, as the tab buttons draw over the bars when they change. GONE asks for the sidebar to be
// drawn again without the bar that ended, and MOVED for the new bars to be shown.
enum class ProgressChange {NONE, MOVED, GONE};
ProgressChange Draw_Producing_Progress(Surface & sidebar);

// The shape frame of each tab's bar as last drawn, or -1 for none.
std::array<int, 4> const & Producing_Progress_Frames(void);

// Shows the tab a selected structure names or builds from, and has a selected object flash.
void Object_Was_Selected(ObjectClass & object);
