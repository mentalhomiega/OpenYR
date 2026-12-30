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

#include "coord.h"

#include "advancedai/airules.h"

#include <vector>

class BuildingTypeClass;
class FootClass;
class HouseClass;
class KnowledgeClass;
class TechnoTypeClass;
class UnitClass;
struct SightingType;


// The ships of the advanced computer player, and the waters they sail. They wait off the naval yard, meet what comes near it, and go out
// together against what they can hit from the water.
class FleetClass
{
	public:
		// Finds the water beside the base that leads to the enemies, and settles whether ships are of use there.
		void Look_For_Waters(HouseClass & house, KnowledgeClass const & knowledge, bool is_marooned);

		// How many naval yards the house needs: several when ships are its main force and there is money for them.
		int Yards_Wanted(int money) const;
		bool Is_Main_Force(void) const {return(Harbor != Cell(0, 0) && Need == NeedType::CONQUER);}
		// Whether more ships are of use, beyond those it has.
		bool Wants_Ships(HouseClass const & house, KnowledgeClass const & knowledge) const;

		// Where a naval yard goes: on the water that leads to the enemies. 0,0 when there is no such place.
		Cell Place_For_Yard(HouseClass const & house, BuildingTypeClass const & type) const;

		void Sail(HouseClass const & house, KnowledgeClass const & knowledge);

		template<typename S>
		void Serialize(S & stream)
		{
			stream.Serialize(Need);
			stream.Serialize(Harbor);
			stream.Serialize(Anchorage);
			stream.Serialize(Stage);
			stream.Serialize(StageFrame);
			stream.Serialize(Members);
			stream.Serialize(Strength);
			stream.Serialize(Target);
			stream.Serialize(IsSearching);
			stream.Serialize(Way);
			stream.Serialize(Leg);
			stream.Serialize(LastAttackFrame);
			stream.Serialize(ProgressFrame);
			stream.Serialize(ProgressMark);
			stream.Serialize(Avoided);
			stream.Serialize(AvoidedFrame);
			if (stream.Is_Loading()) {
				Need = static_cast<NeedType>(AdvancedAIRules::Saved_Choice(static_cast<int>(Need), static_cast<int>(NeedType::COUNT)));
				Stage = static_cast<StageType>(AdvancedAIRules::Saved_Choice(static_cast<int>(Stage), static_cast<int>(StageType::COUNT)));
				if (Stage == StageType::SAIL) {
					AdvancedAIRules::Check_Saved_Way(Way, Leg, Target);
				}
			}
		}

		template<typename C>
		void Compute_CRC(C & crc) const
		{
			crc(static_cast<int>(Need));
			crc(static_cast<int>(Stage));
			crc(StageFrame);
			crc(static_cast<int>(Members.size()));
		}

	private:
		using ShipsType = std::vector<FootClass *>;

		enum class NeedType {
			NONE,
			ANSWER,			// The enemies have ships near by, and somebody has to stop them.
			CONQUER,		// There is no way to the enemies by land.

			COUNT
		};

		enum class StageType {
			WAIT,			// Everyone is off the harbor.
			SAIL,			// The members are on their way, leg by leg.
			ASSAULT,

			COUNT
		};

		ShipsType Ships(HouseClass const & house) const;
		bool Meet_Raiders(HouseClass const & house, KnowledgeClass const & knowledge, ShipsType const & ships, int & orders) const;
		void Gather(HouseClass const & house, KnowledgeClass const & knowledge, ShipsType ships);
		void Lead(HouseClass const & house, KnowledgeClass const & knowledge, ShipsType const & members, int & orders);
		// Whether there was a target; the ships that can hit it from the water are the ones to go.
		bool Find_Target(KnowledgeClass const & knowledge, ShipsType const & ships, Cell const & from, Cell & target) const;
		Cell Waters_To_Search(KnowledgeClass const & knowledge, Cell const & from) const;
		void Set_Stage(HouseClass const & house, StageType stage, char const * reason, int odds);

		NeedType Need = NeedType::NONE;
		Cell Harbor = Cell(0, 0);			// Water at the naval yard, or where it can go.
		Cell Anchorage = Cell(0, 0);		// Where the ships wait.
		StageType Stage = StageType::WAIT;
		int StageFrame = 0;
		std::vector<int> Members;			// The ships of the attack under way, by AbstractClass::ID.
		int Strength = 0;					// What they were worth when they left.
		Cell Target = Cell(0, 0);
		bool IsSearching = false;			// Nothing is known at the target.
		std::vector<Cell> Way;
		int Leg = 0;
		int LastAttackFrame = 0;
		int ProgressFrame = 0;				// When the assault last did any damage.
		int ProgressMark = 0;
		std::vector<int> Avoided;			// Structures the ships could not hurt, by ID.
		int AvoidedFrame = 0;
};
