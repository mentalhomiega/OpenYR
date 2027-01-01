/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-only
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
// Parts adapted from Phobos (https://github.com/Phobos-developers/Phobos), src/Ext/House/Body.cpp, GPL-3.0-only.

#pragma once

#include "phobosrules.h"

class HouseClass;
class TechnoTypeClass;


// Whether the types of BuildLimitGroup.Types have used up the limit for this type, and how many of its orders then go.
PhobosRules::BuildGroupResult Build_Group_Result(HouseClass const & house, TechnoTypeClass const & type, bool counts_queue = true);

// Takes the orders that BuildLimitGroup no longer allows out of the house's queues.
void Build_Group_AI(HouseClass & house);
