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
#include "mzone.hh"

#include "advancedai/airules.h"
#include "advancedai/knowledge.h"

#include <array>
#include <cstdint>
#include <vector>


// The map in blocks of 8 by 8 cells, for finding the way of a group of ground units around what is known to shoot at it. It is worked
// out anew for each search, and holds nothing that has to be saved.
class RouteMapClass
{
	public:
		static constexpr int WIDE = KnowledgeClass::BLOCKS_WIDE;

		// Finds the blocks a unit can reach from a cell by its kind of movement.
		void Survey(Cell const & from, MZoneType movement = MZONE_NORMAL);

		// Adds danger, in credits of enemy worth, to a cell's block and those beside it.
		void Add_Danger(Cell const & cell, int worth);

		// The cells to go by, about a block apart, ending at the reachable block closest to the target. Empty when there is no way.
		// A strong force, by its worth, minds danger less.
		std::vector<Cell> Way_To(Cell const & from, Cell const & target, int own_worth) const;

		// A cell that ground units reach in the block of a cell, or 0,0.
		Cell Spot_In_Block(Cell const & cell) const {return(Is_Inside(cell) ? Spots[Block(cell)] : Cell(0, 0));}
		// How far a cell is from the closest of these, in cells; INT_MAX when it is farther than the limit.
		int Distance_From(Cell const & cell, int limit) const;
		// The same for the closest block that has one.
		Cell Reachable_Near(Cell const & cell) const;

	private:
		static int Block(Cell const & cell) {return(cell.Y / KnowledgeClass::BLOCK_CELLS * WIDE + cell.X / KnowledgeClass::BLOCK_CELLS);}
		static bool Is_Inside(Cell const & cell);

		int Closest_Block(Cell const & cell) const;

		std::array<Cell, WIDE * WIDE> Spots;		// A reachable cell of each block, or 0,0.
		std::array<int, WIDE * WIDE> Danger;
};
