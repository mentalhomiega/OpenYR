/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "shield.h"

#include "anim.h"
#include "autotest.h"
#include "building.h"
#include "combat.h"
#include "crc.h"
#include "dbgprint.h"
#include "globals.h"
#include "house.h"
#include "ovrlight.h"
#include "rules.h"
#include "savestream.h"
#include "scenario.h"
#include "techno.h"
#include "techtype.h"
#include "warhead.h"
#include "warheadrules.h"
#include "weapon.h"

#include <algorithm>


namespace {

// Whether a warhead's Shield.*.Types list, or Shield.AffectTypes when that list is empty, allows a shield type.
bool Shield_Types_Allow(std::vector<int> const & types, std::vector<int> const & affect_types, int type)
{
	std::vector<int> const & list = types.empty() ? affect_types : types;
	return(list.empty() || std::find(list.begin(), list.end(), type) != list.end());
}


// Whether the warhead does anything to the object's owner, judged by its AffectsAllies, AffectsOwner and AffectsEnemies.
bool Warhead_Affects_House(WarheadTypeClass const * warhead, TechnoClass const * owner, HouseClass const * attacker)
{
	if (attacker == NULL) {
		return(true);
	}
	bool const allied = owner->House->Is_Ally(attacker);
	if (WarheadRules::Warhead_Spares_House(owner->House == attacker, allied, warhead->IsAffectsOwner, warhead->IsAffectsAllies)) {
		return(false);
	}
	return(warhead->IsAffectsEnemies || allied);
}


// One entry of an animation list at random from the sync generator, played at the object's centre.
void Play_Random_Anim(TypeList<AnimTypeClass const *> const & anims, TechnoClass const * owner)
{
	if (anims.Count() > 0) {
		new AnimClass(anims[Scen->RandomNumber(0, anims.Count() - 1)], owner->Center_Coord());
	}
}


// The armor multiplier of the object for ApplyArmorMult: its house's for its kind, its ArmorBias, its attached effects
// and its veteran armor.
double Damage_Armor_Multiplier(TechnoClass const * owner)
{
	double multiplier = owner->House->Country_Armor_Multiplier(owner->TClass) * owner->ArmorBias * owner->AttachedEffects.Armor_Multiplier();
	if (owner->Has_Ability(ABILITY_STRONGER)) {
		multiplier *= Rule->VeteranArmor;
	}
	return(multiplier);
}

}


void ShieldClass::Init(TechnoTypeClass const * type)
{
	*this = ShieldClass();
	ShieldTypeClass const * const shield = type != NULL ? Shield_Type(type->ShieldType) : nullptr;
	if (shield != nullptr && shield->Strength > 0) {
		TypeIndex = type->ShieldType;
		Strength = shield->Initial_Strength();
	}
}


void ShieldClass::Serialize(SaveStreamClass & stream)
{
	stream.Serialize(TypeIndex);
	stream.Serialize(Strength);
	stream.Serialize(IsOnline);
	stream.Serialize(IsHealingEnabled);
	stream.Serialize(RespawnTimer);
	stream.Serialize(HealTimer);
	stream.Serialize(RespawnCombatTimer);
	stream.Serialize(HealCombatTimer);
}


// An object without a shield adds nothing, so games without shield types keep their sync values.
void ShieldClass::Compute_CRC(CRCEngine & crc) const
{
	if (TypeIndex < 0) {
		return;
	}
	crc(TypeIndex);
	crc(Strength);
}


/// <summary>
/// Whether a warhead's damage goes past the shield to the object: under Shield.Penetrate, or for a Psychedelic warhead
/// unless the shield type is ImmuneToBerserk, and only for a shield type its Shield.Penetrate.Types (or
/// Shield.AffectTypes) list allows.
/// </summary>
bool ShieldClass::Is_Penetrated_By(WarheadTypeClass const * warhead) const
{
	ShieldTypeClass const * const type = Type();
	if (warhead == NULL || type == nullptr || !Shield_Types_Allow(warhead->ShieldPenetrateTypes, warhead->ShieldAffectTypes, TypeIndex)) {
		return(false);
	}
	if (warhead->IsPsychedelic) {
		return(!type->IsImmuneToBerserk);
	}
	return(warhead->IsShieldPenetrate);
}


ArmorType ShieldClass::Armor_On(TechnoTypeClass const * type) const
{
	ShieldTypeClass const * const shield = Type();
	return(shield != nullptr ? shield->Armor_On(type) : type->Armor);
}


/// <summary>
/// Lets an active shield take its share of a hit that is not forced, and returns the damage the object then takes,
/// before its own armor. Sets taken_whole when the shield left the object nothing. A shield does not stop a hit on an
/// object under the Iron Curtain, being warped out, hit by its own type of the same owner while TypeImmune, or a warhead
/// that penetrates it.
/// </summary>
int ShieldClass::Absorb(TechnoClass * owner, int damage, int distance, WarheadTypeClass const * warhead, TechnoClass const * source, HouseClass const * sourcehouse, bool & taken_whole)
{
	taken_whole = false;
	ShieldTypeClass const * const type = Type();
	if (!Is_Active() || damage == 0 || warhead == NULL || owner->WarpedBy != NULL || owner->Is_Iron_Curtained() || Is_Penetrated_By(warhead)) {
		return(damage);
	}
	if (owner->TClass->IsTypeImmune && source != NULL && source->TClass == owner->TClass && source->House == owner->House) {
		return(damage);
	}

	ArmorType const armor = Armor_On(owner->TClass);
	bool const affects_type = warhead->ShieldAffectTypes.empty() || std::find(warhead->ShieldAffectTypes.begin(), warhead->ShieldAffectTypes.end(), TypeIndex) != warhead->ShieldAffectTypes.end();

	PhobosRules::ShieldHit hit;
	hit.Damage = damage;
	hit.Strength = Strength;
	hit.MaxStrength = type->Strength;
	hit.IsAbsorbOverDamage = type->IsAbsorbOverDamage;
	hit.ShieldVersus = warhead->Versus(armor);
	hit.TechnoVersus = warhead->Versus(owner->TClass->Armor);
	hit.PassPercent = 0.0;

	HouseClass const * const attacker = source != NULL ? source->House : sourcehouse;
	if (Warhead_Affects_House(warhead, owner, attacker) && !warhead->IsTemporal) {
		if (damage > 0) {
			int raw = damage;
			if (PhobosRules::Set_Or(type->ApplyArmorMult, Rule->IsShieldApplyArmorMult)) {
				hit.ArmorMultiplier = Damage_Armor_Multiplier(owner);
				raw = std::max((int)((double)raw / hit.ArmorMultiplier), 0);
			}
			hit.ArmorDamage = Modify_Damage(raw, warhead, armor, distance);
		} else {
			hit.ArmorDamage = -Modify_Damage(-damage, warhead, armor, distance);
		}
		hit.AbsorbPercent = affects_type ? warhead->ShieldAbsorbPercent.value_or(type->AbsorbPercent) : type->AbsorbPercent;
		hit.PassPercent = affects_type ? warhead->ShieldPassPercent.value_or(type->PassPercent) : type->PassPercent;
	}
	hit.Minimum = PhobosRules::Saturating_Multiply(warhead->ShieldReceivedDamageMinimum.value_or(type->ReceivedDamageMinimum), warhead->ShieldReceivedDamageMinMultiplier);
	hit.Maximum = PhobosRules::Saturating_Multiply(warhead->ShieldReceivedDamageMaximum.value_or(type->ReceivedDamageMaximum), warhead->ShieldReceivedDamageMaxMultiplier);

	PhobosRules::ShieldHitResult const result = PhobosRules::Shield_Take_Hit(hit);
	AUTOTEST_LOG("shield hit %s by %s strength %d->%d passed %d\n", owner->TClass->Name(), warhead->Name(), Strength, result.Strength, result.Passed);

	if (result.Taken > 0) {
		if (warhead->Is_Decloaking_Damaged_Targets()) {
			owner->Do_Shimmer();
		}
		if (result.IsBroken) {
			Break(owner, warhead);
		} else {
			Strength = result.Strength;
			if (type->IsHitFlash && warhead->IsShieldHitFlash) {
				int channels = 1;
				if (!type->IsHitFlashBlack) {
					if (!type->IsHitFlashRed) {
						channels = SpotLightClass::DISABLE_RED;
					}
					if (!type->IsHitFlashGreen) {
						channels |= SpotLightClass::DISABLE_GREEN;
					}
					if (!type->IsHitFlashBlue) {
						channels |= SpotLightClass::DISABLE_BLUE;
					}
				}
				Combat_Lighting(owner->PositionCoord, type->HitFlashFixedSize >= 0 ? type->HitFlashFixedSize : result.Taken * 2, warhead, true, channels);
			}
			if (!warhead->IsShieldSkipHitAnim) {
				Play_Random_Anim(warhead->ShieldHitAnim.Count() > 0 ? warhead->ShieldHitAnim : type->HitAnim, owner);
			}
		}
	} else if (result.Taken < 0) {
		Strength = result.Strength;
	}

	taken_whole = result.Passed == 0;
	return(result.Passed);
}


/// <summary>
/// Holds back respawn and self-healing after a damaging hit under their RestartInCombat: for RestartInCombatDelay
/// frames when that is set, and otherwise by starting the running timer again. damage is the hit before the shield
/// and left what the shield passed on.
/// </summary>
void ShieldClass::Note_Hit(TechnoClass const * owner, int damage, int left, WarheadTypeClass const * warhead)
{
	ShieldTypeClass const * const type = Type();
	if (type == nullptr || damage <= 0 || warhead == NULL || warhead->IsPsychedelic) {
		return;
	}
	ArmorType const armor = Is_Active() ? Armor_On(owner->TClass) : owner->TClass->Armor;
	if (damage - left <= 0 && warhead->Versus(armor) * damage < 1.0) {
		return;
	}

	if (type->IsRespawnRestartInCombat) {
		if (type->RespawnRestartInCombatDelay > 0) {
			RespawnCombatTimer.Start(Frame, type->RespawnRestartInCombatDelay);
			RespawnTimer.Stop();
		} else if (Strength <= 0 && type->RespawnRate != 0) {
			RespawnTimer.Start(Frame, type->RespawnRate);
		}
	}
	if (type->IsSelfHealingRestartInCombat) {
		if (type->SelfHealingRestartInCombatDelay > 0) {
			HealCombatTimer.Start(Frame, type->SelfHealingRestartInCombatDelay);
			HealTimer.Stop();
		} else if (Strength > 0 && type->SelfHealingRate != 0) {
			HealTimer.Start(Frame, type->SelfHealingRate);
		}
	}
}


// A Shield.Break warhead breaks an active shield of a type its Shield.Break.Types (or Shield.AffectTypes) list allows,
// when its Verses against the shield armor is not 0% or it sets EffectsRequireVerses=no.
void ShieldClass::Apply_Warhead(TechnoClass * owner, WarheadTypeClass const * warhead)
{
	if (warhead == NULL || !warhead->IsShieldBreak || !Is_Active() || !Shield_Types_Allow(warhead->ShieldBreakTypes, warhead->ShieldAffectTypes, TypeIndex)) {
		return;
	}
	if (warhead->IsEffectsRequireVerses && warhead->Versus(Armor_On(owner->TClass)) == 0.0) {
		return;
	}
	Break(owner, warhead);
}


/// <summary>
/// Empties the shield, starts its respawn, and plays the warhead's Shield.BreakAnim and sets off its
/// Shield.BreakWeapon, or else the type's BreakAnim and BreakWeapon.
/// </summary>
void ShieldClass::Break(TechnoClass * owner, WarheadTypeClass const * warhead)
{
	ShieldTypeClass const * const type = Type();
	Strength = 0;
	if (type->Respawn != 0.0) {
		RespawnTimer.Start(Frame, type->RespawnRate);
	}
	HealTimer.Stop();
	AUTOTEST_LOG("shield broken %s\n", owner->TClass->Name());

	bool const own_anim = warhead != NULL && warhead->ShieldBreakAnim.Count() > 0;
	Play_Random_Anim(own_anim ? warhead->ShieldBreakAnim : type->BreakAnim, owner);
	WeaponTypeClass * const weapon = warhead != NULL && warhead->ShieldBreakWeapon != NULL ? warhead->ShieldBreakWeapon : type->BreakWeapon;
	if (weapon != NULL) {
		owner->Detonate_Weapon_On_Self(weapon, weapon->Attack);
	}
}


void ShieldClass::Respawn(TechnoClass * owner)
{
	ShieldTypeClass const * const type = Type();
	if (Strength > 0 || RespawnCombatTimer.In_Progress(Frame)) {
		return;
	}
	if (RespawnCombatTimer.Completed(Frame)) {
		RespawnTimer.Start(Frame, type->RespawnRate);
		RespawnCombatTimer.Stop();
	}

	int const amount = PhobosRules::Shield_Amount(type->Respawn, type->Strength);
	if (amount <= 0) {
		return;
	}
	if (!RespawnTimer.Is_Ticking()) {
		RespawnTimer.Start(Frame, type->RespawnRate);
	}
	if (RespawnTimer.Completed(Frame)) {
		RespawnTimer.Stop();
		Strength = amount;
		AUTOTEST_LOG("shield respawned %s strength %d\n", owner->TClass->Name(), Strength);
		Play_Random_Anim(type->RespawnAnim, owner);
		if (type->RespawnWeapon != NULL) {
			owner->Detonate_Weapon_On_Self(type->RespawnWeapon, type->RespawnWeapon->Attack);
		}
	}
}


void ShieldClass::Self_Heal(TechnoClass * owner)
{
	ShieldTypeClass const * const type = Type();
	if (Strength <= 0 || HealCombatTimer.In_Progress(Frame)) {
		return;
	}
	if (HealCombatTimer.Completed(Frame)) {
		HealTimer.Start(Frame, type->SelfHealingRate);
		HealCombatTimer.Stop();
	}

	int const amount = PhobosRules::Shield_Amount(type->SelfHealing, type->Strength);
	if (amount == 0) {
		return;
	}
	if (!HealTimer.Is_Ticking() && (Strength < type->Strength || amount < 0)) {
		HealTimer.Start(Frame, type->SelfHealingRate);
	}
	if (HealTimer.Completed(Frame)) {
		Strength += amount;
		if (Strength > type->Strength) {
			Strength = type->Strength;
			HealTimer.Stop();
		} else if (Strength <= 0) {
			Break(owner, NULL);
		} else {
			HealTimer.Start(Frame, type->SelfHealingRate);
		}
	}
}


/// <summary>
/// Takes a Powered shield off line while its object is shut down or stunned by EMP, or is a structure without power, and
/// pauses the running timer while it is off line.
/// </summary>
void ShieldClass::Update_Online(TechnoClass const * owner)
{
	if (!Type()->IsPowered) {
		return;
	}
	bool online = !owner->IsDeactivated && owner->StunDuration <= 0;
	BuildingClass const * const building = owner->As_BuildingClass();
	if (online && building != NULL) {
		online = building->Is_Powered_On();
	}
	IsOnline = online;
	if (!online) {
		Running_Timer().Pause(Frame);
	}
}


/// <summary>
/// The shield's upkeep for one frame: its power, SelfHealing.EnabledBy, respawn and self-healing. Timers paused while
/// the shield was off line or not enabled resume once it is both.
/// </summary>
void ShieldClass::AI(TechnoClass * owner)
{
	ShieldTypeClass const * const type = Type();
	if (type == nullptr || owner->IsInLimbo || owner->Strength <= 0) {
		return;
	}

	Update_Online(owner);
	if (type->SelfHealingEnabledBy.Count() > 0) {
		IsHealingEnabled = owner->House->Has_Working_Building(type->SelfHealingEnabledBy);
		if (!IsHealingEnabled) {
			Running_Timer().Pause(Frame);
		}
	}

	if (IsOnline && IsHealingEnabled) {
		Running_Timer().Resume(Frame);
		Respawn(owner);
		Self_Heal(owner);
	}
}
