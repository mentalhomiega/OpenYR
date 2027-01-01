/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-only
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
// Adapted from Phobos (https://github.com/Phobos-developers/Phobos), src/Ext/SWType/FireSuperWeapon.cpp, GPL-3.0-only.

#include "always.h"

#include "limbobuilding.h"

#include "autotest.h"
#include "building.h"
#include "builtype.h"
#include "globals.h"
#include "house.h"
#include "houstype.h"
#include "secretlab.h"
#include "session.h"
#include "unittype.h"


namespace {

// Tells the owner's books that the structure came or went. They skip an object in limbo, which these structures stay in.
void Enter_In_Books(BuildingClass & building, bool came)
{
	building.IsInLimbo = false;
	if (came) {
		building.House->Tracking_Active_Add(&building, false);
	} else {
		building.House->Tracking_Active_Remove(&building, false);
	}
	building.IsInLimbo = true;
	building.House->RecalcPower = true;
	building.House->RecalcRadar = true;
	building.House->IsRecalcNeeded = true;
}

}


void Limbo_Deliver(BuildingTypeClass const & type, HouseClass & house, int id)
{
	if (type.BuildLimit > 0) {
		int owned = house.Owned_Count(&type);
		if (type.UndeploysInto != NULL) {
			owned += house.Owned_Count(type.UndeploysInto);
		}
		if (owned >= type.BuildLimit) {
			return;
		}
	}

	BuildingClass * const building = static_cast<BuildingClass *>(type.Create_One_Of(&house));
	if (building == NULL) {
		return;
	}
	building->IsLimboDelivered = true;
	building->LimboID = id;
	building->IsDown = true;
	building->IsReadyToCommence = true;
	building->HasOpened = true;
	building->Mission = MISSION_GUARD;
	building->MissionQueue = MISSION_NONE;
	building->DiscoveredBy.Set(&house);
	// A campaign counts power and radar only from structures the player knows of.
	if (Session.Type == GAME_NORMAL && PlayerPtr != NULL) {
		building->DiscoveredBy.Set(PlayerPtr);
	}
	building->IsAutoDeathTracked = type.AutoDeath.Is_Set();
	if (type.IsSecretLab) {
		house.SecretLabs.Add(building);
		Secret_Lab_Joined_Owner(*building, house);
	}
	Enter_In_Books(*building, true);
	AUTOTEST_LOG("limbo delivery %s to %s id %d frame %d\n", type.Name(), house.Class->Name(), id, (int)Frame);
}


void Remove_Limbo_Delivered(BuildingClass & building)
{
	if (!building.IsLimboDelivered || !building.IsActive) {
		return;
	}
	AUTOTEST_LOG("limbo kill %s of %s id %d frame %d\n", building.Class->Name(), building.House->Class->Name(), building.LimboID, (int)Frame);
	Enter_In_Books(building, false);
	building.IsLimboDelivered = false;
	if (building.Class->IsSecretLab) {
		building.House->SecretLabs.Delete(&building);
	}
	building.Record_The_Kill(NULL);
	building.Delete_Me();
}


int Limbo_Kill(HouseClass & house, int id, int most)
{
	int removed = 0;
	for (int index = 0; index < Buildings.Count() && removed < most; index++) {
		BuildingClass * const building = Buildings[index];
		if (building->House == &house && building->IsLimboDelivered && building->LimboID == id) {
			Remove_Limbo_Delivered(*building);
			removed++;
		}
	}
	return(removed);
}


void Limbo_Kill_All(HouseClass & house)
{
	for (int index = 0; index < Buildings.Count(); index++) {
		if (Buildings[index]->House == &house) {
			Remove_Limbo_Delivered(*Buildings[index]);
		}
	}
}
