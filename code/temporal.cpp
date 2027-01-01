/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "temporal.h"

#include "_map.h"
#include "_rules.h"
#include "anim.h"
#include "armortypes.h"
#include "autotest.h"
#include "combat.h"
#include "dbgprint.h"
#include "debugmode.h"
#include "building.h"
#include "builtype.h"
#include "cell.h"
#include "infantry.h"
#include "revent.h"
#include "rules.h"
#include "savestream.h"
#include "slaveman.h"
#include "techno.h"
#include "techtype.h"
#include "unit.h"
#include "unitservice.h"
#include "unittype.h"
#include "vox.h"
#include "warhead.h"
#include "weapon.h"

#include <cmath>


TemporalClass::TemporalClass(TechnoClass * owner) :
	Owner(owner),
	Target(nullptr),
	Next(nullptr),
	Prev(nullptr),
	WarpRemaining(0),
	WarpPerStep(0)
{
}


// The warp the owner given holds, if it holds one.
TemporalClass * TemporalClass::Of(TechnoClass * owner)
{
	return(owner != nullptr && owner->TemporalImUsing ? &*owner->TemporalImUsing : nullptr);
}


void TemporalClass::Clear(void)
{
	Set_Ref(Owner, Target, nullptr);
	Set_Ref(Owner, Next, nullptr);
	Set_Ref(Owner, Prev, nullptr);
}


/// <summary>
/// Can a temporal weapon warp the target (TemporalClass::CanWarpTarget, 0x71AE50)? Not a type
/// with Warpable=no, an object under the Iron Curtain or a force shield, or a vehicle still
/// standing in the weapons factory it is talking to. The invulnerable cheat protects from it.
/// </summary>
bool TemporalClass::Can_Warp_Target(TechnoClass const * target) const
{
	if (target == nullptr || !target->Is_Warpable() || target->Is_Iron_Curtained() || Debug_Blocks_Damage(target)) {
		return(false);
	}
	return(!Is_On_Own_Weapons_Factory(target));
}


static void Flag_Building_Recalc(TechnoClass * target)
{
	if (target->RTTI == RTTI_BUILDING && !Rule->ChronoErasedSuperWeapons) {
		target->House->IsRecalcNeeded = true;
	}
}


/// <summary>
/// Starts warping the target (TemporalClass::Fire, 0x71AF20). The owner first lets go of
/// anything it held, and the target lets go of what it holds by mind control or a warp of
/// its own, and loses its spawned craft. The first firer on a target sets the warp to ten
/// times the target type's Strength; a later firer joins the chain and speeds the count up.
/// Nothing happens to a target that cannot be warped, or while the owner is itself being warped.
/// </summary>
void TemporalClass::Fire(TechnoClass * target)
{
	if (target != nullptr && target->SpawnManager) {
		target->SpawnManager->Kill_Nodes();
	}
	if (target != nullptr && target->CaptureManager) {
		target->CaptureManager->Free_All();
	}
	if (Target != nullptr) {
		Let_Go();
	}
	if (!Can_Warp_Target(target) || Owner->WarpedBy != nullptr) {
		return;
	}

	Set_Ref(Owner, Target, target);
	TemporalClass * head = Of(target->WarpedBy);
	if (head == nullptr) {
		Set_Ref(target, target->WarpedBy, Owner);
		WarpRemaining = target->TClass->MaxStrength * 10;

		// Temporal.HealthFactor (Ares) takes that share of the warp from the health the target has already lost.
		WeaponTypeClass const * const fired = Owner->Get_Class_Weapon_Data(Owner->What_Weapon_Should_I_Use(target))->Weapon;
		if (fired != nullptr && fired->WarheadPtr != nullptr && fired->WarheadPtr->TemporalHealthFactor > 0.0) {
			double const factor = fired->WarheadPtr->TemporalHealthFactor;
			WarpRemaining = (int)(((1.0 - factor) * target->TClass->MaxStrength + factor * target->Strength) * 10.0);
		}
		if (AutoTest_Active()) {
			DebugString("AUTOTEST warp start %s strength %d warp %d by %s\n", target->TClass->Name(), target->Strength, WarpRemaining, Owner->TClass->Name());
		}
		bool const malicious = fired == nullptr || fired->WarheadPtr == nullptr || fired->WarheadPtr->IsMalicious;
		if (malicious && target->RTTI == RTTI_UNIT && ((UnitClass *)target)->Class->IsToHarvest && target->House == PlayerPtr) {
			if (Submit_Radar_Event(RADAREVENT_HARVESTER_ATTACKED, ((UnitClass *)target)->Destination_Coord().As_Cell())) {
				Speak(VOX_HARVESTER_UNDER_ATTACK);
			}
		}
		if (target->RTTI == RTTI_BUILDING && !target->TClass->IsInsignificant) {
			target->House->Attacked(static_cast<BuildingClass *>(target), malicious);
		}
	} else {
		Set_Ref(Owner, Next, head->Owner);
		Set_Ref(Owner, Prev, head->Prev);
		Set_Ref(head->Owner, head->Prev, Owner);
		if (Of(Prev) != nullptr) {
			Set_Ref(Prev, Of(Prev)->Next, Owner);
		}
	}

	target->IsBeingWarpedOut = true;
	Flag_Building_Recalc(target);
	if (target->TClass->IsGattling) {
		target->Gattling_Rate_Down(1);
	}
	target->Mark(MARK_CHANGE);
	if (target->TemporalImUsing && target->TemporalImUsing->Target != nullptr) {
		target->TemporalImUsing->Let_Go();
	}
	target->Unselect();
}


int TemporalClass::Own_Warp_Rate(void)
{
	WeaponTypeClass const * weapon = Owner->Weapon_Against(nullptr);
	WarpPerStep = weapon != nullptr ? weapon->Attack : 0;
	if (weapon != nullptr && weapon->WarheadPtr != nullptr) {
		Apply_Warp_Modifiers(*weapon);
	}
	return(WarpPerStep);
}


/// <summary>
/// The Phobos keys Temporal.ApplyMultiplier and Temporal.ApplyVersus: the firepower of this member and the armor bonuses of the
/// target, and the warhead's Verses and its shares against prone and deployed soldiers, change what it takes off the warp.
/// </summary>
void TemporalClass::Apply_Warp_Modifiers(WeaponTypeClass const & weapon)
{
	WarheadTypeClass const & warhead = *weapon.WarheadPtr;
	WarheadCombatDefaults const & rules = Rule->WarheadDefault.Combat;
	bool const multiplied = warhead.Hold.IsWarpMultiplied.value_or(rules.IsWarpMultiplied);
	bool const by_versus = warhead.Hold.IsWarpByVersus.value_or(rules.IsWarpByVersus);
	if (multiplied) {
		WarpPerStep = Owner->Fire_Damage(&weapon);
	}
	if (Target == nullptr || WarpPerStep <= 0 || (!multiplied && !by_versus)) {
		return;
	}

	double multiplier = 1.0;
	if (multiplied) {
		double const armor = Target->Armor_Multiplier_Against(&warhead, Owner->House);
		multiplier = armor > 0.0 ? 1.0 / armor : 0.0;
	}
	if (by_versus) {
		if (Target->RTTI == RTTI_INFANTRY) {
			InfantryClass const & soldier = *static_cast<InfantryClass const *>(Target);
			if (soldier.Is_Deployed()) {
				multiplier *= warhead.DeployedDamage;
			} else if (soldier.IsProne) {
				multiplier *= warhead.ProneDamage;
			}
		}
		WarpPerStep = Modify_Damage(WarpPerStep, &warhead, Target->TClass->Armor, 0);
	}
	WarpPerStep = (int)(WarpPerStep * multiplier);
	if (Frame % 10 == 0) {
		AUTOTEST_LOG("warp of %s by %s takes %d\n", Target->TClass->Name(), Owner->TClass->Name(), WarpPerStep);
	}
}


// What this member and the members before it take off the warp each frame.
int TemporalClass::Warp_Per_Step(int helpers)
{
	int sum = 0;
	if (Of(Prev) != nullptr && helpers < 51) {
		sum = Of(Prev)->Warp_Per_Step(helpers + 1);
	}
	return(Own_Warp_Rate() + sum);
}


/// <summary>
/// Counts the head of a chain down by one frame (TemporalClass::Update, 0x71A760); the target
/// calls it each frame. The warp drops by the owner's weapon Damage plus every helper's. When
/// it runs out, WarpAway plays where the target stood and the target is removed as a kill for
/// the owner. An owner riding an open-topped transport lets go once the target is more than the
/// transport's OpenTopped.WarpDistance, or else [CombatDamage] OpenToppedWarpDistance, cells away.
/// </summary>
void TemporalClass::Update(void)
{
	if (Owner->IsInOpenToppedTransport && Target != nullptr) {
		Coord const delta = Owner->Center_Coord() - Target->Center_Coord();
		int const distance = delta.Gamemd_Length();
		int const warp = Owner->Transporter != NULL ? Owner->Transporter->TClass->OpenToppedWarpDistance.value_or(Rule->OpenToppedWarpDistance) : Rule->OpenToppedWarpDistance;
		if (distance > warp * CELL_LEPTON_W) {
			Let_Go();
			return;
		}
	}

	// The invulnerable cheat, switched on during a warp, ends it.
	if (Target != nullptr && Debug_Blocks_Damage(Target)) {
		Let_Go();
		return;
	}

	int const helpers = Of(Prev) != nullptr ? Of(Prev)->Warp_Per_Step(1) : 0;
	WarpRemaining -= Own_Warp_Rate() + helpers;
	if (WarpRemaining >= 1) {
		return;
	}

	TechnoClass * target = Target;
	Clear();
	if (target == nullptr) {
		return;
	}

	// An Abductor.Temporal weapon takes the target aboard when the warp finishes. A target it cannot take is erased as usual.
	WeaponTypeClass const * weapon = Owner->Weapon_Against(nullptr);
	if (weapon != nullptr && weapon->IsAbductor && weapon->IsAbductTemporal) {
		Set_Ref(target, target->WarpedBy, nullptr);
		target->IsBeingWarpedOut = false;
		if (Owner->Abduct(target, weapon)) {
			return;
		}
		Set_Ref(target, target->WarpedBy, Owner);
		target->IsBeingWarpedOut = true;
	}

	if (AnimTypeClass const * const anim = Warp_Anim(target->TClass->Unit.Teleport.AwayAnims, {}, Rule->WarpAway); anim != nullptr) {
		new AnimClass(anim, target->PositionCoord);
	}

	// The erasure earns the target's value here and again as a kill below (TemporalClass::Update, 0x71A978). Ares counts only the kill.
	if (Owner->TClass->IsTrainable && !Are_Ares_Rules()) {
		Owner->Veterancy.Made_A_Kill(Owner->TClass->Cost_Of(Owner->House), target->TClass->Cost_Of(target->House));
	}
	if (target->RTTI == RTTI_BUILDING) {
		BuildingClass * building = static_cast<BuildingClass *>(target);
		while (building->Occupants.Count() > 0) {
			InfantryClass * occupant = building->Occupants[0];
			Referrer_Removed(building, occupant);
			building->Occupants.Delete_Index(0);
			occupant->Record_The_Kill(nullptr);
			occupant->Delete_Me();
		}
		building->Update_Threat_In_Cell();
		building->Unload_Bunker();
	} else if (target->Is_Bunkered()) {
		static_cast<BuildingClass *>(target->BunkerLinkedItem)->Bunker_Down();
	}
	// The target's slaves go to the warp's owner before the kill, as gamemd's TemporalClass::Update does.
	if (target->SlaveManager) {
		target->SlaveManager->Free_All(Owner);
		target->SlaveManager.reset();
	}
	target->Death_Announcement(Owner);
	target->Record_The_Kill(Owner);
	target->Delete_Me();
}


/// <summary>
/// Releases the target (TemporalClass::LetGo, 0x71ABC0). The head of a chain hands the target
/// and the warp left on it to the next member, or frees the target when it is alone; any
/// other member just leaves the chain.
/// </summary>
void TemporalClass::Let_Go(void)
{
	TemporalClass * next = Of(Next);
	TemporalClass * prev = Of(Prev);
	if (next == nullptr) {
		if (prev != nullptr) {
			if (Target != nullptr) {
				Set_Ref(Target, Target->WarpedBy, Prev);
			}
			Set_Ref(prev->Owner, prev->Next, nullptr);
			prev->WarpRemaining = WarpRemaining;
		} else if (Target != nullptr) {
			Set_Ref(Target, Target->WarpedBy, nullptr);
			Target->IsBeingWarpedOut = false;
			Flag_Building_Recalc(Target);
			Target->Mark(MARK_CHANGE);
		}
	} else if (prev == nullptr) {
		Set_Ref(next->Owner, next->Prev, nullptr);
	} else {
		Set_Ref(prev->Owner, prev->Next, Next);
		Set_Ref(next->Owner, next->Prev, Prev);
	}
	Clear();
}


void TemporalClass::Set_Owner(TechnoClass * owner)
{
	for (TechnoClass * pointee : {Target, Next, Prev}) {
		Referrer_Moved(Owner, owner, pointee);
	}
	Owner = owner;
}


void TemporalClass::Detach(AbstractClass const * target)
{
	if (target == Target) {
		Clear();
	}
	if (target == Next) {
		Set_Ref(Owner, Next, nullptr);
	}
	if (target == Prev) {
		Set_Ref(Owner, Prev, nullptr);
	}
	if (target == Owner) {
		Owner = nullptr;
	}
}


void TemporalClass::Serialize(SaveStreamClass & stream)
{
	stream.Serialize(Owner);
	stream.Serialize(Target);
	stream.Serialize(Next);
	stream.Serialize(Prev);
	stream.Serialize(WarpRemaining);
	stream.Serialize(WarpPerStep);
}
