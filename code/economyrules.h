/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "always.h"

#include <algorithm>


/*
 * Income, computer-harvester and low-power arithmetic that depends on rules values and counts
 * only, apart from the house that applies it, so a test can run it on its own.
 */
namespace EconomyRules
{
	// What the ore purifier bonus adds to a house.
	struct PurifierPayout {
		int Points;
		int Credits;
	};

	// The bonus for ore delivered: purifiers times PurifierBonus times the ore, kept as a
	// single-precision share without rounding to whole units. A positive share adds five points per
	// unit of it and pays the ore's price times the house's income multiplier per unit of it, each
	// cut to a whole number. A share of zero or less adds nothing.
	inline PurifierPayout Purifier_Payout(int purifiers, double purifier_bonus, int ore, int credit_value, double income_mult)
	{
		double const share = static_cast<double>(purifiers) * Truncate_To_Single(purifier_bonus) * static_cast<double>(ore);
		float const bonus = Truncate_To_Single(share);
		PurifierPayout payout = {0, 0};
		if (bonus > 0) {
			payout.Points = static_cast<int>(bonus * 5.0);
			payout.Credits = static_cast<int>(credit_value * income_mult * bonus);
		}
		return(payout);
	}

	// The entry of a difficulty list for a difficulty slot, counted from 0, or 0 when the slot is
	// outside the list. The list needs Count() and operator[].
	template<typename List>
	inline int Difficulty_Entry(List const & list, int difficulty)
	{
		if (difficulty >= 0 && difficulty < list.Count()) {
			return(list[difficulty]);
		}
		return(0);
	}

	// The number of ore gatherers a computer house keeps: HarvestersPerRefinery for each refinery
	// it owns, or AISlaveMinerNumber when no refinery type can be built, whatever refineries it owns.
	inline int Harvester_Target(int per_refinery, int refineries, bool refinery_buildable, int slave_miners)
	{
		return(refinery_buildable ? per_refinery * refineries : slave_miners);
	}

	// The distance in cells of an ore gatherer's scan (Ares Harvester.*): the type's own setting when it writes one, 0 or
	// more, else the [General] distance, which the rules hold in leptons (256 to a cell) and gamemd cuts to whole cells.
	inline int Harvester_Cells(int type_cells, int rule_leptons)
	{
		return(type_cells >= 0 ? type_cells : rule_leptons / 256);
	}

	// The hitpoints a structure loses at each DamageDelay while its house is short of power (Ares Degrade.*): the type's own
	// Degrade.Amount when it writes one, 0 or more, else Degrade.AmountNormal for a structure that makes or needs no power and
	// Degrade.AmountConsumer for one that needs power.
	inline int Degrade_Amount(int type_amount, int power, int amount_normal, int amount_consumer)
	{
		if (type_amount >= 0) {
			return(type_amount);
		}
		return(power >= 0 ? amount_normal : amount_consumer);
	}

	// The damage an object takes on entering a cell of a tiberium (Ares TiberiumDamageEnabled): the tiberium's Damage when
	// written, 0 or more, else a tenth of its Power, at least 1.
	inline int Tiberium_Damage(int damage, int power)
	{
		return(damage >= 0 ? damage : std::max(power / 10, 1));
	}

	// Whether an idle mobile slave miner is due to wake after idle_frames: past the vehicle type's Harvester.KickDelay when it
	// writes one, where a value below 0 never wakes it (Ares), else past [General] SlaveMinerKickFrameDelay.
	inline bool Kick_Due(int idle_frames, int rule_delay, bool type_set, int type_delay)
	{
		if (type_set) {
			return(type_delay >= 0 && idle_frames > type_delay);
		}
		return(idle_frames > rule_delay);
	}
}
