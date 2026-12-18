/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// The lists of the debug console's tabs: what each entry is called, how its cameo is drawn and what a click on it does.

#include "always.h"

#include "debugconsole.h"

#include "_convert.h"
#include "_map.h"
#include "cameopcx.h"
#include "custompalette.h"
#include "debugmode.h"
#include "draw.h"
#include "globals.h"
#include "house.h"
#include "language/language.h"
#include "sidebar.h"
#include "shapeset.h"
#include "super.h"
#include "suprtype.h"
#include "surface.h"
#include "swrules.h"


namespace
{

// The weapon as the player's house has it: charged and ready to use, whether or not the house has a building for it. A weapon the
// house already has is charged at once; one it lacks is given as a one-time weapon, which the house loses once it is used.
std::string Give_Superweapon(int type)
{
	if (PlayerPtr == NULL || type < 0 || type >= SuperWeaponTypes.Count() || type >= PlayerPtr->SuperWeapon.Count()) {
		return("No such superweapon.");
	}
	SuperClass * super = PlayerPtr->SuperWeapon[type];
	std::string const name = SuperWeaponTypes[type]->Full_Name();
	if (super == NULL) {
		return(name + " is not available to your house.");
	}
	if (!super->Is_Present()) {
		super->Enable(true, false, false);
		if (SuperWeaponTypes[type]->Keys.ShowCameo) {
			PlayerPtr->Add_Super_Cameo(type);
		}
	}
	super->Forced_Charge(false);
	Map.Flag_Strips_To_Redraw();
	return(name + " is ready to fire.");
}

}


std::vector<DebugListEntry> Debug_List_Entries(DebugTab tab)
{
	std::vector<DebugListEntry> entries;
	if (tab == DebugTab::SUPERWEAPONS) {
		for (int index = 0; index < SuperWeaponTypes.Count(); index++) {
			SuperWeaponTypeClass const * type = SuperWeaponTypes[index];
			entries.push_back(DebugListEntry{index, type->Full_Name(), type->Name()});
		}
	}
	return(entries);
}


void Debug_List_Draw(DebugTab tab, int id, Surface & surface, Point2D const & at)
{
	if (tab == DebugTab::SUPERWEAPONS && id >= 0 && id < SuperWeaponTypes.Count()) {
		SuperWeaponTypeClass const * type = SuperWeaponTypes[id];
		Rect const window = surface.Get_Rect();
		Surface const * pcx = PCX_Cameo(type->SidebarPCX);
		if (pcx != NULL) {
			Draw_PCX_Cameo(surface, *pcx, at, window);
		} else if (type->CameoData != NULL) {
			Draw_Shape(surface, *Cameo_Palette_Drawer(type->SidebarPalette), type->CameoData, 0, at, window, ShapeFlags_Type(SHAPE_WIN_REL));
		}
	}
}


std::string Debug_List_Pick(DebugTab tab, int id)
{
	if (tab == DebugTab::SUPERWEAPONS) {
		return(Give_Superweapon(id));
	}
	return(std::string());
}
