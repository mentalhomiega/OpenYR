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

#include "coord.h"

#include "advancedai/roles.h"

#include <vector>

class BuildingClass;
class FootClass;
class HouseClass;
class KnowledgeClass;
class TechnoClass;


// What the leaders of the advanced computer player's soldiers and ships both need to know of a group.
namespace AdvancedAIForces
{

TechnoClass * Techno_By_ID(int id);
BuildingClass * Building_By_ID(int id);

// Whether an object of the house is on the map and does what it is told. One in a frenzy does not, as it takes no orders from a person either.
bool Takes_Orders(HouseClass const & house, TechnoClass const & techno);

int Health_Percent(TechnoClass const & techno);

int Worth_Of(std::vector<FootClass *> const & soldiers);
int Worth_Of(AdvancedAIRoles::ForceList const & force);
// What the known enemies that can move and shoot are worth.
int Known_Army_Worth(KnowledgeClass const & knowledge);

AdvancedAIRoles::ForceList Force_Of(std::vector<FootClass *> const & soldiers);

Cell Middle_Of(std::vector<FootClass *> const & soldiers);
int Count_Near(std::vector<FootClass *> const & soldiers, Cell const & cell, int radius);

std::vector<int> IDs_Of(std::vector<FootClass *> const & soldiers);

// Gives the orders a person gives with a click, whatever the object did before.
void Send_To(FootClass & soldier, Cell const & cell, bool is_fighting);
void Send_Against(FootClass & soldier, TechnoClass & target);

} // namespace AdvancedAIForces
