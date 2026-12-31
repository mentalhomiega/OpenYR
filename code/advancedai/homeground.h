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

class BuildingClass;
class HouseClass;


// The ground of a base that has to stay clear: the doors of its factories and the ways of its harvesters. It is worked out anew for
// each use, and holds nothing that has to be saved.
class HomeGroundClass
{
	public:
		void Survey(HouseClass const & house);

		// Whether a door or a harvester needs the cell.
		bool Is_Lane(Cell const & cell) const {return(Lanes.Is_Seen(cell.X, cell.Y));}
		// Whether a structure of the base plan that does not stand yet is to be put there.
		bool Is_Site(Cell const & cell) const {return(Sites.Is_Seen(cell.X, cell.Y));}
		// Whether an army may stand there: no lane, no ore, no site, and nothing built on it.
		bool Is_Free(Cell const & cell) const;

		// The free cell closest to one that belongs to the same zone, or 0,0 when there is none within the radius.
		Cell Free_Near(Cell const & cell, int zone, int radius) const;

		// How many of the cells around a cell are free and in the zone, in percent.
		int Openness(Cell const & cell, int zone) const;
		// The place near a cell where an army has the most room. A cell farther away must be the better for it.
		Cell Open_Place_Near(Cell const & cell, int zone) const;

	private:
		void Mark_Door(BuildingClass const & building);
		void Mark_Way_To_Ore(BuildingClass const & refinery);

		void Mark_Sites(HouseClass const & house);

		AdvancedAIRules::SightMapClass Lanes;
		AdvancedAIRules::SightMapClass Sites;
};
