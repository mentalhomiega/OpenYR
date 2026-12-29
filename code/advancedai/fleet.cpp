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

#include "advancedai/fleet.h"

#include "_map.h"
#include "_rules.h"
#include "advancedai/airules.h"
#include "advancedai/forces.h"
#include "advancedai/knowledge.h"
#include "advancedai/roles.h"
#include "advancedai/routemap.h"
#include "autotest.h"
#include "building.h"
#include "builtype.h"
#include "cell.h"
#include "dbgprint.h"
#include "globals.h"
#include "house.h"
#include "houstype.h"
#include "rules.h"
#include "scenario.h"
#include "unit.h"
#include "unittype.h"
#include "waypoint.hh"

#include <algorithm>
#include <climits>
#include <map>
#include <unordered_map>

using AdvancedAIRoles::Add_Force;
using AdvancedAIRoles::ForceList;
using AdvancedAIRules::Cells_Between;
using namespace AdvancedAIForces;


// All distances are in cells.
constexpr int SHORE = 14;				// Something this far from the water is in reach of ships.
constexpr int BATTLE = 14;
constexpr int NEAR_HARBOR = 26;			// Enemies this near to the harbor are met.
constexpr int NEAR_BASE = 40;			// Ships seen this near to the base are a danger to it.
constexpr int TOGETHER = 7;
constexpr int LEAST_WATER = 60;			// Cells of water beside the base that a harbor needs.

constexpr int LEAST_FLEET = 3500;		// The credits an attack gathers first.
constexpr int GOOD_ODDS = 130;
constexpr int LEAST_ODDS = 70;
constexpr int TURN_BACK = 50;
constexpr int PATIENCE_FRAMES = 3 * TICKS_PER_MINUTE;


static RouteMapClass Waters;


FleetClass::ShipsType FleetClass::Ships(HouseClass const & house) const
{
	ShipsType ships;
	for (int index = 0; index < Units.Count(); index++) {
		UnitClass & ship = *Units[index];
		if (ship.House == &house && AdvancedAIRoles::Is_Ship(*ship.Class) && ship.IsActive && !ship.IsInLimbo && ship.Strength > 0 && ship.Team == NULL && AdvancedAIRoles::Is_Fighter(*ship.Class)) {
			ships.push_back(&ship);
		}
	}
	std::sort(ships.begin(), ships.end(), [](FootClass const * left, FootClass const * right) { return(left->ID < right->ID); });
	return(ships);
}


static BuildingClass const * Own_Yard(HouseClass const & house)
{
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass const & building = *Buildings[index];
		if (building.House == &house && !building.IsInLimbo && building.Class->IsNaval && building.Class->ToBuild == RTTI_UNITTYPE) {
			return(&building);
		}
	}
	return(NULL);
}


static bool Is_Shipping(SightingType const & sighting)
{
	return(sighting.Is_Building() ? static_cast<BuildingTypeClass const *>(sighting.Type)->IsNaval : AdvancedAIRoles::Is_Ship(*sighting.Type));
}


// How many of the enemies' places lie on the shores of the surveyed waters: their known structures, and the starting places of the map
// while none is known.
static int Places_On_Shore(HouseClass const & house, KnowledgeClass const & knowledge)
{
	constexpr int START_REACH = 24;

	auto const is_on_shore = [](Cell const & cell, int reach) { return(Waters.Distance_From(cell, reach) <= reach); };
	int known = 0;
	int count = 0;
	for (SightingType const & sighting : knowledge.Sightings()) {
		if (sighting.Is_Building()) {
			known++;
			count += is_on_shore(sighting.Place, SHORE) ? 1 : 0;
		}
	}
	for (int index = 0; index < Start_Waypoint_Limit() && known == 0; index++) {
		Cell const start = Scen->Get_Waypoint_Cell(index);
		if (start != CELL_NONE && index != house.SpawnWaypoint && Cells_Between(start, house.Base.PlacementCenter) > START_REACH) {
			count += is_on_shore(start, START_REACH) ? 1 : 0;
		}
	}
	return(count);
}


/// <summary>
/// Looks over the waters in reach of the base, and takes the one with the most enemy places on its shores for the harbor. A naval yard that
/// stands settles it.
/// </summary>
void FleetClass::Look_For_Waters(HouseClass & house, KnowledgeClass const & knowledge, bool is_marooned)
{
	Cell const home = house.Base.PlacementCenter;
	if (home == Cell(0, 0)) {
		return;
	}
	if (Frame - AvoidedFrame > 6 * TICKS_PER_MINUTE) {
		Avoided.clear();
	}

	BuildingClass const * const yard = Own_Yard(house);
	Cell harbor(0, 0);
	int places = 0;
	if (yard != NULL) {
		harbor = Map.Nearby_Location(yard->Get_Cell(), SPEED_FLOAT, -1, MZONE_WATER);
		Waters.Survey(harbor, MZONE_WATER);
		places = Places_On_Shore(house, knowledge);
	} else {
		int const reach = Rule->AINavalYardAdjacency;
		struct WaterType {
			int Cells = 0;
			Cell Nearest = Cell(0, 0);
		};
		std::map<int, WaterType> waters;
		for (int y = home.Y - reach; y <= home.Y + reach; y++) {
			for (int x = home.X - reach; x <= home.X + reach; x++) {
				Cell const cell(x, y);
				if (!Map.In_Local_Radar(cell) || Map[cell].Passability != PASSABLE_WATER) {
					continue;
				}
				WaterType & water = waters[Map.Get_Cell_Zone(cell, MZONE_WATER, false)];
				water.Cells++;
				if (water.Nearest == Cell(0, 0) || Cells_Between(cell, home) < Cells_Between(water.Nearest, home)) {
					water.Nearest = cell;
				}
			}
		}
		for (auto const & [zone, water] : waters) {
			if (zone < 0 || water.Cells < LEAST_WATER) {
				continue;
			}
			Waters.Survey(water.Nearest, MZONE_WATER);
			int const found = Places_On_Shore(house, knowledge);
			if (found > places) {
				places = found;
				harbor = water.Nearest;
			}
		}
	}

	bool const has_raiders = std::any_of(knowledge.Sightings().begin(), knowledge.Sightings().end(), [&](SightingType const & sighting) {
		return(Is_Shipping(sighting) && sighting.Is_Armed() && Cells_Between(sighting.Place, home) <= NEAR_BASE);
	});
	NeedType const need = harbor == Cell(0, 0) || places == 0 ? NeedType::NONE : is_marooned ? NeedType::CONQUER : has_raiders ? NeedType::ANSWER : NeedType::NONE;
	if (need != Need) {
		static char const * const _names[] = {"has no use for ships", "needs ships against those of the enemies", "takes to the sea: no enemy can be reached by land"};
		AUTOTEST_LOG("aireason %s %s, harbor %d,%d, %d enemy places on its shores, frame %d\n", house.Class->Name(), _names[static_cast<int>(need)], harbor.X, harbor.Y, places, Frame);
		Need = need;
	}
	if (harbor != Harbor) {
		Harbor = harbor;
		// Off the yard on the side away from the base, where there is room for everyone.
		constexpr int OFF_SHORE = 8;
		Cell const wanted(std::clamp(2 * harbor.X - home.X, harbor.X - OFF_SHORE, harbor.X + OFF_SHORE), std::clamp(2 * harbor.Y - home.Y, harbor.Y - OFF_SHORE, harbor.Y + OFF_SHORE));
		Anchorage = harbor != Cell(0, 0) ? Map.Nearby_Location(wanted, SPEED_FLOAT, Map.Get_Cell_Zone(harbor, MZONE_WATER, false), MZONE_WATER) : harbor;
	}
}


int FleetClass::Yards_Wanted(int money) const
{
	constexpr int PLENTY = 15000;
	if (Harbor == Cell(0, 0) || Need == NeedType::NONE) {
		return(0);
	}
	return(Need == NeedType::CONQUER ? std::clamp(1 + money / PLENTY, 1, 3) : 1);
}


/// <summary>
/// Whether more ships are of use. Without a way by land there is no limit; otherwise the house only stays ahead of the ships it has seen.
/// </summary>
bool FleetClass::Wants_Ships(HouseClass const & house, KnowledgeClass const & knowledge) const
{
	if (Harbor == Cell(0, 0) || Need == NeedType::NONE) {
		return(false);
	}
	if (Need == NeedType::CONQUER) {
		return(true);
	}
	constexpr int SPARE = 1000;
	int enemies = 0;
	for (SightingType const & sighting : knowledge.Sightings()) {
		enemies += Is_Shipping(sighting) && sighting.Is_Armed() ? sighting.Worth() : 0;
	}
	return(Worth_Of(Ships(house)) < enemies * 3 / 2 + SPARE);
}


Cell FleetClass::Place_For_Yard(HouseClass const & house, BuildingTypeClass const & type) const
{
	if (Harbor == Cell(0, 0)) {
		return(Cell(0, 0));
	}
	Point2D const size(type.Width() + 2, type.Height(false) + 2);
	int const zone = Map.Get_Cell_Zone(Harbor, MZONE_WATER, false);
	Cell const site = Map.Nearby_Location(house.Base.PlacementCenter, SPEED_FLOAT, zone, MZONE_WATER, false, size, false, false, false, true);
	bool const is_near = site != Cell(0, 0) && Cells_Between(site, house.Base.PlacementCenter) <= Rule->AINavalYardAdjacency;
	return(is_near ? site : Cell(0, 0));
}


// Whether a ship does any harm to the type, and gets near enough to it on the surveyed waters.
static bool Can_Strike(FootClass const & ship, SightingType const & sighting, int from_shore)
{
	return(AdvancedAIRoles::Ground_Reach(*ship.TClass) >= from_shore && AdvancedAIRoles::Damage_Rate(*ship.TClass, *sighting.Type) > 0);
}


// How far the known enemy objects are from the surveyed waters, by their ID. Only looked up, so its order does not matter.
static std::unordered_map<int, int> Shores;


static void Measure_Shores(KnowledgeClass const & knowledge)
{
	constexpr int FARTHEST = 28;
	// The survey knows a few cells of each block only, so the water may be some cells nearer.
	constexpr int BLUR = 3;

	Shores.clear();
	for (SightingType const & sighting : knowledge.Sightings()) {
		int const distance = Waters.Distance_From(sighting.Place, FARTHEST);
		Shores[sighting.ID] = distance == INT_MAX ? INT_MAX : std::max(0, distance - BLUR);
	}
}


static int From_Shore(SightingType const & sighting)
{
	auto const found = Shores.find(sighting.ID);
	return(found != Shores.end() ? found->second : INT_MAX);
}


// The enemies around a place that can hurt ships, by how sure it is that they are still there.
static ForceList Dangers_Around(KnowledgeClass const & knowledge, Cell const & cell, FootClass const & ship)
{
	ForceList force;
	for (SightingType const & sighting : knowledge.Sightings()) {
		if (sighting.IsPlaceKnown && sighting.Is_Armed() && Cells_Between(sighting.Place, cell) <= BATTLE && AdvancedAIRoles::Damage_Rate(*sighting.Type, *ship.TClass) > 0
			&& (Is_Shipping(sighting) || From_Shore(sighting) <= AdvancedAIRoles::Ground_Reach(*sighting.Type) + 2)) {
			Add_Force(force, *sighting.Type, sighting.Health * sighting.Confidence() / 100);
		}
	}
	return(force);
}


/// <summary>
/// Picks the known enemy object the ships should go for: one that enough of them can hit from the water, factories and what is near first,
/// and no more guards than needed.
/// </summary>
bool FleetClass::Find_Target(KnowledgeClass const & knowledge, ShipsType const & ships, Cell const & from, Cell & target) const
{
	int const fleet = std::max(1, Worth_Of(ships));
	long long best = 0;
	for (SightingType const & sighting : knowledge.Sightings()) {
		bool const is_ship = !sighting.Is_Building() && Is_Shipping(sighting) && Frame - sighting.SeenFrame < 30 * TICKS_PER_SECOND;
		if (!sighting.IsPlaceKnown || (!sighting.Is_Building() && !is_ship) || std::find(Avoided.begin(), Avoided.end(), sighting.ID) != Avoided.end()) {
			continue;
		}
		int const from_shore = From_Shore(sighting);
		int able = 0;
		for (FootClass const * ship : ships) {
			able += Can_Strike(*ship, sighting, from_shore) ? ship->TClass->Raw_Cost() : 0;
		}
		if (able * 3 < fleet || (sighting.Is_Building() && static_cast<BuildingTypeClass const *>(sighting.Type)->IsWall)) {
			continue;
		}
		bool const is_factory = sighting.Is_Building() && static_cast<BuildingTypeClass const *>(sighting.Type)->ToBuild != RTTI_NONE;
		int const kind = is_factory || is_ship ? 3 : 2;
		long long const guards = Worth_Of(Dangers_Around(knowledge, sighting.Place, *ships.front()));
		long long const value = kind * 100000000LL / (Cells_Between(sighting.Place, from) + 20) * able / fleet / (100 + guards * 100 / fleet);
		if (value > best) {
			best = value;
			target = sighting.Place;
		}
	}
	return(best > 0);
}


// The waters where an enemy most likely is while none is known to be in reach: a starting place not seen yet, then what was out of sight longest.
Cell FleetClass::Waters_To_Search(KnowledgeClass const & knowledge, Cell const & from) const
{
	constexpr int START_REACH = 24;

	Cell best(0, 0);
	int oldest = INT_MAX;
	auto const consider = [&](Cell const & place, int bonus) {
		int const age = knowledge.Looked_At(place) / (TICKS_PER_MINUTE / 12) + Cells_Between(place, from) - bonus;
		if (place != Cell(0, 0) && Cells_Between(place, from) > TOGETHER && age < oldest) {
			oldest = age;
			best = place;
		}
	};
	for (int index = 0; index < Start_Waypoint_Limit(); index++) {
		Cell const start = Scen->Get_Waypoint_Cell(index);
		Cell const water = start != CELL_NONE ? Waters.Reachable_Near(start) : Cell(0, 0);
		if (water != Cell(0, 0) && knowledge.Looked_At(start) < 0 && Cells_Between(water, start) <= START_REACH && Cells_Between(start, Harbor) > START_REACH) {
			consider(water, 1000);
		}
	}
	for (int y = KnowledgeClass::BLOCK_CELLS / 2; y < AdvancedAIRules::SightMapClass::SIZE; y += KnowledgeClass::BLOCK_CELLS) {
		for (int x = KnowledgeClass::BLOCK_CELLS / 2; x < AdvancedAIRules::SightMapClass::SIZE; x += KnowledgeClass::BLOCK_CELLS) {
			consider(Waters.Spot_In_Block(Cell(x, y)), 0);
		}
	}
	return(best);
}


void FleetClass::Set_Stage(HouseClass const & house, StageType stage, char const * reason, int odds)
{
	static char const * const _names[] = {"stays home", "sails", "strikes"};
	Stage = stage;
	StageFrame = Frame;
	ProgressFrame = Frame;
	ProgressMark = INT_MAX;
	if (stage == StageType::WAIT) {
		Members.clear();
	}
	AUTOTEST_LOG("aireason %s fleet %s, target %d,%d with %d ships: %s, odds %d, frame %d\n", house.Class->Name(), _names[static_cast<int>(stage)], Target.X, Target.Y, (int)Members.size(), reason, odds, Frame);
}


// Whether the ship is busy with a target it can hit where it is.
static bool Is_Shooting(FootClass const & ship)
{
	return(ship.TarCom != NULL && ship.CurrentMission == MISSION_ATTACK);
}


static void Go(FootClass & ship, Cell const & cell, bool is_fighting, int & orders)
{
	AbstractClass const * const heading = ship.MegaMission == MISSION_ATTACK_MOVE && ship.MegaDestination != NULL ? ship.MegaDestination : ship.NavCom;
	bool const is_on_way = heading != NULL && Cells_Between(heading->Center_Coord().As_Cell(), cell) <= 3;
	if (orders > 0 && !is_on_way) {
		orders--;
		Send_To(ship, cell, is_fighting && ship.Can_Attack_Move());
	}
}


static void Strike(FootClass & ship, TechnoClass & target, int & orders)
{
	// What was just captured or taken over is still remembered as an enemy until the next look.
	if (orders > 0 && !ship.House->Is_Ally(&target) && (ship.TarCom != &target || (ship.CurrentMission != MISSION_ATTACK && ship.MissionQueue != MISSION_ATTACK)) && ship.Can_Fire(&target, ship.What_Weapon_Should_I_Use(&target)) != FIRE_ILLEGAL) {
		orders--;
		Send_Against(ship, target);
	}
}


/// <summary>
/// Sends the ships at home against enemies at sea near the harbor, or at the base where they reach these.
/// </summary>
/// <returns>bool; Was there anyone to meet?</returns>
bool FleetClass::Meet_Raiders(HouseClass const & house, KnowledgeClass const & knowledge, ShipsType const & ships, int & orders) const
{
	bool is_busy = false;
	for (FootClass * ship : ships) {
		SightingType const * choice = NULL;
		int nearest = INT_MAX;
		for (SightingType const & sighting : knowledge.Sightings()) {
			if (sighting.Is_Building() || !sighting.IsPlaceKnown || Frame - sighting.SeenFrame > 4 * TICKS_PER_SECOND || std::min(Cells_Between(sighting.Place, Harbor), Cells_Between(sighting.Place, house.Base.PlacementCenter)) > NEAR_HARBOR) {
				continue;
			}
			int const distance = Cells_Between(sighting.Place, ship->Get_Cell()) + (sighting.Is_Armed() ? 0 : 6);
			if (distance < nearest && AdvancedAIRoles::Damage_Rate(*ship->TClass, *sighting.Type) > 0 && (sighting.Type->Is_Flyer() || From_Shore(sighting) <= AdvancedAIRoles::Ground_Reach(*ship->TClass))) {
				nearest = distance;
				choice = &sighting;
			}
		}
		TechnoClass * const target = choice != NULL ? Techno_By_ID(choice->ID) : NULL;
		if (target != NULL && !target->IsInLimbo) {
			is_busy = true;
			if (!Is_Shooting(*ship)) {
				Strike(*ship, *target, orders);
			}
		}
	}
	return(is_busy);
}


/// <summary>
/// Sends the ships at home out once they are worth it and the odds are good. The longer they wait, the less will do.
/// </summary>
void FleetClass::Gather(HouseClass const & house, KnowledgeClass const & knowledge, ShipsType ships)
{
	// One that turned back comes home first; it would meet the same enemies again where it is.
	std::erase_if(ships, [&](FootClass const * ship) { return(Cells_Between(ship->Get_Cell(), Anchorage) > 2 * TOGETHER); });
	int const worth = Worth_Of(ships);
	int const rounds = (Frame - LastAttackFrame) / PATIENCE_FRAMES;
	if (ships.empty() || worth < (rounds > 1 ? LEAST_FLEET / 2 : LEAST_FLEET) || (Need == NeedType::ANSWER && worth < LEAST_FLEET)) {
		return;
	}
	Cell target(0, 0);
	bool const is_known = Find_Target(knowledge, ships, Anchorage, target);
	if (!is_known) {
		if (Need != NeedType::CONQUER) {
			return;
		}
		target = Waters_To_Search(knowledge, Anchorage);
	}
	if (target == Cell(0, 0)) {
		return;
	}
	int const odds = AdvancedAIRoles::Odds(Force_Of(ships), Dangers_Around(knowledge, target, *ships.front()));
	int const needed = std::max(LEAST_ODDS, GOOD_ODDS - rounds * 15);
	if (odds < needed) {
		if (Frame % (30 * TICKS_PER_SECOND) < TICKS_PER_SECOND) {
			AUTOTEST_LOG("aireason %s fleet waits: worth %d, odds %d of %d at %d,%d, frame %d\n", house.Class->Name(), worth, odds, needed, target.X, target.Y, Frame);
		}
		return;
	}
	Way = Waters.Way_To(Middle_Of(ships), target, worth);
	if (Way.empty()) {
		return;
	}
	Target = target;
	Leg = 0;
	Members = IDs_Of(ships);
	Strength = worth;
	IsSearching = !is_known;
	LastAttackFrame = Frame;
	Set_Stage(house, StageType::SAIL, is_known ? "a known target" : "to look for the enemy", odds);
}


/// <summary>
/// Leads the attack: leg by leg to the target, then each ship at what it can hit there, those that shoot back first. It ends when the odds
/// turn, or when nothing is left that the ships reach.
/// </summary>
void FleetClass::Lead(HouseClass const & house, KnowledgeClass const & knowledge, ShipsType const & members, int & orders)
{
	constexpr int LEG_FRAMES = 45 * TICKS_PER_SECOND;
	constexpr int VAIN_FRAMES = 70 * TICKS_PER_SECOND;
	constexpr int NEXT_TARGET = 28;

	Cell const middle = Middle_Of(members);
	int const odds = AdvancedAIRoles::Odds(Force_Of(members), Dangers_Around(knowledge, middle, *members.front()));
	if (odds < TURN_BACK && Cells_Between(middle, Harbor) > NEAR_HARBOR) {
		Set_Stage(house, StageType::WAIT, "the odds turned", odds);
		return;
	}

	if (Stage == StageType::SAIL) {
		int const last = static_cast<int>(Way.size()) - 1;
		int reach = 0;
		for (FootClass const * ship : members) {
			reach = std::max(reach, AdvancedAIRoles::Ground_Reach(*ship->TClass));
		}
		Cell const leg = Way[std::min(Leg, last)];
		bool const is_there = Count_Near(members, leg, TOGETHER) * 3 >= static_cast<int>(members.size()) * 2;
		if (Cells_Between(middle, Target) <= (IsSearching ? TOGETHER : std::max(BATTLE, reach - 2)) || (Leg >= last && (is_there || Frame - StageFrame > LEG_FRAMES))) {
			Set_Stage(house, StageType::ASSAULT, "near the target", odds);
		} else {
			if (Leg < last && (is_there || Frame - StageFrame > LEG_FRAMES)) {
				Leg = std::min(Leg + 2, last);
				StageFrame = Frame;
			}
			for (FootClass * ship : members) {
				if (Cells_Between(ship->Get_Cell(), Way[Leg]) > TOGETHER / 2) {
					Go(*ship, Way[Leg], true, orders);
				}
			}
			return;
		}
	}

	std::vector<SightingType const *> prey;
	int mark = 0;
	for (SightingType const & sighting : knowledge.Sightings()) {
		bool const is_there = sighting.IsPlaceKnown && Cells_Between(sighting.Place, middle) <= NEXT_TARGET && (sighting.Is_Building() || Frame - sighting.SeenFrame <= 4 * TICKS_PER_SECOND);
		if (is_there && std::find(Avoided.begin(), Avoided.end(), sighting.ID) == Avoided.end() && !(sighting.Is_Building() && static_cast<BuildingTypeClass const *>(sighting.Type)->IsWall)) {
			prey.push_back(&sighting);
			mark += sighting.Health;
		}
	}
	if (mark != ProgressMark) {
		ProgressFrame = mark < ProgressMark || prey.empty() ? Frame : ProgressFrame;
		ProgressMark = mark;
	}
	bool is_busy = false;
	for (FootClass * ship : members) {
		SightingType const * choice = NULL;
		int best = INT_MAX;
		for (SightingType const * sighting : prey) {
			int const distance = Cells_Between(sighting->Place, ship->Get_Cell()) + (sighting->Is_Armed() ? 0 : 6);
			if (distance < best && (sighting->Type->Is_Flyer() || Can_Strike(*ship, *sighting, From_Shore(*sighting)))) {
				best = distance;
				choice = sighting;
			}
		}
		TechnoClass * const target = choice != NULL ? Techno_By_ID(choice->ID) : NULL;
		if (target != NULL && !target->IsInLimbo) {
			is_busy = true;
			if (!Is_Shooting(*ship)) {
				Strike(*ship, *target, orders);
			}
		} else if (Cells_Between(ship->Get_Cell(), middle) > TOGETHER) {
			Go(*ship, Waters.Reachable_Near(middle), true, orders);
		}
	}
	if (is_busy && Frame - ProgressFrame > VAIN_FRAMES) {
		for (SightingType const * sighting : prey) {
			if (sighting->Is_Building()) {
				Avoided.push_back(sighting->ID);
				AvoidedFrame = Frame;
			}
		}
		AUTOTEST_LOG("aireason %s fleet does no harm at %d,%d, frame %d\n", house.Class->Name(), Target.X, Target.Y, Frame);
		is_busy = false;
	}
	if (is_busy || Frame - StageFrame < 8 * TICKS_PER_SECOND) {
		return;
	}

	Cell target(0, 0);
	bool const is_known = Find_Target(knowledge, members, middle, target);
	if (!is_known && Need == NeedType::CONQUER) {
		target = Waters_To_Search(knowledge, middle);
	}
	int const next_odds = target != Cell(0, 0) ? AdvancedAIRoles::Odds(Force_Of(members), Dangers_Around(knowledge, target, *members.front())) : 0;
	std::vector<Cell> const way = target != Cell(0, 0) ? Waters.Way_To(middle, target, Worth_Of(members)) : std::vector<Cell>();
	if (way.empty() || next_odds < GOOD_ODDS || Worth_Of(members) * 2 < Strength) {
		Set_Stage(house, StageType::WAIT, "no target they are up to", next_odds);
		return;
	}
	Target = target;
	IsSearching = !is_known;
	Way = way;
	Leg = 0;
	Set_Stage(house, StageType::SAIL, is_known ? "the next target" : "to look for the enemy", next_odds);
}


/// <summary>
/// Gives the ships their orders, once a second.
/// </summary>
void FleetClass::Sail(HouseClass const & house, KnowledgeClass const & knowledge)
{
	ShipsType ships = Ships(house);
	if (ships.empty() || Harbor == Cell(0, 0)) {
		Members.clear();
		Stage = StageType::WAIT;
		return;
	}
	int orders = std::max(1, Rule->AdvancedAIOrders / 2);
	Waters.Survey(Harbor, MZONE_WATER);
	Measure_Shores(knowledge);
	for (SightingType const & sighting : knowledge.Sightings()) {
		if (sighting.IsPlaceKnown && sighting.Is_Armed() && AdvancedAIRoles::Damage_Rate(*sighting.Type, *ships.front()->TClass) > 0) {
			Waters.Add_Danger(sighting.Place, sighting.Worth());
		}
	}

	ShipsType members;
	std::erase_if(ships, [&](FootClass * ship) {
		bool const is_member = std::binary_search(Members.begin(), Members.end(), static_cast<int>(ship->ID));
		if (is_member) {
			members.push_back(ship);
		}
		return(is_member);
	});
	Members = IDs_Of(members);
	if (Stage != StageType::WAIT) {
		if (members.empty()) {
			Set_Stage(house, StageType::WAIT, "all are lost", 0);
		} else {
			Lead(house, knowledge, members, orders);
		}
	}

	if (Meet_Raiders(house, knowledge, ships, orders)) {
		return;
	}
	for (FootClass * ship : ships) {
		if (Cells_Between(ship->Get_Cell(), Anchorage) > TOGETHER) {
			Go(*ship, Anchorage, true, orders);
		}
	}
	if (Stage == StageType::WAIT) {
		Gather(house, knowledge, ships);
	}
}
