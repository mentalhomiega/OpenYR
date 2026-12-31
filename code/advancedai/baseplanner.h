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

#include "struct.hh"

#include <vector>

class BuildingTypeClass;
class HouseClass;
class KnowledgeClass;
class RecruiterClass;
class UnitTypeClass;


// Decides the next structure of the advanced computer player by what the house needs now. It keeps at most one structure for each
// construction yard on the base plan, and the house's own code places it.
class BasePlannerClass
{
	public:
		// What the fleet asks for.
		struct NavalNeedType {
			int Yards = 0;
			bool IsMainForce = false;		// No enemy can be reached by land.
		};

		// Whether the ore in reach is as good as gone, and no other field is free.
		bool Is_Ore_Gone(void) const {return(IsOreGone);}
		// Sells a structure the house has no use for any more, when it has no other way to pay for its army.
		void Sell_For_Army(HouseClass & house);

		// Puts the next structure on the base plan when a construction yard is free.
		void Plan(HouseClass & house, KnowledgeClass const & knowledge, NavalNeedType const & naval, RecruiterClass const & recruiter);

		// The house found no defense it can build, or no place for one.
		void Note_No_Defense(void) {Note_No_Place(STRUCT_NONE);}

		// Whether the house saves its money for the structure on order instead of its army.
		bool Is_Saving(HouseClass & house) const;

		int Refineries_Wanted(HouseClass const & house) const;
		int Harvesters_Worth_It(void) const;

		UnitTypeClass const * Base_Unit_To_Build(HouseClass & house) const;
		void Deploy_Base_Units(HouseClass & house);

		void Look_For_Ore(HouseClass & house);
		// Goes on with the search for a new ore field, if there is one.
		void Search_On(HouseClass & house, KnowledgeClass const & knowledge);

		template<typename S>
		void Serialize(S & stream)
		{
			stream.Serialize(IsStarted);
			stream.Serialize(Wanted);
			stream.Serialize(IsUrgent);
			stream.Serialize(PlanFrame);
			stream.Serialize(OreInReach);
			stream.Serialize(OreCell);
			stream.Serialize(NewField);
			stream.Serialize(NewFieldFrame);
			stream.Serialize(NoPlace);
			stream.Serialize(SearchRow);
			stream.Serialize(BlockCredits);
			stream.Serialize(Fields);
			stream.Serialize(OreWorth);
			stream.Serialize(FarOre);
			stream.Serialize(FarOreFrame);
			stream.Serialize(IsOreGone);
			stream.Serialize(OreGoneFrame);
			if (stream.Is_Loading()) {
				Check_Saved_Search();
			}
		}

	private:
		struct ChoiceType {
			int Type = STRUCT_NONE;		// STRUCT_NONE for a base defense, which the house picks.
			char const * Reason = nullptr;	// NULL while nothing is needed.
			bool IsUrgent = false;
		};
		struct OreFieldType {
			int Credits = 0;
			int Worth = 0;				// The same, with far ore counted for less.
			Cell Middle = Cell(0, 0);
		};
		// An ore field that may get a construction yard.
		struct FieldType {
			int Value = 0;
			Cell Middle = Cell(0, 0);

			template<typename S>
			void Serialize(S & stream)
			{
				stream.Serialize(Value);
				stream.Serialize(Middle);
			}
		};
		// A structure the base had no room for, or STRUCT_NONE for a base defense. It is not wanted again for a while.
		struct NoPlaceType {
			int Type = STRUCT_NONE;
			int Frame = 0;

			template<typename S>
			void Serialize(S & stream)
			{
				stream.Serialize(Type);
				stream.Serialize(Frame);
			}
		};

		static OreFieldType Ore_Around(Cell const & center);
		ChoiceType Choose(HouseClass & house, KnowledgeClass const & knowledge, NavalNeedType const & naval, RecruiterClass const & recruiter) const;
		void Look_For_New_Field(HouseClass & house);
		void Rank_Fields(HouseClass const & house, KnowledgeClass const & knowledge);
		bool Is_Too_Far(Cell const & ore) const;
		bool Has_No_Place(int type) const;
		void Note_No_Place(int type);
		void Check_Saved_Search(void);

		bool IsStarted = false;
		int Wanted = STRUCT_NONE;
		bool IsUrgent = false;
		int PlanFrame = 0;
		int OreInReach = 0;				// Credits.
		Cell OreCell = Cell(0, 0);
		Cell NewField = Cell(0, 0);		// Where the next construction yard goes, or 0,0.
		int NewFieldFrame = 0;
		std::vector<NoPlaceType> NoPlace;
		int SearchRow = -1;				// The next row of blocks the search for a new field adds up, or -1 while there is none.
		std::vector<int> BlockCredits;	// The ore of each block so far.
		std::vector<FieldType> Fields;	// Those not tried yet, the best last.
		int OreWorth = 0;				// The ore in reach, with far ore counted for less.
		Cell FarOre = Cell(0, 0);		// Ore that no refinery could be placed near to, or 0,0.
		int FarOreFrame = 0;
		bool IsOreGone = false;
		int OreGoneFrame = 0;
};
