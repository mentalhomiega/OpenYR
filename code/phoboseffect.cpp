/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "phoboseffect.h"

#include "_rules.h"
#include "anim.h"
#include "attacheffect.h"
#include "autotest.h"
#include "building.h"
#include "bullet.h"
#include "ccrand.h"
#include "cell.h"
#include "crc.h"
#include "dbgprint.h"
#include "foot.h"
#include "globals.h"
#include "house.h"
#include "houstype.h"
#include "iloco.h"
#include "infantry.h"
#include "phobosevent.h"
#include "phobosobject.h"
#include "phobostarget.h"
#include "phobostechno.h"
#include "rules.h"
#include "savestream.h"
#include "techno.h"
#include "techtype.h"
#include "tevent.h"
#include "unit.h"
#include "warhead.h"
#include "weapon.h"

#include <algorithm>


namespace {

// The ReflectDamage warheads being dealt now; a hit by one of them is not reflected again.
std::vector<WarheadTypeClass const *> ReflectingWarheads;


bool Is_Reflecting(WarheadTypeClass const * warhead)
{
	return(std::find(ReflectingWarheads.begin(), ReflectingWarheads.end(), warhead) != ReflectingWarheads.end());
}


void Decloak_If_Forced(TechnoClass * owner, PhobosEffectsClass const & effects)
{
	if (owner->Cloak == CLOAKED && effects.Any_Active(&EffectTypeClass::IsForceDecloak)) {
		owner->Do_Uncloak();
	}
}


// The ROFMultiplier of an effect that starts working now, for ROFMultiplier.ApplyOnCurrentTimer.
double Current_Timer_ROF(EffectTypeClass const & type)
{
	return(type.ROFMultiplier > 0.0 && type.IsROFMultiplierApplyOnCurrentTimer ? type.ROFMultiplier : 1.0);
}


void Scale_Rearm(TechnoClass * owner, double factor)
{
	if (factor != 1.0) {
		owner->Arm = (int)((int)owner->Arm * factor);
	}
}


// DiscardOn.MoveBasedOnDestination=yes counts an object as moving while it has somewhere to go, even when it stands.
bool Foot_Is_Moving(FootClass const * foot, EffectTypeClass const & type)
{
	if (foot->Locomotion == nullptr) {
		return(false);
	}
	if (PhobosRules::Set_Or(type.DiscardOnMoveBasedOnDestination, Rule->IsDiscardOnMoveBasedOnDestination)) {
		return(foot->Locomotion->Is_Moving());
	}
	return(foot->Locomotion->Is_Really_Moving_Now());
}


// A unit collecting ore or an infantryman shoveling it, for DiscardOn=harvesting.
bool Foot_Is_Harvesting(FootClass const * foot)
{
	if (UnitClass const * const unit = foot->As_UnitClass()) {
		return(unit->IsHarvesting);
	}
	InfantryClass const * const infantry = foot->As_InfantryClass();
	return(infantry != NULL && infantry->Doing == DO_SHOVEL);
}

}


bool PhobosEffectsClass::EffectStruct::Is_Active_Ignoring_Power(void) const
{
	if (IsSelfOwned || Delay >= 0) {
		return(InitialDelay <= 0 && CurrentDelay == 0 && IsInitialized && !IsRefreshPending);
	}
	return(Duration != 0);
}


void PhobosEffectsClass::Apply_Hit(TechnoClass * owner, EffectAttachRules const & rules, TechnoClass * invoker, HouseClass * invoker_house, AbstractClass const * source)
{
	Attach_List(owner, rules, invoker, invoker_house, source, false, false);
	Remove_Types(owner, rules, rules.RemoveTypes);
	if (!rules.RemoveGroups.empty()) {
		std::vector<int> types;
		for (EffectStruct const & effect : Effects) {
			if (effect.Kind().Is_In_Group(rules.RemoveGroups)) {
				types.push_back(effect.Type);
			}
		}
		Remove_Types(owner, rules, types);
	}
}


/*
 * Attaches the listed effects. An object type's and a country's own effects take the AttachEffect.Delays entries
 * (has_delay), a weapon's and a warhead's the cumulative refresh keys; only the object type's are self-owned.
 */
void PhobosEffectsClass::Attach_List(TechnoClass * owner, EffectAttachRules const & rules, TechnoClass * invoker, HouseClass * invoker_house, AbstractClass const * source, bool self_owned, bool has_delay)
{
	if (rules.AttachTypes.empty()) {
		return;
	}
	bool const replace_longer = !has_delay && PhobosRules::Set_Or(rules.ReplaceLongerDuration, Rule->IsAttachEffectReplaceLongerDuration);
	double rof = 1.0;
	bool attached = false;
	for (size_t index = 0; index < rules.AttachTypes.size(); index++) {
		AttachParams params;
		params.DurationOverride = PhobosRules::List_Entry<int>(rules.DurationOverrides, index, 0);
		if (has_delay) {
			params.Delay = PhobosRules::List_Entry<int>(rules.Delays, index, 0);
			params.InitialDelay = PhobosRules::List_Entry<int>(rules.InitialDelays, index, 0);
			params.RecreationDelay = PhobosRules::List_Entry<int>(rules.RecreationDelays, index, -1);
		} else {
			params.CumulativeSourceMaxCount = rules.CumulativeSourceMaxCount;
			params.IsCumulativeRefreshAll = rules.IsCumulativeRefreshAll;
			params.IsCumulativeRefreshAllOnAttach = rules.IsCumulativeRefreshAllOnAttach;
			params.IsCumulativeRefreshSameSourceOnly = rules.IsCumulativeRefreshSameSourceOnly;
			params.IsReplaceLongerDuration = replace_longer;
		}
		int const type = rules.AttachTypes[index];
		if (Attach(owner, type, invoker, invoker_house, source, params, self_owned)) {
			attached = true;
			if (params.InitialDelay <= 0) {
				rof *= Current_Timer_ROF(*Effect_Type(type));
			}
		}
	}
	Scale_Rearm(owner, rof);
	if (attached) {
		Decloak_If_Forced(owner, *this);
	}
}


/// <summary>
/// Attaches one effect as Phobos does. A type that is not cumulative restarts the instance the object has, when the
/// new duration is at least the one left or with ReplaceLongerDuration. A cumulative type at its Cumulative.MaxCount
/// or AttachEffect.CumulativeSourceMaxCount restarts the shortest instance, or every one with CumulativeRefreshAll.
/// </summary>
/// <returns>bool; Was a new instance added?</returns>
bool PhobosEffectsClass::Attach(TechnoClass * owner, int type_index, TechnoClass * invoker, HouseClass * invoker_house, AbstractClass const * source, AttachParams const & params, bool self_owned)
{
	EffectTypeClass const * const type = Effect_Type(type_index);
	if (type == nullptr) {
		return(false);
	}
	if (owner->Is_Iron_Curtained()) {
		bool const penetrates = owner->IsForceShielded ? PhobosRules::Set_Or(type->PenetratesForceShield, type->IsPenetratesIronCurtain) : type->IsPenetratesIronCurtain;
		if (!penetrates) {
			return(false);
		}
	}
	TechnoTypeClass * const own_type = const_cast<TechnoTypeClass *>(owner->TClass);
	if (!Phobos_Techno_Allowed(owner, type->AffectsTarget, true)
		|| (type->AffectTypes.Count() > 0 && !type->AffectTypes.Is_In_List(own_type)) || type->IgnoreTypes.Is_In_List(own_type)) {
		return(false);
	}

	int const duration = params.DurationOverride != 0 ? params.DurationOverride : type->Duration;
	int type_count = 0;
	int source_count = 0;
	std::vector<size_t> matches;
	size_t shortest = Effects.size();
	for (size_t index = 0; index < Effects.size(); index++) {
		EffectStruct & effect = Effects[index];
		if (effect.Type != type_index) {
			continue;
		}
		type_count++;
		if (!type->IsCumulative) {
			if (PhobosRules::Refresh_Restarts(duration, effect.Duration, params.IsReplaceLongerDuration)) {
				Refresh(owner, effect, params.DurationOverride);
			} else if (type->IsAnimationResetOnReapply) {
				Remove_Status_Anim(effect.Anim);
			}
			return(false);
		}
		bool const same_source = effect.Is_From(invoker, source);
		if (same_source) {
			source_count++;
		}
		if (!params.IsCumulativeRefreshSameSourceOnly || same_source) {
			matches.push_back(index);
			if (shortest == Effects.size() || effect.Duration < Effects[shortest].Duration) {
				shortest = index;
			}
		}
	}

	if (type->IsCumulative) {
		PhobosRules::EffectAttachChoice const choice = PhobosRules::Cumulative_Choice(type_count, type->CumulativeMaxCount, source_count, params.CumulativeSourceMaxCount, params.IsCumulativeRefreshAll);
		if (choice == PhobosRules::EFFECT_ATTACH_REFRESH_ALL) {
			for (size_t index : matches) {
				Refresh(owner, Effects[index], params.DurationOverride);
			}
			return(false);
		}
		if (choice == PhobosRules::EFFECT_ATTACH_REFRESH_ONE) {
			if (shortest < Effects.size()) {
				EffectStruct & match = Effects[shortest];
				if (PhobosRules::Refresh_Restarts(duration, match.Duration, params.IsReplaceLongerDuration)) {
					Refresh(owner, match, params.DurationOverride);
				} else if (type->IsAnimationResetOnReapply) {
					Remove_Status_Anim(match.Anim);
				}
			}
			return(false);
		}
		if (params.IsCumulativeRefreshAll && params.IsCumulativeRefreshAllOnAttach) {
			for (size_t index : matches) {
				Refresh(owner, Effects[index], params.DurationOverride);
			}
		}
	}

	EffectStruct added;
	added.Type = type_index;
	added.DurationOverride = params.DurationOverride;
	added.Delay = params.Delay;
	added.InitialDelay = params.InitialDelay;
	added.RecreationDelay = params.RecreationDelay;
	added.IsSelfOwned = self_owned;
	added.IsInitialized = params.InitialDelay <= 0;
	added.Invoker = invoker;
	added.InvokerHouse = invoker_house;
	added.Source = source;

	// The new effect's own armor multiplier counts for Duration.ApplyArmorMultOnTarget, a limited one when it would
	// apply to a hit from the invoker's house.
	double armor = 1.0;
	if (type->IsDurationApplyArmorMultOnTarget && duration > 0) {
		armor = Damage_Armor_Multiplier(owner);
		bool applies = !type->IsRestrictedArmorMultiplier;
		if (!applies) {
			applies = (type->ArmorMultiplierChance >= 1.0 || Random_Double(0.0, 1.0) <= type->ArmorMultiplierChance)
				&& Phobos_House_Allowed(type->ArmorMultiplierHouses, owner->House, invoker_house);
			if (applies && type->ArmorMultiplierDelay > 0) {
				added.ArmorReadyFrame = Frame + type->ArmorMultiplierDelay;
			}
		}
		if (applies) {
			armor *= type->ArmorMultiplier;
		}
	}
	bool const apply_firepower = type->IsDurationApplyFirepowerMult && invoker != nullptr;
	added.Duration = PhobosRules::Effect_Duration(duration, apply_firepower, apply_firepower ? Firer_Damage_Multiplier(invoker) : 1.0, type->IsDurationApplyArmorMultOnTarget, armor);
	Effects.push_back(added);
	IsAttachUnannounced = true;
	Referrer_Added(owner, added.Invoker);
	Referrer_Added(owner, added.Source);
	if (type->Tint.Is_Set()) {
		Phobos_Tint_Changed(owner);
	}
	AUTOTEST_LOG("attached effect %s on %s duration %d\n", type->Name.c_str(), owner->TClass->Name(), added.Duration);
	return(true);
}


// Restarts an instance's duration, without counting its own armor multiplier again.
void PhobosEffectsClass::Refresh(TechnoClass * owner, EffectStruct & effect, int duration_override)
{
	EffectTypeClass const & type = effect.Kind();
	int duration = duration_override != 0 ? duration_override : (effect.DurationOverride != 0 ? effect.DurationOverride : type.Duration);
	bool const apply_firepower = type.IsDurationApplyFirepowerMult && effect.Invoker != nullptr;
	bool const apply_armor = type.IsDurationApplyArmorMultOnTarget && duration > 0;
	duration = PhobosRules::Effect_Duration(duration, apply_firepower, apply_firepower ? Firer_Damage_Multiplier(effect.Invoker) : 1.0,
		apply_armor, apply_armor ? Damage_Armor_Multiplier(owner) : 1.0);
	effect.Duration = duration;
	IsAttachUnannounced = true;
	if (type.IsAnimationResetOnReapply) {
		Remove_Status_Anim(effect.Anim);
	}
}


bool PhobosEffectsClass::Reset_If_Recreatable(EffectStruct & effect)
{
	if (effect.RecreationDelay < 0) {
		return(false);
	}
	Remove_Status_Anim(effect.Anim);
	effect.Duration = 0;
	effect.CurrentDelay = effect.RecreationDelay;
	effect.IsRefreshPending = true;
	return(true);
}


/// <summary>
/// One frame of one instance: its InitialDelay, then its delay before it comes back, then its duration. An instance
/// with a delay that runs out starts the delay again; one without stays at 0 until the list removes it.
/// </summary>
void PhobosEffectsClass::Update(TechnoClass * owner, EffectStruct & effect)
{
	EffectTypeClass const & type = effect.Kind();
	if (effect.InitialDelay > 0) {
		effect.InitialDelay--;
		return;
	}
	if (!effect.IsInitialized) {
		effect.IsInitialized = true;
		IsAttachUnannounced = true;
		Scale_Rearm(owner, Current_Timer_ROF(type));
		Decloak_If_Forced(owner, *this);
	}
	if (effect.CurrentDelay > 0) {
		if (!Discard_Now(owner, effect)) {
			effect.CurrentDelay--;
			if (effect.CurrentDelay == 0) {
				effect.IsRefreshPending = true;
			}
		}
		return;
	}
	if (effect.IsRefreshPending) {
		if (!Discard_Now(owner, effect)) {
			Refresh(owner, effect, 0);
			effect.IsRefreshPending = false;
			Decloak_If_Forced(owner, *this);
		}
		return;
	}
	if (effect.Duration > 0) {
		effect.Duration--;
	}
	if (effect.Duration == 0) {
		if (effect.Delay < 0) {
			return;
		}
		effect.CurrentDelay = effect.Delay;
		if (effect.Delay > 0 || Discard_Now(owner, effect)) {
			Remove_Status_Anim(effect.Anim);
			if (effect.Delay == 0) {
				effect.IsRefreshPending = true;
			}
		} else {
			Refresh(owner, effect, 0);
		}
		return;
	}
	if (type.IsPowered) {
		effect.IsOnline = Phobos_Powered_Online(owner);
	}
	Update_Anim(owner, effect, false);
}


/// <summary>
/// Whether a DiscardOn condition holds for the object now. A still object sent to harvest the Tiberium it stands on
/// meets none of them, with DiscardOn.ConsiderHarvestingAsStationary=no, until it starts harvesting.
/// </summary>
bool PhobosEffectsClass::Discard_Now(TechnoClass const * owner, EffectStruct const & effect) const
{
	if (effect.IsDiscardPending) {
		return(true);
	}
	EffectTypeClass const & type = effect.Kind();
	unsigned const discard = type.DiscardOn;
	if (discard == 0) {
		return(false);
	}
	FootClass const * const foot = owner->As_FootClass();
	if (foot != NULL) {
		FootDiscard const state = Foot_Discard(foot, type);
		if (state != FOOT_DISCARD_OTHER) {
			return(state == FOOT_DISCARD_NOW);
		}
	}
	BuildingClass const * const building = owner->As_BuildingClass();
	if (building != NULL && building->Get_Mission() == MISSION_DECONSTRUCTION) {
		unsigned const condition = building->ArchiveTarget != NULL ? PhobosRules::DISCARD_UNDEPLOYING : PhobosRules::DISCARD_SELLING;
		if ((discard & condition) != 0) {
			return(true);
		}
	}
	if ((discard & PhobosRules::DISCARD_AMMO) != 0 && PhobosRules::Ammo_In_Bounds(owner->Ammo, type.DiscardOnAmmoMinimum, type.DiscardOnAmmoMaximum)) {
		return(true);
	}
	if ((discard & PhobosRules::DISCARD_HEALTH) != 0 && PhobosRules::Health_In_Threshold(owner->Get_Health_Ratio(), type.DiscardOnHealthAbove, type.DiscardOnHealthBelow)) {
		return(true);
	}
	if ((discard & PhobosRules::DISCARD_DRAIN) != 0 && owner->DrainingMe != NULL) {
		return(true);
	}
	if ((discard & PhobosRules::DISCARD_LANDTYPE) != 0 && type.DiscardOnLandTypes != 0) {
		CellClass const * const cell = owner->Get_Cell_Ptr();
		LandType const land = cell != NULL ? cell->Land_Type() : LAND_NONE;
		if (land != LAND_NONE && (type.DiscardOnLandTypes & (1u << land)) != 0) {
			return(true);
		}
	}
	if ((discard & PhobosRules::DISCARD_MISSION) != 0) {
		std::vector<int> const & missions = !owner->House->Is_Human_Player() && type.IsDiscardOnAIMissionsSet ? type.DiscardOnAIMissions : type.DiscardOnMissions;
		if (std::find(missions.begin(), missions.end(), (int)owner->Get_Mission()) != missions.end()) {
			return(true);
		}
	}
	if ((discard & PhobosRules::DISCARD_SEQUENCE) != 0 && !type.DiscardOnSequences.empty()) {
		InfantryClass const * const infantry = owner->As_InfantryClass();
		bool const immediate = PhobosRules::Set_Or(type.DiscardOnSequencesImmediate, Rule->IsDiscardOnSequencesImmediate);
		if (infantry != NULL && PhobosRules::Sequence_Discards(type.DiscardOnSequences, immediate, effect.LastSequence, infantry->Doing)) {
			return(true);
		}
	}
	return(Target_Range_Discards(owner, type));
}


/*
 * A moving object meets DiscardOn=move, and a still one stationary, or harvesting while it harvests with
 * DiscardOn.ConsiderHarvestingAsStationary=no. A still object on its way to harvest Tiberium it stands on then meets
 * no condition at all; any other object goes on to the other conditions.
 */
PhobosEffectsClass::FootDiscard PhobosEffectsClass::Foot_Discard(FootClass const * foot, EffectTypeClass const & type)
{
	unsigned const discard = type.DiscardOn;
	unsigned condition = PhobosRules::DISCARD_STATIONARY;
	if (Foot_Is_Moving(foot, type)) {
		condition = PhobosRules::DISCARD_MOVE;
	} else if (!PhobosRules::Set_Or(type.DiscardOnConsiderHarvestingAsStationary, Rule->IsDiscardOnConsiderHarvestingAsStationary)) {
		CellClass const * const cell = foot->Get_Cell_Ptr();
		if (Foot_Is_Harvesting(foot)) {
			condition = PhobosRules::DISCARD_HARVESTING;
		} else if (foot->Get_Mission() == MISSION_HARVEST && cell != NULL && cell->Land_Type() == LAND_TIBERIUM) {
			return(FOOT_DISCARD_NEVER);
		}
	}
	return((discard & condition) != 0 ? FOOT_DISCARD_NOW : FOOT_DISCARD_OTHER);
}


/*
 * DiscardOn=inrange and outofrange compare the distance to the object's target with DiscardOn.RangeOverride, or with
 * the range of the weapon the object would use on it.
 */
bool PhobosEffectsClass::Target_Range_Discards(TechnoClass const * owner, EffectTypeClass const & type)
{
	bool const in_range = (type.DiscardOn & PhobosRules::DISCARD_INRANGE) != 0;
	bool const out_of_range = (type.DiscardOn & PhobosRules::DISCARD_OUTOFRANGE) != 0;
	if ((!in_range && !out_of_range) || owner->TarCom == NULL) {
		return(false);
	}
	int range = -1;
	if (type.DiscardOnRangeOverride.has_value()) {
		range = *type.DiscardOnRangeOverride;
	} else {
		int const which = owner->What_Weapon_Should_I_Use(owner->TarCom);
		if (owner->Get_Class_Weapon_Data(which)->Weapon != NULL) {
			range = owner->Weapon_Range(which);
		}
	}
	return(PhobosRules::Range_Discards(in_range, out_of_range, owner->Distance(owner->TarCom->Center_Coord()), range));
}


// With Animation.UseInvokerAsOwner the animation counts as made by the invoker of the effect, rather than by the object it is on.
static void Note_Effect_Invoker(AnimClass * anim, EffectTypeClass const & type, TechnoClass const * invoker, HouseClass const * house)
{
	if (anim != nullptr && type.IsAnimationUseInvokerAsOwner) {
		anim->Set_Invoker(const_cast<TechnoClass *>(invoker), house);
	}
}


/*
 * The animation shows while the effect runs and the object is on the map and uncloaked. Animation.OfflineAction and
 * Animation.TemporalAction hide it for Hides; their other values leave it showing.
 */
void PhobosEffectsClass::Update_Anim(TechnoClass * owner, EffectStruct & effect, bool warped)
{
	EffectTypeClass const & type = effect.Kind();
	if (type.IsCumulative && type.CumulativeAnimations.Count() > 0) {
		Update_Cumulative_Anim(owner, effect, warped);
		return;
	}
	bool const show = type.Animation != nullptr && Anim_Shows(owner, effect, type.Animation, warped);
	if (!show) {
		Remove_Status_Anim(effect.Anim);
		return;
	}
	if (effect.Anim == nullptr) {
		HouseClass const * const house = type.IsAnimationUseInvokerAsOwner && effect.InvokerHouse != nullptr ? effect.InvokerHouse : owner->House;
		effect.Anim = Create_Status_Anim(owner, type.Animation, house);
		Note_Effect_Invoker(effect.Anim, type, effect.Invoker, effect.InvokerHouse);
	}
	if (effect.Anim != nullptr) {
		effect.Anim->DrawOffset = Anim_Offset(type);
		Apply_Anim_Action(effect.Anim, !effect.IsOnline ? type.AnimationOfflineAction : (warped ? type.AnimationTemporalAction : PhobosRules::EFFECT_ANIM_NONE));
	}
}


// Whether an effect's animation shows: the object is on the map and uncloaked, no effect in HideIfAttachedWith is
// active, and the off-line and warped states of the object do not hide it.
bool PhobosEffectsClass::Anim_Shows(TechnoClass const * owner, EffectStruct const & effect, AnimTypeClass const * anim, bool warped) const
{
	EffectTypeClass const & type = effect.Kind();
	return(!owner->IsInLimbo && Status_Anim_Outlasts_Cloak(owner, anim)
		&& (effect.IsOnline || type.AnimationOfflineAction != PhobosRules::EFFECT_ANIM_HIDES)
		&& (!warped || type.AnimationTemporalAction != PhobosRules::EFFECT_ANIM_HIDES)
		&& !Anim_Hidden_By_Other(type));
}


bool PhobosEffectsClass::Anim_Hidden_By_Other(EffectTypeClass const & type) const
{
	return(std::any_of(type.AnimationHideIfAttachedWith.begin(), type.AnimationHideIfAttachedWith.end(), [this](int hider) {
		return(Active_Count(hider) > 0);
	}));
}


Point2D PhobosEffectsClass::Anim_Offset(EffectTypeClass const & type) const
{
	for (EffectAnimOffset const & rule : type.AnimationDrawOffsets) {
		bool const met = std::all_of(rule.RequiredTypes.begin(), rule.RequiredTypes.end(), [this](int required) {
			return(Active_Count(required) > 0);
		});
		if (met) {
			return(Point2D(rule.X, rule.Y));
		}
	}
	return(Point2D(0, 0));
}


/*
 * A cumulative type with CumulativeAnimations shows one animation for all its instances, held by the active instance
 * with the longest time left (an endless one outlasts the rest). The animation follows the number of active instances;
 * when it changes the new one starts over, or with CumulativeAnimations.RestartOnChange=no starts at the same share of
 * its length.
 */
void PhobosEffectsClass::Update_Cumulative_Anim(TechnoClass * owner, EffectStruct & effect, bool warped)
{
	EffectTypeClass const & type = effect.Kind();
	EffectStruct * holder = nullptr;
	int count = 0;
	for (EffectStruct & other : Effects) {
		if (other.Type != effect.Type || !other.Is_Active()) {
			continue;
		}
		count++;
		bool const outlasts = holder == nullptr || (other.Duration < 0 ? holder->Duration >= 0 : (holder->Duration >= 0 && other.Duration > holder->Duration));
		if (outlasts) {
			holder = &other;
		}
	}
	if (holder != &effect) {
		if (effect.Anim != nullptr) {
			if (holder != nullptr && holder->Anim == nullptr) {
				holder->Anim = effect.Anim;
				effect.Anim = nullptr;
			} else {
				Remove_Status_Anim(effect.Anim);
			}
		}
		return;
	}

	AnimTypeClass * const wanted = const_cast<AnimTypeClass *>(type.CumulativeAnimations[PhobosRules::Cumulative_Anim_Index(count, type.CumulativeAnimationsCountIncrement, (size_t)type.CumulativeAnimations.Count())]);
	if (!Anim_Shows(owner, effect, wanted, warped)) {
		Remove_Status_Anim(effect.Anim);
		return;
	}
	int share_stage = -1;
	int share_count = 1;
	if (effect.Anim != nullptr && effect.Anim->Class != wanted) {
		if (!type.IsCumulativeAnimationsRestartOnChange) {
			share_stage = effect.Anim->Fetch_Stage();
			share_count = std::max(effect.Anim->Stage_Count(), 1);
		}
		Remove_Status_Anim(effect.Anim);
	}
	if (effect.Anim == nullptr) {
		HouseClass const * const house = type.IsAnimationUseInvokerAsOwner && effect.InvokerHouse != nullptr ? effect.InvokerHouse : owner->House;
		effect.Anim = Create_Status_Anim(owner, wanted, house);
		Note_Effect_Invoker(effect.Anim, type, effect.Invoker, effect.InvokerHouse);
		AUTOTEST_LOG("cumulative animation %s on %s for %d instances\n", wanted->Name(), owner->TClass->Name(), count);
		if (effect.Anim != nullptr && share_stage >= 0) {
			effect.Anim->Set_Stage(share_stage * effect.Anim->Stage_Count() / share_count);
		}
	}
	if (effect.Anim != nullptr) {
		effect.Anim->DrawOffset = Anim_Offset(type);
		Apply_Anim_Action(effect.Anim, !effect.IsOnline ? type.AnimationOfflineAction : (warped ? type.AnimationTemporalAction : PhobosRules::EFFECT_ANIM_NONE));
	}
}


void PhobosEffectsClass::Hand_On_Anim(EffectStruct & ending)
{
	EffectTypeClass const & type = ending.Kind();
	if (ending.Anim == nullptr || !type.IsCumulative || type.CumulativeAnimations.Count() == 0) {
		return;
	}
	EffectStruct * heir = nullptr;
	for (EffectStruct & other : Effects) {
		if (&other == &ending || other.Type != ending.Type || !other.Is_Active()) {
			continue;
		}
		bool const outlasts = heir == nullptr || (other.Duration < 0 ? heir->Duration >= 0 : (heir->Duration >= 0 && other.Duration > heir->Duration));
		if (outlasts) {
			heir = &other;
		}
	}
	if (heir != nullptr && heir->Anim == nullptr) {
		heir->Anim = ending.Anim;
		ending.Anim = nullptr;
	}
}


/// <summary>
/// Counts down every instance and ends those that expired or met a DiscardOn condition, firing their ExpireWeapon.
/// The object's own AttachEffect.AttachTypes are attached on its first frame. Nothing counts down while the object
/// is off the map or being warped out by a temporal weapon.
/// </summary>
void PhobosEffectsClass::AI(TechnoClass * owner)
{
	if (!IsSelfAttached) {
		IsSelfAttached = true;
		Attach_List(owner, owner->TClass->EffectAttach, owner, owner->House, owner, true, true);
		Attach_Country(owner);
	}
	if (Effects.empty() || owner->IsInLimbo) {
		return;
	}
	if (owner->IsBeingWarpedOut) {
		for (EffectStruct & effect : Effects) {
			if (effect.Anim != nullptr) {
				Update_Anim(owner, effect, true);
			}
		}
		return;
	}

	std::vector<ExpireShot> shots;
	for (size_t index = 0; index < Effects.size();) {
		EffectStruct & effect = Effects[index];
		Update(owner, effect);
		bool const expired = effect.Has_Expired();
		bool const discard = effect.Is_Active_Ignoring_Power() && Discard_Now(owner, effect);
		if ((effect.Kind().DiscardOn & PhobosRules::DISCARD_SEQUENCE) != 0) {
			InfantryClass const * const infantry = owner->As_InfantryClass();
			effect.LastSequence = infantry != NULL ? infantry->Doing : DO_NOTHING;
		}
		if (!expired && !discard) {
			index++;
			continue;
		}
		effect.IsDiscardPending = false;
		Add_Expire_Shot(owner, effect, expired ? PhobosRules::EXPIRE_ON_EXPIRE : PhobosRules::EXPIRE_ON_DISCARD, shots, false);
		if (discard && Reset_If_Recreatable(effect)) {
			index++;
			continue;
		}
		Hand_On_Anim(effect);
		Remove_Status_Anim(effect.Anim);
		bool const tinted = effect.Kind().Tint.Is_Set();
		Referrer_Removed(owner, Effects[index].Invoker);
		Referrer_Removed(owner, Effects[index].Source);
		Effects.erase(Effects.begin() + index);
		if (tinted) {
			Phobos_Tint_Changed(owner);
		}
	}
	Fire_Expire_Shots(owner, shots);

	// The triggers can change the effects, so they hear of a new one only here.
	if (IsAttachUnannounced) {
		IsAttachUnannounced = false;
		Spring_Tag_If_Waiting(*owner, (TEventType)PHOBOS_EVENT_EFFECT_ATTACHED, NULL);
	}
}


/*
 * Removes the animations of an object leaving the map, and ends the effects with DiscardOn=entry. An ended effect
 * with an AttachEffect.RecreationDelay comes back after it; the others fire their ExpireWeapon for discard. No
 * weapon fires while a scenario is set up or cleared.
 */
void PhobosEffectsClass::Limbo(TechnoClass * owner)
{
	std::vector<ExpireShot> shots;
	for (size_t index = 0; index < Effects.size();) {
		EffectStruct & effect = Effects[index];
		Remove_Status_Anim(effect.Anim);
		if ((effect.Kind().DiscardOn & PhobosRules::DISCARD_ENTRY) == 0 || Reset_If_Recreatable(effect)) {
			index++;
			continue;
		}
		Add_Expire_Shot(owner, effect, PhobosRules::EXPIRE_ON_DISCARD, shots, false);
		Referrer_Removed(owner, Effects[index].Invoker);
		Referrer_Removed(owner, Effects[index].Source);
		Effects.erase(Effects.begin() + index);
	}
	if (!ScenarioInit && owner->Strength > 0) {
		Fire_Expire_Shots(owner, shots);
	}
}


void PhobosEffectsClass::Destroyed(TechnoClass * owner)
{
	std::vector<ExpireShot> shots;
	std::vector<int> fired_once;
	for (EffectStruct const & effect : Effects) {
		EffectTypeClass const & type = effect.Kind();
		if (type.ExpireWeapon == nullptr || (type.ExpireWeaponTriggerOn & PhobosRules::EXPIRE_ON_DEATH) == 0) {
			continue;
		}
		if (type.IsCumulative && type.IsExpireWeaponCumulativeOnlyOnce) {
			if (std::find(fired_once.begin(), fired_once.end(), effect.Type) != fired_once.end()) {
				continue;
			}
			fired_once.push_back(effect.Type);
		}
		Add_Expire_Shot(owner, effect, PhobosRules::EXPIRE_ON_DEATH, shots, true);
	}
	Fire_Expire_Shots(owner, shots);
}


/// <summary>
/// Sets off, on the object that destroyed the owner, the RevengeWeapon of the owner's type and of each active effect,
/// when its RevengeWeapon.AffectsHouse allows that object's owner. The warhead's SuppressRevengeWeapons stops them.
/// Nothing goes off when that object has already been removed from the game.
/// </summary>
void PhobosEffectsClass::Revenge(TechnoClass * owner, TechnoClass * source, WarheadTypeClass const * warhead) const
{
	if (source == nullptr || !source->IsActive) {
		return;
	}
	auto const suppressed = [warhead](WeaponTypeClass const * weapon) {
		return(warhead != nullptr && warhead->EffectSuppress.Suppresses_Revenge(weapon));
	};
	std::vector<ExpireShot> shots;
	TechnoTypeClass const * const type = owner->TClass;
	if (type->RevengeWeapon != nullptr && !suppressed(type->RevengeWeapon) && Phobos_House_Allowed(type->RevengeWeaponHouses, owner->House, source->House)) {
		shots.push_back({type->RevengeWeapon, owner, owner->House});
	}
	for (EffectStruct const & effect : Effects) {
		EffectTypeClass const & kind = effect.Kind();
		if (!effect.Is_Active() || kind.RevengeWeapon == nullptr || suppressed(kind.RevengeWeapon)) {
			continue;
		}
		ExpireShot shot = {kind.RevengeWeapon, nullptr, nullptr};
		if (Shot_Owner(owner, effect, kind.IsRevengeWeaponUseInvokerAsOwner, kind.RevengeWeaponHouses, source->House, shot.Firer, shot.House)) {
			shots.push_back(shot);
		}
	}
	for (ExpireShot const & shot : shots) {
		AUTOTEST_LOG("revenge weapon %s of %s on %s\n", shot.Weapon->Name(), owner->TClass->Name(), source->TClass->Name());
		source->Detonate_Weapon_On_Self(shot.Weapon, shot.Weapon->Attack, shot.Firer, shot.House);
	}
}


/// <summary>
/// Deals damage the owner took back to the object that dealt it, once for each active effect with ReflectDamage=yes
/// whose ReflectDamage.Delay has run out, on its ReflectDamage.Chance and when its ReflectDamage.AffectsHouse allows
/// the attacking house. A hit by a warhead being reflected now is not reflected, and the hit's warhead can stop the
/// reflection with SuppressReflectDamage.
/// </summary>
void PhobosEffectsClass::Reflect(TechnoClass * owner, int damage, WarheadTypeClass const * warhead, TechnoClass * source, HouseClass const * source_house)
{
	if (damage <= 0 || source == nullptr || !source->IsActive || warhead == nullptr || Is_Reflecting(warhead) || !Any_Active(&EffectTypeClass::IsReflectDamage)) {
		return;
	}
	EffectSuppressRules const & suppress = warhead->EffectSuppress;
	bool const by_type = !suppress.SuppressReflectDamageTypes.empty();
	bool const by_group = !suppress.SuppressReflectDamageGroups.empty();
	if (suppress.IsSuppressReflectDamage && !by_type && !by_group) {
		return;
	}

	struct ReflectShot
	{
		WarheadTypeClass const * Warhead;
		int Damage;
		bool IsDetonate;
		TechnoClass * Firer;
		HouseClass * House;
	};
	std::vector<ReflectShot> shots;
	for (EffectStruct & effect : Effects) {
		EffectTypeClass const & kind = effect.Kind();
		if (!effect.Is_Active() || !kind.IsReflectDamage || Frame < effect.ReflectReadyFrame) {
			continue;
		}
		if (kind.ReflectDamageChance < 1.0 && Random_Double(0.0, 1.0) > kind.ReflectDamageChance) {
			continue;
		}
		if (suppress.IsSuppressReflectDamage && ((by_type && std::find(suppress.SuppressReflectDamageTypes.begin(), suppress.SuppressReflectDamageTypes.end(), effect.Type) != suppress.SuppressReflectDamageTypes.end())
			|| (by_group && kind.Is_In_Group(suppress.SuppressReflectDamageGroups)))) {
			continue;
		}
		ReflectShot shot;
		if (!Shot_Owner(owner, effect, kind.IsReflectDamageUseInvokerAsOwner, kind.ReflectDamageHouses, source_house, shot.Firer, shot.House)) {
			continue;
		}
		shot.Warhead = kind.ReflectDamageWarhead != nullptr ? kind.ReflectDamageWarhead : Rule->C4Warhead;
		shot.Damage = kind.ReflectDamageOverride.value_or((int)(damage * kind.ReflectDamageMultiplier));
		shot.IsDetonate = kind.IsReflectDamageWarheadDetonate;
		if (kind.ReflectDamageDelay > 0) {
			effect.ReflectReadyFrame = Frame + kind.ReflectDamageDelay;
		}
		if (shot.Warhead != nullptr) {
			shots.push_back(shot);
		}
	}

	for (ReflectShot const & shot : shots) {
		if (!source->IsActive) {
			break;
		}
		AUTOTEST_LOG("reflect damage %d %s from %s to %s\n", shot.Damage, shot.Warhead->Name(), owner->TClass->Name(), source->TClass->Name());
		ReflectingWarheads.push_back(shot.Warhead);
		if (shot.IsDetonate) {
			Detonate_Warhead_At(source->Center_Coord(), source, shot.Warhead, shot.Damage, shot.Firer, shot.House, true, false);
		} else {
			int amount = shot.Damage;
			source->Take_Damage(amount, 0, shot.Warhead, shot.Firer, false, false, shot.House);
		}
		ReflectingWarheads.pop_back();
	}
}


void PhobosEffectsClass::Clear(void)
{
	for (EffectStruct & effect : Effects) {
		Remove_Status_Anim(effect.Anim);
	}
	Effects.clear();
}


// Forgets a removed animation or invoker. An effect with DiscardOn=invokerdie ends when its invoker is removed.
void PhobosEffectsClass::Detach(TechnoClass const * owner, AbstractClass const * target)
{
	for (EffectStruct & effect : Effects) {
		if (effect.Anim == target) {
			effect.Anim = nullptr;
		}
		if (effect.Source == target) {
			Set_Ref(owner, effect.Source, nullptr);
		}
		if (effect.Invoker == target) {
			Set_Ref(owner, effect.Invoker, nullptr);
			if ((effect.Kind().DiscardOn & PhobosRules::DISCARD_INVOKERDIE) != 0) {
				effect.IsDiscardPending = true;
			}
		}
	}
}


void PhobosEffectsClass::Serialize(SaveStreamClass & stream)
{
	stream.Serialize(Effects);
	stream.Serialize(IsSelfAttached);
	if (stream.Revision() >= COMPUTER_AI_REVISION) {
		stream.Serialize(IsAttachUnannounced);
	}
}


void PhobosEffectsClass::Compute_CRC(CRCEngine & crc) const
{
	crc(int(Effects.size()));
	for (EffectStruct const & effect : Effects) {
		crc(effect.Type);
		crc(effect.Duration);
		crc(effect.CurrentDelay);
		crc(effect.InitialDelay);
	}
}


// Whether an active effect ends on the condition; Phobos counts shots and hits only then.
bool PhobosEffectsClass::Any_Active_Discard(unsigned condition) const
{
	return(std::any_of(Effects.begin(), Effects.end(), [condition](EffectStruct const & effect) {
		return(effect.Is_Active() && (effect.Kind().DiscardOn & condition) != 0);
	}));
}


void PhobosEffectsClass::Note_Fired(void)
{
	if (!Any_Active_Discard(PhobosRules::DISCARD_FIRING)) {
		return;
	}
	for (EffectStruct & effect : Effects) {
		EffectTypeClass const & type = effect.Kind();
		if ((type.DiscardOn & PhobosRules::DISCARD_FIRING) != 0 && ++effect.FiringCount >= type.DiscardOnFiringCount) {
			effect.IsDiscardPending = true;
		}
	}
}


void PhobosEffectsClass::Note_Damaged(TechnoClass const * owner, HouseClass const * source_house)
{
	if (!Any_Active_Discard(PhobosRules::DISCARD_RECEIVEDDAMAGE)) {
		return;
	}
	for (EffectStruct & effect : Effects) {
		EffectTypeClass const & type = effect.Kind();
		if ((type.DiscardOn & PhobosRules::DISCARD_RECEIVEDDAMAGE) != 0 && Phobos_House_Allowed(type.DiscardOnReceivedDamageHouses, owner->House, source_house)
			&& ++effect.ReceivedDamageCount >= type.DiscardOnReceivedDamageCount) {
			effect.IsDiscardPending = true;
		}
	}
}


// Attaches the owner's country's AttachEffect.AttachTypes, with the object as invoker and source.
void PhobosEffectsClass::Attach_Country(TechnoClass * owner)
{
	Attach_List(owner, owner->House->Class->EffectAttach, owner, owner->House, owner, false, true);
}


void PhobosEffectsClass::Owner_Changed(TechnoClass * owner)
{
	HouseTypeClass const * const country = owner->House->Class;
	if (IsSelfAttached && !country->EffectAttach.AttachTypes.empty()
		&& PhobosRules::Set_Or(country->AttachEffectAttachOnOwnerChange, Rule->IsAttachEffectsAttachOnOwnerChange)) {
		Attach_Country(owner);
	}
}


void PhobosEffectsClass::Note_Owner_Change(TechnoClass const * owner, bool was_human, bool is_human)
{
	if (!Any_Active_Discard(PhobosRules::DISCARD_OWNERCHANGE)) {
		return;
	}
	bool const is_revert = owner->TechnoState->IsRevertingOwner;
	bool const is_passenger = owner->Transporter != NULL;
	for (EffectStruct & effect : Effects) {
		EffectTypeClass const & type = effect.Kind();
		if ((type.DiscardOn & PhobosRules::DISCARD_OWNERCHANGE) == 0) {
			continue;
		}
		if (is_revert && type.IsDiscardOnOwnerChangeRevertIgnored) {
			effect.IsDiscardPending = false;
			continue;
		}
		if (PhobosRules::Owner_Change_Kills(type.IsDiscardOnOwnerChangeHumanToComputer, type.IsDiscardOnOwnerChangeComputerToHuman, was_human, is_human)) {
			effect.IsDiscardPending = true;
		}
		if (is_passenger && !is_revert) {
			effect.IsDiscardPending = false;
		}
	}
}


double PhobosEffectsClass::Product(double EffectTypeClass::* member) const
{
	bool const armor = member == &EffectTypeClass::ArmorMultiplier;
	double value = 1.0;
	for (EffectStruct const & effect : Effects) {
		EffectTypeClass const & type = effect.Kind();
		if (effect.Is_Active() && !(armor && type.IsRestrictedArmorMultiplier)) {
			value *= type.*member;
		}
	}
	return(value);
}


double PhobosEffectsClass::Hit_Armor_Multiplier(TechnoClass * owner, WarheadTypeClass const * warhead, HouseClass const * attacker)
{
	double value = 1.0;
	for (EffectStruct & effect : Effects) {
		EffectTypeClass const & type = effect.Kind();
		if (!effect.Is_Active() || !type.IsRestrictedArmorMultiplier || Frame < effect.ArmorReadyFrame) {
			continue;
		}
		if (type.ArmorMultiplierChance < 1.0 && Random_Double(0.0, 1.0) > type.ArmorMultiplierChance) {
			continue;
		}
		if (!Phobos_House_Allowed(type.ArmorMultiplierHouses, attacker, owner->House)) {
			continue;
		}
		if (warhead != NULL && (type.ArmorMultiplierDisallowWarheads.Is_In_List(warhead)
			|| (type.ArmorMultiplierAllowWarheads.Count() > 0 && !type.ArmorMultiplierAllowWarheads.Is_In_List(warhead)))) {
			continue;
		}
		value *= type.ArmorMultiplier;
		if (type.ArmorMultiplierDelay > 0) {
			effect.ArmorReadyFrame = Frame + type.ArmorMultiplierDelay;
		}
		Play_Random_Anim(type.ArmorMultiplierHitAnim, owner);
	}
	return(value);
}


bool PhobosEffectsClass::Any_Active(bool EffectTypeClass::* member) const
{
	return(std::any_of(Effects.begin(), Effects.end(), [member](EffectStruct const & effect) {
		return(effect.Is_Active() && effect.Kind().*member);
	}));
}


/// <summary>
/// The weapon's range after the WeaponRange.Multiplier and WeaponRange.ExtraRange of the active effects that allow
/// it. A range of -512, which reaches everywhere, is left alone.
/// </summary>
int PhobosEffectsClass::Weapon_Range(int range, WeaponTypeClass const * weapon) const
{
	if (Effects.empty() || range == -512) {
		return(range);
	}
	std::vector<double> multipliers;
	double extra = 0.0;
	for (EffectStruct const & effect : Effects) {
		EffectTypeClass const & type = effect.Kind();
		if (!effect.Is_Active() || (type.WeaponRangeMultiplier == 1.0 && type.WeaponRangeExtra == 0.0)) {
			continue;
		}
		if ((type.WeaponRangeAllowWeapons.Count() > 0 && !type.WeaponRangeAllowWeapons.Is_In_List(weapon)) || type.WeaponRangeDisallowWeapons.Is_In_List(weapon)) {
			continue;
		}
		multipliers.push_back(type.WeaponRangeMultiplier);
		extra += type.WeaponRangeExtra;
	}
	if (multipliers.empty()) {
		return(range);
	}
	return(PhobosRules::Effect_Weapon_Range(range, multipliers, extra));
}


double PhobosEffectsClass::Crit_Chance(double chance, WarheadTypeClass const * warhead) const
{
	double extra = 0.0;
	for (EffectStruct const & effect : Effects) {
		EffectTypeClass const & type = effect.Kind();
		if (!effect.Is_Active() || (type.CritMultiplier == 1.0 && type.CritExtraChance == 0.0)) {
			continue;
		}
		if ((type.CritAllowWarheads.Count() > 0 && !type.CritAllowWarheads.Is_In_List(warhead)) || type.CritDisallowWarheads.Is_In_List(warhead)) {
			continue;
		}
		chance *= type.CritMultiplier > 0.0 ? type.CritMultiplier : 0.0;
		extra += type.CritExtraChance;
	}
	return(chance + extra);
}


/// <summary>
/// Whether the object passes the weapon's tests: it has none of the AttachEffect.DisallowedTypes and the types in
/// DisallowedGroups, any one of them failing it unless Disallowed.Any=no, and it has the RequiredTypes and the types in
/// RequiredGroups, all of them unless Required.Any=yes. Only active instances count, filtered by source and house.
/// </summary>
bool PhobosEffectsClass::Meets_Requirements(EffectRequirementRules const & rules, TechnoClass const * firer, AbstractClass const * source) const
{
	InstanceFilter disallowed = {firer, source, rules.DisallowedHouses, rules.IsIgnoreFromSameSource, rules.IsSameSourceOnly};
	InstanceFilter required = disallowed;
	required.Houses = rules.RequiredHouses;
	bool const disallow_all = !rules.IsDisallowedAny;
	bool const require_all = !rules.IsRequiredAny;
	if (!rules.DisallowedTypes.empty() && Has_Effects(rules.DisallowedTypes, disallow_all, rules.DisallowedMinCounts, rules.DisallowedMaxCounts, disallowed)) {
		return(false);
	}
	if (!rules.DisallowedGroups.empty() && Has_Effects(Effect_Types_In_Groups(rules.DisallowedGroups), disallow_all, rules.DisallowedMinCounts, rules.DisallowedMaxCounts, disallowed)) {
		return(false);
	}
	if (!rules.RequiredTypes.empty() && !Has_Effects(rules.RequiredTypes, require_all, rules.RequiredMinCounts, rules.RequiredMaxCounts, required)) {
		return(false);
	}
	if (!rules.RequiredGroups.empty() && !Has_Effects(Effect_Types_In_Groups(rules.RequiredGroups), require_all, rules.RequiredMinCounts, rules.RequiredMaxCounts, required)) {
		return(false);
	}
	return(true);
}


/// <summary>
/// Whether the object has active instances of any of the types, or of every one with require_all; with require_all an
/// empty list passes. A cumulative type counts when its number of instances is within its entries of min_counts and
/// max_counts.
/// </summary>
bool PhobosEffectsClass::Has_Effects(std::vector<int> const & types, bool require_all, std::vector<int> const & min_counts, std::vector<int> const & max_counts, InstanceFilter const & filter) const
{
	for (size_t index = 0; index < types.size(); index++) {
		int const type = types[index];
		auto const counts = [type, &filter](EffectStruct const & effect) {
			return(effect.Type == type && filter.Matches(effect));
		};
		EffectTypeClass const * const kind = Effect_Type(type);
		bool matched;
		if (kind != nullptr && kind->IsCumulative) {
			int const count = (int)std::count_if(Effects.begin(), Effects.end(), counts);
			matched = PhobosRules::Effect_Count_Matches(count, min_counts, max_counts, index);
		} else {
			matched = std::any_of(Effects.begin(), Effects.end(), counts);
		}
		if (matched && !require_all) {
			return(true);
		}
		if (!matched && require_all) {
			return(false);
		}
	}
	return(require_all);
}


/*
 * An active instance counts unless the filter's houses refuse its invoker's house, seen from the house of the
 * filter's invoker. With both an invoker and a source, AttachEffect.IgnoreFromSameSource leaves out the instances
 * they attached and AttachEffect.SameSourceOnly every other one.
 */
bool PhobosEffectsClass::InstanceFilter::Matches(EffectStruct const & effect) const
{
	if (!effect.Is_Active()) {
		return(false);
	}
	if (Invoker != nullptr && Source != nullptr) {
		bool const same_source = effect.Is_From(Invoker, Source);
		if ((IsIgnoreFromSameSource && same_source) || (IsSameSourceOnly && !same_source)) {
			return(false);
		}
	}
	if (Invoker != nullptr && Houses != PhobosRules::HOUSE_ALL) {
		HouseClass const * const house = effect.Invoker != nullptr ? effect.Invoker->House : effect.InvokerHouse;
		if (!Phobos_House_Allowed(Houses, Invoker->House, house)) {
			return(false);
		}
	}
	return(true);
}


/// <summary>
/// Tests the techno target, or the firer with AttachEffect.CheckOnFirer, as Phobos does; with no such object, as for a
/// cell target without CheckOnFirer, the weapon may fire. The weapon's warhead is the source the same-source keys
/// compare.
/// </summary>
bool Effect_Requirements_Allow(EffectRequirementRules const & rules, WarheadTypeClass const * warhead, TechnoClass const * firer, AbstractClass const * target)
{
	if (!rules.Is_Set()) {
		return(true);
	}
	TechnoClass const * const checked = rules.IsCheckOnFirer ? firer : (target != nullptr ? target->As_TechnoClass() : nullptr);
	return(checked == nullptr || checked->AttachedEffects.Phobos.Meets_Requirements(rules, firer, warhead));
}


std::vector<int> PhobosEffectsClass::Laser_Trail_Types(void) const
{
	std::vector<int> types;
	for (EffectStruct const & effect : Effects) {
		int const type = effect.Kind().LaserTrailType;
		if (type >= 0) {
			types.push_back(type);
		}
	}
	return(types);
}


void PhobosEffectsClass::Remove_Types(TechnoClass * owner, EffectAttachRules const & rules, std::vector<int> const & types)
{
	for (size_t index = 0; index < types.size(); index++) {
		int const min_count = PhobosRules::List_Entry<int>(rules.CumulativeRemoveMinCounts, index, -1);
		int const max_count = PhobosRules::List_Entry<int>(rules.CumulativeRemoveMaxCounts, index, -1);
		std::vector<ExpireShot> shots;
		Remove_All_Of_Type(owner, types[index], min_count, max_count, shots);
		Fire_Expire_Shots(owner, shots);
	}
}


/// <summary>
/// Removes the instances of a type, as AttachEffect.RemoveTypes does: one of a type that is not cumulative, and of a
/// cumulative one none when fewer than min_count are active and at most max_count otherwise (0 or less for no limit).
/// An instance with an AttachEffect.RecreationDelay stays and comes back after it.
/// </summary>
/// <returns>int; The number of instances removed or reset.</returns>
int PhobosEffectsClass::Remove_All_Of_Type(TechnoClass * owner, int type, int min_count, int max_count, std::vector<ExpireShot> & shots)
{
	EffectTypeClass const * const kind = Effect_Type(type);
	if (kind == nullptr) {
		return(0);
	}
	int stack = kind->IsCumulative ? Active_Count(type) : -1;
	if (min_count > 0 && stack > -1 && min_count > stack) {
		return(0);
	}
	int removed = 0;
	for (size_t index = 0; index < Effects.size();) {
		if (max_count > 0 && removed >= max_count) {
			break;
		}
		EffectStruct & effect = Effects[index];
		if (effect.Type != type) {
			index++;
			continue;
		}
		removed++;
		Add_Expire_Shot(owner, effect, PhobosRules::EXPIRE_ON_REMOVE, shots, stack != 1);
		if (Reset_If_Recreatable(effect)) {
			index++;
			continue;
		}
		Hand_On_Anim(effect);
		Remove_Status_Anim(effect.Anim);
		Referrer_Removed(owner, Effects[index].Invoker);
		Referrer_Removed(owner, Effects[index].Source);
		Effects.erase(Effects.begin() + index);
		if (!kind->IsCumulative) {
			break;
		}
		stack--;
	}
	return(removed);
}


bool PhobosEffectsClass::Has_Active(char const * type_name) const
{
	return(std::any_of(Effects.begin(), Effects.end(), [type_name](EffectStruct const & effect) {
		return(effect.Is_Active() && stricmp(effect.Kind().Name.c_str(), type_name) == 0);
	}));
}


int PhobosEffectsClass::Active_Count(int type) const
{
	return((int)std::count_if(Effects.begin(), Effects.end(), [type](EffectStruct const & effect) {
		return(effect.Type == type && effect.Is_Active());
	}));
}


/*
 * Queues the effect's ExpireWeapon when it fires on this trigger. A cumulative ExpireWeapon.CumulativeOnlyOnce type
 * fires only when no other instance of it is active, and never when ignore_count is set. The weapon belongs to the
 * object, or with ExpireWeapon.UseInvokerAsOwner to the invoker, or to the invoker's house once the invoker is gone.
 */
void PhobosEffectsClass::Add_Expire_Shot(TechnoClass * owner, EffectStruct const & effect, unsigned trigger, std::vector<ExpireShot> & shots, bool ignore_count) const
{
	EffectTypeClass const & type = effect.Kind();
	if (type.ExpireWeapon == nullptr || (type.ExpireWeaponTriggerOn & trigger) == 0) {
		return;
	}
	if (trigger != PhobosRules::EXPIRE_ON_DEATH && type.IsCumulative && type.IsExpireWeaponCumulativeOnlyOnce && (ignore_count || Active_Count(effect.Type) >= 1)) {
		return;
	}
	ExpireShot shot = {type.ExpireWeapon, nullptr, nullptr};
	Shot_Owner(owner, effect, type.IsExpireWeaponUseInvokerAsOwner, PhobosRules::HOUSE_ALL, nullptr, shot.Firer, shot.House);
	shots.push_back(shot);
}


/// <summary>
/// The firer and house of a weapon or warhead an effect sets off: the object, or with use_invoker the effect's
/// invoker, or the invoker's house with no firer once the invoker is gone or houses refuses its owner.
/// </summary>
/// <returns>bool; Do houses allow the chosen house against the target house?</returns>
bool PhobosEffectsClass::Shot_Owner(TechnoClass * owner, EffectStruct const & effect, bool use_invoker, unsigned houses, HouseClass const * target_house, TechnoClass * & firer, HouseClass * & house)
{
	if (!use_invoker) {
		firer = owner;
		house = owner->House;
		return(Phobos_House_Allowed(houses, house, target_house));
	}
	if (effect.Invoker != nullptr && Phobos_House_Allowed(houses, effect.Invoker->House, target_house)) {
		firer = effect.Invoker;
		house = effect.Invoker->House;
		return(true);
	}
	firer = nullptr;
	house = effect.InvokerHouse;
	return(Phobos_House_Allowed(houses, house, target_house));
}


void PhobosEffectsClass::Fire_Expire_Shots(TechnoClass * owner, std::vector<ExpireShot> const & shots)
{
	for (ExpireShot const & shot : shots) {
		AUTOTEST_LOG("effect expire weapon %s on %s\n", shot.Weapon->Name(), owner->TClass->Name());
		owner->Detonate_Weapon_On_Self(shot.Weapon, shot.Weapon->Attack, shot.Firer, shot.House);
	}
}


void PhobosEffectsClass::Add_Tint(TechnoClass const * owner, PhobosRules::TintAmount & total) const
{
	std::vector<int> counted;
	for (EffectStruct const & effect : Effects) {
		EffectTypeClass const & kind = effect.Kind();
		if (!effect.Is_Active() || !kind.Tint.Is_Set() || !Phobos_Tint_Visible(kind.Tint.Houses, owner)) {
			continue;
		}
		if (kind.IsCumulative && !kind.IsTintCumulative) {
			if (std::find(counted.begin(), counted.end(), effect.Type) != counted.end()) {
				continue;
			}
			counted.push_back(effect.Type);
		}
		PhobosRules::Tint_Combine(total, kind.Tint.Amount());
	}
}


// Whether an effect type may stay on an object of the type: the object's kind and type pass its AffectsTarget,
// AffectTypes and IgnoreTypes.
static bool Effect_Fits(TechnoClass const * owner, EffectTypeClass const & kind)
{
	TechnoTypeClass * const type = const_cast<TechnoTypeClass *>(owner->TClass);
	return(Phobos_Techno_Allowed(owner, kind.AffectsTarget, true)
		&& (kind.AffectTypes.Count() == 0 || kind.AffectTypes.Is_In_List(type)) && !kind.IgnoreTypes.Is_In_List(type));
}


/// <summary>
/// Handles an object that changed type where it stands. An effect ends, setting off its ExpireWeapon for expiry, when
/// the new type does not suit it or when it may not move on a conversion (AllowTransfer.Convert) and the new type's
/// AttachEffect.AttachTypes does not list it. The new type's own effects are then attached, and an effect it already
/// has takes the longer duration.
/// </summary>
void PhobosEffectsClass::Convert(TechnoClass * owner)
{
	std::vector<ExpireShot> shots;
	EffectAttachRules const & own = owner->TClass->EffectAttach;
	for (size_t index = 0; index < Effects.size();) {
		EffectStruct & effect = Effects[index];
		EffectTypeClass const & kind = effect.Kind();
		bool const listed = std::find(own.AttachTypes.begin(), own.AttachTypes.end(), effect.Type) != own.AttachTypes.end();
		if (Effect_Fits(owner, kind) && (kind.Allows_Transfer(effect.IsSelfOwned, true) || listed)) {
			index++;
			continue;
		}
		Add_Expire_Shot(owner, effect, PhobosRules::EXPIRE_ON_EXPIRE, shots, false);
		AUTOTEST_LOG("effect %s ended by the change to %s\n", kind.Name.c_str(), owner->TClass->Name());
		Hand_On_Anim(effect);
		Remove_Status_Anim(effect.Anim);
		Referrer_Removed(owner, Effects[index].Invoker);
		Referrer_Removed(owner, Effects[index].Source);
		Effects.erase(Effects.begin() + index);
	}
	Fire_Expire_Shots(owner, shots);
	if (IsSelfAttached) {
		Attach_List(owner, own, owner, owner->House, owner, true, true);
	}
}


/// <summary>
/// Takes the effects of the object this one replaces by deploying or undeploying. An effect moves when its type allows
/// it (AllowTransfer) and suits this object. One that this object already has is not added again: a type that is not
/// cumulative, or a cumulative type at its Cumulative.MaxCount, keeps the longer duration of the two; another instance
/// of a cumulative type is added. The effects the object holds as invoker or source now name this object.
/// </summary>
void PhobosEffectsClass::Take_Over(TechnoClass * owner, TechnoClass * from)
{
	for (EffectStruct const & moved : from->AttachedEffects.Phobos.Effects) {
		EffectTypeClass const & kind = moved.Kind();
		if (!kind.Allows_Transfer(moved.IsSelfOwned, false) || !Effect_Fits(owner, kind)) {
			continue;
		}
		int count = 0;
		EffectStruct * match = nullptr;
		for (EffectStruct & present : Effects) {
			if (present.Type != moved.Type) {
				continue;
			}
			count++;
			if (!kind.IsCumulative) {
				match = &present;
				break;
			}
			if (present.Is_From(moved.Invoker, moved.Source) && (match == nullptr || present.Duration < match->Duration)) {
				match = &present;
			}
		}
		if (match != nullptr) {
			if (!kind.IsCumulative || (kind.CumulativeMaxCount >= 0 && count >= kind.CumulativeMaxCount)) {
				match->Duration = std::max(match->Duration, moved.Duration);
			}
			continue;
		}
		EffectStruct copy = moved;
		copy.Anim = nullptr;
		if (copy.Invoker == from) {
			copy.Invoker = owner;
		}
		if (copy.Source == from) {
			copy.Source = owner;
		}
		Effects.push_back(copy);
		Referrer_Added(owner, copy.Invoker);
		Referrer_Added(owner, copy.Source);
		AUTOTEST_LOG("effect %s moved to %s\n", kind.Name.c_str(), owner->TClass->Name());
	}
}
