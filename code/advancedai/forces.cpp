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

#include "advancedai/forces.h"

#include "_map.h"
#include "advancedai/airules.h"
#include "advancedai/knowledge.h"
#include "building.h"
#include "cell.h"
#include "foot.h"
#include "globals.h"
#include "techtype.h"

#include <algorithm>

using AdvancedAIRoles::Add_Force;
using AdvancedAIRoles::ForceList;
using AdvancedAIRules::Cells_Between;


namespace AdvancedAIForces
{

TechnoClass * Techno_By_ID(int id)
{
	for (int index = 0; index < Technos.Count(); index++) {
		if (Technos[index]->ID == id) {
			return(Technos[index]);
		}
	}
	return(NULL);
}


BuildingClass * Building_By_ID(int id)
{
	for (int index = 0; index < Buildings.Count(); index++) {
		if (Buildings[index]->ID == id) {
			return(Buildings[index]);
		}
	}
	return(NULL);
}


bool Takes_Orders(HouseClass const & house, TechnoClass const & techno)
{
	return(techno.House == &house && techno.IsActive && !techno.IsInLimbo && techno.Strength > 0 && !techno.IsBerzerk);
}


int Health_Percent(TechnoClass const & techno)
{
	return(std::clamp(techno.Strength * 100 / std::max(1, techno.TClass->MaxStrength), 1, 100));
}


int Worth_Of(std::vector<FootClass *> const & soldiers)
{
	int worth = 0;
	for (FootClass const * soldier : soldiers) {
		worth += soldier->TClass->Raw_Cost();
	}
	return(worth);
}


int Worth_Of(ForceList const & force)
{
	int worth = 0;
	for (AdvancedAIRoles::ForceType const & entry : force) {
		worth += entry.Type->Raw_Cost() * entry.Amount / 100;
	}
	return(worth);
}


int Known_Army_Worth(KnowledgeClass const & knowledge)
{
	int worth = 0;
	for (SightingType const & sighting : knowledge.Sightings()) {
		worth += !sighting.Is_Building() && sighting.Is_Armed() ? sighting.Worth() : 0;
	}
	return(worth);
}


ForceList Force_Of(std::vector<FootClass *> const & soldiers)
{
	ForceList force;
	for (FootClass const * soldier : soldiers) {
		Add_Force(force, *soldier->TClass, Health_Percent(*soldier), AdvancedAIRoles::Mode_Of(*soldier));
	}
	return(force);
}


Cell Middle_Of(std::vector<FootClass *> const & soldiers)
{
	long long x = 0;
	long long y = 0;
	for (FootClass const * soldier : soldiers) {
		x += soldier->Get_Cell().X;
		y += soldier->Get_Cell().Y;
	}
	int const count = std::max(1, static_cast<int>(soldiers.size()));
	return(Cell(static_cast<int>(x / count), static_cast<int>(y / count)));
}


int Count_Near(std::vector<FootClass *> const & soldiers, Cell const & cell, int radius)
{
	return(static_cast<int>(std::count_if(soldiers.begin(), soldiers.end(), [&](FootClass const * soldier) { return(Cells_Between(soldier->Get_Cell(), cell) <= radius); })));
}


std::vector<int> IDs_Of(std::vector<FootClass *> const & soldiers)
{
	std::vector<int> ids;
	for (FootClass const * soldier : soldiers) {
		ids.push_back(soldier->ID);
	}
	std::sort(ids.begin(), ids.end());
	return(ids);
}


void Send_To(FootClass & soldier, Cell const & cell, bool is_fighting)
{
	CellClass * const destination = &Map[cell];
	soldier.ArchiveTarget = NULL;
	soldier.Clear_Navigation_List();
	soldier.Assign_Mission(soldier.Respond_Mega_Mission(is_fighting ? MISSION_ATTACK_MOVE : MISSION_MOVE, NULL, destination));
	soldier.Assign_Target(NULL);
	soldier.Assign_Destination(destination);
}


void Send_Against(FootClass & soldier, TechnoClass & target)
{
	soldier.ArchiveTarget = NULL;
	soldier.Clear_Navigation_List();
	soldier.Assign_Mission(soldier.Respond_Mega_Mission(MISSION_ATTACK, &target, NULL));
	soldier.Assign_Target(&target);
	soldier.Assign_Destination(NULL);
}

} // namespace AdvancedAIForces
