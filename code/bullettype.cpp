/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2025 Electronic Arts Inc.
 * Copyright 2026 OpenTS contributors
 *
 * Contains material derived from Electronic Arts source code.
 * Modified by OpenTS contributors, 2026.
 * EA's GPLv3 Section 7 additional terms and supplemental warranty
 * disclaimers apply; see LICENSE.md.
 ******************************************************************************/

/* $Header: /CounterStrike/BBDATA.CPP 1     3/03/97 10:24a Joe_bostic $ */
/***********************************************************************************************
 ***              C O N F I D E N T I A L  ---  W E S T W O O D  S T U D I O S               ***
 ***********************************************************************************************
 *                                                                                             *
 *                 Project Name : Command & Conquer                                            *
 *                                                                                             *
 *                    File Name : BBDATA.CPP                                                   *
 *                                                                                             *
 *                   Programmer : Joe L. Bostic                                                *
 *                                                                                             *
 *                   Start Date : May 23, 1994                                                 *
 *                                                                                             *
 *                  Last Update : July 19, 1996 [JLB]                                          *
 *                                                                                             *
 *---------------------------------------------------------------------------------------------*
 * Functions:                                                                                  *
 *   BulletTypeClass::As_Reference -- Returns with a reference to the bullet type object specif*
 *   BulletTypeClass::BulletTypeClass -- Constructor for bullet type objects.                  *
 *   BulletTypeClass::Init_Heap -- Initialize the heap objects for the bullet type.            *
 *   BulletTypeClass::Load_Shapes -- Load shape data for bullet types.                         *
 *   BulletTypeClass::One_Time -- Performs the one time processing for bullets.                *
 *   BulletTypeClass::Read_INI -- Fetch the bullet type data from the INI database.            *
 *   BulletTypeClass::operator delete -- Deletes a bullet type object from the special heap.   *
 *   BulletTypeClass::operator new -- Allocates a bullet type object from the special heap.    *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */

#include "always.h"

#include "bullettype.h"

#include "_map.h"
#include "_rules.h"
#include "animtype.h"
#include "cell.h"
#include "computerai.h"
#include "findmake.h"
#include "globals.h"
#include "incdec.h"
#include "lasertrail.h"
#include "phobosrules.h"
#include "psystype.h"
#include "rules.h"
#include "savestream.h"
#include "scheme.h"
#include "sun.h"
#include "swizzle.h"
#include "trajmath.h"
#include "tracker.h"
#include "vector.h"
#include "weapon.h"

#include <algorithm>


/***********************************************************************************************
 * BulletTypeClass::BulletTypeClass -- Constructor for bullet type objects.                    *
 *                                                                                             *
 *    This is basically a constructor for static type objects used by bullets. All bullets     *
 *    are of a type constructed by this routine at game initialization time.                   *
 *                                                                                             *
 * INPUT:   see below...                                                                       *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   10/17/1994 JLB : Created.                                                                 *
 *   07/17/1996 JLB : Uses correct default values.                                             *
 *=============================================================================================*/
BulletTypeClass::BulletTypeClass(char const * name) :
	BASECLASS(name),
	IsAirburst(false),
	IsFloater(false),
	IsSubjectToElevation(false),
	IsHigh(false),
	IsSubjectToCliffs(false),
	IsSubjectToGround(false),
	IsSubjectToWalls(false),
	IsSubjectToTrenches(true),
	IsSubjectToBuildings(false),
	IsVeryHigh(false),
	IsLevel(false),
	IsShadow(true),
	IsArcing(false),
	IsDropping(false),
	IsInvisible(false),
	IsProximityArmed(false),
	IsFueled(false),
	IsFaceless(true),
	IsInaccurate(false),
	FlakScatter(false),
	IsAntiAircraft(false),
	IsAntiGround(true),
	IsDegenerate(false),
	IsBouncy(false),
	IsAnimPalette(false),
	IsSplits(false),
	AirburstSpread(-1),
	AroundTarget(-1),
	BallisticScatterMin(-1),
	BallisticScatterMax(-1),
	IsAntiVehicle(false),
	Cluster(1),
	ClusterScatterMin(CELL_LEPTON),
	ClusterScatterMax(CELL_LEPTON * 2),
	Interceptable(-1),
	IsInterceptableDeleteOnIntercept(false),
	InterceptableWeaponOverride(nullptr),
	IsInterceptArmored(false),
	AirburstWeapon(NULL),
	ShrapnelWeapon(NULL),
	ShrapnelCount(0),
	ShrapnelAffectsGround(-1),
	ShrapnelAffectsBuildings(-1),
	Elasticity(.75),
	Acceleration(3),
	CourseLockDuration(0),
	IsVertical(false),
	DetonationAltitude(0),
	Color(0),
	Trailer(0),
	AttachedSystem(NULL),
	SpawnDelay(3),
	ScaledSpawnDelay(0),
	IsScalable(false),
	IsFirersPalette(false),
	ROT(0),
	RetargetAccuracy(0),
	Arming(0),
	AnimLow(0),
	AnimHigh(0),
	AnimRate(0),
	AnimLength(1),
	ImageAnim(NULL),
	IsImageAnimKnown(false)
{
	Create_ID();

	IsSentient = true;
	IsStealthy = true;
	IsSelectable = false;
	IsLegalTarget = false;
	IsInsignificant = true;
	IsImmune = true;
	IsFootprint = false;

	BulletTypes.Add(this);

	AbstractTypePtrTracker.Add(this);
}


/// <summary>
/// Removes this bullet type from the game.
/// This routine severs any references other objects hold to this bullet type before
/// dropping it from the type databases.
/// </summary>
BulletTypeClass::~BulletTypeClass(void)
{
	Detach_This_From_All(this, true);
	AbstractTypePtrTracker.Delete(this);
	BulletTypes.Delete(this);
}


/***********************************************************************************************
 * BulletTypeClass::Read_INI -- Fetch the bullet type data from the INI database.              *
 *                                                                                             *
 *    Use this routine to fetch override information about this bullet type class object       *
 *    from the INI database specified.                                                         *
 *                                                                                             *
 * INPUT:   ini   -- Reference to the INI database to examine.                                 *
 *                                                                                             *
 * OUTPUT:  bool; Was the section for this bullet found and the data extracted?                *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/19/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
bool BulletTypeClass::Read_INI(CCINIClass const & ini)
{
	if (BASECLASS::Read_INI(ini)) {

		Arming = ini.Get_Int(Name(), "Arm", Arming);
		AnimLength = std::max(ini.Get_Int(Name(), "AnimLength", AnimLength), 1);
		ROT = ini.Get_Int(Name(), "ROT", ROT);
		Elasticity = ini.Get_Float(Name(), "Elasticity", Elasticity);
		Acceleration = ini.Get_Int(Name(), "Acceleration", Acceleration);
		CourseLockDuration = ini.Get_Int(Name(), "CourseLockDuration", CourseLockDuration);
		IsVertical = ini.Get_Bool(Name(), "Vertical", IsVertical);
		DetonationAltitude = ini.Get_Int(Name(), "DetonationAltitude", DetonationAltitude);
		Color = ini.Get_Scheme_Index(Name(), "Color", Color);
		IsArcing = ini.Get_Bool(Name(), "Arcing", IsArcing);
		IsFloater = ini.Get_Bool(Name(), "Floater", IsFloater);
		IsSubjectToElevation = ini.Get_Bool(Name(), "SubjectToElevation", IsSubjectToElevation);
		IsHigh = ini.Get_Bool(Name(), "High", IsHigh);
		IsSubjectToCliffs = ini.Get_Bool(Name(), "SubjectToCliffs", IsSubjectToCliffs);
		IsSubjectToWalls = ini.Get_Bool(Name(), "SubjectToWalls", IsSubjectToWalls);
		IsSubjectToGround = ini.Get_Bool(Name(), "SubjectToGround", IsSubjectToGround);
		IsSubjectToTrenches = ini.Get_Bool(Name(), "SubjectToTrenches", IsSubjectToTrenches);
		IsSubjectToBuildings = ini.Get_Bool(Name(), "SubjectToBuildings", IsSubjectToBuildings);
		IsVeryHigh = ini.Get_Bool(Name(), "VeryHigh", IsVeryHigh);
		IsLevel = ini.Get_Bool(Name(), "Level", IsLevel);
		IsShadow = ini.Get_Bool(Name(), "Shadow", IsShadow);
		IsDropping = ini.Get_Bool(Name(), "Dropping", IsDropping);
		IsInvisible = ini.Get_Bool(Name(), "Inviso", IsInvisible);
		if (ini.Is_Present(Name(), "Gravity")) {
			Gravity = ini.Get_Double(Name(), "Gravity", 0.0);
		}
		Keys.Read_INI(ini, Name());
		TrajectoryRules::Read_INI(Trajectory, ini, Name());
		if (Trajectory) {
			// A trajectory replaces the game's own ways to fly.
			IsArcing = false;
			IsInvisible = false;
			IsVertical = false;
			ROT = 0;
		}
		IsProximityArmed = ini.Get_Bool(Name(), "Proximity", IsProximityArmed);
		IsFueled = ini.Get_Bool(Name(), "Ranged", IsFueled);
		IsInaccurate = ini.Get_Bool(Name(), "Inaccurate", IsInaccurate);
		FlakScatter = ini.Get_Bool(Name(), "FlakScatter", FlakScatter);
		IsAntiAircraft = ini.Get_Bool(Name(), "AA", IsAntiAircraft);
		IsAntiGround = ini.Get_Bool(Name(), "AG", IsAntiGround);
		IsDegenerate = ini.Get_Bool(Name(), "Degenerates", IsDegenerate);
		IsBouncy = ini.Get_Bool(Name(), "Bouncy", IsBouncy);
		IsAirburst = ini.Get_Bool(Name(), "Airburst", IsAirburst);
		Cluster = ini.Get_Int(Name(), "Cluster", Cluster);
		ClusterScatterMin = ini.Get_Lepton(Name(), "ClusterScatter.Min", ClusterScatterMin);
		ClusterScatterMax = ini.Get_Lepton(Name(), "ClusterScatter.Max", ClusterScatterMax);
		IsAntiVehicle = ini.Get_Bool(Name(), "AV", IsAntiVehicle);
		IsSplits = ini.Get_Bool(Name(), "Splits", IsSplits);
		{
			double const spread = ini.Get_Float(Name(), "AirburstSpread", AirburstSpread >= 0 ? (double)AirburstSpread / CELL_LEPTON_W : -1.0);
			AirburstSpread = spread >= 0.0 ? (int)(spread * CELL_LEPTON_W) : -1;
			if (ini.Is_Present(Name(), "AroundTarget")) {
				AroundTarget = ini.Get_Bool(Name(), "AroundTarget", false) ? 1 : 0;
			}
			double const scatter_min = ini.Get_Float(Name(), "BallisticScatter.Min", BallisticScatterMin >= 0 ? (double)BallisticScatterMin / CELL_LEPTON_W : -1.0);
			double const scatter_max = ini.Get_Float(Name(), "BallisticScatter.Max", BallisticScatterMax >= 0 ? (double)BallisticScatterMax / CELL_LEPTON_W : -1.0);
			BallisticScatterMin = scatter_min >= 0.0 ? (int)(scatter_min * CELL_LEPTON_W) : -1;
			BallisticScatterMax = scatter_max >= 0.0 ? (int)(scatter_max * CELL_LEPTON_W) : -1;
		}
		RetargetAccuracy = ini.Get_Float(Name(), "RetargetAccuracy", RetargetAccuracy);
		IsRetargetSelf = ini.Get_Bool(Name(), "RetargetSelf", IsRetargetSelf);
		RetargetSelfProbability = ini.Get_Double(Name(), "RetargetSelf.Probability", RetargetSelfProbability);
		SplitsTargetingDistance = ini.Get_Lepton(Name(), "Splits.TargetingDistance", SplitsTargetingDistance);
		if (ini.Is_Present(Name(), "Splits.TargetingDistance.Cylindrical")) {
			SplitsTargetingDistanceCylindrical = ini.Get_Bool(Name(), "Splits.TargetingDistance.Cylindrical", false) ? 1 : 0;
		}
		SplitsTargetCellRange = ini.Get_Int(Name(), "Splits.TargetCellRange", SplitsTargetCellRange);
		if (ini.Is_Present(Name(), "Splits.AllowRepeatTargets")) {
			SplitsAllowRepeatTargets = ini.Get_Bool(Name(), "Splits.AllowRepeatTargets", false) ? 1 : 0;
		}
		if (ini.Is_Present(Name(), "Splits.UseWeaponTargeting")) {
			SplitsUseWeaponTargeting = ini.Get_Bool(Name(), "Splits.UseWeaponTargeting", false) ? 1 : 0;
		}
		if (ini.Is_Present(Name(), "Airburst.UseCluster")) {
			AirburstUseCluster = ini.Get_Bool(Name(), "Airburst.UseCluster", false) ? 1 : 0;
		}
		IsAirburstRandomClusters = ini.Get_Bool(Name(), "Airburst.RandomClusters", IsAirburstRandomClusters);
		IsAirburstTargetAsSource = ini.Get_Bool(Name(), "Airburst.TargetAsSource", IsAirburstTargetAsSource);
		if (ini.Is_Present(Name(), "Airburst.TargetAsSource.SkipHeight")) {
			AirburstTargetAsSourceSkipHeight = ini.Get_Bool(Name(), "Airburst.TargetAsSource.SkipHeight", false) ? 1 : 0;
		}
		if (ini.Is_Present(Name(), "AirburstWeapon.ApplyFirepowerMult")) {
			AirburstWeaponApplyFirepowerMult = ini.Get_Bool(Name(), "AirburstWeapon.ApplyFirepowerMult", false) ? 1 : 0;
		}
		AirburstWeaponSourceScatterMin = ini.Get_Lepton(Name(), "AirburstWeapon.SourceScatterMin", AirburstWeaponSourceScatterMin);
		AirburstWeaponSourceScatterMax = ini.Get_Lepton(Name(), "AirburstWeapon.SourceScatterMax", AirburstWeaponSourceScatterMax);
		AttachedSystem = TGet_Class(ini, Name(), "AttachedSystem", AttachedSystem);

		IsScalable = ini.Get_Bool(Name(), "Scalable", IsScalable);
		IsFirersPalette = ini.Get_Bool(Name(), "FirersPalette", IsFirersPalette);

		if (ini.Get_String(Name(), "Image", "", GraphicName) > 0) {
			Trailer = TGet_Class(ArtINI, Graphic_Name(), "Trailer", Trailer);
			SpawnDelay = ArtINI.Get_Int(Graphic_Name(), "SpawnDelay", SpawnDelay);
			IsFaceless = !ArtINI.Get_Bool(Graphic_Name(), "Rotates", !IsFaceless);
		}

		AirburstWeapon = TGet_Class(ini, Name(), "AirburstWeapon", AirburstWeapon);
		if (ini.Is_Present(Name(), "Interceptable")) {
			Interceptable = ini.Get_Bool(Name(), "Interceptable", false) ? 1 : 0;
		}
		IsInterceptableDeleteOnIntercept = ini.Get_Bool(Name(), "Interceptable.DeleteOnIntercept", IsInterceptableDeleteOnIntercept);
		InterceptableWeaponOverride = TGet_Class(ini, Name(), "Interceptable.WeaponOverride", InterceptableWeaponOverride);
		IsInterceptArmored = IsInterceptArmored || ini.Is_Present(Name(), "Armor");
		ShrapnelWeapon = TGet_Class(ini, Name(), "ShrapnelWeapon", ShrapnelWeapon);
		ShrapnelCount = ini.Get_Int(Name(), "ShrapnelCount", ShrapnelCount);
		if (ini.Is_Present(Name(), "Shrapnel.AffectsGround")) {
			ShrapnelAffectsGround = ini.Get_Bool(Name(), "Shrapnel.AffectsGround", false) ? 1 : 0;
		}
		if (ini.Is_Present(Name(), "Shrapnel.AffectsBuildings")) {
			ShrapnelAffectsBuildings = ini.Get_Bool(Name(), "Shrapnel.AffectsBuildings", false) ? 1 : 0;
		}

		IsImageAnimKnown = false;
		Keys.Read_Art_INI(ArtINI, Graphic_Name());
		AnimLow = ArtINI.Get_Int(Graphic_Name(), "AnimLow", AnimLow);
		AnimHigh = ArtINI.Get_Int(Graphic_Name(), "AnimHigh", AnimHigh);
		AnimRate = ArtINI.Get_Int(Graphic_Name(), "AnimRate", AnimRate);

		IsAnimPalette = ArtINI.Get_Bool(Graphic_Name(), "AnimPalette", IsAnimPalette);
		// A projectile without an Image key keeps its art under its own name.
		if (Graphic_Name()[0] != 0) {
			LaserTrailTypes = Get_Laser_Trail_Type_List(ArtINI, Graphic_Name(), "LaserTrail.Types", LaserTrailTypes);
		} else {
			LaserTrailTypes = Get_Laser_Trail_Type_List(ArtINI, Name(), "LaserTrail.Types", LaserTrailTypes);
		}

		if (!IsInvisible) {
			Fetch_Normal_Image();
		}
		if (IsVoxel) {
			Fetch_Voxel_Image();
		}

		return(true);
	}
	return(false);
}


/// <summary>
/// Converts an ASCII bullet name into a bullet type number.
/// This routine is used by the rules parser. A name that is not already known will be
/// added to the bullet database rather than rejected.
/// </summary>
/// <param name="name">Pointer to the ASCII name of the bullet type.</param>
/// <returns>Returns with the bullet type of that name. If no name was supplied, or the
/// name is the "none" placeholder, then BULLET_NONE is returned.</returns>
BulletType BulletTypeClass::From_Name(char const * name)
{
	if (name != NULL && stricmp(name, "<none>")) {
		for (int index = BULLET_FIRST; index < BulletTypes.Count(); index++) {
			if (stricmp(name, BulletTypes[index]->Name()) == 0) {
				return(BulletType(index));
			}
		}
		BulletTypeClass *ptr = new BulletTypeClass(name);
		return(BulletType(BulletTypes.ID(ptr)));

	}
	return(BULLET_NONE);
}


/// <summary>
/// Converts a bullet type number into its ASCII name.
/// </summary>
/// <param name="bullet">The bullet type to fetch the name of.</param>
/// <returns>Returns with the name of the bullet type. If the type is not a legal one,
/// then NULL is returned.</returns>
const char * BulletTypeClass::Name_From(BulletType bullet)
{
	if ((unsigned)bullet < (unsigned)BulletTypes.Count()) {
		return(BulletTypes[bullet]->Name());
	}
	return(NULL);
}


/// <summary>
/// Adjusts a coordinate so that it is legal for a bullet of this type.
/// This routine lifts the coordinate clear of the terrain, so that a bullet is never
/// created or moved to a spot buried in the landscape.
/// </summary>
/// <param name="coord">The coordinate to be adjusted.</param>
/// <returns>Returns with the adjusted coordinate.</returns>
Coord const BulletTypeClass::Coord_Fixup(Coord const & coord) const
{
	Coord c = coord;
	int height = Map.Get_Height_GL(c);
	int z = c.Z;
	if (z <= height) {
		z = Map.Get_Height_GL(c) + 1;
	}
	c.Z = z;
	return(c);
}


/// <summary>
/// Submits this bullet type's data to the running checksum.
/// This routine is used by the multiplayer sync check to prove that every machine is
/// playing by the same bullet rules.
/// </summary>
/// <param name="crc">The checksum engine to submit this object's data to.</param>
void BulletTypeClass::Compute_CRC(CRCEngine & crc) const
{
	BASECLASS::Compute_CRC(crc);
	crc(IsAirburst);
	crc(IsHigh);
	crc(IsSubjectToCliffs);
	crc(IsSubjectToWalls);
	if (IsSubjectToGround) {
		crc(IsSubjectToGround);
	}
	crc(IsSubjectToTrenches);
	crc(IsSubjectToBuildings);
	crc(IsShadow);
	crc(IsArcing);
	crc(IsDropping);
	crc(IsLevel);
	crc(IsInvisible);
	crc(IsProximityArmed);
	crc(IsFueled);
	crc(IsFaceless);
	crc(IsInaccurate);
	crc(FlakScatter);
	crc(IsAntiAircraft);
	crc(IsAntiGround);
	crc(IsDegenerate);
	crc(IsBouncy);
	crc(Elasticity);
	crc(Acceleration);
	crc(CourseLockDuration);
	crc(ROT);
	crc(Arming);
	crc(IsSplits);
	crc(AirburstSpread);
	crc(AroundTarget);
	crc(BallisticScatterMin);
	crc(BallisticScatterMax);
	crc(RetargetAccuracy);
	// The Phobos split and airburst keys join the check only when set away from their defaults, so stock data gives the
	// same value as before. The numbers are the defaults in bullettype.h.
	if (IsRetargetSelf != true) crc(IsRetargetSelf);
	if (RetargetSelfProbability != 0.5) crc(RetargetSelfProbability);
	if (SplitsTargetingDistance != 1280) crc(SplitsTargetingDistance);
	if (SplitsTargetingDistanceCylindrical != -1) crc(SplitsTargetingDistanceCylindrical);
	if (SplitsTargetCellRange != 3) crc(SplitsTargetCellRange);
	if (SplitsAllowRepeatTargets != -1) crc(SplitsAllowRepeatTargets);
	if (SplitsUseWeaponTargeting != -1) crc(SplitsUseWeaponTargeting);
	if (AirburstUseCluster != -1) crc(AirburstUseCluster);
	if (IsAirburstRandomClusters != false) crc(IsAirburstRandomClusters);
	if (IsAirburstTargetAsSource != false) crc(IsAirburstTargetAsSource);
	if (AirburstTargetAsSourceSkipHeight != -1) crc(AirburstTargetAsSourceSkipHeight);
	if (AirburstWeaponApplyFirepowerMult != -1) crc(AirburstWeaponApplyFirepowerMult);
	if (AirburstWeaponSourceScatterMin != 0) crc(AirburstWeaponSourceScatterMin);
	if (AirburstWeaponSourceScatterMax != 0) crc(AirburstWeaponSourceScatterMax);
	if (Trajectory) Trajectory->Compute_CRC(crc);
	if (Gravity) crc(*Gravity);
	Keys.Compute_CRC(crc);
	crc(SpawnDelay);
	crc(IsScalable);
}


double BulletTypeClass::Pull(void) const
{
	double const gravity = Gravity.value_or(Rule->Gravity);
	return(IsFloater ? gravity * 0.5 : gravity);
}


CellClass * BulletTypeClass::Terrain_Obstacle(Coord const & source, Coord const & target, bool is_targeting) const
{
	if (!Keys.Has_Terrain_Rule()) {
		return(NULL);
	}
	Cell const first = source.As_Cell();
	Cell const last = target.As_Cell();
	int const paces = std::max(abs(first.X - last.X), abs(first.Y - last.Y));
	TrajMath::Vector const way = TrajMath::To_Vector(target - source);
	Coord const step = paces > 0 ? Coord(TrajMath::To_Place(way * (1.0 / paces))) : Coord(0, 0, 0);
	Coord at = source;
	for (int pace = 0; pace < paces + (is_targeting ? 1 : 0); pace++) {
		CellClass & cell = Map[at];
		if (is_targeting ? Keys.Is_Shot_Blocked(cell) : Keys.Is_Burst_Over(cell)) {
			return(&cell);
		}
		at += step;
	}
	return(NULL);
}


/// <summary>
/// Re-attaches the artwork this bullet type names.
/// The artwork is fetched again once the members have been read, since a pointer into the
/// mix files does not survive a save.
/// </summary>
void BulletTypeClass::Post_Load(void)
{
	BASECLASS::Post_Load();

	Fetch_Voxel_Image();
	Fetch_Normal_Image();
}


AnimTypeClass const * BulletTypeClass::Image_Anim(void) const
{
	if (!IsImageAnimKnown) {
		// A projectile without an Image key keeps its art under its own name.
		AnimType const anim = AnimTypeClass::From_Name(Graphic_Name()[0] != 0 ? Graphic_Name() : Name());
		ImageAnim = anim != ANIM_NONE ? AnimTypes[anim] : NULL;
		IsImageAnimKnown = true;
	}
	return(ImageAnim);
}


// Whether interceptors may shoot at the projectile: its Interceptable, else [CombatDamage] ProjectileInterceptable (Phobos).
bool BulletTypeClass::Is_Interceptable(void) const
{
	return(PhobosRules::Set_Or(Interceptable, Rule->IsProjectileInterceptable));
}


/// <summary>
/// Lists the members this bullet type carries.
/// </summary>
/// <param name="stream">The stream carrying the members.</param>
void BulletTypeClass::Serialize(SaveStreamClass & stream)
{
	BASECLASS::Serialize(stream);

	stream.Serialize(IsAirburst);
	stream.Serialize(IsFloater);
	stream.Serialize(IsSubjectToElevation);
	stream.Serialize(IsHigh);
	stream.Serialize(IsSubjectToCliffs);
	stream.Serialize(IsSubjectToWalls);
	stream.Serialize(IsSubjectToGround);
	stream.Serialize(IsSubjectToTrenches);
	stream.Serialize(IsSubjectToBuildings);
	stream.Serialize(IsVeryHigh);
	stream.Serialize(IsShadow);
	stream.Serialize(IsArcing);
	stream.Serialize(IsDropping);
	stream.Serialize(IsLevel);
	stream.Serialize(IsInvisible);
	stream.Serialize(IsProximityArmed);
	stream.Serialize(IsFueled);
	stream.Serialize(IsFaceless);
	stream.Serialize(IsInaccurate);
	stream.Serialize(FlakScatter);
	stream.Serialize(IsAntiAircraft);
	stream.Serialize(IsAntiGround);
	stream.Serialize(IsDegenerate);
	stream.Serialize(IsBouncy);
	stream.Serialize(IsAnimPalette);
	stream.Serialize(IsScalable);
	stream.Serialize(IsFirersPalette);
	stream.Serialize(SpawnDelay);
	stream.Serialize(ScaledSpawnDelay);
	stream.Serialize(IsSplits);
	stream.Serialize(IsAntiVehicle);
	stream.Serialize(Cluster);
	stream.Serialize(ClusterScatterMin);
	stream.Serialize(ClusterScatterMax);
	stream.Serialize(LaserTrailTypes);
	stream.Serialize(Interceptable);
	stream.Serialize(IsInterceptableDeleteOnIntercept);
	stream.Serialize(InterceptableWeaponOverride);
	stream.Serialize(IsInterceptArmored);
	stream.Serialize(AirburstWeapon);
	stream.Serialize(ShrapnelWeapon);
	stream.Serialize(ShrapnelCount);
	stream.Serialize(ShrapnelAffectsGround);
	stream.Serialize(ShrapnelAffectsBuildings);
	stream.Serialize(Elasticity);
	stream.Serialize(Acceleration);
	stream.Serialize(CourseLockDuration);
	stream.Serialize(IsVertical);
	stream.Serialize(DetonationAltitude);
	stream.Serialize(Color);
	stream.Serialize(Trailer);
	stream.Serialize(AttachedSystem);
	stream.Serialize(ROT);
	stream.Serialize(RetargetAccuracy);
	stream.Serialize(IsRetargetSelf);
	stream.Serialize(RetargetSelfProbability);
	stream.Serialize(SplitsTargetingDistance);
	stream.Serialize(SplitsTargetingDistanceCylindrical);
	stream.Serialize(SplitsTargetCellRange);
	stream.Serialize(SplitsAllowRepeatTargets);
	stream.Serialize(SplitsUseWeaponTargeting);
	stream.Serialize(AirburstUseCluster);
	stream.Serialize(IsAirburstRandomClusters);
	stream.Serialize(IsAirburstTargetAsSource);
	stream.Serialize(AirburstTargetAsSourceSkipHeight);
	stream.Serialize(AirburstWeaponApplyFirepowerMult);
	stream.Serialize(AirburstWeaponSourceScatterMin);
	stream.Serialize(AirburstWeaponSourceScatterMax);
	stream.Serialize(Arming);
	stream.Serialize(AnimLow);
	stream.Serialize(AnimHigh);
	stream.Serialize(AnimRate);
	stream.Serialize(AnimLength);
	stream.Serialize(Tumble);
	stream.Serialize(AirburstSpread);
	stream.Serialize(AroundTarget);
	stream.Serialize(BallisticScatterMin);
	stream.Serialize(BallisticScatterMax);
	if (stream.Revision() >= PHOBOS_KEYS_REVISION) {
		stream.Serialize(Trajectory);
		stream.Serialize(Gravity);
		Keys.Serialize(stream);
	}
}


ClassID BulletTypeClass::Class_ID(void) const
{
	return(ClassID_BulletTypeClass);
}


/// <summary>
/// Fetches the bullet type of the name specified, creating it if need be.
/// This routine is used by the rules parser when it meets a bullet name that has not been
/// declared yet, so that bullets may be mentioned in any order.
/// </summary>
/// <param name="name">Pointer to the ASCII name of the bullet type wanted.</param>
/// <returns>Returns with a pointer to the bullet type of that name.</returns>
BulletTypeClass * BulletTypeClass::Find_Or_Make(const char *name)
{
	return(TFind_Or_Make<BulletTypeClass>(name, BulletTypes));
}


/// <summary>
/// Removes any reference this bullet type holds to the object specified.
/// This routine is called when an object is about to leave the game, so that no bullet
/// type is left pointing at it.
/// </summary>
/// <param name="target">Pointer to the object that is going away.</param>
void BulletTypeClass::Detach(AbstractClass const * target, bool all)
{
	if (target == Trailer) {
		Trailer = NULL;
	}
	if (target == AttachedSystem) {
		AttachedSystem = NULL;
	}
	if (target == ImageAnim) {
		ImageAnim = NULL;
		IsImageAnimKnown = false;
	}
	Keys.Detach(target);
}


/// <summary>
/// Fetches the run time type of this object.
/// </summary>
/// <returns>Returns with RTTI_BULLETTYPE.</returns>
RTTIType BulletTypeClass::Fetch_RTTI(void) const
{
	return(RTTI_BULLETTYPE);
}
