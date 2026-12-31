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
#include "advancedai/blast.h"
#include "advancedai/forces.h"
#include "advancedai/knowledge.h"
#include "advancedai/lostbuildings.h"
#include "advancedai/style.h"
#include "aircraft.h"
#include "autotest.h"
#include "building.h"
#include "builtype.h"
#include "ccrand.h"
#include "cell.h"
#include "dbgprint.h"
#include "globals.h"
#include "house.h"
#include "infantry.h"
#include "infatype.h"
#include "houstype.h"
#include "rules.h"
#include "scenario.h"
#include "techtype.h"
#include "unit.h"
#include "unittype.h"
#include "waypoint.hh"

#include <algorithm>
#include <array>
#include <climits>

using AdvancedAIRoles::Add_Force;
using AdvancedAIRoles::ForceList;
using AdvancedAIRoles::RoleType;
using AdvancedAIRules::Cells_Between;
using AdvancedAIRules::LEAST_ODDS;
using namespace AdvancedAIForces;


// The distances of the army, in cells.
constexpr int CLOSE = 7;				// Members this near to a point are there.
constexpr int BATTLE = 13;				// Enemies this near to a group are in its battle.
constexpr int STAND_OFF = 16;			// Where a group closes up before the assault.
constexpr int BASE_MARGIN = 9;			// Enemies this far outside the base threaten it.
constexpr int INTRUDER_MARGIN = 18;		// The same for those who come to take a structure.
constexpr int REACH = 10;				// A target may lie this far from the ground the army reaches.

// The share of the reserve that stays at home while the enemies are known to have an army, in percent.
constexpr int HOME_GUARD = 6;
constexpr int EARLY_GUARD = 13;
constexpr int EARLY = 9 * 60;			// Seconds.
// What the soldiers who guard the factories may cost, in percent of the reserve, and how many there are at most.
constexpr int GARRISON_SHARE = 25;
constexpr int GARRISON_MOST = 12;
// The base defenses a base needs before raids leave it.
constexpr int RAID_DEFENSES = 2;
// A house with less money than this, and an army worth as little, still attacks when the odds are good.
constexpr int POOR = 1000;
// Odds that leave no doubt, in percent.
constexpr int CERTAIN_ODDS = 300;


// One survey at a time is enough, as each search starts with its own.
static RouteMapClass Routes;
static HomeGroundClass HomeGround;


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


// The attack plans as the house's style has them.
static std::vector<AttackPlanType> const & Plans_Of(HouseClass const & house)
{
	struct StyledType {
		std::vector<AttackPlanType> Source;
		std::vector<AttackPlanType> Plans;
	};
	static std::array<StyledType, static_cast<int>(PlayStyleType::COUNT)> _styled;

	StyledType & styled = _styled[static_cast<int>(house.PlayStyle)];
	if (styled.Source != Rule->AttackPlans) {
		styled.Source = Rule->AttackPlans;
		styled.Plans.clear();
		for (AttackPlanType const & plan : styled.Source) {
			styled.Plans.push_back(Styled_Plan(plan, Play_Style_Weights(house.PlayStyle)));
		}
	}
	return(styled.Plans);
}


// The plan an attack carries out. A save may name one the rules do not list; there is a first one as long as the army leads itself.
static AttackPlanType const & Plan_Of(HouseClass const & house, int number)
{
	std::vector<AttackPlanType> const & plans = Plans_Of(house);
	return(plans[AdvancedAIRules::Saved_Choice(number, static_cast<int>(plans.size()))]);
}


// Whether an object is the house's to order about, and can move.
static bool Is_Free_Foot(HouseClass const & house, TechnoClass const & techno)
{
	if (techno.RTTI == RTTI_BUILDING || techno.RTTI == RTTI_AIRCRAFT || !Takes_Orders(house, techno)) {
		return(false);
	}
	FootClass const & foot = static_cast<FootClass const &>(techno);
	return(foot.Team == NULL && foot.SlaveOwner == NULL && foot.SpawnOwner == NULL && !foot.IsTethered && !AdvancedAIRoles::Is_Ship(*foot.TClass));
}


static bool Is_Soldier(HouseClass const & house, TechnoClass const & techno)
{
	return(Is_Free_Foot(house, techno) && AdvancedAIRoles::Is_Fighter(*techno.TClass));
}


// Whether an object is of use in the garrison only, as a dog is.
static bool Is_Watchdog(HouseClass const & house, TechnoClass const & techno)
{
	return(Is_Free_Foot(house, techno) && AdvancedAIRoles::Is_Biter(*techno.TClass) && !AdvancedAIRoles::Is_Fighter(*techno.TClass));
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


// Whether an enemy can hurt an attack. Flyers only have to fear guns against aircraft.
static bool Is_Dangerous(SightingType const & sighting, bool is_flying)
{
	return(is_flying ? AdvancedAIRoles::Has_Role(*sighting.Type, RoleType::ANTI_AIR) : sighting.Is_Armed());
}


// The enemies known around a place that can fight, by how sure it is that they are still there.
static ForceList Enemies_Around(KnowledgeClass const & knowledge, Cell const & cell, int radius, bool is_flying)
{
	ForceList force;
	for (SightingType const & sighting : knowledge.Sightings()) {
		if (sighting.IsPlaceKnown && Is_Dangerous(sighting, is_flying) && Cells_Between(sighting.Place, cell) <= radius) {
			Add_Force(force, *sighting.Type, sighting.Health * sighting.Confidence() / 100, sighting.Mode());
		}
	}
	return(force);
}


// What the house's own soldiers are worth.
static int Own_Army_Worth(HouseClass const & house)
{
	int worth = 0;
	for (int index = 0; index < Technos.Count(); index++) {
		worth += Is_Soldier(house, *Technos[index]) ? Technos[index]->TClass->Raw_Cost() : 0;
	}
	return(worth);
}


/// <summary>
/// Reckons what an attack on a place will meet: who is known there, and a third of the known units elsewhere, as some of them come to help.
/// </summary>
/// <param name="doubt">How much of the guess at enemies the house has not seen counts, in percent.</param>
static ForceList Expected_Defenders(HouseClass const & house, KnowledgeClass const & knowledge, Cell const & cell, bool is_flying, int doubt)
{
	ForceList force = Enemies_Around(knowledge, cell, BATTLE, is_flying);
	ForceList army;
	for (SightingType const & sighting : knowledge.Sightings()) {
		if (sighting.Is_Building() || !Is_Dangerous(sighting, is_flying)) {
			continue;
		}
		int const amount = sighting.Health * sighting.Confidence() / 100;
		Add_Force(army, *sighting.Type, amount, sighting.Mode());
		if (!sighting.IsPlaceKnown || Cells_Between(sighting.Place, cell) > BATTLE) {
			Add_Force(force, *sighting.Type, amount / 3);
		}
	}
	if (is_flying || doubt == 0) {
		return(force);
	}
	int const own = Own_Army_Worth(house);
	int const unseen = AdvancedAIRules::Unseen_Defenders(Worth_Of(army), own) * doubt / 100;
	// They are made of what is known, or else of what the house itself has.
	if (army.empty()) {
		for (int index = 0; index < Technos.Count(); index++) {
			if (Is_Soldier(house, *Technos[index])) {
				Add_Force(army, *Technos[index]->TClass, 100);
			}
		}
	}
	int const worth = std::max(1, Worth_Of(army));
	for (AdvancedAIRoles::ForceType const & entry : army) {
		Add_Force(force, *entry.Type, static_cast<int>(static_cast<long long>(entry.Amount) * unseen / worth), entry.Mode);
	}
	return(force);
}


static void Scale(ForceList & force, int percent)
{
	for (AdvancedAIRoles::ForceType & entry : force) {
		entry.Amount = entry.Amount * percent / 100;
	}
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


// Whether a vehicle has to pack up before it can go anywhere. It gets the order here. Soldiers do that by themselves.
bool ArmyClass::Is_Packing_Up(FootClass & vehicle)
{
	if (vehicle.RTTI != RTTI_UNIT || AdvancedAIRoles::Mode_Of(vehicle) != AdvancedAIRoles::ModeType::DUG_IN) {
		return(false);
	}
	if (vehicle.CurrentMission != MISSION_UNLOAD && vehicle.MissionQueue != MISSION_UNLOAD) {
		OrdersLeft--;
		vehicle.Assign_Target(NULL);
		vehicle.Assign_Mission(MISSION_UNLOAD);
	}
	return(true);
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
	if (OrdersLeft <= 0 || Is_Packing_Up(soldier)) {
		return;
	}
	OrdersLeft--;
	Send_To(soldier, cell, is_fighting);
}


// Whether a soldier fights a target or is on its way to it. One that only noticed it on guard or on another way may stay out of reach.
static bool Is_After(FootClass const & soldier, AbstractClass const * target)
{
	bool const is_on_order = soldier.CurrentMission == MISSION_ATTACK || soldier.MissionQueue == MISSION_ATTACK || soldier.CurrentMission == MISSION_SABOTAGE;
	return(target != NULL && soldier.TarCom == target && (is_on_order || soldier.Is_Close_Enough_With_Selected_Weapon(soldier.TarCom)));
}


void ArmyClass::Attack(FootClass & soldier, TechnoClass & target)
{
	// What was just captured or taken over is still remembered as an enemy until the next look.
	if (soldier.House->Is_Ally(&target)) {
		return;
	}
	// One who holds all it can would have to let one go.
	if (soldier.CaptureManager && soldier.CaptureManager->Used_Slots() >= soldier.CaptureManager->Max_Nodes()) {
		return;
	}
	if (Is_After(soldier, &target) || OrdersLeft <= 0 || Is_Packing_Up(soldier) || soldier.Can_Fire(&target, soldier.What_Weapon_Should_I_Use(&target)) == FIRE_ILLEGAL || AdvancedAIBlasts::Is_Unwise(soldier, target)) {
		return;
	}
	OrdersLeft--;
	Send_Against(soldier, target);
}


static bool Is_Dug_In_Or_About_To(FootClass const & soldier)
{
	return(soldier.CurrentMission == MISSION_UNLOAD || soldier.MissionQueue == MISSION_UNLOAD || AdvancedAIRoles::Mode_Of(soldier) == AdvancedAIRoles::ModeType::DUG_IN);
}


/// <summary>
/// Has the soldiers of a battle shoot at the enemies in their reach that fall soonest for their worth, without more of them on one enemy than
/// it takes. By themselves, soldiers shoot at whoever is near, and many enemies are damaged at once but few are gone.
/// </summary>
void ArmyClass::Focus_Fire(KnowledgeClass const & knowledge, SoldiersType const & soldiers)
{
	constexpr int SECONDS = 3;			// The fire of so many seconds is counted on.

	struct PreyType {
		SightingType const * Sighting;
		TechnoClass * Techno;
		long long Left;					// Its strength without what was given out already, in hundredths.
	};
	std::vector<PreyType> prey;
	for (SightingType const & sighting : knowledge.Sightings()) {
		if (!sighting.IsPlaceKnown || !sighting.Is_Armed() || Frame - sighting.SeenFrame > TICKS_PER_SECOND + 1) {
			continue;
		}
		bool const is_near = std::any_of(soldiers.begin(), soldiers.end(), [&](FootClass const * soldier) { return(Cells_Between(soldier->Get_Cell(), sighting.Place) <= BATTLE); });
		TechnoClass * const techno = is_near ? Techno_By_ID(sighting.ID) : NULL;
		if (techno != NULL && !techno->IsInLimbo && techno->Strength > 0) {
			prey.push_back({&sighting, techno, techno->Strength * 100LL});
		}
	}
	if (prey.size() < 2) {
		return;
	}
	for (FootClass * soldier : soldiers) {
		// An order to attack would have it stand up again.
		if (Is_Dug_In_Or_About_To(*soldier)) {
			continue;
		}
		constexpr AdvancedAIRoles::ModeType mode = AdvancedAIRoles::ModeType::WALKING;
		int const reach = AdvancedAIRoles::Ground_Reach(*soldier->TClass, mode);
		Cell const cell = soldier->Get_Cell();
		PreyType * choice = NULL;
		long long best = 0;
		int best_rate = 0;
		for (PreyType & entry : prey) {
			if (entry.Left <= 0 || Cells_Between(entry.Techno->Get_Cell(), cell) > reach) {
				continue;
			}
			int const rate = AdvancedAIRoles::Damage_Rate(*soldier->TClass, *entry.Sighting->Type, mode, entry.Sighting->Mode()) * SECONDS;
			if (rate <= 0) {
				continue;
			}
			long long value = static_cast<long long>(entry.Sighting->Type->Raw_Cost()) * 10000 / std::max<long long>(entry.Left, rate) * rate;
			// A small gain is not worth turning the gun.
			value = soldier->TarCom == entry.Techno ? value * 3 / 2 : value;
			if (value > best) {
				best = value;
				best_rate = rate;
				choice = &entry;
			}
		}
		if (choice != NULL) {
			choice->Left -= best_rate;
			if (soldier->TarCom != choice->Techno) {
				Attack(*soldier, *choice->Techno);
			}
		}
	}
}


bool ArmyClass::Holds_Dug_In(HouseClass const & house, FootClass & soldier)
{
	if (!Stances.Is_Better_Dug_In(soldier)) {
		return(false);
	}
	if (Is_Dug_In_Or_About_To(soldier)) {
		return(true);
	}
	if (OrdersLeft <= 0) {
		return(false);
	}
	// Nobody digs in where the others have to pass.
	Cell const cell = soldier.Get_Cell();
	if (Is_Near_Base(house, cell, BASE_MARGIN)) {
		HomeGround.Survey(house);
		if (HomeGround.Is_Lane(cell)) {
			return(false);
		}
	}
	// A flyer lands for it.
	bool const has_room = !soldier.TClass->Is_Flyer() || (Map[cell].Is_Clear_To_Build(SPEED_TRACK) && (Map[cell].Cell_Occupier() == NULL || Map[cell].Cell_Occupier() == &soldier));
	if (Map[cell].Is_Bridge_Here() || !has_room) {
		return(false);
	}
	OrdersLeft--;
	soldier.ArchiveTarget = NULL;
	soldier.Clear_Navigation_List();
	soldier.Clear_Mega_Mission();
	soldier.Assign_Destination(NULL);
	soldier.Assign_Target(NULL);
	soldier.Assign_Mission(MISSION_UNLOAD);
	return(true);
}


// Takes targets away that friends have come too close to since.
static void Spare_Friends(std::vector<FootClass *> const & soldiers)
{
	for (FootClass * soldier : soldiers) {
		TechnoClass const * const target = soldier->TarCom != NULL ? soldier->TarCom->As_TechnoClass() : NULL;
		if (target != NULL && AdvancedAIBlasts::Is_Unwise(*soldier, *target)) {
			soldier->Assign_Target(NULL);
		}
	}
}


void ArmyClass::Refill_Orders(void)
{
	OrdersLeft = Rule->AdvancedAIOrders;
}


// Puts others first each second, so that in a large group everyone gets orders in turn.
void ArmyClass::Take_Turns(SoldiersType & soldiers) const
{
	int const count = static_cast<int>(soldiers.size());
	if (count > Rule->AdvancedAIOrders) {
		int const turn = Frame / TICKS_PER_SECOND % count;
		std::rotate(soldiers.begin(), soldiers.begin() + turn * Rule->AdvancedAIOrders % count, soldiers.end());
	}
}


// How far from its place a soldier may stand: a large crowd does not fit around it.
static int Elbow_Room(int strength)
{
	return(std::max(3, static_cast<int>(AdvancedAIRules::Square_Root(strength)) - 7));
}


bool ArmyClass::Is_Assigned(int id) const
{
	auto const is_member = [id](SquadType const & squad) { return(std::binary_search(squad.Members.begin(), squad.Members.end(), id)); };
	auto const is_scout = [id](ScoutType const & scout) { return(scout.ID == id); };
	return(std::any_of(Squads.begin(), Squads.end(), is_member) || std::any_of(Scouts.begin(), Scouts.end(), is_scout)
		|| std::binary_search(Garrison.begin(), Garrison.end(), id) || std::binary_search(Patients.begin(), Patients.end(), id));
}


// After a load the list of all objects is in another order than before it, and the army must not depend on that.
static void Sort_By_ID(std::vector<FootClass *> & soldiers)
{
	std::sort(soldiers.begin(), soldiers.end(), [](FootClass const * left, FootClass const * right) { return(left->ID < right->ID); });
}


// The soldiers of a sorted list of IDs who are still there.
ArmyClass::SoldiersType ArmyClass::Soldiers_Of(HouseClass const & house, std::vector<int> const & ids) const
{
	SoldiersType soldiers;
	for (int index = 0; index < Technos.Count(); index++) {
		if (std::binary_search(ids.begin(), ids.end(), static_cast<int>(Technos[index]->ID)) && (Is_Soldier(house, *Technos[index]) || Is_Watchdog(house, *Technos[index]))) {
			soldiers.push_back(static_cast<FootClass *>(Technos[index]));
		}
	}
	Sort_By_ID(soldiers);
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
	Sort_By_ID(soldiers);
	return(soldiers);
}


// What the enemies still have to fight with, in credits: what is known of them, or what they should have left if that is more.
int ArmyClass::Enemies_Left(HouseClass const & house, KnowledgeClass const & knowledge) const
{
	return(std::max(Known_Army_Worth(knowledge), Ledger.Expected_Enemies(house, Own_Army_Worth(house))));
}


bool ArmyClass::Is_Far_Ahead(HouseClass const & house, KnowledgeClass const & knowledge) const
{
	constexpr int LEAST_ARMY = 5000;
	int const own = Own_Army_Worth(house);
	return(own >= LEAST_ARMY && own / 3 >= Enemies_Left(house, knowledge));
}


AttackPlanType const * ArmyClass::Current_Plan(HouseClass const & house) const
{
	std::vector<AttackPlanType> const & plans = Plans_Of(house);
	return(Plan >= 0 && Plan < static_cast<int>(plans.size()) ? &plans[Plan] : NULL);
}


// How far the soldiers with the longest reach shoot, in cells.
static int Longest_Reach(std::vector<FootClass *> const & soldiers)
{
	int reach = 0;
	for (FootClass const * soldier : soldiers) {
		reach = std::max(reach, AdvancedAIRoles::Ground_Reach(*soldier->TClass));
	}
	return(reach);
}


// Whether an attack by air or by land has tried a structure in vain. What one of the two cannot hurt, the other may.
bool ArmyClass::Is_Tried_In_Vain(SightingType const & sighting, bool is_flying) const
{
	std::vector<int> const & tried = is_flying ? OutOfReachByAir : OutOfReach;
	return(std::find(tried.begin(), tried.end(), sighting.ID) != tried.end());
}


// Whether soldiers on the ground can hit an enemy from land. Only structures on water are ever too far away, and those an attack has
// tried in vain.
bool ArmyClass::Can_Hit_From_Land(SightingType const & sighting, int reach) const
{
	if (Is_Tried_In_Vain(sighting, false)) {
		return(false);
	}
	if (!sighting.Is_Building() || !static_cast<BuildingTypeClass const *>(sighting.Type)->IsNaval) {
		return(true);
	}
	Cell const shore = Map.Nearby_Location(sighting.Place, SPEED_TRACK);
	return(shore != Cell(0, 0) && Cells_Between(shore, sighting.Place) <= reach);
}


// Finds the ways from a cell, with what the house knows of enemies that shoot at ground units.
void ArmyClass::Survey(HouseClass const & house, KnowledgeClass const & knowledge, Cell const & from, bool is_flying) const
{
	Routes.Survey(from, IsMarooned ? MZONE_AMPHIBIOUS : MZONE_NORMAL);
	for (SightingType const & sighting : knowledge.Sightings()) {
		if (sighting.IsPlaceKnown && Is_Dangerous(sighting, is_flying) && !Is_Near_Base(house, sighting.Place, 0)) {
			Routes.Add_Danger(sighting.Place, sighting.Worth());
		}
	}
}


// The start of the map nearest to a cell that is not the house's own, or 0,0.
static Cell Nearest_Start(HouseClass const & house, Cell const & from)
{
	Cell best(0, 0);
	for (int index = 0; index < Start_Waypoint_Limit(); index++) {
		Cell const start = Scen->Get_Waypoint_Cell(index);
		if (start != CELL_NONE && index != house.SpawnWaypoint && Cells_Between(start, from) >= STAND_OFF && (best == Cell(0, 0) || Cells_Between(start, from) < Cells_Between(best, from))) {
			best = start;
		}
	}
	return(best);
}


/// <summary>
/// Gives the place where an enemy most likely is while none of its structures is known: the nearest start of the map that has not been seen
/// yet, and later the part of the map that was out of sight the longest.
/// </summary>
Cell ArmyClass::Place_To_Search(HouseClass const & house, KnowledgeClass const & knowledge, Cell const & from) const
{
	Cell best(0, 0);
	int best_distance = INT_MAX;
	for (int index = 0; index < Start_Waypoint_Limit(); index++) {
		Cell const start = Scen->Get_Waypoint_Cell(index);
		if (start == CELL_NONE || index == house.SpawnWaypoint || knowledge.Looked_At(start) >= 0) {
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


bool ArmyClass::May_Attack(FootClass const & soldier) const
{
	return(!IsMarooned || soldier.TClass->Is_Flyer() || (AdvancedAIRoles::Crosses_Water(*soldier.TClass) && AdvancedAIRoles::Harms_Structures(*soldier.TClass)));
}


Cell ArmyClass::Place_Ashore(Cell const & center, Cell const & enemy, int radius) const
{
	int const length = std::max(1, Cells_Between(center, enemy));
	int const zone = Map.Get_Cell_Zone(Map.Nearby_Location(center, SPEED_TRACK), MZONE_NORMAL);
	for (int away = radius; away > 4; away--) {
		Cell const place(center.X + (enemy.X - center.X) * away / length, center.Y + (enemy.Y - center.Y) * away / length);
		if (Map.In_Local_Radar(place) && Map[place].Passability == PASSABLE_LAND && Map.Get_Cell_Zone(place, MZONE_NORMAL) == zone) {
			return(place);
		}
	}
	return(Map.Nearby_Location(center, SPEED_TRACK, zone));
}


/// <summary>
/// Settles whether the ground army has anywhere to go, and puts the rally point in front of the base on the way to the enemy.
/// </summary>
void ArmyClass::Look_For_Ways(HouseClass & house, KnowledgeClass const & knowledge)
{
	Cell const center = house.Base.PlacementCenter != Cell(0, 0) ? house.Base.PlacementCenter : house.Starting_Cell_Or_Default();
	bool const was_marooned = IsMarooned;
	IsMarooned = false;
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
	auto consider_all = [&](void) {
		for (SightingType const & sighting : knowledge.Sightings()) {
			if (sighting.Is_Building()) {
				consider(sighting.Place, 0);
			}
		}
		for (int index = 0; index < Start_Waypoint_Limit(); index++) {
			Cell const start = Scen->Get_Waypoint_Cell(index);
			if (start != CELL_NONE && index != house.SpawnWaypoint && Cells_Between(start, center) >= STAND_OFF) {
				consider(start, knowledge.Looked_At(start) < 0 ? 1000 : 2000);
			}
		}
	};
	consider_all();
	if (enemy == Cell(0, 0)) {
		// By sea there may be a way for some.
		IsMarooned = true;
		Survey(house, knowledge, center);
		consider_all();
		enemy = enemy != Cell(0, 0) ? enemy : Nearest_Start(house, center);
	}

	// What was out of reach once is tried again later: something may only have stood in the way.
	if (Frame - OutOfReachFrame > 6 * TICKS_PER_MINUTE) {
		OutOfReach.clear();
	}
	if (Frame - OutOfReachByAirFrame > 6 * TICKS_PER_MINUTE) {
		OutOfReachByAir.clear();
	}
	constexpr int COMMON_REACH = 5;
	WantsReach = false;
	for (SightingType const & sighting : knowledge.Sightings()) {
		if (sighting.Is_Building()) {
			WantsReach = !Can_Hit_From_Land(sighting, COMMON_REACH);
			if (!WantsReach) {
				break;
			}
		}
	}
	// The base needs its soldiers first: a scout may well see a naval yard before anything else.
	constexpr int SAFE_ARMY = 8000;
	int own_army = 0;
	for (int index = 0; index < Technos.Count(); index++) {
		own_army += Is_Soldier(house, *Technos[index]) ? Technos[index]->TClass->Raw_Cost() : 0;
	}
	WantsReach = WantsReach && !IsMarooned && own_army >= SAFE_ARMY && own_army >= Known_Army_Worth(knowledge) * 2;

	bool const command = enemy != Cell(0, 0) && !Rule->AttackPlans.empty();
	if (IsMarooned != was_marooned) {
		AUTOTEST_LOG("aireason %s %s, frame %d\n", house.Class->Name(), IsMarooned ? "is on an island: no enemy can be reached by land" : "has a way to the enemy by land again", Frame);
		Squads.clear();
	}
	if (command != IsInCommand) {
		AUTOTEST_LOG("aireason %s %s, frame %d\n", house.Class->Name(), !command ? "leaves the army to teams" : IsMarooned ? "leads its army itself: the enemy is across the water" : "leads its army itself: the enemy can be reached by land", Frame);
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
	if (IsMarooned) {
		rally = Place_Ashore(center, enemy, radius);
	} else if (rally == Cell(0, 0)) {
		rally = Routes.Reachable_Near(center);
	}
	// The army needs room there, and must not stand in the way of harvesters and of what leaves the factories.
	constexpr int LEAST_ROOM = 45;
	HomeGround.Survey(house);
	int const zone = Map.Get_Cell_Zone(rally, MZONE_NORMAL, Map[rally].Is_Bridge_Here());
	Cell const open = HomeGround.Open_Place_Near(rally, zone);
	rally = open != Cell(0, 0) ? open : rally;
	// A small change is not worth moving everyone.
	bool const is_cramped = Rally != Cell(0, 0) && HomeGround.Openness(Rally, zone) < LEAST_ROOM && HomeGround.Openness(rally, zone) > LEAST_ROOM;
	// Two ways to the enemy that are about as good take turns at being the better one, and the army must not walk to and fro between them.
	constexpr int STAY_FRAMES = 3 * TICKS_PER_MINUTE;
	bool const is_settled = Frame - RallyFrame < STAY_FRAMES && Cells_Between(Rally, center) <= 2 * radius;
	if (Rally == Cell(0, 0) || (Cells_Between(Rally, rally) > CLOSE && !is_settled) || is_cramped) {
		if (Rally != rally) {
			AUTOTEST_LOG("aireason %s gathers its army at %d,%d with %d percent room, frame %d\n", house.Class->Name(), rally.X, rally.Y, HomeGround.Openness(rally, zone), Frame);
		}
		Rally = rally;
		RallyFrame = Frame;
	}
	auto const beyond = std::find_if(way.begin(), way.end(), [&](Cell const & cell) { return(Cells_Between(cell, center) > Cells_Between(Rally, center) + CLOSE); });
	Front = beyond != way.end() ? *beyond : enemy;
}


/// <summary>
/// Keeps some cheap soldiers against infantry at the yards and factories, for as long as the army can spare them. Whoever walks in there
/// takes or destroys more than any battle costs.
/// </summary>
void ArmyClass::Post_Garrison(HouseClass const & house, SoldiersType const & reserve, int worth)
{
	auto const add = [&](FootClass const & soldier) { Garrison.insert(std::lower_bound(Garrison.begin(), Garrison.end(), static_cast<int>(soldier.ID)), soldier.ID); };
	for (int index = 0; index < Infantry.Count(); index++) {
		if (Is_Watchdog(house, *Infantry[index]) && !Is_Assigned(Infantry[index]->ID)) {
			add(*Infantry[index]);
		}
	}
	int const allowed = Worth_Of(reserve) * GARRISON_SHARE / 100;
	if (static_cast<int>(Garrison.size()) >= GARRISON_MOST || reserve.size() < 4) {
		return;
	}
	FootClass const * choice = NULL;
	int best = 0;
	for (FootClass const * soldier : reserve) {
		int const value = soldier->RTTI == RTTI_INFANTRY && !soldier->TClass->Is_Flyer() && !AdvancedAIRoles::Is_Champion(*soldier->TClass) ? AdvancedAIRoles::Hunter_Value(*soldier->TClass) : 0;
		if (value > best) {
			best = value;
			choice = soldier;
		}
	}
	if (choice != NULL && worth + choice->TClass->Raw_Cost() <= allowed) {
		add(*choice);
	}
}


/// <summary>
/// Spreads the garrison over the structures that make things, the construction yards first. Those of one structure stand on its different
/// sides, the front first, to see enemies early wherever these come from.
/// </summary>
void ArmyClass::Stand_Guard(HouseClass const & house, SoldiersType const & garrison)
{
	constexpr int AHEAD = 6;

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
		Cell post = posts[index % posts.size()]->Get_Cell();
		int const way = Cells_Between(post, Rally);
		if (Rally != Cell(0, 0) && way > 0) {
			int const ahead_x = (Rally.X - post.X) * AHEAD / way;
			int const ahead_y = (Rally.Y - post.Y) * AHEAD / way;
			Cell const sides[] = {Cell(ahead_x, ahead_y), Cell(-ahead_y, ahead_x), Cell(ahead_y, -ahead_x), Cell(-ahead_x, -ahead_y)};
			Cell const & side = sides[index / posts.size() % ARRAY_SIZE(sides)];
			post = Cell(post.X + side.X, post.Y + side.Y);
		}
		if (Cells_Between(soldier.Get_Cell(), post) > 4) {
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
	constexpr int CATCHERS = 6;
	constexpr int HELP_REACH = 25;

	std::vector<TechnoClass *> intruders;
	for (SightingType const & sighting : knowledge.Sightings()) {
		if (sighting.Is_Intruder() && sighting.IsPlaceKnown && Frame - sighting.SeenFrame <= 2 * TICKS_PER_SECOND && Is_Near_Base(house, sighting.Place, INTRUDER_MARGIN)) {
			TechnoClass * const intruder = Techno_By_ID(sighting.ID);
			if (intruder != NULL && !intruder->IsInLimbo) {
				intruders.push_back(intruder);
			}
		}
	}
	if (intruders.empty()) {
		return(soldiers);
	}
	// They come in groups, and each of them can take a structure, so each gets its share of the soldiers near by.
	Cell const first = intruders.front()->Get_Cell();
	int const helpers = static_cast<int>(std::count_if(soldiers.begin(), soldiers.end(), [&](FootClass const * soldier) { return(Cells_Between(soldier->Get_Cell(), first) <= HELP_REACH); }));
	int const share = std::clamp(helpers / static_cast<int>(intruders.size()), 2, CATCHERS);
	SoldiersType free = soldiers;
	std::vector<int> sent(intruders.size(), 0);
	// Those who are after one already stay on it.
	std::erase_if(free, [&](FootClass const * soldier) {
		auto const target = std::find(intruders.begin(), intruders.end(), soldier->TarCom);
		return(target != intruders.end() && Is_After(*soldier, *target) && sent[target - intruders.begin()]++ < share);
	});
	for (std::size_t index = 0; index < intruders.size(); index++) {
		TechnoClass & intruder = *intruders[index];
		Cell const place = intruder.Get_Cell();
		std::stable_sort(free.begin(), free.end(), [&](FootClass const * left, FootClass const * right) {
			return(Cells_Between(left->Get_Cell(), place) < Cells_Between(right->Get_Cell(), place));
		});
		std::erase_if(free, [&](FootClass * soldier) {
			if (sent[index] >= share || Cells_Between(soldier->Get_Cell(), place) > HELP_REACH || (!Is_Watchdog(house, *soldier) && AdvancedAIRoles::Damage_Rate(*soldier->TClass, *intruder.TClass) <= 0) || (Is_Watchdog(house, *soldier) && intruder.RTTI != RTTI_INFANTRY)) {
				return(false);
			}
			Attack(*soldier, intruder);
			sent[index]++;
			return(true);
		});
	}
	return(free);
}


/// <summary>
/// Sends some soldiers against each enemy who is on its way to take a structure but still far from the base, when they beat those who go
/// with it.
/// </summary>
/// <returns>The soldiers who are not needed for that.</returns>
ArmyClass::SoldiersType ArmyClass::Meet_On_The_Way(HouseClass const & house, KnowledgeClass const & knowledge, SoldiersType const & soldiers)
{
	constexpr int OUTER_MARGIN = 40;
	constexpr int HELP_REACH = 35;
	constexpr int ESCORT = 10;			// Enemies this near go with it.
	constexpr int LEAST_ODDS_THERE = 200;
	constexpr std::size_t FEW = 2;
	constexpr std::size_t MANY = 8;

	SoldiersType free = soldiers;
	Cell const center = house.Base.PlacementCenter;
	bool const is_awake = Frame / TICKS_PER_SECOND % AdvancedAISkillType::Of(house).Reaction == 0;
	for (SightingType const & sighting : knowledge.Sightings()) {
		if (!sighting.Is_Intruder() || !sighting.IsPlaceKnown || Frame - sighting.SeenFrame > 2 * TICKS_PER_SECOND || Is_Near_Base(house, sighting.Place, INTRUDER_MARGIN) || !Is_Near_Base(house, sighting.Place, OUTER_MARGIN)) {
			continue;
		}
		TechnoClass * const intruder = Techno_By_ID(sighting.ID);
		bool const is_hunted = std::any_of(free.begin(), free.end(), [&](FootClass const * soldier) { return(Is_After(*soldier, intruder)); });
		bool const comes_closer = sighting.Before != Cell(0, 0) && Cells_Between(sighting.Place, center) < Cells_Between(sighting.Before, center);
		if (intruder == NULL || intruder->IsInLimbo || (!is_hunted && (!comes_closer || !is_awake))) {
			continue;
		}
		SoldiersType able;
		for (FootClass * soldier : free) {
			if (Cells_Between(soldier->Get_Cell(), sighting.Place) <= HELP_REACH && AdvancedAIRoles::Damage_Rate(*soldier->TClass, *sighting.Type) > 0) {
				able.push_back(soldier);
			}
		}
		// Those who are after it already stay on it, then the nearest.
		std::stable_sort(able.begin(), able.end(), [&](FootClass const * left, FootClass const * right) {
			bool const is_left_after = Is_After(*left, intruder);
			bool const is_right_after = Is_After(*right, intruder);
			return(is_left_after != is_right_after ? is_left_after : Cells_Between(left->Get_Cell(), sighting.Place) < Cells_Between(right->Get_Cell(), sighting.Place));
		});
		ForceList const escort = Enemies_Around(knowledge, sighting.Place, ESCORT, false);
		SoldiersType hunters;
		for (std::size_t count = FEW; count <= std::min(MANY, able.size()) && hunters.empty(); count++) {
			SoldiersType const nearest(able.begin(), able.begin() + count);
			if (AdvancedAIRoles::Odds(Force_Of(nearest), escort) >= LEAST_ODDS_THERE) {
				hunters = nearest;
			}
		}
		if (!hunters.empty() && !is_hunted) {
			AUTOTEST_LOG("aireason %s sends %d soldiers to meet %s at %d,%d, frame %d\n", house.Class->Name(), (int)hunters.size(), sighting.Type->Name(), sighting.Place.X, sighting.Place.Y, Frame);
		}
		for (FootClass * hunter : hunters) {
			Attack(*hunter, *intruder);
			std::erase(free, hunter);
		}
	}
	return(free);
}


/// <summary>
/// Sells a structure that an engineer is sure to take, for half its price instead of nothing. Each engineer makes the house sell one at most,
/// so nobody clears a base by walking about in it.
/// </summary>
void ArmyClass::Sell_What_Is_Lost(HouseClass const & house, KnowledgeClass const & knowledge)
{
	for (SightingType const & sighting : knowledge.Sightings()) {
		if (std::binary_search(SoldFor.begin(), SoldFor.end(), sighting.ID)) {
			continue;
		}
		BuildingClass * const building = AdvancedAILostBuildings::Sure_To_Be_Taken(house, sighting);
		if (building == NULL) {
			continue;
		}
		AUTOTEST_LOG("aireason %s sells %s at %d,%d before an engineer takes it, frame %d\n", house.Class->Name(), building->Class->Name(), building->Get_Cell().X, building->Get_Cell().Y, Frame);
		SoldFor.insert(std::lower_bound(SoldFor.begin(), SoldFor.end(), sighting.ID), sighting.ID);
		building->Assign_Planning_Path();
	}
}


// Leaves the soldiers nearest to a threat who beat it at the given odds, and returns the others.
static std::vector<FootClass *> Split_Off_Unneeded(std::vector<FootClass *> & soldiers, ForceList const & threat, Cell const & place, int odds)
{
	std::stable_sort(soldiers.begin(), soldiers.end(), [&](FootClass const * left, FootClass const * right) {
		return(Cells_Between(left->Get_Cell(), place) < Cells_Between(right->Get_Cell(), place));
	});
	std::vector<FootClass *> unneeded;
	for (std::size_t count = 8; count < soldiers.size(); count += count / 2) {
		std::vector<FootClass *> const nearest(soldiers.begin(), soldiers.begin() + count);
		if (AdvancedAIRoles::Odds(Force_Of(nearest), threat) >= odds) {
			unneeded.assign(soldiers.begin() + count, soldiers.end());
			soldiers = nearest;
			break;
		}
	}
	return(unneeded);
}


// Whether the house has no construction yard and no way to get one, so that waiting only makes it weaker.
static bool Is_Without_Future(HouseClass const & house)
{
	UnitTypeClass const * const base_unit = house.Country_Unit(Rule->BaseUnit);
	return(house.ConYards.Count() == 0 && house.Count_Owned(house.UQuantity, Rule->BaseUnit) == 0 && (base_unit == NULL || !house.Can_Build_By_The_Rules(*base_unit)));
}


namespace {

// The enemies near a base now.
struct BaseThreatType {
	ForceList Force;							// Those on the ground.
	Cell Place = Cell(0, 0);					// The nearest of them, or 0,0.
	Cell AirPlace = Cell(0, 0);					// The same for flyers.
	int Nearest = INT_MAX;						// How far they are from the middle of the base, in cells.
	int NearestAir = INT_MAX;
	HouseClass const * Raider = NULL;			// Whose the nearest on the ground is.
	bool HasIntruders = false;
};


BaseThreatType Threat_To(HouseClass const & house, KnowledgeClass const & knowledge)
{
	BaseThreatType threat;
	Cell const center = house.Base.PlacementCenter;
	for (SightingType const & sighting : knowledge.Sightings()) {
		if (sighting.Is_Building() || !sighting.IsPlaceKnown || Frame - sighting.SeenFrame > 6 * TICKS_PER_SECOND) {
			continue;
		}
		threat.HasIntruders |= sighting.Is_Intruder() && Is_Near_Base(house, sighting.Place, INTRUDER_MARGIN);
		if (!Is_Near_Base(house, sighting.Place, BASE_MARGIN) || !sighting.Is_Armed() || (sighting.Is_Intruder() && !AdvancedAIRoles::Is_Fighter(*sighting.Type))) {
			continue;
		}
		int const distance = Cells_Between(sighting.Place, center);
		if (sighting.Type->Is_Flyer()) {
			if (distance < threat.NearestAir) {
				threat.NearestAir = distance;
				threat.AirPlace = sighting.Place;
			}
			continue;
		}
		Add_Force(threat.Force, *sighting.Type, sighting.Health, sighting.Mode());
		if (distance < threat.Nearest) {
			threat.Nearest = distance;
			threat.Place = sighting.Place;
			threat.Raider = sighting.Owner;
		}
	}
	return(threat);
}

} // namespace


/// <summary>
/// Sends the reserve against enemies near the base, calls attacks back that have not begun when the reserve is too weak, and otherwise
/// keeps the reserve at the rally point.
/// </summary>
void ArmyClass::Defend(HouseClass & house, KnowledgeClass const & knowledge)
{
	Refill_Orders();
	// The balance of the fights fades by half each minute.
	if (Frame - BalanceFrame >= TICKS_PER_MINUTE) {
		BalanceFrame = Frame;
		Destroyed /= 2;
		Lost /= 2;
	}
	if (!IsInCommand) {
		return;
	}

	BaseThreatType const present = Threat_To(house, knowledge);
	ForceList const & threat = present.Force;
	Cell place = present.Place;
	Cell const air_place = present.AirPlace;

	Mend(house);
	Stances.Look(house, knowledge);
	SoldiersType reserve = Reserve(house);
	SoldiersType const garrison = Soldiers_Of(house, Garrison);
	Garrison = IDs_Of(garrison);
	Spare_Friends(reserve);
	Post_Garrison(house, reserve, Worth_Of(garrison));
	reserve = Meet_On_The_Way(house, knowledge, reserve);
	bool const is_threatened = place != Cell(0, 0) || air_place != Cell(0, 0) || present.HasIntruders;
	if (!is_threatened) {
		ThreatFrame = -1;
	} else if (ThreatFrame < 0) {
		ThreatFrame = Frame;
	}

	if (is_threatened && Frame - ThreatFrame >= AdvancedAISkillType::Of(house).Reaction * TICKS_PER_SECOND) {
		int const odds = place != Cell(0, 0) ? AdvancedAIRoles::Odds(Force_Of(reserve), threat) : 1000;
		if (present.HasIntruders) {
			Sell_What_Is_Lost(house, knowledge);
		}
		if (Frame - LastAlarmFrame > 30 * TICKS_PER_SECOND) {
			bool const from_air = place == Cell(0, 0) && air_place != Cell(0, 0);
			Cell const shown = from_air ? air_place : place;
			AUTOTEST_LOG("aireason %s defends at %d,%d%s with %d soldiers, odds %d, frame %d\n", house.Class->Name(), shown.X, shown.Y,
				from_air ? " against aircraft" : place == Cell(0, 0) ? " against intruders" : "", (int)(reserve.size() + garrison.size()), odds, Frame);
			LastAlarmFrame = Frame;
		}
		if (odds < 110 && !Is_Without_Future(house)) {
			// A few enemies are no reason to call a whole army back.
			int const threat_worth = Worth_Of(threat);
			for (SquadType & squad : Squads) {
				bool const has_begun = squad.Stage != StageType::MARCH && squad.Stage != StageType::GATHER;
				if (!has_begun && threat_worth * 5 >= Worth_Of(Soldiers_Of(house, squad.Members))) {
					Set_Stage(house, squad, StageType::WITHDRAW, "the base needs it", odds);
				}
			}
		}
		// Those on the ground wait on the shore for enemies at sea.
		if (place != Cell(0, 0) && Map[place].Passability == PASSABLE_WATER) {
			place = Map.Nearby_Location(place, SPEED_TRACK);
		}
		// A hopeless fight waits near the base's own defenses.
		bool const inside = place != Cell(0, 0) && Is_Near_Base(house, place, 2);
		Cell const stand = odds >= 60 || inside ? place : Fallback_Place(house);
		reserve = Stop_Intruders(house, knowledge, reserve);
		SoldiersType posted;
		for (FootClass * soldier : Stop_Intruders(house, knowledge, garrison)) {
			if (Holds_Dug_In(house, *soldier)) {
				continue;
			}
			if (place != Cell(0, 0) && Cells_Between(soldier->Get_Cell(), place) <= BATTLE) {
				Go(*soldier, place, true);
			} else {
				posted.push_back(soldier);
			}
		}
		Stand_Guard(house, posted);
		// The nearest who are enough for it go, and the others stay ready.
		int const strength = static_cast<int>(reserve.size());
		SoldiersType const idle = place != Cell(0, 0) ? Split_Off_Unneeded(reserve, threat, place, CERTAIN_ODDS) : SoldiersType();
		Stand_By(house, idle, strength);
		for (FootClass * soldier : reserve) {
			if (Holds_Dug_In(house, *soldier)) {
				continue;
			}
			bool const against_air = air_place != Cell(0, 0) && AdvancedAIRoles::Has_Role(*soldier->TClass, RoleType::ANTI_AIR);
			if (place != Cell(0, 0)) {
				Go(*soldier, against_air && present.NearestAir < present.Nearest ? air_place : stand, true);
			} else if (against_air) {
				Go(*soldier, air_place, true);
			}
		}
		Focus_Fire(knowledge, reserve);
		Focus_Fire(knowledge, garrison);
		return;
	}

	Stand_Guard(house, garrison);
	for (FootClass * engineer : Engineers_Of(house, NULL)) {
		if (Cells_Between(engineer->Get_Cell(), Rally) > CLOSE) {
			Go(*engineer, Rally, false);
		}
	}
	Stand_By(house, reserve, static_cast<int>(reserve.size()));
}


// How long vehicles wait for a Chronosphere without being told again.
constexpr int SPHERE_WAIT = 12 * TICKS_PER_SECOND;


// Keeps soldiers in their places at the rally point.
void ArmyClass::Stand_By(HouseClass const & house, SoldiersType soldiers, int strength)
{
	Take_Turns(soldiers);
	HomeGround.Survey(house);
	for (FootClass * soldier : soldiers) {
		// The attacks need orders too.
		if (OrdersLeft <= Rule->AdvancedAIOrders / 2) {
			return;
		}
		auto const sphere = std::lower_bound(SphereGroup.begin(), SphereGroup.end(), static_cast<int>(soldier->ID));
		if (Frame - SphereFrame < SPHERE_WAIT && sphere != SphereGroup.end() && *sphere == static_cast<int>(soldier->ID)) {
			int const number = static_cast<int>(sphere - SphereGroup.begin());
			Cell const slot(SpherePlace.X + number % 3 - 1, SpherePlace.Y + number / 3 - 1);
			if (soldier->Get_Cell() != slot) {
				Go(*soldier, slot, false);
			}
			continue;
		}
		Cell const place = Place_In_Line(*soldier, Rally, Front, strength, &HomeGround);
		if (Holds_Dug_In(house, *soldier)) {
			continue;
		}
		Cell const present = soldier->Get_Cell();
		bool const is_in_the_way = present != place && soldier->NavCom == NULL && (HomeGround.Is_Lane(present) || HomeGround.Is_Site(present) || Map[present].Tiberium_Value() > 0);
		if (Cells_Between(present, place) > Elbow_Room(strength) || is_in_the_way) {
			Go(*soldier, place, true);
		}
	}
}


// The engineers who belong to an attack, or those who wait for one.
ArmyClass::SoldiersType ArmyClass::Engineers_Of(HouseClass const & house, SquadType const * squad) const
{
	SoldiersType engineers;
	for (int index = 0; index < Infantry.Count(); index++) {
		InfantryClass & soldier = *Infantry[index];
		if (!soldier.Class->IsEngineer || !Takes_Orders(house, soldier) || soldier.Team != NULL) {
			continue;
		}
		auto const has = [&](SquadType const & entry) { return(std::binary_search(entry.Engineers.begin(), entry.Engineers.end(), static_cast<int>(soldier.ID))); };
		if (squad != NULL ? has(*squad) : std::none_of(Squads.begin(), Squads.end(), has) && !Neutral.Is_Under_Way(soldier.ID)) {
			engineers.push_back(&soldier);
		}
	}
	return(engineers);
}


TechnoTypeClass const * ArmyClass::Engineer_To_Train(HouseClass & house) const
{
	AttackPlanType const * const plan = Current_Plan(house);
	int const wanted = plan == NULL || IsMarooned ? 0 : plan->Engineers;
	if (!IsInCommand || static_cast<int>(Engineers_Of(house, NULL).size()) >= std::max(wanted, Neutral.Wants_Engineer() && house.UnitFactories > 0 ? 1 : 0) || house.Available_Money() < 2 * POOR) {
		return(NULL);
	}
	InfantryTypeClass const * choice = NULL;
	for (int index = 0; index < InfantryTypes.Count(); index++) {
		InfantryTypeClass const & type = *InfantryTypes[index];
		if (type.IsEngineer && (choice == NULL || type.Raw_Cost() < choice->Raw_Cost()) && house.Can_Build_By_The_Rules(type)) {
			choice = &type;
		}
	}
	if (choice != NULL && !Neutral.Wants_Engineer() && !AdvancedAIRules::Do_Engineers_Pay(Captured, EngineersLost, choice->Raw_Cost())) {
		return(NULL);
	}
	return(choice);
}


/// <summary>
/// Returns the soldier to train for the garrison: the one who is best at catching engineers, until there is one for each structure that
/// makes things and one more.
/// </summary>
TechnoTypeClass const * ArmyClass::Hunter_To_Train(HouseClass & house) const
{
	constexpr int MOST_HUNTERS = 3;
	constexpr int DEAREST = 400;

	if (!IsInCommand || house.Available_Money() < POOR) {
		return(NULL);
	}
	InfantryTypeClass const * choice = NULL;
	int best = 0;
	for (int index = 0; index < InfantryTypes.Count(); index++) {
		InfantryTypeClass const & type = *InfantryTypes[index];
		int const value = type.Raw_Cost() <= DEAREST && !type.Is_Flyer() ? AdvancedAIRoles::Hunter_Value(type) : 0;
		if (value > best && house.Can_Build_By_The_Rules(type)) {
			best = value;
			choice = &type;
		}
	}
	int const wanted = std::min(house.ConYards.Count() + house.UnitFactories + house.InfantryFactories + 1, MOST_HUNTERS);
	return(choice != NULL && house.IQuantity.Value(choice->Fetch_Heap_ID()) < wanted ? choice : NULL);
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


/// <summary>
/// Gives a soldier its place in a formation around a point: armor in front, soldiers and light vehicles behind it, long-range weapons
/// last, spread to both sides. The place follows from the soldier alone, so nobody moves when others come and go.
/// </summary>
Cell ArmyClass::Place_In_Line(FootClass const & soldier, Cell const & anchor, Cell const & front, int strength, HomeGroundClass const * ground) const
{
	using AdvancedAIRules::LineType;
	constexpr int ASIDE = 5;

	int const wide = AdvancedAIRules::Columns_For(strength);
	int const column = soldier.ID % wide - wide / 2;
	int const rank = soldier.ID / wide % AdvancedAIRules::Ranks_For(strength);
	bool const is_siege = AdvancedAIRoles::Has_Role(*soldier.TClass, RoleType::SIEGE);
	bool const is_armor = soldier.RTTI == RTTI_UNIT && AdvancedAIRoles::Has_Role(*soldier.TClass, RoleType::ANTI_ARMOR);
	int const forward = AdvancedAIRules::Cells_Forward(is_siege ? LineType::BACK : is_armor ? LineType::FRONT : LineType::MIDDLE, rank, strength);

	int const dx = front.X - anchor.X;
	int const dy = front.Y - anchor.Y;
	int const length = std::max(1, static_cast<int>(AdvancedAIRules::Square_Root(static_cast<long long>(dx) * dx + static_cast<long long>(dy) * dy)));
	// An attack across the water has places at sea too.
	MZoneType const movement = IsMarooned && ground == NULL ? MZONE_AMPHIBIOUS : MZONE_NORMAL;
	int const zone = Map.Get_Cell_Zone(anchor, movement, Map[anchor].Is_Bridge_Here());
	// Where the ground does not allow it, closer to the point.
	for (int share = 3; share > 0; share--) {
		Cell const place(anchor.X + (dx * forward - dy * column * 2) * share / (3 * length), anchor.Y + (dy * forward + dx * column * 2) * share / (3 * length));
		if (Map.In_Local_Radar(place) && Map.Get_Cell_Zone(place, movement, Map[place].Is_Bridge_Here()) == zone) {
			if (ground == NULL || ground->Is_Free(place)) {
				return(place);
			}
			Cell const free = ground->Free_Near(place, zone, ASIDE);
			if (free != Cell(0, 0)) {
				return(free);
			}
		}
	}
	return(anchor);
}


// Behind the rally point, where the defenses of the base help.
Cell ArmyClass::Fallback_Place(HouseClass const & house) const
{
	Cell const center = house.Base.PlacementCenter;
	return(Cell((center.X + Rally.X) / 2, (center.Y + Rally.Y) / 2));
}


// Notes the most enemies an assault has had around it at one time. Those who come one after the other are easier to beat.
void ArmyClass::Meet_Enemies(KnowledgeClass const & knowledge, SquadType & squad, Cell const & middle) const
{
	squad.MetWorth = std::max(squad.MetWorth, Worth_Of(Enemies_Around(knowledge, middle, BATTLE, squad.IsFlying)));
}


// Takes what an assault that ends has met into account for the next ones.
void ArmyClass::Learn_From(HouseClass const & house, SquadType & squad)
{
	if (squad.Stage != StageType::ASSAULT || squad.IsFlying || (squad.MetWorth == 0 && squad.ExpectedWorth == 0)) {
		return;
	}
	Surprise = AdvancedAIRules::Learn_Surprise(Surprise, squad.MetWorth, squad.ExpectedWorth);
	AUTOTEST_LOG("aireason %s met enemies worth %d where it knew of %d, surprise %d percent, frame %d\n", house.Class->Name(), squad.MetWorth, squad.ExpectedWorth, Surprise, Frame);
	squad.MetWorth = 0;
}


void ArmyClass::Set_Stage(HouseClass const & house, SquadType & squad, StageType stage, char const * reason, int odds)
{
	static char const * const _names[] = {"marches", "gathers", "bombards", "assaults", "withdraws"};
	Learn_From(house, squad);
	squad.Stage = stage;
	squad.StageFrame = Frame;
	AUTOTEST_LOG("aireason %s %s %s to %d,%d with %d of %d%s: %s, odds %d, frame %d\n", house.Class->Name(), Plan_Of(house, squad.Plan).Name.c_str(), _names[static_cast<int>(stage)],
		squad.Target.X, squad.Target.Y, (int)squad.Members.size(), squad.Strength, squad.IsFlying ? " by air" : "", reason, odds, Frame);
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
bool ArmyClass::Find_Target(HouseClass const & house, KnowledgeClass const & knowledge, AttackPlanType const & plan, Cell const & from, SoldiersType const & soldiers, bool is_flying, Cell & target, WishType const & wish) const
{
	int const own_worth = Worth_Of(soldiers);
	int const reach = Longest_Reach(soldiers);
	// Without any structure left, what was seen lately will do.
	bool const has_structures = std::any_of(knowledge.Sightings().begin(), knowledge.Sightings().end(), [](SightingType const & sighting) { return(sighting.Is_Building()); });
	// The guards are listed once, because every target asks for those around it.
	std::vector<std::pair<Cell, int>> dangers;
	for (SightingType const & sighting : knowledge.Sightings()) {
		if (sighting.IsPlaceKnown && Is_Dangerous(sighting, is_flying)) {
			dangers.emplace_back(sighting.Place, sighting.Worth());
		}
	}
	long long best = 0;
	for (SightingType const & sighting : knowledge.Sightings()) {
		int kind = sighting.IsPlaceKnown ? Kind_Value(plan.Target, sighting) : 0;
		if (!has_structures && !plan.Is_Raid() && sighting.IsPlaceKnown && Frame - sighting.SeenFrame < 20 * TICKS_PER_SECOND) {
			kind = std::max(kind, 1);
		}
		// Those at its own base are up to the defense.
		if (!sighting.Is_Building() && Is_Near_Base(house, sighting.Place, BASE_MARGIN)) {
			kind = 0;
		}
		if (kind == 0 || (sighting.Is_Building() && static_cast<BuildingTypeClass const *>(sighting.Type)->IsWall)) {
			continue;
		}
		if (wish.Elsewhere != Cell(0, 0) && Cells_Between(wish.Elsewhere, sighting.Place) <= BATTLE) {
			continue;
		}
		Cell const place = Routes.Reachable_Near(sighting.Place);
		if (is_flying && Is_Tried_In_Vain(sighting, true)) {
			continue;
		}
		if (!is_flying && (place == Cell(0, 0) || Cells_Between(place, sighting.Place) > REACH || !Can_Hit_From_Land(sighting, reach))) {
			continue;
		}
		int guards = 0;
		for (auto const & [danger, worth] : dangers) {
			guards += Cells_Between(danger, sighting.Place) <= BATTLE ? worth : 0;
		}
		int const distance = Cells_Between(sighting.Place, from) + 20;
		// Who sent a raid has the fewer soldiers at home.
		kind *= sighting.Owner == wish.Raider ? 3 : 2;
		long long const value = kind * 100000000LL / distance / (100 + guards * (wish.IsSoft ? 1000LL : 100LL) / std::max(1, own_worth));
		if (value > best) {
			best = value;
			target = sighting.Place;
		}
	}
	return(best > 0);
}


// Logs why no attack sets out now, about twice a minute.
static void Log_Wait(HouseClass const & house, AttackPlanType const & plan, char const * reason, int worth, int wanted, int odds, int needed)
{
	constexpr int EVERY = 10;
	constexpr int DECISION_FRAMES = 16;
	if (Frame / DECISION_FRAMES / AdvancedAISkillType::Of(house).Decision % EVERY == 0) {
		AUTOTEST_LOG("aireason %s holds %s back: %s, worth %d of %d, odds %d of %d, frame %d\n", house.Class->Name(), plan.Name.c_str(), reason, worth, wanted, odds, needed, Frame);
	}
}


/// <summary>
/// Picks a plan for the next attack, waits until the reserve is up to it, and sends it out.
/// </summary>
void ArmyClass::Prepare_Attack(HouseClass & house, KnowledgeClass const & knowledge)
{
	AdvancedAISkillType const & skill = AdvancedAISkillType::Of(house);
	std::vector<AttackPlanType> const & plans = Plans_Of(house);
	if (!IsInCommand || Rally == Cell(0, 0) || plans.empty()) {
		return;
	}

	int const seconds = Frame / TICKS_PER_SECOND;
	bool const is_last_stand = Is_Without_Future(house);
	bool const may_raid = !is_last_stand && Is_Base_Guarded(house);
	auto const is_out_of_time = [seconds](AttackPlanType const & plan) { return(plan.MaxTime != 0 && seconds >= plan.MaxTime); };
	if (Current_Plan(house) != NULL && ((Current_Plan(house)->Is_Raid() && !may_raid) || is_out_of_time(*Current_Plan(house)))) {
		Plan = -1;
	}
	if (Current_Plan(house) == NULL) {
		int total = 0;
		auto weight = [&](AttackPlanType const & plan) {
			if (plan.Is_Raid() && !may_raid) {
				return(0);
			}
			return(seconds >= plan.MinTime && !is_out_of_time(plan) ? plan.Weight : 0);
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
		LastAttackFrame = LastAttackFrame < 0 ? Frame : LastAttackFrame;
		AUTOTEST_LOG("aireason %s prepares %s, frame %d\n", house.Class->Name(), Current_Plan(house)->Name.c_str(), Frame);
	}
	int const attacks = static_cast<int>(std::count_if(Squads.begin(), Squads.end(), [](SquadType const & squad) { return(!squad.IsLate); }));
	constexpr int MORE_ATTACKS = 2;
	bool const may_attack = Is_Far_Ahead(house, knowledge) ? attacks < skill.Attacks + MORE_ATTACKS : attacks < skill.Attacks && Frame >= NextAttackFrame;
	if (!may_attack) {
		Log_Wait(house, *Current_Plan(house), attacks > 0 ? "enough attacks" : "the pause", 0, 0, 0, 0);
		return;
	}

	// The flyers go on their own: the others would arrive long before them or long after, and fear other guns.
	SoldiersType walkers = Reserve(house);
	SoldiersType flyers;
	std::erase_if(walkers, [&](FootClass * soldier) {
		if (soldier->TClass->Is_Flyer()) {
			flyers.push_back(soldier);
		}
		return(soldier->TClass->Is_Flyer());
	});
	std::erase_if(walkers, [&](FootClass const * soldier) { return(!May_Attack(*soldier)); });
	if (!flyers.empty() && !Current_Plan(house)->Is_Raid() && Send_Attack(house, knowledge, flyers, true, NULL)) {
		return;
	}
	// Those who beat the enemies at the base stay, and the others are free.
	constexpr int ENOUGH_ODDS = 180;
	BaseThreatType const threat = Threat_To(house, knowledge);
	if (threat.Place != Cell(0, 0)) {
		walkers = Split_Off_Unneeded(walkers, threat.Force, threat.Place, ENOUGH_ODDS);
		if (walkers.empty()) {
			Log_Wait(house, *Current_Plan(house), "it defends", 0, 0, 0, 0);
			return;
		}
	}
	Send_Attack(house, knowledge, walkers, false, threat.Raider);
}


/// <summary>
/// Sends out an attack by the current plan when the soldiers are up to it.
/// </summary>
/// <param name="raider">The house whose soldiers are at the base now, or NULL. The home guard has stayed behind then.</param>
/// <returns>bool; Did it set out?</returns>
bool ArmyClass::Send_Attack(HouseClass & house, KnowledgeClass const & knowledge, SoldiersType const & soldiers, bool is_flying, HouseClass const * raider)
{
	int const seconds = Frame / TICKS_PER_SECOND;
	bool const is_last_stand = Is_Without_Future(house);
	AttackPlanType const & plan = *Current_Plan(house);
	bool const is_patient = Frame - PlanFrame < plan.Patience * TICKS_PER_SECOND;
	int const rounds = (Frame - LastAttackFrame) / std::max(1, plan.Patience * TICKS_PER_SECOND);
	// An army that has waited this long takes what it is up to.
	constexpr int MODEST_FRAMES = 3 * TICKS_PER_MINUTE;
	constexpr int MODEST_WORTH = 3000;
	bool const is_modest = Frame - LastAttackFrame >= MODEST_FRAMES;

	SoldiersType force;
	int const enemy_army = Known_Army_Worth(knowledge);
	int const reserve_worth = Worth_Of(soldiers);
	// The enemies are no match for the army any more: it splits up into attacks that are each strong enough for all of them.
	bool const is_far_ahead = !plan.Is_Raid() && Is_Far_Ahead(house, knowledge);
	int const guard = is_last_stand || is_far_ahead || IsMarooned || enemy_army == 0 || raider != NULL ? 0 : (seconds < EARLY ? EARLY_GUARD : HOME_GUARD) * Play_Style_Weights(house.PlayStyle).Garrison / 100;
	int most = reserve_worth * (100 - guard) / 100;
	if (plan.Is_Raid()) {
		most = std::min({most, plan.MaxValue, reserve_worth / 2});
	} else if (is_far_ahead && !is_flying) {
		most = std::min(most, std::max(plan.MinValue, 3 * Enemies_Left(house, knowledge)));
	}
	int worth = 0;
	for (FootClass * soldier : soldiers) {
		int const price = soldier->TClass->Raw_Cost();
		bool const is_home = Cells_Between(soldier->Get_Cell(), Rally) <= 2 * CLOSE || Is_Near_Base(house, soldier->Get_Cell(), BASE_MARGIN);
		if (!is_home || soldier->TClass->MaxSpeed < AdvancedAIRules::Leptons_For_Speed(plan.MinSpeed) || worth + price > most) {
			continue;
		}
		force.push_back(soldier);
		worth += price;
	}
	// A house that cannot grow its army any more goes with what it has.
	bool const is_poor = house.Available_Money() < POOR;
	int const wanted = is_flying ? plan.MinValue / 3 : is_far_ahead ? POOR : is_patient ? plan.MinValue : is_poor ? POOR : plan.MinValue / 2;
	bool const is_small = worth < wanted;
	if ((is_small && (!is_modest || worth < MODEST_WORTH)) || force.empty()) {
		Log_Wait(house, plan, is_flying ? "too few flyers" : "too few soldiers", worth, wanted, 0, reserve_worth);
		if (!is_patient && !is_flying) {
			// The army does not suit this plan, so another one gets its turn.
			Plan = -1;
		}
		return(false);
	}

	// While an attack is under way, the next one goes to its help rather than somewhere else.
	auto const battle = std::find_if(Squads.begin(), Squads.end(), [&](SquadType const & squad) { return(squad.Stage != StageType::WITHDRAW && squad.IsFlying == is_flying && !Plan_Of(house, squad.Plan).Is_Raid()); });
	if (battle != Squads.end() && (plan.Is_Raid() || is_small)) {
		Plan = is_patient || is_flying ? Plan : -1;
		return(false);
	}

	Survey(house, knowledge, Rally, is_flying);
	Cell target(0, 0);
	char const * reason = "a known target";
	SoldiersType joint = force;
	// A house that is clearly ahead opens a second front instead.
	bool const is_ahead = battle != Squads.end() && worth > enemy_army * 2 && worth >= plan.MinValue;
	WishType wish;
	wish.Raider = raider;
	wish.IsSoft = is_small;
	wish.Elsewhere = battle != Squads.end() ? battle->Target : Cell(0, 0);
	if (is_ahead && Find_Target(house, knowledge, plan, Rally, force, is_flying, target, wish)) {
		reason = "a second front";
	} else if (battle != Squads.end()) {
		target = battle->Target;
		reason = "to help the attack";
		SoldiersType const fighting = Soldiers_Of(house, battle->Members);
		joint.insert(joint.end(), fighting.begin(), fighting.end());
	} else if (!Find_Target(house, knowledge, plan, Rally, force, is_flying, target, wish)) {
		if (is_flying) {
			return(false);
		}
		if (plan.Is_Raid() || is_small) {
			Plan = is_patient ? Plan : -1;
			return(false);
		}
		target = Place_To_Search(house, knowledge, Rally);
		reason = "to look for the enemy";
	}
	if (target == Cell(0, 0)) {
		Log_Wait(house, plan, "no target", worth, wanted, 0, 0);
		return(false);
	}

	int const surprise = AdvancedAIRules::Bold_Surprise(Surprise, rounds);
	// Once an attack has met the enemies, the house goes by how many more there were than it knew of.
	int const doubt = IsTested || is_far_ahead ? 0 : AdvancedAIRules::Doubt_After_Waiting(rounds);
	auto const odds_at = [&](Cell const & place) {
		ForceList enemies = Expected_Defenders(house, knowledge, place, is_flying, doubt);
		Scale(enemies, surprise);
		return(AdvancedAIRoles::Odds(Force_Of(joint), enemies));
	};
	int odds = odds_at(target);
	// Each further round of patience settles for a little less.
	int const needed = is_last_stand ? LEAST_ODDS : AdvancedAIRules::Odds_After_Waiting(plan.Odds, rounds);
	if (odds < needed && is_modest && !is_small && battle == Squads.end()) {
		Cell place(0, 0);
		wish.IsSoft = true;
		if (Find_Target(house, knowledge, plan, Rally, force, is_flying, place, wish) && Cells_Between(place, target) > BATTLE) {
			int const soft_odds = odds_at(place);
			if (soft_odds > odds) {
				odds = soft_odds;
				target = place;
				reason = "a softer target";
			}
		}
	}
	if (odds < needed) {
		Log_Wait(house, plan, is_flying ? "bad odds by air" : "bad odds", worth, enemy_army, odds, needed);
		// A raid stays small, so waiting does not improve its odds. An army that is too small may suit another plan.
		if ((plan.Is_Raid() || (is_small && !is_flying)) && !is_patient) {
			Plan = -1;
		}
		return(false);
	}

	SquadType squad;
	squad.IsFlying = is_flying;
	squad.Members = IDs_Of(force);
	if (plan.Engineers > 0 && !is_flying) {
		squad.Engineers = IDs_Of(Engineers_Of(house, NULL));
	}
	squad.Strength = static_cast<int>(force.size());
	squad.Plan = Plan;
	squad.Target = target;
	squad.Surprise = surprise;
	squad.Doubt = doubt;
	squad.Way = Routes.Way_To(Rally, target, worth);
	if (squad.Way.empty() && is_flying) {
		squad.Way.push_back(target);
	}
	if (squad.Way.empty()) {
		return(false);
	}
	Set_Stage(house, squad, StageType::MARCH, reason, odds);
	Squads.push_back(squad);
	NextAttackFrame = Frame + plan.Pause * TICKS_PER_SECOND;
	if (!is_flying) {
		LastAttackFrame = Frame;
		Plan = -1;
	}
	return(true);
}


void ArmyClass::Lead_Attacks(HouseClass & house, KnowledgeClass const & knowledge)
{
	if (!IsInCommand) {
		return;
	}
	Stances.Look(house, knowledge);
	// Each attack gets its share of the orders, and what one leaves goes to the next.
	int left = OrdersLeft;
	int waiting = static_cast<int>(Squads.size());
	for (SquadType & squad : Squads) {
		int const share = left / waiting--;
		OrdersLeft = share;
		Lead_Attack(house, knowledge, squad);
		left -= share - OrdersLeft;
	}
	OrdersLeft = left;
	Squads.insert(Squads.end(), Followers.begin(), Followers.end());
	Followers.clear();
	std::erase_if(Squads, [](SquadType const & squad) { return(squad.Members.empty()); });
	Join_Attacks(house);
}


void ArmyClass::Lead_Attack(HouseClass & house, KnowledgeClass const & knowledge, SquadType & squad)
{
	SoldiersType members = Soldiers_Of(house, squad.Members);
	SoldiersType const engineers = Engineers_Of(house, &squad);
	squad.Members = IDs_Of(members);
	Take_Turns(members);
	Spare_Friends(members);
	squad.Engineers = IDs_Of(engineers);
	if (members.empty()) {
		Learn_From(house, squad);
		AUTOTEST_LOG("aireason %s %s is lost, frame %d\n", house.Class->Name(), Plan_Of(house, squad.Plan).Name.c_str(), Frame);
		return;
	}

	Cell const middle = Middle_Of(members);
	if (squad.Stage == StageType::WITHDRAW) {
		for (FootClass * soldier : members) {
			Go(*soldier, Rally, false);
		}
		for (FootClass * engineer : engineers) {
			Go(*engineer, Rally, false);
		}
		if (Count_Near(members, Rally, 2 * CLOSE) * 2 >= static_cast<int>(members.size()) || Frame - squad.StageFrame > 60 * TICKS_PER_SECOND) {
			squad.Members.clear();
		}
		return;
	}

	SoldiersType fighting;
	for (FootClass * soldier : members) {
		if (Cells_Between(soldier->Get_Cell(), middle) <= BATTLE) {
			fighting.push_back(soldier);
		}
	}
	ForceList const enemies = Enemies_Around(knowledge, middle, BATTLE, squad.IsFlying);
	int const odds = AdvancedAIRoles::Odds(Force_Of(fighting), enemies);
	if (!enemies.empty() && Frame % (5 * TICKS_PER_SECOND) <= TICKS_PER_SECOND) {
		AUTOTEST_LOG("aireason %s fights at %d,%d in stage %d with %d of %d soldiers, worth %d against %d: odds %d, frame %d\n", house.Class->Name(), middle.X, middle.Y, static_cast<int>(squad.Stage), (int)fighting.size(), (int)members.size(),
			Worth_Of(Force_Of(fighting)), Worth_Of(enemies), odds, Frame);
	}
	if (!enemies.empty() && odds < AdvancedAIRules::Retreat_Odds(Plan_Of(house, squad.Plan).Retreat, Destroyed, Lost) && !Is_Near_Base(house, middle, BASE_MARGIN)) {
		Set_Stage(house, squad, StageType::WITHDRAW, "the odds turned", odds);
		return;
	}
	if (squad.Stage == StageType::ASSAULT) {
		Meet_Enemies(knowledge, squad, middle);
		if (AdvancedAIRules::Is_Spent(static_cast<int>(members.size()), squad.Strength, odds)) {
			Set_Stage(house, squad, StageType::WITHDRAW, "too few are left", odds);
			return;
		}
		Assault(house, knowledge, squad, members, middle);
	} else {
		March(house, knowledge, squad, members, middle);
	}
	if (!squad.IsFlying && !enemies.empty()) {
		Focus_Fire(knowledge, fighting);
	}
	Lead_Engineers(house, knowledge, squad, engineers, middle);
}


void ArmyClass::Leave_Late_Behind(HouseClass const & house, SquadType & squad, SoldiersType const & members, Cell const & middle)
{
	constexpr int BEHIND = BATTLE + 5;
	constexpr int GROUP = 5;

	SoldiersType late;
	for (FootClass * soldier : members) {
		if (Cells_Between(soldier->Get_Cell(), middle) > BEHIND) {
			late.push_back(soldier);
		}
	}
	if (late.empty() || squad.IsFlying) {
		return;
	}
	std::vector<int> const ids = IDs_Of(late);
	std::erase_if(squad.Members, [&](int id) { return(std::binary_search(ids.begin(), ids.end(), id)); });
	bool const is_group = static_cast<int>(late.size()) >= GROUP;
	AUTOTEST_LOG("aireason %s leaves %d of %d behind, who %s, frame %d\n", house.Class->Name(), (int)late.size(), (int)members.size(), is_group ? "follow together" : "go home", Frame);
	if (!is_group) {
		return;
	}
	SquadType follower = squad;
	follower.Members = ids;
	follower.Engineers.clear();
	follower.Strength = static_cast<int>(ids.size());
	follower.Stage = StageType::MARCH;
	follower.StageFrame = Frame;
	follower.IsLate = true;
	// From the point of the way they have come to.
	Cell const place = Middle_Of(late);
	auto const nearest = std::min_element(squad.Way.begin(), squad.Way.end(), [&](Cell const & left, Cell const & right) { return(Cells_Between(left, place) < Cells_Between(right, place)); });
	follower.Leg = static_cast<int>(nearest - squad.Way.begin());
	Followers.push_back(follower);
}


/// <summary>
/// Makes one attack of two that have the same target once they are together.
/// </summary>
void ArmyClass::Join_Attacks(HouseClass const & house)
{
	std::vector<Cell> middles;
	for (SquadType const & squad : Squads) {
		middles.push_back(Middle_Of(Soldiers_Of(house, squad.Members)));
	}
	for (std::size_t index = 1; index < Squads.size(); index++) {
		SquadType const late = Squads[index];
		for (std::size_t first = 0; first < index; first++) {
			SquadType & early = Squads[first];
			if (early.IsFlying != late.IsFlying || early.Stage == StageType::WITHDRAW || late.Stage == StageType::WITHDRAW || Cells_Between(early.Target, late.Target) > CLOSE
				|| Cells_Between(middles[first], middles[index]) > BATTLE) {
				continue;
			}
			AUTOTEST_LOG("aireason %s joins %d soldiers to %d at %d,%d, frame %d\n", house.Class->Name(), (int)late.Members.size(), (int)early.Members.size(), middles[first].X, middles[first].Y, Frame);
			early.Members.insert(early.Members.end(), late.Members.begin(), late.Members.end());
			std::sort(early.Members.begin(), early.Members.end());
			early.Engineers.insert(early.Engineers.end(), late.Engineers.begin(), late.Engineers.end());
			std::sort(early.Engineers.begin(), early.Engineers.end());
			early.Strength = static_cast<int>(early.Members.size());
			Squads.erase(Squads.begin() + index);
			return;
		}
	}
}


// Whether a known base defense reaches a group at a place.
static bool Is_Under_Guns(KnowledgeClass const & knowledge, Cell const & cell)
{
	constexpr int SPREAD = 5;
	return(std::any_of(knowledge.Sightings().begin(), knowledge.Sightings().end(), [&](SightingType const & sighting) {
		return(sighting.Is_Building() && sighting.IsPlaceKnown && Cells_Between(sighting.Place, cell) <= AdvancedAIRoles::Ground_Reach(*sighting.Type) + SPREAD && AdvancedAIRoles::Ground_Reach(*sighting.Type) > 0);
	}));
}


bool ArmyClass::Bombard(HouseClass const & house, SoldiersType const & members, KnowledgeClass const & knowledge, Cell const & place)
{
	constexpr int LEAST_GUNS = 3;
	constexpr int ADVANTAGE = 2;

	bool is_shooting = false;
	int guns = 0;
	for (FootClass * soldier : members) {
		int const reach = AdvancedAIRoles::Has_Role(*soldier->TClass, RoleType::SIEGE) ? AdvancedAIRoles::Ground_Reach(*soldier->TClass) : 0;
		SightingType const * choice = NULL;
		int nearest = STAND_OFF + BATTLE;
		for (SightingType const & sighting : knowledge.Sightings()) {
			if (reach == 0 || !sighting.Is_Building() || !sighting.IsPlaceKnown || !sighting.Is_Armed() || Cells_Between(sighting.Place, place) > BATTLE
				|| AdvancedAIRoles::Ground_Reach(*sighting.Type) + ADVANTAGE > reach) {
				continue;
			}
			int const distance = Cells_Between(sighting.Place, soldier->Get_Cell());
			if (distance < nearest) {
				nearest = distance;
				choice = &sighting;
			}
		}
		BuildingClass * const target = choice != NULL ? Building_By_ID(choice->ID) : NULL;
		if (target == NULL || target->IsInLimbo) {
			continue;
		}
		guns++;
		if (guns >= LEAST_GUNS || soldier->TarCom != NULL) {
			is_shooting = true;
		}
		bool const has_target = soldier->TarCom != NULL && soldier->TarCom->As_TechnoClass() != NULL && soldier->TarCom->As_TechnoClass()->Is_Weapon_Equipped();
		if (!has_target && !Holds_Dug_In(house, *soldier)) {
			Attack(*soldier, *target);
		}
	}
	return(is_shooting && guns >= LEAST_GUNS);
}


void ArmyClass::Mend(HouseClass const & house)
{
	constexpr int MOST_PATIENTS = 4;
	constexpr int LEAST_PRICE = 700;		// A cheaper vehicle is not worth the way.
	constexpr int DAMAGED = 45;				// Percent of the full strength.
	constexpr int WELL = 90;

	std::vector<int> patients;
	bool const has_depot = std::any_of(Rule->RepairBay.begin(), Rule->RepairBay.end(), [&](BuildingTypeClass const * bay) { return(house.BQuantity.Value(bay->HeapID) > 0); });
	for (int index = 0; has_depot && index < Units.Count(); index++) {
		UnitClass & unit = *Units[index];
		if (!Takes_Orders(house, unit)) {
			continue;
		}
		bool const is_patient = std::binary_search(Patients.begin(), Patients.end(), static_cast<int>(unit.ID));
		int const health = Health_Percent(unit);
		// The depot lets it go when it is done; one that is called away before returns there.
		bool const is_under_way = unit.CurrentMission == MISSION_ENTER || unit.MissionQueue == MISSION_ENTER || unit.IsTethered || unit.In_Radio_Contact();
		if (is_patient ? health >= WELL && !is_under_way : health > DAMAGED || static_cast<int>(patients.size()) >= MOST_PATIENTS || unit.TClass->Raw_Cost() < LEAST_PRICE || unit.TClass->Is_Flyer() || !Is_Soldier(house, unit)) {
			continue;
		}
		if (!is_under_way) {
			// A depot in use is asked again later, on the way there.
			BuildingClass * const depot = unit.Find_Docking_Bay(Rule->RepairBay, false, true);
			if (depot != NULL && OrdersLeft > 0) {
				OrdersLeft--;
				unit.Clear_Navigation_List();
				unit.Assign_Target(NULL);
				unit.Assign_Mission(MISSION_ENTER);
				unit.Assign_Destination(depot);
				AUTOTEST_LOG("aireason %s sends %s at %d percent to the depot, frame %d\n", house.Class->Name(), unit.TClass->Name(), health, Frame);
			} else if (!is_patient) {
				continue;
			} else if (Cells_Between(unit.Get_Cell(), Rally) > 2 * CLOSE) {
				Go(unit, Rally, false);
			}
		}
		patients.push_back(unit.ID);
	}
	// A hero who heals by himself does so behind the army.
	constexpr int HURT = 50;
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass & techno = *Technos[index];
		if (!Is_Soldier(house, techno) || !AdvancedAIRoles::Is_Champion(*techno.TClass) || !(techno.TClass->IsSelfHealing || techno.Has_Ability(ABILITY_SELF_HEAL)) || std::find(patients.begin(), patients.end(), static_cast<int>(techno.ID)) != patients.end()) {
			continue;
		}
		FootClass & champion = static_cast<FootClass &>(techno);
		bool const is_patient = std::binary_search(Patients.begin(), Patients.end(), static_cast<int>(champion.ID));
		int const health = Health_Percent(champion);
		if (health >= (is_patient ? WELL : HURT)) {
			continue;
		}
		if (!is_patient) {
			AUTOTEST_LOG("aireason %s takes its %s back at %d percent, frame %d\n", house.Class->Name(), champion.TClass->Name(), health, Frame);
		}
		Cell const refuge = Fallback_Place(house);
		if (Cells_Between(champion.Get_Cell(), refuge) > CLOSE) {
			Go(champion, Map.Nearby_Location(refuge, SPEED_FOOT), false);
		}
		patients.push_back(champion.ID);
	}
	std::sort(patients.begin(), patients.end());
	Patients = patients;
	for (SquadType & squad : Squads) {
		std::erase_if(squad.Members, [&](int id) { return(std::binary_search(Patients.begin(), Patients.end(), id)); });
	}
	std::erase_if(Garrison, [&](int id) { return(std::binary_search(Patients.begin(), Patients.end(), id)); });
}


void ArmyClass::March(HouseClass & house, KnowledgeClass const & knowledge, SquadType & squad, SoldiersType const & members, Cell const & middle)
{
	constexpr int LEG_FRAMES = 40 * TICKS_PER_SECOND;
	constexpr int GATHER_FRAMES = 25 * TICKS_PER_SECOND;
	constexpr int WAIT_FRAMES = 80 * TICKS_PER_SECOND;
	constexpr int BOMBARD_FRAMES = 90 * TICKS_PER_SECOND;

	int const last = static_cast<int>(squad.Way.size()) - 1;
	int const count = static_cast<int>(members.size());
	int const together = AdvancedAIRules::Formation_Reach(count);
	Cell const leg = squad.Way[std::min(squad.Leg, last)];
	bool const is_there = Count_Near(members, leg, together) * 100 >= count * 60;

	if (squad.Stage == StageType::BOMBARD) {
		bool const has_target = Frame - squad.StageFrame < BOMBARD_FRAMES && Bombard(house, members, knowledge, squad.Target);
		if (!has_target) {
			Set_Stage(house, squad, StageType::ASSAULT, "nothing left to bombard", 0);
			Leave_Late_Behind(house, squad, members, middle);
			return;
		}
	} else if (squad.Stage == StageType::GATHER) {
		if (Count_Near(members, leg, together) * 100 >= count * 75 || Frame - squad.StageFrame > GATHER_FRAMES) {
			// Those who outrange a defense shoot first.
			if (!squad.IsFlying && Bombard(house, members, knowledge, squad.Target)) {
				Set_Stage(house, squad, StageType::BOMBARD, "it outranges a defense", 0);
				return;
			}
			// The last look before the assault: scouts and the march may have shown more than was known at the start.
			IsTested |= !squad.IsFlying;
			ForceList enemies = squad.IsFlying ? Enemies_Around(knowledge, squad.Target, BATTLE, true) : Expected_Defenders(house, knowledge, squad.Target, false, 0);
			squad.ExpectedWorth = Worth_Of(enemies);
			Scale(enemies, squad.Surprise);
			int const odds = AdvancedAIRoles::Odds(Force_Of(members), enemies);
			int const needed = (Plan_Of(house, squad.Plan).Odds + Plan_Of(house, squad.Plan).Retreat) / 2;
			// Waits for others to join before it gives up.
			if (odds >= needed || Frame - squad.StageFrame > WAIT_FRAMES) {
				Set_Stage(house, squad, odds >= needed ? StageType::ASSAULT : StageType::WITHDRAW, odds >= needed ? "in place" : "too well guarded", odds);
				if (odds >= needed) {
					Leave_Late_Behind(house, squad, members, middle);
				}
				return;
			}
		}
	} else if (Cells_Between(middle, squad.Target) <= STAND_OFF || (squad.Leg >= last && is_there) || (is_there && !squad.IsFlying && Is_Under_Guns(knowledge, squad.Way[std::min(squad.Leg + 1, last)]))) {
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
	Cell const front = squad.Leg < last ? squad.Way[squad.Leg + 1] : squad.Target;
	for (FootClass * soldier : members) {
		if (squad.Stage != StageType::MARCH && Holds_Dug_In(house, *soldier)) {
			continue;
		}
		// Who bombards goes by the target alone.
		if (squad.Stage == StageType::BOMBARD && soldier->TarCom != NULL) {
			continue;
		}
		Cell const place = Place_In_Line(*soldier, goal, front, count);
		if (Cells_Between(soldier->Get_Cell(), place) > Elbow_Room(count)) {
			Go(*soldier, place, true);
		}
	}
}


void ArmyClass::Assault(HouseClass & house, KnowledgeClass const & knowledge, SquadType & squad, SoldiersType const & members, Cell const & middle)
{
	constexpr int NEXT_TARGET = 24;

	// What is left to destroy around the group, the nearest first for each soldier, and a structure that shoots before one that does not.
	std::vector<SightingType const *> structures;
	int const reach = Longest_Reach(members);
	Cell enemy(0, 0);
	int nearest = INT_MAX;
	TechnoClass * prey = NULL;
	int nearest_prey = INT_MAX;
	for (SightingType const & sighting : knowledge.Sightings()) {
		if (!sighting.IsPlaceKnown) {
			continue;
		}
		int const distance = Cells_Between(sighting.Place, middle);
		// A unit that cannot shoot back, such as one that can become a base, is what a group may have come for.
		if (!sighting.Is_Building() && !sighting.Is_Armed() && !sighting.Type->Is_Flyer() && Frame - sighting.SeenFrame <= 3 * TICKS_PER_SECOND && distance < std::min(nearest_prey, BATTLE)) {
			nearest_prey = distance;
			prey = Techno_By_ID(sighting.ID);
		}
		if (sighting.Is_Building()) {
			if (distance <= NEXT_TARGET && !static_cast<BuildingTypeClass const *>(sighting.Type)->IsWall && (squad.IsFlying ? !Is_Tried_In_Vain(sighting, true) : Can_Hit_From_Land(sighting, reach))) {
				structures.push_back(&sighting);
			}
		} else if (sighting.Is_Armed() && !sighting.Type->Is_Flyer() && Frame - sighting.SeenFrame <= 3 * TICKS_PER_SECOND && distance < std::min(nearest, BATTLE)) {
			nearest = distance;
			enemy = sighting.Place;
		}
	}

	// Structures that take no damage for this long are out of reach, whatever the map says.
	constexpr int VAIN_FRAMES = 60 * TICKS_PER_SECOND;
	int const count = static_cast<int>(structures.size());
	int mark = 0;
	for (SightingType const * sighting : structures) {
		mark += sighting->Health;
	}
	// What the enemy repairs again is no progress.
	if (count != squad.ProgressCount || mark < squad.ProgressMark || enemy != Cell(0, 0)) {
		squad.ProgressCount = count;
		squad.ProgressMark = mark;
		squad.ProgressFrame = Frame;
	} else if (count > 0 && Frame - std::max(squad.ProgressFrame, squad.StageFrame) > VAIN_FRAMES) {
		for (SightingType const * sighting : structures) {
			AUTOTEST_LOG("aireason %s cannot reach %s%s at %d,%d, frame %d\n", house.Class->Name(), sighting->Type->Name(), squad.IsFlying ? " by air" : "", sighting->Place.X, sighting->Place.Y, Frame);
			(squad.IsFlying ? OutOfReachByAir : OutOfReach).push_back(sighting->ID);
			(squad.IsFlying ? OutOfReachByAirFrame : OutOfReachFrame) = Frame;
		}
		structures.clear();
	}

	if (structures.empty() && enemy == Cell(0, 0) && prey != NULL && !prey->IsInLimbo) {
		for (FootClass * soldier : members) {
			if (soldier->TarCom == NULL && AdvancedAIRoles::Damage_Rate(*soldier->TClass, *prey->TClass) > 0) {
				Attack(*soldier, *prey);
			}
		}
		return;
	}

	if (structures.empty() && enemy == Cell(0, 0)) {
		// A group that finds nothing looks around for a moment, or it would change its mind each second.
		int const look_frames = (Cells_Between(middle, squad.Target) > CLOSE ? 40 : 6) * TICKS_PER_SECOND;
		if (Frame - squad.StageFrame < look_frames) {
			for (FootClass * soldier : members) {
				Go(*soldier, squad.Target, true);
			}
			return;
		}
		// The place is taken. The attack goes on while enough of it is left.
		int const worth = Worth_Of(members);
		AttackPlanType const & plan = Plan_Of(house, squad.Plan);
		if (static_cast<int>(members.size()) * 2 < squad.Strength) {
			Set_Stage(house, squad, StageType::WITHDRAW, "the target is gone, and half the group", 0);
			return;
		}
		Survey(house, knowledge, middle, squad.IsFlying);
		Cell target(0, 0);
		bool const is_known = Find_Target(house, knowledge, plan, middle, members, squad.IsFlying, target, WishType());
		if (!is_known) {
			target = Place_To_Search(house, knowledge, middle);
		}
		std::vector<Cell> const way = target != Cell(0, 0) ? Routes.Way_To(middle, target, worth) : std::vector<Cell>();
		ForceList enemies = squad.IsFlying ? Enemies_Around(knowledge, target, BATTLE, true) : Expected_Defenders(house, knowledge, target, false, IsTested ? 0 : squad.Doubt);
		Scale(enemies, squad.IsFlying ? 100 : Surprise);
		int const odds = AdvancedAIRoles::Odds(Force_Of(members), enemies);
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
		if (Holds_Dug_In(house, *soldier)) {
			continue;
		}
		// A hero does not run ahead of the others.
		constexpr int COMPANY = 4;
		if (AdvancedAIRoles::Is_Champion(*soldier->TClass) && static_cast<int>(members.size()) > COMPANY && Count_Near(members, soldier->Get_Cell(), CLOSE) <= COMPANY && Cells_Between(soldier->Get_Cell(), middle) > CLOSE) {
			Go(*soldier, middle, false);
			continue;
		}
		TechnoClass const * const current = soldier->TarCom != NULL ? soldier->TarCom->As_TechnoClass() : NULL;
		bool const shoots_back = current != NULL && current->Is_Weapon_Equipped();
		if (enemy != Cell(0, 0)) {
			if (!shoots_back) {
				Go(*soldier, enemy, true);
			}
			continue;
		}
		if (current != NULL && (soldier->CurrentMission == MISSION_ATTACK || soldier->CurrentMission == MISSION_SABOTAGE)) {
			continue;
		}
		SightingType const * choice = NULL;
		int best = INT_MAX;
		for (SightingType const * sighting : structures) {
			int const distance = Cells_Between(sighting->Place, soldier->Get_Cell()) + (sighting->Is_Armed() ? 0 : 8);
			if (distance >= best) {
				continue;
			}
			// The aircraft of an army have the time to look for a structure without friends beside it.
			BuildingClass const * const building = squad.IsFlying ? Building_By_ID(sighting->ID) : NULL;
			if (building == NULL || !AdvancedAIBlasts::Is_Unwise(*soldier, *building)) {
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
/// Keeps the engineers of an attack behind it, and sends each into a factory or refinery the attack has reached once no enemy stands beside it.
/// Where one engineer only damages a structure, as many go as it takes; with too few of them they wait until the attack has damaged it enough.
/// </summary>
void ArmyClass::Lead_Engineers(HouseClass const & house, KnowledgeClass const & knowledge, SquadType const & squad, SoldiersType const & engineers, Cell const & middle)
{
	constexpr int WALK = 14;
	constexpr int BESIDE = 4;

	auto const is_capturing = [](FootClass const & engineer) {
		return((engineer.CurrentMission == MISSION_CAPTURE || engineer.MissionQueue == MISSION_CAPTURE) && engineer.TarCom != NULL);
	};
	std::vector<AbstractClass const *> taken;
	for (FootClass const * engineer : engineers) {
		if (is_capturing(*engineer)) {
			taken.push_back(engineer->TarCom);
		}
	}
	int free = static_cast<int>(engineers.size() - taken.size());
	for (FootClass * engineer : engineers) {
		if (is_capturing(*engineer)) {
			continue;
		}
		int const at_hand = free--;
		BuildingClass * choice = NULL;
		int best = 0;
		for (SightingType const & sighting : knowledge.Sightings()) {
			if (squad.Stage != StageType::ASSAULT || !sighting.IsPlaceKnown || !sighting.Is_Building() || !static_cast<BuildingTypeClass const *>(sighting.Type)->IsCaptureable) {
				continue;
			}
			int const distance = Cells_Between(sighting.Place, engineer->Get_Cell());
			int const value = Kind_Value(AttackPlanType::TargetType::FACTORIES, sighting) + Kind_Value(AttackPlanType::TargetType::ECONOMY, sighting);
			if (distance > WALK || value <= 2 || value * 100 / (distance + 10) <= best) {
				continue;
			}
			bool const is_held = std::any_of(knowledge.Sightings().begin(), knowledge.Sightings().end(), [&](SightingType const & other) {
				return(!other.Is_Building() && other.Is_Armed() && other.IsPlaceKnown && Frame - other.SeenFrame <= 3 * TICKS_PER_SECOND && Cells_Between(other.Place, sighting.Place) <= BESIDE);
			});
			BuildingClass * const building = is_held ? NULL : Building_By_ID(sighting.ID);
			if (building == NULL || building->IsInLimbo || house.Is_Ally(building)) {
				continue;
			}
			int const under_way = static_cast<int>(std::count(taken.begin(), taken.end(), building));
			int const needed = building->Engineers_To_Capture();
			if (under_way < needed && needed - under_way <= at_hand) {
				choice = building;
				best = value * 100 / (distance + 10);
			}
		}
		if (choice == NULL) {
			if (Cells_Between(engineer->Get_Cell(), middle) > CLOSE) {
				Go(*engineer, middle, false);
			}
		} else if (OrdersLeft > 0) {
			OrdersLeft--;
			taken.push_back(choice);
			engineer->Clear_Navigation_List();
			engineer->Assign_Mission(MISSION_CAPTURE);
			engineer->Assign_Target(choice);
			engineer->Assign_Destination(choice);
			AUTOTEST_LOG("aireason %s sends an engineer into %s at %d,%d, frame %d\n", house.Class->Name(), choice->Class->Name(), choice->Get_Cell().X, choice->Get_Cell().Y, Frame);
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
			int const fitness = !May_Attack(*soldier) || AdvancedAIRoles::Is_Champion(*soldier->TClass) ? 0 : static_cast<int>(soldier->TClass->MaxSpeed) * 10000 / (soldier->TClass->Raw_Cost() + 300);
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
		if (!Takes_Orders(house, *craft) || craft->IsALoaner || craft->SpawnOwner != NULL || craft->Team != NULL || !AdvancedAIRoles::Is_Fighter(*craft->TClass)) {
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
		long long const value = kind * static_cast<long long>(sighting.Type->Raw_Cost()) * 1000 / std::max(1, sighting.Type->MaxStrength) * 1000 / std::max(1, worth + guards * 3);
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
	AUTOTEST_LOG("aireason %s sends %d aircraft against %s at %d,%d, frame %d\n", house.Class->Name(), (int)ready.size(), choice->Type->Name(), choice->Place.X, choice->Place.Y, Frame);
	for (AircraftClass * craft : ready) {
		// As with ships, a target that is gone is looked for where it was.
		if (target != NULL && !target->IsInLimbo) {
			Attack(*craft, *target);
		} else {
			Go(*craft, choice->Place, true);
		}
	}
}


int ArmyClass::Worth(HouseClass const & house) const
{
	return(Own_Army_Worth(house));
}


void ArmyClass::Take_Structures(HouseClass const & house, KnowledgeClass const & knowledge)
{
	if (IsInCommand) {
		Neutral.Take(house, knowledge, Engineers_Of(house, NULL));
	}
}


// Whether a chronosphere takes it along and leaves it alive.
static bool Goes_By_Sphere(TechnoClass const & techno)
{
	return(techno.RTTI == RTTI_UNIT && !techno.TClass->Is_Flyer() && !techno.TClass->IsOrganic && techno.TClass->IsChronoshiftAllowed && techno.TClass->IsWarpable && !techno.Is_Iron_Curtained());
}


bool ArmyClass::Shift_To_Battle(HouseClass const & house, Cell & from, Cell & to)
{
	constexpr int FAR_OFF = 30;				// Nearer battles are reached soon enough.
	constexpr int LEAST = 2500;			// Credits.
	constexpr std::size_t MOST = 9;

	SquadType * battle = NULL;
	Cell middle(0, 0);
	for (SquadType & squad : Squads) {
		Cell const place = Middle_Of(Soldiers_Of(house, squad.Members));
		if (!squad.IsFlying && squad.Stage != StageType::WITHDRAW && !squad.Members.empty() && Cells_Between(place, Rally) >= FAR_OFF) {
			battle = &squad;
			middle = place;
			break;
		}
	}
	if (battle == NULL) {
		return(false);
	}

	// They close up side by side on the way of the attack, so that they are ready for its battle.
	SoldiersType group = Reserve(house);
	std::erase_if(group, [](FootClass const * soldier) { return(!Goes_By_Sphere(*soldier)); });
	std::sort(group.begin(), group.end(), [](FootClass const * left, FootClass const * right) {
		return(left->TClass->Raw_Cost() != right->TClass->Raw_Cost() ? left->TClass->Raw_Cost() > right->TClass->Raw_Cost() : left->ID < right->ID);
	});
	group.resize(std::min(group.size(), MOST));
	if (Worth_Of(group) < LEAST) {
		return(false);
	}
	if (SphereGroup.empty() || Frame - SphereFrame >= SPHERE_WAIT) {
		Cell const corner = Map.Nearby_Location(Fallback_Place(house), SPEED_TRACK, Map.Get_Cell_Zone(Rally, MZONE_NORMAL, false), MZONE_NORMAL, false, Point2D(3, 3));
		if (corner == Cell(0, 0)) {
			return(false);
		}
		SpherePlace = Cell(corner.X + 1, corner.Y + 1);
	}
	SphereGroup = IDs_Of(group);
	SphereFrame = Frame;
	if (battle->Stage != StageType::ASSAULT && battle->Stage != StageType::BOMBARD) {
		return(false);
	}
	auto const is_there = [&](TechnoClass const & techno) { return(std::abs(techno.Get_Cell().X - SpherePlace.X) <= 1 && std::abs(techno.Get_Cell().Y - SpherePlace.Y) <= 1); };
	std::erase_if(group, [&](FootClass const * soldier) { return(!is_there(*soldier)); });
	if (Worth_Of(group) < LEAST || group.size() * 3 < SphereGroup.size() * 2) {
		return(false);
	}
	int const zone = Map.Get_Cell_Zone(middle, MZONE_NORMAL, Map[middle].Is_Bridge_Here());
	Cell const corner = Map.Nearby_Location(middle, SPEED_TRACK, zone, MZONE_NORMAL, false, Point2D(3, 3));
	from = SpherePlace;
	to = Cell(corner.X + 1, corner.Y + 1);
	if (corner == Cell(0, 0) || Cells_Between(to, middle) > BATTLE) {
		return(false);
	}
	AUTOTEST_LOG("aireason %s chronoshifts %d vehicles worth %d from %d,%d to the battle at %d,%d, frame %d\n", house.Class->Name(), (int)group.size(), Worth_Of(group), from.X, from.Y, to.X, to.Y, Frame);
	for (FootClass const * soldier : group) {
		battle->Members.insert(std::lower_bound(battle->Members.begin(), battle->Members.end(), static_cast<int>(soldier->ID)), soldier->ID);
		battle->Strength++;
	}
	SphereGroup.clear();
	return(true);
}
