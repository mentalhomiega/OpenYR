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

#include "advancedai/knowledge.h"

#include "_map.h"
#include "_rtti.h"
#include "cell.h"
#include "gapshroud.h"
#include "globals.h"
#include "house.h"
#include "houstype.h"
#include "infatype.h"
#include "techno.h"
#include "techtype.h"

#include <algorithm>


bool SightingType::Is_Building(void) const
{
	return(Type->RTTI == RTTI_BUILDINGTYPE);
}


bool SightingType::Is_Armed(void) const
{
	return(Type->Get_Weapon(0)->Weapon != NULL || Type->Get_Weapon(1)->Weapon != NULL);
}


bool SightingType::Is_Intruder(void) const
{
	if (Type->RTTI == RTTI_INFANTRYTYPE) {
		InfantryTypeClass const & soldier = static_cast<InfantryTypeClass const &>(*Type);
		return(soldier.IsEngineer || soldier.IsAgent || soldier.IsThief || soldier.IsCapture || soldier.IsIvan || soldier.IsBomber);
	}
	return(!Is_Building() && Type->Max_Passengers() > 0);
}


int SightingType::Confidence(void) const
{
	return(Is_Building() ? 100 : AdvancedAIRules::Confidence(Frame - SeenFrame));
}


int SightingType::Worth(void) const
{
	return(Type->Raw_Cost() * Confidence() / 100 * (50 + Health / 2) / 100);
}


static bool Is_Hostile(HouseClass const & house, TechnoClass const & techno)
{
	return(techno.House != &house && !techno.House->Class->IsMultiplayPassive && !techno.House->IsDefeated && !house.Is_Ally(techno.House));
}


static bool Is_On_Map(TechnoClass const & techno)
{
	return(techno.IsActive && !techno.IsInLimbo && techno.Strength > 0);
}


// A cloaked object out of the house's sensors, and a disguised one, is not noticed.
static bool Is_Noticeable(HouseClass const & house, TechnoClass const & techno, Cell const & cell)
{
	return((techno.Cloak != CLOAKED || Map[cell].Is_Sensed(&house)) && techno.DisguiseType == NULL);
}


/// <summary>
/// Brings the record up to date with what the house and those who share their sight with it see now. An object that is no longer where
/// it was seen last keeps counting for a while; one that was in sight until it was destroyed does not.
/// </summary>
void KnowledgeClass::Look(HouseClass const & house)
{
	static AdvancedAIRules::SightMapClass sight;
	static std::vector<TechnoClass const *> hostile;
	static std::vector<int> alive;
	sight.Clear();
	hostile.clear();
	alive.clear();

	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass const & techno = *Technos[index];
		if (!Is_On_Map(techno)) {
			continue;
		}
		if (Is_Hostile(house, techno)) {
			hostile.push_back(&techno);
			alive.push_back(techno.ID);
		} else if (techno.House == &house || (!techno.House->Class->IsMultiplayPassive && techno.House->Sight_Viewers()[&house])) {
			Cell const cell = techno.Get_Cell();
			sight.Mark_Circle(cell.X, cell.Y, techno.Look_Range());
			if (cell.X >= 0 && cell.Y >= 0 && cell.X < sight.SIZE && cell.Y < sight.SIZE) {
				LookedFrame[cell.Y / BLOCK_CELLS * BLOCKS_WIDE + cell.X / BLOCK_CELLS] = Frame;
			}
		}
	}
	std::sort(alive.begin(), alive.end());

	for (TechnoClass const * techno : hostile) {
		Cell const cell = techno->Get_Cell();
		if ((sight.Is_Seen(cell.X, cell.Y) || (house.IsSpySatActive && !Is_Gap_Hiding(cell, &house))) && Is_Noticeable(house, *techno, cell)) {
			Note(*techno);
		}
	}

	std::erase_if(Seen, [&](SightingType & sighting) {
		if (sighting.SeenFrame == Frame) {
			return(false);
		}
		if (sighting.Owner->IsDefeated || house.Is_Ally(sighting.Owner) || sighting.Confidence() <= 0) {
			return(true);
		}
		if (!sight.Is_Seen(sighting.Place.X, sighting.Place.Y) && (!house.IsSpySatActive || Is_Gap_Hiding(sighting.Place, &house))) {
			return(false);
		}
		sighting.IsPlaceKnown = false;
		return(sighting.Is_Building() || (sighting.SeenFrame >= LastLook && !std::binary_search(alive.begin(), alive.end(), sighting.ID)));
	});
	LastLook = Frame;
}


/// <summary>
/// Records an enemy that hit an object of the house, wherever it fired from.
/// </summary>
void KnowledgeClass::Shot_By(HouseClass const & house, TechnoClass const & shooter)
{
	if (Is_On_Map(shooter) && Is_Hostile(house, shooter)) {
		Note(shooter);
	}
}


int KnowledgeClass::Looked_At(Cell const & cell) const
{
	if (cell.X < 0 || cell.Y < 0 || cell.X >= BLOCKS_WIDE * BLOCK_CELLS || cell.Y >= BLOCKS_WIDE * BLOCK_CELLS) {
		return(-1);
	}
	return(LookedFrame[cell.Y / BLOCK_CELLS * BLOCKS_WIDE + cell.X / BLOCK_CELLS]);
}


void KnowledgeClass::Note(TechnoClass const & techno)
{
	auto found = std::lower_bound(Seen.begin(), Seen.end(), techno.ID, [](SightingType const & sighting, int id) { return(sighting.ID < id); });
	if (found == Seen.end() || found->ID != techno.ID) {
		found = Seen.insert(found, SightingType());
		found->ID = techno.ID;
	}
	found->Type = techno.TClass;
	found->Owner = techno.House;
	if (found->Place != techno.Get_Cell()) {
		found->Before = found->Place;
		found->Place = techno.Get_Cell();
	}
	found->SeenFrame = Frame;
	found->Health = std::clamp(techno.Strength * 100 / std::max(1, techno.TClass->MaxStrength), 1, 100);
	found->IsPlaceKnown = true;
	found->IsDugIn = AdvancedAIRoles::Mode_Of(techno) == AdvancedAIRoles::ModeType::DUG_IN;
}
