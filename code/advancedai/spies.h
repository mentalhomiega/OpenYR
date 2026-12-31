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

class FootClass;
class HouseClass;
class KnowledgeClass;
class TechnoTypeClass;
struct SightingType;


// The spies of the advanced computer player: one at a time, each sent into the known enemy structure that gives the most.
class SpiesClass
{
	public:
		void Send_Out(HouseClass const & house, KnowledgeClass const & knowledge, int army_worth);

		// The spy to train now, or NULL.
		TechnoTypeClass const * Spy_To_Train(HouseClass & house) const;

		template<typename S>
		void Serialize(S & stream)
		{
			stream.Serialize(Spy);
			stream.Serialize(Target);
			stream.Serialize(LastFrame);
			stream.Serialize(HasTarget);
		}

	private:
		int Spy = 0;				// The one under way and the structure it goes for, by AbstractClass::ID, or 0.
		int Target = 0;
		int LastFrame = 0;			// When the last one set out.
		bool HasTarget = false;		// Whether there is a structure worth a spy, and an army that can do without him.
};
