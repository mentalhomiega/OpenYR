/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "mission.hh"
#include "target.h"


/*
 * One planned order: the mission a unit carries out when its turn in the plan comes.
 */
struct PlannedOrderClass
{
	MissionType Mission;
	xTargetClass Target;
	xTargetClass Destination;

	template<typename S>
	void Serialize(S & stream)
	{
		stream.Serialize(Mission);
		stream.Serialize(Target);
		stream.Serialize(Destination);
	}

	// The place the order sends the unit to, where the overlay draws its node: the destination, or else the target.
	xTargetClass const & Place(void) const { return(Destination.Is_Valid() ? Destination : Target); }
};

// The most orders a unit's plan holds. gamemd's planning node refuses the order after the sixteenth (PlanningNodeClass::ProcessCommand, 0x638120).
inline constexpr int PLANNED_ORDER_LIMIT = 16;

// The most units of one house that may hold a plan (PlanningNodeClass::CanCreatePlanningNode, 0x639130).
inline constexpr int PLANNED_UNIT_LIMIT = 128;

// Why a unit cannot take another planned order. PLANNED_ORDER_OPEN means it can.
enum PlannedOrderBlock
{
	PLANNED_ORDER_OPEN,
	PLANNED_ORDER_AFTER_TERMINAL,	// The last order ends the path: enter, capture or eaten.
	PLANNED_ORDER_AFTER_CONTINUAL,	// The last order never completes: attack or guard area at a cell, or guard area with no target.
	PLANNED_ORDER_NODE_FULL,		// The unit already holds PLANNED_ORDER_LIMIT orders.
	PLANNED_ORDER_HOUSE_FULL,		// The house already holds PLANNED_UNIT_LIMIT units with plans.
	PLANNED_ORDER_AFTER_LOOP,		// The plan is a closed loop, which no order may follow.
};
