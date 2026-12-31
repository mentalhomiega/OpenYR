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

#include "advancedai/homeground.h"

#include "_map.h"
#include "_rules.h"
#include "building.h"
#include "builtype.h"
#include "cell.h"
#include "globals.h"
#include "house.h"
#include "rules.h"

#include <algorithm>
#include <array>
#include <climits>
#include <cstdlib>


// How far around a place an army looks for room, in cells.
constexpr int ROOM = 5;


void HomeGroundClass::Survey(HouseClass const & house)
{
	Lanes.Clear();
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass const & building = *Buildings[index];
		if (building.House != &house || building.IsInLimbo || building.Strength <= 0) {
			continue;
		}
		if (building.Class->ToBuild == RTTI_UNITTYPE || building.Class->ToBuild == RTTI_INFANTRYTYPE) {
			Mark_Door(building);
		}
		if (Rule->BuildRefinery.Is_In_List(building.Class)) {
			Mark_Way_To_Ore(building);
		}
	}
	Mark_Sites(house);
}


void HomeGroundClass::Mark_Sites(HouseClass const & house)
{
	Sites.Clear();
	for (int index = 0; index < house.Base.Nodes.Count(); index++) {
		BaseNodeClass const & node = house.Base.Nodes[index];
		if (node.CellID == Cell(0, 0) || node.Type < STRUCT_FIRST || house.Base.Is_Built(index)) {
			continue;
		}
		BuildingTypeClass const & type = *BuildingTypes[node.Type];
		for (int y = node.CellID.Y; y < node.CellID.Y + type.Height(false); y++) {
			for (int x = node.CellID.X; x < node.CellID.X + type.Width(); x++) {
				Sites.Mark_Circle(x, y, 0);
			}
		}
	}
}


void HomeGroundClass::Mark_Door(BuildingClass const & building)
{
	Cell const corner = building.Get_Cell();
	BuildingTypeClass const & type = *building.Class;
	if (type.IsNaval) {
		return;
	}
	if (type.IsWeaponsFactory) {
		// Vehicles leave to the east.
		constexpr int LANE = 5;
		int const row = building.Exit_Coord().As_Cell().Y;
		for (int x = corner.X + type.Width(); x < corner.X + type.Width() + LANE; x++) {
			Lanes.Mark_Circle(x, row, 1);
		}
		return;
	}
	Lanes.Mark_Circle(corner.X + (type.IsGDIBarracks ? 1 : type.Width()), corner.Y + (type.IsYuriBarracks ? 1 : type.Height()), 2);
}


void HomeGroundClass::Mark_Way_To_Ore(BuildingClass const & refinery)
{
	constexpr int REACH = 24;

	Cell const corner = refinery.Get_Cell();
	Cell const dock(corner.X + refinery.Class->Width(), corner.Y + refinery.Class->Height() / 2);
	Cell ore(0, 0);
	for (int radius = 0; radius <= REACH && ore == Cell(0, 0); radius++) {
		int nearest = INT_MAX;
		for (int y = dock.Y - radius; y <= dock.Y + radius; y++) {
			// Only the edge of the square is new.
			int const step = y == dock.Y - radius || y == dock.Y + radius ? 1 : std::max(1, 2 * radius);
			for (int x = dock.X - radius; x <= dock.X + radius; x += step) {
				Cell const cell(x, y);
				int const distance = AdvancedAIRules::Cells_Between(dock, cell);
				if (distance < nearest && Map.In_Local_Radar(cell) && Map[cell].Tiberium_Value() > 0) {
					nearest = distance;
					ore = cell;
				}
			}
		}
	}
	Lanes.Mark_Circle(dock.X, dock.Y, 2);
	if (ore == Cell(0, 0)) {
		return;
	}
	int const steps = std::max({1, std::abs(ore.X - dock.X), std::abs(ore.Y - dock.Y)});
	for (int step = 0; step <= steps; step++) {
		Lanes.Mark_Circle(dock.X + (ore.X - dock.X) * step / steps, dock.Y + (ore.Y - dock.Y) * step / steps, 1);
	}
}


bool HomeGroundClass::Is_Free(Cell const & cell) const
{
	return(Map.In_Local_Radar(cell) && !Is_Lane(cell) && !Is_Site(cell) && Map[cell].Tiberium_Value() <= 0 && Map[cell].Cell_Building() == NULL);
}


static bool Is_In_Zone(Cell const & cell, int zone)
{
	return(Map.In_Local_Radar(cell) && Map.Get_Cell_Zone(cell, MZONE_NORMAL, Map[cell].Is_Bridge_Here()) == zone);
}


Cell HomeGroundClass::Free_Near(Cell const & cell, int zone, int radius) const
{
	Cell choice(0, 0);
	int nearest = INT_MAX;
	for (int y = cell.Y - radius; y <= cell.Y + radius; y++) {
		for (int x = cell.X - radius; x <= cell.X + radius; x++) {
			Cell const place(x, y);
			int const distance = AdvancedAIRules::Cells_Between(place, cell);
			if (distance < nearest && Is_In_Zone(place, zone) && Is_Free(place)) {
				nearest = distance;
				choice = place;
			}
		}
	}
	return(choice);
}


int HomeGroundClass::Openness(Cell const & cell, int zone) const
{
	int free = 0;
	for (int y = cell.Y - ROOM; y <= cell.Y + ROOM; y++) {
		for (int x = cell.X - ROOM; x <= cell.X + ROOM; x++) {
			Cell const place(x, y);
			free += Is_In_Zone(place, zone) && Is_Free(place) ? 1 : 0;
		}
	}
	return(free * 100 / ((2 * ROOM + 1) * (2 * ROOM + 1)));
}


Cell HomeGroundClass::Open_Place_Near(Cell const & cell, int zone) const
{
	constexpr int SEARCH = 10;
	constexpr int WIDE = 2 * (SEARCH + ROOM) + 2;
	// A cell of distance is worth this many percent of room.
	constexpr int WAY = 3;

	// The free cells above and to the left of each corner, so that each square is counted at once.
	static std::array<std::array<int, WIDE>, WIDE> sums;
	Cell const corner(cell.X - SEARCH - ROOM, cell.Y - SEARCH - ROOM);
	sums[0].fill(0);
	for (int y = 1; y < WIDE; y++) {
		sums[y][0] = 0;
		for (int x = 1; x < WIDE; x++) {
			Cell const place(corner.X + x - 1, corner.Y + y - 1);
			sums[y][x] = sums[y - 1][x] + sums[y][x - 1] - sums[y - 1][x - 1] + (Is_In_Zone(place, zone) && Is_Free(place) ? 1 : 0);
		}
	}

	Cell choice(0, 0);
	int best = INT_MIN;
	constexpr int SIDE = 2 * ROOM + 1;
	for (int y = 0; y <= 2 * SEARCH; y++) {
		for (int x = 0; x <= 2 * SEARCH; x++) {
			Cell const place(corner.X + x + ROOM, corner.Y + y + ROOM);
			if (!Is_In_Zone(place, zone) || !Is_Free(place)) {
				continue;
			}
			int const free = sums[y + SIDE][x + SIDE] - sums[y][x + SIDE] - sums[y + SIDE][x] + sums[y][x];
			int const value = free * 100 / (SIDE * SIDE) - AdvancedAIRules::Cells_Between(place, cell) * WAY;
			if (value > best) {
				best = value;
				choice = place;
			}
		}
	}
	return(choice);
}
