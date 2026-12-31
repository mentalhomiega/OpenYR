/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include <vector>

class HouseClass;


// What the units of the advanced computer player destroyed and lost since the match began, in credits. All players begin alike, so an enemy
// should have made about as many units as the house has, and those it has not destroyed are the most that can be left.
class LedgerClass
{
	public:
		void Remember_Kill(HouseClass const & enemy, int worth);
		void Remember_Loss(int worth) {Lost += worth;}

		// What the armies of all enemies who are still there should be worth, when the house's own is worth so much.
		int Expected_Enemies(HouseClass const & house, int own_army) const;

		template<typename S>
		void Serialize(S & stream)
		{
			stream.Serialize(Accounts);
			stream.Serialize(Lost);
		}

	private:
		struct AccountType {
			HouseClass const * Enemy = nullptr;
			int Destroyed = 0;

			template<typename S>
			void Serialize(S & stream)
			{
				stream.Serialize(Enemy);
				stream.Serialize(Destroyed);
			}
		};

		std::vector<AccountType> Accounts;
		int Lost = 0;
};
