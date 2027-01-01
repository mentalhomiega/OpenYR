/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "autodeath.h"

#include "_rules.h"
#include "anim.h"
#include "autotest.h"
#include "building.h"
#include "builtype.h"
#include "ccini.h"
#include "ccrand.h"
#include "dbgprint.h"
#include "foot.h"
#include "globals.h"
#include "house.h"
#include "houstype.h"
#include "infantry.h"
#include "limbobuilding.h"
#include "phobostarget.h"
#include "phobostechno.h"
#include "rules.h"
#include "techno.h"
#include "techtype.h"

namespace {

bool AutoDeathInUse = false;

PhobosRules::FlagName const BEHAVIOR_NAMES[] = {
	{"kill", AUTODEATH_KILL}, {"vanish", AUTODEATH_VANISH}, {"sell", AUTODEATH_SELL}
};


// Whether the house, or with houses other than owner alone every house that list allows, has an object of the type.
bool Type_Exists(TechnoTypeClass const * type, HouseClass const * owner, unsigned houses, bool allow_limboed)
{
	auto const has = [&](HouseClass const * house) {
		return((allow_limboed ? house->Owned_Count(type) : house->Active_Count(type)) > 0);
	};
	if (houses == PhobosRules::HOUSE_OWNER) {
		return(has(owner));
	}
	for (int index = 0; index < Houses.Count(); index++) {
		HouseClass const * house = Houses[index];
		if (house != NULL && Phobos_House_Allowed(houses, owner, house) && has(house)) {
			return(true);
		}
	}
	return(false);
}


int Existing_Types(TypeList<TechnoTypeClass *> const & types, HouseClass const * owner, unsigned houses, bool allow_limboed)
{
	int existing = 0;
	for (int index = 0; index < types.Count(); index++) {
		if (Type_Exists(types[index], owner, houses, allow_limboed)) {
			existing++;
		}
	}
	return(existing);
}


// The conditions that depend on the owner and the other objects in the game, AutoDeath steps 7 to 10.
bool Owner_Condition_Met(TechnoClass const * techno, AutoDeathRules const & rules)
{
	HouseClass * house = techno->House;
	if (rules.PlayerPowerState != PhobosRules::POWER_STATE_NONE
		&& PhobosRules::Power_State_Kills(rules.PlayerPowerState, house->Power_Fraction() < 1)) {
		return(true);
	}
	if (PhobosRules::Money_Kills(house->Available_Money(), rules.PlayerMoneyMax, rules.PlayerMoneyMin)) {
		return(true);
	}
	if (rules.TechnosDontExist.Count() > 0) {
		bool const limboed = PhobosRules::Set_Or(rules.TechnosDontExistAllowLimboed, Rule->IsAutoDeathTechnosDontExistAllowLimboed);
		int const existing = Existing_Types(rules.TechnosDontExist, house, rules.TechnosDontExistHouses, limboed);
		if (PhobosRules::Dont_Exist_Kills(existing, rules.TechnosDontExist.Count(), rules.TechnosDontExistAny)) {
			return(true);
		}
	}
	if (rules.TechnosExist.Count() > 0) {
		bool const limboed = PhobosRules::Set_Or(rules.TechnosExistAllowLimboed, Rule->IsAutoDeathTechnosExistAllowLimboed);
		int const existing = Existing_Types(rules.TechnosExist, house, rules.TechnosExistHouses, limboed);
		if (PhobosRules::Exist_Kills(existing, rules.TechnosExist.Count(), rules.TechnosExistAny)) {
			return(true);
		}
	}
	return(false);
}


void Remove_Occupants(TechnoClass * techno)
{
	BuildingClass * building = techno->As_BuildingClass();
	if (building == NULL) {
		return;
	}
	while (building->Occupants.Count() > 0) {
		InfantryClass * occupant = building->Occupants[0];
		Referrer_Removed(building, occupant);
		building->Occupants.Delete_Index(0);
		occupant->Record_The_Kill(techno);
		occupant->Delete_Me();
	}
	building->Update_Threat_In_Cell();
}


}


/// <summary>
/// Takes a passenger out of its Transporter's hold before it is removed, handing the gunner's place on as an unload
/// does. An object without a Transporter is left alone.
/// </summary>
void Leave_Transport(TechnoClass * techno)
{
	FootClass * foot = techno->As_FootClass();
	TechnoClass * transport = techno->Transporter;
	if (foot == NULL || transport == NULL) {
		return;
	}
	bool const was_gunner = transport->Cargo.Attached_Object() == foot;
	transport->Cargo.Detach(foot);
	Set_Ref(techno, techno->Transporter, NULL);
	if (transport->TClass->IsGunner && was_gunner) {
		FootClass * next = transport->Cargo.Attached_Object();
		if (next == NULL) {
			transport->Remove_Gunner(foot);
		} else {
			transport->Receive_Gunner(next);
		}
	}
}


namespace {


// Removes the object without a death: no death weapon, explosion or wreck. Its passengers and occupants die with it,
// and it counts as a loss of its own owner.
void Remove_Quietly(TechnoClass * techno)
{
	Leave_Transport(techno);
	techno->Kill_Cargo(techno);
	Remove_Occupants(techno);
	techno->Record_The_Kill_By_House(techno->House);
	techno->Delete_Me();
}


bool End(TechnoClass * techno, AutoDeathRules const & rules)
{
	if (BuildingClass * const given = techno->As_BuildingClass(); given != NULL && given->IsLimboDelivered) {
		Remove_Limbo_Delivered(*given);
		return(true);
	}
	AUTOTEST_LOG("autodeath %s of %s behavior %d limbo %d frame %d\n", techno->TClass->Name(), techno->House->Class->Name(), rules.Behavior, (int)techno->IsInLimbo, (int)Frame);
	if (techno->IsInLimbo) {
		Remove_Quietly(techno);
		return(true);
	}
	BuildingClass * building = techno->As_BuildingClass();
	switch (rules.Behavior) {
		case AUTODEATH_VANISH:
			if (rules.VanishAnimations.Count() > 0) {
				int const pick = rules.VanishAnimations.Count() > 1 ? Random_Pick(0, rules.VanishAnimations.Count() - 1) : 0;
				AnimClass * anim = new AnimClass(rules.VanishAnimations[pick], techno->Center_Coord());
				anim->OwnerHouse = (HousesType)techno->House->HeapID;
			}
			Remove_Quietly(techno);
			return(true);

		case AUTODEATH_SELL:
			// Only a structure with a build-up can be sold; anything else is killed.
			if (building != NULL && building->Class->Get_Buildup_Data() != NULL) {
				if (building->Get_Mission() != MISSION_DECONSTRUCTION) {
					building->Sell_Back(1);
				}
				return(false);
			}
			break;

		default:
			break;
	}
	int damage = techno->Strength;
	techno->Take_Damage(damage, 0, Rule->C4Warhead, NULL, true, false);
	return(true);
}

}


int Get_AutoDeath_Behavior(CCINIClass const & ini, char const * section, char const * entry, int fallback)
{
	return((int)Get_Phobos_Choice(ini, section, entry, (unsigned)fallback, BEHAVIOR_NAMES));
}


int Get_Power_State(CCINIClass const & ini, char const * section, char const * entry, int fallback)
{
	return((int)Get_Phobos_Choice(ini, section, entry, (unsigned)fallback, PhobosRules::POWER_STATE_NAMES));
}


void AutoDeath_Type_Uses(void)
{
	AutoDeathInUse = true;
}


bool AutoDeath_AI(TechnoClass * techno)
{
	AutoDeathRules const & rules = techno->TClass->AutoDeath;
	if (!rules.Is_Set() || !techno->IsActive) {
		return(false);
	}
	if (techno->IsInLimbo && !PhobosRules::Set_Or(rules.AllowLimboed, Rule->IsAutoDeathAllowLimboed)) {
		return(false);
	}
	if (techno->IsAutoDeathPending) {
		return(End(techno, rules));
	}
	if (rules.OnAmmoDepletion && techno->TClass->MaxAmmo > 0 && techno->Ammo <= 0) {
		return(End(techno, rules));
	}
	if (rules.AfterDelay > 0) {
		if (techno->AutoDeathFrame < 0) {
			techno->AutoDeathFrame = Frame + rules.AfterDelay;
		} else if (Frame >= techno->AutoDeathFrame) {
			return(End(techno, rules));
		}
	}
	if (Owner_Condition_Met(techno, rules)) {
		return(End(techno, rules));
	}
	return(false);
}


void AutoDeath_Limbo_AI(void)
{
	if (!AutoDeathInUse) {
		return;
	}
	// The count is read on every pass. After a check that ends an object the same place is checked again, in case the
	// removal shortened the list.
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass * techno = Technos[index];
		if (techno == NULL || !techno->IsInLimbo || !techno->IsAutoDeathTracked || !techno->IsActive
				|| (techno->Transporter == NULL && (techno->RTTI != RTTI_BUILDING || !static_cast<BuildingClass *>(techno)->IsLimboDelivered))) {
			continue;
		}
		if (AutoDeath_AI(techno)) {
			index--;
		}
	}
}


void AutoDeath_Owner_Changed(TechnoClass * techno, HouseClass const * from, HouseClass const * to)
{
	AutoDeathRules const & rules = techno->TClass->AutoDeath;
	if (!rules.Is_Set() || from == NULL || to == NULL || from == to) {
		return;
	}
	bool const reverting = techno->TechnoState->IsRevertingOwner;
	if (reverting && techno->TClass->TechnoKeys->AutoDeathSparesRevert.value_or(Rule->TechnoKeys->IsAutoDeathSparingRevert)) {
		return;
	}
	if (techno->IsInLimbo && !reverting && !PhobosRules::Set_Or(rules.AllowLimboed, Rule->IsAutoDeathAllowLimboed)) {
		return;
	}
	bool const human_to_computer = PhobosRules::Set_Or(rules.OnOwnerChangeHumanToComputer, rules.OnOwnerChange);
	bool const computer_to_human = PhobosRules::Set_Or(rules.OnOwnerChangeComputerToHuman, rules.OnOwnerChange);
	if (PhobosRules::Owner_Change_Kills(human_to_computer, computer_to_human, from->Is_Human_Player(), to->Is_Human_Player())) {
		techno->IsAutoDeathPending = true;
	}
}
