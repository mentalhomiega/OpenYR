/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
// Parts adapted from Phobos (https://github.com/Phobos-developers/Phobos), GPL-3.0-only.

// The CreateUnit keys (Phobos): an animation that turns into a vehicle, soldier or aircraft when it ends.

#include "always.h"

#include "anim.h"

#include "_map.h"
#include "airctype.h"
#include "animtype.h"
#include "autotest.h"
#include "ccrand.h"
#include "cell.h"
#include "foot.h"
#include "globals.h"
#include "dbgprint.h"
#include "house.h"
#include "houstype.h"
#include "infantry.h"
#include "side.h"
#include "techno.h"
#include "techtype.h"


namespace {

// Invoker, Killer and Victim all name the animation's own house: the firing house for an animation a warhead starts, the
// destroyed vehicle's house for its destroy animation.
HouseClass * Pick_Owner(AnimClass const & anim, AnimTypeClass::CreateUnitRules const & rules)
{
	HouseClass * const own = anim.Owner_House();
	HousesType const chosen = AnimClass::Make_Owner_Of_Kind(rules.Owner, own, own, own);
	return(chosen != HOUSE_NONE ? Houses[chosen] : NULL);
}

}


/// <summary>
/// Turns this finished animation into the object its CreateUnit key names. The object belongs to the house CreateUnit.Owner
/// picks, or to the Civilian side's house when there is none or it is defeated; with CreateUnit.RequireOwner it is not
/// made then. It stands where the animation does, at ground level unless CreateUnit.AlwaysSpawnOnGround is off and the
/// animation is in the air, and starts the mission CreateUnit.Mission or, for a computer house, CreateUnit.AIMission names.
/// </summary>
void AnimClass::Create_Unit(void)
{
	AnimTypeClass::CreateUnitRules const & rules = Class->CreateUnit;
	if (rules.Type == NULL) {
		return;
	}

	HouseClass * owner = Pick_Owner(*this, rules);
	if (owner == NULL || owner->IsDefeated) {
		if (rules.IsRequireOwner) {
			return;
		}
		owner = Civilian_House();
		if (owner == NULL) {
			return;
		}
	}

	int facing = rules.IsRandomFacing ? Random_Pick(0, 255) : rules.Facing;
	if (rules.IsInheritFacings && IsFromDeathUnit) {
		facing = DeathFacing;
	}

	bool const aircraft = rules.Type->RTTI == RTTI_AIRCRAFTTYPE;
	SpeedType const speed = aircraft ? SPEED_WHEEL : rules.Type->Speed;
	MZoneType const zone = aircraft ? MZONE_NORMAL : rules.Type->MZone;
	Coord location = Center_Coord();
	Cell cell = location.As_Cell();
	bool const bridges = Ground[LAND_CLEAR].Cost[speed] > 0.0f;
	bool on_bridge = bridges && Map.Is_Valid(cell) && Map[cell].IsUnderBridge;
	int const base_height = location.Z;
	bool in_air = location.Z >= 2 * LEVEL_LEPTON_H;

	if (rules.IsConsiderPathfinding && (!Map.Is_Valid(cell) || !Map[cell].Is_Clear_To_Move(speed, false, false, -1, zone, -1, on_bridge))) {
		Cell const near_cell = Map.Nearby_Location(cell, speed, -1, zone, on_bridge, Point2D(1, 1), true, false, false, on_bridge);
		if (near_cell != CELL_NONE) {
			cell = near_cell;
			location = Map[cell].Cell_Coord();
		}
	}
	if (!Map.Is_Valid(cell)) {
		return;
	}

	on_bridge = bridges && Map[cell].IsUnderBridge;
	int const floor = Map.Get_Height_GL(location) + (on_bridge ? BRIDGE_LEPTON_HEIGHT : 0);
	if (!rules.IsAlwaysSpawnOnGround && rules.SpawnHeight >= 0) {
		location.Z = floor + rules.SpawnHeight;
	} else {
		location.Z = rules.IsAlwaysSpawnOnGround ? floor : std::max(floor, base_height);
	}

	FootClass * const unit = (FootClass *)rules.Type->Create_One_Of(owner);
	if (unit == NULL) {
		return;
	}
	unit->IsOnBridge = on_bridge;

	bool parachuted = false;
	bool placed = false;
	if (!aircraft && rules.IsSpawnParachutedInAir && !rules.IsAlwaysSpawnOnGround && in_air) {
		parachuted = true;
		placed = unit->Paradrop(location);
	} else {
		if (!Map[cell].Cell_Building() || !rules.IsConsiderPathfinding) {
			ScenarioInitScope const scope;
			placed = unit->Unlimbo(location, Dir256(facing));
		} else {
			placed = unit->Unlimbo(location, Dir256(facing));
		}
	}
	if (!placed) {
		delete unit;
		return;
	}

	if (rules.IsInheritTurretFacings && IsFromDeathUnit && DeathHasTurret && unit->RTTI == RTTI_UNIT && unit->TClass->IsTurretEquipped) {
		unit->SecondaryFacing.Set(DirType(Dir256(DeathTurretFacing)));
	}
	if (rules.SpawnAnim.Count() > 0) {
		AnimTypeClass const * const spawn = rules.SpawnAnim.Count() > 1 ? rules.SpawnAnim[Random_Pick(0, rules.SpawnAnim.Count() - 1)] : rules.SpawnAnim[0];
		if (spawn != NULL) {
			AnimClass * const extra = new AnimClass(spawn, location);
			extra->OwnerHouse = OwnerHouse;
		}
	}

	if (unit->IsInLimbo) {
		return;
	}
	if (!rules.IsAlwaysSpawnOnGround) {
		in_air = unit->In_Air();
		if (aircraft) {
			unit->Enter_Idle_Mode(false, true);
		} else if (unit->TClass->IsJumpJet) {
			if (in_air) {
				unit->Assign_Destination(&Map[cell]);
			}
		} else if (in_air && !parachuted) {
			unit->IsFalling = true;
		}
	}
	MissionType mission = rules.Mission;
	if (!owner->IsHuman && rules.AIMission != MISSION_NONE) {
		mission = rules.AIMission;
	}
	unit->Assign_Mission(mission);
	AUTOTEST_LOG("createunit %s owner %s at %d,%d facing %d mission %d\n", rules.Type->Name(), owner->Class->Name(), cell.X, cell.Y, (int)unit->PrimaryFacing.Current().As_Dir256(), (int)mission);
}


/// <summary>
/// The house that colors an animation with CreateUnit.RemapAnim (Phobos), or null when it keeps its own palette. A house
/// that has lost colors none.
/// </summary>
HouseClass const * AnimClass::Remap_Owner(void) const
{
	// A random owner is picked as the object is made, so its color is not known before.
	if (Class->CreateUnit.Type == NULL || !Class->CreateUnit.IsRemapAnim || Class->CreateUnit.Owner == AnimTypeClass::MAKE_OWNER_RANDOM) {
		return(NULL);
	}
	HouseClass const * const owner = Pick_Owner(*this, Class->CreateUnit);
	return(owner != NULL && !owner->IsDefeated ? owner : NULL);
}
