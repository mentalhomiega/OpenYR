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

#include "_convert.h"
#include "_rules.h"
#include "_surface.h"
#include "anim.h"
#include "attacheffect.h"
#include "autotest.h"
#include "building.h"
#include "combat.h"
#include "crc.h"
#include "dbgprint.h"
#include "draw.h"
#include "globals.h"
#include "house.h"
#include "_mixfile.h"
#include "mixfile.h"
#include "ovrlight.h"
#include "phobosdebug.h"
#include "phobosevent.h"
#include "phobosobject.h"
#include "rules.h"
#include "savestream.h"
#include "scenario.h"
#include "shapeset.h"
#include "strutil.h"
#include "techno.h"
#include "techtype.h"
#include "tevent.h"
#include "warhead.h"
#include "warheadrules.h"
#include "weapon.h"

#include <algorithm>
#include <map>
#include <string>


namespace {

// The respawn or self-healing values in force: the warhead's override while its duration runs, else the shield type's.
struct Terms
{
	double Amount;
	int Rate;
	bool IsRestartInCombat;
	int RestartInCombatDelay;
};


Terms Respawn_Terms(ShieldTypeClass const & type, ShieldModifier const & modifier)
{
	if (modifier.Duration.In_Progress(Frame)) {
		return(Terms{modifier.Amount, modifier.Rate, modifier.IsRestartInCombat, modifier.RestartInCombatDelay});
	}
	return(Terms{type.Respawn, type.RespawnRate, type.IsRespawnRestartInCombat, type.RespawnRestartInCombatDelay});
}


Terms Heal_Terms(ShieldTypeClass const & type, ShieldModifier const & modifier)
{
	if (modifier.Duration.In_Progress(Frame)) {
		return(Terms{modifier.Amount, modifier.Rate, modifier.IsRestartInCombat, modifier.RestartInCombatDelay});
	}
	return(Terms{type.SelfHealing, type.SelfHealingRate, type.IsSelfHealingRestartInCombat, type.SelfHealingRestartInCombatDelay});
}


// Sets the frames a timer has left without starting or stopping it.
void Set_Time_Left(PhobosRules::FrameTimer & timer, int frames)
{
	if (timer.Is_Ticking()) {
		timer.Start(Frame, frames);
	} else {
		timer.Duration = frames;
	}
}


// The frame sheet drawn behind a shield bar: the type's or the default Pips.Shield.Background, or PIPBRD.SHP when the
// name is empty, missing or not a SHP file.
ShapeSet const * Border_Shapes(ShieldTypeClass const & type)
{
	std::string const & name = !type.PipsBackground.empty() ? type.PipsBackground : Shield_Defaults().PipsBackground;
	ShapeSet const * const stock = (ShapeSet const *)ObjectTypeClass::PipBorderShapes;
	if (name.empty() || name.size() < 5 || stricmp(name.c_str() + name.size() - 4, ".shp") != 0) {
		return(stock);
	}
	static std::map<std::string, ShapeSet const *> loaded;
	static unsigned generation = 0;
	if (generation != MFCD::Retrieve_Generation()) {
		generation = MFCD::Retrieve_Generation();
		loaded.clear();
	}
	auto found = loaded.find(name);
	if (found == loaded.end()) {
		found = loaded.emplace(name, (ShapeSet const *)MFCD::Retrieve(name.c_str())).first;
	}
	return(found->second != NULL ? found->second : stock);
}


// Whether a warhead's Shield.*.Types list, or Shield.AffectTypes when that list is empty, allows a shield type.
bool Shield_Types_Allow(std::vector<int> const & types, std::vector<int> const & affect_types, int type)
{
	std::vector<int> const & list = types.empty() ? affect_types : types;
	return(list.empty() || std::find(list.begin(), list.end(), type) != list.end());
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
	stream.Serialize(IsAttached);
	stream.Serialize(BreakFrame);
	stream.Serialize(RespawnTimer);
	stream.Serialize(HealTimer);
	stream.Serialize(RespawnCombatTimer);
	stream.Serialize(HealCombatTimer);
	stream.Serialize(RespawnModifier);
	stream.Serialize(HealModifier);
	stream.Serialize(IdleAnim);
}


void ShieldClass::Detach(AbstractClass const * target)
{
	if (IdleAnim == target) {
		IdleAnim = nullptr;
	}
}


void ShieldClass::Limbo(void)
{
	Remove_Status_Anim(IdleAnim);
}


bool ShieldClass::Is_Broken_And_Non_Respawning(void) const
{
	ShieldTypeClass const * const type = Type();
	if (type == nullptr || Strength > 0) {
		return(false);
	}
	return(RespawnModifier.Duration.In_Progress(Frame) ? RespawnModifier.Amount == 0.0 : type->Respawn == 0.0);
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
	if (!Is_Active() || damage == 0 || warhead == NULL || owner->WarpedBy != NULL || owner->Is_Iron_Curtained() || owner->TClass->IsImmune || Is_Penetrated_By(warhead)) {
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
	Show_Damage_Number(result.Taken, DamageNumberType::SHIELD, owner, owner->Center_Coord());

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

	Terms const respawn = Respawn_Terms(*type, RespawnModifier);
	if (respawn.IsRestartInCombat) {
		if (respawn.RestartInCombatDelay > 0) {
			RespawnCombatTimer.Start(Frame, respawn.RestartInCombatDelay);
			RespawnTimer.Stop();
		} else if (Strength <= 0 && respawn.Rate != 0) {
			RespawnTimer.Start(Frame, respawn.Rate);
		}
	}
	Terms const heal = Heal_Terms(*type, HealModifier);
	if (heal.IsRestartInCombat) {
		if (heal.RestartInCombatDelay > 0) {
			HealCombatTimer.Start(Frame, heal.RestartInCombatDelay);
			HealTimer.Stop();
		} else if (Strength > 0 && heal.Rate != 0) {
			HealTimer.Start(Frame, heal.Rate);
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
	BreakFrame = Frame;
	Terms const respawn = Respawn_Terms(*type, RespawnModifier);
	if (respawn.Amount != 0.0) {
		RespawnTimer.Start(Frame, respawn.Rate);
	}
	HealTimer.Stop();
	Remove_Status_Anim(IdleAnim);
	Phobos_Tint_Changed(owner);
	AUTOTEST_LOG("shield broken %s\n", owner->TClass->Name());

	bool const own_anim = warhead != NULL && warhead->ShieldBreakAnim.Count() > 0;
	Play_Random_Anim(own_anim ? warhead->ShieldBreakAnim : type->BreakAnim, owner);
	WeaponTypeClass * const weapon = warhead != NULL && warhead->ShieldBreakWeapon != NULL ? warhead->ShieldBreakWeapon : type->BreakWeapon;
	if (weapon != NULL) {
		owner->Detonate_Weapon_On_Self(weapon, weapon->Attack);
	}
	Spring_Tag_If_Waiting(*owner, (TEventType)PHOBOS_EVENT_SHIELD_BROKEN, NULL);
}


void ShieldClass::Respawn(TechnoClass * owner)
{
	ShieldTypeClass const * const type = Type();
	if (Strength > 0 || RespawnCombatTimer.In_Progress(Frame)) {
		return;
	}
	bool const modified = RespawnModifier.Duration.In_Progress(Frame);
	Terms const terms = Respawn_Terms(*type, RespawnModifier);
	if (RespawnCombatTimer.Completed(Frame)) {
		RespawnTimer.Start(Frame, terms.Rate);
		RespawnCombatTimer.Stop();
	}

	int const amount = PhobosRules::Shield_Amount(terms.Amount, type->Strength);
	if (amount <= 0) {
		return;
	}
	if (!RespawnTimer.Is_Ticking()) {
		RespawnTimer.Start(Frame, terms.Rate);
	}
	if (RespawnTimer.Completed(Frame)) {
		RespawnTimer.Stop();
		Strength = amount;
		AUTOTEST_LOG("shield respawned %s strength %d\n", owner->TClass->Name(), Strength);
		Phobos_Tint_Changed(owner);
		Play_Random_Anim(modified ? RespawnModifier.Anim : type->RespawnAnim, owner);
		WeaponTypeClass * const weapon = modified ? RespawnModifier.Weapon : type->RespawnWeapon;
		if (weapon != NULL) {
			owner->Detonate_Weapon_On_Self(weapon, weapon->Attack);
		}
	}
}


void ShieldClass::Self_Heal(TechnoClass * owner)
{
	ShieldTypeClass const * const type = Type();
	if (Strength <= 0 || HealCombatTimer.In_Progress(Frame)) {
		return;
	}
	Terms const terms = Heal_Terms(*type, HealModifier);
	if (HealCombatTimer.Completed(Frame)) {
		HealTimer.Start(Frame, terms.Rate);
		HealCombatTimer.Stop();
	}

	int const amount = PhobosRules::Shield_Amount(terms.Amount, type->Strength);
	if (amount == 0) {
		return;
	}
	if (!HealTimer.Is_Ticking() && (Strength < type->Strength || amount < 0)) {
		HealTimer.Start(Frame, terms.Rate);
	}
	if (HealTimer.Completed(Frame)) {
		Strength += amount;
		if (Strength > type->Strength) {
			Strength = type->Strength;
			HealTimer.Stop();
		} else if (Strength <= 0) {
			Break(owner, NULL);
		} else {
			HealTimer.Start(Frame, terms.Rate);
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
	bool const online = Phobos_Powered_Online(owner);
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

	End_Modifiers();
	if (IsOnline && IsHealingEnabled) {
		Running_Timer().Resume(Frame);
		Respawn(owner);
		Self_Heal(owner);
	}
	Update_Idle_Anim(owner);
}


/// <summary>
/// Ends the warhead overrides whose duration ran out. A respawn or self-healing timer that is running goes on at the
/// shield type's rate, keeping its share of the wait, or stops when the type has no respawn or self-healing.
/// </summary>
void ShieldClass::End_Modifiers(void)
{
	ShieldTypeClass const * const type = Type();
	if (RespawnModifier.Duration.Completed(Frame)) {
		RespawnModifier.Duration.Stop();
		if (RespawnTimer.Has_Started()) {
			if (type->Respawn != 0.0) {
				Set_Time_Left(RespawnTimer, PhobosRules::Rescale_Frames(RespawnTimer.Time_Left(Frame), RespawnModifier.Rate, type->RespawnRate));
			} else {
				RespawnTimer.Stop();
			}
		}
	}
	if (HealModifier.Duration.Completed(Frame)) {
		HealModifier.Duration.Stop();
		if (HealTimer.Has_Started()) {
			if (type->SelfHealing != 0.0) {
				Set_Time_Left(HealTimer, PhobosRules::Rescale_Frames(HealTimer.Time_Left(Frame), HealModifier.Rate, type->SelfHealingRate));
			} else {
				HealTimer.Stop();
			}
		}
	}
}


/// <summary>
/// Starts a warhead's Shield.Respawn.* override. A respawn timer that is running restarts with RestartTimer, and
/// otherwise keeps its share of the wait at the new rate.
/// </summary>
void ShieldClass::Set_Respawn(ShieldModifierRules const & rules)
{
	ShieldTypeClass const * const type = Type();
	int const old_rate = RespawnModifier.Duration.In_Progress(Frame) ? RespawnModifier.Rate : type->RespawnRate;
	if (rules.Duration > 0) {
		RespawnModifier.Amount = rules.Amount > 0.0 ? rules.Amount : type->Respawn;
		RespawnModifier.Rate = rules.Rate >= 0 ? rules.Rate : type->RespawnRate;
		RespawnModifier.IsRestartInCombat = rules.IsRestartInCombat.value_or(type->IsRespawnRestartInCombat);
		RespawnModifier.RestartInCombatDelay = rules.RestartInCombatDelay >= 0 ? rules.RestartInCombatDelay : type->RespawnRestartInCombatDelay;
		RespawnModifier.Anim = rules.Anim.Count() > 0 ? rules.Anim : type->RespawnAnim;
		RespawnModifier.Weapon = rules.Weapon != nullptr ? rules.Weapon : type->RespawnWeapon;
		RespawnModifier.Duration.Start(Frame, rules.Duration);
	}
	if (Strength > 0) {
		return;
	}
	int const new_rate = RespawnModifier.Duration.In_Progress(Frame) ? RespawnModifier.Rate : type->RespawnRate;
	if (rules.IsRestartTimer) {
		if (!RespawnCombatTimer.In_Progress(Frame)) {
			RespawnTimer.Start(Frame, new_rate);
		}
	} else if (rules.Duration > 0 && new_rate != old_rate && RespawnTimer.Has_Started()) {
		Set_Time_Left(RespawnTimer, PhobosRules::Rescale_Frames(RespawnTimer.Time_Left(Frame), old_rate, new_rate));
	}
}


// Starts a warhead's Shield.SelfHealing.* override, as Set_Respawn does for a shield that is up.
void ShieldClass::Set_Self_Healing(ShieldModifierRules const & rules)
{
	ShieldTypeClass const * const type = Type();
	int const old_rate = HealModifier.Duration.In_Progress(Frame) ? HealModifier.Rate : type->SelfHealingRate;
	if (rules.Duration > 0) {
		HealModifier.Amount = rules.Amount > 0.0 ? rules.Amount : type->SelfHealing;
		HealModifier.Rate = rules.Rate >= 0 ? rules.Rate : type->SelfHealingRate;
		HealModifier.IsRestartInCombat = rules.IsRestartInCombat.value_or(type->IsSelfHealingRestartInCombat);
		HealModifier.RestartInCombatDelay = rules.RestartInCombatDelay >= 0 ? rules.RestartInCombatDelay : type->SelfHealingRestartInCombatDelay;
		HealModifier.Duration.Start(Frame, rules.Duration);
	}
	if (Strength <= 0) {
		return;
	}
	int const new_rate = HealModifier.Duration.In_Progress(Frame) ? HealModifier.Rate : type->SelfHealingRate;
	if (rules.IsRestartTimer) {
		if (!HealCombatTimer.In_Progress(Frame)) {
			HealTimer.Start(Frame, new_rate);
		}
	} else if (rules.Duration > 0 && new_rate != old_rate && HealTimer.Has_Started()) {
		Set_Time_Left(HealTimer, PhobosRules::Rescale_Frames(HealTimer.Time_Left(Frame), old_rate, new_rate));
	}
}


// Gives the object a new shield of a type at its starting strength, in place of any it had.
void ShieldClass::Attach(TechnoClass * owner, int type_index)
{
	Remove_Status_Anim(IdleAnim);
	*this = ShieldClass();
	TypeIndex = type_index;
	Strength = Shield_Type(type_index)->Initial_Strength();
	IsAttached = true;
	AUTOTEST_LOG("shield attached %s type %s\n", owner->TClass->Name(), Shield_Type(type_index)->Name.c_str());
	Phobos_Tint_Changed(owner);
}


void ShieldClass::Remove(TechnoClass * owner)
{
	Remove_Status_Anim(IdleAnim);
	*this = ShieldClass();
	AUTOTEST_LOG("shield removed %s\n", owner->TClass->Name());
	Phobos_Tint_Changed(owner);
}


/// <summary>
/// Applies a warhead's Shield.RemoveTypes, Shield.AttachTypes, Shield.Respawn.* and Shield.SelfHealing.* to an object
/// it hits, in that order. A removed shield is replaced by the first attach type, or by the one at its place in
/// RemoveTypes with Shield.ReplaceOnly. An attach type only replaces a shield that is down and cannot come back, once
/// Shield.MinimumReplaceDelay frames have passed since it broke, and only with Shield.ReplaceNonRespawning.
/// </summary>
void ShieldClass::Apply_Modifiers(TechnoClass * owner, WarheadTypeClass const * warhead)
{
	ShieldAttachRules const & rules = warhead->ShieldAttach;
	int removed_index = -1;
	double share = 1.0;

	ShieldTypeClass const * const type = Type();
	if (type != nullptr) {
		auto const found = std::find(rules.RemoveTypes.begin(), rules.RemoveTypes.end(), TypeIndex);
		if (found != rules.RemoveTypes.end()) {
			removed_index = (int)(found - rules.RemoveTypes.begin());
		}
		if (removed_index >= 0 || rules.IsRemoveAll) {
			share = (double)Strength / (double)type->Strength;
			Remove(owner);
		}
	}

	if (!rules.AttachTypes.empty()) {
		int attach = -1;
		if (rules.IsReplaceOnly) {
			if (removed_index >= 0) {
				attach = rules.AttachTypes[std::min((size_t)removed_index, rules.AttachTypes.size() - 1)];
			} else if (rules.IsRemoveAll) {
				attach = rules.AttachTypes[0];
			}
		} else {
			attach = rules.AttachTypes[0];
		}
		ShieldTypeClass const * const added = Shield_Type(attach);
		bool const replaces = TypeIndex < 0 || (rules.IsReplaceNonRespawning && Is_Broken_And_Non_Respawning() && Frame - BreakFrame >= rules.MinimumReplaceDelay);
		if (added != nullptr && added->Strength > 0 && replaces) {
			Attach(owner, attach);
			if (rules.IsReplaceOnly && rules.IsInheritStateOnReplace) {
				Strength = (int)((double)added->Strength * share);
				if (Strength <= 0) {
					Strength = 0;
					if (added->Respawn != 0.0) {
						RespawnTimer.Start(Frame, added->RespawnRate);
					}
				} else if (added->SelfHealing != 0.0) {
					HealTimer.Start(Frame, added->SelfHealingRate);
				}
			}
		}
	}

	if (TypeIndex < 0) {
		return;
	}
	if (warhead->ShieldRespawn.Is_Set() && Shield_Types_Allow(warhead->ShieldRespawn.Types, warhead->ShieldAffectTypes, TypeIndex)) {
		Set_Respawn(warhead->ShieldRespawn);
	}
	if (warhead->ShieldSelfHealing.Is_Set() && Shield_Types_Allow(warhead->ShieldSelfHealing.Types, warhead->ShieldAffectTypes, TypeIndex)) {
		Set_Self_Healing(warhead->ShieldSelfHealing);
	}
}


/// <summary>
/// Gives this shield, which belongs to the object that now stands for an old one, the old shield's state. The shield
/// keeps the old shield's type when the type allows the move and otherwise takes the new object's own shield type, and
/// with no such type the shield is dropped. A shield of another strength keeps its share of it, and its timers go on
/// at the new type's rates. The old shield's animation is removed.
/// </summary>
void ShieldClass::Take_Over(TechnoClass * owner, ShieldClass & old, bool conversion)
{
	ShieldTypeClass const * const old_type = old.Type();
	if (old_type == nullptr) {
		return;
	}
	Remove_Status_Anim(old.IdleAnim);
	bool const allowed = old_type->Allows_Transfer(old.IsAttached, conversion);
	int const own_index = TypeIndex;
	if (!allowed && own_index < 0) {
		return;
	}

	*this = old;
	IdleAnim = nullptr;
	TypeIndex = allowed ? old.TypeIndex : own_index;
	ShieldTypeClass const * const new_type = Type();
	if (!new_type->IsPowered) {
		IsOnline = true;
	}
	if (new_type->SelfHealingEnabledBy.Count() == 0) {
		IsHealingEnabled = true;
	}

	if (TypeIndex != old.TypeIndex) {
		int const was = Strength;
		Strength = PhobosRules::Shield_Transfer_Strength(was, old_type->Strength, new_type->Strength);
		if (was > 0 && Strength <= 0) {
			BreakFrame = Frame;
		}
		bool const respawn = Strength <= 0;
		PhobosRules::FrameTimer & timer = respawn ? RespawnTimer : HealTimer;
		PhobosRules::FrameTimer const & combat = respawn ? RespawnCombatTimer : HealCombatTimer;
		ShieldModifier const & modifier = respawn ? RespawnModifier : HealModifier;
		if (!modifier.Duration.In_Progress(Frame)) {
			double const new_amount = respawn ? new_type->Respawn : new_type->SelfHealing;
			double const old_amount = respawn ? old_type->Respawn : old_type->SelfHealing;
			int const new_rate = respawn ? new_type->RespawnRate : new_type->SelfHealingRate;
			int const old_rate = respawn ? old_type->RespawnRate : old_type->SelfHealingRate;
			if (new_amount == 0.0) {
				timer.Stop();
			} else if (old_amount != 0.0) {
				if (old_rate > 0) {
					Set_Time_Left(timer, PhobosRules::Rescale_Frames(timer.Time_Left(Frame), old_rate, new_rate));
				}
			} else if (!combat.In_Progress(Frame)) {
				timer.Start(Frame, new_rate);
			}
		}
	}
	Phobos_Tint_Changed(owner);
}


// The object changed type where it stands: its shield goes through the same transfer rules as a deploying one.
void ShieldClass::Convert(TechnoClass * owner)
{
	ShieldClass old = *this;
	*this = ShieldClass();
	Init(owner->TClass);
	Take_Over(owner, old, true);
}


void ShieldClass::Add_Tint(TechnoClass const * owner, PhobosRules::TintAmount & total) const
{
	ShieldTypeClass const * const type = Type();
	if (type == nullptr || !Is_Active() || !type->Tint.Is_Set() || !Phobos_Tint_Visible(type->Tint.Houses, owner)) {
		return;
	}
	PhobosRules::Tint_Combine(total, type->Tint.Amount());
}


/// <summary>
/// Keeps the shield's idle animation in step with it: shown while the shield is up, on the object's map, uncloaked, and
/// not hidden by IdleAnim.OfflineAction or IdleAnim.TemporalAction; changed when the shield or the object's health
/// crosses a condition threshold; paused or warped as those two keys say.
/// </summary>
void ShieldClass::Update_Idle_Anim(TechnoClass * owner)
{
	ShieldTypeClass const * const type = Type();
	if (!type->Has_Idle_Anim()) {
		return;
	}
	bool const offline = !IsOnline;
	bool const warped = owner->IsBeingWarpedOut;
	bool hidden = Strength <= 0 || owner->IsInLimbo;
	hidden = hidden || (offline && type->IdleAnimOfflineAction == PhobosRules::EFFECT_ANIM_HIDES);
	hidden = hidden || (warped && type->IdleAnimTemporalAction == PhobosRules::EFFECT_ANIM_HIDES);

	AnimTypeClass * wanted = nullptr;
	if (!hidden) {
		int const condition = PhobosRules::Shield_Condition(Strength, type->Strength, type->Condition_Yellow(), type->Condition_Red());
		wanted = type->Idle_Anim_For(condition, owner->Get_Health_Ratio() <= Rule->ConditionYellow);
		if (!Status_Anim_Outlasts_Cloak(owner, wanted)) {
			wanted = nullptr;
		}
	}
	if (wanted == nullptr || (IdleAnim != nullptr && IdleAnim->Class != wanted)) {
		Remove_Status_Anim(IdleAnim);
	}
	if (wanted == nullptr) {
		return;
	}
	if (IdleAnim == nullptr) {
		IdleAnim = Create_Status_Anim(owner, wanted, owner->House);
	}
	if (IdleAnim != nullptr) {
		unsigned const action = offline ? type->IdleAnimOfflineAction : (warped ? type->IdleAnimTemporalAction : PhobosRules::EFFECT_ANIM_NONE);
		IdleAnim->IsStatusEffect = true;
		Apply_Anim_Action(IdleAnim, action);
	}
}


// A shield that is down shows its bar only while it can come back and Pips.HideIfNoStrength is off.
bool ShieldClass::Is_Bar_Shown(void) const
{
	ShieldTypeClass const * const type = Type();
	if (type == nullptr) {
		return(false);
	}
	return(Strength > 0 || (!Is_Broken_And_Non_Respawning() && !type->IsPipsHideIfNoStrength));
}


void ShieldClass::Draw_Bar(TechnoClass const * owner, Point2D const & point, Rect const & cliprect) const
{
	if (!Is_Bar_Shown()) {
		return;
	}
	ShieldTypeClass const & type = *Type();
	bool const infantry = owner->RTTI == RTTI_INFANTRY;
	int const length = infantry ? 8 : 17;
	// The bar sits 3 pixels above the object's health bar.
	int const delta = owner->TClass->PixelSelectionBracketDelta + type.BracketDelta - 3;
	Point2D const border = infantry ? Point2D(11, delta - 25) : Point2D(1, delta - 26);
	Point2D const offset = infantry ? Point2D(-5, delta - 24) : Point2D(-15, delta - 25);

	if (owner->IsSelected) {
		ShapeSet const * const sheet = Border_Shapes(type);
		Draw_Shape(*LogicalSurface, *NormalDrawer, sheet, PhobosRules::Shield_Border_Frame(sheet->Get_Count(), infantry), point + border, cliprect, ShapeFlags_Type(SHAPE_ALPHA|SHAPE_WIN_REL|SHAPE_CENTER));
	}

	int const condition = PhobosRules::Shield_Condition(Strength, type.Strength, type.Condition_Yellow(), type.Condition_Red());
	int const frame = PhobosRules::Shield_Pip_Frame(type.Pips, Shield_Defaults().Pips, condition, 16);
	int const count = PhobosRules::Shield_Pip_Count(Is_Active(), Strength, type.Strength, length);
	for (int index = 0; index < count; index++) {
		Draw_Shape(*LogicalSurface, *NormalDrawer, (ShapeSet const *)ObjectTypeClass::PipShapes, frame, Point2D(point.X + offset.X + 2 * index, point.Y + offset.Y), cliprect, ShapeFlags_Type(SHAPE_WIN_REL|SHAPE_CENTER));
	}
}


void ShieldClass::Draw_Building_Bar(Point2D const & start, int length, Rect const & cliprect) const
{
	if (!Is_Bar_Shown()) {
		return;
	}
	ShieldTypeClass const & type = *Type();
	int const condition = PhobosRules::Shield_Condition(Strength, type.Strength, type.Condition_Yellow(), type.Condition_Red());
	int const full = PhobosRules::Shield_Pip_Frame(type.PipsBuilding, Shield_Defaults().PipsBuilding, condition, 5);
	int const empty = type.PipsBuildingEmpty >= 0 ? type.PipsBuildingEmpty : Shield_Defaults().PipsBuildingEmpty;
	int const count = PhobosRules::Shield_Pip_Count(Is_Active(), Strength, type.Strength, length);
	for (int index = 0; index < length; index++) {
		Draw_Shape(*LogicalSurface, *NormalDrawer, (ShapeSet const *)ObjectTypeClass::PipShapes, index < count ? full : empty, Point2D(start.X - 4 * index, start.Y + 2 * index), cliprect, ShapeFlags_Type(SHAPE_WIN_REL|SHAPE_CENTER));
	}
}
