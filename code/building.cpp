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

/* $Header: /CounterStrike/BUILDING.CPP 5     3/13/97 5:18p Joe_b $ */
/***********************************************************************************************
 ***              C O N F I D E N T I A L  ---  W E S T W O O D  S T U D I O S               ***
 ***********************************************************************************************
 *                                                                                             *
 *                 Project Name : Command & Conquer                                            *
 *                                                                                             *
 *                    File Name : BUILDING.CPP                                                 *
 *                                                                                             *
 *                   Programmer : Joe L. Bostic                                                *
 *                                                                                             *
 *                   Start Date : September 10, 1993                                           *
 *                                                                                             *
 *                  Last Update : October 27, 1996 [JLB]                                       *
 *                                                                                             *
 *---------------------------------------------------------------------------------------------*
 * Functions:                                                                                  *
 *   BuildingClass::AI -- Handles non-graphic AI processing for buildings.                     *
 *   BuildingClass::Active_Click_With -- Handles cell selection for buildings.                 *
 *   BuildingClass::Animation_AI -- Handles normal building animation processing.              *
 *   BuildingClass::Assign_Target -- Assigns a target to the building.                         *
 *   BuildingClass::Begin_Mode -- Begins an animation mode for the building.                   *
 *   BuildingClass::BuildingClass -- Constructor for buildings.                                *
 *   BuildingClass::Can_Demolish -- Can the player demolish (sell back) the building?          *
 *   BuildingClass::Can_Enter_Cell -- Determines if building can be placed down.               *
 *   BuildingClass::Can_Fire -- Determines if this building can fire.                          *
 *   BuildingClass::Can_Player_Move -- Can this building be moved?                             *
 *   BuildingClass::Captured -- Captures the building.                                         *
 *   BuildingClass::Center_Coord -- Fetches the center coordinate for the building.            *
 *   BuildingClass::Charging_AI -- Handles the special charging logic for Tesla coils.         *
 *   BuildingClass::Check_Point -- Fetches the landing checkpoint for the given flight pattern.*
 *   BuildingClass::Click_With -- Handles clicking on the map while the building is selected.  *
 *   BuildingClass::Crew_Type -- This determines the crew that this object generates.          *
 *   BuildingClass::Death_Announcement -- Announce the death of this building.                 *
 *   BuildingClass::Debug_Dump -- Displays building status to the monochrome screen.           *
 *   BuildingClass::Detach -- Handles target removal from the game system.                     *
 *   BuildingClass::Detach_All -- Possibly abandons production according to factory type.      *
 *   BuildingClass::Docking_Coord -- Fetches the coordinate to use for docking.                *
 *   BuildingClass::Draw_It -- Displays the building at the location specified.                *
 *   BuildingClass::Drop_Debris -- Drops rubble when building is destroyed.                    *
 *   BuildingClass::Enter_Idle_Mode -- The building will enter its idle mode.                  *
 *   BuildingClass::Exit_Coord -- Determines location where object will leave it.              *
 *   BuildingClass::Exit_Object -- Initiates an object to leave the building.                  *
 *   BuildingClass::Factory_AI -- Handle factory production and initiation.                    *
 *   BuildingClass::Find_Exit_Cell -- Find a clear location to exit an object from this buildin*
 *   BuildingClass::Fire_Direction -- Fetches the direction of firing.                         *
 *   BuildingClass::Fire_Out -- Handles when attached animation expires.                       *
 *   BuildingClass::Flush_For_Placement -- Handles clearing a zone for object placement.       *
 *   BuildingClass::Get_Image_Data -- Fetch the image pointer for the building.                *
 *   BuildingClass::Grand_Opening -- Handles construction completed special operations.        *
 *   BuildingClass::Greatest_Threat -- Searches for target that building can fire upon.        *
 *   BuildingClass::How_Many_Survivors -- This determine the maximum number of survivors.      *
 *   BuildingClass::Init -- Initialize the building system to an empty null state.             *
 *   BuildingClass::Limbo -- Handles power adjustment as building goes into limbo.             *
 *   BuildingClass::Mark -- Building interface to map rendering system.                        *
 *   BuildingClass::Mission_Attack -- Handles attack mission for building.                     *
 *   BuildingClass::Mission_Construction -- Handles mission construction.                      *
 *   BuildingClass::Mission_Deconstruction -- Handles building deconstruction.                 *
 *   BuildingClass::Mission_Guard -- Handles guard mission for combat buildings.               *
 *   BuildingClass::Mission_Harvest -- Handles refinery unloading harvesters.                  *
 *   BuildingClass::Mission_Missile -- State machine for nuclear missile launch.               *
 *   BuildingClass::Mission_Repair -- Handles the repair (active) state for building.          *
 *   BuildingClass::Mission_Unload -- Handles the unload mission for a building.               *
 *   BuildingClass::Pip_Count -- Determines "full" pips to display for building.               *
 *   BuildingClass::Power_Output -- Fetches the current power output from this building.       *
 *   BuildingClass::Read_INI -- Reads buildings from INI file.                                 *
 *   BuildingClass::Receive_Message -- Handle an incoming message to the building.             *
 *   BuildingClass::Remap_Table -- Fetches the remap table to use for this building.           *
 *   BuildingClass::Remove_Gap_Effect -- Stop a gap generator from jamming cells               *
 *   BuildingClass::Repair -- Initiates or terminates the repair process.                      *
 *   BuildingClass::Repair_AI -- Handle the repair (and sell) logic for the building.          *
 *   BuildingClass::Revealed -- Reveals the building to the specified house.                   *
 *   BuildingClass::Rotation_AI -- Process any turret rotation required of this building.      *
 *   BuildingClass::Sell_Back -- Controls the sell back (demolish) operation.                  *
 *   BuildingClass::Shape_Number -- Fetch the shape number for this building.                  *
 *   BuildingClass::Sort_Y -- Returns the building coordinate used for sorting.                *
 *   BuildingClass::Take_Damage -- Inflicts damage points upon a building.                     *
 *   BuildingClass::Target_Coord -- Return the coordinate to use when firing on this building. *
 *   BuildingClass::Toggle_Primary -- Toggles the primary factory state.                       *
 *   BuildingClass::Turret_Facing -- Fetches the turret facing for this building.              *
 *   BuildingClass::Unlimbo -- Removes a building from limbo state.                            *
 *   BuildingClass::Update_Buildables -- Informs sidebar of additional construction options.   *
 *   BuildingClass::Value -- Determine the value of this building.                             *
 *   BuildingClass::What_Action -- Determines action to perform if click on specified object.  *
 *   BuildingClass::What_Action -- Determines what action will occur.                          *
 *   BuildingClass::Write_INI -- Write out the building data to the INI file specified.        *
 *   BuildingClass::delete -- Deallocates building object.                                     *
 *   BuildingClass::new -- Allocates a building object from building pool.                     *
 *   BuildingClass::~BuildingClass -- Destructor for building type objects.                    *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */

#include "always.h"
#include "mapparse.h"
#include "perfstat.h"

#include "autotest.h"
#include "building.h"

#include "_convert.h"
#include "_keyboar.h"
#include "_map.h"
#include "_rect.h"
#include "_rules.h"
#include "_surface.h"
#include "_tactica.h"
#include "advancedai/advancedai.h"
#include "aircraft.h"
#include "airctype.h"
#include "anim.h"
#include "animtype.h"
#include "armortypes.h"
#include "blight.h"
#include "bsurface.h"
#include "builtype.h"
#include "bullet.h"
#include "bullettype.h"
#include "ccrand.h"
#include "objectkeyrules.h"
#include "cell.h"
#include "classids.h"
#include "combat.h"
#include "conquer.h"
#include "custompalette.h"
#include "dbgprint.h"
#include "draw.h"
#include "drive.h"
#include "dsurface.h"
#include "envswitch.h"
#include "event.h"
#include "factory.h"
#include "fog.h"
#include "globals.h"
#include "gmmath.h"
#include "goptions.h"
#include "house.h"
#include "houstype.h"
#include "iloco.h"
#include "incdec.h"
#include "infantry.h"
#include "infatype.h"
#include "inline.h"
#include "ion.h"
#include "lstorm.h"
#include "ipiggy.h"
#include "isotile.h"
#include "isotype.h"
#include "laser.h"
#include "light.h"
#include "lightcon.h"
#include "mono.h"
#include "overlay.h"
#include "overtype.h"
#include "partsys.h"
#include "phobosobject.h"
#include "phobosrules.h"
#include "phobostarget.h"
#include "phobostechno.h"
#include "phobosupkeep.h"
#include "psystype.h"
#include "playerdisplay.h"
#include "queue.h"
#include "referrers.h"
#include "revent.h"
#include "radsite.h"
#include "rules.h"
#include "side.h"
#include "savestream.h"
#include "scheme.h"
#include "dialog.h"
#include "flyingtext.h"
#include "secretlab.h"
#include "session.h"
#include "shapeset.h"
#include "smudtype.h"
#include "stimer.h"
#include "sun.h"
#include "super.h"
#include "suprtype.h"
#include "swrules.h"
#include "csf.h"
#include "swizzle.h"
#include "tactical.h"
#include "tag.h"
#include "tagtype.h"
#include "techtype.h"
#include "tiberium.h"
#include "tracker.h"
#include "unit.h"
#include "unittype.h"
#include "vox.h"
#include "warhead.h"
#include "warheadrules.h"
#include "weapon.h"

#include "color.hh"
#include "saleplace.h"
#include "simmath.h"
#include "tevent.h"
#include "watchview.h"

#include <algorithm>
#include <limits>
#include <map>
#include <numeric>
#include <tuple>
#include <vector>


char const * const BuildingClass::INI_NAME = "Structures";


DynamicVectorClass<BuildingClass *> UnitRepairFacilities;


enum SAMState {
	SAM_READY,					// Launcher can be facing any direction tracking targets.
	SAM_FIRING					// Stationary while missile is being fired.
};


/***********************************************************************************************
 * BuildingClass::BuildingClass -- Constructor for buildings.                                  *
 *                                                                                             *
 *    This routine inserts a building into the object tracking system.                         *
 *    It is placed into a limbo state unless a location is provided for                        *
 *    it to unlimbo at.                                                                        *
 *                                                                                             *
 * INPUT:   type  -- The structure type to make this object.                                   *
 *                                                                                             *
 *          house -- The owner of this building.                                               *
 *                                                                                             *
 *          pos   -- The position to unlimbo the building. If -1 is                            *
 *                   specified, then the building remains in a limbo                           *
 *                   state.                                                                    *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   04/21/1994 JLB : Created.                                                                 *
 *   08/07/1995 JLB : Fixed act like value to match expected value.                            *
 *=============================================================================================*/
BuildingClass::BuildingClass(BuildingTypeClass const * type, HouseClass * house) :
	BASECLASS(house),
	Class((BuildingTypeClass* )type),
	Factory(0),
	IsToRebuild(false),
	IsToRepair(false),
	IsAllowedToSell(true),
	IsReadyToCommence(false),
	IsRepairing(false),
	IsWrenchVisible(false),
	RadarRevealedTo(),
	IsGoingToBlow(false),
	IsC4Applied(false),
	IsSurvivorless(false),
	IsCharging(false),
	PrismStage(PRISM_IDLE),
	PrismDelay(0),
	PrismTargetCoord(),
	SupportingPrisms(0),
	PrismDamageAdd(0),
	PrismModifierSum(0.0),
	PrismBeamBoost(0),
	BunkerState(BUNKER_IDLE),
	IsOverpowered(false),
	PoweredUnitHouse(NULL),
	WasOnline(false),
	IsCharged(false),
	IsCaptured(false),
	HasOpened(false),
	CountDown(0),
	BState(BSTATE_NONE),
	QueueBState(BSTATE_NONE),
	WhoLastHurtMe(HOUSE_FIRST),
	WhomToRepay(NULL),
	AnimToTrack(NULL),
	LastStrength(0),
	PlacementDelay(0),
	UndeployWaitStart(0),
	IsOn(true),
	IsNominal(false),
	LastSuperWeaponIndex(-1),
	TurretIndex(-1),
	BuildingLight(NULL),
	GateTimer(0),
	LightSource(NULL),
	LaserFenceFrame(0),
	FirestormWallFrame(0),
	LastRenderRect(RECT_NONE),
	LastRenderCoord(COORD_NONE),
	LastRenderOffset(Point2D(0,0)),
	UnusedBuildingBool1(false),
	IsDamagedAnims(false),
	IsFogged(false),
	HasBuildupData(false),
	IsPoweredOn(true),
	CloakGeneratorState(CLOAK_SETTLED),
	CurrentCloakRadius(0),
	IsGeneratingGap(false),
	GapRadius(0),
	IsGapSuperCharged(false),
	HasExtraPowerDrain(false),
	DamageFireAnims{},
	PsiWarnAnim(NULL),
	PadPassFrame(0),
	IsRequiresDamageFires(false),
	GapShroudedHouses(),
	IsSensing(false),
	IsDetectingDisguise(false),
	TranslucencyLevel(0),
	Brightness(NORMAL_LIGHT),
	UpgradeLevel(0),
	GateFrame(-1),
	ProduceCashTimer(0),
	ProduceCashRemaining(0),
	IsProduceCashStartupPaid(false),
	ProduceCashShownPending(0),
	ProduceCashShownFrame(-1000000),
	IncomePending(0),
	IsShieldTinted(false),
	IsCurtainDrawn(false),
	HasEngineer(false),
	InitialOwnerID(house != NULL ? (signed char)house->HeapID : (signed char)-1),
	SecretProduct(NULL)
{
	Create_ID();

	for (int i = 0; i < BUILDING_UPGRADE_MAX; i++) {
		Upgrades[i] = NULL;
	}

	if (Class != NULL) {
		BarrelPitch.Set_Desired(Class->StartPitch);
	}
	BuildingStage.Set_Stage(0);

	Buildings.Add(this);

	Init();

	memset(Anims, 0, sizeof(Anims));
	memset(AnimStates, 0, sizeof(AnimStates));
	FiringOccupantIndex = 0;

	FactoryPtrTracker.Add(this);
	Track_Anim_Holder(this);
	TargetTracker.Add_Index(Fetch_ID(), this);

	// A house that has spied on a war factory also gets its trainable deployable structures as veterans, except naval ones.
	if (House != NULL && House->IsWarFactoryInfiltrated && Class != NULL && Class->IsTrainable && !Class->IsNaval && Class->UndeploysInto != NULL) {
		Veterancy.Set_Veteran(true);
	}
	if (House != NULL && House->IsBuildingSpied && Class != NULL && Class->IsTrainable) {
		Veterancy.Set_Veteran(true);
	}
	if (House != NULL && House->Class != NULL && Class != NULL && House->Class->Is_Veteran_Structure(*Class)) {
		Veterancy.Set_Veteran(true);
	}

	// An Academy structure of the house raises the veterancy of its new trainable objects (Ares).
	if (House != NULL) {
		House->Apply_Academy(this);
	}

	if (Class != NULL) {
		if (Class->IsCanUnitRepair) {
			UnitRepairFacilities.Add(this);
		}
		IsCloakable = Class->IsCloakable;
		Set_Link_Count(std::max(Class->NumberOfDocks, 1));
		Shield.Init(Class);
	}

	Create_Initial_Payload();
}


/***********************************************************************************************
 * BuildingClass::~BuildingClass -- Destructor for building type objects.                      *
 *                                                                                             *
 *    This destructor for building objects will put the building in limbo if possible.         *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   01/18/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
BuildingClass::~BuildingClass(void)
{
	if (LightSource != NULL) {
		LightSource->Disable();
		delete LightSource;
		LightSource = NULL;
	}

	Detach_This_From_All(this, true);
	Limbo();
	Buildings.Delete(this);
	End_Anim(BANIM_ALL);
	if (Class != NULL) {
		Class->Free_Buildup_Data();
	}

	if (GameActive && Class != NULL) {
		Collapse_Cloak_Field();
	}

	if (House != NULL) {
		House->Update_Present_Super_Weapons();
	}

	if (GameActive) {
		if (House != NULL && Strength != LastStrength) {
			House->RecalcPower = true;
		}
		if (GameActive && Class) {
			if (House) {
				House->Tracking_Remove(this);
			}
			Limbo();
		}
	}

	delete Factory;
	Factory = NULL;

	Untrack_Anim_Holder(this);
	FactoryPtrTracker.Delete(this);
	TargetTracker.Remove_Index(Fetch_ID());

	if (Class != NULL && Class->IsCanUnitRepair) {
		UnitRepairFacilities.Delete(this);
	}

	Class = NULL;
	IsActive = false;
}


/***********************************************************************************************
 * BuildingClass::Receive_Message -- Handle an incoming message to the building.               *
 *                                                                                             *
 *    This routine handles an incoming message to the building. Messages regulate the          *
 *    various cooperative ventures between buildings and units. This might include such        *
 *    actions as coordinating the construction yard animation with the actual building's       *
 *    construction animation.                                                                  *
 *                                                                                             *
 * INPUT:   from     -- The originator of the message received.                                *
 *                                                                                             *
 *          message  -- The radio message received.                                            *
 *                                                                                             *
 *          param    -- Reference to an optional parameter that might be used to return        *
 *                      extra information to the message originator.                           *
 *                                                                                             *
 * OUTPUT:  Returns with the response to the message (typically, this is just RADIO_OK).       *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/09/1994 JLB : Created.                                                                 *
 *   06/26/1995 JLB : Forces refinery load anim to start immediately.                          *
 *   08/13/1995 JLB : Uses ScenarioInit for special loose "CAN_LOAD" check.                    *
 *=============================================================================================*/
RadioMessageType BuildingClass::Receive_Message(RadioClass * from, RadioMessageType message, intptr_t & param)
{
	switch (message) {

		// A grinder takes in its owner's objects without holding contact with any one of them.
		case RADIO_HELLO:
			if (Class->Is_Walk_In_Facility()) {
				return(RADIO_NEGATIVE);
			}
			break;

		/*
		**	This message is received as a request to attach/load/dock with this building.
		**	Verify that this is allowed and return the appropriate response.
		*/
		case RADIO_CAN_LOAD:
			BASECLASS::Receive_Message(from, message, param);
			if (!House->Is_Ally(from)) return(RADIO_STATIC);
			if (Mission == MISSION_CONSTRUCTION || Mission == MISSION_DECONSTRUCTION || BState == BSTATE_CONSTRUCTION || (!ScenarioInit && !Has_Free_Link(from) && !Class->Is_Absorber())) return(RADIO_NEGATIVE);

			// A sender is refused when only one of the two is naval, unless its movement zone is Amphibious. A BalloonHover
			// sender is refused by every building (BuildingClass::ReceiveCommand, 0x43C397).
			if (TechnoClass const * sender = dynamic_cast<TechnoClass const *>(from)) {
				if (sender->TClass->MZone != MZONE_AMPHIBIOUS && Class->IsNaval != sender->TClass->IsNaval) return(RADIO_NEGATIVE);
				if (sender->TClass->IsBalloonHover) return(RADIO_NEGATIVE);
			}
			if (!IsOn) return(RADIO_NEGATIVE);
			// An absorber answers even while another object is in contact with it, and refuses the kind it does not absorb
			// and a mind controller. With no room it goes on to the answers below (BuildingClass::ReceiveCommand, 0x43C2D0).
			if (Class->Is_Absorber()) {
				if ((from->RTTI == RTTI_UNIT && !Class->Absorbs_Units()) || (from->RTTI == RTTI_INFANTRY && !Class->Absorbs_Infantry())) {
					return(RADIO_NEGATIVE);
				}
				TechnoClass const * sender = dynamic_cast<TechnoClass const *>(from);
				if (sender != NULL && sender->CaptureManager && sender->CaptureManager->Controlled_Count() > 0) {
					return(RADIO_NEGATIVE);
				}
				if (Has_Absorb_Room(dynamic_cast<FootClass const *>(from))) {
					return(RADIO_ROGER);
				}
			}
			if (Class->IsGrinding) {
				FootClass const * victim = dynamic_cast<FootClass const *>(from);
				return(victim == NULL || Grinder_Takes(*this, *victim) ? RADIO_ROGER : RADIO_NEGATIVE);
			}
			// A Tank Bunker takes a vehicle that can be bunkered and is not already on it.
			if (Class->IsBunker) {
				if (!Is_Bunkerable(dynamic_cast<FootClass const *>(from)) || Transmit_Message(RADIO_ON_DEPOT, from) == RADIO_ROGER) {
					return(RADIO_NEGATIVE);
				}
				return(RADIO_ROGER);
			}
			if (Class->IsCanUnitRepair) {
				if (from->RTTI == RTTI_UNIT || (from->RTTI == RTTI_AIRCRAFT)) {
					if (Transmit_Message(RADIO_ON_DEPOT, from) != RADIO_ROGER) {
						return(RADIO_ROGER);
					}
				}
				return(RADIO_NEGATIVE);
			}
			if ((Class->IsArmory || Class->IsHospital) && from->RTTI == RTTI_INFANTRY) {
				// gamemd refuses an infantry that holds a mind-controlled unit or is mind controlled (QueryCanEnter, 0x43C2D0).
				TechnoClass const * infantry = (TechnoClass const *)from;
				bool const controlling = infantry->CaptureManager && infantry->CaptureManager->Controlled_Count() > 0;
				bool const controlled = infantry->Is_Mind_Controlled();
				if (!controlling && !controlled && Ammo != 0) {
					return(RADIO_ROGER);
				}
				return(RADIO_NEGATIVE);
			}
			if (Class->IsHelipad) {
				if (from->What_Am_I() == RTTI_AIRCRAFT) {
					return(RADIO_ROGER);
				}
				return(RADIO_NEGATIVE);
			}
			if (Class->IsDockUnload && from->RTTI == RTTI_UNIT && ((UnitClass *)from)->Class->IsToHarvest &&
				((UnitClass *)from)->House->Is_Ally(House) && (ScenarioInit || !Cargo.Is_Something_Attached())) {
				return(RADIO_ROGER);
			}
			if (Class->IsWeeder && from->RTTI == RTTI_UNIT && ((UnitClass *)from)->Class->IsToVeinHarvest &&
				((UnitClass *)from)->House->Is_Ally(House) && (ScenarioInit || !Cargo.Is_Something_Attached())) {
				return(RADIO_ROGER);
			}
			return(RADIO_STATIC);

		/*
		**	This message is received when the object has attached itself to this
		**	building.
		*/
		case RADIO_IM_IN:
			if (Mission == MISSION_DECONSTRUCTION) {
				return(RADIO_NEGATIVE);
			}
			if (Class->IsGrinding && (from->RTTI == RTTI_INFANTRY || from->RTTI == RTTI_UNIT)) {
				Grind((FootClass *)from);
				return(RADIO_ROGER);
			}
			// A vehicle in contact that has stopped on a bunker starts its entry (BuildingClass::ReceiveCommand, 0x43C2D0).
			if (Class->IsBunker) {
				if (!Contains_Link(from)) {
					return(RADIO_NEGATIVE);
				}
				BunkerState = BUNKER_IDLE;
				IsReadyToCommence = true;
				Assign_Mission(MISSION_REPAIR);
				return(RADIO_ROGER);
			}
			if (Class->IsCanUnitRepair || Class->IsCanUnitReload || Class->IsHospital || Class->IsArmory) {
				IsReadyToCommence = true;
				Assign_Mission(MISSION_REPAIR);
				from->Assign_Mission(MISSION_SLEEP);
				return(RADIO_ROGER);
			}
			if (Class->IsDockUnload || Class->IsWeeder) {
				from->Assign_Mission(MISSION_UNLOAD);
				return(RADIO_ROGER);
			}
			break;

		/*
		**	Docking maneuver maintenance message. See if new order should be given to the
		**	unit trying to dock.
		*/
		case RADIO_DOCKING:
			return(Receive_Docking(from, param));

		/*
		**	If a transport or harvester is requesting permission to head toward, dock
		**	and load/unload, check to make sure that this is allowed given the current
		**	state of the building.
		*/
		case RADIO_ARE_REFINERY:
			if (Cargo.Is_Something_Attached() || In_Radio_Contact() || IsInLimbo || House != from->Owner_HouseClass() || (!Class->IsRefinery && !Class->IsCanUnitRepair && !Class->IsWeeder)) {
				return(RADIO_NEGATIVE);
			}
			return(RADIO_ROGER);

		/*
		**	Someone is telling us that it is starting construction. This should only
		**	occur if this is a construction yard and a building was just placed on
		**	the map.
		*/
		case RADIO_BUILDING:
			Assign_Mission(MISSION_REPAIR);
			BASECLASS::Receive_Message(from, message, param);
			return(RADIO_ROGER);

		/*
		**	Someone is telling us that they have finished construction. This should
		**	only occur if this is a construction yard and the building that was being
		**	constructed has finished. In this case, stop the construction yard
		**	animation.
		*/
		case RADIO_COMPLETE:
			if (Mission != MISSION_DECONSTRUCTION) {
				Assign_Mission(MISSION_GUARD);
				if (Class->IsConstructionYard) {
					End_Anim(BANIM_PRE_PRODUCTION);
					End_Anim(BANIM_IDLE);
					Begin_Anim(BANIM_PRODUCTION, Is_Damaged_Art());
				}
			}
			BASECLASS::Receive_Message(from, message, param);
			return(RADIO_ROGER);

		/*
		**	This message may occur unexpectedly if the unit in contact with this
		**	building is suddenly destroyed. Handle any cleanup necessary. For example,
		**	a construction yard should stop its construction animation in this case.
		*/
		case RADIO_OVER_OUT:
			Begin_Mode(BSTATE_IDLE);
			BASECLASS::Receive_Message(from, message, param);
			return(RADIO_ROGER);

		/*
		**	This message is received when an object has completely left
		**	building. Sometimes special cleanup action is required when
		**	this event occurs.
		*/
		case RADIO_UNLOADED:
			if (Class->IsCanUnitRepair) {
				if (Distance_To(from) < 3 * CELL_LEPTON / 2) {
					return(RADIO_ROGER);
				}
			}
			BASECLASS::Receive_Message(from, message, param);
			if (Class->IsWeaponsFactory || Class->IsCanUnitRepair) return(RADIO_RUN_AWAY);
			return(RADIO_ROGER);

		case RADIO_REDRAW:
			if (Class->IsWeaponsFactory) {
				return(RADIO_ROGER);
			}
			break;

		default:
			break;
	}

	/*
	**	Pass along the message to the default message handler in the radio itself.
	*/
	return(BASECLASS::Receive_Message(from, message, param));
}


/// <summary>
/// Answers RADIO_DOCKING, which an object heading for one of this structure's docks sends as it approaches,
/// and gives the object its next order. Changes param as Receive_Message does.
/// </summary>
RadioMessageType BuildingClass::Receive_Docking(RadioClass * from, intptr_t & param)
{
	BASECLASS::Receive_Message(from, RADIO_DOCKING, param);

	if (!IsOn) {
		return(RADIO_NEGATIVE);
	}

	// A bunker holds its vehicle where it is.
	if (Class->IsBunker) {
		return(RADIO_ROGER);
	}

	if (Class->IsCanUnitRepair && Contains_Link(from)) {
		if (Transmit_Message(RADIO_NEED_REPAIR, from) == RADIO_NEGATIVE) {
			return(RADIO_NEGATIVE);
		}
	}

	/*
	**	If this building is already in radio contact, then it might
	**	be able to satisfy the request to load by bumping off any
	**	preoccupying task.
	*/
	if (Class->IsCanUnitReload) {
		FootClass * radio = (FootClass *)Contact_With_Whom();
		// A sender that holds a dock, or has one free, bumps no one.
		if (radio != NULL && radio != from && !Has_Free_Link(from)) {
			if (Transmit_Message(RADIO_ON_DEPOT) == RADIO_ROGER) {
				if (Transmit_Message(RADIO_ALL_DONE) == RADIO_ROGER) {
					radio->Assign_Destination(&Map[radio->Nearby_Location(this)]);
					radio->Assign_Mission(MISSION_MOVE);
					return(RADIO_ROGER);
				}
			}
			return(RADIO_NEGATIVE);
		}
	}

	if (Class->Is_Walk_In_Facility()) {
		return(RADIO_ROGER);
	}

	if (Class->IsHospital || Class->IsArmory) {
		if (Contains_Link(from)) {
			param = (intptr_t)&Map[Get_Coord()];
			Transmit_Message(RADIO_MOVE_HERE, param, from);
		} else if (!Has_Free_Link(from)) {
			// With every dock taken, the object on the first dock makes room, as RADIO_HELLO does.
			if (Transmit_Message(RADIO_NEED_REPAIR) != RADIO_NEGATIVE) {
				return(RADIO_ROGER);
			}
			Transmit_Message(RADIO_RUN_AWAY);
		}
		return(RADIO_ROGER);
	}

	/*
	**	Establish contact with the sender when it holds no slot here and one is free
	**	(BuildingClass::ReceiveCommand, DOCKING case).
	*/
	if (!Contains_Link(from) && Has_Free_Link(from)) {
		// An aircraft that refuses contact, such as one destroyed together with its airfield, is not called in: it would answer by asking to dock again, without end.
		if (Transmit_Message(RADIO_HELLO, from) != RADIO_ROGER && Class->IsHelipad && from->RTTI == RTTI_AIRCRAFT) {
			return(RADIO_NEGATIVE);
		}
	}

	bool needs_to_move = false;

	if (Contains_Link(from)) {
		if (Class->IsDockUnload || Class->IsWeeder) {
			CellClass * docking_cell = &Map[Docking_Coord_For(from)];
			AbstractClass * navcom = ((FootClass *)from)->NavCom;
			if (navcom != NULL && docking_cell != navcom) {
				needs_to_move = true;
			}
		}
	}

	// The sender's own dock is measured when it holds one, so a second dock's object is not judged by the first's.
	TechnoClass * measured = Contains_Link(from) ? (TechnoClass *)from : Contact_With_Whom();
	if (measured != NULL) {
		if (Class->IsCanUnitRepair) {
			if (Distance_To(measured) > CELL_LEPTON / 2) {
				needs_to_move = true;
			}
		}
	}

	if (Transmit_Message(RADIO_NEED_TO_MOVE, from) == RADIO_ROGER || needs_to_move) {
		param = (intptr_t)this;
		if (Class->IsDockUnload || Class->IsWeeder) {
			// The harvester stops at the first column its refinery lets it drive on, in the middle row. For the stock
			// 4x3 refineries that is cell 3,1 of the foundation, one cell short of the dock coordinate (cell 2,1), which is where
			// gamemd's harvesters were measured to start unloading.
			// The art's DockUnloadCell names the cell instead (Ares).
			param = (intptr_t)&Map[Get_Cell() + Dock_Unload_Cell()];

			/*
			**	Tell the harvester to move to the docking pad of the building.
			*/
			if (Transmit_Message(RADIO_MOVE_HERE, param, from) == RADIO_YEA_NOW_WHAT) {

				/*
				**	Since the harvester is already there, tell it to begin the backup
				**	procedure now. If it can't, then tell it to get outta here.
				*/
				Transmit_Message(RADIO_TETHER, from);
				if (Transmit_Message(RADIO_BACKUP_NOW, from) != RADIO_ROGER) {
					from->Scatter(COORD_NONE, true, true);
				}
			}
		} else if (Class->IsHelipad) {
			param = (intptr_t)this;
			if (Transmit_Message(RADIO_MOVE_HERE, param, from) == RADIO_YEA_NOW_WHAT) {
				Transmit_Message(RADIO_TETHER, from);
			}
		}
	}
	return(RADIO_ROGER);
}


#ifdef _DEBUG
/***********************************************************************************************
 * BuildingClass::Debug_Dump -- Displays building status to the monochrome screen.             *
 *                                                                                             *
 *    This utility function will output the current status of the building class to the        *
 *    monochrome screen. It is through this data that bugs may be fixed or detected.           *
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
void BuildingClass::Debug_Dump(MonoClass * mono) const
{
	mono->Set_Cursor(0, 0);
	mono->Fill_Attrib(66, 13, 12, 1, IsRepairing ? MonoClass::INVERSE : MonoClass::NORMAL);
	mono->Fill_Attrib(66, 14, 12, 1, IsToRebuild ? MonoClass::INVERSE : MonoClass::NORMAL);
	mono->Fill_Attrib(66, 15, 12, 1, IsAllowedToSell ? MonoClass::INVERSE : MonoClass::NORMAL);
	mono->Fill_Attrib(66, 16, 12, 1, IsCharging ? MonoClass::INVERSE : MonoClass::NORMAL);
	mono->Fill_Attrib(66, 17, 12, 1, IsCharged ? MonoClass::INVERSE : MonoClass::NORMAL);

	mono->Set_Cursor(1, 11);
	if (Factory != NULL) {
		mono->Printf("%s %d%%", Factory->Get_Object()->Class_Of()->IniName.c_str(), (100*Factory->Completion())/FactoryClass::STEP_COUNT);
	}

	BASECLASS::Debug_Dump(mono);
}
#endif


/// <summary>
/// Renders the building if it needs to be displayed.
/// This routine will determine whether the building falls inside the region being
/// redrawn and, if so, hand it to the drawing code. It is the entry point the layer
/// render uses; the attached decorations can be requested on their own so that they may
/// be laid down in a later pass than the structure itself.
/// </summary>
/// <param name="rect">The region being redrawn. It is clipped to the tactical view
/// before use and the clipped result is handed back to the caller.</param>
/// <param name="forced">Is this redraw forced by outside circumstances?</param>
/// <param name="extras_only">Should only the attached extras be drawn?</param>
/// <returns>bool; Was anything drawn?</returns>
bool BuildingClass::Render(Rect & rect, bool forced, bool extras_only) const
{
	if (Debug_Map || !MainWindow || ((forced || IsToDisplay) && IsDown && !IsInLimbo)) {
		IsToDisplay = false;
		rect = Intersect(rect, TacticalRect);

		if (rect.Is_Overlapping(((BuildingClass *)this)->Get_Render_Rect() + TacticalRect.TopLeft)) {
			Point2D point;
			TacticalMap->Coord_To_Pixel(Render_Coord(), point);
			if (rect.X > TacticalRect.X) {
				point.X += TacticalRect.X - rect.X;
			}

			if (rect.Y > TacticalRect.Y) {
				point.Y += TacticalRect.Y - rect.Y;
			}

			if (extras_only) {
				if (!IsFogged) {
					((BuildingClass *)this)->Draw_Extras(point, rect);
				}
			} else {
				Draw_It(point, rect);
			}
			return(true);
		}
	}
	return(false);
}


/// <summary>
/// Draws the building without laying down a depth of its own.
/// This is the low level graphic routine used when the structure must be placed over
/// what has already been rendered. The shape is drawn in two bands -- the upper part
/// standing upright and the remainder lying flat on the ground -- so that it sorts
/// against the terrain the way the normal render does. A building in the middle of
/// opening up will not be drawn at all.
/// </summary>
/// <param name="xdrawpoint">The pixel location to draw the building at.</param>
/// <param name="xcliprect">The clipping rectangle to draw within.</param>
void BuildingClass::Editor_Draw_It(Point2D const & xdrawpoint, Rect const & xcliprect) const
{
	Cell cell = PositionCell;

	/*
	**	The shape file to use for rendering depends on whether the building
	**	is undergoing construction or not.
	*/
	ShapeSet const * shapefile = (ShapeSet const *)Get_Image_Data();
	if (shapefile == NULL) return;

	if (Class->IsInvisibleInGame) return;

	if (Mission != MISSION_OPEN || Door.Is_Door_Closed()) {

		if (Mission == MISSION_UNLOAD) {
			if (Class->DeployingAnim != NULL) {
				shapefile = Class->DeployingAnim;
			}
		}

		Point2D drawpoint = xdrawpoint;
		int shapeheight = shapefile->Get_Height();
		int height = drawpoint.Y - shapeheight / 2;

		Rect cliprect = xcliprect;
		if (cliprect.Height > height) {
			cliprect.Height = height;
		}

		if (cliprect.Height > 0) {

			/*
			**	Actually draw the building shape.
			*/
			Techno_Draw_Object(shapefile, Shape_Number(), drawpoint, cliprect, DIR_N, 256, -2 - TacticalMap->Z_Lepton_To_Pixel(Height), ZGRAD_90DEG, false, Map[cell].Brightness);
		}

		cliprect = xcliprect;
		cliprect.Y += height;
		cliprect.Height = shapeheight;
		Point2D xy = drawpoint;
		xy.Y -= height;
		if (cliprect.Y + cliprect.Height > xcliprect.Y + xcliprect.Height) {
			cliprect.Height = xcliprect.Y + xcliprect.Height - cliprect.Y;
		}
		if (cliprect.Y < xcliprect.Y) {
			cliprect.Height += cliprect.Y - xcliprect.Y;
			xy.Y += cliprect.Y - xcliprect.Y;
			cliprect.Y = xcliprect.Y;
		}

		if (cliprect.Height > 0) {
			Techno_Draw_Object(shapefile, Shape_Number(), xy, cliprect, DIR_N, 256, -TacticalMap->Z_Lepton_To_Pixel(Height), ZGRAD_GROUND, false, Map[cell].Brightness);
		}

	}
}

/***********************************************************************************************
 * BuildingClass::Draw_It -- Displays the building at the location specified.                  *
 *                                                                                             *
 *    This is the low level graphic routine that displays the building at the location         *
 *    specified.                                                                               *
 *                                                                                             *
 * INPUT:   x,y   -- The coordinate to draw the building at.                                   *
 *                                                                                             *
 *          window   -- The clipping window to use.                                            *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/20/1994 JLB : Created.                                                                 *
 *   06/27/1994 JLB : Takes a clipping window parameter.                                       *
 *   07/06/1995 JLB : Handles damaged silos correctly.                                         *
 *=============================================================================================*/
void BuildingClass::Draw_It(Point2D const & xdrawpoint, Rect const & xcliprect) const
{
	Cell cell = PositionCell;

	/*
	**	The shape file to use for rendering depends on whether the building
	**	is undergoing construction or not.
	*/
	ShapeSet const * shapefile = (ShapeSet const *)Get_Image_Data();
	if (shapefile == NULL) return;

	if (Class->IsInvisibleInGame) return;

	int zadjust = Class->NormalZAdjust;

	if (Mission == MISSION_OPEN && !Door.Is_Ready_To_Open()) {

		int shapenum = int(Door.Percent_Complete() * Class->GateStages);
		if (Door.Is_Door_Closing()) {
			shapenum = Class->GateStages - shapenum;
		}
		if (Door.Is_Door_Closed()) {
			shapenum = 0;
		}
		if (Door.Is_Door_Open()) {
			shapenum = Class->GateStages - 1;
		}
		if (shapenum >= Class->GateStages) {
			shapenum = Class->GateStages - 1;
		}
		if (shapenum < 0) {
			shapenum = 0;
		}

		ShapeSet const * shapefile = (ShapeSet const *)Get_Image_Data();

		ZGradientType zgrad = ZGRAD_GROUND;
		if (shapenum < Class->GateStages / 2) {
			zgrad = ZGRAD_90DEG;
		}

		shapenum += (Is_Damaged_Art() ? (Class->GateStages + 1) : 0);
		Techno_Draw_Object(shapefile, shapenum, xdrawpoint, xcliprect, DIR_N, 256, zadjust - TacticalMap->Z_Lepton_To_Pixel(Height), zgrad, true, Map[cell].Brightness);

		return;
	}

	bool const through_roof = Is_Roof_Exit();
	shapefile = Body_Shape(zadjust);

	Point2D drawpoint = xdrawpoint;
	int height = drawpoint.Y + shapefile->Get_Height() / 2;

	Rect cliprect = xcliprect;
	if (cliprect.Height > height) {
		cliprect.Height = height;
	}

	if (cliprect.Height > 0) {

		/*
		**	Actually draw the building shape.
		*/
		if ((Class->IsLaserFence && (LaserFenceFrame == 12 || LaserFenceFrame == 8)) || Class->IsFirestormWall) {
			Techno_Draw_Object(shapefile, Shape_Number(), drawpoint, cliprect, DIR_N, 256, -1 - TacticalMap->Z_Lepton_To_Pixel(Height), ZGRAD_GROUND, true, Map[cell].Brightness + Class->ExtraLight);
		} else {
			Techno_Draw_Object(shapefile, Body_Frame(shapefile->Get_Count()), drawpoint, cliprect, DIR_N, 256, zadjust - TacticalMap->Z_Lepton_To_Pixel(Height), ZGRAD_90DEG, true, Map[cell].Brightness + Class->ExtraLight, Body_Depth_Shape(), 0, Body_Depth_Point());
		}
	}

	/*
	**	Draw the weapon factory custom overlay graphic.
	*/
	if (Class->BibShape && BState != BSTATE_CONSTRUCTION) {
		Techno_Draw_Object(Class->BibShape, Shape_Number(), xdrawpoint, xcliprect, DIR_N, 256, -1 - TacticalMap->Z_Lepton_To_Pixel(Height), ZGRAD_GROUND, true, Map[cell].Brightness + Class->ExtraLight);
	}

	if (Mission == MISSION_UNLOAD) {

		// A roof exit draws only UnderRoofDoorAnim, so a structure without one draws no door for that exit.
		ShapeSet const * underdoor = through_roof ? Class->UnderRoofDoorAnim : Class->UnderDoorAnim;
		if (underdoor != NULL) {
			Techno_Draw_Object(underdoor, Is_Damaged_Art() ? 1 : 0, xdrawpoint, xcliprect, DIR_N, 256, -TacticalMap->Z_Lepton_To_Pixel(Height), ZGRAD_GROUND, true, Map[cell].Brightness + Class->ExtraLight);
		}
	}
}


/// <summary>
/// Whether the building is letting out a jumpjet or balloon-hover unit, which leaves through the roof.
/// The unit is the first radio link, as in BuildingClass::DrawIt (0x43D290).
/// </summary>
bool BuildingClass::Is_Roof_Exit(void) const
{
	TechnoClass const * const unit = Mission == MISSION_UNLOAD ? Contact_With_Whom() : NULL;
	return(unit != NULL && unit->TClass->Leaves_By_Roof());
}


/// <summary>
/// Fetches the shape file the building's body is drawn from.
/// </summary>
/// <param name="zadjust">Set to the depth adjustment that goes with the shape.</param>
ShapeSet const * BuildingClass::Body_Shape(int & zadjust) const
{
	zadjust = Class->NormalZAdjust;
	if (Mission == MISSION_UNLOAD) {
		if (Is_Roof_Exit()) {
			// Without RoofDeployingAnim the structure keeps its own artwork; DeployingAnim is never used for a roof exit.
			if (Class->RoofDeployingAnim != NULL) {
				zadjust = -40;	// The roof shape is drawn 40 pixels higher (BuildingClass::DrawIt, 0x43D7D6).
				return(Class->RoofDeployingAnim);
			}
		} else if (Class->DeployingAnim != NULL) {
			zadjust = 0;
			return(Class->DeployingAnim);
		}
	}
	return((ShapeSet const *)Get_Image_Data());
}


/// <summary>
/// Fetches the depth shape the building's body is drawn with, or NULL for a foundation wider than Yuri's Revenge
/// uses it for (BuildingClass::DrawIt, 0x43D290).
/// </summary>
ShapeSet const * BuildingClass::Body_Depth_Shape(void) const
{
	return(Class->Width() > 7 ? NULL : (ShapeSet const *)BuildingTypeClass::BuildingZShape);
}


/// <summary>
/// Fetches the point of the depth shape that lies at the building's draw point.
/// </summary>
Point2D BuildingClass::Body_Depth_Point(void) const
{
	// The reference point is Yuri's Revenge's (BuildingClass::DrawIt, 0x43D290).
	Point2D point(198, 446);

	// Buildup and builddown read the depth shape from the base point, without ZShapePointMove (0x43D6E5), unless
	// ZShapePointMove.OnBuildup (Phobos) says otherwise.
	if (Class->PhobosKeys.IsZShapeMovedOnBuildup || (Mission != MISSION_CONSTRUCTION && Mission != MISSION_DECONSTRUCTION)) {
		point += Class->ZShapePointMove;
	}
	Point2D const size_offset(Class->Width() * CELL_LEPTON - CELL_LEPTON, Class->Height() * CELL_LEPTON - CELL_LEPTON);
	return(point - TacticalMap->Coord_To_Pixel_Absolute(size_offset));
}


/// <summary>
/// Works out the depth offset an upright picture needs to stand in front of the building's body in every column it
/// covers. The body's depth and an upright picture's both change by one for every three rows, so the two differ by the
/// same amount all the way up a column, and one offset does for the whole picture.
/// </summary>
/// <param name="picture">The rectangle the picture covers, in absolute pixels.</param>
/// <param name="zadjust">The depth offset the picture is drawn with otherwise.</param>
/// <returns>The larger of the offsets the picture can keep: zadjust when it is in front already.</returns>
int BuildingClass::Depth_Before_Body(Rect const & picture, int zadjust) const
{
	int body_zadjust = 0;
	ShapeSet const * const shape = Body_Shape(body_zadjust);
	ShapeSet const * const depth_shape = Body_Depth_Shape();
	bool const is_wedge = shape != NULL && depth_shape != NULL && !Class->IsInvisibleInGame && !Class->IsLaserFence && !Class->IsFirestormWall && Mission != MISSION_OPEN;
	if (!is_wedge) {
		return(zadjust);
	}

	Point2D const draw_point = TacticalMap->Coord_To_Pixel_Absolute(Render_Coord());
	Rect body = shape->Get_Rect(Body_Frame(shape->Get_Count()));
	body += draw_point - Point2D(shape->Get_Width() / 2, shape->Get_Height() / 2);

	Point2D const depth_point = Body_Depth_Point();
	int const row = depth_point.Y;
	int const first = std::max({ 0, picture.X - draw_point.X + depth_point.X, body.X - draw_point.X + depth_point.X });
	int const last = std::min({ depth_shape->Get_Width(), picture.X + picture.Width - draw_point.X + depth_point.X, body.X + body.Width - draw_point.X + depth_point.X });
	if (first >= last || row < 0 || row >= depth_shape->Get_Height()) {
		return(zadjust);
	}
	signed char const * const depths = (signed char const *)depth_shape->Get_Data(0) + row * depth_shape->Get_Width();
	int const nearest = *std::max_element(depths + first, depths + last);

	// The depth shape is dithered over three rows and the depth steps are rounded, so the picture is put a little clear of the body.
	int const clearance = 5;
	int const picture_bottom = picture.Y + picture.Height - 1;
	int const body_bottom = body.Y + body.Height - 1;
	int const body_depth = body_zadjust - TacticalMap->Z_Lepton_To_Pixel(Height) - 2 - nearest;
	return(std::min(zadjust, picture_bottom - body_bottom + body_depth + (picture_bottom - draw_point.Y) / 3 - clearance));
}


/// <summary>
/// Draws the extra imagery that belongs on top of this building.
/// This is the second pass of the render, used for everything that must appear over the
/// structure itself -- the vehicle passing out through the factory door, the door
/// animation, and the voxel turret and barrel. It is skipped for a fogged building.
/// </summary>
/// <param name="xy">Pixel position to draw the building at.</param>
/// <param name="rect">Clipping rectangle to draw within.</param>
void BuildingClass::Draw_Extras(Point2D & xy, Rect & rect)
{
	Cell cell = PositionCell;

	/*
	 * If a vehicle is currently exiting through the factory door, draw it through
	 * the door opening.
	 */
	if (Mission == MISSION_UNLOAD
		&& (Door.Is_Door_Opening() || Door.Is_Door_Open() || Door.Is_Door_Closed() || Door.Is_Door_Closing())
		&& IsTethered) {

		if (In_Radio_Contact() && !Contact_With_Whom()->IsInLimbo && Contact_With_Whom()->RTTI != RTTI_BUILDING) {
			TechnoClass * techno = Contact_With_Whom();

			Coord coord = techno->Destination_Coord();
			coord.Z = techno->PositionCoord.Z;

			if (!MainWindow || Debug_Map || !Scen->Special.IsFogOfWar || (!Map.Is_Fogged(techno->PositionCoord) && !Map.Is_Fogged(coord))) {
				Point2D point;
				TacticalMap->Coord_To_Pixel(techno->Render_Coord(), point);
				techno->Draw_It(point, rect);
			}
		}
	}

	/*
	 * Draw the factory door animation.
	 */
	if (Mission == MISSION_UNLOAD && Class->DoorAnim != NULL) {

		if (Door.Is_Door_Closed() || Door.Is_Door_Opening() || Door.Is_Door_Closing() || Door.Is_Door_Open()) {

			int shapenum = (int)(Door.Percent_Complete() * Class->DoorStages);
			if (Door.Is_Door_Closing()) {
				shapenum = Class->DoorStages - shapenum;
			}
			if (Door.Is_Door_Closed()) {
				shapenum = 0;
			}
			if (shapenum >= Class->DoorStages) {
				shapenum = Class->DoorStages - 1;
			}
			if (shapenum < 0) {
				shapenum = 0;
			}

			if (Is_Damaged_Art() && Class->IsDamagedDoor) {
				shapenum += Class->DoorStages;
			}

			int zadjust = -5 - Tactical::Z_Lepton_To_Pixel(Height);
			Techno_Draw_Object(Class->DoorAnim, shapenum, xy, rect, DIR_N, 256, zadjust, ZGRAD_GROUND, false, Map[cell].Brightness);

			if (Door.Is_Door_Closing() && shapenum == 0) {
				IsToDisplay = true;
			}
		}
	}

	bool const constructing = (CurrentMission == MISSION_CONSTRUCTION || MissionQueue == MISSION_CONSTRUCTION)
		&& Fetch_Stage() < Class->Anims[BSTATE_CONSTRUCTION].Count + Class->Anims[BSTATE_CONSTRUCTION].Start - 1;
	bool const hidden_by_deconstruction = CurrentMission == MISSION_DECONSTRUCTION && Fetch_Stage() > 0;

	if (Class->IsTurretAnimAVoxel) {
		if ((!hidden_by_deconstruction && !constructing) || Class->IsArtillary) {
			Draw_Voxel_Turret_And_Barrel(xy, rect, cell);
		}
	} else if (Class->IsBarrelAnimAVoxel) {
		if (!hidden_by_deconstruction && !constructing) {
			Draw_Voxel_Barrel_With_Anim(xy, rect, cell);
		}
	}
}


/// <summary>
/// Draws a voxel turret and its barrel, or a barrel alone when the building has no voxel turret.
/// A barrel under a turret is drawn before the turret while the turret faces north or west.
/// </summary>
void BuildingClass::Draw_Voxel_Turret_And_Barrel(Point2D const & xy, Rect & rect, Cell cell)
{
	Matrix3D matrix;
	matrix.Make_Identity();

	/*
	 * Turret and barrel images are cached as gamemd does (TechnoClass::Draw_Voxel, 0x706640), keyed by
	 * the turret facing, the turret frame or barrel pitch and, for a barrel alone, its frame. The
	 * recoil offsets are floats, so a part is cached only while its recoil is at rest.
	 */
	bool const at_rest = UseVoxelCache && TurretRecoil.TravelSoFar == 0.0f && BarrelRecoil.TravelSoFar == 0.0f;
	int const facing_key = int(PrimaryFacing.Current().As_Dir32());
	int const pitch_key = int(BarrelPitch.Current().As_Dir32());

	if (Class->AuxVoxel.VoxLib != NULL) {

		// The turret steps through its frames as it animates, and a barrel under a voxel turret stays on frame 0 (BuildingClass::Draw, 0x43DA80).
		int const turret_frame = Class->AuxVoxel.MotLib != NULL && Class->AuxVoxel.MotLib->Get_Frame_Count() > 0 ? TurretAnimFrame % Class->AuxVoxel.MotLib->Get_Frame_Count() : 0;

		matrix.Rotate_Z(PrimaryFacing.Current().As_Radian32());
		matrix.Translate_X(Class->TurretOffset / 8);

		// The barrel is taken from the turret before the turret's recoil, as BuildingClass::Draw does (0x43DA80, 0x43E0E8-0x43E17E).
		Matrix3D barrel_matrix = matrix;

		// The turret body slides back along its facing by its recoil travel (BuildingClass::Draw, 0x43DA80).
		matrix.Translate_X(-TurretRecoil.TravelSoFar);

		// The barrel pitches about the turret's translated origin, and its recoil slides it before the pitch (0x43E1B3-0x43E1F4).
		Vector3 vec2 = Vector3(barrel_matrix.Get_X_Translation(), barrel_matrix.Get_Y_Translation(), barrel_matrix.Get_Z_Translation());
		barrel_matrix.Translate(-vec2);

		barrel_matrix.Translate_X(-BarrelRecoil.TravelSoFar);

		barrel_matrix.Rotate_Y(-(BarrelPitch.Current().As_Radian32()));

		barrel_matrix.Translate(vec2);

		Point2D drawpoint = xy + Class->AnimData[BANIM_TURRET].Location;

		int const turret_key = at_rest && turret_frame < 64 ? (1 << 16) | (turret_frame << 5) | facing_key : -1;
		int const barrel_key = at_rest ? (2 << 16) | (pitch_key << 5) | facing_key : -1;

		auto draw_barrel = [&]() {
			if (Class->AuxVoxel2.VoxLib != NULL && Class->AuxVoxel2.MotLib != NULL) {
				Draw_Voxel(Class->AuxVoxel2, 0, barrel_key, &Class->AuxVoxel2Index, rect, drawpoint, Get_Isometric_View_Matrix() * barrel_matrix, Map[cell].Brightness, SHAPE_NORMAL);
			}
		};

		bool const barrel_behind_turret = PrimaryFacing.Current().As_Dir4() <= 0 || PrimaryFacing.Current().As_Dir4() >= 3;
		if (barrel_behind_turret) {
			draw_barrel();
		}

		Draw_Voxel(Class->AuxVoxel, turret_frame, turret_key, &Class->AuxVoxelIndex, rect, drawpoint, Get_Isometric_View_Matrix() * matrix, Map[cell].Brightness, SHAPE_NORMAL);

		if (!barrel_behind_turret) {
			draw_barrel();
		}

	} else if (Class->AuxVoxel2.VoxLib != NULL && Class->AuxVoxel2.MotLib != NULL) {

		Vector3 vec2 = Vector3(matrix.Get_X_Translation(), matrix.Get_Y_Translation(), matrix.Get_Z_Translation());
		matrix.Translate(-vec2);

		matrix.Rotate_Z(PrimaryFacing.Current().As_Radian32());

		matrix.Rotate_Y(-(BarrelPitch.Current().As_Radian32()));
		matrix.Translate(vec2);

		// A barrel drawn alone steps through its frames with the turret animation (BuildingClass::Draw, 0x43DA80).
		int const barrel_frame = Class->AuxVoxel2.MotLib->Get_Frame_Count() > 0 ? TurretAnimFrame % Class->AuxVoxel2.MotLib->Get_Frame_Count() : 0;
		int const lone_key = at_rest && barrel_frame < 64 ? (3 << 16) | (barrel_frame << 10) | (pitch_key << 5) | facing_key : -1;
		Draw_Voxel(Class->AuxVoxel2, barrel_frame, lone_key, &Class->AuxVoxel2Index, rect, xy + Class->AnimData[BANIM_TURRET].Location, Get_Isometric_View_Matrix() * matrix, Map[cell].Brightness, SHAPE_NORMAL);
	}
}


/// <summary>
/// Draws a voxel barrel together with the turret animation, which goes in front of or behind the
/// barrel depending on the barrel's facing.
/// </summary>
void BuildingClass::Draw_Voxel_Barrel_With_Anim(Point2D const & xy, Rect & rect, Cell cell)
{
	static int _dir_adjust = 28;
	static bool _make_visible = true;

	Matrix3D matrix = Get_Barrel_Matrix();

	int dir = (_dir_adjust + PrimaryFacing.Current().As_Dir32()) % (FACING_COUNT * 4);
	bool in_front = (dir <= 16);
	AnimClass * anim = Anims[BANIM_TURRET];

	auto render_turret_anim = [&]() {
		if (anim != NULL) {
			if (_make_visible) {
				anim->Make_Visible();
			}
			anim->Render(TacticalRect, true, false);
			anim->Make_Invisible();
		}
	};

	if (in_front) {
		render_turret_anim();
	}

	Draw_Voxel(Class->AuxVoxel2, 0, -1, &Class->VoxelIndex, rect, xy + Class->AnimData[BANIM_TURRET].Location, Get_Isometric_View_Matrix() * matrix, Map[cell].Brightness, SHAPE_NORMAL);

	if (!in_front) {
		render_turret_anim();
	}
}


/// <summary>
/// Draws the repair wrench over a structure that is being repaired.
/// TechnoClass::DrawExtras (0x6F5190) draws it, with the decorations that follow the body,
/// at the structure's render coordinate, the north corner of its first cell, with no offset.
/// The wrench is hidden while that cell is under shroud and from the houses EnemyWrench=no hides it from. It blinks through its seven
/// frames over a quarter of the build's normalised 14 tick delay. gamemd loads POWEROFF.SHP
/// but never draws it, so a structure that is switched off shows nothing.
/// </summary>
/// <param name="cliprect">The clipping rectangle to draw within.</param>
void BuildingClass::Draw_Wrench_Icon(Rect const & cliprect) const
{
	if (!Is_Wrench_Shown_To(PlayerPtr) || Map.Is_Shrouded(PositionCoord)) {
		return;
	}

	Point2D point;
	TacticalMap->Coord_To_Pixel(Render_Coord(), point);
	int frame = Options.Normalize_Delay(14) / 4;
	if (frame < 2) frame = 2;
	Draw_Shape(*LogicalSurface, *MouseDrawer, (ShapeSet const *)BuildingTypeClass::WrenchShapes, 6 * (Frame % frame) / (frame - 1), point, cliprect, ShapeFlags_Type(SHAPE_CENTER|SHAPE_WIN_REL|SHAPE_ALPHA));
}


/// <summary>
/// Returns whether the house sees this structure's repair wrench, shroud aside. With [General] EnemyWrench=no only
/// the owner, its allies and observers see it.
/// </summary>
bool BuildingClass::Is_Wrench_Shown_To(HouseClass const * viewer) const
{
	if (!IsRepairing) {
		return(false);
	}
	return(Rule->IsEnemyWrench || viewer == NULL || viewer->IsObserver || viewer->Is_Ally(House));
}


/// <summary>
/// Draws the informational overlays that sit on top of the building.
/// This routine handles the selection text and, for a factory the player has managed to
/// infiltrate, the cameo of whatever is currently being produced there.
/// </summary>
/// <param name="point">The pixel location to center the overlays about.</param>
/// <param name="cliprect">The clipping rectangle to draw within.</param>
void BuildingClass::Draw_Overlays(Point2D const & point, Rect const & cliprect) const
{
	// A structure with SpyEffect.Custom=yes shows its owner's figures to a spy's house only when it has SpyEffect.RevealProduction (Ares).
	bool const spied_reveal = SpiedBy[PlayerPtr] && (!Class->IsSpyEffectCustom || Class->IsSpyRevealProduction);

	if (IsSelected && (House->Shares_View_With(View_House()) || spied_reveal)) {
		Draw_Text_Overlay(point + Point2D(-10, 10), point, cliprect);
	}

	// A RevealProduction structure that stores resources also shows its owner's money to the house that spied on it.
	if (IsSelected && spied_reveal && Class->IsSpyRevealProduction && Class->Capacity > 0 && !House->Shares_View_With(PlayerPtr)) {
		char money[32];
		snprintf(money, sizeof(money), "$%d", House->Available_Money());
		Plain_Text_Print(money, *LogicalSurface, cliprect, point + Point2D(0, 28), WHITE, TBLACK, TextPrintType(TPF_CENTER|TPF_FULLSHADOW|TPF_EFNT), 0, 1);
	}

	// Only a country that has spied on this factory sees its product, even a player given the
	// whole map (gamemd's DisplayProductionTo test, 0x43E7B0).
	if (spied_reveal && IsSelected) {

		/*
		**	Fetch the factory that is associate with this building. For computer controlled buildings, the
		**	factory pointer is integral to the building itself. For human controlled buildings, the factory
		**	pointer is part of the house structure and must be retrieved from there.
		*/
		FactoryClass * factory = NULL;
		if (House->Is_Human_Player()) {
			factory = House->Fetch_Factory(Class->ToBuild, BUILDCAT_DONTCARE, Class->IsNaval);
		} else {
			factory = Factory;
		}

		/*
		**	If there is a factory associated with this building, then fetch any attached
		**	object under production and display its cameo image over the top of this building.
		*/
		if (factory != NULL) {
			TechnoClass * obj = factory->Get_Object();
			if (obj != NULL) {
				Draw_Shape(*LogicalSurface, *Cameo_Palette_Drawer(obj->TClass->CameoPalette), (ShapeSet const *)obj->TClass->Get_Cameo_Data(), 0, point, cliprect, ShapeFlags_Type(SHAPE_CENTER|SHAPE_WIN_REL|SHAPE_ALPHA), NULL);
			}
		}
	}
}


/// <summary>
/// Fetches the depth adjustment to draw this building with.
/// This routine is used by the render code to nudge the structure forward or back within
/// the depth buffer, so that a voxel turret or barrel sorts correctly against the
/// building it is mounted on.
/// </summary>
/// <returns>Returns with the depth bias to apply, expressed in pixels.</returns>
int BuildingClass::Get_Z_Adjust(void) const
{
	int pixel = -Tactical::Z_Lepton_To_Pixel(Height);

	if (Class->IsTurretAnimAVoxel) {
		return(Class->AnimData[BANIM_TURRET].ZAdjust + pixel);
	}
	if (Class->IsBarrelAnimAVoxel) {
		return(Class->BarrelAnimZAdjust + pixel);
	}
	return(pixel);
}


/// <summary>
/// Determines the pitch the barrel must adopt to hit the target.
/// A laser weapon merely elevates to point straight at the aim point, while the EM pulse
/// cannon has to solve for a ballistic arc that will drop its shot on the target. Any
/// other building leaves the decision to the normal barrel handling.
/// </summary>
/// <returns>Returns with the pitch to elevate the barrel to.</returns>
// The gravity the shell of an EMPulseCannon falls under: its own Gravity (Phobos), or the [General] one. gamemd does not
// halve it for a Floater here.
static double Pulse_Gravity(WeaponTypeClass const * weapon)
{
	bool const has_own = weapon != NULL && weapon->Bullet != NULL && weapon->Bullet->Gravity;
	return(has_own ? weapon->Bullet->Pull() : Rule->Gravity);
}


DirType BuildingClass::Barrel_Pitch(AbstractClass * target) const
{
	DirType pitch;
	if (PrimaryWeapon->IsLaser) {
		TechnoTypeClass const * tclass = TClass;
		if (target != NULL) {
			Coord predicted = Predict_Target_Coord();
			const WeaponDataStruct *weap = Get_Class_Weapon_Data();
			int z = weap->FireFLH.Z;
			Coord rc = Render_Coord();

			Coord coord = Coord(rc.X, rc.Y, rc.Z + z);
			Coord pt = Coord(TacticalMap->Pixel_To_Lepton(Point2D(Class->AnimData[BANIM_TURRET].Location.X, Class->AnimData[BANIM_TURRET].Location.Y)), 0);
			coord += pt;
			Coord fire = predicted - coord;

			if (fire.Z == 0) {
				return(DIR_E);
			}

			double dr;
			int d;

			d = fire.X * fire.X + fire.Y * fire.Y;
			dr = Sim_Sqrt(d);
			d = fire.Gamemd_Length();
			dr = dr / d;
			if (dr > 1) {
				dr = 1;
			}

			DirType dir = (int)((Sim_Asin(dr) * 16384.0) * M_2_PI);
			if (fire.Z < 0) {
				dir = DirType(DIR_S) - dir;
			}

			return(dir);

		} else {
			return(BarrelPitch.Current());
		}

	} else if (Class->IsEMPulseCannon) {
		int z = Map.Get_Height_GL(target->Center_Coord());

		Point2D tcoord = target->Center_Coord();
		Coord fcoord = Turret_Coord(0);
		DirType dir = ::Direction(fcoord, tcoord);
		int max_speed = Calculate_Projectile_Speed(Distance(target), Pulse_Gravity(PrimaryWeapon));

		Coord ucoord = Turret_Coord();
		Coord disp = target->Center_Coord() - ucoord;
		int distance2 = disp.X * disp.X + disp.Y * disp.Y;

		DirType pitch;
		bool valid = Calculate_Projectile_Pitch(Should_Use_High_Arc(0), max_speed, Sim_Sqrt(distance2), disp.Z, Pulse_Gravity(PrimaryWeapon), pitch);
		if (!valid) {
			valid = Calculate_Projectile_Pitch(Should_Use_High_Arc(0), max_speed * 10 / 8, Sim_Sqrt(distance2), disp.Z, Pulse_Gravity(PrimaryWeapon), pitch);
		}
		return(pitch);
	} else {
		return(BASECLASS::Barrel_Pitch(target));
	}
}


/// <summary>
/// Determines the direction the turret must face to aim at the target.
/// The angle is measured from wherever the turret actually sits rather than from the
/// center of the building, so that structures with an offset turret still track their
/// target properly.
/// </summary>
/// <returns>Returns with the facing that points at the target.</returns>
DirType BuildingClass::Aim_Direction(AbstractClass * target) const
{
	Coord coord = COORD_NONE;

	if (Class->PrimaryFirePixelOffset != Point2D(0xFFFF, 0xFFFF)) {
		coord = Coord(TacticalMap->Pixel_To_Lepton(Class->PrimaryFirePixelOffset), 0);
	} else {
		Point2D pt(Class->AnimData[BANIM_TURRET].Location.X, Class->AnimData[BANIM_TURRET].Location.Y);
		if (pt != Point2D(0, 0)) {
			coord = Coord(TacticalMap->Pixel_To_Lepton(pt), 0);
		}
	}
	coord = coord + Center_Coord();
	return(::Direction(coord, target->Center_Coord()));
}


/// <summary>
/// Sets the turret animation to the frame that matches the building.
/// A charging weapon drives its turret from the charge sequence; anything else shows the
/// frame appropriate to where the turret is currently pointed.
/// </summary>
/// <param name="advance">Do the frames that TurretAnim.* (Phobos) gives each facing move on by one game frame?</param>
/// <returns>Returns with the animation stage selected, or zero if there was no turret to
/// update.</returns>
int BuildingClass::Set_Turret_Frame(bool advance)
{
	int stage = 0;
	int reset_step = false;

	if (Is_Turret_Equipped() || Class->IsHasChargeAnim) {
		if (Anims[BANIM_TURRET] != NULL) {
			if (Class->IsHasChargeAnim) {
				stage = BuildingStage.Fetch_Stage();
			} else {
				DirType dir = PrimaryFacing.Current();
				stage = BASECLASS::BodyShape[dir.As_Dir32()];
				if (!Class->PhobosKeys.TurretFrames.Is_Default()) {
					stage = PhobosState.TurretAnim.Frame(Class->PhobosKeys.TurretFrames, stage, !Is_Powered_On(), advance);
				}
				reset_step = true;
			}

			AnimClass * anim = Anims[BANIM_TURRET];
			if (anim != NULL) {
				anim->Set_Stage(stage);
				if (reset_step) {
					anim->Set_Step(0);
				}
			}
		}
	}
	return(stage);
}


/// <summary>
/// Sets which turret animation the building displays.
/// Buildings whose turret is drawn as an animation rather than a voxel carry a set of
/// lettered variants, one per facing group. This routine takes down the turret currently
/// showing and brings up the variant asked for.
/// </summary>
/// <param name="index">The turret variant to display, or -1 to leave the turret down.</param>
void BuildingClass::Set_Turret_Index(int index)
{
	char buffer[64];
	if (index != TurretIndex && !Class->IsTurretAnimAVoxel) {
		End_Anim(BANIM_TURRET);
		if (index != -1) {
			strcpy(buffer, Class->GraphicName);
			strcat(buffer, "_");
			int len = strlen(buffer);
			buffer[len] = index + 'B';
			buffer[len + 1] = '\0';
			if (!Class->IsTurretAnimExclusive || IsCharging || IsCharged) {
				Create_Anim(buffer, BANIM_TURRET, Is_Damaged_Art(), 0);
			}
			TurretIndex = index;
		}
	}
}


/***********************************************************************************************
 * BuildingClass::Shape_Number -- Fetch the shape number for this building.                    *
 *                                                                                             *
 *    This routine will examine the current state of the building and return with the shape    *
 *    number to use. The shape number is subordinate to the building graphic image data.       *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns with the shape number to use when rendering this building.                 *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/29/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
int BuildingClass::Shape_Number(void) const
{
	int shapenum = Fetch_Stage();

	if (Class->IsLaserFence) {
		return(LaserFenceFrame);
	}

	if (Class->IsFirestormWall) {
		return(FirestormWallFrame);
	}

	/*
	**	The shape file to use for rendering depends on whether the building
	**	is undergoing construction or not.
	*/
	if (BState == BSTATE_CONSTRUCTION) {

		if (Class->IsGate) {
			shapenum = (Class->Anims[BSTATE_CONSTRUCTION].Start+Class->Anims[BSTATE_CONSTRUCTION].Count-1)-shapenum;
		}

		/*
		**	If the building is deconstructing, then the display frame progresses
		**	from the end to the beginning. Reverse the shape number accordingly.
		*/
		if (Mission == MISSION_DECONSTRUCTION) {
			shapenum = (Class->Anims[BState].Start+Class->Anims[BState].Count-1)-shapenum;
		}

	} else if (Class->IsGate) {

		if (Is_Damaged_Art()) {
			return(Class->GateStages + 1);
		} else {
			return(0);
		}

	} else if (Class->IsCanBeOccupied) {

		/*
		**	A garrisonable structure ignores its animation stage. Occupants add 2 to the frame and
		**	damage adds 1; a civilian structure (TechLevel -1) shows frame 1 when both apply. Damage
		**	starts at ConditionRed, or at ConditionYellow when TechLevel is above 0 (BuildingClass::
		**	GetCurrentFrame, 0x43EF90).
		*/
		bool const damaged = HealthRatio <= Rule->ConditionRed || (Class->Level > 0 && Is_Damaged_Art());
		shapenum = (Occupants.Count() > 0 ? 2 : 0) + (damaged ? 1 : 0);
		if (Class->Level == -1 && shapenum == 3) {
			shapenum = 1;
		}

	} else {

		/*
		**	If below half strenth, then show the damage frames of the
		**	building.
		*/
		if (Is_Damaged_Art()) {
			if (BState == BSTATE_IDLE) {
				shapenum++;
			} else {
				int last1 = Class->Anims[BSTATE_IDLE].Start + Class->Anims[BSTATE_IDLE].Count;
				int last2 = Class->Anims[BSTATE_ACTIVE].Start + Class->Anims[BSTATE_ACTIVE].Count;
				int largest = std::max(last1, last2);
				last2 = Class->Anims[BSTATE_AUX1].Start + Class->Anims[BSTATE_AUX1].Count;
				largest = std::max(largest, last2);
				last2 = Class->Anims[BSTATE_AUX2].Start + Class->Anims[BSTATE_AUX2].Count;
				largest = std::max(largest, last2);
				shapenum += largest;
			}
		}
	}
	return(shapenum);
}


/// <summary>
/// Fetches the frame of the building's image that its body is drawn from.
/// A frame below half the image's frame count is drawn as Shape_Number gives it. A frame at or
/// past that half is a shadow frame. With Rule->IsBodyFrameFromIdle set, it is replaced by the
/// first frame of the idle sequence, plus one when health is at or below ConditionYellow; if that
/// frame is itself a shadow frame, the first shadow frame is drawn. Garrison, gate, laser fence,
/// firestorm wall and construction frames are always clamped to the first shadow frame.
/// </summary>
/// <param name="frames">The frame count of the building's image.</param>
/// <returns>Returns with the frame index of the image to draw.</returns>
int BuildingClass::Body_Frame(int frames) const
{
	int const shape = Shape_Number();
	int const body = frames / 2;
	if (shape < body) {
		return(shape);
	}

	if (!Rule->IsBodyFrameFromIdle || BState == BSTATE_CONSTRUCTION || Class->IsGate || Class->IsCanBeOccupied || Class->IsLaserFence || Class->IsFirestormWall) {
		return(body);
	}

	int const idle = Class->Anims[BSTATE_IDLE].Start + (Is_Damaged_Art() ? 1 : 0);
	return(idle < body ? idle : body);
}


/***********************************************************************************************
 * BuildingClass::Mark -- Building interface to map rendering system.                          *
 *                                                                                             *
 *    This routine is used to mark the map cells so that when it renders                       *
 *    the underlying icons will also be updated as necessary.                                  *
 *                                                                                             *
 * INPUT:   mark  -- Type of image change (MARK_UP, _DOWN, _CHANGE)                            *
 *             MARK_UP  -- Building is removed.                                                *
 *             MARK_CHANGE -- Building changes shape.                                          *
 *             MARK_DOWN -- Building is added.                                                 *
 *                                                                                             *
 * OUTPUT:  bool; Did the mark operation succeed? Failure could be the result of marking down  *
 *                when the building is already marked down, or visa versa.                     *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   03/31/1994 JLB : Created.                                                                 *
 *   04/15/1994 JLB : Converted to member function.                                            *
 *   04/16/1994 JLB : Added health bar tracking.                                               *
 *   12/23/1994 JLB : Calls low level check before proceeding.                                 *
 *   01/27/1995 JLB : Special road spacer template added.                                      *
 *=============================================================================================*/
bool BuildingClass::Mark(MarkType mark)
{
	int x;
	int y;

	if (BASECLASS::Mark(mark)) {
		Cell cell = PositionCell;

		switch (mark) {
			case MARK_UP:
				Map.Pick_Up(cell, this);
				break;

			case MARK_DOWN:
			case MARK_DOWN_FORCED:

				if (Class->ToTile != NULL) {
					if (Can_Enter_Cell(&Map[cell]) == MOVE_OK) {
						int w = Class->Width();
						int h = Class->Height();
						bool any_created = false;

						for (y = 0; y < h; y++) {
							for (x = 0; x < w; x++) {
								Cell newcell = cell + Cell(x, y);
								if (Map[newcell].Is_Clear_To_Build(Class->Speed, Class, House)) {
									if (Map[newcell].ITType != Class->ToTile->HeapID && Map[newcell].Land_Type() != LAND_ROAD) {
										CellClass *cptr = &Map[newcell];
										if (cptr->Smudge != SMUDGE_NONE) {
											SmudgeTypeClass *sptr = SmudgeTypes[cptr->Smudge];
											Cell position = cptr->CellID;
											int width = sptr->Width;
											int xx = cptr->SmudgeData % width;
											int yy = cptr->SmudgeData / width;
											position -= Cell(xx, yy);
											for (int smy = 0; smy < sptr->Height; smy++) {
												for (int smx = 0; smx < sptr->Width; smx++) {
													Map[position + Cell(smx, smy)].Smudge = SMUDGE_NONE;
													Map[position + Cell(smx, smy)].Register_As_Dirty();
												}
											}
										}
										IsometricTileClass *iptr = (IsometricTileClass *)Class->ToTile->Create_One_Of(House);
										iptr->Unlimbo(Coord(newcell));
										Map.Sight_From(newcell, 1, House);
										any_created = true;
									}
								}
							}
						}

						for (y = 0; y < h + 2; y++) {
							for (x = 0; x < w + 2; x++) {
								Cell snewcell = cell + Cell(x - 1, y - 1);
								Map[snewcell].Register_For_Redraw();
							}
						}

						if (any_created) {
							Transmit_Message(RADIO_OVER_OUT);
							Delete_Me();
						} else {
							BASECLASS::Mark(MARK_UP);
							return(false);
						}
					} else {
						BASECLASS::Mark(MARK_UP);
						return(false);
					}
				}
				/*
				**	Special wall logic is handled here. A building that is really a wall
				**	gets converted into an overlay wall type when it is placed down. The
				**	actual building object itself is destroyed.
				*/
				else if (Class->IsWall) {
					new OverlayClass(Class->ToOverlay, cell, House->Class->House);
					Transmit_Message(RADIO_OVER_OUT);
					Delete_Me();

				} else {
					if (mark != MARK_DOWN_FORCED) {
						if (Can_Enter_Cell(&Map[cell]) != MOVE_OK) {
							return(false);
						}
					}
					Map.Place_Down(cell, this);
					PositionCoord = Class->Coord_Fixup(cell);
					Set_Anim_Coords();
				}
				break;

			case MARK_CHANGE:
				Update_Anim_Appearance();
				break;

			default:
				break;
		}
		return(true);
	}
	return(false);
}


/***********************************************************************************************
 * BuildingClass::AI -- Handles non-graphic AI processing for buildings.                       *
 *                                                                                             *
 *    This function is to handle the AI logic for the building. The graphic logic (facing,     *
 *    firing, and animation) is handled elsewhere.                                             *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/31/1994 JLB : Created.                                                                 *
 *   12/26/1994 JLB : Handles production.                                                      *
 *   06/11/1995 JLB : Revamped.                                                                *
 *=============================================================================================*/
void BuildingClass::AI(void)
{
	Update_Temporal_Power();
	Update_Temporal_Anims();
	Show_Income();

	if ((Is_Iron_Curtained() && IsForceShielded) != IsShieldTinted) {
		IsShieldTinted = !IsShieldTinted;
		Update_Anim_Appearance();
	}

	// A structure under the Iron Curtain is marked every frame, so its body draws each frame with the brightness pulse, as gamemd's
	// NeedsRedraw does (BuildingClass::UpdateAnimations). The frame the curtain ends is marked too, so the body drops the last pulse.
	// A structure an airstrike attacks is marked every frame too, for its own pulse (BuildingClass::Update, 0x43FB20).
	if (Is_Iron_Curtained() || IsCurtainDrawn || Is_Airstrike_Tinted()) {
		Mark(MARK_CHANGE);
	}
	IsCurtainDrawn = Is_Iron_Curtained();

	// The animations a structure had when its sale began keep running out of sight (BuildingClass::DrawIt, 0x43D290).
	if (BState == BSTATE_CONSTRUCTION && Mission == MISSION_DECONSTRUCTION) {
		for (AnimClass * anim : Anims) {
			if (anim != NULL) {
				anim->Make_Invisible();
			}
		}
	}

	if (Temporal_AI()) {
		return;
	}

	if (Class->Unit.Plane.IsKillingSpawnsWithoutPower && SpawnManager && !Is_Powered_On()) {
		SpawnManager->Lose_Power();
	}

	if (PrismStage != PRISM_IDLE) {
		Prism_AI();
	}

	Plan.Process(*this);

	Update_Service_State();

	Update_Damage_Fires();

	if (Rule->RadiationKinds.Reaches_Buildings()) {
		RadSiteClass::Radiate_Building(this);
		if (!IsActive) {
			return;
		}
	}

	// Three charging soldiers overpower the structure; one is enough while its house has full power (BuildingClass::Update, 0x43FB20).
	if (Class->IsOverpowerable) {
		// Overpower.KeepOnline and Overpower.ChargeWeapon (Phobos) set both numbers.
		int const keep = Class->PhobosKeys.OverpowerKeepOnline;
		int const charge = Class->PhobosKeys.OverpowerChargeWeapon;
		int const level = Overpower_Level();
		IsOverpowered = charge >= 0 && (level >= keep + charge || (level >= charge && House->Power_Fraction() >= 1.0 && IsPoweredOn));
	}
	if (SuperWeaponTypeClass::BatteryTypesExist) {
		// A Battery superweapon can overpower the types it lists, with or without Overpowerable.
		IsOverpowered = IsOverpowered || House->Battery_Affects(Class, true);
	}

	if (Class->IsSAM && TarCom != NULL && !TarCom->In_Air()) {
		Assign_Target(NULL);
	}

	/*
	**	Process building animation state changes. Transition to a following state
	**	if there is one specified and the current animation sequence has expired.
	**	This process must occur before mission AI since the mission AI relies on
	**	the bstate change to occur immediately before the MissionClass::AI.
	*/
	Animation_AI();

	Update_Gap_State();

	/*
	**	If now is a good time to act on a new mission, then do so. This process occurs
	**	here because some outside event may have requested a mission change for the building.
	**	Such outside requests (player input) must be initiated BEFORE the normal AI process.
	*/
	if (Ready_To_Commence() && BState != BSTATE_CONSTRUCTION) {

		/*
		**	Clear the commencement flag ONLY if something actually occurred. By acting
		**	this way, a building can set the IsReadyToCommence flag before it goes
		**	to "sleep" knowing that it will wake up as soon as a new mission comes
		**	along.
		*/
		if (Commence()) {
			IsReadyToCommence = false;
		}
	}

	/*
	**	Proceed with normal logic processing. This is where the mission processing
	**	occurs. This call must be located after the animation sequence makes the
	**	transition to the next frame (see above) in order for the mission logic to
	**	act at the exact moment of graphic transition BEFORE it has a chance to
	**	be displayed.
	*/
	BASECLASS::AI();

	/*
	**	Bail if the object died in the AI routine.
	*/
	if (!IsActive) {
		return;
	}

	Garrison_AI();

	/*
	**	Building ammo is instantly reloaded.
	*/
	if (Class->Reloads_By_Timer()) {
		Reload_Ammunition();
	} else if (!Ammo && !Class->IsHospital && !Class->IsArmory) {
		Ammo = Class->MaxAmmo;
	}

	Update_Gattling_Spin();

	/*
	**	If now is a good time to act on a new mission, then do so. This occurs here because
	**	some AI event may have requested a mission change (usually from another mission
	**	state machine). This must occur here before it has a chance to render.
	*/
	if (Ready_To_Commence()) {

		/*
		**	Clear the commencement flag ONLY if something actually occurred. By acting
		**	this way, a building can set the IsReadyToCommence flag before it goes
		**	to "sleep" knowing that it will wake up as soon as a new mission comes
		**	along.
		*/
		if (Commence()) {
			IsReadyToCommence = false;
		}
	}

	/*
	**	If a change of animation was requested, then make the change
	**	now. The building animation system acts independently but subordinate
	**	to the mission state machine system. By performing the animation change-up
	**	here, the mission AI system is ensured of immediate visual affect when it
	**	decides to change the animation state of the building.
	*/
	if (QueueBState != BSTATE_NONE) {
		if (BState != QueueBState) {
			BState = QueueBState;
			BuildingTypeClass::AnimControlType const * ctrl = Fetch_Anim_Control();
			if (BState == BSTATE_CONSTRUCTION || BState == BSTATE_IDLE) {
				Set_Rate(Options.Normalize_Delay(ctrl->Rate));
			} else {
				Set_Rate(ctrl->Rate);
			}
			Set_Stage(ctrl->Start);
		}
		QueueBState = BSTATE_NONE;
	}

	/*
	**	If the building's strength has changed, then update the power
	**	accordingly.
	*/
	if (Strength != LastStrength) {
		House->RecalcPower = true;
		House->RecalcRadar = true;
		LastStrength = Strength;
		Adjust_House_Power(House);
	}

	/*
	**	Check to see if the destruction countdown timer is active. If so, then decrement it.
	**	When this timer reaches zero, the building is removed from the map. All the explosions
	**	are presumed to be in progress at this time.
	*/
	if (Strength == 0) {
		Remove_Damage_Fires();
		if (CountDown == 0) {
			Cell const crate_cell = Center_Coord().As_Cell();
			Limbo();
			Drop_Debris(WhomToRepay);
			After_Destruction(crate_cell);
			Delete_Me();
		}
		return;
	}

	/*
	**	Charging logic.
	*/
	Charging_AI();

	/*
	**	Handle any repair process that may be going on.
	*/
	Repair_AI();

	/*
	**	For computer controlled buildings, determine what should be produced and start
	**	production accordingly.
	*/
	if (Class->ToBuild != RTTI_NONE) {
		Factory_AI();
	}

	Produce_Cash_AI();

	/*
	**	Check for demolition timeout. When timeout has expired, the building explodes.
	*/
	if (!Trigger_C4_Timeout()) {
		return;
	}

	/*
	**	Turret equiped buildings must handle turret rotation logic here. This entails
	**	rotating the turret to the desired facing as well as figuring out what that
	**	desired facing should be.
	*/
	Rotation_AI();

	if (Class->IsFirestormWall && (Frame & 7) == 0)  {
		int frame = FirestormWallFrame & MAX_FIRESTORM_WALL_FRAMES;
		if (House->FirestormDefenseActivated) {
			// Yuri's Revenge has no idle animation for a wall, so rules that name none draw nothing and take no random number (BuildingClass::Update, 0x43FB20).
			if (Rule->FirestormIdleAnim != NULL && frame != 10 && frame != 5 && Anims[BANIM_SPECIAL_TWO] == NULL && (Scen->RandomNumber() & MAX_FIRESTORM_WALL_FRAMES) == 0) {
				Anims[BANIM_SPECIAL_TWO] = AnimClass::Held(new AnimClass(Rule->FirestormIdleAnim, PositionCoord - Coord(740,740,0), 0, 1, ShapeFlags_Type(SHAPE_WIN_REL|SHAPE_CENTER|SHAPE_TRANSLUCENT50), -10), this);
				Forget_Anim_Writes();
			}
		}
	}

	// A target the structure's weapon cannot reach with a clear line is dropped (BuildingClass::Update, 0x43FB20, IsCloseEnoughToAttack).
	if (TarCom != NULL && !Is_Close_Enough_With_Selected_Weapon(TarCom) && (TarCom->RTTI != RTTI_AIRCRAFT || TarCom->On_Ground())) {
		Assign_Target(NULL);
	}
}


void BuildingClass::Update_Service_State(void)
{
	// A structure that comes into or drops out of service plays its WorkingSound or NotWorkingSound (BuildingClass::Update, 0x43FB20).
	bool const online = Is_Powered_On();
	if (Class->PowersUnit != NULL) {
		Update_Powered_Unit_Source(online && Strength > 0 && !IsInLimbo);
	}
	if (online != WasOnline) {
		VocType const sound = online ? Class->WorkingSound : Class->NotWorkingSound;
		if (sound != VOC_NONE) {
			Sound_Effect(sound, Center_Coord());
		}
		// A structure that drops out of service for lack of power lets go of the units it holds (BuildingClass::UpdatePowerState, 0x4549B0, FreeAll).
		if (!online && CaptureManager) {
			CaptureManager->Free_All();
		}
		Update_Power_Anims(online);
		if (online) {
			Start_Powered_Functions();
		}
		WasOnline = online;
	}
}


/// <summary>
/// Starts what a structure that has just come into service does with power. A cloak generator grows its
/// field again as BuildingClass::UpdatePowerState (0x4549B0) does. The fence post, sensor array and disguise
/// detector are brought up here too, because the activation when the build-up ends finds the structure
/// still out of service (BuildingClass::IsPowerOnline, 0x4555D0, tests the current mission).
/// </summary>
void BuildingClass::Start_Powered_Functions(void)
{
	if (Class->IsCloakGenerator && CloakGeneratorState <= 0 && CurrentCloakRadius != Class->CloakRadiusInCells) {
		Enable_Cloak_Generator();
	}
	if (Class->IsLaserFencePost) {
		Toggle_Laser_Fence_Post(false);
	}
	if (Class->IsSensorArray) {
		Enable_Sensor_Array();
	}
	if (Class->IsDetectDisguise) {
		Disguise_Detector(true);
	}
}


void BuildingClass::Update_Damage_Fires(void)
{
	// A structure below yellow health burns, or below red if it can be garrisoned (BuildingClass::Update).
	bool const burning = HealthRatio <= (Class->IsCanBeOccupied ? Rule->ConditionRed : Rule->ConditionYellow);
	if (burning != IsRequiresDamageFires) {
		if (burning) {
			Create_Damage_Fires();
		} else {
			Remove_Damage_Fires();
		}
		IsRequiresDamageFires = burning;
	}
}


/// <summary>
/// The human houses other than the owner that a RevealToAll=yes structure shows its surroundings, or none for other types.
/// </summary>
HouseSet BuildingClass::Revealed_To_All(void) const
{
	HouseSet viewers;
	if (Class->IsRevealToAll) {
		for (int index = 0; index < Houses.Count(); index++) {
			HouseClass const * viewer = Houses[index];
			if (viewer->Is_Player_View() && House->Player_View() != viewer) {
				viewers.Set(viewer);
			}
		}
	}
	return(viewers);
}


void BuildingClass::Update_Gap_State(void)
{
	if (Class->IsGapGenerator) {
		bool const gap = !IsInLimbo && Is_Powered_On() && BState != BSTATE_CONSTRUCTION;
		if (gap && !IsGeneratingGap) {
			Create_Gap();
		} else if (!gap && IsGeneratingGap) {
			Destroy_Gap();
			// A gap generator that loses power drops its charge (the power change handler, 0x4549B0).
			if (IsGapSuperCharged) {
				Set_Gap_Charge(false);
				House->RecalcPower = true;
			}
		}
	}
}


void BuildingClass::Update_Gattling_Spin(void)
{
	/*
	 * As BuildingClass::Update (0x43FB20): a gattling turret animates while it spins, twice as
	 * fast out of the attack mission, where the spin also drops by RateDown each frame once
	 * GuardAreaTargetingDelay plus five frames have passed since the last shot.
	 */
	if (Class->IsGattling) {
		if (GattlingValue > 0) {
			TurretAnimFrame++;
		}
		if (Mission != MISSION_ATTACK) {
			if (Frame - LastFireFrame > Rule->GuardAreaTargetingDelay + 5) {
				GattlingValue -= Class->RateDown;
				if (GattlingValue < 0 || Class->RateDown == 0) {
					GattlingValue = 0;
				}
				int const stage = CurrentGattlingStage;
				int const * stages = Gattling_Stages();
				if (stage > 0 && stage <= TechnoTypeClass::WEAPON_STAGE_COUNT && GattlingValue < stages[stage - 1]) {
					CurrentGattlingStage = stage - 1;
				}
			}
			if (GattlingValue > 0) {
				TurretAnimFrame++;
			}
		}
	}
}


// Returns false when the blast destroyed the structure, so AI() must end for this frame.
bool BuildingClass::Trigger_C4_Timeout(void)
{
	if (!IsGoingToBlow || CountDown != 0) {
		return(true);
	}

	TechnoClass *saboteur = (TechnoClass *)(WhomToRepay);

	/*
	 * A bridge repair hut does not explode. Its charge runs the bridge search beside it and is
	 * then cleared, whether or not a span came down (BuildingClass::Update, 0x43FB20).
	 */
	if (Class->IsBridgeRepairHut) {
		Map.Destroy_Bridge_At(Get_Cell());
		IsGoingToBlow = false;
		IsC4Applied = false;
		Set_Ref(this, WhomToRepay, NULL);
		Mark(MARK_CHANGE);
	} else {
		int damage = Strength;
		Take_Damage(damage, 0, Rule->C4Warhead, saboteur, true);
		if (!IsActive) {
			return(false);
		}
		Mark(MARK_CHANGE);
	}
	return(true);
}


/***********************************************************************************************
 * BuildingClass::Unlimbo -- Removes a building from limbo state.                              *
 *                                                                                             *
 *    Use this routine to transform a building that has been held in limbo                     *
 *    state, into one that really exists on the map. Once a building as                        *
 *    been unlimboed, then it becomes a normal object in the game world.                       *
 *                                                                                             *
 * INPUT:   pos   -- The position to place the building on the map.                            *
 *                                                                                             *
 *          dir (optional) -- not used for this class                                          *
 *                                                                                             *
 * OUTPUT:  bool; Was the unlimbo successful?                                                  *
 *                                                                                             *
 * WARNINGS:   The unlimbo operation might not be successful if the                            *
 *             building could not be placed at the location specified.                         *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   04/16/1994 JLB : Created.                                                                 *
 *   06/07/1994 JLB : Matches virtual function format for base class.                          *
 *   05/09/1995 JLB : Handles wall placement.                                                  *
 *   06/18/1995 JLB : Checks for wall legality before placing down.                            *
 *=============================================================================================*/
bool BuildingClass::Unlimbo(Coord const & coord, Dir256 dir)
{
	bool ok = Can_Enter_Cell(&Map[coord], FACING_NONE) == MOVE_OK;

	if (ok) {
		if (Class == Rule->WallTower) {
			CellClass * cellptr = &Map[coord];
			HouseClass * owner = NULL;
			if (cellptr->Owner >= HOUSE_FIRST) {
				owner = Houses[cellptr->Owner];
			}
			if (owner == House) {
				if (cellptr->Overlay == OVERLAY_BRICK_WALL || cellptr->Overlay == OVERLAY_SANDBAG_WALL) {
					House->Sell_Wall(cellptr->CellID);
				}
			}
		} else if (Class->ToOverlay != NULL) {
			CellClass * cellptr = &Map[coord];
			HouseClass * owner = NULL;
			if (cellptr->Owner >= HOUSE_FIRST) {
				owner = Houses[cellptr->Owner];
			}
			if (owner == House) {
				if (cellptr->Overlay == Class->ToOverlay->HeapID) {
					House->Sell_Wall(cellptr->CellID);
				}
			}
		} else if (Class->IsGate) {
			Cell cell = coord.As_Cell();
			Cell const * occupy = Class->Occupy_List(true);
			while (*occupy != REFRESH_EOL) {
				CellClass * cellptr = &Map[cell + *occupy];
				HouseClass * owner = NULL;
				if (cellptr->Owner >= HOUSE_FIRST) {
					owner = Houses[cellptr->Owner];
				}
				if (owner == House) {
					bool const any_wall = Are_Ares_Rules() && cellptr->Overlay != OVERLAY_NONE && OverlayTypes[cellptr->Overlay]->IsWall;
					if (any_wall || cellptr->Overlay == OVERLAY_BRICK_WALL || cellptr->Overlay == OVERLAY_SANDBAG_WALL || cellptr->Overlay == OVERLAY_NOD_WALL) {
						House->Sell_Wall(cellptr->CellID);
					}
				}
				BuildingClass * building = cellptr->Cell_Building();
				if (building != NULL && building->Class->IsLaserFence && building->Owner() == Owner()) {
					Unlimbo_Laser_Fence_Helper(cellptr->Fetch_CellID());
				}
				occupy++;
			}
		}
	}

	/*
	**	If this is a wall type building, then it never gets unlimboed. Instead, it gets
	**	converted to an overlay type.
	*/
	if (Class->IsWall) {
		if (Can_Enter_Cell(&Map[coord], FACING_NONE) == MOVE_OK) {
			ObjectClass * o = Class->ToOverlay->Create_One_Of(House);
			if (o && o->Unlimbo(coord)) {
				Map[coord].Owner = House->HeapID;
				Transmit_Message(RADIO_OVER_OUT);
				Map.Sight_From(coord, Class->SightRange, House);
				Delete_Me();
				return(true);
			}
		}
		return(false);
	}

	if (!Class->PowersUpBuilding.empty()) {
		ObjectClass * object = Map.Cell_Object(coord.As_Cell(), Point2D(0, 0));
		if (object != NULL && object->RTTI == RTTI_BUILDING) {
			BuildingClass * building = (BuildingClass *)object;
			BuildingTypeClass *btype = Class;
			if (Phobos_House_Allowed(btype->PhobosKeys.UpgradedOwner, House, building->House) && btype->Is_Upgrade_For(*building->Class)) {
				// The upgrade belongs to the owner of the structure it is built on.
				HouseClass * const owner = building->House;
				bool ok = false;
				if (btype->PowersUpToLevel != -1) {
					if (btype->PowersUpToLevel <= 0 || btype->PowersUpToLevel > BUILDING_UPGRADE_MAX) {
						return(false);
					}
				} else {
					if (building->UpgradeLevel < building->Class->Upgrades) {
						ok = true;
					}
				}
				if (!ok && building->UpgradeLevel) {
					return(false);
				}

				owner->RecalcRadar = true;
				owner->RecalcPower = true;
				int levels = Class->PowersUpToLevel;
				if (levels == -1) {
					levels = 1;
				}
				char * anim = building->Class->AnimData[building->UpgradeLevel].Anim;
				if (stricmp(anim, Class->GraphicName) != 0) {
					strncpy(anim, Class->GraphicName, sizeof(building->Class->AnimData[0].Anim));
				}
				while (levels) {
					building->Add_Upgrade();
					levels--;
				}
				building->Upgrades[building->UpgradeLevel - 1] = Class;
				Adjust_House_Power(owner);
				owner->Enable_Available_Super_Weapons();
				owner->IsRecalcNeeded = true;
				if (Class->IsThreatRatingNode) {
					owner->Activate_Threat_Node();
				}
				Delete_Me();
				return(true);
			}
		}

		return(false);
	}

	if (Class->IsLaserFence) {
		if ((DirType(dir).As_Dir8() & 3) == FACING_E) {
			LaserFenceFrame = 8;
		} else {
			LaserFenceFrame = 12;
		}
	}

	if (ok && Class->IsLaserFencePost) {
		LaserFenceFrame = 0;
		BuildingClass * building = Map[coord.As_Cell()].Cell_Building();
		if (building != NULL && building->Class->IsLaserFence && Owner() == building->Owner()) {
			building->Delete_Me();
		}
	}

	/*
	**	Normal building unlimbo process.
	*/
	if (BASECLASS::Unlimbo(coord, dir)) {

		Update_Obstacle(*this, false);

		// A structure of the map keeps the facing the map gives it.
		if (!Class->IsLaserFence && !IsReadFromMap && Start_Face() != Class->StartFace) {
			PrimaryFacing.Set(Start_Face());
		}

		if (Class->Reloads_By_Timer()) {
			Start_Reloading();
		}

		if (Class->IsCloakGenerator) {
			House->HasCloakGenerator = true;
		}

		if (!IsActive) {
			return(true);
		}

		// In a campaign only RepairBaseNodes (Phobos) makes a computer house repair what it builds.
		if ((Session.Type != GAME_NORMAL || House->Is_Repairing_Base_Nodes()) && !House->Is_Human_Player() && !House->Class->IsMultiplayPassive) {
			IsToRepair = true;
		}

		bool fogged = true;
		if (Scen->Special.IsFogOfWar) {
			if (Should_Fog()) {
				Make_Fogged();
			}
		}

		if (Extends_Base_Area()) {
			Reserve_Base_Area();
		}

		int width = Class->Width();
		int height = Class->Height();
		Cell cell = coord.As_Cell();

		for (int y = 0; y < height + 2; y++) {
			for (int x = 0; x < width + 2; x++) {
				CellClass * cptr = &Map[Cell(x, y) + (cell - Cell(1,1))];
				cptr->AdjacentObjectCount++;
			}
		}

		if (Class->IsFirestormWall) {
			Update_FS_Wall_State();
			CellClass * cellptr = &Map[coord];
			for (int facing = FACING_N; facing < FACING_COUNT; facing += FACING_90) {
				BuildingClass * building = cellptr->Adjacent_Cell((FacingType)facing).Cell_Building();
				if (building != NULL && building->Class->IsFirestormWall) {
					building->Update_FS_Wall_State();
				}
			}
		}

		/*
		**	Recalculate the center point of the house's base.
		*/
		House->Recalc_Center();

		/*
		**	Update the total factory type, assuming this building has a factory.
		*/
		House->Active_Add(this);

		/*
		**	Possibly the sidebar will be affected by this addition.
		*/
		House->IsRecalcNeeded = true;
		LastStrength = 0;

		// Sight on every placement, as gamemd's UpdateSight does (0x70AF50 from TechnoClass::Unlimbo, 0x6F6CA0). The
		// Revealed call below does not look at a structure that is already discovered.
		Look(false);

		bool revealed = false;
		for (int index = 0; index < Houses.Count(); index++) {
			HouseClass * house = Houses[index];
			if (house->Is_Player_View() && ((!DiscoveredBy[house] && Map[coord].IsVisible[house]) || Session.Type != GAME_NORMAL)) {
				Revealed(house);
				revealed = true;
			}
		}
		if (!revealed && Class->LightIntensity != 0) {
			if (LightSource == NULL) {
				LightSource = new LightSourceClass(Center_Coord(), Class->LightVisibility, Class->LightIntensity, Class->LightRedTint, Class->LightGreenTint, Class->LightBlueTint);
			}
			LightSource->Enable();
		}

		if (Class->IsLaserFencePost && !ScenarioInit) {
			if (IsActive && !IsInLimbo) {
				Connect_Laser_Fence(FACING_N);
				Connect_Laser_Fence(FACING_E);
				Connect_Laser_Fence(FACING_S);
				Connect_Laser_Fence(FACING_W);
				Toggle_Laser_Fence_Post(true);
			}
		}

		if (!House->Is_Human_Player()) {
			Revealed(House);
		}

		if (IsOwnedByPlayer) {
			Map.PowerClass::IsToRedraw = true;
			Map.Flag_To_Redraw();
		}

		// With Phobos rules a structure of the map has none.
		if (Class->NaturalParticleSystem != NULL && ParticleSystems[ATTACHED_PARTICLE_NATURAL] == NULL && !(IsReadFromMap && Are_Phobos_Rules())) {
			Coord sysloc = Class->NaturalParticleLocation;
			Set_Ref(this, ParticleSystems[ATTACHED_PARTICLE_NATURAL], new ParticleSystemClass(Class->NaturalParticleSystem, sysloc + PositionCoord, &Map[(Coord const &)PositionCoord], NULL));
		}

		if (Class == Rule->WallTower) {
			Cell cell = Map[coord].Fetch_CellID();
			Map[cell + Cell(1, 0)].Wall_Update();
			Map[cell + Cell(-1, 0)].Wall_Update();
			Map[cell + Cell(0, 1)].Wall_Update();
			Map[cell + Cell(0, -1)].Wall_Update();
		}

		if (Class->Is_East_West_Gate()) {
			Cell cell = Map[coord].Fetch_CellID();
			Map[cell + Cell(-1, 0)].Wall_Update();
			Map[cell + Cell(3, 0)].Wall_Update();
		}

		if (Class->Is_North_South_Gate()) {
			Cell cell = Map[coord].Fetch_CellID();
			Map[cell + Cell(0, -1)].Wall_Update();
			Map[cell + Cell(0, 3)].Wall_Update();
		}

		if (Class->HasSpotlight) {
			Set_Ref(this, BuildingLight, new BuildingLightClass(this));
		}

		// A new factory is primary only when its house has no primary of its kind (BuildingClass::Unlimbo, 0x440580).
		IsLeader = false;
		if (Class->ToBuild != RTTI_NONE) {
			Claim_Vacant_Primary();
		}

		if (Rule->BuildConst.Is_In_List(Class)) {
			House->ConYards.Add(this);
		}

		if (Class->IsSecretLab) {
			House->SecretLabs.Add(this);
			// A lab built in play draws its item now; one on the map draws at game start.
			if (!ScenarioInit && SecretProduct == NULL) {
				Secret_Lab_Joined_Owner(*this, *House);
			}
		}

		if (!House->Is_Human_Player()) {
			House->Base.Mark_Placed(*this);
		}

		House->Update_Factories(Class->ToBuild, Class->IsNaval);

		// Placing a construction yard recomputes the base edge; gamemd reaches it from BuildingClass::Unlimbo (0x440580) through 0x448070.
		if (Class->ToBuild == RTTI_BUILDINGTYPE) {
			House->Update_Base_Edge(this);
		}

		// Another house's RevealToAll structure shows each human player its surroundings (BuildingClass::Place, 0x445F80, reveals
		// for the local player only; every copy of a network game reveals for the same houses here).
		if (Class->IsRevealToAll) {
			HouseSet const viewers = Revealed_To_All();
			for (int index = 0; index < Houses.Count(); index++) {
				if (viewers[Houses[index]]) {
					Map.Sight_From(Center_Coord(), Class->PhobosKeys.RevealToAllRadius.value_or(Class->SightRange), Houses[index]);
				}
			}
			if (!House->Is_Player_Control() && PlayerPtr != NULL) {
				Submit_Radar_Event(RADAREVENT_BUILDING_PLACED, Get_Cell());
			}
		}

		// A NeedsEngineer structure that no engineer has taken is placed with its Powered animations frozen (DisableStuff, 0x452480).
		if (Class->IsNeedsEngineer && !HasEngineer) {
			Freeze_Powered_Anims(true);
		}

		return(true);
	}
	return(false);
}


/// <summary>
/// Leaves this structure's rubble on its footprint and a crate at or near the given cell, as its
/// type asks, once the structure has left the map (BuildingClass::AfterDestruction, 0x441F60).
/// Rubble needs an OverlayType with IsRubble=yes and a LeaveRubble image. A type with the Ares
/// Rubble.Destroyed keys leaves what they say instead.
/// </summary>
void BuildingClass::After_Destruction(Cell const & crate_cell)
{
	ShapeSet const * image = NULL;
	int frame = 0;
	if (Class->Has_Rubble_Destroyed()) {
		Leave_Rubble_Structure();
	} else if (Class->Get_Rubble_Image(image, frame, false)) {
		OverlayTypeClass * rubble = NULL;
		for (int index = 0; index < OverlayTypes.Count() && rubble == NULL; index++) {
			if (OverlayTypes[index]->IsRubble) {
				rubble = OverlayTypes[index];
			}
		}
		if (rubble != NULL) {
			for (Cell const * offset = Class->Occupy_List(); *offset != REFRESH_EOL; offset++) {
				Cell const cell = PositionCell + *offset;
				if (Map.In_Radar(cell)) {
					CellClass & cellptr = Map[cell];
					cellptr.Rubble = NULL;
					new OverlayClass(rubble, cell);
					cellptr.Register_For_Redraw();
				}
			}
			if (Map.In_Radar(PositionCell) && Map[PositionCell].Overlay == rubble->HeapID) {
				Map[PositionCell].Rubble = Class;
				DebugString("Rubble: %s leaves rubble at %d,%d\n", Class->Name(), PositionCell.X, PositionCell.Y);
			}
		}
	}

	if (Class->IsCrateBeneath) {
		Map.Place_Crate(crate_cell, Class->IsCrateBeneathMoney ? CRATE_MONEY : -1);
	}
}


/// <summary>
/// Puts the Ares Rubble.Destroyed structure where this destroyed structure stood, or nothing with Rubble.Destroyed.Remove,
/// and plays Rubble.Destroyed.Anim there. The new structure stands at once, with no buildup, for the house
/// Rubble.Destroyed.Owner names, or this structure's house when the game has no such house. A type of another
/// foundation, or one that cannot be placed, leaves nothing.
/// </summary>
void BuildingClass::Leave_Rubble_Structure(void)
{
	if (Class->RubbleDestroyedAnim != NULL) {
		new AnimClass(Class->RubbleDestroyedAnim, Center_Coord());
	}
	BuildingTypeClass const * rubble = Class->RubbleDestroyed;
	if (Class->IsRubbleDestroyedRemove || rubble == NULL) {
		return;
	}
	if (!Class->Same_Foundation(*rubble)) {
		DebugString("Rubble: %s cannot become %s, whose foundation differs\n", Class->Name(), rubble->Name());
		return;
	}

	HouseClass * owner = NULL;
	switch (Class->RubbleDestroyedOwner) {
		case BuildingTypeClass::RUBBLE_OWNER_CIVILIAN:
			owner = Civilian_House();
			break;
		case BuildingTypeClass::RUBBLE_OWNER_SPECIAL:
			owner = House_From_Name("Special");
			break;
		case BuildingTypeClass::RUBBLE_OWNER_NEUTRAL:
			owner = House_From_Name("Neutral");
			break;
		default:
			break;
	}
	if (owner == NULL) {
		owner = House;
	}

	BuildingClass * building = static_cast<BuildingClass *>(rubble->Create_One_Of(owner));
	if (building == NULL) {
		return;
	}
	building->Strength = ObjectKeyRules::Rubble_Strength(Class->RubbleDestroyedStrength, rubble->MaxStrength);
	bool placed;
	{
		ScenarioInitScope const scope;
		placed = building->Unlimbo(Map[PositionCell].Center_Coord(), DIR_N);
	}
	if (!placed) {
		DebugString("Rubble: %s could not place %s at %d,%d\n", Class->Name(), rubble->Name(), PositionCell.X, PositionCell.Y);
		delete building;
		return;
	}
	DebugString("Rubble: %s becomes %s at %d,%d for %s at strength %d of %d\n", Class->Name(), rubble->Name(), PositionCell.X, PositionCell.Y,
		owner->Class->Name(), building->Strength, rubble->MaxStrength);
}


/// <summary>
/// Handles the destruction of the building.
/// This routine performs everything that must happen the moment a structure is reduced
/// to rubble. Absorbed soldiers and vehicles get out, anyone else inside dies, the ground is scorched, fire and explosions are
/// strewn across the footprint, any stored tiberium spills back onto the map, the screen
/// is shaken, and the survivors are turned loose.
/// </summary>
/// <param name="source">The object responsible for the destruction.</param>
/// <param name="forced">Should the destruction be forced, leaving no survivors?</param>
/// <param name="offset">Pointer to the REFRESH_EOL terminated list of cell offsets that
/// make up the building's footprint.</param>
void BuildingClass::Do_Destruction(TechnoClass *last_contact, TechnoClass *source, bool forced, Cell const *offset)
{
	int shakes;
	int i;

	Release_Tunnel_On_Loss(source, false);

	/*
	**	Destruction of a radar facility or advanced communications
	**	center will cause the spiedby field to change...
	*/
	if (SpiedBy.Any()) {
		SpiedBy.Clear();
		if (Class->IsRadar) {
			Update_Radar_Spied();
		}
	}

	Collapse_Cloak_Field();

	if (Class->IsLaserFencePost) {
		Update_Laser_Fence_Connections(true);
	}

	// A type with a DieSound of its own plays that in place of the shared sound (BuildingClass::Destory, 0x4415F0).
	if (Class->DieSound.Count() == 0) {
		Sound_Effect(Rule->BuildingDieSound, PositionCoord);
	}

	if (Class->Width() >= 2 && Class->Height() >= 2) {
		if (Class->Width() > 2) {
			Random_Pick(0, Class->Width() - 2);
		}
		if (Class->Height() > 2) {
			Random_Pick(0, Class->Height() - 2);
		}
		if (Percent_Chance(50)) {
			SmudgeTypeClass::Scorch_The_Ground(PositionCoord.As_Cell(), 100, 100, true);
		} else {
			SmudgeTypeClass::Crater_The_Ground(PositionCoord.As_Cell(), 100, 100, true);
		}
	}

	while (*offset != REFRESH_EOL) {
		Coord pos;
		Coord coord(0,0,0);
		Cell cell = Render_Coord().As_Cell() + *offset++;

		/*
		**	If the building is destroyed, then lots of
		**	explosions occur.
		*/
		// Yuri's Revenge leaves no fire behind a destroyed structure; AnimationFires=yes enables it.
		if (Rule->IsAnimationFires && Percent_Chance(50)) {
			coord.Z = PositionCoord.Z;
			Coord ccoord = cell;
			pos = coord + Coord_Scatter(ccoord, CELL_LEPTON / 2);
			if (Rule->SmallFire != NULL) {
				new AnimClass(Rule->SmallFire, pos, Random_Pick(0, 7), Random_Pick(1, 3));
			}
			if (Percent_Chance(50)) {
				coord.Z = PositionCoord.Z;
				Coord ccoord = cell;
				pos = coord + Coord_Scatter(ccoord, CELL_LEPTON / 4);
				if (Rule->LargeFire != NULL) {
					new AnimClass(Rule->LargeFire, pos, Random_Pick(0, 7), Random_Pick(1, 3));
				}
			}
		}
		if (Class->Explosion_Set().Count() > 0) {
			coord.Z = PositionCoord.Z;
			Coord ccoord = cell;
			pos = coord + Coord_Scatter(ccoord, CELL_LEPTON / 4);
			new AnimClass((Class->Explosion_Set().Pick(Scen->RandomNumber())), pos, Random_Pick(0, 3), 1);
		}
	}

	if (Class->IsExploding) {
		static FacingType _facings[] = { FACING_N, FACING_E, FACING_S, FACING_W };
		for (i = 0; i < ARRAY_SIZE(_facings); i++) {
			Coord coord = Adjacent_Coord_With_Height(PositionCoord, _facings[i]);
			if (Map[coord].Overlay != OVERLAY_NONE) {
				if (OverlayTypes[Map[coord].Overlay]->IsExplosive) {
					Spawn_Named_Anim("FIRE3", coord, Random_Pick(1, 3) + 3);
				}
			}
		}
	}

	while (Storage.Get_Total_Amount() != 0) {
		int slot = Storage.First_Used_Slot();
		Storage.Decrease_Amount(1, slot);
		House->Tiberium.Decrease_Amount(1, slot);
		Coord coord = Coord_Scatter(PositionCoord, Random_Pick(CELL_LEPTON, 3 * CELL_LEPTON), true);
		Map[coord].Place_Tiberium((TiberiumType)slot, 1);
	}

	shakes = Class->Cost_Of(House) / Rule->ShakeScreen;
	if (shakes > 0) {
		Shake_The_Screen(shakes);
	}

	if (Mission == MISSION_DECONSTRUCTION || Class->IsExploding) {
		CountDown = 0;
		Set_Rate(0);
	} else {
		CountDown = 8;
	}

	Strength = 0;

	/*
	**	A force destruction will not generate survivors.
	*/
	if (forced) {
		IsSurvivorless = true;
	}

	Drop_Debris(WhomToRepay);

	// Whoever the debris did not let out dies with the structure (0x441F27).
	Kill_Cargo(source);
}


/***********************************************************************************************
 * BuildingClass::Take_Damage -- Inflicts damage points upon a building.                       *
 *                                                                                             *
 *    This routine will inflict damage points upon the specified building.                     *
 *    It will handle the damage animation and building destruction. Use                        *
 *    this routine whenever a building is attacked.                                            *
 *                                                                                             *
 * INPUT:   damage   -- Amount of damage to inflict.                                           *
 *                                                                                             *
 *          distance -- The distance from the damage center point to the object's center point.*
 *                                                                                             *
 *          warhead  -- The kind of damage to inflict.                                         *
 *                                                                                             *
 *          source   -- The source of the damage. This is used to change targeting.            *
 *                                                                                             *
 *          forced   -- Is the damage forced upon the object regardless of whether it          *
 *                      is normally immune?                                                    *
 *                                                                                             *
 * OUTPUT:  true/false; Was the building destroyed?                                            *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/21/1991     : Created.                                                                 *
 *   04/15/1994 JLB : Converted to member function.                                            *
 *   04/16/1994 JLB : Added warhead modifier to damage.                                        *
 *   06/03/1994 JLB : Added source of damage as target value.                                  *
 *   06/20/1994 JLB : Source is a base class pointer.                                          *
 *   11/22/1994 JLB : Shares base damage handler for techno objects.                           *
 *   07/15/1995 JLB : Power ratio gets adjusted.                                               *
 *=============================================================================================*/
ResultType BuildingClass::Take_Damage(int & damage, int distance, WarheadTypeClass const * warhead, TechnoClass * source, bool forced, bool no_crew, HouseClass * sourcehouse)
{
	if (LightningStormClass::Is_Bolting() && Class->IsLightningRod && Class->LightningRodModifier != 1.0f && !LightningStormClass::Rods_Ignored()) {
		damage = (int)(damage * Class->LightningRodModifier);
	}

	ResultType res = RESULT_NONE;
	int i;

	if (this != source /*&& !Class->IsInsignificant*/) {

		float healthratio = HealthRatio;
		int shapenum = Shape_Number();

		bool const provokes = warhead == NULL || !warhead->Keys.IsNonprovocative;
		if (source && provokes && !Considered_Vehicle()) {
			House->LATime = Frame;
			House->LAEnemy = source->Owner_HouseClass()->HeapID;
			Base_Is_Attacked(source);
		}

		Cell const * offset = Occupy_List();

		/*
		**	Memorize who they used to be in radio contact with.
		*/
		TechnoClass *tech = Contact_With_Whom();
		std::vector<TechnoClass *> const docked = Linked_Objects();

		if (Class->IsLaserFence && !forced) {
			return(RESULT_NONE);
		}

		if (Class->IsBridgeRepairHut && Class->IsImmune) {
			return(RESULT_NONE);
		}

		if (Class->IsFirestormWall && House->FirestormDefenseActivated) {
			int const index = House->First_Super_Index(SUPER_FIRESTORM);
			if (index >= 0) {
				SuperClass * firestorm = House->SuperWeapon[index];
				double delay = firestorm->Control - (double)damage * Rule->DamageToFirestormDamageCoefficient;
				firestorm->Control = std::max<double>(0.0, delay);
				return(RESULT_NONE);
			}
		}

		if (!forced && Pass_Damage_To_Occupant(damage, distance, warhead, source, sourcehouse)) {
			damage = 0;
			return(RESULT_NONE);
		}

		if (Strength != 0) {
			/*
			**	Perform the low level damage assessment.
			*/
			res = BASECLASS::Take_Damage(damage, distance, warhead, source, forced, no_crew, sourcehouse);
			if (!IsActive) {
				return(res);
			}
			switch (res) {

				case RESULT_ALREADY_DESTROYED:
					return(res);

				case RESULT_DESTROYED:

					Destroy_Docked_Objects(docked);
					// The vehicle in a bunker, which the call above leaves alone, survives it (BuildingClass::ReceiveDamage, 0x442230).
					Unload_Bunker();

					if (LightSource != NULL) {
						LightSource->Disable(false);
					}

					IsCrewTrapped = warhead != NULL && warhead->Kills.IsCrewTrapped;
					if (warhead != NULL && warhead->Kills.IsOccupantsTrapped) {
						Kill_Occupants(source);
					} else {
						Eject_Occupants();
					}

					Do_Destruction(tech, source, forced, offset);

					Start_Destroy_Anim();
					Start_Destroy_Smoke();

					if (CountDown > 0) {
						Cell const crate_cell = Center_Coord().As_Cell();
						Delete_Me();
						After_Destruction(crate_cell);
					}

					break;

				case RESULT_HALF:
					if (ParticleSystems[2] != NULL) {
						ParticleSystems[2]->SpawnFrames *= 1.5f;
					}
					// Fall into next case.

				case RESULT_MAJOR:
					// A structure without its own DamageSound plays BuildingDamageSound (BuildingClass::ReceiveDamage, 0x442230).
					if (Class->DamageSound == VOC_NONE && !Class->PhobosKeys.IsDamageSoundDisabled) {
						Sound_Effect(Rule->BuildingDamageSound, PositionCoord);
					}
					while (*offset != REFRESH_EOL) {
						Cell cell = Cell(*offset++) + PositionCell;
						AnimClass * anim = NULL;

						Coord coord(cell);
						coord.Z = Map.Get_Height_GL(coord);
						/*
						**	Show pieces of fire to indicate that a significant change in
						**	damage level has occurred.
						*/
						if (warhead->IsSparky) {
							switch (Random_Pick(0, 5+Class->Width()+Class->Height())) {
								case 0:
									break;

								case 1:
								case 2:
								case 3:
								case 4:
								case 5:
									anim = new AnimClass(Rule->OnFire[0], Coord_Scatter(coord, 3 * CELL_LEPTON / 8), 0, Random_Pick(1, 3));
									break;

								case 6:
								case 7:
								case 8:
									anim = new AnimClass(Rule->OnFire[1], Coord_Scatter(coord, 3 * CELL_LEPTON / 8), 0, Random_Pick(1, 3));
									break;

								case 9:
									anim = new AnimClass(Rule->OnFire[2], Coord_Scatter(coord, 3 * CELL_LEPTON / 8), 0, 1);
									break;

								default:
									break;
							}
						} else if (Rule->IsAnimationFires) {
							// Yuri's Revenge sets no fire on a damaged structure unless the warhead is sparky.
							if (Percent_Chance(50)) {
								/*
								**	Building may catch on fire, but only if it wasn't a
								**	renovator that caused the damage.
								*/
								if (source == NULL || source->RTTI != RTTI_INFANTRY || !((InfantryClass *)source)->Class->IsEngineer) {
									anim = Rule->SmallFire != NULL ? new AnimClass(Rule->SmallFire, Coord_Scatter(coord, 3 * CELL_LEPTON / 8), Random_Pick(0, 7), Random_Pick(1, 3)) : NULL;
								}
							}
						}
						/*
						**	If the animation was created, then attach it to the building.
						*/
						if (anim) {
							anim->Attach_To(this);
						}
					}
					break;

				case RESULT_NONE:
					break;

				case RESULT_LIGHT:
					break;
			}
		}

		if (!IsActive) {
			return(RESULT_DESTROYED);
		}

		if (source && res != RESULT_NONE) {

			/*
			**	If any damage occurred, then inform the house of this fact. If it is the player's
			**	house, it might announce this fact.
			*/
			if (provokes && !Class->IsInsignificant && !Considered_Vehicle()) {
				House->Attacked(this, warhead == NULL || warhead->IsMalicious);
			}

			/*
			**	Save the type of the house that's doing the damage, so if the building burns
			**	to death credit can still be given for the kill
			*/
			WhoLastHurtMe = source->Owner_HouseClass()->HeapID;

			/*
			**	When certain buildings are hit, they "snap out of it" and
			**	return fire if they are able and allowed.
			*/
			// The attacker replaces a current target the weapon cannot reach with a clear line (BuildingClass::ReceiveDamage, 0x442230, IsCloseEnoughToAttack).
			if (CurrentMission != MISSION_DECONSTRUCTION &&
				!House->Is_Ally(source) &&
				PrimaryWeapon != NULL &&
				!PrimaryWeapon->Bullet->IsAntiAircraft &&
				(TarCom == NULL || !Is_Close_Enough_With_Selected_Weapon(TarCom))) {

				if (source->RTTI != RTTI_AIRCRAFT && (!House->Is_Human_Player() || Rule->IsSmartDefense)) {
					Assign_Target(source);
				} else {

					/*
					**	Generate a random rotation effect since there is nothing else that this
					**	building can do.
					*/
					// Only a structure in service turns (BuildingClass::ReceiveDamage, 0x442230, IsPowerOnline).
					if (!PrimaryFacing.Is_Rotating() && Is_Powered_On()) {
						PrimaryFacing.Set_Desired(Random_Dir(DIR_N, DIR_MAX));
					}
				}
			}
		}

		if (res != RESULT_NONE) {
			Set_Anim_Damage_State(Is_Damaged_Art());
		}

		if (shapenum != Shape_Number()) {
			IsToDisplay = true;
		}
	}

	return(res);
}


/// <summary>
/// Handles the objects that were in radio contact with this destroyed structure (BuildingClass::Destroy, 0x442230).
/// One within a cell of the structure, or any one when it is a helipad, takes a C4 blast of ten times its maximum
/// strength. Any other is told to leave. A vehicle held in a tank bunker is left alone.
/// </summary>
/// <param name="docked">The contacts from before the damage, which breaks off every contact.</param>
void BuildingClass::Destroy_Docked_Objects(std::vector<TechnoClass *> const & docked)
{
	for (TechnoClass * contact : docked) {
		if (!contact->IsActive || contact->IsInLimbo || contact == BunkerLinkedItem) {
			continue;
		}
		// An aircraft with FastScramble (Phobos) gets off a destroyed airfield.
		bool const scrambles = Class->IsHelipad && contact->RTTI == RTTI_AIRCRAFT && static_cast<AircraftClass const *>(contact)->Class->Extended_Fast_Scramble();
		if (!scrambles && (Class->IsHelipad || Gamemd_Distance(Center_Coord(), contact->Center_Coord()) < CELL_LEPTON)) {
			int damage = contact->TClass->MaxStrength * 10;
			contact->Take_Damage(damage, 0, Rule->C4Warhead, NULL, true, true);
		} else {
			Transmit_Message(RADIO_RUN_AWAY, contact);
			Set_Ref(contact, contact->NearbyObject, NULL);
		}
	}
}


void BuildingClass::Start_Destroy_Anim(void)
{
	// A random DestroyAnim plays where the structure stood, in its house's colors or its Palette= (BuildingClass::Destroy, 0x4415F0).
	// Its place is the structure's render coordinate (0x441D10), as the art of a DestroyAnim is drawn from the same corner as the structure.
	if (Class->DestroyAnim.Count() > 0) {
		AnimTypeClass const * type = Class->DestroyAnim.Pick(Scen->RandomNumber());
		if (type != NULL) {
			AnimClass * anim = new AnimClass(type, Render_Coord(), 0, 1, ShapeFlags_Type(SHAPE_CENTER|SHAPE_WIN_REL), 0);
			if (anim != NULL) {
				anim->AlternativeDrawer = Remap_Converter();
				anim->AlternativeBrightness = Apparent_Brightness();
				anim->Set_Invoker(this);
			}
		}
	}
}


void BuildingClass::Start_Destroy_Smoke(void)
{
	// A destroyed structure starts one of its smoke systems from DestroyParticleSystems at DestroySmokeOffset (BuildingClass::Destroy, 0x4415F0).
	DynamicVectorClass<ParticleSystemTypeClass const *> smokes;
	for (int index = Class->DestroyParticleSystems.Count() - 1; index >= 0; index--) {
		if (Class->DestroyParticleSystems[index]->Behaves_Like() == PSYS_BEHAVIOR_SMOKE) {
			smokes.Add(Class->DestroyParticleSystems[index]);
		}
	}
	if (smokes.Count() > 0 && HeightAGL > -10) {
		new ParticleSystemClass(smokes[Scen->RandomNumber(0, smokes.Count() - 1)], Get_Coord() + Class->DestroySmokeOffset, NULL, this, COORD_NONE);
	}
}


/// <summary>
/// Initializes the building to its starting condition.
/// This routine brings the building up to full strength and ammunition, registers it
/// with the owning house, and settles whether it will ever be allowed to sell -- a
/// structure with no buildup animation cannot be taken down again.
/// </summary>
void BuildingClass::Init(void)
{
	BASECLASS::Init();
	if (House != NULL) {
		WhoLastHurtMe = House->Class->House;
		House->Tracking_Add(this);
	}
	if (Class != NULL) {
		Strength = Class->MaxStrength;
		EstimatedHealth = Strength;
		Ammo = Class->Initial_Ammo();
		PrimaryFacing.Set_ROT(Class->ROT);

		/*
		**	If the building could never be built, then it can never be sold either. This
		**	is due to the lack of buildup animation.
		*/
		if (Class->Get_Buildup_Data() == NULL) {
			IsAllowedToSell = false;
		} else {
			Class->Free_Buildup_Data();
			HasBuildupData  = true;
		}
	}
}


/***********************************************************************************************
 * BuildingClass::Drop_Debris -- Drops rubble when building is destroyed.                      *
 *                                                                                             *
 *    This routine is called when a building is destroyed. It handles                          *
 *    placing the rubble down.                                                                 *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/14/1994 JLB : Created.                                                                 *
 *   06/13/1995 JLB : Added smoke and normal infantry survivor possibility.                    *
 *   07/16/1995 JLB : Survival rate depends on if captured or sabotaged.                       *
 *=============================================================================================*/
void BuildingClass::Drop_Debris(AbstractClass * source)
{
	Cell const * offset;
	Cell cell;

	// gamemd walks one pointer along the foundation for the passengers and then for the crew and the smudges, so each passenger
	// takes the first cell left from them (0x442D90). With more passengers than cells it reads past the list; we stop at its end.
	int cells_taken = Class->Is_Absorber() && !Class->Is_Tunnel_Entrance() ? Held_Cargo().How_Many() : 0;
	Release_Passengers_On_Loss();
	if (!IsSurvivorless) {
		Release_Patients();
	}

	/*
	**	Generate random survivors from the destroyed building.
	*/
	cell = PositionCell;
	offset = Occupy_List();
	for (; cells_taken > 0 && *offset != REFRESH_EOL; cells_taken--) {
		offset++;
	}
	int odds = 2;
	if (WhomToRepay != NULL) odds -= 1;
	if (IsCaptured) odds += 6;
	int count = How_Many_Survivors();
	if (count == 0) return;
	while (*offset != REFRESH_EOL) {
		Cell	newcell;

		newcell = cell + *offset++;
		CellClass const * cellptr = &Map[newcell];

		/*
		**	Infantry could run out of a destroyed building.
		*/
		if (!House->IsToDie && count > 0) {
			InfantryClass * i = NULL;

			if (Random_Pick(0, odds) == 1) {
				i = NULL;
				const InfantryTypeClass * typ = Crew_Type();
				if (typ != NULL) i = new InfantryClass(typ, House);
				if (i != NULL) {
					DebugString("Creating survivor type '%s' from building type '%s'\n", i->Class->GivenName.c_str(), Class->GivenName.c_str());
					if (HasBuildupData && i->Class->IsNominal) i->IsTechnician = true;
					ScenarioInitScope scenario_init;
					Coord newcoord = Coord(newcell) + Coord(0, 36, 0);
					newcoord = Map[newcoord].Closest_Free_Spot(newcoord);

					if (newcoord != COORD_NONE && i->Unlimbo(newcoord, DIR_N)) {
						DebugString("Survivor unlimbo OK\n");
						count--;
						i->Strength = Random_Pick(5, (int)i->Class->MaxStrength);
						i->Scatter(COORD_NONE, true);
						if (source != NULL && !House->Is_Ally(source)) {
							i->Assign_Mission(MISSION_ATTACK);
							i->Assign_Target(source);
						} else {
							if (House->Is_Human_Player()) {
								i->Assign_Mission(MISSION_MOVE);
							} else {
								i->Assign_Mission(MISSION_HUNT);
							}
						}
					} else {
						delete i;
					}
				}
			}
		}

		/*
		**	Smoke and fire only appear on terrestrail cells. They should not appear on
		**	rivers, clifs, or water cells.
		*/
		if (cellptr->Is_Clear_To_Move(SPEED_TRACK, true, true)) {

			/*
			**	Possibly add some smoke rising from the ashes of the building.
			*/
			/*switch (Random_Pick(0, 5)) {
				case 0:
				case 1:
				case 2:
					new AnimClass(ANIM_SMOKE_M, Coord_Scatter(newcell.As_Coord(), 5 * CELL_LEPTON / 16, false), Random_Pick(0, 5), Random_Pick(1, 2));
					break;

				default:
					break;
			}*/

			/*
			**	The building always scars the ground in some fashion.
			*/
			if (Percent_Chance(50)) {
				SmudgeTypeClass::Scorch_The_Ground(Coord_Scatter(newcell, CELL_LEPTON / 2, false).As_Cell());
			} else {
				SmudgeTypeClass::Crater_The_Ground(Coord_Scatter(newcell, CELL_LEPTON / 2, false).As_Cell());
			}
		}
	}
}


/***********************************************************************************************
 * BuildingClass::Active_Click_With -- Handles clicking on the map while the building is selected.*
 *                                                                                             *
 *    This interface routine handles when the player clicks on the map while this building     *
 *    is currently selected. This is used to assign an override target to a turret or          *
 *    guard tower.                                                                             *
 *                                                                                             *
 * INPUT:   target   -- The target that was clicked upon.                                      *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/28/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
bool BuildingClass::Active_Click_With(ActionType action, ObjectClass * object, bool)
{
	if (action == ACTION_ATTACK) {
		if (object != NULL) {
			Player_Assign_Mission(MISSION_ATTACK, object);
			return(true);
		}
		return(true);
	}

	if (action == ACTION_SELF) {
		if (Class->IsGapGenerator) {
			OutList.push_back(EventClass(Owner(), EventClass::DEPLOY, TargetClass(this)));
		}
		if (Occupants.Count() > 0 || Holds_Absorbed()) {
			OutList.push_back(EventClass(Owner(), EventClass::DEPLOY, TargetClass(this)));
			return(true);
		}
		if (Class->IsDeployFire && !Class->IsGapGenerator && !Class->Is_Factory()) {
			OutList.push_back(EventClass(Owner(), EventClass::DEPLOY, TargetClass(this)));
			return(true);
		}
		if (Class->Is_Factory()) {
			OutList.push_back(EventClass(Owner(), EventClass::PRIMARY, TargetClass(this)));
			return(true);
		}
		return(true);
	}

	if (action == ACTION_MOVE) {
		OutList.push_back(EventClass(Owner(), EventClass::ARCHIVE, TargetClass(this), TargetClass(object)));
		return(true);
	}

	if (action == ACTION_RALLY_TO_POINT) {
		Assign_Rally_Point(object->Center_Coord().As_Cell());
		return(true);
	}

	return(true);
}


// Whether the owner of the construction yard may pack it up again: a person, with the option on, and not while the yard is under
// mind control (0x443770, 0x443AB0, 0x44F614) unless AllowDeployControlledMCV of Phobos says so.
static bool Can_Redeploy_Yard(BuildingClass const & yard)
{
	return(Scen->Is_MCV_Redeploy_Allowed() && yard.House->Is_Human_Player()
		&& (yard.MindControlledBy == NULL || Rule->PhobosGeneral.IsControlledMCVDeployAllowed));
}


/***********************************************************************************************
 * BuildingClass::Active_Click_With -- Handles cell selection for buildings.                   *
 *                                                                                             *
 *    This routine really only serves one purpose -- to allow targeting of the ground for      *
 *    buildings that are equipped with weapons.                                                *
 *                                                                                             *
 * INPUT:   action   -- The requested action to perform.                                       *
 *                                                                                             *
 *          cell     -- The cell location to perform the action upon.                          *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/04/1995 JLB : Created.                                                                 *
 *   10/04/1995 JLB : Handles construction yard undeploy to move logic.                        *
 *=============================================================================================*/
bool BuildingClass::Active_Click_With(ActionType action, Cell const & cell, bool)
{
	if (action == ACTION_ATTACK) {
		Player_Assign_Mission(MISSION_ATTACK, &Map[cell]);
		return(true);
	}

	if (action == ACTION_MOVE && (!Class->IsConstructionYard || Can_Redeploy_Yard(*this))) {
		if (Class->UndeploysInto != NULL) {
			Assign_Rally_Point(cell);
			OutList.push_back(EventClass(Owner(), EventClass::SELL, TargetClass(this)));
		}
		return(true);
	}

	if (action == ACTION_RALLY_TO_POINT) {
		Assign_Rally_Point(cell);
		return(true);
	}

	return(true);
}


/// <summary>
/// Assigns the rally point for the units this building produces.
/// The cell asked for is nudged to somewhere the produced object could actually reach,
/// and the result is submitted to the event queue rather than stored directly, so that
/// every machine in the game agrees on where the rally point ended up.
/// </summary>
/// <param name="cell">The map cell designated as the rally point.</param>
void BuildingClass::Assign_Rally_Point(Cell const & cell)
{
	SpeedType speed = SPEED_FOOT;
	MZoneType mzone = MZONE_NORMAL;

	bool underbridge = Map[cell].IsUnderBridge;

	if (Class->ToBuild == RTTI_AIRCRAFTTYPE) {
		speed = SPEED_WINGED;
		mzone = MZONE_FLYER;
	}

	// A naval structure searches with the amphibious zone, so a water cell can be a rally point.
	if (Class->IsNaval) {
		speed = SPEED_AMPHIBIOUS;
		mzone = MZONE_AMPHIBIOUS_CRUSHER;
	}

	int zone = Map.Get_Cell_Zone(Get_Coord().As_Cell(), mzone, underbridge);

	Cell nearbyloc = Map.Nearby_Location(cell, speed, zone, mzone, underbridge);

	if (nearbyloc != CELL_NONE) {
		OutList.push_back(EventClass(Owner(), EventClass::ARCHIVE, TargetClass(this), TargetClass(&Map[nearbyloc])));
	} else {
		if (Class->IsConstructionYard && Can_Redeploy_Yard(*this)) {
			OutList.push_back(EventClass(Owner(), EventClass::ARCHIVE, TargetClass(this), TargetClass(&Map[Center_Coord()])));
		}
	}
}


/// <summary>
/// Fetches the rally point for an object leaving this structure, or NULL for none. A player's
/// object that cannot be ordered into the shroud ignores a rally point the player has not uncovered.
/// </summary>
AbstractClass * BuildingClass::Rally_Point_For(TechnoClass const * techno) const
{
	if (ArchiveTarget == NULL) {
		return(NULL);
	}

	TechnoTypeClass const * type = techno->TClass;
	bool may_enter_shroud = type->IsMoveToShroud && (!type->IsSubterranean || Rule->IsShroudedSubteranneanMovesAllowed);
	HouseClass const * view = techno->House->Player_View();
	if (!may_enter_shroud && view != NULL && Map.Is_Shrouded(ArchiveTarget->Center_Coord(), view)) {
		return(NULL);
	}
	return(ArchiveTarget);
}


/***********************************************************************************************
 * BuildingClass::Assign_Target -- Assigns a target to the building.                           *
 *                                                                                             *
 *    Assigning of a target to a building makes sense if the building is one that can attack.  *
 *    This routine would be used to assign the attack target to a turret or guard tower.       *
 *                                                                                             *
 * INPUT:   target   -- The target that was clicked on while this building was selected.       *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/28/1994 JLB : Created.                                                                 *
 *   11/02/1994 JLB : Checks for range before assigning target.                                *
 *=============================================================================================*/
void BuildingClass::Assign_Target(AbstractClass * target)
{
	// A structure that is being sold, or is out of service, takes no target (BuildingClass::SetTarget, 0x443B90).
	if (CurrentMission == MISSION_DECONSTRUCTION || !Is_Powered_On()) {
		target = NULL;
	} else {
		// A target the weapon cannot reach with a clear line is refused (BuildingClass::SetTarget, 0x443B90, IsCloseEnoughToAttack).
		if (target != NULL && PrimaryWeapon != NULL && !PrimaryWeapon->Bullet->IsAntiAircraft && !Is_Close_Enough_With_Selected_Weapon(target)) {
			target = NULL;
			BASECLASS::Assign_Target(target);
			if (Class->IsTickTank || Class->IsArtillary || Class->IsJuggernaut) {
				if (!House->Is_Human_Player() && !Is_Immobilized()) {
					Assign_Mission(MISSION_DECONSTRUCTION);
					Commence();
				}
			}
			return;
		}
	}
	BASECLASS::Assign_Target(target);
}


/***********************************************************************************************
 * BuildingClass::Exit_Object -- Initiates an object to leave the building.                    *
 *                                                                                             *
 *    This function is used to cause an object to exit the building. It is called when a       *
 *    factory produces a vehicle or other mobile object and that object needs to exit the      *
 *    building to join the ranks of a regular unit. Typically, the object is placed down on    *
 *    the map such that it overlaps the building and then it is given a movement order so that *
 *    it will move to an adjacent free cell.                                                   *
 *                                                                                             *
 * INPUT:   base  -- Pointer to the object that is to exit the building.                       *
 *                                                                                             *
 * OUTPUT:  Returns the success rating for the exit attempt;                                   *
 *             0  = complete failure (refund money please)                                     *
 *             1  = temporarily prevented (try again later please)                             *
 *             2  = successful                                                                 *
 *                                                                                             *
 * WARNINGS:   The building is placed in radio contact with the object. The object is in a     *
 *             tethered condition. This condition will be automatically broken when the        *
 *             object reaches the adjacent square.                                             *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   11/28/1994 JLB : Created.                                                                 *
 *   04/10/1995 JLB : Handles building production by computer.                                 *
 *   06/17/1995 JLB : Handles refinery exit.                                                   *
 *=============================================================================================*/
int BuildingClass::Exit_Object(TechnoClass * base)
{
	return(Exit_Object_Toward(base, CELL_NONE));
}


/// <summary>
/// Releases an object from this structure as Exit_Object does. A structure that is neither a barracks nor a weapons
/// factory lets it out on the wanted cell when that cell is free (BuildingClass::KickOutUnit, 0x443C60).
/// </summary>
/// <param name="wanted">The cell to leave to; CELL_NONE for any free cell beside the structure.</param>
/// <returns>2 when the object left, 1 when it must try again later, 0 when it could not leave.</returns>
int BuildingClass::Exit_Object_Toward(TechnoClass * base, Cell const & wanted)
{
	if (!base) return(0);

	/*
	**	A unit exiting a building is always considered to be "locked". That means, it
	**	will be considered as to have legally entered the visible map domain.
	*/
	base->IsLocked = true;

	switch (base->Fetch_RTTI()) {
		case RTTI_AIRCRAFT:
			return(Exit_Aircraft(base));

		case RTTI_INFANTRY:
			if (Class->IsCloning) {
				Weaken_Clone(*this, *base);
			}
			return(Exit_Foot(base, wanted));

		case RTTI_UNIT:
			return(Exit_Foot(base, wanted));

		case RTTI_BUILDING:
			return(Exit_Structure(base));

		default:
			return(0);
	}
}


/// <summary>
/// Releases an aircraft this structure produced: onto a free dock, near the structure during an ion storm, or, with
/// no free dock, from the edge of the map, then toward the rally point. An AirportBound aircraft without a free dock is
/// not released, as it could land nowhere, and its price is paid back.
/// </summary>
/// <returns>2 when the aircraft is on the map, 0 when it could not be placed.</returns>
int BuildingClass::Exit_Aircraft(TechnoClass * base)
{
	Cell cell;

	House->Update_Production_Mode(RTTI_AIRCRAFT);
	House->BuildAircraft = AIRCRAFT_NONE;

	if (Has_Free_Link(base) || IonStormClass::Is_Ion_Storm_Active()) {
		AircraftClass * air = (AircraftClass *)base;

		air->Set_Height(0);
		ScenarioInitScope scenario_init;

		if (IonStormClass::Is_Ion_Storm_Active()) {
			Cell nearby = air->Nearby_Location(this);
			if (air->Unlimbo(Coord(nearby, 0), air->Pose_Dir())) {
				return(2);
			}
		} else {
			if (air->Unlimbo(Docking_Coord_For(air), air->Pose_Dir())) {
				Transmit_Message(RADIO_HELLO, air);
				Transmit_Message(RADIO_TETHER, air);

				// Holding a slot now, the aircraft moves onto that slot's dock (BuildingClass::KickOutUnit, 0x443C60).
				air->Mark(MARK_UP);
				air->PositionCoord = Docking_Coord_For(air);
				air->Mark(MARK_DOWN);
				if (Class->PhobosKeys.Docking_Dir(Find_Link_Index(air)) >= 0) {
					air->PrimaryFacing.Set(air->Landing_Facing());
					air->SecondaryFacing.Set(air->Landing_Facing());
				}

				AbstractClass * rally = Rally_Point_For(air);
				if (rally != NULL) {
					air->Assign_Destination(rally);
					air->Assign_Mission(MISSION_MOVE);
				}
				return(2);
			}
		}

	} else {

		// BuildingClass::KickOutUnit (0x443C60) gives up an AirportBound aircraft here.
		if (((AircraftClass *)base)->Class->IsAirportBound) {
			return(0);
		}

		/*
		 * An aircraft that can land anywhere starts at the edge of the
		 * visible map and flies in.
		 */
		int x = Map.LocalRect.X;
		cell = Cell(x, -x) + Cell(1, Map.PlayRect.Width) + Cell(Map.LocalRect.Y, Map.LocalRect.Y);

		Cell diff;
		diff = Center_Coord().As_Cell() - cell;

		if (diff.X - diff.Y > Map.LocalRect.Width) {
			cell = Cell(cell.X - 1, cell.Y) + Cell(Map.LocalRect.Width, -Map.LocalRect.Width);
		} else {
			cell = Cell(cell.X - 1, cell.Y);
		}

		Cell spawncell = cell;
		int random = Random_Pick(0, Map.LocalRect.Height);
		spawncell = spawncell + Cell(random, random);

		ScenarioInitScope scenario_init;
		if (base->Unlimbo(Coord(spawncell, 0), DIR_N)) {
			AbstractClass * rally = Rally_Point_For(base);
			if (rally != NULL) {
				base->Assign_Destination(rally);
				base->Assign_Mission(MISSION_MOVE);
			} else {
				cell = base->Nearby_Location(this);
				if (cell != CELL_NONE) {
					base->Assign_Destination(&Map[cell]);
					base->Assign_Mission(MISSION_MOVE);
				} else {
					base->Assign_Destination(NULL);
					base->Assign_Mission(MISSION_MOVE);
				}
			}
			return(2);
		}
	}
	return(0);
}


/// <summary>
/// Releases a vehicle or soldier from this structure: one its factory produced, or one leaving its refinery, hospital
/// or armory.
/// </summary>
/// <returns>2 when the object left, 1 when it must try again later, 0 when it could not leave.</returns>
int BuildingClass::Exit_Foot(TechnoClass * base, Cell const & wanted)
{
	if (!Class->IsHospital) {

		/*
		 * If a unit is already exiting and this building doesn't allow more than
		 * one exit at a time, then refuse the exit attempt for now.
		 */
		if (!Class->IsArmory && !Class->IsWeaponsFactory && In_Radio_Contact()) {
			return(1);
		}
	}

	if (!Class->IsHospital && !Class->IsArmory) {
		House->Update_Production_Mode(base->Fetch_RTTI());

		if (base->Fetch_RTTI() == RTTI_UNIT) {
			House->BuildUnit = UNIT_NONE;
		}
		if (base->Fetch_RTTI() == RTTI_INFANTRY) {
			House->BuildInfantry = INFANTRY_NONE;
		}
	}

	if (Class->IsRefinery || Class->IsWeeder) {
		return(Exit_Refinery(base));
	}
	if (Class->IsWeaponsFactory) {
		return(Exit_Weapons_Factory(base));
	}
	if (Class->ToBuild != RTTI_INFANTRYTYPE && !Class->IsHospital && !Class->IsArmory && !Class->IsCloning) {
		return(Exit_Vehicle_Door(base, wanted));
	}
	return(Exit_Infantry(base));
}


/// <summary>
/// Whether a vehicle this war factory built may leave through the other structure: one of the same type, and in Ares
/// rules any war factory for the same kind of object and the same waters.
/// </summary>
bool BuildingClass::Shares_Exit_With(BuildingClass const & other) const
{
	if (other.Class == Class) {
		return(true);
	}
	return(Are_Ares_Rules() && !other.IsInLimbo && other.Class->IsWeaponsFactory && other.Class->ToBuild == Class->ToBuild && other.Class->IsNaval == Class->IsNaval);
}


/// <summary>
/// Drives a vehicle out of this weapons factory, or out of a free factory that shares its exits while this one is
/// still unloading the previous vehicle. Returns as Exit_Foot does.
/// </summary>
int BuildingClass::Exit_Weapons_Factory(TechnoClass * base)
{
	base->ArchiveTarget = Rally_Point_For(base);

	if (Class->IsNaval) {
		return(Exit_Naval_Object(base));
	}

	if (Mission == MISSION_UNLOAD) {
		for (int index = 0; index < Buildings.Count(); index++) {
			BuildingClass * bldg = Buildings[index];
			if (bldg->House == House && Shares_Exit_With(*bldg) && bldg != this && bldg->Mission == MISSION_GUARD && !bldg->Factory) {
				FactoryClass * temp = Factory;
				bldg->Factory = Factory;
				Factory = NULL;
				int retval = (bldg->Exit_Object(base));
				bldg->Factory = NULL;
				Factory = temp;
				return(retval);
			}
		}
		return(1);	// fail while we're still unloading previous
	}
	ScenarioInitScope scenario_init;
	if (base->Unlimbo(Exit_Coord(), DIR_E)) {
		base->Mark(MARK_UP);
		base->Set_Coord(Exit_Coord());
		base->Mark(MARK_DOWN);
		Transmit_Message(RADIO_HELLO, base);
		Transmit_Message(RADIO_TETHER, base);
		Assign_Mission(MISSION_UNLOAD);
		return(2);
	}
	return(0);
}


/// <summary>
/// Has each of the owner's structures that clones a vehicle or soldier this factory has just produced release a copy
/// of it. A copy that cannot get out is discarded, with no refund. The structures are those in the type's ClonedAt list
/// (Ares) when it has one, and otherwise the cloning vats for a soldier and the CloningFacility=yes structures (Ares)
/// for a vehicle.
/// </summary>
void BuildingClass::Release_Clones(TechnoClass const * base)
{
	RTTIType const product = base->Fetch_RTTI();
	bool const vehicle = Class->ToBuild == RTTI_UNITTYPE && product == RTTI_UNIT;
	bool const soldier = Class->ToBuild == RTTI_INFANTRYTYPE && !Class->IsCloning && product == RTTI_INFANTRY;
	TechnoTypeClass const * type = base->TClass;
	if ((!vehicle && !soldier) || !type->IsCloneable) {
		return;
	}
	// A copy leaving a listed barracks must not release copies of itself in turn, or two such barracks would recurse for ever.
	static bool releasing = false;
	if (releasing) {
		return;
	}
	struct ReleasingScope {
		ReleasingScope() { releasing = true; }
		~ReleasingScope() { releasing = false; }
	} scope;
	bool const listed = type->ClonedAt.Count() > 0;
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass * vat = Buildings[index];
		if (vat == this || vat->House != House || vat->IsInLimbo || vat->Strength <= 0) {
			continue;
		}
		if (vat->Class->PhobosKeys.CloningPowered.value_or(false) && !vat->Is_Powered_On()) {
			continue;
		}
		bool const ignored_factory = Rule->IsCloningFacilityIgnoresFactories && vat->Class->ToBuild != RTTI_NONE;
		bool copies;
		if (listed) {
			copies = !ignored_factory && type->ClonedAt.Is_In_List(vat->Class);
		} else if (soldier) {
			copies = vat->Class->IsCloning;
		} else {
			copies = ObjectKeyRules::Cloning_Facility_Copies(vat->Class->IsCloningFacility, ignored_factory, vat->Class->IsNaval, type->IsNaval, true);
		}
		if (copies) {
			// ClonedAs (Ares) names the type that comes out, when it is the same kind of object.
			TechnoTypeClass const * made = type->ClonedAs != NULL && type->ClonedAs->Fetch_RTTI() == type->Fetch_RTTI() ? type->ClonedAs : type;
			TechnoClass * clone = static_cast<TechnoClass *>(made->Create_One_Of(vat->House));
			if (clone != NULL && vat->Exit_Object(clone) != 2) {
				delete clone;
			}
		}
	}
}


/// <summary>
/// Releases the clones of a product this factory has just released, when it is a vehicle; a soldier's clones leave as
/// the soldier exits the barracks.
/// </summary>
void BuildingClass::Release_Vehicle_Clones(TechnoClass const * product)
{
	if (product->Fetch_RTTI() == RTTI_UNIT) {
		Release_Clones(product);
	}
}


void BuildingClass::Send_Computer_Unit_To_Guard(TechnoClass * base)
{
	base->Assign_Mission(MISSION_GUARD_AREA);

	Cell cell = House->Where_To_Go((FootClass *)base);
	if (cell != CELL_NONE && Class->ToBuild != RTTI_NONE) {
		base->Assign_Archive_Target(&Map[cell]);
		((FootClass *)base)->Queue_Navigation_List(&Map[cell]);
	} else {
		base->Assign_Archive_Target(NULL);
	}
}


/// <summary>
/// Puts a vehicle built by a factory other than a weapons factory at its door and sends it to the exit cell.
/// Returns as Exit_Foot does.
/// </summary>
int BuildingClass::Exit_Vehicle_Door(TechnoClass * base, Cell const & wanted)
{
	// The wanted cell is tried before the cells around the building (BuildingClass::FindExitCell, 0x44EFB0).
	bool const wanted_is_free = wanted != CELL_NONE && Map.In_Radar(wanted) && base->Can_Enter_Cell(&Map[wanted], FACING_NONE, -1, NULL, false) == MOVE_OK;
	Cell exitcell = wanted_is_free ? wanted : Find_Exit_Cell(base);
	if (exitcell == CELL_NONE) {
		return(0);
	}

	Dir256 dir = ::Direction(Center_Coord(), Coord(exitcell)).As_Dir256();

	ScenarioInitScope scenario_init;
	if (base->Unlimbo(Door_Coord(exitcell), dir)) {

		Begin_Anim(BANIM_PRODUCTION, false);

		base->Assign_Mission(MISSION_MOVE);
		base->Assign_Destination(&Map[exitcell]);

		/*
		 * When the computer produces a unit, it has the unit guard an
		 * area around the spot it should head to.
		 */
		if (!House->Is_Human_Player()) {
			Send_Computer_Unit_To_Guard(base);
		}

		return(2);
	}
	return(0);
}


/// <summary>
/// Puts a soldier at this structure's door and sends it to the exit cell; a soldier from a barracks is also
/// copied out of each of the owner's cloning vats. Returns as Exit_Foot does.
/// </summary>
int BuildingClass::Exit_Infantry(TechnoClass * base)
{
	base->ArchiveTarget = Rally_Point_For(base);

	Cell exitcell = Find_Exit_Cell(base);
	if (exitcell == CELL_NONE) {
		return(0);
	}

	// Every cloning vat of the owner releases a copy of a soldier this barracks releases (BuildingClass::KickOutUnit, 0x443C60).
	Release_Clones(base);

	Coord exitcellcoord(exitcell);
	Dir256 dir = ::Direction(Center_Coord(), exitcellcoord).As_Dir256();

	ScenarioInitScope scenario_init;
	if (base->Unlimbo(Door_Coord(exitcell), dir)) {

		// A hospital or armory also exits its infantry here without having produced them.
		// The door must pass the building's damage state: false on a damaged building flips every running anim to its healthy art.
		if (Class->ToBuild == RTTI_INFANTRYTYPE) {
			bool const through_roof = base->TClass->Leaves_By_Roof();
			if (through_roof && Class->PhobosKeys.Has_Roof_Anim()) {
				End_Anim(BANIM_IDLE);
			}
			Begin_Production_Anim(through_roof);
		}

		// A soldier that warps already has the rally point as its destination and goes straight to it (0x444CCB). An order to
		// the exit cell would take the rally point's place.
		bool const warps_to_rally = base->TClass->IsTeleporter && ((FootClass *)base)->NavCom != NULL;
		if (((FootClass *)base)->NavCom != NULL && !warps_to_rally) {
			base->ArchiveTarget = ((FootClass *)base)->NavCom;
		}

		// A jump-jet infantry gets no walk to the exit cell, so its jump-jet locomotor takes over at once (BuildingClass::KickOutUnit, 0x443C60).
		InfantryClass * flying_jumpjet = NULL;
		if (base->Fetch_RTTI() == RTTI_INFANTRY && ((InfantryClass *)base)->Class->IsJumpJet) {
			flying_jumpjet = (InfantryClass *)base;
		}

		base->Assign_Mission(MISSION_MOVE);
		if (flying_jumpjet == NULL && !warps_to_rally) {
			base->Assign_Destination(&Map[exitcell]);
		}

		/*
		 * When the computer produces infantry, it has the infantry guard
		 * an area around the spot it should head to. A soldier out of a
		 * hospital guards the area too, whoever owns it (0x444D20).
		 */
		if (!House->Is_Human_Player() || Class->IsHospital) {
			Send_Computer_Unit_To_Guard(base);
		}

		/*
		**	Establish radio contact so unload coordination can occur. This
		**	radio contact should always succeed.
		*/
		if (Transmit_Message(RADIO_HELLO, base) == RADIO_ROGER) {
			Transmit_Message(RADIO_UNLOAD);
			if (flying_jumpjet != NULL) {
				flying_jumpjet->Transmit_Message(RADIO_OVER_OUT);
			}
		}
		return(2);
	}
	return(0);
}


/// <summary>
/// Puts a harvester leaving this refinery south of it and has it harvest, or scatters a soldier. Returns 0
/// whether or not the object left.
/// </summary>
int BuildingClass::Exit_Refinery(TechnoClass * base)
{
	Cell cell;

	/*
	 * A unit exits a refinery to the south west corner and heads off to
	 * harvest. Infantry just scatters out.
	 */
	if (base->Fetch_RTTI() == RTTI_UNIT) {

		cell = Adjacent_Cell(Center_Coord().As_Cell(), FACING_SW);

		ScenarioInitScope scenario_init;
		if (base->Unlimbo(Coord(Adjacent_Cell(cell, FACING_S), 0), DIR_SW)) {
			base->PrimaryFacing.Set(DirType(DIR_S));
			base->Assign_Mission(MISSION_HARVEST);
		}

	} else {
		base->Scatter(COORD_NONE, true, false);
		return(0);
	}
	return(0);
}


/// <summary>
/// Fetches where an object leaving this structure for the exit cell is put: the structure's edge cell next to the
/// exit cell, or the door of a GDI, Nod or Yuri barracks when the exit cell is the one in front of that door.
/// </summary>
Coord BuildingClass::Door_Coord(Cell const & exitcell) const
{
	Cell const cell = Get_Cell();
	Cell to = exitcell;
	if (to.X >= cell.X + Class->Width()) {
		to.X -= 1;
	} else if (to.X < cell.X) {
		to.X += 1;
	}
	if (to.Y >= cell.Y + Class->Height()) {
		to.Y -= 1;
	} else if (to.Y < cell.Y) {
		to.Y += 1;
	}

	Coord exitcoord = Coord(to, 0);
	if (Class->PhobosKeys.BarracksExitCell || (Class->IsGDIBarracks && exitcell.X == cell.X + 1 && exitcell.Y == cell.Y + 2) ||
			(Class->IsNODBarracks && exitcell.X == cell.X + 2 && exitcell.Y == cell.Y + 2) ||
			(Class->IsYuriBarracks && exitcell.X == cell.X + 2 && exitcell.Y == cell.Y + 1)) {
		exitcoord = exitcoord + Class->ExitCoordinate;
	}
	return(exitcoord);
}


/// <summary>
/// Removes a base node whose structure found no place, when it may not be tried again. An upgrade's node goes at once
/// when it is the node the house builds next (BuildingClass::KickOutUnit, 0x443C60, with the house's node choice at
/// 0x42EB50). Any other node goes once its searches have failed AIPlacementSearchFailures times, outside campaign games.
/// </summary>
void BuildingClass::Drop_Unplaceable_Node(BaseNodeClass & node)
{
	BaseClass & base = House->Base;
	if (Session.Type == GAME_NORMAL) {
		House->Count_Failed_Node(node);
	} else {
		node.SearchFailures++;
	}
	bool const hostless_upgrade = !BuildingTypes[node.Type]->PowersUpBuilding.empty() && House->Next_Buildable_Node() == &node;
	bool const out_of_tries = Session.Type != GAME_NORMAL && Rule->AIPlacementSearchFailures > 0 && node.SearchFailures >= Rule->AIPlacementSearchFailures;
	if (hostless_upgrade || out_of_tries) {
		if (HouseClass::TraceBuilding) {
			DebugString("BUILDTRACE frame %d house %s drops %s node %d after %d failed searches\n", Frame, House->Class->Name(),
				BuildingTypes[node.Type]->Name(), base.Nodes.ID(&node), node.SearchFailures);
		}
		base.Nodes.Delete_Index(base.Nodes.ID(&node));
	}
}


/// <summary>
/// Writes, for the buildtrace test step, what stands on the foundation of a structure that is blocked, with the cells of
/// the house's construction yard and of the spot where a base without a center places a structure.
/// </summary>
static void Trace_Blocked_Placement(HouseClass const & house, BuildingTypeClass const & type, Cell const & cell)
{
	Cell const yard = house.ConYards.Count() > 0 ? house.ConYards[0]->PositionCoord.As_Cell() : CELL_NONE;
	Cell const start = house.Starting_Cell_Or_Default();
	DebugString("BUILDTRACE frame %d house %s cannot place %s at %d,%d (yard %d,%d start cell %d,%d)\n", Frame, house.Class->Name(), type.Name(),
		cell.X, cell.Y, yard.X, yard.Y, start.X, start.Y);
	for (Cell const * offset = type.Occupy_List(true); *offset != REFRESH_EOL; offset++) {
		CellClass & spot = Map[cell + *offset];
		ObjectClass const * object = spot.Cell_Occupier();
		if (object != NULL || spot.Overlay != OVERLAY_NONE || spot.Land_Type() != LAND_CLEAR) {
			HouseClass const * owner = object != NULL ? object->Owner_HouseClass() : NULL;
			DebugString("BUILDTRACE   cell %d,%d land %d overlay %d holds %s of %s\n", spot.CellID.X, spot.CellID.Y, (int)spot.Land_Type(), (int)spot.Overlay,
				object != NULL ? object->Class_Of()->Name() : "nothing", owner != NULL ? owner->Class->Name() : "nobody");
		}
	}
}


/// <summary>
/// Sends the house's idle soldiers and vehicles off the place where a structure should go, to the nearest free cell
/// outside it. The scatter that Flush_For_Placement orders moves each by one cell, often to another cell of the same
/// place. The Improved and the advanced computer player do this.
/// </summary>
static void Send_Troops_Off_Site(HouseClass const & house, BuildingTypeClass const & type, Cell const & site)
{
	constexpr int REACH = 6;
	Rect const place(site.X, site.Y, type.Width(), type.Height());
	auto is_on_place = [&](Cell const & cell) {
		return(place.Is_Point_Within(Point2D(cell.X, cell.Y)));
	};
	for (Cell const * offset = type.Occupy_List(true); *offset != REFRESH_EOL; offset++) {
		for (ObjectClass * object = Map[site + *offset].Cell_Occupier(); object != NULL; object = object->Next) {
			FootClass * const foot = object->As_FootClass();
			if (foot == NULL || foot->House != &house || foot->IsTethered) {
				continue;
			}
			// One on its way to a cell elsewhere leaves by itself.
			bool const stays = foot->NavCom == NULL || is_on_place(foot->NavCom->Center_Coord().As_Cell());
			Cell const here = foot->Get_Cell();
			for (int ring = 1; stays && ring <= REACH; ring++) {
				Cell way_out = CELL_NONE;
				for (int y = -ring; y <= ring && way_out == CELL_NONE; y++) {
					int const step = std::abs(y) == ring ? 1 : 2 * ring;
					for (int x = -ring; x <= ring && way_out == CELL_NONE; x += step) {
						Cell const cell(here.X + x, here.Y + y);
						bool const outside = Map.In_Radar(cell) && !is_on_place(cell);
						if (outside && Map[cell].Cell_Occupier() == NULL && foot->Can_Enter_Cell(&Map[cell]) == MOVE_OK && foot->Is_In_Same_Zone(Map[cell].Cell_Coord())) {
							way_out = cell;
						}
					}
				}
				if (way_out != CELL_NONE) {
					foot->Assign_Mission(MISSION_MOVE);
					foot->Assign_Destination(&Map[way_out]);
					break;
				}
			}
		}
	}
}


static bool Is_Beside_Walled_Structure(Cell const & cell)
{
	for (FacingType face = FACING_FIRST; face < FACING_COUNT; face++) {
		BuildingClass const * const neighbour = Map[cell].Adjacent_Cell(face).Cell_Building();
		if (neighbour != NULL && neighbour->Class->ProtectWithWall) {
			return(true);
		}
	}
	return(false);
}


/// <summary>
/// Places a structure that a computer house built, where its base plan or placement search puts it. A human player
/// places their own structures, so this returns 0 for them.
/// </summary>
/// <returns>2 when the structure was placed, 1 when the place is blocked for now, 0 when it could not be placed.</returns>
int BuildingClass::Exit_Structure(TechnoClass * base)
{
	if (House->Is_Human_Player()) {
		return(0);
	}

	House->Update_Production_Mode(RTTI_BUILDING);
	House->BuildStructure = STRUCT_NONE;

	/*
	**	Find the next available spot to place this newly created building. If the
	**	building could be placed at the desired location, fine. If not, then this
	**	routine will return failure. The calling routine will probably abandon this
	**	building in preference to building another.
	*/
	BuildingClass * building = (BuildingClass *)base;
	BaseNodeClass * node = House->Node_For_Structure(building->Class->HeapID);
	Coord placementcoord(0, 0, 0);
	BuildingTypeClass * buildingtype = building->Class;

	// The search reports cell 0,0 when it finds no place.
	auto search_for_place = [&]() {
		Cell found = House->Where_To_Place_Building(buildingtype, HouseClass::Base_Cell_Weight_By_Distance, -1);
		return(found == Cell(0, 0) ? COORD_NONE : Coord(found));
	};

	if (node != NULL && node->CellID != Cell(0, 0)) {

		if (!buildingtype->PowersUpBuilding.empty() || House->Can_Build_Here(buildingtype, node->CellID)) {
			placementcoord = Coord(node->CellID);
		} else {

			/*
			**	Find a suitable new spot to place.
			*/
			placementcoord = search_for_place();
			if (placementcoord != COORD_NONE) {
				node->CellID = placementcoord.As_Cell();
			}
		}

	} else {

		if (buildingtype->PowersUpBuilding.empty()) {
			placementcoord = search_for_place();
		} else {
			Cell const cell = House->Where_To_Place_Upgrade(buildingtype);
			if (cell != CELL_NONE) {
				placementcoord = Coord(cell);
			}
		}

		if (node != NULL && placementcoord != COORD_NONE) {
			node->CellID = placementcoord.As_Cell();
		}
	}

	if (placementcoord == COORD_NONE) {
		if (HouseClass::TraceBuilding) {
			DebugString("BUILDTRACE frame %d house %s finds no place for %s (node %s)\n", Frame, House->Class->Name(), buildingtype->Name(),
				node != NULL ? "yes" : "no");
		}
		if (node != NULL) {
			Drop_Unplaceable_Node(*node);
		}
		return(0);
	}

	if (HouseClass::TraceBuilding) {
		DebugString("BUILDTRACE frame %d house %s places %s at %d,%d (node %s)\n", Frame, House->Class->Name(), buildingtype->Name(),
			placementcoord.As_Cell().X, placementcoord.As_Cell().Y, node != NULL ? "yes" : "no");
	}

	// AIForbidConYard (Phobos) lets no computer player put down a construction yard.
	if (Rule->PhobosKeys.IsAIForbidConYard && buildingtype->IsConstructionYard) {
		AUTOTEST_LOG("no yard for %s frame %d\n", House->Class->Name(), Frame);
		if (node != NULL) {
			node->Placed = true;
			node->Attempts = 0;
		}
		return(0);
	}

	Cell cellnum = placementcoord.As_Cell();
	int blockage = buildingtype->Flush_For_Placement(cellnum, House);

	// AICleanWallNode (Phobos) gives up a wall with no ProtectWithWall structure beside it.
	if (Rule->PhobosKeys.IsAICleanWallNode && buildingtype->IsWall && !Is_Beside_Walled_Structure(cellnum)) {
		AUTOTEST_LOG("wall of %s at %d,%d given up frame %d\n", House->Class->Name(), (int)cellnum.X, (int)cellnum.Y, Frame);
		blockage = 2;
	}

	// A unit about to drive onto the place has reserved a cell there. The advanced computer player waits for it, as the finished structure would be lost.
	bool const can_wait = House->Is_Advanced_AI() && node != NULL && buildingtype->PowersUpBuilding.empty();
	if (blockage == 0 && can_wait && building->Can_Enter_Cell(&Map[cellnum], FACING_NONE) != MOVE_OK) {
		blockage = 1;
	}
	if (HouseClass::TraceBuilding && blockage != 0) {
		Trace_Blocked_Placement(*House, *buildingtype, cellnum);
	}
	switch (blockage) {

		default:
			return(0);

		case 1:
			/*
			**	A temporary blockage counts against the node. Outside campaign games, a node that
			**	fails too often is dropped, as BuildingClass::KickOutUnit (0x443C60) does.
			*/
			if (House->Is_Improved_AI()) {
				Send_Troops_Off_Site(*House, *buildingtype, cellnum);
			}
			if (node != NULL) {
				node->Attempts++;
				if (Session.Type != GAME_NORMAL && node->Attempts > Rule->MaximumBuildingPlacementFailures) {
					House->Base.Nodes.Delete_Index(House->Base.Nodes.ID(node));
				}
			}
			return(1);

		case 0:
			if (base->Unlimbo(placementcoord)) {
				if (node != NULL) {
					node->Placed = true;
					if (Session.Type == GAME_NORMAL) {
						node->SearchFailures = 0;
					}
					if (building->Class->HeapID == House->BuildStructure) {
						House->BuildStructure = STRUCT_NONE;
					}
				}

				if (base->CurrentMission == MISSION_NONE && base->MissionQueue == MISSION_CONSTRUCTION) {
					base->Commence();
				}

				/*
				**	A wall piece joins the walls of its owner in line with it, as the player's wall does: each
				**	gap of up to the wall's guard range in cells is filled at once (MapClass::BuildingToWall,
				**	0x588750, called by BuildingClass::KickOutUnit). The ring of a base plan is so built from
				**	a few pieces.
				*/
				if (buildingtype->ToOverlay != NULL && buildingtype->ToOverlay->IsWall && !buildingtype->IsFirestormWall) {
					Map.Place_Wall(placementcoord.As_Cell(), House, buildingtype);
				}

				/*
				 * When a wall tower is placed, the next base defense node is
				 * moved to the spot the tower actually appeared at.
				 */
				if (building->Class == Rule->WallTower) {
					int index = House->Base.Nodes.ID(node) + 1;
					int count = House->Base.Nodes.Count();
					for (; index < count; index++) {
						if (House->Base.Nodes[index].Type >= STRUCT_FIRST && BuildingTypes[House->Base.Nodes[index].Type]->IsBaseDefense) {
							House->Base.Nodes[index].CellID = base->Get_Coord().As_Cell();
							break;
						}
					}
				}
				return(2);
			}
			// fall through

		case 2: {
			if (node == NULL) {
				return(0);
			}
			int index = House->Base.Nodes.ID(node);

			BuildingTypeClass * nodetype = BuildingTypes[node->Type];
			if (!nodetype->IsWall && !nodetype->IsGate) {
				Cell placecell = placementcoord.As_Cell();
				for (int i = 0; i < House->Base.Nodes.Count(); i++) {
					if (House->Base.Nodes[i].CellID == placecell) {
						House->Base.Nodes[i].CellID = Cell(0, 0);
					}
				}
				House->Count_Failed_Node(*node);
				return(0);
			}
			House->Base.Nodes.Delete_Index(index);
			break;
		}
	}
	return(0);
}


/***********************************************************************************************
 * BuildingClass::Update_Buildables -- Informs sidebar of additional construction options.     *
 *                                                                                             *
 *    This routine will tell the sidebar of objects that can be built. The function is called  *
 *    whenever a building matures.                                                             *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   11/11/1994 JLB : Created.                                                                 *
 *   12/23/1994 JLB : Only updates for PLAYER buildings.                                       *
 *=============================================================================================*/
void BuildingClass::Update_Buildables(void)
{
	if (House == PlayerPtr && !IsInLimbo && DiscoveredBy[PlayerPtr] && IsOn) {

		// This must match the test the sidebar sweep removes cameos by, or the two would add and
		// remove a cameo in turn. Can_Build's -1 means a type at its build limit, which stays.
		// Asking this factory first usually saves scanning every building.
		auto should_be_on_sidebar = [this](ObjectTypeClass const * type) {
			return(PlayerPtr->Can_Build(type, false, true) != 0
				&& (type->Can_Be_Built_At(this, false, false, PlayerPtr) || type->Who_Can_Build_Me(true, false, false, PlayerPtr) != NULL));
		};

		switch (Class->ToBuild) {
			StructType i;
			UnitType u;
			InfantryType f;
			AircraftType a;

			case RTTI_BUILDINGTYPE:
				for (i = STRUCT_FIRST; i < BuildingTypes.Count(); i++) {
					if (should_be_on_sidebar(BuildingTypes[i])) {
						Map.Add(RTTI_BUILDINGTYPE, i);
					}
				}
				break;

			case RTTI_UNITTYPE:
				for (u = UNIT_FIRST; u < UnitTypes.Count(); u++) {
					if (should_be_on_sidebar(UnitTypes[u])) {
						Map.Add(RTTI_UNITTYPE, u);
					}
				}
				break;

			case RTTI_INFANTRYTYPE:
				for (f = INFANTRY_FIRST; f < InfantryTypes.Count(); f++) {
					if (should_be_on_sidebar(InfantryTypes[f])) {
						Map.Add(RTTI_INFANTRYTYPE, f);
					}
				}
				break;

			case RTTI_AIRCRAFTTYPE:
				for (a = AIRCRAFT_FIRST; a < AircraftTypes.Count(); a++) {
					if (should_be_on_sidebar(AircraftTypes[a])) {
						Map.Add(RTTI_AIRCRAFTTYPE, a);
					}
				}
				break;

			default:
				break;
		}
	}
}


/***********************************************************************************************
 * BuildingClass::Limbo -- Handles power adjustment as building goes into limbo.               *
 *                                                                                             *
 *    This routine will handle the power adjustments for the associated house when the         *
 *    building goes into limbo. This means that its power drain or production is subtracted    *
 *    from the house accumulated totals.                                                       *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  bool; Was the building limboed?                                                    *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   12/24/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
bool BuildingClass::Limbo(void)
{
	Coord coord = PositionCoord;
	bool threatnode = false;
	bool res = false;
	Cell cell = coord;
	int i;

	if (!IsInLimbo) {

		End_Radar_Reveal();
		Remove_Damage_Fires();
		IsRequiresDamageFires = false;
		Update_Powered_Unit_Source(false);

		if (Class->IsLaserFencePost) {
			Update_Laser_Fence_Connections(false);
		}

		if (IsGeneratingGap) {
			Destroy_Gap();
		}

		if (!ScenarioInit) {
			if (Class->IsSensorArray) {
				Disable_Sensor_Array();
			}
			if (Class->IsDetectDisguise) {
				Disguise_Detector(false);
			}
			if (Extends_Base_Area()) {
				Release_Base_Area();
			}
		}

		for (i = 0; i < BUILDING_UPGRADE_MAX; i++) {
			if (Upgrades[i] != NULL && Upgrades[i]->IsThreatRatingNode) {
				threatnode = true;
				break;
			}
		}

		if (!GameActive) {
			res = true;
		}

		if (!res) {
			/*
			 * A wall tower that is removed from the map will cause the wall
			 * segments next to it to recalculate their connection state.
			 */
			if (Class == Rule->WallTower) {
				for (i = 0; i < FACING_COUNT; i += FACING_COUNT / 4) {
					Cell c = Adjacent_Cell(cell, (FacingType)i);
					CellClass * cptr = &Map[c];
					cptr->Wall_Update(false);
					if (cptr->Overlay != OVERLAY_NONE && OverlayTypes[cptr->Overlay]->IsWall && cptr->OverlayData < OVERLAYDATA_WALL_DAMAGE_STAGE) {
						cptr->Reduce_Wall(200);
					}
				}
			}

			/*
			 * Gates update the wall segments that they were connected to.
			 */
			if (Class->Is_East_West_Gate()) {
				Map[Cell(cell - Cell(1, 0))].Wall_Update(false);
				Map[Cell(cell + Cell(3, 0))].Wall_Update(false);
			}

			if (Class->Is_North_South_Gate()) {
				Map[Cell(cell - Cell(0, 1))].Wall_Update(false);
				Map[Cell(cell + Cell(0, 3))].Wall_Update(false);
			}

			if (Class->ToTile == NULL) {
				int w = Class->Width();
				int h = Class->Height();
				Cell position = PositionCell;

				for (int y = 0; y < h + 2; y++) {
					for (int x = 0; x < w + 2; x++) {
						CellClass *cptr = &Map[(position - Cell(1, 1)) + Cell(x, y)];
						cptr->AdjacentObjectCount--;
					}
				}
			}

			if (TacticalMap != NULL) {
				TacticalMap->Register_Dirty_Area(Get_Render_Rect());
			}

			if (BuildingLight != NULL) {
				BuildingLight->Delete_Me();
			}

			/*
			**	Update the total factory type, assuming this building has a factory.
			*/
			House->Active_Remove(this);
			House->IsRecalcNeeded = true;
			House->Recalc_Center();

			/*
			**	Update the power status of the owner's house.
			*/
			if (House == PlayerPtr) {
				Map.PowerClass::IsToRedraw = true;
				Map.Flag_To_Redraw();
			}

			House->Invalidate_Base_Node_Position(this);
		}
	}

	if (!res) {
		res = BASECLASS::Limbo();
		if (res) {
			Update_Obstacle(*this, true);
		}

		if (threatnode) {
			House->Activate_Threat_Node();
		}

		/*
		 * Firestorm wall sections next to this one update their connection
		 * state to reflect the new gap.
		 */
		if (Class->IsFirestormWall) {
			CellClass * cptr = &Map[cell];
			for (i = 0; i < FACING_COUNT; i += FACING_COUNT / 4) {
				BuildingClass * building = cptr->Adjacent_Cell((FacingType)i).Cell_Building();
				if (building != NULL && building->Class->IsFirestormWall) {
					building->Update_FS_Wall_State();
				}
			}
		}

		House->Update_Factories(Class->ToBuild, Class->IsNaval);

		if (Class == Rule->GDIFirestormGenerator) {
			House->Lost_Firestorm_Generator();
		}
	}

	if (Class->IsLaserFencePost && !ScenarioInit) {
		LaserFenceFrame = 0;
	}

	return(res);
}


/***********************************************************************************************
 * BuildingClass::Turret_Facing -- Fetches the turret facing for this building.                *
 *                                                                                             *
 *    This will return the turret facing for this building. Some buildings don't have a        *
 *    visual turret (e.g., pillbox) so they return a turret facing that always faces their     *
 *    current target.                                                                          *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns with the current facing of the turret.                                     *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/29/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
DirType BuildingClass::Turret_Facing(void) const
{
	if (!Is_Turret_Equipped() && TarCom != NULL) {
		return(::Direction(Center_Coord(), TarCom->Center_Coord()));
	}
	return(PrimaryFacing.Current());
}


/***********************************************************************************************
 * BuildingClass::Greatest_Threat -- Searches for target that building can fire upon.          *
 *                                                                                             *
 *    This routine intercepts the Greatest_Threat function so that it can add the ability      *
 *    to search for ground targets, if this isn't a SAM site.                                  *
 *                                                                                             *
 * INPUT:   threat   -- The base threat control value. Typically, it might be THREAT_RANGE     *
 *                      or THREAT_NORMAL.                                                      *
 *                                                                                             *
 * OUTPUT:  Returns with a suitable target. If none could be found, then TARGET_NONE is        *
 *          returned instead.                                                                  *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   01/01/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
AbstractClass * BuildingClass::Greatest_Threat(ThreatType threat, Coord const & coord, bool onlyenemy) const
{
	PerfScope threat_scope(PERF_FRAME_THREAT);
	threat = ThreatType(threat | Weapon_Threats());
	if (House->Is_Human_Player()) {
		threat = ThreatType(threat & ~THREAT_BUILDINGS);
	}
	threat = ThreatType(threat | THREAT_RANGE);

//	if (Class->PrimaryWeapon != NULL) {
//		if (Class->PrimaryWeapon->Bullet->IsAntiAircraft) {
//			threat = threat | THREAT_AIR;
//		}
//		if (Class->PrimaryWeapon->Bullet->IsAntiGround) {
//			threat = threat | THREAT_BUILDINGS|THREAT_INFANTRY|THREAT_BOATS|THREAT_VEHICLES;
//		}
//		threat = threat | THREAT_RANGE;
//	}
	return(BASECLASS::Greatest_Threat(threat, coord, onlyenemy));
}


/// <summary>
/// Stands a new aircraft on this structure's cell, guarding and not in radio contact. Nothing
/// is refunded on failure.
/// </summary>
/// <returns>The aircraft, or null if it could not be created or placed.</returns>
AircraftClass * BuildingClass::Place_Free_Aircraft(AircraftTypeClass const * type)
{
	ScenarioInitScope scenario_init;

	AircraftClass * air = new AircraftClass(type, House);
	if (air != NULL) {
		air->HeightAGL = 0;
		if (air->Unlimbo(Center_Coord(), air->Pose_Dir())) {
			air->Assign_Mission(MISSION_GUARD);
		} else {
			delete air;
			air = NULL;
		}
	}

	return(air);
}


/// <summary>
/// Puts a free aircraft in radio contact with this pad and tethers it. At a structure with
/// several docks the aircraft then stands on the dock it took.
/// </summary>
void BuildingClass::Dock_Free_Aircraft(AircraftClass * air)
{
	if (air->Transmit_Message(RADIO_HELLO, this) == RADIO_ROGER) {
		Transmit_Message(RADIO_TETHER, air);
		if (Class->NumberOfDocks > 1) {
			air->Mark(MARK_UP);
			air->PositionCoord = Docking_Coord_For(air);
			air->Mark(MARK_DOWN);
		}
	}
}


/// <summary>
/// Gives the house this structure's FreeUnit, refunding it if it cannot be placed. The caller
/// decides whether the house has earned it.
/// </summary>
void BuildingClass::Place_Free_Unit(void)
{
	TechnoTypeClass const * type = Class->FreeUnit;

	if (type->Fetch_RTTI() == RTTI_AIRCRAFTTYPE) {
		AircraftClass * air = Place_Free_Aircraft(static_cast<AircraftTypeClass const *>(type));
		if (air == NULL) {
			House->Refund_Money(type->Refund(House, true));
			return;
		}

		// Only a pad holds the aircraft; another structure keeps its radio for what it docks.
		if (Class->IsHelipad || Class->IsHoverPad) {
			Dock_Free_Aircraft(air);
		}
		return;
	}

	Cell cell = Adjacent_Cell(Center_Coord().As_Cell(), DIR_S);

	bool placed = false;
	bool harvests = false;
	FootClass * object = NULL;
	if (type->Fetch_RTTI() == RTTI_INFANTRYTYPE) {
		object = new InfantryClass(static_cast<InfantryTypeClass const *>(type), House);
	} else {
		UnitTypeClass const * unittype = static_cast<UnitTypeClass const *>(type);
		harvests = unittype->IsToHarvest || unittype->IsToVeinHarvest;
		object = new UnitClass(unittype, House);
	}

	if (object != NULL) {

		/*
		**	Try to place down the object. If it could not be placed, then try
		**	to place it in a nearby location.
		*/
		if (!object->Unlimbo(cell, DIR_W)) {
			cell = Map.Nearby_Location(PositionCoord.As_Cell(), type->Speed, Map.Get_Cell_Zone(PositionCoord.As_Cell(), type->MZone), type->MZone, false, Point2D(1,1), true, true, false, false);

			if (cell == CELL_NONE || !object->Unlimbo(cell, DIR_SW)) {
				Cell newcell = Map.Nearby_Location(PositionCoord.As_Cell(), type->Speed, Map.Get_Cell_Zone(PositionCoord.As_Cell(), type->MZone), type->MZone, false, Point2D(1,1), false, true, false, false);

				/*
				**	If the object could still not be placed, then refund the money
				**	to the owner and then bail.
				*/
				if (newcell == CELL_NONE || !object->Unlimbo(newcell, DIR_SW)) {
					House->Refund_Money(type->Refund(House, true));
					delete object;
				} else {
					placed = true;
				}
			} else {
				placed = true;
			}
		} else {
			placed = true;
		}

		if (placed) {
			if (harvests) {
				object->Assign_Mission(MISSION_HARVEST);
			} else {
				object->Enter_Idle_Mode(true);
			}
			object->Commence();
		}
	} else {

		/*
		**	If the object could not be created in the first place, then give
		**	the full refund price to the owning player.
		*/
		House->Refund_Money(type->Refund(House, true));
	}
}


/***********************************************************************************************
 * BuildingClass::Grand_Opening -- Handles construction completed special operations.          *
 *                                                                                             *
 *    This routine is called when construction has finished. Typically, this enables           *
 *    new production options for factories.                                                    *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   01/08/1995 JLB : Created.                                                                 *
 *   06/13/1995 JLB : Added helipad.                                                           *
 *=============================================================================================*/
void BuildingClass::Grand_Opening(bool captured)
{
	if (!HasOpened || captured) {
		if (!HasOpened) {
			Begin_Opening_Anims(Is_Damaged_Art(), 0, true);

			// A structure that needs power starts without its power animations; the first update that finds it in service gives them back.
			if (Class->IsPowered && Class->Drain > 0) {
				Power_Anims_Off();
			}

			if (Is_Turret_Equipped() || Class->IsHasChargeAnim) {
				if (!Class->IsTurretAnimAVoxel) {
					if (TurretIndex != -1 && !Class->IsHasChargeAnim) {
						int idx = TurretIndex;
						TurretIndex = -1;
						Set_Turret_Index(idx);
					} else {
						if (IsCharged || IsCharging || !Class->IsTurretAnimExclusive) {
							Begin_Anim(BANIM_TURRET, Is_Damaged_Art());
						}
						if (Class->IsTurretAnimExclusive && (IsCharged || IsCharging)) {
							End_Anim(BANIM_ACTIVE_TWO);
						}
					}
					Set_Turret_Frame();
				}
			}
			if (Class->LightIntensity) {
				if (LightSource == NULL) {
					LightSource = new LightSourceClass(Center_Coord(), Class->LightVisibility, Class->LightIntensity, Class->LightRedTint, Class->LightGreenTint, Class->LightBlueTint);
				}
				LightSource->Enable();
			}
			if (Class->IsLaserFencePost) {
				Toggle_Laser_Fence_Post(false);
			}
			if (Class->IsSensorArray) {
				Enable_Sensor_Array();
			}
			if (Class->IsDetectDisguise && Is_Powered_On()) {
				Disguise_Detector(true);
			}
			// A mobile war factory takes the primary when it opens; a placement that already made it primary keeps it.
			if (Class->IsMobileWar && !IsLeader) {
				Toggle_Primary();
			}
			IsReadyToCommence = true;
		}

		// The budget test reads HasOpened, so it must run before it is set below.
		if (!HasOpened || (captured && Class->IsProduceCashResetOnCapture)) {
			ProduceCashRemaining = (Class->ProduceCashBudget > 0) ? Class->ProduceCashBudget : -1;
		}
		ProduceCashTimer = Class->ProduceCashDelay;

		House->IsRecalcNeeded = true;

		HasOpened = true;

		/*
		**	Adjust the owning house according to the power, drain, and Tiberium capacity that
		**	this building has.
		*/
		House->RecalcPower = true;
		House->RecalcRadar = true;

		House->IsRecalcNeeded = true;

		/*	SPECIAL CASE:
		**	Tiberium Refineries get a free harvester. Add a harvester to the
		**	reinforcement list at this time.
		*/
		if (Class->FreeUnit != NULL && !ScenarioInit && !captured && !Debug_Map) {
			Place_Free_Unit();
		}

		// A structure priced without the pad aircraft gets none, even when its own could not be placed.
		bool const gives_aircraft = Class->FreeUnit != NULL && Class->FreeUnit->Fetch_RTTI() == RTTI_AIRCRAFTTYPE;
		if (!Rule->IsSeparate && Class->IsHoverPad && !captured && Rule->PadAircraft.Count() > 0 && !gives_aircraft) {
			AircraftClass * air = Place_Free_Aircraft(Rule->PadAircraft[0]);
			if (air != NULL) {
				Dock_Free_Aircraft(air);
			}
		}

		// Outside a campaign, an enemy superweapon structure is announced (BuildingClass::Place, 0x445F80).
		SuperWeaponType const super = Fetch_First_Super_Weapon();
		if (Session.Type != GAME_NORMAL && super != SUPER_NONE && PlayerPtr != NULL && !House->Is_Player_Control() && !House->Is_Ally(PlayerPtr)) {
			SuperWeaponKeys const & announce = SuperWeaponTypes[super]->Keys;
			if (!announce.EvaDetected.empty()) {
				// EVA.Detected names the line to play, and "none" plays nothing.
				if (!SuperRules::Same(announce.EvaDetected, "none")) {
					Speak_Eva(announce.EvaDetected.c_str());
				}
			} else {
				switch (SuperWeaponTypes[super]->Type) {
					case SUPER_MULTI_MISSILE: Speak_Eva("EVA_NuclearSiloDetected"); break;
					case SUPER_IRON_CURTAIN: Speak_Eva("EVA_IronCurtainDetected"); break;
					case SUPER_LIGHTNING_STORM: Speak_Eva("EVA_WeatherDeviceReady"); break;
					case SUPER_CHRONOSPHERE: Speak_Eva("EVA_ChronosphereDetected"); break;
					case SUPER_PSYCHIC_DOMINATOR: Speak_Eva("EVA_PsychicDominatorDetected"); break;
					case SUPER_GENETIC_CONVERTER: Speak_Eva("EVA_GeneticMutatorDetected"); break;
					default: break;
				}
			}
			if (!announce.MessageDetected.empty() && !SuperRules::Same(announce.MessageDetected, "none")) {
				std::string const text = Fetch_String_UTF8(announce.MessageDetected.c_str());
				Session.Messages.Add_Message(NULL, 0, text.c_str(), announce.Message_Scheme(House), TextPrintType(TPF_USE_GRAD_PAL | TPF_FULLSHADOW | TPF_6PT_GRAD), TICKS_PER_SECOND * 10);
			}
		}
	}
}


/***********************************************************************************************
 * BuildingClass::Repair -- Initiates or terminates the repair process.                        *
 *                                                                                             *
 *    This routine will start, stop, or toggle the repair process. When a building repairs, it *
 *    occurs incrementally over time.                                                          *
 *                                                                                             *
 * INPUT:   control  -- Determines how to control the repair process.                          *
 *                      0: Turns repair process off (if it was on).                            *
 *                      1: Turns repair process on (if it was off).                            *
 *                      -1:Toggles repair process to other state.                              *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   01/08/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
void BuildingClass::Repair(int control)
{
	switch (control) {
		case -1:
			IsRepairing = (IsRepairing == false);
			break;

		case 1:
			if (IsRepairing) return;
			IsRepairing = true;
			break;

		case 0:
			if (!IsRepairing) return;
			IsRepairing = false;
			break;

		default:
			break;
	}

	/*
	**	At this point, we know that the repair state has changed. Perform
	**	appropriate action.
	*/
	VocType soundid = VOC_NONE;
	if (IsRepairing) {
		if (Strength == Class->MaxStrength) {
			soundid = Rule->ScoldSound;
		} else {
			soundid = Rule->GenericClick;
			if (House->Is_Player_Control()) {
				Clicked_As_Target();
				Speak(VOX_REPAIRING);
			}
			IsWrenchVisible = true;
		}
	} else {
		soundid = Rule->GenericClick;
	}
	if (House->Is_Player_Control()) {
		Sound_Effect(soundid, PositionCoord);
	}
}


/***********************************************************************************************
 * BuildingClass::Sell_Back -- Controls the sell back (demolish) operation.                    *
 *                                                                                             *
 *    This routine will initiate or stop the sell back process for a building. It is called    *
 *    when the player clicks on a building when the sell mode is active.                       *
 *                                                                                             *
 * INPUT:   control  -- The action to perform. 0 = turn deconstruction off, 1 = deconstruct,   *
 *                      -1 = toggle deconstruction state.                                      *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/25/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
void BuildingClass::Sell_Back(int control)
{
	if (HasBuildupData) {
		bool decon = false;
		switch (control) {
			case -1:
				decon = (Mission != MISSION_DECONSTRUCTION);
				break;

			case 1:
				if (Mission == MISSION_DECONSTRUCTION) return;
				if (IsGoingToBlow) return;
				decon = true;
				break;

			case 0:
				if (Mission != MISSION_DECONSTRUCTION) return;
				decon = false;
				break;

			default:
				break;
		}

		/*
		**	At this point, we know that the repair state has changed. Perform
		**	appropriate action.
		*/
		if (decon) {
			if (Bomb_Goes_Off_On_Sale()) {
				Detonate_Bomb();
				if (!IsActive) {
					return;
				}
			}
			Assign_Mission(MISSION_DECONSTRUCTION);
			Commence();
			//if (House->Is_Player_Control()) {
			//	Clicked_As_Target(PlayerPtr->Class->House);
			//}
		}
		if (House->Is_Player_Control()) {
			Sound_Effect(Rule->GenericClick);
		}
	} else {
		if (Class->IsEngineFirestormWall) {
			/// The results of these two calls are discarded.
			Class->Cost_Of(House);
			House->Is_Human_Player();
			//
			Limbo();
			Delete_Me();
		}
	}
}


/// <summary>
/// Starts the computer's sale of this structure, as BuildingClass::AssignPlanningPath (0x447110)
/// does with its sell argument. A structure with no build-up animation is not sold, except that a
/// Firestorm wall is removed. A structure already selling, or with a C4 charge applied, is left alone.
/// </summary>
void BuildingClass::Assign_Planning_Path(void)
{
	if (!HasBuildupData) {
		if (Class->IsEngineFirestormWall) {
			Class->Cost_Of(House);
			Limbo();
			Delete_Me();
		}
		return;
	}

	if (Mission == MISSION_DECONSTRUCTION || IsC4Applied) {
		return;
	}

	if (Bomb_Goes_Off_On_Sale()) {
		Detonate_Bomb();
		if (!IsActive) {
			return;
		}
	}
	Assign_Mission(MISSION_DECONSTRUCTION);
	Commence();
	if (House->Is_Player_Control()) {
		Sound_Effect(Rule->GenericClick);
	}
}


/***********************************************************************************************
 * BuildingClass::What_Action -- Determines action to perform if click on specified object.    *
 *                                                                                             *
 *    This routine will determine what action to perform if the mouse was clicked on the       *
 *    object specified. This determination is used to control the mouse imagery and the        *
 *    function process when the mouse button is pressed.                                       *
 *                                                                                             *
 * INPUT:   object   -- Pointer to the object that, if clicked on, will control what action    *
 *                      is to be performed.                                                    *
 *                                                                                             *
 * OUTPUT:  Returns with the ActionType that will occur if the mouse is clicked over the       *
 *          object specified while the building is currently selected.                         *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   01/18/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
ActionType BuildingClass::What_Action(ObjectClass const * object, bool disallow_force) const
{
	if (Class->IsInvisibleInGame) {
		return(ACTION_NONE);
	}

	if (object->RTTI == RTTI_BUILDING && ((BuildingClass *)object)->Class->IsInvisibleInGame) {
		return(ACTION_NONE);
	}

	ActionType action = BASECLASS::What_Action(object, disallow_force);

	bool absorbed = Holds_Absorbed();
	if (action == ACTION_SELF && (Occupants.Count() > 0 || absorbed)) {
		if (StunDuration > 0 || House != PlayerPtr) {
			action = ACTION_NONE;
		}
	} else if (action == ACTION_SELF && Class->IsDeployFire && !Class->IsGapGenerator && !Class->Is_Factory()) {
		if (StunDuration > 0 || House != PlayerPtr) {
			action = ACTION_NONE;
		}
	} else if (action == ACTION_SELF && Class->IsGapGenerator && House == PlayerPtr) {
		// The owner can charge a gap generator while its power covers the extra drain, and can always discharge it.
		if (!IsGapSuperCharged && House->Power - House->Drain <= Class->ExtraPowerDrain) {
			action = ACTION_NONE;
		}
	} else if (action == ACTION_SELF) {
		int index;
		if (StunDuration == 0 && Class->Is_Factory() && PlayerPtr == House && *House->Factory_Counter(Class->ToBuild, Class->IsNaval) > 1) {
			switch (Class->ToBuild) {
				case RTTI_INFANTRYTYPE:
				case RTTI_INFANTRY:
					action = ACTION_NONE;
					for (index = 0; index < Buildings.Count(); index++) {
						BuildingClass *bldg = Buildings[index];
						if (bldg != this && bldg->House == House && bldg->Class->ToBuild == RTTI_INFANTRYTYPE) {
							action = ACTION_SELF;
							break;
						}
					}
					break;

				case RTTI_NONE:
					action = ACTION_NONE;
					break;

				default:
					break;
			}

		} else {
			action = ACTION_NONE;
		}
	}

	// A factory that is already its house's primary gives no self action, so a click leaves it primary
	// (BuildingClass::MouseOverObject, 0x447210, returns None for Factory && IsPrimaryFactory).
	if (action == ACTION_SELF && Class->Is_Factory() && IsLeader) {
		action = ACTION_NONE;
	}

	// The attack cursor needs an anti-ground first weapon, whatever the target: an AA-only structure
	// gets none even against an airborne object (BuildingClass::MouseOverObject, 0x447210, AG read at 0x447394).
	// The weapon must also be able to take the shot (TechnoClass::MouseOverObject, 0x6FFEC0, IsCloseEnough).
	if (action == ACTION_ATTACK && PrimaryWeapon != NULL) {
		if (!Is_Close_Enough_With_Selected_Weapon((ObjectClass *)object) || !PrimaryWeapon->Bullet->IsAntiGround) {
			action = ACTION_NONE;
		} else if (Class->IsEMPulseCannon || Class->IsLimpetMine) {
			action = ACTION_NONE;
		}
		if (CurrentMission == MISSION_DECONSTRUCTION) {
			action = ACTION_NONE;
		}
	}

	if (action == ACTION_MOVE || action == ACTION_NOMOVE) {
		if (!Can_Player_Move()) {
			action = ACTION_SELECT;
		} else if (Is_Move_Override()) {
			bool altdown = (Keyboard->Down(Options.KeyForceMove1) || Keyboard->Down(Options.KeyForceMove2));
			if (altdown) {
				action = ACTION_SELECT;
			} else {
				Cell cell = object->Center_Coord().As_Cell();
				if (Class->ToBuild != RTTI_AIRCRAFTTYPE && !Class->IsNaval) {
					if (!Is_In_Same_Zone(cell)) {
						action = ACTION_NOMOVE;
					}
					if (!Map[cell].IsUnderBridge && Map[cell].Passability != PASSABLE_LAND) {
						action = ACTION_NOMOVE;
					}
				}
			}
		}
	}

	return(Refuse_Immune_Target(*object, action));
}


/***********************************************************************************************
 * BuildingClass::What_Action -- Determines what action will occur.                            *
 *                                                                                             *
 *    This routine examines the cell specified and returns with the action that will be        *
 *    performed if that cell were clicked upon while the building is selected.                 *
 *                                                                                             *
 * INPUT:   cell  -- The cell to examine.                                                      *
 *                                                                                             *
 * OUTPUT:  Returns the ActionType that indicates what should occur if the mouse is clicked    *
 *          on this cell.                                                                      *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   01/18/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
ActionType BuildingClass::What_Action(Cell const & cell, bool check_fog, bool disallow_force) const
{
	if (Class->IsInvisibleInGame) {
		return(ACTION_NONE);
	}

	ActionType action;

	if (Class->UndeploysInto != NULL && check_fog) {
		action = BASECLASS::What_Action(cell, false, disallow_force);
	} else {
		action = BASECLASS::What_Action(cell, check_fog, disallow_force);
	}

	// A rally point keeps the move cursor over ground the building's units cannot reach, because the click takes the nearest
	// cell they can (BuildingClass::MouseOverCell, 0x447540; SetRallypoint, 0x443860).

	/*
	**	Don't allow targeting of SAM sites, even if the CTRL key
	**	is held down.
	*/
	if (action == ACTION_ATTACK && PrimaryWeapon != NULL) {
		if (!PrimaryWeapon->Bullet->IsAntiGround) {
			action = ACTION_NONE;
		} else if (Class->IsEMPulseCannon || Class->IsLimpetMine) {
			action = ACTION_NONE;
		}
		if (CurrentMission == MISSION_DECONSTRUCTION) {
			action = ACTION_NONE;
		}
	}

	return(action);
}


/***********************************************************************************************
 * BuildingClass::Begin_Mode -- Begins an animation mode for the building.                     *
 *                                                                                             *
 *    This routine will start the building animating. This animation will loop indefinitely    *
 *    until explicitly stopped.                                                                *
 *                                                                                             *
 * INPUT:   bstate   -- The animation state to initiate.                                       *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   The building graphic state will reflect the first stage of this animation the   *
 *             very next time it is rendered.                                                  *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/25/1995 JLB : Created.                                                                 *
 *   07/02/1995 JLB : Uses normalize animation rate where applicable.                          *
 *=============================================================================================*/
void BuildingClass::Begin_Mode(BStateType bstate)
{
	QueueBState = bstate;
	if (BState == BSTATE_NONE || bstate == BSTATE_CONSTRUCTION || ScenarioInit) {
		BState = bstate;
		QueueBState = BSTATE_NONE;
		BuildingTypeClass::AnimControlType const * ctrl = Fetch_Anim_Control();

		if (ScenarioInit) {
			Begin_Opening_Anims(Is_Damaged_Art());
		}

		int rate = ctrl->Rate;
		if (Class->IsRegulated && bstate != BSTATE_CONSTRUCTION) {
			rate = Options.Normalize_Delay(rate);
		}
		// SellTime and the type's BuildupTime spread the animation over their minutes, giving each step at least one frame.
		if (bstate == BSTATE_CONSTRUCTION && ctrl->Count > 0) {
			double minutes = Class->BuildupTime;
			if (Mission == MISSION_DECONSTRUCTION && Class->SellTime >= 0.0) {
				minutes = Class->SellTime;
			}
			if (minutes >= 0.0) {
				rate = std::max(1, (int)(minutes * TICKS_PER_MINUTE / ctrl->Count));
			}
		}
		Set_Rate(rate);
		Set_Stage(ctrl->Start);
	}
}


/***********************************************************************************************
 * BuildingClass::Center_Coord -- Fetches the center coordinate for the building.              *
 *                                                                                             *
 *    This routine is used to set the center coordinate for this building.                     *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns with the coordinate for the center location for the building.              *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   03/10/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
Coord BuildingClass::Center_Coord(void) const
{
	int h = (Class->Height(0) * (CELL_LEPTON/2)) - (CELL_LEPTON/2);
	int w = (Class->Width() * (CELL_LEPTON/2)) - (CELL_LEPTON/2);

	return(PositionCoord + Coord(w, h));
}


/***********************************************************************************************
 * BuildingClass::Docking_Coord -- Fetches the coordinate to use for docking.                  *
 *                                                                                             *
 *    This routine will return the coordinate to use when an object wishes to dock with this   *
 *    building. Normally the docking coordinate would be the center of the building.           *
 *    Exceptions to this would be the airfield and helipad. Their docking coordinates are      *
 *    offset to match the building artwork.                                                    *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns with the coordinate to head to when trying to dock with this building.     *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/21/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
Coord BuildingClass::Docking_Coord(void) const
{
	return(Docking_Coord_For(NULL));
}


Cell BuildingClass::Dock_Unload_Cell(void) const
{
	if (Class->IsWeeder) {
		return(Cell(2, 1));
	}
	if (Class->IsDockUnloadCellSet) {
		return(Cell(Class->DockUnloadCell.X, Class->DockUnloadCell.Y));
	}
	return(Cell(Class->Width() - 1, Class->Height(0) / 2));
}


DirType BuildingClass::Dock_Unload_Dir(void) const
{
	if (!Class->IsWeeder && Class->DockUnloadFacing >= 0) {
		return(DirType(Dir32(Class->DockUnloadFacing & 31)));
	}
	return(DirType(DIR_E));
}


/// <summary>
/// Returns where the object given docks at this building (BuildingClass::GetDockCoords,
/// 0x447B20). A helipad or repair building with docks puts each docker at the building's
/// center plus its dock's DockingOffset; with several docks, a docker that holds no radio
/// slot here, or no docker, gets the center.
/// </summary>
Coord BuildingClass::Docking_Coord_For(RadioClass const * docker) const
{
	if (Class->IsWeeder) {
		Cell cell = PositionCell + Cell(2, 1);
		Coord coord = cell.As_Coord();
		coord.Z = PositionCoord.Z;
		return(coord);
	}
	if (Class->IsRefinery) {
		Coord coord = Center_Coord();
		return(coord + Coord(CELL_LEPTON_W/2, 0, 0));
	}
	if ((Class->IsHelipad || Class->IsCanUnitRepair) && Class->NumberOfDocks > 0) {
		int dock = 0;
		if (Class->NumberOfDocks > 1) {
			dock = Find_Link_Index(docker);
			if (dock < 0 || dock >= Class->NumberOfDocks) {
				return(Center_Coord());
			}
		}
		if (dock >= (int)Class->DockingOffsets.size()) {
			return(Center_Coord());
		}
		TPoint3D<int> const & offset = Class->DockingOffsets[dock];
		return(Center_Coord() + Coord(offset.X, offset.Y, offset.Z));
	}
	return(Center_Coord());
}


/// <summary>
/// Fetches the coordinate that an object should travel to.
/// This routine is used when something has been ordered to this building. A helipad
/// sends the visitor to its docking spot; every other building is approached at its
/// center.
/// </summary>
/// <returns>Returns with the coordinate to move to.</returns>
Coord BuildingClass::Destination_Coord(void) const
{
	return(Destination_Coord_For(NULL));
}


/// <summary>
/// Returns where the object given should head for (BuildingClass::GetDestination, 0x447E90):
/// its dock at a helipad or repair building, and the center of any other building.
/// </summary>
Coord BuildingClass::Destination_Coord_For(RadioClass const * docker) const
{
	if (Class->IsHelipad || Class->IsCanUnitRepair) {
		return(Docking_Coord_For(docker));
	}
	return(Center_Coord());
}


/***********************************************************************************************
 * BuildingClass::Can_Fire -- Determines if this building can fire.                            *
 *                                                                                             *
 *    Use this routine to see if the building can fire its weapon.                             *
 *                                                                                             *
 *                                                                                             *
 * INPUT:   target   -- The target that firing upon is desired.                                *
 *                                                                                             *
 *          which    -- Which weapon to use when firing. 0=primary, 1=secondary.               *
 *                                                                                             *
 * OUTPUT:  Returns with the fire possibility code. If firing is allowed, then FIRE_OK is      *
 *          returned. Other cases will result in appropriate fire code value that indicates    *
 *          why firing is not allowed.                                                         *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/03/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
FireErrorType BuildingClass::Can_Fire(AbstractClass * target, int which) const
{
	// A garrisonable structure fires only through its occupants: one with no occupant, or whose type has CanOccupyFire=no,
	// does not fire its own weapon either (BuildingClass::GetFireError, 0x447F10).
	if (Class->IsCanBeOccupied && !Can_Occupy_Fire()) {
		return(FIRE_ILLEGAL);
	}

	// A structure under a drain weapon is disabled until the drain ends (BuildingClass::GetFireError, 0x447F10).
	if (DrainingMe != NULL) {
		return(FIRE_ILLEGAL);
	}

	if (Class->IsEMPulseCannon) {
		return(FIRE_CANT);
	}

	// A structure still building up or selling does not fire (0x447F10).
	if (Mission == MISSION_CONSTRUCTION || Mission == MISSION_DECONSTRUCTION) {
		return(FIRE_ILLEGAL);
	}

	if (!Is_Powered_On()) {
		return(FIRE_CANT);
	}

	// A tower that is charging a shot or a support beam waits for the charge to finish (0x447F10).
	if (PrismDelay != 0) {
		return(FIRE_REARM);
	}

	FireErrorType canfire = BASECLASS::Can_Fire(target, which);

	if (canfire == FIRE_OK) {

		/*
		**	Double check to make sure that the facing is roughly toward
		**	the target. If the difference is too great, then firing is
		**	temporarily postponed.
		*/
		if (Is_Turret_Equipped()) {
			DirType towards = Aim_Direction(target);
			DirType by = Class->IsTurretAnimAVoxel ? DIR_MIN : DIR_STEP_32;
			if (!PrimaryFacing.Current().Is_Complete_Turn(towards, by)) {
				return(FIRE_FACING);
			}

			/*
			**	If the turret is rotating then firing must be delayed.
			*/
//			if (PrimaryFacing.Is_Rotating()) {
//				return(FIRE_ROTATING);
//			}
		}

		/*
		**	Certain buildings cannot fire if there is insufficient power.
		*/
		if (Class->IsPowered && Class->Drain > 0 && House->Power_Fraction() < 1 && !IsOverpowered) {
			return(FIRE_BUSY);
		}

		/*
		**	If an obelisk can fire, check the state of charge.
		*/
		if (PrimaryWeapon != NULL && PrimaryWeapon->IsElectric && !IsCharged) {
			return(FIRE_REARM);
		}
	}
	return(canfire);
}


/***********************************************************************************************
 * BuildingClass::Toggle_Primary -- Toggles the primary factory state.                         *
 *                                                                                             *
 *    This routine will change the primary factory state of this building. The primary         *
 *    factory is the one that units will be produced from (by default).                        *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Is this building NOW the primary factory?                                          *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/03/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
bool BuildingClass::Toggle_Primary(void)
{
	if (Class->ToBuild == RTTI_NONE) {
		return(IsLeader);
	}

	if (IsLeader) {
		IsLeader = false;
	} else {
		// One primary per kind: same ToBuild and same naval flag, not in limbo (TogglePrimaryFactory, 0x448160).
		for (int index = 0; index < Buildings.Count(); index++) {
			BuildingClass * building = Buildings[index];

			if (!building->IsInLimbo && Is_Same_Factory_Kind(*building)) {
				building->IsLeader = false;
			}
		}
		IsLeader = true;
		// A construction yard that becomes primary recomputes the base edge (BuildingClass::TogglePrimaryFactory, 0x448160).
		if (Class->ToBuild == RTTI_BUILDINGTYPE) {
			House->Update_Base_Edge(this);
		}
		if (House->Is_Player_Control()) {
			Speak(VOX_PRIMARY_SELECTED);
		}
	}
	Mark(MARK_CHANGE);
	return(IsLeader);
}


bool BuildingClass::Is_Same_Factory_Kind(BuildingClass const & other) const
{
	return other.House == House && other.Class->ToBuild == Class->ToBuild && other.Class->IsNaval == Class->IsNaval;
}


/// <summary>
/// Makes this factory its house's primary of its kind unless another factory of that kind is already
/// primary. The kind is the ToBuild type and the naval flag, and a structure in limbo does not count.
/// The claim is the routine at 0x448070, which Unlimbo (0x440580) and SetOwningHouse (0x448260) call.
/// </summary>
void BuildingClass::Claim_Vacant_Primary(void)
{
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass * building = Buildings[index];
		if (building != this && !building->IsInLimbo && Is_Same_Factory_Kind(*building) && building->IsLeader) {
			return;
		}
	}
	IsLeader = true;
}


/// <summary>
/// Hands this structure to another house as a mind control, trigger or team transfer does: the
/// full ownership change of Change_Owner without the capture's trigger and kill steps.
/// </summary>
/// <param name="newowner">The house that takes the structure.</param>
/// <param name="announce">Does the local player hear the change announced?</param>
/// <returns>bool; Was the structure given over? False when the house already owns it.</returns>
bool BuildingClass::Set_Owning_House(HouseClass * newowner, bool announce)
{
	if (newowner == NULL || newowner == House) {
		return(false);
	}
	return(Change_Owner(newowner, announce, false));
}


/***********************************************************************************************
 * BuildingClass::Captured -- Captures the building.                                           *
 *                                                                                             *
 *    This routine will change the owner of the building. It handles updating any related      *
 *    game systems as a result. Factories are the most prone to have great game related        *
 *    consequences when captured. This could also affect the sidebar and building ownership.   *
 *                                                                                             *
 * INPUT:   newowner -- Pointer to the house that is now the new owner.                        *
 *                                                                                             *
 * OUTPUT:  Was the capture attempt successful?                                                *
 *                                                                                             *
 * WARNINGS:   Capturing could fail if the house is already owned by the one specified or      *
 *             the building isn't allowed to be captured.                                      *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/03/1995 JLB : Created.                                                                 *
 *   07/05/1995 JLB : Fixed production problem with capturing enemy buildings.                 *
 *=============================================================================================*/
bool BuildingClass::Captured(HouseClass * newowner)
{
	return(Change_Owner(newowner, true, true));
}


/// <summary>
/// Hands this structure to another house, with everything that has to follow: its production,
/// its place in the houses' lists, its dockers and its lights. This is BuildingClass::SetOwningHouse
/// (0x448260) with the capture's own steps made optional.
/// </summary>
/// <param name="newowner">The house that takes the structure.</param>
/// <param name="announce">Does the local player hear that a structure was captured?</param>
/// <param name="capture">Is this a capture, which springs the structure's "entered" trigger and counts as a kill? Otherwise the structure changes hands as it does under mind control.</param>
/// <returns>bool; Was the structure given over? False when the house already owns it.</returns>
bool BuildingClass::Change_Owner(HouseClass * newowner, bool announce, bool capture)
{
	if (newowner == House) {
		return(false);
	}
	if (capture) {
		if (newowner->AdvancedAI != nullptr && !House->Class->IsMultiplayPassive) {
			newowner->AdvancedAI->Remember_Capture(Class->Raw_Cost());
		}
		AUTOTEST_LOG("capture %s of house %d by house %d at %d,%d frame %d\n", Class->Name(), (int)House->HeapID, (int)newowner->HeapID, Get_Cell().X, Get_Cell().Y, Frame);
	}

	// A structure that changes hands loses an Ivan bomb, unless soldiers can garrison it (BuildingClass::SetOwningHouse, 0x448260). Ares keeps the bomb.
	if (BombDetonateFrame != -1 && !Class->IsCanBeOccupied && !Are_Ares_Rules()) {
		Disarm_Bomb();
	}

	Grant_Cloak_And_Clear_Spy_Bits(newowner);

	// FactoryOwners.Permanent (Ares): the capturing house keeps the plans of the country that first owned the structure.
	if (capture && Class->IsFactoryOwnersPermanent) {
		HouseClass const * first = OriginallyOwnedByHouse != NULL ? OriginallyOwnedByHouse : House;
		std::string const country = first->Own_Country_Name();
		if (std::find(newowner->FactoryPlans.begin(), newowner->FactoryPlans.end(), country) == newowner->FactoryPlans.end()) {
			newowner->FactoryPlans.push_back(country);
		}
	}

	// SetOwningHouse (0x448260) clears the primary before the owner changes.
	IsLeader = false;

	if (Class->IsLaserFencePost) {
		Update_Laser_Fence_Connections(0);
	}

	if (House->Is_Player_Control() || newowner->Is_Player_Control()) {
		Announce_Owner_Change(newowner, announce);
		Map.PowerClass::IsToRedraw = true;
		Map.Flag_To_Redraw(GS_REDRAW_DIRTY);
	}

	IsToDisplay = true;

	/*
	**	Add this building to the list of buildings captured this game. For internet stats purposes.
	*/
	if (Session.Type == GAME_INTERNET) {
		newowner->CapturedBuildings->Increment_Unit_Total (Class->HeapID);
	}

	std::vector<CapturedDocker> const captured_dockers = Hand_Over_Occupants(newowner);

	Abandon_Computer_Production();

	/*
	**	Decrement the factory counter for the original owner.
	*/
	House->Active_Remove(this);

	/*
	**	Flag that both owners now need to update their buildable lists.
	*/
	House->IsRecalcNeeded = true;
	newowner->IsRecalcNeeded = true;
	HouseClass * oldowner = House;

	IsCaptured = true;
	HasEngineer = true;
	// An owner change resumes a NeedsEngineer structure's frozen animations (SetOwningHouse, 0x448260).
	if (Class->IsNeedsEngineer) {
		Freeze_Powered_Anims(false);
	}
	Leave_Yard_And_Lab_Lists(oldowner);

	Disable_Cloak_Sensor_And_Gap();
	Change_Techno_Owner(newowner, announce, capture);
	Enable_Cloak_And_Sensor();

	Update_Capture_Records(oldowner);
	Cancel_Placement_If_Yard_Lost(oldowner);

	Take_Over_Production(oldowner, capture);

	if (Class->IsLaserFencePost) {
		Init_Laser_Fence();
		Init_Laser_Fence_Frame();
	}

	/*
	**	Perform a look operation when captured.
	*/
	Look(false);

	Update_Anim_Appearance();

	Join_Yard_And_Lab_Lists(newowner);
	Refresh_Factory_Lists(oldowner, newowner);

	Welcome_Captured_Dockers(captured_dockers);

	// Outside the campaign a computer player sells a structure taken from another player, upgrades first; it keeps
	// one built for it and one first owned by a MultiplayPassive country such as Neutral or Special (0x448260).
	if (Session.Type != GAME_NORMAL && !newowner->Is_Human_Player()
		&& Initial_Owner() != NULL && Initial_Owner() != newowner && !Is_Tech_Structure()) {
		Sell_All_Upgrades();
	}

	oldowner->IsRecalcNeeded = true;
	newowner->IsRecalcNeeded = true;

	return(true);
}


void BuildingClass::Grant_Cloak_And_Clear_Spy_Bits(HouseClass * newowner)
{
	if (Class->IsCloakGenerator) {
		newowner->HasCloakGenerator = true;
	}

	/*
	**	Clear the capturer's country from the spied bits, since it now owns this
	**	building. If it was a radar facility, update the target house's RadarSpied field.
	*/
	if (SpiedBy[newowner]) {
		SpiedBy.Clear(newowner);
		if (Class->IsRadar) {
			Update_Radar_Spied();
		}
	}
	End_Radar_Reveal();
}


void BuildingClass::End_Radar_Reveal(void)
{
	if (RadarRevealedTo.Any()) {
		// The owner of a SpyEffect.KeepRadar structure goes on revealing its units to the spies' houses (Ares).
		if (Class->IsSpyKeepRadar) {
			House->KeptRevealedTo |= RadarRevealedTo;
		}
		RadarRevealedTo.Clear();
		House->Update_Units_Revealed_To();
	}
}


void BuildingClass::Announce_Owner_Change(HouseClass * newowner, bool announce)
{
	// Gamemd (SetOwningHouse, 0x448260) raises the owner-changed event only when it announces, and speaks only when it is created.
	// A NeedsEngineer structure has its own lines in place of the radar event, and a MultiplayPassive taker hears nothing.
	if (announce && !newowner->Class->IsMultiplayPassive) {
		if (!Class->IsNeedsEngineer) {
			if (Submit_Radar_Event(RADAREVENT_OWNER_CHANGED, Center_Coord().As_Cell())) {
				Speak(VOX_BUILDING_CAPTURED);
			}
		} else if (House != newowner) {
			// The capturer of a NeedsEngineer structure sees its Message.Capture text, and the loser its Message.Lost text (Ares).
			bool const captured = newowner->Is_Player_Control();
			std::string const & text = captured ? Class->MessageCapture : Class->MessageLost;
			if ((captured || House->Is_Player_Control()) && !text.empty() && !ObjectKeyRules::Names_Nothing(text)) {
				std::string const shown = Fetch_String_UTF8(text.c_str());
				Session.Messages.Add_Message(NULL, 0, shown.c_str(), House_Display_Scheme(captured ? newowner : House), TextPrintType(TPF_USE_GRAD_PAL | TPF_FULLSHADOW | TPF_6PT_GRAD), TICKS_PER_SECOND * 10);
			}
			if (House->Is_Player_Control()) {
				if (Class->LostEvaEvent != -1) {
					Speak_Eva_Index(Class->LostEvaEvent);
				} else {
					Speak_Eva("EVA_TechBuildingLost");
				}
			}
			if (captured && Class->CaptureEvaEvent != -1) {
				Speak_Eva_Index(Class->CaptureEvaEvent);
			}
		}
	}
}


std::vector<BuildingClass::CapturedDocker> BuildingClass::Hand_Over_Occupants(HouseClass * newowner)
{
	/*
	**	If there is something loaded, then it gets captured as well.
	*/
	// A radio-linked object changes hands the same way for a capture and a transfer (SetOwningHouse, 0x448260).
	TechnoClass * tech = Cargo.Attached_Object();
	if (tech) {
		tech->Set_Owning_House(newowner, true);
	}

	/*
	**	If something isn't technically attached, but is sitting on this
	**	building for another reason (e.g., helicopter on helipad), then it
	**	gets captured as well.
	*/
	std::vector<CapturedDocker> captured_dockers;
	if (!Class->PhobosKeys.SyncLinkedOwner.value_or(Rule->PhobosKeys.IsSyncLinkedOwner)) {
		return(captured_dockers);
	}
	for (TechnoClass * docker : Linked_Objects()) {
		// A trigger sprung by an earlier capture can remove a docker, which empties its slot.
		if (!Contains_Link(docker)) {
			continue;
		}
		if (Transmit_Message(RADIO_NEED_TO_MOVE, docker) == RADIO_ROGER && (Class->IsWeaponsFactory || Gamemd_Distance(docker->Center_Coord(), Docking_Coord_For(docker)) < CELL_LEPTON / 4) ) {
			bool const tethered = docker->IsTethered;
			docker->Set_Owning_House(newowner, true);
			captured_dockers.push_back({docker, tethered});
		} else {
			Transmit_Message(RADIO_RUN_AWAY, docker);
			Transmit_Message(RADIO_OVER_OUT, docker);
		}
	}

	return(captured_dockers);
}


void BuildingClass::Abandon_Computer_Production(void)
{
	/*
	**	Abort any computer production in progress.
	*/
	if (Factory) {
		Factory->Abandon();
		delete (FactoryClass *)Factory;
		Factory = NULL;
	}
}


void BuildingClass::Leave_Yard_And_Lab_Lists(HouseClass * oldowner)
{
	if (Rule->BuildConst.Is_In_List(Class)) {
		oldowner->ConYards.Delete(this);
	}
	if (Class->IsSecretLab) {
		oldowner->SecretLabs.Delete(this);
	}
}


void BuildingClass::Disable_Cloak_Sensor_And_Gap(void)
{
	Collapse_Cloak_Field();
	if (Class->IsSensorArray) {
		Disable_Sensor_Array();
	}
	if (IsGeneratingGap) {
		Destroy_Gap();
	}
}


void BuildingClass::Change_Techno_Owner(HouseClass * newowner, bool announce, bool capture)
{
	bool const detecting = IsDetectingDisguise;
	Disguise_Detector(false);

	// The base class's step is TechnoClass::Captured for a capture and TechnoClass::Set_Owning_House otherwise (0x7014A0).
	if (capture) {
		BASECLASS::Captured(newowner);
	} else {
		BASECLASS::Set_Owning_House(newowner, announce);
	}

	if (detecting) {
		Disguise_Detector(true);
	}
}


void BuildingClass::Enable_Cloak_And_Sensor(void)
{
	if (Class->IsCloakGenerator && Is_Powered_On()) {
		Enable_Cloak_Generator();
	}
	if (Class->IsSensorArray) {
		Enable_Sensor_Array();
	}
}


void BuildingClass::Update_Capture_Records(HouseClass * oldowner)
{
	// Runs after the owner change, so House is the new owner here.
	oldowner->ToCapture = this;
	oldowner->Recalc_Center();
	// The new owner's list of structures does not hold this one yet (SetOwningHouse, 0x448C81, adds it at 0x44919D), so its base
	// center leaves it out until another structure is placed, lost or taken.
	House->Recalc_Center(this);

	if (House->ToCapture == this) {
		House->ToCapture = NULL;
	}
}


void BuildingClass::Cancel_Placement_If_Yard_Lost(HouseClass * oldowner)
{
	if (oldowner->Is_Player_Control() && Class->IsConstructionYard && !oldowner->Owns_Any(oldowner->BQuantity, Rule->BuildConst)) {
		Map.PendingObjectPtr = NULL;
		Map.PendingObject = NULL;
		Map.PendingHouse = HOUSE_NONE;
		Map.Set_Cursor_Shape(NULL);
	}
}


void BuildingClass::Take_Over_Production(HouseClass * oldowner, bool capture)
{
	/*
	**	Increment the factory count for the new owner.
	*/
	House->Active_Add(this);

	// The new owner's primary of this kind is claimed only when it has none (SetOwningHouse, 0x448260).
	if (Class->ToBuild != RTTI_NONE) {
		Claim_Vacant_Primary();
	}

	IsRepairing = false;
	// Only a capture resets the production budget; a transfer leaves the opened structure as it is.
	Grand_Opening(capture);

	// The bonus is decided by the house the building came from, not by its new owner.
	if (oldowner->Class->IsMultiplayPassive) {
		Produce_Cash_Startup();
	}
}


void BuildingClass::Join_Yard_And_Lab_Lists(HouseClass * newowner)
{
	if (Rule->BuildConst.Is_In_List(Class)) {
		newowner->ConYards.Add(this);
	}
	if (Class->IsSecretLab) {
		newowner->SecretLabs.Add(this);
		Secret_Lab_Joined_Owner(*this, *newowner);
	}
}


void BuildingClass::Refresh_Factory_Lists(HouseClass * oldowner, HouseClass * newowner)
{
	oldowner->Update_Factories(Class->ToBuild, Class->IsNaval);
	newowner->Update_Factories(Class->ToBuild, Class->IsNaval);
	// A construction yard that changes hands sets the new owner's base edge (BuildingClass::SetOwningHouse, 0x448260).
	if (Class->ToBuild == RTTI_BUILDINGTYPE) {
		newowner->Update_Base_Edge(this);
	}
}


void BuildingClass::Welcome_Captured_Dockers(std::vector<CapturedDocker> const & dockers)
{
	for (CapturedDocker const & docker : dockers) {
		if (!docker.object->IsActive) {
			continue;
		}
		Transmit_Message(RADIO_HELLO, docker.object);
		if (docker.tethered) {
			IsTethered = true;
			docker.object->IsTethered = true;
		}
	}
}


/***********************************************************************************************
 * BuildingClass::Sort_Y -- Returns the building coordinate used for sorting.                  *
 *                                                                                             *
 *    The coordinate value returned from this function should be used for sorting purposes.    *
 *    It has special offset adjustment applied so that vehicles don't overlap (as much).       *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns with a coordinate value suitable to be used for sorting.                   *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/23/1995 JLB : Created.                                                                 *
 *   06/19/1995 JLB : Handles buildings that come with bibs built-in.                          *
 *=============================================================================================*/
int BuildingClass::Sort_Y(void) const
{
	int y = BASECLASS::Sort_Y();
	return(y + (Class->IsTurretAnimAVoxel != 0 ? 32 : 0) - (Class->IsGate != 0 ? 16 : 0));
}


/***********************************************************************************************
 * BuildingClass::Can_Enter_Cell -- Determines if building can be placed down.                 *
 *                                                                                             *
 *    This routine will determine if the building can be placed down at the location           *
 *    specified.                                                                               *
 *                                                                                             *
 * INPUT:   cell  -- The cell to examine. This is usually the cell of the upper left corner    *
 *                   of the building if it were to be placed down.                             *
 *                                                                                             *
 * OUTPUT:  Returns with the move legality value for placement at the location specified. This *
 *          will either be MOVE_OK or MOVE_NO.                                                 *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/25/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
MoveType BuildingClass::Can_Enter_Cell(CellClass const * cell, FacingType dir, int cell_height, CellClass const *, bool) const
{
	Cell c = cell->CellID;
	if (Class->UndeploysInto && IsDown) {
		return(Map[c].Is_Clear_To_Build(Class->Speed, (BuildingTypeClass *)Class, House) ? MOVE_OK : MOVE_NO);
	}

#if 0
	if (!Debug_Map && ScenarioInit == 0 && Session.Type == GAME_NORMAL && House->IsPlayerControl && !Map[cell].IsMapped) {
		return(MOVE_NO);
	}
#endif

	return(Class->Legal_Placement(c, House) ? MOVE_OK : MOVE_NO);
}


/***********************************************************************************************
 * BuildingClass::Can_Demolish -- Can the player demolish (sell back) the building?            *
 *                                                                                             *
 *    Determines if the player can sell this building. Selling is possible if the building     *
 *    is not currently in construction or deconstruction animation.                            *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Can the building be demolished at this time?                                       *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/25/1995 JLB : Created.                                                                 *
 *   07/01/1995 JLB : If there is no buildup data, then the building can't be sold.            *
 *   07/17/1995 JLB : Cannot sell a refinery that has a harvester attached.                    *
 *=============================================================================================*/
bool BuildingClass::Can_Demolish(void) const
{
	if (Class->IsUnsellable) return(false);

	// A structure under a drain weapon cannot be sold (BuildingClass::CanBeSold, 0x4494C0).
	if (DrainingMe != NULL) return(false);

	if (HasBuildupData && BState != BSTATE_CONSTRUCTION && Mission != MISSION_DECONSTRUCTION && Mission != MISSION_CONSTRUCTION) {
		//if (*this == STRUCT_REFINERY && Is_Something_Attached()) return(false);
		return(true);
	}
	if (Class->IsFirestormWall && !House->FirestormDefenseActivated) {
		return(true);
	}
	return(false);
}


/// <summary>
/// Clears any object loitering on the weapons factory door.
/// This routine is used to make room for a vehicle that is about to drive out of the
/// factory. Whatever is sitting on the exit cell, along with anything in the cells
/// immediately around it, is told to scatter.
/// </summary>
/// <returns>bool; Was something found blocking the door and moved along?</returns>
bool BuildingClass::Clear_Weapons_Factory_Bib(void)
{
	if (Class->IsWeaponsFactory) {

		// The door cell, as in Yuri's Revenge: the eleventh outside cell, moved one cell west.
		Cell exit = Class->ExitList[10] + Cell(-1, 0);
		Cell cell = exit + PositionCell;
		Cell cell2 = cell;
		Coord coord = cell.As_Coord();
		CellClass * cellptr = &Map[cell2];

		TechnoClass * tech = cellptr->Cell_Techno(Point2D(0,0), false, this);
		if (tech != NULL) {
			DebugString("Weapons factory clearing %s from bib\n", (const char *)tech->TClass->IniName);
			cellptr->Incoming(COORD_NONE, true, true);

			/*
			**	Scatter everything around the weapon's factory door.
			*/
			for (FacingType f = FACING_FIRST; f < FACING_COUNT; f++) {
				CellClass * cptr = &cellptr->Adjacent_Cell(f);
				TechnoClass * tech = cptr->Cell_Techno(Point2D(0,0), false, this);
				if (tech != NULL) {
					DebugString("Weapons factory clearing %s from bib area\n", (const char *)tech->TClass->IniName);
					cptr->Incoming(coord, true, true);
				}
			}
			return(true);
		}
	}
	return(false);
}

/***********************************************************************************************
 * BuildingClass::Mission_Guard -- Handles guard mission for combat buildings.                 *
 *                                                                                             *
 *    Buildings that can attack are given this mission. They will wait until a suitable target *
 *    comes within range and then launch into the attack mission. Buildings that have no       *
 *    weaponry will just sit in this routine forever.                                          *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns with the number of game frames to delay before this routine will be called *
 *          again.                                                                             *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/25/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
int BuildingClass::Do_MISSION_GUARD(void)
{
	bool isfacility;

	if (Class->IsGattling) {
		Gattling_Rate_Down(MissionAccumulateTime);
		MissionAccumulateTime = 0;
	}

	/*
	**	If this building has a weapon, then search for a target to attack. When
	**	a target is found, switch into attack mode to deal with the threat.
	*/
	if (Is_Weapon_Equipped()) {

		/*
		**	Weapon equipped buildings are ALWAYS ready to launch into another mission if
		**	they are sitting around in guard mode.
		*/
		IsReadyToCommence = true;

		if (!Class->IsEMPulseCannon && (Fetch_Super_Weapon() == SUPER_NONE || SuperWeaponTypes[Fetch_Super_Weapon()]->Type != SUPER_CHEM_MISSILE)) {

			// No target is searched for here. BuildingClass::Mission_Guard (0x4496B0) takes only the target that the
			// opportunity scan of TechnoClass::Update has set.

			/*
			**	There is a valid target. Switch into attack mode right away.
			*/
			if (TarCom != NULL) {
				Assign_Mission(MISSION_ATTACK);
				Commence();
				return(1);
			}
		}
	} else {

		if (Class->IsHasStupidGuardMode) {
			return(100);
		}

		/*
		**	This is the very simple state machine that basically does
		**	nothing. This is the mode that non weapon equipped buildings
		**	are normally in.
		*/
		enum {
			INITIAL_ENTRY,
			IDLE
		};
		switch (Status) {
			case INITIAL_ENTRY:
				Begin_Mode(BSTATE_IDLE);
				Status = IDLE;
				break;

			case IDLE:

				/*
				**	Special case to break out of guard mode if this is a repair
				**	facility and there is a customer waiting at the grease pit.
				*/
				isfacility = Class->IsCanUnitRepair || Class->IsCanUnitReload;
				for (int slot = 0; slot < Link_Count(); slot++) {
					TechnoClass * contact = Link(slot);

					// isfacility stays last: RADIO_NEED_TO_MOVE goes to an entering link whatever the building kind.
					if (contact != NULL && contact->Mission == MISSION_ENTER && Distance_To(contact) < CELL_LEPTON / 4 && Transmit_Message(RADIO_NEED_TO_MOVE, contact) == RADIO_ROGER && isfacility) {

						Assign_Mission(MISSION_REPAIR);
						return(1);
					}
				}

				if (Class->IsWeaponsFactory) {
					Clear_Weapons_Factory_Bib();
				}

				break;

			default:
				break;
		}

		if (Class->IsCanUnitReload) {
			for (int slot = 0; slot < Link_Count(); slot++) {
				TechnoClass * docked = Link(slot);
				if (docked != NULL &&
					Transmit_Message(RADIO_PREPARED, docked) != RADIO_ROGER &&
					Transmit_Message(RADIO_NEED_TO_MOVE, docked) == RADIO_ROGER) {
					Assign_Mission(MISSION_REPAIR);
					break;
				}
			}
		}

		if (Class->IsCanUnitRepair) {
			return(Current_Mission_Control().Normal_Delay() + Random_Pick(0, 2));
		} else {
			return(Current_Mission_Control().Normal_Delay() * 3 + Random_Pick(0, 2));
		}
	}

	// GuardRetryDelay and BuildingGuardRetryDelay (Phobos) set the wait of an armed structure.
	std::vector<int> const & own = Class->PhobosKeys.GuardRetryDelay;
	std::vector<int> const & delay = !own.empty() ? own : Rule->PhobosKeys.BuildingGuardRetryDelay;
	if (!delay.empty()) {
		return(std::max(1, delay.size() > 1 ? Random_Pick(std::min(delay[0], delay[1]), std::max(delay[0], delay[1])) : delay[0]));
	}
	return(Current_Mission_Control().AA_Delay() + Random_Pick(0, 2));
}


/// <summary>
/// Handles the guard area mission for a building.
/// A building cannot leave its foundation, so guarding an area amounts to the same thing
/// as guarding itself. This routine defers to the normal guard mission.
/// </summary>
/// <returns>Returns with the delay in game frames before this mission should be processed
/// again.</returns>
int BuildingClass::Do_MISSION_GUARD_AREA(void)
{
	return(Do_MISSION_GUARD());
}


/***********************************************************************************************
 * BuildingClass::Mission_Construction -- Handles mission construction.                        *
 *                                                                                             *
 *    This routine will handle mission construction. When this mission is complete, the        *
 *    building will begin normal operation.                                                    *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns with the number of game frames to delay before calling this routine        *
 *          again.                                                                             *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/25/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
int BuildingClass::Do_MISSION_CONSTRUCTION(void)
{
	enum {
		INITIAL,
		DURING
	};
	switch (Status) {
		case INITIAL:
			Begin_Mode(BSTATE_CONSTRUCTION);
			Transmit_Message(RADIO_BUILDING);
			// A type with no BuildupSound plays the rules' Construction sound (BuildingClass::Mission_Construction, 0x449A50).
			Sound_Effect(Class->BuildupSound != VOC_NONE ? Class->BuildupSound : Rule->Construction, PositionCoord);
			IsToDisplay = true;
			Status = DURING;
			break;

		case DURING:
			IsToDisplay = true;
			if (IsReadyToCommence) {

				/*
				**	When construction is complete, then transmit this
				**	to the construction yard so that it can stop its
				**	construction animation.
				*/
				Transmit_Message(RADIO_COMPLETE);		// "I'm finished."
				Transmit_Message(RADIO_OVER_OUT);		// "You're free."
				Begin_Mode(BSTATE_IDLE);
				Grand_Opening();
				Assign_Mission(MISSION_GUARD);
				if (!Class->IsLaserFence) {
					PrimaryFacing.Set(Start_Face());
				}
				Class->Free_Buildup_Data();
			}
			break;

		default:
			break;
	}
	return(1);
}


/// <summary>
/// Whether a sale of this structure turns it back into its vehicle (BuildingClass::Mission_Selling, 0x449C30).
/// </summary>
bool BuildingClass::Packs_Up_On_Sale(void) const
{
	if (Class->UndeploysInto == NULL) {
		return(false);
	}
	if (Class->IsConstructionYard) {
		return(ArchiveTarget != NULL && Can_Redeploy_Yard(*this));
	}
	return(!Class->PhobosKeys.IsSoldUndeployed || ArchiveTarget != NULL);
}


/// <summary>
/// Whether the bomb on this structure goes off as its sale starts: IvanBomb.DetonateOnSell of the weapon that planted it,
/// which is no when unset and yes in Ares rules. In those rules the bomb on a structure that packs up moves to the vehicle.
/// </summary>
bool BuildingClass::Bomb_Goes_Off_On_Sale(void) const
{
	if (BombDetonateFrame == -1 || BombWeapon == NULL) {
		return(false);
	}
	bool const ares = Are_Ares_Rules();
	if (ares && Packs_Up_On_Sale()) {
		return(false);
	}
	return(BombWeapon->IvanDetonateOnSell == -1 ? ares : BombWeapon->IvanDetonateOnSell == 1);
}


/// <summary>
/// Can this building be undeployed back into a vehicle?
/// A building only undeploys if its type names something to undeploy into. Mobile
/// deployers and types that always allow it agree immediately, otherwise the game
/// options decide whether the owner is permitted to pack up and move on.
/// </summary>
bool BuildingClass::Can_Be_Undeployed(void)
{
	if (Class->UndeploysInto != NULL) {

		if (Class->Is_Mobile_Deployer()) {
			return(true);
		}

		if (Class->Can_Always_Undeploy()) {
			return(true);
		}

		if (ArchiveTarget != NULL && Can_Redeploy_Yard(*this)) {
			return(true);
		}
	}

	return(false);
}


/// <summary>
/// Decides whether the undeploy may place its vehicle on the given cell now.
/// The result is true at once unless UndeployScattersInfantry is set and only allied soldiers
/// stand on the cell. Those soldiers are told to step off, and the result stays false until
/// they have left or five seconds have passed. A vehicle or an enemy on the cell never delays
/// the undeploy.
/// </summary>
bool BuildingClass::Undeploy_Cell_Ready(Cell const & cell)
{
	if (!Rule->UndeployScattersInfantry || !Map.In_Radar(cell)) {
		return(true);
	}

	CellClass * cellptr = &Map[cell];
	bool allied_infantry = false;
	for (ObjectClass * occupier = cellptr->Cell_Occupier(); occupier != NULL; occupier = occupier->Next) {
		if (occupier == this || occupier->RTTI == RTTI_BUILDING || occupier->RTTI == RTTI_TERRAIN) {
			continue;
		}
		if (occupier->RTTI != RTTI_INFANTRY || !((InfantryClass *)occupier)->House->Is_Ally(House)) {
			return(true);
		}
		allied_infantry = true;
	}

	if (!allied_infantry) {
		return(true);
	}

	if (UndeployWaitStart == 0) {
		UndeployWaitStart = Frame + 1;
		DebugString("Undeploy: %s waits for soldiers to leave %d,%d\n", Class->Name(), cell.X, cell.Y);
	} else if (Frame + 1 - UndeployWaitStart >= 5 * TICKS_PER_SECOND) {
		DebugString("Undeploy: %s stops waiting for %d,%d\n", Class->Name(), cell.X, cell.Y);
		return(true);
	}

	for (ObjectClass * occupier = cellptr->Cell_Occupier(); occupier != NULL; occupier = occupier->Next) {
		if (occupier->RTTI == RTTI_INFANTRY) {
			InfantryClass * soldier = (InfantryClass *)occupier;
			if (soldier->NavCom == NULL || soldier->NavCom == cellptr) {
				soldier->Scatter(COORD_NONE, true, true);
			}
		}
	}
	return(false);
}


/***********************************************************************************************
 * BuildingClass::Mission_Deconstruction -- Handles building deconstruction.                   *
 *                                                                                             *
 *    This state machine is only used when the building is deconstructing as a result of       *
 *    selling.  When this mission is finished, the building will no longer exist.              *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns with the number of game frames to delay before calling this routine again. *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/25/1995 JLB : Created.                                                                 *
 *   08/13/1995 JLB : Enable selling of units on a repair bay.                                 *
 *   08/20/1995 JLB : Scatters infantry from scattered starting points.                        *
 *=============================================================================================*/
int BuildingClass::Do_MISSION_DECONSTRUCTION(void)
{
	int i;

	/*
	**	Always force repair off.
	*/
	Repair(0);

	bool selected = IsSelected;

	// Whether this sale turns the structure back into its vehicle (BuildingClass::Mission_Selling, 0x449C30).
	bool const undeploys = Packs_Up_On_Sale();

	enum {
		INITIAL,
		HOLDING,
		DURING
	};
	switch (Status) {
		case INITIAL:

			if (Can_Be_Undeployed() && Class->Is_Mobile_Deployer()) {
				Assign_Target(NULL);
			}

			// A structure that packs up into its vehicle announces it when the sale begins.
			if (undeploys) {
				Sound_Effect(Class->AuxSound1, PositionCoord);
				Queue_Voice(Deploy_Voice());
			}

			// A slave miner that packs up for an ore cell drives to where it can deploy beside it (BuildingClass::Mission_Selling, 0x449C30).
			if (SlaveManager && Is_Target_Cell(ArchiveTarget) && ArchiveTarget != Get_Cell_Ptr()
				&& static_cast<CellClass *>(ArchiveTarget)->Land_Type() == LAND_TIBERIUM) {
				SlaveManager->Order_Harvest();
			}

			// A tunnel entrance lets everyone inside out only as its owner's last one. Other absorbers set theirs down when the crew leaves.
			if (Class->Is_Tunnel_Entrance()) {
				Release_Tunnel_On_Loss(NULL, true);
			}
			Release_Patients();
			Unload_Bunker();

			// Occupants leave a garrison being sold, and none is removed for want of a free cell.
			if (Occupants.Count() > 0) {
				Eject_Occupants(true);
			}

			// A service depot is sold like any other structure. A vehicle on its pad is sent away with the other dockers below and is not sold with it (BuildingClass::Mission_Selling, 0x449C30).
			if (UpgradeLevel) {
				const BuildingTypeClass *upgrade = Upgrades[UpgradeLevel - 1];
				BuildingClass *uptr = (BuildingClass *)upgrade->Create_One_Of(House);
				House->Refund_Money(uptr->Refund_Amount());
				delete uptr;
				Remove_Upgrade();
				House->RecalcPower = true;
				House->RecalcRadar = true;
				Adjust_House_Power(House);
				if (IsOwnedByPlayer) Speak(VOX_STRUCTURE_SOLD);
				Assign_Mission(MISSION_GUARD);
				return(1);
			}

			/*
			 * A juggernaut must rotate back to its starting facing before the
			 * deconstruction can proceed.
			 */
			if (Class->IsJuggernaut && (BarrelPitch.Current() != Class->StartPitch || PrimaryFacing.Current() != Start_Face())) {
				BarrelPitch.Set_Desired(Class->StartPitch);
				PrimaryFacing.Set_Desired(Start_Face());
				return(1);
			}

			IsReadyToCommence = false;
			Transmit_To_All(RADIO_RUN_AWAY);

			if (Class->IsLaserFencePost) {
				Toggle_Laser_Fence_Post(false);
			}

			// The flames of a damaged structure go out when its sale begins, while its other animations keep running unseen (BuildingClass::Mission_Selling, 0x449C30).
			Remove_Damage_Fires();

			if (Class->IsJuggernaut && (BarrelPitch.Current() != Class->StartPitch || PrimaryFacing.Current() != Start_Face())) {
				BarrelPitch.Set_Desired(Class->StartPitch);
				PrimaryFacing.Set_Desired(Start_Face());
				return(1);
			}

			if (Class->AuxSound2 != VOC_NONE) {
				Sound_Effect(Class->AuxSound2, PositionCoord);
			}

			Status = HOLDING;
			break;

		case HOLDING:
			Transmit_To_All(RADIO_OVER_OUT);
			if (!IsTethered) {

				/*
				**	The crew will evacuate from the building. The number of crew
				**	members leaving is equal to the unrecovered cost of the building
				**	divided by 100 (the typical cost of a minigunner infantryman).
				*/
				// Only a structure packing up into its vehicle keeps its crew; a sold construction yard releases
				// its crew like any other (Mission_Selling, 0x449C30).
				if (ArchiveTarget == NULL || Class->UndeploysInto == NULL) {
					int count = How_Many_Survivors();
					bool engineer = false;

					const Cell * list = Occupy_List();
					const Cell * occupy = list;
					int num_cells = 0;
					while (*occupy != REFRESH_EOL) {
						num_cells++;
						occupy++;
					}

					if ((Class->IsInfantryAbsorb || Class->IsUnitAbsorb) && !Class->Is_Tunnel_Entrance()) {
						Release_Passengers_On_Sale(list, num_cells);
					}

					while (count) {

						/*
						**	Ensure that the player only gets ONE engineer and not from a captured
						**	construction yard.
						*/
						const InfantryTypeClass * typ = Crew_Type();
						int attempts = 0;
						while (typ != NULL && typ->IsEngineer && engineer) {
							// Crew.EngineerChance=100 would otherwise never name a second survivor.
							typ = ++attempts < 100 ? Crew_Type() : NULL;
						}
						if (typ == NULL) {
							// A survivor with no type is left out, and the rest still come out, as the destroyed-structure path does.
							count--;
							continue;
						}
						if (typ->IsEngineer) engineer = true;

						InfantryClass * infantry = NULL;
						if (typ != NULL) infantry = new InfantryClass(typ, House);
						if (infantry != NULL) {
							ScenarioInit++;

							/*
							 * The exit point is biased 36 leptons south of the cell center.
							 */
							Cell newcell = PositionCell + list[Scen->RandomNumber(0, num_cells - 1)];
							Coord coord = Coord(newcell) + Coord(0, 36, 0);
							coord = Map[coord].Closest_Free_Spot(coord, false);

							if (coord != COORD_NONE && infantry->Unlimbo(coord, DIR_N)) {
								if (infantry->Class->IsNominal) infantry->IsTechnician = true;
								ScenarioInit--;
								infantry->Scatter(COORD_NONE, true);
								ScenarioInit++;
								infantry->Assign_Mission(MISSION_MOVE);
							} else {
								delete infantry;
							}
							ScenarioInit--;
						}
						count--;
					}
				}

				// A one-cell structure that packs into a vehicle makes neither sound (BuildingClass::IsStrange, 0x457620).
				bool const strange = Class->UndeploysInto != NULL && Class->Width() == 1 && Class->Height() == 1;
				if (House->Is_Player_Control() && !strange) {
					if (!undeploys) {
						Sound_Effect(Class->TechnoKeys->SellSound != VOC_NONE ? Class->TechnoKeys->SellSound : Rule->SellSound, PositionCoord);
					}
					Sound_Effect(Class->PackupSound, PositionCoord);
				}
				Status = DURING;
				Begin_Mode(BSTATE_CONSTRUCTION);
				//Detach_All(true);
				//Transmit_Message(RADIO_OVER_OUT);
				IsReadyToCommence = false;

				if (selected) {
					Select();
				}
				break;
			}
			//Transmit_Message(RADIO_RUN_AWAY);
			break;

		case DURING:
			if (IsReadyToCommence) {
				House->IsRecalcNeeded = true;
				Assign_Target(NULL);
				if (IsOwnedByPlayer && !Class->TechnoKeys->EvaSold.empty()) {
					if (Class->UndeploysInto == NULL || ArchiveTarget == NULL) Speak_Eva(Class->TechnoKeys->EvaSold.c_str());
				} else if (IsOwnedByPlayer && (Class->UndeploysInto == NULL || (Class->PhobosKeys.IsSoldUndeployed && !undeploys))) {
					Speak(VOX_STRUCTURE_SOLD);
				}

				/*
				**	Construction yards that deconstruct, really just revert back
				**	to an MCV.
				*/
				// A deployed slave miner moving on to new ore packs up for any owner.
				if (undeploys) {

					if (Class->IsArtillary && (BarrelPitch.Current() != Class->StartPitch || PrimaryFacing.Current() != Start_Face())) {
						BarrelPitch.Set_Desired(Class->StartPitch);
						PrimaryFacing.Set_Desired(Start_Face());
						return(1);
					}

					Coord const place = Class->Vehicle_On_Corner() ? PositionCoord : Coord_Snap(Adjacent_Cell(PositionCoord, DIR_SE));
					if (!Undeploy_Cell_Ready(place.As_Cell())) {
						return(1);
					}
					UndeployWaitStart = 0;

					UnitClass * unit;
					{
						ScenarioInitScope const scope;
						unit = new UnitClass(Class->UndeploysInto, House);
					}
					if (unit != NULL) {

						/*
						**	Unlimbo the MCV onto the map. The MCV should start in the same
						**	health condition that the construction yard was in.
						*/
						double ratio = HealthRatio;
						int money = Refund_Amount();
						AbstractClass * arch = ArchiveTarget;

						if (LightSource != NULL) {
							LightSource->Disable();
						}

						DynamicVectorClass<TechnoClass *> targetters;

						/*
						 * Collect everything that was targeting this building so that it
						 * can be retargeted onto the undeployed unit. Engineers that were
						 * trying to capture the building just lose their target.
						 */
						for (i = 0; i < Technos.Count(); i++) {
							TechnoClass * tptr = Technos[i];
							if (tptr->TarCom != NULL && tptr->TarCom->RTTI == RTTI_BUILDING && tptr->TarCom == this && tptr->IsActive && tptr != this && tptr != unit) {
								if (tptr->RTTI == RTTI_INFANTRY && ((InfantryTypeClass *)tptr->TClass)->IsEngineer) {
									tptr->Assign_Target(NULL);
								} else {
									targetters.Add(tptr);
								}
							}
						}

						// Leaving the map ends every tie to the structure.
						Hand_Over_Mind_Control(*this, *unit);

						Limbo();
						Dir256 dir = Class->Deploy_Facing();
						if (unit->Unlimbo(place, dir)) {
							Transfer_Slaves(unit);
							unit->Strength = (int)(unit->Class_Of()->MaxStrength * ratio);
							unit->Strength = std::max(unit->Strength, 1);
							unit->ActLike = ActLike;
							unit->Group = Group;
							unit->Veterancy.Experience = Veterancy.Experience;
							unit->Shield.Take_Over(unit, Shield, false);
							Show_Mind_Control(*unit);
							unit->AttachedEffects.Phobos.Take_Over(unit, this);
							Hand_Over_Protection(*this, *unit);
							if (Are_Ares_Rules()) {
								unit->Take_Over_Bomb(*this);
							}
							unit->LimpetType = LimpetType;
							unit->LimpetSpeedFactor = LimpetSpeedFactor;

							if (Class->IsArtillary || Class->IsJuggernaut) {
								unit->BarrelPitch.Set(Class->StartPitch);
							}

							/*
							**	Lift the move destination from the building and assign
							**	it to the unit.
							*/
							if (arch != NULL) {
								unit->Assign_Destination(arch);
								unit->Assign_Mission(MISSION_MOVE);
							}

							if (Tag != NULL) {
								unit->Attach_Tag(Tag);
								Tag->AttachCount--;
								Tag = NULL;
							}

							if (selected) {
								unit->Select();
							}

							for (i = 0; i < targetters.Count(); i++) {
								targetters[i]->Assign_Target(unit);
							}

						} else {
							Hand_Over_Mind_Control(*unit, *this);

							/*
							**	If, for some strange reason, the MCV could not be placed on the
							**	map, then give the player some money to compensate.
							*/
							House->Refund_Money(money);
						}
					} else {
						House->Refund_Money(Refund_Amount());
					}
					Detach_All();
					Delete_Me();
					Adjust_House_Power(House);

				} else {

					#if 0
					/*
					**	Selling off a gap generator will cause the cells it affects
					**	to stop being jammed.
					*/
					if (*this == STRUCT_GAP) {
						Remove_Gap_Effect();
					}
					#endif

					/*
					**	A sold building still counts as a kill, but it just isn't directly
					**	attributed to the enemy.
					*/
					WhoLastHurtMe = HOUSE_NONE;
					Record_The_Kill(NULL);

					if (LightSource != NULL) {
						LightSource->Disable();
					}

					/*
					**	The player gets part of the money back for the sell.
					*/
					House->Refund_Money(Refund_Amount());
					//House->Stole(-Refund_Amount());
					Limbo();

					StorageClass *storage = &Storage;
					int i = storage->First_Used_Slot();
					while (i != -1) {
						int amount = storage->Decrease_Amount(storage->Get_Amount(i), i);
						House->Harvested(amount, TiberiumType(i));
						i = storage->First_Used_Slot();
					}

					/*
					**	Finally, delete the building from the game.
					*/
					Delete_Me();

					Adjust_House_Power(House);
					Collapse_Cloak_Field();
				}
			}
			break;

		default:
			break;
	}
	return(1);
}


/***********************************************************************************************
 * BuildingClass::Mission_Attack -- Handles attack mission for building.                       *
 *                                                                                             *
 *    Buildings that can attack are processed by this attack mission state machine.            *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns with the number of game frames to delay before calling this routine        *
 *          again.                                                                             *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/25/1995 JLB : Created.                                                                 *
 *   02/22/1996 JLB : SAM doesn't lower back into ground.                                      *
 *=============================================================================================*/
int BuildingClass::Do_MISSION_ATTACK(void)
{
	AircraftClass *air;

	if (Class->IsSAM) {
		switch (Status) {

			/*
			**	This is the target tracking state of the launcher. It will rotate
			**	to face the current TarCom of the launcher.
			*/
			case SAM_READY:
				if ((Class->IsPowered && Class->Drain > 0 && House->Power_Fraction() < 1)) {
					return(1);
				}
				//if (TarCom == NULL || !Is_Target_Aircraft(TarCom) || As_Aircraft(TarCom)->Height == 0) {
				air = dynamic_cast<AircraftClass *>(TarCom);
				if (TarCom == NULL || !air || air->Height == 0) {
					Assign_Target(NULL);
					Status = SAM_READY;
					Assign_Mission(MISSION_GUARD);
					Commence();
					return(1);
				} else {
					if (!PrimaryFacing.Is_Rotating()) {
						if (DIR_STEP_8 >= (PrimaryFacing.Current() - Aim_Direction(TarCom))) {
							Status = SAM_FIRING;
						} else {
							PrimaryFacing.Set_Desired(Aim_Direction(TarCom));
						}
					}
				}
				return(1);

			/*
			**	The launcher is in the process of firing.
			*/
			case SAM_FIRING:
				air = dynamic_cast<AircraftClass *>(TarCom);
				//if (TarCom == NULL || !Is_Target_Aircraft(TarCom) || As_Aircraft(TarCom)->Height == 0) {
				if (TarCom == NULL || !air || air->Height == 0) {
					Assign_Target(NULL);
					Status = SAM_READY;
				} else {
					FireErrorType error = Can_Fire(TarCom, 0);
					if (error == FIRE_ILLEGAL || error == FIRE_CANT || error == FIRE_RANGE) {
						Assign_Target(NULL);
						Status = SAM_READY;
					} else {
						if (error == FIRE_FACING) {
							Status = SAM_READY;
						} else {
							if (error == FIRE_OK) {
								Fire_At(TarCom, 0);
								Fire_At(TarCom, 1);
								Status = SAM_READY;
							}
						}
					}
				}
				return(1);

			default:
				break;
		}

		return(Current_Mission_Control().AA_Delay() + Random_Pick(0, 2));

	}

	if (TarCom == NULL) {
		Assign_Target(NULL);
		SupportingPrisms = 0;
		Assign_Mission(MISSION_GUARD);
		Commence();
		return(1);
	}

	int primary = What_Weapon_Should_I_Use(TarCom);
	IsReadyToCommence = true;

	FireErrorType fire = Can_Fire(TarCom, primary);

	if (fire == FIRE_FACING && Is_Turret_Equipped()) {
		DirType dir = Aim_Direction(TarCom);
		DirType dir2(Class->IsTurretAnimAVoxel ? DIR_MIN : DIR_STEP_32);
		if (dir2 < (PrimaryFacing.Current() - dir) && Class->IsTurretAnimAVoxel && DIR_STEP_128 >= (PrimaryFacing.Current() - dir)) {
			PrimaryFacing.Set(dir);
			fire = Can_Fire(TarCom, primary);
		}
	}

	auto spin_up = [this]() {
		Gattling_Rate_Up(MissionAccumulateTime);
		MissionAccumulateTime = 0;
	};
	auto animate_turret = [this, spin_up]() {
		if (Class->IsGattling) {
			spin_up();
		} else {
			TurretAnimFrame++;
		}
	};

	/*
	 * As BuildingClass::Mission_Attack (0x44ACF0): a gattling weapon spins up for the frames
	 * since the last call while it fires, faces or rearms, and spins down when it loses its
	 * target, is busy or is cloaked. The turret of any other structure animates while it
	 * fires or rearms.
	 */
	switch (fire) {
		case FIRE_ILLEGAL:
		case FIRE_CANT:
		case FIRE_RANGE:
		case FIRE_AMMO:
			Assign_Target(NULL);
			if (Class->IsGattling) {
				Gattling_Rate_Down(MissionAccumulateTime);
			}
			Assign_Mission(MISSION_GUARD);
			Commence();
			break;

		// FIRE_FACING comes only from a target-holding Can_Fire, so TarCom is not null here.
		case FIRE_FACING:
			PrimaryFacing.Set_Desired(Aim_Direction(TarCom));
			if (Class->IsGattling) {
				spin_up();
			}
			return(2);

		// Can_Fire returns FIRE_REARM for a charging prism before it checks the target, so TarCom may be null here.
		case FIRE_REARM:
			if (TarCom != NULL) {
				PrimaryFacing.Set_Desired(Aim_Direction(TarCom));
			}
			animate_turret();
			return(2);

		case FIRE_BUSY:
			if (Class->IsGattling) {
				Gattling_Rate_Down(MissionAccumulateTime);
				MissionAccumulateTime = 0;
			}
			return(1);

		case FIRE_CLOAKED:
			Do_Uncloak();
			if (Class->IsGattling) {
				Gattling_Rate_Down(MissionAccumulateTime);
			}
			break;

		case FIRE_OK:
			if (UpgradeLevel != 0 && Upgrades[0] != NULL) {
				if (Upgrades[0]->Is_Two_Shooter()) {
					Fire_At(TarCom, 0);
					Fire_At(TarCom, 1);
				}
			} else if (Uses_Ares_Prism() && PrismRules::Fires(Prism_Role())) {
				// A firing tower fires its Primary, or its Secondary while overpowered (Ares Overpowerable).
				Ares_Prism_Charge(IsOverpowered && SecondaryWeapon != NULL ? 1 : 0);
			} else if ((Class->IsAnimDelayedFire && (BurstIndex == 0 || Class->PhobosKeys.IsAnimDelayedBurst)) || (Class == Rule->PrismType && Rule->PrismType != NULL)) {
				Prism_Charge(Class == Rule->PrismType ? 0 : primary);
			} else {
				PhobosState.TurretAnim.Start_Firing(Class->PhobosKeys.TurretFrames, !Is_Powered_On());
				Fire_At(TarCom, primary);
			}
			animate_turret();
			return(1);

		default:
			break;
	}
	MissionAccumulateTime = 0;
	if (TarCom != NULL) {
		PrimaryFacing.Set_Desired(Aim_Direction(TarCom));
	}
	return(1);
}


/***********************************************************************************************
 * BuildingClass::Mission_Harvest -- Handles refinery unloading harvesters.                    *
 *                                                                                             *
 *    This state machine handles the refinery when it unloads the harvester.                   *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns with the number of game frames to delay before calling this routine        *
 *          again.                                                                             *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/25/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
int BuildingClass::Do_MISSION_HARVEST(void)
{
	/// This state machine was removed in Tiberian Sun.
	#if 0
	//assert(IsActive);

	enum {
		INITIAL,					// Dock the Tiberium cannister.
		WAIT_FOR_DOCK,			// Waiting for docking to complete.
		MIDDLE,					// Offload "bails" of tiberium.
		WAIT_FOR_UNDOCK		// Waiting for undocking to complete.
	};
	switch (Status) {
		case INITIAL:
			Status = WAIT_FOR_DOCK;
			break;

		case WAIT_FOR_DOCK:
			if (IsReadyToCommence) {
				IsReadyToCommence = false;
				Status = MIDDLE;
			}
			break;

		case MIDDLE:
			if (IsReadyToCommence) {
				IsReadyToCommence = false;

				/*
				**	Force any bib squatters to scatter.
				*/
				Map[Adjacent_Cell(Center_Coord().As_Cell(), DIR_S)].Incoming(0, true, true);

				FootClass * techno = Attached_Object();
				if (techno) {
					int bail = techno->Offload_Tiberium_Bail();

					if (bail) {
						House->Harvested(bail);
						if (techno->Tiberium_Load() > 0) {
							return(1);
						}
					}
				}
				Status = WAIT_FOR_UNDOCK;
			}
			break;

		case WAIT_FOR_UNDOCK:
			if (IsReadyToCommence) {

				/*
				**	Detach harvester and go back into idle state.
				*/
				Assign_Mission(MISSION_GUARD);
			}
			break;

		default:
			break;
	}
	#endif
	return(BASECLASS::Do_MISSION_HARVEST());
}


// The docked aircraft, when its type sets its own ReloadRate (Ares); NULL for anything else.
static AircraftClass * Own_Rate_Aircraft(TechnoClass * docked)
{
	AircraftClass * aircraft = docked != NULL ? docked->As_AircraftClass() : NULL;
	return(aircraft != NULL && aircraft->Class->ReloadRate >= 0.0 ? aircraft : NULL);
}


static int Own_Reload_Delay(AircraftClass const * aircraft)
{
	return(std::max(int(aircraft->Class->ReloadRate * TICKS_PER_MINUTE), 1));
}


/***********************************************************************************************
 * BuildingClass::Mission_Repair -- Handles the repair (active) state for building.            *
 *                                                                                             *
 *    This state machine is used when the building is active in some sort of repair or         *
 *    construction mode. The construction yard will animate. The repair facility will repair   *
 *    anything that it docked on it.                                                           *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns with the number of game frames to delay before calling this routine again. *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/25/1995 JLB : Created.                                                                 *
 *   06/25/1995 JLB : Handles repair facility                                                  *
 *   07/29/1995 JLB : Repair rate is controlled by power rating.                               *
 *=============================================================================================*/
int BuildingClass::Do_MISSION_REPAIR(void)
{
	enum {
		INITIAL,
		IDLE,
		DURING
	};

	// A bunker steps its vehicle's entry every 15 frames (BuildingClass::Mission_Repair, 0x44B780), or as BunkerStateUpdateDelay (Phobos) says.
	if (Class->IsBunker) {
		Update_Bunker();
		bool const under_way = BunkerState > BUNKER_IDLE && BunkerState < BUNKER_BUNKERED;
		return(under_way ? std::max(1, Class->PhobosKeys.BunkerStateUpdateDelay.value_or(Rule->PhobosKeys.BunkerStateUpdateDelay)) : 15);
	}

	if (Class->IsConstructionYard) {
		switch (Status) {
			case INITIAL:
				Begin_Mode(BSTATE_ACTIVE);
				Begin_Anim(BANIM_PRE_PRODUCTION, Is_Damaged_Art());
				Status = DURING;
				break;

			case DURING:
				if (!In_Radio_Contact()) {
					Assign_Mission(MISSION_GUARD);
					End_Anim(BANIM_PRE_PRODUCTION);
				}
				break;

			default:
				break;
		}
		return(1);
	}

	if (Class->IsHospital) {
		switch (Status) {
			case INITIAL:
				Status = DURING;
				IsReadyToCommence = false;
				BuildingStage.Set_Stage(0);
				BuildingStage.Set_Rate(1);

				// An unlimited hospital (Ammo=-1, the default) keeps its ammo, as gamemd does (Mission_Repair, 0x44BA44).
				if (Class->MaxAmmo != -1) {
					Ammo--;
					Ammo = std::max(Ammo, 0);
				}
				break;

			case DURING:
				BuildingStage.Graphic_Logic();
				if (BuildingStage.Fetch_Stage() >= (Class->PhobosKeys.UnitsRepairRate.value_or(Rule->IRepairRate) * TICKS_PER_MINUTE)) {
					IsReadyToCommence = false;
					BuildingStage.Set_Stage(0);
					RadioMessageType radio = Transmit_Message(RADIO_REPAIR);
					if (radio != RADIO_NEGATIVE) {
						if (radio != RADIO_ALL_DONE) {
							return(1);
						}
						// Gamemd (Mission_Repair, 0x44B960) raises the repair event for a player's building and speaks only when it is created.
						if (House->Is_Player_Control() && Submit_Radar_Event(RADAREVENT_REPAIR, Center_Coord().As_Cell())) {
							Speak(VOX_UNIT_REPAIRED);
						}
					}
					Exit_Object(Cargo.Detach_Object());
					Assign_Mission(MISSION_GUARD);
				}
				return(1);

			default:
				break;
		}

		return(Current_Mission_Control().Normal_Delay());
	}

	if (Class->IsArmory) {
		switch (Status) {
			case INITIAL:
				Status = DURING;
				IsReadyToCommence = false;
				BuildingStage.Set_Stage(0);
				BuildingStage.Set_Rate(1);
				Ammo--;
				Ammo = std::max(Ammo, 0);
				break;

			case DURING:
				BuildingStage.Graphic_Logic();
				if (BuildingStage.Fetch_Stage() >= (Rule->IRepairRate * TICKS_PER_MINUTE)) {
					FootClass *contact = (FootClass *)Contact_With_Whom();
					if (contact->Veterancy.Is_Dumbass()) {
						contact->Veterancy.Set_Veteran(true);
					} else {
						contact->Veterancy.Set_Elite(true);
					}
					Exit_Object(Cargo.Detach_Object());
					Assign_Mission(MISSION_GUARD);
				}

			default:
				break;
		}

		return(Current_Mission_Control().Normal_Delay());
	}

	if (Class->IsCanUnitRepair) {
		// Mission_Repair serves only the first contact (BuildingClass::Mission_Repair, 0x44B780).
		int const repair_slots = std::min(Link_Count(), 1);
		switch (Status) {
			case INITIAL:
				{
					if (!In_Radio_Contact()) {
						Return_Bay_Anims_To_Idle();
						Assign_Mission(MISSION_GUARD);
						return(1);
					}
					IsReadyToCommence = false;
					bool ready = false;
					for (int slot = 0; slot < repair_slots; slot++) {
						FootClass * tech = (FootClass *)Link(slot);
						if (tech == NULL) {
							continue;
						}
						int distance = 100;

						/*
						**	BG: If the unit to repair is an aircraft, and the aircraft is
						**	fixed-wing, and it's landed, be much more liberal with the
						**	distance check.  Fixed-wing aircraft are very inaccurate with
						**	their landings.
						*/
						ClassID const clsid = Locomotion_Class_ID(tech->Locomotion.get());
						bool wide_reach = clsid == ClassID_HoverLocomotion || clsid == ClassID_ShipLocomotion;
						if (wide_reach) {
							distance = 200;
						}
						// A dock is not always at the structure's center; the Soviet depot's is half a cell off.
						if (Transmit_Message(RADIO_NEED_TO_MOVE, tech) == RADIO_ROGER && Gamemd_Distance(Docking_Coord_For(tech), tech->Center_Coord()) < distance) {
							ready = true;
							continue;
						}
						if (!IonStormClass::Is_Ion_Storm_Active()) {
							tech->Locomotion->Power_On();
						}
					}
					if (ready) {
						Status = IDLE;
						return(TICKS_PER_SECOND/4);
					}
					break;
				}

			case IDLE:
				{
					bool any_docked = false;
					bool quick = false;
					for (int slot = 0; slot < repair_slots; slot++) {
						FootClass * radio = (FootClass *)Link(slot);
						if (radio == NULL) {
							continue;
						}
						any_docked = true;

						if (Gamemd_Distance(Docking_Coord_For(radio), radio->Center_Coord()) < 200) {
							if (radio->Locomotion->Is_Powered()) {
								if (!radio->Locomotion->Is_Moving()) {
									radio->Locomotion->Power_Off();
								}
								quick = true;
								continue;
							}
							if (radio->NavCom != NULL) {
								Set_Ref(radio, radio->NavCom, NULL);
							}
						}

						if (Transmit_Message(RADIO_NEED_TO_MOVE, radio) == RADIO_ROGER) {
							TechnoClass * client = radio;
							bool damaged = client->HealthRatio < Rule->ConditionGreen;
							bool manual_reload = client->TClass->IsManualReload;
							RadioMessageType msg = Transmit_Message(RADIO_REPAIR, client);
							bool roger = msg == RADIO_ROGER;
							bool all_done = msg == RADIO_ALL_DONE;
							if (!damaged && !manual_reload || !roger && !all_done) {
								if (((FootClass *)client)->HealthRatio == Rule->ConditionGreen) {
									if (!((FootClass *)client)->Locomotion->Is_Powered()) {
										FootClass * mover = radio;
										mover->Locomotion->Power_On();
										if (mover->ArchiveTarget != NULL && !mover->House->Is_Human_Player()) {
											mover->Assign_Mission(MISSION_MOVE);
											mover->Assign_Destination(mover->ArchiveTarget);
											mover->ArchiveTarget = NULL;
											Set_Ref(mover, mover->NearbyObject, NULL);
											Transmit_Message(RADIO_OVER_OUT, mover);
										} else {
											Cell const exit = Depot_Exit_Cell(mover);
											if (exit != CELL_NONE) {
												mover->Assign_Mission(MISSION_MOVE);
												mover->Assign_Destination(&Map[exit]);
												mover->ArchiveTarget = NULL;
												Transmit_Message(RADIO_OVER_OUT, mover);
												Set_Ref(mover, mover->NearbyObject, NULL);
											}
										}
									}
								}
							} else {

								/*
								**	If the object over the repair bay is marked as useless, then
								**	sell it back to get some money.
								*/
								if (client->IsUseless && !client->House->Is_Human_Player()) {
									client->Sell_Back(1);
									Status = INITIAL;
									IsReadyToCommence = true;
								} else {
									if (IsOwnedByPlayer) Speak(VOX_REPAIRING);
									Status = DURING;
									// gamemd's Mission_Repair (0x44B780) starts special slot one here, and not the production slot.
									Begin_Anim(BANIM_SPECIAL_ONE, Is_Damaged_Art());
									End_Anim(BANIM_ACTIVE_ONE);
									// gamemd's BuildingClass::Mission_Repair (0x44B780) also destroys the idle animation at the repair start.
									End_Anim(BANIM_IDLE);
									IsReadyToCommence = false;
									BuildingStage.Set_Stage(0);
									BuildingStage.Set_Rate(1);
								}
							}
						} else if (!IonStormClass::Is_Ion_Storm_Active() && !radio->Locomotion->Is_Powered()) {
							radio->Locomotion->Power_On();
						}
					}
					if (!any_docked) {
						if (Anims[BANIM_PRODUCTION] || Anims[BANIM_SPECIAL_TWO]) {
							Begin_Anim(BANIM_SPECIAL_THREE, Is_Damaged_Art());
							Begin_Anim(BANIM_ACTIVE_ONE, Is_Damaged_Art());
							End_Anim(BANIM_PRODUCTION);
							End_Anim(BANIM_SPECIAL_TWO);
						}
						Assign_Mission(MISSION_GUARD);
						return(1);
					}
					if (quick) {
						return(1);
					}
				}
				break;

			case DURING:
				if (!In_Radio_Contact()) {
					Return_Bay_Anims_To_Idle();
					Status = IDLE;
					return(1);
				}

				BuildingStage.Graphic_Logic();

				/*
				**	Check to see if the repair light blink has completed and the attached
				**	unit is not doing something else. If these conditions are favorable,
				**	the repair can proceed another step.
				*/
				if (BuildingStage.Fetch_Stage() >= (Class->PhobosKeys.UnitsRepairRate.value_or(Rule->URepairRate) * TICKS_PER_MINUTE)) {
					bool stepped = false;
					for (int slot = 0; slot < repair_slots; slot++) {
						TechnoClass * docked = Link(slot);
						if (docked == NULL || Transmit_Message(RADIO_NEED_TO_MOVE, docked) != RADIO_ROGER) {
							continue;
						}
						if (!stepped) {
							stepped = true;
							IsReadyToCommence = false;
							BuildingStage.Set_Stage(0);
						}

						/*
						**	Tell the attached unit to repair one step. It will respond with how
						**	it fared.
						*/
						switch (Transmit_Message(RADIO_REPAIR, docked)) {

							/*
							**	The repair step proceeded smoothly. Proceed normally with the
							**	repair process.
							*/
							case RADIO_ROGER:
								break;

							/*
							**	The repair operation was aborted because of some reason. Presume
							**	that the reason is because of low cash.
							*/
							case RADIO_CANT:
								if (IsOwnedByPlayer) Speak(VOX_NO_CASH);
								Return_Bay_Anims_To_Idle();
								Status = IDLE;
								break;

							/*
							**	The repair step resulted in a completely repaired unit.
							*/
							case RADIO_ALL_DONE:
							default:
								{
									// Only the local player's own depot raises the event (BuildingClass::Mission_Repair, the test at 0x44BD96).
									if (IsOwnedByPlayer && Submit_Radar_Event(RADAREVENT_REPAIR, Center_Coord().As_Cell())) Speak(VOX_UNIT_REPAIRED);
									Return_Bay_Anims_To_Idle();
									Status = IDLE;

									FootClass * foot = dynamic_cast<FootClass *>(docked);
									if (foot->ArchiveTarget != NULL && !foot->House->Is_Human_Player()) {
										foot->Assign_Mission(MISSION_MOVE);
										foot->Assign_Destination(foot->ArchiveTarget);
										foot->ArchiveTarget = NULL;
										Transmit_Message(RADIO_OVER_OUT, foot);
										Set_Ref(foot, foot->NearbyObject, NULL);
									} else {
										Cell const exit = Depot_Exit_Cell(foot);
										if (exit != CELL_NONE) {
											foot->Assign_Mission(MISSION_MOVE);
											foot->Assign_Destination(&Map[exit]);
											Transmit_Message(RADIO_OVER_OUT, foot);
											Set_Ref(foot, foot->NearbyObject, NULL);
										}
									}
								}
								break;

						}
					}
				}
				return(1);

			default:
				break;
		}
		return(Current_Mission_Control().Normal_Delay());
	}

	/*
	**	A rearming pad serves every docked object each pass (BuildingClass::Mission_Repair,
	**	0x44B780): one that is ready and undamaged is released to guard, a sleeping one is
	**	reloaded or else repaired, and any other one still on its dock is put to sleep first.
	**	An aircraft whose type sets its own ReloadRate (Ares) gets its rounds on its own timer
	**	between the passes, and is repaired on the passes once it is full.
	*/
	if (Class->IsCanUnitReload) {
		int const pass_delay = int(Rule->ReloadRate * TICKS_PER_MINUTE);
		bool own_rate_docked = false;
		for (int slot = 0; slot < Link_Count(); slot++) {
			if (Own_Rate_Aircraft(Link(slot)) != NULL) {
				own_rate_docked = true;
			}
		}
		bool const pass = (!own_rate_docked && !(Class->PhobosKeys.UnitsRepairRate.value_or(-1.0) >= 0.0)) || Frame >= PadPassFrame;
		// With Units.RepairRate (Phobos) the pad repairs at that rate instead of on its reloading passes, or not at all below zero.
		bool const own_repairs = Class->PhobosKeys.UnitsRepairRate.has_value();
		int const repair_rate = own_repairs && *Class->PhobosKeys.UnitsRepairRate >= 0.0 ? std::max(1, (int)(*Class->PhobosKeys.UnitsRepairRate * TICKS_PER_MINUTE)) : 0;
		if (repair_rate > 0 && Frame >= PhobosState.PadRepairFrame) {
			PhobosState.PadRepairFrame = (Frame / repair_rate + 1) * repair_rate;
			for (int slot = 0; slot < Link_Count(); slot++) {
				TechnoClass * docked = Link(slot);
				if (docked != NULL && !docked->In_Air() && docked->Strength < docked->TClass->MaxStrength && Transmit_Message(RADIO_NEED_TO_MOVE, docked) == RADIO_ROGER) {
					Transmit_Message(RADIO_REPAIR, docked);
				}
			}
		}
		int next_reload = std::numeric_limits<int>::max();
		bool serving = false;
		for (int slot = 0; slot < Link_Count(); slot++) {
			TechnoClass * docked = Link(slot);
			if (docked == NULL) {
				continue;
			}
			AircraftClass * own_rate = Own_Rate_Aircraft(docked);
			if (own_rate == NULL && !pass) {
				serving = true;
				continue;
			}
			// What the pass does for an object that is full: with repairs at a rate of their own, it waits for them to finish.
			auto Needs_Repair = [&](void) {
				if (!own_repairs) {
					return(Transmit_Message(RADIO_REPAIR, docked) == RADIO_ROGER);
				}
				return(repair_rate > 0 && docked->Strength < docked->TClass->MaxStrength);
			};
			bool release = Transmit_Message(RADIO_PREPARED, docked) == RADIO_ROGER && docked->Strength == docked->TClass->MaxStrength;
			if (!release && docked->Get_Mission() != MISSION_ENTER && Transmit_Message(RADIO_NEED_TO_MOVE, docked) == RADIO_ROGER) {
				serving = true;
				if (docked->Get_Mission() != MISSION_SLEEP) {
					docked->Assign_Mission(MISSION_SLEEP);
					if (own_rate != NULL) {
						own_rate->PadReloadFrame = Frame + Own_Reload_Delay(own_rate);
					}
				} else if (own_rate == NULL) {
					release = Transmit_Message(RADIO_RELOAD, docked) != RADIO_ROGER && !Needs_Repair();
				} else if (own_rate->Ammo < own_rate->Class->MaxAmmo) {
					if (Frame >= own_rate->PadReloadFrame) {
						Transmit_Message(RADIO_RELOAD, docked);
						own_rate->PadReloadFrame = Frame + Own_Reload_Delay(own_rate);
					}
				} else if (pass) {
					release = !Needs_Repair();
				}
				if (own_rate != NULL && own_rate->Ammo < own_rate->Class->MaxAmmo) {
					next_reload = std::min(next_reload, own_rate->PadReloadFrame - Frame);
				}
			}
			if (release) {
				docked->Enter_Idle_Mode(false, true);
				docked->Set_Mission(MISSION_GUARD);
				// Without this an aircraft released as its landing starts takes up no later order; gamemd leaves it so.
				if (docked->RTTI == RTTI_AIRCRAFT) {
					static_cast<AircraftClass *>(docked)->Allow_New_Mission();
				}
				docked->Advance_Waypoint_Path();
			}
		}
		if (serving) {
			if (pass) {
				PadPassFrame = Frame + pass_delay;
			}
			if (!own_rate_docked && repair_rate == 0) {
				return(pass_delay);
			}
			int const next_repair = repair_rate > 0 ? PhobosState.PadRepairFrame - Frame : std::numeric_limits<int>::max();
			return(std::max(std::min({next_reload, next_repair, PadPassFrame - Frame}), 1));
		}
		Assign_Mission(MISSION_GUARD);
		return(3);
	}
	return(TICKS_PER_SECOND);
}


void BuildingClass::Return_Bay_Anims_To_Idle(void)
{
	// Keep this order: ending BANIM_PRODUCTION starts BANIM_IDLE, so both ends run before the Begin calls.
	End_Anim(BANIM_PRODUCTION);
	End_Anim(BANIM_SPECIAL_TWO);
	Begin_Anim(BANIM_SPECIAL_THREE, Is_Damaged_Art());
	Begin_Anim(BANIM_ACTIVE_ONE, Is_Damaged_Art());
}


/***********************************************************************************************
 * BuildingClass::Mission_Missile -- State machine for nuclear missile launch.                 *
 *                                                                                             *
 *    This handles the Temple of Nod launching its nuclear missile.                            *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns with the number of frames to delay before calling this routine again.      *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/04/1995 JLB : Commented.                                                               *
 *=============================================================================================*/
int BuildingClass::Do_MISSION_MISSILE(void)
{
	if (Class->IsNukeSilo) {
		enum {
			INITIAL,
			DOOR_OPENING,
			LAUNCH_UP,
			LAUNCH_DOWN,
			DONE_LAUNCH
		};

		switch (Status) {

			/*
			**	The initial case starts the door opening. The missile does not wait for the
			**	door: the cases run on into the launch in the same frame, as in gamemd's
			**	BuildingClass::Mission_Missile (0x44C980). The door only holds open if it was
			**	already ready when this case ran.
			*/
			case INITIAL:
				IsReadyToCommence = false;
				Begin_Mode(BSTATE_ACTIVE);	// open the door
				Start_Psi_Warning();
				Status = DOOR_OPENING;
				[[fallthrough]];

			case DOOR_OPENING:
				if (IsReadyToCommence) {
					Begin_Mode(BSTATE_AUX1);	// hold the door open
				}
				Status = LAUNCH_UP;
				[[fallthrough]];

			/*
			**	This launches the missile into the air.
			*/
			case LAUNCH_UP:
				{
					//Cell center = Center_Coord().As_Cell();
					Cell center = Center_Coord();
					//Cell cell = Cell( Cell_X(center), 1);
					AbstractClass * targ = &Map[House->NukeDest];
					SuperWeaponTypeClass const * launched = SuperWeaponTypes[LastSuperWeaponIndex];
					// The WeaponType missile climbs and drops Nuke.Payload on the target (BulletClass::Nuke_Maker). With neither, nothing is launched.
					WeaponTypeClass const * weap = launched->Weapon != NULL ? launched->Weapon : launched->Keys.NukePayload;
					BulletClass * bullet = NULL;
					if (weap != NULL) {
						bool const carrier = weap->WarheadPtr != NULL && weap->WarheadPtr->IsNukeMaker;
						WarheadTypeClass const * warhead = carrier ? weap->WarheadPtr : launched->Keys.Payload_Warhead(*weap);
						int const strike_damage = carrier ? weap->Attack : launched->Keys.Payload_Damage(*weap);
						bullet = Create_Bullet(weap->Bullet, targ, this, strike_damage, warhead, MPH_LIGHT_SPEED, true);
					}
					if (bullet) {
						bullet->NukeSuper = launched->HeapID;
						// The warning passes to the missile bullet and stays up until that bullet is removed.
						if (PsiWarnAnim != NULL) {
							Set_Ref(PsiWarnAnim, PsiWarnAnim->AttachedBullet, bullet);
							bullet->IsNamedByAnim = true;
							PsiWarnAnim = NULL;
						}
						bullet->Limbo();
						Coord launch = Turret_Coord(0);	// PrimaryFirePixelOffset, the center of the pad (0x44CB46)
						/*
						 * The nuke takes off straight up (pitch DIR_N).
						 */
						if (!bullet->Unlimbo(launch, TVelocity3D<double>(DirType(DIR_N), DirType(DIR_N), 10))) {
							delete bullet;
						} else {
							// A super weapon's Nuke.TakeOff (Ares) replaces [General] NukeTakeOff.
							AnimTypeClass const * takeoff = launched->Keys.NukeTakeOffSet ? launched->Keys.NukeTakeOff : Rule->NukeTakeOff;
							if (takeoff != NULL) {
								new AnimClass(takeoff, launch, 0, 1, ShapeFlags_Type(SHAPE_WIN_REL|SHAPE_CENTER), -100);
							}
							AUTOTEST_LOG("missile leaves %s at frame %d\n", Class->Name(), Frame);
							// The announcer file announces every launch when it is fired instead.
							if (!House->Is_Player_Control() && !Is_Eva_Loaded()) {
								Speak(VOX_MISSILE_LAUNCH_DETECTED);
							}
						}
						Status = LAUNCH_DOWN;
					}
				}
				return(1);

			/*
			**	Once the missile is in the air, this handles waiting for
			**	the missile to be off the screen and then launching one down
			**	over the target.
			*/
			case LAUNCH_DOWN:
				Begin_Mode(BSTATE_AUX2);	// start the door closing
				Status = DONE_LAUNCH;
				return(6);

			/*
			**	Once the missile is done launching this handles allowing
			**	the building to sit there with its door closed.
			*/
			case DONE_LAUNCH:
				Begin_Mode(BSTATE_IDLE);	// keep the door closed.
				Assign_Mission(MISSION_GUARD);
				return(4 * TICKS_PER_SECOND);
		}
	}

	if (LastSuperWeaponIndex != -1 && SuperWeaponTypes[LastSuperWeaponIndex]->Type == SUPER_CHEM_MISSILE) {
		Fire_At(&Map[House->NukeDest], 0);
		Assign_Mission(MISSION_GUARD);
	}

	if (Class->IsEMPulseCannon) {
		enum {
			INITIAL,
			EM_PULSE,
			FIRE,
			DONE
		};

		Cell const pulse_target = EMPulseTarget != CELL_NONE ? EMPulseTarget : House->EMPDest;

		switch (Status) {
			case INITIAL: {
					DirType aim_direction = Aim_Direction(&Map[pulse_target]);
					DirType barrel_pitch = Barrel_Pitch(&Map[pulse_target]);

					if (DIR_MIN < (PrimaryFacing.Current() - aim_direction)) {
						PrimaryFacing.Set_Desired(aim_direction);
					} else {
						if (DIR_MIN < (BarrelPitch.Current() - barrel_pitch)) {
							BarrelPitch.Set_Desired(barrel_pitch);
						} else {
							Status = EM_PULSE;
						}
					}
				}
				return(1);

			case EM_PULSE: {
					// EMPulse.PulseBall and EMPulse.PulseDelay; a mod without a PULSBALL animation gets no charge-up effect by default.
					SuperWeaponTypeClass const * launched = LastSuperWeaponIndex != -1 ? SuperWeaponTypes[LastSuperWeaponIndex] : NULL;
					bool const keyed = launched != NULL && launched->Type == SUPER_EM_PULSE;
					AnimTypeClass const * ball = keyed ? launched->Keys.EMPulsePulseBall : NULL;
					if (ball == NULL && !(keyed && launched->Keys.EMPulseNoPulseBall) && Anim_From_Name("PULSBALL") != ANIM_NONE) {
						ball = AnimTypes[Anim_From_Name("PULSBALL")];
					}
					if (ball != NULL) {
						new AnimClass(ball, Turret_Coord(0));
					}
					Status = FIRE;
					return(keyed ? std::max(1, launched->Keys.EMPulsePulseDelay) : 32);
				}

			case FIRE: {
					// EMPulse.WeaponIndex (Phobos) picks the weapon; the cannon still turns and aims by its first.
					int const slot = Pulse_Weapon_Slot(*this, pulse_target);
					WeaponTypeClass const * weap = slot != 0 ? Get_Class_Weapon_Data(slot)->Weapon : PrimaryWeapon;
					Release_Other_Pulses(*House, LastSuperWeaponIndex);
					CellClass * targ = &Map[pulse_target];
					CellClass * targ2 = &Map[pulse_target];

					if (!Debug_Map && pulse_target != CELL_NONE) {
						BarrelPitch.Set_Desired(Barrel_Pitch(targ));

						Coord fire = Turret_Coord(0);
						Map.Get_Height_GL(pulse_target); /// result discarded
						DirType yaw = ::Direction(fire, pulse_target.As_Coord());
						MPHType speed = Calculate_Projectile_Speed(Distance(targ), Pulse_Gravity(weap));

						BulletClass * bullet = Create_Bullet(weap->Bullet, targ, this, weap->Attack, weap->WarheadPtr, 3 * speed / 4, weap->IsBright);
						if (slot != 0) {
							bullet->Weapon = weap;
						}

						TVelocity3D<double> velocity;
						velocity.Set(0, 0, 0);
						velocity.Set_Yaw(yaw);
						velocity.Set_Speed(speed);

						Coord ucoord = Turret_Coord();
						Coord disp = targ2->Center_Coord() - ucoord;
						int distance2 = disp.X * disp.X + disp.Y * disp.Y;

						DirType pitch;
						bool valid = Calculate_Projectile_Pitch(Should_Use_High_Arc(0), speed, Sim_Sqrt(distance2), disp.Z, Pulse_Gravity(PrimaryWeapon), pitch);
						if (!valid) {
							valid = Calculate_Projectile_Pitch(Should_Use_High_Arc(0), speed * 10 / 8, Sim_Sqrt(distance2), disp.Z, Pulse_Gravity(PrimaryWeapon), pitch);
							if (!valid) {
								pitch = DirType(Dir256(DIR_NW + 26));
								valid = true;
							}
						}

						velocity.Set_Pitch(pitch);
						Straighten_Arc(*bullet->Class, weap->IsLobber, disp, velocity);

						if (valid && bullet->Unlimbo(ucoord, velocity)) {
							// The launched shell takes no AI tick here, as gamemd's BuildingClass::Mission_Missile (0x44C980) does not update it.
							if (Is_Turret_Equipped() && !weap->Keys.IsRecoilSuppressed) {
								Start_Turret_Recoil();
							}
							Sound_Effect((VocType)weap->Sound.Pick(NonCriticalRandomNumber), Turret_Coord(0));
							Status = DONE;
							return(1);
						} else {
							delete bullet;
							Begin_Mode(BSTATE_IDLE);	// keep the door closed.
							Assign_Mission(MISSION_GUARD);
							return(4 * TICKS_PER_SECOND);
						}
					}
				}
				Begin_Mode(BSTATE_IDLE);	// keep the door closed.
				Assign_Mission(MISSION_GUARD);
				return(4 * TICKS_PER_SECOND);

			case DONE:
				BarrelPitch.Set_Desired(DIR_E);
				Begin_Mode(BSTATE_IDLE);	// keep the door closed.
				Assign_Mission(MISSION_GUARD);
				return(4 * TICKS_PER_SECOND);
		}
	}

	return(Current_Mission_Control().Normal_Delay());
}


/// <summary>
/// Puts the psychic warning marker on the cell this silo is about to fire its missile at.
/// The marker belongs to the launch: once the missile bullet is created, the bullet takes the
/// marker over and the marker is removed when the bullet is removed. Nothing is placed when the
/// super weapon's Nuke.PsiWarning names no animation, or without that key when the PSIWARN
/// animation type is not loaded.
/// </summary>
void BuildingClass::Start_Psi_Warning(void)
{
	AnimTypeClass const * type = LastSuperWeaponIndex != -1 ? SuperWeaponTypes[LastSuperWeaponIndex]->Keys.Psi_Warning_Anim() : SuperWeaponKeys::Default_Psi_Warning_Anim();
	if (type == NULL) {
		return;
	}

	PsiWarnAnim = AnimClass::Held(new AnimClass(type, Map[House->NukeDest].Center_Coord(), 0, 1, ShapeFlags_Type(SHAPE_WIN_REL|SHAPE_CENTER), 0), this);
	PsiWarnAnim->OwnerHouse = (HousesType)House->HeapID;
}


/// <summary>
/// Starts the refinery smoke at each of the type's four RefinerySmokeOffset positions that is set
/// (BuildingClass::UpdateRefinerySmokeSystems, 0x459900). Each system lives for the type's
/// RefinerySmokeFrames, and nothing is started when the type names no RefinerySmokeParticleSystem.
/// </summary>
void BuildingClass::Update_Refinery_Smoke_Systems(void)
{
	ParticleSystemTypeClass const * const smoke = Class->RefinerySmokeParticleSystem;
	if (smoke == NULL) {
		return;
	}

	for (int index = 0; index < 4; index++) {
		TPoint3D<int> const & offset = Class->RefinerySmokeOffset[index];
		// An offset of 0,0,0 is unset, and gamemd also leaves 128,128,0 unused.
		if ((offset.X == 0 && offset.Y == 0 && offset.Z == 0) || (offset.X == 128 && offset.Y == 128 && offset.Z == 0)) {
			continue;
		}
		ParticleSystemClass * system = new ParticleSystemClass(smoke, Get_Coord() + Coord(offset.X, offset.Y, offset.Z), NULL, this, Coord(0, 0, 0));
		system->Lifetime = Class->RefinerySmokeFrames;
	}
}


/***********************************************************************************************
 * BuildingClass::Revealed -- Reveals the building to the specified house.                     *
 *                                                                                             *
 *    This routine will reveal the building to the specified house. It will handle updating    *
 *    the sidebar for player owned buildings. A player owned building that hasn't been         *
 *    revealed, is in a state of pseudo-limbo. It cannot be used for any of its special        *
 *    abilities even though it exists on the map for all other purposes.                       *
 *                                                                                             *
 * INPUT:   house -- The house that this building is being revealed to.                        *
 *                                                                                             *
 * OUTPUT:  Was this building revealed by this procedure?                                      *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/25/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
bool BuildingClass::Revealed(HouseClass * house)
{
	if (BASECLASS::Revealed(house)) {

		if (!ScenarioInit) {
			House->JustBuiltStructure = Class->HeapID;
			House->IsBuiltSomething = true;
		}
		House->IsRecalcNeeded = true;

		/*
		**	Perform any grand opening here so that in the scenarios where a player
		**	owned house is not yet revealed, it won't be reflected in the sidebar
		**	selection icons.
		*/
		// A structure placed during play has no mission yet. Enter_Idle_Mode queues its construction after this
		// reveal, so opening it here would end its buildup on the first frame.
		bool const placed_for_construction = Mission == MISSION_NONE && !ScenarioInit && !Debug_Map;
		if (!In_Radio_Contact() && House->Is_Human_Player() && !placed_for_construction && Mission != MISSION_CONSTRUCTION && MissionQueue != MISSION_CONSTRUCTION) {
			Grand_Opening();
		} else {
			if (!In_Radio_Contact() && !House->Is_Human_Player() && house == House && Mission != MISSION_CONSTRUCTION) {
				Grand_Opening();
			}
		}

		return(true);
	}
	return(false);
}


/***********************************************************************************************
 * BuildingClass::Enter_Idle_Mode -- The building will enter its idle mode.                    *
 *                                                                                             *
 *    This routine is called when the exact mode of the building isn't known. By examining     *
 *    the building's condition, this routine will assign an appropriate mission.               *
 *                                                                                             *
 * INPUT:   initial  -- This this being called during scenario init?                           *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/25/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
bool BuildingClass::Enter_Idle_Mode(bool initial, bool)
{
	/*
	**	Assign an appropriate mission for the building. If the ScenarioInit flag is true, then
	**	this must be an initial building. Start such buildings in idle state. For other buildings
	**	it indicates that it is being placed during game play and thus it must start in
	**	the "construction" mission.
	*/
	if (!initial || ScenarioInit || Debug_Map) {
		Begin_Mode(BSTATE_IDLE);
		Assign_Mission(MISSION_GUARD);
	} else {
		Start_Buildup();
	}
	return(false);
}


/// <summary>
/// Starts the buildup of a structure that has just been placed.
/// </summary>
void BuildingClass::Start_Buildup(void)
{
	Begin_Mode(BSTATE_CONSTRUCTION);
	Assign_Mission(MISSION_CONSTRUCTION);

	// Construction starts with the placement. If the mission waited for the end of the buildup, its
	// first step would restart the buildup and it would play twice.
	if (Commence()) {
		IsReadyToCommence = false;
	}
}


/***********************************************************************************************
 * BuildingClass::Pip_Count -- Determines "full" pips to display for building.                 *
 *                                                                                             *
 *    This routine will determine the number of pips that should be filled in when rendering   *
 *    the building.                                                                            *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns the number of pips to display as filled in.                                *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/28/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
int BuildingClass::Pip_Count(void) const
{
	switch (Class->PipScale) {
		case PIPSCALE_TIBERIUM:
			if (Class->IsWeeder) {
				return(int(Class->Max_Pips() * House->Weed_Fraction()));
			}

			if (Class->Capacity > 0) {
				return(int(Class->Max_Pips() * Storage.Get_Total_Amount() / Class->Capacity));
			}
			return(int(Class->Max_Pips() * House->Tiberium_Fraction()));
	}

	return(BASECLASS::Pip_Count());
}


/***********************************************************************************************
 * BuildingClass::Death_Announcement -- Announce the death of this building.                   *
 *                                                                                             *
 *    This routine is called when the building is destroyed by "unnatural" means. Typically    *
 *    as a result of combat. If the building is known to the player, then it should be         *
 *    announced.                                                                               *
 *                                                                                             *
 * INPUT:   source   -- The object most directly responsible for the building's death.         *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/04/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
void BuildingClass::Death_Announcement(TechnoClass const * source) const
{
	if (Class->IsEvaLostSet) {
		// An EVA.Lost line replaces the stock announcement, which only an attacked structure makes.
		if (House->Is_Player_Control() && !Class->IsInsignificant && !Class->IsSpawned && !Class->IsDontScore && !Class->EvaLost.empty() && !ObjectKeyRules::Names_Nothing(Class->EvaLost)) {
			Speak_Eva(Class->EvaLost.c_str());
		}
		return;
	}
	if (source != NULL && House->Is_Player_Control()) {
		Push_Radar_Event_Cell(Destination_Coord().As_Cell());
		Speak(VOX_STRUCTURE_DESTROYED);
	}
}


/***********************************************************************************************
 * BuildingClass::Fire_Direction -- Fetches the direction of firing.                           *
 *                                                                                             *
 *    This routine will return with the default direction to use when firing from this         *
 *    building. This is the facing of the turret except for the case of non-turret equipped    *
 *    buildings that have a weapon (e.g., guard tower).                                        *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns with the default firing direction for this building.                       *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/04/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
DirType BuildingClass::Fire_Direction(void) const
{
	if (TarCom == NULL) {
		return((Dir256)DirType(PrimaryFacing.Current()).Round_To_256());
	}
	if (Is_Turret_Equipped() && !Class->IsTurretAnimAVoxel) {
		return(PrimaryFacing.Current().As_Dir32());
	}
	return(Aim_Direction(TarCom));
}


/***********************************************************************************************
 * BuildingClass::Mission_Unload -- Handles the unload mission for a building.                 *
 *                                                                                             *
 *    This is the unload mission for a building. This really only applies to the weapon's      *
 *    factory, since it needs the sophistication of an unload mission due to the door          *
 *    animation.                                                                               *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns with the number of game frames to delay before calling this routine        *
 *          again.                                                                             *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/29/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
/// <summary>
/// Whether what enters the structure goes straight in, without waiting beside it first.
/// Adapted from Phobos (GPL-3.0), its NoQueueUpToEnter.Buildings key.
/// </summary>
bool BuildingClass::Takes_Entrants_At_Once(void) const
{
	return(PhobosRules::Set_Or(Class->NoQueueUpToEnter, Rule->PhobosKeys.NoQueueUpToEnterBuildings.value_or(Rule->IsNoQueueUpToEnter)));
}


int BuildingClass::Do_MISSION_UNLOAD(void)
{
	// The soldiers go out first and the rest of the mission carries on, as in gamemd (BuildingClass::Mission_Unload, 0x44D880).
	if (Occupants.Count() > 0) {
		Eject_Occupants();
	}

	if (Holds_Absorbed()) {
		if (Release_Passenger()) {
			bool const fallback = Rule->PhobosKeys.NoQueueUpToUnloadBuildings.value_or(Rule->IsNoQueueUpToUnload);
			return(PhobosRules::Set_Or(Class->NoQueueUpToUnload, fallback) ? 1 : Current_Mission_Control().Normal_Delay());
		}
		Enter_Idle_Mode();
		return(1);
	}

	if (Class->IsWeaponsFactory) {
		// The door cell, as in Yuri's Revenge (BuildingClass::Mission_Unload, 0x44D880): the
		// eleventh outside cell, moved one cell west.
		Cell exitcell(Class->ExitList[10] + Cell(-1, 0));
		Coord coord(exitcell + PositionCell);
		enum {
			INITIAL,
			CLEAR_BIB,
			OPEN,
			LEAVE,
			CLOSE,
			NAVAL_IDLE
		};
		UnitClass * unit;
		switch (Status) {
			/*
			**	Start the door opening.
			*/
			case INITIAL:
				unit = (UnitClass *)Contact_With_Whom();
				if (unit) {
					unit->Assign_Mission(MISSION_GUARD);
					unit->Commence();
				}
				if (Class->IsNaval) {
					// A naval yard never opens its door: gamemd (BuildingClass::Mission_Unload, 0x44D880) goes from here straight to idle on its next pass.
					Status = NAVAL_IDLE;
					IsToDisplay = true;
					End_Anim(BANIM_IDLE);
					Begin_Anim(BANIM_PRODUCTION, Is_Damaged_Art());
					break;
				}
				Door.Open_Door(Class->DeployTime);
				Status = CLEAR_BIB;
				IsToDisplay = true;
				End_Anim(BANIM_IDLE);
				Begin_Production_Anim(Is_Roof_Exit());
				break;

			/*
			**	Now that the occupants can peek out the door, they will tell
			**	everyone that could be blocking the way, that they should
			**	scatter away.
			*/
			case CLEAR_BIB:
				if (!Clear_Weapons_Factory_Bib()) {
					DebugString("Weapons factory bib clear - kicking out unit\n");
					Status = OPEN;
				}
				break;

			/*
			**	When the door is finally open and the way is clear, tell the
			**	unit to drive out.
			*/
			case OPEN:
				if (Door.Is_Door_Open()) {
					unit = (UnitClass *)Contact_With_Whom();
					if (unit) {
						unit->Assign_Mission(MISSION_MOVE);

						ClassID const clsid = Locomotion_Class_ID(unit->Locomotion.get());

						// A Teleport locomotor takes the tunnel branch too: gamemd (BuildingClass::Mission_Unload, 0x44DFAD) drives it out on a Drive locomotor it carries.
						if (clsid == ClassID_TunnelLocomotion || clsid == ClassID_TeleportLocomotion) {
							IPiggyback * piggy = Piggyback_Of(unit->Locomotion.get());
							if (piggy != NULL && piggy->Is_Piggybacking()) {
								unit->Locomotion = piggy->End_Piggyback();
							}
							std::unique_ptr<ILocomotion> walk = Create_Locomotor(ClassID_DriveLocomotion);
							walk->Link_To_Object(unit);
							piggy = Piggyback_Of(walk.get());
							if (piggy != NULL) {
								piggy->Begin_Piggyback(unit->Locomotion);
								unit->Locomotion = std::move(walk);
								unit->Locomotion->Force_Track(DriveLocomotionClass::OUT_OF_WEAPON_FACTORY, coord);
							} else {
								int damage = unit->Strength;
								unit->Take_Damage(damage, 0, Rule->C4Warhead, NULL, true);
							}
						} else if (clsid != ClassID_DriveLocomotion) {
							// A flying or hovering unit heads for the door cell, as gamemd does (BuildingClass::Mission_Unload, 0x44DF65).
							unit->Assign_Destination(&Map[Get_Cell() + Cell(4, 1)]);
						} else {
							Coord cs;
							cs.X = coord.X;
							cs.Y = coord.Y;
							cs.Z = 0;
							unit->Locomotion->Force_Track(DriveLocomotionClass::OUT_OF_WEAPON_FACTORY, cs);
						}
						unit->Set_Speed(0.5);
						Status = LEAVE;
					} else {
						Door.Close_Door(Class->DeployTime);
						Status = CLOSE;
					}
				}
				break;

			/*
			**	Wait until the unit has completely left the building.
			*/
			case LEAVE:
				if (!IsTethered) {
					Door.Close_Door(Class->DeployTime);
					Status = CLOSE;
				}
				break;

			/*
			**	Wait while the door closes.
			*/
			case CLOSE:
				if (Door.Is_Door_Closed()) {
					Enter_Idle_Mode();
					IsToDisplay = true;
				}
				break;

			/*
			**	A naval yard's door never moves, so the yard goes idle on the pass after its production animation starts.
			*/
			case NAVAL_IDLE:
				Enter_Idle_Mode();
				IsToDisplay = true;
				break;

			default:
				break;
		}
		return(Current_Mission_Control().Normal_Delay() + Random_Pick(0, 2));
	}

	// A gap generator with a SuperGapRadiusInCells switches between its normal and its charged shroud. The charge costs ExtraPower
	// more drain, and a generator that is off stays uncharged (BuildingClass::Mission_Unload, 0x44D880).
	if (Class->IsGapGenerator && Class->SuperGapRadiusInCells != 0) {
		Toggle_Gap_Charge();
	} else if (Class->IsDeployFire && !Class->IsGapGenerator) {
		return(Deploy_Fire());
	}

	Assign_Mission(MISSION_GUARD);
	return(1);
}


/// <summary>
/// Fires the DeployFireWeapon of a DeployFire=yes structure at its own cell, as the owner's deploy order asks. It goes on
/// until the structure gets another order, unless the weapon is a FireOnce one (Phobos).
/// </summary>
/// <returns>Returns with the frames until the next shot is tried: DeployFireDelay, or 14 to 16.</returns>
int BuildingClass::Deploy_Fire(void)
{
	CellClass * const target = Get_Cell_Ptr();
	if (TarCom != target) {
		Assign_Target(target);
	}
	int const weapon = Class->DeployFireWeapon >= 0 ? Class->DeployFireWeapon : What_Weapon_Should_I_Use(target);
	FireErrorType const error = Can_Fire(target, weapon);
	bool is_over = error == FIRE_ILLEGAL || error == FIRE_CANT;
	if (error == FIRE_OK && Fire_At(target, weapon) != NULL) {
		WeaponTypeClass const * const fired = Get_Class_Weapon_Data(weapon)->Weapon;
		AUTOTEST_LOG("deploy fire of %s frame %d\n", Class->Name(), Frame);
		is_over = fired != NULL && fired->IsFireOnce;
	}
	if (is_over) {
		Assign_Target(NULL);
		Assign_Mission(MISSION_GUARD);
		Commence();
		return(1);
	}
	return(Class->PhobosKeys.DeployFireDelay ? std::max(1, *Class->PhobosKeys.DeployFireDelay) : Random_Pick(0, 2) + 14);
}


bool BuildingClass::Poses_Aircraft(void) const
{
	return(Class->PhobosKeys.DockingDefaultToPoseDir.value_or(Rule->PhobosKeys.DockingDefaultToPoseDir.value_or(false)));
}


/// <summary>
/// The facing this structure's turret has once it is placed. StartFacing in the rules and BuildingStartFacing (Phobos) come
/// before the StartFacing of its artwork. A random one is drawn once and kept.
/// </summary>
Dir256 BuildingClass::Start_Face(void)
{
	PhobosBuildingKeys const & keys = Class->PhobosKeys;
	PhobosGlobalKeys const & rules = Rule->PhobosKeys;
	if (keys.StartFacingRandom.value_or(rules.IsBuildingStartFacingRandom)) {
		if (PhobosState.StartFacing < 0) {
			PhobosState.StartFacing = Random_Pick(0, 255);
		}
		return(Dir256(PhobosState.StartFacing));
	}
	if (keys.StartFacing || rules.BuildingStartFacing) {
		return(Dir256(keys.StartFacing.value_or(rules.BuildingStartFacing.value_or(0)) & 0xFF));
	}
	return(Class->StartFace);
}


void BuildingClass::Toggle_Gap_Charge(void)
{
	Destroy_Gap();
	if (!IsGapSuperCharged) {
		GapRadius = Class->SuperGapRadiusInCells;
		if (!Is_Powered_On()) {
			GapRadius = Class->GapRadiusInCells;
			Create_Gap();
			return;
		}
		Create_Gap();
		Set_Gap_Charge(true);
	} else {
		Set_Gap_Charge(false);
		Create_Gap();
	}
	House->RecalcPower = true;
}


void BuildingClass::Set_Gap_Charge(bool charged)
{
	IsGapSuperCharged = charged;
	HasExtraPowerDrain = charged;
	GapRadius = charged ? Class->SuperGapRadiusInCells : Class->GapRadiusInCells;
}


/// <summary>
/// Is some other object standing in this building's footprint?
/// This routine is used by the gate logic to find out whether anything would be
/// crushed or trapped by closing.
/// </summary>
bool BuildingClass::Is_Blocked_By_Occupier(void)
{
	Cell cell = Get_Cell();
	Cell const * list = Occupy_List();

	bool blocked = false;

	while (*list != REFRESH_EOL) {

		Cell newcell = cell + *list;
		list++;
		ObjectClass * optr = Map[newcell].Cell_Occupier();

		while (optr != NULL) {
			if (this != optr) {
				blocked = true;
				break;
			}
			optr = optr->Next;
		}
	}
	return(blocked);
}


/// <summary>
/// Handles the gate opening and closing mission.
/// This routine walks a gate through its opening, open, and closing states, playing
/// the appropriate sound and animation frame for each. The gate holds itself open
/// while something stands in the way and closes again once its timer expires. A
/// building that is not a gate is put back onto guard duty.
/// </summary>
/// <returns>The delay in game frames before this mission should be processed again.</returns>
int BuildingClass::Do_MISSION_OPEN(void)
{
	if (Class->IsGate) {
		enum {
			START_OPENING,
			OPENING,
			OPEN,
			START_CLOSING,
			CLOSING,
			CLOSED
		};
		switch (Status) {
			case START_OPENING:
				if (Door.Is_Door_Open()) {
					GateTimer = int(Class->GateCloseDelay * TICKS_PER_MINUTE);
					Status = OPEN;
					break;
				}
				if (!Door.Is_Door_Opening()) {
					if (Door.Is_Door_Closing()) {
						Door.Reverse();
					} else {
						Door.Open_Door(Class->DeployTime);
						Sound_Effect(Class->IsGateDownSoundSet ? Class->GateDownSound : Rule->GateDownSound, PositionCoord);
						Rect redrawrect = Get_Render_Rect();
						TacticalMap->Register_Dirty_Area(redrawrect);
					}
				}
				Status = OPENING;
				GateTimer = int(Class->GateCloseDelay * TICKS_PER_MINUTE);
				return(0);

			case START_CLOSING:
				Door.Close_Door(Class->DeployTime);
				Status = CLOSING;
				Sound_Effect(Class->IsGateUpSoundSet ? Class->GateUpSound : Rule->GateUpSound, PositionCoord);
				return(0);

			case OPEN:
				if (!Is_Blocked_By_Occupier()) {
					if (GateTimer.Progress() == 1.0) {
						Status = START_CLOSING;
					}
				} else {
					GateTimer = int(Class->GateCloseDelay * TICKS_PER_MINUTE);
				}
				break;

			case OPENING:
				if (Door.Is_Door_Open()) {
					Status = OPEN;
				}
				// fall through

			case CLOSING:
				if (Door.Is_Door_Closed()) {
					Enter_Idle_Mode();
					Status = CLOSED;
					IsToDisplay = true;
				}
				if (!Door.Is_Ready_To_Open()) {
					int stage = int(Door.Percent_Complete() * Class->GateStages);
					if (stage != GateFrame) {
						GateFrame = stage;
						IsToDisplay = true;
					}
				}
				return(0);
		}

		return(Current_Mission_Control().Normal_Delay() + Random_Pick(0, 2));
	}

	Assign_Mission(MISSION_GUARD);
	return(1);
}


/***********************************************************************************************
 * BuildingClass::Power_Output -- Fetches the current power output from this building.         *
 *                                                                                             *
 *    This routine will return the current power output for this building. The power output    *
 *    is adjusted according to the damage level of the building.                               *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns the current power output for this building.                                *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/29/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
int BuildingClass::Power_Output(void) const
{
	int power = Class->Power;

	// An absorber makes ExtraPower more for each object inside, as BuildingClass::GetPowerOutput (0x44E7B0) does.
	if (Class->Is_Absorber() && Class->ExtraPowerBonus > 0) {
		power += Class->ExtraPowerBonus * Cargo.How_Many();
	}
	PlantPowerType enhanced = Enhanced_Power(*Class, power, *this);
	if (UpgradeLevel != 0) {
		for (int i = 0; i < BUILDING_UPGRADE_MAX; i++) {
			if (Upgrades[i] != NULL) {
				PlantPowerType const upgrade = Enhanced_Power(*Upgrades[i], Upgrades[i]->Power, *this);
				enhanced.Output += upgrade.Output;
				enhanced.Bonus += upgrade.Bonus;
			}
		}
	}
	power = enhanced.Output;
	// PowerPlant.DamageFactor and the enhancers (Phobos) take a path of their own; a structure without them keeps gamemd's rounding below.
	if (enhanced.Bonus != 0 || Class->PhobosKeys.PowerDamageFactor != 1.0) {
		if (power + enhanced.Bonus <= 0 || !IsOn || IsBeingWarpedOut) {
			return(0);
		}
		return(PhobosRules::Damaged_Output(power, Class->PhobosKeys.PowerDamageFactor, HealthRatio) + enhanced.Bonus);
	}

	// A building being warped out gives no power, as BuildingClass::GetPowerOutput (0x44E7B0) returns 0 for it.
	if (power > 0 && IsOn && !IsBeingWarpedOut) {
		// gamemd chops Strength / MaxStrength and then the product (GetPowerOutput, 0x44E7B0), so an
		// exact whole result comes out one lower unless the ratio is exact in binary.
		long long const scaled = static_cast<long long>(power) * Strength;
		int result = static_cast<int>(scaled / Class->MaxStrength);
		if (scaled % Class->MaxStrength == 0) {
			int const denominator = Class->MaxStrength / std::gcd(Strength, Class->MaxStrength);
			if ((denominator & (denominator - 1)) != 0) {
				result--;
			}
		}
		return(result);
	}
	return(0);
}


/// <summary>
/// Fetches the power drain of this building.
/// This routine tallies the power this building takes from its house, including the
/// drain of any upgrades plugged into it. A building that has been switched off draws
/// nothing at all.
/// </summary>
/// <returns>Returns with the amount of power drained from the owning house.</returns>
int BuildingClass::Power_Drain(void) const
{
	// A building being warped out draws no power, as BuildingClass::GetPowerDrain (0x44E880) returns 0 for it.
	if (IsOn && !IsBeingWarpedOut) {
		int drain = Class->Drain;
		if (HasExtraPowerDrain) {
			drain += Class->ExtraPowerDrain;
		}
		if (UpgradeLevel != 0) {
			for (int i = 0; i < BUILDING_UPGRADE_MAX; i++) {
				if (Upgrades[i] != NULL) {
					drain += Upgrades[i]->Drain;
				}
			}
		}
		return(drain);
	}
	return(0);
}


/***********************************************************************************************
 * BuildingClass::Detach -- Handles target removal from the game system.                       *
 *                                                                                             *
 *    This routine is called when the specified target is about to be removed from the game    *
 *    system.                                                                                  *
 *                                                                                             *
 * INPUT:   target   -- The target to be removed from this building's targeting computer.      *
 *                                                                                             *
 *          all      -- Is the target about to be completely eliminated?                       *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/29/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
void BuildingClass::Detach(AbstractClass const * target, bool all)
{
	int i;

	BASECLASS::Detach(target, all);

	if (WhomToRepay == target) {
		Set_Ref(this, WhomToRepay, NULL);
	}
	// An occupant leaves the list only when it is removed from the game. One that changes hands with its house stays inside, as gamemd's
	// SetOwningHouse (0x7014A0) clears only what aims at the object; dropped here, it would stay in limbo and count for its house for good.
	bool lost_occupant = false;
	for (int index = all ? Occupants.Count() - 1 : -1; index >= 0; index--) {
		if (Occupants[index] == target) {
			Occupants.Delete(Occupants[index]);
			Referrer_Removed(this, target);
			lost_occupant = true;
			// The turn to fire stays with the same soldier. One past the end would leave the garrison without a weapon.
			if (index < FiringOccupantIndex) {
				FiringOccupantIndex--;
			}
			if (FiringOccupantIndex >= Occupants.Count()) {
				FiringOccupantIndex = 0;
			}
		}
	}
	if (lost_occupant && !ObjectTeardown::Is_Active()) {
		Update_Threat_In_Cell();
	}
	if (AnimToTrack == target) {
		AnimToTrack = NULL;
	}
	if (PsiWarnAnim != NULL && (AbstractClass const *)PsiWarnAnim == target) {
		PsiWarnAnim = NULL;
	}
	if (Factory == target) {
		Factory = NULL;
	}
	if (BuildingLight == target) {
		Set_Ref(this, BuildingLight, NULL);
	}
	if (LightSource == target) {
		LightSource = NULL;
	}
	if (((AbstractClass *)target)->What_Am_I() == RTTI_ANIM && IsActive) {
		Detach_Anim((AnimClass *)target);
	}
	if (Class == target) {
		Class = NULL;
	}
	for (i = 0; i < BUILDING_UPGRADE_MAX; i++) {
		if (Upgrades[i] == target) {
			Upgrades[i] = NULL;
		}
	}
}


/***********************************************************************************************
 * BuildingClass::Crew_Type -- This determines the crew that this object generates.            *
 *                                                                                             *
 *    When selling very cheap buildings (such as the silo), a technician will pop out since    *
 *    generating minigunners would be overkill -- the player could use this loophole to        *
 *    gain an advantage.                                                                       *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns the infantry type that this building will generate as a survivor.          *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   08/05/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
InfantryTypeClass const * BuildingClass::Crew_Type(void) const
{
	SideType const side = House->Class->Side;
	InfantryTypeClass const * engineer = side != SIDE_NONE && side < Sides.Count() ? Sides[side]->Engineer_Type() : Rule->Engineer;
	if (Class->CrewEngineerChance >= 0) {
		if (!IsCaptured && Percent_Chance(Class->CrewEngineerChance)) {
			return(engineer);
		}
	} else if (!IsCaptured && Percent_Chance(25) && Class->ToBuild == RTTI_BUILDINGTYPE) {
		return(engineer);
	}
	return(BASECLASS::Crew_Type());
}


/***********************************************************************************************
 * BuildingClass::Detach_All -- Possibly abandons production according to factory type.        *
 *                                                                                             *
 *    When this routine is called, it indicates that the building is about to be destroyed     *
 *    or captured. In such a case any production it may be doing, must be abandoned.           *
 *                                                                                             *
 * INPUT:   all   -- Is the object about the be completely destroyed?                          *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   08/05/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
void BuildingClass::Detach_All(bool all)
{
	if (all) {
		/*
		**	If it is producing something, then it must be abandoned.
		*/
		if (Factory) {
			Factory->Abandon();
			delete (FactoryClass *)Factory;
			Factory = 0;
		}

		/*
		**	If the owner HouseClass is building something, and this building can
		**	build that thing, we may be the last building for that house that can
		**	build that thing; if so, abandon production of it.
		*/
		if (House && !ObjectTeardown::Is_Active()) {

			/*
			**	A structure and a defense are built by separate factories, so both are checked.
			**	Each object is named by its type ID, since a building type's ID picks its factory. A unit
			**	factory is the ship factory when this building is Naval, as BuildingClass::Disappear
			**	does (0x44EBF0).
			*/
			int const slots = (Class->ToBuild == RTTI_BUILDINGTYPE) ? 2 : 1;
			for (int slot = 0; slot < slots; slot++) {
				FactoryClass * factory = House->Fetch_Factory(Class->ToBuild, slot == 0 ? BUILDCAT_DONTCARE : BUILDCAT_COMBAT, Class->IsNaval);

				/*
				**	If a factory was found, then temporarily disable this building and then
				**	determine if any object that is being produced can still be produced. If
				**	not, then the object being produced must be abandoned.
				*/
				if (factory) {
					TechnoClass * object = factory->Get_Object();
					bool limbo = IsInLimbo;
					IsInLimbo = true;
					if (object && !object->TClass->Who_Can_Build_Me(true, false, false, House)) {
						int const id = (Class->ToBuild == RTTI_BUILDINGTYPE) ? object->Class_Of()->Fetch_Heap_ID() : -1;
						House->Abandon_Production(Class->ToBuild, id, slot == 0 ? BUILDCAT_DONTCARE : BUILDCAT_COMBAT, Class->IsNaval);
					}
					IsInLimbo = limbo;
				}
			}
		}
	}

	if (!all) {
		if (In_Radio_Contact() && !House->Is_Ally(Contact_With_Whom())) {
			Transmit_Message(RADIO_OVER_OUT);
		}
	} else {
		Transmit_To_All(RADIO_OVER_OUT);
	}

	BASECLASS::Detach_All(all);
}


/***********************************************************************************************
 * BuildingClass::Flush_For_Placement -- Handles clearing a zone for object placement.         *
 *                                                                                             *
 *    This routine is used to clear the way for placement of the specified object (usually     *
 *    a building). If there are friendly units blocking the placement area, they are told      *
 *    to scatter. Enemy blocking units are attacked.                                           *
 *                                                                                             *
 * INPUT:   techno   -- Pointer to the object that is desired to be placed.                    *
 *                                                                                             *
 *          cell     -- The cell that placement wants to occur at.                             *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   08/06/1995 JLB : Created.                                                                 *
 *   09/27/1995 JLB : Revised to use type class function.                                      *
 *=============================================================================================*/
int BuildingClass::Flush_For_Placement(TechnoClass * techno, Cell const & cell)
{
	if (techno) {
		return(((BuildingTypeClass const *)techno->Class_Of())->Flush_For_Placement(cell, House));
	}
	return(-1);
}


/// <summary>
/// Releases a ship from a naval yard, as the naval branch of BuildingClass::KickOutUnit does
/// (0x443C60). The ship goes to the first water cell out of the yard in the direction of its
/// rally point when that cell is free, and otherwise to the water cell nearest the yard. The
/// yard's own exit coordinate is not used, since it can lie on land or inside the footprint.
/// </summary>
/// <param name="base">The ship leaving the yard.</param>
/// <returns>int; 2 when the ship was placed, 0 when no cell could take it.</returns>
int BuildingClass::Exit_Naval_Object(TechnoClass * base)
{
	// The yard queues its unload mission when no radio link holds, as the naval branch of gamemd does.
	if (!In_Radio_Contact()) {
		Assign_Mission(MISSION_UNLOAD);
	}

	Cell const start = Get_Cell();
	Cell exitcell = CELL_NONE;

	AbstractClass * rally = base->ArchiveTarget;
	if (rally != NULL) {
		FacingType const face = ::Direction(Coord(start), rally->Center_Coord()).As_Facing();
		Cell cell = start;
		for (int step = 0; step < 16 && Map[cell].Cell_Building() == this; step++) {
			cell = Adjacent_Cell(cell, face);
		}
		if (Map[cell].Land_Type() == LAND_WATER && Map[cell].Cell_Techno() == NULL && Map.In_Local_Radar(cell)) {
			exitcell = cell;
		}
	}

	if (exitcell == CELL_NONE) {
		exitcell = Map.Nearby_Location(start, base->TClass->Speed);
	}
	if (exitcell == CELL_NONE) {
		return(0);
	}

	Coord const exitcoord = Map[exitcell].Center_Coord();
	ScenarioInitScope scenario_init;
	if (base->Unlimbo(exitcoord, DIR_E)) {
		base->Mark(MARK_UP);
		base->Set_Coord(exitcoord);
		base->Mark(MARK_DOWN);
		if (rally != NULL) {
			base->Assign_Destination(rally);
			base->Assign_Mission(MISSION_MOVE);
		}
		return(2);
	}
	return(0);
}


/// <summary>
/// Fetches where a depot sends a vehicle it has finished with, repaired or not in need of it: its rally point, or
/// without one a free cell beside the depot (BuildingClass::Mission_Repair, 0x44B780).
/// </summary>
Cell BuildingClass::Depot_Exit_Cell(TechnoClass const * vehicle) const
{
	return(ArchiveTarget != NULL ? ArchiveTarget->Center_Coord().As_Cell() : Find_Exit_Cell(vehicle));
}


/***********************************************************************************************
 * BuildingClass::Find_Exit_Cell -- Find a clear location to exit an object from this building *
 *                                                                                             *
 *    This routine is called when the building needs to discharge a unit. It will find a       *
 *    nearby (adjacent) cell that is clear enough for the specified object to enter. Typical   *
 *    use of this routine is when the airfield disgorges its cargo.                            *
 *                                                                                             *
 * INPUT:   techno   -- Pointer to the object that wishes to exit this building.               *
 *                                                                                             *
 * OUTPUT:  Returns with the cell number to use for object placement. If no free location      *
 *          could be found, then zero (0) is returned.                                         *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/21/1995 JLB : Created.                                                                 *
 *   02/20/1996 JLB : Added default case for exit cell calculation.                            *
 *=============================================================================================*/
Cell BuildingClass::Find_Exit_Cell(TechnoClass const * techno) const
{
	Cell const * ptr;
	Cell origin = PositionCell;

	// BarracksExitCell (Phobos) comes before the cells of the three kinds of barracks.
	if (Class->ToBuild == RTTI_INFANTRYTYPE && Class->PhobosKeys.BarracksExitCell) {
		Cell const cell = origin + Cell(Class->PhobosKeys.BarracksExitCell->X, Class->PhobosKeys.BarracksExitCell->Y);
		if (Map.In_Radar(cell) && techno->Can_Enter_Cell(&Map[cell]) == MOVE_OK) {
			return(cell);
		}
	} else if (Class->IsGDIBarracks) {
		Cell cell = origin + Cell(1,2);
		if (Map.In_Radar(cell) && techno->Can_Enter_Cell(&Map[cell]) == MOVE_OK) {
			return(cell);
		}
	}

	if (Class->IsNODBarracks) {
		Cell cell = origin + Cell(2,2);
		if (Map.In_Radar(cell) && techno->Can_Enter_Cell(&Map[cell]) == MOVE_OK) {
			return(cell);
		}
	}

	if (Class->IsYuriBarracks) {
		Cell cell = origin + Cell(2,1);
		if (Map.In_Radar(cell) && techno->Can_Enter_Cell(&Map[cell]) == MOVE_OK) {
			return(cell);
		}
	}

	// A ship leaves a yard beside its dock (0x44F12F).
	if (Class->IsNaval && Class->IsWeaponsFactory) {
		Cell const dock = Docking_Coord_For(techno).As_Cell();
		for (Cell const & offset : {Cell(1, 1), Cell(1, 0), Cell(0, 1)}) {
			Cell const cell = dock + offset;
			if (Map.In_Radar(cell) && techno->Can_Enter_Cell(&Map[cell], FACING_NONE, -1, NULL, false) == MOVE_OK) {
				return(cell);
			}
		}
	}

	ptr = Class->ExitList;
	// A soldier leaves a hospital by the south side first, then the north, east and west (0x44F31D).
	if (ptr != NULL && !Class->IsHospital) {
		while (*ptr != REFRESH_EOL) {
			Cell cell = origin + *ptr++;
			if (Map.In_Radar(cell) && techno->Can_Enter_Cell(&Map[cell], FACING_NONE, -1, NULL, false) == MOVE_OK) {
				return(cell);
			}
		}
	} else {
		int x1, x2;
		int y1, y2;
		Cell cell;

		y1 = Class->Height();
		y2 = -1;
		for (x1 = -1; x1 <= Class->Width(); x1++) {
			cell = origin + Cell(x1, y1);
			if (Map.In_Radar(cell) && techno->Can_Enter_Cell(&Map[cell]) == MOVE_OK) {
				return(cell);
			}
			cell = origin + Cell(x1, y2);
			if (Map.In_Radar(cell) && techno->Can_Enter_Cell(&Map[cell]) == MOVE_OK) {
				return(cell);
			}
		}

		x1 = Class->Width();
		x2 = -1;
		for (y1 = -1; y1 <= Class->Height(); y1++) {
			cell = origin + Cell(x1, y1);
			if (Map.In_Radar(cell) && techno->Can_Enter_Cell(&Map[cell]) == MOVE_OK) {
				return(cell);
			}
			cell = origin + Cell(x2, y1);
			if (Map.In_Radar(cell) && techno->Can_Enter_Cell(&Map[cell]) == MOVE_OK) {
				return(cell);
			}
		}
	}
	return(CELL_NONE);
}


/// <summary>
/// The reply to a deploy order or to packing up (BuildingClass::VoiceDeploy, 0x459C20). A structure that gathers and takes in
/// resources, a Slave Miner or a harvesting refinery, answers with VoiceHarvest while its rally point is on Tiberium.
/// Any other structure answers as an object does.
/// </summary>
VocType BuildingClass::Deploy_Voice(void) const
{
	if (ArchiveTarget != NULL && ArchiveTarget->What_Am_I() == RTTI_CELL && ((CellClass const *)ArchiveTarget)->Land_Type() == LAND_TIBERIUM &&
		Class->IsResourceDestination && Class->IsResourceGatherer && Class->VoiceHarvest != VOC_NONE) {
		return(Class->VoiceHarvest);
	}
	return(BASECLASS::Deploy_Voice());
}


/***********************************************************************************************
 * BuildingClass::Can_Player_Move -- Can this building be moved?                               *
 *                                                                                             *
 *    This routine answers the question 'can this building be moved?' Typically, only the      *
 *    construction yard can be moved and it does this by undeploying back into a MCV.          *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Can the building move to a new location under player control?                      *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   10/04/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
bool BuildingClass::Can_Player_Move(void) const
{
	if (StunDuration > 0 || Class->IsNoManualMove) {
		return(false);
	}

	if (Class->IsConstructionYard && !Can_Redeploy_Yard(*this)) {
		return(false);
	}

	return(Class->UndeploysInto != NULL);
}


/***********************************************************************************************
 * BuildingClass::Exit_Coord -- Determines location where object will leave it.                *
 *                                                                                             *
 *    This routine will return the coordinate where an object that wishes to leave the         *
 *    building will exit at.                                                                   *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns with the coordinate that the object should be created at.                  *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   02/20/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
Coord BuildingClass::Exit_Coord(void) const
{
	// The location plus ExitCoord, as BuildingClass::GetExitCoords (0x44F640) gives it; the type sets the default when it is read.
	if (Class->IsWeaponsFactory) {
		return(PositionCoord + Class->ExitCoordinate);
	}

	if (Class->ExitCoordinate != COORD_NONE) {
		return(Class->ExitCoordinate + PositionCoord);
	}

	return(Center_Coord());
}


/***********************************************************************************************
 * BuildingClass::Check_Point -- Fetches the landing checkpoint for the given flight pattern.  *
 *                                                                                             *
 *    Use this routine to coordinate a landing operation. The specified checkpoint is          *
 *    converted into a cell number. The landing aircraft should fly over that cell and then    *
 *    request the next check point.                                                            *
 *                                                                                             *
 * INPUT:   cp    -- The check point to convert to a cell number.                              *
 *                                                                                             *
 * OUTPUT:  Returns with the cell that the aircraft should fly over in order to complete       *
 *          that portion of the landing pattern.                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/06/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
Cell BuildingClass::Check_Point(CheckPointType cp) const
{
	int xoffset = 6;		// Downwind offset.
	int yoffset = 5;		// Crosswind offset.
	Cell cell = Center_Coord().As_Cell();

	switch (cp) {
		case CHECK_STACK:
			xoffset = 0;
			break;

		case CHECK_CROSSWIND:
			yoffset = 0;
			break;

		case CHECK_DOWNWIND:
		default:
			break;
	}

	if ((cell.X - Map.MapRect.X) > Map.MapRect.Width/2)  {
		xoffset = -xoffset;
	}

	if ((cell.Y - Map.MapRect.Y) > Map.MapRect.Height/2)  {
		yoffset = -yoffset;
	}

	return(cell + Cell(xoffset, yoffset));
}


/***********************************************************************************************
 * BuildingClass::Update_Radar_Spied - set house's RadarSpied field appropriately.             *
 *                                                                                             *
 *    This routine is called when a radar facility is captured or destroyed.  It fills in the  *
 *    RadarSpied field of the house based on whether there's a spied-upon radar facility or not*
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  House->RadarSpied field gets set appropriately.                                    *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   03/22/1996 BWG : Created.                                                                 *
 *=============================================================================================*/
void BuildingClass::Update_Radar_Spied(void)
{
	House->RadarSpied.Clear();
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass * obj = Buildings[index];
		if (obj && !obj->IsInLimbo && obj->House == House) {
			if (obj->Class->IsRadar) {
				House->RadarSpied |= obj->SpiedBy;
			}
		}
	}
	Map.Flag_To_Redraw_Kept_Map();
}


/***********************************************************************************************
 * BuildingClass::Read_INI -- Reads buildings from INI file.                                   *
 *                                                                                             *
 *    This is the basic scenario initialization of building function. It                       *
 *    is called when reading the scenario startup INI file and it handles                      *
 *    creation of all specified buildings.                                                     *
 *                                                                                             *
 *    INI entry format:                                                                        *
 *      Housename, Typename, Strength, Cell, Facing, Triggername                               *
 *                                                                                             *
 * INPUT:   buffer   -- Pointer to the loaded INI file data.                                   *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/24/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
void BuildingClass::Read_INI(CCINIClass const & ini)
{
	BuildingClass			* b;        // Working unit pointer.
	HouseClass				* bhptr;    // Building house.
	StructType				classid;    // Building type.
	Cell						cell;   // Cell of building.
	char						buf[128];
	char						* trigname;	// building's trigger's name

	int i;
	StructType upgrades[ARRAY_SIZE(b->Upgrades)];

	for (i = 0; i < ARRAY_SIZE(upgrades); i++) {
		upgrades[i] = STRUCT_NONE;
	}

	int len = ini.Entry_Count(INI_NAME);
	for (int index = 0; index < len; index++) {
		char const * entry = ini.Get_Entry(INI_NAME, index);

		/*
		**	Get a building entry.
		*/
		ini.Get_String(INI_NAME, entry, NULL, buf, sizeof(buf));
		MapParse::Begin_Line(INI_NAME, entry);

		/*
		**	1st token: house name.
		*/
		bhptr = Placed_Object_House(strtok(buf, ","));

		if (bhptr == NULL) {
			continue;
		}

		/*
		**	2nd token: building name.
		*/
		classid = BuildingTypeClass::From_Name(strtok(NULL, ","));

		if (classid != STRUCT_NONE) {
			int	strength;
			Dir256 facing;

			/*
			**	3rd token: strength.
			*/
			strength = MapParse::Next_Int();

			/*
			**	4th token: cell #.
			*/
			if (NewINIFormat >= 4) {
				int x = MapParse::Next_Int();
				int y = MapParse::Next_Int();
				cell = Cell(x,y);
			} else {
				cell = Cell(MapParse::Next_Int());
			}

			/*
			**	5th token: facing.
			*/
			facing = (Dir256)MapParse::Next_Int();

			/*
			**	6th token: triggername (can be NULL).
			*/
			trigname = strtok(NULL, ",");

			bool sellable = false;
			char * token_pointer = strtok(NULL, ",");
			if (token_pointer) {
				sellable = atoi(token_pointer) != 0;
			}

			bool rebuild = false;
			token_pointer = strtok(NULL, ",");
			if (token_pointer) {
				rebuild = atoi(token_pointer) != 0;
			}

			bool online = true;
			token_pointer = strtok(NULL, ",");
			if (token_pointer) {
				online = atoi(token_pointer) != 0;
			}

			int upgradecount = 0;
			token_pointer = strtok(NULL, ",");
			if (token_pointer) {
				upgradecount = atoi(token_pointer);
				if (upgradecount < 0 || upgradecount > ARRAY_SIZE(upgrades)) {
					MapParse::Report("the upgrade count is outside 0 to 3");
					upgradecount = std::clamp(upgradecount, 0, ARRAY_SIZE(upgrades));
				}
			}

			int spotlight = LIGHT_BEHAVIOR_SWEEP;
			token_pointer = strtok(NULL, ",");
			if (token_pointer) {
				spotlight = atoi(token_pointer);
			}

			for (i = 0; i < ARRAY_SIZE(upgrades); i++) {
				token_pointer = strtok(NULL, ",");
				if (token_pointer) {
					upgrades[i] = BuildingTypeClass::From_Name(token_pointer);
				}
			}

			bool repair = false;
			token_pointer = strtok(NULL, ",");
			if (token_pointer) {
				repair = atoi(token_pointer) != 0;
			}

			bool nominal = false;
			token_pointer = strtok(NULL, ",");
			if (token_pointer) {
				nominal = atoi(token_pointer) != 0;
			}

			b = new BuildingClass(BuildingTypes[classid], bhptr);
			if (b) {

				TagTypeClass * tp = TagTypeClass::From_Name(trigname);
				if (tp) {
					TagClass * tt = Find_Or_Make(tp);
					if (tt) {
						b->Attach_Tag(tt);
					}
				}
				b->IsAllowedToSell = sellable;
				b->IsToRebuild = rebuild;
				b->IsToRepair = repair;
				b->IsNominal = nominal;

				strength = std::min(strength, 256);
				strength = b->Class->MaxStrength * (strength / 256.0);
				b->Strength = strength;
				if (b->Strength > b->Class->MaxStrength-3) b->Strength = b->Class->MaxStrength;

				b->IsReadFromMap = true;
				bool const placed = b->Unlimbo(cell, facing);
				b->IsReadFromMap = false;
				if (placed) {

					// A structure of a campaign map keeps the map's own repair setting.
					if (Session.Type == GAME_NORMAL) {
						b->IsToRepair = repair;
					}

					if (b->BuildingLight) {
						b->BuildingLight->Set_Behavior_Type((LightBehaviorType)spotlight);
					}

					if (online) {
						if (!b->IsOn && b->StunDuration == 0) {
							b->Turn_On();
						}
					} else {
						b->Turn_Off();
					}

					b->IsALemon = false;

					if (upgradecount) {
						for (i = 0; i < upgradecount; i++) {
							if (upgrades[i] != STRUCT_NONE) {
								BuildingTypeClass *utype = BuildingTypes[upgrades[i]];
								BuildingClass *u = new BuildingClass(utype, bhptr);
								u->Unlimbo(cell, facing);
							}
						}
					}
					if (b->Is_Turret_Equipped() || b->Class->IsHasChargeAnim) {
						b->Set_Turret_Frame();
					}
				} else {

					/*
					**	If the building could not be unlimboed on the map, then this indicates
					**	a serious error. Delete the building.
					*/
					delete b;
				}
			}
		}
	}
}


/// <summary>
/// Writes all of the buildings out to the INI file specified.
/// This routine is used when saving a scenario. Buildings that are in limbo and laser
/// fence segments are skipped, since those are recreated rather than stored.
/// </summary>
/// <param name="ini">The INI file to write the building data to.</param>
void BuildingClass::Write_All(CCINIClass & ini)
{
	/*
	**	First, clear out all existing building data from the ini file.
	*/
	ini.Clear(INI_NAME);

	/*
	**	Write the data out.
	*/
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass * building = Buildings[index];
		if (!building->IsInLimbo && !building->Class->IsLaserFence) {
			building->Write_INI(ini);
		}
	}
}


/***********************************************************************************************
 * BuildingClass::Write_INI -- Write out the building data to the INI file specified.          *
 *                                                                                             *
 *    This will store the building data (as it relates to scenario initialization) to the      *
 *    INI database specified.                                                                  *
 *                                                                                             *
 * INPUT:   ini   -- Reference to the INI database that the building data will be stored to.   *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/06/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
void BuildingClass::Write_INI(CCINIClass & ini)
{
	char	uname[10];
	char	buf[127];

	sprintf(uname, "%d", Fetch_ID());
	int behavior;
	if (BuildingLight != NULL) {
		behavior = BuildingLight->Behavior;
	} else {
		behavior = 0;
	}

	char const * tag_name;
	if (Tag != NULL && Tag->Class != NULL) {
		tag_name = (char const *)Tag->Class->IniName;
	} else {
		tag_name = "None";
	}
	Dir256 facing = PrimaryFacing.Current().As_Dir256();
	sprintf(buf, "%s,%s,%d,%d,%d,%d,%s,%d,%d,%d,%d,%d",
		(char const *)House->Class->IniName,
		(char const *)Class->IniName,
		(int)(HealthRatio*256 + .5),
		Get_Cell().X,
		Get_Cell().Y,
		facing,
		tag_name,
		IsAllowedToSell,
		IsToRebuild,
		IsOn,
		UpgradeLevel,
		behavior
	);

	for (int i = 0; i < BUILDING_UPGRADE_MAX; i++) {
		sprintf(&buf[strlen(buf)], ",%s", Upgrades[i] != NULL ? (char const *)Upgrades[i]->IniName : "None");
	}

	sprintf(&buf[strlen(buf)], ",%d", IsToRepair != 0);
	sprintf(&buf[strlen(buf)], ",%d", IsNominal != 0);
	ini.Put_String(INI_NAME, uname, buf);
}


/***********************************************************************************************
 * BuildingClass::Target_Coord -- Return the coordinate to use when firing on this building.   *
 *                                                                                             *
 *    This routine will determine the "center" location of this building for purposes of       *
 *    targeting. Usually, this location is somewhere near the foundation of the building.      *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns with the coordinate to use when firing upon this building (or trying to    *
 *          walk onto it).                                                                     *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/19/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
Coord BuildingClass::Target_Coord(void) const
{
	return(BASECLASS::Target_Coord() + Class->TargetCoordOffset);
}


/***********************************************************************************************
 * BuildingClass::Factory_AI -- Handle factory production and initiation.                      *
 *                                                                                             *
 *    Some building (notably the computer controlled ones) can have a factory object attached. *
 *    This routine handles processing of that factory and also detecting when production       *
 *    should begin in order to initiate production.                                            *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   Only call this routine once per building per game logic loop.                   *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/29/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
void BuildingClass::Factory_AI(void)
{
	/*
	**	Handle any production tied to this building. Only computer controlled buildings have
	**	production attached to the building itself. The player uses the sidebar interface for
	**	all production control.
	*/
	if (Factory != NULL && Factory->Has_Completed() && PlacementDelay == 0) {
		TechnoClass * product = Factory->Get_Object();
//		FactoryClass * fact = Factory;

		switch (Exit_Object(product)) {

			/*
			**	If the object could not leave the factory, then either request
			**	a transport, place the (what must be a) building using another method, or
			**	abort the production and refund money.
			*/
			case 0:
				if (product->What_Am_I() == RTTI_BUILDING && product->Techno_Type_Class()->IsNaval) {
					House->IsNavalPlaceable = false;
				}
				Factory->Abandon();
				delete (FactoryClass *)Factory;
				Factory = 0;
				break;

			/*
			**	Exiting this building is prevented by some temporary blockage. Wait
			**	a bit before trying again.
			*/
			case 1:
				PlacementDelay = int(Rule->PlacementDelay * TICKS_PER_MINUTE);
				break;

			/*
			**	The object was successfully sent from this factory. Inform the house
			**	tracking logic that the requested object has been produced.
			*/
			case 2:
				if (Class->CreateUnitSound != VOC_NONE) {
					Sound_Effect(Class->CreateUnitSound, PositionCoord);
				}
				House->Just_Built(product);
				Release_Vehicle_Clones(product);
//				fact->Completed();
				Factory->Completed();
//				delete fact;
				delete (FactoryClass *)Factory;
				Factory = 0;
				break;

			default:
				break;
		}
	}

	/*
	**	Pick something to create for this factory.
	*/
	if (House->IsStarted && Mission != MISSION_CONSTRUCTION && Mission != MISSION_DECONSTRUCTION) {

		/*
		**	Buildings that produce other objects have special factory logic handled here.
		*/
		if (Class->ToBuild != RTTI_NONE) {
			if (Factory != NULL) {

				/*
				**	If production has halted, then just abort production and make the
				**	funds available for something else.
				*/
				if (PlacementDelay == 0 && !Factory->Is_Building()) {
					Factory->Abandon();
					delete (FactoryClass *)Factory;
					Factory = 0;
				}

			} else {

				/*
				**	Only look to start production if there is at least a small amount of
				**	money available. In cases where there is no practical money left, then
				**	production can never complete -- don't bother starting it.
				*/
				if (House->IsStarted && House->Available_Money() > 10 && !(Builds_Alone(NULL) && Other_Factory_Producing())) {
					// The advanced computer player keeps its naval yards at work beside the war factories.
					bool const makes_ships = Class->IsNaval && House->Leads_Own_Army();
					TechnoTypeClass const * techno = makes_ships ? House->AdvancedAI->Choose_Production(RecruiterClass::SHIPS) : House->Suggest_New_Object(Class->ToBuild, false);

					if (techno != NULL && techno->Unit.Service.IsBuiltAlone && Other_Factory_Producing()) {
						return;
					}

					// A naval factory builds only naval units, and any other factory only other units.
					if (techno != NULL && techno->What_Am_I() == RTTI_UNITTYPE && techno->IsNaval != Class->IsNaval) {
						return;
					}

					/*
					**	If a suitable object type was selected for production, then start
					**	producing it now.
					*/
					if (techno != NULL && House->May_Start_Choice(*techno)) {
						Start_Production_Of(*techno);
					}
				}
			}
		}
	}
}


/// <summary>
/// Is another structure of this owner that builds the same kind already producing? Where Builds_Alone, one factory of a
/// kind works at a time, so extra factories do not build a copy each.
/// </summary>
bool BuildingClass::Other_Factory_Producing(void) const
{
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass const * other = Buildings[index];
		if (other != this && other->House == House && other->Factory != NULL && other->Class->ToBuild == Class->ToBuild
			&& other->Class->IsNaval == Class->IsNaval) {
			return(true);
		}
	}
	return(false);
}


/// <summary>
/// Gives this structure a factory building the type and starts it. Returns false, with no factory
/// left on the structure, when the factory refuses the type. The structure must have no factory yet.
/// </summary>
bool BuildingClass::Start_Production_Of(TechnoTypeClass const & type)
{
	Factory = new FactoryClass;
	if (Factory == NULL) {
		return false;
	}
	if (!Factory->Set(type, *House, false)) {
		delete (FactoryClass *)Factory;
		Factory = 0;
		return false;
	}
	House->Production_Begun(Factory->Get_Object());
	Factory->Start(false);
	return true;
}


/***********************************************************************************************
 * BuildingClass::Charging_AI -- Handles the special charging logic for Tesla coils.           *
 *                                                                                             *
 *    This handles the special logic required of the charging tesla coil. It requires special  *
 *    processing since its charge up is dependant upon the target and power surplus of the     *
 *    owning house.                                                                            *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/29/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
void BuildingClass::Charging_AI(void)
{
	if (PrimaryWeapon != NULL && PrimaryWeapon->IsElectric && BState != BSTATE_CONSTRUCTION) {
		if (TarCom != NULL && IsOn) {
			if (!IsCharged) {
				if (IsCharging) {
					BuildingStage.Graphic_Logic();
//					if (stagechange) {
						if (BuildingStage.Fetch_Stage() >= (Anims[BANIM_TURRET] != NULL ? Anims[BANIM_TURRET]->Class->LoopEnd : 12)) {
							IsCharged = true;
							IsCharging = false;
							Set_Rate(0);
							BuildingStage.Set_Rate(0);
						}
//					}
				} else if (!Arm) {
					if (Can_Fire(TarCom, 0) < FIRE_ILLEGAL || Can_Fire(TarCom, 1) < FIRE_ILLEGAL) {
						Charge_Turret();
						BuildingStage.Set_Rate(Class->TurretChargeAnimRate);
						Sound_Effect(Rule->TeslaCharge, PositionCoord);
					}
					return;
				}
			}
		} else {
			if (IsCharging || IsCharged) {
				Discharge_Turret();
			}
		}
	}
}


/***********************************************************************************************
 * BuildingClass::Repair_AI -- Handle the repair (and sell) logic for the building.            *
 *                                                                                             *
 *    This routine handle the repair animation and healing logic. It also detects when the     *
 *    (computer controlled) building should begin repair or sell itself.                       *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   Only call this routine once per building per game logic loop.                   *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/29/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
void BuildingClass::Repair_AI(void)
{
	// ExtendedPlayerRepair (Phobos) leaves the repair of a person's structures to one switch.
	bool const is_switched = Rule->InterfaceKeys.General.IsRepairToggle && House->Is_Human_Player();
	if (is_switched && !House->IsAutoRepair && IsRepairing) {
		Repair(0);
	}
	if ((is_switched ? House->IsAutoRepair : House->IQ >= Rule->IQRepairSell) && Mission != MISSION_CONSTRUCTION && Mission != MISSION_DECONSTRUCTION) {
		/*
		**	Possibly start repair process if the building is below half strength.
		*/
//		unsigned ratio = MIN(House->Smartness, 0x00F0);
		if (Can_Repair()) {
			if (House->Available_Money() >= Rule->RepairThreshhold) {
				if (!House->DidRepair) {
					if (!IsRepairing && (IsCaptured || IsToRepair || House->Is_Human_Player())) {
						House->DidRepair = true;	// flag that this house did its repair allocation for this frame
						Repair(1);

						if (!House->Is_Human_Player()) {
							House->RepairTimer = Random_Pick((int)(House->RepairDelay * (TICKS_PER_MINUTE/4)), (int)(House->RepairDelay * TICKS_PER_MINUTE * 2));
						}
					}
				}
			} else {
				if ((Session.Type != GAME_NORMAL || IsAllowedToSell) &&
					IsTickedOff &&
					(unsigned)House->Control.IQ >= (unsigned)Rule->IQSellBack &&
					(unsigned)Random_Pick(0, 50) < (unsigned)House->Control.TechLevel &&
					Tag == NULL &&
					Class->ToBuild != RTTI_BUILDINGTYPE &&
					HealthRatio < Rule->ConditionRed)
				{
					Assign_Planning_Path();
				}
			}
		}
	}

	/*
	**	If it is repairing, then apply any repair effects as necessary.
	*/
	if (IsRepairing && (Frame % (int)(Rule->RepairRate * TICKS_PER_MINUTE)) == 0) {
		IsWrenchVisible = (IsWrenchVisible == false);
		int cost = Class->Repair_Cost();
		int step = Class->Repair_Step();

		int shapenum = Shape_Number();

		/*
		**	Check for and expend any necessary monies to continue the repair.
		*/
		if (House->Available_Money() >= cost) {
			House->Spend_Money(cost);
			Strength += step;
			EstimatedHealth += step;

			if (Strength >= Class->MaxStrength) {
				Strength = Class->MaxStrength;
				EstimatedHealth = Strength;
				IsRepairing = false;
			}

			// A repair step changes only the form of the animations the structure is running; it starts none (BuildingClass::AI_Repair, 0x450630).
			Set_Anim_Damage_State(Is_Damaged_Art());

			if (HealthRatio > Rule->ConditionYellow && ParticleSystems[ATTACHED_PARTICLE_DAMAGE] != NULL) {
				ParticleSystems[ATTACHED_PARTICLE_DAMAGE]->Delete_Me();
			}

			if (Shape_Number() != shapenum) {
				IsToDisplay = true;
			}
		} else if (Rule->IsRepairStopOnInsufficientFunds || !House->Is_Human_Player()) {
			IsRepairing = false;
		}
	}
}


/// <summary>
/// Pays this building's owner the cash its type produces, once the interval has run out.
/// The interval keeps running while the building cannot pay. A building pays only while it is
/// open for business, not being sold, owned by a house that is not passive, captured if it
/// needs an engineer, and, if it runs on power, supplied with all of it.
/// </summary>
void BuildingClass::Produce_Cash_AI(void)
{
	if (!HasOpened || Class->ProduceCashDelay <= 0 || ProduceCashRemaining == 0) {
		return;
	}

	// The most negative amount cannot be negated for the drain path.
	int amount = Class->ProduceCashAmount;
	if (amount == 0 || amount == std::numeric_limits<int>::min()) {
		return;
	}

	// The interval runs on through an outage. An outage only skips the payment due at its end (BuildingClass::AI, 0x43FD56).
	ProduceCashTimer.Start();
	if (ProduceCashTimer != 0) {
		return;
	}
	ProduceCashTimer = Class->ProduceCashDelay;

	if (Mission == MISSION_DECONSTRUCTION || MissionQueue == MISSION_DECONSTRUCTION) {
		return;
	}

	if (House->Class->IsMultiplayPassive) {
		return;
	}

	// gamemd pays only while IsPowerOnline (0x4555D0) holds, and that needs HasEngineer on a NeedsEngineer building.
	if (Class->IsNeedsEngineer && !HasEngineer) {
		return;
	}

	// The house's supply is consulted even for a building that drains none of it.
	if (Class->IsPowered && (!Is_Powered_On() || House->Power_Fraction() < 1.0)) {
		return;
	}

	// Clamping lands the budget exactly on zero, so the last installment is paid in full.
	if (ProduceCashRemaining > 0) {
		amount = std::clamp(amount, -ProduceCashRemaining, ProduceCashRemaining);
	}

	// A payment the credits cannot hold is refused rather than charged against the budget.
	if (amount > 0 && House->Credits > std::numeric_limits<int>::max() - amount) {
		return;
	}

	if (ProduceCashRemaining > 0) {
		ProduceCashRemaining -= (amount < 0) ? -amount : amount;
	}

	if (amount > 0) {
		House->Earn_Money(amount);
	} else {
		House->Spend_Money(-amount);
	}
	Show_Produced_Cash(amount);
}


/// <summary>
/// Shows the cash this building paid as floating text when its type has ProduceCashDisplay=yes and the local
/// player owns it or is allied with its owner. Cash paid sooner than DisplayCreditsDelay after the last text is
/// added to the next one. A gain shows in green with a plus sign, a loss in red with a minus sign.
/// </summary>
/// <param name="amount">The credits paid to the owner, negative for credits taken.</param>
void BuildingClass::Show_Produced_Cash(int amount)
{
	if (!Class->IsProduceCashDisplay || amount == 0 || PlayerPtr == NULL || (House != PlayerPtr && !House->Is_Ally(PlayerPtr))) {
		return;
	}

	ProduceCashShownPending += amount;
	if (Frame - ProduceCashShownFrame < (int)(Rule->DisplayCreditsDelay * TICKS_PER_MINUTE) || ProduceCashShownPending == 0) {
		return;
	}

	int const shown = ProduceCashShownPending;
	ProduceCashShownPending = 0;
	ProduceCashShownFrame = Frame;
	int const scheme = Fetch_Scheme_Index_By_Name(shown > 0 ? "Green" : "Red", NUM_INTENSITY_LEVELS);
	if (scheme >= 0) {
		char text[32];
		snprintf(text, sizeof(text), "%c$%d", shown > 0 ? '+' : '-', shown > 0 ? shown : -shown);
		Add_Flying_Text(text, Center_Coord(), scheme);
		if (AutoTest_Active()) {
			DebugString("AUTOTEST producecash frame %d %s shows %s\n", Frame, Class->Name(), text);
		}
	}
}


/// <summary>
/// Shows the credits noted by Note_Income as floating text, once every DisplayIncome.Delay frames, when the type's
/// DisplayIncome (or [AudioVisual] DisplayIncome) is on and the owner is a human player or DisplayIncome.AllowAI is set.
/// The noted credits are dropped whether or not a text shows.
/// </summary>
void BuildingClass::Show_Income(void)
{
	if (IncomePending == 0) {
		return;
	}
	int const delay = Class->DisplayIncomeDelay > 0 ? Class->DisplayIncomeDelay : Rule->DisplayIncomeDelay;
	if (Frame % delay != 0) {
		return;
	}
	int const amount = IncomePending;
	IncomePending = 0;
	if ((Rule->IsDisplayIncomeAllowAI || House->Is_Human_Player()) && Class->DisplayIncome.Shown(Rule->DisplayIncome.Shown(false))) {
		unsigned const houses = Class->DisplayIncome.Allowed_Houses(Rule->DisplayIncome.Allowed_Houses(PhobosRules::HOUSE_ALL));
		Add_Flying_Money(amount, this, House, houses, Center_Coord(), Class->DisplayIncome.Offset());
	}
}


/// <summary>
/// Pays this building's current owner the capture bonus its type grants.
/// The caller decides whether the house the building came from qualifies. A type granting the
/// bonus once will not grant it again, and a house outside the contest is paid nothing.
/// </summary>
void BuildingClass::Produce_Cash_Startup(void)
{
	if (Class->ProduceCashStartup <= 0 || House->Class->IsMultiplayPassive) {
		return;
	}

	if (Class->IsProduceCashStartupOneTime && IsProduceCashStartupPaid) {
		return;
	}

	if (House->Credits > std::numeric_limits<int>::max() - Class->ProduceCashStartup) {
		return;
	}

	IsProduceCashStartupPaid = true;
	House->Earn_Money(Class->ProduceCashStartup);
	Show_Produced_Cash(Class->ProduceCashStartup);
}


/// <summary>
/// The one item this tech secret lab offers its owner.
/// The type's SecretInfantry, SecretUnit and SecretBuilding keys come first, in that order, and
/// the item drawn when the game started comes after them.
/// </summary>
/// <returns>The item, or null when the lab offers none.</returns>
TechnoTypeClass const * BuildingClass::Secret_Item(void) const
{
	if (Class->SecretInfantry != NULL) return(Class->SecretInfantry);
	if (Class->SecretUnit != NULL) return(Class->SecretUnit);
	if (Class->SecretBuilding != NULL) return(Class->SecretBuilding);
	return(SecretProduct);
}


/***********************************************************************************************
 * BuildingClass::Animation_AI -- Handles normal building animation processing.                *
 *                                                                                             *
 *    This will process the general building animation mechanism. It detects when the          *
 *    building animation sequence has completed and flags the building to perform mission      *
 *    changes as a result.                                                                     *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   Call this routine only once per building per game logic loop.                   *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/29/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
void BuildingClass::Animation_AI(void)
{
	bool stagechange = Graphic_Logic();
	bool toloop = false;

	Update_Anim_Appearance();

	// A naval repair yard keeps its production animation, which plays the ship's exit to its end (gamemd UpdateAnimations 0x4509D0 tests Naval).
	// The repair animation takes its damaged form below ConditionYellow, as in gamemd (0x4509D0 picks the form by health ratio).
	if (Class->IsCanUnitRepair && !Class->IsNaval && Mission != MISSION_REPAIR && (Anims[BANIM_PRODUCTION] != NULL || Anims[BANIM_SPECIAL_TWO] != NULL)) {
		Begin_Anim(BANIM_SPECIAL_THREE, Is_Damaged_Art());
		End_Anim(BANIM_PRODUCTION);
		End_Anim(BANIM_SPECIAL_TWO);
	}

	if (Class->IsRefinery && !Class->PhobosKeys.IsRefineryNormalActiveAnim) {
		Update_Storage_Anims();
	}

	// gamemd's UpdateAnimations (0x4509D0) tests BState != 0, so the absorber art waits for construction to finish.
	if (Class->IsInfantryAbsorb && Class->ExtraPowerBonus > 0 && BState != BSTATE_CONSTRUCTION && !IsInLimbo) {
		Update_Absorber_Anims();
	}

	Update_Super_Anims();

	if (Class->IsSiloDamage) {
		int amount = 0;
		if (Class->Capacity > 0) {
			amount = (int)((double)(4 * Storage.Get_Total_Amount()) / Class->Capacity + 0.5);
		}
		int stage = amount < 0 ? 0 : (amount > 3 ? 3 : amount);
		AnimClass * anim = Anims[BANIM_SPECIAL_ONE];
		if (stage != 0) {
			if (anim == NULL) {
				Begin_Anim(BANIM_SPECIAL_ONE, false);
			}
			Anims[BANIM_SPECIAL_ONE]->Set_Stage(stage);
		} else {
			if (anim != NULL) {
				End_Anim(BANIM_SPECIAL_ONE);
			}
		}

	}

	if ((!Is_Turret_Equipped() && !Class->IsHasChargeAnim) || Mission == MISSION_CONSTRUCTION || Mission == MISSION_DECONSTRUCTION) {
		if (stagechange) {

			/*
			**	Check for animation end or if special case of MCV deconstructing when it is allowed
			**	to convert back into an MCV.
			*/
			BuildingTypeClass::AnimControlType const * ctrl = Fetch_Anim_Control();

			/*
			**	When the last frame of the current animation sequence is reached, flag that
			**	a new mission may be started. This must occur before the animation actually
			**	loops so that if a mission change does occur, it will have a chance to change
			**	the building graphic before the last frame is replaced by the first frame of
			**	the loop.
			*/
			if (Fetch_Stage() == ctrl->Start+ctrl->Count-1  || (ArchiveTarget == NULL && Class->UndeploysInto != NULL && Mission == MISSION_DECONSTRUCTION && Fetch_Stage() == Class->PhobosKeys.SellBuildupLength)) {
				IsReadyToCommence = true;
			}

			/*
			**	If the animation advances beyond the last frame, then start the animation
			**	sequence over from the beginning.
			*/
			if (Fetch_Stage() >= ctrl->Start+ctrl->Count) {
				toloop = true;
			}
			IsToDisplay = true;
		} else {
			if (BState == BSTATE_NONE || Fetch_Rate() == 0) {
				IsReadyToCommence = true;
			}
		}
	}

	if (Is_Turret_Equipped() || Class->IsHasChargeAnim) {
		Set_Turret_Frame(true);
	}

	/*
	**	The animation sequence has looped. Restart it and flag this loop condition.
	**	This is used to tell the mission system that the animation has completed. It
	**	also signals that now is a good time to act on any pending mission.
	*/
	if (toloop) {
		BuildingTypeClass::AnimControlType const * ctrl = Fetch_Anim_Control();
		if (BState == BSTATE_CONSTRUCTION || BState == BSTATE_IDLE) {
			Set_Rate(Options.Normalize_Delay(ctrl->Rate));
		} else {
			Set_Rate(ctrl->Rate);
		}
		Set_Stage(ctrl->Start);
		Mark(MARK_CHANGE);
	}
}


/***********************************************************************************************
 * BuildingClass::How_Many_Survivors -- This determine the maximum number of survivors.        *
 *                                                                                             *
 *    This routine is called to determine how many survivors should run from this building     *
 *    when it is either sold or destroyed. Buildings that are captured have fewer survivors.   *
 *    The number of survivors is a portion of the cost of the building divided by the cost     *
 *    of a minigunner.                                                                         *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns with the number of soldiers that should run from this building.            *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   08/04/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
int BuildingClass::How_Many_Survivors(void) const
{
	if (IsSurvivorless || IsCrewTrapped || !Class->IsCrew) return(0);

	/*
	**	The divisor follows the house's place in [Sides], as BuildingClass::GetCrewCount (0x451330)
	**	reads its SideIndex, unless the side's own section sets SurvivorDivisor. A house on a place
	**	the rules give no divisor, or on no side, releases no survivors.
	*/
	int divisor = 0;
	if (House->Class->Side != SIDE_NONE && House->Class->Side < Sides.Count()) {
		divisor = Sides[House->Class->Side]->Survivor_Divisor();
	}
	if (divisor == 0) return(0);
	if (IsCaptured) divisor *= 2;
	int count = Refund_Amount() / divisor;
	return(std::clamp(count, 1, 5));
}


/***********************************************************************************************
 * BuildingClass::Get_Image_Data -- Fetch the image pointer for the building.                  *
 *                                                                                             *
 *    This routine will return with a pointer to the shape data for the building. The shape    *
 *    data is different than normal when the building is undergoing construction and           *
 *    disassembly.                                                                             *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns with a pointer to the shape data for this building.                        *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   08/06/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
void const * BuildingClass::Get_Image_Data(void) const
{
	if (BState == BSTATE_CONSTRUCTION) {
		return(Class->Get_Buildup_Data());
	}
	return(Class->Get_Image_Data());
}


/// <summary>
/// Adds an upgrade to this building.
/// This routine plugs another upgrade into the building. The building is brought back
/// to full strength as part of the process and its animations are restarted so that
/// the new hardware appears. A wall tower cycles its turret instead.
/// </summary>
/// <returns>bool; Was the upgrade accepted?</returns>
bool BuildingClass::Add_Upgrade(void)
{
	if (Strength != Class->MaxStrength) {
		Strength = Class->MaxStrength;
		Set_Anim_Damage_State(false);
		if (HealthRatio > Rule->ConditionYellow) {
			if (ParticleSystems[ATTACHED_PARTICLE_DAMAGE]) {
				ParticleSystems[ATTACHED_PARTICLE_DAMAGE]->Delete_Me();
			}
		}
		for (BAnimType i = BANIM_ACTIVE_ONE; i <= BANIM_ACTIVE_FOUR; i++) {
			if (Anims[i] == NULL) {
				Begin_Anim(i, false);
			}
		}
		IsToDisplay = true;
	}

	if (Class == Rule->WallTower) {
		int index = TurretIndex + 1;
		if (index > 2) index = 0;
		Set_Turret_Index(index);
		UpgradeLevel++;
		return(true);
	}

	if (UpgradeLevel == Class->Upgrades) {
		return(false);
	}

	UpgradeLevel++;
	Begin_Anim((BAnimType)(UpgradeLevel - 1), Is_Damaged_Art());

	return(true);
}


/// <summary>
/// Removes the most recent upgrade from this building.
/// This routine is used when an upgrade is sold or destroyed. Its animation is
/// stopped, and any super weapon that came with it is taken away from the house.
/// </summary>
/// <returns>bool; Was an upgrade actually removed?</returns>
bool BuildingClass::Remove_Upgrade(void)
{
	if (UpgradeLevel == 0) {
		return(false);
	}

	bool super = false;
	if (Upgrades[UpgradeLevel-1] != NULL && (Upgrades[UpgradeLevel-1]->SuperWeapon != SUPER_NONE || Upgrades[UpgradeLevel-1]->SuperWeaponList.Count() > 0)) {
		super = true;
	}

	if (Upgrades[UpgradeLevel-1] != NULL && Upgrades[UpgradeLevel-1]->IsTurretEquipped) {
		End_Anim(BANIM_TURRET);
		Upgrades[UpgradeLevel-1] = NULL;
		UpgradeLevel = 0;
		TurretIndex = -1;
		if (super) House->Update_Present_Super_Weapons();
		return(true);
	}

	End_Anim((BAnimType)(UpgradeLevel-1));
	Upgrades[--UpgradeLevel] = NULL;
	if (super) House->Update_Present_Super_Weapons();
	return(true);

}


// The idle, four active and super slots one and three take a garrisoned name (UpdateAnims 0x458330,
// BeginMode 0x447780), except that Place 0x445F80 gives it only to the idle and ACTIVE_ONE slots.
// Other slots never take one.
static bool Has_Garrisoned_Anim(BAnimType anim)
{
	return(anim == BANIM_IDLE || (anim >= BANIM_ACTIVE_ONE && anim <= BANIM_ACTIVE_FOUR) || anim == BANIM_SUPER_ONE || anim == BANIM_SUPER_THREE);
}


/// <summary>
/// Starts one of this building's attached animations.
/// This routine is used when the building enters a state that its type provides an
/// animation for. Slots the type leaves blank are quietly ignored, so a caller may
/// begin an animation without first checking that the building has one.
/// </summary>
/// <param name="anim">The animation slot to start.</param>
/// <param name="damaged">Should the damaged form of the animation be used?</param>
/// <param name="delay">The delay in game frames before the animation begins.</param>
/// <param name="garrisoned">Should the garrisoned form be used while the building has occupants? Pass false for the base form.</param>
void BuildingClass::Begin_Anim(BAnimType anim, bool damaged, int delay, bool garrisoned)
{
	char const * name = NULL;
	if (damaged) {
		name = Class->AnimData[anim].AnimDamaged ;
	} else if (garrisoned && Occupants.Count() > 0 && Has_Garrisoned_Anim(anim)) {
		name = Class->AnimData[anim].AnimGarrisoned;
	} else {
		name = Class->AnimData[anim].Anim;
	}
	if (name != NULL && name[0] != '\0') {
		Create_Anim(name, anim, damaged, delay);
	}
}


/// <summary>
/// Starts the animation a factory shows as a unit leaves. The RoofProductionAnim keys (Phobos) replace ProductionAnim for
/// one that leaves through the roof.
/// </summary>
/// <param name="through_roof">Does the unit leave through the roof?</param>
void BuildingClass::Begin_Production_Anim(bool through_roof)
{
	bool const damaged = Is_Damaged_Art();
	PhobosBuildingKeys const & keys = Class->PhobosKeys;
	if (!through_roof || !keys.Has_Roof_Anim()) {
		Begin_Anim(BANIM_PRODUCTION, damaged);
		return;
	}

	AnimTypeClass const * type = keys.RoofAnim;
	if (damaged && keys.RoofAnimDamaged != NULL) {
		type = keys.RoofAnimDamaged;
	}
	if (Occupants.Count() > 0 && keys.RoofAnimGarrisoned != NULL) {
		type = keys.RoofAnimGarrisoned;
	}

	// The animation is placed by the roof values, which the slot holds while it is created.
	BuildingTypeClass::AnimDataType & slot = Class->AnimData[BANIM_PRODUCTION];
	BuildingTypeClass::AnimDataType const plain = slot;
	slot.Location.X = keys.RoofAnimX.value_or(slot.Location.X);
	slot.Location.Y = keys.RoofAnimY.value_or(slot.Location.Y);
	slot.YSort = keys.RoofAnimYSort.value_or(slot.YSort);
	slot.ZAdjust = keys.RoofAnimZAdjust.value_or(slot.ZAdjust);
	slot.Powered = keys.RoofAnimPowered.value_or(slot.Powered);
	slot.PoweredLight = keys.RoofAnimPoweredLight.value_or(slot.PoweredLight);
	slot.PoweredEffect = keys.RoofAnimPoweredEffect.value_or(slot.PoweredEffect);
	slot.PoweredSpecial = keys.RoofAnimPoweredSpecial.value_or(slot.PoweredSpecial);
	bool const needs_power = (Class->IsPowered && Class->Drain > 0 && (slot.Powered || slot.PoweredLight || slot.PoweredEffect)) || (Class->IsPoweredSpecial && slot.PoweredSpecial);
	char const * const name = type != NULL ? type->Name() : plain.Anim;
	if (name[0] != '\0' && (!needs_power || Is_Powered_On())) {
		AUTOTEST_LOG("roof animation %s of %s at %d,%d frame %d\n", name, Class->Name(), slot.Location.X, slot.Location.Y, Frame);
		Create_Anim(name, BANIM_PRODUCTION, damaged, 0);
	}
	slot = plain;
}


// Reference runs of Mental Omega's spawner structures (Strength 10, an ActiveAnim that damages them) show the building outliving
// its delivery superweapon's 9-frame charge, so the active animation's first damage waits this many frames.
static int const OPENING_DAMAGE_DELAY = 5;

/// <summary>
/// Returns the extra frames the opening active animation waits before it starts when it damages the building.
/// Only Ares rules delay it; stock rules start it at once.
/// </summary>
int BuildingClass::Opening_Damage_Delay(void) const
{
	if (!Are_Ares_Rules()) {
		return(0);
	}
	AnimType const animtype = AnimTypeClass::From_Name(Class->AnimData[BANIM_ACTIVE_ONE].Anim);
	return(animtype != ANIM_NONE && AnimTypes[animtype]->Damage > 0 ? OPENING_DAMAGE_DELAY : 0);
}

/// <summary>
/// Starts the animations a building shows from the moment it is on the map, as
/// BuildingClass::Place (0x445F80) and BuildingClass::BeginMode (0x447780) do. A building
/// other than a refinery gets its idle animation and the four active ones. A refinery gets
/// only the active animation for how full it is, and so shows one ore level at a time.
/// </summary>
/// <param name="damaged">Should the damaged form of the animations be used?</param>
/// <param name="delay">The delay in game frames before the first active animation begins.</param>
/// <param name="placed">True when placing the building (Grand_Opening). Placement garrisons only the idle and ACTIVE_ONE slots.</param>
void BuildingClass::Begin_Opening_Anims(bool damaged, int delay, bool placed)
{
	if (Class->IsRefinery && !Class->PhobosKeys.IsRefineryNormalActiveAnim) {
		Begin_Anim((BAnimType)(BANIM_ACTIVE_ONE + Storage_Anim_Level()), damaged, delay, !placed);
		return;
	}
	Begin_Anim(BANIM_IDLE, damaged);
	Begin_Anim(BANIM_ACTIVE_ONE, damaged, delay + Opening_Damage_Delay());
	Begin_Anim(BANIM_ACTIVE_TWO, damaged, 0, !placed);
	Begin_Anim(BANIM_ACTIVE_THREE, damaged, 0, !placed);
	Begin_Anim(BANIM_ACTIVE_FOUR, damaged, 0, !placed);
}


/// <summary>
/// Freezes or resumes the animations whose Powered flag is set, each on the frame it has reached.
/// The placement and owner-change paths of a NeedsEngineer structure call this routine, as
/// gamemd's DisableStuff (0x452480) and the SetOwningHouse loop (0x448260) do.
/// </summary>
/// <param name="frozen">Should the animations be frozen (true) or resumed (false)?</param>
void BuildingClass::Freeze_Powered_Anims(bool frozen)
{
	for (int index = 0; index < BANIM_COUNT; index++) {
		if (Class->AnimData[index].Powered && Anims[index] != NULL) {
			if (frozen) {
				Anims[index]->Disable();
			} else {
				Anims[index]->Enable();
			}
		}
	}
}


/// <summary>
/// Tells how full this refinery is, as a number from 0 for under a quarter of what it can
/// hold to 3 for three quarters or more. This is the ore level the refinery's active
/// animations show, one level to each of its four.
/// </summary>
int BuildingClass::Storage_Anim_Level(void) const
{
	int level = 0;
	if (Class->Capacity > 0) {
		level = (Storage.Get_Total_Amount() * 4) / Class->Capacity;
	}
	return(std::clamp(level, 0, 3));
}


/// <summary>
/// Keeps a refinery's active animation in step with how full it is, as the refinery part of
/// BuildingClass::UpdateAnimations (0x4509D0) does: when the ore level changes, the animation
/// for the old level ends and the one for the new level begins.
/// </summary>
void BuildingClass::Update_Storage_Anims(void)
{
	int const level = Storage_Anim_Level();
	for (int slot = BANIM_ACTIVE_ONE; slot <= BANIM_ACTIVE_FOUR; slot++) {
		if (slot - BANIM_ACTIVE_ONE != level) {
			End_Anim((BAnimType)slot);
		}
	}
	if (Anims[BANIM_ACTIVE_ONE + level] == NULL) {
		Begin_Anim((BAnimType)(BANIM_ACTIVE_ONE + level), Is_Damaged_Art());
	}
}


/// <summary>
/// Shows a power absorber that makes more power for each soldier inside, such as the
/// bio reactor, in the state it is in: its first active animation while it is empty and its
/// second one while it has someone inside, as BuildingClass::UpdateAnimations (0x4509D0) does.
/// </summary>
void BuildingClass::Update_Absorber_Anims(void)
{
	bool const damaged = Is_Damaged_Art();
	if (Cargo.How_Many() < 1) {
		End_Anim(BANIM_ACTIVE_TWO);
		if (Anims[BANIM_ACTIVE_ONE] == NULL) {
			Begin_Anim(BANIM_ACTIVE_ONE, damaged);
		}
	} else {
		End_Anim(BANIM_ACTIVE_ONE);
		if (Anims[BANIM_ACTIVE_TWO] == NULL) {
			Begin_Anim(BANIM_ACTIVE_TWO, damaged);
		}
	}
}


// Multiply frame counts by this rather than divide: the float product sets the boundary frame of the charge check.
static float const FRAMES_TO_MINUTES = 1.0f / TICKS_PER_MINUTE;


/// <summary>
/// Plays the animations that show how charged a superweapon building is, after the
/// superweapon parts of BuildingClass::Place (0x445F80) and BuildingClass::UpdateAnimations
/// (0x4509D0). The first animation plays while the weapon charges. When it has less than
/// ChargedAnimTime minutes left to charge, the second one takes over and plays through once.
/// The third plays for as long as the weapon is ready, and when the weapon is fired and starts
/// charging again, the third is removed, the fourth plays through once and the first begins again.
/// </summary>
void BuildingClass::Update_Super_Anims(void)
{
	// A structure with no SuperWeapon= follows the first weapon of SuperWeapons= it grants.
	SuperWeaponType const primary = Class->SuperWeapon != SUPER_NONE ? Class->SuperWeapon : Fetch_First_Super_Weapon();
	if (primary == SUPER_NONE || primary >= House->SuperWeapon.Count() || Class->ChargedAnimTime > 990.0f) {
		return;
	}
	if (IsInLimbo || !HasOpened || Mission == MISSION_CONSTRUCTION || Mission == MISSION_DECONSTRUCTION) {
		return;
	}
	SuperClass const * super = House->SuperWeapon[primary];
	if (super == NULL || !super->Is_Present()) {
		return;
	}

	bool const damaged = Is_Damaged_Art();
	if (super->Is_Ready()) {
		// A ready animation that a power shortfall removed stays away until the power comes back.
		if (Anims[BANIM_SUPER_THREE] == NULL && !AnimStates[BANIM_SUPER_THREE]) {
			End_Anim(BANIM_SUPER_FOUR);

			// A charge that is still finishing plays out; the ready animation starts when it ends.
			if (Anims[BANIM_SUPER_TWO] == NULL) {
				if (Anims[BANIM_SUPER_ONE] != NULL) {
					End_Anim(BANIM_SUPER_ONE);
					Begin_Anim(BANIM_SUPER_TWO, damaged);
				} else {
					Begin_Anim(BANIM_SUPER_THREE, damaged);
				}
			}
		}
	} else if (Class->ChargedAnimTime < super->Control.Value() * FRAMES_TO_MINUTES) {
		// Only the ready animation is replaced by the fourth; a second animation still playing runs to its end (0x4509D0).
		if (Anims[BANIM_SUPER_THREE] != NULL) {
			End_Anim(BANIM_SUPER_THREE);
			Begin_Anim(BANIM_SUPER_FOUR, damaged);
		} else if (Anims[BANIM_SUPER_FOUR] == NULL && Anims[BANIM_SUPER_ONE] == NULL && Anims[BANIM_SUPER_TWO] == NULL) {
			Begin_Anim(BANIM_SUPER_ONE, damaged);
		}
	} else if (Anims[BANIM_SUPER_ONE] != NULL) {
		End_Anim(BANIM_SUPER_ONE);
		Begin_Anim(BANIM_SUPER_TWO, damaged);
	}
}


/// <summary>
/// Moves this building's animations to follow the building.
/// This routine is used after the building's render position changes so that its
/// attached animations stay pinned to the offsets the type specifies for them.
/// </summary>
void BuildingClass::Set_Anim_Coords(void)
{
	Coord render = Render_Coord();
	for (int i = 0; i < BANIM_COUNT; i++) {
		AnimClass * anim = Anims[i];
		if (anim != NULL) {
			anim->Set_Coord(render + TacticalMap->Pixel_To_Coord_Absolute(Class->AnimData[i].Location));
		}
	}
}


/// <summary>
/// Creates one of this building's attached animations.
/// This is the low level routine that Begin_Anim uses. The animation is placed at the
/// offset the type specifies, inherits the building's fog and translucency, and
/// replaces whatever was running in the slot -- keeping its stage so that the swap
/// does not show.
/// </summary>
/// <param name="name">The name of the animation type to create.</param>
/// <param name="anim">The animation slot to fill.</param>
/// <param name="damaged">Should the damaged form of the animation be used?</param>
/// <param name="delay">The delay in game frames before the animation begins.</param>
void BuildingClass::Create_Anim(char const * name, BAnimType anim, bool damaged, int delay)
{
	Set_Anim_Damage_State(damaged);

	AnimType animtype = AnimTypeClass::From_Name(name);
	if (animtype != ANIM_NONE) {
		Coord coord (Render_Coord() + TacticalMap->Pixel_To_Coord_Absolute(Class->AnimData[anim].Location));
		AnimClass * animptr = new AnimClass(AnimTypes[animtype], coord, delay, 1, ShapeFlags_Type(SHAPE_CENTER|SHAPE_WIN_REL|SHAPE_ZREAD));

		animptr->ZAdjust = Class->AnimData[anim].ZAdjust;
		animptr->YSortAdjust = Class->AnimData[anim].YSort;
		animptr->IsBuildingAnim = true;

		if (IsFogged) {
			animptr->IsFogged = true;
		}

		Set_Anim_Translucency(TranslucencyLevel);

		if (Anims[anim] != NULL) {
			animptr->Set_Stage(Anims[anim]->Fetch_Stage());
			AnimClass * oldanim = Anims[anim];
			Anims[anim] = NULL;
			// The old animation may be the one whose damage to this building caused the swap, so it is freed after the logic pass.
			// As in BuildingClass::PlayAnim (0x451890), the swap removes it without its StopSound.
			oldanim->Delete_Me_Silently();
		}

		Anims[anim] = AnimClass::Held(animptr, this);
		Forget_Anim_Writes();

		// A new animation starts paused, as BuildingClass::PlayAnim (0x451890) does, and faded like the others while a beam holds the structure.
		animptr->Set_Paused(IsBeingWarpedOut);
		animptr->Set_Under_Temporal(IsBeingWarpedOut);

		// A Powered animation begun while the structure is out of service, or before an engineer has taken a NeedsEngineer one, starts still, as BuildingClass::PlayAnim (0x451890) does.
		if (Class->IsPowered && Class->AnimData[anim].Powered && (!IsPoweredOn || !Is_Powered_On() || (Class->IsNeedsEngineer && !HasEngineer))) {
			animptr->Disable();
		}

		// The animations of a structure with an art Palette are drawn through it too.
		if (animptr->Class->Is_Cell_Drawer_Used() || Palette_Converter() != NULL) {
			animptr->AlternativeDrawer = Anim_Converter();
			animptr->AlternativeBrightness = Apparent_Brightness();
		}

		if (anim == BANIM_TURRET && Class->IsBarrelAnimAVoxel) {
			animptr->Make_Invisible();
		}

		// A structure whose build-up plays backwards for a sale shows none of its animations (BuildingClass::DrawIt, 0x43D290).
		if (BState == BSTATE_CONSTRUCTION && Mission == MISSION_DECONSTRUCTION) {
			animptr->Make_Invisible();
		}
	}
}


/// <summary>
/// Starts a fire, of the types in DamageFireTypes taken in turn from a random first one, at each
/// of the structure's DamageFireOffset points up to the first that is 0,0 or already has one burning
/// (FUN_0043C0D0). Each fire starts on a random frame.
/// </summary>
void BuildingClass::Create_Damage_Fires(void)
{
	int const count = Rule->DamageFireTypes.Count();
	if (count == 0) {
		return;
	}
	int pick = Random_Pick(0, count - 1);
	for (int index = 0; index < 8; index++) {
		Point2D const offset = Class->DamageFireOffset[index];
		if (index >= Class->DamageFireOffsetCount || (offset.X == 0 && offset.Y == 0) || DamageFireAnims[index] != NULL) {
			return;
		}
		Point2D const lepton = TacticalMap->Pixel_To_Lepton(offset);
		Coord coord = Render_Coord();
		coord.X += lepton.X;
		coord.Y += lepton.Y;
		AnimClass * fire = new AnimClass(Rule->DamageFireTypes[pick], coord, 0, 1);
		if (fire != NULL) {
			DamageFireAnims[index] = AnimClass::Held(fire, this);
			int const zadjust = ((offset.Y - (Class->Height() + Class->Width()) * 15) * 3 >> 1) - 10;
			fire->ZAdjust = std::min(zadjust, 0);
			int const end = fire->Class->Stages;
			if (end > 0) {
				fire->Set_Stage(Random_Pick(0, end - 1));
			}
			pick = (pick + 1 < count) ? pick + 1 : 0;
		}
	}
}


void BuildingClass::Remove_Damage_Fires(void)
{
	for (AnimClass * & fire : DamageFireAnims) {
		if (fire != NULL) {
			AnimClass * const doomed = fire;
			fire = NULL;
			doomed->Delete_Me();
		}
	}
}


/// <summary>
/// Drops every reference this building holds to an animation that is being removed. When the
/// animation filled one of the building's slots, the animation that follows it starts, as
/// BuildingClass::PointerExpired (0x44E8F0) and BuildingClass::AnimExpired (0x451B40) do:
///
///   PRODUCTION      hands back the idle animation, whether it ended or was cut short.
///   SPECIAL_ONE     on a grinder, hands back ACTIVE_ONE, whether it ended or was cut short.
///                   On a repair bay, starts SPECIAL_TWO while a unit is on the pad and the building
///                   is on its repair mission, and the idle animation otherwise.
///                   On another building with a delayed shot, starts ACTIVE_ONE if it ended.
///   SPECIAL_THREE   on a repair bay, starts the idle animation if it ended.
///   SUPER_TWO       starts SUPER_THREE if it ended.
///   SUPER_FOUR      starts SUPER_ONE if it ended.
///
/// Ending means that the animation played to its last frame, which AnimClass flags as TimeToDie.
/// An animation that is cut short in any other way leaves the slot empty.
/// </summary>
/// <param name="anim">The animation that is going away.</param>
void BuildingClass::Detach_Anim(AnimClass * anim)
{
	for (AnimClass * & fire : DamageFireAnims) {
		if (fire == anim) {
			fire = NULL;
		}
	}
	if (IsActive) {
		for (int i = 0; i < BANIM_COUNT; i++) {
			if (Anims[i] == anim) {
				Anims[i] = NULL;
				if (ObjectTeardown::Is_Active()) {
					continue;
				}
				bool const damaged = Is_Damaged_Art();

				// PointerExpired plays these two before AnimExpired looks at the animation, so neither asks whether it ended.
				if (!IsInLimbo && i == BANIM_PRODUCTION) {
					Begin_Anim(BANIM_IDLE, damaged);
				}
				if (!IsInLimbo && i == BANIM_SPECIAL_ONE && Class->IsGrinding) {
					Begin_Anim(BANIM_ACTIVE_ONE, damaged);
				}

				// AnimExpired answers only to the animations a building started itself.
				if (!anim->IsBuildingAnim) {
					break;
				}
				switch (i) {
					case BANIM_SPECIAL_ONE:
						if (Class->IsCanUnitRepair) {
							// A bay with a unit on the pad goes on to the repairing animation. With no unit there, as when the
							// unit left or was lost while the doors opened, the idle animation returns (0x451BA4 to 0x451D07).
							if (In_Radio_Contact() && Mission == MISSION_REPAIR) {
								Begin_Anim(BANIM_SPECIAL_TWO, damaged);
							} else if (!IsInLimbo) {
								Begin_Anim(BANIM_IDLE, damaged);
							}
						} else if (Class->IsAnimDelayedFire && anim->TimeToDie && !IsInLimbo) {
							// The charge animation of a delayed shot gives the active animation back, for the garrisoned form while soldiers are inside (0x451C32).
							Begin_Anim(BANIM_ACTIVE_ONE, damaged, 0, true);
						}
						break;

					case BANIM_SPECIAL_THREE:
						if (Class->IsCanUnitRepair && anim->TimeToDie && !IsInLimbo) {
							Begin_Anim(BANIM_IDLE, damaged);
						}
						break;

					case BANIM_SUPER_TWO:
						if (anim->TimeToDie && !IsInLimbo) {
							Begin_Anim(BANIM_SUPER_THREE, damaged);
						}
						break;

					case BANIM_SUPER_FOUR:
						if (anim->TimeToDie && !IsInLimbo) {
							Begin_Anim(BANIM_SUPER_ONE, damaged);
						}
						break;

					default:
						break;
				}
				break;
			}
		}
	}
}


/// <summary>
/// Stops one of this building's attached animations.
/// Pass BANIM_ALL to stop every animation the building is running.
/// </summary>
/// <param name="anim">The animation slot to stop, or BANIM_ALL for all of them.</param>
void BuildingClass::End_Anim(BAnimType anim)
{
	if (anim == BANIM_ALL) {
		for (int i = 0; i < BANIM_COUNT; i++) {
			AnimClass * animation = Anims[i];
			if (animation != NULL) {
				Anims[i] = NULL;
				delete animation;
			}
		}
	} else {
		AnimClass * animation = Anims[anim];
		if (animation != NULL) {
			Anims[anim] = NULL;
			delete animation;
		}
	}
}


/// <summary>
/// Switches this building's animations to their damaged form.
/// Each building animation may have a separate damaged version. This routine is used
/// as the building crosses a damage threshold so that every animation it is running is
/// restarted in the matching form. Occupants do not change that form: each animation
/// restarts with its base or damaged name.
/// </summary>
/// <param name="damaged">Should the damaged versions of the animations be used?</param>
void BuildingClass::Set_Anim_Damage_State(bool damaged)
{
	if (IsDamagedAnims != damaged) {
		IsDamagedAnims = damaged;
		for (int i = 0; i < BANIM_COUNT; i++) {
			if (Anims[i] != NULL) {
				Begin_Anim((BAnimType)i, damaged, 0, false);
			}
		}
	}
}


/// <summary>
/// Sets the drawer that this building's animations render with.
/// Only the animations that ask for the cell drawer are affected, or all of them when the
/// structure has a Palette=; the rest keep their own appearance.
/// </summary>
/// <param name="drawer">The color converter for the animations to draw with.</param>
/// <param name="brightness">The brightness level to draw the animations at.</param>
void BuildingClass::Set_Anim_Drawer(ConvertClass * drawer, int brightness)
{
	bool const known = AnimWrites.IsDrawerKnown && AnimWrites.Drawer == drawer && AnimWrites.Brightness == brightness;
	if (!known || Anim_Writes_Checked()) {
		bool const palette = Palette_Converter() != NULL;
		for (AnimClass * anim : Anims) {
			if (anim != NULL && (anim->Class->Is_Cell_Drawer_Used() || palette)) {
				if (known && (anim->AlternativeDrawer != drawer || anim->AlternativeBrightness != (unsigned)brightness)) {
					Log_Anim_Write_Difference("drawer");
				}
				anim->AlternativeDrawer = drawer;
				anim->AlternativeBrightness = brightness;
			}
		}
		AnimWrites.IsDrawerKnown = true;
		AnimWrites.Drawer = drawer;
		AnimWrites.Brightness = brightness;
	}
	Set_Anim_Translucency(TranslucencyLevel);
}


// Whether OPENYR_ANIM_WRITE_CHECK=1 has every call write the animations, known value or not.
bool BuildingClass::Anim_Writes_Checked(void)
{
	static bool const checked = Environment_Is_Set("OPENYR_ANIM_WRITE_CHECK");
	return(checked);
}


void BuildingClass::Log_Anim_Write_Difference(char const * what) const
{
	DebugString("ANIM WRITE CHECK DIFFERENCE %s of %s frame %d\n", what, Class->Name(), Frame);
}


/// <summary>
/// Brings this building's animations back in line with its appearance.
/// Use this routine after the lighting on the building changes, so that the
/// animations attached to it are drawn with the same brightness and translucency as
/// the building itself.
/// </summary>
void BuildingClass::Update_Anim_Appearance(void)
{
	Brightness = Apparent_Brightness(Get_Cell_Ptr()->Brightness);
	// gamemd BuildingClass::UpdateAnimations (0x4509D0) draws these with GetRemapColour, which is the type's palette when it sets one.
	// Mark (0x43F180), BuildingClass::Flash (0x456E00) and SetOwningHouse (0x448260) reach this routine as well, through
	// MARK_CHANGE, Clicked_As_Target and Change_Owner.
	Set_Anim_Drawer(Anim_Converter(), Brightness);
	Set_Anim_Translucency(TranslucencyLevel);
}


/// <summary>
/// Returns the converter that this structure's cell-drawn animations are drawn with: its Palette= when it
/// names one, otherwise its house's colour scheme, with the colours the structure's state adds to either
/// (AnimClass::Draw_It, 0x423340).
/// </summary>
ConvertClass * BuildingClass::Anim_Converter(void) const
{
	ConvertClass * converter = Palette_Converter();
	if (converter == NULL) {
		converter = ColorSchemes[House_Display_Scheme(House)]->Converter;
	}
	return(Tinted_Converter(converter));
}


/// <summary>
/// Gets the colours this structure's state adds to its drawing: LaserTargetColor while an airstrike
/// marks it and ForceShieldColor while a Force Shield holds it, combined as BuildingClass::DrawIt
/// (0x43D290) combines them. The shape draw adds them to whatever palette draws, a Palette= included.
/// A structure in the terrain palette takes neither, and neither does one whose centre cell is shrouded.
/// </summary>
/// <param name="red">Receives the red to add, in 8-bit palette units.</param>
/// <param name="green">Receives the green to add, in 8-bit palette units.</param>
/// <param name="blue">Receives the blue to add, in 8-bit palette units.</param>
/// <returns>Returns true when any colour is added.</returns>
bool BuildingClass::Effect_Tint(int & red, int & green, int & blue) const
{
	red = 0;
	green = 0;
	blue = 0;
	if (Class->IsTerrainPalette) {
		return(false);
	}
	auto add_entry = [&red, &green, &blue](int index) {
		if (index >= 0 && index < (int)Rule->ColorAdd.size()) {
			RGBClass const & add = Rule->ColorAdd[index];
			red |= add.Get_Red();
			green |= add.Get_Green();
			blue |= add.Get_Blue();
		}
	};
	if (AirstrikeMarkedBy != NULL) {
		add_entry(AirstrikeMarkedBy->TClass->DrawKeys.LaserTargetColor.value_or(Rule->LaserTargetColor));
	}
	if (Is_Iron_Curtained() && IsForceShielded) {
		add_entry(Rule->ForceShieldColor);
	}
	PhobosRules::TintAmount const phobos = Phobos_Tint(this);
	if ((red == 0 && green == 0 && blue == 0 && phobos.Red == 0 && phobos.Green == 0 && phobos.Blue == 0) || Map.Is_Shrouded(Center_Coord())) {
		red = green = blue = 0;
		return(false);
	}
	// The table's red and blue are 5-bit and green 6-bit; the palettes are 8-bit, so they are scaled up to it (ColorAddUse8BitRGB of Phobos gives them in 8 bits).
	bool const is_8_bit = Rule->PhobosGeneral.IsColorAdd8Bit;
	red = std::min(red * (is_8_bit ? 1 : 8) + phobos.Red, 255);
	green = std::min(green * (is_8_bit ? 1 : 4) + phobos.Green, 255);
	blue = std::min(blue * (is_8_bit ? 1 : 8) + phobos.Blue, 255);
	return(true);
}


/// <summary>
/// Returns the converter that draws this structure with the colours Effect_Tint adds. A structure
/// with a Palette= keeps it, tinted.
/// </summary>
/// <param name="converter">The converter to use when no colour is added.</param>
ConvertClass * BuildingClass::Tinted_Converter(ConvertClass * converter) const
{
	int red;
	int green;
	int blue;
	if (!Effect_Tint(red, green, blue)) {
		return(converter);
	}
	if (ConvertClass * custom = Palette_Converter(red, green, blue)) {
		return(custom);
	}
	ConvertClass * tinted = ColorSchemes[House_Display_Scheme(House)]->Designated_Converter(red, green, blue);
	return(tinted != NULL ? tinted : converter);
}


/// <summary>
/// Pauses this building's animations, and fades them, for as long as a temporal beam holds
/// the building. They run again once the beam lets go.
/// gamemd sets the same two flags in BuildingClass::DisableTemporal and clears them in
/// EnableTemporal (0x4521C0 and 0x452210). This routine follows IsBeingWarpedOut each frame
/// instead, so every way a beam can end, and a loaded save, leaves the animations in step
/// with the building.
/// </summary>
void BuildingClass::Update_Temporal_Anims(void)
{
	bool const warped = IsBeingWarpedOut;
	bool const known = AnimWrites.IsWarpKnown && AnimWrites.IsWarped == warped;
	if (known && !Anim_Writes_Checked()) {
		return;
	}
	for (AnimClass * anim : Anims) {
		if (anim != NULL) {
			if (known && (anim->Is_Paused() != warped || anim->Is_Under_Temporal() != warped)) {
				Log_Anim_Write_Difference("warp");
			}
			anim->Set_Paused(warped);
			anim->Set_Under_Temporal(warped);
		}
	}
	AnimWrites.IsWarpKnown = true;
	AnimWrites.IsWarped = warped;
}


/// <summary>
/// Turns the powered animations off while a temporal weapon holds this structure, as gamemd does because DisableTemporal (0x4521C0)
/// takes its power away, unless Temporal.KillPoweredAnim=no of Phobos keeps them.
/// </summary>
void BuildingClass::Update_Temporal_Power(void)
{
	bool const is_cut = IsBeingWarpedOut && Rule->PhobosGeneral.IsPoweredAnimKilled;
	if (is_cut == IsTemporalPowerCut) {
		return;
	}
	IsTemporalPowerCut = is_cut;
	if (WasOnline && Class->IsPowered && Class->Drain > 0) {
		if (is_cut) {
			Power_Anims_Off();
		} else {
			Power_Anims_On();
		}
	}
}


/// <summary>
/// Sets the translucency of this building's animations.
/// This routine keeps the attached animations as transparent as the building they
/// belong to. A building that has faded from sight pushes its animations one step
/// further so that they disappear along with it.
/// </summary>
/// <param name="translucency">The translucency level to apply.</param>
void BuildingClass::Set_Anim_Translucency(int translucency)
{
	int trans = translucency;
	if (trans == 15 && Visual_Character() == VISUAL_HIDDEN) {
		trans = 16;
	}

	bool const known = AnimWrites.IsTranslucencyKnown && AnimWrites.Translucency == trans;
	if (known && !Anim_Writes_Checked()) {
		return;
	}
	for (AnimClass * anim : Anims) {
		if (anim != NULL) {
			if (known && anim->TranslucencyLevel != trans) {
				Log_Anim_Write_Difference("translucency");
			}
			anim->TranslucencyLevel = trans;
		}
	}
	AnimWrites.IsTranslucencyKnown = true;
	AnimWrites.Translucency = trans;
}


/// <summary>
/// Answers an unidentified virtual query about the building.
/// This routine has never been given a purpose -- it simply answers zero.
/// </summary>
unsigned int BuildingClass::entry_380(void)
{
	/// Nothing in the game calls this routine.
	return(0);
}


/// <summary>
/// Turns this building on.
/// This routine brings the building back into service, powers it up, and tells the
/// house to recalculate its power and radar coverage. Production that depends on this
/// building is re-examined and the player is told the good news. A building that is
/// still stunned refuses to come back on.
/// </summary>
void BuildingClass::Turn_On(void)
{
	if (!IsOn && StunDuration == 0) {
		IsOn = true;
		IsToDisplay = true;
		House->RecalcPower = true;
		House->RecalcRadar = true;
		House->IsRecalcNeeded = true;
		Power_On();

		House->Update_Factories(Class->ToBuild, Class->IsNaval);

		if (House->Is_Player_Control()) {
			Speak(VOX_BUILDING_ONLINE);
		}
	}
}


/// <summary>
/// Turns this building off.
/// This routine takes a powered building out of service and tells the house to
/// recalculate its power and radar coverage. Production that depends on this building
/// is re-examined and the player is told the bad news.
/// </summary>
void BuildingClass::Turn_Off(void)
{
	if (IsOn && (Class->Drain > 0 || Class->IsPowered)) {
		IsOn = 0;
		IsToDisplay = 1;
		House->RecalcPower = 1;
		House->RecalcRadar = 1;
		House->IsRecalcNeeded = 1;
		Power_Off();

		if (House->Is_Player_Control()) {
			Speak(VOX_BUILDING_OFFLINE);
		}

		House->Update_Factories(Class->ToBuild, Class->IsNaval);

		if (Class == Rule->GDIFirestormGenerator) {
			House->Lost_Firestorm_Generator();
		}
	}
}


/// <summary>
/// Puts this building back onto the power grid.
/// This routine restores the building's contribution to the house power tally and
/// wakes up everything that only runs while the building is powered -- its light
/// source, its laser fence, and its powered animations.
/// </summary>
void BuildingClass::Power_On(void)
{
	IsPoweredOn = true;
	Adjust_House_Power(House);

	if (LightSource) {
		LightSource->Enable();
	}

	if (Class->IsLaserFencePost) {
		Toggle_Laser_Fence_Post(false);
	}

	Freeze_Powered_Anims(false);
}


/// <summary>
/// Takes this building off of the power grid.
/// This routine withdraws the building's contribution to the house power tally and
/// shuts down everything that depends upon power -- its light source, its cloaking
/// field, its laser fence, and its powered animations.
/// </summary>
void BuildingClass::Power_Off(void)
{
	IsPoweredOn = false;
	Adjust_House_Power(House);

	if (LightSource) {
		LightSource->Disable();
	}

	Disable_Cloak_Generator();

	if (Class->IsLaserFencePost) {
		Toggle_Laser_Fence_Post(false);
	}

	Freeze_Powered_Anims(true);
}


/// <summary>
/// Tells whether the soldier may move into this structure now, as BuildingClass::CanBeOccupiedBy
/// (0x457CE0) does. An Occupier needs room in a structure above red health that belongs to its
/// house or to a passive house. A soldier that is not an Occupier but is an Assaulter may enter a
/// structure with occupants that are not allied with it, to kill them. Neither may enter a
/// structure that is being built, sold or warped out, or one whose centre lies outside the
/// playable map area.
/// </summary>
bool BuildingClass::Can_Be_Occupied_By(InfantryClass const * infantry) const
{
	if (infantry == NULL || !Class->IsCanBeOccupied) {
		return(false);
	}
	if (CurrentMission == MISSION_CONSTRUCTION || CurrentMission == MISSION_DECONSTRUCTION || IsBeingWarpedOut) {
		return(false);
	}
	if (!Map.In_Local_Radar(Center_Coord())) {
		return(false);
	}
	if (!infantry->Class->IsOccupier) {
		return(infantry->Class->IsAssaulter && Occupants.Count() > 0 && !House->Is_Ally(infantry->House));
	}
	if (House != infantry->House && !House->Class->IsMultiplayPassive) {
		return(false);
	}
	if (infantry->Is_Mind_Controlled()) {
		return(false);
	}
	// Red health only closes a structure that also puts its occupants out then (Garrison_AI) in Ares rules.
	bool const holds_when_red = Are_Ares_Rules() && Class->Level != -1;
	return(Occupants.Count() < Class->MaxNumberOccupants && (holds_when_red || HealthRatio > Rule->ConditionRed));
}


bool BuildingClass::Can_Occupy_Fire(void) const
{
	return(Class->IsCanBeOccupied && Class->IsCanOccupyFire && Occupants.Count() > 0);
}


/// <summary>
/// How far a garrison fires, in cells: OccupyWeaponRange beyond half the narrower side of the foundation
/// (BuildingClass::GetOccupyRangeBonus, 0x458E00).
/// </summary>
int BuildingClass::Occupy_Range(void) const
{
	return(std::min<int>(Class->Width(), Class->Height()) / 2 + Rule->OccupyWeaponRange);
}


/// <summary>
/// Takes the soldier inside. The soldier leaves the map until the garrison is ejected.
/// </summary>
void BuildingClass::Occupy(InfantryClass * infantry)
{
	infantry->Limbo();
	Occupants.Add(infantry);
	Referrer_Added(this, infantry);
	Update_Threat_In_Cell();
	Mark(MARK_CHANGE);
	IsToDisplay = true;

	// A human player's soldier has done what an order to enter a garrison asked, so its search for one ends (0x5229F4).
	if (infantry->House->Is_Human_Player()) {
		infantry->IsToEnterBattleBunker = false;
		infantry->IsToGarrisonStructure = false;
	}

	// The player's first soldier inside is announced (0x5229C1).
	if (Occupants.Count() == 1 && infantry->House->Is_Player_Control()) {
		Speak_Eva("EVA_StructureGarrisoned");
		Sound_Effect(Rule->BuildingGarrisonedSound, infantry->Center_Coord());
	}
}


/// <summary>
/// Tells whether this structure lets the object walk or drive in now: a grinder takes any of
/// its owner's infantry and vehicles, and an absorber the kind it absorbs while it has room.
/// </summary>
bool BuildingClass::Takes_Walk_Ins(FootClass const * object) const
{
	if (object == NULL || !House->Is_Ally(object)) {
		return(false);
	}
	if (Class->IsGrinding) {
		return(object->RTTI == RTTI_INFANTRY || object->RTTI == RTTI_UNIT);
	}
	if (Class->IsBunker) {
		return(Can_Bunker(object));
	}
	return(Can_Absorb(object));
}


/// <summary>
/// Tells whether a vehicle that may enter this structure is still stopped by the cell
/// (UnitClass::CanReach, 0x73F0A0, via 0x458A00). A cell whose structure is another one does not stop it. With
/// NumberImpassableRows set, only the first columns of the foundation stop it, and a bunker holding a vehicle
/// stops it everywhere.
/// </summary>
bool BuildingClass::Blocks_Cell(CellClass const * cell) const
{
	if (cell->Cell_Building() != this) {
		return(false);
	}
	if (Class->NumberImpassableRows == -1) {
		return(true);
	}
	if (Class->IsBunker && BunkerLinkedItem != NULL) {
		return(true);
	}
	return(cell->CellID.X < PositionCell.X + Class->NumberImpassableRows);
}


/// <summary>
/// Tells whether this Bunker=yes structure can take the vehicle in now (TechnoClass::CanBunker,
/// 0x70FB50): the vehicle must be its owner's, Bunkerable, armed and turreted, not a hover vehicle
/// and not held by a parasite, and the bunker must be finished and empty. A vehicle under mind
/// control may not enter, as in Yuri's Revenge.
/// </summary>
bool BuildingClass::Can_Bunker(FootClass const * object) const
{
	if (!Class->IsBunker || object == NULL || object->RTTI != RTTI_UNIT || !House->Is_Ally(object) || object->MindControlledBy != NULL) {
		return(false);
	}
	if (CurrentMission == MISSION_CONSTRUCTION || CurrentMission == MISSION_DECONSTRUCTION || BunkerLinkedItem != NULL) {
		return(false);
	}
	return(Is_Bunkerable(object) && !object->In_Air() && object->Cargo.How_Many() == 0);
}


/// <summary>
/// Tells whether the vehicle itself may be bunkered: Bunkerable, armed, turreted, not a hover vehicle and not held by a
/// parasite (TechnoClass::CanBunker, 0x70FB50).
/// </summary>
bool BuildingClass::Is_Bunkerable(FootClass const * object)
{
	// BunkerableAnyway (Phobos) lets a Bunkerable vehicle in without a turret or weapon, and a hovering one.
	if (object != NULL && object->RTTI == RTTI_UNIT && object->TClass->IsBunkerable && object->TClass->IsBunkerableAnyway) {
		return(object->ParasiteEatingMe == NULL);
	}
	return(object != NULL && object->RTTI == RTTI_UNIT && object->TClass->IsBunkerable && object->TClass->IsTurretEquipped && object->TClass->Speed != SPEED_HOVER &&
		object->Get_Class_Weapon_Data(0)->Weapon != NULL && object->ParasiteEatingMe == NULL);
}


/// <summary>
/// Takes a vehicle that has stopped on this Bunker=yes structure through its entry, one step each time
/// the Repair mission runs, as BuildingClass::UpdateBunker (0x458E50) does. The vehicle is the structure's
/// radio contact until the last step links it in. The structure scatters whatever else stands on its cells,
/// turns the vehicle toward its middle, drives it onto the middle along a diagonal track, turns its hull
/// south, starts the walls-up animations once the turn is done, and then holds the vehicle. With no vehicle
/// in contact, the structure goes back to guarding and ends any walls-up animations it started.
/// A vehicle whose locomotor has no tracks is put on the middle at once instead of driving there.
/// </summary>
void BuildingClass::Update_Bunker(void)
{
	TechnoClass * contact = BunkerLinkedItem != NULL ? BunkerLinkedItem : Contact_With_Whom();
	if (contact == NULL || contact->RTTI != RTTI_UNIT) {
		if (BunkerState == BUNKER_RAISE_WALLS) {
			End_Anim(BANIM_SPECIAL_ONE);
			End_Anim(BANIM_SPECIAL_TWO);
		}
		BunkerState = BUNKER_IDLE;
		Assign_Mission(MISSION_GUARD);
		return;
	}
	UnitClass * unit = static_cast<UnitClass *>(contact);
	BunkerStateType const before = BunkerState;

	switch (BunkerState) {
		case BUNKER_IDLE:
			if (unit->Get_Cell_Ptr()->Cell_Building() == this && !unit->Locomotion->Is_Moving()) {
				for (Cell const * offset = Class->Occupy_List(); *offset != REFRESH_EOL; offset++) {
					TechnoClass * other = Map[PositionCell + *offset].Cell_Techno(Point2D(0x80, 0x80), false, this);
					if (other != NULL && other != unit) {
						other->Scatter(Get_Coord(), true, false);
					}
				}
				BunkerState = BUNKER_CHECK_OCCUPANTS;
			}
			break;

		case BUNKER_CHECK_OCCUPANTS: {
			bool occupied = false;
			for (Cell const * offset = Class->Occupy_List(); *offset != REFRESH_EOL; offset++) {
				TechnoClass * other = Map[PositionCell + *offset].Cell_Techno(Point2D(0x80, 0x80), false, this);
				if (other != NULL && other != unit) {
					occupied = true;
				}
			}
			if (!occupied) {
				unit->PrimaryFacing.Set_Desired(::Direction(Center_Coord(), unit->PositionCoord).Right_180());
				BunkerState = BUNKER_ROTATE_TO_TRACK;
			}
			break;
		}

		case BUNKER_ROTATE_TO_TRACK:
			if (!unit->PrimaryFacing.Is_Rotating()) {
				// A hull that is not on a diagonal takes the southwest track.
				int track = DriveLocomotionClass::ENTER_BUNKER_SW;
				switch (unit->PrimaryFacing.Current().Round_To_256()) {
					case DIR_NE:
						track = DriveLocomotionClass::ENTER_BUNKER_NE;
						break;
					case DIR_SE:
						track = DriveLocomotionClass::ENTER_BUNKER_SE;
						break;
					case DIR_NW:
						track = DriveLocomotionClass::ENTER_BUNKER_NW;
						break;
				}
				Coord middle = Center_Coord();
				middle.Z = unit->PositionCoord.Z;
				unit->Locomotion->Force_Track(track, middle);
				if (unit->Locomotion->Get_Track_Number() == -1) {
					unit->Set_Coord(middle);
				} else {
					// The track ends the drive; the unit has no other destination.
					unit->Locomotion->Move_To(COORD_NONE);
				}
				unit->Set_Speed(1.0);
				BunkerState = BUNKER_MOVE_ON_TRACK;
			}
			break;

		case BUNKER_MOVE_ON_TRACK:
			if (unit->Get_Cell_Ptr()->Cell_Building() == this && !unit->Locomotion->Is_Moving()) {
				unit->PrimaryFacing.Set_Desired(DIR_S);
				BunkerState = BUNKER_ROTATE_IN_BUNKER;
			}
			break;

		case BUNKER_ROTATE_IN_BUNKER:
			if (!unit->PrimaryFacing.Is_Rotating()) {
				bool const damaged = Is_Damaged_Art();
				Begin_Anim(BANIM_SPECIAL_ONE, damaged);
				Begin_Anim(BANIM_SPECIAL_TWO, damaged);
				BunkerState = BUNKER_RAISE_WALLS;
			}
			break;

		case BUNKER_RAISE_WALLS:
			Set_Ref(this, BunkerLinkedItem, unit);
			Set_Ref(unit, unit->BunkerLinkedItem, this);
			unit->Group = -1;
			unit->Unselect();
			BunkerState = BUNKER_BUNKERED;
			unit->Assign_Mission(MISSION_GUARD);
			unit->Commence();
			// gamemd plays the walls sounds at the structure's position, not its centre (0x45936F, 0x4594C8, 0x45960D).
			Sound_Effect(Class->PhobosKeys.BunkerWallsUpSound != VOC_NONE ? Class->PhobosKeys.BunkerWallsUpSound : Rule->BunkerWallsUpSound, PositionCoord);
			Mark(MARK_CHANGE);
			break;

		case BUNKER_BUNKERED:
			break;
	}

	if (BunkerState != before) {
		DebugString("Bunker: %s step %d at frame %d, %s hull %d desired %d\n", Class->Name(), (int)BunkerState, (int)Frame, unit->TClass->Name(),
			unit->PrimaryFacing.Current().As_Int(), unit->PrimaryFacing.Desired().As_Int());
	}
}


/// <summary>
/// Drives the vehicle in this bunker, if any, onto the bunker's southwest cell and lets it go, for a bunker that is sold
/// or destroyed (BuildingClass::UnloadBunker, 0x4593A0). The walls make no move. A vehicle without tracks stays where it is.
/// </summary>
void BuildingClass::Unload_Bunker(void)
{
	if (BunkerLinkedItem == NULL || BunkerLinkedItem->RTTI != RTTI_UNIT) {
		return;
	}
	UnitClass * unit = static_cast<UnitClass *>(BunkerLinkedItem);
	Set_Ref(unit, unit->BunkerLinkedItem, NULL);
	Set_Ref(this, BunkerLinkedItem, NULL);
	unit->Locomotion->Power_On();
	Coord exit = Center_Coord() + Coord(-CELL_LEPTON_W / 2, CELL_LEPTON_H / 2, 0);
	exit.Z = unit->PositionCoord.Z;
	unit->Locomotion->Force_Track(DriveLocomotionClass::EXIT_BUNKER, exit);
	unit->Set_Speed(1.0);
	if (Contains_Link(unit)) {
		Transmit_Message(RADIO_OVER_OUT, unit);
	}
}


/// <summary>
/// Lowers the walls and sends the vehicle inside to a free cell southwest of the bunker, as the deploy order does
/// (BuildingClass::EmptyBunker, 0x4595C0).
/// </summary>
void BuildingClass::Empty_Bunker(void)
{
	TechnoClass * leaving = BunkerLinkedItem;
	Unload_Bunker();
	Bunker_Walls_Down_Anims();
	Sound_Effect(Class->PhobosKeys.BunkerWallsDownSound != VOC_NONE ? Class->PhobosKeys.BunkerWallsDownSound : Rule->BunkerWallsDownSound, PositionCoord);
	Assign_Mission(MISSION_GUARD);
	if (leaving != NULL && leaving->RTTI == RTTI_UNIT) {
		Cell const outside = Map.Nearby_Location(PositionCell + Cell(-1, 1), leaving->TClass->Speed);
		leaving->Assign_Destination(&Map[outside]);
		leaving->Assign_Mission(MISSION_MOVE);
	}
	Mark(MARK_CHANGE);
}


/// <summary>
/// Lets go of the vehicle in the bunker, if any, and lowers the walls, for a vehicle that is lost or that a chronoshift
/// took off the bunker's cells (BuildingClass::ClearBunker, 0x459470).
/// </summary>
void BuildingClass::Bunker_Down(void)
{
	if (BunkerLinkedItem == NULL) {
		return;
	}
	TechnoClass * leaving = BunkerLinkedItem;
	Set_Ref(leaving, leaving->BunkerLinkedItem, NULL);
	Set_Ref(this, BunkerLinkedItem, NULL);
	if (Contains_Link(leaving)) {
		Transmit_Message(RADIO_OVER_OUT, leaving);
	}
	Assign_Mission(MISSION_GUARD);
	Bunker_Walls_Down_Anims();
	Sound_Effect(Class->PhobosKeys.BunkerWallsDownSound != VOC_NONE ? Class->PhobosKeys.BunkerWallsDownSound : Rule->BunkerWallsDownSound, PositionCoord);
	Mark(MARK_CHANGE);
}


/// <summary>
/// Ends the walls-up animations of a tank bunker and starts the walls-down pair (SPECIAL_THREE and
/// SPECIAL_FOUR), as BuildingClass::EmptyBunker (0x4595C0) and ClearBunker (0x459470) do, and readies
/// the bunker for the next vehicle. Nothing starts once the bunker is off the map.
/// </summary>
void BuildingClass::Bunker_Walls_Down_Anims(void)
{
	BunkerState = BUNKER_IDLE;
	End_Anim(BANIM_SPECIAL_ONE);
	End_Anim(BANIM_SPECIAL_TWO);
	if (!IsInLimbo) {
		bool const damaged = Is_Damaged_Art();
		Begin_Anim(BANIM_SPECIAL_THREE, damaged);
		Begin_Anim(BANIM_SPECIAL_FOUR, damaged);
	}
}


/// <summary>
/// Tells whether this InfantryAbsorb=yes or UnitAbsorb=yes structure can take the object in now,
/// as BuildingClass::DiscoveredBy (0x43C2D0) checks: the object must be its owner's, of the kind
/// it absorbs, and there must be room under its Passengers.
/// </summary>
bool BuildingClass::Can_Absorb(FootClass const * object) const
{
	if (object == NULL || !House->Is_Ally(object)) {
		return(false);
	}
	if (CurrentMission == MISSION_CONSTRUCTION || CurrentMission == MISSION_DECONSTRUCTION) {
		return(false);
	}
	bool kind = (object->RTTI == RTTI_INFANTRY && Class->Absorbs_Infantry()) || (object->RTTI == RTTI_UNIT && Class->Absorbs_Units());
	if (!kind) {
		return(false);
	}
	return(Has_Absorb_Room(object));
}


/// <summary>
/// Tells whether this absorber has room for the object: the hold must have a free place under Passengers.
/// </summary>
bool BuildingClass::Has_Absorb_Room(FootClass const * object) const
{
	if (object == NULL) {
		return(false);
	}
	// A tunnel entrance takes objects up to its network's MaxSize while the owner's hold has room under its Passengers (Ares).
	if (Class->Is_Tunnel_Entrance()) {
		return(TunnelNetworks::Admits(Rule->TunnelTypes[Class->TunnelIndex], Held_Cargo().How_Many(), object->TClass->Size));
	}
	return(Cargo.How_Many() < Class->Max_Passengers());
}


/// <summary>
/// Whether this PipScale=Tiberium structure shows its stored ore as pips: under Ares rules, when it has Storage and is
/// no refinery, or is one with Refinery.UseStorage=yes, since stock refineries also carry PipScale=Tiberium and Storage.
/// </summary>
bool BuildingClass::Shows_Storage_Pips(void) const
{
	if (!Are_Ares_Rules() || Class->Capacity <= 0) {
		return(false);
	}
	return(!(Class->IsRefinery || Class->IsDockUnload) || Class->IsRefineryUseStorage);
}


CargoClass & BuildingClass::Held_Cargo(void)
{
	return(Class->Is_Tunnel_Entrance() ? House->Tunnel_Cargo(Class->TunnelIndex) : Cargo);
}


CargoClass const & BuildingClass::Held_Cargo(void) const
{
	return(Class->Is_Tunnel_Entrance() ? ((HouseClass const *)House)->Tunnel_Cargo(Class->TunnelIndex) : Cargo);
}


/// <summary>
/// Settles the tunnel network hold of a structure's owner when the structure dies or is sold. While another
/// entrance of the network still stands for the owner nothing happens; otherwise a destroyed entrance kills
/// everyone inside, crediting the destroyer, and a sold one lets them out beside it (Ares).
/// </summary>
void BuildingClass::Release_Tunnel_On_Loss(TechnoClass * source, bool sold)
{
	if (!Class->Is_Tunnel_Entrance() || TunnelNetworks::Has_Other_Entrance(*this)) {
		return;
	}
	if (sold) {
		while (Release_Passenger()) {
		}
		return;
	}
	Kill_All_In(Held_Cargo(), source);
}


/// <summary>
/// Takes the object inside. It stays off the map until the structure releases it. One under mind control goes back to its
/// own house first (InfantryClass and UnitClass arrival, 0x519630 and 0x739EC0).
/// </summary>
void BuildingClass::Absorb(FootClass * object)
{
	// gamemd's InfantryClass arrival (0x51A30A) plays this for infantry only, at the infantry's own position.
	if (Class->Is_Tunnel_Entrance()) {
		Play_Transport_Sound(true);
	} else if (object->RTTI == RTTI_INFANTRY) {
		Sound_Effect(Rule->EnterBioReactorSound, object->Center_Coord());
	}
	if (object->MindControlledBy != NULL && object->MindControlledBy->CaptureManager) {
		object->MindControlledBy->CaptureManager->Free_Unit(object);
		if (!object->IsActive) {
			return;
		}
	}
	object->Limbo();
	Held_Cargo().Attach(object);
	object->House->Tracking_Absorb(object);
	House->RecalcPower = true;
	Mark(MARK_CHANGE);
}


// Unlimbos who on a free spot beside the structure, with ScenarioInit raised. The caller deletes who
// when this returns false, and must do so after this call.
bool BuildingClass::Place_Beside_Structure(FootClass * who, SpeedType speed, bool keep_unplaced)
{
	Cell cell = Map.Nearby_Location(Get_Cell() + Cell(0, Class->Height()), speed);
	Coord coord = (cell != CELL_NONE) ? Map[cell].Closest_Free_Spot(Map[cell].Center_Coord()) : COORD_NONE;
	bool placed;
	{
		ScenarioInitScope const scope;
		placed = coord != COORD_NONE && who->Unlimbo(coord, DIR_S);
		if (!placed && keep_unplaced) {
			placed = who->Unlimbo(Center_Coord(), DIR_S);
		}
	}
	return(placed);
}


/// <summary>
/// Sets the first passenger of an UnitAbsorb or InfantryAbsorb structure down on the map and sends it walking, as
/// BuildingClass::Mission_Unload (0x44D880) does. The search for a cell starts in the direction opposite the structure's facing and
/// turns through the eight neighbours of its top left cell. A neighbour qualifies when the passenger can enter it and, on the first
/// round, also the cell beyond it; the second round takes any neighbour the passenger can enter, and begins at the second direction. The
/// passenger faces away from the structure and walks to the cell beyond the neighbour (the neighbour itself on the second round).
/// A passenger that cannot be set down stays inside.
/// </summary>
/// <returns>bool; Is anyone still inside?</returns>
bool BuildingClass::Release_Absorbed(void)
{
	FootClass * passenger = Held_Cargo().Detach_Object();
	if (passenger == NULL) {
		return(false);
	}

	int const start = (int)((((unsigned)(unsigned short)(PrimaryFacing.Current().Raw + 0x7fff) >> 12) + 1) >> 1);
	int const level = Get_Cell_Height();
	bool first_round = true;
	bool placed = false;
	for (int step = 0; step < FACING_COUNT; ) {
		FacingType const direction = (FacingType)((start + step) & 7);
		Cell const near_cell = Get_Cell() + AdjacentCell[direction];
		Cell const far_cell = near_cell + AdjacentCell[direction];
		bool const near_ok = Map.Is_Valid(near_cell) && passenger->Can_Enter_Cell(&Map[near_cell], direction, level, NULL, true) == MOVE_OK;
		bool const far_ok = Map.Is_Valid(far_cell) && passenger->Can_Enter_Cell(&Map[far_cell], direction, level, NULL, true) == MOVE_OK;

		if (near_ok && (far_ok || !first_round)) {
			if (!Map[near_cell].IsUnderBridge) {
				Coord coord = Map[near_cell].Center_Coord();
				{
					ScenarioInitScope const scope;
					if (passenger->RTTI == RTTI_INFANTRY) {
						coord = Map.Closest_Free_Spot(coord, false);
					} else {
						Cell const spot = Map.Nearby_Location(near_cell, passenger->TClass->Speed, -1, MZONE_NORMAL, false, Point2D(1, 1), false, false, false, true);
						coord = Map[spot].Center_Coord();
					}
					placed = passenger->Unlimbo(coord, (Dir256)(direction * 32));
				}
				if (placed) {
					if (Class->IsInfantryAbsorb) {
						Sound_Effect(Rule->LeaveBioReactorSound, Center_Coord());
						if (passenger->House->Is_Human_Player()) {
							passenger->IsToEnterBioReactor = false;
						}
					}
					passenger->House->Tracking_Release(passenger);
					passenger->Assign_Mission(MISSION_MOVE);
					passenger->Assign_Destination(&Map[first_round ? far_cell : near_cell]);
				}
				break;
			}
			step++;
			continue;
		}
		// The first round ends after the last direction, and the second starts again at the second one.
		if (first_round && step + 1 == FACING_COUNT) {
			first_round = false;
			step = 1;
			continue;
		}
		step++;
	}

	if (!placed) {
		Held_Cargo().Attach(passenger);
	}
	House->RecalcPower = true;
	Mark(MARK_CHANGE);
	return(Held_Cargo().How_Many() > 0);
}


/// <summary>
/// Sets every passenger of an InfantryAbsorb or UnitAbsorb structure down on its foundation cells as the sale
/// begins, as BuildingClass::Mission_Selling (0x449C30) does: the nth passenger goes to the nth foundation cell
/// (a soldier on the nearest free spot of that cell), facing the way the structure faces. A passenger that cannot
/// be set down is recorded as destroyed and deleted. gamemd reads one foundation entry per passenger and goes on
/// past the list's end when a structure holds more passengers than it has cells; we start the list again
/// (Sale_Passenger_Cell_Index in saleplace.h says what gamemd reads there).
/// </summary>
/// <param name="foundation">The foundation cells, as offsets from the structure's cell.</param>
/// <param name="cells">How many foundation cells there are.</param>
void BuildingClass::Release_Passengers_On_Sale(Cell const * foundation, int cells)
{
	Dir256 const facing = (Dir256)((((unsigned)PrimaryFacing.Current().Raw >> 7) + 1) >> 1 & 255);
	for (int index = 0; Held_Cargo().Is_Something_Attached(); index++) {
		Held_Cargo().Attached_Object()->Remove_From_Team();
		FootClass * passenger = Held_Cargo().Detach_Object();
		int const slot = Sale_Passenger_Cell_Index(index, cells);
		bool placed = false;
		Cell const cell = PositionCell + foundation[std::max(slot, 0)];
		if (slot >= 0 && Map.Is_Valid(cell)) {
			Coord coord = Map[cell].Center_Coord();
			if (passenger->RTTI != RTTI_UNIT) {
				coord = Map[cell].Closest_Free_Spot(coord + Coord(0, 36, 0), false);
			}
			ScenarioInitScope const scope;
			passenger->IsOnBridge = IsOnBridge;
			placed = coord != COORD_NONE && passenger->Unlimbo(coord, facing);
		}
		if (placed) {
			passenger->IsToEnterBioReactor = false;
			passenger->House->Tracking_Release(passenger);
			if (!passenger->House->Is_Human_Player()) {
				passenger->Assign_Mission(MISSION_HUNT);
			}
		} else {
			Kill_Passenger(passenger, NULL);
		}
	}
	House->RecalcPower = true;
}


/// <summary>
/// Lets everyone in an InfantryAbsorb or UnitAbsorb structure out as it is destroyed, as gamemd's survivor routine
/// (0x442D90) does: each passenger is set down at the structure's own cell, facing the way the structure faces, and
/// scatters from there. The passengers of a computer player's structure go hunting. Nobody leaves a structure that is
/// destroyed without survivors, and a passenger with no room stays inside; the caller kills those.
/// </summary>
void BuildingClass::Release_Passengers_On_Loss(void)
{
	if (IsSurvivorless || !Class->Is_Absorber() || Class->Is_Tunnel_Entrance() || !Held_Cargo().Is_Something_Attached()) {
		return;
	}
	Dir256 const facing = (Dir256)((((unsigned)PrimaryFacing.Current().Raw >> 7) + 1) >> 1 & 255);
	Coord coord = PositionCoord;
	coord.Z = Map[PositionCell].Center_Coord().Z;
	for (int left = Held_Cargo().How_Many(); left > 0; left--) {
		Held_Cargo().Attached_Object()->Remove_From_Team();
		FootClass * passenger = Held_Cargo().Detach_Object();
		ScenarioInitScope const scope;
		passenger->IsOnBridge = IsOnBridge;
		if (!passenger->Unlimbo(coord, facing)) {
			Held_Cargo().Attach(passenger);
			break;
		}
		passenger->IsToEnterBioReactor = false;
		passenger->House->Tracking_Release(passenger);
		passenger->Scatter(COORD_NONE, true);
		if (!House->Is_Human_Player()) {
			passenger->Assign_Mission(MISSION_HUNT);
		}
	}
	House->RecalcPower = true;
}


/// <summary>
/// Under Ares rules, sets the soldiers inside a Hospital or Armory down beside it when it is sold, packed up or destroyed.
/// The original game leaves them off the map for good. A soldier with no room to stand stays inside.
/// </summary>
void BuildingClass::Release_Patients(void)
{
	if (!Are_Ares_Rules() || (!Class->IsHospital && !Class->IsArmory)) {
		return;
	}
	for (int left = Cargo.How_Many(); left > 0; left--) {
		FootClass * patient = Cargo.Detach_Object();
		if (!Place_Beside_Structure(patient, patient->TClass->Speed, false)) {
			Cargo.Attach(patient);
			break;
		}
		patient->Assign_Mission(patient->House->Is_Human_Player() ? MISSION_GUARD : MISSION_HUNT);
	}
}


/// <summary>
/// Puts the first passenger back on the map next to the structure, as BuildingClass::Mission_Unload
/// (0x44D880) does. A passenger with no room to stand is removed from the game.
/// </summary>
/// <returns>bool; Is anyone still inside?</returns>
bool BuildingClass::Release_Passenger(void)
{
	if (!Class->Is_Tunnel_Entrance() && (Class->IsInfantryAbsorb || Class->IsUnitAbsorb)) {
		return(Release_Absorbed());
	}
	FootClass * passenger = Held_Cargo().Detach_Object();
	if (passenger != NULL) {
		bool placed = Place_Beside_Structure(passenger, passenger->TClass->Speed, false);
		if (placed) {
			passenger->House->Tracking_Release(passenger);
			passenger->Enter_Idle_Mode();
			// gamemd's BuildingClass::Mission_Unload (0x44DBAF) checks the structure's InfantryAbsorb flag, not the passenger's kind.
			if (Class->Is_Tunnel_Entrance()) {
				Play_Transport_Sound(false);
			} else if (Class->IsInfantryAbsorb) {
				Sound_Effect(Rule->LeaveBioReactorSound, Center_Coord());
				// A computer's soldier keeps its order to enter a Bio Reactor, so it heads for the nearest one again.
				if (passenger->House->Is_Human_Player()) {
					passenger->IsToEnterBioReactor = false;
				}
			}
		} else {
			delete passenger;
		}
		House->RecalcPower = true;
		Mark(MARK_CHANGE);
	}
	return(Held_Cargo().How_Many() > 0);
}


/// <summary>
/// Grinds up an infantryman or vehicle that has come in, as the arrival code of
/// InfantryClass (0x519630) and UnitClass (0x739EC0) does: the owner is paid the refund of the
/// object and of every passenger it carries, and the object is removed.
/// </summary>
void BuildingClass::Grind(FootClass * object)
{
	// The ground object's death voice (heard only by its owner) and death sound play first, as gamemd's UnitClass and InfantryClass grinder entry does.
	bool const die_sound = Class->PhobosKeys.IsGrindingPlayDieSound;
	if (die_sound && object->TClass->VoiceDie.Count() > 0 && object->House->Is_Player_Control()) {
		Unit_Voice_Effect((VocType)object->TClass->VoiceDie.Pick(NonCriticalRandomNumber()), object->Get_Coord());
	}
	if (die_sound && object->TClass->DieSound.Count() > 0) {
		Sound_Effect((VocType)object->TClass->DieSound.Pick(NonCriticalRandomNumber()), object->Get_Coord());
	}

	/*
	**	Every passenger, and every passenger of a passenger, is ground up with the vehicle. Each is
	**	refunded to the grinder's owner and removed, with no kill credited, as gamemd's grinder entry
	**	(0x739EC0) does through FootClass::RemoveFirstPassenger and UnInit.
	*/
	int refund = object->Refund_Amount();
	// Ares pays for the hijacker inside a stolen vehicle too.
	if (object->EnteredByInfType != INFANTRY_NONE && Are_Ares_Rules()) {
		refund += InfantryTypes[object->EnteredByInfType]->Refund(object->House, false);
	}
	while (object->Cargo.Is_Something_Attached()) {
		FootClass * passenger = object->Cargo.Detach_Object();
		if (passenger == NULL) break;
		if (object->TClass->IsGunner && object->Cargo.How_Many() == 0) {
			object->Remove_Gunner(passenger);
		}

		while (passenger->Cargo.Is_Something_Attached()) {
			FootClass * inner = passenger->Cargo.Detach_Object();
			if (inner == NULL) break;
			if (passenger->TClass->IsGunner && passenger->Cargo.How_Many() == 0) {
				passenger->Remove_Gunner(inner);
			}
			refund += inner->Refund_Amount();
			inner->Delete_Me();
		}

		refund += passenger->Refund_Amount();
		passenger->Delete_Me();
	}

	// A parasite inside is refunded to the grinder's owner as well, and is driven out doomed for 50 frames, so it dies (0x73A13E).
	if (object->ParasiteEatingMe != NULL && object->ParasiteEatingMe->ParasiteImUsing) {
		refund += object->ParasiteEatingMe->Refund_Amount();
		object->ParasiteEatingMe->ParasiteImUsing->SuppressedUntil = Frame + 50;
		object->ParasiteEatingMe->ParasiteImUsing->Exit_Unit();
	}
	House->Earn_Money(refund);
	Note_Income(refund);

	// A reverse engineering grinder teaches its owner the type of what it grinds, or the type it names as ReversedAs (Ares).
	if (Class->IsReverseEngineersVictims && House->Reverse_Engineer(object->TClass)) {
		Spring_Reverse_Engineered_Events(*this, object->TClass);
	}

	if (!After_Grinding(*this, *object, refund)) {
		Sound_Effect(Rule->EnterGrinderSound, object->Center_Coord());
	}
	if (Anims[BANIM_ACTIVE_ONE] != NULL) {
		End_Anim(BANIM_ACTIVE_ONE);
		Begin_Anim(BANIM_SPECIAL_ONE, Is_Damaged_Art());
	}

	object->Delete_Me();
}


// Deleting an occupant detaches it from the list, so the caller works from the returned copy.
std::vector<InfantryClass *> BuildingClass::Take_Occupants(void)
{
	std::vector<InfantryClass *> occupants;
	for (int index = 0; index < Occupants.Count(); index++) {
		occupants.push_back(Occupants[index]);
	}
	Referrers_Removed(this, Occupants);
	Occupants.Clear();
	Update_Threat_In_Cell();
	return(occupants);
}


/// <summary>
/// Finds the cell an emptied garrison steps out on, as gamemd's FUN_00457DE0 does. It walks the ring of cells
/// around the foundation and takes the first one the first occupant could enter: up the right side from the
/// bottom corner to the row above the structure, then left along the bottom, right along the top and down
/// the left side. With keep_unplaced set, a full ring gives the structure's bottom right cell.
/// </summary>
/// <returns>Cell; The cell to place the occupants on, or CELL_NONE when the ring is full and keep_unplaced is not set.</returns>
Cell BuildingClass::Occupant_Exit_Cell(InfantryClass const * walker, bool keep_unplaced) const
{
	Cell const origin = Get_Cell();
	int const width = Class->Width();
	int const height = Class->Height(0);

	auto const free_cell = [&](int x, int y) {
		if (x < 0 || y < 0 || x >= MAP_CELL_W || y >= MAP_CELL_H) {
			return(false);
		}
		Cell const cell(x, y);
		return(Map.Is_Valid(cell) && walker->Can_Enter_Cell(&Map[cell], FACING_NONE, -1, NULL, true) == MOVE_OK);
	};

	for (int y = origin.Y + height; y >= origin.Y - 1; y--) {
		if (free_cell(origin.X + width, y)) {
			return(Cell(origin.X + width, y));
		}
	}
	for (int x = origin.X + width - 1; x >= origin.X - 1; x--) {
		if (free_cell(x, origin.Y + height)) {
			return(Cell(x, origin.Y + height));
		}
	}
	for (int x = origin.X; x <= origin.X + width; x++) {
		if (free_cell(x, origin.Y - 1)) {
			return(Cell(x, origin.Y - 1));
		}
	}
	for (int y = origin.Y; y <= origin.Y + height; y++) {
		if (free_cell(origin.X - 1, y)) {
			return(Cell(origin.X - 1, y));
		}
	}
	return(keep_unplaced ? Cell(origin.X + width - 1, origin.Y + height - 1) : Cell(CELL_NONE));
}


/// <summary>
/// Puts every occupant back on the map beside the structure and sends it walking away from it, as gamemd's
/// FUN_00457DE0 does when a garrison is emptied, sold or destroyed. The last occupant in is placed first,
/// facing north, with no target. A human player's soldier forgets any order to enter another garrison, and each
/// soldier scatters away from the structure's centre. When no cell on the ring around the structure is free, every
/// occupant is removed from the game, unless keep_unplaced is set; then they are placed on its bottom right cell. With hunt set, each
/// soldier also leaves its team and takes the Hunt mission, as the all to hunt order of a house does.
/// </summary>
void BuildingClass::Eject_Occupants(bool const keep_unplaced, bool const hunt)
{
	FiringOccupantIndex = 0;
	if (Occupants.Count() == 0) {
		return;
	}

	Cell const exit = Occupant_Exit_Cell(Occupants[0], keep_unplaced);
	if (exit == CELL_NONE) {
		Kill_Occupants(NULL);
		return;
	}

	std::vector<InfantryClass *> occupants = Take_Occupants();
	Coord const centre = Center_Coord();

	for (int index = (int)occupants.size() - 1; index >= 0; index--) {
		InfantryClass * occupant = occupants[index];
		bool placed;
		{
			ScenarioInitScope const scope;
			placed = occupant->Unlimbo(Map[exit].Center_Coord(), DIR_N);
		}
		if (!placed) {
			occupant->Delete_Me();
			continue;
		}
		if (occupant->House->Is_Human_Player()) {
			occupant->IsToEnterBattleBunker = false;
			occupant->IsToGarrisonStructure = false;
		}
		occupant->Assign_Target(NULL);
		occupant->Scatter(centre, true, true);
		if (hunt) {
			if (occupant->Team != NULL) {
				occupant->Team->Remove(occupant);
			}
			occupant->Assign_Mission(MISSION_HUNT);
		}
	}
	Mark(MARK_CHANGE);
}


/// <summary>
/// Kills every occupant when an assaulter moves in, as gamemd's BuildingClass::KillOccupants
/// (0x4585C0) does. Each death plays the assaulter's primary weapon's AssaultAnim at the matching
/// muzzle point and counts as a kill for the assaulter. The structure is left with no occupants.
/// </summary>
void BuildingClass::Kill_Occupants(TechnoClass * assaulter)
{
	FiringOccupantIndex = 0;
	WeaponTypeClass const * weapon = assaulter != NULL ? assaulter->Get_Primary_Weapon() : NULL;

	std::vector<InfantryClass *> occupants = Take_Occupants();

	for (int index = (int)occupants.size() - 1; index >= 0; index--) {
		InfantryClass * occupant = occupants[index];
		if (weapon != NULL && weapon->AssaultAnim != NULL) {
			int const muzzle = std::min<int>(index, BuildingTypeClass::MUZZLE_FLASH_COUNT - 1);
			Coord coord = Render_Coord() + Coord(TacticalMap->Pixel_To_Lepton(Class->MuzzleFlash[muzzle]), 0);
			AnimClass * anim = new AnimClass(weapon->AssaultAnim, coord);
			anim->ZAdjust = -200;
		}
		if (assaulter != NULL) {
			occupant->Record_The_Kill(assaulter);
		}
		occupant->Delete_Me();
	}
	Mark(MARK_CHANGE);
}


/// <summary>
/// Lets a shot at this structure hit one of its occupants instead (Ares UC.PassThrough). A structure with occupants and a
/// UC.PassThrough above zero passes that share of the unforced, damaging shots through, or all of them from a projectile with
/// SubjectToTrenches=no. A passed shot kills one occupant outright at the UC.FatalRate share, and otherwise damages one by the
/// shot's damage times UC.DamageMultiplier through the occupant's own damage rules. The structure takes none of a passed shot.
/// </summary>
/// <returns>bool; Did the shot pass through to an occupant, so the structure takes no damage from it?</returns>
bool BuildingClass::Pass_Damage_To_Occupant(int damage, int distance, WarheadTypeClass const * warhead, TechnoClass * source, HouseClass * sourcehouse)
{
	if (warhead == NULL || damage <= 0 || Occupants.Count() == 0 || Class->UCPassThrough <= 0.0) {
		return(false);
	}

	BulletTypeClass const * const projectile = Exploding_Projectile();
	double const pass_through = WarheadRules::Urban_Combat_Pass_Through(Class->UCPassThrough, projectile == NULL || projectile->IsSubjectToTrenches);
	if (!WarheadRules::Chance_Succeeds(pass_through, Random_Pick(0, 9999))) {
		return(false);
	}

	InfantryClass * const occupant = Occupants[Random_Pick(0, Occupants.Count() - 1)];
	bool const fatal = Class->UCFatalRate > 0.0 && WarheadRules::Chance_Succeeds(Class->UCFatalRate, Random_Pick(0, 9999));
	int hit = fatal ? occupant->Class->MaxStrength : WarheadRules::Urban_Combat_Damage(damage, Class->UCDamageMultiplier);
	occupant->Take_Damage(hit, distance, warhead, source, fatal, true, sourcehouse);

	// An occupant that died stays in the list and in limbo unless it is removed here.
	if (occupant->IsActive && occupant->Strength <= 0) {
		occupant->Delete_Me();
	}
	Update_Threat_In_Cell();
	Mark(MARK_CHANGE);
	return(true);
}


/// <summary>
/// Keeps a garrisonable structure's owner in step with its occupants, as gamemd's FUN_00458200
/// does every frame: an empty one belongs to the Civilian side's house and an occupied one to
/// its first occupant's house. A structure at red health throws its occupants out. The eject
/// also runs when the structure is empty, where it only resets the firing occupant index, as
/// gamemd's FUN_00458200 and FUN_00457DE0 do. A structure that can be built (TechLevel other
/// than -1), such as the Battle Bunker, is left alone.
/// The structure-abandoned line for the player's own structure plays only if its radar event is created.
/// </summary>
void BuildingClass::Garrison_AI(void)
{
	if (!Class->IsCanBeOccupied || Class->Level != -1) {
		return;
	}

	if (HealthRatio <= Rule->ConditionRed) {
		Eject_Occupants();
	}

	HouseClass * civilians = Civilian_House();
	if (civilians == NULL) {
		return;
	}

	if (Occupants.Count() == 0 && House != civilians) {
		if (House->Is_Player_Control()) {
			Sound_Effect(Rule->BuildingAbandonedSound);
			if (Submit_Radar_Event(RADAREVENT_MIND_CONTROL, Get_Coord().As_Cell())) {
				Speak_Eva("EVA_StructureAbandoned");
			}
		}
		Set_Garrison_House(civilians);
		Release_Allied_Teams();
	} else if (Occupants.Count() > 0 && House == civilians) {
		Set_Garrison_House(Occupants[0]->House);
	}
}


/// <summary>
/// Takes this structure off the teams that now count it as an ally. Their members have dropped it already and a team waits
/// on its target, so it would stand still for good. gamemd expires every pointer to the structure here (0x458200).
/// </summary>
void BuildingClass::Release_Allied_Teams(void) const
{
	for (int index = 0; index < Teams.Count(); index++) {
		TeamClass * team = Teams[index];
		if (team->House != NULL && team->House->Is_Ally(this)) {
			team->Detach(this, false);
		}
	}
}


/// <summary>
/// Hands the structure to another house without the scoring, speech and triggers of a capture.
/// </summary>
void BuildingClass::Set_Garrison_House(HouseClass * newowner)
{
	if (newowner == NULL || newowner == House) {
		return;
	}

	// A structure that leaves the player's house is no longer selected (TechnoClass::SetOwningHouse, 0x7014A0).
	if (IsSelected && House == PlayerPtr) {
		Unselect();
	}

	House->Tracking_Active_Remove(this, false);
	House->Tracking_Remove(this);
	newowner->Tracking_Add(this);

	// Units that were heading for the structure, such as more soldiers coming to join, keep it as their goal.
	House = newowner;
	Invalidate_Cell_Owners();
	IsOwnedByPlayer = (House == PlayerPtr);
	newowner->Tracking_Active_Add(this, true);

	Assign_Target(NULL);
	Enter_Idle_Mode();
	// The guard mission takes over at once so a new garrison starts looking for targets.
	IsReadyToCommence = true;
	Radar_Untrack();
	Radar_Track();
	Refresh_Garrison_Anims();
	IsToDisplay = true;
}


/// <summary>
/// Restarts the idle and active animations that are playing, so each takes the damaged, garrisoned or
/// healthy form that the current health and occupants call for. Call this when the owner changes
/// with the occupants; gamemd's FUN_00458200 replays them through BuildingClass::UpdateAnims (0x458330).
/// </summary>
void BuildingClass::Refresh_Garrison_Anims(void)
{
	bool const damaged = Is_Damaged_Art();
	for (BAnimType anim : {BANIM_IDLE, BANIM_ACTIVE_ONE, BANIM_ACTIVE_TWO, BANIM_ACTIVE_THREE, BANIM_ACTIVE_FOUR}) {
		if (Anims[anim] != NULL) {
			Begin_Anim(anim, damaged);
		}
	}
}


/// <summary>
/// Changes this building's animations as it comes into or drops out of service, as gamemd's
/// FUN_004549B0 does. A building that needs power shows its Powered, PoweredLight and
/// PoweredEffect animations to suit. A power plant with PoweredSpecial animations shows them
/// while it works, and its LowPower animation instead while a blackout or a drain has it out of
/// service.
/// </summary>
/// <param name="online">Is the building now in service?</param>
void BuildingClass::Update_Power_Anims(bool online)
{
	bool const damaged = Is_Damaged_Art();
	if (online) {
		if (Class->IsPowered && Class->Drain > 0) {
			Power_Anims_On();
		}
		if (Class->IsPoweredSpecial) {
			End_Anim(BANIM_LOW_POWER);
			for (int index = 0; index < BANIM_COUNT; index++) {
				if (Class->AnimData[index].PoweredSpecial) {
					Begin_Anim(BAnimType(index), damaged);
				}
			}
		}
	} else {
		if (Class->IsPowered && Class->Drain > 0) {
			Power_Anims_Off();
		}
		if (Class->IsPoweredSpecial && (House->Is_Power_Blackout() || House->Is_Being_Drained())) {
			Begin_Anim(BANIM_LOW_POWER, damaged);
			for (int index = 0; index < BANIM_COUNT; index++) {
				if (Class->AnimData[index].PoweredSpecial) {
					End_Anim(BAnimType(index));
				}
			}
		}
	}
}


/// <summary>
/// Brings this building's animations back when its house's power recovers. A Powered
/// animation resumes, a PoweredLight one that is missing starts again, and a PoweredEffect
/// one that losing power stopped starts again. The SuperLowPower animation ends.
/// </summary>
void BuildingClass::Power_Anims_On(void)
{
	bool damaged = Is_Damaged_Art();

	End_Anim(BANIM_SUPER_LOW_POWER);
	for (int index = 0; index < BANIM_COUNT; index++) {
		BuildingTypeClass::AnimDataType const & data = Class->AnimData[index];
		if (data.Powered) {
			if (Anims[index] != NULL) {
				Anims[index]->Enable();
			}
		} else if (data.PoweredLight) {
			// A charge animation is played by a shot, not by power coming back.
			if (Anims[index] == NULL && HasOpened && !(Class->IsAnimDelayedFire && index == BANIM_SPECIAL_ONE)) {
				Begin_Anim(BAnimType(index), damaged);
			}
		} else if (data.PoweredEffect && AnimStates[index]) {
			AnimStates[index] = false;
			Begin_Anim(BAnimType(index), damaged);
		}
	}
}


/// <summary>
/// Changes this building's animations for a house short of power. A Powered animation
/// pauses and a PoweredLight one ends. A PoweredEffect one ends and is marked to start again
/// with power; when that slot is SuperAnimThree, the SuperLowPower animation starts instead.
/// </summary>
void BuildingClass::Power_Anims_Off(void)
{
	bool damaged = Is_Damaged_Art();

	for (int index = 0; index < BANIM_COUNT; index++) {
		BuildingTypeClass::AnimDataType const & data = Class->AnimData[index];
		if (data.Powered) {
			if (Anims[index] != NULL) {
				Anims[index]->Disable();
			}
		} else if (data.PoweredLight) {
			if (Anims[index] != NULL) {
				End_Anim(BAnimType(index));
				// A charge in progress is dropped, and the structure shows its ActiveAnim again if that one keeps running without power.
				if (index == BANIM_SPECIAL_ONE && Class->IsAnimDelayedFire && Class->AnimData[BANIM_ACTIVE_ONE].Powered) {
					Begin_Anim(BANIM_ACTIVE_ONE, damaged);
				}
			}
		} else if (data.PoweredEffect && Anims[index] != NULL) {
			AnimStates[index] = true;
			End_Anim(BAnimType(index));
			if (index == BANIM_SUPER_THREE) {
				Begin_Anim(BANIM_SUPER_LOW_POWER, damaged);
			}
		}
	}
}


/// <summary>
/// Requests that this gate be opened.
/// This routine is called by a unit that wishes to pass through. A building that is
/// not a gate agrees at once, but a real gate is put onto its opening mission and the
/// caller is told to wait until the gate reports itself open.
/// </summary>
/// <returns>bool; Is the gate open and ready to be passed through?</returns>
bool BuildingClass::Open_Gate(void)
{
	if (!Class->IsGate) {
		return(true);
	}

	if (Mission == MISSION_OPEN && !Door.Is_Door_Closing() && !Door.Is_Door_Closed()) {
		return(Is_Gate_Open());
	}

	Set_Mission(MISSION_NONE);
	Assign_Mission(MISSION_OPEN);
	Commence();

	return(false);

}


/// <summary>
/// Is this gate standing open?
/// Anything that is not a gate is considered permanently open, so that the movement
/// code may ask this question of any building it meets.
/// </summary>
bool BuildingClass::Is_Gate_Open(void) const
{
	if (!Class->IsGate) {
		return(true);
	}

	if (Mission == MISSION_OPEN && Door.Is_Door_Open()) {
		return(true);
	}

	return(false);
}


/// <summary>
/// Can this building be repaired?
/// A destroyed building cannot be repaired, and neither can one that is really a
/// vehicle wearing a building's clothes. Everything else falls back on the normal
/// damage test.
/// </summary>
bool BuildingClass::Can_Repair(void) const
{
	if (Strength == 0) {
		return(false);
	}

	// A ClickRepairable=no structure cannot be repaired with the repair cursor (BuildingClass::CanBeRepaired, 0x452630).
	if (!Class->IsClickRepairable) {
		return(false);
	}

	if (Considered_Vehicle()) {
		return(false);
	}

	return(BASECLASS::Can_Repair());
}


/// <summary>
/// Can the specified upgrade be plugged into this building?
/// This routine is used when deciding whether an upgrade may be placed upon this
/// building. The upgrade must name this building as its host, the house asking must
/// own it, and there must still be room for another upgrade.
/// </summary>
/// <param name="upgrade">The upgrade building type that wishes to be installed.</param>
/// <param name="upgrader">The house that wishes to install the upgrade.</param>
bool BuildingClass::Can_Upgrade(BuildingTypeClass const * upgrade, HouseClass const * upgrader) const
{
	if (!Phobos_House_Allowed(upgrade->PhobosKeys.UpgradedOwner, upgrader, House) || !upgrade->Is_Upgrade_For(*Class)) {
		goto failed;
	}

	if (upgrade->PowersUpToLevel != -1) {
		if (upgrade->PowersUpToLevel <= 0 || upgrade->PowersUpToLevel > BUILDING_UPGRADE_MAX) {
			goto failed;
		}
	} else {
		if (UpgradeLevel < Class->Upgrades) {
			return(true);
		}
	}

	if (UpgradeLevel == 0) {
		return(true);
	}

failed:
	return(false);
}


/// <summary>
/// Fetches the weapon data for the weapon slot specified.
/// An upgrade plugged into the building brings its own weapon along, and that weapon
/// takes precedence over the building's own. This routine is how the combat code
/// discovers what the building really shoots with.
/// </summary>
/// <param name="which">The weapon slot to fetch the data for.</param>
/// <returns>Returns with a pointer to the weapon data that applies to this building.</returns>
WeaponDataStruct const * BuildingClass::Get_Class_Weapon_Data(int which) const
{
	if (UpgradeLevel != 0) {
		for (int i = 0; i < UpgradeLevel; i++) {
			if (Upgrades[i] != NULL) {
				WeaponDataStruct const * weapon = Upgrades[i]->Get_Weapon(which);
				if (weapon->Weapon != NULL) {
					return(weapon);
				}
			}
		}
	}

	// A garrison fires the current occupant's garrison weapon, or its primary when it has none.
	if (Can_Occupy_Fire() && FiringOccupantIndex < Occupants.Count()) {
		InfantryClass const * occupant = Occupants[FiringOccupantIndex];
		WeaponDataStruct const * weapon = occupant->Veterancy.Is_Elite() ? &occupant->Class->EliteOccupyWeapon : &occupant->Class->OccupyWeapon;
		if (weapon->Weapon == NULL) {
			weapon = occupant->Get_Class_Weapon_Data(0);
		}
		return(weapon);
	}
	return(BASECLASS::Get_Class_Weapon_Data(which));
}


/// <summary>
/// Does this building have a turret?
/// An upgrade can bring a turret with it, so this routine considers both the
/// building's own type and everything that has been plugged into it.
/// </summary>
bool BuildingClass::Is_Turret_Equipped(void) const
{
	if (Class->IsTurretEquipped) {
		return(true);
	}
	if (UpgradeLevel != 0) {
		for (int i = 0; i < UpgradeLevel; i++) {
			if (Upgrades[i] != NULL && Upgrades[i]->IsTurretEquipped) {
				return(true);
			}
		}
	}
	return(false);
}


/// <summary>
/// Links this laser fence post up with its neighbors.
/// This routine runs a fence out in each of the four cardinal directions and then
/// switches the post on.
/// </summary>
void BuildingClass::Init_Laser_Fence(void)
{
	if (!ScenarioInit && Class->IsLaserFencePost) {
		if (IsActive && !IsInLimbo) {
			Connect_Laser_Fence(FACING_N);
			Connect_Laser_Fence(FACING_E);
			Connect_Laser_Fence(FACING_S);
			Connect_Laser_Fence(FACING_W);
			Toggle_Laser_Fence_Post(true);
		}
	}
}


/// <summary>
/// Notes which sides of this fence post carry fence, and clears those runs away.
/// Use this routine when the post is about to change state. The sides it records are
/// what allows the fence to be laid down again afterwards.
/// </summary>
/// <param name="explode">Should the fence segments be blown up rather than quietly
/// removed?</param>
void BuildingClass::Update_Laser_Fence_Connections(int explode)
{
	if (!ScenarioInit && Class->IsLaserFencePost) {
		bool do_explode = false;
		if (explode == (int)true) {
			do_explode = true;
		}
		FacingType dir = FACING_N;
		Cell origin = Center_Coord().As_Cell();

		static int _facing_bits[] = { 1 << 0, 1 << 1, 1 << 2, 1 << 3 };

		for (int i = 0; i < ARRAY_SIZE(_facing_bits); i++) {
			Cell adjacent = Adjacent_Cell(origin, dir);
			BuildingClass * building = Map[adjacent].Cell_Building();
			if (building != NULL && building->Class->IsLaserFence) {
				if (Owner() == building->Owner()) {
					if ((building->PrimaryFacing.Current().As_Axis()) == (dir & 3)) {
						LaserFenceFrame |= _facing_bits[i];
						Disconnect_Laser_Fence(dir, do_explode);
					}
				}
			}
			dir = Facing_Add(dir, FACING_90);
		}
	}
}


/// <summary>
/// Finds the friendly laser fence post lying in the direction specified.
/// This routine is used to discover which post this one should be linked with. The
/// search can be required to follow unbroken fence, so that a post beyond a gap is not
/// mistaken for a neighbor.
/// </summary>
/// <param name="dir">The direction to search in.</param>
/// <param name="connected">Must the search stop at the first break in the fence?</param>
/// <param name="xrange">How many cells to search; a negative value means this post's
/// own range.</param>
/// <returns>Returns with a pointer to the fence post found, or NULL if none.</returns>
BuildingClass * BuildingClass::Find_Laser_Fence_Post(FacingType dir, bool connected, int xrange)
{
	int range = 1;

	if (xrange < 0) {
		if (Class->IsLaserFencePost) {
			range = Class->ThreatRange >> 8;
			range = std::max(range, 1);
		}
	} else {
		range = xrange;
	}

	unsigned face = (unsigned)dir % 4;
	Cell working_cell = Center_Coord().As_Cell();
	BuildingClass * result = NULL;

	for (int i = 0; i < range; i++) {
		working_cell = Adjacent_Cell(working_cell, dir);
		BuildingClass * building = Map[working_cell].Cell_Building();

		if (building) {
			if (building->Class->IsLaserFencePost) {
				if (Owner() == building->Owner()) {
					result = building;
				}
			}

			if (!connected) break;
			if (!building->Class->IsLaserFence)	break;
			if (Owner() != building->Owner()) break;
			if ((building->PrimaryFacing.Current().As_Axis()) != (int)face) break;
		}
	}

	return(result);
}


/// <summary>
/// Initializes the laser fences for every building in play.
/// Use this routine to bring every laser fence post on the map into a connected state
/// in one sweep.
/// </summary>
void BuildingClass::Init_All_Laser_Fences(void)
{
	for (int i = 0; i < Buildings.Count(); i++) {
		BuildingClass * building = Buildings[i];
		if (building != NULL && building->Class->IsLaserFencePost) {
			building->Init_Laser_Fence();
		}
	}
}


/// <summary>
/// Builds a laser fence run toward the neighboring post.
/// This routine fills the gap between this fence post and the friendly post lying in
/// the direction specified. Fence segments are created cell by cell, and any tiberium
/// or veins caught underneath them is burned away. If a segment cannot be placed, the
/// whole run is torn down again.
/// </summary>
/// <param name="dir">The direction of the neighboring fence post to link with.</param>
void BuildingClass::Connect_Laser_Fence(FacingType dir)
{
	BuildingClass * building;

	if (!ScenarioInit && Class->IsLaserFencePost) {
		int range;
		if (Class->IsLaserFencePost) {
			range = Class->ThreatRange >> 8;
			range = std::max(range, 1);
		} else {
			range = 1;
		}

		BuildingClass * post = Find_Laser_Fence_Post(dir, false, -1);
		if (post != NULL && post->Mission != MISSION_DECONSTRUCTION) {
			int fenceid;
			for (fenceid = 0; fenceid < BuildingTypes.Count(); fenceid++) {
				if (BuildingTypes[fenceid]->IsLaserFence) {
					break;
				}
			}

			if (fenceid < BuildingTypes.Count()) {
				Cell working_cell = Center_Coord().As_Cell();
				while (range > 0) {
					working_cell = Adjacent_Cell(working_cell, dir);
					building = Map[working_cell].Cell_Building();
					if (building == post) break;

					building = (BuildingClass *)BuildingTypes[fenceid]->Create_One_Of(Owner_HouseClass());
					if (!building->Unlimbo(Coord(working_cell), DirType((FacingType)(dir & 3)).As_Dir256())) {
						delete building;
						Disconnect_Laser_Fence(dir, false);
						return;
					}
				}

				working_cell = Center_Coord().As_Cell();
				do {
					CellClass * cptr = &Map[working_cell];
					if (cptr->Tiberium_Type_Here() != TIBERIUM_NONE) {
						cptr->Reduce_Tiberium(12);
					}
					if (cptr->Overlay == OVERLAY_VEINS) {
						cptr->Reduce_Weed();
					}
					working_cell = Adjacent_Cell(working_cell, dir);
					building = Map[working_cell].Cell_Building();
				} while (building != post);
			}
		}
	}
}


/// <summary>
/// Removes the laser fence run lying in the direction specified.
/// This routine is used when a fence post loses one of its links. The segments
/// between this post and its neighbor are either quietly removed or destroyed in a
/// suitably spectacular fashion.
/// </summary>
/// <param name="dir">The direction of the fence run to remove.</param>
/// <param name="explode">Should the fence segments be destroyed rather than quietly
/// removed?</param>
void BuildingClass::Disconnect_Laser_Fence(FacingType dir, bool explode)
{
	if (Class->IsLaserFencePost) {
		int range = Class->ThreatRange >> 8;
		range = std::max(range, 1);
		unsigned face = (unsigned)dir % 4;
		Cell working_cell = Center_Coord().As_Cell();

		for (int i = 0; i < range; i++) {
			working_cell = Adjacent_Cell(working_cell, dir);
			BuildingClass * building = Map[working_cell].Cell_Building();

			if (building != NULL) {
				if (!building->Class->IsLaserFence) return;
				if (Owner() != building->Owner()) return;
				if ((building->PrimaryFacing.Current().As_Axis()) != (int)face) return;

				if (explode) {
					Coord coord = building->Center_Coord();
					Combat_Lighting(coord, building->Strength, Rule->C4Warhead, false);
					building->Take_Damage(building->Strength, 0, Rule->C4Warhead, NULL, true, true);
				} else {
					building->Delete_Me();
				}
			}
		}
	}
}


/// <summary>
/// Validates the laser fence segment occupying the cell specified.
/// This routine is used as something is placed onto the map beside a laser fence. The
/// run of fence leading away from the cell is followed, and unless it terminates in a
/// fence post the segment is removed rather than left dangling.
/// </summary>
/// <param name="cell">The cell holding the fence segment to check.</param>
void BuildingClass::Unlimbo_Laser_Fence_Helper(Cell const & cell)
{
	CellClass * cptr = &Map[cell];
	if (cptr != NULL) {
		BuildingClass * fence = cptr->Cell_Building();
		if (fence != NULL && fence->Class->IsLaserFence) {
			int facing = fence->PrimaryFacing.Current().As_Axis();
			BuildingClass * building = NULL;
			Cell old_cell = cell;

			/*
			 * Walk along the fence facing. A run that terminates in a friendly
			 * fence post keeps the new segment; a gap or a foreign building
			 * deletes it. The adjacent-cell compare is only a no-movement guard.
			 */
			Cell working_cell = Adjacent_Cell(old_cell, (FacingType)facing);
			while (working_cell != old_cell) {
				building = Map[working_cell].Cell_Building();
				if (building == NULL) {
					break;
				}
				if (building->Class->IsLaserFencePost) {
					building->Disconnect_Laser_Fence(FacingType(facing | FACING_180), false);
					break;
				}
				if (!building->Class->IsLaserFence) {
					building = NULL;
					break;
				}
				old_cell = working_cell;
				working_cell = Adjacent_Cell(old_cell, (FacingType)facing);
			}
			if (building == NULL) {
				fence->Delete_Me();
			}
		}
	}
}


/// <summary>
/// Clears the laser fence connections recorded for this post.
/// Use this routine to make the post forget which of its sides carry fence, so that
/// the connections may be worked out afresh.
/// </summary>
void BuildingClass::Init_Laser_Fence_Frame(void)
{
	if (!ScenarioInit && Class->IsLaserFencePost) {
		LaserFenceFrame = 0;
	}
}


/// <summary>
/// Raises or lowers the laser fences strung from this post.
/// This routine is used whenever the post's power or mission state changes. A fence run
/// that reaches another live post energizes; the rest go slack. Units, aircraft and
/// infantry caught in a fence as it energizes are destroyed.
/// </summary>
/// <param name="force">Should the fence be updated even when it already looks correct?</param>
void BuildingClass::Toggle_Laser_Fence_Post(bool force)
{
	if (Class->IsLaserFencePost && IsActive && !IsInLimbo) {

		int range = Class->ThreatRange >> 8;
		range = std::max(range, 1);

		/*
		 * The fence should be up only if this post is in service (which excludes
		 * construction and deconstruction) and switched on.
		 */
		bool on = false;
		if (Is_Powered_On() && IsPoweredOn) {
			on = true;
		}

		FacingType dir = FACING_N;
		for (int i = 0; i < FACING_COUNT / 2; i++, dir = Facing_Add(dir, FACING_90)) {

			Cell working_cell = Adjacent_Cell(Center_Coord().As_Cell(), dir);
			BuildingClass * building = Map[working_cell].Cell_Building();
			int face = dir & 3;

			if (building == NULL) continue;
			if (!building->Class->IsLaserFence) continue;
			if (Owner() != building->Owner()) continue;
			if ((building->PrimaryFacing.Current().As_Axis()) != face) continue;

			BuildingClass * first = building;
			BuildingClass * last = building;

			/*
			 * Only toggle the fence if its current state disagrees with the
			 * desired state (or when forced).
			 */
			if (!force) {
				if (on) {
					if (building->LaserFenceFrame < 8) continue;
				} else {
					if (building->LaserFenceFrame >= 8) continue;
				}
			}

			BuildingClass * post = NULL;
			if (on) {
				post = Find_Laser_Fence_Post(dir, true, -1);
			}

			int first_frame = 12;
			int mid_frame = 12;
			int last_frame = 12;
			if (face == 2) {
				first_frame = 8;
				mid_frame = 8;
				last_frame = 8;
			}

			/*
			 * The fence only energizes if the post at the far end of this
			 * fence run is also powered up and online.
			 */
			bool post_on = false;
			if (on && post != NULL && post->Is_Powered_On() && post->IsPoweredOn) {

				post_on = true;
				switch (dir) {
					case FACING_N:
						first_frame = 5;
						mid_frame = 4;
						last_frame = 6;
						break;

					case FACING_S:
						first_frame = 6;
						mid_frame = 4;
						last_frame = 5;
						break;

					case FACING_E:
						first_frame = 1;
						mid_frame = 0;
						last_frame = 2;
						break;

					case FACING_W:
						first_frame = 2;
						mid_frame = 0;
						last_frame = 1;
						break;

					default:
						break;
				}
			}

			int index = 0;
			while (building != NULL) {
				if (index >= range) break;
				if (!building->Class->IsLaserFence) break;
				if (Owner() != building->Owner()) break;
				if ((building->PrimaryFacing.Current().As_Axis()) != face) break;

				last = building;
				if (building == first) {
					building->LaserFenceFrame = first_frame;
				} else {
					building->LaserFenceFrame = mid_frame;
				}
				building->IsToDisplay = true;

				/*
				 * An energizing fence segment destroys any unit, aircraft, or
				 * infantry caught in its cell.
				 */
				if (post_on) {
					ObjectClass * occupier = Map[working_cell].Cell_Occupier();
					while (occupier != NULL) {
						RTTIType rtti = occupier->RTTI;
						if (rtti > RTTI_NONE && (rtti <= RTTI_AIRCRAFT || rtti == RTTI_INFANTRY)) {
							ObjectClass * next = occupier->Next;
							if (occupier->Strength > 0) {
								occupier->Take_Damage(occupier->Strength, 0, Rule->C4Warhead, building, true, true);
							}
							occupier = next;
						} else {
							occupier = occupier->Next;
						}
					}
				}

				index++;
				working_cell = Adjacent_Cell(working_cell, dir);
				building = Map[working_cell].Cell_Building();
			}

			if (post_on && last != NULL) {
				if (first == last) {
					if (face == 2) {
						last->LaserFenceFrame = 3;
					} else {
						last->LaserFenceFrame = 7;
					}
				} else {
					last->LaserFenceFrame = last_frame;
				}
				last->IsToDisplay = true;
			}
		}
	}
}


/// <summary>
/// Fetches the point this building fires from, as gamemd's BuildingClass::GetFLH (0x453840) does.
/// An occupied garrison fires from its muzzle flash. A type with an explicit primary fire offset
/// uses that offset, added to the weapon's mounting when the offset is dual. Otherwise a voxel
/// barrel or a voxel turret moves the point from the mounting.
/// </summary>
/// <param name="slot">The weapon slot to fetch the mounting for.</param>
/// <param name="base">Ignored. gamemd's BuildingClass::GetFLH (0x453840) does not read its BaseCoords argument.</param>
/// <returns>Returns with the coordinate the projectile should be created at.</returns>
Coord BuildingClass::Turret_Coord(int slot, TPoint3D<int> /* base */) const
{
	if (Class->IsCanBeOccupied && Occupants.Count() > 0) {
		int index = std::min<int>(FiringOccupantIndex, BuildingTypeClass::MUZZLE_FLASH_COUNT - 1);
		return(Render_Coord() + Coord(TacticalMap->Pixel_To_Lepton(Class->MuzzleFlash[index]), 0));
	}
	if (Class->PrimaryFirePixelOffset != Point2D(0xFFFF, 0xFFFF)) {
		Coord pt(TacticalMap->Pixel_To_Lepton(Class->PrimaryFirePixelOffset), 0);
		if (Class->IsPrimaryFireDualOffset) {
			return(BASECLASS::Turret_Coord(slot) + pt);
		}
		return(Render_Coord() + pt);
	}
	if (Class->IsBarrelAnimAVoxel) {
		return(Voxel_Fire_Coord(slot));
	}

	Coord coord = BASECLASS::Turret_Coord(slot);
	if (Class->IsTurretAnimAVoxel) {
		Point2D pt(Class->AnimData[BANIM_TURRET].Location.X, Class->AnimData[BANIM_TURRET].Location.Y);
		coord += TacticalMap->Pixel_To_Lepton(pt);
	}
	return(coord);
}


/// <summary>
/// Fetches the barrel end coordinate of a voxel barreled weapon.
/// This routine runs the type's barrel offset through the building's current barrel
/// matrix, so that a projectile appears at the end of the barrel wherever the weapon
/// happens to be aimed. A weapon that alternates barrels between shots is offset to
/// the barrel that fired last.
/// </summary>
/// <param name="which">The weapon slot to fetch the barrel for.</param>
/// <returns>Returns with the coordinate of the barrel end.</returns>
Coord BuildingClass::Voxel_Fire_Coord(int which) const
{
	WeaponTypeClass *weapon = Get_Class_Weapon_Data(which)->Weapon;
	int burst;
	if (BurstIndex == 0) {
		burst = weapon->Burst - 1;
	} else {
		burst = BurstIndex - 1;
	}

	int yoffset;
	if (burst == 0) {
		yoffset = +Class->VoxelBarrelOffsetToBarrelEnd.Y;
	}
	else if (burst == 1) {
		yoffset = -Class->VoxelBarrelOffsetToBarrelEnd.Y;
	} else {
		yoffset = 0;
	}
	Vector3 vec(Class->VoxelBarrelOffsetToBarrelEnd.X, yoffset, Class->VoxelBarrelOffsetToBarrelEnd.Z);

	Vector3 v = Get_Barrel_Matrix() * vec;

	Coord coord = Coord(v.X, -v.Y, v.Z);

	coord = Render_Coord() + coord;

	Point2D lpt(Class->AnimData[BANIM_TURRET].Location.X, Class->AnimData[BANIM_TURRET].Location.Y);
	coord += TacticalMap->Pixel_To_Lepton(lpt);

	return(coord);
}


/// <summary>
/// Flags the cell at the coordinate specified as occupied by a building.
/// </summary>
/// <param name="coord">The coordinate of the cell to flag.</param>
void BuildingClass::Set_Occupy_Bit(Coord const & coord)
{
	// A passable structure (Ares IsPassable) leaves its cells free for vehicles and soldiers.
	if (Class->IsPassable) {
		return;
	}
	Map[coord.As_Cell()].Flag.Occupy.Building = true;
}


/// <summary>
/// Clears the building occupation flag from the cell at the coordinate specified.
/// This routine is used as a building vacates a cell, so that the cell no longer
/// reports a building sitting upon it.
/// </summary>
/// <param name="coord">The coordinate of the cell to clear.</param>
void BuildingClass::Clear_Occupy_Bit(Coord const & coord)
{
	if (Class->IsPassable) {
		return;
	}
	Map[coord.As_Cell()].Flag.Occupy.Building = false;
}


/// <summary>
/// Reads this building back in from a save game stream.
/// The building is withdrawn from the target tracker under the identity it is carrying now,
/// since the one it is about to be given is the one it was saved with. Post_Load enters it
/// again once that identity has arrived.
/// </summary>
/// <returns>bool; Was the record read whole?</returns>
bool BuildingClass::Load(SaveStreamClass & stream)
{
	TargetTracker.Remove_Index(Fetch_ID());
	return(BASECLASS::Load(stream));
}


/// <summary>
/// Lists the members this building carries.
/// </summary>
/// <param name="stream">The stream carrying the members.</param>
void BuildingClass::Serialize(SaveStreamClass & stream)
{
	BASECLASS::Serialize(stream);

	stream.Serialize(Class);
	stream.Serialize(Factory);
	stream.Serialize(CountDown);
	stream.Serialize(BState);
	stream.Serialize(QueueBState);
	stream.Serialize(WhoLastHurtMe);
	stream.Serialize(WhomToRepay);
	stream.Serialize(LastStrength);
	stream.Serialize(AnimToTrack);
	stream.Serialize(PlacementDelay);
	stream.Serialize(UndeployWaitStart);
	stream.Serialize(Anims);
	stream.Serialize(AnimStates);
	stream.Serialize(Occupants);
	stream.Serialize(FiringOccupantIndex);
	stream.Serialize(Upgrades);
	stream.Serialize(LastSuperWeaponIndex);
	stream.Serialize(TurretIndex);
	stream.Serialize(BuildingLight);
	stream.Serialize(GateTimer);
	// LightSource -- the lighting is rebuilt from scratch, so Post_Load drops it.
	stream.Serialize(LaserFenceFrame);
	stream.Serialize(FirestormWallFrame);
	stream.Serialize(BuildingStage);
	// LastRenderRect, LastRenderCoord, LastRenderOffset -- Get_Render_Rect's answer for the last view asked about.
	if (stream.Is_Loading()) {
		LastRenderRect = RECT_NONE;
		LastRenderCoord = COORD_NONE;
		LastRenderOffset = Point2D(0, 0);
	}
	stream.Serialize(IsOn);
	stream.Serialize(IsNominal);
	stream.Serialize(IsToRebuild);
	stream.Serialize(IsToRepair);
	stream.Serialize(IsAllowedToSell);
	stream.Serialize(IsReadyToCommence);
	stream.Serialize(IsWrenchVisible);
	stream.Serialize(RadarRevealedTo);
	stream.Serialize(IsGoingToBlow);
	stream.Serialize(IsC4Applied);
	stream.Serialize(IsSurvivorless);
	stream.Serialize(IsCharging);
	stream.Serialize(PrismStage);
	stream.Serialize(PrismDelay);
	stream.Serialize(PrismTargetCoord);
	stream.Serialize(SupportingPrisms);
	stream.Serialize(PrismDamageAdd);
	stream.Serialize(PrismModifierSum);
	stream.Serialize(PrismBeamBoost);
	stream.Serialize(BunkerState);
	stream.Serialize(IsOverpowered);
	stream.Serialize(PoweredUnitHouse);
	stream.Serialize(WasOnline);
	stream.Serialize(IsCharged);
	stream.Serialize(IsCaptured);
	stream.Serialize(HasOpened);
	stream.Serialize(UnusedBuildingBool1);
	stream.Serialize(IsDamagedAnims);
	stream.Serialize(IsFogged);
	stream.Serialize(IsRepairing);
	stream.Serialize(HasBuildupData);
	stream.Serialize(IsPoweredOn);
	stream.Serialize(CloakGeneratorState);
	stream.Serialize(CurrentCloakRadius);
	stream.Serialize(IsGeneratingGap);
	stream.Serialize(GapRadius);
	stream.Serialize(IsGapSuperCharged);
	stream.Serialize(HasExtraPowerDrain);
	stream.Serialize(DamageFireAnims);
	stream.Serialize(IsRequiresDamageFires);
	stream.Serialize(GapShroudedHouses);
	stream.Serialize(IsSensing);
	stream.Serialize(IsDetectingDisguise);
	stream.Serialize(TranslucencyLevel);
	stream.Serialize(Brightness);
	stream.Serialize(UpgradeLevel);
	stream.Serialize(GateFrame);
	stream.Serialize(ProduceCashTimer);
	stream.Serialize(ProduceCashRemaining);
	stream.Serialize(IsProduceCashStartupPaid);
	stream.Serialize(HasEngineer);
	stream.Serialize(InitialOwnerID);
	stream.Serialize(SecretProduct);
	stream.Serialize(PsiWarnAnim);
	stream.Serialize(PadPassFrame);
	if (stream.Revision() >= COMPUTER_AI_REVISION) {
		stream.Serialize(EMPulseTarget);
	}
	if (stream.Revision() >= PHOBOS_KEYS_REVISION) {
		stream.Serialize(IsLimboDelivered);
		stream.Serialize(LimboID);
		stream.Serialize(PhobosState);
		Plan.Serialize(stream);
		stream.Serialize(IsCrewTrapped);
		stream.Serialize(IsTemporalPowerCut);
	}
	if (stream.Is_Loading()) {
		IsShieldTinted = false;
		Forget_Anim_Writes();
	}
}


/// <summary>
/// Enters this building in the target tracker under the identity it was saved with. Post_Load_Game finds its light
/// source again.
/// </summary>
void BuildingClass::Post_Load(void)
{
	BASECLASS::Post_Load();

	TargetTracker.Add_Index(Fetch_ID(), this);

	LightSource = NULL;
}


/// <summary>
/// Gives each building of a loaded game its light back. A save holds the lights and the buildings, but not which light is whose.
/// </summary>
static void Reattach_Building_Lights(void)
{
	std::map<std::tuple<int, int, int>, std::vector<BuildingClass *>> unlit;
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass * building = Buildings[index];
		if (building->Class->LightIntensity != 0 && building->LightSource == NULL) {
			Coord const center = building->Center_Coord();
			unlit[{center.X, center.Y, center.Z}].push_back(building);
		}
	}

	for (int index = 0; index < LightSources.Count(); index++) {
		LightSourceClass * light = LightSources[index];
		auto const found = unlit.find({light->Position.X, light->Position.Y, light->Position.Z});
		if (found == unlit.end()) {
			continue;
		}
		// The light of radiation can lie on the same spot, so the light must also be the one the building's type makes.
		for (BuildingClass * building : found->second) {
			BuildingTypeClass const & type = *building->Class;
			if (building->LightSource == NULL && light->Visibility == type.LightVisibility && light->Intensity == type.LightIntensity
				&& light->RedTint == type.LightRedTint && light->GreenTint == type.LightGreenTint && light->BlueTint == type.LightBlueTint) {
				building->LightSource = light;
				break;
			}
		}
	}
}


/// <summary>
/// Lists the repair depots of a loaded game and gives the buildings their lights. A saved building is made without its type, so its constructor cannot.
/// </summary>
void BuildingClass::Post_Load_Game(void)
{
	Reattach_Building_Lights();

	UnitRepairFacilities.Clear();
	for (int index = 0; index < Buildings.Count(); index++) {
		if (Buildings[index]->Class->IsCanUnitRepair) {
			UnitRepairFacilities.Add(Buildings[index]);
		}
	}
}


/// <summary>
/// Is this building waiting to be told to get on with it?
/// A building that has finished its current animation stage sits idle until the mission
/// logic acknowledges the fact and moves it along.
/// </summary>
/// <returns>bool; Is the building ready to commence its next action?</returns>
bool BuildingClass::Ready_To_Commence(void)
{
	if (IsReadyToCommence) {
		return(true);
	}
	return(false);
}


/// <summary>
/// Adds this building's state into the game checksum.
/// The multiplayer sync check uses this routine to prove that every machine agrees about
/// the building. Only state that must stay in step across the network is contributed;
/// purely cosmetic values are left out.
/// </summary>
/// <param name="crc">The checksum engine to submit the building's state to.</param>
void BuildingClass::Compute_CRC(CRCEngine & crc) const
{
	BASECLASS::Compute_CRC(crc);
	crc((int)CountDown);
	crc(BState);
	crc(QueueBState);
	crc(WhoLastHurtMe);
	if (WhomToRepay != NULL) {
		crc(WhomToRepay->Fetch_ID());
	}
	crc(LastStrength);
	if (AnimToTrack != NULL) {
		crc(AnimToTrack->Fetch_ID());
	}
	crc((int)PlacementDelay);
	crc(UndeployWaitStart);
	crc(TurretIndex);
	crc(LaserFenceFrame);
	crc(FirestormWallFrame);
	crc(IsOn);
	crc(IsPoweredOn);
	crc(IsToRebuild);
	crc(IsToRepair);
	crc(IsAllowedToSell);
	crc(IsReadyToCommence);
	crc(IsRepairing);
	crc(IsWrenchVisible);
	RadarRevealedTo.Compute_CRC(crc);
	crc(IsGoingToBlow);
	crc(IsC4Applied);
	crc(IsSurvivorless);
	crc(IsCharging);
	crc(IsCharged);
	crc(IsCaptured);
	crc(HasOpened);
	crc(UnusedBuildingBool1);
	crc(IsDamagedAnims);
	crc(GapRadius);
	crc(IsGapSuperCharged);
	crc(HasExtraPowerDrain);
	crc(Brightness);
	crc(UpgradeLevel);
	crc((int)ProduceCashTimer);
	crc(ProduceCashRemaining);
	crc(IsProduceCashStartupPaid);
	crc(HasEngineer);
	if (SecretProduct != NULL) {
		crc(SecretProduct->Fetch_RTTI());
		crc(SecretProduct->Fetch_ID());
	}
}


/// <summary>
/// Determines how visible this building appears.
/// A cloaked building is hidden outright unless the observer owns it or is sensing the
/// cell it stands on, and a building part way through cloaking is drawn progressively
/// dimmer. Anything not cloaked falls back to the normal object visibility rules.
/// </summary>
/// <param name="raw">Should the answer be given for the specified house rather than for
/// the local player?</param>
/// <param name="house">The house doing the observing.</param>
/// <returns>Returns with the visual style the building should be rendered with.</returns>
VisualType BuildingClass::Visual_Character(bool raw, HouseClass const * house) const
{
	if (TranslucencyLevel != 0) {
		if (TranslucencyLevel > 10) {
			if (raw) {
				if (house != NULL) {
					if (Map[PositionCoord.As_Cell()].Is_Sensed(house)) {
						return(VISUAL_SHADOWY);
					}
				}
			} else {
				if (Is_Owned_By_View() || Is_Sensed_By_Player() || !MainWindow || (Session.Type != GAME_NORMAL && House != NULL && PlayerPtr != NULL && View_House()->Shares_View_With(House) && House->Shares_View_With(View_House()))) {
					return(VISUAL_SHADOWY);
				}
			}
			return(VISUAL_HIDDEN);
		}

		if (TranslucencyLevel > 5) {
			return(VISUAL_DARKEN);
		}

		return(VISUAL_INDISTINCT);
	}

	return(BASECLASS::Visual_Character(raw, house));
}


/// <summary>
/// Brings a house's buildings into line with its power supply.
/// Call this routine whenever the power balance of a house changes. Buildings that need
/// power have their animations, laser fences and cloak generators started or stopped to
/// suit, so that a browning out base visibly goes dark.
/// </summary>
/// <param name="house">The house whose buildings are to be adjusted.</param>
void Adjust_House_Power(HouseClass * house)
{
	double fraction = house->Power_Fraction();

	for (int i = 0; i < Buildings.Count(); i++) {
		BuildingClass * bptr = Buildings[i];
		if (bptr->House == house && bptr->IsActive && !bptr->IsInLimbo) {
			if (bptr->Class->IsLaserFencePost) {
				bptr->Toggle_Laser_Fence_Post(false);
			}
			if (fraction >= 1.0 || !bptr->Class->IsPowered) {
				if (bptr->Class->IsCloakGenerator && bptr->CloakGeneratorState <= 0) {
					if (bptr->Is_Powered_On()) {
						if (bptr->CurrentCloakRadius != bptr->Class->CloakRadiusInCells) {
							bptr->Enable_Cloak_Generator();
						}
					}
				}
			}

			if (fraction < 1.0) {
				if (bptr->Class->IsCloakGenerator && bptr->CloakGeneratorState >= 0 && !bptr->Is_Powered_On()) {
					if (bptr->CurrentCloakRadius != 0) {
						bptr->Disable_Cloak_Generator();
					}
				}
			}
		}
	}
}


/// <summary>
/// Starts this cloak generator's field growing.
/// The field is not thrown up at once; the cloaking logic pushes it outward a ring at a
/// time on subsequent game frames.
/// </summary>
void BuildingClass::Enable_Cloak_Generator(void)
{
	if (Class->IsCloakGenerator) {
		CloakGeneratorState = CLOAK_GROWING;
		if (CurrentCloakRadius == Class->CloakRadiusInCells) {
			CurrentCloakRadius = 0;
		}
		IsToDisplay = true;
	}
}


/// <summary>
/// Starts this cloak generator's field collapsing.
/// The field is not withdrawn at once; the cloaking logic peels it back a ring at a time
/// on subsequent game frames.
/// </summary>
void BuildingClass::Disable_Cloak_Generator(void)
{
	if (Class->IsCloakGenerator) {
		CloakGeneratorState = CLOAK_COLLAPSING;
		if (CurrentCloakRadius == 0) {
			CurrentCloakRadius = Class->CloakRadiusInCells;
		}
		IsToDisplay = true;
	}
}


void BuildingClass::Collapse_Cloak_Field(void)
{
	if (Class->IsCloakGenerator) {
		Disable_Cloak_Generator();
		CurrentCloakRadius = 1;
		Cloaking_AI(true);
	}
}


/// <summary>
/// Asks everything standing in the cell to reconsider cloaking.
/// Use this routine after the cloak coverage of a cell has changed. Only the mobile
/// occupants are given the chance; buildings look after their own cloaking.
/// </summary>
/// <param name="cellptr">Pointer to the cell whose occupants are to be prompted.</param>
void Cloak_Cell_Occupiers(CellClass * cellptr)
{
	ObjectClass * occupier = cellptr->Cell_Occupier();
	while (occupier != NULL) {
		RTTIType rtti = occupier->RTTI;
		if (rtti == RTTI_UNIT || rtti == RTTI_INFANTRY || rtti == RTTI_AIRCRAFT) {
			((FootClass *)occupier)->Try_To_Cloak();
		}
		occupier = occupier->Next;
	}
}


/// <summary>
/// Sends every other settled cloak generator within twice this one's reach back to growing its field.
/// A collapsing field clears the cloak mark on cells another generator also covers, so the neighbour redraws its field
/// from the centre (0x454DB0).
/// </summary>
void BuildingClass::Restart_Overlapping_Cloak_Generators(Cell const & center) const
{
	int const reach = (Class->CloakRadiusInCells + 2) * 2;
	for (int i = 0; i < Buildings.Count(); i++) {
		BuildingClass * other = Buildings[i];
		if (!other->IsActive || other == this || !other->Class->IsCloakGenerator || !other->Is_Powered_On() || other->CloakGeneratorState != CLOAK_SETTLED) {
			continue;
		}
		Cell const cell = other->Center_Coord().As_Cell();
		int const dx = center.X - cell.X;
		int const dy = center.Y - cell.Y;
		if (dx * dx + dy * dy < reach * reach) {
			other->Enable_Cloak_Generator();
			if (other->CurrentCloakRadius != 0) {
				other->CurrentCloakRadius--;
			}
		}
	}
}


/// <summary>
/// Handles the cloaking logic for this building.
/// This routine fades the building in and out of view as it cloaks and uncloaks, and it
/// grows or collapses the field of a cloak generator one ring of cells at a time. Any unit
/// standing in a cell the field reaches is asked to hide itself.
/// </summary>
/// <param name="fast">Should a collapsing field be given up in one pass rather than
/// yielding at another cloaked building?</param>
void BuildingClass::Cloaking_AI(bool fast)
{
	if (Class == NULL) {
		return;
	}

	Cell center = Center_Coord().As_Cell();

	if (Cloak == CLOAKING) {
		if (TranslucencyLevel < TRANSLUCENCY_HIDDEN) {
			TranslucencyLevel++;
			if (TranslucencyLevel == 1 || TranslucencyLevel == 6 || TranslucencyLevel == 11) {
				IsToDisplay = true;
			}
			Set_Anim_Translucency(TranslucencyLevel);
			if (Is_Faded_Out()) {
				Cloak = CLOAKED;
				if (ParticleSystems[ATTACHED_PARTICLE_NATURAL] != NULL) {
					delete ParticleSystems[ATTACHED_PARTICLE_NATURAL];
					Set_Ref(this, ParticleSystems[ATTACHED_PARTICLE_NATURAL], NULL);
				}
			}
		}
	}
	else if (Cloak == UNCLOAKING) {
		if (TranslucencyLevel >= 0) {
			if (TranslucencyLevel > 0) {
				TranslucencyLevel--;
			}
			if (TranslucencyLevel == 0 || TranslucencyLevel == 5 || TranslucencyLevel == 10) {
				IsToDisplay = true;
			}
			Set_Anim_Translucency(TranslucencyLevel);
			if (TranslucencyLevel == 0) {
				Cloak = UNCLOAKED;
				if (ParticleSystems[ATTACHED_PARTICLE_NATURAL] == NULL && Class->NaturalParticleLocation != COORD_NONE) {
					Coord coord = Coord(Class->NaturalParticleLocation);
					Set_Ref(this, ParticleSystems[ATTACHED_PARTICLE_NATURAL], new ParticleSystemClass(Class->NaturalParticleSystem, PositionCoord + coord, &Map[Get_Coord()], NULL));
				}
			}
		}
	}

	if (Cloak == CLOAKED && Should_Uncloak()) {
		Do_Uncloak();
	}

	if (Cloak == UNCLOAKED && Is_Ready_To_Cloak()) {
		Do_Cloak();
	}

	if (CloakGeneratorState != 0 && Class->IsCloakGenerator) {
		HousesType houseid = House->HeapID;
		BSurface * cloaking_surface = CloakingSurface;
		int width = cloaking_surface->Get_Width();
		int width_half = width / 2;

		if (CloakGeneratorState > 0) {
			if (CurrentCloakRadius == Class->CloakRadiusInCells) {
				CloakGeneratorState = CLOAK_SETTLED;
				for (int i = 0; i < Buildings.Count(); i++) {
					BuildingClass * building = Buildings[i];
					if (building->IsActive && building->Class->IsSensorArray && building->Is_Powered_On()) {
						building->Enable_Sensor_Array();
					}
				}
			} else {
				CurrentCloakRadius++;
				cloaking_surface->Fill(0);
				cloaking_surface->Draw_Circle(Point2D(width_half, width_half), CurrentCloakRadius, cloaking_surface->Get_Rect(), 1);
				SurfaceLock const lock(*cloaking_surface);
				char * data = lock.As<char>();
				Cell origin = center - Cell(width_half, width_half);

				for (int y = 0; y < width; y++) {
					for (int x = 0; x < width; x++) {
						if (*data++ != 0) {
							Cell current = origin + Cell(x, y);
							CellClass * cellptr = &Map[current];
							if (cellptr->Add_Cloak(House)) {
								Cloak_Cell_Occupiers(cellptr);
								BuildingClass * building = cellptr->Cell_Building();
								if (building != NULL && building->House->HeapID == houseid) {
									if (building->Center_Coord().As_Cell() == current) {
										CurrentCloakRadius--;
										return;
									}
								}
							}
						}
					}
				}
			}
		}
		else if (CurrentCloakRadius == 0) {
			CloakGeneratorState = CLOAK_SETTLED;
		}
		else {
			CurrentCloakRadius--;
			cloaking_surface->Fill(2);
			cloaking_surface->Draw_Circle(Point2D(width_half, width_half), Class->CloakRadiusInCells, cloaking_surface->Get_Rect(), 0);
			if (CurrentCloakRadius != 0) {
				cloaking_surface->Draw_Circle(Point2D(width_half, width_half), CurrentCloakRadius, cloaking_surface->Get_Rect(), 1);
			}
			SurfaceLock const lock(*cloaking_surface);
			char * data = lock.As<char>();
			Cell origin = center - Cell(width_half, width_half);

			for (int y = 0; y < width; y++) {
				for (int x = 0; x < width; x++) {
					if (*data++ == 0) {
						Cell current = origin + Cell(x, y);
						CellClass * cellptr = &Map[current];
						if (cellptr->Remove_Cloak(House)) {
							Cloak_Cell_Occupiers(cellptr);
							BuildingClass * building = cellptr->Cell_Building();
							if (building != NULL && building->House->HeapID == houseid) {
								if (building->Center_Coord().As_Cell() == current && !fast) {
									CurrentCloakRadius++;
									return;
								}
							}
						}
					}
				}
			}
			if (CurrentCloakRadius == 0) {
				Restart_Overlapping_Cloak_Generators(center);
			}
		}
	}
}


// Damaged art switches at the yellow threshold. A call site that needs another threshold tests it itself.
bool BuildingClass::Is_Damaged_Art(void) const
{
	return HealthRatio <= Rule->ConditionYellow;
}


/// <summary>
/// Is this building up and running?
/// A building is only considered operational when the player has not switched it off, it
/// is not stunned, it is still standing, the owning house is supplying enough power to
/// run it, and it is neither being built up nor sold.
/// </summary>
/// <returns>bool; Is the building powered on and able to perform its function?</returns>
bool BuildingClass::Is_Powered_On(void) const
{
	/*
	**	A structure that is switched off, or that its house cannot keep running because it is
	**	short of power, stays down unless two infantry overpower it (BuildingClass::IsPowerOnline,
	**	0x4555D0). The rule applies to every structure with a drain, whatever its TogglePower.
	*/
	bool const short_of_power = Class->IsPowered && Class->Drain > 0 && House->Power_Fraction() < 1.0 && !House->Battery_Affects(Class, false);
	if ((!IsOn || short_of_power) && (Class->PhobosKeys.OverpowerKeepOnline < 0 || Overpower_Level() < Class->PhobosKeys.OverpowerKeepOnline)) {
		return(false);
	}
	if (StunDuration > 0) {
		return(false);
	}
	if (Strength == 0) {
		return(false);
	}
	// A power plant goes out of service in a blackout and while it is drained (BuildingClass::IsPowerOnline, 0x4555D0).
	if (Class->IsPoweredSpecial && (House->Is_Power_Blackout() || House->Is_Being_Drained())) {
		return(false);
	}
	// A NeedsEngineer structure is out of service until an engineer has captured it (IsPowerOnline, 0x455686).
	if (Class->IsNeedsEngineer && !HasEngineer) {
		return(false);
	}
	// A structure under construction or being sold is out of service (IsPowerOnline, 0x4555D0, on the current mission).
	if (CurrentMission == MISSION_CONSTRUCTION || CurrentMission == MISSION_DECONSTRUCTION) {
		return(false);
	}
	return(true);
}


// Visits each cell whose offset from origin has x * x + y * y < radius * radius, with x and y in [-radius, radius).
template<typename Fn>
static void For_Each_Cell_In_Radius(Cell const & origin, int radius, Fn && fn)
{
	for (int y = -radius; y < radius; y++) {
		for (int x = -radius; x < radius; x++) {
			if (x * x + y * y < radius * radius) {
				fn(Cell(origin.X + x, origin.Y + y));
			}
		}
	}
}


// Marks a structure of another house on this cell to be drawn again when it is not in its normal visual state.
static void Redisplay_Hidden_Building(CellClass * cellptr)
{
	BuildingClass * building = cellptr->Cell_Building();
	if (building != NULL && building->House != PlayerPtr) {
		if (building->Visual_Character() != VISUAL_NORMAL) {
			building->IsToDisplay = true;
		}
	}
}


/// <summary>
/// Starts or stops this structure showing its owner the disguised objects within
/// DetectDisguiseRange cells (BuildingClass::DisguiseDetectorActivate, 0x455A80, and
/// DisguiseDetectorDeactivate, 0x455980). Turning it on or off twice in a row does nothing more.
/// </summary>
void BuildingClass::Disguise_Detector(bool on)
{
	if (on == IsDetectingDisguise) {
		return;
	}
	IsDetectingDisguise = on;

	int const radius = Techno_Type_Class()->DetectDisguiseRange;
	For_Each_Cell_In_Radius(Center_Coord().As_Cell(), radius, [this, on](Cell const & cell) {
		if (Map.In_Radar(cell)) {
			std::uint16_t & count = Map[cell].DisguiseSensorCount[House];
			if (on) {
				count++;
			} else if (count > 0) {
				count--;
			}
		}
	});
}


/// <summary>
/// Switches this sensor array off.
/// The array's coverage is lifted from every cell within its SensorsSight radius, so that cloaked
/// objects standing there are hidden again unless another array of the house still covers them.
/// </summary>
void BuildingClass::Disable_Sensor_Array(void)
{
	if (!IsSensing) {
		return;
	}

	// gamemd lifts the array over CloakRadiusInCells, not SensorsSight (SensorArrayDeactivate, 0x4556D0), so
	// a cell outside the SensorsSight ring loses a count that was never added.
	int const radius = Class->CloakRadiusInCells;
	For_Each_Cell_In_Radius(Center_Coord().As_Cell(), radius, [this](Cell const & newcell) {
		CellClass * cellptr = &Map[newcell];
		bool const cleared = cellptr->Remove_Sensor(House);
		Cloak_Cell_Occupiers(cellptr);
		if (cleared) {
			Redisplay_Hidden_Building(cellptr);
		}
	});
	IsSensing = false;
}


/// <summary>
/// Switches this sensor array on.
/// Every cell within SensorsSight cells is marked as sensed by the owning house, which
/// reveals cloaked objects standing there and forces any cloaked unit in the area to
/// reconsider whether it can stay hidden. A powered down array does nothing. CloakRadiusInCells
/// is the cloak field's radius and does not size the sensing (BuildingClass::SensorArrayActivate, 0x455820).
/// </summary>
void BuildingClass::Enable_Sensor_Array(void)
{
	if (Is_Powered_On()) {
		bool add = !IsSensing;
		IsSensing = true;
		int const radius = Techno_Type_Class()->SensorsSight;
		For_Each_Cell_In_Radius(Center_Coord().As_Cell(), radius, [this, add](Cell const & newcell) {
			CellClass * cellptr = &Map[newcell];
			if (add) {
				cellptr->Add_Sensor(House);
			}
			Cloak_Cell_Occupiers(cellptr);
			Redisplay_Hidden_Building(cellptr);
		});
	}
}


/// <summary>
/// Determines which firestorm wall shape this section should use.
/// The four cardinal neighbors are examined for other firestorm wall sections, so that the
/// wall can knit itself together into corners, tees and straight runs.
/// </summary>
/// <returns>Returns with the connection bits describing which neighbors are wall.</returns>
int BuildingClass::Get_Firestorm_Wall_Frame(void)
{
	unsigned frame = 0;
	CellClass * cellptr = &Map[Get_Coord()];
	for (int i = FACING_N; i < FACING_COUNT; i += FACING_90) {
		BuildingClass * building = cellptr->Adjacent_Cell((FacingType)i).Cell_Building();
		if (building != NULL && building->Class->IsFirestormWall) {
			if (!building->IsInLimbo && building->IsActive) {
				frame |= 1 << (i >> 1);
			}
		}
	}
	return(frame);
}


/// <summary>
/// Updates the state of this firestorm wall section.
/// The section picks the shape that matches its neighbors and whether the house has the
/// firestorm defense switched on. While the defense is active, anything sharing the wall's
/// cell -- or trying to move into one of the cells nearby -- is destroyed.
/// </summary>
void BuildingClass::Update_FS_Wall_State(void)
{
	bool active = false;

	if (!Class->IsFirestormWall) {
		return;
	}

	unsigned frame = Get_Firestorm_Wall_Frame();
	if (House->FirestormDefenseActivated) {
		frame += 32;
		active = true;
	} else {
		active = active;
	}

	CellClass * cellptr = &Map[Get_Coord()];
	if (frame != (unsigned)FirestormWallFrame) {
		FirestormWallFrame = frame;
		IsToDisplay = true;
		cellptr->Recalc_Attributes();
	}

	unsigned frame_mod_16 = frame % 16;
	if (!active || (frame_mod_16 == 10) || (frame_mod_16 == 5) || Anims[BANIM_SPECIAL_ONE] != NULL) {
		if (Anims[BANIM_SPECIAL_ONE] != NULL) {
			delete Anims[BANIM_SPECIAL_ONE];
			Anims[BANIM_SPECIAL_ONE] = NULL;
		}
	} else if (Rule->FirestormActiveAnim != NULL) {
		Anims[BANIM_SPECIAL_ONE] = AnimClass::Held(new AnimClass(Rule->FirestormActiveAnim, PositionCoord - Coord(CELL_LEPTON_W / 2, CELL_LEPTON_H / 2, 0), 1, 0, ShapeFlags_Type(SHAPE_WIN_REL|SHAPE_CENTER), -10), this);
		Anims[BANIM_SPECIAL_ONE]->IsFogged = IsFogged;
		Forget_Anim_Writes();
	}

	if (active) {
		ObjectClass * object = cellptr->Cell_Occupier();
		while (object != NULL) {
			if (object != this && object->Class_Of() != NULL && !object->Class_Of()->IsIgnoresFirestorm) {
				ObjectClass * next;
				switch ((RTTIType)object->RTTI) {
					case RTTI_UNIT:
					case RTTI_AIRCRAFT:
					case RTTI_INFANTRY:
						next = object->Next;
						Crossing_Firestorm(object, true);
						if (next != NULL) {
							object = next;
							continue;
						}
						break;
				}
			}
			object = object->Next;
		}

		Coord coord = cellptr->Cell_Coord();
		for (int x = -2; x < 3; x++) {
			for (int y = -2; y < 3; y++) {
				Cell cell = Cell(x, y);
				CellClass * cptr = &Map[cell + cellptr->CellID];
				if (cptr != cellptr) {
					ObjectClass * occupier = cptr->Cell_Occupier();
					while (occupier != NULL) {
						ObjectClass * next = occupier->Next;
						if (occupier->Is_Foot() && ((FootClass *)occupier)->Locomotion->Is_Moving_Here(coord) && !occupier->TClass->IsIgnoresFirestorm) {
							int damage = occupier->Strength;
							occupier->Take_Damage(damage, 0, Rule->C4Warhead, NULL, true, true);
						}
						occupier = next;
					}
				}
			}
		}
	}
}


/// <summary>
/// Handles an object caught in the firestorm wall.
/// The victim is destroyed outright and an appropriate flare is spawned, one flavor for
/// something caught in the air and another for something caught on the ground.
/// </summary>
/// <param name="do_damage">Should the object be destroyed, or only the flare shown?</param>
/// <returns>bool; Was the object caught by the firestorm?</returns>
bool BuildingClass::Crossing_Firestorm(ObjectClass * object, bool do_damage)
{
	if (object && object->Strength > 0) {
		if (do_damage) {
			object->Take_Damage(object->Strength, 0, Rule->FirestormWarhead, NULL, true, true);
		}
		if (object->HeightAGL > 100) {
			if (Rule->FirestormAirAnim != NULL) {
				new AnimClass(Rule->FirestormAirAnim, object->PositionCoord, 0, 1, ShapeFlags_Type(SHAPE_WIN_REL|SHAPE_CENTER), -10);
			}
		} else if (Rule->FirestormGroundAnim != NULL) {
			new AnimClass(Rule->FirestormGroundAnim, PositionCoord, 0, 1, ShapeFlags_Type(SHAPE_WIN_REL|SHAPE_CENTER), -10);
		}
		return(true);
	}
	return(false);
}


/// <summary>
/// Fetches the screen rectangle this building draws into.
/// The answer is remembered between calls, so that the render pass can ask for it as often
/// as it likes without paying for the coordinate conversion each time.
/// </summary>
/// <returns>Returns with the rectangle, in screen pixels, that the building occupies.</returns>
Rect BuildingClass::Get_Render_Rect(void)
{
	Coord render = Render_Coord();
	Point2D tac(TacticalMap->TacPixelX, TacticalMap->TacPixelY);
	Rect rect;

	if (render == LastRenderCoord && tac == LastRenderOffset) {
		rect = LastRenderRect;
	} else {
		Point2D pixel;
		TacticalMap->Coord_To_Pixel(render, pixel);
		rect = Class->Get_Draw_Rect() + pixel;
		LastRenderCoord = render;
		LastRenderOffset = tac;
		LastRenderRect = rect;
	}

	return(rect);
}


/// <summary>
/// Assigns the destination for this building.
/// A building cannot travel, so the destination serves as the rally point for whatever it
/// produces. Factories and construction yards remember it as their archive target as well.
/// A building that is busy deconstructing itself ignores the order entirely.
/// </summary>
void BuildingClass::Assign_Destination(AbstractClass * target, bool immediate)
{
	if (CurrentMission != MISSION_DECONSTRUCTION) {
		if (Is_Move_Override() || Class->IsConstructionYard) {
			ArchiveTarget = target;
		}
		BASECLASS::Assign_Destination(target, immediate);
	}
}


/// <summary>
/// Can this building be given a movement order even though it cannot move?
/// A factory, a cloning vat or a repair depot accepts a move order as a rally point for whatever
/// it produces or releases, so the cursor logic must offer the move action for it in spite of the
/// building being rooted in place.
/// </summary>
/// <returns>bool; Does a movement order to this building mean a rally point?</returns>
bool BuildingClass::Is_Move_Override(void) const
{
	// gamemd's BuildingClass::IsUnitFactory (0x455DA0) also counts Cloning=yes and UnitRepair=yes, not only a Factory key.
	if (Class->ToBuild != RTTI_UNITTYPE && Class->ToBuild != RTTI_INFANTRYTYPE && Class->ToBuild != RTTI_AIRCRAFTTYPE && !Class->IsCloning && !Class->IsCanUnitRepair) {
		return(false);
	}
	return(true);
}


/// <summary>
/// Finds the building that a unit stands on while it is still radio-linked to that building.
/// </summary>
/// <param name="unit">The object to test. Anything other than an RTTI_UNIT object gives NULL.</param>
/// <returns>Returns with the building that is the unit's first radio link and that holds the
/// unit's cell. Otherwise, NULL is returned.</returns>
BuildingClass const * Linked_Building_Underfoot(TechnoClass const * unit)
{
	if (unit == NULL || unit->RTTI != RTTI_UNIT || unit->Link_Count() == 0) {
		return(NULL);
	}
	TechnoClass const * linked = unit->Link(0);
	if (linked == NULL || linked->RTTI != RTTI_BUILDING) {
		return(NULL);
	}
	BuildingClass const * building = static_cast<BuildingClass const *>(linked);
	if (Map[unit->Get_Coord()].Cell_Building() != building) {
		return(NULL);
	}
	return(building);
}


/// <summary>
/// Whether the object is a vehicle that stands in the war factory it is still radio-linked to.
/// </summary>
bool Is_On_Own_Weapons_Factory(TechnoClass const * unit)
{
	BuildingClass const * factory = Linked_Building_Underfoot(unit);
	return(factory != NULL && factory->Class->IsWeaponsFactory);
}


/// <summary>
/// Finds the nearest repair facility that will take the object.
/// Only facilities belonging to the specified house and willing to accept the object over
/// the radio are considered, and only those close enough to be worth the trip.
/// </summary>
/// <param name="house">The house whose repair facilities are to be searched.</param>
/// <param name="obj">The object that wishes to be repaired.</param>
/// <returns>Returns with a pointer to the best repair facility found. Otherwise, NULL is
/// returned.</returns>
BuildingClass * Find_Unit_Repair_Facility(HouseClass * house, TechnoClass * obj)
{
	BuildingClass * best_bld = NULL;
	int best_dist = 0x7FFFFFFF;

	static int max_dist = int(CELL_LEPTON_DIAG * 20.0);

	for (int i = 0; i < UnitRepairFacilities.Count(); i++) {
		// The original sends a damaged tank to a naval yard, and it waits there for good. The Improved and the advanced computer player do not.
		if (house->Is_Improved_AI() && UnitRepairFacilities[i]->Class->IsNaval != obj->TClass->IsNaval && obj->TClass->MZone != MZONE_AMPHIBIOUS) {
			continue;
		}
		if (UnitRepairFacilities[i]->House == house && obj->Transmit_Message(RADIO_CAN_LOAD, UnitRepairFacilities[i]) != RADIO_STATIC) {
			int dist = (UnitRepairFacilities[i]->Get_Coord() - obj->Get_Coord()).Gamemd_Length();
			if (dist < best_dist && dist < max_dist) {
				best_dist = dist;
				best_bld = UnitRepairFacilities[i];
			}
		}
	}
	return(best_bld);
}


/// <summary>
/// Reserves the base area occupied by this building.
/// The computer player's base planner uses these reservations to keep its structures a
/// civilized distance apart and to know which cells lie inside the base perimeter. The
/// owning house's base rectangle is grown to take the new building in.
/// </summary>
/// <param name="skip_inner_cells">Should the base's inner cell list be left alone?</param>
void BuildingClass::Reserve_Base_Area(bool skip_inner_cells)
{
	int spacing = Rule->AIBaseSpacing;
	int width = 2 * spacing + Class->Width();
	int height = 2 * spacing + Class->Height();

	Cell top_left = PositionCoord.As_Cell() - Cell(spacing, spacing);

	for (int x = top_left.X; x < top_left.X + width; x++) {
		for (int y = top_left.Y; y < top_left.Y + height; y++) {
			Map[Cell(x, y)].OccupiedBy.Set(House);
		}
	}

	Rect & base_rect = House->Base.BaseAreaRect;
	if (base_rect.X == 0) {
		base_rect.X = top_left.X;
	}
	if (base_rect.Y == 0) {
		base_rect.Y = top_left.Y;
	}
	if (top_left.X < base_rect.X) {
		int old_x = base_rect.X;
		base_rect.X = top_left.X;
		base_rect.Width += old_x - top_left.X;
	}
	if (top_left.X + width > base_rect.Width + base_rect.X) {
		base_rect.Width = top_left.X - base_rect.X + width;
	}
	if (top_left.Y < base_rect.Y) {
		int old_y = base_rect.Y;
		base_rect.Y = top_left.Y;
		base_rect.Height += old_y - top_left.Y;
	}
	if (top_left.Y + height > base_rect.Height + base_rect.Y) {
		base_rect.Height = top_left.Y - base_rect.Y + height;
	}

	if (!skip_inner_cells) {
		for (int x = top_left.X - 1; x < top_left.X + width + 2; x++) {
			for (int y = top_left.Y - 1; y < top_left.Y + height + 2; y++) {
				Cell cell = Cell(x, y);
				int mask = Map[cell].Occupation_Mask(House);
				if (mask == (1 << FACING_COUNT) - 1) {
					House->Base.InnerCells.Delete(cell);
				} else if (mask > 0) {
					if (House->Base.InnerCells.ID(cell) == -1) {
						House->Base.InnerCells.Add(cell);
					}
				}
			}
		}
	}
}


/// <summary>
/// Releases the base area this building had reserved.
/// This routine is the counterpart of Reserve_Base_Area and is used when the building leaves
/// the map. The neighboring buildings re-reserve themselves afterwards, since they may well
/// still be claiming the cells that were just given up.
/// </summary>
void BuildingClass::Release_Base_Area(void)
{
	int spacing = Rule->AIBaseSpacing;
	int width = 2 * spacing + Class->Width();
	int height = 2 * spacing + Class->Height();

	Cell top_left = PositionCoord.As_Cell() - Cell(spacing, spacing);

	int x, y;

	for (x = top_left.X; x < top_left.X + width; x++) {
		for (y = top_left.Y; y < top_left.Y + height; y++) {
			Map[Cell(x, y)].OccupiedBy.Clear(House);
		}
	}

	for (x = top_left.X - spacing; x < top_left.X + width + spacing * 2; x++) {
		for (y = top_left.Y - spacing; y < top_left.Y + height + spacing * 2; y++) {
			BuildingClass * building = Map[Cell(x, y)].Cell_Building();
			if (building != NULL && building != this) {
				building->Reserve_Base_Area(true);
			}
		}
	}

	for (x = top_left.X - 1; x < top_left.X + width + 2; x++) {
		for (y = top_left.Y - 1; y < top_left.Y + height + 2; y++) {
			Cell cell = Cell(x, y);
			int mask = Map[cell].Occupation_Mask(House);
			if (mask == (1 << FACING_COUNT) - 1) {
				House->Base.InnerCells.Delete(cell);
			} else if (mask > 0) {
				if (House->Base.InnerCells.ID(cell) == -1) {
					House->Base.InnerCells.Add(cell);
				}
			} else {
				House->Base.InnerCells.Delete(cell);
				Map[cell].OccupiedBy.Clear(House);
			}
		}
	}
}


/// <summary>
/// Fetches this building's worth as an anti-aircraft defense.
/// The computer player uses this rating when deciding whether its base is adequately
/// defended against aircraft. Any upgrade plugged into the building can supply the rating
/// if the building itself does not.
/// </summary>
/// <returns>Returns with the anti-aircraft defense value, or zero if it defends against no
/// aircraft at all.</returns>
int BuildingClass::Anti_Air_Defense_Value(void)
{
	if (Class->AntiAirValue > 0) {
		return(Class->AntiAirValue);
	}

	for (int i = 0; i < BUILDING_UPGRADE_MAX; i++) {
		if (Upgrades[i] != NULL && Upgrades[i]->AntiAirValue > 0) {
			return(Upgrades[i]->AntiAirValue);
			break;
		}
	}

	return(0);
}


/// <summary>
/// Fetches this building's worth as an anti-armor defense.
/// The computer player uses this rating when deciding whether its base is adequately
/// defended against vehicles. Any upgrade plugged into the building can supply the rating
/// if the building itself does not.
/// </summary>
/// <returns>Returns with the anti-armor defense value, or zero if it defends against no
/// armor at all.</returns>
int BuildingClass::Anti_Armor_Defense_Value(void)
{
	if (Class->AntiArmorValue > 0) {
		return(Class->AntiArmorValue);
	}

	for (int i = 0; i < BUILDING_UPGRADE_MAX; i++) {
		if (Upgrades[i] != NULL && Upgrades[i]->AntiArmorValue > 0) {
			return(Upgrades[i]->AntiArmorValue);
		}
	}

	return(0);
}


/// <summary>
/// Fetches this building's worth as an anti-infantry defense.
/// The computer player uses this rating when deciding whether its base is adequately
/// defended against infantry. Any upgrade plugged into the building can supply the rating
/// if the building itself does not.
/// </summary>
/// <returns>Returns with the anti-infantry defense value, or zero if it defends against
/// no infantry at all.</returns>
int BuildingClass::Anti_Infantry_Defense_Value(void)
{
	if (Class->AntiInfantryValue > 0) {
		return(Class->AntiInfantryValue);
	}

	for (int i = 0; i < BUILDING_UPGRADE_MAX; i++) {
		if (Upgrades[i] != NULL && Upgrades[i]->AntiInfantryValue > 0) {
			return(Upgrades[i]->AntiInfantryValue);
		}
	}

	return(0);
}


/// <summary>
/// Registers this building with the radar tracking list.
/// The radar keeps a record of every cell a tracked building covers, so that the radar map
/// can resolve a click back to the building that owns that cell.
/// </summary>
void BuildingClass::Radar_Track(void)
{
	const FOUNDATION_LIST & list = Map.Get_Foundation(Class);
	for (int i = 0; i < list.Count(); i++) {
		Point2D pt = list[i] + RadarPos;
		Map.Radar_Track(this, pt);
	}
	IsRadarTracked = true;
}


/// <summary>
/// Removes this building from the radar tracking list.
/// Use this routine when the building is being removed from the map or is no longer to be
/// shown on the radar. Every cell of its foundation is untracked.
/// </summary>
void BuildingClass::Radar_Untrack(void)
{
	const FOUNDATION_LIST & list = Map.Get_Foundation(Class);
	for (int i = 0; i < list.Count(); i++) {
		Point2D pt = list[i] + RadarPos;
		Map.Radar_Untrack(this, pt);
	}
	IsRadarTracked = false;
}


/// <summary>
/// Plots this building onto the radar map.
/// Every cell of the building's foundation is drawn, so that a large structure shows up on
/// the radar with its true footprint.
/// </summary>
void BuildingClass::Plot_On_Radar(void) const
{
	const FOUNDATION_LIST & list = Map.Get_Foundation(Class);
	for (int i = 0; i < list.Count(); i++) {
		Point2D pt = list[i] + RadarPos;
		Map.Radar_Pixel(pt);
	}
}


/// <summary>
/// Fetches the radius of the ring this structure shows while selected: RadialIndicatorRadius (Ares) when set, fractions
/// included, else the wider radius of a supercharged gap generator, else the type's own range.
/// </summary>
/// <returns>Returns with the radius in cells, or 0 for no ring.</returns>
double BuildingClass::Radial_Indicator_Radius(void) const
{
	if (Class->RadialIndicatorRadius == 0.0 && Class->PsychicDetectionRadius <= 0 && Class->IsGapGenerator && IsGapSuperCharged) {
		return(Class->SuperGapRadiusInCells);
	}
	return(Class->Radial_Indicator_Range());
}


/// <summary>
/// Draws this structure's range ring in its house's colour while it is selected, as
/// BuildingClass::DrawRadialIndicator (0x456750) does, to the players Is_Radial_Indicator_Shown
/// names and only while the structure has power. A ConcentricRadialIndicator structure's ring
/// blinks, and a second ring grows out from the centre to meet it about every two seconds.
/// </summary>
void BuildingClass::Draw_Radial_Indicator(void) const
{
	double const range = Radial_Indicator_Radius();
	// gamemd tests the structure's own switch here, not its power supply (BuildingClass::DrawRadialIndicator, 0x456750).
	if (range <= 0 || !IsOn || !Is_Radial_Indicator_Shown()) {
		return;
	}

	RGBClass const color = House_Display_RGB(House);
	if (!Class->IsConcentricRadialIndicator) {
		TacticalMap->Draw_Range_Ring(Center_Coord(), range, color);
		return;
	}

	// The cycle counts 1024 steps of two milliseconds. The full ring shows for the first half, fading in from white over the first quarter.
	unsigned const step = (timeGetTime() >> 1) & 0x3FF;
	if ((step & 0x200) == 0) {
		RGBClass shown = color;
		if ((step & 0x100) == 0) {
			unsigned const toward_white = ~step & 0xFF;
			shown = RGBClass(
				(unsigned char)(color.Get_Red() + (((255 - color.Get_Red()) * toward_white) >> 8)),
				(unsigned char)(color.Get_Green() + (((255 - color.Get_Green()) * toward_white) >> 8)),
				(unsigned char)(color.Get_Blue() + (((255 - color.Get_Blue()) * toward_white) >> 8)));
		}
		TacticalMap->Draw_Range_Ring(Center_Coord(), range, shown);
	}

	int const pulse = (int)(((unsigned)Tactical::Radial_Ring_Radius(range) * step) >> 10);
	if (pulse > 32) {
		TacticalMap->Draw_Range_Ring_Pixels(Center_Coord(), pulse, color);
	}
}


/// <summary>
/// Does the local player see this structure's radial indicator? The owning player does. With [AudioVisual]
/// RadialIndicatorVisibility set (Phobos), so does an observer, and a player whose house the list allows as seen from
/// the structure's owner.
/// </summary>
bool BuildingClass::Is_Radial_Indicator_Shown(void) const
{
	if (House->Is_Player_Control()) {
		return(true);
	}
	if (!Rule->IsRadialIndicatorVisibilitySet || PlayerPtr == NULL) {
		return(false);
	}
	return(PlayerPtr->IsObserver || Phobos_House_Allowed(Rule->RadialIndicatorVisibility, House, PlayerPtr));
}


/// <summary>
/// Fetches the radius of the weapon range ring this defence shows while it is selected and the Show
/// defence range option is on. Like the radial indicator, the ring is drawn only for the owning
/// player and only while the structure has power. A type with a radial indicator draws its own ring
/// instead, and RadialIndicatorRadius=0 leaves the ring out. A weapon that only a superweapon fires
/// is no defence.
/// </summary>
/// <returns>Returns with the radius in cells, or 0 for no ring.</returns>
int BuildingClass::Defence_Range_Radius(void) const
{
	if (Class->IsHasRadialIndicator || !Options.ShowDefenceRange || Class->RadialIndicatorRadius < 0.0 || Class->IsEMPulseCannon) {
		return(0);
	}
	WeaponDataStruct const * weapon = Class->Get_Weapon(0);
	if (weapon == NULL || weapon->Weapon == NULL || !Is_Powered_On() || !House->Is_Player_Control()) {
		return(0);
	}
	return(weapon->Weapon->Range / CELL_LEPTON);
}


/// <summary>
/// Draws the weapon range ring of this defence in its house's colour.
/// </summary>
void BuildingClass::Draw_Defence_Range(void) const
{
	int const range = Defence_Range_Radius();
	if (range > 0) {
		TacticalMap->Draw_Range_Ring(Center_Coord(), range, House_Display_RGB(House));
	}
}


/// <summary>
/// Flashes the building to acknowledge that it was clicked on.
/// This routine is called by the sidebar and the tactical map when the player designates
/// this building as a target. The building refreshes its animation appearance as well, so
/// that any state tied to being the current target is picked up right away.
/// </summary>
/// <param name="count">The number of times the building should flash.</param>
void BuildingClass::Clicked_As_Target(int count)
{
	if (count) {
		IsToDisplay = true;
	}

	BASECLASS::Clicked_As_Target(count);

	Update_Anim_Appearance();
}


/// <summary>
/// Adjusts the brightness that this building is drawn with.
/// A building that is flashing has its lighting pushed away from the norm, so that the
/// flash reads against both bright and dark surroundings. The Iron Curtain pulse and then the
/// airstrike mark pulse scale the result (TechnoClass::GetEffectTintIntensity, 0x70E360).
/// </summary>
/// <param name="brightness">The brightness the building would otherwise be drawn with.</param>
/// <returns>Returns with the brightness to actually draw the building with.</returns>
int BuildingClass::Apparent_Brightness(int brightness) const
{
	if ((FlashCount & 2) == 2) {
		brightness = (brightness > 1500 ? brightness - 500 : brightness + 500);
	}
	return(Airstrike_Tint_Brightness(Iron_Curtain_Brightness(brightness)));
}


/// <summary>
/// Should this building show up on the radar map?
/// This routine is used by the radar drawing code. A building that is known only through
/// a sensor rather than by sight is still reported as visible, but the caller is told so
/// that it can be plotted differently.
/// </summary>
/// <param name="detected">Set to DETECTED_CLOAKED when the building is merely sensed.</param>
/// <returns>bool; Should the building be plotted on the radar?</returns>
bool BuildingClass::Is_Radar_Visible(DetectedType & detected) const
{
	if (!Class->IsInvisible) {
		// Gamemd's BuildingClass::IsRadarVisible (0x457020) refuses an object in limbo before its visibility tests.
		if (IsInLimbo) {
			return(false);
		}
		if (House->Is_Player_Control() && !Is_Watching_Match()) {
			return(DiscoveredBy[PlayerPtr]);
		}

		// Gamemd's BuildingClass::IsRadarVisible (0x457020) rejects a centre cell outside the usable area (0x578460) here.
		if (!Map.In_Local_Radar(Center_Coord())) {
			return(false);
		}

		int height = Class->Height() * CELL_LEPTON_H - CELL_LEPTON;
		int width = Class->Width() * CELL_LEPTON_W - CELL_LEPTON;
		bool shrouded = Map.Is_Shrouded(PositionCoord) && Map.Is_Shrouded(PositionCoord + Coord(width, height)) && MainWindow;

		if (Cloak != CLOAKED && !Is_Faded_Out() && !IsFogged && !shrouded) {
			return(true);
		}
		if (!Is_Sensed_By_Player()) {
			return(false);
		}
		if (!View_House()->Shares_View_With(House) && !IsFogged && !shrouded) {
			detected = DETECTED_CLOAKED;
		}
		return(true);
	}
	return(false);
}


// Every copy of a network game must shroud the same houses, so the test is the house's own view, not the local player.
static void Reshroud_Spied_Map(HouseClass * house)
{
	if (house->Is_Player_View()) {
		Map.Shroud_The_Map(house);
	} else {
		house->IsVisionary = false;
	}
}


static void Speak_Stolen_Tech(bool victim, bool spy)
{
	if (victim) {
		Speak_Eva("EVA_TechnologyStolen");
	}
	if (spy) {
		Speak_Eva("EVA_BuildingInfiltrated");
		Speak_Eva("EVA_NewTechnologyAcquired");
	}
}


/// <summary>
/// Applies the SpyEffect keys of this structure's type to the house that infiltrated it and to its owner.
/// </summary>
/// <param name="house">The house that infiltrated the structure.</param>
/// <param name="victim">Does the structure's owner hear the lines?</param>
/// <param name="spy">Does the infiltrating house hear the lines?</param>
void BuildingClass::Custom_Spy_Effect(HouseClass * house, bool victim, bool spy)
{
	bool spoke = false;

	if (Class->IsSpyResetRadar && !House->IsSpySatActive) {
		Reshroud_Spied_Map(House);
		if (victim) Speak_Eva("EVA_RadarSabotaged");
		if (spy) Speak_Eva("EVA_BuildingInfRadarSabotaged");
		spoke = true;
	}

	if (Class->SpyPowerOutage > 0) {
		House->PowerBlackout = Class->SpyPowerOutage;
		House->IsPowerBlackout = true;
		House->RecalcPower = true;
		if (victim) {
			Speak_Eva("EVA_PowerSabotaged");
		} else if (spy) {
			Speak_Eva("EVA_BuildingInfiltrated");
			Speak_Eva("EVA_EnemyBasePoweredDown");
		}
		spoke = true;
	}

	int const stolen = ObjectKeyRules::Spy_Money_Taken(House->Available_Money(), Class->SpyStolenMoneyPercentage, Class->SpyStolenMoneyAmount);
	if (stolen > 0) {
		House->Spend_Money(stolen);
		house->Earn_Money(stolen);
		Note_Income(-stolen);
		if (victim) Speak_Eva("EVA_CashStolen");
		if (spy) Speak_Eva("EVA_BuildingInfCashStolen");
		spoke = true;
	}

	if (Class->IsSpyResetSuperweapons) {
		SuperWeaponType const weapons[2] = {Class->SuperWeapon, Class->SuperWeapon2};
		for (SuperWeaponType weapon : weapons) {
			if (weapon != SUPER_NONE && weapon < House->SuperWeapon.Count()) {
				SuperClass * super = House->SuperWeapon[weapon];
				if (super != NULL) {
					super->Reset();
				}
			}
		}
	}

	// A sabotaged structure carries a charge as a C4 plant gives it, with no planter to credit; one already set keeps its timer.
	if (Class->SpySabotageDelay != 0 && !IsC4Applied && Mission != MISSION_DECONSTRUCTION && !Is_Iron_Curtained()) {
		int const frames = Class->SpySabotageDelay > 0 ? Class->SpySabotageDelay : (int)(Rule->C4Delay * TICKS_PER_MINUTE);
		IsGoingToBlow = true;
		IsC4Applied = true;
		Clicked_As_Target(frames / 2);
		CountDown = frames;
		Set_Ref(this, WhomToRepay, NULL);
	}

	// SpyEffect.SuperWeapon (Ares): the spy's house gains one charged shot of the super weapon, as a crate gives, or with
	// SpyEffect.SuperWeaponPermanent a lasting one that charges from empty, as a full-special trigger gives.
	if (Class->SpySuperWeapon != SUPER_NONE && Class->SpySuperWeapon < house->SuperWeapon.Count()) {
		SuperClass * super = house->SuperWeapon[Class->SpySuperWeapon];
		if (Class->IsSpySuperWeaponPermanent) {
			super->Enable(false, false);
			super->NeedsBuilding = false;
		} else {
			super->Enable(true, false);
		}
		if (house == PlayerPtr) {
			house->Add_Super_Cameo(Class->SpySuperWeapon);
		}
	}

	// SpyEffect.VictimSuperWeapon and SpyEffect.InfiltratorSuperWeapon (Phobos) go off at the structure at once.
	Cell const center = Center_Coord().As_Cell();
	if (Class->PhobosKeys.SpyVictimSuperWeapon != SUPER_NONE) {
		House->SuperWeapon[Class->PhobosKeys.SpyVictimSuperWeapon]->Launch_And_Keep_Charge(center, House == PlayerPtr);
	}
	if (Class->PhobosKeys.SpyInfiltratorSuperWeapon != SUPER_NONE) {
		house->SuperWeapon[Class->PhobosKeys.SpyInfiltratorSuperWeapon]->Launch_And_Keep_Charge(center, house == PlayerPtr);
	}

	if (Class->IsSpyRevealRadar && Class->IsRadar) {
		RadarRevealedTo.Set(house);
		House->Update_Units_Revealed_To();
	}

	if (!Class->SpyStolenTechIndex.empty()) {
		house->StolenTechs |= ObjectKeyRules::Stolen_Tech_Mask(Class->SpyStolenTechIndex);
		house->IsRecalcNeeded = true;
		Speak_Stolen_Tech(victim, spy);
		spoke = true;
	}

	if (Class->IsSpyUndoReverseEngineer && !House->ReversedTypes.empty()) {
		House->ReversedTypes.clear();
		House->IsRecalcNeeded = true;
		House->Production_Status_Changed();
	}

	if (Class->IsSpyInfantryVeterancy) {
		house->IsBarracksInfiltrated = true;
		house->IsRecalcNeeded = true;
	}
	if (Class->IsSpyVehicleVeterancy) {
		house->IsWarFactoryInfiltrated = true;
		house->IsRecalcNeeded = true;
	}
	if (Class->IsSpyNavalVeterancy) {
		house->IsNavalSpied = true;
	}
	if (Class->IsSpyAircraftVeterancy) {
		house->IsAircraftSpied = true;
	}
	if (Class->IsSpyBuildingVeterancy) {
		house->IsBuildingSpied = true;
	}

	if (!spoke && (victim || spy)) {
		Speak_Eva("EVA_BuildingInfiltrated");
	}
}


/// <summary>
/// Tells whether an object with RadarJamRadius (Ares), an enemy unless RadarJamHouses says otherwise, is close enough to jam it. A jammed
/// radar or spy satellite structure stays on but gives its owner no radar or map.
/// </summary>
bool BuildingClass::Is_Radar_Jammed(void) const
{
	if (!TechnoTypeClass::RadarJammersExist) {
		return(false);
	}
	Coord const where = Center_Coord();
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass const * const jammer = Technos[index];
		if (jammer->TClass->RadarJamRadius > 0 && jammer->IsActive && !jammer->IsInLimbo && Jams_Radar(*jammer, *this)
			&& (jammer->Center_Coord() - where).Gamemd_Length() <= jammer->TClass->RadarJamRadius * CELL_LEPTON_W) {
			return(true);
		}
	}
	return(false);
}


/// <summary>
/// Records that a spy has infiltrated this building.
/// This routine is called when a spy makes it inside. The spy's country is recorded, so every
/// house of that country sees the building's spied view, and the house is handed whatever
/// intelligence this building type is worth -- radar coverage and power plant readings.
/// </summary>
/// <param name="house">The house that has gained the intelligence.</param>
void BuildingClass::Spied_By(HouseClass * house)
{
	if (house == NULL || house == House) {
		return;
	}
	SpiedBy.Set(house);
	AUTOTEST_LOG("spied %s of %s by %s, frame %d\n", Class->Name(), House->Class->Name(), house->Class->Name(), Frame);

	// The owner hears what was lost and the spy's house what was gained.
	bool victim = House->Is_Player_Control();
	bool spy = house->Is_Player_Control();

	// Gamemd (Infiltrated_By, 0x45722F) raises the event only when a player is involved, and its lines play only when it is created.
	if (!((victim || spy) && Submit_Radar_Event(RADAREVENT_INFILTRATED, Center_Coord().As_Cell()))) {
		victim = false;
		spy = false;
	}

	// SpyEffect.Custom replaces the stock effect of the structure with the effects its keys list.
	if (Class->IsSpyEffectCustom) {
		Custom_Spy_Effect(house, victim, spy);
		Mark(MARK_CHANGE);
		return;
	}

	/*
	 * Each kind of structure gives up one thing, tested in this order, as gamemd's FUN_004571E0
	 * does.
	 */
	if (Class->IsRadar) {
		if (!House->IsSpySatActive) {
			// A human owner's map is shrouded again; for a computer owner only the visionary flag is cleared. gamemd's HouseClass::ReshroudMap
			// shrouds only the local player's map, so here every copy of a network game shrouds the same human house's map.
			Reshroud_Spied_Map(House);
			if (victim) Speak_Eva("EVA_RadarSabotaged");
			if (spy) Speak_Eva("EVA_BuildingInfRadarSabotaged");
		}
	} else if (Class->Power > 0) {
		/*
		 * gamemd's HouseClass::CreatePowerOutage restarts the owner's blackout for the duration even
		 * when that is 0, which ends a blackout already running.
		 */
		House->Start_Power_Blackout(Rule->SpyPowerBlackout);
		if (victim) {
			Speak_Eva("EVA_PowerSabotaged");
		} else if (spy) {
			Speak_Eva("EVA_BuildingInfiltrated");
			Speak_Eva("EVA_EnemyBasePoweredDown");
		}
	} else if (Rule->BuildTech.Is_In_List(Class)) {
		if (Class->AIBasePlanningSide == 0) {
			house->IsSide0TechStolen = true;
		} else if (Class->AIBasePlanningSide == 1) {
			house->IsSide1TechStolen = true;
		} else {
			house->IsSide2TechStolen = true;
		}
		house->IsRecalcNeeded = true;
		Speak_Stolen_Tech(victim, spy);
	} else if (Class->SuperWeapon != SUPER_NONE) {
		if (Class->SuperWeapon < House->SuperWeapon.Count()) {
			SuperClass * super = House->SuperWeapon[Class->SuperWeapon];
			if (super != NULL) {
				super->Reset();
			}
		}
		if (victim || spy) {
			Speak_Eva("EVA_BuildingInfiltrated");
		}
	} else if (Class->Capacity > 0) {
		int amount = (int)(House->Available_Money() * Rule->SpyMoneyStealPercent);
		if (amount > 0) {
			House->Spend_Money(amount);
			house->Earn_Money(amount);
			Note_Income(-amount);
		}
		if (victim) Speak_Eva("EVA_CashStolen");
		if (spy) Speak_Eva("EVA_BuildingInfCashStolen");
	} else if (Class->ToBuild == RTTI_UNITTYPE) {
		house->IsWarFactoryInfiltrated = true;
		house->IsRecalcNeeded = true;
		Speak_Stolen_Tech(victim, spy);
	} else if (Class->ToBuild == RTTI_INFANTRYTYPE) {
		house->IsBarracksInfiltrated = true;
		house->IsRecalcNeeded = true;
		Speak_Stolen_Tech(victim, spy);
	}
	Mark(MARK_CHANGE);
}


/// <summary>
/// Fetches the house the structure was created for.
/// </summary>
/// <returns>Returns with the house, or NULL when it had none.</returns>
HouseClass * BuildingClass::Initial_Owner(void) const
{
	return(InitialOwnerID >= 0 && InitialOwnerID < Houses.Count() ? Houses[InitialOwnerID] : NULL);
}


/// <summary>
/// Whether the structure's first owner was a MultiplayPassive country, which makes it a tech structure (Ares).
/// </summary>
bool BuildingClass::Is_Tech_Structure(void) const
{
	HouseClass const * first = Initial_Owner();
	return(first != NULL && first->Class != NULL && first->Class->IsMultiplayPassive);
}


/// <summary>
/// Tells whether an engineer of an enemy may capture the structure now, and the rule that stops it. The pointer, the engineer that
/// arrives and the computer players all ask here.
/// </summary>
/// <returns>CAPTURE when one engineer is enough at the strength the structure has. Any other rule means that the engineer damages it.</returns>
EngineerRules::RuleType BuildingClass::Engineer_Rule(void) const
{
	using EngineerRules::RuleType;

	RuleType const rule = EngineerRules::Rule_Of_Match(Session.Type == GAME_NORMAL, Session.Options.CrapEngineers, Rule->EngineerCaptureLevel, Rule->EngineerDamage);
	bool is_exempt = false;
	if (rule == RuleType::CAPTURE_LEVEL) {
		// A deployed vehicle is taken as a vehicle is, whatever its strength.
		is_exempt = (Rule->IsEngineerAlwaysCaptureTech && Is_Tech_Structure()) || Considered_Vehicle();
	} else if (rule == RuleType::CONDITION_RED) {
		is_exempt = House->Class->HeapID == HouseTypeClass::From_Name("Neutral");
	}
	return(!is_exempt && EngineerRules::Is_Too_Sound(rule, HealthRatio, Rule->EngineerCaptureLevel, Rule->ConditionRed) ? rule : RuleType::CAPTURE);
}


/// <summary>
/// Returns the strength an engineer takes off the structure when Engineer_Rule does not let it capture.
/// </summary>
int BuildingClass::Engineer_Damage(void) const
{
	return(EngineerRules::Damage_Dealt(Engineer_Rule(), Strength, Class->MaxStrength, Rule->EngineerDamage, Rule->ConditionRed));
}


/// <summary>
/// Returns how many engineers it takes to capture the structure at the strength it has, or 0 when engineers alone cannot.
/// </summary>
int BuildingClass::Engineers_To_Capture(void) const
{
	return(EngineerRules::Engineers_Needed(Engineer_Rule(), Strength, Class->MaxStrength, Rule->EngineerCaptureLevel, Rule->EngineerDamage, Rule->ConditionRed));
}


/// <summary>
/// Sells this building along with everything plugged into it.
/// Every upgrade is refunded and removed before the building itself is sold back, so the
/// owner is not shortchanged for the plugs he paid for.
/// </summary>
void BuildingClass::Sell_All_Upgrades(void)
{
	char level = UpgradeLevel;
	while (level > 0) {
		int cost = Upgrades[level - 1]->Cost_Of(House);
		House->Refund_Money(cost);
		Remove_Upgrade();
		House->RecalcPower = true;
		House->RecalcRadar = true;
		Adjust_House_Power(House);
		level = UpgradeLevel;
	}
	Sell_Back(true);
}


/// <summary>
/// Fetches the extra damage this building deals when it is destroyed.
/// Any tiberium sitting in the building's storage adds to the blast, which is why a full
/// refinery makes such a spectacular wreck.
/// </summary>
/// <returns>Returns with the collateral damage to inflict on the surroundings.</returns>
int BuildingClass::Get_Collateral_Damage(void) const
{
	int damage = 0;

	if (Storage.Get_Total_Amount() > 0) {
		for (int i = 0; i < Tiberiums.Count(); i++) {
			damage += Storage.Get_Amount(i) * Tiberiums[i]->Power;
		}
	}
	damage += BASECLASS::Get_Collateral_Damage();

	return(damage);
}


/// <summary>
/// Is this building really a vehicle that happens to be deployed?
/// A building that can undeploy back into a unit and covers a single cell is counted as a
/// vehicle rather than as a structure (BuildingClass::IsStrange, 0x457620). A larger deployed
/// building such as a construction yard or a mod's Stalin's Fist stays a structure, so it can
/// be repaired and targeted like one.
/// </summary>
/// <returns>bool; Should this building be treated as a vehicle?</returns>
bool BuildingClass::Considered_Vehicle(void) const
{
	return(Class->Is_Single_Cell_Vehicle());
}


/// <summary>
/// Does this building extend the base space its owner places new structures in?
/// A building whose type sets AIBaseNormal (Ares) follows it. Any other extends the space unless it is considered a
/// vehicle or is the deployed form of a miner.
/// </summary>
bool BuildingClass::Extends_Base_Area(void) const
{
	if (Class->AIBaseNormal >= 0) {
		return(Class->AIBaseNormal != 0);
	}
	if (Class->UndeploysInto != NULL && Class->IsResourceGatherer) {
		return(false);
	}
	return(!Considered_Vehicle());
}


/// <summary>
/// Fetches the super weapon that this building grants.
/// A super weapon that names an auxiliary building is only granted while the owner
/// actually has one of those buildings standing.
/// </summary>
/// <returns>Returns with the super weapon granted, or SUPER_NONE if there is none.</returns>
SuperWeaponType BuildingClass::Fetch_Super_Weapon(void) const
{
	if (Class->SuperWeapon != SUPER_NONE) {
		BuildingTypeClass const * aux = SuperWeapons[Class->SuperWeapon]->Class->AuxBuilding;
		if (aux != NULL && House->ABQuantity.Value(aux->HeapID) == 0) {
			return(SUPER_NONE);
		}
	}
	return(Class->SuperWeapon);
}


/// <summary>
/// Fetches the second super weapon that this building grants.
/// A super weapon that names an auxiliary building is only granted while the owner
/// actually has one of those buildings standing.
/// </summary>
/// <returns>Returns with the super weapon granted, or SUPER_NONE if there is none.</returns>
SuperWeaponType BuildingClass::Fetch_Super_Weapon2(void) const
{
	if (Class->SuperWeapon2 != SUPER_NONE) {
		BuildingTypeClass const * aux = SuperWeapons[Class->SuperWeapon2]->Class->AuxBuilding;
		if (aux != NULL && House->ABQuantity.Value(aux->HeapID) == 0) {
			return(SUPER_NONE);
		}
	}
	return(Class->SuperWeapon2);
}


/// <summary>
/// Does this building grant the superweapon right now? SuperWeapon=, SuperWeapon2= and SuperWeapons= all count, and a
/// weapon that names an auxiliary building is only granted while the owner has one.
/// </summary>
bool BuildingClass::Grants_Super_Weapon(int super) const
{
	if (!Class->Grants_Super_Weapon(super)) {
		return(false);
	}
	BuildingTypeClass const * aux = SuperWeapons[super]->Class->AuxBuilding;
	return(aux == NULL || House->ABQuantity.Value(aux->HeapID) != 0);
}


/// <summary>
/// Fetches the first superweapon this building grants, in the order SuperWeapon=, SuperWeapon2=, SuperWeapons=.
/// It decides which announcement plays when the building is placed.
/// </summary>
/// <returns>Returns with the superweapon, or SUPER_NONE if the building grants none.</returns>
SuperWeaponType BuildingClass::Fetch_First_Super_Weapon(void) const
{
	if (Fetch_Super_Weapon() != SUPER_NONE) {
		return(Fetch_Super_Weapon());
	}
	if (Fetch_Super_Weapon2() != SUPER_NONE) {
		return(Fetch_Super_Weapon2());
	}
	for (int index = 0; index < Class->SuperWeaponList.Count(); index++) {
		if (Grants_Super_Weapon(Class->SuperWeaponList[index])) {
			return((SuperWeaponType)Class->SuperWeaponList[index]);
		}
	}
	return(SUPER_NONE);
}


/// <summary>
/// Scatters any infantry that were heading into this building.
/// This routine is used when the building can no longer take the infantry that were on
/// their way to it, so that they do not gather on its doorstep.
/// </summary>
void BuildingClass::Scatter_Incoming_Infantry(void) const
{
	for (int i = 0; i < Infantry.Count(); i++) {
		InfantryClass * infantry = Infantry[i];
		BuildingClass * building = Map[infantry->Destination_Coord()].Cell_Building();
		if (infantry->IsActive && building != NULL && building == this) {
			if (infantry->NavCom == NULL || infantry->NavCom == building) {
				infantry->Scatter(COORD_NONE, true, true);
			}
		}
	}
}


/// <summary>
/// Can this building cloak itself at this time?
/// A building will not bother cloaking while an enemy detector is standing alongside it,
/// since it would only be revealed again straight away.
/// </summary>
/// <returns>bool; May the building cloak now?</returns>
bool BuildingClass::Is_Ready_To_Cloak(void) const
{
	if (BASECLASS::Is_Ready_To_Cloak()) {
		Cell cell = PositionCell;
		int width = Class->Width();
		int height = Class->Height();
		for (int x = -1; x <= width; x++) {
			for (int y = -1; y <= height; y++) {
				TechnoClass * tech = Map[cell + Cell(x, y)].Cell_Techno();
				if (tech == (TechnoClass *)this) {
					tech = Map[cell + Cell(x, y)].Cell_Infantry();
				}
				if (tech != NULL && !tech->House->Is_Ally(this)) {
					if (tech->TClass->IsScanner) {
						return(false);
					}
				}
			}
		}
		return(true);
	}
	return(false);
}


/// <summary>
/// Should this cloaked building reveal itself?
/// On top of the usual reasons a cloaked object decloaks, a building is given away by an
/// enemy detector standing alongside it.
/// </summary>
/// <returns>bool; Should the building drop its cloak?</returns>
bool BuildingClass::Should_Uncloak(void) const
{
	if (!BASECLASS::Should_Uncloak()) {
		Cell cell = PositionCell;
		int width = Class->Width();
		int height = Class->Height();
		for (int x = -1; x <= width; x++) {
			for (int y = -1; y <= height; y++) {
				TechnoClass * tech = Map[cell + Cell(x, y)].Cell_Techno();
				if (tech == (TechnoClass *)this) {
					tech = Map[cell + Cell(x, y)].Cell_Infantry();
				}
				if (tech != NULL && !tech->House->Is_Ally(this)) {
					if (tech->TClass->IsScanner) {
						return(true);
					}
				}
			}
		}
		return(false);
	}
	return(true);
}


/// <summary>
/// Should this building be handed over to the fog of war?
/// A building only fogs once every cell it occupies has been fogged. One that is still
/// partly in view is left alone.
/// </summary>
/// <returns>bool; Is the building completely fogged over?</returns>
bool BuildingClass::Should_Fog(void) const
{
	Cell cell = PositionCell;
	Cell const * occupy = Class->Occupy_List();
	while (*occupy != REFRESH_EOL) {
		if (!Map[*occupy + cell].IsFogged) {
			return(false);
		}
		occupy++;
	}
	return(true);
}


/// <summary>
/// Hands this building over to the fog of war.
/// A fogged stand-in is created and attached to every cell of the building's footprint so
/// that the shrouded map still shows the building after the real object has passed out of
/// view. The building is deselected as part of the process.
/// </summary>
/// <param name="fogged_objects">The fogged object list the caller is building up for the
/// cell below. May be NULL.</param>
/// <param name="cellptr">The cell whose list is supplied above. May be NULL.</param>
/// <param name="fade">Should the fogged stand-in be drawn?</param>
void BuildingClass::Make_Fogged(DynamicVectorClass<FoggedObjectClass *> * fogged_objects, CellClass * cellptr, bool fade)
{
	Cell const * occupy = Class->Occupy_List();

	Unselect();
	FoggedObjectClass * fogged_object = new FoggedObjectClass(this, fade);

	Cell cell = PositionCell;
	while (*occupy != REFRESH_EOL) {
		CellClass * cptr = &Map[cell + *occupy];
		if (cellptr != NULL && cptr == cellptr) {
			fogged_objects->Add(fogged_object);
		} else {
			DynamicVectorClass<FoggedObjectClass *> * new_fogged_objects = cptr->FoggedObjects;
			if (new_fogged_objects != NULL) {
				new_fogged_objects->Add(fogged_object);
			} else {
				cptr->FoggedObjects = new DynamicVectorClass<FoggedObjectClass *>;
				cptr->FoggedObjects->Resize(1);
				cptr->FoggedObjects->Set_Growth_Step(1);
				cptr->FoggedObjects->Add(fogged_object);
			}
		}
		occupy++;
	}
}


/// <summary>
/// Builds the transformation matrix for this building's voxel barrel.
/// This routine is used by the voxel draw code to place the barrel. The pivot offsets and
/// the scale come from the building type, while the rotation and pitch track the turret
/// as it aims.
/// </summary>
/// <returns>Returns with the matrix that positions the barrel on the building.</returns>
Matrix3D BuildingClass::Get_Barrel_Matrix(void) const
{
	Matrix3D matrix;
	matrix.Make_Identity();

	matrix.Translate_X(Class->VoxelBarrelOffsetToBuildingPivotPoint.X);
	matrix.Translate_Y(Class->VoxelBarrelOffsetToBuildingPivotPoint.Y);
	matrix.Translate_Z(Class->VoxelBarrelOffsetToBuildingPivotPoint.Z);

	matrix.Rotate_Z(PrimaryFacing.Current().As_Radian32());

	matrix.Translate_X(Class->VoxelBarrelOffsetToRotatePivotPoint.X);
	matrix.Translate_Y(Class->VoxelBarrelOffsetToRotatePivotPoint.Y);
	matrix.Translate_Z(Class->VoxelBarrelOffsetToRotatePivotPoint.Z);

	matrix.Rotate_Y(-(BarrelPitch.Current().As_Radian32()));

	matrix.Translate_X(Class->VoxelBarrelOffsetToPitchPivotPoint.X);
	matrix.Translate_Y(Class->VoxelBarrelOffsetToPitchPivotPoint.Y);
	matrix.Translate_Z(Class->VoxelBarrelOffsetToPitchPivotPoint.Z);

	float scale = Class->VoxelBarrelScale;
	matrix.Scale_X(scale);
	matrix.Scale_Y(scale);
	matrix.Scale_Z(scale);

	return(matrix);
}


/// <summary>
/// Starts this building's turret charging up.
/// A building with a charge up weapon plays its turret animation while the charge builds,
/// which is what warns everyone nearby that the obelisk is about to fire. The request is
/// ignored if the turret is already charged.
/// </summary>
void BuildingClass::Charge_Turret(void)
{
	if (!IsCharged) {
		Begin_Anim(BANIM_TURRET, Is_Damaged_Art());
		BuildingStage.Set_Stage(Anims[BANIM_TURRET]->Class->Start);
		Set_Turret_Frame();
		IsCharging = true;
		if (Class->IsTurretAnimExclusive) {
			End_Anim(BANIM_ACTIVE_TWO);
		}
	}
}


/// <summary>
/// Dumps whatever charge this building's turret was holding.
/// This routine is called once the charged weapon has fired, or when the charge up must
/// be abandoned. Buildings whose turret animation locks out the active animation have
/// that animation started up again here.
/// </summary>
void BuildingClass::Discharge_Turret(void)
{
	IsCharging = false;
	IsCharged = false;
	BuildingStage.Set_Stage(0);
	BuildingStage.Set_Rate(0);
	if (Class->IsTurretAnimExclusive) {
		End_Anim(BANIM_TURRET);
		Begin_Anim(BANIM_ACTIVE_TWO, Is_Damaged_Art());
	} else {
		Set_Turret_Frame();
	}
}


ClassID BuildingClass::Class_ID(void) const
{
	return(ClassID_BuildingClass);
}


/// <summary>
/// Determines what kind of object this is.
/// </summary>
/// <returns>Returns with RTTI_BUILDING.</returns>
RTTIType BuildingClass::Fetch_RTTI(void) const
{
	return(RTTI_BUILDING);
}


/// <summary>
/// Fetches the displayable name of this building.
/// </summary>
/// <returns>Returns with a pointer to the human readable name of this building.</returns>
char const * BuildingClass::Full_Name(void) const
{
	return(Class->Full_Name());
}


/// <summary>
/// Fetches the type class this building was created from.
/// </summary>
/// <returns>Returns with a pointer to the building type class that holds this building's
/// static data.</returns>
ObjectTypeClass const * BuildingClass::Class_Of(void) const
{
	return(Class);
}


/// <summary>
/// Fetches the coordinate that this building is rendered about.
/// The drawing code works from the upper left corner of the building's footprint rather
/// than from the center of its cell, so the position is shifted back by half a cell.
/// </summary>
/// <returns>Returns with the coordinate to render this building at.</returns>
Coord BuildingClass::Render_Coord(void) const
{
	return(PositionCoord - Coord(CELL_LEPTON/2,CELL_LEPTON/2,0));
}


/// <summary>
/// The Iron Curtain also defuses any demolition charge set on the structure, as
/// BuildingClass::IronCurtain (0x457C90) does.
/// </summary>
void BuildingClass::Iron_Curtain(int duration, HouseClass * source, bool force_shield)
{
	if (Is_Immune_To_Iron_Curtain(force_shield)) {
		return;
	}
	if (IsGoingToBlow) {
		IsGoingToBlow = false;
		IsC4Applied = false;
		Set_Ref(this, WhomToRepay, NULL);
		CountDown = 0;
	}
	TechnoClass::Iron_Curtain(duration, source, force_shield);
}


/// <summary>
/// Starts this structure charging for a shot or a support beam (FUN_004504F0): it waits
/// DelayedFireDelay frames, its ActiveAnim gives way to its SpecialAnim for the charge, and
/// when the SpecialAnim has run its course the ActiveAnim comes back.
/// </summary>
/// <param name="stage">What the structure does when the delay is over.</param>
/// <param name="extra_delay">Frames added to the delay, which an Ares prism network uses to stagger its members.</param>
void BuildingClass::Start_Delayed_Fire(PrismStageType stage, int extra_delay)
{
	PrismStage = stage;
	PrismDelay = Class->DelayedFireDelay + extra_delay;
	End_Anim(BANIM_ACTIVE_ONE);
	Begin_Anim(BANIM_SPECIAL_ONE, Is_Damaged_Art());
}


/// <summary>
/// Readies a shot of a structure whose weapon waits for its charge animation
/// (BuildingClass::Mission_Attack, 0x44ACF0), a Tesla coil or a prism tower. While fewer than
/// PrismSupportMax towers support a prism tower, the nearest of its owner's other prism towers
/// within its secondary weapon's range that are rested, not charging, not drained and not
/// attacking is recruited to beam it after its DelayedFireDelay; one tower is recruited per call.
/// Once none is left, this structure charges for its own DelayedFireDelay and then fires.
/// </summary>
/// <param name="weapon">The weapon to fire when the charge is over.</param>
/// <returns>bool; Was a supporting tower recruited?</returns>
bool BuildingClass::Prism_Charge(int weapon)
{
	if (Class == Rule->PrismType && SupportingPrisms < Rule->PrismSupportMax) {
		BuildingClass * best = NULL;
		int bestdist = INT_MAX;
		int const range = Weapon_Range(1);
		for (int index = 0; index < Buildings.Count(); index++) {
			BuildingClass * other = Buildings[index];
			if (other == this || other->House != House || other->Class != Rule->PrismType || !other->IsActive) continue;
			if (other->Arm > 0 || other->PrismDelay != 0 || other->DrainingMe != NULL || other->Mission == MISSION_ATTACK) continue;

			// The tower's distance is the straight line between the two positions, without a building's radius taken off (0x44B3E4).
			double const dx = (double)(PositionCoord.X - other->PositionCoord.X);
			double const dy = (double)(PositionCoord.Y - other->PositionCoord.Y);
			double const dz = (double)(PositionCoord.Z - other->PositionCoord.Z);
			int const dist = (int)Sim_Sqrt(dx * dx + dy * dy + dz * dz);
			if (dist <= range && (best == NULL || dist < bestdist)) {
				bestdist = dist;
				best = other;
			}
		}
		if (best != NULL) {
			SupportingPrisms++;
			best->PrismTargetCoord = Turret_Coord(0);
			best->Start_Delayed_Fire(PRISM_SLAVE);
			DebugString("Prism: tower at %d,%d supports the one at %d,%d (%d supporting)\n", best->Get_Cell().X, best->Get_Cell().Y, Get_Cell().X, Get_Cell().Y, SupportingPrisms);
			return(true);
		}
	}

	// The weapon to fire is kept in the target coordinate, which only a supporting tower uses.
	PrismTargetCoord = Coord(weapon, 0, 0);
	Start_Delayed_Fire(PRISM_MASTER);
	return(false);
}


/// <summary>
/// Counts down a charging prism tower (0x4503F0). A firing tower then shoots its target, with
/// PrismSupportModifier percent more damage for each supporting tower, provided it can still
/// fire. A supporting tower draws its beam to the firing tower in its owner's color and rests
/// for PrismSupportDelay frames.
/// </summary>
void BuildingClass::Prism_AI(void)
{
	if (--PrismDelay > 0) {
		return;
	}
	PrismDelay = 0;
	PrismStageType const stage = PrismStage;
	PrismStage = PRISM_IDLE;

	if (stage == PRISM_MASTER) {
		int const weapon = PrismTargetCoord.X;
		if (TarCom != NULL && Can_Fire(TarCom, weapon) == FIRE_OK) {
			BulletClass * bullet = Fire_At(TarCom, weapon);
			DebugString("Prism: tower at %d,%d fires with %d supporting\n", Get_Cell().X, Get_Cell().Y, SupportingPrisms);

			// An Ares network adds its DamageAdd total and then its SupportModifier total to the shot.
			if (bullet != NULL && Uses_Ares_Prism()) {
				if (SupportingPrisms != 0 || PrismDamageAdd != 0) {
					bullet->Strength = PrismRules::Network_Damage(bullet->Strength, PrismDamageAdd, PrismModifierSum);
				}
				SupportingPrisms = 0;
				PrismDamageAdd = 0;
				PrismModifierSum = 0.0;
				PrismBeamBoost = 0;
			}
			// The count stays when nothing was fired, and is spent only on a bullet; the damage factor has 8 fraction bits (0x4504A0).
			else if (bullet != NULL && SupportingPrisms != 0) {
				unsigned const factor = (unsigned)((100 + Rule->PrismSupportModifier * SupportingPrisms) * 256) / 100;
				bullet->Strength = (bullet->Strength * (int)factor) >> 8;
				SupportingPrisms = 0;
			}
		}
	} else if (stage == PRISM_SLAVE && Uses_Ares_Prism()) {
		Ares_Prism_Support();
	} else if (stage == PRISM_SLAVE) {
		// The support beam takes the house's laser color, as BuildingClass::FireLaser (0x44ABD0) does.
		LaserDrawClass * beam = new LaserDrawClass(Turret_Coord(0), PrismTargetCoord, 0, House->Laser_Color(), RGBClass(0, 0, 0), RGBClass(0, 0, 0), Rule->PrismSupportDuration, false, true, 1.0f, 0.0f);
		beam->IsHouseColor = true;
		beam->Thickness = 3;
		Arm = Rule->PrismSupportDelay;
		SupportingPrisms = 0;
	}
}


bool BuildingClass::Is_Prism_Firer(void) const
{
	if (Uses_Ares_Prism()) {
		return(PrismRules::Fires(Prism_Role()));
	}
	return(Rule->PrismType != NULL && Class == Rule->PrismType);
}


/// <summary>
/// Adds up the ElectricAssaultLevel (Phobos, 1 without the key) of the infantry charging this structure (the list
/// BuildingClass::Overpowerers holds in gamemd): those targeting it from within range with an ElectricAssault second
/// weapon whose house is this structure's or an ally of it.
/// </summary>
int BuildingClass::Overpower_Level(void) const
{
	auto Charge_Of = [this](InfantryClass const * infantry) {
		if (infantry->TarCom != this || infantry->IsInLimbo || infantry->Strength <= 0) {
			return(0);
		}
		WeaponTypeClass const * weapon = infantry->Get_Class_Weapon_Data(1)->Weapon;
		if (weapon == NULL || weapon->WarheadPtr == NULL || !weapon->WarheadPtr->IsElectricAssault || (infantry->House != House && !infantry->House->Is_Ally(House))) {
			return(0);
		}
		// gamemd lists a soldier once its charge arrives (BulletClass::Detonate, 0x469210), so one on its way or one whose weapon the armor refuses is not counted.
		bool const arrives = weapon->WarheadPtr->Can_Force_Fire(Class->Armor) && infantry->In_Range(const_cast<BuildingClass *>(this), 1);
		return(arrives ? weapon->WarheadPtr->ElectricAssaultLevel : 0);
	};

	// Only infantry overpower, and Infantry holds the same soldiers as Technos.
	auto Level_Of_All = [&Charge_Of](void) {
		int level = 0;
		for (InfantryClass const * infantry : Infantry) {
			level += Charge_Of(infantry);
		}
		return(level);
	};
	if (!Referrers_Drive_Removals()) {
		return(Level_Of_All());
	}

	// A soldier that targets this structure is on its referrer list, so the list is asked when it is whole.
	// OPENYR_OVERPOWER_CHECK=1 counts over every soldier as well and logs "OVERPOWER CHECK DIFFERENCE".
	int level = 0;
	std::vector<ReferrerEntry> const * const holders = Referrers_Of(this);
	if (holders != NULL) {
		for (ReferrerEntry const & entry : *holders) {
			if (entry.Holder->Fetch_RTTI() == RTTI_INFANTRY) {
				level += Charge_Of(static_cast<InfantryClass const *>(entry.Holder));
			}
		}
	}
	static bool const checked = Environment_Is_Set("OPENYR_OVERPOWER_CHECK");
	if (checked && level != Level_Of_All()) {
		DebugString("OVERPOWER CHECK DIFFERENCE at %s frame %d\n", Class->Name(), Frame);
	}
	return(level);
}


// Says the line to the owner of at least one unit of the type on the map, as gamemd does when the first control
// structure starts working and when the last one stops (0x50E010, 0x50E0E0).
static void Announce_Powered_Units(HouseClass const * house, TechnoTypeClass const * type, char const * line)
{
	if (ScenarioInit != 0 || !GameActive || !house->Is_Player_Control()) {
		return;
	}
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass const * techno = Technos[index];
		if (techno->House == house && techno->TClass == type && !techno->IsInLimbo) {
			Speak_Eva(line);
			return;
		}
	}
}


/// <summary>
/// Counts this PowersUnit structure for its owner while it works, and stops counting it when it
/// stops working, is removed or changes hands (BuildingClass::Update, HouseClass::LostPoweredCenter 0x50E6D0).
/// </summary>
void BuildingClass::Update_Powered_Unit_Source(bool working)
{
	HouseClass * const wanted = working ? House : NULL;
	if (wanted == PoweredUnitHouse) {
		return;
	}
	if (PoweredUnitHouse != NULL && --PoweredUnitHouse->PoweredUnitCenters == 0) {
		Announce_Powered_Units(PoweredUnitHouse, Class->PowersUnit, "EVA_RobotTanksOffline");
	}
	PoweredUnitHouse = wanted;
	if (PoweredUnitHouse != NULL && ++PoweredUnitHouse->PoweredUnitCenters == 1) {
		Announce_Powered_Units(PoweredUnitHouse, Class->PowersUnit, "EVA_RobotTanksBackOnline");
	}
}


std::optional<MoveType> Fence_Wall_Verdict(BuildingClass const * building, bool & skip)
{
	if (building->Class->IsLaserFence && (building->LaserFenceFrame == 12 || building->LaserFenceFrame == 8)) {
		skip = true;
		return(std::nullopt);
	}
	if (building->Class->IsFirestormWall) {
		if (building->House->FirestormDefenseActivated) {
			return(MOVE_NO);
		}
		skip = true;
		return(std::nullopt);
	}
	return(std::nullopt);
}
