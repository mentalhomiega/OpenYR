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
#include "building.h"
#include "builtype.h"
#include "cell.h"
#include "conquer.h"
#include "debugmode.h"
#include "debugspawn.h"
#include "draw.h"
#include "houstype.h"
#include "techtype.h"
#include "globals.h"
#include "house.h"
#include "language/language.h"
#include "sidebar.h"
#include "shapeset.h"
#include "super.h"
#include "suprtype.h"
#include "surface.h"
#include "swrules.h"

#include <algorithm>
#include <cctype>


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


// A spawner entry is a kind and an index into that kind's type heap.
constexpr int KIND_SCALE = 100000;
constexpr int KIND_INFANTRY = 1;
constexpr int KIND_UNIT = 2;
constexpr int KIND_AIRCRAFT = 3;
constexpr int KIND_BUILDING = 4;

TechnoTypeClass const * Spawn_Type(int entry)
{
	int const index = entry % KIND_SCALE;
	switch (entry / KIND_SCALE) {
		case KIND_INFANTRY:		return(Fetch_Techno_Type(RTTI_INFANTRYTYPE, index));
		case KIND_UNIT:			return(Fetch_Techno_Type(RTTI_UNITTYPE, index));
		case KIND_AIRCRAFT:		return(Fetch_Techno_Type(RTTI_AIRCRAFTTYPE, index));
		case KIND_BUILDING:		return(Fetch_Techno_Type(RTTI_BUILDINGTYPE, index));
	}
	return(NULL);
}


std::string Lower(std::string text)
{
	std::transform(text.begin(), text.end(), text.begin(), [](unsigned char c) {return((char)std::tolower(c));});
	return(text);
}


bool Matches(TechnoTypeClass const * type, std::string const & search)
{
	return(search.empty() || Lower(type->Full_Name()).find(search) != std::string::npos || Lower(type->Name()).find(search) != std::string::npos);
}


void Add_Types(std::vector<DebugListEntry> & entries, int kind, int count, std::string const & search, bool (*wanted)(TechnoTypeClass const *))
{
	for (int index = 0; index < count; index++) {
		TechnoTypeClass const * type = Spawn_Type(kind * KIND_SCALE + index);
		if (type != NULL && wanted(type) && Matches(type, search)) {
			entries.push_back(DebugListEntry{kind * KIND_SCALE + index, type->Full_Name(), type->Name()});
		}
	}
}


// The house that the owner number names: 0 is the player, then the other houses in the game's order.
HouseClass * Owner_House(int owner)
{
	if (owner <= 0) {
		return(PlayerPtr);
	}
	int number = 0;
	for (int index = 0; index < Houses.Count(); index++) {
		if (Houses[index] != PlayerPtr && stricmp(Houses[index]->Class->Name(), "Special") != 0 && ++number == owner) {
			return(Houses[index]);
		}
	}
	return(NULL);
}


// Why a type cannot stand on the cell, or an empty text when it can.
std::string Refusal(TechnoTypeClass const * type, Cell const & cell)
{
	if (!Map.Is_Valid(cell) || !Map.In_Radar(cell)) {
		return("That spot is outside the map.");
	}
	switch (type->Fetch_RTTI()) {
		case RTTI_AIRCRAFTTYPE:
			return(std::string());

		case RTTI_BUILDINGTYPE: {
			BuildingTypeClass const * building = static_cast<BuildingTypeClass const *>(type);
			for (Cell const * offset = building->Occupy_List(true); *offset != REFRESH_EOL; offset++) {
				Cell const covered = cell + *offset;
				if (!Map.Is_Valid(covered) || !Map.In_Radar(covered)) {
					return("The structure would reach past the edge of the map.");
				}
				if (Map[covered].Cell_Building() != NULL) {
					return("Another structure is in the way.");
				}
				if (!Map[covered].Is_Clear_To_Move(SPEED_TRACK, true, true)) {
					return("The ground there is blocked or is not land.");
				}
			}
			return(std::string());
		}

		case RTTI_INFANTRYTYPE:
			return(Map[cell].Is_Clear_To_Move(SPEED_FOOT, true, true) ? std::string() : "The ground there is blocked or is not land.");

		default:
			return(Map[cell].Is_Clear_To_Move(type->Speed, false, false) ? std::string() : (type->IsNaval ? "Ships need clear water." : "The ground there is blocked."));
	}
}


// Creates one object of the type for the owner on the cell. False when the game would not make it or place it.
bool Place_One(TechnoTypeClass const * type, HouseClass * owner, Cell const & cell)
{
	TechnoClass * object = static_cast<TechnoClass *>(type->Create_One_Of(owner));
	bool placed = false;
	{
		ScenarioInitScope const scope;
		placed = object != NULL && object->Unlimbo(Map[cell].Center_Coord(), DIR_N);
	}
	return(placed);
}

}


std::vector<DebugListEntry> Debug_List_Entries(DebugTab tab, std::string const & search_text)
{
	std::vector<DebugListEntry> entries;
	std::string const search = Lower(search_text);
	if (tab == DebugTab::AI) {
		for (int index = 0; index < Houses.Count(); index++) {
			HouseClass * house = Houses[index];
			if (!Debug_Is_Computer(house)) {
				continue;
			}
			DebugListEntry entry;
			entry.Id = index;
			entry.Label = Debug_House_Name(house);
			entry.Detail = "$" + std::to_string(house->Available_Money()) + " - " + "Units: " + std::to_string(house->CurUnits + house->CurInfantry + house->CurAircraft) + " - Buildings: " + std::to_string(house->CurBuildings) + (house->IsDefeated ? " - defeated" : "");
			entry.StopBuild = Debug_Ai_Is_Stopped(house, false);
			entry.StopAttack = Debug_Ai_Is_Stopped(house, true);
			entries.push_back(entry);
		}
		return(entries);
	}
	if (tab == DebugTab::SPAWNER) {
		DebugSpawnFilter const filter = Debug_Spawn_Filter();
		if (filter == DebugSpawnFilter::ALL || filter == DebugSpawnFilter::INFANTRY) {
			Add_Types(entries, KIND_INFANTRY, InfantryTypes.Count(), search, [](TechnoTypeClass const *) {return(true);});
		}
		if (filter == DebugSpawnFilter::ALL || filter == DebugSpawnFilter::VEHICLES) {
			Add_Types(entries, KIND_UNIT, UnitTypes.Count(), search, [](TechnoTypeClass const * type) {return(!type->IsNaval);});
		}
		if (filter == DebugSpawnFilter::ALL || filter == DebugSpawnFilter::SHIPS) {
			Add_Types(entries, KIND_UNIT, UnitTypes.Count(), search, [](TechnoTypeClass const * type) {return(type->IsNaval);});
		}
		if (filter == DebugSpawnFilter::ALL || filter == DebugSpawnFilter::AIRCRAFT) {
			Add_Types(entries, KIND_AIRCRAFT, AircraftTypes.Count(), search, [](TechnoTypeClass const *) {return(true);});
		}
		if (filter == DebugSpawnFilter::ALL || filter == DebugSpawnFilter::BUILDINGS) {
			Add_Types(entries, KIND_BUILDING, BuildingTypes.Count(), search, [](TechnoTypeClass const *) {return(true);});
		}
		return(entries);
	}

	if (tab == DebugTab::SUPERWEAPONS) {
		for (int index = 0; index < SuperWeaponTypes.Count(); index++) {
			SuperWeaponTypeClass const * type = SuperWeaponTypes[index];
			// The chronosphere fires its second half itself.
			if (type->Type == SUPER_CHRONO_WARP) {
				continue;
			}
			entries.push_back(DebugListEntry{index, type->Full_Name(), type->Name()});
		}
	}
	return(entries);
}


void Debug_List_Draw(DebugTab tab, int id, Surface & surface, Point2D const & at)
{
	if (tab == DebugTab::SPAWNER) {
		TechnoTypeClass const * type = Spawn_Type(id);
		if (type == NULL) {
			return;
		}
		Rect const window = surface.Get_Rect();
		Surface const * pcx = PCX_Cameo(type->Get_Cameo_PCX());
		ShapeSet const * shape = static_cast<ShapeSet const *>(type->Get_Cameo_Data());
		if (pcx != NULL) {
			Draw_PCX_Cameo(surface, *pcx, at, window);
		} else if (shape != NULL) {
			Draw_Shape(surface, *Cameo_Palette_Drawer(type->CameoPalette), shape, 0, at, window, ShapeFlags_Type(SHAPE_WIN_REL));
		}
		return;
	}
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
	TechnoTypeClass const * type = tab == DebugTab::SPAWNER ? Spawn_Type(id) : NULL;
	if (type == NULL) {
		return(std::string());
	}
	Debug_Spawn_Arm(id);
	return(std::string("Click to place ") + type->Full_Name() + ". Right-click to stop.");
}


std::string Debug_Ai_Act(std::string const & what, int id)
{
	HouseClass * house = id >= 0 && id < Houses.Count() ? Houses[id] : NULL;
	if (house == NULL) {
		return("No such player.");
	}
	std::string const name = Debug_House_Name(house);
	if (what == "give") {
		Debug_Give_Credits(house, 10000);
		return("Gave " + name + " $10,000.");
	}
	bool const attacking = what == "attack";
	bool const on = !Debug_Ai_Is_Stopped(house, attacking);
	Debug_Ai_Set(house, attacking, on);
	return(name + (attacking ? (on ? " stopped attacking." : " attacks again.") : (on ? " stopped building." : " builds again.")));
}


int Debug_Spawn_Owner_Count(void)
{
	int count = 1;
	for (int index = 0; index < Houses.Count(); index++) {
		count += (Houses[index] != PlayerPtr && stricmp(Houses[index]->Class->Name(), "Special") != 0);
	}
	return(count);
}


std::string Debug_Spawn_Owner_Name(int owner)
{
	HouseClass * house = Owner_House(owner);
	if (house == NULL) {
		return("None");
	}
	return(owner <= 0 ? std::string("You") : Debug_House_Name(house));
}


bool Debug_Spawn_Click(int cell_x, int cell_y)
{
	TechnoTypeClass const * type = Spawn_Type(Debug_Spawn_Armed());
	if (type == NULL) {
		return(false);
	}
	HouseClass * owner = Owner_House(Debug_Spawn_Owner());
	std::string const owner_name = Debug_Spawn_Owner_Name(Debug_Spawn_Owner());
	if (owner == NULL) {
		Debug_Console_Say("That player is not in the game.");
		return(true);
	}

	int const wanted = Debug_Spawn_Count();
	int placed = 0;
	std::string reason;
	// The cells run outward from the click, so that a count of many fills the ground around it.
	for (int radius = 0; radius <= 8 && placed < wanted; radius++) {
		for (int dy = -radius; dy <= radius && placed < wanted; dy++) {
			for (int dx = -radius; dx <= radius && placed < wanted; dx++) {
				if (std::max(std::abs(dx), std::abs(dy)) != radius) {
					continue;
				}
				Cell const cell(cell_x + dx, cell_y + dy);
				std::string const refused = Refusal(type, cell);
				if (!refused.empty()) {
					if (radius == 0) {
						reason = refused;
					}
				} else {
					if (Place_One(type, owner, cell)) {
						placed++;
					} else {
						reason = "The game would not make another one, or would not put it there.";
					}
				}
			}
		}
		if (placed == 0 && radius == 0) {
			break;
		}
	}

	std::string const what = std::string(type->Full_Name());
	if (placed == 0) {
		Debug_Console_Say("Not placed: " + (reason.empty() ? std::string("there was no room.") : reason));
	} else if (placed < wanted) {
		Debug_Console_Say("Placed " + std::to_string(placed) + " of " + std::to_string(wanted) + " " + what + " for " + owner_name + "; there was no more room.");
	} else {
		Debug_Console_Say("Placed " + std::to_string(placed) + " " + what + " for " + owner_name + ".");
	}
	Map.Flag_Strips_To_Redraw();
	return(true);
}
