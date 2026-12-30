/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Parts adapted from Phobos (https://github.com/Phobos-developers/Phobos), GPL-3.0-only.

// The team script lines that Phobos adds.

#include "always.h"

#include "phobosscript.h"

#include "_rules.h"
#include "aircraft.h"
#include "airctype.h"
#include "aitrig.h"
#include "ccrand.h"
#include "globals.h"
#include "house.h"
#include "mapnumbers.h"
#include "mapvariables.h"
#include "phobosteamtarget.h"
#include "rules.h"
#include "scenario.h"
#include "script.h"
#include "team.h"
#include "techtype.h"
#include "tmission.h"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <string>
#include <vector>


namespace {

struct ScriptLineType
{
	int Number;		// The line's number, counted from the first of the numbers its handler serves.
	int Argument;
	bool IsNext;
};


/// <summary>
/// Works on a variable. Twelve operations follow each other for a local and then a global variable, first with a number,
/// then with a local and at last with a global variable. The low half of the argument is the variable, the high half the
/// number or the second variable.
/// </summary>
void Edit_Variable(TeamClass & team, ScriptLineType const & line)
{
	enum SourceType {SOURCE_NUMBER, SOURCE_LOCAL, SOURCE_GLOBAL};

	int const operation = line.Number % MapVariables::OPERATION_COUNT;
	int const row = line.Number / MapVariables::OPERATION_COUNT;
	bool const is_global = row % 2 != 0;
	SourceType const source = (SourceType)(row / 2);
	int const index = line.Argument & 0xFFFF;
	int operand = (int)((unsigned)line.Argument >> 16);

	int value = 0;
	if (Scen->Fetch_Variable(is_global, index, value)
		&& (source == SOURCE_NUMBER || Scen->Fetch_Variable(source == SOURCE_GLOBAL, operand, operand))) {
		Scen->Set_Variable(is_global, index, MapVariables::Operate(operation, value, operand));
	}
	team.IsNextMission = true;
}


template<class F>
void For_Each_Member(TeamClass const & team, F action)
{
	for (FootClass * member = team.Member; member != NULL; member = member->Member) {
		action(*member);
	}
}


void Guard_Area_For_A_Time(TeamClass & team, ScriptLineType const & line)
{
	if (line.IsNext) {
		For_Each_Member(team, [](FootClass & member) { Phobos_Order(member, MISSION_GUARD_AREA); });
		team.TimeOut = TICKS_PER_SECOND * line.Argument;
	}
	team.IsNextMission = team.TimeOut == 0;
}


/// <summary>
/// Is the member still short of ammunition that it can refill? An aircraft that has to land for it is sent home.
/// </summary>
bool Awaits_Ammo(FootClass & member)
{
	TechnoTypeClass const & type = *member.TClass;
	if (member.IsInLimbo || member.Strength <= 0 || type.MaxAmmo <= 0 || member.Ammo >= type.MaxAmmo) {
		return(false);
	}
	if (member.RTTI == RTTI_AIRCRAFT) {
		if (!static_cast<AircraftTypeClass const &>(type).IsAirportBound) {
			return(false);
		}
		member.Assign_Target(NULL);
		if (member.In_Air() && member.CurrentMission != MISSION_ENTER) {
			Phobos_Order(member, MISSION_ENTER);
		}
		return(true);
	}
	return(type.ReloadDelay != 0);
}


void Wait_For_Ammo(TeamClass & team, ScriptLineType const &)
{
	FootClass * member = team.Member;
	while (member != NULL && !Awaits_Ammo(*member)) {
		member = member->Member;
	}
	team.IsNextMission = member == NULL;
}


/// <summary>
/// Gathers the team around its leader, which stays where it is, for the seconds of the argument, or with 0 until all are
/// there.
/// </summary>
void Gather_Around_Leader(TeamClass & team, ScriptLineType const & line)
{
	if (line.IsNext) {
		team.TimeOut = TICKS_PER_SECOND * line.Argument;
	}
	FootClass * leader = Phobos_Team_Leader(team);
	if (leader == NULL || line.Argument < 0 || (line.Argument > 0 && team.TimeOut == 0)) {
		team.Phobos.TargetDistance = 0;
		team.IsNextMission = true;
		return;
	}

	if (leader->Locomotion != NULL && leader->Locomotion->Is_Moving_Now()) {
		leader->Assign_Destination(NULL, false);
	}
	leader->Assign_Mission(MISSION_GUARD);

	int const near_enough = Phobos_Near_Distance(team);
	bool is_together = true;
	For_Each_Member(team, [&](FootClass & member) {
		if (&member == leader || !Phobos_Is_Available(&member)) {
			return;
		}
		if (member.RTTI == RTTI_AIRCRAFT && member.TClass->MaxAmmo > 0 && member.Ammo <= 0
			&& static_cast<AircraftTypeClass const *>(member.TClass)->IsAirportBound) {
			member.Enter_Idle_Mode(false, true);
			return;
		}
		if (member.Distance(leader->Center_Coord()) > near_enough) {
			is_together = false;
			if (member.NavCom != leader) {
				member.Assign_Destination(leader, false);
				member.Assign_Mission(MISSION_MOVE);
			}
		} else if (member.CurrentMission != MISSION_GUARD_AREA && member.CurrentMission != MISSION_ATTACK) {
			Phobos_Order(member, MISSION_GUARD_AREA);
		}
	});
	if (line.Argument == 0 && is_together) {
		team.Phobos.TargetDistance = 0;
		team.IsNextMission = true;
	}
}


/// <summary>
/// Loads the members into those that carry passengers, one at a time, each where it fits.
/// </summary>
void Load_Into_Transports(TeamClass & team, ScriptLineType const &)
{
	for (FootClass * transport = team.Member; transport != NULL; transport = transport->Member) {
		TechnoTypeClass const & type = *transport->TClass;
		int const room = type.Max_Passengers() - transport->Cargo.Total_Size();
		if (type.Max_Passengers() <= 0 || transport->Cargo.How_Many() >= type.Max_Passengers() || room <= 0) {
			continue;
		}
		for (FootClass * member = team.Member; member != NULL; member = member->Member) {
			int const size = member->TClass->Size;
			if (member == transport || member->RTTI == RTTI_AIRCRAFT || member->TClass->IsConsideredAircraft || member->IsInLimbo
				|| member->Strength <= 0 || size <= 0 || size > type.SizeLimit || size > room) {
				continue;
			}
			if (transport->In_Air()) {
				return;
			}
			if (member->CurrentMission != MISSION_ENTER) {
				member->Assign_Mission(MISSION_ENTER);
				member->Assign_Target(NULL);
				member->Assign_Destination(transport, true);
				return;
			}
		}
	}

	bool is_loading = false;
	For_Each_Member(team, [&is_loading](FootClass & member) { is_loading |= !member.IsInLimbo && member.CurrentMission == MISSION_ENTER; });
	team.IsNextMission = !is_loading;
}


void Chronoshift_To_Enemy_Base(TeamClass & team, ScriptLineType const & line)
{
	team.Chronoshift_To_Enemy_Base(line.Argument);
}


void Set_Wait_Tries(TeamClass & team, ScriptLineType const & line)
{
	team.Phobos.WaitTries = line.Argument > 0 ? line.Argument : PhobosTeamState::ENDLESS_TRIES;
	team.IsNextMission = true;
}


void Set_Target_Distance(TeamClass & team, ScriptLineType const & line)
{
	team.Phobos.TargetDistance = std::max(line.Argument, 0);
	team.IsNextMission = true;
}


void Set_Move_End(TeamClass & team, ScriptLineType const & line)
{
	if (line.Argument >= 0 && line.Argument < PhobosTeamState::MOVE_END_COUNT) {
		team.Phobos.MoveEnd = line.Argument;
	}
	team.IsNextMission = true;
}


void Set_Weight_Reward(TeamClass & team, ScriptLineType const & line)
{
	if (line.Argument > 0) {
		team.Phobos.WeightReward = line.Argument;
	}
	team.IsNextMission = true;
}


void Raise_Trigger_Weight(TeamClass & team, ScriptLineType const & line)
{
	AITriggerTypeClass::Change_Weight_Of_Team(team.Class, line.Argument > 0 ? line.Argument : std::fabs(Rule->AITriggerSuccessWeightDelta));
	team.IsNextMission = true;
}


void Lower_Trigger_Weight(TeamClass & team, ScriptLineType const & line)
{
	AITriggerTypeClass::Change_Weight_Of_Team(team.Class, line.Argument > 0 ? -line.Argument : Rule->AITriggerFailureWeightDelta);
	team.IsNextMission = true;
}


void Forget_Success(TeamClass & team, ScriptLineType const &)
{
	team.Succeeded = false;
	team.IsNextMission = true;
}


/// <summary>
/// Has the Phobos attack and move lines of every team of the house look at its main enemy only (1), at any enemy (0), at
/// one or the other by chance (2), or as each team type says (any other argument).
/// </summary>
void Force_Enemy_Only(TeamClass & team, ScriptLineType const & line)
{
	int const mode = line.Argument == 2 ? Random_Pick(0, 1) : line.Argument;
	team.House->EnemyOnlyMode = mode == 0 || mode == 1 ? mode : -1;
	team.IsNextMission = true;
}


/// <summary>
/// Starts the timed jumps, which end the line the team is on each time the seconds of the argument have passed, and then
/// start it again (the first number) or once start the next line (the second number).
/// </summary>
void Start_Timed_Jump(TeamClass & team, ScriptLineType const & line)
{
	team.Phobos.JumpDelay = TICKS_PER_SECOND * std::max(line.Argument, 0);
	team.Phobos.IsJumpToSameLine = line.Number == 0;
	team.Phobos.JumpTimer = team.Phobos.JumpDelay;
	team.IsNextMission = true;
}


void Stop_Timed_Jump(TeamClass & team, ScriptLineType const &)
{
	team.Phobos.JumpDelay = 0;
	team.IsNextMission = true;
}


void Skip_Next_Line_By_Chance(TeamClass & team, ScriptLineType const & line)
{
	if (Random_Pick(1, 100) <= line.Argument) {
		team.Script->Set_Line(team.Script->Get_Line() + 1);
	}
	team.IsNextMission = true;
}


/// <summary>
/// Goes on with a script picked by chance from the list of [AIScriptsList] that the argument names.
/// </summary>
void Pick_Random_Script(TeamClass & team, ScriptLineType const & line)
{
	std::vector<ScriptTypeClass *> scripts;
	if (line.Argument >= 0 && line.Argument < (int)Rule->AIScriptLists.size()) {
		for (std::string const & name : Rule->AIScriptLists[line.Argument]) {
			ScriptTypeClass * script = ScriptTypeClass::From_Name(name.c_str());
			if (script != NULL) {
				scripts.push_back(script);
			}
		}
	}
	if (!scripts.empty()) {
		ScriptTypeClass * const script = scripts[Random_Pick(0, (int)scripts.size() - 1)];
		if (script->MissionCount > 0) {
			team.Phobos.PlacesLeft.push_back({team.Script->Get_Type()->HeapID, team.Script->Get_Line()});
			team.Change_Script(script, -1);
		}
	}
	team.IsNextMission = true;
}


void Return_To_Previous_Script(TeamClass & team, ScriptLineType const &)
{
	std::vector<PhobosTeamState::PlaceType> & places = team.Phobos.PlacesLeft;
	if (!places.empty()) {
		team.Change_Script(ScriptTypes[places.back().Script], places.back().Line);
		places.pop_back();
	}
	team.IsNextMission = true;
}


void Attack_Target(TeamClass & team, ScriptLineType const & line)
{
	Run_Phobos_Attack_Line(team, line.Number, line.Argument, line.IsNext);
}


void Move_To_Target(TeamClass & team, ScriptLineType const & line)
{
	Run_Phobos_Move_Line(team, line.Number, line.Argument);
}


struct HandlerType
{
	int First;
	int Last;
	void (* Run)(TeamClass & team, ScriptLineType const & line);
};

constexpr HandlerType Handlers[] = {
	{10000, 10017, Attack_Target},
	{10050, 10061, Move_To_Target},
	{10100, 10100, Guard_Area_For_A_Time},
	{10101, 10101, Wait_For_Ammo},
	{10102, 10102, Gather_Around_Leader},
	{10103, 10103, Load_Into_Transports},
	{10104, 10104, Chronoshift_To_Enemy_Base},
	{12000, 12000, Set_Wait_Tries},
	{12001, 12001, Set_Target_Distance},
	{12002, 12002, Set_Move_End},
	{14000, 14000, Set_Weight_Reward},
	{14001, 14001, Raise_Trigger_Weight},
	{14002, 14002, Lower_Trigger_Weight},
	{14003, 14003, Forget_Success},
	{14004, 14004, Force_Enemy_Only},
	{16000, 16001, Start_Timed_Jump},
	{16002, 16002, Stop_Timed_Jump},
	{16003, 16003, Skip_Next_Line_By_Chance},
	{16004, 16004, Pick_Random_Script},
	{16005, 16005, Return_To_Previous_Script},
	{18000, 18071, Edit_Variable},
};


// Every number that the shared list calls running has a function here, and the other way round.
constexpr bool Matches_Shared_List(void)
{
	for (MapNumbers::RangeType const & range : MapNumbers::PhobosScriptLines) {
		for (int number = range.First; number <= range.Last; number++) {
			bool const is_handled = std::any_of(std::begin(Handlers), std::end(Handlers),
				[number](HandlerType const & handler) { return(number >= handler.First && number <= handler.Last); });
			if (is_handled != (range.Support != MapNumbers::MISSING)) {
				return(false);
			}
		}
	}
	return(true);
}
static_assert(Matches_Shared_List());

}


bool Run_Phobos_Script_Line(TeamClass & team, TeamMissionClass const & mission, bool is_next)
{
	int const number = mission.Mission;
	for (HandlerType const & handler : Handlers) {
		if (number >= handler.First && number <= handler.Last) {
			handler.Run(team, ScriptLineType{number - handler.First, mission.Data.Value, is_next});
			return(true);
		}
	}
	return(false);
}


bool Run_Phobos_Timed_Jump(TeamClass & team)
{
	PhobosTeamState & state = team.Phobos;
	if (state.JumpDelay <= 0 || state.JumpTimer != 0) {
		return(false);
	}
	if (state.IsJumpToSameLine) {
		team.Script->Set_Line(team.Script->Get_Line() - 1);
		team.Target = NULL;
		team.MissionTarget = NULL;
		state.JumpTimer = state.JumpDelay;
	} else {
		state.JumpDelay = 0;
	}
	For_Each_Member(team, [](FootClass & member) {
		if (member.IsActive && member.Strength > 0 && !member.IsInLimbo && member.IsLocked) {
			member.Assign_Target(NULL);
			member.Assign_Destination(NULL, false);
			Phobos_Order(member, MISSION_GUARD);
		}
	});
	team.IsNextMission = true;
	return(true);
}
