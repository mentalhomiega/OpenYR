/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * Follows ideas of the Advanced AI by Rampastring in Vinifera (GPL-3.0-or-later).
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "advancedai/roles.h"
#include "rtti.hh"

#include <array>
#include <utility>
#include <vector>

class HouseClass;
class KnowledgeClass;
class TechnoTypeClass;
struct AttackPlanType;


// Picks what the factories of the advanced computer player make: what trades best against the enemies it has seen, with some variety.
class RecruiterClass
{
	public:
		enum KindType {VEHICLES, SOLDIERS, AIRCRAFT_KIND, SHIPS, KIND_COUNT};

		// What the army has to be able to do.
		enum class ReachType {
			ANY,
			DISTANT,			// Ships, aircraft and long-range weapons only.
			OVERSEAS,		// Ships, aircraft, those who cross the water, and a guard for the island.
		};

		// Works out anew what the types of one kind are worth.
		void Rank(HouseClass & house, KnowledgeClass const & knowledge, AttackPlanType const * plan, KindType kind, ReachType reach);

		// Notes what soldiers of a type destroyed or were lost, in credits.
		void Remember(TechnoTypeClass const & type, int destroyed, int lost);

		// The type to make next, or NULL to make nothing now.
		TechnoTypeClass const * Choose(HouseClass & house, KindType kind, ReachType reach) const;

		// The types the house cannot make yet that would do clearly better than those it can, the best first.
		std::vector<TechnoTypeClass const *> const & Better_Types(KindType kind) const {return(BetterTypes[kind]);}
		// Whether the best type of one kind does clearly better than the best of the other, as the army stands now.
		bool Prefers(HouseClass const & house, KindType kind, KindType other) const;

		template<typename S>
		void Serialize(S & stream)
		{
			for (std::vector<RankType> & ranks : Ranks) {
				stream.Serialize(ranks);
			}
			for (std::vector<TechnoTypeClass const *> & types : BetterTypes) {
				stream.Serialize(types);
			}
			stream.Serialize(Records);
		}

	private:
		struct RankType {
			TechnoTypeClass const * Type = nullptr;
			int Value = 0;
			bool IsHomebound = false;		// It cannot leave the island.

			template<typename S>
			void Serialize(S & stream)
			{
				stream.Serialize(Type);
				stream.Serialize(Value);
				stream.Serialize(IsHomebound);
			}
		};

		// What became of the soldiers of a type.
		struct RecordType {
			TechnoTypeClass const * Type = nullptr;
			int Destroyed = 0;
			int Lost = 0;

			template<typename S>
			void Serialize(S & stream)
			{
				stream.Serialize(Type);
				stream.Serialize(Destroyed);
				stream.Serialize(Lost);
			}
		};

		int Value_Of(HouseClass & house, TechnoTypeClass const & type, std::vector<AdvancedAIRoles::ForceType> const & enemies) const;
		void Look_Ahead(HouseClass & house, std::vector<AdvancedAIRoles::ForceType> const & enemies, KindType kind);
		int Worth_Of_All(HouseClass const & house) const;
		int Best_Value(HouseClass const & house, KindType kind) const;
		bool Leaves_Money_To(HouseClass & house, KindType kind, KindType other) const;
		int Experience_With(TechnoTypeClass const & type) const;

		std::vector<RecordType> Records;
		std::array<std::vector<RankType>, KIND_COUNT> Ranks;	// The best first.
		std::array<std::vector<TechnoTypeClass const *>, KIND_COUNT> BetterTypes;
};
