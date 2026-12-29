/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "advancedai/stances.h"

#include "advancedai/airules.h"
#include "advancedai/knowledge.h"
#include "advancedai/roles.h"
#include "builtype.h"
#include "foot.h"
#include "globals.h"
#include "house.h"
#include "techno.h"
#include "techtype.h"
#include "weapon.h"

#include <algorithm>

using AdvancedAIRoles::ModeType;
using AdvancedAIRules::Cells_Between;

// An enemy seen this lately is where it was seen.
constexpr int NOW = 2 * TICKS_PER_SECOND;
// The least time a soldier stays dug in or on its feet, and how long one stays dug in with nothing to shoot at.
constexpr int LEAST_DUG_IN = 6 * TICKS_PER_SECOND;
constexpr int LEAST_WALKING = 4 * TICKS_PER_SECOND;
constexpr int IDLE = 4 * TICKS_PER_SECOND;
// Armed enemies this near come before anything that cannot shoot, in cells.
constexpr int DANGER = 12;
// A vehicle this near may soon drive over a soldier, in cells.
constexpr int CRUSH = 5;


// What stands on the map now, for one round of questions.
struct PresentType {
	TechnoTypeClass const * Type;
	Cell Place;
	int Worth;
	ModeType Mode;
	bool IsArmed;
};
static std::vector<PresentType> Enemies;
static std::vector<PresentType> Friends;

// What a type of soldier does to each of the enemies in one mode, and from how far, in leptons.
struct ShotType {
	int Rate;
	long long Reach;
};
struct TypeShotsType {
	TechnoTypeClass const * Type;
	std::vector<ShotType> Walking;	// By the place in Enemies.
	std::vector<ShotType> DugIn;
};
static std::vector<TypeShotsType> Shots;


void StancesClass::Look(HouseClass const & house, KnowledgeClass const & knowledge)
{
	Enemies.clear();
	Friends.clear();
	Shots.clear();
	for (SightingType const & sighting : knowledge.Sightings()) {
		bool const is_wall = sighting.Is_Building() && static_cast<BuildingTypeClass const *>(sighting.Type)->IsWall;
		if (sighting.IsPlaceKnown && !is_wall && (sighting.Is_Building() || Frame - sighting.SeenFrame <= NOW)) {
			Enemies.push_back({sighting.Type, sighting.Place, sighting.Worth(), sighting.Mode(), sighting.Is_Armed()});
		}
	}
	std::vector<int> present;
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass const & techno = *Technos[index];
		if (techno.IsInLimbo || techno.RTTI == RTTI_BUILDING || (techno.House != &house && !house.Is_Ally(techno.House))) {
			continue;
		}
		present.push_back(techno.ID);
		Friends.push_back({techno.TClass, techno.Get_Cell(), techno.TClass->Raw_Cost(), AdvancedAIRoles::Mode_Of(techno), true});
	}
	std::sort(present.begin(), present.end());
	std::erase_if(Records, [&](RecordType const & record) { return(!std::binary_search(present.begin(), present.end(), record.ID)); });
}


// What a blast around a cell takes from the ground units there within ten seconds, in credits.
static int Harm(TechnoTypeClass const & type, Cell const & cell, std::vector<PresentType> const & objects, int margin)
{
	constexpr int SECONDS = 10;

	int const reach = AdvancedAIRoles::Blast_Reach(type) + margin;
	int harm = 0;
	for (PresentType const & object : objects) {
		if (object.Type->RTTI != RTTI_BUILDINGTYPE && Cells_Between(object.Place, cell) <= reach) {
			int const rate = AdvancedAIRoles::Damage_Rate(type, *object.Type, ModeType::DUG_IN, object.Mode);
			harm += static_cast<int>(object.Worth * std::min(100LL, static_cast<long long>(rate) * SECONDS / std::max(1, object.Type->MaxStrength)) / 100);
		}
	}
	return(harm);
}


static ShotType Shot_At(TechnoTypeClass const & type, ModeType mode, PresentType const & enemy)
{
	WeaponTypeClass const * const weapon = AdvancedAIRoles::Weapon_Against(type, mode, *enemy.Type);
	if (weapon == NULL) {
		return{0, 0};
	}
	int const spare = enemy.Type->RTTI == RTTI_BUILDINGTYPE ? CELL_LEPTON_W : 0;
	return{AdvancedAIRoles::Damage_Rate(type, *enemy.Type, mode, enemy.Mode), static_cast<int>(weapon->Range) + spare};
}


// Many soldiers of a type ask in the same round, so the answers are kept until the next.
static TypeShotsType const & Shots_Of(TechnoTypeClass const & type)
{
	auto const found = std::find_if(Shots.begin(), Shots.end(), [&](TypeShotsType const & shots) { return(shots.Type == &type); });
	if (found != Shots.end()) {
		return(*found);
	}
	TypeShotsType & shots = Shots.emplace_back();
	shots.Type = &type;
	for (PresentType const & enemy : Enemies) {
		shots.Walking.push_back(Shot_At(type, ModeType::WALKING, enemy));
		shots.DugIn.push_back(Shot_At(type, ModeType::DUG_IN, enemy));
	}
	return(shots);
}


// The best a type can do from a cell in each mode, by the weapons that reach an enemy there.
static bool Is_Useful(TechnoTypeClass const & type, Cell const & cell, bool is_dug_in)
{
	if (AdvancedAIRoles::Is_Blast_When_Dug_In(type)) {
		// Friends a few cells farther away may walk into what the blast leaves behind.
		constexpr int MARGIN = 4;
		int const gain = Harm(type, cell, Enemies, 0);
		return(AdvancedAIRules::Is_Blast_Worth_It(gain, Harm(type, cell, Friends, MARGIN), type.Raw_Cost()));
	}
	int walking = 0;
	int dug_in = 0;
	int unarmed_walking = 0;
	int unarmed_dug_in = 0;
	bool is_in_danger = false;
	bool is_near_crusher = false;
	TypeShotsType const & shots = Shots_Of(type);
	for (std::size_t index = 0; index < Enemies.size(); index++) {
		PresentType const & enemy = Enemies[index];
		int const distance = Cells_Between(enemy.Place, cell);
		if (distance > AdvancedAIRules::LONGEST_REACH) {
			continue;
		}
		is_in_danger |= enemy.IsArmed && distance <= DANGER && !enemy.Type->Is_Flyer();
		is_near_crusher |= enemy.Type->IsCrusher && distance <= CRUSH;
		int & best_walking = enemy.IsArmed ? walking : unarmed_walking;
		int & best_dug_in = enemy.IsArmed ? dug_in : unarmed_dug_in;
		long long const dx = (enemy.Place.X - cell.X) * CELL_LEPTON_W;
		long long const dy = (enemy.Place.Y - cell.Y) * CELL_LEPTON_W;
		long long const square = dx * dx + dy * dy;
		if (square <= shots.Walking[index].Reach * shots.Walking[index].Reach) {
			best_walking = std::max(best_walking, shots.Walking[index].Rate);
		}
		if (square <= shots.DugIn[index].Reach * shots.DugIn[index].Reach) {
			best_dug_in = std::max(best_dug_in, shots.DugIn[index].Rate);
		}
	}
	if (walking == 0 && dug_in == 0 && !is_in_danger) {
		walking = unarmed_walking;
		dug_in = unarmed_dug_in;
	}
	// Tanks cannot drive over some soldiers once these are dug in.
	if (is_near_crusher && AdvancedAIRoles::Is_Safe_From_Tanks_Dug_In(type)) {
		dug_in = dug_in * 3 / 2;
	}
	return(AdvancedAIRules::Is_Dug_In_Better(dug_in, walking, is_dug_in));
}


StancesClass::RecordType & StancesClass::Record_Of(int id, bool is_dug_in)
{
	auto found = std::lower_bound(Records.begin(), Records.end(), id, [](RecordType const & record, int key) { return(record.ID < key); });
	if (found == Records.end() || found->ID != id) {
		found = Records.insert(found, {id, Frame - (is_dug_in ? 0 : LEAST_WALKING), Frame, is_dug_in});
	} else if (found->IsDugIn != is_dug_in) {
		found->IsDugIn = is_dug_in;
		found->ChangeFrame = Frame;
	}
	return(*found);
}


/// <summary>
/// Weighs what a soldier does to the enemies in its reach dug in and on its feet. A soldier changes for a clear gain only, and stays in each
/// mode for a while.
/// </summary>
bool StancesClass::Is_Better_Dug_In(FootClass const & soldier)
{
	TechnoTypeClass const & type = *soldier.TClass;
	if (!AdvancedAIRoles::Can_Dig_In(type)) {
		return(false);
	}
	bool const is_dug_in = AdvancedAIRoles::Mode_Of(soldier) == ModeType::DUG_IN;
	RecordType & record = Record_Of(soldier.ID, is_dug_in);
	bool const is_useful = Is_Useful(type, soldier.Get_Cell(), is_dug_in);
	if (is_useful) {
		record.UsefulFrame = Frame;
	}
	if (is_dug_in) {
		return(Frame - record.UsefulFrame <= IDLE || Frame - record.ChangeFrame < LEAST_DUG_IN);
	}
	return(is_useful && Frame - record.ChangeFrame >= LEAST_WALKING);
}
