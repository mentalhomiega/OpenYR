/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
#pragma once


#include <map>

#include "coord.h"
#include "vector.h"


class BuildingClass;
class FootClass;
class HouseClass;
class LightSourceClass;
class SaveStreamClass;
class TechnoClass;


/*
 * A patch of radiation left where a weapon with RadLevel goes off. It raises the radiation of
 * the cells around its center, weaker towards its edge, lights them in RadColor, and fades
 * away over RadDurationMultiple frames for each point of its level.
 */
class RadSiteClass
{
	public:
		// A type is a number of Rule->RadiationKinds; the house and the firer are kept only when the type asks for them.
		static void Irradiate(Coord const & where, int spread, int level, int type, HouseClass * house, TechnoClass * firer);
		static int Level_Centered_On(Cell const & cell, int spread, int type);

		// Hurt an object by every site that reaches it, each with its own type, owner and delay (Phobos). Used in place of the
		// plain radiation of the cells while Rule->RadiationKinds.Is_Custom.
		static void Radiate_Foot(FootClass * foot);
		static void Radiate_Building(BuildingClass * building);
		static void Update_All(void);
		static void Clear_All(void);
		static void Serialize_All(SaveStreamClass & stream);
		static void Detach_All(void const * target);

		void Serialize(SaveStreamClass & stream);

	private:
		void Activate(void);
		void Add(int level);
		bool Update(void);
		double Share(Cell const & cell) const;
		void Change_Cells(double factor);
		int Level_At(Cell const & cell) const;
		int Level_Left(void) const;
		bool Hurt(TechnoClass * object, int damage) const;
		static bool Radiate(TechnoClass * object, Cell const & cell, std::map<RadSiteClass const *, int> * counts);

		Cell BaseCell;
		int Spread;
		int SpreadInLeptons;
		int RadLevel;
		int LevelSteps;
		int Intensity;
		int IntensityDecrement;
		int Red;
		int Green;
		int Blue;
		int RadDuration;
		int RadTimeLeft;
		int LevelTimer;
		int LightTimer;
		LightSourceClass * Light;

		// The radiation type, the level steps left once the site has begun to fade, and who the damage counts for.
		int Type = -1;
		int StepsLeft = -1;
		HouseClass * House = NULL;
		TechnoClass * Firer = NULL;

		static DynamicVectorClass<RadSiteClass *> Sites;
};
