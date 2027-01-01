/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include <cstring>


/// Names derived from AbilityName

enum AbilityType {
	ABILITY_NONE = -1,

	ABILITY_FASTER,
	ABILITY_STRONGER,
	ABILITY_FIREPOWER,
	ABILITY_SCATTER,
	ABILITY_ROF,
	ABILITY_SIGHT,
	ABILITY_CLOAK,
	ABILITY_TIBERIUM_PROOF,
	ABILITY_VEIN_PROOF,
	ABILITY_SELF_HEAL,
	ABILITY_EXPLODES,
	ABILITY_RADAR_INVISIBLE,
	ABILITY_SENSORS,
	ABILITY_FEARLESS,
	ABILITY_C4,
	ABILITY_TIBERIUM_HEAL,
	ABILITY_GUARD_AREA,
	ABILITY_CRUSHER,

	// Ares: each grants the immunity of the matching per-type key.
	ABILITY_EMP_IMMUNE,
	ABILITY_RAD_IMMUNE,
	ABILITY_UNWARPABLE,
	ABILITY_POISON_IMMUNE,
	ABILITY_PSIONIC_WEAPON_IMMUNE,
	ABILITY_PSIONICS_IMMUNE,
	ABILITY_PROTECTED_DRIVER,

	// Phobos: CRITIMMUNE grants ImmuneToCrit, and CRITCHANCE applies VeteranCritChance to the object's critical hits.
	ABILITY_CRIT_IMMUNE,
	ABILITY_CRIT_CHANCE,

	// Phobos: VeteranReload, VeteranEmptyReload and VeteranRange apply to the object.
	ABILITY_RELOAD,
	ABILITY_EMPTY_RELOAD,
	ABILITY_RANGE,

	ABILITY_COUNT,
	ABILITY_FIRST = 0
};


struct AbilityFlagsType {
	public:
		AbilityFlagsType()
		{
			/// Init all flags to false.
			for (int type = ABILITY_FIRST; type < ABILITY_COUNT; type++) {
				AbilitiesFlag[type] = false;
			}
		}

		AbilityFlagsType & operator=(AbilityFlagsType const & that)
		{
			if (this != &that) {
				memcpy(this, &that, sizeof(*this));
			}
			return(*this);
		}

		bool const & operator[](AbilityType type) const { return(AbilitiesFlag[type]); }
		bool & operator[](AbilityType type) { return(AbilitiesFlag[type]); }

		// Carries the ability set to or from a save game.
		template<typename S>
		void Serialize(S & stream)
		{
			for (int type = ABILITY_FIRST; type < ABILITY_COUNT; type++) {
				// The last three came with save revision 191.
				if (type < ABILITY_RELOAD || stream.Revision() >= 191) {
					stream.Serialize(AbilitiesFlag[type]);
				}
			}
		}

	private:
		/*
		 * These are the abilities present in this set, one flag per AbilityType. A unit type
		 * keeps one such set for the abilities its veterans earn and another for its elites.
		 */
		bool AbilitiesFlag[ABILITY_COUNT];
};
