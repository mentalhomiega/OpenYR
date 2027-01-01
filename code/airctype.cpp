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

/* $Header: /CounterStrike/AADATA.CPP 1     3/03/97 10:24a Joe_bostic $ */
/***********************************************************************************************
 ***              C O N F I D E N T I A L  ---  W E S T W O O D  S T U D I O S               ***
 ***********************************************************************************************
 *                                                                                             *
 *                 Project Name : Command & Conquer                                            *
 *                                                                                             *
 *                    File Name : AADATA.CPP                                                   *
 *                                                                                             *
 *                   Programmer : Joe L. Bostic                                                *
 *                                                                                             *
 *                   Start Date : July 22, 1994                                                *
 *                                                                                             *
 *                  Last Update : July 9, 1996 [JLB]                                           *
 *                                                                                             *
 *---------------------------------------------------------------------------------------------*
 * Functions:                                                                                  *
 *   AircraftTypeClass::AircraftTypeClass -- Constructor for aircraft objects.                 *
 *   AircraftTypeClass::As_Reference -- Given an aircraft type, find the matching type object. *
 *   AircraftTypeClass::Create_And_Place -- Creates and places aircraft using normal game syste*
 *   AircraftTypeClass::Create_One_Of -- Creates an aircraft object of the appropriate type.   *
 *   AircraftTypeClass::Dimensions -- Fetches the graphic dimensions of the aircraft type.     *
 *   AircraftTypeClass::Display -- Displays a generic version of the aircraft type.            *
 *   AircraftTypeClass::From_Name -- Converts an ASCII name into an aircraft type number.      *
 *   AircraftTypeClass::Init_Heap -- Initialize the aircraft type class heap.                  *
 *   AircraftTypeClass::Max_Pips -- Fetches the maximum number of pips allowed.                *
 *   AircraftTypeClass::Occupy_List -- Returns with occupation list for landed aircraft.       *
 *   AircraftTypeClass::One_Time -- Performs one time initialization of the aircraft type class*
 *   AircraftTypeClass::Overlap_List -- Determines the overlap list for a landed aircraft.     *
 *   AircraftTypeClass::Prep_For_Add -- Prepares the scenario editor for adding an aircraft obj*
 *   AircraftTypeClass::operator delete -- Returns aircraft type to special memory pool.       *
 *   AircraftTypeClass::operator new -- Allocates an aircraft type object from special pool.   *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */

#include "always.h"

#include "airctype.h"

#include "_mixfile.h"
#include "_rules.h"
#include "aircraft.h"
#include "animtype.h"
#include "findmake.h"
#include "phobosrules.h"
#include "globals.h"
#include "incdec.h"
#include "mixfile.h"
#include "rules.h"
#include "savestream.h"
#include "sun.h"
#include "tracker.h"
#include "warhead.h"
#include "weapon.h"


void const * AircraftTypeClass::LRotorData = NULL;
void const * AircraftTypeClass::RRotorData = NULL;


/***********************************************************************************************
 * AircraftTypeClass::AircraftTypeClass -- Constructor for aircraft objects.                   *
 *                                                                                             *
 *    This is the constructor for the aircraft object.                                         *
 *                                                                                             *
 * INPUT:   see below...                                                                       *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/26/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
AircraftTypeClass::AircraftTypeClass(char const * ininame) :
	BASECLASS(ininame, SPEED_WINGED),
	IsMissileCustom(false),
	MissileWarhead(NULL),
	MissileEliteWarhead(NULL),
	MissileWeapon(NULL),
	MissileEliteWeapon(NULL),
	MissileTrailerSeparation(3),
	IsLandable(false),
	SmokeAnim(NULL),
	IsSmokeAnimSet(false),
	SmokeChanceRed(10),
	SmokeChanceDead(80),
	ReloadRate(-1.0),
	IsFighter(false),
	IsAirportBound(false),
	ExtendedMissions(-1),
	ExtendedMissionsSmoothMoving(-1),
	ExtendedMissionsEarlyDescend(-1),
	ExtendedMissionsRearApproach(-1),
	UnlandDamage(-1),
	IsUnlandDamageSet(false),
	IsFlyBy(false),
	IsFlyBack(false),
	IsCrashSpin(true),
	Trailer(NULL),
	SpawnDelay(3),
	IsRotorEquipped(false),
	IsRotorCustom(false),
	IsCarryall(false),
	CarryallSizeLimit(-1),
	HeapID(AIRCRAFT_NONE)
{
	Create_ID();

	AircraftTypes.Add(this);
	HeapID = AircraftType(AircraftTypes.ID(this));

	IsMoveToShroud = false;
	IsConsideredAircraft = true;
	Rotation = 32;
	IsCrashable = true;
	IsConsideredAircraft = true;
}


/// <summary>
/// An aircraft takes an attack-move order only with ExtendedAircraftMissions (Phobos), whatever weapons it carries and its
/// PreventAttackMove.
/// </summary>
bool AircraftTypeClass::Can_Attack_Move(void) const
{
	return(Extended_Missions());
}


/// <summary>
/// Destroys the aircraft type.
/// Any object still pointing at this type is told to forget it, and the type is removed
/// from the aircraft type heap so that nothing can find it again.
/// </summary>
AircraftTypeClass::~AircraftTypeClass(void)
{
	Detach_This_From_All(this, true);
	AircraftTypes.Delete(this);
}


/***********************************************************************************************
 * AircraftTypeClass::From_Name -- Converts an ASCII name into an aircraft type number.        *
 *                                                                                             *
 *    This routine is used to convert an ASCII representation of an aircraft into the          *
 *    matching aircraft type number. This is used by the scenario INI reader code.             *
 *                                                                                             *
 * INPUT:   name  -- Pointer to ASCII name to translate.                                       *
 *                                                                                             *
 * OUTPUT:  Returns the aircraft type number that matches the ASCII name provided. If no       *
 *          match could be found, then AIRCRAFT_NONE is returned.                              *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/26/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
AircraftType AircraftTypeClass::From_Name(char const * name)
{
	if (name != NULL) {
		for (AircraftType classid = AIRCRAFT_FIRST; classid < AircraftTypes.Count(); classid++) {
			if (stricmp(AircraftTypes[classid]->Name(), name) == 0) {
				return(classid);
			}
		}
	}
	return(AIRCRAFT_NONE);
}


/***********************************************************************************************
 * AircraftTypeClass::One_Time -- Performs one time initialization of the aircraft type class. *
 *                                                                                             *
 *    This routine is used to perform the onetime initialization of the aircraft type. This    *
 *    includes primarily the shape and other graphic data loading.                             *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   This goes to disk and also must only be called ONCE.                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/26/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
void AircraftTypeClass::One_Time(void)
{
	LRotorData = MFCD::Retrieve("LROTOR.SHP");
	RRotorData = MFCD::Retrieve("RROTOR.SHP");
}


/***********************************************************************************************
 * AircraftTypeClass::Create_One_Of -- Creates an aircraft object of the appropriate type.     *
 *                                                                                             *
 *    This routine is used to create an aircraft object that matches the aircraft type. It     *
 *    serves as a shortcut to creating an object using the "new" operator and "if" checks.     *
 *                                                                                             *
 * INPUT:   house -- The house owner of the aircraft that is to be created.                    *
 *                                                                                             *
 * OUTPUT:  Returns with a pointer to the aircraft created. If the aircraft could not be       *
 *          created, then a NULL is returned.                                                  *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/26/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
ObjectClass * AircraftTypeClass::Create_One_Of(HouseClass * house) const
{
	return(new AircraftClass(this, house));
}


/***********************************************************************************************
 * AircraftTypeClass::Occupy_List -- Returns with occupation list for landed aircraft.         *
 *                                                                                             *
 *    This determines the occupation list for the aircraft (if it was landed).                 *
 *                                                                                             *
 * INPUT:   placement   -- Is this for placement legality checking only? The normal condition  *
 *                         is for marking occupation flags.                                    *
 *                                                                                             *
 * OUTPUT:  Returns with a pointer to a cell offset occupation list for the aircraft.          *
 *                                                                                             *
 * WARNINGS:   This occupation list is only valid if the aircraft is landed.                   *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/26/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
Cell const * AircraftTypeClass::Occupy_List(bool) const
{
	static Cell const _list[] = {Cell(0,0), REFRESH_EOL};
	return(_list);
}


/***********************************************************************************************
 * AircraftTypeClass::Create_And_Place -- Creates and places aircraft using normal game system *
 *                                                                                             *
 *    This routine is used to create and place an aircraft through the normal game system.     *
 *    Since creation of aircraft in this fashion is prohibited, this routine does nothing.     *
 *                                                                                             *
 * INPUT:   na                                                                                 *
 *                                                                                             *
 * OUTPUT:  Always returns a failure code (false).                                             *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   08/07/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
bool AircraftTypeClass::Create_And_Place(Cell const &, HouseClass *) const
{
	return(false);
}


/***********************************************************************************************
 * AircraftTypeClass::Dimensions -- Fetches the graphic dimensions of the aircraft type.       *
 *                                                                                             *
 *    This routine will fetch the pixel dimensions of this aircraft type. These dimensions     *
 *    are used to control map refresh and select box rendering.                                *
 *                                                                                             *
 * INPUT:   width    -- Reference to variable that will be filled in with aircraft width.      *
 *                                                                                             *
 *          height   -- Reference to variable that will be filled in with aircraft height.     *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   08/07/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
Point3D AircraftTypeClass::Lepton_Dimensions(void) const
{
	return(Point3D(CELL_LEPTON_W, CELL_LEPTON_H, 200));
}


/***********************************************************************************************
 * AircraftTypeClass::Read_INI -- Fetches aircraft override values from the INI database.      *
 *                                                                                             *
 *    This routine will retrieve the override values for this aircraft type class object from  *
 *    the INI database specified.                                                              *
 *                                                                                             *
 * INPUT:   ini   -- Reference to the INI database to retrieve the data from.                  *
 *                                                                                             *
 * OUTPUT:  bool; Was the aircraft section for this type found and data retrieved from it?     *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/19/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
bool AircraftTypeClass::Read_INI(CCINIClass const & ini)
{
	if (BASECLASS::Read_INI(ini)) {

		IsLandable = ini.Get_Bool(Name(), "Landable", IsLandable);
		PromoteVeteranType = TGet_Class(ini, Name(), "Promote.VeteranType", static_cast<AircraftTypeClass const *>(PromoteVeteranType));
		PromoteEliteType = TGet_Class(ini, Name(), "Promote.EliteType", static_cast<AircraftTypeClass const *>(PromoteEliteType));
		if (ini.Is_Present(Name(), "Unsellable")) {
			UnsellableAtDock = ini.Get_Bool(Name(), "Unsellable", false) ? 1 : 0;
		}
		if (ini.Is_Present(Name(), "Smoke.Anim")) {
			SmokeAnim = TGet_Class(ini, Name(), "Smoke.Anim", SmokeAnim);
			IsSmokeAnimSet = true;
		}
		SmokeChanceRed = ini.Get_Int(Name(), "Smoke.ChanceRed", SmokeChanceRed);
		SmokeChanceDead = ini.Get_Int(Name(), "Smoke.ChanceDead", SmokeChanceDead);
		ReloadRate = ini.Get_Float(Name(), "ReloadRate", ReloadRate);
		IsFighter = ini.Get_Bool(Name(), "Fighter", IsFighter);
		IsAirportBound = ini.Get_Bool(Name(), "AirportBound", IsAirportBound);
		if (ini.Is_Present(Name(), "ExtendedAircraftMissions")) {
			ExtendedMissions = ini.Get_Bool(Name(), "ExtendedAircraftMissions", false) ? 1 : 0;
		}
		if (ini.Is_Present(Name(), "ExtendedAircraftMissions.SmoothMoving")) {
			ExtendedMissionsSmoothMoving = ini.Get_Bool(Name(), "ExtendedAircraftMissions.SmoothMoving", false) ? 1 : 0;
		}
		if (ini.Is_Present(Name(), "ExtendedAircraftMissions.EarlyDescend")) {
			ExtendedMissionsEarlyDescend = ini.Get_Bool(Name(), "ExtendedAircraftMissions.EarlyDescend", false) ? 1 : 0;
		}
		if (ini.Is_Present(Name(), "ExtendedAircraftMissions.RearApproach")) {
			ExtendedMissionsRearApproach = ini.Get_Bool(Name(), "ExtendedAircraftMissions.RearApproach", false) ? 1 : 0;
		}
		if (ini.Is_Present(Name(), "ExtendedAircraftMissions.UnlandDamage")) {
			UnlandDamage = ini.Get_Int(Name(), "ExtendedAircraftMissions.UnlandDamage", -1);
			IsUnlandDamageSet = true;
		}
		IsFlyBy = ini.Get_Bool(Name(), "FlyBy", IsFlyBy);
		IsFlyBack = ini.Get_Bool(Name(), "FlyBack", IsFlyBack);
		IsCrashSpin = ini.Get_Bool(Name(), "CrashSpin", IsCrashSpin);
		IsCarryall = ini.Get_Bool(Name(), "Carryall", IsCarryall);
		CarryallSizeLimit = ini.Get_Int(Name(), "Carryall.SizeLimit", CarryallSizeLimit);
		IsRotorEquipped = ArtINI.Get_Bool(Graphic_Name(), "Rotors", IsRotorEquipped);
		IsRotorCustom = ArtINI.Get_Bool(Graphic_Name(), "CustomRotor", IsRotorCustom);
		Trailer = TGet_Class(ArtINI, Graphic_Name(), "Trailer", Trailer);
		SpawnDelay = ArtINI.Get_Int(Graphic_Name(), "SpawnDelay", SpawnDelay);

		IsMissileCustom = ini.Get_Bool(Name(), "Missile.Custom", IsMissileCustom);
		MissileFlight.Read(ini, Name(), "Missile.");
		MissileWarhead = TGet_Class(ini, Name(), "Missile.Warhead", MissileWarhead);
		MissileEliteWarhead = TGet_Class(ini, Name(), "Missile.EliteWarhead", MissileEliteWarhead);
		MissileWeapon = TGet_Class(ini, Name(), "Missile.Weapon", MissileWeapon);
		MissileEliteWeapon = TGet_Class(ini, Name(), "Missile.EliteWeapon", MissileEliteWeapon);
		if (ini.Is_Present(Name(), "Missile.TakeOffAnim")) {
			MissileTakeOffAnim = ini.Get_String(Name(), "Missile.TakeOffAnim");
		}
		if (ini.Is_Present(Name(), "Missile.TrailerAnim")) {
			MissileTrailerAnim = ini.Get_String(Name(), "Missile.TrailerAnim");
		}
		MissileTrailerSeparation = ini.Get_Int(Name(), "Missile.TrailerSeparation", MissileTrailerSeparation);
		IsMissileCruise = ini.Get_Bool(Name(), "Missile.Cruise", IsMissileCruise);
		MissileTakeOffSeparation = ini.Get_Int(Name(), "Missile.TakeOffSeparation", MissileTakeOffSeparation);
		return(true);
	}
	return(false);
}


/// <summary>
/// Adds the aircraft type to a running checksum.
/// This routine is used by the network code to prove that every machine in a multiplayer
/// game agrees about the rules. Anything that differs between machines must be folded in
/// here or a desynchronization will go unnoticed.
/// </summary>
/// <param name="crc">The checksum engine to submit the type's data to.</param>
void AircraftTypeClass::Compute_CRC(CRCEngine & crc) const
{
	BASECLASS::Compute_CRC(crc);

	crc(IsRotorEquipped);
	crc(IsRotorCustom);
	crc(IsLandable);
	crc(IsFighter);
	crc(IsAirportBound);
	crc(IsFlyBy);
	crc(IsFlyBack);
	crc(SpawnDelay);
	crc(HeapID);
	crc(ReloadRate >= 0.0);
	crc(IsMissileCustom);
	if (IsMissileCustom) {
		crc(MissileFlight.PauseFrames);
		crc(MissileFlight.TiltFrames);
		crc(MissileFlight.Altitude);
		crc(MissileFlight.Damage);
		crc(MissileFlight.EliteDamage);
		crc(MissileTrailerSeparation);
	}
	if (IsMissileCruise) {
		crc(IsMissileCruise);
	}
}


/// <summary>
/// Re-attaches the artwork this aircraft type names.
/// Artwork is never written to a save game, so the voxel and shape images the aircraft
/// draws with are fetched again once the members have been read.
/// </summary>
void AircraftTypeClass::Post_Load(void)
{
	BASECLASS::Post_Load();

	Fetch_Voxel_Image();
	Fetch_Normal_Image();
}


/// <summary>
/// Lists the members this aircraft type carries.
/// </summary>
/// <param name="stream">The stream carrying the members.</param>
void AircraftTypeClass::Serialize(SaveStreamClass & stream)
{
	BASECLASS::Serialize(stream);

	stream.Serialize(HeapID);
	stream.Serialize(IsCarryall);
	stream.Serialize(CarryallSizeLimit);
	stream.Serialize(IsRotorEquipped);
	stream.Serialize(IsRotorCustom);
	stream.Serialize(IsLandable);
	stream.Serialize(SmokeAnim);
	stream.Serialize(IsSmokeAnimSet);
	stream.Serialize(SmokeChanceRed);
	stream.Serialize(SmokeChanceDead);
	stream.Serialize(ReloadRate);
	stream.Serialize(IsFighter);
	stream.Serialize(IsAirportBound);
	stream.Serialize(ExtendedMissions);
	stream.Serialize(ExtendedMissionsSmoothMoving);
	stream.Serialize(ExtendedMissionsEarlyDescend);
	stream.Serialize(ExtendedMissionsRearApproach);
	stream.Serialize(UnlandDamage);
	stream.Serialize(IsUnlandDamageSet);
	stream.Serialize(IsFlyBy);
	stream.Serialize(IsFlyBack);
	stream.Serialize(IsCrashSpin);
	stream.Serialize(Trailer);
	stream.Serialize(SpawnDelay);
	stream.Serialize(IsMissileCustom);
	MissileFlight.Serialize(stream);
	stream.Serialize(MissileWarhead);
	stream.Serialize(MissileEliteWarhead);
	stream.Serialize(MissileWeapon);
	stream.Serialize(MissileEliteWeapon);
	stream.Serialize(MissileTakeOffAnim);
	stream.Serialize(MissileTrailerAnim);
	stream.Serialize(MissileTrailerSeparation);
	if (stream.Revision() >= PHOBOS_KEYS_REVISION) {
		stream.Serialize(IsMissileCruise);
		stream.Serialize(MissileTakeOffSeparation);
	}
}


ClassID AircraftTypeClass::Class_ID(void) const
{
	return(ClassID_AircraftTypeClass);
}


/// <summary>
/// Fetches the aircraft type of the name specified, creating it if need be.
/// This routine is used while parsing the rules and the scenario so that a type may be
/// referred to before its own section has been read. A type made this way is added to the
/// aircraft type heap and filled in later.
/// </summary>
/// <param name="name">The INI name of the aircraft type to look for.</param>
/// <returns>Returns with a pointer to the aircraft type, or NULL for "none".</returns>
AircraftTypeClass * AircraftTypeClass::Find_Or_Make(char const * name)
{
	return(TFind_Or_Make<AircraftTypeClass>(name, AircraftTypes));
}


// ExtendedAircraftMissions on this type, or the [General] value when the type does not set it.
bool AircraftTypeClass::Extended_Missions(void) const
{
	return(PhobosRules::Set_Or(ExtendedMissions, Rule->IsExtendedAircraftMissions));
}

bool AircraftTypeClass::Extended_Smooth_Moving(void) const
{
	return(PhobosRules::Set_Or(ExtendedMissionsSmoothMoving, Extended_Missions()));
}

bool AircraftTypeClass::Extended_Early_Descend(void) const
{
	return(PhobosRules::Set_Or(ExtendedMissionsEarlyDescend, Extended_Missions()));
}

bool AircraftTypeClass::Extended_Rear_Approach(void) const
{
	return(PhobosRules::Set_Or(ExtendedMissionsRearApproach, Extended_Missions()));
}

bool AircraftTypeClass::Extended_Fast_Scramble(void) const
{
	return(Unit.Plane.IsFastScramble.value_or(Extended_Missions()));
}

// The damage an aircraft with nowhere to land takes every four frames; a negative value crashes it at once.
int AircraftTypeClass::Unland_Damage(void) const
{
	return(IsUnlandDamageSet ? UnlandDamage : Rule->ExtendedAircraftMissionsUnlandDamage);
}
