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
#include "airctype.h"
#include "_rtti.h"
#include "_rules.h"
#include "builtype.h"
#include "bullettype.h"
#include "infantry.h"
#include "infatype.h"
#include "navalweapon.h"
#include "rules.h"
#include "techtype.h"
#include "unit.h"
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
		&& !weapon->WarheadPtr->IsMindControl && !weapon->WarheadPtr->IsTemporal && !weapon->WarheadPtr->IsParasite && !weapon->WarheadPtr->IsIvanBomb && !weapon->WarheadPtr->IsPsychedelic);
}


// Whether a ship fights by the craft or missiles it launches, as a carrier does.
static bool Is_Launcher(TechnoTypeClass const & type, WeaponTypeClass const * weapon)
{
	return(type.RTTI == RTTI_UNITTYPE && weapon != NULL && weapon->IsSpawner && weapon->Bullet != NULL && weapon->Bullet->IsAntiGround && type.Spawns != NULL && type.SpawnsNumber > 0);
}


// The slot of the weapon that takes others over instead of harming them, or -1.
static int Control_Slot(TechnoTypeClass const & type)
{
	for (int slot = 0; slot < WEAPON_SLOTS; slot++) {
		WeaponTypeClass const * const weapon = type.Get_Weapon(slot)->Weapon;
		if (weapon != NULL && weapon->WarheadPtr != NULL && weapon->WarheadPtr->IsMindControl && weapon->Attack > 0 && !weapon->IsNeverUse) {
			return(slot);
		}
	}
	return(-1);
}


// The strength of those a mind controller takes over in a second, in hundredths. It holds only so many, and has to live with those it got.
static int Control_Rate(TechnoTypeClass const & type, TechnoTypeClass const & target)
{
	constexpr int MOST = 4;
	constexpr int SECONDS = 15;		// How long a fight lasts for each it can hold.

	int const slot = Control_Slot(type);
	if (slot < 0 || target.RTTI == RTTI_BUILDINGTYPE || target.IsImmuneToPsionics || target.Is_Flyer() || target.IsNaval) {
		return(0);
	}
	WeaponTypeClass const & weapon = *type.Get_Weapon(slot)->Weapon;
	return(weapon.WarheadPtr->Versus(target.Armor) > 0.0 ? target.MaxStrength * 100 / SECONDS * std::clamp(weapon.Attack, 1, MOST) : 0);
}


// Whether it blows up a structure it walks up to.
static bool Plants_Bombs(TechnoTypeClass const & type, TechnoTypeClass const & target)
{
	return(type.RTTI == RTTI_INFANTRYTYPE && static_cast<InfantryTypeClass const &>(type).IsBomber && target.RTTI == RTTI_BUILDINGTYPE && static_cast<BuildingTypeClass const &>(target).Can_Plant_C4());
}


// Whether it calls aircraft against a structure.
static bool Calls_Aircraft(TechnoTypeClass const & type, TechnoTypeClass const & target)
{
	WeaponTypeClass const * const weapon = type.Get_Weapon(1)->Weapon;
	return(target.RTTI == RTTI_BUILDINGTYPE && weapon != NULL && weapon->WarheadPtr != NULL && weapon->WarheadPtr->IsAirstrike);
}


// The share of a fight a soldier who can dig in is dug in, in percent. The rest it walks.
constexpr int DUG_IN_SHARE = 50;


// Whether the type fires its weapon for digging in only while it is dug in, or deployed as a vehicle calls it. One that becomes another type then is not meant.
static bool Has_Dug_In_Weapon(TechnoTypeClass const & type)
{
	if (!type.IsDeployFire || type.DeployFireWeapon < 0) {
		return(false);
	}
	if (type.RTTI == RTTI_UNITTYPE) {
		UnitTypeClass const & vehicle = static_cast<UnitTypeClass const &>(type);
		return(vehicle.IsSimpleDeployer && vehicle.ConvertDeploy == NULL);
	}
	return(type.RTTI == RTTI_INFANTRYTYPE && type.UndeployDelay < 0 && static_cast<InfantryTypeClass const &>(type).IsDeployer);
}


static WeaponTypeClass const * Dug_In_Weapon(TechnoTypeClass const & type)
{
	return(Has_Dug_In_Weapon(type) ? type.Get_Weapon(type.DeployFireWeapon)->Weapon : NULL);
}


// Whether it fires only its first weapon as it moves: one with a weapon for digging in, and one with several turrets.
static bool Has_One_Weapon_Walking(TechnoTypeClass const & type)
{
	return((type.RTTI == RTTI_INFANTRYTYPE && type.IsDeployFire) || Has_Dug_In_Weapon(type) || (type.Has_Multiple_Turrets() && !type.IsGattling));
}


ModeType Mode_Of(TechnoClass const & techno)
{
	bool const is_dug_in = techno.RTTI == RTTI_INFANTRY ? static_cast<InfantryClass const &>(techno).Is_Deployed() : techno.RTTI == RTTI_UNIT && static_cast<UnitClass const &>(techno).IsSimpleDeployed;
	return(is_dug_in ? ModeType::DUG_IN : ModeType::EITHER);
}


bool Is_Blast_When_Dug_In(TechnoTypeClass const & type)
{
	WeaponTypeClass const * const weapon = Dug_In_Weapon(type);
	return(weapon != NULL && weapon->IsAreaFire);
}


bool Is_Safe_From_Tanks_Dug_In(TechnoTypeClass const & type)
{
	return(type.RTTI == RTTI_INFANTRYTYPE && type.IsCrushable && !static_cast<InfantryTypeClass const &>(type).IsDeployedCrushable);
}


int Blast_Reach(TechnoTypeClass const & type)
{
	return(Is_Blast_When_Dug_In(type) ? static_cast<int>(Dug_In_Weapon(type)->WarheadPtr->CellSpread) : 0);
}


bool Can_Dig_In(TechnoTypeClass const & type)
{
	return(Does_Damage(Dug_In_Weapon(type)));
}


// The modes a type may fight in when the caller leaves it open. A blast hits friends as well, so nobody counts on it.
static bool Has_Mode(TechnoTypeClass const & type, ModeType mode)
{
	return(mode == ModeType::WALKING || (Can_Dig_In(type) && !Is_Blast_When_Dug_In(type)));
}


// The weapon slot the type uses against something on water, or -1 when it may not fire at it.
static int Slot_Against_Ship(TechnoTypeClass const & type, TechnoTypeClass const & target)
{
	NavalTargetFacts facts;
	facts.IsUnderwater = target.IsUnderwater;
	facts.IsOrganic = target.IsOrganic;
	facts.IsUnnatural = target.IsUnnatural;
	facts.IsHover = target.Speed == SPEED_HOVER;
	return(Naval_Weapon_Choice(type.NavalTargeting, facts));
}


/// <summary>
/// Picks the weapon as TechnoClass::What_Weapon_Should_I_Use does, as far as the types alone settle it.
/// </summary>
WeaponTypeClass const * Weapon_Against(TechnoTypeClass const & type, ModeType mode, TechnoTypeClass const & target)
{
	WeaponTypeClass const * const first = type.Get_Weapon(0)->Weapon;
	WeaponTypeClass const * const second = type.Get_Weapon(1)->Weapon;
	if (Is_Ship(target)) {
		WeaponTypeClass const * const weapon = Slot_Against_Ship(type, target) == 0 ? first : Slot_Against_Ship(type, target) == 1 ? second : NULL;
		return(Does_Damage(weapon) && (weapon->Bullet->IsAntiGround || type.IsNaval) ? weapon : NULL);
	}
	if (type.IsNaval && type.LandTargeting == 1 && !target.Is_Flyer() && !target.IsNaval) {
		return(NULL);
	}
	auto const usable = [&](WeaponTypeClass const * weapon) {
		return(Does_Damage(weapon) && (target.Is_Flyer() ? weapon->Bullet->IsAntiAircraft : weapon->Bullet->IsAntiGround) ? weapon : NULL);
	};
	if (mode == ModeType::DUG_IN) {
		return(usable(Dug_In_Weapon(type)));
	}
	if (Has_One_Weapon_Walking(type)) {
		return(usable(first));
	}
	if (first == NULL || second == NULL || second->IsNeverUse || first->WarheadPtr == NULL || second->WarheadPtr == NULL) {
		return(usable(first));
	}
	bool const is_against_air = second->Bullet != NULL && second->Bullet->IsAntiAircraft && target.Is_Flyer();
	if (type.IsGattling) {
		return(usable(is_against_air ? second : first));
	}
	if (second->WarheadPtr->Versus(target.Armor) == 0.0) {
		return(usable(first));
	}
	bool const is_second = first->WarheadPtr->Versus(target.Armor) == 0.0 || is_against_air || (!target.Is_Flyer() && type.LandTargeting == 2);
	return(usable(is_second ? second : first));
}


// The share of a hit a soldier takes: lying down once it is under fire, or dug in.
static double Cover(WarheadTypeClass const & warhead, TechnoTypeClass const & target, ModeType target_mode)
{
	if (target.RTTI != RTTI_INFANTRYTYPE) {
		return(1.0);
	}
	if (target_mode == ModeType::DUG_IN) {
		return(warhead.DeployedDamage);
	}
	return(static_cast<InfantryTypeClass const &>(target).IsCrawling ? warhead.ProneDamage : 1.0);
}


// What the radiation a weapon leaves does in a second to one who stands somewhere in it.
static int Radiation_Rate(WeaponTypeClass const & weapon, TechnoTypeClass const & target)
{
	if (weapon.RadLevel <= 0 || Rule->RadSiteWarhead == NULL || Rule->RadApplicationDelay <= 0 || target.RTTI == RTTI_BUILDINGTYPE || target.IsImmuneToRadiation || target.Is_Flyer()) {
		return(0);
	}
	// It fades toward the edge and with the time.
	int const level = std::min(weapon.RadLevel, Rule->RadLevelMax) / 3;
	int const hit = static_cast<int>(level * Rule->RadLevelFactor * Rule->RadSiteWarhead->Versus(target.Armor));
	return(hit * 100 * TICKS_PER_SECOND / Rule->RadApplicationDelay);
}


static int Weapon_Rate(WeaponTypeClass const & weapon, TechnoTypeClass const & target, ModeType target_mode)
{
	int const share = static_cast<int>(weapon.WarheadPtr->Versus(target.Armor) * Cover(*weapon.WarheadPtr, target, target_mode) * 100.0);
	int const volley = weapon.Attack * std::max(1, weapon.Burst) * share / 100;
	int const radiation = Radiation_Rate(weapon, target);
	if (volley <= 0) {
		return(radiation);
	}
	int const strength = std::max(1, target.MaxStrength);
	int const volleys = (strength + volley - 1) / volley;
	long long rate = strength * 100LL * TICKS_PER_SECOND / (static_cast<long long>(volleys) * std::max(1, weapon.ROF));

	// A blast over several cells hits several soldiers, and a longer range hits first.
	if (weapon.WarheadPtr->CellSpread >= 1.0f && target.RTTI == RTTI_INFANTRYTYPE) {
		rate = rate * 3 / 2;
	}
	int const range = std::clamp(static_cast<int>(weapon.Range) / CELL_LEPTON_W, 1, 16);
	return(static_cast<int>(std::min(rate * (4 + range) / 10, 1000000LL)) + radiation);
}


// The strength the craft or missiles of a ship take off the target in a second, in hundredths.
static int Launch_Rate(TechnoTypeClass const & type, TechnoTypeClass const & target)
{
	constexpr int FLIGHT_FRAMES = 8 * TICKS_PER_SECOND;

	bool const may_fire = target.IsNaval ? Slot_Against_Ship(type, target) >= 0 : type.LandTargeting != 1;
	if (target.Is_Flyer() || !may_fire || (!Is_Launcher(type, type.Get_Weapon(0)->Weapon) && !Is_Launcher(type, type.Get_Weapon(1)->Weapon))) {
		return(0);
	}
	AircraftTypeClass const & craft = *type.Spawns;
	WeaponTypeClass const * const weapon = craft.Get_Weapon(0)->Weapon;
	int hit = 0;
	if (craft.IsMissileSpawn) {
		RulesClass::RocketTypeStruct const * const rocket = Rule->Rocket_Of(&craft);
		WarheadTypeClass const * const warhead = Rule->Rocket_Warhead(&craft, false);
		hit = rocket != NULL && warhead != NULL ? static_cast<int>(rocket->Damage * warhead->Versus(target.Armor)) : 0;
	} else if (Does_Damage(weapon)) {
		hit = static_cast<int>(weapon->Attack * std::max(1, weapon->Burst) * std::max(1, craft.MaxAmmo) * weapon->WarheadPtr->Versus(target.Armor));
	}
	if (!type.IsNaval) {
		// A missile rarely meets one that moves, and hits from afar before anyone can answer.
		int const range = std::clamp(Ground_Reach(type), 1, 16);
		return(static_cast<int>(std::min(hit * 100LL * type.SpawnsNumber * TICKS_PER_SECOND / (std::max(0, type.SpawnReloadRate) + FLIGHT_FRAMES) * (4 + range) / (target.RTTI == RTTI_BUILDINGTYPE ? 10 : 30), 1000000LL)));
	}
	return(static_cast<int>(std::min(hit * 100LL * type.SpawnsNumber * TICKS_PER_SECOND / (std::max(0, type.SpawnReloadRate) + FLIGHT_FRAMES), 1000000LL)));
}


int Damage_Rate(TechnoTypeClass const & type, TechnoTypeClass const & target, ModeType mode, ModeType target_mode)
{
	if (mode == ModeType::EITHER) {
		int const walking = Damage_Rate(type, target, ModeType::WALKING, target_mode);
		if (!Has_Mode(type, ModeType::DUG_IN)) {
			return(walking);
		}
		int const dug_in = Damage_Rate(type, target, ModeType::DUG_IN, target_mode);
		return(std::max(walking, (walking * (100 - DUG_IN_SHARE) + dug_in * DUG_IN_SHARE) / 100));
	}
	if (target_mode == ModeType::EITHER) {
		int const walking = Damage_Rate(type, target, mode, ModeType::WALKING);
		return(Has_Mode(target, ModeType::DUG_IN) ? (walking * (100 - DUG_IN_SHARE) + Damage_Rate(type, target, mode, ModeType::DUG_IN) * DUG_IN_SHARE) / 100 : walking);
	}
	WeaponTypeClass const * const weapon = Weapon_Against(type, mode, target);
	int rate = weapon != NULL ? Weapon_Rate(*weapon, target, target_mode) : Launch_Rate(type, target);
	// A tank also drives over soldiers, about one every eight seconds.
	bool const is_crushable = target.RTTI == RTTI_INFANTRYTYPE && target.IsCrushable && (target_mode != ModeType::DUG_IN || static_cast<InfantryTypeClass const &>(target).IsDeployedCrushable);
	if (rate > 0 && type.IsCrusher && is_crushable) {
		rate += target.MaxStrength * 100 / 8;
	}
	if (Plants_Bombs(type, target)) {
		rate = std::max(rate, target.MaxStrength * 100 / 12);
	}
	if (Calls_Aircraft(type, target)) {
		rate = std::max(rate, target.MaxStrength * 100 / 25);
	}
	return(std::max(rate, Control_Rate(type, target)));
}


// Hands each weapon the type fires in one of the modes to a function.
template<typename F>
static void For_Each_Weapon(TechnoTypeClass const & type, ModeType mode, F && fn)
{
	if (mode != ModeType::DUG_IN) {
		int const slots = Has_One_Weapon_Walking(type) ? 1 : WEAPON_SLOTS;
		for (int slot = 0; slot < slots; slot++) {
			WeaponTypeClass const * const weapon = type.Get_Weapon(slot)->Weapon;
			if (Does_Damage(weapon)) {
				fn(*weapon);
			}
		}
	}
	if (mode != ModeType::WALKING && Has_Mode(type, ModeType::DUG_IN)) {
		fn(*Dug_In_Weapon(type));
	}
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
		if (soldier.IsEngineer || soldier.IsAgent || soldier.IsThief || soldier.IsVehicleThief || soldier.IsIvan || soldier.IsCivilian) {
			return(false);
		}
	}
	bool has_weapon = false;
	For_Each_Weapon(type, ModeType::EITHER, [&](WeaponTypeClass const &) { has_weapon = true; });
	return(has_weapon || Is_Launcher(type, type.Get_Weapon(0)->Weapon) || Control_Slot(type) >= 0);
}


bool Is_Champion(TechnoTypeClass const & type)
{
	return(type.BuildLimit == 1 && type.RTTI != RTTI_BUILDINGTYPE);
}


bool Crosses_Water(TechnoTypeClass const & type)
{
	return(type.MZone == MZONE_AMPHIBIOUS || type.MZone == MZONE_AMPHIBIOUS_CRUSHER || type.MZone == MZONE_AMPHIBIOUS_DESTROYER);
}


bool Harms_Structures(TechnoTypeClass const & type)
{
	bool does_harm = Is_Launcher(type, type.Get_Weapon(0)->Weapon);
	For_Each_Weapon(type, ModeType::EITHER, [&](WeaponTypeClass const & weapon) {
		does_harm |= weapon.Bullet->IsAntiGround && (weapon.WarheadPtr->Versus(ARMOR_WOOD) > 0.0 || weapon.WarheadPtr->Versus(ARMOR_STEEL) > 0.0 || weapon.WarheadPtr->Versus(ARMOR_CONCRETE) > 0.0);
	});
	return(does_harm);
}


bool Is_Ship(TechnoTypeClass const & type)
{
	return(type.IsNaval && type.RTTI != RTTI_BUILDINGTYPE && (!Crosses_Water(type) || type.Max_Passengers() > 0));
}


bool Is_Biter(TechnoTypeClass const & type)
{
	if (type.RTTI != RTTI_INFANTRYTYPE || type.MaxSpeed <= 0) {
		return(false);
	}
	WeaponTypeClass const * const weapon = type.Get_Weapon(0)->Weapon;
	return(weapon != NULL && weapon->WarheadPtr != NULL && weapon->Attack > 0 && weapon->IsLimboLaunch && weapon->WarheadPtr->IsParasite && weapon->WarheadPtr->Versus(ARMOR_NONE) > 0);
}


int Hunter_Value(TechnoTypeClass const & type)
{
	for (int index = 0; index < InfantryTypes.Count(); index++) {
		InfantryTypeClass const & prey = *InfantryTypes[index];
		if (prey.IsEngineer) {
			// A bite kills at once.
			long long const rate = Is_Biter(type) ? prey.MaxStrength * 100LL : Is_Fighter(type) ? Damage_Rate(type, prey, ModeType::WALKING) : 0;
			return(static_cast<int>(rate * static_cast<int>(type.MaxSpeed) / (type.Raw_Cost() + 100)));
		}
	}
	return(0);
}


// The part of its damage the type's best weapon keeps against an armor, in percent, 0 for a weapon that cannot hit the ground.
static int Best_Share(TechnoTypeClass const & type, ArmorType armor)
{
	int best = 0;
	For_Each_Weapon(type, ModeType::EITHER, [&](WeaponTypeClass const & weapon) {
		if (weapon.Bullet->IsAntiGround) {
			best = std::max(best, static_cast<int>(weapon.WarheadPtr->Versus(armor) * 100.0));
		}
	});
	return(best);
}


int Ground_Reach(TechnoTypeClass const & type, ModeType mode)
{
	int reach = 0;
	For_Each_Weapon(type, mode, [&](WeaponTypeClass const & weapon) {
		if (weapon.Bullet->IsAntiGround) {
			reach = std::max(reach, static_cast<int>(weapon.Range) / CELL_LEPTON_W);
		}
	});
	for (int slot = 0; slot < WEAPON_SLOTS; slot++) {
		WeaponTypeClass const * const weapon = type.Get_Weapon(slot)->Weapon;
		reach = Is_Launcher(type, weapon) ? std::max(reach, static_cast<int>(weapon->Range) / CELL_LEPTON_W) : reach;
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

		case RoleType::ANTI_AIR: {
			bool is_against_air = false;
			For_Each_Weapon(type, ModeType::EITHER, [&](WeaponTypeClass const & weapon) { is_against_air |= weapon.Bullet->IsAntiAircraft; });
			return(is_against_air);
		}

		case RoleType::SIEGE:
			return(Ground_Reach(type) >= SIEGE_REACH);

		case RoleType::RAIDER:
			return(static_cast<int>(type.MaxSpeed) >= RAIDER_SPEED);

		default:
			return(false);
	}
}


void Add_Force(ForceList & force, TechnoTypeClass const & type, int amount, ModeType mode)
{
	auto const found = std::find_if(force.begin(), force.end(), [&](ForceType const & entry) { return(entry.Type == &type && entry.Mode == mode); });
	if (found != force.end()) {
		found->Amount += amount;
	} else {
		force.push_back({&type, mode, amount});
	}
}


int Trade_Value(TechnoTypeClass const & type, ForceList const & enemies)
{
	constexpr int BEST_TRADE = 400;
	// What has nothing in sight to shoot at a flyer will not stay so: few flyers return their price.
	int const free_trade = type.Is_Flyer() ? 100 : BEST_TRADE;
	long long const price = std::max(1, type.Raw_Cost());
	long long sum = 0;
	long long weight = 0;
	for (ForceType const & enemy : enemies) {
		long long const enemy_price = std::max(1, enemy.Type->Raw_Cost());
		long long const share = enemy.Amount * enemy_price / (enemy.Type->RTTI == RTTI_BUILDINGTYPE && !enemy.Type->Get_Weapon(0)->Weapon ? 4 : 1);
		if (share <= 0) {
			continue;
		}
		long long const kills = Damage_Rate(type, *enemy.Type, ModeType::EITHER, enemy.Mode);
		long long const losses = Damage_Rate(*enemy.Type, type, enemy.Mode);
		long long trade = kills > 0 ? free_trade : 0;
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
			sum += static_cast<long long>(Damage_Rate(*entry.Type, *target.Type, entry.Mode, target.Mode)) * target.Amount * target.Type->MaxStrength / 100;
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
