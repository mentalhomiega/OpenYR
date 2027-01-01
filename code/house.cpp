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

/* $Header: /counterstrike/HOUSE.CPP 4     3/13/97 7:11p Steve_tall $ */
/***********************************************************************************************
 ***              C O N F I D E N T I A L  ---  W E S T W O O D  S T U D I O S               ***
 ***********************************************************************************************
 *                                                                                             *
 *                 Project Name : Command & Conquer                                            *
 *                                                                                             *
 *                    File Name : HOUSE.CPP                                                    *
 *                                                                                             *
 *                   Programmer : Joe L. Bostic                                                *
 *                                                                                             *
 *                   Start Date : May 21, 1994                                                 *
 *                                                                                             *
 *                  Last Update : November 4, 1996 [JLB]                                       *
 *                                                                                             *
 *---------------------------------------------------------------------------------------------*
 * Functions:                                                                                  *
 *   HouseClass::AI -- Process house logic.                                                    *
 *   HouseClass::AI_Aircraft -- Determines what aircraft to build next.                        *
 *   HouseClass::AI_Attack -- Handles offensive attack logic.                                  *
 *   HouseClass::AI_Base_Defense -- Handles maintaining a strong base defense.                 *
 *   HouseClass::AI_Building -- Determines what building to build.                             *
 *   HouseClass::AI_Fire_Sale -- Check for and perform a fire sale.                            *
 *   HouseClass::AI_Infantry -- Determines the infantry unit to build.                         *
 *   HouseClass::AI_Money_Check -- Handles money production logic.                             *
 *   HouseClass::AI_Power_Check -- Handle the power situation.                                 *
 *   HouseClass::AI_Unit -- Determines what unit to build next.                                *
 *   HouseClass::Abandon_Production -- Abandons production of item type specified.             *
 *   HouseClass::Active_Add -- Add an object to active duty for this house.                    *
 *   HouseClass::Active_Remove -- Remove this object from active duty for this house.          *
 *   HouseClass::Adjust_Capacity -- Adjusts the house Tiberium storage capacity.               *
 *   HouseClass::Adjust_Drain -- Adjust the power drain value of the house.                    *
 *   HouseClass::Adjust_Power -- Adjust the power value of the house.                          *
 *   HouseClass::Adjust_Threat -- Adjust threat for the region specified.                      *
 *   HouseClass::As_Pointer -- Converts a house number into a house object pointer.            *
 *   HouseClass::Assign_Handicap -- Assigns the specified handicap rating to the house.        *
 *   HouseClass::Attacked -- Lets player know if base is under attack.                         *
 *   HouseClass::Available_Money -- Fetches the total credit worth of the house.               *
 *   HouseClass::Begin_Production -- Starts production of the specified object type.           *
 *   HouseClass::Destroy_All -- destroys every object the house still owns                    *
 *   HouseClass::Can_Build -- General purpose build legality checker.                          *
 *   HouseClass::Clobber_All -- removes all objects for this house                             *
 *   HouseClass::Computer_Paranoid -- Cause the computer players to becom paranoid.            *
 *   HouseClass::Debug_Dump -- Dumps the house status data to the mono screen.                 *
 *   HouseClass::Detach -- Removes specified object from house tracking systems.               *
 *   HouseClass::Do_All_To_Hunt -- Send all units to hunt.                                     *
 *   HouseClass::Does_Enemy_Building_Exist -- Checks for enemy building of specified type.     *
 *   HouseClass::Expert_AI -- Handles expert AI processing.                                    *
 *   HouseClass::Factory_Count -- Fetches the number of factories for specified type.          *
 *   HouseClass::Factory_Counter -- Fetches a pointer to the factory counter value.            *
 *   HouseClass::Fetch_Factory -- Finds the factory associated with the object type specified. *
 *   HouseClass::Find_Build_Location -- Finds a suitable building location.                    *
 *   HouseClass::Find_Building -- Finds a building of specified type.                          *
 *   HouseClass::Find_Cell_In_Zone -- Finds a legal placement cell within the zone.            *
 *   HouseClass::Find_Nearest_Enemy_Unit_In_Spread -- Finds the nearest enemy vehicle.         *
 *   HouseClass::Fire_Sale -- Cause all buildings to be sold.                                  *
 *   HouseClass::Flag_Attach -- Attach flag to specified cell (or thereabouts).                *
 *   HouseClass::Flag_Attach -- Attaches the house flag the specified unit.                    *
 *   HouseClass::Flag_Remove -- Removes the flag from the specified target.                    *
 *   HouseClass::Flag_To_Die -- Flags the house to blow up soon.                               *
 *   HouseClass::Flag_To_Lose -- Flags the house to die soon.                                  *
 *   HouseClass::Flag_To_Win -- Flags the house to win soon.                                   *
 *   HouseClass::Get_Quantity -- Fetches the total number of aircraft of the specified type.   *
 *   HouseClass::Get_Quantity -- Gets the quantity of the building type specified.             *
 *   HouseClass::Harvested -- Adds Tiberium to the harvest storage.                            *
 *   HouseClass::HouseClass -- Constructor for a house object.                                 *
 *   HouseClass::Init -- init's in preparation for new scenario                                *
 *   HouseClass::Init_Data -- Initializes the multiplayer color data.                          *
 *   HouseClass::Is_Allowed_To_Ally -- Determines if this house is allied to make allies.      *
 *   HouseClass::Is_Ally -- Checks to see if the object is an ally.                            *
 *   HouseClass::Is_Ally -- Determines if the specified house is an ally.                      *
 *   HouseClass::Is_Hack_Prevented -- Is production of the specified type and id prohibted?    *
 *   HouseClass::Is_No_YakMig -- Determines if no more yaks or migs should be allowed.         *
 *   HouseClass::MPlayer_Defeated -- multiplayer; house is defeated                            *
 *   HouseClass::Make_Ally -- Make the specified house an ally.                                *
 *   HouseClass::Make_Enemy -- Make an enemy of the house specified.                           *
 *   HouseClass::Manual_Place -- Inform display system of building placement mode.             *
 *   HouseClass::One_Time -- Handles one time initialization of the house array.               *
 *   HouseClass::Place_Object -- Places the object (building) at location specified.           *
 *   HouseClass::Place_Special_Blast -- Place a special blast effect at location specified.    *
 *   HouseClass::Power_Fraction -- Fetches the current power output rating.                    *
 *   HouseClass::Production_Begun -- Records that production has begun.                        *
 *   HouseClass::Read_INI -- Reads house specific data from INI.                               *
 *   HouseClass::Recalc_Attributes -- Recalcs all houses existence bits.                       *
 *   HouseClass::Recalc_Center -- Recalculates the center point of the base.                   *
 *   HouseClass::Refund_Money -- Refunds money to back to the house.                           *
 *   HouseClass::Remap_Table -- Fetches the remap table for this house object.                 *
 *   HouseClass::Sell_Wall -- Tries to sell the wall at the specified location.                *
 *   HouseClass::Set_Factory -- Assign specified factory to house tracking.                    *
 *   HouseClass::Silo_Redraw_Check -- Flags silos to be redrawn if necessary.                  *
 *   HouseClass::Special_Weapon_AI -- Fires special weapon.                                    *
 *   HouseClass::Spend_Money -- Removes money from the house.                                  *
 *   HouseClass::Suggest_New_Building -- Examines the situation and suggests a building.       *
 *   HouseClass::Suggest_New_Object -- Determine what would the next buildable object be.      *
 *   HouseClass::Suggested_New_Team -- Determine what team should be created.                  *
 *   HouseClass::Super_Weapon_Handler -- Handles the super weapon charge and discharge logic.  *
 *   HouseClass::Suspend_Production -- Temporarily puts production on hold.                    *
 *   HouseClass::Tally_Score -- Fills in the score system for this round                       *
 *   HouseClass::Tiberium_Fraction -- Calculates the tiberium fraction of capacity.            *
 *   HouseClass::Tracking_Add -- Informs house of new inventory item.                          *
 *   HouseClass::Tracking_Remove -- Remove object from house tracking system.                  *
 *   HouseClass::Where_To_Go -- Determines where the object should go and wait.                *
 *   HouseClass::Which_Zone -- Determines what zone a coordinate lies in.                      *
 *   HouseClass::Which_Zone -- Determines which base zone the specified cell lies in.          *
 *   HouseClass::Which_Zone -- Determines which base zone the specified object lies in.        *
 *   HouseClass::Write_INI -- Writes the house data to the INI database.                       *
 *   HouseClass::Zone_Cell -- Finds the cell closest to the center of the zone.                *
 *   HouseClass::delete -- Deallocator function for a house object.                            *
 *   HouseClass::new -- Allocator for a house class.                                           *
 *   HouseClass::operator HousesType -- Conversion to HousesType operator.                     *
 *   HouseClass::~HouseClass -- Default destructor for a house object.                         *
 *   HouseStaticClass::HouseStaticClass -- Default constructor for house static class.         *
 *   HouseClass::AI_Raise_Money -- Raise emergency cash by selling buildings.                  *
 *   HouseClass::Random_Cell_In_Zone -- Find a (technically) legal cell in the zone specified. *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */

#include "always.h"
#include "perfstat.h"
#include "csf.h"

#include <cmath>

#include "autotest.h"
#include "house.h"

#include "_logic.h"
#include "_map.h"
#include "_rtti.h"
#include "_rules.h"
#include "_surface.h"
#include "_tactica.h"
#include "aircraft.h"
#include "airctype.h"
#include "advancedai/advancedai.h"
#include "advancedai/buildsite.h"
#include "advancedai/roles.h"
#include "armortypes.h"
#include "building.h"
#include "builtype.h"
#include "ccrand.h"
#include "objectkeyrules.h"
#include "cell.h"
#include "conquer.h"
#include "data.h"
#include "dbgprint.h"
#include "debugmode.h"
#include "ddist.h"
#include "dsurface.h"
#include "economyrules.h"
#include "factory.h"
#include "globals.h"
#include "gmmath.h"
#include "goptions.h"
#include "houstype.h"
#include "incdec.h"
#include "infantry.h"
#include "infatype.h"
#include "inline.h"
#include "ion.h"
#include "language/language.h"
#include "lightcon.h"
#include "limbobuilding.h"
#include "logic.h"
#include "modlobby.h"
#include "mono.h"
#include "mouse.h"
#include "mpmode.h"
#include "overtype.h"
#include "phobosrules.h"
#include "phobosbuilding.h"
#include "phobosbuildlimit.h"
#include "phobostechno.h"
#include "phobosupkeep.h"
#include "planeentry.h"
#include "playerdisplay.h"
#include "productionrules.h"
#include "quarry.h"
#include "revent.h"
#include "rules.h"
#include "savestream.h"
#include "scenario.h"
#include "playercolor.h"
#include "scheme.h"
#include "session.h"
#include "side.h"
#include "spawnhouse.h"
#include "sun.h"
#include "super.h"
#include "suprtype.h"
#include "swrules.h"
#include "surface.h"
#include "tactical.h"
#include "tag.h"
#include "taskforc.h"
#include "team.h"
#include "techtype.h"
#include "theater.h"
#include "theme.h"
#include "tiberium.h"
#include "tracker.h"
#include "trigger.h"
#include "trigtype.h"
#include "unit.h"
#include "unitservice.h"
#include "unittype.h"
#include "vector.h"
#include "vein.h"
#include "voc.h"
#include "vox.h"
#include "waypoint.h"

#include "color.hh"
#include "combat.h"
#include "lstorm.h"
#include "psydom.h"
#include "strategy.hh"

#include "shellmap.h"
#include "simmath.h"
#include "typelookup.h"
#include "watchstats.h"
#include "watchview.h"

#include <algorithm>
#include <limits>
#include <numeric>
#include <cassert>
#include <unordered_map>
#include <vector>


DynamicVectorClass<HouseClass::BuildChoiceClass *> HouseClass::BuildChoice;
bool HouseClass::TraceBuilding = false;


/***********************************************************************************************
 * HouseClass::HouseClass -- Constructor for a house object.                                   *
 *                                                                                             *
 *    This function is the constructor and it marks the house object                           *
 *    as being allocated.                                                                      *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/22/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
HouseClass::HouseClass(HouseTypeClass const * type) :
	BASECLASS(),
	HeapID(HOUSE_NONE),
	Class((HouseTypeClass *)type),
	HouseTags(),
	ConYards(),
	SecretLabs(),
	TunnelCargo(),
	Difficulty(Scen->CDifficulty),
	FirepowerBias(1.0),
	GroundspeedBias(1.0),
	AirspeedBias(1.0),
	ArmorBias(1.0),
	ROFBias(1.0),
	CostBias(1.0),
	BuildSpeedBias(1.0),
	RepairDelay(0.0),
	BuildDelay(0.0),
	ProductionMode(EVERYTHING),
	IsHuman(false),
	IsPlayerControl(false),
	IsStarted(false),
	IsNavalPlaceable(true),
	IsSide0TechStolen(false),
	IsSide1TechStolen(false),
	IsSide2TechStolen(false),
	IsBarracksInfiltrated(false),
	IsWarFactoryInfiltrated(false),
	IsNavalSpied(false),
	IsAircraftSpied(false),
	IsBuildingSpied(false),
	StolenTechs(0),
	PowerBlackout(0),
	IsPowerBlackout(false),
	PoweredUnitCenters(0),
	CountResourceGatherers(0),
	CountResourceDestinations(0),
	RadarBlackout(0),
	IsRadarBlackout(false),
	IsAlerted(false),
	IsAITriggersOn(false),
	IsBaseBuilding(false),
	IsDiscovered(false),
	IsDefeated(false),
	IsObserver(false),
	IsToDie(false),
	IsToLose(false),
	IsToWin(false),
	IsCivEvacuated(false),
	FirestormDefenseActivated(false),
	IsFirestormFromTrigger(false),
	IsThreatRatingNodeActive(false),
	IsRecalcNeeded(true),
	IPAddress(0),
	SquadID(0),
	LostConnection(false),
	SelectedPath(PATH_NONE),
	IsVisionary(false),
	IsSpySatActive(false),
	IsTiberiumShort(false),
	IsSpied(false),
	IsThieved(false),
	IsBuiltSomething(false),
	IsLowPowerAnnounced(false),
	IsResigner(false),
	IsGiverUpper(false),
	IsAllToHunt(false),
	IsParanoid(false),
	IsToLook(true),
	DidRepair(false),
	IQ(Control.IQ),
	State(STATE_BUILDUP),
	JustBuiltStructure(STRUCT_NONE),
	JustBuiltInfantry(INFANTRY_NONE),
	JustBuiltUnit(UNIT_NONE),
	JustBuiltAircraft(AIRCRAFT_NONE),
	Blockage(0),
	RepairTimer(0),
	AlertTime(0),
	BorrowedTime(0),
	CreditsSpent(0),
	HarvestedCredits(0),
	StolenBuildingsCredits(0),
	CurUnits(0),
	CurBuildings(0),
	CurInfantry(0),
	CurAircraft(0),
	Credits(0),
	Capacity(0),
	AircraftTotals(NULL),
	InfantryTotals(NULL),
	UnitTotals(NULL),
	BuildingTotals(NULL),
	DestroyedAircraft(NULL),
	DestroyedInfantry(NULL),
	DestroyedUnits(NULL),
	DestroyedBuildings(NULL),
	CapturedBuildings(NULL),
	TotalCrates(NULL),
	AircraftFactories(0),
	InfantryFactories(0),
	UnitFactories(0),
	BuildingFactories(0),
	NavalFactories(0),
	Power(0),
	Drain(0),
	AuxiliaryPower(0),
	AircraftFactory(NULL),
	InfantryFactory(NULL),
	UnitFactory(NULL),
	BuildingFactory(NULL),
	DefenseFactory(NULL),
	ShipFactory(NULL),
	FlagLocation(NULL),
	FlagHome(0,0),
	UnitsLost(0),
	BuildingsLost(0),
	WhoLastHurtMe(HOUSE_NONE),
	Center(0,0,0),
	SpawnWaypoint(-1),
	ComputerAI(ComputerAIType::CLASSIC),
	PlayStyle(PlayStyleType::BALANCED),
	Radius(0),
	LATime(0),
	LAEnemy(HOUSE_NONE),
	ToCapture(NULL),
	RadarSpied(),
	UnitsRevealedTo(),
	KeptRevealedTo(),
	PointTotal(0),
	PreferredTarget(QUARRY_ANYTHING),
	PreferredTargetCell(CELL_NONE),
	PreferredDefensiveCell(CELL_NONE),
	PreferredDefensiveCell2(CELL_NONE),
	PreferredDefensiveCellStartTime(-100),
	CenterOverride(CELL_NONE),
	BaseSpawnCell(CELL_NONE),
	Base_Edge(SOURCE_NORTH),
	Attack(),
	Enemy(HOUSE_NONE),
	ForcedEnemy(NO_FORCED_ENEMY),
	EnemyOnlyMode(-1),
	AngerNodes(),
	ScoutNodes(),
	AITimer(0),
	BuildStructure(STRUCT_NONE),
	BuildUnit(UNIT_NONE),
	BuildInfantry(INFANTRY_NONE),
	BuildAircraft(AIRCRAFT_NONE),
	RatioAITriggerTeam(100),
	RatioTeamAircraft(75),
	RatioTeamInfantry(75),
	RatioTeamUnits(75),
	BaseDefenseTeamCount(0),
	CurrentDropship(0),
	HasCloakGenerator(0),
	RecalcPower(true),
	RecalcRadar(true),
	RadarMode(RADAR_NORMAL),
	EMPDest(0,0),
	NukeDest(0,0),
	Allies(),
	DamageTime(TICKS_PER_MINUTE * Rule->DamageDelay),
	Degrades(-1),
	TeamTime(1),
	TeamDelay(-1),
	RepairBaseNodes{-1, -1, -1},
	TriggerTime(0),
	SpeakPowerDelay(1),
	SpeakMoneyDelay(1),
	SpeakMaxedDelay(1),
	IniName(NULL),
	Scheme(0),
	CustomColor(0),
	BaseAreaMap(0),
	field_10E20(0),
	field_10E28(1.0),
	DefenseCostMultiplier(1.0),
	EnemyArmorForcePrediction(0.33f),
	EnemyAirForcePrediction(0.33f),
	EnemyInfantryForcePrediction(0.34f),
	PowerSurplus(0)
{
	int index;

	Create_ID();

	if (Class) {
		Scheme = Class->Scheme;
	}

	AbstractTypePtrTracker.Add(this);
	FactoryPtrTracker.Add(this);
	WaypointPathPtrTracker.Add(this);
	TagPtrTracker.Add(this);
	Track_Object_Holder(this);

	HeapID = (HousesType)Houses.Count();

	if (type != NULL) {
		for (index = 0; index < Houses.Count(); index++) {

			Houses[index]->AngerNodes.Add(this);
			AngerNodes.Add(Houses[index]);

			Houses[index]->ScoutNodes.Add(this);
			ScoutNodes.Add(Houses[index]);
		}
	}

	Houses.Add(this);

	memset((void *)&Regions[0], 0x00, sizeof(Regions));

	/*
	**	Explicit in-place construction of the super weapons is
	**	required here because the default constructor for super
	**	weapons must serve as a no-initialization constructor (save/load reasons).
	*/
	for (index = 0; index < SuperWeaponTypes.Count(); index++) {
		SuperWeapon.Add(new SuperClass(SuperWeaponTypes[index], this));
	}

	memset(UnitsKilled, 0, sizeof(UnitsKilled));
	memset(BuildingsKilled, 0, sizeof(BuildingsKilled));
	IniName = Fetch_String(TXT_COMPUTER);	// Default computer name.
	memset((void *)&Regions[0], 0x00, sizeof(Regions));
	Note_Threat_Change();
	//Allies |= (1L << HeapID);
	Control.Allies.Set(this);

	/*
	**	Set the time of the first AI attack.
	*/
	int attack = Random_Pick(TICKS_PER_MINUTE/2, TICKS_PER_MINUTE*2);
	attack = int(attack * Rule->AttackDelay);
	Attack.Timer = attack;
	Attack.InitialAttack = attack;

	if (Session.Type == GAME_INTERNET) {
		AircraftTotals = new UnitTrackerClass(AircraftTypes.Count());
		InfantryTotals = new UnitTrackerClass(InfantryTypes.Count());
		UnitTotals = new UnitTrackerClass(UnitTypes.Count());
		BuildingTotals = new UnitTrackerClass(BuildingTypes.Count());

		DestroyedAircraft = new UnitTrackerClass(AircraftTypes.Count());
		DestroyedInfantry = new UnitTrackerClass(InfantryTypes.Count());
		DestroyedUnits = new UnitTrackerClass(UnitTypes.Count());
		DestroyedBuildings =new UnitTrackerClass(BuildingTypes.Count());

		CapturedBuildings = new UnitTrackerClass (BuildingTypes.Count());
		TotalCrates = new UnitTrackerClass (CRATE_COUNT);
	}

	for (index = 0; index < ARRAY_SIZE(Paths); index++) {
		Paths[index] = 0;
	}

	if (type != NULL) {
		IsThreatRatingNodeActive = true;
	}

	// A country that sits out the contest acts for none, so nothing is planned or built on its behalf.
	ActLike = HOUSE_NONE;
	if (Class != NULL && !Class->IsMultiplayPassive) {
		ActLike = Class->House;
	}
	OwnCountry = Class != NULL ? Class->House : HOUSE_NONE;
}


/// <summary>
/// Returns the first harvester type the house's acted country may own. Unlike
/// Preferred_Harvester, no slave miner stands in when the country lists none.
/// </summary>
/// <returns>Returns with the unit type, or NULL when the country owns no listed harvester.</returns>
UnitTypeClass const * HouseClass::Country_Unit(DynamicVectorClass<UnitTypeClass const *> const & list) const
{
	int mask = Acted_Mask();
	for (int i = 0; i < list.Count(); i++) {
		if ((mask & list[i]->Ownable) != 0) {
			return(list[i]);
		}
	}
	return(NULL);
}

// Uses only the acted-country mask. Can_Make_Money, AI, Check_Raise_Money and AI_Raise_Money use this
// lookup; Preferred_Harvester and AI_Unit use Get_First_Acted, which also applies RequiredHouses,
// ForbiddenHouses and the planning side.
UnitTypeClass const * HouseClass::Country_Harvester(void) const
{
	return(Country_Unit(Rule->HarvesterUnit));
}


/// <summary>
/// Picks the unit this house builds to bring ore home.
/// The first harvester the house's country may own wins. A country that may own none, such as
/// Yuri's, builds the slave miner that its refinery packs up into instead.
/// </summary>
/// <returns>Returns with the unit type, or the first listed harvester when the house can field
/// no miner at all.</returns>
UnitTypeClass const * HouseClass::Preferred_Harvester(void) const
{
	UnitTypeClass const * harvester = Get_First_Acted(Rule->HarvesterUnit);
	if (harvester == NULL) {
		BuildingTypeClass const * refinery = Get_First_Acted(Rule->BuildRefinery);
		if (refinery != NULL && refinery->UndeploysInto != NULL) {
			return(refinery->UndeploysInto);
		}
		harvester = Get_Preferred(Rule->HarvesterUnit);
	}
	return(harvester);
}


/// <summary>
/// Is the unit type one this house builds to bring ore home?
/// </summary>
/// <param name="type">The unit type to test.</param>
/// <returns>Is it a listed harvester, or the slave miner this house builds in place of one?</returns>
bool HouseClass::Is_Harvester_Unit(UnitTypeClass const * type) const
{
	return(Rule->HarvesterUnit.Is_In_List(type) || type == Preferred_Harvester());
}


/// <summary>
/// Counts the objects this house owns that gather ore: harvesters, slave miners, and the
/// refinery a slave miner has deployed into.
/// </summary>
/// <returns>Returns with the number of ResourceGatherer objects on the map.</returns>
int HouseClass::Count_Resource_Gatherers(void) const
{
	return(CountResourceGatherers);
}


/// <summary>
/// Can this house still bring in money?
/// This routine is used by the base building logic to decide whether the house owns, or can
/// afford to build, the refinery and harvester it needs to keep its income flowing. A house
/// that answers no must put what credits it has toward fixing that before anything else.
/// </summary>
/// <returns>bool; Is the house able to keep earning credits?</returns>
bool HouseClass::Can_Make_Money(void)
{
	/*
	 * Follows gamemd's HouseClass::ShouldBuildHarvester (FUN_004f6540). With no refinery and no
	 * harvester that can be built, gamemd has no price to compare with and faults; this keeps the
	 * answer yes there, as before.
	 */
	int credits = Available_Money();
	bool has_refinery = CountResourceDestinations > 0;
	bool has_gatherer = Count_Resource_Gatherers() > 0;
	bool has_factory = Owns_Any(ABQuantity, Rule->BuildWeapons);
	bool has_base = ConYards.Count() > 0;

	UnitTypeClass const * base_unit = Country_Unit(Rule->BaseUnit);
	if (base_unit != NULL && AUQuantity.Value(base_unit->HeapID) > 0) {
		has_base = true;
	}

	if (has_refinery && has_gatherer) {
		return(true);
	}

	BuildingTypeClass const * refinery = Get_First_Acted(Rule->BuildRefinery);
	BuildingTypeClass const * factory = Get_First_Acted(Rule->BuildWeapons);
	UnitTypeClass const * harvester = Country_Harvester();
	if (refinery == NULL && harvester == NULL) {
		return(true);
	}

	int factorycost = factory != NULL ? factory->Cost_Of(this) : 0;

	if (refinery == NULL) {
		if (has_gatherer) {
			return(true);
		}
		int harvcost = harvester->Cost_Of(this);
		if (has_factory && credits >= harvcost) {
			return(true);
		}
		return(has_base && credits >= harvcost + factorycost);
	}

	int refcost = refinery->Cost_Of(this);

	if (harvester == NULL) {
		if (has_gatherer) {
			return(true);
		}
		return(has_base && credits >= refcost);
	}

	int harvcost = harvester->Cost_Of(this);
	if (!has_refinery) {
		return(has_base && credits > refcost);
	}
	if (has_factory && credits >= harvcost) {
		return(true);
	}
	if (!has_base) {
		return(false);
	}
	if (credits >= harvcost + factorycost) {
		return(true);
	}
	return(credits >= refcost);
}


/***********************************************************************************************
 * HouseClass::Available_Money -- Fetches the total credit worth of the house.                 *
 *                                                                                             *
 *    Use this routine to determine the total credit value of the house. This is the sum of    *
 *    the harvested Tiberium in storage and the initial unspent cash reserves.                 *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns with the total credit value of the house.                                  *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   01/25/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
int HouseClass::Available_Money(void)
{
	return(Credits + Tiberium.Get_Total_Value());
}


/// <summary>
/// Fetches the unused tiberium storage of this house.
/// </summary>
/// <returns>Returns with the amount of tiberium the house still has room for.</returns>
int HouseClass::Available_Storage(void)
{
	return(Capacity - Tiberium.Get_Total_Amount());
}


/// <summary>
/// Fetches the power production of this house's base.
/// </summary>
/// <returns>Returns with the power that the house's buildings produce.</returns>
int HouseClass::Power_Output(void)
{
	return(Power);
}


/// <summary>
/// Fetches the power draw of this house's base.
/// </summary>
/// <returns>Returns with the power that the house's buildings consume.</returns>
int HouseClass::Power_Drain(void)
{
	return(Drain);
}


/***********************************************************************************************
 * HouseClass::Tiberium_Fraction -- Calculates the tiberium fraction of capacity.              *
 *                                                                                             *
 *    This will calculate the current tiberium (gold) load as a ratio of the maximum storage   *
 *    capacity.                                                                                *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns the current tiberium storage situation as a ratio of load over capacity.   *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/31/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
double HouseClass::Tiberium_Fraction(void) const
{
	if (Tiberium.Get_Total_Amount() == 0) {
		return(0.f);
	}
	return((double)Tiberium.Get_Total_Amount() / Capacity);
}


/***********************************************************************************************
 * HouseClass::One_Time -- Handles one time initialization of the house array.                 *
 *                                                                                             *
 *    This basically calls the constructor for each of the houses in the game. All other       *
 *    data specific to the house is initialized when the scenario is loaded.                   *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   Only call this ONCE at the beginning of the game.                               *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   12/09/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
void HouseClass::One_Time(void)
{
	// empty
}


/***********************************************************************************************
 * HouseClass::Assign_Handicap -- Assigns the specified handicap rating to the house.          *
 *                                                                                             *
 *    The handicap rating will affect combat, movement, and production for the house. It can   *
 *    either make it more or less difficult for the house (controlled by the handicap value).  *
 *                                                                                             *
 * INPUT:   handicap -- The handicap value to assign to this house. The default value for      *
 *                      a house is DIFF_NORMAL.                                                *
 *                                                                                             *
 * OUTPUT:  Returns with the old handicap value.                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/09/1996 JLB : Created.                                                                 *
 *   10/22/1996 JLB : Uses act like value for multiplay only.                                  *
 *=============================================================================================*/
DiffType HouseClass::Assign_Handicap(DiffType handicap)
{
	DiffType old = Difficulty;
	Difficulty = handicap;

	if (Session.Type != GAME_NORMAL) {
		HouseTypeClass const * hptr = Class;
		FirepowerBias = hptr->FirepowerBias;
		GroundspeedBias = hptr->GroundspeedBias * Rule->Diff[handicap].GroundspeedBias * Rule->GameSpeedBias;
		AirspeedBias = hptr->AirspeedBias * Rule->Diff[handicap].AirspeedBias * Rule->GameSpeedBias;
		ROFBias = hptr->ROFBias;
		CostBias = hptr->CostBias * Rule->Diff[handicap].CostBias;
		RepairDelay = Rule->Diff[handicap].RepairDelay;
		BuildDelay = Rule->Diff[handicap].BuildDelay;
		BuildSpeedBias = hptr->BuildSpeedBias * Rule->Diff[handicap].BuildSpeedBias * Rule->GameSpeedBias;
	} else {
		FirepowerBias = 1.0;
		GroundspeedBias = Rule->Diff[handicap].GroundspeedBias * Rule->GameSpeedBias;
		AirspeedBias = Rule->Diff[handicap].AirspeedBias * Rule->GameSpeedBias;
		ROFBias = 1.0;
		CostBias = Rule->Diff[handicap].CostBias;
		RepairDelay = Rule->Diff[handicap].RepairDelay;
		BuildDelay = Rule->Diff[handicap].BuildDelay;
		BuildSpeedBias = Rule->Diff[handicap].BuildSpeedBias * Rule->GameSpeedBias;
	}

	// Unlike gamemd, the difficulty's FirePower= and ROF= are left out of the figures above, so that
	// difficulty never changes what a unit can do.

	// Filled as in gamemd, where the damage path never reads it.
	ArmorBias = (Session.Type != GAME_NORMAL ? Class->ArmorBias : 1.0) * Rule->Diff[handicap].ArmorBias;

	TeamTime = 175 * HeapID + Rule->TeamDelays[handicap];

	return(old);
}


/***********************************************************************************************
 * HouseClass::~HouseClass -- House class destructor                                           *
 *                                                                                             *
 *                                                                                             *
 *                                                                                             *
 * INPUT:    Nothing                                                                           *
 *                                                                                             *
 * OUTPUT:   Nothing                                                                           *
 *                                                                                             *
 * WARNINGS: None                                                                              *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *    8/6/96 4:48PM ST : Created                                                               *
 *=============================================================================================*/
HouseClass::~HouseClass (void)
{
	int index;

	Detach_This_From_All(this);
	Class = NULL;
	for (index = 0; index < ARRAY_SIZE(Paths); index++) {
		delete Paths[index];
		Paths[index] = NULL;
	}

	if (Session.Type == GAME_INTERNET) {
		delete AircraftTotals;
		delete InfantryTotals;
		delete UnitTotals;
		delete BuildingTotals;
		delete DestroyedAircraft;
		delete DestroyedInfantry;
		delete DestroyedUnits;
		delete DestroyedBuildings;
		delete CapturedBuildings;
		delete TotalCrates;
	}

	for (index = 0; index < SuperWeapon.Count(); index++) {
		delete SuperWeapon[index];
	}
	SuperWeapon.Clear();

	// A tag removes itself from this list as it dies; a slot a failed load left empty is
	// removed here, or the list would never drain.
	while (HouseTags.Count() > 0) {
		TagClass * const tag = HouseTags[0];
		if (tag == nullptr) {
			HouseTags.Delete_Index(0);
		} else {
			delete tag;
		}
	}

	AbstractTypePtrTracker.Delete(this);
	FactoryPtrTracker.Delete(this);
	WaypointPathPtrTracker.Delete(this);
	TagPtrTracker.Delete(this);
	Untrack_Object_Holder(this);

	if (UnusedHouse == this) {
		UnusedHouse = NULL;
	}

	Houses.Delete(this);
}


#ifdef _DEBUG

/// <summary>
/// Prints the defense ratings of a zone to the debug screen.
/// This routine lays out one zone's line of statistics for the house debug dump.
/// </summary>
/// <param name="x">The mono screen column to print at.</param>
/// <param name="y">The mono screen row to print at.</param>
/// <param name="zone">The zone whose defense ratings should be printed.</param>
/// <param name="mono">The mono screen to print to.</param>
void HouseClass::Print_Zone_Stats(int x, int y, ZoneType zone, MonoClass * mono) const
{
	mono->Set_Cursor(x, y);
	mono->Printf("A:%-5d I:%-5d V:%-5d", ZoneInfo[zone].AirDefense, ZoneInfo[zone].InfantryDefense, ZoneInfo[zone].ArmorDefense);
}


/***********************************************************************************************
 * HouseClass::Debug_Dump -- Dumps the house status data to the mono screen.                   *
 *                                                                                             *
 *    This utility function will output the current status of the house class to the mono      *
 *    screen. Through this information bugs may be fixed or detected.                          *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/31/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
void HouseClass::Debug_Dump(MonoClass * mono) const
{
	mono->Set_Cursor(0, 0);

	mono->Set_Cursor(1, 1);mono->Printf("[%d]%14.14s", Class->House, Class->Name());
	mono->Set_Cursor(20, 1);mono->Printf("[%d]%13.13s", ActLike, ActLike != HOUSE_NONE ? HouseTypes[ActLike]->Name() : "<none>");
	mono->Set_Cursor(39, 1);mono->Printf("%2d", Control.TechLevel);
	mono->Set_Cursor(45, 1);mono->Printf("%2d", Difficulty);
	mono->Set_Cursor(52, 1);mono->Printf("%2d", State);
	mono->Set_Cursor(58, 1);mono->Printf("%2d", Blockage);
	mono->Set_Cursor(65, 1);mono->Printf("%2d", IQ);
	mono->Set_Cursor(72, 1);mono->Printf("%5d", (int)RepairTimer);

	mono->Set_Cursor(10, 3);mono->Printf("%8.8s", (BuildAircraft == AIRCRAFT_NONE) ? " " : AircraftTypes[BuildAircraft]->Graphic_Name());
	mono->Set_Cursor(21, 3);mono->Printf("%3d", CurAircraft);
	mono->Set_Cursor(27, 3);mono->Printf("%8d", Credits);
	mono->Set_Cursor(37, 3);mono->Printf("%5d", Power);
	mono->Set_Cursor(45, 3);mono->Printf("%04X", (unsigned)RadarSpied.Raw());
	mono->Set_Cursor(52, 3);mono->Printf("%5d", PointTotal);
	mono->Set_Cursor(62, 3);mono->Printf("%5d", (int)TeamTime);
	mono->Set_Cursor(71, 3);mono->Printf("%5d", (int)AlertTime);

	mono->Set_Cursor(10, 5);mono->Printf("%8.8s", (BuildStructure == STRUCT_NONE) ? " " : BuildingTypes[BuildStructure]->Graphic_Name());
	mono->Set_Cursor(21, 5);mono->Printf("%3d", CurBuildings);
	mono->Set_Cursor(27, 5);mono->Printf("%8d", Tiberium.Get_Total_Amount());
	mono->Set_Cursor(37, 5);mono->Printf("%5d", Drain);
	mono->Set_Cursor(44, 5);mono->Printf("%16.16s", Name_From_Quarry(PreferredTarget));
	mono->Set_Cursor(62, 5);mono->Printf("%5d", (int)TriggerTime);
	mono->Set_Cursor(71, 5);mono->Printf("%5d", (int)BorrowedTime);

	mono->Set_Cursor(10, 7);mono->Printf("%8.8s", (BuildUnit == UNIT_NONE) ? " " : UnitTypes[BuildUnit]->Graphic_Name());
	mono->Set_Cursor(21, 7);mono->Printf("%3d", CurUnits);
	mono->Set_Cursor(27, 7);mono->Printf("%8d", Control.InitialCredits);
	mono->Set_Cursor(38, 7);mono->Printf("%5d", UnitsLost);
	mono->Set_Cursor(44, 7);mono->Printf("%08X", (unsigned)Allies.Raw());
	mono->Set_Cursor(71, 7);mono->Printf("%5d", (int)Attack.Timer);

	mono->Set_Cursor(10, 9);mono->Printf("%8.8s", (BuildInfantry == INFANTRY_NONE) ? " " : InfantryTypes[BuildInfantry]->Graphic_Name());
	mono->Set_Cursor(21, 9);mono->Printf("%3d", CurInfantry);
	mono->Set_Cursor(27, 9);mono->Printf("%8d", Capacity);
	mono->Set_Cursor(38, 9);mono->Printf("%5d", BuildingsLost);
	mono->Set_Cursor(45, 9);mono->Printf("%4d", Radius / CELL_LEPTON_W);
	mono->Set_Cursor(71, 9);mono->Printf("%5d", (int)AITimer);

	mono->Set_Cursor(54, 11);mono->Printf("%04X", Center.As_Cell());
	mono->Set_Cursor(71, 11);mono->Printf("%5d", (int)DamageTime);

	for (int index = 0; index < ARRAY_SIZE(Scen->GlobalFlags); index++) {
		mono->Set_Cursor(1+index, 15);
		if (Scen->GlobalFlags[index].Value) {
			mono->Print("1");
		} else {
			mono->Print("0");
		}
		if (index >= 24) break;
	}
	if (Enemy != HOUSE_NONE) {
		char const * name = "";
		mono->Set_Cursor(53, 15);mono->Printf("[%d]%21.21s", Enemy, HouseTypes[Enemy]->Name());
	}

	Print_Zone_Stats(27, 11, ZONE_NORTH, mono);
	Print_Zone_Stats(27, 13, ZONE_CORE, mono);
	Print_Zone_Stats(27, 15, ZONE_SOUTH, mono);
	Print_Zone_Stats(1, 13, ZONE_WEST, mono);
	Print_Zone_Stats(53, 13, ZONE_EAST, mono);

	mono->Fill_Attrib(1, 18, 12, 1, IsHuman ? MonoClass::INVERSE : MonoClass::NORMAL);
	mono->Fill_Attrib(1, 19, 12, 1, IsPlayerControl ? MonoClass::INVERSE : MonoClass::NORMAL);
	mono->Fill_Attrib(1, 20, 12, 1, IsAlerted ? MonoClass::INVERSE : MonoClass::NORMAL);
	mono->Fill_Attrib(1, 21, 12, 1, IsDiscovered ? MonoClass::INVERSE : MonoClass::NORMAL);

	mono->Fill_Attrib(14, 17, 12, 1, IsDefeated ? MonoClass::INVERSE : MonoClass::NORMAL);
	mono->Fill_Attrib(14, 18, 12, 1, IsToDie ? MonoClass::INVERSE : MonoClass::NORMAL);
	mono->Fill_Attrib(14, 19, 12, 1, IsToWin ? MonoClass::INVERSE : MonoClass::NORMAL);
	mono->Fill_Attrib(14, 20, 12, 1, IsToLose ? MonoClass::INVERSE : MonoClass::NORMAL);
	mono->Fill_Attrib(14, 21, 12, 1, IsCivEvacuated ? MonoClass::INVERSE : MonoClass::NORMAL);
	mono->Fill_Attrib(14, 22, 12, 1, IsRecalcNeeded ? MonoClass::INVERSE : MonoClass::NORMAL);

	mono->Fill_Attrib(27, 17, 12, 1, IsVisionary ? MonoClass::INVERSE : MonoClass::NORMAL);
	mono->Fill_Attrib(27, 18, 12, 1, IsTiberiumShort ? MonoClass::INVERSE : MonoClass::NORMAL);
	mono->Fill_Attrib(27, 19, 12, 1, IsSpied ? MonoClass::INVERSE : MonoClass::NORMAL);
	mono->Fill_Attrib(27, 20, 12, 1, IsThieved ? MonoClass::INVERSE : MonoClass::NORMAL);
	mono->Fill_Attrib(27, 22, 12, 1, IsStarted ? MonoClass::INVERSE : MonoClass::NORMAL);

	mono->Fill_Attrib(40, 17, 12, 1, IsResigner ? MonoClass::INVERSE : MonoClass::NORMAL);
	mono->Fill_Attrib(40, 18, 12, 1, IsGiverUpper ? MonoClass::INVERSE : MonoClass::NORMAL);
	mono->Fill_Attrib(40, 19, 12, 1, IsBuiltSomething ? MonoClass::INVERSE : MonoClass::NORMAL);
	mono->Fill_Attrib(40, 20, 12, 1, IsBaseBuilding ? MonoClass::INVERSE : MonoClass::NORMAL);
}
#endif


/***********************************************************************************************
 * HouseStaticClass::HouseStaticClass -- Default constructor for house static class.           *
 *                                                                                             *
 *    This is the default constructor that initializes all the values to their default         *
 *    settings.                                                                                *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/31/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
HouseStaticClass::HouseStaticClass(void) :
	IQ(0),
	TechLevel(1),
	Allies(),
	InitialCredits(0),
	Edge(SOURCE_NORTH)
{
}


/// <summary>
/// Reports whether the superweapons option withholds a building, which is a structure whose
/// superweapon the shell can disable. Withheld, it cannot be built, and its superweapon is not
/// granted, while the option is off. A building the rules list in BuildTech is never withheld.
/// </summary>
bool Is_Withheld_Superweapon_Building(BuildingTypeClass const * type)
{
	if (Session.Options.SWAllowed || type->SuperWeapon == SUPER_NONE) return(false);
	if (Rule->BuildTech.Is_In_List(type)) return(false);
	return(SuperWeaponTypes[type->SuperWeapon]->IsDisableableFromShell);
}


/// <summary>
/// Whether the house owns an object that keeps it in a short game: one whose type sets
/// KeepAlive=yes, or by default a building that is neither Insignificant nor DontScore (Ares).
/// With explicit_only, only an object whose type sets KeepAlive=yes counts. With buildings_only,
/// only a building counts.
/// </summary>
bool HouseClass::Has_Keep_Alive(bool explicit_only, bool buildings_only) const
{
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass const * techno = Technos[index];
		if (techno->House != this || !techno->IsActive || techno->Strength <= 0) {
			continue;
		}
		bool const is_building = techno->RTTI == RTTI_BUILDING;
		if (buildings_only && !is_building) {
			continue;
		}
		signed char const keep = techno->TClass->KeepAlive;
		if (keep > 0 || (!explicit_only && keep < 0 && Rule->PhobosGeneral.Is_Kept_Alive_By(*techno->TClass))) {
			return(true);
		}
	}
	return(false);
}


/// <summary>
/// Whether the house owns an object that Ares's All KeepAlives Destroyed events (87 and 88) count:
/// a KeepAlive object, and for all objects a BaseUnit vehicle too. With buildings_only, only a
/// KeepAlive building counts.
/// </summary>
bool HouseClass::Has_Keep_Alive_Object(bool buildings_only) const
{
	return(Has_Keep_Alive(false, buildings_only) || (!buildings_only && Count_Owned(UQuantity, Rule->BaseUnit) > 0));
}


CargoClass & HouseClass::Tunnel_Cargo(int network)
{
	assert(network >= 0);
	if ((int)TunnelCargo.size() <= network) {
		TunnelCargo.resize(network + 1);
	}
	return(TunnelCargo[network]);
}


CargoClass const & HouseClass::Tunnel_Cargo(int network) const
{
	static CargoClass const empty;
	return(network >= 0 && network < (int)TunnelCargo.size() ? TunnelCargo[network] : empty);
}


/// <summary>
/// Whether one of this house's tech secret labs offers the type.
/// The house may then build it without its prerequisites, tech level or house limits.
/// </summary>
bool HouseClass::Is_Secret_Item(ObjectTypeClass const * type) const
{
	for (int index = 0; index < SecretLabs.Count(); index++) {
		BuildingClass const * lab = SecretLabs[index];
		if (lab->House == this && lab->Is_In_Service() && lab->Secret_Item() == type) {
			return(true);
		}
	}
	return(false);
}


static bool Owns_Prerequisite(HouseClass const & house, int pre);


/// <summary>
/// Whether this house has a structure of the type's PrerequisiteOverride list in service.
/// An entry counts as it does in a Prerequisite list.
/// </summary>
bool HouseClass::Owns_Prerequisite_Override(TechnoTypeClass const * type) const
{
	for (int index = 0; index < type->PrerequisiteOverride.Count(); index++) {
		if (Owns_Prerequisite(*this, type->PrerequisiteOverride[index])) {
			return(true);
		}
	}
	return(false);
}


/// <summary>
/// Whether this house reverse engineered the type, so that it builds it without the type's
/// prerequisites, tech level, stolen tech and house limits (Ares).
/// </summary>
bool HouseClass::Is_Reversed(ObjectTypeClass const * type) const
{
	for (std::string const & name : ReversedTypes) {
		if (stricmp(name.c_str(), type->Name()) == 0) {
			return(true);
		}
	}
	return(false);
}


/// <summary>
/// Records a reverse engineered type. Returns false when the house already had it.
/// </summary>
bool HouseClass::Add_Reversed(TechnoTypeClass const * type)
{
	if (type == NULL || Is_Reversed(type)) {
		return(false);
	}
	ReversedTypes.push_back(type->Name());
	Production_Status_Changed();
	return(true);
}


template<typename T>
static T * First_Type_Named(DynamicVectorClass<T *> const & types, char const * name)
{
	for (int index = 0; index < types.Count(); index++) {
		if (stricmp(types[index]->Name(), name) == 0) {
			return(types[index]);
		}
	}
	return(NULL);
}


/// <summary>
/// Teaches this house the type of a captured object, or the type it names as ReversedAs (Ares), and announces it to the player.
/// </summary>
/// <returns>bool; Did the house learn something new?</returns>
bool HouseClass::Reverse_Engineer(TechnoTypeClass const * type)
{
	if (!type->IsCanBeReversed) {
		return(false);
	}
	TechnoTypeClass const * learned = type;
	if (!type->ReversedAs.empty()) {
		// Vehicles are searched first, then infantry, then aircraft; structures are never learned.
		char const * const reversed = type->ReversedAs.c_str();
		learned = First_Type_Named(UnitTypes, reversed);
		if (learned == NULL) learned = First_Type_Named(InfantryTypes, reversed);
		if (learned == NULL) learned = First_Type_Named(AircraftTypes, reversed);
	}
	if (!Add_Reversed(learned)) {
		return(false);
	}
	AUTOTEST_LOG("%s learns %s by reverse engineering\n", Class->Name(), learned->Name());
	if (Is_Player_Control()) {
		Speak_Eva(type->RTTI == RTTI_INFANTRYTYPE ? "EVA_ReverseEngineeredInfantry" : "EVA_ReverseEngineeredVehicle");
		Speak_Eva("EVA_NewTechnologyAcquired");
	}
	return(true);
}


/// <summary>
/// Whether this house reverse engineered the type, or the type that it learns in its place (ReversedAs).
/// </summary>
bool HouseClass::Has_Reversed_Version(TechnoTypeClass const * type) const
{
	return(Is_Reversed(type) || std::any_of(ReversedTypes.begin(), ReversedTypes.end(),
		[type](std::string const & name) { return(stricmp(name.c_str(), type->ReversedAs.c_str()) == 0); }));
}


int HouseClass::Active_Count(TechnoTypeClass const * type) const
{
	int const id = type->Fetch_Heap_ID();
	switch (type->RTTI) {
		case RTTI_BUILDINGTYPE: return(ABQuantity.Value(id));
		case RTTI_UNITTYPE: return(AUQuantity.Value(id));
		case RTTI_INFANTRYTYPE: return(AIQuantity.Value(id));
		case RTTI_AIRCRAFTTYPE: return(AAQuantity.Value(id));
		default: return(0);
	}
}


int HouseClass::Owned_Count(TechnoTypeClass const * type) const
{
	int const id = type->Fetch_Heap_ID();
	switch (type->RTTI) {
		case RTTI_BUILDINGTYPE: return(OwnedBQuantity.Value(id));
		case RTTI_UNITTYPE: return(OwnedUQuantity.Value(id));
		case RTTI_INFANTRYTYPE: return(OwnedIQuantity.Value(id));
		case RTTI_AIRCRAFTTYPE: return(OwnedAQuantity.Value(id));
		default: return(0);
	}
}


// The tally of every owned object of each type, whatever Is_Scored says, for the given object's kind.
static CounterClass * Owned_Tally(HouseClass & house, TechnoClass const * techno)
{
	switch ((RTTIType)techno->RTTI) {
		case RTTI_BUILDING: return(&house.OwnedBQuantity);
		case RTTI_UNIT: return(&house.OwnedUQuantity);
		case RTTI_INFANTRY: return(&house.OwnedIQuantity);
		case RTTI_AIRCRAFT: return(&house.OwnedAQuantity);
		default: return(NULL);
	}
}


static bool Owns_Any_Unit_Id(CounterClass const & tally, TypeList<UnitTypeClass const *> const & types)
{
	for (int index = 0; index < types.Count(); index++) {
		if (tally.Value(types[index]->HeapID) > 0) {
			return(true);
		}
	}
	return(false);
}


// Whether the house has the building in service, for a prerequisite list. An upgrade counts when any of the
// house's buildings carries it (Ares; gamemd checked only the most recent building, and stock rules have no upgrades).
static bool Owns_Building_Prerequisite(HouseClass const & house, int id)
{
	BuildingTypeClass const * type = BuildingTypes[id];
	if (type->PowersUpBuilding.empty()) {
		return(house.ABQuantity.Value(id) > 0);
	}
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass const * bptr = Buildings[index];
		if (bptr->House != &house || bptr->IsInLimbo || bptr->Strength <= 0) continue;
		for (int slot = 0; slot < ARRAY_SIZE(bptr->Upgrades); slot++) {
			if (bptr->Upgrades[slot] == type) {
				return(true);
			}
		}
	}
	return(false);
}


// Whether the house owns a building of the group, or an object the group accepts in place of one.
static bool Owns_Prerequisite_Group(HouseClass const & house, int group)
{
	TypeList<int> const * buildings = Rule->Prerequisite_Group_Buildings(group);
	for (int index = 0; buildings != NULL && index < buildings->Count(); index++) {
		if (Owns_Building_Prerequisite(house, (*buildings)[index])) {
			return(true);
		}
	}
	if (group == STRUCT_G_PROC) {
		return(Owns_Any_Unit_Id(house.AUQuantity, Rule->PrerequisiteProcAlternate));
	}
	GenericPrerequisiteClass const * custom = Rule->Custom_Prerequisite_Group(group);
	if (custom != NULL) {
		for (int index = 0; index < custom->Alternates.Count(); index++) {
			if (house.Active_Count(custom->Alternates[index]) > 0) {
				return(true);
			}
		}
	}
	return(false);
}


// A prerequisite entry is a building heap ID or a group code.
static bool Owns_Prerequisite(HouseClass const & house, int pre)
{
	return(pre < 0 ? Owns_Prerequisite_Group(house, pre) : Owns_Building_Prerequisite(house, pre));
}


static bool Prerequisites_Met(HouseClass const & house, TypeList<int> const & pre)
{
	for (int i = 0; i < pre.Count(); i++) {
		if (!Owns_Prerequisite(house, pre[i])) return(false);
	}
	return(true);
}


// Prerequisite or any one of the Ares Prerequisite.List# lists; an empty list is met.
static bool Any_Prerequisite_List_Met(HouseClass const & house, TechnoTypeClass const & type)
{
	if (Prerequisites_Met(house, type.Prerequisite)) {
		return(true);
	}
	for (TypeList<int> const & list : type.PrerequisiteLists) {
		if (Prerequisites_Met(house, list)) {
			return(true);
		}
	}
	return(false);
}


// Whether the Ares Prerequisite.RequiredTheaters list allows the type on the current map's theater.
static bool Theater_Allows(TechnoTypeClass const & type)
{
	if (type.PrerequisiteTheaters.empty()) {
		return(true);
	}
	char const * theater = TheaterClass::As_Reference(Scen->Theater).Name();
	for (std::string const & name : type.PrerequisiteTheaters) {
		if (stricmp(name.c_str(), theater) == 0) {
			return(true);
		}
	}
	return(false);
}


// How many vehicles or structures the house owns toward a positive BuildLimit. Only the type's own count enters
// (HouseClass::CanBuild, 0x4F7870), except in Ares rules, where the form it deploys or undeploys into counts too.
static int Owned_Toward_Limit(HouseClass const & house, TechnoTypeClass const & type)
{
	bool const both_forms = Are_Ares_Rules();
	if (type.RTTI == RTTI_UNITTYPE) {
		int const deployed = both_forms && type.DeploysInto != NULL ? house.BQuantity.Value(type.DeploysInto->Fetch_Heap_ID()) : 0;
		return(house.UQuantity.Value(type.Fetch_Heap_ID()) + deployed);
	}
	int const mobile = both_forms && type.UndeploysInto != NULL ? house.UQuantity.Value(type.UndeploysInto->Fetch_Heap_ID()) : 0;
	return(house.BQuantity.Value(type.Fetch_Heap_ID()) + mobile);
}


static int Build_Limit_Result(HouseClass const & house, ObjectTypeClass const * type, bool include_in_progress)
{
	switch ((RTTIType)type->RTTI) {
		case RTTI_UNITTYPE: {
			UnitTypeClass const * utype = (UnitTypeClass const *)type;
			if (utype->BuildLimit <= 0) {
				return(house.PUQuantity.Value(type->Fetch_Heap_ID()) < abs(utype->BuildLimit));
			}
			int count = Owned_Toward_Limit(house, *utype);
			if (count < utype->BuildLimit) {
				return(1);
			}
			if (include_in_progress && house.Factory_Producing_This(type) != NULL) {
				return(1);
			}
			return(-1);
		}
		break;

		case RTTI_INFANTRYTYPE: {
			InfantryTypeClass const * itype = (InfantryTypeClass const *)type;
			if (itype->BuildLimit <= 0) {
				return(house.PIQuantity.Value(type->Fetch_Heap_ID()) < abs(itype->BuildLimit));
			}
			int count = house.IQuantity.Value(type->Fetch_Heap_ID());
			if (itype->IsVehicleThief) {
				for (int i = 0; i < Units.Count(); i++) {
					UnitClass * unit = Units[i];
					if (unit->House == &house && unit->EnteredByInfType == type->Fetch_Heap_ID()) {
						count++;
					}
				}
			}
			if (itype->BuildLimit <= 0 || count < itype->BuildLimit) {
				return(1);
			}
			if (include_in_progress && count == itype->BuildLimit && house.Factory_Producing_This(type) != NULL) {
				return(1);
			}
			return(-1);
		}
		break;

		case RTTI_BUILDINGTYPE: {
			BuildingTypeClass const * btype = (BuildingTypeClass const *)type;
			// A group limit also takes an upgrade off the sidebar (Phobos).
			if (PhobosTechnoKeys::BuildGroupsExist && (!btype->PowersUpBuilding.empty() || btype->PhobosKeys.UpgradedBuildings.Count() > 0)
				&& Build_Group_Result(house, *btype, false).IsReached && !(include_in_progress && house.Factory_Producing_This(type) != NULL)) {
				return(-1);
			}
			if (btype->BuildLimit <= 0) {
				return(house.PBQuantity.Value(type->Fetch_Heap_ID()) < abs(btype->BuildLimit));
			}
			int count = Owned_Toward_Limit(house, *btype);
			if (count < btype->BuildLimit) {
				return(1);
			}
			if (include_in_progress && house.Factory_Producing_This(type) != NULL) {
				return(1);
			}
			return(-1);
		}
		break;

		case RTTI_AIRCRAFTTYPE: {
			AircraftTypeClass const * atype = (AircraftTypeClass const *)type;
			if (atype->BuildLimit <= 0) {
				return(house.PAQuantity.Value(type->Fetch_Heap_ID()) < abs(atype->BuildLimit));
			}
			int count = house.AQuantity.Value(type->Fetch_Heap_ID());
			if (count < atype->BuildLimit) {
				return(1);
			}
			if (include_in_progress && house.Factory_Producing_This(type) != NULL) {
				return(1);
			}
			return(-1);
		}
		break;
	}
	return(1);
}


/***********************************************************************************************
 * HouseClass::Can_Build -- General purpose build legality checker.                            *
 *                                                                                             *
 *    This routine is called when it needs to be determined if the specified object type can   *
 *    be built by this house. Production and sidebar maintenance use this routine heavily.     *
 *                                                                                             *
 * INPUT:   type  -- Pointer to the type of object that legality is to be checked for.         *
 *                                                                                             *
 *          house -- This is the house to check for legality against. Note that this might     *
 *                   not be 'this' house since the check could be from a captured factory.     *
 *                   Captured factories build what the original owner of them could build.     *
 *                                                                                             *
 * OUTPUT:  Can the specified object be built?                                                 *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/04/1995 JLB : Created.                                                                 *
 *   08/12/1995 JLB : Updated for GDI building sandbag walls in #9.                            *
 *   10/23/1996 JLB : Hack to allow Tanya to both sides in multiplay.                          *
 *   11/04/1996 JLB : Computer uses prerequisite record.                                       *
 *=============================================================================================*/
/*
 * 1 = can build
 * 0 = can't build
 * -1 = build limit reached
 */
int HouseClass::Can_Build(ObjectTypeClass const * type, bool forced, bool include_in_progress) const
{
	assert(type != NULL);

	// Ares: PrerequisiteOverride does not lift these two gates; we apply them to every house and shortcut.
	if (!forced && !Debug_Cheat_Active_For(DebugCheat::UNLOCK_ALL, this)) {
		TechnoTypeClass const & gated = *(TechnoTypeClass const *)type;
		if (!Theater_Allows(gated)) return(0);
		for (int index = 0; index < gated.PrerequisiteNegative.Count(); index++) {
			if (Owns_Prerequisite(*this, gated.PrerequisiteNegative[index])) return(0);
		}
	}

	if (!forced && type->RTTI != RTTI_BUILDINGTYPE && !ReversedTypes.empty() && Is_Reversed(type)) {
		if (((TechnoTypeClass const *)type)->IsUnbuildable) return(0);
		forced = true;
	}

	if (!forced && SecretLabs.Count() > 0 && Is_Secret_Item(type)) {
		if (((TechnoTypeClass const *)type)->IsUnbuildable) return(0);
		forced = true;
	}

	// gamemd's CanBuild (0x4F7870) skips the gates below when an override building is in service.
	if (!forced && !((TechnoTypeClass const *)type)->IsUnbuildable && Owns_Prerequisite_Override((TechnoTypeClass const *)type)) {
		forced = true;
	}

	if (!forced) {

		if (((TechnoTypeClass const *)type)->IsUnbuildable) return(0);

		/*
		**	An object with a prohibited tech level availability will never be allowed, regardless
		**	of who requests it.
		*/
		if (((TechnoTypeClass const *)type)->Level == -1) return(0);

		// gamemd HouseClass::CanBuild (0x4F7870) tests the house's own country bit here, not the acted one.
		if (!((TechnoTypeClass const *)type)->Allows_Country_Mask(Own_Mask())) return(0);

		// FactoryOwners and FactoryOwners.Forbidden look at the countries that first owned the factories this house has; the computer ignores them for structures.
		TechnoTypeClass const * const owned_by = (TechnoTypeClass const *)type;
		if ((!owned_by->FactoryOwners.empty() || !owned_by->FactoryOwnersForbidden.empty()) && (Is_Human_Player() || type->RTTI != RTTI_BUILDINGTYPE)) {
			std::vector<std::string> countries;
			for (int index = 0; index < Buildings.Count(); index++) {
				BuildingClass const * factory = Buildings[index];
				if (factory->House == this && !factory->IsInLimbo && factory->Class->ToBuild == type->RTTI) {
					HouseClass const * first = factory->OriginallyOwnedByHouse != NULL ? factory->OriginallyOwnedByHouse : factory->House;
					countries.push_back(first->Own_Country_Name());
				}
			}
			countries.insert(countries.end(), FactoryPlans.begin(), FactoryPlans.end());
			if (!ObjectKeyRules::Factory_Owners_Allow(owned_by->FactoryOwners, owned_by->FactoryOwnersForbidden, countries)) return(0);
		}

		// The unlock cheat skips the stolen tech, prerequisite and tech level gates.
		bool const unlocked = Debug_Cheat_Active_For(DebugCheat::UNLOCK_ALL, this);

		TechnoTypeClass const * techno = (TechnoTypeClass const *)type;
		if (!unlocked && techno->IsRequiresStolenAlliedTech && !IsSide0TechStolen) return(0);
		if (!unlocked && techno->IsRequiresStolenSovietTech && !IsSide1TechStolen) return(0);
		if (!unlocked && techno->IsRequiresStolenThirdTech && !IsSide2TechStolen) return(0);
		if (!unlocked && !ObjectKeyRules::Stolen_Techs_Satisfied(StolenTechs, techno->PrerequisiteStolenTechs)) return(0);

		bool ignore_prerequisites = unlocked;

		int level = Control.TechLevel;
#ifdef _DEBUG
		if (Debug_Cheat) {
			level = 98;
			ignore_prerequisites = true;
		}
#endif

		if (!unlocked && ((TechnoTypeClass const *)type)->Level > level) return(0);
		// Even unlocked, a type above the highest tech level a game can pick is never offered: those are
		// internal types such as DeathDummy, which have no TechLevel and so keep the default 255.
		if (unlocked && ((TechnoTypeClass const *)type)->Level > 10) return(0);

		/*
		**	The computer can always build everything.
		*/
		if (type->RTTI == RTTI_BUILDINGTYPE && Is_Withheld_Superweapon_Building((BuildingTypeClass const *)type)) return(0);

		if (!Is_Human_Player()) return(1);

		/*
		**	See if the prerequisite requirements have been met.
		*/
		if (!ignore_prerequisites && !Any_Prerequisite_List_Met(*this, *techno)) return(0);

		/*
		**	A structure that no side owns is never buildable. Which factory builds it is decided by
		**	Who_Can_Build_Me, so a captured yard need not act for the country the structure lists.
		*/
		if (type->RTTI == RTTI_BUILDINGTYPE && type->Get_Ownable() == 0) {
			return(0);
		}
	}

	return(Build_Limit_Result(*this, type, include_in_progress));
}


/// <summary>
/// Finds the factory that is producing the object type specified.
/// This routine is used by the sidebar so that it can show the progress of an item that is
/// already under construction.
/// </summary>
/// <param name="object">The object type to search this house's factories for.</param>
/// <returns>Returns with a pointer to the factory building it. Otherwise, NULL is
/// returned.</returns>
FactoryClass *HouseClass::Factory_Producing_This(ObjectTypeClass const * object) const
{
	FactoryClass *fptr = NULL;

	for (int i = 0; i < Factories.Count(); i++) {
		if (Factories[i]->Get_House() == this && Factories[i]->Get_Object() != NULL) {
			if (Factories[i]->Get_Object()->TClass == object) {
				fptr = Factories[i];
				break;
			}
		}
	}
	return(fptr);
}


/***********************************************************************************************
 * HouseClass::AI -- Process house logic.                                                      *
 *                                                                                             *
 *    This handles the AI for the house object. It should be called once per house per game    *
 *    tick. It processes all house global tasks such as low power damage accumulation and      *
 *    house specific trigger events.                                                           *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   12/27/1994 JLB : Created.                                                                 *
 *   07/17/1995 JLB : Limits EVA speaking unless the player can do something.                  *
 *=============================================================================================*/
void HouseClass::AI(void)
{
	//assert(Houses.ID(this) == ID);

	Debug_Top_Up_Credits(this);

	Expire_Blackouts();
	if (RecalcPower) {
		Recalc_Power_Drain();
		RecalcRadar = true;
	}
	// Jammers move, so a world with some is checked again every second, or as often as RadarJamDelay says (Ares RadarJamRadius).
	if (TechnoTypeClass::RadarJammersExist && (Frame % Radar_Jam_Interval()) == 0) {
		RecalcRadar = true;
	}
	if (RecalcRadar) {
		Recalc_Radar_Availability();
	}
	if (PhobosTechnoKeys::BuildGroupsExist && Is_Human_Player()) {
		Build_Group_AI(*this);
	}

	if ((Frame % 100) == 0) {
		for (int a = 0; a < AngerNodes.Count(); a++) {
			if (AngerNodes[a].Level > 1) {
				AngerNodes[a].Level--;
			}
		}
	}

	/*
	**	If base building has been turned on by a trigger, then force the house to begin
	**	production and team creation as well. This is also true if the IQ is high enough to
	**	being base building.
	*/
	if (!Is_Human_Player() && (IsBaseBuilding || IQ >= Rule->IQProduction)) {
		IsBaseBuilding = true;
		IsStarted = true;
		IsAlerted = true;
	}

	Resolve_End_Flags();

	/*
	**	Check to see if all objects of this house should be destroyed.
	*/
	if (IsToDie && BorrowedTime == 0) {
		IsToDie = false;
		Destroy_All();
	}

	/*
	**	Double check power values to correct illegal conditions. It is possible to
	**	get a power output of negative (one usually) as a result of damage sustained
	**	and the fixed point fractional math involved with power adjustments. If the
	**	power rating drops below zero, then make it zero.
	*/
	Power = std::max(Power, 0);
	Drain = std::max(Drain, 0);

#if NEVER
	/*
	**	If the base has been alerted to the enemy and should be attacking, then
	**	see if the attack timer has expired. If it has, then create the attack
	**	teams.
	*/
	if (IsAlerted && AlertTime == 0) {

		/*
		**	Adjusted to reduce maximum number of teams created.
		*/
		int maxteams = Random_Pick(2, (int)(((Control.TechLevel-1)/3)+1));
		for (int index = 0; index < maxteams; index++) {
			TeamTypeClass const * ttype = Suggested_New_Team(true);
			if (ttype != NULL) {
				ScenarioInitScope const scope;
				ttype->Create_One_Of();
			}
		}
		AlertTime = Rule->AutocreateTime * Random_Pick(TICKS_PER_MINUTE/2, TICKS_PER_MINUTE*2);
//		int mintime = Rule->AutocreateTime * (TICKS_PER_MINUTE/2);
//		int maxtime = Rule->AutocreateTime * (TICKS_PER_MINUTE*2);
//		AlertTime = Random_Pick(mintime, maxtime);
	}
#endif

	/*
	**	If this house's flag waypoint is a valid cell, see if there's
	**	someone sitting on it.  If so, make the scatter.  If they refuse,
	**	blow them up.
	*/
	if (FlagHome != CELL_NONE && (Frame % TICKS_PER_SECOND) == 0) {

		TechnoClass * techno = Map[FlagHome].Cell_Techno();
		if (techno != NULL) {
			bool moving = false;
			FootClass * foot = dynamic_cast<FootClass *>(techno);
			if (foot != NULL) {
				if (foot->NavCom != NULL) {
					moving = true;
				}
			}

			if (!moving) {
				techno->Scatter(COORD_NONE, true, true);
			}

			/*
			**	If the techno doesn't have a valid NavCom, he's not moving,
			**	so blow him up.
			*/
			if (foot != NULL) {
				if (foot->NavCom != NULL) {
					moving = true;
				}
			}

			/*
			**	If the techno wasn't an infantry or unit (ie he's a building),
			**	or he refuses to move, blow him up
			*/
			if (!moving) {
				int count = 0;
				while (!(techno->IsInLimbo) && count++ < 5) {
					int damage = techno->Strength;
					techno->Take_Damage(damage, 0, Rule->C4Warhead, NULL, true);
				}
			}
		}
	}

	/*
	**	Create teams for this house if necessary.
	** (Use the same timer for some extra capture-the-flag logic.)
	*/
	if (/*!IsAlerted &&*/ (!TeamTime || Has_Idle_Army_Production()) && !Debug_Ai_Stopped(this, true) && !Leads_Own_Army()) {

		SUGGESTED_TEAM_LIST team = Suggested_New_Team(false);
		if (team.Count() > 0) {
			for (int i = 0; i < team.Count(); i++) {
				if (!Team_Breaks_Build_Limit(*team[i])) {
					team[i]->Create_One_Of(this);
				}
			}
		}

		TeamTime = Frames_Between_Teams();
	}

	/*
	**	If there are no more buildings to sell, then automatically cancel the
	**	sell mode.
	*/
	if (PlayerPtr == this && !CurBuildings && Map.IsSellMode) {
		Map.Sell_Mode_Control(0);
	}

	/*
	**	Various base conditions may be announced to the player. Typically, this would be
	**	low tiberium capacity or low power.
	*/
	if (PlayerPtr == this) {

		if (SpeakMaxedDelay == 0 && Available_Money() < 100 && UnitFactories+NavalFactories+BuildingFactories+InfantryFactories > 0) {
			Speak(VOX_NO_CASH);
			Map.Flash_Money();
			SpeakMaxedDelay = Options.Normalize_Delay(int(TICKS_PER_MINUTE * Rule->SpeakDelay));
		}

		if (SpeakMaxedDelay == 0/* && IsMaxedOut*/) {
			//IsMaxedOut = false;
			if ((Capacity - Tiberium.Get_Total_Amount()) < 30/*0*/ && Capacity > 50/*0*/ /*&& (ActiveBScan & (STRUCTF_REFINERY | STRUCTF_CONST))*/) {
				Speak(VOX_NEED_MO_CAPACITY);
				if (!Rule->MessageSilosNeeded.empty()) {
					Session.Messages.Add_Message(NULL, 0, Fetch_String_UTF8(Rule->MessageSilosNeeded.c_str()).c_str(), House_Display_Scheme(this), TextPrintType(TPF_6PT_GRAD|TPF_USE_GRAD_PAL|TPF_FULLSHADOW), int(Rule->MessageDelay * TICKS_PER_MINUTE));
				}
				SpeakMaxedDelay = Options.Normalize_Delay(int(TICKS_PER_MINUTE * Rule->SpeakDelay));
			}
		}
		// The warning plays once for each spell of low power (gamemd HouseClass::Update, 0x4F8D02); full power rearms it. It
		// needs one of the first three construction yard types, as gamemd looks no further down the BuildConst list.
		if (Power_Fraction() >= 1) {
			IsLowPowerAnnounced = false;
		} else if (Owns_Any(ABQuantity, Rule->BuildConst, 3) && !IsLowPowerAnnounced) {
			Speak(VOX_LOW_POWER);
			Session.Messages.Add_Message(NULL, 0, Fetch_String(TXT_LOW_POWER), House_Display_Scheme(this), TextPrintType(TPF_6PT_GRAD|TPF_USE_GRAD_PAL|TPF_FULLSHADOW), int(Rule->MessageDelay * TICKS_PER_MINUTE));
			IsLowPowerAnnounced = true;
		}
	}

	// Ares Degrade.Enabled: while short of power, this house's structures wear down at each DamageDelay.
	if (Rule->IsDegradeEnabled && DamageTime == 0) {
		DamageTime = (int)(TICKS_PER_MINUTE * Rule->DamageDelay);
		if (Power_Fraction() < 1 && Degrades_Structures()) {
			Degrade_Structures();
		}
	}

	/*
	**	If there is a flag associated with this house, then mark it to be
	**	redrawn.
	*/
	if (FlagLocation != NULL) {
		UnitClass * unit = FlagLocation->As_UnitClass();
		if (unit) {
			unit->Mark(MARK_CHANGE);
		} else {
			//CELL cell = As_Cell(FlagLocation);
			//Map[cell].Redraw_Objects();
		}
	}

	bool is_time = false;

	/*
	**	Triggers are only checked every so often. If the trigger timer has expired,
	**	then set the trigger processing flag.
	*/
	if (TriggerTime == 0 || IsBuiltSomething) {
		is_time = true;
		TriggerTime = TICKS_PER_MINUTE/10;
		IsBuiltSomething = false;
	}

	/*
	**	Process any super weapon logic required.
	*/
	Super_Weapon_Handler();

	Check_Multiplayer_Defeat();

	// Every eighth frame, offer every tag attached to this house one chance to spring, last
	// first, as gamemd's HouseClass::AI (0x4F8440) does.
	if ((Frame % 8) == 0) {
		for (int index = HouseTags.Count() - 1; index >= 0; index--) {
			if (index < HouseTags.Count()) {
				HouseTags[index]->Spring();
			}
		}
	}

#if NEVER
	/*
	**	If a radar facility is not present, but the radar is active, then turn the radar off.
	**	The radar also is turned off when the power gets below 100% capacity.
	*/
	if (PlayerPtr == this) {
		bool jammed = Map.Is_Radar_Active();

		/*
		**	Find if there are any radar facilities, and if they're jammed or not
		*/

		if (IsGPSActive) {
			jammed = false;
		} else {
			for (int index = 0; index < Buildings.Count(); index++) {
				BuildingClass * building = Buildings[index];
				if (building && building->House == PlayerPtr) {
					if (*building == STRUCT_RADAR /* || *building == STRUCT_EYE */) {
						if (!building->IsJammed) {
							jammed = false;
							break;
						}
					}
				}
			}
		}

		if (Map.Get_Jammed() != jammed) {
			Map.RadarClass::Flag_To_Redraw(true);
		}
		Map.Set_Jammed(jammed);
// Need to add in here where we activate it when only GPS is active.
		if (Map.Is_Radar_Active()) {
			if (ActiveBScan & STRUCTF_RADAR) {
				if (Power_Fraction() < 1 && !IsGPSActive) {
					Map.Radar_Activate(0);
				}
			} else {
				if (!IsGPSActive) {
					Map.Radar_Activate(0);
				}
			}

		} else {
			if (IsGPSActive || (ActiveBScan & STRUCTF_RADAR)) {
				if (Power_Fraction() >= 1 || IsGPSActive) {
					Map.Radar_Activate(1);
				}
			} else {
				if (Map.Is_Radar_Existing()) {
					Map.Radar_Activate(4);
				}
			}
		}
	}
#endif

	/*
	**	Perform any expert system AI processing.
	*/
	if (/*IsBaseBuilding &&*/ AITimer == 0 && !Is_Human_Player() && !Class->IsMultiplayPassive) {
		AITimer = Expert_AI();
	}
	if (Rule->PhobosKeys.AISuperWeaponDelay != INT_MIN && SuperWeaponTimer == 0 && !Is_Human_Player() && !Class->IsMultiplayPassive) {
		SuperWeaponTimer = std::max(0, Rule->PhobosKeys.AISuperWeaponDelay);
		if (Session.Type != GAME_NORMAL || IQ >= Rule->IQSuperWeapons) {
			AI_Super_Weapons();
		}
	}

//	if (!IsBaseBuilding && State == STATE_ENDGAME) {
//		Fire_Sale();
//		Do_All_To_Hunt();
//	}

	if (Is_Advanced_AI() && !Debug_Ai_Stopped(this, true)) {
		if (AdvancedAI == nullptr) {
			AdvancedAI = std::make_unique<AdvancedAIClass>(*this);
		}
		AdvancedAI->AI();
	}

	Run_Computer_Production();

	Refresh_Production_Options();

	/*
	**	See if it's time to re-set the can-repair flag
	*/
	if (DidRepair && RepairTimer == 0) {
		DidRepair = false;
	}

	if (IsToLook) {
		IsToLook = false;
		Map.All_To_Look(false, false, this);
	}
}


void HouseClass::Expire_Blackouts(void)
{
	if (IsPowerBlackout && PowerBlackout == 0) {
		IsPowerBlackout = false;
		RecalcPower = true;
	}
	if (IsRadarBlackout && RadarBlackout == 0) {
		IsRadarBlackout = false;
		RecalcRadar = true;
	}
}


// Runs the callbacks until the speech in progress ends or two seconds pass.
static void Wait_For_Speech(void)
{
	CDTimerClass<SystemTimerClass> timer = TIMER_SECOND * 2;
	while (Is_Speaking() && timer) {
		Call_Back();
	}
}


void HouseClass::Resolve_End_Flags(void)
{
	/*
	**	Check to see if the house wins. Only the player's own result ends the game, so a
	**	computer house's win or loss is dropped here.
	*/
	if (IsToWin && BorrowedTime == 0 && (Session.Type != GAME_NORMAL || Blockage <= 0)) {
		Wait_For_Speech();
		IsToWin = false;

		// A Cooperative match is won by any person's win, since all the people play one side.
		if (Is_Player_Control() || (MPMode_Is_Cooperative_Match() && Is_Human_Player())) {
			PlayerWins = true;
		}
	}

	/*
	**	Check to see if the house loses.
	*/
	if (/*Session.Type == GAME_NORMAL &&*/ IsToLose && BorrowedTime == 0) {
		Wait_For_Speech();
		IsToLose = false;
		if (Is_Player_Control()) {
			PlayerLoses = true;
		}
	}
}


// gamemd's defeat test (HouseClass::Update, 0x4F8F21) counts the buildings the house owns plus every vehicle,
// soldier and aircraft that is active, meaning out of limbo, and the buildings of the third BuildRefinery entry.
// An object that is owned but not active, such as one removed this frame and awaiting deletion, does not count.
bool HouseClass::Owns_Nothing_Active(void) const
{
	if (CurBuildings != 0 || AUQuantity.Total() != 0 || AIQuantity.Total() != 0 || AAQuantity.Total() != 0) {
		return(false);
	}
	constexpr int THIRD_REFINERY = 2;
	return(Rule->BuildRefinery.Count() <= THIRD_REFINERY || ABQuantity.Value(Rule->BuildRefinery[THIRD_REFINERY]->HeapID) == 0);
}


void HouseClass::Check_Multiplayer_Defeat(void)
{
	/*
	**	Special win/lose check for multiplayer games; by-passes the
	**	trigger system.  We must wait for non-zero frame, because init
	**	may not properly set IScan etc for each house; you have to go
	**	through each object's AI before it will be properly set.
	*/
	if (Session.Type != GAME_NORMAL && !IsDefeated && Frame > 0 && !Class->IsMultiplayPassive) {
		bool defeated = false;
		if (Session.Options.ShortGame) {
			if (Rule->IsKeepAliveSet || Rule->PhobosGeneral.IsKeepAliveSet) {
				defeated = !Has_Keep_Alive_Object(false);
			} else if (!CurBuildings && Count_Owned(UQuantity, Rule->BaseUnit) == 0) {
				defeated = true;
			}
		} else {
			// Mental Omega under Ares: an object whose type says KeepAlive=yes keeps its owner in the game even when
			// it is Insignificant and nothing else is left. The co-operative maps hand each seat a flag building so
			// that it survives the frames before its own objects arrive.
			defeated = Owns_Nothing_Active() && !Has_Keep_Alive(true);
		}

		if (defeated) {
			Defeat_Now(Session.Options.ShortGame ? "short game: no structure or base unit left" : "owns no structures, units, soldiers or aircraft");
		}
	}
}


void HouseClass::Run_Computer_Production(void)
{
	// gamemd makes these choices on every eighth frame only (HouseClass::Update, 0x4F8440).
	if ((Frame % 8) != 0) return;

	if (!Is_Human_Player() && !Class->IsMultiplayPassive) {
		if (ProductionMode == EVERYTHING || Session.Type == GAME_NORMAL || Leads_Own_Army()) {
			AI_Building();
			AI_Unit();
			AI_Infantry();
			AI_Aircraft();
		} else if (ProductionMode == BUILDINGS) {
			AI_Building();
			if (BuildStructure == STRUCT_NONE || !BuildingTypes[BuildStructure]->Who_Can_Build_Me(true, true, true, this)) {
				AI_Unit();
				AI_Infantry();
				AI_Aircraft();
			}
		} else if (ProductionMode == UNITS) {
			AI_Unit();
			// gamemd (HouseClass::Update, 0x4F8440, production state 2) holds back infantry and aircraft only while the
			// vehicle on order is the first harvester the country may own. A country with none, Yuri's, always orders
			// them: its slave miner is not that harvester, and treating it as one kept a house that was waiting on a
			// slave miner from ordering anything else.
			UnitTypeClass const * country_harvester = Country_Harvester();
			if (country_harvester == NULL || BuildUnit != country_harvester->HeapID) {
				AI_Infantry();
				AI_Aircraft();
			}

			bool build_buildings = BuildUnit == UNIT_NONE && BuildInfantry == INFANTRY_NONE && BuildAircraft == AIRCRAFT_NONE;

			if (BuildUnit != UNIT_NONE && !UnitTypes[BuildUnit]->Who_Can_Build_Me(true, true, true, this)) {
				build_buildings = true;
			}
			if (BuildInfantry != INFANTRY_NONE && !InfantryTypes[BuildInfantry]->Who_Can_Build_Me(true, true, true, this)) {
				build_buildings = true;
			}
			if (BuildAircraft != AIRCRAFT_NONE && !AircraftTypes[BuildAircraft]->Who_Can_Build_Me(true, true, true, this)) {
				build_buildings = true;
			}

			if (build_buildings) {
				AI_Building();
			}
		}
	}
}


void HouseClass::Refresh_Production_Options(void)
{
	/*
	**	If the production possibilities need to be recalculated, then do so now. This must
	**	occur after the scan bits have been properly updated.
	*/
	bool recalc_supers = false;
	if (PlayerPtr == this) {
		// A cameo darkens while its weapon costs more than the house holds, so the strip redraws when that changes.
		static unsigned unaffordable_signature = 0;
		unsigned signature = 0;
		for (int s = 0; s < SuperWeapon.Count(); s++) {
			if (SuperWeapon[s]->Is_Present() && !SuperRules::Can_Afford(Available_Money(), SuperWeaponTypes[s]->Keys.MoneyAmount)) {
				signature = signature * 31 + (unsigned)s + 1;
			}
		}
		if (signature != unaffordable_signature) {
			unaffordable_signature = signature;
			Map.Flag_Strips_To_Redraw();
		}

		if (IsRecalcNeeded) {
			recalc_supers = true;
			IsRecalcNeeded = false;
			Map.Recalc();
			Map.SidebarClass::IsToRedraw = true;
			Map.IsToBlitSidebar = true;
			Map.Flag_Strips_To_Redraw();

			/*
			**	This placement might affect any prerequisite requirements for construction
			**	lists. Update the buildable options accordingly.
			*/
			for (int index = 0; index < Buildings.Count(); index++) {
				BuildingClass * building = Buildings[index];
				if (building && building->IsActive && building->Strength > 0 && building->House == this && building->Mission != MISSION_DECONSTRUCTION && building->MissionQueue != MISSION_DECONSTRUCTION) {

					if (PlayerPtr == building->House) {
						building->Update_Buildables();
					}
				}
			}
		}
	} else {
		if (IsRecalcNeeded) {
			IsRecalcNeeded = false;
			recalc_supers = true;
		}
	}

	if (recalc_supers) {
		Update_Present_Super_Weapons();
		Enable_Available_Super_Weapons();
	}
}


/***********************************************************************************************
 * HouseClass::Super_Weapon_Handler -- Handles the super weapon charge and discharge logic.    *
 *                                                                                             *
 *    This handles any super weapons assigned to this house. It also performs any necessary    *
 *    maintenance that the super weapons require.                                              *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/17/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
void HouseClass::Super_Weapon_Handler(void)
{
	/*
	**	Perform all super weapon AI processing. This just checks to see if
	**	the graphic needs changing for the special weapon and updates the
	**	sidebar as necessary.
	*/
	for (SuperWeaponType special = SUPER_FIRST; special < SuperWeapon.Count(); special++) {
		SuperClass * super = SuperWeapon[special];

		super->Update_Deferred();

		// SW.AutoFire fires a ready weapon of a player's as the computer would aim it. It picks a target on the frame the
		// weapon becomes ready, and while it finds none, twice a second.
		if (super->Is_Ready() && !super->Is_Drain_Busy() && super->Class->Keys.AutoFire && Is_Human_Player()
				&& (super->Became_Ready_Last_Frame() || (Frame + HeapID) % (TICKS_PER_SECOND / 2) == 0)) {
			Cell chosen = CELL_NONE;
			bool const picked = Pick_Super_Target(super, chosen);
			AUTOTEST_LOG("autofire pick %s of %s frame %d edge %d fire %d cell %d,%d\n", super->Class->Name(), Class->Name(), Frame, (int)super->Became_Ready_Last_Frame(), (int)picked, (int)chosen.X, (int)chosen.Y);
			if (picked) {
				// The chosen cell goes straight to the shot, since Place_Special_Blast would pick again under SW.UseAITargeting.
				if (super->Class->Keys.UseAITargeting) {
					super->Discharged(this == PlayerPtr, chosen);
				} else {
					Place_Special_Blast(special, chosen);
				}
			}
		}

		if (super->Is_Present() || super->Is_Virtual_Charging()) {

			/*
			**	Perform any charge-up logic for the super weapon. If the super
			**	weapon is owned by the player and a graphic change is detected, then
			**	flag the sidebar to be redrawn so the player will see the change.
			*/
			if (super->AI(this == PlayerPtr)) {
				if (this == PlayerPtr) Map.Flag_Strips_To_Redraw();
			}

			if (super->Class->Type == SUPER_CHEM_MISSILE) {
				if (Weed.Get_Total_Amount() && ((double)Weed.Get_Total_Amount() / (double)Rule->WeedCapacity) == 1.0) {
					if (!super->Is_Ready()) {
						super->Recharge(this == PlayerPtr);
						Weed.Decrease_Amount(Weed.Get_Amount(0), 0);
					}
				}
			}
		}
	}
}


/***********************************************************************************************
 * HouseClass::Attacked -- Lets player know if base is under attack.                           *
 *                                                                                             *
 *    Call this function whenever a building is attacked (with malice). This function will     *
 *    then announce to the player that his base is under attack. It checks to make sure that   *
 *    this is referring to the player's house rather than the enemy's.                         *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   12/27/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
void HouseClass::Attacked(BuildingClass * source, bool miner_alert)
{
	if (source != NULL && source->Considered_Vehicle()) return;

	bool const miner = source != NULL && source->Class->UndeploysInto != NULL && source->Class->IsResourceGatherer;
	if (!(miner && !miner_alert && Is_Player_Control())) {
		// Gamemd (HouseClass::BuildingUnderAttack, 0x4F93E0) plays the line only when its radar event is created, and
		// keeps no timer between lines: SpeakDelay does not pace the base, miner and ally alerts.
		if (Is_Player_Control()) {
			// A gatherer that can undeploy raises the harvester event and line instead of the base one.
			if (miner) {
				if (Submit_Radar_Event(RADAREVENT_HARVESTER_ATTACKED, source->Center_Coord().As_Cell())) {
					Speak(VOX_HARVESTER_UNDER_ATTACK);
				}
			} else if (Submit_Radar_Event(RADAREVENT_BASE_ATTACKED, source->Center_Coord().As_Cell())) {
				Speak(VOX_BASE_UNDER_ATTACK);
				Sound_Effect(Rule->BaseUnderAttackSound);
			}
		} else if (Is_Ally(PlayerPtr) && (Session.Type == GAME_NORMAL || !source->House->Class->IsMultiplayPassive)) {
			if (Submit_Radar_Event(RADAREVENT_ALLY_ATTACKED, source->Center_Coord().As_Cell())) {
				Speak(VOX_ALLY_ATTACK);
				Sound_Effect(Rule->BaseUnderAttackSound);
			}
		}
	}

	/*
	**	If there is a trigger event associated with being attacked, process it
	**	now.
	*/
	for (int index = 0; index < HouseTags.Count(); index++) {
		HouseTags[index]->Spring(TEVENT_ATTACKED);
	}
}


/// <summary>
/// Pays the house for ore a harvester has delivered. The payment is the ore's CreditValue per
/// unit, scaled by the country's IncomeMult, and is added to the house's credits in full.
/// </summary>
/// <param name="tiberium">The amount of ore delivered.</param>
/// <param name="slot">The kind of ore delivered.</param>
void HouseClass::Harvested(int tiberium, TiberiumType slot)
{
	PointTotal += tiberium * 5;

	// Delivered ore is paid out at once with no storage limit, as HouseClass::GiveTiberium (0x4F9610) does.
	int const credits = (int)(Tiberiums[slot]->CreditValue * Class->IncomeMult * tiberium);
	Credits += credits;
	Watch_Note_Harvest(this, credits);
}


/// <summary>
/// Puts ore unloaded at a Refinery.UseStorage=yes refinery into this house's storage structures, filling them in the order
/// they were built, as Tiberian Sun stores it (Ares). What does not fit is lost. The ore scores as it does when paid out.
/// </summary>
void HouseClass::Store_Harvested(int tiberium, TiberiumType slot)
{
	PointTotal += tiberium * 5;

	int const oldtib = Tiberium.Get_Total_Amount();
	for (int index = 0; index < Buildings.Count() && tiberium > 0; index++) {
		BuildingClass * const store = Buildings[index];
		if (store->House != this || store->IsInLimbo || store->Class->Capacity <= 0) {
			continue;
		}
		int const put = std::min(tiberium, store->Class->Capacity - store->Storage.Get_Total_Amount());
		if (put > 0) {
			store->Storage.Increase_Amount(put, slot);
			Tiberium.Increase_Amount(put, slot);
			tiberium -= put;
			Watch_Note_Harvest(this, (int)(Tiberiums[slot]->CreditValue * Class->IncomeMult * put));
		}
	}
	Silo_Redraw_Check(oldtib, Capacity);
}


/// <summary>
/// Raises the veterancy of a new trainable object to the best Academy.* level that a structure of this house offers its kind
/// (Ares). The level is the highest one on offer, not the sum, and an object that already has more keeps it. Levels run from
/// 1 for veteran to 2 for elite, with fractions counting as part of a promotion.
/// </summary>
/// <param name="techno">The object just made for this house.</param>
void HouseClass::Apply_Academy(TechnoClass * techno) const
{
	TechnoTypeClass const * const type = techno->TClass;
	if (type == NULL || !type->IsTrainable) {
		return;
	}
	auto const listed = [type](std::vector<std::string> const & names) {
		for (std::string const & name : names) {
			if (stricmp(name.c_str(), type->Name()) == 0) {
				return(true);
			}
		}
		return(false);
	};

	double best = 0.0;
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass const * const academy = Buildings[index];
		if (academy->House != this || !academy->Is_In_Service() || !academy->IsActive) {
			continue;
		}
		BuildingTypeClass const * const data = academy->Class;
		double bonus = data->AcademyVehicleVeterancy;
		if (techno->RTTI == RTTI_BUILDING) {
			bonus = data->AcademyBuildingVeterancy;
		} else if (techno->RTTI == RTTI_AIRCRAFT || type->IsConsideredAircraft) {
			bonus = data->AcademyAircraftVeterancy;
		} else if (techno->RTTI == RTTI_INFANTRY || type->IsOrganic) {
			bonus = data->AcademyInfantryVeterancy;
		}
		if (bonus <= best || (!data->AcademyTypes.empty() && !listed(data->AcademyTypes)) || listed(data->AcademyIgnore)) {
			continue;
		}
		best = bonus;
	}
	techno->Veterancy.Experience = std::max(techno->Veterancy.Experience, std::min(best, 2.0));
}


// The ore purifiers the house has in service.
int HouseClass::Ore_Purifiers(void) const
{
	int purifiers = 0;
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass const * building = Buildings[index];
		if (building->House == this && building->Class->IsOrePurifier && building->Is_In_Service()) {
			purifiers++;
		}
	}
	return(purifiers);
}


/// <summary>
/// Pays the ore purifier bonus on ore a harvester has just delivered, as UnitClass::Mission_Unload
/// (0x73D630) does: PurifierBonus of the ore for every purifier the house has on the map, plus
/// the AIVirtualPurifiers entry for a computer house outside a campaign. A purifier counts until
/// it leaves the map, so one that is destroyed but still on the map counts too. The bonus is paid
/// at the ore's price without rounding to whole units; the credits and points it adds are each
/// truncated to whole numbers.
/// </summary>
/// <param name="tiberium">The amount of ore delivered.</param>
/// <param name="slot">The kind of ore delivered.</param>
void HouseClass::Purified(int tiberium, TiberiumType slot)
{
	int purifiers = Ore_Purifiers();
	if (!Is_Human_Player() && Session.Type != GAME_NORMAL && Difficulty >= 0 && Difficulty < Rule->AIVirtualPurifiers.Count()) {
		purifiers += Rule->AIVirtualPurifiers[Difficulty];
	}

	// The share is truncated to single precision and paid without rounding to whole units, as UnitClass::Mission_Unload does at 0x73E441.
	EconomyRules::PurifierPayout const payout = EconomyRules::Purifier_Payout(purifiers, Rule->PurifierBonus, tiberium, Tiberiums[slot]->CreditValue, Class->IncomeMult);
	PointTotal += payout.Points;
	Credits += payout.Credits;
	Watch_Note_Harvest(this, payout.Credits);
}


/// <summary>
/// The price category of a type: 0 infantry, 1 vehicle, 2 aircraft, 3 structure and 4 defense, the
/// index a country's and a factory plant's multipliers are read by. A type that has no price
/// category is scaled by nothing.
/// </summary>
static int Price_Category(TechnoTypeClass const * type)
{
	switch (type->Fetch_RTTI()) {
		case RTTI_INFANTRYTYPE: return(0);
		case RTTI_UNITTYPE: return(1);
		case RTTI_AIRCRAFTTYPE: return(2);
		case RTTI_BUILDINGTYPE:
			return(static_cast<BuildingTypeClass const *>(type)->BuildCat == BUILDCAT_COMBAT ? 4 : 3);
		default:
			return(-1);
	}
}


/// <summary>
/// Fetches the multiplier this house's country applies to the type's category, as
/// HouseClass::Country_Cost_Multiplier (0x50BDF0) reads it. The country's own Cost= and the
/// difficulty's are not part of it.
/// </summary>
double HouseClass::Country_Cost_Multiplier(TechnoTypeClass const * type) const
{
	int const category = Price_Category(type);
	if (category < 0) {
		return(1.0);
	}
	double const country[5] = {Class->CostInfantryMult, Class->CostUnitsMult, Class->CostAircraftMult, Class->CostBuildingsMult, Class->CostDefensesMult};
	return(country[category]);
}


/// <summary>
/// Fetches the divisor this house's country applies to the damage its objects of the type's
/// category take, as HouseClass::GetArmorMultiplier (0x50BD30) reads it. The country's own Armor=
/// and the difficulty's are not part of it.
/// </summary>
double HouseClass::Country_Armor_Multiplier(TechnoTypeClass const * type) const
{
	int const category = Price_Category(type);
	if (category < 0) {
		return(1.0);
	}
	double const country[5] = {Class->ArmorInfantryMult, Class->ArmorUnitsMult, Class->ArmorAircraftMult, Class->ArmorBuildingsMult, Class->ArmorDefensesMult};
	return(static_cast<float>(country[category]));
}


/// <summary>
/// Fetches the factor this house's country applies to the top speed of the type's objects, as
/// the speed routine FootClass::GetCurrentSpeed (0x4DB1A0) reads it through 0x50C050. Only infantry,
/// vehicle and aircraft types have one. The country's Groundspeed= and Airspeed= are not part of it.
/// </summary>
double HouseClass::Country_Speed_Multiplier(TechnoTypeClass const * type) const
{
	int const category = Price_Category(type);
	if (category < 0 || category > 2) {
		return(1.0);
	}
	double const country[3] = {Class->SpeedInfantryMult, Class->SpeedUnitsMult, Class->SpeedAircraftMult};
	return(static_cast<float>(country[category]));
}


/// <summary>
/// Fetches the factor this house's country applies to the build time of the type's category, as
/// TechnoClass::TimeToBuild (0x6F47A0) reads it through 0x50C0A0. The country's BuildTime= and the
/// difficulty's are not part of it.
/// </summary>
double HouseClass::Country_Build_Time_Multiplier(TechnoTypeClass const * type) const
{
	int const category = Price_Category(type);
	if (category < 0) {
		return(1.0);
	}
	double const country[5] = {Class->BuildTimeInfantryMult, Class->BuildTimeUnitsMult, Class->BuildTimeAircraftMult, Class->BuildTimeBuildingsMult, Class->BuildTimeDefensesMult};
	return(static_cast<float>(country[category]));
}


/// <summary>
/// Fetches the bonus of every factory plant this house has on the map for the type's category,
/// as HouseClass::Plant_Cost_Multiplier (0x50BEB0) reads it, scaled by the type's FactoryPlant.Multiplier (Ares).
/// </summary>
double HouseClass::Plant_Cost_Multiplier(TechnoTypeClass const * type) const
{
	int const category = Price_Category(type);
	if (category < 0) {
		return(1.0);
	}
	double multiplier = 1.0;
	std::vector<BuildingTypeClass const *> limited;
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass const * building = Buildings[index];
		if (building->House == this && building->Class->IsFactoryPlant && building->Is_In_Service() && building->Strength > 0) {
			BuildingTypeClass const * plant = building->Class;
			if (!plant->PhobosKeys.Makes_Cheaper(type)) {
				continue;
			}
			if (plant->PhobosKeys.PlantMaxCount >= 0) {
				if (std::count(limited.begin(), limited.end(), plant) >= plant->PhobosKeys.PlantMaxCount) {
					continue;
				}
				limited.push_back(plant);
			}
			double const bonus[5] = {plant->InfantryCostBonus, plant->UnitsCostBonus, plant->AircraftCostBonus, plant->BuildingsCostBonus, plant->DefensesCostBonus};
			multiplier *= bonus[category];
		}
	}
	return(ProductionRules::Scaled_Plant_Bonus(multiplier, type->FactoryPlantMultiplier));
}


/// <summary>
/// Fetches the factor this house's prices for the type are scaled by: its country's multiplier
/// for the type's category times the bonus of every factory plant it has on the map, as
/// TechnoTypeClass::GetActualCost (0x711F00) and HouseClass::CalculateCostMultipliers (0x50BF60)
/// work them out. The difficulty's Cost= is applied on top of it by Cost_Of.
/// </summary>
double HouseClass::Cost_Multiplier(TechnoTypeClass const * type) const
{
	return(Country_Cost_Multiplier(type) * Plant_Cost_Multiplier(type));
}


/// <summary>
/// Totals the InfantryGainSelfHeal, or the UnitsGainSelfHeal, of every structure this house has
/// on the map, as the counters HouseClass keeps for HouseClass::GetInfSelfHealStep (0x50D9E0) do.
/// </summary>
int HouseClass::Self_Heal_Points(bool infantry) const
{
	int points = 0;
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass const * building = Buildings[index];
		if (building->House == this && building->Is_In_Service() && building->Strength > 0) {
			points += std::max(infantry ? building->Class->InfantryGainSelfHeal : building->Class->UnitsGainSelfHeal, 0);
		}
	}
	return(points);
}


/// <summary>
/// Adds harvested weed to this house's storage.
/// This routine is called when a weed eater unloads. Anything that will not fit within the
/// house's weed capacity is simply thrown away.
/// </summary>
/// <param name="weed">The amount of weed harvested.</param>
/// <param name="slot">The storage slot to credit the weed to.</param>
void HouseClass::Harvested_Weed(int weed, int slot)
{
	int i = weed;
	while (i > 0) {
		if (Rule->WeedCapacity <= Weed.Get_Total_Amount()) {
			break;
		}
		Weed.Increase_Amount(1, slot);
		i--;
	}
}


/// <summary>
/// Calculates how full this house's weed storage is.
/// This routine is used when the weed storage gauge is drawn.
/// </summary>
/// <returns>Returns with the fraction of the weed storage in use, where 1.0 means
/// full.</returns>
double HouseClass::Weed_Fraction(void) const
{
	if (Weed.Get_Total_Amount() == 0) {
		return(0.f);
	}
	return((double)Weed.Get_Total_Amount() / Rule->WeedCapacity);
}


/***********************************************************************************************
 * HouseClass::Spend_Money -- Removes money from the house.                                    *
 *                                                                                             *
 *    Use this routine to extract money from the house. Typically, this is a result of         *
 *    production spending. The money is extracted from available cash reserves first. When     *
 *    cash reserves are exhausted, then Tiberium is consumed.                                  *
 *                                                                                             *
 * INPUT:   money -- The amount of money to spend.                                             *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   01/25/1995 JLB : Created.                                                                 *
 *   06/20/1995 JLB : Spends Tiberium before spending cash.                                    *
 *=============================================================================================*/
void HouseClass::Spend_Money(int money)
{
	int oldtib = Tiberium.Get_Total_Amount();
	int oldcapacity = Capacity;
	if (money > Credits) {
		int deficit = money - Credits;
		money = Credits;
		Credits = 0;
		if (deficit > 0 && Tiberium.Get_Total_Amount() > 0) {
			for (int index = 0; index < Buildings.Count(); index++) {
				BuildingClass * b = Buildings[index];
				if (b && b->House == this) {
					while (b->Storage.Get_Total_Amount() > 0 && deficit > 0) {
						int slot = b->Storage.First_Used_Slot();
						while (true) {
							if (b->Storage.Get_Amount(slot) <= 0) {
								break;
							}
							int amount = b->Storage.Decrease_Amount(1, slot);
							Tiberium.Decrease_Amount(amount, slot);
							// gamemd applies the house's IncomeMult to ore sold for a shortfall (HouseClass::TakeMoney, 0x4F9790).
							int value = static_cast<int>(Tiberiums[slot]->CreditValue * Class->IncomeMult * amount);
							deficit -= value;
							money += value;
							if (deficit < 0) {
								Credits -= deficit;
								money += deficit;
								deficit = 0;
								break;
							}
							if (deficit <= 0) {
								break;
							}
						}
					}
				}
				if (!deficit) break;
			}
		}
	} else {
		Credits -= money;
	}
	Silo_Redraw_Check(oldtib, oldcapacity);
	CreditsSpent += money;
}


/***********************************************************************************************
 * HouseClass::Refund_Money -- Refunds money to back to the house.                             *
 *                                                                                             *
 *    Use this routine when money needs to be refunded back to the house. This can occur when  *
 *    construction is aborted. At this point, the exact breakdown of Tiberium or initial       *
 *    credits used for the orignal purchase is lost. Presume as much of the money is in the    *
 *    form of Tiberium as storage capacity will allow.                                         *
 *                                                                                             *
 * INPUT:   money -- The number of credits to refund back to the house.                        *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   01/25/1995 JLB : Created.                                                                 *
 *   06/01/1995 JLB : Refunded money is never lost                                             *
 *=============================================================================================*/
void HouseClass::Refund_Money(int money)
{
	Credits += money;
}


void HouseClass::Earn_Money(int money)
{
	Watch_Note_Income(this, money);
	Refund_Money(money);
}


/***********************************************************************************************
 * HouseClass::Silo_Redraw_Check -- Flags silos to be redrawn if necessary.                    *
 *                                                                                             *
 *    Call this routine when either the capacity or tiberium levels change for a house. This   *
 *    routine will determine if the aggregate tiberium storage level will result in the        *
 *    silos changing their imagery. If this is detected, then all the silos for this house     *
 *    are flagged to be redrawn.                                                               *
 *                                                                                             *
 * INPUT:   oldtib   -- Pre-change tiberium level.                                             *
 *                                                                                             *
 *          oldcap   -- Pre-change tiberium storage capacity.                                  *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   02/02/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
void HouseClass::Silo_Redraw_Check(int oldtib, int oldcap)
{
	int oldratio = 0;
	if (oldcap) oldratio = ((double)oldtib / oldcap * 4.0) + 0.5;
	int newratio = 0;
	if (Capacity) newratio = ((double)Tiberium.Get_Total_Amount() / Capacity * 4.0)  + 0.5;

	if (oldratio != newratio) {
		for (int index = 0; index < Buildings.Count(); index++) {
			BuildingClass * b = Buildings[index];
			if (b && !b->IsInLimbo && b->House == this && b->Class->IsSiloDamage) {
				b->Mark(MARK_CHANGE);
			}
		}
	}
}


/***********************************************************************************************
 * HouseClass::Is_Ally -- Determines if the specified house is an ally.                        *
 *                                                                                             *
 *    This routine will determine if the house number specified is a ally to this house.       *
 *                                                                                             *
 * INPUT:   house -- The house number to check to see if it is an ally.                        *
 *                                                                                             *
 * OUTPUT:  Is the house an ally?                                                              *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/08/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
bool HouseClass::Is_Ally(HousesType house) const
{
	if (house == HeapID) return(true);
	if (house >= 0 && house < Houses.Count()) {
		return(Allies[Houses[house]]);
	}
	return(false);
}


/***********************************************************************************************
 * HouseClass::Is_Ally -- Determines if the specified house is an ally.                        *
 *                                                                                             *
 *    This routine will examine the specified house and determine if it is an ally.            *
 *                                                                                             *
 * INPUT:   house -- Pointer to the house object to check for ally relationship.               *
 *                                                                                             *
 * OUTPUT:  Is the specified house an ally?                                                    *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/08/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
bool HouseClass::Is_Ally(HouseClass const * house) const
{
	if (house) {
		if (house == this) {
			return(true);
		}
		return(Is_Ally(house->HeapID));
	}

	return(false);
}


/***********************************************************************************************
 * HouseClass::Is_Ally -- Checks to see if the object is an ally.                              *
 *                                                                                             *
 *    This routine will examine the specified object and return whether it is an ally or not.  *
 *                                                                                             *
 * INPUT:   object   -- The object to examine to see if it is an ally.                         *
 *                                                                                             *
 * OUTPUT:  Is the specified object an ally?                                                   *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/08/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
bool HouseClass::Is_Ally(ObjectClass const * object) const
{
	if (object) {
		return(Is_Ally(object->Owner_HouseClass()));
	}
	return(false);
}


/// <summary>
/// Is the target specified an ally of this house?
/// This overload is the catch-all for targets whose kind is not known at the call site.
/// Anything that is not an object cannot be allied with, and so is treated as hostile.
/// </summary>
/// <returns>bool; Is the target friendly toward this house?</returns>
bool HouseClass::Is_Ally(AbstractClass const * target) const
{
	ObjectClass const * object = dynamic_cast<ObjectClass const *>(target);
	if (object) {
		return(Is_Ally(object));
	}

	return(false);
}


/// <summary>
/// Does this house keep the whole map uncovered for the rest of the match?
/// </summary>
bool HouseClass::Sees_Whole_Map(void) const
{
	return(IsObserver || (IsDefeated && !Session.Options.CoachMode));
}


/// <summary>
/// Does this house only watch the match? A spectator seat does, and so does a defeated player
/// without coach mode. Input that acts for the house, such as beacons, planning, selection
/// cycles and the cheer, is refused to a watcher, as gamemd refuses it to the local observer
/// (MultiplayerObserver, set by HouseClass::AcceptDefeat at 0x4FC0B0).
/// </summary>
bool HouseClass::Is_Watching(void) const
{
	return(Sees_Whole_Map());
}


/// <summary>
/// Fetches the house whose view a person sees for this one: the player's house for every house
/// the player controls in a campaign, the house itself for a human seat outside one, and NULL
/// for a house no person plays.
/// </summary>
HouseClass * HouseClass::Player_View(void) const
{
	if (Session.Type == GAME_NORMAL) {
		return(Is_Player_Control() ? PlayerPtr : NULL);
	}
	// The heap entry is this house, without casting away const.
	return(IsHuman ? Houses[HeapID] : NULL);
}


/// <summary>
/// Is this house a player's view itself? Only such a house discovers objects by sight and
/// receives scripted reveals.
/// </summary>
bool HouseClass::Is_Player_View(void) const
{
	return(Player_View() == this);
}


/// <summary>
/// Is this house an ally of some house that is a player's view? In a campaign or a skirmish that is
/// the local player; in a network game it is any human seat, so every copy gives the same answer.
/// </summary>
bool HouseClass::Is_Ally_Of_Player_View(void) const
{
	for (int index = 0; index < Houses.Count(); index++) {
		HouseClass const * house = Houses[index];
		if (house->Is_Player_View() && Is_Ally(house)) {
			return(true);
		}
	}
	return(false);
}


/// <summary>
/// The houses that see what this house's objects uncover: itself, and under AllyReveal=yes every house it counts as an ally.
/// </summary>
HouseSet HouseClass::Sight_Viewers(void) const
{
	if (Rule->IsAllyReveal) {
		return(Allied_Houses());
	}
	HouseSet viewers;
	viewers.Set(this);
	return(viewers);
}


/// <summary>
/// Does this house have a working structure whose PowersUnit names this type?
/// </summary>
bool HouseClass::Has_Powered_Unit_Source(TechnoTypeClass const * type) const
{
	if (PoweredUnitCenters <= 0 || type == NULL) {
		return(false);
	}
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass const * building = Buildings[index];
		if (building->PoweredUnitHouse == this && building->Class->PowersUnit == type) {
			return(true);
		}
	}
	return(false);
}


/// <summary>
/// Does this house own a structure of one of these types that is built, powered and not being sold?
/// </summary>
bool HouseClass::Has_Working_Building(TypeList<BuildingTypeClass const *> const & types) const
{
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass const * building = Buildings[index];
		if (building->House == this && !building->IsInLimbo && building->Strength > 0 && types.Is_In_List(building->Class) && building->Is_Powered_On()) {
			return(true);
		}
	}
	return(false);
}


/// <summary>
/// Does this house see the other as its owner does? True for an ally, and either way round
/// between the local player and any house while the screen shows the whole map. Display only; never a simulation rule.
/// </summary>
bool HouseClass::Shares_View_With(HouseClass const * house) const
{
	return(Is_Ally(house) || (View_Sees_All() && (this == PlayerPtr || house == PlayerPtr)));
}


/// <summary>
/// Recomputes UnitsRevealedTo from the spied SpyEffect.RevealRadar structures this house owns and the views that
/// SpyEffect.KeepRadar structures left when they were lost.
/// </summary>
void HouseClass::Update_Units_Revealed_To(void)
{
	UnitsRevealedTo = KeptRevealedTo;
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass const * building = Buildings[index];
		if (building->House == this) {
			UnitsRevealedTo |= building->RadarRevealedTo;
		}
	}
}


// The local player's line as one house allies another (HouseClass::MakeAlly, 0x4F9B70): a request line for the two of
// them until both have offered, and then the alliance line.
static void Announce_Alliance(HouseClass const * from, HouseClass const * to)
{
	if (to->Is_Ally(from)) {
		if (Is_Watching_Match()) {
			return;
		}
		bool const ours = (to == PlayerPtr || PlayerPtr->Is_Ally(to)) && (from == PlayerPtr || PlayerPtr->Is_Ally(from));
		if (ours) {
			Speak(VOX_ALLIANCE_FORMED);
		} else {
			Speak_Eva("EVA_EnemyAllianceFormed");
		}
	} else if (from == PlayerPtr) {
		Speak_Eva("EVA_RequestingAlliance");
	} else if (to == PlayerPtr) {
		Speak_Eva("EVA_AllianceRequested");
	}
}


/***********************************************************************************************
 * HouseClass::Make_Ally -- Make the specified house an ally.                                  *
 *                                                                                             *
 *    This routine will make the specified house an ally to this house. An allied house will   *
 *    not be considered a threat or potential target.                                          *
 *                                                                                             *
 * INPUT:   house -- The house to make an ally of this house.                                  *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/08/1995 JLB : Created.                                                                 *
 *   08/08/1995 JLB : Breaks off combat when ally commences.                                   *
 *   10/17/1995 JLB : Added reveal base when allied.                                           *
 *=============================================================================================*/
void HouseClass::Make_Ally(HousesType house)
{
	Make_Ally(Houses[house]);
}


/// <summary>
/// Makes an ally of the house specified.
/// An allied house is no longer a threat or a legal target, so any fighting already under way
/// between the two is broken off as the alliance forms. Allying with the local player may
/// also lay this house's structures bare to them.
/// </summary>
/// <param name="house">The house to make an ally of this house.</param>
/// <param name="announce">Whether the local player hears the announcer's line for it.</param>
void HouseClass::Make_Ally(HouseClass * house, bool announce)
{
	if (Is_Allowed_To_Ally(house)) {

		Allies.Set(house);

		Recalc_Threat_Regions();
		Clear_Anger(house);

		/*
		**	Don't consider the newfound ally to be an enemy -- of course.
		*/
		if (Enemy == house->HeapID) {
			Enemy = HOUSE_NONE;
			Force_Enemy(NO_FORCED_ENEMY);
		}

		if (ScenarioInit) {
			Control.Allies.Set(house);
		}

		/*
		**	An alliance with another human player will cause the computer players (if present) to
		**	become paranoid. A campaign never does (HouseClass::MakeAlly checks SessionClass::GameMode
		**	!= 0). During scenario setup this happens only in Internet games, as in gamemd.
		*/
		if (Session.Type != GAME_NORMAL && (!ScenarioInit || Session.Type == GAME_INTERNET) && Is_Human_Player() && Rule->IsComputerParanoid && !house->Class->IsMultiplayPassive) {
			Computer_Paranoid();
		}

		if (!ScenarioInit) {

			char buffer[80];

			/*
			**	Sweep through all techno objects and perform a cheeseball tarcom clear to ensure
			**	that fighting will most likely stop when the cease fire begins.
			*/
			for (int index = 0; index < Logic.Count(); index++) {
				ObjectClass * object = Logic[index];

				if (object != NULL && Dynamic_Cast<TechnoClass *>(object) && !object->IsInLimbo && object->Owner() == HeapID) {
					TargetClass target = ((TechnoClass *)object)->TarCom;
					if (target.Is_Valid() && target.As_Techno() != NULL) {
						if (Is_Ally(target.As_Techno())) {
							((TechnoClass *)object)->Assign_Target(NULL);
						}
					}
				}
			}

			/*
			**	Cause all structures to be revealed to the house that has been
			**	allied with. As 0x4ADCD0, the vehicles and soldiers show no ground before they move,
			**	so a mission can hide them there until the player finds them.
			*/
			if (Rule->IsAllyReveal) {
				for (int index = 0; index < Buildings.Count(); index++) {
					BuildingClass * building = Buildings[index];

					if (!building->IsInLimbo && building->House == this) {
						building->Look();
					}
				}
			}

			if (Is_Human_Player() && Session.Type != GAME_NORMAL && !house->Class->IsMultiplayPassive) {
				snprintf(buffer, sizeof(buffer), Fetch_String(TXT_HAS_ALLIED), Session.Shown_Name(this).c_str(), Session.Shown_Name(house).c_str());
				Session.Messages.Add_Message(NULL, 0, buffer, House_Display_Scheme(this), TextPrintType(TPF_6PT_GRAD|TPF_USE_GRAD_PAL|TPF_FULLSHADOW), int(TICKS_PER_MINUTE * Rule->MessageDelay));

				if (announce) {
					Announce_Alliance(this, house);
				}
			}

			Map.Flag_To_Redraw();
		}
	}
}


/***********************************************************************************************
 * HouseClass::Make_Enemy -- Make an enemy of the house specified.                             *
 *                                                                                             *
 *    This routine will flag the house specified so that it will be an enemy to this house.    *
 *    Enemy houses are legal targets for attack.                                               *
 *                                                                                             *
 * INPUT:   house -- The house to make an enemy of this house.                                 *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/08/1995 JLB : Created.                                                                 *
 *   07/27/1995 JLB : Making war is a bilateral action.                                        *
 *=============================================================================================*/
void HouseClass::Make_Enemy(HousesType house)
{
	Make_Enemy(Houses[house]);
}


/// <summary>
/// Makes an enemy of the house specified.
/// This routine breaks any alliance between the two houses and stokes this house's anger
/// toward the other. Breaking an alliance is a bilateral event, so the other house is drawn
/// out of it as well.
/// </summary>
/// <param name="house">The house to make an enemy of this house.</param>
void HouseClass::Make_Enemy(HouseClass * house)
{
	if (Session.Type == GAME_NORMAL || (!house->Class->IsMultiplayPassive && !Class->IsMultiplayPassive)) {
		Add_Anger(1, house);

		if (house != NULL && Is_Ally(house)) {
			Allies.Clear(house);

			if (ScenarioInit) {
				Control.Allies.Clear(house);
			}

			Recalc_Threat_Regions();

			/*
			**	Breaking an alliance is a bilateral event.
			*/
			if (house->Is_Ally(this)) {
				house->Allies.Clear(this);

				if (ScenarioInit) {
					house->Control.Allies.Clear(this);
				}
				house->Recalc_Threat_Regions();
				house->Add_Anger(1, house);
			}

			if (Session.Type != GAME_NORMAL && !ScenarioInit && IsHuman) {
				char buffer[80];

				snprintf(buffer, sizeof(buffer), Fetch_String(TXT_AT_WAR), Session.Shown_Name(this).c_str(), Session.Shown_Name(house).c_str());
				Session.Messages.Add_Message(NULL, 0, buffer, House_Display_Scheme(this), TextPrintType(TPF_6PT_GRAD|TPF_USE_GRAD_PAL|TPF_FULLSHADOW), int(TICKS_PER_MINUTE * Rule->MessageDelay));
				Map.Flag_To_Redraw();
				if (Is_Player_Control()) {
					Speak(VOX_ALLIANCE_BROKEN);
				}
			}
		}
	}
}


/// <summary>
/// Gives the local player the whole map for the rest of the match: the fog is no longer drawn,
/// the radar stays up, and messages can only go to everyone. The caller reveals the map first.
/// </summary>
void HouseClass::Become_ObiWan(void)
{
	Session.ObiWan = 1;
	HiddenSurface->Fill(TBLACK);
	Map.Flag_To_Redraw(GS_REDRAW_ALL);
	RecalcRadar = true;
}


/***********************************************************************************************
 * HouseClass::Suggested_New_Team -- Determine what team should be created.                    *
 *                                                                                             *
 *    This routine examines the house condition and returns with the team that it thinks       *
 *    should be created. The units that are not currently a member of a team are examined      *
 *    to determine the team needed.                                                            *
 *                                                                                             *
 * INPUT:   alertcheck  -- Select from the auto-create team list.                              *
 *                                                                                             *
 * OUTPUT:  Returns with a pointer to the team type that should be created. If no team should  *
 *          be created, then NULL is returned.                                                 *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/08/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
SUGGESTED_TEAM_LIST HouseClass::Suggested_New_Team(bool alertcheck)
{
	SUGGESTED_TEAM_LIST teams = TeamTypeClass::Suggested_New_Team(this, alertcheck);
	return(teams);
}


/***********************************************************************************************
 * HouseClass::Adjust_Threat -- Adjust threat for the region specified.                        *
 *                                                                                             *
 *    This routine is called when the threat rating for a region needs to change. The region   *
 *    and threat adjustment are provided.                                                      *
 *                                                                                             *
 * INPUT:   region   -- The region that adjustment is to occur on.                             *
 *                                                                                             *
 *          threat   -- The threat adjustment to perform.                                      *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/08/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
void HouseClass::Adjust_Threat(int region, int threat)
{
	static int _val[] = {
		-MAP_REGION_WIDTH - 1,	-MAP_REGION_WIDTH, -MAP_REGION_WIDTH + 1,
		-1,							0,						 1,
		MAP_REGION_WIDTH -1,		MAP_REGION_WIDTH,	 MAP_REGION_WIDTH +1
	};
	static int _thr[] = {
		2, 1, 2,
		1, 0, 1,
		2, 1,	2
	};
	int neg;
	int * val = &_val[0];
	int * thr = &_thr[0];

	if (threat == 0) {
		return;
	}
	Note_Threat_Change();

	if (threat < 0) {
		threat = -threat;
		neg = true;
	} else {
		neg = false;
	}

	for (int lp = 0; lp < 9; lp ++) {
		Regions[region + *val].Adjust_Threat(threat >> *thr, neg);
		val++;
		thr++;
	}
}


/***********************************************************************************************
 * HouseClass::Begin_Production -- Starts production of the specified object type.             *
 *                                                                                             *
 *    This routine is called from the event system. It will start production for the object    *
 *    type specified. This will be reflected in the sidebar as well as the house factory       *
 *    tracking variables.                                                                      *
 *                                                                                             *
 * INPUT:   type  -- The type of object to begin production on.                                *
 *                                                                                             *
 *          id    -- The subtype of object.                                                    *
 *                                                                                             *
 * OUTPUT:  Returns with the reason why, or why not, production was started.                   *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/08/1995 JLB : Created.                                                                 *
 *   10/21/1996 JLB : Handles max object case.                                                 *
 *=============================================================================================*/
ProdFailType HouseClass::Begin_Production(RTTIType type, int id, bool resume)
{
	int result = true;
	FactoryClass * fptr;
	TechnoTypeClass const * tech = Fetch_Techno_Type(type, id);
	if (tech == NULL) {
		DebugString("Request to Begin_Production of type %d, ID %d was rejected. No such object type.\n", type, id);
		return(PROD_CANT);
	}

	BuildingClass *who = tech->Who_Can_Build_Me(false, true, true, this);
	bool onhold = false;

	if (who == NULL) {
		if (resume) {
			who = tech->Who_Can_Build_Me(true, false, true, this);
		}
		if (who != NULL) {
			onhold = true;
		} else {
			DebugString("Frame %d: %s's request to Begin_Production of '%s' was rejected. No-one can build.\n", Frame, Class->Name(), (const char *)tech->GivenName);
			return(PROD_CANT);
		}
	}

	BuildCatType const buildcat = Build_Category(type, id);
	bool const naval = Is_Naval_Type(type, id);
	fptr = Fetch_Factory(type, buildcat, naval);

	if (fptr == NULL) {
		fptr = new FactoryClass;

		if (fptr == NULL) {
			DebugString("Request to Begin_Production of '%s' was rejected. Unable to create factory\n", (const char *)tech->GivenName);
			return(PROD_CANT);
		}
	}

	/*
	**	If the house is already busy producing the requested object, then
	**	return with this failure code, unless we are restarting production.
	*/
	if (fptr != NULL) {
		if (fptr->Is_Building() && type == RTTI_BUILDINGTYPE && !Rule->IsBuildingProductionQueue) {
			DebugString("Frame %d: %s's request to Begin_Production of '%s' was rejected. Cannot queue buildings.\n", Frame, Class->Name(), (const char *)tech->GivenName);
			return(PROD_CANT);
		}
	}

	Set_Factory(type, buildcat, naval, fptr);

	bool has_suspended = false;
	if (fptr->IsSuspended) {
		TechnoClass *object = fptr->Object;
		if (object != NULL) {
			if (object->TClass == tech) {
				has_suspended = true;
			}
		}
	}

	if (!has_suspended) {
		result = fptr->Set(*tech, *this, resume);
	}

	if (result) {
		if (fptr->QueuedObjects.Count() && !resume && !has_suspended) {
			Map.Flag_Strips_To_Redraw();
		} else {
			fptr->Start(onhold);

			/*
			**	Link this factory to the sidebar so that proper graphic feedback
			**	can take place.
			*/
			if (PlayerPtr == this) {
				Map.Factory_Link(fptr, type, id);
			}
		}

		return(PROD_OK);
	}

	DebugString("Frame %d: %s's request to Begin_Production of '%s' was rejected. Factory was unable to create the requested object\n", Frame, Class->Name(), (char const *)tech->GivenName);

	if (fptr->QueuedObjects.Count() == 0 && fptr->Object == NULL) {
		DebugString("type=%d\n", type);
		DebugString("Frame == %d\n", Frame);
		DebugString("fptr->QueuedObjects.Count() == %d\n", fptr->QueuedObjects.Count());
		DebugString("Object->RTTI == %d\n", fptr->Object != NULL ? fptr->Object->Fetch_RTTI() : -1);
		DebugString("Object->HeapID == %d\n", fptr->Object != NULL ? fptr->Object->Fetch_Heap_ID() : -1);
		DebugString("IsSuspended\t= %d\n", fptr->IsSuspended);

		delete fptr;
		Set_Factory(type, buildcat, naval, NULL);
	}

	return(PROD_CANT);
}


/***********************************************************************************************
 * HouseClass::Suspend_Production -- Temporarily puts production on hold.                      *
 *                                                                                             *
 *    This routine is called from the event system whenever the production of the specified    *
 *    type needs to be suspended. The suspended production will be reflected in the sidebar    *
 *    as well as in the house control structure.                                               *
 *                                                                                             *
 * INPUT:   type  -- The type of object that production is being suspended for.                *
 *                                                                                             *
 * OUTPUT:  Returns why, or why not, production was suspended.                                 *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/08/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
ProdFailType HouseClass::Suspend_Production(RTTIType type, int id)
{
	FactoryClass * fptr = Fetch_Factory(type, id);

	/*
	**	If the house is already busy producing the requested object, then
	**	return with this failure code.
	*/
	if (fptr == NULL) return(PROD_CANT);

	/*
	**	Actually suspend the production.
	*/
	fptr->Suspend();

	/*
	**	Tell the sidebar that it needs to be redrawn because of this.
	*/
	if (PlayerPtr == this) {
		Map.SidebarClass::IsToRedraw = true;
		Map.IsToBlitSidebar = true;
		Map.Flag_To_Redraw();
		Map.Flag_Strips_To_Redraw();
	}

	return(PROD_OK);
}


/***********************************************************************************************
 * HouseClass::Abandon_Production -- Abandons production of item type specified.               *
 *                                                                                             *
 *    This routine is called from the event system whenever production must be abandoned for   *
 *    the type specified. This will remove the factory and pending object from the sidebar as  *
 *    well as from the house factory record.                                                   *
 *                                                                                             *
 * INPUT:   type  -- The object type that production is being suspended for.                   *
 *                                                                                             *
 * OUTPUT:  Returns the reason why or why not, production was suspended.                       *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/08/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
ProdFailType HouseClass::Abandon_Production(RTTIType type, int id)
{
	return(Abandon_Production(type, id, Build_Category(type, id), Is_Naval_Type(type, id)));
}


/***********************************************************************************************
 * HouseClass::Abandon_Production -- Abandons production in the factory a BuildCat selects.    *
 *                                                                                             *
 *    The two-argument form picks the factory from the type ID. Passing -1 as the ID with the  *
 *    category of a completed object abandons whatever that factory holds.                     *
 *                                                                                             *
 * INPUT:   type     -- The object type that production is being abandoned for.                *
 *          id       -- The type ID, or -1 to abandon the factory's object regardless of type. *
 *          buildcat -- The BuildCat from Build_Category, which picks the factory.             *
 *          naval    -- Whether the type is a naval unit type, which picks the ship factory.   *
 *                                                                                             *
 * OUTPUT:  Returns the reason why or why not, production was abandoned.                       *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *=============================================================================================*/
ProdFailType HouseClass::Abandon_Production(RTTIType type, int id, BuildCatType buildcat, bool naval)
{
	FactoryClass * fptr = Fetch_Factory(type, buildcat, naval);

	/*
	**	If there is no factory to abandon, then return with a failure code.
	*/
	if (fptr == NULL) {
		return(PROD_CANT);
	}

	if (fptr->QueuedObjects.Count() > 0 && id >= 0) {
		TechnoTypeClass const * tech = Fetch_Techno_Type(type, id);
		if (fptr->Remove_From_Queue(tech)) {
			Map.Flag_Strips_To_Redraw();
			return(PROD_OK);
		}
	}

	bool abandon = false;
	if (id == -1) {
		abandon = true;
	}
	if (!abandon) {
		TechnoClass *obj = fptr->Object;
		if (obj != NULL && id == obj->Class_Of()->Fetch_Heap_ID()) {
			abandon = true;
		}
	}

	if (!abandon) {
		return(PROD_OK);
	}

	/*
	**	Tell the sidebar that it needs to be redrawn because of this.
	*/
	if (PlayerPtr == this) {
		Map.Abandon_Production(type, fptr);

		if (type == RTTI_BUILDINGTYPE || type == RTTI_BUILDING) {
			Map.PendingObjectPtr = 0;
			Map.PendingObject = 0;
			Map.PendingHouse = HOUSE_NONE;
			Map.Set_Cursor_Shape(0);
		}
	}

	/*
	**	Abandon production of the object.
	*/
	fptr->Abandon();
	if (fptr->QueuedObjects.Count() == 0) {
		Set_Factory(type, buildcat, naval, NULL);
		delete fptr;
	} else {
		fptr->Resume_Queue();
	}

	return(PROD_OK);
}


/***********************************************************************************************
 * HouseClass::Special_Weapon_AI -- Fires special weapon.                                      *
 *                                                                                             *
 *    This routine will pick a good target to fire the special weapon specified.               *
 *                                                                                             *
 * INPUT:   id -- The special weapon id to fire.                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/24/1995 PWG : Created.                                                                 *
 *=============================================================================================*/
void HouseClass::Special_Weapon_AI(SuperWeaponType id)
{
	/*
	**	Loop through all of the building objects on the map
	**	and see which ones are available.
	*/
	BuildingClass * bestptr = NULL;
	int best = -1;

	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass * b = Buildings[index];

		/*
		**	If the building is valid, not in limbo, not in the process of
		**	being destroyed and not our ally, then we can consider it.
		*/
		if (b != NULL && !b->IsInLimbo && b->Strength && !Is_Ally(b)) {
			if (Percent_Chance(90) && (b->Value() > best || best == -1)) {
				best = b->Value();
				bestptr = b;
			}
		}
	}

	if (bestptr) {
		Cell cell = bestptr->Center_Coord().As_Cell();
		Place_Special_Blast(id, cell);
	}
}


/***********************************************************************************************
 * HouseClass::Place_Special_Blast -- Place a special blast effect at location specified.      *
 *                                                                                             *
 *    This routine will create a blast effect at the cell specified. This is the result of     *
 *    the special weapons.                                                                     *
 *                                                                                             *
 * INPUT:   id    -- The special weapon id number.                                             *
 *                                                                                             *
 *          cell  -- The location where the special weapon attack is to occur.                 *
 *                                                                                             *
 * OUTPUT:  Was the special weapon successfully fired at the location specified?               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/18/1995 JLB : commented.                                                               *
 *   07/25/1995 JLB : Added scatter effect for nuclear bomb.                                   *
 *   07/28/1995 JLB : Revamped to use super weapon class controller.                           *
 *=============================================================================================*/
bool HouseClass::Place_Special_Blast(SuperWeaponType id, Cell const & cell)
{
	// SW.UseAITargeting lets a player's click choose the target the way the computer would.
	if (SuperWeapon[id]->Class->Keys.UseAITargeting && Is_Human_Player()) {
		Cell chosen = CELL_NONE;
		if (!Pick_Super_Target(SuperWeapon[id], chosen, true)) {
			if (this == PlayerPtr && SuperWeapon[id]->Is_Ready()) {
				SuperWeapon[id]->Show_Message(SuperWeapon[id]->Class->Keys.MessageCannotFire.empty() ? std::string("MSG:CannotFire") : SuperWeapon[id]->Class->Keys.MessageCannotFire);
			}
			return(true);
		}
		SuperWeapon[id]->Discharged(this == PlayerPtr, chosen);
		return(true);
	}

	if (TeamClass::TraceScripts) {
		DebugString("TEAMTRACE frame %d house %s super %s fired at cell %d,%d\n", Frame, Class->Name(), SuperWeapon[id]->Class->Name(), (int)cell.X, (int)cell.Y);
	}
	SuperWeapon[id]->Discharged(this == PlayerPtr, cell);

	// Every computer house gets to react to a strike, as HouseClass::Fire_SW (0x4FAE50) lets it.
	if (cell != CELL_NONE) {
		for (int index = 0; index < Houses.Count(); index++) {
			Houses[index]->AI_Super_Weapon_Defense(SuperWeapon[id], cell);
		}
	}

	return(true);
}


/// <summary>
/// Lets a computer house react to a super weapon that was just fired (HouseClass::AI_SuperWeaponDefense,
/// 0x4FAF00). When the weapon's type sets AIDefendAgainst=yes and the target lies within
/// AISuperDefenseDistance of the house's base, the house rolls AISuperDefenseProbability for its
/// difficulty slot. On success it wants its force shield over its first construction yard, or over the
/// center of its base when it has none, for the next AISuperDefenseFrames frames.
/// </summary>
/// <param name="super">The super weapon that was fired.</param>
/// <param name="target">The cell it was aimed at.</param>
void HouseClass::AI_Super_Weapon_Defense(SuperClass const * super, Cell const & target)
{
	if (Class->IsMultiplayPassive || IsHuman || super == NULL || !super->Class->AIDefendAgainst) {
		return;
	}

	// gamemd 0x4FAF00 measures from the starting cell, or the origin when there is none.
	Cell const base = Starting_Cell_Or_Default();
	Coord const from = Starting_Coord_Or_Default();
	Coord const to = Map[target].Center_Coord();
	if (Gamemd_Length_3D(from.X - to.X, from.Y - to.Y, from.Z - to.Z) > Rule->AISuperDefenseDistance) {
		return;
	}

	if (Difficulty < 0 || Difficulty >= Rule->AISuperDefenseProbability.Count() || Random_Pick(0, 99) > Rule->AISuperDefenseProbability[Difficulty]) {
		return;
	}

	PreferredDefensiveCell = ConYards.Count() > 0 ? ConYards[0]->Center_Coord().As_Cell() : base;
	PreferredDefensiveCellStartTime = Frame;
}


/***********************************************************************************************
 * HouseClass::Place_Object -- Places the object (building) at location specified.             *
 *                                                                                             *
 *    This routine is called when a building has been produced and now must be placed on       *
 *    the map. When the player clicks on the map, this routine is ultimately called when the   *
 *    event passes through the event queue system.                                             *
 *                                                                                             *
 * INPUT:   type  -- The object type to place. The actual object is lifted from the sidebar.   *
 *                                                                                             *
 *          id    -- The type ID, which picks the factory (structure, defense, vehicle, ship,  *
 *                   infantry or aircraft). A placement whose ID is not the completed object's *
 *                   type is ignored. -1 accepts the completed object whatever its type.       *
 *                                                                                             *
 *                                                                                             *
 *          cell  -- The location to place the object on the map.                              *
 *                                                                                             *
 * OUTPUT:  Was the placement successful?                                                      *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/18/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
bool HouseClass::Place_Object(RTTIType type, int id, Cell const & cell)
{
	bool placed = false;
	TechnoClass * tech = 0;
	BuildCatType const buildcat = Build_Category(type, id);
	bool const naval = Is_Naval_Type(type, id);
	FactoryClass * factory = Fetch_Factory(type, buildcat, naval);

	/*
	**	Only if there is a factory active for this type, can it be "placed".
	**	In the case of a missing factory, then this request is completely bogus --
	**	ignore it. This might occur if, between two events to exit the same
	**	object, the mouse was clicked on the sidebar to start building again.
	**	The second placement event should NOT try to place the object that is
	**	just starting construction.
	*/
	if (factory && factory->Has_Completed() && (id < 0 || (factory->Get_Object() != NULL && factory->Get_Object()->Class_Of()->Fetch_Heap_ID() == id))) {
		tech = factory->Get_Object();

		if (cell == CELL_NONE || cell == Cell(-1, -1)) {
			if (tech != NULL) {

				/*
				**	Try to find a place for the object to appear from. For helicopters, it has the
				**	option of finding a nearby helipad if no helipads are free.
				*/
				TechnoClass * builder = tech->Who_Can_Build_Me(false, true);
				if (builder == NULL && tech->RTTI == RTTI_AIRCRAFT) {
					builder = tech->Who_Can_Build_Me(true, true);

				}

				if (builder != NULL) {
					int exit = builder->Exit_Object(tech);
					if (exit == 2 || (exit == 1 && builder->RTTI == RTTI_BUILDING && ((BuildingClass *)builder)->Factory != NULL)) {

						/*
						**	Since the object has left the factory under its own power, delete
						**	the production manager tied to this slot in the sidebar. Its job
						**	has been completed.
						*/
						if (Is_Player_Control()) {
							Submit_Radar_Event(RADAREVENT_FACTORY_OUTPUT, builder->Get_Coord().As_Cell());
						}
						if (exit == 2 && builder->RTTI == RTTI_BUILDING) {
							((BuildingClass *)builder)->Release_Vehicle_Clones(tech);
						}
						factory->Completed();
						Abandon_Production(type, -1, buildcat, naval);
						placed = true;
					} else {
						/*
						**	The object could not leave under it's own power. Just wait
						**	until the player tries to place the object again.
						*/
						if (tech->RTTI != RTTI_BUILDING) {
							DebugString("Failed to exit object from factory - refunding money\n");
							Abandon_Production(type, -1, buildcat, naval);
						}
						return(placed);
					}
				} else {
					return(placed);
				}
			}

		} else {
			if (tech) {
				TechnoClass * builder = tech->Who_Can_Build_Me(false, false);
				if (builder) {

					builder->Transmit_Message(RADIO_HELLO, tech);
					if (tech->Unlimbo((Cell)cell)) {
						if (tech->RTTI == RTTI_BUILDING) {
							if (((BuildingClass *)tech)->Class->IsFirestormWall) {
								Map.Place_Firestorm_Wall(cell, this, ((BuildingClass *)tech)->Class);
							} else if (((BuildingClass *)tech)->Class->ToOverlay != NULL && ((BuildingClass *)tech)->Class->ToOverlay->IsWall) {
								Map.Place_Wall(cell, this, ((BuildingClass *)tech)->Class);
							}
						}
						factory->Completed();
						tech->Transmit_Message(RADIO_COMPLETE, builder);
						Abandon_Production(type, -1, buildcat, naval);
						placed = true;

						if (tech->IsActive && !tech->DiscoveredBy[this]) {
							tech->Revealed(this);
						}

						if (PlayerPtr == this) {
							if (tech->TClass->IsSlamSoundSet) {
								Sound_Effect(tech->TClass->SlamSound);
							} else {
								Sound_Effect(Rule->BuildingSlam);
							}
							Map.Set_Cursor_Shape(0);
							Map.PendingObjectPtr = 0;
							Map.PendingObject = 0;
							Map.PendingHouse = HOUSE_NONE;
						}
					} else {
						placed = false;
						if (this == PlayerPtr) {
							Speak(VOX_DEPLOY);
						}
					}
					// The builder's contact ends with the placement (HouseClass::Place_Object, 0x4FB0E0), so a construction
					// yard never hears the structure's construction start and never enters its active state.
					builder->Transmit_Message(RADIO_OVER_OUT);
				}
			} else {

				// Play a bad sound here?
				return(placed);
			}
		}

		if (placed) {
			Just_Built(tech);

			VocType const voice = tech->TClass->TechnoKeys->CreatedVoice;
			if (voice != VOC_NONE && this == PlayerPtr) {
				if (Rule->TechnoKeys->IsCreatedVoiceGlobal) {
					tech->Queue_Voice(voice);
				} else {
					Sound_Effect(voice, tech->PositionCoord);
				}
			}

			BuildingClass const * source = tech->Who_Can_Build_Me(false, true);
			if (source != NULL && source->Class->CreateUnitSound != VOC_NONE) {
				Sound_Effect(source->Class->CreateUnitSound, tech->PositionCoord);
			}
		}
	}

	return(placed);
}


/// <summary>
/// Records that this house has just finished building an object.
/// This routine is called by the production code. The computer consults the record when it
/// decides what to build next, and the produced quantity trackers use it to keep a tally of
/// everything this house has turned out.
/// </summary>
/// <param name="product">The object that just rolled off the production line.</param>
void HouseClass::Just_Built(TechnoClass * product)
{
	IsBuiltSomething = true;
	AutoTest_Note_Built(this, product->Fetch_RTTI());

	TechnoTypeClass const * ttype = product->TClass;

	// A new object announces itself where it stands, for every house (HouseClass::RegisterJustBuilt, 0x4FB6B0).
	VocType sound = VOC_NONE;
	switch (product->Fetch_RTTI()) {
		case RTTI_UNIT: sound = Rule->CreateUnitSound; break;
		case RTTI_INFANTRY: sound = Rule->CreateInfantrySound; break;
		case RTTI_AIRCRAFT: sound = Rule->CreateAircraftSound; break;
		default: break;
	}
	if (ttype->CreateSound != VOC_NONE) {
		sound = ttype->CreateSound;
	}
	if (sound != VOC_NONE) {
		Sound_Effect(sound, product->PositionCoord);
	}

	// A DontScore type is left out of the produced tally that a negative BuildLimit reads (HouseClass::RegisterJustBuilt, 0x4FB6B0).
	switch (product->Fetch_RTTI()) {
		case RTTI_UNIT:
			JustBuiltUnit = (UnitType)ttype->Fetch_Heap_ID();
			if (!ttype->IsDontScore) {
				PUQuantity.Increment(ttype->Fetch_Heap_ID());
			}
			break;

		case RTTI_INFANTRY:
			JustBuiltInfantry = (InfantryType)ttype->Fetch_Heap_ID();
			if (!ttype->IsDontScore) {
				PIQuantity.Increment(ttype->Fetch_Heap_ID());
			}
			break;

		case RTTI_BUILDING:
			JustBuiltStructure = (StructType)ttype->Fetch_Heap_ID();
			if (!ttype->IsDontScore) {
				PBQuantity.Increment(ttype->Fetch_Heap_ID());
			}
			break;

		case RTTI_AIRCRAFT:
			JustBuiltAircraft = (AircraftType)ttype->Fetch_Heap_ID();
			if (!ttype->IsDontScore) {
				PAQuantity.Increment(ttype->Fetch_Heap_ID());
			}
			break;
	}
	IsRecalcNeeded = true;
}


/***********************************************************************************************
 * HouseClass::Manual_Place -- Inform display system of building placement mode.               *
 *                                                                                             *
 *    This routine will inform the display system that building placement mode has begun.      *
 *    The cursor will be created that matches the layout of the building shape.                *
 *                                                                                             *
 * INPUT:   builder  -- The factory that is building this object.                              *
 *                                                                                             *
 *          object   -- The building that is going to be placed down on the map.               *
 *                                                                                             *
 * OUTPUT:  Was the building placement mode successfully initiated?                            *
 *                                                                                             *
 * WARNINGS:   This merely adjusts the cursor shape. Nothing that affects networked games      *
 *             is affected.                                                                    *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/04/1995 JLB : Created.                                                                 *
 *   05/30/1995 JLB : Uses the Bib_And_Offset() function to determine bib size.                *
 *=============================================================================================*/
bool HouseClass::Manual_Place(BuildingClass * builder,  BuildingClass * object)
{
	if (this == PlayerPtr && !Map.PendingObject && builder && object) {
		/*
		**	Ensures that object selection doesn't remain when
		**	building placement takes place.
		*/
		Unselect_All();

		Map.Repair_Mode_Control(0);
		Map.Sell_Mode_Control(0);
		Map.Place_Beacon_Mode_Control(0);

		Map.PendingObject = object->Class;
		Map.PendingObjectPtr = object;
		Map.PendingHouse = HeapID;

		Map.Set_Cursor_Shape(object->Occupy_List(true));
		Map.Set_Cursor_Pos(builder->Get_Cell());
		builder->Mark(MARK_CHANGE);
		return(true);
	}
	return(false);
}


/***************************************************************************
 * HouseClass::Clobber_All -- removes all objects for this house           *
 *                                                                         *
 * INPUT:                                                                  *
 *      none.                                                              *
 *                                                                         *
 * OUTPUT:                                                                 *
 *      none.                                                              *
 *                                                                         *
 * WARNINGS:                                                               *
 *      This routine removes the house itself, so the multiplayer code     *
 *        must not rely on there being "empty" houses lying around.        *
 *                                                                         *
 * HISTORY:                                                                *
 *   05/16/1995 BRR : Created.                                             *
 *   06/09/1995 JLB : Handles aircraft.                                    *
 *=========================================================================*/
void HouseClass::Clobber_All(void)
{
	int i;

	for (i = 0; i < Technos.Count(); i++) {
		if (Technos[i]->House == this) {
			delete Technos[i];
			i--;
		}
	}
	for (i = 0; i < Triggers.Count(); i++) {
		if (Triggers[i]->Class->House == this) {
			delete Triggers[i];
			i--;
		}
	}

	delete this;
}


/***********************************************************************************************
 * HouseClass::Detach -- Removes specified object from house tracking systems.                 *
 *                                                                                             *
 *    This routine is called when an object is to be removed from the game system. If the      *
 *    specified object is part of the house tracking system, then it will be removed.          *
 *                                                                                             *
 * INPUT:   target   -- The target value of the object that is to be removed from the game.    *
 *                                                                                             *
 *          all      -- Is the target going away for good as opposed to just cloaking/hiding?  *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/18/1995 JLB : commented                                                                *
 *=============================================================================================*/
void HouseClass::Detach(AbstractClass const * target, bool all)
{
	if (ToCapture == target) {
		ToCapture = NULL;
	}

	TagClass * tag = ((AbstractClass *)target)->As_TagClass();
	if (tag != NULL) {
		HouseTags.Delete(tag);
	}

	if (target->RTTI == RTTI_BUILDING) {
		if (all) {
			ConYards.Delete(((BuildingClass *)target));
			SecretLabs.Delete(((BuildingClass *)target));
		}
	} else if (all && (target->RTTI == RTTI_INFANTRY || target->RTTI == RTTI_UNIT || target->RTTI == RTTI_AIRCRAFT)) {
		// A tunnel network's hold has no holder object of its own, so an occupant that is deleted leaves it here.
		for (CargoClass & hold : TunnelCargo) {
			hold.Detach((FootClass *)target);
		}
	}

	for (int i = 0; i < ARRAY_SIZE(Paths); i++) {
		if (Paths[i] == target) {
			Paths[i] = NULL;
		}
	}

	if (AircraftFactory == target) {
		AircraftFactory = NULL;
	}

	if (InfantryFactory == target) {
		InfantryFactory = NULL;
	}

	if (UnitFactory == target) {
		UnitFactory = NULL;
	}

	if (BuildingFactory == target) {
		BuildingFactory = NULL;
	}

	if (DefenseFactory == target) {
		DefenseFactory = NULL;
	}

	if (ShipFactory == target) {
		ShipFactory = NULL;
	}
}


/***********************************************************************************************
 * HouseClass::Does_Enemy_Building_Exist -- Checks for enemy building of specified type.       *
 *                                                                                             *
 *    This routine will examine the enemy houses and if there is a building owned by one       *
 *    of those house, true will be returned.                                                   *
 *                                                                                             *
 * INPUT:   btype -- The building type to check for.                                           *
 *                                                                                             *
 * OUTPUT:  Does a building of the specified type exist for one of the enemy houses?           *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/23/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
bool HouseClass::Does_Enemy_Building_Exist(StructType btype) const
{
	for (HousesType index = HOUSE_FIRST; index < Houses.Count(); index++) {
		HouseClass * house = Houses[index];

		if (house && !Is_Ally(house) && house->ABQuantity.Value(btype) > 0) {
			return(true);
		}
	}
	return(false);
}


/***********************************************************************************************
 * HouseClass::Suggest_New_Object -- Determine what would the next buildable object be.        *
 *                                                                                             *
 *    This routine will examine the house status and return with a techno type pointer to      *
 *    the object type that it thinks should be created. The type is restricted to match the    *
 *    type specified. Typical use of this routine is by computer controlled factories.         *
 *                                                                                             *
 * INPUT:   objecttype  -- The type of object to restrict the scan for.                        *
 *                                                                                             *
 *          kennel      -- Is this from a kennel? There are special hacks to ensure that only  *
 *                         dogs can be produced from a kennel.                                 *
 *                                                                                             *
 * OUTPUT:  Returns with a pointer to a techno type for the object type that should be         *
 *          created. If no object should be created, then NULL is returned.                    *
 *                                                                                             *
 * WARNINGS:   This is a time consuming routine. Only call when necessary.                     *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/23/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
TechnoTypeClass const * HouseClass::Suggest_New_Object(RTTIType objecttype, bool kennel) const
{
	TechnoTypeClass const * techno = NULL;

	switch (objecttype) {
		case RTTI_AIRCRAFT:
		case RTTI_AIRCRAFTTYPE:
			if (BuildAircraft != AIRCRAFT_NONE) {
				return(AircraftTypes[BuildAircraft]);
			}
			return(NULL);

		/*
		**	Unit construction is based on the rule that up to twice the number required
		**	to fill all teams will be created.
		*/
		case RTTI_UNIT:
		case RTTI_UNITTYPE:
			if (BuildUnit != UNIT_NONE) {
				return(UnitTypes[BuildUnit]);
			}
			return(NULL);

		/*
		**	Infantry construction is based on the rule that up to twice the number required
		**	to fill all teams will be created.
		*/
		case RTTI_INFANTRY:
		case RTTI_INFANTRYTYPE:
			if (BuildInfantry != INFANTRY_NONE) {
				return(InfantryTypes[BuildInfantry]);
			}
			return(NULL);

		/*
		**	Building construction is based upon the preconstruction list.
		*/
		case RTTI_BUILDING:
		case RTTI_BUILDINGTYPE:
			if (BuildStructure != STRUCT_NONE) {
				return(BuildingTypes[BuildStructure]);
			}
			return(NULL);
	}
	return(techno);
}


/***********************************************************************************************
 * HouseClass::Flag_Remove -- Removes the flag from the specified target.                      *
 *                                                                                             *
 *    This routine will remove the flag attached to the specified target object or cell.       *
 *    Call this routine before placing the object down. This is called inherently by the       *
 *    the Flag_Attach() functions.                                                             *
 *                                                                                             *
 * INPUT:   target   -- The target that the flag was attached to but will be removed from.     *
 *                                                                                             *
 *          set_home -- if true, clears the flag's waypoint designation                        *
 *                                                                                             *
 * OUTPUT:  Was the flag successfully removed from the specified target?                       *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/23/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
bool HouseClass::Flag_Remove(AbstractClass * target, bool set_home)
{
	bool rc = false;

	if (target) {

		/*
		**	Remove the flag from a unit
		*/
		UnitClass * object = target->As_UnitClass();
		if (object) {
			rc = object->Flag_Remove();
			if (rc && FlagLocation == target) {
				FlagLocation = NULL;
			}

		} else {

			/*
			**	Remove the flag from a cell
			*/
			Cell cell = target->Center_Coord().As_Cell();
			if (Map.In_Radar(cell)) {
				rc = Map[cell].Flag_Remove();
				if (rc && FlagLocation == target) {
					FlagLocation = NULL;
				}
			}
		}

		/*
		**	Handle the flag home cell:
		**	If 'set_home' is set, clear the home value & the cell's overlay
		*/
		if (set_home) {
			if (FlagHome != CELL_NONE) {
				Map[FlagHome].Overlay = OVERLAY_NONE;
				FlagHome = CELL_NONE;
			}
		}
		return(rc);
	}
	return(false);
}


/***********************************************************************************************
 * HouseClass::Flag_Attach -- Attach flag to specified cell (or thereabouts).                  *
 *                                                                                             *
 *    This routine will attach the house flag to the location specified. If the location       *
 *    cannot contain the flag, then a suitable nearby location will be selected.               *
 *                                                                                             *
 * INPUT:   cell  -- The desired cell location to place the flag.                              *
 *                                                                                             *
 *          set_home -- if true, resets the flag's waypoint designation                        *
 *                                                                                             *
 * OUTPUT:  Was the flag successfully placed?                                                  *
 *                                                                                             *
 * WARNINGS:   The cell picked for the flag might very likely not be the cell requested.       *
 *             Check the FlagLocation value to determine the final cell resting spot.          *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/23/1995 JLB : Created.                                                                 *
 *   10/08/1996 JLB : Uses map nearby cell scanning handler.                                   *
 *=============================================================================================*/
bool HouseClass::Flag_Attach(Cell const & cell, bool set_home)
{
	bool rc;

	/*
	**	Only continue if this cell is a legal placement cell.
	*/
	if (Map.In_Radar(cell)) {

		/*
		**	If the flag already exists, then it must be removed from the object
		**	it is attached to.
		*/
		Flag_Remove(FlagLocation, set_home);

		/*
		**	Attach the flag to the cell specified. If it can't be placed, then pick
		**	a nearby cell where it can be placed.
		*/
		Cell newcell = cell;
		rc = Map[newcell].Flag_Place(Class->House);
		if (!rc) {
			newcell = Map.Nearby_Location(cell, SPEED_TRACK);
			if (newcell != CELL_NONE) {
				rc = Map[newcell].Flag_Place(Class->House);
			}
		}

		/*
		**	If we've found a spot for the flag, place the flag at the new cell.
		**	if 'set_home' is set, OR this house has no current flag home cell,
		**	mark that cell as this house's flag home cell.
		*/
		if (rc) {
			FlagLocation = &Map[newcell];
		}

		return(rc);
	}
	return(false);
}


/***********************************************************************************************
 * HouseClass::Flag_Attach -- Attaches the house flag the specified unit.                      *
 *                                                                                             *
 *    This routine will attach the house flag to the specified unit. This routine is called    *
 *    when a unit drives over a cell containing a flag.                                        *
 *                                                                                             *
 * INPUT:   object   -- Pointer to the object that the house flag is to be attached to.        *
 *                                                                                             *
 *          set_home -- if true, clears the flag's waypoint designation                        *
 *                                                                                             *
 * OUTPUT:  Was the flag attached successfully?                                                *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/23/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
bool HouseClass::Flag_Attach(UnitClass * object, bool set_home)
{
	if (object && !object->IsInLimbo) {
		Flag_Remove(FlagLocation, set_home);

		/*
		**	Attach the flag to the object.
		*/
		object->Flag_Attach(Class->House);
		FlagLocation = object;
		return(true);
	}
	return(false);
}


/// <summary>
/// Removes a living vehicle from the game with no death sequence, as gamemd's FootClass::UnInit
/// (0x4DE5D0) does. The vehicle frees the units it holds, drops its target locomotion and
/// bomb, and kills its passengers before it is queued for deletion.
/// </summary>
static void Uninit_Vehicle(UnitClass * unit)
{
	if (unit->CaptureManager) {
		unit->CaptureManager->Free_All();
	}
	if (unit->LocomotorTarget != NULL) {
		unit->Release_Locomotor(true);
	}
	if (unit->BombOwner != NULL) {
		unit->Disarm_Bomb();
	}
	unit->Kill_Cargo(NULL);
	unit->Delete_Me();
}


/// <summary>
/// The objects a destroy-all pass takes from a house. The defeat pass takes everything; each
/// trigger action takes one kind.
/// </summary>
enum DestroyScope
{
	DESTROY_SCOPE_EVERYTHING,
	DESTROY_SCOPE_BUILDINGS,
	DESTROY_SCOPE_LAND,
	DESTROY_SCOPE_NAVAL,
};


/// <summary>
/// Does a destroy-all pass of the given scope take this techno from the house? The original
/// owner decides, so a unit that another house's mind control holds still counts for the house
/// it was taken from. Only the defeat pass takes objects in limbo (passengers and the like),
/// as gamemd's DestroyAll (0x4FC6D0) does.
/// </summary>
/// <returns>bool; Is the techno one of the house's objects this pass takes?</returns>
static bool Is_Destroy_Target(TechnoClass * techno, HouseClass const * house, DestroyScope scope)
{
	if (techno->Original_Owner() != house) {
		return(false);
	}
	bool const building = techno->RTTI == RTTI_BUILDING;

	switch (scope) {
		case DESTROY_SCOPE_EVERYTHING:
			return(true);

		case DESTROY_SCOPE_BUILDINGS:
			return(building && !techno->IsInLimbo);

		case DESTROY_SCOPE_LAND:
			return(!building && !techno->IsInLimbo && !techno->TClass->IsNaval);

		case DESTROY_SCOPE_NAVAL:
			return(!building && !techno->IsInLimbo && techno->TClass->IsNaval);
	}
	return(false);
}


/// <summary>
/// Spares a unit of a defeated house that another house's mind control still holds: the Civilian-side house becomes
/// the one that gets it back when it is freed. Without such a house the unit is not spared (0x472330).
/// </summary>
/// <returns>bool; Was the unit spared?</returns>
static bool Leave_To_Civilians(TechnoClass * techno, HouseClass const * house)
{
	if (techno->House == house || techno->Original_Owner() != house || techno->MindControlledBy == NULL || !techno->MindControlledBy->CaptureManager) {
		return(false);
	}
	HouseClass * const civilians = Civilian_House();
	return(civilians != NULL && techno->MindControlledBy->CaptureManager->Set_Original_Owner(techno, civilians));
}


/// <summary>
/// Hits every object of the house that the scope selects with one shot of its own strength from
/// the C4 warhead, in the order of the technos list. A hit that leaves the object standing does
/// not repeat in the same pass.
/// </summary>
static void Destroy_Selected(HouseClass * house, DestroyScope scope)
{
	TechnoClass * last = NULL;
	int index = 0;

	// Nothing can hit a structure that is not on the map, so it goes without the shot the others die of.
	if (scope == DESTROY_SCOPE_EVERYTHING || scope == DESTROY_SCOPE_BUILDINGS) {
		Limbo_Kill_All(*house);
	}

	while (index < Technos.Count()) {
		TechnoClass * techno = Technos[index];
		bool const spared = scope == DESTROY_SCOPE_EVERYTHING && Leave_To_Civilians(techno, house);
		if (techno == last || spared || !Is_Destroy_Target(techno, house, scope)) {
			index++;
			continue;
		}

		last = techno;
		bool const was_inside = techno->IsInLimbo && techno->Is_Foot();
		Destroy_Despite_Cheat(techno);

		// A passenger destroyed in limbo (in an ally's transport, or a tunnel entrance's hold) never runs the death sequence the hit started, so it is deleted here.
		if (was_inside && techno->IsActive && techno->Strength <= 0) {
			techno->Delete_Me();
		}
	}
}


static void Log_Game_End(HouseClass const * house, char const * verdict, char const * reason)
{
	DebugString("Game end: %s %s at frame %d: %s\n", house->Class->Name(), verdict, (int)Frame, reason != NULL ? reason : "no reason given");
}


// Whether every person in the match is a spectator, so that only computer players fight.
static bool Only_Spectators_Watch(void)
{
	bool watched = false;
	for (int index = 0; index < Houses.Count(); index++) {
		if (Houses[index] != NULL && Houses[index]->IsHuman) {
			if (!Houses[index]->IsObserver) {
				return(false);
			}
			watched = true;
		}
	}
	return(watched);
}


/***************************************************************************
 * HouseClass::MPlayer_Defeated -- multiplayer; house is defeated          *
 *                                                                         *
 * INPUT:                                                                  *
 *      none.                                                              *
 *                                                                         *
 * OUTPUT:                                                                 *
 *      none.                                                              *
 *                                                                         *
 * WARNINGS:                                                               *
 *      none.                                                              *
 *                                                                         *
 * HISTORY:                                                                *
 *   05/25/1995 BRR : Created.                                             *
 *=========================================================================*/
void HouseClass::MPlayer_Defeated(char const * reason)
{
	char txt[80];
	int i,j;
	HouseClass * hptr;
	HouseClass * hptr2;
	int num_alive;
	int num_humans;
	bool all_allies;

	/*
	**	Set the defeat flag for this house
	*/
	IsDefeated = true;
	Log_Game_End(this, "defeated", reason);

	/*
	**	If this is a computer controlled house, then all computer controlled
	**	houses become paranoid. Campaign missions never do this (HouseClass::AcceptDefeat
	**	checks SessionClass::GameMode != 0, which is every mode except the campaign).
	*/
	if (IQ == Rule->MaxIQ && !Is_Human_Player() && Rule->IsComputerParanoid && Session.Type != GAME_NORMAL) {
		Computer_Paranoid();
	}

	/*
	**	Remove this house's flag & flag home cell
	*/
	if (Scen->Special.IsCaptureTheFlag) {
		if (FlagLocation) {
			Flag_Remove(FlagLocation, true);
		} else {
			if (FlagHome != CELL_NONE) {
				Flag_Remove(&Map[FlagHome], true);
			}
		}
	}

	/*
	 * With the harvester truce on, every living vehicle this house owns is removed, not only
	 * its harvesters (gamemd's AcceptDefeat, 0x4FC0B0, under SpecialFlags bit 0x800).
	 */
	if (Session.Type != GAME_NORMAL && Scen->Special.IsHarvesterImmune) {
		for (int i = 0; i < Units.Count(); i++) {
			UnitClass * unit = Units[i];
			if (unit->House == this && unit->IsActive) {
				Uninit_Vehicle(unit);
			}
		}
	}

	/*
	**	If this is me:
	**	- Set MPlayerObiWan, so I can only send messages to all players, and
	**	not just one (so I can't be obnoxiously omnipotent), and reveal the
	**	map -- unless coach mode leaves me with my allies' vision instead
	**	- Add my defeat message
	*/
	if (Sees_Whole_Map()) {
		Map.Reveal_The_Map(this, true);
	}

	if (PlayerPtr == this) {
		// Ending planning queues its commit, as PlanningNodeClass::ExitPlanningMode (0x637A10) does.
		Map.Planning_Mode_Control(0, -1);
		Map.Place_Beacon_Mode_Control(0);
		if (!Session.Options.CoachMode) {
			Become_ObiWan();
		}

		/*
		**	Pop up a message showing that I was defeated
		*/
		snprintf(txt, sizeof(txt), Fetch_String(TXT_PLAYER_DEFEATED), Session.Shown_Name(this).c_str());
		Session.Messages.Add_Message(NULL, 0, txt, Session.ColorIdx,
		TextPrintType(TPF_6PT_GRAD|TPF_USE_GRAD_PAL|TPF_FULLSHADOW), int(Rule->MessageDelay * TICKS_PER_MINUTE));

		Speak(VOX_YOU_HAVE_LOST);
		Map.Flag_To_Redraw();
		DebugString("MPlayer_Defeated() - Player %s has been defeated (OBIWAN MODE)\n", (char const *)IniName);

	} else {

		/*
		**	If it wasn't me, find out who was defeated
		*/
		if (!Class->IsMultiplayPassive) {
			snprintf(txt, sizeof(txt), Fetch_String(TXT_PLAYER_DEFEATED), Session.Shown_Name(this).c_str());

			Session.Messages.Add_Message(NULL, 0, txt, House_Display_Scheme(this),
				TextPrintType(TPF_6PT_GRAD | TPF_USE_GRAD_PAL | TPF_FULLSHADOW), int(Rule->MessageDelay * TICKS_PER_MINUTE));
			Speak(VOX_PLAYER_WAS_DEFEATED);
			Map.Flag_To_Redraw();
		}
		DebugString("MPlayer_Defeated() - Opponent %s has been defeated\n", (char const *)IniName);
	}

	/*
	**	Find out how many players are left alive.
	*/
	num_alive = 0;
	num_humans = 0;
	for (i = 0; i < Houses.Count(); i++) {
		hptr = Houses[i];
		if (hptr && !hptr->IsDefeated && !hptr->Class->IsMultiplayPassive) {
			if (hptr->Is_Human_Player()) {
				num_humans++;
			}
			num_alive++;
		}
	}
	DebugString("MPlayer_Defeated() - Alive = %d, Humans = %d\n", num_alive, num_humans);

	/*
	**	The menu battle has no player to win or lose. Shellmap_Service starts another battle when
	**	fewer than two houses are left, so a defeat there flags nothing.
	*/
	if (Shellmap_In_Scope()) {
		return;
	}

	/*
	**	If all the houses left alive are allied with each other, then in reality
	**	there's only one player left:
	*/
	all_allies = true;
	for (i = 0; i < Houses.Count(); i++) {

		/*
		**	Get a pointer to this house
		*/
		hptr = Houses[i];
		if (!hptr || hptr->IsDefeated || hptr->Class->IsMultiplayPassive)
			continue;

		/*
		**	Loop through all houses; if there's one left alive that this house
		**	isn't allied with, then all_allies will be false
		*/
		for (j = 0; j < Houses.Count(); j++) {
			hptr2 = Houses[j];
			if (!hptr2) {
				continue;
			}

			if (!hptr2->IsDefeated && !hptr2->Class->IsMultiplayPassive && (!hptr->Is_Ally(hptr2) || !hptr2->Is_Ally(hptr))) {
				all_allies = false;
				break;
			}
		}
		if (!all_allies) {
			break;
		}
	}

	/*
	**	If all houses left are allies, set 'num_alive' to 1; game over.
	*/
	if (all_allies) {
		Session.SawGameCompletion = true;
		DebugString("Saw game completion due to player defeat\n");
		DebugString("MPlayer_Defeated() - All remaining players are allied\n");
		num_alive = 1;
	}

	/*
	**	The match goes on only while a hostile pair of houses is alive and a person is alive.
	**	gamemd's HouseClass::AcceptDefeat (0x4FC0B0) returns early in exactly that case. With no
	**	hostile pair the survivors count as one side (num_alive is 1 above), and with no person
	**	alive the first defeat ends the match, watchers and computer players alone included.
	*/
	// A match whose only people are spectators is the computer players' own, so it runs until one side is left.
	bool game_over = (num_alive == 1 || (num_humans == 0 && !Only_Spectators_Watch()));
	if (game_over) {
		IsToDie = false;

		/*
		 * In a Cooperative match against other machines a defeated player still wins when a person
		 * is still alive and the living houses are on one side, as gamemd's HouseClass::AcceptDefeat
		 * (0x4FC0B0) gives the win to CurrentPlayer. Two living allied people count as well.
		 */
		bool const allies_win = MPMode_Is_Cooperative_Match() && num_alive == 1 && num_humans > 0;

		if (PlayerPtr->IsDefeated && !allies_win) {
			DebugString("MPlayer_Defeated() - Flag_To_Lose\n");
			PlayerPtr->Flag_To_Lose("no hostile house or no person left alive", false);
		} else {
			DebugString("MPlayer_Defeated() - Flag_To_Win\n");
			PlayerPtr->Flag_To_Win("no hostile house or no person left alive", false);
		}
	}
}


/// <summary>
/// Destroys every object this house still owns, as gamemd's HouseClass::DestroyAll (0x4FC6D0)
/// does before a defeat is accepted, and as the Destroy house trigger action does.
/// </summary>
void HouseClass::Destroy_All(void)
{
	Destroy_Selected(this, DESTROY_SCOPE_EVERYTHING);
}


/// <summary>
/// Destroys every building this house owns (gamemd's HouseClass::DestroyAllBuildings, 0x4FC790).
/// </summary>
void HouseClass::Destroy_All_Buildings(void)
{
	Destroy_Selected(this, DESTROY_SCOPE_BUILDINGS);
}


/// <summary>
/// Destroys every infantry, aircraft and land vehicle this house owns, not its buildings or naval
/// vehicles (gamemd's HouseClass::DestroyAllNonBuildingsNonNaval, 0x4FC820).
/// </summary>
void HouseClass::Destroy_All_Non_Buildings_Non_Naval(void)
{
	Destroy_Selected(this, DESTROY_SCOPE_LAND);
}


/// <summary>
/// Destroys every naval vehicle this house owns (gamemd's HouseClass::DestroyAllNonBuildingsNaval, 0x4FC8D0).
/// </summary>
void HouseClass::Destroy_All_Non_Buildings_Naval(void)
{
	Destroy_Selected(this, DESTROY_SCOPE_NAVAL);
}


/// <summary>
/// Defeats this house: destroys every object it still owns, then runs MPlayer_Defeated.
/// </summary>
void HouseClass::Defeat_Now(char const * reason)
{
	Destroy_All();
	MPlayer_Defeated(reason);
}


// Starts the grace period a flagged house plays out. Outside GAME_NORMAL and GAME_SKIRMISH sessions
// it ends on a multiple of 10 frames that is at least MaxAhead frames away.
void HouseClass::Start_Borrowed_Time(void)
{
	BorrowedTime = int(TICKS_PER_MINUTE * Rule->SavourDelay);
	if (Session.Type != GAME_NORMAL && Session.Type != GAME_SKIRMISH) {
		int time = Frame + std::max((int)BorrowedTime, (int)Session.MaxAhead);
		BorrowedTime = 10 * ((time + 9) / 10) - Frame;
	}
	DebugString("Frame %d, BorrowedTime == %d\n", Frame, (int)BorrowedTime);
}


/***********************************************************************************************
 * HouseClass::Flag_To_Die -- Flags the house to blow up soon.                                 *
 *                                                                                             *
 *    When this routine is called, the house will blow up after a period of time. Typically    *
 *    this is called when the flag is captured or the HQ destroyed.                            *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Was the house flagged to blow up?                                                  *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/20/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
bool HouseClass::Flag_To_Die(char const * reason)
{
	if (!IsToWin && !IsToDie && !IsToLose) {
		IsToDie = true;
		Log_Game_End(this, "die", reason);
		// The house is destroyed on its next turn, without the delay of a win or a loss (HouseClass::FlagToDie, 0x4FC980).
		BorrowedTime = 0;
	}
	return(IsToDie);
}


/***********************************************************************************************
 * HouseClass::Flag_To_Win -- Flags the house to win soon.                                     *
 *                                                                                             *
 *    When this routine is called, the house will be declared the winner after a period of     *
 *    time.                                                                                    *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Was the house flagged to win?                                                      *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/20/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
// Plays the music that the player's side names for a game won or lost (IngameScore.WinTheme and IngameScore.LoseTheme of Phobos).
static void Play_End_Theme(bool is_win)
{
	SideClass const * const side = PlayerPtr != NULL ? PlayerPtr->Acted_Side() : NULL;
	if (side == NULL) {
		return;
	}
	std::string const & name = is_win ? side->InterfaceKeys.WinTheme : side->InterfaceKeys.LoseTheme;
	ThemeType const theme = name.empty() ? THEME_NONE : Theme.From_Name(name.c_str());
	if (theme != THEME_NONE) {
		DebugString("The game ends with the theme %s\n", name.c_str());
		Theme.Play_Song(theme);
	} else if (!name.empty()) {
		DebugString("The side names the theme %s, which the game does not have\n", name.c_str());
	}
}


bool HouseClass::Flag_To_Win(char const * reason, bool silent)
{
	if (!IsToWin && !IsToDie && !IsToLose) {
		IsToWin = true;
		Log_Game_End(this, "win", reason);
		if (!silent) {
			Start_Borrowed_Time();
		}
		if (Session.Type == GAME_NORMAL && Is_Player_Control()) {
			Lock_Scenario_Input();
			// gamemd (0x4FCB39) sets the string table's TXT_SCENARIO_WON with frame 0 of GRFXTXT.SHP, then speaks EVA_MissionAccomplished.
			TacticalMap->Set_Caption_Text(Fetch_String("TXT_SCENARIO_WON"), Tactical::CAPTION_MISSION_ACCOMPLISHED);
			Speak(VOX_ACCOMPLISHED);
			Map.Flag_To_Redraw();
		} else if (Is_Player_Control() && !IsObserver) {
			TacticalMap->Set_Caption_Text(Fetch_String("TXT_VICTORIOUS"), Tactical::CAPTION_VICTORIOUS);
			Speak(VOX_YOU_ARE_VICTORIOUS);
			Map.Flag_To_Redraw();
		}
		if (this == PlayerPtr) {
			Play_End_Theme(true);
		}
	}
	return(IsToWin);
}


/***********************************************************************************************
 * HouseClass::Flag_To_Lose -- Flags the house to die soon.                                    *
 *                                                                                             *
 *    When this routine is called, it will spell the doom of this house. In a short while      *
 *    all of the object owned by this house will explode. Typical use of this routine is when  *
 *    the flag has been captured or the command vehicle has been destroyed.                    *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Has the doom been initiated?                                                       *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/12/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
bool HouseClass::Flag_To_Lose(char const * reason, bool silent)
{
	IsToWin = false;
	if (!IsToDie && !IsToLose) {
		IsToLose = true;
		Log_Game_End(this, "lose", reason);
		if (!silent) {
			Start_Borrowed_Time();
		}
		if (Session.Type == GAME_NORMAL && Is_Player_Control()) {
			Lock_Scenario_Input();
			// gamemd (0x4FCD22): TXT_SCENARIO_LOST with frame 1, then EVA_MissionFailed.
			TacticalMap->Set_Caption_Text(Fetch_String("TXT_SCENARIO_LOST"), Tactical::CAPTION_MISSION_FAILED);
			Speak(VOX_FAIL);
			Map.Flag_To_Redraw();
		} else if (Is_Player_Control()) {
			// A watcher gets the caption but no voice, as gamemd's Lose (0x4FCBD0) gives its local observer.
			TacticalMap->Set_Caption_Text(Fetch_String("TXT_LOST"), Tactical::CAPTION_GAME_OVER);
			if (!IsObserver) {
				Speak(VOX_YOU_HAVE_LOST);
			}
			Map.Flag_To_Redraw();
		}
		if (this == PlayerPtr) {
			Play_End_Theme(false);
		}
	}
	return(IsToLose);
}


/// <summary>
/// Flags this house to bring its game to an end.
/// Use this routine to wind the scenario up regardless of who has earned the victory. A
/// house with no verdict yet is awarded the win; one already flagged merely gets the grace
/// period it needs to play the ending out.
/// </summary>
void HouseClass::Flag_To_End(void)
{
	if (!IsToLose && !IsToWin) {
		Flag_To_Win("game ended");
	} else {
		BorrowedTime.Start();
	}
}


/***********************************************************************************************
 * HouseClass::Init_Data -- Initializes the multiplayer color data.                            *
 *                                                                                             *
 *    This routine is called when initializing the color and remap data for this house. The    *
 *    primary user of this routine is the multiplayer version of the game, especially for      *
 *    saving & loading multiplayer games.                                                      *
 *                                                                                             *
 * INPUT:   color    -- The color of this house.                                               *
 *                                                                                             *
 *          house    -- The house that this should act like.                                   *
 *                                                                                             *
 *          credits  -- The initial credits to assign to this house.                           *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/29/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
void HouseClass::Init_Data(int color, HousesType house, int credits)
{
	Credits = Control.InitialCredits = credits;
	Credits = credits;
	Class->Scheme = color;
	Scheme = color;
}


/// <summary>
/// Whether this house's structures wear down while it is short of power (Ares Degrade.Enabled): the house's Degrades in a campaign
/// map, else its country's, else all but a MultiplayPassive country.
/// </summary>
bool HouseClass::Degrades_Structures(void) const
{
	if (Degrades >= 0) {
		return(Degrades != 0);
	}
	if (Class->Degrades >= 0) {
		return(Class->Degrades != 0);
	}
	return(!Class->IsMultiplayPassive);
}


/// <summary>
/// Wears down this house's structures for one DamageDelay of low power (Ares Degrade.Enabled). Each structure above its
/// Degrade.Percentage of its strength takes its Degrade amount from the C4Warhead, with no attacker; the list is taken
/// first, as a structure that falls can take others with it.
/// </summary>
void HouseClass::Degrade_Structures(void)
{
	std::vector<BuildingClass *> owned;
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass * building = Buildings[index];
		if (building->House == this && building->IsActive && !building->IsInLimbo) {
			owned.push_back(building);
		}
	}
	double const rule_floor = ProductionRules::Type_Or_Rule(Rule->DegradePercentage, Rule->ConditionYellow);
	for (BuildingClass * building : owned) {
		int damage = EconomyRules::Degrade_Amount(building->Class->DegradeAmount, building->Class->Power - building->Class->Drain, Rule->DegradeAmountNormal, Rule->DegradeAmountConsumer);
		double const floor = ProductionRules::Type_Or_Rule(building->Class->DegradePercentage, rule_floor);
		if (building->IsActive && damage > 0 && building->Get_Health_Ratio() > floor) {
			building->Take_Damage(damage, 0, Rule->C4Warhead, NULL, false);
		}
	}
}


/// <summary>
/// Adds to the power the house has whatever its buildings make (Ares's Auxiliary Power). A negative sum counts as
/// power the house uses, and the sum is kept inside the range of an int.
/// </summary>
void HouseClass::Add_Auxiliary_Power(int amount)
{
	int64_t const total = (int64_t)AuxiliaryPower + amount;
	AuxiliaryPower = (int)std::clamp<int64_t>(total, std::numeric_limits<int>::min(), std::numeric_limits<int>::max());
	RecalcPower = true;
}


/***********************************************************************************************
 * HouseClass::Power_Fraction -- Fetches the current power output rating.                      *
 *                                                                                             *
 *    Use this routine to fetch the current power output as a fixed point fraction. The        *
 *    value 0x0100 is 100% power.                                                              *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns with power rating as a fixed pointer number.                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/22/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
double HouseClass::Power_Fraction(void) const
{
	// The full power cheat reports full power for the player's house; the raw Power and Drain values stay as they are.
	if (Debug_Cheat_Active_For(DebugCheat::FULL_POWER, this)) return(1);
	if (Power >= Drain || Drain == 0) return(1);

	if (Power) {
		// Divided at double precision, as gamemd does (0x4FCE30); a caller that stores the ratio as float32 truncates it.
		return(static_cast<double>(Power) / static_cast<double>(Drain));
	}
	return(0);
}


/***********************************************************************************************
 * HouseClass::Sell_Wall -- Tries to sell the wall at the specified location.                  *
 *                                                                                             *
 *    This routine will try to sell the wall at the specified location. If there is a wall     *
 *    present and it is owned by this house, then it can be sold.                              *
 *                                                                                             *
 * INPUT:   cell  -- The cell that wall selling is desired.                                    *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   08/05/1995 JLB : Created.                                                                 *
 *   11/02/1996 JLB : Checks unsellable bit for wall type.                                     *
 *=============================================================================================*/
void HouseClass::Sell_Wall(Cell const & cell, bool quiet)
{
	if (cell != CELL_NONE) {
		CellClass const & cptr = Map[cell];
		OverlayType overlay = cptr.Overlay;

		if (overlay != OVERLAY_NONE) {
			HousesType owner = cptr.Owner;

			if (owner != HOUSE_NONE && Houses[owner]->Is_Human_Player()) {
				OverlayTypeClass const * optr = OverlayTypes[overlay];

				if (optr->IsWall) {
					BuildingTypeClass const * btype = NULL;
					for (int i = 0; i < BuildingTypes.Count(); i++) {
						if (BuildingTypes[i]->ToOverlay == optr) {
							btype = BuildingTypes[i];
							break;
						}
					}

					if (btype != NULL && !btype->IsUnsellable) {

						if (PlayerPtr == this && !quiet) {
							Sound_Effect(Rule->SellSound);
						}

						btype->Cost_Of(this);
						Map[cell].Overlay = OVERLAY_NONE;
						Map[cell].OverlayData = 0;
						Map[cell].Owner = HOUSE_NONE;
						Map[cell].Recalc_Attributes();
						Map[cell].Wall_Update();
						Map.Radar_Background(cell);
						Map.Update_Cell_Zone(cell);
						Map.Update_Cell_Subzones(cell);
					}
				}
			}
		}
	}
}


/***********************************************************************************************
 * HouseClass::Suggest_New_Building -- Examines the situation and suggests a building.         *
 *                                                                                             *
 *    This routine is called when a construction yard needs to know what to build next. It     *
 *    will either examine the prebuilt base list or try to figure out what to build next       *
 *    based on the current game situation.                                                     *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns with a pointer to the building type class to build.                        *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/27/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
BuildingTypeClass const * HouseClass::Suggest_New_Building(void) const
{
	if (BuildStructure != STRUCT_NONE) {
		return(BuildingTypes[BuildStructure]);
	}
	return(NULL);
}


/***********************************************************************************************
 * HouseClass::Find_Building -- Finds a building of specified type.                            *
 *                                                                                             *
 *    This routine is used to find a building of the specified type. This is particularly      *
 *    useful for when some event requires a specific building instance. The nuclear missile    *
 *    launch is a good example.                                                                *
 *                                                                                             *
 * INPUT:   type  -- The building type to scan for.                                            *
 *                                                                                             *
 *          zone  -- The zone that the building must be located in. If no zone specific search *
 *                   is desired, then pass ZONE_NONE.                                          *
 *                                                                                             *
 * OUTPUT:  Returns with a pointer to the building type requested. If there is no building     *
 *          of the type requested, then NULL is returned.                                      *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/27/1995 JLB : Created.                                                                 *
 *   10/02/1995 JLB : Allows for zone specifics.                                               *
 *=============================================================================================*/
BuildingClass * HouseClass::Find_Building(StructType type, ZoneType zone) const
{
	/*
	**	Only scan if we KNOW there is at least one building of the type
	**	requested.
	*/
	if (BQuantity.Value(type) > 0) {

		/*
		**	Search for a suitable launch site for this missile.
		*/
		for (int index = 0; index < Buildings.Count(); index++) {
			BuildingClass * b = Buildings[index];
			if (b && !b->IsInLimbo && this == b->House && BuildingTypes.ID(b->Class) == type) {
				if (zone == ZONE_NONE || Which_Zone(b) == zone) {
					return(b);
				}
			}
		}
	}
	return(NULL);
}


/***********************************************************************************************
 * HouseClass::Find_Build_Location -- Finds a suitable building location.                      *
 *                                                                                             *
 *    This routine is used to find a suitable building location for the building specified.    *
 *    The auto base building logic uses this when building the base for the computer.          *
 *                                                                                             *
 * INPUT:   building -- Pointer to the building that needs to be placed down.                  *
 *                                                                                             *
 * OUTPUT:  Returns with the coordinate to place the building at. If there are no suitable     *
 *          locations, then NULL is returned.                                                  *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/27/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
Coord HouseClass::Find_Build_Location(BuildingClass * building) const
{
	return(COORD_NONE);
}


/***********************************************************************************************
 * HouseClass::Recalc_Center -- Recalculates the center point of the base.                     *
 *                                                                                             *
 *    This routine will average the location of the base and record the center point. The      *
 *    recorded center point is used to determine such things as how far the base is spread     *
 *    out and where to protect the most. This routine should be called whenever a building     *
 *    is created or destroyed.                                                                 *
 *                                                                                             *
 * INPUT:   left_out -- A building that does not count yet, or NULL.                           *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/28/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
void HouseClass::Recalc_Center(BuildingClass const * left_out)
{
	/*
	**	First presume that there is no base. If there is a base, then these values will be
	**	properly filled in below.
	*/
	Center = COORD_NONE;
	BaseSpawnCell = CELL_NONE;
	Radius = 0;
	for (ZoneType zone = ZONE_FIRST; zone < ZONE_COUNT; zone++) {
		ZoneInfo[zone].AirDefense = 0;
		ZoneInfo[zone].ArmorDefense = 0;
		ZoneInfo[zone].InfantryDefense = 0;
	}

	auto const counts = [this, left_out](BuildingClass const * b) {
		return(b != NULL && b != left_out && !b->IsInLimbo && b->House == this && b->Strength > 0 && !b->Class->TechnoKeys->IsIgnoredForBaseCenter);
	};

	/*
	**	Only process the center base size/position calculation if there are buildings to
	**	consider. When no buildings for this house are present, then no processing need
	**	occur.
	*/
	if (CurBuildings > 0) {
		int x = 0;
		int y = 0;
		int count = 0;
		int index;
		// A type's price reads every structure of the house and is the same for the whole pass.
		std::unordered_map<BuildingTypeClass const *, int> weights;

		for (index = 0; index < Buildings.Count(); index++) {
			BuildingClass const * b = Buildings[index];

			if (counts(b)) {

				/*
				**	Give more "weight" to buildings that cost more. The presumption is that cheap
				**	buildings don't affect the base disposition as much as the more expensive
				**	buildings do.
				*/
				auto found = weights.find(b->Class);
				if (found == weights.end()) {
					found = weights.emplace(b->Class, (b->Class->Cost_Of(this) / 1000)+1).first;
				}
				int const weight = found->second;
				for (int i = 0; i < weight; i++) {
					x += b->Center_Coord().X;
					y += b->Center_Coord().Y;
					count++;
				}
			}
		}

		/*
		**	This second check for quantity of buildings is necessary because the first
		**	check against CurBuildings doesn't take into account if the building is in
		**	limbo, but for base calculation, the limbo state disqualifies a building
		**	from being processed. Thus, CurBuildings may indicate a base, but count may
		**	not match.
		*/
		if (count > 0) {
			x /= count;
			y /= count;
			Center = Coord(x, y);
			BaseSpawnCell = Map.Nearby_Location(Center.As_Cell(), SPEED_FOOT, -1, MZONE_NORMAL, false, Point2D(1, 1));
		}

		/*
		**	If there were any buildings discovered as legal to consider as part of the base,
		**	then figure out the general average radius of the building disposition as it
		**	relates to the center of the base.
		*/
		if (count > 1) {
			int radius = 0;
			Coord const start = Starting_Coord_Or_Default();

			for (index = 0; index < Buildings.Count(); index++) {
				BuildingClass const * b = Buildings[index];

				if (counts(b)) {
					radius += Gamemd_Distance(start, b->Center_Coord());
				}
			}
			Radius = std::max(radius / count, 2 * CELL_LEPTON_W);

			/*
			**	Determine the relative strength of each base defense zone.
			*/
			for (index = 0; index < Buildings.Count(); index++) {
				BuildingClass const * b = Buildings[index];

				if (counts(b)) {
					ZoneType z = Which_Zone(b);

					if (z != ZONE_NONE) {
						ZoneInfo[z].ArmorDefense += b->Anti_Armor();
						ZoneInfo[z].AirDefense += b->Anti_Air();
						ZoneInfo[z].InfantryDefense += b->Anti_Infantry();
					}
				}
			}

		} else {
			Radius = 2 * CELL_LEPTON;
		}
	}

	/*
	**	A trigger action can fix the center of the base on a cell of its own.
	*/
	if (CenterOverride != CELL_NONE) {
		Center = Coord(CenterOverride);
		Radius = std::max(Radius, 2 * CELL_LEPTON);
	}
}


/// <summary>
/// Returns the cell gamemd's GetStartingCellOrDefault gives for this house's base.
/// </summary>
/// <returns>CenterOverride when a trigger action set it, otherwise BaseSpawnCell; CELL_NONE when neither is set.</returns>
/// <remarks>gamemd FUN_0050def0 returns +0x5494 unless it equals (0,0), then +0x5490.</remarks>
Cell HouseClass::Starting_Cell_Or_Default(void) const
{
	if (CenterOverride != CELL_NONE) {
		return(CenterOverride);
	}
	return(BaseSpawnCell);
}


/// <summary>
/// Returns the coordinates of Starting_Cell_Or_Default, or the origin when that cell is CELL_NONE.
/// </summary>
/// <remarks>gamemd FUN_0050df30 uses the origin default for an unset pick.</remarks>
Coord HouseClass::Starting_Coord_Or_Default(void) const
{
	Cell const cell = Starting_Cell_Or_Default();
	if (cell == CELL_NONE) {
		return(COORD_NONE);
	}
	return(Map[cell].Center_Coord());
}


/// <summary>
/// Moves the center of a computer player's base to the construction yard nearest to its start position, for a house with
/// more than one (AIBiasSpawnCell, Phobos). A yard 362 cells or further from the start is not considered.
/// </summary>
void HouseClass::Center_Base_Near_Start(void)
{
	if (Session.Type == GAME_NORMAL || ConYards.Count() <= 1 || SpawnWaypoint < 0) {
		return;
	}
	Cell const start = Scen->Get_Waypoint_Cell(SpawnWaypoint);
	Cell nearest = start;
	int shortest = 131072;
	for (int index = 0; index < ConYards.Count(); index++) {
		BuildingClass const * const yard = ConYards[index];
		if (yard == NULL || !yard->IsActive || yard->Strength <= 0 || yard->IsInLimbo) {
			continue;
		}
		Cell const cell = yard->PositionCoord.As_Cell();
		int const x = cell.X - start.X;
		int const y = cell.Y - start.Y;
		if (x * x + y * y < shortest) {
			shortest = x * x + y * y;
			nearest = cell;
		}
	}
	if (nearest != start && BaseSpawnCell != nearest) {
		AUTOTEST_LOG("base center of %s moves to %d,%d frame %d\n", Class->Name(), (int)nearest.X, (int)nearest.Y, Frame);
	}
	if (nearest != start) {
		BaseSpawnCell = nearest;
		Center = Coord(nearest, 0);
	}
}


/***********************************************************************************************
 * HouseClass::Expert_AI -- Handles expert AI processing.                                      *
 *                                                                                             *
 *    This routine is called when the computer should perform expert AI processing. This       *
 *    method of AI is categorized as an "Expert System" process.                               *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns the number of game frames to delay before calling this routine again.      *
 *                                                                                             *
 * WARNINGS:   This is relatively time consuming -- call periodically.                         *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/29/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
int HouseClass::Expert_AI(void)
{
	BuildingClass * b = NULL;
	bool stop = false;
	int time = TICKS_PER_SECOND * 10;

	if (Is_Improved_AI()) {
		Remember_Enemy_Force(true);
	}

	if (Rule->PhobosKeys.IsAIBiasSpawnCell) {
		Center_Base_Near_Start();
	}

	/*
	**	If there is no enemy assigned to this house, then assign one now. The
	**	first house that is not this one, not passive, not defeated and not an ally is picked.
	**	However, don't pick an enemy if the base has not been established yet.
	*/
	if (PickEnemyTimer == 0) {
		if (Enemy == HOUSE_NONE && Session.Type != GAME_NORMAL && !Class->IsMultiplayPassive) {
			if (Starting_Cell_Or_Default() != CELL_NONE) {
				HouseClass * enemy = NULL;

				// gamemd 0x4FD500 scores every candidate zero (0x4FD635-0x4FD651), so the first one is kept.
				for (HousesType house = HOUSE_FIRST; house < Houses.Count(); house++) {
					HouseClass * h = Houses[house];
					if (h != this && !h->Class->IsMultiplayPassive && !h->IsDefeated && !Is_Ally(h)) {
						enemy = h;
						break;
					}
				}

				/*
				**	Record the picked house as the first enemy to attack.
				*/
				if (enemy) {
					Add_Anger(1, enemy);
				}
			}
		}
	}

	/*
	**	If the current enemy no longer has a base or is defeated, then don't consider
	**	that house a threat anymore. Clear out the enemy record and then try
	**	to find a new enemy.
	*/
	if (Enemy != HOUSE_NONE) {
		HouseClass * h = Houses[Enemy];

		if (h->IsDefeated) {
			Clear_Anger(h);
			Enemy = HOUSE_NONE;
			Force_Enemy(NO_FORCED_ENEMY);
		}
	}

	if (Runs_Advanced_AI() && ForcedEnemy == NO_FORCED_ENEMY) {
		HouseClass const * const main_enemy = AdvancedAI->Main_Enemy(Enemy != HOUSE_NONE ? Houses[Enemy] : NULL);
		Enemy = main_enemy != NULL ? static_cast<HousesType>(main_enemy->HeapID) : HOUSE_NONE;
	}

	if (Rule->PhobosKeys.AISuperWeaponDelay == INT_MIN && (Session.Type != GAME_NORMAL || IQ >= Rule->IQSuperWeapons)) {
		AI_Super_Weapons();
	}

	/*
	**	House state transition check occurs here. Transitions that occur here are ones
	**	that relate to general base condition rather than specific combat events.
	**	Typically, this is limited to transitions between normal buildup mode and
	**	broke mode.
	*/
	if (State == STATE_ENDGAME) {
		PhobosGeneralKeys const & keys = Rule->PhobosGeneral;
		if (keys.IsAIFireSale) {
			if (keys.AIFireSaleDelay > 0 && FireSaleFrame < 0) {
				FireSaleFrame = Frame + keys.AIFireSaleDelay;
			}
			if (keys.AIFireSaleDelay <= 0 || Frame >= FireSaleFrame) {
				Fire_Sale();
			}
		}
		if (keys.IsAIAllToHunt) {
			All_To_Hunt();
		}
	} else {
		if (State == STATE_BUILDUP) {
			if (Available_Money() < 25) {
				State = STATE_BROKE;
			}
		}
		if (State == STATE_BROKE) {
			if (Available_Money() >= 25) {
				State = STATE_BUILDUP;
			}
		}
		if (State == STATE_ATTACKED && LATime + TICKS_PER_MINUTE < Frame) {
			State = STATE_BUILDUP;
		}
		if (State != STATE_ATTACKED && LATime + TICKS_PER_MINUTE > Frame) {
			State = STATE_ATTACKED;
		}
	}

	// gamemd gates the emergency strategies on the game mode alone (0x4FD848), so a skirmish map that follows a base
	// plan (UseMPAIBaseNodes) still runs them.
	if (Session.Type != GAME_NORMAL) {
		/*
		**	Records the urgency of all actions possible.
		*/
		UrgencyType urgency[STRATEGY_COUNT];
		StrategyType strat;
		for (strat = STRATEGY_FIRST; strat < STRATEGY_COUNT; strat++) {
			urgency[strat] = URGENCY_NONE;

			switch (strat) {
				case STRATEGY_FIRE_SALE:
					urgency[strat] = Check_Fire_Sale();
					break;

				case STRATEGY_RAISE_MONEY:
					urgency[strat] = Check_Raise_Money();
					break;

				default:
					urgency[strat] = URGENCY_NONE;
					break;
			}
		}

		/*
		**	Performs the action required for each of the strategies that share
		**	the most urgent category. Stop processing if any strategy at the
		**	highest urgency performed any action. This is because higher urgency
		**	actions tend to greatly affect the lower urgency actions.
		*/
		for (UrgencyType u = URGENCY_CRITICAL; u >= URGENCY_LOW; u--) {
			//bool acted = false;

			for (strat = STRATEGY_FIRST; strat < STRATEGY_COUNT; strat++) {
				if (urgency[strat] == u) {
					switch (strat) {
						case STRATEGY_FIRE_SALE:
							//acted |= AI_Fire_Sale(u);
							AI_Fire_Sale(u);
							break;

						case STRATEGY_RAISE_MONEY:
							//acted |= AI_Raise_Money(u);
							AI_Raise_Money(u);
							break;

						default:
							break;
					}
				}
			}
		}
	}

	return(TICKS_PER_SECOND*7 + Random_Pick(1, TICKS_PER_SECOND/2));
}


/// <summary>
/// Determines how urgently this house should sell off its base.
/// This routine is part of the computer's emergency handling. A house with no building
/// that can produce is finished, whether it owns other buildings or none, and there is no
/// reason to leave the base standing (gamemd 0x4FD88A-0x4FD8B2). A computer partner in a
/// co-op map is never finished this way.
/// </summary>
/// <returns>Returns with the urgency of selling the base off.</returns>
UrgencyType HouseClass::Check_Fire_Sale(void)
{
	/*
	**	If there are no more factories at all, then sell everything off because the game
	**	is basically over at this point.
	*/
	if (State != STATE_ATTACKED) {
		for (int i = 0; i < Buildings.Count(); i++) {
			BuildingClass * bptr = Buildings[i];
			if (bptr != NULL && bptr->IsActive && !bptr->IsInLimbo && this == bptr->House && bptr->Class->ToBuild != RTTI_NONE) {
				return(URGENCY_NONE);
			}
		}
		return(Is_Coop_Partner() ? URGENCY_NONE : URGENCY_CRITICAL);
	}
	return(URGENCY_NONE);
}


/*
**	Checks to see if money is critically low and something must be done
**	to immediately raise cash.
*/

/// <summary>
/// Determines how urgently this house must raise cash.
/// This routine is part of the computer's emergency handling. It weighs how close the house
/// already is to restoring its income -- a refinery or a harvester already on order and
/// affordable counts as the problem being dealt with. Human controlled houses are left to
/// fend for themselves.
/// </summary>
/// <returns>Returns with the urgency of this house's money troubles.</returns>
UrgencyType HouseClass::Check_Raise_Money(void)
{
	/*
	 * Humans look after their own finances.
	 */
	if (Is_Human_Player()) {
		return(URGENCY_NONE);
	}

	// Without ore, another harvester would not bring any.
	if (Leads_Own_Army() && AdvancedAI->Is_Ore_Gone()) {
		return(URGENCY_NONE);
	}

	/*
	 * A house that can make money has its income in hand (gamemd FUN_004f6540).
	 */
	if (Can_Make_Money()) {
		return(URGENCY_NONE);
	}

	if (!Owns_Any(ABQuantity, Rule->BuildRefinery)) {

		/*
		 * Without a refinery the wanted structure is the first refinery this house may build, or
		 * the first war factory when none is buildable. With neither, cash is short.
		 */
		BuildingTypeClass const * target = Get_First_Acted(Rule->BuildRefinery);
		if (target == NULL) {
			target = Get_First_Acted(Rule->BuildWeapons);
		}
		if (target == NULL) {
			return(URGENCY_LOW);
		}

		if (BuildStructure != target->HeapID) {
			if (Available_Money() < target->Cost_Of(this)) {
				return(URGENCY_LOW);
			}
			return(URGENCY_NONE);
		}

		/*
		 * The wanted structure is in production, so the balance still owed decides.
		 */
		for (int j = 0; j < Factories.Count(); j++) {
			FactoryClass * fptr = Factories[j];
			if (fptr->House == this && fptr->Get_Object() != NULL) {
				BuildingClass * building = (BuildingClass *)fptr->Get_Object();
				if (building->RTTI == RTTI_BUILDING && building->Class == target) {
					if (Available_Money() < fptr->Balance) {
						return(URGENCY_LOW);
					}
					return(URGENCY_NONE);
				}
			}
		}
		return(URGENCY_LOW);
	}

	/*
	 * A refinery already going up stops the sale. gamemd looks only at the first Buildings.Count
	 * entries of the global building list and ignores their owners, and this copies that.
	 */
	int refineries = Rule->BuildRefinery.Count() > 1 ? 2 : Rule->BuildRefinery.Count();
	for (int i = 0; i < CurBuildings && i < Buildings.Count(); i++) {
		BuildingClass * bptr = Buildings[i];
		if (bptr->CurrentMission == MISSION_CONSTRUCTION) {
			for (int k = 0; k < refineries; k++) {
				if (bptr->Class == Rule->BuildRefinery[k]) {
					return(URGENCY_NONE);
				}
			}
		}
	}

	/*
	 * The harvester is the first listed one that the house's country bit allows (gamemd checks
	 * only that bit). A house with a refinery is short of a harvester when it cannot afford one,
	 * or when the one in production is not paid for.
	 */
	UnitTypeClass const * harvester = Country_Harvester();
	if (harvester == NULL) {
		return(URGENCY_LOW);
	}

	if (BuildUnit != harvester->HeapID) {
		if (Available_Money() < harvester->Cost_Of(this)) {
			return(URGENCY_LOW);
		}
		return(URGENCY_NONE);
	}

	for (int j = 0; j < Factories.Count(); j++) {
		FactoryClass * fptr = Factories[j];
		if (fptr->House == this && fptr->Get_Object() != NULL) {
			UnitClass * unit = (UnitClass *)fptr->Get_Object();
			if (unit->RTTI == RTTI_UNIT && Is_Harvester_Unit(unit->Class)) {
				if (Available_Money() < fptr->Balance) {
					return(URGENCY_LOW);
				}
				return(URGENCY_NONE);
			}
		}
	}
	return(URGENCY_LOW);
}


/// <summary>
/// Sells off the base and sends everything on a suicide run.
/// This is the last resort of the computer's emergency handling, and is acted upon only when
/// the situation has been judged critical.
/// </summary>
/// <param name="urgency">The urgency that the fire sale check reported.</param>
/// <returns>bool; Was the fire sale ordered?</returns>
bool HouseClass::AI_Fire_Sale(UrgencyType urgency)
{
	if (urgency == URGENCY_CRITICAL) {
		Fire_Sale();
		All_To_Hunt();
		return(true);
	}
	return(false);
}


/***********************************************************************************************
 * HouseClass::AI_Raise_Money -- Raise emergency cash by selling buildings.                    *
 *                                                                                             *
 *    This routine handles the situation where the computer desperately needs cash but cannot  *
 *    wait for normal harvesting to raise it. Buildings must be sold.                          *
 *                                                                                             *
 * INPUT:   urgency  -- The urgency level that cash must be raised. The greater the urgency,   *
 *                      the more important the buildings that can be sold become.              *
 *                                                                                             *
 * OUTPUT:  bool; Was a building sold to raise cash?                                           *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   11/02/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
bool HouseClass::AI_Raise_Money(UrgencyType urgency)
{
	int i;
	int j;

	int refund = 0;
	int needed = 0;

	/*
	 * The item to buy once the sale ends follows gamemd's FUN_004fdd10. A harvester is wanted
	 * when the house owns a refinery and a war factory, or when no refinery can be built and it
	 * owns a war factory. Otherwise a refinery is wanted when one can be built, and a war factory
	 * when none can. With no harvester for the country, a refinery is wanted when one can be
	 * built, and nothing is sold while a war factory is owned.
	 */
	BuildingTypeClass const * refinery = Get_First_Acted(Rule->BuildRefinery);
	BuildingTypeClass const * factory = Get_First_Acted(Rule->BuildWeapons);
	UnitTypeClass const * harvester = Country_Harvester();
	bool has_refinery = Owns_Any(ABQuantity, Rule->BuildRefinery);
	bool has_factory = Owns_Any(ABQuantity, Rule->BuildWeapons);

	UnitTypeClass const * unit = NULL;
	BuildingTypeClass const * structure = NULL;
	if (harvester != NULL) {
		if (has_refinery && has_factory) {
			unit = harvester;
		} else if (refinery != NULL) {
			structure = refinery;
		} else if (has_factory) {
			unit = harvester;
		} else {
			structure = factory;
		}
	} else if (refinery != NULL) {
		structure = refinery;
	} else if (has_factory) {
		return(false);
	} else {
		structure = factory;
	}
	if (unit == NULL && structure == NULL) {
		return(false);
	}
	needed = unit != NULL ? unit->Cost_Of(this) : structure->Cost_Of(this);

	/*
	 * Sell the base off from the back of the build list forward, stopping as soon as enough
	 * has been raised to pay for the replacement.
	 */
	i = Base.Nodes.Count() - 1;
	for (; i >= 0; i--) {

		BuildingClass * bptr = Base.Get_Building(i);
		if (bptr != NULL && bptr->Can_Demolish()) {
			char level = bptr->UpgradeLevel;
			if (level != 0) {
				int cost = bptr->Upgrades[level - 1]->Cost_Of(this);
				Credits += cost;
				bptr->Remove_Upgrade();
				RecalcPower = true;
				RecalcRadar = true;
				Adjust_House_Power(this);
			} else {
				bptr->Sell_Back(1);
				if (bptr->Class->IsGate) {
					Base.Nodes.Delete_Index(i);
				}
				refund += bptr->Refund_Amount();
			}
		} else if (Base.Is_Built(i)) {
			// A structure that cannot be sold loses its node without a sale, as gamemd 0x4fdd10 does.
			Sell_Wall(Base.Nodes[i].CellID, false);
			Base.Nodes.Delete_Index(i);
		}

		if (refund + Credits > needed) {

			/*
			 * Enough money is in hand, so stop everything that is still on order and put
			 * the proceeds towards the replacement instead.
			 */
			for (j = Factories.Count() - 1; j >= 0; j--) {
				FactoryClass * fptr = Factories[j];
				if (fptr->House == this) {
					Factories[j]->Suspend();
					Factories[j]->Abandon();
					delete Factories[j];
				}
			}
			BuildUnit = UNIT_NONE;
			BuildInfantry = INFANTRY_NONE;
			BuildAircraft = AIRCRAFT_NONE;
			BuildStructure = STRUCT_NONE;
			if (unit != NULL) {
				BuildUnit = unit->HeapID;
				ProductionMode = UNITS;
			} else {
				int next = Base.Next_Buildable_Index();
				if (next != 0) {
					Base.Nodes.Insert_After(next - 1, BaseNodeClass(structure->HeapID, Cell(0, 0)));
					ProductionMode = BUILDINGS;
					AI_Building();
				} else {
					goto GO_HUNT;
				}
			}
			break;
		}
	}

	if (i <= 0) {
		GO_HUNT:
		if (!Is_Coop_Partner()) {
			All_To_Hunt();
		}
	}
	return(false);
}


/// Tells whether the computer may place the structure of a base node that is not standing.
/// A node that has never held a structure is always placed. Otherwise the check follows gamemd's
/// placement test at 0x0050CAD0: a resource structure waits for the slave miner count, an armed
/// structure and a power plant are placed at once, a wall needs one of the house's structures
/// beside it, and any other structure waits until AIRestrictReplaceTime frames after the house
/// last took damage. The campaign never waits.
bool HouseClass::Can_Replace_Node(int index) const
{
	// With AIForbidConYard (Phobos) a yard that was lost or refused is not tried again.
	if (Rule->PhobosKeys.IsAIForbidConYard && Base.Nodes[index].Placed && Base.Nodes[index].Type >= STRUCT_FIRST && BuildingTypes[Base.Nodes[index].Type]->IsConstructionYard) {
		return(false);
	}

	if (Session.Type == GAME_NORMAL) {
		return(true);
	}

	BaseNodeClass const & node = Base.Nodes[index];
	// A node that has lost its cell (cell 0,0) is held back like any other once it has held a structure.
	if (node.Type < STRUCT_FIRST || !node.Placed) {
		return(true);
	}

	BuildingTypeClass const * btype = BuildingTypes[node.Type];
	if (btype->IsResourceGatherer && btype->IsResourceDestination) {
		return(Count_Resource_Gatherers() < EconomyRules::Difficulty_Entry(Rule->AISlaveMinerNumber, Difficulty));
	}
	if (btype->Get_Weapon(0)->Weapon != NULL) {
		return(true);
	}
	if (btype->IsWall) {
		for (FacingType face = FACING_FIRST; face < FACING_COUNT; face++) {
			BuildingClass const * neighbour = Map[node.CellID].Adjacent_Cell(face).Cell_Building();
			if (neighbour != NULL && neighbour->House == this) {
				return(true);
			}
		}
		return(false);
	}
	if (btype->Power > 0) {
		return(true);
	}

	// Raids that never pause would keep a computer player without tanks or income, so the Improved one rebuilds its last war factory and refinery under fire.
	if (Is_Improved_AI() && !Is_Advanced_AI()) {
		bool const last_factory = btype->ToBuild == RTTI_UNITTYPE && !btype->IsNaval && Factory_Count(RTTI_UNITTYPE) == 0;
		if (last_factory || (btype->IsRefinery && BQuantity.Value(node.Type) <= 0)) {
			return(true);
		}
	}

	return(LATime + Rule->AIRestrictReplaceTime <= Frame);
}


/// Tells whether a campaign house goes on with its plan without this node, whose structure found no place
/// AIPlacementSearchFailures times. gamemd (0x443C60) tries such a node for ever and builds nothing after it. Outside the
/// campaign the node leaves the plan instead (BuildingClass::Drop_Unplaceable_Node).
bool HouseClass::Is_Passed_Over(BaseNodeClass const & node) const
{
	return(Session.Type == GAME_NORMAL && Rule->AIPlacementSearchFailures > 0 && node.SearchFailures >= Rule->AIPlacementSearchFailures);
}


/// Tells whether the plan holds a node of this type that the house passes over.
bool HouseClass::Has_Passed_Over(StructType type) const
{
	for (int i = 0; i < Base.Nodes.Count(); i++) {
		if (Base.Nodes[i].Type == type && Is_Passed_Over(Base.Nodes[i]) && !Base.Is_Built(i)) {
			return(true);
		}
	}
	return(false);
}


/// Tells whether the house builds this node before the best one found so far, which stands earlier in its plan.
bool HouseClass::Is_Better_Node(BaseNodeClass const & node, BaseNodeClass const * best) const
{
	return(best == NULL || Is_Passed_Over(*best) && node.SearchFailures < best->SearchFailures);
}


/// Returns the node that a finished structure of this type is meant for, or NULL when the plan has no open node for it.
BaseNodeClass * HouseClass::Node_For_Structure(StructType type)
{
	BaseNodeClass * found = NULL;
	for (int i = 0; i < Base.Nodes.Count(); i++) {
		if (Base.Nodes[i].Type == type && !Base.Is_Built(i) && Is_Better_Node(Base.Nodes[i], found)) {
			found = &Base.Nodes[i];
		}
	}
	return(found);
}


/// Counts a campaign node whose structure found no place. gamemd leaves the center of the base unset when a campaign yard
/// deploys, and its search then names the same cell every time. The second failure of a node, by when that cell has been
/// tried too, makes the yard the center, as the trigger action Base Building does, and the next try searches the whole base.
void HouseClass::Count_Failed_Node(BaseNodeClass & node)
{
	if (Session.Type != GAME_NORMAL || Rule->AIPlacementSearchFailures <= 0) {
		return;
	}
	node.SearchFailures++;
	if (node.SearchFailures > 1 && Base.PlacementCenter == Cell(0, 0) && ConYards.Count() > 0) {
		Base.PlacementCenter = ConYards[0]->PositionCoord.As_Cell();
	}
	if (TraceBuilding && node.SearchFailures == Rule->AIPlacementSearchFailures) {
		DebugString("BUILDTRACE frame %d house %s passes over %s node %d after %d failures\n", Frame, Class->Name(),
			BuildingTypes[node.Type]->Name(), Base.Nodes.ID(&node), node.SearchFailures);
	}
}


/// Returns the first base node whose structure is not standing and may be placed now, or NULL.
/// A node whose structure stands is marked as having held one, so that a later loss is held back.
/// A node the house passes over comes after every other node, the one with the fewest failures first.
BaseNodeClass * HouseClass::Next_Buildable_Node(void)
{
	BaseNodeClass * found = NULL;
	for (int i = 0; i < Base.Nodes.Count(); i++) {
		if (Base.Is_Built(i)) {
			Base.Nodes[i].Placed = true;
		} else if (Can_Replace_Node(i) && Is_Better_Node(Base.Nodes[i], found)) {
			found = &Base.Nodes[i];
		}
	}

	// Outside the campaign the house forgets where a lost structure stood and looks for a place anew, as gamemd (0x42EB50) does.
	if (found != NULL && found->Placed && Session.Type != GAME_NORMAL) {
		found->CellID = Cell(0, 0);
	}
	return(found);
}


/// <summary>
/// Picks the power structure the computer builds next: a turbine for a plant that has room for one, by chance, else the side's
/// advanced plant when its prerequisites stand, else the regular one. The country's AI.PowerPlants come first.
/// </summary>
/// <returns>Returns with the structure type, or NULL when the house has none to build.</returns>
BuildingTypeClass const * HouseClass::AI_Power_Structure(void)
{
	SideClass const * side = Acted_Side();
	BuildingTypeClass const * regular = side != NULL ? side->RegularPowerPlant : NULL;
	BuildingTypeClass const * advanced = side != NULL ? side->AdvancedPowerPlant : NULL;
	BuildingTypeClass const * turbine = side != NULL ? side->PowerTurbine : NULL;
	BuildingTypeClass const * choice = NULL;

	// The country's AI.PowerPlants (Ares) replace the side's pair: the first is the regular plant and the computer
	// builds the last one it has the prerequisites for. An upgrade in the list counts only while a structure it fits
	// has room for it, so that a plant with no host is not started and abandoned over and over.
	TypeList<BuildingTypeClass const *> const * listed = NULL;
	if (ActLike >= HOUSE_FIRST && ActLike < HouseTypes.Count() && HouseTypes[ActLike]->AIPowerPlants.Count() > 0) {
		listed = &HouseTypes[ActLike]->AIPowerPlants;
		regular = (*listed)[0];
		advanced = NULL;
	}

	if (turbine != NULL && regular != NULL) {
		bool can_build_turbine = false;
		for (int i = 0; i < Buildings.Count(); i++) {
			BuildingClass * owned_b = Buildings[i];
			if (owned_b->House == this && owned_b->Class == regular && owned_b->UpgradeLevel < owned_b->Class->Upgrades) {
				can_build_turbine = true;
				break;
			}
		}

		if (can_build_turbine && (Random_Pick(0, INT_MAX-1) / (double)(INT_MAX-1)) < Rule->AIUseTurbineUpgradeChance) {
			choice = turbine;
		}
	}

	DynamicVectorClass<BuildingTypeClass const *> owned_buildings;
	if (choice == NULL) {
		for (int i = 0; i < Buildings.Count(); i++) {
			if (Buildings[i]->House == this) {
				owned_buildings.Add(Buildings[i]->Class);
			}
		}
	}

	if (choice == NULL && advanced != NULL && AI_Has_Prerequisites(advanced, owned_buildings, owned_buildings.Count())) {
		choice = advanced;
	}

	if (choice == NULL && listed != NULL) {
		for (int i = 0; i < listed->Count(); i++) {
			BuildingTypeClass const * plant = (*listed)[i];
			bool const placeable = plant != NULL && (plant->PowersUpBuilding.empty() || Where_To_Place_Upgrade(plant) != CELL_NONE);
			if (placeable && AI_Has_Prerequisites(plant, owned_buildings, owned_buildings.Count())) {
				choice = plant;
			}
		}
	}

	if (choice == NULL) {
		choice = regular != NULL ? regular : Get_First_Acted(Rule->BuildPower);
	}
	return(choice);
}


/***********************************************************************************************
 * HouseClass::AI_Building -- Determines what building to build.                               *
 *                                                                                             *
 *    This routine handles the general case of determining what building to build next.        *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns with the number of game frames to delay before calling this routine again. *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/29/1995 JLB : Created.                                                                 *
 *   11/03/1996 JLB : Tries to match aircraft of enemy                                         *
 *=============================================================================================*/
int HouseClass::AI_Building(void)
{
	if (Debug_Ai_Stopped(this, false)) return(TICKS_PER_SECOND);

	enum {
		WALL = -3,
		STOP = -2,
		DEFENSE = -1
	};

	if (BuildStructure != STRUCT_NONE) return(TICKS_PER_SECOND);

	if (ConYards.Count() == 0) return(TICKS_PER_SECOND);

	AI_Plan_Anti_Air();
	if (Runs_Advanced_AI()) {
		AdvancedAI->Plan_Structure();
	}
	BaseNodeClass * node = Next_Buildable_Node();

	if (node == NULL) return(TICKS_PER_SECOND);

	if (!IsNavalPlaceable && node->Type >= STRUCT_FIRST && BuildingTypes[node->Type]->IsNaval) {
		Base.Nodes.Delete_Index(Base.Nodes.ID(node));
		node = Next_Buildable_Node();
		if (node == NULL) return(TICKS_PER_SECOND);
	}

	/*
	 * Build some walls.
	 */
	if (node->Type == WALL) {
		Base.Nodes.Delete_Index(Base.Nodes.ID(node));
		AI_Build_Wall();
		return(1);
	}

	/*
	**	Always build up some base defense.
	*/
	bool tower_node = node->Type >= STRUCT_FIRST && Is_Acted_Tower(BuildingTypes[node->Type]) && node->CellID == Cell(0, 0);
	if (node->Type == DEFENSE || tower_node) {

		int nodeid = Base.Nodes.ID(node);

		/*
		**	A defense turn may become a wall ring instead, when the roll picks walls.
		*/
		int const roll = Random_Pick(0, 99);
		if (roll < EconomyRules::Difficulty_Entry(Rule->AIPickWallDefensePercent, Difficulty)) {
			int const count = Base.Nodes.Count();
			if (AI_Build_Protective_Walls(nodeid)) {
				Base.Nodes.Delete_Index(nodeid + Base.Nodes.Count() - count);
				return(1);
			}
		}

		DynamicVectorClass<Cell> * cells = NULL;
		if (Base.OuterCells.Count() > 0) {
			cells = &Base.OuterCells;
		}

		if (!AI_Build_Defense(nodeid, cells)) {
			// Its planner would ask for the same defense again, and for nothing after it.
			if (!tower_node && Is_Advanced_AI() && AdvancedAI != nullptr) {
				AdvancedAI->Note_No_Defense();
			}

			/*
			 * A wall tower node is deleted twice, so the node that follows it goes
			 * with it.
			 */
			if (tower_node) {
				Base.Nodes.Delete_Index(nodeid);
			}

			/*
			 * Remove the node from the list.
			 */
			Base.Nodes.Delete_Index(nodeid);
			return(1);
		}

		node = Next_Buildable_Node();
	}

	if (node == NULL || node->Type == STOP) return(TICKS_PER_SECOND);

	/*
	**	A wall or base defense placeholder that follows a settled defense is handled on the next call.
	*/
	if (node->Type < STRUCT_FIRST) return(1);

	BuildingTypeClass * b = BuildingTypes[node->Type];

	// A ring of walls stays open where it would shut a way through the base or lock in what stands behind it.
	if (Is_Improved_AI() && !Is_Advanced_AI() && b->IsWall && node->CellID != Cell(0, 0)) {
		AdvancedAISites::Survey(*this);
		if (AdvancedAISites::Is_In_The_Way(*b, node->CellID)) {
			Base.Nodes.Delete_Index(Base.Nodes.ID(node));
			return(1);
		}
	}

	/*
	**	Try to build a power plant if there is insufficient power. A house in a power blackout, or
	**	one with a power plant being drained, inserts no plant. gamemd does so in every game mode (0x4FE3E0).
	*/
	if (b->Drain + Drain > Power - PowerSurplus && !Rule->BuildConst.Is_In_List(b) && b->Drain > 0 && !Is_Power_Blackout() && !Is_Being_Drained()) {

		BuildingTypeClass const * choice = AI_Power_Structure();

		/*
		 * Build our chosen power structure before building whatever else we're trying to build. While one that found
		 * no place is passed over, another would find none either, and the plan goes on without the power.
		 */
		if (choice != NULL && !Has_Passed_Over(choice->HeapID)) {
			int id = Base.Nodes.ID(node);
			Base.Nodes.Insert_After(id - 1, BaseNodeClass(choice->HeapID, Cell(0, 0)));
			return(1);
		}
	}

	/*
	 * If this is a building upgrade, check that it can actually be placed where it is
	 * scheduled to go.
	 */
	if (b->PowersUpToLevel <= 0 && b->PowersUpToLevel == -1 && node->CellID != CELL_NONE && !b->PowersUpBuilding.empty()) {

		BuildingClass * existing_building = Map[node->CellID].Cell_Building();
		BuildingTypeClass * powerup = Find_Type<BuildingTypeClass>(BuildingTypes, b->PowersUpBuilding);

		if (existing_building == NULL) {
			node->CellID = Cell(0, 0);
		} else if (existing_building->Class != powerup && !b->Is_Upgrade_For(*existing_building->Class)) {
			node->CellID = Cell(0, 0);
		} else if (existing_building->Class->PowersUpToLevel == -1 && existing_building->UpgradeLevel >= existing_building->Class->Upgrades || existing_building->Class->PowersUpToLevel > 0 && existing_building->UpgradeLevel > 0) {
			node->CellID = Cell(0, 0);
		}
	}

	BuildStructure = node->Type;
	if (TraceBuilding) {
		DebugString("BUILDTRACE frame %d house %s starts %s node %d of %d cell %d,%d\n", Frame, Class->Name(), b->Name(), Base.Nodes.ID(node), Base.Nodes.Count(), node->CellID.X, node->CellID.Y);
	}

	return(TICKS_PER_SECOND);
}


// Takes every object of the list that a team of the house could recruit off the count still wanted of its type.
// The walk ends when no type is wanted any more, which is at once for a house whose teams are full.
template <class T>
static void Deduct_Recruitable(DynamicVectorClass<T *> const & objects, HouseClass const * house, std::vector<int> & counter)
{
	int wanted = std::accumulate(counter.begin(), counter.end(), 0);
	for (int index = 0; index < objects.Count() && wanted > 0; index++) {
		T const * obj = objects[index];
		if (obj != NULL && obj->Is_Recruitable(house)
			&& static_cast<unsigned>(obj->Class->HeapID) < counter.size()
			&& counter[obj->Class->HeapID] > 0) {
			counter[obj->Class->HeapID]--;
			wanted--;
		}
	}
}


/// <summary>
/// Whether the type is a ship and this house has a war factory but no naval yard to build it in. The war factory takes
/// only the house's one choice of vehicle, so such a choice would stop it.
/// </summary>
bool HouseClass::Lacks_Shipyard_For(UnitTypeClass const & type) const
{
	return(type.IsNaval && NavalFactories == 0 && UnitFactories > 0);
}


/***********************************************************************************************
 * HouseClass::AI_Unit -- Determines what unit to build next.                                  *
 *                                                                                             *
 *    This routine handles the general case of determining what units to build next.           *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns with the number of games frames to delay before calling this routine again.*
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/29/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
int HouseClass::AI_Unit(void)
{
	if (Debug_Ai_Stopped(this, false)) return(TICKS_PER_SECOND);

	// A ship chosen before the naval yard was lost is dropped, as it would keep the war factory idle.
	if (BuildUnit != UNIT_NONE && Lacks_Shipyard_For(*UnitTypes[BuildUnit])) {
		BuildUnit = UNIT_NONE;
	}
	if (BuildUnit != UNIT_NONE) return(TICKS_PER_SECOND);

	if (Runs_Advanced_AI()) {
		if (UnitTypeClass const * base_unit = AdvancedAI->Base_Unit_To_Build()) {
			BuildUnit = base_unit->HeapID;
			return(TICKS_PER_SECOND);
		}
	}

	int ref = Count_Owned(ABQuantity, Rule->BuildRefinery);

	// A computer house keeps HarvestersPerRefinery gatherers for each refinery it owns, or
	// AISlaveMinerNumber when no refinery type is buildable (HouseClass::AI_VehicleConstructionUpdate, 0x4FEA60).
	// The advanced computer player keeps the count of the Hard one at every difficulty.
	int const level = Is_Advanced_AI() ? 0 : Difficulty;
	int const by_rules = EconomyRules::Difficulty_Entry(Rule->HarvestersPerRefinery, level);
	int const target = EconomyRules::Harvester_Target(Is_Advanced_AI() ? AdvancedAIRules::Harvesters_Per_Refinery(by_rules, Available_Money()) : by_rules, ref,
		Get_First_Acted(Rule->BuildRefinery) != NULL, EconomyRules::Difficulty_Entry(Rule->AISlaveMinerNumber, level));
	int const gatherers = Count_Resource_Gatherers();
	int const worth_it = Runs_Advanced_AI() ? AdvancedAI->Harvesters_Worth_It() : target;

	/*
	**	A computer controlled house will try to build a replacement
	**	harvester if possible.
	*/
	UnitTypeClass const * harvester = Get_First_Acted(Rule->HarvesterUnit);
	if (harvester != NULL) {
		if (IQ >= Rule->IQHarvester && !IsTiberiumShort && !Is_Human_Player() && gatherers < std::min(target, worth_it)) {
			if ((unsigned int)harvester->Level <= (unsigned int)Control.TechLevel) {
				BuildUnit = harvester->HeapID;
				return(TICKS_PER_SECOND);
			}
		}
	} else if (Is_Human_Player() == false) {

		/*
		**	A country that may own no harvester, Yuri's, mines with the slave miner that its
		**	refinery packs up into, and keeps AISlaveMinerNumber of them at work.
		*/
		BuildingTypeClass const * refinery = Get_First_Acted(Rule->BuildRefinery);
		if (refinery != NULL && refinery->UndeploysInto != NULL && Count_Resource_Gatherers() < EconomyRules::Difficulty_Entry(Rule->AISlaveMinerNumber, Difficulty)) {
			BuildUnit = refinery->UndeploysInto->HeapID;
			return(TICKS_PER_SECOND);
		}
	}

	if (Leads_Own_Army()) {
		TechnoTypeClass const * type = AdvancedAI->Choose_Production(RecruiterClass::VEHICLES);
		BuildUnit = type != NULL ? static_cast<UnitTypeClass const *>(type)->HeapID : UNIT_NONE;
		return(TICKS_PER_SECOND);
	}

	std::vector<int> counter(UnitTypes.Count(), 0);
	std::vector<int> value(UnitTypes.Count(), 0x7FFFFFFF);

	/*
	**	Build a list of the maximum of each type we wish to produce. This will be
	**	twice the number required to fill all teams.
	*/
	for (int i = 0; i < Teams.Count(); i++) {
		TeamClass * tptr = Teams[i];
		if (tptr != NULL) {

			int val = tptr->CreationFrame;

			if (((tptr->Class->IsReinforcable && !tptr->IsFullStrength) || (!tptr->IsForcedActive && !tptr->IsHasBeen)) && tptr->House == this) {
				TEAM_MEMBER_LIST _members;
				tptr->Team_Members(_members);

				for (int subindex = 0; subindex < _members.Count(); subindex++) {

					UnitTypeClass const * memtype = (UnitTypeClass const *)_members[subindex];

					if (memtype->RTTI == RTTI_UNITTYPE
						&& static_cast<unsigned>(memtype->HeapID) < counter.size()) {
						counter[memtype->HeapID]++;
						if (val < value[memtype->HeapID]) {
							value[memtype->HeapID] = val;
						}
					}
				}
			}
		}
	}

	/*
	**	Reduce the theoretical maximum by the actual number of objects currently
	**	in play.
	*/
	Deduct_Recruitable(Units, this, counter);

	/*
	**	Pick to build the most needed object but don't consider those object that
	**	can't be built because of scenario restrictions or insufficient cash.
	*/
	int bestval = -1;
	UnitType lasttype = UNIT_NONE;
	int lastval = 0x7FFFFFFF;
	std::vector<UnitType> bestlist;
	bestlist.reserve(UnitTypes.Count());
	for (UnitType type = UnitType(0); type < UnitTypes.Count(); type++) {
		if (counter[type] > 0 && !Lacks_Shipyard_For(*UnitTypes[type]) && Can_Build(UnitTypes[type], false, false) && UnitTypes[type]->Cost_Of(this) <= Available_Money()) {
			if (bestval == -1 || bestval < counter[type]) {
				bestval = counter[type];
				bestlist.clear();
			}
			bestlist.push_back(type);

			if (lasttype == UNIT_NONE || value[type] < lastval) {
				lasttype = type;
				lastval = value[type];
			}
		}
	}

	if (Random_Double(0, 0x7FFFFFFE) < Rule->FillEarliestTeamProbability[Difficulty] / 100.0) {
		BuildUnit = lasttype;
	} else {
		/*
		**	The object type to build is now known. Fetch a pointer to the techno type class.
		*/
		if (!bestlist.empty()) {
			BuildUnit = bestlist[Random_Pick(0, static_cast<int>(bestlist.size()) - 1)];
		}
	}

	return(TICKS_PER_SECOND);
}


/***********************************************************************************************
 * HouseClass::AI_Infantry -- Determines the infantry unit to build.                           *
 *                                                                                             *
 *    This routine handles the general case of determining what infantry unit to build         *
 *    next.                                                                                    *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns with the number of game frames to delay before being called again.         *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/29/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
int HouseClass::AI_Infantry(void)
{
	if (Debug_Ai_Stopped(this, false)) return(TICKS_PER_SECOND);

	if (BuildInfantry != INFANTRY_NONE) return(TICKS_PER_SECOND);

	if (Leads_Own_Army()) {
		TechnoTypeClass const * type = AdvancedAI->Choose_Production(RecruiterClass::SOLDIERS);
		BuildInfantry = type != NULL ? static_cast<InfantryTypeClass const *>(type)->HeapID : INFANTRY_NONE;
		return(TICKS_PER_SECOND);
	}

	std::vector<int> counter(InfantryTypes.Count(), 0);
	std::vector<int> value(InfantryTypes.Count(), 0x7FFFFFFF);

	/*
	**	Build a list of the maximum of each type we wish to produce. This will be
	**	twice the number required to fill all teams.
	*/
	for (int i = 0; i < Teams.Count(); i++) {
		TeamClass * tptr = Teams[i];
		if (tptr != NULL) {

			int val = tptr->CreationFrame;

			if (((tptr->Class->IsReinforcable && !tptr->IsFullStrength) || (!tptr->IsForcedActive && !tptr->IsHasBeen)) && tptr->House == this) {
				TEAM_MEMBER_LIST _members;
				tptr->Team_Members(_members);

				for (int subindex = 0; subindex < _members.Count(); subindex++) {

					InfantryTypeClass const * memtype = (InfantryTypeClass const *)_members[subindex];

					if (memtype->RTTI == RTTI_INFANTRYTYPE
						&& static_cast<unsigned>(memtype->HeapID) < counter.size()) {
						counter[memtype->HeapID]++;
						if (val < value[memtype->HeapID]) {
							value[memtype->HeapID] = val;
						}
					}
				}
			}
		}
	}

	/*
	**	Reduce the theoretical maximum by the actual number of objects currently
	**	in play.
	*/
	Deduct_Recruitable(Infantry, this, counter);

	/*
	**	Pick to build the most needed object but don't consider those object that
	**	can't be built because of scenario restrictions or insufficient cash.
	*/
	int bestval = -1;
	InfantryType lasttype = INFANTRY_NONE;
	int lastval = 0x7FFFFFFF;
	std::vector<InfantryType> bestlist;
	bestlist.reserve(InfantryTypes.Count());
	for (InfantryType type = InfantryType(0); type < InfantryTypes.Count(); type++) {
		if (counter[type] > 0 && Can_Build(InfantryTypes[type], false, false) && InfantryTypes[type]->Cost_Of(this) <= Available_Money()) {
			if (bestval == -1 || bestval < counter[type]) {
				bestval = counter[type];
				bestlist.clear();
			}
			bestlist.push_back(type);

			if (lasttype == INFANTRY_NONE || value[type] < lastval) {
				lasttype = type;
				lastval = value[type];
			}
		}
	}

	if (Random_Double(0, 0x7FFFFFFE) < Rule->FillEarliestTeamProbability[Difficulty] / 100.0) {
		BuildInfantry = lasttype;
	} else {
		/*
		**	The object type to build is now known. Fetch a pointer to the techno type class.
		*/
		if (!bestlist.empty()) {
			BuildInfantry = bestlist[Random_Pick(0, static_cast<int>(bestlist.size()) - 1)];
		}
	}

	return(TICKS_PER_SECOND);
}


/***********************************************************************************************
 * HouseClass::AI_Aircraft -- Determines what aircraft to build next.                          *
 *                                                                                             *
 *    This routine is used to determine the general case of what aircraft to build next.       *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns with the number of frame to delay before calling this routine again.       *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/29/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
int HouseClass::AI_Aircraft(void)
{
	if (Debug_Ai_Stopped(this, false)) return(TICKS_PER_SECOND);

	if (BuildAircraft != AIRCRAFT_NONE) return(TICKS_PER_SECOND);

	if (Leads_Own_Army()) {
		TechnoTypeClass const * type = AdvancedAI->Choose_Production(RecruiterClass::AIRCRAFT_KIND);
		BuildAircraft = type != NULL ? static_cast<AircraftTypeClass const *>(type)->HeapID : AIRCRAFT_NONE;
		return(TICKS_PER_SECOND);
	}

	std::vector<int> counter(AircraftTypes.Count(), 0);
	std::vector<int> value(AircraftTypes.Count(), 0x7FFFFFFF);

	/*
	**	Build a list of the maximum of each type we wish to produce. This will be
	**	twice the number required to fill all teams.
	*/
	for (int i = 0; i < Teams.Count(); i++) {
		TeamClass * tptr = Teams[i];
		if (tptr != NULL) {

			int val = tptr->CreationFrame;

			if (((tptr->Class->IsReinforcable && !tptr->IsFullStrength) || (!tptr->IsForcedActive && !tptr->IsHasBeen)) && tptr->House == this) {
				TEAM_MEMBER_LIST _members;
				tptr->Team_Members(_members);

				for (int subindex = 0; subindex < _members.Count(); subindex++) {

					AircraftTypeClass const * memtype = (AircraftTypeClass const *)_members[subindex];

					if (memtype->RTTI == RTTI_AIRCRAFTTYPE
						&& static_cast<unsigned>(memtype->HeapID) < counter.size()) {
						counter[memtype->HeapID]++;
						if (val < value[memtype->HeapID]) {
							value[memtype->HeapID] = val;
						}
					}
				}
			}
		}
	}

	/*
	**	Reduce the theoretical maximum by the actual number of objects currently
	**	in play.
	*/
	Deduct_Recruitable(Aircraft, this, counter);

	/*
	**	Pick to build the most needed object but don't consider those object that
	**	can't be built because of scenario restrictions or insufficient cash.
	*/
	int bestval = -1;
	AircraftType lasttype = AIRCRAFT_NONE;
	int lastval = 0x7FFFFFFF;
	std::vector<AircraftType> bestlist;
	bestlist.reserve(AircraftTypes.Count());
	for (AircraftType type = AircraftType(0); type < AircraftTypes.Count(); type++) {
		if (counter[type] > 0 && Can_Build(AircraftTypes[type], false, false) && AircraftTypes[type]->Cost_Of(this) <= Available_Money()) {
			if (bestval == -1 || bestval < counter[type]) {
				bestval = counter[type];
				bestlist.clear();
			}
			bestlist.push_back(type);

			if (lasttype == AIRCRAFT_NONE || value[type] < lastval) {
				lasttype = type;
				lastval = value[type];
			}
		}
	}

	if (Random_Double(0, 0x7FFFFFFE) < Rule->FillEarliestTeamProbability[Difficulty] / (100.0)) {
		BuildAircraft = lasttype;
	} else {
		/*
		**	The object type to build is now known. Fetch a pointer to the techno type class.
		*/
		if (!bestlist.empty()) {
			BuildAircraft = bestlist[Random_Pick(0, static_cast<int>(bestlist.size()) - 1)];
		}
	}

	return(TICKS_PER_SECOND);
}


/***********************************************************************************************
 * HouseClass::Production_Begun -- Records that production has begun.                          *
 *                                                                                             *
 *    This routine is used to inform the Expert System that production of the specified object *
 *    has begun. This allows the AI to proceed with picking another object to begin production *
 *    on.                                                                                      *
 *                                                                                             *
 * INPUT:   product  -- Pointer to the object that production has just begun on.               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/29/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
void HouseClass::Production_Begun(TechnoClass const * product)
{
	// nothing
}


// Counts a soldier as owned infantry, unless it already is.
static void Count_Owned_Infantry(TechnoClass * techno, int & cur_infantry)
{
	if (!techno->CountedAsOwnedInfantry) {
		cur_infantry++;
		techno->CountedAsOwnedInfantry = true;
	}
}


// Removes a soldier from the owned infantry count, if it is counted.
static void Uncount_Owned_Infantry(TechnoClass * techno, int & cur_infantry)
{
	if (techno->CountedAsOwnedInfantry) {
		cur_infantry--;
		techno->CountedAsOwnedInfantry = false;
	}
}


// Insignificant and DontScore types are not counted as owned by the tracking routines.
static bool Is_Scored(TechnoClass const * techno)
{
	return(!techno->TClass->IsInsignificant && !techno->TClass->IsDontScore);
}


/***********************************************************************************************
 * HouseClass::Tracking_Remove -- Remove object from house tracking system.                    *
 *                                                                                             *
 *    This routine informs the Expert System that the specified object is no longer part of    *
 *    this house's inventory. This occurs when the object is destroyed or captured.            *
 *                                                                                             *
 * INPUT:   techno   -- Pointer to the object to remove from the tracking systems of this      *
 *                      house.                                                                 *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/29/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
void HouseClass::Tracking_Remove(TechnoClass * techno)
{
	CounterClass * const owned = Owned_Tally(*this, techno);
	if (owned != NULL && techno->TClass != NULL) {
		owned->Decrement(techno->TClass->Fetch_Heap_ID());
		if (PhobosSuperKeys::Counts_For_Weapons(techno->TClass)) {
			IsRecalcNeeded = true;
		}
	}

	// Insignificant and DontScore types are not counted as owned (HouseClass::RemoveTracking, 0x4FF550).
	if (!Is_Scored(techno)) return;

	switch ((RTTIType)techno->RTTI) {
		case RTTI_BUILDING:
			if (techno->Considered_Vehicle()) {
				CurUnits--;
			} else {
				CurBuildings--;
			}
			BQuantity.Decrement(techno->TClass->Fetch_Heap_ID());
			break;

		case RTTI_AIRCRAFT:
			CurAircraft--;
			AQuantity.Decrement(techno->TClass->Fetch_Heap_ID());
			break;

		case RTTI_INFANTRY:
			Uncount_Owned_Infantry(techno, CurInfantry);
			IQuantity.Decrement(techno->TClass->Fetch_Heap_ID());
			break;

		case RTTI_UNIT:
			CurUnits--;
			UQuantity.Decrement(techno->TClass->Fetch_Heap_ID());
			break;

		default:
			break;
	}
}


/***********************************************************************************************
 * HouseClass::Tracking_Add -- Informs house of new inventory item.                            *
 *                                                                                             *
 *    This function is called when the specified object is now available as part of the house's*
 *    inventory. This occurs when the object is newly produced and also when it is captured    *
 *    by this house.                                                                           *
 *                                                                                             *
 * INPUT:   techno   -- Pointer to the object that is now part of the house inventory.         *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/29/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
void HouseClass::Tracking_Add(TechnoClass * techno)
{
	StructType building;
	AircraftType aircraft;
	InfantryType infantry;
	UnitType unit;

	CounterClass * const owned = Owned_Tally(*this, techno);
	if (owned != NULL && techno->TClass != NULL) {
		owned->Increment(techno->TClass->Fetch_Heap_ID());
		if (PhobosSuperKeys::Counts_For_Weapons(techno->TClass)) {
			IsRecalcNeeded = true;
		}
	}

	// Insignificant and DontScore types are not counted as owned (HouseClass::AddTracking, 0x4FF700).
	if (!Is_Scored(techno)) return;

	switch ((RTTIType)techno->RTTI) {
		case RTTI_BUILDING:
			if (techno->Considered_Vehicle()) {
				CurUnits++;
			} else {
				CurBuildings++;
			}
			building = (StructType)techno->TClass->Fetch_Heap_ID();
			BQuantity.Increment(building);
			if (Session.Type == GAME_INTERNET) {
				BuildingTotals->Increment_Unit_Total(building);
			}
			break;

		case RTTI_AIRCRAFT:
			CurAircraft++;
			aircraft = (AircraftType)techno->TClass->Fetch_Heap_ID();
			AQuantity.Increment(aircraft);
			if (Session.Type == GAME_INTERNET) {
				AircraftTotals->Increment_Unit_Total(aircraft);
			}
			break;

		case RTTI_INFANTRY:
			infantry = (InfantryType)techno->TClass->Fetch_Heap_ID();
			Count_Owned_Infantry(techno, CurInfantry);
			IQuantity.Increment(infantry);
			if (Session.Type == GAME_INTERNET) {
				InfantryTotals->Increment_Unit_Total(infantry);
			}
			break;

		case RTTI_UNIT:
			CurUnits++;
			unit = (UnitType)techno->TClass->Fetch_Heap_ID();
			UQuantity.Increment(unit);
			if (Session.Type == GAME_INTERNET) {
				UnitTotals->Increment_Unit_Total(unit);
			}
			break;

		default:
			break;
	}
}


/***********************************************************************************************
 * HouseClass::Factory_Counter -- Fetches a pointer to the factory counter value.              *
 *                                                                                             *
 *    Use this routine to fetch a pointer to the variable that holds the number of factories   *
 *    that can produce the specified object type. This is a helper routine used when           *
 *    examining the number of factories as well as adjusting their number.                     *
 *                                                                                             *
 * INPUT:   rtti  -- The RTTI of the object that could be produced.                            *
 *          naval -- Is the object a ship? Ship factories are counted apart from vehicle ones. *
 *                                                                                             *
 * OUTPUT:  Returns with the number of factories owned by this house that could produce the    *
 *          object of the type specified.                                                      *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/30/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
int * HouseClass::Factory_Counter(RTTIType rtti, bool naval)
{
	switch (rtti) {
		case RTTI_UNITTYPE:
		case RTTI_UNIT:
			return(naval ? &NavalFactories : &UnitFactories);

		case RTTI_AIRCRAFTTYPE:
		case RTTI_AIRCRAFT:
			return(&AircraftFactories);

		case RTTI_INFANTRYTYPE:
		case RTTI_INFANTRY:
			return(&InfantryFactories);

		case RTTI_BUILDINGTYPE:
		case RTTI_BUILDING:
			return(&BuildingFactories);

		default:
			break;
	}
	return(NULL);
}


/***********************************************************************************************
 * HouseClass::Active_Remove -- Remove this object from active duty for this house.            *
 *                                                                                             *
 *    This routine will recognize the specified object as having been removed from active      *
 *    duty.                                                                                    *
 *                                                                                             *
 * INPUT:   techno   -- Pointer to the object to remove from active duty.                      *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/16/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
void HouseClass::Active_Remove(TechnoClass const * techno)
{
	if (techno->RTTI == RTTI_BUILDING) {
		int * fptr = Factory_Counter(((BuildingClass *)techno)->Class->ToBuild, ((BuildingClass *)techno)->Class->IsNaval);
		if (fptr != NULL) {
			*fptr = *fptr - 1;
		}
	}
}


/***********************************************************************************************
 * HouseClass::Active_Add -- Add an object to active duty for this house.                      *
 *                                                                                             *
 *    This routine will recognize the specified object as having entered active duty. Any      *
 *    abilities granted to the house by that object are now available.                         *
 *                                                                                             *
 * INPUT:   techno   -- Pointer to the object that is entering active duty.                    *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/16/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
void HouseClass::Active_Add(TechnoClass const * techno)
{
	if (techno->RTTI == RTTI_BUILDING) {
		int * fptr = Factory_Counter(((BuildingClass *)techno)->Class->ToBuild, ((BuildingClass *)techno)->Class->IsNaval);
		if (fptr != NULL) {
			*fptr = *fptr + 1;
		}
	}
}


/***********************************************************************************************
 * HouseClass::Which_Zone -- Determines what zone a coordinate lies in.                        *
 *                                                                                             *
 *    This routine will determine what zone the specified coordinate lies in with respect to   *
 *    this house's base. A location that is too distant from the base, even though it might    *
 *    be a building, is not considered part of the base and returns ZONE_NONE.                 *
 *                                                                                             *
 * INPUT:   coord -- The coordinate to examine.                                                *
 *                                                                                             *
 * OUTPUT:  Returns with the base zone that the specified coordinate lies in.                  *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   10/02/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
ZoneType HouseClass::Which_Zone(Coord const & coord) const
{
	if (coord == COORD_NONE) return(ZONE_NONE);

	// gamemd 0x4FFB20 measures the zone from the starting cell.
	Coord const start = Starting_Coord_Or_Default();
	int distance = Gamemd_Distance(start, coord);
	if (distance <= Radius) return(ZONE_CORE);
	if (distance > Radius*4) return(ZONE_NONE);

	Dir256 facing = Direction(start, coord).As_Dir256();
	/// Both tests are inverted. ZONE_NORTH claims everything except the north wedge, and
	/// the ZONE_SOUTH arm can never be true at all.
	if (facing > DIR_NE && facing < DIR_NW) return(ZONE_NORTH);
	if (facing > DIR_SW && facing < DIR_SE) return(ZONE_SOUTH);
	if (facing > DIR_NE || facing >= DIR_SE) return(ZONE_WEST);
	return(ZONE_EAST);
}


/***********************************************************************************************
 * HouseClass::Which_Zone -- Determines which base zone the specified object lies in.          *
 *                                                                                             *
 *    Use this routine to determine what zone the specified object lies in.                    *
 *                                                                                             *
 * INPUT:   object   -- Pointer to the object that will be checked for zone occupation.        *
 *                                                                                             *
 * OUTPUT:  Returns with the base zone that the object lies in. For objects that are too       *
 *          distant from the center of the base, ZONE_NONE is returned.                        *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   10/02/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
ZoneType HouseClass::Which_Zone(ObjectClass const * object) const
{
	if (!object) return(ZONE_NONE);
	return(Which_Zone(object->Center_Coord()));
}


/***********************************************************************************************
 * HouseClass::Which_Zone -- Determines which base zone the specified cell lies in.            *
 *                                                                                             *
 *    This routine is used to determine what base zone the specified cell is in.               *
 *                                                                                             *
 * INPUT:   cell  -- The cell to examine.                                                      *
 *                                                                                             *
 * OUTPUT:  Returns the base zone that the cell lies in or ZONE_NONE if the cell is too far    *
 *          away.                                                                              *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   10/02/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
ZoneType HouseClass::Which_Zone(Cell const & cell) const
{
	return(Which_Zone((Coord)cell));
}


/***********************************************************************************************
 * HouseClass::Zone_Cell -- Finds the cell closest to the center of the zone.                  *
 *                                                                                             *
 *    This routine is used to find the cell that is closest to the center point of the         *
 *    zone specified. Typical use of this routine is for building and unit placement so that   *
 *    they can "cover" the specified zone.                                                     *
 *                                                                                             *
 * INPUT:   zone  -- The zone that the center point is to be returned.                         *
 *                                                                                             *
 * OUTPUT:  Returns with the cell that is closest to the center point of the zone specified.   *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   10/02/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
Cell HouseClass::Zone_Cell(ZoneType zone) const
{
	// gamemd 0x4FFDD0 offsets the edge zones from the starting cell (case 0 returns it for the core).
	Coord const start = Starting_Coord_Or_Default();
	switch (zone) {
		case ZONE_CORE:
			return(Starting_Cell_Or_Default());

		case ZONE_NORTH:
			return(Move_Coord(start, DIR_N, Radius*3).As_Cell());

		case ZONE_EAST:
			return(Move_Coord(start, DIR_E, Radius*3).As_Cell());

		case ZONE_WEST:
			return(Move_Coord(start, DIR_W, Radius*3).As_Cell());

		case ZONE_SOUTH:
			return(Move_Coord(start, DIR_S, Radius*3).As_Cell());

		default:
			break;
	}
	return(CELL_NONE);
}


/***********************************************************************************************
 * HouseClass::Where_To_Go -- Determines where the object should go and wait.                  *
 *                                                                                             *
 *    This function is called for every new unit produced or delivered in order to determine   *
 *    where the unit should "hang out" to await further orders. The best area for the          *
 *    unit to loiter is returned as a cell location.                                           *
 *                                                                                             *
 * INPUT:   object   -- Pointer to the object that needs to know where to go.                  *
 *                                                                                             *
 * OUTPUT:  Returns with the cell that the unit should move to.                                *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   10/02/1995 JLB : Created.                                                                 *
 *   11/04/1996 JLB : Simplified to use helper functions                                       *
 *=============================================================================================*/
Cell HouseClass::Where_To_Go(FootClass const * object) const
{
	assert(object != NULL);

	ZoneType zone;			// The zone that the object should go to.
	if (object->Anti_Air() + object->Anti_Armor() + object->Anti_Infantry() == 0) {
		zone = ZONE_CORE;
	} else {
		zone = Random_Pick(ZONE_NORTH, ZONE_WEST);
	}

	Cell cell = Random_Cell_In_Zone(zone);
	assert(cell != CELL_NONE);

	return(Map.Nearby_Location(cell, SPEED_TRACK, Map.Get_Cell_Zone(object->PositionCoord.As_Cell())));
}


/// <summary>
/// Finds the enemy vehicle that a computer aircraft guarding at the coordinate attacks (gamemd
/// HouseClass::FindNearestEnemyUnitInSpread, 0x500300). It takes the nearest qualifying vehicle among
/// the cells within CELL_SPREAD_MAX cells of the coordinate, measured to each vehicle's centre. A
/// vehicle qualifies when it is not owned by this house or an ally, lies outside its owner's base zone,
/// is not cloaked and is not more than 20 leptons below the ground. Only vehicles on a bridge deck are
/// seen, because gamemd reads each cell's bridge list (CellClass::GetUnit(true), 0x47EBA0).
/// </summary>
/// <param name="coord">The coordinate of the searching aircraft.</param>
/// <returns>Returns with the vehicle to attack, or NULL if no vehicle qualifies.</returns>
UnitClass * HouseClass::Find_Nearest_Enemy_Unit_In_Spread(Coord const & coord) const
{
	UnitClass * best = NULL;
	int best_distance = 0;
	Cell const center = coord.As_Cell();

	for (int index = 0; index < Cell_Spread_Count(CELL_SPREAD_MAX); index++) {
		Cell const cell = center + Cell_Spread_Offset(index);
		if (!Map.In_Radar(cell)) continue;

		UnitClass * unit = (UnitClass *)Map[cell].Cell_Unit(true);
		if (unit == NULL || unit->IsInLimbo) continue;

		HouseClass const * owner = unit->House;
		if (owner == NULL || Is_Ally(owner)) continue;
		if (owner->Which_Zone(unit) != ZONE_NONE || unit->HeightAGL < -20 || unit->Cloak == CLOAKED) continue;

		int const distance = coord.Gamemd_Distance_To(unit->Center_Coord());

		// gamemd keeps no candidate at distance 0, so the next qualifying vehicle replaces it.
		if (best_distance == 0 || distance < best_distance) {
			best_distance = distance;
			best = unit;
		}
	}
	return(best);
}


/***********************************************************************************************
 * HouseClass::Build_Category -- Returns the BuildCat that picks an object type's factory.     *
 *                                                                                             *
 *    A structure with BuildCat=Combat (a defense) has a factory of its own. Every other       *
 *    object type, and any ID that is not a building type, returns BUILDCAT_DONTCARE.          *
 *                                                                                             *
 * INPUT:   rtti -- The RTTI of the object type.                                               *
 *          id   -- The type ID, or -1 when there is none.                                     *
 *                                                                                             *
 * OUTPUT:  Returns the BuildCat to pass to Fetch_Factory and Set_Factory.                     *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *=============================================================================================*/
BuildCatType HouseClass::Build_Category(RTTIType rtti, int id)
{
	if ((rtti == RTTI_BUILDING || rtti == RTTI_BUILDINGTYPE) && id >= 0 && id < BuildingTypes.Count()) {
		return(BuildingTypes[id]->BuildCat);
	}
	return(BUILDCAT_DONTCARE);
}


/***********************************************************************************************
 * HouseClass::Is_Naval_Type -- Tells whether a type is a naval unit with a ship factory.      *
 *                                                                                             *
 *    A unit type with Naval=yes is a ship. Its factory is separate from the vehicle           *
 *    factory, as gamemd's HouseClass::GetPrimaryFactory (0x500510) keeps them apart.          *
 *    Every other type returns false.                                                          *
 *                                                                                             *
 * INPUT:   rtti -- The RTTI of the object type.                                               *
 *          id   -- The type ID, or -1 when there is none.                                     *
 *                                                                                             *
 * OUTPUT:  Returns true for a unit type with Naval=yes, and false for any other type.         *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *=============================================================================================*/
bool HouseClass::Is_Naval_Type(RTTIType rtti, int id)
{
	if (rtti != RTTI_UNIT && rtti != RTTI_UNITTYPE) {
		return(false);
	}

	TechnoTypeClass const * tech = Fetch_Techno_Type(rtti, id);
	return(tech != NULL && tech->IsNaval);
}


/***********************************************************************************************
 * HouseClass::Fetch_Factory -- Finds the factory associated with the object type specified.   *
 *                                                                                             *
 *    This is the counterpart to the Set_Factory function. It will return with a factory       *
 *    pointer that is associated with the object type specified. A building with               *
 *    BuildCat=Combat goes to the defense factory; other buildings go to the structure         *
 *    factory. A naval unit type goes to the ship factory, and other unit types go to the      *
 *    vehicle factory.                                                                         *
 *                                                                                             *
 * INPUT:   rtti     -- The RTTI of the object type to find the factory for.                   *
 *          buildcat -- The BuildCat from Build_Category.                                      *
 *          naval    -- True for a naval unit type, which picks the ship factory.              *
 *                                                                                             *
 * OUTPUT:  Returns with a pointer to the factory (if present) that can manufacture the        *
 *          object type specified.                                                             *
 *                                                                                             *
 * WARNINGS:   If this returns a non-NULL pointer, then the factory is probably already busy   *
 *             producing another unit of that category.                                        *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/09/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
FactoryClass * HouseClass::Fetch_Factory(RTTIType rtti, BuildCatType buildcat, bool naval) const
{
	FactoryClass * factory;

	switch (rtti) {
		case RTTI_INFANTRY:
		case RTTI_INFANTRYTYPE:
			factory = InfantryFactory;
			break;

		case RTTI_UNIT:
		case RTTI_UNITTYPE:
			// A naval unit type builds in the ship factory (gamemd HouseClass::GetPrimaryFactory, 0x500510).
			factory = naval ? ShipFactory : UnitFactory;
			break;

		case RTTI_BUILDING:
		case RTTI_BUILDINGTYPE:
			factory = (buildcat == BUILDCAT_COMBAT) ? DefenseFactory : BuildingFactory;
			break;

		case RTTI_AIRCRAFT:
		case RTTI_AIRCRAFTTYPE:
			factory = AircraftFactory;
			break;

		default:
			factory = NULL;
			break;
	}
	return(factory);
}


/***********************************************************************************************
 * HouseClass::Fetch_Factory -- Finds the factory for an object type given its type ID.        *
 *                                                                                             *
 * INPUT:   rtti -- The RTTI of the object type.                                               *
 *          id   -- The type ID, or -1 when there is none.                                     *
 *                                                                                             *
 * OUTPUT:  Returns the same factory as the three-argument overload with the BuildCat and      *
 *          naval flag that Build_Category and Is_Naval_Type give for this type.               *
 *============================================================================================*/
FactoryClass * HouseClass::Fetch_Factory(RTTIType rtti, int id) const
{
	return(Fetch_Factory(rtti, Build_Category(rtti, id), Is_Naval_Type(rtti, id)));
}


/***********************************************************************************************
 * HouseClass::Set_Factory -- Assign specified factory to house tracking.                      *
 *                                                                                             *
 *    Call this routine when a factory has been created and it now must be passed on to the    *
 *    house for tracking purposes. The house maintains several factory pointers and this       *
 *    routine will ensure that the factory pointer gets stored correctly.                      *
 *                                                                                             *
 * INPUT:   rtti     -- The RTTI of the object the factory it to manufacture.                  *
 *          buildcat -- The BuildCat from Build_Category. Combat selects the defense factory.  *
 *          naval    -- True for a naval unit type, which selects the ship factory.            *
 *                                                                                             *
 *          factory  -- The factory object pointer.                                            *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/09/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
void HouseClass::Set_Factory(RTTIType rtti, BuildCatType buildcat, bool naval, FactoryClass * factory)
{
	assert(rtti != RTTI_NONE);

	switch (rtti) {
		case RTTI_UNIT:
		case RTTI_UNITTYPE:
			if (naval) {
				ShipFactory = factory;
			} else {
				UnitFactory = factory;
			}
			break;

		case RTTI_INFANTRY:
		case RTTI_INFANTRYTYPE:
			InfantryFactory = factory;
			break;

		case RTTI_BUILDING:
		case RTTI_BUILDINGTYPE:
			if (buildcat == BUILDCAT_COMBAT) {
				DefenseFactory = factory;
			} else {
				BuildingFactory = factory;
			}
			break;

		case RTTI_AIRCRAFT:
		case RTTI_AIRCRAFTTYPE:
			AircraftFactory = factory;
			break;
	}
}


/***********************************************************************************************
 * HouseClass::Factory_Count -- Fetches the number of factories for specified type.            *
 *                                                                                             *
 *    This routine will count the number of factories owned by this house that can build       *
 *    objects of the specified type.                                                           *
 *                                                                                             *
 * INPUT:   rtti  -- The type of object (RTTI) that the factories are to be counted for.       *
 *                                                                                             *
 * OUTPUT:  Returns with the number of factories that can build the object type specified.     *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/30/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
int HouseClass::Factory_Count(RTTIType rtti, bool naval) const
{
	int const * ptr = ((HouseClass *)this)->Factory_Counter(rtti, naval);
	if (ptr != NULL) {
		return(*ptr);
	}
	return(0);
}


/// <summary>
/// Makes the countries that the map's houses name in Country= and that neither the rules nor the map's [Countries] list.
/// Yuri's Revenge makes such a country as it creates the house (0x475540), with no settings of its own, and the owners
/// of the map's triggers and teams name it. All are made before the houses, since a house is a type of its own here
/// and the map's events and actions give a country by its number.
/// </summary>
/// <param name="ini">The INI database that lists the houses.</param>
static void Make_Unlisted_Countries(CCINIClass const & ini)
{
	int const count = ini.Entry_Count("Houses");
	for (int entry = 0; entry < count; entry++) {
		std::string const name = ini.Get_String("Houses", ini.Get_Entry("Houses", entry));
		std::string const country = name.empty() ? std::string() : ini.Get_String(name.c_str(), "Country");
		if (!country.empty() && HouseTypeClass::From_Name(country.c_str()) == HOUSE_NONE) {
			DebugString("[%s] Country=%s is in no list of countries; a country with no settings of its own is made.\n", name.c_str(), country.c_str());
			HouseTypeClass::Find_Or_Make(country.c_str());
		}
	}
}


/// <summary>
/// Finds the house type that a [Houses] entry plays as.
/// A house section that names a Country= is a Yuri's Revenge house: the house is its own type,
/// which starts from that country's settings. A section without one is a Tiberian Sun house,
/// and its name is the country.
/// </summary>
/// <param name="ini">The INI database that lists the houses.</param>
/// <param name="entry">The entry of the [Houses] list to resolve.</param>
/// <returns>Returns with the house type, or NULL for an entry that names no house, such as a
/// spawn house.</returns>
static HouseTypeClass * House_Type_For_Entry(CCINIClass const & ini, char const * entry)
{
	std::string name = ini.Get_String("Houses", entry);
	std::string country = name.empty() ? std::string() : ini.Get_String(name.c_str(), "Country");

	if (country.empty()) {
		// Reading the entry is what forces a house type that the rules do not list to be created.
		HousesType type = ini.Get_HousesType("Houses", entry, HOUSE_NONE);
		return(type >= HOUSE_FIRST && type < HouseTypes.Count() ? HouseTypes[type] : NULL);
	}

	HousesType const parenthouse = HouseTypeClass::From_Name(country.c_str());
	HouseTypeClass * const parent = parenthouse != HOUSE_NONE ? HouseTypes[parenthouse] : NULL;

	// A house named like a country of the rules or the map is that country.
	int known = HouseTypes.Count();
	HouseTypeClass * type = HouseTypeClass::Find_Or_Make(name.c_str());
	if (type != NULL && HouseTypes.Count() > known && parent != NULL) {
		type->Inherit_Country(*parent);
		type->Inherit_Side(*parent);
		type->Inherit_Lists(*parent);
	}
	return(type);
}


/// <summary>
/// Creates and initializes every house listed in the INI database.
/// This routine is called as a scenario starts up. Each house is created from the type its
/// entry names, given its scenario data, and -- in a solo mission -- handicapped according to
/// the chosen difficulty.
/// </summary>
/// <param name="ini">The INI database to read the houses from.</param>
void HouseClass::Read_All(CCINIClass const & ini)
{
	HouseClass 	* p;				// Pointer to current player data.
	HousesType index;

	Make_Unlisted_Countries(ini);

	int count = ini.Entry_Count("Houses");

	for (int entry = 0; entry < count; entry++) {
		HouseTypeClass * type = House_Type_For_Entry(ini, ini.Get_Entry("Houses", entry));
		bool listed = false;
		for (int house = 0; house < Houses.Count() && type != NULL; house++) {
			listed |= (Houses[house]->Class == type);
		}
		if (type == NULL || listed) {
			continue;
		}
		if (Houses.Count() >= HOUSE_MAX) {
			DebugString("[Houses] %s skipped: only %d houses fit.\n", type->Name(), HOUSE_MAX);
			continue;
		}
		new HouseClass(type);
	}

	for (index = HOUSE_FIRST; index < Houses.Count(); index++) {
		p = Houses[index];
		p->Read_INI(ini);
		if (Session.Type == GAME_NORMAL) {
			if (p->Is_Human_Player()) {
				p->Assign_Handicap(Scen->Difficulty);
			} else {
				p->Assign_Handicap(Scen->CDifficulty);
			}
		}
	}
}


static HousesType Acts_Like_From(char const * section, char const * value, HousesType defvalue)
{
	if (stricmp(value, "<none>") == 0) {
		return(HOUSE_NONE);
	}

	HousesType house = HouseTypeClass::From_Name(value);
	if (house == HOUSE_NONE && (isdigit((unsigned char)value[0]) || value[0] == '-')) {
		house = (HousesType)atoi(value);
	}
	if (house < HOUSE_FIRST || house >= HouseTypes.Count()) {
		DebugString("[%s] ActsLike=%s names no country; ignored.\n", section, value);
		return(defvalue);
	}
	return(house);
}


/***********************************************************************************************
 * HouseClass::Read_INI -- Reads house specific data from INI.                                 *
 *                                                                                             *
 *    This routine reads the house specific data for a particular                              *
 *    scenario from the scenario INI file. Typical data includes starting                      *
 *    credits, maximum unit count, etc.                                                        *
 *                                                                                             *
 * INPUT:   buffer   -- Pointer to loaded scenario INI file.                                   *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/24/1994 JLB : Created.                                                                 *
 *   05/18/1995 JLB : Creates all houses.                                                      *
 *=============================================================================================*/
void HouseClass::Read_INI(CCINIClass const & ini)
{
	char const	* hname;			// Pointer to house name.

	hname = Class->Name();

	Control.TechLevel = ini.Get_Int(hname, "TechLevel", Scen->Scenario);
	Control.InitialCredits = ini.Get_Int(hname, "Credits", 0) * 100;
	Credits = Control.InitialCredits;

	RatioAITriggerTeam = ini.Get_Int(hname, "RatioAITriggerTeam", RatioAITriggerTeam);
	RatioTeamAircraft = ini.Get_Int(hname, "RatioTeamAircraft", 75);
	RatioTeamInfantry = ini.Get_Int(hname, "RatioTeamInfantry", 75);
	RatioTeamUnits = ini.Get_Int(hname, "RatioTeamUnits", 75);

	// A house plays the tech tree of the country it names, which for a country based on another is the one it stands on.
	// The own country is the named one, not its root: gamemd builds the house on the country its Country= names (0x5009B0).
	std::string country = ini.Get_String(hname, "Country");
	if (!country.empty()) {
		HousesType countrytype = HouseTypeClass::From_Name(country.c_str());
		if (countrytype != HOUSE_NONE) {
			OwnCountry = countrytype;
			if (ActLike != HOUSE_NONE) {
				ActLike = HouseTypes[countrytype]->Root_Country();
			}
		}
	}

	std::string actslike = ini.Get_String(hname, "ActsLike");
	if (!actslike.empty()) {
		ActLike = Acts_Like_From(hname, actslike.c_str(), ActLike);
	}

	int iq = ini.Get_Int(hname, "IQ", 0);
	if (iq > Rule->MaxIQ) iq = 1;
	IQ = Control.IQ = iq;

	// An omitted Edge is SOURCE_NONE, as gamemd's HouseClass::Read_INI (0x500B40) reads it with a -1
	// default, so planes take the edge their base lies nearest instead of north.
	Control.Edge = ini.Get_SourceType(hname, "Edge", SOURCE_NONE);
	IsPlayerControl = ini.Get_Bool(hname, "PlayerControl", false);
	// Ares reads a house's own Degrades in campaign maps only.
	if (Session.Type == GAME_NORMAL && ini.Is_Present(hname, "Degrades")) {
		Degrades = ini.Get_Bool(hname, "Degrades", true) ? 1 : 0;
	}

	// Phobos: a longer list than one entry for each difficulty is ignored.
	if (ini.Is_Present(hname, "RepairBaseNodes")) {
		std::vector<std::string> const repairs = Split_List(ini.Get_String(hname, "RepairBaseNodes"), ',', TRIM_SPACE_TAB, false);
		if (repairs.size() <= DIFF_COUNT) {
			for (size_t index = 0; index < repairs.size(); index++) {
				if (!repairs[index].empty()) {
					RepairBaseNodes[index] = std::strchr("YyTt1", repairs[index][0]) != nullptr ? 1 : 0;
				}
			}
		}
	}

	// A campaign house the player controls starts with the difficulty's money delta, never below zero (HouseClass::Read_INI, 0x500B40).
	if (IsPlayerControl && Session.Type == GAME_NORMAL) {
		int delta = Scen->Difficulty == DIFF_EASY ? Rule->CampaignMoneyDeltaEasy : Scen->Difficulty == DIFF_HARD ? Rule->CampaignMoneyDeltaHard : 0;
		Credits = std::max(Control.InitialCredits + delta, 0);
	}

	// Allies are named by house, since a map may list more houses than a bit mask has places.
	HouseSet allied;
	std::string owners = ini.Get_String(hname, "Allies");
	for (char const * ally = strtok(owners.data(), ","); ally != NULL; ally = strtok(NULL, ",")) {
		HouseClass * allyhouse = House_From_Name(ally);
		if (allyhouse != NULL) {
			allied.Set(allyhouse);
		} else {
			Log_Unresolved_House(hname, "Allies", ally);
		}
	}
	Make_Ally(Houses[HeapID]);

	Scheme = ini.Get_Scheme_Index(hname, "Color", Scheme);

	Initialize_Radar_Color();

	Base.Read_INI(ini, hname);
	Base.House = this;

	//Make_Ally(HOUSE_NEUTRAL);
	for (HousesType h = HOUSE_FIRST; h < Houses.Count(); h++) {
		HouseClass * hptr = Houses[h];
		if (allied[hptr]) {
			Make_Ally(hptr);
		}
	}

	TeamTime = 175 * HeapID + Rule->TeamDelays[Difficulty];
}


/// <summary>
/// Writes every house out to the INI database.
/// This routine records the roster of houses and then lets each one write its own scenario
/// data. It is the counterpart of Read_All.
/// </summary>
/// <param name="ini">The INI database to write the houses to.</param>
void HouseClass::Write_All(CCINIClass & ini)
{
	char buffer[32];
	HousesType index;

	ini.Clear("Houses");

	for (index = HOUSE_FIRST; index < Houses.Count(); index++) {
		sprintf(buffer, "%d", index);
		ini.Put_HousesType("Houses", buffer, Houses[index]->Class->House);
	}

	for (index = HOUSE_FIRST; index < Houses.Count(); index++) {
		Houses[index]->Write_INI(ini);
	}
}


/***********************************************************************************************
 * HouseClass::Write_INI -- Writes the house data to the INI database.                         *
 *                                                                                             *
 *    This routine will write out all data necessary to recreate it in anticipation of a       *
 *    new scenario. All houses (that are active) will have their scenario type data written    *
 *    out.                                                                                     *
 *                                                                                             *
 * INPUT:   ini   -- Reference to the INI database to write the data to.                       *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/09/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
void HouseClass::Write_INI(CCINIClass & ini)
{
	char const * name = Class->IniName;

	ini.Clear(name);

	ini.Put_Int(name, "Credits", (int)(Control.InitialCredits / 100));
	if (Control.Edge != SOURCE_NONE) {
		ini.Put_SourceType(name, "Edge", Control.Edge);
	}
	ini.Put_Int(name, "ActsLike", ActLike);
	ini.Put_Int(name, "TechLevel", Control.TechLevel);
	ini.Put_Int(name, "IQ", Control.IQ);
	ini.Put_Bool(name, "PlayerControl", IsPlayerControl);

	std::string allies;
	for (HousesType index = HOUSE_FIRST; index < Houses.Count(); index++) {
		if (Control.Allies[Houses[index]]) {
			if (!allies.empty()) {
				allies += ",";
			}
			allies += Houses[index]->Class->Name();
		}
	}
	if (!allies.empty()) {
		ini.Put_String(name, "Allies", allies.c_str());
	}

	ini.Put_Scheme_Index(name, "Color", Scheme);
	if (Class->Side != SIDE_NONE) {
		ini.Put_Side(name, "Side", Class->Side);
	}
	Base.Write_INI(ini, name);
}


/// <summary>
/// Picks the structure a Short Game fire sale leaves standing, so that a house with an army
/// left is not defeated by selling its last structure.
/// </summary>
/// <returns>The first of the house's structures that a sale would take down and that keeps the
/// house in a Short Game, or NULL when this is not a Short Game, the rule is off, the house's
/// forces fall short, or one of its structures stands after the sale anyway.</returns>
static BuildingClass const * Fire_Sale_Holdout(HouseClass const * house)
{
	if (Session.Type == GAME_NORMAL || !Session.Options.ShortGame || Rule->FireSaleKeepThreshold <= 0) {
		return(NULL);
	}

	int forces = 0;
	for (int index = 0; index < Units.Count(); index++) {
		UnitClass const * unit = Units[index];
		if (unit != NULL && !unit->IsInLimbo && unit->House == house) {
			forces++;
		}
	}
	for (int index = 0; index < Infantry.Count(); index++) {
		InfantryClass const * inf = Infantry[index];
		if (inf != NULL && !inf->IsInLimbo && inf->House == house) {
			forces++;
		}
	}

	BuildingClass const * keep = NULL;
	bool stands = false;
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass const * b = Buildings[index];
		if (b == NULL || b->IsInLimbo || b->House != house || b->Strength <= 0) continue;

		// A deployed vehicle counts as a vehicle and does not keep a Short Game house alive.
		if (b->Considered_Vehicle()) {
			forces++;
			continue;
		}

		// A structure being sold has already released its crew.
		if (b->Mission == MISSION_DECONSTRUCTION) continue;

		forces += Rule->FireSaleStructureWeight;
		if (b->IsGoingToBlow) continue;

		if (!b->HasBuildupData) {
			if (!b->Class->IsEngineFirestormWall) {
				stands = true;
			}
		} else if (keep == NULL) {
			keep = b;
		}
	}

	if (stands) {
		return(NULL);
	}
	return(forces >= Rule->FireSaleKeepThreshold ? keep : NULL);
}


/// <summary>
/// Makes every idle soldier of this house cheer, as HouseClass::Cheer (0x50C8C0) does, and plays
/// the CheerSound. A soldier that is busy goes on with what it was doing.
/// </summary>
void HouseClass::Cheer(void)
{
	for (int index = 0; index < Infantry.Count(); index++) {
		InfantryClass * soldier = Infantry[index];
		if (soldier != NULL && soldier->IsActive && !soldier->IsInLimbo && soldier->House == this) {
			soldier->Cheer(false);
		}
	}
	Sound_Effect(Rule->CheerSound);
}


/// <summary>
/// Notes everything this house has on the map, as the end of a scenario load does
/// (0x50D610). Objects that are off the map or carried inside another are left out.
/// </summary>
void HouseClass::Record_Starting_Forces(void)
{
	StartingObjects.clear();
	for (int index = Technos.Count() - 1; index >= 0; index--) {
		TechnoClass * techno = Technos[index];
		if (techno == NULL || techno->House != this || !techno->IsActive || techno->IsInLimbo || techno->Transporter != NULL) {
			continue;
		}
		StartingObjectType start;
		start.Kind = techno->TClass->What_Am_I();
		start.Type = techno->TClass->Fetch_Heap_ID();
		start.Position = techno->Get_Cell();
		StartingObjects.push_back(start);
	}
}


/// <summary>
/// Puts every recorded object back in the cell it stood on, as HouseClass::RespawnStartingForces
/// (0x50D440) does. Each is made new for this house, at full strength and facing north, and is
/// dropped again when something already fills the cell. Ones that are still alive are not touched,
/// so a soldier whose cell has room left is joined by a second one.
/// </summary>
void HouseClass::Restore_Starting_Forces(void)
{
	for (int index = (int)StartingObjects.size() - 1; index >= 0; index--) {
		StartingObjectType const & start = StartingObjects[index];
		TechnoClass * object = NULL;

		TechnoTypeClass const * type = Fetch_Techno_Type((RTTIType)start.Kind, start.Type);
		if (type != NULL) {
			object = static_cast<TechnoClass *>(type->Create_One_Of(this));
		}
		if (object != NULL && !object->Unlimbo(Coord(start.Position))) {
			delete object;
		}
	}
}


/// <summary>
/// Puts back the buildings the scenario placed for this house, as HouseClass::RespawnStartingBuildings
/// (0x50D320) does: one that is missing is built again where it stood, and one that still stands
/// there is mended to full strength.
/// </summary>
void HouseClass::Restore_Starting_Buildings(void)
{
	for (int index = (int)StartingObjects.size() - 1; index >= 0; index--) {
		StartingObjectType const & start = StartingObjects[index];
		if (start.Kind != RTTI_BUILDINGTYPE || start.Type < 0 || start.Type >= BuildingTypes.Count()) {
			continue;
		}

		BuildingClass * standing = Map[start.Position].Cell_Building();
		if (standing != NULL && standing->Class == BuildingTypes[start.Type] && standing->House == this) {
			int damage = -standing->Class->MaxStrength;
			standing->Take_Damage(damage, 0, Rule->C4Warhead, NULL, false);
			continue;
		}

		Place_Scenario_Building(BuildingTypes[start.Type], start.Position);
	}
}


/// <summary>
/// Creates a building of this house and places it on the cell as a scenario object is placed.
/// </summary>
/// <returns>bool; Was the building placed? One that could not be placed is deleted.</returns>
bool HouseClass::Place_Scenario_Building(BuildingTypeClass const * type, Cell const & cell, BuildingClass ** placed_building)
{
	ScenarioInitScope const scope;
	BuildingClass * building = new BuildingClass(type, this);
	bool placed = building != NULL && building->Unlimbo(Coord(cell));
	if (!placed) {
		delete building;
		building = NULL;
	}
	if (placed_building != NULL) {
		*placed_building = building;
	}
	return(placed);
}


/// <summary>
/// Starts a computer house's base around its new construction yard in a multiplayer match: the house takes the yard as its
/// center and spawn cell, forms its computer alliances, and begins building. Runs when the base unit deploys and when a
/// yard stands at the start (StartInMultiplayer.WithConst). The units it already has gather at the base.
/// </summary>
/// <param name="yard">The construction yard just placed.</param>
void HouseClass::Start_Computer_Base(BuildingClass const & yard)
{
	if (Is_Human_Player() || !yard.Class->IsConstructionYard || Session.Type == GAME_NORMAL) {
		return;
	}
	// AISetBaseCenter=no (Phobos) leaves the base where it is for a further yard.
	if (!Rule->PhobosKeys.IsAISetBaseCenter && ConYards.Count() > 1) {
		AUTOTEST_LOG("base center of %s stays with %d yards frame %d\n", Class->Name(), ConYards.Count(), Frame);
		return;
	}
	Cell center = yard.PositionCoord.As_Cell();
	Center = center;
	BaseSpawnCell = center;

	// Computer alliances form before the new base starts, as in gamemd's TryToDeploy.
	Computer_Paranoid();
	Begin_Construction(center);
	IsStarted = true;
	IsAITriggersOn = true;
	IsBaseBuilding = true;
	if (Rule->PhobosGeneral.IsGatheringOnDeploy) {
		Gather_At_Base();
	}
}


/// <summary>
/// Orders the units this house already has to a free place beside its base, as gamemd does when a computer player's
/// base unit deploys (0x50C920). Structures, aircraft and other base units stay where they are.
/// </summary>
void HouseClass::Gather_At_Base(void)
{
	Cell const base = Starting_Cell_Or_Default();
	Cell place = Map.Nearby_Location(base, SPEED_FOOT, -1, MZONE_NORMAL, false, Point2D(4, 4));
	if (place == CELL_NONE || base == CELL_NONE) {
		return;
	}
	place = place + Cell(1, 1);

	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass * const techno = Technos[index];
		if (techno == NULL || techno->House != this || techno->RTTI == RTTI_BUILDING || techno->RTTI == RTTI_AIRCRAFT) {
			continue;
		}
		BuildingTypeClass const * const deployed = techno->TClass->DeploysInto;
		if (deployed != NULL && deployed->IsConstructionYard) {
			continue;
		}
		// A tunneling unit still in production would dig in inside its factory, and the cell it is taken out of underground would list it for good.
		if (techno->IsInLimbo && Locomotion_Class_ID(static_cast<FootClass *>(techno)->Locomotion.get()) == ClassID_TunnelLocomotion) {
			continue;
		}
		techno->Assign_Destination(&Map[place]);
		techno->Assign_Archive_Target(NULL);
		techno->Assign_Mission(MISSION_MOVE);
	}
}


/// <summary>
/// Takes every structure of another house, as a trigger's mind control of a base does. The
/// structures change owner without a capture announcement or an "entered" trigger. Each one keeps
/// the house it came from until Restore_Mind_Controlled_Base returns it.
/// </summary>
/// <param name="target">The house whose structures are taken.</param>
void HouseClass::Mind_Control_Base(HouseClass * target)
{
	for (int index = Buildings.Count() - 1; index >= 0; index--) {
		BuildingClass * building = Buildings[index];
		if (building == NULL || building->House != target) {
			continue;
		}
		building->Change_Owner(this, false, false);
		building->OriginallyOwnedByHouse = target;
		building->MindControlledByHouse = this;
	}
}


/// <summary>
/// Gives back the structures this house took from another through Mind_Control_Base, without a
/// capture announcement.
/// </summary>
/// <param name="target">The house the structures came from.</param>
void HouseClass::Restore_Mind_Controlled_Base(HouseClass * target)
{
	for (int index = Buildings.Count() - 1; index >= 0; index--) {
		BuildingClass * building = Buildings[index];
		if (building == NULL || building->House != this || building->OriginallyOwnedByHouse != target) {
			continue;
		}
		building->Change_Owner(target, false, false);
		building->OriginallyOwnedByHouse = NULL;
		building->MindControlledByHouse = NULL;
	}
}


/***********************************************************************************************
 * HouseClass::Fire_Sale -- Cause all buildings to be sold.                                    *
 *                                                                                             *
 *    This routine will sell back all buildings owned by this house.                           *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  bool; Was a fire sale performed?                                                   *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/23/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
bool HouseClass::Fire_Sale(void)
{
	if (CurBuildings > 0) {
		BuildingClass const * keep = Fire_Sale_Holdout(this);

		for (int index = 0; index < Buildings.Count(); index++) {
			BuildingClass * b = Buildings[index];

			if (b != NULL && b != keep && !b->IsInLimbo && b->House == this && b->Strength > 0) {
				b->Sell_Back(1);
			}
		}
		return(false);
	}
	return(true);
}


/***********************************************************************************************
 * HouseClass::Do_All_To_Hunt -- Send all units to hunt.                                       *
 *                                                                                             *
 *    This routine will cause all combatants of this house to go into hunt mode. The effect of *
 *    this is to throw everything this house has to muster at the enemies of this house.       *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/23/1996 JLB : Created.                                                                 *
 *   10/02/1996 JLB : Handles aircraft too.                                                    *
 *=============================================================================================*/
void HouseClass::All_To_Hunt(void)
{
	/*
	**	As gamemd's IHouse::AllToHunt (0x501400) does, walk the objects from the last to the first. An Insignificant
	**	object that a unit mind controls dies when the house is the computer's. Other soldiers, vehicles and aircraft leave
	**	their team and hunt, and a structure with occupants lets them out to hunt.
	*/
	for (int index = Technos.Count() - 1; index >= 0; index--) {
		TechnoClass * techno = Technos[index];

		if (this != techno->House || !techno->IsDown || techno->IsInLimbo) {
			continue;
		}
		if (techno->MindControlledBy != NULL && techno->TClass->IsInsignificant && !Is_Human_Player()) {
			int damage = techno->TClass->MaxStrength;
			techno->Take_Damage(damage, 0, Rule->C4Warhead, NULL, true, true);
		} else if (techno->Is_Foot()) {
			if (((FootClass *)techno)->Team) ((FootClass *)techno)->Team->Remove(((FootClass *)techno));
			techno->Assign_Mission(MISSION_HUNT);
		} else if (techno->RTTI == RTTI_BUILDING && ((BuildingClass *)techno)->Occupants.Count() > 0) {
			((BuildingClass *)techno)->Eject_Occupants(false, true);
		}
	}

	IsAllToHunt = true;
}


/// <summary>
/// Does the computer play a seat that a mod's co-op or challenge map keeps for a person, on the side of a person? Such a
/// seat may start with no base, and its units can be ones the mission needs.
/// </summary>
bool HouseClass::Is_Coop_Partner(void) const
{
	if (Session.Type == GAME_NORMAL || Is_Human_Player() || Class->IsMultiplayPassive) {
		return(false);
	}
	for (int index = 0; index < Houses.Count(); index++) {
		HouseClass const * person = Houses[index];
		if (person->Is_Human_Player() && !person->IsObserver && Is_Ally(person)) {
			return(Mod_Lobby_Is_Person_Start(SpawnWaypoint));
		}
	}
	return(false);
}


/***********************************************************************************************
 * HouseClass::Is_Allowed_To_Ally -- Determines if this house is allied to make allies.        *
 *                                                                                             *
 *    Use this routine to determine if this house is legally allowed to ally with the          *
 *    house specified. There are many reason why an alliance is not allowed. Typically, this   *
 *    is when there would be no more opponents left to fight or if this house has been         *
 *    defeated.                                                                                *
 *                                                                                             *
 * INPUT:   house -- The house that alliance with is desired.                                  *
 *                                                                                             *
 * OUTPUT:  bool; Is alliance with the house specified prohibited?                             *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/23/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
bool HouseClass::Is_Allowed_To_Ally(HouseClass const * house) const
{
	if (house != NULL) {
		/*
		**	One cannot ally twice with the same house.
		*/
		if (Is_Ally(house)) {
			return(false);
		}
	}

	/*
	**	If the scenario is being set up, then alliances are always
	**	allowed. No further checking is required.
	*/
	if (ScenarioInit) {
		return(true);
	}

	/*
	**	When the house is defeated, it can no longer make alliances.
	*/
	if (IsDefeated) {
		return(false);
	}

	// An observer takes no side.
	if (house != NULL && house->IsObserver) {
		return(false);
	}

	/*
	**	Count the number of active houses in the game as well as the
	**	number of existing allies with this house.
	*/
	int housecount = 0;
	int allycount = 0;
	for (HousesType house2 = HOUSE_FIRST; house2 < Houses.Count(); house2++) {
		HouseClass * hptr = Houses[house2];
		if (!hptr->IsDefeated && !hptr->Class->IsMultiplayPassive) {
			housecount++;
			if (Is_Ally(hptr)) {
				allycount++;
			}
		}
	}

	/*
	**	Alliance is not allowed if there wouldn't be any enemies left to
	**	fight.
	*/
	if (housecount == allycount+1) {
		return(false);
	}

	return(true);
}


/***********************************************************************************************
 * HouseClass::Computer_Paranoid -- Cause the computer players to becom paranoid.              *
 *                                                                                             *
 *    This routine will cause the computer players to become suspicious of the human           *
 *    players and thus the computer players will band together in order to defeat the          *
 *    human players.                                                                           *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/23/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
void HouseClass::Computer_Paranoid(void)
{
	/*
	**	Computer houses change alliances only when the rules allow alliances or the match is
	**	Cooperative, and the game has no team allies (gamemd's HouseClass::AllyAIHouses, 0x501640).
	*/
	if ((!Rule->AlliesAllowed && !MPMode_Is_Cooperative()) || Scen->TeamsPresent) {
		return;
	}

	// They band together against the people. With only spectators there is nobody to fight, and the match would end at once.
	if (Only_Spectators_Watch()) {
		return;
	}

	/*
	**	Loop through every computer controlled house and make allies with all other computer
	**	controlled houses and then make enemies with all other human controlled houses.
	*/
	for (HousesType house = HOUSE_FIRST; house < Houses.Count(); house++) {
		HouseClass * hptr = Houses[house];
		if (hptr != NULL && !hptr->IsDefeated && !hptr->Is_Human_Player()) {
			hptr->IsParanoid = true;

			/*
			**	Break alliance with every human it is allied with and make friends with
			**	any other computer players.
			*/
			for (HousesType house2 = HOUSE_FIRST; house2 < Houses.Count(); house2++) {
				HouseClass * hptr2 = Houses[house2];
				if (hptr2 != NULL && !hptr2->IsDefeated) {
					if (hptr2->Is_Human_Player()) {
						hptr->Make_Enemy(hptr2);
					} else {
						hptr->Make_Ally(hptr2);
					}
				}
			}
		}
	}
}


/***********************************************************************************************
 * HouseClass::Adjust_Power -- Adjust the power value of the house.                            *
 *                                                                                             *
 *    This routine will update the power output value of the house. It will cause any buildgins*
 *    that need to be redrawn to do so.                                                        *
 *                                                                                             *
 * INPUT:   adjust   -- The amount to adjust the power output value.                           *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   11/01/1996 BWG : Created.                                                                 *
 *=============================================================================================*/
void HouseClass::Adjust_Power(int adjust)
{
	if (!GameActive) return;

	Power += adjust;
	Update_Spied_Power_Plants();
}


/***********************************************************************************************
 * HouseClass::Adjust_Drain -- Adjust the power drain value of the house.                      *
 *                                                                                             *
 *    This routine will update the drain value of the house. It will cause any buildings that  *
 *    need to be redraw to do so.                                                              *
 *                                                                                             *
 * INPUT:   adjust   -- The amount to adjust the drain (positive means more drain).            *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   11/01/1996 BWG : Created.                                                                 *
 *=============================================================================================*/
void HouseClass::Adjust_Drain(int adjust)
{
	Drain += adjust;
	Update_Spied_Power_Plants();
}


/***********************************************************************************************
 * HouseClass::Update_Spied_Power_Plants -- Redraw power graphs on spied-upon power plants.    *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   10/11/1996 BWG : Created.                                                                 *
 *=============================================================================================*/
void HouseClass::Update_Spied_Power_Plants(void)
{
	int count = CurrentObject.Count();
	if (count) {
		for (int index = 0; index < count; index++) {
			ObjectClass const * tech = CurrentObject[index];
			if (tech && tech->RTTI==RTTI_BUILDING) {
				BuildingClass *bldg = (BuildingClass *)tech;
				if (!bldg->IsOwnedByPlayer && bldg->Class->Power > 0) {
					if (bldg->SpiedBy[PlayerPtr]) {
						bldg->Mark(MARK_CHANGE);
					}
				}
			}
		}
	}
}


/***********************************************************************************************
 * HouseClass::Find_Cell_In_Zone -- Finds a legal placement cell within the zone.              *
 *                                                                                             *
 *    Use this routine to determine where the specified object should go if it were to go      *
 *    some random (but legal) location within the zone specified.                              *
 *                                                                                             *
 * INPUT:   techno   -- The object that is desirous of going into the zone specified.          *
 *                                                                                             *
 *          zone     -- The zone to find a location within.                                    *
 *                                                                                             *
 * OUTPUT:  Returns with the cell that the specified object could be placed in the zone. If    *
 *          no valid location could be found, then 0 is returned.                              *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   11/01/1996 JLB : Created.                                                                 *
 *   11/04/1996 JLB : Not so strict on zone requirement.                                       *
 *=============================================================================================*/
Cell HouseClass::Find_Cell_In_Zone(TechnoClass const * techno, ZoneType zone) const
{
	return(Cell(0, 0));
}


/// <summary>
/// Rotates a direction back by one 45 degree facing.
/// The position within the facing is preserved, so a direction picked anywhere inside a
/// compass quadrant comes back shifted such that the quadrant is centered upon its
/// compass direction.
/// </summary>
/// <param name="dir">The direction to rotate.</param>
/// <returns>Returns with the direction rotated back one facing.</returns>
static DirType Rotate_Back_One_Facing(DirType const & dir)
{
	int fraction = dir.Facing & ((DIR_STEP_8 << 8) - 1);
	DirType sector(dir);
	DirType back(sector.Snap_To_8().Raw - 1);
	return(DirType(back.Snap_To_8().Facing ^ fraction));
}


/***********************************************************************************************
 * HouseClass::Random_Cell_In_Zone -- Find a (technically) legal cell in the zone specified.   *
 *                                                                                             *
 *    This routine will pick a random cell within the zone specified. The pick will be         *
 *    clipped to the map edge when necessary.                                                  *
 *                                                                                             *
 * INPUT:   zone  -- The zone to pick a cell from.                                             *
 *                                                                                             *
 * OUTPUT:  Returns with a picked cell within the zone. If the entire zone lies outside of the *
 *          map, then a cell in the core zone is returned instead.                             *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   11/04/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
Cell HouseClass::Random_Cell_In_Zone(ZoneType zone) const
{
	Coord coord;
	int maxdist = 0;

	int radius = std::max(3 * CELL_LEPTON, std::min(Radius, 8 * CELL_LEPTON));
	maxdist = radius*2;

	switch (zone) {
		case ZONE_CORE:
			coord = Coord_Scatter(Center, Random_Pick(0, radius), true);
			break;

		/*
		 * Each edge zone picks a raw 16 bit facing, forces it into the matching
		 * compass quadrant, then rotates back 45 degrees so that the quadrant is
		 * centered upon the compass direction (e.g., north covers NW..NE). Each
		 * quadrant clears the top bits that must be zero and sets the ones that
		 * must be one, so north needs no set and west needs no clear.
		 */
		case ZONE_NORTH: {
			int distance = Random_Pick(radius, maxdist);
			DirType dir(Scen->RandomNumber());
			dir.Raw &= ~(DIR_W << 8);
			coord = Move_Coord(Center, Rotate_Back_One_Facing(dir), distance);
			break;
		}

		case ZONE_EAST: {
			int distance = Random_Pick(radius, maxdist);
			DirType dir(Scen->RandomNumber());
			dir.Raw &= ~(DIR_S << 8);
			dir.Raw |= DIR_E << 8;
			coord = Move_Coord(Center, Rotate_Back_One_Facing(dir), distance);
			break;
		}

		case ZONE_SOUTH: {
			int distance = Random_Pick(radius, maxdist);
			DirType dir(Scen->RandomNumber());
			dir.Raw &= ~(DIR_E << 8);
			dir.Raw |= DIR_S << 8;
			coord = Move_Coord(Center, Rotate_Back_One_Facing(dir), distance);
			break;
		}

		case ZONE_WEST: {
			int distance = Random_Pick(radius, maxdist);
			DirType dir(Scen->RandomNumber());
			dir.Raw |= DIR_W << 8;
			coord = Move_Coord(Center, Rotate_Back_One_Facing(dir), distance);
			break;
		}
	}

	/*
	**	Double check that the location is valid and if so, convert it into a cell
	**	number.
	*/
	Cell cell;
	if (coord == COORD_NONE /*|| !Map.In_Radar(coord.As_Cell())*/) {
		if (zone == ZONE_CORE) {

			/*
			**	Finding a cell within the core failed, so just pick the center
			**	cell. This cell is guaranteed to be valid.
			*/
			cell = Center.As_Cell();
		} else {

			/*
			**	If the edge fails, then try to find a cell within the core.
			*/
			cell = Random_Cell_In_Zone(ZONE_CORE);
		}
	} else {
		cell = coord.As_Cell();
	}

	/*
	**	If the randomly picked location is not in the legal map area, then clip it to
	**	the legal map area.
	*/
	if (!Map.In_Local_Radar(cell)) {
		cell = Map.Clip_To_Map(cell);
	}
	return(cell);
}


/// <summary>
/// Makes an ally of the object's owner.
/// This is a convenience for the cases where the house to befriend is known only through one
/// of the objects that belong to it.
/// </summary>
void HouseClass::Make_Ally(ObjectClass * object)
{
	if (object) {
		Make_Ally(object->Owner_HouseClass());
	}
}


/// <summary>
/// Makes an enemy of the object's owner.
/// This is a convenience for the cases where the offending house is known only through one
/// of the objects that belong to it.
/// </summary>
void HouseClass::Make_Enemy(ObjectClass * object)
{
	if (object) {
		Make_Enemy(object->Owner_HouseClass());
	}
}


/// <summary>
/// Places a waypoint at the coordinate specified.
/// The waypoint is appended to the path this house is currently editing. Nothing happens if
/// the cell has already been claimed by another path.
/// </summary>
void HouseClass::Place_Waypoint(Coord const & coord)
{
	if (Can_Place_Waypoint(coord.As_Cell())) {
		Ensure_Path(SelectedPath);
		Paths[SelectedPath]->Add_Waypoint(coord);
	}
}


/// <summary>
/// Selects the waypoint at the coordinate specified.
/// This routine is used by the waypoint plotting controls, and only considers the path this
/// house is currently editing.
/// </summary>
/// <returns>bool; Was a waypoint selected?</returns>
bool HouseClass::Select_Waypoint(Coord const & coord)
{
	Ensure_Path(SelectedPath);
	return(Paths[SelectedPath]->Select_Waypoint(coord));
}


/// <summary>
/// May a waypoint be placed at the cell specified?
/// A cell may hold only one waypoint, although the currently selected path is free to
/// revisit a cell of its own.
/// </summary>
/// <returns>bool; Is the cell free for a waypoint?</returns>
bool HouseClass::Can_Place_Waypoint(Cell const & cell)
{
	for (PathType path = PATH_FIRST; path < PATH_COUNT; path++) {
		Ensure_Path(path);
		for (int index = 0; index < Paths[path]->Waypoint_Count(); index++) {
			WaypointClass * wp = Paths[path]->Get_Waypoint(index);
			if (wp->Location.As_Cell() == cell && path != SelectedPath) {
				return(false);
			}
		}
	}
	return(true);
}


/// <summary>
/// Fetches the waypoint located at the cell specified.
/// This routine is used by the waypoint plotting controls to determine what it is that the
/// player just clicked on.
/// </summary>
/// <returns>Returns with a pointer to the waypoint found. Otherwise, NULL is
/// returned.</returns>
WaypointClass * HouseClass::Waypoint_At(Cell const & cell)
{
	for (PathType path = PATH_FIRST; path < PATH_COUNT; path++) {
		Ensure_Path(path);
		for (int index = 0; index < Paths[path]->Waypoint_Count(); index++) {
			WaypointClass * waypt = Paths[path]->Get_Waypoint(index);
			if (waypt->Location.As_Cell() == cell) {
				return(waypt);
			}
		}
	}
	return(NULL);
}


/// <summary>
/// Fetches the path that a waypoint belongs to.
/// This routine is used when a waypoint object is in hand but its place among the house's
/// waypoint paths is not known -- the display code needs both in order to label it.
/// </summary>
/// <param name="waypt">The waypoint to look up.</param>
/// <param name="xpath">Reference to fill in with the path that owns the waypoint.</param>
/// <param name="waypt_id">Reference to fill in with the waypoint's position along that
/// path.</param>
/// <returns>bool; Was the waypoint found on one of the paths?</returns>
bool HouseClass::Fetch_Waypoint_Data(WaypointClass * waypt, PathType & xpath, char & waypt_id)
{
	for (PathType path = PATH_FIRST; path < PATH_COUNT; path++) {
		Ensure_Path(path);
		for (int index = 0; index < Paths[path]->Waypoint_Count(); index++) {
			if (Paths[path]->Get_Waypoint(index) == waypt) {
				xpath = path;
				waypt_id = index;
				return(true);
			}
		}
	}
	xpath = PATH_NONE;
	waypt_id = 0;
	return(false);
}


/// <summary>
/// Stops tracking an object as one of this house's active possessions.
/// This routine is called when an object leaves this house's control. A building also takes
/// its power drain and storage capacity with it, and the tiberium it was holding is banked
/// rather than lost when the building was taken by capture.
/// </summary>
/// <param name="techno">The object to stop tracking.</param>
/// <param name="bycapture">Was this object lost to a capture?</param>
void HouseClass::Tracking_Active_Remove(TechnoClass * techno, bool bycapture)
{
	// An object in limbo was never counted as active (HouseClass::RegisterLoss, 0x5025F0 runs only out of limbo).
	if (techno->IsInLimbo) return;

	TechnoTypeClass const * ttype = techno->TClass;
	RecalcPower = RecalcPower || Rule->UnitDefault.General.IsUnitPowerCounted;
	if (ttype->IsResourceGatherer) {
		CountResourceGatherers--;
	}
	if (ttype->IsResourceDestination) {
		CountResourceDestinations--;
	}

	bool const scored = !ttype->IsDontScore;

	switch (techno->Fetch_RTTI()) {
		case RTTI_BUILDING: {
			BuildingClass * const bptr = static_cast<BuildingClass *>(techno);
			if (scored) {
				ABQuantity.Decrement(ttype->Fetch_Heap_ID());
			}

			RecalcPower = true;
			Capacity -= bptr->Class->Capacity;
			if (bycapture) {
				StorageClass *storage = &bptr->Storage;
				int i = storage->First_Used_Slot();
				while (i != -1) {
					int amount = storage->Decrease_Amount(0x7FFFFFFF, i);
					Harvested(amount, TiberiumType(i));
					i = storage->First_Used_Slot();
				}
			} else {
				Tiberium -= bptr->Storage;
			}
			break;
		}

		case RTTI_AIRCRAFT:
			if (scored) {
				AAQuantity.Decrement(ttype->Fetch_Heap_ID());
			}
			break;

		case RTTI_INFANTRY:
			if (scored) {
				AIQuantity.Decrement(ttype->Fetch_Heap_ID());
			}
			break;

		case RTTI_UNIT:
			// Unlike the other types, a unit with DontScore is not subtracted here, though it was added on entry (see Tracking_Active_Add).
			if (scored) {
				AUQuantity.Decrement(ttype->Fetch_Heap_ID());
			}
			break;
	}
}


/// <summary>
/// Begins tracking an object as one of this house's active possessions.
/// This routine is called when an object comes under this house's control. A building also
/// hands over its power drain, its storage capacity, and whatever tiberium it is holding.
/// </summary>
/// <param name="techno">The object to begin tracking.</param>
void HouseClass::Tracking_Active_Add(TechnoClass * techno, bool bycapture)
{
	// An object in limbo is not active until it leaves limbo (HouseClass::RegisterGain, 0x502A80 runs only out of limbo).
	if (techno->IsInLimbo) return;

	TechnoTypeClass const * ttype = techno->TClass;
	RecalcPower = RecalcPower || Rule->UnitDefault.General.IsUnitPowerCounted;
	if (ttype->IsResourceGatherer) {
		CountResourceGatherers++;
	}
	if (ttype->IsResourceDestination) {
		CountResourceDestinations++;
	}
	bool const scored = !ttype->IsDontScore;

	switch (techno->Fetch_RTTI()) {
		case RTTI_BUILDING: {
			if (scored) {
				ABQuantity.Increment(ttype->Fetch_Heap_ID());
			}
			BuildingClass * const bptr = static_cast<BuildingClass *>(techno);
			// BuildingClass::Place (0x445F80) rechecks power and radar for the house a structure is given to.
			RecalcPower = true;
			RecalcRadar = true;
			Adjust_Drain(bptr->Power_Drain());
			Capacity += bptr->Class->Capacity;
			Tiberium += techno->Storage;
			break;
		}

		case RTTI_AIRCRAFT:
			if (scored) {
				AAQuantity.Increment(ttype->Fetch_Heap_ID());
			}
			break;

		case RTTI_INFANTRY:
			// A technician is not counted as active (RegisterGain checks InfantryClass::Technician).
			if (!((InfantryClass *)techno)->IsTechnician && scored) {
				AIQuantity.Increment(ttype->Fetch_Heap_ID());
			}
			break;

		case RTTI_UNIT:
			// Every unit is counted as active, DontScore or not (RegisterGain has no DontScore check for units).
			AUQuantity.Increment(ttype->Fetch_Heap_ID());
			break;
	}
}


/***********************************************************************************************
 * HouseClass::As_Pointer -- Converts a house number into a house object pointer.              *
 *                                                                                             *
 *    Use this routine to convert a house number into the house pointer that it represents.    *
 *    A simple index into the Houses template array is not sufficient, since the array order   *
 *    is arbitrary. An actual scan through the house object is required in order to find the   *
 *    house object desired.                                                                    *
 *                                                                                             *
 * INPUT:   house -- The house type number to look up.                                         *
 *                                                                                             *
 * OUTPUT:  Returns with a pointer to the house object that the house number represents.       *
 *                                                                                             *
 * WARNINGS:   A map may name a country that no house is called after. The first house that    *
 *             plays that country then answers for it.                                         *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   01/23/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
HouseClass * House_From_HousesType(HousesType house)
{
	int spawn_waypoint = Spawn_House_Waypoint(house, HouseTypes.Count());
	if (spawn_waypoint != -1) {
		return(House_At(spawn_waypoint));
	}

	for (int index = 0; index < Houses.Count(); index++) {
		HouseClass * housep = Houses[index];
		if (housep->Class->House == house) {
			return(housep);
		}
	}
	for (int index = 0; index < Houses.Count(); index++) {
		HouseClass * housep = Houses[index];
		if (house != HOUSE_NONE && housep->Class->ParentCountry == house) {
			return(housep);
		}
	}
	return(NULL);
}


/// <summary>
/// Takes an infantry soldier out of this house's owned infantry count as it goes into an
/// InfantryAbsorb structure. Other objects are not changed.
/// </summary>
/// <param name="techno">The object that entered the absorber.</param>
void HouseClass::Tracking_Absorb(TechnoClass * techno)
{
	if (techno->RTTI == RTTI_INFANTRY) {
		Uncount_Owned_Infantry(techno, CurInfantry);
	}
}


/// <summary>
/// Counts an infantry soldier again once an InfantryAbsorb structure has put it back on the map.
/// Insignificant and DontScore types are never counted, as in Tracking_Add.
/// </summary>
/// <param name="techno">The object that was released.</param>
void HouseClass::Tracking_Release(TechnoClass * techno)
{
	if (techno->RTTI != RTTI_INFANTRY) return;
	if (!Is_Scored(techno)) return;
	Count_Owned_Infantry(techno, CurInfantry);
}


/// <summary>
/// Moves deployed vehicles larger than one cell, such as a Slave Miner, from each house's unit count to its structure count
/// when the save comes from a build that counted them as units (Beta 36.3 and earlier). Other saves are left as they are.
/// </summary>
void HouseClass::Post_Load_Game(void)
{
	for (int index = 0; index < Houses.Count(); index++) {
		HouseClass * house = Houses[index];
		int structures = 0;
		int deployed = 0;
		for (int i = 0; i < Buildings.Count(); i++) {
			BuildingClass const * b = Buildings[i];
			if (b->House != house || !Is_Scored(b) || b->Considered_Vehicle()) continue;
			structures++;
			if (b->Class->UndeploysInto != NULL && !b->Class->IsConstructionYard) {
				deployed++;
			}
		}
		if (deployed > 0 && house->CurBuildings == structures - deployed) {
			house->CurBuildings += deployed;
			house->CurUnits -= deployed;
		}
	}
}


/// <summary>
/// Fetches the house starting at a numbered start position.
/// </summary>
/// <returns>The house holding that position, or NULL while nobody does. An observer or a
/// passive house never holds one.</returns>
HouseClass * House_At(int spawn_waypoint)
{
	if (spawn_waypoint < 0) {
		return(NULL);
	}

	for (int index = 0; index < Houses.Count(); index++) {
		HouseClass * housep = Houses[index];
		if (housep->SpawnWaypoint == spawn_waypoint && !housep->IsObserver && !housep->Class->IsMultiplayPassive) {
			return(housep);
		}
	}
	return(NULL);
}


/// <summary>
/// Writes one log line for a scenario house name that resolves to no live house. The scenario
/// keeps loading and treats the name as before; the line shows where the map names it.
/// </summary>
/// <param name="section">The scenario section that holds the key.</param>
/// <param name="key">The key, or the key and its role, that names the house.</param>
/// <param name="name">The name that resolved to nothing.</param>
void Log_Unresolved_House(char const * section, char const * key, char const * name)
{
	DebugString("[%s] %s names %s, which is no house of this scenario\n", section, key, name);
}


/// <summary>
/// Fetches the live house a scenario names as an owner: a country somebody is playing, or
/// whoever starts at the position a spawn house name refers to.
/// </summary>
/// <returns>The house, or NULL when nobody in the session answers to the name.</returns>
HouseClass * House_From_Name(char const * name)
{
	int spawn_waypoint = Spawn_House_Waypoint(name);
	if (spawn_waypoint != -1) {
		return(House_At(spawn_waypoint));
	}
	return(House_From_HousesType(HouseTypeClass::From_Name(name)));
}


HouseClass * Civilian_House(void)
{
	SideType const civilian = SideClass::From_Name("Civilian");
	for (int index = 0; index < Houses.Count(); index++) {
		if (Houses[index]->Class->Side == civilian) {
			return(Houses[index]);
		}
	}
	return(NULL);
}


/// <summary>
/// Fetches the house that receives an object a scenario places on the map. Outside a campaign
/// a country owner names only a passive house, such as Neutral, and never a player playing
/// that country, as in Yuri's Revenge; a spawn house still names the player at its position.
/// </summary>
/// <returns>The house, or NULL when the object is not to be created.</returns>
HouseClass * Placed_Object_House(char const * name)
{
	HouseClass * house = House_From_Name(name);
	if (house != NULL && Session.Type != GAME_NORMAL && Spawn_House_Waypoint(name) == -1 && !house->Class->IsMultiplayPassive) {
		return(NULL);
	}
	return(house);
}


/// <summary>
/// Does a house parameter select this house? A spawn house selects the one house at that
/// position, while a country selects every house playing it, a house of a map's own included.
/// </summary>
bool House_Matches(HouseClass const * house, HousesType selector)
{
	if (house == NULL) {
		return(false);
	}
	int spawn_waypoint = Spawn_House_Waypoint(selector, HouseTypes.Count());
	if (spawn_waypoint != -1) {
		return(House_At(spawn_waypoint) == house);
	}
	/*
	**	A house a map names by section, such as "Player House", is a type of its own that stands on the
	**	country it plays, which is what the map's triggers mean by the number or name of that country.
	*/
	return(house->Class->House == selector || (selector != HOUSE_NONE && house->Class->ParentCountry == selector));
}


/// <summary>
/// Adds this house's state to the game checksum.
/// This routine serves the multiplayer sync checker, which compares each machine's checksum
/// in order to detect when the simulations have drifted apart.
/// </summary>
/// <param name="crc">The checksum engine to submit the house data to.</param>
void HouseClass::Compute_CRC(CRCEngine & crc) const
{
	BASECLASS::Compute_CRC(crc);
	crc(Difficulty);
	crc(Class->House);
	crc(FirepowerBias);
	crc(GroundspeedBias);
	crc(AirspeedBias);
	crc(ArmorBias);
	crc(ROFBias);
	crc(CostBias);
	crc(BuildSpeedBias);
	crc(RepairDelay);
	crc(BuildDelay);
	crc(IsHuman);
	crc(IsStarted);
	crc(IsAlerted);
	crc(IsAITriggersOn);
	crc(IsDefeated);
	crc(IsObserver);
	crc(IQ);
	crc(State);
	crc(Blockage);
	crc((int)RepairTimer);
	crc((int)AlertTime);
	crc((int)BorrowedTime);
	crc(CurUnits);
	crc(CurBuildings);
	crc(CurInfantry);
	crc(CurAircraft);
	crc((int)Credits);
	crc((int)Capacity);
	crc(AircraftFactories);
	crc(InfantryFactories);
	crc(UnitFactories);
	crc(BuildingFactories);
	crc(NavalFactories);
	crc(Power);
	crc(Drain);
	crc(WhoLastHurtMe);
	crc(Enemy);
	crc((int)Base_Edge);
	crc((int)OwnCountry);
	crc(CountResourceGatherers);
	crc(CountResourceDestinations);
	crc(PreferredDefensiveCell.X);
	crc(PreferredDefensiveCell.Y);
	crc(PreferredDefensiveCell2.X);
	crc(PreferredDefensiveCell2.Y);
	crc(PreferredDefensiveCellStartTime);
	crc(BaseSpawnCell.X);
	crc(BaseSpawnCell.Y);
	Allies.Compute_CRC(crc);
	Base.Compute_CRC(crc);
	if (AdvancedAI != nullptr) {
		crc(static_cast<int>(PlayStyle));
		AdvancedAI->Compute_CRC(crc);
	}
}


/// <summary>
/// Loads this house from the data stream.
/// The super weapons belong to the session that created this house rather than to the
/// record, so they are disposed of before the saved members are read over the top of them.
/// </summary>
/// <param name="stream">The stream to read the house from.</param>
/// <returns>bool; Was the record read whole?</returns>
bool HouseClass::Load(SaveStreamClass & stream)
{
	while (SuperWeapon.Count()) {
		delete SuperWeapon[0];
		SuperWeapon.Delete_Index(0);
	}

	if (!Load_Members(stream)) {
		return(false);
	}

	// The scheme index belongs to the session that wrote the save, so a custom color is looked up again here.
	if (CustomColor != 0) {
		Scheme = Custom_Color_Scheme_Index(CustomColor);
		Initialize_Radar_Color();
	} else if (Scheme >= ColorSchemes.Count()) {
		// Saves before COMPUTER_AI_REVISION hold no color for a built scheme, only the shade the radar shows.
		Scheme = Custom_Color_Scheme_Index(Player_Color_From_RGB(RemapColorRGB));
	}

	return(true);
}


/// <summary>
/// Lists the members this house carries.
/// </summary>
/// <param name="stream">The stream carrying the members.</param>
void HouseClass::Serialize(SaveStreamClass & stream)
{
	BASECLASS::Serialize(stream);

	stream.Serialize(HeapID);
	stream.Serialize(Class);
	stream.Serialize(HouseTags);
	stream.Serialize(ConYards);
	stream.Serialize(SecretLabs);
	stream.Serialize(TunnelCargo);
	stream.Serialize(Difficulty);
	stream.Serialize(FirepowerBias);
	stream.Serialize(GroundspeedBias);
	stream.Serialize(AirspeedBias);
	stream.Serialize(ArmorBias);
	stream.Serialize(ROFBias);
	stream.Serialize(CostBias);
	stream.Serialize(BuildSpeedBias);
	stream.Serialize(RepairDelay);
	stream.Serialize(BuildDelay);
	stream.Serialize(Control);
	stream.Serialize(ProductionMode);
	stream.Serialize(ActLike);
	stream.Serialize(OwnCountry);
	stream.Serialize(IsHuman);
	stream.Serialize(IsPlayerControl);
	stream.Serialize(IsStarted);
	stream.Serialize(IsNavalPlaceable);
	stream.Serialize(IsSide0TechStolen);
	stream.Serialize(IsSide1TechStolen);
	stream.Serialize(IsSide2TechStolen);
	stream.Serialize(ReversedTypes);
	stream.Serialize(FactoryPlans);
	stream.Serialize(IsBarracksInfiltrated);
	stream.Serialize(IsWarFactoryInfiltrated);
	stream.Serialize(IsNavalSpied);
	stream.Serialize(IsAircraftSpied);
	stream.Serialize(IsBuildingSpied);
	stream.Serialize(StolenTechs);
	stream.Serialize(PowerBlackout);
	stream.Serialize(IsPowerBlackout);
	stream.Serialize(CombatAlertTimer.Start);
	stream.Serialize(CombatAlertTimer.Length);
	stream.Serialize(PoweredUnitCenters);
	stream.Serialize(CountResourceGatherers);
	stream.Serialize(CountResourceDestinations);
	stream.Serialize(RadarBlackout);
	stream.Serialize(IsRadarBlackout);
	stream.Serialize(IsAlerted);
	stream.Serialize(IsAITriggersOn);
	stream.Serialize(IsBaseBuilding);
	stream.Serialize(IsDiscovered);
	stream.Serialize(IsDefeated);
	stream.Serialize(IsObserver);
	stream.Serialize(IsToDie);
	stream.Serialize(IsToWin);
	stream.Serialize(IsToLose);
	stream.Serialize(IsCivEvacuated);
	stream.Serialize(FirestormDefenseActivated);
	stream.Serialize(IsFirestormFromTrigger);
	stream.Serialize(IsThreatRatingNodeActive);
	stream.Serialize(IsRecalcNeeded);
	stream.Serialize(IPAddress);
	stream.Serialize(SquadID);
	stream.Serialize(LostConnection);
	stream.Serialize(SelectedPath);
	stream.Serialize(Paths);
	stream.Serialize(IsVisionary);
	stream.Serialize(IsSpySatActive);
	stream.Serialize(IsTiberiumShort);
	stream.Serialize(IsSpied);
	stream.Serialize(IsThieved);
	stream.Serialize(DidRepair);
	stream.Serialize(IsBuiltSomething);
	stream.Serialize(IsResigner);
	stream.Serialize(IsGiverUpper);
	stream.Serialize(IsAllToHunt);
	stream.Serialize(IsParanoid);
	stream.Serialize(IsToLook);
	stream.Serialize(IQ);
	stream.Serialize(State);
	stream.Serialize(SuperWeapon);
	stream.Serialize(JustBuiltStructure);
	stream.Serialize(JustBuiltInfantry);
	stream.Serialize(JustBuiltUnit);
	stream.Serialize(JustBuiltAircraft);
	stream.Serialize(Blockage);
	stream.Serialize(RepairTimer);
	stream.Serialize(AlertTime);
	stream.Serialize(BorrowedTime);
	stream.Serialize(CreditsSpent);
	stream.Serialize(HarvestedCredits);
	stream.Serialize(StolenBuildingsCredits);
	stream.Serialize(CurUnits);
	stream.Serialize(CurBuildings);
	stream.Serialize(CurInfantry);
	stream.Serialize(CurAircraft);
	stream.Serialize(Tiberium);
	stream.Serialize(Credits);
	stream.Serialize(Capacity);
	stream.Serialize(Weed);
	stream.Serialize(field_1BC);
	// AircraftTotals -- internet game tallies owned by this house, built by the constructor.
	// InfantryTotals
	// UnitTotals
	// BuildingTotals
	// DestroyedAircraft
	// DestroyedInfantry
	// DestroyedUnits
	// DestroyedBuildings
	// CapturedBuildings
	// TotalCrates
	stream.Serialize(AircraftFactories);
	stream.Serialize(InfantryFactories);
	stream.Serialize(UnitFactories);
	stream.Serialize(BuildingFactories);
	stream.Serialize(NavalFactories);
	stream.Serialize(Power);
	stream.Serialize(Drain);
	stream.Serialize(AuxiliaryPower);
	stream.Serialize(AircraftFactory);
	stream.Serialize(InfantryFactory);
	stream.Serialize(UnitFactory);
	stream.Serialize(BuildingFactory);
	stream.Serialize(DefenseFactory);
	stream.Serialize(ShipFactory);
	stream.Serialize(FlagLocation);
	stream.Serialize(FlagHome);
	Serialize_House_Counts(stream, UnitsKilled);
	stream.Serialize(UnitsLost);
	Serialize_House_Counts(stream, BuildingsKilled);
	stream.Serialize(BuildingsLost);
	stream.Serialize(WhoLastHurtMe);
	stream.Serialize(Center);
	stream.Serialize(Radius);
	stream.Serialize(ZoneInfo);
	stream.Serialize(LATime);
	stream.Serialize(LAEnemy);
	stream.Serialize(ToCapture);
	stream.Serialize(RadarSpied);
	stream.Serialize(UnitsRevealedTo);
	stream.Serialize(KeptRevealedTo);
	stream.Serialize(PointTotal);
	stream.Serialize(PreferredTarget);
	stream.Serialize(PreferredTargetCell);
	stream.Serialize(PreferredDefensiveCell);
	stream.Serialize(PreferredDefensiveCell2);
	stream.Serialize(PreferredDefensiveCellStartTime);
	stream.Serialize(CenterOverride);
	stream.Serialize(BaseSpawnCell);
	stream.Serialize(Base_Edge);
	stream.Serialize(StartingObjects);
	stream.Serialize(BQuantity);
	stream.Serialize(UQuantity);
	stream.Serialize(IQuantity);
	stream.Serialize(AQuantity);
	stream.Serialize(ABQuantity);
	stream.Serialize(AUQuantity);
	stream.Serialize(AIQuantity);
	stream.Serialize(AAQuantity);
	stream.Serialize(PBQuantity);
	stream.Serialize(PUQuantity);
	stream.Serialize(PIQuantity);
	stream.Serialize(PAQuantity);
	stream.Serialize(OwnedBQuantity);
	stream.Serialize(OwnedUQuantity);
	stream.Serialize(OwnedIQuantity);
	stream.Serialize(OwnedAQuantity);
	stream.Serialize(Attack);
	stream.Serialize(Enemy);
	stream.Serialize(AngerNodes);
	stream.Serialize(ScoutNodes);
	stream.Serialize(AITimer);
	stream.Serialize(PickEnemyTimer);
	stream.Serialize(BuildStructure);
	stream.Serialize(BuildUnit);
	stream.Serialize(BuildInfantry);
	stream.Serialize(BuildAircraft);
	stream.Serialize(RatioAITriggerTeam);
	stream.Serialize(RatioTeamAircraft);
	stream.Serialize(RatioTeamInfantry);
	stream.Serialize(RatioTeamUnits);
	stream.Serialize(BaseDefenseTeamCount);
	stream.Serialize(DropshipLoadouts);
	stream.Serialize(CurrentDropship);
	stream.Serialize(HasCloakGenerator);
	stream.Serialize(RemapColorRGB);
	stream.Serialize(Base);
	stream.Serialize(RecalcPower);
	stream.Serialize(RecalcRadar);
	stream.Serialize(EMPDest);
	stream.Serialize(NukeDest);
	stream.Serialize(Allies);
	stream.Serialize(DamageTime);
	stream.Serialize(Degrades);
	stream.Serialize(TeamTime);
	if (stream.Revision() >= COMPUTER_AI_REVISION) {
		stream.Serialize(TeamDelay);
		stream.Serialize(RepairBaseNodes);
		stream.Serialize(ForcedEnemy);
		stream.Serialize(EnemyOnlyMode);
		stream.Serialize(RadarMode);
	}
	stream.Serialize(TriggerTime);
	stream.Serialize(SpeakPowerDelay);
	stream.Serialize(SpeakMoneyDelay);
	stream.Serialize(SpeakMaxedDelay);

	// BuildChoice -- a scratch list shared by every house rather than owned by one.
	stream.Serialize(Regions);
	stream.Serialize(IniName);
	stream.Serialize(Scheme);
	stream.Serialize(CustomColor);
	// BaseAreaMap -- points at a defense grid that only exists while a base defense is being
	// placed.
	stream.Serialize(field_10E20);
	stream.Serialize(field_10E28);
	stream.Serialize(DefenseCostMultiplier);
	stream.Serialize(field_10E38);
	stream.Serialize(EnemyArmorForcePrediction);
	stream.Serialize(EnemyAirForcePrediction);
	stream.Serialize(EnemyInfantryForcePrediction);
	stream.Serialize(PowerSurplus);
	stream.Serialize(SpawnWaypoint);
	stream.Serialize(IsLowPowerAnnounced);
	if (stream.Revision() >= COMPUTER_AI_REVISION) {
		// The lobby's added colors are drawn in schemes the session builds, which another session numbers otherwise or lacks.
		unsigned int built_color = Custom_Color_Of_Scheme(Scheme);
		stream.Serialize(built_color);
		if (stream.Is_Loading() && built_color != 0) {
			Scheme = Custom_Color_Scheme_Index(built_color);
		}
		stream.Serialize(ComputerAI);
		stream.Serialize(PlayStyle);
		if (stream.Is_Loading()) {
			ComputerAI = Computer_AI_From_Number(static_cast<int>(ComputerAI));
			PlayStyle = Play_Style_From_Number(static_cast<int>(PlayStyle));
		}
		RecentEnemyForce.Serialize(stream);
		for (ForceKindsType & losses : RecentBaseLosses) {
			losses.Serialize(stream);
		}
		bool advanced = AdvancedAI != nullptr;
		stream.Serialize(advanced);
		if (advanced) {
			if (AdvancedAI == nullptr) {
				AdvancedAI = std::make_unique<AdvancedAIClass>(*this);
			}
			stream.Serialize(*AdvancedAI);
		}
	} else {
		ComputerAI = ComputerAIType::CLASSIC;
		PlayStyle = PlayStyleType::BALANCED;
		RecentEnemyForce = EnemyForceType();
		RecentBaseLosses = {};
	}
	if (stream.Revision() >= PHOBOS_KEYS_REVISION) {
		stream.Serialize(SuperWeaponTimer);
		stream.Serialize(FireSaleFrame);
		stream.Serialize(IsAutoRepair);
	}
}


ClassID HouseClass::Class_ID(void) const
{
	return(ClassID_HouseClass);
}


/// <summary>
/// Fetches a waypoint path, creating it if need be.
/// This routine is used by the waypoint plotting code, which should never have to trouble
/// itself over whether the path object exists yet.
/// </summary>
/// <param name="path">The path to fetch.</param>
/// <returns>Returns with a pointer to the waypoint path. It is never NULL.</returns>
WaypointPathClass * HouseClass::Ensure_Path(PathType path)
{
	WaypointPathClass *wp = Paths[path];
	if (wp == NULL) {
		wp = new WaypointPathClass(path);
		Paths[path] = wp;
	}
	return(wp);
}


/// <summary>
/// Finds the first super weapon this house owns whose Type is the given one.
/// </summary>
/// <returns>The index into SuperWeapon, or -1 when the house owns none of that type.</returns>
int HouseClass::First_Super_Index(SuperWeaponType type) const
{
	for (int index = 0; index < SuperWeapon.Count(); index++) {
		SuperClass const * super = SuperWeapon[index];
		if (super != NULL && super->Class != NULL && super->Class->Type == type) {
			return(index);
		}
	}
	return(-1);
}


/// <summary>
/// Raises this house's firestorm wall.
/// Every firestorm wall this house owns is switched on and the map zones are recalculated,
/// since the raised wall now bars movement through the cells it stands in.
/// </summary>
void HouseClass::Activate_Firestorm(void)
{
	IsFirestormFromTrigger = false;
	if (!FirestormDefenseActivated) {
		DynamicVectorClass<Cell> cells;
		FirestormDefenseActivated = true;
		for (int i = Buildings.Count() - 1; i >= 0; i--) {
			BuildingClass * b = Buildings[i];
			if (b->Class->IsFirestormWall && b->House == this) {
				b->Update_FS_Wall_State();
				cells.Add(b->Center_Coord().As_Cell());
			}
		}
		Map.Zone_Reset();
		Map.Recalc_Cells_In_List(cells);
	}
}


/// <summary>
/// Lowers this house's firestorm wall.
/// Every firestorm wall this house owns is switched off and the map zones are recalculated,
/// since those cells may be walked through once more. The player is told that the defense
/// has gone offline.
/// </summary>
void HouseClass::Deactivate_Firestorm(void)
{
	IsFirestormFromTrigger = false;
	if (FirestormDefenseActivated) {
		FirestormDefenseActivated = false;
		DynamicVectorClass<Cell> cells;
		for (int i = Buildings.Count() - 1; i >= 0; i--) {
			BuildingClass * b = Buildings[i];
			if (b->Class->IsFirestormWall && b->House == this) {
				b->Update_FS_Wall_State();
				cells.Add(b->Center_Coord().As_Cell());
			}
		}
		Map.Zone_Reset();
		Map.Recalc_Cells_In_List(cells);
		if (Is_Player_Control()) {
			Speak(VOX_FIRESTORM_DEFENSE_OFFLINE);
		}
	}
}


/// <summary>
/// Handles the loss of a firestorm generator.
/// This routine is called when one of the house's firestorm generators goes away. Should it
/// have been the last working one, the firestorm super weapon is discharged, so that the
/// wall cannot be raised again until a generator is rebuilt and the weapon recharged.
/// </summary>
void HouseClass::Lost_Firestorm_Generator(void)
{
	if (FirestormDefenseActivated) {
		for (int i = Buildings.Count() - 1; i >= 0; i--) {
			BuildingClass * b = Buildings[i];
			if (b->Class == Rule->GDIFirestormGenerator && b->House == this && b->IsOn && !b->IsInLimbo &&
				b->Mission != MISSION_DECONSTRUCTION && b->Mission != MISSION_CONSTRUCTION) {

				return;
			}
		}
		SuperClass * firestorm = Find_Super(SUPER_FIRESTORM);
		if (firestorm != NULL) {
			firestorm->Discharged(this == PlayerPtr, Cell(0, 0));
		}
	}
}


/// <summary>
/// Adds to the anger this house feels toward another house.
/// Anger builds up as a rival makes a nuisance of itself, and the house declares whichever
/// surviving non-ally it is angriest at to be its enemy. Pass a negative level to take some
/// of that anger back off again.
/// </summary>
/// <param name="level">The amount of anger to add, which may be negative.</param>
/// <param name="house">The house that the anger is directed at.</param>
void HouseClass::Add_Anger(int level, HouseClass const * house)
{
	for (int i = 0; i < AngerNodes.Count(); i++) {
		if (AngerNodes[i].House == house) {
			AngerNodes[i].Level += level;
		}
	}
	Pick_Enemy_By_Anger();
}


/// <summary>
/// Declares the surviving non-ally this house is angriest at to be its enemy, unless a trigger action forced one.
/// </summary>
void HouseClass::Pick_Enemy_By_Anger(void)
{
	if (ForcedEnemy != NO_FORCED_ENEMY) {
		Enemy = ForcedEnemy == NEVER_AN_ENEMY ? HOUSE_NONE : (HousesType)ForcedEnemy;
		return;
	}

	int maxanger = 0;
	HouseClass * mostangry = NULL;

	for (int i = 0; i < AngerNodes.Count(); i++) {
		HouseClass * enemy = AngerNodes[i].House;
		if (AngerNodes[i].Level > maxanger && !enemy->IsDefeated) {
			if (!Is_Ally(enemy)) {
				maxanger = AngerNodes[i].Level;
				mostangry = AngerNodes[i].House;
			}
		}
	}

	// The advanced computer player settles by what it knows who its main enemy is.
	if (Runs_Advanced_AI()) {
		return;
	}
	if (mostangry != NULL) {
		Enemy = mostangry->HeapID;
	} else {
		Enemy = HOUSE_NONE;
	}

}


/// <summary>
/// Sets the enemy this house keeps whatever its anger says, or gives the choice back to the anger.
/// </summary>
/// <param name="enemy">The heap ID of a house, NO_FORCED_ENEMY or NEVER_AN_ENEMY.</param>
void HouseClass::Force_Enemy(int enemy)
{
	if (ForcedEnemy != enemy) {
		ForcedEnemy = enemy;
		Pick_Enemy_By_Anger();
	}
}


/// <summary>
/// The frames between two teams of this house: those a trigger action set, or the TeamDelays of its difficulty.
/// </summary>
int HouseClass::Frames_Between_Teams(void) const
{
	if (TeamDelay >= 0) {
		return(TeamDelay);
	}
	int const dynamic = Dynamic_Team_Delay();
	return(dynamic > 0 ? dynamic : Rule->TeamDelays[Difficulty]);
}


/// <summary>
/// The frames between two teams that TeamDelays.Count (Phobos) gives for the players of this match, or 0 when TeamDelays holds.
/// A map whose header has fewer than two start positions, and a campaign mission, keep TeamDelays.
/// </summary>
int HouseClass::Dynamic_Team_Delay(void) const
{
	using Keys = PhobosGeneralKeys;
	Keys const & keys = Rule->PhobosGeneral;
	if (keys.TeamDelaysCounted == Keys::TEAM_DELAY_NONE || Session.Type == GAME_NORMAL || Scen->Phobos.StartingPoints < 2) {
		return(0);
	}

	int players = Scen->Phobos.StartingPoints;
	if (keys.TeamDelaysCounted != Keys::TEAM_DELAY_STARTING_POINT) {
		Keys::TeamDelayKind const kind = keys.TeamDelaysCounted;
		bool const is_alive = kind == Keys::TEAM_DELAY_ALIVE_COUNT || kind == Keys::TEAM_DELAY_ALIVE_ALLIES || kind == Keys::TEAM_DELAY_ALIVE_ENEMIES;
		bool const is_ally = kind == Keys::TEAM_DELAY_ALLIES || kind == Keys::TEAM_DELAY_ALIVE_ALLIES;
		bool const is_enemy = kind == Keys::TEAM_DELAY_ENEMIES || kind == Keys::TEAM_DELAY_ALIVE_ENEMIES;
		players = 0;
		for (int index = 0; index < Houses.Count(); index++) {
			HouseClass const * house = Houses[index];
			if ((!is_alive || !house->IsDefeated) && !house->IsObserver && !house->Class->IsMultiplayPassive
				&& (!is_ally || (house != this && Is_Ally(house))) && (!is_enemy || !Is_Ally(house))) {
				players++;
			}
		}
	}
	return(keys.Team_Delay(players, Difficulty));
}


/// <summary>
/// Tells whether this computer house repairs the structures it builds or receives during a campaign mission (Phobos
/// RepairBaseNodes): its own answer for the chosen difficulty, or the one in [Basic]. The original game never repairs them.
/// </summary>
bool HouseClass::Is_Repairing_Base_Nodes(void) const
{
	return(PhobosRules::Set_Or(RepairBaseNodes[Scen->Difficulty], Rule->IsRepairBaseNodes));
}


/// <summary>
/// Sets the frames between two teams of this house, or gives the choice back to the rules with -1. A wait that is longer
/// than that is cut short.
/// </summary>
void HouseClass::Set_Frames_Between_Teams(int frames)
{
	TeamDelay = std::max(frames, -1);
	int const delay = TeamDelay >= 0 ? TeamDelay : Rule->TeamDelays[Difficulty];
	if (TeamTime > delay) {
		TeamTime = delay;
	}
}


/// <summary>
/// Marks another house as having been scouted.
/// The computer keeps a scouting record so that it knows which of its rivals it has actually
/// found and may therefore start plotting against.
/// </summary>
/// <param name="house">The house that has now been scouted.</param>
void HouseClass::Mark_Scouted(HouseClass const * house)
{
	for (int i = 0; i < ScoutNodes.Count(); i++) {
		if (ScoutNodes[i].House == house) {
			ScoutNodes[i].IsScouted = true;
		}
	}
}


/// <summary>
/// Starts the computer building a base.
/// This routine lays out a base plan for the house, unless the scenario has already supplied
/// one of its own.
/// </summary>
void HouseClass::Begin_Construction(void)
{
	if (Base.Nodes.Count() == 0) {
		int save_init = ScenarioInit;
		ScenarioInit = false;
		Make_Base_Nodes();
		ScenarioInit = save_init;
	}
}


/// <summary>
/// Starts the computer building from its base plan with the construction yard standing at
/// the given cell. A plan the scenario supplied keeps its cells; only its construction yard
/// node follows the yard.
/// </summary>
void HouseClass::Begin_Construction(Cell const & center)
{
	bool generated = Base.Nodes.Count() == 0;
	Begin_Construction();

	if (generated) {
		if (Base.Nodes.Count() > 0) {
			Base.Nodes[0].CellID = center;
		}
	} else {
		for (int index = 0; index < Base.Nodes.Count(); index++) {
			int type = Base.Nodes[index].Type;
			if (type >= STRUCT_FIRST && BuildingTypes[type]->IsConstructionYard) {
				Base.Nodes[index].CellID = center;
				break;
			}
		}
	}
	Base.PlacementCenter = center;
}


/// <summary>
/// Fetches the side this house's own country belongs to, which AIBasePlanningSide is matched
/// against.
/// </summary>
int HouseClass::Planning_Side(void) const
{
	return((int)Class->Side);
}


/// <summary>
/// Fetches the Ownable bit of the country this house acts as, which every role list in the
/// rules is resolved through.
/// </summary>
/// <returns>Returns with the bit an Ownable field carries for that country, or 0 for a house
/// acting for no country.</returns>
int HouseClass::Acted_Mask(void) const
{
	if (ActLike < HOUSE_FIRST || ActLike >= HouseTypes.Count() || ActLike >= 32) {
		return(0);
	}
	return(1 << ActLike);
}


/// <summary>
/// Fetches the bit of the country this house is, which RequiredHouses and ForbiddenHouses test.
/// It does not follow ActLike, so a house acting as another country still tests its own.
/// </summary>
/// <returns>Returns with the bit for the country, or 0 for a house with no country.</returns>
int HouseClass::Own_Mask(void) const
{
	if (OwnCountry < HOUSE_FIRST || OwnCountry >= HouseTypes.Count()) {
		return(0);
	}
	// gamemd shifts by the index modulo 32 (0x4F7870 uses 1 << (ArrayIndex2 & 0x1F)).
	return(1 << (OwnCountry & 31));
}


/// <summary>
/// Fetches the name of the country this house is, which FactoryOwners lists name. It is the country's
/// name and not the house's, so a scenario house called "Latin House" of country Latin gives "Latin".
/// </summary>
/// <returns>Returns with the country's name, or the house's own name for a house with no country.</returns>
char const * HouseClass::Own_Country_Name(void) const
{
	if (OwnCountry < HOUSE_FIRST || OwnCountry >= HouseTypes.Count()) {
		return(Class->Name());
	}
	return(HouseTypes[OwnCountry]->Name());
}


/// <summary>
/// Fetches the side of the country this house acts as, whose base building it follows.
/// </summary>
/// <returns>Returns with that side, or NULL for a house acting for no country or for a
/// country that belongs to no side.</returns>
SideClass const * HouseClass::Acted_Side(void) const
{
	if (ActLike < HOUSE_FIRST || ActLike >= HouseTypes.Count()) {
		return(NULL);
	}
	SideType side = HouseTypes[ActLike]->Side;
	if (side < SIDE_FIRST || side >= Sides.Count()) {
		return(NULL);
	}
	return(Sides[side]);
}


/// <summary>
/// Is this one of the wall towers the side this house acts as lays its defenses on?
/// </summary>
bool HouseClass::Is_Acted_Tower(BuildingTypeClass const * type) const
{
	SideClass const * side = Acted_Side();
	return(side != NULL && side->AIWallTowers.Is_In_List(type));
}


static void Keep_Upgrades_Of(DynamicVectorClass<BuildingTypeClass *> & defenses, BuildingTypeClass const * tower)
{
	for (int index = defenses.Count() - 1; index >= 0; index--) {
		if (!defenses[index]->Is_Upgrade_For(*tower)) {
			defenses.Delete_Index(index);
		}
	}
}


// Any side's plant counts, so a taken-over base keeps its power nodes whoever built them.
static bool Is_Side_Power_Plant(BuildingTypeClass const * type)
{
	for (int index = 0; index < Sides.Count(); index++) {
		if (type == Sides[index]->RegularPowerPlant || type == Sides[index]->AdvancedPowerPlant) {
			return(true);
		}
	}
	for (int index = 0; index < HouseTypes.Count(); index++) {
		if (HouseTypes[index]->AIPowerPlants.Is_In_List(type)) {
			return(true);
		}
	}
	return(false);
}


static bool Is_In_Plan(BuildingTypeClass const * building, DynamicVectorClass<BuildingTypeClass const *> & owned, int ownedcount)
{
	for (int index = 0; index < ownedcount; index++) {
		if (owned[index] == building) {
			return(true);
		}
	}
	return(false);
}


static bool Any_In_Plan(TypeList<int> const & buildings, DynamicVectorClass<BuildingTypeClass const *> & owned, int ownedcount)
{
	for (int index = 0; index < buildings.Count(); index++) {
		if (Is_In_Plan(BuildingTypes[buildings[index]], owned, ownedcount)) {
			return(true);
		}
	}
	return(false);
}


/// <summary>
/// Whether one prerequisite entry is met by the structures the computer plans to own.
/// A stock group is met by whichever structure of that kind this house builds; a [GenericPrerequisites]
/// group by any of its buildings in the plan. A construction yard of BuildConst always counts.
/// </summary>
bool HouseClass::AI_Prerequisite_Planned(int pre, DynamicVectorClass<BuildingTypeClass const *> & owned, int ownedcount) const
{
	if (pre >= 0) {
		BuildingTypeClass const * building = BuildingTypes[pre];
		return(Rule->BuildConst.Is_In_List(building) || Is_In_Plan(building, owned, ownedcount));
	}

	switch (pre) {
		// A power plant is always in the plan.
		case STRUCT_G_POWER:
			return(true);

		case STRUCT_G_FACTORY:
			return(Is_In_Plan(Get_First_Acted(Rule->BuildWeapons), owned, ownedcount));

		case STRUCT_G_BARRACKS:
			return(Is_In_Plan(Get_First_Acted(Rule->BuildBarracks), owned, ownedcount));

		case STRUCT_G_RADAR:
			return(Is_In_Plan(Get_First_Acted(Rule->BuildRadar), owned, ownedcount));

		case STRUCT_G_TECH:
			return(Is_In_Plan(Get_First_Acted(Rule->BuildTech), owned, ownedcount));

		case STRUCT_G_PROC:
			return(Is_In_Plan(Get_First_Acted(Rule->BuildRefinery), owned, ownedcount));

		// Any type of the group already queued satisfies it, as one owned does for a house playing.
		case STRUCT_G_GDIFACTORY:
			return(Any_In_Plan(Rule->PrerequisiteGDIFactory, owned, ownedcount));

		case STRUCT_G_NODFACTORY:
			return(Any_In_Plan(Rule->PrerequisiteNodFactory, owned, ownedcount));

		default: {
			GenericPrerequisiteClass const * group = Rule->Custom_Prerequisite_Group(pre);
			if (group == NULL) {
				return(false);
			}
			for (int index = 0; index < group->Buildings.Count(); index++) {
				if (Rule->BuildConst.Is_In_List(BuildingTypes[group->Buildings[index]])) {
					return(true);
				}
			}
			return(Any_In_Plan(group->Buildings, owned, ownedcount));
		}
	}
}


bool HouseClass::AI_Prerequisite_List_Planned(TypeList<int> const & list, DynamicVectorClass<BuildingTypeClass const *> & owned, int ownedcount) const
{
	for (int index = 0; index < list.Count(); index++) {
		if (!AI_Prerequisite_Planned(list[index], owned, ownedcount)) {
			return(false);
		}
	}
	return(true);
}


/// <summary>
/// Are the prerequisites for this object accounted for?
/// This routine is used while the computer plans its base, where the question must be asked
/// of the structures the house intends to own rather than of those it owns at this moment.
/// The type's theater list applies, a planned structure of its Prerequisite.Negative list
/// fails it, and Prerequisite or any one of its Prerequisite.List# lists must be met.
/// </summary>
/// <param name="type">The object whose prerequisites are being tested.</param>
/// <param name="owned">The structures to be counted as owned for the purposes of the test.</param>
/// <param name="ownedcount">How many entries of the owned list are to be considered.</param>
/// <returns>bool; Are all of the prerequisites satisfied?</returns>
bool HouseClass::AI_Has_Prerequisites(TechnoTypeClass const * type, DynamicVectorClass<BuildingTypeClass const *> & owned, int ownedcount) const
{
	if (!Theater_Allows(*type)) {
		return(false);
	}
	for (int index = 0; index < type->PrerequisiteNegative.Count(); index++) {
		int const pre = type->PrerequisiteNegative[index];
		TypeList<int> const * group = pre < 0 ? Rule->Prerequisite_Group_Buildings(pre) : NULL;
		if (pre >= 0 ? Is_In_Plan(BuildingTypes[pre], owned, ownedcount) : group != NULL && Any_In_Plan(*group, owned, ownedcount)) {
			return(false);
		}
	}
	if (AI_Prerequisite_List_Planned(type->Prerequisite, owned, ownedcount)) {
		return(true);
	}
	for (TypeList<int> const & list : type->PrerequisiteLists) {
		if (AI_Prerequisite_List_Planned(list, owned, ownedcount)) {
			return(true);
		}
	}
	return(false);
}


/// <summary>
/// Fetches the per-difficulty base defense counts for a side, as HouseClass::Make_Base_Nodes
/// (0x5054B0) picks them: Allied for side 0, Soviet for side 1 and Third for side 2. A side's own
/// AI.BaseDefenseCounts comes first (Ares).
/// </summary>
static TypeList<int> const * Side_Base_Defense_Counts(int side)
{
	if (side >= 0 && side < Sides.Count() && Sides[side]->AIBaseDefenseCounts.Count() > 0) {
		return(&Sides[side]->AIBaseDefenseCounts);
	}
	if (side == 0) {
		return(&Rule->AlliedBaseDefenseCounts);
	}
	if (side == 1) {
		return(&Rule->SovietBaseDefenseCounts);
	}
	if (side == 2) {
		return(&Rule->ThirdBaseDefenseCounts);
	}
	return(NULL);
}


/// <summary>
/// Whether the house may start one of these now under the rules a person plays by. Can_Build does not hold a computer player to
/// prerequisites and build limits.
/// </summary>
bool HouseClass::Can_Build_By_The_Rules(TechnoTypeClass const & type) const
{
	return(Can_Build(&type, false, false) == 1 && (Any_Prerequisite_List_Met(*this, type) || Owns_Prerequisite_Override(&type))
		&& Build_Limit_Result(*this, &type, false) == 1 && type.Who_Can_Build_Me(true, true, true, const_cast<HouseClass *>(this)) != NULL);
}


/// <summary>
/// How many base defenses the rules plan for this house's side at its difficulty, 0 when they give no count.
/// </summary>
int HouseClass::Base_Defense_Limit(void) const
{
	TypeList<int> const * counts = Side_Base_Defense_Counts(Planning_Side());
	return(counts != NULL && counts->Count() > 0 ? EconomyRules::Difficulty_Entry(*counts, Difficulty) : 0);
}


// Negative entries from -3 to -1 are placeholder structure types, not building types.
static void Add_Plan_Nodes(DynamicVectorClass<BaseNodeClass> & nodes, DynamicVectorClass<BuildingTypeClass const *> const & plan)
{
	for (int index = 0; index < plan.Count(); index++) {
		BuildingTypeClass const * b = plan[index];
		if ((intptr_t)b < 0 && (intptr_t)b >= -3) {
			nodes.Add(BaseNodeClass((StructType)(intptr_t)b, Cell(0, 0)));
		} else {
			nodes.Add(BaseNodeClass(b->HeapID, Cell(0, 0)));
		}
	}
}


static void Make_Counted_Base_Nodes(DynamicVectorClass<BaseNodeClass> & nodes, DynamicVectorClass<BuildingTypeClass const *> const & startingqueue, TypeList<int> const & defense_counts, int difficulty)
{
	DynamicVectorClass<BuildingTypeClass const *> plan = startingqueue;
	for (int count = EconomyRules::Difficulty_Entry(defense_counts, difficulty); count > 0; count--) {
		int after = Random_Pick(3, std::max(3, plan.Count() - 1));
		if (after >= plan.Count()) {
			plan.Add((BuildingTypeClass const *)-1);
		} else {
			plan.Insert_After(after, (BuildingTypeClass const *)-1);
		}
	}
	Add_Plan_Nodes(nodes, plan);
}


// Picks the one Firestorm gap generator plug the plan leaves out, with one Random_Pick call.
static BuildingTypeClass * Pick_Excluded_Gap_Plug(void)
{
	static char const * const plug_names[] = {"GAPLUG2", "GAPLUG3", "GAPLUG4"};
	return(Find_Type<BuildingTypeClass>(BuildingTypes, plug_names[Random_Pick(0, 2)]));
}


// Moves a wanted building to a fixed slot of the candidate list. The slot's old entry takes its place
// and the slot is marked not yet queued.
static void Move_Buildable_To_Slot(DynamicVectorClass<BuildingTypeClass const *> & buildables, DynamicVectorClass<bool> & isadded, BuildingTypeClass const * wanted, int slot)
{
	for (int index = 0; index < buildables.Count(); index++) {
		if (buildables[index] == wanted) {
			BuildingTypeClass const * displaced = buildables[slot];
			buildables[slot] = wanted;
			isadded[index] = isadded[slot];
			isadded[slot] = false;
			buildables[index] = displaced;
			break;
		}
	}
}


// Adds a defense placeholder, preceded by the side's wall tower when it has one.
static void Add_Defense_Placeholder(DynamicVectorClass<BuildingTypeClass const *> & queue, BuildingTypeClass const * tower)
{
	if (tower != NULL) {
		queue.Add(tower);
	}
	queue.Add((BuildingTypeClass const *)-1);
}


/// <summary>
/// Whether the structure belongs into a base plan of this house, its prerequisites aside.
/// </summary>
bool HouseClass::May_Plan_Structure(BuildingTypeClass const & type) const
{
	return(Is_Acted_Candidate(&type) && type.CanAIBuildThis && type.Level <= Control.TechLevel
		&& (!type.IsWeeder || VeinholeMonsterClass::VeinholeMonsters.Count() > 0) && !Is_Withheld_Superweapon_Building(&type));
}


/// <summary>
/// Builds the computer's base construction plan.
/// This routine fills the base node list with everything this house is allowed and able to
/// build, ordered so that a prerequisite is always queued ahead of whatever needs it. Extra
/// refineries and placeholders for base defenses are woven in along the way, according to
/// the difficulty level and the side's appetite for fortification.
/// </summary>
void HouseClass::Make_Base_Nodes(void)
{
	int index;

	/*
	 * A side with a Yuri's Revenge defense count list gets that game's plan: no extra helipads,
	 * refineries from AIExtraRefineries, a fixed number of defenses at random places, and no
	 * wall. Without the list, the Tiberian Sun plan applies.
	 */
	TypeList<int> const * defense_counts = Side_Base_Defense_Counts(Planning_Side());
	bool counted_plan = defense_counts != NULL && defense_counts->Count() > 0;

	SideClass const * side = Acted_Side();
	double defense_coefficient = side != NULL ? side->AIBaseDefenseCoefficient : 1.0;
	BuildingTypeClass const * tower = side != NULL ? Get_First_Acted(side->AIWallTowers) : NULL;
	bool builds_walls = (side == NULL || side->IsAIBuildsWalls) && Rule->AIBuildsWalls;
	bool defenses_with_walls = side != NULL && side->IsAIBaseDefensesWithWalls;
	int placeholders = side != NULL ? side->AIBaseDefensePlaceholders : 2;

	Base.Init();

	BuildingTypeClass * plug = Addon_Enabled(ADDON_FIRESTORM) ? Pick_Excluded_Gap_Plug() : NULL;

	DynamicVectorClass<BuildingTypeClass const *> buildables;
	DynamicVectorClass<bool> isadded;

	for (index = 0; index < BuildingTypes.Count(); index++) {
		BuildingTypeClass const * builtype = BuildingTypes[index];
		if (May_Plan_Structure(*builtype) && builtype != plug) {

			buildables.Add(builtype);
			isadded.Add(false);
		}
	}

	int buildable_count = buildables.Count();
	DynamicVectorClass<BuildingTypeClass const *> startingqueue;

	for (index = 0; index < buildable_count; index++) {
		if (Rule->BuildConst.Is_In_List(buildables[index])) {
			isadded[index] = true;
			startingqueue.Add(buildables[index]);
			break;
		}
	}

	BuildingTypeClass const * power = Get_First_Acted(Rule->BuildPower);
	if (power != NULL) {
		startingqueue.Add(power);
	}

	Move_Buildable_To_Slot(buildables, isadded, Get_First_Acted(Rule->BuildBarracks), 0);
	Move_Buildable_To_Slot(buildables, isadded, Get_First_Acted(Rule->BuildWeapons), 1);

	int unprocessed = buildable_count - 1;
	while (unprocessed > 0) {

		int plugid = -1;
		bool added = false;
		int queued = startingqueue.Count();
		for (index = 0; index < buildable_count; index++) {

			if (isadded[index]) continue;

			BuildingTypeClass const * b = buildables[index];
			if (stricmp(b->IniName, "GAPLUG") == 0) {
				plugid = index;
				continue;
			}

			if (AI_Has_Prerequisites(b, startingqueue, queued)) {
				isadded[index] = true;
				startingqueue.Add(b);
				if (b->IsHelipad && !counted_plan) {
					int num = Random_Pick(1, 3);
					for (int i = 0; i < num; i++) {
						startingqueue.Add(b);
					}
				}
				added = true;
				unprocessed--;
			}
		}

		if (!added) {
			if (plugid != -1) {
				isadded[plugid] = true;
				startingqueue.Add(buildables[plugid]);
				unprocessed--;
			} else {
				break;
			}
		}
	}

	int refcount = 2 - Difficulty;
	if (counted_plan) {
		// A house that can build no harvester mines with slaves, and its rules count the refinery it already plans.
		bool harvests = Country_Harvester() != NULL;
		if (harvests) {
			refcount = EconomyRules::Difficulty_Entry(Rule->AIExtraRefineries, Difficulty);
		} else {
			refcount = EconomyRules::Difficulty_Entry(Rule->AISlaveMinerNumber, Difficulty) - 1;
		}
	}

	BuildingTypeClass const * ref = Get_First_Acted(Rule->BuildRefinery);
	int refpos = 0;
	for (index = 0; index < startingqueue.Count() - 1; index++) {
		if (startingqueue[index] == ref) {
			if (refpos != -1 && refcount > 0) {
				for (int i = 0; i < refcount; i++) {
					startingqueue.Insert_After(Random_Pick(refpos, startingqueue.Count() - 1), ref);
				}
			}
			break;
		}
		refpos++;
	}

	// AIBuildCounts and AIExtraCounts (Ares): each planned type gains copies of itself, placed at random behind its first
	// node so that its prerequisites still come first.
	{
		DynamicVectorClass<BuildingTypeClass const *> planned = startingqueue;
		for (index = 0; index < planned.Count(); index++) {
			BuildingTypeClass const * type = planned[index];
			bool first = true;
			for (int before = 0; before < index; before++) {
				if (planned[before] == type) {
					first = false;
					break;
				}
			}
			if (!first) continue;

			int copies = type->AI_Build_Count(Difficulty) - 1;
			if (type->AI_Extra_Count(Difficulty) > 0) {
				copies += Random_Pick(0, type->AI_Extra_Count(Difficulty));
			}
			for (int copy = 0; copy < copies; copy++) {
				int position = 0;
				while (position < startingqueue.Count() - 1 && startingqueue[position] != type) {
					position++;
				}
				startingqueue.Insert_After(Random_Pick(position, startingqueue.Count() - 1), type);
			}
		}
	}

	// A queue too short to weave defenses into is the whole plan.
	if (startingqueue.Count() < 3) {
		Add_Plan_Nodes(Base.Nodes, startingqueue);
		return;
	}

	if (counted_plan) {
		Make_Counted_Base_Nodes(Base.Nodes, startingqueue, *defense_counts, Difficulty);
		return;
	}

	DynamicVectorClass<BuildingTypeClass const *> finalqueue = {startingqueue[0], startingqueue[1], startingqueue[2]};

	int defensecount = 0;
	int buildcost = startingqueue[1]->Cost_Of(this) + startingqueue[2]->Cost_Of(this);

	static const double _cost_sub = 2000;
	static const double _cost_div = 1500;

	for (index = 3; index < startingqueue.Count(); index++) {
		int cost = (int)((buildcost - _cost_sub) * DefenseCostMultiplier / _cost_div);
		double wanted_defenses = cost * defense_coefficient;

		if (defensecount < (int)wanted_defenses) {
			int deficiency = (int)wanted_defenses - defensecount;
			defensecount += (int)deficiency;
			do {
				Add_Defense_Placeholder(finalqueue, tower);
				deficiency--;
			} while (deficiency);
		}

		finalqueue.Add(startingqueue[index]);
		buildcost += startingqueue[index]->Cost_Of(this);
	}

	if (!builds_walls || defenses_with_walls) {
		for (int count = (3 - Difficulty) * placeholders; count > 0; count--) {
			Add_Defense_Placeholder(finalqueue, tower);
		}
	}

	Add_Plan_Nodes(Base.Nodes, finalqueue);

	// gamemd (0x5054B0) never plans a wall node, so this Tiberian Sun step runs only when the rules set AIBuildsWalls=yes.
	if (builds_walls) {
		Base.Nodes.Add(BaseNodeClass((StructType)-3, Cell(0, 0)));
	}
}


/// <summary>
/// Scores a base cell by its distance from the base center.
/// This routine is the weight function used when a structure should simply go as near to the
/// middle of the base as it can be got. A cell close to the center scores lowest and is
/// therefore the one preferred.
/// </summary>
/// <param name="house">The house whose base center the distance is measured from.</param>
/// <param name="cell">The cell being scored.</param>
/// <param name="tie_breaker">Tie breaking bias to be added to the score.</param>
/// <returns>Returns with the weight of the cell; the lower the better.</returns>
int HouseClass::Base_Cell_Weight_By_Distance(HouseClass const & house, Cell const & cell, int tie_breaker, int context)
{
	int x = cell.X - house.Base.PlacementCenter.X;
	int y = cell.Y - house.Base.PlacementCenter.Y;

	int size = std::max(abs(x), abs(y));
	return(tie_breaker + size * 1000);
}


/// <summary>
/// Scores a base cell by how well it is already defended.
/// This routine is the weight function that the base defense planner hands to
/// Where_To_Place_Building. A cell that is thinly covered, and that lies toward the quadrant
/// under threat, scores lowest and is therefore the one preferred.
/// </summary>
/// <param name="house">The house whose base defense map is consulted.</param>
/// <param name="cell">The cell being scored.</param>
/// <param name="tie_breaker">Tie breaking bias to be added to the score.</param>
/// <param name="context">The quadrant to favor, or -1 to disregard direction entirely.</param>
/// <returns>Returns with the weight of the cell; the lower the better.</returns>
int HouseClass::Base_Cell_Weight_By_Defense_Coverage(HouseClass const & house, Cell const & cell, int tie_breaker, int context)
{
	int value = house.BaseAreaMap[(cell.X - house.Base.BaseAreaRect.X) + (cell.Y - house.Base.BaseAreaRect.Y) * house.Base.BaseAreaRect.Width];
	int offset = 0;
	if (context != FACING_NONE) {
		int x = cell.X - house.Base.PlacementCenter.X;
		int y = cell.Y - house.Base.PlacementCenter.Y;
		DirType dir = DirType(Gamemd_Atan2((double)-y, (double)x));
		offset = abs(DIR_STEP_8 * context - dir.As_Dir256());
		if (offset >= DIR_STEP_2) {
			offset = DIR_MAX - offset;
		}
	}
	return(tie_breaker + 1000 * (offset + (value * 128)));
}


/// <summary>
/// Picks open water near the base for a naval structure, no further from the first construction yard than
/// AINavalYardAdjacency (0x5060B0).
/// </summary>
/// <returns>Returns with the cell to build upon, or Cell(0,0) if there is none.</returns>
Cell HouseClass::Where_To_Place_Naval_Structure(BuildingTypeClass const & buildingtype)
{
	if (Runs_Advanced_AI()) {
		return(AdvancedAI->Place_For_Yard(buildingtype));
	}
	BuildingTypeClass const * yard = Get_First_Acted(Rule->Shipyard);
	if (yard == NULL) {
		yard = &buildingtype;
	}
	Point2D const size(yard->Width() + 2, yard->Height(false) + 2);
	Cell const site = Map.Nearby_Location(Center.As_Cell(), SPEED_FLOAT, -1, MZONE_NORMAL, false, size, false, false, false, true, Cell(0, 0));
	if (site == Cell(0, 0)) {
		return(Cell(0, 0));
	}
	if (ConYards.Count() > 0 && (ConYards[0]->Center_Coord() - Coord(site)).Gamemd_Length() > Rule->AINavalYardAdjacency * CELL_LEPTON_W) {
		return(Cell(0, 0));
	}
	return(site);
}


/// <summary>
/// Does a soldier or vehicle stand where the structure would go?
/// </summary>
static bool Is_Site_Occupied(BuildingTypeClass const & type, Cell const & site)
{
	for (Cell const * offset = type.Occupy_List(true); *offset != REFRESH_EOL; offset++) {
		ObjectClass const * const occupier = Map[site + *offset].Cell_Occupier();
		if (occupier != NULL && occupier->Is_Foot()) {
			return(true);
		}
	}
	return(false);
}


/// <summary>
/// Determines where a structure should be placed within the computer's base.
/// This routine ranks the cells the base occupies with a weight function supplied by the
/// caller, then works outward from the best of them looking for a spot that is clear, level
/// with the base, and legal for the structure (HouseClass placement search, 0x5060B0). The
/// site and the AIBaseSpacing border around it must be flat and free of terrain, overlays and
/// structures. A structure with ProtectWithWall or WantsExtraSpace asks for one more cell of
/// border on the first try and settles for one cell on the second.
/// </summary>
/// <param name="buildingtype">The structure that needs somewhere to go.</param>
/// <param name="func">The weight function used to rank the candidate cells; lower wins.</param>
/// <param name="context">Extra context handed through to the weight function.</param>
/// <returns>Returns with the cell to build upon, or Cell(0,0) if the base has no room.</returns>
Cell HouseClass::Where_To_Place_Building(BuildingTypeClass *buildingtype, int (*func)(HouseClass const &, Cell const &, int, int), int context)
{
	int i;
	DynamicVectorClass<Cell> sorted_cells;

	if (buildingtype->IsNaval) {
		return(Where_To_Place_Naval_Structure(*buildingtype));
	}

	if (Base.PlacementCenter == Cell(0, 0)) {
		return(Starting_Cell_Or_Default());
	}

	/*
	 * Rank the cells the base occupies by the weight the caller's function gives them.
	 */
	IndexClass<int, Cell> ranking;
	sorted_cells.Clear();

	Coord const start = Starting_Coord_Or_Default();
	for (i = 0; i < Base.InnerCells.Count(); i++) {
		Cell cell = Base.InnerCells[i];
		int score;
		if (!buildingtype->IsAIInnerBase) {
			score = func(*this, cell, i, context);
		} else {
			score = i + 1000 * (start - Coord(cell)).Gamemd_Length();
		}
		ranking.Add_Index(score, cell);
	}

	/// Pull the ranked cells out in ascending weight order.
	for (i = 0; i < ranking.Count(); i++) {
		sorted_cells.Add(ranking.Fetch_By_Position(i));
	}

	/// Height at base placement center.
	int base_height = Map[Base.PlacementCenter].Height;

	/// Declared out here deliberately -- scoped to the loop, MSVC6 pools its frame slot with
	/// the cloak generator distance temporary and the whole slot map shifts.
	Cell base_cell;

	int const full_spacing = Rule->AIBaseSpacing + ((buildingtype->ProtectWithWall || buildingtype->WantsExtraSpace) ? 1 : 0);

	// The Improved Computer AI and the advanced one keep the ways through the base open. The Improved one takes a site in the way when there is no other.
	bool const keeps_lanes = Is_Improved_AI();
	Cell site_in_the_way(0, 0);

	// Troops that do not leave the site block the structure for good, so these two look for a site without troops first.
	Cell site_with_troops(0, 0);
	if (keeps_lanes) {
		AdvancedAISites::Survey(*this);
	}

	{
		for (int index = 0; index < sorted_cells.Count(); index++) {
			base_cell = sorted_cells[index];
			Cell occupied_dir(0, 0);

			/// Sum the directions of the neighbors this house already occupies.
			for (int face = 0; face < FACING_COUNT; face++) {
				CellClass *cptr = &Map[Adjacent_Cell(base_cell, (FacingType)face)];
				if (cptr->OccupiedBy[this]) {
					occupied_dir = Adjacent_Cell(occupied_dir, (FacingType)face);
				}
			}

			if (occupied_dir == Cell(0, 0)) {
				continue;
			}

			/// Face away from the mass of the base, so the structure lands on its outside.
			int x = -(int)occupied_dir.X;
			int y = -(int)occupied_dir.Y;
			double angle = Gamemd_Atan2((double)-y, (double)x);
			DirType dir = DirType(angle);
			FacingType facing = dir.As_Facing();

			/*
			 * Offset the placement so the structure's own footprint and the base
			 * spacing fall on the side the facing points away from.
			 */
			Cell place_offset(0, 0);
			if (facing >= FACING_NE && facing <= FACING_SE) {
				place_offset.X = (short)full_spacing;
			} else if (facing >= FACING_SW && facing <= FACING_NW) {
				place_offset.X = (short)(1 - full_spacing - buildingtype->Width());
			}
			if (facing >= FACING_SE && facing <= FACING_SW) {
				place_offset.Y = (short)(full_spacing + 1);
			} else if (facing >= FACING_NW || facing <= FACING_NE) {
				place_offset.Y = (short)(1 - full_spacing - buildingtype->Height(false));
			}

			static Cell scan_offsets[FACING_COUNT] = {
				Cell(-1,  0), Cell(-1, -1), Cell( 0, -1), Cell( 1, -1),
				Cell( 1,  0), Cell( 1,  1), Cell( 0,  1), Cell(-1,  1)
			};
			static Cell step_offsets[FACING_COUNT] = {
				Cell( 1,  0), Cell( 1,  1), Cell( 0,  1), Cell(-1,  1),
				Cell(-1,  0), Cell(-1, -1), Cell( 0, -1), Cell( 1, -1)
			};

			int trial = 0;

			do {
				/*
				 * Compute start position for placement search.
				 */
				Cell pos = base_cell + place_offset + scan_offsets[facing];

				/*
				 * On the second placement try, start one cell away from the
				 * occupied mass (opposite facing).
				 */
				if (trial == 1) {
					pos = Adjacent_Cell(pos, Facing_Sub(facing, FACING_COUNT / 2));
				}

				/// The second placement try drops the AIBaseSpacing part of the border.
				int const spacing = (trial == 1) ? full_spacing - Rule->AIBaseSpacing : full_spacing;
				int attempt = 0;

				while (attempt < 3) {
					Rect rect;
					rect.X      = pos.X - spacing;
					rect.Y      = pos.Y - spacing;
					rect.Width  = buildingtype->Width() + 2 * spacing;
					rect.Height = buildingtype->Height(false) + 2 * spacing;

					if (Map.Is_Area_Available(rect, this) && buildingtype->Legal_Placement(pos, this) &&
						abs(base_height - Map[pos].Height) < 3 && Can_Build_Here(buildingtype, pos)) {
						bool const in_the_way = keeps_lanes && AdvancedAISites::Is_In_The_Way(*buildingtype, pos);
						bool const occupied = keeps_lanes && Is_Site_Occupied(*buildingtype, pos);
						if (!in_the_way && !occupied) {
							return(pos);
						}
						if (!in_the_way && site_with_troops == Cell(0, 0)) {
							site_with_troops = pos;
						}
						if (in_the_way && site_in_the_way == Cell(0, 0) && !Is_Advanced_AI()) {
							site_in_the_way = pos;
						}
					}

					pos += step_offsets[facing];
					attempt++;
				}
				trial++;
			} while (trial < 2);
		}
	}

	if (!keeps_lanes) {
		return(Cell(0, 0));
	}
	if (site_with_troops != Cell(0, 0)) {
		return(site_with_troops);
	}
	Cell const tight = AdvancedAISites::Tight_Place(*this, *buildingtype, func, context);
	return(tight != Cell(0, 0) ? tight : site_in_the_way);
}


/// <summary>
/// Determines where an upgrade should be placed.
/// This routine finds the structure this house owns that the upgrade attaches to and that
/// still has room for it, preferring the least upgraded one.
/// </summary>
/// <param name="upgrade">The upgrade that needs a home.</param>
/// <returns>Returns with the cell of the structure to upgrade, or Cell(0,0) if there is
/// none.</returns>
Cell HouseClass::Where_To_Place_Upgrade(BuildingTypeClass const * upgrade) const
{
	BuildingClass * upgradee = NULL;
	int upgrade_level = INT_MAX;
	bool anyslot = upgrade->PowersUpToLevel == -1;

	for (int i = 0; i < Buildings.Count(); i++) {
		BuildingClass * b = Buildings[i];
		if (b->House == this && b->Can_Upgrade(upgrade, this)) {
			if (anyslot && upgrade_level > b->UpgradeLevel || !anyslot && b->UpgradeLevel == 0) {
				upgrade_level = b->UpgradeLevel;
				upgradee = b;
			}
		}
	}

	if (upgradee != NULL) {
		return(upgradee->PositionCoord.As_Cell());
	}

	return(Cell(0, 0));
}


/// <summary>
/// Clamps a cell so that it lies within a rectangle.
/// </summary>
/// <param name="bounds">The rectangle to confine the cell to.</param>
/// <param name="cell">The cell to be clamped.</param>
/// <returns>Returns with the nearest cell that lies inside the rectangle.</returns>
Cell Clamp_Cell(Rect const & bounds, Cell const & cell)
{
	Cell result = cell;
	if (result.X < bounds.X) {
		result.X = bounds.X;
	}
	if (result.X >= bounds.Width + bounds.X) {
		result.X = bounds.Width + bounds.X - 1;
	}
	if (result.Y < bounds.Y) {
		result.Y = bounds.Y;
	}
	if (result.Y >= bounds.Height + bounds.Y) {
		result.Y = bounds.Height + bounds.Y - 1;
	}
	return(result);
}


/// <summary>
/// Stamps a structure's defense value into the base defense map.
/// The value is spread across the cells about the structure and falls away with distance, so
/// that the base defense planner can see which parts of the base a given structure really
/// protects.
/// </summary>
/// <param name="building">The defending structure to stamp into the map.</param>
/// <param name="value">The defense value of the structure against the category being
/// mapped.</param>
/// <param name="values">The defense map to accumulate into.</param>
/// <param name="area">The area of the world that the defense map covers.</param>
void HouseClass::Calculate_Defense_Values(BuildingClass const * building, int value, int * values, Rect const & area) const
{
	if (value <= 0) value = 1;

	Cell center = building->PositionCoord.As_Cell();

	int x_min = std::max(center.X - 6, area.X);
	int x_max = std::min(area.X + area.Width, center.X + 6);
	int y_min = std::max(center.Y - 6, area.Y);
	int y_max = std::min(area.Y + area.Height, center.Y + 6);

	for (int y = y_min; y < y_max; ++y) {
		for (int x = x_min; x < x_max; ++x) {
			int y_offset = y - center.Y;
			double distance = Gamemd_Sqrt((double)((x - center.X) * (x - center.X) + y_offset * y_offset));
			if (distance < 6.0) {
				double adjusted_distance = distance;
				int x_offset = x - area.X;
				int area_y_offset = y - area.Y;
				if (adjusted_distance < 1.0) {
					adjusted_distance = 1.0;
				}
				int * cell_value = &values[x_offset + area.Width * area_y_offset];
				*cell_value += ((double)value / ((adjusted_distance - 1.0) * 0.1 + 1.0));
			}
		}
	}
}


/// <summary>
/// Places a ring of wall nodes around the nearest structure that protects itself with walls.
/// The ring is one cell outside the structure's foundation on every side, corners included, and
/// goes straight after that structure's node, so its walls are built before the defense node at
/// nodeindex.
/// </summary>
/// <param name="nodeindex">The base node the walls come ahead of.</param>
/// <returns>bool; Was a ring placed? False when no structure qualifies or the country owns no
/// concrete wall type.</returns>
bool HouseClass::AI_Build_Protective_Walls(int nodeindex)
{
	BuildingTypeClass const * wall = Get_First_Acted(Rule->ConcreteWalls);
	if (wall == NULL) {
		return(false);
	}

	/*
	**	The last structure before the defense that protects itself and has no wall after it.
	*/
	int protect = nodeindex - 1;
	BuildingClass * building = NULL;
	for (; protect >= 0; protect--) {
		building = Base.Get_Building(protect);
		if (building != NULL && building->Class->ProtectWithWall && Base.Nodes[protect + 1].Type != wall->HeapID) {
			break;
		}
	}
	if (protect < 0) {
		return(false);
	}

	int const x = building->Get_Cell().X;
	int const y = building->Get_Cell().Y;
	int const width = building->Class->Width();
	int const height = building->Class->Height(false);

	/*
	**	Each ring cell goes in just after the structure's node, so the cell added last comes first.
	*/
	auto add = [&](int cx, int cy) {
		Base.Nodes.Insert_After(protect, BaseNodeClass(wall->HeapID, Cell(cx, cy)));
	};
	for (int i = 1; i <= width; i++) {
		add(x - 1 + i, y - 1);
		add(x - 1 + i, y + height);
	}
	for (int i = 1; i <= height; i++) {
		add(x - 1, y - 1 + i);
		add(x + width, y - 1 + i);
	}
	add(x - 1, y - 1);
	add(x + width, y - 1);
	add(x - 1, y + height);
	add(x + width, y + height);
	return(true);
}


/// <summary>
/// Lists the structures that count when the prerequisites of a base defense are tested: the house's own ones
/// other than defenses and wall towers, and every wall tower of its side.
/// </summary>
DynamicVectorClass<BuildingTypeClass const *> HouseClass::Defense_Prerequisites(void) const
{
	DynamicVectorClass<BuildingTypeClass const *> owned;
	for (int i = 0; i < Buildings.Count(); i++) {
		BuildingClass const * building = Buildings[i];
		if (building->House == this && !building->Class->IsBaseDefense && !Is_Acted_Tower(building->Class)) {
			owned.Add(building->Class);
		}
	}
	SideClass const * side = Acted_Side();
	if (side != NULL) {
		for (int i = 0; i < side->AIWallTowers.Count(); i++) {
			owned.Add(side->AIWallTowers[i]);
		}
	}
	return(owned);
}


/// <summary>
/// Plans one more anti-aircraft defense when the enemies' flyers cost more than those the house has planned.
/// The Improved Computer AI calls this before it picks what to build. The defense goes in front of the next
/// structure, on the side of the base with the most enemy flyers per defense there, and takes the place of a
/// defense that has no type yet. Structures and these defenses take turns, so the base still grows. The house's
/// money must cover the defense, and there are never more of them than the rules' defense count for its difficulty.
/// </summary>
void HouseClass::AI_Plan_Anti_Air(void)
{
	if (!Is_Improved_AI() || !Can_Make_Money()) {
		return;
	}
	Remember_Enemy_Force(false);
	EnemyForceType const & force = RecentEnemyForce;
	if (force.Air == 0) {
		return;
	}

	auto against_air = [](BaseNodeClass const & node) {
		return(node.Type >= STRUCT_FIRST && BuildingTypes[node.Type]->IsBaseDefense && BuildingTypes[node.Type]->AntiAirValue > 0);
	};

	BaseNodeClass * const pending = Next_Buildable_Node();
	int const next = pending != NULL ? Base.Nodes.ID(pending) : Base.Nodes.Count();
	if (next == 0 || (pending != NULL && against_air(Base.Nodes[next - 1]))) {
		return;
	}

	int defenses = 0;
	int count = 0;
	long long spent = 0;
	for (int i = 0; i < Base.Nodes.Count(); i++) {
		BaseNodeClass const & node = Base.Nodes[i];
		if (against_air(node)) {
			// One is planned at a time. A power plant for it may have to come first.
			if (!Base.Is_Built(i)) {
				return;
			}
			count++;
			spent += BuildingTypes[node.Type]->Cost_Of(this);
		}
		if (node.Type == STRUCT_NONE || (node.Type >= STRUCT_FIRST && BuildingTypes[node.Type]->IsBaseDefense)) {
			defenses++;
		}
	}
	TypeList<int> const * counts = Side_Base_Defense_Counts(Planning_Side());
	int const limit = counts != NULL && counts->Count() > 0 ? Base_Defense_Limit() : defenses;
	if (spent >= force.Air || count >= limit) {
		return;
	}

	// The one with the most anti-air value for its price.
	DynamicVectorClass<BuildingTypeClass const *> owned = Defense_Prerequisites();
	DynamicVectorClass<BuildingTypeClass *> const candidates = Get_Anti_Air_Defense_Buildings(owned);
	BuildingTypeClass * choice = NULL;
	long long best = 0;
	for (int i = 0; i < candidates.Count(); i++) {
		BuildingTypeClass * type = candidates[i];
		int const cost = std::max(1, type->Cost_Of(this));
		long long const worth = type->AntiAirValue * 100000LL / cost;
		if (type->PowersUpBuilding.empty() && cost <= Available_Money() && worth > best) {
			choice = type;
			best = worth;
		}
	}
	if (choice == NULL) {
		return;
	}

	std::vector<int> cover(std::max(0, Base.BaseAreaRect.Width * Base.BaseAreaRect.Height));
	long long needed[4] = {force.AirFrom[0], force.AirFrom[1], force.AirFrom[2], force.AirFrom[3]};
	for (int i = 0; i < Buildings.Count(); i++) {
		BuildingClass * building = Buildings[i];
		int const side = Base_Side(building->PositionCell);
		if (building->House != this || building->Anti_Air_Defense_Value() <= 0 || side < 0) {
			continue;
		}
		Calculate_Defense_Values(building, building->Anti_Air_Defense_Value(), cover.data(), Base.BaseAreaRect);
		needed[side] -= building->Class->Cost_Of(this);
	}
	int const quadrant = (int)(std::max_element(needed, needed + ARRAY_SIZE(needed)) - needed);

	BaseAreaMap = cover.data();
	Cell const cell = Where_To_Place_Building(choice, Base_Cell_Weight_By_Defense_Coverage, 2 * quadrant);
	BaseAreaMap = NULL;
	if (cell == Cell(0, 0)) {
		return;
	}

	for (int i = next; i < Base.Nodes.Count(); i++) {
		if (Base.Nodes[i].Type == STRUCT_NONE) {
			Base.Nodes.Delete_Index(i);
			break;
		}
	}
	Base.Nodes.Insert(next, BaseNodeClass(choice->HeapID, cell));
	AUTOTEST_LOG("aiantiair %s plans %s at %d,%d quadrant %d, %d of at most %d, frame %d\n", Class->Name(), choice->Name(), cell.X, cell.Y, quadrant, count + 1, limit, Frame);
}


/// <summary>
/// Settles a base defense structure onto a base node.
/// This routine is called by the base building logic when the next node of the plan calls
/// for a defense. It finds the weakest defended quadrant of the base, decides whether air,
/// armor or infantry cover is most lacking there, favors a cheap structure that answers that
/// need, and gives it a cell -- either one the enemy has been attacking through, or a fresh
/// spot within the base. Any wall node made redundant by the choice is dropped.
/// </summary>
/// <param name="nodeindex">The base node to fill in.</param>
/// <param name="cells">The threat cells to defend against, or NULL to simply defend the
/// base.</param>
/// <returns>bool; Was a defense settled upon the node?</returns>
bool HouseClass::AI_Build_Defense(int nodeindex, DynamicVectorClass<Cell> * cells)
{
	int i;

	int bestidx = -1;
	int bestval = 999999;

	int aair_arr[4];
	aair_arr[0] = 0;
	aair_arr[1] = 0;
	aair_arr[2] = 0;
	aair_arr[3] = 0;

	int aarr_arr[4];
	aarr_arr[0] = 0;
	aarr_arr[1] = 0;
	aarr_arr[2] = 0;
	aarr_arr[3] = 0;

	int agrnd_arr[4];
	agrnd_arr[0] = 0;
	agrnd_arr[1] = 0;
	agrnd_arr[2] = 0;
	agrnd_arr[3] = 0;

	int types[4];

	DynamicVectorClass<Cell> cells2[4];

	int size = Base.BaseAreaRect.Width * Base.BaseAreaRect.Height;
	int *aair = new int[size];
	int *aarmor = new int[size];
	int *aground = new int[size];
	memset(aair, 0, size * sizeof(int));
	memset(aarmor, 0, size * sizeof(int));
	memset(aground, 0, size * sizeof(int));

	/*
	 * Bucket the incoming threat cells into the four quadrants around the
	 * base placement center.
	 */
	if (cells != NULL) {
		for (i = 0; i < cells->Count(); i++) {
			Cell offset = (*cells)[i] - Base.PlacementCenter;
			DirType dir = DirType(Gamemd_Atan2((double)-offset.Y, (double)offset.X));
			cells2[dir.As_Dir4()].Add((*cells)[i]);
		}
	}

	/*
	 * Sum the defense values of our existing buildings per quadrant and
	 * accumulate the per-cell defense maps.
	 */
	for (i = 0; i < Buildings.Count(); i++) {
		BuildingClass * building = Buildings[i];
		if (building->House == this) {
			Cell offset = building->PositionCell - Base.PlacementCenter;
			if (offset.X != 0 || offset.Y != 0) {
				DirType dir = DirType(Gamemd_Atan2((double)-offset.Y, (double)offset.X));
				int quadrant = dir.As_Dir4();
				int air = building->Anti_Air_Defense_Value();
				int armor = building->Anti_Armor_Defense_Value();
				int infantry = building->Anti_Infantry_Defense_Value();
				if (air + armor + infantry > 0) {
					aair_arr[quadrant] += air;
					aarr_arr[quadrant] += armor;
					agrnd_arr[quadrant] += infantry;
					Calculate_Defense_Values(building, air, aair, Base.BaseAreaRect);
					Calculate_Defense_Values(building, armor, aarmor, Base.BaseAreaRect);
					Calculate_Defense_Values(building, infantry, aground, Base.BaseAreaRect);
				}
			}
		}
	}

	/*
	 * Pick the weakest defended quadrant.
	 */
	for (i = 0; i < 4; i++) {
		types[i] = aair_arr[i] + aarr_arr[i] + agrnd_arr[i];
		if (types[i] < bestval && (cells == NULL || cells2[i].Count() > 0)) {
			bestval = types[i];
			bestidx = i;
		}
	}

	// The Improved Computer AI first covers the side that lost the most structures lately for what its defenses cost.
	bool attacked_side = false;
	if (Is_Improved_AI()) {
		long long guarded[4] = {1000, 1000, 1000, 1000};
		for (i = 0; i < Buildings.Count(); i++) {
			BuildingClass * building = Buildings[i];
			int const side = Base_Side(building->PositionCell);
			if (building->House == this && side >= 0 && building->Anti_Air_Defense_Value() + building->Anti_Armor_Defense_Value() + building->Anti_Infantry_Defense_Value() > 0) {
				guarded[side] += building->Class->Cost_Of(this);
			}
		}
		long long most = 0;
		for (i = 0; i < 4; i++) {
			long long const exposed = RecentBaseLosses[i].Total() * 1000 / guarded[i];
			if (exposed > most && (cells == NULL || cells2[i].Count() > 0)) {
				most = exposed;
				bestidx = i;
				bestval = types[i];
				attacked_side = true;
			}
		}
	}

	int air_value = aair_arr[bestidx];
	int armor_value = aarr_arr[bestidx];
	int ground_value = agrnd_arr[bestidx];

	Calculate_Enemy_Predictions();
	if (attacked_side) {
		// What destroyed the structures there counts as much as what the enemies own.
		ForceKindsType const & losses = RecentBaseLosses[bestidx];
		EnemyInfantryForcePrediction = (EnemyInfantryForcePrediction + losses.Share(losses.Infantry) / 300.0f) / 2;
		EnemyAirForcePrediction = (EnemyAirForcePrediction + losses.Share(losses.Air) / 300.0f) / 2;
		EnemyArmorForcePrediction = (EnemyArmorForcePrediction + losses.Share(losses.Armor) / 300.0f) / 2;
		AUTOTEST_LOG("aidefenseside %s side %d lost to infantry %d armor %d air %d frame %d\n", Class->Name(), bestidx, (int)losses.Infantry, (int)losses.Armor, (int)losses.Air, Frame);
	}

	/*
	 * Build the list of non-defense building types we own. This serves as the
	 * prerequisite basis for the defense candidates.
	 */
	DynamicVectorClass<BuildingTypeClass const *> owned = Defense_Prerequisites();

	StructType type_id = Base.Nodes[nodeindex].Type;
	BuildingTypeClass * pending = NULL;

	/*
	 * Compare the share each defense category has in the chosen quadrant
	 * against the predicted enemy force composition.
	 */
	float air_ratio = bestval != 0 ? air_value / (float)bestval : 0.0f;
	float armor_ratio = bestval != 0 ? armor_value / (float)bestval : 0.0f;
	float ground_ratio = bestval != 0 ? ground_value / (float)bestval : 0.0f;
	float air_deficit = EnemyAirForcePrediction - air_ratio;
	float armor_deficit = EnemyArmorForcePrediction - armor_ratio;
	float ground_deficit = EnemyInfantryForcePrediction - ground_ratio;

	DynamicVectorClass<BuildingTypeClass *> air_defenses = Get_Anti_Air_Defense_Buildings(owned);
	DynamicVectorClass<BuildingTypeClass *> armor_defenses = Get_Anti_Armor_Defense_Buildings(owned);
	DynamicVectorClass<BuildingTypeClass *> ground_defenses = Get_Anti_Ground_Defense_Buildings(owned);

	/*
	 * A tower node takes only the tower's own upgrades, and a tower none of the country's
	 * defenses plug into is dropped for a standalone defense.
	 */
	bool arming_tower = type_id >= 0;
	if (arming_tower) {
		BuildingTypeClass const * tower = BuildingTypes[type_id];
		Keep_Upgrades_Of(air_defenses, tower);
		Keep_Upgrades_Of(armor_defenses, tower);
		Keep_Upgrades_Of(ground_defenses, tower);
		if (air_defenses.Count() + armor_defenses.Count() + ground_defenses.Count() == 0) {
			arming_tower = false;
			air_defenses = Get_Anti_Air_Defense_Buildings(owned);
			armor_defenses = Get_Anti_Armor_Defense_Buildings(owned);
			ground_defenses = Get_Anti_Ground_Defense_Buildings(owned);
		}
	}

	/*
	 * Address the category with the largest deficit first.
	 */
	DynamicVectorClass<BuildingTypeClass *> * defenses;
	int category;
	if (air_deficit <= armor_deficit || air_deficit <= ground_deficit) {
		if (armor_deficit > ground_deficit) {
			defenses = &armor_defenses;
			BaseAreaMap = aarmor;
			category = 1;
		} else {
			defenses = &ground_defenses;
			BaseAreaMap = aground;
			category = 2;
		}
	} else {
		defenses = &air_defenses;
		BaseAreaMap = aair;
		category = 0;
	}

	/*
	 * If there are no candidates for the chosen category, fall back to any
	 * category that has them.
	 */
	bool success = true;
	if (defenses->Count() == 0) {
		if (armor_defenses.Count() > 0) {
			defenses = &armor_defenses;
			category = 1;
			BaseAreaMap = aarmor;
		} else if (ground_defenses.Count() > 0) {
			defenses = &ground_defenses;
			category = 2;
			BaseAreaMap = aground;
		} else if (air_defenses.Count() > 0) {
			defenses = &air_defenses;
			category = 0;
			BaseAreaMap = aair;
		} else {
			success = false;
		}
	}

	if (success) {

		/*
		 * Pick the defense to build: cheap buildings and buildings with a high
		 * value against the chosen category are favored.
		 */
		BuildingTypeClass * choice;
		if (defenses->Count() == 1) {
			choice = (*defenses)[0];
		} else {
			DiscreteDistributionClass<BuildingTypeClass> distribution;
			for (i = 0; i < defenses->Count(); i++) {
				BuildingTypeClass * type = (*defenses)[i];
				int weight = 10000 / std::max(1, type->Cost_Of(this));
				if (category == 2) {
					weight += type->AntiInfantryValue;
				} else if (category == 1) {
					weight += type->AntiArmorValue;
				} else {
					weight += type->AntiAirValue;
				}
				distribution.Add(type, weight);
			}
			choice = distribution.Sample();
		}

		/*
		 * A tower being armed is built itself, and the picked upgrade is queued at the
		 * following node instead.
		 */
		BuildingTypeClass * build_type;
		build_type = choice;
		if (arming_tower) {
			pending = choice;
			build_type = BuildingTypes[type_id];
		}

		Cell cell(0, 0);
		if (cells != NULL) {
			IndexClass<int, Cell> cellidx;
			DynamicVectorClass<Cell> cellvec;
			cellvec.Clear();
			for (i = 0; i < cells2[bestidx].Count(); i++) {
				Cell threat_cell = cells2[bestidx][i];
				cellidx.Add_Index(Base_Cell_Weight_By_Defense_Coverage(*this, threat_cell, i, -1), threat_cell);
			}
			for (i = 0; i < cellidx.Count(); i++) {
				cellvec.Add(cellidx.Fetch_By_Position(i));
			}
			cell = cellvec[0];
			cells->Delete_Index(cells->ID(cell));
		} else {
			cell = Where_To_Place_Building(build_type, Base_Cell_Weight_By_Defense_Coverage, 2 * bestidx);
		}

		if (cell == Cell(0, 0)) {
			success = false;
		} else if (pending != NULL) {
			Base.Nodes[nodeindex].CellID = cell;
			if (Base.Nodes[nodeindex + 1].Type == STRUCT_NONE) {
				Base.Nodes[nodeindex + 1].Type = (StructType)pending->HeapID;
				Base.Nodes[nodeindex + 1].CellID = cell;

				/*
				 * A wall node at this cell is now redundant -- remove it.
				 */
				if (cells != NULL) {
					BuildingTypeClass const * wall = Get_First_Acted(Rule->ConcreteWalls);
					for (i = Base.Nodes.Count() - 1; i >= 0; i--) {
						if (Base.Nodes[i].CellID == cell && Base.Nodes[i].Type == wall->HeapID) {
							Base.Nodes.Delete_Index(i);
							break;
						}
					}
				}
			}
		} else {
			Base.Nodes[nodeindex].Type = (StructType)build_type->HeapID;
			Base.Nodes[nodeindex].CellID = cell;
		}
	}

	delete[] aair;
	delete[] aarmor;
	delete[] aground;
	BaseAreaMap = NULL;

	return(success);
}


static TypeList<BuildingTypeClass const *> const & Side_Base_Defenses(int side)
{
	if (side >= 0 && side < Sides.Count() && Sides[side]->AIBaseDefenses.Count() > 0) {
		return(Sides[side]->AIBaseDefenses);
	}
	if (side == 0) {
		return(Rule->AlliedBaseDefenses);
	}
	if (side == 1) {
		return(Rule->SovietBaseDefenses);
	}
	return(Rule->ThirdBaseDefenses);
}


static DynamicVectorClass<BuildingTypeClass *> Collect_Anti_Defenses(HouseClass const & house, int BuildingTypeClass::* value, DynamicVectorClass<BuildingTypeClass const *> & owned)
{
	unsigned ownable = house.Acted_Mask();
	DynamicVectorClass<BuildingTypeClass *> defenses;

	TypeList<BuildingTypeClass const *> const & list = Side_Base_Defenses(house.Planning_Side());
	for (int i = list.Count() - 1; i >= 0; i--) {
		BuildingTypeClass * b = const_cast<BuildingTypeClass *>(list[i]);
		if (ownable & b->Ownable && b->*value > 0 && b->Level <= house.Control.TechLevel && house.AI_Has_Prerequisites(b, owned, owned.Count())) {
			defenses.Add(b);
		}
	}

	return(defenses);
}


/// <summary>
/// Fetches the anti-aircraft defenses this house could build.
/// The candidates come from the side's AI.BaseDefenses, or else the AlliedBaseDefenses,
/// SovietBaseDefenses or ThirdBaseDefenses list for this house's side. Only structures this house may own, that are within its tech
/// level, and whose prerequisites are already accounted for, are listed.
/// </summary>
/// <param name="owned">The structures to count as owned when testing prerequisites.</param>
/// <returns>Returns with the list of candidates, which may well be empty.</returns>
DynamicVectorClass<BuildingTypeClass *> HouseClass::Get_Anti_Air_Defense_Buildings(DynamicVectorClass<BuildingTypeClass const *> & owned) const
{
	return(Collect_Anti_Defenses(*this, &BuildingTypeClass::AntiAirValue, owned));
}


/// <summary>
/// Fetches the anti-armor defenses this house could build.
/// The candidates come from the side's AI.BaseDefenses, or else the AlliedBaseDefenses,
/// SovietBaseDefenses or ThirdBaseDefenses list for this house's side. Only structures this house may own, that are within its tech
/// level, and whose prerequisites are already accounted for, are listed.
/// </summary>
/// <param name="owned">The structures to count as owned when testing prerequisites.</param>
/// <returns>Returns with the list of candidates, which may well be empty.</returns>
DynamicVectorClass<BuildingTypeClass *> HouseClass::Get_Anti_Armor_Defense_Buildings(DynamicVectorClass<BuildingTypeClass const *> & owned) const
{
	return(Collect_Anti_Defenses(*this, &BuildingTypeClass::AntiArmorValue, owned));
}


/// <summary>
/// Fetches the anti-infantry defenses this house could build.
/// The candidates come from the side's AI.BaseDefenses, or else the AlliedBaseDefenses,
/// SovietBaseDefenses or ThirdBaseDefenses list for this house's side. Only structures this house may own, that are within its tech
/// level, and whose prerequisites are already accounted for, are listed.
/// </summary>
/// <param name="owned">The structures to count as owned when testing prerequisites.</param>
/// <returns>Returns with the list of candidates, which may well be empty.</returns>
DynamicVectorClass<BuildingTypeClass *> HouseClass::Get_Anti_Ground_Defense_Buildings(DynamicVectorClass<BuildingTypeClass const *> & owned) const
{
	return(Collect_Anti_Defenses(*this, &BuildingTypeClass::AntiInfantryValue, owned));
}


/// <summary>
/// Tells whether this house plays the Improved Computer AI or the advanced one, which rests on it. A campaign mission always plays Classic.
/// </summary>
bool HouseClass::Is_Improved_AI(void) const
{
	return(ComputerAI != ComputerAIType::CLASSIC && !Is_Human_Player());
}


bool HouseClass::Is_Advanced_AI(void) const
{
	return(ComputerAI == ComputerAIType::ADVANCED && !Is_Human_Player());
}


/// <summary>
/// Whether the advanced computer player plays this house and has had its first turn, which makes AdvancedAI.
/// </summary>
bool HouseClass::Runs_Advanced_AI(void) const
{
	return(Is_Advanced_AI() && AdvancedAI != nullptr);
}


/// <summary>
/// Whether the advanced computer player builds and leads the army of this house, which then makes no teams.
/// </summary>
bool HouseClass::Leads_Own_Army(void) const
{
	return(Runs_Advanced_AI() && AdvancedAI->Leads_Army());
}


HouseClass * HouseClass::Enemy_House(void) const
{
	return(Enemy >= HOUSE_FIRST && Enemy < Houses.Count() ? Houses[Enemy] : NULL);
}


/// <summary>
/// Whether a factory may start the fighter this house chose to make. The advanced computer player keeps to prerequisites and build
/// limits as a person does, and a choice stands for every factory of its kind until one of them is done with it. A choice that
/// does not hold any more is dropped, so the house makes another.
/// </summary>
bool HouseClass::May_Start_Choice(TechnoTypeClass const & type)
{
	if (!Leads_Own_Army() || !AdvancedAIRoles::Is_Fighter(type) || Can_Build_By_The_Rules(type)) {
		return(true);
	}
	switch (type.RTTI) {
		case RTTI_UNITTYPE: BuildUnit = UNIT_NONE; break;
		case RTTI_INFANTRYTYPE: BuildInfantry = INFANTRY_NONE; break;
		case RTTI_AIRCRAFTTYPE: BuildAircraft = AIRCRAFT_NONE; break;
		default: break;
	}
	return(false);
}


/// <summary>
/// Adds up what the house's enemies have in play, or for the advanced computer player what it has seen of that. Gatherers,
/// unarmed objects and spawned craft are left out; a spawned craft is part of the object that launches it.
/// </summary>
HouseClass::EnemyForceType HouseClass::Enemy_Force(void) const
{
	EnemyForceType force;
	auto add = [&](TechnoTypeClass const & type, Cell const & cell, int worth) {
		if (type.Is_Flyer()) {
			force.Air += worth;
			int const side = Base_Side(cell);
			if (side >= 0) {
				force.AirFrom[side] += worth;
			}
		} else if (type.RTTI == RTTI_INFANTRYTYPE) {
			force.Infantry += worth;
		} else {
			force.Armor += worth;
		}
	};
	if (Runs_Advanced_AI()) {
		for (SightingType const & sighting : AdvancedAI->What_It_Knows().Sightings()) {
			if (!sighting.Is_Building() && sighting.Is_Armed() && !sighting.Type->IsSpawned && !sighting.Type->IsResourceGatherer) {
				add(*sighting.Type, sighting.Place, sighting.Worth());
			}
		}
		return(force);
	}
	auto count = [&](FootClass const & foot) {
		HouseClass const & owner = *foot.House;
		TechnoTypeClass const & type = *foot.TClass;
		if (!foot.IsActive || foot.IsInLimbo || owner.IsDefeated || owner.Class->IsMultiplayPassive || Is_Ally(&owner)
			|| type.IsSpawned || type.IsResourceGatherer || !foot.Is_Weapon_Equipped()) {
			return;
		}
		add(type, foot.Get_Coord().As_Cell(), type.Raw_Cost());
	};
	for (int index = 0; index < Infantry.Count(); index++) count(*Infantry[index]);
	for (int index = 0; index < Units.Count(); index++) count(*Units[index]);
	for (int index = 0; index < Aircraft.Count(); index++) count(*Aircraft[index]);
	return(force);
}


/// <summary>
/// Raises the enemies' recent force to what they have now. An army that was lost in an attack is soon replaced, so
/// the house keeps counting on it for some minutes.
/// </summary>
/// <param name="fade">Take a share off the old figures first, as the periodic call does.</param>
void HouseClass::Remember_Enemy_Force(bool fade)
{
	EnemyForceType const now = Enemy_Force();
	auto remember = [fade](long long & recent, long long current) {
		recent = std::max(fade ? recent - (recent + 63) / 64 : recent, current);
	};
	remember(RecentEnemyForce.Infantry, now.Infantry);
	remember(RecentEnemyForce.Armor, now.Armor);
	remember(RecentEnemyForce.Air, now.Air);
	for (std::size_t side = 0; side < now.AirFrom.size(); side++) {
		remember(RecentEnemyForce.AirFrom[side], now.AirFrom[side]);
		remember(RecentBaseLosses[side].Infantry, 0);
		remember(RecentBaseLosses[side].Armor, 0);
		remember(RecentBaseLosses[side].Air, 0);
	}
}


/// <summary>
/// Tells whether the Improved Computer AI forms its next team now rather than wait out TeamDelays: its war factories or its
/// barracks have nothing to build, and there is money for it. It is looked at every ten seconds, after the first quarter of the delay.
/// </summary>
bool HouseClass::Has_Idle_Army_Production(void)
{
	if (!Is_Improved_AI() || (Frame + HeapID * TICKS_PER_SECOND) % (TICKS_PER_SECOND * 10) != 0) {
		return(false);
	}
	int const delay = Frames_Between_Teams();
	if (TeamTime > delay - delay / 4) {
		return(false);
	}
	return((BuildUnit == UNIT_NONE || BuildInfantry == INFANTRY_NONE) && Available_Money() >= Rule->AIAlternateProductionCreditCutoff);
}


/// <summary>
/// Gives the side of the base a cell lies on, as DirType::As_Dir4 numbers it, or -1 for the center.
/// </summary>
int HouseClass::Base_Side(Cell cell) const
{
	Cell const offset = cell - Base.PlacementCenter;
	return(offset == Cell(0, 0) ? -1 : DirType(Gamemd_Atan2((double)-offset.Y, (double)offset.X)).As_Dir4());
}


/// <summary>
/// Records a destroyed structure of this house by its side of the base and by the kind of attacker. A missile
/// counts as its launcher, and a structure that fires, such as a Grand Cannon, is left out because no defense stops it.
/// </summary>
void HouseClass::Remember_Base_Loss(BuildingClass const & building, TechnoClass const & killer)
{
	TechnoClass const & attacker = killer.TClass->IsMissileSpawn && killer.SpawnOwner != NULL ? *killer.SpawnOwner : killer;
	int const side = Base_Side(building.PositionCell);
	if (!Is_Improved_AI() || side < 0 || attacker.RTTI == RTTI_BUILDING || Is_Ally(attacker.House)) {
		return;
	}
	ForceKindsType & losses = RecentBaseLosses[side];
	(attacker.TClass->Is_Flyer() ? losses.Air : attacker.RTTI == RTTI_INFANTRY ? losses.Infantry : losses.Armor) += building.Class->Raw_Cost();
}


/// <summary>
/// Predicts the makeup of the enemy's forces.
/// The base defense planner consults these predictions to judge whether it is short of
/// anti-air, anti-armor or anti-infantry cover. Yuri's Revenge expects a third of each. The Improved
/// Computer AI follows what the enemies had lately, and always expects at least a sixth of each.
/// </summary>
void HouseClass::Calculate_Enemy_Predictions(void)
{
	EnemyInfantryForcePrediction = 0.33f;
	EnemyAirForcePrediction = 0.33f;
	EnemyArmorForcePrediction = 0.33f;
	if (!Is_Improved_AI()) {
		return;
	}

	Remember_Enemy_Force(false);
	EnemyForceType const & force = RecentEnemyForce;
	if (force.Infantry + force.Armor + force.Air <= 0) {
		return;
	}
	EnemyInfantryForcePrediction = force.Share(force.Infantry) / 300.0f;
	EnemyAirForcePrediction = force.Share(force.Air) / 300.0f;
	EnemyArmorForcePrediction = force.Share(force.Armor) / 300.0f;
}


/// <summary>
/// Plans a perimeter wall around the computer's base.
/// This routine surveys the edges of the base area and adds wall nodes to the base plan
/// wherever the ground will take them, setting a gate into the middle of any run long enough
/// to need one. GDI additionally gets a share of wall towers to man the finished line.
/// </summary>
void HouseClass::AI_Build_Wall(void)
{
	int index;

	Base.LastBaseAreaRect = Rect(Base.BaseAreaRect.X - 1, Base.BaseAreaRect.Y - 1, Base.BaseAreaRect.Width + 2, Base.BaseAreaRect.Height + 2);
	DynamicVectorClass<BaseNodeClass> wall_nodes;
	DynamicVectorClass<BaseNodeClass> gate_nodes;

	Cell start_cells[4] = {
		Cell(Base.LastBaseAreaRect.X, Base.LastBaseAreaRect.Y),
		Cell(Base.LastBaseAreaRect.X, Base.LastBaseAreaRect.Y + Base.LastBaseAreaRect.Height - 1),
		Cell(Base.LastBaseAreaRect.X, Base.LastBaseAreaRect.Y + 1),
		Cell(Base.LastBaseAreaRect.X + Base.LastBaseAreaRect.Width - 1, Base.LastBaseAreaRect.Y + 1)
	};

	Cell end_cells[4] = {
		Cell(Base.LastBaseAreaRect.X + Base.LastBaseAreaRect.Width, Base.LastBaseAreaRect.Y),
		Cell(Base.LastBaseAreaRect.X + Base.LastBaseAreaRect.Width, Base.LastBaseAreaRect.Y + Base.LastBaseAreaRect.Height - 1),
		Cell(Base.LastBaseAreaRect.X, Base.LastBaseAreaRect.Y + Base.LastBaseAreaRect.Height - 1),
		Cell(Base.LastBaseAreaRect.X + Base.LastBaseAreaRect.Width - 1, Base.LastBaseAreaRect.Y + Base.LastBaseAreaRect.Height - 1)
	};

	BuildingTypeClass const * wall = Get_First_Acted(Rule->ConcreteWalls);
	BuildingTypeClass const * ewgate = Get_First_Acted(Rule->EWGates);
	BuildingTypeClass const * nsgate = Get_First_Acted(Rule->NSGates);

	// A rule set that lists no wall for this house leaves nothing to plan; with no gate, the run keeps a three-cell gap.
	if (wall == NULL) {
		Base.BaseAreaRect = Base.LastBaseAreaRect;
		return;
	}

	BuildingTypeClass const * gates[] = { ewgate, ewgate, nsgate, nsgate };
	static const FacingType _step_facings[] = { FACING_E, FACING_E, FACING_S, FACING_S };
	static const FacingType _adjacent_facings[] = { FACING_N, FACING_S, FACING_W, FACING_E };
	Cell run_start(0, 0);
	int base_height = Map[Base.PlacementCenter].Height;

	for (index = 0; index < 4; index++) {
		Cell cell = start_cells[index];
		FacingType dir = _step_facings[index];

		int run_length = 0;
		bool in_run = false;
		int soft_blocked = 0;

		while (cell != end_cells[index]) {
			CellClass * cellptr = &Map[cell];
			CellClass * adjptr = &Map[Adjacent_Cell(cell, _adjacent_facings[index])];
			LandType land = cellptr->Land_Type();
			LandType adjland = adjptr->Land_Type();

			bool height_check = abs(cellptr->Height - base_height) <= 2;
			bool land_check = land != LAND_ROCK && land != LAND_WATER && land != LAND_ICE && adjland != LAND_ROCK && adjland != LAND_WATER && adjland != LAND_ICE;
			bool overlay_check = cellptr->Overlay == OVERLAY_NONE || OverlayTypes[cellptr->Overlay]->Can_Build_Over();
			bool building_check = cellptr->Cell_Building() == NULL && adjptr->Cell_Building() == NULL;
			bool terrain_check = cellptr->Cell_Terrain() == NULL && adjptr->Cell_Terrain() == NULL;
			bool ramp_check = cellptr->Ramp == 0;
			bool radar_check = Map.In_Local_Radar(cell);

			if (height_check && land_check && overlay_check && building_check && terrain_check && ramp_check && radar_check) {
				if (!in_run) {
					in_run = true;
					run_length = 1;
					run_start = cell;
				} else {
					run_length++;
				}
			} else {
				bool hard_blocked;
				if (height_check && land_check && building_check && terrain_check && radar_check) {
					hard_blocked = false;
					soft_blocked++;
				} else {
					hard_blocked = true;
					if (soft_blocked > 0) {
						hard_blocked = false;
						soft_blocked = 0;
					}
				}

				if (run_length >= 5 || !hard_blocked) {
					Cell node_cell = run_start;
					int placed = 0;
					Cell prev_cell = run_start;
					for (int gate_index = run_length / 2 - 1; placed < run_length; prev_cell = node_cell) {
						if (placed == gate_index && hard_blocked) {
							if (gates[index] != NULL) {
								gate_nodes.Add(BaseNodeClass(gates[index]->HeapID, node_cell));
							}
							placed += 3;
							Cell step1 = Adjacent_Cell(prev_cell, dir);
							Cell step2 = Adjacent_Cell(step1, dir);
							node_cell = Adjacent_Cell(step2, dir);
						} else {
							wall_nodes.Add(BaseNodeClass(wall->HeapID, node_cell));
							placed++;
							node_cell = Adjacent_Cell(prev_cell, dir);
						}
					}
				}

				run_length = 0;
				in_run = false;
			}

			cell = Adjacent_Cell(cell, dir);
		}

		if (run_length >= 5) {
			Cell node_cell = run_start;
			int placed = 0;
			Cell prev_cell = run_start;
			for (int gate_index = run_length / 2 - 1; placed < run_length; prev_cell = node_cell) {
				if (placed == gate_index) {
					if (gates[index] != NULL) {
						gate_nodes.Add(BaseNodeClass(gates[index]->HeapID, node_cell));
					}
					placed += 3;
					Cell step1 = Adjacent_Cell(prev_cell, dir);
					Cell step2 = Adjacent_Cell(step1, dir);
					node_cell = Adjacent_Cell(step2, dir);
				} else {
					wall_nodes.Add(BaseNodeClass(wall->HeapID, node_cell));
					placed++;
					node_cell = Adjacent_Cell(prev_cell, dir);
				}
			}
		}
	}

	for (index = 0; index < wall_nodes.Count(); index++) {
		Base.Nodes.Add(wall_nodes[index]);
	}

	for (index = 0; index < gate_nodes.Count(); index++) {
		Base.Nodes.Add(gate_nodes[index]);
	}

	SideClass const * side = Acted_Side();
	BuildingTypeClass const * tower = side != NULL ? Get_First_Acted(side->AIWallTowers) : NULL;
	if (tower != NULL) {
		for (index = 0; index < wall_nodes.Count(); index++) {
			Base.OuterCells.Add(wall_nodes[index].CellID);
		}

		double count = wall_nodes.Count() * 0.2;
		double max_count = (3 - Difficulty) * side->AIWallDefenseCoefficient + side->AIWallDefense;
		if (count >= max_count) {
			count = max_count;
		}

		int wall_defenses = (int)count;
		for (index = 0; index < wall_defenses; index++) {
			Base.Nodes.Add(BaseNodeClass(tower->HeapID, Cell(0, 0)));
			Base.Nodes.Add(BaseNodeClass((StructType)-1, Cell(0, 0)));
		}
	}

	Base.BaseAreaRect = Base.LastBaseAreaRect;
}


static bool Is_Drained_Plant(HouseClass const * house, BuildingClass const * b)
{
	return(b != NULL && b->House == house && !b->IsInLimbo && b->DrainingMe != NULL && b->Power_Output() > 0);
}


static bool Is_Local_Drain(BuildingClass const * b)
{
	return(b->DrainingMe->TClass->IsDrainLocal || b->TClass->IsDrainLocal);
}


/// <summary>
/// Tells whether an enemy is draining one of this house's power plants of all the house's power, as
/// HouseClass::UpdatePower (0x508C30) finds: a structure of the house that makes power has something
/// draining it, and neither sets Drain.Local.
/// </summary>
bool HouseClass::Is_Being_Drained(void) const
{
	if (!TechnoClass::DrainsExist) {
		return(false);
	}
	for (int i = 0; i < Buildings.Count(); i++) {
		BuildingClass const * b = Buildings[i];
		if (Is_Drained_Plant(this, b) && !Is_Local_Drain(b)) {
			return(true);
		}
	}
	return(false);
}


/// <summary>
/// Returns the power that Drain.Local drains take from this house (Ares): each drained plant's power, limited
/// first by the drainer's Drain.Amount and then by the plant's, where above zero is a most and below zero a least.
/// </summary>
int HouseClass::Local_Drain(void) const
{
	int total = 0;
	for (int i = 0; i < Buildings.Count(); i++) {
		BuildingClass const * b = Buildings[i];
		if (Is_Drained_Plant(this, b) && Is_Local_Drain(b)) {
			int amount = b->Power_Output();
			for (int limit : {b->DrainingMe->TClass->DrainAmount, b->TClass->DrainAmount}) {
				if (limit > 0) {
					amount = std::min(amount, limit);
				} else if (limit < 0) {
					amount = std::max(amount, -limit);
				}
			}
			total += amount;
		}
	}
	return(total);
}


/// <summary>
/// Starts a power blackout that lasts the given number of frames and requests a power recalculation.
/// Frames of 0 clears a running blackout when the house next runs its AI.
/// </summary>
void HouseClass::Start_Power_Blackout(int frames)
{
	PowerBlackout = frames;
	IsPowerBlackout = true;
	RecalcPower = true;
}


/// <summary>
/// Starts a radar blackout that lasts the given number of frames and requests a radar recalculation.
/// Frames of 0 clears a running blackout when the house next runs its AI.
/// </summary>
void HouseClass::Start_Radar_Blackout(int frames)
{
	RadarBlackout = frames;
	IsRadarBlackout = true;
	RecalcRadar = true;
}


/// <summary>
/// Recalculates the power output and drain of this house.
/// This routine tallies every structure the house has running and then refreshes whatever
/// depends on the result -- factory speed and super weapon availability among them. An
/// undiscovered structure contributes nothing while the player is still to find it.
/// </summary>
void HouseClass::Recalc_Power_Drain(void)
{
	bool was_low_power = Power_Fraction() < 1.0;

	RecalcPower = false;
	Power = 0;
	Drain = 0;

	for (int i = 0; i < Buildings.Count(); i++) {
		BuildingClass * b = Buildings[i];
		if (b && b->House == this && b->Is_In_Service() && b->IsDown) {
			if (Is_Player_Control() && !b->DiscoveredBy[PlayerPtr] && Session.Type == GAME_NORMAL) continue;
			Power += Buildings[i]->Power_Output();
			Drain += b->Power_Drain();
		}
	}

	Add_Unit_Power(*this);

	// A spy's blackout, or a power-producing structure being drained, leaves the house's structures
	// making nothing, as HouseClass::UpdatePower (0x508C30) and BuildingClass::IsPowerOnline do.
	if (IsPowerBlackout || Is_Being_Drained()) {
		Power = 0;
	} else if (int const local = Local_Drain(); local > 0) {
		AUTOTEST_LOG("local drain %s power %d less %d\n", Class->Name(), Power, local);
		Power = std::max(Power - local, 0);
	}

	// A running Battery superweapon adds its power whatever the base is doing.
	Power += Battery_Power();

	// Auxiliary power comes the same way. A negative total is a drain of its own, so a house whose structures use no
	// power is on low power too: Mental Omega's EREALITY and AHYST wait for that on houses with no drain.
	Power += std::max(AuxiliaryPower, 0);
	Drain -= std::min(AuxiliaryPower, 0);

	// EnablePowerSurplus (Phobos). Without it the house keeps no surplus, as in gamemd.
	if (Rule->PhobosKeys.IsPowerSurplusEnabled) {
		int const scale = Rule->PhobosKeys.PowerSurplusScale;
		PowerSurplus = scale > 0 ? (int)(Rule->PowerSurplus * (Drain / (double)scale)) : Rule->PowerSurplus;
		AUTOTEST_LOG("power surplus %s drain %d surplus %d\n", Class->Name(), Drain, PowerSurplus);
	}

	Adjust_House_Power(this);
	Recalc_House_Factories(this);

	// A firestorm defense a trigger raised does not outlast the power it needs.
	if (IsFirestormFromTrigger && Power_Fraction() < 1.0) {
		AUTOTEST_LOG("  firestorm of %s dropped for lack of power\n", Class->Name());
		Deactivate_Firestorm();
	}

	if (was_low_power != (Power_Fraction() < 1.0)) {
		Update_Present_Super_Weapons();
	}

	RecalcRadar = true;
}


/// <summary>
/// Determines whether the radar map should be available.
/// This routine is called after anything that might switch the radar on or off -- a change
/// in power, an ion storm, or the loss of the radar structure itself. The tactical map is
/// told to raise or lower the radar to suit. Only the player's house has a radar to manage.
/// It then refreshes the spy satellite reveal of this house.
/// </summary>
void HouseClass::Recalc_Radar_Availability(void)
{
	RecalcRadar = false;

	if (this == PlayerPtr) {
		// A player given the whole map keeps the radar through storms, blackouts and losses.
		bool radar_on = Session.ObiWan != 0 || Is_Watching_Match();

		if (radar_on) {
			// The match being watched settles it.
		} else if (RadarMode == RADAR_ALWAYS || RadarMode == RADAR_NEVER) {
			radar_on = RadarMode == RADAR_ALWAYS;
		} else if (RadarMode == RADAR_FREE) {
			radar_on = !IsRadarBlackout;
		} else if (!IonStormClass::Is_Ion_Storm_Active() && !IsRadarBlackout) {
			// A scenario's free radar needs no power (0x508E44).
			if (Scen->IsFreeRadar) {
				radar_on = true;
			} else if (Power >= Drain) {
				for (int i = 0; i < Buildings.Count(); i++) {
					BuildingClass * b = Buildings[i];
					if (b && b->House == this && b->IsOn && b->Class->IsRadar && b->Is_In_Service() && b->IsDown && !b->Is_Radar_Jammed()) {
						if (Is_Player_Control() && !b->DiscoveredBy[PlayerPtr] && Session.Type == GAME_NORMAL) continue;
						if (b->CurrentMission != MISSION_DECONSTRUCTION && b->MissionQueue != MISSION_DECONSTRUCTION) {
							if (b->StunDuration == 0) {
								radar_on = true;
							}
							break;
						}
					}
				}
			}
		}

		if (Map.Is_Radar_Existing() != radar_on) {
			Map.Toggle_Radar(radar_on);
			if (AutoTest_Active()) {
				DebugString("AUTOTEST radar frame %d is now %s\n", Frame, radar_on ? "on" : "off");
			}
		}
	}

	Update_Spy_Satellite();
}


// The satellite's reveal is part of the match, so the houses of all players are rechecked, not only the local one's.
void HouseClass::Recheck_All_Radars(void)
{
	for (int index = 0; index < Houses.Count(); index++) {
		Houses[index]->RecalcRadar = true;
	}
}


void HouseClass::Update_Spy_Satellite(void)
{
	/*
	 * A working spy satellite structure shows its owner the whole map, and losing the last one
	 * shrouds the map again, as gamemd's FUN_00508F60 does.
	 */
	bool spysat = false;
	for (int i = 0; i < Buildings.Count(); i++) {
		BuildingClass * b = Buildings[i];
		if (b != NULL && b->House == this && b->Class->IsSpySat && b->Is_In_Service() && b->IsDown && b->Is_Powered_On() && !b->Is_Radar_Jammed()) {
			if (Is_Player_Control() && !b->DiscoveredBy[PlayerPtr] && Session.Type == GAME_NORMAL) continue;
			if (b->CurrentMission != MISSION_DECONSTRUCTION && b->MissionQueue != MISSION_DECONSTRUCTION) {
				spysat = true;
				break;
			}
		}
	}
	if (spysat && !IsSpySatActive) {
		Map.Reveal_The_Map(this);
		IsSpySatActive = true;
		if (this == PlayerPtr) {
			Sound_Effect(Rule->SpySatActivationSound);
		}
	} else if (!spysat && IsSpySatActive) {
		Map.Shroud_The_Map(this);
		IsSpySatActive = false;
		if (this == PlayerPtr) {
			Sound_Effect(Rule->SpySatDeactivationSound);
		}
	}
}


/// <summary>
/// Fetches an unused waypoint path for this house.
/// This routine is used when the player starts plotting a fresh patrol or move path and
/// needs somewhere to record it.
/// </summary>
/// <returns>Returns with the path found, or PATH_NONE if every path is already in use.</returns>
PathType HouseClass::New_Waypoint_Path(void) const
{
	for (int i = 0; i < PATH_COUNT; i++) {
		WaypointPathClass * path = Paths[i];
		if (path == NULL || path->Waypoint_Count() == 0) {
			return((PathType)i);
		}
	}
	return(PATH_NONE);
}


/// <summary>
/// May another waypoint be added to the selected path?
/// This routine is used by the waypoint plotting mode to decide whether the player is
/// allowed to drop another marker. A path that has reached its length limit, or that is
/// already being traveled, is closed to additions.
/// </summary>
/// <returns>bool; Can the currently selected path take another waypoint?</returns>
bool HouseClass::Can_Add_Waypoint_To_Path(void) const
{
	if (SelectedPath < 0 || SelectedPath >= PATH_COUNT) return(false);
	WaypointPathClass * path = Paths[SelectedPath];
	return(path->Waypoint_Count() < Rule->MaxWaypointPathLength && path->Current_Waypoint() == -1);
}


/// <summary>
/// Enables threat rating for this house.
/// A threat rating structure lets the house weigh targets by the coefficients of the unit
/// doing the choosing rather than by the blunt default rules. This routine is called when
/// such a structure comes into the house's possession.
/// </summary>
void HouseClass::Activate_Threat_Node(void)
{
	IsThreatRatingNodeActive = true;
}


/// <summary>
/// Brings a production factory back in line with what may still be built.
/// This routine is called whenever the house gains or loses something that changes its build
/// options. Objects that can no longer be built are dropped from the queue, production of a
/// now illegal object is abandoned, and an object that is merely unavailable for the moment
/// is suspended until it may proceed again.
/// </summary>
/// <param name="rtti">Which of the house's factories to bring up to date.</param>
/// <param name="naval">Whether the unit type's factory is the ship factory rather than the vehicle factory.</param>
void HouseClass::Update_Factories(RTTIType rtti, bool naval)
{
	if (rtti == RTTI_NONE) {
		return;
	}

	// A building type has a structure factory and a defense factory; both are brought up to date.
	int const slots = (rtti == RTTI_BUILDINGTYPE) ? 2 : 1;

	for (int slot = 0; slot < slots; slot++) {
		FactoryClass * factory = Fetch_Factory(rtti, slot == 0 ? BUILDCAT_DONTCARE : BUILDCAT_COMBAT, naval);
		if (factory == NULL) continue;

		for (int i = factory->QueuedObjects.Count() - 1; i >= 0; i--) {
			TechnoTypeClass const * ttype = factory->QueuedObjects[i];
			if (ttype->Who_Can_Build_Me(true, false, true, this) == NULL) {
				factory->QueuedObjects.Delete_Index(i);
			}
		}
		if (factory->Object != NULL) {
			if (factory->Object->TClass->Who_Can_Build_Me(true, false, true, this) == NULL) {
				factory->Abandon();
				factory->Resume_Queue();
			} else {
				if (factory->Object->TClass->Who_Can_Build_Me(true, true, true, this) == NULL) {
					factory->Suspend(false);
					if (PlayerPtr == this) {
						Map.SidebarClass::IsToRedraw = true;
						Map.IsToBlitSidebar = true;
						Map.Flag_To_Redraw();
						Map.Flag_Strips_To_Redraw();
					}
				} else {
					if (factory->IsSuspended && !factory->IsOnHold) {
						factory->Start(false);
					}
				}
			}
		}
		if (factory->Object == NULL && factory->QueuedObjects.Count() == 0) {
			delete factory;
		}
	}
}


/// <summary>
/// Records that another house has spied upon this house's radar.
/// When it is the player doing the spying, this routine also reveals the map around
/// everything this house owns, since a spied radar hands its owner a look at the entire
/// force.
/// </summary>
/// <param name="house">The house that performed the spying.</param>
void HouseClass::Update_Spied_Radar(HouseClass * house)
{
	RadarSpied.Set(house);
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass * obj = Technos[index];
		if (obj && !obj->IsInLimbo && obj->House == this) {
			obj->Look();
		}
	}
	if (house == PlayerPtr) {
		Map.Flag_To_Redraw(GS_REDRAW_ALL);
	}
}


/// <summary>
/// Clears the anger this house holds against another house.
/// This routine is used when a grudge should be dropped -- when an alliance is formed, for
/// example. The house reconsiders which enemy it hates most as a result.
/// </summary>
/// <param name="house">The house to be forgiven.</param>
void HouseClass::Clear_Anger(HouseClass const * house)
{
	for (int i = 0; i < AngerNodes.Count(); i++) {
		if (AngerNodes[i].House == house) {
			Add_Anger(-AngerNodes[i].Level, house);
			break;
		}
	}
}


/// <summary>
/// Gives this house's threat map a number that no threat map had before, so that what was worked out from the map
/// that stood until now is not used again. Call this whenever a value of Regions may change.
/// </summary>
void HouseClass::Note_Threat_Change(void)
{
	static unsigned int _last = 0;
	ThreatMapID = ++_last;
}


/// <summary>
/// Rebuilds this house's threat map.
/// Every object that this house has reason to fear adds its risk rating to the map region
/// it stands in. The computer consults the resulting map whenever it needs to know which
/// parts of the world are dangerous -- for target selection, base planning and team
/// routing alike.
/// </summary>
void HouseClass::Recalc_Threat_Regions(void)
{
	int i;

	Note_Threat_Change();
	for (i = 0; i < MAP_TOTAL_REGIONS; i++) {
		Regions[i].Reset_Threat();
	}

	for (i = Technos.Count() - 1; i >= 0; i--) {
		TechnoClass * techno = Technos[i];

		// A dead object and one off the map are no threat (HouseClass::AdjustThreats, 0x509400).
		if (!techno->IsActive || techno->IsInLimbo) {
			continue;
		}
		int risk = techno->Risk();

		if (risk > 0) {
			if ((techno->RTTI == RTTI_INFANTRY || techno->RTTI == RTTI_UNIT || techno->RTTI == RTTI_AIRCRAFT) && techno != NULL) {
				FootClass * foot = (FootClass *)techno;
				if (foot->LastAdjacencyCell != CELL_NONE) {
					int region = Map.Cell_Region(foot->LastAdjacencyCell);
					if (foot->House != this && (!Is_Human_Player() || !Is_Ally(foot->House))) {
						Adjust_Threat(region, risk);
					}
				}
			} else {
				int region = Map.Cell_Region(techno->Get_Cell_Ptr()->CellID);
				Adjust_Threat(region, risk);
			}
		}
	}
}


/// <summary>
/// Counts the teams of a given type that this house owns.
/// This routine is used by the team creation logic so that a team type's allowed count is
/// not exceeded.
/// </summary>
/// <returns>Returns with the number of teams of that type belonging to this house.</returns>
int HouseClass::Owned_Team_Count(TeamTypeClass const * teamtype) const
{
	int count = 0;
	for (int i = Teams.Count() - 1; i >= 0; i--) {
		TeamClass * team = Teams[i];
		if (team && team->House == this && teamtype == team->Class) {
			count++;
		}
	}
	return(count);
}


/// <summary>
/// Can this house field the specified team type?
/// Every member of the team's task force must be something one of this house's factories can
/// produce, whether or not the house meets the member's prerequisites and tech level yet
/// (HouseClass team test, 0x509610).
/// In a campaign game, an existing recruitable unit of that type serves as well, so that a house
/// can still assemble teams from what it happens to own.
/// </summary>
/// <returns>bool; Can the team be created by this house?</returns>
bool HouseClass::Can_Create_Team(TeamTypeClass const * teamtype)
{
	if (teamtype != NULL && teamtype->TaskForce != NULL) {
		for (int i = 0; i < teamtype->TaskForce->ClassCount; i++) {
			TechnoTypeClass const * ttype = teamtype->TaskForce->Members[i].Class;
			if (ttype == NULL || ttype->Who_Can_Build_Me(true, true, false, this) == NULL) {
				if (Session.Type != GAME_NORMAL) return(false);
				bool found = false;
				for (int j = Feet.Count() - 1; j >= 0; j--) {
					FootClass * foot = Feet[j];
					if (foot->House == this && ttype == foot->TClass && teamtype->Can_Recruit(foot, this)) {
						found = true;
						break;
					}
				}
				if (!found) return(false);
			}
		}
		return(true);
	}
	return(false);
}


/// <summary>
/// Updates what the computer is willing to spend its money on.
/// A hard up computer house alternates between structures and units rather than trying to
/// pay for both at once, favoring whichever it did not just finish, and it will insist
/// on structures while it lacks a barracks or a war factory or is running short of power.
/// Once the treasury recovers it goes back to building everything.
/// </summary>
/// <param name="type">The RTTI type of the object production has just dealt with.</param>
void HouseClass::Update_Production_Mode(RTTIType type)
{
	if (Is_Human_Player() || Session.Type == GAME_NORMAL) return;

	switch (ProductionMode) {
		case BUILDINGS:
			if (Available_Money() < Rule->AIAlternateProductionCreditCutoff) {
				if (type == RTTI_BUILDING) {
					ProductionMode = UNITS;
				}
			} else {
				ProductionMode = EVERYTHING;
			}
			break;

		case UNITS:
			if (Available_Money() < Rule->AIAlternateProductionCreditCutoff) {
				bool hasbarracks = Owns_Any(ABQuantity, Rule->BuildBarracks);
				bool hasweapons = Owns_Any(ABQuantity, Rule->BuildWeapons);

				if (!hasweapons || !hasbarracks || Drain > Power || Random_Pick(0, 1) == 0) {
					if (type != RTTI_BUILDING) {
						ProductionMode = BUILDINGS;
					}
				}
			} else {
				ProductionMode = EVERYTHING;
			}
			break;

		case NOTHING:
			if (Available_Money() > Rule->AIAlternateProductionCreditCutoff) {
				ProductionMode = EVERYTHING;
			}
			break;

		case EVERYTHING:
			if (Available_Money() < Rule->AIAlternateProductionCreditCutoff) {
				ProductionMode = (type == RTTI_BUILDING) ? UNITS : BUILDINGS;
			}
			break;
	}
}


/// <summary>
/// Fires the super weapon at a cell that a target picker found. CELL_NONE means no target was
/// found, and nothing fires.
/// </summary>
void HouseClass::Fire_Super_At(SuperClass * super, Cell const & cell)
{
	if (cell != CELL_NONE) {
		Place_Special_Blast((SuperWeaponType)SuperWeapon.ID(super), cell);
	}
}


/// <summary>
/// Handles the computer's use of its charged super weapons.
/// This routine is called from the house AI. Every super weapon that has finished
/// charging is handed to the handler for its type, which picks a target and fires it.
/// Human houses are left to fire their own.
/// </summary>
void HouseClass::AI_Super_Weapons(void)
{
	if (Debug_Ai_Stopped(this, true)) return;

	if (!Is_Human_Player()) {
		for (int i = 0; i < SuperWeapon.Count(); i++) {
			SuperClass * super = SuperWeapon[i];

			// A charge-drain weapon stays ready while it drains; firing it again would switch it off.
			if (super != NULL && super->Is_Ready() && !super->Is_Drain_Active()) {

				// A weapon that names its own targeting rules (SW.AITargeting), and the Ares behaviors, pick their target by them.
				if (Super_Weapon_Uses_Chosen_Target(super)) {
					Cell chosen = CELL_NONE;
					if (Pick_Super_Target(super, chosen)) {
						Place_Special_Blast((SuperWeaponType)SuperWeapon.ID(super), chosen);
					}
					continue;
				}

				if (!Super_Constraints_Hold(super)) continue;

				/*
				**	A trigger action can aim the missile, the storm and the support powers at a cell of
				**	its own, with no need for the computer to find a target. The missile and the storm
				**	still need an enemy.
				*/
				Cell const preferred = Preferred_Super_Cell(super, SuperRules::AIPreference::Offensive);
				if (preferred != CELL_NONE) {
					bool aimed = false;
					switch (super->Class->Type) {
						case SUPER_PARA_DROP:
						case SUPER_AMER_PARA_DROP:
						case SUPER_SPY_PLANE:
						case SUPER_PSYCHIC_REVEAL:
							aimed = true;
							break;

						case SUPER_MULTI_MISSILE:
							// A nuke needs an enemy even when aimed (HouseClass::AI_TryFireSW).
							aimed = Enemy != HOUSE_NONE;
							if (!aimed) continue;
							break;

						case SUPER_LIGHTNING_STORM:
							// One storm at a time, and an enemy (HouseClass::Fire_LightningStorm).
							aimed = !LightningStormClass::Is_Active_Or_Pending() && Enemy != HOUSE_NONE;
							if (!aimed) continue;
							break;

						default:
							break;
					}
					if (aimed) {
						Place_Special_Blast((SuperWeaponType)SuperWeapon.ID(super), preferred);
						continue;
					}
				}

				switch (super->Class->Type) {

					case SUPER_MULTI_MISSILE: {
						// The nuke aims as the lightning storm does (the Nuke case of HouseClass::AI_TryFireSW).
						Fire_Super_At(super, Pick_Strike_Target());
						break;
					}

					case SUPER_ION_CANNON: {
						Fire_Super_At(super, Pick_Ion_Cannon_Target());
						break;
					}

					case SUPER_HUNTER_SEEKER:
						AI_Hunter_Seeker(super);
						break;

					case SUPER_CHEM_MISSILE:
						AI_Chem_Missile(super);
						break;

					case SUPER_DROP_PODS:
						AI_Drop_Pods(super);
						break;

					case SUPER_PARA_DROP:
					case SUPER_AMER_PARA_DROP:
					case SUPER_SPY_PLANE:
					case SUPER_PSYCHIC_REVEAL: {
						bool const reveals = super->Class->Type == SUPER_SPY_PLANE || super->Class->Type == SUPER_PSYCHIC_REVEAL;
						if (reveals && Runs_Advanced_AI()) {
							Fire_Super_At(super, AdvancedAI->Place_To_Aim(AdvancedAITargets::AimType::REVEAL));
							break;
						}
						Fire_Super_At(super, Pick_Drop_Target());
						break;
					}

					case SUPER_PSYCHIC_DOMINATOR: {
						// One blast at a time, only against an enemy, and not while a trigger aims the house (HouseClass::Fire_PsyDom).
						if (!PsychicDominatorClass::Is_Active() && Enemy != HOUSE_NONE && PreferredTargetCell == CELL_NONE) {
							Fire_Super_At(super, Pick_Dominator_Target());
						}
						break;
					}

					case SUPER_GENETIC_CONVERTER: {
						// Not while a trigger aims the house (HouseClass::Fire_GenMutator).
						Fire_Super_At(super, PreferredTargetCell == CELL_NONE ? Pick_Mutator_Target() : CELL_NONE);
						break;
					}

					case SUPER_FORCE_SHIELD: {
						if (Leads_Own_Army()) {
							Fire_Super_At(super, AdvancedAI->Place_To_Aim(AdvancedAITargets::AimType::HOME));
							break;
						}
						// Wanted over the defensive cell, for AISuperDefenseFrames after it was set, unless a second cell is fixed (HouseClass::AI_TryFireSW).
						Cell cell = PreferredDefensiveCell2;
						if (cell == CELL_NONE) {
							if (PreferredDefensiveCell == CELL_NONE || PreferredDefensiveCellStartTime + Rule->AISuperDefenseFrames <= Frame) {
								break;
							}
							cell = PreferredDefensiveCell;
						}
						Place_Special_Blast((SuperWeaponType)SuperWeapon.ID(super), cell);
						break;
					}

					case SUPER_IRON_CURTAIN:
						// The other computer players leave it to their teams, which the advanced one does without.
						if (Leads_Own_Army()) {
							Fire_Super_At(super, AdvancedAI->Place_To_Aim(AdvancedAITargets::AimType::SHIELD));
						}
						break;

					case SUPER_CHRONOSPHERE:
						if (Leads_Own_Army()) {
							AdvancedAI->Chronoshift(*super);
						}
						break;

					case SUPER_LIGHTNING_STORM:
						// One storm at a time (HouseClass::Fire_LightningStorm).
						if (!LightningStormClass::Is_Active_Or_Pending()) {
							Fire_Super_At(super, Pick_Strike_Target());
						}
						break;

					default:
						break;
				}
			}
		}
	}
}


static bool Is_Compass_Edge(SourceType edge)
{
	return(edge >= SOURCE_NORTH && edge <= SOURCE_WEST);
}


/// <summary>
/// Fetches the map edge this house's support planes fly in from and its retreating planes head
/// for (HouseClass::SendParadropPlanes 0x65E660, SendAirstrikePlanes 0x65E850, SendSpyPlanes
/// 0x65EAB0, and AircraftClass::Mission_Retreat 0x415A50). That is the house's Edge when it names
/// a compass edge; otherwise it is Base_Edge.
/// </summary>
SourceType HouseClass::Entry_Edge(void) const
{
	if (Is_Compass_Edge(Control.Edge)) {
		return(Control.Edge);
	}
	if (Is_Compass_Edge(Base_Edge)) {
		return(Base_Edge);
	}
	return(SOURCE_NORTH);
}


/// <summary>
/// Fetches the edge a spy plane leaves by, which is opposite Base_Edge
/// (AircraftClass::Mission_SpyPlaneApproach 0x4155F0 and Mission_SpyPlaneOverfly 0x4157C0, through
/// FUN_0050DAC0). An out-of-range Base_Edge gives north, as FUN_0050DAC0 does.
/// </summary>
SourceType HouseClass::Opposite_Base_Edge(void) const
{
	static SourceType const _opposite[4] = {SOURCE_SOUTH, SOURCE_WEST, SOURCE_NORTH, SOURCE_EAST};
	if (Is_Compass_Edge(Base_Edge)) {
		return(_opposite[Base_Edge]);
	}
	return(SOURCE_NORTH);
}


/// <summary>
/// Fetches the Edge setting for reinforcements and other ground arrivals. SOURCE_NONE reads as
/// north; any other value is returned unchanged.
/// </summary>
SourceType HouseClass::Starting_Edge(void) const
{
	if (Control.Edge == SOURCE_NONE) {
		return(SOURCE_NORTH);
	}
	return(Control.Edge);
}


/// <summary>
/// Recomputes which edge of the local area this house's base lies nearest (HouseClass::Edge,
/// 0x577C, set by FUN_0050DB00). When factory is the primary factory for buildings, its position is
/// the base. Otherwise the base is the house's primary construction yard, or else its last
/// construction yard, or else its first other building. Base_Edge keeps its value when the house has
/// no building to measure from.
/// </summary>
/// <param name="factory">The factory just made primary, or NULL when the house is only refreshed.</param>
void HouseClass::Update_Base_Edge(BuildingClass const * factory)
{
	Coord base(0, 0, 0);
	bool have_base = false;
	Coord fallback(0, 0, 0);
	bool have_fallback = false;

	if (factory != NULL && factory->IsLeader && factory->Class->ToBuild == RTTI_BUILDINGTYPE) {
		base = factory->Center_Coord();
		have_base = true;
	} else {
		for (int index = 0; index < Buildings.Count(); index++) {
			BuildingClass const * building = Buildings[index];
			if (building->House != this || building->IsInLimbo) {
				continue;
			}
			if (building->Class->IsConstructionYard) {
				base = building->Center_Coord();
				have_base = true;
				if (building->IsLeader) {
					break;
				}
			} else if (!have_fallback) {
				fallback = building->Center_Coord();
				have_fallback = true;
			}
		}
	}

	if (!have_base) {
		if (!have_fallback) {
			return;
		}
		base = fallback;
	}

	// The four edge midpoints of the local area, in cell space (FUN_0050DB00's anchors).
	Cell const cell = base.As_Cell();
	int const width = Map.LocalRect.Width;
	int const height = Map.LocalRect.Height;
	Cell const north = Map.LocalRect_To_Cell(Cell(width / 2, 1));
	Cell const east = Map.LocalRect_To_Cell(Cell(width, height));
	Cell const south = Map.LocalRect_To_Cell(Cell(width / 2, height * 2));
	Cell const west = Map.LocalRect_To_Cell(Cell(0, height));

	int const d_north = Gamemd_Length_2D(cell.X - north.X, cell.Y - north.Y);
	int const d_east = Gamemd_Length_2D(cell.X - east.X, cell.Y - east.Y);
	int const d_south = Gamemd_Length_2D(cell.X - south.X, cell.Y - south.Y);
	int const d_west = Gamemd_Length_2D(cell.X - west.X, cell.Y - west.Y);

	// On a tie, north wins over east, east over south, and south over west.
	if (d_east < d_north || d_south < d_north || d_west < d_north) {
		if (d_south < d_east || d_west < d_east) {
			Base_Edge = (d_west < d_south) ? SOURCE_WEST : SOURCE_SOUTH;
		} else {
			Base_Edge = SOURCE_EAST;
		}
	} else {
		Base_Edge = SOURCE_NORTH;
	}
}


/// <summary>
/// Brings one plane of the type in from this house's map edge, or from the start cell when one is
/// given, to carry out the mission against the target object, or the target cell without one,
/// carrying count soldiers or vehicles of the type given and the cargo chain given
/// (HouseClass::SendParadropPlanes, 0x65E660). Returns the plane, or NULL when it cannot be placed;
/// the cargo is then left as it was.
/// </summary>
AircraftClass * HouseClass::Send_Plane(AircraftTypeClass const * type, MissionType mission, Cell const & target, TechnoTypeClass const * passengers, int count, AbstractClass * target_object, FootClass * cargo, Cell const & start)
{
	if (type == NULL) {
		return(NULL);
	}
	Cell const cell = start != CELL_NONE ? start : Plane_Edge_Cell(type, Entry_Edge(), target, false);
	if (cell == CELL_NONE) {
		return(NULL);
	}

	AircraftClass * plane;
	{
		ScenarioInitScope const scope;
		plane = static_cast<AircraftClass *>(type->Create_One_Of(this));
	}
	if (plane == NULL) {
		return(NULL);
	}
	plane->IsALoaner = true;

	Coord const entry = Plane_Start_Coord(type, cell, Coord(target, 0));
	DirType facing;
	facing.Direction(entry, Coord(target, 0));
	bool placed;
	{
		ScenarioInitScope const scope;
		placed = plane->Unlimbo(entry, facing.As_Dir256());
	}
	if (!placed) {
		delete plane;
		return(NULL);
	}
	if (type->Unit.Plane.SpawnHeight) {
		plane->Set_Height_AGL(*type->Unit.Plane.SpawnHeight);
	}
	plane->Assign_Target(target_object != NULL ? target_object : &Map[target]);
	plane->Assign_Mission(mission);

	if (passengers != NULL) {
		plane->Passenger = true;
		for (int index = 0; index < count; index++) {
			FootClass * trooper = static_cast<FootClass *>(passengers->Create_One_Of(this));
			if (trooper == NULL) {
				break;
			}
			plane->Cargo.Attach(trooper);
		}
	}
	if (cargo != NULL) {
		plane->Passenger = true;
		plane->Cargo.Attach_Group(cargo);
	}
	plane->Commence();
	return(plane);
}


/// <summary>
/// Fetches the PDPLANE aircraft type that carries paratroopers.
/// </summary>
/// <returns>Returns with the PDPLANE type, or NULL when the rules define no PDPLANE aircraft.</returns>
AircraftTypeClass const * Paradrop_Plane_Type(void)
{
	AircraftType const plane = AircraftTypeClass::From_Name("PDPLANE");
	return(plane != AIRCRAFT_NONE ? AircraftTypes[plane] : NULL);
}


/// <summary>
/// Fetches the aircraft that carries the paratroopers of a house: the ParaDrop.Aircraft of its country, else of its side
/// (Ares), else PDPLANE.
/// </summary>
AircraftTypeClass const * Paradrop_Plane_Type(HouseClass const * house)
{
	if (house->Class->ParaDrop.Aircraft != NULL) {
		return(house->Class->ParaDrop.Aircraft);
	}
	int const side = house->Planning_Side();
	if (side >= 0 && side < Sides.Count() && Sides[side]->ParaDrop.Aircraft != NULL) {
		return(Sides[side]->ParaDrop.Aircraft);
	}
	return(Paradrop_Plane_Type());
}


/// <summary>
/// Picks where a computer house drops paratroopers or reveals the map (HouseClass::Fire_ParaDrop).
/// When the house's preferred target is Anything, the drop lands near the starting cell of its
/// enemy's base, or of its own base when it has no enemy, on clear ground for a five by five group,
/// two cells further south-east. Any other preferred quarry is aimed at by Pick_Target_By_Type, and
/// that cell is used as it is.
/// </summary>
/// <returns>Returns with the cell to aim at, or CELL_NONE when no target of its quarry is found.
/// A house with no base has the origin as its starting cell, as gamemd's Fire_ParaDrop does.</returns>
Cell HouseClass::Pick_Drop_Target(void)
{
	if (Runs_Advanced_AI()) {
		return(AdvancedAI->Place_To_Aim(AdvancedAITargets::AimType::DROP));
	}
	if (PreferredTarget != QUARRY_ANYTHING) {
		return(Pick_Target_By_Type(PreferredTarget));
	}

	HouseClass * target = Enemy != HOUSE_NONE ? Houses[Enemy] : this;
	Cell cell = Map.Nearby_Location(target->Starting_Cell_Or_Default(), SPEED_FOOT, -1, MZONE_NORMAL, false, Point2D(5, 5));
	cell = cell + Cell(2, 2);
	// gamemd adds the offset before it compares the cell with CELL_NONE, so a failed search aims at (2, 2).
	return(cell);
}


// Returns the cell of the object with the highest count_at score, or CELL_NONE when that score is 0 or
// the cell is off the local radar. Objects are visited from the last index to the first, so a tie goes
// to the object visited first.
template<typename T, typename CountFn>
static Cell Best_Cell_By_Count(DynamicVectorClass<T *> const & objects, CountFn count_at)
{
	Cell best_cell = CELL_NONE;
	int best = 0;
	for (int index = objects.Count() - 1; index >= 0; index--) {
		T * object = objects[index];
		if (object->IsInLimbo) continue;

		Cell const center = object->Get_Cell();
		int count = count_at(object, center);
		if (count > best) {
			best = count;
			best_cell = center;
		}
	}
	if (best == 0 || !Map.In_Local_Radar(best_cell)) {
		return(CELL_NONE);
	}
	return(best_cell);
}


/// <summary>
/// Picks where a computer house fires its genetic mutator (HouseClass::Fire_GenMutator): the
/// cell of the infantryman with the most infantry of other, unallied houses on or around its
/// cell, counting the nine cells around it and the first cell of the next ring.
/// </summary>
/// <returns>Returns with the cell to aim at, or CELL_NONE when no enemy infantry is near any
/// infantryman.</returns>
Cell HouseClass::Pick_Mutator_Target(void)
{
	if (Runs_Advanced_AI()) {
		return(AdvancedAI->Place_To_Aim(AdvancedAITargets::AimType::SOLDIERS));
	}
	static Cell const _offsets[10] = {
		Cell(0, 0), Cell(0, -1), Cell(-1, 0), Cell(1, 0), Cell(0, 1),
		Cell(-1, -1), Cell(1, -1), Cell(-1, 1), Cell(1, 1), Cell(0, -2)
	};

	return(Best_Cell_By_Count(Infantry, [this](InfantryClass * infantry, Cell const & center) {
		int count = 0;
		for (Cell const & offset : _offsets) {
			Cell const where = center + offset;
			if (!Map.In_Radar(where)) continue;
			for (ObjectClass * object = Map[where].Cell_Occupier(infantry->IsOnBridge); object != NULL; object = object->Next) {
				if (object->RTTI != RTTI_INFANTRY) continue;
				HouseClass const * owner = ((InfantryClass *)object)->House;
				if ((owner == NULL || (owner != this && !Is_Ally(owner))) && !object->In_Air()) {
					count++;
				}
			}
		}
		return(count);
	}));
}


/// <summary>
/// Picks where a computer house fires its psychic dominator (HouseClass::Fire_PsyDom): the cell
/// of the object with the most units of other, unallied houses that the dominator could take
/// over within the 38 nearest cells of it.
/// </summary>
/// <returns>Returns with the cell to aim at, or CELL_NONE when no such unit is near anything.</returns>
Cell HouseClass::Pick_Dominator_Target(void)
{
	if (Runs_Advanced_AI()) {
		return(AdvancedAI->Place_To_Aim(AdvancedAITargets::AimType::UNITS));
	}
	return(Best_Cell_By_Count(Technos, [this](TechnoClass *, Cell const & center) {
		int count = 0;
		for (int spread = 0; spread < 38; spread++) {
			Cell const where = center + Cell_Spread_Offset(spread);
			if (!Map.In_Radar(where)) continue;
			for (ObjectClass * object = Map[where].Cell_Occupier(); object != NULL && object->Is_Foot(); object = object->Next) {
				HouseClass const * owner = ((TechnoClass *)object)->House;
				if ((owner == NULL || (owner != this && !Is_Ally(owner))) && PsychicDominatorClass::Can_Be_Dominated((TechnoClass *)object)) {
					count++;
				}
			}
		}
		return(count);
	}));
}


/// <summary>
/// Picks the cell a computer house aims its preferred-quarry superweapons at
/// (HouseClass::PickTargetByType). The first attack team the house owns names a leader, and the
/// leader's greatest threat of the quarry, counting only enemies, is the target. The threat is the
/// one Quarry_Threat gives the quarry, as an attack team's Attack line uses it.
/// </summary>
/// <returns>Returns with the cell to strike, or CELL_NONE when the house owns no team, the team
/// has no leader, or the leader finds no threat of that quarry.</returns>
Cell HouseClass::Pick_Target_By_Type(QuarryType quarry)
{
	for (int index = 0; index < Teams.Count(); index++) {
		TeamClass * team = Teams[index];
		if (team->House == this) {
			FootClass * leader = team->Fetch_A_Leader();
			if (leader == NULL) return(CELL_NONE);

			Perf_Count(PERF_COUNT_SCAN_HOUSE);
			AbstractClass * target = leader->Greatest_Threat(Quarry_Threat(quarry), leader->PositionCoord, true);
			if (target == NULL) return(CELL_NONE);
			return(target->Center_Coord().As_Cell());
		}
	}
	return(CELL_NONE);
}


/// <summary>
/// Picks the cell a computer house strikes with its nuke or lightning storm when no trigger aims
/// it (the Nuke and LightningStorm cases of HouseClass::AI_TryFireSW). A house with no enemy
/// strikes nothing. The ion cannon rating picks the cell when the preferred target is Anything;
/// any other quarry is found by Pick_Target_By_Type.
/// </summary>
/// <returns>Returns with the cell to strike, or CELL_NONE when there is none.</returns>
Cell HouseClass::Pick_Strike_Target(void)
{
	if (Runs_Advanced_AI()) {
		return(AdvancedAI->Place_To_Aim(AdvancedAITargets::AimType::STRIKE));
	}
	if (Enemy == HOUSE_NONE) return(CELL_NONE);
	if (PreferredTarget == QUARRY_ANYTHING) return(Pick_Ion_Cannon_Target());
	return(Pick_Target_By_Type(PreferredTarget));
}


/// <summary>
/// Picks the cell of one of the enemy objects whose loss would hurt most, for the ion cannon and
/// the Yuri's Revenge superweapons that aim the same way (HouseClass::PickIonCannonTarget).
/// Engineers, vehicle thieves, construction yards, war factories and power plants are rated above
/// ordinary troops. A cloaked object is rated at random, so the computer does not appear to see
/// through it.
/// </summary>
/// <returns>Returns with the cell to strike, or CELL_NONE when the house has no enemy or the
/// enemy has nothing to strike.</returns>
Cell HouseClass::Pick_Ion_Cannon_Target(void)
{
	if (Runs_Advanced_AI()) {
		return(AdvancedAI->Place_To_Aim(AdvancedAITargets::AimType::STRIKE));
	}
	if (Enemy == HOUSE_NONE) return(CELL_NONE);
	HouseClass * enemy = Houses[Enemy];

	DynamicVectorClass<AbstractClass *> targets;
	int best = 0;

	for (int i = 0; i < Technos.Count(); i++) {
		int value = 0;
		bool valid = false;
		TechnoClass * techno = Technos[i];

		if (techno->House == enemy) {
			value = 1;
			if (techno->In_Which_Layer() == LAYER_GROUND && techno->IsActive && !techno->IsInLimbo) {
				valid = true;
			} else if (Difficulty == DIFF_EASY) {
				for (int j = 0; j < Factories.Count(); j++) {
					FactoryClass * factory = Factories[j];
					if (factory->Get_Object() == techno && factory->Fetch_Rate() != 0 && !factory->IsSuspended) {
						valid = true;
					}
				}
			}

			switch (techno->Fetch_RTTI()) {
				case RTTI_INFANTRY:
					{
						InfantryTypeClass const * inftype = ((InfantryClass *)techno)->Class;
						if (inftype->IsEngineer) {
							value = Rule->AIIonCannonEngineerValue[Difficulty];
						} else if (inftype->IsVehicleThief) {
							value = Rule->AIIonCannonThiefValue[Difficulty];
						} else {
							value = 2;
						}
					}
					break;

				case RTTI_BUILDING:
					{
						BuildingTypeClass const * builtype = ((BuildingClass *)techno)->Class;
						value = 4;
						if (builtype->ToBuild == RTTI_BUILDINGTYPE) {
							value = Rule->AIIonCannonConYardValue[Difficulty];
						} else if (builtype->ToBuild == RTTI_UNITTYPE && !builtype->IsNaval) {
							// A shipyard is no war factory here and gets the value of its other traits (0x50CD86).
							value = Rule->AIIonCannonWarFactoryValue[Difficulty];
						} else if (builtype->Power > builtype->Drain) {
							value = Rule->AIIonCannonPowerValue[Difficulty];
						} else if (builtype->IsBaseDefense) {
							value = Rule->AIIonCannonBaseDefenseValue[Difficulty];
						} else if (builtype->IsPlug) {
							value = Rule->AIIonCannonPlugValue[Difficulty];
						} else if (builtype->IsTemple) {
							value = Rule->AIIonCannonTempleValue[Difficulty];
						} else if (builtype->IsHoverPad) {
							value = Rule->AIIonCannonHelipadValue[Difficulty];
						} else if (Rule->BuildTech.Is_In_List(builtype)) {
							value = Rule->AIIonCannonTechCenterValue[Difficulty];
						}
					}
					break;

				case RTTI_UNIT:
					{
						UnitTypeClass const * unittype = ((UnitClass *)techno)->Class;
						if (unittype->IsToHarvest) {
							value = Rule->AIIonCannonHarvesterValue[Difficulty];
						} else if (Rule->BuildConst.Is_In_List(unittype->DeploysInto)) {
							value = Rule->AIIonCannonMCVValue[Difficulty];
						} else if (unittype->MaxPassengers > 0) {
							value = Rule->AIIonCannonAPCValue[Difficulty];
						} else {
							value = 2;
						}
					}
					break;
			}
		}

		// An object outside the playable area is rated 0, and a cloaked one is rated at random regardless.
		if (!Map.In_Local_Radar(techno->Center_Coord().As_Cell())) {
			value = 0;
		}
		if (techno->Cloak == CLOAKED || techno->RTTI == RTTI_BUILDING && ((BuildingClass*)techno)->Is_Faded_Out()) {
			value = Random_Pick(0, best + 10);
		}

		if (valid) {
			if (value > best) {
				targets.Clear();
				targets.Add(techno);
				best = value;
			} else if (value == best) {
				targets.Add(techno);
			}
		}
	}

	if (targets.Count() > 0) {
		AbstractClass * target = targets[Random_Pick(0, targets.Count() - 1)];
		if (target != NULL) {
			return(target->Center_Coord().As_Cell());
		}
	}
	return(CELL_NONE);
}


/// <summary>
/// Handles the computer's use of the hunter seeker super weapon.
/// The drone hunts down a victim of its own choosing, so this routine merely turns it
/// loose once the house has an enemy to send it after.
/// </summary>
void HouseClass::AI_Hunter_Seeker(SuperClass * super)
{
	if (Enemy != HOUSE_NONE) {
		Place_Special_Blast((SuperWeaponType)SuperWeapon.ID(super), CELL_NONE);
	}
}


/// <summary>
/// Handles the computer's use of the chemical missile super weapon.
/// The enemy structure standing in the most threatening spot is chosen as the target. A
/// building hidden by a cloaking field is rated at random instead, so that the computer
/// does not appear to see through it.
/// </summary>
void HouseClass::AI_Chem_Missile(SuperClass * super)
{
	if (Enemy != HOUSE_NONE) {

		/*
		**	Loop through all of the building objects on the map
		**	and see which ones are available.
		*/
		BuildingClass * bestptr = NULL;
		int best = -1;
		HouseClass * enemy = Houses[Enemy];

		for (int index = Buildings.Count() - 1; index >= 0; index--) {
			BuildingClass * b = Buildings[index];

			/*
			**	If the building is valid, not in limbo, not in the process of
			**	being destroyed and not our ally, then we can consider it.
			*/
			if (b->House == enemy) {
				int value = Map.Cell_Threat(b->Center_Coord().As_Cell(), *this);
				if (b->Is_Faded_Out()) {
					value = Random_Pick(0, 100);
				}
				if (value > best) {
					best = value;
					bestptr = b;
				}
			}
		}

		if (bestptr) {
			Cell cell = bestptr->Center_Coord().As_Cell();
			Place_Special_Blast((SuperWeaponType)SuperWeapon.ID(super), cell);
		}
	}
}


/// <summary>
/// Invalidates the base node that a building occupies.
/// This routine is called when a building leaves the map. Any other node laying claim to
/// the same spot is released so the computer may build there again, and base defense
/// nodes are retired outright outside a campaign, since the computer then picks those spots
/// for itself (0x50A490).
/// </summary>
/// <param name="building">The building whose base node location is to be invalidated.</param>
void HouseClass::Invalidate_Base_Node_Position(BuildingClass * building)
{
	if (!Debug_Map) {
		Cell cell = building->PositionCoord.As_Cell();
		for (int i = 0; i < Base.Nodes.Count(); i++) {
			if (Base.Nodes[i].Type == building->Class->HeapID && Base.Nodes[i].CellID == cell) {
				Cell node_cell = Base.Nodes[i].CellID;
				for (int j = 0; j < Base.Nodes.Count(); j++) {
					if (i != j && Base.Nodes[j].CellID == node_cell) {
						Base.Nodes[j].CellID = CELL_NONE;
					}
				}
				if (building->Class->IsBaseDefense && Session.Type != GAME_NORMAL) {
					Base.Nodes[i].Type = STRUCT_NONE;
					Base.Nodes[i].CellID = CELL_NONE;
				}
				return;
			}
		}
	}
}


/// <summary>
/// Converts a (formerly human) house into a computer-controlled house. Disowns the
/// player's factories, applies an AI handicap, re-centers the pre-built base list on
/// the existing construction yard, and inserts base-defense, wall-tower and power
/// nodes so the AI can maintain and expand the captured base.
/// </summary>
void HouseClass::AI_Takeover(void)
{
	if (!Is_Human_Player()) {
		return;
	}

	IsHuman = false;
	IsPlayerControl = false;
	IQ = Rule->MaxIQ;

	/*
	 * Disown and disband any factories this house controls.
	 */
	int index;
	for (index = Factories.Count() - 1; index >= 0; index--) {
		FactoryClass * factory = Factories[index];
		if (factory->House == this) {
			Factories[index]->Suspend(true);
			Factories[index]->Abandon();
			delete Factories[index];
		}
	}

	Assign_Handicap((DiffType)(2 - Difficulty));

	// A house without a construction yard still sends out teams.
	IsAITriggersOn = true;

	/*
	 * Find the construction yard to center the rebuilt base around.
	 */
	BuildingClass * conyard = NULL;
	for (index = Buildings.Count() - 1; index >= 0; index--) {
		BuildingClass * bptr = Buildings[index];
		if (Rule->BuildConst.Is_In_List(bptr->Class) && bptr->House == this && !bptr->IsInLimbo) {
			conyard = bptr;
			break;
		}
	}
	if (conyard == NULL) {
		return;
	}

	Cell center = conyard->PositionCoord.As_Cell();
	Center = Coord(center, 0);
	BaseSpawnCell = center;
	Begin_Construction(center);
	IsStarted = true;
	IsBaseBuilding = true;

	/*
	 * Snap each pre-built base node onto a matching building that already exists.
	 */
	for (int j = Base.Nodes.Count() - 1; j >= 0; j--) {
		int type = Base.Nodes[j].Type;
		if (type >= STRUCT_FIRST && ABQuantity.Value(type) > 0) {
			BuildingTypeClass * btype = BuildingTypes[type];
			for (int k = Buildings.Count() - 1; k >= 0; k--) {
				BuildingClass * building = Buildings[k];
				if (building->House == this && !building->IsInLimbo
					&& (building->Class == btype || building->Upgrades[0] == btype
						|| building->Upgrades[1] == btype || building->Upgrades[2] == btype)) {
					Base.Nodes[j].CellID = building->PositionCoord.As_Cell();
				}
			}
		}
	}

	/*
	 * Sell off any walls this house owns.
	 */
	Map.Reset_Iterator();
	CellClass * cell = Map.Iterate();
	int l = 0;
	while (cell != NULL) {
		if (cell->Owner == HeapID) {
			OverlayType overlay = cell->Overlay;
			if (overlay != OVERLAY_NONE && OverlayTypes[overlay]->IsWall) {
				Sell_Wall(cell->CellID, true);
			}
		}
		cell = Map.Iterate();
	}
	/*
	 * Sell any wall-tower upgrades that are not real upgrades.
	 */
	for (index = Buildings.Count() - 1; index >= 0; index--) {
		BuildingClass * building = Buildings[index];
		if (building->House == this && building->Class == Rule->WallTower
			&& building->UpgradeLevel <= 0 && !building->IsInLimbo) {
			building->Sell_All_Upgrades();
		}
	}

	for (index = 0; index < Buildings.Count(); index++) {
		BuildingClass * building = Buildings[index];
		if (building->House != this || building->IsInLimbo) {
			continue;
		}
		BuildingTypeClass * btype = building->Class;
		if (!btype->IsBaseDefense && !(btype == Rule->WallTower && building->UpgradeLevel > 0)) {
			continue;
		}
		if (!btype->Who_Can_Build_Me(true, false, true, this)) {
			continue;
		}
		int count = Base.Nodes.Count();
		while (l < count) {
			if (Base.Nodes[l].Type == STRUCT_NONE) {
				if (building->Class == Rule->WallTower) {
					Base.Nodes.Insert_After(l, BaseNodeClass(building->Upgrades[building->UpgradeLevel - 1]->HeapID, building->PositionCoord.As_Cell()));
					Base.Nodes[l].Type = building->Class->HeapID;
					Base.Nodes[l].CellID = building->PositionCoord.As_Cell();
					l++;
				} else {
					Base.Nodes[l].Type = btype->HeapID;
					Base.Nodes[l].CellID = building->PositionCoord.As_Cell();
				}
				l++;
				break;
			}
			l++;
		}
	}

	int node_index = 0;
	int power_add = 0;
	index = 0;
	int drain_add = 0;
	for (; index < Buildings.Count(); index++) {
		BuildingClass * building = Buildings[index];
		if (building->House != this || building->IsInLimbo) {
			continue;
		}
		BuildingTypeClass * btype = building->Class;
		if (!Is_Side_Power_Plant(btype)) {
			continue;
		}
		if (building->PositionCoord.As_Cell() == Base.Nodes[1].CellID) {
			continue;
		}
		if (!building->Class->Who_Can_Build_Me(1, 0, 1, this)) {
			continue;
		}
		int count = Base.Nodes.Count();
		while (node_index < count) {
			if (Base.Nodes[node_index].Type >= STRUCT_FIRST) {
				BuildingTypeClass * ntype = BuildingTypes[Base.Nodes[node_index].Type];
				power_add += ntype->Power;
				drain_add += ntype->Drain;
				if (node_index > 0 && power_add < drain_add + PowerSurplus) {
					Base.Nodes.Insert_After(node_index - 1, BaseNodeClass(building->Class->HeapID, building->PositionCoord.As_Cell()));
					power_add += building->Class->Power;
					drain_add -= ntype->Drain;
					node_index++;
					break;
				}
			}
			node_index++;
		}
	}

	/*
	 * A side with a turbine upgrade gains a node for each one its power plants carry.
	 */
	SideClass const * side = Acted_Side();
	if (side != NULL && side->PowerTurbine != NULL && side->RegularPowerPlant != NULL) {
		int bindex = 0;
		int power = 0;
		int drain = 0;
		for (index = 0; index < Buildings.Count(); index++) {
			BuildingClass * building = Buildings[index];
			if (building->House == this && !building->IsInLimbo && building->Class == side->RegularPowerPlant && building->UpgradeLevel > 0) {
				for (int upgrade = 0; upgrade < building->UpgradeLevel; upgrade++) {
					while (bindex < Base.Nodes.Count()) {
						if (Base.Nodes[bindex].Type >= STRUCT_FIRST) {
							BuildingTypeClass * ntype = BuildingTypes[Base.Nodes[bindex].Type];
							power += ntype->Power;
							drain += ntype->Drain;
							if (bindex > 0 && power < drain + PowerSurplus) {
								Base.Nodes.Insert_After(bindex - 1, BaseNodeClass(side->PowerTurbine->HeapID, building->PositionCoord.As_Cell()));
								power += side->PowerTurbine->Power;
								drain -= ntype->Drain;
								bindex++;
								break;
							}
						}
						bindex++;
					}
				}
			}
		}
	}
}


/// <summary>
/// Finds this house's super weapon of the given type.
/// </summary>
/// <returns>SuperClass *; The first super weapon of that type, or NULL when the house has none.</returns>
SuperClass * HouseClass::Find_Super(SuperWeaponType type) const
{
	for (int index = 0; index < SuperWeapon.Count(); index++) {
		SuperClass * super = SuperWeapon[index];
		if (super != NULL && super->Class->Type == type) {
			return(super);
		}
	}
	return(NULL);
}


/// <summary>
/// Cancels the local player's targeting of super weapon s and flags the sidebar for redraw.
/// When house is the local player, targeting stops only if it is aimed at s. Other houses are left alone.
/// </summary>
static void Cancel_Player_Targetting(HouseClass const & house, int s)
{
	if (PlayerPtr != NULL && house.Fetch_ID() == PlayerPtr->Fetch_ID()) {
		if (Map.IsTargettingMode == s) {
			Map.IsTargettingMode = SUPER_NONE;
		}
		Map.Flag_Strips_To_Redraw();
	}
}


/// <summary>
/// Updates the availability of this house's super weapons.
/// A super weapon that depends on a building is suspended while that building is shut
/// down or the base is short of power, and taken away entirely once the building is gone
/// or the house has been defeated. The sidebar is flagged for redraw and any targeting
/// mode cancelled when the local player is the one affected.
/// </summary>
void HouseClass::Update_Present_Super_Weapons(void)
{
	if (GameActive) {
		for (int s = 0; s < SuperWeapon.Count(); s++) {
			if (SuperWeapon[s]->Is_Present() && ((SuperWeapon[s]->NeedsBuilding && !SuperWeapon[s]->Is_One_Time()) || IsDefeated)) {
				bool present = false;
				bool enabled = false;
				if (!IsDefeated) {
					for (int j = 0; j < Buildings.Count(); j++) {
						BuildingClass * b = Buildings[j];
						if (b->Is_In_Service() && b->IsActive && b->House->Fetch_ID() == Fetch_ID()) {
							// A structure being chrono-erased stops enabling its weapons unless ChronoErasedSuperWeapons keeps them usable.
							bool const on = b->IsOn && (Rule->ChronoErasedSuperWeapons || !b->IsBeingWarpedOut);
							for (int k = 0; k < 3; k++) {
								BuildingTypeClass const * upgrade = b->Upgrades[k];
								if (upgrade != NULL && upgrade->Grants_Super_Weapon(s)) {
									present = true;
									if (!enabled) enabled = on;
								}
							}
							if (b->Grants_Super_Weapon(s)) {
								present = true;
								if (enabled) break;
								enabled = on;
							}
							if (enabled && present) break;
						}
					}
				}

				// SW.AlwaysGranted needs no building: the weapon is there for as long as the house lives.
				if (!IsDefeated && SuperWeapon[s]->Class->Keys.AlwaysGranted) {
					present = true;
					enabled = true;
				}

				// Power_Fraction, not the raw Power and Drain, so that the full power cheat keeps these weapons available.
				if (Power_Fraction() < 1.0) {
					enabled = false;
				}

				// SW.Shots, SW.AllowPlayer, SW.AllowAI, the country lists and the building lists can take a weapon away.
				if (present && !Super_Weapon_Allowed(SuperWeapon[s])) {
					present = false;
				}

				if (present && !IsDefeated) {
					if (!enabled && SuperWeapon[s]->Is_Powered() && SuperWeapon[s]->Suspend(true)) {
						Cancel_Player_Targetting(*this, s);
						IsRecalcNeeded = true;
					}

					if (enabled && SuperWeapon[s]->Suspend(false)) {
						Cancel_Player_Targetting(*this, s);
						IsRecalcNeeded = true;
					}
				} else {
					if (SuperWeapon[s]->Remove() && PlayerPtr != NULL) {
						Cancel_Player_Targetting(*this, s);
						IsRecalcNeeded = true;
					}
				}
			}
		}
	}
}


/// <summary>
/// Shows the sidebar button for super weapon s.
/// The routine does not test the house; callers call it only when the house is the local player.
/// </summary>
void HouseClass::Add_Super_Cameo(int s)
{
	Map.Add(RTTI_SPECIAL, s);
	Map.Flag_Strips_To_Redraw();
}


/// <summary>
/// Enables every super weapon this house has the buildings for.
/// This routine looks over the house's structures, upgrades included, and switches on any
/// super weapon they grant that is not already available. The local player also gains a
/// sidebar button for each one turned on.
/// </summary>
void HouseClass::Enable_Available_Super_Weapons(void)
{
	if (!IsDefeated) {
		for (int s = 0; s < SuperWeapon.Count(); s++) {
			bool const withheld = (!Session.Options.SWAllowed && SuperWeaponTypes[s]->IsDisableableFromShell) || !Super_Weapon_Allowed(SuperWeapon[s]);
			if (!withheld && (!SuperWeapon[s]->Is_Present() || SuperWeapon[s]->Is_One_Time())) {
				// SW.AlwaysGranted needs no building.
				bool granted = SuperWeapon[s]->Class->Keys.AlwaysGranted;
				bool switched_on = granted || !Are_Ares_Rules();
				for (int j = Buildings.Count() - 1; j >= 0 && (!granted || !switched_on); j--) {
					BuildingClass * b = Buildings[j];
					if (!b->IsActive || b->House != this || !b->Is_In_Service()) {
						continue;
					}
					bool grants = b->Grants_Super_Weapon(s);
					for (int k = 0; k < BUILDING_UPGRADE_MAX && !grants; k++) {
						BuildingTypeClass const * upgrade = b->Upgrades[k];
						grants = upgrade != NULL && upgrade->Grants_Super_Weapon(s);
					}
					granted = granted || grants;
					switched_on = switched_on || (grants && b->IsOn);
				}
				if (granted) {
					// gamemd holds the weapon only for low power here, and for a switched-off building at the next check of the
					// house's buildings. Mental Omega's maps count on the weapon to wait from the start until a trigger turns
					// its building on.
					SuperWeapon[s]->Enable(false, this == PlayerPtr, Power_Fraction() < 1.0 || !switched_on);
					if (this == PlayerPtr && SuperWeaponTypes[s]->Keys.ShowCameo) {
						Add_Super_Cameo(s);
					}
				}
			}
		}
	}
}


/// <summary>
/// With AllowBypassBuildLimit=no for this house's difficulty, would a team of the type take one of its members past a
/// positive BuildLimit, counting what the house owns? Ares then keeps the computer from creating the team. Without the
/// key, or with yes, the team is created as before and the answer is false.
/// </summary>
bool HouseClass::Team_Breaks_Build_Limit(TeamTypeClass const & team) const
{
	int const difficulty = std::clamp((int)Difficulty, 0, DIFF_COUNT - 1);
	if (!Rule->IsBypassBuildLimitSet || Rule->AllowBypassBuildLimit[difficulty] || team.TaskForce == NULL) {
		return(false);
	}
	for (int index = 0; index < team.TaskForce->ClassCount; index++) {
		EnlistedMemberClass const & member = team.TaskForce->Members[index];
		TechnoTypeClass const * type = member.Class;
		if (type == NULL || type->BuildLimit <= 0) {
			continue;
		}
		int owned = 0;
		switch (type->RTTI) {
			case RTTI_UNITTYPE: owned = Owned_Toward_Limit(*this, *type); break;
			case RTTI_INFANTRYTYPE: owned = IQuantity.Value(type->Fetch_Heap_ID()); break;
			case RTTI_AIRCRAFTTYPE: owned = AQuantity.Value(type->Fetch_Heap_ID()); break;
			case RTTI_BUILDINGTYPE: owned = Owned_Toward_Limit(*this, *type); break;
			default: break;
		}
		if (owned + member.Quantity > type->BuildLimit) {
			return(true);
		}
	}
	return(false);
}


/// <summary>
/// Has this house used up the build limit for an object type?
/// This routine is consulted by the production and sidebar logic so that a limited type
/// stops being offered once the house owns, or has queued, its allotment. A negative
/// limit tallies every one ever produced; a positive limit tallies only the survivors.
/// Vehicle thieves also count the vehicles they are currently sitting in.
/// </summary>
/// <param name="type">The object type to check the build limit of.</param>
/// <returns>bool; Has the limit been used up? An invalid type is always exhausted.</returns>
bool HouseClass::Is_Build_Limited(TechnoTypeClass const * type) const
{
	if (type == NULL) {
		return(true);
	} else if (PhobosTechnoKeys::BuildGroupsExist && Build_Group_Result(*this, *type).IsReached) {
		return(true);
	} else {
		int queued = 0;
		// gamemd's HouseClass::CanBuild (0x50B370) counts queued buildings in the structure factory for every
		// building type, so a defense in the defense factory is not counted here.
		// A naval unit type counts the ship factory, as CanBuild does (0x50B370 reads Naval for a unit).
		FactoryClass * factory = Fetch_Factory(type->RTTI, BUILDCAT_DONTCARE, type->IsNaval);
		if (factory != NULL) {
			queued = factory->Total(type);

			// A positive limit already counts the object under construction among those owned.
			TechnoClass const * object = factory->Get_Object();
			if (type->BuildLimit > 0 && object != NULL && object->TClass == type && !type->IsInsignificant) {
				queued--;
			}
		}

		switch ((RTTIType)type->RTTI) {
		case RTTI_UNITTYPE:
			if (type->BuildLimit <= 0) {
				if (queued + PUQuantity.Value(type->Fetch_Heap_ID()) >= abs(type->BuildLimit)) {
					return(true);
				}
			}
			if (type->BuildLimit > 0) {
				if (queued + Owned_Toward_Limit(*this, *type) >= type->BuildLimit) {
					return(true);
				}
			}
			break;

		case RTTI_INFANTRYTYPE: {
			if (type->BuildLimit <= 0) {
				if (queued + PIQuantity.Value(type->Fetch_Heap_ID()) >= abs(type->BuildLimit)) {
					return(true);
				}
			}
			InfantryTypeClass const * inft = (InfantryTypeClass const *)type;
			int owned = IQuantity.Value(type->Fetch_Heap_ID());
			if (inft->IsVehicleThief) {
				for (int i = 0; i < Units.Count(); i++) {
					UnitClass * unit = Units[i];
					if (unit->House == this && unit->EnteredByInfType == type->Fetch_Heap_ID()) {
						owned++;
					}
				}
			}
			if (type->BuildLimit > 0) {
				if (queued + owned >= type->BuildLimit) {
					return(true);
				}
			}
			break;
		}

		case RTTI_AIRCRAFTTYPE:
			// gamemd's CanBuild (0x50B370) returns before the BuildLimit test for an AirportBound aircraft.
			if (((AircraftTypeClass const *)type)->IsAirportBound) {
				int committed = 0;
				for (int i = 0; i < Rule->PadAircraft.Count(); i++) {
					AircraftTypeClass const * pad = Rule->PadAircraft[i];
					committed += AAQuantity.Value(pad->Fetch_Heap_ID());
					if (factory != NULL) {
						committed += factory->Total(pad);
					}
				}
				int docks = 0;
				for (int i = 0; i < Buildings.Count(); i++) {
					BuildingClass const * bptr = Buildings[i];
					if (bptr->House == this && !bptr->IsInLimbo && bptr->Class->IsHelipad) {
						docks += bptr->Class->NumberOfDocks;
					}
				}
				return(committed >= docks);
			}
			if (type->BuildLimit <= 0) {
				if (queued + PAQuantity.Value(type->Fetch_Heap_ID()) >= abs(type->BuildLimit)) {
					return(true);
				}
			}
			if (type->BuildLimit > 0) {
				if (type != NULL) {
					if (queued + AQuantity.Value(type->Fetch_Heap_ID()) >= type->BuildLimit) {
						return(true);
					}
				}
			}
			break;

		default:
			break;
		}
	}
	return(false);
}


/// <summary>
/// Is this house driven from the local machine?
/// A campaign mission may hand the player more than one side, so any house flagged as
/// human or as player controlled counts. Network games recognize only the local player's
/// own house.
/// </summary>
/// <returns>bool; Is this house under local player control?</returns>
bool HouseClass::Is_Player_Control(void) const
{
	if (Session.Type == GAME_NORMAL) {
		return(IsHuman || IsPlayerControl);
	}
	return(this == PlayerPtr) == true;
}


/// <summary>
/// Is this house run by a human?
/// In campaign games the question collapses to whether the house answers to the local
/// player, since the local player is the only human in the game.
/// </summary>
/// <returns>bool; Is this house controlled by a human player?</returns>
bool HouseClass::Is_Human_Player(void) const
{
	if (Session.Type == GAME_NORMAL) {
		return(Is_Player_Control());
	}
	return(IsHuman);
}


/// <summary>
/// Can this house place a building at the specified location?
/// This routine keeps a computer base compact by requiring a candidate site to touch
/// something the house already occupies. A house following a scenario's base plan is not
/// restricted.
/// </summary>
/// <param name="cell">The upper left cell of the proposed building location.</param>
/// <returns>bool; Is the location acceptable to build at?</returns>
bool HouseClass::Can_Build_Here(BuildingTypeClass const *building, Cell const & cell) const
{
	// gamemd returns true on the game mode alone (0x50B760).
	if (Session.Type == GAME_NORMAL) {
		return(true);
	}

	int spacing = Rule->AIBaseSpacing;
	int width = (2 * spacing) + building->Width();
	int height = (2 * spacing) + building->Height();

	for (int x = cell.X - spacing - 1; x < cell.X + width + 1; x++) {
		for (int y = cell.Y - spacing - 1; y < cell.Y + height + 1; y++) {
			if (Map[Cell(x, y)].OccupiedBy[this]) {
				return(true);
			}
		}
	}

	return(false);
}


/// <summary>
/// Sets up the radar remap color for this house.
/// This routine derives the house's remap color from its assigned color scheme, in the
/// pixel format the display is currently running in.
/// </summary>
/// <remarks>Call this routine again if the house color scheme or the display format
/// changes.</remarks>
void HouseClass::Initialize_Radar_Color(void)
{
	RemapColorRGB = Scheme_Remap_RGB(Scheme);
}


/// <summary>
/// Fetches the color that this house's house-colored lasers are drawn in.
/// Each channel of the remap color is scaled so the color has a magnitude of 240, capped at
/// 255. Channels below 96 are then set to zero, and the result is scaled to magnitude 240
/// again. A remap color of black therefore yields a gray of 138 on each channel.
/// </summary>
/// <returns>Returns with the laser color (HouseClass::Laser_Color, gamemd 0x50BA00).</returns>
RGBClass HouseClass::Laser_Color(void) const
{
	struct Channels
	{
		double red;
		double green;
		double blue;
	};

	// Summed in the order gamemd uses, so the scaled channels round the same way.
	// The cutoff zeroes channels below 96 after scaling; a zero norm leaves every channel at 255.
	auto const scale = [](double red, double green, double blue, bool cutoff) {
		Channels scaled = {255.0, 255.0, 255.0};
		double const norm = Sim_Sqrt(((blue * blue) + (green * green)) + (red * red));
		if (norm != 0.0) {
			scaled.red = std::min(255.0, red * 240.0 / norm);
			scaled.green = std::min(255.0, green * 240.0 / norm);
			scaled.blue = std::min(255.0, blue * 240.0 / norm);
			if (cutoff) {
				if (scaled.red < 96.0) scaled.red = 0.0;
				if (scaled.green < 96.0) scaled.green = 0.0;
				if (scaled.blue < 96.0) scaled.blue = 0.0;
			}
		}
		return(scaled);
	};

	RGBClass const remap = House_Display_RGB(this);
	Channels const first = scale(remap.Get_Red(), remap.Get_Green(), remap.Get_Blue(), true);
	Channels const second = scale(first.red, first.green, first.blue, false);
	return(RGBClass(int(second.red), int(second.green), int(second.blue)));
}


/// <summary>
/// Handles the computer's use of the drop pod super weapon.
/// This routine picks a landing site out along a randomly chosen edge of the map and
/// fires the super weapon at it, provided the house has an enemy worth harassing.
/// </summary>
void HouseClass::AI_Drop_Pods(SuperClass * super)
{
	if (Enemy != HOUSE_NONE) {
		Cell cell = CELL_NONE;
		Cell random_cell = Random_Cell_In_Zone(Random_Pick(ZONE_NORTH, ZONE_WEST));
		cell = Map.Nearby_Location(random_cell, SPEED_FOOT);
		if (cell != CELL_NONE) {
			Place_Special_Blast((SuperWeaponType)SuperWeapon.ID(super), cell);
		}
	}
}


/// <summary>
/// Fetches the RTTI type of this object.
/// </summary>
/// <returns>Returns with RTTI_HOUSE.</returns>
RTTIType HouseClass::Fetch_RTTI(void) const
{
	return(RTTI_HOUSE);
}


/// <summary>
/// Fetches the heap index of this house.
/// </summary>
/// <returns>Returns with the index of this house within the house heap.</returns>
int HouseClass::Fetch_Heap_ID(void) const
{
	return(HeapID);
}


/// <summary>
/// Does the house meet the conditions a superweapon sets for being offered to it: it has shots left,
/// its controller and country are allowed (SW.AllowPlayer, SW.AllowAI, SW.RequiredHouses,
/// SW.ForbiddenHouses), it owns one of the SW.AuxBuildings when the weapon lists any, and none of the
/// SW.NegBuildings? A weapon that sets none of these is always allowed.
/// </summary>
bool HouseClass::Super_Weapon_Allowed(SuperClass const * super) const
{
	SuperWeaponKeys const & keys = super->Class->Keys;

	if (super->Is_Exhausted()) {
		return(false);
	}
	if (Is_Human_Player() ? !keys.AllowPlayer : !keys.AllowAI) {
		return(false);
	}
	if (keys.RequiredHouses.Count() > 0 && !keys.RequiredHouses.Is_In_List(OwnCountry)) {
		return(false);
	}
	if (keys.ForbiddenHouses.Count() > 0 && keys.ForbiddenHouses.Is_In_List(OwnCountry)) {
		return(false);
	}
	if (keys.AuxBuildings.Count() > 0) {
		bool owned = false;
		for (int index = 0; index < keys.AuxBuildings.Count() && !owned; index++) {
			owned = keys.AuxBuildings[index] != NULL && BQuantity.Value(keys.AuxBuildings[index]->Fetch_Heap_ID()) > 0;
		}
		if (!owned) {
			return(false);
		}
	}
	for (int index = 0; index < keys.NegBuildings.Count(); index++) {
		if (keys.NegBuildings[index] != NULL && BQuantity.Value(keys.NegBuildings[index]->Fetch_Heap_ID()) > 0) {
			return(false);
		}
	}
	return(super->Class->PhobosKeys.Is_Available_To(*this));
}


bool HouseClass::Is_Firing_Pulse(int type) const
{
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass const * building = Buildings[index];
		if (building->House == this && building->LastSuperWeaponIndex == type && !building->IsInLimbo && building->Strength > 0
				&& (building->Mission == MISSION_MISSILE || building->MissionQueue == MISSION_MISSILE)) {
			return(true);
		}
	}
	return(false);
}


/// <summary>
/// The power that the house's running Battery superweapons add to its output.
/// </summary>
int HouseClass::Battery_Power(void) const
{
	if (!SuperWeaponTypeClass::BatteryTypesExist || !SuperClass::ChargeDrainsExist) {
		return(0);
	}
	int power = 0;
	for (int index = 0; index < SuperWeapon.Count(); index++) {
		SuperClass const * super = SuperWeapon[index];
		if (super != NULL && super->Class != NULL && super->Class->Type == SUPER_BATTERY && super->Is_Drain_Active()) {
			power += super->Class->Keys.BatteryPower;
		}
	}
	return(power);
}


/// <summary>
/// Does a running Battery superweapon of the house overpower, or keep online, structures of the type?
/// </summary>
bool HouseClass::Battery_Affects(BuildingTypeClass const * type, bool overpower) const
{
	if (!SuperWeaponTypeClass::BatteryTypesExist || !SuperClass::ChargeDrainsExist) {
		return(false);
	}
	for (int index = 0; index < SuperWeapon.Count(); index++) {
		SuperClass const * super = SuperWeapon[index];
		if (super != NULL && super->Class != NULL && super->Class->Type == SUPER_BATTERY && super->Is_Drain_Active()) {
			TypeList<BuildingTypeClass const *> const & list = overpower ? super->Class->Keys.BatteryOverpower : super->Class->Keys.BatteryKeepOnline;
			if (list.Is_In_List(type)) {
				return(true);
			}
		}
	}
	return(false);
}


namespace {

SuperRules::AITarget Default_AI_Mode(SuperWeaponType type)
{
	switch (type) {
		case SUPER_GENERIC_WARHEAD: return(SuperRules::AITarget::Offensive);
		case SUPER_UNIT_DELIVERY: return(SuperRules::AITarget::ParaDrop);
		case SUPER_SONAR_PULSE: return(SuperRules::AITarget::Stealth);
		case SUPER_BATTERY: return(SuperRules::AITarget::LowPower);
		case SUPER_EM_PULSE: return(SuperRules::AITarget::None);
		case SUPER_DROP_PODS: return(SuperRules::AITarget::DropPod);
		case SUPER_HUNTER_SEEKER: return(SuperRules::AITarget::HunterSeeker);
		default: return(SuperRules::AITarget::None);
	}
}

}


/// <summary>
/// Does this superweapon choose its own target (SW.AITargeting) or belong to a behavior that has no
/// stock computer rule? The computer's stock rules handle the others.
/// </summary>
bool HouseClass::Super_Weapon_Uses_Chosen_Target(SuperClass const * super) const
{
	SuperWeaponKeys const & keys = super->Class->Keys;
	SuperRules::AITarget const mode = (SuperRules::AITarget)keys.AITargeting;
	if (mode != SuperRules::AITarget::Default && mode != SuperRules::AITarget::IronCurtain && mode != SuperRules::AITarget::ForceShield) {
		return(true);
	}
	switch (super->Class->Type) {
		case SUPER_GENERIC_WARHEAD:
		case SUPER_UNIT_DELIVERY:
		case SUPER_SONAR_PULSE:
		case SUPER_BATTERY:
			return(true);

		default:
			return(false);
	}
}


/// <summary>
/// Do all the conditions of SW.AITargeting.Constraints hold for this house? They count for a superweapon of any type,
/// also one that aims by the computer's stock rules (Ares).
/// </summary>
/// <param name="by_hand">Does a player's click fire it? The Attacked, LowPower, LightningStorm_Inactive and
/// Dominator_Inactive constraints do not hold a player back (Ares).</param>
bool HouseClass::Super_Constraints_Hold(SuperClass const * super, bool by_hand) const
{
	using namespace SuperRules;

	unsigned const not_by_hand = CONSTRAINT_ATTACKED | CONSTRAINT_LOW_POWER | CONSTRAINT_STORM_INACTIVE | CONSTRAINT_DOMINATOR_INACTIVE;
	SuperWeaponKeys const & keys = super->Class->Keys;
	unsigned const need = by_hand ? keys.AIConstraints & ~not_by_hand : keys.AIConstraints;
	bool const attacked = LATime != 0 && LATime + TICKS_PER_MINUTE > Frame;
	bool const low_power = Power_Fraction() < 1.0;
	if ((need & CONSTRAINT_ENEMY) && Enemy == HOUSE_NONE) return(false);
	if ((need & CONSTRAINT_STORM_INACTIVE) && LightningStormClass::Is_Active_Or_Pending()) return(false);
	if ((need & CONSTRAINT_DOMINATOR_INACTIVE) && PsychicDominatorClass::Is_Active()) return(false);
	if ((need & CONSTRAINT_ATTACKED) && !attacked) return(false);
	if ((need & CONSTRAINT_LOW_POWER) && !low_power) return(false);
	if ((need & CONSTRAINT_OFFENSIVE_SET) && PreferredTargetCell == CELL_NONE) return(false);
	if ((need & CONSTRAINT_OFFENSIVE_CLEAR) && PreferredTargetCell != CELL_NONE) return(false);
	if ((need & CONSTRAINT_DEFENSIVE_SET) && PreferredDefensiveCell == CELL_NONE) return(false);
	if ((need & CONSTRAINT_DEFENSIVE_CLEAR) && PreferredDefensiveCell != CELL_NONE) return(false);
	return(true);
}


/// <summary>
/// Chooses where this house fires a superweapon by the rules SW.AITargeting names (or the behavior's
/// default), as the computer does and as SW.AutoFire and SW.UseAITargeting do for a player.
/// </summary>
/// <param name="cell">Receives the cell to aim at, CELL_NONE for a weapon that needs no cell.</param>
/// <param name="by_hand">Does a player's click fire it? The Attacked, LowPower, LightningStorm_Inactive and
/// Dominator_Inactive constraints do not hold a player back (Ares).</param>
/// <returns>Returns true when the weapon should fire now. A mode that finds no target, a constraint
/// that does not hold, or a target the weapon's rules refuse gives false.</returns>
bool HouseClass::Pick_Super_Target(SuperClass const * super, Cell & cell, bool by_hand)
{
	using namespace SuperRules;

	SuperWeaponKeys const & keys = super->Class->Keys;
	AITarget mode = (AITarget)keys.AITargeting;
	if (mode == AITarget::Default) {
		mode = Default_AI_Mode(super->Class->Type);
	}
	cell = CELL_NONE;

	if (!Super_Constraints_Hold(super, by_hand)) return(false);

	bool const attacked = LATime != 0 && LATime + TICKS_PER_MINUTE > Frame;
	bool const low_power = Power_Fraction() < 1.0;
	bool needs_cell = true;
	switch (mode) {
		case AITarget::Default:
		case AITarget::None:
			return(false);

		case AITarget::IronCurtain:
			// Help for soldiers in a fight. The other computer players leave it to their teams.
			if (!Leads_Own_Army() || super->Class->Type == SUPER_CHRONOSPHERE) return(false);
			cell = AdvancedAI->Place_To_Support(*super->Class);
			break;

		case AITarget::ForceShield:
			if (!Leads_Own_Army()) return(false);
			cell = AdvancedAI->Place_To_Aim(AdvancedAITargets::AimType::HOME);
			break;

		case AITarget::Nuke:
		case AITarget::MultiMissile:
		case AITarget::LightningStorm:
		case AITarget::Offensive:
			if (Enemy == HOUSE_NONE) return(false);
			cell = Pick_Strike_Target();
			break;

		case AITarget::PsychicDominator:
			if (Enemy == HOUSE_NONE) return(false);
			cell = Pick_Dominator_Target();
			break;

		case AITarget::GeneticMutator:
			cell = Pick_Mutator_Target();
			break;

		case AITarget::ParaDrop:
			cell = Pick_Drop_Target();
			break;

		case AITarget::DropPod:
		case AITarget::LightningRandom: {
			Cell const random_cell = Random_Cell_In_Zone(Random_Pick(ZONE_NORTH, ZONE_WEST));
			cell = Map.Nearby_Location(random_cell, SPEED_FOOT);
			break;
		}

		case AITarget::Self:
			for (int index = 0; index < Buildings.Count(); index++) {
				BuildingClass const * building = Buildings[index];
				if (building->House == this && building->IsActive && !building->IsInLimbo && building->Strength > 0 && building->Is_Powered_On()
						&& building->Grants_Super_Weapon(super->Class->HeapID)) {
					cell = building->Center_Coord().As_Cell();
					break;
				}
			}
			break;

		case AITarget::Base:
			cell = ConYards.Count() > 0 ? ConYards[0]->Center_Coord().As_Cell() : Starting_Cell_Or_Default();
			break;

		case AITarget::EnemyBase:
			if (Enemy == HOUSE_NONE) return(false);
			cell = Houses[Enemy]->Starting_Cell_Or_Default();
			if (Runs_Advanced_AI()) {
				cell = AdvancedAI->Place_To_Aim(AdvancedAITargets::AimType::BASE);
				if (cell == CELL_NONE) return(false);
			}
			cell = Map.Nearby_Location(cell, SPEED_FOOT);
			break;

		case AITarget::Stealth:
			// What is cloaked is not on the record of the advanced computer player.
			if (Is_Advanced_AI()) return(false);
			for (int index = 0; index < Technos.Count(); index++) {
				TechnoClass const * techno = Technos[index];
				if (techno->IsActive && !techno->IsInLimbo && techno->Strength > 0 && (techno->Cloak == CLOAKED) && !Is_Ally(techno)) {
					cell = techno->Center_Coord().As_Cell();
					break;
				}
			}
			break;

		case AITarget::HunterSeeker:
			if (Enemy == HOUSE_NONE) return(false);
			needs_cell = false;
			break;

		case AITarget::NoTarget:
			needs_cell = false;
			break;

		case AITarget::Attack:
			if (!Is_Human_Player() && !Rule->IsAIAttackModesFire) return(false);
			if (!attacked) return(false);
			needs_cell = false;
			break;

		case AITarget::LowPower:
			if (!Is_Human_Player() && !Rule->IsAIAttackModesFire) return(false);
			if (!low_power) return(false);
			needs_cell = false;
			break;

		case AITarget::LowPowerAttack:
			if (!Is_Human_Player() && !Rule->IsAIAttackModesFire) return(false);
			if (!low_power || !attacked) return(false);
			needs_cell = false;
			break;
	}

	if (!needs_cell) {
		return(true);
	}
	Cell const preferred = Preferred_Super_Cell(super, Default_AI_Preference(mode));
	if (preferred != CELL_NONE) {
		cell = preferred;
	}
	if (cell == CELL_NONE || !Map.In_Radar(cell)) {
		return(false);
	}
	// The modes that aim at a random or open cell rather than at an object.
	bool const picks_empty_cell = mode == AITarget::ParaDrop || mode == AITarget::DropPod || mode == AITarget::LightningRandom;
	return(super->Class->Fits_AI_Target(this, cell, picks_empty_cell));
}


/// <summary>
/// The cell a trigger action set that this superweapon aims at in place of the computer's own pick
/// (SW.AITargeting.Preference, or the given default when the key is not set): the offensive cell
/// (action 135), the defensive cell (action 140), or CELL_NONE when that cell is clear or the
/// preference is None.
/// </summary>
Cell HouseClass::Preferred_Super_Cell(SuperClass const * super, SuperRules::AIPreference fallback) const
{
	using SuperRules::AIPreference;
	AIPreference preference = AIPreference(super->Class->Keys.AIPreference);
	if (preference == AIPreference::Default) {
		preference = fallback;
	}
	switch (preference) {
		case AIPreference::Offensive: return(PreferredTargetCell);
		case AIPreference::Defensive: return(PreferredDefensiveCell);
		default: return(CELL_NONE);
	}
}
