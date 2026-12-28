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

#include "advancedai/roles.h"

#include "advancedai/airules.h"
#include "_rtti.h"
#include "bullettype.h"
#include "infatype.h"
#include "techtype.h"
#include "unittype.h"
#include "warhead.h"
#include "weapon.h"

#include <algorithm>

namespace AdvancedAIRoles
{

constexpr int WEAPON_SLOTS = 2;


static bool Does_Damage(WeaponTypeClass const * weapon)
{
	return(weapon != NULL && weapon->Bullet != NULL && weapon->WarheadPtr != NULL && weapon->Attack > 0 && weapon->Applies_Damage()
		&& !weapon->IsSpawner && !weapon->IsLimboLaunch && !weapon->IsSuicide && !weapon->IsNeverUse
		&& !weapon->WarheadPtr->IsMindControl && !weapon->WarheadPtr->IsTemporal && !weapon->WarheadPtr->IsParasite && !weapon->WarheadPtr->IsIvanBomb);
}


static int Weapon_Rate(WeaponTypeClass const & weapon, TechnoTypeClass const & target)
{
	if (target.Is_Flyer() ? !weapon.Bullet->IsAntiAircraft : !weapon.Bullet->IsAntiGround) {
		return(0);
	}
	int const share = static_cast<int>(weapon.WarheadPtr->Versus(target.Armor) * 100.0);
	int const volley = weapon.Attack * std::max(1, weapon.Burst) * share / 100;
	if (volley <= 0) {
		return(0);
	}
	int const strength = std::max(1, target.MaxStrength);
	int const volleys = (strength + volley - 1) / volley;
	long long rate = strength * 100LL * TICKS_PER_SECOND / (static_cast<long long>(volleys) * std::max(1, weapon.ROF));

	// A blast over several cells hits several soldiers, and a longer range hits first.
	if (weapon.WarheadPtr->CellSpread >= 1.0f && target.RTTI == RTTI_INFANTRYTYPE) {
		rate = rate * 3 / 2;
	}
	int const range = std::clamp(static_cast<int>(weapon.Range) / CELL_LEPTON_W, 1, 16);
	return(static_cast<int>(std::min(rate * (4 + range) / 10, 1000000LL)));
}


int Damage_Rate(TechnoTypeClass const & type, TechnoTypeClass const & target)
{
	int best = 0;
	for (int slot = 0; slot < WEAPON_SLOTS; slot++) {
		WeaponTypeClass const * const weapon = type.Get_Weapon(slot)->Weapon;
		if (Does_Damage(weapon)) {
			best = std::max(best, Weapon_Rate(*weapon, target));
		}
	}
	// A tank also drives over soldiers, about one every eight seconds.
	if (best > 0 && type.IsCrusher && target.RTTI == RTTI_INFANTRYTYPE && target.IsCrushable) {
		best += target.MaxStrength * 100 / 8;
	}
	return(best);
}


bool Is_Fighter(TechnoTypeClass const & type)
{
	if (type.RTTI == RTTI_BUILDINGTYPE || type.IsResourceGatherer || type.IsSpawned || type.IsMissileSpawn || type.MaxSpeed <= 0) {
		return(false);
	}
	// A flying transport shoots a little, but it is made to carry.
	if (type.Is_Flyer() && type.Max_Passengers() > 0) {
		return(false);
	}
	if (type.RTTI == RTTI_INFANTRYTYPE) {
		InfantryTypeClass const & soldier = static_cast<InfantryTypeClass const &>(type);
		if (soldier.IsEngineer || soldier.IsAgent || soldier.IsThief || soldier.IsVehicleThief || soldier.IsIvan || soldier.IsBomber || soldier.IsCivilian) {
			return(false);
		}
	}
	return(Does_Damage(type.Get_Weapon(0)->Weapon) || Does_Damage(type.Get_Weapon(1)->Weapon));
}


// The part of its damage the type's best weapon keeps against an armor, in percent, 0 for a weapon that cannot hit the ground.
static int Best_Share(TechnoTypeClass const & type, ArmorType armor)
{
	int best = 0;
	for (int slot = 0; slot < WEAPON_SLOTS; slot++) {
		WeaponTypeClass const * const weapon = type.Get_Weapon(slot)->Weapon;
		if (Does_Damage(weapon) && weapon->Bullet->IsAntiGround) {
			best = std::max(best, static_cast<int>(weapon->WarheadPtr->Versus(armor) * 100.0));
		}
	}
	return(best);
}


int Ground_Reach(TechnoTypeClass const & type)
{
	int reach = 0;
	for (int slot = 0; slot < WEAPON_SLOTS; slot++) {
		WeaponTypeClass const * const weapon = type.Get_Weapon(slot)->Weapon;
		if (Does_Damage(weapon) && weapon->Bullet->IsAntiGround) {
			reach = std::max(reach, static_cast<int>(weapon->Range) / CELL_LEPTON_W);
		}
	}
	return(reach);
}


bool Has_Role(TechnoTypeClass const & type, RoleType role)
{
	constexpr int SIEGE_REACH = 9;
	constexpr int RAIDER_SPEED = 20;

	switch (role) {
		case RoleType::ANTI_ARMOR:
			return(Best_Share(type, ARMOR_HEAVY) >= 60);

		case RoleType::ANTI_INFANTRY:
			return(Best_Share(type, ARMOR_NONE) >= 90);

		case RoleType::ANTI_AIR:
			for (int slot = 0; slot < WEAPON_SLOTS; slot++) {
				WeaponTypeClass const * const weapon = type.Get_Weapon(slot)->Weapon;
				if (Does_Damage(weapon) && weapon->Bullet->IsAntiAircraft) {
					return(true);
				}
			}
			return(false);

		case RoleType::SIEGE:
			return(Ground_Reach(type) >= SIEGE_REACH);

		case RoleType::RAIDER:
			return(static_cast<int>(type.MaxSpeed) >= RAIDER_SPEED);

		default:
			return(false);
	}
}


void Add_Force(ForceList & force, TechnoTypeClass const & type, int amount)
{
	auto const found = std::find_if(force.begin(), force.end(), [&](ForceType const & entry) { return(entry.Type == &type); });
	if (found != force.end()) {
		found->Amount += amount;
	} else {
		force.push_back({&type, amount});
	}
}


int Trade_Value(TechnoTypeClass const & type, ForceList const & enemies)
{
	constexpr int BEST_TRADE = 400;
	long long const price = std::max(1, type.Raw_Cost());
	long long sum = 0;
	long long weight = 0;
	for (ForceType const & enemy : enemies) {
		long long const enemy_price = std::max(1, enemy.Type->Raw_Cost());
		long long const share = enemy.Amount * enemy_price / (enemy.Type->RTTI == RTTI_BUILDINGTYPE && !enemy.Type->Get_Weapon(0)->Weapon ? 4 : 1);
		if (share <= 0) {
			continue;
		}
		long long const kills = Damage_Rate(type, *enemy.Type);
		long long const losses = Damage_Rate(*enemy.Type, type);
		long long trade = kills > 0 ? BEST_TRADE : 0;
		if (kills > 0 && losses > 0) {
			// How many of the enemy one object beats, for what both cost. Cheap objects gain by their number, but less than in full.
			trade = kills * std::max(1, type.MaxStrength) * 100 / (losses * std::max(1, enemy.Type->MaxStrength));
			trade = trade * enemy_price / price * AdvancedAIRules::Square_Root(enemy_price * 10000 / price) / 100;
			trade = std::min<long long>(trade, BEST_TRADE);
		}
		sum += trade * share;
		weight += share;
	}
	return(weight > 0 ? static_cast<int>(sum / weight) : 0);
}


// The strength a force takes off another in a second when it spreads its fire over it by strength, in hundredths.
static long long Force_Rate(ForceList const & force, ForceList const & targets, long long target_strength)
{
	long long rate = 0;
	for (ForceType const & entry : force) {
		long long sum = 0;
		for (ForceType const & target : targets) {
			sum += static_cast<long long>(Damage_Rate(*entry.Type, *target.Type)) * target.Amount * target.Type->MaxStrength / 100;
		}
		rate += sum / target_strength * entry.Amount / 100;
	}
	return(rate);
}


static long long Force_Strength(ForceList const & force)
{
	long long strength = 0;
	for (ForceType const & entry : force) {
		strength += static_cast<long long>(entry.Amount) * entry.Type->MaxStrength / 100;
	}
	return(strength);
}


int Odds(ForceList const & own, ForceList const & enemies)
{
	constexpr int SURE = 1000;
	long long const own_strength = Force_Strength(own);
	long long const enemy_strength = Force_Strength(enemies);
	if (own_strength <= 0) {
		return(0);
	}
	if (enemy_strength <= 0) {
		return(SURE);
	}
	long long const own_rate = Force_Rate(own, enemies, enemy_strength);
	long long const enemy_rate = Force_Rate(enemies, own, own_strength);
	if (enemy_rate <= 0) {
		return(SURE);
	}
	// The square law of battles: both the strength and the fire of a force grow with its number.
	long long const square = own_strength * own_rate / std::max(1LL, enemy_strength * enemy_rate / 10000);
	return(static_cast<int>(std::min<long long>(AdvancedAIRules::Square_Root(square), SURE)));
}

} // namespace AdvancedAIRoles
