/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "planning.h"

#include "_map.h"
#include "_rules.h"
#include "_tactica.h"
#include "aircraft.h"
#include "airctype.h"
#include "building.h"
#include "cell.h"
#include "csf.h"
#include "dbgprint.h"
#include "dialog.hh"
#include "event.h"
#include "foot.h"
#include "ftimer.h"
#include "globals.h"
#include "house.h"
#include "playerdisplay.h"
#include "rules.h"
#include "session.h"
#include "tactical.h"
#include "voc.h"

#include <string>


namespace {
	// The frame of the last refusal cue. Refusals of every kind share it, as gamemd's DAT_00ac4c08 does.
	int Last_Planning_Refusal_Frame = -1;

	// The message the frame shows after its events, set by Planning_Frame_Cue.
	char const * Pending_Frame_Cue = NULL;

	bool Recording_Planned_Orders = false;
}


/// <summary>
/// Shows a planning-mode message to the local player from its string table label.
/// </summary>
/// <param name="label">The CSF label of the message, such as PLANNING_MSG_INTRO_KEY.</param>
/// <remarks>The message stays up for 0x1e0 ticks, the duration gamemd gives each planning message.</remarks>
void Planning_Message(char const * label)
{
	if (PlayerPtr == NULL) {
		return;
	}
	std::string const text = Fetch_String_UTF8(label);
	DebugString("Planning message %s: %s\n", label, text.c_str());
	Session.Messages.Add_Message(NULL, 0, text.c_str(), House_Display_Scheme(PlayerPtr),
		TextPrintType(TPF_6PT_GRAD|TPF_USE_GRAD_PAL|TPF_FULLSHADOW), 0x1E0);
}


/// <summary>
/// Refuses a planning action for the local player: the scold sound and the message.
/// </summary>
/// <param name="label">The CSF label of the message to show.</param>
/// <remarks>Only the first refusal of a frame is shown or heard. A later one in the same frame does nothing.</remarks>
void Planning_Refusal(char const * label)
{
	if (PlayerPtr == NULL || Last_Planning_Refusal_Frame == ::Frame) {
		return;
	}
	Last_Planning_Refusal_Frame = ::Frame;
	Sound_Effect(Rule->ScoldSound);
	Planning_Message(label);
}


/// <summary>
/// Gives the planning message for an object that cannot take a plan.
/// </summary>
/// <param name="object">The object to check.</param>
/// <returns>The label for aircraft, buildings and other kinds, or NULL when the object can take a plan.</returns>
char const * Planning_Unplannable_Label(ObjectClass const * object)
{
	if (object == NULL || !object->IsActive) {
		return(PLANNING_MSG_NO_UNKNOWNS);
	}
	if (object->RTTI == RTTI_AIRCRAFT) {
		AircraftClass const * aircraft = static_cast<AircraftClass const *>(object);
		if ((Rule->AircraftWaypointReload && aircraft->Reloads_At_Dock()) || aircraft->Class->Extended_Missions()) {
			return(NULL);
		}
		return(PLANNING_MSG_NO_AIRCRAFT);
	}
	if (object->Is_Foot()) {
		return(NULL);
	}
	if (object->RTTI == RTTI_BUILDING) {
		if (Rule->PhobosKeys.IsBuildingWaypoints) {
			return(NULL);
		}
		return(PLANNING_MSG_NO_BUILDINGS);
	}
	return(PLANNING_MSG_NO_UNKNOWNS);
}


/// <summary>
/// Gives the planning message for the first selected object that cannot take a plan.
/// </summary>
/// <returns>The label to show, or NULL when every selected object can take a plan.</returns>
char const * Planning_Selection_Label(void)
{
	for (int index = 0; index < CurrentObject.Count(); index++) {
		char const * label = Planning_Unplannable_Label(CurrentObject[index]);
		if (label != NULL) {
			return(label);
		}
	}
	return(NULL);
}


/// <summary>
/// Gives the message for a planned order that a unit cannot take.
/// </summary>
/// <param name="block">The reason from FootClass::Planned_Order_Block.</param>
/// <returns>The label, or NULL when the block is PLANNED_ORDER_OPEN.</returns>
char const * Planned_Order_Block_Label(PlannedOrderBlock block)
{
	switch (block) {
		case PLANNED_ORDER_AFTER_TERMINAL:
			return(PLANNING_MSG_POST_TERMINATING);

		case PLANNED_ORDER_AFTER_CONTINUAL:
			return(PLANNING_MSG_POST_CONTINUAL);

		case PLANNED_ORDER_NODE_FULL:
			return(PLANNING_MSG_NODE_MAXIMUM);

		case PLANNED_ORDER_HOUSE_FULL:
			return(PLANNING_MSG_PLANNER_MAXIMUM);

		case PLANNED_ORDER_AFTER_LOOP:
			return(PLANNING_MSG_POST_LOOP);

		case PLANNED_ORDER_OPEN:
		default:
			return(NULL);
	}
}


/// <summary>
/// Sets the message the frame shows for the local player when its events have run.
/// </summary>
/// <param name="label">The CSF label of the message.</param>
/// <remarks>gamemd keeps one pending message and overwrites it, so the last cue of a frame is the one shown
/// (PlanningNodeClass::ProcessPendingPlans, 0x637270).</remarks>
void Planning_Frame_Cue(char const * label)
{
	Pending_Frame_Cue = label;
}


/// <summary>
/// Shows the pending message of the frame, then clears it.
/// </summary>
void Planning_Flush_Frame_Cue(void)
{
	char const * label = Pending_Frame_Cue;
	Pending_Frame_Cue = NULL;
	if (label != NULL) {
		Planning_Refusal(label);
	}
}


/// <summary>
/// Tells whether the selection would take the house past its planned unit limit.
/// </summary>
/// <returns>bool; True when the house's planned units and the selected units without plans exceed PLANNED_UNIT_LIMIT.</returns>
/// <remarks>The planning click refuses the whole selection in this case, so no unit takes a plan from it.</remarks>
bool Planning_Selection_Over_House_Limit(void)
{
	if (PlayerPtr == NULL) {
		return(false);
	}
	int unplanned = 0;
	for (int index = 0; index < CurrentObject.Count(); index++) {
		ObjectClass const * object = CurrentObject[index];
		if (object->Is_Foot()) {
			FootClass const * foot = static_cast<FootClass const *>(object);
			if (foot->House == PlayerPtr && foot->PlannedOrders.Count() == 0) {
				unplanned++;
			}
		} else if (object->RTTI == RTTI_BUILDING) {
			BuildingClass const * building = static_cast<BuildingClass const *>(object);
			if (building->House == PlayerPtr && building->Plan.Orders.Count() == 0) {
				unplanned++;
			}
		}
	}
	return(Planned_Unit_Count(PlayerPtr) + unplanned > PLANNED_UNIT_LIMIT);
}


PlanningRecordScope::PlanningRecordScope(bool recording)
	: Previous(Recording_Planned_Orders)
{
	Recording_Planned_Orders = recording;
}


PlanningRecordScope::~PlanningRecordScope(void)
{
	Recording_Planned_Orders = Previous;
}


bool Planning_Recording_Orders(void)
{
	return(Recording_Planned_Orders);
}


/// <summary>
/// Gives the map position of a planned order's place.
/// </summary>
/// <returns>bool; False when the place names neither a live object nor a cell. A cell's position is on its ground,
/// lifted onto a bridge deck, so a node sits on the drawn surface.</returns>
bool Planned_Place_Coord(xTargetClass const & place, Coord & coord)
{
	AbstractClass * abstract = place.As_Abstract();
	if (abstract == NULL) {
		return(false);
	}

	coord = abstract->Center_Coord();
	if (place.As_Cell() != NULL) {
		coord.Z = Map.Get_Height_GL(coord);
		if (Map[coord].IsUnderBridge) {
			coord.Z += BRIDGE_LEPTON_HEIGHT;
		}
	}
	return(true);
}


/// <summary>
/// Finds the planned order of the local player's units whose node lies under a tactical view point.
/// </summary>
/// <returns>PlanningNodeHit; The unit and the index of its order, or a NULL unit when no node is there.</returns>
/// <remarks>A node takes the 16 by 16 pixels around its place, gamemd's 8 pixel node square grown by 4 on each side
/// (0x638E60). Selected units are searched before the rest, so a node of the selection wins where nodes overlap.</remarks>
PlanningNodeHit Planning_Node_At(Point2D const & view_point)
{
	if (PlayerPtr == NULL || TacticalMap == NULL) {
		return(PlanningNodeHit());
	}
	for (int pass = 0; pass < 2; pass++) {
		bool const selected = pass == 0;
		for (int footindex = 0; footindex < Feet.Count(); footindex++) {
			FootClass * foot = Feet[footindex];
			if (foot->House != PlayerPtr || !foot->IsActive || foot->IsInLimbo || foot->IsSelected != selected) {
				continue;
			}
			for (int index = 0; index < foot->PlannedOrders.Count(); index++) {
				Coord coord;
				Point2D pixel;
				if (!Planned_Place_Coord(foot->PlannedOrders[index].Place(), coord)) {
					continue;
				}
				TacticalMap->Coord_To_Pixel(coord, pixel);
				if (view_point.X >= pixel.X - 8 && view_point.X < pixel.X + 8 && view_point.Y >= pixel.Y - 8 && view_point.Y < pixel.Y + 8) {
					return(PlanningNodeHit{foot, index});
				}
			}
		}
	}
	return(PlanningNodeHit());
}


namespace {
	/// <summary>
	/// Gives the index of the order in a selected unit's plan that matches the clicked node.
	/// </summary>
	/// <returns>int; The clicked index for the clicked unit. For another unit, -1 when the clicked unit is not selected,
	/// else the order as far from the end of its plan as the clicked one is from the end of its own (-1 or below
	/// when its plan is too short). Units planned
	/// together get one order from each click, so this is the order the same click gave them.</returns>
	int Planning_Matching_Index(FootClass const & foot, PlanningNodeHit const & hit)
	{
		if (&foot == hit.Unit) {
			return(hit.Index);
		}
		if (!hit.Unit->IsSelected) {
			return(-1);
		}
		int const from_end = hit.Unit->PlannedOrders.Count() - hit.Index;
		return(foot.PlannedOrders.Count() - from_end);
	}


	// Calls each(foot) for every selected unit of the local player that holds a plan.
	template<typename Each>
	void For_Each_Selected_Plan(Each each)
	{
		for (int index = 0; index < CurrentObject.Count(); index++) {
			FootClass * foot = CurrentObject[index]->As_FootClass();
			if (foot != NULL && foot->House == PlayerPtr && foot->PlannedOrders.Count() > 0) {
				each(*foot);
			}
		}
	}
}


/// <summary>
/// Checks whether a click on a node would close the selection's plans into loops.
/// </summary>
/// <returns>PlanningLoopCheck; NO_PLAN when no selected unit holds a plan, REFUSED when any selected unit with a
/// plan cannot loop back to its matching order (see FootClass::Can_Close_Planned_Loop), and OPEN otherwise.</returns>
PlanningLoopCheck Planning_Loop_Check(PlanningNodeHit const & hit)
{
	if (hit.Unit == NULL) {
		return(PlanningLoopCheck::NO_PLAN);
	}
	PlanningLoopCheck result = PlanningLoopCheck::NO_PLAN;
	For_Each_Selected_Plan([&](FootClass const & foot) {
		if (result != PlanningLoopCheck::REFUSED) {
			result = foot.Can_Close_Planned_Loop(Planning_Matching_Index(foot, hit)) ? PlanningLoopCheck::OPEN : PlanningLoopCheck::REFUSED;
		}
	});
	return(result);
}


/// <summary>
/// Queues a PLAN_LOOP event for each selected unit with a plan, naming the place of its matching order.
/// </summary>
/// <remarks>The event names the place rather than the index, because the plan may lose orders from its front before
/// the event runs, as gamemd's plan connect event names its node by location (0x63AD50).</remarks>
void Planning_Queue_Loop(PlanningNodeHit const & hit)
{
	if (hit.Unit == NULL) {
		return;
	}
	For_Each_Selected_Plan([&](FootClass & foot) {
		int const index = Planning_Matching_Index(foot, hit);
		if (index >= 0 && index < foot.PlannedOrders.Count()) {
			EventClass event(PlayerPtr->HeapID, EventClass::PLAN_LOOP, TargetClass(&foot), TargetClass());
			event.Data.NavCom.Where = foot.PlannedOrders[index].Place();
			OutList.push_back(event);
		}
	});
}

