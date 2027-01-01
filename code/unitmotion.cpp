/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
// Parts adapted from Phobos (https://github.com/Phobos-developers/Phobos), GPL-3.0-only.

// How the Phobos keys change the ways objects fall, land, sink and crush.

#include "always.h"

#include "unitmotion.h"

#include "_map.h"
#include "_rules.h"
#include "aircraft.h"
#include "airctype.h"
#include "anim.h"
#include "animtype.h"
#include "cell.h"
#include "foot.h"
#include "infantry.h"
#include "mouse.h"
#include "rules.h"
#include "techno.h"
#include "techtype.h"


/// <summary>
/// Whether an object of this type that dies on open water sinks: its Sinkable or the [General] one (Phobos), else a heavy ship
/// that is neither a submarine nor a living thing (UnitClass::ReceiveDamage, 0x737DE2).
/// </summary>
bool TechnoTypeClass::Sinks_When_Destroyed(void) const
{
	bool const is_heavy_ship = IsNaval && !IsUnderwater && !IsOrganic && Weight >= Rule->ShipSinkingWeight;
	return(Unit.Motion.IsSinkable.value_or(Rule->UnitDefault.General.IsSinkable.value_or(is_heavy_ship)));
}


// The share of its speed that CrushSlowdownMultiplier (Phobos) leaves a vehicle while it crushes, if any is set.
std::optional<double> TechnoTypeClass::Crush_Slowdown(void) const
{
	return(Unit.Motion.CrushSlowdown ? Unit.Motion.CrushSlowdown : Rule->UnitDefault.General.CrushSlowdown);
}


bool TechnoTypeClass::Skips_Crush_Slowdown(void) const
{
	return(Unit.Motion.IsSkippingCrushSlowdown.value_or(Rule->UnitDefault.General.IsSkippingCrushSlowdown));
}


namespace {

/// <summary>
/// Lets an object that lives through its fall stand on the ground again.
/// </summary>
void Recover_From_Fall(TechnoClass * techno, bool is_in_water)
{
	techno->IsToExplode = false;
	if (!techno->Is_Foot()) {
		return;
	}
	FootClass * const foot = static_cast<FootClass *>(techno);
	foot->Set_Occupy_Bit(foot->Get_Coord());
	if (techno->RTTI == RTTI_INFANTRY) {
		InfantryClass * const soldier = static_cast<InfantryClass *>(techno);
		DoType const pose = is_in_water ? DO_SWIM : DO_STAND_READY;
		if (soldier->Doing != pose) {
			soldier->Do_Action(pose, true);
		}
		ObjectClass const * occupier = soldier->Get_Cell_Ptr()->Cell_Occupier();
		while (occupier != NULL && occupier->Next != NULL) {
			occupier = occupier->Next;
		}
		if (occupier != soldier) {
			soldier->Scatter(soldier->PositionCoord, true, false);
		}
	}
}

}


void Land_After_Fall(TechnoClass * techno, bool has_chute)
{
	MotionKeys const & keys = techno->TClass->Unit.Motion;
	UnitCombatDefaults const & rules = Rule->UnitDefault.Combat;
	int strength = techno->Strength;

	if (techno->UnitState.IsHoverDown) {
		techno->UnitState.IsHoverDown = false;
		if (keys.IsHoverDrownable.value_or(Rule->UnitDefault.General.IsHoverDrownable)) {
			techno->Take_Damage(strength, 0, Rule->C4Warhead, NULL, true, true);
		} else {
			Recover_From_Fall(techno, true);
		}
		return;
	}

	CellClass const & cell = Map[techno->Get_Coord()];
	bool const is_in_water = !cell.IsUnderBridge && (cell.Land_Type() == LAND_WATER || cell.Land_Type() == LAND_BEACH);
	double share = keys.FallDamage.value_or(rules.FallDamage);
	if (is_in_water) {
		share = keys.FallDamageOnWater.value_or(share);
	}
	bool const is_stunned = !keys.IsFallDamageUnderEMP.value_or(rules.IsFallDamageUnderEMP) && techno->StunDuration > 0;
	// Without the keys a fall always kills.
	if (share == 1.0 || is_stunned || !cell.Is_Clear_To_Move(techno->TClass->Speed, true, true, -1, techno->TClass->MZone, -1, cell.IsUnderBridge)) {
		techno->Take_Damage(strength, 0, Rule->C4Warhead, NULL, true, true);
		return;
	}

	int damage = 0;
	if (!has_chute) {
		if (share < 0.0) {
			damage = (int)(strength * -share);
		} else {
			damage = share <= 1.0 ? (int)(techno->TClass->MaxStrength * share) : (int)share;
		}
	}
	if (damage != 0 && (techno->Take_Damage(damage, 0, Rule->C4Warhead, NULL, true, false) == RESULT_DESTROYED || !techno->IsActive || techno->Strength <= 0)) {
		return;
	}
	Recover_From_Fall(techno, is_in_water);
}


void Play_Landing_Anim(TechnoClass const * techno, Coord const & coord)
{
	UnitVisualDefaults const & rules = Rule->UnitDefault.Visual;
	KeyTable::Named<AnimTypeClass> const & own = techno->TClass->Unit.Motion.LandingAnim;
	AnimTypeClass const * type = rules.LandingAnim;
	if (own.IsSet) {
		type = own.Type;
	} else if (techno->TClass->IsDropship) {
		if (!rules.DropshipLandingAnim.IsSet) {
			Spawn_Named_Anim("DROPLAND", coord);
			return;
		}
		type = rules.DropshipLandingAnim.Type;
	} else if (techno->RTTI == RTTI_AIRCRAFT && static_cast<AircraftClass const *>(techno)->Class->IsCarryall) {
		if (!rules.CarryallLandingAnim.IsSet) {
			Spawn_Named_Anim("CARYLAND", coord);
			return;
		}
		type = rules.CarryallLandingAnim.Type;
	}
	if (type != NULL) {
		new AnimClass(type, coord, 0, 1, ShapeFlags_Type(SHAPE_WIN_REL | SHAPE_CENTER));
	}
}
