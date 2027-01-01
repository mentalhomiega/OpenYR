/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
// Parts adapted from Phobos (https://github.com/Phobos-developers/Phobos), GPL-3.0-only.

#include "always.h"

#include "warheadeffects.h"

#include "_map.h"
#include "_rules.h"
#include "anim.h"
#include "animtype.h"
#include "autotest.h"
#include "building.h"
#include "builtype.h"
#include "bullet.h"
#include "capture.h"
#include "ccini.h"
#include "ccrand.h"
#include "cell.h"
#include "combat.h"
#include "crit.h"
#include "foot.h"
#include "globals.h"
#include "house.h"
#include "houstype.h"
#include "infantry.h"
#include "inline.h"
#include "phobosobject.h"
#include "phobostarget.h"
#include "rules.h"
#include "scenario.h"
#include "session.h"
#include "simmath.h"
#include "techno.h"
#include "techtype.h"
#include "unittype.h"
#include "voc.h"
#include "warhead.h"
#include "warheadhit.h"
#include "warheadrules.h"
#include "watchview.h"

#include <array>
#include <cmath>
#include <cstdio>
#include <optional>
#include <vector>


void WarheadEffectKeys::Read(CCINIClass const & ini, char const * section)
{
	KeyTable::Read(*this, ini, section);
	Convert.Read(ini, section, PhobosRules::HOUSE_ALL);

	// The entries count up from 0 to the first one without a Type, and the key without a number stands in for entry 0.
	std::vector<int> types;
	std::vector<int> weights;
	for (int index = 0; ; index++) {
		char type_key[40];
		char weight_key[40];
		std::snprintf(type_key, sizeof(type_key), "SpawnsCrate%d.Type", index);
		std::snprintf(weight_key, sizeof(weight_key), "SpawnsCrate%d.Weight", index);
		char const * const type = index == 0 && !ini.Is_Present(section, type_key) ? "SpawnsCrate.Type" : type_key;
		char const * const weight = index == 0 && !ini.Is_Present(section, weight_key) ? "SpawnsCrate.Weight" : weight_key;
		if (!ini.Is_Present(section, type)) {
			break;
		}
		types.push_back(ini.Get_CrateType(section, type, CRATE_MONEY));
		weights.push_back(ini.Get_Int(section, weight, 1));
	}
	if (!types.empty()) {
		CrateTypes = types;
		CrateWeights = weights;
	}
}


void WarheadEffectKeys::Compute_CRC(CRCEngine & crc) const
{
	KeyTable::Compute_CRC(*this, crc);
	Convert.Compute_CRC(crc);
	for (size_t index = 0; index < CrateTypes.size(); index++) {
		crc(CrateTypes[index]);
		crc(CrateWeights[index]);
	}
}


bool WarheadEffectKeys::Acts_On_Targets(void) const
{
	return(IsChangeOwner || Convert.Is_Set() || IsSell || IsUndeploy || Ammo != 0 || IsReverseEngineer || ReturnWarhead != nullptr
		|| TransportLevel > 0 || IsTaunt || IsSetOffBombs);
}


namespace {

// The houses whose shroud follows what happens in the game. A computer house has none.
template<class BODY>
void For_Each_Viewing_House(BODY && body)
{
	for (int index = 0; index < Houses.Count(); index++) {
		if (Houses[index]->Is_Player_View() && !Houses[index]->IsDefeated) {
			body(Houses[index]);
		}
	}
}


// Covers the cells around the burst for every enemy of the house, or the whole map below zero. An enemy with a working spy
// satellite keeps its view.
void Create_Shroud(Coord const & where, int range, HouseClass const * house)
{
	For_Each_Viewing_House([&](HouseClass * enemy) {
		if (house->Is_Ally(enemy) || enemy->IsSpySatActive) {
			return;
		}
		AUTOTEST_LOG("warhead shroud of range %d for %s\n", range, enemy->Class->Name());
		if (range < 0) {
			Map.Shroud_The_Map(enemy);
			return;
		}
		Cell const center = where.As_Cell();
		double const reach = range + 0.5;
		for (int y = -range; y <= range; y++) {
			for (int x = -range; x <= range; x++) {
				Cell const cell = center + Cell(x, y);
				if (x * x + y * y > reach * reach || !Map.In_Radar(cell)) {
					continue;
				}
				Map.Shroud_Cell(cell, enemy);
				Map[cell].IsFogMapped.Clear(enemy);
				Map[cell].IsFogVisible.Clear(enemy);
			}
		}
		enemy->IsVisionary = false;
		if (Is_View_House(enemy)) {
			Map.Complete_Radar_Refresh();
			Map.Flag_To_Redraw(GS_REDRAW_ALL);
		}
	});
}


// Uncovers the cells around the burst for the house and its allies, or the whole map for the house alone below zero.
void Reveal_Around(Coord const & where, int range, HouseClass * house)
{
	if (range < 0) {
		AUTOTEST_LOG("warhead reveals the map for %s\n", house->Class->Name());
		Map.Reveal_The_Map(house);
		return;
	}
	For_Each_Viewing_House([&](HouseClass * viewer) {
		if ((viewer == house || house->Is_Ally(viewer)) && !viewer->IsVisionary) {
			AUTOTEST_LOG("warhead reveals range %d for %s\n", range, viewer->Class->Name());
			Map.Sight_From(where, range, viewer, false, false, false, true);
		}
	});
}


void Spawn_Crate(WarheadEffectKeys const & keys, Coord const & where)
{
	int const index = PhobosRules::Dice_Index(keys.CrateWeights, Random_Double(0.0, 1.0));
	if (index >= 0 && index < (int)keys.CrateTypes.size()) {
		bool const placed = Map.Place_Crate(where.As_Cell(), keys.CrateTypes[index]);
		AUTOTEST_LOG("warhead crate %d at %d,%d placed %d\n", keys.CrateTypes[index], where.As_Cell().X, where.As_Cell().Y, (int)placed);
	}
}


// Hands the object to the house. An object under mind control stays where it is, unless the same warhead frees it first.
void Change_Owner(WarheadTypeClass const * warhead, TechnoClass * target, HouseClass * house)
{
	WarheadEffectKeys const & keys = warhead->Effects;
	if (warhead->IsRemoveMindControl && target->MindControlledBy != NULL && target->MindControlledBy->CaptureManager) {
		target->MindControlledBy->CaptureManager->Free_Unit(target, warhead->Is_Mind_Control_Removal_Silent(false));
		house = target->House;
	}
	if (house == NULL || target->Is_Mind_Controlled() || target->MindControlledByHouse != NULL
		|| (keys.IsOwnerMindControl && target->Is_Immune_To_Psionics())) {
		return;
	}
	target->Set_Owning_House(house, true);
	AUTOTEST_LOG("warhead %s gives %s to %s\n", warhead->Name(), target->TClass->Name(), target->House->Class->Name());
	if (keys.IsOwnerMindControl) {
		target->IsPermaControlled = true;
		if (keys.OwnerAnim != nullptr) {
			Attach_Control_Ring(target, keys.OwnerAnim);
		}
	}
}


// The direction, out of 16, in which armed enemies near the structure cost the most, with those beside that direction counted
// for less. Without any the direction is random.
int Costliest_Direction(BuildingClass const * building)
{
	constexpr int REACH = 20 * CELL_LEPTON_W;
	std::array<int, 16> costs{};
	Coord const center = building->Center_Coord();
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass const * const techno = Technos[index];
		if (!techno->IsActive || techno->IsInLimbo || techno->Strength <= 0 || techno->In_Air() || building->House->Is_Ally(techno->House)
			|| !techno->Is_Weapon_Equipped() || (techno->Center_Coord() - center).Gamemd_Length() > REACH) {
			continue;
		}
		costs[building->Direction(techno).Round_To_16() % 16] += techno->TClass->Cost;
	}
	int const direction = WarheadRules::Heaviest_Direction(costs);
	return(direction >= 0 ? direction : Random_Pick(0, 15));
}


// Sells the structure, or packs it up into its vehicle, which then drives away from the enemies with BuildingUndeploy.Leave.
void Sell_Or_Undeploy(WarheadEffectKeys const & keys, BuildingClass * building)
{
	if (keys.IsSell) {
		if (keys.IsSellForced || (building->Can_Demolish() && !building->Class->Is_Single_Cell_Vehicle())) {
			building->Assign_Archive_Target(NULL);
			building->Sell_Back(1);
			AUTOTEST_LOG("warhead sells %s\n", building->Class->Name());
		}
		return;
	}

	BuildingTypeClass const * const type = building->Class;
	if (building->Mission == MISSION_CONSTRUCTION || building->Mission == MISSION_DECONSTRUCTION || type->UndeploysInto == NULL
		|| (type->IsConstructionYard && !Scen->Is_MCV_Redeploy_Allowed())) {
		return;
	}

	Cell cell = building->Get_Cell();
	int const width = type->Width();
	int const height = type->Height(false);
	if (width > 2 || height > 2) {
		cell += Cell(1, 1);
	}
	if (keys.IsUndeployLeaving) {
		constexpr int DISTANCE = 14;
		double const radian = -((Costliest_Direction(building) - 4) / 16.0 * 2.0 * M_PI);
		cell.X -= (short)(DISTANCE * Sim_Cos(radian));
		cell.Y += (short)(DISTANCE * Sim_Sin(radian));
		Cell const open = Map.Nearby_Location(cell, type->UndeploysInto->Speed, -1, type->UndeploysInto->MZone, false,
			Point2D(width + 2, height + 2), false, false, false, false);
		if (open != CELL_NONE) {
			cell = open;
		}
	}
	if (Map.In_Radar(cell)) {
		building->Assign_Archive_Target(&Map[cell]);
	}
	building->Sell_Back(1);
	AUTOTEST_LOG("warhead packs up %s for %d,%d\n", type->Name(), cell.X, cell.Y);
}


void Return_Warhead(WarheadBurst const & burst, TechnoClass * target, double roll)
{
	WarheadEffectKeys const & keys = burst.Warhead->Effects;
	if (keys.ReturnChance < roll || (burst.House != NULL && !Phobos_House_Allowed(keys.ReturnHouses.Flags, burst.House, target->House))
		|| !Phobos_Cell_Allowed(target->Get_Cell_Ptr(), keys.ReturnTargets.Flags, false) || !Phobos_Techno_Allowed(target, keys.ReturnTargets.Flags)) {
		return;
	}
	AUTOTEST_LOG("warhead %s returns %s from %s to %s\n", burst.Warhead->Name(), keys.ReturnWarhead->Name(), target->TClass->Name(), burst.Firer->TClass->Name());
	if (keys.IsReturnFull) {
		Detonate_Warhead_At(burst.Firer->Center_Coord(), burst.Firer, keys.ReturnWarhead, keys.ReturnDamage, target, target->House, true, false);
	} else {
		int damage = keys.ReturnDamage;
		burst.Firer->Take_Damage(damage, 0, keys.ReturnWarhead, target, false, false, target->House);
	}
}


int Transport_Protection(TechnoClass const * techno)
{
	return(techno->TClass->WarheadVictim.TransportLevel.value_or(Rule->WarheadDefault.Combat.TransportLevel));
}


// Hurts one passenger picked at random, or every one with PenetratesTransport.DamageAll, when the warhead gets through the
// protection of the transport and of the passenger.
void Hurt_Passengers(WarheadBurst const & burst, TechnoClass * transport, int distance)
{
	WarheadEffectKeys const & keys = burst.Warhead->Effects;
	WarheadVictimKeys const & victim = transport->TClass->WarheadVictim;
	if (!transport->Cargo.Is_Something_Attached() || keys.TransportLevel <= Transport_Protection(transport)) {
		return;
	}
	double const pass_through = keys.TransportPassThrough * victim.TransportPassThroughMultiplier;
	if (pass_through < 1.0 && Random_Double(0.0, 1.0) > pass_through) {
		return;
	}
	double const fatal_rate = keys.TransportFatalRate * victim.TransportFatalRateMultiplier;
	bool const fatal = fatal_rate > 0.0 && Random_Double(0.0, 1.0) <= fatal_rate;
	Coord const where = transport->Center_Coord();
	if (distance < 0) {
		distance = (burst.Where - where).Gamemd_Length();
	}

	std::vector<FootClass *> passengers;
	transport->Cargo.For_Each_Attached([&](FootClass * passenger) {passengers.push_back(passenger);});
	FootClass * const gunner = passengers.front();
	if (!keys.IsTransportDamageAll) {
		passengers = {passengers[Random_Pick(0, (int)passengers.size() - 1)]};
	}

	int const share = (int)std::ceil(burst.Damage * keys.TransportDamageMultiplier * victim.TransportDamageMultiplier);
	bool gunner_lost = false;
	for (FootClass * const passenger : passengers) {
		if (keys.TransportLevel <= Transport_Protection(passenger)) {
			continue;
		}
		passenger->Set_Coord(transport->PositionCoord);
		int damage = fatal ? passenger->TClass->MaxStrength : share;
		ResultType const result = passenger->Take_Damage(damage, distance, burst.Warhead, burst.Firer, fatal, true, burst.House);
		AUTOTEST_LOG("warhead %s hurts %s in %s, fatal %d, left %d\n", burst.Warhead->Name(), passenger->TClass->Name(), transport->TClass->Name(), (int)fatal, (int)passenger->Strength);
		if (result == RESULT_DESTROYED) {
			transport->Cargo.Detach(passenger);
			if (passenger == gunner && transport->TClass->IsGunner) {
				transport->Remove_Gunner(passenger);
				gunner_lost = true;
			}
		}
	}

	if (transport->Cargo.Is_Something_Attached()) {
		if (gunner_lost) {
			transport->Receive_Gunner(transport->Cargo.Attached_Object());
		}
	} else if (keys.TransportCleanSound.Voc != VOC_NONE) {
		Sound_Effect((VocType)keys.TransportCleanSound.Voc, where);
	}
}


// Makes the time bomb on the object go off at once, or as soon as the object is back on the map.
void Set_Off_Bomb(WarheadEffectKeys const & keys, TechnoClass * carrier, TechnoClass const * firer)
{
	TechnoClass const * const planter = carrier->BombOwner;
	if (carrier->BombDetonateFrame == -1 || (keys.IsSetOffOwnOnly && (firer == NULL || planter != firer))
		|| (keys.SetOffPlanters.Count() > 0 && (planter == NULL || !keys.SetOffPlanters.Is_In_List(planter->TClass)))) {
		return;
	}
	carrier->BombDetonateFrame = Frame;
	carrier->IsDeathBomb = false;
	AUTOTEST_LOG("warhead sets off the bomb on %s\n", carrier->TClass->Name());
}


void Set_Off_Bombs(WarheadEffectKeys const & keys, TechnoClass * target, TechnoClass const * firer)
{
	Set_Off_Bomb(keys, target, firer);
	if (keys.IsSetOffInTransports) {
		target->Cargo.For_Each_Attached([&](FootClass * passenger) {Set_Off_Bomb(keys, passenger, firer);});
	}
	if (keys.IsSetOffInGarrisons && target->RTTI == RTTI_BUILDING) {
		DynamicVectorClass<InfantryClass *> const & occupants = ((BuildingClass *)target)->Occupants;
		for (int index = 0; index < occupants.Count(); index++) {
			Set_Off_Bomb(keys, occupants[index], firer);
		}
	}
	if (keys.IsSetOffOnParasites && target->ParasiteEatingMe != NULL) {
		Set_Off_Bomb(keys, target->ParasiteEatingMe, firer);
	}
}


void Change_Ammo(TechnoClass * target, int change)
{
	target->Ammo = WarheadRules::Changed_Ammo(target->Ammo, change, target->TClass->MaxAmmo);
	AUTOTEST_LOG("warhead leaves %s %d ammo\n", target->TClass->Name(), (int)target->Ammo);
}


// The rolls that every object in one burst shares; an empty one is made again for each object.
struct SharedRolls
{
	double CritChance = 0.0;
	bool HasCrits = false;
	std::optional<double> Crit;
	std::optional<double> Return;
};


/// <summary>
/// The effects of a warhead on one object: those that change its owner or type come first, and the critical hit that may
/// destroy it last.
/// </summary>
/// <returns>bool; Did a critical hit land?</returns>
bool Affect_Target(WarheadBurst burst, TechnoClass * target, SharedRolls const & rolls, int distance)
{
	WarheadTypeClass const * const warhead = burst.Warhead;
	WarheadEffectKeys const & keys = warhead->Effects;
	if (!target->IsActive || target->IsInLimbo || target->Strength <= 0 || target->IsBeingWarpedOut
		|| !Warhead_Affects_House(warhead, target, burst.House) || !Warhead_Accepts_Target(warhead, target, burst.Firer)
		|| (warhead->IsEffectsRequireVerses && (!Warhead_Reaches_Height(warhead, target) || warhead->Versus(target->TClass->Armor) == 0.0))) {
		return(false);
	}

	if (keys.Acts_On_Targets()) {
		if (keys.IsChangeOwner) {
			Change_Owner(warhead, target, burst.House);
		}
		if (keys.Convert.Is_Set() && target->Is_Foot()) {
			keys.Convert.Apply_To((FootClass *)target, burst.House);
		}
		if ((keys.IsSell || keys.IsUndeploy) && target->RTTI == RTTI_BUILDING) {
			Sell_Or_Undeploy(keys, (BuildingClass *)target);
			if (!target->IsActive) {
				return(false);
			}
		}
		if (keys.Ammo != 0) {
			Change_Ammo(target, keys.Ammo);
		}
		if (keys.IsReverseEngineer && burst.House != NULL && !burst.House->Class->IsMultiplayPassive) {
			burst.House->Reverse_Engineer(target->TClass);
		}
		if (keys.ReturnWarhead != nullptr && burst.Firer != NULL) {
			Return_Warhead(burst, target, rolls.Return ? *rolls.Return : Random_Double(0.0, 1.0));
		}
		if (keys.TransportLevel > 0 && burst.Damage != 0 && target->IsActive) {
			Hurt_Passengers(burst, target, distance);
		}
		if (keys.IsTaunt && burst.Firer != NULL && burst.Firer->IsActive) {
			target->Override_Mission(MISSION_ATTACK, burst.Firer, NULL);
		}
		if (keys.IsSetOffBombs) {
			Set_Off_Bombs(keys, target, burst.Firer);
		}
		if (!target->IsActive || target->IsInLimbo) {
			return(false);
		}
	}

	if (warhead->Has_Shield_Modifiers()) {
		target->Shield.Apply_Modifiers(target, warhead);
	}
	if (warhead->EffectAttach.Is_Set()) {
		target->AttachedEffects.Phobos.Apply_Hit(target, warhead->EffectAttach, burst.Firer, burst.House, warhead);
	}
	// An attached effect's ExpireWeapon can have removed the object.
	if (!rolls.HasCrits || !target->IsActive || target->IsInLimbo || Crit_In_Progress(warhead)) {
		return(false);
	}
	return(Apply_Critical_Hit(burst, target, rolls.CritChance, rolls.Crit ? *rolls.Crit : Random_Double(0.0, 1.0)));
}


bool Is_In_Spread(WarheadTypeClass const * warhead, Coord where, Coord const & blast, double reach)
{
	if (warhead->Keys.IsCylinder) {
		where.Z = blast.Z;
	}
	return((double)where.Distance_Squared(blast) <= reach * reach);
}


// The objects a burst can reach: every one in the CellSpread of its warhead, or without CellSpread only its target, within 64
// leptons of it.
std::vector<TechnoClass *> Burst_Targets(WarheadBurst const & burst)
{
	std::vector<TechnoClass *> targets;
	WarheadTypeClass const * const warhead = burst.Warhead;
	if (warhead->CellSpread > 0) {
		double const reach = (double)warhead->CellSpread * CELL_LEPTON_W;
		for (int index = 0; index < Technos.Count(); index++) {
			TechnoClass * const techno = Technos[index];
			if (techno->IsActive && !techno->IsInLimbo && techno->Strength > 0 && Is_In_Spread(warhead, techno->Center_Coord(), burst.Where, reach)) {
				targets.push_back(techno);
			}
		}
	} else if (burst.Target != NULL && burst.Target->As_TechnoClass() != NULL) {
		TechnoClass * const techno = burst.Target->As_TechnoClass();
		if (techno->Center_Coord().Distance_Squared(burst.Where) <= 64 * 64) {
			targets.push_back(techno);
		}
	}
	return(targets);
}


bool Is_Per_Target_At_Burst(WarheadTypeClass const * warhead)
{
	return(warhead->Effects.IsPerTargetAtBurst.value_or(Rule->WarheadDefault.Combat.IsPerTargetAtBurst));
}


bool Has_Target_Effects(WarheadTypeClass const * warhead)
{
	return(warhead->Effects.Acts_On_Targets() || warhead->Crit.Can_Crit() || warhead->EffectAttach.Is_Set() || warhead->Has_Shield_Modifiers());
}


// The critical hit chance, and whether the projectile can deal one at all.
SharedRolls Crit_Rolls(WarheadBurst const & burst)
{
	SharedRolls rolls;
	rolls.CritChance = Crit_Chance(burst.Warhead, burst.Firer);
	rolls.HasCrits = rolls.CritChance > 0.0
		&& !(burst.IsIntercepted && PhobosRules::Set_Or(burst.Warhead->Crit.SuppressWhenIntercepted, Rule->IsCritSuppressWhenIntercepted));
	return(rolls);
}


/// <summary>
/// Applies the effects of the warhead to each object it reaches, before its own damage. One roll decides the critical hits of
/// every object and one the returned warheads, unless the warhead rolls for each object. A warhead without these effects makes
/// no roll.
/// </summary>
/// <returns>bool; Did a critical hit land on any object, so that Crit.AnimList takes over the blast animation?</returns>
bool Affect_Targets(WarheadBurst const & burst)
{
	WarheadTypeClass const * const warhead = burst.Warhead;
	SharedRolls rolls = Crit_Rolls(burst);
	if (rolls.CritChance > 0.0) {
		if (!PhobosRules::Set_Or(warhead->Crit.ApplyChancePerTarget, Rule->IsCritApplyChancePerTarget)) {
			rolls.Crit = Random_Double(0.0, 1.0);
		}
		Play_Crit_Chance_Anim(burst);
	}
	if (warhead->Effects.ReturnWarhead != nullptr && !warhead->Effects.IsReturnChancePerTarget.value_or(Rule->WarheadDefault.Combat.IsReturnChancePerTarget)) {
		rolls.Return = Random_Double(0.0, 1.0);
	}

	bool landed = false;
	for (TechnoClass * const target : Burst_Targets(burst)) {
		landed = Affect_Target(burst, target, rolls, -1) || landed;
	}
	return(landed);
}

}


bool Has_Burst_Effects(WarheadTypeClass const * warhead)
{
	return(warhead->Effects.Acts_On_Place() || warhead->TransactMoney != 0 || !warhead->LaunchSW.empty() || Has_Target_Effects(warhead));
}


bool Apply_Burst_Effects(WarheadBurst const & burst)
{
	WarheadTypeClass const * const warhead = burst.Warhead;
	WarheadEffectKeys const & keys = warhead->Effects;
	if (burst.House != NULL) {
		if (keys.GapRange != 0) {
			Create_Shroud(burst.Where, keys.GapRange, burst.House);
		}
		if (keys.RevealRange != 0) {
			Reveal_Around(burst.Where, keys.RevealRange, burst.House);
		}
		warhead->Transact_Money(burst.Where, burst.House, burst.Firer);
		if (!keys.CrateTypes.empty()) {
			Spawn_Crate(keys, burst.Where);
		}
		if (!warhead->LaunchSW.empty()) {
			warhead->Launch_Super_Weapons(burst.Where, burst.House);
		}
	}
	return(Has_Target_Effects(warhead) && Is_Per_Target_At_Burst(warhead) && Affect_Targets(burst));
}


void Apply_Effects_With_Damage(WarheadTypeClass const * warhead, TechnoClass * target, int damage, int distance, TechnoClass * firer, HouseClass * house)
{
	if (damage == 0 || !Has_Target_Effects(warhead) || Is_Per_Target_At_Burst(warhead)) {
		return;
	}
	WarheadBurst burst;
	burst.Warhead = warhead;
	burst.Where = target->Center_Coord();
	burst.Damage = damage;
	burst.Firer = firer;
	burst.House = firer != NULL ? firer->House : house;
	Affect_Target(burst, target, Crit_Rolls(burst), distance);
}
