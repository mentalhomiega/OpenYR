/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "coord.h"

#include <vector>

class FootClass;
class HouseClass;
class KnowledgeClass;


// Decides which soldiers of a computer player are better off dug in, by the enemies it sees now. It remembers since when each soldier
// stands as it does, so that nobody jumps up and down.
class StancesClass
{
	public:
		// Takes in what the house sees now. Call it before a round of questions.
		void Look(HouseClass const & house, KnowledgeClass const & knowledge);

		// Whether a soldier who can dig in should be dug in now, or stay so.
		bool Is_Better_Dug_In(FootClass const & soldier);

		template<typename S>
		void Serialize(S & stream)
		{
			stream.Serialize(Records);
		}

	private:
		struct RecordType {
			int ID = 0;
			int ChangeFrame = 0;		// When it was first seen in its present mode.
			int UsefulFrame = 0;		// When digging in last had a use.
			bool IsDugIn = false;

			template<typename S>
			void Serialize(S & stream)
			{
				stream.Serialize(ID);
				stream.Serialize(ChangeFrame);
				stream.Serialize(UsefulFrame);
				stream.Serialize(IsDugIn);
			}
		};

		RecordType & Record_Of(int id, bool is_dug_in);

		std::vector<RecordType> Records;	// By ID.
};
