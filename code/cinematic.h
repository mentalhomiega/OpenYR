/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// A cinematic is a campaign map the player only watches, such as a mod's epilogue (an [Epilogues] entry of the mod's
// INI\MissionGroups.ini with no movie). It loads through the scenario path of a campaign mission, with the briefing,
// the sidebar and the player's input left out. Esc, a click, or the map's own win or lose ends it and returns to the
// Movies & Credits menu: no score screen, no result, no saved progress.

#pragma once

/// <summary>
/// Is a cinematic loading or running?
/// </summary>
bool Cinematic_Active(void);

/// <summary>
/// Asks the menus to play a campaign's map as a cinematic when they next start a game.
/// </summary>
void Cinematic_Request(int campaign);

/// <summary>
/// Takes the pending request, which makes the cinematic active. Returns false when no cinematic is asked for.
/// </summary>
bool Cinematic_Take_Request(int & campaign);

/// <summary>
/// Asks the running cinematic to end, as Esc or a click does; the main loop ends it at the end of its frame.
/// </summary>
void Cinematic_Request_End(void);

bool Cinematic_End_Requested(void);

/// <summary>
/// Records that the cinematic is over: it is no longer active and the menus return to Movies & Credits.
/// </summary>
void Cinematic_Finished(void);

// Forgets a cinematic whose map could not be read. The main menu calls it before the next game is chosen.
void Cinematic_Reset(void);

/// <summary>
/// Returns true once after a cinematic ended, when the title menu should open Movies & Credits.
/// </summary>
bool Cinematic_Take_Reopen(void);

/// <summary>
/// Ends the running cinematic: stops its sound and clock, leaves the game loop and writes nothing about a result.
/// </summary>
void Do_Cinematic_End(void);
