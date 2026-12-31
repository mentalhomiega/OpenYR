/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "advancedai/ledger.h"

#include "globals.h"
#include "house.h"
#include "houstype.h"

#include <algorithm>


void LedgerClass::Remember_Kill(HouseClass const & enemy, int worth)
{
	auto found = std::find_if(Accounts.begin(), Accounts.end(), [&](AccountType const & account) { return(account.Enemy == &enemy); });
	if (found == Accounts.end()) {
		Accounts.push_back({&enemy, 0});
		found = Accounts.end() - 1;
	}
	found->Destroyed += worth;
}


int LedgerClass::Expected_Enemies(HouseClass const & house, int own_army) const
{
	int sum = 0;
	for (int index = 0; index < Houses.Count(); index++) {
		HouseClass const & enemy = *Houses[index];
		if (&enemy == &house || enemy.IsDefeated || enemy.IsObserver || enemy.Class->IsMultiplayPassive || house.Is_Ally(&enemy)) {
			continue;
		}
		auto const found = std::find_if(Accounts.begin(), Accounts.end(), [&](AccountType const & account) { return(account.Enemy == &enemy); });
		sum += std::max(0, own_army + Lost - (found != Accounts.end() ? found->Destroyed : 0));
	}
	return(sum);
}
