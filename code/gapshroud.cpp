/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"
#include "gapshroud.h"

#include "_map.h"
#include "building.h"
#include "builtype.h"
#include "cell.h"
#include "debugmode.h"
#include "globals.h"
#include "house.h"
#include "houstype.h"
#include "inline.h"
#include "sightcells.h"
#include "techno.h"
#include "techtype.h"
#include "watchview.h"

#include <cstdint>
#include <cstdlib>
#include <vector>


namespace {

// The circle of cells a gap generator covers, around the cell the structure is drawn over.
class GapCircleClass
{
	public:
		explicit GapCircleClass(BuildingClass const & gap) :
			Center(Map.Sight_Center_Cell(gap.Center_Coord())),
			Radius(gap.GapRadius)
		{
		}

		template<typename Fn>
		void For_Each_Cell(Fn && fn) const
		{
			for (int dx = -Radius - 2; dx < Radius + 2; dx++) {
				for (int dy = -Radius - 2; dy < Radius + 2; dy++) {
					Cell const cell(Center.X + dx, Center.Y + dy);
					if (Covers(cell) && Map.In_Radar(cell)) {
						fn(Map[cell]);
					}
				}
			}
		}

		bool Covers(Cell const & cell) const
		{
			int const dx = cell.X - Center.X;
			int const dy = cell.Y - Center.Y;
			return(dx * dx + dy * dy < (Radius + 1) * (Radius + 1));
		}

		bool Is_Within(Cell const & cell, int distance) const
		{
			int const reach = Radius + 1 + distance;
			return(std::abs(cell.X - Center.X) <= reach && std::abs(cell.Y - Center.Y) <= reach);
		}

		Cell Center;
		int Radius;
};


// For each cell around a gap, the houses the gap shrouds that have an object looking at the cell.
class GapWatchClass
{
	public:
		GapWatchClass(GapCircleClass const & circle, HouseSet houses);

		HouseSet operator[](Cell const & cell) const
		{
			int const index = Index(cell);
			return(index >= 0 ? Watchers[index] : HouseSet());
		}

	private:
		int Index(Cell const & cell) const
		{
			int const x = cell.X - Origin.X;
			int const y = cell.Y - Origin.Y;
			return(x >= 0 && x < Size && y >= 0 && y < Size ? x + y * Size : -1);
		}

		void Add_Look(Coord const & from, int range, HouseSet viewers);

		Cell Origin;
		int Size;
		std::vector<HouseSet> Watchers;
};


GapWatchClass::GapWatchClass(GapCircleClass const & circle, HouseSet houses) :
	Origin(circle.Center.X - circle.Radius - 1, circle.Center.Y - circle.Radius - 1),
	Size(2 * circle.Radius + 3),
	Watchers(Size * Size)
{
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass const * const techno = Technos[index];
		if (!techno->Keeps_Watch() || !circle.Is_Within(Map.Sight_Center_Cell(techno->PositionCoord), SIGHT_RANGE_MAX)) {
			continue;
		}
		HouseSet viewers;
		HouseSet const lookers = techno->Look_Houses();
		for (int house = 0; house < Houses.Count(); house++) {
			if (lookers[Houses[house]]) {
				viewers |= Houses[house] == techno->House ? techno->Own_Look_Viewers() : Houses[house]->Sight_Viewers();
			}
		}
		Add_Look(techno->PositionCoord, techno->Look_Range(), viewers & houses);

		if (techno->RTTI == RTTI_BUILDING) {
			BuildingClass const * const building = (BuildingClass const *)techno;
			Add_Look(building->Center_Coord(), building->Class->SightRange, building->Revealed_To_All() & houses);
		}
	}
}


void GapWatchClass::Add_Look(Coord const & from, int range, HouseSet viewers)
{
	if (!viewers.Any()) {
		return;
	}
	Map.For_Each_Sight_Cell(from, range, false, true, [&](Cell const & cell, CellClass &) {
		int const index = Index(cell);
		if (index >= 0) {
			Watchers[index] |= viewers;
		}
	});
}


// Is the gap on the house's side? TechnoClass::CreateGap (0x6FB170) counts a defeated player, who watches the match, with
// the owner and its allies.
bool Is_Friendly_Gap(BuildingClass const & gap, HouseClass const * house)
{
	return(house == gap.House || gap.House->Is_Ally(house) || house->IsDefeated);
}


// Would a gap this structure puts up now shroud the house? Computer houses are never shrouded.
bool Gap_Shrouds(BuildingClass const & gap, HouseClass const * house)
{
	return(house->Is_Player_View() && !Is_Friendly_Gap(gap, house) && !Debug_Cheat_Active_For(DebugCheat::REVEAL_MAP, house));
}


template<typename Fn>
void For_Each_Working_Gap(Fn && fn)
{
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass & gap = *Buildings[index];
		if (gap.IsGeneratingGap) {
			fn(gap);
		}
	}
}


// Covers the cells of a gap that are open for a house it shrouds and that no object of that house has in sight.
void Close_Gap(BuildingClass const & gap)
{
	HouseSet const houses = gap.GapShroudedHouses;
	if (!houses.Any()) {
		return;
	}

	GapCircleClass const circle(gap);
	bool open = false;
	circle.For_Each_Cell([&](CellClass const & cell) {
		open = open || (cell.IsMapped & houses).Any();
	});
	if (!open) {
		return;
	}

	GapWatchClass const watch(circle, houses);
	circle.For_Each_Cell([&](CellClass & cell) {
		HouseSet const closing = cell.IsMapped & houses & ~watch[cell.CellID];
		if (!closing.Any()) {
			return;
		}
		for (int index = 0; index < Houses.Count(); index++) {
			if (closing[Houses[index]]) {
				Map.Shroud_Cell(cell.CellID, Houses[index]);
			}
		}
		cell.IsFogMapped &= ~closing;
		cell.IsFogVisible &= ~closing;
		if (closing[View_House()]) {
			Map.Radar_Ground_Under(cell.CellID);
		}
	});
}


// Marks the cells of a gap as kept from the houses it shrouds.
void Mark_Gap(BuildingClass const & gap)
{
	HouseSet const houses = gap.GapShroudedHouses;
	if (houses.Any()) {
		GapCircleClass(gap).For_Each_Cell([houses](CellClass & cell) {
			cell.GapShrouded |= houses;
		});
	}
}


// Takes the houses out of a gap. Cells that another gap covers stay kept from the houses that gap shrouds.
void Release_Houses(BuildingClass & gap, HouseSet houses)
{
	if (!houses.Any()) {
		return;
	}
	gap.GapShroudedHouses &= ~houses;
	GapCircleClass(gap).For_Each_Cell([houses](CellClass & cell) {
		cell.GapShrouded &= ~houses;
	});
	For_Each_Working_Gap([](BuildingClass const & other) {Mark_Gap(other);});
}


void Refresh_After_Gap_Change(void)
{
	Invalidate_Friendly_Gaps();
	Map.Complete_Radar_Refresh();
	Map.Flag_To_Redraw(GS_REDRAW_ALL);
}


// The cells under a gap of the viewed player's side, one bit for each, made again when stale.
std::vector<std::uint32_t> FriendlyGapBits;
bool AreFriendlyGapsStale = true;
HouseClass const * FriendlyGapHouse = NULL;


void Refresh_Friendly_Gaps(void)
{
	if (!AreFriendlyGapsStale && FriendlyGapHouse == View_House()) {
		return;
	}
	AreFriendlyGapsStale = false;
	FriendlyGapHouse = View_House();
	FriendlyGapBits.clear();
	For_Each_Working_Gap([](BuildingClass const & gap) {
		if (!Is_Friendly_Gap(gap, View_House())) {
			return;
		}
		FriendlyGapBits.resize(MAP_CELL_TOTAL / 32);
		GapCircleClass(gap).For_Each_Cell([](CellClass const & cell) {
			unsigned const slot = (unsigned)(cell.CellID.X + cell.CellID.Y * MAP_CELL_H);
			FriendlyGapBits[slot >> 5] |= 1u << (slot & 31);
		});
	});
}


bool Is_Friendly_Gap_Cell(Cell const & cell)
{
	unsigned const slot = (unsigned)(cell.X + cell.Y * MAP_CELL_H);
	return(slot < MAP_CELL_TOTAL && (FriendlyGapBits[slot >> 5] & (1u << (slot & 31))) != 0);
}

}		// namespace


bool Is_Gap_Hiding(Cell const & cell, HouseClass const * house)
{
	bool is_hiding = false;
	For_Each_Working_Gap([&](BuildingClass const & gap) {
		if (!Is_Friendly_Gap(gap, house)) {
			is_hiding |= GapCircleClass(gap).Covers(cell);
		}
	});
	return(is_hiding);
}


/// <summary>
/// Puts this gap generator's shroud in place (TechnoClass::CreateGap, 0x6FB170) for each human house that is still in the game
/// and is neither its owner nor an ally of its owner. Cells that an object of such a house has in sight stay open for it.
/// gamemd keeps the shroud of the local player only; here every copy of a network game shrouds the same houses, so their
/// shroud stays the same on every machine. Computer houses are not affected.
/// </summary>
void BuildingClass::Create_Gap(void)
{
	if (PlayerPtr == NULL || IsGeneratingGap) {
		return;
	}
	if (GapRadius == 0) {
		GapRadius = Class->GapRadiusInCells;
	}
	IsGeneratingGap = true;
	for (int index = 0; index < Houses.Count(); index++) {
		if (Gap_Shrouds(*this, Houses[index])) {
			GapShroudedHouses.Set(Houses[index]);
			Houses[index]->IsVisionary = false;
		}
	}
	Mark_Gap(*this);
	Close_Gap(*this);
	Refresh_After_Gap_Change();
}


/// <summary>
/// Lifts this gap generator's shroud (TechnoClass::DestroyGap, 0x6FB470). Its cells stay covered until the shrouded houses'
/// objects or their working spy satellites reveal them again. Cells that another working gap covers stay kept from those
/// houses it shrouds.
/// </summary>
void BuildingClass::Destroy_Gap(void)
{
	if (!IsGeneratingGap) {
		return;
	}
	if (GapRadius == 0) {
		GapRadius = Class->GapRadiusInCells;
	}

	// Objects deleted while the game is inactive stay in the object lists and the map's layers, where a look would read
	// them after they are freed.
	if (GameActive) {
		Close_Gap(*this);
	}

	IsGeneratingGap = false;
	HouseSet const houses = GapShroudedHouses;
	Release_Houses(*this, houses);
	if (!GameActive) {
		Invalidate_Friendly_Gaps();
		return;
	}

	if (houses.Any()) {
		for (int index = 0; index < Houses.Count(); index++) {
			HouseClass * const house = Houses[index];
			if (houses[house]) {
				house->IsVisionary = false;
				if (house->IsSpySatActive) {
					GapCircleClass(*this).For_Each_Cell([house](CellClass const & cell) {
						if (!cell.GapShrouded[house]) {
							Map.Shadow_Map_Cell(cell.CellID, house);
						}
					});
				}
			}
		}
		Map.All_To_Look();
	}
	Refresh_After_Gap_Change();
}


/// <summary>
/// Covers again every cell under a gap that a look uncovered and that no object of the shrouded house has in sight now
/// (FUN_00578100, which gamemd runs every 120 frames). An aircraft uncovers cells but does not keep them open.
/// </summary>
void Close_Unwatched_Gap_Cells(void)
{
	For_Each_Working_Gap([](BuildingClass const & gap) {Close_Gap(gap);});
}


/// <summary>
/// Takes the house out of every gap in place, so that what is revealed to it there stays open. The gaps hold again after
/// Restore_Gaps_For, and a gap put up later shrouds the house.
/// </summary>
void Lift_Gaps_For(HouseClass const * house)
{
	HouseSet lifted;
	lifted.Set(house);
	For_Each_Working_Gap([lifted](BuildingClass & gap) {
		Release_Houses(gap, gap.GapShroudedHouses & lifted);
	});
}


/// <summary>
/// Puts the house back under every working gap that would shroud it. The cells are only marked; the caller covers them.
/// </summary>
void Restore_Gaps_For(HouseClass const * house)
{
	For_Each_Working_Gap([house](BuildingClass & gap) {
		if (!gap.GapShroudedHouses[house] && Gap_Shrouds(gap, house)) {
			gap.GapShroudedHouses.Set(house);
			Mark_Gap(gap);
		}
	});
}


/// <summary>
/// Is the ground at the coordinate under a working gap of the player whose view is shown, or of an ally? The radar draws such ground at
/// half brightness (FUN_005864A0, from the radar pixel routine at 0x655BE0).
/// </summary>
bool Is_Under_Friendly_Gap(Coord const & coord)
{
	Refresh_Friendly_Gaps();
	if (FriendlyGapBits.empty()) {
		return(false);
	}
	int const level = coord.Z / LEVEL_LEPTON_H;
	int const offset = level / 2 + (level & 1);
	Cell const cell = coord.As_Cell() - Cell(offset, offset);
	return(Is_Friendly_Gap_Cell(cell) && ((level & 1) == 0 || Is_Friendly_Gap_Cell(cell + AdjacentCell[FACING_SE])));
}


/// <summary>
/// Makes the next Is_Under_Friendly_Gap work the friendly gaps out again. Call it when gaps change or the objects are replaced.
/// </summary>
void Invalidate_Friendly_Gaps(void)
{
	AreFriendlyGapsStale = true;
}


/// <summary>
/// Lifts each gap that a loaded house sees through with its spy satellite. Saves of Beta 37 and earlier keep such a house among
/// the shrouded ones although all the gap's ground is open to it, and the next pass would cover that ground.
/// </summary>
void Gap_Post_Load_Game(void)
{
	Invalidate_Friendly_Gaps();
	HouseSet satellites;
	for (int index = 0; index < Houses.Count(); index++) {
		if (Houses[index]->IsSpySatActive) {
			satellites.Set(Houses[index]);
		}
	}
	For_Each_Working_Gap([satellites](BuildingClass & gap) {
		HouseSet seeing = gap.GapShroudedHouses & satellites;
		if (seeing.Any()) {
			GapCircleClass(gap).For_Each_Cell([&seeing](CellClass const & cell) {
				seeing &= cell.IsMapped;
			});
			Release_Houses(gap, seeing);
		}
	});
}
