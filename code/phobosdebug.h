/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
// Parts adapted from Phobos (https://github.com/Phobos-developers/Phobos), GPL-3.0-only.

#pragma once

class TechnoClass;
class Coord;


/*
 * The tools for mod makers that Phobos gives a hotkey each. They only show and write things and leave the game's state alone. They
 * work in a game without other players, since an object's numbers would tell more about an opponent than the game shows.
 */

// Turns the numbers over damaged and repaired objects on or off.
void Toggle_Damage_Numbers(void);

// Shows an amount of damage over its target, a negative one being a repair. Nothing shows while the numbers are off.
enum class DamageNumberType {
	OBJECT,
	SHIELD,
	PROJECTILE,
};
void Show_Damage_Number(int damage, DamageNumberType type, void const * target, Coord const & coord);

// Writes what the object under the mouse, or else the last selected one, is doing to the debug log and the message list.
void Dump_Object_Info(void);

// Turns the stepping mode on or off, in which the game stands still between two Step_Frames, and lets that many frames run.
void Toggle_Frame_Step(void);
void Step_Frames(int count);

// Does the game stand still for the stepping mode? It does not while a menu is open.
bool Is_Frame_Step_Waiting(void);

// Ends the stepping mode and the numbers, for the next scenario.
void Reset_Debug_Tools(void);

// Writes the local variables of the scenario to locals.ini and the global ones to globals.ini in the user folder, in a section named
// after the scenario's file. Other sections stay.
void Save_Variables_To_Files(void);
