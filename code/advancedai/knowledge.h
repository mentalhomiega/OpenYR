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
#include "advancedai/roles.h"

#include <vector>

class HouseClass;
class TechnoClass;
class TechnoTypeClass;


// One enemy object a computer player has seen. Out of sight, the object itself is never read again.
struct SightingType {
	int ID = 0;						// AbstractClass::ID of the object.
	TechnoTypeClass const * Type = nullptr;
	HouseClass * Owner = nullptr;
	Cell Place = Cell(0, 0);
	Cell Before = Cell(0, 0);		// The last other cell it was seen in, or 0,0.
	int SeenFrame = 0;
	int Health = 100;				// Percent.
	bool IsPlaceKnown = true;		// Cleared when the place is in sight again and the object is not there.
	bool IsDugIn = false;

	bool Is_Building(void) const;
	AdvancedAIRoles::ModeType Mode(void) const {return(IsDugIn ? AdvancedAIRoles::ModeType::DUG_IN : AdvancedAIRoles::ModeType::EITHER);}
	bool Is_Armed(void) const;
	// Whether it takes or harms structures by walking in, or carries others who may.
	bool Is_Intruder(void) const;
	int Confidence(void) const;
	// The cost that still counts: less for a damaged object and for one unseen for long.
	int Worth(void) const;

	template<typename S>
	void Serialize(S & stream)
	{
		stream.Serialize(ID);
		stream.Serialize(Type);
		stream.Serialize(Owner);
		stream.Serialize(Place);
		stream.Serialize(Before);
		stream.Serialize(SeenFrame);
		stream.Serialize(Health);
		stream.Serialize(IsPlaceKnown);
		stream.Serialize(IsDugIn);
	}
};


// What a computer player has seen of its enemies, and when it last saw each part of the map. The advanced computer player decides by
// this alone, never by the enemies' own lists.
class KnowledgeClass
{
	public:
		static constexpr int BLOCK_CELLS = 8;
		static constexpr int BLOCKS_WIDE = AdvancedAIRules::SightMapClass::SIZE / BLOCK_CELLS;

		KnowledgeClass(void) : LookedFrame(BLOCKS_WIDE * BLOCKS_WIDE, -1) {}

		void Look(HouseClass const & house);
		void Shot_By(HouseClass const & house, TechnoClass const & shooter);

		std::vector<SightingType> const & Sightings(void) const {return(Seen);}
		// The frame the block of a cell was last in sight, or -1.
		int Looked_At(Cell const & cell) const;

		template<typename S>
		void Serialize(S & stream)
		{
			stream.Serialize(Seen);
			stream.Serialize(LookedFrame);
			stream.Serialize(LastLook);
			LookedFrame.resize(BLOCKS_WIDE * BLOCKS_WIDE, -1);
		}

		template<typename C>
		void Compute_CRC(C & crc) const
		{
			for (SightingType const & sighting : Seen) {
				crc(sighting.ID);
				crc(sighting.SeenFrame);
			}
		}

	private:
		void Note(TechnoClass const & techno);

		std::vector<SightingType> Seen;		// By ID.
		std::vector<int> LookedFrame;
		int LastLook = 0;
};
