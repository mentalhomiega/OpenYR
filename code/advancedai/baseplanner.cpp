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

#include "advancedai/baseplanner.h"

#include "_map.h"
#include "_rules.h"
#include "advancedai/airules.h"
#include "advancedai/knowledge.h"
#include "advancedai/style.h"
#include "autotest.h"
#include "building.h"
#include "builtype.h"
#include "cell.h"
#include "dbgprint.h"
#include "factory.h"
#include "globals.h"
#include "house.h"
#include "houstype.h"
#include "rules.h"
#include "suprtype.h"
#include "swrules.h"
#include "unit.h"
#include "unittype.h"

#include <algorithm>
#include <vector>


// How far from the center of the base ore counts as in reach, in cells.
constexpr int ORE_REACH = 32;
// With less ore than this in reach, in credits, the house looks for another field, which must hold at least as much as FIELD_LEAST.
constexpr int ORE_LOW = 14000;
constexpr int FIELD_LEAST = 7000;
// With less than this in reach there is nothing left to harvest, and with more than the second value there is again.
constexpr int ORE_GONE = 1500;
constexpr int ORE_BACK = 5000;
// A refinery this near to a field serves it, and an enemy structure this near to one keeps the house away, in cells.
constexpr int FIELD_REACH = 18;
// The reason of a refinery that is wanted for its place alone.
static char const NO_REFINERY_AT_ORE[] = "no refinery at the ore";
constexpr int FIELD_DANGER = 28;
// How long the house tries to settle at a field.
constexpr int SETTLE_FRAMES = 6 * TICKS_PER_MINUTE;
// An enemy this near to it threatens the base.
constexpr int THREAT_REACH = 28;
// A plan that has not been started after this long is made anew.
constexpr int PLAN_FRAMES = 90 * TICKS_PER_SECOND;
// How long a structure is left out after the base had no room for it.
constexpr int NO_PLACE_FRAMES = 2 * TICKS_PER_MINUTE;
constexpr int BLOCK = KnowledgeClass::BLOCK_CELLS;
constexpr int BLOCKS_WIDE = KnowledgeClass::BLOCKS_WIDE;

// The rows of blocks one part of the search for a new field adds up.
constexpr int ROWS_AT_ONCE = 8;


namespace {

// What the house has standing or under way.
struct HoldingsType {
	DynamicVectorClass<BuildingTypeClass const *> Owned;
	std::vector<int> InProduction;		// Structure types the yards work on.
	int Defenses = 0;

	int Count(TypeList<BuildingTypeClass const *> const & list) const
	{
		int count = 0;
		for (int index = 0; index < Owned.Count(); index++) {
			count += list.Is_In_List(Owned[index]) ? 1 : 0;
		}
		return(count);
	}

	bool Has(BuildingTypeClass const & type) const {return(Owned.ID(&type) >= 0);}
};


HoldingsType Holdings(HouseClass const & house)
{
	HoldingsType holdings;
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass const & building = *Buildings[index];
		if (building.House != &house || !building.IsActive || building.Strength <= 0) {
			continue;
		}
		if (building.IsInLimbo) {
			continue;
		}
		holdings.Owned.Add(building.Class);
		for (int level = 0; level < building.UpgradeLevel; level++) {
			if (building.Upgrades[level] != NULL) {
				holdings.Owned.Add(building.Upgrades[level]);
			}
		}
		holdings.Defenses += building.Class->IsBaseDefense ? 1 : 0;
		if (building.Factory != NULL && building.Class->ToBuild == RTTI_BUILDINGTYPE && building.Factory->Get_Object() != NULL) {
			holdings.InProduction.push_back(building.Factory->Get_Object()->TClass->Fetch_Heap_ID());
		}
	}
	return(holdings);
}


// The structures of the house that make objects of a kind, and how many of them are at work.
struct FactoriesType {
	int Count = 0;
	int Busy = 0;
	bool TakeTurns = false;		// Only one of them works at a time, and each further one makes that one faster.

	bool Are_Busy(void) const {return(Count > 0 && Busy >= (TakeTurns ? 1 : Count));}
};


FactoriesType Factories_For(HouseClass const & house, RTTIType kind)
{
	FactoriesType factories;
	factories.TakeTurns = !Rule->IsAllowParallelAIQueues;
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass const & building = *Buildings[index];
		if (building.House == &house && !building.IsInLimbo && building.Class->ToBuild == kind && !building.Class->IsNaval) {
			factories.Count++;
			factories.Busy += building.Factory != NULL ? 1 : 0;
		}
	}
	return(factories);
}


// Whether the house may plan the structure. The rules leave some of the key structures out of AIBuildThis.
bool Is_Candidate(HouseClass const & house, BuildingTypeClass const & type)
{
	if (house.May_Plan_Structure(type)) {
		return(true);
	}
	for (TypeList<BuildingTypeClass const *> const * list : {&Rule->BuildPower, &Rule->BuildRefinery, &Rule->BuildBarracks, &Rule->BuildWeapons, &Rule->BuildRadar, &Rule->BuildTech}) {
		if (list->Is_In_List(&type)) {
			return(house.Is_Acted_Candidate(&type));
		}
	}
	return(false);
}


// The structure to start now for the prerequisites of a type, NULL when none is missing or the house cannot have it. A prerequisite counts
// even when the rules leave it out of AIBuildThis.
BuildingTypeClass const * Missing_Step_To(HouseClass const & house, TechnoTypeClass const & wanted, HoldingsType const & holdings, int depth = 0)
{
	constexpr int MAX_DEPTH = 4;
	for (int index = 0; index < wanted.Prerequisite.Count(); index++) {
		int const entry = wanted.Prerequisite[index];
		TypeList<int> const * const group = entry < 0 ? Rule->Prerequisite_Group_Buildings(entry) : NULL;
		std::vector<BuildingTypeClass const *> choices;
		for (int member = 0; member < (group != NULL ? group->Count() : 1); member++) {
			int const type = group != NULL ? (*group)[member] : entry;
			if (type >= 0 && type < BuildingTypes.Count()) {
				choices.push_back(BuildingTypes[type]);
			}
		}
		if (std::any_of(choices.begin(), choices.end(), [&](BuildingTypeClass const * type) { return(holdings.Has(*type)); })) {
			continue;
		}
		BuildingTypeClass const * cheapest = NULL;
		for (BuildingTypeClass const * type : choices) {
			if (!house.Is_Acted_Candidate(type)) {
				continue;
			}
			BuildingTypeClass const * step = type;
			if (!house.Can_Build_By_The_Rules(*type)) {
				step = depth < MAX_DEPTH ? Missing_Step_To(house, *type, holdings, depth + 1) : NULL;
			}
			if (step != NULL && (cheapest == NULL || step->Raw_Cost() < cheapest->Raw_Cost())) {
				cheapest = step;
			}
		}
		return(cheapest);
	}
	return(NULL);
}


// The structure to start now on the way to a wanted one: the wanted one itself, or a missing prerequisite of it.
BuildingTypeClass const * First_Step_To(HouseClass const & house, BuildingTypeClass const * wanted, HoldingsType const & holdings)
{
	return(wanted == NULL || house.Can_Build_By_The_Rules(*wanted) ? wanted : Missing_Step_To(house, *wanted, holdings));
}


// The structure to start now for the first ship that can shoot far inland; NULL when the house can make one, or never will.
BuildingTypeClass const * Step_To_Siege_Ship(HouseClass const & house, HoldingsType const & holdings)
{
	constexpr int SIEGE_REACH = 12;
	UnitTypeClass const * cheapest = NULL;
	for (int index = 0; index < UnitTypes.Count(); index++) {
		UnitTypeClass const & type = *UnitTypes[index];
		if (!AdvancedAIRoles::Is_Ship(type) || AdvancedAIRoles::Ground_Reach(type) < SIEGE_REACH || !AdvancedAIRoles::Is_Fighter(type) || house.Can_Build(&type, false, false) != 1) {
			continue;
		}
		if (house.Can_Build_By_The_Rules(type)) {
			return(NULL);
		}
		cheapest = cheapest == NULL || type.Raw_Cost() < cheapest->Raw_Cost() ? &type : cheapest;
	}
	return(cheapest != NULL ? Missing_Step_To(house, *cheapest, holdings) : NULL);
}


// The construction yard closest to a cell, or NULL.
BuildingClass const * Closest_Yard(HouseClass const & house, Cell const & cell)
{
	BuildingClass const * closest = NULL;
	for (int index = 0; index < house.ConYards.Count(); index++) {
		BuildingClass const * const yard = house.ConYards[index];
		if (closest == NULL || AdvancedAIRules::Cells_Between(yard->Get_Cell(), cell) < AdvancedAIRules::Cells_Between(closest->Get_Cell(), cell)) {
			closest = yard;
		}
	}
	return(closest);
}


int Refineries_Near(HouseClass const & house, Cell const & cell)
{
	int count = 0;
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass const & building = *Buildings[index];
		count += building.House == &house && !building.IsInLimbo && Rule->BuildRefinery.Is_In_List(building.Class) && AdvancedAIRules::Cells_Between(building.Get_Cell(), cell) <= FIELD_REACH ? 1 : 0;
	}
	return(count);
}


int Weight_By_Ore(HouseClass const & house, Cell const & cell, int tie_breaker, int context)
{
	Cell const ore(context % MAP_CELL_W, context / MAP_CELL_W);
	int const from_ore = AdvancedAIRules::Cells_Between(cell, ore);
	int const from_base = AdvancedAIRules::Cells_Between(cell, house.Base.PlacementCenter);
	return(tie_breaker + (from_ore * 2 + from_base) * 1000);
}

} // namespace


int BasePlannerClass::Refineries_Wanted(HouseClass const & house) const
{
	return(AdvancedAIRules::Refineries_For_Ore(OreWorth));
}


int BasePlannerClass::Harvesters_Worth_It(void) const
{
	return(IsOreGone ? 0 : AdvancedAIRules::Harvesters_For_Ore(OreInReach));
}


// Whether a refinery was to stand at this ore lately, and the base had no place near enough. The base grows, so it is tried again later.
bool BasePlannerClass::Is_Too_Far(Cell const & ore) const
{
	constexpr int TRY_AGAIN = 5 * TICKS_PER_MINUTE;
	constexpr int SAME = 10;		// The middle of a field moves as it is harvested.
	return(FarOre != Cell(0, 0) && Frame - FarOreFrame < TRY_AGAIN && AdvancedAIRules::Cells_Between(FarOre, ore) <= SAME);
}


bool BasePlannerClass::Has_No_Place(int type) const
{
	return(std::any_of(NoPlace.begin(), NoPlace.end(), [&](NoPlaceType const & entry) { return(entry.Type == type && Frame - entry.Frame < NO_PLACE_FRAMES); }));
}


/// <summary>
/// The vehicle to build for another construction yard: when the house has lost its last one, and a second one when it has more money than
/// one yard can spend.
/// </summary>
/// <returns>The vehicle to start now, or NULL.</returns>
UnitTypeClass const * BasePlannerClass::Base_Unit_To_Build(HouseClass & house) const
{
	UnitTypeClass const * const type = house.Country_Unit(Rule->BaseUnit);
	int const money = house.Available_Money();
	int const yards = std::max(money > 4 * AdvancedAIRules::RICH ? 3 : money > AdvancedAIRules::RICH ? 2 : 1, NewField != Cell(0, 0) ? 2 : 1);
	if (type == NULL || house.ConYards.Count() >= yards) {
		return(NULL);
	}
	if (house.Count_Owned(house.UQuantity, Rule->BaseUnit) > 0 || house.Factory_Producing_This(type) != NULL || !house.Can_Build_By_The_Rules(*type)) {
		return(NULL);
	}
	return(type);
}


/// <summary>
/// Has the vehicles that become a construction yard do so, at the next ore field when the house needs one. The hunt mission looks for a
/// clear spot and tries again, where a base is too crowded to unfold on the spot.
/// </summary>
void BasePlannerClass::Deploy_Base_Units(HouseClass & house)
{
	// The first one of the match unfolds by itself.
	bool const is_only_hope = house.ConYards.Count() == 0;
	if (is_only_hope && Frame < TICKS_PER_MINUTE) {
		return;
	}
	for (int index = 0; index < Units.Count(); index++) {
		UnitClass & unit = *Units[index];
		// One that its war factory still lets out would never get out of the door with another order.
		if (unit.House != &house || !unit.IsActive || unit.IsInLimbo || unit.IsTethered || !Rule->BaseUnit.Is_In_List(unit.Class) || unit.IsDeploying || (unit.NavCom != NULL && unit.CurrentMission != MISSION_HUNT)) {
			continue;
		}
		if (!is_only_hope && NewField != Cell(0, 0) && unit.CurrentMission != MISSION_HUNT && AdvancedAIRules::Cells_Between(unit.Get_Cell(), NewField) > 4) {
			unit.Assign_Mission(MISSION_MOVE);
			unit.Assign_Destination(&Map[NewField]);
			continue;
		}
		// The hunt mission finds a clear spot within 4 cells and unfolds there. Without one it only shuffles about, so the vehicle is sent to
		// where there is room.
		if (unit.CurrentMission != MISSION_HUNT) {
			if (unit.MissionQueue != MISSION_HUNT) {
				unit.Assign_Mission(MISSION_HUNT);
			}
			continue;
		}
		constexpr int NEAR_SPOT = 4;
		constexpr int ROOM = 5;
		Cell const corner = Map.Nearby_Location(unit.Get_Cell(), SPEED_TRACK, -1, MZONE_NORMAL, false, Point2D(ROOM, ROOM));
		Cell const spot(corner.X + ROOM / 2, corner.Y + ROOM / 2);
		if (corner != Cell(0, 0) && AdvancedAIRules::Cells_Between(unit.Get_Cell(), spot) > NEAR_SPOT) {
			AUTOTEST_LOG("aireason %s finds no room for its %s, and sends it to %d,%d, frame %d\n", house.Class->Name(), unit.Class->Name(), spot.X, spot.Y, Frame);
			unit.Assign_Mission(MISSION_MOVE);
			unit.Assign_Destination(&Map[spot]);
		}
	}
}


/// <summary>
/// Adds up the ore the house's harvesters can reach from its construction yards, and finds the place that needs a refinery most. When the
/// ore runs low, looks for another field.
/// </summary>
void BasePlannerClass::Look_For_Ore(HouseClass & house)
{
	// The oldest yard is home. A new one elsewhere does not move the base there.
	if (house.ConYards.Count() > 0) {
		house.Base.PlacementCenter = house.ConYards[0]->Get_Cell();
	} else if (house.Base.PlacementCenter == Cell(0, 0)) {
		// The computer took over for a player who had no yard left.
		house.Base.PlacementCenter = house.Starting_Cell_Or_Default();
	}
	OreInReach = 0;
	OreWorth = 0;
	OreCell = Cell(0, 0);
	int best = 0;
	for (int index = 0; index < std::max(1, house.ConYards.Count()); index++) {
		Cell const center = house.ConYards.Count() > 0 ? house.ConYards[index]->Get_Cell() : house.Base.PlacementCenter;
		// A second yard at home has nothing to add.
		if (index > 0 && AdvancedAIRules::Cells_Between(center, house.Base.PlacementCenter) <= FIELD_REACH) {
			continue;
		}
		OreFieldType const field = Ore_Around(center);
		OreInReach += field.Credits;
		OreWorth += field.Worth;
		int const need = field.Credits / (Refineries_Near(house, field.Middle) + 1);
		if (need > best) {
			best = need;
			OreCell = field.Middle;
		}
	}
	if (OreInReach >= ORE_BACK) {
		IsOreGone = false;
	}
	Look_For_New_Field(house);
}


/// <summary>
/// Starts the search for the field of the next construction yard when the ore in reach runs low. A yard that stands at the last one, or
/// too much time, ends that one.
/// </summary>
void BasePlannerClass::Look_For_New_Field(HouseClass & house)
{
	BuildingClass const * const yard = Closest_Yard(house, NewField);
	if (NewField != Cell(0, 0) && (yard == NULL || AdvancedAIRules::Cells_Between(yard->Get_Cell(), NewField) <= FIELD_REACH / 2 || Frame - NewFieldFrame > SETTLE_FRAMES)) {
		NewField = Cell(0, 0);
	}
	if (SearchRow >= 0 || NewField != Cell(0, 0) || house.ConYards.Count() == 0 || OreInReach >= ORE_LOW || house.Available_Money() > AdvancedAIRules::RICH || Frame - NewFieldFrame < SETTLE_FRAMES) {
		return;
	}
	SearchRow = 0;
	BlockCredits.assign(BLOCKS_WIDE * BLOCKS_WIDE, 0);
	Fields.clear();
}


/// <summary>
/// Ends a search from a save that does not hold the ore of every block, or stands at a row no part of a search begins with.
/// </summary>
void BasePlannerClass::Check_Saved_Search(void)
{
	bool const is_adding_up = SearchRow >= 0 && SearchRow < BLOCKS_WIDE;
	if (is_adding_up && (SearchRow % ROWS_AT_ONCE != 0 || BlockCredits.size() != BLOCKS_WIDE * BLOCKS_WIDE)) {
		SearchRow = -1;
		BlockCredits.clear();
	}
}


/// <summary>
/// Does a part of the search for a new field: adds up the ore of some rows of the map, ranks the fields once that is done, and then tries one
/// of them at a time, the best first. The whole search takes too long for one frame.
/// It reads the ore of ground the house has not seen, as the original computer player does when it sends its miners. A person knows
/// the ore of a map only from its preview or from having played there.
/// </summary>
void BasePlannerClass::Search_On(HouseClass & house, KnowledgeClass const & knowledge)
{
	if (SearchRow < 0) {
		return;
	}
	if (SearchRow < BLOCKS_WIDE) {
		// Every second cell each way will do.
		constexpr int STEP = 2;
		for (int y = SearchRow * BLOCK; y < (SearchRow + ROWS_AT_ONCE) * BLOCK; y += STEP) {
			for (int x = 0; x < BLOCKS_WIDE * BLOCK; x += STEP) {
				Cell const cell(x, y);
				if (Map.In_Local_Radar(cell)) {
					BlockCredits[y / BLOCK * BLOCKS_WIDE + x / BLOCK] += Map[cell].Tiberium_Value() * STEP * STEP;
				}
			}
		}
		SearchRow += ROWS_AT_ONCE;
		if (SearchRow >= BLOCKS_WIDE) {
			Rank_Fields(house, knowledge);
		}
		return;
	}

	if (Fields.empty()) {
		if (OreInReach < ORE_GONE && !IsOreGone) {
			IsOreGone = true;
			OreGoneFrame = Frame;
			AUTOTEST_LOG("aireason %s has no ore left: %d credits in reach, frame %d\n", house.Class->Name(), OreInReach, Frame);
		}
		// None is free now, so it looks again in a minute.
		NewFieldFrame = Frame - SETTLE_FRAMES + TICKS_PER_MINUTE;
		SearchRow = -1;
		return;
	}
	Cell const middle = Fields.back().Middle;
	Fields.pop_back();
	int const zone = Map.Get_Cell_Zone(Map.Nearby_Location(house.Base.PlacementCenter, SPEED_TRACK), MZONE_NORMAL, false);
	Cell const place = Map.Nearby_Location(middle, SPEED_TRACK, zone, MZONE_NORMAL, false, Point2D(5, 5), true);
	if (place != Cell(0, 0) && AdvancedAIRules::Cells_Between(place, middle) <= FIELD_REACH / 2) {
		NewField = place;
		IsOreGone = false;
		NewFieldFrame = Frame;
		SearchRow = -1;
		AUTOTEST_LOG("aireason %s goes for the ore at %d,%d: %d credits left in reach, frame %d\n", house.Class->Name(), place.X, place.Y, OreInReach, Frame);
	}
}


/// <summary>
/// Lists the ore fields for another yard, the best last: much ore, near the base, and no known enemy structure beside it.
/// </summary>
void BasePlannerClass::Rank_Fields(HouseClass const & house, KnowledgeClass const & knowledge)
{
	Cell const home = house.Base.PlacementCenter;
	for (int row = 1; row < BLOCKS_WIDE - 1; row++) {
		for (int column = 1; column < BLOCKS_WIDE - 1; column++) {
			int total = 0;
			for (int side = 0; side < 9; side++) {
				total += BlockCredits[(row + side / 3 - 1) * BLOCKS_WIDE + column + side % 3 - 1];
			}
			Cell const middle(column * BLOCK + BLOCK / 2, row * BLOCK + BLOCK / 2);
			int const value = std::min(total, 3 * ORE_LOW) / (AdvancedAIRules::Cells_Between(middle, home) + 25);
			if (total < FIELD_LEAST || value <= 0 || Refineries_Near(house, middle) > 0) {
				continue;
			}
			bool const is_taken = std::any_of(knowledge.Sightings().begin(), knowledge.Sightings().end(), [&](SightingType const & sighting) {
				return(sighting.Is_Building() && AdvancedAIRules::Cells_Between(sighting.Place, middle) <= FIELD_DANGER);
			});
			if (!is_taken) {
				Fields.push_back({value, middle});
			}
		}
	}
	std::reverse(Fields.begin(), Fields.end());
	std::stable_sort(Fields.begin(), Fields.end(), [](FieldType const & left, FieldType const & right) { return(left.Value < right.Value); });
	BlockCredits.clear();
}


BasePlannerClass::OreFieldType BasePlannerClass::Ore_Around(Cell const & center)
{
	long long total = 0;
	long long sum_x = 0;
	long long sum_y = 0;
	long long weights = 0;
	long long worth = 0;
	for (int y = center.Y - ORE_REACH; y <= center.Y + ORE_REACH; y++) {
		for (int x = center.X - ORE_REACH; x <= center.X + ORE_REACH; x++) {
			Cell const cell(x, y);
			if (!Map.In_Local_Radar(cell)) {
				continue;
			}
			int const value = Map[cell].Tiberium_Value();
			if (value <= 0) {
				continue;
			}
			total += value;
			// Near ore counts for more, so that two fields on opposite sides do not meet in the middle.
			int const distance = AdvancedAIRules::Cells_Between(cell, center);
			int const away = distance + 4;
			worth += value * AdvancedAIRules::Ore_Share(distance) / 100;
			long long const weight = value * 1000LL / (away * away);
			sum_x += x * weight;
			sum_y += y * weight;
			weights += weight;
		}
	}
	OreFieldType field;
	field.Credits = static_cast<int>(std::min(total, 1000000LL));
	field.Worth = static_cast<int>(std::min(worth, 1000000LL));
	field.Middle = weights > 0 ? Cell(static_cast<int>(sum_x / weights), static_cast<int>(sum_y / weights)) : center;
	return(field);
}


bool BasePlannerClass::Is_Saving(HouseClass & house) const
{
	if (!IsUrgent || Wanted < STRUCT_FIRST || Wanted >= BuildingTypes.Count() || house.ConYards.Count() == 0) {
		return(false);
	}
	return(house.Available_Money() < BuildingTypes[Wanted]->Cost_Of(&house));
}


// Whether a structure brings a superweapon that strikes at the enemy's base or army.
static bool Has_Strike_Weapon(BuildingTypeClass const & type)
{
	auto const strikes = [](int number) {
		if (number < 0 || number >= SuperWeaponTypes.Count()) {
			return(false);
		}
		SuperWeaponTypeClass const & power = *SuperWeaponTypes[number];
		switch (static_cast<SuperRules::AITarget>(power.Keys.AITargeting)) {
			case SuperRules::AITarget::Nuke:
			case SuperRules::AITarget::LightningStorm:
			case SuperRules::AITarget::PsychicDominator:
			case SuperRules::AITarget::MultiMissile:
				return(true);

			case SuperRules::AITarget::Default:
				return(power.Type == SUPER_MULTI_MISSILE || power.Type == SUPER_LIGHTNING_STORM || power.Type == SUPER_PSYCHIC_DOMINATOR);

			default:
				return(false);
		}
	};
	return(strikes(type.SuperWeapon) || strikes(type.SuperWeapon2) || std::any_of(type.SuperWeaponList.begin(), type.SuperWeaponList.end(), strikes));
}


static bool Brings_Power(BuildingTypeClass const & type)
{
	return(type.SuperWeapon != SUPER_NONE || type.SuperWeapon2 != SUPER_NONE || type.SuperWeaponList.Count() > 0);
}


// An upgrade needs a structure of the house that has room for it.
static bool Has_Room_For(HouseClass const & house, BuildingTypeClass const & type)
{
	return(type.PowersUpBuilding.empty() || house.Where_To_Place_Upgrade(&type) != CELL_NONE);
}


// The cheapest structure with such a weapon the house can build and has none of, or NULL.
static BuildingTypeClass const * Next_Strike_Structure(HouseClass & house, HoldingsType const & holdings)
{
	BuildingTypeClass const * choice = NULL;
	for (int index = 0; index < BuildingTypes.Count(); index++) {
		BuildingTypeClass const & type = *BuildingTypes[index];
		if ((choice == NULL || type.Raw_Cost() < choice->Raw_Cost()) && Has_Strike_Weapon(type) && house.May_Plan_Structure(type) && !holdings.Has(type) && Has_Room_For(house, type) && house.Can_Build_By_The_Rules(type)) {
			choice = &type;
		}
	}
	return(choice);
}


/// <summary>
/// Picks the next structure by need. The first need in the list that the house can do something about wins.
/// </summary>
BasePlannerClass::ChoiceType BasePlannerClass::Choose(HouseClass & house, KnowledgeClass const & knowledge, NavalNeedType const & naval) const
{
	HoldingsType holdings = Holdings(house);
	int const money = house.Available_Money();
	int const minutes = Frame / TICKS_PER_MINUTE;
	// Then the time to build things is what is short, and more ore would not help.
	bool const is_rich = money > AdvancedAIRules::RICH;
	UnitTypeClass const * const base_unit = house.Country_Unit(Rule->BaseUnit);

	auto step = [&](BuildingTypeClass const * wanted, char const * reason, bool urgent) {
		ChoiceType choice;
		BuildingTypeClass const * type = First_Step_To(house, wanted, holdings);
		bool const under_way = type != NULL && std::find(holdings.InProduction.begin(), holdings.InProduction.end(), type->Fetch_Heap_ID()) != holdings.InProduction.end();
		if (type != NULL && !under_way && !Has_No_Place(type->HeapID)) {
			choice.Type = type->Fetch_Heap_ID();
			choice.Reason = reason;
			choice.IsUrgent = urgent;
		}
		return(choice);
	};

	int const refineries = holdings.Count(Rule->BuildRefinery);
	int const barracks = holdings.Count(Rule->BuildBarracks);
	int const shipyards = holdings.Count(Rule->Shipyard);
	FactoriesType const vehicles = Factories_For(house, RTTI_UNITTYPE);
	FactoriesType const soldiers = Factories_For(house, RTTI_INFANTRYTYPE);
	int const refineries_wanted = Refineries_Wanted(house);
	BuildingTypeClass const * const refinery = house.Get_First_Acted(Rule->BuildRefinery);
	BuildingTypeClass const * const weapons = house.Get_First_Acted(Rule->BuildWeapons);
	BuildingTypeClass const * const radar = house.Get_First_Acted(Rule->BuildRadar);
	BuildingTypeClass const * const tech = house.Get_First_Acted(Rule->BuildTech);
	BuildingTypeClass const * const shipyard = house.Get_First_Acted(Rule->Shipyard);

	// What the enemies' army is worth above ours calls for defenses, and so does each structure lost lately.
	long long enemy_army = 0;
	bool is_threatened = false;
	for (SightingType const & sighting : knowledge.Sightings()) {
		if (!sighting.Is_Building() && sighting.Is_Armed()) {
			enemy_army += sighting.Worth();
			is_threatened |= sighting.IsPlaceKnown && AdvancedAIRules::Cells_Between(sighting.Place, house.Base.PlacementCenter) <= THREAT_REACH;
		}
	}
	long long lost = 0;
	for (HouseClass::ForceKindsType const & losses : house.RecentBaseLosses) {
		lost += losses.Total();
	}
	int const limit = std::max(house.Base_Defense_Limit(), 6);
	PlayStyleWeightsType const & style = Play_Style_Weights(house.PlayStyle);
	int const defenses_wanted = std::min(limit, AdvancedAIRules::Defenses_Wanted(minutes, enemy_army, lost) * style.Defenses / 100);

	auto defense = [&](char const * reason) {
		ChoiceType choice;
		choice.Reason = reason;
		return(choice);
	};

	BuildingTypeClass const * const strike = minutes >= 12 ? Next_Strike_Structure(house, holdings) : NULL;
	bool const short_of_power = house.Drain > house.Power && !house.Is_Power_Blackout() && !house.Is_Being_Drained();
	ChoiceType choice;
	auto want = [&](bool needed, BuildingTypeClass const * type, char const * reason, bool urgent) {
		if (choice.Reason == NULL && needed && type != NULL) {
			choice = step(type, reason, urgent);
		}
	};
	bool const may_guard = holdings.Defenses < limit && !Has_No_Place(STRUCT_NONE);
	auto guard = [&](bool needed, char const * reason) {
		if (choice.Reason == NULL && needed && may_guard) {
			choice = defense(reason);
		}
	};

	// Until enemies come near, the yard has better things to do than defenses. Later the base has some in any case.
	constexpr int QUIET_MINUTES = 12;
	bool const is_quiet = !is_threatened && lost == 0 && minutes < QUIET_MINUTES;
	auto first_defenses = [&](int count) { guard(!is_quiet && holdings.Defenses < count, "first defenses"); };

	want(short_of_power, short_of_power ? house.AI_Power_Structure() : NULL, "short of power", true);
	want(barracks == 0 && money > 5000, house.Get_First_Acted(Rule->BuildBarracks), "no barracks, money at hand", false);
	guard(is_threatened && holdings.Defenses < 2 && money > 3000, "enemies near the base");
	want(refineries == 0 && !IsOreGone, refinery, "no refinery", true);
	want(vehicles.Count == 0, weapons, "no war factory", true);
	if (IsOreGone && money < AdvancedAIRules::WELL_OFF) {
		// What is left goes into the army.
		want(barracks == 0, house.Get_First_Acted(Rule->BuildBarracks), "no barracks", false);
		return(choice);
	}
	want(shipyards < std::min(naval.Yards, 1), shipyard, "ships are needed", false);
	want(!is_rich && OreCell != Cell(0, 0) && OreInReach >= FIELD_LEAST / 2 && Refineries_Near(house, OreCell) == 0 && refineries > 0 && !Is_Too_Far(OreCell), refinery, NO_REFINERY_AT_ORE, true);
	want(!is_rich && refineries < std::min(2, refineries_wanted), refinery, "ore to harvest", true);
	want(barracks == 0, house.Get_First_Acted(Rule->BuildBarracks), "no barracks", false);
	// The money at the start is only worth something once it is spent, and barracks turn it into an army the soonest.
	BuildingTypeClass const * const camp = house.Get_First_Acted(Rule->BuildBarracks);
	if (is_rich && soldiers.TakeTurns && !naval.IsMainForce) {
		auto camps = [&](int count) { want(soldiers.Count < count, camp, "more barracks, much money unspent", false); };
		auto plants = [&](int count) { want(vehicles.Count < count, weapons, "more war factories, much money unspent", false); };
		camps(2);
		first_defenses(1);
		camps(3);
		plants(2);
		if (base_unit != NULL && !house.Can_Build_By_The_Rules(*base_unit)) {
			want(true, Missing_Step_To(house, *base_unit, holdings), "for another construction yard, much money unspent", false);
		}
		first_defenses(2);
		camps(5);
		plants(3);
		want(radar != NULL && !holdings.Has(*radar), radar, "no radar, much money unspent", false);
		camps(6);
		plants(4);
		want(tech != NULL && !holdings.Has(*tech), tech, "no tech center, much money unspent", false);
		want(strike != NULL, strike, "a superweapon, much money unspent", false);
		first_defenses(4);
		camps(8);
		plants(7);
	} else if (money > AdvancedAIRules::WELL_OFF && !naval.IsMainForce) {
		bool const is_ore_worth_it = money < AdvancedAIRules::ORE_IS_NOTHING;
		want(vehicles.Count < 2, weapons, "second war factory, much money unspent", false);
		want(soldiers.Count < 2, camp, "second barracks, much money unspent", false);
		want(is_ore_worth_it && refineries < std::min(2, refineries_wanted), refinery, "ore to harvest", false);
		first_defenses(1);
		want(soldiers.Count < 3, camp, "more barracks, much money unspent", false);
		want(is_ore_worth_it && refineries < std::min(3, refineries_wanted), refinery, "ore to harvest", false);
		first_defenses(2);
		if (is_rich && base_unit != NULL && !house.Can_Build_By_The_Rules(*base_unit)) {
			want(true, Missing_Step_To(house, *base_unit, holdings), "for another construction yard, much money unspent", false);
		}
		want(soldiers.Count < 4 && soldiers.Are_Busy(), camp, "more barracks, much money unspent", false);
		want(vehicles.Count < 3 && vehicles.Are_Busy(), weapons, "more war factories, much money unspent", false);
	}
	// Money does not limit them, and a yard is done with one long before the next factory.
	first_defenses(is_rich ? 4 : std::min(2, defenses_wanted));
	want(naval.IsMainForce && shipyards > 0, Step_To_Siege_Ship(house, holdings), "for ships with a long reach", false);
	want(is_rich && vehicles.Count < 2, weapons, "second war factory, much money unspent", false);
	if (is_rich && base_unit != NULL && !house.Can_Build_By_The_Rules(*base_unit)) {
		want(true, Missing_Step_To(house, *base_unit, holdings), "for another construction yard, much money unspent", false);
	}
	want(vehicles.Count >= 2 && shipyards < naval.Yards, shipyard, "ships are the main force, money unspent", false);
	want(is_rich && soldiers.Count < 2, house.Get_First_Acted(Rule->BuildBarracks), "second barracks, much money unspent", false);
	want(is_rich && vehicles.Count < 4, weapons, "more war factories, much money unspent", false);
	want(is_rich && soldiers.Count < 3, house.Get_First_Acted(Rule->BuildBarracks), "more barracks, much money unspent", false);
	want(soldiers.Are_Busy() && soldiers.Count < 2 && money > 15000, house.Get_First_Acted(Rule->BuildBarracks), "barracks busy, much money unspent", false);
	want(vehicles.Are_Busy() && vehicles.Count < 4 && money > 5000 + vehicles.Count * 3000, weapons, "war factories busy, much money unspent", false);
	want(is_rich && radar != NULL && !holdings.Has(*radar), radar, "no radar, much money unspent", false);
	want(is_rich && tech != NULL && !holdings.Has(*tech), tech, "no tech center, much money unspent", false);
	want(style.IsFactoryFirst && vehicles.Count < 2 && refineries >= std::min(2, refineries_wanted), weapons, "second war factory, by its style", false);
	want(!is_rich && refineries < std::min(3, refineries_wanted), refinery, "ore to harvest", true);
	want(radar != NULL && !holdings.Has(*radar), radar, "no radar", false);
	want(vehicles.Count < 2, weapons, "second war factory", false);
	if (base_unit != NULL && !house.Can_Build_By_The_Rules(*base_unit)) {
		want(minutes >= 5, Missing_Step_To(house, *base_unit, holdings), "for another construction yard", false);
	}
	want(minutes >= 10 && holdings.Defenses >= 2 && tech != NULL && !holdings.Has(*tech), tech, "no tech center", false);
	guard(holdings.Defenses < defenses_wanted, "enemies about");
	want(!is_rich && refineries < refineries_wanted, refinery, "ore to harvest", false);
	want(tech != NULL && !holdings.Has(*tech), tech, "no tech center", false);
	if (strike != NULL) {
		want(money > strike->Raw_Cost() + 2000, strike, "a superweapon", false);
	}
	want(vehicles.Are_Busy() && vehicles.Count < (is_rich ? 8 : 5) && money > 2500 + vehicles.Count * 500, weapons, "war factories busy, money unspent", false);
	want(soldiers.Are_Busy() && soldiers.Count < (is_rich ? 5 : 3) && money > 4000, house.Get_First_Acted(Rule->BuildBarracks), "barracks busy, money unspent", false);
	if (choice.Reason != NULL) {
		return(choice);
	}

	// The rest of what the side has, the cheapest first, once it can be paid at once.
	BuildingTypeClass const * next = NULL;
	for (int index = 0; index < BuildingTypes.Count(); index++) {
		BuildingTypeClass const * type = BuildingTypes[index];
		if (house.May_Plan_Structure(*type) && !Has_No_Place(type->HeapID) && !type->IsBaseDefense && !type->IsNaval && !holdings.Has(*type) && (type->PowersUpBuilding.empty() || Brings_Power(*type)) && Has_Room_For(house, *type)
			&& type->Raw_Cost() <= money && (next == NULL || type->Raw_Cost() < next->Raw_Cost()) && house.Can_Build_By_The_Rules(*type)) {
			next = type;
		}
	}
	want(next != NULL, next, "money for more", false);
	guard(money > 6000 && vehicles.Count > 0, "money unspent");
	return(choice);
}


/// <summary>
/// Sells one structure when the ore is gone and the money with it: first what only made money, then factories beyond the first, then what
/// neither makes, powers, defends nor unlocks anything the army needs.
/// </summary>
void BasePlannerClass::Sell_For_Army(HouseClass & house)
{
	constexpr int POOR = 1500;
	// Ore grows again, so one refinery and the yard stay for a while.
	constexpr int HOPE_FRAMES = 5 * TICKS_PER_MINUTE;
	bool const is_hopeless = Frame - OreGoneFrame >= HOPE_FRAMES;

	if (!IsOreGone || house.Available_Money() >= POOR) {
		return;
	}
	HoldingsType const holdings = Holdings(house);
	int const plants = Factories_For(house, RTTI_UNITTYPE).Count;
	int const camps = Factories_For(house, RTTI_INFANTRYTYPE).Count;
	BuildingClass * choice = NULL;
	int best = 0;
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass & building = *Buildings[index];
		BuildingTypeClass const & type = *building.Class;
		if (building.House != &house || !building.IsActive || building.IsInLimbo || building.Strength <= 0 || !building.Can_Demolish() || type.IsBaseDefense || type.IsWall || type.ProduceCashAmount > 0) {
			continue;
		}
		int rank = 0;
		if (Rule->BuildRefinery.Is_In_List(&type)) {
			rank = is_hopeless || holdings.Count(Rule->BuildRefinery) > 1 ? 5 : 0;
		} else if (type.ToBuild == RTTI_UNITTYPE) {
			rank = plants > 1 ? 4 : 0;
		} else if (type.ToBuild == RTTI_INFANTRYTYPE) {
			rank = camps > 1 ? 4 : 0;
		} else if (type.ToBuild == RTTI_BUILDINGTYPE) {
			rank = house.ConYards.Count() > 1 && is_hopeless ? 3 : 0;
		} else if (type.ToBuild == RTTI_AIRCRAFTTYPE || type.IsHelipad) {
			rank = 0;
		} else if (type.Power > 0) {
			// Only what the rest of the base does not draw.
			rank = house.Power - house.Drain > type.Power ? 2 : 0;
		} else if (!Rule->BuildTech.Is_In_List(&type) && !Rule->BuildRadar.Is_In_List(&type) && !Rule->RepairBay.Is_In_List(&type) && type.SuperWeapon == SUPER_NONE && type.SuperWeapon2 == SUPER_NONE && type.SuperWeaponList.Count() == 0) {
			rank = 1;
		}
		// The most expensive of a kind first.
		int const value = rank * 100000 + building.Refund_Amount();
		if (rank > 0 && value > best) {
			best = value;
			choice = &building;
		}
	}
	if (choice != NULL) {
		AUTOTEST_LOG("aireason %s sells %s for its army: no ore, money %d, frame %d\n", house.Class->Name(), choice->Class->Name(), house.Available_Money(), Frame);
		choice->Assign_Planning_Path();
	}
}


void BasePlannerClass::Note_No_Place(int type)
{
	std::erase_if(NoPlace, [&](NoPlaceType const & entry) { return(entry.Type == type); });
	NoPlace.push_back({type, Frame});
}


/// <summary>
/// Puts the next structure on the base plan. What the house lost is not rebuilt by itself: the plan starts from what stands now.
/// </summary>
void BasePlannerClass::Plan(HouseClass & house, KnowledgeClass const & knowledge, NavalNeedType const & naval)
{
	HoldingsType const holdings = Holdings(house);
	std::vector<int> yards = holdings.InProduction;
	if (static_cast<int>(yards.size()) >= house.ConYards.Count()) {
		return;
	}

	bool const outdated = !IsStarted || Frame >= PlanFrame + PLAN_FRAMES;
	bool const is_yard_blocked = !house.IsNavalPlaceable;
	house.IsNavalPlaceable = true;
	bool pending = false;
	for (int index = house.Base.Nodes.Count() - 1; index >= 0; index--) {
		BaseNodeClass const & node = house.Base.Nodes[index];
		if (node.Type >= STRUCT_FIRST && house.Base.Is_Built(index)) {
			continue;
		}
		auto const working = std::find(yards.begin(), yards.end(), static_cast<int>(node.Type));
		if (working != yards.end()) {
			yards.erase(working);
			continue;
		}
		bool const is_blocked = is_yard_blocked && node.Type >= STRUCT_FIRST && BuildingTypes[node.Type]->IsNaval;
		if (is_blocked) {
			// The finished yard did not fit where the plan has it. Everything else goes on meanwhile.
			AUTOTEST_LOG("aireason %s cannot place its %s, frame %d\n", house.Class->Name(), BuildingTypes[node.Type]->Name(), Frame);
			Note_No_Place(node.Type);
		}
		if (outdated || node.Placed || is_blocked) {
			house.Base.Nodes.Delete_Index(index);
		} else {
			pending = true;
		}
	}
	if (pending) {
		return;
	}

	IsStarted = true;
	PlanFrame = Frame;
	ChoiceType const choice = Choose(house, knowledge, naval);
	Wanted = choice.Type;
	IsUrgent = choice.IsUrgent;
	if (choice.Reason == NULL) {
		return;
	}

	Cell place(0, 0);
	if (choice.Type >= STRUCT_FIRST) {
		BuildingTypeClass * const type = BuildingTypes[choice.Type];
		if (Rule->BuildRefinery.Is_In_List(type) && OreCell != Cell(0, 0)) {
			// The search takes only ground about as high as the center, which is the yard at that ore here.
			Cell const home = house.Base.PlacementCenter;
			BuildingClass const * const yard = Closest_Yard(house, OreCell);
			house.Base.PlacementCenter = yard != NULL ? yard->Get_Cell() : home;
			place = house.Where_To_Place_Building(type, Weight_By_Ore, OreCell.X + OreCell.Y * MAP_CELL_W);
			house.Base.PlacementCenter = home;
			if (place != Cell(0, 0) && Refineries_Near(house, OreCell) == 0 && AdvancedAIRules::Cells_Between(place, OreCell) > FIELD_REACH) {
				FarOre = OreCell;
				FarOreFrame = Frame;
				AUTOTEST_LOG("aireason %s gets no nearer to the ore at %d,%d than %d,%d, frame %d\n", house.Class->Name(), OreCell.X, OreCell.Y, place.X, place.Y, Frame);
				if (choice.Reason == NO_REFINERY_AT_ORE) {
					Wanted = STRUCT_NONE;
					return;
				}
			}
		} else if (type->PowersUpBuilding.empty()) {
			place = house.Where_To_Place_Building(type, HouseClass::Base_Cell_Weight_By_Distance, -1);
		}
		if (place == Cell(0, 0) && type->PowersUpBuilding.empty()) {
			AUTOTEST_LOG("aireason %s has no place for %s, frame %d\n", house.Class->Name(), type->Name(), Frame);
			Note_No_Place(choice.Type);
			Wanted = STRUCT_NONE;
			return;
		}
	}
	house.Base.Nodes.Add(BaseNodeClass(static_cast<StructType>(choice.Type), place));
	AUTOTEST_LOG("aireason %s builds %s: %s, money %d ore %d frame %d\n", house.Class->Name(), choice.Type >= STRUCT_FIRST ? BuildingTypes[choice.Type]->Name() : "a defense",
		choice.Reason, house.Available_Money(), OreInReach, Frame);
}
