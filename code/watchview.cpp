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

}


bool Is_Watching_Match(void)
{
	return(PlayerPtr != NULL && GameActive && !Debug_Map && !Shellmap_Running() && (PlayerPtr->IsObserver || Replay_Is_Playing()));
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
