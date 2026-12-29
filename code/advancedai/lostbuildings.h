/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * Follows ideas of the Advanced AI by Rampastring in Vinifera (GPL-3.0-or-later).
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/


#pragma once

class BuildingClass;
class HouseClass;
class KnowledgeClass;
struct SightingType;


namespace AdvancedAILostBuildings
{

// The structure of the house a seen engineer is sure to take: the nearest one, when it walks up to it and nobody can kill it in time. NULL
// while there is a doubt.
BuildingClass * Sure_To_Be_Taken(HouseClass const & house, SightingType const & engineer);

} // namespace AdvancedAILostBuildings
