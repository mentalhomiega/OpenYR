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

#include "firingreach.h"

#include <algorithm>
#include <cstdlib>

#include "_rules.h"
#include "aircraft.h"
#include "building.h"
#include "foot.h"
#include "house.h"
#include "infantry.h"
#include "rules.h"
#include "spawnman.h"
#include "techno.h"
#include "unit.h"
#include "unittype.h"
#include "weapon.h"


namespace {

bool Is_Foot_Moving(AbstractClass const * object)
{
	TechnoClass const * techno = object != nullptr && object->Is_Techno() ? static_cast<TechnoClass const *>(object) : nullptr;
	return(techno != nullptr && techno->Is_Foot() && static_cast<FootClass const *>(techno)->Locomotion->Is_Really_Moving_Now());
}


// Whether the firer has begun to fire: it is in a burst, in a delay before a shot, or in its firing sequence.
bool Is_Prefiring(TechnoClass const & firer, WeaponTypeClass const & weapon)
{
	int const burst = weapon.Burst > 0 ? firer.BurstIndex % weapon.Burst : 0;
	if (burst != 0 && weapon.Keys.IsPrefiringInBurst.value_or(Rule->WeaponDefault.IsPrefiringInBurst)) {
		return(true);
	}
	if (firer.FiringState.Is_Delay_Running()) {
		return(true);
	}
	switch (firer.RTTI) {
		case RTTI_UNIT: {
			UnitClass const & unit = static_cast<UnitClass const &>(firer);
			int const sync = burst < 2 ? unit.Class->FiringSyncFrame[burst] : -1;
			return(sync != -1 && unit.FiringSyncDelay >= sync);
		}
		case RTTI_AIRCRAFT:
			return(static_cast<AircraftClass const &>(firer).Is_In_Firing_Pass());

		case RTTI_BUILDING:
			return(static_cast<BuildingClass const &>(firer).PrismDelay > 0);

		case RTTI_INFANTRY:
			return(static_cast<InfantryClass const &>(firer).IsFiring);

		default:
			return(false);
	}
}


// Whether the firer keeps its KeepRange from its target: while it reloads, or while its spawned aircraft or missiles do.
bool Keeps_Range(TechnoClass const & firer, WeaponTypeClass const & weapon)
{
	WeaponKeys const & keys = weapon.Keys;
	WeaponDefaults const & defaults = Rule->WeaponDefault;
	if (keys.KeepRange == 0 || firer.Transporter != nullptr || (firer.RTTI != RTTI_INFANTRY && firer.RTTI != RTTI_UNIT)) {
		return(false);
	}
	bool const allowed = firer.House->Is_Human_Player() ? keys.IsKeepRangeForPlayer.value_or(defaults.IsKeepRangeForPlayer) : keys.IsKeepRangeForAI.value_or(defaults.IsKeepRangeForAI);
	int const left = std::max(0, (int)firer.Arm.Value());
	if (!allowed || left < keys.KeepRangeEarlyStop.value_or(defaults.KeepRangeEarlyStop)) {
		return(false);
	}
	if (left > 0) {
		return(true);
	}
	return(firer.SpawnManager && firer.SpawnManager->Is_Only_Reloading());
}

}


FiringReach Firing_Reach(TechnoClass const & firer, AbstractClass const * target, WeaponTypeClass const & weapon)
{
	WeaponKeys const & keys = weapon.Keys;
	WeaponDefaults const & defaults = Rule->WeaponDefault;
	FiringReach reach;

	if (Keeps_Range(firer, weapon)) {
		if (keys.KeepRange > 0) {
			reach.Minimum = keys.KeepRange;
		} else {
			// An object farther off comes half a cell closer than it has to, so that it does not stop on the edge.
			int const edge = 1.73 * CELL_LEPTON_W;
			int const closer = -keys.KeepRange - CELL_LEPTON_W / 2;
			bool const is_outside = firer.TarCom != nullptr && firer.Planar_Distance(firer.TarCom) >= closer;
			reach.Extra = (is_outside ? std::max(closer, edge) : -keys.KeepRange) - weapon.Range;
			return(reach);
		}
	}

	reach.Extra = firer.Modified_Weapon_Range(&weapon) - weapon.Range;

	int const prefiring = keys.PrefiringRange.value_or(defaults.PrefiringRange);
	if (prefiring != 0 && Is_Prefiring(firer, weapon)) {
		reach.Extra += prefiring;
	}

	int const fallback = !defaults.IsTargetMovingRangeForCloseOnly || firer.TClass->IsCloseRange ? defaults.TargetMovingRange : 0;
	int const chasing = keys.TargetMovingRange.value_or(fallback);
	if (chasing != 0 && firer.Is_Foot() && Is_Foot_Moving(target)) {
		reach.Extra += chasing;
	}

	int const moving = keys.FirerMovingRange.value_or(defaults.FirerMovingRange);
	if (moving != 0 && Is_Foot_Moving(&firer)) {
		reach.Extra += moving;
	}
	return(reach);
}
