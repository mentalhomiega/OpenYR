/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
// Parts adapted from Phobos (https://github.com/Phobos-developers/Phobos), GPL-3.0-only.

// How the Phobos keys change the ways vehicles deploy.

#include "always.h"

#include "_map.h"
#include "_rules.h"
#include "animtype.h"
#include "cell.h"
#include "jumpjet.h"
#include "loco.h"
#include "mouse.h"
#include "rules.h"
#include "unit.h"
#include "unittype.h"

#include <algorithm>
#include <bit>


namespace {

bool Is_Within(int amount, int minimum, int maximum)
{
	return((minimum < 0 || amount >= minimum) && (maximum < 0 || amount <= maximum));
}

}


bool UnitClass::Has_Ammo_To_Deploy(void) const
{
	DeployKeys const & keys = Class->Unit.Deploy;
	return(Is_Within(Ammo, keys.UnlockMinimum, keys.UnlockMaximum));
}


/// <summary>
/// Whether a simple deployer may deploy on the cell.
/// </summary>
/// <param name="otherwise">The answer for a vehicle that checks nothing.</param>
/// <param name="is_landing">Whether the vehicle comes down to deploy. The land types then count without ConsiderPathfinding.</param>
bool UnitClass::May_Simple_Deploy(CellClass const & cell, bool otherwise, bool is_landing) const
{
	DeployKeys const & keys = Class->Unit.Deploy;
	if (!Class->IsSimpleDeployer || (!is_landing && !keys.IsPathChecked)) {
		return(otherwise);
	}
	bool const lands = Class->IsDeployToLand && (Class->Locomotor == ClassID_JumpjetLocomotion || Class->Locomotor == ClassID_HoverLocomotion);
	if (keys.RefusedLands.Holds(cell.Land_Type(), lands ? (1u << LAND_WATER) | (1u << LAND_BEACH) : 0)) {
		return(false);
	}
	if (!keys.IsPathChecked) {
		return(true);
	}
	UnitTypeClass const * const type = Class->ConvertDeploy != NULL ? Class->ConvertDeploy : Class;
	return(type->Speed == SPEED_NONE || type->MZone == MZONE_NONE || cell.Is_Clear_To_Move(type->Speed, true, true, -1, type->MZone, -1, cell.IsUnderBridge));
}


// Whether the deploy order does something else than unload the passengers.
bool UnitClass::Skips_Passenger_Unload(void) const
{
	DeployKeys const & keys = Class->Unit.Deploy;
	return(keys.IsKeepingPassengers || (keys.IsDeployingEmpty && Cargo.How_Many() == 0));
}


/// <summary>
/// The facing a simple deployer turns to before it deploys: DeployDir of the type, or [AudioVisual] DeployDir with DeployingAnims.
/// </summary>
std::optional<Dir256> UnitClass::Deploy_Facing(void) const
{
	DeployKeys const & keys = Class->Unit.Deploy;
	if (keys.Facing) {
		return(*keys.Facing < 0 ? std::nullopt : std::optional<Dir256>((Dir256)((*keys.Facing & 7) << 5)));
	}
	return(keys.Anims.Count() > 0 ? std::optional<Dir256>(Rule->DeployDir) : std::nullopt);
}


/// <summary>
/// The animation of a simple deployer: the one of DeployingAnims for the way it faces, or DeployingAnim. A list has one for each of
/// 8, 16 or 32 facings, and a shorter one counts for its first entry only.
/// </summary>
AnimTypeClass const * UnitClass::Deploying_Anim(void) const
{
	TypeList<AnimTypeClass const *> const & anims = Class->Unit.Deploy.Anims;
	if (anims.Count() == 0) {
		return(Class->DeployingAnim);
	}
	if (anims.Count() < 8) {
		return(anims[0]);
	}
	int const bits = std::min((int)std::bit_width((unsigned)anims.Count()) - 1, 15);
	unsigned const raw = (unsigned)PrimaryFacing.Current().As_Int() & 0xFFFF;
	unsigned const index = (((raw >> (16 - bits - 1)) + 1) >> 1) + (1u << (bits - 3));
	return(anims[index & ((1u << bits) - 1)]);
}


/// <summary>
/// Ammo.AddOnDeploy, for a vehicle that has just deployed or packed up.
/// </summary>
/// <param name="type">The type it will have then, which limits the ammunition.</param>
void UnitClass::Change_Ammo_On_Deploy(TechnoTypeClass const * type)
{
	int const change = Class->Unit.Deploy.AddedAmmo;
	if (change == 0) {
		return;
	}
	int const before = Ammo;
	Ammo = std::clamp(before + change, 0, std::max(type->MaxAmmo, 0));
	if (Ammo != before) {
		Start_Reloading();
		Mark(MARK_CHANGE);
	}
}


/// <summary>
/// Deploys a vehicle whose ammunition is within Ammo.AutoDeployMinimumAmount and Ammo.AutoDeployMaximumAmount, and takes the order back
/// when it is not.
/// </summary>
void UnitClass::Ammo_Deploy_AI(void)
{
	DeployKeys const & keys = Class->Unit.Deploy;
	if ((keys.AutoMinimum < 0 && keys.AutoMaximum < 0) || Class->MaxAmmo <= 0 || IsInLimbo) {
		return;
	}
	if (!Class->IsSimpleDeployer && Class->DeploysInto == NULL && !Class->IsDeployFire && Class->Max_Passengers() < 1 && Cargo.How_Many() < 1) {
		return;
	}
	bool const can_deploy = Has_Ammo_To_Deploy() && Is_Within(Ammo, keys.AutoMinimum, keys.AutoMaximum);
	bool const is_deploying = CurrentMission == MISSION_UNLOAD || MissionQueue == MISSION_UNLOAD;
	if (can_deploy && !is_deploying) {
		Assign_Mission(MISSION_UNLOAD);
	} else if (!can_deploy && is_deploying) {
		Assign_Mission(MISSION_GUARD);
		if (IsLandingToDeploy) {
			IsLandingToDeploy = false;
			if (JumpjetLocomotionClass * const jumpjet = Locomotor_As<JumpjetLocomotionClass>(Locomotion.get())) {
				jumpjet->Cancel_Landing();
			}
		}
	}
}
