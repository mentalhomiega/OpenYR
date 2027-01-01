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

#include "_rules.h"
#include "ccini.h"
#include "cell.h"
#include "foot.h"
#include "house.h"
#include "mouse.h"
#include "phobostarget.h"
#include "building.h"
#include "builtype.h"
#include "bullettype.h"
#include "overtype.h"
#include "overlay.h"
#include "rules.h"
#include "techno.h"
#include "techtype.h"
#include "unit.h"
#include "unittype.h"
#include "warhead.h"
#include "weapon.h"

#include <algorithm>


// Whether an object of this type always fires the weapon of its turret: a vehicle with several turrets that is neither a gattling nor, with
// MultiWeapon (Phobos), one without a gunner.
bool TechnoTypeClass::Fires_Turret_Weapon(void) const
{
	return(Has_Multiple_Turrets() && !IsGattling && (!Unit.Armament.IsMultiWeapon || (RTTI == RTTI_UNITTYPE && IsGunner)));
}


bool TechnoTypeClass::Picks_Of_Many_Weapons(void) const
{
	return(Unit.Armament.IsMultiWeapon && !IsGattling && !(Has_Multiple_Turrets() && IsGunner));
}


bool TechnoTypeClass::Is_Second_Weapon(int which) const
{
	if (!Picks_Of_Many_Weapons()) {
		return(which == 1);
	}
	std::vector<int> const & slots = Unit.Armament.SecondSlots;
	return(slots.empty() ? which != 0 : std::find(slots.begin(), slots.end(), which) != slots.end());
}


// How many weapon slots count for what the object scans for: two, or all of a MultiWeapon type.
int TechnoTypeClass::Armed_Slots(void) const
{
	return(Picks_Of_Many_Weapons() ? std::clamp(WeaponCount, 0, (int)WEAPON_SLOT_COUNT) : 2);
}


int TechnoTypeClass::Selectable_Slots(void) const
{
	return(std::min(Armed_Slots(), Unit.Armament.SelectCount));
}


/// <summary>
/// Reads the attack replies of the numbered weapons. An elite weapon without one has the reply of the ordinary weapon.
/// </summary>
void TechnoTypeClass::Read_Weapon_Voices_INI(CCINIClass const & ini)
{
	std::vector<int> & voices = Unit.Armament.Voices;
	std::vector<int> & elite_voices = Unit.Armament.EliteVoices;
	for (int slot = 0; slot < std::min<int>(WeaponCount, WEAPON_SLOT_COUNT); slot++) {
		char key[40];
		snprintf(key, sizeof(key), "VoiceWeapon%dAttack", slot + 1);
		char elite_key[40];
		snprintf(elite_key, sizeof(elite_key), "VoiceEliteWeapon%dAttack", slot + 1);
		if (slot >= (int)voices.size() && !ini.Is_Present(Name(), key) && !ini.Is_Present(Name(), elite_key)) {
			continue;
		}
		if (slot >= (int)voices.size()) {
			voices.resize(slot + 1, VOC_NONE);
			elite_voices.resize(slot + 1, VOC_NONE);
		}
		voices[slot] = ini.Get_VocType(Name(), key, (VocType)voices[slot]);
		elite_voices[slot] = ini.Get_VocType(Name(), elite_key, (VocType)(elite_voices[slot] != VOC_NONE ? elite_voices[slot] : voices[slot]));
	}
}


/// <summary>
/// The weapon an object that has run low on ammunition uses against the target: the first of its NoAmmoWeapons that may fire at
/// it and can hurt it, or NoAmmoWeapon.
/// </summary>
/// <returns>The weapon slot, or below zero when the ordinary choice counts.</returns>
int TechnoClass::No_Ammo_Weapon_Against(AbstractClass * target) const
{
	ArmamentKeys const & keys = TClass->Unit.Armament;
	for (int slot : keys.NoAmmoSlots) {
		if (slot < 0 || slot >= TechnoTypeClass::WEAPON_SLOT_COUNT) {
			continue;
		}
		WeaponTypeClass const * const weapon = Get_Class_Weapon_Data(slot)->Weapon;
		if (weapon == NULL || (weapon->IsNeverUse && !keys.IsNeverUseIgnored)) {
			continue;
		}
		if (target != NULL) {
			TechnoClass const * const techno = target->As_TechnoClass();
			if (!weapon->Allows_Target(this, target) || (techno != NULL && weapon->WarheadPtr != NULL && weapon->WarheadPtr->Versus(techno->TClass->Armor) == 0.0)) {
				continue;
			}
		}
		return(slot);
	}
	return(TClass->NoAmmoWeapon);
}


/// <summary>
/// Whether the weapon can do anything to the target, for the choice between several weapons.
/// </summary>
bool TechnoClass::Can_Strike_With(WeaponTypeClass const * weapon, AbstractClass * target) const
{
	if (weapon == NULL || weapon->IsNeverUse || weapon->WarheadPtr == NULL || weapon->Bullet == NULL || (IsInOpenToppedTransport && !weapon->IsFireInTransport)) {
		return(false);
	}
	WarheadTypeClass const & warhead = *weapon->WarheadPtr;
	TechnoClass const * const techno = target->As_TechnoClass();
	BuildingClass const * const building = target->As_BuildingClass();
	bool const is_ally = techno != NULL && (techno->House == House || House->Is_Ally(techno->House));

	if (techno != NULL && techno->In_Air()) {
		if (!weapon->Bullet->IsAntiAircraft) {
			return(false);
		}
	} else if (Is_Tunneling(techno) && !weapon->Bullet->Keys.IsAntiUnderground) {
		return(false);
	} else if (weapon->Bullet->Keys.IsAntiAirOnly && !Is_Tunneling(techno)) {
		return(false);
	} else if (warhead.IsElectricAssault) {
		if (building == NULL || !is_ally || !building->Class->IsOverpowerable) {
			return(false);
		}
	} else if (warhead.IsLocomotor && building != NULL) {
		return(false);
	}
	if (!weapon->Allows_Target(this, target)) {
		return(false);
	}

	if (techno != NULL) {
		TechnoTypeClass const & type = *techno->TClass;
		if (techno->BombDetonateFrame != -1 ? warhead.IsIvanBomb : warhead.IsBombDisarm) {
			return(false);
		}
		if (!warhead.IsTemporal && techno->IsBeingWarpedOut) {
			return(false);
		}
		if (warhead.IsParasite && (building != NULL || techno->ParasiteEatingMe != NULL)) {
			return(false);
		}
		if (warhead.IsMindControl && (type.IsImmuneToPsionics || techno->Is_Mind_Controlled() || techno->House == House)) {
			return(false);
		}
		if (weapon->IsDrainWeapon && (!type.IsDrainable || techno->DrainingMe != NULL || is_ally)) {
			return(false);
		}
		if (warhead.IsAirstrike && !techno->Takes_Airstrike(warhead)) {
			return(false);
		}
		return(warhead.Versus(techno->Targeting_Armor(&warhead)) != 0.0);
	}

	CellClass const * const cell = target->As_CellClass();
	if (cell != NULL && cell->Overlay != OVERLAY_NONE && OverlayTypes[cell->Overlay]->IsWall) {
		return(warhead.IsWallDestroyer || (warhead.IsWoodDestroyer && OverlayTypes[cell->Overlay]->Armor == ARMOR_WOOD));
	}
	return(target->Fetch_RTTI() != RTTI_TERRAIN || warhead.IsWoodDestroyer);
}


/// <summary>
/// Picks one of the numbered weapons of a MultiWeapon type for the target. First come the second weapons that are meant for it, then the
/// first weapon that can do anything to it.
/// </summary>
/// <returns>The weapon slot, or below zero when the choice between two weapons counts.</returns>
int TechnoClass::Pick_Of_Many_Weapons(AbstractClass * target) const
{
	if (!TClass->Picks_Of_Many_Weapons()) {
		return(-1);
	}
	int const count = TClass->Selectable_Slots();
	if (count < 2) {
		return(0);
	}
	if (count == 2) {
		return(-1);
	}

	unsigned refused = 0;
	TechnoClass const * const techno = target->As_TechnoClass();
	if (techno != NULL) {
		LandType const land = techno->Get_Cell_Ptr()->Land_Type();
		bool const is_in_air = techno->In_Air();
		bool const is_on_water = !techno->IsOnBridge && (land == LAND_WATER || land == LAND_BEACH) && !is_in_air;
		bool const is_naval_target = is_on_water && Naval_Weapon(techno) == 1;
		BuildingClass const * const building = techno->As_BuildingClass();
		bool const is_ally = techno->House == House || House->Is_Ally(techno->House);
		for (int slot = 0; slot < count; slot++) {
			if (!TClass->Is_Second_Weapon(slot)) {
				continue;
			}
			WeaponTypeClass const * const weapon = Get_Class_Weapon_Data(slot)->Weapon;
			if (weapon == NULL || weapon->IsNeverUse || weapon->WarheadPtr == NULL) {
				refused |= 1u << slot;
				continue;
			}
			bool const is_meant = is_naval_target || is_in_air || weapon->WarheadPtr->IsAirstrike
				|| (weapon->IsDrainWeapon && techno->TClass->IsDrainable && DrainTarget == NULL && !is_ally)
				|| (weapon->WarheadPtr->IsElectricAssault && is_ally && building != NULL && building->Class->IsOverpowerable);
			if (is_meant) {
				if (Can_Strike_With(weapon, target)) {
					return(slot);
				}
				refused |= 1u << slot;
			}
		}
	}
	for (int slot = 0; slot < count; slot++) {
		if ((refused & (1u << slot)) == 0 && Can_Strike_With(Get_Class_Weapon_Data(slot)->Weapon, target)) {
			return(slot);
		}
	}
	return(0);
}


/// <summary>
/// Whether a designator can call an airstrike on this object with the warhead. AllowAirstrike answers for the type, or else any unit, and a
/// structure that allows C4 and is not both a ResourceGatherer and a ResourceDestination. AirstrikeTargets lists the kinds of object.
/// </summary>
bool TechnoClass::Takes_Airstrike(WarheadTypeClass const & warhead) const
{
	if (!Phobos_Target_Allowed(this, NULL, warhead.Keys.AirstrikeTargets.Flags, PhobosRules::HOUSE_ALL)) {
		return(false);
	}
	bool fallback = true;
	if (RTTI == RTTI_BUILDING) {
		BuildingTypeClass const & type = *static_cast<BuildingClass const *>(this)->Class;
		fallback = type.IsCanC4 && !(type.IsResourceDestination && type.IsResourceGatherer);
	}
	return(TClass->Unit.Armament.IsAirstrikeAllowed.value_or(fallback));
}


// The kinds of target the weapons of this object look for.
ThreatType TechnoClass::Weapon_Threats(void) const
{
	int threats = 0;
	for (int slot = 0; slot < TClass->Armed_Slots(); slot++) {
		WeaponTypeClass const * const weapon = Get_Class_Weapon_Data(slot)->Weapon;
		if (weapon != NULL) {
			threats |= weapon->Allowed_Threats();
		}
	}
	return((ThreatType)threats);
}


/// <summary>
/// Turns a vehicle without a turret to its target while its weapon reloads (NoTurret.TrackTarget).
/// </summary>
void UnitClass::Turn_Body_While_Reloading(WeaponTypeClass const & weapon)
{
	if (Class->IsTurretEquipped || Is_Chrono_Warping() || CurrentMission == MISSION_UNLOAD) {
		return;
	}
	if (weapon.IsOmniFire) {
		Turn_Body_For_Omni_Fire(weapon);
	} else if (NavCom == NULL && !Locomotion->Is_Moving() && !Class->IsLargeVisceroid && !Class->IsSmallVisceroid && !Class->IsJellyfish) {
		PrimaryFacing.Set_Desired(Direction(TarCom));
	}
}


/// <summary>
/// Drops the target a vehicle has kept on its way (KeepTargetOnMove) once the weapon no longer reaches it. When the vehicle has arrived it
/// attacks the target again if KeepTargetOnMove.NoMorePursuit=no.
/// </summary>
void UnitClass::Kept_Target_AI(void)
{
	if (!UnitState.IsTargetKept) {
		return;
	}
	ArmamentKeys const & keys = Class->Unit.Armament;
	if (TarCom == NULL || !keys.IsKeepingTarget) {
		Assign_Target(NULL);
		UnitState.IsTargetKept = false;
		return;
	}
	if (CurrentMission == MISSION_GUARD) {
		if (!keys.IsPursuitOver) {
			Assign_Mission(MISSION_ATTACK);
			UnitState.IsTargetKept = false;
			return;
		}
	} else if (CurrentMission != MISSION_MOVE) {
		return;
	}
	int const slot = keys.KeptTargetSlot >= 0 && keys.KeptTargetSlot < TechnoTypeClass::WEAPON_SLOT_COUNT ? keys.KeptTargetSlot : What_Weapon_Should_I_Use(TarCom);
	WeaponTypeClass * const weapon = Get_Class_Weapon_Data(slot)->Weapon;
	if (weapon == NULL) {
		return;
	}
	// The range check reads the range of the weapon type, so the extra distance counts there for the time of the check.
	int const range = weapon->Range;
	weapon->Range += keys.KeptTargetExtra.Leptons.value_or(0);
	bool const is_in_reach = Is_Close_Enough(TarCom, slot);
	weapon->Range = range;
	if (!is_in_reach) {
		Assign_Target(NULL);
		UnitState.IsTargetKept = false;
	}
}
