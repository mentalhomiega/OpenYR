/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "plannedorder.h"
#include "vector.h"

class BuildingClass;
class SaveStreamClass;


/*
 * The attack orders a structure takes in planning mode with BuildingWaypoints (Phobos). One follows when the target of the
 * last is gone.
 */
struct BuildingPlan
{
	DynamicVectorClass<PlannedOrderClass> Orders;
	bool IsRunning = false;

	// Why the structure cannot take another order.
	PlannedOrderBlock Block(BuildingClass const & building) const;
	void Clear(void);
	// Gives the structure its next order when it has no target.
	void Process(BuildingClass & building);
	void Serialize(SaveStreamClass & stream);
};
