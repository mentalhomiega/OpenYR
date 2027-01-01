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

#include "warheadkill.h"

#include "autotest.h"
#include "house.h"
#include "phobostarget.h"
#include "techno.h"
#include "techtype.h"
#include "warhead.h"
#include "weapon.h"


void WarheadKillKeys::Read(CCINIClass const & ini, char const * section)
{
	Houses.Flags = Get_Affected_Houses(ini, section, "KillWeapon.AffectsHouses", Houses.Flags);
	Targets.Flags = Get_Affected_Targets(ini, section, "KillWeapon.Affects", Targets.Flags);
	FirerHouses.Flags = Get_Affected_Houses(ini, section, "KillWeapon.OnFirer.AffectsHouses", FirerHouses.Flags);
	FirerTargets.Flags = Get_Affected_Targets(ini, section, "KillWeapon.OnFirer.Affects", FirerTargets.Flags);
	KeyTable::Read(*this, ini, section);
}


static void Set_Off_Kill_Weapon(WeaponTypeClass const * weapon, TechnoClass const * victim, TechnoClass * at, TechnoClass * firer, HouseClass * house)
{
	if (!victim->TClass->WarheadVictim.Suppresses_Kill_Weapon(weapon)) {
		AUTOTEST_LOG("kill weapon %s for %s on %s\n", weapon->Name(), victim->TClass->Name(), at->TClass->Name());
		at->Detonate_Weapon_On_Self(const_cast<WeaponTypeClass *>(weapon), weapon->Attack, firer, house);
	}
}


void Apply_Kill_Effects(WarheadTypeClass const * warhead, TechnoClass * victim, TechnoClass * source, HouseClass * house)
{
	WarheadKillKeys const & keys = warhead->Kills;
	if (source != NULL) {
		house = source->House;
	}
	if (keys.Weapon != nullptr && (house == NULL || Phobos_House_Allowed(keys.Houses.Flags, house, victim->House))
		&& Phobos_Techno_Allowed(victim, keys.Targets.Flags)) {
		Set_Off_Kill_Weapon(keys.Weapon, victim, victim, source, house);
	}
	if (keys.FirerWeapon != nullptr && source != NULL && source->IsActive && Phobos_House_Allowed(keys.FirerHouses.Flags, house, victim->House)
		&& Phobos_Techno_Allowed(victim, keys.FirerTargets.Flags)) {
		Set_Off_Kill_Weapon(keys.FirerWeapon, victim, source, source, house);
	}
	if (keys.IsPassengersTrapped) {
		victim->Kill_Cargo(source);
	}
}
