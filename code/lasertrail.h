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
#include "ebolt.h"
#include "phobosrules.h"
#include "point.h"
#include "rgb.h"

#include <optional>
#include <string>
#include <vector>

class CCINIClass;
class HouseClass;
class SaveStreamClass;
class TechnoClass;


// A Phobos laser trail type: the keys of one art section that [LaserTrailTypes] lists.
class LaserTrailTypeClass
{
	public:
		LaserTrailTypeClass(void) = default;
		explicit LaserTrailTypeClass(char const * name) : Name(name) {}

		void Read_INI(CCINIClass const & ini);
		void Serialize(SaveStreamClass & stream);

		std::string Name;

		// A PhobosRules::LaserTrailDraw.
		unsigned DrawType = PhobosRules::LASER_TRAIL_LASER;
		RGBClass Color = RGBClass(255, 0, 0);
		bool IsHouseColor = false;
		int Thickness = 4;
		// Frames each segment takes to fade; -1 for 64, or 17 for a bolt and 15 for a beam.
		int FadeDuration = -1;
		int SegmentLength = 128;
		bool IsIgnoreVertical = false;
		bool IsIntense = false;
		bool IsCloakVisible = false;
		bool IsCloakVisibleDetectedOnly = false;

		// DropPodOnly: an infantry, vehicle or aircraft draws the trail only while it falls in a drop pod.
		bool IsDropPodOnly = false;
		// IsHideable: the trail follows the player's HideLaserTrailEffects.
		bool IsHideable = true;

		EBoltLookType Bolt;
		std::optional<RGBClass> BeamColor;
		double BeamAmplitude = 40.0;
};


// Where one trail of a techno type starts: a LaserTrailN entry of its art.
struct LaserTrailMount
{
	int Type = -1;
	TPoint3D<int> FLH = TPoint3D<int>(0, 0, 0);
	bool IsOnTurret = false;

	template<class STREAM>
	void Serialize(STREAM & stream)
	{
		stream.Serialize(Type);
		stream.Serialize(FLH);
		stream.Serialize(IsOnTurret);
	}
};


LaserTrailTypeClass const * Laser_Trail_Type(int index);

// Read laser trail type names as their numbers. A name [LaserTrailTypes] does not list is left out.
int Get_Laser_Trail_Type(CCINIClass const & ini, char const * section, char const * entry, int fallback);
std::vector<int> Get_Laser_Trail_Type_List(CCINIClass const & ini, char const * section, char const * entry, std::vector<int> const & fallback);

// Adds the types the art's [LaserTrailTypes] lists, and reads their sections.
void Declare_Laser_Trail_Types(CCINIClass const & art);
void Read_Laser_Trail_Types(CCINIClass const & art);
void Clear_Laser_Trail_Types(void);
void Serialize_Laser_Trail_Types(SaveStreamClass & stream);


/*
 * The laser trails an object or a projectile is drawing: where each one laid its last segment. Only the drawing
 * depends on it, so it is neither saved nor part of the sync check; a loaded game starts each trail afresh.
 */
class LaserTrailsClass
{
	public:
		void Update_Techno(TechnoClass const * techno);
		void Update_Projectile(std::vector<int> const & types, Coord const & from, Coord const & at, HouseClass const * house);
		void Reset(void);

	private:
		static void Draw(LaserTrailTypeClass const & type, Coord const & from, Coord const & at, RGBClass const & color);
		static void Extend(LaserTrailTypeClass const & type, std::optional<Coord> & last, Coord const & at, RGBClass const & color, bool visible);

		std::vector<std::optional<Coord>> Last;
};
