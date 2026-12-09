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

/* $Header: /CounterStrike/BDATA.CPP 2     3/03/97 10:37p Joe_bostic $ */
/***********************************************************************************************
 ***              C O N F I D E N T I A L  ---  W E S T W O O D  S T U D I O S               ***
 ***********************************************************************************************
 *                                                                                             *
 *                 Project Name : Command & Conquer                                            *
 *                                                                                             *
 *                    File Name : BDATA.CPP                                                    *
 *                                                                                             *
 *                   Programmer : Joe L. Bostic                                                *
 *                                                                                             *
 *                   Start Date : September 10, 1993                                           *
 *                                                                                             *
 *                  Last Update : October 2, 1996 [JLB]                                        *
 *                                                                                             *
 *---------------------------------------------------------------------------------------------*
 * Functions:                                                                                  *
 *   BuildingTypeClass::As_Reference -- Fetches reference to the building type specified.      *
 *   BuildingTypeClass::Bib_And_Offset -- Determines the bib and appropriate cell offset.      *
 *   BuildingTypeClass::BuildingTypeClass -- This is the constructor for the building types.   *
 *   BuildingTypeClass::Coord_Fixup -- Adjusts coordinate to be legal for assignment.          *
 *   BuildingTypeClass::Cost_Of -- Fetches the cost of this building.                          *
 *   BuildingTypeClass::Create_And_Place -- Creates and places a building object onto the map. *
 *   BuildingTypeClass::Create_One_Of -- Creates a building of this type.                      *
 *   BuildingTypeClass::Dimensions -- Fetches the pixel dimensions of the building.            *
 *   BuildingTypeClass::Display -- Renders a generic view of building.                         *
 *   BuildingTypeClass::Flush_For_Placement -- Tries to clear placement area for this building *
 *   BuildingTypeClass::Full_Name -- Fetches the name to give this building.                   *
 *   BuildingTypeClass::Height -- Determines the height of the building in icons.              *
 *   BuildingTypeClass::Init -- Performs theater specific initialization.                      *
 *   BuildingTypeClass::Init_Anim -- Initialize an animation control for a building.           *
 *   BuildingTypeClass::Init_Heap -- Initialize the heap as necessary for the building type obj*
 *   BuildingTypeClass::Max_Pips -- Determines the maximum pips to display.                    *
 *   BuildingTypeClass::Occupy_List -- Fetches the occupy list for the building.               *
 *   BuildingTypeClass::One_Time -- Performs special one time action for buildings.            *
 *   BuildingTypeClass::Overlap_List -- Fetches the overlap list for the building.             *
 *   BuildingTypeClass::Prep_For_Add -- Prepares scenario editor for adding an object.         *
 *   BuildingTypeClass::Raw_Cost -- Fetches the raw (base) cost of this building type.         *
 *   BuildingTypeClass::Read_INI -- Fetch building type data from the INI database.            *
 *   BuildingTypeClass::Width -- Determines width of building in icons.                        *
 *   BuildingTypeClass::operator delete -- Deletes a building type object from the special heap*
 *   BuildingTypeClass::operator new -- Allocates a building type object from the special heap.*
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */

#include "always.h"

#include "builtype.h"
#include "foundation.h"
#include "vox.h"

#include "_map.h"
#include "_mixfile.h"
#include "_rules.h"
#include "_theater.h"
#include "airctype.h"
#include "animtype.h"
#include "bsurface.h"
#include "building.h"
#include "bullettype.h"
#include "ccfile.h"
#include "cell.h"
#include "data.h"
#include "findmake.h"
#include "foot.h"
#include "globals.h"
#include "house.h"
#include "incdec.h"
#include "infatype.h"
#include "isotype.h"
#include "mixfile.h"
#include "objectkeyrules.h"
#include "overtype.h"
#include "rules.h"
#include "savestream.h"
#include "scenario.h"
#include "shapeset.h"
#include "sun.h"
#include "swizzle.h"
#include "tracker.h"
#include "truecolour.h"
#include "suprtype.h"
#include "swrules.h"
#include "unittype.h"
#include "warhead.h"
#include "weapon.h"

#include <algorithm>
#include <cstdio>

void const * BuildingTypeClass::BuildingZShape;
void const * BuildingTypeClass::PowerOffShapes;
void const * BuildingTypeClass::WrenchShapes;

BSurface * CloakingSurface;

/// <summary>
/// Releases shape data that this type loaded through the file layer.
/// </summary>
static void Free_Demand_Loaded_Shape(void const *& data)
{
	TrueColour_Forget_Range(data, 1);
	delete [] (char *)data;
	data = NULL;
}

Cell const BuildingTypeClass::OccupyLists[BSIZE_COUNT][24] = {
	/* BSIZE_11,	*/ { Cell(0,0),REFRESH_EOL },
	/* BSIZE_21,	*/ { Cell(0,0),Cell(1,0),REFRESH_EOL },
	/* BSIZE_12,	*/ { Cell(0,0),Cell(0,1),REFRESH_EOL },
	/* BSIZE_22,	*/ { Cell(0,0),Cell(1,0),Cell(0,1),Cell(1,1),REFRESH_EOL },
	/* BSIZE_23,	*/ { Cell(0,0),Cell(1,0),Cell(0,1),Cell(1,1),Cell(0,2),Cell(1,2),REFRESH_EOL },
	/* BSIZE_32,	*/ { Cell(0,0),Cell(1,0),Cell(2,0),Cell(0,1),Cell(1,1),Cell(2,1),REFRESH_EOL },
	/* BSIZE_33,	*/ { Cell(0,0),Cell(1,0),Cell(2,0),Cell(0,1),Cell(1,1),Cell(2,1),Cell(0,2),Cell(1,2),Cell(2,2),REFRESH_EOL },
	/* BSIZE_35,	*/ { Cell(0,0),Cell(1,0),Cell(2,0),Cell(0,1),Cell(1,1),Cell(2,1),Cell(0,2),Cell(1,2),Cell(2,2),Cell(0,3),Cell(1,3),Cell(2,3),Cell(0,4),Cell(1,4),Cell(2,4),REFRESH_EOL },
	/* BSIZE_42,	*/ { Cell(0,0),Cell(1,0),Cell(2,0),Cell(3,0),Cell(0,1),Cell(1,1),Cell(2,1),Cell(3,1),REFRESH_EOL },
	/* BSIZE_33_REF	*/ { Cell(0,0),Cell(1,0),Cell(2,0),Cell(0,1),Cell(1,1),Cell(0,2),Cell(1,2),Cell(2,2),REFRESH_EOL },
	/* BSIZE_13,	*/ { Cell(0,0),Cell(0,1),Cell(0,2),REFRESH_EOL },
	/* BSIZE_31,	*/ { Cell(0,0),Cell(1,0),Cell(2,0),REFRESH_EOL },
	/* BSIZE_43,	*/ { Cell(0,0),Cell(1,0),Cell(2,0),Cell(3,0),Cell(0,1),Cell(1,1),Cell(2,1),Cell(3,1),Cell(0,2),Cell(1,2),Cell(2,2),Cell(3,2),REFRESH_EOL },
	/* BSIZE_14,	*/ { Cell(0,0),Cell(0,1),Cell(0,2),Cell(0,3),REFRESH_EOL },
	/* BSIZE_15,	*/ { Cell(0,0),Cell(0,1),Cell(0,2),Cell(0,3),Cell(0,4),REFRESH_EOL },
	/* BSIZE_26,	*/ { Cell(0,0),Cell(1,0),Cell(0,1),Cell(1,1),Cell(0,2),Cell(1,2),Cell(0,3),Cell(1,3),Cell(0,4),Cell(1,4),Cell(0,5),Cell(1,5),REFRESH_EOL },
	/* BSIZE_25,	*/ { Cell(0,0),Cell(1,0),Cell(0,1),Cell(1,1),Cell(0,2),Cell(1,2),Cell(0,3),Cell(1,3),Cell(0,4),Cell(1,4),REFRESH_EOL },
	/* BSIZE_53,	*/ { Cell(0,0),Cell(1,0),Cell(2,0),Cell(3,0),Cell(4,0),Cell(0,1),Cell(1,1),Cell(2,1),Cell(3,1),Cell(4,1),Cell(0,2),Cell(1,2),Cell(2,2),Cell(3,2),Cell(4,2),REFRESH_EOL },
	/* BSIZE_44,	*/ { Cell(0,0),Cell(1,0),Cell(2,0),Cell(3,0),Cell(0,1),Cell(1,1),Cell(2,1),Cell(3,1),Cell(0,2),Cell(1,2),Cell(2,2),Cell(3,2),Cell(0,3),Cell(1,3),Cell(2,3),Cell(3,3),REFRESH_EOL },
	/* BSIZE_34,	*/ { Cell(0,0),Cell(1,0),Cell(2,0),Cell(0,1),Cell(1,1),Cell(2,1),Cell(0,2),Cell(1,2),Cell(2,2),Cell(0,3),Cell(1,3),Cell(2,3),REFRESH_EOL },
	/* BSIZE_64,	*/ { Cell(0,0),Cell(1,0),Cell(2,0),Cell(3,0),Cell(4,0),Cell(5,0),Cell(0,1),Cell(1,1),Cell(2,1),Cell(3,1),Cell(4,1),Cell(5,1),Cell(0,2),Cell(1,2),Cell(2,2),Cell(3,2),Cell(4,2),Cell(5,2),Cell(1,3),Cell(2,3),Cell(3,3),REFRESH_EOL },
	/* BSIZE_00,	*/ { REFRESH_EOL }
};


Cell const BuildingTypeClass::ExitLists[BSIZE_COUNT][30] = {
	/* BSIZE_11,	*/	{ Cell(0,1),Cell(-1,1),Cell(1,1),Cell(-1,0),Cell(1,0),Cell(0,-1),Cell(-1,-1),Cell(1,-1),REFRESH_EOL },
	/* BSIZE_21,	*/	{ Cell(0,1),Cell(1,1),Cell(-1,1),Cell(2,1),Cell(-1,0),Cell(2,0),Cell(0,-1),Cell(1,-1),Cell(-1,-1),Cell(2,-1),REFRESH_EOL },
	/* BSIZE_12,	*/	{ Cell(0,2),Cell(1,2),Cell(-1,2),Cell(-1,1),Cell(1,1),Cell(-1,0),Cell(1,0),Cell(0,-1),Cell(-1,-1),Cell(1,-1),REFRESH_EOL },
	/* BSIZE_22,	*/	{ Cell(0,2),Cell(1,2),Cell(-1,2),Cell(2,2),Cell(-1,1),Cell(2,1),Cell(-1,0),Cell(2,0),Cell(0,-1),Cell(1,-1),Cell(-1,-1),Cell(2,-1),REFRESH_EOL },
	/* BSIZE_23,	*/	{ Cell(0,3),Cell(1,3),Cell(-1,3),Cell(2,3),Cell(-1,2),Cell(2,2),Cell(-1,1),Cell(2,1),Cell(-1,0),Cell(2,0),Cell(0,-1),Cell(1,-1),Cell(-1,-1),Cell(2,-1),REFRESH_EOL },
	/* BSIZE_32,	*/	{ Cell(0,2),Cell(1,2),Cell(2,2),Cell(-1,2),Cell(3,2),Cell(-1,1),Cell(3,1),Cell(-1,0),Cell(3,0),Cell(0,-1),Cell(1,-1),Cell(2,-1),Cell(-1,-1),Cell(3,-1),REFRESH_EOL },
	/* BSIZE_33,	*/	{ Cell(0,3),Cell(1,3),Cell(2,3),Cell(-1,3),Cell(3,3),Cell(-1,2),Cell(3,2),Cell(-1,1),Cell(3,1),Cell(-1,0),Cell(3,0),Cell(0,-1),Cell(1,-1),Cell(2,-1),Cell(-1,-1),Cell(3,-1),REFRESH_EOL },
	/* BSIZE_35,	*/	{ Cell(-1,-1),Cell(0,-1),Cell(1,-1),Cell(2,-1),Cell(3,-1),Cell(-1,0),Cell(3,0),Cell(-1,1),Cell(3,1),Cell(-1,2),Cell(3,2),Cell(-1,3),Cell(3,3),Cell(-1,4),Cell(3,4),Cell(-1,5),Cell(0,5),Cell(1,5),Cell(2,5),Cell(3,5),REFRESH_EOL },
	/* BSIZE_42,	*/	{ Cell(0,2),Cell(1,2),Cell(2,2),Cell(3,2),Cell(-1,2),Cell(4,2),Cell(-1,1),Cell(4,1),Cell(-1,0),Cell(4,0),Cell(0,-1),Cell(1,-1),Cell(2,-1),Cell(3,-1),Cell(-1,-1),Cell(4,-1),REFRESH_EOL },
	/* BSIZE_33_REF	*/	{ Cell(0,0),REFRESH_EOL },
	/* BSIZE_13,	*/	{ Cell(-1,-1),Cell(0,-1),Cell(1,-1),Cell(-1,0),Cell(1,0),Cell(-1,1),Cell(1,1),Cell(-1,2),Cell(1,2),Cell(-1,3),Cell(0,3),Cell(1,3),REFRESH_EOL },
	/* BSIZE_31,	*/	{ Cell(-1,-1),Cell(0,-1),Cell(1,-1),Cell(2,-1),Cell(3,-1),Cell(-1,0),Cell(3,0),Cell(-1,1),Cell(0,1),Cell(1,1),Cell(2,1),Cell(3,1),REFRESH_EOL },
	/* BSIZE_43,	*/	{ Cell(0,3),Cell(1,3),Cell(2,3),Cell(-1,3),Cell(3,3),Cell(-1,2),Cell(3,2),Cell(-1,1),Cell(3,1),Cell(-1,0),Cell(3,0),Cell(0,-1),Cell(1,-1),Cell(2,-1),Cell(-1,-1),Cell(3,-1),REFRESH_EOL },
	/* BSIZE_14,	*/	{ Cell(-1,-1),Cell(0,-1),Cell(1,-1),Cell(-1,0),Cell(1,0),Cell(-1,1),Cell(1,1),Cell(-1,2),Cell(1,2),Cell(-1,3),Cell(1,3),Cell(-1,4),Cell(0,4),Cell(1,4),REFRESH_EOL },
	/* BSIZE_15,	*/	{ Cell(-1,-1),Cell(0,-1),Cell(1,-1),Cell(-1,0),Cell(1,0),Cell(-1,1),Cell(1,1),Cell(-1,2),Cell(1,2),Cell(-1,3),Cell(1,3),Cell(-1,4),Cell(1,4),Cell(-1,5),Cell(0,5),Cell(1,5),REFRESH_EOL },
	/* BSIZE_26,	*/	{ Cell(-1,-1),Cell(0,-1),Cell(1,-1),Cell(2,-1),Cell(-1,0),Cell(2,0),Cell(-1,1),Cell(2,1),Cell(-1,2),Cell(2,2),Cell(-1,3),Cell(2,3),Cell(-1,5),Cell(2,5),Cell(-1,6),Cell(0,6),Cell(1,6),Cell(2,6),REFRESH_EOL },
	/* BSIZE_25,	*/	{ Cell(-1,-1),Cell(0,-1),Cell(1,-1),Cell(2,-1),Cell(-1,0),Cell(2,0),Cell(-1,1),Cell(2,1),Cell(-1,2),Cell(2,2),Cell(-1,3),Cell(2,3),Cell(-1,5),Cell(0,5),Cell(1,5),Cell(2,5),REFRESH_EOL },
	/* BSIZE_53,	*/	{ Cell(-1,-1),Cell(0,-1),Cell(1,-1),Cell(2,-1),Cell(3,-1),Cell(4,-1),Cell(5,-1),Cell(-1,0),Cell(5,0),Cell(-1,1),Cell(5,1),Cell(-1,2),Cell(5,2),Cell(-1,3),Cell(0,3),Cell(1,3),Cell(2,3),Cell(3,3),Cell(4,3),Cell(5,3),REFRESH_EOL },
	/* BSIZE_44,	*/	{ Cell(-1,-1),Cell(0,-1),Cell(1,-1),Cell(2,-1),Cell(3,-1),Cell(4,-1),Cell(-1,4),Cell(0,4),Cell(1,4),Cell(2,4),Cell(3,4),Cell(4,4),Cell(-1,0),Cell(-1,1),Cell(-1,2),Cell(-1,3),Cell(-1,4),Cell(4,0),Cell(4,1),Cell(4,2),Cell(4,3),Cell(4,4),REFRESH_EOL },
	/* BSIZE_34,	*/	{ Cell(0,4),Cell(1,4),Cell(2,4),Cell(-1,4),Cell(3,4),Cell(-1,2),Cell(3,2),Cell(-1,1),Cell(3,1),Cell(-1,0),Cell(3,0),Cell(0,-1),Cell(1,-1),Cell(2,-1),Cell(-1,-1),Cell(3,-1),REFRESH_EOL },
	/* BSIZE_64,	*/	{ Cell(2,-1),REFRESH_EOL },
	/* BSIZE_00,	*/	{ REFRESH_EOL }
};


int BuildingTypeClass::SizeWidth[BSIZE_COUNT] = {
	1,
	2,
	1,
	2,
	2,
	3,
	3,
	3,
	4,
	3,
	1,
	3,
	4,
	1,
	1,
	2,
	2,
	5,
	4,
	3,
	6,
	0
};


int BuildingTypeClass::SizeHeight[BSIZE_COUNT] = {
	1,
	1,
	2,
	2,
	3,
	2,
	3,
	5,
	2,
	3,
	3,
	1,
	3,
	4,
	5,
	6,
	5,
	3,
	4,
	4,
	4,
	0
};


/***********************************************************************************************
 * BuildingTypeClass::BuildingTypeClass -- This is the constructor for the building types.     *
 *                                                                                             *
 *    This is the constructor used to create the building types.                               *
 *                                                                                             *
 * INPUT:   see below...                                                                       *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/29/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
BuildingTypeClass::BuildingTypeClass(char const * ininame) :
	BASECLASS(ininame, SPEED_FOOT),
	HeapID(STRUCT_NONE),
	OccupyList(NULL),
	BuildupData(NULL),
	HalfDamageSmokeLocation1(COORD_NONE),
	HalfDamageSmokeLocation2(COORD_NONE),
	GateCloseDelay(0.0),
	LightVisibility(5000),
	DeployFacing(DIR_S),
	LightIntensity(0),
	LightRedTint(1000000),
	LightGreenTint(1000000),
	LightBlueTint(1000000),
	PrimaryFirePixelOffset(Point2D(0xFFFF, 0xFFFF)),
	SecondaryFirePixelOffset(Point2D(0xFFFF, 0xFFFF)),
	IsPrimaryFireDualOffset(false),
	QueueingCell(Point2D(0, 0)),
	ToOverlay(NULL),
	ToTile(NULL),
	FreeUnit(NULL),
	FoundationFace(FACING_NONE),
	Adjacent(3),
	ToBuild(RTTI_NONE),
	ExitCoordinate(0, 0, 0),
	IsExitCoordSet(false),
	TargetCoordOffset(0, 0, 0),
	ExitList(NULL),
	StartFace(DIR_N),
	Power(0),
	Drain(0),
	Size(BSIZE_11),
	IsCustomFoundation(false),
	CustomWidth(0),
	CustomHeight(0),
	ZHeight(1),
	MidPoint(0),
	DoorStages(0),
	Upgrades(0),
	DeployingAnim(NULL),
	RoofDeployingAnim(NULL),
	UnderDoorAnim(NULL),
	UnderRoofDoorAnim(NULL),
	RubbleShape(NULL),
	DoorAnim(NULL),
	SpecialZOverlay(NULL),
	SpecialZOverlayZAdjust(0),
	BibShape(NULL),
	NormalZAdjust(0),
	AntiAirValue(0),
	AntiArmorValue(0),
	AntiInfantryValue(0),
	BuildCat(BUILDCAT_DONTCARE),
	ZShapePointMove(Point2D(0, 0)),
	DrawRect(RECT_NONE),
	ExtraLight(0),
	IsCanTogglePower(true),
	HasSpotlight(false),
	SpotlightStartHeight(430),
	SpotlightDistance(-1),
	IsTemple(false),
	IsPlug(false),
	IsHoverPad(false),
	IsBase(true),
	IsEligibileForAllyBuilding(false),
	IsBibbed(false),
	IsWall(false),
	ProtectWithWall(false),
	WantsExtraSpace(false),
	IsCaptureable(false),
	IsNeedsEngineer(false),
	IsCanBeOccupied(false),
	IsCanOccupyFire(false),
	IsShowOccupantPips(true),
	MaxNumberOccupants(0),
	UCPassThrough(0.0),
	UCFatalRate(0.0),
	UCDamageMultiplier(1.0),
	MuzzleFlash(),
	IsPowered(false),
	IsPoweredSpecial(false),
	IsUnsellable(false),
	IsCloakablePowered(false),
	IsRadar(false),
	IsHasChargeAnim(false),
	IsSiloDamage(false),
	IsCanUnitRepair(false),
	IsCanUnitReload(false),
	IsOrePurifier(false),
	InfantryGainSelfHeal(0),
	UnitsGainSelfHeal(0),
	IsSpySat(false),
	IsCloning(false),
	IsCloningFacility(false),
	IsGrinding(false),
	IsReverseEngineersVictims(false),
	IsInfantryAbsorb(false),
	IsSpyable(false),
	IsUnitAbsorb(false),
	ExtraPowerBonus(0),
	TunnelIndex(-1),
	ExtraPowerDrain(0),
	IsFactoryPlant(false),
	DamageFireOffset{},
	DamageFireOffsetCount(0),
	InfantryCostBonus(1.0),
	UnitsCostBonus(1.0),
	AircraftCostBonus(1.0),
	BuildingsCostBonus(1.0),
	DefensesCostBonus(1.0),
	IsFlat(false),
	OccupyHeight(0),
	IsCanHideThings(true),
	AddOccupy{},
	RemoveOccupy{},
	IsDockUnload(false),
	IsRecoilless(false),
	IsHasStupidGuardMode(true),
	IsBridgeRepairHut(false),
	IsGate(false),
	SellTime(-1.0),
	BuildupTime(-1.0),
	IsGateUpSoundSet(false),
	GateUpSound(VOC_NONE),
	IsGateDownSoundSet(false),
	GateDownSound(VOC_NONE),
	IsSAM(false),
	IsConstructionYard(false),
	IsNukeSilo(false),
	IsRefinery(false),
	IsRefineryUseStorage(false),
	HarvesterScanCorrection(-1),
	DegradePercentage(-1.0),
	DegradeAmount(-1),
	IsFactoryOwnersPermanent(false),
	IsWeeder(false),
	IsWeaponsFactory(false),
	IsLaserFencePost(false),
	IsLaserFence(false),
	IsFirestormWall(false),
	IsEngineFirestormWall(false),
	IsHospital(false),
	IsArmory(false),
	IsEMPulseCannon(false),
	IsChronoshiftVehicle(false),
	LightningRodModifier(1.0f),
	IsTickTank(false),
	IsTurretAnimAVoxel(false),
	IsCloakGenerator(false),
	IsSensorArray(false),
	IsBunker(false),
	NumberImpassableRows(-1),
	PsychicDetectionRadius(0),
	IsEligibleForDelayKill(false),
	BuildupSound(VOC_NONE),
	PackupSound(VOC_NONE),
	CaptureEvaEvent(-1),
	IsConcentricRadialIndicator(false),
	CreateUnitSound(VOC_NONE),
	DelayedFireDelay(0),
	IsAnimDelayedFire(false),
	IsOverpowerable(false),
	IsClickRepairable(true),
	IsCrateBeneath(false),
	IsCrateBeneathMoney(false),
	IsLeaveRubble(false),
	IsCanC4(true),
	WorkingSound(VOC_NONE),
	NotWorkingSound(VOC_NONE),
	IsICBMLauncher(false),
	IsArtillary(false),
	IsHelipad(false),
	NumberOfDocks(1),
	DockUnloadCell(3, 1),
	IsDockUnloadCellSet(false),
	DockUnloadFacing(-1),
	IsGDIBarracks(false),
	IsNODBarracks(false),
	IsYuriBarracks(false),
	RefinerySmokeFrames(25),
	LostEvaEvent(-1),
	MessageCapture(),
	MessageLost(),
	CursorSpy(),
	IsEngineerRepairable(true),
	MassSelectable(-1),
	IsUnitSell(false),
	IsPassable(false),
	IsSpyEffectCustom(false),
	IsSpyResetRadar(false),
	IsSpyRevealRadar(false),
	IsSpyKeepRadar(false),
	SpyPowerOutage(0),
	SpyStolenMoneyPercentage(0.0),
	SpyStolenMoneyAmount(0),
	IsSpyResetSuperweapons(false),
	SpySabotageDelay(0),
	SpySuperWeapon(SUPER_NONE),
	IsSpySuperWeaponPermanent(false),
	SpyStolenTechIndex(),
	IsSpyUndoReverseEngineer(false),
	IsSpyInfantryVeterancy(false),
	IsSpyVehicleVeterancy(false),
	IsSpyNavalVeterancy(false),
	IsSpyAircraftVeterancy(false),
	IsSpyBuildingVeterancy(false),
	IsSpyRevealProduction(false),
	AcademyInfantryVeterancy(0.0),
	AcademyAircraftVeterancy(0.0),
	AcademyVehicleVeterancy(0.0),
	AcademyBuildingVeterancy(0.0),
	SuperWeapon(SUPER_NONE),
	SuperWeapon2(SUPER_NONE),
	GateStages(9),
	PowersUpToLevel(-1),
	VoxelBarrelScale(1.0),
	TurretChargeAnimRate(3),
	ChargedAnimTime(999.0f),
	StartPitch(DIR_E),
	IsLimpetMine(false),
	IsMobileWar(false),
	IsMobileStealth(false),
	IsJuggernaut(false),
	IsCoreDefender(false),
	SolidHeight(0),
	IsBarrelAnimAVoxel(false),
	BarrelAnimZAdjust(-21),
	IsTurretAnimExclusive(false),
	UnusedBTypeBool1(false),
	IsDamagedDoor(false),
	IsInvisibleInGame(false),
	IsTerrainPalette(false),
	IsCanPlaceAnywhere(false),
	IsExtraDamageStage(true),
	CanAIBuildThis(false),
	AIBuildCounts(),
	AIExtraCounts(),
	AIBaseNormal(-1),
	IsAIInnerBase(false),
	IsBaseDefense(false),
	IsSortCameoAsBaseDefense(false),
	CloakRadiusInCells(20),
	IsDemandLoad(false),
	IsDemandLoadBuildup(false),
	IsFreeBuildup(false),
	IsThreatRatingNode(false),
	ProduceCashStartup(0),
	IsProduceCashStartupOneTime(false),
	ProduceCashAmount(0),
	ProduceCashDelay(0),
	ProduceCashBudget(0),
	IsProduceCashResetOnCapture(false),
	IsProduceCashDisplay(false),
	IsSecretLab(false),
	SecretInfantry(NULL),
	SecretUnit(NULL),
	SecretBuilding(NULL),
	SecretLabPossibleBoons(),
	IsSecretLabGenerateOnCapture(false),
	RubbleDestroyed(NULL),
	IsRubbleDestroyedRemove(false),
	RubbleDestroyedOwner(RUBBLE_OWNER_DEFAULT),
	RubbleDestroyedStrength(0),
	RubbleDestroyedAnim(NULL)
{
	// Buildings default to ImmuneToPsionics=yes in gamemd's constructor; an INI key overrides it.
	IsImmuneToPsionics = true;
	Create_ID();
	BuildingTypes.Add(this);
	HeapID = (StructType)BuildingTypes.ID(this);

	for (int i = 0; i < ARRAY_SIZE(AddOccupy); i++) {
		AddOccupy[i] = Point2D(0xFFFF, 0xFFFF);
		RemoveOccupy[i] = Point2D(0xFFFF, 0xFFFF);
	}

	Init_Anim(BSTATE_CONSTRUCTION, 0, 1, 0);
	Init_Anim(BSTATE_IDLE, 0, 1, 0);
	Init_Anim(BSTATE_ACTIVE, 0, 1, 0);
	Init_Anim(BSTATE_AUX1, 0, 1, 0);
	Init_Anim(BSTATE_AUX2, 0, 1, 0);

	for (int i = 0; i < BANIM_COUNT; i++) {
		memset(AnimData[i].Anim, 0, sizeof(AnimData[i].Anim));
		memset(AnimData[i].AnimDamaged, 0, sizeof(AnimData[i].AnimDamaged));
		memset(AnimData[i].AnimGarrisoned, 0, sizeof(AnimData[i].AnimGarrisoned));
		AnimData[i].Location = Point2D(0, 0);
		AnimData[i].ZAdjust = 0;
		AnimData[i].YSort = 0;
		AnimData[i].Powered = true;
		AnimData[i].PoweredLight = false;
		AnimData[i].PoweredEffect = false;
		AnimData[i].PoweredSpecial = false;
	}

	BuildupFilename.clear();
	PowersUpBuilding.clear();
	TheaterImageFile[0] = '\0';
	VoxelBarrelFile[0] = '\0';
	IsTrainable = false;
}


/// <summary>
/// Destroys the building type and releases any art it demand loaded.
/// The type also detaches itself from everything that refers to it and drops out of the
/// building type heap.
/// </summary>
BuildingTypeClass::~BuildingTypeClass(void)
{
	if (IsDemandLoad && ImageData != NULL) {
		Free_Demand_Loaded_Shape(ImageData);
	}
	if (IsDemandLoadBuildup && BuildupData != NULL) {
		Free_Demand_Loaded_Shape(BuildupData);
	}
	Detach_This_From_All(this, true);
	BuildingTypes.Delete(this);
}


/***********************************************************************************************
 * BuildingTypeClass::One_Time -- Performs special one time action for buildings.              *
 *                                                                                             *
 *    This routine is used to do the one time action necessary to handle building type class   *
 *    objects. This entails loading of the building shapes and the brain file used by          *
 *    buildings.                                                                               *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   This routine should only be called ONCE.                                        *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/28/1994 JLB : Created.                                                                 *
 *   06/11/1994 JLB : Updated construction time and frame count logic.                         *
 *=============================================================================================*/
void BuildingTypeClass::One_Time(void)
{

}


/// <summary>
/// Converts a given name into a building type number.
/// This routine matches against the name the building is known by in the game, rather
/// than the name it is declared under in the rules.
/// </summary>
/// <param name="name">The given name of the building to search for.</param>
/// <returns>Returns with the building type that matches, or STRUCT_NONE if there is no
/// match.</returns>
StructType BuildingTypeClass::From_Given_Name(char const * name)
{
	if (name != NULL) {
		for (int classid = STRUCT_FIRST; classid < BuildingTypes.Count(); classid++) {
			if (stricmp(BuildingTypes[classid]->GivenName, name) == 0) {
				return((StructType)classid);
			}
		}
	}
	return(STRUCT_NONE);
}


/***********************************************************************************************
 * Struct_From_Name -- Find BData structure from its name.                                     *
 *                                                                                             *
 *    This routine will convert an ASCII name for a building class into                        *
 *    the actual building class it represents.                                                 *
 *                                                                                             *
 * INPUT:   name  -- ASCII representation of a building class.                                 *
 *                                                                                             *
 * OUTPUT:  Returns with the actual building class number that the string                      *
 *          represents.                                                                        *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   10/07/1992 JLB : Created.                                                                 *
 *   05/02/1994 JLB : Converted to member function.                                            *
 *=============================================================================================*/
StructType BuildingTypeClass::From_Name(char const * name)
{
	if (name != NULL) {
		for (StructType classid = STRUCT_FIRST; classid < BuildingTypes.Count(); classid++) {
			if (stricmp(BuildingTypes[classid]->Name(), name) == 0) {
				return(classid);
			}
		}
	}
	return(STRUCT_NONE);
}


/***********************************************************************************************
 * BuildingTypeClass::Create_And_Place -- Creates and places a building object onto the map.   *
 *                                                                                             *
 *    This routine is used by the scenario editor to create and place buildings on the map.    *
 *                                                                                             *
 * INPUT:   cell     -- The cell that the building is to be placed upon.                       *
 *                                                                                             *
 *          house    -- The owner of the building.                                             *
 *                                                                                             *
 * OUTPUT:  bool; Was the building successfully created and placed on the map?                 *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/28/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
bool BuildingTypeClass::Create_And_Place(Cell const & cell, HouseClass * house) const
{
	BuildingClass * ptr;

	ptr = new BuildingClass(this, house);
	if (ptr != NULL) {
		return(ptr->Unlimbo(cell, DIR_N));
	}
	return(false);
}


/***********************************************************************************************
 * BuildingTypeClass::Create_One_Of -- Creates a building of this type.                        *
 *                                                                                             *
 *    This routine will create a building object of this type. The building object is in a     *
 *    limbo state. It is presumed that the building object will be unlimboed at the correct    *
 *    place and time. Typical use is when the building is created in a factory situation       *
 *    and will be placed on the map when construction completes.                               *
 *                                                                                             *
 * INPUT:   house -- Pointer to the house that is to be the owner of the building.             *
 *                                                                                             *
 * OUTPUT:  Returns with a pointer to the building. If the building could not be created       *
 *          then a NULL is returned.                                                           *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/07/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
ObjectClass * BuildingTypeClass::Create_One_Of(HouseClass * house) const
{
	return(new BuildingClass(this, house));
}


/***********************************************************************************************
 * BuildingTypeClass::Init_Anim -- Initialize an animation control for a building.             *
 *                                                                                             *
 *    This routine will initialize one animation control element for a                         *
 *    specified building. This modifies a "const" class and thus must                          *
 *    perform some strategic casting to get away with this.                                    *
 *                                                                                             *
 * INPUT:   state -- The animation state to apply these data values to.                        *
 *                                                                                             *
 *          start -- Starting frame for the building's animation.                              *
 *                                                                                             *
 *          count -- The number of frames in this animation.                                   *
 *                                                                                             *
 *          rate  -- The countdown timer between animation frames.                             *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   04/18/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
void BuildingTypeClass::Init_Anim(BStateType state, int start, int count, int rate) const
{
	((int &)Anims[state].Start) = start;
	((int &)Anims[state].Count) = count;
	((int &)Anims[state].Rate) = rate;
}


/// <summary>
/// Fetches the depth shape shared by all buildings.
/// This routine loads the Z shape that buildings are rendered against and biases its
/// values into the range the depth buffer expects.
/// </summary>
void BuildingTypeClass::Fetch_Z_Data(void)
{
	if (BuildingZShape != NULL) {
		delete [] (char*) BuildingZShape;
		BuildingZShape = NULL;
	}

	int size = CCFileClass("BUILDNGZ.SHP").Size();
	BuildingZShape = new char[size];
	memcpy((void *)BuildingZShape, MFCD::Retrieve("BUILDNGZ.SHP"), size);

	ShapeSet * zshape = (ShapeSet *)BuildingZShape;
	char * data = (char *)zshape->Get_Data(0);
	int width = zshape->Get_Width();
	int height = zshape->Get_Height();

	for (int h = 0; h < height; h++) {
		for (int w = 0; w < width; w++) {
			if (data[h * width + w] != 0) {
				// gamemd's BUILDNGZ loader (0x45E8F0) subtracts 65 from each nonzero value.
				data[h * width + w] -= 65;
			}
		}
	}
}


/***********************************************************************************************
 * BuildingTypeClass::Init -- Performs theater specific initialization.                        *
 *                                                                                             *
 *    This routine is used to perform any initialization that is custom per theater.           *
 *    Typically, this is fetching the building shape data for those building types that have   *
 *    theater specific art.                                                                    *
 *                                                                                             *
 * INPUT:   theater  -- The theater to base this initialization on.                            *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   01/21/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
void BuildingTypeClass::Init(TheaterType theater)
{
	Fetch_Z_Data();
	PowerOffShapes = MFCD::Retrieve("POWEROFF.SHP");
	WrenchShapes = MFCD::Retrieve("WRENCH.SHP");

	char fullname[_MAX_FNAME+_MAX_EXT];

	int maxcloak = 0;

	for (StructType sindex = STRUCT_FIRST; sindex < BuildingTypes.Count(); sindex++) {
		BuildingTypeClass * classptr = BuildingTypes[sindex];

		maxcloak = std::max<int>(maxcloak, classptr->CloakRadiusInCells);

		if (classptr->IsTheater) {

			if (!classptr->IsDemandLoad) {
				_makepath(fullname, NULL, NULL, classptr->Graphic_Name(), TheaterClass::As_Reference(theater).Suffix);
				classptr->ImageData = MFCD::Retrieve(fullname);
			} else {
				if (classptr->ImageData != NULL) {
					Free_Demand_Loaded_Shape(classptr->ImageData);
				}
			}

			/*
			**	Buildup data is probably theater specific as well. Fetch a pointer to the
			**	data at this time as well.
			*/
			if (!classptr->IsDemandLoadBuildup) {
				_makepath(fullname, NULL, NULL, classptr->BuildupFilename, TheaterClass::As_Reference(theater).Suffix);
				classptr->BuildupData = MFCD::Retrieve(fullname);
			} else {
				if (classptr->BuildupData != NULL) {
					Free_Demand_Loaded_Shape(classptr->BuildupData);
				}
			}

			if (classptr->BuildupData) {
				int timedelay = 1;
				int count = ((ShapeSet const *)classptr->BuildupData)->Get_Count();
				if (count != 0) {
					timedelay = (5 * TICKS_PER_SECOND) / count;
				}
				classptr->Init_Anim(BSTATE_CONSTRUCTION, 0, count, timedelay);
			}
		} else if (classptr->IsNewTheater) {
			if (classptr->IsDemandLoad) {
				if (classptr->ImageData != NULL) {
					Free_Demand_Loaded_Shape(classptr->ImageData);
				}
			}
			if (classptr->IsDemandLoadBuildup) {
				if (classptr->BuildupData != NULL) {
					Free_Demand_Loaded_Shape(classptr->BuildupData);
				}
			}
			classptr->Fetch_Building_Normal_Image(theater);
		}
	}

	if (maxcloak != 0) {
		delete CloakingSurface;
		CloakingSurface = new BSurface(maxcloak + 16, maxcloak + 16, 1);
	}
}


/***********************************************************************************************
 * BuildingTypeClass::Dimensions -- Fetches the pixel dimensions of the building.              *
 *                                                                                             *
 *    This routine will fetch the dimensions of the building (in pixels). These dimensions are *
 *    used to render the selection rectangle and the health bar.                               *
 *                                                                                             *
 * INPUT:   width    -- Reference to the pixel width (to be filled in).                        *
 *                                                                                             *
 *          height   -- Reference to the pixel height (to be filled in).                       *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   01/23/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
Point3D BuildingTypeClass::Pixel_Dimensions(void) const
{
	ShapeSet const * data = (ShapeSet const *)Get_Image_Data();
	int w;
	int h;
	if (data != NULL) {
		Rect r = data->Get_Rect(0);
		w = r.Width;
		h = r.Height;
	} else {
		w = 0;
		h = 0;
	}
	return(Point3D(w, w, h));
}


/***********************************************************************************************
 * BuildingTypeClass::Occupy_List -- Fetches the occupy list for the building.                 *
 *                                                                                             *
 *    Use this routine to fetch the occupy list pointer for the building. The occupy list is   *
 *    used to determine what cells the building occupies and thus precludes other buildings    *
 *    or objects from using.                                                                   *
 *                                                                                             *
 * INPUT:   placement   -- Is this for placement legality checking only? The normal condition  *
 *                         is for marking occupation flags.                                    *
 *                                                                                             *
 * OUTPUT:  Returns with a pointer to a cell offset list to be used to determine what cells    *
 *          this building occupies.                                                            *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   01/23/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
Cell const * BuildingTypeClass::Occupy_List(bool placement) const
{
	static Cell const _templap[] = {REFRESH_EOL};
	if (OccupyList != NULL) {
		return(OccupyList);
	}
	return(_templap);
}


/***********************************************************************************************
 * BuildingTypeClass::Width -- Determines width of building in icons.                          *
 *                                                                                             *
 *    Use this routine to determine the width of the building type in icons.                   *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns with the building width in icons.                                          *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   02/23/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
int BuildingTypeClass::Width(void) const
{
	if (IsCustomFoundation) {
		return(CustomWidth);
	}
	return(SizeWidth[Size]);
}


/***********************************************************************************************
 * BuildingTypeClass::Height -- Determines the height of the building in icons.                *
 *                                                                                             *
 *    Use this routine to find the height of the building in icons.                            *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns with the building height in icons.                                         *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   02/23/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
int BuildingTypeClass::Height(bool bib) const
{
	int height = IsCustomFoundation ? CustomHeight : SizeHeight[Size];
	return(height + ((bib && IsBibbed) ? 1 : 0));
}


/***********************************************************************************************
 * BuildingTypeClass::Max_Pips -- Determines the maximum pips to display.                      *
 *                                                                                             *
 *    Use this routine to determine the maximum number of pips to display on this building     *
 *    when it is rendered. Typically, this is the tiberium capacity divided by 100.            *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns with the number of pips to display on this building when selected.         *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/29/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
int BuildingTypeClass::Max_Pips(void) const
{
	int maxpips = MaxPips.value_or((Width() * ISO_TILE_PIXEL_W) / 8);

	switch (PipScale) {
		case PIPSCALE_TIBERIUM:
			if (IsWeeder) {
				return(std::clamp((int)(Rule->WeedCapacity), 0, maxpips));
			} else {
				return(std::clamp((int)(Capacity), 0, maxpips));
			}

		case PIPSCALE_POWER:
			return(maxpips);

		default:
			return(BASECLASS::Max_Pips());
	}
}


/***********************************************************************************************
 * BuildingTypeClass::Raw_Cost -- Fetches the raw (base) cost of this building type.           *
 *                                                                                             *
 *    This routine is used to fetch the real raw base cost of the building. The raw cost       *
 *    is the cost of the building less any free unit that would come with the building         *
 *    if it were built in the normal fashion. Specifically, the helicopter cost is subtracted  *
 *    from the helipad and the harvester cost is subtracted from the refinery. This cost       *
 *    is used for refunding.                                                                   *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns the raw (base) cost to build the building of this type.                    *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/21/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
int BuildingTypeClass::Raw_Cost(void) const
{
	int cost = BASECLASS::Raw_Cost();

	if (Is_Pad_Aircraft_Dock()) {
		int total = 0;
		for (int index = 0; index < Rule->PadAircraft.Count(); index++) {
			total += Rule->PadAircraft[index]->Raw_Cost();
		}
		cost -= total / Rule->PadAircraft.Count();
	}
	if (FreeUnit != NULL) {
		cost -= FreeUnit->Raw_Cost();
		cost = std::max(cost, 0);
	}
	return(cost);
}


/***********************************************************************************************
 * BuildingTypeClass::Cost_Of -- Fetches the cost of this building.                            *
 *                                                                                             *
 *    This routine will fetch the cost to build the building of this type.                     *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns with the cost to produce this building.                                    *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/21/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
int BuildingTypeClass::Cost_Of(HouseClass * house) const
{
	int cost = BASECLASS::Cost_Of(house);

	if (Is_Pad_Aircraft_Dock()) {
		int total = 0;
		for (int index = 0; index < Rule->PadAircraft.Count(); index++) {
			total += Rule->PadAircraft[index]->Cost_Of(house);
		}
		cost += total / Rule->PadAircraft.Count();
	}
	if (FreeUnit != NULL) {
		cost += FreeUnit->Cost_Of(house);
		cost = std::max(cost, 0);
	}
	return(cost);
}


/// <summary>
/// Is this the structure the pad aircraft are bundled into the price of?
/// </summary>
/// <returns>bool; Is this the first dock of the first PadAircraft entry, with the aircraft not
/// sold separately?</returns>
bool BuildingTypeClass::Is_Pad_Aircraft_Dock(void) const
{
	if (Rule->IsSeparate || Rule->PadAircraft.Count() == 0) {
		return(false);
	}

	// A free aircraft stands in for the pad aircraft, so its price is the one that counts.
	if (FreeUnit != NULL && FreeUnit->Fetch_RTTI() == RTTI_AIRCRAFTTYPE) {
		return(false);
	}

	AircraftTypeClass const * aircraft = Rule->PadAircraft[0];
	return(aircraft->Dock.Count() > 0 && this == aircraft->Dock[0]);
}


/***********************************************************************************************
 * BuildingTypeClass::Flush_For_Placement -- Tries to clear placement area for this building t *
 *                                                                                             *
 *    This routine is called when a clear space for placement is desired at the cell location  *
 *    specified. Typical use of this routine is by the computer when it wants to build up      *
 *    its base.                                                                                *
 *                                                                                             *
 * INPUT:   cell  -- The cell that the building of this type would like to be placed down at.  *
 *                                                                                             *
 *          house -- Pointer to the house that want to clear the foundation zone.              *
 *                                                                                             *
 * OUTPUT:  Placement is temporarily blocked, please try again later?                          *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/27/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
int BuildingTypeClass::Flush_For_Placement(Cell const & cell, HouseClass * house) const
{
	bool again = false;
	if (cell != CELL_NONE) {
		Cell const * list = Occupy_List(true);

		while (*list != REFRESH_EOL) {
			Cell newcell = cell + *list++;

			if (Map.In_Radar(newcell)) {
				CellClass & cptr = Map[newcell];
				if (cptr.Overlay != OVERLAY_NONE && !OverlayTypes[cptr.Overlay]->Can_Build_Over()
						&& (this != Rule->WallTower || cptr.Overlay != OVERLAY_BRICK_WALL)) {
					return(2);
				}
				ObjectClass * occupier = cptr.Cell_Occupier();
				if (occupier != NULL) {
					if (occupier->RTTI == RTTI_TERRAIN) {
						return(2);
					}
					TechnoClass * techno = dynamic_cast<TechnoClass *>(occupier); /// Note, not As_TechnoClass(), that uses Abstract to Techno, this is Object to Techno
					if (techno != NULL) {
						if (techno->RTTI == RTTI_BUILDING) {
							if (!((BuildingClass *)techno)->Can_Upgrade(this, house)) {
								return(2);
							}
						} else {
							if (techno->House->Is_Ally(house) && techno->Is_Foot()) {
								again = true;
								if (((FootClass *)techno)->NavCom == NULL || &Map[techno->Get_Coord()] == ((FootClass *)techno)->NavCom) {
									Map[newcell].Incoming(COORD_NONE, true, true);
								}
							} else {
								return(2);
							}
						}
					}
				}
			}
		}
	}
	if (again) {
		return(1);
	} else {
		return(0);
	}

}


/// <summary>
/// Fetches the shape data for this building.
/// This routine will load the art the first time it is asked for if this building type
/// was flagged to defer loading until it is really needed.
/// </summary>
/// <returns>Returns with a pointer to the shape data, or NULL if there is none.</returns>
void const * BuildingTypeClass::Get_Image_Data(void) const
{
	if (ImageData == NULL && IsDemandLoad) {
		if (TheaterImageFile[0] != '\0') {
			CCFileClass file(TheaterImageFile);
			(void *&)ImageData = Load_Alloc_Data(file);
			if (ImageData == NULL) {
				char generic[sizeof(TheaterImageFile)];
				strcpy(generic, TheaterImageFile);
				generic[1] = 'G';
				CCFileClass fallback(generic);
				(void *&)ImageData = Load_Alloc_Data(fallback);
			}
		}
		return(ImageData);
	}
	return(ImageData);
}


/// <summary>
/// Fetches the shape art for this building.
/// This routine picks up the building's own shape along with all of its supporting art --
/// the construction animation, the deploy and door animations, the bib and the special Z
/// overlay -- and then fetches any voxel art the building needs as well.
/// </summary>
/// <param name="theater">The theater to fetch the art for.</param>
void BuildingTypeClass::Fetch_Building_Normal_Image(TheaterType theater)
{
	char fullname[MAX_PATH];
	char buffer[64];

	if (!IsDemandLoadBuildup) {
		if (!BuildupFilename.empty()) {

			/*
			**	Fetch the construction animation for this building.
			*/
			_makepath(fullname, NULL, NULL, BuildupFilename, ".SHP");
			Theater_Naming_Convention(fullname, theater);
			BuildupData = ObjectTypeClass::Retrieve_Theater_Art(fullname);
			if (BuildupData != NULL) {
				int timedelay = 1;
				int count = ((ShapeSet const *)BuildupData)->Get_Count()/2;
				if (IsGate) {
					count = GateStages + 1;
				}
				if (count > 0) {
					timedelay = (Rule->BuildupTime * TICKS_PER_MINUTE) / count;
				}
				Init_Anim(BSTATE_CONSTRUCTION, 0, count, timedelay);
			}
		}
	}

	auto const load_theater_shape = [&](char const * name) {
		_makepath(fullname, NULL, NULL, name, ".SHP");
		ObjectTypeClass::Theater_Naming_Convention(fullname, theater);
		return((ShapeSet const *)ObjectTypeClass::Retrieve_Theater_Art(fullname));
	};

	ArtINI.Get_String(Graphic_Name(), "DeployingAnim", "", buffer, sizeof(buffer));
	if (strlen(buffer) != 0) {
		DeployingAnim = load_theater_shape(buffer);
	}

	ArtINI.Get_String(Graphic_Name(), "RoofDeployingAnim", "", buffer, sizeof(buffer));
	if (strlen(buffer) != 0) {
		RoofDeployingAnim = load_theater_shape(buffer);
	}

	ArtINI.Get_String(Graphic_Name(), "DoorAnim", "", buffer, sizeof(buffer));
	if (strlen(buffer) != 0) {
		DoorAnim = load_theater_shape(buffer);
	}

	ArtINI.Get_String(Graphic_Name(), "UnderDoorAnim", "", buffer, sizeof(buffer));
	if (strlen(buffer) != 0) {
		UnderDoorAnim = load_theater_shape(buffer);
	}

	RubbleShape = NULL;
	ArtINI.Get_String(Graphic_Name(), "Rubble", "", buffer, sizeof(buffer));
	if (strlen(buffer) != 0) {
		RubbleShape = load_theater_shape(buffer);
	}

	ArtINI.Get_String(Graphic_Name(), "UnderRoofDoorAnim", "", buffer, sizeof(buffer));
	if (strlen(buffer) != 0) {
		UnderRoofDoorAnim = load_theater_shape(buffer);
	}

	ArtINI.Get_String(Graphic_Name(), "SpecialZOverlay", "", buffer, sizeof(buffer));
	if (strlen(buffer) != 0) {
		SpecialZOverlay = load_theater_shape(buffer);
	}

	ArtINI.Get_String(Graphic_Name(), "BibShape", "", buffer, sizeof(buffer));
	if (strlen(buffer) != 0) {
		BibShape = load_theater_shape(buffer);
	}

	char ext[16];
	ArtINI.Get_String(Graphic_Name(), "Image", "", buffer, sizeof(buffer));
	if (!IsTheater || theater == THEATER_NONE) {
		strcpy(ext, ".SHP");
	} else {
		strcpy(ext, TheaterClass::As_Reference(theater).Suffix);
	}

	if (strlen(buffer)) {
		_makepath(fullname, NULL, NULL, buffer, ext);
	} else {
		_makepath(fullname, NULL, NULL, Graphic_Name(), ext);
	}

	ObjectTypeClass::Theater_Naming_Convention(fullname, theater);
	strncpy(TheaterImageFile, fullname, sizeof(TheaterImageFile) - 1);

	/*
	**	Fetch the normal game shape for this building.
	*/
	if (!IsDemandLoad) {
		ImageData = ObjectTypeClass::Retrieve_Theater_Art(fullname);
		if (ImageData != NULL) {
			strncpy(TheaterImageFile, fullname, sizeof(TheaterImageFile) - 1);
		}
	}

	Fetch_Building_Voxel_Image();
}


/// <summary>
/// Searches for a substring, ignoring case.
/// The string being searched is uppercased in place, so it does not survive the call
/// unchanged. The substring is matched as supplied and must already be uppercase.
/// </summary>
/// <param name="string">String to search; uppercased in place.</param>
/// <param name="substring">Uppercase substring to search for.</param>
/// <returns>Returns with a pointer to the substring within the string. Otherwise, NULL is
/// returned.</returns>
static char * Upr_Strstr(char * string, char const * substring)
{
	return(strstr(_strupr(string), substring));
}


/// <summary>
/// Fetches the voxel art for this building's turret and barrel.
/// This routine is used by those buildings that draw their turret or barrel as a voxel
/// rather than as an animation. The matching motion data is loaded alongside each model.
/// </summary>
void BuildingTypeClass::Fetch_Building_Voxel_Image(void)
{
	char buffer[128];
	char fullname[256];

	if (IsTurretAnimAVoxel || IsBarrelAnimAVoxel) {
		strcpy(buffer, AnimData[BANIM_TURRET].Anim);
		_makepath(fullname, NULL, NULL, buffer, ".VXL");

		if (Upr_Strstr(&fullname[4], "TUR")) {
			CCFileClass vxl(fullname);
			if (vxl.Is_Available()) {
				delete AuxVoxel.VoxLib;
				AuxVoxel.VoxLib = new VoxelLibrary(vxl);

				_makepath(fullname, NULL, NULL, buffer, ".HVA");
				CCFileClass hva(fullname);
				delete AuxVoxel.MotLib;
				AuxVoxel.MotLib = new MotionLibrary(hva);

				if (AuxVoxel.MotLib != NULL && !AuxVoxel.MotLib->Load_Failed()) {
					AuxVoxel.MotLib->Scale(AuxVoxel.VoxLib->Get_Layer_Info(0, 0).Scale);
				}
			}

			if (char * nameroot = Upr_Strstr(&buffer[4], "TUR")) {
				*nameroot++ = 'B';
				*nameroot++ = 'A';
				*nameroot++ = 'R';
				*nameroot++ = 'L';
				*nameroot++ = '\0';
			}
		} else if (IsTurretAnimAVoxel && !IsBarrelAnimAVoxel) {

			// gamemd (ObjectTypeClass::LoadVoxel, 0x5F8110) takes the turret model from <name>.VXL when that file exists,
			// and the barrel from <name>BARL.VXL. A turret named that way has no separate TUR file.
			CCFileClass named(fullname);
			if (named.Is_Available()) {
				delete AuxVoxel.VoxLib;
				AuxVoxel.VoxLib = new VoxelLibrary(named);

				_makepath(fullname, NULL, NULL, buffer, ".HVA");
				CCFileClass hva(fullname);
				delete AuxVoxel.MotLib;
				AuxVoxel.MotLib = new MotionLibrary(hva);

				if (AuxVoxel.MotLib != NULL && !AuxVoxel.MotLib->Load_Failed()) {
					AuxVoxel.MotLib->Scale(AuxVoxel.VoxLib->Get_Layer_Info(0, 0).Scale);
				}
			}

			char barrel[128];
			snprintf(barrel, sizeof(barrel), "%sBARL", buffer);
			strcpy(buffer, barrel);

		} else if (IsBarrelAnimAVoxel) {
			strncpy(buffer, VoxelBarrelFile, sizeof(buffer));
		}

		_makepath(fullname, NULL, NULL, buffer, ".VXL");
		CCFileClass turvxl(fullname);
		if (turvxl.Is_Available()) {
			delete AuxVoxel2.VoxLib;
			AuxVoxel2.VoxLib = new VoxelLibrary(turvxl);

			_makepath(fullname, NULL, NULL, buffer, ".HVA");
			CCFileClass turhva(fullname);
			delete AuxVoxel2.MotLib;
			AuxVoxel2.MotLib = new MotionLibrary(turhva);

			if (AuxVoxel2.MotLib != NULL && !AuxVoxel2.MotLib->Load_Failed()) {
				AuxVoxel2.MotLib->Scale(AuxVoxel2.VoxLib->Get_Layer_Info(0, 0).Scale);
			}
		}
	}
}


/***********************************************************************************************
 * BuildingTypeClass::Read_INI -- Fetch building type data from the INI database.              *
 *                                                                                             *
 *    This routine will fetch the building type class data from the INI database file.         *
 *                                                                                             *
 * INPUT:   ini   -- Reference to the INI database that will be examined.                      *
 *                                                                                             *
 * OUTPUT:  bool; Was the building entry found and the data extracted?                         *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/19/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
bool BuildingTypeClass::Read_INI(CCINIClass const & ini)
{
	char buffer[128];

	if (!ini.Section_Present(IniName)) {
		return(false);
	}

	if (IsDemandLoad && ImageData != NULL) {
		Free_Demand_Loaded_Shape(ImageData);
	}
	if (IsDemandLoadBuildup && BuildupData != NULL) {
		Free_Demand_Loaded_Shape(BuildupData);
	}

	if (BASECLASS::Read_INI(ini)) {

		AntiInfantryValue = ini.Get_Int(Name(), "AntiInfantryValue", AntiInfantryValue);
		AntiArmorValue = ini.Get_Int(Name(), "AntiArmorValue", AntiArmorValue);
		AntiAirValue = ini.Get_Int(Name(), "AntiAirValue", AntiAirValue);
		// A name that is not a category reads as DontCare, whatever the value was before.
		static char const * const _buildcat_names[BUILDCAT_COUNT] = {"DontCare", "Tech", "Resource", "Power", "Infrastructure", "Combat"};
		char buildcat[32];
		ini.Get_String(Name(), "BuildCat", _buildcat_names[BuildCat], buildcat, sizeof(buildcat));
		BuildCat = BUILDCAT_DONTCARE;
		for (int index = 0; index < BUILDCAT_COUNT; index++) {
			if (stricmp(buildcat, _buildcat_names[index]) == 0) {
				BuildCat = BuildCatType(index);
				break;
			}
		}
		HasSpotlight = ini.Get_Bool(Name(), "HasSpotlight", HasSpotlight);
		SpotlightStartHeight = std::max(0, ini.Get_Int(Name(), "Spotlight.StartHeight", SpotlightStartHeight));
		SpotlightDistance = ini.Get_Int(Name(), "Spotlight.Distance", SpotlightDistance);
		HalfDamageSmokeLocation1 = ini.Get_Point(Name(), "HalfDamageSmokeLocation1", HalfDamageSmokeLocation1);
		HalfDamageSmokeLocation2 = ini.Get_Point(Name(), "HalfDamageSmokeLocation2", HalfDamageSmokeLocation2);
		IsRadar = ini.Get_Bool(Name(), "Radar", IsRadar);
		Speed = ini.Get_Bool(Name(), "WaterBound", Speed == SPEED_FLOAT) ? SPEED_FLOAT : SPEED_NONE;
		Adjacent = ini.Get_Int(Name(), "Adjacent", Adjacent);
		IsCaptureable = ini.Get_Bool(Name(), "Capturable", IsCaptureable);
		IsNeedsEngineer = ini.Get_Bool(Name(), "NeedsEngineer", IsNeedsEngineer);
		IsCanBeOccupied = ini.Get_Bool(Name(), "CanBeOccupied", IsCanBeOccupied);
		IsCanOccupyFire = ini.Get_Bool(Name(), "CanOccupyFire", IsCanOccupyFire);
		IsShowOccupantPips = ini.Get_Bool(Name(), "ShowOccupantPips", IsShowOccupantPips);
		MaxNumberOccupants = ini.Get_Int(Name(), "MaxNumberOccupants", MaxNumberOccupants);
		UCPassThrough = ini.Get_Float(Name(), "UC.PassThrough", UCPassThrough);
		UCFatalRate = ini.Get_Float(Name(), "UC.FatalRate", UCFatalRate);
		UCDamageMultiplier = ini.Get_Float(Name(), "UC.DamageMultiplier", UCDamageMultiplier);
		IsPowered = ini.Get_Bool(Name(), "Powered", IsPowered);
		IsPoweredSpecial = ini.Get_Bool(Name(), "PoweredSpecial", IsPoweredSpecial);
		IsBibbed = ini.Get_Bool(Name(), "Bib", IsBibbed);
		IsUnsellable = ini.Get_Bool(Name(), "Unsellable", IsUnsellable);
		IsCloakablePowered = ini.Get_Bool(Name(), "Cloakable.Powered", IsCloakablePowered);

		IsBase = ini.Get_Bool(Name(), "BaseNormal", IsBase);
		IsEligibileForAllyBuilding = ini.Get_Bool(Name(), "EligibileForAllyBuilding", IsEligibileForAllyBuilding);

		IsWall = ini.Get_Bool(Name(), "Wall", IsWall);
		ProtectWithWall = ini.Get_Bool(Name(), "ProtectWithWall", ProtectWithWall);
		WantsExtraSpace = ini.Get_Bool(Name(), "WantsExtraSpace", WantsExtraSpace);
		IsWeeder = ini.Get_Bool(Name(), "Weeder", IsWeeder);
		IsHelipad = ini.Get_Bool(Name(), "Helipad", IsHelipad);
		NumberOfDocks = ini.Get_Int(Name(), "NumberOfDocks", NumberOfDocks);
		IsLimpetMine = ini.Get_Bool(Name(), "IsLimpetMine", IsLimpetMine);
		IsMobileWar = ini.Get_Bool(Name(), "IsMobileWar", IsMobileWar);
		IsMobileStealth = ini.Get_Bool(Name(), "IsMobileStealth", IsMobileStealth);
		IsJuggernaut = ini.Get_Bool(Name(), "IsJuggernaut", IsJuggernaut);
		IsCoreDefender = ini.Get_Bool(Name(), "IsCoreDefender", IsCoreDefender);
		SolidHeight = ini.Get_Int(Name(), "SolidHeight", SolidHeight);

		IsBarrelAnimAVoxel = ini.Get_Bool(Name(), "BarrelAnimIsVoxel", IsBarrelAnimAVoxel);
		BarrelAnimZAdjust = ini.Get_Int(Name(), "BarrelAnimZAdjust", BarrelAnimZAdjust);
		ini.Get_String(Name(), "VoxelBarrelFile", VoxelBarrelFile, VoxelBarrelFile, sizeof(VoxelBarrelFile));
		VoxelBarrelOffsetToPitchPivotPoint = ini.Get_Point(Name(), "VoxelBarrelOffsetToPitchPivotPoint", VoxelBarrelOffsetToPitchPivotPoint);
		VoxelBarrelOffsetToRotatePivotPoint = ini.Get_Point(Name(), "VoxelBarrelOffsetToRotatePivotPoint", VoxelBarrelOffsetToRotatePivotPoint);
		VoxelBarrelOffsetToBuildingPivotPoint = ini.Get_Point(Name(), "VoxelBarrelOffsetToBuildingPivotPoint", VoxelBarrelOffsetToBuildingPivotPoint);
		VoxelBarrelOffsetToBarrelEnd = ini.Get_Point(Name(), "VoxelBarrelOffsetToBarrelEnd", VoxelBarrelOffsetToBarrelEnd);
		StartFace = Dir256(ini.Get_Int(Name(), "StartFacing", StartFace >> 5) << 5);
		StartPitch = Dir256(ini.Get_Int(Name(), "StartPitch", StartPitch >> 5) << 5);
		VoxelBarrelScale = ini.Get_Float(Name(), "VoxelBarrelScale", VoxelBarrelScale);
		TurretChargeAnimRate = ini.Get_Int(Name(), "TurretChargeAnimRate", TurretChargeAnimRate);
		ChargedAnimTime = ini.Get_Float(Name(), "ChargedAnimTime", ChargedAnimTime);
		IsTurretAnimExclusive = ini.Get_Bool(Name(), "TurretAnimIsExclusive", IsTurretAnimExclusive);

		AuxSound1 = ini.Get_VocType(Name(), "DeploySound", AuxSound1);
		AuxSound2 = ini.Get_VocType(Name(), "UndeploySound", AuxSound2);
		BuildupSound = ini.Get_VocType(Name(), "BuildupSound", BuildupSound);
		PackupSound = ini.Get_VocType(Name(), "PackupSound", PackupSound);
		{
			// A line the announcer file does not list reads as none (gamemd's reader, 0x474FA0).
			char eva[100];
			if (ini.Get_String(Name(), "CaptureEvaEvent", "", eva, sizeof(eva)) > 0) {
				CaptureEvaEvent = Eva_Line(eva);
			}
		}
		IsConcentricRadialIndicator = ini.Get_Bool(Name(), "ConcentricRadialIndicator", IsConcentricRadialIndicator);
		CreateUnitSound = ini.Get_VocType(Name(), "CreateUnitSound", CreateUnitSound);
		ToBuild = ini.Get_RTTIType(Name(), "Factory", ToBuild);
		FreeUnit = ini.Get_Foot_Type(Name(), "FreeUnit", FreeUnit);
		IsHoverPad = ini.Get_Bool(Name(), "HoverPad", IsHoverPad);
		IsTemple = ini.Get_Bool(Name(), "IsTemple", IsTemple);
		IsPlug = ini.Get_Bool(Name(), "IsPlug", IsPlug);
		IsCanTogglePower = ini.Get_Bool(Name(), "TogglePower", IsCanTogglePower);
		IsCanUnitRepair = ini.Get_Bool(Name(), "UnitRepair", IsCanUnitRepair);
		IsUnitSell = ini.Get_Bool(Name(), "UnitSell", IsCanUnitRepair);
		IsEngineerRepairable = ini.Get_Bool(Name(), "EngineerRepairable", IsRepairable);
		if (ini.Is_Present(Name(), "MassSelectable")) {
			MassSelectable = ini.Get_Bool(Name(), "MassSelectable", false) ? 1 : 0;
		}
		IsPassable = ini.Get_Bool(Name(), "IsPassable", IsPassable);
		IsCanUnitReload = ini.Get_Bool(Name(), "UnitReload", IsCanUnitReload);
		IsOrePurifier = ini.Get_Bool(Name(), "OrePurifier", IsOrePurifier);
		InfantryGainSelfHeal = ini.Get_Int(Name(), "InfantryGainSelfHeal", InfantryGainSelfHeal);
		UnitsGainSelfHeal = ini.Get_Int(Name(), "UnitsGainSelfHeal", UnitsGainSelfHeal);
		IsSpySat = ini.Get_Bool(Name(), "SpySat", IsSpySat);
		IsCloning = ini.Get_Bool(Name(), "Cloning", IsCloning);
		IsCloningFacility = ini.Get_Bool(Name(), "CloningFacility", IsCloningFacility);
		IsGrinding = ini.Get_Bool(Name(), "Grinding", IsGrinding);
		IsReverseEngineersVictims = ini.Get_Bool(Name(), "ReverseEngineersVictims", IsReverseEngineersVictims);
		IsInfantryAbsorb = ini.Get_Bool(Name(), "InfantryAbsorb", IsInfantryAbsorb);
		IsSpyable = ini.Get_Bool(Name(), "Spyable", IsSpyable);
		IsUnitAbsorb = ini.Get_Bool(Name(), "UnitAbsorb", IsUnitAbsorb);
		if (ini.Is_Present(Name(), "Tunnel")) {
			TunnelIndex = TunnelNetworks::Find(Rule->TunnelTypes, ini.Get_String(Name(), "Tunnel").c_str());
		}
		int extra_power = ExtraPowerBonus;
		if (extra_power < 1) {
			extra_power = -ExtraPowerDrain;
		}
		extra_power = ini.Get_Int(Name(), "ExtraPower", extra_power);
		ExtraPowerBonus = extra_power;
		if (extra_power < 0) {
			ExtraPowerDrain = -extra_power;
			ExtraPowerBonus = 0;
		}
		IsFactoryPlant = ini.Get_Bool(Name(), "FactoryPlant", IsFactoryPlant);

		DamageFireOffsetCount = 0;
		for (int index = 0; index < 8; index++) {
			char key[32];
			char value[32];
			snprintf(key, sizeof(key), "DamageFireOffset%d", index);
			if (ArtINI.Get_String(Graphic_Name(), key, "", value, sizeof(value)) <= 0) {
				break;
			}
			int x = 0;
			int y = 0;
			sscanf(value, "%d,%d", &x, &y);
			DamageFireOffset[index] = Point2D(x, y);
			DamageFireOffsetCount = index + 1;
		}
		InfantryCostBonus = ini.Get_Float(Name(), "InfantryCostBonus", InfantryCostBonus);
		UnitsCostBonus = ini.Get_Float(Name(), "UnitsCostBonus", UnitsCostBonus);
		AircraftCostBonus = ini.Get_Float(Name(), "AircraftCostBonus", AircraftCostBonus);
		BuildingsCostBonus = ini.Get_Float(Name(), "BuildingsCostBonus", BuildingsCostBonus);
		DefensesCostBonus = ini.Get_Float(Name(), "DefensesCostBonus", DefensesCostBonus);
		IsDockUnload = ini.Get_Bool(Name(), "DockUnload", IsDockUnload);
		IsGate = ini.Get_Bool(Name(), "Gate", IsGate);
		SellTime = ini.Get_Double(Name(), "SellTime", SellTime);
		BuildupTime = ini.Get_Double(Name(), "BuildupTime", BuildupTime);
		if (ini.Is_Present(Name(), "GateUpSound")) {
			IsGateUpSoundSet = true;
			GateUpSound = ini.Get_VocType(Name(), "GateUpSound", GateUpSound);
		}
		if (ini.Is_Present(Name(), "GateDownSound")) {
			IsGateDownSoundSet = true;
			GateDownSound = ini.Get_VocType(Name(), "GateDownSound", GateDownSound);
		}
		IsSAM = ini.Get_Bool(Name(), "SAM", IsSAM);
		IsConstructionYard = ini.Get_Bool(Name(), "ConstructionYard", IsConstructionYard);
		IsNukeSilo = ini.Get_Bool(Name(), "NukeSilo", IsNukeSilo);
		IsRefinery = ini.Get_Bool(Name(), "Refinery", IsRefinery);
		IsRefineryUseStorage = ini.Get_Bool(Name(), "Refinery.UseStorage", IsRefineryUseStorage);
		HarvesterScanCorrection = ini.Get_Int(Name(), "Harvester.ScanCorrection", HarvesterScanCorrection);
		DegradePercentage = ini.Get_Float(Name(), "Degrade.Percentage", DegradePercentage);
		DegradeAmount = ini.Get_Int(Name(), "Degrade.Amount", DegradeAmount);
		IsFactoryOwnersPermanent = ini.Get_Bool(Name(), "FactoryOwners.Permanent", IsFactoryOwnersPermanent);
		PrismForwarding.Read(ini, Name());
		IsWeaponsFactory = ini.Get_Bool(Name(), "WeaponsFactory", IsWeaponsFactory);
		IsLaserFencePost = ini.Get_Bool(Name(), "LaserFencePost", IsLaserFencePost);
		IsLaserFence = ini.Get_Bool(Name(), "LaserFence", IsLaserFence);
		IsFirestormWall = ini.Get_Bool(Name(), "FirestormWall", IsFirestormWall);
		IsEngineFirestormWall = IsFirestormWall;
		IsFirestormWall = ini.Get_Bool(Name(), "Firestorm.Wall", IsFirestormWall);
		IsHospital = ini.Get_Bool(Name(), "Hospital", IsHospital);
		IsArmory = ini.Get_Bool(Name(), "Armory", IsArmory);
		IsGDIBarracks = ini.Get_Bool(Name(), "GDIBarracks", IsGDIBarracks);
		IsNODBarracks = ini.Get_Bool(Name(), "NODBarracks", IsNODBarracks);
		IsYuriBarracks = ini.Get_Bool(Name(), "YuriBarracks", IsYuriBarracks);
		RefinerySmokeFrames = ini.Get_Int(Name(), "RefinerySmokeFrames", RefinerySmokeFrames);
		{
			char text[128];
			// A line the announcer file does not list reads as none, as CaptureEvaEvent does.
			if (ini.Get_String(Name(), "LostEvaEvent", "", text, sizeof(text)) > 0) {
				LostEvaEvent = Eva_Line(text);
			}
			if (ini.Get_String(Name(), "Message.Capture", "", text, sizeof(text)) > 0) {
				MessageCapture = text;
			}
			if (ini.Get_String(Name(), "Message.Lost", "", text, sizeof(text)) > 0) {
				MessageLost = text;
			}
			if (ini.Get_String(Name(), "Cursor.Spy", "", text, sizeof(text)) > 0) {
				CursorSpy = text;
			}
			IsSpyEffectCustom = ini.Get_Bool(Name(), "SpyEffect.Custom", IsSpyEffectCustom);
			IsSpyResetRadar = ini.Get_Bool(Name(), "SpyEffect.ResetRadar", IsSpyResetRadar);
			IsSpyRevealRadar = ini.Get_Bool(Name(), "SpyEffect.RevealRadar", IsSpyRevealRadar);
			IsSpyKeepRadar = ini.Get_Bool(Name(), "SpyEffect.KeepRadar", IsSpyKeepRadar);
			SpyPowerOutage = ini.Get_Int(Name(), "SpyEffect.PowerOutageDuration", SpyPowerOutage);
			SpyStolenMoneyPercentage = ini.Get_Float(Name(), "SpyEffect.StolenMoneyPercentage", SpyStolenMoneyPercentage);
			SpyStolenMoneyAmount = ini.Get_Int(Name(), "SpyEffect.StolenMoneyAmount", SpyStolenMoneyAmount);
			IsSpyResetSuperweapons = ini.Get_Bool(Name(), "SpyEffect.ResetSuperweapons", IsSpyResetSuperweapons);
			SpySabotageDelay = ini.Get_Int(Name(), "SpyEffect.SabotageDelay", SpySabotageDelay);
			SpySuperWeapon = ini.Get_SuperWeaponType(Name(), "SpyEffect.SuperWeapon", SpySuperWeapon);
			IsSpySuperWeaponPermanent = ini.Get_Bool(Name(), "SpyEffect.SuperWeaponPermanent", IsSpySuperWeaponPermanent);
			if (ini.Is_Present(Name(), "SpyEffect.StolenTechIndex")) {
				SpyStolenTechIndex.clear();
				for (std::string const & index : ObjectKeyRules::Split_List(ini.Get_String(Name(), "SpyEffect.StolenTechIndex"))) {
					SpyStolenTechIndex.push_back(atoi(index.c_str()));
				}
			}
			IsSpyUndoReverseEngineer = ini.Get_Bool(Name(), "SpyEffect.UndoReverseEngineer", IsSpyUndoReverseEngineer);
			IsSpyInfantryVeterancy = ini.Get_Bool(Name(), "SpyEffect.InfantryVeterancy", IsSpyInfantryVeterancy);
			IsSpyVehicleVeterancy = ini.Get_Bool(Name(), "SpyEffect.VehicleVeterancy", IsSpyVehicleVeterancy) || ini.Get_Bool(Name(), "SpyEffect.UnitVeterancy", false);
			IsSpyNavalVeterancy = ini.Get_Bool(Name(), "SpyEffect.NavalVeterancy", IsSpyNavalVeterancy);
			IsSpyAircraftVeterancy = ini.Get_Bool(Name(), "SpyEffect.AircraftVeterancy", IsSpyAircraftVeterancy);
			IsSpyBuildingVeterancy = ini.Get_Bool(Name(), "SpyEffect.BuildingVeterancy", IsSpyBuildingVeterancy);
			IsSpyRevealProduction = ini.Get_Bool(Name(), "SpyEffect.RevealProduction", IsSpyRevealProduction);
		}
		AcademyInfantryVeterancy = ini.Get_Float(Name(), "Academy.InfantryVeterancy", AcademyInfantryVeterancy);
		AcademyAircraftVeterancy = ini.Get_Float(Name(), "Academy.AircraftVeterancy", AcademyAircraftVeterancy);
		AcademyVehicleVeterancy = ini.Get_Float(Name(), "Academy.VehicleVeterancy", AcademyVehicleVeterancy);
		AcademyBuildingVeterancy = ini.Get_Float(Name(), "Academy.BuildingVeterancy", AcademyBuildingVeterancy);
		if (ini.Is_Present(Name(), "Academy.Types")) {
			AcademyTypes = ObjectKeyRules::Split_List(ini.Get_String(Name(), "Academy.Types"));
		}
		if (ini.Is_Present(Name(), "Academy.Ignore")) {
			AcademyIgnore = ObjectKeyRules::Split_List(ini.Get_String(Name(), "Academy.Ignore"));
		}
		IsEMPulseCannon = ini.Get_Bool(Name(), "EMPulseCannon", IsEMPulseCannon);
		IsChronoshiftVehicle = ini.Get_Bool(Name(), "Chronoshift.IsVehicle", IsChronoshiftVehicle);
		LightningRodModifier = (float)ini.Get_Float(Name(), "LightningRod.Modifier", LightningRodModifier);
		IsTickTank = ini.Get_Bool(Name(), "TickTank", IsTickTank);
		SuperWeapon = ini.Get_SuperWeaponType(Name(), "SuperWeapon", SuperWeapon);
		SuperWeapon2 = ini.Get_SuperWeaponType(Name(), "SuperWeapon2", SuperWeapon2);
		if (ini.Is_Present(Name(), "SuperWeapons")) {
			SuperWeaponList.Clear();
			for (std::string const & entry : SuperRules::Split_List(ini.Get_String(Name(), "SuperWeapons"))) {
				SuperWeaponType const found = SuperWeaponTypeClass::From_Name(entry.c_str());
				if (found != SUPER_NONE) {
					SuperWeaponList.Add(found);
				}
			}
		}
		IsCloakGenerator = ini.Get_Bool(Name(), "CloakGenerator", IsCloakGenerator);
		IsSensorArray = ini.Get_Bool(Name(), "SensorArray", IsSensorArray);
		IsBunker = ini.Get_Bool(Name(), "Bunker", IsBunker);
		NumberImpassableRows = ini.Get_Int(Name(), "NumberImpassableRows", NumberImpassableRows);
		PsychicDetectionRadius = ini.Get_Int(Name(), "PsychicDetectionRadius", PsychicDetectionRadius);
		IsEligibleForDelayKill = ini.Get_Bool(Name(), "EligibleForDelayKill", IsEligibleForDelayKill);
		IsOverpowerable = ini.Get_Bool(Name(), "Overpowerable", IsOverpowerable);
		IsClickRepairable = ini.Get_Bool(Name(), "ClickRepairable", IsClickRepairable);
		IsCrateBeneath = ini.Get_Bool(Name(), "CrateBeneath", IsCrateBeneath);
		IsCrateBeneathMoney = ini.Get_Bool(Name(), "CrateBeneathIsMoney", IsCrateBeneathMoney);
		IsLeaveRubble = ini.Get_Bool(Name(), "LeaveRubble", IsLeaveRubble);
		IsCanC4 = ini.Get_Bool(Name(), "CanC4", IsCanC4);
		WorkingSound = ini.Get_VocType(Name(), "WorkingSound", WorkingSound);
		NotWorkingSound = ini.Get_VocType(Name(), "NotWorkingSound", NotWorkingSound);
		CloakRadiusInCells = ini.Get_Int(Name(), "CloakRadiusInCells", CloakRadiusInCells);

		LightVisibility = ini.Get_Int(Name(), "LightVisibility", LightVisibility);
		// Eight compass steps from 0 (north) clockwise; gamemd keeps step * 32 (BuildingTypeClass::Read_INI, 0x45FE50).
		DeployFacing = Dir256((ini.Get_Int(Name(), "DeployFacing", DeployFacing >> 5) << 5) & DIR_MAX);
		LightIntensity = (ini.Get_Float(Name(), "LightIntensity", LightIntensity / NORMAL_LIGHT) * (double)NORMAL_LIGHT) + 0.1;
		LightRedTint = (ini.Get_Float(Name(), "LightRedTint", LightRedTint / NORMAL_LIGHT) * (double)NORMAL_LIGHT) + 0.1;
		LightGreenTint = (ini.Get_Float(Name(), "LightGreenTint", LightGreenTint / NORMAL_LIGHT) * (double)NORMAL_LIGHT) + 0.1;
		LightBlueTint = (ini.Get_Float(Name(), "LightBlueTint", LightBlueTint / NORMAL_LIGHT) * (double)NORMAL_LIGHT) + 0.1;
		GateCloseDelay = ini.Get_Float(Name(), "GateCloseDelay", GateCloseDelay);

		IsInvisibleInGame = ini.Get_Bool(Name(), "InvisibleInGame", IsInvisibleInGame);
		if (IsInvisibleInGame) {
			IsInvisible = true;
			IsRadarVisible = false;
		}

		ini.Get_String(Name(), "PowersUpBuilding", PowersUpBuilding);
		PowersUpToLevel = ini.Get_Int(Name(), "PowersUpToLevel", PowersUpToLevel);

		IsBridgeRepairHut = ini.Get_Bool(Name(), "BridgeRepairHut", IsBridgeRepairHut);
		IsHasStupidGuardMode = ini.Get_Bool(Name(), "HasStupidGuardMode", IsHasStupidGuardMode);
		IsCanPlaceAnywhere = ini.Get_Bool(Name(), "PlaceAnywhere", IsCanPlaceAnywhere);
		IsICBMLauncher = ini.Get_Bool(Name(), "ICBMLauncher", IsICBMLauncher);
		IsArtillary = ini.Get_Bool(Name(), "Artillary", IsArtillary);
		TargetCoordOffset = ini.Get_Point(Name(), "TargetCoordOffset", Point3D(TargetCoordOffset));

		if (ini.Is_Present(Name(), "ExitCoord")) {
			ExitCoordinate = ini.Get_Point(Name(), "ExitCoord", Point3D(ExitCoordinate));
			IsExitCoordSet = true;
		}

		CanAIBuildThis = ini.Get_Bool(Name(), "AIBuildThis", CanAIBuildThis);
		AIBuildCounts = ini.Get_IntList(Name(), "AIBuildCounts", AIBuildCounts);
		AIExtraCounts = ini.Get_IntList(Name(), "AIExtraCounts", AIExtraCounts);
		IsAIInnerBase = ini.Get_Bool(Name(), "AIInnerBase", IsCloakGenerator);
		if (ini.Is_Present(Name(), "AIBaseNormal")) {
			AIBaseNormal = ini.Get_Bool(Name(), "AIBaseNormal", false) ? 1 : 0;
		}
		IsBaseDefense = ini.Get_Bool(Name(), "IsBaseDefense", IsBaseDefense);
		IsSortCameoAsBaseDefense = ini.Get_Bool(Name(), "SortCameoAsBaseDefense", IsBaseDefense);
		IsThreatRatingNode = ini.Get_Bool(Name(), "IsThreatRatingNode", IsThreatRatingNode);

		ProduceCashStartup = ini.Get_Int(Name(), "ProduceCashStartup", ProduceCashStartup);
		IsProduceCashStartupOneTime = ini.Get_Bool(Name(), "ProduceCashStartupOneTime", IsProduceCashStartupOneTime);
		ProduceCashAmount = ini.Get_Int(Name(), "ProduceCashAmount", ProduceCashAmount);
		ProduceCashDelay = ini.Get_Int(Name(), "ProduceCashDelay", ProduceCashDelay);
		ProduceCashBudget = ini.Get_Int(Name(), "ProduceCashBudget", ProduceCashBudget);
		IsProduceCashResetOnCapture = ini.Get_Bool(Name(), "ProduceCashResetOnCapture", IsProduceCashResetOnCapture);
		IsProduceCashDisplay = ini.Get_Bool(Name(), "ProduceCashDisplay", IsProduceCashDisplay);
		DisplayIncome.Read(ini, Name(), "DisplayIncome");
		if (ini.Is_Present(Name(), "DisplayIncome.Delay")) {
			DisplayIncomeDelay = std::max(1, ini.Get_Int(Name(), "DisplayIncome.Delay", DisplayIncomeDelay));
		}
		IsSecretLab = ini.Get_Bool(Name(), "SecretLab", IsSecretLab);
		SecretInfantry = TGet_Class(ini, Name(), "SecretInfantry", SecretInfantry);
		SecretUnit = TGet_Class(ini, Name(), "SecretUnit", SecretUnit);
		SecretBuilding = TGet_Class(ini, Name(), "SecretBuilding", SecretBuilding);
		if (ini.Is_Present(Name(), "SecretLab.PossibleBoons")) {
			SecretLabPossibleBoons = ObjectKeyRules::Split_List(ini.Get_String(Name(), "SecretLab.PossibleBoons"));
		}
		IsSecretLabGenerateOnCapture = ini.Get_Bool(Name(), "SecretLab.GenerateOnCapture", IsSecretLabGenerateOnCapture);
		RubbleDestroyed = TGet_Class(ini, Name(), "Rubble.Destroyed", RubbleDestroyed);
		IsRubbleDestroyedRemove = ini.Get_Bool(Name(), "Rubble.Destroyed.Remove", IsRubbleDestroyedRemove);
		{
			char owner[16];
			if (ini.Get_String(Name(), "Rubble.Destroyed.Owner", "", owner, sizeof(owner)) > 0) {
				static char const * const names[] = {"default", "civilian", "special", "neutral"};
				for (int index = 0; index < ARRAY_SIZE(names); index++) {
					if (stricmp(owner, names[index]) == 0) {
						RubbleDestroyedOwner = index;
					}
				}
			}
		}
		RubbleDestroyedStrength = ini.Get_Int(Name(), "Rubble.Destroyed.Strength", RubbleDestroyedStrength);
		RubbleDestroyedAnim = TGet_Class(ini, Name(), "Rubble.Destroyed.Anim", RubbleDestroyedAnim);

		Rotation = IsTurretEquipped ? 32 : 1;

		Power = ini.Get_Int(Name(), "Power", (Power > 0) ? Power : -Drain);
		if (Power < 0) {
			Drain = -Power;
			Power = 0;
		} else {
			Drain = 0;
		}

		ZHeight = ArtINI.Get_Int(Graphic_Name(), "Height", ZHeight);
		if (NumberOfDocks > (int)DockingOffsets.size()) {
			DockingOffsets.resize(NumberOfDocks, TPoint3D<int>(0, 0, 0));
		}
		for (int dock = 0; dock < NumberOfDocks; dock++) {
			char entry[32];
			std::snprintf(entry, sizeof(entry), "DockingOffset%d", dock);
			DockingOffsets[dock] = ArtINI.Get_Point(Graphic_Name(), entry, DockingOffsets[dock]);
		}
		if (ArtINI.Is_Present(Graphic_Name(), "DockUnloadCell")) {
			DockUnloadCell = ArtINI.Get_Point(Graphic_Name(), "DockUnloadCell", TPoint2D<int>(3, 1));
			IsDockUnloadCellSet = true;
		}
		DockUnloadFacing = ArtINI.Get_Int(Graphic_Name(), "DockUnloadFacing", DockUnloadFacing);
		DelayedFireDelay = ArtINI.Get_Int(Graphic_Name(), "DelayedFireDelay", DelayedFireDelay);
		IsAnimDelayedFire = ArtINI.Get_Bool(Graphic_Name(), "IsAnimDelayedFire", IsAnimDelayedFire);
		IsRecoilless = ArtINI.Get_Bool(Graphic_Name(), "Recoilless", IsRecoilless);
		IsFlat = ArtINI.Get_Bool(Graphic_Name(), "Flat", IsFlat);
		OccupyHeight = ArtINI.Get_Int(Graphic_Name(), "OccupyHeight", OccupyHeight);

		// CanHideThings is read from the art section named after the type, not its image (BuildingTypeClass::LoadFromINI, 0x45FE50).
		IsCanHideThings = ArtINI.Get_Bool(Name(), "CanHideThings", IsCanHideThings);
		for (int i = 0; i < ARRAY_SIZE(AddOccupy); i++) {
			char entry[32];
			std::snprintf(entry, sizeof(entry), "AddOccupy%d", i + 1);
			AddOccupy[i] = ArtINI.Get_Point(Graphic_Name(), entry, Point2D(0xFFFF, 0xFFFF));
			std::snprintf(entry, sizeof(entry), "RemoveOccupy%d", i + 1);
			RemoveOccupy[i] = ArtINI.Get_Point(Graphic_Name(), entry, Point2D(0xFFFF, 0xFFFF));
		}
		IsSiloDamage = ArtINI.Get_Bool(Graphic_Name(), "SiloDamage", IsSiloDamage);
		IsHasChargeAnim = ArtINI.Get_Bool(Graphic_Name(), "ChargeAnim", IsHasChargeAnim);
		ToOverlay = TGet_Class(ArtINI, Graphic_Name(), "ToOverlay", ToOverlay);

		Size = ArtINI.Get_BSizeType(Graphic_Name(), "Foundation", Size);
		BSizeType size = ArtINI.Get_BSizeType(Name(), "Foundation", Size);
		if (size != BSIZE_FIRST) {
			Size = size;
		}
		if (Is_Custom_Foundation_Text(ArtINI.Get_String(Name(), "Foundation"))) {
			Read_Custom_Foundation(ArtINI, Name());
		} else if (Is_Custom_Foundation_Text(ArtINI.Get_String(Graphic_Name(), "Foundation"))) {
			Read_Custom_Foundation(ArtINI, Graphic_Name());
		} else if (ArtINI.Is_Present(Graphic_Name(), "Foundation") || ArtINI.Is_Present(Name(), "Foundation")) {
			Clear_Custom_Foundation();
		}

		// A weapons factory with no ExitCoord from any INI releases at the offset gamemd's GetCoords gives (0x447AC0), as GetExitCoords (0x44F640) falls back to it.
		if (IsWeaponsFactory && !IsExitCoordSet) {
			ExitCoordinate = Default_Exit_Coord();
		}

		MidPoint = ArtINI.Get_Int(Graphic_Name(), "MidPoint", MidPoint);
		DoorStages = ArtINI.Get_Int(Graphic_Name(), "DoorStages", DoorStages);
		IsDamagedDoor = ArtINI.Get_Bool(Graphic_Name(), "DamagedDoor", IsDamagedDoor);
		IsTerrainPalette = ArtINI.Get_Bool(Graphic_Name(), "TerrainPalette", IsTerrainPalette);
		GateStages = ArtINI.Get_Int(Graphic_Name(), "GateStages", GateStages);
		PrimaryFirePixelOffset = ArtINI.Get_Point(Graphic_Name(), "PrimaryFirePixelOffset", PrimaryFirePixelOffset);
		if (MaxNumberOccupants > 0) MuzzleFlash[0] = ArtINI.Get_Point(Graphic_Name(), "MuzzleFlash0", MuzzleFlash[0]);
		if (MaxNumberOccupants > 1) MuzzleFlash[1] = ArtINI.Get_Point(Graphic_Name(), "MuzzleFlash1", MuzzleFlash[1]);
		if (MaxNumberOccupants > 2) MuzzleFlash[2] = ArtINI.Get_Point(Graphic_Name(), "MuzzleFlash2", MuzzleFlash[2]);
		if (MaxNumberOccupants > 3) MuzzleFlash[3] = ArtINI.Get_Point(Graphic_Name(), "MuzzleFlash3", MuzzleFlash[3]);
		if (MaxNumberOccupants > 4) MuzzleFlash[4] = ArtINI.Get_Point(Graphic_Name(), "MuzzleFlash4", MuzzleFlash[4]);
		if (MaxNumberOccupants > 5) MuzzleFlash[5] = ArtINI.Get_Point(Graphic_Name(), "MuzzleFlash5", MuzzleFlash[5]);
		if (MaxNumberOccupants > 6) MuzzleFlash[6] = ArtINI.Get_Point(Graphic_Name(), "MuzzleFlash6", MuzzleFlash[6]);
		if (MaxNumberOccupants > 7) MuzzleFlash[7] = ArtINI.Get_Point(Graphic_Name(), "MuzzleFlash7", MuzzleFlash[7]);
		if (MaxNumberOccupants > 8) MuzzleFlash[8] = ArtINI.Get_Point(Graphic_Name(), "MuzzleFlash8", MuzzleFlash[8]);
		if (MaxNumberOccupants > 9) MuzzleFlash[9] = ArtINI.Get_Point(Graphic_Name(), "MuzzleFlash9", MuzzleFlash[9]);
		SecondaryFirePixelOffset = ArtINI.Get_Point(Graphic_Name(), "SecondaryFirePixelOffset", SecondaryFirePixelOffset);
		IsPrimaryFireDualOffset = ArtINI.Get_Bool(Graphic_Name(), "PrimaryFireDualOffset", IsPrimaryFireDualOffset);
		QueueingCell = ArtINI.Get_Point(Graphic_Name(), "QueueingCell", QueueingCell);
		IsExtraDamageStage = ArtINI.Get_Bool(Graphic_Name(), "ExtraDamageStage", IsExtraDamageStage);
		SpecialZOverlayZAdjust = ArtINI.Get_Int(Graphic_Name(), "SpecialZOverlayZAdjust", SpecialZOverlayZAdjust);
		NormalZAdjust = ArtINI.Get_Int(Graphic_Name(), "NormalZAdjust", NormalZAdjust);
		ZShapePointMove = ArtINI.Get_Point(Graphic_Name(), "ZShapePointMove", ZShapePointMove);
		ExtraLight = ArtINI.Get_Int(Graphic_Name(), "ExtraLight", ExtraLight);
		IsDemandLoad = ArtINI.Get_Bool(Graphic_Name(), "DemandLoad", IsDemandLoad);
		IsDemandLoadBuildup = ArtINI.Get_Bool(Graphic_Name(), "DemandLoadBuildup", IsDemandLoadBuildup);
		IsFreeBuildup = ArtINI.Get_Bool(Graphic_Name(), "FreeBuildup", IsFreeBuildup);
		if (IsDemandLoad) {
			ImageData = NULL;
		}
		if (IsDemandLoadBuildup) {
			BuildupData = NULL;
		}

		Attach_Foundation_Lists();

		/*
		 * Graphics.
		 */
		ArtINI.Get_String(Graphic_Name(), "Buildup", BuildupFilename);

		BuildingTypeClass::Fetch_Building_Normal_Image(Scen->Theater);

		char defvalue[64];
		char animcontrol[64];

		/*
		 * Animation controls.
		 */
		sprintf(defvalue, "%d,%d,%d", Anims[BSTATE_IDLE].Start, Anims[BSTATE_IDLE].Count, Anims[BSTATE_IDLE].Rate);
		if (ArtINI.Get_String(Graphic_Name(), "AnimIdle", defvalue, animcontrol, sizeof(animcontrol)) > 0) {
			sscanf(animcontrol, "%d,%d,%d", &Anims[BSTATE_IDLE].Start, &Anims[BSTATE_IDLE].Count, &Anims[BSTATE_IDLE].Rate);
		}

		sprintf(defvalue, "%d,%d,%d", Anims[BSTATE_ACTIVE].Start, Anims[BSTATE_ACTIVE].Count, Anims[BSTATE_ACTIVE].Rate);
		if (ArtINI.Get_String(Graphic_Name(), "AnimActive", defvalue, animcontrol, sizeof(animcontrol)) > 0) {
			sscanf(animcontrol, "%d,%d,%d", &Anims[BSTATE_ACTIVE].Start, &Anims[BSTATE_ACTIVE].Count, &Anims[BSTATE_ACTIVE].Rate);
		}

		sprintf(defvalue, "%d,%d,%d", Anims[BSTATE_AUX1].Start, Anims[BSTATE_AUX1].Count, Anims[BSTATE_AUX1].Rate);
		if (ArtINI.Get_String(Graphic_Name(), "AnimAux1", defvalue, animcontrol, sizeof(animcontrol)) > 0) {
			sscanf(animcontrol, "%d,%d,%d", &Anims[BSTATE_AUX1].Start, &Anims[BSTATE_AUX1].Count, &Anims[BSTATE_AUX1].Rate);
		}

		sprintf(defvalue, "%d,%d,%d", Anims[BSTATE_AUX2].Start, Anims[BSTATE_AUX2].Count, Anims[BSTATE_AUX2].Rate);
		if (ArtINI.Get_String(Graphic_Name(), "AnimAux2", defvalue, animcontrol, sizeof(animcontrol)) > 0) {
			sscanf(animcontrol, "%d,%d,%d", &Anims[BSTATE_AUX2].Start, &Anims[BSTATE_AUX2].Count, &Anims[BSTATE_AUX2].Rate);
		}

		/*
		 * The animation slots, in the order BuildingTypeClass::Read_INI (0x45FE50 in gamemd) reads
		 * them. A slot's damaged and garrisoned forms fall back to its normal animation, and the
		 * placement and power settings are read only for a slot that names some animation.
		 */
		/// ActiveAnim
		ArtINI.Get_String(Graphic_Name(), "ActiveAnim", "", buffer, sizeof(AnimData[BANIM_ACTIVE_ONE].Anim));
		if (strlen(buffer)) {
			strcpy(AnimData[BANIM_ACTIVE_ONE].Anim, buffer);
		}
		ArtINI.Get_String(Graphic_Name(), "ActiveAnimDamaged", "", buffer, sizeof(AnimData[BANIM_ACTIVE_ONE].AnimDamaged));
		if (strlen(buffer)) {
			strcpy(AnimData[BANIM_ACTIVE_ONE].AnimDamaged, buffer);
		}
		if (!strlen(AnimData[BANIM_ACTIVE_ONE].AnimDamaged)) {
			strcpy(AnimData[BANIM_ACTIVE_ONE].AnimDamaged, AnimData[BANIM_ACTIVE_ONE].Anim);
		}
		ArtINI.Get_String(Graphic_Name(), "ActiveAnimGarrisoned", "", buffer, sizeof(AnimData[BANIM_ACTIVE_ONE].AnimGarrisoned));
		if (strlen(buffer)) {
			strcpy(AnimData[BANIM_ACTIVE_ONE].AnimGarrisoned, buffer);
		}
		if (!strlen(AnimData[BANIM_ACTIVE_ONE].AnimGarrisoned)) {
			strcpy(AnimData[BANIM_ACTIVE_ONE].AnimGarrisoned, AnimData[BANIM_ACTIVE_ONE].Anim);
		}
		if (strlen(AnimData[BANIM_ACTIVE_ONE].Anim) || strlen(AnimData[BANIM_ACTIVE_ONE].AnimDamaged) || strlen(AnimData[BANIM_ACTIVE_ONE].AnimGarrisoned)) {
			AnimData[BANIM_ACTIVE_ONE].Location.X = ArtINI.Get_Int(Graphic_Name(), "ActiveAnimX", AnimData[BANIM_ACTIVE_ONE].Location.X);
			AnimData[BANIM_ACTIVE_ONE].Location.Y = ArtINI.Get_Int(Graphic_Name(), "ActiveAnimY", AnimData[BANIM_ACTIVE_ONE].Location.Y);
			AnimData[BANIM_ACTIVE_ONE].ZAdjust = ArtINI.Get_Int(Graphic_Name(), "ActiveAnimZAdjust", AnimData[BANIM_ACTIVE_ONE].ZAdjust);
			AnimData[BANIM_ACTIVE_ONE].YSort = ArtINI.Get_Int(Graphic_Name(), "ActiveAnimYSort", AnimData[BANIM_ACTIVE_ONE].YSort);
			AnimData[BANIM_ACTIVE_ONE].Powered = ArtINI.Get_Bool(Graphic_Name(), "ActiveAnimPowered", AnimData[BANIM_ACTIVE_ONE].Powered);
			AnimData[BANIM_ACTIVE_ONE].PoweredLight = ArtINI.Get_Bool(Graphic_Name(), "ActiveAnimPoweredLight", AnimData[BANIM_ACTIVE_ONE].PoweredLight);
			AnimData[BANIM_ACTIVE_ONE].PoweredEffect = ArtINI.Get_Bool(Graphic_Name(), "ActiveAnimPoweredEffect", AnimData[BANIM_ACTIVE_ONE].PoweredEffect);
			AnimData[BANIM_ACTIVE_ONE].PoweredSpecial = ArtINI.Get_Bool(Graphic_Name(), "ActiveAnimPoweredSpecial", AnimData[BANIM_ACTIVE_ONE].PoweredSpecial);
		}

		/// ActiveAnimTwo
		ArtINI.Get_String(Graphic_Name(), "ActiveAnimTwo", "", buffer, sizeof(AnimData[BANIM_ACTIVE_TWO].Anim));
		if (strlen(buffer)) {
			strcpy(AnimData[BANIM_ACTIVE_TWO].Anim, buffer);
		}
		ArtINI.Get_String(Graphic_Name(), "ActiveAnimTwoDamaged", "", buffer, sizeof(AnimData[BANIM_ACTIVE_TWO].AnimDamaged));
		if (strlen(buffer)) {
			strcpy(AnimData[BANIM_ACTIVE_TWO].AnimDamaged, buffer);
		}
		if (!strlen(AnimData[BANIM_ACTIVE_TWO].AnimDamaged)) {
			strcpy(AnimData[BANIM_ACTIVE_TWO].AnimDamaged, AnimData[BANIM_ACTIVE_TWO].Anim);
		}
		ArtINI.Get_String(Graphic_Name(), "ActiveAnimTwoGarrisoned", "", buffer, sizeof(AnimData[BANIM_ACTIVE_TWO].AnimGarrisoned));
		if (strlen(buffer)) {
			strcpy(AnimData[BANIM_ACTIVE_TWO].AnimGarrisoned, buffer);
		}
		if (!strlen(AnimData[BANIM_ACTIVE_TWO].AnimGarrisoned)) {
			strcpy(AnimData[BANIM_ACTIVE_TWO].AnimGarrisoned, AnimData[BANIM_ACTIVE_TWO].Anim);
		}
		if (strlen(AnimData[BANIM_ACTIVE_TWO].Anim) || strlen(AnimData[BANIM_ACTIVE_TWO].AnimDamaged) || strlen(AnimData[BANIM_ACTIVE_TWO].AnimGarrisoned)) {
			AnimData[BANIM_ACTIVE_TWO].Location.X = ArtINI.Get_Int(Graphic_Name(), "ActiveAnimTwoX", AnimData[BANIM_ACTIVE_TWO].Location.X);
			AnimData[BANIM_ACTIVE_TWO].Location.Y = ArtINI.Get_Int(Graphic_Name(), "ActiveAnimTwoY", AnimData[BANIM_ACTIVE_TWO].Location.Y);
			AnimData[BANIM_ACTIVE_TWO].ZAdjust = ArtINI.Get_Int(Graphic_Name(), "ActiveAnimTwoZAdjust", AnimData[BANIM_ACTIVE_TWO].ZAdjust);
			AnimData[BANIM_ACTIVE_TWO].YSort = ArtINI.Get_Int(Graphic_Name(), "ActiveAnimTwoYSort", AnimData[BANIM_ACTIVE_TWO].YSort);
			AnimData[BANIM_ACTIVE_TWO].Powered = ArtINI.Get_Bool(Graphic_Name(), "ActiveAnimTwoPowered", AnimData[BANIM_ACTIVE_TWO].Powered);
			AnimData[BANIM_ACTIVE_TWO].PoweredLight = ArtINI.Get_Bool(Graphic_Name(), "ActiveAnimTwoPoweredLight", AnimData[BANIM_ACTIVE_TWO].PoweredLight);
			AnimData[BANIM_ACTIVE_TWO].PoweredEffect = ArtINI.Get_Bool(Graphic_Name(), "ActiveAnimTwoPoweredEffect", AnimData[BANIM_ACTIVE_TWO].PoweredEffect);
			AnimData[BANIM_ACTIVE_TWO].PoweredSpecial = ArtINI.Get_Bool(Graphic_Name(), "ActiveAnimTwoPoweredSpecial", AnimData[BANIM_ACTIVE_TWO].PoweredSpecial);
		}

		/// ActiveAnimThree
		ArtINI.Get_String(Graphic_Name(), "ActiveAnimThree", "", buffer, sizeof(AnimData[BANIM_ACTIVE_THREE].Anim));
		if (strlen(buffer)) {
			strcpy(AnimData[BANIM_ACTIVE_THREE].Anim, buffer);
		}
		ArtINI.Get_String(Graphic_Name(), "ActiveAnimThreeDamaged", "", buffer, sizeof(AnimData[BANIM_ACTIVE_THREE].AnimDamaged));
		if (strlen(buffer)) {
			strcpy(AnimData[BANIM_ACTIVE_THREE].AnimDamaged, buffer);
		}
		if (!strlen(AnimData[BANIM_ACTIVE_THREE].AnimDamaged)) {
			strcpy(AnimData[BANIM_ACTIVE_THREE].AnimDamaged, AnimData[BANIM_ACTIVE_THREE].Anim);
		}
		ArtINI.Get_String(Graphic_Name(), "ActiveAnimThreeGarrisoned", "", buffer, sizeof(AnimData[BANIM_ACTIVE_THREE].AnimGarrisoned));
		if (strlen(buffer)) {
			strcpy(AnimData[BANIM_ACTIVE_THREE].AnimGarrisoned, buffer);
		}
		if (!strlen(AnimData[BANIM_ACTIVE_THREE].AnimGarrisoned)) {
			strcpy(AnimData[BANIM_ACTIVE_THREE].AnimGarrisoned, AnimData[BANIM_ACTIVE_THREE].Anim);
		}
		if (strlen(AnimData[BANIM_ACTIVE_THREE].Anim) || strlen(AnimData[BANIM_ACTIVE_THREE].AnimDamaged) || strlen(AnimData[BANIM_ACTIVE_THREE].AnimGarrisoned)) {
			AnimData[BANIM_ACTIVE_THREE].Location.X = ArtINI.Get_Int(Graphic_Name(), "ActiveAnimThreeX", AnimData[BANIM_ACTIVE_THREE].Location.X);
			AnimData[BANIM_ACTIVE_THREE].Location.Y = ArtINI.Get_Int(Graphic_Name(), "ActiveAnimThreeY", AnimData[BANIM_ACTIVE_THREE].Location.Y);
			AnimData[BANIM_ACTIVE_THREE].ZAdjust = ArtINI.Get_Int(Graphic_Name(), "ActiveAnimThreeZAdjust", AnimData[BANIM_ACTIVE_THREE].ZAdjust);
			AnimData[BANIM_ACTIVE_THREE].YSort = ArtINI.Get_Int(Graphic_Name(), "ActiveAnimThreeYSort", AnimData[BANIM_ACTIVE_THREE].YSort);
			AnimData[BANIM_ACTIVE_THREE].Powered = ArtINI.Get_Bool(Graphic_Name(), "ActiveAnimThreePowered", AnimData[BANIM_ACTIVE_THREE].Powered);
			AnimData[BANIM_ACTIVE_THREE].PoweredLight = ArtINI.Get_Bool(Graphic_Name(), "ActiveAnimThreePoweredLight", AnimData[BANIM_ACTIVE_THREE].PoweredLight);
			AnimData[BANIM_ACTIVE_THREE].PoweredEffect = ArtINI.Get_Bool(Graphic_Name(), "ActiveAnimThreePoweredEffect", AnimData[BANIM_ACTIVE_THREE].PoweredEffect);
			AnimData[BANIM_ACTIVE_THREE].PoweredSpecial = ArtINI.Get_Bool(Graphic_Name(), "ActiveAnimThreePoweredSpecial", AnimData[BANIM_ACTIVE_THREE].PoweredSpecial);
		}

		/// ActiveAnimFour
		ArtINI.Get_String(Graphic_Name(), "ActiveAnimFour", "", buffer, sizeof(AnimData[BANIM_ACTIVE_FOUR].Anim));
		if (strlen(buffer)) {
			strcpy(AnimData[BANIM_ACTIVE_FOUR].Anim, buffer);
		}
		ArtINI.Get_String(Graphic_Name(), "ActiveAnimFourDamaged", "", buffer, sizeof(AnimData[BANIM_ACTIVE_FOUR].AnimDamaged));
		if (strlen(buffer)) {
			strcpy(AnimData[BANIM_ACTIVE_FOUR].AnimDamaged, buffer);
		}
		if (!strlen(AnimData[BANIM_ACTIVE_FOUR].AnimDamaged)) {
			strcpy(AnimData[BANIM_ACTIVE_FOUR].AnimDamaged, AnimData[BANIM_ACTIVE_FOUR].Anim);
		}
		ArtINI.Get_String(Graphic_Name(), "ActiveAnimFourGarrisoned", "", buffer, sizeof(AnimData[BANIM_ACTIVE_FOUR].AnimGarrisoned));
		if (strlen(buffer)) {
			strcpy(AnimData[BANIM_ACTIVE_FOUR].AnimGarrisoned, buffer);
		}
		if (!strlen(AnimData[BANIM_ACTIVE_FOUR].AnimGarrisoned)) {
			strcpy(AnimData[BANIM_ACTIVE_FOUR].AnimGarrisoned, AnimData[BANIM_ACTIVE_FOUR].Anim);
		}
		if (strlen(AnimData[BANIM_ACTIVE_FOUR].Anim) || strlen(AnimData[BANIM_ACTIVE_FOUR].AnimDamaged) || strlen(AnimData[BANIM_ACTIVE_FOUR].AnimGarrisoned)) {
			AnimData[BANIM_ACTIVE_FOUR].Location.X = ArtINI.Get_Int(Graphic_Name(), "ActiveAnimFourX", AnimData[BANIM_ACTIVE_FOUR].Location.X);
			AnimData[BANIM_ACTIVE_FOUR].Location.Y = ArtINI.Get_Int(Graphic_Name(), "ActiveAnimFourY", AnimData[BANIM_ACTIVE_FOUR].Location.Y);
			AnimData[BANIM_ACTIVE_FOUR].ZAdjust = ArtINI.Get_Int(Graphic_Name(), "ActiveAnimFourZAdjust", AnimData[BANIM_ACTIVE_FOUR].ZAdjust);
			AnimData[BANIM_ACTIVE_FOUR].YSort = ArtINI.Get_Int(Graphic_Name(), "ActiveAnimFourYSort", AnimData[BANIM_ACTIVE_FOUR].YSort);
			AnimData[BANIM_ACTIVE_FOUR].Powered = ArtINI.Get_Bool(Graphic_Name(), "ActiveAnimFourPowered", AnimData[BANIM_ACTIVE_FOUR].Powered);
			AnimData[BANIM_ACTIVE_FOUR].PoweredLight = ArtINI.Get_Bool(Graphic_Name(), "ActiveAnimFourPoweredLight", AnimData[BANIM_ACTIVE_FOUR].PoweredLight);
			AnimData[BANIM_ACTIVE_FOUR].PoweredEffect = ArtINI.Get_Bool(Graphic_Name(), "ActiveAnimFourPoweredEffect", AnimData[BANIM_ACTIVE_FOUR].PoweredEffect);
			AnimData[BANIM_ACTIVE_FOUR].PoweredSpecial = ArtINI.Get_Bool(Graphic_Name(), "ActiveAnimFourPoweredSpecial", AnimData[BANIM_ACTIVE_FOUR].PoweredSpecial);
		}

		/// SuperAnim
		ArtINI.Get_String(Graphic_Name(), "SuperAnim", "", buffer, sizeof(AnimData[BANIM_SUPER_ONE].Anim));
		if (strlen(buffer)) {
			strcpy(AnimData[BANIM_SUPER_ONE].Anim, buffer);
		}
		ArtINI.Get_String(Graphic_Name(), "SuperAnimDamaged", "", buffer, sizeof(AnimData[BANIM_SUPER_ONE].AnimDamaged));
		if (strlen(buffer)) {
			strcpy(AnimData[BANIM_SUPER_ONE].AnimDamaged, buffer);
		}
		if (!strlen(AnimData[BANIM_SUPER_ONE].AnimDamaged)) {
			strcpy(AnimData[BANIM_SUPER_ONE].AnimDamaged, AnimData[BANIM_SUPER_ONE].Anim);
		}
		ArtINI.Get_String(Graphic_Name(), "SuperAnimGarrisoned", "", buffer, sizeof(AnimData[BANIM_SUPER_ONE].AnimGarrisoned));
		if (strlen(buffer)) {
			strcpy(AnimData[BANIM_SUPER_ONE].AnimGarrisoned, buffer);
		}
		if (!strlen(AnimData[BANIM_SUPER_ONE].AnimGarrisoned)) {
			strcpy(AnimData[BANIM_SUPER_ONE].AnimGarrisoned, AnimData[BANIM_SUPER_ONE].Anim);
		}
		if (strlen(AnimData[BANIM_SUPER_ONE].Anim) || strlen(AnimData[BANIM_SUPER_ONE].AnimDamaged) || strlen(AnimData[BANIM_SUPER_ONE].AnimGarrisoned)) {
			AnimData[BANIM_SUPER_ONE].Location.X = ArtINI.Get_Int(Graphic_Name(), "SuperAnimX", AnimData[BANIM_SUPER_ONE].Location.X);
			AnimData[BANIM_SUPER_ONE].Location.Y = ArtINI.Get_Int(Graphic_Name(), "SuperAnimY", AnimData[BANIM_SUPER_ONE].Location.Y);
			AnimData[BANIM_SUPER_ONE].ZAdjust = ArtINI.Get_Int(Graphic_Name(), "SuperAnimZAdjust", AnimData[BANIM_SUPER_ONE].ZAdjust);
			AnimData[BANIM_SUPER_ONE].YSort = ArtINI.Get_Int(Graphic_Name(), "SuperAnimYSort", AnimData[BANIM_SUPER_ONE].YSort);
			AnimData[BANIM_SUPER_ONE].Powered = ArtINI.Get_Bool(Graphic_Name(), "SuperAnimPowered", AnimData[BANIM_SUPER_ONE].Powered);
			AnimData[BANIM_SUPER_ONE].PoweredLight = ArtINI.Get_Bool(Graphic_Name(), "SuperAnimPoweredLight", AnimData[BANIM_SUPER_ONE].PoweredLight);
			AnimData[BANIM_SUPER_ONE].PoweredEffect = ArtINI.Get_Bool(Graphic_Name(), "SuperAnimPoweredEffect", AnimData[BANIM_SUPER_ONE].PoweredEffect);
			AnimData[BANIM_SUPER_ONE].PoweredSpecial = ArtINI.Get_Bool(Graphic_Name(), "SuperAnimPoweredSpecial", AnimData[BANIM_SUPER_ONE].PoweredSpecial);
		}

		/// SuperAnimTwo
		ArtINI.Get_String(Graphic_Name(), "SuperAnimTwo", "", buffer, sizeof(AnimData[BANIM_SUPER_TWO].Anim));
		if (strlen(buffer)) {
			strcpy(AnimData[BANIM_SUPER_TWO].Anim, buffer);
		}
		ArtINI.Get_String(Graphic_Name(), "SuperAnimTwoDamaged", "", buffer, sizeof(AnimData[BANIM_SUPER_TWO].AnimDamaged));
		if (strlen(buffer)) {
			strcpy(AnimData[BANIM_SUPER_TWO].AnimDamaged, buffer);
		}
		if (!strlen(AnimData[BANIM_SUPER_TWO].AnimDamaged)) {
			strcpy(AnimData[BANIM_SUPER_TWO].AnimDamaged, AnimData[BANIM_SUPER_TWO].Anim);
		}
		ArtINI.Get_String(Graphic_Name(), "SuperAnimTwoGarrisoned", "", buffer, sizeof(AnimData[BANIM_SUPER_TWO].AnimGarrisoned));
		if (strlen(buffer)) {
			strcpy(AnimData[BANIM_SUPER_TWO].AnimGarrisoned, buffer);
		}
		if (!strlen(AnimData[BANIM_SUPER_TWO].AnimGarrisoned)) {
			strcpy(AnimData[BANIM_SUPER_TWO].AnimGarrisoned, AnimData[BANIM_SUPER_TWO].Anim);
		}
		if (strlen(AnimData[BANIM_SUPER_TWO].Anim) || strlen(AnimData[BANIM_SUPER_TWO].AnimDamaged) || strlen(AnimData[BANIM_SUPER_TWO].AnimGarrisoned)) {
			AnimData[BANIM_SUPER_TWO].Location.X = ArtINI.Get_Int(Graphic_Name(), "SuperAnimTwoX", AnimData[BANIM_SUPER_TWO].Location.X);
			AnimData[BANIM_SUPER_TWO].Location.Y = ArtINI.Get_Int(Graphic_Name(), "SuperAnimTwoY", AnimData[BANIM_SUPER_TWO].Location.Y);
			AnimData[BANIM_SUPER_TWO].ZAdjust = ArtINI.Get_Int(Graphic_Name(), "SuperAnimTwoZAdjust", AnimData[BANIM_SUPER_TWO].ZAdjust);
			AnimData[BANIM_SUPER_TWO].YSort = ArtINI.Get_Int(Graphic_Name(), "SuperAnimTwoYSort", AnimData[BANIM_SUPER_TWO].YSort);
			AnimData[BANIM_SUPER_TWO].Powered = ArtINI.Get_Bool(Graphic_Name(), "SuperAnimTwoPowered", AnimData[BANIM_SUPER_TWO].Powered);
			AnimData[BANIM_SUPER_TWO].PoweredLight = ArtINI.Get_Bool(Graphic_Name(), "SuperAnimTwoPoweredLight", AnimData[BANIM_SUPER_TWO].PoweredLight);
			AnimData[BANIM_SUPER_TWO].PoweredEffect = ArtINI.Get_Bool(Graphic_Name(), "SuperAnimTwoPoweredEffect", AnimData[BANIM_SUPER_TWO].PoweredEffect);
			AnimData[BANIM_SUPER_TWO].PoweredSpecial = ArtINI.Get_Bool(Graphic_Name(), "SuperAnimTwoPoweredSpecial", AnimData[BANIM_SUPER_TWO].PoweredSpecial);
		}

		/// SuperAnimThree
		ArtINI.Get_String(Graphic_Name(), "SuperAnimThree", "", buffer, sizeof(AnimData[BANIM_SUPER_THREE].Anim));
		if (strlen(buffer)) {
			strcpy(AnimData[BANIM_SUPER_THREE].Anim, buffer);
		}
		ArtINI.Get_String(Graphic_Name(), "SuperAnimThreeDamaged", "", buffer, sizeof(AnimData[BANIM_SUPER_THREE].AnimDamaged));
		if (strlen(buffer)) {
			strcpy(AnimData[BANIM_SUPER_THREE].AnimDamaged, buffer);
		}
		if (!strlen(AnimData[BANIM_SUPER_THREE].AnimDamaged)) {
			strcpy(AnimData[BANIM_SUPER_THREE].AnimDamaged, AnimData[BANIM_SUPER_THREE].Anim);
		}
		ArtINI.Get_String(Graphic_Name(), "SuperAnimThreeGarrisoned", "", buffer, sizeof(AnimData[BANIM_SUPER_THREE].AnimGarrisoned));
		if (strlen(buffer)) {
			strcpy(AnimData[BANIM_SUPER_THREE].AnimGarrisoned, buffer);
		}
		if (!strlen(AnimData[BANIM_SUPER_THREE].AnimGarrisoned)) {
			strcpy(AnimData[BANIM_SUPER_THREE].AnimGarrisoned, AnimData[BANIM_SUPER_THREE].Anim);
		}
		if (strlen(AnimData[BANIM_SUPER_THREE].Anim) || strlen(AnimData[BANIM_SUPER_THREE].AnimDamaged) || strlen(AnimData[BANIM_SUPER_THREE].AnimGarrisoned)) {
			AnimData[BANIM_SUPER_THREE].Location.X = ArtINI.Get_Int(Graphic_Name(), "SuperAnimThreeX", AnimData[BANIM_SUPER_THREE].Location.X);
			AnimData[BANIM_SUPER_THREE].Location.Y = ArtINI.Get_Int(Graphic_Name(), "SuperAnimThreeY", AnimData[BANIM_SUPER_THREE].Location.Y);
			AnimData[BANIM_SUPER_THREE].ZAdjust = ArtINI.Get_Int(Graphic_Name(), "SuperAnimThreeZAdjust", AnimData[BANIM_SUPER_THREE].ZAdjust);
			AnimData[BANIM_SUPER_THREE].YSort = ArtINI.Get_Int(Graphic_Name(), "SuperAnimThreeYSort", AnimData[BANIM_SUPER_THREE].YSort);
			AnimData[BANIM_SUPER_THREE].Powered = ArtINI.Get_Bool(Graphic_Name(), "SuperAnimThreePowered", AnimData[BANIM_SUPER_THREE].Powered);
			AnimData[BANIM_SUPER_THREE].PoweredLight = ArtINI.Get_Bool(Graphic_Name(), "SuperAnimThreePoweredLight", AnimData[BANIM_SUPER_THREE].PoweredLight);
			AnimData[BANIM_SUPER_THREE].PoweredEffect = ArtINI.Get_Bool(Graphic_Name(), "SuperAnimThreePoweredEffect", AnimData[BANIM_SUPER_THREE].PoweredEffect);
			AnimData[BANIM_SUPER_THREE].PoweredSpecial = ArtINI.Get_Bool(Graphic_Name(), "SuperAnimThreePoweredSpecial", AnimData[BANIM_SUPER_THREE].PoweredSpecial);
		}

		/// SuperAnimFour
		ArtINI.Get_String(Graphic_Name(), "SuperAnimFour", "", buffer, sizeof(AnimData[BANIM_SUPER_FOUR].Anim));
		if (strlen(buffer)) {
			strcpy(AnimData[BANIM_SUPER_FOUR].Anim, buffer);
		}
		ArtINI.Get_String(Graphic_Name(), "SuperAnimFourDamaged", "", buffer, sizeof(AnimData[BANIM_SUPER_FOUR].AnimDamaged));
		if (strlen(buffer)) {
			strcpy(AnimData[BANIM_SUPER_FOUR].AnimDamaged, buffer);
		}
		if (!strlen(AnimData[BANIM_SUPER_FOUR].AnimDamaged)) {
			strcpy(AnimData[BANIM_SUPER_FOUR].AnimDamaged, AnimData[BANIM_SUPER_FOUR].Anim);
		}
		ArtINI.Get_String(Graphic_Name(), "SuperAnimFourGarrisoned", "", buffer, sizeof(AnimData[BANIM_SUPER_FOUR].AnimGarrisoned));
		if (strlen(buffer)) {
			strcpy(AnimData[BANIM_SUPER_FOUR].AnimGarrisoned, buffer);
		}
		if (!strlen(AnimData[BANIM_SUPER_FOUR].AnimGarrisoned)) {
			strcpy(AnimData[BANIM_SUPER_FOUR].AnimGarrisoned, AnimData[BANIM_SUPER_FOUR].Anim);
		}
		if (strlen(AnimData[BANIM_SUPER_FOUR].Anim) || strlen(AnimData[BANIM_SUPER_FOUR].AnimDamaged) || strlen(AnimData[BANIM_SUPER_FOUR].AnimGarrisoned)) {
			AnimData[BANIM_SUPER_FOUR].Location.X = ArtINI.Get_Int(Graphic_Name(), "SuperAnimFourX", AnimData[BANIM_SUPER_FOUR].Location.X);
			AnimData[BANIM_SUPER_FOUR].Location.Y = ArtINI.Get_Int(Graphic_Name(), "SuperAnimFourY", AnimData[BANIM_SUPER_FOUR].Location.Y);
			AnimData[BANIM_SUPER_FOUR].ZAdjust = ArtINI.Get_Int(Graphic_Name(), "SuperAnimFourZAdjust", AnimData[BANIM_SUPER_FOUR].ZAdjust);
			AnimData[BANIM_SUPER_FOUR].YSort = ArtINI.Get_Int(Graphic_Name(), "SuperAnimFourYSort", AnimData[BANIM_SUPER_FOUR].YSort);
			AnimData[BANIM_SUPER_FOUR].Powered = ArtINI.Get_Bool(Graphic_Name(), "SuperAnimFourPowered", AnimData[BANIM_SUPER_FOUR].Powered);
			AnimData[BANIM_SUPER_FOUR].PoweredLight = ArtINI.Get_Bool(Graphic_Name(), "SuperAnimFourPoweredLight", AnimData[BANIM_SUPER_FOUR].PoweredLight);
			AnimData[BANIM_SUPER_FOUR].PoweredEffect = ArtINI.Get_Bool(Graphic_Name(), "SuperAnimFourPoweredEffect", AnimData[BANIM_SUPER_FOUR].PoweredEffect);
			AnimData[BANIM_SUPER_FOUR].PoweredSpecial = ArtINI.Get_Bool(Graphic_Name(), "SuperAnimFourPoweredSpecial", AnimData[BANIM_SUPER_FOUR].PoweredSpecial);
		}

		/// SpecialAnim
		ArtINI.Get_String(Graphic_Name(), "SpecialAnim", "", buffer, sizeof(AnimData[BANIM_SPECIAL_ONE].Anim));
		if (strlen(buffer)) {
			strcpy(AnimData[BANIM_SPECIAL_ONE].Anim, buffer);
		}
		ArtINI.Get_String(Graphic_Name(), "SpecialAnimDamaged", "", buffer, sizeof(AnimData[BANIM_SPECIAL_ONE].AnimDamaged));
		if (strlen(buffer)) {
			strcpy(AnimData[BANIM_SPECIAL_ONE].AnimDamaged, buffer);
		}
		if (!strlen(AnimData[BANIM_SPECIAL_ONE].AnimDamaged)) {
			strcpy(AnimData[BANIM_SPECIAL_ONE].AnimDamaged, AnimData[BANIM_SPECIAL_ONE].Anim);
		}
		ArtINI.Get_String(Graphic_Name(), "SpecialAnimGarrisoned", "", buffer, sizeof(AnimData[BANIM_SPECIAL_ONE].AnimGarrisoned));
		if (strlen(buffer)) {
			strcpy(AnimData[BANIM_SPECIAL_ONE].AnimGarrisoned, buffer);
		}
		if (!strlen(AnimData[BANIM_SPECIAL_ONE].AnimGarrisoned)) {
			strcpy(AnimData[BANIM_SPECIAL_ONE].AnimGarrisoned, AnimData[BANIM_SPECIAL_ONE].Anim);
		}
		if (strlen(AnimData[BANIM_SPECIAL_ONE].Anim) || strlen(AnimData[BANIM_SPECIAL_ONE].AnimDamaged) || strlen(AnimData[BANIM_SPECIAL_ONE].AnimGarrisoned)) {
			AnimData[BANIM_SPECIAL_ONE].Location.X = ArtINI.Get_Int(Graphic_Name(), "SpecialAnimX", AnimData[BANIM_SPECIAL_ONE].Location.X);
			AnimData[BANIM_SPECIAL_ONE].Location.Y = ArtINI.Get_Int(Graphic_Name(), "SpecialAnimY", AnimData[BANIM_SPECIAL_ONE].Location.Y);
			AnimData[BANIM_SPECIAL_ONE].ZAdjust = ArtINI.Get_Int(Graphic_Name(), "SpecialAnimZAdjust", AnimData[BANIM_SPECIAL_ONE].ZAdjust);
			AnimData[BANIM_SPECIAL_ONE].YSort = ArtINI.Get_Int(Graphic_Name(), "SpecialAnimYSort", AnimData[BANIM_SPECIAL_ONE].YSort);
			AnimData[BANIM_SPECIAL_ONE].Powered = ArtINI.Get_Bool(Graphic_Name(), "SpecialAnimPowered", AnimData[BANIM_SPECIAL_ONE].Powered);
			AnimData[BANIM_SPECIAL_ONE].PoweredLight = ArtINI.Get_Bool(Graphic_Name(), "SpecialAnimPoweredLight", AnimData[BANIM_SPECIAL_ONE].PoweredLight);
			AnimData[BANIM_SPECIAL_ONE].PoweredEffect = ArtINI.Get_Bool(Graphic_Name(), "SpecialAnimPoweredEffect", AnimData[BANIM_SPECIAL_ONE].PoweredEffect);
			AnimData[BANIM_SPECIAL_ONE].PoweredSpecial = ArtINI.Get_Bool(Graphic_Name(), "SpecialAnimPoweredSpecial", AnimData[BANIM_SPECIAL_ONE].PoweredSpecial);
		}

		/// SpecialAnimTwo
		ArtINI.Get_String(Graphic_Name(), "SpecialAnimTwo", "", buffer, sizeof(AnimData[BANIM_SPECIAL_TWO].Anim));
		if (strlen(buffer)) {
			strcpy(AnimData[BANIM_SPECIAL_TWO].Anim, buffer);
		}
		ArtINI.Get_String(Graphic_Name(), "SpecialAnimTwoDamaged", "", buffer, sizeof(AnimData[BANIM_SPECIAL_TWO].AnimDamaged));
		if (strlen(buffer)) {
			strcpy(AnimData[BANIM_SPECIAL_TWO].AnimDamaged, buffer);
		}
		if (!strlen(AnimData[BANIM_SPECIAL_TWO].AnimDamaged)) {
			strcpy(AnimData[BANIM_SPECIAL_TWO].AnimDamaged, AnimData[BANIM_SPECIAL_TWO].Anim);
		}
		ArtINI.Get_String(Graphic_Name(), "SpecialAnimTwoGarrisoned", "", buffer, sizeof(AnimData[BANIM_SPECIAL_TWO].AnimGarrisoned));
		if (strlen(buffer)) {
			strcpy(AnimData[BANIM_SPECIAL_TWO].AnimGarrisoned, buffer);
		}
		if (!strlen(AnimData[BANIM_SPECIAL_TWO].AnimGarrisoned)) {
			strcpy(AnimData[BANIM_SPECIAL_TWO].AnimGarrisoned, AnimData[BANIM_SPECIAL_TWO].Anim);
		}
		if (strlen(AnimData[BANIM_SPECIAL_TWO].Anim) || strlen(AnimData[BANIM_SPECIAL_TWO].AnimDamaged) || strlen(AnimData[BANIM_SPECIAL_TWO].AnimGarrisoned)) {
			AnimData[BANIM_SPECIAL_TWO].Location.X = ArtINI.Get_Int(Graphic_Name(), "SpecialAnimTwoX", AnimData[BANIM_SPECIAL_TWO].Location.X);
			AnimData[BANIM_SPECIAL_TWO].Location.Y = ArtINI.Get_Int(Graphic_Name(), "SpecialAnimTwoY", AnimData[BANIM_SPECIAL_TWO].Location.Y);
			AnimData[BANIM_SPECIAL_TWO].ZAdjust = ArtINI.Get_Int(Graphic_Name(), "SpecialAnimTwoZAdjust", AnimData[BANIM_SPECIAL_TWO].ZAdjust);
			AnimData[BANIM_SPECIAL_TWO].YSort = ArtINI.Get_Int(Graphic_Name(), "SpecialAnimTwoYSort", AnimData[BANIM_SPECIAL_TWO].YSort);
			AnimData[BANIM_SPECIAL_TWO].Powered = ArtINI.Get_Bool(Graphic_Name(), "SpecialAnimTwoPowered", AnimData[BANIM_SPECIAL_TWO].Powered);
			AnimData[BANIM_SPECIAL_TWO].PoweredLight = ArtINI.Get_Bool(Graphic_Name(), "SpecialAnimTwoPoweredLight", AnimData[BANIM_SPECIAL_TWO].PoweredLight);
			AnimData[BANIM_SPECIAL_TWO].PoweredEffect = ArtINI.Get_Bool(Graphic_Name(), "SpecialAnimTwoPoweredEffect", AnimData[BANIM_SPECIAL_TWO].PoweredEffect);
			AnimData[BANIM_SPECIAL_TWO].PoweredSpecial = ArtINI.Get_Bool(Graphic_Name(), "SpecialAnimTwoPoweredSpecial", AnimData[BANIM_SPECIAL_TWO].PoweredSpecial);
		}

		/// SpecialAnimThree
		ArtINI.Get_String(Graphic_Name(), "SpecialAnimThree", "", buffer, sizeof(AnimData[BANIM_SPECIAL_THREE].Anim));
		if (strlen(buffer)) {
			strcpy(AnimData[BANIM_SPECIAL_THREE].Anim, buffer);
		}
		ArtINI.Get_String(Graphic_Name(), "SpecialAnimThreeDamaged", "", buffer, sizeof(AnimData[BANIM_SPECIAL_THREE].AnimDamaged));
		if (strlen(buffer)) {
			strcpy(AnimData[BANIM_SPECIAL_THREE].AnimDamaged, buffer);
		}
		if (!strlen(AnimData[BANIM_SPECIAL_THREE].AnimDamaged)) {
			strcpy(AnimData[BANIM_SPECIAL_THREE].AnimDamaged, AnimData[BANIM_SPECIAL_THREE].Anim);
		}
		ArtINI.Get_String(Graphic_Name(), "SpecialAnimThreeGarrisoned", "", buffer, sizeof(AnimData[BANIM_SPECIAL_THREE].AnimGarrisoned));
		if (strlen(buffer)) {
			strcpy(AnimData[BANIM_SPECIAL_THREE].AnimGarrisoned, buffer);
		}
		if (!strlen(AnimData[BANIM_SPECIAL_THREE].AnimGarrisoned)) {
			strcpy(AnimData[BANIM_SPECIAL_THREE].AnimGarrisoned, AnimData[BANIM_SPECIAL_THREE].Anim);
		}
		if (strlen(AnimData[BANIM_SPECIAL_THREE].Anim) || strlen(AnimData[BANIM_SPECIAL_THREE].AnimDamaged) || strlen(AnimData[BANIM_SPECIAL_THREE].AnimGarrisoned)) {
			AnimData[BANIM_SPECIAL_THREE].Location.X = ArtINI.Get_Int(Graphic_Name(), "SpecialAnimThreeX", AnimData[BANIM_SPECIAL_THREE].Location.X);
			AnimData[BANIM_SPECIAL_THREE].Location.Y = ArtINI.Get_Int(Graphic_Name(), "SpecialAnimThreeY", AnimData[BANIM_SPECIAL_THREE].Location.Y);
			AnimData[BANIM_SPECIAL_THREE].ZAdjust = ArtINI.Get_Int(Graphic_Name(), "SpecialAnimThreeZAdjust", AnimData[BANIM_SPECIAL_THREE].ZAdjust);
			AnimData[BANIM_SPECIAL_THREE].YSort = ArtINI.Get_Int(Graphic_Name(), "SpecialAnimThreeYSort", AnimData[BANIM_SPECIAL_THREE].YSort);
			AnimData[BANIM_SPECIAL_THREE].Powered = ArtINI.Get_Bool(Graphic_Name(), "SpecialAnimThreePowered", AnimData[BANIM_SPECIAL_THREE].Powered);
			AnimData[BANIM_SPECIAL_THREE].PoweredLight = ArtINI.Get_Bool(Graphic_Name(), "SpecialAnimThreePoweredLight", AnimData[BANIM_SPECIAL_THREE].PoweredLight);
			AnimData[BANIM_SPECIAL_THREE].PoweredEffect = ArtINI.Get_Bool(Graphic_Name(), "SpecialAnimThreePoweredEffect", AnimData[BANIM_SPECIAL_THREE].PoweredEffect);
			AnimData[BANIM_SPECIAL_THREE].PoweredSpecial = ArtINI.Get_Bool(Graphic_Name(), "SpecialAnimThreePoweredSpecial", AnimData[BANIM_SPECIAL_THREE].PoweredSpecial);
		}

		/// SpecialAnimFour
		ArtINI.Get_String(Graphic_Name(), "SpecialAnimFour", "", buffer, sizeof(AnimData[BANIM_SPECIAL_FOUR].Anim));
		if (strlen(buffer)) {
			strcpy(AnimData[BANIM_SPECIAL_FOUR].Anim, buffer);
		}
		ArtINI.Get_String(Graphic_Name(), "SpecialAnimFourDamaged", "", buffer, sizeof(AnimData[BANIM_SPECIAL_FOUR].AnimDamaged));
		if (strlen(buffer)) {
			strcpy(AnimData[BANIM_SPECIAL_FOUR].AnimDamaged, buffer);
		}
		if (!strlen(AnimData[BANIM_SPECIAL_FOUR].AnimDamaged)) {
			strcpy(AnimData[BANIM_SPECIAL_FOUR].AnimDamaged, AnimData[BANIM_SPECIAL_FOUR].Anim);
		}
		ArtINI.Get_String(Graphic_Name(), "SpecialAnimFourGarrisoned", "", buffer, sizeof(AnimData[BANIM_SPECIAL_FOUR].AnimGarrisoned));
		if (strlen(buffer)) {
			strcpy(AnimData[BANIM_SPECIAL_FOUR].AnimGarrisoned, buffer);
		}
		if (!strlen(AnimData[BANIM_SPECIAL_FOUR].AnimGarrisoned)) {
			strcpy(AnimData[BANIM_SPECIAL_FOUR].AnimGarrisoned, AnimData[BANIM_SPECIAL_FOUR].Anim);
		}
		if (strlen(AnimData[BANIM_SPECIAL_FOUR].Anim) || strlen(AnimData[BANIM_SPECIAL_FOUR].AnimDamaged) || strlen(AnimData[BANIM_SPECIAL_FOUR].AnimGarrisoned)) {
			AnimData[BANIM_SPECIAL_FOUR].Location.X = ArtINI.Get_Int(Graphic_Name(), "SpecialAnimFourX", AnimData[BANIM_SPECIAL_FOUR].Location.X);
			AnimData[BANIM_SPECIAL_FOUR].Location.Y = ArtINI.Get_Int(Graphic_Name(), "SpecialAnimFourY", AnimData[BANIM_SPECIAL_FOUR].Location.Y);
			AnimData[BANIM_SPECIAL_FOUR].ZAdjust = ArtINI.Get_Int(Graphic_Name(), "SpecialAnimFourZAdjust", AnimData[BANIM_SPECIAL_FOUR].ZAdjust);
			AnimData[BANIM_SPECIAL_FOUR].YSort = ArtINI.Get_Int(Graphic_Name(), "SpecialAnimFourYSort", AnimData[BANIM_SPECIAL_FOUR].YSort);
			AnimData[BANIM_SPECIAL_FOUR].Powered = ArtINI.Get_Bool(Graphic_Name(), "SpecialAnimFourPowered", AnimData[BANIM_SPECIAL_FOUR].Powered);
			AnimData[BANIM_SPECIAL_FOUR].PoweredLight = ArtINI.Get_Bool(Graphic_Name(), "SpecialAnimFourPoweredLight", AnimData[BANIM_SPECIAL_FOUR].PoweredLight);
			AnimData[BANIM_SPECIAL_FOUR].PoweredEffect = ArtINI.Get_Bool(Graphic_Name(), "SpecialAnimFourPoweredEffect", AnimData[BANIM_SPECIAL_FOUR].PoweredEffect);
			AnimData[BANIM_SPECIAL_FOUR].PoweredSpecial = ArtINI.Get_Bool(Graphic_Name(), "SpecialAnimFourPoweredSpecial", AnimData[BANIM_SPECIAL_FOUR].PoweredSpecial);
		}

		/// LowPower
		ArtINI.Get_String(Graphic_Name(), "LowPower", "", buffer, sizeof(AnimData[BANIM_LOW_POWER].Anim));
		if (strlen(buffer)) {
			strcpy(AnimData[BANIM_LOW_POWER].Anim, buffer);
		}
		ArtINI.Get_String(Graphic_Name(), "LowPowerDamaged", "", buffer, sizeof(AnimData[BANIM_LOW_POWER].AnimDamaged));
		if (strlen(buffer)) {
			strcpy(AnimData[BANIM_LOW_POWER].AnimDamaged, buffer);
		}
		if (!strlen(AnimData[BANIM_LOW_POWER].AnimDamaged)) {
			strcpy(AnimData[BANIM_LOW_POWER].AnimDamaged, AnimData[BANIM_LOW_POWER].Anim);
		}
		ArtINI.Get_String(Graphic_Name(), "LowPowerGarrisoned", "", buffer, sizeof(AnimData[BANIM_LOW_POWER].AnimGarrisoned));
		if (strlen(buffer)) {
			strcpy(AnimData[BANIM_LOW_POWER].AnimGarrisoned, buffer);
		}
		if (!strlen(AnimData[BANIM_LOW_POWER].AnimGarrisoned)) {
			strcpy(AnimData[BANIM_LOW_POWER].AnimGarrisoned, AnimData[BANIM_LOW_POWER].Anim);
		}
		if (strlen(AnimData[BANIM_LOW_POWER].Anim) || strlen(AnimData[BANIM_LOW_POWER].AnimDamaged) || strlen(AnimData[BANIM_LOW_POWER].AnimGarrisoned)) {
			AnimData[BANIM_LOW_POWER].Location.X = ArtINI.Get_Int(Graphic_Name(), "LowPowerX", AnimData[BANIM_LOW_POWER].Location.X);
			AnimData[BANIM_LOW_POWER].Location.Y = ArtINI.Get_Int(Graphic_Name(), "LowPowerY", AnimData[BANIM_LOW_POWER].Location.Y);
			AnimData[BANIM_LOW_POWER].ZAdjust = ArtINI.Get_Int(Graphic_Name(), "LowPowerZAdjust", AnimData[BANIM_LOW_POWER].ZAdjust);
			AnimData[BANIM_LOW_POWER].YSort = ArtINI.Get_Int(Graphic_Name(), "LowPowerYSort", AnimData[BANIM_LOW_POWER].YSort);
			AnimData[BANIM_LOW_POWER].Powered = ArtINI.Get_Bool(Graphic_Name(), "LowPowerPowered", AnimData[BANIM_LOW_POWER].Powered);
			AnimData[BANIM_LOW_POWER].PoweredLight = ArtINI.Get_Bool(Graphic_Name(), "LowPowerPoweredLight", AnimData[BANIM_LOW_POWER].PoweredLight);
			AnimData[BANIM_LOW_POWER].PoweredEffect = ArtINI.Get_Bool(Graphic_Name(), "LowPowerPoweredEffect", AnimData[BANIM_LOW_POWER].PoweredEffect);
			AnimData[BANIM_LOW_POWER].PoweredSpecial = ArtINI.Get_Bool(Graphic_Name(), "LowPowerPoweredSpecial", AnimData[BANIM_LOW_POWER].PoweredSpecial);
		}

		/// SuperLowPower
		ArtINI.Get_String(Graphic_Name(), "SuperLowPower", "", buffer, sizeof(AnimData[BANIM_SUPER_LOW_POWER].Anim));
		if (strlen(buffer)) {
			strcpy(AnimData[BANIM_SUPER_LOW_POWER].Anim, buffer);
		}
		ArtINI.Get_String(Graphic_Name(), "SuperLowPowerDamaged", "", buffer, sizeof(AnimData[BANIM_SUPER_LOW_POWER].AnimDamaged));
		if (strlen(buffer)) {
			strcpy(AnimData[BANIM_SUPER_LOW_POWER].AnimDamaged, buffer);
		}
		if (!strlen(AnimData[BANIM_SUPER_LOW_POWER].AnimDamaged)) {
			strcpy(AnimData[BANIM_SUPER_LOW_POWER].AnimDamaged, AnimData[BANIM_SUPER_LOW_POWER].Anim);
		}
		ArtINI.Get_String(Graphic_Name(), "SuperLowPowerGarrisoned", "", buffer, sizeof(AnimData[BANIM_SUPER_LOW_POWER].AnimGarrisoned));
		if (strlen(buffer)) {
			strcpy(AnimData[BANIM_SUPER_LOW_POWER].AnimGarrisoned, buffer);
		}
		if (!strlen(AnimData[BANIM_SUPER_LOW_POWER].AnimGarrisoned)) {
			strcpy(AnimData[BANIM_SUPER_LOW_POWER].AnimGarrisoned, AnimData[BANIM_SUPER_LOW_POWER].Anim);
		}
		if (strlen(AnimData[BANIM_SUPER_LOW_POWER].Anim) || strlen(AnimData[BANIM_SUPER_LOW_POWER].AnimDamaged) || strlen(AnimData[BANIM_SUPER_LOW_POWER].AnimGarrisoned)) {
			AnimData[BANIM_SUPER_LOW_POWER].Location.X = ArtINI.Get_Int(Graphic_Name(), "SuperLowPowerX", AnimData[BANIM_SUPER_LOW_POWER].Location.X);
			AnimData[BANIM_SUPER_LOW_POWER].Location.Y = ArtINI.Get_Int(Graphic_Name(), "SuperLowPowerY", AnimData[BANIM_SUPER_LOW_POWER].Location.Y);
			AnimData[BANIM_SUPER_LOW_POWER].ZAdjust = ArtINI.Get_Int(Graphic_Name(), "SuperLowPowerZAdjust", AnimData[BANIM_SUPER_LOW_POWER].ZAdjust);
			AnimData[BANIM_SUPER_LOW_POWER].YSort = ArtINI.Get_Int(Graphic_Name(), "SuperLowPowerYSort", AnimData[BANIM_SUPER_LOW_POWER].YSort);
			AnimData[BANIM_SUPER_LOW_POWER].Powered = ArtINI.Get_Bool(Graphic_Name(), "SuperLowPowerPowered", AnimData[BANIM_SUPER_LOW_POWER].Powered);
			AnimData[BANIM_SUPER_LOW_POWER].PoweredLight = ArtINI.Get_Bool(Graphic_Name(), "SuperLowPowerPoweredLight", AnimData[BANIM_SUPER_LOW_POWER].PoweredLight);
			AnimData[BANIM_SUPER_LOW_POWER].PoweredEffect = ArtINI.Get_Bool(Graphic_Name(), "SuperLowPowerPoweredEffect", AnimData[BANIM_SUPER_LOW_POWER].PoweredEffect);
			AnimData[BANIM_SUPER_LOW_POWER].PoweredSpecial = ArtINI.Get_Bool(Graphic_Name(), "SuperLowPowerPoweredSpecial", AnimData[BANIM_SUPER_LOW_POWER].PoweredSpecial);
		}

		/// ProductionAnim
		ArtINI.Get_String(Graphic_Name(), "ProductionAnim", "", buffer, sizeof(AnimData[BANIM_PRODUCTION].Anim));
		if (strlen(buffer)) {
			strcpy(AnimData[BANIM_PRODUCTION].Anim, buffer);
		}
		ArtINI.Get_String(Graphic_Name(), "ProductionAnimDamaged", "", buffer, sizeof(AnimData[BANIM_PRODUCTION].AnimDamaged));
		if (strlen(buffer)) {
			strcpy(AnimData[BANIM_PRODUCTION].AnimDamaged, buffer);
		}
		if (!strlen(AnimData[BANIM_PRODUCTION].AnimDamaged)) {
			strcpy(AnimData[BANIM_PRODUCTION].AnimDamaged, AnimData[BANIM_PRODUCTION].Anim);
		}
		ArtINI.Get_String(Graphic_Name(), "ProductionAnimGarrisoned", "", buffer, sizeof(AnimData[BANIM_PRODUCTION].AnimGarrisoned));
		if (strlen(buffer)) {
			strcpy(AnimData[BANIM_PRODUCTION].AnimGarrisoned, buffer);
		}
		if (!strlen(AnimData[BANIM_PRODUCTION].AnimGarrisoned)) {
			strcpy(AnimData[BANIM_PRODUCTION].AnimGarrisoned, AnimData[BANIM_PRODUCTION].Anim);
		}
		if (strlen(AnimData[BANIM_PRODUCTION].Anim) || strlen(AnimData[BANIM_PRODUCTION].AnimDamaged) || strlen(AnimData[BANIM_PRODUCTION].AnimGarrisoned)) {
			AnimData[BANIM_PRODUCTION].Location.X = ArtINI.Get_Int(Graphic_Name(), "ProductionAnimX", AnimData[BANIM_PRODUCTION].Location.X);
			AnimData[BANIM_PRODUCTION].Location.Y = ArtINI.Get_Int(Graphic_Name(), "ProductionAnimY", AnimData[BANIM_PRODUCTION].Location.Y);
			AnimData[BANIM_PRODUCTION].ZAdjust = ArtINI.Get_Int(Graphic_Name(), "ProductionAnimZAdjust", AnimData[BANIM_PRODUCTION].ZAdjust);
			AnimData[BANIM_PRODUCTION].YSort = ArtINI.Get_Int(Graphic_Name(), "ProductionAnimYSort", AnimData[BANIM_PRODUCTION].YSort);
			AnimData[BANIM_PRODUCTION].Powered = ArtINI.Get_Bool(Graphic_Name(), "ProductionAnimPowered", AnimData[BANIM_PRODUCTION].Powered);
			AnimData[BANIM_PRODUCTION].PoweredLight = ArtINI.Get_Bool(Graphic_Name(), "ProductionAnimPoweredLight", AnimData[BANIM_PRODUCTION].PoweredLight);
			AnimData[BANIM_PRODUCTION].PoweredEffect = ArtINI.Get_Bool(Graphic_Name(), "ProductionAnimPoweredEffect", AnimData[BANIM_PRODUCTION].PoweredEffect);
			AnimData[BANIM_PRODUCTION].PoweredSpecial = ArtINI.Get_Bool(Graphic_Name(), "ProductionAnimPoweredSpecial", AnimData[BANIM_PRODUCTION].PoweredSpecial);
		}

		/// IdleAnim
		ArtINI.Get_String(Graphic_Name(), "IdleAnim", "", buffer, sizeof(AnimData[BANIM_IDLE].Anim));
		if (strlen(buffer)) {
			strcpy(AnimData[BANIM_IDLE].Anim, buffer);
		}
		ArtINI.Get_String(Graphic_Name(), "IdleAnimDamaged", "", buffer, sizeof(AnimData[BANIM_IDLE].AnimDamaged));
		if (strlen(buffer)) {
			strcpy(AnimData[BANIM_IDLE].AnimDamaged, buffer);
		}
		if (!strlen(AnimData[BANIM_IDLE].AnimDamaged)) {
			strcpy(AnimData[BANIM_IDLE].AnimDamaged, AnimData[BANIM_IDLE].Anim);
		}
		ArtINI.Get_String(Graphic_Name(), "IdleAnimGarrisoned", "", buffer, sizeof(AnimData[BANIM_IDLE].AnimGarrisoned));
		if (strlen(buffer)) {
			strcpy(AnimData[BANIM_IDLE].AnimGarrisoned, buffer);
		}
		if (!strlen(AnimData[BANIM_IDLE].AnimGarrisoned)) {
			strcpy(AnimData[BANIM_IDLE].AnimGarrisoned, AnimData[BANIM_IDLE].Anim);
		}
		if (strlen(AnimData[BANIM_IDLE].Anim) || strlen(AnimData[BANIM_IDLE].AnimDamaged) || strlen(AnimData[BANIM_IDLE].AnimGarrisoned)) {
			AnimData[BANIM_IDLE].Location.X = ArtINI.Get_Int(Graphic_Name(), "IdleAnimX", AnimData[BANIM_IDLE].Location.X);
			AnimData[BANIM_IDLE].Location.Y = ArtINI.Get_Int(Graphic_Name(), "IdleAnimY", AnimData[BANIM_IDLE].Location.Y);
			AnimData[BANIM_IDLE].ZAdjust = ArtINI.Get_Int(Graphic_Name(), "IdleAnimZAdjust", AnimData[BANIM_IDLE].ZAdjust);
			AnimData[BANIM_IDLE].YSort = ArtINI.Get_Int(Graphic_Name(), "IdleAnimYSort", AnimData[BANIM_IDLE].YSort);
			AnimData[BANIM_IDLE].Powered = ArtINI.Get_Bool(Graphic_Name(), "IdleAnimPowered", AnimData[BANIM_IDLE].Powered);
			AnimData[BANIM_IDLE].PoweredLight = ArtINI.Get_Bool(Graphic_Name(), "IdleAnimPoweredLight", AnimData[BANIM_IDLE].PoweredLight);
			AnimData[BANIM_IDLE].PoweredEffect = ArtINI.Get_Bool(Graphic_Name(), "IdleAnimPoweredEffect", AnimData[BANIM_IDLE].PoweredEffect);
			AnimData[BANIM_IDLE].PoweredSpecial = ArtINI.Get_Bool(Graphic_Name(), "IdleAnimPoweredSpecial", AnimData[BANIM_IDLE].PoweredSpecial);
		}

		/// PreProductionAnim
		ArtINI.Get_String(Graphic_Name(), "PreProductionAnim", "", buffer, sizeof(AnimData[BANIM_PRE_PRODUCTION].Anim));
		if (strlen(buffer)) {
			strcpy(AnimData[BANIM_PRE_PRODUCTION].Anim, buffer);
		}
		ArtINI.Get_String(Graphic_Name(), "PreProductionAnimDamaged", "", buffer, sizeof(AnimData[BANIM_PRE_PRODUCTION].AnimDamaged));
		if (strlen(buffer)) {
			strcpy(AnimData[BANIM_PRE_PRODUCTION].AnimDamaged, buffer);
		}
		if (!strlen(AnimData[BANIM_PRE_PRODUCTION].AnimDamaged)) {
			strcpy(AnimData[BANIM_PRE_PRODUCTION].AnimDamaged, AnimData[BANIM_PRE_PRODUCTION].Anim);
		}
		ArtINI.Get_String(Graphic_Name(), "PreProductionAnimGarrisoned", "", buffer, sizeof(AnimData[BANIM_PRE_PRODUCTION].AnimGarrisoned));
		if (strlen(buffer)) {
			strcpy(AnimData[BANIM_PRE_PRODUCTION].AnimGarrisoned, buffer);
		}
		if (!strlen(AnimData[BANIM_PRE_PRODUCTION].AnimGarrisoned)) {
			strcpy(AnimData[BANIM_PRE_PRODUCTION].AnimGarrisoned, AnimData[BANIM_PRE_PRODUCTION].Anim);
		}
		if (strlen(AnimData[BANIM_PRE_PRODUCTION].Anim) || strlen(AnimData[BANIM_PRE_PRODUCTION].AnimDamaged) || strlen(AnimData[BANIM_PRE_PRODUCTION].AnimGarrisoned)) {
			AnimData[BANIM_PRE_PRODUCTION].Location.X = ArtINI.Get_Int(Graphic_Name(), "PreProductionAnimX", AnimData[BANIM_PRE_PRODUCTION].Location.X);
			AnimData[BANIM_PRE_PRODUCTION].Location.Y = ArtINI.Get_Int(Graphic_Name(), "PreProductionAnimY", AnimData[BANIM_PRE_PRODUCTION].Location.Y);
			AnimData[BANIM_PRE_PRODUCTION].ZAdjust = ArtINI.Get_Int(Graphic_Name(), "PreProductionAnimZAdjust", AnimData[BANIM_PRE_PRODUCTION].ZAdjust);
			AnimData[BANIM_PRE_PRODUCTION].YSort = ArtINI.Get_Int(Graphic_Name(), "PreProductionAnimYSort", AnimData[BANIM_PRE_PRODUCTION].YSort);
			AnimData[BANIM_PRE_PRODUCTION].Powered = ArtINI.Get_Bool(Graphic_Name(), "PreProductionAnimPowered", AnimData[BANIM_PRE_PRODUCTION].Powered);
			AnimData[BANIM_PRE_PRODUCTION].PoweredLight = ArtINI.Get_Bool(Graphic_Name(), "PreProductionAnimPoweredLight", AnimData[BANIM_PRE_PRODUCTION].PoweredLight);
			AnimData[BANIM_PRE_PRODUCTION].PoweredEffect = ArtINI.Get_Bool(Graphic_Name(), "PreProductionAnimPoweredEffect", AnimData[BANIM_PRE_PRODUCTION].PoweredEffect);
			AnimData[BANIM_PRE_PRODUCTION].PoweredSpecial = ArtINI.Get_Bool(Graphic_Name(), "PreProductionAnimPoweredSpecial", AnimData[BANIM_PRE_PRODUCTION].PoweredSpecial);
		}

		/// TurretAnim
		ini.Get_String(Name(), "TurretAnim", "", buffer, sizeof(((AnimDataType *)0)->Anim));
		if (strlen(buffer)) {
			strcpy(AnimData[BANIM_TURRET].Anim, buffer);
		}

		ini.Get_String(Name(), "TurretAnimDamaged", "", buffer, sizeof(((AnimDataType *)0)->AnimDamaged));
		if (strlen(buffer)) {
			strcpy(AnimData[BANIM_TURRET].AnimDamaged, buffer);
		}

		if (!strlen(AnimData[BANIM_TURRET].AnimDamaged)) {
			strcpy(AnimData[BANIM_TURRET].AnimDamaged, AnimData[BANIM_TURRET].Anim);
		}

		AnimData[BANIM_TURRET].Location.X = ini.Get_Int(Name(), "TurretAnimX", AnimData[BANIM_TURRET].Location.X);
		AnimData[BANIM_TURRET].Location.Y = ini.Get_Int(Name(), "TurretAnimY", AnimData[BANIM_TURRET].Location.Y);
		AnimData[BANIM_TURRET].ZAdjust = ini.Get_Int(Name(), "TurretAnimZAdjust", AnimData[BANIM_TURRET].ZAdjust);
		AnimData[BANIM_TURRET].YSort = ini.Get_Int(Name(), "TurretAnimYSort", AnimData[BANIM_TURRET].YSort);
		IsTurretAnimAVoxel = ini.Get_Bool(Name(), "TurretAnimIsVoxel", IsTurretAnimAVoxel);

		char anim[64];
		char damagedanim[64];
		char locxx[64];
		char locyy[64];
		char loczz[64];
		char ysort[64];

		/// Building upgrades
		Upgrades = ini.Get_Int(Name(), "Upgrades", Upgrades);
		for (int i = 0; i < Upgrades; i++) {
			sprintf(anim, "PowerUp%01dAnim", i + 1);
			sprintf(damagedanim, "PowerUp%01dDamagedAnim", i + 1);
			sprintf(locxx, "PowerUp%01dLocXX", i + 1);
			sprintf(locyy, "PowerUp%01dLocYY", i + 1);
			sprintf(loczz, "PowerUp%01dLocZZ", i + 1);
			sprintf(ysort, "PowerUp%01dYSort", i + 1);

			ArtINI.Get_String(Graphic_Name(), anim, "", buffer, sizeof(((AnimDataType *)0)->Anim));
			if (strlen(buffer)) {
				strcpy(AnimData[i].Anim, buffer);
			}

			ArtINI.Get_String(Graphic_Name(), damagedanim, "", buffer, sizeof(((AnimDataType *)0)->AnimDamaged));
			if (strlen(buffer)) {
				strcpy(AnimData[i].AnimDamaged, buffer);
			}

			AnimData[i].Location.X = ArtINI.Get_Int(Graphic_Name(), locxx, AnimData[i].Location.X);
			AnimData[i].Location.Y = ArtINI.Get_Int(Graphic_Name(), locyy, AnimData[i].Location.Y);
			AnimData[i].ZAdjust = ArtINI.Get_Int(Graphic_Name(), loczz, AnimData[i].ZAdjust);
			AnimData[i].YSort = ArtINI.Get_Int(Graphic_Name(), ysort, AnimData[i].YSort);
		}
		return(true);
	}
	return(false);
}


/***********************************************************************************************
 * BuildingTypeClass::Coord_Fixup -- Adjusts coordinate to be legal for assignment.            *
 *                                                                                             *
 *    This routine will adjust the specified coordinate so that it will be legal for assignment*
 *    to this building. All buildings are given a coordinate that is in the upper left corner  *
 *    of a cell. This routine will drop the fractional component of the coordinate.            *
 *                                                                                             *
 * INPUT:   coord -- The coordinate to fixup into a legal to assign value.                     *
 *                                                                                             *
 * OUTPUT:  Returns with a coordinate that can be assigned to the building.                    *
 *                                                                                             *
 * WARNINGS:   The coordinate is not examined to see if the cell is legal for placing the      *
 *             building. It merely adjusts the coordinate so that is legal at first glance.    *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   08/14/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
Coord const BuildingTypeClass::Coord_Fixup(Coord const & coord) const
{
	Coord crd = coord;
	crd.Z = Map.Get_Height_GL(crd);
	return(crd);
}


/// <summary>
/// Can this building legally be placed at the location specified?
/// A building type flagged as placeable anywhere bypasses the usual terrain and
/// adjacency restrictions.
/// </summary>
/// <param name="pos">The cell to test placement at.</param>
/// <param name="house">The house that wishes to place the building.</param>
/// <returns>bool; Is the placement legal?</returns>
bool BuildingTypeClass::Legal_Placement(Cell const & pos, HouseClass * house) const
{
	if (IsCanPlaceAnywhere) {
		return(true);
	}
	return(BASECLASS::Legal_Placement(pos, house));
}


/// <summary>
/// Fetches the dimensions of this building in leptons.
/// </summary>
/// <returns>Returns with the width, height and vertical extent of the building.</returns>
Point3D BuildingTypeClass::Lepton_Dimensions(void) const
{
	return(Point3D(Width() * CELL_LEPTON_W, Height() * CELL_LEPTON_H, ZHeight * LEVEL_LEPTON_H));
}


/// <summary>
/// Submits this building type to the CRC engine specified.
/// This routine is used by the multiplayer sync check to prove that every machine is
/// playing by an identical set of building rules.
/// </summary>
/// <param name="crc">The CRC engine to submit this object's data to.</param>
void BuildingTypeClass::Compute_CRC(CRCEngine & crc) const
{
	BASECLASS::Compute_CRC(crc);
	crc(NumberOfDocks);
	crc(GateCloseDelay);
	crc(LightVisibility);
	crc((int)DeployFacing);
	crc(LightIntensity);
	crc(LightRedTint);
	crc(LightGreenTint);
	crc(LightBlueTint);
	crc((char const *)BuildupFilename);
	crc((char const *)PowersUpBuilding);
	crc(Adjacent);
	crc(ToBuild);
	crc(Power);
	crc(Drain);
	crc(Size);
	crc(ZHeight);
	crc(MidPoint);
	crc(DoorStages);
	crc(&Anims, sizeof(Anims));
	crc(&AnimData, sizeof(AnimData));
	crc(Upgrades);
	crc(SpecialZOverlayZAdjust);
	crc(QueueingCell.X);
	crc(QueueingCell.Y);
	crc(IsPrimaryFireDualOffset);
	crc(IsHoverPad);
	crc(IsPlug);
	crc(IsTemple);
	crc(HasSpotlight);
	crc(IsBase);
	crc(IsEligibileForAllyBuilding);
	crc(IsBibbed);
	crc(IsWall);
	crc(ProtectWithWall);
	crc(WantsExtraSpace);
	crc(IsCaptureable);
	crc(IsNeedsEngineer);
	crc(IsPowered);
	crc(IsPoweredSpecial);
	crc(IsUnsellable);
	crc(IsRadar);
	crc(IsHasChargeAnim);
	crc(IsAnimDelayedFire);
	crc(IsSiloDamage);
	crc(IsCanUnitRepair);
	crc(IsCanUnitReload);
	crc(IsSecretLab);
	crc(IsFlat);
	crc(IsDockUnload);
	crc(IsRecoilless);
	crc(IsBridgeRepairHut);
	crc(IsGate);
	crc(SellTime);
	crc(BuildupTime);
	crc(IsSAM);
	crc(IsConstructionYard);
	crc(IsNukeSilo);
	crc(IsRefinery);
	crc(IsAIInnerBase);
	crc(IsWeaponsFactory);
	crc(IsLaserFencePost);
	crc(IsLaserFence);
	crc(IsFirestormWall);
	crc(IsHelipad);
	crc(VoxelBarrelFile);
	crc(VoxelBarrelScale);
	crc(&VoxelBarrelOffsetToPitchPivotPoint, sizeof(VoxelBarrelOffsetToPitchPivotPoint));
	crc(&VoxelBarrelOffsetToRotatePivotPoint, sizeof(VoxelBarrelOffsetToRotatePivotPoint));
	crc(&VoxelBarrelOffsetToBuildingPivotPoint, sizeof(VoxelBarrelOffsetToBuildingPivotPoint));
	crc(&VoxelBarrelOffsetToBarrelEnd, sizeof(VoxelBarrelOffsetToBarrelEnd));
	crc(StartPitch);
	crc(IsLimpetMine);
	crc(IsMobileWar);
	crc(IsMobileStealth);
	crc(IsJuggernaut);
	crc(IsCoreDefender);
	crc(SolidHeight);
	crc(IsBarrelAnimAVoxel);
	crc(BarrelAnimZAdjust);
	crc(TurretChargeAnimRate);
	crc(ChargedAnimTime);
	crc(IsTurretAnimExclusive);
	crc(IsExtraDamageStage);
	crc(IsHospital);
	crc(IsArmory);
	crc(GateStages);
	crc(PowersUpToLevel);
	crc(IsDamagedDoor);
	crc(IsInvisibleInGame);
	crc(IsTerrainPalette);
	crc(IsTurretAnimAVoxel);
	crc(ProduceCashStartup);
	crc(IsProduceCashStartupOneTime);
	crc(ProduceCashAmount);
	crc(ProduceCashDelay);
	crc(ProduceCashBudget);
	crc(IsProduceCashResetOnCapture);
	crc(ExtraPowerDrain);
	crc(NumberImpassableRows);
	crc(IsYuriBarracks);
	crc(IsConcentricRadialIndicator);
	if (SecretInfantry != NULL) crc(SecretInfantry->Fetch_ID());
	if (SecretUnit != NULL) crc(SecretUnit->Fetch_ID());
	if (SecretBuilding != NULL) crc(SecretBuilding->Fetch_ID());
	if (Has_Rubble_Destroyed()) {
		if (RubbleDestroyed != NULL) crc(RubbleDestroyed->Fetch_ID());
		crc(IsRubbleDestroyedRemove);
		crc(RubbleDestroyedOwner);
		crc(RubbleDestroyedStrength);
	}
}


/// <summary>
/// Returns the ExitCoord a weapons factory releases at when no INI sets one.
/// It is half the foundation in leptons, less half a cell on each axis.
/// </summary>
Coord BuildingTypeClass::Default_Exit_Coord(void) const
{
	return(Coord(Width() * CELL_LEPTON_W / 2 - CELL_LEPTON_W / 2, Height() * CELL_LEPTON_H / 2 - CELL_LEPTON_H / 2, 0));
}


/// <summary>
/// Re-attaches the artwork and shared tables this building type names.
/// The art is fetched again once the members have been read, and the footprint and exit
/// lists are re-attached from the shared tables that match this building's size.
/// </summary>
void BuildingTypeClass::Post_Load(void)
{
	BASECLASS::Post_Load();

	// The save does not record whether an INI set ExitCoord, so a loaded value equal to the default counts as unset.
	IsExitCoordSet = ExitCoordinate != Default_Exit_Coord();

	Fetch_Building_Voxel_Image();
	if (IsDemandLoad) {
		ImageData = NULL;
	} else {
		Fetch_Normal_Image();
	}

	ToTile = NULL;
	Attach_Foundation_Lists();

	Fetch_Building_Voxel_Image();
	Fetch_Building_Normal_Image(Scen->Theater);
}


/// <summary>
/// Lists the members this building type carries.
/// </summary>
/// <param name="stream">The stream carrying the members.</param>
void BuildingTypeClass::Serialize(SaveStreamClass & stream)
{
	BASECLASS::Serialize(stream);

	stream.Serialize(HeapID);
	// OccupyList -- a shared footprint table, re-attached by size as this loads.
	// BuildupData -- artwork, fetched from the mix files again as this loads.
	stream.Serialize(HalfDamageSmokeLocation1);
	stream.Serialize(HalfDamageSmokeLocation2);
	stream.Serialize(GateCloseDelay);
	stream.Serialize(LightVisibility);
	stream.Serialize(DeployFacing);
	stream.Serialize(LightIntensity);
	stream.Serialize(LightRedTint);
	stream.Serialize(LightGreenTint);
	stream.Serialize(LightBlueTint);
	stream.Serialize(PrimaryFirePixelOffset);
	stream.Serialize(SecondaryFirePixelOffset);
	stream.Serialize(IsPrimaryFireDualOffset);
	stream.Serialize(QueueingCell);
	stream.Serialize(ToOverlay);
	// ToTile -- named by the rules, and resolved once the tile types are in place.
	stream.Serialize(BuildupFilename);
	stream.Serialize(PowersUpBuilding);
	stream.Serialize(FreeUnit);
	stream.Serialize(FoundationFace);
	stream.Serialize(IsCustomFoundation);
	stream.Serialize(CustomWidth);
	stream.Serialize(CustomHeight);
	stream.Serialize(CustomOccupy);
	stream.Serialize(CustomOutline);
	stream.Serialize(Adjacent);
	stream.Serialize(ToBuild);
	stream.Serialize(ExitCoordinate);
	stream.Serialize(TargetCoordOffset);
	// ExitList -- a shared exit table, re-attached by size as this loads.
	stream.Serialize(StartFace);
	stream.Serialize(Power);
	stream.Serialize(Drain);
	stream.Serialize(Size);
	stream.Serialize(ZHeight);
	stream.Serialize(MidPoint);
	stream.Serialize(DoorStages);
	stream.Serialize(Anims);
	stream.Serialize(AnimData);
	stream.Serialize(Upgrades);
	// DeployingAnim -- artwork, fetched from the mix files again as this loads.
	// RoofDeployingAnim -- artwork, fetched from the mix files again as this loads.
	// UnderDoorAnim
	// UnderRoofDoorAnim
	// RubbleShape
	// DoorAnim
	// SpecialZOverlay
	stream.Serialize(SpecialZOverlayZAdjust);
	// BibShape -- artwork, fetched from the mix files again as this loads.
	stream.Serialize(NormalZAdjust);
	stream.Serialize(AntiAirValue);
	stream.Serialize(AntiArmorValue);
	stream.Serialize(AntiInfantryValue);
	stream.Serialize(BuildCat);
	stream.Serialize(ZShapePointMove);
	// DrawRect -- worked out from the art by the first Get_Draw_Rect.
	if (stream.Is_Loading()) {
		DrawRect = RECT_NONE;
	}
	stream.Serialize(ExtraLight);
	stream.Serialize(IsCanTogglePower);
	stream.Serialize(HasSpotlight);
	stream.Serialize(SpotlightStartHeight);
	stream.Serialize(SpotlightDistance);
	stream.Serialize(IsTemple);
	stream.Serialize(IsPlug);
	stream.Serialize(IsHoverPad);
	stream.Serialize(IsBase);
	stream.Serialize(IsEligibileForAllyBuilding);
	stream.Serialize(IsBibbed);
	stream.Serialize(IsWall);
	stream.Serialize(ProtectWithWall);
	stream.Serialize(WantsExtraSpace);
	stream.Serialize(IsCaptureable);
	stream.Serialize(IsNeedsEngineer);
	stream.Serialize(IsCanBeOccupied);
	stream.Serialize(IsCanOccupyFire);
	stream.Serialize(IsShowOccupantPips);
	stream.Serialize(MaxNumberOccupants);
	stream.Serialize(UCPassThrough);
	stream.Serialize(UCFatalRate);
	stream.Serialize(UCDamageMultiplier);
	stream.Serialize(MuzzleFlash);
	stream.Serialize(IsPowered);
	stream.Serialize(IsPoweredSpecial);
	stream.Serialize(IsUnsellable);
	stream.Serialize(IsCloakablePowered);
	stream.Serialize(IsRadar);
	stream.Serialize(IsHasChargeAnim);
	stream.Serialize(IsSiloDamage);
	stream.Serialize(IsCanUnitRepair);
	stream.Serialize(IsCanUnitReload);
	stream.Serialize(IsOrePurifier);
	stream.Serialize(InfantryGainSelfHeal);
	stream.Serialize(UnitsGainSelfHeal);
	stream.Serialize(IsSpySat);
	stream.Serialize(IsCloning);
	stream.Serialize(IsCloningFacility);
	stream.Serialize(IsGrinding);
	stream.Serialize(IsReverseEngineersVictims);
	stream.Serialize(IsInfantryAbsorb);
	stream.Serialize(IsSpyable);
	stream.Serialize(IsUnitAbsorb);
	stream.Serialize(TunnelIndex);
	stream.Serialize(ExtraPowerBonus);
	stream.Serialize(ExtraPowerDrain);
	stream.Serialize(IsFactoryPlant);
	stream.Serialize(DamageFireOffset);
	stream.Serialize(DamageFireOffsetCount);
	stream.Serialize(InfantryCostBonus);
	stream.Serialize(UnitsCostBonus);
	stream.Serialize(AircraftCostBonus);
	stream.Serialize(BuildingsCostBonus);
	stream.Serialize(DefensesCostBonus);
	stream.Serialize(IsFlat);
	stream.Serialize(OccupyHeight);
	stream.Serialize(IsCanHideThings);
	stream.Serialize(AddOccupy);
	stream.Serialize(RemoveOccupy);
	stream.Serialize(IsDockUnload);
	stream.Serialize(IsRecoilless);
	stream.Serialize(IsHasStupidGuardMode);
	stream.Serialize(IsBridgeRepairHut);
	stream.Serialize(IsGate);
	stream.Serialize(SellTime);
	stream.Serialize(BuildupTime);
	stream.Serialize(IsGateUpSoundSet);
	stream.Serialize(GateUpSound);
	stream.Serialize(IsGateDownSoundSet);
	stream.Serialize(GateDownSound);
	stream.Serialize(IsSAM);
	stream.Serialize(IsConstructionYard);
	stream.Serialize(IsNukeSilo);
	stream.Serialize(IsRefinery);
	stream.Serialize(IsRefineryUseStorage);
	stream.Serialize(HarvesterScanCorrection);
	stream.Serialize(DegradePercentage);
	stream.Serialize(DegradeAmount);
	stream.Serialize(IsFactoryOwnersPermanent);
	stream.Serialize(PrismForwarding);
	stream.Serialize(IsWeeder);
	stream.Serialize(IsWeaponsFactory);
	stream.Serialize(IsLaserFencePost);
	stream.Serialize(IsLaserFence);
	stream.Serialize(IsFirestormWall);
	stream.Serialize(IsEngineFirestormWall);
	stream.Serialize(IsHospital);
	stream.Serialize(IsArmory);
	stream.Serialize(IsEMPulseCannon);
	stream.Serialize(IsChronoshiftVehicle);
	stream.Serialize(LightningRodModifier);
	stream.Serialize(IsTickTank);
	stream.Serialize(IsTurretAnimAVoxel);
	stream.Serialize(IsCloakGenerator);
	stream.Serialize(IsSensorArray);
	stream.Serialize(IsBunker);
	stream.Serialize(NumberImpassableRows);
	stream.Serialize(PsychicDetectionRadius);
	stream.Serialize(IsEligibleForDelayKill);
	stream.Serialize(BuildupSound);
	stream.Serialize(PackupSound);
	stream.Serialize(CaptureEvaEvent);
	stream.Serialize(IsConcentricRadialIndicator);
	stream.Serialize(CreateUnitSound);
	stream.Serialize(DelayedFireDelay);
	stream.Serialize(IsAnimDelayedFire);
	stream.Serialize(IsOverpowerable);
	stream.Serialize(IsClickRepairable);
	stream.Serialize(IsCrateBeneath);
	stream.Serialize(IsCrateBeneathMoney);
	stream.Serialize(IsLeaveRubble);
	stream.Serialize(IsCanC4);
	stream.Serialize(WorkingSound);
	stream.Serialize(NotWorkingSound);
	stream.Serialize(IsICBMLauncher);
	stream.Serialize(IsArtillary);
	stream.Serialize(IsHelipad);
	stream.Serialize(NumberOfDocks);
	stream.Serialize(DockingOffsets);
	stream.Serialize(DockUnloadCell);
	stream.Serialize(IsDockUnloadCellSet);
	stream.Serialize(DockUnloadFacing);
	stream.Serialize(IsGDIBarracks);
	stream.Serialize(IsNODBarracks);
	stream.Serialize(IsYuriBarracks);
	stream.Serialize(RefinerySmokeFrames);
	stream.Serialize(LostEvaEvent);
	stream.Serialize(MessageCapture);
	stream.Serialize(MessageLost);
	stream.Serialize(CursorSpy);
	stream.Serialize(IsEngineerRepairable);
	stream.Serialize(MassSelectable);
	stream.Serialize(IsUnitSell);
	stream.Serialize(IsPassable);
	stream.Serialize(IsSpyEffectCustom);
	stream.Serialize(IsSpyResetRadar);
	stream.Serialize(IsSpyRevealRadar);
	stream.Serialize(IsSpyKeepRadar);
	stream.Serialize(SpyPowerOutage);
	stream.Serialize(SpyStolenMoneyPercentage);
	stream.Serialize(SpyStolenMoneyAmount);
	stream.Serialize(IsSpyResetSuperweapons);
	stream.Serialize(SpySabotageDelay);
	stream.Serialize(SpySuperWeapon);
	stream.Serialize(IsSpySuperWeaponPermanent);
	stream.Serialize(SpyStolenTechIndex);
	stream.Serialize(IsSpyUndoReverseEngineer);
	stream.Serialize(IsSpyInfantryVeterancy);
	stream.Serialize(IsSpyVehicleVeterancy);
	stream.Serialize(IsSpyNavalVeterancy);
	stream.Serialize(IsSpyAircraftVeterancy);
	stream.Serialize(IsSpyBuildingVeterancy);
	stream.Serialize(IsSpyRevealProduction);
	stream.Serialize(AcademyInfantryVeterancy);
	stream.Serialize(AcademyAircraftVeterancy);
	stream.Serialize(AcademyVehicleVeterancy);
	stream.Serialize(AcademyBuildingVeterancy);
	stream.Serialize(AcademyTypes);
	stream.Serialize(AcademyIgnore);
	stream.Serialize(SuperWeapon);
	stream.Serialize(SuperWeapon2);
	stream.Serialize(SuperWeaponList);
	stream.Serialize(GateStages);
	stream.Serialize(PowersUpToLevel);
	stream.Serialize(VoxelBarrelFile);
	stream.Serialize(VoxelBarrelScale);
	stream.Serialize(VoxelBarrelOffsetToPitchPivotPoint);
	stream.Serialize(VoxelBarrelOffsetToRotatePivotPoint);
	stream.Serialize(VoxelBarrelOffsetToBuildingPivotPoint);
	stream.Serialize(VoxelBarrelOffsetToBarrelEnd);
	stream.Serialize(TurretChargeAnimRate);
	stream.Serialize(ChargedAnimTime);
	stream.Serialize(StartPitch);
	stream.Serialize(IsLimpetMine);
	stream.Serialize(IsMobileWar);
	stream.Serialize(IsMobileStealth);
	stream.Serialize(IsJuggernaut);
	stream.Serialize(IsCoreDefender);
	stream.Serialize(SolidHeight);
	stream.Serialize(IsBarrelAnimAVoxel);
	stream.Serialize(BarrelAnimZAdjust);
	stream.Serialize(IsTurretAnimExclusive);
	stream.Serialize(UnusedBTypeBool1);
	stream.Serialize(IsDamagedDoor);
	stream.Serialize(IsInvisibleInGame);
	stream.Serialize(IsTerrainPalette);
	stream.Serialize(IsCanPlaceAnywhere);
	stream.Serialize(IsExtraDamageStage);
	stream.Serialize(CanAIBuildThis);
	stream.Serialize(AIBuildCounts);
	stream.Serialize(AIExtraCounts);
	stream.Serialize(AIBaseNormal);
	stream.Serialize(IsAIInnerBase);
	stream.Serialize(IsBaseDefense);
	stream.Serialize(IsSortCameoAsBaseDefense);
	stream.Serialize(CloakRadiusInCells);
	stream.Serialize(IsDemandLoad);
	stream.Serialize(IsDemandLoadBuildup);
	stream.Serialize(IsFreeBuildup);
	stream.Serialize(IsThreatRatingNode);
	stream.Serialize(ProduceCashStartup);
	stream.Serialize(IsProduceCashStartupOneTime);
	stream.Serialize(ProduceCashAmount);
	stream.Serialize(ProduceCashDelay);
	stream.Serialize(ProduceCashBudget);
	stream.Serialize(IsProduceCashResetOnCapture);
	stream.Serialize(IsProduceCashDisplay);
	stream.Serialize(DisplayIncome);
	stream.Serialize(DisplayIncomeDelay);
	stream.Serialize(IsSecretLab);
	stream.Serialize(SecretInfantry);
	stream.Serialize(SecretUnit);
	stream.Serialize(SecretBuilding);
	stream.Serialize(SecretLabPossibleBoons);
	stream.Serialize(IsSecretLabGenerateOnCapture);
	stream.Serialize(RubbleDestroyed);
	stream.Serialize(IsRubbleDestroyedRemove);
	stream.Serialize(RubbleDestroyedOwner);
	stream.Serialize(RubbleDestroyedStrength);
	stream.Serialize(RubbleDestroyedAnim);
	stream.Serialize(TheaterImageFile);
}


ClassID BuildingTypeClass::Class_ID(void) const
{
	return(ClassID_BuildingTypeClass);
}


/// <summary>
/// Fetches the building type of the name specified, creating it if necessary.
/// </summary>
/// <param name="name">The name of the building type to find.</param>
/// <returns>Returns with a pointer to the building type, newly created if it did not
/// already exist.</returns>
BuildingTypeClass * BuildingTypeClass::Find_Or_Make(char const * name)
{
	return(TFind_Or_Make<BuildingTypeClass>(name, BuildingTypes));
}


/// <summary>
/// Performs the post load game fixups for the building types.
/// This routine sizes the shared cloaking surface so that it can serve the greediest
/// cloak radius any building asks for, and resolves the tile each building leaves behind.
/// </summary>
void BuildingTypeClass::Post_Load_Game(void)
{
	int maxcloak = 0;

	for (int sindex = 0; sindex < BuildingTypes.Count(); sindex++) {
		BuildingTypeClass * classptr = BuildingTypes[sindex];
		maxcloak = std::max<int>(maxcloak, classptr->CloakRadiusInCells);
	}

	if (maxcloak != 0) {
		delete CloakingSurface;
		CloakingSurface = new BSurface(maxcloak + 16, maxcloak + 16, 1);
	}

	Post_Read_Tile_Fixup();
}


/// <summary>
/// Reads an Ares custom foundation from an art section that sets Foundation=Custom.
/// Foundation.X and Foundation.Y give the width and height in cells, Foundation.0 onward list
/// the occupied cells, and FoundationOutline.Length cells from FoundationOutline.0 list the
/// cells around the building, which also serve as its exit cells. A missing cell list
/// defaults to the full rectangle, and a missing outline to the ring of cells around the
/// occupied ones. A section without a positive width and height leaves the stock size.
/// </summary>
void BuildingTypeClass::Read_Custom_Foundation(CCINIClass const & ini, char const * section)
{
	int width = ini.Get_Int(section, "Foundation.X", 0);
	int height = ini.Get_Int(section, "Foundation.Y", 0);
	if (width <= 0 || height <= 0) {
		return;
	}

	std::vector<FoundationCell> occupy;
	for (int index = 0; index < width * height; index++) {
		char entry[32];
		std::snprintf(entry, sizeof(entry), "Foundation.%d", index);
		if (!ini.Is_Present(section, entry)) {
			break;
		}
		Point2D point = ini.Get_Point(section, entry, Point2D(0, 0));
		occupy.push_back(FoundationCell{point.X, point.Y});
	}

	std::vector<FoundationCell> outline;
	int length = ini.Get_Int(section, "FoundationOutline.Length", 0);
	for (int index = 0; index < length; index++) {
		char entry[48];
		std::snprintf(entry, sizeof(entry), "FoundationOutline.%d", index);
		if (!ini.Is_Present(section, entry)) {
			break;
		}
		Point2D point = ini.Get_Point(section, entry, Point2D(0, 0));
		outline.push_back(FoundationCell{point.X, point.Y});
	}

	Foundation_Complete(width, height, occupy, outline);

	IsCustomFoundation = true;
	CustomWidth = width;
	CustomHeight = height;
	CustomOccupy.clear();
	for (FoundationCell const & cell : occupy) {
		CustomOccupy.push_back(Cell(cell.X, cell.Y));
	}
	CustomOccupy.push_back(REFRESH_EOL);

	// War factories read the eleventh exit cell directly, so a shorter outline is padded with list ends.
	CustomOutline.clear();
	for (FoundationCell const & cell : outline) {
		CustomOutline.push_back(Cell(cell.X, cell.Y));
	}
	do {
		CustomOutline.push_back(REFRESH_EOL);
	} while (CustomOutline.size() < 12);

	Size = BSIZE_FIRST;
	for (int index = BSIZE_FIRST; index < BSIZE_COUNT; index++) {
		if (SizeWidth[index] == width && SizeHeight[index] == height && index != BSIZE_33_REF) {
			Size = (BSizeType)index;
			break;
		}
	}
}


void BuildingTypeClass::Clear_Custom_Foundation(void)
{
	IsCustomFoundation = false;
	CustomWidth = 0;
	CustomHeight = 0;
	CustomOccupy.clear();
	CustomOutline.clear();
}


void BuildingTypeClass::Attach_Foundation_Lists(void)
{
	if (IsCustomFoundation && !CustomOccupy.empty() && !CustomOutline.empty()) {
		OccupyList = CustomOccupy.data();
		ExitList = CustomOutline.data();
	} else {
		IsCustomFoundation = false;
		OccupyList = OccupyLists[Size];
		ExitList = ExitLists[Size];
	}
}


/// <summary>
/// Fetches the list of cells that objects leave this building through.
/// </summary>
/// <returns>Returns with a pointer to the exit cell list that suits this building's
/// size.</returns>
Cell const * BuildingTypeClass::Exit_List(void) const
{
	if (IsCustomFoundation) {
		return(CustomOutline.data());
	}
	BSizeType size = Size;
	if (size == BSIZE_33_REF) {
		size = BSIZE_33;
	}
	return(ExitLists[size]);
}


/// <summary>
/// Fetches the rectangle that this building draws within.
/// This routine is used by the render logic to know how much screen area the building can
/// cover. Every piece of its art is taken into account -- the normal shapes, the
/// construction animation and the bib.
/// </summary>
/// <returns>Returns with the draw rectangle, or RECT_NONE if the building has no art.</returns>
Rect BuildingTypeClass::Get_Draw_Rect(void)
{
	int i;

	if (DrawRect != RECT_NONE) {
		return(DrawRect);
	}

	ShapeSet const * shape = (ShapeSet const *)Get_Image_Data();
	if (shape == NULL) {
		return(RECT_NONE);
	}

	int frames = shape->Get_Count();
	Rect rect = RECT_NONE;
	int width = shape->Get_Width();
	int height = shape->Get_Height();

	for (i = 0; i < frames; i++) {
		rect = Union(rect, shape->Get_Rect(i));
	}

	bool free_buildup = (BuildupData == NULL);
	ShapeSet const * buildup = (ShapeSet const *)Get_Buildup_Data();

	if (buildup != NULL) {
		frames = buildup->Get_Count();
		for (i = 0; i < frames; i++) {
			rect = Union(rect, buildup->Get_Rect(i));
		}
		if (free_buildup) {
			Free_Buildup_Data();
		}
	}

	if (BibShape != NULL) {
		Rect bibrect = BibShape->Get_Rect(0);
		rect = Union(rect, bibrect);
	}

	int x = rect.X - width / 2;
	int y = rect.Y - height / 2;
	DrawRect = Rect(x, y, rect.Width, rect.Height);

	return(DrawRect);
}


/// <summary>
/// Fetches the largest power drain in the list of building types.
/// </summary>
/// <param name="list">The list of building types to examine.</param>
/// <returns>Returns with the greatest drain found, or zero if the list holds none.</returns>
int BuildingTypeClass::Get_Max_Drain(DynamicVectorClass<BuildingTypeClass *> const & list)
{
	int maxdrain = 0;
	for (int i = 0; i < list.Count(); i++) {
		if (list[i]->Drain > maxdrain) {
			maxdrain = list[i]->Drain;
		}
	}
	return(maxdrain);
}


/// <summary>
/// Fetches the construction animation shapes for this building.
/// This routine will load the buildup art the first time it is asked for if this building
/// type was flagged to defer loading, and it prepares the construction animation timing
/// to suit whatever art it finds.
/// </summary>
/// <returns>Returns with a pointer to the buildup shape data, or NULL if there is
/// none.</returns>
void const * BuildingTypeClass::Get_Buildup_Data(void) const
{
	char fullname[MAX_PATH];

	if (BuildupData == NULL && IsDemandLoadBuildup) {
		if (!BuildupFilename.empty()) {
			_makepath(fullname, NULL, NULL, BuildupFilename, ".SHP");
			Theater_Naming_Convention(fullname, Scen->Theater);
			ShapeSet * data = NULL;
			{
				CCFileClass file(fullname);
				data = (ShapeSet *)Load_Alloc_Data(file);
			}
			// Generic art stands in when the theater has none, as Retrieve_Theater_Art does.
			if (data == NULL && fullname[0] != '\0' && fullname[1] != '\0') {
				fullname[1] = 'G';
				CCFileClass file(fullname);
				data = (ShapeSet *)Load_Alloc_Data(file);
			}
			((void const *&)BuildupData) = data;
			if (BuildupData != NULL) {
				int timedelay = 1;
				int count = ((ShapeSet const *)BuildupData)->Get_Count()/2;
				if (IsGate) {
					count = GateStages + 1;
				}
				if (count > 0) {
					timedelay = (Rule->BuildupTime * TICKS_PER_MINUTE) / count;
				}
				Init_Anim(BSTATE_CONSTRUCTION, 0, count, timedelay);
			}
		}
		return(BuildupData);
	}
	return(BuildupData);
}


/// <summary>
/// Frees the construction animation shapes for this building.
/// Only those building types that are flagged as worth discarding will actually give
/// their buildup art back.
/// </summary>
void BuildingTypeClass::Free_Buildup_Data(void)
{
	if (IsFreeBuildup && IsDemandLoadBuildup) {
		if (BuildupData != NULL) {
			Free_Demand_Loaded_Shape(BuildupData);
		}
	}
}


/// <summary>
/// Resolves the tile that each building type leaves behind.
/// This routine must wait until the isometric tile types have been loaded, since the
/// rule names a tile that does not exist before then.
/// </summary>
void BuildingTypeClass::Post_Read_Tile_Fixup(void)
{
	char buffer[60];

	for (int i = 0; i < BuildingTypes.Count(); i++) {
		BuildingTypeClass * building = BuildingTypes[i];
		buffer[0] = '\0';
		RuleINI->Get_String(building->Name(), "ToTile", NULL, buffer, sizeof(buffer));
		IsometricTileType ittype = IsometricTileTypeClass::From_Name(buffer);
		if (ittype >= ISOTILE_FIRST && ittype < IsometricTileTypes.Count()) {
			building->ToTile = IsometricTileTypes[ittype];
		}
	}
}


/// <summary>
/// Can this building undeploy regardless of circumstances?
/// This routine spots the building types that are allowed to pack themselves up even
/// where the usual undeploy restrictions would forbid it.
/// </summary>
/// <returns>bool; Is undeploying always permitted for this building?</returns>
bool BuildingTypeClass::Can_Always_Undeploy(void) const
{
	return(IsLimpetMine || IsMobileWar);
}


/// <summary>
/// Is this building the deployed form of a mobile unit?
/// </summary>
/// <returns>bool; Can this building undeploy back into a unit?</returns>
bool BuildingTypeClass::Is_Mobile_Deployer(void) const
{
	return(IsSensorArray || IsTickTank || IsICBMLauncher || IsArtillary || IsMobileStealth || IsJuggernaut || IsCoreDefender || IsLimpetMine);
}


/// <summary>
/// Does an EM pulse leave this type alone? Unset, a structure follows IsCoreDefender.
/// </summary>
bool BuildingTypeClass::Is_Immune_To_EMP(void) const
{
	return(IsImmuneToEMP.value_or(IsCoreDefender));
}


/// <summary>
/// The facing a unit must reach before it deploys into this building, and the facing the unit
/// takes when the building undeploys: DeployFacing, south unless set (read at 0x465D70 by
/// UnitClass::TryToDeploy, 0x7393C0, and BuildingClass::Mission_Selling, 0x449C30).
/// </summary>
Dir256 BuildingTypeClass::Deploy_Facing(void) const
{
	return(DeployFacing);
}


/// <summary>
/// Fetches the radius of the range ring this type shows while it is placed or stands nearby.
/// A psychic detector uses its detection radius, a gap generator its uncharged gap radius,
/// and a sensor array or cloak generator its cloak radius. Any other type uses the range of
/// its primary weapon, rounded down to whole cells.
/// </summary>
/// <returns>Returns with the radius in cells, or 0 when this type shows no ring.</returns>
int BuildingTypeClass::Radial_Indicator_Range(void) const
{
	if (PsychicDetectionRadius > 0) {
		return(PsychicDetectionRadius);
	}
	if (IsGapGenerator) {
		return(GapRadiusInCells);
	}
	if (IsSensorArray || IsCloakGenerator) {
		return(CloakRadiusInCells);
	}

	WeaponDataStruct const * weapon = Get_Weapon(0);
	if (weapon != NULL && weapon->Weapon != NULL && weapon->Weapon->Range > 0) {
		return(weapon->Weapon->Range / CELL_LEPTON);
	}
	return(0);
}


/// <summary>
/// Fetches the RTTI type of this object.
/// </summary>
/// <returns>Returns with RTTI_BUILDINGTYPE.</returns>
RTTIType BuildingTypeClass::Fetch_RTTI(void) const
{
	return(RTTI_BUILDINGTYPE);
}


/// <summary>
/// Fetches the heap identifier of this building type.
/// </summary>
/// <returns>Returns with the index of this type within the building type heap.</returns>
int BuildingTypeClass::Fetch_Heap_ID(void) const
{
	return(HeapID);
}


bool BuildingTypeClass::Has_Rubble_Destroyed(void) const
{
	return(RubbleDestroyed != NULL || IsRubbleDestroyedRemove);
}


// Ares refuses a Rubble.Destroyed type of another foundation, and a custom foundation never matches a stock one.
bool BuildingTypeClass::Same_Foundation(BuildingTypeClass const & other) const
{
	if (IsCustomFoundation != other.IsCustomFoundation) {
		return(false);
	}
	if (!IsCustomFoundation) {
		return(Size == other.Size);
	}
	return(CustomWidth == other.CustomWidth && CustomHeight == other.CustomHeight && CustomOccupy == other.CustomOccupy);
}


/// <summary>
/// Fetches the image and frame this structure's rubble is drawn with, or its shadow, and returns
/// whether it has any (BuildingTypeClass::Get_Rubble_Image, 0x45F160 and 0x45F1D0). A LeaveRubble
/// type uses frame 3 of its own image, so an image needs more than four frames before shadows.
/// </summary>
bool BuildingTypeClass::Get_Rubble_Image(ShapeSet const * & image, int & frame, bool shadow) const
{
	if (!IsLeaveRubble) {
		return(false);
	}
	if (RubbleShape != NULL) {
		// The shadow of an art-file rubble shape is reported as absent, though its frame is still set (BuildingTypeClass::Get_Rubble_Image, 0x45F1D0).
		image = RubbleShape;
		frame = shadow ? RubbleShape->Get_Count() / 2 : 0;
		return(!shadow);
	}
	image = (ShapeSet const *)Get_Image_Data();
	if (image == NULL || image->Get_Count() / 2 <= 3) {
		return(false);
	}
	frame = shadow ? image->Get_Count() / 2 + 3 : 3;
	return(true);
}
