/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "watchview.h"

#include "_map.h"
#include "_tactica.h"
#include "cell.h"
#include "conquer.h"
#include "dbgprint.h"
#include "globals.h"
#include "house.h"
#include "houstype.h"
#include "hud.h"
#include "map.h"
#include "mouse.h"
#include "replay.h"
#include "session.h"
#include "shellmap.h"
#include "tactical.h"
#include "techno.h"


namespace
{

HouseClass * Watched = NULL;
bool IsWhole = false;
bool IsOut = false;
bool HasAllyInPlay = false;


// Makes everything that is kept between draws again for the view chosen now.
void Refresh_View(void)
{
	Invalidate_Shroud_Filter();
	Unselect_All();
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass * const techno = Technos[index];
		if (techno->IsActive && !techno->IsInLimbo) {
			techno->Update_Radar_Position(true);
		}
	}
	Map.Complete_Radar_Refresh();
	Map.Flag_To_Redraw(GS_REDRAW_ALL);
}


// Does a person allied with the local player still play? A beaten player could tell them what the spectator tables show.
bool Ally_Still_Plays(void)
{
	for (int index = 0; index < Houses.Count(); index++) {
		HouseClass const * house = Houses[index];
		if (house != PlayerPtr && house->IsHuman && !house->IsDefeated && !house->IsObserver && PlayerPtr->Is_Ally(house)) {
			return(true);
		}
	}
	return(false);
}


// Notes the local player's defeat in a match that others play on. A defeat that ends the match flags the player to win or
// lose at once, and then the interface stays as it is until the score.
void Note_Defeat(void)
{
	bool const beaten = PlayerPtr != NULL && GameActive && Session.Type != GAME_NORMAL && PlayerPtr->IsDefeated && !PlayerPtr->IsObserver
		&& !Shellmap_Running() && !Replay_Is_Playing();
	if (!beaten) {
		IsOut = false;
	} else if (!IsOut && !PlayerPtr->IsToWin && !PlayerPtr->IsToLose) {
		IsOut = true;
		Map.PendingObjectPtr = NULL;
		Map.PendingObject = NULL;
		Map.PendingHouse = HOUSE_NONE;
		Map.Set_Cursor_Shape(NULL);
		Map.Cancel_Order_Modes(true);
	}
	HasAllyInPlay = IsOut && Ally_Still_Plays();
}

}


bool Is_Out_Of_Match(void)
{
	return(IsOut);
}


std::string Match_Label_Text(void)
{
	return(IsOut ? "You are out. To leave: Options, Leave Match" : Replay_Label_Text());
}


bool Is_Watching_Match(void)
{
	return(PlayerPtr != NULL && GameActive && !Debug_Map && !Shellmap_Running()
		&& (PlayerPtr->IsObserver || Replay_Is_Playing() || (IsOut && !HasAllyInPlay && PlayerPtr->Is_Watching())));
}


bool Spectator_View_On(void)
{
	return(Is_Watching_Match() && Modern_Interface());
}


bool Watch_Set_View(HouseClass * house)
{
	if (!Is_Watching_Match() || (house != NULL && (house->IsObserver || house->Class->IsMultiplayPassive))) {
		return(false);
	}
	if (IsWhole && house == NULL) {
		return(true);
	}
	Watched = house;
	IsWhole = house == NULL;
	Refresh_View();
	return(true);
}


HouseClass * Watched_House(void)
{
	return(Watched);
}


void Watch_View_Update(void)
{
	Note_Defeat();
	if (!Is_Watching_Match()) {
		if (Watched != NULL || IsWhole) {
			Watch_View_Reset();
			if (PlayerPtr != NULL && GameActive) {
				Refresh_View();
			}
		}
		return;
	}
	if (Watched == NULL && !IsWhole) {
		Watch_Set_View(NULL);
	}
	if (!Map.Is_Radar_Existing()) {
		Map.Toggle_Radar(true);
	}
}


void Watch_View_Reset(void)
{
	Watched = NULL;
	IsWhole = false;
	IsOut = false;
	HasAllyInPlay = false;
	Invalidate_Shroud_Filter();
}


bool Watches_Whole_Map(void)
{
	return(IsWhole);
}


HouseClass * View_House(void)
{
	return(Watched != NULL ? Watched : PlayerPtr);
}


bool Is_View_House(HouseClass const * house)
{
	return(house == View_House());
}


bool View_Sees_All(void)
{
	return(IsWhole || (Watched == NULL && Session.ObiWan));
}


bool View_Has_Mapped(CellClass const & cell)
{
	return(IsWhole || cell.IsMapped[View_House()]);
}


bool View_Sees_Cell(CellClass const & cell)
{
	return(IsWhole || cell.IsVisible[View_House()]);
}


int View_Cell_Shadow(Cell const & cell, bool fog)
{
	return(IsWhole ? -1 : TacticalMap->Cell_Shadow(cell, fog, View_House()));
}
