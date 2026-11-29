/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "phobosrules.h"
#include "typelist.h"

class AnimTypeClass;
class CCINIClass;
class HouseClass;
class TechnoClass;
class TechnoTypeClass;

// How an object that meets an AutoDeath condition ends (Phobos AutoDeath.Behavior).
enum AutoDeathBehavior : int {
	AUTODEATH_NONE,
	AUTODEATH_KILL,
	AUTODEATH_VANISH,
	AUTODEATH_SELL
};

// The AutoDeath.* keys of one TechnoType (Phobos). Nothing happens unless Behavior is set. A negative AllowLimboed
// value uses the [CombatDamage] value of the same name.
struct AutoDeathRules
{
	int Behavior = AUTODEATH_NONE;
	int AllowLimboed = -1;
	TypeList<AnimTypeClass const *> VanishAnimations;
	bool OnAmmoDepletion = false;
	bool OnOwnerChange = false;
	int OnOwnerChangeHumanToComputer = -1;
	int OnOwnerChangeComputerToHuman = -1;
	int AfterDelay = 0;
	TypeList<TechnoTypeClass *> TechnosDontExist;
	bool TechnosDontExistAny = false;
	int TechnosDontExistAllowLimboed = -1;
	unsigned TechnosDontExistHouses = PhobosRules::HOUSE_OWNER;
	TypeList<TechnoTypeClass *> TechnosExist;
	bool TechnosExistAny = true;
	int TechnosExistAllowLimboed = -1;
	unsigned TechnosExistHouses = PhobosRules::HOUSE_OWNER;
	int PlayerPowerState = PhobosRules::POWER_STATE_NONE;
	int PlayerMoneyMax = -1;
	int PlayerMoneyMin = -1;

	bool Is_Set(void) const {return(Behavior != AUTODEATH_NONE);}

	template<typename S>
	void Serialize(S & stream)
	{
		stream.Serialize(Behavior);
		stream.Serialize(AllowLimboed);
		stream.Serialize(VanishAnimations);
		stream.Serialize(OnAmmoDepletion);
		stream.Serialize(OnOwnerChange);
		stream.Serialize(OnOwnerChangeHumanToComputer);
		stream.Serialize(OnOwnerChangeComputerToHuman);
		stream.Serialize(AfterDelay);
		stream.Serialize(TechnosDontExist);
		stream.Serialize(TechnosDontExistAny);
		stream.Serialize(TechnosDontExistAllowLimboed);
		stream.Serialize(TechnosDontExistHouses);
		stream.Serialize(TechnosExist);
		stream.Serialize(TechnosExistAny);
		stream.Serialize(TechnosExistAllowLimboed);
		stream.Serialize(TechnosExistHouses);
		stream.Serialize(PlayerPowerState);
		stream.Serialize(PlayerMoneyMax);
		stream.Serialize(PlayerMoneyMin);
	}
};

// Reads AutoDeath.Behavior (kill, vanish or sell), or returns fallback when the key is absent; an unknown name is
// logged and leaves fallback.
int Get_AutoDeath_Behavior(CCINIClass const & ini, char const * section, char const * entry, int fallback);

// Reads AutoDeath.PlayerPowerState (none, low or consumer, full or normal), as Get_AutoDeath_Behavior reads its key.
int Get_Power_State(CCINIClass const & ini, char const * section, char const * entry, int fallback);

// Records that a type sets AutoDeath.Behavior, so AutoDeath_Limbo_AI has work to do.
void AutoDeath_Type_Uses(void);

// Checks the object's AutoDeath conditions and ends it when one is met. Returns true when the object was killed,
// removed or put on sale this frame; the caller then stops its AI for the frame.
bool AutoDeath_AI(TechnoClass * techno);

// Checks the AutoDeath conditions of the passengers that have been on the map before, which get no AI of their own.
// Does nothing while no type sets AutoDeath.Behavior.
void AutoDeath_Limbo_AI(void);

void Leave_Transport(TechnoClass * techno);

// Marks the object to die on its next check when AutoDeath.OnOwnerChange covers a change from one owner to the other.
void AutoDeath_Owner_Changed(TechnoClass * techno, HouseClass const * from, HouseClass const * to);
