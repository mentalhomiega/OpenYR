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

/* $Header: /CounterStrike/IDATA.CPP 3     3/16/97 10:16p Joe_b $ */
/***********************************************************************************************
 ***              C O N F I D E N T I A L  ---  W E S T W O O D  S T U D I O S               ***
 ***********************************************************************************************
 *                                                                                             *
 *                 Project Name : Command & Conquer                                            *
 *                                                                                             *
 *                    File Name : IDATA.CPP                                                    *
 *                                                                                             *
 *                   Programmer : Joe L. Bostic                                                *
 *                                                                                             *
 *                   Start Date : August 15, 1994                                              *
 *                                                                                             *
 *                  Last Update : July 19, 1996 [JLB]                                          *
 *                                                                                             *
 *---------------------------------------------------------------------------------------------*
 * Functions:                                                                                  *
 *   InfantryTypeClass::As_Reference -- Fetches a reference to the infantry type specified.    *
 *   InfantryTypeClass::Create_And_Place -- Creates and places infantry object onto the map.   *
 *   InfantryTypeClass::Create_One_Of -- Creates an infantry object.                           *
 *   InfantryTypeClass::Display -- Displays a generic infantry object.                         *
 *   InfantryTypeClass::From_Name -- Converts an ASCII name into an infantry type number.      *
 *   InfantryTypeClass::Full_Name -- Fetches the full name text number.                        *
 *   InfantryTypeClass::Get_Cameo_Data -- Fetches the small cameo shape for sidebar strip.     *
 *   InfantryTypeClass::InfantryTypeClass -- Constructor for infantry type class objects.      *
 *   InfantryTypeClass::Init_Heap -- Initialize the infantry type class heap.                  *
 *   InfantryTypeClass::Occupy_List -- Returns with default infantry occupation list.          *
 *   InfantryTypeClass::One_Time -- Performs any one time processing for infantry system.      *
 *   InfantryTypeClass::Prep_For_Add -- Prepares the scenario editor for adding of infantry obj*
 *   InfantryTypeClass::Read_INI -- Fetches infantry override values from the INI database.    *
 *   InfantryTypeClass::operator delete -- Frees an infantry type class object.                *
 *   InfantryTypeClass::operator new -- Allocate an infanty type class object.                 *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */

#include "always.h"

#include "infatype.h"

#include "_map.h"
#include "_rules.h"
#include "animtype.h"
#include "weapon.h"
#include "cell.h"
#include "findmake.h"
#include "globals.h"
#include "infantry.h"
#include "mouse.h"
#include "phobosinfantry.h"
#include "rules.h"
#include "savestream.h"
#include "sun.h"
#include "tracker.h"
#include "voc.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

/***********************************************************************************************
 * InfantryTypeClass::InfantryTypeClass -- Constructor for infantry type class objects.        *
 *                                                                                             *
 *    This routine will construct the infantry type objects. It is use to create the static    *
 *    infantry types that are used to give each of the infantry objects their characteristics. *
 *                                                                                             *
 * INPUT:   see below...                                                                       *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/24/1994 JLB : Created.                                                                 *
 *   02/16/1996 JLB : Greatly simplified.                                                      *
 *=============================================================================================*/
InfantryTypeClass::InfantryTypeClass(char const * ininame) :
	BASECLASS(ininame, SPEED_FOOT),
	IsCrawling(true),
	IsCapture(false),
	IsFearless(false),
	IsFraidyCat(false),
	IsCow(ininame != NULL && stricmp(ininame, "COW") == 0),
	IsDesolator(ininame != NULL && stricmp(ininame, "DESO") == 0),
	IsCivilian(false),
	IsBomber(false),
	IsIvan(false),
	IsCyborg(false),
	IsTiberiumProof(false),
	IsEngineer(false),
	IsDisguised(false),
	IsAgent(false),
	IsThief(false),
	IsVehicleThief(false),
	IsCanDrive(false),
	VehicleThiefEnterSound(VOC_NONE),
	VehicleThiefLeaveSound(VOC_NONE),
	IsVehicleThiefBreakMindControl(true),
	IsVehicleThiefOneTime(false),
	VehicleThiefKillPilots(0),
	IsOccupier(false),
	IsAssaulter(false),
	OccupyWeapon(),
	EliteOccupyWeapon(),
	OccupyPip(PIP_PERSON_GREEN),
	IsDeployer(false),
	IsDeployedCrushable(true),
	IsJumpJetTurn(false),
	HarvestRate(0),
	DeploySound(VOC_NONE),
	EnterWaterSound(VOC_NONE),
	LeaveWaterSound(VOC_NONE),
	UndeploySound(VOC_NONE),
	IsDoggie(false),
	IsNotHuman(false),
	IsNoSelfGuardArea(false),
	IsUseOwnName(false),
	DeadBodies(),
	DeathAnims(),
	IsWebImmune(false),
	IsCloakableDeployed(false),
	ConvertScript(NULL),
	HeapID(INFANTRY_NONE),
	Pip(PIP_GREEN),
	DoControls(NULL),
	DoSounds(),
	FireLaunch(false),
	ProneLaunch(false),
	SecondaryLaunch(false),
	SecondaryProneLaunch(false),
	VoiceComment()
{
	// A type whose art names no sequence keeps these empty controls, so saves, the sync
	// check and drawing can read them for every infantry type.
	DoInfoStruct * control = new DoInfoStruct[DO_COUNT];
	for (int i = 0; i < DO_COUNT; i++) {
		control[i].Frame = 0;
		control[i].Count = 0;
		control[i].Jump = 0;
		control[i].Facing = FACING_NONE;
	}
	DoControls = control;

	Create_ID();
	InfantryTypes.Add(this);
	HeapID = (InfantryType)InfantryTypes.ID(this);

	/*
	**	Forced infantry overrides from the default.
	*/
	Rotation = FACING_COUNT;
	IsRadarVisible = false;
	IsCrushable = true;
	IsScanner = true;
	IsRepairable = false;
	IsCrew = false;
	IsOrganic = true;
}


/// <summary>
/// Removes this infantry type from the game.
/// Everything that refers to this infantry type is detached from it, and its animation
/// sequence controls are freed, before it is dropped from the infantry type heap.
/// </summary>
InfantryTypeClass::~InfantryTypeClass(void)
{
	Detach_This_From_All(this);
	InfantryTypes.Delete(this);
	delete[] (DoInfoStruct *)DoControls;
	DoControls = NULL;
}


/***********************************************************************************************
 * InfantryTypeClass::Create_One_Of -- Creates an infantry object.                             *
 *                                                                                             *
 *    This creates an infantry object, but does not attempt to place it on the map. It is      *
 *    typically used by the scenario editor when an object is needed, but the location has     *
 *    not yet been specified for where it should appear on the map.                            *
 *                                                                                             *
 * INPUT:   house -- The owner of the infantry object.                                         *
 *                                                                                             *
 * OUTPUT:  Returns with a pointer to the created infantry object. If an object could not be   *
 *          created, then NULL is returned.                                                    *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/24/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
ObjectClass * InfantryTypeClass::Create_One_Of(HouseClass * house) const
{
	return(new InfantryClass(this, house));
}


/***********************************************************************************************
 * InfantryTypeClass::Create_And_Place -- Creates and places infantry object onto the map.     *
 *                                                                                             *
 *    This routine is used by the scenario editor to create and place an infantry object onto  *
 *    the map at the location specified.                                                       *
 *                                                                                             *
 * INPUT:   cell     -- The cell location to place the infantry object at.                     *
 *                                                                                             *
 *          house    -- The owner of the infantry object.                                      *
 *                                                                                             *
 * OUTPUT:  bool; Was the infantry object successfully created and placed at the location      *
 *                specified?                                                                   *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/24/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
bool InfantryTypeClass::Create_And_Place(Cell const & cell, HouseClass * house) const
{
	InfantryClass * i = new InfantryClass(this, house);
	if (i != NULL) {
		Coord cell_coord = cell;
		Coord coord = Map[cell_coord].Closest_Free_Spot(cell_coord);
		if (coord != COORD_NONE) {
			return(i->Unlimbo(coord, DIR_E));
		} else {
			delete i;
		}
	}
	return(false);
}


/***********************************************************************************************
 * InfantryTypeClass::Occupy_List -- Returns with default infantry occupation list.            *
 *                                                                                             *
 *    This routine will return with a cell offset occupation list for a generic infantry       *
 *    object. This is typically just a single cell since infantry are never bigger than one    *
 *    cell and this routine presumes the infantry is located in the center of the cell.        *
 *                                                                                             *
 * INPUT:   placement   -- Is this for placement legality checking only? The normal condition  *
 *                         is for marking occupation flags.                                    *
 *                                                                                             *
 * OUTPUT:  Returns with a cell offset list for the infantry object as if it were located      *
 *          in the center of a cell.                                                           *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/24/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
Cell const * InfantryTypeClass::Occupy_List(bool) const
{
	static Cell const _list[] = {Cell(0, 0), REFRESH_EOL};

	return(&_list[0]);
}


/***********************************************************************************************
 * InfantryTypeClass::From_Name -- Converts an ASCII name into an infantry type number.        *
 *                                                                                             *
 *    This routine is used to convert the infantry ASCII name as specified into an infantry    *
 *    type number. This is called from the INI reader routine in the process if creating the   *
 *    infantry objects needed for the scenario.                                                *
 *                                                                                             *
 * INPUT:   name  -- The ASCII name to convert into an infantry type number.                   *
 *                                                                                             *
 * OUTPUT:  Returns with the infantry type number that corresponds to the infantry ASCII name  *
 *          specified. If no match could be found, then INFANTRY_NONE is returned.             *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/24/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
InfantryType InfantryTypeClass::From_Name(char const * name)
{
	if (name != NULL && strcmpi(name, "<none>") != 0 && strcmpi(name, "none") != 0) {
		for (int classid = INFANTRY_FIRST; classid < InfantryTypes.Count(); classid++) {
			if (stricmp(InfantryTypes[classid]->Name(), name) == 0) {
				return((InfantryType)classid);
			}
		}
	}
	return(INFANTRY_NONE);
}


char const * SequenceName[DO_COUNT] = {
	"Ready",
	"Guard",
	"Prone",
	"Walk",
	"FireUp",
	"Down",
	"Crawl",
	"Up",
	"FireProne",
	"Idle1",
	"Idle2",
	"Die1",
	"Die2",
	"Die3",
	"Die4",
	"Die5",
	"Hover",
	"Fly",
	"Tumble",
	"FireFly",
	"Struggle",
	"Tread",
	"Swim",
	"WetIdle1",
	"WetIdle2",
	"WetDie1",
	"WetDie2",
	"WetAttack",
	"Deploy",
	"Deployed",
	"DeployedFire",
	"DeployedIdle",
	"Undeploy",
	"Cheer",
	"Paradrop",
	"AirDeathStart",
	"AirDeathFalling",
	"AirDeathFinish",
	"Panic",
	"Shovel",
	"Carry",
	"SecondaryFire",
	"SecondaryProne"
};


char const * InfantryTypeClass::Sequence_Name(DoType sequence)
{
	return(SequenceName[sequence]);
}


DoType InfantryTypeClass::Sequence_From_Name(char const * name)
{
	for (int index = 0; index < DO_COUNT; index++) {
		if (stricmp(SequenceName[index], name) == 0) {
			return(DoType(index));
		}
	}
	return(DO_NOTHING);
}


// Maps a facing name in a sequence entry to its facing. Names match case-sensitively, so a name in
// another case, or one not listed, returns the fallback.
static FacingType Sequence_Facing_Named(char const * name, FacingType fallback)
{
	struct FacingName {
		char const * Name;
		FacingType Facing;
	};
	static FacingName const NAMES[] = {
		{"N", FACING_N},
		{"NE", FACING_NE},
		{"E", FACING_E},
		{"SE", FACING_SE},
		{"S", FACING_S},
		{"SW", FACING_SW},
		{"W", FACING_W},
		{"NW", FACING_NW},
	};
	for (FacingName const & entry : NAMES) {
		if (strcmp(name, entry.Name) == 0) {
			return(entry.Facing);
		}
	}
	return(fallback);
}


/// <summary>
/// Fetches the animation sequence controls for this infantry type from the art database.
/// Every do-type the soldier can perform -- walking, firing, dying, going prone -- gets its
/// starting frame, frame count, per facing jump, and fixed facing from the sequence section
/// named by the artwork. An infantry type with no sequence section keeps whatever controls
/// it already had.
/// </summary>
void InfantryTypeClass::Read_Sequence_INI(void)
{
	char seqname[32];

	if (ArtINI.Get_String(Graphic_Name(), "Sequence", "", seqname, sizeof(seqname)) > 0) {

		DoInfoStruct * control = (DoInfoStruct *)DoControls;

		for (int i = 0; i < DO_COUNT; i++) {
			char dostring[32];
			char facing[10] = {""};

			if (ArtINI.Get_String(seqname, SequenceName[i], "", dostring, sizeof(dostring)) > 0) {
				DoInfoStruct * doinfo = &control[i];

				sscanf(dostring, "%d,%d,%d,%9s", &doinfo->Frame, &doinfo->Count, &doinfo->Jump, facing);
				doinfo->Facing = Sequence_Facing_Named(facing, doinfo->Facing);
			}

			// Each pair is a stage then a sound name; a pair whose sound is unknown is dropped.
			SequenceSoundStruct & sounds = DoSounds[i];
			char soundkey[32];
			char soundlist[32];
			sounds.Count = 0;
			snprintf(soundkey, sizeof(soundkey), "%sSounds", SequenceName[i]);
			if (ArtINI.Get_String(seqname, soundkey, "", soundlist, sizeof(soundlist)) > 0) {
				char * token = strtok(soundlist, " ,\t");
				while (token != NULL) {
					int const frame = atoi(token);
					token = strtok(NULL, " ,\t");
					if (token == NULL) break;
					VocType const voc = VocClass::From_Name(token);
					token = strtok(NULL, " ,\t");
					if (voc != VOC_NONE && sounds.Count < 2) {
						sounds.Frame[sounds.Count] = frame;
						sounds.Sound[sounds.Count] = voc;
						sounds.Count++;
					}
				}
			}
		}
	}
}


/***********************************************************************************************
 * InfantryTypeClass::Read_INI -- Fetches infantry override values from the INI database.      *
 *                                                                                             *
 *    This routine will retrieve the override values for this infantry type class object from  *
 *    the INI database specified.                                                              *
 *                                                                                             *
 * INPUT:   ini   -- Reference to the INI database to retrieve the data from.                  *
 *                                                                                             *
 * OUTPUT:  bool; Was the infantry section for this type found and data retrieved from it?     *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/19/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
bool InfantryTypeClass::Read_INI(CCINIClass const & ini)
{
	IsDamageSparks = false;

	if (BASECLASS::Read_INI(ini)) {
		Pip = ini.Get_PipEnum(Name(), "Pip", Pip);
		OccupyPip = ini.Get_PipEnum(Name(), "OccupyPip", OccupyPip);
		VoiceComment = ini.Get_VocType_List(ini, IniName, "VoiceComment", VoiceComment);
		IsCyborg = ini.Get_Bool(Name(), "Cyborg", IsCyborg);
		// A Cyborg throws sparks unless the type writes DamageSparks (Ares).
		if (IsCyborg && !ini.Is_Present(Name(), "DamageSparks")) IsDamageSparks = true;
		IsFearless = ini.Get_Bool(Name(), "Fearless", IsFearless);
		IsFraidyCat = ini.Get_Bool(Name(), "Fraidycat", IsFraidyCat);
		IsCow = ini.Get_Bool(Name(), "IsCow", IsCow);
		IsDesolator = ini.Get_Bool(Name(), "IsDesolator", IsDesolator);
		IsCapture = ini.Get_Bool(Name(), "Infiltrate", IsCapture);
		IsBomber = ini.Get_Bool(Name(), "C4", IsBomber);
		IsIvan = ini.Get_Bool(Name(), "Ivan", IsIvan);
		IsCivilian = ini.Get_Bool(Name(), "Civilian", IsCivilian);
		IsEngineer = ini.Get_Bool(Name(), "Engineer", IsEngineer);
		IsTiberiumProof = ini.Get_Bool(Name(), "TiberiumProof", IsTiberiumProof);
		IsDisguised = ini.Get_Bool(Name(), "Disguised", IsDisguised);
		IsAgent = ini.Get_Bool(Name(), "Agent", IsAgent);
		IsThief = ini.Get_Bool(Name(), "Thief", IsThief);
		IsVehicleThief = ini.Get_Bool(Name(), "VehicleThief", IsVehicleThief);
		IsCanDrive = ini.Get_Bool(Name(), "CanDrive", IsCanDrive);
		VehicleThiefEnterSound = ini.Get_VocType(Name(), "VehicleThief.EnterSound", VehicleThiefEnterSound);
		VehicleThiefLeaveSound = ini.Get_VocType(Name(), "VehicleThief.LeaveSound", VehicleThiefLeaveSound);
		IsVehicleThiefBreakMindControl = ini.Get_Bool(Name(), "VehicleThief.BreakMindControl", IsVehicleThiefBreakMindControl);
		IsVehicleThiefOneTime = ini.Get_Bool(Name(), "VehicleThief.OneTime", IsVehicleThiefOneTime);
		VehicleThiefKillPilots = ini.Get_Int(Name(), "VehicleThief.KillPilots", VehicleThiefKillPilots);
		IsOccupier = ini.Get_Bool(Name(), "Occupier", IsOccupier);
		IsAssaulter = ini.Get_Bool(Name(), "Assaulter", IsAssaulter);
		IsDeployer = ini.Get_Bool(Name(), "Deployer", IsDeployer);
		IsDeployedCrushable = ini.Get_Bool(Name(), "DeployedCrushable", IsDeployedCrushable);
		IsJumpJetTurn = ini.Get_Bool(Name(), "JumpJetTurn", IsJumpJetTurn);
		HarvestRate = ini.Get_Int(Name(), "HarvestRate", HarvestRate);
		DeploySound = ini.Get_VocType(Name(), "DeploySound", DeploySound);
		UndeploySound = ini.Get_VocType(Name(), "UndeploySound", UndeploySound);
		EnterWaterSound = ini.Get_VocType(Name(), "EnterWaterSound", EnterWaterSound);
		LeaveWaterSound = ini.Get_VocType(Name(), "LeaveWaterSound", LeaveWaterSound);
		OccupyWeapon.Weapon = TGet_Class(ini, Name(), "OccupyWeapon", OccupyWeapon.Weapon);
		EliteOccupyWeapon.Weapon = TGet_Class(ini, Name(), "EliteOccupyWeapon", EliteOccupyWeapon.Weapon);
		IsDoggie = ini.Get_Bool(Name(), "Doggie", IsDoggie);
		IsNotHuman = ini.Get_Bool(Name(), "NotHuman", IsNotHuman);
		IsNoSelfGuardArea = ini.Get_Bool(Name(), "NoSelfGuardArea", IsNoSelfGuardArea);
		IsUseOwnName = ini.Get_Bool(Name(), "UseOwnName", IsUseOwnName);
		DeadBodies = TGet_TypeList<AnimTypeClass>(ini, Name(), "DeadBodies", DeadBodies);
		DeathAnims = TGet_TypeList<AnimTypeClass>(ini, Name(), "DeathAnims", DeathAnims, 0x80);
		if (IsBomber) IsCapture = true;
		if (IsEngineer) IsCapture = true;
		if (IsAgent) IsCapture = true;
		IsWebImmune = ini.Get_Bool(Name(), "IsWebImmune", IsWebImmune);
		IsCloakableDeployed = ini.Get_Bool(Name(), "Cloakable.Deployed", IsCloakableDeployed);
		ConvertScript = TGet_Class(ini, Name(), "Convert.Script", ConvertScript);
		PromoteVeteranType = TGet_Class(ini, Name(), "Promote.VeteranType", static_cast<InfantryTypeClass const *>(PromoteVeteranType));
		PromoteEliteType = TGet_Class(ini, Name(), "Promote.EliteType", static_cast<InfantryTypeClass const *>(PromoteEliteType));
		IsCrawling = ArtINI.Get_Bool(Graphic_Name(), "Crawls", IsCrawling);
		FireLaunch = ArtINI.Get_Int(Graphic_Name(), "FireUp", FireLaunch);
		ProneLaunch = ArtINI.Get_Int(Graphic_Name(), "FireProne", ProneLaunch);
		// The secondary weapon launches on the same frame as the primary unless the art names its own.
		SecondaryLaunch = ArtINI.Get_Int(Graphic_Name(), "SecondaryFire", FireLaunch);
		SecondaryProneLaunch = ArtINI.Get_Int(Graphic_Name(), "SecondaryProne", ProneLaunch);
		Read_Sequence_INI();
		Read_Infantry_Art(*this);
		return(true);
	}
	return(false);
}


/// <summary>
/// Fetches the bounding size of this infantry type, in leptons.
/// This is the volume that collision and targeting logic treats the soldier as filling.
/// </summary>
/// <returns>Returns with the width, height and depth of the infantry, in leptons.</returns>
Point3D InfantryTypeClass::Lepton_Dimensions(void) const
{
	return(Point3D(CELL_LEPTON_W / 3, CELL_LEPTON_H / 3, 200));
}


/// <summary>
/// Fetches the strength restored by one repair step of this infantry type.
/// </summary>
/// <returns>Returns with the number of strength points gained per repair step.</returns>
int InfantryTypeClass::Repair_Step(void) const
{
	return(Rule->IRepairStep);
}


/// <summary>
/// Fetches the credit cost of one repair step for this infantry type.
/// Infantry are healed rather than repaired, so the service is free.
/// </summary>
/// <returns>Returns with the cost, in credits, of a single repair step.</returns>
int InfantryTypeClass::Repair_Cost(void) const
{
	return(0);
}


/// <summary>
/// Adjusts a coordinate to be legal for this infantry type.
/// Infantry cannot occupy a position below the ground, so a coordinate that has sunk beneath
/// the terrain is lifted back up to it.
/// </summary>
/// <param name="coord">The coordinate to adjust.</param>
/// <returns>Returns with the adjusted coordinate.</returns>
Coord const InfantryTypeClass::Coord_Fixup(Coord const & coord) const
{
	Coord fix = coord;
	if (fix.Z < Map.Get_Height_GL(fix)) {
		fix.Z = Map.Get_Height_GL(fix);
	}
	return(fix);
}


/// <summary>
/// Submits this infantry type to the game state checksum.
/// The network sync check uses this routine to prove that every machine in the game is
/// running with identical infantry rules.
/// </summary>
void InfantryTypeClass::Compute_CRC(CRCEngine & crc) const
{
	BASECLASS::Compute_CRC(crc);
	crc(Pip);
	crc(DoControls, sizeof(*DoControls) * DO_COUNT);
	crc(FireLaunch);
	crc(ProneLaunch);
	crc(SecondaryLaunch);
	crc(SecondaryProneLaunch);
	crc(VoiceComment.Count());
	crc(IsFearless);
	crc(IsCrawling);
	crc(IsCapture);
	crc(IsFraidyCat);
	crc(IsTiberiumProof);
	crc(IsCivilian);
	crc(IsBomber);
	crc(IsEngineer);
	crc(IsDisguised);
	crc(IsAgent);
	crc(IsThief);
	crc(IsVehicleThief);
	crc(IsCanDrive);
	crc(IsVehicleThiefBreakMindControl);
	crc(IsVehicleThiefOneTime);
	crc(IsAssaulter);
	crc(UndeployDelay);
	crc(IsDeployedCrushable);
	crc(IsJumpJetTurn);
	crc(DeathAnims.Count());
	crc(ConvertScript != NULL);
}


/// <summary>
/// Re-attaches the artwork this infantry type names.
/// Artwork is never written to a save game, so the shape images the soldier draws with are
/// fetched again once the members have been read.
/// </summary>
void InfantryTypeClass::Post_Load(void)
{
	BASECLASS::Post_Load();

	Fetch_Voxel_Image();
	Fetch_Normal_Image();
}


/// <summary>
/// Lists the members this infantry type carries.
/// </summary>
/// <param name="stream">The stream carrying the members.</param>
void InfantryTypeClass::Serialize(SaveStreamClass & stream)
{
	BASECLASS::Serialize(stream);

	stream.Serialize(HeapID);
	stream.Serialize(Pip);

	// The block the pointer names travels in place of the pointer; a loading type reads it
	// into the block its constructor made.
	stream.Serialize_Bytes((void *)DoControls, sizeof(*DoControls) * DO_COUNT);

	stream.Serialize(FireLaunch);
	stream.Serialize(ProneLaunch);
	stream.Serialize(SecondaryLaunch);
	stream.Serialize(SecondaryProneLaunch);
	stream.Serialize(VoiceComment);
	stream.Serialize(IsCyborg);
	stream.Serialize(IsFearless);
	stream.Serialize(IsCrawling);
	stream.Serialize(IsCapture);
	stream.Serialize(IsFraidyCat);
	stream.Serialize(IsCow);
	stream.Serialize(IsDesolator);
	stream.Serialize(IsTiberiumProof);
	stream.Serialize(IsCivilian);
	stream.Serialize(IsBomber);
	stream.Serialize(IsIvan);
	stream.Serialize(IsEngineer);
	stream.Serialize(IsDisguised);
	stream.Serialize(IsAgent);
	stream.Serialize(IsThief);
	stream.Serialize(IsVehicleThief);
	stream.Serialize(IsCanDrive);
	stream.Serialize(VehicleThiefEnterSound);
	stream.Serialize(VehicleThiefLeaveSound);
	stream.Serialize(IsVehicleThiefBreakMindControl);
	stream.Serialize(IsVehicleThiefOneTime);
	stream.Serialize(VehicleThiefKillPilots);
	stream.Serialize(IsOccupier);
	stream.Serialize(IsAssaulter);
	stream.Serialize(IsDeployer);
	stream.Serialize(IsDeployedCrushable);
	stream.Serialize(IsJumpJetTurn);
	stream.Serialize(HarvestRate);
	stream.Serialize(DeploySound);
	stream.Serialize(EnterWaterSound);
	stream.Serialize(LeaveWaterSound);
	stream.Serialize(UndeploySound);
	stream.Serialize(OccupyWeapon);
	stream.Serialize(EliteOccupyWeapon);
	stream.Serialize(OccupyPip);
	stream.Serialize(IsDoggie);
	stream.Serialize(IsNotHuman);
	stream.Serialize(IsNoSelfGuardArea);
	stream.Serialize(IsUseOwnName);
	stream.Serialize(DeadBodies);
	stream.Serialize(DeathAnims);
	stream.Serialize(IsWebImmune);
	stream.Serialize(IsCloakableDeployed);
	stream.Serialize(ConvertScript);
	stream.Serialize_Bytes((void *)DoSounds, sizeof(DoSounds));
}


ClassID InfantryTypeClass::Class_ID(void) const
{
	return(ClassID_InfantryTypeClass);
}


/// <summary>
/// Fetches the infantry type of the name specified, creating it if need be.
/// This routine is used while processing the rules and scenario INI databases, where an
/// infantry type can be mentioned before it has been declared.
/// </summary>
/// <param name="name">The internal INI name of the infantry type wanted.</param>
/// <returns>Returns with a pointer to the matching infantry type.</returns>
InfantryTypeClass * InfantryTypeClass::Find_Or_Make(char const * name)
{
	return(TFind_Or_Make<InfantryTypeClass>(name, InfantryTypes));
}


/// <summary>
/// Fetches the RTTI type of this object.
/// </summary>
/// <returns>Returns with RTTI_INFANTRYTYPE.</returns>
RTTIType InfantryTypeClass::Fetch_RTTI(void) const
{
	return(RTTI_INFANTRYTYPE);
}


/// <summary>
/// Fetches the heap index of this infantry type.
/// </summary>
/// <returns>Returns with the position of this type within the infantry type heap.</returns>
int InfantryTypeClass::Fetch_Heap_ID(void) const
{
	return(HeapID);
}
