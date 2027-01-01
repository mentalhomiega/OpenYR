/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "buildingplan.h"

#include "building.h"
#include "event.h"
#include "foot.h"
#include "house.h"
#include "savestream.h"


PlannedOrderBlock BuildingPlan::Block(BuildingClass const & building) const
{
	int const queued = Orders.Count();
	if (queued == 0) {
		return(Planned_Unit_Count(building.House) >= PLANNED_UNIT_LIMIT ? PLANNED_ORDER_HOUSE_FULL : PLANNED_ORDER_OPEN);
	}
	if (Planned_Order_Is_Continual(Orders[queued - 1].Mission, Orders[queued - 1].Target)) {
		return(PLANNED_ORDER_AFTER_CONTINUAL);
	}
	return(queued >= PLANNED_ORDER_LIMIT ? PLANNED_ORDER_NODE_FULL : PLANNED_ORDER_OPEN);
}


void BuildingPlan::Clear(void)
{
	Orders.Clear();
	IsRunning = false;
}


void BuildingPlan::Process(BuildingClass & building)
{
	if (!IsRunning || building.TarCom != NULL || building.IsInLimbo) {
		return;
	}
	while (Orders.Count() > 0) {
		PlannedOrderClass const order = Orders[0];
		Orders.Delete_Index(0);
		if (Planned_Order_Objects_Live(order)) {
			EventClass leg(building.House->HeapID, EventClass::MEGAMISSION, TargetClass(&building), order.Mission, order.Target, order.Destination);
			leg.Execute_Planned_Leg();
			return;
		}
	}
	IsRunning = false;
}


void BuildingPlan::Serialize(SaveStreamClass & stream)
{
	stream.Serialize(Orders);
	stream.Serialize(IsRunning);
}
