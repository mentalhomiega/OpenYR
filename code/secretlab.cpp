/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "secretlab.h"

#include "armortypes.h"
#include "building.h"
#include "builtype.h"
#include "ccrand.h"
#include "globals.h"
#include "house.h"
#include "houstype.h"
#include "infatype.h"
#include "_rules.h"
#include "rules.h"
#include "techtype.h"
#include "unittype.h"

#include <string>
#include <vector>


namespace {

// The items the lab may offer the owner: its SecretLab.PossibleBoons, or the [General] secret lists, without the
// ones the owner can build already and the ones the item's SecretLab houses keys refuse the owner's country.
std::vector<TechnoTypeClass const *> Boon_Candidates(BuildingClass const & lab, HouseClass const & owner)
{
	std::vector<TechnoTypeClass const *> candidates;
	auto consider = [&](TechnoTypeClass const * type) {
		if (type == NULL) return;
		if (!type->Allows_Secret_Lab_Country_Mask(owner.Own_Mask())) return;
		if (owner.Can_Build(type, false, false) > 0) return;
		candidates.push_back(type);
	};

	std::vector<std::string> const & listed = lab.Class->SecretLabPossibleBoons;
	if (!listed.empty()) {
		for (std::string const & name : listed) {
			consider(TechnoTypeClass::From_Name(name.c_str()));
		}
		return(candidates);
	}
	for (int index = 0; index < Rule->SecretInfantry.Count(); index++) consider(Rule->SecretInfantry[index]);
	for (int index = 0; index < Rule->SecretUnits.Count(); index++) consider(Rule->SecretUnits[index]);
	for (int index = 0; index < Rule->SecretBuildings.Count(); index++) consider(Rule->SecretBuildings[index]);
	return(candidates);
}


// Each lab draws on its own and uniformly, however many other labs there are (Ares secretlabboonweighting).
void Draw_Boon(BuildingClass & lab, HouseClass const & owner)
{
	lab.SecretProduct = NULL;
	std::vector<TechnoTypeClass const *> const candidates = Boon_Candidates(lab, owner);
	if (!candidates.empty()) {
		lab.SecretProduct = candidates[Random_Pick(0, (int)candidates.size() - 1)];
	}
}

}


void Secret_Lab_Joined_Owner(BuildingClass & lab, HouseClass const & owner)
{
	if (!Are_Ares_Rules() || !lab.Class->IsSecretLab || owner.Class->IsMultiplayPassive) {
		return;
	}
	if (lab.SecretProduct != NULL && !lab.Class->IsSecretLabGenerateOnCapture) {
		return;
	}
	Draw_Boon(lab, owner);
}


void Pick_Ares_Secret_Lab_Items(void)
{
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass * lab = Buildings[index];
		if (lab->Class->IsSecretLab && !lab->House->Class->IsMultiplayPassive) {
			Draw_Boon(*lab, *lab->House);
		}
	}
}
