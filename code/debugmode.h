/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include <string>

class HouseClass;
class ObjectClass;
class TechnoClass;


// The tester debug cheats. The first seven are toggles, switched with Debug_Cheat_Toggle(). The
// rest run once each, through Debug_Cheat_Run(). A toggle is on only while Debug_Mode_Active()
// holds, and the on state is kept only for the current game: a new game or a loaded save starts
// with every cheat off.
enum class DebugCheat
{
	INFINITE_MONEY,
	UNLOCK_ALL,
	INSTANT_BUILD,
	REVEAL_MAP,
	FULL_POWER,
	INVULNERABLE_UNITS,
	FAST_FORWARD,
	WIN_MISSION,
	LOSE_MISSION,
	CHARGE_SUPERWEAPONS,
	HEAL_SELECTED,
	PROMOTE_SELECTED,
	DESTROY_SELECTED,
	COUNT
};


// Is the Debug mode setting on in a single-player game (campaign or skirmish)? Multiplayer,
// network and playback games never pass.
bool Debug_Mode_Active(void);

// Is the cheat on while Debug mode is active?
bool Debug_Cheat_Active(DebugCheat cheat);

// Is the cheat on and the house the player's? The cheats act on the player's house only.
bool Debug_Cheat_Active_For(DebugCheat cheat, HouseClass const * house);

// Does the invulnerable cheat block damage to this object? Destroy_Despite_Cheat is not blocked on the object it removes.
bool Debug_Blocks_Damage(ObjectClass const * object);

// Destroys an object with a hit as large as its strength, whatever protects it, the invulnerable cheat included.
void Destroy_Despite_Cheat(ObjectClass * object);

// Turns a toggle cheat on or off and shows the result on screen. Does nothing unless Debug_Mode_Active().
void Debug_Cheat_Toggle(DebugCheat cheat);

// Puts a toggle cheat in the given state, as Debug_Cheat_Toggle does when that changes it. Does nothing when it already is.
void Debug_Cheat_Set(DebugCheat cheat, bool on);

// Runs a one-shot cheat (win, lose or charge superweapons) and shows it on screen. Does nothing unless
// Debug_Mode_Active().
void Debug_Cheat_Run(DebugCheat cheat);

// Raises the house's credits to the infinite money floor when the cheat is on for that house.
void Debug_Top_Up_Credits(HouseClass * house);

// The factor the player's units' damage is multiplied by, from 1 to DEBUG_DAMAGE_MULTIPLIER_MAX. It is 1 unless Debug_Mode_Active().
int const DEBUG_DAMAGE_MULTIPLIER_MAX = 100;
int Debug_Damage_Multiplier(void);
void Debug_Damage_Multiplier_Set(int multiplier);

// The damage a hit from source does: the damage given, multiplied when the source is the player's and the multiplier is above 1.
int Debug_Scaled_Damage(TechnoClass const * source, int damage);

// Gives the player credits. Does nothing unless Debug_Mode_Active().
void Debug_Add_Credits(int amount);

// The debug console's AI controls. A computer house that is stopped does not start production, or does not start attacks (no new
// attack teams, no new targets for its objects and no superweapon strikes). Both are false unless Debug_Mode_Active().
bool Debug_Ai_Stopped(HouseClass const * house, bool attacking);
bool Debug_Is_Computer(HouseClass const * house);
bool Debug_Ai_Is_Stopped(HouseClass const * house, bool attacking);
void Debug_Ai_Set(HouseClass * house, bool attacking, bool on);
void Debug_Ai_Stop_All(void);
void Debug_Ai_Clear(void);
int Debug_Ai_Count(bool attacking);

// Gives any house credits, and says so. Does nothing unless Debug_Mode_Active().
std::string Debug_House_Name(HouseClass const * house);
void Debug_Give_Credits(HouseClass * house, int amount);

// Uncovers the player's map once, as a reveal action does; it stays uncovered.
void Debug_Reveal_Map_Once(void);

// Restores every object of the player and the player's allies to full strength, and makes every trainable object of the player elite.
void Debug_Heal_All(void);
void Debug_Promote_All(void);

// Turns every toggle cheat off and the damage multiplier back to 1, and shows one message for all of them.
void Debug_Cheats_Off(void);

// Turns every cheat off and clears the record of which cheats were used. Call this when a game
// starts or loads.
void Debug_Cheats_Reset(void);

// Is a game running with Debug mode on, so that the debug console can open? The settings' Debug tab offers its button only then.
bool Debug_Console_Available(void);

// Sets the Debug mode setting. Turning it off turns every cheat off.
void Debug_Mode_Set(bool on);
