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
		enum KindType {VEHICLES, SOLDIERS, AIRCRAFT_KIND, KIND_COUNT};

		// Works out anew what the types of one kind are worth.
		void Rank(HouseClass const & house, KnowledgeClass const & knowledge, AttackPlanType const * plan, KindType kind, bool wants_reach);

		// Notes what soldiers of a type destroyed or were lost, in credits.
		void Remember(TechnoTypeClass const & type, int destroyed, int lost);

		// The type to make next, or NULL to make nothing now.
		TechnoTypeClass const * Choose(HouseClass & house, KindType kind) const;

		template<typename S>
		void Serialize(S & stream)
		{
			for (std::vector<RankType> & ranks : Ranks) {
				stream.Serialize(ranks);
			}
			stream.Serialize(Records);
		}

	private:
		struct RankType {
			TechnoTypeClass const * Type = nullptr;
			int Value = 0;

			template<typename S>
			void Serialize(S & stream)
			{
				stream.Serialize(Type);
				stream.Serialize(Value);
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

		int Experience_With(TechnoTypeClass const & type) const;

		std::vector<RecordType> Records;
		std::array<std::vector<RankType>, KIND_COUNT> Ranks;	// The best first.
};
