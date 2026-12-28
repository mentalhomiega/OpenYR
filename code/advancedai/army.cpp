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

#include "advancedai/army.h"

#include "_map.h"
#include "_rules.h"
#include "advancedai/airules.h"
#include "advancedai/knowledge.h"
#include "aircraft.h"
#include "autotest.h"
#include "building.h"
#include "builtype.h"
#include "ccrand.h"
#include "cell.h"
#include "dbgprint.h"
#include "globals.h"
#include "house.h"
#include "houstype.h"
#include "rules.h"
#include "scenario.h"
#include "techtype.h"
#include "unittype.h"
#include "waypoint.hh"

#include <algorithm>
#include <climits>

using AdvancedAIRoles::Add_Force;
using AdvancedAIRoles::ForceList;
using AdvancedAIRoles::RoleType;
using AdvancedAIRules::Cells_Between;


// The distances of the army, in cells.
constexpr int CLOSE = 7;				// Members this near to a point are there.
constexpr int BATTLE = 13;				// Enemies this near to a group are in its battle.
constexpr int STAND_OFF = 16;			// Where a group closes up before the assault.
constexpr int BASE_MARGIN = 9;			// Enemies this far outside the base threaten it.
constexpr int REACH = 10;				// A target may lie this far from the ground the army reaches.

// The share of the reserve that stays at home while the enemies are known to have an army, in percent.
constexpr int HOME_GUARD = 20;
constexpr int EARLY_GUARD = 40;
constexpr int EARLY = 9 * 60;			// Seconds.
// What the soldiers who guard the factories may cost, in percent of the reserve, and how many there are at most.
constexpr int GARRISON_SHARE = 20;
constexpr int GARRISON_MOST = 8;
// The base defenses a base needs before raids leave it.
constexpr int RAID_DEFENSES = 2;
// A house with less money than this, and an army worth as little, still attacks when the odds are good.
constexpr int POOR = 1000;
// The worst odds a house settles for after a long wait, in percent.
constexpr int LEAST_ODDS = 70;

constexpr int START_WAYPOINTS = 8;


// One survey at a time is enough, as each search starts with its own.
static RouteMapClass Routes;


AdvancedAISkillType const & AdvancedAISkillType::Of(HouseClass const & house)
{
	// Hard, Medium and Easy, in the order of the rules' lists.
	static AdvancedAISkillType const _skills[] = {
		{3, 1, 3, 2, 0},
		{2, 3, 6, 1, 15},
		{1, 6, 12, 1, 35},
	};
	return(_skills[std::clamp(static_cast<int>(house.Difficulty), 0, ARRAY_SIZE(_skills) - 1)]);
}


static bool Is_Soldier(HouseClass const & house, TechnoClass const & techno)
{
	if (techno.House != &house || techno.RTTI == RTTI_BUILDING || techno.RTTI == RTTI_AIRCRAFT || !techno.IsActive || techno.IsInLimbo || techno.Strength <= 0) {
		return(false);
	}
	FootClass const & foot = static_cast<FootClass const &>(techno);
	return(foot.Team == NULL && foot.SlaveOwner == NULL && foot.SpawnOwner == NULL && !foot.IsTethered && !foot.TClass->IsNaval && AdvancedAIRoles::Is_Fighter(*foot.TClass));
}


static FootClass * Soldier_By_ID(HouseClass const & house, int id)
{
	for (int index = 0; index < Technos.Count(); index++) {
		if (Technos[index]->ID == id) {
			return(Is_Soldier(house, *Technos[index]) ? static_cast<FootClass *>(Technos[index]) : NULL);
		}
	}
	return(NULL);
}


static TechnoClass * Techno_By_ID(int id)
{
	for (int index = 0; index < Technos.Count(); index++) {
		if (Technos[index]->ID == id) {
			return(Technos[index]);
		}
	}
	return(NULL);
}


static BuildingClass * Building_By_ID(int id)
{
	for (int index = 0; index < Buildings.Count(); index++) {
		if (Buildings[index]->ID == id) {
			return(Buildings[index]);
		}
	}
	return(NULL);
}


static int Health_Percent(TechnoClass const & techno)
{
	return(std::clamp(techno.Strength * 100 / std::max(1, techno.TClass->MaxStrength), 1, 100));
}


static int Worth_Of(std::vector<FootClass *> const & soldiers)
{
	int worth = 0;
	for (FootClass const * soldier : soldiers) {
		worth += soldier->TClass->Raw_Cost();
	}
	return(worth);
}


static ForceList Force_Of(std::vector<FootClass *> const & soldiers)
{
	ForceList force;
	for (FootClass const * soldier : soldiers) {
		Add_Force(force, *soldier->TClass, Health_Percent(*soldier));
	}
	return(force);
}


// The enemies known around a place that can fight, by how sure it is that they are still there.
static ForceList Enemies_Around(KnowledgeClass const & knowledge, Cell const & cell, int radius)
{
	ForceList force;
	for (SightingType const & sighting : knowledge.Sightings()) {
		if (sighting.IsPlaceKnown && sighting.Is_Armed() && Cells_Between(sighting.Place, cell) <= radius) {
			Add_Force(force, *sighting.Type, sighting.Health * sighting.Confidence() / 100);
		}
	}
	return(force);
}


static Cell Middle_Of(std::vector<FootClass *> const & soldiers)
{
	long long x = 0;
	long long y = 0;
	for (FootClass const * soldier : soldiers) {
		x += soldier->Get_Cell().X;
		y += soldier->Get_Cell().Y;
	}
	int const count = std::max(1, static_cast<int>(soldiers.size()));
	return(Cell(static_cast<int>(x / count), static_cast<int>(y / count)));
}


static int Count_Near(std::vector<FootClass *> const & soldiers, Cell const & cell, int radius)
{
	return(static_cast<int>(std::count_if(soldiers.begin(), soldiers.end(), [&](FootClass const * soldier) { return(Cells_Between(soldier->Get_Cell(), cell) <= radius); })));
}


static bool Is_Near_Base(HouseClass const & house, Cell const & cell, int margin)
{
	Rect const & area = house.Base.BaseAreaRect;
	return(cell.X >= area.X - margin && cell.Y >= area.Y - margin && cell.X < area.X + area.Width + margin && cell.Y < area.Y + area.Height + margin);
}


static AbstractClass const * Heading(FootClass const & soldier)
{
	return(soldier.MegaMission == MISSION_ATTACK_MOVE && soldier.MegaDestination != NULL ? soldier.MegaDestination : soldier.NavCom);
}


/// <summary>
/// Sends a soldier to a cell, by attack-move when it is to fight on the way. A soldier that is on its way there, or that fights when it
/// may, is left alone, and so is everyone once the orders of this second are spent.
/// </summary>
void ArmyClass::Go(FootClass & soldier, Cell const & cell, bool is_fighting)
{
	AbstractClass const * const heading = Heading(soldier);
	bool const same_kind = (soldier.MegaMission == MISSION_ATTACK_MOVE) == (is_fighting && soldier.Can_Attack_Move());
	if (heading != NULL && same_kind && Cells_Between(heading->Center_Coord().As_Cell(), cell) <= 2) {
		return;
	}
	if (is_fighting && soldier.TarCom != NULL && soldier.CurrentMission == MISSION_ATTACK && soldier.Is_Close_Enough_With_Selected_Weapon(soldier.TarCom)) {
		return;
	}
	if (OrdersLeft <= 0) {
		return;
	}
	OrdersLeft--;
	CellClass * const destination = &Map[cell];
	soldier.ArchiveTarget = NULL;
	soldier.Clear_Navigation_List();
	soldier.Assign_Mission(soldier.Respond_Mega_Mission(is_fighting ? MISSION_ATTACK_MOVE : MISSION_MOVE, NULL, destination));
	soldier.Assign_Target(NULL);
	soldier.Assign_Destination(destination);
}


void ArmyClass::Attack(FootClass & soldier, TechnoClass & target)
{
	if (soldier.TarCom == &target || OrdersLeft <= 0 || soldier.Can_Fire(&target, soldier.What_Weapon_Should_I_Use(&target)) == FIRE_ILLEGAL) {
		return;
	}
	OrdersLeft--;
	soldier.ArchiveTarget = NULL;
	soldier.Clear_Navigation_List();
	soldier.Assign_Mission(soldier.Respond_Mega_Mission(MISSION_ATTACK, &target, NULL));
	soldier.Assign_Target(&target);
	soldier.Assign_Destination(NULL);
}


void ArmyClass::Refill_Orders(void)
{
	OrdersLeft = Rule->AdvancedAIOrders;
}


bool ArmyClass::Is_Assigned(int id) const
{
	auto const is_member = [id](SquadType const & squad) { return(std::binary_search(squad.Members.begin(), squad.Members.end(), id)); };
	auto const is_scout = [id](ScoutType const & scout) { return(scout.ID == id); };
	return(std::any_of(Squads.begin(), Squads.end(), is_member) || std::any_of(Scouts.begin(), Scouts.end(), is_scout)
		|| std::find(Garrison.begin(), Garrison.end(), id) != Garrison.end());
}


// The soldiers of a list of IDs. Those who are gone leave the list.
ArmyClass::SoldiersType ArmyClass::Soldiers_Of(HouseClass const & house, std::vector<int> & ids) const
{
	SoldiersType soldiers;
	for (int const id : ids) {
		if (FootClass * soldier = Soldier_By_ID(house, id)) {
			soldiers.push_back(soldier);
		}
	}
	ids.clear();
	for (FootClass const * soldier : soldiers) {
		ids.push_back(soldier->ID);
	}
	return(soldiers);
}


ArmyClass::SoldiersType ArmyClass::Reserve(HouseClass const & house) const
{
	SoldiersType soldiers;
	for (int index = 0; index < Technos.Count(); index++) {
		if (Is_Soldier(house, *Technos[index]) && !Is_Assigned(Technos[index]->ID)) {
			soldiers.push_back(static_cast<FootClass *>(Technos[index]));
		}
	}
	return(soldiers);
}


AttackPlanType const * ArmyClass::Current_Plan(void) const
{
	return(Plan >= 0 && Plan < static_cast<int>(Rule->AttackPlans.size()) ? &Rule->AttackPlans[Plan] : NULL);
}


// Finds the ways from a cell, with what the house knows of enemies that shoot at ground units.
void ArmyClass::Survey(HouseClass const & house, KnowledgeClass const & knowledge, Cell const & from) const
{
	Routes.Survey(from);
	for (SightingType const & sighting : knowledge.Sightings()) {
		if (sighting.IsPlaceKnown && sighting.Is_Armed() && !Is_Near_Base(house, sighting.Place, 0)) {
			Routes.Add_Danger(sighting.Place, sighting.Worth());
		}
	}
}


/// <summary>
/// Gives the place where an enemy most likely is while none of its structures is known: the nearest start of the map that has not been seen
/// yet, and later the part of the map that was out of sight the longest.
/// </summary>
Cell ArmyClass::Place_To_Search(HouseClass const & house, KnowledgeClass const & knowledge, Cell const & from) const
{
	Cell best(0, 0);
	int best_distance = INT_MAX;
	for (int index = 0; index < START_WAYPOINTS; index++) {
		Cell const start = Scen->Get_Waypoint_Cell(index);
		if (start == CELL_NONE || start == Cell(0, 0) || index == house.SpawnWaypoint || knowledge.Looked_At(start) >= 0) {
			continue;
		}
		Cell const place = Routes.Reachable_Near(start);
		int const distance = Cells_Between(start, from);
		if (place != Cell(0, 0) && Cells_Between(place, start) <= REACH && distance < best_distance) {
			best = place;
			best_distance = distance;
		}
	}
	if (best != Cell(0, 0)) {
		return(best);
	}

	int oldest = INT_MAX;
	for (int y = KnowledgeClass::BLOCK_CELLS / 2; y < AdvancedAIRules::SightMapClass::SIZE; y += KnowledgeClass::BLOCK_CELLS) {
		for (int x = KnowledgeClass::BLOCK_CELLS / 2; x < AdvancedAIRules::SightMapClass::SIZE; x += KnowledgeClass::BLOCK_CELLS) {
			Cell const place = Routes.Spot_In_Block(Cell(x, y));
			if (place == Cell(0, 0)) {
				continue;
			}
			// A block a minute older is worth a detour of 12 cells.
			int const age = knowledge.Looked_At(place) / (TICKS_PER_MINUTE / 12) + Cells_Between(place, from);
			if (age < oldest) {
				oldest = age;
				best = place;
			}
		}
	}
	return(best);
}


/// <summary>
/// Settles whether the ground army has anywhere to go, and puts the rally point in front of the base on the way to the enemy.
/// </summary>
void ArmyClass::Look_For_Ways(HouseClass & house, KnowledgeClass const & knowledge)
{
	Cell const center = house.Base.PlacementCenter != Cell(0, 0) ? house.Base.PlacementCenter : house.Starting_Cell_Or_Default();
	Survey(house, knowledge, center);

	// A known structure first, then a start of the map that was not looked at yet, then any other start.
	Cell enemy(0, 0);
	int best = INT_MAX;
	auto consider = [&](Cell const & cell, int handicap) {
		Cell const place = Routes.Reachable_Near(cell);
		int const distance = Cells_Between(cell, center) + handicap;
		if (place != Cell(0, 0) && Cells_Between(place, cell) <= REACH && distance < best) {
			best = distance;
			enemy = place;
		}
	};
	for (SightingType const & sighting : knowledge.Sightings()) {
		if (sighting.Is_Building()) {
			consider(sighting.Place, 0);
		}
	}
	for (int index = 0; index < START_WAYPOINTS; index++) {
		Cell const start = Scen->Get_Waypoint_Cell(index);
		if (start != CELL_NONE && start != Cell(0, 0) && index != house.SpawnWaypoint && Cells_Between(start, center) >= STAND_OFF) {
			consider(start, knowledge.Looked_At(start) < 0 ? 1000 : 2000);
		}
	}

	bool const command = enemy != Cell(0, 0);
	if (command != IsInCommand) {
		AUTOTEST_LOG("aireason %s %s, frame %d\n", house.Class->Name(), command ? "leads its army itself: the enemy can be reached by land" : "leaves the army to teams: no enemy can be reached by land", Frame);
		IsInCommand = command;
		Squads.clear();
	}
	if (!command) {
		return;
	}

	// Outside the structures, but near enough to help them.
	int const radius = std::clamp(std::max(house.Base.BaseAreaRect.Width, house.Base.BaseAreaRect.Height) / 2 + 3, 9, 18);
	std::vector<Cell> const way = Routes.Way_To(center, enemy, 1);
	Cell rally = Rally;
	for (Cell const & cell : way) {
		if (Cells_Between(cell, center) >= radius) {
			rally = cell;
			break;
		}
	}
	if (rally == Cell(0, 0)) {
		rally = Routes.Reachable_Near(center);
	}
	// A small change is not worth moving everyone.
	if (Rally == Cell(0, 0) || Cells_Between(Rally, rally) > CLOSE) {
		Rally = rally;
	}
}


/// <summary>
/// Keeps some cheap soldiers against infantry at the yards and factories, for as long as the army can spare them. Whoever walks in there
/// takes or destroys more than any battle costs.
/// </summary>
void ArmyClass::Post_Garrison(HouseClass const & house, SoldiersType const & reserve)
{
	int const allowed = Worth_Of(reserve) * GARRISON_SHARE / 100;
	int worth = 0;
	for (int const id : Garrison) {
		FootClass const * const soldier = Soldier_By_ID(house, id);
		worth += soldier != NULL ? soldier->TClass->Raw_Cost() : 0;
	}
	if (static_cast<int>(Garrison.size()) >= GARRISON_MOST || reserve.size() < 4) {
		return;
	}
	FootClass const * choice = NULL;
	for (FootClass const * soldier : reserve) {
		if (soldier->RTTI == RTTI_INFANTRY && AdvancedAIRoles::Has_Role(*soldier->TClass, RoleType::ANTI_INFANTRY) && !soldier->TClass->Is_Flyer()
			&& (choice == NULL || soldier->TClass->Raw_Cost() < choice->TClass->Raw_Cost())) {
			choice = soldier;
		}
	}
	if (choice != NULL && worth + choice->TClass->Raw_Cost() <= allowed) {
		Garrison.push_back(choice->ID);
	}
}


/// <summary>
/// Spreads the garrison over the structures that make things, the construction yards first.
/// </summary>
void ArmyClass::Stand_Guard(HouseClass const & house, SoldiersType const & garrison)
{
	std::vector<BuildingClass const *> posts;
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass const & building = *Buildings[index];
		if (building.House == &house && !building.IsInLimbo && building.Class->ToBuild != RTTI_NONE && !building.Class->IsNaval) {
			posts.push_back(&building);
		}
	}
	std::stable_partition(posts.begin(), posts.end(), [](BuildingClass const * post) { return(post->Class->ToBuild == RTTI_BUILDINGTYPE); });
	if (posts.empty()) {
		return;
	}
	for (std::size_t index = 0; index < garrison.size(); index++) {
		FootClass & soldier = *garrison[index];
		Cell const post = posts[index % posts.size()]->Get_Cell();
		if (Cells_Between(soldier.Get_Cell(), post) > 5) {
			Go(soldier, Map.Nearby_Location(post, SPEED_FOOT), true);
		}
	}
}


/// <summary>
/// Sends the nearest soldiers against each enemy who comes to take a structure. Units leave most of these alone by themselves.
/// </summary>
/// <returns>The soldiers who are not needed for that.</returns>
ArmyClass::SoldiersType ArmyClass::Stop_Intruders(HouseClass const & house, KnowledgeClass const & knowledge, SoldiersType const & soldiers)
{
	constexpr int CATCHERS = 3;
	constexpr int HELP_REACH = 25;

	std::vector<TechnoClass *> intruders;
	for (SightingType const & sighting : knowledge.Sightings()) {
		if (sighting.Is_Intruder() && sighting.IsPlaceKnown && Frame - sighting.SeenFrame <= 2 * TICKS_PER_SECOND && Is_Near_Base(house, sighting.Place, BASE_MARGIN)) {
			TechnoClass * const intruder = Techno_By_ID(sighting.ID);
			if (intruder != NULL && !intruder->IsInLimbo) {
				intruders.push_back(intruder);
			}
		}
	}
	SoldiersType free = soldiers;
	for (TechnoClass * intruder : intruders) {
		// Those who are after one already stay on it.
		int sent = static_cast<int>(std::erase_if(free, [&](FootClass const * soldier) { return(soldier->TarCom == intruder); }));
		Cell const place = intruder->Get_Cell();
		std::stable_sort(free.begin(), free.end(), [&](FootClass const * left, FootClass const * right) {
			return(Cells_Between(left->Get_Cell(), place) < Cells_Between(right->Get_Cell(), place));
		});
		std::erase_if(free, [&](FootClass * soldier) {
			bool const is_after_another = std::find(intruders.begin(), intruders.end(), soldier->TarCom) != intruders.end();
			if (sent >= CATCHERS || is_after_another || Cells_Between(soldier->Get_Cell(), place) > HELP_REACH || AdvancedAIRoles::Damage_Rate(*soldier->TClass, *intruder->TClass) <= 0) {
				return(false);
			}
			Attack(*soldier, *intruder);
			sent++;
			return(true);
		});
	}
	return(free);
}


/// <summary>
/// Sends the reserve against enemies near the base, calls attacks back that have not begun when the reserve is too weak, and otherwise
/// keeps the reserve at the rally point.
/// </summary>
void ArmyClass::Defend(HouseClass & house, KnowledgeClass const & knowledge)
{
	Refill_Orders();
	if (!IsInCommand) {
		return;
	}

	ForceList threat;
	bool has_intruders = false;
	Cell place(0, 0);
	Cell air_place(0, 0);
	int nearest = INT_MAX;
	int nearest_air = INT_MAX;
	Cell const center = house.Base.PlacementCenter;
	for (SightingType const & sighting : knowledge.Sightings()) {
		if (sighting.Is_Building() || !sighting.IsPlaceKnown || Frame - sighting.SeenFrame > 6 * TICKS_PER_SECOND || !Is_Near_Base(house, sighting.Place, BASE_MARGIN)) {
			continue;
		}
		has_intruders |= sighting.Is_Intruder();
		if (!sighting.Is_Armed() || (sighting.Is_Intruder() && !AdvancedAIRoles::Is_Fighter(*sighting.Type))) {
			continue;
		}
		int const distance = Cells_Between(sighting.Place, center);
		if (sighting.Type->Is_Flyer()) {
			if (distance < nearest_air) {
				nearest_air = distance;
				air_place = sighting.Place;
			}
			continue;
		}
		Add_Force(threat, *sighting.Type, sighting.Health);
		if (distance < nearest) {
			nearest = distance;
			place = sighting.Place;
		}
	}

	SoldiersType reserve = Reserve(house);
	SoldiersType const garrison = Soldiers_Of(house, Garrison);
	Post_Garrison(house, reserve);
	bool const is_threatened = place != Cell(0, 0) || air_place != Cell(0, 0) || has_intruders;
	if (!is_threatened) {
		ThreatFrame = -1;
	} else if (ThreatFrame < 0) {
		ThreatFrame = Frame;
	}

	if (is_threatened && Frame - ThreatFrame >= AdvancedAISkillType::Of(house).Reaction * TICKS_PER_SECOND) {
		int const odds = place != Cell(0, 0) ? AdvancedAIRoles::Odds(Force_Of(reserve), threat) : 1000;
		if (Frame - LastAlarmFrame > 30 * TICKS_PER_SECOND) {
			bool const from_air = place == Cell(0, 0) && air_place != Cell(0, 0);
			Cell const shown = from_air ? air_place : place;
			AUTOTEST_LOG("aireason %s defends at %d,%d%s with %d soldiers, odds %d, frame %d\n", house.Class->Name(), shown.X, shown.Y,
				from_air ? " against aircraft" : place == Cell(0, 0) ? " against intruders" : "", (int)(reserve.size() + garrison.size()), odds, Frame);
			LastAlarmFrame = Frame;
		}
		if (odds < 110) {
			for (SquadType & squad : Squads) {
				if (squad.Stage == StageType::MARCH || squad.Stage == StageType::GATHER) {
					Set_Stage(house, squad, StageType::WITHDRAW, "the base needs it", odds);
				}
			}
		}
		// A hopeless fight waits near the base's own defenses.
		bool const inside = place != Cell(0, 0) && Is_Near_Base(house, place, 2);
		Cell const stand = odds >= 60 || inside ? place : Fallback_Place(house);
		reserve = Stop_Intruders(house, knowledge, reserve);
		SoldiersType posted;
		for (FootClass * soldier : Stop_Intruders(house, knowledge, garrison)) {
			if (place != Cell(0, 0) && Cells_Between(soldier->Get_Cell(), place) <= BATTLE) {
				Go(*soldier, place, true);
			} else {
				posted.push_back(soldier);
			}
		}
		Stand_Guard(house, posted);
		for (FootClass * soldier : reserve) {
			bool const against_air = air_place != Cell(0, 0) && AdvancedAIRoles::Has_Role(*soldier->TClass, RoleType::ANTI_AIR);
			if (place != Cell(0, 0)) {
				Go(*soldier, against_air && nearest_air < nearest ? air_place : stand, true);
			} else if (against_air) {
				Go(*soldier, air_place, true);
			}
		}
		return;
	}

	Stand_Guard(house, garrison);
	for (FootClass * soldier : reserve) {
		if (Cells_Between(soldier->Get_Cell(), Rally) > CLOSE) {
			Go(*soldier, Rally, true);
		}
	}
}


// Whether the base can do without the soldiers of a raid.
static bool Is_Base_Guarded(HouseClass const & house)
{
	int defenses = 0;
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass const & building = *Buildings[index];
		defenses += building.House == &house && !building.IsInLimbo && building.Class->IsBaseDefense ? 1 : 0;
	}
	return(defenses >= RAID_DEFENSES);
}


// Whether the house has no construction yard and no way to get one, so that waiting only makes it weaker.
static bool Is_Without_Future(HouseClass const & house)
{
	UnitTypeClass const * const base_unit = house.Country_Unit(Rule->BaseUnit);
	return(house.ConYards.Count() == 0 && house.Count_Owned(house.UQuantity, Rule->BaseUnit) == 0 && (base_unit == NULL || !house.Can_Build_By_The_Rules(*base_unit)));
}


// Behind the rally point, where the defenses of the base help.
Cell ArmyClass::Fallback_Place(HouseClass const & house) const
{
	Cell const center = house.Base.PlacementCenter;
	return(Cell((center.X + Rally.X) / 2, (center.Y + Rally.Y) / 2));
}


void ArmyClass::Set_Stage(HouseClass const & house, SquadType & squad, StageType stage, char const * reason, int odds)
{
	static char const * const _names[] = {"marches", "gathers", "assaults", "withdraws"};
	squad.Stage = stage;
	squad.StageFrame = Frame;
	AUTOTEST_LOG("aireason %s %s %s to %d,%d with %d of %d: %s, odds %d, frame %d\n", house.Class->Name(), Rule->AttackPlans[squad.Plan].Name.c_str(), _names[static_cast<int>(stage)],
		squad.Target.X, squad.Target.Y, (int)squad.Members.size(), squad.Strength, reason, odds, Frame);
}


static int Kind_Value(AttackPlanType::TargetType target, SightingType const & sighting)
{
	using enum AttackPlanType::TargetType;
	TechnoTypeClass const & type = *sighting.Type;
	if (!sighting.Is_Building()) {
		// A unit is worth a trip while it was seen lately: a gatherer, and one that can become a base.
		if (Frame - sighting.SeenFrame >= 20 * TICKS_PER_SECOND) {
			return(0);
		}
		bool const is_base = type.RTTI == RTTI_UNITTYPE && Rule->BaseUnit.Is_In_List(static_cast<UnitTypeClass const *>(&type));
		return(is_base || (target == ECONOMY && type.IsResourceGatherer) ? 2 : 0);
	}
	BuildingTypeClass const & structure = static_cast<BuildingTypeClass const &>(type);
	switch (target) {
		case ECONOMY:
			return(structure.IsResourceDestination || Rule->BuildRefinery.Is_In_List(&structure) ? 4 : 1);

		case FACTORIES:
			return(structure.ToBuild != RTTI_NONE ? 4 : 1);

		case DEFENSES:
			return(structure.IsBaseDefense ? 4 : 1);

		default:
			return(2);
	}
}


/// <summary>
/// Picks the known enemy object that fits the plan best: the right kind, near by, and not too well guarded.
/// </summary>
/// <returns>bool; Was there one the army can reach?</returns>
bool ArmyClass::Find_Target(HouseClass const & house, KnowledgeClass const & knowledge, AttackPlanType const & plan, Cell const & from, int own_worth, Cell & target) const
{
	// Without any structure left, what was seen lately will do.
	bool const has_structures = std::any_of(knowledge.Sightings().begin(), knowledge.Sightings().end(), [](SightingType const & sighting) { return(sighting.Is_Building()); });
	long long best = 0;
	for (SightingType const & sighting : knowledge.Sightings()) {
		int kind = sighting.IsPlaceKnown ? Kind_Value(plan.Target, sighting) : 0;
		if (!has_structures && !plan.Is_Raid() && sighting.IsPlaceKnown && Frame - sighting.SeenFrame < 20 * TICKS_PER_SECOND) {
			kind = std::max(kind, 1);
		}
		if (kind == 0 || (sighting.Is_Building() && static_cast<BuildingTypeClass const *>(sighting.Type)->IsWall)) {
			continue;
		}
		Cell const place = Routes.Reachable_Near(sighting.Place);
		if (place == Cell(0, 0) || Cells_Between(place, sighting.Place) > REACH) {
			continue;
		}
		int guards = 0;
		for (SightingType const & other : knowledge.Sightings()) {
			if (other.IsPlaceKnown && other.Is_Armed() && Cells_Between(other.Place, sighting.Place) <= BATTLE) {
				guards += other.Worth();
			}
		}
		int const distance = Cells_Between(sighting.Place, from) + 20;
		long long const value = kind * 100000000LL / distance / (100 + guards * 100LL / std::max(1, own_worth));
		if (value > best) {
			best = value;
			target = sighting.Place;
		}
	}
	return(best > 0);
}


/// <summary>
/// Picks a plan for the next attack, waits until the reserve is up to it, and sends it out.
/// </summary>
void ArmyClass::Prepare_Attack(HouseClass & house, KnowledgeClass const & knowledge)
{
	AdvancedAISkillType const & skill = AdvancedAISkillType::Of(house);
	std::vector<AttackPlanType> const & plans = Rule->AttackPlans;
	if (!IsInCommand || Rally == Cell(0, 0) || plans.empty()) {
		return;
	}

	int const seconds = Frame / TICKS_PER_SECOND;
	bool const is_last_stand = Is_Without_Future(house);
	bool const may_raid = !is_last_stand && Is_Base_Guarded(house);
	if (Current_Plan() != NULL && Current_Plan()->Is_Raid() && !may_raid) {
		Plan = -1;
	}
	if (Current_Plan() == NULL) {
		int total = 0;
		auto weight = [&](AttackPlanType const & plan) {
			if (plan.Is_Raid() && !may_raid) {
				return(0);
			}
			return(seconds >= plan.MinTime && (plan.MaxTime == 0 || seconds < plan.MaxTime) ? plan.Weight : 0);
		};
		for (AttackPlanType const & plan : plans) {
			total += weight(plan);
		}
		if (total <= 0) {
			return;
		}
		int roll = Random_Pick(1, total);
		for (int index = 0; index < static_cast<int>(plans.size()); index++) {
			roll -= weight(plans[index]);
			if (roll <= 0) {
				Plan = index;
				break;
			}
		}
		PlanFrame = Frame;
		AUTOTEST_LOG("aireason %s prepares %s, frame %d\n", house.Class->Name(), Current_Plan()->Name.c_str(), Frame);
	}
	if (static_cast<int>(Squads.size()) >= skill.Attacks || Frame < NextAttackFrame || ThreatFrame >= 0) {
		return;
	}

	AttackPlanType const & plan = *Current_Plan();
	bool const is_patient = Frame - PlanFrame < plan.Patience * TICKS_PER_SECOND;

	SoldiersType force;
	SoldiersType const reserve = Reserve(house);
	int enemy_army = 0;
	for (SightingType const & sighting : knowledge.Sightings()) {
		enemy_army += !sighting.Is_Building() && sighting.Is_Armed() ? sighting.Worth() : 0;
	}
	int const reserve_worth = Worth_Of(reserve);
	int const guard = is_last_stand || enemy_army == 0 ? 0 : seconds < EARLY ? EARLY_GUARD : HOME_GUARD;
	int most = reserve_worth * (100 - guard) / 100;
	if (plan.Is_Raid()) {
		most = std::min({most, plan.MaxValue, reserve_worth / 2});
	}
	int worth = 0;
	for (FootClass * soldier : reserve) {
		int const price = soldier->TClass->Raw_Cost();
		if (Cells_Between(soldier->Get_Cell(), Rally) > 2 * CLOSE || soldier->TClass->MaxSpeed < AdvancedAIRules::Leptons_For_Speed(plan.MinSpeed) || worth + price > most) {
			continue;
		}
		force.push_back(soldier);
		worth += price;
	}
	// A house that cannot grow its army any more goes with what it has.
	bool const is_poor = house.Available_Money() < POOR;
	int const wanted = is_patient ? plan.MinValue : is_poor ? POOR : plan.MinValue / 2;
	if (worth < wanted || force.empty()) {
		if (!is_patient) {
			// The army does not suit this plan, so another one gets its turn.
			Plan = -1;
		}
		return;
	}

	Survey(house, knowledge, Rally);
	Cell target(0, 0);
	char const * reason = "a known target";
	if (!Find_Target(house, knowledge, plan, Rally, worth, target)) {
		if (plan.Is_Raid()) {
			Plan = is_patient ? Plan : -1;
			return;
		}
		target = Place_To_Search(house, knowledge, Rally);
		reason = "to look for the enemy";
	}
	if (target == Cell(0, 0)) {
		return;
	}

	// The army that is known but elsewhere may come to help in part.
	ForceList enemies = Enemies_Around(knowledge, target, BATTLE);
	for (SightingType const & sighting : knowledge.Sightings()) {
		if (!sighting.Is_Building() && sighting.Is_Armed() && (!sighting.IsPlaceKnown || Cells_Between(sighting.Place, target) > BATTLE)) {
			Add_Force(enemies, *sighting.Type, sighting.Health * sighting.Confidence() / 300);
		}
	}
	int const odds = AdvancedAIRoles::Odds(Force_Of(force), enemies);
	// Each further round of patience settles for a little less.
	int const rounds = (Frame - PlanFrame) / std::max(1, plan.Patience * TICKS_PER_SECOND);
	int const needed = is_last_stand ? LEAST_ODDS : is_patient ? plan.Odds : std::max(std::min(plan.Odds, 110 - rounds * 10), LEAST_ODDS);
	if (odds < needed) {
		return;
	}

	SquadType squad;
	for (FootClass const * soldier : force) {
		squad.Members.push_back(soldier->ID);
	}
	std::sort(squad.Members.begin(), squad.Members.end());
	squad.Strength = static_cast<int>(force.size());
	squad.Plan = Plan;
	squad.Target = target;
	squad.Way = Routes.Way_To(Rally, target, worth);
	if (squad.Way.empty()) {
		return;
	}
	Set_Stage(house, squad, StageType::MARCH, reason, odds);
	Squads.push_back(squad);
	NextAttackFrame = Frame + plan.Pause * TICKS_PER_SECOND;
	Plan = -1;
}


void ArmyClass::Lead_Attacks(HouseClass & house, KnowledgeClass const & knowledge)
{
	if (!IsInCommand) {
		return;
	}
	for (SquadType & squad : Squads) {
		SoldiersType members;
		for (int const id : squad.Members) {
			if (FootClass * soldier = Soldier_By_ID(house, id)) {
				members.push_back(soldier);
			}
		}
		squad.Members.clear();
		for (FootClass const * soldier : members) {
			squad.Members.push_back(soldier->ID);
		}
		if (members.empty()) {
			AUTOTEST_LOG("aireason %s %s is lost, frame %d\n", house.Class->Name(), Rule->AttackPlans[squad.Plan].Name.c_str(), Frame);
			continue;
		}

		Cell const middle = Middle_Of(members);
		if (squad.Stage == StageType::WITHDRAW) {
			for (FootClass * soldier : members) {
				Go(*soldier, Rally, false);
			}
			if (Count_Near(members, Rally, 2 * CLOSE) * 2 >= static_cast<int>(members.size()) || Frame - squad.StageFrame > 60 * TICKS_PER_SECOND) {
				squad.Members.clear();
			}
			continue;
		}

		SoldiersType fighting;
		for (FootClass * soldier : members) {
			if (Cells_Between(soldier->Get_Cell(), middle) <= BATTLE) {
				fighting.push_back(soldier);
			}
		}
		ForceList const enemies = Enemies_Around(knowledge, middle, BATTLE);
		int const odds = AdvancedAIRoles::Odds(Force_Of(fighting), enemies);
		if (!enemies.empty() && odds < Rule->AttackPlans[squad.Plan].Retreat && !Is_Near_Base(house, middle, BASE_MARGIN)) {
			Set_Stage(house, squad, StageType::WITHDRAW, "the odds turned", odds);
			continue;
		}
		if (squad.Stage == StageType::ASSAULT) {
			Assault(house, knowledge, squad, members, middle);
		} else {
			March(house, knowledge, squad, members, middle);
		}
	}
	std::erase_if(Squads, [](SquadType const & squad) { return(squad.Members.empty()); });
}


void ArmyClass::March(HouseClass & house, KnowledgeClass const & knowledge, SquadType & squad, SoldiersType const & members, Cell const & middle)
{
	constexpr int LEG_FRAMES = 40 * TICKS_PER_SECOND;
	constexpr int GATHER_FRAMES = 25 * TICKS_PER_SECOND;

	int const last = static_cast<int>(squad.Way.size()) - 1;
	int const count = static_cast<int>(members.size());
	Cell const leg = squad.Way[std::min(squad.Leg, last)];
	bool const is_there = Count_Near(members, leg, CLOSE) * 100 >= count * 60;

	if (squad.Stage == StageType::GATHER) {
		if (Count_Near(members, leg, CLOSE) * 100 >= count * 75 || Frame - squad.StageFrame > GATHER_FRAMES) {
			// The last look before the assault: scouts and the march may have shown more than was known at the start.
			ForceList const enemies = Enemies_Around(knowledge, squad.Target, BATTLE);
			int const odds = AdvancedAIRoles::Odds(Force_Of(members), enemies);
			int const needed = (Rule->AttackPlans[squad.Plan].Odds + Rule->AttackPlans[squad.Plan].Retreat) / 2;
			Set_Stage(house, squad, odds >= needed ? StageType::ASSAULT : StageType::WITHDRAW, odds >= needed ? "in place" : "too well guarded", odds);
			return;
		}
	} else if (Cells_Between(middle, squad.Target) <= STAND_OFF || (squad.Leg >= last && is_there)) {
		// Closes up where its middle is now.
		while (squad.Leg > 0 && Cells_Between(squad.Way[squad.Leg], middle) > Cells_Between(squad.Way[squad.Leg - 1], middle)) {
			squad.Leg--;
		}
		Set_Stage(house, squad, StageType::GATHER, "near the target", 0);
	} else if (squad.Leg < last && (is_there || Frame - squad.StageFrame > LEG_FRAMES)) {
		squad.Leg = std::min(squad.Leg + 2, last);
		squad.StageFrame = Frame;
	}

	Cell const goal = squad.Way[std::min(squad.Leg, last)];
	for (FootClass * soldier : members) {
		if (Cells_Between(soldier->Get_Cell(), goal) > 3) {
			Go(*soldier, goal, true);
		}
	}
}


void ArmyClass::Assault(HouseClass & house, KnowledgeClass const & knowledge, SquadType & squad, SoldiersType const & members, Cell const & middle)
{
	constexpr int NEXT_TARGET = 24;

	// What is left to destroy around the group, the nearest first for each soldier, and a structure that shoots before one that does not.
	std::vector<SightingType const *> structures;
	Cell enemy(0, 0);
	int nearest = INT_MAX;
	for (SightingType const & sighting : knowledge.Sightings()) {
		if (!sighting.IsPlaceKnown) {
			continue;
		}
		int const distance = Cells_Between(sighting.Place, middle);
		if (sighting.Is_Building()) {
			if (distance <= NEXT_TARGET && !static_cast<BuildingTypeClass const *>(sighting.Type)->IsWall) {
				structures.push_back(&sighting);
			}
		} else if (sighting.Is_Armed() && !sighting.Type->Is_Flyer() && Frame - sighting.SeenFrame <= 3 * TICKS_PER_SECOND && distance < std::min(nearest, BATTLE)) {
			nearest = distance;
			enemy = sighting.Place;
		}
	}

	if (structures.empty() && enemy == Cell(0, 0)) {
		if (Cells_Between(middle, squad.Target) > CLOSE && Frame - squad.StageFrame < 40 * TICKS_PER_SECOND) {
			for (FootClass * soldier : members) {
				Go(*soldier, squad.Target, true);
			}
			return;
		}
		// The place is taken. The attack goes on while enough of it is left.
		int const worth = Worth_Of(members);
		AttackPlanType const & plan = Rule->AttackPlans[squad.Plan];
		if (static_cast<int>(members.size()) * 2 < squad.Strength) {
			Set_Stage(house, squad, StageType::WITHDRAW, "the target is gone, and half the group", 0);
			return;
		}
		Survey(house, knowledge, middle);
		Cell target(0, 0);
		bool const is_known = Find_Target(house, knowledge, plan, middle, worth, target);
		if (!is_known) {
			target = Place_To_Search(house, knowledge, middle);
		}
		std::vector<Cell> const way = target != Cell(0, 0) ? Routes.Way_To(middle, target, worth) : std::vector<Cell>();
		int const odds = AdvancedAIRoles::Odds(Force_Of(members), Enemies_Around(knowledge, target, BATTLE));
		if (way.empty() || odds < plan.Odds) {
			Set_Stage(house, squad, StageType::WITHDRAW, "no target it is up to", odds);
			return;
		}
		squad.Target = target;
		squad.Way = way;
		squad.Leg = 0;
		Set_Stage(house, squad, StageType::MARCH, is_known ? "the next target" : "to look for the enemy", odds);
		return;
	}

	for (FootClass * soldier : members) {
		TechnoClass const * const current = soldier->TarCom != NULL ? soldier->TarCom->As_TechnoClass() : NULL;
		bool const shoots_back = current != NULL && current->Is_Weapon_Equipped();
		if (enemy != Cell(0, 0)) {
			if (!shoots_back) {
				Go(*soldier, enemy, true);
			}
			continue;
		}
		if (current != NULL && soldier->CurrentMission == MISSION_ATTACK) {
			continue;
		}
		SightingType const * choice = NULL;
		int best = INT_MAX;
		for (SightingType const * sighting : structures) {
			int const distance = Cells_Between(sighting->Place, soldier->Get_Cell()) + (sighting->Is_Armed() ? 0 : 8);
			if (distance < best) {
				best = distance;
				choice = sighting;
			}
		}
		if (choice == NULL) {
			continue;
		}
		BuildingClass * const target = Cells_Between(choice->Place, soldier->Get_Cell()) <= CLOSE + 2 ? Building_By_ID(choice->ID) : NULL;
		if (target != NULL && !target->IsInLimbo) {
			Attack(*soldier, *target);
		} else {
			Go(*soldier, choice->Place, true);
		}
	}
}


/// <summary>
/// Keeps some cheap and fast soldiers on the move to where the enemies may be.
/// </summary>
void ArmyClass::Scout(HouseClass & house, KnowledgeClass const & knowledge)
{
	constexpr int GOAL_FRAMES = 75 * TICKS_PER_SECOND;

	if (!IsInCommand || Rally == Cell(0, 0)) {
		return;
	}
	std::erase_if(Scouts, [&](ScoutType const & scout) { return(Soldier_By_ID(house, scout.ID) == NULL); });

	if (static_cast<int>(Scouts.size()) < AdvancedAISkillType::Of(house).Scouts && Frame >= NextScoutFrame && Frame > TICKS_PER_MINUTE) {
		FootClass * choice = NULL;
		int best = 0;
		for (FootClass * soldier : Reserve(house)) {
			int const fitness = static_cast<int>(soldier->TClass->MaxSpeed) * 10000 / (soldier->TClass->Raw_Cost() + 300);
			if (fitness > best) {
				best = fitness;
				choice = soldier;
			}
		}
		if (choice != NULL) {
			ScoutType scout;
			scout.ID = choice->ID;
			Scouts.push_back(scout);
			NextScoutFrame = Frame + 90 * TICKS_PER_SECOND;
			AUTOTEST_LOG("aireason %s sends %s to scout, frame %d\n", house.Class->Name(), choice->TClass->Name(), Frame);
		}
	}

	for (ScoutType & scout : Scouts) {
		FootClass & soldier = *Soldier_By_ID(house, scout.ID);
		bool const is_there = scout.Goal != Cell(0, 0) && (Cells_Between(soldier.Get_Cell(), scout.Goal) <= 3 || knowledge.Looked_At(scout.Goal) >= Frame - 2 * TICKS_PER_SECOND);
		if (scout.Goal == Cell(0, 0) || is_there || Frame - scout.GoalFrame > GOAL_FRAMES) {
			Survey(house, knowledge, Rally);
			Cell goal = Place_To_Search(house, knowledge, soldier.Get_Cell());
			// Every other trip looks at the known enemy base again.
			if (Percent_Chance(50)) {
				int oldest = Frame - 60 * TICKS_PER_SECOND;
				for (SightingType const & sighting : knowledge.Sightings()) {
					if (sighting.Is_Building() && knowledge.Looked_At(sighting.Place) < oldest) {
						oldest = knowledge.Looked_At(sighting.Place);
						goal = Routes.Reachable_Near(sighting.Place);
					}
				}
			}
			scout.Goal = goal;
			scout.GoalFrame = Frame;
		}
		if (scout.Goal != Cell(0, 0)) {
			Go(soldier, scout.Goal, false);
		}
	}
}


/// <summary>
/// Sends the aircraft that are loaded and at home against the most valuable target with the least fire against aircraft around it.
/// </summary>
void ArmyClass::Fly(HouseClass & house, KnowledgeClass const & knowledge)
{
	constexpr int WING = 3;

	std::vector<AircraftClass *> ready;
	int in_the_air = 0;
	for (int index = 0; index < Aircraft.Count(); index++) {
		AircraftClass * const craft = Aircraft[index];
		if (craft->House != &house || !craft->IsActive || craft->IsInLimbo || craft->IsALoaner || craft->SpawnOwner != NULL || craft->Team != NULL || !AdvancedAIRoles::Is_Fighter(*craft->TClass)) {
			continue;
		}
		bool const at_home = craft->TarCom == NULL && !craft->In_Air();
		if (at_home && craft->Ammo >= craft->TClass->MaxAmmo && Health_Percent(*craft) > 50) {
			ready.push_back(craft);
		} else if (!at_home) {
			in_the_air++;
		}
	}
	if (static_cast<int>(ready.size()) < WING || in_the_air > 2 * WING) {
		return;
	}

	SightingType const * choice = NULL;
	long long best = 0;
	int const worth = static_cast<int>(ready.size()) * ready.front()->TClass->Raw_Cost();
	for (SightingType const & sighting : knowledge.Sightings()) {
		if (!sighting.IsPlaceKnown || sighting.Type->Is_Flyer() || (!sighting.Is_Building() && Frame - sighting.SeenFrame > 5 * TICKS_PER_SECOND)
			|| AdvancedAIRoles::Damage_Rate(*ready.front()->TClass, *sighting.Type) <= 0) {
			continue;
		}
		int guards = 0;
		for (SightingType const & other : knowledge.Sightings()) {
			if (other.IsPlaceKnown && Cells_Between(other.Place, sighting.Place) <= BATTLE && AdvancedAIRoles::Has_Role(*other.Type, RoleType::ANTI_AIR)) {
				guards += other.Worth();
			}
		}
		if (guards > worth) {
			continue;
		}
		int const kind = sighting.Type->IsResourceGatherer ? 3 : Kind_Value(AttackPlanType::TargetType::FACTORIES, sighting);
		long long const value = kind * static_cast<long long>(sighting.Type->Raw_Cost()) * 1000 / std::max(1, sighting.Type->MaxStrength) * 1000 / (worth + guards * 3);
		if (value > best) {
			best = value;
			choice = &sighting;
		}
	}
	if (choice == NULL) {
		return;
	}
	TechnoClass * target = NULL;
	for (int index = 0; index < Technos.Count() && target == NULL; index++) {
		target = Technos[index]->ID == choice->ID ? Technos[index] : NULL;
	}
	if (target == NULL || target->IsInLimbo) {
		return;
	}
	AUTOTEST_LOG("aireason %s sends %d aircraft against %s at %d,%d, frame %d\n", house.Class->Name(), (int)ready.size(), choice->Type->Name(), choice->Place.X, choice->Place.Y, Frame);
	for (AircraftClass * craft : ready) {
		Attack(*craft, *target);
	}
}
