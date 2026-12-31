/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * Follows ideas of the Advanced AI by Rampastring in Vinifera (GPL-3.0-or-later).
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "advancedai/buildsite.h"

#include "_map.h"
#include "_rules.h"
#include "advancedai/airules.h"
#include "advancedai/homeground.h"
#include "autotest.h"
#include "builtype.h"
#include "cell.h"
#include "dbgprint.h"
#include "globals.h"
#include "house.h"
#include "houstype.h"
#include "rules.h"
#include "unit.h"

#include <algorithm>
#include <vector>


static HomeGroundClass Ground_Of_Base;
static bool IsForAdvancedAI = false;


void AdvancedAISites::Survey(HouseClass const & house)
{
	Ground_Of_Base.Survey(house);
	IsForAdvancedAI = house.Is_Advanced_AI();
}


static bool Is_Open(Cell const & cell)
{
	if (!Map.In_Local_Radar(cell)) {
		return(false);
	}
	CellClass & ground = Map[cell];
	return(ground.Passability == PASSABLE_LAND && ground.Cell_Building() == NULL && ground.Cell_Terrain() == NULL
		&& (ground.Overlay == OVERLAY_NONE || ground.Tiberium_Value() > 0));
}


// Civilian vehicles never drive off, so one parked before a door closes it, and nothing can be built where one stands. Only the advanced
// computer player looks for them.
static bool Is_Parked_On(Cell const & cell)
{
	UnitClass const * const parked = IsForAdvancedAI && Map.In_Local_Radar(cell) ? Map[cell].Cell_Unit() : NULL;
	return(parked != NULL && parked->House->Class->IsMultiplayPassive);
}


static bool Is_Door_Open(Cell const & cell)
{
	return(Is_Open(cell) && !Is_Parked_On(cell));
}


static bool Is_Buildable(Cell const & cell)
{
	return(Is_Open(cell) && Map[cell].Overlay == OVERLAY_NONE && Map[cell].Ramp == 0 && !Map[cell].Is_Bridge_Here() && !Map[cell].WasUnderBridge && Ground[Map[cell].Land_Type()].Build);
}


static bool Is_Shut_In(BuildingTypeClass const & type, Cell const & place)
{
	int const width = type.Width();
	int const height = type.Height(false);

	// Vehicles leave a factory to the east, and harvesters come to a refinery from there.
	constexpr int DOOR = 3;
	bool const is_refinery = Rule->BuildRefinery.Is_In_List(&type);
	if ((type.IsWeaponsFactory && !type.IsNaval) || is_refinery) {
		int const row = is_refinery ? place.Y + type.Height() / 2 : Coord(Coord(place) + type.ExitCoordinate).As_Cell().Y;
		for (int x = place.X + width; x < place.X + width + DOOR; x++) {
			if (!Is_Door_Open(Cell(x, row))) {
				return(true);
			}
		}
		return(false);
	}
	return(type.ToBuild == RTTI_INFANTRYTYPE && !Is_Open(Cell(place.X + (type.IsGDIBarracks ? 1 : width), place.Y + (type.IsYuriBarracks ? 1 : height))));
}


bool AdvancedAISites::Is_In_The_Way(BuildingTypeClass const & type, Cell const & place)
{
	int const width = type.Width();
	int const height = type.Height(false);
	for (int y = place.Y; y < place.Y + height; y++) {
		for (int x = place.X; x < place.X + width; x++) {
			if (Ground_Of_Base.Is_Lane(Cell(x, y)) || Is_Parked_On(Cell(x, y))) {
				return(true);
			}
		}
	}
	if (Is_Shut_In(type, place)) {
		return(true);
	}

	// Once around it. Where the open cells form more than one stretch, the structure would close the way between them.
	std::vector<bool> ring;
	for (int x = place.X - 1; x < place.X + width; x++) {
		ring.push_back(Is_Open(Cell(x, place.Y - 1)));
	}
	for (int y = place.Y - 1; y < place.Y + height; y++) {
		ring.push_back(Is_Open(Cell(place.X + width, y)));
	}
	for (int x = place.X + width; x > place.X - 1; x--) {
		ring.push_back(Is_Open(Cell(x, place.Y + height)));
	}
	for (int y = place.Y + height; y > place.Y - 1; y--) {
		ring.push_back(Is_Open(Cell(place.X - 1, y)));
	}
	return(AdvancedAIRules::Stretches(ring) > 1);
}


// Whether the house can do little without the structure and has none of its kind.
static bool Is_First_Of_Its_Kind(HouseClass const & house, BuildingTypeClass const & type)
{
	return((type.ToBuild == RTTI_UNITTYPE && !type.IsNaval && house.Factory_Count(RTTI_UNITTYPE) == 0) || (type.IsRefinery && house.BQuantity.Value(type.HeapID) <= 0));
}


Cell AdvancedAISites::Tight_Place(HouseClass const & house, BuildingTypeClass const & type, WeightType weight, int context)
{
	// A site right beside another structure must be this many cells better, as gaps help units through the base.
	constexpr int CROWDED = 3 * 1000;

	int const width = type.Width();
	int const height = type.Height(false);
	Rect const & area = house.Base.BaseAreaRect;
	if (type.IsNaval || area.Width <= 0 || area.Height <= 0) {
		return(Cell(0, 0));
	}

	struct SiteType {
		int Weight;
		Cell Place;
	};
	std::vector<SiteType> sites;
	static AdvancedAIRules::SightMapClass seen;
	seen.Clear();
	for (int index = 0; index < house.Base.InnerCells.Count(); index++) {
		Cell const edge = house.Base.InnerCells[index];
		for (int y = edge.Y - height; y <= edge.Y + 1; y++) {
			for (int x = edge.X - width; x <= edge.X + 1; x++) {
				if (x < 0 || y < 0 || seen.Is_Seen(x, y)) {
					continue;
				}
				seen.Mark_Circle(x, y, 0);
				// The weights know only cells of the base.
				Cell const middle(std::clamp(x + width / 2, area.X, area.X + area.Width - 1), std::clamp(y + height / 2, area.Y, area.Y + area.Height - 1));
				sites.push_back({weight(house, middle, 0, context), Cell(x, y)});
			}
		}
	}
	int const zone = Map.Get_Cell_Zone(Map.Nearby_Location(house.Base.PlacementCenter, SPEED_TRACK), MZONE_NORMAL, false);
	std::size_t const tried = sites.size();
	std::erase_if(sites, [&](SiteType & site) {
		Cell const & place = site.Place;
		for (int y = place.Y; y < place.Y + height; y++) {
			for (int x = place.X; x < place.X + width; x++) {
				Cell const cell(x, y);
				if (!Is_Buildable(cell) || Is_Parked_On(cell) || Map[cell].Height != Map[place].Height) {
					return(true);
				}
			}
		}
		if (Map.Get_Cell_Zone(place, MZONE_NORMAL, false) != zone || !house.Can_Build_Here(&type, place)) {
			return(true);
		}
		for (int y = place.Y - 1; y <= place.Y + height; y++) {
			for (int x = place.X - 1; x <= place.X + width; x++) {
				if (Map.In_Local_Radar(Cell(x, y)) && Map[Cell(x, y)].Cell_Building() != NULL) {
					site.Weight += CROWDED;
					return(false);
				}
			}
		}
		return(false);
	});
	std::stable_sort(sites.begin(), sites.end(), [](SiteType const & left, SiteType const & right) { return(left.Weight < right.Weight); });
	for (SiteType const & site : sites) {
		if (!Is_In_The_Way(type, site.Place)) {
			AUTOTEST_LOG("aireason %s squeezes %s in at %d,%d, frame %d\n", house.Class->Name(), type.Name(), site.Place.X, site.Place.Y, Frame);
			return(site.Place);
		}
	}
	if (IsForAdvancedAI && Is_First_Of_Its_Kind(house, type)) {
		auto const site = std::find_if(sites.begin(), sites.end(), [&](SiteType const & each) { return(!Is_Shut_In(type, each.Place)); });
		if (site != sites.end()) {
			AUTOTEST_LOG("aireason %s puts its first %s in the way of units at %d,%d, frame %d\n", house.Class->Name(), type.Name(), site->Place.X, site->Place.Y, Frame);
			return(site->Place);
		}
	}
	AUTOTEST_LOG("aireason %s finds none of %d sites for %s: %d are free but in the way, frame %d\n", house.Class->Name(), static_cast<int>(tried),
		type.Name(), static_cast<int>(sites.size()), Frame);
	return(Cell(0, 0));
}
