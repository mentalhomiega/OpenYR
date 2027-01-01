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

/* $Header: /CounterStrike/HOUSE.H 1     3/03/97 10:24a Joe_bostic $ */
/***********************************************************************************************
 ***              C O N F I D E N T I A L  ---  W E S T W O O D  S T U D I O S               ***
 ***********************************************************************************************
 *                                                                                             *
 *                 Project Name : Command & Conquer                                            *
 *                                                                                             *
 *                    File Name : HOUSE.H                                                      *
 *                                                                                             *
 *                   Programmer : Joe L. Bostic                                                *
 *                                                                                             *
 *                   Start Date : May 21, 1994                                                 *
 *                                                                                             *
 *                  Last Update : May 21, 1994   [JLB]                                         *
 *                                                                                             *
 *---------------------------------------------------------------------------------------------*
 * Functions:                                                                                  *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */

#pragma once

#include <algorithm>
#include <array>
#include <memory>
#include <string>
#include <type_traits>
#include <vector>

#include "advancedai/style.h"
#include "_house.h"
#include "base.h"
#include "builtype.h"
#include "cargo.h"
#include "computerai.h"
#include "coord.h"
#include "counter.h"
#include "credits.h"
#include "dropship.h"
#include "ftimer.h"
#include "houseset.h"
#include "object.h"
#include "region.h"
#include "rgb.h"
#include "storage.h"
#include "teamtype.h"
#include "timer.h"
#include "typelist.h"
#include "utracker.h"

#include "aircraft.hh"
#include "diff.hh"
#include "house.hh"
#include "infantry.hh"
#include "prodfail.hh"
#include "quarry.hh"
#include "rtti.hh"
#include "source.hh"
#include "state.hh"
#include "struct.hh"
#include "super.hh"
#include "tiberium.hh"
#include "unit.hh"
#include "urgency.hh"
#include "zone.hh"

template<class T> class DynamicVectorClass;
class TriggerClass;
class FootClass;
class FactoryClass;
class HouseTypeClass;
class SideClass;
class ObjectClass;
class TechnoClass;
class TagClass;
class BuildingClass;
class WaypointPathClass;
class WaypointClass;
class SuperClass;
class AbstractClass;
class AdvancedAIClass;
class UnitClass;
class CCINIClass;
class ObjectTypeClass;
class SaveStreamClass;
template<class T> class DynamicVectorClass;


/****************************************************************************
**	Certain aspects of the house "country" are initially set by the scenario
**	control file. This information is static for the duration of the current
**	scenario, but is dynamic between scenarios. As such, it can't be placed in
**	the static HouseTypeClass structure, but is embedded into the house
**	class instead.
*/
class HouseStaticClass {
	public:
		HouseStaticClass(void);

		/*
		**	This value indicates the degree of smartness to assign to this house.
		**	A value is zero is presumed for human controlled houses.
		*/
		int IQ;

		/*
		**	This is the buildable tech level for this house. This value is used
		**	for when the computer is deciding what objects to build.
		*/
		int TechLevel;

		/*
		**	This is the original ally specification to use at scenario
		**	start. Various forces during play may adjust the ally state
		**	of this house.
		*/
		HouseSet Allies;

		/*
		**	This records the initial credits assigned to this house when the scenario
		**	was loaded.
		*/
		int InitialCredits;

		// The map edge this house's reinforcements and support planes come in from (gamemd
		// HouseClass::StartingEdge, 0x1E0). SOURCE_NONE when a campaign house record omits Edge.
		// Planes then use Base_Edge, and ground reinforcements use north.
		SourceType Edge;

		// Carries the scenario supplied house control to or from a save game.
		template<typename S>
		void Serialize(S & stream)
		{
			stream.Serialize(IQ);
			stream.Serialize(TechLevel);
			stream.Serialize(Allies);
			stream.Serialize(InitialCredits);
			stream.Serialize(Edge);
		}
};


namespace SuperRules { enum class AIPreference; }


/****************************************************************************
**	Player control structure. Each player (computer or human) has one of
**	these structures associated. These are located in a global array.
*/
class HouseClass : public AbstractClass
{
		typedef AbstractClass BASECLASS;

	public:
		/*
		 * This is this house's own index into the Houses heap, assigned as the house is
		 * created. It doubles as the house's identifier in ally bit fields and cell ownership.
		 */
		HousesType HeapID;

		/*
		**	Pointer to the HouseTypeClass that this house is "owned" by.
		**	All constant data for a house type is stored in that class.
		*/
		HouseTypeClass * Class;

		/*
		 * These are the triggers attached to this house rather than to an object or a cell. The
		 * house springs them all once per AI pass and lets each decide if it has really fired.
		 */
		DynamicVectorClass<TagClass *> HouseTags;

		/*
		 * These are the construction yards this house owns. Which sides' objects the house is
		 * able to build is decided from the yards on this list.
		 */
		DynamicVectorClass<BuildingClass *> ConYards;

		// The tech secret labs this house owns; each offers one item to build whatever its prerequisites.
		DynamicVectorClass<BuildingClass *> SecretLabs;

		// What this house holds in each Ares tunnel network, by index into RulesClass::TunnelTypes; shorter when the house has used no later network.
		std::vector<CargoClass> TunnelCargo;

		/*
		**	This is the handicap (difficulty level) assigned to this house.
		*/
		DiffType Difficulty;

		/*
		**	Override handicap control values.
		*/
		double FirepowerBias;
		double GroundspeedBias;		// Filled from the rules but never read, as in gamemd.
		double AirspeedBias;		// Filled from the rules but never read, as in gamemd.
		double ArmorBias;		// Filled from the rules but never read, as in gamemd.
		double ROFBias;
		double CostBias;		// Filled from the rules but never read, as in gamemd.
		double BuildSpeedBias;	// Filled from the rules but never read, as in gamemd.
		double RepairDelay;
		double BuildDelay;

		/*
		**	The initial house data as loaded from the scenario control file is
		**	stored here. Although this data changes for each scenario, it remains
		**	static for the duration of the current scenario.
		*/
		HouseStaticClass Control;

		/*
		 * This records what the computer is currently willing to spend money on. A house that
		 * is hard up alternates between structures and units rather than paying for both.
		 */
		enum {
			EVERYTHING,
			BUILDINGS,
			UNITS,
			NOTHING
		} ProductionMode;

		/*
		**	This is the house type that this house object should act like. This
		**	value controls production choices and radar cover plate imagery.
		*/
		HousesType ActLike;

		/*
		**	The country this house is, which RequiredHouses and ForbiddenHouses test. It is the
		**	country its record names with Country=, or the house's own country when none is named,
		**	so ActLike does not change it.
		*/
		HousesType OwnCountry;

		/*
		**	If this house is controlled by the player, then this flag will be true. The
		**	computer controls all other active houses.
		*/
		bool IsHuman;

		/*
		**	If the player can control units of this house even if the player doesn't
		**	own units of this house, then this flag will be true.
		*/
		bool IsPlayerControl;

		/*
		**	This flag enables production. If the flag is false, production is disabled.
		**	By timing when this flag gets set, the player can be given some breathing room.
		*/
		bool IsStarted;

		/*
		**	Cleared when one of the computer's naval structures could not be placed; the computer
		**	then drops naval structures from its base plan.
		*/
		bool IsNavalPlaceable;

		// Set by the autotest to log each structure a computer house starts and where it places it.
		static bool TraceBuilding;

		/*
		**	Set once this house has stolen the technology of the first, second or third side.
		*/
		bool IsSide0TechStolen;
		bool IsSide1TechStolen;
		bool IsSide2TechStolen;

		// The types this house has reverse engineered, by name; it builds them without their prerequisites.
		std::vector<std::string> ReversedTypes;

		// The countries whose plans this house keeps from a captured FactoryOwners.Permanent structure (Ares), by name.
		std::vector<std::string> FactoryPlans;

		// Set once a spy of this house has entered another house's barracks or war factory: the
		// trainable infantry or vehicles this house builds from then on start as veterans.
		bool IsBarracksInfiltrated;
		bool IsWarFactoryInfiltrated;

		// Set by a spy on a structure with SpyEffect.Custom: the new ships, aircraft or structures this house builds start
		// as veterans, and the bits of the kinds of technology it has stolen (SpyEffect.StolenTechIndex).
		bool IsNavalSpied;
		bool IsAircraftSpied;
		bool IsBuildingSpied;
		unsigned int StolenTechs;

		// While the blackout runs, this house's structures make no power.
		CDTimerClass<FrameTimerClass> PowerBlackout;
		bool IsPowerBlackout;

		// The frames before the next combat alert (Phobos CombatAlert.Interval); started when one is raised.
		FrameCountdown CombatAlertTimer;

		// How many of this house's structures with a PowersUnit type are working.
		int PoweredUnitCenters;

		// How many objects this house has in service that gather ore (HouseClass::RegisterGain and RegisterLoss keep it).
		int CountResourceGatherers;
		int CountResourceDestinations;

		// While the outage runs, this house has no radar (a lightning storm called by an enemy).
		CDTimerClass<FrameTimerClass> RadarBlackout;
		bool IsRadarBlackout;

		/*
		**	When alerted, the house will create teams of the special "auto" type and
		**	will generate appropriate units to fill those team types.
		*/
		bool IsAlerted;

		/*
		 * If this house may raise teams from its AI triggers, then this flag will be true. A
		 * scenario can hold an opponent's team building back until it is ready for it.
		 */
		bool IsAITriggersOn;

		/*
		**	If automatic base building is on, then this flag will be set to true.
		*/
		bool IsBaseBuilding;

		/*
		**	If the house has been discovered, then this flag will be set
		**	to true. However, the trigger even associated with discovery
		**	will only be executed during the next house AI process.
		*/
		bool IsDiscovered;

		/*
		**	If this house is played by a human in a multiplayer game, this flag
		**	keeps track of whether this house has been defeated or not.
		*/
		bool IsDefeated;

		/*
		 * If this house watches the match rather than plays it, then this flag will be true.
		 * It starts defeated, owns nothing, and is left out of every count, list and score.
		 */
		bool IsObserver;

		/*
		**	These flags are used in conjunction with the BorrowedTime timer. When
		**	that timer expires and one of these flags are set, then that event is
		**	applied to the house. This allows a dramatic pause between the event
		**	trigger and the result.
		*/
		bool IsToDie;
		bool IsToWin;
		bool IsToLose;

		/*
		**	This flag is set when a transport carrying a civilian has been
		**	successfully evacuated. It is presumed that a possible trigger
		**	event will be sprung by this event.
		*/
		bool IsCivEvacuated;

		/*
		 * If this house's firestorm defense is raised, then this flag will be true. Every
		 * firestorm wall the house owns is live while it is set, and bars movement through it.
		 */
		bool FirestormDefenseActivated;

		/*
		 * The defense was raised by a trigger action rather than by the super weapon. It drops when the
		 * house runs out of power, and the Deactivate Firestorm action may lower it.
		 */
		bool IsFirestormFromTrigger;

		/*
		 * If this house owns a threat rating structure, then this flag will be true. Its units
		 * then weigh targets by their own coefficients instead of by the blunt default rules.
		 */
		bool IsThreatRatingNodeActive;

		/*
		**	If potentially something changed that might affect the sidebar list of
		**	buildable objects, then this flag indicates that at the first LEGAL opportunity,
		**	the sidebar will be recalculated.
		*/
		bool IsRecalcNeeded;

		/*
		 * This is the network address of the player controlling this house, recorded for the
		 * end of game statistics.
		 */
		int IPAddress;

		/*
		 * This is the identifier of the online clan the player belongs to, recorded for the
		 * end of game statistics.
		 */
		int SquadID;

		/*
		 * If contact with this player has been lost, then this flag will be true. Such a house
		 * is reported as having dropped out rather than as having resigned.
		 */
		bool LostConnection;

		/*
		 * This is the waypoint path that the player is currently plotting into. If PATH_NONE,
		 * then no path is being edited.
		 */
		PathType SelectedPath;

		/*
		 * These are the waypoint paths the player has plotted for this house. A path is only
		 * created once something is placed into it.
		 */
		WaypointPathClass * Paths[PATH_COUNT];

		/*
		**	If the map has been completely revealed to the player, then this flag
		**	will be set to true. By examining this flag, a second "reveal all map"
		**	crate won't be given to the player.
		*/
		bool IsVisionary;

		// A working spy satellite structure is showing this house the whole map.
		bool IsSpySatActive;

		/*
		**	This flag is set to true when the house has determined that
		**	there is insufficient Tiberium to keep the harvesters busy.
		**	In such a case, the further refinery/harvester production
		**	should cease. This is one of the first signs that the endgame
		**	has begun.
		*/
		bool IsTiberiumShort;

		/*
		**	These flags are used for the general house trigger events of being
		**	spied and thieved. The appropriate flag will be set when the event
		**	occurs.
		*/
		bool IsSpied;
		bool IsThieved;

		/*
		**	This flag is used to control non-human repairing of buildings.  Each
		**	house gets to repair one building per loop, and this flag controls
		**	whether this house has 'spent' its repair option this time through.
		*/
		bool DidRepair;

		/*
		**	If the JustBuilt??? variable has changed, then this flag will
		**	be set to true.
		*/
		bool IsBuiltSomething;

		// Set once the local player has been told about the current spell of low power. Not saved.
		bool IsLowPowerAnnounced;

		/*
		**	Did this house lose via resignation?
		*/
		bool IsResigner;

		/*
		**	Did this house lose because the player quit?
		*/
		bool IsGiverUpper;

		/*
		 * If this house has been told to send everything hunting, then this flag will be true.
		 * Targets outside the designated Enemy are valued lowest, so the hunt converges on it.
		 */
		bool IsAllToHunt;

		/*
		**	If this computer controlled house has reason to be mad at humans,
		**	then this flag will be true. Such a condition prevents alliances with
		**	a human and encourages the computers players to ally amongst themselves.
		*/
		bool IsParanoid;

		/*
		**	A gap generator shrouded cells and all units of this house must perform
		**	a look just in case their look radius intersects the shroud area.
		*/
		bool IsToLook;

		/*
		**	The effective IQ that the [IQ] gates compare against (gamemd's IQLevel2). It starts
		**	at Control.IQ and becomes MaxIQ for a computer house that a skirmish or multiplayer
		**	match sets up and for a house taken over by the computer. Control.IQ (gamemd's IQLevel)
		**	keeps the map's value, or 0 for such a computer house, and the sell gate reads it.
		*/
		int IQ;

		/*
		**	This records the current state of the base. This state is used to control
		**	what action the base will perform and directly affects production and
		**	unit disposition. The state will change according to time and combat
		**	events.
		*/
		StateType State;

		/*
		**	These super weapon control objects are used to control the recharge
		**	and availability of these special weapons to this house.
		*/
		DynamicVectorClass<SuperClass *> SuperWeapon;

		/*
		**	This is a record of the last building that was built. For buildings that
		**	were built as a part of scenario creation, it will be the last one
		**	discovered.
		*/
		StructType JustBuiltStructure;
		InfantryType JustBuiltInfantry;
		UnitType JustBuiltUnit;
		AircraftType JustBuiltAircraft;

		/*
		**	This records the number of triggers associated with this house that are
		**	blocking a win condition. A win will only occur if all the blocking
		**	triggers have been deleted.
		*/
		int Blockage;

		/*
		**	For computer controlled houses, there is an artificial delay between
		**	performing repair actions. This timer regulates that delay. If the
		**	timer has not expired, then no repair initiation is allowed.
		*/
		CDTimerClass<FrameTimerClass> RepairTimer;

		/*
		**	This timer controls the computer auto-attack logic. When this timer expires
		**	and the house has been alerted, then it will create a set of attack
		**	teams.
		*/
		CDTimerClass<FrameTimerClass> AlertTime;

		/*
		**	This timer is used to handle the delay between some catastrophic
		**	event trigger and when it is actually carried out.
		*/
		CDTimerClass<FrameTimerClass> BorrowedTime;

		/*
		**	Record of gains and losses for this house during the course of the
		**	scenario.
		*/
		unsigned CreditsSpent;
		unsigned HarvestedCredits;
		int StolenBuildingsCredits;

		/*
		**	This is the running count of the number of units owned by this house. This
		**	value is used to keep track of ownership limits.
		*/
		int CurUnits;
		int CurBuildings;
		int CurInfantry;
		int CurAircraft;

		/*
		**	This is the running total of the number of credits this house has accumulated.
		*/
		StorageClass Tiberium;
		int Credits;
		int Capacity;
		StorageClass Weed;

		/// Unused
		int field_1BC = 0;

		/*
		**	Stuff to keep track of the total number of units built by this house.
		*/
		UnitTrackerClass * AircraftTotals;
		UnitTrackerClass * InfantryTotals;
		UnitTrackerClass * UnitTotals;
		UnitTrackerClass * BuildingTotals;

		/*
		**	Total number of units destroyed by this house
		*/
		UnitTrackerClass * DestroyedAircraft;
		UnitTrackerClass * DestroyedInfantry;
		UnitTrackerClass * DestroyedUnits;
		UnitTrackerClass * DestroyedBuildings;

		/*
		**	Total number of enemy buildings captured by this house
		*/
		UnitTrackerClass * CapturedBuildings;

		/*
		**	Total number of crates found by this house
		*/
		UnitTrackerClass * TotalCrates;

		/*
		**	Records the number of infantry and vehicle factories active. This value is
		**	used to regulate the speed of production.
		*/
		int AircraftFactories;
		int InfantryFactories;
		int UnitFactories;
		int BuildingFactories;
		// Ship factories (naval yards) are counted apart from the war factories (HouseClass 0x5388 in gamemd).
		int NavalFactories;

		/*
		**	This is the accumulation of the total power and drain factors. From these
		**	values a ratio can be derived. This ratio is used to control the rate
		**	of building decay.
		*/
		int Power;					// Current power output.
		int Drain;					// Power consumption.

		// Power the house has whatever its buildings make, from the Auxiliary Power trigger action; below zero it drains.
		int AuxiliaryPower;

		/*
		**	For human controlled houses, only one type of unit can be produced
		**	at any one instant. These factory objects control this production.
		**	Structures, defenses (BuildCat=Combat), vehicles and ships each have their own
		**	factory, so one of each kind can be built at once. UnitFactory holds vehicles and
		**	ShipFactory holds naval unit types (Naval=yes).
		*/
		FactoryClass * AircraftFactory;
		FactoryClass * InfantryFactory;
		FactoryClass * UnitFactory;
		FactoryClass * BuildingFactory;
		FactoryClass * DefenseFactory;
		FactoryClass * ShipFactory;

		/*
		**	This target value specifies where the flag is located. It might be a cell
		**	or it might be an object.
		*/
		AbstractClass * FlagLocation;

		/*
		**	This is the flag-home-cell for this house.  This is where we must bring
		**	another house's flag back to, to defeat that house.
		*/
		Cell FlagHome;

		/*
		**	For multiplayer games, each house needs to keep track of how many
		**	objects of each other house they've killed. The last entry counts every
		**	house from the twentieth on; Kill_Slot gives a victim's entry.
		*/
		int UnitsKilled[HOUSE_MAX];
		int UnitsLost;
		int BuildingsKilled[HOUSE_MAX];
		int BuildingsLost;

		static int Kill_Slot(HousesType victim) {return(std::min<int>(victim, ARRAY_SIZE(UnitsKilled) - 1));}

		/*
		**	This keeps track of the last house to destroy one of my units.
		**	It's used for scoring multiplayer games.
		*/
		HousesType WhoLastHurtMe;

		/*
		**	This records information about the location and size of
		**	the base.
		*/
		Coord Center;			// Center of the base.
		int SpawnWaypoint;		// starting waypoint this house was placed at; -1 = never placed
		ComputerAIType ComputerAI;	// How it thinks while a computer plays it. A mission's houses are Classic.
		PlayStyleType PlayStyle;	// What it prefers, when ComputerAIType::ADVANCED plays it.
		std::unique_ptr<AdvancedAIClass> AdvancedAI;	// Made when ComputerAIType::ADVANCED first plays the house.
		int Radius;				// Average building distance from center (leptons).
		struct {
			int AirDefense = 0;
			int ArmorDefense = 0;
			int InfantryDefense = 0;

			// Carries one zone's defense ratings to or from a save game.
			template<typename S>
			void Serialize(S & stream)
			{
				stream.Serialize(AirDefense);
				stream.Serialize(ArmorDefense);
				stream.Serialize(InfantryDefense);
			}
		} ZoneInfo[ZONE_COUNT];

		/*
		**	This records information about the last time a building of this
		**	side was attacked. This information is used to determine proper
		**	response.
		*/
		int LATime;					// Time of attack.
		HousesType LAEnemy;			// Owner of attacker.

		/*
		**	This target value is the building that must be captured as soon as possible.
		**	Typically, this will be one of the buildings of this house that has been
		**	captured and needs to be recaptured.
		*/
		AbstractClass * ToCapture;

		/*
		**	The countries that have spied on this house's radar facilities. Every house
		**	of a country shares its bit, as gamemd's RadarVisibleTo does. The other side
		**	uses it to update their radar map from the cells this house's units reveal.
		*/
		CountrySet RadarSpied;

		// The countries this house's units reveal the map to, from its spied SpyEffect.RevealRadar structures (Ares).
		CountrySet UnitsRevealedTo;

		// The countries that keep that view after the spied SpyEffect.KeepRadar structure is gone (Ares).
		CountrySet KeptRevealedTo;

		void Update_Units_Revealed_To(void);

		/*
		**	Running score, based on units destroyed and units lost.
		*/
		int PointTotal;

		/*
		**	This is the targeting directions for when this house gets a
		**	special weapon.
		*/
		QuarryType PreferredTarget;

		/*
		**	A trigger action can name the cell this house's super weapons are aimed at, in place of
		**	the targets the computer would pick for itself. It is CELL_NONE until one does.
		*/
		Cell PreferredTargetCell;

		/*
		**	Where the computer raises its force shield. A trigger action, or a super weapon aimed
		**	near the base, sets the first cell and stamps the frame. The second cell, when set,
		**	is used without the time limit. Both are CELL_NONE until one is set.
		*/
		Cell PreferredDefensiveCell;
		Cell PreferredDefensiveCell2;
		int PreferredDefensiveCellStartTime;

		/*
		**	A trigger action can also fix the center of this house's base on a cell of its own, in
		**	place of the average of its buildings. It is CELL_NONE until one does.
		*/
		Cell CenterOverride;

		/*
		**	The cell gamemd keeps at HouseClass +0x5490 (BaseSpawnCell). Recalc_Center sets it to
		**	the average of the house's buildings, snapped to a free cell; start positions, MCV
		**	deploys and auto-base building set it as well. CELL_NONE until one does. It is the
		**	fallback for Starting_Cell_Or_Default when CenterOverride is not set.
		*/
		Cell BaseSpawnCell;

		// The edge of the local area that this house's base lies nearest, from its primary
		// construction yard (gamemd HouseClass::Edge, 0x577C, set by FUN_0050DB00). It is
		// north until Update_Base_Edge runs. Planes use it when Control.Edge names no edge.
		SourceType Base_Edge;

		/*
		**	The structures, vehicles, infantry and aircraft this house had on the map when the scenario
		**	finished loading, each with its kind, its type's number and the cell it stood on. A trigger
		**	action can have them put back.
		*/
		struct StartingObjectType {
			int Kind = 0;
			int Type = 0;
			Cell Position;

			template<typename S>
			void Serialize(S & stream)
			{
				stream.Serialize(Kind);
				stream.Serialize(Type);
				stream.Serialize(Position);
			}
		};
		std::vector<StartingObjectType> StartingObjects;

	//private:

		/*
		**	Tracks number of each building type owned by this house. Even if the
		**	building is in construction, it will be reflected in this total.
		*/
		CounterClass BQuantity;
		CounterClass UQuantity;
		CounterClass IQuantity;
		CounterClass AQuantity;

		/*
		 * These track the number of each type actually in this house's service. Unlike the
		 * BQuantity totals, nothing is counted until it is out of limbo and under way.
		 */
		CounterClass ABQuantity;
		CounterClass AUQuantity;
		CounterClass AIQuantity;
		CounterClass AAQuantity;

		/*
		 * These track how many of each type this house has ever produced. The tally is never
		 * decremented, so a negative build limit caps the number ever made rather than owned.
		 */
		CounterClass PBQuantity;
		CounterClass PUQuantity;
		CounterClass PIQuantity;
		CounterClass PAQuantity;

		/*
		 * These track every object of each type the house owns, in limbo or not. Unlike the
		 * BQuantity totals, they count Insignificant and DontScore types too.
		 */
		CounterClass OwnedBQuantity;
		CounterClass OwnedUQuantity;
		CounterClass OwnedIQuantity;
		CounterClass OwnedAQuantity;

		/*
		**	This timer keeps track of when an all out attack should be performed.
		**	When this timer expires, send most of this house's units in an
		**	attack.
		*/
		struct AttackStruct {
			CDTimerClass<FrameTimerClass> Timer;

			/// Unused
			unsigned InitialAttack;
			AttackStruct(void) { InitialAttack = 0; }

			// Carries the all out attack schedule to or from a save game.
			template<typename S>
			void Serialize(S & stream)
			{
				stream.Serialize(Timer);
				stream.Serialize(InitialAttack);
			}
		} Attack;

	public:
		/*
		**	This records the overriding enemy that the computer will try to
		**	destroy. Typically, this is the last house to attack, but can be
		**	influenced by nearness.
		*/
		HousesType Enemy;

		// The house that Enemy, an index into Houses, stands for; NULL when there is none.
		HouseClass * Enemy_House(void) const;

		/*
		 * The enemy that a trigger action set for good (Phobos): a house, NO_FORCED_ENEMY when the anger decides, or
		 * NEVER_AN_ENEMY.
		 */
		enum : int {NO_FORCED_ENEMY = -1, NEVER_AN_ENEMY = -2};
		int ForcedEnemy;

		// Whether the attack and move script lines of Phobos look at the main enemy only: 0 no, 1 yes, -1 as the team type says.
		int EnemyOnlyMode;

		/*
		 * These are the anger records this house keeps -- one for every other house in the
		 * game, wired up as the houses are created.
		 */
		DynamicVectorClass<AngerStruct> AngerNodes;

		/*
		 * These are the scouting records this house keeps on every other house, so that the
		 * computer knows which of its rivals it has actually laid eyes on.
		 */
		DynamicVectorClass<ScoutStruct> ScoutNodes;

		/*
		**	The house expert system is regulated by this timer. Each computer controlled
		**	house will process the Expert System AI at intermittent intervals. Not only will
		**	this distribute the overhead more evenly, but will add variety to play.
		*/
		CDTimerClass<FrameTimerClass> AITimer;

		// Runs until the computer next looks for a superweapon to fire, under AISuperWeaponDelay (Phobos).
		CDTimerClass<FrameTimerClass> SuperWeaponTimer;

		// The frame in which a finished computer player may sell its base (Phobos AIFireSaleDelay), or -1 before it is finished.
		int FireSaleFrame = -1;
		// Do the structures of a person repair themselves, under ExtendedPlayerRepair (Phobos)? The repair button changes it.
		bool IsAutoRepair = true;
		CDTimerClass<FrameTimerClass> PickEnemyTimer;

		/*
		**	This elaborates the suggested objects to construct. When the specified object
		**	is constructed, then this corresponding value will be reset to nill state. The
		**	expert system decides what should be produced, and then records the
		**	recommendation in these variables.
		*/
		StructType BuildStructure;
		UnitType BuildUnit;
		InfantryType BuildInfantry;
		AircraftType BuildAircraft;

		/*
		 * This is the percent chance (0 - 100) that the house will consider its AI triggers
		 * when it goes looking for another team to raise.
		 */
		int RatioAITriggerTeam;

		/*
		 * These are the shares (0 - 100) of the house's team building effort that are meant to
		 * go toward aircraft, infantry and vehicles.
		 */
		int RatioTeamAircraft;
		int RatioTeamInfantry;
		int RatioTeamUnits;

		/*
		 * This is the number of base defense teams this house has in the field. While it is
		 * short of its minimum, the AI triggers will raise nothing but further defense teams.
		 */
		int BaseDefenseTeamCount;

		/*---------------------------------------------------------------------
		**	Constructors, Destructors, and overloaded operators.
		*/
		HouseClass(HouseTypeClass const * type = NULL);
		virtual ~HouseClass(void) override;

		virtual ClassID Class_ID(void) const override;
		virtual bool Load(SaveStreamClass & stream) override;

		virtual void Serialize(SaveStreamClass & stream) override;


		int Available_Money(void);
		int Available_Storage(void);
		int Power_Output(void);
		int Power_Drain(void);
		bool Fire_Sale(void);
		void Cheer(void);
		void Record_Starting_Forces(void);
		void Restore_Starting_Buildings(void);
		void Restore_Starting_Forces(void);
		bool Place_Scenario_Building(BuildingTypeClass const * type, Cell const & cell, BuildingClass ** placed_building = NULL);
		void Mind_Control_Base(HouseClass * target);
		void AI_Super_Weapon_Defense(SuperClass const * super, Cell const & target);
		void Restore_Mind_Controlled_Base(HouseClass * target);
		void All_To_Hunt(void);
		bool Is_Coop_Partner(void) const;

		virtual RTTIType Fetch_RTTI(void) const override;
		virtual void Compute_CRC(CRCEngine &) const override;
		virtual int Fetch_Heap_ID(void) const override;

		/*---------------------------------------------------------------------
		**	Member function prototypes.
		*/
		Cell Random_Cell_In_Zone(ZoneType zone) const;
		static void Computer_Paranoid(void);
		bool Is_Allowed_To_Ally(HouseClass const * house) const;
		void Super_Weapon_Handler(void);
		int * Factory_Counter(RTTIType rtti, bool naval = false);
		int Factory_Count(RTTIType rtti, bool naval = false) const;
		DiffType Assign_Handicap(DiffType handicap);
		UnitClass * Find_Nearest_Enemy_Unit_In_Spread(Coord const & coord) const;
		Cell Where_To_Go(FootClass const * object) const;
		Cell Zone_Cell(ZoneType zone) const;
		ZoneType Which_Zone(Coord const & coord) const;
		ZoneType Which_Zone(ObjectClass const * object) const;
		ZoneType Which_Zone(Cell const & cell) const;
		Cell Find_Cell_In_Zone(TechnoClass const * techno, ZoneType zone) const;
		ProdFailType Begin_Production(RTTIType type, int id, bool resume=false);
		ProdFailType Suspend_Production(RTTIType type, int id);
		ProdFailType Abandon_Production(RTTIType type, int id);
		ProdFailType Abandon_Production(RTTIType type, int id, BuildCatType buildcat, bool naval);
		bool Place_Object(RTTIType type, int id, Cell const & cell);
		bool Manual_Place(BuildingClass * builder, BuildingClass * object);
		void Just_Built(TechnoClass * product);
		void Special_Weapon_AI(SuperWeaponType id);
		bool Place_Special_Blast(SuperWeaponType id, Cell const & cell);
		int First_Super_Index(SuperWeaponType type) const;
		Cell Pick_Ion_Cannon_Target(void);
		Cell Pick_Target_By_Type(QuarryType quarry);
		Cell Pick_Strike_Target(void);
		Cell Pick_Drop_Target(void);
		SourceType Entry_Edge(void) const;
		SourceType Opposite_Base_Edge(void) const;
		SourceType Starting_Edge(void) const;
		void Update_Base_Edge(BuildingClass const * factory);
		AircraftClass * Send_Plane(AircraftTypeClass const * type, MissionType mission, Cell const & target, TechnoTypeClass const * passengers = NULL, int count = 0, AbstractClass * target_object = NULL, FootClass * cargo = NULL, Cell const & start = CELL_NONE);
		Cell Pick_Mutator_Target(void);
		Cell Pick_Dominator_Target(void);
		bool Flag_Attach(Cell const & cell, bool set_home = false);
		bool Flag_Attach(UnitClass * object, bool set_home = false);
		bool Flag_Remove(AbstractClass * target, bool set_home = false);
		void Init_Data(int color, HousesType house, int credits);
		Coord Find_Build_Location(BuildingClass * building) const;
		BuildingClass * Find_Building(StructType type, ZoneType zone=ZONE_NONE) const;
		int Expert_AI(void);
		void Center_Base_Near_Start(void);
		void Production_Begun(TechnoClass const * rtti);
		void Sell_Wall(Cell const & cell, bool quiet = true);
		// Each reason goes into the debug log with the house and frame.
		bool Flag_To_Die(char const * reason);
		bool Flag_To_Win(char const * reason, bool silent = false);
		bool Flag_To_Lose(char const * reason, bool silent = false);
		void Flag_To_End(void);
		void Make_Ally(HouseClass * house, bool announce = true);
		void Make_Ally(HousesType house);
		void Make_Ally(ObjectClass * object);
		void Make_Enemy(HouseClass * house);
		void Make_Enemy(HousesType house);
		void Make_Enemy(ObjectClass * object);
		void Become_ObiWan(void);
		bool Is_Ally(HousesType house) const;
		bool Is_Ally(HouseClass const * house) const;
		bool Is_Ally(ObjectClass const * object) const;
		bool Is_Ally(AbstractClass const * target) const;
		bool Shares_View_With(HouseClass const * house) const;
		bool Sees_Whole_Map(void) const;
		bool Is_Watching(void) const;
		HouseClass * Player_View(void) const;
		bool Is_Player_View(void) const;
		// The houses Is_Ally answers yes for: this house and its allies.
		HouseSet Allied_Houses(void) const {HouseSet allied = Allies; allied.Set(this); return(allied);}
		bool Is_Ally_Of_Player_View(void) const;
		HouseSet Sight_Viewers(void) const;
		bool Has_Powered_Unit_Source(TechnoTypeClass const * type) const;
		bool Has_Working_Building(TypeList<BuildingTypeClass const *> const & types) const;
#ifdef _DEBUG
		void Debug_Dump(MonoClass *mono) const;
		void Print_Zone_Stats(int x, int y, ZoneType zone, MonoClass * mono) const;
#endif
		virtual void AI(void) override;
		void Expire_Blackouts(void);
		void Resolve_End_Flags(void);
		void Check_Multiplayer_Defeat(void);
		bool Owns_Nothing_Active(void) const;
		void Run_Computer_Production(void);
		void Refresh_Production_Options(void);

		void Add_Anger(int level, HouseClass const * house);
		void Pick_Enemy_By_Anger(void);
		void Force_Enemy(int enemy);
		int Frames_Between_Teams(void) const;
		int Dynamic_Team_Delay(void) const;
		bool Is_Repairing_Base_Nodes(void) const;
		void Set_Frames_Between_Teams(int frames);
		void Mark_Scouted(HouseClass const * house);

		void Begin_Construction(void);
		void Begin_Construction(Cell const & center);
		void Start_Computer_Base(BuildingClass const & yard);
		void Gather_At_Base(void);
		int Acted_Mask(void) const;
		int Own_Mask(void) const;
		char const * Own_Country_Name(void) const;
		SideClass const * Acted_Side(void) const;
		bool Is_Acted_Tower(BuildingTypeClass const * type) const;
		template<typename T> T const * Get_First_Acted(DynamicVectorClass<T const *> const & list) const;
		template<typename T> bool Is_Acted_Candidate(T const * type) const;
		int Planning_Side(void) const;
		UnitTypeClass const * Preferred_Harvester(void) const;
		UnitTypeClass const * Country_Unit(DynamicVectorClass<UnitTypeClass const *> const & list) const;
		UnitTypeClass const * Country_Harvester(void) const;
		int Count_Resource_Gatherers(void) const;
		bool Is_Harvester_Unit(UnitTypeClass const * type) const;
		template<typename T> T const * Get_Preferred(DynamicVectorClass<T const *> const & list) const;
		template<typename T> bool Owns_Any(CounterClass const & tally, TypeList<T const *> const & list, int first = -1) const;
		template<typename T> int Count_Owned(CounterClass const & tally, TypeList<T const *> const & list) const;
		bool Team_Breaks_Build_Limit(TeamTypeClass const & team) const;
		bool AI_Has_Prerequisites(TechnoTypeClass const * type, DynamicVectorClass<BuildingTypeClass const *> & owned, int ownedcount) const;
		bool AI_Prerequisite_Planned(int pre, DynamicVectorClass<BuildingTypeClass const *> & owned, int ownedcount) const;
		bool AI_Prerequisite_List_Planned(TypeList<int> const & list, DynamicVectorClass<BuildingTypeClass const *> & owned, int ownedcount) const;
		void Make_Base_Nodes(void);
		static int Base_Cell_Weight_By_Distance(HouseClass const & house, Cell const & cell, int tie_breaker, int context);
		static int Base_Cell_Weight_By_Defense_Coverage(HouseClass const & house, Cell const & cell, int tie_breaker, int context);
		Cell Where_To_Place_Upgrade(BuildingTypeClass const * upgrade) const;
		BaseNodeClass * Next_Buildable_Node(void);
		bool May_Plan_Structure(BuildingTypeClass const & type) const;
		bool Can_Build_By_The_Rules(TechnoTypeClass const & type) const;
		int Base_Defense_Limit(void) const;
		BuildingTypeClass const * AI_Power_Structure(void);
		BaseNodeClass * Node_For_Structure(StructType type);
		void Count_Failed_Node(BaseNodeClass & node);
		Cell Where_To_Place_Naval_Structure(BuildingTypeClass const & buildingtype);
		Cell Where_To_Place_Building(BuildingTypeClass *buildingtype, int (*func)(HouseClass const &, Cell const &, int, int), int context);
		void Calculate_Defense_Values(BuildingClass const * building, int value, int * values, Rect const & area) const;
		DynamicVectorClass<BuildingTypeClass *> Get_Anti_Air_Defense_Buildings(DynamicVectorClass<BuildingTypeClass const *> & owned) const;
		DynamicVectorClass<BuildingTypeClass *> Get_Anti_Armor_Defense_Buildings(DynamicVectorClass<BuildingTypeClass const *> & owned) const;
		DynamicVectorClass<BuildingTypeClass *> Get_Anti_Ground_Defense_Buildings(DynamicVectorClass<BuildingTypeClass const *> & owned) const;

		void Recalc_Power_Drain(void);
		void Recalc_Radar_Availability(void);

		// What a trigger action made of this house's radar (Phobos): nothing, the free radar of a scenario, always or never.
		enum RadarModeType {RADAR_NORMAL, RADAR_FREE, RADAR_ALWAYS, RADAR_NEVER};
		RadarModeType RadarMode;
		void Start_Power_Blackout(int frames);
		void Start_Radar_Blackout(int frames);

		SuperClass * Find_Super(SuperWeaponType type) const;
		void Update_Present_Super_Weapons(void);
		bool Super_Weapon_Allowed(SuperClass const * super) const;
		// Has one of the house's cannons been told to fire the EMPulse weapon with this type number, and not done so yet?
		bool Is_Firing_Pulse(int type) const;
		bool Super_Weapon_Uses_Chosen_Target(SuperClass const * super) const;
		bool Super_Constraints_Hold(SuperClass const * super, bool by_hand = false) const;
		bool Pick_Super_Target(SuperClass const * super, Cell & cell, bool by_hand = false);
		Cell Preferred_Super_Cell(SuperClass const * super, SuperRules::AIPreference fallback) const;
		int Battery_Power(void) const;
		bool Battery_Affects(BuildingTypeClass const * type, bool overpower) const;
		void Enable_Available_Super_Weapons(void);
		// Shows the sidebar button for a super weapon. It does not test the house; callers check for the local player first.
		void Add_Super_Cameo(int s);

		// A cost, split by what stops the objects it stands for.
		struct ForceKindsType {
			long long Infantry = 0;
			long long Armor = 0;
			long long Air = 0;

			// The share of one of the three kinds, in 300ths. At least a sixth of each is always expected, and a third while the enemies have nothing.
			int Share(long long kind) const
			{
				long long const total = Infantry + Armor + Air;
				return(total > 0 ? 50 + (int)(kind * 150 / total) : 100);
			}

			long long Total(void) const {return(Infantry + Armor + Air);}

			template<typename S>
			void Serialize(S & stream)
			{
				stream.Serialize(Infantry);
				stream.Serialize(Armor);
				stream.Serialize(Air);
			}
		};

		// The cost of armed objects, and of the flyers by the side of this house's base they are on (as As_Dir4 numbers it).
		struct EnemyForceType : ForceKindsType {
			std::array<long long, 4> AirFrom = {};

			template<typename S>
			void Serialize(S & stream)
			{
				ForceKindsType::Serialize(stream);
				stream.Serialize(AirFrom);
			}
		};

		// The most the enemies had lately, for the Improved Computer AI: it fades by half in about five minutes.
		EnemyForceType RecentEnemyForce;

		// The cost of the base's structures destroyed lately, by the side of the base and by the kind of attacker, for the Improved
		// Computer AI. It fades as RecentEnemyForce does.
		std::array<ForceKindsType, 4> RecentBaseLosses;

		void Remember_Base_Loss(BuildingClass const & building, TechnoClass const & killer);
		int Base_Side(Cell cell) const;
		bool Has_Idle_Army_Production(void);

		void Remember_Enemy_Force(bool fade);
		EnemyForceType Enemy_Force(void) const;
		bool Is_Improved_AI(void) const;
		bool Is_Advanced_AI(void) const;
		bool Runs_Advanced_AI(void) const;
		bool Leads_Own_Army(void) const;
		bool May_Start_Choice(TechnoTypeClass const & type);
		void Calculate_Enemy_Predictions(void);
		bool AI_Build_Defense(int nodeid, DynamicVectorClass<Cell> * cells);
		bool AI_Build_Protective_Walls(int nodeindex);
		DynamicVectorClass<BuildingTypeClass const *> Defense_Prerequisites(void) const;
		void AI_Plan_Anti_Air(void);
		void AI_Build_Wall(void);

		void Clear_Anger(HouseClass const * house);
		void Recalc_Threat_Regions(void);
		void Activate_Threat_Node(void);

		int Owned_Team_Count(TeamTypeClass const * teamtype) const;
		bool Can_Create_Team(TeamTypeClass const * teamtype);

		WaypointPathClass * Ensure_Path(PathType path);
		void Place_Waypoint(Coord const & coord);
		bool Select_Waypoint(Coord const & coord);
		bool Can_Place_Waypoint(Cell const & cell);
		bool Fetch_Waypoint_Data(WaypointClass * waypt, PathType & path, char & waypt_id);
		WaypointClass * Waypoint_At(Cell const & cell);
		PathType New_Waypoint_Path(void) const;
		bool Can_Add_Waypoint_To_Path(void) const;

		// Factory controls.
		static BuildCatType Build_Category(RTTIType rtti, int id);
		static bool Is_Naval_Type(RTTIType rtti, int id);
		FactoryClass * Fetch_Factory(RTTIType rtti, BuildCatType buildcat, bool naval) const;
		FactoryClass * Fetch_Factory(RTTIType rtti, int id) const;
		void Set_Factory(RTTIType rtti, BuildCatType buildcat, bool naval, FactoryClass * factory);
		void Update_Production_Mode(RTTIType type);
		void Production_Status_Changed(void) {IsRecalcNeeded = true;}

		// Ares Degrade.Enabled: whether this house's structures wear down in low power, and the wear itself.
		bool Degrades_Structures(void) const;
		void Degrade_Structures(void);
		bool Is_Reversed(ObjectTypeClass const * type) const;
		bool Is_Secret_Item(ObjectTypeClass const * type) const;

		// This house's hold in the tunnel network with that index. The const form gives an empty hold for a network the house has not used.
		CargoClass & Tunnel_Cargo(int network);
		CargoClass const & Tunnel_Cargo(int network) const;
		bool Owns_Prerequisite_Override(TechnoTypeClass const * type) const;
		// How many objects of the type the house has in service, as the A*Quantity counts hold them.
		int Active_Count(TechnoTypeClass const * type) const;
		// How many objects of the type the house owns, as the Owned*Quantity counts hold them.
		int Owned_Count(TechnoTypeClass const * type) const;
		bool Has_Keep_Alive(bool explicit_only = false, bool buildings_only = false) const;
		bool Has_Keep_Alive_Object(bool buildings_only) const;
		bool Add_Reversed(TechnoTypeClass const * type);
		bool Reverse_Engineer(TechnoTypeClass const * type);
		bool Has_Reversed_Version(TechnoTypeClass const * type) const;

		int Can_Build(ObjectTypeClass const * type, bool illegal, bool nofactory) const;
		FactoryClass * Factory_Producing_This(ObjectTypeClass const * object) const;

		TechnoTypeClass const * Suggest_New_Object(RTTIType objectype, bool kennel=false) const;
		BuildingTypeClass const * Suggest_New_Building(void) const;
		void Recalc_Center(BuildingClass const * left_out = NULL);
		Cell Starting_Cell_Or_Default(void) const;
		Coord Starting_Coord_Or_Default(void) const;
		bool Does_Enemy_Building_Exist(StructType) const;
		void Harvested(int tiberium, TiberiumType slot);
		void Store_Harvested(int tiberium, TiberiumType slot);
		int Ore_Purifiers(void) const;
		void Purified(int tiberium, TiberiumType slot);
		void Apply_Academy(TechnoClass * techno) const;
		int Self_Heal_Points(bool infantry) const;
		double Cost_Multiplier(TechnoTypeClass const * type) const;
		double Country_Armor_Multiplier(TechnoTypeClass const * type) const;
		double Country_Speed_Multiplier(TechnoTypeClass const * type) const;
		double Country_Build_Time_Multiplier(TechnoTypeClass const * type) const;
		double Country_Cost_Multiplier(TechnoTypeClass const * type) const;
		double Plant_Cost_Multiplier(TechnoTypeClass const * type) const;
		void Harvested_Weed(int weed, int slot);
		void Spend_Money(int money);
		void Refund_Money(int money);
		// Refund_Money for money the house has earned, such as an oil derrick's, which the spectator's table counts as income.
		void Earn_Money(int money);
		// With miner_alert false, a hit on a deployed ore miner raises no alert (a Malicious=no warhead, Ares).
		void Attacked(BuildingClass * source, bool miner_alert = true);
		void Adjust_Power(int adjust);
		void Adjust_Drain(int adjust);
		void Update_Spied_Radar(HouseClass * house);
		void Update_Spied_Power_Plants(void);
		void Update_Factories(RTTIType rtti, bool naval);
		double Power_Fraction(void) const;
		void Add_Auxiliary_Power(int amount);
		bool Is_Being_Drained(void) const;
		int Local_Drain(void) const;
		bool Is_Power_Blackout(void) const {return IsPowerBlackout && PowerBlackout > 0;}
		double Tiberium_Fraction(void) const;
		double Weed_Fraction(void) const;
		void Begin_Production(void) {IsStarted = true;};
		SUGGESTED_TEAM_LIST Suggested_New_Team(bool alertcheck = false);
		void Adjust_Threat(int region, int threat);
		void Tracking_Remove(TechnoClass * techno);
		void Tracking_Add(TechnoClass * techno);
		void Tracking_Absorb(TechnoClass * techno);
		void Tracking_Release(TechnoClass * techno);
		static void Post_Load_Game(void);

		// Has every house check its radar and spy satellite again on its next turn.
		static void Recheck_All_Radars(void);
		void Tracking_Active_Remove(TechnoClass * techno, bool bycapture);
		void Tracking_Active_Add(TechnoClass * techno, bool bycapture);
		void Active_Remove(TechnoClass const * techno);
		void Active_Add(TechnoClass const * techno);

		UrgencyType Check_Fire_Sale(void);
		UrgencyType Check_Raise_Money(void);

		bool AI_Fire_Sale(UrgencyType urgency);
		bool AI_Raise_Money(UrgencyType urgency);

		void AI_Super_Weapons(void);
		void Fire_Super_At(SuperClass * super, Cell const & cell);
		void AI_Hunter_Seeker(SuperClass * super);
		void AI_Chem_Missile(SuperClass * super);
		void AI_Drop_Pods(SuperClass * super);

		void AI_Takeover(void);

		void Activate_Firestorm(void);
		void Deactivate_Firestorm(void);
		void Lost_Firestorm_Generator(void);

		bool Can_Make_Money(void);

		static void One_Time(void);

		void Invalidate_Base_Node_Position(BuildingClass * building);
		bool Is_Build_Limited(TechnoTypeClass const * type) const;

		bool Is_Player_Control(void) const;
		bool Is_Human_Player(void) const;

		bool Can_Build_Here(BuildingTypeClass const *building, Cell const & cell) const;

		/*
		**	File I/O.
		*/
		static void Read_All(CCINIClass const & ini);
		void Read_INI(CCINIClass const & ini);
		static void Write_All(CCINIClass & ini);
		void Write_INI(CCINIClass & ini);

		/*
		**	Special house actions.
		*/
		void Detach(AbstractClass const * target, bool all);

		/*
		 * These are the three loadouts the player fills in on the dropship screen; a dropship
		 * reinforcement delivers whatever is listed in the one CurrentDropship names.
		 */
		DropshipLoadoutClass DropshipLoadouts[3];

		/*
		 * This is the loadout that the next dropship reinforcement will arrive with. It
		 * advances after each delivery, so the three loadouts are spent in turn.
		 */
		int CurrentDropship;

		/// Unused
		bool HasCloakGenerator;

		/*
		 * This is the color that identifies this house on the radar, derived from its color
		 * scheme in the pixel format the display is currently running in.
		 */
		RGBClass RemapColorRGB;
		void Initialize_Radar_Color(void);
		RGBClass Laser_Color(void) const;

		/*
		 * This is the base plan for this house -- the structures the computer means to have
		 * and the cells it intends to put them in.
		 */
		BaseClass Base;

		/*
		 * These flags are raised whenever something might have changed this house's power
		 * output or radar availability; the next house AI pass recalculates and clears them.
		 */
		bool RecalcPower;
		bool RecalcRadar;

		/*
		 * This is the cell that this house's EM pulse cannon has been ordered to fire at. The
		 * cannon aims itself here when it is told to launch.
		 */
		Cell EMPDest;

		/*
		**	This count down timer class decrements and then changes
		**	the Atomic Bomb state.
		*/
		Cell NukeDest;

		/*
		**	This routine completely removes this house & all its objects from the game.
		*/
		void Clobber_All(void);

		// Destroy every object this house originally owns that is still under its control (gamemd's DestroyAll, 0x4FC6D0).
		void Destroy_All(void);

		// The trigger actions' passes: buildings only, land units (non-naval, non-building), and naval units.
		void Destroy_All_Buildings(void);
		void Destroy_All_Non_Buildings_Non_Naval(void);
		void Destroy_All_Non_Buildings_Naval(void);

		/*
		**	This routine gets called in multiplayer games when every unit, building,
		**	and infantry for a house is destroyed.
		*/
		void MPlayer_Defeated(char const * reason);
		void Defeat_Now(char const * reason);

		/*
		**	When the game's over, this routine assigns everyone their score.
		*/
		///void Tally_Score(void); // Moved to MPScore

		friend class MapEditClass;

	private:
		void Silo_Redraw_Check(int oldtib, int oldcap);
		int AI_Building(void);
		bool Can_Replace_Node(int index) const;
		bool Is_Passed_Over(BaseNodeClass const & node) const;
		bool Has_Passed_Over(StructType type) const;
		bool Is_Better_Node(BaseNodeClass const & node, BaseNodeClass const * best) const;
		int AI_Unit(void);
		bool Lacks_Shipyard_For(UnitTypeClass const & type) const;
		int AI_Infantry(void);
		int AI_Aircraft(void);
		void Update_Spy_Satellite(void);
		void Start_Borrowed_Time(void);

		/*
		**	This is a bit field record of all the other houses that are allies with
		**	this house. It is presumed that any house that isn't an ally, is therefore
		**	an enemy. A house is always considered allied with itself.
		*/
		HouseSet Allies;

		// The DamageDelay timer of the Ares low-power wear (Degrade.Enabled); stock rules leave it unread.
		CDTimerClass<FrameTimerClass> DamageTime;

		// Degrades (Ares) from a campaign map's house section: 1 or 0 when written, -1 for the country's setting.
		int Degrades;

		/*
		**	Team creation is done whenever this timer expires.
		*/
		CDTimerClass<FrameTimerClass> TeamTime;

		// The frames between two teams that a trigger action set for this house (Phobos), or -1 for the TeamDelays of the rules.
		int TeamDelay;

		// The house's own RepairBaseNodes for Easy, Normal and Hard (Phobos): 1 or 0 when set, -1 for the [Basic] value.
		int RepairBaseNodes[DIFF_COUNT];

		/*
		**	This controls the rate that the trigger time logic is processed.
		*/
		CDTimerClass<FrameTimerClass> TriggerTime;

		/*
		**	At various times, the computer may announce the player's condition. The following
		**	variables are used as countdown timers so that these announcements are paced
		**	far enough apart to reduce annoyance.
		*/
		CDTimerClass<FrameTimerClass> SpeakPowerDelay;			// Not read: the low power warning repeats only after power returns.
		CDTimerClass<FrameTimerClass> SpeakMoneyDelay;
		CDTimerClass<FrameTimerClass> SpeakMaxedDelay;

		/*
		**	This structure is used to record a build request as determined by
		**	the house AI processing. Higher priority build requests take precidence.
		*/
		struct BuildChoiceClass {
			UrgencyType	Urgency;    // The urgency of the build request.
			StructType	Structure;  // The type of building to produce.

			BuildChoiceClass(UrgencyType urgency=URGENCY_NONE, StructType structure=STRUCT_NONE) : Urgency(urgency), Structure(structure) {};
			bool operator==(BuildChoiceClass const & ) const {return(false);}
			bool operator!=(BuildChoiceClass const & ) const {return(true);}
		};

		static DynamicVectorClass<BuildChoiceClass *> BuildChoice;

	public:
		/*
		**	This vector holds the recorded status of the map regions. It is through
		**	this region information that team paths are calculated.
		*/
		RegionClass Regions[MAP_TOTAL_REGIONS];

		// Names what Regions holds: no other house and no earlier state of this one has the same number. Not saved.
		unsigned int ThreatMapID;
		void Note_Threat_Change(void);

	/*
	**	These values are for multiplay only.
	*/
	public:
		/*
		**	This is the name ("handle") the player has chosen for himself.
		*/
		TStringID<HOUSE_NAME_MAX> IniName;

		/*
		**	For multiplayer games, each house instance has a remap table; the table
		**	in the HousesTypeClass isn't used.  This variable is set to the remap
		**	table for the color the player wants to play.
		*/
		int Scheme;

		/*
		**	The packed free color this house is drawn in, or zero when it is drawn in the stock scheme of
		**	Scheme. Drawing only: the simulation never reads it.
		*/
		unsigned int CustomColor;

		int QuantityB(int index) {return(BQuantity.Value(index));}
		int QuantityU(int index) {return(UQuantity.Value(index));}
		int QuantityI(int index) {return(IQuantity.Value(index));}
		int QuantityA(int index) {return(AQuantity.Value(index));}

		/*
		 * Pointer to the coverage grid, over Base.BaseAreaRect, for the kind of defense being
		 * planned. The cell weighing routine is static, so this is how it reaches the grid.
		 */
		int *BaseAreaMap;

		/// Unused
		int field_10E20;

		/// Unused
		double field_10E28;

		/*
		 * This scales the number of base defenses the computer plans against the value of the
		 * base it is protecting. It is left at 1.0 throughout, so cost alone decides.
		 */
		double DefenseCostMultiplier;

		/// Unused
		int field_10E38 = 0;

		/*
		 * These are the shares of armor, air and infantry the house expects the enemy to
		 * field. The base defense planner builds toward whichever cover it is shortest of.
		 */
		float EnemyArmorForcePrediction;
		float EnemyAirForcePrediction;
		float EnemyInfantryForcePrediction;

		/*
		 * This is the power headroom the computer keeps in hand when it judges whether it can
		 * afford another power hungry structure, so that it stops before the base browns out.
		 */
		int PowerSurplus;
};


// The caller's tally decides whether a type still under construction counts.
template<typename T>
inline bool HouseClass::Owns_Any(CounterClass const & tally, TypeList<T const *> const & list, int first) const
{
	int const count = first < 0 ? list.Count() : std::min(first, list.Count());
	for (int index = 0; index < count; index++) {
		if (tally.Value(list[index]->HeapID) > 0) {
			return(true);
		}
	}
	return(false);
}


template<typename T>
inline int HouseClass::Count_Owned(CounterClass const & tally, TypeList<T const *> const & list) const
{
	int count = 0;
	for (int index = 0; index < list.Count(); index++) {
		count += tally.Value(list[index]->HeapID);
	}
	return(count);
}


bool Is_Withheld_Superweapon_Building(BuildingTypeClass const * type);


// Whether the country this house builds for may own the entry and plan for it: the Ownable,
// RequiredHouses, ForbiddenHouses and AIBasePlanningSide tests that Get_First_Acted applies.
template<typename T>
inline bool HouseClass::Is_Acted_Candidate(T const * type) const
{
	int mask = Acted_Mask();
	int own = Own_Mask();
	if ((mask & type->Ownable) == 0) return(false);
	if (!type->Allows_Country_Mask(own)) return(false);
	if (type->AIBasePlanningSide != -1 && type->AIBasePlanningSide != Planning_Side()) return(false);
	return(true);
}


// The first entry the country this house builds for may own and plan for, or NULL when there is
// none (HouseClass::FirstBuildableFromArray, 0x5051E0 in gamemd). A structure whose superweapon the
// game option withholds is skipped.
template<typename T>
inline T const * HouseClass::Get_First_Acted(DynamicVectorClass<T const *> const & list) const
{
	for (int index = 0; index < list.Count(); index++) {
		T const * type = list[index];
		if constexpr (std::is_same_v<T, BuildingTypeClass>) {
			if (Is_Withheld_Superweapon_Building(type)) continue;
		}
		if (Is_Acted_Candidate(type)) {
			return(type);
		}
	}
	return(NULL);
}


// For a role that must be priced or queued: the acted entry, else entry 0, else NULL.
template<typename T>
inline T const * HouseClass::Get_Preferred(DynamicVectorClass<T const *> const & list) const
{
	T const * acted = Get_First_Acted(list);
	if (acted != NULL) {
		return(acted);
	}
	return(list.Count() > 0 ? list[0] : NULL);
}


HouseClass * House_From_HousesType(HousesType house);
HouseClass * House_At(int spawn_waypoint);
HouseClass * House_From_Name(char const * name);
// The first house on the Civilian side, or NULL when there is none.
HouseClass * Civilian_House(void);
void Log_Unresolved_House(char const * section, char const * key, char const * name);
HouseClass * Placed_Object_House(char const * name);
bool House_Matches(HouseClass const * house, HousesType selector);
AircraftTypeClass const * Paradrop_Plane_Type(void);
AircraftTypeClass const * Paradrop_Plane_Type(HouseClass const * house);
