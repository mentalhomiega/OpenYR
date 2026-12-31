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

#include <vector>

class BuildingClass;
class FootClass;
class HouseClass;
class KnowledgeClass;


// The structures of nobody that an engineer can take for the house: oil derricks, hospitals, airports and the like. Only those in a part of
// the map the house has looked at count.
class NeutralStructuresClass
{
	public:
		// Sends engineers of those who are free, and follows up on the ones under way.
		void Take(HouseClass const & house, KnowledgeClass const & knowledge, std::vector<FootClass *> const & free);

		// Whether an engineer more would have a structure to take.
		bool Wants_Engineer(void) const {return(IsEngineerWanted);}
		bool Is_Under_Way(int engineer) const;

		template<typename S>
		void Serialize(S & stream)
		{
			stream.Serialize(Trips);
			stream.Serialize(Failed);
			stream.Serialize(IsEngineerWanted);
		}

	private:
		// An engineer on its way into a structure, both by AbstractClass::ID.
		struct TripType {
			int Engineer = 0;
			int Building = 0;
			int StartFrame = 0;

			template<typename S>
			void Serialize(S & stream)
			{
				stream.Serialize(Engineer);
				stream.Serialize(Building);
				stream.Serialize(StartFrame);
			}
		};

		// A structure an engineer did not reach.
		struct FailureType {
			int Building = 0;
			int Frame = 0;

			template<typename S>
			void Serialize(S & stream)
			{
				stream.Serialize(Building);
				stream.Serialize(Frame);
			}
		};

		int Value_Of(HouseClass const & house, KnowledgeClass const & knowledge, BuildingClass const & building) const;

		std::vector<TripType> Trips;
		std::vector<FailureType> Failed;
		bool IsEngineerWanted = false;
};
