/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// The campaign missions the player has won, kept in MissionProgress.ini of the user folder as the file names of the won maps.

#pragma once


/// Whether the mission list shows its progress: the player's Mission progress setting, or a mod's [Missions] Progress= over it.
bool UI_Mission_Progress_In_Force(void);

/// Whether the player has won the campaign mission that starts with this map file.
bool UI_Mission_Is_Won(char const * map_file);

/// Records a won campaign mission, by the file name of its map, and writes the record.
void UI_Mission_Won(char const * map_file);

/// Clears the record of won missions, and the file. For test scripts.
void UI_Mission_Progress_Forget(void);
