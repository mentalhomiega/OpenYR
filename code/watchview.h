/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// A person who only watches a match, and whose view of it the screen shows (docs/INGAME_UI.md, "Spectator view"). All of it is
// view state of this machine: it is never saved, and the simulation must not read it.

#pragma once

#include <string>

class Cell;
class CellClass;
class HouseClass;

// Does the person at this machine only watch the match on screen? True for a Spectator's seat, while a replay plays, and for a
// player who is out of a match that others play on. A player beaten in coach mode, or while a person allied with
// them still plays, is no watcher: the spectator tables would tell their side the enemy's money and production.
bool Is_Watching_Match(void);

// Was the local player beaten, or did they surrender, in a match that others play on? True in coach mode too.
bool Is_Out_Of_Match(void);

// The line the interface keeps at the top of the map: the replay's label, or for a player who is out how to leave. Empty while
// neither holds. The spectator interface shows both in its own places.
std::string Match_Label_Text(void);

// Does the spectator interface stand in place of the build panel and the command bar? It does for a watcher in the modern
// interface style.
bool Spectator_View_On(void);

// Shows a watcher what one player sees, or the whole map for NULL. Refused, with false, to anyone else and for a house
// that is not a player of the match.
bool Watch_Set_View(HouseClass * house);

// The player whose view a watcher chose, or NULL for the whole map and for a person who plays.
HouseClass * Watched_House(void);

// Starts or ends the watcher's view as the match on screen does. Called before each interface pass.
void Watch_View_Update(void);

// Forgets the view, before the houses it names are deleted.
void Watch_View_Reset(void);

// Does a watcher look at the whole map, free of any shroud?
bool Watches_Whole_Map(void);

// The house whose shroud, fog, sensors and spies the screen shows: the watched player, else the local player.
HouseClass * View_House(void);
bool Is_View_House(HouseClass const * house);

// Does the screen show everything there is? True for a watcher of the whole map and for a player who has been given the map.
bool View_Sees_All(void);

// Does the view show the cell at all, and free of any shroud at its edges?
bool View_Has_Mapped(CellClass const & cell);
bool View_Sees_Cell(CellClass const & cell);

// Tactical::Cell_Shadow for the view.
int View_Cell_Shadow(Cell const & cell, bool fog);
