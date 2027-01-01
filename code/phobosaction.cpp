/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
// Parts adapted from Phobos (https://github.com/Phobos-developers/Phobos), GPL-3.0-only.

// The trigger actions that Phobos adds.

#include "always.h"

#include "phobosaction.h"

#include "_map.h"
#include "building.h"
#include "builtype.h"
#include "ccrand.h"
#include "cell.h"
#include "crate.h"
#include "globals.h"
#include "house.h"
#include "houstype.h"
#include "mapnumbers.h"
#include "mapvariables.h"
#include "phobosbanner.h"
#include "rules.h"
#include "scenario.h"
#include "session.h"
#include "super.h"
#include "taction.h"
#include "techno.h"
#include "trigger.h"
#include "unit.h"

#include <algorithm>
#include <climits>
#include <cstdio>
#include <cstring>
#include <iterator>
#include <vector>


namespace {

// The fields of an action, by the names the Phobos documentation gives them.
struct PhobosParams
{
	int Value;
	int Param3;
	int Param4;
	int Param5;
	int Param6;
	char const * Text;
	WAYPOINT Waypoint;
	HouseClass * House;
	TriggerClass * Trigger;
};


/// <summary>
/// Works on the variable that Value names, with the operation of Param3 and the given number.
/// </summary>
void Change_Variable(PhobosParams const & params, bool is_global, int operand)
{
	int value = 0;
	if (MapVariables::Is_Operation(params.Param3) && Scen->Fetch_Variable(is_global, params.Value, value)) {
		Scen->Set_Variable(is_global, params.Value, MapVariables::Operate(params.Param3, value, operand));
	}
}


void Edit_Variable(PhobosParams const & params)
{
	Change_Variable(params, params.Param5 != 0, params.Param4);
}


/// <summary>
/// Draws a whole number from low to high, both included. Random_Pick never ends when the two lie further apart than an int can
/// hold, which a map may ask for.
/// </summary>
int Random_Number(int low, int high)
{
	unsigned int const span = (unsigned int)high - (unsigned int)low;
	if (span < INT_MAX) {
		return(Random_Pick(low, high));
	}
	unsigned int const drawn = (unsigned int)Scen->RandomNumber();
	return((int)((unsigned int)low + (span == UINT_MAX ? drawn : drawn % (span + 1))));
}


void Generate_Random_Number(PhobosParams const & params)
{
	bool const is_global = params.Param5 != 0;
	int value = 0;
	if (Scen->Fetch_Variable(is_global, params.Value, value)) {
		auto const [low, high] = std::minmax(params.Param3, params.Param4);
		Scen->Set_Variable(is_global, params.Value, Random_Number(low, high));
	}
}


void Print_Variable(PhobosParams const & params)
{
	int value = 0;
	if (Scen->Fetch_Variable(params.Param3 != 0, params.Value, value)) {
		char text[16];
		std::snprintf(text, sizeof(text), "%d", value);
		Show_Trigger_Text(text);
	}
}


void Binary_Operation(PhobosParams const & params)
{
	int operand = 0;
	if (Scen->Fetch_Variable(params.Param6 != 0, params.Param4, operand)) {
		Change_Variable(params, params.Param5 != 0, operand);
	}
}


/// <summary>
/// Picks at random one of the houses that still play, from all but the neutral ones or from the human players only.
/// </summary>
/// <returns>HouseClass *; The house, or NULL when there is none.</returns>
HouseClass * Pick_Random_House(bool humans_only)
{
	std::vector<HouseClass *> candidates;
	for (int index = 0; index < Houses.Count(); index++) {
		HouseClass * house = Houses[index];
		bool const is_wanted = humans_only ? house->Is_Human_Player() : !house->Class->IsMultiplayPassive;
		if (is_wanted && !house->IsDefeated && !house->IsObserver) {
			candidates.push_back(house);
		}
	}
	return(candidates.empty() ? NULL : candidates[Random_Pick(0, (int)candidates.size() - 1)]);
}


HouseClass * First_Neutral_House(void)
{
	for (int index = 0; index < Houses.Count(); index++) {
		if (Houses[index]->Class->IsMultiplayPassive) {
			return(Houses[index]);
		}
	}
	return(NULL);
}


/// <summary>
/// The house that fires the super weapon of the action: -1 for a random one that is not neutral, -2 for the first
/// neutral one, -3 for a random human player, or the number of a house.
/// </summary>
HouseClass * Firing_House(int number)
{
	switch (number) {
		case -1: return(Pick_Random_House(false));
		case -2: return(First_Neutral_House());
		case -3: return(Pick_Random_House(true));
		default: return(House_From_HousesType((HousesType)number));
	}
}


/// <summary>
/// Fires the super weapon of Param3 for the house of Param4, whether or not the house has it. The charge of the
/// weapon stays as it is.
/// </summary>
void Fire_Super_Weapon(PhobosParams const & params, Cell const & cell)
{
	HouseClass * house = Firing_House(params.Param4);
	if (house != NULL && params.Param3 >= 0 && params.Param3 < house->SuperWeapon.Count()) {
		house->SuperWeapon[params.Param3]->Launch_And_Keep_Charge(cell);
	}
}


/// <summary>
/// Fires at the cell of Param5 and Param6. A negative coordinate is drawn at random until the cell is in the part of the
/// map that is played on.
/// </summary>
void Super_Weapon_At_Location(PhobosParams const & params)
{
	constexpr int MAX_DRAWS = 1000;		// A coordinate that fits no cell of the map would otherwise be drawn forever.

	int const draws = (params.Param5 < 0 || params.Param6 < 0) ? MAX_DRAWS : 1;
	int const last = Map.MapRect.Width + Map.MapRect.Height;
	for (int draw = 0; draw < draws; draw++) {
		int const x = params.Param5 < 0 ? Random_Pick(0, last) : params.Param5;
		int const y = params.Param6 < 0 ? Random_Pick(0, last) : params.Param6;
		Cell const cell(x, y);
		if (Map.In_Local_Radar(cell, false)) {
			Fire_Super_Weapon(params, cell);
			return;
		}
	}
}


void Super_Weapon_At_Waypoint(PhobosParams const & params)
{
	if (Scen->Is_Valid_Waypoint(params.Param5)) {
		Fire_Super_Weapon(params, Scen->Get_Waypoint_Cell(params.Param5));
	}
}


/// <summary>
/// Does something for every living object whose tag carries the trigger that runs the action.
/// </summary>
template<class T, class F>
void For_Each_Tagged(DynamicVectorClass<T *> const & objects, TriggerClass * trigger, F action)
{
	for (int index = 0; index < objects.Count(); index++) {
		if (objects[index]->Is_Tagged_By(trigger)) {
			action(*objects[index]);
		}
	}
}


void Toggle_MCV_Redeploy(PhobosParams const & params)
{
	Scen->MCVRedeployOverride = params.Param3 != 0;
}


/// <summary>
/// Turns the buildings of the house of Param3 back into their vehicles, which drive to the waypoint: those of the type
/// named by the text, or all with <All>. A construction yard that may not move stays.
/// </summary>
void Undeploy_To_Waypoint(PhobosParams const & params)
{
	HouseClass const * house = params.Param3 >= 0 ? House_From_HousesType((HousesType)params.Param3) : NULL;
	if (house == NULL || !Scen->Is_Valid_Waypoint(params.Waypoint)) {
		return;
	}
	CellClass * destination = Scen->Get_Waypoint_CellClass(params.Waypoint);
	bool const is_all = std::strcmp(params.Text, "<All>") == 0;

	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass * building = Buildings[index];
		if (building->House != house || !building->IsActive || building->IsInLimbo || building->IsLimboDelivered || building->Strength <= 0
			|| building->CurrentMission == MISSION_DECONSTRUCTION || building->Class->UndeploysInto == NULL
			|| (!is_all && stricmp(building->Class->Name(), params.Text) != 0)) {
			continue;
		}
		AbstractClass * const previous = building->ArchiveTarget;
		building->Assign_Archive_Target(destination);
		if (building->Packs_Up_On_Sale()) {
			building->Sell_Back(1);
		} else {
			building->Assign_Archive_Target(previous);
		}
	}
}


/// <summary>
/// Has the vehicle with the index of Param3 follow every vehicle that carries the trigger. Only one of them can have it, so
/// it ends behind the last.
/// </summary>
void Set_Follower(PhobosParams const & params)
{
	if (params.Param3 >= 0 && params.Param3 < Units.Count()) {
		UnitClass * follower = Units[params.Param3];
		For_Each_Tagged(Units, params.Trigger, [follower](UnitClass & unit) { unit.Set_Follower(follower); });
	}
}


void Set_Mission_Timer_Look(PhobosParams const & params)
{
	using LookType = ScenarioClass::MissionTimerLookType;
	LookType & look = Scen->MissionTimerLook;
	look.Base = params.Param4;
	if (params.Param3 >= 0 && params.Param3 < LookType::FORM_COUNT) {
		look.Form = (LookType::FormType)params.Param3;
	}
	if (params.Param5 == 0 || params.Param5 == 1) {
		look.IsReversed = params.Param5 == 1;
	}
}


/// <summary>
/// Has every object that carries the trigger leave the crate of Param3 behind when it is destroyed, or none, whatever DropCrate says.
/// </summary>
void Configure_Drop_Crate(PhobosParams const & params)
{
	int const crate = params.Value == -1 ? TechnoClass::DEATH_CRATE_OF_TYPE
		: params.Value == 1 && params.Param3 >= CRATE_FIRST && params.Param3 < CRATE_COUNT ? params.Param3 : TechnoClass::DEATH_CRATE_NONE;
	For_Each_Tagged(Technos, params.Trigger, [crate](TechnoClass & techno) { techno.DeathCrate = crate; });
}


/// <summary>
/// Changes the anger of the trigger's house at the house of Value, or at every house when it is -1.
/// </summary>
/// <param name="change">Gives the new anger for the present one.</param>
template<class F>
void Change_Anger(PhobosParams const & params, F change)
{
	if (params.House == NULL || params.Value < -1) {
		return;
	}
	HouseClass const * target = params.Value == -1 ? NULL : House_From_HousesType((HousesType)params.Value);
	if (target == NULL && params.Value != -1) {
		return;
	}
	for (int index = 0; index < params.House->AngerNodes.Count(); index++) {
		auto & node = params.House->AngerNodes[index];
		if (target == NULL || node.House == target) {
			node.Level = change(*node.House, node.Level);
		}
	}
	params.House->Pick_Enemy_By_Anger();
}


void Edit_Anger(PhobosParams const & params)
{
	Change_Anger(params, [&params](HouseClass const & target, int level) {
		return(params.House->Is_Ally(&target) ? level : MapVariables::Operate(params.Param3, level, params.Param4));
	});
}


void Clear_Anger(PhobosParams const & params)
{
	Change_Anger(params, [](HouseClass const &, int) { return(0); });
}


/// <summary>
/// Gives the trigger's house the enemy of Param3 for good; -1 leaves the choice to its anger again, and with -2 it has none.
/// </summary>
void Set_Force_Enemy(PhobosParams const & params)
{
	if (params.House == NULL) {
		return;
	}
	if (params.Param3 == HouseClass::NO_FORCED_ENEMY || params.Param3 == HouseClass::NEVER_AN_ENEMY) {
		params.House->Force_Enemy(params.Param3);
	} else if (params.Param3 >= 0) {
		HouseClass const * enemy = House_From_HousesType((HousesType)params.Param3);
		if (enemy != NULL && !params.House->Is_Ally(enemy)) {
			params.House->Force_Enemy(enemy->HeapID);
		}
	}
}


void Set_Radar_Mode(PhobosParams const & params)
{
	if (params.House != NULL && params.House->Is_Human_Player()) {
		bool const is_known = params.Param3 >= HouseClass::RADAR_FREE && params.Param3 <= HouseClass::RADAR_NEVER;
		params.House->RadarMode = is_known ? (HouseClass::RadarModeType)params.Param3 : HouseClass::RADAR_NORMAL;
		params.House->RecalcRadar = true;
	}
}


void Set_Team_Delay(PhobosParams const & params)
{
	if (params.House != NULL) {
		params.House->Set_Frames_Between_Teams(params.Param3);
	}
}


void Set_Next_Scenario(PhobosParams const & params)
{
	if (Session.Type == GAME_NORMAL && params.Text[0] != '\0' && std::strcmp(params.Text, "0") != 0) {
		std::snprintf(Scen->NextScenarioName, sizeof(Scen->NextScenarioName), "%s", params.Text);
		std::snprintf(Scen->AltNextScenarioName, sizeof(Scen->AltNextScenarioName), "%s", params.Text);
	}
}


void Create_Banner(PhobosParams const & params, bool is_global)
{
	Show_Banner(params.Param3, params.Text, params.Param4, params.Param5, params.Param6, is_global);
}


struct HandlerType
{
	int Number;
	void (* Run)(PhobosParams const & params);
};

// Save Game (500) is read as the engine's own Create Autosave.
constexpr HandlerType Handlers[] = {
	{501, Edit_Variable},
	{502, Generate_Random_Number},
	{503, Print_Variable},
	{504, Binary_Operation},
	{505, Super_Weapon_At_Location},
	{506, Super_Weapon_At_Waypoint},
	{510, Toggle_MCV_Redeploy},
	{511, Undeploy_To_Waypoint},
	{512, Set_Follower},
	{513, Set_Mission_Timer_Look},
	{600, Configure_Drop_Crate},
	{606, Edit_Anger},
	{607, Clear_Anger},
	{608, Set_Force_Enemy},
	{609, Set_Radar_Mode},
	{610, Set_Team_Delay},
	{611, Set_Next_Scenario},
	{800, [](PhobosParams const & params) {Create_Banner(params, false);}},
	{801, [](PhobosParams const & params) {Create_Banner(params, true);}},
	{802, [](PhobosParams const & params) {Remove_Banner(params.Value);}},
};


constexpr bool Is_Handled(int number)
{
	return(std::any_of(std::begin(Handlers), std::end(Handlers), [number](HandlerType const & handler) { return(handler.Number == number); }));
}


// Every number that the shared list calls running has a function here, and the other way round.
constexpr bool Matches_Shared_List(void)
{
	for (MapNumbers::RangeType const & range : MapNumbers::PhobosActions) {
		if (range.First != 500 && Is_Handled(range.First) != (range.Support != MapNumbers::MISSING)) {
			return(false);
		}
	}
	return(true);
}
static_assert(Matches_Shared_List());

}


void Run_Phobos_Action(TActionClass const & action, HouseClass * house, TriggerClass * trigger)
{
	auto const found = std::find_if(std::begin(Handlers), std::end(Handlers),
		[&action](HandlerType const & handler) { return(handler.Number == (int)action.Action); });
	if (found == std::end(Handlers)) {
		return;
	}
	PhobosParams const params = {action.Data.Value, action.TriggerRect.X, action.TriggerRect.Y, action.TriggerRect.Width,
		action.TriggerRect.Height, action.Text, action.EffectLocation, house, trigger};
	found->Run(params);
}
