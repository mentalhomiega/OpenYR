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
// Parts adapted from Phobos (https://github.com/Phobos-developers/Phobos), GPL-3.0-only.

/* $Header: /CounterStrike/TECHNO.CPP 5     3/17/97 1:28a Steve_tall $ */
/***********************************************************************************************
 ***              C O N F I D E N T I A L  ---  W E S T W O O D  S T U D I O S               ***
 ***********************************************************************************************
 *                                                                                             *
 *                 Project Name : Command & Conquer                                            *
 *                                                                                             *
 *                    File Name : BASE.CPP                                                     *
 *                                                                                             *
 *                   Programmer : Joe L. Bostic                                                *
 *                                                                                             *
 *                   Start Date : May 8, 1994                                                  *
 *                                                                                             *
 *                  Last Update : November 1, 1996 [JLB]                                       *
 *                                                                                             *
 *---------------------------------------------------------------------------------------------*
 * Functions:                                                                                  *
 *   TechnoClass::AI -- Handles AI processing for techno object.                               *
 *   TechnoClass::Anti_Air -- Determines the anti-aircraft strength of the object.             *
 *   TechnoClass::Anti_Armor -- Determines the anti-armor strength of the object.              *
 *   TechnoClass::Anti_Infantry -- Calculates the anti-infantry strength of this object.       *
 *   TechnoClass::Area_Modify -- Determine the area scan modifier for the cell.                *
 *   TechnoClass::Assign_Destination -- Assigns movement destination to the object.            *
 *   TechnoClass::Assign_Target -- Assigns the targeting computer with specified target.       *
 *   TechnoClass::Base_Is_Attacked -- Handle panic response to base being attacked.            *
 *   TechnoClass::Can_Fire -- Determines if this techno object can fire.                       *
 *   TechnoClass::Can_Player_Fire -- Determines if the player can give this object a fire order*
 *   TechnoClass::Can_Player_Move -- Determines if the object can move be moved by player.     *
 *   TechnoClass::Can_Repair -- Determines if the object can and should be repaired.           *
 *   TechnoClass::Can_Teleport_Here -- Checks cell to see if a valid teleport destination.     *
 *   TechnoClass::Captured -- Handles capturing this object.                                   *
 *   TechnoClass::Clicked_As_Target -- Sets the flash count for this techno object.            *
 *   TechnoClass::Cloaking_AI -- Perform the AI maintenance for a cloaking device.             *
 *   TechnoClass::Combat_Damage -- Fetch the amount of damage infliced by the specified weapon.*
 *   TechnoClass::Crew_Type -- Fetches the kind of crew this object contains.                  *
 *   TechnoClass::Debug_Dump -- Displays the base class data to the monochrome screen.         *
 *   TechnoClass::Desired_Load_Dir -- Fetches loading parameters for this object.              *
 *   TechnoClass::Detach -- Handles removal of target from tracking system.                    *
 *   TechnoClass::Do_Cloak -- Start the object into cloaking stage.                            *
 *   TechnoClass::Do_Shimmer -- Causes this object to shimmer if it is cloaked.                *
 *   TechnoClass::Do_Uncloak -- Cause the stealth tank to uncloak.                             *
 *   TechnoClass::Draw_It -- Draws the health bar (if necessary).                              *
 *   TechnoClass::Draw_Pips -- Draws the transport pips and other techno graphics.             *
 *   TechnoClass::Electric_Zap -- Fires electric zap at the target specified.                  *
 *   TechnoClass::Enter_Idle_Mode -- Object enters its default idle condition.                 *
 *   TechnoClass::Evaluate_Cell -- Determine the value and object of specified cell.           *
 *   TechnoClass::Evaluate_Just_Cell -- Evaluate a cell as a target by itself.                 *
 *   TechnoClass::Evaluate_Object -- Determines score value of specified object.               *
 *   TechnoClass::Exit_Object -- Causes specified object to leave this object.                 *
 *   TechnoClass::Find_Docking_Bay -- Searches for a close docking bay.                        *
 *   TechnoClass::Find_Exit_Cell -- Finds an appropriate exit cell for this object.            *
 *   TechnoClass::Fire_At -- Fires projectile at target specified.                             *
 *   TechnoClass::Fire_Coord -- Determine the coordinate where bullets appear.                 *
 *   TechnoClass::Fire_Direction -- Fetches the direction projectile fire will take.           *
 *   TechnoClass::Get_Ownable -- Fetches the ownable bits for this object.                     *
 *   TechnoClass::Greatest_Threat -- Determines best target given search criteria.             *
 *   TechnoClass::Hidden -- Returns the object back into the hidden state.                     *
 *   TechnoClass::How_Many_Survivors -- Determine the number of survivors to escape.           *
 *   TechnoClass::In_Range -- Determines if specified target is within weapon range.           *
 *   TechnoClass::In_Range -- Determines if specified target is within weapon range.           *
 *   TechnoClass::In_Range -- Determines if the specified coordinate is within range.          *
 *   TechnoClass::Is_Allowed_To_Recloak -- Can this object recloak?                            *
 *   TechnoClass::Is_Allowed_To_Retaliate -- Checks object to see if it can retaliate.         *
 *   TechnoClass::Is_In_Same_Zone -- Determine if specified cell is in same zone as object.    *
 *   TechnoClass::Is_Players_Army -- Determines if this object is part of the player's army.   *
 *   TechnoClass::Is_Ready_To_Cloak -- Determines if this object is ready to begin cloaking.   *
 *   TechnoClass::Is_Ready_To_Random_Animate -- Determines if the object should random animate.*
 *   TechnoClass::Is_Visible_On_Radar -- Is this object visible on player's radar screen?      *
 *   TechnoClass::Is_Weapon_Equipped -- Determines if this object has a combat weapon.         *
 *   TechnoClass::Kill_Cargo -- Destroys any cargo attached to this object.                    *
 *   TechnoClass::Look -- Performs a look around (map reveal) action.                          *
 *   TechnoClass::Mark -- Handles marking of techno objects.                                   *
 *   TechnoClass::Nearby_Location -- Radiates outward looking for clear cell nearby.           *
 *   TechnoClass::Owner -- Who is the owner of this object?                                    *
 *   TechnoClass::Per_Cell_Process -- Handles once-per-cell operations for techno type objects.*
 *   TechnoClass::Pip_Count -- Fetches the number of pips to display on this object.           *
 *   TechnoClass::Player_Assign_Mission -- Assigns a mission as result of player input.        *
 *   TechnoClass::Rearm_Delay -- Calculates the delay before firing can occur.                 *
 *   TechnoClass::Receive_Message -- Handles inbound message as appropriate.                   *
 *   TechnoClass::Record_The_Kill -- Records the death of this object.                         *
 *   TechnoClass::Refund_Amount -- Returns with the money to refund if this object is sold.    *
 *   TechnoClass::Remap_Table -- Fetches the appropriate remap table to use.                   *
 *   TechnoClass::Renovate -- Heal a building to maximum                                       *
 *   TechnoClass::Response_Attack -- Handles the voice response when given attack order.       *
 *   TechnoClass::Response_Move -- Handles the voice response to a movement request.           *
 *   TechnoClass::Response_Select -- Handles the voice response when selected.                 *
 *   TechnoClass::Revealed -- Handles revealing an object to the house specified.              *
 *   TechnoClass::Risk -- Fetches the risk associated with this object.                        *
 *   TechnoClass::Select -- Selects object and checks to see if can be selected.               *
 *   TechnoClass::Set_Mission -- Forced mission set (used by editor).                          *
 *   TechnoClass::Stun -- Prepares the object for removal from the game.                       *
 *   TechnoClass::Take_Damage -- Records damage assessed to this object.                       *
 *   TechnoClass::Target_Something_Nearby -- Handles finding and assigning a nearby target.    *
 *   TechnoClass::TechnoClass -- Constructor for techno type objects.                          *
 *   TechnoClass::Techno_Draw_Object -- General purpose draw object routine.                   *
 *   TechnoClass::Threat_Range -- Returns the range to scan based on threat control.           *
 *   TechnoClass::Tiberium_Load -- Fetches the current tiberium load percentage.               *
 *   TechnoClass::Time_To_Build -- Determines the time it would take to build this.            *
 *   TechnoClass::Unlimbo -- Performs unlimbo process for all techno type objects.             *
 *   TechnoClass::Value -- Fetches the target value for this object.                           *
 *   TechnoClass::Visual_Character -- Determine the visual character of the object.            *
 *   TechnoClass::Weapon_Range -- Determines the maximum range for the weapon.                 *
 *   TechnoClass::What_Action -- Determines action to perform if cell is clicked on.           *
 *   TechnoClass::What_Action -- Determines what action to perform if object is selected.      *
 *   TechnoClass::What_Weapon_Should_I_Use -- Determines what is the best weapon to use.       *
 *   TechnoTypeClass::Cost_Of -- Fetches the cost of this object type.                         *
 *   TechnoTypeClass::Get_Cameo_Data -- Fetches the cameo image for this object type.          *
 *   TechnoTypeClass::Get_Ownable -- Fetches the ownable bits for this object type.            *
 *   TechnoTypeClass::Is_Two_Shooter -- Determines if this object is a double shooter.         *
 *   TechnoTypeClass::Raw_Cost -- Fetches the raw (base) cost of the object.                   *
 *   TechnoTypeClass::Read_INI -- Reads the techno type data from the INI database.            *
 *   TechnoTypeClass::Repair_Cost -- Fetches the cost to repair one step.                      *
 *   TechnoTypeClass::Repair_Step -- Fetches the health to repair one step.                    *
 *   TechnoTypeClass::TechnoTypeClass -- Constructor for techno type objects.                  *
 *   TechnoTypeClass::Time_To_Build -- Fetches the time to build this object.                  *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */

#include "always.h"
#include "perfstat.h"

#include "conquer.h"
#include "jumpjet.h"
#include "playerdisplay.h"
#include "agentbridge.h"
#include "techno.h"
#include "firingreach.h"
#include "flyingtext.h"

#include "_bench.h"
#include "_convert.h"
#include "_keyboar.h"
#include "_logic.h"
#include "_map.h"
#include "_rtti.h"
#include "_rules.h"
#include "_surface.h"
#include "_tactica.h"
#include "_uicontrol.h"
#include "actionline.h"
#include "advancedai/advancedai.h"
#include "advancedai/blast.h"
#include "aircraft.h"
#include "airctype.h"
#include "anim.h"
#include "bench.h"
#include "blit.h"
#include "bsurface.h"
#include "building.h"
#include "builtype.h"
#include "autotest.h"
#include "bullet.h"
#include "bullettype.h"
#include "ccrand.h"
#include "custompalette.h"
#include "empulse.h"
#include "envswitch.h"
#include "objectdisplay.h"
#include "objectkeyrules.h"
#include "cell.h"
#include "custompalette.h"
#include "_mixfile.h"
#include "mixfile.h"
#include "computerai.h"
#include "combat.h"
#include "computerai.h"
#include "data.h"
#include "dbgprint.h"
#include "debugmode.h"
#include "ovrlight.h"
#include "dialog.h"
#include "draw.h"
#include "dsurface.h"
#include "ebolt.h"
#include "font.h"
#include "radbeam.h"
#include "fog.h"
#include "globals.h"
#include "gmmath.h"
#include "goptions.h"
#include "house.h"
#include "side.h"
#include "houstype.h"
#include "infantry.h"
#include "infatype.h"
#include "inline.h"
#include "ipiggy.h"
#include "ion.h"
#include "isotile.h"
#include "isotype.h"
#include "language/language.h"
#include "laser.h"
#include "lightcon.h"
#include "logic.h"
#include "mono.h"
#include "navalweapon.h"
#include "overtype.h"
#include "partsys.h"
#include "phobosdebug.h"
#include "phobosdrawrules.h"
#include "phobosobject.h"
#include "phobosteamtarget.h"
#include "phobostechno.h"
#include "phobosinfantry.h"
#include "phobosupkeep.h"
#include "phobostarget.h"
#include "planeentry.h"
#include "productionrules.h"
#include "psystype.h"
#include "queue.h"
#include "revent.h"
#include "replay.h"
#include "rules.h"
#include "savestream.h"
#include "scheme.h"
#include "session.h"
#include "csf.h"
#include "playerdisplay.h"
#include "shadowonce.h"
#include "shapeset.h"
#include "stimer.h"
#include "sun.h"
#include "swizzle.h"
#include "syncrechook.h"
#include "tactical.h"
#include "tag.h"
#include "team.h"
#include "techtype.h"
#include "terrain.h"
#include "terrtype.h"
#include "typeconvert.h"
#include "tracker.h"
#include "uicontrol.h"
#include "unit.h"
#include "unitservice.h"
#include "unittype.h"
#include "vanim.h"
#include "vein.h"
#include "veteranrules.h"
#include "voc.h"
#include "vox.h"
#include "gpudraw.h"
#include "voxdrsys.h"
#include "ivanrules.h"
#include "projectilerules.h"
#include "armortypes.h"
#include "keptshape.h"
#include "warhead.h"
#include "warheadeffects.h"
#include "warheadblast.h"
#include "warheadhit.h"
#include "warheadkill.h"
#include "warheadrules.h"
#include "wave.h"
#include "weapon.h"

#include "bench.hh"
#include "simmath.h"
#include "slowdraw.h"
#include "tevent.h"
#include "tube.hh"
#include "watchstats.h"
#include "watchview.h"

#include <algorithm>
#include <cstring>
#include <intrin.h>
#include <string>
#include <unordered_map>
#include <vector>

CDTimerClass<FrameTimerClass> TechnoClass::ActionLineTimer;
bool TechnoClass::ActionLines = true;
bool TechnoClass::DrainsExist = false;
bool TechnoClass::AirstrikesExist = false;
TechnoTypeClass const * TechnoClass::TraceDamageType = NULL;
bool TechnoClass::TraceAllDamage = false;

TalkType TechnoClass::TalkBubbleType = TALK_NONE;
TechnoClass * TechnoClass::TalkBubbleOwner = NULL;
CDTimerClass<SystemTimerClass> TechnoClass::TalkBubbleTimer;


/***********************************************************************************************
 * TechnoClass::TechnoClass -- Default constructor for techno objects.                         *
 *                                                                                             *
 *    This default constructor for techno objects is used to reset all internal variables to   *
 *    their default state.                                                                     *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   12/09/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
TechnoClass::TechnoClass(HouseClass * house) :
	BASECLASS(),
	IsUseless(false),
	IsTickedOff(false),
	IsCloakable(false),
	IsLeader(false),
	IsALoaner(false),
	IsLocked(false),
	IsTethered(false),
	IsOwnedByPlayer(false),
	DiscoveredBy(),
	IsALemon(false),
	ArmorBias(1),
	FirepowerBias(1),
	IdleTimer(0),
	SpiedBy(),
	ArchivedTarget(NULL),
	House(house),
	Cloak(UNCLOAKED),
	TarCom(NULL),
	SuspendedTarCom(NULL),
	PrimaryFacing(),
	SecondaryFacing(),
	Arm(0),
	Ammo(-1),
	Reload(0),
	PurchasePrice(0),
	ActLike(HOUSE_NONE),
	Cargo(),
	Veterancy(),
	RadarFlashTimer(),
	SelfHealDelayTimer(),
	TargetingTimer(45),
	IsOpportunityTarget(false),
	IronCurtainTimer(),
	IronTintTimer(),
	IronTintStage(10),
	CurrentRank(-1),
	MindControlledBy(NULL),
	SpawnOwner(NULL),
	SlaveOwner(NULL),
	BunkerLinkedItem(NULL),
	IsCollectingThreats(false),
	LocomotorTarget(NULL),
	LocomotorSource(NULL),
	IsAttackedByLocomotor(false),
	IsLetGoByLocomotor(false),
	IsCrashing(false),
	DirectRockerLinkedUnit(NULL),
	LetGoBy(NULL),
	LetGoByHouse(NULL),
	ThreatPosed(0),
	AirstrikeReadyFrame(0),
	AirstrikeTarget(NULL),
	AirstrikeMarkedBy(NULL),
	AirstrikeMarkedTarget(NULL),
	AirstrikeMarkTimer(),
	AirstrikeTintTimer(),
	AirstrikeTintStage(0),
	DrainTarget(NULL),
	DrainingMe(NULL),
	DrainAnim(NULL),
	IsPermaControlled(false),
	CountedAsOwnedInfantry(false),
	OriginallyOwnedByHouse(NULL),
	MindControlledByHouse(NULL),
	CurrentWeaponNumber(0),
	CurrentTurretNumber(-1),
	ChargeTurretDelay(0),
	CurrentGattlingStage(0),
	GattlingValue(0),
	TurretAnimFrame(0),
	LastFireFrame(-100),
	Transporter(NULL),
	IsInOpenToppedTransport(false),
	IsBeingPlaced(false),
	TemporalImUsing(),
	WarpedBy(NULL),
	IsBeingWarpedOut(false),
	ParasiteImUsing(),
	ParasiteEatingMe(NULL),
	ParasiteLeapFrame(0),
	OldTeam(NULL),
	DisguiseType(NULL),
	DisguiseHouse(NULL),
	BombOwner(NULL),
	BombHouse(NULL),
	BombPlantFrame(0),
	BombDetonateFrame(-1),
	IsDeathBomb(false),
	BombWeapon(NULL),
	IsBerzerk(false),
	BerzerkDuration(0),
	BombSound(),
	GattlingSound(),
	GattlingVoc(VOC_NONE),
	IsGattlingSoundPlaying(false),
	TurretSound(),
	IsTurretSoundPlaying(false),
	QueuedVoice(VOC_NONE),
	PlayedVoice(VOC_NONE),
	VoiceChannel(),
	IsForceShielded(false),
	RadarPos(0,0),
	Group(-1),
	CloakingDevice(),
	CloakDelay(),
	PredatorOffset(0),
	PitchAngle(0),
	Wave(NULL),
	AngleRotatedSideways(0.0),
	AngleRotatedForwards(0.0),
	RockingSidewaysPerFrame(0.0),
	RockingForwardsPerFrame(0.0),
	EnteredByInfType(INFANTRY_NONE),
	PilotsKilled(0),
	Storage(),
	Door(),
	BarrelPitch(3),
	BurstIndex(0),
	RadialFireIndex(0),
	SprayIndex(0),
	IsBurstResetPending(false),
	BurstResetTimer(),
	AutoDeathFrame(-1),
	IsAutoDeathPending(false),
	IsAutoDeathTracked(false),
	IsPermaDisguiseRemoved(false),
	TargetingLaserTimer(),
	SinkingYOffset(0),
	IsSinking(false),
	IsNeedingRescue(false),
	UnusedCooldown(0),
	Unused1(0),
	SightIncrease(0),
	IsTeamRecruitable(true),
	IsAutocreateRecruitable(true),
	IsRadarTracked(false),
	IsInTransport(false),
	IsRocking(false),
	IsOnPatrol(false),
	IsOnWaypointPatrol(false),
	NearbyObject(NULL),
	StunDuration(0),
	DeathCrate(DEATH_CRATE_OF_TYPE),
	WeaponsDisabledFrames(0),
	DamageWarhead(NULL),
	IsDeactivated(false),
	LimpetType(),
	LimpetSpeedFactor(0)
{
	Cargo.Holder = this;
	if (house != NULL) {
		ActLike = house->ActLike;
	}

	Technos.Add(this);
	HousePtrTracker.Add(this);

	for (int i = 0; i < ARRAY_SIZE(ParticleSystems); i++) {
		Set_Ref(this, ParticleSystems[i], NULL);
	}
	SoundRandomSeed = Scen->RandomNumber();
}


/// <summary>
/// Fetches the techno type class for this object.
/// Every ownable object's type derives from TechnoTypeClass, so this narrows the general type
/// pointer down to the one the combat and production logic works through.
/// </summary>
/// <returns>Returns with a pointer to this object's techno type class.</returns>
TechnoTypeClass const * TechnoClass::Techno_Type_Class(void) const
{
	return((TechnoTypeClass const *)Class_Of());
}


/// <summary>
/// Determines whether this object is allowed to scatter.
/// False while sleeping, sticky, or unloading, or if the type is a train.
/// </summary>
/// <returns>True if the object may scatter, false otherwise.</returns>
bool TechnoClass::Can_Scatter(void) const
{
	if (Mission != MISSION_SLEEP && Mission != MISSION_STICKY && Mission != MISSION_UNLOAD && !TClass->IsTrain) {
		return(true);
	}

	return(false);
}


/***************************************************************************
**	Which shape to use depending on which facing is controlled by these arrays.
*/
int const TechnoClass::BodyShape[FACING_COUNT * 4] = {28,27,26,25,24,23,22,21,20,19,18,17,16,15,14,13,12,11,10,9,8,7,6,5,4,3,2,1,0,31,30,29};


/***********************************************************************************************
 * TechnoClass::Is_Players_Army -- Determines if this object is part of the player's army.     *
 *                                                                                             *
 *    The player's army is considered to be all those mobile units that can be selected        *
 *    and controlled by the player (they may or may not have weapons in the traditional        *
 *    sense).                                                                                  *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  bool; Is this object part of the player's selectable controllable army?            *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/23/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
bool TechnoClass::Is_Players_Army(void) const
{
	/*
	**	An object that is dead (or about to be) is not considered part of
	**	the player's army.
	*/
	if (Strength <= 0) {
		return(false);
	}

	/*
	**	If the object is not yet on the map or is otherwise indisposed, then
	**	don't consider it.
	*/
	if (IsInLimbo || !IsLocked) {
		return(false);
	}

	/*
	**	Buildings, although sometimes serving a combat purpose, are not part
	**	of the player's army.
	*/
	if (RTTI == RTTI_BUILDING) {
		return(false);
	}

	/*
	**	If not discoverd by the player, then don't consider it part of the
	**	player's army (yet).
	*/
	if (!DiscoveredBy[PlayerPtr]) {
		return(false);
	}

	/*
	**	If not selectable, then not really part of the player's active army.
	*/
	if (!TClass->IsSelectable) {
		return(false);
	}

	/*
	**	If not under player control, then it isn't part of the player's army.
	*/
	if (!House->Is_Player_Control()) {
		return(false);
	}
	return(true);
}


/***********************************************************************************************
 * TechnoClass::What_Weapon_Should_I_Use -- Determines what is the best weapon to use.         *
 *                                                                                             *
 *    This routine will compare the weapons this object is equipped with verses the            *
 *    candidate target object. The best weapon to use against the target will be returned.     *
 *    Special emphasis is given to weapons that can fire on the target without requiring       *
 *    this object to move within range.                                                        *
 *                                                                                             *
 * INPUT:   target   -- The candidate target to determine which weapon is best against.        *
 *                                                                                             *
 * OUTPUT:  Returns with an identifier the specifies what weapon to use against the target.    *
 *          The return value will be "0" for the primary weapon and "1" for the secondary.     *
 *                                                                                             *
 * WARNINGS:   This routine is called very frequently. It should be as efficient as possible.  *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   08/12/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
int TechnoClass::What_Weapon_Should_I_Use(AbstractClass * target) const
{
	Perf_Count(PERF_COUNT_WEAPON_SELECTS);
	// As InfantryClass::SelectWeapon (0x5218E0): a DeployFire=yes soldier fires DeployFireWeapon
	// while dug in and its first weapon otherwise.
	if (RTTI == RTTI_INFANTRY) {
		InfantryClass const * infantry = static_cast<InfantryClass const *>(this);
		if (infantry->Class->IsDeployFire) {
			// An AreaFire deploy weapon is also used against the soldier's own cell.
			if (infantry->Is_Deployed() || (infantry->Is_Area_Fire_Deployer() && target != NULL && target == &Map[infantry->Get_Cell()])) {
				return(infantry->Class->DeployFireWeapon);
			}
			return(IsInOpenToppedTransport && TClass->OpenTransportWeapon != -1 ? TClass->OpenTransportWeapon : 0);
		}
	}

	// A DeployFire=yes simple deployer fires DeployFireWeapon only while deployed; otherwise it picks as any unit does (UnitClass::SelectWeapon, 0x746CD0).
	if (RTTI == RTTI_UNIT) {
		UnitClass const * unit = static_cast<UnitClass const *>(this);
		if (unit->Class->IsSimpleDeployer && unit->Class->IsDeployFire && unit->IsSimpleDeployed) {
			return(unit->Class->DeployFireWeapon);
		}
	}

	// A type with limited ammunition that has run low fires only its NoAmmoWeapon (Ares), or one of its NoAmmoWeapons (Phobos).
	if (Uses_No_Ammo_Weapon()) {
		int const low = No_Ammo_Weapon_Against(target);
		if (low >= 0) {
			return(low);
		}
	}

	// An object aimed at its own cell uses the weapon that strikes there.
	if (target != NULL && target == &Map[Get_Cell()]) {
		for (int which = 0; which < 2; which++) {
			WeaponTypeClass const * weapon = Get_Class_Weapon_Data(which)->Weapon;
			if (weapon != NULL && weapon->IsAreaFire) {
				return(which);
			}
		}
	}

	// As TechnoClass::SelectWeapon (0x6F3330): a multi-turret object fires its turret's weapon,
	// and a gattling object its stage's pair, the second only at an aircraft in the air when
	// the first stage's second weapon can hit aircraft.
	if (TClass->Fires_Turret_Weapon()) {
		return(std::max(CurrentWeaponNumber, 0));
	}

	if (target == NULL) return(0);

	if (CellClass const * const wall_cell = target->As_CellClass()) {
		int const slot = Weapon_Slot_For_Wall(*this, *wall_cell);
		if (slot >= 0) {
			return(slot);
		}
	}

	// A Phobos interceptor shoots at a projectile with its Interceptor.Weapon.
	if (TClass->Interceptor.IsInterceptor && target->Fetch_RTTI() == RTTI_BULLET) {
		return(TClass->Interceptor.Weapon);
	}

	// The ForceWeapon.* keys (Phobos) pick a weapon where TechnoClass::SelectWeapon has both weapons (0x6F3428).
	{
		WeaponTypeClass const * const second = Get_Class_Weapon_Data(1)->Weapon;
		if (Get_Class_Weapon_Data(0)->Weapon != NULL && second != NULL && !second->IsNeverUse) {
			int const forced = Forced_Weapon(this, target);
			if (forced >= 0) {
				return(forced);
			}
			if (TClass->Unit.Armament.IsMultiWeapon) {
				int const picked = Pick_Of_Many_Weapons(target);
				if (picked >= 0) {
					return(picked);
				}
			}
		}
	}

	// An overpowered structure fires its second weapon, and a soldier charges an allied Overpowerable structure with its ElectricAssault one (TechnoClass::SelectWeapon, 0x6F3330).
	if (RTTI == RTTI_BUILDING && static_cast<BuildingClass const *>(this)->IsOverpowered && SecondaryWeapon != NULL) {
		return(1);
	}
	BuildingClass const * targetbuilding = target->As_BuildingClass();
	if (targetbuilding != NULL && targetbuilding->Class->IsOverpowerable && (targetbuilding->House == House || House->Is_Ally(targetbuilding->House))) {
		WeaponTypeClass const * second = Get_Class_Weapon_Data(1)->Weapon;
		if (second != NULL && second->WarheadPtr != NULL && second->WarheadPtr->IsElectricAssault) {
			return(1);
		}
	}

	if (IsInOpenToppedTransport && TClass->OpenTransportWeapon != -1 && PrimaryWeapon != NULL && SecondaryWeapon != NULL) {
		return(TClass->OpenTransportWeapon);
	}

	// An Airstrike second weapon is used only against what an airstrike can be called on (TechnoClass::SelectWeapon, 0x6F3477).
	{
		WeaponTypeClass const * second = Get_Class_Weapon_Data(1)->Weapon;
		if (second != NULL && second->WarheadPtr != NULL && second->WarheadPtr->IsAirstrike) {
			TechnoClass const * const marked = target->As_TechnoClass();
			return(marked != NULL && marked->Takes_Airstrike(*second->WarheadPtr) ? 1 : 0);
		}
	}

	// A DrainWeapon second weapon is chosen for an enemy Drainable object while nothing is being drained (0x6F3330).
	{
		WeaponTypeClass const * second = Get_Class_Weapon_Data(1)->Weapon;
		TechnoClass const * techno = target->Is_Techno() ? (TechnoClass const *)target : NULL;
		if (second != NULL && second->IsDrainWeapon && techno != NULL && techno->TClass->IsDrainable && DrainTarget == NULL && !House->Is_Ally(techno)) {
			return(1);
		}
	}

	WeaponTypeClass const * first = Get_Class_Weapon_Data(0)->Weapon;
	WeaponTypeClass const * second = Get_Class_Weapon_Data(1)->Weapon;

	// From here on the choice follows TechnoClass::SelectWeapon (0x6F3330): the first weapon unless
	// a rule below picks the second.
	if (first == NULL || second == NULL || second->IsNeverUse) {
		return(0);
	}

	TechnoClass const * techno = target->As_TechnoClass();

	if (TClass->IsGattling) {
		if (second->Bullet != NULL && techno != NULL && Is_Shot_At_Layer(*second->Bullet, *techno)) {
			return(CurrentGattlingStage * 2 + 1);
		}
		return(CurrentGattlingStage * 2);
	}

	// A Locomotor first weapon leaves structures to the second.
	if (first->WarheadPtr != NULL && first->WarheadPtr->IsLocomotor && techno != NULL && techno->RTTI == RTTI_BUILDING) {
		return(1);
	}

	if (second->IsAreaFire && Get_Mission() == MISSION_UNLOAD) {
		return(1);
	}

	// A weapon whose CanTarget, CanTargetHouses or attached effect requirements refuse the target leaves it to the
	// other, the second weapon tested first (Phobos).
	if (!second->Allows_Target(this, target) || Keeps_First_Weapon(*this, *first, *second, target)) {
		return(0);
	}
	if (!first->Allows_Target(this, target)) {
		return(1);
	}

	// An object with LandTargeting=2 fires its second weapon at a cell that is not water, and a naval one at a bridge over water too (0x6F3330).
	CellClass const * cell = target->As_CellClass();
	if (cell != NULL) {
		bool const as_land = cell->Land_Type() != LAND_WATER || (cell->IsUnderBridge && TClass->IsNaval);
		return(as_land && TClass->LandTargeting == 2 ? 1 : 0);
	}
	if (techno == NULL) {
		return(0);
	}

	// A target behind an active Phobos shield is left to the second weapon when the first cannot hurt the shield.
	if (techno->Shield.Is_Active() && first->WarheadPtr != NULL && first->WarheadPtr->Versus(techno->Targeting_Armor(first->WarheadPtr)) == 0.0) {
		return(1);
	}

	// A weapon that cannot hurt the target's armor is passed over.
	ArmorType const armor = techno->Class_Of()->Armor;
	if (second->WarheadPtr != NULL && second->WarheadPtr->Versus(armor) == 0.0) {
		return(0);
	}
	if (first->WarheadPtr != NULL && first->WarheadPtr->Versus(armor) == 0.0) {
		return(1);
	}

	LandType const land = techno->Get_Cell_Ptr()->Land_Type();
	bool const on_water = (land == LAND_WATER || land == LAND_BEACH) && !techno->In_Air();
	if (on_water && !techno->IsOnBridge) {
		return(std::max(Naval_Weapon(techno), 0));
	}
	if (!techno->In_Air() && TClass->LandTargeting == 2) {
		return(1);
	}
	if (second->Bullet != NULL && Is_Shot_At_Layer(*second->Bullet, *techno) && (techno->In_Air() || first->Bullet == NULL || !first->Bullet->Keys.IsAntiUnderground)) {
		return(1);
	}
	return(0);
}


WeaponTypeClass const * TechnoClass::Weapon_Against(AbstractClass * target) const
{
	return(Get_Class_Weapon_Data(What_Weapon_Should_I_Use(target))->Weapon);
}


bool TechnoClass::Is_Firing_Garrison(void) const
{
	return(RTTI == RTTI_BUILDING && static_cast<BuildingClass const *>(this)->Can_Occupy_Fire());
}


/// <summary>
/// Returns the weapon this object uses against a target on water, or -1 when it may not fire at
/// it, as its type's NavalTargeting sets (TechnoClass::SelectNavalTargeting, 0x6F3820).
/// </summary>
int TechnoClass::Naval_Weapon(TechnoClass const * target) const
{
	TechnoTypeClass const * type = target->TClass;
	NavalTargetFacts facts;
	facts.IsUnderwater = type->IsUnderwater;
	facts.IsCloakedOrCloaking = target->Cloak != UNCLOAKED;
	facts.IsOrganic = type->IsOrganic;
	facts.IsUnnatural = type->IsUnnatural;
	facts.IsHover = type->Speed == SPEED_HOVER;
	return(Naval_Weapon_Choice(TClass->NavalTargeting, facts));
}


/***********************************************************************************************
 * TechnoClass::How_Many_Survivors -- Determine the number of survivors to escape.             *
 *                                                                                             *
 *    This routine will determine the number of survivors that should run from this object     *
 *    when it is destroyed.                                                                    *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns with the maximum number of survivors that should run from this object      *
 *          when the object gets destroyed.                                                    *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   08/04/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
int TechnoClass::How_Many_Survivors(void) const
{
	if (TClass->IsCrew) {
		return(1);
	}
	return(0);
}


/***********************************************************************************************
 * TechnoClass::Combat_Damage -- Fetch the amount of damage infliced by the specified weapon.  *
 *                                                                                             *
 *    This routine will examine the specified weapon of this object and determine how much     *
 *    damage it could inflict -- best case.                                                    *
 *                                                                                             *
 * INPUT:   which -- Which weapon to consider. If -1 is specified, then the average of both    *
 *                   weapon types (if present) is returned, or for a turreted object that is   *
 *                   not a gattling, the damage of its current turret weapon.                  *
 *                                                                                             *
 * OUTPUT:  Returns with the combat damage that could be inflicted by the specified weapon.    *
 *                                                                                             *
 * WARNINGS:   This routine could return a negative number if a medic is scanned.              *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/16/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
int TechnoClass::Combat_Damage(int which) const
{
	int divisor = 0;
	int value = 0;

	// A turreted object that is not a gattling reports its turret weapon alone, so a healing secondary weapon
	// does not pull the average below zero (TechnoClass::CombatDamage, 0x6F3970).
	if (which == -1 && TClass->Fires_Turret_Weapon()) {
		WeaponTypeClass const * current = Get_Class_Weapon_Data(std::max(CurrentWeaponNumber, 0))->Weapon;
		return(current != NULL ? current->Attack + current->AmbientDamage : 0);
	}
	if (which > 1 || (which == -1 && TClass->Picks_Of_Many_Weapons())) {
		for (int slot = which == -1 ? 0 : which; slot < (which == -1 ? TClass->Armed_Slots() : which + 1); slot++) {
			WeaponTypeClass const * const weapon = Get_Class_Weapon_Data(slot)->Weapon;
			if (weapon != NULL) {
				value += weapon->Attack + weapon->AmbientDamage;
				divisor++;
			}
		}
		return(divisor > 1 ? value / divisor : value);
	}

	if (which == 0 || which == -1) {
		if (PrimaryWeapon != NULL) {
			value += PrimaryWeapon->Attack;
			value += PrimaryWeapon->AmbientDamage;
			divisor = 1;
		}
	}

	if (which == 1 || which == -1) {
		if (SecondaryWeapon != NULL) {
			value += SecondaryWeapon->Attack;
			value += SecondaryWeapon->AmbientDamage;
			divisor += 1;
		}
	}

	if (divisor > 1) {
		return(value / divisor);
	}
	return(value);
}


/// <summary>
/// Fetches the threat bits a healing weapon on this object scans with.
/// Callers are expected to have established that the object heals at all; the answer says
/// nothing about the weapon. THREAT_ALLIES is always present because it is the only thing
/// that makes Greatest_Threat test ownership.
/// </summary>
/// <returns>ThreatType; What kinds of object should a healer of this type look for?</returns>
ThreatType TechnoClass::Heal_Threats(void) const
{
	if (TClass->IsOmniHealer || Heals_By_Verses()) {
		return(ThreatType(THREAT_INFANTRY|THREAT_VEHICLES|THREAT_ALLIES));
	}
	if (TClass->IsMechanic || RTTI != RTTI_INFANTRY) {
		return(ThreatType(THREAT_VEHICLES|THREAT_ALLIES));
	}
	return(ThreatType(THREAT_INFANTRY|THREAT_ALLIES));
}


/// <summary>
/// Do the Verses of this soldier's or vehicle's healing weapon decide which objects it mends, whatever their kind (Ares)?
/// A type that sets Mechanic or OmniHealer names the kinds itself.
/// </summary>
bool TechnoClass::Heals_By_Verses(void) const
{
	return(Are_Ares_Rules() && (RTTI == RTTI_INFANTRY || RTTI == RTTI_UNIT) && !TClass->IsMechanic && !TClass->IsOmniHealer);
}


/// <summary>
/// Determines whether a healing weapon on this object may be turned on the given object.
/// Only the kind of the target is judged. Ownership, health, range and the state of the
/// weapon itself remain the caller's business.
/// </summary>
/// <param name="object">The object being considered as a patient.</param>
/// <returns>bool; Is this object of a kind that a healer of this type mends?</returns>
bool TechnoClass::Can_Heal(ObjectClass const * object) const
{
	if (object == NULL) {
		return(false);
	}

	if (Heals_By_Verses() && object->Is_Techno()) {
		// An aircraft is mended on the ground alone.
		if (object->RTTI == RTTI_AIRCRAFT && !object->Considered_Vehicle()) {
			return(false);
		}
		TechnoClass const * patient = static_cast<TechnoClass const *>(object);
		WeaponTypeClass const * weapon = Get_Class_Weapon_Data(What_Weapon_Should_I_Use((AbstractClass *)object))->Weapon;
		return(weapon != NULL && weapon->WarheadPtr != NULL && weapon->WarheadPtr->Can_Force_Fire(patient->Targeting_Armor(weapon->WarheadPtr)));
	}

	ThreatType threats = Heal_Threats();
	if ((threats & THREAT_INFANTRY) && object->RTTI == RTTI_INFANTRY) {
		return(true);
	}
	if ((threats & THREAT_VEHICLES) && object->Considered_Vehicle()) {
		return(true);
	}
	return(false);
}


/// <summary>
/// Does the player hold a force-move key over a transport, so that a healer boards it in place of mending it?
/// </summary>
/// <param name="object">The object under the cursor.</param>
bool TechnoClass::Boards_Instead_Of_Healing(ObjectClass const * object) const
{
	TechnoClass const * techno = Dynamic_Cast<TechnoClass const *>(object);
	return(techno != NULL && techno->TClass->Max_Passengers() > 0
		&& (Keyboard->Down(Options.KeyForceMove1) || Keyboard->Down(Options.KeyForceMove2)));
}


/// <summary>
/// Fetches the point a weapon is mounted at, or a passenger seat of an open-topped transport when the index is negative.
/// Index -1 is seat 1 (AlternateFLH0), -2 is seat 2 (AlternateFLH1), and so on. A seat the type has no entry for is zero.
/// </summary>
/// <param name="which">The weapon slot, or a negative seat index.</param>
/// <returns>The offset from the object's center in the turret frame, before the body and turret rotation apply.</returns>
TPoint3D<int> TechnoClass::Weapon_FLH(int which) const
{
	if (which < 0) {
		size_t const seat = (size_t)(-which - 1);
		if (seat < TClass->AlternativeFLH.size()) {
			return(TClass->AlternativeFLH[seat]);
		}
		return(TPoint3D<int>(0, 0, 0));
	}
	return(Get_Class_Weapon_Data(which)->FireFLH);
}


/// <summary>
/// Returns the seat a passenger holds in this open-topped transport. Seat 1 is the passenger that boarded last.
/// </summary>
/// <param name="passenger">The object to look for.</param>
/// <returns>The seat number, or 0 when the object is not aboard.</returns>
int TechnoClass::Passenger_Seat(FootClass const * passenger) const
{
	int seat = 0;
	ObjectClass const * object = Cargo.Attached_Object();
	while (object != NULL) {
		seat++;
		if (object == passenger) {
			return(seat);
		}
		object = object->Next;
		if (object != NULL && !object->Is_Foot()) {
			break;
		}
	}
	return(0);
}


/// <summary>
/// Fetches the point a weapon is mounted at, as gamemd's TechnoClass::GetFLH (0x6F3AD0) does.
/// The projectile is created here and its aim is measured from here. The barrel is not part of
/// the point, so it holds still as the weapon elevates. A burst weapon alternates between its
/// left and right mounting on successive shots.
/// </summary>
/// <param name="which">The weapon slot, or a negative passenger seat (see Weapon_FLH).</param>
/// <param name="base">An offset added to the mounting after the turret turns, as gamemd's
/// BaseCoords argument of GetFLH. The burst parity flips its lateral part too. A structure or
/// infantry ignores it.</param>
/// <returns>Returns with the coordinate the projectile should be created at.</returns>
Coord TechnoClass::Turret_Coord(int which, TPoint3D<int> base) const
{
	TechnoTypeClass const * tclass = TClass;
	TPoint3D<int> flh = Weapon_FLH(which);

	// A mounting named for this burst shot is used as it is, without the lateral flip of alternate shots (Phobos).
	TPoint3D<int> const * burst_flh = tclass->BurstFLH.Shot(which, Veterancy.Is_Elite(), BurstIndex);
	int lateral_sign = BurstIndex % 2 != 0 ? -1 : 1;
	if (RTTI == RTTI_INFANTRY) {
		StanceMounting const stance = Stance_Mounting(static_cast<InfantryClass const &>(*this), which);
		if (stance.HasStance) {
			burst_flh = NULL;
		}
		if (stance.Place) {
			flh = *stance.Place;
			lateral_sign = stance.IsForShot ? 1 : lateral_sign;
		}
	}
	if (burst_flh != NULL) {
		flh = *burst_flh;
		lateral_sign = 1;
	}

	ExtraTurretKeys const & extra = tclass->DrawArt.Extra;
	int const turret = RTTI == RTTI_UNIT ? PhobosDrawRules::Turret_Of_Shot(BurstIndex, extra.BurstPerTurret, (int)extra.Turrets.size()) : 0;
	return(FLH_Coord(TPoint3D<int>(flh.X + base.X, (flh.Y + base.Y) * lateral_sign, flh.Z + base.Z), true, turret));
}


/// <summary>
/// The world point at a forward, lateral and height offset from the object, turned with its body as it is drawn,
/// and with its turret as well when on_turret is set. The turret's TurretOffset is applied along the body before
/// the turret turns, as gamemd's TechnoClass::GetFLH (0x6F3AD0) does.
/// </summary>
Coord TechnoClass::FLH_Coord(TPoint3D<int> flh, bool on_turret, int turret) const
{
	Matrix3D matrix;
	double angle = 0;
	FootClass const * foot = As_FootClass();

	if (foot != NULL) {
		matrix = foot->Locomotion->Draw_Matrix(NULL);
		angle = PrimaryFacing.Current().As_Radian32();
	} else {
		matrix.Make_Identity();
	}

	if (on_turret) {
		if (turret > 0) {
			TPoint3D<int> const & place = TClass->DrawArt.Extra.Turrets[turret - 1];
			matrix.Translate(place.X, place.Y, place.Z);
		} else {
			matrix.Translate_X(TClass->TurretOffset);
		}
		matrix.Rotate_Z(Turret_Facing().As_Radian32() - angle);
	}
	matrix.Translate(flh.X, flh.Y, flh.Z);

	Vector3 firevec = matrix * Vector3(0, 0, 0);
	Coord coord(firevec.X, -firevec.Y, firevec.Z);

	return(Render_Coord() + coord);
}


#ifdef _DEBUG
/***********************************************************************************************
 * TechnoClass::Debug_Dump -- Displays the base class data to the monochrome screen.           *
 *                                                                                             *
 *    This routine is used to dump the status of the object class to the monochrome screen.    *
 *    This display can be used to track down or prevent bugs.                                  *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/02/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
void TechnoClass::Debug_Dump(MonoClass * mono) const
{
	mono->Set_Cursor(10, 7);mono->Printf("%2d", Fetch_Rate());
	mono->Set_Cursor(14, 7);mono->Printf("%2d", Fetch_Stage());
	mono->Set_Cursor(49, 1);mono->Printf("%3d", Ammo);
	mono->Set_Cursor(71, 1);mono->Printf("$%4d", PurchasePrice);
	mono->Set_Cursor(54, 1);mono->Printf("%3d", (int)Arm);
	if (Cargo.Is_Something_Attached()) {
		mono->Set_Cursor(1, 5);mono->Printf("%08X", Cargo.Attached_Object());
	}
	if (TarCom != NULL) {
		mono->Set_Cursor(29, 3);mono->Printf("%08X", TarCom);
	}
	if (SuspendedTarCom != NULL) {
		mono->Set_Cursor(38, 3);mono->Printf("%08X", SuspendedTarCom);
	}
	if (ArchiveTarget != NULL) {
		mono->Set_Cursor(69, 5);mono->Printf("%08X", ArchiveTarget);
	}
	mono->Set_Cursor(47, 3);mono->Printf("%02X:%02X", PrimaryFacing.Current(), PrimaryFacing.Desired());
	mono->Set_Cursor(64, 1);mono->Printf("%d(%d)", Cloak, CloakingDevice.Fetch_Stage());

	mono->Fill_Attrib(14, 15, 12, 1, IsUseless ? MonoClass::INVERSE : MonoClass::NORMAL);
	mono->Fill_Attrib(14, 16, 12, 1, IsTickedOff ? MonoClass::INVERSE : MonoClass::NORMAL);
	mono->Fill_Attrib(14, 17, 12, 1, IsCloakable ? MonoClass::INVERSE : MonoClass::NORMAL);
	mono->Fill_Attrib(27, 13, 12, 1, IsLeader ? MonoClass::INVERSE : MonoClass::NORMAL);
	mono->Fill_Attrib(27, 14, 12, 1, IsALoaner ? MonoClass::INVERSE : MonoClass::NORMAL);
	mono->Fill_Attrib(27, 15, 12, 1, IsLocked ? MonoClass::INVERSE : MonoClass::NORMAL);
	mono->Fill_Attrib(27, 17, 12, 1, IsTethered ? MonoClass::INVERSE : MonoClass::NORMAL);
	mono->Fill_Attrib(40, 13, 12, 1, IsOwnedByPlayer ? MonoClass::INVERSE : MonoClass::NORMAL);
	mono->Fill_Attrib(40, 14, 12, 1, DiscoveredBy[PlayerPtr] ? MonoClass::INVERSE : MonoClass::NORMAL);
	mono->Fill_Attrib(40, 15, 12, 1, DiscoveredBy.Any() ? MonoClass::INVERSE : MonoClass::NORMAL);
	mono->Fill_Attrib(40, 16, 12, 1, IsALemon ? MonoClass::INVERSE : MonoClass::NORMAL);

	BASECLASS::Debug_Dump(mono);
}
#endif


/// <summary>
/// Initializes owner-related state for the object.
/// Sets IsOwnedByPlayer based on whether the object's house is the player's house.
/// </summary>
void TechnoClass::Init(void)
{
	if (House != NULL) {
		if (PlayerPtr == House) {
			IsOwnedByPlayer = true;
		} else {
			IsOwnedByPlayer = false;
		}
	}
}


/// <summary>
/// Destroys the techno object and unlinks it from the game.
/// The object gives up its house and drops out of the global techno lists that were holding
/// it.
/// </summary>
TechnoClass::~TechnoClass(void)
{
	EBoltClass::Detach(this);
	LaserDrawClass::Detach(this);
	Untrack_Anim_Holder(this);
	House=0;
	Technos.Delete(this);
	HousePtrTracker.Delete(this);
}


/***********************************************************************************************
 * TechnoClass::Time_To_Build -- Determines the time it would take to build this.              *
 *                                                                                             *
 *    Use this routine to determine the amount of time it would take to build an object of     *
 *    this type.                                                                               *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns with the time it should take (unmodified by outside factors) to build      *
 *          this object. The time is expressed in game frames.                                 *
 *                                                                                             *
 * WARNINGS:   The time will usually be modified by power status and handicap rating for the   *
 *             owning house. The value returned is merely the raw unmodified time to build.    *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/29/1996 JLB : Created.                                                                 *
 *   09/27/1996 JLB : Takes into account the power availability.                               *
 *=============================================================================================*/
int TechnoClass::Time_To_Build(void) const
{
	return(TClass->Time_To_Build_For(*House));
}


/***********************************************************************************************
 * TechnoClass::Revealed -- Handles revealing an object to the house specified.                *
 *                                                                                             *
 *    When a unit moves out from under the shroud or when it gets delivered into already       *
 *    explored terrain, then it must be "revealed". Objects that are revealed may be           *
 *    announced to the player. The discovered bit updated accordingly.                         *
 *                                                                                             *
 * INPUT:   house -- The house that this object is revealed to.                                *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/02/1994 JLB : Created.                                                                 *
 *   12/27/1994 JLB : Discovered trigger event processing.                                     *
 *=============================================================================================*/
bool TechnoClass::Revealed(HouseClass * house)
{
	if (house == NULL || DiscoveredBy[house]) return(false);

	if (BASECLASS::Revealed(house)) {
		bool const human = house->Is_Player_View();

		// An ambusher wakes for the first player and the first other house to find it; the
		// trigger springs only for the first player other than the owner.
		bool first_of_kind = true;
		bool found_by_stranger = false;
		for (int index = 0; index < Houses.Count(); index++) {
			HouseClass * other = Houses[index];
			if (!DiscoveredBy[other]) continue;
			if (other->Is_Player_View() == human) {
				first_of_kind = false;
			}
			if (other != House && other->Is_Player_View()) {
				found_by_stranger = true;
			}
		}
		DiscoveredBy.Set(house);

		/*
		**	An enemy object that is discovered will go into hunt mode if
		**	its current mission is to ambush.
		*/
		if (first_of_kind && !House->Is_Human_Player() && Mission == MISSION_AMBUSH) {
			Assign_Mission(MISSION_HUNT);
		}

		if (human) {
			House->RecalcPower = true;
			House->RecalcRadar = true;

			if (house != House && !found_by_stranger) {

				/*
				**	If there is a trigger event associated with this object, then process
				**	it for discovery purposes.
				*/
				if (!ScenarioInit && Tag != NULL) {
					Tag->Spring(TEVENT_DISCOVERED, this);
				}

				/*
				**	Alert the enemy house to presence of the friendly side.
				*/
				House->IsDiscovered = true;
			}

			// Outside a campaign every object looks and Sight_From decides whose shroud
			// lifts, so an ally's placed structure reveals for the player; a campaign keeps
			// the look to the player's own objects so discovery does not chain through an
			// allied base.
			if (house == House || Session.Type != GAME_NORMAL) {
				Look();
			}
		}
		return(true);
	}
	return(false);
}


/***********************************************************************************************
 * TechnoClass::Hidden -- Returns the object back into the hidden state.                       *
 *                                                                                             *
 *    This routine is called for every object that returns to the darkness shroud or when      *
 *    it gets destroyed. This also occurs when an object enters another (such as infantry      *
 *    entering a transport helicopter).                                                        *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/02/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
void TechnoClass::Hidden(void)
{
	if (!House->Is_Human_Player()) {
		Forget_Human_Discovery();
	}
}


/// <summary>
/// Makes every house that is a player's view discover this object again.
/// </summary>
void TechnoClass::Forget_Human_Discovery(void)
{
	for (int index = 0; index < Houses.Count(); index++) {
		if (Houses[index]->Is_Player_View()) {
			DiscoveredBy.Clear(Houses[index]);
		}
	}
}


/***********************************************************************************************
 * TechnoClass::Mark -- Handles marking of techno objects.                                     *
 *                                                                                             *
 *    On the Techno-level, marking handles transmission of the redraw command to any object    *
 *    that it is 'connected' with. This only occurs during loading and unloading.              *
 *                                                                                             *
 * INPUT:   mark  -- The marking method. This routine just passes this on to base classes.     *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   10/17/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
bool TechnoClass::Mark(MarkType mark)
{
	if (BASECLASS::Mark(mark)) {

		/*
		**	When redrawing an object, if there is another object tethered to this one,
		**	redraw it as well.
		*/
		if (IsTethered) {
			Transmit_Message(RADIO_REDRAW);
		}
		return(true);
	}
	return(false);
}


/***********************************************************************************************
 * TechnoClass::Receive_Message -- Handles inbound message as appropriate.                     *
 *                                                                                             *
 *    This routine is used to handle inbound radio messages. It only handles those messages    *
 *    that deal with techno objects. Typically, these include loading and unloading.           *
 *                                                                                             *
 * INPUT:   from     -- Pointer to the originator of the radio message.                        *
 *                                                                                             *
 *          message  -- The inbound radio message.                                             *
 *                                                                                             *
 *          param    -- Reference to optional parameter that might be used to transfer         *
 *                      more information than is possible with the simple radio message        *
 *                      type.                                                                  *
 *                                                                                             *
 * OUTPUT:  Returns with the radio response.                                                   *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   10/17/1994 JLB : Created.                                                                 *
 *   06/17/1995 JLB : Handles tether contact messages.                                         *
 *=============================================================================================*/
RadioMessageType TechnoClass::Receive_Message(RadioClass * from, RadioMessageType message, intptr_t & param)
{
	switch (message) {

		/*
		**	Just received instructions to attack the specified target.
		*/
		case RADIO_ATTACK_THIS:
			if (PrimaryWeapon != NULL) {
				Assign_Target((AbstractClass *)param);
				Assign_Mission(MISSION_ATTACK);
				return(RADIO_ROGER);
			}
			break;

		/*
		**	Establish a tethered connection to the object in radio contact.
		*/
		case RADIO_TETHER:
			if (!IsTethered) {
				IsTethered = true;
				Transmit_Message(RADIO_TETHER, from);
				return(RADIO_ROGER);
			}
			break;

		/*
		**	Break the tethered connection to the object in radio contact.
		*/
		case RADIO_UNTETHER:
			if (IsTethered) {
				IsTethered = false;
				Transmit_Message(RADIO_UNTETHER, from);
				return(RADIO_ROGER);
			}
			break;

		/*
		**	A tethered unit has reached it's destination. All is
		**	clear, so radio contact can be broken.
		*/
		case RADIO_UNLOADED:
			Transmit_Message(RADIO_UNTETHER, from);
			return(Transmit_Message(RADIO_OVER_OUT, from));

		/*
		**	When this message is received, it means that the other object
		**	has already turned its radio off. Turn this radio off as well.
		*/
		case RADIO_OVER_OUT:
			Transmit_Message(RADIO_UNTETHER, from);
			BASECLASS::Receive_Message(from, message, param);
			return(RADIO_ROGER);

		/*
		**	Request to be informed when unloaded. This message is transmitted
		**	by the transport unit to the transported unit as it is about to be
		**	unloaded. It is saying, "All is clear. Drive off now."
		*/
		case RADIO_UNLOAD:
		case RADIO_BACKUP_NOW:
		case RADIO_HOLD_STILL:
			Transmit_Message(RADIO_TETHER, from);
			BASECLASS::Receive_Message(from, message, param);
			return(RADIO_ROGER);

		/*
		**	Handle reloading one ammo point for this unit.
		*/
		case RADIO_RELOAD:
			if (Ammo == TClass->MaxAmmo) return(RADIO_NEGATIVE);
			Ammo++;
			return(RADIO_ROGER);

		/*
		**	Handle repair of this unit.
		*/
		case RADIO_REPAIR:
			LimpetType.Clear();
			LimpetSpeedFactor = 0;

			PrimaryFacing.Set_ROT(TClass->ROT);
			SecondaryFacing.Set_ROT(TClass->Turret_ROT());

			/*
			**	If it's a mine layer, re-arm him if he's empty. This always takes precedence
			**	over repair, since this operation is free.
			*/
			if (TClass->IsManualReload && ((UnitClass *)this)->Ammo < ((UnitClass *)this)->Class->MaxAmmo) {
				((UnitClass *)this)->Ammo = ((UnitClass *)this)->Class->MaxAmmo;
				return(RADIO_NEGATIVE);
			}

			/*
			**	Determine if this unit can be repaired becaause it is under strength. If so, then
			**	proceed with the repair process.
			*/
			if (HealthRatio < Rule->ConditionGreen) {
				int cost = TClass->Repair_Cost();
				int step = TClass->Repair_Step();
				step = std::max(step, 1);
				if (from->RTTI == RTTI_BUILDING) {
					RepairStepType const by_building = Repair_Step_By(*static_cast<BuildingClass const *>(from), *this, step, cost);
					step = by_building.Step;
					cost = by_building.Cost;
				}

				/*
				**	If there is sufficient money to repair the unit one step, then do so.
				**	Otherwise return with a "can't complete" radio response.
				*/
				if (House->Available_Money() >= cost) {
					if (cost != 0) {
						House->Spend_Money(cost);
					}
					Strength += step;
					EstimatedHealth += step;

					// A repair step drives out a parasite eating this object, doomed for 50 frames, so it dies (the radio handler at 0x6F4AB0, 0x6F4DA6).
					if (Is_Foot() && ParasiteEatingMe != NULL && ParasiteEatingMe->ParasiteImUsing) {
						ParasiteEatingMe->ParasiteImUsing->SuppressedUntil = Frame + 50;
						ParasiteEatingMe->ParasiteImUsing->Exit_Unit();
					}

					if (HealthRatio > Rule->ConditionYellow || HeightAGL < -10) {
						if (ParticleSystems[ATTACHED_PARTICLE_DAMAGE]) {
							ParticleSystems[ATTACHED_PARTICLE_DAMAGE]->Delete_Me();
						}
					}

					/*
					**	Return with either an all ok or mission accomplished radio message. This
					**	lets the repairing object know if it should abort the repair control process
					**	or continue it.
					*/
					if (HealthRatio < Rule->ConditionGreen) {
						return(RADIO_ROGER);
					} else {
						Strength = TClass->MaxStrength;
						EstimatedHealth = Strength;
						return(RADIO_ALL_DONE);
					}
				} else {
					return(RADIO_CANT);
				}
			}
			return(RADIO_NEGATIVE);

		default:
			break;
	}
	return(BASECLASS::Receive_Message(from, message, param));
}


/// <summary>
/// Cloaks this object if it is standing somewhere that will hide it.
/// This routine is called as the object settles into cloaking cover. Everything that was
/// shooting at it is told to re-acquire it afterwards, so that an attacker which can still
/// sense the object does not simply lose track of it.
/// </summary>
void TechnoClass::Try_To_Cloak(void)
{
	int i;

	CellClass & cell = Map[Center_Coord().As_Cell()];

	// A cloaked object of another house drops out of the player's selection when the player no longer senses its cell
	// (TechnoClass::Sensed, 0x6F4EB0).
	if (Cloak == CLOAKED && PlayerPtr != NULL && House != PlayerPtr && !cell.Is_Sensed(PlayerPtr)) {
		Unselect();
	}
	if (cell.Is_Cloaked(House) && Is_Ready_To_Cloak()) {
		DynamicVectorClass<TechnoClass *> targeting_me;
		for (i = Technos.Count() - 1; i >= 0; i--) {
			TechnoClass * tech = Technos[i];
			if (tech->TarCom == this) {
				if (Map[Center_Coord()].Is_Sensed(tech->House) || tech->House == House) {
					targeting_me.Add(tech);
				}
			}
		}
		Do_Cloak();
		for (i = targeting_me.Count() - 1; i >= 0; i--) {
			targeting_me[i]->Assign_Target(this);
		}
	}
}


/***********************************************************************************************
 * TechnoClass::Per_Cell_Process -- Handles once-per-cell operations for techno type objects.  *
 *                                                                                             *
 *    This routine handles marking a game object as not a loaner. It is set only if the unit   *
 *    is not player owned and is on the regular map. This is necessary so that enemy objects   *
 *    can exist off-map but as soon as they move onto the map, are flagged so that can never   *
 *    leave it again.                                                                          *
 *                                                                                             *
 * INPUT:   why   -- Specifies the circumstances under which this routine was called.          *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   10/17/1994 JLB : Created.                                                                 *
 *   10/26/94   JLB : Handles scanner units.                                                   *
 *   12/27/1994 JLB : Checks for an processes any trigger in cell.                             *
 *=============================================================================================*/
void TechnoClass::Per_Cell_Process(PCPType why)
{
	if (why == PCP_END) {
		Cell cell = Center_Coord().As_Cell();

		// A firer that moves on to another cell lets its warp go (TechnoClass::Per_Cell_Process, 0x6F5090).
		Release_Warp();

		Try_To_Cloak();

		if (Tag != NULL) {
			Tag->Spring(TEVENT_NEAR_WAYPOINT, this);
		}

		/*
		**	When enemy units enter the proper map area from off map, they are
		**	flagged so that they won't travel back off the map again.
		*/
		if (!IsLocked && Map.In_Local_Radar(cell)) {
	  		IsLocked = true;
		}

		/*
		**	If this object somehow moves into mapped terrain, but is not yet
		**	discovered, then flag it to be discovered.
		*/
		for (int index = 0; index < Houses.Count(); index++) {
			HouseClass * house = Houses[index];
			if (house->Is_Player_View() && !DiscoveredBy[house] && Map[cell].IsVisible[house]) {
				Revealed(house);
			}
		}

		Map[cell].Trigger_Veins();
	}
}


/// <summary>
/// Tells whether the local player sees this object's pips. Allies and spies see them, and every
/// player sees a structure of a passive house or one with PipsDrawForAll. Matches
/// gamemd's TechnoClass::DrawHealthBar (0x6F64A0).
/// </summary>
bool TechnoClass::Pips_Visible_To_Player(void) const
{
	if (House->Shares_View_With(View_House()) || SpiedBy[View_House()]) {
		return(true);
	}
	return(RTTI == RTTI_BUILDING && (TClass->IsPipsDrawForAll || House->Class->IsMultiplayPassive));
}


/// <summary>
/// Draws the bomb icon that counts down over an object carrying a bomb the player sees
/// (TechnoClass::DrawExtras, 0x6F5190), in the mouse pointer's palette, MOUSEPAL.PAL.
/// </summary>
void TechnoClass::Draw_Bomb_Icon(Point2D const & point, Rect const & cliprect) const
{
	if (Is_Bomb_Visible()) {
		static KeptShapeClass _bombcurs("BOMBCURS.SHP");
		ShapeSet const * icons = _bombcurs.Get();
		// A weapon's IvanBomb.Image replaces the icon file when the file can be loaded.
		if (BombWeapon != NULL && !BombWeapon->IvanImage.empty()) {
			if (!BombWeapon->IvanImageLooked) {
				BombWeapon->IvanImageLooked = true;
				BombWeapon->IvanImageData = (ShapeSet const *)MFCD::Retrieve((BombWeapon->IvanImage + ".SHP").c_str());
			}
			if (BombWeapon->IvanImageData != NULL) {
				icons = BombWeapon->IvanImageData;
			}
		}
		if (icons != NULL) {
			int const blocks = IvanBombRules::Icon_Blocks(icons->Get_Count());
			int frame;
			if (IsDeathBomb) {
				frame = IvanBombRules::Death_Bomb_Icon_Frame(icons->Get_Count());
			} else if (BombWeapon != NULL && BombWeapon->IvanFlickerRate == 0) {
				frame = IvanBombRules::Icon_Frame_Unflickered(Frame - BombPlantFrame, Bomb_Delay(), blocks);
			} else {
				int const flicker = BombWeapon != NULL ? ProductionRules::Type_Or_Rule(BombWeapon->IvanFlickerRate, Rule->IvanIconFlickerRate) : Rule->IvanIconFlickerRate;
				frame = IvanBombRules::Icon_Frame(Frame - BombPlantFrame, Bomb_Delay(), blocks, flicker, Frame);
			}
			if (frame >= 0) {
				Point2D place = point;
				if (Rule->PhobosGeneral.IsBombAtCenter) {
					TacticalMap->Coord_To_Pixel(Center_Coord(), place);
				}
				Draw_Shape(*LogicalSurface, *MouseDrawer, icons, frame, place, cliprect, ShapeFlags_Type(SHAPE_CENTER|SHAPE_WIN_REL));
			}
		}
	}
}


/// <summary>
/// Draws the decorations that appear after the object's body, in the order TechnoClass::DrawExtras
/// (0x6F5190) draws them: the bomb icon, a structure's repair wrench, the rank insignia, then the
/// selection box, condition indicator and pips.
/// Every object the player can see wears its rank insignia. A selected object, or a
/// submerged one the player's sensors have picked up, gets its selection box and its
/// condition indicator drawn over it, plus its pips when the player is allied to its owner
/// or spying on that house. Without a selection, the object under the mouse still shows its
/// condition and those pips. A structure of a passive house shows its pips to every player.
/// The talk bubble, when the object has something to say, is drawn whether the object is
/// selected or not.
/// </summary>
void TechnoClass::Draw_Post_Render(Point2D const & point, Rect const & cliprect) const
{
	bool sensed_underground = false;
	if (!IsSelected) {
		CellClass * cell = Get_Cell_Ptr();
		if (HeightAGL < -20 && cell->Is_Sensed(PlayerPtr)) {
			sensed_underground = true;
		}
	}

	bool pips_shown = Pips_Visible_To_Player();

	// TechnoClass::DrawExtras (0x6F5190) draws the bomb icon first, then a structure's wrench, then the rank insignia.
	Draw_Bomb_Icon(point, cliprect);
	Draw_Wrench_Icon(cliprect);

	// Rank insignia show whoever owns the object, as TechnoClass::DrawExtras (0x6F5190) draws them.
	if (Is_Decoration_Visible() && Is_Insignia_Wanted(*this)) {
		Draw_Insignia(Pip_Origin(point), point, cliprect);
	}

	if (IsSelected || sensed_underground) {

		UnitClass const * unit = (RTTI == RTTI_UNIT) ? As_UnitClass() : NULL;
		if (RTTI == RTTI_BUILDING || (unit != NULL && unit->Class->IsCoreDefender)) {

			int color = WHITE;
			if (LimpetType.Any()) {
				color = YELLOW;
			}
			if (HeightAGL < -4) {
				color = BLACK;
			}

			Coord dim = TClass->Lepton_Dimensions();
			int x = dim.X / 2;
			int y = dim.Y / 2;
			color = NormalDrawer->Convert_Pixel(color);
			Coord center = Center_Coord();

			if (RTTI != RTTI_INFANTRY) {
				Draw_Double_Selection_Bracket(center + Coord(x, y, 0), center + Coord(-x, y, 0), color);
				Draw_Double_Selection_Bracket(center + Coord(x, y, 0), center + Coord(x, -y, 0), color);
				Draw_Double_Selection_Bracket(center + Coord(-x, y, 0), center + Coord(-x, y, dim.Z), color);
				Draw_Double_Selection_Bracket(center + Coord(x, -y, 0), center + Coord(x, -y, dim.Z), color);
			}

			if (Strength > 0 && (House->Is_Ally(PlayerPtr) || Rule->IsHealthBar) && !TClass->IsHealthBarHidden) {
				Draw_Health_Bar_Old(point, cliprect);
			}

			if (RTTI != RTTI_INFANTRY) {
				Draw_Single_Selection_Bracket(center + Coord(x, y, 0), center + Coord(x, y, dim.Z), color);
				Draw_Single_Selection_Bracket(center + Coord(x, -y, dim.Z), center + Coord(x, y, dim.Z), color);
				Draw_Single_Selection_Bracket(center + Coord(-x, y, dim.Z), center + Coord(x, y, dim.Z), color);
			} else {
				Draw_Single_Selection_Bracket(center + Coord(-x, y, 0), center + Coord(x, y, 0), color);
				Draw_Single_Selection_Bracket(center + Coord(-x, y, 0), center + Coord(-x, y, dim.Z), color);
				Draw_Single_Selection_Bracket(center + Coord(x, -y, dim.Z), center + Coord(x, -y, 0), color);
				Draw_Single_Selection_Bracket(center + Coord(x, -y, dim.Z), center + Coord(-x, -y, dim.Z), color);
			}
		}

		if (!TClass->IsHealthBarHidden) {
			Draw_Health_Bar(point, cliprect);
		}
		if (pips_shown) {
			Draw_Pips(Pip_Origin(point), point, cliprect);
		}

	} else {

		// Selectable=no only withholds selection; the hover bar still shows (TechnoClass::DrawExtras, 0x6F5190).
		bool hovered = Map.HoverObject == this && !IsALoaner;
		// HealthBar.Permanent (Phobos) shows the bar without the pointer, and the pips with HealthBar.Permanent.PipScale.
		bool const permanent = !hovered && TClass->Display.IsHealthBarPermanent;

		if ((hovered || permanent) && Is_Decoration_Visible()) {
			if (!TClass->IsHealthBarHidden) {
				Draw_Health_Bar(point, cliprect);
			}
			if (pips_shown && (hovered || TClass->Display.IsPipScalePermanent)) {
				Draw_Pips(Pip_Origin(point), point, cliprect);
			}
		}
	}

	if (TalkBubbleOwner == this && TalkBubbleType > 0 && (int)TalkBubbleTimer > 0) {
		Draw_Shape(*LogicalSurface, *NormalDrawer, (ShapeSet const *)ObjectTypeClass::TalkBubbleShapes, TalkBubbleType - 1, point, cliprect, ShapeFlags_Type(SHAPE_CENTER|SHAPE_WIN_REL));
	}
}


/// <summary>
/// Draws one edge of a selection box as a pair of corner brackets.
/// Only the outer quarter at each end of the edge is drawn, so that a box assembled from
/// these is left open along its sides and does not fence in the object inside it.
/// </summary>
/// <param name="color">The color to draw the edge in. It must already be converted.</param>
void TechnoClass::Draw_Double_Selection_Bracket(Coord const & coord1, Coord const & coord2, int color)
{
	Coord c1 = (coord1 + coord1 + coord1 + coord2) / 4;
	Coord c2 = (coord2 + coord2 + coord2 + coord1) / 4;

	if (coord1.Z > c1.Z) {
		TacticalMap->Draw_3D_Line(coord1, c1, color, 0);
	} else {
		TacticalMap->Draw_3D_Line(c1, coord1, color, 0);
	}

	if (coord2.Z > c2.Z) {
		TacticalMap->Draw_3D_Line(coord2, c2, color, 0);
	} else {
		TacticalMap->Draw_3D_Line(c2, coord2, color, 0);
	}
}


/// <summary>
/// Static helper that draws only a single end-quarter tick of an edge (used for infantry).
/// Renders the outer one-quarter at the first endpoint only via the tactical map's 3D line routine.
/// </summary>
/// <param name="coord1">World coordinate of the endpoint where the tick is drawn.</param>
/// <param name="coord2">World coordinate of the far endpoint defining the edge direction.</param>
/// <param name="color">Converted pixel color used to draw the line.</param>
void TechnoClass::Draw_Single_Selection_Bracket(Coord const & coord1, Coord const & coord2, int color)
{
	Coord c1 = (coord1 + coord1 + coord1 + coord2) / 4;

	if (coord1.Z > c1.Z) {
		TacticalMap->Draw_3D_Line(coord1, c1, color, 0);
	} else {
		TacticalMap->Draw_3D_Line(c1, coord1, color, 0);
	}
}


/// <summary>
/// Draws the old style health bar.
/// Nothing is drawn. The routine survives only as the hook Draw_Post_Render still calls at
/// the point the older health bar used to occupy.
/// </summary>
void TechnoClass::Draw_Health_Bar_Old(Point2D const &, Rect const &) const
{
	// nothing
}


/// <summary>
/// Draws the rear portion of a selected building's three dimensional selection box.
/// Drawing these edges before the building body allows the body to sit between the rear
/// edges and the front edges drawn by Draw_Post_Render. The box turns yellow while a
/// limpet mine is attached and black while the building sits below ground.
/// </summary>
void TechnoClass::Draw_Pre_Render(Point2D const & point, Rect const & cliprect) const
{
	if (RTTI == RTTI_BUILDING && IsSelected && RTTI != RTTI_INFANTRY) {
		int color = WHITE;
		if (LimpetType.Any()) {
			color = YELLOW;
		}
		if (HeightAGL < -4) {
			color = BLACK;
		}
		Coord dim = TClass->Lepton_Dimensions();
		dim.X /= 2;
		dim.Y /= 2;
		color = NormalDrawer->Convert_Pixel(color);
		Coord center = Center_Coord();
		Draw_Double_Selection_Bracket(center + Coord(-dim.X, -dim.Y, 0), center + Coord(-dim.X, -dim.Y, dim.Z), color);
		Draw_Double_Selection_Bracket(center + Coord(-dim.X, -dim.Y, 0), center + Coord(dim.X, -dim.Y, 0), color);
		Draw_Double_Selection_Bracket(center + Coord(-dim.X, -dim.Y, 0), center + Coord(-dim.X, dim.Y, 0), color);
		Draw_Double_Selection_Bracket(center + Coord(-dim.X, -dim.Y, dim.Z), center + Coord(-dim.X, dim.Y, dim.Z), color);
		Draw_Double_Selection_Bracket(center + Coord(-dim.X, -dim.Y, dim.Z), center + Coord(dim.X, -dim.Y, dim.Z), color);
	}
}


bool TechnoClass::Is_Owned_By_View(void) const
{
	return(Watched_House() != NULL ? House == Watched_House() : IsOwnedByPlayer);
}


/// <summary>
/// Checks whether the player may be shown indicators drawn over this object.
/// This mirrors the entitlement the mouse applies when it resolves what it is pointing at, so
/// that an indicator drawn without a selection never reveals more than a selection would.
/// </summary>
bool TechnoClass::Is_Decoration_Visible(void) const
{
	if (!Is_Owned_By_View()) {
		if ((Cloak == CLOAKED && !Is_Sensed_By_Player()) || TClass->IsInvisible) {
			return(false);
		}
	}

	if (Map.Is_Shrouded(Center_Coord()) && MainWindow != NULL) {
		return(false);
	}

	if (RTTI == RTTI_BUILDING) {
		BuildingClass const * building = (BuildingClass const *)this;

		if (!Is_Owned_By_View() && ((building->Is_Faded_Out() && !Is_Sensed_By_Player()) || building->Class->IsInvisibleInGame)) {
			return(false);
		}

		// Buildings reach the post render hook even while fogged, unlike the mobile objects the
		// renderer skips outright.
		if (Scen->Special.IsFogOfWar && building->IsFogged) {
			return(false);
		}
	}

	return(true);
}


/// <summary>
/// Checks whether this object stands where a building screens it from view, so that a marker
/// shows where it is (TechnoClass::Update, 0x6F9E50). Aircraft, objects whose type has
/// CanBeHidden=no, and objects that are cloaked, disguised or out of the map never count.
/// </summary>
bool TechnoClass::Is_Hidden_Behind_Building(void) const
{
	if (!TClass->IsCanBeHidden || RTTI == RTTI_AIRCRAFT || IsInLimbo) {
		return(false);
	}
	if (Visual_Character() != VISUAL_NORMAL) {
		return(false);
	}
	return(Map[Center_Coord()].Is_Covered());
}


/// <summary>
/// Returns the point this object's pips run from: the near corner of the footprint for a
/// building or core defender, and a fixed offset below the center for anything else.
/// </summary>
Point2D TechnoClass::Pip_Origin(Point2D const & point) const
{
	UnitClass const * unit = (RTTI == RTTI_UNIT) ? As_UnitClass() : NULL;

	if (RTTI == RTTI_BUILDING || (unit != NULL && unit->Class->IsCoreDefender)) {
		Point3D dim = TClass->Lepton_Dimensions();
		Coord corner = dim - Point3D(dim.X / 2, dim.Y / 2, dim.Z / 2);
		corner.X = -corner.X;
		corner.Z = 0;
		return(point + TacticalMap->Coord_To_Pixel_Absolute(corner));
	}

	return(point + Point2D(-10, 10));
}


/// <summary>
/// Draws this object's condition indicator.
/// Buildings and core defenders get a pip bar laid along the near edge of their footprint;
/// everything else gets a row of health pips, framed by the familiar select box graphic
/// while the object is selected.
/// </summary>
void TechnoClass::Draw_Health_Bar(Point2D const & xpoint, Rect const & cliprect) const
{
	UnitClass const * unit = (RTTI == RTTI_UNIT) ? As_UnitClass() : NULL;

	if (RTTI == RTTI_BUILDING || (unit != NULL && unit->Class->IsCoreDefender)) {

		/*
		 * Build the screen-space pip bar from the object's lepton dimensions.
		 */
		HeightAGL;

		Point3D dim = TClass->Lepton_Dimensions();

		Point3D half(dim.X / 2, dim.Y / 2, dim.Z / 2);

		/*
		 * The "dim - half" difference is computed for all three components and Z is
		 * then replaced with the full height, so the Z store below is dead.
		 */
		Coord coord = dim - half;
		coord.X = -coord.X;
		coord.Z = dim.Z;

		/*
		 * The X sign flips around the Y flips are redundant -- the paired negations
		 * are dead load/neg/neg/store sequences.
		 */
		Point2D p0 = TacticalMap->Coord_To_Pixel_Absolute(coord);
		coord.X = -coord.X;
		coord.Y = -coord.Y;
		coord.X = -coord.X;
		Point2D p1 = TacticalMap->Coord_To_Pixel_Absolute(coord);

		int barlen = (p0.Y - p1.Y) / 2;

		int n = (int)(HealthRatio * (double)barlen);
		if (n <= 1) {
			n = 1;
		}
		if (n >= barlen) {
			n = barlen;
		}

		int condcolor = 1;
		if (HealthRatio <= Rule->ConditionYellow) {
			condcolor = 2;
		}
		if (HealthRatio <= Rule->ConditionRed) {
			condcolor = 4;
		}

		int ybase = 2 - 2 * barlen;

		Point2D point;
		int index;

		Draw_Select_Box(*this, xpoint, cliprect, true);

		bool const pips_hidden = TClass->Display.IsHealthPipsHidden;
		int yoff = 0;
		int xoff = 0;
		for (index = 0; index < n && !pips_hidden; index++) {
			point.X = xpoint.X + p0.X + 4 * barlen + 3;
			point.Y = xpoint.Y + p0.Y + ybase + 2;
			point.X -= xoff;
			point.Y -= yoff;
			Draw_Shape(*LogicalSurface, *NormalDrawer, (ShapeSet const *)ObjectTypeClass::PipShapes, condcolor, point, cliprect, ShapeFlags_Type(SHAPE_WIN_REL|SHAPE_CENTER));
			xoff += 4;
			yoff -= 2;
		}

		yoff = -2 * n;
		xoff = 4 * n;
		for (index = n; index < barlen && !pips_hidden; index++) {
			point.X = xpoint.X + p0.X + 4 * barlen + 3;
			point.Y = xpoint.Y + p0.Y + ybase + 2;
			point.X -= xoff;
			point.Y -= yoff;
			Draw_Shape(*LogicalSurface, *NormalDrawer, (ShapeSet const *)ObjectTypeClass::PipShapes, 0, point, cliprect, ShapeFlags_Type(SHAPE_WIN_REL|SHAPE_CENTER));
			xoff += 4;
			yoff -= 2;
		}

		// A Phobos shield draws its pips beside the first health pip, six pixels left and three up.
		Shield.Draw_Building_Bar(Point2D(xpoint.X + p0.X + 4 * barlen + 3 - 6, xpoint.Y + p0.Y + ybase + 2 - 3), barlen, cliprect);
		Draw_Object_Numbers(*this, xpoint, cliprect);

	} else {

		Draw_Select_Box(*this, xpoint, cliprect, true);

		int delta = TClass->PixelSelectionBracketDelta;
		Point2D offset;
		int health_bar_count;

		if (RTTI == RTTI_INFANTRY) {
			if (IsSelected) {
				Draw_Shape(*LogicalSurface, *NormalDrawer, (ShapeSet const *)ObjectTypeClass::PipBorderShapes, 1, xpoint + Point2D(11, delta - 25), cliprect, ShapeFlags_Type(SHAPE_ALPHA|SHAPE_WIN_REL|SHAPE_CENTER));
			}
			offset = Point2D(-5, delta - 24);
			health_bar_count = 8;
		} else {
			if (IsSelected) {
				Draw_Shape(*LogicalSurface, *NormalDrawer, (ShapeSet const *)ObjectTypeClass::PipBorderShapes, 0, xpoint + Point2D(1, delta - 26), cliprect, ShapeFlags_Type(SHAPE_ALPHA|SHAPE_WIN_REL|SHAPE_CENTER));
			}
			offset = Point2D(-15, delta - 25);
			health_bar_count = 17;
		}

		int n = (int)(HealthRatio * (double)health_bar_count);
		if (n <= 1) {
			n = 1;
		}
		if (n >= health_bar_count) {
			n = health_bar_count;
		}

		int shapenum = 16;
		if (HealthRatio <= Rule->ConditionYellow) {
			shapenum = 17;
		}
		if (HealthRatio <= Rule->ConditionRed) {
			shapenum = 18;
		}

		Point2D point;
		for (int index = 0; index < n && !TClass->Display.IsHealthPipsHidden; index++) {
			point.X = xpoint.X + offset.X;
			point.Y = offset.Y + xpoint.Y;
			point.X += 2 * index;
			Draw_Shape(*LogicalSurface, *NormalDrawer, (ShapeSet const *)ObjectTypeClass::PipShapes, shapenum, point, cliprect, ShapeFlags_Type(SHAPE_WIN_REL|SHAPE_CENTER));
		}

		Shield.Draw_Bar(this, xpoint, cliprect);
		Draw_Object_Numbers(*this, xpoint, cliprect);
	}
}


#if 0
/***********************************************************************************************
 * TechnoClass::Draw_It -- Draws the health bar (if necessary).                                *
 *                                                                                             *
 *    This routine will draw the common elements for techno type objects. This element is      *
 *    the health bar. The main game object has already been rendered by the time this          *
 *    routine is called.                                                                       *
 *                                                                                             *
 * INPUT:   x,y   -- The coordinate of the center of the unit.                                 *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   10/17/1994 JLB : Created.                                                                 *
 *   10/26/94   JLB : Knows about radar scanned cells.                                         *
 *   12/13/1994 JLB : Clips health bar against map edge.                                       *
 *   01/23/1995 JLB : Dynamic selected object rectangle.                                       *
 *=============================================================================================*/
void TechnoClass::Draw_It(int x, int y, int /*WindowNumberType*/ window) const
{
	//assert(IsActive);

	/*
	**	Tells the door logic that it has been drawn.
	*/
	((TechnoClass *)this)->Clear_Redraw_Flag();

	if (IsSelected) {
		GraphicViewPortClass draw_window(	LogicPage->Get_Graphic_Buffer(),
														WindowList[window][WINDOWX] + LogicPage->Get_XPos(),
														WindowList[window][WINDOWY] + LogicPage->Get_YPos(),
														WindowList[window][WINDOWWIDTH],
														WindowList[window][WINDOWHEIGHT]);


		/*
		**	The infantry select box should be a bit higher than normal.
		*/
		if (RTTI == RTTI_INFANTRY) {
			y -= 6;
		}

		if (RTTI == RTTI_BUILDING && ((BuildingTypeClass const &)Class_Of()).Type == STRUCT_BARRACKS) {
			y -= 5;
		}

		/*
		**	Fetch the dimensions of the object. These dimensions will be used to draw
		**	the selection box and the health bar.
		*/
		int width,height;
		Class_Of().Dimensions(width, height);

		if (Strength && (House->Is_Ally(PlayerPtr) || Rule.IsHealthBar)) {
			fixed	ratio = Health_Ratio();
			int	pwidth;		// Pixel width of bar interior.
			int	color;		// The color to give the interior of the bargraph.

			int xx = x-width/2;
			int yy = y-(height/2);

			/*
			**	Draw the outline of the bargraph.
			*/
			draw_window.Remap(xx+1, yy+1, width-1, 3-1, Map.FadingShade);
			draw_window.Draw_Rect(xx, yy, xx+width-1, yy+3, BLACK);

			/*
			**	Determine the width of the interior strength
			**	graph.
			*/
			pwidth = (width-2) * ratio;

			pwidth = std::clamp(pwidth, 1, width-2);

			color = LTGREEN;
			if (ratio <= Rule->ConditionYellow) {
				color = YELLOW;
			}
			if (ratio <= Rule->ConditionRed) {
				color = RED;
			}
			draw_window.Fill_Rect(xx+1, yy+1, xx+pwidth, yy+(3-1), color);
		}

		/*
		**	Draw the selected object graphic.
		*/
		if (IsSelected) {
			int lx = width/2;
			int ly = height/2;
			int dx = width/5;
			int dy = height/5;
			int fudge = (House->Is_Ally(PlayerPtr) || Rule.IsHealthBar) ? 4 : 0;
			if (What_Am_I() == RTTI_VESSEL) {
				lx = width / 2;
			}

			// Upper left corner.
			draw_window.Draw_Line(x-lx, fudge+y-ly, x-lx+dx, fudge+y-ly, WHITE);
			draw_window.Draw_Line(x-lx, fudge+y-ly, x-lx, fudge+y-ly+dy, WHITE);

			// Upper right corner.
			draw_window.Draw_Line(x+lx, fudge+y-ly, x+lx-dx, fudge+y-ly, WHITE);
			draw_window.Draw_Line(x+lx, fudge+y-ly, x+lx, fudge+y-ly+dy, WHITE);

			// Lower right corner.
			draw_window.Draw_Line(x+lx, y+ly, x+lx-dx, y+ly, WHITE);
			draw_window.Draw_Line(x+lx, y+ly, x+lx, y+ly-dy, WHITE);

			// Lower left corner.
			draw_window.Draw_Line(x-lx, y+ly, x-lx+dx, y+ly, WHITE);
			draw_window.Draw_Line(x-lx, y+ly, x-lx, y+ly-dy, WHITE);
			if (House->Is_Ally(PlayerPtr) || SpiedBy[PlayerPtr]) {
				Draw_Pips((x-lx)+5, y+ly-3, window);
			}
		}
	}
}
#endif


/// <summary>
/// Performs the limbo process for a techno object.
/// This routine handles the bookkeeping an owned object must undo as it leaves the map. It
/// drops out of its house's active tracking, hands back the threat it was contributing to
/// the cell it occupied, and stops being tracked on radar.
/// </summary>
/// <returns>bool; Was the object limboed?</returns>
bool TechnoClass::Limbo(void)
{
	if (IsRadarTracked) {
		Radar_Untrack();
	}

	if (TClass->IsOpenTopped) {
		Cargo.For_Each_Attached([](FootClass * passenger) {
			passenger->Assign_Target(NULL);
		});
	}

	Release_Warp();

	Stop_Gattling_Sound();
	Stop_Turret_Sound();

	AttachedEffects.Limbo(this);
	Shield.Limbo();
	LaserTrails.Reset();

	if (!IsInLimbo) {
		House->Tracking_Active_Remove(this, false);
		HousesType owner = Owner();
		if (ThreatPosed > 0) {
			FootClass * foot = As_FootClass();
			if (foot) {
				Map[foot->LastAdjacencyCell].Adjust_Threat(owner, -ThreatPosed);
			} else {
				Get_Cell_Ptr()->Adjust_Threat(owner, -ThreatPosed);
			}
			ThreatPosed = 0;
		}
	}
	return(BASECLASS::Limbo());
}


/***********************************************************************************************
 * TechnoClass::Unlimbo -- Performs unlimbo process for all techno type objects.               *
 *                                                                                             *
 *    This routine handles the common operation between techno objects when they are           *
 *    unlimboed. This includes revealing the map.                                              *
 *                                                                                             *
 * INPUT:   coord    -- The coordinate to unlimbo object at.                                   *
 *                                                                                             *
 *          dir (optional) -- initial facing direction for this object                         *
 *                                                                                             *
 * OUTPUT:  bool; Was the unlimbo successful?                                                  *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   11/14/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
bool TechnoClass::Unlimbo(Coord const & coord, Dir256 dir)
{
	IsInOpenToppedTransport = false;
	Set_Ref(this, Transporter, NULL);

	if (BASECLASS::Unlimbo(coord, dir)) {

		// As TechnoClass::Unlimbo (0x6F6CA0), the lock is set only once the object is placed.
		IsLocked = Map.In_Local_Radar(coord.As_Cell());

		if (!IsActive) {
			return(true);
		}

		if (TClass->AutoDeath.Is_Set()) {
			IsAutoDeathTracked = true;
		}

		// A mind control primary weapon holds up to its Damage in units (TechnoClass::Init, 0x6F3F40).
		WeaponTypeClass const * primary = Get_Class_Weapon_Data(0)->Weapon;
		if (!CaptureManager && primary != NULL && primary->WarheadPtr != NULL && primary->WarheadPtr->IsMindControl) {
			CaptureManager.emplace(this, primary->Attack, primary->IsInfiniteMindControl);
		}
		if (!TemporalImUsing && primary != NULL && primary->WarheadPtr != NULL && primary->WarheadPtr->IsTemporal) {
			TemporalImUsing.emplace(this);
		}
		if (!SpawnManager && TClass->Spawns != NULL && TClass->SpawnsNumber > 0) {
			SpawnManager.emplace(this, TClass->Spawns, TClass->SpawnsNumber, TClass->SpawnRegenRate, TClass->SpawnReloadRate);
		}
		if (!SlaveManager && TClass->Enslaves != NULL && TClass->SlavesNumber > 0) {
			SlaveManager.emplace(this, TClass->Enslaves, TClass->SlavesNumber, TClass->SlaveRegenRate, TClass->SlaveReloadRate);
		}
		if (!ParasiteImUsing && Is_Foot() && primary != NULL && primary->WarheadPtr != NULL && primary->WarheadPtr->IsParasite) {
			ParasiteImUsing.emplace(this);
		}

		Spread_Targeting(*this);

		House->Tracking_Active_Add(this, false);
		PrimaryFacing.Set(dir);
		BarrelPitch.Set(DIR_E << 8);
		BarrelPitch.Set_Desired(DirType(DIR_E) - DirType(Dir256(TClass->FireAngle)));
		// A soldier's idle mode can order a jump, which then clears its destination cell (TechnoClass::Unlimbo, 0x6F6E1B).
		IsBeingPlaced = (RTTI == RTTI_INFANTRY);
		Enter_Idle_Mode(true);
		IsBeingPlaced = false;
		if (Ready_To_Commence()) {
			Commence();
		}

		SightIncrease = Get_Sight_Bonus(coord);

		if (!Map.In_Local_Radar(coord.As_Cell())) {
			Forget_Human_Discovery();
		}

		HousesType owner = Owner();
		ThreatPosed = Risk();
		Get_Cell_Ptr()->Adjust_Threat(owner, ThreatPosed);

		RadarPos = Map.Coord_To_Radar_Pixel(PositionCoord, true);

		if (ActLike == HOUSE_NONE) {
			ActLike = House->ActLike;
		}

		return(true);
	}
	return(false);
}


/// <summary>
/// Fetches the extra sight range earned by height.
/// An object raised off the ground can see further than one on it. This routine works out
/// how much further, and is used when the object is unlimboed onto the map.
/// </summary>
/// <param name="coord">The coordinate whose height the bonus is derived from.</param>
/// <returns>Returns with the amount to add to this object's sight range.</returns>
int TechnoClass::Get_Sight_Bonus(Coord const & coord) const
{
	return(10 * (coord.Z / Rule->LeptonsPerSightIncrease));
}


/// <summary>
/// Works out the extra range a firer on higher ground has against the target, as gamemd's
/// FUN_006F6F60 does. Every ElevationIncrement levels the firer's cell stands above the
/// target's cell are worth ElevationIncrementBonus cells, up to ElevationBonusCap cells; the
/// whole height difference is then added on for a direct-fire weapon, so its bonus is the
/// length of that range step combined with the drop to the target; an arcing weapon, which is
/// ranged by flat distance, gets the range step alone (FUN_006F70E0).
/// </summary>
/// <param name="target">The target being ranged.</param>
/// <param name="withheight">Should the height difference be combined with the range step?</param>
/// <returns>int; The extra range in leptons, or 0 when either side is off the ground.</returns>
int TechnoClass::Elevation_Range_Bonus(AbstractClass const * target, bool withheight) const
{
	if (!On_Ground() || !target->On_Ground() || Rule->ElevationIncrement == 0) {
		return(0);
	}

	// A cell's height counts a bridge deck on it as four more levels (CellClass, 0x487D50).
	CellClass const & mycell = Map[Center_Coord()];
	CellClass const & theircell = Map[target->Center_Coord()];
	int levels = (mycell.Height + (mycell.IsBridgeDeck ? 4 : 0)) - (theircell.Height + (theircell.IsBridgeDeck ? 4 : 0));
	if (levels < 0) {
		levels = 0;
	}

	double cells = (levels / Rule->ElevationIncrement) * Rule->ElevationIncrementBonus;
	if (!(cells < Rule->ElevationBonusCap)) {
		cells = Rule->ElevationBonusCap;
	}
	int across = (int)cells * CELL_LEPTON_W;
	if (!withheight) {
		return(across);
	}
	int down = levels * LEVEL_LEPTON_H;
	return(Gamemd_Length_2D(across, down));
}


/***********************************************************************************************
 * TechnoClass::In_Range -- Determines if specified target is within weapon range.             *
 *                                                                                             *
 *    This routine is used to compare the distance to the specified target with the range      *
 *    of the weapon. If the target is outside of weapon range, then false is returned.         *
 *                                                                                             *
 * INPUT:   target   -- The target to check if it is within weapon range.                      *
 *                                                                                             *
 *          which    -- Which weapon to use in determining range. 0=primary, 1=secondary.      *
 *                                                                                             *
 * OUTPUT:  bool; Is the specified target within weapon range?                                 *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   11/14/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
bool TechnoClass::In_Range(AbstractClass * target, int which) const
{
	if (target == NULL) {
		return(true);
	}

	WeaponTypeClass * weapon = Get_Class_Weapon_Data(which)->Weapon;

	// An AreaFire weapon always reaches the firer's own cell, where its shots land.
	if (weapon != NULL && weapon->IsAreaFire && target == &Map[Get_Cell()]) {
		return(true);
	}

	Coord coord = Fire_Origin(target, weapon);

	int bonus = 0;

	// A garrison fires as far as its structure allows. The occupant weapon's Range and AirRangeBonus have no part in it (TechnoClass::InRange, 0x6F727A).
	if (weapon != NULL && Is_Firing_Garrison()) {
		bonus = static_cast<BuildingClass const *>(this)->Occupy_Range() * CELL_LEPTON_W - weapon->Range - (target->In_Air() ? TClass->AirRangeBonus : 0);
	}

	// A bunkered vehicle and a passenger of an open-topped transport reach farther (TechnoClass::InRange, 0x6F72A2).
	if (Is_Bunkered()) {
		bonus += Rule->BunkerWeaponRangeBonus * CELL_LEPTON_W;
	}
	if (IsInOpenToppedTransport) {
		// The transport's OpenTopped.RangeBonus and the passenger's OpenTransport.RangeBonus both apply (Phobos).
		int const transport = Transporter != NULL ? Transporter->TClass->OpenToppedRangeBonus.value_or(Rule->OpenToppedRangeBonus) : Rule->OpenToppedRangeBonus;
		bonus += (transport + TClass->OpenTransportRangeBonus.value_or(Rule->OpenTransportRangeBonus)) * CELL_LEPTON_W;
	}

	// A projectile SubjectToElevation reaches farther from higher ground (TechnoClass::InRange, 0x6F7398 and 0x6F7473).
	if (weapon != NULL && weapon->Bullet != NULL && weapon->Bullet->IsSubjectToElevation) {
		bonus += Elevation_Range_Bonus(target, !weapon->Bullet->IsArcing);
	}

	FiringReach reach;
	if (weapon != NULL && !Is_Firing_Garrison()) {
		reach = Firing_Reach(*this, target, *weapon);
	}
	return(TClass->In_Range(coord, target, weapon, bonus + reach.Extra, reach.Minimum));
}


// The coordinate a shot at the target starts from: the range and the line of fire both measure from it.
Coord TechnoClass::Fire_Origin(AbstractClass const * target, WeaponTypeClass const * weapon) const
{
	Coord coord = Center_Coord();
	if (weapon != NULL && weapon->IsCellRangefinding) {
		coord = Map[Get_Cell()].Center_Coord();
		if (IsOnBridge) {
			coord.Z += BRIDGE_LEPTON_HEIGHT;
		}
	}
	if (In_Air()) {
		coord.Z = target->Center_Coord().Z;
	}
	return(coord);
}


// Finds the first cell on the line that stops the projectile, in the order gamemd samples it (TrajectoryHelper::FindFirstObstacle, 0x4CC100).
// The line is sampled once per cell step from the source. A SubjectToCliffs projectile stops four levels above the source cell or higher;
// a SubjectToWalls one stops at a wall cell that is not the target's, unless the source is higher than the target or the wall belongs to an ally
// of the owner under AlliedWallTransparency (TrajectoryHelper::GetObstacle, 0x4CC360).
static CellClass * Find_Projectile_Obstacle(Coord const & source, Coord const & target, BulletTypeClass const * bullet, HouseClass const * owner)
{
	if (!bullet->IsSubjectToCliffs && !bullet->IsSubjectToWalls) {
		return(NULL);
	}

	Cell const sourcecell = source.As_Cell();
	Cell const targetcell = target.As_Cell();
	int const steps = std::max(abs(sourcecell.X - targetcell.X), abs(sourcecell.Y - targetcell.Y));
	if (steps <= 0) {
		return(NULL);
	}

	CellClass const * const from = &Map[sourcecell];
	CellClass const * const to = &Map[targetcell];
	int const dx = (target.X - source.X) / steps;
	int const dy = (target.Y - source.Y) / steps;
	int const dz = (target.Z - source.Z) / steps;

	for (int index = 0; index < steps; index++) {
		Coord const at(source.X + index * dx, source.Y + index * dy, source.Z + index * dz);
		CellClass * cell = &Map[at];

		if (bullet->IsSubjectToCliffs && cell->Height - from->Height >= 4) {
			return(cell);
		}
		if (!bullet->IsSubjectToWalls || cell == to || cell->Overlay == OVERLAY_NONE || !OverlayTypes[cell->Overlay]->IsWall) {
			continue;
		}
		if (from->Height > to->Height) {
			continue;
		}
		if (Rule->IsAlliedWallTransparency && cell->Owner != HOUSE_NONE && cell->Owner < Houses.Count() && owner->Is_Ally(Houses[cell->Owner])) {
			continue;
		}
		return(cell);
	}
	return(NULL);
}


// Range plus line of fire: the test a weapon makes before firing or approaching (TechnoClass::IsCloseEnough, 0x6F77B0).
// A wall or cliff on the line stops a shot only when its projectile is SubjectToWalls or SubjectToCliffs.
bool TechnoClass::Is_Close_Enough(AbstractClass * target, int which) const
{
	if (!In_Range(target, which)) {
		return(false);
	}
	if (target == NULL) {
		return(true);
	}
	WeaponTypeClass const * weapon = Get_Class_Weapon_Data(which)->Weapon;
	return(Clear_Line_Of_Fire(Fire_Origin(target, weapon), target, weapon));
}


bool TechnoClass::Is_Close_Enough_With_Selected_Weapon(AbstractClass * target) const
{
	return(Is_Close_Enough(target, What_Weapon_Should_I_Use(target)));
}


// Tests the line from the source to the target's center for walls and cliffs (FUN_006F7220, 0x6F7220; TrajectoryHelper::FindFirstImpenetrableObstacle, 0x4CC310).
// A wall at a connecting-wall index does not block a warhead that destroys walls (Wall=yes). A weapon with Range=-2 has no line test.
bool TechnoClass::Clear_Line_Of_Fire(Coord const & source, AbstractClass const * target, WeaponTypeClass const * weapon) const
{
	if (target == NULL || weapon == NULL || weapon->Bullet == NULL || weapon->Range == -2 * CELL_LEPTON_W) {
		return(true);
	}

	CellClass * obstacle = Find_Projectile_Obstacle(source, target->Center_Coord(), weapon->Bullet, House);
	if (obstacle == NULL) {
		return(weapon->Bullet->Terrain_Obstacle(source, target->Center_Coord(), true) == NULL
			&& (!weapon->Bullet->IsSubjectToGround || !Is_Line_Below_Ground(source, target, weapon)));
	}
	return(obstacle->Has_Wall_Or_Gate() && weapon->WarheadPtr != NULL && weapon->WarheadPtr->IsWallDestroyer);
}


/// <summary>
/// Does the straight line from the muzzle to the target dip below the ground (Phobos SubjectToGround)? The muzzle is
/// predicted from the cell the firer stands on, with the firer turned to face the target, so the answer does not change as
/// the firer turns. A structure, an aircraft, a passenger, and a target in the air are never blocked. A burst weapon is
/// measured from the centre line.
/// </summary>
bool TechnoClass::Is_Line_Below_Ground(Coord const & source, AbstractClass const * target, WeaponTypeClass const * weapon) const
{
	Coord const goal = target->Center_Coord();
	if (!Is_Foot() || In_Air() || target->In_Air() || Transporter != NULL) {
		return(false);
	}

	CellClass const & cell = Map[source];
	Coord const base = IsOnBridge ? cell.Center_Coord() + Coord(0, 0, BRIDGE_LEPTON_HEIGHT) : cell.Center_Coord();
	int const which = What_Weapon_Should_I_Use(const_cast<AbstractClass *>(target));
	TPoint3D<int> const flh = Weapon_FLH(which);
	bool const centre_line = Get_Class_Weapon_Data(which)->Weapon == weapon && weapon->Burst != 1;

	Matrix3D matrix;
	matrix.Make_Identity();
	matrix.Rotate_Z(-(float)Sim_Atan2((double)(goal.Y - base.Y), (double)(goal.X - base.X)));
	if (TClass->IsTurretEquipped) {
		matrix.Translate_X(TClass->TurretOffset);
	}
	matrix.Translate(flh.X, centre_line ? 0 : flh.Y, flh.Z);
	Vector3 const offset = matrix * Vector3(0, 0, 0);
	Coord const muzzle = base + Coord(offset.X, -offset.Y, offset.Z);

	Cell const from = muzzle.As_Cell();
	Cell const to = goal.As_Cell();
	int const steps = std::max(abs(from.X - to.X), abs(from.Y - to.Y));
	// One sample per cell step, from the muzzle to the target's own cell, each a whole-lepton step from the last.
	Coord step(0, 0, 0);
	if (steps > 0) {
		double const stride = 1.0 / steps;
		step = Coord((int)((goal.X - muzzle.X) * stride), (int)((goal.Y - muzzle.Y) * stride), (int)((goal.Z - muzzle.Z) * stride));
	}
	Coord at = muzzle;
	for (int index = 0; index <= steps; index++) {
		if (at.Z < Map.Get_Height_GL(at)) {
			return(true);
		}
		at += step;
	}
	return(false);
}


/***********************************************************************************************
 * TechnoClass::In_Range -- Determines if the specified coordinate is within range.            *
 *                                                                                             *
 *    Use this routine to determine if the specified coordinate is within weapon range.        *
 *                                                                                             *
 * INPUT:   coord    -- The coordinate to examine against the object to determine range.       *
 *                                                                                             *
 *          which    -- The weapon to consider when determining range. 0=primary, 1=secondary. *
 *                                                                                             *
 * OUTPUT:  bool; Is the weapon within range?                                                  *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   03/16/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
bool TechnoClass::In_Range(Coord const & coord, int which) const
{
	return(In_Range(&Map[coord], which));
}


/***********************************************************************************************
 * TechnoClass::Area_Modify -- Determine the area scan modifier for the cell.                  *
 *                                                                                             *
 *    This routine scans around the cell specified and if there are any friendly buildings     *
 *    nearby, the multiplier return value will be reduced. If there are no friendly buildings  *
 *    nearby, then the return value will be 1. It checks to see if the primary weapon is       *
 *    supposed to perform this scan and if so, the scan will be performed. Otherwise the       *
 *    default value is quickly returned.                                                       *
 *                                                                                             *
 * INPUT:   cell  -- The cell where the potential target lies. An area around this cell will   *
 *                   be scanned for friendly buildings.                                        *
 *                                                                                             *
 * OUTPUT:  Returns with the multiplier to be multiplied by the potential target score value.  *
 *          For less opportune targets, the multiplier fraction will be less than one. For     *
 *          all other cases, it will return the default value of 1.                            *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   08/23/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
double TechnoClass::Area_Modify(Cell const & cell) const
{
	Perf_Count(PERF_COUNT_AREA_MODIFY);
//	assert(PrimaryWeapon != NULL);
	if (PrimaryWeapon == NULL || !PrimaryWeapon->IsSupressed) return(1);

	int crange = Rule->SupressRadius / CELL_LEPTON;
	double odds = 1;

	for (int radius = 1; radius < crange; radius++) {

		/*
		**	Scan the top and bottom rows of the "box".
		*/
		for (int x = -radius; x <= radius; x++) {
			Cell newcell;

			if (cell.X + x < Map.MapRect.X) continue;
			if (cell.X + x >= (Map.MapRect.X+Map.MapRect.Width)) continue;

			if ((cell.Y - radius) >= Map.MapRect.Y) {
				newcell = cell + Cell(x, -radius);
				BuildingClass const * building = Map[newcell].Cell_Building();
				if (building != NULL && House->Is_Ally(building)) {
					odds /= 2;
				}
			}

			if ((cell.Y + radius) < (Map.MapRect.Y+Map.MapRect.Height)) {
				newcell = cell + Cell(x, radius);
				BuildingClass const * building = Map[newcell].Cell_Building();
				if (building != NULL && House->Is_Ally(building)) {
					odds /= 2;
				}
			}
		}

		/*
		**	Scan the left and right columns of the "box".
		*/
		for (int y = -(radius-1); y < radius; y++) {
			Cell newcell;

			if ((cell.Y + y) < Map.MapRect.Y) continue;
			if ((cell.Y + y) >= (Map.MapRect.Y+Map.MapRect.Height)) continue;

			if ((cell.X - radius) >= Map.MapRect.X) {
				newcell = cell + Cell(-radius, y);
				BuildingClass const * building = Map[newcell].Cell_Building();
				if (building != NULL && House->Is_Ally(building)) {
					odds /= 2;
				}
			}

			if ((cell.X + radius) < (Map.MapRect.X+Map.MapRect.Width)) {
				newcell = cell + Cell(radius, y);
				BuildingClass const * building = Map[newcell].Cell_Building();
				if (building != NULL && House->Is_Ally(building)) {
					odds /= 2;
				}
			}
		}
	}
	return(odds);
}


/// <summary>
/// Whether this object treats the object given as an enemy when it picks a target, though the object is a civilian: one of a
/// MultiplayPassive house, attacking an object of this object's house or an ally, while [CombatDamage] AutoRepel is set for a
/// computer house or PlayerAutoRepel for a human one (Ares).
/// </summary>
bool TechnoClass::Is_Repelled_Civilian(TechnoClass const * object) const
{
	if (!object->House->Class->IsMultiplayPassive || object->TarCom == NULL) {
		return(false);
	}
	bool const repel = House->Is_Human_Player() ? Rule->IsPlayerAutoRepel : Rule->IsAutoRepel;
	return(repel && House->Is_Ally(object->TarCom));
}


namespace
{

// The object whose target scan is under way and whether its weapons heal. A scan only reads the scanner, so
// Combat_Damage gives one answer for all of it.
struct TargetScanState
{
	TechnoClass const * Scanner = NULL;
	bool Heals = false;
	bool StandsOnCells = false;
};


// Whether the map holds a cell where the object is and one under its centre, so that a read of the map at
// either does not move the scratch cell for locations off the map.
bool Stands_On_Cells(TechnoClass const * techno)
{
	return(Map.Holds_Cell(techno->PositionCoord) && Map.Holds_Cell(techno->Center_Coord()));
}

TargetScanState CurrentTargetScan;

class TargetScanScope
{
	public:
		explicit TargetScanScope(TechnoClass const * scanner) : Outer(CurrentTargetScan)
		{
			CurrentTargetScan = TargetScanState{ scanner, scanner->Combat_Damage() < 0, Stands_On_Cells(scanner) };
		}
		~TargetScanScope() { CurrentTargetScan = Outer; }

	private:
		TargetScanState Outer;
};

bool Weapons_Heal(TechnoClass const * techno)
{
	return(techno == CurrentTargetScan.Scanner ? CurrentTargetScan.Heals : techno->Combat_Damage() < 0);
}

bool Scanner_Stands_On_Cells(TechnoClass const * techno)
{
	return(techno == CurrentTargetScan.Scanner ? CurrentTargetScan.StandsOnCells : Stands_On_Cells(techno));
}

}


/// <summary>
/// Whether Passes_Candidate_Tests refuses the candidate as an ally without reading a cell. Every test ahead of the
/// alliance test only refuses, so the answer is known from the alliance test once the three that read the map are
/// out: the zone of a candidate on a bridge, the land under one for LandTargeting=2, and the sensors over a cloaked
/// one. A healer, a renovator, an AttackFriendlies type and a berserk object do not refuse an ally there.
/// </summary>
bool TechnoClass::Refuses_Ally_Unread(TechnoClass const * object, int zone, bool engineer) const
{
	return(!IsBerzerk && !Attacks_Friends() && !engineer && !Weapons_Heal(this)
		&& (zone == -1 || !object->IsOnBridge) && TClass->LandTargeting != 2 && object->Cloak != CLOAKED
		&& House->Is_Ally(object));
}


/// <summary>
/// The range test of a target scan: whether the candidate is within the range of the scan. A range of zero asks
/// for the reach of the weapon chosen against the candidate, with a clear line past walls and cliffs
/// (TechnoClass::IsCloseEnough through 0x6F7220), or for ThreatRange when the object has no weapon.
/// </summary>
/// <param name="which">The weapon chosen against the candidate. It is read only for a range of zero.</param>
bool TechnoClass::Is_Within_Scan_Range(int range, TechnoClass const * object, int which) const
{
	// An airborne candidate is measured on the ground plane, a candidate on the ground in all three axes (TechnoClass::Evaluate_Object, 0x6F7CA0).
	int const dist = object->In_Air() ? Point2D(Center_Coord()).Gamemd_Distance_To(Point2D(object->Center_Coord())) : Distance_To(object);
	if (range > 0) {
		return(dist <= range);
	}
	if (!Is_Weapon_Equipped()) {
		return(dist <= TClass->ThreatRange);
	}
	return(Is_Close_Enough((TechnoClass *)object, which));
}


/// <summary>
/// Whether the weapon chosen against a candidate of a target scan would pick it up: its warhead acquires the
/// candidate's armor, and its CanTarget, CanTargetHouses and attached effect requirements allow the candidate (Phobos).
/// </summary>
bool TechnoClass::Weapon_Acquires(TechnoClass const * object, int which) const
{
	WeaponTypeClass const * weapon = Get_Class_Weapon_Data(which)->Weapon;
	if (weapon == NULL) {
		return(true);
	}
	if (weapon->WarheadPtr != NULL && !weapon->WarheadPtr->Can_Passive_Acquire(object->Targeting_Armor(weapon->WarheadPtr))) {
		return(false);
	}
	if (object->Is_Iron_Curtained() && !Acquires_Curtained(*weapon)) {
		return(false);
	}
	return(weapon->Allows_Target(this, object));
}


// AutoTarget.IronCurtained (Phobos). It is for human players; a computer player goes by CanTarget.IronCurtained alone.
bool TechnoClass::Acquires_Curtained(WeaponTypeClass const & weapon) const
{
	return(!House->Is_Human_Player() || weapon.Keys.IsAcquiringCurtained.value_or(Rule->WeaponDefault.IsAcquiringCurtained));
}


bool TechnoClass::Acquires_Harmless(TechnoClass const * structure) const
{
	bool const fallback = House->Is_Human_Player() ? Rule->TechnoKeys->IsAcquiringHarmless : Rule->TechnoKeys->IsComputerAcquiringHarmless;
	// The weapon is chosen only when one of them has the key.
	if (!Has_Weapon_That([](WeaponTypeClass const & weapon) {return(weapon.Keys.IsAcquiringHarmless.has_value());})) {
		return(fallback);
	}
	WeaponTypeClass const * const weapon = Get_Class_Weapon_Data(What_Weapon_Should_I_Use(const_cast<TechnoClass *>(structure)))->Weapon;
	return(weapon != NULL ? weapon->Keys.IsAcquiringHarmless.value_or(fallback) : fallback);
}


/// <summary>
/// Whether this object attacks its allies: AttackFriendlies of the weapon it has for the target, or else of its type (Phobos).
/// Without a target, whether one of its weapons or its type does.
/// </summary>
bool TechnoClass::Attacks_Friends(TechnoClass const * target) const
{
	if (!Has_Weapon_That([](WeaponTypeClass const & weapon) {return(weapon.Keys.IsAttackingFriends.has_value());})) {
		return(TClass->IsAttackFriendlies);
	}
	if (target == NULL) {
		return(TClass->IsAttackFriendlies || Has_Weapon_That([](WeaponTypeClass const & weapon) {return(weapon.Keys.IsAttackingFriends.value_or(false));}));
	}
	WeaponTypeClass const * const weapon = Get_Class_Weapon_Data(What_Weapon_Should_I_Use(const_cast<TechnoClass *>(target)))->Weapon;
	return(weapon != NULL ? weapon->Keys.IsAttackingFriends.value_or(TClass->IsAttackFriendlies) : TClass->IsAttackFriendlies);
}


/// <summary>
/// Whether the range test of a weapon reads cells along the line of its shot: the projectile is one that walls,
/// cliffs or the ground stop. Any other weapon has Is_Within_Scan_Range and Weapon_Acquires read the map only
/// under the two objects, each at its position and at its centre.
/// </summary>
bool TechnoClass::Range_Test_Reads_Line(int which) const
{
	WeaponTypeClass const * weapon = Get_Class_Weapon_Data(which)->Weapon;
	BulletTypeClass const * bullet = weapon != NULL ? weapon->Bullet : NULL;
	return(bullet != NULL && (bullet->IsSubjectToWalls || bullet->IsSubjectToCliffs || bullet->IsSubjectToGround));
}


/// <summary>
/// Whether a soldier of a computer house in a multiplayer game can take a structure by capture or occupation, which makes an
/// insignificant structure of a neutral house a target for it (TechnoClass::Evaluate_Object, 0x6F838E).
/// </summary>
bool TechnoClass::May_Take_Structure(TechnoClass const * object) const
{
	if (House->Is_Human_Player() || Session.Type == GAME_NORMAL || RTTI != RTTI_INFANTRY || object->RTTI != RTTI_BUILDING) {
		return(false);
	}
	InfantryClass const * const infantry = static_cast<InfantryClass const *>(this);
	// A team that defends the base leaves them alone (0x6F82C5 and 0x6F83E4).
	if (infantry->Team != NULL && infantry->Team->Class->IsBaseDefense) {
		return(false);
	}
	BuildingClass const * const building = static_cast<BuildingClass const *>(object);
	return((building->Class->IsNeedsEngineer && infantry->Class->IsEngineer && building->House != House) || building->Can_Be_Occupied_By(infantry));
}


bool TechnoClass::Passes_Before_Disguise_Roll(ThreatType method, int mask, int range, TechnoClass const * object, int zone, bool engineer, std::optional<int> & object_index) const
{
	// Most candidates of a scan near a base are allies, so they are refused ahead of the other tests.
	// OPENYR_ALLY_CANDIDATE_CHECK=1 runs the tests for them as well and logs "ALLY CANDIDATE CHECK DIFFERENCE" when
	// one passes or a test moves the scratch cell for locations off the map.
	static bool const checked = Environment_Is_Set("OPENYR_ALLY_CANDIDATE_CHECK");
	bool const refused = object != NULL && Refuses_Ally_Unread(object, zone, engineer);
	if (refused && !checked) {
		return(false);
	}
	Cell const scratch = checked ? Off_Map_Cell_Logic_Location() : Cell();
	bool const passes = Passes_Candidate_Tests(method, mask, range, object, zone, engineer, object_index);
	if (refused && (passes || scratch != Off_Map_Cell_Logic_Location())) {
		DebugString("ALLY CANDIDATE CHECK DIFFERENCE %s for %s frame %d\n", object->TClass->Name(), TClass->Name(), Frame);
	}
	return(passes);
}


bool TechnoClass::Passes_Candidate_Tests(ThreatType method, int mask, int range, TechnoClass const * object, int zone, bool engineer, std::optional<int> & object_index) const
{
	/*
	**	An object in limbo can never be a valid target.
	*/
	if (object == NULL || object == this || object->IsInLimbo || object->Strength == 0) {
		return(false);
	}

	/*
	**	Quickly eliminate all unit types that are not allowed according to the mask
	**	value.
	*/
	RTTIType otype = object->RTTI;
	if (!((1 << otype) & mask) && (!(mask & 2) || !object->Considered_Vehicle())) {
		return(false);		// Mask failure.
	}

	// The weapon selection against object is made at most once for the tests below, and the caller keeps the answer.
	auto weapon_index_for_object = [&]() {
		if (!object_index) {
			object_index = What_Weapon_Should_I_Use((AbstractClass *)object);
		}
		return(*object_index);
	};

	/*
	**	If the object is not within the desired zone, then ignore it, but only if
	**	zone checking is desired. Most candidates of a map-wide scan fail here, so the zone is judged first.
	*/
	if (!Zone_Allows_Target(*this, *object, zone)) {
		return(false);
	}

	// With LandTargeting=2, an object picks no target on its own that is on the ground in a cell other
	// than water, a beach included. An order can still set one (TechnoClass::Evaluate_Object, 0x6F7CA0).
	if (TClass->LandTargeting == 2 && object->On_Ground() && object->Get_Cell_Ptr()->Land_Type() != LAND_WATER) {
		return(false);
	}

	/*
	**	If the object is cloaked, then it isn't a legal target.
	*/
	if (object->Cloak == CLOAKED) {
		if (!Map.Is_Sensed(object->Center_Coord(), House) && House != object->House) {
			return(false);
		}
	}

	if (!object->IsLocked) {
		return(false);
	}

	/*
	**	If the object is in a "harmless" state, then don't bother to consider it
	**	a threat.
	*/
	if (object->Current_Mission_Control().IsNoThreat) {
		return(false);
	}

	if (object->HeightAGL < -20 && !(method & THREAT_UNDERGROUND)) {
		return(false);
	}

	/*
	**	Friendly units are never considered a good target. Bail if this
	**	object is a friend.  Unless we're a medic, of course.  But then,
	**	only consider it a target if it's injured.
	*/
	if (object->Is_Spared_After_Capture(this)) {
		return(false);
	}
	if (!IsBerzerk && House->Is_Ally(object) && !Attacks_Friends(object)) {
		if (Weapons_Heal(this) || engineer) {
			if (object->HealthRatio == Rule->ConditionGreen) {
				return(false);
			}
			if (Weapons_Heal(this)) {
				if (object->RTTI == RTTI_AIRCRAFT) {
					if (object->HeightAGL > 0) {
						return(false);
					}
					if (Map[object->Center_Coord()].Cell_Building()) {
						return(false);
					}
				} else if (!Can_Heal(object)) {
					return(false);
				}
			}
		} else {
			return(false);
		}
	}

	if (Scen->Special.IsHarvesterImmune) {
		if (Rule->HarvesterUnit.Is_In_List((UnitTypeClass const *)object->Class_Of())) {
			return(false);
		}
	}

	/*
	**	If the object is further away than allowed, bail. The weapon's own refusals follow the range test. They
	**	come ahead of it when both tests read the map only where it holds a cell: neither then moves the scratch
	**	cell for locations off the map, and a refusal leaves everything as the range test would have. The cells
	**	are looked for before the weapon is chosen, as the range test reads the candidate's cell before that.
	**	OPENYR_ACQUIRE_ORDER_CHECK=1 runs the range test for such a refusal as well and logs
	**	"ACQUIRE ORDER CHECK DIFFERENCE" when it moves the scratch cell.
	*/
	bool const weapon_first = range == 0 && Is_Weapon_Equipped() && Scanner_Stands_On_Cells(this) && Stands_On_Cells(object)
		&& !Range_Test_Reads_Line(weapon_index_for_object());
	if (weapon_first && !Weapon_Acquires(object, weapon_index_for_object())) {
		static bool const checked = Environment_Is_Set("OPENYR_ACQUIRE_ORDER_CHECK");
		if (checked) {
			Cell const scratch = Off_Map_Cell_Logic_Location();
			Is_Within_Scan_Range(range, object, weapon_index_for_object());
			if (scratch != Off_Map_Cell_Logic_Location()) {
				DebugString("ACQUIRE ORDER CHECK DIFFERENCE %s for %s frame %d\n", object->TClass->Name(), TClass->Name(), Frame);
			}
		}
		return(false);
	}

	if (range >= 0 && !Is_Within_Scan_Range(range, object, range == 0 && Is_Weapon_Equipped() ? weapon_index_for_object() : 0)) {
		return(false);
	}

	if (!weapon_first && Is_Weapon_Equipped() && !Weapon_Acquires(object, weapon_index_for_object())) {
		return(false);
	}

	/*
	**	If the object is not visible, then bail. Human controlled units
	**	are always considered to be visible.
	*/
	if (House->Is_Player_Control() && !object->IsOwnedByPlayer && !object->DiscoveredBy[PlayerPtr] && Session.Type == GAME_NORMAL && object->RTTI != RTTI_AIRCRAFT) {
		return(false);
	}

	if (object->RTTI == RTTI_BUILDING && ((BuildingClass *)object)->Class->IsInvisibleInGame) {
		return(false);
	}

	// A CivilianEnemy type, or a civilian that AutoRepel turns on, is a target even when its owner is a neutral house (Ares).
	if (Session.Type != GAME_NORMAL && object->House->Class->IsMultiplayPassive && !Session.Options.AttackNeutralUnits && !object->TClass->IsCivilianEnemy
		&& !Is_Repelled_Civilian(object)) {
		return(false);
	}

	/*
	**	An insignificant unit is no automatic target for any house. An insignificant building of a passive
	**	house is one only for infantry that may take it (TechnoClass::Evaluate_Object, 0x6F7CA0).
	*/
	if (object->TClass->IsInsignificant && (object->MindControlledBy == NULL || !Rule->PhobosGeneral.IsControlledInsignificantTarget)
		&& (object->RTTI != RTTI_BUILDING || object->House->Class->IsMultiplayPassive) && !Is_Repelled_Civilian(object)
		&& !May_Take_Structure(object)) {
		return(false);
	}

	/*
	**	Determine if the target is theoretically allowed to be a target. If
	**	not, then bail.
	*/
	TechnoTypeClass const * tclass = object->TClass;
	if (!tclass->IsLegalTarget) {
		return(false);		// Legality failure.
	}

	if (tclass->IsTrain && RTTI == RTTI_INFANTRY && ((InfantryClass *)this)->Class->IsVehicleThief) {
		return(false);
	}

	// An unarmed thief that may not break mind control has no use for a controlled vehicle.
	if (RTTI == RTTI_INFANTRY && !Is_Weapon_Equipped() && ((InfantryClass const *)this)->Is_Theft_Refused(object)) {
		return(false);
	}

	// A disguise defeats the scan unless this type, or the rules for a computer house, see through it.
	// A spy that looks like a friend to this house is passed over, as InfantryClass::IsDisguisedAs decides.
	if (otype == RTTI_INFANTRY && (((InfantryTypeClass const *)tclass)->IsDisguised || object->Looks_Friendly_To(House))) {
		if (!Techno_Type_Class()->IsDetectDisguise && (!Rule->AIDetectDisguise || House->Is_Human_Player())) {
			return(false);
		}
	}

	// This test selects a weapon and is the costly one, so it runs after every pure rejection above.
	/*
	**	A candidate the weapon chosen against it cannot fire at is no threat, such as an airborne
	**	aircraft for a weapon without AA. Capture, occupy and tech scans skip this test (TechnoClass::Evaluate_Object, 0x6F7CA0).
	*/
	if (!(method & (THREAT_CAPTURE|THREAT_OCCUPIABLE|THREAT_TECH))
		&& Can_Fire(const_cast<TechnoClass *>(object), weapon_index_for_object()) == FIRE_ILLEGAL) {
		return(false);
	}

	return(true);
}


bool TechnoClass::Passes_Mirage_Roll(TechnoClass const * object) const
{
	// A disguised Mirage vehicle is picked only by a computer house, only while it blinks after a shot, and only on a
	// roll against DisabledDisguiseDetectionPercent for the house's difficulty (HouseClass+0x184, 0x6F8536). A
	// DetectDisguise type sees through the disguise.
	if (object->RTTI == RTTI_UNIT && !TClass->IsDetectDisguise) {
		UnitClass const * vehicle = static_cast<UnitClass const *>(object);
		if (vehicle->Is_Disguised_As(House)) {
			int const difficulty = House->Difficulty;
			int const percent = difficulty >= 0 && difficulty < Rule->DisabledDisguiseDetectionPercent.Count() ? Rule->DisabledDisguiseDetectionPercent[difficulty] : 0;
			if (House->Is_Human_Player() || !vehicle->Is_Blinking_Disguise() || Random_Pick(0, 99) > percent) {
				return(false);
			}
		}
	}

	return(true);
}


bool TechnoClass::Passes_After_Disguise_Roll(ThreatType method, TechnoClass const * object, bool engineer) const
{
	RTTIType otype = object->RTTI;
	TechnoTypeClass const * tclass = object->TClass;

	/*
	**	If only allowed to attack civilians, then eliminate all other types.
	*/
	if (method & THREAT_CIVILIANS) {
		object->Owner_HouseClass(); /// The result is unused.
		return(false);
	}

	/*
	**	If the scan is limited to capturable buildings only, then bail if the examined
	**	object isn't a capturable building.
	*/
	if ((method & THREAT_CAPTURE) && (otype != RTTI_BUILDING || !((BuildingTypeClass const *)tclass)->IsCaptureable)) {
		return(false);
	}

	/*
	**	SPECIAL CASE: Friendly units won't automatically fire on buildings
	**	if the building is not aggressive. That is, unless it is part of a team. A team
	**	is allowed to pick any target it so chooses.
	*/
	// An armed building that poses no threat (ThreatPosed=0, nobody inside) counts as unarmed (0x6F85D3-0x6F85EE).
	// AttackMove.Aggressive (Phobos) lifts the rule during an attack-move.
	// AttackNoThreatBuildings of the weapon decides in its place, for a computer house as well (Phobos).
	if ((!Is_Foot() || !((FootClass *)this)->Team != NULL) && !object->Considered_Vehicle() &&
			otype == RTTI_BUILDING &&
			(object->PrimaryWeapon == NULL || object->Risk() == 0) && !Is_Attack_Move_Aggressive() && !Acquires_Harmless(object)) {

		if (!engineer) {
			return(false);
		}
	}

	if (engineer) {
		if (object->RTTI != RTTI_BUILDING || (House->Is_Ally(object->House) && (object->HealthRatio > Rule->ConditionRed || !((BuildingClass *)object)->Class->Cost_Of(House)))) {
			return(false);
		}
	}

	/*
	**	If the search is restricted to Tiberium processing objects, then
	**	perform the special qualification check now.
	*/
	if (method & THREAT_TIBERIUM) {
		if (tclass->Capacity == 0) {
			return(false);
		}
	}

	CellClass * cell_this = &Map[Get_Coord()];
	CellClass * cell_that = &Map[object->Get_Coord()];
	if (IsOnBridge != object->IsOnBridge && cell_this->IsUnderBridge && cell_that->IsUnderBridge) {
		return(false);
	}

	bool webbysecondary = false;
	WarheadTypeClass const * wh = NULL;
	WeaponTypeClass const * secondary = SecondaryWeapon;
	if (secondary != NULL) {
		wh = secondary->WarheadPtr;
		if (wh != NULL && wh->IsWebby) {
			webbysecondary = true;
		}
	}

	if (!webbysecondary) {
		WeaponTypeClass const * primary = PrimaryWeapon;
		if (primary != NULL) {
			wh = primary->WarheadPtr;
		} else {
			wh = NULL;
		}
	}

	if (wh && wh->IsWebby) {
		if (object->RTTI == RTTI_INFANTRY) {
			InfantryClass const * infantry = dynamic_cast<const InfantryClass *>(object);
			if (infantry != NULL && infantry->ProneStruggleTimer > wh->WebDuration / 4) {
				return(false);
			}
		}
	}


	/*
	**	A VHPScan=Strong scan passes over a target whose estimated health is spent (TechnoClass::GreatestThreat's
	**	threat filter, 0x6F7CA0).
	*/
	if (TClass->VHPScan == VHP_SCAN_STRONG && object->EstimatedHealth < 1) {
		return(false);
	}

	return(true);
}


/***********************************************************************************************
 * TechnoClass::Evaluate_Object -- Determines score value of specified object.                 *
 *                                                                                             *
 *    This routine is used to determine the score value (value as a potential target) of the   *
 *    object specified. This routine will check the specified object for all the various       *
 *    legality checks that threat scanning requires. This is the main workhorse routine for    *
 *    target searching.                                                                        *
 *                                                                                             *
 * INPUT:   method   -- The threat method requested. This is a combined bitflag value that     *
 *                      not only specifies the kind of targets to consider, but how far away   *
 *                      they are allowed to be.                                                *
 *                                                                                             *
 *          mask     -- This is an RTTI mask to use for quickly eliminating object types.      *
 *                      The mask is created outside of this routine because this routine is    *
 *                      usually called from within a loop and this value is constant in that   *
 *                      context.                                                               *
 *                                                                                             *
 *          range    -- The range at which potential target objects are rejected.              *
 *                      0  = must be within weapon range.                                      *
 *                      >0 = must be within this lepton distance.                              *
 *                      <0 = range doesn't matter.                                             *
 *                                                                                             *
 *          object   -- Pointer to the object itself.                                          *
 *                                                                                             *
 *          value    -- Reference to the value variable that this routine will fill in. The    *
 *                      higher the value the more likely this object will be selected as best. *
 *                                                                                             *
 *          zone     -- The zone restriction if any. A -1 means no zone check required.        *
 *                                                                                             *
 * OUTPUT:  Did the target pass all legality checks? If this value is returned true, then the  *
 *          value parameter will be filled in correctly.                                       *
 *                                                                                             *
 * WARNINGS:   This routine is time consuming. Don't call unless necessary.                    *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/30/1995 JLB : Created.                                                                 *
 *   07/14/1995 JLB : Forces SAM site to not fire on landed aircraft.                          *
 *   09/22/1995 JLB : Zone checking enabled.                                                   *
 *   10/05/1995 JLB : Gives greater weight to designated enemy house targets.                  *
 *   02/16/1996 JLB : Added additional threat checks.                                          *
 *=============================================================================================*/
bool TechnoClass::Evaluate_Object(ThreatType method, int mask, int range, TechnoClass const * object, int & value, int zone, Coord const & coord) const
{
	assert(object != NULL);

	Perf_Count(PERF_COUNT_OBJECT_EVALS);
	BENCH_SCOPE(BENCH_EVAL_OBJECT);

	bool engineer = Is_Renovator();

	std::optional<int> weapon_index;
	if (!Passes_Before_Disguise_Roll(method, mask, range, object, zone, engineer, weapon_index)) {
		return(false);
	}

	// The Mirage roll draws a random number. It stays between the two checks, so a candidate
	// that the first check rejects draws nothing.
	if (!Passes_Mirage_Roll(object)) {
		return(false);
	}

	if (!Passes_After_Disguise_Roll(method, object, engineer)) {
		return(false);
	}

	if (House->AdvancedAI != nullptr && RTTI != RTTI_BUILDING && AdvancedAIBlasts::Is_Unwise(*this, *object)) {
		return(false);
	}

	RTTIType otype = object->RTTI;
	TechnoTypeClass const * tclass = object->TClass;

	/*
	**	If this target value is better than the previously recorded best
	**	target value then record this target for possible return as the
	**	best.
	*/
	value = Target_Threat((TechnoClass *)object, coord, weapon_index);

	/*
	**	A VHPScan=Normal scan doubles a target at half strength or less, and halves a target whose
	**	estimated health is spent; a target above half strength is left alone (TechnoClass::GreatestThreat's
	**	threat filter, 0x6F7CA0). A VHPScan=Strong scan passes over a spent target before this point.
	*/
	if (TClass->VHPScan == VHP_SCAN_NORMAL) {
		if (object->EstimatedHealth < 1) {
			value /= 2;
		} else if (!(object->TClass->MaxStrength / 2 < object->EstimatedHealth)) {
			value *= 2;
		}
	}

	/*
	**	If the candidate object is owned by the designated enemy of this house, then
	**	give it a higher value. This will tend to gravitate attacks toward the main
	**	antagonist of this house.
	*/
	if (House->IsAllToHunt && House->Enemy != HOUSE_NONE && object->House != Houses[House->Enemy]) {
		value = 1;
	}

	/*
	**	If power plants are to be considered a greater threat, then increase
	**	their value here. Buildings that produce no power are not considered
	**	a threat.
	*/
	if ((method & THREAT_POWER) && otype == RTTI_BUILDING) {
		if (((BuildingTypeClass const *)tclass)->Power > 0) {
			value += ((BuildingTypeClass const *)tclass)->Power * 1000;
		} else {
			value = 0;
		}
	}

	/*
	**	A scan for structures soldiers can garrison counts only those, the more the better, and
	**	a scan for tech structures counts only those that need an engineer to capture.
	*/
	if (method & THREAT_OCCUPIABLE) {
		if (otype != RTTI_BUILDING || ((BuildingTypeClass const *)tclass)->MaxNumberOccupants < 1) {
			return(false);
		}
		value += ((BuildingTypeClass const *)tclass)->MaxNumberOccupants * 1000;
	}
	if (method & THREAT_TECH) {
		if (otype != RTTI_BUILDING || !((BuildingTypeClass const *)tclass)->IsNeedsEngineer) {
			return(false);
		}
		value += 1000;
	}

	/*
	**	If factories are to be considered a greater threat, then don't
	**	consider any non-factory building.
	*/
	if ((method & THREAT_FACTORIES) && otype == RTTI_BUILDING) {
		if (((BuildingTypeClass const *)tclass)->ToBuild == RTTI_NONE) {
			value = 0;
		}
	}

	/*
	**	If base defensive structures are to be considered a greater threat, then
	**	don't consider an unarmed building to be a threat.
	*/
	if (method & THREAT_BASE_DEFENSE) {
		if (object->PrimaryWeapon == NULL) {
			value = 0;
		}
	}

	/*
	**	Possibly cause a reduction of the target's value if it is nearby friendly
	**	structures and the primary weapon of this object is flagged for
	**	friendly fire supression special check logic.
	*/
	double areamod = Area_Modify(object->Center_Coord().As_Cell());
	if (areamod != 1) {
		value = areamod * value;
	}

	/*
	**	Lessen threat as a factor of distance.
	*/
	if (value) {
		value = std::max(1, value);
		if (IsCollectingThreats) {
			TechnoClass * candidate = const_cast<TechnoClass *>(object);
			if (std::none_of(ThreatCandidates.begin(), ThreatCandidates.end(), [candidate](std::pair<TechnoClass *, int> const & entry) { return(entry.first == candidate); })) {
				ThreatCandidates.emplace_back(candidate, value);
				Referrer_Added(this, candidate);
			}
		}
		return(true);
	}
	value = 0;
	return(false);
}


bool TechnoClass::Is_Mind_Controlled_Passenger(void) const
{
	return(Transporter != NULL && Transporter->TClass->IsOpenTopped && Transporter->MindControlledBy != NULL);
}


/// <summary>
/// Whether Evaluate_Cell finds nothing for this object in a cell whose occupiers all belong to its house or to
/// allies of it. Evaluate_Cell stops on an ally, and Passes_Before_Disguise_Roll lets one pass, only for a healer,
/// a renovator, an AttackFriendlies type, a berserk object and a mind-controlled passenger.
/// </summary>
bool TechnoClass::Scan_Passes_Allied_Cells(void) const
{
	return(!Weapons_Heal(this) && !Is_Renovator() && !Attacks_Friends() && !IsBerzerk && !Is_Mind_Controlled_Passenger());
}


/***********************************************************************************************
 * TechnoClass::Evaluate_Cell -- Determine the value and object of specified cell.             *
 *                                                                                             *
 *    This routine will examine the specified cell and return with the potential target        *
 *    object it contains and the value of it. Use this routine when searching for threats.     *
 *                                                                                             *
 * INPUT:   method   -- The scan method to use for target searching.                           *
 *                                                                                             *
 *          mask     -- Prebuilt mask of object RTTI types acceptable for scanning.            *
 *                                                                                             *
 *          range    -- Scan range limit to use for elimination purposes. This ensures that    *
 *                      objects in the "corner" of a square scan get properly discarded.       *
 *                                                                                             *
 *          object   -- Pointer to object pointer to be filled in with the object at this      *
 *                      cell as a valid target.                                                *
 *                                                                                             *
 *          value    -- Reference to the value of the object in this cell. It will be set      *
 *                      according to the object's value.                                       *
 *                                                                                             *
 *          zone     -- The zone restriction if any. A -1 means no zone check required.        *
 *                                                                                             *
 * OUTPUT:  Was a valid potential target found in this cell?                                   *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/19/1995 JLB : Created.                                                                 *
 *   09/22/1995 JLB : Zone checking enabled.                                                   *
 *=============================================================================================*/
bool TechnoClass::Evaluate_Cell(ThreatType method, int mask, Cell const & cell, int range, TechnoClass const * * object, int & value, int zone) const
{
	BStart(BENCH_EVAL_CELL);

	*object = NULL;
	value = 0;

	/*
	**	Fetch the techno object from the cell. If there is no
	**	techno object there, then bail.
	*/
	CellClass * cellptr = &Map[cell];

	/*
	**	Don't consider for evaluation a cell that is not within the same zone. Only
	**	perform this check if zone checking is required.
	*/
	if (zone != -1 && Map.Get_Cell_Zone(cell, TClass->MZone, true) != zone) {
		BEnd(BENCH_EVAL_CELL);
		return(false);
	}

	// A mind-controlled passenger of an open-topped transport stops on allies rather than enemies (TechnoClass::Evaluate_Cell, 0x6F8960).
	bool const mc_passenger = Is_Mind_Controlled_Passenger();

	ObjectClass const * tentative = cellptr->Cell_Occupier(true);
	TechnoClass * tech = NULL;
	if (tentative == NULL) {
		tentative = cellptr->Cell_Occupier(false);
	}

	while (tentative != NULL) {
		if (tentative != this) {
			tech = Dynamic_Cast<TechnoClass *>((ObjectClass *)tentative);
			if (tech) {
				if (Weapons_Heal(this)) {
					if (tech->HealthRatio < Rule->ConditionGreen && House->Is_Ally(tech)) break;
				} else {
					bool const ally = House->Is_Ally(tech);
					if ((!ally && !mc_passenger)
						|| Attacks_Friends()
						|| IsBerzerk
						|| (mc_passenger && ally)
						|| (RTTI == RTTI_INFANTRY
							&& ((((InfantryClass*)this)->Class->IsEngineer
								&& CurrentMission == MISSION_GUARD_AREA
								&& tech->HealthRatio <= Rule->ConditionRed
								&& tech->RTTI == RTTI_BUILDING
								&& ((BuildingClass*)tech)->Class->Cost_Of(tech->House) > 0)))) {

						break;
					}
				}
			}
		}
		tentative = tentative->Next;
	}

	if (tech == NULL) {
		BEnd(BENCH_EVAL_CELL);
		return(false);
	}
	*object = tech;
	Perf_Count(PERF_COUNT_CELL_CANDIDATES);

	PerfScope eval_scope(PERF_FRAME_THREAT_EVAL);
	bool result = Evaluate_Object(method, mask, range, tech, value);

	BEnd(BENCH_EVAL_CELL);
	return(result);
}


/***********************************************************************************************
 * TechnoClass::Evaluate_Just_Cell -- Evaluate a cell as a target by itself.                   *
 *                                                                                             *
 *    This will examine the cell (as if it contained no sentient objects) and determine a      *
 *    target value to assign to it. Typically, this is only useful for wall destroyable        *
 *    weapons when dealing with enemy walls.                                                   *
 *                                                                                             *
 * INPUT:   cell  -- The cell to examine and evaluate.                                         *
 *                                                                                             *
 * OUTPUT:  Returns with the target value to assign to this cell.                              *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/10/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
int TechnoClass::Evaluate_Just_Cell(Cell const & cell) const
{
	BStart(BENCH_EVAL_WALL);

	/*
	**	First, only computer objects are allowed to automatically scan for walls.
	*/
	if (House->Is_Human_Player()) {
		BEnd(BENCH_EVAL_WALL);
		return(0);
	}

	/*
	**	Even then, if the difficulty indicates that it shouldn't search for wall
	**	targets, then don't allow it to do so.
	*/
	if (!Rule->Diff[House->Difficulty].IsWallDestroyer) {
		BEnd(BENCH_EVAL_WALL);
		return(0);
	}

	/*
	**	Determine if, in fact, a wall is located at this cell location.
	*/
	CellClass const * cellptr = &Map[cell];
	if (cellptr->Overlay == OVERLAY_NONE || !OverlayTypes[cellptr->Overlay]->IsWall) {
		BEnd(BENCH_EVAL_WALL);
		return(0);
	}

	/*
	**	As a convenience to the target scanning logic, don't consider any wall to be
	**	a target if it isn't in range of the primary weapon.
	*/
	int primary = What_Weapon_Should_I_Use(&Map[cell]);
	if (!In_Range(cell, primary)) {
		BEnd(BENCH_EVAL_WALL);
		return(0);
	}

	/*
	**	See if the object has a weapon that can damage walls.
	*/
	if (PrimaryWeapon == NULL || PrimaryWeapon->WarheadPtr == NULL) {
		BEnd(BENCH_EVAL_WALL);
		return(0);
	}

	/*
	**	If the weapon cannot deal with ground based targets, then don't consider
	**	this a valid cell target.
	*/
	if (PrimaryWeapon->Bullet != NULL && !PrimaryWeapon->Bullet->IsAntiGround) {
		BEnd(BENCH_EVAL_WALL);
		return(0);
	}

	/*
	**	If the primary weapon cannot destroy a wall, then don't give the cell any
	**	value as a target.
	*/
	if (!PrimaryWeapon->WarheadPtr->IsWallDestroyer) {
		BEnd(BENCH_EVAL_WALL);
		return(0);
	}

	/*
	**	If this is a friendly wall, then don't attack it.
	*/
	if (cellptr->Owner == HOUSE_NONE || House->Is_Ally(Houses[cellptr->Owner])) {
		BEnd(BENCH_EVAL_WALL);
		return(0);
	}

	/*
	**	Since a wall was found, then return a value adjusted according to the range the wall
	**	is from the object. The greater the range, the lesser the value returned.
	*/
	BEnd(BENCH_EVAL_WALL);
	return(Weapon_Range(0) - Distance(cell));
}


/***********************************************************************************************
 * TechnoClass::Greatest_Threat -- Determines best target given search criteria.               *
 *                                                                                             *
 *    This routine will scan game objects looking for the best target. It is used by the       *
 *    general target searching processes. The type of target scan to perform is controlled     *
 *    by the method control parameter.                                                         *
 *                                                                                             *
 * INPUT:   method   -- The method control parameter is used to control the type of target     *
 *                      scan performed. It consists of a series of bit flags (see ThreatType)  *
 *                      that are combined to form the target scan desired.                     *
 *                                                                                             *
 * OUTPUT:  Returns the target value of a suitable target. If no target was found then the     *
 *          value TARGET_NONE is returned.                                                     *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   11/14/1994 JLB : Created.                                                                 *
 *   06/20/1995 JLB : Greatly optimized scan method.                                           *
 *   09/22/1995 JLB : Takes into account the zone (if necessary).                              *
 *   05/30/1996 JLB : Tighter elimination mask checking.                                       *
 *=============================================================================================*/
AbstractClass * TechnoClass::Greatest_Threat(ThreatType method, Coord const & coord, bool onlyenemy) const
{
	PerfScope threat_scope(PERF_FRAME_THREAT);
	Perf_Count(PERF_COUNT_THREATS);
	// A DistributedFire object keeps every target the scan accepts (TechnoClass::GreatestThreat, 0x6F8F80).
	IsCollectingThreats = TClass->IsDistributedFire;
	if (IsCollectingThreats) {
		for (auto const & entry : ThreatCandidates) {
			Referrer_Removed(this, entry.first);
		}
		ThreatCandidates.clear();
	}
	AbstractClass * result = Greatest_Threat_Scan(method, coord, onlyenemy);
	IsCollectingThreats = false;
	return(result);
}


AbstractClass * TechnoClass::Greatest_Threat_Scan(ThreatType method, Coord const & coord, bool onlyenemy) const
{
	BStart(BENCH_GREATEST_THREAT);

	ObjectClass const * bestobject = NULL;
	int bestval = -1;
	int zone = -1;

	TargetScan++;

	if (TClass->IsNoAutoFire && House->Is_Human_Player()) {
		BEnd(BENCH_GREATEST_THREAT);
		return(NULL);
	}

	/*
	**	Determine the zone that the target must be in. For aircraft and gunboats, they
	**	ignore zones since they either can fly over any zone or are designed to fire into
	**	other zones. If scanning for targets that are within range, then zone checking need
	**	not be performed -- range checking is much more thorough and effective.
	*/
	if (!(method & THREAT_RANGE) &&
		RTTI != RTTI_BUILDING &&
		RTTI != RTTI_AIRCRAFT) {

		zone = Map.Get_Cell_Zone(Center_Coord().As_Cell(), TClass->MZone, true);
	}

	/*
	**	Hack for dogs, 'cause they can only consider infantrymen to be a
	**	threat.  Medics also.
	*/
	TargetScanScope const scan_scope(this);
	if (RTTI == RTTI_INFANTRY) {
		if (Weapons_Heal(this)) {
			method = ThreatType(Heal_Threats()|(method & (THREAT_RANGE|THREAT_AREA)));
		} else if (((InfantryClass *)this)->Class->IsEngineer) {
			method = ThreatType(method & ~(THREAT_INFANTRY|THREAT_VEHICLES));
		}
	} else if (RTTI == RTTI_UNIT) {
		if (Weapons_Heal(this)) {
			method = ThreatType(Heal_Threats()|(method & (THREAT_RANGE|THREAT_AREA)));
		}
	}

	/*
	**	Build a quick elimination mask. If the RTTI of the object doesn't
	**	qualify with this mask, then we KNOW that it shouldn't be considered.
	*/
	int mask = 0;
	if (method & THREAT_CIVILIANS) mask |= ((1 << RTTI_BUILDING)|(1 << RTTI_INFANTRY)|(1 << RTTI_UNIT));
	if (method & THREAT_AIR) mask |= (1 << RTTI_AIRCRAFT);
	if (method & (THREAT_BUILDINGS|THREAT_FACTORIES|THREAT_POWER|THREAT_BASE_DEFENSE|THREAT_TIBERIUM|THREAT_CAPTURE|THREAT_OCCUPIABLE|THREAT_TECH)) mask |= (1 << RTTI_BUILDING);
	if (method & THREAT_INFANTRY) mask |= (1 << RTTI_INFANTRY);
	if (method & (THREAT_VEHICLES|THREAT_TIBERIUM)) mask |= (1 << RTTI_UNIT);

	/*
	**	Limit area target scans use a method where the actual map cells are
	**	examined for occupants. The occupant is then examined in turn. The
	**	best target within the area is returned as a target.
	*/
	if (method & (THREAT_AREA|THREAT_RANGE)) {
		int range = 0;
		if (method & THREAT_RANGE) {
			range = Threat_Range(0);
		} else {
			if (method & THREAT_AREA) {
				if (CurrentMission == MISSION_PATROL) {
					range = Threat_Range(2);
				} else {
					range = Threat_Range(1);
				}
			}
		}


		/*
		**	BG: Miserable hack to get the stupid doctor to actually do area
		**	guarding.
		*/
		if (Weapons_Heal(this) && CurrentMission == MISSION_GUARD) {
			range = CELL_LEPTON * 2;
		}

		int crange = range / CELL_LEPTON;
		if (range == 0) {
			// As TechnoClass::GreatestThreat (0x6F8DF0): a turreted, non-gattling object scans to the range
			// of its current weapon, so a gunner vehicle reaches the weapon its passenger's IFVMode names.
			if (TClass->Fires_Turret_Weapon()) {
				crange = Weapon_Range(std::max(CurrentWeaponNumber, 0)) / CELL_LEPTON;
			} else if (TClass->Picks_Of_Many_Weapons()) {
				for (int slot = 0; slot < TClass->Selectable_Slots(); slot++) {
					crange = std::max(crange, Weapon_Range(slot) / CELL_LEPTON);
				}
			} else {
				crange = std::max(Weapon_Range(0), Weapon_Range(1)) / CELL_LEPTON;
			}
			// The scan reaches AirRangeBonus farther, in whole cells (TechnoClass::GreatestThreat, 0x6F8DF0).
			crange += 1 + TClass->AirRangeBonus / CELL_LEPTON;
		}

		// A garrison searches one cell beyond its firing range (TechnoClass::GreatestThreat, 0x6F919F).
		if (Is_Firing_Garrison()) {
			crange = static_cast<BuildingClass const *>(this)->Occupy_Range() + 1;
		}
		Cell cell = coord.As_Cell();

		/*
		**	If aircraft are a legal target, then scan through all of them at this time.
		**	Scanning by cell is not possible for aircraft since they are not recorded
		**	at the cell level.
		*/
		if (method & THREAT_AIR) {
			Scan_Threats_Air(method, mask, range, onlyenemy, bestobject, bestval);
			if (Rule->PhobosKeys.IsFallingTargetingFixed && method == (THREAT_AIR|THREAT_RANGE)) {
				Scan_Threats_Falling(method, range, onlyenemy, bestobject, bestval);
			}
		}
		if (method & THREAT_UNDERGROUND) {
			Scan_Threats_Underground(method, range, onlyenemy, bestobject, bestval);
		}

		/*
		**	When scanning the ground, always consider landed aircraft as a valid
		**	potential target. This is only true if vehicles are considered a
		**	valid target. A landed aircraft is considered a vehicle.
		*/
		if (method & THREAT_VEHICLES) {
			mask |= (1 << RTTI_AIRCRAFT);
		}

		AbstractClass * found = NULL;
		if (Scan_Threats_Ring(method, mask, range, crange, cell, onlyenemy, zone, bestobject, bestval, found)) {
			return(found);
		}

	} else {
		Scan_Threats_Full(method, mask, onlyenemy, zone, coord, bestobject, bestval);
		if (method & THREAT_UNDERGROUND) {
			Scan_Threats_Underground(method, -1, onlyenemy, bestobject, bestval);
		}
	}

	BEnd(BENCH_GREATEST_THREAT);

	/*
	**	If a good target object was found, then return with the target value
	**	of it.
	*/
	return((ObjectClass *)bestobject);
}


void TechnoClass::Scan_Threats_Air(ThreatType method, int mask, int range, bool onlyenemy, ObjectClass const *& bestobject, int & bestval) const
{
	// An air scan takes In_Air objects, which gamemd's AircraftTrackerClass holds (TechnoClass::GreatestThreat, 0x6F8DF0).
	Perf_Count(PERF_COUNT_SCANS_AIR);
	int _mask = mask|(1 << RTTI_INFANTRY)|(1 << RTTI_UNIT);
	int value;
	int index;
	for (index = 0; index < Map.Layer[LAYER_TOP].Count(); index++) {
		TechnoClass * object = (TechnoClass *)Map.Layer[LAYER_TOP][index];

		if (object->RTTI == RTTI_AIRCRAFT || (object->RTTI == RTTI_INFANTRY && ((InfantryClass *)object)->Class->IsJumpJet) || (object->RTTI == RTTI_UNIT && object->In_Air())) {
			value = 0;
			if ((!(method & THREAT_ALLIES) || House->Is_Ally(object->House)) && object->In_Air() &&
				(!onlyenemy || object->House->HeapID == House->Enemy) &&
				Evaluate_Object(method, _mask, range, object, value)) {

				if (value > bestval) {
					bestobject = object;
					bestval = value;
				}
			}
		}
	}

	for (index = 0; index < Map.Layer[LAYER_AIR].Count(); index++) {
		TechnoClass * object = (TechnoClass *)Map.Layer[LAYER_AIR][index];

		if (object->RTTI == RTTI_INFANTRY || (object->RTTI == RTTI_UNIT && object->In_Air())) {
			value = 0;
			if ((!onlyenemy || object->House->HeapID == House->Enemy) &&
				(!(method & THREAT_ALLIES) || House->Is_Ally(object->House)) && object->In_Air() &&
				Evaluate_Object(method, _mask, range, object, value)) {

				if (value > bestval) {
					bestobject = object;
					bestval = value;
				}
			}
		}
	}
}


/// <summary>
/// Looks for a target among the objects that fall or sink on a parachute.
/// Adapted from Phobos (GPL-3.0), its FallingDownTargetingFix key.
/// </summary>
void TechnoClass::Scan_Threats_Falling(ThreatType method, int range, bool onlyenemy, ObjectClass const *& bestobject, int & bestval) const
{
	int const mask = (1 << RTTI_INFANTRY)|(1 << RTTI_UNIT)|(1 << RTTI_AIRCRAFT);
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass const * const object = Technos[index];
		int value = 0;
		if (object->IsFalling && !object->IsInLimbo && (!onlyenemy || object->House->HeapID == House->Enemy) &&
			Evaluate_Object(method, mask, range, object, value) && value > bestval) {

			bestobject = object;
			bestval = value;
		}
	}
}


/// <summary>
/// Looks for a target among the units that move below the ground, which no cell holds.
/// Adapted from Phobos (GPL-3.0), its AU key.
/// </summary>
void TechnoClass::Scan_Threats_Underground(ThreatType method, int range, bool onlyenemy, ObjectClass const *& bestobject, int & bestval) const
{
	int const mask = (1 << RTTI_INFANTRY)|(1 << RTTI_UNIT)|(1 << RTTI_AIRCRAFT);
	for (int index = 0; index < Map.Layer[LAYER_UNDERGROUND].Count(); index++) {
		TechnoClass const * const object = Map.Layer[LAYER_UNDERGROUND][index]->As_TechnoClass();
		int value = 0;
		if (object != NULL && (!onlyenemy || object->House->HeapID == House->Enemy) &&
			(!(method & THREAT_ALLIES) || House->Is_Ally(object->House)) &&
			Evaluate_Object(method, mask, range, object, value) && value > bestval) {

			bestobject = object;
			bestval = value;
		}
	}
}


bool TechnoClass::Scan_Threats_Ring(ThreatType method, int mask, int range, int crange, Cell const & cell, bool onlyenemy, int zone, ObjectClass const *& bestobject, int & bestval, AbstractClass *& found) const
{
	/*
	**	Radiate outward from the object's location, looking for the best
	**	target.
	*/
	Cell bestcell(0, 0);
	int bestcellvalue = 0;
	TechnoClass const * object;
	int value;

	// An air-only range scan skips the cell scan, as TechnoClass::GreatestThreat (0x6F8DF0) does for Air|Range.
	bool const scan_cells = method != (THREAT_AIR|THREAT_RANGE);
	if (scan_cells) {
		Perf_Count(PERF_COUNT_SCANS_RING);
	}
	PerfScope ring_scope(PERF_FRAME_THREAT_RING);
	// Evaluate_Just_Cell values walls only for a computer house at a wall-destroying difficulty, and only for a
	// first weapon that damages walls on the ground.
	bool const walls_count = !House->Is_Human_Player() && Rule->Diff[House->Difficulty].IsWallDestroyer
		&& PrimaryWeapon != NULL && PrimaryWeapon->WarheadPtr != NULL && PrimaryWeapon->WarheadPtr->IsWallDestroyer
		&& (PrimaryWeapon->Bullet == NULL || PrimaryWeapon->Bullet->IsAntiGround);
	// Evaluates one ring cell: its occupant, then the cell as a wall while no object has been found.
	// Evaluate_Cell finds nothing in a cell with no occupier, so an empty cell is not passed to it.
	// The occupancy filter skips the read of a cell it knows to be empty.
	Refresh_Cell_Occupancy();
	struct RingCellCount {
		int Cells = 0;
		~RingCellCount() { Perf_Count(PERF_COUNT_RING_CELLS, Cells); }
	} visited;
	// The cell owner filter passes over a cell that holds only this object's side, when that leaves nothing to find.
	static bool const owners_checked = Environment_Is_Set("OPENYR_CELL_OWNER_CHECK");
	Refresh_Cell_Owners();
	bool const passes_allies = Scan_Passes_Allied_Cells();
	HouseSet const allies = House->Allied_Houses();
	auto Visit_Cell_Occupiers = [&](Cell const & newcell) {
		bool const passed = passes_allies && allies != HouseSet::All() && Cell_May_Be_Owned_By(newcell).Is_Within(allies);
		if (passed && !owners_checked) {
			return;
		}
		CellClass const & cellref = Map[newcell];
		bool const occupied = cellref.Cell_Occupier(false) != NULL || cellref.Cell_Occupier(true) != NULL;
		HouseSet const noted = Cell_May_Be_Owned_By(newcell);
		Cell const scratch = Off_Map_Cell_Logic_Location();
		bool const evaluated = occupied && Evaluate_Cell(method, mask, newcell, range, &object, value, zone);
		if (owners_checked && ((passed && (evaluated || scratch != Off_Map_Cell_Logic_Location())) || !Read_Cell_Owners(cellref).Is_Within(noted))) {
			DebugString("CELL OWNER CHECK DIFFERENCE at %d,%d for %s frame %d\n", newcell.X, newcell.Y, TClass->Name(), Frame);
		}
		if (!occupied) {
			Note_Cell_Read_Empty(newcell);
		} else if (evaluated) {
			if (object != NULL && (!onlyenemy || object->House->HeapID == House->Enemy) &&
			(!(method & THREAT_ALLIES) || House->Is_Ally(object->House))) {
				if (bestval < value) {
					bestobject = object;
					bestval = value;
				}
			}
		} else if (passes_allies) {
			// Nothing was found among owners the filter took for possible enemies, so it may be out of date.
			Read_Cell_Owners(cellref);
		}
	};
	auto Visit_Ring_Cell = [&](Cell const & newcell) {
		if (Map.In_Radar(newcell)) {
			visited.Cells++;
			if (Cell_May_Be_Occupied(newcell)) {
				Visit_Cell_Occupiers(newcell);
			} else if (IsCellOccupancyChecked) {
				Check_Cell_Skipped_Empty(newcell);
			}
			if (bestobject == NULL && walls_count) {
				value = Evaluate_Just_Cell(newcell);
				if (bestcellvalue < value) {
					bestcellvalue = value;
					bestcell = newcell;
				}
			}
		}
	};

	/*
	 * Visits the cells of two opposite sides of the box that the filter does not know to be empty, in the order
	 * Visit_Ring_Cell would be called for them: by position along the sides, the near side's cell before the
	 * far side's. The sides are rows near_line and far_line, or columns when by_column is set.
	 */
	auto Walk_Ring_Sides = [&](bool by_column, int near_line, int far_line, int first, int last, auto && visit) {
		int const lines[2] = {near_line, far_line};
		int ends[2];
		int next[2];
		for (int side = 0; side < 2; side++) {
			int radar_first;
			int radar_last;
			Map.Radar_Span(lines[side], radar_first, radar_last);
			int const begin = std::max(first, radar_first);
			ends[side] = std::min(last, radar_last);
			visited.Cells += std::max(ends[side] - begin + 1, 0);
			next[side] = begin <= ends[side] ? Next_Cell_May_Be_Occupied(by_column, lines[side], begin, ends[side]) : ends[side] + 1;
		}
		while (next[0] <= ends[0] || next[1] <= ends[1]) {
			int const side = next[0] <= ends[0] && (next[1] > ends[1] || next[0] <= next[1]) ? 0 : 1;
			visit(by_column ? Cell(lines[side], next[side]) : Cell(next[side], lines[side]));
			next[side] = Next_Cell_May_Be_Occupied(by_column, lines[side], next[side] + 1, ends[side]);
		}
	};
	auto Walk_Ring_By_Sides = [&](int radius, auto && visit) {
		Walk_Ring_Sides(false, cell.Y - radius, cell.Y + radius, cell.X - radius, cell.X + radius, visit);
		Walk_Ring_Sides(true, cell.X - radius, cell.X + radius, cell.Y - radius + 1, cell.Y + radius - 1, visit);
	};
	auto Walk_Ring_By_Cells = [&](int radius, auto && visit) {
		for (int x = -radius; x <= radius; x++) {
			visit(cell + Cell(x, -radius));
			visit(cell + Cell(x, radius));
		}
		for (int y = -(radius-1); y < radius; y++) {
			visit(cell + Cell(-radius, y));
			visit(cell + Cell(radius, y));
		}
	};
	// With OPENYR_OCCUPANCY_CHECK=1 every ring is walked cell by cell, after a comparison with the walk by sides.
	auto Check_Ring_By_Sides = [&](int radius) {
		static std::vector<Cell> by_sides_cells;
		static std::vector<Cell> by_cells_cells;
		by_sides_cells.clear();
		by_cells_cells.clear();
		int const counted_before = visited.Cells;
		Walk_Ring_By_Sides(radius, [&](Cell const & newcell) { by_sides_cells.push_back(newcell); });
		int const counted_by_sides = visited.Cells - counted_before;
		visited.Cells = counted_before;
		int counted_by_cells = 0;
		Walk_Ring_By_Cells(radius, [&](Cell const & newcell) {
			if (Map.In_Radar(newcell)) {
				counted_by_cells++;
				if (Cell_May_Be_Occupied(newcell)) {
					by_cells_cells.push_back(newcell);
				}
			}
		});
		if (counted_by_sides != counted_by_cells || by_sides_cells != by_cells_cells) {
			DebugString("RING WALK CHECK DIFFERENCE at %d,%d radius %d frame %d\n", cell.X, cell.Y, radius, Frame);
		}
	};
	// Without walls to value or skipped cells to check, only the cells the filter leaves need a visit.
	bool const by_sides = !walls_count && !IsCellOccupancyChecked;

	for (int radius = 0; scan_cells && radius < crange; radius++) {

		bool const on_array = cell.X - radius >= 0 && cell.Y - radius >= 0 && cell.X + radius < MAP_CELL_W && cell.Y + radius < MAP_CELL_H;
		// The top and bottom rows of the box, then its left and right columns.
		if (by_sides && on_array) {
			Walk_Ring_By_Sides(radius, Visit_Cell_Occupiers);
		} else {
			if (IsCellOccupancyChecked && on_array) {
				Check_Ring_By_Sides(radius);
			}
			Walk_Ring_By_Cells(radius, Visit_Ring_Cell);
		}

		/*
		**	Bail early if a target has already been found and the range is at
		**	one of the breaking points (i.e., normal range or range * 2).
		*/
		if (bestobject != NULL && !Rule->TechnoKeys->IsSearchingFullRange) {
			if (radius == crange/4) {
				found = (ObjectClass *)bestobject;
				return(true);
			}
			if (radius == crange/2) {
				found = (ObjectClass *)bestobject;
				return(true);
			}
		}
		if (bestcell != CELL_NONE) {
			found = &Map[bestcell];
			return(true);
		}
	}
	return(false);
}


void TechnoClass::Scan_Threats_Full(ThreatType method, int mask, bool onlyenemy, int zone, Coord const & coord, ObjectClass const *& bestobject, int & bestval) const
{
	Perf_Count(PERF_COUNT_SCANS_FULL);
	/*
	**	A full map scan was requested. First scan through aircraft. The top map layer
	**	is NOT scanned since that layer will probably contain more bullets and animations
	**	than aircraft.
	*/
	int index;
	// AIAirTargetingFix (Phobos): with air targets wanted, one pass takes what is on the ground and in the air.
	bool const takes_air = Rule->PhobosKeys.IsAIAirTargetingFixed && (mask & (1 << RTTI_AIRCRAFT)) != 0;
	if ((mask & (1L << RTTI_AIRCRAFT)) && !Rule->PhobosKeys.IsAIAirTargetingFixed) {
		for (index = 0; index < Aircraft.Count(); index++) {
			TechnoClass * object = Aircraft[index];

			int value = 0;
			if ((!onlyenemy || object->House->HeapID == House->Enemy) &&
				(!(method & THREAT_ALLIES) || House->Is_Ally(object->House)) &&
				Evaluate_Object(method, mask, -1, object, value)) {

				if (value > bestval) {
					bestobject = object;
					bestval = value;
				}
			}
		}
	}

	/*
	**	When scanning the ground, always consider landed aircraft as a valid
	**	potential target. This is only true if vehicles are considered a
	**	valid target. A landed aircraft is considered a vehicle.
	*/
	if (method & THREAT_VEHICLES) {
		mask |= (1 << RTTI_AIRCRAFT);
	}

	/*
	**	Now scan through the entire ground layer. This is painful, but what other
	**	choice is there?
	*/
	for (index = 0; index < Technos.Count(); index++) {
			TechnoClass * object = Technos[index];

			int value = 0;
			if ((object->Layer == LAYER_GROUND || (takes_air && object->Layer != LAYER_UNDERGROUND)) &&
				(!onlyenemy || object->House->HeapID == House->Enemy) &&
				(!(method & THREAT_ALLIES) || House->Is_Ally(object->House)) &&
				Evaluate_Object(method, mask, -1, object, value, zone, coord)) {

				if (value > bestval) {
					bestobject = object;
					bestval = value;
				}
			}
		}
}


/***********************************************************************************************
 * TechnoClass::Owner -- Who is the owner of this object?                                      *
 *                                                                                             *
 *    Use this routine to examine this object and return who the owner is.                     *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns with the house number of the owner of this object.                         *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   12/09/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
HousesType TechnoClass::Owner(void) const
{
	return(House->HeapID);
}


/// <summary>
/// Returns the house that owns this techno object.
/// </summary>
/// <returns>HouseClass *; pointer to the owning house.</returns>
HouseClass * TechnoClass::Owner_HouseClass(void) const
{
	return(House);
}


/// <summary>
/// Returns the house this object was taken from by mind control, or its owner when no
/// mind control holds it (TechnoClass::GetOriginalOwner, 0x70F820). A unit that has
/// lost its controller's record returns NULL.
/// </summary>
HouseClass * TechnoClass::Original_Owner(void) const
{
	if (MindControlledBy != NULL) {
		return(MindControlledBy->CaptureManager ? MindControlledBy->CaptureManager->Original_Owner_Of(this) : NULL);
	}
	if (MindControlledByHouse != NULL) {
		return(OriginallyOwnedByHouse);
	}
	return(House);
}


/***********************************************************************************************
 * TechnoClass::Clicked_As_Target -- Sets the flash count for this techno object.              *
 *                                                                                             *
 *    Use this routine to set the flash count for the object. This flash count is the number   *
 *    of times the object will "flash". Typically it is called as a result of the player       *
 *    clicking on this object in order to make it the target of a move or attack.              *
 *                                                                                             *
 * INPUT:   count -- The number of times the object should flash.                              *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   12/09/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
void TechnoClass::Clicked_As_Target(int count)
{
	FlashCount = count;
}


/// <summary>
/// Determines whether this object's voxel library is loaded and usable.
/// Returns false if the voxel library is NULL or failed to load.
/// </summary>
/// <returns>bool; is the voxel library loaded successfully?</returns>
bool TechnoClass::Is_Voxel_Loaded(void) const
{
	if (TClass->Voxel.VoxLib == NULL) {
		return(false);
	}
	if (TClass->Voxel.VoxLib->Load_Failed()) {
		return(false);
	}
	return(true);
}


// A member of an aggressive team that is not a suicide team keeps scanning on a move order (CanOpportunityFire, 0x709290).
static bool Is_Aggressive_Team_Member(TechnoClass const * techno)
{
	FootClass const * foot = techno->Is_Foot() ? static_cast<FootClass const *>(techno) : NULL;
	return(foot != NULL && foot->Team != NULL && foot->Team->Class->IsAggressive && !foot->Team->Class->IsSuicide);
}


static void Show_Airstrike_Charging_Message(TechnoClass const * designator);


void TechnoClass::Call_Airstrike(AbstractClass * target)
{
	bool const elite = Veterancy.Is_Elite();
	AircraftTypeClass const * type = elite && TClass->EliteAirstrikeTeamType != NULL ? TClass->EliteAirstrikeTeamType : TClass->AirstrikeTeamType;
	int const count = elite ? TClass->EliteAirstrikeTeam : TClass->AirstrikeTeam;
	// While the last strike's planes are out, a flare on the strike's own target does nothing (AirstrikeClass::StartMission,
	// 0x41D830), planes with different ammunition are all recalled (AirstrikeClass::ResetTarget, 0x41DA20), and otherwise a
	// new target redirects those with ammunition left.
	if (!AirstrikePlanes.empty()) {
		if (target == AirstrikeTarget) {
			return;
		}
		int const ammo = AirstrikePlanes.front()->Ammo;
		if (std::any_of(AirstrikePlanes.begin(), AirstrikePlanes.end(), [ammo](AircraftClass const * plane) { return plane->Ammo != ammo; })) {
			Abort_Airstrike(false);
			return;
		}
		for (AircraftClass * plane : AirstrikePlanes) {
			if (plane->Ammo > 0 && plane->TarCom != target) {
				plane->Assign_Target(target);
				plane->Assign_Mission(MISSION_ATTACK);
			}
		}
		Mark_Airstrike_Target(target);
		Set_Ref(this, AirstrikeTarget, target->As_TechnoClass());
		return;
	}
	if (type != NULL && count > 0 && target->As_ObjectClass() != NULL && Is_Airstrike_Recharging_For(target)) {
		Show_Airstrike_Charging_Message(this);
	} else if (type != NULL && count > 0 && target->As_ObjectClass() != NULL) {
		Cell const cell = target->As_ObjectClass()->Center_Coord().As_Cell();
		// The whole strike starts around one edge cell, and the first plane that cannot be placed ends the call (HouseClass::SendAirstrikePlanes, 0x65E850).
		Cell const edge = Plane_Edge_Cell(type, House->Entry_Edge(), cell, false);
		for (int index = 0; index < count; index++) {
			AircraftClass * plane = House->Send_Plane(type, MISSION_ATTACK, cell, NULL, 0, target, NULL, Map.Nearby_Location(edge, SPEED_WINGED));
			if (plane == NULL) {
				break;
			}
			AirstrikePlanes.push_back(plane);
			Referrer_Added(this, plane);
			AirstrikesExist = true;
		}
		if (!AirstrikePlanes.empty()) {
			Mark_Airstrike_Target(target);
			Set_Ref(this, AirstrikeTarget, target->As_TechnoClass());
		}
		// The recharge starts when the last plane of this strike leaves (Retire_Airstrike_Planes), not at the call.
		if (House->Is_Player_Control()) {
			// The designator's VoiceAirstrikeAttack comes first, then the aircraft type's (Ares).
			VocType voice = Rule->AirstrikeAttackVoice;
			if (TClass->IsVoiceAirstrikeAttackSet) {
				voice = TClass->VoiceAirstrikeAttack;
			} else if (type->IsVoiceAirstrikeAttackSet) {
				voice = type->VoiceAirstrikeAttack;
			}
			Sound_Effect(voice);
		}
		DebugString("Airstrike: %s calls %d %s on %s\n", TClass->Name(), count, type->Name(), target->As_ObjectClass()->Class_Of()->Name());
		AUTOTEST_LOG("airstrike call %s frame %d planes %d\n", TClass->Name(), Frame, (int)AirstrikePlanes.size());
	}
}


/// <summary>
/// Drops the planes of this object's airstrike that are destroyed or in limbo. When the last one
/// goes, the next strike waits AirstrikeRechargeTime frames from this frame, or the elite time for
/// an elite object (AirstrikeClass::RemoveFromList, 0x41DC80).
/// </summary>
void TechnoClass::Retire_Airstrike_Planes(void)
{
	if (AirstrikePlanes.empty()) return;

	std::erase_if(AirstrikePlanes, [this](AircraftClass * plane) {
		bool const gone = plane == NULL || plane->IsInLimbo;
		if (gone) {
			Referrer_Removed(this, plane);
		}
		return(gone);
	});
	if (AirstrikePlanes.empty()) {
		Start_Airstrike_Recharge();
	}
}


/// <summary>
/// Ends the airstrike under way and sends its planes home (AirstrikeClass::ClearTarget, 0x41DB40).
/// If any plane is out of ammunition the whole strike is, then each plane gets the retreat mission
/// with no target or destination, and the designation on the structure lifts. A designator that is
/// lost while the strike is out also plays AirstrikeAbortSound to its owner (AirstrikeClass::
/// InvalidatePointer, 0x41D540) and forgets the planes. Losing the target structure, the designator
/// changing or dropping its target, or a new call while the planes have different ammunition only
/// recalls them, and the recharge then starts when the last plane has left.
/// </summary>
/// <param name="owner_lost">Is the designator itself leaving the game?</param>
void TechnoClass::Abort_Airstrike(bool owner_lost)
{
	Set_Ref(this, AirstrikeTarget, NULL);
	if (AirstrikePlanes.empty()) return;

	// The designator's VoiceAirstrikeAbort comes first, then the aircraft type's (Ares); an empty one plays nothing.
	VocType abort_sound = Rule->AirstrikeAbortSound;
	AircraftTypeClass const * plane_type = AirstrikePlanes.front() != NULL ? AirstrikePlanes.front()->Class : NULL;
	if (TClass->IsVoiceAirstrikeAbortSet) {
		abort_sound = TClass->VoiceAirstrikeAbort;
	} else if (plane_type != NULL && plane_type->IsVoiceAirstrikeAbortSet) {
		abort_sound = plane_type->VoiceAirstrikeAbort;
	}
	if (owner_lost && House != NULL && House->Is_Player_Control() && abort_sound != VOC_NONE) {
		Sound_Effect(abort_sound);
	}

	bool const out_of_ammo = std::any_of(AirstrikePlanes.begin(), AirstrikePlanes.end(), [](AircraftClass const * plane) { return plane->Ammo == 0; });
	for (AircraftClass * plane : AirstrikePlanes) {
		if (out_of_ammo) {
			plane->Ammo = 0;
		}
		plane->Assign_Mission(MISSION_RETREAT);
		plane->Assign_Target(NULL);
		plane->Assign_Destination(NULL, true);
	}
	AUTOTEST_LOG("airstrike abort %s planes %d owner lost %d sound %d\n", TClass->Name(), (int)AirstrikePlanes.size(), owner_lost ? 1 : 0, owner_lost ? (int)abort_sound : -1);
	Clear_Airstrike_Designation();
	// The planes stay listed until each leaves (0x41DC80), which starts the recharge. A lost designator drops them all and has no recharge to run.
	if (owner_lost) {
		Referrers_Removed(this, AirstrikePlanes);
		AirstrikePlanes.clear();
	}
}


/// <summary>
/// A designator that leaves the game abandons its airstrike (AirstrikeClass::InvalidatePointer, 0x41D540).
/// </summary>
void TechnoClass::Detach_All(bool all)
{
	if (all && !ObjectTeardown::Is_Active()) {
		Abort_Airstrike(true);
	}
	BASECLASS::Detach_All(all);
}


/// <summary>
/// Sets the frame the next airstrike can be called: AirstrikeRechargeTime frames from now, or the
/// elite time for an elite object. Called when the strike's last plane has left.
/// </summary>
void TechnoClass::Start_Airstrike_Recharge(void)
{
	AirstrikeReadyFrame = Frame + (Veterancy.Is_Elite() ? TClass->EliteAirstrikeRechargeTime : TClass->AirstrikeRechargeTime);
	AUTOTEST_LOG("airstrike recharge %s frame %d ready %d\n", TClass->Name(), Frame, AirstrikeReadyFrame);
}


/// <summary>
/// Whether this object's recharging airstrike refuses a call onto the target. With [General] AirstrikeRechargeAnyTarget=no only
/// a call on the last strike's target is refused (AirstrikeClass::CanFire, 0x41D7E0); otherwise every call is.
/// </summary>
bool TechnoClass::Is_Airstrike_Recharging_For(AbstractClass const * target) const
{
	if (!AirstrikePlanes.empty() || Frame >= AirstrikeReadyFrame) {
		return(false);
	}
	return(Rule->IsAirstrikeRechargeAnyTarget || target == AirstrikeTarget);
}


/// <summary>
/// Whether this designator of the player's lases a target that its recharging airstrike would refuse, so the recharge cue
/// draws its steady laser line. Only a target in range that the designator fires an Airstrike warhead at counts.
/// </summary>
bool TechnoClass::Shows_Airstrike_Recharge_Line(void) const
{
	if (House != PlayerPtr || TarCom == NULL || !TarCom->Is_Techno() || AirstrikeMarkedTarget != NULL || !Is_Airstrike_Recharging_For(TarCom)) {
		return(false);
	}
	int const which = What_Weapon_Should_I_Use(TarCom);
	WeaponTypeClass const * weapon = Get_Class_Weapon_Data(which)->Weapon;
	return(weapon != NULL && weapon->WarheadPtr != NULL && weapon->WarheadPtr->IsAirstrike && In_Range(TarCom, which));
}


/// <summary>
/// Whether the player sees the airstrike recharge cue: [AudioVisual] AirstrikeRechargeCue in the rules or a map decides when it
/// is yes or no, and the player's AirstrikeRechargeCue option otherwise.
/// </summary>
bool Show_Airstrike_Recharge_Cue(void)
{
	int const force = Rule != NULL ? Rule->AirstrikeRechargeCueForce : FORCE_NONE;
	return(force == FORCE_NONE ? Options.AirstrikeRechargeCue : force != 0);
}


// Tells the player that the designator's airstrike call was refused while it recharges, at most once every five seconds.
static void Show_Airstrike_Charging_Message(TechnoClass const * designator)
{
	static int shown_frame = -100000;
	if (designator->House != PlayerPtr || !Show_Airstrike_Recharge_Cue() || std::abs(Frame - shown_frame) < TICKS_PER_SECOND * 5) {
		return;
	}
	shown_frame = Frame;
	std::string const text = std::string(designator->Full_Name()) + ": " + Fetch_String_UTF8("TXT_CHARGING");
	Session.Messages.Add_Message(NULL, 0, text.c_str(), House_Display_Scheme(PlayerPtr), TextPrintType(TPF_6PT_GRAD | TPF_USE_GRAD_PAL | TPF_FULLSHADOW), TICKS_PER_SECOND * 5);
	AUTOTEST_LOG("airstrike charging %s frame %d ready %d message %s\n", designator->TClass->Name(), Frame, designator->AirstrikeReadyFrame, text.c_str());
}


/// <summary>
/// Marks the structure that this object's airstrike is attacking, so it is drawn with the
/// LaserTargetColor tint and its brightness pulse, and lifts the mark from the structure marked
/// before. Only a structure is marked; any other target leaves the tint off. The mark is lifted
/// by Clear_Airstrike_Designation. AirstrikeClass::Fire (0x41D860) and ResetTarget (0x41DA20)
/// start the structure's mark timer at 100000 frames and redraw it.
/// </summary>
/// <param name="target">The object the airstrike planes were called onto.</param>
void TechnoClass::Mark_Airstrike_Target(AbstractClass * target)
{
	TechnoClass * structure = target->As_TechnoClass();
	if (structure == AirstrikeMarkedTarget) return;

	Clear_Airstrike_Designation();
	if (structure == NULL || structure->RTTI != RTTI_BUILDING) return;

	Set_Ref(structure, structure->AirstrikeMarkedBy, this);
	structure->AirstrikeMarkTimer = 100000;
	structure->AirstrikeTintStage = 0;
	structure->Mark(MARK_CHANGE);
	Set_Ref(this, AirstrikeMarkedTarget, structure);
	AUTOTEST_LOG("airstrike mark %s by %s color %d of %d\n", structure->TClass->Name(), TClass->Name(), TClass->DrawKeys.LaserTargetColor.value_or(Rule->LaserTargetColor), (int)Rule->ColorAdd.size());
}


/// <summary>
/// Lifts this object's airstrike mark from the structure it marked. It runs when this object
/// changes its target and when either side leaves the map. Another designator whose airstrike
/// attacks the same structure takes the mark over; otherwise the structure is redrawn without
/// the tint (AirstrikeClass::ClearTarget, 0x41DB40).
/// </summary>
void TechnoClass::Clear_Airstrike_Designation(void)
{
	TechnoClass * structure = AirstrikeMarkedTarget;
	if (structure == NULL) return;

	Set_Ref(this, AirstrikeMarkedTarget, NULL);
	if (ObjectTeardown::Is_Active()) {
		if (structure->AirstrikeMarkedBy == this) {
			Set_Ref(structure, structure->AirstrikeMarkedBy, NULL);
		}
		return;
	}
	if (structure->AirstrikeMarkedBy == this) {
		Set_Ref(structure, structure->AirstrikeMarkedBy, NULL);
		for (int index = 0; index < Technos.Count(); index++) {
			TechnoClass * other = Technos[index];
			if (other != this && other->AirstrikeMarkedTarget == structure) {
				Set_Ref(structure, structure->AirstrikeMarkedBy, other);
			}
		}
		if (structure->AirstrikeMarkedBy == NULL) {
			structure->Mark(MARK_CHANGE);
		}
	}
	AUTOTEST_LOG("airstrike unmark %s by %s\n", structure->TClass->Name(), TClass->Name());
}


/// <summary>
/// Whether this object is a structure that a designator's airstrike is attacking now, which makes it
/// pulse (TechnoClass::GetEffectiveFlashIntensity, 0x456FB0).
/// </summary>
bool TechnoClass::Is_Airstrike_Tinted(void) const
{
	return(RTTI == RTTI_BUILDING && AirstrikeMarkedBy != NULL && AirstrikeMarkedBy->AirstrikeMarkedTarget == this);
}


/// <summary>
/// Begins the compressing phase of this part's recoil, if its type gives it any travel.
/// </summary>
/// <param name="control">The travel and frame counts of the part, from the object's type.</param>
void TechnoRecoilState::Fire(TechnoTypeClass::RecoilControlType const & control)
{
	if (control.Travel != 0) {
		CurrentPhase = PHASE_COMPRESSING;
		FramesLeft = control.CompressFrames < 1 ? 1 : control.CompressFrames;
		TravelPerFrame = (float)control.Travel / (float)FramesLeft;
	}
}


/// <summary>
/// Advances the recoil by one game frame, moving from compressing through holding to recovering.
/// </summary>
/// <param name="control">The travel and frame counts of the part, from the object's type.</param>
void TechnoRecoilState::Update(TechnoTypeClass::RecoilControlType const & control)
{
	if (CurrentPhase == PHASE_IDLE) {
		return;
	}

	FramesLeft--;
	TravelSoFar += TravelPerFrame;
	if (FramesLeft > 0) {
		return;
	}

	if (CurrentPhase == PHASE_COMPRESSING) {
		FramesLeft = control.HoldFrames;
		CurrentPhase = PHASE_HOLDING;
		TravelPerFrame = 0.0f;
		if (FramesLeft > 1) {
			return;
		}

	} else if (CurrentPhase != PHASE_HOLDING) {
		if (CurrentPhase == PHASE_RECOVERING) {
			CurrentPhase = PHASE_IDLE;
			TravelSoFar = 0.0f;
		}
		return;
	}

	FramesLeft = control.RecoverFrames < 1 ? 1 : control.RecoverFrames;
	CurrentPhase = PHASE_RECOVERING;
	TravelPerFrame = -((float)control.Travel / (float)FramesLeft);
}


/// <summary>
/// Starts the turret and barrel recoil after this object fires. Nothing moves unless its type sets TurretRecoil=yes.
/// </summary>
void TechnoClass::Start_Turret_Recoil(void)
{
	if (TClass->IsTurretRecoil) {
		if (RTTI == RTTI_UNIT && static_cast<UnitClass *>(this)->Start_Extra_Recoil()) {
			return;
		}
		TurretRecoil.Fire(TClass->TurretRecoilControl);
		BarrelRecoil.Fire(TClass->BarrelRecoilControl);
	}
}


/// <summary>
/// Advances the turret and barrel recoil by one game frame. Runs once per AI pass, as gamemd's TechnoClass::Update (0x6F9E50) does.
/// </summary>
void TechnoClass::Turret_Recoil_AI(void)
{
	if (TClass->IsTurretRecoil) {
		TurretRecoil.Update(TClass->TurretRecoilControl);
		BarrelRecoil.Update(TClass->BarrelRecoilControl);
		if (RTTI == RTTI_UNIT) {
			static_cast<UnitClass *>(this)->Extra_Recoil_AI();
		}
	}
}


/// <summary>
/// Does this object carry a passenger its type's Operator accepts (Ares)?
/// </summary>
bool TechnoClass::Has_Operator(void) const
{
	int listed = 0;
	Cargo.For_Each_Attached([&](FootClass const * passenger) {
		if (TClass->Operators.Is_In_List(passenger->TClass)) {
			listed++;
		}
	});
	return(ObjectKeyRules::Operator_Present(TClass->IsOperatorAny, Cargo.How_Many(), listed));
}


/// <summary>
/// Drops the destination, target and remembered cell and takes up Guard at once (TechnoClass::Guard, 0x70F850).
/// </summary>
void TechnoClass::Stop_And_Guard(void)
{
	Assign_Destination(NULL);
	Assign_Target(NULL);
	ArchiveTarget = NULL;
	Force_Mission(MISSION_GUARD);
}


void TechnoClass::Powered_Unit_AI(void)
{
	// A PoweredUnit object shuts down while its owner has no working control structure for its
	// type, unless it stands in a structure, and starts again when one works (UnitClass::Update, 0x7360C0).
	// A vehicle with PoweredBy (Ares) needs one working structure of a listed type, and an object with an Operator
	// (Ares) needs its operator aboard.
	bool const stock = TClass->IsPoweredUnit && Is_Foot();
	bool const powered_by = TClass->PoweredBy.Count() > 0 && RTTI == RTTI_UNIT;
	bool const operated = TClass->Needs_Operator();
	if ((stock || powered_by || operated) && !IsInLimbo) {
		bool const off = ObjectKeyRules::Shut_Down(stock, stock && House->Has_Powered_Unit_Source(TClass), stock && Map[Get_Cell()].Cell_Building() != NULL,
			powered_by, powered_by && House->Has_Working_Building(TClass->PoweredBy),
			operated, operated && Has_Operator());
		if (off != IsDeactivated) {
			IsDeactivated = off;
			FootClass * foot = Is_Foot() ? (FootClass *)this : NULL;
			// Losing and regaining power both end a map-given Harmless or Sleep mission (0x70FC90, 0x70FBE0), so teams can recruit the unit after.
			if (foot != NULL) {
				Stop_And_Guard();
			}
			if (off) {
				DebugString("Powered unit: %s shuts down\n", TClass->Name());
				Sound_Effect(TClass->DeactivateSound, Center_Coord());
				if (IsSelected) {
					Unselect();
				}
				// An Ares PoweredBy unit stays on Sleep while its power is missing, as observed in Mental Omega.
				if (foot != NULL && powered_by) {
					Force_Mission(MISSION_SLEEP);
				}
				if (foot != NULL && foot->Locomotion != NULL) {
					foot->Locomotion->Power_Off();
				}
			} else {
				DebugString("Powered unit: %s starts up\n", TClass->Name());
				Sound_Effect(TClass->ActivateSound, Center_Coord());
				if (foot != NULL && foot->Locomotion != NULL) {
					foot->Locomotion->Power_On();
				}
			}
		}
	}
}


void TechnoClass::Estimated_Health_AI(void)
{
	// The estimate drops to strength at once, and recovers one point on each frame with bit 2 of the frame count set,
	// as gamemd's TechnoClass::Update (0x6F9E50) does. Recovery first lifts an estimate below -30 to -29, so overkill can leave it negative.
	if (Strength < EstimatedHealth) {
		EstimatedHealth = Strength;
	}
	if ((Frame & 4) && EstimatedHealth < Strength) {
		if (EstimatedHealth + 30 < 0) {
			EstimatedHealth = -30;
		}
		EstimatedHealth++;
	}
}


void TechnoClass::Perma_Disguise_AI(void)
{
	// A PermaDisguise object always looks like its side's default soldier when it has no other disguise (TechnoClass::Init, 0x6F3F40).
	if (DisguiseType == NULL && TClass->IsCanDisguise && TClass->IsPermaDisguise && !IsPermaDisguiseRemoved) {
		SideType const side = House->Class->Side;
		DisguiseType = side >= 0 && side < Sides.Count() ? Sides[side]->Disguise_Type() : Rule->ThirdDisguise;
		DisguiseHouse = House;
		TechnoState->DisguiseFrame = Frame;
	}
}


void TechnoClass::Turret_Number_AI(void)
{
	// A charge turret shows the turret that matches how much of its rearm is left (TechnoClass::AI, 0x6F9E50).
	if (TClass->IsChargeTurret && TClass->TurretCount > 0 && !TClass->IsGattling) {
		int turret = 0;
		if (ChargeTurretDelay > 0) {
			turret = std::min(std::max(TClass->TurretCount * FiringState.Charge_Turret_Left((int)Arm) / ChargeTurretDelay, 0), TClass->TurretCount - 1);
		}
		CurrentTurretNumber = turret;
	}

	if (TClass->IsPassengerTurret && TClass->TurretCount > 0 && !TClass->IsGattling) {
		CurrentTurretNumber = std::min(Cargo.How_Many(), TClass->TurretCount - 1);
	}
}


void TechnoClass::Drain_AI(void)
{
	// A drained refinery's owner pays the drainer's owner (TechnoClass::AI, 0x6F9E50).
	if (DrainingMe != NULL && RTTI == RTTI_BUILDING && ((BuildingClass *)this)->Class->IsRefinery && Rule->DrainMoneyFrameDelay > 0 && Frame % Rule->DrainMoneyFrameDelay == 0) {
		int const amount = std::min(Rule->DrainMoneyAmount, House->Available_Money());
		if (amount > 0) {
			House->Spend_Money(amount);
			DrainingMe->House->Earn_Money(amount);
			Show_Drain_Money(amount);
		}
	}

	// Draining ends once the drainer leaves the structure or the structure becomes an ally.
	if (DrainTarget != NULL && (House->Is_Ally(DrainTarget) || Map[Get_Cell()].Cell_Building() != DrainTarget)) {
		Stop_Drain();
	}
}


void TechnoClass::Turret_Sound_AI(void)
{
	if (IsGattlingSoundPlaying) {
		Play_If_In_Range(GattlingVoc, Center_Coord(), &GattlingSound);
	}

	// A turret starts its TurretRotateSound as it begins to turn and stops it when it stops (TechnoClass::AI, 0x6F9FA9).
	if (TClass->IsTurretEquipped && TClass->TurretRotateSound != VOC_NONE) {
		bool const turning = RTTI == RTTI_BUILDING ? PrimaryFacing.Is_Rotating() : SecondaryFacing.Is_Rotating();
		if (turning && !IsTurretSoundPlaying) {
			Stop_Turret_Sound();
			Sound_Effect(TClass->TurretRotateSound, Center_Coord(), &TurretSound);
			IsTurretSoundPlaying = true;
		} else if (turning) {
			Play_If_In_Range(TClass->TurretRotateSound, Center_Coord(), &TurretSound);
		} else if (IsTurretSoundPlaying) {
			Stop_Turret_Sound();
		}
	}
}


// Returns false when the bomb went off and destroyed this object.
bool TechnoClass::Bomb_AI(void)
{
	// As TechnoClass::Update (0x6F9E50) and BombListClass::Update (0x438BF0): the bomb ticks for every player, and goes off on time.
	if (BombDetonateFrame != -1) {
		if (IsInLimbo) {
			BombSound.Stop();
		} else {
			int const sound = BombWeapon != NULL && BombWeapon->IvanTickingSound != WeaponTypeClass::IVAN_SOUND_UNSET ? BombWeapon->IvanTickingSound : Rule->BombTickingSound;
			Play_If_In_Range((VocType)sound, Center_Coord(), &BombSound, true);
		}
		// A bomb on an object that is off the map, such as a soldier in a transport, waits and goes off once the object is back (TechnoClass::Update, 0x6F9E50).
		if (!IsDeathBomb && Frame > BombDetonateFrame && !IsInLimbo) {
			Detonate_Bomb();
			if (!IsActive) {
				return(false);
			}
		}
	}
	return(true);
}


void TechnoClass::Open_Topped_AI(void)
{
	/*
	 * As TechnoClass::EnteredOpenTopped (0x710470) and FootClass::UpdatePassengerCoords: each
	 * passenger of an open-topped transport guards, keeps thinking and stays at its position.
	 */
	if (TClass->IsOpenTopped) {
		Cargo.For_Each_Attached([this](FootClass * passenger) {
			if (!passenger->IsInOpenToppedTransport) {
				passenger->IsInOpenToppedTransport = true;
				Set_Ref(passenger, passenger->Transporter, this);
				passenger->Assign_Target(NULL);
				passenger->Assign_Destination(NULL);
				passenger->Assign_Mission(MISSION_GUARD);
				passenger->Commence();
				Logic.Submit(passenger);
			}
			passenger->Set_Coord(PositionCoord);
		});
	}
}


void TechnoClass::Promotion_AI(void)
{
	/*
	 * A rank gained is announced to the player, and an object that has become elite flashes
	 * (TechnoClass::Update, 0x6F9E50). A veteran flashes only with a VeteranFlashTimer or
	 * Promote.VeteranFlash above zero (Ares).
	 */
	int const rank = Veterancy.Rank();
	if (rank != CurrentRank) {
		if (CurrentRank != -1 && rank > 0) {
			if (House->Is_Player_Control()) {
				VocType const sound = rank == 2 ? TClass->PromoteEliteSound : TClass->PromoteVeteranSound;
				Sound_Effect(sound != VOC_NONE ? sound : (rank == 2 ? Rule->UpgradeEliteSound : Rule->UpgradeVeteranSound), PositionCoord);
				std::string const & line = TClass->EvaPromoted[rank == 2 ? 1 : 0];
				if (line.empty()) {
					Speak_Eva("EVA_UnitPromoted");
				} else if (!ObjectKeyRules::Names_Nothing(line)) {
					Speak_Eva(line.c_str());
				}
			}
			if (rank == 2) {
				FlashCount = TClass->PromoteEliteFlash >= 0 ? TClass->PromoteEliteFlash : Rule->EliteFlashTimer;
			} else {
				int const flash = TClass->PromoteVeteranFlash >= 0 ? TClass->PromoteVeteranFlash : Rule->VeteranFlashTimer;
				if (flash > 0) {
					FlashCount = flash;
				}
			}
			Play_Promotion_Anim(*this, rank == 2);
			if (rank > CurrentRank) {
				Convert_On_Promotion(rank);
			}
		}
		// The rank after any Promote.*Experience, so a rank taken back is no new promotion and no second change.
		int const reached = Veterancy.Rank();
		if (TClass->IsPromoteIncludePassengers && (CurrentRank != -1 || reached > 0)) {
			Cargo.For_Each_Attached([reached](FootClass * passenger) {
				if (passenger->TClass->IsTrainable) {
					passenger->Veterancy.Set_Rank(reached);
				}
			});
		}
		CurrentRank = reached;
	}
}


void TechnoClass::Drop_Idle_Opportunity_Target(void)
{
	// A target the on-the-move scan chose is dropped once the mission is one that fires at nothing (TechnoClass::Update, 0x6FA5F0).
	if (TarCom != NULL && IsOpportunityTarget) {
		switch (CurrentMission) {
			case MISSION_SLEEP:
			case MISSION_ENTER:
			case MISSION_STOP:
			case MISSION_AMBUSH:
			case MISSION_UNLOAD:
			case MISSION_CONSTRUCTION:
			case MISSION_DECONSTRUCTION:
			case MISSION_REPAIR:
			case MISSION_MISSILE:
			case MISSION_HARMLESS:
			case MISSION_WAIT:
			case MISSION_OPEN:
				Assign_Target(NULL);
				break;
			default:
				break;
		}
	}
}


void TechnoClass::Opportunity_Scan_AI(void)
{
	/*
	 * TechnoClass::Update (0x6F9E50, 0x6FA65A to 0x6FA6F5) runs this after the mission's own update. Once the
	 * targeting timer has run out, an attack-mover takes its attack-move scan, and any other object on a move, harvest
	 * or guard mission that can opportunity-fire takes a range scan. A range scan restarts the timer (TargetAndEstimateDamage,
	 * 0x709820), so an attack-mover that keeps its target checks it again on the next frame. An aircraft with ExtendedAircraftMissions (Phobos, 0x6FA68B) takes neither while it is out of
	 * ammunition or on the ground.
	 */
	if (Targeting_Timer_Finished()) {
		if (Is_Attack_Moving()) {
			bool const paused = RTTI == RTTI_AIRCRAFT && ((AircraftClass *)this)->Class->Extended_Missions() && (Ammo == 0 || !In_Air());
			if (!paused) {
				((FootClass *)this)->Update_Attack_Move();
			}
		} else if ((Mission == MISSION_MOVE || Mission == MISSION_HARVEST || Mission == MISSION_GUARD) && Can_Opportunity_Fire()) {
			AbstractClass * const before = TarCom;
			if (Target_And_Estimate_Damage(PositionCoord, THREAT_RANGE) && TarCom != before) {
				IsOpportunityTarget = true;
			}
		}
	}
}


void TechnoClass::Self_Heal_AI(void)
{
	/*
	**	If this is an object that heals itself (e.g., Mammoth Tank), then it will perform
	**	the heal logic here.
	*/
	if (Should_Self_Heal_Now()) {
		int rank = Veterancy.Is_Elite() ? 2 : Veterancy.Is_Veteran() ? 1 : 0;
		int ceiling = std::max((int)(TClass->Self_Heal_Cap(rank) * TClass->MaxStrength + 0.5), (int)Strength);
		Strength = std::min(Strength + TClass->Self_Heal_Step(rank), std::min(ceiling, (int)TClass->MaxStrength));
		if (HealthRatio > Rule->ConditionYellow || HeightAGL < -10) {
			if (ParticleSystems[ATTACHED_PARTICLE_DAMAGE] != NULL) {
				ParticleSystems[ATTACHED_PARTICLE_DAMAGE]->Delete_Me();
			}
		}
	}

	// A house's hospitals mend its infantry and its organic vehicles, and its machine shops its
	// other vehicles, as TechnoClass::Update (0x6F9E50) does.
	Gained_Healing_AI(*this);
}


/// <summary>
/// Whether a computer's object keeps the allied target it holds whatever its kind: a berzerk object does, and one that
/// charges an Overpowerable structure with an ElectricAssault second weapon (TechnoClass::Update, 0x6FA39D).
/// </summary>
bool TechnoClass::Is_Allied_Target_Meant(void) const
{
	if (IsBerzerk) {
		return(true);
	}
	BuildingClass const * building = TarCom != NULL ? TarCom->As_BuildingClass() : NULL;
	WeaponTypeClass const * second = Get_Class_Weapon_Data(1)->Weapon;
	return(building != NULL && building->Class->IsOverpowerable && second != NULL && second->WarheadPtr != NULL && second->WarheadPtr->IsElectricAssault);
}


void TechnoClass::Drop_Unfit_Target(void)
{
	/*
	**	If for some strange reason, the computer is firing upon itself, then
	**	tell it not to.
	*/
	if (Session.Type == GAME_NORMAL && !House->Is_Player_Control() && TarCom != NULL) {
		if (House->Is_Ally(TarCom)) {
			if (Combat_Damage() > 0 && !Is_Allied_Target_Meant()) {
				Assign_Target(NULL);
			}
		} else if (Combat_Damage() < 0) {
			Assign_Target(NULL);
		}
	}

	if (TarCom != NULL && Session.Type != GAME_NORMAL && House->IsHuman) {
		if (Combat_Damage() < 0 && !House->Is_Ally(TarCom)) {
			Assign_Target(NULL);
		}
	}

	if (TarCom != NULL && TarCom->RTTI == RTTI_AIRCRAFT) {
		AircraftClass * tarcom = (AircraftClass *)TarCom;
		if (Combat_Damage() < 0 && (tarcom->HeightAGL > 0 || Map[tarcom->Get_Coord()].Cell_Building() != NULL)) {
			Assign_Target(NULL);
		}
	}

	/*
	**	Perform a maintenance check to see that if somehow this object is trying to fire
	**	upon an object it can never hit (because it can't reach it), then abort the tarcom
	*/
	if (RTTI != RTTI_AIRCRAFT && TarCom != NULL && !Is_In_Team()) {
		FootClass * foot = NULL;
		if (Is_Foot()) foot = (FootClass *)this;
		if (foot == NULL || foot->NavCom == NULL) {
			if (!Is_In_Same_Zone_As((ObjectClass *)TarCom)) {
				// In Ares rules an object on guard keeps its post, so an aircraft that flies off over water does not draw it along.
				if (Is_Foot() && (CurrentMission != MISSION_GUARD || !Are_Ares_Rules())) {
					foot->Approach_Target();
				}
				if (foot == NULL || foot->NavCom == NULL) {
					// The target is dropped unless its weapon reaches it with a clear line (TechnoClass::Update, 0x6F9E50, IsCloseEnough).
					int primary = What_Weapon_Should_I_Use(TarCom);
					if (!Is_Close_Enough(TarCom, primary)) {
						Assign_Target(NULL);
					}
				}
			}
		}
	}

	// Every 16 frames a target this object may never fire at is dropped, such as a vehicle another
	// terror drone already sits in (TechnoClass::Update, 0x6FA482). Capture and sabotage keep theirs.
	if (TarCom != NULL && Frame % 16 == 0 && CurrentMission != MISSION_CAPTURE && CurrentMission != MISSION_SABOTAGE) {
		FireErrorType const error = Can_Fire(TarCom, What_Weapon_Should_I_Use(TarCom));
		if (error == FIRE_ILLEGAL || error == FIRE_CANT) {
			Assign_Target(NULL);
		}
	}
}


void TechnoClass::Flash_AI(void)
{
	/*
	**	If the object is flashing and a change of flash state has occurred, then mark the
	**	object to be redrawn.
	*/
	unsigned int oldflash = FlashCount;
	bool was_flash_on = ((oldflash / 2) % 2) == 1;

	if (FlasherClass::Process()) {
		Mark(MARK_CHANGE);
	}

	if (oldflash != 0 && oldflash != FlashCount && RTTI == RTTI_BUILDING) {
		if (was_flash_on != (((FlashCount / 2) % 2) == 1)) {
			TacticalMap->Register_Dirty_Area(Get_Render_Rect(), false);
			((BuildingClass *)this)->Update_Anim_Appearance();
		}
	}
}


void TechnoClass::Damage_Sparks_AI(void)
{
	TechnoTypeClass const * tclass = TClass;
	if (tclass->IsDamageSparks && HealthRatio < Rule->ConditionYellow && HeightAGL > -10) {
		DynamicVectorClass<ParticleSystemTypeClass const *> sparks;
		if (tclass->DamageSparksParticleSystems.Count() > 0) {
			// DamageSparksParticleSystems (Ares) replaces the Spark systems of DamageParticleSystems.
			for (int i = 0; i < tclass->DamageSparksParticleSystems.Count(); i++) {
				sparks.Add(tclass->DamageSparksParticleSystems[i]);
			}
		} else {
			for (int i = 0; i < tclass->DamageParticleSystems.Count(); i++) {
				if (tclass->DamageParticleSystems[i]->BehavesLike == PSYS_BEHAVIOR_SPARK) {
					sparks.Add(tclass->DamageParticleSystems[i]);
				}
			}
		}

		if (ParticleSystems[ATTACHED_PARTICLE_SPARK] == NULL && sparks.Count() > 0) {
			double probability = HealthRatio < Rule->ConditionRed ? Rule->ConditionRedSparkingProbability : Rule->ConditionYellowSparkingProbability;
			if (Random_Double(0.0, 1.0) < probability) {
				Set_Ref(this, ParticleSystems[ATTACHED_PARTICLE_SPARK], new ParticleSystemClass(sparks[Random_Pick(0, sparks.Count() - 1)], Center_Coord() + TClass->Particle_System_Offset(), NULL, this));
			}
		}
	}
}


void TechnoClass::Stun_AI(void)
{
	if (StunDuration > 0) {
		StunDuration--;
		if (StunDuration == 0) {
			if (RTTI == RTTI_BUILDING) {
				BuildingClass * building = (BuildingClass *)this;
				if (building != NULL && !building->Class->IsInvisibleInGame) {
					building->Power_On();
					if (building->Class->IsRadar) {
						building->House->RecalcRadar = true;
					}
				}
				for (int i = 0; i < Anims.Count(); i++) {
					AnimClass * anim = Anims[i];
					if (anim != NULL && anim->xObject == this && EMPulseClass::Is_Sparkles(anim->Class)) {
						anim->Loops = 0;
					}
				}
			} else if (Is_Foot()) {
				TechnoClass * foot = (TechnoClass *)this;
				if (((FootClass *)foot)->Locomotion != NULL) {
					((FootClass *)foot)->Locomotion->Power_On();
					((FootClass *)foot)->Forget_Stopped_Order();
				}
				UnitClass * unit = dynamic_cast<UnitClass *>(foot);
				bool const harvester = unit != NULL && Rule->HarvesterUnit.Is_In_List(unit->Class);
				if (unit != NULL && unit->Mission != MISSION_UNLOAD) {
					if (harvester) {
						unit->Assign_Destination(NULL);
						unit->Assign_Mission(MISSION_HARVEST);
					}
				}
				// Without EMPAIRecoverMission Ares sends them on a hunt.
				MissionType const recover = (Rule->EMPAIRecoverMission == MISSION_NONE && Are_Ares_Rules()) ? MISSION_HUNT : Rule->EMPAIRecoverMission;
				if (ObjectKeyRules::Takes_EMP_Recover_Mission(recover != MISSION_NONE, House->Is_Human_Player(), harvester, Mission == MISSION_UNLOAD)) {
					Assign_Mission(recover);
				}
				for (int i = 0; i < Anims.Count(); i++) {
					AnimClass * anim = Anims[i];
					if (anim != NULL && anim->xObject == this && EMPulseClass::Is_Sparkles(anim->Class)) {
						anim->Loops = 0;
					}
				}
			}
		}
	}
}


/***********************************************************************************************
 * TechnoClass::AI -- Handles AI processing for techno object.                                 *
 *                                                                                             *
 *    This routine handles AI processing for techno objects. Typically, this merely dispatches *
 *    to the appropriate AI routines for the base classes.                                     *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   Make sure that this routine is only called ONCE per game tick.                  *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   12/09/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
void TechnoClass::AI(void)
{
	if (AutoDeath_AI(this)) {
		return;
	}
	Techno_Keys_AI(*this);

	Turret_Recoil_AI();

	Retire_Airstrike_Planes();

	Voice_AI();

	// The end of the madness drops the target and the hunt it caused (TechnoClass::Update, 0x6F9E50).
	if (IsBerzerk && BerzerkDuration > 0 && --BerzerkDuration == 0) {
		IsBerzerk = false;
		Assign_Target(NULL);
		Assign_Mission(House->IsHuman ? MISSION_GUARD : MISSION_HUNT);
	}

	Estimated_Health_AI();

	Perma_Disguise_AI();

	if (Is_Voxel_Loaded()) {
		Rocking_AI();
		if (!IsActive) {
			return;
		}
	}

	Iron_Tint_AI();
	Airstrike_Tint_AI();

	if (CaptureManager) {
		CaptureManager->Handle_Overload();
		if (!IsActive) {
			return;
		}
		CaptureManager->Release_Out_Of_Range();
	}

	if (SpawnManager) {
		SpawnManager->AI();
	}

	if (SlaveManager) {
		SlaveManager->AI();
		// A slave miner whose deploy completes this frame is deleted by SlaveManagerClass::AI.
		if (!IsActive) {
			return;
		}
	}

	DiskLaser.AI();

	AttachedEffects.AI(this);
	Shield.AI(this);
	LaserTrails.Update_Techno(this);
	Interceptor_AI();
	Passenger_Deletion_AI(this);

	Turret_Number_AI();

	Powered_Unit_AI();

	Drain_AI();

	Turret_Sound_AI();

	if (!Bomb_AI()) {
		return;
	}

	Open_Topped_AI();

	Promotion_AI();

	// A computer's soldier keeps an allied target only when it is an engineer or can garrison the structure it names, such as the
	// bunker a team's attack-waypoint line points at (TechnoClass::Update, 0x6FA39D).
	if (!House->Is_Human_Player() && TarCom != NULL && House->Is_Ally(TarCom)) {
		if (RTTI != RTTI_AIRCRAFT && (RTTI != RTTI_INFANTRY || !((InfantryClass const *)this)->Keeps_Allied_Target()) && !Is_Allied_Target_Meant()) {
			Assign_Target(NULL);
		}
	}

	// A barrel is not aimed at its target. gamemd raises it to FireAngle when the object is placed (TechnoClass::Unlimbo,
	// 0x6F6DAF), and only an EM pulse cannon aims it after that (BuildingClass::Mission_Missile, 0x44C980).
	if (RTTI != RTTI_BUILDING && Mission != MISSION_UNLOAD) {
		BarrelPitch.Set_Desired(DirType(DIR_E) - DirType(Dir256(TClass->FireAngle)));
	}

	Door.AI();

	if (UnusedCooldown) {
		UnusedCooldown--;
	}

	Cargo.AI();

	if (IsBurstResetPending && BurstResetTimer == 0) {
		IsBurstResetPending = false;
		if (TarCom == NULL) {
			BurstIndex = 0;
		}
	}

	Drop_Idle_Opportunity_Target();

	MissionAccumulateTime++;
	BASECLASS::AI();

	if (!IsActive) return;

	Opportunity_Scan_AI();

	Self_Heal_AI();

	/*
	**	Cloaking device processing.
	*/
	Cloaking_AI();

	if (Cloak == UNCLOAKED) {
		if (Map.Is_Cloaked(Center_Coord(), House)) {
			Try_To_Cloak();
		}
	}

	if (Cloak == CLOAKED) {
		if (!Map.Is_Cloaked(Center_Coord(), House)) {
			Try_To_Cloak();
		}
	}

	Drop_Unfit_Target();

	/*
	**	Update the animation timer system. If the animation stage
	**	changes, then flag the object to be redrawn as well as determine
	**	if the current animation process needs to change.
	*/
	if (RTTI != RTTI_BUILDING && !FiringState.Is_Sequence_Paused()) {
		StageClass::Graphic_Logic();
	}

	Flash_AI();

	Damage_Sparks_AI();

	Update_Radar_Position();

	if (WeaponsDisabledFrames > 0) {
		WeaponsDisabledFrames--;
	}

	Stun_AI();
}


/***********************************************************************************************
 * TechnoClass::Cloaking_AI -- Perform the AI maintenance for a cloaking device.               *
 *                                                                                             *
 *    This routine handles the cloaking device logic for this object. It will handle the       *
 *    transition effects as the object cloaks or decloaks. It will also try to start an        *
 *    object to cloak if possible.                                                             *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/09/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
void TechnoClass::Cloaking_AI(bool)
{
	/*
	**	If this object is uncloaked, but it can be cloaked and it thinks that it
	**	is a good time do so, then begin cloaking.
	*/
	if (Cloak == UNCLOAKED) {
		if ((Is_Allowed_To_Recloak() && !Is_Cloak_Suppressed()) || Has_Ability(ABILITY_CLOAK)) {
			RadioClass * radio = Contact_With_Whom();
			if (radio == NULL || !(radio->RTTI == RTTI_BUILDING && ((BuildingClass *)radio)->Class->IsWeaponsFactory)) {
				CloakingDevice.Graphic_Logic();
				if (Is_Ready_To_Cloak()) {
					if (HealthRatio > Rule->ConditionRed) {
						Do_Cloak();
					} else {
						if (Percent_Chance(4)) {
							Do_Cloak();
						}
					}
				}
			}
		}
	} else {
		CloakingDevice.Graphic_Logic();
		if (CloakingDevice.Fetch_Stage() < 0) {
			CloakingDevice.Set_Stage(0);
		}
		switch (Cloak) {
			/*
			**	Handle the uncloaking process. Always mark to redraw
			**	the object and when cloaking is complete, stabilize into
			**	the normal uncloaked state.
			*/
			case UNCLOAKING:
			{
				Mark(MARK_CHANGE);
				switch (Visual_Character(true)) {
					case VISUAL_NORMAL:
						CloakingDevice.Set_Rate(0);
						CloakingDevice.Set_Stage(0);	// re-start the stage counter
						Cloak = UNCLOAKED;
						// The delay before the next cloak starts when the decloak ends (TechnoClass::UpdateCloak, 0x6FB740);
						// a longer delay that a Sonar.Duration hit or a sonar pulse set stays.
						if ((int)CloakDelay < Rule->CloakDelay * TICKS_PER_MINUTE) {
							CloakDelay = Rule->CloakDelay * TICKS_PER_MINUTE;
						}
						Mark(MARK_CHANGE);
						break;

					case VISUAL_INDISTINCT:
						if (Is_Ready_To_Cloak()) {
							Do_Cloak(true);
						}
				}
				break;
			}
			/*
			**	Handle the cloaking process. Always mark to redraw the object
			**	and when the cloaking process is complete, stabilize into the
			**	normal cloaked state.
			*/
			case CLOAKING:
				Mark(MARK_CHANGE);
				if (!CloakingDevice.Fetch_Rate()) {
					CloakingDevice.Set_Rate(1);
				}
				switch (Visual_Character(true)) {
					/*
					**	If badly damaged, then it can never fully cloak.
					*/
					case VISUAL_DARKEN:
						if (HealthRatio <= Rule->ConditionRed && Percent_Chance(10)) {
							Do_Uncloak(true);
						}
						break;
					case VISUAL_SHADOWY:
					case VISUAL_HIDDEN:
						Cloak = CLOAKED;
						CloakingDevice.Set_Rate(0);
						CloakingDevice.Set_Stage(0);
						Mark(MARK_CHANGE);
						/*
						**	Special check to ensure that if the unit is carrying a captured
						**	flag, it will never fully cloak.
						*/
						if (RTTI == RTTI_UNIT && ((UnitClass *)this)->Flagged != HOUSE_NONE) {
							Do_Shimmer();
						} else {
							int i;
							DynamicVectorClass<TechnoClass *> targeting_me;
							for (i = Technos.Count() - 1; i >= 0; i--) {
								TechnoClass * tech = Technos[i];
								if (tech->TarCom == this) {
									if (Map[Center_Coord()].Is_Sensed(tech->House) || tech->House == House) {
										targeting_me.Add(tech);
									}
								}
							}
							AnimClass::CloakingObject = this;
							Detach_All(false);
							AnimClass::CloakingObject = NULL;
							for (i = targeting_me.Count() - 1; i >= 0; i--) {
								targeting_me[i]->Assign_Target(this);
							}
						}
						/*
						**	A computer controlled unit will try to scatter if possible so
						**	that it will be much harder to locate.
						*/
						if (RTTI == RTTI_UNIT && !House->Is_Human_Player()) {
							Scatter(COORD_NONE, true);
						}
						break;
				}
				break;
			/*
			**	A cloaked object will always be redrawn if it is owned by the
			**	player. This ensures that the shimmering effect will animate.
			*/
			case CLOAKED:
				if (Should_Uncloak()) {
					Do_Uncloak();
				}
				break;
		}
	}
}


/// <summary>
/// Does something keep this object from cloaking, or force it out of its cloak?
/// An EMP, a paralysis, and a chrono or temporal warp do (TechnoClass::ShouldNotBeCloaked, 0x6FBC90).
/// </summary>
bool TechnoClass::Is_Cloak_Suppressed(void) const
{
	return(StunDuration > 0 || (Is_Foot() && static_cast<FootClass const *>(this)->ParalysisTimer != 0) || IsBeingWarpedOut || Is_Chrono_Warping());
}


/// <summary>
/// Whether this object may not cloak itself now, whatever its Cloakable or CLOAK ability: a Cloakable.Deployed soldier
/// that is not deployed, or a Cloakable.Powered structure without power (Ares). A cloak generator's cover still applies.
/// </summary>
bool TechnoClass::Is_Self_Cloak_Blocked(void) const
{
	if (RTTI == RTTI_INFANTRY) {
		InfantryClass const * soldier = static_cast<InfantryClass const *>(this);
		return(soldier->Class->IsCloakableDeployed && !soldier->Is_Deployed());
	}
	if (RTTI == RTTI_BUILDING) {
		BuildingClass const * building = static_cast<BuildingClass const *>(this);
		return(building->Class->IsCloakablePowered && !building->Is_Powered_On());
	}
	return(false);
}


/// <summary>
/// Should this object drop its cloak?
/// An object that has lost the right to stay hidden -- because it may no longer recloak, is
/// not a cloaking type at all, or has been immobilized -- must decloak, unless it carries
/// the cloak ability outright or is standing in cloaking cover.
/// </summary>
/// <returns>bool; Should the object uncloak now?</returns>
bool TechnoClass::Should_Uncloak(void) const
{
	if (!TClass->IsCloakAllowed) {
		return(true);
	}
	if (Is_Self_Cloak_Blocked()) {
		return(!Map.Is_Cloaked(Center_Coord().As_Cell(), House));
	}
	bool cloaked = Map.Is_Cloaked(Center_Coord().As_Cell(), House);
	if (!(Is_Allowed_To_Recloak() || IsCloakable) || Is_Cloak_Suppressed()) {
		if (Has_Ability(ABILITY_CLOAK)) return(false);
		if (!cloaked) return(true);
	}
	return(false);
}


/***********************************************************************************************
 * TechnoClass::Is_Ready_To_Cloak -- Determines if this object is ready to begin cloaking.     *
 *                                                                                             *
 *    This routine will examine this object and determine if it can and is ready and able      *
 *    to begin cloaking. It will also check to make sure it appears to be a good time to cloak *
 *    as well.                                                                                 *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  bool; Is this unit ready and able to start cloaking?                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/09/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
bool TechnoClass::Is_Ready_To_Cloak(void) const
{
	if (!TClass->IsCloakAllowed) {
		return(false);
	}
	if (Is_Self_Cloak_Blocked() && !Map.Is_Cloaked(Center_Coord().As_Cell(), House)) {
		return(false);
	}

	/*
	**	If the object cannot recloak, then it certainly is not allowed to start.
	*/
	if (!Is_Allowed_To_Recloak() && !Has_Ability(ABILITY_CLOAK)) {
		if (!Map.Is_Cloaked(Center_Coord().As_Cell(), House) && !IsCloakable) {
			return(false);
		}
	}

	/*
	**	If it is already cloaked or in the process of cloaking, then it can't start cloaking.
	*/
	if (Cloak == CLOAKED) {
		return(false);
	}

	/*
	**	If the object is currently rearming, then don't begin to recloak.
	*/
	if (Arm != 0) {
		return(false);
	}

	/*
	**	If it seems like this object is about to fire on a target, then don't begin
	**	cloaking either. The range is the one the weapon chosen for the target has, as
	**	TechnoClass::IsReadyToCloak (0x6FBDC0) tests it through IsCloseEnoughToAttack.
	*/
	if (TarCom != NULL && Is_Close_Enough_With_Selected_Weapon(TarCom)) {
		return(false);
	}

	/*
	**	Recloaking can only begin if the cloaking device is not already operating.
	*/
	if (RTTI != RTTI_BUILDING && CloakingDevice.Fetch_Stage() != 0) {
		return(false);
	}

	/*
	**	If the arbitrary cloak delay value is still counting down, then don't
	**	allow recloaking just yet.
	*/
	if (CloakDelay != 0) {
		return(false);
	}

	// An object held by a locomotor warhead, or off the ground, does not start to cloak (TechnoClass::IsReadyToCloak, 0x6FBDC0).
	// In Ares rules the height holds back only an object that cannot cloak by itself.
	bool const cloaks_in_air = Are_Ares_Rules() && (Is_Allowed_To_Recloak() || Has_Ability(ABILITY_CLOAK));
	if (IsAttackedByLocomotor || (HeightAGL > 0 && !cloaks_in_air)) {
		return(false);
	}

	/*
	**	All tests passed, so this object is allowed to begin cloaking.
	*/
	return(true);
}


/***********************************************************************************************
 * TechnoClass::Select -- Selects object and checks to see if can be selected.                 *
 *                                                                                             *
 *    This function checks to see if this techno object can be selected. If it can, then it    *
 *    is selected.                                                                             *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   12/11/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
bool TechnoClass::Select(void)
{
	if (!DiscoveredBy[PlayerPtr] && !House->Is_Player_Control() && !Is_Watching_Match() && MainWindow) {
		return(false);
	}

	// As TechnoClass::IsSelectable (0x6F32D0): an object that has not entered the playable area cannot be selected.
	if (!IsLocked) {
		return(false);
	}

	// A vehicle held by a locomotor warhead cannot be selected (FootClass::CanBeSelected, 0x4DFA50).
	if (IsAttackedByLocomotor) {
		return(false);
	}

	if (BASECLASS::Select()) {

		/*
		**	The attached tag sees the selection, whoever owns the object and however many objects are
		**	selected with it (TechnoClass::Select, 0x6FBFA0). A watcher's selection must not change the match.
		*/
		if (Tag != NULL && !Is_Watching_Match()) {
			Tag->Spring(TEVENT_SELECTED, this);
		}

		/*
		**	Speak a confirmation of selection.
		*/
		if (House->Is_Player_Control() && AllowVoice && !Is_Watching_Match()) {
			Response_Select();
		}
		return(true);
	}
	return(false);
}


// Returns the first reason this weapon cannot fire at the target, or FIRE_OK when none applies.
FireErrorType TechnoClass::Weapon_Target_Refusal(WeaponTypeClass const * weapon, TechnoClass const * techno, AbstractClass * target, CellClass const * cellptr) const
{
	// As TechnoClass::GetFireError (0x6FC0B0): a passenger fires only a FireInTransport weapon, and not from a transport that is itself carried or being warped out.
	if (IsInOpenToppedTransport && (!weapon->IsFireInTransport || (Transporter != NULL && (Transporter->IsInLimbo || Transporter->IsBeingWarpedOut)))) {
		return(FIRE_ILLEGAL);
	}
	if (Open_Transport_Holds_Fire(*this, weapon)) {
		return(FIRE_ILLEGAL);
	}

	// An Ivan bomb weapon does not fire at an object that already carries a bomb (TechnoClass::GetFireError, 0x6FC0B0).
	if (techno != NULL && weapon->WarheadPtr != NULL && weapon->WarheadPtr->IsIvanBomb && techno->BombDetonateFrame != -1) {
		return(FIRE_ILLEGAL);
	}

	if (IsBerzerk && techno != NULL && (techno->TClass->IsBerserkFriendly || !Phobos_House_Allowed(Rule->TechnoKeys->BerserkTargetHouses, House, techno->House))) {
		return(FIRE_ILLEGAL);
	}

	if (!weapon->Allows_Target(this, target)) {
		return(FIRE_ILLEGAL);
	}

	// NavalTargeting can forbid firing at something on water, and LandTargeting=1 at anything on
	// land (TechnoClass::GetFireError, 0x6FC339).
	{
		LandType const land = techno != NULL ? techno->Get_Cell_Ptr()->Land_Type() : cellptr->Land_Type();
		bool const watery = land == LAND_WATER || land == LAND_BEACH;
		if (techno != NULL && !techno->In_Air()) {
			bool const on_water = watery && !techno->IsOnBridge;
			if (on_water && Naval_Weapon(techno) == -1) {
				return(FIRE_ILLEGAL);
			}
			if (!on_water && TClass->LandTargeting == 1) {
				return(FIRE_ILLEGAL);
			}
		} else if (techno == NULL && !watery && TClass->LandTargeting == 1) {
			return(FIRE_ILLEGAL);
		}
	}

	// A DrainWeapon needs a Drainable target that nothing is draining yet (TechnoClass::GetFireError, 0x6FC0B0).
	if (weapon->IsDrainWeapon && (techno == NULL || !techno->TClass->IsDrainable || techno->DrainingMe != NULL)) {
		return(FIRE_ILLEGAL);
	}

	// A Natural object never fires at an Unnatural one (TechnoClass::GetFireError, 0x6FC0B0).
	if (techno != NULL && TClass->IsNatural && techno->TClass->IsUnnatural) {
		return(FIRE_ILLEGAL);
	}

	// A computer house's weapons leave an Iron Curtained object alone (TechnoClass::GetFireError, 0x6FC24D), unless
	// CanTarget.IronCurtained says otherwise (Phobos).
	if (techno != NULL && techno->Is_Iron_Curtained()
		&& !weapon->Keys.IsTargetingCurtained.value_or(House->Is_Human_Player() ? Rule->WeaponDefault.IsTargetingCurtainedForPlayer : Rule->WeaponDefault.IsTargetingCurtainedForAI)) {
		return(FIRE_ILLEGAL);
	}

	// A bomb disarming weapon fires only at an object that carries a bomb.
	// With AirstrikeTargets or AllowAirstrike (Phobos) the check counts for a weapon in any slot.
	if (weapon->WarheadPtr != NULL && weapon->WarheadPtr->IsAirstrike && techno != NULL && !techno->Takes_Airstrike(*weapon->WarheadPtr)
		&& (techno->TClass->Unit.Armament.IsAirstrikeAllowed || weapon->WarheadPtr->Keys.AirstrikeTargets.Flags != PhobosRules::TARGET_BUILDINGS)) {
		return(FIRE_ILLEGAL);
	}

	if (weapon->WarheadPtr != NULL && weapon->WarheadPtr->IsBombDisarm && (techno == NULL || techno->BombDetonateFrame == -1)) {
		return(FIRE_ILLEGAL);
	}

	// A warp in progress keeps its hold without another shot, and only a temporal weapon fires at a warped object.
	if (TemporalImUsing && TemporalImUsing->Target != NULL && TemporalImUsing->Target == target) {
		return(FIRE_REARM);
	}
	if (techno != NULL && techno->IsBeingWarpedOut && (weapon->WarheadPtr == NULL || !weapon->WarheadPtr->IsTemporal)) {
		return(FIRE_ILLEGAL);
	}

	// A paralyzed object launches no spawned craft, and a paralyzed Organic one does not fire at all (TechnoClass::GetFireError, 0x6FC339).
	if (Is_Foot() && ((FootClass *)this)->ParalysisTimer != 0) {
		if (weapon->IsSpawner) {
			return(FIRE_CANT);
		}
		if (TClass->IsOrganic) {
			return(FIRE_ILLEGAL);
		}
	}

	// A Spawner weapon waits while every carried craft is destroyed (TechnoClass::GetFireError, 0x6FC0B0).
	if (weapon->IsSpawner && SpawnManager && SpawnManager->Alive_Count() == 0) {
		return(FIRE_REARM);
	}

	// A mind control weapon fires only at what it can take over (TechnoClass::GetFireError, 0x6FC0B0).
	if (techno != NULL && weapon->WarheadPtr != NULL && weapon->WarheadPtr->IsMindControl) {
		bool const can = weapon->WarheadPtr->IsMindControlPermanent ? Can_Capture_Permanently(this, techno) : (CaptureManager && CaptureManager->Can_Capture(techno));
		if (!can) {
			return(FIRE_ILLEGAL);
		}
	}

	// A parasite weapon fires only at a foot object its parasite can get into; a structure or a cell is never one (TechnoClass::GetFireError, 0x6FC0B0).
	if (Is_Foot() && weapon->WarheadPtr != NULL && weapon->WarheadPtr->IsParasite) {
		TechnoClass const * victim = (techno != NULL && techno->Is_Foot()) ? techno : NULL;
		if (!ParasiteImUsing || !ParasiteImUsing->Can_Infect(victim)) {
			return(FIRE_ILLEGAL);
		}
		// A target another parasite leapt at in the last 20 frames is left to that parasite (TechnoClass::GetFireError, 0x6FCAE1).
		if (Frame < victim->ParasiteLeapFrame) {
			return(FIRE_ILLEGAL);
		}
		// Nor does it leap at an Iron Curtained target, or across more than two levels between a bridge deck and the ground (TechnoClass::GetFireError, 0x6FC0B0).
		if (victim->Is_Iron_Curtained()) {
			return(FIRE_ILLEGAL);
		}
		if (IsOnBridge != victim->IsOnBridge && std::abs(PositionCoord.Z - victim->PositionCoord.Z) > LEVEL_LEPTON_H * 2) {
			return(FIRE_ILLEGAL);
		}
	}

	// An object on a bridge deck and one on the ground under that bridge cannot fire at each other (TechnoClass::GetFireError, 0x6FC0B0).
	if (techno != NULL && IsOnBridge != techno->IsOnBridge && !In_Air() && Get_Cell_Ptr()->IsUnderBridge && techno->Get_Cell_Ptr()->IsUnderBridge) {
		return(FIRE_ILLEGAL);
	}

	// A warhead that does nothing to the target's armor does not fire at it, even when ordered to (TechnoClass::GetFireError, 0x6FC3FE).
	if (techno != NULL && weapon->WarheadPtr != NULL && !weapon->WarheadPtr->Can_Force_Fire(techno->Targeting_Armor(weapon->WarheadPtr))) {
		return(FIRE_ILLEGAL);
	}

	// A weapon of less than one and a half cells' range does not reach into a tank bunker (TechnoClass::GetFireError, 0x6FC393).
	if (techno != NULL && techno->Is_Bunkered() && weapon->Range < CELL_LEPTON * 3 / 2) {
		return(FIRE_ILLEGAL);
	}

	// A locomotor warhead, such as the Magnetron's, does not fire at an Organic target, whatever its armor (TechnoClass::GetFireError, 0x6FC0B0).
	if (techno != NULL && weapon->WarheadPtr != NULL && weapon->WarheadPtr->IsLocomotor && techno->TClass->IsOrganic) {
		return(FIRE_ILLEGAL);
	}

	// A locomotor warhead does not fire at a unit that is deploying or undeploying, at a harvester that is unloading, or at a
	// moving jump-jet type (TechnoClass::GetFireError, 0x6FC0B0; UnitClass::Deploy 0x739AC0 sets the Deploying byte).
	if (techno != NULL && weapon->WarheadPtr != NULL && weapon->WarheadPtr->IsLocomotor) {
		if (techno->RTTI == RTTI_UNIT) {
			UnitClass const * unit = static_cast<UnitClass const *>(techno);
			if (unit->SimpleDeployFrame != -1 || (unit->Class->IsToHarvest && unit->CurrentMission == MISSION_UNLOAD)) {
				return(FIRE_ILLEGAL);
			}
		}
		if (techno->Is_Foot() && techno->TClass->IsJumpJet) {
			FootClass const * foot = static_cast<FootClass const *>(techno);
			if (foot->Locomotion != NULL && foot->Locomotion->Is_Moving_Now()) {
				return(FIRE_ILLEGAL);
			}
		}
	}

	return(FIRE_OK);
}


/***********************************************************************************************
 * TechnoClass::Can_Fire -- Determines if this techno object can fire.                         *
 *                                                                                             *
 *    This performs a simple check to make sure that this techno object can fire. At this      *
 *    level, the only thing checked for is the rearming delay.                                 *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns with the fire legality control code.                                       *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   12/23/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
FireErrorType TechnoClass::Can_Fire(AbstractClass * target, int which) const
{
	/*
	**	Don't allow firing if the target is illegal.
	*/
	if (target == NULL) {
		return(FIRE_ILLEGAL);
	}

	// A unit warping in cannot fire (FIRE_REARM) and one being warped out cannot fire (FIRE_ILLEGAL), as TechnoClass::GetFireError (0x6FC0B0) checks.
	if (Is_Chrono_Warping()) {
		return(FIRE_REARM);
	}

	// A vehicle a locomotor holds cannot fire, and a holder does not fire at the vehicle it holds (TechnoClass::GetFireError, 0x6FC0B0).
	if (Is_Foot() && IsAttackedByLocomotor) {
		return(FIRE_ILLEGAL);
	}
	// A Phobos DisableWeapons effect holds fire as a reload does, so the object keeps its target.
	if (Get_Class_Weapon_Data(which)->Weapon != NULL && AttachedEffects.Phobos.Any_Active(&EffectTypeClass::IsDisableWeapons)) {
		return(FIRE_REARM);
	}
	// A passenger of a transport with OpenTopped.CheckTransportDisableWeapons holds fire while the transport's weapons are disabled.
	if (IsInOpenToppedTransport && Transporter != NULL && Get_Class_Weapon_Data(which)->Weapon != NULL
		&& PhobosRules::Set_Or(Transporter->TClass->OpenToppedCheckTransportDisableWeapons, Rule->IsOpenToppedCheckTransportDisableWeapons)
		&& Transporter->AttachedEffects.Phobos.Any_Active(&EffectTypeClass::IsDisableWeapons)) {
		return(FIRE_REARM);
	}
	if (LocomotorTarget == target) {
		return(FIRE_REARM);
	}
	if (IsBeingWarpedOut) {
		return(FIRE_ILLEGAL);
	}

	TechnoClass const * techno = Dynamic_Cast<TechnoClass const *>((AbstractClass const *)target);
	CellClass * cellptr = &Map[target->Center_Coord()];
	WeaponTypeClass const * weapon;
	WeaponTypeClass const * other_weapon;
	bool check_rearm;

	/*
	**	If the object is completely cloaked, then you can't fire on it.
	*/
	if (techno != NULL && techno->Visual_Character(true, House) == VISUAL_HIDDEN
		&& !cellptr->Is_Sensed(House) && techno->House != House
		&& (Combat_Damage() > 0 || !techno->House->Is_Ally(House)))	{

		return(FIRE_CANT);
	}

	/*
	**	A falling object is too busy falling to fire.
	*/
	if (IsFalling) {
		return(FIRE_CANT);
	}

	if (Is_Immobilized()) {
		if (RTTI != RTTI_UNIT) {
			return(FIRE_CANT);
		}
		if (!((UnitClass*)this)->Class->IsLargeVisceroid && !((UnitClass*)this)->Class->IsSmallVisceroid) {
			return(FIRE_CANT);
		}
	}

	/*
	**	If there is no weapon, then firing is not allowed.
	*/
	weapon = Get_Class_Weapon_Data(which)->Weapon;
	if (weapon == NULL) {
		return(FIRE_CANT);
	}

	FireErrorType const refusal = Weapon_Target_Refusal(weapon, techno, target, cellptr);
	if (refusal != FIRE_OK) {
		return(refusal);
	}

	if (weapon->IsIonSensitive && IonStormClass::Is_Ion_Storm_Active()) {
		return(FIRE_CANT);
	}

	other_weapon = Get_Class_Weapon_Data(which == 0 ? 1 : 0)->Weapon;
	if (other_weapon != NULL) {
		if ((other_weapon->UseFireParticles && ParticleSystems[ATTACHED_PARTICLE_FIRE])
			|| (other_weapon->IsRailgun && ParticleSystems[ATTACHED_PARTICLE_RAILGUN])
			|| (other_weapon->UseSparkParticles && ParticleSystems[ATTACHED_PARTICLE_SPARK])
			|| (other_weapon->IsSonic && Wave)) {

			return(FIRE_CANT);
		}
	}

	/*
	**	Can only fire anti-aircraft weapons against aircraft unless the aircraft is
	**	sitting on the ground. The refusal is FIRE_ILLEGAL, except that this object's locomotor
	**	target gets FIRE_REARM (TechnoClass::GetFireError, 0x6FC716).
	*/
	if (target->In_Air() && !weapon->Bullet->IsAntiAircraft) {
		return(LocomotorTarget == target ? FIRE_REARM : FIRE_ILLEGAL);
	}

	// gamemd fires an AA projectile at anything that is not on the ground, and Phobos asks for AU below it (0x6FC749).
	if (Is_Tunneling(target) && !weapon->Bullet->Keys.IsAntiUnderground && (Are_Phobos_Rules() || !weapon->Bullet->IsAntiAircraft)) {
		return(FIRE_ILLEGAL);
	}

	// While a magnetron holds a vehicle, it fires at a structure, or at a new target once its beam is gone
	// (TechnoClass::GetFireError, 0x6FC0B0).
	if (weapon->IsMagBeam && LocomotorTarget != NULL && (techno == NULL || techno->RTTI != RTTI_BUILDING) && (Wave != NULL || LocomotorTarget == target)) {
		return(FIRE_REARM);
	}

	// Only a map cell needs an anti-ground projectile (TechnoClass::GetFireError, 0x6FC7EB); an object is judged by
	// NavalTargeting and LandTargeting, so an AG=no projectile such as ASWVirt still fires at a submarine on water.
	if (techno == NULL && !target->In_Air() && !weapon->Bullet->IsAntiGround) {
		return(FIRE_ILLEGAL);
	}

	// AAOnly (Phobos). An object with LandTargeting=1 has been refused before.
	if (TClass->LandTargeting != 1 && weapon->Bullet->IsAntiAircraft && weapon->Bullet->Keys.IsAntiAirOnly && !target->In_Air() && !Is_Tunneling(target)) {
		return(FIRE_CANT);
	}

	check_rearm = true;
	if (which != 1 && RTTI == RTTI_UNIT) {
		UnitClass const * unit = As_UnitClass();
		if (unit != NULL) {
			int burst = unit->BurstIndex % weapon->Burst;
			if (burst < 2) {
				if (unit->Class->FiringSyncFrame[burst] != -1 && unit->FiringSyncDelay != -1) {
					if (unit->FiringSyncDelay != unit->Class->FiringSyncFrame[burst]) {
						return(FIRE_REARM);
					}

					check_rearm = false;
				}
			}
		}

	}

	/*
	**	Don't allow firing if still rearming.
	*/
	if (check_rearm && Arm != 0) return(FIRE_REARM);

	// A DisableWeapons.Duration jam holds fire as a reload does, so the object keeps its target (Ares).
	if (WeaponsDisabledFrames > 0) return(FIRE_REARM);

	if (weapon->UseFireParticles && ParticleSystems[ATTACHED_PARTICLE_FIRE]) return(FIRE_REARM);
	if (weapon->IsRailgun && ParticleSystems[ATTACHED_PARTICLE_RAILGUN]) return(FIRE_REARM);
	if (weapon->UseSparkParticles && ParticleSystems[ATTACHED_PARTICLE_SPARK]) return(FIRE_REARM);
	if (weapon->IsSonic && Wave) return(FIRE_REARM);

	/*
	**	Without the rounds a shot uses it can't fire, and waits for them to reload (Ares weapon Ammo). A type
	**	with a NoAmmoWeapon fires that weapon once its ammunition is low, and no other (Ares).
	*/
	int const low = Uses_No_Ammo_Weapon() ? No_Ammo_Weapon_Against(target) : -1;
	if (low >= 0) {
		if (which != low) {
			return(FIRE_AMMO);
		}
	} else if (Ammo >= 0 && Ammo < Rounds_Per_Shot(weapon)) {
		return(FIRE_AMMO);
	}

	/*
	**	If cloaked, then firing is disabled, unless the weapon fires from cloak. This is checked
	**	before the range, as GetFireError (0x6FC0B0) does, so a cloaked object out of range gets FIRE_CLOAKED.
	*/
	if (Cloak != UNCLOAKED && weapon->IsDecloakToFire && !Passenger_Decloaks_Transport(*this)) {
		if (RTTI != RTTI_AIRCRAFT || Cloak == CLOAKED) {
			return(FIRE_CLOAKED);
		}
	}

	/*
	**	The target must be within range, and no wall or cliff may stop the shot, in order to allow firing.
	*/
	if (!Is_Close_Enough(target, which)) {
		return(FIRE_RANGE);
	}

	if (TClass->IsHunterSeeker) {
		return(FIRE_RANGE);
	}
	return(FIRE_OK);
}


/***********************************************************************************************
 * TechnoClass::Stun -- Prepares the object for removal from the game.                         *
 *                                                                                             *
 *    This routine handles cleaning up this techno object from the game system so that when    *
 *    it is subsequently removed, it doesn't leave any loose ends.                             *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   12/23/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
void TechnoClass::Stun(void)
{
	Assign_Target(NULL);
	Assign_Destination(NULL);
	Transmit_To_All(RADIO_OVER_OUT);
	Detach_All();
	Unselect();
}


// Whether this is a spawned aircraft, other than a missile, firing on its target with ammunition left: statuses 5 to 9 of
// AircraftClass::Do_MISSION_ATTACK are the second shot and the strafing run.
static bool Is_Spawn_In_Attack_Run(TechnoClass const * techno)
{
	return(techno->RTTI == RTTI_AIRCRAFT && techno->TClass->IsSpawned && !techno->TClass->IsMissileSpawn && techno->Ammo != 0
		&& techno->CurrentMission == MISSION_ATTACK && techno->Status >= 5 && techno->Status <= 9);
}


/***********************************************************************************************
 * TechnoClass::Assign_Target -- Assigns the targeting computer with specified target.         *
 *                                                                                             *
 *    Use this routine to set the targeting computer for this object. It checks to make sure   *
 *    that targeting of itself is prohibited.                                                  *
 *                                                                                             *
 * INPUT:   target   -- The target for this object to attack.                                  *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   12/23/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
void TechnoClass::Assign_Target(AbstractClass * target)
{
	if (target != NULL && Debug_Ai_Stopped(House, true)) {
		target = NULL;
	}

	// Infantry record their own assignment before calling here, and buildings are not recorded.
	RTTIType const rtti = Fetch_RTTI();
	if (rtti != RTTI_INFANTRY && rtti != RTTI_BUILDING) {
		Sync_Record_Target(*this, target, (uintptr_t)_ReturnAddress());
	}

	AbstractClass * old_target = TarCom;

	// Every assignment clears the flag, the same target included (TechnoClass::SetTarget, 0x6FCDB0).
	IsOpportunityTarget = false;
	if (target == TarCom) return;

	// A designator that changes or drops its target sends its airstrike planes home (TechnoClass::SetTarget, 0x6FCDB0, into AirstrikeClass::ClearTarget, 0x41DB40).
	Abort_Airstrike(false);
	Clear_Airstrike_Designation();

	if (target == NULL) {
		target = NULL;
	} else if (Is_Spawn_In_Attack_Run(this)) {
		// A new target ends the run: the aircraft drops its ammunition and takes no target (TechnoClass::SetTarget, 0x6FCDB0).
		AUTOTEST_LOG("spawn run ended %s frame %d status %d ammo %d\n", TClass->Name(), Frame, Status, Ammo);
		Ammo = 0;
		target = NULL;
	} else {

		// A temporal or locomotor weapon and an airstrike caller aim at the bunker of a bunkered vehicle (TechnoClass::SetTarget, 0x6FCDB0).
		TechnoClass * const inside = target->As_TechnoClass();
		if (inside != NULL && inside->Is_Bunkered()) {
			WeaponTypeClass const * first = Get_Class_Weapon_Data(0)->Weapon;
			bool const lifts = first != NULL && first->WarheadPtr != NULL && first->WarheadPtr->IsLocomotor;
			if (TemporalImUsing || lifts || TClass->AirstrikeTeam > 0) {
				target = inside->BunkerLinkedItem;
			}
		}

		/*
		**	Prevent targeting of self.
		*/
		if (target == this) {
			target = &Map[(Coord const &)PositionCoord];
		} else {

			/*
			**	Make sure that the target is not already dead.
			*/
			ObjectClass * object = As_Object(target);
			if (object != NULL && (object->IsActive == false || object->Strength == 0)) {
				target = NULL;
			}
		}
	}

	/*
	**	Set the unit's targeting computer.
	*/
	Set_Ref(this, TarCom, target);

	if (target == NULL) {
		FiringState.Stop_Delay();
	} else if (RTTI == RTTI_UNIT && static_cast<UnitClass *>(this)->Is_Fire_Up_Type()) {
		static_cast<UnitClass *>(this)->Restart_Fire_Up();
	}

	// Losing the target cancels a queued spawn target (TechnoClass::SetTarget, 0x6FCDB0).
	if (target == NULL && SpawnManager) {
		SpawnManager->Set_Target(NULL);
	}

	if (target != NULL) {
		IsBurstResetPending = false;
		BurstResetTimer = 0;
	} else if (old_target != NULL) {
		IsBurstResetPending = false;
		BurstResetTimer = 0;

		if (BurstIndex != 0) {
			int which = What_Weapon_Should_I_Use(old_target);
			WeaponTypeClass const * weapon = Get_Class_Weapon_Data(which)->Weapon;
			if (weapon != NULL && weapon->Burst > 1) {
				int old_burst_index = BurstIndex;
				BurstIndex = weapon->Burst;
				BurstResetTimer = Rearm_Delay(which);
				BurstIndex = old_burst_index;
				IsBurstResetPending = true;
			}
		}

		if (!IsBurstResetPending) {
		BurstIndex = 0;
	}
	} else if (!IsBurstResetPending) {
		BurstIndex = 0;
		BurstResetTimer = 0;
	}

	if (ParticleSystems[ATTACHED_PARTICLE_FIRE]) {
		if (!In_Range(target)) {
			ParticleSystems[ATTACHED_PARTICLE_FIRE]->Delete_Me();
			Set_Ref(this, ParticleSystems[ATTACHED_PARTICLE_FIRE], NULL);
		}
	}
}


/***********************************************************************************************
 * TechnoClass::Rearm_Delay -- Calculates the delay before firing can occur.                   *
 *                                                                                             *
 *    This function calculates the delay between shots. It determines this from the standard   *
 *    rate of fire (ROF) of the base class and modifies it according to game speed and         *
 *    whether this is the first or second shot. All single shot attackers consider their       *
 *    shots to be "second" since the second shot is the one handled normally. The first shot   *
 *    usually gets assigned a much shorter delay time before the next shot can fire.           *
 *                                                                                             *
 * INPUT:   second   -- bool; Is this the second of a two shot salvo?                          *
 *                                                                                             *
 * OUTPUT:  Returns with the number of game frames to delay before the next shot may fire.     *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   12/26/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
int TechnoClass::Rearm_Delay(int which) const
{
	if (RTTI == RTTI_BUILDING && Ammo > 1) {
		return(1);
	}

	WeaponTypeClass * weapon = Get_Class_Weapon_Data(which)->Weapon;
	if (weapon == NULL) {
		return(1);
	}

	if (weapon->IsSonic
		|| (weapon->UseSparkParticles && ParticleSystems[ATTACHED_PARTICLE_SPARK])
		|| (weapon->UseFireParticles && ParticleSystems[ATTACHED_PARTICLE_FIRE])
		|| (weapon->IsRailgun && ParticleSystems[ATTACHED_PARTICLE_RAILGUN])) {

		return(weapon->ROF);
	}

	if (BurstIndex < weapon->Burst && !FiringState.IsRearmForced) {
		// Burst.Delays does not apply to aircraft, which fire through their own attack runs (Phobos).
		int delay = RTTI != RTTI_AIRCRAFT ? weapon->Burst_Delay(BurstIndex) : -1;
		if (delay < 0 && BurstIndex > 0 && BurstIndex <= 4 && What_Am_I() == RTTI_UNIT) {
			delay = static_cast<UnitClass const *>(this)->Class->BurstDelay[BurstIndex - 1];
		}
		if (delay == -1) delay = Random_Pick(3, 5);
		return(delay);

	} else {
		int delay = weapon->ROF * House->ROFBias * AttachedEffects.ROF_Multiplier() + weapon->Keys.Pick_Rearm_Extra();

		if (Has_Ability(ABILITY_ROF)) {
			delay = VeteranRules::Multiplied(delay, Rule->VeteranROF);
		}

		if (Is_Bunkered()) {
			double const multiplier = Bunker_Multiplier(*this, &PhobosBuildingKeys::BunkerROFMultiplier, Rule->BunkerROFMultiplier);
			if (multiplier != 0) {
				delay = (int)(delay / multiplier);
			}
		}

		// A garrison fires faster the more occupants it has, as TechnoClass::GetROF (0x6FCFA0) works it out.
		BuildingClass const * garrison = RTTI == RTTI_BUILDING ? static_cast<BuildingClass const *>(this) : NULL;
		if (garrison != NULL && garrison->Can_Occupy_Fire()) {
			delay /= garrison->Occupants.Count();
			double const multiplier = garrison->Class->PhobosKeys.OccupyROFMultiplier.value_or(Rule->OccupyROFMultiplier);
			if (multiplier > 0) {
				delay = (int)(delay / multiplier);
			}
		}
		return(delay);
	}

	return(3);
}


/// <summary>
/// Fetches the point an electric bolt or radiation beam ends on. An object is aimed at by its target
/// point, which for a structure is its center plus the type's TargetCoordOffset, and a cell by its
/// center (FUN_006FD460, 0x6FD460, and FUN_006FD620, 0x6FD620).
/// </summary>
static Coord Beam_Target_Coord(AbstractClass * target)
{
	Coord const coord = Beam_Coord(*target);
	if (AutoTest_Active()) {
		Coord const center = target->Center_Coord();
		DebugString("AUTOTEST beam end %d,%d,%d center %d,%d,%d\n", coord.X, coord.Y, coord.Z, center.X, center.Y, center.Z);
	}
	return(coord);
}


// Where a beam of the weapon is drawn to. VisualScatter moves it off the target by a random distance (Phobos).
static Coord Drawn_Beam_End(AbstractClass * target, WeaponTypeClass const * weapon)
{
	Coord const coord = Beam_Target_Coord(target);
	if (!weapon->Keys.IsBeamScattered) {
		return(coord);
	}
	int const distance = Random_Pick(Rule->WeaponDefault.BeamScatterMin, Rule->WeaponDefault.BeamScatterMax);
	return(Coord_Scatter(coord, distance));
}


Coord TechnoClass::Mounting_Coord(int which, int burst_index) const
{
	TechnoClass * const self = const_cast<TechnoClass *>(this);
	int const current = BurstIndex;
	self->BurstIndex = burst_index;
	Coord const coord = Turret_Coord(which);
	self->BurstIndex = current;
	return(coord);
}


/// <summary>
/// Draws an electric bolt from the weapon's mounting to the target, as gamemd's FUN_006FD460 and
/// FUN_006FD570 do (GetFLH). A vehicle's first bolt follows its mounting while the bolt lasts.
/// </summary>
void TechnoClass::Electric_Zap(AbstractClass * target, int which, WeaponTypeClass const * weapon)
{
	if (target == NULL) {
		return;
	}

	Coord source = Turret_Coord(which);

	// A structure's bolt sorts with the height its mounting is drawn above the structure.
	int zadjust = 0;
	if (RTTI == RTTI_BUILDING) {
		Point2D muzzle;
		Point2D base;
		TacticalMap->Coord_To_Pixel(source, muzzle);
		TacticalMap->Coord_To_Pixel(Render_Coord(), base);
		zadjust = muzzle.Y - base.Y;
		if (weapon->Keys.IsBoltDepthClamped.value_or(Rule->WeaponDefault.IsBoltDepthClamped)) {
			zadjust = std::min(zadjust, 0);
		}
	}

	EBoltClass * bolt = EBoltClass::Fire_For_Weapon(weapon, source, Drawn_Beam_End(target, weapon), zadjust);
	bolt->Set_Owner(this, which);
}


/***********************************************************************************************
 * TechnoClass::Laser_Zap -- Fires laser zap at the target specified.                          *
 *                                                                                             *
 *    This routine is used to fire a laser zap at the target specified.                        *
 *                                                                                             *
 * INPUT:   target   -- The target to fire the zap at.                                         *
 *                                                                                             *
 *          which    -- Which weapon is this zap associated with (0=primary, 1=secondary).     *
 *                                                                                             *
 *          window      -- The clipping window to use when rendering.                          *
 *                                                                                             *
 *          source_coord   -- The coordinate that the zap is to originate from. This is an     *
 *                            override value and if not specifide, the normal fire coordinate  *
 *                            is used.                                                         *
 *                                                                                             *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/30/1996 BWG : Created.                                                                 *
 *   09/30/1996 JLB : Uses standard facing conversion and distance routines.                   *
 *=============================================================================================*/
void TechnoClass::Laser_Zap(AbstractClass * target, int which, WeaponTypeClass const * weapon, Coord const & source_coord)
{
	Coord source;
	Coord dest;
	int zadjust = 0;
	int duration = weapon->LaserDuration;

	if (source_coord != COORD_NONE) {
		source = source_coord;
	} else {
		source = Turret_Coord(which);

		// A structure's beam sorts by how far its muzzle is drawn above its render point. The adjust is
		// never positive, and an object that is not a structure uses zero (TechnoClass::CreateLaser, 0x6FD210).
		if (RTTI == RTTI_BUILDING) {
			Point2D muzzle = TacticalMap->Coord_To_Pixel_Absolute(source);
			Point2D base = TacticalMap->Coord_To_Pixel_Absolute(Render_Coord());
			zadjust = std::min(muzzle.Y - base.Y, 0);
		}
	}

	dest = weapon->Keys.IsBeamScattered ? Drawn_Beam_End(target, weapon) : Beam_Coord(*target);
	zadjust += weapon->Keys.LaserZAdjust.value_or(Rule->WeaponDefault.LaserZAdjust);

	if (RTTI == RTTI_BUILDING) {
		((BuildingClass *)this)->IsCharging = false;
	}

	// An IsHouseColor laser uses the house's laser color inside and half of it outside. Its spread is the weapon's, as in TechnoClass::CreateLaser (0x6FD210).
	RGBClass inner;
	RGBClass outer;
	Weapon_Beam_Colors(weapon, House, inner, outer);
	RGBClass const spread = weapon->LaserOuterSpread;
	LaserDrawClass * beam = new LaserDrawClass(source, dest, zadjust, inner, outer, spread, duration, false, true, 1.0, 0.0);
	beam->IsHouseColor = weapon->IsHouseColor;
	beam->EmissiveStrength = weapon->EmissiveStrength;
	beam->CoreThickness = weapon->LaserThickness;
	beam->Follow_Objects(source_coord == COORD_NONE ? this : NULL, target, which, *weapon);

	// A house colored beam is drawn thick. A Prism Tower's is 3 lines out, or 5 while other towers support it; any other
	// structure's stays 1, and a unit's takes 2 (TechnoClass::Fire, 0x6FDD50). No wave is made for a laser; gamemd makes
	// only sonic and magnetron waves.
	if (RTTI == RTTI_BUILDING) {
		BuildingClass const * building = (BuildingClass const *)this;
		if (building->Uses_Ares_Prism() && building->Is_Prism_Firer()) {
			beam->IsSupported = building->SupportingPrisms > 0;
			beam->Thickness = 3 + building->PrismBeamBoost;
		} else if (building->Is_Prism_Firer()) {
			beam->Thickness = 3;
			if (building->SupportingPrisms > 0) {
				beam->IsSupported = true;
				beam->Thickness = 5;
			}
		}
	} else if (weapon->IsHouseColor) {
		beam->Thickness = 2;
	}

	// An IsSingleColor laser is drawn as a house colored one in its own inner color, LaserThickness lines out, and
	// brightened as a supported beam when that is more than 3 (Phobos).
	if (weapon->IsSingleColor && !weapon->IsHouseColor) {
		beam->IsHouseColor = true;
		if (weapon->LaserThickness > 1) {
			beam->Thickness = weapon->LaserThickness;
		} else if (RTTI != RTTI_BUILDING) {
			beam->Thickness = 2;
		}
		beam->IsSupported = beam->Thickness > 3;
	}
}


/// <summary>
/// Fetches the barrel elevation needed to hit a target.
/// This routine is used when aiming a weapon that lobs its shot, solving the ballistic arc
/// to where the target is predicted to be by the time the shot arrives. When no arc will
/// reach, a fixed fallback pitch is used rather than aiming flat.
/// </summary>
/// <param name="target">The target to aim at. If NULL, the resting fire angle is used.</param>
/// <returns>Returns with the pitch to set the barrel to.</returns>
DirType TechnoClass::Barrel_Pitch(AbstractClass * target) const
{
	DirType pitch(Dir256(TClass->FireAngle));
	if (target != NULL) {
		Coord predicted = Predict_Target_Coord();
		Coord coord = predicted - Turret_Coord();
		WeaponTypeClass const * weapon = PrimaryWeapon;
		double const gravity = weapon->Bullet != NULL ? weapon->Bullet->Pull() : Rule->Gravity;
		if (!Calculate_Projectile_Pitch(Should_Use_High_Arc(0), weapon->MaxSpeed, Gamemd_Length_2D(coord.X, coord.Y), coord.Z, gravity, pitch)) {
			pitch = DIR_NW;
		}
	}
	return(pitch);
}


/// <summary>
/// Reveals the ground within three cells of a firer that is hidden from the owner of its target.
/// </summary>
/// <remarks>
/// Applies to RevealOnFire weapons whose target is an object of a human player. The firer is
/// revealed when it belongs to another house and is undiscovered by that player, or when it
/// stands on shroud or fog for that player and is not one of that player's aircraft.
/// </remarks>
static void Reveal_Firer_On_Fire(TechnoClass * firer, AbstractClass * target, WeaponTypeClass const * weapon)
{
	ObjectClass * obj = target->As_ObjectClass();
	HouseClass * tgt_owner = (obj != NULL) ? obj->Owner_HouseClass() : NULL;
	HouseClass * viewer = (tgt_owner != NULL) ? tgt_owner->Player_View() : NULL;
	if (viewer == NULL || !weapon->IsRevealOnFire) {
		return;
	}

	Coord coord = firer->Center_Coord();
	bool owned = (firer->House == viewer);
	bool hidden = Map.Is_Shrouded(coord, viewer) || Map.Is_Fogged(coord, viewer);
	if ((!owned && !firer->DiscoveredBy[viewer]) || (hidden && (firer->RTTI != RTTI_AIRCRAFT || !owned))) {
		Map.Sight_From(coord, 3, tgt_owner);
	}
}


/// <summary>
/// Returns the damage one shot of the weapon deals from this object.
/// The weapon's Damage is scaled by the house and object firepower biases, attached effects,
/// veterancy, bunker, garrison and transport multipliers. Each step is truncated to an integer (TechnoClass::Fire, 0x6FDD50).
/// Sonic and fire-particle weapons deal no damage.
/// </summary>
/// <param name="weapon">The weapon being fired.</param>
int TechnoClass::Fire_Damage(WeaponTypeClass const * weapon) const
{
	int firepower = weapon->Attack;
	if (!weapon->Applies_Damage()) {
		firepower = 0;
	}
	if (firepower > 0) {
		firepower = (int)(House->FirepowerBias * FirepowerBias * AttachedEffects.Firepower_Multiplier() * weapon->Attack);
		if (Has_Ability(ABILITY_FIREPOWER)) {
			firepower = VeteranRules::Multiplied(firepower, Rule->VeteranCombat);
		}
		if (Is_Bunkered()) {
			firepower = (int)(firepower * Bunker_Multiplier(*this, &PhobosBuildingKeys::BunkerDamageMultiplier, Rule->BunkerDamageMultiplier));
		}
	}
	if (Is_Firing_Garrison()) {
		firepower = (int)(firepower * static_cast<BuildingClass const *>(this)->Class->PhobosKeys.OccupyDamageMultiplier.value_or(Rule->OccupyDamageMultiplier));
	}
	if (IsInOpenToppedTransport) {
		// The transport's OpenTopped.DamageMultiplier and the passenger's OpenTransport.DamageMultiplier both apply (Phobos).
		double const transport = Transporter != NULL ? Transporter->TClass->OpenToppedDamageMultiplier.value_or(Rule->OpenToppedDamageMultiplier) : Rule->OpenToppedDamageMultiplier;
		firepower = (int)(firepower * transport * TClass->OpenTransportDamageMultiplier.value_or(Rule->OpenTransportDamageMultiplier));
	}
	return(firepower);
}


/// <summary>
/// Returns what the firepower of this object multiplies damage by, for the keys of Phobos that apply it to something other than a shot:
/// the bonuses of Fire_Damage as one number, of which only one of the garrison, the bunker and the open transport counts.
/// </summary>
double TechnoClass::Firepower_Multiplier(void) const
{
	double multiplier = House->FirepowerBias * FirepowerBias * AttachedEffects.Firepower_Multiplier();
	if (Has_Ability(ABILITY_FIREPOWER)) {
		multiplier *= Rule->VeteranCombat;
	}
	if (Is_Firing_Garrison()) {
		multiplier *= static_cast<BuildingClass const *>(this)->Class->PhobosKeys.OccupyDamageMultiplier.value_or(Rule->OccupyDamageMultiplier);
	} else if (Is_Bunkered()) {
		multiplier *= Bunker_Multiplier(*this, &PhobosBuildingKeys::BunkerDamageMultiplier, Rule->BunkerDamageMultiplier);
	} else if (IsInOpenToppedTransport && Transporter != NULL) {
		multiplier *= Transporter->TClass->OpenToppedDamageMultiplier.value_or(Rule->OpenToppedDamageMultiplier)
			* TClass->OpenTransportDamageMultiplier.value_or(Rule->OpenTransportDamageMultiplier);
	}
	return(multiplier);
}


/// <summary>
/// Returns the damage this object's shot with the weapon is estimated to deal to the target,
/// which is subtracted from the target's EstimatedHealth (TechnoClass::ApplyDamage_Calc, 0x6FDB80).
/// </summary>
/// <param name="target">The object the shot would hit.</param>
/// <param name="weapon">The weapon that fires the shot.</param>
/// <returns>Returns the estimated damage. A sonic or fire-particle weapon estimates none, and a
/// non-positive Damage is returned unchanged.</returns>
int TechnoClass::Estimated_Damage(TechnoClass const * target, WeaponTypeClass const * weapon) const
{
	if (target == NULL) {
		return(0);
	}
	if (!weapon->Applies_Damage()) {
		return(0);
	}

	int damage = weapon->Attack;
	if (damage <= 0) {
		return(damage);
	}

	// The firepower steps match Fire_Damage, without its bunker, garrison and transport multipliers.
	int firepower = (int)(House->FirepowerBias * FirepowerBias * damage);
	if (Has_Ability(ABILITY_FIREPOWER)) {
		firepower = VeteranRules::Multiplied(firepower, Rule->VeteranCombat);
	}

	// The divisor is the target's house country multiplier for this object's type category, times this object's ArmorBias.
	int estimate = (int)(firepower / (target->House->Country_Armor_Multiplier(TClass) * ArmorBias));
	if (target->Has_Ability(ABILITY_STRONGER)) {
		estimate = VeteranRules::Divided(estimate, Rule->VeteranArmor);
	}
	if (estimate < 1) {
		estimate = 1;
	}
	return(Modify_Damage(estimate, weapon->WarheadPtr, target->Class_Of()->Armor, 0));
}


AbstractClass * TechnoClass::Spray_Or_Area_Fire_Target(AbstractClass * target, WeaponTypeClass const * weapon)
{
	// A SprayAttack object strikes a ring of eight points one cell out, starting each burst at a random point and
	// spacing its shots evenly round the ring; an AreaFire weapon strikes the firer's own cell (TechnoClass::Fire, 0x6FE140).
	if (TClass->IsSprayAttack) {
		static Coord const spray[8] = {
			Coord(256, 0, 0), Coord(180, 180, 0), Coord(0, 256, 0), Coord(-180, 180, 0),
			Coord(-256, 0, 0), Coord(-180, -180, 0), Coord(0, -256, 0), Coord(180, -180, 0)
		};
		if (BurstIndex == 0) {
			SprayIndex = Random_Pick(0, 7);
		} else {
			SprayIndex = (SprayIndex + 8 / weapon->Burst) % 8;
		}
		target = &Map[Get_Coord() + spray[SprayIndex]];
	} else if (weapon->IsAreaFire) {
		target = Area_Fire_Target(weapon);
	}
	return(target);
}


/// <summary>
/// Picks where an AreaFire weapon strikes (Phobos AreaFire.Target): the firer's cell, the firer itself, or a cell
/// drawn at random within the weapon's range. Returns NULL, so that no shot is fired, when the cell and its objects
/// fail the weapon's CanTarget, or for a random cell when no cell in range passes CanTarget and CanTargetHouses.
/// </summary>
AbstractClass * TechnoClass::Area_Fire_Target(WeaponTypeClass const * weapon)
{
	CellClass * cell = &Map[Get_Cell()];
	if (weapon->AreaFireTarget == PhobosRules::AREA_FIRE_BASE && !weapon->Has_Target_Filter()) {
		return(cell);
	}
	// A bridge counts as land for a firer on it, or for a cell whose bridge deck is level with the firer's cell.
	auto const bridge_is_land = [&](CellClass const * where) {
		return(where->Is_Bridge_Here() && (IsOnBridge || where->Height + BRIDGE_LEPTON_HEIGHT / LEVEL_LEPTON_H == cell->Height));
	};
	switch (weapon->AreaFireTarget) {
		case PhobosRules::AREA_FIRE_RANDOM: {
			int const count = Cell_Spread_Count((int)((double)weapon->Range / CELL_LEPTON_W + 0.99));
			for (int step = 0; step < count; step++) {
				Cell const where = Get_Cell() + Cell_Spread_Offset((step + Random_Pick(0, count - 1)) % count);
				if (!Map.Is_Valid(where)) {
					continue;
				}
				CellClass * candidate = &Map[where];
				if (Phobos_Cell_And_Objects_Allowed(candidate, weapon->CanTarget, weapon->CanTargetHouses, House, true, bridge_is_land(candidate))) {
					return(candidate);
				}
			}
			return(NULL);
		}

		case PhobosRules::AREA_FIRE_SELF:
			return(Phobos_Cell_And_Objects_Allowed(cell, weapon->CanTarget, weapon->CanTargetHouses, NULL, false, IsOnBridge) ? this : NULL);

		default:
			return(Phobos_Cell_And_Objects_Allowed(cell, weapon->CanTarget, weapon->CanTargetHouses, NULL, false, bridge_is_land(cell)) ? cell : NULL);
	}
}


/// <summary>
/// Counts a shot that leaves this object for DiscardOn=firing, and applies the weapon's AttachEffect.* keys (Phobos)
/// to the object it is aimed at. A call that does not fire (no strike cell, a busy or refused shot) must not reach here.
/// </summary>
void TechnoClass::Apply_Shot_Effects(AbstractClass * target, WeaponTypeClass const * weapon)
{
	AttachedEffects.Phobos.Note_Fired();
	if (Passenger_Decloaks_Transport(*this)) {
		Transporter->Do_Uncloak(true);
	}
	if (weapon->EffectAttach.Is_Set() && target->Is_Techno()) {
		((TechnoClass *)target)->AttachedEffects.Phobos.Apply_Hit((TechnoClass *)target, weapon->EffectAttach, this, House, weapon->WarheadPtr);
	}
}


/// <summary>
/// Handles a weapon that fires no projectile, and refuses a shot while this object's attached
/// particle system or sonic wave from an earlier shot is still active. Returns true when Fire_At
/// must return NULL.
/// </summary>
bool TechnoClass::Fire_Without_Projectile(AbstractClass * target, WeaponTypeClass * weapon, int which)
{
	// A Suicide weapon destroys the firer, whose death weapon then explodes (TechnoClass::Fire, 0x6FDD50).
	if (weapon->IsSuicide) {
		DebugString("Suicide: %s fires %s\n", TClass->Name(), weapon->Name());
		int damage = TClass->MaxStrength;
		Take_Damage(damage, 0, Rule->C4Warhead, NULL, true, false);
		return(true);
	}

	// A DrainWeapon starts draining once the firer is over the structure, and sends it there first (TechnoClass::Fire, 0x6FDD50).
	if (weapon->IsDrainWeapon) {
		if (target->Is_Techno() && ((TechnoClass *)target)->TClass->IsDrainable && DrainTarget == NULL) {
			if (Map[Get_Cell()].Cell_Building() == target) {
				Start_Drain((TechnoClass *)target);
				if (AutoTest_Active() && AutoTest_Fire_Logging()) {
					DebugString("AUTOTEST fire frame %d %s weapon %s drain starts\n", (int)Frame, TClass->Name(), weapon->Name());
				}
				Assign_Target(NULL);
			} else if (Is_Foot() && ((FootClass *)this)->NavCom == NULL) {
				Assign_Destination(&Map[((TechnoClass *)target)->Center_Coord().As_Cell()]);
			}
		}
		return(true);
	}

	// A DiskLaser weapon draws its ring and strikes when the ring closes, at an object or at a cell (TechnoClass::Fire, 0x6FDD50).
	if (weapon->IsDiskLaser) {
		if (!DiskLaser.Is_Active()) {
			// The burst index advances before the rate is read, as TechnoClass::Fire (0x6FDD50) does,
			// so a one-shot laser waits out its full ROF rather than the short burst delay.
			BurstIndex++;
			DiskLaser.Fire(this, target, weapon, Fire_Damage(weapon));
			Apply_Shot_Effects(target, weapon);
			LastFireFrame = Frame;
			Arm = Rearm_Delay(which);
			ChargeTurretDelay = (int)Arm;
			FiringState.Start_Charge_Turret(*weapon, BurstIndex, ChargeTurretDelay);
			BurstIndex %= weapon->Burst;
			if (AutoTest_Active() && AutoTest_Fire_Logging()) {
				DebugString("AUTOTEST fire frame %d %s weapon %s disk laser rearm %d\n", (int)Frame, TClass->Name(), weapon->Name(), (int)Arm);
			}
		}
		return(true);
	}

	// A Spawner weapon sends the carried aircraft or missiles instead of a projectile (TechnoClass::Fire, 0x6FDD50).
	if (weapon->IsSpawner) {
		if (SpawnManager) {
			SpawnManager->Set_Target(target);
		}
		Reveal_Firer_On_Fire(this, target, weapon);
		return(true);
	}

	if (weapon->WarheadPtr != NULL && weapon->WarheadPtr->LimpetFactor > 0 && target->Is_Techno() == true) {
		TechnoClass * techno = (TechnoClass *)target;
		if (!techno->LimpetType[House]) {
			techno->LimpetType.Set(House);
			techno->LimpetSpeedFactor = (double)(100 - weapon->WarheadPtr->LimpetFactor) / 100.0;
			PrimaryFacing.Set_ROT((int)((double)TClass->ROT * techno->LimpetSpeedFactor));
			SecondaryFacing.Set_ROT((int)((double)TClass->Turret_ROT() * techno->LimpetSpeedFactor));
			if (weapon->Sound.Count() > 0) {
				Sound_Effect((VocType)weapon->Sound.Pick(SoundRandomSeed));
			}
			if (techno->Tag != NULL) {
				techno->Tag->Spring(TEVENT_LIMPED, techno);
			}
			DebugString("Limped %s\n", (char const *)techno->TClass->IniName);
			Apply_Shot_Effects(target, weapon);
			Delete_Me();
		}
		return(true);
	}

	if ((weapon->UseFireParticles && ParticleSystems[ATTACHED_PARTICLE_FIRE])
		|| (weapon->IsRailgun && ParticleSystems[ATTACHED_PARTICLE_RAILGUN])
		|| (weapon->UseSparkParticles && ParticleSystems[ATTACHED_PARTICLE_SPARK])
		|| (weapon->IsSonic && Wave)) {

		return(true);
	}
	return(false);
}


void TechnoClass::Apply_Ballistic_Scatter(BulletClass const * bullet, Coord & displacement, Coord const & turret_coord, int which)
{
	/*
	**	An inaccurate arcing shell moves its aim (TechnoClass::Fire, 0x6FDD50). A shell that is
	**	not a flak shell, or is invisible, takes a spread of half to all of BallisticScatter. A
	**	flak shell that stays visible takes a share of BallisticScatter that grows with its
	**	distance to the target over its weapon's range.
	*/
	char const * path = "A";
	int spread = 0;
	int distance = 0;
	int range = 0;
	bool const ground_path = !bullet->Class->FlakScatter || bullet->Class->IsInvisible;
	auto const bounds = ProjectileRules::Ballistic_Scatter_Bounds(Rule->BallisticScatter, bullet->Class->BallisticScatterMin, bullet->Class->BallisticScatterMax, ground_path);
	if (ground_path) {
		spread = Scen->RandomNumber(bounds.first, bounds.second);
	} else {
		path = "B";
		distance = Gamemd_Length_3D(displacement.X, displacement.Y, displacement.Z);
		range = Weapon_Range(which);
		int const share = Scen->RandomNumber(bounds.first, bounds.second);
		spread = range > 0 ? (share * distance) / range : 0;
	}
	int const angle = Scen->RandomNumber(0, 0x7FFFFFFE);
	Coord const aim = displacement;
	displacement = Ballistic_Offset(displacement, spread, angle);
	AUTOTEST_LOG("scatter fire %s path %s range %d dist %d spread %d angle %d: aim %d,%d -> %d,%d\n", bullet->Class->Name(), path, range, distance, spread, angle, turret_coord.X + aim.X, turret_coord.Y + aim.Y, turret_coord.X + displacement.X, turret_coord.Y + displacement.Y);
}


/// <summary>
/// Returns the facing a new projectile leaves at, sets the bullet's top speed, and lowers
/// max_speed to the launch speed. A dropping projectile also moves fire_coord to this object's
/// center. Each call advances RadialFireIndex when the type has RadialFireSegments.
/// </summary>
DirType TechnoClass::Launch_Direction(BulletClass * bullet, WeaponTypeClass const * weapon, Coord const & displacement, Coord & fire_coord, int & max_speed)
{
	BulletTypeClass const & btype = *weapon->Bullet;
	DirType dir;

	/*
	**	If the projectile is a homing type (such as a missile), then it will
	**	launch in the direction the turret is facing, NOT necessarily the same
	**	direction as the target.
	*/
	if (btype.ROT != 0 || btype.IsDropping) {
		dir = Fire_Direction();
		if (btype.IsDropping) {
			fire_coord = Center_Coord();
		}
	} else {
		dir = Gamemd_Atan2((double)-displacement.Y, (double)displacement.X);
	}

	if (max_speed > displacement.Gamemd_Length() / 2) {
		max_speed = displacement.Gamemd_Length() / 2;
	}

	// A homing or vertical projectile launches at speed 1 and builds up to its weapon's speed, unless the firer's type has
	// RadialFireSegments (TechnoClass::Fire, 0x6FDD50). A homing one is slowed to speed 1 again when it is placed on the map.
	int const segments = TClass->RadialFireSegments;
	if (weapon->Bullet->ROT > 0 || weapon->Bullet->IsVertical) {
		bullet->MaxSpeed = weapon->MaxSpeed;
		if (segments == 0) {
			max_speed = 1;
		}
	}

	// With RadialFireSegments above zero, each shot leaves at the next angle of a 180-degree fan centered on the
	// body facing, from 90 degrees on its right to 90 degrees on its left. The counter wraps after the last segment.
	if (segments > 0) {
		double const step = -9.587672516830327e-05;
		double const angle = (M_PI / segments) * RadialFireIndex - M_PI / 2;
		double const raw = (((PrimaryFacing.Current().As_Int() - 0x3FFF) * step) + angle - M_PI / 2) * -10430.060040584269;
		dir = DirType((int)(short)(int)raw);
		RadialFireIndex++;
		if (RadialFireIndex >= segments) {
			RadialFireIndex = 0;
		}
	}
	return(dir);
}


/// <summary>
/// Sets pitch to the launch pitch of a new projectile, leaving it unchanged for a low
/// non-arcing, non-voxel shot. Returns false when an arcing projectile cannot reach the target
/// at max_speed.
/// </summary>
bool TechnoClass::Launch_Pitch(BulletClass const * bullet, int which, int max_speed, Coord displacement, Coord const & turret_coord, DirType & pitch) const
{
	bool valid_arc = true;
	if (bullet->Class->IsArcing) {
		double const gravity = bullet->Class->Pull();
		int planar = Point2D(displacement).Gamemd_Length();
		valid_arc = Calculate_Projectile_Pitch(Should_Use_High_Arc(which), max_speed, planar, displacement.Z, gravity, pitch);
	} else if (bullet->Class->Keys.VerticalInitialFacing.value_or(bullet->Class->IsVertical && !bullet->Class->IsVoxel && Are_Phobos_Rules())) {
		// VerticalInitialFacing=yes (Phobos, which sets it for a Vertical projectile too): nose down at a lower target, and level at any other.
		pitch = bullet->TarCom->Center_Coord().Z < Center_Coord().Z ? DirType(-M_PI / 2) : DirType(0.0);
		AUTOTEST_LOG("VerticalInitialFacing of %s: %s\n", bullet->Class->Name(), pitch == DirType(0.0) ? "level" : "down");
	} else if (bullet->Class->IsVoxel && !bullet->Class->Keys.VerticalInitialFacing.has_value()) {
		// A plain 0 is DirType's straight up, so level flight is 0.0 radians and a Vertical projectile falls.
		pitch = bullet->Class->IsVertical ? DirType(-M_PI / 2) : DirType(0.0);
	} else {
		int abs_z = abs(displacement.Z);
		if (abs_z > 200) {
			double y = 20.0;
			BuildingClass * building = TarCom->As_BuildingClass();
			if (building != NULL) {
				displacement.Z = 200 * building->Class->ZHeight - turret_coord.Z;
				abs_z = abs((displacement.Z));
				if ((double)abs_z < y) {
					y = 0.0;
				}
			}

			double planar = Point2D(displacement).Gamemd_Length();
			if (planar < 0.05) {
				planar = 0.05;
			}
			double angle = Sim_Atan2f((double)abs_z - y, planar);
			if (displacement.Z < 0) {
				angle = -angle;
			}
			pitch = angle;
		}
	}
	return(valid_arc);
}


void TechnoClass::Play_Fire_Anim_And_Sound(WeaponTypeClass const * weapon, int which, Coord const & fire_coord, BuildingClass * garrison, bool garrison_fire)
{
	/*
	**	Perform any animation effect for this weapon.
	*/
	AnimTypeClass const * a = NULL;
	if (weapon->Anim.Count() > 0) {
		int const entry = weapon->Anim_Picks_By_Facing() ? Shape_Facing_Index(Fire_Direction(), weapon->Anim.Count()) : 0;
		a = weapon->Anim[entry];
	}
	if (a == NULL && IsInOpenToppedTransport) {
		a = weapon->OpenToppedAnim;
	}
	// A garrison's shot takes OccupantAnim even when it is NULL, so the weapon's own anim is not shown (TechnoClass::Fire, 0x6FDD50).
	if (garrison_fire) {
		a = weapon->OccupantAnim;
	}

	/*
	**	Play any sound effect tied to this weapon type.
	*/
	if (weapon->Sound.Count() > 0 && !TClass->IsGattling) {
		Sound_Effect((VocType)weapon->Sound.Pick(SoundRandomSeed), fire_coord);
	}

	/*
	**	If there is a special firing animation, then create and attach it
	**	now.
	*/
	if (a != NULL) {
		// The firing animation starts at the mounting, as the projectile does (TechnoClass::Fire, 0x6FDD50, CStack_74).
		Coord anim_coord = fire_coord;
		AnimClass * anim = new AnimClass(a, anim_coord);
		AUTOTEST_LOG("muzzle frame %d %s weapon %s anim %s of %d facing %d burst %d at %d,%d,%d\n", (int)Frame, TClass->Name(), weapon->Name(), a->Name(), weapon->Anim.Count(), (int)Fire_Direction().As_Int(), BurstIndex, anim_coord.X, anim_coord.Y, anim_coord.Z);
		if (RTTI == RTTI_BUILDING) {
			int zadjust = (anim_coord.Y - Render_Coord().Y) / -4;
			anim->ZAdjust = std::min(zadjust, 0);
			// A structure with occupants draws its shots at -200 (TechnoClass::Fire, 0x6FDD50).
			if (garrison->Occupants.Count() > 0) {
				anim->ZAdjust = -200;
			}
		}
		bool const is_updating = weapon->Anim.Count() > 0 && weapon->Keys.IsAnimUpdating.value_or(Rule->WeaponDefault.IsAnimUpdating);
		if (RTTI != RTTI_BUILDING || is_updating) {
			anim->Attach_To(this);
		}
		if (is_updating) {
			anim->Follow_Firer(*weapon, which, BurstIndex);
		}
	}
}


void TechnoClass::Start_Beam_Effects(AbstractClass * target, WeaponTypeClass const * weapon, int which, Coord const & fire_coord, Coord const & target_coord)
{
	if (weapon->IsSonic) {
		Set_Ref(this, Wave, new WaveClass(fire_coord, target_coord, this, WAVE_SONIC, target, weapon));
	}

	// A magnetron beam is drawn while none is showing, when the weapon is no laser, bolt or radiation weapon. A cell target is enough (TechnoClass::Fire, 0x6FDD50).
	if (weapon->IsMagBeam && !weapon->IsLaser && !weapon->IsElectricBolt && !weapon->IsRadBeam && !weapon->IsRadEruption && Wave == NULL) {
		Set_Ref(this, Wave, new WaveClass(fire_coord, target_coord, this, WAVE_MAGNETRON, target, weapon));
	}

	// A laser wave (Ares Wave.IsLaser and Wave.IsBigLaser) comes with every shot and is not kept in Wave, so it never holds back the next shot.
	WaveType const laser_wave = weapon->Laser_Wave();
	if (laser_wave != WAVE_NONE) {
		new WaveClass(fire_coord, target_coord, this, laser_wave, target, weapon);
	}

	if (TClass->IsTargetLaser && House->Is_Player_Control()) {
		TargetingLaserTimer = UIControls.TargetLaserTime;
	}

	if (weapon->IsElectricBolt && !weapon->IsLaser) {
		Electric_Zap(target, which, weapon);
	}

	// As TechnoClass::Fire (0x6FDD50): a temporal warhead's beam takes ChronoBeamColor. A laser or bolt weapon makes no radiation beam.
	if (weapon->IsRadBeam && !weapon->IsLaser && !weapon->IsElectricBolt) {
		bool const temporal = weapon->WarheadPtr != NULL && weapon->WarheadPtr->IsTemporal;
		RadBeamClass::Fire(Turret_Coord(which), Drawn_Beam_End(target, weapon), Rad_Beam_Color(weapon, House, temporal ? Rule->ChronoBeamColor : Rule->RadColor), weapon->BeamDuration, weapon->BeamAmplitude);
	}

	// An eruption weapon throws arching beams to the cells around the firer, as many cells out as the warhead's whole CellSpread (TechnoClass::Fire, 0x6FDD50).
	if (weapon->IsRadEruption && !weapon->IsLaser && !weapon->IsElectricBolt && !weapon->IsRadBeam && weapon->WarheadPtr != NULL) {
		RadBeamClass::Fire_Eruption(Center_Coord(), (int)weapon->WarheadPtr->CellSpread, Rad_Beam_Color(weapon, House, Rule->RadColor), weapon->BeamDuration, weapon->BeamAmplitude);
	}

	/*
	 * Laser zap animation.
	 */
	if (weapon->IsLaser) {
		BuildingClass * building = As_BuildingClass();
		// A structure's beam takes its colors and duration from its turret weapon, whichever weapon fired (TechnoClass::Fire, 0x6FDD50).
		WeaponTypeClass const * beam_weapon = weapon;
		if (building != NULL) {
			WeaponTypeClass const * turret_weapon = Get_Class_Weapon_Data(TClass->Has_Multiple_Turrets() ? std::max(CurrentWeaponNumber, 0) : 0)->Weapon;
			if (turret_weapon != NULL) {
				beam_weapon = turret_weapon;
			}
		}
		AUTOTEST_LOG("laser zap by %s fired %s beam %s duration %d\n", TClass->Name(), weapon->Name(), beam_weapon->Name(), beam_weapon->LaserDuration);
		Laser_Zap(target, which, beam_weapon, COORD_NONE);
		if (building != NULL) {
			building->BuildingStage.Set_Stage(0);
			building->BuildingStage.Set_Rate(0);
		}
		if (Ammo <= 1 && RTTI == RTTI_BUILDING) {
			BuildingClass * discharge = As_BuildingClass();
			if (discharge != NULL) {
				discharge->Discharge_Turret();
			}
		}
	}
}


/***********************************************************************************************
 * TechnoClass::Fire_At -- Fires projectile at target specified.                         *
 *                                                                                             *
 *    This is the main projectile firing code. Buildings, units, and infantry route fire       *
 *    requests through this function.                                                          *
 *                                                                                             *
 * INPUT:   target   -- The target that the projectile is to be fired at.                      *
 *                                                                                             *
 *          which    -- Which weapon to fire.                                                  *
 *                                                                                             *
 * OUTPUT:  Returns with a pointer to the projectile object that was fired. If no projectile   *
 *          could be created or there was some other illegality detected, the return value     *
 *          will be NULL.                                                                      *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   12/26/1994 JLB : Created.                                                                 *
 *   07/03/1995 JLB : Moving platforms fire inaccurate projectiles.                            *
 *   02/22/1996 JLB : Handles camera "weapon" case.                                            *
 *=============================================================================================*/
BulletClass * TechnoClass::Fire_At(AbstractClass * target, int which)
{
	BulletClass * bullet;            // Projectile.
	DirType dir;                     // The facing to impart upon the projectile.
	Coord target_coord;              // Coordinate of the target.
	Coord fire_coord;                // Coordinate of firing position.
	ObjectClass * object;
	WeaponTypeClass * weapon = Get_Class_Weapon_Data(which)->Weapon;

	/*
	**	If this object doesn't have a weapon, then it is obvious that firing
	**	cannot ever succeed. Return with failure flag.
	*/
	if (weapon == NULL) return(NULL);

	/*
	**	Perform a quick legality check to see if firing can occur.
	*/
	if (Debug_Map || target == NULL) {
		return(NULL);
	}

	// A firer that rides its shot and comes back with it does not leave while it moves (Phobos UnlimboDetonate).
	if (weapon->IsLimboLaunch && weapon->WarheadPtr != NULL && weapon->WarheadPtr->Shot.IsFirerLanded && !weapon->WarheadPtr->IsParasite
		&& Is_Foot() && static_cast<FootClass *>(this)->Locomotion->Is_Really_Moving_Now()) {
		return(NULL);
	}
	if (weapon->Bullet != NULL && FiringState.Is_Shot_Delayed(*this, *weapon, which)) {
		return(NULL);
	}
	if (Recount_Burst(*this, *weapon)) {
		return(NULL);
	}

	// A spray or area shot strikes elsewhere, but its AttachEffect.* keys act on the object it was aimed at.
	AbstractClass * const aimed = target;
	target = Spray_Or_Area_Fire_Target(target, weapon);
	if (target == NULL || Fire_Without_Projectile(target, weapon, which)) {
		return(NULL);
	}
	Apply_Shot_Effects(aimed, weapon);

	/*
	**	Fetch the target coordinate for the target specified.
	*/
	object = target->As_ObjectClass();
	if (object != NULL) {
		target_coord = object->Target_Coord();
	} else {
		target_coord = target->As_Coord();
	}

	/*
	**	Get the location where the projectile should appear.
	*/
	fire_coord = Turret_Coord(which);

	/*
	**	Create the projectile. Then process any special operations that
	**	need to be performed according to the style of projectile
	**	created.
	*/
	int const firepower = Fire_Damage(weapon);
	BuildingClass * garrison = RTTI == RTTI_BUILDING ? static_cast<BuildingClass *>(this) : NULL;

	int max_speed = weapon->MaxSpeed;

	// A projectile with no rate of turn leaves fast enough to carry 1.2 times the flat distance to the target at 45
	// degrees, as measured when it is fired, rather than the weapon's whole range (TechnoClass::Fire, 0x6FE53A, calls
	// WeaponTypeClass 0x773070, which calls 0x48AB90).
	if (weapon->Bullet != NULL && weapon->Bullet->ROT == 0) {
		max_speed = Calculate_Projectile_Speed(Point2D(target_coord - fire_coord).Gamemd_Length(), weapon->Bullet->Pull());
	}
	bullet = Create_Bullet(weapon->Bullet, target, this, firepower, weapon->WarheadPtr, max_speed, weapon->IsBright);
	if (bullet == NULL) {
		return(NULL);
	}
	bullet->Weapon = weapon;
	bullet->Limbo();

	if (TClass->Interceptor.IsInterceptor && target->Fetch_RTTI() == RTTI_BULLET) {
		bullet->Start_Intercept(this, static_cast<BulletClass *>(target), weapon);
	}

	/*
	**	If this is firing from a moving platform, then the projectile is inaccurate. A jumpjet
	**	type is exempt (TechnoClass::Fire, 0x6FDD50, reads TechnoTypeClass::JumpJet at 0xD94).
	*/
	if (Is_Foot() && ((FootClass const *)this)->Locomotion->Is_Moving() && !TClass->IsJumpJet) {
		bullet->IsInaccurate = true;
	}

	// An accurate shot takes its estimated damage off its target's estimated health, at the target this object
	// has been ordered to attack (TechnoClass::Fire, 0x6FE5D4-0x6FE622).
	if (!bullet->IsInaccurate && !bullet->Class->IsInaccurate && TarCom != NULL && TarCom->Is_Techno()) {
		TechnoClass * estimate_target = (TechnoClass *)TarCom;
		estimate_target->EstimatedHealth -= Estimated_Damage(estimate_target, weapon);
	}

	Coord turret_coord = Turret_Coord(which);
	Coord displacement = Predict_Target_Coord() - turret_coord;

	if (bullet->Class->IsInaccurate && bullet->Class->IsArcing) {
		Apply_Ballistic_Scatter(bullet, displacement, turret_coord, which);
	}

	dir = Launch_Direction(bullet, weapon, displacement, fire_coord, max_speed);

	TVelocity3D<double> velocity;
	velocity.Set(0.0, 0.0, 0.0);
	velocity.Set_Yaw(dir);
	velocity.Set_Speed((double)max_speed);

	DirType pitch((DirType(DIR_E)-DirType(DIR_STEP_256)).As_Int());
	bool const valid_arc = Launch_Pitch(bullet, which, max_speed, displacement, turret_coord, pitch);
	velocity.Set_Pitch(pitch);
	Straighten_Arc(*bullet->Class, weapon->IsLobber, displacement, velocity);

	// Launch_Direction has moved fire_coord for a dropping projectile, which starts at the firer's center (TechnoClass::Fire, 0x6FF00C).
	if (!valid_arc || !bullet->Unlimbo(fire_coord, velocity)) {
		delete bullet;
		return(NULL);
	}

	if (bullet->Class->IsInvisible && object != NULL && object->IsOnBridge) {
		bullet->IsOnBridge = true;
	}

	if (AutoTest_Active() && AutoTest_Fire_Logging()) {
		TechnoClass const * aimed = target->As_TechnoClass();
		DebugString("AUTOTEST fire frame %d %s weapon %s burst %d from %d,%d,%d at %s\n", (int)Frame, TClass->Name(), weapon->Name(), BurstIndex,
			fire_coord.X, fire_coord.Y, fire_coord.Z, aimed != NULL ? aimed->TClass->Name() : "cell");
	}

	// gamemd starts the recoil of any object with a turret in TechnoClass::Fire (0x6FDD50), for units and buildings alike.
	if (Is_Turret_Equipped() && !weapon->Keys.IsRecoilSuppressed) {
		Start_Turret_Recoil();
	}

	// A new bullet takes no AI tick here (TechnoClass::Fire, 0x6FDD50). Its first tick is the logic pass, later in this frame.
	// The effects below start at fire_coord, which gamemd keeps in CStack_74 (TechnoClass::Fire, 0x6FDD50).
	if (AutoTest_Active() && weapon->WarheadPtr != NULL && weapon->WarheadPtr->IsAirstrike) {
		TPoint3D<int> const flh = Weapon_FLH(which);
		Coord const center = Center_Coord();
		DebugString("AUTOTEST designator fire %s %s which %d origin %d,%d,%d center %d,%d,%d flh %d,%d,%d\n", TClass->Name(), weapon->Name(), which, fire_coord.X, fire_coord.Y, fire_coord.Z, center.X, center.Y, center.Z, flh.X, flh.Y, flh.Z);
	}
	if (weapon->UseFireParticles && ParticleSystems[ATTACHED_PARTICLE_FIRE] == NULL) {
		Set_Ref(this, ParticleSystems[ATTACHED_PARTICLE_FIRE], new ParticleSystemClass(weapon->AttachedParticleSystem, fire_coord, target, this));
	}
	if (weapon->UseSparkParticles && ParticleSystems[ATTACHED_PARTICLE_SPARK] == NULL) {
		Set_Ref(this, ParticleSystems[ATTACHED_PARTICLE_SPARK], new ParticleSystemClass(weapon->AttachedParticleSystem, fire_coord, target, this));
	}
	if ((weapon->IsRailgun && ParticleSystems[ATTACHED_PARTICLE_RAILGUN] == NULL) || weapon->IsDetachedRailgun) {
		Coord start = fire_coord;
		Coord end = Railgun_Beam_Damage(start, target, (WeaponTypeClass *)weapon);
		ParticleSystemClass * beam = new ParticleSystemClass(weapon->AttachedParticleSystem, start, NULL, this, end);
		AUTOTEST_LOG("railgun %s fires %s at frame %d, detached %d\n", TClass->Name(), weapon->Name(), Frame, (int)weapon->IsDetachedRailgun);
		// A detached beam is not remembered, so it does not hold up the next shot.
		if (weapon->IsRailgun) {
			Set_Ref(this, ParticleSystems[ATTACHED_PARTICLE_RAILGUN], beam);
		}
	}

	// The occupants of a garrison take turns to fire. The turn passes on as the shot leaves, so the reload below is
	// worked out from the next occupant's weapon (TechnoClass::Fire, 0x6FDD50, moves the index before it calls GetROF).
	bool const garrison_fire = Is_Firing_Garrison();
	if (garrison_fire) {
		garrison->FiringOccupantIndex = (garrison->FiringOccupantIndex + 1) % garrison->Occupants.Count();
	}

	LastFireFrame = Frame;
	BurstIndex++;
	Arm = IsBerzerk ? (int)(Rearm_Delay(which) * ProductionRules::Type_Or_Rule(TClass->BerserkROFMultiplier, Rule->BerserkROFMultiplier)) : Rearm_Delay(which);
	ChargeTurretDelay = (int)Arm;
	FiringState.Start_Charge_Turret(*weapon, BurstIndex, ChargeTurretDelay);
	BurstIndex %= weapon->Burst;
	if (FiringState.IsRearmForced) {
		FiringState.IsRearmForced = false;
		BurstIndex = 0;
	}

	Play_Fire_Anim_And_Sound(weapon, which, fire_coord, garrison, garrison_fire);

	// A DistributedFire object moves on to another target after each shot, unless it was
	// ordered to attack this one (TechnoClass::Fire_At, 0x6FF87C).
	if (TClass->IsDistributedFire && (Get_Mission() != MISSION_ATTACK || RTTI == RTTI_BUILDING) && target->Is_Techno()) {
		TechnoClass * shot = (TechnoClass *)target;
		if (std::find(AttackedTargets.begin(), AttackedTargets.end(), shot) == AttackedTargets.end()) {
			AttackedTargets.push_back(shot);
			Referrer_Added(this, shot);
		}
		Assign_Target(NULL);
	}

	Start_Beam_Effects(target, weapon, which, fire_coord, target_coord);

	if (WeaponTypeClass * const feedback = weapon->Keys.FeedbackWeapon; feedback != NULL && (!IsInOpenToppedTransport || feedback->IsFireInTransport)) {
		Detonate_Weapon_On_Self(feedback, feedback->Attack);
	}

	/*
	**	Reduce ammunition for this object.
	*/
	Reduce_Ammunition(Rounds_Per_Shot(weapon));
	if (RTTI == RTTI_BUILDING && static_cast<BuildingClass const *>(this)->Class->Reloads_By_Timer() && !TClass->IsManualReload && Rounds_Per_Shot(weapon) != 0) {
		Start_Reloading();
	}

	/*
	**	Firing will in all likelihood, require the unit to be redrawn. Flag it to be
	**	redrawn here.
	*/
	Mark(MARK_CHANGE);

	/*
	**	If a projectile was fired from a unit that is hidden in the darkness,
	**	reveal that unit and a little area around it.
	**	Only reveal the unit if the target belongs to a human player.
	*/
	Reveal_Firer_On_Fire(this, target, weapon);

	// As TechnoClass::Fire (0x6FDD50): a LimboLaunch weapon takes its firer off the map to ride the shot.
	if (weapon->IsLimboLaunch && Is_Foot()) {
		// Only a leap at a soldier, which dies at the first bite, selects the firer again when it comes back (TechnoClass::Fire, 0x6FF751).
		if (ParasiteImUsing) {
			ParasiteImUsing->IsReselect = IsSelected && TClass->IsReselectIfLimboed && House->Is_Player_Control() && target != NULL && target->What_Am_I() == RTTI_INFANTRY;
		}

		// A shot that fails this test leaves OldTeam as it was (TechnoClass::Fire, 0x6FDD50).
		if (TClass->IsRejoinTeamIfLimboed && ((FootClass *)this)->Team != NULL && target != NULL && target->What_Am_I() == RTTI_INFANTRY) {
			OldTeam = ((FootClass *)this)->Team;
		}
		if (weapon->WarheadPtr != NULL && weapon->WarheadPtr->Shot.IsFirerLanded && !weapon->WarheadPtr->IsParasite) {
			SelectionAtShot = IsSelected && weapon->WarheadPtr->Shot.IsFirerSelectionKept ? SelectionClears : -1;
		}
		Limbo();

		// Leaving the map detached the shot from its firer; the firer still rides it.
		bullet->Set_Payback(this);

		// No other parasite leaps at the same target for 20 frames (TechnoClass::Fire, 0x6FF81F).
		FootClass * const leap_target = dynamic_cast<FootClass *>(target);
		if (weapon->WarheadPtr != NULL && weapon->WarheadPtr->IsParasite && leap_target != NULL) {
			leap_target->ParasiteLeapFrame = Frame + 20;
		}
	}

	// A FireOnce weapon's firer drops its target after the shot, and its team goes on to its next script line (TechnoClass::Fire, 0x6FDD50).
	if (weapon->IsFireOnce) {
		TeamClass * const team = Is_Foot() ? static_cast<FootClass *>(this)->Team : NULL;
		if (team != NULL) {
			team->Assign_Mission_Target(NULL);
			team->IsNextMission = true;
		}
		FiringState.IsSequenceKept = RTTI == RTTI_INFANTRY && !weapon->Keys.IsFireOnceResettingSequence;
		Assign_Target(NULL);
	}

	return(bullet);
}


/// <summary>
/// Fires at the target with one shot, or with the whole burst at once for a weapon with Burst.NoDelay (Phobos).
/// </summary>
void TechnoClass::Fire_Shots_At(AbstractClass * target, int which)
{
	WeaponTypeClass const * const weapon = Get_Class_Weapon_Data(which)->Weapon;
	bool const at_once = weapon != NULL && weapon->Keys.Is_Burst_At_Once(weapon->Burst);
	if (Fire_At(target, which) == NULL || !at_once || BurstIndex == 0) {
		return;
	}
	int rearm = Arm;
	Arm = 0;
	for (int shot = BurstIndex; shot < weapon->Burst && Can_Fire(target, which) == FIRE_OK && Fire_At(target, which) != NULL; shot++) {
		rearm = Arm;
		Arm = 0;
	}
	Arm = rearm;
}


/// <summary>
/// Draws the targeting laser line from this object's firing coordinate to its current
/// target, styled by UI.INI.
/// </summary>
void TechnoClass::Draw_Target_Laser(void) const
{
	if (TarCom != NULL) {
		Draw_Action_Line_Segment(*LogicalSurface, Turret_Coord(0), Predict_Target_Coord(), UIControls.Target_Laser_Style(), 2, 1, 0);
	}
}


// Plays a unit's voice line. The name is logged as the line is given, so a muted run shows it too.
static AudioHandle Play_Unit_Voice(VocType voc)
{
	if (voc != VOC_NONE) {
		DebugString("Voice: %s\n", Voc_Name(voc));
	}
	return(Unit_Voice_Effect(voc));
}


bool AttackMoveArmed = false;
bool AttackMoveOrdering = false;


/// <summary>
/// Returns whether Ctrl and Shift are both held, gamemd's key chord for an attack-move.
/// </summary>
static bool Force_Attack_Keys_Held(void)
{
	return((Keyboard->Down(Options.KeyForceAttack1) || Keyboard->Down(Options.KeyForceAttack2)) && (Keyboard->Down(Options.KeySelect1) || Keyboard->Down(Options.KeySelect2)));
}


/// <summary>
/// Whether this object can take an attack-move order (TechnoClass::CanAttackOnTheMove, 0x70F090): a soldier or a vehicle
/// whose type allows it (TechnoTypeClass::Can_Attack_Move), or an aircraft with ExtendedAircraftMissions. A structure cannot.
/// </summary>
bool TechnoClass::Can_Attack_Move(void) const
{
	return(Is_Foot() && TClass->Can_Attack_Move());
}


/// <summary>
/// The mission a player's order becomes. A move or an attack order becomes an attack-move while the attack-move mode is in
/// use, or while Ctrl and Shift are held and every selected object can attack-move, and only for an object that can
/// (TechnoClass::ClickedMission, 0x6FFBE0, with 0x731BF0). Whatever the order names stays as it is: a move keeps its
/// destination, a cell or an object, and an attack keeps its target, a cell, an enemy or any other object.
/// </summary>
MissionType TechnoClass::Attack_Move_Order(MissionType mission, AbstractClass const * target, AbstractClass const * destination) const
{
	bool const move_order = (mission == MISSION_MOVE && target == NULL && destination != NULL);
	bool const attack_order = (mission == MISSION_ATTACK && target != NULL);
	if ((move_order || attack_order) && Can_Attack_Move() && (AttackMoveOrdering || (Force_Attack_Keys_Held() && All_Selected_Can_Attack_Move()))) {
		return(MISSION_ATTACK_MOVE);
	}
	return(mission);
}


/// <summary>
/// Whether every selected object can attack-move. Ctrl with Shift gives an attack-move only then
/// (AllSelectedCanAttackForced, 0x731BF0), and the AttackMove command arms only then (0x731AF0).
/// </summary>
bool All_Selected_Can_Attack_Move(void)
{
	for (int index = 0; index < CurrentObject.Count(); index++) {
		ObjectClass const * object = CurrentObject[index];
		if (object != NULL && (!object->Is_Techno() || !static_cast<TechnoClass const *>(object)->Can_Attack_Move())) {
			return(false);
		}
	}
	return(true);
}


/// <summary>
/// Returns whether the attack-move key is held down. Clicks made while it is held are attack-moves, as the armed click is.
/// </summary>
bool Attack_Move_Key_Held(void)
{
	return((Options.KeyAttackMove1 != KN_NONE && Keyboard->Down(Options.KeyAttackMove1)) || (Options.KeyAttackMove2 != KN_NONE && Keyboard->Down(Options.KeyAttackMove2)));
}


/// <summary>
/// Returns whether a move or an attack under the mouse is an attack-move now: the AttackMove command is armed, the attack-move
/// key is held, or Ctrl and Shift are held over selected objects that can all attack-move (AllSelectedCanAttackForced, 0x731BF0).
/// </summary>
bool Attack_Move_Pending(void)
{
	return(AttackMoveArmed || Attack_Move_Key_Held() || (Force_Attack_Keys_Held() && All_Selected_Can_Attack_Move()));
}


/***********************************************************************************************
 * TechnoClass::Player_Assign_Mission -- Assigns a mission as result of player input.          *
 *                                                                                             *
 *    This routine is called when the mission for an object needs to change as a result of     *
 *    player input. The basic operation would be to queue the event and let the action         *
 *    occur at the frame dictated by the queuing system. However, if a voice response is       *
 *    indicated, then perform it at this time. This will give a greater illusion of            *
 *    immediate response.                                                                      *
 *                                                                                             *
 * INPUT:   mission     -- The mission order to assign to this object.                         *
 *                                                                                             *
 *          target      -- The target of this object. This will be used for combat and attack. *
 *                                                                                             *
 *          destination -- The movement destination for this object.                           *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/22/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
void TechnoClass::Player_Assign_Mission(MissionType mission, AbstractClass * target, AbstractClass * destination)
{
	// A replay runs the orders it recorded, so the player's order gets no answer and no event.
	if (Replay_Is_Playing()) {
		return;
	}

	// A paralyzed foot, such as a giant squid's victim, takes no move order: no voice, no mission (FootClass::CellClickedAction, 0x4D7D50, via TechnoClass::IsControllable, 0x700C40). Attacks still go through.
	if ((mission == MISSION_MOVE || mission == MISSION_ATTACK_MOVE) && Is_Foot() && ((FootClass *)this)->ParalysisTimer != 0) {
		return;
	}

	mission = Attack_Move_Order(mission, target, destination);

	// A fully deployed simple deployer takes no plain move order until it packs up: gamemd's UnitClass::MouseOverCell (0x7404B0) gives a move over a deployed unit no action, so no order is issued. An attack-move passes.
	if (mission == MISSION_MOVE && RTTI == RTTI_UNIT && ((UnitClass const *)this)->IsSimpleDeployed) {
		return;
	}

	Order_Voice(mission, target, destination);

	/*
	**	Cooerce the movement mission into a queued movement mission if the ALT key was
	**	held down.
	*/
	if (mission == MISSION_MOVE && (Keyboard->Down(Options.KeyQueueMove1) || Keyboard->Down(Options.KeyQueueMove2))) {
		mission = MISSION_QMOVE;
	}

	TargetClass dest(destination);
	TargetClass targ(target);
	Queue_Mission(TargetClass(this), mission, targ, dest);
}


/***********************************************************************************************
 * TechnoClass::What_Action -- Determines what action to perform if object is selected.        *
 *                                                                                             *
 *    This routine will examine the object specified and return with the action that will      *
 *    be performed if the mouse button were clicked over the object.                           *
 *                                                                                             *
 * INPUT:   object   -- The object that the mouse button might be clicked on.                  *
 *                                                                                             *
 * OUTPUT:  Returns with the action that will be performed if the object was clicked on.       *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   01/19/1995 JLB : Created.                                                                 *
 *   03/21/1995 JLB : Special target control for trees.                                        *
 *=============================================================================================*/
ActionType TechnoClass::What_Action(ObjectClass const * object, bool disallow_force) const
{
	if (IsBerzerk) {
		return(ACTION_NONE);
	}

	// A DirectRocker-linked unit that is not Pushy gets no action from a mouse over (TechnoClass::MouseOverObject, 0x6FFEC0).
	if (DirectRockerLinkedUnit != NULL && !TClass->IsPushy) {
		return(ACTION_NONE);
	}

	if (object != NULL) {

		/*
		**	Return the ACTION_SELF flag if clicking on itself. However, if this
		**	object cannot do anything special with itself, then just return with
		**	the no action flag.
		*/
		// The player sets off their own bomb by clicking the vehicle or soldier carrying it (TechnoClass::MouseOverObject, 0x6FFEC0).
		if (object == this && CurrentObject.Count() == 1 && Is_Foot() && BombDetonateFrame != -1 && BombHouse != NULL && BombHouse->Is_Player_Control() && Can_Detonate_Bomb()) {
			return(ACTION_DETONATE);
		}

		if (object == this && CurrentObject.Count() == 1 && House->Is_Player_Control()) {
			return(ACTION_SELF);
		}

		if (object == this && CurrentObject.Count() == 1 && House->Is_Ally(PlayerPtr) && Session.Type == GAME_NORMAL) {
			UnitClass const * unit = As_UnitClass();
			if (unit != NULL && unit->Class->Max_Passengers() > 0 && unit->Cargo.How_Many() > 0) {
				return(ACTION_SELF);
			}
			AircraftClass const * airc = As_AircraftClass();
			if (airc != NULL && airc->Passenger) {
				return(ACTION_SELF);
			}
		}

		bool altdown = !disallow_force && (Keyboard->Down(Options.KeyForceMove1) || Keyboard->Down(Options.KeyForceMove2));
		bool ctrldown = !disallow_force && (Keyboard->Down(Options.KeyForceAttack1) || Keyboard->Down(Options.KeyForceAttack2));
		bool shiftdown = !disallow_force && (Keyboard->Down(Options.KeySelect1) || Keyboard->Down(Options.KeySelect2));

		// Ctrl with Shift is the attack-move chord, and counts as neither key here: no force fire and no toggled selection (TechnoClass::MouseOverObject, 0x6FFEC0).
		if (ctrldown && shiftdown) {
			ctrldown = false;
			shiftdown = false;
		}

		/*
		**	Special guard area mission is possible if both the control and the
		**	alt keys are held down.
		*/
		// Only an allied object can be guarded; otherwise, and for an aircraft without ExtendedAircraftMissions, the move order follows (TechnoClass::MouseOverObject, 0x7001A7; Phobos).
		AircraftClass const * aircraft = As_AircraftClass();
		bool const can_guard_object = House->Is_Ally(object) && (aircraft == NULL || aircraft->Class->Extended_Missions());
		if (House->Is_Player_Control() && ctrldown && altdown && can_guard_object && Can_Player_Move()) {
			return(ACTION_GUARD_AREA);
		}

		/*
		**	Special override to force a move regardless of what is occupying the location.
		*/
		if (altdown) {
			if (House->Is_Player_Control() && Can_Player_Move()) {
				return(ACTION_MOVE);
			}
		}

		/*
		**	Override so that toggled select state can be performed while the <SHIFT> key
		**	is held down.
		*/
		if (shiftdown) {
			if (House->Is_Player_Control() && !IsALoaner) {
				return(ACTION_TOGGLE_SELECT);
			}
		}

		/*
		**	If firing is possible and legal, then return this action potential.
		*/
		TechnoTypeClass const * ttype = TClass;

		// The weapon selection against object is made at most once for the checks below.
		bool object_index_known = false;
		int object_index = 0;
		auto weapon_index_for_object = [&]() {
			if (!object_index_known) {
				object_index = What_Weapon_Should_I_Use((ObjectClass *)object);
				object_index_known = true;
			}
			return(object_index);
		};

		// A terrain object takes the attack cursor under TreeTargeting, or when the weapon that would fire at it has TerrainFire=yes (the terrain branch of gamemd's test, 0x70EF00).
		bool terrain_target = false;
		if (!ctrldown && Terrain_Is_Passable(object) && House->Is_Player_Control() && Can_Player_Move()) {
			return(ACTION_MOVE);
		}
		if (object->RTTI == RTTI_TERRAIN) {
			WeaponTypeClass const * terrain_weapon = Get_Class_Weapon_Data(weapon_index_for_object())->Weapon;
			terrain_target = Rule->IsTreeTarget || (terrain_weapon != NULL && terrain_weapon->IsTerrainFire);
		}

		// A weapon with a sonic warhead takes the attack cursor over a foot that has a parasite inside, even an allied one (TechnoClass::MouseOverObject, 0x6FFEC0).
		bool sonic_parasite = false;
		if (object->Is_Foot() && ((FootClass const *)object)->ParasiteEatingMe != NULL) {
			WeaponTypeClass const * sonic_weapon = Get_Class_Weapon_Data(weapon_index_for_object())->Weapon;
			sonic_parasite = sonic_weapon != NULL && sonic_weapon->WarheadPtr != NULL && sonic_weapon->WarheadPtr->IsSonic;
		}

		// With AttackCursorOnDisguise=no, an enemy whose disguise fools the player is treated as a friend, unless it is
		// PermaDisguise or a Mirage blinking after a shot. A Mirage passing for a tree can still be attacked by a
		// TerrainFire weapon, as a tree could (TechnoClass::MouseOverObject, 0x700180; 0x70EF00).
		bool fooled = false;
		if (!Rule->IsAttackCursorOnDisguise && object->Is_Techno() && !((TechnoClass const *)object)->TClass->IsPermaDisguise) {
			if (object->RTTI == RTTI_INFANTRY) {
				fooled = ((InfantryClass const *)object)->Is_Disguised_As(House);
			} else if (object->RTTI == RTTI_UNIT) {
				UnitClass const * unit = (UnitClass const *)object;
				fooled = !unit->Is_Blinking_Disguise() && unit->Is_Disguised_As(House);
				if (fooled) {
					WeaponTypeClass const * weapon = Get_Class_Weapon_Data(weapon_index_for_object())->Weapon;
					fooled = weapon == NULL || !weapon->IsTerrainFire;
				}
			}
		}
		// An Ivan bomb weapon over a transport is a boarding order, so AttackCursorOnFriendlies does not make the transport a target (TechnoClass::MouseOverObject, 0x6FFEC0).
		bool ivan_transport = false;
		if (object->Is_Techno() && ((TechnoClass const *)object)->TClass->Max_Passengers() > 0) {
			WeaponTypeClass const * ivan_weapon = Get_Class_Weapon_Data(weapon_index_for_object())->Weapon;
			ivan_transport = ivan_weapon != NULL && ivan_weapon->WarheadPtr != NULL && ivan_weapon->WarheadPtr->IsIvanBomb;
		}
		WeaponTypeClass const * const cursor_weapon = Get_Class_Weapon_Data(weapon_index_for_object())->Weapon;
		static WeaponKeys const no_keys;
		WeaponKeys const & cursor_keys = cursor_weapon != NULL ? cursor_weapon->Keys : no_keys;
		bool const friendly_fire = cursor_keys.IsAttackingFriends.value_or(TClass->IsAttackFriendlies)
			|| (cursor_keys.IsAttackCursorOnFriends.value_or(TClass->IsAttackCursorOnFriendlies) && !ivan_transport) || sonic_parasite;

		bool const is_reachable = object->Not_Underground() || (cursor_weapon != NULL && cursor_weapon->Bullet != NULL && cursor_weapon->Bullet->Keys.IsAntiUnderground);
		if (is_reachable && House->Is_Player_Control() && (ctrldown || ((!House->Is_Ally(object) || friendly_fire) && (!fooled || friendly_fire))) && (ctrldown || object->Class_Of()->IsLegalTarget || terrain_target)) {

			if ((Is_Weapon_Equipped() && !TClass->IsNoManualFire) ||
					(RTTI == RTTI_INFANTRY &&
					(/// ((InfantryTypeClass const *)ttype)->IsBomber ||
					((InfantryTypeClass const *)ttype)->IsCapture)
					)) {

				// The attack cursor needs a weapon that can fire at the object, range aside, unless the force-fire key is held (TechnoClass::MouseOverObject, 0x700542).
				// A spy's click on a structure it can infiltrate is an attack order whatever its weapon can fire at (TechnoClass::MouseOverObject, 0x6FFEC0).
				int primary = weapon_index_for_object();
				bool const infiltrates = RTTI == RTTI_INFANTRY && ((InfantryClass *)this)->Class->IsCapture && object->RTTI == RTTI_BUILDING
					&& ((InfantryClass *)this)->Can_Infiltrate((BuildingClass const *)object);
				bool const can_fire = ctrldown || infiltrates || Can_Fire((ObjectClass *)object, primary) != FIRE_ILLEGAL;
				if (can_fire && (Can_Player_Move() || In_Range((ObjectClass *)object, primary))) {
					if (In_Range((ObjectClass *)object, primary) || infiltrates) {
						return(ACTION_ATTACK);
					} else {
						if (!Can_Player_Move()) {
							return(ACTION_NONE);
						} else {
							return(ACTION_ATTACK);
						}
					}
				}
			}
		}

		/*
		**	Possibly try to select the specified object, if that is warranted.
		*/
		if (!Is_Weapon_Equipped() || !House->Is_Player_Control() || object->Owner() == Owner()) {
			if ((!IsALoaner || !IsOwnedByPlayer) && object->Class_Of()->IsSelectable && !object->IsSelected) {
				return(ACTION_SELECT);
			}
			return(ACTION_NONE);
		}
	}
	return(ACTION_NONE);
}


/// <summary>
/// The last step of the action over an object: an attack on an Immune=yes object becomes the no-move action, and the
/// no-move action over a vehicle disguised as a tree becomes a move, so the cursor does not give the vehicle away
/// (the ends of 0x51E3B0, 0x73FD50 and 0x417CC0).
/// </summary>
/// <param name="object">The object under the cursor.</param>
/// <param name="action">The action decided so far.</param>
ActionType TechnoClass::Refuse_Immune_Target(ObjectClass const & object, ActionType action) const
{
	if (action == ACTION_ATTACK && object.Class_Of() != NULL && object.Class_Of()->IsImmune) {
		return(ACTION_NOMOVE);
	}
	if (action == ACTION_NOMOVE && Is_Foot() && object.RTTI == RTTI_UNIT && static_cast<UnitClass const &>(object).Is_Disguised_As(House)) {
		return(ACTION_MOVE);
	}
	return(action);
}


/***********************************************************************************************
 * TechnoClass::What_Action -- Determines action to perform if cell is clicked on.             *
 *                                                                                             *
 *    Use this routine to determine what action will be performed if the specified cell        *
 *    is clicked on. Usually this action is either a ACTION_MOVE or ACTION_NOMOVE. The action  *
 *    nomove is used to perform special case checking for nearby cells if in fact the mouse    *
 *    is clicked over the cell.                                                                *
 *                                                                                             *
 * INPUT:   cell  -- The cell to check for being clicked over.                                 *
 *                                                                                             *
 * OUTPUT:  Returns with the action that will occur if the cell is clicked on.                 *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   01/19/1995 JLB : Created.                                                                 *
 *   07/10/1995 JLB : Force fire for buildings is explicitly disabled.                         *
 *=============================================================================================*/
ActionType TechnoClass::What_Action(Cell const & cell, bool check_fog, bool disallow_force) const
{
	if (IsBerzerk) {
		return(ACTION_NONE);
	}

	// A DirectRocker-linked unit that is not Pushy gets no action from a mouse over (TechnoClass::MouseOverCell, 0x700600).
	if (DirectRockerLinkedUnit != NULL && !TClass->IsPushy) {
		return(ACTION_NONE);
	}

	CellClass const * cellptr = &Map[cell];
	OverlayTypeClass const * optr = NULL;

	bool ctrldown = !disallow_force && (Keyboard->Down(Options.KeyForceAttack1) || Keyboard->Down(Options.KeyForceAttack2));
	bool shiftdown = !disallow_force && (Keyboard->Down(Options.KeySelect1) || Keyboard->Down(Options.KeySelect2));
	bool altdown = !disallow_force && (Keyboard->Down(Options.KeyForceMove1) || Keyboard->Down(Options.KeyForceMove2));

	// Ctrl with Shift is the attack-move chord, and counts as neither key here (TechnoClass::MouseOverCell, 0x700600).
	if (ctrldown && shiftdown) {
		ctrldown = false;
		shiftdown = false;
	}

	/*
	 * When fog of war is enabled and the fogged imagery is being examined, then
	 * scan the cell's list of fogged objects for an overlay or a targetable
	 * enemy building. This lets the player target what they can still see under
	 * the fog rather than what is actually present.
	 */
	OverlayType overlay = OVERLAY_NONE;
	bool legal = false;
	if (Scen->Special.IsFogOfWar && check_fog) {
		if (cellptr->FoggedObjects != NULL) {
			for (int index = 0; index < cellptr->FoggedObjects->Count(); index++) {
				FoggedObjectClass * fogged = (*cellptr->FoggedObjects)[index];
				if (fogged->CanDraw) {
					if (fogged->RTTI == RTTI_OVERLAY) {
						overlay = fogged->Overlay;
					} else if (fogged->RTTI == RTTI_BUILDING && (fogged->House == NULL || !PlayerPtr->Is_Ally(fogged->House)) && (fogged->Get_Head_Record_Object_Type() == NULL || fogged->Get_Head_Record_Object_Type()->IsLegalTarget)) {
						legal = true;
					}
				}
			}

			if (overlay != OVERLAY_NONE) {
				optr = OverlayTypes[overlay];
			}
		}
	}

	if (optr == NULL && cellptr->Overlay != OVERLAY_NONE) {
		optr = OverlayTypes[cellptr->Overlay];
	}

	/*
	 * Special guard area or waypoint patrol mission is possible if both the
	 * control and the alt keys are held down, or if this object is already on a
	 * waypoint patrol.
	 */
	bool renovator = Is_Renovator();
	if (House->Is_Player_Control() && ((ctrldown && altdown) || IsOnWaypointPatrol) && Can_Player_Move() && (Can_Player_Fire() || renovator)) {
		if (PlayerPtr->Waypoint_At(cell) != NULL || IsOnWaypointPatrol) {
			return(ACTION_PATROL_WAYPOINT);
		}
		return(ACTION_GUARD_AREA);
	}

	/*
	**	If firing is possible and legal, then return this action potential.
	*/
	if (House->Is_Player_Control() && Get_Class_Weapon_Data(0)->Weapon != NULL && !TClass->IsNoManualFire) {

		bool destroyable = Map[cell].Is_Tile_Destroyable_Cliff();
		if (destroyable) {
			if (Get_Class_Weapon_Data(0)->Weapon->WarheadPtr->IsFire) {
				destroyable = false;
			}
		}

		// An IsARock overlay takes the attack cursor for a TerrainFire weapon (the cell branch of gamemd's test, 0x70EF00, reads the IsARock flag at +0x2B5).
		bool rock_target = false;
		if (optr != NULL && optr->IsARock) {
			WeaponTypeClass const * cell_weapon = Weapon_Against(&Map[cell]);
			rock_target = cell_weapon != NULL && cell_weapon->IsTerrainFire;
		}

		if (ctrldown || (optr != NULL && optr->IsLegalTarget) || destroyable || legal || rock_target) {
			WeaponTypeClass const * const wall_weapon = Get_Class_Weapon_Data(0)->Weapon;
			WarheadTypeClass const * warhead = (optr != NULL && optr->IsWall ? Weapon_For_Wall(*this, *optr, wall_weapon) : wall_weapon)->WarheadPtr;
			bool isally = (cellptr->Owner != HOUSE_NONE) && !Houses[cellptr->Owner]->Is_Ally(House);

			VeinholeMonsterClass * monster = VeinholeMonsterClass::Get_Monster_At(cell);
			bool isvein = (monster != NULL && !monster->IsDead && monster->Strength > 0);

			if (ctrldown || optr == NULL || isvein || rock_target || (isally && optr->IsWall && (warhead->IsWallDestroyer || (warhead->IsWoodDestroyer && optr->Armor == ARMOR_WOOD)))) {
				int primary = What_Weapon_Should_I_Use(&Map[cell]);
				if (Can_Player_Move()) {
					return(ACTION_ATTACK);
				}
				if (In_Range(Coord(cell, 0), primary)) {
					return(ACTION_ATTACK);
				}
			}
		}
	}

	/*
	**	If the object can enter the cell specified, then allow
	**	movement to it.
	*/
	if (House->Is_Player_Control() && (Can_Player_Move() || Is_Move_Override())) {

		if (!Map.In_Local_Radar(cell, true)) {
			return(ACTION_NOMOVE);
		}

		// A click sets the rally point whether or not the select or force-move key is held (BuildingClass::MouseOverCell, 0x447540).
		// The force-move key packs up a factory that can move.
		if (Is_Move_Override() && !disallow_force && !(altdown && Can_Player_Move())) {
			return(ACTION_RALLY_TO_POINT);
		}

		if (shiftdown) {
			return(ACTION_MOVE);
		}

		if (Is_Move_Override() && !Can_Player_Move()) {
			return(ACTION_NONE);
		}

		if (Can_Player_Move()) {
			if (Can_Enter_Cell(&Map[cell], FACING_NONE, -1, 0, true) <= MOVE_CLOAK) {
				return(ACTION_MOVE);
			}
			if (check_fog) {
				return(ACTION_MOVE);
			}
			if (Techno_Type_Class()->IsSubterranean) {
				if (Can_Enter_Cell(&Map[cell], FACING_NONE, -1, 0, false) <= MOVE_CLOAK) {
					return(ACTION_MOVE);
				}
			}
		}
		return(ACTION_NOMOVE);
	}

	return(ACTION_NONE);
}


/***********************************************************************************************
 * TechnoClass::Can_Player_Move -- Determines if the object can move be moved by player.       *
 *                                                                                             *
 *    Use this routine to determine whether a movement order can be given to this object.      *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  bool; Can this object be given a movement order by the player?                     *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   01/19/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
bool TechnoClass::Can_Player_Move(void) const
{
	if (TClass->IsNoManualMove) {
		return(false);
	}
	// A deployed simple deployer must pack up before it can move.
	if (RTTI == RTTI_UNIT && ((UnitClass const *)this)->IsSimpleDeployed) {
		return(false);
	}
	// A Slaved infantryman takes orders only from the miner it works for.
	if (SlaveOwner != NULL && RTTI == RTTI_INFANTRY && ((InfantryClass const *)this)->Class->IsSlaved) {
		return(false);
	}
	// A vehicle in a tank bunker leaves by a deploy order alone (TechnoClass::IsControllable, 0x700C40).
	if (BunkerLinkedItem != NULL) {
		return(false);
	}
	if (House->Is_Player_Control() && !Is_Immobilized()) {
		return(true);
	}
	return(false);
}


/// <summary>
/// Whether a selection box and the next and previous object keys take this object (TechnoClass::CanBeSelectedNow,
/// 0x6FC030): not a slave of a Slave Miner, a shut-down object, a vehicle in a tank bunker or one still being let out
/// of a structure.
/// </summary>
bool TechnoClass::Can_Be_Selected_Now(void) const
{
	if (SlaveOwner != NULL || IsDeactivated || BunkerLinkedItem != NULL) {
		return(false);
	}
	return(!IsTethered || Get_Cell_Ptr()->Cell_Building() == NULL);
}


/// <summary>
/// Determines whether this object is currently able to attack.
/// For units, returns false if it must deploy to fire while in a tube, or if it is immobilized.
/// </summary>
/// <returns>bool; can the object attack right now?</returns>
bool TechnoClass::Can_Attack_Now(void) const
{
	UnitClass const * unit = As_UnitClass();
	if (unit != NULL) {
		if ((unit->CurrentTube >= TUBE_FIRST && unit->Deploy_To_Fire()) || unit->Is_Immobilized()) {
			return(false);
		}
	}
	return(true);
}


/// <summary>
/// Can this object deploy where it stands?
/// This routine is consulted before a deploy or undeploy order is accepted. A vehicle that
/// cannot move, that has nothing to deploy into, or that is riding a tunnel is refused, as
/// is a transport standing under a bridge. A building that is allowed to undeploy anywhere
/// overrides all of that, but nothing at all may deploy against a tunnel mouth.
/// </summary>
/// <returns>bool; Can the object deploy now?</returns>
bool TechnoClass::Can_Deploy_Now(void) const
{
	UnitClass const * unit = As_UnitClass();
	bool blocked = false;

	if (unit != NULL) {
		blocked = unit->Is_Immobilized() || unit->CurrentTube >= TUBE_FIRST;
		// A DeployFire=yes vehicle fires where it stands, so a vehicle with no seats is not blocked for it.
		if (unit->Class->DeploysInto == NULL && unit->Class->Max_Passengers() == 0 && !unit->Class->IsMobileEMP && !unit->Class->IsSimpleDeployer && !unit->Class->IsDeployFire && !Is_Bunkered()) {
			blocked = true;
		}
		// Phobos: the vehicle needs the ammunition of Ammo.DeployUnlock*, and a simple deployer a cell it may deploy on.
		if (!Is_Bunkered() && (!unit->Has_Ammo_To_Deploy() || !unit->May_Simple_Deploy(Map[PositionCell], true, false))) {
			blocked = true;
		}
		// A vehicle that deploys into a structure cannot deploy while a parasite is inside it (TechnoClass::CanDeploySlashUnload, 0x700EB4).
		if (unit->Class->DeploysInto != NULL && ParasiteEatingMe != NULL) {
			blocked = true;
		}
		// Nor does one under mind control deploy into a construction yard (0x700ED0), unless AllowDeployControlledMCV of Phobos says so.
		if (unit->Class->DeploysInto != NULL && unit->Class->DeploysInto->IsConstructionYard && MindControlledBy != NULL
			&& !Rule->PhobosGeneral.IsControlledMCVDeployAllowed) {
			blocked = true;
		}
		if (unit->Class->Max_Passengers() > 0) {
			if (unit->IsOnBridge) {
				blocked = true;
			}
		}
		if (unit->Class->Max_Passengers() > 0) {
			Cell cell = PositionCell;
			CellClass * cellptr = &Map[cell];
			if (cellptr != NULL) {
				CellClass * cellptr_s = &Map[Adjacent_Cell(cell, FACING_S)];
				CellClass * cellptr_n = &Map[Adjacent_Cell(cell, FACING_N)];
				CellClass * cellptr_e = &Map[Adjacent_Cell(cell, FACING_E)];
				CellClass * cellptr_w = &Map[Adjacent_Cell(cell, FACING_W)];

				if (cellptr->IsUnderBridge ||
					cellptr_s != NULL && cellptr_s->IsUnderBridge ||
					cellptr_w != NULL && cellptr_w->IsUnderBridge ||
					cellptr_e != NULL && cellptr_e->IsUnderBridge ||
					cellptr_n != NULL && cellptr_n->IsUnderBridge) {

					blocked = true;
				}
			}
		}
	} else {
		blocked = Is_Immobilized();
		InfantryClass const * soldier = As_InfantryClass();
		bool deployer = soldier != NULL && soldier->Class->IsDeployer;
		// A soldier that packs up by its own timer, such as Yuri, deploys only while it stands and its weapon is ready
		// (TechnoClass::CanDeploySlashUnload, 0x700D50).
		if (deployer && soldier->Class->UndeployDelay >= 0 && (soldier->Is_Deployed() || soldier->Doing == DO_UNDEPLOY || Arm != 0)) {
			blocked = true;
		}
		if (TClass->Max_Passengers() == 0 && !deployer) {
			blocked = true;
		}
	}

	BuildingClass const * building = As_BuildingClass();
	if (building != NULL && !Is_Immobilized() && (building->Occupants.Count() > 0
		|| building->Holds_Absorbed())) {
		blocked = false;
	}
	if (building != NULL && building->Class->Can_Always_Undeploy()) {
		blocked = false;
	}

	Cell cell = PositionCell;
	CellClass * cellptr = &Map[cell];
	if ((cellptr != NULL && cellptr->Is_Near_Tunnel_NW()) || blocked) {
		return(false);
	}
	return(true);
}


/***********************************************************************************************
 * TechnoClass::Can_Player_Fire -- Determines if the player can give this object a fire order. *
 *                                                                                             *
 *    Call this routine to determine if this object can be given a fire order by the player.   *
 *    Such objects will affect the mouse cursor accordingly -- usually causes the targeting    *
 *    cursor to appear.                                                                        *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  bool; Can this object be given firing orders by the player?                        *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   01/23/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
bool TechnoClass::Can_Player_Fire(void) const
{
	if (House->Is_Player_Control() && PrimaryWeapon != NULL && !Is_Immobilized()) {
		return(true);
	}
	return(false);
}


/// <summary>
/// Determines whether this object is immobilized.
/// Returns true while the stun duration is greater than zero.
/// </summary>
/// <returns>bool; is the object currently immobilized?</returns>
bool TechnoClass::Is_Immobilized(void) const
{
	return(StunDuration > 0 || IsDeactivated || IsAttackedByLocomotor);
}


/***********************************************************************************************
 * TechnoClass::Is_Weapon_Equipped -- Determines if this object has a combat weapon.           *
 *                                                                                             *
 *    Use this routine to determine if this object is equipped with a combat weapon. Such      *
 *    determination is used by the AI system to gauge the threat potential of the object.      *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  bool; Is this object equipped with a combat weapon?                                *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   01/23/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
bool TechnoClass::Is_Weapon_Equipped(void) const
{
	return(PrimaryWeapon != NULL);
}


/// <summary>
/// Reports whether a selection box should treat this object as a fighter.
/// An object is one when it has a weapon and is not an ore or vein harvester or an engineer; a
/// harvester that carries a gun is still a miner to the player. A vehicle whose weapon comes with
/// the structure it deploys into is a fighter too. Gamemd has no such test: this is
/// OpenYR's own rule for the CombatSelectionFirst option.
/// </summary>
bool TechnoClass::Is_Combat_Unit(void) const
{
	BuildingTypeClass const * const deployed = Is_Foot() ? TClass->DeploysInto : NULL;
	bool const is_armed_deployed = deployed != NULL && !deployed->IsConstructionYard && deployed->Get_Weapon(0)->Weapon != NULL;
	if (!Is_Weapon_Equipped() && !is_armed_deployed) {
		return(false);
	}
	if (RTTI == RTTI_UNIT) {
		UnitTypeClass const * type = static_cast<UnitClass const *>(this)->Class;
		return(!type->IsToHarvest && !type->IsToVeinHarvest);
	}
	if (RTTI == RTTI_INFANTRY) {
		return(!static_cast<InfantryClass const *>(this)->Class->IsEngineer);
	}
	return(true);
}


/***********************************************************************************************
 * TechnoClass::Can_Repair -- Determines if the object can and should be repaired.             *
 *                                                                                             *
 *    Use this routine to determine if the specified object is a candidate for repair. In      *
 *    order to qualify, the object must be allowed to be repaired (in theory) and it must      *
 *    be below full strength. If these conditions are met, then it can be repaired.            *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  bool; May this unit be repaired? A return value of false may mean that the object  *
 *                is not allowed to be repaired, or it might be full strength already.         *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   01/23/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
bool TechnoClass::Can_Repair(void) const
{
	/*
	**	Temporary hack to disable repair cursor over non-buildings.
	*/
	if (RTTI != RTTI_BUILDING) {
		return(false);
	}
	return(TClass->IsRepairable && Strength != Class_Of()->MaxStrength || LimpetType.Any());
}


/***********************************************************************************************
 * TechnoClass::Weapon_Range -- Determines the maximum range for the weapon.                   *
 *                                                                                             *
 *    Use this routine to determine the maximum range for the weapon indicated.                *
 *                                                                                             *
 * INPUT:   which -- Which weapon to use when determining the range. 0=primary, 1=secondary.   *
 *                                                                                             *
 * OUTPUT:  Returns with the range of the weapon (in leptons).                                 *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   03/19/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
int TechnoClass::Weapon_Range(int which) const
{
	assert((unsigned)which < TechnoTypeClass::WEAPON_SLOT_COUNT);

	WeaponTypeClass * weapon = Get_Class_Weapon_Data(which)->Weapon;

	if (weapon == NULL) {
		return(0);
	}

	if (IsInOpenToppedTransport) {
		return(Modified_Weapon_Range(weapon));
	}

	// As TechnoClass::GetWeaponRange (0x7012C0): an open-topped transport reaches no farther than its passengers' primary
	// weapons, unless OpenTopped.IgnoreRangefinding is set (Phobos).
	if (TClass->IsOpenTopped && !PhobosRules::Set_Or(TClass->OpenToppedIgnoreRangefinding, Rule->IsOpenToppedIgnoreRangefinding)) {
		int range = weapon->Range;
		Cargo.For_Each_Attached([&range](FootClass * passenger) {
			WeaponTypeClass const * primary = passenger->Get_Class_Weapon_Data(0)->Weapon;
			if (primary != NULL) {
				range = std::min(range, primary->Range);
			}
		});
		return(AttachedEffects.Phobos.Weapon_Range(Veteran_Weapon_Range(*this, range), weapon));
	}
	return(Modified_Weapon_Range(weapon));
}


/// <summary>
/// The Range of a weapon with what attached effects do to it. A passenger firing out of a transport with
/// OpenTopped.UseTransportRangeModifiers takes the transport's effects.
/// </summary>
int TechnoClass::Modified_Weapon_Range(WeaponTypeClass const * weapon) const
{
	return(Modified_Range(weapon->Range, weapon));
}


/// <summary>
/// The range of a weapon, or the ProjectileRange of one, with the same modifiers.
/// </summary>
int TechnoClass::Modified_Range(int range, WeaponTypeClass const * weapon) const
{
	TechnoClass const * source = this;
	if (IsInOpenToppedTransport && Transporter != NULL && PhobosRules::Set_Or(Transporter->TClass->OpenToppedUseTransportRangeModifiers, Rule->IsOpenToppedUseTransportRangeModifiers)) {
		source = Transporter;
	}
	return(source->AttachedEffects.Phobos.Weapon_Range(Veteran_Weapon_Range(*source, range), weapon));
}

/***************************************************************************
 * TechnoClass::Override_Mission -- temporarily overrides a units mission  *
 *                                                                         *
 *                                                                         *
 *                                                                         *
 * INPUT:      MissionType mission - the mission we want to override       *
 *               TARGET      tarcom  - the new target we want to override  *
 *               TARGET      navcom  - the new navigation point to override*
 *                                                                         *
 * OUTPUT:      none                                                       *
 *                                                                         *
 * WARNINGS:   If a mission is already overridden, the current mission is  *
 *               just re-assigned.                                         *
 *                                                                         *
 * HISTORY:                                                                *
 *   04/28/1995 PWG : Created.                                             *
 *=========================================================================*/
void TechnoClass::Override_Mission(MissionType mission, AbstractClass * tarcom, AbstractClass * navcom)
{
	// Foot units record their own override before calling here.
	if (Fetch_RTTI() == RTTI_BUILDING) {
		Sync_Record_Mission(*this, CurrentMission, mission, SYNC_MISSION_OVERRIDE, (uintptr_t)_ReturnAddress());
	}

	Set_Ref(this, SuspendedTarCom, TarCom);
	BASECLASS::Override_Mission(mission, tarcom, navcom);
	Assign_Target(tarcom);
}


/***************************************************************************
 * TechnoClass::Restore_Mission -- Restores an overridden mission          *
 *                                                                         *
 * INPUT:      none                                                        *
 *                                                                         *
 * OUTPUT:     none                                                        *
 *                                                                         *
 * WARNINGS:   none                                                        *
 *                                                                         *
 * HISTORY:                                                                *
 *   04/28/1995 PWG : Created.                                             *
 *=========================================================================*/
bool TechnoClass::Restore_Mission(void)
{
	if (BASECLASS::Restore_Mission()) {
		Assign_Target(SuspendedTarCom);
		return(true);
	}
	return(false);
}


/***********************************************************************************************
 * TechnoClass::Renovate -- Heal a building to maximum                                         *
 *                                                                                             *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   04/15/1996 BWG : Created.                                                                 *
 *=============================================================================================*/
void TechnoClass::Renovate(InfantryTypeClass const * engineer)
{
	Mark(MARK_CHANGE);
	bool const damaged = Strength < TClass->MaxStrength;
	Strength = engineer == NULL ? TClass->MaxStrength : PhobosRules::Engineer_Repaired(Strength, TClass->MaxStrength, TClass->EngineerRepairAmount, engineer->EngineerRepairAmount);
	EstimatedHealth = Strength;
	if (RTTI == RTTI_BUILDING) {
		((BuildingClass *)this)->Repair(0);
		((BuildingClass *)this)->Set_Anim_Damage_State(HealthRatio <= Rule->ConditionYellow);

		// An engineer reaching a structure that is already whole is not an OnFinishRepair call (0x701410), so it makes no sound.
		if (damaged) {
			VocType const own = ((BuildingClass *)this)->Class->PhobosKeys.BuildingRepairedSound;
			Sound_Effect(own != VOC_NONE ? own : Rule->BuildingRepairedSound, Center_Coord());
		}
	}
}


/***********************************************************************************************
 * TechnoClass::Captured -- Handles capturing this object.                                     *
 *                                                                                             *
 *    This routine is called when this object gets captured by the house specified. It handles *
 *    removing this object from any targeting computers and then changes the ownership of      *
 *    the object to the new house.                                                             *
 *                                                                                             *
 * INPUT:   newowner -- Pointer to the house that is now the new owner.                        *
 *                                                                                             *
 * OUTPUT:  Was the object captured? Failure would mean that it is already under control of    *
 *          the house specified.                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/08/1995 JLB : Created.                                                                 *
 *   09/29/1995 JLB : Keeps track of quantity records.                                         *
 *=============================================================================================*/
bool TechnoClass::Captured(HouseClass * newowner)
{
	if (newowner != House) {

		Assign_Target(NULL);
		Assign_Destination(NULL);

		/*
		**	Capture attempt springs any "entered" trigger. The entered trigger
		**	occurs first since there may be a special trigger attached to this
		**	object that flags a capture as a win and a destroy as a loss. This
		**	order is necessary because the object is recorded as a kill as well.
		*/
		if (Tag != NULL) {
			Tag->Spring(TEVENT_PLAYER_ENTERED, this);
		}

		House->Tracking_Active_Remove(this, false);

		/*
		**	Record this as a kill.
		*/
		Record_The_Kill(NULL);

		/*
		**	Special kill record logic for capture process.
		*/
		newowner->PointTotal += TClass->Cost_Of(House);
		Watch_Note_Kill(newowner, *this);
		House->Tracking_Remove(this);
		newowner->Tracking_Add(this);
		switch ((RTTIType)RTTI) {
			case RTTI_BUILDING:
				newowner->BuildingsKilled[HouseClass::Kill_Slot(Owner())]++;
				break;

			case RTTI_AIRCRAFT:
			case RTTI_INFANTRY:
			case RTTI_UNIT:
				newowner->UnitsKilled[HouseClass::Kill_Slot(Owner())]++;
				break;

			default:
				break;
		}
		House->WhoLastHurtMe = newowner->Class->House;
		Techno_Keys_Owner_Changing(*this, *newowner);

		if (!IsInLimbo) {
			Mark(MARK_UP);
		}

		/*
		**	Remove from targeting computers.
		*/
		Detach_All(false);

		if (!IsInLimbo) {
			Mark(MARK_DOWN_FORCED);
		}

		if (!IsInLimbo) {
			CellClass * cptr = !Is_Foot() ? &Map[Get_Coord()] : &Map[((FootClass *)this)->LastAdjacencyCell];
			cptr->Adjust_Threat(House->HeapID, -ThreatPosed);
			ThreatPosed = Risk();
			cptr->Adjust_Threat(newowner->HeapID, ThreatPosed);
		}

		/*
		**	Change ownership now.
		*/
		House = newowner;
		Invalidate_Cell_Owners();
		IsOwnedByPlayer = (House == PlayerPtr);

		newowner->Tracking_Active_Add(this, true);

		if (!IsInLimbo) {
			if (RTTI != RTTI_BUILDING || CurrentMission != MISSION_UNLOAD || !((BuildingClass *)this)->Class->IsWeaponsFactory) {
				RadioClass * radio = Contact_With_Whom();
				if (radio == NULL || radio->RTTI != RTTI_BUILDING || !((BuildingClass *)radio)->Class->IsWeaponsFactory) {
					Enter_Idle_Mode();
				}
			}
			Radar_Untrack();
			Radar_Track();
		}
		Techno_Keys_Owner_Changed(*this);

		return(true);
	}
	return(false);
}


/// <summary>
/// Gives this object to another house as TechnoClass::SetOwningHouse (0x7014A0) does for a mind
/// control, psychic dominator, trigger, team or slave transfer. It drops its orders and joins the
/// new house's lists. It springs no "player enters" trigger, unlike Captured, but the object
/// springs its destroyed-any events and counts as a loss for its old house.
/// </summary>
/// <param name="newowner">The house that takes the object.</param>
/// <param name="announce">Is the change announced? Only a structure speaks for it, in BuildingClass::Set_Owning_House.</param>
/// <returns>bool; Was the object given over? False when the house already owns it.</returns>
bool TechnoClass::Set_Owning_House(HouseClass * newowner, bool announce)
{
	if (newowner == NULL || newowner == House) {
		return(false);
	}

	AutoDeath_Owner_Changed(this, House, newowner);
	if (House != NULL) {
		AttachedEffects.Phobos.Note_Owner_Change(this, House->Is_Human_Player(), newowner->Is_Human_Player());
	}

	if (IsSelected && House == PlayerPtr) {
		Unselect();
	}
	Assign_Target(NULL);
	Assign_Destination(NULL);

	// The remembered cell goes with the old orders, except a vehicle that is deploying keeps it (gamemd tests the flags at unit +0x6E1 and +0x6E2).
	// Without this a vehicle that was sent to a depot and is handed over stays on Guard: its idle check wants no archive target.
	if (RTTI != RTTI_UNIT || !((UnitClass *)this)->IsDeploying) {
		ArchiveTarget = NULL;
	}

	UnitClass * const miner = RTTI == RTTI_UNIT && ((UnitClass *)this)->Class->IsToHarvest ? (UnitClass *)this : NULL;
	// A simple deployer in Unload is deploying and keeps that mission (gamemd tests the type flag at +0xE13, IsSimpleDeployer); the harvester case is ours.
	bool const deploying = RTTI == RTTI_UNIT && ((UnitClass *)this)->Class->IsSimpleDeployer && CurrentMission == MISSION_UNLOAD;
	bool const unloading = (miner != NULL && CurrentMission == MISSION_UNLOAD) || deploying;

	// Guard is queued and starts at once when the object is ready for a new mission, as QueueMission (0x5B35E0) with its start flag does,
	// so a mission that is under way ends before the idle mode below chooses the next one.
	// A Chrono Miner keeps mining, or goes back to it from an unload: gamemd's never showed a pending Guard in any state of the comparison scenarios
	// miner_handover_*, while a War Miner's did. The decompile does not show what separates them.
	bool const keeps_mining = miner != NULL && miner->Class->IsTeleporter && (CurrentMission == MISSION_HARVEST || unloading);
	if (keeps_mining) {
		if (unloading) {
			Assign_Mission(MISSION_HARVEST);
		}
	} else if (!unloading && CurrentMission != MISSION_DECONSTRUCTION) {
		Assign_Mission(MISSION_GUARD);
		if (Ready_To_Commence()) {
			Commence();
		}
	}
	if (SpawnManager) {
		SpawnManager->Kill_Nodes();
	}

	// The destroyed-any events and loss counts see the old owner, so they run before House changes.
	if (IsActive && RTTI == RTTI_UNIT) {
		((UnitClass *)this)->Spring_Destruction_Events(NULL);
	} else if (IsActive) {
		if (Tag != NULL) Tag->Spring(TEVENT_DESTROYED_ANY, this);
		if (IsActive && Tag != NULL) Tag->Spring(TEVENT_DESTROYED_ANY_X, this);
	}
	if (!TClass->IsDontScore) {
		Watch_Note_Loss(*this);
		Watch_Note_Kill(newowner, *this);
		switch ((RTTIType)RTTI) {
			case RTTI_BUILDING:
				if (!TClass->IsInsignificant) House->BuildingsLost++;
				break;

			case RTTI_AIRCRAFT:
			case RTTI_INFANTRY:
			case RTTI_UNIT:
				House->UnitsLost++;
				break;

			default:
				break;
		}
	}

	Techno_Keys_Owner_Changing(*this, *newowner);

	HouseClass * const oldowner = House;
	if (!IsInLimbo) {
		Mark(MARK_UP);
	}
	Detach_All(false);
	if (!IsInLimbo) {
		Mark(MARK_DOWN_FORCED);
	}

	oldowner->Tracking_Active_Remove(this, false);
	newowner->PointTotal += TClass->Cost_Of(oldowner);
	oldowner->Tracking_Remove(this);
	newowner->Tracking_Add(this);

	if (!TClass->IsDontScore) {
		switch ((RTTIType)RTTI) {
			case RTTI_BUILDING:
				newowner->BuildingsKilled[HouseClass::Kill_Slot(Owner())]++;
				break;

			case RTTI_AIRCRAFT:
			case RTTI_INFANTRY:
			case RTTI_UNIT:
				newowner->UnitsKilled[HouseClass::Kill_Slot(Owner())]++;
				break;

			default:
				break;
		}
	}
	oldowner->WhoLastHurtMe = newowner->Class->House;

	if (!IsInLimbo) {
		CellClass * cptr = !Is_Foot() ? &Map[Get_Coord()] : &Map[((FootClass *)this)->LastAdjacencyCell];
		cptr->Adjust_Threat(oldowner->HeapID, -ThreatPosed);
		ThreatPosed = Risk();
		cptr->Adjust_Threat(newowner->HeapID, ThreatPosed);
	}

	House = newowner;
	Invalidate_Cell_Owners();
	IsOwnedByPlayer = (House == PlayerPtr);
	OriginallyOwnedByHouse = NULL;
	newowner->Tracking_Active_Add(this, true);
	AttachedEffects.Phobos.Owner_Changed(this);

	if (!IsInLimbo) {
		// A structure unloading, or a radio contact that is a weapons factory, keeps its mission.
		RadioClass * const radio = Contact_With_Whom();
		bool const keeps_unloading = RTTI == RTTI_BUILDING && CurrentMission == MISSION_UNLOAD && ((BuildingClass *)this)->Class->IsWeaponsFactory;
		bool const keeps_contact = radio != NULL && radio->RTTI == RTTI_BUILDING && ((BuildingClass *)radio)->Class->IsWeaponsFactory;
		if (!keeps_unloading && !keeps_contact) {
			Enter_Idle_Mode(false, true);
		}
		Radar_Untrack();
		Radar_Track();
		Look(false);
	}
	Techno_Keys_Owner_Changed(*this);
	return(true);
}


/// <summary>
/// Reassigns this object to a new owning house.
/// Updates the player-ownership flag based on whether the new owner is the local player.
/// </summary>
/// <param name="newowner">The house that will now own this object.</param>
void TechnoClass::Set_Owner(HouseClass * newowner)
{
	House = newowner;
	Invalidate_Cell_Owners();
	IsOwnedByPlayer = newowner == PlayerPtr;
}


/// <summary>
/// Attaches the warhead's effect to this object when it fired the warhead itself. The damage skips the firer, but
/// the effect follows the usual rules: the armor needs a nonzero Verses and an owner-affecting warhead.
/// </summary>
void TechnoClass::Attach_Warhead_Effects_To_Self(WarheadTypeClass const * warhead)
{
	bool const spared = WarheadRules::Warhead_Spares_House(true, true, warhead->IsAffectsOwner, warhead->IsAffectsAllies);
	if (spared || Strength <= 0 || warhead->Versus(TClass->Armor) == 0.0) {
		return;
	}
	if (Is_Iron_Curtained() && !warhead->AttachEffect.IsPenetratesIronCurtain) {
		return;
	}
	AttachedEffects.Attach(this, warhead, House);
}


/// <summary>
/// Gives this object the EMP of a warhead it fired itself, under the usual rules: the armor needs a nonzero Verses, the warhead
/// must affect its owner and the Iron Curtain keeps it off. The EMP never destroys its own firer.
/// </summary>
void TechnoClass::Stun_Self(WarheadTypeClass const * warhead)
{
	bool const spared = WarheadRules::Warhead_Spares_House(true, true, warhead->IsAffectsOwner, warhead->IsAffectsAllies);
	if (warhead->EMPDuration == 0 || spared || Strength <= 0 || warhead->Versus(TClass->Armor) == 0.0 || Is_Iron_Curtained()) {
		return;
	}
	EMPulseClass::Hit(this, warhead, this);
}


/// <summary>
/// Adjusts damage for armor, veterancy and immunities, and applies the effects a hit has before
/// it does any damage. Returns true when Take_Damage must return RESULT_NONE without applying
/// the hit. keep_zero leaves a hit of no damage at zero instead of raising it to one point.
/// </summary>
bool TechnoClass::Apply_Damage_Modifiers(int & damage, int distance, WarheadTypeClass const * & warhead, TechnoClass * source, bool & forced, bool negative, HouseClass * sourcehouse, bool & effects_apply, bool keep_zero)
{
	DamageWarhead = warhead;

	// A RelativeDamage warhead hurts by a share of the victim's strength in place of the damage the shot carries; a kind of victim
	// with no percentage takes none (Ares). An Organic vehicle counts as infantry and a ConsideredAircraft one as an aircraft.
	if (warhead != NULL && warhead->IsRelativeDamage && !forced) {
		int percent = warhead->RelativeDamageVehicles;
		if (RTTI == RTTI_BUILDING) {
			percent = warhead->RelativeDamageBuildings;
		} else if (RTTI == RTTI_AIRCRAFT || TClass->IsConsideredAircraft) {
			percent = warhead->RelativeDamageAircraft;
		} else if (RTTI == RTTI_INFANTRY || TClass->IsOrganic) {
			percent = warhead->RelativeDamageInfantry;
		}
		if (percent == 0) {
			damage = 0;
			return(true);
		}
		damage = WarheadRules::Relative_Damage(percent, TClass->MaxStrength, Strength, negative);
	}

	// A vehicle in its bunker is hurt only by PenetratesBunker warheads, which leave the bunker
	// itself unharmed (TechnoClass::ReceiveDamage, 0x701B67).
	if (BunkerLinkedItem != NULL && !forced && warhead != NULL) {
		bool const penetrates = warhead->IsPenetratesBunker;
		if (RTTI == RTTI_BUILDING ? penetrates : (!penetrates && Map[Get_Cell()].Cell_Building() == BunkerLinkedItem)) {
			damage = 0;
			return(true);
		}
	}

	/*
	 * If not a forced damage condition, adjust damage according to the country's armor
	 * multiplier for the object's category and the object's armor bias, veterancy armor bonus, and type-immunity. An unforced hit is raised
	 * to one point even when it is zero (TechnoClass::ReceiveDamage, 0x701900); a Webby hit
	 * carries no damage and stays at zero.
	 */
	if (!forced && !negative && !(damage == 0 && warhead != NULL && warhead->Reaches_At_Zero_Damage())) {
		// An attached effect with an armor multiplier of zero or less takes all the damage away, which is how a mod
		// makes an object invulnerable for the effect's time; dividing by it would give no number at all.
		double const effect_armor = AttachedEffects.Armor_Multiplier(this, warhead, sourcehouse != NULL ? sourcehouse : (source != NULL ? source->House : NULL));
		if (effect_armor <= 0.0) {
			damage = 0;
		} else {
			damage = (int)((double)damage / (House->Country_Armor_Multiplier(TClass) * ArmorBias * effect_armor));

			if (Has_Ability(ABILITY_STRONGER)) {
				damage = VeteranRules::Divided(damage, Rule->VeteranArmor);
			}

			if (damage < 1 && !(keep_zero && damage == 0)) {
				damage = 1;
			}
		}

		/*
		 * Type-immune objects take no damage from another object of the same type
		 * owned by the same house.
		 */
		if (source != NULL) {
			if (TClass->IsTypeImmune) {
				if (TClass == source->TClass && House == source->House) {
					return(true);
				}
			}
		}
	}

	// A radiation warhead does nothing to a type immune to radiation (TechnoClass::ReceiveDamage, 0x701900).
	if (warhead != NULL && warhead->IsRadiation && Is_Immune_To_Radiation()) {
		damage = 0;
		return(true);
	}

	// Nor does a PsychicDamage warhead to an ImmuneToPsionicWeapons type, or a Poison warhead to an ImmuneToPoison one.
	if (warhead != NULL && ((warhead->IsPsychicDamage && Is_Immune_To_Psionic_Weapons()) || (warhead->IsPoison && Is_Immune_To_Poison()))) {
		damage = 0;
		return(true);
	}

	// An AffectsAllies=no warhead does nothing to an object whose owner the firer's house counts as an ally, forced or not
	// (TechnoClass::ReceiveDamage, 0x701900). An object of the firer's own house follows AffectsOwner instead, and an
	// owned animation's damage counts its owner as the firer (Ares).
	HouseClass const * const attacking_house = source != NULL ? source->House : Blast_Attacking_House();
	if (warhead != NULL && attacking_house != NULL && WarheadRules::Warhead_Spares_House(House == attacking_house, attacking_house->Is_Ally(House), warhead->IsAffectsOwner, warhead->IsAffectsAllies)) {
		damage = 0;
		return(true);
	}

	// An AffectsEnemies=no warhead does nothing to an object whose owner the firer's house does not count as an ally, which an explosion with no firer takes from the house it is credited to (Ares).
	if (warhead != NULL && !warhead->IsAffectsEnemies) {
		HouseClass const * const attacker = source != NULL ? source->House : sourcehouse;
		if (attacker != NULL && !attacker->Is_Ally(House)) {
			damage = 0;
			return(true);
		}
	}

	// The effects of the warhead reach an object whose armor has a nonzero Verses, and that the hit damages when
	// EffectsRequireDamage is set (Ares); EffectsRequireVerses=no lifts the Verses test.
	effects_apply = warhead != NULL && WarheadRules::Warhead_Effects_Apply(warhead->IsEffectsRequireVerses, warhead->IsEffectsRequireDamage,
		warhead->Versus(TClass->Armor), warhead->IsEffectsRequireDamage && !negative ? Modify_Damage(damage, warhead, TClass->Armor, distance) : 1);

	// A warhead with a 0% Verses against the object's armor attaches no effect (Ares AttachEffect).
	if (warhead != NULL && warhead->AttachEffect.Is_Defined() && Strength > 0 && effects_apply
		&& (!Is_Iron_Curtained() || warhead->AttachEffect.IsPenetratesIronCurtain)) {
		AttachedEffects.Attach(this, warhead, source == NULL && sourcehouse != NULL ? sourcehouse : attacking_house);
	}

	// A Flash.Duration warhead makes an object whose armor it affects flash for that many frames (Ares).
	if (warhead != NULL && warhead->FlashDuration > 0 && Strength > 0 && effects_apply) {
		FlashCount = std::max(FlashCount, (unsigned)warhead->FlashDuration);
	}

	// A DisableWeapons.Duration warhead jams the weapons of an object that is not under the Iron Curtain (Ares).
	if (warhead != NULL && warhead->DisableWeaponsDuration > 0 && Strength > 0 && effects_apply && !Is_Iron_Curtained()) {
		WeaponsDisabledFrames = std::max(WeaponsDisabledFrames, warhead->DisableWeaponsDuration);
	}

	// A RemoveDisguise warhead strips the disguise of a soldier or vehicle, a permanent one included (Phobos).
	if (warhead != NULL && warhead->IsRemoveDisguise && Strength > 0 && effects_apply && Is_Foot()) {
		AUTOTEST_LOG("disguise removed %s by %s\n", TClass->Name(), warhead->Name());
		Clear_Disguise();
		if (TClass->IsPermaDisguise) {
			IsPermaDisguiseRemoved = true;
		}
	}

	// A RemoveMindControl warhead frees an object from conventional mind control; a permanent capture stays (Phobos).
	if (warhead != NULL && warhead->IsRemoveMindControl && Strength > 0 && effects_apply && MindControlledBy != NULL && MindControlledBy->CaptureManager) {
		MindControlledBy->CaptureManager->Free_Unit(this, warhead->Is_Mind_Control_Removal_Silent(false));
	}

	/*
	 * The Iron Curtain turns away any damage that is not forced. Healing still gets through.
	 */
	if (Is_Iron_Curtained() && !forced && !negative) {
		// The hit makes a flash over the object, blue for a force shield, as big as a blast of twice the damage (TechnoClass::ReceiveDamage, 0x701A93).
		bool const flash = warhead != NULL && warhead->IronCurtainFlash >= 0 ? warhead->IronCurtainFlash != 0 : Rule->IsIronCurtainFlash;
		if (flash) {
			int const channels = IsForceShielded ? (SpotLightClass::DISABLE_RED | SpotLightClass::DISABLE_GREEN) : 1;
			Combat_Lighting(PositionCoord, damage * 2, warhead, true, channels);
			AUTOTEST_LOG("curtain flash %s at %d,%d damage %d channels %d\n", TClass->Name(), Get_Cell().X, Get_Cell().Y, damage * 2, channels);
		}
		if (warhead != NULL && warhead->IronCurtainDuration != 0 && Strength > 0 && effects_apply) {
			Apply_Iron_Curtain_Warhead(warhead, source, sourcehouse);
		}
		damage = 0;
		return(true);
	}

	// A Sonar.Duration warhead decloaks an object it hits and keeps it from cloaking for that many frames, at least as long as
	// the delay it already has (Ares).
	if (warhead != NULL && warhead->SonarDuration > 0 && !negative && Strength > 0 && effects_apply) {
		Sonar_Reveal(warhead->SonarDuration);
	}

	// A KillDriver warhead with a nonzero Verses against the armor takes a vehicle's driver instead of damaging it (Ares).
	if (warhead != NULL && warhead->IsKillDriver && !negative && RTTI == RTTI_UNIT && Strength > 0 && effects_apply
		&& static_cast<UnitClass *>(this)->Kill_Driver(warhead, source, sourcehouse)) {
		damage = 0;
		return(true);
	}

	// A warhead with an EMP.Duration changes the EMP counter of an object whose armor has a nonzero Verses (Ares). A hit that
	// destroys the object becomes a lethal hit that skips armor.
	if (warhead != NULL && warhead->EMPDuration != 0 && Strength > 0 && warhead->Versus(TClass->Armor) != 0.0 && !forced
		&& EMPulseClass::Hit(this, warhead, source)) {
		// A forced hit skips the immunity, so an immune object takes no lethal hit.
		if (TClass->IsImmune) {
			damage = 0;
			return(true);
		}
		damage = TClass->MaxStrength;
		warhead = Rule->C4Warhead;
		forced = true;
	}

	// A warping-out object takes no unforced damage, healing included; a forced hit still applies (TechnoClass::ReceiveDamage, 0x701900).
	// The same goes for a vehicle still inside the war factory that built it (UnitClass::ReceiveDamage, 0x737CBB).
	if ((IsBeingWarpedOut || Is_On_Own_Weapons_Factory(this)) && !forced) {
		damage = 0;
		return(true);
	}

	// Healing adds ammunition here as damage removes it, with no cap at the full load (TechnoClass::ReceiveDamage, 0x701AE5).
	if (TClass->IsDamageReducesReadiness) {
		double const share = TClass->ReadinessReductionMultiplier * ((double)damage / TClass->MaxStrength);
		Ammo = (int)((double)Ammo - TClass->MaxAmmo * share);
		if (Ammo < 0) {
			Ammo = 0;
		}
		Start_Reloading();
	}

	// A CausesDelayKill warhead sets a fuse on an EligibleForDelayKill structure, later the farther it is from the blast (TechnoClass::ReceiveDamage, 0x701E92).
	if (warhead != NULL && warhead->IsCausesDelayKill && !negative && RTTI == RTTI_BUILDING && ((BuildingClass *)this)->Class->IsEligibleForDelayKill) {
		BuildingClass * building = (BuildingClass *)this;
		float const frames = (float)warhead->DelayKillFrames;
		int const spread = (int)warhead->CellSpread * CELL_LEPTON_W;
		int fuse = warhead->DelayKillFrames;
		if (spread > 0) {
			fuse = (int)((frames * warhead->DelayKillAtMax - frames) / spread * distance + frames);
		}
		if (!building->IsGoingToBlow || fuse < building->CountDown) {
			building->IsGoingToBlow = true;
			building->CountDown = fuse;
		}
		Strength = 1;
		damage = 0;
		return(true);
	}

	/*
	 * A Psychedelic warhead does no damage. It drives a vehicle, soldier or aircraft that is not
	 * an ally of the attacker, nor ImmuneToPsionics, berzerk for as many frames as the damage
	 * would have been after armor; a fresh madness also drops the object's team, target and
	 * orders and sets it hunting (TechnoClass::ReceiveDamage, 0x701900).
	 */
	if (warhead != NULL && warhead->IsPsychedelic && !forced && !negative) {
		// With Phobos rules the game asks the house that an explosion without an attacker belongs to.
		HouseClass const * const attacker = source != NULL ? source->House : Are_Phobos_Rules() ? sourcehouse : NULL;
		bool const ally = attacker != NULL && House->Is_Ally(attacker) && !Rule->PhobosGeneral.IsBerzerkOnAllies;
		if (!ally && !Is_Immune_To_Berserk() && RTTI != RTTI_BUILDING) {
			// Zero frames would never run out.
			int const added = std::max(Modify_Damage(damage, warhead, TClass->Armor, distance), 1);
			unsigned const stacking = warhead->Hold.BerzerkStacking.Value != PhobosRules::STACKING_NONE ? warhead->Hold.BerzerkStacking.Value : Rule->WarheadDefault.Combat.BerzerkStacking.Value;
			BerzerkDuration = PhobosRules::Stacked(IsBerzerk ? BerzerkDuration : 0, added, stacking);
			if (stacking != PhobosRules::STACKING_OVERRIDE) {
				AUTOTEST_LOG("berzerk %s for %d frames\n", TClass->Name(), BerzerkDuration);
			}
			if (BerzerkDuration <= 0) {
				// The way the durations stack can end the madness (Phobos); the next frame sees to what ends with it.
				BerzerkDuration = IsBerzerk ? 1 : 0;
			} else if (!IsBerzerk) {
				IsBerzerk = true;
				if (Is_Foot() && ((FootClass *)this)->Team != NULL) {
					((FootClass *)this)->Team->Remove((FootClass *)this);
				}
				Assign_Target(NULL);
				if (Are_Phobos_Rules()) {
					Assign_Destination(NULL);
				}
				Assign_Mission(Rule->PhobosGeneral.BerzerkMission);
			}
		}
		damage = 0;
		return(true);
	}
	return(false);
}


void TechnoClass::Release_Dependents_On_Death(TechnoClass * source)
{
	// A dying mind controller lets its units go (TechnoClass::ReceiveDamage, 0x701900).
	if (CaptureManager) {
		CaptureManager->Free_All();
	}
	if (SpawnManager) {
		SpawnManager->Kill_Nodes();
	}
	if (SlaveManager) {
		SlaveManager->Free_All(source);
		SlaveManager.reset();
	}
	Stop_Drain();
	if (DrainingMe != NULL) {
		DrainingMe->Stop_Drain();
	}
	Release_Locomotor(false);
	Release_Warp();
}


void TechnoClass::Play_Death_Voices(WarheadTypeClass const * warhead)
{
	/*
	 * Play the death voice response, heard only for an object the local player controls
	 * (TechnoClass::ReceiveDamage, 0x701900). A warhead's VoiceDie.Override and DieSound.Override replace the ones
	 * of the type, and VOC_NONE silences them (Ares).
	 */
	if (warhead != NULL && warhead->IsVoiceDieOverridden) {
		if (warhead->VoiceDieOverride != VOC_NONE && House->Is_Player_Control()) {
			Unit_Voice_Effect(warhead->VoiceDieOverride, Get_Coord());
		}
	} else if (TClass->VoiceDie.Count() > 0 && House->Is_Player_Control()) {
		VocType voc = (VocType)TClass->VoiceDie.Pick(NonCriticalRandomNumber());
		Unit_Voice_Effect(voc, Get_Coord());
	}

	// The death sound follows the death voice, picked with the same unsynchronised generator (TechnoClass::ReceiveDamage).
	if (warhead != NULL && warhead->IsDieSoundOverridden) {
		if (warhead->DieSoundOverride != VOC_NONE) {
			Sound_Effect(warhead->DieSoundOverride, Get_Coord());
		}
	} else if (TClass->DieSound.Count() > 0) {
		VocType voc = (VocType)TClass->DieSound.Pick(NonCriticalRandomNumber());
		Sound_Effect(voc, Get_Coord());
	}
}


void TechnoClass::Spawn_Death_Debris(void)
{
	/*
	 * Spawn destruction debris as Yuri's Revenge does (TechnoClass::ReceiveDamage). Voxel
	 * debris is dealt out round the DebrisTypes list until the count is used up; flat
	 * animations come from DebrisAnims, or from MetallicDebris when the type has neither.
	 */
	if (TClass->MaxDebris > 0) {
		int remaining = Debris_Count(TClass->Debris, TClass->MinDebris, TClass->MaxDebris);

		if (TClass->DebrisTypes.Count() > 0) {
			Throw_Counted_Debris(TClass->Debris, TClass->DebrisTypes, TClass->DebrisMaximums, remaining, Center_Coord(), House);
		}

		TypeList<AnimTypeClass const *> const & anims = TClass->DebrisAnims.Count() > 0 ? TClass->DebrisAnims : Rule->MetallicDebris;
		if ((TClass->DebrisAnims.Count() > 0 || TClass->DebrisTypes.Count() == 0) && anims.Count() > 0) {
			for (; remaining > 0; remaining--) {
				new AnimClass(anims[Scen->RandomNumber(0, anims.Count() - 1)], Center_Coord() + Coord(0, 0, 20), 0, 1, ShapeFlags_Type(SHAPE_CENTER|SHAPE_WIN_REL), 0);
			}
		}
	}
}


/// <summary>
/// Whether a hit by a Culling warhead from this firer kills this object outright: its health is below the warhead's
/// Culling.*BelowHealth threshold for the firer's veterancy, and the firer's Culling.*Chance roll succeeds. A chance
/// below 100 draws from the synchronized random number generator, so only game logic may ask.
/// </summary>
bool TechnoClass::Is_Culled_By(WarheadTypeClass const * warhead, TechnoClass const * firer) const
{
	if (Strength <= 0 || Debug_Blocks_Damage(this)) {
		return(false);
	}
	int const rank = ObjectKeyRules::Rank_Index(firer->Veterancy.Is_Veteran(), firer->Veterancy.Is_Elite());
	if (!ObjectKeyRules::Culling_Health_Reached(HealthRatio, warhead->CullingBelowHealth[rank], Rule->ConditionRed, Rule->ConditionYellow)) {
		return(false);
	}
	int const chance = warhead->CullingChance[rank];
	if (ObjectKeyRules::Culling_Needs_Roll(chance)) {
		return(Percent_Chance(chance));
	}
	return(chance > 0);
}


/// <summary>
/// Changes this infantryman, vehicle or aircraft into its type's Promote.EliteType when it has become elite, or its
/// Promote.VeteranType when it has become a veteran, then adds the old type's matching Promote.*Experience (Ares). A
/// rookie that becomes elite at once takes only the elite change. Nothing changes when the new type has another
/// locomotor, or holds less passenger space than this object's passengers take.
/// </summary>
/// <param name="rank">The rank reached: 1 for veteran, 2 for elite.</param>
void TechnoClass::Convert_On_Promotion(int rank)
{
	TechnoTypeClass const * to = rank == 2 ? TClass->PromoteEliteType : TClass->PromoteVeteranType;
	double const experience = rank == 2 ? TClass->PromoteEliteExperience : TClass->PromoteVeteranExperience;
	if (to == NULL || to->MaxPassengers < Cargo.Total_Size()) {
		return;
	}

	if (Is_Foot() && Convert_Foot(static_cast<FootClass *>(this), to) && experience != 0.0) {
		Veterancy.Experience = std::max(0.0, Veterancy.Experience + experience);
	}
}


/***********************************************************************************************
 * TechnoClass::Take_Damage -- Records damage assessed to this object.                       *
 *                                                                                             *
 *    This routine is called when this object has taken damage. It handles recording whether   *
 *    this object has been destroyed. If it has, then mark the appropriate kill records as     *
 *    necessary.                                                                               *
 *                                                                                             *
 * INPUT:                                                                                      *
 *                                                                                             *
 * OUTPUT:                                                                                     *
 *                                                                                             *
 * WARNINGS:                                                                                   *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/20/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
ResultType TechnoClass::Take_Damage(int & damage, int distance, WarheadTypeClass const * warhead, TechnoClass * source, bool forced, bool no_crew, HouseClass * sourcehouse)
{
	bool negative = damage < 0;

	// The agent bridge's logic coverage mode keeps the player's objects whole; a forced hit (a script's own kill) still lands.
	// A hit of no damage is stopped too: the rest of this function lifts it to one point, which wore a soldier down to a sliver.
	// A forced hit that an enemy object deals (a kamikaze drone's strike, a hunter-seeker's, a crush) is an attack and not a script's kill, so it is stopped as well.
	if (damage >= 0 && (!forced || (source != NULL && source->House != NULL && !source->House->Is_Ally(House))) && AgentBridge_Protects(House)) {
		damage = 0;
		return(RESULT_NONE);
	}

	int const raw_damage = damage;
	int const strength_before = Strength;
	bool const traced = TraceAllDamage || TraceDamageType != NULL && (TClass == TraceDamageType || (source != NULL && source->TClass == TraceDamageType));
	double const armor_before = traced ? AttachedEffects.Armor_Multiplier() : 1.0;
	auto trace = [&](char const * outcome) {
		if (traced) {
			HouseClass const * attacker = source != NULL ? source->House : (sourcehouse != NULL ? sourcehouse : Blast_Attacking_House());
			DebugString("DAMAGETRACE frame %d %s cell %d,%d by %s of %s warhead %s raw %d distance %d forced %d armor %s verses %.3f country %.3f effects %d x%.3f damage %d strength %d->%d %s\n",
				Frame, TClass->Name(), Get_Cell().X, Get_Cell().Y, source != NULL ? source->TClass->Name() : "-", attacker != NULL ? attacker->Class->Name() : "-",
				warhead != NULL ? warhead->Name() : "-", raw_damage, distance, (int)forced, Armor_Type_Name(TClass->Armor),
				warhead != NULL ? warhead->Versus(TClass->Armor) : 1.0, House->Country_Armor_Multiplier(TClass), AttachedEffects.Count(), armor_before,
				damage, strength_before, (int)Strength, outcome);
		}
	};

	// The conditions and multipliers of a Phobos warhead come before everything else a hit meets.
	if (warhead != NULL) {
		if (!Warhead_Accepts_Target(warhead, this, source)) {
			damage = 0;
			trace("spared");
			return(RESULT_NONE);
		}
		if (Has_Burst_Effects(warhead)) {
			Apply_Effects_With_Damage(warhead, this, damage, distance, source, sourcehouse);
			if (!IsActive || Strength <= 0) {
				trace("gone by its effects");
				return(RESULT_DESTROYED);
			}
		}
		if (!forced && damage != 0) {
			damage = Warhead_Scaled_Damage(damage, warhead, this, source, sourcehouse);
		}
	}

	if (Rule->IsCombatAlert && damage > 1) {
		Raise_Combat_Alert(warhead, source, sourcehouse);
	}

	// A Phobos shield takes its share of an unforced hit first; a hit it takes whole is not raised to one point.
	bool shield_took_all = false;
	if (!forced && Shield.Type() != nullptr) {
		Shield.Apply_Warhead(this, warhead);
		int const hit = damage;
		damage = Shield.Absorb(this, damage, distance, warhead, source, sourcehouse, shield_took_all);
		Shield.Note_Hit(this, hit, damage, warhead);
		negative = damage < 0;
	}

	bool effects_apply = false;
	if (Apply_Damage_Modifiers(damage, distance, warhead, source, forced, negative, sourcehouse, effects_apply, shield_took_all)) {
		trace("refused");
		return(RESULT_NONE);
	}

	// Under Ares rules a Culling warhead on any weapon kills a victim already below its firer's threshold, when the hit
	// would hurt it. A squid's grapple culls on its own, so its hits are left alone here.
	if (!negative && damage > 0 && warhead != NULL && warhead->IsCulling && source != NULL && source != ParasiteEatingMe && Are_Ares_Rules() && !TClass->IsImmune) {
		if (Modify_Damage(damage, warhead, TClass->Armor, distance) > 0 && Is_Culled_By(warhead, source)) {
			damage = Strength;
			forced = true;
		}
	}

	// A Phobos Unkillable effect, or an unforced hit of a CanKill=no warhead, leaves an object that the hit would kill with
	// 1 point of strength and takes the hit away.
	if (!negative && damage != 0 && Strength > 0 && !Debug_Blocks_Damage(this)
		&& ((!forced && warhead != NULL && !warhead->Keys.IsDeadly) || AttachedEffects.Phobos.Any_Active(&EffectTypeClass::IsUnkillable))
		&& (forced ? damage : Modify_Damage(damage, warhead, TClass->Armor, distance)) >= Strength) {
		Strength = 1;
		damage = 0;
	}

	/*
	 * Negative damage (healing) resets the limpet drain effect and restores the
	 * normal rate of turn for the turret and body.
	 */
	if (negative == true) {
		LimpetType.Clear();
		LimpetSpeedFactor = 0.0;
		PrimaryFacing.Set_ROT(TClass->ROT);
		SecondaryFacing.Set_ROT(TClass->Turret_ROT());
	}

	ResultType result = (ResultType)ObjectClass::Take_Damage(damage, distance, warhead, source, forced, no_crew, sourcehouse);
	Show_Damage_Number(damage, DamageNumberType::OBJECT, this, Center_Coord());
	trace("taken");
	if (AutoTest_Active() && !negative && ((source != NULL ? source->House : sourcehouse) == House || (source == NULL && warhead != NULL && warhead == Rule->RadSiteWarhead))) {
		AutoTest_Note_Own_Damage(House, std::max(0, strength_before - Strength));
	}

	if (!negative && damage > 0 && result != RESULT_ALREADY_DESTROYED) {
		HouseClass const * const attacker = sourcehouse != NULL ? sourcehouse : (source != NULL ? source->House : NULL);
		AttachedEffects.Phobos.Reflect(this, damage, warhead, source, attacker);
		AttachedEffects.Phobos.Note_Damaged(this, attacker);
	}

	// A damaging hit holds back self healing for the type's SelfHealing.CombatDelay frames (Ares). Healing does not.
	if (!negative && damage > 0 && TClass->SelfHealingCombatDelay > 0) {
		SelfHealDelayTimer = TClass->SelfHealingCombatDelay;
	}

	// An IronCurtain.Duration warhead acts once the conventional damage has landed, on an object that survived it (Ares).
	if (warhead != NULL && warhead->IronCurtainDuration != 0 && Strength > 0 && result != RESULT_DESTROYED && result != RESULT_ALREADY_DESTROYED && effects_apply) {
		Apply_Iron_Curtain_Warhead(warhead, source, sourcehouse);
	}

	/*
	 * Inform the owning house of the anger level this damage produced.
	 */
	if (source != NULL) {
		House->Add_Anger((int)((double)TClass->Raw_Cost() * ((double)damage / (double)(int)TClass->MaxStrength)), source->House);
	}

	if (result == RESULT_ALREADY_DESTROYED) {
		return(RESULT_ALREADY_DESTROYED);
	}

	/*
	 * Any damage that was actually registered flashes this object on the radar.
	 */
	if (result != RESULT_NONE) {
		RadarFlashTimer = Rule->RadarCombatFlashTime;
	}

	// A hit that does not change the object's condition plays its DamageSound (TechnoClass::ReceiveDamage, 0x701900).
	bool const is_silent = RTTI == RTTI_BUILDING && static_cast<BuildingClass const *>(this)->Class->PhobosKeys.IsDamageSoundDisabled;
	if (result == RESULT_LIGHT && TClass->DamageSound != VOC_NONE && !is_silent) {
		Sound_Effect(TClass->DamageSound, PositionCoord);
	}

	// A hit that hurts a disguised object strips its disguise, unless the disguise is permanent (TechnoClass::ReceiveDamage, 0x701900).
	if (result != RESULT_NONE && result != RESULT_DESTROYED && TClass->IsCanDisguise && !TClass->IsPermaDisguise) {
		Clear_Disguise();
		// A DisguiseWhenStill vehicle cannot take a new look for twice the damage in frames (InfantryBlinkTimer, 0x702012).
		if (RTTI == RTTI_UNIT) {
			((UnitClass *)this)->MirageBlockedUntil = Frame + std::max(damage, 0) * 2;
		}
	}

	// A Nonprovocative warhead (Phobos) draws no answer from the victim or its house.
	bool const provokes_nothing = warhead != NULL && warhead->Keys.IsNonprovocative;

	/*
	 * If the object's strength has reached zero it is destroyed regardless of the
	 * result reported by the base class.
	 */
	if (Strength == 0) {
		result = RESULT_DESTROYED;
	}

	switch (result) {
		case RESULT_DESTROYED:
			AttachedEffects.Phobos.Destroyed(this);
			Release_Dependents_On_Death(source);
			Play_Death_Voices(warhead);

			Transmit_To_All(RADIO_OVER_OUT);
			Stun();

			/*
			 * Clean up the primary attached particle system.
			 */
			if (ParticleSystems[0] != NULL) {
				ParticleSystems[0]->Delete_Me();
				Set_Ref(this, ParticleSystems[0], NULL);
			}

			/*
			 * If destroyed while in/near the water and flagged to explode, bail out so the
			 * splash logic (handled elsewhere) is not stomped by debris.
			 */
			if (HeightAGL <= 10) {
				if (IsToExplode) {
					if (Map[Get_Coord()].Land_Type() == LAND_WATER) {
						break;
					}
				}
			}

			Spawn_Death_Debris();

			/*
			 * Determine whether this object performs a violent collateral explosion on death.
			 * Either the type is flagged exploding, or a veteran/elite has the explodes ability.
			 */
			{
				// A Suicide weapon as the current weapon also sets off the death weapon, without the cargo scatter (TechnoClass::ReceiveDamage, 0x701900, 0x7025F5).
				bool const exploding = TClass->IsExploding || Has_Ability(ABILITY_EXPLODES);
				WeaponTypeClass const * current = Get_Class_Weapon_Data(CurrentWeaponNumber)->Weapon;
				if ((!exploding && (current == NULL || !current->IsSuicide)) || Is_Unfinished_Without_Blast(*this)) {
					break;
				}

				// The passengers die first, credited to the attacker (TechnoClass::ReceiveDamage, 0x702603), unless
				// Explodes.KillPassengers=no (Phobos).
				if (PhobosRules::Set_Or(TClass->ExplodesKillPassengers, Rule->IsExplodesKillPassengers)) {
					Kill_Cargo(source);
				}
				Fire_Death_Weapon();
				if (!exploding) {
					break;
				}

				/*
				 * A destroyed harvester scatters its tiberium cargo into the surrounding cells.
				 */
				if (Storage.Get_Total_Amount() <= 0 || Fetch_RTTI() == RTTI_BUILDING || Scen->Special.IsHarvesterImmune) {
					break;
				}

				static FacingType _scatter_facing[] = {FACING_NONE, FACING_E, FACING_NW, FACING_NE, FACING_S, FACING_SE, FACING_N, FACING_SW, FACING_W};

				int amount = (int)((double)Storage.Get_Total_Amount() / (double)TClass->Capacity * 9.0);
				Cell center = Center_Coord().As_Cell();
				for (int index = 0; index < ARRAY_SIZE(_scatter_facing); index++) {
					Cell cell = Adjacent_Cell(center, _scatter_facing[index]);
					CellClass * cellptr = &Map[cell];
					cellptr->Place_Tiberium(TIBERIUM_RIPARIUS, Scen->RandomNumber(0, 2));
					amount--;
					if (amount <= 0) {
						break;
					}
				}
				break;
			}

		case RESULT_HALF: {

			/*
			 * Half-strength transition may trigger a feedback voice response, spoken only for an object the
			 * local player controls. The roll comes first, as in TechnoClass::ReceiveDamage (0x701900).
			 */
			TechnoTypeClass const * ttype = TClass;
			if (ttype->VoiceFeedback.Count() > 0 && NonCriticalRandomNumber(0, 99) < 30 && House->Is_Player_Control()) {
				VocType voc = (VocType)ttype->VoiceFeedback.Pick(NonCriticalRandomNumber());
				Unit_Voice_Effect(voc, Center_Coord());
			}
			break;
		}

		case RESULT_NONE:
		case RESULT_MAJOR:
			break;

		default:

			/*
			 * Protected or rescue-needing AI objects notify their base when attacked.
			 */
			if ((TClass->IsToProtect || IsNeedingRescue) && !House->Is_Human_Player()) {
				if (source != NULL && !provokes_nothing) {
					Base_Is_Attacked(source);
				}
			}
			break;
	}

	if (source != NULL && result != RESULT_NONE && !provokes_nothing && House->AdvancedAI != nullptr) {
		House->AdvancedAI->Shot_By(*source);
	}

	// The switch above calls for help on ordinary damage only. The Improved Computer AI also does so when the hit halves the
	// object's strength or leaves it critical, which a harvester's attacker often does in its first hits.
	if ((result == RESULT_HALF || result == RESULT_MAJOR) && source != NULL && !provokes_nothing && (TClass->IsToProtect || IsNeedingRescue) && House->Is_Improved_AI()) {
		Base_Is_Attacked(source);
	}

	// A destroyed object first sets off the KillWeapon keys of the warhead, then its own RevengeWeapon keys on the object that
	// destroyed it (Phobos).
	if (result == RESULT_DESTROYED) {
		if (warhead != NULL && warhead->Kills.Is_Set()) {
			Apply_Kill_Effects(warhead, this, source, sourcehouse);
		}
		AttachedEffects.Phobos.Revenge(this, source, warhead);
	}

	// A destroyed object sets off the Ivan bomb it carries, whatever else its death did (TechnoClass::ReceiveDamage, 0x701900).
	if (result == RESULT_DESTROYED) {
		Detonate_Bomb();
	}

	if (result != RESULT_DESTROYED) {
		/*
		**	If some damage was received and this object is cloaked, shimmer
		**	the cloak a bit.
		*/
		if (source != NULL) {
			if (!House->Is_Ally(source)) {
				IsTickedOff = true;
			}
		}
		// DecloakDamagedTargets=no (Phobos) leaves the cloak alone, and so does a hit that heals or does no damage in Ares rules.
		if ((warhead == NULL || warhead->Is_Decloaking_Damaged_Targets()) && (damage > 0 || !Are_Ares_Rules())) {
			Do_Shimmer();
		} else if (warhead != NULL && (Cloak == CLOAKED || Cloak == CLOAKING)) {
			AUTOTEST_LOG("cloak kept %s hit by %s\n", TClass->Name(), warhead->Name());
		}

		if (HealthRatio > Rule->ConditionYellow) {
			if (ParticleSystems[3] != NULL) {
				ParticleSystems[3]->Delete_Me();
			}
		} else {
			if (result == RESULT_HALF || result == RESULT_MAJOR) {
				DynamicVectorClass<ParticleSystemTypeClass const *> systems;
				systems.Set_Growth_Step(10);

				if (TClass->DamageSmokeParticleSystems.Count() > 0) {
					// DamageSmokeParticleSystems (Ares) replaces the Smoke systems of DamageParticleSystems.
					for (int index = TClass->DamageSmokeParticleSystems.Count() - 1; index >= 0; index--) {
						systems.Add(TClass->DamageSmokeParticleSystems[index]);
					}
				} else {
					for (int index = TClass->DamageParticleSystems.Count() - 1; index >= 0; index--) {
						if (TClass->DamageParticleSystems[index]->Behaves_Like() == PSYS_BEHAVIOR_SMOKE) {
							systems.Add(TClass->DamageParticleSystems[index]);
						}
					}
				}

				if (ParticleSystems[3] == NULL && systems.Count() > 0 && HeightAGL > -10) {
					Coord spawn = TClass->Particle_System_Offset();
					Set_Ref(this, ParticleSystems[3], new ParticleSystemClass(systems[Scen->RandomNumber(0, systems.Count() - 1)], Get_Coord() + spawn, NULL, this, COORD_NONE));
				}
			}
		}

		if (!negative) {
			AbstractClass * target = source;

			if (Is_Allowed_To_Retaliate(source, warhead)) {

				if (source == NULL) {
					if (warhead->IsVeinhole) {
						target = VeinholeMonsterClass::Get_Vein_Owner_At(Destination_Coord().As_Cell());
					} else {
						target = NULL;
					}
				}

				if (target != NULL) {
					int which = What_Weapon_Should_I_Use(target);
					// The weapon must reach the attacker with a clear line (TechnoClass::ReceiveDamage, 0x701900, IsCloseEnough).
					bool retaliate = Is_Close_Enough(target, which);
					if (!retaliate) {
						if (House->Is_Human_Player()) {
							retaliate = ((double)(int)Distance(target->Center_Coord()) <= ((double)TClass->SightRange + 0.5) * CELL_LEPTON);
						} else {
							// A team of the Improved Computer AI that is under way does not follow a flyer that is out of its reach.
							FootClass const * const member = As_FootClass();
							retaliate = !(member != NULL && member->Team != NULL && member->Team->IsMoving && House->Is_Improved_AI() && target == source && source->TClass->Is_Flyer());
						}
					}
					if (retaliate) {
						Override_Mission(MISSION_ATTACK, target, NULL);
					}
				}

				FootClass * foot = As_FootClass();
				if (foot != NULL) {
					if (TarCom == NULL && foot->NavCom == NULL && !warhead->Is_Scatter_Prevented()) {
						if (Rule->IsScatter || Has_Ability(ABILITY_SCATTER)) {
							Scatter(COORD_NONE, true, false);
						}
					}
				}

			} else {

				FootClass * foot = As_FootClass();
				if (foot != NULL) {
					if (Current_Mission_Control().IsScatter && !warhead->Is_Scatter_Prevented()) {
						if (!IsTethered) {
							if (!foot->Locomotion->Is_Moving() && TarCom == NULL && foot->NavCom == NULL && Fetch_RTTI() != RTTI_AIRCRAFT) {
								if (!House->Is_Human_Player() || Rule->IsScatter || Has_Ability(ABILITY_SCATTER)) {
									Scatter(COORD_NONE, true, false);
								}
							}
						}
					}
				}
			}
		}
	}
	return(result);
}


/// <summary>
/// Pays the destroyer's owner this object's bounty when the destroyer hunts bounty, this object
/// belonged to an enemy of a country that gives bounty, and the owner has a building from
/// BountyEnablers or the list is empty. A negative bounty is taken from the owner instead.
/// </summary>
void TechnoClass::Pay_Bounty(TechnoClass * source) const
{
	if (source == NULL || !source->TClass->IsBounty || source->House == NULL || House == NULL) {
		return;
	}
	if (source->House == House || source->House->Is_Ally(House) || !House->Class->IsGivesBounty) {
		return;
	}
	if (Rule->BountyEnablers.Count() > 0 && source->House->Count_Owned(source->House->BQuantity, Rule->BountyEnablers) == 0) {
		return;
	}

	int const rank = Veterancy.Rank();
	int const value = TClass->BountyValue[rank];
	if (value > 0) {
		source->House->Earn_Money(value);
	} else if (value < 0) {
		source->House->Spend_Money(-value);
	}

	bool const display = source->TClass->BountyDisplay < 0 ? Rule->IsBountyDisplay : source->TClass->BountyDisplay != 0;
	if (display && value != 0) {
		char text[32];
		snprintf(text, sizeof(text), "%c$%d", value > 0 ? '+' : '-', value > 0 ? value : -value);
		Add_Flying_Text(text, Center_Coord(), House_Display_Scheme(source->House));
	}
}


/***********************************************************************************************
 * TechnoClass::Record_The_Kill -- Records the death of this object.                           *
 *                                                                                             *
 *    This routine is used to record the death of this object. It will handle updating the     *
 *    owner house with the kill record as well as springing any trigger events associated with *
 *    this object's death.                                                                     *
 *                                                                                             *
 * INPUT:   source   -- Pointer to the source of this object's death (if there is a source).   *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/08/1995 JLB : Created.                                                                 *
 *   08/23/1995 JLB : Building loss is only counted if it received damage.                     *
 *=============================================================================================*/
void TechnoClass::Record_The_Kill(TechnoClass * source)
{
	int points = TClass->Cost_Of(House);
	TechnoClass const * const launcher = source != NULL && source->SpawnOwner != NULL ? source->SpawnOwner : source;

	if (AutoTest_Active() && AutoTest_Loss_Logging()) {
		AutoTest_Write_Line("loss %d %s cost %d at %d,%d by %d %s frame %d\n", House->HeapID, TClass->Name(), points, PositionCell.X, PositionCell.Y,
			source != NULL ? source->House->HeapID : -1, launcher != NULL ? launcher->TClass->Name() : "-", Frame);
	}
	if (House->AdvancedAI != nullptr && RTTI != RTTI_BUILDING) {
		House->AdvancedAI->Remember_Loss(*TClass, TClass->Raw_Cost());
		if (RTTI == RTTI_INFANTRY && static_cast<InfantryTypeClass const *>(TClass)->IsEngineer) {
			House->AdvancedAI->Remember_Engineer(TClass->Raw_Cost());
		}
	}
	if (source != NULL && source->House->AdvancedAI != nullptr && !source->House->Is_Ally(House)) {
		source->House->AdvancedAI->Remember_Kill(*launcher->TClass, TClass->Raw_Cost());
		if (RTTI != RTTI_BUILDING) {
			source->House->AdvancedAI->Remember_Enemy_Loss(*House, TClass->Raw_Cost());
		}
	}
	if (source != NULL && RTTI == RTTI_BUILDING) {
		House->Remember_Base_Loss(*(BuildingClass *)this, *source);
	}
	if (source != NULL) {
		Note_Phobos_Team_Kill(*source, *this);
	}

	/*
	**	Handle any trigger event associated with this object.
	*/
	if (RTTI != RTTI_UNIT) {
		Spring_Destroyed_By_House(source, NULL);
	}
	Spring_Kill_Events(source != NULL);

	// A victim of a DontScore=yes type gives its killer nothing, so none of the credit below applies.
	TechnoClass * const killer = TClass->IsDontScore ? NULL : source;

	if (killer != NULL) {
		// The victim's value is doubled when it was a veteran and tripled when elite; an ally is worth nothing.
		int const value = VeteranRules::Kill_Value(points, killer->House->Is_Ally(House), Veterancy.Is_Veteran(), Veterancy.Is_Elite());

		// The experience goes to the object that fired, or to the transport or launcher it fired through. A garrison gives it to the occupant whose turn is next, since each shot moves the turn on when it is placed.
		// The Ares Experience.* keys change who is credited and how much it counts.
		TechnoClass * credit = NULL;
		double credit_modifier = 1.0;
		TechnoClass * airstrike_caller = NULL;
		if (killer->RTTI == RTTI_AIRCRAFT) {
			TechnoClass * caller = static_cast<AircraftClass *>(killer)->Airstrike_Caller();
			if (caller != NULL && caller->TClass->IsExperienceFromAirstrike && caller->IsActive) {
				airstrike_caller = caller;
			}
		}
		if (airstrike_caller != NULL && airstrike_caller->TClass->IsTrainable) {
			credit = airstrike_caller;
			credit_modifier = airstrike_caller->TClass->ExperienceAirstrikeModifier;
		} else if (killer->IsInOpenToppedTransport && killer->Transporter != NULL && killer->Transporter->TClass->IsTrainable && killer->Transporter->TClass->IsExperienceFromPassengers) {
			credit = killer->Transporter;
			credit_modifier = credit->TClass->ExperiencePassengerModifier;
			// A transport that is elite already passes the experience to the soldier that made the kill.
			if (credit->TClass->IsExperiencePromotePassengers && credit->Veterancy.Is_Elite() && killer->TClass->IsTrainable) {
				credit = killer;
			}
		} else if (killer->TClass->IsTrainable) {
			credit = killer;
			if (killer->SpawnOwner != NULL) {
				credit_modifier = killer->SpawnOwner->TClass->ExperienceSpawnModifier;
			}
		} else if (killer->TClass->IsMissileSpawn) {
			if (killer->SpawnOwner != NULL && killer->SpawnOwner->TClass->IsTrainable) {
				credit = killer->SpawnOwner;
			}
		} else if (killer->RTTI == RTTI_BUILDING) {
			BuildingClass * building = static_cast<BuildingClass *>(killer);
			if (building->Can_Occupy_Fire() && building->FiringOccupantIndex >= 0 && building->FiringOccupantIndex < building->Occupants.Count()) {
				credit = building->Occupants[building->FiringOccupantIndex];
			}
		}
		if (credit != NULL) {
			// A mind-controlled killer earns the controller's MindControlVictimModifier of its normal share, and the controller earns
			// its MindControlSelfModifier of what the killer would have earned.
			TechnoClass * const controller = killer->MindControlledBy;
			if (controller != NULL && credit == killer) {
				credit_modifier *= controller->TClass->ExperienceMindControlVictimModifier;
				if (controller->TClass->IsTrainable && controller->TClass->ExperienceMindControlSelfModifier != 0.0) {
					controller->Veterancy.Made_A_Kill(credit->TClass->Cost_Of(House), value, controller->TClass->ExperienceMindControlSelfModifier);
				}
			}
			credit->Veterancy.Made_A_Kill(credit->TClass->Cost_Of(House), value, credit_modifier);

			// A spawned craft's kill also earns its spawner's owner a share (SpawnOwnerModifier).
			TechnoClass * const spawner = killer->SpawnOwner;
			if (spawner != NULL && !killer->TClass->IsMissileSpawn && spawner != credit && spawner->TClass->IsTrainable && spawner->TClass->ExperienceSpawnOwnerModifier != 0.0) {
				spawner->Veterancy.Made_A_Kill(spawner->TClass->Cost_Of(House), value, spawner->TClass->ExperienceSpawnOwnerModifier);
			}
		}

		House->WhoLastHurtMe = killer->Owner();

		Pay_Bounty(killer);

		/*
		**	Add up the score for killing this unit
		*/
		killer->House->PointTotal += value;
	}

	// A type with DontScore is not counted as lost either: gamemd's RegisterDestruction (0x702D40) returns before
	// it adds to the casualty counts that the Destroyed, Buildings and Units events read.
	if (!TClass->IsDontScore) {
		Count_The_Kill(killer != NULL ? killer->House : NULL);
	}

	/*
	**	Since we lost an object, we lose the associated points as well.
	*/
	//House->PointTotal -= points;
}


/// <summary>
/// Springs the trigger events that a death raises on this object (TechnoClass::RegisterDestruction,
/// 0x702D40, and TechnoClass::RegisterKill, 0x703230, begin the same way). The attacked and
/// discovered events and the destroyed event need someone to be credited with the death; the
/// destroyed-by-anything events do not. A vehicle raises its destroyed events from its own
/// Record_The_Kill, so this leaves them out for a vehicle.
/// </summary>
/// <param name="credited">Does an attacker or a house get the credit for the death?</param>
void TechnoClass::Spring_Kill_Events(bool credited)
{
	if (IsActive && Tag && credited) Tag->Spring(TEVENT_ATTACKED, this);

	if (IsActive && Tag && credited) Tag->Spring(TEVENT_DISCOVERED, this);

	if (IsActive && RTTI != RTTI_UNIT) {

		if (IsActive && Tag && credited) Tag->Spring(TEVENT_DESTROYED, this);

		if (IsActive && Tag) Tag->Spring(TEVENT_DESTROYED_ANY, this);

		if (IsActive && Tag) Tag->Spring(TEVENT_DESTROYED_ANY_X, this);
	}
}


/// <summary>
/// Offers Ares's Destroyed By House (85) to this object's tag when a trigger on it waits on that
/// event. It comes before the destroyed event (7), as Ares orders them.
/// </summary>
/// <param name="source">The object credited with the kill, or NULL.</param>
/// <param name="house">The house credited with the kill when no object is, or NULL.</param>
void TechnoClass::Spring_Destroyed_By_House(TechnoClass * source, HouseClass const * house)
{
	Spring_Tag_If_Waiting(*this, TEVENT_DESTROYED_BY_HOUSE, source, house);
}


/// <summary>
/// Adds the death of this object to the casualty counts of its own house and to the kill counts of
/// the house that destroyed it (the second half of TechnoClass::RegisterDestruction and
/// TechnoClass::RegisterKill). A structure that is Insignificant is not counted at all.
/// </summary>
/// <param name="killer_house">The house credited with the kill, or NULL for none.</param>
void TechnoClass::Count_The_Kill(HouseClass * killer_house)
{
	Leave_Crate(*this);

	int total_recorded = 0;

	// A type with DontScore adds nothing to the killer's counts.
	if (TClass->IsDontScore) {
		killer_house = NULL;
	}

	switch ((RTTIType)RTTI) {
		case RTTI_BUILDING:
			{
				if (!TClass->IsInsignificant) {
					if (((BuildingClass *)this)->WhoLastHurtMe != HOUSE_NONE) {
						House->BuildingsLost++;
						Watch_Note_Loss(*this);
					}

					if (killer_house != NULL) {
						if (Session.Type == GAME_INTERNET) {
							killer_house->DestroyedBuildings->Increment_Unit_Total(((BuildingClass*)this)->Class->HeapID);
						}
						killer_house->BuildingsKilled[HouseClass::Kill_Slot(Owner())]++;
						Watch_Note_Kill(killer_house, *this);
					}

					/*
					**	If the map is displaying the multiplayer player names & their
					** # of kills, tell it to redraw.
					*/
					if (Map.Is_Player_Names()) {
						Map.Redraw_Radar(false);
					}
				}
			}
			break;

		case RTTI_AIRCRAFT:
			if (killer_house != NULL && Session.Type == GAME_INTERNET) {
				killer_house->DestroyedAircraft->Increment_Unit_Total(((AircraftClass*)this)->Class->HeapID);
				total_recorded++;
			}
			//Fall through.....
		case RTTI_INFANTRY:
			if (killer_house != NULL && !total_recorded && Session.Type == GAME_INTERNET) {
				killer_house->DestroyedInfantry->Increment_Unit_Total(((InfantryClass*)this)->Class->HeapID);
				total_recorded++;
			}
			//Fall through.....
		case RTTI_UNIT:
			if (killer_house != NULL && !total_recorded && Session.Type == GAME_INTERNET) {
				killer_house->DestroyedUnits->Increment_Unit_Total(((UnitClass*)this)->Class->HeapID);
				total_recorded++;
			}


			House->UnitsLost++;
			if (killer_house != NULL) killer_house->UnitsKilled[HouseClass::Kill_Slot(Owner())]++;
			Watch_Note_Loss(*this);
			Watch_Note_Kill(killer_house, *this);

			/*
			**	If the map is displaying the multiplayer player names & their
			** # of kills, tell it to redraw.
			*/
			if (Map.Is_Player_Names()) {
				Map.Redraw_Radar(false);
			}
			break;

		default:
			break;
	}
}


/// <summary>
/// Records the death of this object as a kill by a house, with no attacker to credit (the
/// TechnoClass::RegisterKill override at 0x703230). The house gets the points for the object, none
/// if the object belonged to an ally of that house, and double or triple for a veteran or an elite.
/// It is remembered as the last house to hurt the object's house, and the kill is counted for it.
/// No object gains experience, and no bounty is paid. A vehicle does not raise its destroyed
/// events here, because those come from the vehicle's own Record_The_Kill.
/// </summary>
/// <param name="house">The house credited with the kill, or NULL for none.</param>
void TechnoClass::Record_The_Kill_By_House(HouseClass * house)
{
	int const points = TClass->Cost_Of(House);

	Spring_Destroyed_By_House(NULL, house);
	Spring_Kill_Events(house != NULL);

	if (house != NULL) {
		int const value = VeteranRules::Kill_Value(points, house->Is_Ally(House), Veterancy.Is_Veteran(), Veterancy.Is_Elite());

		House->WhoLastHurtMe = house->HeapID;
		house->PointTotal += value;
	}

	// Unlike an attacker's kill, the points above do not depend on DontScore; only the counts do.
	Count_The_Kill(TClass->IsDontScore ? NULL : house);
}


/***********************************************************************************************
 * TechnoClass::Nearby_Location -- Radiates outward looking for clear cell nearby.             *
 *                                                                                             *
 *    This routine is used to find a nearby location from center of this object. It can lean   *
 *    toward finding a location closest to an optional object.                                 *
 *                                                                                             *
 * INPUT:   object   -- Optional object that the finding algorithm will try to find a close    *
 *                      spot to.                                                               *
 *                                                                                             *
 * OUTPUT:  Returns with the cell that is closest to this object.                              *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/06/1995 JLB : Created.                                                                 *
 *   09/28/1995 JLB : Uses map scan function.                                                  *
 *=============================================================================================*/
Cell TechnoClass::Nearby_Location(TechnoClass const * techno) const
{
	SpeedType speed = TClass->Speed;
	if (speed == SPEED_WINGED) {
		speed = SPEED_TRACK;
	}

	Cell cell;
	if (techno != NULL) {
		cell = techno->Center_Coord().As_Cell();
	} else {
		cell = Center_Coord().As_Cell();
	}

	MZoneType mzone = TClass->MZone;
	int zone = mzone != MZONE_NONE ? Map.Get_Cell_Zone(cell, mzone, IsOnBridge) : -1;
	return(Map.Nearby_Location(cell, speed, zone, mzone, IsOnBridge));
}


/***********************************************************************************************
 * TechnoClass::Do_Uncloak -- Cause the stealth tank to uncloak.                               *
 *                                                                                             *
 *    This routine will start the stealth tank to uncloak.                                     *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/08/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
void TechnoClass::Do_Uncloak(bool silent)
{
	if (Cloak == CLOAKED || Cloak == CLOAKING) {
		Cloak = UNCLOAKING;
		CloakingDevice.Set_Stage(Cloaking_Stages() - 1);
		CloakingDevice.Set_Rate(TClass->CloakingSpeed);
		CloakingDevice.Set_Step(-1);
		if (!silent) {
			Play_Cloak_Sound(true);
			Play_Cloak_Anim(*this, true);
		}
	}
}


/// <summary>
/// Decloaks this object and keeps it from cloaking for that many frames, or for the delay it already has when that is longer.
/// </summary>
/// <param name="frames">The number of frames.</param>
void TechnoClass::Sonar_Reveal(int frames)
{
	if (Cloak == CLOAKED || Cloak == CLOAKING) {
		Do_Uncloak();
	}
	if ((int)CloakDelay < frames) {
		CloakDelay = frames;
	}
}


/// <summary>
/// The number of stages this object passes through as it cloaks and decloaks: the type's Cloakable.Stages
/// when that is above 0, else [General] CloakingStages.
/// </summary>
int TechnoClass::Cloaking_Stages(void) const
{
	return(TClass->CloakStages > 0 ? TClass->CloakStages : Rule->CloakingStages);
}


/// <summary>
/// Plays the sound of this object cloaking or decloaking at its position. The type's own sound wins, and
/// "none" on it is silent; otherwise a decloak uses [AudioVisual] DecloakSound when that is set, and both
/// fall back to [AudioVisual] CloakSound.
/// </summary>
void TechnoClass::Play_Cloak_Sound(bool decloaking) const
{
	VocType sound = Rule->CloakSound;
	if (decloaking) {
		if (TClass->IsDecloakSoundSet) {
			sound = TClass->DecloakSound;
		} else if (TClass->IsCloakSoundSet) {
			sound = TClass->CloakSound;
		} else if (Rule->IsDecloakSoundSet) {
			sound = Rule->DecloakSound;
		}
	} else if (TClass->IsCloakSoundSet) {
		sound = TClass->CloakSound;
	}
	Sound_Effect(sound, PositionCoord);
}


/***********************************************************************************************
 * TechnoClass::Do_Cloak -- Start the object into cloaking stage.                              *
 *                                                                                             *
 *    This routine will start the object into its cloaking state.                              *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/08/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
void TechnoClass::Do_Cloak(bool silent)
{
	if (Cloak == UNCLOAKED || Cloak == UNCLOAKING) {
		AnimClass::CloakingObject = this;
		Detach_All(false);
		AnimClass::CloakingObject = NULL;
		// The parasite inside is thrown out (FootClass::PointerExpired, 0x4D99B9).
		if (ParasiteEatingMe != NULL && ParasiteEatingMe->ParasiteImUsing && !Cloak_Keeps_Parasite(*this)) {
			ParasiteEatingMe->ParasiteImUsing->Victim_Removed();
		}
		Cloak = CLOAKING;
		CloakingDevice.Set_Stage(0);
		CloakingDevice.Set_Rate(TClass->CloakingSpeed);
		CloakingDevice.Set_Step(1);
		if (!silent) {
			Play_Cloak_Sound(false);
			Play_Cloak_Anim(*this, false);
		}
	}
}


/***********************************************************************************************
 * TechnoClass::Do_Shimmer -- Causes this object to shimmer if it is cloaked.                  *
 *                                                                                             *
 *    This routine is called when this object should shimmer. If the object is cloaked, then   *
 *    a shimmering effect (partial decloak) occurs. For objects that are not cloaked, no       *
 *    effect occurs.                                                                           *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/29/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
void TechnoClass::Do_Shimmer(void)
{
	Do_Uncloak();
}


/***********************************************************************************************
 * TechnoClass::Visual_Character -- Determine the visual character of the object.              *
 *                                                                                             *
 *    This routine will determine how this object should be drawn. Typically, this is the      *
 *    unmodified visible state, but cloaked objects have a different character.                *
 *                                                                                             *
 * INPUT:   raw   -- Should the check be based on the unmodified cloak condition of the        *
 *                   object? If false, then an object owned by the player will never become    *
 *                   completely invisible.                                                     *
 *                                                                                             *
 * OUTPUT:  Returns with the visual character to use when displaying this object.              *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/07/1995 JLB : Created.                                                                 *
 *   05/27/1996 JLB : Knows about invisible objects.                                           *
 *=============================================================================================*/
VisualType TechnoClass::Visual_Character(bool raw, HouseClass const * house) const
{
	// A raw answer is part of the match, so it depends on the house asked about and never on who sits at this machine.
	if (TClass->IsInvisible && (!raw || house != NULL)) {
		if (raw ? House == house : Is_Owned_By_View()) return(VISUAL_NORMAL);
		if (!Debug_Map) return(VISUAL_HIDDEN);
	}

	/*
	**	When uncloaked or in map editor mode, always draw the object normally.
	*/
	if (Cloak == UNCLOAKED || Debug_Map || RTTI == RTTI_BUILDING) return(VISUAL_NORMAL);

	/*
	**	A cloaked unit will not be visible at all unless it is owned
	**	by the player.
	*/
	if (Cloak == CLOAKED) {
		if (raw && house != NULL && Map[Get_Coord().As_Cell()].Is_Sensed(house)) return(VISUAL_SHADOWY);
		if (!raw && !MainWindow) return(VISUAL_SHADOWY);
		if (!raw && Is_Owned_By_View()) return(VISUAL_SHADOWY);
		if (!raw && Is_Sensed_By_Player()) return(VISUAL_SHADOWY);
		if (!raw && (Session.Type != GAME_NORMAL && House != NULL && PlayerPtr != NULL && View_House()->Shares_View_With(House) && House->Shares_View_With(View_House()))) return(VISUAL_SHADOWY);
		return(VISUAL_HIDDEN);
	}

	int stage = CloakingDevice.Fetch_Stage();
	if (stage <= 0) {
		return(VISUAL_NORMAL);
	}

	stage = double(stage) / Cloaking_Stages() * 256;

	if (stage < 0x0040) return(VISUAL_INDISTINCT);
	if (stage < 0x0080) return(VISUAL_DARKEN);
	if (stage < 0x00C0) return(VISUAL_SHADOWY);
	if (!raw && Is_Owned_By_View()) return(VISUAL_SHADOWY);
	if (stage < 0x00FF) return(VISUAL_RIPPLE);
	return(VISUAL_HIDDEN);
}


/// <summary>
/// Is this object under a bridge?
/// An object counts as under a bridge when its own cell is covered, or when it stands close
/// enough alongside one that the deck still passes over it. This routine feeds the draw
/// depth calculation, so that the object sorts beneath the deck. An object riding the
/// bridge itself never counts.
/// </summary>
/// <returns>bool; Is the object under a bridge?</returns>
bool TechnoClass::Is_Z_Fudge_Bridge(void) const
{
	Cell cell = Get_Cell();
	CellClass * cptr = &Map[cell];

	if (cptr != NULL && !IsOnBridge) {
		CellClass * south = &Map[Adjacent_Cell(cell, FACING_S)];
		CellClass * north = &Map[Adjacent_Cell(cell, FACING_N)];
		CellClass * east = &Map[Adjacent_Cell(cell, FACING_E)];
		CellClass * west = &Map[Adjacent_Cell(cell, FACING_W)];

		if (cptr->IsUnderBridge ||
			(south != NULL && south->IsUnderBridge && south->IsBridgeEastWest) ||
			(west != NULL && west->IsUnderBridge && !west->IsBridgeEastWest) ||
			(east != NULL && east->IsUnderBridge && !east->IsBridgeEastWest) ||
			(north != NULL && north->IsUnderBridge && north->IsBridgeEastWest)) {

			return(true);
		}
	}

	return(false);
}


/// <summary>
/// Was this object under a bridge?
/// This is the previous frame companion to Is_Z_Fudge_Bridge, and the bridge column depth
/// fudge consults the two together. An object riding the bridge itself never counts.
/// </summary>
/// <returns>bool; Was the object under a bridge?</returns>
bool TechnoClass::Was_Z_Fudge_Bridge(void) const
{
	Cell cell = Get_Cell();
	CellClass * cptr = &Map[cell];

	if (cptr != NULL && !IsOnBridge) {
		CellClass * south = &Map[Adjacent_Cell(cell, FACING_S)];
		CellClass * north = &Map[Adjacent_Cell(cell, FACING_N)];
		CellClass * east = &Map[Adjacent_Cell(cell, FACING_E)];
		CellClass * west = &Map[Adjacent_Cell(cell, FACING_W)];

		if (cptr->WasUnderBridge ||
			(south != NULL && south->WasUnderBridge && south->IsBridgeEastWest) ||
			(west != NULL && west->WasUnderBridge && !west->IsBridgeEastWest) ||
			(east != NULL && east->WasUnderBridge && !east->IsBridgeEastWest) ||
			(north != NULL && north->WasUnderBridge && north->IsBridgeEastWest)) {

			return(true);
		}
	}

	return(false);
}


/// <summary>
/// Determines how far a bridge column should bias this object's depth.
/// This routine feeds the draw depth calculation for an object that is, or has just been,
/// under a bridge, so that it sorts behind the support columns rather than in front of
/// them.
/// </summary>
/// <returns>Returns with the column fudge strength, or zero if no column is in the way.</returns>
int TechnoClass::Get_Z_Fudge_Column(void) const
{
	return(Get_Z_Fudge_Column(Is_Z_Fudge_Bridge()));
}


/// <summary>
/// Works out the column fudge for a caller that has already asked Is_Z_Fudge_Bridge.
/// </summary>
/// <param name="under_bridge">The result of Is_Z_Fudge_Bridge for this object.</param>
int TechnoClass::Get_Z_Fudge_Column(bool under_bridge) const
{
	Cell cell = Get_Cell();
	int fudge = 0;
	CellClass * cptr = &Map[cell];

	if (cptr != NULL && (under_bridge || Was_Z_Fudge_Bridge())) {
		CellClass * south = &Map[Adjacent_Cell(cell, FACING_S)];
		CellClass * east = &Map[Adjacent_Cell(cell, FACING_E)];
		CellClass * south_east = &Map[Adjacent_Cell(cell, FACING_SE)];

		if (south != NULL && east != NULL && south_east != NULL) {
			if (south->ITType != TILE_NONE && south->ITType != ISOTILE_NONE_LEGACY) {
				int tile = south->ITType - IsometricTileTypeClass::BridgeSet + 1;
				if (tile >= 7 && tile <= BRIDGE_COUNT) {
					fudge = 1;
				}
			}
			if (east->ITType != TILE_NONE && east->ITType != ISOTILE_NONE_LEGACY) {
				int tile = east->ITType - IsometricTileTypeClass::BridgeSet + 1;
				if (tile >= 7 && tile <= BRIDGE_COUNT) {
					fudge = 1;
				}
			}
			if (south_east->ITType != TILE_NONE && south_east->ITType != ISOTILE_NONE_LEGACY) {
				int tile = south_east->ITType - IsometricTileTypeClass::BridgeSet + 1;
				if (tile >= 7 && tile <= BRIDGE_COUNT) {
					fudge++;
				}
			}
		}
	}

	return(fudge);
}


/// <summary>
/// Determines whether a tunnel mouth should bias this object's depth.
/// This routine feeds the draw depth calculation, so that an object standing at a tunnel
/// entrance sorts behind the tunnel art instead of in front of it. An object riding a
/// bridge is never fudged this way.
/// </summary>
/// <returns>Returns with one when the tunnel fudge applies, otherwise zero.</returns>
int TechnoClass::Get_Z_Fudge_Tunnel(void) const
{
	int fudge = 0;
	Cell cell = PositionCell;

	if (!IsOnBridge) {
		CellClass * north = &Map[Adjacent_Cell(cell, DIR_N)];
		CellClass * west = &Map[Adjacent_Cell(cell, DIR_W)];
		Cell tuncell = CELL_NONE;
		CellClass * own = &Map[cell];

		if (north != NULL && west != NULL) {
			if (own->Has_Tunnel()) {
				tuncell = own->Fetch_CellID();
			} else if (north->Has_Tunnel()) {
				tuncell = north->Fetch_CellID();
			} else if (west->Has_Tunnel()) {
				tuncell = west->Fetch_CellID();
			}

			if (tuncell != CELL_NONE) {
				north = &Map[Adjacent_Cell(tuncell, DIR_N)];
				west = &Map[Adjacent_Cell(tuncell, DIR_W)];

				if (north != NULL && west != NULL) {
					north = &Map[Adjacent_Cell(north->Fetch_CellID(), DIR_N)];
					west = &Map[Adjacent_Cell(west->Fetch_CellID(), DIR_W)];

					if (north != NULL && west != NULL) {
						if (west->Has_Tunnel() || north->Has_Tunnel()) {
							fudge = 1;
						}
					}
				}
			}
		}
	}

	return(fudge);
}


/// <summary>
/// Determines how far a cliff should bias this object's depth.
/// This routine feeds the draw depth calculation, so that an object standing at the foot of
/// a cliff sorts behind it rather than through it. An object riding a bridge is never
/// fudged this way.
/// </summary>
/// <returns>Returns with the cliff fudge strength, or zero if no cliff is in the way.</returns>
int TechnoClass::Get_Z_Fudge_Cliff(void) const
{
	int fudge = 0;
	Cell cell = Get_Cell();
	CellClass * cptr = &Map[cell];

	if (!IsOnBridge) {
		CellClass * south_east = &Map[Adjacent_Cell(Get_Cell(), FACING_SE)];
		if (south_east != NULL) {
			if (south_east->Height - cptr->Height >= 4) {
				fudge = 2;
			}
			south_east = &Map[Adjacent_Cell(south_east->Fetch_CellID(), FACING_SE)];
			if (south_east != NULL) {
				if (south_east->Height - cptr->Height >= 4) {
					fudge = 1;
				}
			}
		}
	}

	return(fudge);
}


// The object whose draw a ZAdjustOnceScope is open for, and the adjustment it has worked out so far.
static TechnoClass const * ZAdjustOnceObject = NULL;
static bool ZAdjustOnceKnown = false;
static int ZAdjustOnceValue = 0;

ZAdjustOnceScope::ZAdjustOnceScope(TechnoClass const * object) :
	OuterObject(ZAdjustOnceObject),
	OuterKnown(ZAdjustOnceKnown),
	OuterValue(ZAdjustOnceValue)
{
	ZAdjustOnceObject = object;
	ZAdjustOnceKnown = false;
}

ZAdjustOnceScope::~ZAdjustOnceScope()
{
	ZAdjustOnceObject = OuterObject;
	ZAdjustOnceKnown = OuterKnown;
	ZAdjustOnceValue = OuterValue;
}


/// <summary>
/// Fetches the depth adjustment for a blit of this object's drawing.
/// Inside a ZAdjustOnceScope for this object, the first call works the value out and the others
/// repeat it. Anywhere else it is Get_Z_Adjust.
/// </summary>
int TechnoClass::Draw_Z_Adjust(void) const
{
	if (ZAdjustOnceObject != this) {
		return(Get_Z_Adjust());
	}
	if (!ZAdjustOnceKnown) {
		ZAdjustOnceValue = Get_Z_Adjust();
		ZAdjustOnceKnown = true;
	}
	return(ZAdjustOnceValue);
}


/// <summary>
/// Fetches this object's draw depth adjustment.
/// This routine biases the object's depth so that it sorts sensibly against whatever it is
/// standing on or next to -- a harvester backed into a refinery, a vehicle on or beside a
/// ramp, a rock or a tall tile in the way. FootClass::Get_Z_Adjust combines this with the
/// locomotor's own bias and with any bridge, tunnel or cliff fudge that applies.
/// </summary>
/// <returns>Returns with the amount to bias this object's depth by when it is drawn.</returns>
int TechnoClass::Get_Z_Adjust(void) const
{
	static int _techno_zadj_ramp1 = -1;
	static int _techno_zadj_ramp2 = -1;
	static int _techno_zadj_rock = 3;

	CellClass *cptrs[3];
	int width;
	int height;

	int z = -TacticalMap->Z_Lepton_To_Pixel(Get_Height());
	int zadjust2 = z;
	int zadjust = z;
	Cell cell = PositionCell;
	CellClass *cptr = &Map[cell];
	UnitClass *unit = (UnitClass *)this;

	if (unit->RTTI == RTTI_UNIT) {
		if (unit->IsTethered) {
			BuildingClass *building = (BuildingClass *)unit->Contact_With_Whom();
			if (building->RTTI == RTTI_BUILDING && building->Mission == MISSION_UNLOAD) {
				return(zadjust2 - 3);
			}
		}
		if (unit->Class->IsToHarvest) {
			BuildingClass *building = Get_Cell_Ptr()->Cell_Building();
			if (building != NULL && building->Class->IsRefinery) {
				return(zadjust2 - 14);
			}
		}
	}

	if (cptr->Ramp) {
		CellClass *cell_s = &Map[Adjacent_Cell(cell, FACING_S)];
		CellClass *cell_e = &Map[Adjacent_Cell(cell, FACING_E)];
		CellClass *cell_se = &Map[Adjacent_Cell(cell, FACING_SE)];

		if (cell_s != NULL && cell_e != NULL && cell_se != NULL) {

			if (cell_s->Overlay != OVERLAY_NONE) {
				if (OverlayTypes[cell_s->Overlay]->IsARock) {
					return(_techno_zadj_rock + zadjust2 - 1);
				}
			}
			else if (cell_e->Overlay != OVERLAY_NONE) {
				if (OverlayTypes[cell_e->Overlay]->IsARock) {
					return(_techno_zadj_rock + zadjust2 - 1);
				}
			}
			else if (cell_se->Overlay != OVERLAY_NONE) {
				if (OverlayTypes[cell_se->Overlay]->IsARock) {
					return(_techno_zadj_rock + zadjust2 - 1);
				}
			}
		}
	}

	FacingType const facing = PrimaryFacing.Current().As_Dir8();
	CellClass *ahead_right = &Map[Adjacent_Cell(cell, Facing_Add(facing, FACING_45))];
	CellClass *ahead_left = &Map[Adjacent_Cell(cell, Facing_Sub(facing, FACING_45))];

	CellClass *ahead = &Map[Adjacent_Cell(cell, Facing_Add(facing, FACING_0))];
	CellClass *behind = &Map[Adjacent_Cell(cell, Facing_Sub(facing, FACING_180))];

	CellClass *behind_right = &Map[Adjacent_Cell(cell, Facing_Add(facing, FACING_135))];
	CellClass *behind_left = &Map[Adjacent_Cell(cell, Facing_Sub(facing, FACING_135))];

	if (ahead_right != NULL && ahead_left != NULL && ahead != NULL) {

		if (ahead_right->Ramp == 0 && ahead_left->Ramp == 0 && ahead->Ramp == 0) {

			if (behind != NULL && behind_right != NULL && behind_left != NULL) {

				if (behind->Ramp == 0 && behind_right->Ramp == 0 && behind_left->Ramp == 0) {

					if ( cptr->Ramp )
					{
						return(zadjust + _techno_zadj_ramp1);
					}

					if (facing == FACING_W || facing == FACING_N) {
						cptrs[0] = behind;
						cptrs[1] = behind_right;
						cptrs[2] = behind_left;
					}
					else if (facing == FACING_S || facing == FACING_E) {
						cptrs[0] = ahead_right;
						cptrs[1] = ahead_left;
						cptrs[2] = ahead;
					} else {
						return(zadjust - 1);
					}

					if (!cptr->IsOvershadowed) {
						for (int i = 0; i < ARRAY_SIZE(cptrs); i++) {
							if (cptrs[i]->IsOvershadowed) {
								return(zadjust - 1);
							}
						}

						for (int j = 0; j < ARRAY_SIZE(cptrs); j++) {
							IsometricTileType ittype = cptrs[j]->ITType;

							int subtile;
							IsometricTileTypeClass *iptr;

							if (ittype == ISOTILE_NONE || ittype == ISOTILE_NONE_LEGACY) {
								subtile = 0;
								iptr = IsometricTileTypes[TILE_CLEAR];
							} else {
								iptr = IsometricTileTypes[ittype];
								subtile = cptrs[j]->SubTile;
							}

							iptr->Get_Tile_Pixel_Dimensions(subtile, width, height);
							if (height > 36) {
								return(zadjust - 2);
							}
						}
					}
					//return zadjust - 1;
				} else {
					return(_techno_zadj_ramp2 + zadjust);
				}
			}
		} else {
			return(_techno_zadj_ramp2 + zadjust);
		}
	}

	return(zadjust - 1);

	#if 0
	index = 0;
	for ( i = cptrs; ; ++i )
	{
		ittype = (*i)->ITType;
		if ( ittype == ISOTILE_NONE || ittype == TILE_UNKNOWN_BRIDGE_INDEX )
		{
			subtile = 0;
			iptr = IsometricTileTypes.Vector[TILE_CLEAR];
		}
		else
		{
			iptr = IsometricTileTypes.Vector[ittype];
			subtile = (*i)->SubTile;
		}
		IsometricTileTypeClass::Get_Tile_Pixel_Dimensions(iptr, subtile, &width, &height);
		if ( height > 36 )
		{
			break;
		}
		if ( ++index >= 3 )
		{
			return(zadjust - 1);
		}
	}
	#endif
	return(zadjust - 2);
}


/// <summary>
/// Gives the shape flags a visual character draws a shape with: a cloaked object is drawn see-through.
/// Both ways of drawing an object's shape take it, from the object and from its render item.
/// </summary>
/// <param name="cloak_staged">Is the cloaking device partway through its stages?</param>
/// <returns>bool; False when the visual character hides the object and nothing is drawn.</returns>
bool TechnoClass::Visual_Shape_Flags(VisualType visual, bool cloak_staged, ShapeFlags_Type & flags)
{
	bool visible = false;
	bool shadowy = true;
	switch (visual) {
		case VISUAL_DARKEN:
		case VISUAL_SHADOWY:
			visible = true;
			shadowy = false;
			break;

		case VISUAL_HIDDEN:
			return(false);

		case VISUAL_RIPPLE:
			visible = true;
			if (cloak_staged) {
				shadowy = false;
			}
			break;

		case VISUAL_INDISTINCT:
			visible = true;
			break;
	}
	if (visible) {
		flags = ShapeFlags_Type(flags|(shadowy ? SHAPE_TRANSLUCENT25 : SHAPE_TRANSLUCENT50));
	}
	return(true);
}


/// <summary>
/// Draws a shape and, for the visual characters that have one, its shadow from the second half of the shape file.
/// Techno_Draw_Object and the draw from a render item end in it, once they have worked out the flags, drawer,
/// depth and brightness.
/// </summary>
/// <param name="flags">The flags of the body, as the end of Techno_Draw_Object has them.</param>
/// <param name="shadow">May the shadow be drawn? An indistinct object draws it as the rules allow, whatever this says.</param>
/// <param name="height">The object's height, which lowers the shadow's depth.</param>
void TechnoClass::Draw_Shape_And_Shadow(VisualType visual, ConvertClass & converter, ShapeSet const * shapefile, int shapenum, Point2D drawpoint, Rect const & rect, ShapeFlags_Type flags, int zadjust, ZGradientType zgrad, int brightness, ShapeSet const * zshapefile, int zshapenum, Point2D zoff, bool shadow, int height, bool in_transport)
{
	switch (visual) {
		case VISUAL_NORMAL:
			Draw_Shape(*LogicalSurface, converter, shapefile, shapenum, drawpoint, rect, ShapeFlags_Type(flags|SHAPE_CENTER|SHAPE_WIN_REL), NULL, zadjust - 2, zgrad, brightness, zshapefile, zshapenum, zoff);
			if (shadow) {
				zadjust = -2 - TacticalMap->Z_Lepton_To_Pixel(height);
				if (in_transport) {
					drawpoint.Y -= 14;
				}
				Draw_Shape(*LogicalSurface, converter, shapefile, shapenum + shapefile->Get_Count() / 2, drawpoint, rect, ShapeFlags_Type(flags|SHAPE_DARKEN|SHAPE_CENTER|SHAPE_WIN_REL), NULL, zadjust - 2);
			}
			break;

		case VISUAL_INDISTINCT:
			Draw_Shape(*LogicalSurface, converter, shapefile, shapenum, drawpoint, rect, ShapeFlags_Type(flags|SHAPE_CENTER|SHAPE_WIN_REL), NULL, zadjust - 2, zgrad, brightness, zshapefile, zshapenum, zoff);
			if (DrawShapeShadows) {
				zadjust = -2 - TacticalMap->Z_Lepton_To_Pixel(height);
				flags = ShapeFlags_Type(flags & ~SHAPE_TRANSLUCENT75);
				if (in_transport) {
					drawpoint.Y -= 14;
				}
				Draw_Shape(*LogicalSurface, converter, shapefile, shapenum + shapefile->Get_Count() / 2, drawpoint, rect, ShapeFlags_Type(flags|SHAPE_DARKEN|SHAPE_CENTER|SHAPE_WIN_REL), NULL, zadjust - 2);
			}
			break;

		case VISUAL_DARKEN:
		case VISUAL_RIPPLE:
		case VISUAL_SHADOWY:
			Draw_Shape(*LogicalSurface, converter, shapefile, shapenum, drawpoint, rect, ShapeFlags_Type(flags|SHAPE_CENTER|SHAPE_WIN_REL), NULL, zadjust - 2, zgrad, brightness, zshapefile, zshapenum, zoff);
			break;
	}
}


ConvertClass * TechnoClass::Shape_Drawer(void) const
{
	if (Is_Shown_In_Disguise()) {
		return(Effect_Converter(ColorSchemes[House_Display_Scheme(DisguiseHouse)]));
	}
	return(Effect_Converter(ColorSchemes[House_Display_Scheme(House)]));
}


int TechnoClass::Drawn_Brightness(int brightness) const
{
	return(Phobos_Tinted_Brightness(this, Apparent_Brightness(brightness)));
}


/***********************************************************************************************
 * TechnoClass::Techno_Draw_Object -- General purpose draw object routine.                     *
 *                                                                                             *
 *    This routine is used to draw the object. It will handle any remapping or cloaking        *
 *    effects required. This logic is isolated here since all techno object share the same     *
 *    render logic when it comes to remapping and cloaking.                                    *
 *                                                                                             *
 * INPUT:   shapefile   -- Pointer to the shape file that the shape will be drawn from.        *
 *                                                                                             *
 *          shapenum    -- The shape number of the object in the file to use.                  *
 *                                                                                             *
 *          x,y         -- Center pixel coordinate to use for rendering this object.           *
 *                                                                                             *
 *          window      -- The clipping window to use when rendering.                          *
 *                                                                                             *
 *          rotation    -- The rotation of the object.                                         *
 *                                                                                             *
 *          scale       -- The scaling factor to use (24.8 fixed point).                       *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/08/1995 JLB : Created.                                                                 *
 *   01/11/1996 JLB : Added rotation and scaling.                                              *
 *=============================================================================================*/
void TechnoClass::Techno_Draw_Object(ShapeSet const * shapefile, int shapenum, Point2D const & xdrawpoint, Rect const & rect, Dir256 rotation, int scale, int xzadjust, ZGradientType zgrad, bool zwrite, int brightness, ShapeSet const * zshapefile, int zshapenum, Point2D zoff, ShapeFlags_Type negflags) const
{
	if (shapefile != NULL) {
		bool shadow = DrawShapeShadows;
		VisualType visual = Visual_Character();

		ShapeFlags_Type flags = SHAPE_NORMAL;
		if (negflags == SHAPE_NORMAL && !Visual_Shape_Flags(visual, CloakingDevice.Fetch_Stage() != 0, flags)) {
			return;
		}

		// Warping out or in draws the object half see-through, as the shape draw (gamemd 0x705E00) does.
		// A turret composite is blitted without it here; UnitClass::Unit_Blit_Voxel applies it on the screen.
		bool const composited = RTTI == RTTI_UNIT && ((UnitClass const *)this)->IsCompositingToEightBitSurface;
		if (Is_Warp_Fading() && !composited) {
			flags = ShapeFlags_Type(flags|SHAPE_TRANSLUCENT50);
		}

		ConvertClass * converter;
		if (RTTI == RTTI_BUILDING && ((BuildingClass *)this)->Class->IsTerrainPalette) {
			CellClass * cptr = &Map[Center_Coord().As_Cell()];
			converter = cptr->Drawer;
			if (converter == NULL) {
				cptr->Init_Drawer();
				converter = cptr->Drawer;
				if (converter == NULL) return;
			}
			brightness = cptr->TileBrightness;
		} else {
			if (RTTI == RTTI_UNIT && ((UnitClass const *)this)->IsCompositingToEightBitSurface) {
				converter = EightBitDrawer;
			} else if (RTTI == RTTI_BUILDING && Palette_Converter() != NULL) {
				// TechnoClass::GetDrawer (0x705D70) answers with the type's Palette= before anything else.
				converter = Palette_Converter();
			} else {
				converter = Shape_Drawer();
			}
		}

		Point2D drawpoint = xdrawpoint;
		int zadjust = xzadjust;

		switch ((RTTIType)RTTI) {
			case RTTI_UNIT:
				if (((UnitClass *)this)->Class->IsSmallVisceroid || ((UnitClass *)this)->Class->IsLargeVisceroid) {
					shadow = false;
				}
				if (HeightAGL == 0) {
					zadjust += Get_Z_Adjust();
				} else {
					zadjust -= TacticalMap->Z_Lepton_To_Pixel(Height);
				}
				break;

			case RTTI_AIRCRAFT:
				drawpoint.Y -= TacticalMap->Z_Lepton_To_Pixel(Height);
				zadjust -= TacticalMap->Z_Lepton_To_Pixel(Height);
				break;

			case RTTI_INFANTRY:
				if (HeightAGL == 0) {
					zadjust += Get_Z_Adjust();
				} else {
					zadjust -= TacticalMap->Z_Lepton_To_Pixel(Height);
					shadow = false;
				}
				break;
		}

		/*
		**	If they're viewing a spy, and the spy belongs to some other house,
		**	make it look like an infantryman from our house
		*/
		if (RTTI == RTTI_INFANTRY) {
			if (!IsOwnedByPlayer) {
				if (((InfantryClass *)this)->Class->IsDisguised) {
					converter = ColorSchemes[House_Display_Scheme(PlayerPtr)]->Converter;
				}
			}
		}

		if (RTTI == RTTI_BUILDING) {
			converter = ((BuildingClass const *)this)->Tinted_Converter(converter);
		}

		if (zgrad != ZGRAD_NONE) flags = ShapeFlags_Type(flags|SHAPE_ZGRAD);
		if (zwrite) flags = ShapeFlags_Type(flags|SHAPE_ZWRITE);
		flags = ShapeFlags_Type(flags|SHAPE_ALPHA);

		if (RTTI == RTTI_UNIT && ((UnitClass const *)this)->IsCompositingToEightBitSurface) {
			flags = ShapeFlags_Type(flags|SHAPE_NOTRANS);
			shadow = false;
		}

		flags = ShapeFlags_Type(flags & ~negflags);

		if (RTTI == RTTI_UNIT && ((UnitClass const *)this)->IsCompositingToEightBitSurface) {
			Rect shaperect = shapefile->Get_Rect(shapenum);
			Rect drawrect;
			drawrect.X = shaperect.X + drawpoint.X - shapefile->Get_Width() / 2;
			drawrect.Y = shaperect.Y + drawpoint.Y - shapefile->Get_Height() / 2;
			drawrect.Width = shaperect.Width;
			drawrect.Height = shaperect.Height;
			UnitCompositeDirtyRect = Union(UnitCompositeDirtyRect, drawrect);
		}

		brightness = Drawn_Brightness(brightness);

		Draw_Shape_And_Shadow(visual, *converter, shapefile, shapenum, drawpoint, rect, flags, zadjust, zgrad, brightness, zshapefile, zshapenum, zoff, shadow, Height, IsInTransport);
	}
}


namespace
{

// How the picture of a voxel body is lit, for the key under which it is kept.
GpuVoxelPrepKind Voxel_Body_Prep(void)
{
	return(Rule->PhobosGeneral.IsVoxelLightFixed ? GPU_VOXEL_PREP_BODY_FIXED : Rule->VoxelSpecularFromView ? GPU_VOXEL_PREP_BODY_FROM_VIEW : GPU_VOXEL_PREP_BODY);
}


// Lights and places the layers of a voxel body for VoxelDrawSystem::Render.
void Prepare_Voxel_Body(VoxelDataStruct const & voxeldata, Matrix3D const & matrix, int frame)
{
	VoxelLibrary * const voxlib = voxeldata.VoxLib;
	MotionLibrary * const motlib = voxeldata.MotLib;
	Matrix3D const viewer_matrix = Rule->VoxelSpecularFromView ? Get_Isometric_View_Matrix() : matrix;
	VoxelDrawSystem::Precalculate_Light(voxlib, 0, 0, matrix, viewer_matrix, VoxelLightSource, (float)Rule->VoxelSpecularStrength, (float)Rule->VoxelShadeScale,
		Vector3(0, 0, Rule->PhobosGeneral.IsVoxelLightFixed ? 0 : 1));
	VoxelDrawSystem::Reset();

	Matrix3D layer_matrix = matrix;
	for (unsigned layer = 0; layer < voxlib->Get_Layer_Count(); layer++) {
		if (motlib != NULL) {
			layer_matrix = matrix * motlib->Get_Layer_Matrix(layer, frame);
		}
		VoxelDrawSystem::Prep_For_Object(voxlib, layer, 0, VoxelCameraMatrix * layer_matrix);
	}
}


// A picture of a body that is drawn without a cache key, found by every input of its rendering. The picture lives in ExactVoxelBuffer.
struct ExactVoxelPicture
{
	GpuVoxelPrepKey Key;
	// NULL until the same inputs are drawn a second time, so a turning body leaves no pictures behind.
	StaticBufferClass::Entry * Entry;
};

std::size_t const EXACT_VOXEL_PICTURE_LIMIT = 4096;

std::unordered_map<std::uint64_t, ExactVoxelPicture> ExactVoxelPictures;
// Apart from VoxelStaticBuffer: a keyed picture is the first one rendered under its key, so what else fills that buffer
// would decide when it is rendered afresh and what the vehicle looks like.
StaticBufferClass ExactVoxelBuffer(32000000);
unsigned ExactVoxelPicturesGeneration = 0;

bool IsExactVoxelChecked = Environment_Is_Set("OPENYR_EXACT_VOXEL_CHECK");
int ExactVoxelHits = 0;
int ExactVoxelDifferences = 0;

void Clear_Exact_Voxel_Pictures(void)
{
	ExactVoxelPictures.clear();
	ExactVoxelBuffer.Reset();
}

// Renders the body again and compares it with the picture kept for the same inputs.
void Check_Exact_Voxel_Picture(StaticBufferClass::Entry const & kept, VoxelDataStruct const & voxeldata, Matrix3D const & matrix, int frame)
{
	static StaticBufferClass fresh_buffer(VOXEL_BITMAP_WIDTH * VOXEL_BITMAP_HEIGHT * 2);
	fresh_buffer.Reset();
	Prepare_Voxel_Body(voxeldata, matrix, frame);
	StaticBufferClass::Entry const * const fresh = fresh_buffer.Add(*VoxelDrawSystem::Get_Surface(), VoxelDrawSystem::Render());
	std::size_t const length = fresh != NULL ? fresh_buffer.Used() - sizeof(StaticBufferClass::Entry) : 0;
	bool const same = fresh != NULL && fresh->X == kept.X && fresh->Y == kept.Y && fresh->Width == kept.Width && fresh->Height == kept.Height
		&& (length == 0 || (ExactVoxelBuffer.Contains(kept.Data + length - 1) && std::memcmp(fresh->Data, kept.Data, length) == 0));
	if (!same) {
		ExactVoxelDifferences++;
		DebugString("EXACT VOXEL CHECK DIFFERENCE frame %d\n", Frame);
	}
}

// Returns the record of key, or NULL when key was not drawn since the pictures were last discarded; such a key is noted.
ExactVoxelPicture * Find_Or_Note_Exact_Voxel_Picture(GpuVoxelPrepKey const & key)
{
	if (ExactVoxelPicturesGeneration != ObjectTypeClass::VoxelIndexGeneration) {
		Clear_Exact_Voxel_Pictures();
		ExactVoxelPicturesGeneration = ObjectTypeClass::VoxelIndexGeneration;
	}
	std::uint64_t const hash = GpuDraw_Prep_Key_Hash(key);
	auto const found = ExactVoxelPictures.find(hash);
	if (found != ExactVoxelPictures.end()) {
		if (std::memcmp(&found->second.Key, &key, sizeof(key)) == 0) {
			return(&found->second);
		}
		// Two keys with one hash share the record; the earlier picture stays in the buffer unused.
		found->second = ExactVoxelPicture{ key, NULL };
		return(NULL);
	}
	if (ExactVoxelPictures.size() >= EXACT_VOXEL_PICTURE_LIMIT) {
		std::erase_if(ExactVoxelPictures, [](auto const & item) { return(item.second.Entry == NULL); });
		if (ExactVoxelPictures.size() >= EXACT_VOXEL_PICTURE_LIMIT) {
			Clear_Exact_Voxel_Pictures();
		}
	}
	ExactVoxelPictures[hash] = ExactVoxelPicture{ key, NULL };
	return(NULL);
}

}


void Exact_Voxel_Check_Set(bool on)
{
	IsExactVoxelChecked = on;
}


ExactVoxelStats Exact_Voxel_Stats(void)
{
	int kept = 0;
	if (ExactVoxelPicturesGeneration == ObjectTypeClass::VoxelIndexGeneration) {
		for (auto const & item : ExactVoxelPictures) {
			kept += item.second.Entry != NULL ? 1 : 0;
		}
	}
	return(ExactVoxelStats{ kept, ExactVoxelHits, ExactVoxelDifferences });
}


/// <summary>
/// Draws this object's voxel image.
/// This routine picks the shape flags that suit the object's current visual character --
/// a cloaked object ripples, a shrouded one fades -- and then draws from the voxel index
/// cache when the caller offers a key, rendering and caching the image if it is not there
/// yet. An object that is hidden outright draws nothing.
/// </summary>
/// <param name="voxeldata">The voxel and motion libraries to render from.</param>
/// <param name="key">The cache slot to draw from, or -1 to render without caching.</param>
/// <param name="cache">The voxel index cache to look the image up in and store it back to.</param>
/// <param name="negflags">Shape flags to suppress. Pass SHAPE_NORMAL to let the visual
/// character choose the flags.</param>
void TechnoClass::Draw_Voxel(VoxelDataStruct const & voxeldata, int frame, int key, VoxelIndexClass * cache, Rect const & xcliprect, Point2D const & point, Matrix3D const & matrix, int brightness, ShapeFlags_Type negflags) const
{
	// TechnoClass::DrawVoxel (0x706640) renders without the cache for a type with DisableVoxelCache=yes.
	if (key != -1 && (cache == NULL || TClass->IsDisableVoxelCache)) {
		key = -1;
	}

	PerfScope voxel_scope(PERF_DRAW_VOXELS);
	Perf_Count(PERF_COUNT_VOXELS);

	ShapeFlags_Type flags = SHAPE_ZGRAD;
	if (negflags == SHAPE_NORMAL) {
		bool visible = false;
		bool shadowy = true;
		bool predator = false;
		switch (Visual_Character()) {
			case VISUAL_RIPPLE:
				{
					int stage = CloakingDevice.Fetch_Stage();
					visible = true;
					predator = true;
					if (stage == 0) {
						flags = ShapeFlags_Type(SHAPE_TRANSLUCENT25|SHAPE_PREDATOR|SHAPE_ZGRAD);
					} else if (stage == 1) {
						flags = ShapeFlags_Type(SHAPE_TRANSLUCENT50|SHAPE_PREDATOR|SHAPE_ZGRAD);
					} else {
						flags = ShapeFlags_Type(SHAPE_TRANSLUCENT50|SHAPE_PREDATOR|SHAPE_ZGRAD);
					}
				}
				break;

			case VISUAL_INDISTINCT:
				visible = true;
				break;

			case VISUAL_DARKEN:
			case VISUAL_SHADOWY:
				visible = true;
				shadowy = false;
				break;

			case VISUAL_HIDDEN:
				return;
		}
		if (visible) {
			if (predator) {
			} else {
				if (shadowy) {
					flags = ShapeFlags_Type(SHAPE_TRANSLUCENT25|SHAPE_ZGRAD);
				} else {
					flags = ShapeFlags_Type(SHAPE_TRANSLUCENT50|SHAPE_ZGRAD);
				}
			}
		}
	}

	// Warping out or in draws the voxel half see-through, as TechnoClass::Draw_Voxel (0x706640) does.
	// A turret composite is blitted without it here; UnitClass::Unit_Blit_Voxel applies it on the screen.
	bool const composited_voxel = RTTI == RTTI_UNIT && ((UnitClass const *)this)->IsCompositingToEightBitSurface;
	if (Is_Warp_Fading() && !composited_voxel) {
		flags = ShapeFlags_Type(flags|SHAPE_TRANSLUCENT50);
	}
	flags = ShapeFlags_Type(~negflags & (flags|SHAPE_ALPHA));

	Rect cliprect = xcliprect;

	// A turret or barrel part (negflags has SHAPE_NOTRANS) is composed without it, cached or not.
	if (RTTI == RTTI_UNIT && ((UnitClass const *)this)->IsCompositingToEightBitSurface && key != -1 && !(negflags & SHAPE_NOTRANS)) {
		flags = ShapeFlags_Type(flags|SHAPE_NOTRANS);
	}

	brightness = Phobos_Tinted_Brightness(this, Apparent_Brightness(brightness));

	/*
	 * An airborne object, such as an aircraft or a flying Kirov, records the area its body covers so
	 * that the click search can pick it by its body. Only the body draw counts; the shadow is drawn
	 * by its own routine.
	 */
	auto const note_body = [this, negflags](Rect const & area) {
		if (negflags == SHAPE_NORMAL && In_Air()) {
			TacticalMap->Note_Selectable_Body(this, area);
		}
	};

	// The GPU draws the voxels afresh each pass, so a cached picture has nothing to offer it.
	if (GpuDraw_Voxels_Wanted()) {
		key = -1;
	}

	if (key != -1) {
		StaticBufferClass::Entry * entry = (*cache)[key];
		// A draw between game frames reads the facing part way between two game frames, so it is counted apart.
		bool const smoothed = RenderBlend < 1.0;
		if (entry != NULL) {
			Perf_Count(smoothed ? PERF_COUNT_VOXEL_SMOOTH_HIT : PERF_COUNT_VOXEL_HIT);
			Techno_Blit_Voxel(*entry, point, cliprect, flags, brightness);
			note_body(Rect(point.X + entry->X, point.Y + entry->Y, entry->Width, entry->Height));
			return;
		}
		Perf_Count(smoothed ? PERF_COUNT_VOXEL_SMOOTH_MISS : PERF_COUNT_VOXEL_MISS);
	}

	/*
	 * TechnoClass::DrawVoxel (0x706640) renders a body without a key on every draw: a type with
	 * DisableVoxelCache=yes, a body at an angle no key names, a turret with a frame of its own. A picture
	 * rendered from the same libraries, frame, matrix and light holds the same pixels, so it is kept from the
	 * second draw with those inputs. A sinking body is clipped by the render path and is rendered as before.
	 */
	ExactVoxelPicture * exact = NULL;
	bool const exact_wanted = key == -1 && UseVoxelCache && !GpuDraw_Voxels_Wanted()
		&& !IsSinking && SinkingYOffset <= 0 && voxeldata.VoxLib != NULL;
	if (exact_wanted) {
		GpuVoxelPrepKey const exact_key = GpuDraw_Prep_Key(*voxeldata.VoxLib, voxeldata.MotLib, frame, matrix, VoxelLightSource, (float)Rule->VoxelSpecularStrength,
			(float)Rule->VoxelShadeScale, Voxel_Body_Prep());
		exact = Find_Or_Note_Exact_Voxel_Picture(exact_key);
		if (exact != NULL && exact->Entry != NULL) {
			Perf_Count(PERF_COUNT_VOXEL_HIT);
			ExactVoxelHits++;
			if (IsExactVoxelChecked) {
				Check_Exact_Voxel_Picture(*exact->Entry, voxeldata, matrix, frame);
			}
			Techno_Blit_Voxel(*exact->Entry, point, cliprect, flags, brightness);
			note_body(Rect(point.X + exact->Entry->X, point.Y + exact->Entry->Y, exact->Entry->Width, exact->Entry->Height));
			return;
		}
	}
	if (key == -1) {
		Perf_Count(PERF_COUNT_VOXEL_UNCACHED);
	}

	SurfaceRegion region = Techno_Render_Voxel_Object(voxeldata, matrix, point, cliprect, frame, flags, brightness);
	note_body(Rect(region.Point.X + point.X, region.Point.Y + point.Y, region.Bounds.Width, region.Bounds.Height));
	UnitCompositeDirtyRect = Union(UnitCompositeDirtyRect, Rect(region.Point.X + point.X, region.Point.Y + point.Y, region.Bounds.Width, region.Bounds.Height));

	if (exact != NULL) {
		exact->Entry = ExactVoxelBuffer.Add(*VoxelDrawSystem::Get_Surface(), region);
		if (exact->Entry == NULL) {
			Slow_Draw_Note(SLOW_DRAW_VOXELS_FULL);
			Clear_Exact_Voxel_Pictures();
		}
	}

	if (key == -1) return;

	StaticBufferClass::Entry * data = VoxelStaticBuffer.Add(*VoxelDrawSystem::Get_Surface(), region);
	if (data == NULL || !cache->Add_Index(key, data)) {
		Slow_Draw_Note(SLOW_DRAW_VOXELS_FULL);
		Class_Of()->Clear_Voxel_Indexes();
		if (data == NULL) {
			data = VoxelStaticBuffer.Add(*VoxelDrawSystem::Get_Surface(), region);
		}
		cache->Add_Index(key, data);
	}
}


// A type with DisableShadowCache=yes (TechnoClass::DrawVoxelShadow, 0x706BD0) draws its shadow afresh each frame.
static int Shadow_Cache_Key(int key, VoxelIndexClass const * cache, bool disable_cache)
{
	if (key != -1 && (cache == NULL || disable_cache || GpuDraw_Voxels_Wanted())) {
		return(-1);
	}
	return(key);
}


/// <summary>
/// Draws the voxel shadow for this object, honoring the cache key when present.
/// Skips drawing entirely if cloaked, mid-flash, or the voxel library failed to load.
/// Renders and caches the shadow when uncached, then redraws from cache.
/// </summary>
/// <param name="voxeldata">Voxel/motion library data for the object.</param>
/// <param name="layer_index">Voxel layer to render the shadow for.</param>
/// <param name="key">Cache key; -1 means do not use the cache.</param>
/// <param name="cache">Voxel index cache for the shadow entry.</param>
/// <param name="cliprect">Clipping rectangle for the shadow blit.</param>
/// <param name="point">Screen position to draw the shadow at.</param>
/// <param name="matrix">Transform matrix for the shadow.</param>
/// <param name="force_cache">Force rendering even when a cache key is supplied.</param>
/// <param name="layer_frame">The frame of the motion library the layer stands in.</param>
void TechnoClass::Techno_Draw_Voxel_Shadow(VoxelDataStruct const & voxeldata, int layer_index, int key, VoxelIndexClass * cache, Rect const & cliprect, Point2D const & point, Matrix3D const & matrix, bool force_cache, int layer_frame) const
{
	if (Techno_Draw_Cached_Voxel_Shadow(voxeldata, key, cache, cliprect, point)) {
		return;
	}

	key = Shadow_Cache_Key(key, cache, TClass->IsDisableShadowCache);

	if (key == -1 || force_cache) {
		SurfaceRegion region = Techno_Render_Voxel_Shadow(voxeldata, matrix, point, cliprect, layer_index, ShapeFlags_Type(SHAPE_DARKEN|SHAPE_ZGRAD), key != -1, layer_frame);
		if (key != -1) {
			bool added = true;
			StaticBufferClass::Entry * data = VoxelStaticBuffer.Add(*VoxelDrawSystem::Get_Surface(), region);
			if (data == NULL || !cache->Add_Index(key, data)) {
				added = false;
				Slow_Draw_Note(SLOW_DRAW_VOXELS_FULL);
				Class_Of()->Clear_Voxel_Indexes();
				if (data == NULL) {
					data = VoxelStaticBuffer.Add(*VoxelDrawSystem::Get_Surface(), region);
				}
			}
			if (!added) {
				cache->Add_Index(key, data);
			}

			Techno_Draw_Voxel_Shadow(voxeldata, layer_index, key, cache, cliprect, point, matrix, false, layer_frame);
		}
	}
}


/// <summary>
/// Draws the voxel shadow from the cache, when that is all the shadow needs.
/// A shadow that is not to be drawn at all (cloaked, a type without one, a failed library) counts as done.
/// </summary>
/// <returns>Returns true when nothing more is to be drawn, false when the shadow must be rendered.</returns>
bool TechnoClass::Techno_Draw_Cached_Voxel_Shadow(VoxelDataStruct const & voxeldata, int key, VoxelIndexClass * cache, Rect const & cliprect, Point2D const & point) const
{
	if (Cloak != UNCLOAKED || TClass->IsNoShadow || voxeldata.VoxLib->Load_Failed()) {
		return(true);
	}

	key = Shadow_Cache_Key(key, cache, TClass->IsDisableShadowCache);

	if (key != -1) {
		StaticBufferClass::Entry * entry = (*cache)[key];
		if (entry != NULL) {
			ShadowOnceScope once;
			Techno_Blit_Voxel(*entry, point, cliprect, ShapeFlags_Type(SHAPE_DARKEN|SHAPE_ZGRAD), NORMAL_LIGHT);
			return(true);
		}
	}
	return(false);
}


/// <summary>
/// Renders a voxel object and blits the result to the screen.
/// This is the low level voxel routine that Draw_Voxel falls back on when there is no
/// cached image to use. The owning house's color scheme, the sinking clip and the predator
/// offset are all applied here, and the region returned is what the caller hands on to the
/// voxel cache.
/// </summary>
/// <param name="voxeldata">The voxel and motion libraries to render from.</param>
/// <returns>Returns with the surface region the object was rendered into.</returns>
SurfaceRegion TechnoClass::Techno_Render_Voxel_Object(VoxelDataStruct const & voxeldata, Matrix3D const & matrix, Point2D const & point, Rect const & xcliprect, int frame, ShapeFlags_Type flags, int brightness) const
{
	Matrix3D mtx2 = matrix;

	VoxelLibrary * voxlib = voxeldata.VoxLib;
	MotionLibrary * motlib = voxeldata.MotLib;

	// When the GPU draws this pass, it draws the object from its voxels and the software skips the rendering.
	// A part composed on the scratch surface goes to the GPU only inside a composite UnitClass::Unit_Draw_Voxel opened.
	bool const composited = RTTI == RTTI_UNIT && ((UnitClass const *)this)->IsCompositingToEightBitSurface;
	bool const gpu = GpuDraw_Voxels_Wanted() && (!composited || GpuDraw_Composite_Open());
	bool const gpu_draws = gpu && (composited ? GpuDraw_Composite_Rendering() : GpuDraw_Is_Rendering(*LogicalSurface));

	GpuVoxelPreparedRef prepared;
	GpuVoxelPrepKey prep_key;
	if (gpu_draws) {
		prep_key = GpuDraw_Prep_Key(*voxlib, motlib, frame, mtx2, VoxelLightSource, (float)Rule->VoxelSpecularStrength, (float)Rule->VoxelShadeScale, Voxel_Body_Prep());
		prepared = GpuDraw_Find_Prepared(prep_key);
	}
	if (prepared == NULL) {
		Prepare_Voxel_Body(voxeldata, mtx2, frame);
		if (gpu) {
			prepared = GpuDraw_Capture_Prepared();
		}
		if (gpu_draws) {
			GpuDraw_Keep_Prepared(prep_key, prepared);
		}
	}
	SurfaceRegion region = gpu_draws ? prepared->Scene.Region : VoxelDrawSystem::Render();
	if (gpu) {
		if (composited) {
			GpuDraw_Composite_Piece(prepared, region.Point + point);
		} else {
			GpuDraw_Voxel_Part(prepared, !gpu_draws);
		}
	}
	Rect cliprect = xcliprect;

	if (LogicalSurface != EightBitSurface) {
		if (SinkingYOffset > 0) {
			cliprect = Intersect(cliprect, Rect(0, 0, TacticalRect.Width, SinkingYOffset - TacticalMap->TacPixelY));
		} else if (IsSinking) {
			Set_Sinking_Waterline(point.Y + region.Point.Y + region.Bounds.Height);
		}
	}

	flags = ShapeFlags_Type(flags & ~SHAPE_REMAP);
	ConvertClass * converter = NULL;
	if (RTTI == RTTI_UNIT && ((UnitClass const *)this)->IsCompositingToEightBitSurface) {
		converter = EightBitDrawer;
	} else {
		converter = Effect_Converter(ColorSchemes[House_Display_Scheme(House)]);
	}

	int predoffset = 0;
	if (flags & SHAPE_PREDATOR) {
		predoffset = Get_Predator_Offset();
	}

	// The GPU composes the pieces of the scratch surface itself, so the software leaves it empty.
	if (!(gpu_draws && composited)) {
		GpuDraw_Voxel_Cloak(Visual_Character() != VISUAL_NORMAL, (flags & SHAPE_PREDATOR) ? predoffset : -1);
		Blit_Block(*LogicalSurface, *converter, *VoxelDrawSystem::Get_Surface(), region.Bounds, region.Point + point, cliprect, NULL, converter->Blitter_From_Flags(GpuDraw_Voxel_Blit_Flags(flags)), Draw_Z_Adjust(), Get_Z_Gradient(), brightness, predoffset);
	}
	if (gpu && !composited) {
		GpuDraw_Voxel_End();
	}

	return(region);
}


/// <summary>
/// Draws the shadow cast by one layer of a voxel object.
/// This routine serves the voxel drawing pass, which works through an object's layers and
/// asks each of them in turn for its shadow. A caller that is filling the voxel cache takes
/// the rendered region away instead and does its own drawing from it later.
/// </summary>
/// <param name="voxeldata">The voxel and motion libraries for this object.</param>
/// <param name="point">The screen position to draw the shadow at.</param>
/// <param name="layer_index">Which of the object's layers to cast the shadow for.</param>
/// <param name="cached">Is the caller keeping the shadow rather than drawing it now?</param>
/// <returns>Returns with the surface region the shadow was rendered into.</returns>
SurfaceRegion TechnoClass::Techno_Render_Voxel_Shadow(VoxelDataStruct const & voxeldata, Matrix3D const & matrix, Point2D const & point, Rect const & cliprect, int layer_index, ShapeFlags_Type flags, bool cached, int layer_frame) const
{
	bool const gpu_draws = GpuDraw_Voxels_Wanted() && GpuDraw_Is_Rendering(*LogicalSurface);
	GpuVoxelPrepKey prep_key;
	GpuVoxelPreparedRef prepared;
	if (gpu_draws) {
		prep_key = GpuDraw_Prep_Key(*voxeldata.VoxLib, voxeldata.MotLib, layer_index + layer_frame * voxeldata.MotLib->Get_Layer_Count(), matrix, VoxelShadowLightVector, 0.0f, 0.0f, GPU_VOXEL_PREP_SHADOW);
		prepared = GpuDraw_Find_Prepared(prep_key);
	}

	SurfaceRegion region;
	if (prepared != NULL) {
		region = GpuDraw_Show_Prepared(prepared);
	} else {
		Matrix3D mtx = voxeldata.MotLib->Get_Layer_Matrix(layer_index, layer_frame);
		Matrix3D mtx2 = matrix * mtx;
		Matrix3D mtx3;
		mtx3.Make_Identity();

		VoxelDrawSystem::Reset();
		VoxelDrawSystem::Prep_For_Shadow(voxeldata.VoxLib, layer_index, 0, VoxelCameraMatrix * mtx3, mtx2, VoxelShadowLightVector);
		region = GpuDraw_Render_Prepared(gpu_draws ? &prep_key : NULL);
	}

	if (!cached) {
		Rect r = VoxelDrawSystem::Get_Surface()->Get_Rect(); /// The result is unused.
		// With GpuVoxels the shadow takes the place of the cached blit (Techno_Blit_Voxel) and needs its gradient; the ground gradient's depth equals the ground's, so a shadow on flat ground would fail the depth test everywhere.
		ZGradientType const gradient = (GpuDraw_Voxels_Wanted() && !TClass->IsDisableShadowCache) ? Get_Z_Gradient() : ZGRAD_GROUND;
		ShadowOnceScope once;
		Blit_Block(*LogicalSurface, *NormalDrawer, *VoxelDrawSystem::Get_Surface(), region.Bounds, region.Point + point, cliprect, NULL, NormalDrawer->Blitter_From_Flags(flags), Draw_Z_Adjust(), gradient);
	}
	GpuDraw_Voxel_End();

	return(region);
}


/// <summary>
/// Draws a voxel image that was rendered earlier and kept.
/// This is the cheap path for an object whose appearance has not changed since the last
/// time it was drawn -- the rendering was paid for once and this routine merely puts the
/// finished image back on the screen.
/// </summary>
/// <param name="entry">The cached voxel image to draw.</param>
/// <param name="point">The screen position to draw it at.</param>
/// <param name="brightness">The brightness to draw the image with.</param>
void TechnoClass::Techno_Blit_Voxel(StaticBufferClass::Entry const & entry, Point2D const & point, Rect const & cliprect, ShapeFlags_Type flags, int brightness) const
{
	Rect const dest(Point2D(entry.X, entry.Y) + point, entry.Width, entry.Height);

	if (RTTI == RTTI_UNIT) {
		UnitCompositeDirtyRect = Union(UnitCompositeDirtyRect, dest);
	}

	// An image wholly outside the clip draws nothing, so its converter and blitter are not looked up.
	if (dest.X >= cliprect.Width || dest.Y >= cliprect.Height || dest.X + dest.Width <= 0 || dest.Y + dest.Height <= 0) {
		return;
	}

	BSurface bsurface(entry.Width, entry.Height, 1, entry.Data);
	flags = ShapeFlags_Type(flags & ~SHAPE_REMAP);

	ConvertClass * converter = NULL;
	if (RTTI == RTTI_UNIT && ((UnitClass const *)this)->IsCompositingToEightBitSurface) {
		converter = EightBitDrawer;
	} else {
		converter = Effect_Converter(ColorSchemes[House_Display_Scheme(House)]);
	}

	RLEBlitter const * blitter = converter->RLEBlitter_From_Flags(flags);

	int predoffset = 0;
	if (flags & SHAPE_PREDATOR) {
		predoffset = Get_Predator_Offset();
	}

	if (blitter != NULL) {
		RLE_Blit(*LogicalSurface, cliprect, dest, bsurface, bsurface.Get_Rect(), bsurface.Get_Rect(), *blitter, Draw_Z_Adjust(), Get_Z_Gradient(), brightness, predoffset, NULL, Point2D());
	}
}


/// <summary>
/// Notes the map row below which a sinking object is no longer drawn, so that it slides beneath the surface.
/// gamemd takes the bottom of the first picture drawn after the object starts to sink (0x70714A, 0x73BF4F).
/// </summary>
/// <param name="bottom">The view row under the lowest row of the object's picture.</param>
void TechnoClass::Set_Sinking_Waterline(int bottom) const
{
	SinkingYOffset = TacticalMap->TacPixelY + bottom;
}


/// <summary>
/// Removes this object from the game; a mind controller lets its units go first.
/// </summary>
void TechnoClass::Delete_Me(void)
{
	if (SlaveManager) {
		SlaveManager->Free_All(NULL);
		SlaveManager.reset();
	}
	Stop_Drain();
	if (DrainingMe != NULL) {
		DrainingMe->Stop_Drain();
	}
	Release_Locomotor(false);
	if (CaptureManager) {
		CaptureManager->Free_All();
	}
	if (SpawnManager) {
		SpawnManager->Kill_Nodes();
	}
	Release_Warp();

	// A dying victim lets its parasite out where it stood, unless the parasite is doomed (ParasiteClass::PointerExpired, 0x62A260).
	if (ParasiteEatingMe != NULL && ParasiteEatingMe->ParasiteImUsing) {
		ParasiteEatingMe->ParasiteImUsing->Victim_Removed();
	}
	if (ParasiteImUsing) {
		ParasiteImUsing->Reset_Grapple();
	}
	if (ParasiteImUsing && ParasiteImUsing->Victim != NULL) {
		Set_Ref(ParasiteImUsing->Victim, ParasiteImUsing->Victim->ParasiteEatingMe, NULL);
		ParasiteImUsing->Victim = NULL;
	}
	Disarm_Bomb();
	Stop_Gattling_Sound();
	// The removal broadcast keeps the node of a spawn that still has strength, so a spawn deleted without dying is dropped here.
	if (RTTI == RTTI_AIRCRAFT) {
		for (int index = 0; index < Technos.Count(); index++) {
			if (Technos[index]->SpawnManager) {
				Technos[index]->SpawnManager->Spawn_Deleted((AircraftClass *)this);
			}
		}
	}
	BASECLASS::Delete_Me();
}


/// <summary>
/// Fixes an Ivan bomb to this object (BombListClass::Plant, 0x438E70). Only a soldier plants
/// one, except in Ares rules, and an object holds one bomb at a time. The attach sound plays when the planter is the
/// player's. The bomb takes its delay, sounds and other settings from the weapon's IvanBomb keys
/// where it writes them, and from the rules otherwise.
/// </summary>
void TechnoClass::Plant_Bomb(TechnoClass * planter, WeaponTypeClass const * weapon)
{
	if (planter == NULL || (planter->RTTI != RTTI_INFANTRY && !Are_Ares_Rules()) || BombDetonateFrame != -1) {
		return;
	}
	Set_Ref(this, BombOwner, planter);
	BombHouse = planter->House;
	BombPlantFrame = Frame;
	BombWeapon = weapon;
	BombDetonateFrame = Frame + Bomb_Delay();
	IsDeathBomb = weapon != NULL && (House->Is_Ally(BombHouse) ? weapon->IsIvanDeathBombOnAllies : weapon->IsIvanDeathBomb);
	if (AutoTest_Active()) {
		if (IsDeathBomb) {
			DebugString("AUTOTEST bomb planted on %s by %s with %s at frame %d, a death bomb\n", TClass->Name(), planter->TClass->Name(), weapon->Name(), Frame);
		} else {
			DebugString("AUTOTEST bomb planted on %s by %s with %s at frame %d, goes off at frame %d\n", TClass->Name(), planter->TClass->Name(), weapon != NULL ? weapon->Name() : "no weapon", Frame, BombDetonateFrame);
		}
	}
	if (BombHouse->Is_Player_Control()) {
		int const sound = weapon != NULL && weapon->IvanAttachSound != WeaponTypeClass::IVAN_SOUND_UNSET ? weapon->IvanAttachSound : Rule->BombAttachSound;
		Sound_Effect((VocType)sound, Center_Coord());
	}
}


/// <summary>
/// The frames the bomb on this object runs before it goes off: the planting weapon's IvanBomb.Delay, or IvanTimedDelay.
/// </summary>
int TechnoClass::Bomb_Delay(void) const
{
	return(BombWeapon != NULL && BombWeapon->HasIvanDelay ? BombWeapon->IvanDelay : Rule->IvanTimedDelay);
}


/// <summary>
/// Can the player set off the bomb on this object by hand: the planting weapon's IvanBomb.CanDetonateTimeBomb, or
/// CanDetonateTimeBomb, and for a death bomb IvanBomb.CanDetonateDeathBomb or CanDetonateDeathBomb (TechnoClass::MouseOverObject, 0x6FFEC0)?
/// </summary>
bool TechnoClass::Can_Detonate_Bomb(void) const
{
	if (IsDeathBomb) {
		return(BombWeapon != NULL && BombWeapon->IvanCanDetonateDeathBomb >= 0 ? BombWeapon->IvanCanDetonateDeathBomb != 0 : Rule->IsCanDetonateDeathBomb);
	}
	return(BombWeapon != NULL && BombWeapon->IvanCanDetonateTimeBomb >= 0 ? BombWeapon->IvanCanDetonateTimeBomb != 0 : Rule->IsCanDetonateTimeBomb);
}


/// <summary>
/// Sets the bomb off (BombClass::Detonate, 0x438720): IvanDamage through IvanWarhead where this
/// object stands, credited to the planter, with the warhead's explosion. A bomb on an object
/// off the map goes off harmlessly.
/// </summary>
void TechnoClass::Detonate_Bomb(void)
{
	if (BombDetonateFrame == -1) {
		return;
	}
	TechnoClass * planter = BombOwner;
	WeaponTypeClass const * const weapon = BombWeapon;
	bool const harmless = IsInLimbo;
	Disarm_Bomb();
	WarheadTypeClass const * const warhead = weapon != NULL && weapon->IvanWarhead != NULL ? weapon->IvanWarhead : Rule->IvanWarhead;
	int const damage = weapon != NULL && weapon->HasIvanDamage ? weapon->IvanDamage : Rule->IvanDamage;
	if (harmless || warhead == NULL) {
		return;
	}

	if (AutoTest_Active()) {
		DebugString("AUTOTEST bomb on %s goes off at frame %d: damage %d, warhead %s\n", TClass->Name(), Frame, damage, warhead->Name());
	}
	Coord const coord = Rule->PhobosGeneral.IsBombAtCenter ? Center_Coord() : Coord(PositionCoord);
	AnimTypeClass const * anim = Combat_Anim(damage, warhead, Map[coord].Land_Type(), coord);
	if (anim != NULL) {
		new AnimClass(anim, coord);
	}
	Explosion_Damage(coord, damage, planter, warhead, true);

	/*
	 * A bridge repair hut that carries the bomb also runs the bridge search beside it once the
	 * bomb has gone off (BombClass::Detonate, 0x438720).
	 */
	if (IsActive && RTTI == RTTI_BUILDING && ((BuildingClass const *)this)->Class->IsBridgeRepairHut && (weapon == NULL || weapon->IvanDestroysBridges != 0)) {
		Map.Destroy_Bridge_At(Get_Cell());
	}
}


/// <summary>
/// Moves the bomb on the other object, if any, to this one, with its planter and the time it has left. For a vehicle that
/// deploys and a structure that packs up (Ares).
/// </summary>
void TechnoClass::Take_Over_Bomb(TechnoClass & from)
{
	if (from.BombDetonateFrame == -1) {
		return;
	}
	Set_Ref(this, BombOwner, from.BombOwner);
	BombHouse = from.BombHouse;
	BombPlantFrame = from.BombPlantFrame;
	BombWeapon = from.BombWeapon;
	BombDetonateFrame = from.BombDetonateFrame;
	IsDeathBomb = from.IsDeathBomb;
	from.Disarm_Bomb();
}


void TechnoClass::Disarm_Bomb(void)
{
	Set_Ref(this, BombOwner, NULL);
	BombHouse = NULL;
	BombWeapon = NULL;
	BombDetonateFrame = -1;
	IsDeathBomb = false;
	BombSound.Stop();
	BombSound.Clear();
}


/// <summary>
/// Plays ChronoSparkle1 over a warped object, as the updates of the object kinds do (UnitClass,
/// InfantryClass, AircraftClass and BuildingClass, gamemd 0x7360C0, 0x51BAB0, 0x414BB0 and
/// 0x43FB20). It plays every 24 frames, or as Phobos's keys say, while the object is erased by a temporal beam or holds at
/// its chronoshift landing. A unit or soldier gets it 120 leptons east and south of its position,
/// an aircraft or structure on its position. A garrisonable structure plays one at each muzzle
/// flash point of an occupant slot instead, one frame apart, with a depth adjustment of -200.
/// </summary>
static void Chrono_Sparkle(TechnoClass const * techno)
{
	if (Rule->ChronoSparkle1 == NULL) {
		return;
	}
	PhobosGeneralKeys const & keys = Rule->PhobosGeneral;
	bool const is_due = Frame % keys.ChronoSparkleDelay == 0;
	switch (techno->RTTI) {
		case RTTI_UNIT:
		case RTTI_INFANTRY:
			if (is_due) {
				new AnimClass(Rule->ChronoSparkle1, techno->PositionCoord + Coord(120, 120, 0));
			}
			break;

		case RTTI_AIRCRAFT:
			if (is_due) {
				new AnimClass(Rule->ChronoSparkle1, techno->PositionCoord);
			}
			break;

		case RTTI_BUILDING: {
			BuildingClass const * const building = static_cast<BuildingClass const *>(techno);
			BuildingTypeClass const * const type = building->Class;
			int places = 0;
			if (keys.ChronoSparklePlaces & PhobosGeneralKeys::SPARKLE_OCCUPANT_SLOTS) {
				places = type->MaxNumberOccupants;
			} else if (keys.ChronoSparklePlaces & PhobosGeneralKeys::SPARKLE_OCCUPANTS) {
				places = building->Occupants.Count();
			}
			places = std::min<int>(places, BuildingTypeClass::MUZZLE_FLASH_COUNT);
			if (is_due && (places == 0 || (keys.ChronoSparklePlaces & PhobosGeneralKeys::SPARKLE_BUILDING))) {
				new AnimClass(Rule->ChronoSparkle1, techno->PositionCoord);
			}
			for (int slot = 0; slot < places; slot++) {
				if ((Frame + slot) % keys.ChronoSparkleDelay == 0) {
					AnimClass * anim = new AnimClass(Rule->ChronoSparkle1, techno->Render_Coord() + Coord(TacticalMap->Pixel_To_Lepton(type->MuzzleFlash[slot]), 0));
					anim->ZAdjust = -200;
				}
			}
			break;
		}

		default:
			break;
	}
}


/// <summary>
/// Steps the warp holding this object and keeps a warped object frozen (UnitClass::Update,
/// 0x7360C0, and the other kinds' updates): ChronoSparkle1 plays over it every 24 frames, and
/// it drops its target and destination.
/// </summary>
/// <returns>bool; Should the rest of this object's AI be skipped this frame?</returns>
bool TechnoClass::Temporal_AI(void)
{
	TechnoClass * warper = WarpedBy;
	if (warper != NULL && warper->TemporalImUsing) {
		warper->TemporalImUsing->Update();
		if (!IsActive) {
			return(true);
		}
	}
	if (Is_Warp_Fading()) {
		Chrono_Sparkle(this);
	}
	if (Is_Chrono_Warping()) {
		// A soldier killed while it holds after a jump keeps its AI, so its death sequence advances (gamemd's InfantryClass::Update, 0x51BAB0, runs past IsWarpingIn).
		if (RTTI == RTTI_INFANTRY && Strength <= 0) {
			return(false);
		}
		// The AI that returns here is also what runs the locomotor, so the warp steps it.
		FootClass * foot = static_cast<FootClass *>(this);
		foot->IsLocomotorProcessing = true;
		foot->Locomotion->Process();
		foot->IsLocomotorProcessing = false;
		foot->Finish_Locomotor_Replacement();
		// gamemd runs FootClass::Update (0x4DA530) in the frame the hold ends, and its end hands the carried locomotor back, so a move ordered next frame drives.
		if (foot->IsActive && !foot->Is_Chrono_Warping()) {
			IPiggyback * piggy = Piggyback_Of(foot->Locomotion.get());
			if (piggy != NULL && piggy->Is_Ok_To_End()) {
				foot->Locomotion = piggy->End_Piggyback();
			}
		}
		return(true);
	}

	if (!IsBeingWarpedOut) {
		return(false);
	}
	if (TarCom != NULL) {
		Assign_Target(NULL);
	}
	Assign_Destination(NULL);
	return(true);
}


/// <summary>
/// Makes a multi-turret object fire the weapon position given and show the turret that
/// position maps to (TechnoClass::SetTurretWeapon, 0x70DC70). A position outside the list
/// selects position 0.
/// </summary>
void TechnoClass::Set_Turret_Weapon(int position)
{
	if (position < 0 || position >= TechnoTypeClass::WEAPON_SLOT_COUNT) {
		position = 0;
	}
	CurrentWeaponNumber = position;
	CurrentTurretNumber = TClass->TurretWeapon[position];
}


/// <summary>
/// Hands a boarding gunner's temporal and rearm state to this vehicle (TechnoClass::ReceiveGunner,
/// 0x746420). A temporal the gunner holds moves here. A gunner still rearming restarts this
/// vehicle's rearm on weapon 7 and counts one more burst.
/// </summary>
/// <param name="gunner">The passenger that became this vehicle's first passenger.</param>
void TechnoClass::Receive_Gunner(FootClass * gunner)
{
	if (gunner->TemporalImUsing.has_value()) {
		bool rearming = gunner->Arm.Value() != 0;
		TemporalImUsing = std::move(gunner->TemporalImUsing);
		TemporalImUsing->Set_Owner(this);
		gunner->TemporalImUsing.reset();

		Set_Turret_Weapon(7);
		if (rearming) {
			BurstIndex++;
			Arm = Rearm_Delay(7);
		}
	}
	Set_Turret_Weapon(gunner->TClass->IFVMode);
}


/// <summary>
/// Returns this vehicle's temporal and rearm state to a gunner that leaves it as the last
/// passenger (TechnoClass::RemoveGunner, 0x7464E0). A temporal that holds a target lets go of
/// it on the way out. A vehicle still rearming restarts the gunner's rearm on weapon 0.
/// </summary>
/// <param name="gunner">The passenger that just left this vehicle.</param>
void TechnoClass::Remove_Gunner(FootClass * gunner)
{
	if (gunner != NULL && TemporalImUsing.has_value()) {
		bool rearming = Arm.Value() != 0;
		gunner->TemporalImUsing = std::move(TemporalImUsing);
		gunner->TemporalImUsing->Set_Owner(gunner);
		TemporalImUsing.reset();

		if (gunner->TemporalImUsing->Target != NULL) {
			gunner->TemporalImUsing->Let_Go();
		}
		if (rearming) {
			gunner->BurstIndex++;
			gunner->Arm = gunner->Rearm_Delay(0);
		}
	}
	Set_Turret_Weapon(0);
}


void TechnoClass::Stop_Gattling_Sound(void)
{
	GattlingSound.Stop();
	IsGattlingSoundPlaying = false;
}


/// <summary>
/// Puts a gattling weapon back to its first stage with no spin, as when the object goes inside a transport or structure.
/// </summary>
void TechnoClass::Reset_Gattling(void)
{
	CurrentGattlingStage = 0;
	GattlingValue = 0;
	Stop_Gattling_Sound();
}


void TechnoClass::Stop_Turret_Sound(void)
{
	TurretSound.Stop();
	IsTurretSoundPlaying = false;
}


/// <summary>
/// Spins a gattling weapon up for the frames given (TechnoClass::GattlingRateUp, 0x70DE70).
/// The spin grows by RateUp a frame until it reaches the last stage's threshold, and the
/// weapon moves up a stage when the spin it had before the call reaches the current stage's
/// threshold. The Report of the stage's first weapon loops while the weapon spins.
/// </summary>
void TechnoClass::Gattling_Rate_Up(int frames)
{
	TechnoState->GattlingIdleFrames = 0;
	TechnoState->IsGattlingSlowing = false;
	int const * stages = Gattling_Stages();
	int const last = std::min<int>(TClass->WeaponStages, TechnoTypeClass::WEAPON_STAGE_COUNT) - 1;
	int const value = GattlingValue;
	if (last >= 0 && value < stages[last]) {
		GattlingValue += TClass->RateUp * frames;
	}
	if (CurrentGattlingStage >= 0 && CurrentGattlingStage < last && stages[CurrentGattlingStage] <= value) {
		CurrentGattlingStage++;
		Stop_Gattling_Sound();
	} else if (TClass->IsGattlingCycle && last > 0 && CurrentGattlingStage == last && stages[last] <= value) {
		// A cycling weapon that has finished its last stage starts over at the first, with its target kept.
		Reset_Gattling();
	}

	WeaponTypeClass const * weapon = Get_Class_Weapon_Data(CurrentGattlingStage * 2)->Weapon;
	if (!IsGattlingSoundPlaying && weapon != NULL && weapon->Sound.Count() > 0) {
		Stop_Gattling_Sound();
		GattlingVoc = (VocType)weapon->Sound.Pick(SoundRandomSeed);
		Play_If_In_Range(GattlingVoc, Center_Coord(), &GattlingSound, true);
		IsGattlingSoundPlaying = true;
	}
}


/// <summary>
/// Lets a gattling weapon spin down for the frames given (TechnoClass::GattlingRateDown,
/// 0x70E000). The spin drops by RateDown a frame, and to zero at once when RateDown or the
/// frames given are zero. The weapon moves down a stage when the spin falls below the
/// previous stage's threshold, and its firing loop plays out its ending.
/// </summary>
void TechnoClass::Gattling_Rate_Down(int frames)
{
	GattlingSound.End_Looping();
	IsGattlingSoundPlaying = false;

	if (std::optional<int> const drop = Gattling_Drop(*this, frames)) {
		GattlingValue -= *drop;
		if (GattlingValue < 0 || *drop == 0) {
			GattlingValue = 0;
		}
	}

	int const stage = CurrentGattlingStage;
	if (stage > 0 && stage <= TechnoTypeClass::WEAPON_STAGE_COUNT) {
		int const * stages = Gattling_Stages();
		if (GattlingValue < stages[stage - 1]) {
			CurrentGattlingStage = stage - 1;
		}
	}
}


/***********************************************************************************************
 * TechnoClass::Detach -- Handles removal of target from tracking system.                      *
 *                                                                                             *
 *    This routine is called when the specified object is about to be removed from the game    *
 *    system. The target object is removed from any tracking computers that this object may    *
 *    have.                                                                                    *
 *                                                                                             *
 * INPUT:   target   -- The target object (as a target value) that is being removed from the   *
 *                      game.                                                                  *
 *                                                                                             *
 *          all      -- Is the target about to die? A false value might indicate that the      *
 *                      object is merely cloaking. In such a case, radio contact will not      *
 *                      be affected.                                                           *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/29/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
void TechnoClass::Detach(AbstractClass const * target, bool all)
{
	BASECLASS::Detach(target, all);
	if (OldTeam == target) {
		OldTeam = NULL;
	}

	bool const clearing = ObjectTeardown::Is_Active();

	// The managers this object owns name it as their owner; its own departure from the map leaves them intact.
	if (all && target != this) {
		Cargo.Detach((FootClass *)target);
		if (CaptureManager) {
			CaptureManager->Detach(target);
		}
		if (SpawnManager) {
			SpawnManager->Detach(target);
		}
		if (SlaveManager) {
			SlaveManager->Detach(target);
		}
		if (SlaveOwner == target) {
			Set_Ref(this, SlaveOwner, NULL);
		}
		if (std::erase_if(ThreatCandidates, [target](std::pair<TechnoClass *, int> const & entry) { return(entry.first == target); }) != 0) {
			Referrer_Removed(this, target);
		}
		if (std::erase(AttackedTargets, (TechnoClass *)target) != 0) {
			Referrer_Removed(this, target);
		}
		if (BunkerLinkedItem == target) {
			Set_Ref(this, BunkerLinkedItem, NULL);
			// While a scenario is cleared, gamemd only drops the link (0x7077C0); new anims would need colour schemes already freed.
			if (RTTI == RTTI_BUILDING && !ScenarioInit) {
				((BuildingClass *)this)->Bunker_Walls_Down_Anims();
			}
		}
		DiskLaser.Detach(target);
		AttachedEffects.Detach(this, target);
		Shield.Detach(target);
		if (std::erase(AirstrikePlanes, (AircraftClass *)target) != 0) {
			Referrer_Removed(this, target);
			if (AirstrikePlanes.empty()) {
				Start_Airstrike_Recharge();
			}
		}
		if (AirstrikeMarkedTarget == target) {
			// A scenario being cleared only drops the links: the planes may already be freed and nothing is left to order about.
			if (!clearing) {
				Abort_Airstrike(false);
			}
			Clear_Airstrike_Designation();
		}
		if (AirstrikeTarget == target) {
			Set_Ref(this, AirstrikeTarget, NULL);
		}
		if (AirstrikeMarkedBy == target) {
			Set_Ref(this, AirstrikeMarkedBy, NULL);
		}
		if (LocomotorTarget == target) {
			Set_Ref(this, LocomotorTarget, NULL);
		}
		if (LetGoBy == target) {
			Set_Ref(this, LetGoBy, NULL);
		}
		if (LocomotorSource == target) {
			Set_Ref(this, LocomotorSource, NULL);
			if (IsAttackedByLocomotor && !clearing) {
				Release_Held_Vehicle(NULL);
			}
		}
		if (DirectRockerLinkedUnit == target) {
			Clear_Direct_Rocker_Link();
		}
		if (DrainTarget == target) {
			if (clearing) {
				Set_Ref(this, DrainTarget, NULL);
				DrainAnim = NULL;
			} else {
				Stop_Drain();
			}
		}
		if (DrainingMe == target) {
			Set_Ref(this, DrainingMe, NULL);
			House->RecalcPower = true;
		}
		if (DrainAnim == target) {
			AUTOTEST_LOG("drain anim of %s ended\n", TClass->Name());
			DrainAnim = NULL;
		}
		FiringState.Detach(target);
		if (SpawnOwner == target) {
			Set_Ref(this, SpawnOwner, NULL);
		}
		if (MindControlledBy == target) {
			Set_Ref(this, MindControlledBy, NULL);
		}
		// A transport that is itself carried keeps its passengers, so they hold their fire (TechnoClass::PointerExpired, 0x7077C0).
		if (Transporter == target) {
			bool const aboard = !clearing && ScenarioInit == 0 && Transporter->IsActive && Transporter->Strength > 0
				&& Transporter->Passenger_Seat((FootClass const *)this) != 0;
			if (!aboard) {
				Set_Ref(this, Transporter, NULL);
			}
		}
		if (TemporalImUsing) {
			TemporalImUsing->Detach(target);
		}
		if (WarpedBy == target) {
			Set_Ref(this, WarpedBy, NULL);
			IsBeingWarpedOut = false;
			if (RTTI == RTTI_BUILDING && !Rule->ChronoErasedSuperWeapons) {
				House->IsRecalcNeeded = true;
			}
		}
		if (ParasiteImUsing) {
			ParasiteImUsing->Detach(target);
		}
		if (ParasiteEatingMe == target) {
			Set_Ref(this, ParasiteEatingMe, NULL);
		}
		if (BombOwner == target) {
			Set_Ref(this, BombOwner, NULL);
		}
		if (BombHouse == target) {
			BombHouse = NULL;
		}
		if (DisguiseHouse == target) {
			DisguiseType = NULL;
			DisguiseHouse = NULL;
		}
	}

	bool clear_target = true;

	if (!all && target->Is_Techno()) {
		CellClass * cptr = &Map[target->Center_Coord()];
		if (cptr->Is_Sensed(House)) {
			clear_target = false;
		}
	}

	/*
	**	If the targeting computer is assigned to the target, then the targeting
	**	computer must be cleared.
	*/
	if (TarCom == target && clear_target && (all || target->Owner_HouseClass() != House)) {
		Shorten_Targeting_Delay();
		if (clearing) {
			// Assign_Target would abort airstrikes and give orders to objects that are being freed.
			Set_Ref(this, TarCom, NULL);
		} else {
			Assign_Target(NULL);
		}
		if (Has_Suspended_Mission() && !clearing) {
			Restore_Mission();
			if (RTTI == RTTI_AIRCRAFT && CurrentMission == MISSION_PATROL) {
				Status = 0;
				((AircraftClass *)this)->IsLockedStraight = false;
			}
		}
	}

	if (SuspendedTarCom == target && clear_target) {
		Set_Ref(this, SuspendedTarCom, NULL);
	}

	if (House == target) {
		House = NULL;
		Invalidate_Cell_Owners();
	}

	for (int i = 0; i < ATTACHED_PARTICLE_COUNT; i++) {
		if (ParticleSystems[i] == target) {
			Set_Ref(this, ParticleSystems[i], NULL);
		}
	}

	if (Wave == target) {
		Set_Ref(this, Wave, NULL);
	}

	if (all) {
		if (NearbyObject == target) {
			Set_Ref(this, NearbyObject, NULL);
		}
		if (ArchiveTarget == target) {
			ArchiveTarget = NULL;
		}
	}
}


/***********************************************************************************************
 * TechnoClass::Kill_Cargo -- Destroys any cargo attached to this object.                      *
 *                                                                                             *
 *    This routine handles the destruction of any cargo this object may contain. Typical of    *
 *    this would be when a transport helicopter gets destroyed.                                *
 *                                                                                             *
 * INPUT:   source   -- The source of the destruction of the cargo.                            *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/29/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
void TechnoClass::Kill_Cargo(TechnoClass * source)
{
	Kill_All_In(Cargo, source);
}


/// <summary>
/// Destroys every object in the hold and their own cargo, crediting the kills to source.
/// </summary>
void TechnoClass::Kill_All_In(CargoClass & cargo, TechnoClass * source)
{
	while (cargo.Is_Something_Attached()) {
		cargo.Attached_Object()->Remove_From_Team();
		Kill_Passenger(cargo.Detach_Object(), source);
	}
}


/// <summary>
/// Destroys one passenger that has already left its hold, with its own cargo, crediting the kill to source.
/// </summary>
void TechnoClass::Kill_Passenger(FootClass * foot, TechnoClass * source)
{
	if (foot != NULL) {
		if (AutoTest_Active() && AutoTest_Fire_Logging()) {
			DebugString("AUTOTEST passenger %s of %s killed at frame %d\n", foot->TClass->Name(), TClass->Name(), (int)Frame);
		}
		foot->Kill_Cargo(foot);
		foot->Record_The_Kill(source);
		foot->Delete_Me();
	}
}


/// <summary>
/// Pulls the target into this transport's hold instead of damaging it, as an Abductor=yes weapon does
/// (Ares). The target must be infantry or a vehicle that is not ImmuneToAbduction, is not under the
/// Iron Curtain, has no more strength left than Abductor.AbductBelowPercent allows, and fits the hold
/// under the same rules as a loading passenger. A target that cannot be taken is left alone, so the
/// shot deals its ordinary damage.
/// </summary>
/// <param name="target">The object the shot hit.</param>
/// <param name="weapon">The Abductor weapon that was fired.</param>
/// <returns>bool; Is the target now a passenger of this transport?</returns>
bool TechnoClass::Abduct(AbstractClass * target, WeaponTypeClass const * weapon)
{
	FootClass * victim = dynamic_cast<FootClass *>(target);
	if (weapon == NULL || !weapon->IsAbductor || victim == NULL || victim == this) return(false);
	if (!IsActive || IsInLimbo || (RTTI != RTTI_UNIT && RTTI != RTTI_AIRCRAFT) || TClass->Max_Passengers() <= 0) return(false);
	if (!victim->IsActive || victim->IsInLimbo || victim->Strength <= 0) return(false);
	if (victim->RTTI != RTTI_INFANTRY && victim->RTTI != RTTI_UNIT) return(false);
	if (victim->TClass->IsImmuneToAbduction || victim->Is_Iron_Curtained() || Debug_Blocks_Damage(victim)) return(false);
	if (!WarheadRules::Abducts_At(victim->Strength, victim->TClass->MaxStrength, weapon->AbductBelowPercent)) return(false);
	if (weapon->AbductMaxHealth > 0 && victim->Strength > weapon->AbductMaxHealth) return(false);
	if (!Can_Fit_Passenger(victim)) return(false);

	if (weapon->AbductAnim != NULL) {
		new AnimClass(weapon->AbductAnim, victim->Center_Coord());
	}

	// Ares's abduction events: 72 before 71 on the victim, while its tag is still attached.
	Spring_Tag_If_Waiting(*victim, TEVENT_ABDUCTED_BY_HOUSE, this);
	Spring_Tag_If_Waiting(*victim, TEVENT_ABDUCTED, this);
	if (!victim->IsActive || victim->IsInLimbo) return(false);

	HouseClass const * const victim_house = victim->House;

	// The victim leaves its team, and so loses the team's tag, before it changes owner, or the change would spring the tag's destroyed event.
	victim->Remove_From_Team();
	if (weapon->IsAbductChangeOwner && !victim->Is_Immune_To_Psionics() && !(victim->IsDriverKilled && weapon->Keys.IsAbductSparingDriverless)) {
		victim->Set_Owning_House(House, false);
		if (weapon->Keys.IsAbductResettingDriver) {
			victim->IsDriverKilled = victim->IsDriverKilled && House->Class->IsMultiplayPassive;
		}
	}
	victim->Assign_Target(NULL);
	victim->Assign_Destination(NULL);
	if (victim->In_Radio_Contact()) {
		victim->Transmit_Message(RADIO_OVER_OUT);
	}
	victim->Limbo();
	Cargo.Attach(victim);
	if (TClass->IsGunner && Cargo.How_Many() == 1) {
		Receive_Gunner(victim);
	}
	Play_Transport_Sound(true);
	victim->Hidden();
	if (AutoTest_Active()) {
		DebugString("AUTOTEST abducted %s into %s, owner %s, %d of %d room used\n", victim->TClass->Name(), TClass->Name(), victim->House->Class->Name(), Cargo.Total_Size(), TClass->Max_Passengers());
	}

	// Event 74 before 73 on the abductor.
	Spring_Tag_If_Waiting(*this, TEVENT_ABDUCTS_SOMETHING_OF_HOUSE, this, victim_house);
	Spring_Tag_If_Waiting(*this, TEVENT_ABDUCTS_SOMETHING, this);
	return(true);
}


/// <summary>
/// Whether this transport accepts the passenger: not one under mind control or taken by the
/// psychic dominator (TechnoClass::IsMindControlled, 0x7105E0); its kind against IsVehicleTransport; and its Size against both the room left in
/// the hold and this transport's SizeLimit.
/// Every route into a hold consults this, from a player's order to the check on arrival.
/// </summary>
bool TechnoClass::Can_Fit_Passenger(ObjectClass const * passenger) const
{
	if (passenger == NULL) return(false);
	if (passenger->Is_Techno() && ((TechnoClass const *)passenger)->Is_Mind_Controlled()) return(false);

	TechnoTypeClass const * ptype = passenger->TClass;
	if (ptype == NULL) return(false);

	if (passenger->RTTI == RTTI_UNIT && !TClass->IsVehicleTransport) return(false);

	// Passengers.Allowed lets in only the types it names, and Passengers.Disallowed keeps out the types it names (Ares).
	if (!ObjectKeyRules::Passenger_Allowed(ptype->Name(), TClass->PassengersAllowed, TClass->PassengersDisallowed)) return(false);

	// Passengers.BySize=no makes every passenger take one place, whatever its Size (Ares).
	int const used = TClass->IsPassengersBySize ? Cargo.Total_Size() : Cargo.How_Many();
	int const needs = TClass->IsPassengersBySize ? ptype->Size : 1;
	return(ptype->Size <= TClass->SizeLimit &&
		used + needs <= TClass->Max_Passengers());
}


/***********************************************************************************************
 * TechnoClass::Crew_Type -- Fetches the kind of crew this object contains.                    *
 *                                                                                             *
 *    This routine is called when generating survivors to this object. This routine returns    *
 *    the type of survivor to generate.                                                        *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns the infantry type of a survivor.                                           *
 *                                                                                             *
 * WARNINGS:   This routine is designed to be called repeatedly. Once for each survivor to     *
 *             generate.                                                                       *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/29/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
InfantryTypeClass const * TechnoClass::Crew_Type(void) const
{
	/*
	**	If this object contains no crew, then there can be no
	**	crew inside, duh... return this news.
	*/
	if (!TClass->IsCrew) {
		return(NULL);
	}

	/*
	**	The normal infantry survivor is the standard issue
	**	minigunner. Certain buildings, especially neutral ones, tend to have
	**	civilians exit them instead.
	*/
	// The crew follows the side of the owning house, as TechnoClass::GetCrew (0x707D20) does.
	InfantryTypeClass const * infantry = Rule->Technician;
	SideType const side = House->Class->Side;
	if (side != SIDE_NONE && side < Sides.Count()) {
		infantry = Sides[side]->Crew_Type();
	}

	// A type's own survivor for the owner's side stands in for the side's crew, and the technician roll does not replace it.
	int const place = SideClass::Place_In_Sides(side);
	if (side != SIDE_NONE && place >= 0 && place < 4 && !TClass->SurvivorSide[place].empty()) {
		InfantryType const named = InfantryTypeClass::From_Name(TClass->SurvivorSide[place].c_str());
		if (named != INFANTRY_NONE) {
			return(InfantryTypes[named]);
		}
	}

	if (side != SIDE_NONE) {
		InfantryTypeClass const * technician = side < Sides.Count() ? Sides[side]->Technician_Type() : Rule->Technician;
		if (TClass->CrewTechnicianChance >= 0) {
			if (Percent_Chance(TClass->CrewTechnicianChance)) {
				infantry = technician;
			}
		} else if (Is_Weapon_Equipped() && Percent_Chance(15)) {
			infantry = technician;
		}
	} else {
		infantry = Rule->Technician;
	}
	return(infantry);
}


/***********************************************************************************************
 * TechnoClass::Value -- Fetches the target value for this object.                             *
 *                                                                                             *
 *    This routine is used to fetch the target value for this object. The greater the value    *
 *    returned, the better this object is as a target.                                         *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns with the target value for this object.                                     *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/29/1995 JLB : Created.                                                                 *
 *   08/16/1995 JLB : Adjusted for early mission lame-out.                                     *
 *=============================================================================================*/
int TechnoClass::Value(void) const
{
	int value = 0;

	/*
	**	In early missions, contents of transports are not figured
	**	into the total value.
	*/
	if (Rule->Diff[House->Difficulty].IsContentScan || House->IQ >= Rule->IQContentScan) {
		if (Cargo.Is_Something_Attached()) {
			FootClass * object = Cargo.Attached_Object();

			while (object != NULL) {
				value += object->Value();
				object = (FootClass *)(ObjectClass *)object->Next;
			}
		}
	}

	return(Risk() + TClass->Reward + value);
}


/***********************************************************************************************
 * TechnoClass::Threat_Range -- Returns the range to scan based on threat control.             *
 *                                                                                             *
 *    This routine will return the range to scan based on the control value specified. The     *
 *    value returned by this routine is typically used when scanning for enemies.              *
 *                                                                                             *
 * INPUT:   control  -- The range control parameter.                                           *
 *                      0  = Use weapon range (zero is returned in this special case).         *
 *                      -1 = Scan without range restrictions (-1 is returned in this case).    *
 *                      1  = Scan up to twice weapon range.                                    *
 *                                                                                             *
 * OUTPUT:  Returns with a range (or special value) that can be used in the threat scan        *
 *          process. If zero is returned, then always check threat against In_Range(). If      *
 *          -1 is returned, then no range limitation restriction exists.                       *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/29/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
int TechnoClass::Threat_Range(int control) const
{
	/*
	**	Threat range means nothing if scanning the whole map. In such a case, just
	**	return with the same control flag specified.
	*/
	if (control == -1) return(-1);

	int const guard_range = Mission == MISSION_GUARD_AREA ? TClass->TechnoKeys->AreaGuardRange.value_or(TClass->ThreatRange) : TClass->ThreatRange;

	/*
	**	If simple guard range is requested, then return "0" since
	**	this is a special control value that is calculated as the object's
	**	weapon range.
	*/
	if (control == 0) {
		/*
		**	For normal guard mode or for area guard mode, use the override
		**	threat range value as specified by the object's type class.
		*/
		bool is_renovator = Is_Renovator();
		if (guard_range != 0 && !is_renovator) {
			return(guard_range);
		}
		return(0);
	}

	/*
	**	Area guard range is specified, so figure twice the weapon range of the
	**	longest range weapon this object is equipped with.
	*/
	int range = guard_range;
	if (range == 0) {
		range = std::max(Weapon_Range(0), Weapon_Range(1));
	}

	int const least = control == 2 ? 7 * CELL_LEPTON : 0;
	range = std::max(std::min(range * 2, TClass->TechnoKeys->MaxGuardRange), least);

	return(range);
}


/***********************************************************************************************
 * TechnoClass::Is_In_Same_Zone -- Determine if specified cell is in same zone as object.      *
 *                                                                                             *
 *    This will examine the specified cell to determine if it is in the same zone as this      *
 *    object's location.                                                                       *
 *                                                                                             *
 * INPUT:   cell  -- The cell that is to be checked against this object's current location.    *
 *                                                                                             *
 * OUTPUT:  bool; Is the specified cell in the same zone as this object is?                    *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   10/06/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
bool TechnoClass::Is_In_Same_Zone(Coord const & coord) const
{
	MZoneType zone = TClass->MZone;

	if (zone != MZONE_NONE) {
		if (coord != COORD_NONE) {
			Cell cell1 = coord.As_Cell();
			Cell cell2 = Destination_Coord().As_Cell();

			return(Map.Is_Same_Cell_Zone(cell2, cell1, zone, ((ObjectClass *)this)->Is_Moving_Onto_Bridge(), Map[cell1].IsUnderBridge, Is_Allowed_To_Leave_Map()));
		}
		/// FootClass::Is_In_Same_Zone reports false for a coordinate it cannot resolve;
		/// this version falls through and reports the same zone instead.
	}
	return(true);
}


/// <summary>
/// Tells whether the weapon in a slot of this object fires projectiles that hit flyers.
/// </summary>
bool TechnoClass::Has_Anti_Air_Weapon(int slot) const
{
	WeaponTypeClass const * const weapon = Get_Class_Weapon_Data(slot)->Weapon;
	return(weapon != NULL && weapon->Bullet != NULL && weapon->Bullet->IsAntiAircraft);
}


/***********************************************************************************************
 * TechnoClass::Base_Is_Attacked -- Handle panic response to base being attacked.              *
 *                                                                                             *
 *    This routine is called when the base is being attacked. It will pull units off of the    *
 *    field and send them back to defend the base. This routine will make taking an enemy      *
 *    base much more difficult.                                                                *
 *                                                                                             *
 * INPUT:   enemy -- Pointer to the enemy object that did the damage on the base.              *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   This routine can drastically affect the game play. The computer will probably   *
 *             call off its attacks as a result.                                               *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/25/1995 JLB : Commented.                                                               *
 *   10/15/1996 JLB : Alternates between guard area and attack.                                *
 *   11/01/1996 JLB : Allow recruit of guard area units in multiplay.                          *
 *=============================================================================================*/
void TechnoClass::Base_Is_Attacked(TechnoClass const * enemy)
{
	FootClass * defender[6];
	memset(defender, '\0', sizeof(defender));

	int value[ARRAY_SIZE(defender)];
	memset(value, '\0', sizeof(value));

	int count = 0;
	int weakest = 0;
	int risktotal = 0;

	/*
	**	Humans have to deal with their own base is attacked problems.
	*/
	if (enemy == NULL || House->Is_Ally(enemy) || House->Is_Human_Player() || House->Leads_Own_Army()) {
		return;
	}

	bool const improved = House->Is_Improved_AI();

	// A missile or a spawned craft is gone before a defender gets there, so the Improved Computer AI answers the object that launched it.
	bool const launched = improved && enemy->SpawnOwner != NULL && !enemy->SpawnOwner->IsInLimbo && !House->Is_Ally(enemy->SpawnOwner);
	if (launched) {
		enemy = enemy->SpawnOwner;
	}

	int desired = enemy->Risk() * Rule->ComputerBaseDefenseResponse;

	// The Improved Computer AI also answers aircraft. One with no ThreatPosed, as the Siege Chopper, still gets an answer.
	bool const flyer = improved && enemy->TClass->Is_Flyer();
	if (flyer) {
		desired = std::max(enemy->Risk(), 1) * Rule->ComputerBaseDefenseResponse;
	}

	/*
	**	Don't overreact if this building can defend itself.
	*/
	if (Session.Type == GAME_NORMAL && Is_Weapon_Equipped()) return;

	/*
	**	If the enemy is not an infantry or a unit there is not much we can
	**	do about it.
	*/
	bool const plane = flyer && enemy->RTTI == RTTI_AIRCRAFT && !enemy->TClass->IsSpawned && !enemy->TClass->IsMissileSpawn;
	if (enemy->RTTI != RTTI_INFANTRY && enemy->RTTI != RTTI_UNIT && !plane) {
		return;
	}

	/*
	**	If we are a certain type of building, such as a barrel or land mine,
	**	ignore the attack.
	*/
	if (TClass->IsInsignificant) {
		return;
	}

	/*
	**	If the threat has already been dealt with then we don't need to do
	**	any work. Check for that here.
	*/
	if (enemy->Is_Foot() && ((FootClass *)enemy)->BaseAttackTimer != 0) {
		return;
	}

	/*
	**	We will need units to defend our base.  We need to suspend teams until
	**	the situation has been dealt with. A flyer is left to the free units: few team
	**	members could shoot at it, and one raider must not stop every attack.
	*/
	if (!flyer) {
		TeamClass::Suspend_Teams(Rule->SuspendPriority, House);
	}

	// Considers one foot soldier or vehicle as a defender. Its threat is multiplied by `boost` when this
	// building's own ArchiveTarget is this building, and only a positive threat is when `boost_positive_only` is set.
	auto consider_defender = [&](FootClass * foot, int boost, bool boost_positive_only) {
		if (foot == NULL || !foot->IsActive || foot->Owner() != Owner()) {
			return;
		}

		/*
		**	Never recruit sticky guard units to defend a base.
		*/
		bool basedefense = foot->Team != NULL && foot->Team->Class->IsBaseDefense;
		if (foot->Team != NULL && !basedefense) {
			return;
		}

		if (foot->SlaveOwner != NULL || !foot->IsTeamRecruitable || !foot->Is_Weapon_Equipped() || !foot->IsAutocreateRecruitable ||
				(!foot->Current_Mission_Control().IsRecruitable && Session.Type == GAME_NORMAL)) return;

		// gamemd calls no gatherer, no bunkered vehicle and nothing whose first weapon may not fire at the enemy, range aside
		// (TechnoClass::BaseIsAttacked, 0x708080).
		if (foot->RTTI == RTTI_UNIT && (foot->TClass->IsResourceGatherer || foot->Is_Bunkered())) {
			return;
		}
		int const slot = improved ? foot->What_Weapon_Should_I_Use((AbstractClass *)enemy) : 0;
		if (foot->Can_Fire((AbstractClass *)enemy, slot) == FIRE_ILLEGAL) {
			return;
		}
		if (flyer && !foot->Has_Anti_Air_Weapon(slot)) {
			return;
		}

		auto const can_reach = [foot](TechnoClass const & object) {
			return(Map.Is_Same_Cell_Zone(foot->Destination_Coord().As_Cell(), object.Destination_Coord().As_Cell(), foot->TClass->MZone, foot->Is_Moving_Onto_Bridge(), false, false));
		};

		/*
		**	Don't try to help if the building is on another planet.
		*/
		if (!can_reach(*this)) return;

		// A launcher fires from afar, so the defender must be able to drive up to it. A ship is out of reach of a tank.
		if (launched && !flyer && !can_reach(*enemy)) return;

		/*
		**	Find the amount of threat that this unit can apply to the
		**	enemy.
		*/
		int threat = foot->Rescue_Mission((AbstractClass *)enemy);

		/*
		**	If it can't apply any threat then do just skip it and do not
		**	add it to the list.
		*/
		if (!threat) {
			return;
		}

		/*
		**	Greatly increase the threat value if this unit is already assigned to protect
		**	the target.
		*/
		if ((!boost_positive_only || threat > 0) && ArchiveTarget == this) {
			threat *= boost;
		}

		/*
		**	If the value returned is negative then this unit is already
		**	assigned to fighting the enemy, so subtract its value from
		**	the enemy's desired value.
		*/
		if (threat < 0) {
			desired += threat;
			return;
		}

		if (count < ARRAY_SIZE(defender)) {
			defender[count] = foot;
			value[count] = threat;
			count++;
			return;
		}

		if (threat > weakest) {
			int newweakest = threat;

			for (int lp = 0; lp < count; lp++) {
				if (value[lp] == weakest) {
					value[lp] = threat;
					defender[lp] = foot;
					continue;
				}
				if (value[lp] < newweakest) {
					newweakest = value[lp];
				}
			}
			weakest = newweakest;
		}
	};

	/*
	**	Loop through the infantry, then the units, looking for those who are capable of
	**	going on a rescue mission.
	*/
	int index;
	for (index = 0; index < Infantry.Count() && desired > 0; index++) {
		consider_defender(Infantry[index], 100, false);
	}
	for (index = 0; index < Units.Count() && desired > 0; index++) {
		consider_defender(Units[index], 10, true);
	}

	if (desired > 0) {

		/*
		**	Sort the defenders by value, this doesn't take very long and will
		**	help the closest defenders to respond.
		*/
		int lp;
		for (lp = 0; lp < count - 1; lp ++) {
			for (int lp2 = lp + 1; lp2 < count; lp2++) {
				if (value[lp] < value[lp2]) {

					value[lp] 	^= value[lp2];
					value[lp2]	^= value[lp];
					value[lp]	^= value[lp2];

					FootClass *temp;
					temp				= defender[lp];
					defender[lp]	= defender[lp2];
					defender[lp2]  = temp;
				}
			}
		}

		for (lp = 0; lp < count; lp ++) {
			bool basedefense = defender[lp]->Team != NULL && defender[lp]->Team->Class->IsBaseDefense;
			// A flyer is met at the base, not chased to where it came from.
			if (!flyer && Percent_Chance(66) && !basedefense) {
				defender[lp]->Assign_Mission(MISSION_RESCUE);
				defender[lp]->ArchiveTarget = this;
			} else {
				defender[lp]->Assign_Mission(MISSION_GUARD_AREA);
				defender[lp]->ArchiveTarget = this;
			}
			defender[lp]->Assign_Target((AbstractClass *)enemy);
			if (improved) {
				AUTOTEST_LOG("aidefend %s against %s for %s frame %d\n", defender[lp]->TClass->Name(), enemy->TClass->Name(), TClass->Name(), Frame);
			}
			risktotal += defender[lp]->Risk();
			if (risktotal > desired) {
				break;
			}
		}
	}

	if (risktotal > desired && enemy->Is_Foot()) {
		((FootClass *)enemy)->BaseAttackTimer = TICKS_PER_MINUTE * Rule->BaseDefenseDelay;
	}
}


/***********************************************************************************************
 * TechnoClass::Is_Allowed_To_Retaliate -- Checks object to see if it can retaliate.           *
 *                                                                                             *
 *    This routine is called when this object has suffered some damage and it needs to know    *
 *    if it should fight back. The object that caused the damage is specifed as a parameter.   *
 *                                                                                             *
 * INPUT:   source   -- The points to the object that was the source of the damage applied     *
 *                      to this object.                                                        *
 *                                                                                             *
 * OUTPUT:  bool; Should retaliation occur?                                                    *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   10/19/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
bool TechnoClass::Is_Allowed_To_Retaliate(TechnoClass const * source, WarheadTypeClass const * warhead) const
{
	if (House->Is_Human_Player() && TarCom != NULL) return(false);

	// A CanRetaliate=no type never fires back (TechnoClass::CanRetaliateToAttacker, 0x7087C0).
	if (!TClass->IsCanRetaliate) return(false);

	// Neither a slave nor a miner that keeps slaves fires back (TechnoClass::CanRetaliateToAttacker).
	if (SlaveOwner != NULL || SlaveManager) return(false);

	// A computer object draining power, a controller that cannot take another victim, and a carrier do not fire back
	// either (TechnoClass::CanRetaliateToAttacker, 0x7087C0).
	if (DrainTarget != NULL && !House->Is_Human_Player()) return(false);
	if (CaptureManager.has_value() && CaptureManager->Cannot_Control_Any_More()) return(false);
	if (SpawnManager.has_value()) return(false);

	bool has_navqueue = Is_Foot() && ((FootClass const *)this)->NavCom != NULL;
	if (warhead != NULL && warhead->IsVeinhole && (!has_navqueue || !House->Is_Human_Player())) {
		return(true);
	}

	if (warhead != NULL && warhead->Keys.IsNonprovocative) return(false);

	/*
	**	If there is no source of the damage, then retaliation cannot occur.
	*/
	if (source == NULL) return(false);

	if (source->Is_Spared_After_Capture(this)) return(false);

	/*
	**	If the mission precludes retaliation, then don't retaliate.
	*/
	if (!Current_Mission_Control().IsRetaliate) return(false);

	/*
	**	If the source of the damage is an ally, then retaliation shouldn't
	**	occur either.
	*/
	if (House->Is_Ally(source)) return(false);

	// A victim never fires back at the parasite inside it, which is off the map (TechnoClass::CanRetaliateToAttacker, 0x708ABD).
	if (source == ParasiteEatingMe) return(false);

	// A Mirage that looks like terrain to this house is not fired back at (TechnoClass::CanRetaliateToAttacker, 0x7087C0).
	if (source->RTTI == RTTI_UNIT && static_cast<UnitClass const *>(source)->Is_Disguised_As(House)) return(false);
	// A disguised spy that looks like a soldier of this house is not fired back at (TechnoClass::CanRetaliateToAttacker, 0x7087C0).
	if (source->RTTI == RTTI_INFANTRY && static_cast<InfantryClass const *>(source)->Is_Disguised_As(House)) return(false);

	// A spy that looks like a friend to this house is not fired back at either.
	if (source->Is_Techno() && static_cast<TechnoClass const *>(source)->Looks_Friendly_To(House)) return(false);

	/*
	**	Only objects that have a damaging weapon are allowed to retaliate.
	*/
	if (Combat_Damage() <= 0 || !Is_Weapon_Equipped()) return(false);

	/*
	**	If this is not equipped with a weapon that can attack the molester, then
	**	don't allow retaliation.
	*/
	TechnoTypeClass const * ttype = TClass;
	int which = What_Weapon_Should_I_Use((AbstractClass *)source);

	// A weapon that may not fire at the attacker, range aside, does not fire back (TechnoClass::CanRetaliateToAttacker, 0x7087C0).
	FireErrorType const fire = Can_Fire((AbstractClass *)source, which);
	if (fire == FIRE_ILLEGAL || fire == FIRE_CANT) return(false);

	WeaponDataStruct const * wdata = Get_Class_Weapon_Data(which);
	if (source->Is_Iron_Curtained() && !Acquires_Curtained(*wdata->Weapon)) return(false);
	if (wdata->Weapon->WarheadPtr != NULL &&
		!wdata->Weapon->WarheadPtr->Can_Retaliate(source->Targeting_Armor(wdata->Weapon->WarheadPtr))) {
			return(false);
	}

	/*
	**	Tanya is not allowed to retaliate against buildings in the normal sense while in guard mode. That
	**	is, unless it is owned by the computer. Normally, Tanya can't do anything substantial to a building
	**	except to blow it up.
	*/
	if (House->Is_Human_Player() && source->RTTI == RTTI_BUILDING &&
			(RTTI == RTTI_INFANTRY && ((InfantryTypeClass const *)ttype)->IsBomber || Has_Ability(ABILITY_C4))) {
		return(false);
	}

	if (House->Is_Human_Player() && RTTI == RTTI_UNIT) {
		BuildingTypeClass const * deploys_into = ((UnitClass const *)this)->Class->DeploysInto;
		if (deploys_into != NULL && deploys_into->IsArtillary) {
			return(false);
		}
	}

	/*
	**	If a human house is not allowed to retaliate automatically, then don't
	*/
	if (House->Is_Human_Player() && !Rule->IsSmartDefense && RTTI != RTTI_BUILDING) {
		if (CurrentMission != MISSION_GUARD_AREA && CurrentMission != MISSION_GUARD && CurrentMission != MISSION_PATROL) {
			return(false);
		}
	}

	/*
	**	If this object is part of a team that prevents retaliation then don't allow retaliation.
	*/
	if (Is_Foot() && ((FootClass *)this)->Team != NULL && ((FootClass *)this)->Team->Class->IsSuicide) {
		return(false);
	}

	/*
	**	Compare potential threat of the current target and the potential new target. Don't retaliate
	**	if it is currently attacking the greater threat.
	*/
	if (!House->Is_Human_Player() && TarCom != NULL && TarCom->As_ObjectClass() != NULL
			&& Target_Threat(TarCom->As_ObjectClass()) > Target_Threat((TechnoClass *)source)) {
		return(false);
	}

	/*
	**	All checks passed, so return that retaliation is allowed.
	*/
	return(true);
}


/***********************************************************************************************
 * TechnoClass::Get_Ownable -- Fetches the ownable bits for this object.                       *
 *                                                                                             *
 *    This routine will return the ownable bits for this object. The ownable bits represent    *
 *    the houses that are allowed to own this object.                                          *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns the ownable bits for this object.                                          *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/29/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
int TechnoClass::Get_Ownable(void) const
{
	return(TClass->Get_Ownable());
}


/***********************************************************************************************
 * TechnoClass::Risk -- Fetches the risk associated with this object.                          *
 *                                                                                             *
 *    This routine is called when the risk value for this object needs to be determined.       *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns with the risk value for this object.                                       *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/29/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
int TechnoClass::Risk(void) const
{
	TechnoTypeClass const *ttptr = TClass;
	if (ttptr != NULL) {
		/*
		**	A structure with soldiers inside poses ThreatPerOccupant for each of them; a bunker
		**	with a vehicle in it poses that vehicle's threat (TechnoClass::GetThreatValue, 0x708B40).
		*/
		if (RTTI == RTTI_BUILDING) {
			int const occupants = static_cast<BuildingClass const *>(this)->Occupants.Count();
			if (occupants > 0) {
				return(occupants * Rule->ThreatPerOccupant);
			}
			if (BunkerLinkedItem != NULL) {
				return(BunkerLinkedItem->TClass->Risk);
			}
		}
		return(ttptr->Risk);
	}

	return(0);
}


/// <summary>
/// Moves the threat this structure has added to its cell to what it poses now (TechnoClass::UpdateThreatInCell,
/// 0x70F6E0). It is called when soldiers enter or leave a garrisoned structure.
/// </summary>
void TechnoClass::Update_Threat_In_Cell(void)
{
	if (IsInLimbo) {
		return;
	}
	CellClass * cptr = Get_Cell_Ptr();
	HousesType const owner = Owner();
	cptr->Adjust_Threat(owner, -ThreatPosed);
	ThreatPosed = Risk();
	cptr->Adjust_Threat(owner, ThreatPosed);
}


/***********************************************************************************************
 * TechnoClass::Tiberium_Load -- Fetches the current tiberium load percentage.                 *
 *                                                                                             *
 *    This routine will return the current Tiberium load (expressed as a fixed point fraction) *
 *    that this object currently contains. Typical implementor of this function would be       *
 *    the harvester. Any object that can return a non-zero value should derive from this       *
 *    function in order to return the appropriate value.                                       *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns with the current Tiberium load expressed as a fixed point number.          *
 *          0x0000   = empty                                                                   *
 *          0x0080   = half full                                                               *
 *          0x0100   = full                                                                    *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/29/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
double TechnoClass::Tiberium_Load(void) const
{
	return(0.0);
}


/***********************************************************************************************
 * TechnoClass::Desired_Load_Dir -- Fetches loading parameters for this object.                *
 *                                                                                             *
 *    This routine is called when an object desires to load up on this object. The object      *
 *    desiring to load is specified. The cell that the loading object should move to is        *
 *    determined. The direction that this object should face is also calculated. This routine  *
 *    will be overridden by those objects that can actually load up passengers.                *
 *                                                                                             *
 * INPUT:   object   -- The object that is desiring to load up.                                *
 *                                                                                             *
 *          moveto   -- Reference to the cell that the loading object should move to before    *
 *                      the final load process occurs (this value will be filled in).          *
 *                                                                                             *
 * OUTPUT:  Returns with the direction that the transport object should face.                  *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/29/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
FacingType TechnoClass::Desired_Load_Dir(ObjectClass * , Cell & moveto) const
{
	moveto = CELL_NONE;
	return(FACING_N);
}


/***********************************************************************************************
 * TechnoClass::Pip_Count -- Fetches the number of pips to display on this object.             *
 *                                                                                             *
 *    This routine will return the number of pips to display on this object when the object    *
 *    is selected. The default condition is to return no pips at all. This routine is          *
 *    derived for those objects that can have pips.                                            *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns with the number of pips to display on this object when selected.           *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/29/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
int TechnoClass::Pip_Count(void) const
{
	bool valid = false;
	double maximum, current;
	switch (TClass->PipScale) {

		case PIPSCALE_PASSENGERS:
			current = Cargo.Total_Size();
			maximum = TClass->Max_Passengers();
			valid = true;
			break;

		case PIPSCALE_AMMO:
			current = Ammo;
			maximum = TClass->MaxAmmo;
			valid = true;
			break;

		default:
			return(0);
	}

	if (valid) {
		int retval = TClass->Max_Pips() * (current / maximum) + 0.5;
		if (!retval && current > 0) retval = 1;
		return(retval);
	}

	return(0);
}


/***********************************************************************************************
 * TechnoClass::Fire_Direction -- Fetches the direction projectile fire will take.             *
 *                                                                                             *
 *    This routine will fetch the direction that a fired projectile will take. This is         *
 *    usually the facing of the object's weapon. This routine will be derived for the objects  *
 *    that have their weapon barrel facing a different direction than the body.                *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns with the direction a fired projectile will take.                           *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/29/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
DirType TechnoClass::Fire_Direction(void) const
{
	return(Turret_Facing());
}


/***********************************************************************************************
 * TechnoClass::Response_Select -- Handles the voice response when selected.                   *
 *                                                                                             *
 *    This routine is called when a voice response to a select action is desired. This routine *
 *    should be overridden for any object that actually has a voice response.                  *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   This routine can generate an audio response.                                    *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/29/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
void TechnoClass::Response_Select(void)
{
	// A slave of a Slave Miner answers with its enslaved lines, and a shut-down object with its deactivated lines, as gamemd's TechnoClass::VoiceSelect (0x708EB0) does.
	TypeList<int> const & voices = SlaveOwner != NULL ? TClass->VoiceSelectEnslaved : (IsDeactivated ? TClass->VoiceSelectDeactivated : TClass->VoiceSelect);
	if (voices.Count()) {
		Queue_Voice((VocType)voices.Pick(NonCriticalRandomNumber));
	}
}


/***********************************************************************************************
 * TechnoClass::Response_Move -- Handles the voice response to a movement request.             *
 *                                                                                             *
 *    This routine is called when a voice response to a movement order is desired. This        *
 *    routine should be overridden for any object that actually has a voice response.          *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   This can generate an audio response.                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/29/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
void TechnoClass::Response_Move(void)
{
	if (TClass->VoiceMove.Count()) {
		Queue_Voice((VocType)TClass->VoiceMove.Pick(NonCriticalRandomNumber));
	}
}


/// <summary>
/// Fetches the voice for an attack order on the target from the weapon it would be attacked
/// with and the object's veterancy (TechnoClass::VoiceAttack, 0x7090A0), or VOC_NONE when the
/// type sets none, in which case VoiceAttack answers.
/// </summary>
VocType TechnoClass::Weapon_Attack_Voice(AbstractClass * target) const
{
	if (target == NULL) {
		return(VOC_NONE);
	}
	bool const elite = Veterancy.Is_Elite();

	// The IFV, type FV, answers with VoiceIFVRepair when the weapon it would use repairs (TechnoClass::Weapon_Attack_Voice, 0x7090A0).
	// A vehicle type's own VoiceIFVRepair (Ares) replaces that reply for its type.
	int const which = What_Weapon_Should_I_Use(target);
	WeaponTypeClass const * weapon = Get_Class_Weapon_Data(which)->Weapon;
	if (weapon != NULL && weapon->Attack < 0 && RTTI == RTTI_UNIT) {
		UnitTypeClass const * type = static_cast<UnitClass const *>(this)->Class;
		VocType repair = VOC_NONE;
		if (type->IsVoiceIFVRepairSet) {
			repair = type->VoiceIFVRepair;
		} else if (stricmp(type->Name(), "FV") == 0) {
			repair = Rule->VoiceIFVRepair;
		}
		if (repair != VOC_NONE) {
			return(repair);
		}
	}

	ArmamentKeys const & keys = TClass->Unit.Armament;
	if (which >= 0 && which < (int)keys.Voices.size()) {
		int const own = elite ? keys.EliteVoices[which] : keys.Voices[which];
		if (own != VOC_NONE) {
			return((VocType)own);
		}
	}

	bool const is_first = TClass->Unit.Armament.IsMultiWeapon ? !TClass->Is_Second_Weapon(which) : which == 0;
	VocType const normal = is_first ? TClass->VoicePrimaryWeaponAttack : TClass->VoiceSecondaryWeaponAttack;
	VocType const elite_voice = is_first ? TClass->VoicePrimaryEliteWeaponAttack : TClass->VoiceSecondaryEliteWeaponAttack;
	// In Ares rules an elite object without an elite line for the weapon uses the ordinary one.
	bool const has_line = elite_voice != VOC_NONE || !Are_Ares_Rules();
	return(elite && has_line ? elite_voice : normal);
}


/***********************************************************************************************
 * TechnoClass::Response_Attack -- Handles the voice response when given attack order.         *
 *                                                                                             *
 *    This routine is called when a voice response to an attack order is desired. This routine *
 *    should be overridden for any object that actually have a voice response.                 *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   This can generate an audio response.                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/29/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
void TechnoClass::Response_Attack(void)
{
	if (TClass->VoiceAttack.Count()) {
		Queue_Voice((VocType)TClass->VoiceAttack.Pick(NonCriticalRandomNumber));
	}
}


/// <summary>
/// Whether this object may answer an order or a selection now. During a group order only the
/// first selected object may, as gamemd's MoveFeedback is cleared after the first object is
/// handled; otherwise AllowVoice decides.
/// </summary>
bool TechnoClass::May_Speak(void) const
{
	return(VoiceSpeaker != NULL ? VoiceSpeaker == this : AllowVoice);
}


/// <summary>
/// Puts a voice reply on this object's queue (TechnoClass::QueueVoice, 0x708D90). Only the
/// player's own objects answer, and a reply waiting already is replaced. The reply is played
/// by Voice_AI.
/// </summary>
void TechnoClass::Queue_Voice(VocType voc)
{
	if (voc != VOC_NONE && May_Speak() && House->Is_Player_Control()) {
		QueuedVoice = voc;
	}
}


/// <summary>
/// Plays the waiting reply when this object's own voice channel is idle (TechnoClass::Update, 0x6F9E50). A reply
/// waits for the one still playing, and is dropped when it is the same reply that plays.
/// </summary>
void TechnoClass::Voice_AI(void)
{
	if (QueuedVoice == VOC_NONE) {
		return;
	}
	if (!VoiceChannel.Is_Playing()) {
		PlayedVoice = QueuedVoice;
		VoiceChannel = Play_Unit_Voice(QueuedVoice);
		QueuedVoice = VOC_NONE;
	} else if (PlayedVoice == QueuedVoice) {
		QueuedVoice = VOC_NONE;
	}
}


/// <summary>
/// The reply to a deploy order (TechnoClass::VoiceDeploy, 0x708E00): VoiceDeploy, or VoiceUndeploy from a dug-in soldier.
/// </summary>
VocType TechnoClass::Deploy_Voice(void) const
{
	bool const dug_in = RTTI == RTTI_INFANTRY && static_cast<InfantryClass const *>(this)->Is_Deployed();
	return(dug_in ? TClass->VoiceUndeploy : TClass->VoiceDeploy);
}


/// <summary>
/// Gives the voice reply to an order the player gave (TechnoClass::ClickedMission, 0x6FFBE0). A harvest, enter or
/// capture order uses the type's VoiceHarvest, VoiceEnter or VoiceCapture and falls back to the move voice (capture
/// falls back to VoiceEnter first). A deploy order answers with VoiceDeploy, or VoiceUndeploy from a dug-in soldier.
/// Any other order, such as guard, plays a VoiceSpecialAttack entry, or nothing when that list is empty.
/// </summary>
void TechnoClass::Order_Voice(MissionType mission, AbstractClass * target, AbstractClass const * destination)
{
	switch (mission) {
		case MISSION_HARVEST:
			if (TClass->VoiceHarvest != VOC_NONE) {
				Queue_Voice(TClass->VoiceHarvest);
			} else {
				Response_Move();
			}
			break;

		case MISSION_ATTACK: {
			VocType const weapon_voice = Weapon_Attack_Voice(target);
			if (weapon_voice != VOC_NONE) {
				Queue_Voice(weapon_voice);
			} else {
				Response_Attack();
			}
			break;
		}

		case MISSION_MOVE:
		case MISSION_ATTACK_MOVE:
			// A Carryall sent to a vehicle it can lift answers with its VoicePickup (Phobos).
			if (RTTI == RTTI_AIRCRAFT && static_cast<AircraftClass const *>(this)->Class->IsCarryall && destination != NULL && destination->As_FootClass() != NULL && TClass->Unit.Plane.VoicePickup.Voc != VOC_NONE) {
				Queue_Voice((VocType)TClass->Unit.Plane.VoicePickup.Voc);
				break;
			}
			Response_Move();
			break;

		case MISSION_ENTER:
		case MISSION_EATEN:
			if (BuildingClass const * grinder = destination != NULL && destination->RTTI == RTTI_BUILDING ? static_cast<BuildingClass const *>(destination) : NULL;
				grinder != NULL && grinder->Class->IsGrinding && TClass->Unit.Service.VoiceEnterGrinder.Voc != VOC_NONE) {
				Queue_Voice((VocType)TClass->Unit.Service.VoiceEnterGrinder.Voc);
				break;
			}
			if (TClass->VoiceEnter != VOC_NONE) {
				Queue_Voice(TClass->VoiceEnter);
			} else {
				Response_Move();
			}
			break;

		case MISSION_CAPTURE:
			if (TClass->VoiceCapture != VOC_NONE) {
				Queue_Voice(TClass->VoiceCapture);
			} else if (TClass->VoiceEnter != VOC_NONE) {
				Queue_Voice(TClass->VoiceEnter);
			} else {
				Response_Move();
			}
			break;

		case MISSION_UNLOAD:
			Queue_Voice(Deploy_Voice());
			break;

		default:
			if (TClass->VoiceSpecialAttack.Count() > 0) {
				Queue_Voice((VocType)TClass->VoiceSpecialAttack.Pick(NonCriticalRandomNumber));
			}
			break;
	}
}


/***********************************************************************************************
 * TechnoClass::Target_Something_Nearby -- Handles finding and assigning a nearby target.      *
 *                                                                                             *
 *    This routine will search for a nearby target and assign it to this object's TarCom.      *
 *    The method to use when scanning for a target is controlled by the parameter passed.      *
 *                                                                                             *
 * INPUT:   threat   -- The threat control parameter used to control the range searched. The   *
 *                      only values recognized are THREAT_RANGE and THREAT_AREA.               *
 *                                                                                             *
 * OUTPUT:  Was a suitable target acquired and assigned to the TarCom?                         *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/29/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
bool TechnoClass::Target_Something_Nearby(Coord const & coord, ThreatType threat, bool estimate)
{
	threat = ThreatType(threat & (THREAT_RANGE|THREAT_AREA));

	// An existing target is kept unless Target_And_Estimate_Damage gave it up as an on-the-move choice that is now out of reach.
	/*
	**	If there is no target, then try to find one and assign it as
	**	the target for this unit.
	*/
	// A slave never picks a target on its own (TechnoClass::CanPassiveAcquireTargets, 0x7091D0).
	if (TarCom == NULL && SlaveOwner == NULL) {
		Perf_Count(PERF_COUNT_SCAN_TARGETING);
		AbstractClass * best = Greatest_Threat(threat, coord, false);
		if (TClass->IsDistributedFire) {
			best = Distributed_Target();
		}

		// A scan that finds nothing assigns nothing (0x709957). InfantryClass::Assign_Target drops the path, and a soldier
		// that searches a new one after every scan can turn back and forth between two cells for good.
		if (best != NULL) {
			Assign_Target(best);
		}

		// A target chosen by a scan that takes the estimate (TechnoClass::TargetAndEstimateDamage, 0x709820) takes this
		// object's estimated damage at once, unless the weapon is inaccurate. A DistributedFire object takes no estimate.
		if (estimate && !TClass->IsDistributedFire && TarCom != NULL && TarCom->Is_Techno() && Is_Weapon_Equipped()) {
			WeaponTypeClass const * weapon = Weapon_Against(TarCom);
			if (weapon != NULL && weapon->Bullet != NULL && !weapon->Bullet->IsInaccurate) {
				TechnoClass * estimate_target = (TechnoClass *)TarCom;
				estimate_target->EstimatedHealth -= Estimated_Damage(estimate_target, weapon);
			}
		}
	}

	/*
	**	Return with answer to question: Does this unit now have a target?
	*/
	return(TarCom != NULL);
}


// Restarts the targeting timer, then takes the estimate-enabled target scan for an object without a target
// (TechnoClass::TargetAndEstimateDamage, 0x709820). The targeting delays of Phobos replace the timer's delay.
bool TechnoClass::Target_And_Estimate_Damage(Coord const & coord, ThreatType threat)
{
	TargetingTimer = Targeting_Delay(*this) + Random_Pick(0, 2);

	if (TClass->TechnoKeys->IsTargetingOwnPosition) {
		Assign_Target(TClass->TechnoKeys->IsTargetingItself ? static_cast<AbstractClass *>(this) : Get_Cell_Ptr());
		return(TarCom != NULL);
	}

	// A target the on-the-move scan chose is given up when the weapon cannot fire at it or reach it. A carrier
	// whose weapon is merely disabled recalls its spawn and keeps the target.
	if (TarCom != NULL && IsOpportunityTarget) {
		FireErrorType const error = Can_Fire(TarCom, What_Weapon_Should_I_Use(TarCom));
		if (error == FIRE_CANT && SpawnManager) {
			SpawnManager->Reset_Target();
		} else if (error == FIRE_ILLEGAL || error == FIRE_CANT || error == FIRE_RANGE) {
			Assign_Target(NULL);
		}
	}

	return(Target_Something_Nearby(coord, threat, true));
}


/// <summary>
/// Whether this object may take a target on its own. The port of TechnoClass::CanPassiveAcquireTargets (0x7091D0).
/// </summary>
/// <returns>bool; False for a warping object, a slave, a CanPassiveAquire=no type, an occupiable structure with no
/// occupant, an engineer under a human owner, an object whose capture control is spent, or an unarmed object.</returns>
bool TechnoClass::Can_Passive_Acquire_Targets(void)
{
	if (TemporalImUsing.has_value() && TemporalImUsing->Target != NULL) {
		return(false);
	}
	if (SlaveOwner != NULL || !TClass->IsCanPassiveAquire) {
		return(false);
	}
	if (RTTI == RTTI_BUILDING) {
		BuildingClass const * building = static_cast<BuildingClass const *>(this);
		if (building->Class->IsCanBeOccupied && building->Occupants.Count() == 0) {
			return(false);
		}
	}
	bool const capture_spent = CaptureManager.has_value() && CaptureManager->Cannot_Control_Any_More();
	if (RTTI == RTTI_INFANTRY && static_cast<InfantryClass const *>(this)->Class->IsEngineer && House->Is_Human_Player()) {
		return(false);
	}
	return(!capture_spent && Is_Weapon_Equipped());
}


/// <summary>
/// Whether this object may scan for a target on the move. The port of TechnoClass::CanOpportunityFire (0x709290).
/// The special-unit clause of the gamemd function is not ported, and its balloon clause is ported for soldiers only.
/// </summary>
/// <returns>bool; True for a computer's aggressive, non-suicide team member on a move order with no target; otherwise
/// the object must pass Can_Passive_Acquire_Targets, and a type without OpportunityFire scans only on the guard mission.</returns>
bool TechnoClass::Can_Opportunity_Fire(void)
{
	if (TarCom == NULL && !House->Is_Human_Player() && Mission == MISSION_MOVE && Is_Aggressive_Team_Member(this)) {
		return(true);
	}
	if (!Can_Passive_Acquire_Targets()) {
		return(false);
	}
	// A BalloonHover soldier that has flown to its destination hovers on its move order, and scans from there whether or
	// not its type has OpportunityFire once its destination is the cell it is over (gamemd 0x709290). A Rocketeer
	// idles this way; a Kirov or Siege Chopper takes the same test in gamemd, but we keep them on their move order.
	if (Mission == MISSION_MOVE && RTTI == RTTI_INFANTRY && TClass->IsBalloonHover && static_cast<FootClass const *>(this)->NavCom == &Map[Get_Cell()]) {
		return(true);
	}
	if (Mission == MISSION_GUARD) {
		if (!TClass->IsCanPassiveAquireGuard) {
			return(false);
		}
		if (!TClass->IsCanPassiveAquireCloak && (TClass->IsCloakable || IsCloakable || Has_Ability(ABILITY_CLOAK))) {
			return(false);
		}
	}
	if (!TClass->IsOpportunityFire) {
		if (Mission != MISSION_GUARD) {
			return(false);
		}
		// An object about to use an AreaFire second weapon, such as a dug-in Desolator, looks for no target. A SprayAttack type is asked
		// about its first weapon instead (TechnoClass::vt_entry_3E4, 0x70DD70).
		int const area = TClass->IsSprayAttack ? 0 : 1;
		WeaponTypeClass const * weapon = Get_Class_Weapon_Data(area)->Weapon;
		if (weapon != NULL && weapon->IsAreaFire && What_Weapon_Should_I_Use(TarCom) == area) {
			return(false);
		}
	}
	return(true);
}


/// <summary>
/// Shortens the wait to the next area scan (gamemd 0x70F770, which a lost target and the end of a teleport's wait or hold
/// both run): with more than 10 frames left on the targeting timer, outside scenario set-up, it restarts at a random 4 to 8 frames.
/// </summary>
void TechnoClass::Shorten_Targeting_Delay(void)
{
	if (TargetingTimer.Value() > 10 && !ScenarioInit) {
		TargetingTimer = Random_Pick(4, 8);
	}
}


/// <summary>
/// The opportunity re-target that a warp runs when it ends. The port of TechnoClass::OpportunityFire (0x709480).
/// </summary>
/// <returns>bool; True if the range scan found a target. The scan restarts the targeting timer.</returns>
bool TechnoClass::Opportunity_Fire(void)
{
	if (!Can_Opportunity_Fire()) {
		return(false);
	}
	return(Target_And_Estimate_Damage(PositionCoord, THREAT_RANGE));
}


/***********************************************************************************************
 * TechnoClass::Exit_Object -- Causes specified object to leave this object.                   *
 *                                                                                             *
 *    This routine is called when there is an attached object that should detach and leave     *
 *    this object. Typical of this would be the refinery and APC.                              *
 *                                                                                             *
 * INPUT:   object   -- The object that is trying to leave this object.                        *
 *                                                                                             *
 * OUTPUT:  Was the object successfully launched from this object? Failure might indicate that *
 *          there is insufficient room to detach the specified object.                         *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/24/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
int TechnoClass::Exit_Object(TechnoClass *)
{
	return(0);
}


/***********************************************************************************************
 * TechnoClass::Is_Ready_To_Random_Animate -- Determines if the object should random animate.  *
 *                                                                                             *
 *    This will examine this object to determine if it is time and ready to perform some       *
 *    kind of random animation.                                                                *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  bool; Is it time to perform an random animation?                                   *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   10/19/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
bool TechnoClass::Is_Ready_To_Random_Animate(void) const
{
	return(IdleTimer == 0);
}


/***********************************************************************************************
 * TechnoClass::Assign_Destination -- Assigns movement destination to the object.              *
 *                                                                                             *
 *    This routine is called when the object needs to have a new movement destination          *
 *    assigned. This routine must be overridden since at this level, movement is not allowed.  *
 *                                                                                             *
 * INPUT:   destination -- The destination to assign to this object.                           *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/24/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
void TechnoClass::Assign_Destination(AbstractClass *, bool)
{
}


/***********************************************************************************************
 * TechnoClass::Enter_Idle_Mode -- Object enters its default idle condition.                   *
 *                                                                                             *
 *    This routine is called when the object should intelligently revert to an idle state.     *
 *    Typically this routine is called after some mission has completed. This routine must     *
 *    be overridden by the various object types. It is located at this level merely to provide *
 *    a virtual function entry point.                                                          *
 *                                                                                             *
 * INPUT:   initial  -- Is this called when the unit just leaves a factory or is initially     *
 *                      or is initially placed on the map?                                     *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/24/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
bool TechnoClass::Enter_Idle_Mode(bool, bool)
{
	return(false);
}


/// <summary>
/// Draws the ring of a selected vehicle, soldier or aircraft whose type sets RadialIndicatorRadius, in the
/// type's RadialColor or, when that is black, the owner's color. A structure draws its own.
/// </summary>
void TechnoClass::Draw_Radial_Indicator(void) const
{
	if (RTTI == RTTI_BUILDING || TClass->RadialIndicatorRadius <= 0.0 || !House->Is_Player_Control()) {
		return;
	}
	RGBClass color = TClass->RadialColor;
	if (color.Get_Red() == 0 && color.Get_Green() == 0 && color.Get_Blue() == 0) {
		color = House_Display_RGB(House);
	}
	TacticalMap->Draw_Range_Ring(Center_Coord(), TClass->RadialIndicatorRadius, color);
}


/// <summary>
/// Prints a short label in a black box edged in a house's color, as gamemd does for an object's control
/// group number and its primary tag (TechnoClass::DrawPipScalePips, 0x709A90, and DrawExtraInfo, 0x70AA60).
/// </summary>
/// <param name="point">The label's top-left corner, or the middle of its top edge when centered.</param>
static void Draw_House_Label(HouseClass const * house, char const * text, Point2D const & point, bool centered, Rect const & cliprect)
{
	ColorScheme * scheme = Text_Scheme(ColorSchemes[(house->Scheme >= 0 && house->Scheme < ColorSchemes.Count()) ? house->Scheme : 0]);
	FontClass const * font = Font_From_TPF(TextPrintType(TPF_EFNT));
	int width = 0;
	int lines = 1;
	for (char const * line = text; ; ) {
		char const * end = strpbrk(line, "\r\n");
		width = std::max(width, font->String_Pixel_Width(end != NULL ? std::string(line, end).c_str() : line));
		if (end == NULL) break;
		lines++;
		line = end + 1;
	}
	Rect const box((centered ? point.X - width / 2 : point.X) - 1, point.Y, width + 2, font->Get_Height() * lines);
	LogicalSurface->Fill_Rect(cliprect, box, scheme->Converter->Convert_Pixel(BLACK));
	LogicalSurface->Draw_Rect(cliprect, box, scheme->Converter->Convert_Pixel(scheme->Color));
	Simple_Text_Print(text, *LogicalSurface, cliprect, point, scheme, TBLACK, TextPrintType(TPF_EFNT|TPF_FULLSHADOW|(centered ? TPF_CENTER : 0)), 1);
}


InsigniaPicture TechnoClass::Insignia_Shown(int rank, TechnoTypeClass const * type) const
{
	TechnoTypeClass const & shown = type != NULL ? *type : *TClass;
	int const passengers = shown.IsPassengersBySize ? Cargo.Total_Size() : Cargo.How_Many();
	return(Insignia_Picture(shown.Insignia, shown.InsigniaByState, rank, passengers, CurrentWeaponNumber));
}


/// <summary>
/// Draws the rank insignia of a veteran, an elite or a below-rookie object. It is drawn
/// whether or not the object is selected, so the caller is responsible for testing that the
/// player may see the object.
/// </summary>
/// <param name="bottomleft">The point the cargo pips would run from.</param>
/// <param name="center">The point the insignia is placed beside.</param>
void TechnoClass::Draw_Insignia(Point2D const & bottomleft, Point2D const & center, Rect const & rect) const
{
	ShapeSet const * pips1 = (ShapeSet const *)Class_Of()->PipShapes;

	// Players not allied with the owner see the insignia only when the type or EnemyInsignia allows it; observers see every one.
	bool const is_observer = PlayerPtr != NULL && PlayerPtr->IsObserver;
	TechnoTypeClass const * type = TClass;
	HouseClass const * owner = House;
	// A player a disguise deceives sees the insignia of what it shows, and none on a vehicle that looks like a tree (Phobos).
	if (Are_Phobos_Rules() && !is_observer && !Is_Disguise_Blinking_To_Player(*House)) {
		if (Is_Shown_In_Disguise()) {
			type = DisguiseType;
			owner = DisguiseHouse;
		} else if (RTTI == RTTI_UNIT && PlayerPtr != NULL && !House->Is_Ally(PlayerPtr) && static_cast<UnitClass const *>(this)->Is_Shown_As_Terrain_To(View_House())) {
			return;
		}
	}
	bool const showenemy = type->InsigniaShowEnemy < 0 ? Rule->IsEnemyInsignia : type->InsigniaShowEnemy != 0;
	if (!showenemy && PlayerPtr != NULL && !is_observer && !owner->Is_Ally(PlayerPtr)) {
		return;
	}

	int veterancy_shape = PIP_NONE;
	int rank = 0;
	if (Veterancy.Is_Veteran()) {
		veterancy_shape = PIP_VETERAN;
		rank = 1;
	}
	if (Veterancy.Is_Elite()) {
		veterancy_shape = PIP_ELITE;
		rank = 2;
	}
	if (Veterancy.Is_Dumbass()) {
		veterancy_shape = PIP_DUMBASS;
		rank = -1;
	}
	if (rank >= 0) {
		InsigniaPicture const picture = Insignia_Shown(rank, type);
		if (picture.Shapes != NULL) {
			pips1 = picture.Shapes;
		}
		if (picture.Frame >= 0) {
			veterancy_shape = picture.Frame;
		}
	}
	if (veterancy_shape != PIP_NONE) {
		Draw_Pip(pips1, veterancy_shape, center + Insignia_Place(*this), rect);
	}
}


/***********************************************************************************************
 * TechnoClass::Draw_Pips -- Draws the transport pips and other techno graphics.               *
 *                                                                                             *
 *    This routine is used to render the small transportation pip (occupant feedback graphic)  *
 *    used for transporter object. It will also display if the techno object is "primary"      *
 *    if necessary.                                                                            *
 *                                                                                             *
 * INPUT:   x,y   -- The pixel coordinate for the center of the first pip. Subsequent pips     *
 *                   are drawn rightward.                                                      *
 *                                                                                             *
 *          window-- The window that pip clipping is relative to.                              *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   08/08/1995 JLB : Created.                                                                 *
 *   10/06/1995 JLB : Displays the team group number.                                          *
 *   09/10/1996 JLB : Medic hack for red pip.                                                  *
 *=============================================================================================*/
void TechnoClass::Draw_Pips(Point2D const & bottomleft, Point2D const & center, Rect const & rect) const
{
	Point2D const offset = Pip_Step(*this);
	Point2D xy = bottomleft + Point2D(6, -1);

	ShapeSet const * pip_shapes = (ShapeSet const *)Class_Of()->PipShapes;
	ShapeSet const * pips2 = (ShapeSet const *)Class_Of()->Pip2Shapes;

	// A structure on the Tiberium scale, a refinery or a silo, shows no pips and no group number
	// (TechnoClass::DrawPipScalePips, 0x709A90). Under Ares rules one that stores ore shows how full it is.
	if (RTTI == RTTI_BUILDING && TClass->PipScale == PIPSCALE_TIBERIUM) {
		if (((BuildingClass const *)this)->Shows_Storage_Pips()) {
			Draw_Tiberium_Pips(xy, offset, pip_shapes, rect);
		}
		return;
	}

	if (RTTI != RTTI_BUILDING) {
		xy = bottomleft + Point2D(-5, 0);
		pip_shapes = pips2;
	}
	if (RTTI == RTTI_INFANTRY) {
		xy.X += 11;
	}

	Draw_Spawner_Pips(xy, pip_shapes, rect);

	Draw_Occupant_Pips(xy, offset, pip_shapes, rect);

	/*
	**	Transporter type objects have a different graphic representation for the pips. The
	**	pip color represents the type of occupant. TechnoClass::DrawPipScalePips (0x709A90)
	**	lays the row out from the end: the first passenger takes the last pips, one pip for each
	**	point of size, with a soldier's own color leading and the pips behind it white, and a
	**	vehicle blue. A structure that absorbs its owner's units shows one pip per passenger.
	*/
	if (TClass->Max_Passengers() > 0) {
		Draw_Passenger_Pips(xy, offset, pip_shapes, rect);
	} else {

		/*
		**	Display number of how many attached objects there are. This is also used
		**	to display the fullness rating for a harvester.
		*/
		int pips = Pip_Count();

		/*
		**	Check if it's a harvester, to show the right type of pips for the
		**	various minerals it could have harvested.
		*/
		if (RTTI != RTTI_BUILDING && TClass->PipScale == PIPSCALE_TIBERIUM) {
			Draw_Tiberium_Pips(xy, offset, pip_shapes, rect);
		}

		/*
		**	A mind controller shows a pip for each unit it may hold, lit for each one it does hold, and
		**	after them a red pip while it holds more than that, white as the overload strikes.
		*/
		else if (TClass->PipScale == PIPSCALE_MINDCONTROL) {
			Draw_Mind_Control_Pips(xy, offset, pip_shapes, rect);
		}

		else if (TClass->PipScale == PIPSCALE_AMMO) {
			Draw_Ammo_Pips(pips, xy, offset, pips2, rect);
		}
		/*
		**
		*/
		else if (TClass->PipScale == PIPSCALE_CHARGE) {
			Draw_Charge_Pips(pips, xy, offset, pip_shapes, rect);
		}
	}

	// Show that the owner's hospitals mend soldiers and organic vehicles, or its machine shops other vehicles, with a cross
	// or a spanner that blinks while this one is hurt (TechnoClass::DrawPipScalePips, 0x709A90).
	Draw_Gained_Healing(*this, xy, bottomleft, rect);

	/*
	**	Display whether this unit is a leader unit or not.
	*/
	if (RTTI != RTTI_BUILDING) {
		Draw_Text_Overlay(bottomleft + Point2D(-10, 10), bottomleft, rect);
	}

	/*
	**	Display what group this unit belongs to. This corresponds to the team
	**	number assigned with the <CTRL> key.
	*/
	Draw_Group_Number(bottomleft, rect);
}


void TechnoClass::Draw_Spawner_Pips(Point2D const & xy, ShapeSet const * pip_shapes, Rect const & rect) const
{
	/*
	**	A spawner shows one pip for each missile or aircraft it can launch, lit while that one is
	**	docked (TechnoClass::DrawPipScalePips, 0x709A90).
	*/
	if (TClass->SpawnsNumber > 0) {
		TechnoDrawKeys const & keys = TClass->DrawKeys;
		if (!keys.IsShowingSpawnPips) {
			return;
		}
		DrawVisualKeys const & rules = Rule->DrawVisuals;
		Point2D const step(keys.SpawnPipSize.value_or(RTTI == RTTI_BUILDING ? rules.StructurePipSize : rules.PipSize));
		Point2D const first = xy + Point2D(keys.SpawnPipOffset);
		int const docked = SpawnManager ? SpawnManager->Docked_Count() : 0;
		for (int index = 0; index < TClass->SpawnsNumber; index++) {
			Draw_Pip(pip_shapes, index < docked ? keys.SpawnPipFrame : keys.EmptySpawnPipFrame, first + step * index, rect);
		}
	}
}


void TechnoClass::Draw_Occupant_Pips(Point2D const & xy, Point2D const & offset, ShapeSet const * pip_shapes, Rect const & rect) const
{
	if (RTTI == RTTI_BUILDING) {
		BuildingClass const * building = (BuildingClass const *)this;
		if (building->Class->IsShowOccupantPips) {
			for (int index = 0; index < building->Class->MaxNumberOccupants; index++) {
				PipEnum pip = PIP_PERSON_EMPTY;
				if (index < building->Occupants.Count() && building->Occupants[index] != NULL) {
					pip = building->Occupants[index]->Class->OccupyPip;
				}
				Draw_Pip(pip_shapes, pip, xy + offset * index, rect);
			}
		}
	}
}


void TechnoClass::Draw_Passenger_Pips(Point2D const & xy, Point2D const & offset, ShapeSet const * pip_shapes, Rect const & rect) const
{
	int const count = std::max(Class_Of()->Max_Pips(), 0);
	std::vector<int> slots(count, PIP_EMPTY);
	bool const absorber = RTTI == RTTI_BUILDING && ((BuildingClass const *)this)->Class->Is_Absorber();
	CargoClass const & held = absorber ? ((BuildingClass const *)this)->Held_Cargo() : Cargo;

	ObjectClass const * object = held.Attached_Object();
	int last = absorber ? 0 : held.Total_Size() - 1;
	for (int passengers = 0; object != NULL && passengers < held.How_Many(); passengers++, object = object->Next) {
		int const shape = object->RTTI == RTTI_INFANTRY ? (int)((InfantryClass const *)object)->Class->Pip : (object->RTTI == RTTI_UNIT ? 5 : 1);
		if (absorber) {
			if (last < count) slots[last] = object->RTTI == RTTI_INFANTRY ? shape : (object->RTTI == RTTI_UNIT ? 4 : 1);
			last++;
			continue;
		}
		if (object->RTTI == RTTI_INFANTRY || object->RTTI == RTTI_UNIT) {
			for (int extra = (int)(object->TClass->Size - 1.0); extra > 0; extra--) {
				if (last >= 0 && last < count) slots[last] = PIP_WHITE;
				last--;
			}
		}
		if (last >= 0 && last < count) slots[last] = shape;
		last--;
	}

	// A gunner's pip stands on its own, followed by a gap of two pips before the passengers'.
	int first = 0;
	Point2D gap(0, 0);
	if (TClass->IsGunner && count > 0) {
		Draw_Pip(pip_shapes, slots[0], xy, rect);
		first = 1;
		gap = offset * 2;
	}
	for (int index = first; index < count; index++) {
		Draw_Pip(pip_shapes, slots[index], xy + gap + offset * index, rect);
	}
}


void TechnoClass::Draw_Tiberium_Pips(Point2D const & xy, Point2D const & offset, ShapeSet const * pip_shapes, Rect const & rect) const
{
	// Gems fill the row first, in blue, then the other kinds of Tiberium in yellow, each rounded to
	// whole pips as TechnoClass::DrawPipScalePips (0x709A90) does, unless Phobos keys or rules order them.
	std::vector<int> const frames = Tiberium_Pip_Frames(*this, Class_Of()->Max_Pips());
	for (int index = 0; index < (int)frames.size(); index++) {
		Draw_Pip(pip_shapes, frames[index], xy + offset * index, rect);
	}
}


void TechnoClass::Draw_Mind_Control_Pips(Point2D const & xy, Point2D const & offset, ShapeSet const * pip_shapes, Rect const & rect) const
{
	if (CaptureManager) {
		int const count = CaptureManager->Max_Nodes();
		int const held = CaptureManager->Used_Slots();
		for (int index = 0; index < count; index++) {
			Draw_Pip(pip_shapes, index < held ? 1 : 0, xy + offset * index, rect);
		}
		if (CaptureManager->Is_Overloading()) {
			Draw_Pip(pip_shapes, CaptureManager->Is_Overload_Pip_Lit() ? 3 : 4, xy + offset * count, rect);
		}
	}
}


void TechnoClass::Draw_Ammo_Pips(int pips, Point2D const & xy, Point2D const & offset, ShapeSet const * pips2, Rect const & rect) const
{
	// TechnoClass::DrawPipScalePips (0x709A90). Without PipWrap, a pip is drawn for each shot held. With it, the pips
	// form PipWrap columns of rows; a column shows the fullest row it reaches (frame 15 and up) or the empty frame 14.
	// Phobos draws the row 3 pixels lower, and a wrapped one a step further on.
	TechnoDrawKeys const & keys = TClass->DrawKeys;
	bool const is_phobos = Are_Phobos_Rules();
	int const wrap = TClass->PipWrap;
	int const count = Class_Of()->Max_Pips();
	Point2D const first = xy + Point2D(keys.AmmoPipOffset) - Point2D(0, is_phobos ? 0 : 3);
	if (wrap == 0) {
		int const last = keys.EmptyAmmoPipFrame >= 0 ? count : std::min(count, pips);
		for (int index = 0; index < last; index++) {
			Draw_Pip(pips2, index < pips ? keys.AmmoPipFrame : keys.EmptyAmmoPipFrame, first + offset * index, rect);
		}
	} else if (wrap > 0) {
		for (int column = 0; column < wrap; column++) {
			int const frame = PhobosDrawRules::Wrapped_Ammo_Frame(column, wrap, count / wrap, Ammo, keys.AmmoPipWrapFrame);
			Draw_Pip(pips2, frame, first + offset * (is_phobos ? column + 1 : column), rect);
		}
	}
}


void TechnoClass::Draw_Charge_Pips(int pips, Point2D const & xy, Point2D const & offset, ShapeSet const * pip_shapes, Rect const & rect) const
{
	for (int index = 0; index < Class_Of()->Max_Pips(); index++) {
		Draw_Pip(pip_shapes, index < pips ? 1 : 0, xy + offset * index, rect);
	}
}


void TechnoClass::Draw_Group_Number(Point2D const & bottomleft, Rect const & rect) const
{
	if (Group >= 0 && Group < 10) {
		int group = Group+1;

		if (group == 10) group = 0;

		char group_text[12];
		sprintf(group_text, "%d", group < 10 ? group : 0);

		Point2D offset = UIControls.Group_Number_Offset(RTTI, Class_Of()->Max_Pips() != 0);
		Draw_House_Label(House, group_text, bottomleft + offset, false, rect);
	}
}


/// <summary>
/// Draws the text that is overlaid on top of the object.
/// This routine handles the power output and drain figures shown against a building that
/// generates power, and the "Primary" tag worn by a leader object. The tag is abbreviated
/// when the building is too narrow to carry the whole word.
/// </summary>
/// <param name="point2">The point the text is centered on.</param>
void TechnoClass::Draw_Text_Overlay(Point2D const & point1, Point2D const & point2, Rect const & cliprect) const
{
	// A primary building shows its tag instead of the power figures (DrawExtraInfo, 0x70AA60).
	if (RTTI == RTTI_BUILDING && !IsLeader && ((BuildingClass*)this)->Class->Power > 0) {
		char buffer[128];
		sprintf(buffer, Fetch_String(TXT_POWER_DRAIN), House->Power_Output(), House->Power_Drain());
		Draw_House_Label(House, buffer, point2, true, cliprect);
	}

	/*
	**	Display whether this unit is a leader unit or not.
	*/
	if (IsLeader) {
		int pritext = TXT_PRIMARY;

		if (RTTI == RTTI_BUILDING) {
			if (((BuildingClass *)this)->Class->Width() == 1) {
				pritext = TXT_PRI;
			}
		}
		Draw_House_Label(House, Fetch_String(pritext), point2, true, cliprect);
	}
}


/***********************************************************************************************
 * TechnoClass::Find_Docking_Bay -- Searches for a close docking bay.                          *
 *                                                                                             *
 *    This routine will be used to find a building that can serve as a docking bay. The        *
 *    closest building that qualifies will be returned. If no building could be found then     *
 *    return with NULL.                                                                        *
 *                                                                                             *
 * INPUT:   b  -- The structure type to look for.                                              *
 *                                                                                             *
 *          friendly -- Allow searching for allied buildings as well.                          *
 *                                                                                             *
 * OUTPUT:  Returns with a pointer to the building that can serve as the best docking bay.     *
 *                                                                                             *
 * WARNINGS:   This routine might return NULL even if there are buildings of the specified     *
 *             type available. This is the case when the building(s) are currently busy and    *
 *             cannot serve as a docking bay at the moment.                                    *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/18/1995 JLB : Created.                                                                 *
 *   08/13/1995 JLB : Recognizes the "IsLeader" method of building preference.                 *
 *=============================================================================================*/
BuildingClass * TechnoClass::Find_Docking_Bay(BuildingTypeClass const * b, bool friendly, bool unoccupied) const
{
	BuildingClass * best = 0;

	/*
	**	First check to see if there are ANY buildings of the specified
	**	type in this house's inventory. If not, then don't bother to scan
	**	for one.
	*/
	if (House->BQuantity.Value(b->HeapID) != 0) {
		long long bestval = -1;

		/*
		**	Loop through all the buildings and find the one that matches the specification
		**	and is willing to dock with this object.
		*/
		for (int index = 0; index < Buildings.Count(); index++) {
			BuildingClass * building = Buildings[index];

			// The zone is that of the building's middle, as gamemd's (0x4DEE80): the corner cell of one on the map's edge may be out of play.
			/*
			**	Check to see if the building qualifies (preliminary scan).
			*/
			if (building != NULL &&
				(friendly ? building->House->Is_Ally(this) : building->House == House) &&
				!building->IsInLimbo &&
				building->Class == b &&
				(!unoccupied || building->Has_Free_Link(this)) &&
				(RTTI == RTTI_AIRCRAFT || Map.Is_Same_Cell_Zone(Destination_Coord().As_Cell(), building->Center_Coord().As_Cell(), TClass->MZone, Is_Moving_Onto_Bridge(), false, false)) &&
				((TechnoClass *)this)->Transmit_Message(RADIO_CAN_LOAD, building) == RADIO_ROGER) {

				/*
				**	If the building qualifies and this building is better than the
				**	last qualifying building (as rated by distance), then record
				**	this building and keep scanning.
				*/
				long long dist = Dock_Distance(building);
				if (bestval == -1 || dist < bestval || building->IsLeader) {
					best = building;
					bestval = dist;
				}
			}
		}
	}
	return(best);
}


/// <summary>
/// Measures the squared distance from this object to a building between their Location coordinates,
/// as FootClass::FindCloserDockBuilding (0x4DEE80) does, held wide enough not to overflow on any map.
/// </summary>
/// <param name="building">The building the distance is measured to.</param>
/// <returns>long long; The squared distance in leptons.</returns>
long long TechnoClass::Dock_Distance(BuildingClass const * building) const
{
	long long const dx = PositionCoord.X - building->PositionCoord.X;
	long long const dy = PositionCoord.Y - building->PositionCoord.Y;
	return((dx * dx) + (dy * dy));
}


/// <summary>
/// Finds the nearest building of any type in the list that will take this object; a tie keeps
/// the earlier type.
/// </summary>
/// <param name="friendly">Allow an allied house's buildings too.</param>
/// <param name="unoccupied">Refuse a building that is already in radio contact.</param>
/// <param name="distance">Optional; receives the distance in leptons when a building is found.</param>
/// <returns>The building, or NULL.</returns>
BuildingClass * TechnoClass::Find_Docking_Bay(TypeList<BuildingTypeClass const *> const & list, bool friendly, bool unoccupied, long long * distance) const
{
	BuildingClass * best = NULL;
	long long bestval = -1;

	for (int index = 0; index < list.Count(); index++) {
		BuildingClass * building = Find_Docking_Bay(list[index], friendly, unoccupied);
		if (building != NULL) {
			long long dist = Dock_Distance(building);
			if (best == NULL || bestval == -1 || dist < bestval || building->IsLeader) {
				best = building;
				bestval = dist;
			}
		}
	}

	if (best != NULL && distance != NULL) {
		*distance = bestval;
	}
	return(best);
}


/***********************************************************************************************
 * TechnoClass::Find_Exit_Cell -- Finds an appropriate exit cell for this object.              *
 *                                                                                             *
 *    This routine is called when an object would like to exit from this (presumed) transport. *
 *    A suitable cell should be returned by this routine. The specified object will probably   *
 *    be unloaded at that cell.                                                                *
 *                                                                                             *
 * INPUT:   techno   -- Pointer to the object that would like to unload. This is used to       *
 *                      determine suitability for placement.                                   *
 *                                                                                             *
 * OUTPUT:  Returns with the cell that is recommended for object exit.                         *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   08/12/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
Cell TechnoClass::Find_Exit_Cell(TechnoClass const *) const
{
	return(Docking_Coord().As_Cell());
}


/***********************************************************************************************
 * TechnoClass::Refund_Amount -- Returns with the money to refund if this object is sold.      *
 *                                                                                             *
 *    This routine is used by the selling back mechanism in order to credit the owning house   *
 *    with some refund credits. The value returned is the credits to refund to the owner.      *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns with the credits to refund to the owner.                                   *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   08/13/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
int TechnoClass::Refund_Amount(void) const
{
	return(TClass->Refund(House, false));
}


/// <summary>
/// The strength against aircraft that the computer player's base planning weighs. A
/// building takes the AntiAirValue its type sets; anything else is worth nothing, as in
/// Yuri's Revenge.
/// </summary>
int TechnoClass::Anti_Air(void) const
{
	if (RTTI == RTTI_BUILDING) {
		return(((BuildingClass const *)this)->Class->AntiAirValue);
	}
	return(0);
}


/// <summary>
/// The strength against vehicles that the computer player's base planning weighs, taken
/// from a building type's AntiArmorValue; anything that is not a building is worth nothing.
/// </summary>
int TechnoClass::Anti_Armor(void) const
{
	if (RTTI == RTTI_BUILDING) {
		return(((BuildingClass const *)this)->Class->AntiArmorValue);
	}
	return(0);
}


/// <summary>
/// The strength against infantry that the computer player's base planning weighs, taken
/// from a building type's AntiInfantryValue; anything that is not a building is worth nothing.
/// </summary>
int TechnoClass::Anti_Infantry(void) const
{
	if (RTTI == RTTI_BUILDING) {
		return(((BuildingClass const *)this)->Class->AntiInfantryValue);
	}
	return(0);
}


/***********************************************************************************************
 * TechnoClass::Look -- Performs a look around (map reveal) action.                            *
 *                                                                                             *
 *    This routine will reveal the map around this object.                                     *
 *                                                                                             *
 * INPUT:   incremental -- This parameter can enable a more efficient map reveal logic.        *
 *                         If it is absolutely known that the object has only moved one        *
 *                         cell from its previous location that it performed a Look() at,      *
 *                         then set this parameter to TRUE. It will only perform the look      *
 *                         check on the perimeter cells.                                       *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   This routine is slow, try to call it only when necessary.                       *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   03/14/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
void TechnoClass::Look(bool incremental, bool dontmap)
{
	assert(!IsInLimbo);

	// Gamemd's TechnoClass::UpdateSight (0x70AF50) returns for a MultiplayPassive owner in every game type.
	if (IsLocked && !House->Class->IsMultiplayPassive) {
		int const sight_increase = Get_Sight_Bonus(Get_Coord());
		if (sight_increase > SightIncrease) {
			incremental = false;
		}
		SightIncrease = sight_increase;

		int const sight_range = Look_Range();
		if (sight_range) {
			Look_Around(sight_range, incremental, dontmap);
		}
	}
}


/// <summary>
/// How many cells this object sees from where it is, with the increases for its height and its veterancy.
/// </summary>
int TechnoClass::Look_Range(void) const
{
	char const increase = Get_Sight_Bonus(Get_Coord());		// As wide as SightIncrease, which a look keeps it in.
	int const range = TClass->SightRange * (increase * 0.01 + 1.0);
	return(Has_Ability(ABILITY_SIGHT) && Rule->VeteranSight != 0.0 ? VeteranRules::Multiplied(range, Rule->VeteranSight) : range);
}


/// <summary>
/// The houses this object's looks uncover ground for: its owner, the owner of a limpet on it, and for a mobile object each
/// house whose spy infiltrated a SpyEffect.RevealRadar structure of the owner (Ares).
/// </summary>
HouseSet TechnoClass::Look_Houses(void) const
{
	HouseSet houses = LimpetType;
	houses.Set(House);
	if (Is_Foot() && House->UnitsRevealedTo.Any()) {
		for (int index = 0; index < Houses.Count(); index++) {
			if (House->UnitsRevealedTo[Houses[index]]) {
				houses.Set(Houses[index]);
			}
		}
	}
	return(houses);
}


/// <summary>
/// Reveals the map around this object to each house of Look_Houses, its owner first.
/// </summary>
void TechnoClass::Look_Around(int sight_range, bool incremental, bool dontmap)
{
	Map.Sight_From(PositionCoord, sight_range, Own_Look_Viewers(), incremental, dontmap);

	HouseSet const houses = Look_Houses();
	for (int index = 0; index < Houses.Count(); index++) {
		if (Houses[index] != House && houses[Houses[index]]) {
			Map.Sight_From(PositionCoord, sight_range, Houses[index], incremental, dontmap);
		}
	}
}


/// <summary>
/// Does this object keep the ground it sees in sight while it stays, as gamemd's UpdateSight (0x70AF50) counts it on each cell?
/// An aircraft does not; its looks (0x41ADF0) uncover the ground and give it up at once.
/// </summary>
bool TechnoClass::Keeps_Watch(void) const
{
	return(IsActive && !IsInLimbo && IsLocked && RTTI != RTTI_AIRCRAFT && !House->Class->IsMultiplayPassive);
}


/// <summary>
/// Rocks the object in reaction to a nearby jolt.
/// This routine is called when something goes off near a voxel object, and it works out
/// how hard and in which direction the object should tip. A heavy object shrugs the jolt
/// off, and one far enough away is not disturbed at all.
/// </summary>
/// <param name="coord">Where the jolt came from.</param>
/// <param name="force">How violent the jolt was.</param>
/// <param name="direct">True for a DirectRocker jolt, which keeps the full forward tip. An area jolt halves it.</param>
void TechnoClass::Rock(Coord const & coord, float force, bool direct)
{
	if (TClass->Voxel.VoxLib != NULL && !TClass->Voxel.VoxLib->Load_Failed()) {
		Coord pos = PositionCoord;
		Vector3 vec1;
		vec1.X = pos.X - coord.X;
		vec1.Y = coord.Y - pos.Y;
		vec1.Z = pos.Z - coord.Z;
		Vector3 vec2 = vec1;

		// gamemd reads its trig tables here, and the sign test below depends on their rounding (TechnoClass::vt_entry_3D8, 0x70B280).
		double const theta = (double)(PrimaryFacing.Current().Facing - 0x3FFF) * -9.587672516830327e-05;
		double sangle = Gamemd_Sine(theta);
		double cangle = Gamemd_Cosine(theta);

		float dist1 = vec1.Length();

		float scale = (float)((0.04f - (double)dist1 * 0.000025f) * force / TClass->Weight);

		if (fabs(dist1) >= 0.00002 && scale >= 0.01f) {
			if (scale > 0.05f) {
				scale = 0.05f;
			}

			vec2.Z = 0.0;
			vec1 = Normalize(vec2);

			dist1 = (float)(vec1.X * cangle + vec1.Y * sangle);
			vec2.X = (float)-(vec1.Z * sangle);
			vec2.Y = (float)+(vec1.Z * cangle);
			vec2.Z = (float)((vec1.X * sangle) - (vec1.Y * cangle));
			float dist2 = vec2.Length();
			// This flips the sign of dist2, so it decides which way the object
			// rocks, and that reaches the multiplayer checksum.
			if (fabs(cangle * dist1 - sangle * dist2 - vec1.X) > 0.0002 || fabs(cangle * dist2 + sangle * dist1 - vec1.Y) > 0.0002) {
				dist2 = -dist2;
			}
			// The area jolt halves the forward tip (TechnoClass::vt_entry_3D8, 0x70B280, its third argument 0).
			RockingForwardsPerFrame = (float)((double)dist1 * scale / (direct ? 1.0 : 2.0));
			RockingSidewaysPerFrame = (float)-((double)dist2 * scale);
		}
	}
}


// A DirectRocker-linked unit settles back by FallBackCoefficient * 0.002 a frame inside 90 degrees and falls outward by 0.002 beyond it.
static float Linked_Rocking_Rate(float rate, bool was_positive, bool beyond_right_angle)
{
	double const settle = (double)Rule->FallBackCoefficient * 0.002;
	if (was_positive) {
		return((float)(rate + (beyond_right_angle ? 0.002 : -settle)));
	}
	return((float)(rate + (beyond_right_angle ? -0.002 : settle)));
}


// An unlinked unit's tilt rate eases back toward level, and beyond 90 degrees it pushes the other way (TechnoClass::vt_entry_41C, 0x70B570).
// "growing_ease" is the easing while the tilt still grows: 0.002 for a sideways tilt, 0.005 for a forward one (0x70BB3D, 0x70BBCD).
static float Unlinked_Rocking_Rate(float rate, bool was_positive, bool beyond_right_angle, double growing_ease)
{
	double const settle = 0.0050000002374872565;
	if (was_positive) {
		if (beyond_right_angle) {
			return((float)(rate + 0.002));
		}
		return((float)(rate - (rate > 0.0f ? growing_ease : settle)));
	}
	if (beyond_right_angle) {
		return((float)(rate - 0.002));
	}
	return((float)(rate + (rate < 0.0f ? growing_ease : settle)));
}


// The tilt stops at the limit only when the previous frame was still inside it; a unit already past the limit or 90 degrees over keeps tipping.
static void Clamp_Rocking_Tilt(float & angle, float & rate, float previous, float limit, bool beyond_right_angle)
{
	if (beyond_right_angle) {
		return;
	}
	if (angle > limit && previous < limit) {
		angle = limit;
		rate = 0.0f;
	} else if (angle < -limit && previous > -limit) {
		angle = -limit;
		rate = 0.0f;
	}
}


/// <summary>
/// Ends the DirectRocker link on both units, so neither keeps a pointer to the other.
/// </summary>
void TechnoClass::Clear_Direct_Rocker_Link(void)
{
	if (DirectRockerLinkedUnit != NULL) {
		Set_Ref(DirectRockerLinkedUnit, DirectRockerLinkedUnit->DirectRockerLinkedUnit, NULL);
		Set_Ref(this, DirectRockerLinkedUnit, NULL);
	}
}


/// <summary>
/// Handles the rocking of the object for one frame.
/// This routine tips the object a little further along whatever rocking motion it was
/// given, holds it back from tipping over entirely, and then eases it toward level again
/// so the disturbance dies away. An object that is sinking ignores all of this and simply
/// keels forward.
/// </summary>
void TechnoClass::Rocking_AI(void)
{
	bool sideways_was_positive = AngleRotatedSideways > 0.00002;
	bool sideways_was_negative = AngleRotatedSideways < -0.00002;
	bool sideways_beyond_right_angle = AngleRotatedSideways > DEG_TO_RAD(90) || AngleRotatedSideways < -DEG_TO_RAD(90);
	bool const linked = DirectRockerLinkedUnit != NULL;

	// A sinking object tips by 0.01 a frame, the way its body faces (TechnoClass, 0x70B570).
	if (IsSinking) {
		if (std::fabs(AngleRotatedForwards) < (float)DEG_TO_RAD(45)) {
			int const facing = PrimaryFacing.Current().As_Dir8();
			AngleRotatedForwards += (facing >= 1 && facing <= 5) ? 0.01 : -0.01;
		}
		return;
	}

	if (IsRocking || IsCrashing) {
		AngleRotatedForwards += RockingForwardsPerFrame;
		AngleRotatedSideways += RockingSidewaysPerFrame;
		// A crashing balloon hover object cannot roll past 45 degrees either way or pitch past 45 degrees nose down.
		if (TClass->IsBalloonHover) {
			AngleRotatedForwards = std::max(AngleRotatedForwards, (float)-DEG_TO_RAD(45));
			AngleRotatedSideways = std::clamp(AngleRotatedSideways, (float)-DEG_TO_RAD(45), (float)DEG_TO_RAD(45));
		}
		return;
	}

	if (RockingSidewaysPerFrame != 0.0f) {

		float const previous = AngleRotatedSideways;
		AngleRotatedSideways += RockingSidewaysPerFrame;

		if (!linked) {
			Clamp_Rocking_Tilt(AngleRotatedSideways, RockingSidewaysPerFrame, previous, (float)DEG_TO_RAD(45), sideways_beyond_right_angle);
		}

		if (linked) {
			RockingSidewaysPerFrame = Linked_Rocking_Rate(RockingSidewaysPerFrame, sideways_was_positive, sideways_beyond_right_angle);
		} else {
			RockingSidewaysPerFrame = Unlinked_Rocking_Rate(RockingSidewaysPerFrame, sideways_was_positive, sideways_beyond_right_angle, 0.002f);
		}

	} else {
		AngleRotatedSideways = 0.0f;
	}

	if ((sideways_was_positive && AngleRotatedSideways < 0.00002) || (sideways_was_negative && AngleRotatedSideways > -0.00002)) {
		RockingSidewaysPerFrame = 0.0f;
		AngleRotatedSideways = 0.0f;
	}

	bool forwards_was_positive = AngleRotatedForwards > 0.00002;
	bool forwards_was_negative = AngleRotatedForwards < -0.00002;
	bool forwards_beyond_right_angle = AngleRotatedForwards > DEG_TO_RAD(90) || AngleRotatedForwards < -DEG_TO_RAD(90);

	if (RockingForwardsPerFrame != 0.0f) {

		float const previous = AngleRotatedForwards;
		AngleRotatedForwards += RockingForwardsPerFrame;

		float angle = (float)DEG_TO_RAD(45);

		FootClass *foot = As_FootClass();
		if (foot != NULL && ((FootClass *)this)->IsCrushing) {
			angle = (float)DEG_TO_RAD(18);
		}

		if (!linked) {
			Clamp_Rocking_Tilt(AngleRotatedForwards, RockingForwardsPerFrame, previous, angle, forwards_beyond_right_angle);
		}

		if (linked) {
			RockingForwardsPerFrame = Linked_Rocking_Rate(RockingForwardsPerFrame, forwards_was_positive, forwards_beyond_right_angle);
		} else {
			RockingForwardsPerFrame = Unlinked_Rocking_Rate(RockingForwardsPerFrame, forwards_was_positive, forwards_beyond_right_angle, 0.0050000002374872565);
		}
	} else {
		AngleRotatedForwards = 0.0f;
	}

	if ((forwards_was_positive && AngleRotatedForwards < 0.00002) || (forwards_was_negative && AngleRotatedForwards > -0.00002)) {
		RockingForwardsPerFrame = 0.0f;
		AngleRotatedForwards = 0.0f;
	}

	// A unit tipped past a half turn in either direction is destroyed (TechnoClass::vt_entry_41C, 0x70BC23). An unlinked unit gets here when further blasts rock it on from the 45 degree limit.
	if (AngleRotatedSideways > 3.1415927f || AngleRotatedSideways < -3.1415927f || AngleRotatedForwards > 3.1415927f || AngleRotatedForwards < -3.1415927f) {
		int damage = TClass->MaxStrength;
		Take_Damage(damage, 0, Rule->C4Warhead, NULL, true, false);

		// The debug mode's invulnerable cheat and an Unkillable effect keep the unit alive. It then stands level again, where its tilt
		// would otherwise grow faster every frame for the rest of the game.
		if (IsActive && Strength > 0) {
			Clear_Direct_Rocker_Link();
			AngleRotatedSideways = 0.0f;
			AngleRotatedForwards = 0.0f;
			RockingSidewaysPerFrame = 0.0f;
			RockingForwardsPerFrame = 0.0f;
		}
	}
}


/// <summary>
/// Fetches the point to aim at in order to lead the target.
/// Firing at where a moving target stands is a good way to miss it. This routine guesses
/// where the target will have got to by the time the shot arrives, so that the weapon can
/// be aimed ahead of it instead. A target that is standing still needs no such courtesy.
/// </summary>
/// <returns>Returns with the coordinate to aim at. If there is no target at all, COORD_NONE
/// is returned.</returns>
Coord TechnoClass::Predict_Target_Coord(void) const
{
	Coord coord = COORD_NONE;

	if (TarCom != NULL) {
		coord = TarCom->As_Coord();
		if (TarCom != NULL && TarCom->RTTI == RTTI_UNIT) {
			UnitClass * unit = (UnitClass *)TarCom;
			if (unit != NULL && unit->Locomotion->Is_Moving()) {
				int speed = unit->Current_Speed();
				int distance = Distance(TarCom);
				WeaponTypeClass const * weapon = PrimaryWeapon;
				if (weapon != NULL) {
					int travel = (distance / (static_cast<int>(weapon->MaxSpeed) * 0.9) * speed);
					double dir = unit->PrimaryFacing.Current().As_Radian();
					coord.Y -= Sim_Sin(dir) * travel;
					coord.X += Sim_Cos(dir) * travel;
				}
			}
		}
	}
	return(coord);
}


/// <summary>
/// Returns a per-object cloaking/predator animation offset.
/// Computed as (object ID + PredatorOffset) modulo 400.
/// </summary>
/// <returns>Predator effect offset in the range 0-399.</returns>
int TechnoClass::Get_Predator_Offset(void) const
{
	return((Fetch_ID() + (int)PredatorOffset) % 400);
}


/// <summary>
/// Should this object mend a little of its damage now?
/// Only objects that can heal themselves qualify, whether by their nature or by the grace
/// of veterancy, and only while they are hurt and still under their healing ceiling. The
/// healing is doled out on a slow tick, so this routine says no far more often than it
/// says yes.
/// </summary>
/// <returns>bool; Should the object self heal this frame?</returns>
bool TechnoClass::Should_Self_Heal_Now(void) const
{
	if (!TClass->IsSelfHealing) {
		if (!Has_Ability(ABILITY_SELF_HEAL)) {
			return(false);
		}
	}
	// An aircraft killed in the air flies on until it lands, and both the descent and the
	// kill on contact test for zero strength.
	if (Strength <= 0) {
		return(false);
	}
	if (Strength >= TClass->MaxStrength) {
		return(false);
	}
	if (SelfHealDelayTimer > 0) {
		return(false);
	}
	if ((Frame % std::max((int)(TClass->Self_Heal_Rate() * TICKS_PER_MINUTE), 1)) != 0) {
		return(false);
	}
	int rank = Veterancy.Is_Elite() ? 2 : Veterancy.Is_Veteran() ? 1 : 0;
	return(HealthRatio > TClass->Self_Heal_Cap(rank) ? false : true);
}


/// <summary>
/// Lists the members every techno object carries.
/// </summary>
/// <param name="stream">The stream carrying the members.</param>
void TechnoClass::Serialize(SaveStreamClass & stream)
{
	BASECLASS::Serialize(stream);
	FlasherClass::Serialize(stream);
	StageClass::Serialize(stream);

	stream.Serialize(ActLike);
	stream.Serialize(Cargo);
	stream.Serialize(Veterancy);
	stream.Serialize(ArmorBias);
	stream.Serialize(FirepowerBias);
	stream.Serialize(IdleTimer);
	stream.Serialize(RadarFlashTimer);
	stream.Serialize(SelfHealDelayTimer);
	stream.Serialize(TargetingTimer);
	stream.Serialize(IsOpportunityTarget);
	stream.Serialize(IronCurtainTimer);
	stream.Serialize(IronTintTimer);
	stream.Serialize(IronTintStage);
	stream.Serialize(CurrentRank);
	stream.Serialize(CaptureManager);
	stream.Serialize(MindControlledBy);
	stream.Serialize(IsPermaControlled);
	stream.Serialize(CountedAsOwnedInfantry);
	stream.Serialize(OriginallyOwnedByHouse);
	stream.Serialize(MindControlledByHouse);
	stream.Serialize(SpawnManager);
	stream.Serialize(SpawnOwner);
	stream.Serialize(SlaveManager);
	stream.Serialize(SlaveOwner);
	stream.Serialize(BunkerLinkedItem);
	stream.Serialize(ThreatCandidates);
	stream.Serialize(AttackedTargets);
	stream.Serialize(DiskLaser);
	stream.Serialize(AttachedEffects);
	stream.Serialize(Shield);
	if (stream.Is_Loading() && (AttachedEffects.Count() > 0 || !AttachedEffects.Phobos.Is_Empty() || Shield.Has_Idle_Anim())) {
		Track_Anim_Holder(this);
	}
	stream.Serialize(PassengerDeletion);
	stream.Serialize(LocomotorTarget);
	stream.Serialize(LocomotorSource);
	stream.Serialize(DirectRockerLinkedUnit);
	stream.Serialize(IsAttackedByLocomotor);
	stream.Serialize(IsLetGoByLocomotor);
	stream.Serialize(IsCrashing);
	stream.Serialize(LetGoBy);
	stream.Serialize(LetGoByHouse);
	stream.Serialize(ThreatPosed);
	stream.Serialize(AirstrikeReadyFrame);
	stream.Serialize(AirstrikePlanes);
	stream.Serialize(AirstrikeMarkedBy);
	stream.Serialize(AirstrikeMarkedTarget);
	stream.Serialize(AirstrikeTarget);
	stream.Serialize(AirstrikeMarkTimer);
	stream.Serialize(AirstrikeTintTimer);
	stream.Serialize(AirstrikeTintStage);
	stream.Serialize(DrainTarget);
	stream.Serialize(DrainingMe);
	stream.Serialize(DrainAnim);
	if (stream.Is_Loading()) {
		if (DrainAnim != NULL) {
			Track_Anim_Holder(this);
		}
		DrainsExist = true;
		AirstrikesExist = true;
	}
	stream.Serialize(CurrentWeaponNumber);
	stream.Serialize(CurrentTurretNumber);
	stream.Serialize(ChargeTurretDelay);
	if (stream.Revision() >= PHOBOS_KEYS_REVISION) {
		FiringState.Serialize(stream);
		stream.Serialize(IsDriverKilled);
		TechnoState->Serialize(stream);
		if (stream.Is_Loading() && FiringState.Is_Anim_Holder()) {
			Track_Anim_Holder(this);
		}
	}
	stream.Serialize(CurrentGattlingStage);
	stream.Serialize(GattlingValue);
	stream.Serialize(TurretAnimFrame);
	stream.Serialize(LastFireFrame);
	stream.Serialize(Transporter);
	stream.Serialize(IsInOpenToppedTransport);
	stream.Serialize(TemporalImUsing);
	stream.Serialize(WarpedBy);
	stream.Serialize(IsBeingWarpedOut);
	stream.Serialize(ParasiteImUsing);
	stream.Serialize(ParasiteEatingMe);
	stream.Serialize(ParasiteLeapFrame);
	stream.Serialize(OldTeam);
	stream.Serialize(DisguiseType);
	stream.Serialize(DisguiseHouse);
	stream.Serialize(BombOwner);
	stream.Serialize(BombHouse);
	stream.Serialize(BombPlantFrame);
	stream.Serialize(BombDetonateFrame);
	stream.Serialize(IsDeathBomb);
	stream.Serialize(BombWeapon);
	stream.Serialize(IsBerzerk);
	stream.Serialize(BerzerkDuration);
	stream.Serialize(IsForceShielded);
	// The radar measures it again after a load.
	if (!stream.Is_Steady()) {
		stream.Serialize(RadarPos);
	}
	stream.Serialize(SpiedBy);
	stream.Serialize(Group);
	stream.Serialize(ArchivedTarget);
	stream.Serialize(House);
	stream.Serialize(Cloak);
	stream.Serialize(CloakingDevice);
	stream.Serialize(CloakDelay);
	stream.Serialize(PredatorOffset);
	stream.Serialize(TarCom);
	stream.Serialize(SuspendedTarCom);
	stream.Serialize(PitchAngle);
	stream.Serialize(Arm);
	stream.Serialize(Ammo);
	stream.Serialize(Reload);
	stream.Serialize(PurchasePrice);
	stream.Serialize(ParticleSystems);
	stream.Serialize(Wave);
	stream.Serialize(AngleRotatedSideways);
	stream.Serialize(AngleRotatedForwards);
	stream.Serialize(RockingSidewaysPerFrame);
	stream.Serialize(RockingForwardsPerFrame);
	stream.Serialize(EnteredByInfType);
	stream.Serialize(PilotsKilled);
	stream.Serialize(Storage);
	stream.Serialize(Door);
	stream.Serialize(BarrelPitch);
	stream.Serialize(PrimaryFacing);
	stream.Serialize(SecondaryFacing);
	stream.Serialize(BurstIndex);
	stream.Serialize(RadialFireIndex);
	stream.Serialize(SprayIndex);
	stream.Serialize(IsBurstResetPending);
	stream.Serialize(BurstResetTimer);
	stream.Serialize(AutoDeathFrame);
	stream.Serialize(IsAutoDeathPending);
	stream.Serialize(IsAutoDeathTracked);
	stream.Serialize(IsPermaDisguiseRemoved);
	stream.Serialize(TargetingLaserTimer);
	stream.Serialize(SoundRandomSeed);
	// Drawing sets the waterline row, so it is the player's view and no part of the game state.
	if (!stream.Is_Steady()) {
		stream.Serialize(SinkingYOffset);
	}
	stream.Serialize(IsSinking);
	stream.Serialize(IsNeedingRescue);
	stream.Serialize(IsUseless);
	stream.Serialize(IsTickedOff);
	stream.Serialize(IsCloakable);
	stream.Serialize(IsLeader);
	stream.Serialize(IsALoaner);
	stream.Serialize(IsLocked);
	stream.Serialize(IsTethered);
	stream.Serialize(IsOwnedByPlayer);
	stream.Serialize(DiscoveredBy);
	stream.Serialize(IsALemon);
	stream.Serialize(UnusedCooldown);
	stream.Serialize(Unused1);
	stream.Serialize(SightIncrease);
	stream.Serialize(IsTeamRecruitable);
	stream.Serialize(IsAutocreateRecruitable);
	// The radar tracks every object again after a load.
	if (!stream.Is_Steady()) {
		stream.Serialize(IsRadarTracked);
	}
	stream.Serialize(IsInTransport);
	stream.Serialize(IsRocking);
	stream.Serialize(IsOnPatrol);
	stream.Serialize(IsOnWaypointPatrol);
	stream.Serialize(NearbyObject);
	stream.Serialize(StunDuration);
	if (stream.Revision() >= COMPUTER_AI_REVISION) {
		stream.Serialize(DeathCrate);
	}
	stream.Serialize(WeaponsDisabledFrames);
	stream.Serialize(IsDeactivated);
	stream.Serialize(LimpetType);
	stream.Serialize(LimpetSpeedFactor);
	// ActionLineTimer -- static, shared by every object rather than owned by one.
	// ActionLines
	// TalkBubbleType
	// TalkBubbleOwner
	// TalkBubbleTimer
	// BodyShape
	stream.Serialize(TurretRecoil);
	stream.Serialize(BarrelRecoil);
	if (stream.Revision() >= PHOBOS_KEYS_REVISION) {
		stream.Serialize(BlastAnimWait);
		stream.Serialize(ControlledThreatFrame);
		stream.Serialize(UnitState);
	}
}


/// <summary>
/// Adds this object's state to the running game CRC.
/// This routine serves the multiplayer sync check. Every value that must agree between the
/// machines playing the game is folded in, so that a desynchronization is caught on the
/// frame it happens rather than long afterwards.
/// </summary>
void TechnoClass::Compute_CRC(CRCEngine & crc) const
{
	BASECLASS::Compute_CRC(crc);
	crc(Group);
	crc(ActLike);
	crc(ArmorBias);
	crc(FirepowerBias);
	AttachedEffects.Compute_CRC(crc);
	Shield.Compute_CRC(crc);
	PassengerDeletion.Compute_CRC(crc);
	crc((int)IdleTimer);
	crc((int)TargetingTimer);
	SpiedBy.Compute_CRC(crc);
	if (OldTeam != NULL) crc(OldTeam->Fetch_ID());
	if (DirectRockerLinkedUnit != NULL) crc(DirectRockerLinkedUnit->Fetch_ID());
	crc(Cloak);
	crc((int)CloakDelay);
	crc(PredatorOffset);
	crc(PitchAngle);
	crc((int)Arm);
	crc(Ammo);
	crc((int)Reload);
	crc(PurchasePrice);
	crc(BurstIndex);
	crc(RadialFireIndex);
	crc(SprayIndex);
	crc(IsBurstResetPending);
	crc((int)BurstResetTimer);
	crc(AngleRotatedSideways);
	crc(AngleRotatedForwards);
	crc(RockingSidewaysPerFrame);
	crc(RockingForwardsPerFrame);
	crc(IsSinking);
	crc(IsNeedingRescue);
	crc(IsUseless);
	crc(IsTickedOff);
	crc(IsCloakable);
	crc(IsLeader);
	crc(IsALoaner);
	crc(IsLocked);
	crc(IsTethered);
	if (Session.Type == GAME_NORMAL || Session.Type == GAME_SKIRMISH) {
		crc(IsOwnedByPlayer);
	}
	DiscoveredBy.Compute_CRC(crc);
	crc(IsALemon);
	crc(StunDuration);
	crc(WeaponsDisabledFrames);
	crc(UnusedCooldown);
	crc(Unused1);
	crc(SightIncrease);
	LimpetType.Compute_CRC(crc);
	crc(ThreatPosed);
	crc(ChargeTurretDelay);
	if (OriginallyOwnedByHouse != NULL) crc(OriginallyOwnedByHouse->HeapID);
	if (MindControlledByHouse != NULL) crc(MindControlledByHouse->HeapID);
	if (LetGoBy != NULL) crc(LetGoBy->Fetch_ID());
	if (LetGoByHouse != NULL) crc(LetGoByHouse->HeapID);
}


/***********************************************************************************************
 * TechnoClass::Is_Allowed_To_Recloak -- Can this object recloak?                              *
 *                                                                                             *
 *    Determine is this object can recloak now and returns that info. Usually the answer is    *
 *    yes, but it can be overridden be derived classes.                                        *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  bool; Can this object recloak now? (presumes it has the ability to cloak)          *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/29/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
bool TechnoClass::Is_Allowed_To_Recloak(void) const
{
	// A Phobos ForceDecloak effect keeps the object from cloaking while it lasts.
	if (AttachedEffects.Phobos.Any_Active(&EffectTypeClass::IsForceDecloak)) {
		return(false);
	}
	if (IsCloakable || AttachedEffects.Is_Cloakable()) {
		return(true);
	}
	return(false);
}


/// <summary>
/// Sets the object's archived (saved/secondary) target.
/// </summary>
/// <param name="target">Object to store as the archived target.</param>
void TechnoClass::Assign_Archive_Target(AbstractClass * target)
{
	Set_Ref(this, ArchivedTarget, target);
}


/// <summary>
/// Is this object standing on raised ground?
/// An object up a hill or on a bridge is drawn higher up the screen than its own cell, so
/// it appears to be standing in a different cell than the one it really occupies.
/// </summary>
/// <returns>bool; Is the object on raised ground?</returns>
bool TechnoClass::Is_On_Elevation(void) const
{
	Cell cell = TacticalMap->Coord_To_Cell(Get_Coord());
	return(cell != Get_Cell());
}


/// <summary>
/// Returns the object's current weed (tiberium weed) load.
/// Base implementation always returns 0; overridden by derived classes that carry weed.
/// </summary>
/// <returns>Current weed load (always 0.0 in this base implementation).</returns>
double TechnoClass::Weed_Load(void) const
{
	return(0.0);
}


/// <summary>
/// Damages everything a railgun beam passes through.
/// A railgun does not merely hit what it was aimed at -- it punches a line clean through
/// the world, and anything standing close enough to that line takes the weapon's ambient
/// damage as well. The beam is stopped by the first ground high enough to be in its way,
/// and it may bring a fragile cliff down where it strikes.
/// </summary>
/// <param name="coord">Where the beam is fired from.</param>
/// <param name="abstract">What is being fired at. The beam ends at its center and it always
/// takes damage, whether or not the beam actually passed over it.</param>
/// <param name="weapon">The weapon supplying the ambient damage and the warhead.</param>
/// <returns>Returns with the point the beam came to rest at -- the blocking ground, or the
/// target's own center if nothing got in the way.</returns>
Coord TechnoClass::Railgun_Beam_Damage(Coord & coord, AbstractClass *abstract, WeaponTypeClass *weapon)
{
	Coord center = abstract->Center_Coord();

	bool target_found = false;
	// AmbientDamage.IgnoreTarget and AmbientDamage.Warhead (Phobos).
	bool const spares_target = weapon->Keys.IsAmbientSparingTarget.value_or(Rule->WeaponDefault.IsAmbientSparingTarget);
	WarheadTypeClass const * const warhead = weapon->Keys.AmbientWarhead != NULL ? weapon->Keys.AmbientWarhead : weapon->WarheadPtr;

	Cell final_cell = coord.As_Cell();
	Vector3 start(coord.X, coord.Y, coord.Z);
	Vector3 end(center.X, center.Y, center.Z);

	Coord final_impact = coord;

	Vector3 delta = end - start;
	DynamicVectorClass<ObjectClass *> targets;

	for (int i = 0; i < RAILGUN_STEPS; i++) {
		final_impact = Lerp(coord, center, i * (1.0f / (RAILGUN_STEPS - 1)));

		if (final_impact.As_Cell() != final_cell) {
			final_cell = final_impact.As_Cell();
			CellClass *cptr = &Map[final_cell];

			TechnoClass *optr = (TechnoClass *)cptr->Cell_Occupier(cptr->IsUnderBridge && final_impact.Z >= LEVEL_LEPTON_H * (cptr->Height + BRIDGE_CELL_HEIGHT));

			while (optr != NULL) {
				if (optr != this) {
					if (optr == abstract) {
						target_found = true;
					}
					if (optr->Is_Techno()) {
						float distance = 0.0f;
						if (optr->RTTI != RTTI_BUILDING) {
							/*
							 * Measure the perpendicular distance from the object to the beam
							 * line: cross the offset to the object with the beam direction,
							 * cross the result back with the beam direction to get a vector
							 * perpendicular to the beam, then project the offset onto it
							 * and normalize.
							 */
							Coord obj_coord = optr->PositionCoord;
							Vector3 obj(obj_coord.X, obj_coord.Y, obj_coord.Z);
							Vector3 off = obj - start;
							Vector3 cross = Vector3::Cross_Product(off, delta);
							Vector3 perp = Vector3::Cross_Product(cross, delta);
							float dot = perp * off;
							distance = fabs(dot / perp.Length());
						}

						if ((distance < Rule->RailgunDamageRadius || optr == abstract) && !(spares_target && optr == abstract)) {
							if (targets.Count() == 0 || targets.ID(optr) == -1) {
								targets.Add(optr);
							}
						}
					}
				}
				optr = (TechnoClass *)optr->Next;
			}

			/// We hit a cell higher than the impact point, halt gathering targets.
			if (Map.Get_Height_GL(final_impact) > final_impact.Z) {
				/// If the impact was a cell and contains a collapseable cliff, try to collapse it.
				if (Map[final_impact].Is_Tile_Destroyable_Cliff()) {
					if (Percent_Chance(Rule->CollapseChance)) {
						Map.Collapse_Cliff(&Map[final_impact]);
					}
				}
				return(final_impact);
			}
		}
	}

	CellClass *cptr = (CellClass *)abstract;

	if (!target_found && !spares_target) {
		ObjectClass *obj = dynamic_cast<ObjectClass *>(abstract);

		if (obj != NULL) {
			if (targets.Count() == 0 || targets.ID(obj) == -1) {
				targets.Add(obj);
			}
		}
	}

	// gamemd lifts a hit of no damage to one point (0x701900), so a beam without AmbientDamage adds a point to its own shot. Real Mental
	// Omega, under Ares, shows the shot's damage alone.
	bool const beam_hurts = weapon->AmbientDamage != 0 || !Are_Ares_Rules();
	for (int j = 0; j < targets.Count() && beam_hurts; j++) {
		int damage = weapon->AmbientDamage;
		targets[j]->Take_Damage(damage, 0, warhead, this);
	}

	/// If the impact was a cell and contains a collapseable cliff, try to collapse it.
	if (cptr->RTTI == RTTI_CELL && cptr->Is_Tile_Destroyable_Cliff()) {
		if (Percent_Chance(Rule->CollapseChance)) {
			Map.Collapse_Cliff(cptr);
		}
	}

	return(center);
}


/// <summary>
/// Adds this object to the radar's tracking list.
/// This routine is used so that the radar can tell what is standing at any given radar
/// pixel without having to search every object in the game.
/// </summary>
void TechnoClass::Radar_Track(void)
{
	Map.Radar_Track(this, RadarPos);
	FOUNDATION_LIST const & extra = Map.Unit_Blip_Extra();
	for (int i = 0; i < extra.Count(); i++) {
		Map.Radar_Track_Pixel(this, RadarPos + extra[i]);
	}
	IsRadarTracked = true;
}


/// <summary>
/// Removes this object from the radar's tracking list.
/// </summary>
void TechnoClass::Radar_Untrack(void)
{
	Map.Radar_Untrack(this, RadarPos);
	FOUNDATION_LIST const & extra = Map.Unit_Blip_Extra();
	for (int i = 0; i < extra.Count(); i++) {
		Map.Radar_Untrack(this, RadarPos + extra[i]);
	}
	IsRadarTracked = false;
}


/// <summary>
/// Draws this object's radar pixel on the map at its radar position.
/// </summary>
void TechnoClass::Plot_On_Radar(void) const
{
	Map.Radar_Pixel(RadarPos);
	FOUNDATION_LIST const & extra = Map.Unit_Blip_Extra();
	for (int i = 0; i < extra.Count(); i++) {
		Map.Radar_Pixel(RadarPos + extra[i]);
	}
}


/// <summary>
/// Scores how worthwhile it would be to attack the given target.
/// This routine is the heart of automatic target selection. It weighs the harm the target
/// could do to this object against the harm this object could do to it, how badly hurt the
/// target already is, whether it belongs to the house's declared enemy, and how far out of
/// range the shot would be. Whether the careful per-type weights or the crude house-wide
/// ones are used depends on the house having a threat rating node.
/// </summary>
/// <param name="target">The candidate target to weigh up.</param>
/// <param name="firing_coord">The position the shot would be taken from. Pass COORD_NONE to
/// measure the range from this object's own center.</param>
/// <param name="known_weapon_index">The weapon this object would use against the target, when the caller has
/// already worked it out.</param>
/// <returns>Returns with the threat score. A target with no type at all scores zero, and
/// every real target scores above that.</returns>
double TechnoClass::Target_Threat(ObjectClass * target, Coord const & firing_coord, std::optional<int> known_weapon_index) const
{
	double target_effectiveness_coefficient;
	double target_special_threat_coefficient;
	double my_effectiveness_coefficient;
	double target_strength_coefficient;
	double target_distance_coefficient;

	TechnoTypeClass const * ttype = TClass;

	if (target->Class_Of() == NULL) {
		return(0);
	}

	if (House->IsThreatRatingNodeActive) {
		my_effectiveness_coefficient = ttype->MyEffectivenessCoefficient;
		target_effectiveness_coefficient = ttype->TargetEffectivenessCoefficient;
		target_special_threat_coefficient = ttype->TargetSpecialThreatCoefficient;
		target_strength_coefficient = ttype->TargetStrengthCoefficient;
		target_distance_coefficient = ttype->TargetDistanceCoefficient;
	} else {
		my_effectiveness_coefficient = Rule->DumbMyEffectivenessCoefficient;
		target_effectiveness_coefficient = Rule->DumbTargetEffectivenessCoefficient;
		target_special_threat_coefficient = Rule->DumbTargetSpecialThreatCoefficient;
		target_strength_coefficient = Rule->DumbTargetStrengthCoefficient;
		target_distance_coefficient = Rule->DumbTargetDistanceCoefficient;
	}

	int my_weapon_index = known_weapon_index ? *known_weapon_index : What_Weapon_Should_I_Use(target);
	WeaponTypeClass const * my_weapon = Get_Class_Weapon_Data(my_weapon_index)->Weapon;
	double threat = 0.0;
	RTTIType target_rtti = target->RTTI;

	if (target_rtti == RTTI_BUILDING || target_rtti == RTTI_INFANTRY || target_rtti == RTTI_UNIT || target_rtti == RTTI_AIRCRAFT) {
		TechnoClass const * techno = (TechnoClass const *)target;
		if (techno != NULL) {
			int target_weapon_index = techno->What_Weapon_Should_I_Use((AbstractClass *)this);
			WeaponTypeClass const * target_weapon = techno->Get_Class_Weapon_Data(target_weapon_index)->Weapon;
			WarheadTypeClass const * target_warhead = target_weapon != NULL ? target_weapon->WarheadPtr : NULL;
			if (target_warhead != NULL) {
				if (techno->TarCom == (AbstractClass *)this) {
					threat = -target_effectiveness_coefficient * target_warhead->Versus(ttype->Armor);
				} else {
					threat = target_effectiveness_coefficient * target_warhead->Versus(ttype->Armor);
				}
			}

			threat += target_special_threat_coefficient * techno->TClass->SpecialThreatValue;

			if (House->Enemy != HOUSE_NONE && House->Enemy == techno->House->HeapID) {
				threat += Rule->EnemyHouseThreatBonus;
			}
		}
	}

	if (my_weapon && my_weapon->WarheadPtr) {
		// A target that is not a techno, such as a tree, has its type's armor (TechnoClass::ThreatCoeffients, 0x70CD10).
		TechnoClass const * techno = target->As_TechnoClass();
		ArmorType const armor = techno != NULL ? techno->Targeting_Armor(my_weapon->WarheadPtr) : target->Class_Of()->Armor;
		threat += my_effectiveness_coefficient * my_weapon->WarheadPtr->Versus(armor);
	}

	threat += target->HealthRatio * target_strength_coefficient;

	int range = my_weapon != NULL ? my_weapon->Range : TClass->ThreatRange;
	range /= CELL_LEPTON;

	int dist;
	if (firing_coord != COORD_NONE) {
		dist = firing_coord.Gamemd_Distance_To(target->Center_Coord());
	} else {
		dist = Center_Coord().Gamemd_Distance_To(target->Center_Coord()) / CELL_LEPTON;
	}

	threat += std::max(0, dist - range) * target_distance_coefficient;
	threat += Extra_Threat(*this, *target);

	return(threat + 100000.0);
}


/// <summary>
/// Checks whether this veteran or elite unit has the given ability.
/// Veterans use VeteranAbilities; elites use either VeteranAbilities or EliteAbilities.
/// </summary>
/// <param name="ability">The ability to test for.</param>
/// <returns>True if the unit's veterancy grants the ability, false otherwise.</returns>
bool TechnoClass::Has_Ability(AbilityType ability) const
{
	if (Veterancy.Is_Veteran() || Veterancy.Is_Elite()) {
		TechnoTypeClass const * ttype = TClass;
		if (Veterancy.Is_Veteran() && ttype->VeteranAbilities[ability]) {
			return(true);
		}
		if (Veterancy.Is_Elite() && (ttype->VeteranAbilities[ability] || ttype->EliteAbilities[ability])) {
			return(true);
		}
	}
	return(false);
}


/// <summary>
/// Is this object unaffected by EMP, through its type or a veteran ability (Ares EMPIMMUNE)?
/// </summary>
bool TechnoClass::Is_Immune_To_EMP(void) const
{
	return(TClass->Is_Immune_To_EMP() || Has_Ability(ABILITY_EMP_IMMUNE));
}


/// <summary>
/// Is this object unharmed by radiation, through its type or a veteran ability (Ares RADIMMUNE)?
/// </summary>
bool TechnoClass::Is_Immune_To_Radiation(void) const
{
	return(TClass->IsImmuneToRadiation || Has_Ability(ABILITY_RAD_IMMUNE));
}


/// <summary>
/// Whether Ares tiberium damage spares this object: its type's TiberiumProof, which is yes by default for all but infantry,
/// or the TIBERIUM_PROOF veteran ability.
/// </summary>
bool TechnoClass::Is_Tiberium_Proof(void) const
{
	if (Has_Ability(ABILITY_TIBERIUM_PROOF)) {
		return(true);
	}
	if (TClass->TiberiumProof >= 0) {
		return(TClass->TiberiumProof != 0);
	}
	return(RTTI != RTTI_INFANTRY);
}


/// <summary>
/// Can temporal weapons warp this object? A veteran ability (Ares UNWARPABLE) works as Warpable=no.
/// </summary>
bool TechnoClass::Is_Warpable(void) const
{
	return(TClass->IsWarpable && !Has_Ability(ABILITY_UNWARPABLE));
}


/// <summary>
/// Is this object unharmed by Poison=yes warheads, through its type or a veteran ability (Ares
/// POISONIMMUNE)?
/// </summary>
bool TechnoClass::Is_Immune_To_Poison(void) const
{
	return(TClass->IsImmuneToPoison || Has_Ability(ABILITY_POISON_IMMUNE));
}


/// <summary>
/// Is this object unharmed by PsychicDamage=yes warheads, through its type or a veteran ability
/// (Ares PSIONICWEAPONIMMUNE)?
/// </summary>
bool TechnoClass::Is_Immune_To_Psionic_Weapons(void) const
{
	return(TClass->IsImmuneToPsionicWeapons || Has_Ability(ABILITY_PSIONIC_WEAPON_IMMUNE));
}


/// <summary>
/// Is this object out of reach of mind control and Psychedelic=yes warheads, through its type or
/// a veteran ability (Ares PSIONICSIMMUNE)? The Psychic Dominator treats both the same way.
/// </summary>
bool TechnoClass::Is_Immune_To_Psionics(void) const
{
	return(TClass->IsImmuneToPsionics || Has_Ability(ABILITY_PSIONICS_IMMUNE));
}


/// <summary>
/// Is this object out of reach of Psychedelic=yes warheads? A type's ImmuneToBerserk decides when set; otherwise
/// the object is immune exactly when it is immune to psionics (Ares).
/// </summary>
bool TechnoClass::Is_Immune_To_Berserk(void) const
{
	if (TClass->IsImmuneToBerserkSet) {
		return(TClass->IsImmuneToBerserk);
	}
	return(Is_Immune_To_Psionics());
}


/// <summary>
/// Resets the action line display timer to 25.
/// </summary>
void TechnoClass::Reset_Action_Line_Timer(void)
{
	ActionLineTimer = 25;
}


/// <summary>
/// Sets whether action lines are drawn for this object.
/// </summary>
/// <param name="on">True to enable action lines, false to disable.</param>
void TechnoClass::Set_Action_Lines(bool on)
{
	ActionLines = on;
}


/// <summary>
/// Fetches the brightness this object should be drawn at.
/// This routine is what makes a flashing object flash. While the flash is on, the object
/// is drawn at the opposite extreme of its usual brightness, so a dark object glares and
/// a bright one goes dim.
/// </summary>
/// <param name="brightness">The brightness the object would normally be drawn at.</param>
/// <returns>Returns with the brightness to actually draw with.</returns>
int TechnoClass::Apparent_Brightness(int brightness) const
{
	if (((FlashCount / 2) % 2) == 1) {
		brightness = (brightness > 1500 ? 500 : 2000);
	}
	return(Iron_Curtain_Brightness(brightness));
}


/// <summary>
/// Scales the brightness of an object under the Iron Curtain by the stage of its pulse, as
/// TechnoClass::GetInvulnerabilityTintIntensity (0x70E380) does. The colour tint is not part
/// of this scale; TechnoClass::Effect_Converter adds it.
/// </summary>
/// <param name="brightness">The brightness the object would otherwise be drawn with.</param>
/// <returns>Returns with the brightness to draw the object with, no more than 2000.</returns>
int TechnoClass::Iron_Curtain_Brightness(int brightness) const
{
	if (!Is_Iron_Curtained()) {
		return(brightness);
	}

	int left = IronTintTimer;
	int scale = 256;
	switch (IronTintStage) {
		case 1:
			scale = (12 - left) * 256 / 6;
			break;

		case 2:
		case 8:
			scale = 512;
			break;

		case 3:
			scale = (left * 461 + 1020) / 20;
			break;

		case 4:
			scale = (1024 - left * 77) / 8;
			break;

		case 5:
			scale = (left * 77 + 816) / 16;
			break;

		case 6:
			scale = 51;
			break;

		case 7:
			scale = (3072 - left * 461) / 6;
			break;

		case 9:
			scale = (left + 20) * 256 / 20;
			break;

		default:
			return(brightness);
	}
	return(std::min((scale * brightness) >> 8, 2000) + (IsForceShielded ? Rule->PhobosGeneral.ForceShieldExtraLight : Rule->PhobosGeneral.IronCurtainExtraLight));
}


/// <summary>
/// Gives the brightness of an aircraft or jumpjet: that of its cell, and the light that the map adds for each level of its height
/// times the multiplier, which takes the place of the original's own reckoning (Phobos).
/// </summary>
/// <param name="multiplier">The share of the light that height adds.</param>
/// <param name="over_bridge">Whether the height counts from the deck of the bridge below the object.</param>
int TechnoClass::Level_Brightness(double multiplier, bool over_bridge) const
{
	int const deck = over_bridge ? BRIDGE_LEPTON_HEIGHT / LEVEL_LEPTON_H : 0;
	int const level = IonStormClass::Level_Light();
	double const height = HeightAGL / (double)LEVEL_LEPTON_H - deck;
	return((int)(level * height * multiplier) + Map[Get_Cell()].Brightness + deck * level);
}


/// <summary>
/// Whether the object is drawn in the light that JumpjetLevelLightMultiplier of Phobos gives a jumpjet, and that light. Rules without
/// the key take it only when they are made for Ares.
/// </summary>
bool FootClass::Jumpjet_Brightness(int & brightness) const
{
	std::optional<double> const multiplier = Rule->PhobosGeneral.JumpjetLevelLight;
	if ((!multiplier && !Are_Phobos_Rules()) || Locomotion_Class_ID(Locomotion.get()) != ClassID_JumpjetLocomotion) {
		return(false);
	}
	CellClass const & cell = Map[Get_Coord()];
	bool const is_spanned = cell.IsUnderBridge;
	bool const over_bridge = (is_spanned || cell.IsBridgeEastWest || cell.Adjacent_Cell(FACING_N).IsUnderBridge)
		&& (!is_spanned || cell.Adjacent_Cell(FACING_W).IsUnderBridge);
	brightness = Level_Brightness(multiplier.value_or(0.0), over_bridge);
	return(true);
}


/// <summary>
/// Scales the brightness of a structure an airstrike designator marks by the stage of its pulse, as
/// TechnoClass::GetAirstrikeTintIntensity (0x70E4B0) does: a flash to double brightness as the mark
/// starts, then a slow swing between normal and double brightness, 64 frames each way. Once the mark
/// is lifted the brightness is left alone at once, before the next AI resets the stage, as
/// TechnoClass::DrawObject (0x705E00) applies the scale only to a structure an airstrike attacks.
/// </summary>
/// <param name="brightness">The brightness the structure would otherwise be drawn with.</param>
/// <returns>Returns with the brightness to draw the structure with, no more than 2000.</returns>
int TechnoClass::Airstrike_Tint_Brightness(int brightness) const
{
	if (!Is_Airstrike_Tinted()) {
		return(brightness);
	}

	int left = AirstrikeTintTimer;
	int scale = 256;
	switch (AirstrikeTintStage) {
		case 1:
		case 7:
			scale = (12 - left) * 256 / 6;
			break;

		case 2:
		case 8:
			scale = 512;
			break;

		case 3:
		case 9:
			scale = (left + 20) * 256 / 20;
			break;

		case 4:
			scale = (128 - left) * 4;
			break;

		case 5:
			scale = (left + 64) * 4;
			break;

		case 6:
			scale = 256;
			break;

		default:
			return(brightness);
	}
	return(std::min((scale * brightness) >> 8, 2000));
}


/// <summary>
/// Returns the converter that draws this object, with the palette tinted by the colour of the
/// effect it is under. A voxel vehicle under the Iron Curtain takes IronCurtainColor, and a
/// berserk vehicle or infantryman takes BerserkColor. Shape vehicles take no tint, as
/// UnitClass::DrawAsSHP (0x73C5F0) draws them without one. A type with an art Palette keeps that
/// palette, with the tint added to it.
/// </summary>
/// <param name="scheme">The color scheme of the house the object is drawn for.</param>
/// <returns>Returns with the tinted converter, or the scheme's own converter when no tint applies.</returns>
ConvertClass * TechnoClass::Effect_Converter(ColorScheme * scheme) const
{
	int red = 0;
	int green = 0;
	int blue = 0;

	auto add_entry = [&red, &green, &blue](int index) {
		if (index >= 0 && index < (int)Rule->ColorAdd.size()) {
			RGBClass const & color = Rule->ColorAdd[index];
			bool const is_8_bit = Rule->PhobosGeneral.IsColorAdd8Bit;
			red += color.Get_Red() * (is_8_bit ? 1 : 8);
			green += color.Get_Green() * (is_8_bit ? 1 : 4);
			blue += color.Get_Blue() * (is_8_bit ? 1 : 8);
		}
	};

	if (RTTI == RTTI_UNIT && ((UnitClass const *)this)->Class->IsVoxel) {
		if (Is_Iron_Curtained()) {
			add_entry(Rule->IronCurtainColor);
		}
		if (IsBerzerk) {
			add_entry(Rule->BerserkColor);
		}
	} else if (RTTI == RTTI_INFANTRY && IsBerzerk) {
		add_entry(Rule->BerserkColor);
	}

	// The Phobos tint of a shield or an attached effect applies to every kind of object.
	PhobosRules::TintAmount const phobos = Phobos_Tint(this);
	red += phobos.Red;
	green += phobos.Green;
	blue += phobos.Blue;

	red = std::min(red, 255);
	green = std::min(green, 255);
	blue = std::min(blue, 255);

	// A type with an art Palette is drawn through that palette, shaded for the house colour, with the tint added to it.
	if (!TClass->PaletteName.empty()) {
		if (ConvertClass * custom = Palette_Scheme_Drawer(TClass->PaletteName, *scheme, red, green, blue)) {
			return(custom);
		}
	}

	if (red == 0 && green == 0 && blue == 0) {
		return(scheme->Converter);
	}

	ConvertClass * tinted = scheme->Designated_Converter(red, green, blue);
	return(tinted != NULL ? tinted : scheme->Converter);
}


/// <summary>
/// Returns the converter that draws this object through its type's Palette=, or null when the type
/// names none or its palette file is missing. A null result means the house colour scheme applies.
/// </summary>
/// <param name="red">The amount added to each palette entry's red, in 8-bit palette units.</param>
/// <param name="green">The amount added to each palette entry's green, in 8-bit palette units.</param>
/// <param name="blue">The amount added to each palette entry's blue, in 8-bit palette units.</param>
ConvertClass * TechnoClass::Palette_Converter(int red, int green, int blue) const
{
	TechnoTypeClass const * type = Techno_Type_Class();
	if (type == NULL || type->PaletteFile.empty() || House == NULL) {
		return(NULL);
	}
	return(Palette_Scheme_Drawer(type->PaletteFile, *ColorSchemes[House_Display_Scheme(House)], red, green, blue));
}


/// <summary>
/// Returns the converter that draws this object's animations: its palette when its type names one,
/// otherwise its house's colour scheme.
/// </summary>
ConvertClass * TechnoClass::Remap_Converter(void) const
{
	ConvertClass * palette = Palette_Converter();
	if (palette != NULL) {
		return(palette);
	}
	return(ColorSchemes[House_Display_Scheme(House)]->Converter);
}


/// <summary>
/// Steps the pulse of an object under the Iron Curtain: a flash as it comes on, a dark throb
/// while it lasts, and a flash as it wears off (FUN_0070E5A0).
/// </summary>
void TechnoClass::Iron_Tint_AI(void)
{
	if (!Is_Iron_Curtained()) {
		IronTintStage = 0;
		return;
	}

	switch (IronTintStage) {
		case 0:
			IronTintStage = 1;
			IronTintTimer = 6;
			break;

		case 1:
			if (IronTintTimer == 0) {
				IronTintStage = 2;
				IronTintTimer = 4;
			}
			break;

		case 2:
			if (IronTintTimer == 0) {
				IronTintStage = 3;
				IronTintTimer = Random_Pick(-5, 5) + 20;
			}
			break;

		case 3:
			if (IronTintTimer == 0) {
				IronTintStage = 4;
				IronTintTimer = 8;
			}
			break;

		case 4:
			if (IronTintTimer == 0) {
				IronTintStage = 5;
				IronTintTimer = 16;
			}
			break;

		case 5:
			if (IronTintTimer == 0) {
				if (IronCurtainTimer < 54) {
					IronTintStage = 6;
				} else {
					IronTintStage = 4;
					IronTintTimer = 8;
				}
			}
			break;

		case 6:
			if (IronCurtainTimer < 31) {
				IronTintStage = 7;
				IronTintTimer = 6;
			}
			break;

		case 7:
			if (IronTintTimer == 0) {
				IronTintStage = 8;
				IronTintTimer = 4;
			}
			break;

		case 8:
			if (IronTintTimer == 0) {
				IronTintStage = 9;
				IronTintTimer = 20;
			}
			break;

		case 9:
			if (IronTintTimer == 0) {
				IronTintStage = 10;
			}
			break;

		default:
			IronTintStage = 10;
			break;
	}
}


/// <summary>
/// Fills a new transport, bunker or reactor with the passengers its type's InitialPayload.Types names, as many of each
/// as InitialPayload.Nums says (Ares), up to its Passengers or MaxNumberOccupants. The Size of a passenger and the
/// transport's SizeLimit are not checked. A type that is neither a soldier nor a vehicle or that carries a payload of
/// its own is dropped.
/// </summary>
void TechnoClass::Create_Initial_Payload(void)
{
	if (TClass == NULL || TClass->InitialPayloadTypes.empty() || House == NULL) {
		return;
	}
	if (RTTI != RTTI_UNIT && RTTI != RTTI_BUILDING) {
		return;
	}

	std::vector<int> const counts = ObjectKeyRules::Payload_Counts(TClass->InitialPayloadTypes.size(), TClass->InitialPayloadNums);
	for (size_t entry = 0; entry < TClass->InitialPayloadTypes.size(); entry++) {
		char const * const name = TClass->InitialPayloadTypes[entry].c_str();
		TechnoTypeClass const * type = NULL;
		InfantryType const infantry_type = InfantryTypeClass::From_Name(name);
		if (infantry_type != INFANTRY_NONE) {
			type = InfantryTypes[infantry_type];
		} else {
			UnitType const unit_type = UnitTypeClass::From_Name(name);
			if (unit_type != UNIT_NONE) {
				type = UnitTypes[unit_type];
			}
		}
		if (type == NULL || !type->InitialPayloadTypes.empty()) {
			continue;
		}

		for (int copy = 0; copy < counts[entry]; copy++) {
			BuildingClass * const building = RTTI == RTTI_BUILDING ? static_cast<BuildingClass *>(this) : NULL;
			bool const garrison = building != NULL && building->Class->IsCanBeOccupied;
			if (garrison && (type->RTTI != RTTI_INFANTRYTYPE || building->Occupants.Count() >= building->Class->MaxNumberOccupants)) {
				break;
			}
			if (!garrison && Cargo.How_Many() >= TClass->Max_Passengers()) {
				break;
			}
			if (building != NULL && !garrison && (!building->Class->IsInfantryAbsorb || type->RTTI != RTTI_INFANTRYTYPE)) {
				break;
			}

			FootClass * const passenger = static_cast<FootClass *>(type->Create_One_Of(House));
			if (passenger == NULL) {
				break;
			}
			if (garrison) {
				passenger->Limbo();
				building->Occupants.Add(static_cast<InfantryClass *>(passenger));
				Referrer_Added(building, passenger);
			} else if (building != NULL) {
				passenger->Limbo();
				Cargo.Attach(passenger);
				passenger->House->Tracking_Absorb(passenger);
			} else {
				Cargo.Attach(passenger);
				passenger->Hidden();
				if (TClass->IsGunner && Cargo.How_Many() == 1) {
					Receive_Gunner(passenger);
				}
			}
		}
	}
}


/// <summary>
/// Steps the pulse of a structure an airstrike designator marks (FUN_0070E920): a flash as the mark
/// starts, then a swing of brightness that repeats while the mark timer has 158 frames or more left,
/// and a closing flash once it is under 31.
/// </summary>
void TechnoClass::Airstrike_Tint_AI(void)
{
	if (!Is_Airstrike_Tinted()) {
		AirstrikeTintStage = 0;
		return;
	}

	switch (AirstrikeTintStage) {
		case 0:
			AirstrikeTintStage = 1;
			AirstrikeTintTimer = 6;
			break;

		case 1:
			if (AirstrikeTintTimer == 0) {
				AirstrikeTintStage = 2;
				AirstrikeTintTimer = 4;
			}
			break;

		case 2:
			if (AirstrikeTintTimer == 0) {
				AirstrikeTintStage = 3;
				AirstrikeTintTimer = Random_Pick(-5, 5) + 20;
			}
			break;

		case 3:
			if (AirstrikeTintTimer == 0) {
				AirstrikeTintStage = 4;
				AirstrikeTintTimer = 64;
			}
			break;

		case 4:
			if (AirstrikeTintTimer == 0) {
				AirstrikeTintStage = 5;
				AirstrikeTintTimer = 64;
			}
			break;

		case 5:
			if (AirstrikeTintTimer == 0) {
				if (AirstrikeMarkTimer < 158) {
					AirstrikeTintStage = 6;
				} else {
					AirstrikeTintStage = 4;
					AirstrikeTintTimer = 64;
				}
			}
			break;

		case 6:
			if (AirstrikeMarkTimer < 31) {
				AirstrikeTintStage = 7;
				AirstrikeTintTimer = 6;
			}
			break;

		case 7:
			if (AirstrikeTintTimer == 0) {
				AirstrikeTintStage = 8;
				AirstrikeTintTimer = 4;
			}
			break;

		case 8:
			if (AirstrikeTintTimer == 0) {
				AirstrikeTintStage = 9;
				AirstrikeTintTimer = 20;
			}
			break;

		case 9:
			if (AirstrikeTintTimer == 0) {
				AirstrikeTintStage = 10;
			}
			break;

		default:
			AirstrikeTintStage = 10;
			break;
	}
}


/// <summary>
/// Has this object run low enough on ammunition that its type's NoAmmoWeapon is the only weapon it may fire?
/// </summary>
bool TechnoClass::Uses_No_Ammo_Weapon(void) const
{
	int const any = TClass->Unit.Armament.NoAmmoSlots.empty() ? TClass->NoAmmoWeapon : 0;
	return(ObjectKeyRules::No_Ammo_Weapon_Active(any, TClass->MaxAmmo, Ammo, TClass->NoAmmoAmount));
}


/// <summary>
/// Puts this object under the Iron Curtain for the time an IronCurtain.Duration warhead gives, or shortens the curtain it
/// is under when the duration is negative (Ares). The type's IronCurtain.Modifier scales a positive duration, and a type
/// immune to the curtain is left alone.
/// </summary>
void TechnoClass::Apply_Iron_Curtain_Warhead(WarheadTypeClass const * warhead, TechnoClass *, HouseClass * sourcehouse)
{
	int const duration = warhead->IronCurtainDuration;
	int const before = IronCurtainTimer;
	if (duration < 0) {
		if (before > 0) {
			IronCurtainTimer = WarheadRules::Iron_Curtain_Counter(before, duration, warhead->IronCurtainCap);
		}
		return;
	}
	if (Is_Immune_To_Iron_Curtain(false)) {
		return;
	}
	bool const was_forced = IsForceShielded;
	Iron_Curtain(duration, sourcehouse, false);
	if (IsActive && Strength > 0 && before > 0 && !was_forced) {
		IronCurtainTimer = WarheadRules::Iron_Curtain_Counter(before, (int)IronCurtainTimer, warhead->IronCurtainCap);
	}
}


/// <summary>
/// Is this object untouched by the Iron Curtain, because its type sets IronCurtain.Modifier to 0, or by the Force Shield,
/// because its type sets ForceShield.Modifier to 0 or less (Ares)?
/// </summary>
bool TechnoClass::Is_Immune_To_Iron_Curtain(bool force_shield) const
{
	return(force_shield ? TClass->ForceShieldModifier <= 0.0 : TClass->IronCurtainModifier == 0.0);
}


/// <summary>
/// Puts this object under the Iron Curtain (or the Force Shield) for the number of frames
/// given, as TechnoClass::IronCurtain (0x70E2B0) does. Kinds of object that cannot be
/// protected override this.
/// </summary>
/// <param name="duration">How many frames the protection lasts.</param>
/// <param name="source">The house whose super weapon this is.</param>
/// <param name="force_shield">Is this the Force Shield rather than the Iron Curtain?</param>
void TechnoClass::Iron_Curtain(int duration, HouseClass *, bool force_shield)
{
	duration = WarheadRules::Iron_Curtain_Duration(duration, force_shield ? TClass->ForceShieldModifier : TClass->IronCurtainModifier);
	IronCurtainTimer = duration;
	IronTintStage = 0;
	IsForceShielded = force_shield;
}


/// <summary>
/// Should this object show up on the radar?
/// This routine gathers up every reason an object might stay hidden -- shroud, fog, cloak,
/// being underground, or simply never having been discovered -- and decides whether the
/// radar may draw it. An object the player has merely sensed rather than seen also reports
/// how it gave itself away, so that the radar can announce it.
/// </summary>
/// <param name="detected">Set to how the object was detected when it is only showing
/// because the player sensed it.</param>
/// <returns>bool; Should the object appear on the radar?</returns>
bool TechnoClass::Is_Radar_Visible(DetectedType & detected) const
{
	TechnoTypeClass const * ttype = TClass;
	if (!ttype->IsInvisible) {
		// Gamemd's IsRadarVisible (0x70D1D0) refuses a sinking object and one no longer alive (IsActive) before the limbo test.
		if (IsSinking) {
			return(false);
		}
		if (!IsActive) {
			return(false);
		}
		if (IsInLimbo) {
			return(false);
		}
		if (House->Is_Player_Control() && !Is_Watching_Match()) {
			return(DiscoveredBy[PlayerPtr]);
		}

		// Gamemd's IsRadarVisible (0x70D1D0) rejects a centre cell outside the usable area (0x578460) here; In_Local_Radar is that test, with PlayRect as MapRect and LocalRect as VisibleRect.
		if (!Map.In_Local_Radar(Center_Coord())) {
			return(false);
		}

		int height = HeightAGL;
		bool ability_radar_invisible = Has_Ability(ABILITY_RADAR_INVISIBLE);
		bool is_shrouded = Map.Is_Shrouded(Get_Coord()) && MainWindow;
		bool is_fogged = Scen->Special.IsFogOfWar && Map.Is_Fogged(Get_Coord());

		if (!is_fogged && Cloak != CLOAKED && height >= -20 && !ability_radar_invisible && !is_shrouded) {
			return(true);
		}

		if (!Is_Sensed_By_Player()) {
			return(false);
		}

		if (!View_House()->Shares_View_With(House) && !ability_radar_invisible && !is_fogged && !is_shrouded) {
			detected = (height < -20) ? DETECTED_SUBTERRANEAN : DETECTED_CLOAKED;
		}
		return(true);
	}
	return(false);
}


/// <summary>
/// Shows the credits a drainer just took from this structure as floating text, as the drainer's DrainMoneyDisplay keys
/// say: over the drainer, and with OnTarget over this structure, either with the drainer's houses and offset or with the
/// structure's DisplayIncome houses and offset.
/// </summary>
void TechnoClass::Show_Drain_Money(int amount) const
{
	TechnoClass const * const drainer = DrainingMe;
	TechnoTypeClass const * const type = drainer->TClass;
	unsigned const houses = type->DrainMoneyDisplay.Allowed_Houses(Rule->DrainMoneyDisplay.Allowed_Houses(PhobosRules::HOUSE_ALL));
	if (type->DrainMoneyDisplay.Shown(Rule->DrainMoneyDisplay.Shown(false))) {
		Add_Flying_Money(amount, drainer, drainer->House, houses, drainer->Center_Coord(), type->DrainMoneyDisplay.Offset());
	}
	bool const on_target = type->DrainMoneyDisplayOnTarget < 0 ? Rule->IsDrainMoneyDisplayOnTarget : type->DrainMoneyDisplayOnTarget != 0;
	if (!on_target) {
		return;
	}
	bool const use_income = type->DrainMoneyDisplayOnTargetUseDisplayIncome < 0 ? Rule->IsDrainMoneyDisplayOnTargetUseDisplayIncome : type->DrainMoneyDisplayOnTargetUseDisplayIncome != 0;
	if (!use_income) {
		Add_Flying_Money(-amount, this, drainer->House, houses, Center_Coord(), type->DrainMoneyDisplay.Offset());
	} else if (RTTI == RTTI_BUILDING) {
		FlyingMoneyKeys const & income = static_cast<BuildingClass const *>(this)->Class->DisplayIncome;
		Add_Flying_Money(-amount, this, House, income.Allowed_Houses(Rule->DisplayIncome.Allowed_Houses(PhobosRules::HOUSE_ALL)), Center_Coord(), income.Offset());
	}
}


/// <summary>
/// Checks whether the cell at this object's center is sensed by the house whose view the screen shows.
/// </summary>
/// <returns>True if that house senses the object's cell, false if there is no player.</returns>
bool TechnoClass::Is_Sensed_By_Player(void) const
{
	if (PlayerPtr != NULL) {
		// A view of the whole map senses every cell, so hidden objects show as their owners see them.
		if (View_Sees_All()) {
			return(true);
		}
		return(Map.Is_Sensed(Center_Coord(), View_House()));
	}
	return(false);
}


/// <summary>
/// Checks whether the cell at this object's center is sensed by the given house.
/// </summary>
/// <param name="house">The house to test sensing for.</param>
/// <returns>True if the house senses the object's cell, false if house is NULL.</returns>
bool TechnoClass::Is_Sensed_By_House(HouseClass const * house) const
{
	if (house != NULL) {
		return(Map.Is_Sensed(Center_Coord(), house));
	}
	return(false);
}


/// <summary>
/// Scrubs a departing target from everything that was aiming at it.
/// This routine is called when a target is about to cease to exist. Anything attacking it
/// falls back to whatever mission it was on beforehand, and any team that was built around
/// it is left without one, rather than being left holding a pointer to something that is
/// no longer there.
/// </summary>
/// <param name="target">The target that is going away.</param>
void TechnoClass::Remove_Target(AbstractClass * target)
{
	for (int i = Technos.Count() - 1; i >= 0; i--) {
		TechnoClass * techno = Technos[i];
		if (techno->TarCom == target) {
			techno->Restore_Mission();
			if (techno->Fetch_RTTI() == RTTI_AIRCRAFT && techno->CurrentMission == MISSION_PATROL) {
				techno->Status = 0;
				((AircraftClass*)techno)->IsLockedStraight = false;
			}
			if (techno->TarCom == target) {
				techno->Assign_Target(NULL);
			}
		}
	}
	for (int j = Teams.Count() - 1; j >= 0; j--) {
		TeamClass * team = Teams[j];
		if (team->MissionTarget == target) {
			team->MissionTarget = NULL;
		}
		if (team->Target == target) {
			team->Target = NULL;
		}
	}
}


/// <summary>
/// Should this weapon lob its shot rather than fire flat?
/// Some weapons always arc their shots. The rest will arc anyway when the target is high
/// enough overhead that a flat shot would only bury itself in the hillside between them.
/// </summary>
/// <param name="which">Which of this object's weapons is being fired.</param>
/// <returns>bool; Should the shot be lobbed? An object with no weapon in that slot answers
/// yes.</returns>
bool TechnoClass::Should_Use_High_Arc(int which) const
{
	WeaponTypeClass * weapon = Get_Class_Weapon_Data(which)->Weapon;
	if (weapon == NULL) {
		return(true);
	}

	bool result = weapon->IsLobber;

	if (!result) {
		if (TarCom != NULL) {
			int dz = TarCom->Center_Coord().Z - Get_Coord().Z;
			if (dz > 0) {
				if (Point2D(Get_Coord()).Gamemd_Distance_To(Point2D(TarCom->Center_Coord())) < dz) {
					result = true;
				}
			}
		}
	}

	return(result);
}


/// <summary>
/// Takes the rounds one shot used from the ammunition, stopping at none left.
/// </summary>
void TechnoClass::Reduce_Ammunition(int rounds)
{
	if (Ammo > 0) {
		Ammo = std::max(Ammo - rounds, 0);
	}
}


/// <summary>
/// Fetches the rounds of ammunition one shot of the weapon uses: the weapon's Ammo (Ares), except that aircraft use one
/// round a shot, as Ares does not support the key on aircraft.
/// </summary>
int TechnoClass::Rounds_Per_Shot(WeaponTypeClass const * weapon) const
{
	if (weapon == NULL || RTTI == RTTI_AIRCRAFT) {
		return(1);
	}
	return(weapon->AmmoUse);
}


/// <summary>
/// Gives back ReloadAmount shots, or EmptyReloadAmount when none are left, once the reload timer has run out, and
/// starts it again (TechnoClass::Reload, 0x6FB010). Nothing happens to a full object or one with unlimited ammunition.
/// </summary>
void TechnoClass::Reload_Ammunition(void)
{
	if (TClass->MaxAmmo == -1 || TClass->MaxAmmo <= Ammo || Reload != 0) {
		return;
	}
	int const amount = Ammo == 0 ? TClass->Empty_Reload_Amount() : TClass->ReloadAmount;
	if (Ammo == 0 && amount <= 0) {
		return;
	}
	int const restored = std::clamp(Ammo + amount, 0, TClass->MaxAmmo);
	if (restored != Ammo) {
		Ammo = restored;
		Mark(MARK_CHANGE);
	}
	Start_Reloading();
}


/// <summary>
/// Starts the countdown to the next shot of ammunition. With no ammunition left the delay is EmptyReload when the
/// type sets it. Otherwise it is Reload plus ReloadIncrement for each PipWrap shots held, squared
/// (TechnoClass::StartReloading, 0x6FB080). A full object is left alone. A Reload of -1 lets the shot back on the
/// next frame, as gamemd's timer does.
/// </summary>
void TechnoClass::Start_Reloading(void)
{
	Share_Ammunition(*this);
	if (Ammo >= TClass->MaxAmmo) {
		return;
	}
	if (Ammo == 0 && TClass->EmptyReloadDelay != -1) {
		Reload = Veteran_Reload_Delay(*this, TClass->EmptyReloadDelay, true);
		return;
	}
	int const steps = TClass->PipWrap == 0 ? 1 : Ammo / TClass->PipWrap;
	Reload = Veteran_Reload_Delay(*this, TClass->ReloadDelay + TClass->ReloadIncrement * steps * steps, false);
}


/// <summary>
/// Fetches the damage this object does to its surroundings when it dies.
/// The figure is a fraction of the object's own toughness, so a heavier object makes a
/// correspondingly bigger mess of whatever was standing next to it.
/// </summary>
/// <returns>Returns with the collateral damage figure.</returns>
int TechnoClass::Get_Collateral_Damage(void) const
{
	return(int((float)TClass->MaxStrength * TClass->CollateralDamageCoefficient));
}


/// <summary>
/// Removes the damage smoke when the object no longer warrants it.
/// This routine is called as the object's condition is re-examined. A repaired object
/// stops smoking, and so does one that has gone below ground where nobody can see it.
/// </summary>
void TechnoClass::Remove_Damage_Particle(void)
{
	if (HealthRatio > Rule->ConditionYellow || HeightAGL < -10) {
		if (ParticleSystems[ATTACHED_PARTICLE_DAMAGE]) {
			ParticleSystems[ATTACHED_PARTICLE_DAMAGE]->Delete_Me();
		}
	}
}


/// <summary>
/// Sends this object into the building it was waiting to enter.
/// A unit that is sent to a repair bay, or an aircraft sent to a helipad, remembers the
/// building it wants and asks again once it has finished moving. This routine makes that
/// second attempt. An aircraft that only needs rearming settles for docking instead, and
/// a building that has been destroyed in the meantime is simply forgotten.
/// </summary>
/// <returns>bool; Was the enter mission assigned?</returns>
bool TechnoClass::Enter_Object_Nearby(void)
{
	if (NearbyObject != NULL) {
		if (NearbyObject->IsActive) {
			TechnoClass * techno = NearbyObject->As_TechnoClass();
			if (techno != NULL) {
				if (Transmit_Message(RADIO_HELLO, techno) == RADIO_ROGER) {
					// A transport or structure that cannot take this passenger releases it at once, where it stands, as gamemd's queue check does (0x70D7E0).
					if (Transmit_Message(RADIO_CAN_LOAD, techno) != RADIO_ROGER) {
						MissionQueue = MISSION_NONE;
						Assign_Destination(NULL);
						Set_Ref(this, NearbyObject, NULL);
						Transmit_Message(RADIO_OVER_OUT, techno);
						return(true);
					}
					Assign_Mission(MISSION_ENTER);
					Assign_Destination(techno);
					Set_Ref(this, NearbyObject, NULL);
					return(true);
				}
				if (techno->RTTI == RTTI_BUILDING && RTTI == RTTI_AIRCRAFT) {
					if (((BuildingClass*)techno)->Class->IsCanUnitReload && !((BuildingClass*)techno)->Class->IsCanUnitRepair) {
						Transmit_Message(RADIO_DOCKING, techno);
						return(false);
					}
				}
			}
		} else {
			Set_Ref(this, NearbyObject, NULL);
		}
	}
	return(false);
}


/// <summary>
/// Assigns a MISSION_MOVE toward a cell near the cached nearby object.
/// Clears the nearby object reference if it is no longer active. When no clear cell is
/// found near the object, nothing is assigned and the reference is kept, as gamemd's
/// FUN_0070D8F0 does.
/// </summary>
/// <returns>True if a move mission was assigned; false otherwise.</returns>
bool TechnoClass::Move_To_Object_Nearby(void)
{
	if (NearbyObject != NULL) {
		if (NearbyObject->IsActive) {
			TechnoClass * techno = NearbyObject->As_TechnoClass();
			if (techno != NULL) {
				// Map[CELL_NONE] is the shared off-map cell, whose location drawing the map view can change, so a destination there breaks sync.
				Cell const nearby = Nearby_Location(techno);
				if (nearby == CELL_NONE) {
					return(false);
				}
				Assign_Destination(&Map[nearby]);
				Assign_Mission(MISSION_MOVE);
				return(true);
			}
		} else {
			Set_Ref(this, NearbyObject, NULL);
		}
	}
	return(false);
}


/// <summary>
/// Scatters any infantry that were heading into this object.
/// The base object never receives infantry, so the routine does nothing here. Objects
/// that infantry can be sent into override it.
/// </summary>
void TechnoClass::Scatter_Incoming_Infantry(void) const
{

}


// Plays the line for an object the local player has just detected, when the rules are Ares rules. The line is
// EVA_CloakedUnitDetected or EVA_SubterraneanUnitDetected; stock evamd.ini has neither, so nothing is said without a mod's entry.
// A kind of line waits for its [AudioVisual] speak delay after it plays. The frames are local to this machine and never saved.
static void Announce_Detected(DetectedType detected)
{
	if (!Are_Ares_Rules()) {
		return;
	}
	bool const underground = detected == DETECTED_SUBTERRANEAN;
	double const minutes = underground ? Rule->SubterraneanSpeakDelay : Rule->StealthSpeakDelay;
	static int lastspoken[2] = {-1, -1};
	int & last = lastspoken[underground ? 1 : 0];
	// A frame count that has gone backwards belongs to an earlier game.
	if (last >= 0 && last <= Frame && Frame - last < Options.Normalize_Delay(int(TICKS_PER_MINUTE * minutes))) {
		return;
	}
	last = Frame;
	Speak_Eva(underground ? "EVA_SubterraneanUnitDetected" : "EVA_CloakedUnitDetected");
}


/// <summary>
/// Keeps this object's blip in the right place on the radar.
/// This routine is called as the object moves about. It works out where the object now
/// belongs on the radar and moves its tracking entry to suit, raising an enemy-sensed radar
/// event for a cloaked or subterranean object the player detects. An object that has come out from
/// under the shroud is marked as discovered while it is at it. An object in limbo is never
/// plotted, but its radar position is still updated and it is marked as discovered when its
/// position is unshrouded.
/// </summary>
/// <param name="force_update">Should the radar position be recomputed even for a building?</param>
void TechnoClass::Update_Radar_Position(bool force_update)
{
	if (!DiscoveredBy[PlayerPtr] && Session.Type == GAME_NORMAL && !Map.Is_Shrouded(Center_Coord())) {
		DiscoveredBy.Set(PlayerPtr);
	}

	Point2D point;
	if (RTTI != RTTI_BUILDING || force_update) {
		point = Map.Coord_To_Radar_Pixel(PositionCoord, false);
	} else {
		point = RadarPos;
	}

	DetectedType detected = DETECTED_NONE;
	bool visible = Is_Radar_Visible(detected);
	Rect radar_rect = Map.RadarSurface->Get_Rect();

	if (detected != DETECTED_NONE) {
		// Gamemd raises this for any sensed object, whoever owns it; only a foot object inside a tube is skipped.
		// Gamemd plays no announcer line for a detection (TechnoClass::RadarTrackingUpdate, 0x70DAD7); Ares rules add one.
		// SensorArray.Warn=no (Ares) keeps the event off, though the object still shows.
		if (visible && (!Is_Foot() || ((FootClass *)this)->CurrentTube < TUBE_FIRST) && (TClass->IsSensorWarn || !Are_Ares_Rules())) {
			if (Submit_Radar_Event(RADAREVENT_ENEMY_SENSED, Get_Coord().As_Cell())) {
				Announce_Detected(detected);
			}
		}
	}

	if (!radar_rect.Is_Point_Within(point)) {
		if (visible) {
			visible = Map.In_Local_Radar(Get_Target_Cell_Ptr());
			if (visible) {
				point = Map.Coord_To_Radar_Pixel(Get_Coord(), true);
			}
		}
	}

	if (IsRadarTracked) {
		if (point != RadarPos || !visible) {
			Radar_Untrack();
		}
	}

	RadarPos = point;

	if (!IsRadarTracked && visible) {
		Radar_Track();
	}

	if (House == PlayerPtr && RadarFlashTimer > 0) {
		if (((int)RadarFlashTimer) % Rule->FlashFrameTime == 0) {
			Plot_On_Radar();
		}
	}
}


/// <summary>
/// Returns the maximum speed from the techno type class, or 0 if the type is NULL.
/// </summary>
/// <returns>The type's MaxSpeed, or 0 when no type is present.</returns>
int TechnoClass::Get_Max_Speed(void) const
{
	TechnoTypeClass const * ttype = TClass;
	if (DisguiseType != NULL && ttype != NULL && ttype->TechnoKeys->MovesLikeDisguise.value_or(Rule->TechnoKeys->IsMovingLikeDisguise)) {
		ttype = DisguiseType;
	}
	if (ttype) {
		return(ttype->MaxSpeed);
	}
	return(0);
}


/// <summary>
/// Sets the object that is speaking through the talk bubble.
/// This routine is used by trigger actions and team missions to put a bubble over a
/// character for a while and to take it away again afterwards. Giving the bubble to
/// someone also lifts the shroud around them, so the player can see who is talking.
/// </summary>
/// <param name="techno">The object doing the talking. Pass NULL to clear the bubble.</param>
/// <param name="bubble">The bubble to display. TALK_NONE clears it.</param>
void TechnoClass::Set_Talker(TechnoClass * techno, TalkType bubble)
{
	if (techno != NULL && bubble != TALK_NONE) {
		TalkBubbleType = bubble;
		TalkBubbleOwner = techno;
		TalkBubbleTimer = Rule->TalkBubbleTime;
		for (int index = 0; index < Houses.Count(); index++) {
			if (Houses[index]->Is_Player_View()) {
				Map.Sight_From(techno->Center_Coord(), 2, Houses[index]);
			}
		}
	} else {
		TalkBubbleType = TALK_NONE;
		TalkBubbleOwner = NULL;
		TalkBubbleTimer = 0;
	}
}


/// <summary>
/// Drops the object's disguise, and a DisguiseWhenStill vehicle's terrain look (UnitClass::ClearDisguise, 0x746720).
/// A vehicle takes a new terrain look once it stands still again.
/// </summary>
void TechnoClass::Clear_Disguise(void)
{
	if (DisguiseType != NULL) {
		DisguiseType = NULL;
		DisguiseHouse = NULL;
		Mark(MARK_CHANGE);
	}
	if (RTTI == RTTI_UNIT) {
		UnitClass * unit = (UnitClass *)this;
		if (unit->MirageType != NULL) {
			unit->MirageType = NULL;
			Mark(MARK_CHANGE);
		}
	}
}


/// <summary>
/// Is this object shown to the local player with its disguise (InfantryClass::IsDisguisedAs,
/// 0x5227F0)? It is not when the player's house is an ally of its owner, or when a
/// disguise detector of the player's house covers its cell.
/// </summary>
bool TechnoClass::Is_Disguised_To_Player(void) const
{
	if (DisguiseType == NULL || DisguiseHouse == NULL || PlayerPtr == NULL || House->Is_Ally(View_House())) {
		return(false);
	}
	return(Map[Get_Cell()].DisguiseSensorCount[View_House()] == 0);
}


int TechnoClass::Disguise_Cycle(void) const
{
	return((Frame - TechnoState->DisguiseFrame + 0x40) & 0xFF);
}


/// <summary>
/// Is this soldier drawn as the one it is disguised as (FootClass::GetImage, 0x4DED70, and TechnoClass slot 0x440, 0x70EE30)?
/// The player that controls it sees the disguise in frames 8 to 55 of each 256-frame cycle and the soldier otherwise, or the
/// players that DisguiseBlinkingVisibility names.
/// </summary>
bool TechnoClass::Is_Shown_In_Disguise(void) const
{
	if (DisguiseType == NULL || DisguiseHouse == NULL || PlayerPtr == NULL) {
		return(false);
	}
	if (Is_Disguise_Blinking_To_Player(*House)) {
		return(PhobosDrawRules::Is_Disguise_Shown(Disguise_Cycle()));
	}
	return(Is_Disguise_By_Phobos() ? Map[Get_Cell()].DisguiseSensorCount[View_House()] == 0 : Is_Disguised_To_Player());
}


/// <summary>
/// The translucency of a disguised soldier as its look changes, for the players that see it blink (TechnoClass slot 0x43C, 0x70ED80).
/// </summary>
int TechnoClass::Disguise_Shimmer_Flags(void) const
{
	if (DisguiseType == NULL || DisguiseHouse == NULL || PlayerPtr == NULL || !Is_Disguise_Blinking_To_Player(*House)) {
		return(0);
	}
	return(Shimmer_Flags(Disguise_Cycle()));
}


int TechnoClass::Shimmer_Flags(int cycle)
{
	int const shimmer = PhobosDrawRules::Disguise_Shimmer(cycle);
	return(shimmer == 0 ? 0 : (shimmer == 25 ? SHAPE_TRANSLUCENT25 : SHAPE_TRANSLUCENT50));
}


/// <summary>
/// Does this disguised soldier look like a friend to the house, so that the house's units pass it
/// over (InfantryClass::IsDisguisedAs, 0x5227F0)? The answer is no while the house is an ally of
/// the soldier's owner, or while a disguise detector of that house covers the soldier's cell. The
/// answer is yes when the soldier wears the house's own soldier, or the look of an ally of that house.
/// </summary>
bool TechnoClass::Looks_Friendly_To(HouseClass const * viewer) const
{
	if (DisguiseType == NULL || viewer == NULL || House->Is_Ally(viewer) || Map[Get_Cell()].DisguiseSensorCount[viewer] > 0) {
		return(false);
	}
	return(DisguiseHouse == NULL || DisguiseHouse == viewer || viewer->Is_Ally(DisguiseHouse));
}


/// <summary>
/// Does the local player see the Ivan bomb on this object (BombListClass::Update, 0x438BF0)? A
/// bomb shows when the player's house planted it, or when one of the player's objects with a
/// BombSight is within that many cells of it.
/// </summary>
bool TechnoClass::Is_Bomb_Visible(void) const
{
	if (BombDetonateFrame == -1 || BombHouse == NULL) {
		return(false);
	}
	// IvanBomb.Visibility names the houses that see the bomb, from where its planter stands or the owner of a detector (Phobos).
	unsigned const houses = BombWeapon != NULL ? BombWeapon->Keys.BombVisibility.value_or(Rule->WeaponDefault.BombVisibility) : Rule->WeaponDefault.BombVisibility;
	auto const is_shown_by = [houses](HouseClass const * house) {
		return(house->Is_Player_Control() ? (houses & PhobosRules::HOUSE_OWNER) != 0 : houses != PhobosRules::HOUSE_OWNER && Phobos_House_Allowed(houses, house, PlayerPtr));
	};
	if (is_shown_by(BombHouse)) {
		return(true);
	}
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass const * detector = Technos[index];
		int const sight = detector->TClass->BombSight;
		if (sight > 0 && !detector->IsInLimbo && is_shown_by(detector->House) && Distance(detector) < sight * CELL_LEPTON) {
			return(true);
		}
	}
	return(false);
}


/// <summary>
/// Sets off this dying object's death weapon where it stands (TechnoClass::FireDeathWeapon,
/// 0x70D690). The type's DeathWeapon, or else the weapon GetTurretWeapon (0x70E1A0) picks, does
/// that weapon's Damage times DeathWeaponDamageModifier; an object with neither sets off the
/// rules' DeathWeapon for half its type's Strength. The blast is credited to this object.
/// </summary>
void TechnoClass::Fire_Death_Weapon(void)
{
	// The warhead that killed the object can suppress the blast (Ares DeathWeapon.Suppress).
	if (DamageWarhead != NULL && DamageWarhead->Is_Death_Weapon_Suppressed(TClass)) {
		return;
	}

	// A type with turrets uses its current weapon position; any other type uses position 0 (0x70E1A0, 0x717880).
	int const which = TClass->Has_Multiple_Turrets() ? std::max(CurrentWeaponNumber, 0) : 0;
	WeaponTypeClass * weapon = TClass->DeathWeapon;
	int damage = 0;
	if (weapon == NULL) {
		weapon = Get_Class_Weapon_Data(which)->Weapon;
	}
	if (weapon != NULL) {
		damage = (int)(weapon->Attack * TClass->DeathWeaponDamageModifier);
	} else {
		weapon = Rule->DeathWeapon;
		damage = (int)(TClass->MaxStrength * 0.5);
	}
	if (weapon == NULL || weapon->Bullet == NULL) {
		return;
	}

	DebugString("Death weapon: %s sets off %s for %d at %d,%d\n", TClass->Name(), weapon->Name(), damage, Get_Cell().X, Get_Cell().Y);
	// gamemd limbos the new projectile and detonates it at this object's coordinates without moving it (0x70D690), so its
	// land type and animation read cell 0,0.
	Detonate_Weapon_On_Self(weapon, damage, this, House, false);
}


void TechnoClass::Detonate_Weapon_On_Self(WeaponTypeClass * weapon, int damage)
{
	Detonate_Weapon_On_Self(weapon, damage, this, House);
}


void TechnoClass::Detonate_Weapon_On_Self(WeaponTypeClass * weapon, int damage, TechnoClass * firer, HouseClass * house, bool at_centre)
{
	if (weapon == NULL || weapon->Bullet == NULL) {
		return;
	}
	BulletClass * bullet = Create_Bullet(weapon->Bullet, this, firer, damage, weapon->WarheadPtr, 0, weapon->IsBright);
	if (bullet != NULL) {
		bullet->Weapon = weapon;
		if (firer == NULL) {
			bullet->CreditedHouse = house;
		}
		if (at_centre) {
			bullet->Detonate_Placed(Center_Coord());
		} else {
			bullet->Detonate(Center_Coord());
		}
		delete bullet;
	}
}


ArmorType TechnoClass::Targeting_Armor(WarheadTypeClass const * warhead) const
{
	if (Shield.Is_Active() && !Shield.Is_Penetrated_By(warhead)) {
		return(Shield.Armor_On(TClass));
	}
	return(TClass->Armor);
}


/// <summary>
/// Plays this transport's EnterTransportSound or LeaveTransportSound where it stands
/// (TechnoClass::AddPassenger, 0x710670, and FootClass::RemovePassenger, 0x4DE670).
/// </summary>
void TechnoClass::Play_Transport_Sound(bool entering) const
{
	VocType const sound = entering ? TClass->EnterTransportSound : TClass->LeaveTransportSound;
	if (sound != VOC_NONE) {
		Sound_Effect(sound, Center_Coord());
	}
}


/// <summary>
/// Starts draining the structure this object hovers over (0x70FD70): its owner loses power,
/// or pays money for a refinery, until the draining stops. The structure lets go of the units
/// it holds, and a drainer on foot leaves its team without entering idle mode. A structure
/// already drained by another object is taken over by this one.
/// </summary>
void TechnoClass::Start_Drain(TechnoClass * target)
{
	if (target == NULL) {
		return;
	}
	DrainsExist = true;
	Set_Ref(target, target->DrainingMe, this);
	Set_Ref(this, DrainTarget, target);
	target->House->RecalcPower = true;
	if (target->CaptureManager) {
		target->CaptureManager->Free_All();
	}
	if (Rule->DrainAnimationType != NULL) {
		DrainAnim = AnimClass::Held(new AnimClass(Rule->DrainAnimationType, Center_Coord()), this);
		if (DrainAnim != NULL) {
			DrainAnim->Attach_To(this);
			Track_Anim_Holder(this);
		}
	}
	if (Is_Foot()) {
		((FootClass *)this)->Remove_From_Team(false);
	}
	DebugString("Drain: %s drains %s\n", TClass->Name(), target->TClass->Name());
}


void TechnoClass::Stop_Drain(void)
{
	if (DrainAnim != NULL) {
		DrainAnim->Delete_Me();
		DrainAnim = NULL;
	}
	if (DrainTarget != NULL) {
		DebugString("Drain: %s stops draining %s\n", TClass->Name(), DrainTarget->TClass->Name());
		Set_Ref(DrainTarget, DrainTarget->DrainingMe, NULL);
		DrainTarget->House->RecalcPower = true;
		Set_Ref(this, DrainTarget, NULL);
	}
}


/// <summary>
/// Lets go of the vehicle this object holds (TechnoClass::ReleaseLocomotor, 0x70FEE0), through
/// the vehicle's Release_Held_Vehicle.
/// </summary>
void TechnoClass::Release_Locomotor(bool clear_target)
{
	if (LocomotorTarget == NULL) {
		return;
	}
	TechnoClass * target = LocomotorTarget;
	Set_Ref(this, LocomotorTarget, NULL);
	Set_Ref(target, target->LocomotorSource, NULL);
	target->Release_Held_Vehicle(this);
	if (clear_target) {
		Assign_Target(NULL);
	}
}


/// <summary>
/// The vehicle side of a release (TechnoClass::ReleaseLocomotor, 0x70FEE0). A vehicle let go in
/// the air is stunned, keeps its hold and falls straight down until it lands. A vehicle let go on
/// the ground is let go at once, so it can hand its own locomotor back. The holder is NULL when
/// it has already expired.
/// </summary>
void TechnoClass::Release_Held_Vehicle(TechnoClass * holder)
{
	if (!Is_Foot()) {
		return;
	}
	DebugString("Locomotor: %s lets go of %s%s\n", holder != NULL ? holder->TClass->Name() : "(gone)", TClass->Name(), HeightAGL > 0 ? " in the air" : "");

	if (HeightAGL > 0) {
		IsCrashing = true;
		if (holder != NULL) {
			Set_Ref(this, LetGoBy, holder);
			LetGoByHouse = holder->House;
		}
		Stun();
		Assign_Destination(NULL);
		ILocomotion * locomotion = ((FootClass *)this)->Locomotion.get();
		if (locomotion != NULL) {
			locomotion->Begin_Fall();
		}
	} else {
		Assign_Destination(NULL);
		IsLetGoByLocomotor = true;
		Assign_Destination(NULL);
	}
}


/// <summary>
/// Records a kill of victim for the object that let this vehicle go, or for its house. With neither,
/// the kill is credited to this vehicle when fallback_to_self is set and is not recorded otherwise.
/// </summary>
void TechnoClass::Credit_Let_Go_Kill(ObjectClass * victim, bool fallback_to_self)
{
	if (LetGoBy != NULL) {
		victim->Record_The_Kill(LetGoBy);
	} else if (LetGoByHouse != NULL) {
		victim->Record_The_Kill_By_House(LetGoByHouse);
	} else if (fallback_to_self) {
		victim->Record_The_Kill(this);
	}
}


void TechnoClass::Release_Warp(void)
{
	if (TemporalImUsing && TemporalImUsing->Target != NULL) {
		TemporalImUsing->Let_Go();
	}
}


/// <summary>
/// Crushes what stands where this vehicle lands after a locomotor let it go in the air
/// (JumpjetLocomotionClass, 0x54CA90). A vehicle that lands on a bridge deck checks the objects on
/// the deck, and any other checks the ground. Only the first object on the cell, apart from this one,
/// decides what happens. A vehicle or structure there blocks the landing and is left alone. A
/// soldier is crushed, and so is everything after it on the cell. Any other object takes damage
/// from CrushWarhead equal to its strength, ignoring its defenses; with no CrushWarhead it takes
/// none. With a holder, the holder is the attacker and no house is passed; without one, the vehicle
/// is the attacker and its LetGoByHouse is passed.
/// </summary>
/// <returns>bool; Is the landing blocked by a vehicle or structure on the cell?</returns>
bool TechnoClass::Crush_On_Landing(void)
{
	ObjectClass * object = Map[Get_Coord()].Cell_Occupier(IsOnBridge);
	if (object == this && object != NULL) {
		object = object->Next;
	}
	if (object == NULL) {
		return(false);
	}
	if (object->RTTI == RTTI_UNIT || object->RTTI == RTTI_BUILDING) {
		return(true);
	}

	if (object->RTTI == RTTI_INFANTRY) {
		while (object != NULL) {
			ObjectClass * next = object->Next;
			if (object != this && !Debug_Blocks_Damage(object)) {
				Sound_Effect(object->Class_Of()->CrushSound, PositionCoord);
				Credit_Let_Go_Kill(object, true);
				object->Mark(MARK_UP);
				object->Limbo();
				object->Delete_Me();
			}
			object = next;
		}
	} else if (Rule->CrushWarhead != NULL) {
		int damage = object->Strength;
		TechnoClass * attacker = LetGoBy != NULL ? LetGoBy : this;
		HouseClass * house = LetGoBy != NULL ? NULL : LetGoByHouse;
		object->Take_Damage(damage, 0, Rule->CrushWarhead, attacker, true, false, house);
	}
	return(false);
}


/// <summary>
/// Destroys this vehicle where a locomotor let it go onto ground it cannot stand on
/// (gamemd 0x746209). The CrushWarhead and then the C4Warhead burst at its position, each for its
/// strength times FallingDamageMultiplier, with the holder as the source. The vehicle is removed
/// afterwards, and a kill the blast leaves unrecorded is credited to the holder or its house.
/// </summary>
void TechnoClass::Explode_On_Landing(void)
{
	TechnoClass * owner = LetGoBy != NULL ? LetGoBy : this;
	int const strength = Rule->CurrentStrengthDamage ? Strength : TClass->MaxStrength;
	int const damage = static_cast<int>(strength * Rule->FallingDamageMultiplier);
	Explosion_Damage(PositionCoord, damage, owner, Rule->CrushWarhead, true, LetGoByHouse);
	if (IsActive) {
		Explosion_Damage(PositionCoord, damage, owner, Rule->C4Warhead, true, LetGoByHouse);
	}
	if (IsActive) {
		Credit_Let_Go_Kill(this, false);
		Delete_Me();
	}
}


bool TechnoClass::Is_Selected_When_Landed(void)
{
	bool const selected = SelectionAtShot == SelectionClears;
	SelectionAtShot = -1;
	return(selected);
}


double TechnoClass::Armor_Multiplier_Against(WarheadTypeClass const * warhead, HouseClass const * attacker)
{
	double const armor = House->Country_Armor_Multiplier(TClass) * ArmorBias * AttachedEffects.Armor_Multiplier(this, warhead, attacker);
	return(Has_Ability(ABILITY_STRONGER) ? armor * Rule->VeteranArmor : armor);
}


/// <summary>
/// Whether MindControl.ThreatDelay still keeps the shooter, an ally of the house this unit was taken from, from aiming at it on its
/// own (Phobos).
/// </summary>
bool TechnoClass::Is_Spared_After_Capture(TechnoClass const * shooter) const
{
	if (ControlledThreatFrame <= Frame || MindControlledBy == NULL || shooter->IsBerzerk) {
		return(false);
	}
	HouseClass const * const original = Original_Owner();
	return(original != NULL && shooter->House->Is_Ally(original));
}


/// <summary>
/// Puts this vehicle under the source's control: the locomotor named carries it, with its own
/// locomotor riding along until it is let go (FootClass::ImbueLocomotor, 0x710000). Nothing
/// happens when the named locomotor cannot carry another.
/// </summary>
void TechnoClass::Imbue_Locomotor(TechnoClass * source, WarheadTypeClass const * warhead)
{
	if (!Is_Foot() || source == NULL) {
		return;
	}
	FootClass * foot = (FootClass *)this;
	std::unique_ptr<ILocomotion> carrier = Create_Locomotor(warhead->Locomotor);
	IPiggyback * piggy = carrier != nullptr ? Piggyback_Of(carrier.get()) : NULL;
	if (piggy == NULL) {
		return;
	}
	if (SpawnManager) {
		SpawnManager->Kill_Nodes();
	}
	// The vehicle gives up the cell it was entering and its step, and stands where it is lifted (ImbueLocomotor, 0x71016F to 0x7101CF).
	foot->Locomotion->Mark_All_Occupation_Bits(MARK_UP);
	foot->Locomotion->Stop_Moving();
	foot->Drop_Step();
	Mark(MARK_UP);
	if (JumpjetLocomotionClass * const jumpjet = dynamic_cast<JumpjetLocomotionClass *>(carrier.get())) {
		jumpjet->Lifter = warhead;
	}
	carrier->Link_To_Object(this);
	std::unique_ptr<ILocomotion> own = std::move(foot->Locomotion);
	piggy->Begin_Piggyback(own);
	foot->Locomotion = std::move(carrier);
	Mark(MARK_DOWN);

	IsLetGoByLocomotor = false;
	IsCrashing = false;
	Set_Ref(this, LetGoBy, NULL);
	LetGoByHouse = source->House;
	Set_Ref(this, LocomotorSource, source);
	Set_Ref(source, source->LocomotorTarget, this);
	Assign_Target(NULL);
	// A held vehicle refuses new destinations, so the carrier is sent to the source before the hold is set (ImbueLocomotor, 0x710000).
	foot->Assign_Destination(source);
	IsAttackedByLocomotor = true;
	DebugString("Locomotor: %s lifts %s\n", source->TClass->Name(), TClass->Name());
}


/// <summary>
/// Hands this object's slaves to the object it turns into, as a slave miner does when it
/// deploys or packs up (SlaveManagerClass::SetOwner, 0x6AF580). The new object's own manager is
/// killed off first, so its docked slaves die and any slaves out in the field are freed.
/// </summary>
void TechnoClass::Transfer_Slaves(TechnoClass * to)
{
	if (!SlaveManager || to == NULL) {
		return;
	}
	if (to->SlaveManager) {
		to->SlaveManager->Free_All(NULL);
		to->SlaveManager.reset();
	}
	to->SlaveManager = std::move(SlaveManager);
	SlaveManager.reset();
	to->SlaveManager->Set_Owner(to);
}


/// <summary>
/// Picks a DistributedFire object's next target from its last threat scan
/// (TechnoClass::DistributedFire, 0x709550): the most threatening target it has not fired at
/// since it last went through them all, or, once it has fired at every one, the most
/// threatening of all. Returns NULL when the scan found nothing.
/// </summary>
AbstractClass * TechnoClass::Distributed_Target(void)
{
	if (ThreatCandidates.empty()) {
		Referrers_Removed(this, AttackedTargets);
		AttackedTargets.clear();
		return(NULL);
	}
	std::erase_if(AttackedTargets, [this](TechnoClass * shot) {
		bool const gone = std::none_of(ThreatCandidates.begin(), ThreatCandidates.end(), [shot](std::pair<TechnoClass *, int> const & entry) { return(entry.first == shot); });
		if (gone) {
			Referrer_Removed(this, shot);
		}
		return(gone);
	});

	for (int pass = 0; pass < 2; pass++) {
		TechnoClass * best = NULL;
		int bestvalue = -1;
		for (auto const & entry : ThreatCandidates) {
			if (entry.second > bestvalue && std::find(AttackedTargets.begin(), AttackedTargets.end(), entry.first) == AttackedTargets.end()) {
				best = entry.first;
				bestvalue = entry.second;
			}
		}
		if (best != NULL) {
			return(best);
		}
		Referrers_Removed(this, AttackedTargets);
		AttackedTargets.clear();
	}
	return(NULL);
}
