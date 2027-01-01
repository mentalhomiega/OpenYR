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

/* $Header: /CounterStrike/UNIT.CPP 1     3/03/97 10:26a Joe_bostic $ */
/***********************************************************************************************
 ***              C O N F I D E N T I A L  ---  W E S T W O O D  S T U D I O S               ***
 ***********************************************************************************************
 *                                                                                             *
 *                 Project Name : Command & Conquer                                            *
 *                                                                                             *
 *                    File Name : UNIT.CPP                                                     *
 *                                                                                             *
 *                   Programmer : Joe L. Bostic                                                *
 *                                                                                             *
 *                   Start Date : September 10, 1993                                           *
 *                                                                                             *
 *                  Last Update : November 3, 1996 [JLB]                                       *
 *                                                                                             *
 *---------------------------------------------------------------------------------------------*
 * Functions:                                                                                  *
 *   Recoil_Adjust -- Adjust pixel values in direction specified.                              *
 *   UnitClass::AI -- AI processing for the unit.                                              *
 *   UnitClass::APC_Close_Door -- Closes an APC door.                                          *
 *   UnitClass::APC_Open_Door -- Opens an APC door.                                            *
 *   UnitClass::Active_Click_With -- Intercepts the active click to see if deployment is possib*
 *   UnitClass::Active_Click_With -- Performs specified action on specified cell.              *
 *   UnitClass::Approach_Target -- Handles approaching the target in order to attack it.       *
 *   UnitClass::Assign_Destination -- Assign a destination to a unit.                          *
 *   UnitClass::Blocking_Object -- Determines how a object blocks a unit                       *
 *   UnitClass::Can_Enter_Cell -- Determines cell entry legality.                              *
 *   UnitClass::Can_Fire -- Determines if turret can fire upon target.                         *
 *   UnitClass::Click_With -- Handles player map clicking while this unit is selected.         *
 *   UnitClass::Credit_Load -- Fetch the full credit value of cargo carried.                   *
 *   UnitClass::Crew_Type -- Fetches the kind of crew that this object produces.               *
 *   UnitClass::Debug_Dump -- Displays the status of the unit to the mono monitor.             *
 *   UnitClass::Desired_Load_Dir -- Determines the best cell and facing for loading.           *
 *   UnitClass::Draw_It -- Draws a unit object.                                                *
 *   UnitClass::Edge_Of_World_AI -- Check for falling off the edge of the world.               *
 *   UnitClass::Enter_Idle_Mode -- Unit enters idle mode state.                                *
 *   UnitClass::Fire_Direction -- Determines the direction of firing.                          *
 *   UnitClass::Firing_AI -- Handle firing logic for this unit.                                *
 *   UnitClass::Flag_Attach -- Attaches a house flag to this unit.                             *
 *   UnitClass::Flag_Remove -- Removes the house flag from this unit.                          *
 *   UnitClass::Goto_Clear_Spot -- Finds a clear spot to deploy.                               *
 *   UnitClass::Goto_Tiberium -- Search for and head toward nearest available Tiberium patch.  *
 *   UnitClass::Greatest_Threat -- Fetches the greatest threat for this unit.                  *
 *   UnitClass::Harvesting -- Harvests tiberium at the current location.                       *
 *   UnitClass::Init -- Clears all units for scenario preparation.                             *
 *   UnitClass::Limbo -- Limbo this unit.                                                      *
 *   UnitClass::Mission_Guard -- Special guard mission override processor.                     *
 *   UnitClass::Mission_Guard_Area -- Guard area logic for units.                              *
 *   UnitClass::Mission_Harvest -- Handles the harvesting process used by harvesters.          *
 *   UnitClass::Mission_Hunt -- This is the AI process for aggressive enemy units.             *
 *   UnitClass::Mission_Move -- Handles special move mission overrides.                        *
 *   UnitClass::Mission_Repair -- Handles finding and proceeding on a repair mission.          *
 *   UnitClass::Mission_Unload -- Handles unloading cargo.                                     *
 *   UnitClass::Offload_Tiberium_Bail -- Offloads one Tiberium quantum from the object.        *
 *   UnitClass::Ok_To_Move -- Queries whether the vehicle can move.                            *
 *   UnitClass::Overlap_List -- Determines overlap list for units.                             *
 *   UnitClass::Overrun_Square -- Handles vehicle overrun of a cell.                           *
 *   UnitClass::Per_Cell_Process -- Performs operations necessary on a per cell basis.         *
 *   UnitClass::Pip_Count -- Fetches the number of pips to display on unit.                    *
 *   UnitClass::Random_Animate -- Handles random idle animation for the unit.                  *
 *   UnitClass::Read_INI -- Reads units from scenario INI file.                                *
 *   UnitClass::Receive_Message -- Handles receiving a radio message.                          *
 *   UnitClass::Reload_AI -- Perform reload logic for this unit.                               *
 *   UnitClass::Rotation_AI -- Process any turret or body rotation.                            *
 *   UnitClass::Scatter -- Causes the unit to scatter to a nearby location.                    *
 *   UnitClass::Set_Speed -- Initiate unit movement physics.                                   *
 *   UnitClass::Shape_Number -- Fetch the shape number to use for this unit.                   *
 *   UnitClass::Should_Crush_It -- Determines if this unit should crush an object.             *
 *   UnitClass::Start_Driver -- Starts driving and reserves destination cell.                  *
 *   UnitClass::Take_Damage -- Inflicts damage points on a unit.                               *
 *   UnitClass::Tiberium_Check -- Search for and head toward nearest available Tiberium patch. *
 *   UnitClass::Tiberium_Load -- Determine the Tiberium load as a percentage.                  *
 *   UnitClass::Try_To_Deploy -- The unit attempts to "deploy" at current location.            *
 *   UnitClass::UnitClass -- Constructor for units.                                            *
 *   UnitClass::Unlimbo -- Removes unit from stasis.                                           *
 *   UnitClass::What_Action -- Determines action to perform on specified cell.                 *
 *   UnitClass::What_Action -- Determines what action would occur if clicked on object.        *
 *   UnitClass::Write_INI -- Store the units to the INI database.                              *
 *   UnitClass::delete -- Deletion operator for units.                                         *
 *   UnitClass::new -- Allocate a unit slot and adjust access arrays.                          *
 *   UnitClass::~UnitClass -- Destructor for unit objects.                                     *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */

#include "always.h"
#include "mapparse.h"
#include "perfstat.h"

#include "playerdisplay.h"
#include "unit.h"

#include "_bench.h"
#include "gpudraw.h"
#include "_convert.h"
#include "_map.h"
#include "_mixfile.h"
#include "_rect.h"
#include "_rtti.h"
#include "_rules.h"
#include "_surface.h"
#include "_tactica.h"
#include "aircraft.h"
#include "airctype.h"
#include "anim.h"
#include "armortypes.h"
#include "astar.h"
#include "bench.h"
#include "blit.h"
#include "bsurface.h"
#include "building.h"
#include "builtype.h"
#include "bullet.h"
#include "bullettype.h"
#include "ccrand.h"
#include "cell.h"
#include "classids.h"
#include "combat.h"
#include "conquer.h"
#include "dbgprint.h"
#include "debugmode.h"
#include "objectkeyrules.h"
#include "draw.h"
#include "drive.h"
#include "economyrules.h"
#include "emissive.h"
#include "emissive_surface.h"
#include "fog.h"
#include "house.h"
#include "houstype.h"
#include "incdec.h"
#include "infantry.h"
#include "infatype.h"
#include "inline.h"
#include "ion.h"
#include "ipiggy.h"
#include "isotype.h"
#include "lightcon.h"
#include "mixfile.h"
#include "mono.h"
#include "overlay.h"
#include "overtype.h"
#include "partsys.h"
#include "phobosobject.h"
#include "phobosrules.h"
#include "phobostechno.h"
#include "productionrules.h"
#include "revent.h"
#include "rules.h"
#include "savestream.h"
#include "scheme.h"
#include "session.h"
#include "shapeset.h"
#include "sun.h"
#include "swizzle.h"
#include "tactical.h"
#include "teleport.h"
#include "tag.h"
#include "tagtype.h"
#include "jumpjet.h"
#include "team.h"
#include "terrain.h"
#include "terrtype.h"
#include "tiberium.h"
#include "tracker.h"
#include "tube.h"
#include "unitservice.h"
#include "unittype.h"
#include "voc.h"
#include "vox.h"
#include "_voxel.h"
#include "warhead.h"
#include "warheadrules.h"
#include "voxelcachekey.h"
#include "weapon.h"

#include "bench.hh"
#include "color.hh"
#include "simmath.h"
#include "tube.hh"
#include "agentbridge.h"
#include "keptshape.h"
#include "tevent.h"
#include "watchview.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <unordered_map>
#include <unordered_set>
#include <vector>

char const * const UnitClass::INI_NAME = "Units";

Rect UnitCompositeDirtyRect(RECT_NONE);

namespace {


struct VoxelCompositeKey {
	void const * Type;
	int Body;
	int Turret;
	int Barrel;

	bool operator == (VoxelCompositeKey const &) const = default;
};

struct VoxelCompositeHash {
	std::size_t operator () (VoxelCompositeKey const & key) const
	{
		std::uint64_t hash = std::uint64_t(reinterpret_cast<std::uintptr_t>(key.Type));
		for (int const part : {key.Body, key.Turret, key.Barrel}) {
			hash = hash * 0x9E3779B97F4A7C15ull + unsigned(part);
		}
		return(std::size_t(hash ^ (hash >> 32)));
	}
};

// Finished turreted vehicle pictures on the scratch surface; the entries live in VoxelStaticBuffer.
std::unordered_map<VoxelCompositeKey, StaticBufferClass::Entry *, VoxelCompositeHash> VoxelComposites;
unsigned VoxelCompositesGeneration = 0;

void Sync_Voxel_Composites()
{
	if (VoxelCompositesGeneration != ObjectTypeClass::VoxelIndexGeneration) {
		VoxelComposites.clear();
		VoxelCompositesGeneration = ObjectTypeClass::VoxelIndexGeneration;
	}
}

}


int UnitClass::Visceroid_Fire_List[FACING_COUNT] = { 100, 105, 110, 115, 120, 125, 90, 95 };


/*
**	This is the list of animation stages to use when the harvester
**	is to dump its load into the refinery. The offsets are based from the
**	start of the dump animation.
*/
int UnitClass::Harvester_Load_List[FACING_COUNT] = {4, 5, 6, 7, 0, 1, 2, 3};


/***********************************************************************************************
 * UnitClass::UnitClass -- Constructor for units.                                              *
 *                                                                                             *
 *    This constructor for units will initialize the unit into the game                        *
 *    system. It will be placed in all necessary tracking lists. The initial condition will    *
 *    be in a state of limbo.                                                                  *
 *                                                                                             *
 * INPUT:   classid  -- The type of unit to create.                                            *
 *                                                                                             *
 *          house -- The house owner of this unit.                                             *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   04/21/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
UnitClass::UnitClass(UnitTypeClass const * type, HouseClass * house) :
	BASECLASS(house),
	Class((UnitTypeClass *)type),
	Flagged(HOUSE_NONE),
	IsDumping(false),
	IsHarvesting(false),
	IsSimpleDeployed(false),
	IsLandingToDeploy(false),
	SimpleDeployFrame(-1),
	GunnerPassengers(0),
	MirageType(NULL),
	MirageBlockedUntil(0),
	MirageCreationFrame(0),
	MirageBlinkUntil(0),
	FiringSyncDelay(-1),
	VisceroidFacing(FACING_NONE),
	DeathCounter(-1),
	IsSinkingWreck(false),
	FollowingMe(NULL),
	IsFollowing(false),
	IsCompositingToEightBitSurface(false),
	Charge(0),
	Unused1(0)
{
	Create_ID();
	Units.Add(this);
	SecondaryFacing.Set(PrimaryFacing.Current());

	if (Class != NULL) {
		Locomotion = Create_Locomotor(Class->Locomotor);
		Locomotion->Link_To_Object(this);
	}

	if (Class != NULL) {
		PrimaryFacing.Set_ROT(Class->ROT);
		SecondaryFacing.Set_ROT(Class->Turret_ROT());
		Ammo = Class->Initial_Ammo();
		IsCloakable = Class->IsCloakable;
		Strength = Class->MaxStrength;
		EstimatedHealth = Strength;
		Shield.Init(Class);
	}

	Reload = 0;

	if (Class != NULL) {
		Charge = Class->StartCharge;
	}

	if (House != NULL) {
		House->Tracking_Add(this);
	}

	Init();

	TargetTracker.Add_Index(Fetch_ID(), this);

	// A country that lists this type in VeteranUnits= makes its new vehicles veterans.
	if (House != NULL && House->Class != NULL && Class != NULL && House->Class->VeteranUnits.Is_In_List(Class)) {
		Veterancy.Set_Veteran(true);
	}

	// A house that has spied on a war factory gets its trainable land vehicles as veterans.
	if (House != NULL && House->IsWarFactoryInfiltrated && Class != NULL && Class->IsTrainable && !Class->IsNaval) {
		Veterancy.Set_Veteran(true);
	}
	if (House != NULL && House->IsNavalSpied && Class != NULL && Class->IsTrainable && Class->IsNaval) {
		Veterancy.Set_Veteran(true);
	}

	// An Academy structure of the house raises the veterancy of its new trainable objects (Ares).
	if (House != NULL) {
		House->Apply_Academy(this);
	}

	if (Class != NULL && Class->IsGunner) {
		Set_Turret_Weapon(0);
	}

	Create_Initial_Payload();
}


/***********************************************************************************************
 * UnitClass::~UnitClass -- Destructor for unit objects.                                       *
 *                                                                                             *
 *    This destructor will lower the unit count for the owning house as well as inform any     *
 *    other units in communication, that this unit is about to leave reality.                  *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   08/15/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
UnitClass::~UnitClass(void)
{
	if (GameActive && Class != NULL) {

		if (House->Can_Build(Class, false, false) == -1) {
			House->IsRecalcNeeded = true;
		}

		/*
		**	Remove this member from any team it may be associated with. This must occur at the
		**	top most level of the inheritance hierarchy because it may call virtual functions.
		*/
		if (Team != NULL) {
			Team->Remove(this);
			Team = NULL;
		}

		House->Tracking_Remove(this);

		/*
		**	If there are any cargo members, delete them.
		*/
		while (Cargo.Is_Something_Attached()) {
			delete Cargo.Detach_Object();
		}

		Limbo();
	}

	Detach_This_From_All(this);
	Units.Delete(this);
	TargetTracker.Remove_Index(Fetch_ID());
	IsActive = false;
}


#ifdef _DEBUG
/***********************************************************************************************
 * UnitClass::Debug_Dump -- Displays the status of the unit to the mono monitor.               *
 *                                                                                             *
 *    This displays the current status of the unit class to the mono monitor. By this display  *
 *    bugs may be tracked down or prevented.                                                   *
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
void UnitClass::Debug_Dump(MonoClass * mono) const
{
	mono->Set_Cursor(0, 0);
	mono->Set_Cursor(47, 5);mono->Printf("%02X:%02X", SecondaryFacing.Current(), SecondaryFacing.Desired());

	mono->Set_Cursor(1, 11);mono->Printf("%3d", Storage.Get_Total_Amount());
	mono->Set_Cursor(7, 11);mono->Printf("%5d", Storage.Get_Total_Value());

	mono->Fill_Attrib(66, 13, 12, 1, IsDumping ? MonoClass::INVERSE : MonoClass::NORMAL);

	BASECLASS::Debug_Dump(mono);
}
#endif


/// <summary>
/// Handles a unit's passage through a tunnel.
/// This routine walks the vehicle along the segments of the tube it entered, following the
/// tunnel's slope, and hands it back to the map at the far mouth. If the exit cell is
/// already spoken for the unit waits underground, first shooing any idle occupier away.
/// </summary>
void UnitClass::Tunnel_AI(void)
{
	Coord coord;
	bool finished = Tubes[CurrentTube]->Dirs[CurrentTubeDir] == FACING_NONE;
	if (!finished) {
		int distance = Distance(LastTubeCoord);
		TubeClass * tube = Tubes[CurrentTube];
		Get_Coord();	/// Result discarded.

		DirType direction_temp;
		DirType direction = direction_temp.Direction(Center_Coord(), LastTubeCoord);
		int speed = (int)(static_cast<int>(Class->MaxSpeed) * 1.5);

		Coord exit(tube->Exit);
		Coord enter(tube->Enter);
		int height_step = tube->Count;
		int enter_height = Map.Get_Height_GL(enter);
		height_step = (Map.Get_Height_GL(exit) - enter_height) / height_step;

		if (distance <= speed) {
			CurrentTubeDir++;
			FacingType tube_dir = tube->Dirs[CurrentTubeDir];
			finished = tube_dir == FACING_NONE;
			PositionCoord = LastTubeCoord;

			if (!finished) {
				coord = Adjacent_Cell(LastTubeCoord, tube_dir);
				Coord delta = Map[coord].Cell_Coord() - Map[LastTubeCoord].Cell_Coord();
				LastTubeCoord += Coord(delta.X, delta.Y, 0);
				LastTubeCoord.Z += height_step;

				DirType dir = DirType().Direction(Center_Coord(), LastTubeCoord);
				Coord new_coord = Move_Coord(PositionCoord, dir, speed - distance);
				double divisor;
				if (tube_dir % 2) {
					divisor = CELL_LEPTON_H * M_SQRT2;
				} else {
					divisor = CELL_LEPTON_H;
				}
				new_coord.Z += (speed - distance) / divisor * height_step;
				PositionCoord = new_coord;
				return;
			}
		} else {
			FacingType tube_dir = tube->Dirs[CurrentTubeDir];
			Coord new_coord = Move_Coord(Get_Coord(), direction, speed);
			double divisor;
			if (tube_dir % 2) {
				divisor = CELL_LEPTON_H * M_SQRT2;
			} else {
				divisor = CELL_LEPTON_H;
			}
			new_coord.Z += (speed) / divisor * height_step;
			PositionCoord = new_coord;
			return;
		}
	}

	if (finished) {
		CellClass * cellptr = &Map[Get_Coord()];
		bool was_down = true;
		bool was_marked = true;

		// A list of its own: an object that scatters may move to the head of the cell's chain.
		for (ObjectClass * occupier : cellptr->Occupiers()) {
			if (occupier == this) {
				was_marked = false;
			} else {
				if (occupier->RTTI == RTTI_UNIT || occupier->RTTI == RTTI_INFANTRY) {
					if (!((FootClass *)occupier)->Locomotion->Is_Moving()) {
						Coord scatter_coord(0, 0, 0);
						occupier->Scatter(scatter_coord, true, true);
					}
					was_down = false;
				}
			}
		}

		if (was_down) {
			TubeClass * tube = Tubes[CurrentTube];
			Cell exit_cell = tube->Exit;
			Coord exit_coord(exit_cell, LastTubeCoord.Z);
			PositionCoord = exit_coord;
			CurrentTube = TUBE_NONE;

			if (was_marked) Mark(MARK_DOWN);

			if (NavCom == cellptr) {
				Scatter(Coord(0, 0, 0), true, true);
			}

			IsPlanningToLook = true;
			Per_Cell_Process(PCP_END);
			Set_Speed(1);

			TubeClass * tube_here = Map[Get_Coord()].Get_Tunnel();
			if (tube_here != NULL) {
				PrimaryFacing.Set(DirType(DirType(tube_here->EnterDir).As_Int() - DirType(FACING_135).As_Int() - 1).Snap_To_8());
			}
		} else {
			Set_Speed(0);
		}
	}
}


/***********************************************************************************************
 * UnitClass::AI -- AI processing for the unit.                                                *
 *                                                                                             *
 *    This routine will perform the AI processing necessary for the unit. These are non-       *
 *    graphic related operations.                                                              *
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
void UnitClass::AI(void)
{
	// A deactivated vehicle throws a spark about once every 30 frames, staggered by position and ID. The first random
	// draw is the Y offset and the second the X offset, as gamemd's UnitClass::Update (0x7360C0) orders them.
	if (IsDeactivated && (PositionCoord.X / 10 + Frame + (PositionCoord.Y / 10) * 0x10000 + Fetch_ID()) % 30 == 0) {
		int const dy = Random_Pick(-100, 100);
		int const dx = Random_Pick(-100, 100);
		if (Rule->DefaultSparkSystem != NULL) {
			new ParticleSystemClass(Rule->DefaultSparkSystem, Coord(PositionCoord.X + dx, PositionCoord.Y + dy, PositionCoord.Z), NULL, NULL, Coord(0, 0, 0));
		}
	}

	if (Temporal_AI()) {
		return;
	}

	if (DeathCounter != -1) {
		if (DeathCounter++ >= Class->MaxDeathCounter) {
			Explode();
			Mark(MARK_UP);
			Kill_Cargo(NULL);
			Delete_Me();
			return;
		}
	}

	if (Charge < Class->MaxCharge && !Is_Immobilized()) {
		Charge++;
	}

	if (CurrentTube >= TUBE_FIRST) {
		Tunnel_AI();
		Update_Radar_Position();
		return;
	}

	if (!FiringState.Is_Sequence_Paused()) {
		FiringSyncDelay = std::max(-1, FiringSyncDelay - 1);
	}

	if (Rule->BuildConst.Is_In_List(Class->DeploysInto)) {
		if (House->IsBaseBuilding && !House->Is_Human_Player()) {
			if (Session.Type != GAME_NORMAL && House->ConYards.Count() == 0) {
				if (CurrentMission != MISSION_HUNT && CurrentMission != MISSION_UNLOAD) {
					Assign_Mission(MISSION_HUNT);
				}
			}
		}
	}

	/*
	**	Act on new orders if the unit is at a good position to do so.
	*/
	if (Ready_To_Commence()) {
//		if (MissionQueue == MISSION_NONE) Enter_Idle_Mode();
		Commence();
	}
	BASECLASS::AI();
	if (IsActive) {
		Ammo_Deploy_AI();
		Kept_Target_AI();
	}
	Airborne_Look();

	if (IsSinking && Advance_Sinking()) {
		if (!IsSinkingWreck) {
			Record_The_Kill(NULL);
		}
		Delete_Me();
		return;
	}

	if (!IsActive) {
		return;
	}

	/*
	**	Hack check to ensure that a harvester won't harvest if it is not harvesting.
	*/
	if (Mission != MISSION_HARVEST) {
		IsHarvesting = false;
	}

	// UnitClass::Update (0x73649C) runs UpdateDisguise only for a CanDisguise type without PermaDisguise.
	if (Class->IsCanDisguise && !Class->IsPermaDisguise) {
		Mirage_AI();
	}

	/*
	 * As FootClass::EnterAsPassenger and RemoveFirstPassenger (0x4DE630, 0x4DE710): a gunner
	 * vehicle takes the weapon its first passenger's IFVMode names, and returns to
	 * position 0 once it is empty.
	 */
	if (Class->IsGunner && Cargo.How_Many() != GunnerPassengers) {
		if (Cargo.How_Many() == 0) {
			Set_Turret_Weapon(0);
		} else if (GunnerPassengers == 0 && Cargo.Attached_Object() != NULL) {
			Set_Turret_Weapon(Cargo.Attached_Object()->TClass->IFVMode);
		}
		GunnerPassengers = Cargo.How_Many();
	}

	/*
	**	Handle combat logic for this unit. It will determine if it has a target and
	**	if so, if conditions are favorable for firing. When conditions permit, the
	**	unit will fire upon its target.
	*/
	if (!Class->IsJellyfish) {
		Firing_AI();
	}

	/*
	**	Turret rotation processing. Handles rotating radar dish
	**	as well as conventional turrets if present. If no turret present, but
	**	it decides that the body should face its target, then body rotation
	**	would occur by this process as well.
	*/
	Rotation_AI();

	/*
	**	Delete this unit if it finds itself off the edge of the map and it is in
	**	guard or other static mission mode.
	*/
	if (Edge_Of_World_AI()) {
		return;
	}

	if (Class->IsSmallVisceroid || Class->IsLargeVisceroid) {
		Visceroid_AI();
	}

	if (Class->IsJellyfish)	{
		Jellyfish_AI();
	}

	if (Class->IsLimpetDrone && Fetch_Stage() >= 10) {
		Set_Stage(0);
	}

	/*
	**	Units will reload every so often if they are under the burden of
	**	being required to reload between shots.
	*/
	Reload_AI();

	/*
	**	Transporters require special logic handled here since there isn't a MISSION_WAIT_FOR_PASSENGERS
	**	mission that they can follow. Passenger loading is merely a part of their normal operation.
	*/
	if (Class->Max_Passengers() > 0) {

		/*
		**	Double check that there is a passenger that is trying to load or unload.
		**	If not, then close the door.
		*/
		if (!Door.Is_Door_Closed() && Mission != MISSION_UNLOAD && Transmit_Message(RADIO_TRYING_TO_LOAD) != RADIO_ROGER) {
			APC_Close_Door();
		}
	}

	/*
	**	Don't start a new mission unless the vehicle is in the center of
	**	a cell (not driving) and the door (if any) is closed.
	*/
	if (Ready_To_Commence()) {
		Commence();
	}

	/*
	**	A cloaked object that is carrying the flag will always shimmer.
	*/
	if (Cloak == CLOAKED && Flagged != HOUSE_NONE) {
		Do_Shimmer();
	}

	if ((unsigned)Frame % 16 == 0) {
		if ((CurrentMission == MISSION_GUARD_AREA || CurrentMission ==  MISSION_GUARD) && !House->Is_Human_Player() && MissionQueue == MISSION_NONE) {
			if (Strength < Class->MaxStrength && (ArchiveTarget == NULL || CurrentMission == MISSION_GUARD_AREA) && !Class->IsToHarvest && !Class->IsToVeinHarvest) {
				BuildingClass * repair = Find_Unit_Repair_Facility(House, this);
				if (repair != NULL) {
					if (ArchiveTarget == NULL) {
						ArchiveTarget = &Map[Get_Coord()];
					}
					Assign_Mission(MISSION_ENTER);
					Assign_Target(NULL);
					Assign_Destination(repair);
				}
			}
		}
	}
}


/***********************************************************************************************
 * UnitClass::Rotation_AI -- Process any turret or body rotation.                              *
 *                                                                                             *
 *    This routine will handle the rotation logic for the unit's turret (if it has one) as     *
 *    well as its normal body shape.                                                           *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/30/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
void UnitClass::Rotation_AI(void)
{
	// The turret weapon of a vehicle with several turrets is the current one (TechnoClass::GetTurretWeapon, 0x70E1A0).
	WeaponTypeClass const * turret_weapon = NULL;
	if (Class->IsTurretEquipped) {
		int const which = Class->Has_Multiple_Turrets() ? std::max(CurrentWeaponNumber, 0) : 0;
		turret_weapon = Get_Class_Weapon_Data(which)->Weapon;
	}

	// A TurretSpins turret keeps turning from its own facing whatever it targets, so it is not aimed (UnitClass::UpdateRotation, 0x736990).
	if (TarCom != NULL && !IsRotating && !Class->IsRadarEquipped) {
		DirType dir = Direction(TarCom);

		if (Class->IsTurretEquipped) {

			// A turret does not turn toward a target for an OmniFire weapon, or for a vehicle whose turret has no weapon.
			if (turret_weapon != NULL && !turret_weapon->IsOmniFire) {
				SecondaryFacing.Set_Desired(dir);
			}
		} else {

			/*
			**	Non turret equipped vehicles will rotate their body to face the target only
			**	if the vehicle isn't currently moving or facing the correct direction. This
			**	applies only to tracked vehicles. Wheeled vehicles never rotate to face the
			**	target, since they aren't maneuverable enough.
			*/
			if (Class->Speed == SPEED_TRACK && NavCom == NULL && !Locomotion->Is_Moving() && PrimaryFacing.Current() == dir) {
				PrimaryFacing.Set_Desired(dir);
			}
		}
	}

	if (Class->IsRadarEquipped) {
		SecondaryFacing.Set((Dir256)(SecondaryFacing.Current().As_Dir256() + DIR_STEP_32));
	} else {

		IsRotating = false;
		if (Class->IsTurretEquipped) {

			if (SecondaryFacing.Is_Rotating()) {

				/*
				**	If no further rotation is necessary, flag that the rotation
				**	has stopped.
				*/
				IsRotating = SecondaryFacing.Is_Rotating();
			} else if (TarCom == NULL) {

				// An idle turret stays where it is for GuardAreaTargetingDelay plus 5 frames after a shot, and while the
				// vehicle is deployed or bunkered. Then it turns toward where the vehicle is heading, or back to the hull
				// (UnitClass::UpdateRotation, 0x736990).
				bool const settled = Frame - LastFireFrame >= Rule->GuardAreaTargetingDelay + 5 && BunkerLinkedItem == NULL;
				bool const deployed = Class->IsSimpleDeployer && IsSimpleDeployed;
				if (settled && !deployed && Class->Unit.Armament.IsTurretReturning.value_or(true)) {
					if (NavCom == NULL) {
						SecondaryFacing.Set_Desired(PrimaryFacing.Current());
					} else if (!IsAttackedByLocomotor) {
						SecondaryFacing.Set_Desired(Direction(NavCom));
					}
				}
			}
		}
	}
}


/***********************************************************************************************
 * UnitClass::Edge_Of_World_AI -- Check for falling off the edge of the world.                 *
 *                                                                                             *
 *    When a unit leaves the map it will be eliminated. This routine checks for this case      *
 *    and eliminates the unit accordingly.                                                     *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  bool; Was the unit eliminated by this routine?                                     *
 *                                                                                             *
 * WARNINGS:   Be sure to check for the return value and if 'true' abort any further processing*
 *             of the unit since it is dead. Only call this routine once per unit per          *
 *             game logic loop.                                                                *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/30/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
bool UnitClass::Edge_Of_World_AI(void)
{
	if (Mission == MISSION_GUARD && !Map.In_Radar(Get_Coord()) && IsLocked) {
		if (Team != NULL) Team->IsLeaveMap = true;
		Stun();
		Delete_Me();
		return(true);
	}
	return(false);
}


/***********************************************************************************************
 * UnitClass::Reload_AI -- Perform reload logic for this unit.                                 *
 *                                                                                             *
 *    A unit with ammunition regains one shot each time its reload timer runs out. The timer   *
 *    is set by Start_Reloading when the unit fires.                                           *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   Only call this routine once per unit per game logic loop.                       *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/30/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
void UnitClass::Reload_AI(void)
{
	// A unit that cannot fire on the move does not count its timer down while its locomotor moves (UnitClass::Reload, 0x736CA0).
	if (!Class->IsMobileFire && Locomotion->Is_Moving() && Reload > 0) {
		Reload = Reload + 1;
	}

	Reload_Ammunition();
}


/// <summary>
/// Should this unit deploy in order to attack?
/// This routine is used to decide whether a deployable vehicle such as the tick tank is
/// better off digging in before it opens fire. A computer controlled tick tank only
/// bothers when its target warrants it and there is somewhere legal to set down.
/// </summary>
/// <returns>bool; Should the unit deploy before firing?</returns>
bool UnitClass::Deploy_To_Fire(void) const
{
	if (Class->IsDeployToFire) {
		return(true);
	}

	if (Class->DeploysInto != NULL && Class->DeploysInto->IsTickTank) {
		if (!House->Is_Human_Player() && TarCom != NULL) {
			switch (TarCom->What_Am_I()) {
				case RTTI_INFANTRY:
					return(false);

				case RTTI_UNIT:
					if (Map[Get_Coord()].Can_Build_Here()) {
						return(true);
					}
					return(false);

				case RTTI_BUILDING:
					return(false);
			}
		}
	}
	return(false);
}


/***********************************************************************************************
 * UnitClass::Firing_AI -- Handle firing logic for this unit.                                  *
 *                                                                                             *
 *    This routine wil check for and perform any firing logic required of this unit.           *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   This should be called only once per unit per game logic loop.                   *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/30/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
void UnitClass::Firing_AI(void)
{
	if (TarCom != NULL && PrimaryWeapon != NULL) {

		/*
		**	Determine which weapon can fire. First check for the primary weapon. If that weapon
		**	cannot fire, then check any secondary weapon. If neither weapon can fire, then the
		**	failure code returned is that from the primary weapon.
		*/
		int primary = What_Weapon_Should_I_Use(TarCom);
		FireErrorType ok = Can_Fire(TarCom, primary);
		WeaponTypeClass const * weapon = Get_Class_Weapon_Data(primary)->Weapon;

		if (weapon) {
			WarheadTypeClass const * warhead = weapon->WarheadPtr;
			if (warhead && warhead->IsWebby && TarCom->RTTI == RTTI_INFANTRY) {
				InfantryClass * inf = dynamic_cast<InfantryClass*>(TarCom);
				if (inf && inf->ProneStruggleTimer > warhead->WebDuration / 4) {
					Assign_Target(NULL);
					Assign_Mission(MISSION_GUARD);
					ok = FIRE_CANT;
				}
			}
		}

		if ((ok == FIRE_OK || ok == FIRE_FACING) && Deploy_To_Fire()) {
			Assign_Mission(MISSION_UNLOAD);
			return;
		}


		if (ok == FIRE_OK && weapon != NULL && weapon->IsOmniFire) {
			Turn_Body_For_Omni_Fire(*weapon);
		}

		if (ok == FIRE_REARM && weapon != NULL && Class->Unit.Armament.IsTrackingTarget.value_or(Rule->UnitDefault.General.IsTrackingTarget)) {
			Turn_Body_While_Reloading(*weapon);
		}

		switch (ok) {
			case FIRE_ILLEGAL:
				if (Combat_Damage(primary) < 0) {
					ObjectClass * obj = dynamic_cast<ObjectClass*>(TarCom);
					if (!Can_Heal(obj)) {
						Assign_Target(NULL);
					} else if (obj->HealthRatio >= Rule->ConditionGreen) {
						Assign_Target(NULL);
					}
				}
				break;

			case FIRE_OK:
				if (weapon != NULL && Is_Fire_Up_Type() && Is_Fire_Up_Waiting(*weapon, primary)) {
					break;
				}
				if (!Class->IsFireAnim) {
					IsFiring = false;
				}

				if (Class->IsLargeVisceroid || Class->IsSmallVisceroid) {
					Set_Stage(UnitClass::Visceroid_Fire_List[Direction(TarCom).As_Dir8()]);
					Set_Rate(5);
				}

				if (!Class->Is_Second_Weapon(primary)) {
					WeaponTypeClass const * weap = Get_Class_Weapon_Data(primary)->Weapon;
					if (weap != NULL) {
						int burst = BurstIndex % weap->Burst;
						if (burst < 2) {
							if (Class->FiringSyncFrame[burst] != -1) {
								bool is_firing_frame;
								if (FiringSyncDelay == -1) {
									FiringSyncDelay = 2 * Class->FiringFrames - 1;
									is_firing_frame = true;
								} else {
									is_firing_frame = FiringSyncDelay == Class->FiringSyncFrame[burst];
								}
								if (!is_firing_frame) {
									break;
								}
							}
						}
					}
				}

				if (weapon != NULL && !Is_Fire_Up_Type() && FiringState.Is_Sequence_Delayed(*this, *weapon, primary, false)) {
					break;
				}
				Fire_Shots_At(TarCom, primary);
				break;

			case FIRE_FACING:
				if (Class->IsLockTurret || !Class->IsTurretEquipped) {
					if (NavCom == NULL && !Locomotion->Is_Moving()) {
						PrimaryFacing.Set_Desired(Direction(TarCom));
						SecondaryFacing.Set_Desired(PrimaryFacing.Desired());
					}
				} else {
					SecondaryFacing.Set_Desired(Direction(TarCom));
				}
				break;

			case FIRE_CLOAKED:
				// A unit decloaks only when its target is close enough, as UnitClass::UpdateFiring (0x736DF0, case 9) does.
				IsFiring = false;
				if (In_Range(TarCom, primary)) {
					Do_Uncloak();
				}
				break;

			case FIRE_RANGE:
			case FIRE_MUST_DEPLOY:
				// Out of range, firing sets no course toward the target. Only a mission that approaches
				// its target does (UnitClass::UpdateFiring, 0x736DF0).
				IsFiring = false;
				break;

			case FIRE_CANT:
				// A spawner that cannot fire recalls its spawns (UnitClass::UpdateFiring, 0x736DF0, case 6).
				if (SpawnManager) {
					SpawnManager->Reset_Target();
				}
				break;
		}

		/*
		 * As UnitClass::UpdateFiring (0x736DF0): a gattling weapon spins up while it fires, faces,
		 * turns or rearms and spins down otherwise. The turret animates while a gattling weapon
		 * spins, and otherwise while the unit fires or rearms.
		 */
		if (Class->IsGattling) {
			if (ok == FIRE_OK || ok == FIRE_FACING || ok == FIRE_REARM || ok == FIRE_ROTATING) {
				Gattling_Rate_Up(1);
			} else {
				Gattling_Rate_Down(1);
			}
			if (GattlingValue > 0) {
				TurretAnimFrame++;
			}
		} else if (ok == FIRE_OK || ok == FIRE_REARM) {
			TurretAnimFrame++;
		}
	} else if (Class->IsGattling) {
		Gattling_Rate_Down(1);
		if (GattlingValue > 0) {
			TurretAnimFrame++;
		}
	}
}


/// <summary>
/// Turns the body of a vehicle without a turret toward the target of an OmniFire weapon with OmniFire.TurnToTarget.
/// </summary>
void UnitClass::Turn_Body_For_Omni_Fire(WeaponTypeClass const & weapon)
{
	if (!weapon.Keys.IsOmniFireTurning.value_or(Rule->WeaponDefault.IsOmniFireTurning) || (Class->IsTurretEquipped && !Class->IsLockTurret) || Class->IsRadarEquipped || CurrentMission == MISSION_UNLOAD || Locomotion->Is_Moving_Now()) {
		return;
	}
	PrimaryFacing.Set_Desired(Direction(TarCom));
}


/// <summary>
/// Handles the per frame logic for a visceroid.
/// This routine drives the creature's aimless wandering, sends a small visceroid off to
/// merge with any neighbor it stumbles across, and steers a wounded one onto Tiberium so
/// that it can heal.
/// </summary>
void UnitClass::Visceroid_AI(void)
{
	Cell cell = PositionCell;
	int stage = Fetch_Stage();

	if (stage >= 90) {
		if (stage % 5 == 4) {
			Set_Stage(TICKS_PER_SECOND * 2 * Random_Pick(0, 2));
			Set_Rate(1);
		}
		return;
	}

	if (stage % 30 == 29) {
		Set_Stage(TICKS_PER_SECOND * 2 * Random_Pick(0, 2));
	}
	Set_Rate(1);

	if (!Locomotion->Is_Moving()) {
		if (Class->IsSmallVisceroid) {
			FacingType facing = FACING_NW;
			for (int i = 0; i < FACING_COUNT; i++) {
				facing = FacingType(unsigned(facing + FACING_45) % FACING_COUNT);
				Cell adjacent = Adjacent_Cell(cell, facing);
				CellClass * cellptr = &Map[adjacent];
				ObjectClass * occupier = cellptr->Cell_Occupier();
				if (occupier != NULL && occupier->RTTI == RTTI_UNIT && ((UnitClass *)occupier)->Class->IsSmallVisceroid) {
					UnitClass * visceroid = (UnitClass *)occupier;
					if (visceroid->NavCom == NULL && visceroid->TarCom == NULL) {
						visceroid->Assign_Destination(this);
						VisceroidFacing = FACING_NONE;
					}
					return;
				}
			}
		}

		bool is_healing = false;
		if (HealthRatio < Rule->ConditionYellow) {
			if (Map[Center_Coord()].Land_Type() != LAND_TIBERIUM) {
				Goto_Tiberium(16);
				if (NavCom != NULL) {
					return;
				}
				VisceroidFacing = FACING_NONE;
			} else {
				VisceroidFacing = FACING_NONE;
				is_healing = true;
			}
		}

		if ((CurrentMission == MISSION_NONE || CurrentMission == MISSION_GUARD) && NavCom == NULL && TarCom == NULL) {
			FacingType dir;
			if (VisceroidFacing != FACING_NONE && Random_Pick(0, 2) != 0) {
				dir = VisceroidFacing;
			} else {
				dir = Random_Pick(FACING_FIRST, FacingType(FACING_COUNT - 1));
				VisceroidFacing = dir;
			}
			Cell adjacent = Adjacent_Cell(cell, dir);
			CellClass * cellptr = &Map[adjacent];
			if (Can_Enter_Cell(cellptr, dir, Get_Cell_Height(), &Map[cell]) == MOVE_OK && (!is_healing || cellptr->Land_Type() == LAND_TIBERIUM)) {
				Assign_Destination(cellptr);
			} else {
				VisceroidFacing = FACING_NONE;
			}
		}
	}
}


/// <summary>
/// Handles the per frame logic for a jellyfish.
/// This routine lets the jellyfish sting anything hostile that drifts into the cells
/// around it, and drives its animation between the idle and stinging states.
/// </summary>
void UnitClass::Jellyfish_AI(void)
{
	Cell pos = PositionCell;
	WeaponTypeClass const * weapon = Class->Get_Weapon(0)->Weapon;
	WarheadTypeClass const * warhead = weapon ? weapon->WarheadPtr : NULL;
	int stage = Fetch_Stage();

	bool time_to_attack = (stage % 8 == 0) || stage == 32;
	bool attacked = false;

	if (warhead != NULL && time_to_attack) {
		Cell cell = (Cell)Center_Coord();
		CellClass * cellptr = &Map[cell];
		for (int x = -1; x <= 1; x++) {
			for (int y = -1; y <= 1; y++) {
				Cell newcell = cell + Cell(x, y);
				CellClass * newcellptr = &Map[newcell];
				if (newcellptr != NULL) {
					Coord cell_crd = newcellptr->Cell_Coord();
					if (abs(cell_crd.Z - PositionCoord.Z) < 3.0 * CELL_LEPTON / 2.0) {
						ObjectClass * occupier = newcellptr->Cell_Occupier(newcellptr->IsUnderBridge && (!cellptr->IsUnderBridge || IsOnBridge));
						while (occupier != NULL) {
							ObjectClass * next = occupier->Next;
							if (occupier->IsActive && occupier->IsDown && !occupier->IsInLimbo && occupier->Is_Techno() && occupier != this) {
								TechnoClass * techno = dynamic_cast<TechnoClass *>(occupier);
								if (techno != NULL && techno != this && techno->Strength > 0) {
									UnitClass * unit = dynamic_cast<UnitClass *>(techno);
									bool visceroid = (unit != NULL && (unit->Class->IsSmallVisceroid || unit->Class->IsLargeVisceroid));

									bool invisible;
									if (unit == NULL) {
										BuildingClass * building = dynamic_cast<BuildingClass *>(techno);
										invisible = (building != NULL && (building->Class->IsInvisibleInGame));
									} else {
										invisible = false;
									}

									if (!visceroid && !invisible && !House->Is_Ally(techno)) {
										int damage = weapon->Attack * warhead->Versus(techno->TClass->Armor);
										techno->Take_Damage(damage, 0, warhead, this);
										attacked = true;
									}
								}
							}
							occupier = next;
						}
					}
					if (attacked) {
						Sound_Effect((VocType)weapon->Sound.Pick(Scen->RandomNumber));
					}
				}
			}
		}
	}

	switch (stage - 1) {

		case 15:
			if (attacked) {
				Set_Stage(16);
				Just_Set_Rate(3);
			} else {
				Set_Stage(0);
				Just_Set_Rate(1);
			}
			break;

		case 31:
			if (!time_to_attack || attacked) {
				Set_Stage(16);
				Just_Set_Rate(3);
			}
			break;

		case 32:
			if (time_to_attack && attacked) {
				Set_Stage(16);
				Just_Set_Rate(3);
			} else {
				Set_Stage(0);
				Just_Set_Rate(1);
			}
			break;

		default:
			if (stage >= 32 || stage < 0) {
				if (attacked) {
					Set_Stage(16);
					Just_Set_Rate(3);
				} else {
					Set_Stage(0);
					Just_Set_Rate(1);
				}
			}
			break;
	}

	Locomotion->Is_Moving();
}


/***********************************************************************************************
 * UnitClass::Receive_Message -- Handles receiving a radio message.                            *
 *                                                                                             *
 *    This is the handler function for when a unit receives a radio                            *
 *    message. Typical use of this is when a unit unloads from a hover                         *
 *    class so that clearing of the transport is successful.                                   *
 *                                                                                             *
 * INPUT:   from     -- Pointer to the originator of the message.                              *
 *                                                                                             *
 *          message  -- The radio message received.                                            *
 *                                                                                             *
 *          param    -- Reference to an optional parameter the might be needed to return       *
 *                      information back to the originator of the message.                     *
 *                                                                                             *
 * OUTPUT:  Returns with the radio message response.                                           *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/22/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
RadioMessageType UnitClass::Receive_Message(RadioClass * from, RadioMessageType message, intptr_t & param)
{
	BuildingClass const * from_building = NULL;

	switch (message) {

		case RADIO_WANT_RIDE:
			if (!Map[Destination_Coord()].IsUnderBridge || Is_Moving_Onto_Bridge()) {
				if (Mission == MISSION_UNLOAD) {
					return(RADIO_NEGATIVE);
				}
				if (IsTethered) {
					return(RADIO_NEGATIVE);
				}
				if (CurrentTube != TUBE_NONE) {
					return(RADIO_NEGATIVE);
				}
				return(RADIO_ROGER);
			}
			return(RADIO_NEGATIVE);

		case RADIO_HOLD_STILL:
			BASECLASS::Receive_Message(from, message, param);
			Assign_Destination(NULL);
			Assign_Target(NULL);
			Assign_Mission(MISSION_SLEEP);
			Clear_Navigation_List();
			if (!IsTethered || !In_Radio_Contact()) {
				Transmit_Message(RADIO_HELLO, from);
				Transmit_Message(RADIO_TETHER);
			}
			return(RADIO_ROGER);

		/*
		**	Asks if the passenger can load on this transport.
		*/
		case RADIO_CAN_LOAD:
			if (Class->Max_Passengers() == 0 || from == NULL || !House->Is_Ally(from)) return(RADIO_STATIC);
			if (from->RTTI == RTTI_UNIT && !Class->IsVehicleTransport) return(RADIO_STATIC);
			// A transport that is being warped out or stands on a structure's cell takes nobody aboard (UnitClass radio handler, 0x737430).
			if (IsBeingWarpedOut || Map[Get_Cell()].Cell_Building() != NULL) return(RADIO_STATIC);
			// A vehicle with a parasite inside it may not board (UnitClass radio handler, 0x737602).
			if (from->Is_Foot() && ((FootClass *)from)->ParasiteEatingMe != NULL) return(RADIO_STATIC);
			// A mind controller holding units may not board either (0x737602).
			if (from->Is_Foot() && ((FootClass *)from)->CaptureManager && ((FootClass *)from)->CaptureManager->Controlled_Count() > 0) return(RADIO_NEGATIVE);
			if (Can_Fit_Passenger(from)) {
				return(RADIO_ROGER);
			}
			return(RADIO_NEGATIVE);

		/*
		**	The refinery has told this harvester that it should begin the backup procedure
		**	so that proper unloading may take place.
		*/
		case RADIO_BACKUP_NOW: {
			BASECLASS::Receive_Message(from, message, param);
			BuildingClass const * dock = from != NULL ? from->As_BuildingClass() : NULL;
			DirType const backup = dock != NULL ? dock->Dock_Unload_Dir() : DirType(DIR_E);
			if (!IsRotating && PrimaryFacing.Current() != backup) {
				Locomotion->Do_Turn(backup);
			} else {
				if (!Locomotion->Is_Moving()) {
					TechnoClass	* whom = Contact_With_Whom();
					if (IsTethered && whom != NULL) {
						if (whom->RTTI == RTTI_BUILDING && Mission == MISSION_ENTER) {
							if (Transmit_Message(RADIO_IM_IN, whom) == RADIO_ROGER) {
								//Transmit_Message(RADIO_UNLOADED, whom);
							}
						}
					}
				}
			}
			return(RADIO_ROGER);
		}

		/*
		**	This message is sent by the passenger when it determines that it has
		**	entered the transport.
		*/
		case RADIO_IM_IN:
			if (Cargo.Total_Size() >= Class->Max_Passengers()) {
				APC_Close_Door();
			}
			return(RADIO_ATTACH);

		/*
		**	Docking maintenance message received. Check to see if new orders should be given
		**	to the impatient unit.
		*/
		case RADIO_DOCKING:

			/*
			**	A moving transport on a move mission refuses the docking request. When it is not
			**	on a move mission, the request is handled below (gamemd's DOCKING case, 0x7377D8).
			*/
			if ((Locomotion->Is_Moving() || NavCom != NULL) && Mission == MISSION_MOVE) {
				return(RADIO_NEGATIVE);
			}

			/*
			**	Check for the case of a docking message arriving from a unit that does not
			**	have formal radio contact established. This might be a unit that is standing
			**	by. If this transport is free to proceed with normal docking operation, then
			**	establish formal contact now. If the transport is completely full, then break
			**	off contact. In all other cases, just tell the pending unit to stand by.
			*/
			if (Contact_With_Whom() != from) {

				/*
				**	Can't ever load up so tell the passenger to bug off.
				*/
				if (!Can_Fit_Passenger(from)) {
					return(RADIO_NEGATIVE);
				}

				/*
				**	Establish contact and let the loading process proceed normally.
				*/
				if (!In_Radio_Contact()) {
					Transmit_Message(RADIO_HELLO, from);
				} else {

					/*
					**	This causes the potential passenger to think that all is ok and to
					**	hold on for a bit.
					*/
					//return(RADIO_ROGER);
				}
			}

			/*
			**	An idle transport that stands where the passenger cannot walk to, or on water, drives to the
			**	passenger instead and answers with the docking message (UnitClass radio handler, 0x7377D8 to 0x73797B).
			**	AmphibiousEnter lets a passenger board a transport on water. The passenger's own zone is compared
			**	with the transport's, as gamemd does with the movement zone of the passenger's type. Both are read at
			**	the last cell each one arrived on (+0x55C), since a soldier on a diagonal step crosses the corner of
			**	a cell that may be blocked. One that came down from the air has no such cell yet, and is read where it stands.
			**	gamemd also sends the transport off while the passenger only crosses a bridge or a cell that no zone
			**	of its type covers, such as a fence it can step over, and the two pass each other. Ours waits then,
			**	but still comes to a passenger that has stopped on such a cell, as one on a shore has.
			**	A shut-down transport, such as one waiting for its Operator, stays where it is.
			*/
			if (NavCom == NULL && !IsDeactivated) {
				bool const amphibious = PhobosRules::Set_Or(Class->AmphibiousEnter, Rule->IsAmphibiousEnter);
				bool reachable = false;
				if (from->Is_Foot()) {
					auto const arrived_cell = [](FootClass const * foot) {
						return(foot->LastAdjacencyCell != Cell(0, 0) ? foot->LastAdjacencyCell : foot->Get_Cell());
					};
					FootClass const * passenger = static_cast<FootClass const *>(from);
					MZoneType const mzone = passenger->TClass->MZone;
					int const no_zone = 1;	// What MapClass::Zone_Reset gives a cell the movement zone cannot pass.
					int const passenger_zone = Map.Get_Cell_Zone(arrived_cell(passenger), mzone, passenger->IsOnBridge);
					bool const crossing = passenger_zone == no_zone && passenger->Locomotion->Is_Moving();
					reachable = crossing || passenger_zone == Map.Get_Cell_Zone(arrived_cell(this), mzone, false);
				}
				if (!reachable || (!amphibious && Map[Get_Cell()].Land_Type() == LAND_WATER)) {
					Assign_Destination(const_cast<RadioClass *>(from), true);
					return(RADIO_DOCKING);
				}
			}

			if (Class->Max_Passengers() > 0 && Can_Fit_Passenger(from)) {
				BASECLASS::Receive_Message(from, message, param);

				if (!Locomotion->Is_Moving() && !IsRotating && !IsTethered) {

					/*
					**	If the potential passenger needs someplace to go, then figure out a good
					**	spot and tell it to go.
					*/
					if (Transmit_Message(RADIO_NEED_TO_MOVE, from) == RADIO_ROGER) {

						/*
						**	Tell the potential passenger where it should go. If the passenger is
						**	already at the staging location, then tell it to move onto the transport
						**	directly.
						*/
						param = (intptr_t)this;
						if (Transmit_Message(RADIO_MOVE_HERE, param, from) != RADIO_ROGER) {
							Transmit_Message(RADIO_OVER_OUT, from);
						}

					}
				}
				return(RADIO_ROGER);
			}
			break;

		/*
		**	Something bad has happened to the object in contact with. Abort any coordinated
		**	activity with this object. Basically, ... run away! Run away!
		*/
		case RADIO_RUN_AWAY:
			// A repair bay switches off the locomotor of the vehicle on its dock.
			if (!Locomotion->Is_Powered() && StunDuration == 0 && !IsDeactivated && !IonStormClass::Is_Ion_Storm_Active()) {
				Locomotion->Power_On();
			}
			if (Class->IsToHarvest || Class->IsToVeinHarvest) {
				// One still on its way to a refinery goes back to harvesting, where any other unit stands guard.
				from_building = from != NULL ? from->As_BuildingClass() : NULL;
				if (!IsDumping && Mission == MISSION_ENTER && from_building != NULL && (from_building->Class->IsRefinery || from_building->Class->IsWeeder)) {
					Assign_Destination(NULL);
					Assign_Mission(MISSION_HARVEST);
					return(RADIO_ROGER);
				}
				if (IsDumping) {
					IsDumping = false;
					Scatter(COORD_NONE, true);
					Assign_Mission(MISSION_HARVEST);
					if (Ready_To_Commence()) {
						Commence();
					}
				}
			}
			break;


		/*
		**	When this message is received, it means that the other object
		**	has already turned its radio off. Turn this radio off as well.
		*/
		case RADIO_OVER_OUT:
			if (Mission == MISSION_RETURN) {
				Assign_Mission(MISSION_GUARD);
			}
			BASECLASS::Receive_Message(from, message, param);
			return(RADIO_ROGER);

	}
	return(BASECLASS::Receive_Message(from, message, param));
}


/***********************************************************************************************
 * UnitClass::Unlimbo -- Removes unit from stasis.                                             *
 *                                                                                             *
 *    This routine will place a unit into the game and out of its limbo                        *
 *    state. This occurs whenever a unit is unloaded from a transport.                         *
 *                                                                                             *
 * INPUT:   coord    -- The coordinate to make the unit appear.                                *
 *                                                                                             *
 *          dir      -- The initial facing to impart upon the unit.                            *
 *                                                                                             *
 * OUTPUT:  bool; Was the unit unlimboed successfully?  If the desired                         *
 *                coordinate is illegal, then this might very well return                      *
 *                false.                                                                       *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/22/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
bool UnitClass::Unlimbo(Coord const & coord, Dir256 dir)
{
	if (BASECLASS::Unlimbo(coord, dir)) {

		SecondaryFacing.Set(dir);

		/*
		**	If it starts off the edge of the map, then it already starts cloaked.
		*/
		if (IsCloakable && !IsLocked && Class->IsCloakAllowed) Cloak = CLOAKED;

		/*
		**	Units default to no special animation.
		*/
		if (Class->IsSmallVisceroid || Class->IsLargeVisceroid) {
			Set_Stage(Random_Pick(0, 29));
			Set_Rate(1);
		} else if (Class->IsJellyfish || Class->IsLimpetDrone) {
			Set_Stage(0);
			Set_Rate(1);
		} else {
			Set_Stage(0);
			Set_Rate(0);
		}

		return(true);
	}
	return(false);
}


/// <summary>
/// Puts a passenger that has left the hold on the first free cell beside this vehicle that it can enter.
/// </summary>
/// <returns>bool; Was the passenger placed?</returns>
bool UnitClass::Place_Passenger_Beside(FootClass * passenger)
{
	bool placed = false;
	for (FacingType face = FACING_N; face < FACING_COUNT && !placed; face++) {
		Cell const cell = Adjacent_Cell(PositionCell, face);
		if (!Map.In_Radar(cell) || Map[cell].IsUnderBridge) {
			continue;
		}
		if (passenger->Can_Enter_Cell(&Map[cell], face, Get_Cell_Height()) == MOVE_OK) {
			Coord coord = cell.As_Coord();
			if (passenger->RTTI == RTTI_INFANTRY) {
				coord = Map.Closest_Free_Spot(coord);
			}
			ScenarioInit++;
			placed = passenger->Unlimbo(coord, DirType(face).As_Dir256());
			ScenarioInit--;
		}
	}
	return(placed);
}


/// <summary>
/// Puts every passenger on a free cell beside this vehicle. A passenger with no free cell to go to stays aboard, in
/// its place in the hold, and does not hold up the others.
/// </summary>
void UnitClass::Eject_Passengers(void)
{
	std::vector<FootClass *> stayers;
	while (Cargo.How_Many() > 0) {
		FootClass * passenger = Cargo.Detach_Object();
		if (passenger == NULL) {
			break;
		}

		if (Place_Passenger_Beside(passenger)) {
			if (Class->IsGunner && Cargo.How_Many() == 0 && stayers.empty()) {
				Remove_Gunner(passenger);
			}
			passenger->Assign_Mission(MISSION_GUARD);
		} else {
			stayers.push_back(passenger);
		}
	}

	// The hold gives up its last passenger first, so the ones that stayed go back in the opposite order.
	for (auto stayer = stayers.rbegin(); stayer != stayers.rend(); ++stayer) {
		Cargo.Attach(*stayer);
		(*stayer)->Hidden();
	}
}


/// <summary>
/// Takes the driver of this vehicle for a KillDriver warhead: the passengers climb out, and the vehicle goes to the
/// warhead's KillDriver.Owner house, dropping its rank with KillDriver.RemoveVeterancy. An Organic or Natural type, a
/// type with the PROTECTED_DRIVER ability, and a vehicle healthier than the lower of KillDriver.KillBelowPercent and
/// the type's ProtectedDriver.MinHealth keep their driver, as does one that wins the KillDriver.Chance roll.
/// </summary>
/// <param name="warhead">The warhead that hit the vehicle.</param>
/// <param name="source">The object that fired it, if there was one.</param>
/// <param name="source_house">The house that fired it, when no object did.</param>
/// <returns>bool; Was the driver taken? When false, the vehicle is left as it was and takes the hit's damage.</returns>
bool UnitClass::Kill_Driver(WarheadTypeClass const * warhead, TechnoClass * source, HouseClass const * source_house)
{
	if (warhead == NULL || Debug_Blocks_Damage(this) || !Can_Lose_Driver(warhead->KillDriverBelowPercent)) {
		return(false);
	}

	HouseClass * owner = NULL;
	switch (warhead->KillDriverOwner) {
		case KILLDRIVER_OWNER_NEUTRAL:
			owner = House_From_Name("Neutral");
			break;

		case KILLDRIVER_OWNER_CIVILIAN:
			owner = Civilian_House();
			break;

		default:
			owner = House_From_Name("Special");
			break;
	}
	if (owner == NULL || owner == House) {
		return(false);
	}

	if (warhead->KillDriverChance < 1.0 && Random_Pick(0, 99) >= (int)(warhead->KillDriverChance * 100.0 + 0.5)) {
		return(false);
	}

	return(Take_Driver(owner, warhead->IsKillDriverRemoveVeterancy, source, source_house));
}


/// <summary>
/// Does this vehicle give up its driver when something kills it? An Organic or Natural type, a type with the
/// PROTECTED_DRIVER ability, and a vehicle healthier than the lower of the threshold given and the type's
/// ProtectedDriver.MinHealth keep their driver, as does one under the Iron Curtain or a force shield.
/// </summary>
/// <param name="below_percent">The health ratio at or below which the driver may be taken, 1.0 for any health.</param>
/// <returns>bool; May the driver be taken?</returns>
bool UnitClass::Can_Lose_Driver(double below_percent) const
{
	if (Class->IsOrganic || Class->IsNatural || Has_Ability(ABILITY_PROTECTED_DRIVER)) {
		return(false);
	}
	if (Is_Iron_Curtained() || IsForceShielded) {
		return(false);
	}
	return(WarheadRules::Kills_Driver_At(HealthRatio, below_percent, Class->ProtectedDriverMinHealth));
}


/// <summary>
/// Kills the passenger that drives a vehicle with an Operator: the first one of the types listed, or any one for _ANY_ (Ares).
/// </summary>
/// <param name="source">The object that killed the driver, if there was one.</param>
void UnitClass::Kill_Operator(TechnoClass * source)
{
	FootClass * driver = NULL;
	if (Class->Needs_Operator()) {
		Cargo.For_Each_Attached([&](FootClass * passenger) {
			if (driver == NULL && (Class->IsOperatorAny || Class->Operators.Is_In_List(passenger->TClass))) {
				driver = passenger;
			}
		});
	}
	if (driver == NULL) {
		return;
	}
	Cargo.Detach(driver);
	if (Class->IsGunner && Cargo.How_Many() == 0) {
		Remove_Gunner(driver);
	}
	Kill_Passenger(driver, source);
}


/// <summary>
/// Takes the driver: a passenger that is the Operator dies, and the others climb out, die or stay by the DriverKilled keys.
/// The vehicle goes to another house, dropping its rank when asked. It leaves its team, a mind control over it ends, and so
/// does its own over others.
/// </summary>
/// <param name="owner">The house that now owns the empty vehicle.</param>
/// <param name="remove_veterancy">Does the vehicle go back to rookie?</param>
/// <param name="source">The object that killed the driver, if there was one.</param>
/// <param name="source_house">The house that killed the driver, when no object did.</param>
/// <returns>bool; Did the vehicle change hands? When false, the passengers are out all the same.</returns>
bool UnitClass::Take_Driver(HouseClass * owner, bool remove_veterancy, TechnoClass * source, HouseClass const * source_house)
{
	bool const empties = owner->Class->IsMultiplayPassive;
	PhobosTechnoKeys const & keys = *Class->TechnoKeys;
	Kill_Operator(source);
	if (!empties || !keys.DriverlessKeepsPassengers.value_or(Rule->TechnoKeys->IsDriverlessKeepingPassengers)) {
		if (keys.DriverlessKillsPassengers.value_or(Rule->TechnoKeys->IsDriverlessKillingPassengers)) {
			while (FootClass * const passenger = Cargo.Detach_Object()) {
				if (Class->IsGunner && Cargo.How_Many() == 0) {
					Remove_Gunner(passenger);
				}
				Kill_Passenger(passenger, NULL);
			}
		} else {
			Eject_Passengers();
		}
	}
	if (MindControlledBy != NULL && MindControlledBy->CaptureManager) {
		MindControlledBy->CaptureManager->Free_Unit(this, true);
	}
	if (CaptureManager) {
		CaptureManager->Free_All();
	}
	Remove_From_Team(false);
	if (!Set_Owning_House(owner, false)) {
		return(false);
	}
	IsDriverKilled = empties;
	EnteredByInfType = INFANTRY_NONE;
	// Nobody is left to aim: in Mental Omega under Ares the vehicle stands on Harmless from the frame of the hit.
	Assign_Mission(MISSION_HARMLESS);
	Commence();
	if (remove_veterancy) {
		Veterancy.Set_Rookie(true);
	}

	Spring_Tag_If_Waiting(*this, TEVENT_DRIVER_KILLED_BY_HOUSE, source, source_house);
	Spring_Tag_If_Waiting(*this, TEVENT_DRIVER_KILLED, source, source_house);
	return(true);
}


/// <summary>
/// Settles the passengers of a vehicle that has just been destroyed and lifted off its cells.
/// A vehicle with Crashable=yes kills them all. Above 208 leptons they die credited to the
/// source. Otherwise each one leaves onto the vehicle's cell if it can enter that cell, unless
/// the damage was forced or the vehicle was a bomb. A passenger that cannot leave is killed
/// credited to the source, so none stays aboard.
/// </summary>
/// <param name="source">The object credited with the kill, or NULL.</param>
/// <param name="forced">Was the destroying damage forced?</param>
/// <param name="select">Does a passenger that leaves inherit the vehicle's selection?</param>
void UnitClass::Resolve_Passengers_On_Death(TechnoClass * source, bool forced, bool select)
{
	/*
	**	A passenger of an open-topped vehicle is no longer riding in the open.
	*/
	if (Class->IsOpenTopped) {
		Cargo.For_Each_Attached([](FootClass * passenger) {
			passenger->IsInOpenToppedTransport = false;
		});
	}

	Cargo.For_Each_Attached([](FootClass * passenger) {
		Revert_Passenger_Owner(*passenger, false);
	});

	// The passengers of a vehicle that carries an Abductor weapon get out whatever the cause of its destruction (Ares).
	bool const abductor = Class->Has_Abductor_Weapon();

	if (HeightAGL > 208 && !abductor) {
		Kill_Cargo(source);
	}

	if (Class->IsCrashable && !abductor) {
		Kill_Cargo(NULL);
		return;
	}

	while (Cargo.Is_Something_Attached()) {
		FootClass * object = Cargo.Detach_Object();

		if (object == NULL) break;

		/*
		**	The last passenger out of a gunner returns the vehicle's temporal and rearm state, as
		**	gamemd's UnitClass::Destroy (0x737C90) does through FootClass::RemoveFirstPassenger (0x4DE710).
		*/
		if (Class->IsGunner && Cargo.How_Many() == 0) {
			Remove_Gunner(object);
		}

		ScenarioInitScope scenario_init;

		/*
		**	The cell test runs before the passenger takes the vehicle's OnBridge state, as gamemd does.
		**	Only a clear cell, or one blocked for a moment, lets the passenger out.
		*/
		int const chance = Class->SurvivorPassengerChance[ObjectKeyRules::Rank_Index(Veterancy.Is_Veteran(), Veterancy.Is_Elite())];
		bool const survives = ObjectKeyRules::Passenger_Survives(chance, chance >= 0 ? Scen->RandomNumber(0, 99) : 0);
		MoveType const reach = (!abductor && (forced || IsToExplode || !survives)) ? MOVE_NO : object->Can_Enter_Cell(&Map[Get_Coord()]);
		object->IsOnBridge = IsOnBridge;

		bool placed = false;
		if (reach == MOVE_OK || reach == MOVE_MOVING_BLOCK) {
			Coord const where = IsOnBridge ? Center_Coord() : Map[Get_Coord()].Center_Coord();
			placed = object->Unlimbo(where, PrimaryFacing.Current().As_Dir256());
		}
		if (!placed && abductor) {
			placed = Place_Passenger_Beside(object);
		}

		// A type with a survival chance puts a passenger that survives on a cell near the wreck when the wreck's own is taken.
		if (!placed && chance >= 0 && survives && !forced && !IsToExplode) {
			Cell const nearby = Map.Nearby_Location(PositionCell, object->RTTI == RTTI_INFANTRY ? SPEED_FOOT : SPEED_TRACK);
			if (nearby != CELL_NONE) {
				MoveType const there = object->Can_Enter_Cell(&Map[nearby]);
				if (there == MOVE_OK || there == MOVE_MOVING_BLOCK) {
					placed = object->Unlimbo(Map[nearby].Center_Coord(), PrimaryFacing.Current().As_Dir256());
				}
			}
		}

		if (placed) {
			Set_Ref(object, object->Transporter, NULL);
			if (Class->IsOpenTopped && House != object->House) {
				object->Assign_Target(NULL);
			}
			object->Scatter(COORD_NONE, true);

			if (!object->House->Is_Human_Player()) {
				if (Team == NULL) {
					object->Assign_Mission(MISSION_HUNT);
				} else {
					Team->Add(object);
				}
			}
			if (select) object->Select();

		} else {
			object->Record_The_Kill(source);
			object->Delete_Me();
		}
	}
}


/// <summary>
/// Settles the crew escape, the hijacker's step out and the truck crate of a vehicle that is
/// destroyed or becomes a wreck. A vehicle taken by a hijacker returns the hijacker in place of
/// the crew roll.
/// </summary>
/// <param name="no_crew">Was the destroying damage flagged to leave no crew?</param>
/// <param name="select">Does a soldier that appears inherit the vehicle's selection?</param>
void UnitClass::Resolve_Crew_And_Crate_On_Death(bool no_crew, bool select)
{
	/*
	**	Possibly have the crew member run away.
	*/
	bool make_infiltrator = false;
	int pilots = 0;

	if (EnteredByInfType == INFANTRY_NONE) {
		if (!no_crew && Class->IsCrew) {
			int const count = ObjectKeyRules::Pilots_Left(ObjectKeyRules::Pilot_Count(Class->SurvivorPilots, Class->Max_Passengers() == 0), PilotsKilled);
			double const escape = ObjectKeyRules::Pilot_Escape_Fraction(Class->SurvivorPilotChance[ObjectKeyRules::Rank_Index(Veterancy.Is_Veteran(), Veterancy.Is_Elite())], Rule->CrewEscape);
			for (int pilot = 0; pilot < count; pilot++) {
				if (escape > Random_Double(0.0, 1.0)) {
					pilots++;
				}
			}
		}
	} else {
		make_infiltrator = true;
	}

	for (int index = 0; index < (make_infiltrator ? 1 : pilots); index++) {
		InfantryClass * i = NULL;
		if (make_infiltrator) {
			i = new InfantryClass(InfantryTypes[EnteredByInfType], House);
		} else {
			InfantryTypeClass const * crew = Crew_Type();
			if (crew) {
				i = new InfantryClass(crew, House);
			}
		}

		if (i != NULL) {
			i->IsOnBridge = IsOnBridge;

			// A second and later pilot stands on the nearest free spot, as the first takes the wreck's own.
			Coord const where = index == 0 ? PositionCoord : Map[PositionCoord].Closest_Free_Spot(PositionCoord);
			if (where != COORD_NONE && i->Unlimbo(where, DIR_N)) {
				i->Strength = Random_Pick(5, (int)i->Class->MaxStrength/2);
				if (make_infiltrator && i->Class->VehicleThiefLeaveSound != VOC_NONE) {
					Sound_Effect(i->Class->VehicleThiefLeaveSound, i->PositionCoord);
				}
				i->Scatter(COORD_NONE, true);
				if (!House->Is_Human_Player()) {
					i->Assign_Mission(MISSION_HUNT);
				} else {
					i->Assign_Mission(MISSION_GUARD);
				}
				if (select) i->Select();
				if (Tag != NULL && Tag->Is_To_Inherit()) i->Attach_Tag(Tag);
			} else {
				delete i;
			}
		}
	}

	/*
	**	If this is a truck, there is a possibility that a crate will drop out
	**	if the scenario so indicates and there is room.
	*/
	if (Class->IsCarriesCrate && (Scen->IsTruckCrate && !Class->IsTrain || Scen->IsTrainCargo && Class->IsTrain)) {
		Cell cell = Map.Nearby_Location(PositionCell, SPEED_TRACK, -1, MZONE_NORMAL, false, Point2D(1,1), true);
		if (cell != CELL_NONE) {
			new OverlayClass(Rule->WoodCrateImg, cell);
			Map[cell].Register_For_Redraw();
		}
	}
}


/***********************************************************************************************
 * UnitClass::Take_Damage -- Inflicts damage points on a unit.                                 *
 *                                                                                             *
 *    This routine will inflict the specified number of damage points on                       *
 *    the given unit. If the unit is destroyed, then this routine will                         *
 *    remove the unit cleanly from the game. The return value indicates                        *
 *    whether the unit was destroyed. This will allow appropriate death                        *
 *    animation or whatever.                                                                   *
 *                                                                                             *
 * INPUT:   damage-- The number of damage points to inflict.                                   *
 *                                                                                             *
 *          distance -- The distance from the damage center point to the object's center point.*
 *                                                                                             *
 *          warhead--The type of damage to inflict.                                            *
 *                                                                                             *
 *          source   -- Who is responsible for this damage?                                    *
 *                                                                                             *
 * OUTPUT:  Returns the result of the damage process. This can range from RESULT_NONE up to    *
 *          RESULT_DESTROYED.                                                                  *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/30/1991 JLB : Created.                                                                 *
 *   07/12/1991 JLB : Script initiated by unit destruction.                                    *
 *   04/15/1994 JLB : Converted to member function.                                            *
 *   04/16/1994 JLB : Warhead modifier.                                                        *
 *   06/03/1994 JLB : Added the source of the damage target value.                             *
 *   06/20/1994 JLB : Source is a base class pointer.                                          *
 *   11/22/1994 JLB : Shares base damage handler for techno objects.                           *
 *   06/30/1995 JLB : Lasers do maximum damage against gunboat.                                *
 *   08/16/1995 JLB : Harvester crushing doesn't occur on early missions.                      *
 *=============================================================================================*/
ResultType UnitClass::Take_Damage(int & damage, int distance, WarheadTypeClass const * warhead, TechnoClass * source, bool forced, bool no_crew, HouseClass * sourcehouse)
{
	if (Scen->Special.IsHarvesterImmune) {
		if (Rule->HarvesterUnit.Is_In_List(Class)) {
			if (warhead != NULL && warhead->LimpetFactor <= 0.0) {
				return(RESULT_NONE);
			}
		}
	}

	if (IsSinkingWreck) {
		damage = 0;
		return(RESULT_NONE);
	}

	ResultType res = RESULT_NONE;

	/*
	**	Remember if this object was selected. If it was and it gets destroyed and it has
	**	passengers that pop out, then the passengers will inherit the select state.
	*/
	bool select = (IsSelected && House->Is_Player_Control());

	/*
	**	In order for a this to be damaged, it must either be a unit
	**	with a crew or a sandworm.
	*/
	res = BASECLASS::Take_Damage(damage, distance, warhead, source, forced, no_crew, sourcehouse);
	no_crew = no_crew || (warhead != NULL && warhead->Kills.IsCrewTrapped);

	if (res == RESULT_ALREADY_DESTROYED) {
		return(res);
	}

	if (res == RESULT_DESTROYED) {
		// The walls of a vehicle's bunker go down with it (UnitClass::ReceiveDamage, 0x737C90).
		if (Is_Bunkered()) {
			static_cast<BuildingClass *>(BunkerLinkedItem)->Bunker_Down();
		}
		if (Class->DeathFrames > 0) {
			if (DeathCounter == -1) {
				DeathCounter = 0;

				// gamemd settles the wreck as it is created (0x737C90). A wreck can be hit again, so this runs once.
				if (Class->WreckReleasesPassengers) {
					Mark(MARK_UP);
					Resolve_Passengers_On_Death(source, forced, select);
					Mark(MARK_DOWN);
				}
				Resolve_Crew_And_Crate_On_Death(no_crew, select);
			}
			Strength = 1;
			IsActive = true;
		} else if (Class->Sinks_When_Destroyed()
			&& !IsOnBridge && !IsBeingWarpedOut && Map[Get_Coord()].Land_Type() == LAND_WATER) {

			// A heavy ship on open water sinks instead of vanishing (UnitClass::ReceiveDamage, 0x737D80).
			Death_Announcement(source);
			Strength = 1;
			IsActive = true;
			IsSinking = true;
			IsSinkingWreck = true;
			Stun();

			Mark(MARK_UP);
			Resolve_Passengers_On_Death(source, forced, select);
		} else {
			Death_Announcement(source);
			if (warhead == Rule->FirestormWarhead) {
				int count = 7 + abs(Scen->RandomNumber % 3);
				while (count > 0) {
					ParticleSystemClass * partsys = new ParticleSystemClass(Rule->DefaultFirestormExplosionSystem, Center_Coord(), NULL, this);
					partsys->Sparks_To_Use_Random_Direction();
					count--;
				} ;
			} else if (HeightAGL <= 10 && IsToExplode && Map[Get_Coord()].Land_Type() == LAND_WATER) {
				Spawn_Wake(PositionCoord, Wake_Of(*Class, WAKE_SINKING));
				new AnimClass(Rule->SplashList[Rule->SplashList.Count() - 1], PositionCoord + Coord(0, 0, 5));
			} else {
				Explode();
			}

			if (Class->IsTrain) {
				if (IsFollowing) {
					for (int i = 0; i < Units.Count(); i++) {
						if (Units[i]->FollowingMe == this) {
							Set_Ref(Units[i], Units[i]->FollowingMe, NULL);
						}
					}
					IsFollowing = false;
				}
				UnitClass * tmp = FollowingMe;

				while (tmp != NULL) {
					if (tmp->NavCom != NULL) {
						tmp->Locomotion->Stop_Moving();
					}
					if (tmp == tmp->FollowingMe) {
						Set_Ref(tmp, tmp->FollowingMe, NULL);
						break;
					}
					tmp = tmp->FollowingMe;
				}
			}

			Mark(MARK_UP);
			Resolve_Passengers_On_Death(source, forced, select);

			Resolve_Crew_And_Crate_On_Death(no_crew, select);

			/*
			**	A Crashable vehicle destroyed in the air falls instead of vanishing. Any other, or one
			**	that cannot fall, is deleted (UnitClass::ReceiveDamage, 0x737C90).
			*/
			if (!Class->IsCrashable || !Crash(NULL)) {
				Delete_Me();
			}
		}

	} else {

		if (res != RESULT_NONE) {
			if (Class->IsToHarvest && House == PlayerPtr && (warhead == NULL || (warhead->IsMalicious && !warhead->Keys.IsNonprovocative))) {
				if (Submit_Radar_Event(RADAREVENT_HARVESTER_ATTACKED, Destination_Coord().As_Cell())) {
					Speak(VOX_HARVESTER_UNDER_ATTACK);
				}
			}
		}

		/*
		**	Try to crush anyone that fires on this unit if possible. The harvester
		**	typically is the only one that will qualify here.
		*/
		if (Team == NULL && source != NULL && !IsTethered && !House->Is_Ally(source) && !House->Is_Human_Player()) {

			/*
			**	Try to crush the attacker if it can be crushed by this unit and this unit is
			**	not equipped with a flame type weapon. If this unit has a weapon and the target
			**	is not very close, then fire on it instead. In easy mode, they never run over the
			**	player. In hard mode, they always do. In normal mode, they only overrun past
			**	mission #8.
			*/
			if (Should_Crush_It(source)) {
				Assign_Destination(source);
				Assign_Mission(MISSION_MOVE);
			} else {

				/*
				**	Try to return to base if possible.
				*/
				BuildingClass * building = NULL;
				if ((Class->IsToHarvest || Class->IsToVeinHarvest) && Pip_Count() > 0 && HealthRatio <= Rule->ConditionYellow) {

					/*
					**	Find nearby refinery and head to it?
					*/
					building = Find_Docking_Bay(Class->Dock, false);

					/*
					**	Since the refinery said it was ok to load, establish radio
					**	contact with the refinery and then await docking orders.
					*/
					if (building != NULL && Transmit_Message(RADIO_HELLO, building) == RADIO_ROGER) {
						Assign_Mission(MISSION_ENTER);
					}
				}
			}
		}
	}
	return(res);
}


/***********************************************************************************************
 * UnitClass::Active_Click_With -- Intercepts the active click to see if deployment is possible*
 *                                                                                             *
 *    This routine intercepts the active click operation. It check to see if this is a self    *
 *    deployment request (MCV's have this ability). If it is, then the object is initiated     *
 *    to self deploy. In the other cases, it passes the operation down to the lower            *
 *    classes for processing.                                                                  *
 *                                                                                             *
 * INPUT:   action   -- The action requested of the unit.                                      *
 *                                                                                             *
 *          object   -- The object that the mouse pointer is over.                             *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   03/10/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
bool UnitClass::Active_Click_With(ActionType action, ObjectClass * object, bool is_waypoint)
{
	if (action != What_Action(object, is_waypoint)) {
		action = What_Action(object, is_waypoint);
		switch (action) {
			case ACTION_SABOTAGE:
			case ACTION_CAPTURE:
				action = ACTION_ATTACK;
				break;

			case ACTION_ENTER:
				action = ACTION_MOVE;
				break;

			default:
				break;
		}
	}

	if (action == ACTION_HEAL || action == ACTION_GREPAIR) {
		action = ACTION_ATTACK;
	}

	/*
	**	Short circuit out if trying to tell a unit to "nomove" to itself. This bypass of the
	**	normal active click with logic prevents any disturbance to the vehicle's state. Without
	**	this bypass, a unit on a repair bay would stop repairing because it would break radio
	**	contact.
	*/
	if (object == this && action == ACTION_NOMOVE) {
		return(false);
	}

	return(BASECLASS::Active_Click_With(action, object, is_waypoint));
}


/***********************************************************************************************
 * UnitClass::Active_Click_With -- Performs specified action on specified cell.                *
 *                                                                                             *
 *    This routine is called when the mouse has been clicked over a cell and this unit must    *
 *    now respond. Notice that this is merely a placeholder function that exists because there *
 *    is another function of the same name that needs to be overloaded. C++ has scoping        *
 *    restrictions when there are two identically named functions that are overridden in       *
 *    different classes -- it handles it badly, hence the existence of this routine.           *
 *                                                                                             *
 * INPUT:   action   -- The action to perform on the cell specified.                           *
 *                                                                                             *
 *          cell     -- The cell that the action is to be performed on.                        *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/21/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
bool UnitClass::Active_Click_With(ActionType action, Cell const & cell, bool is_waypoint)
{
	return(BASECLASS::Active_Click_With(action, cell, is_waypoint));
}


MissionType UnitClass::Idle_Guard_Mission(void) const
{
	if (!Is_Weapon_Equipped()) {
		return(MISSION_GUARD);
	}
	/*
	**	gamemd's UnitClass::EnterIdleMode guards an area only when the house IQ reaches
	**	GuardArea, or the unit has the ability or defaults to it, and the unit is neither
	**	on a team, a slave, nor a slave manager.
	*/
	bool const area = House->IQ >= Rule->IQGuardArea || Has_Ability(ABILITY_GUARD_AREA) || Class->IsDefaultToGuardArea;
	if (area && Class->IsGunner) {
		std::vector<int> const & modes = House->Is_Human_Player() ? Class->Unit.Armament.GuardAreaModes : Class->Unit.Armament.AIGuardAreaModes;
		bool const is_any = modes.empty() || (modes.size() == 1 && modes[0] == -1);
		if (!is_any && std::find(modes.begin(), modes.end(), CurrentWeaponNumber) == modes.end()) {
			return(MISSION_GUARD);
		}
	}
	if (!area || Team != NULL || SlaveOwner != NULL || SlaveManager || Is_Bunkered()) {
		return(MISSION_GUARD);
	}
	return(MISSION_GUARD_AREA);
}


/***********************************************************************************************
 * UnitClass::Enter_Idle_Mode -- Unit enters idle mode state.                                  *
 *                                                                                             *
 *    This routine is called when the unit completes one mission but does not have a clear     *
 *    follow up mission to perform. In such a case, the unit should enter a default idle       *
 *    state. This idle state varies depending on what the current internal computer            *
 *    settings of the unit is as well as what kind of unit it is.                              *
 *                                                                                             *
 * INPUT:   initial  -- Is this called when the unit just leaves a factory or is initially     *
 *                      or is initially placed on the map?                                     *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/31/1994 JLB : Created.                                                                 *
 *   06/03/1994 JLB : Fixed to handle non-combat vehicles.                                     *
 *   06/18/1995 JLB : Allows a harvester to stop harvesting.                                   *
 *=============================================================================================*/
bool UnitClass::Enter_Idle_Mode(bool initial, bool resume_waypoint)
{
	MissionType	order = MISSION_GUARD;

	bool res = BASECLASS::Enter_Idle_Mode(initial, resume_waypoint);

	// An attack-move order keeps the mission it gave the unit (UnitClass::EnterIdleMode, 0x738970).
	if (Has_Mega_Mission()) {
		return(res);
	}

	// A planned leg that the base routine has just issued is the unit's next mission, so the idle mission below must not replace it.
	if (Planned_Leg_Replaces_Idle(res)) {
		return(res);
	}

	/*
	**	A movement mission without a NavCom would be pointless to have a radio contact since
	**	no radio coordination occurs on a just a simple movement mission.
	*/
	if (Mission == MISSION_MOVE && NavCom == NULL && PositionCoord == PositionCell.As_Coord()) {
		Transmit_Message(RADIO_OVER_OUT);
	}

	Handle_Navigation_List();
	if (NavCom != NULL) {
		order = MISSION_MOVE;
	} else {

		if (!Class->IsMobileEMP || Mission != MISSION_UNLOAD) {
			if (Class->IsToHarvest || Class->IsToVeinHarvest) {
				if (!In_Radio_Contact() && Mission != MISSION_HARVEST && MissionQueue != MISSION_HARVEST) {
					if (initial || !House->Is_Human_Player() || Map[Get_Coord()].Land_Type() == (Class->IsToHarvest ? LAND_TIBERIUM : LAND_WEEDS)) {
						order = MISSION_HARVEST;
					} else {
						order = Idle_Guard_Mission();
					}
					Assign_Target(NULL);
					Assign_Destination(NULL);
				} else {
					return(res);
				}
			} else if (!Is_Weapon_Equipped()) {
				if (IsALoaner && Class->Max_Passengers() > 0 && Cargo.Is_Something_Attached() && Team == NULL) {
					order = MISSION_UNLOAD;
				} else {
					if (!IsDeploying && (CurrentMission != MISSION_UNLOAD || Class->DeploysInto == NULL) && CurrentMission != MISSION_GUARD_AREA) {
						order = MISSION_GUARD;
						Assign_Target(NULL);
						Assign_Destination(NULL);
					} else {
						return(res);
					}
				}
			} else {

				if (Mission == MISSION_GUARD || Mission == MISSION_GUARD_AREA || (Mission != MISSION_NONE && (Current_Mission_Control().IsParalyzed || Current_Mission_Control().IsZombie))) {
					return(res);
				}

				order = Idle_Guard_Mission();
			}
		} else {
			return(res);
		}
	}
	// A vehicle that is unloading finishes that first, also when it leaves its team half way (UnitClass::EnterIdleMode, 0x738CFA).
	if (CurrentMission != MISSION_PATROL && CurrentMission != MISSION_GUARD_AREA && CurrentMission != MISSION_UNLOAD && CurrentMission != MISSION_EATEN) {
		Assign_Mission(order);
	}
	return(res);
}


/***********************************************************************************************
 * UnitClass::Goto_Clear_Spot -- Finds a clear spot to deploy.                                 *
 *                                                                                             *
 *    This routine is used by the MCV to find a clear spot to deploy. If a clear spot          *
 *    is found, then the MCV will assign that location to its navigation computer. This only   *
 *    occurs if the MCV isn't already heading toward a spot.                                   *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  bool;  Is the located at a spot where it can deploy?                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/27/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
bool UnitClass::Goto_Clear_Spot(void)
{
	if (!Class->DeploysInto) {
		return(true);
	}

	Mark(MARK_UP);
	if (NavCom == NULL && Class->DeploysInto->Legal_Placement(Adjacent_Cell(Center_Coord().As_Cell(), FACING_NW), NULL)) {
		Mark(MARK_DOWN);
		return(true);
	}

	if (NavCom == NULL) {
		/*
		**	This scan table is skewed to north scanning only. This should
		**	probably be converted to a more flexible method.
		*/
		static Cell _offsets[] = {
			Cell(+0, -1),
			Cell(+0, -2),
			Cell(+1, -2),
			Cell(-1, -2),
			Cell(+0, -3),
			Cell(+1, -3),
			Cell(-1, -3),
			Cell(+2, -3),
			Cell(-2, -3),
			Cell(+0, -4),
			Cell(+1, -4),
			Cell(-1, -4),
			Cell(+2, -4),
			Cell(-2, -4),
//BG: Added south scanning
			Cell(+0, +1),
			Cell(+0, +2),
			Cell(+1, +2),
			Cell(-1, +2),
			Cell(+0, +3),
			Cell(+1, +3),
			Cell(-1, +3),
			Cell(+2, +3),
			Cell(-2, +3),
			Cell(+0, +4),
			Cell(+1, +4),
			Cell(-1, +4),
			Cell(+2, +4),
			Cell(-2, +4),

//BG: Added some token east/west scanning
			Cell(-1, +0),Cell(-2, +0),Cell(-3, +0),Cell(-4, +0),

			Cell(+1, +0),Cell(+2, +0),Cell(+3, +0),Cell(+4, +0)
		};

		for (int i = 0; i < ARRAY_SIZE(_offsets); i++) {
			Cell	cell(Get_Cell()+_offsets[i]);
			Cell	check_cell = Adjacent_Cell(cell, FACING_NW);
			if (Class->DeploysInto->Legal_Placement(check_cell, NULL)) {
				Assign_Destination(&Map[cell]);
				break;
			}
		}
	}
	Mark(MARK_DOWN);

	/*
	**	If we couldn't find a destination to go to, let's try random movement
	**	to see if that brings us to a better spot.
	*/
	if (NavCom == NULL && !House->Is_Human_Player()) {
		Cell const spot = House->Is_Improved_AI() ? Far_Clear_Spot() : CELL_NONE;
		if (spot != CELL_NONE) {
			Assign_Destination(&Map[spot]);
		} else {
			Scatter(COORD_NONE);
		}
	}

	return(false);
}


/// <summary>
/// Does another player have a construction yard near the cell, or a vehicle that is on its way there to unfold?
/// </summary>
static bool Is_Base_Spot_Taken(UnitClass const & unit, Cell const & cell)
{
	constexpr int BASE_SPACING = 24;
	auto is_near = [&](Cell const & other) {
		return(std::max(std::abs(other.X - cell.X), std::abs(other.Y - cell.Y)) < BASE_SPACING);
	};
	for (int index = 0; index < Houses.Count(); index++) {
		HouseClass const & house = *Houses[index];
		if (&house != unit.House && house.ConYards.Count() > 0 && is_near(house.ConYards[0]->Get_Cell())) {
			return(true);
		}
	}
	for (int index = 0; index < Units.Count(); index++) {
		UnitClass const & other = *Units[index];
		if (other.House != unit.House && !other.IsInLimbo && other.NavCom != NULL && Rule->BaseUnit.Is_In_List(other.Class) && is_near(other.NavCom->Center_Coord().As_Cell())) {
			return(true);
		}
	}
	return(false);
}


/// <summary>
/// Finds the nearest spot this vehicle can drive to and unfold on, beyond the few cells Goto_Clear_Spot looks at. A spot
/// with room for more structures and without another player's base nearby comes first. The original only shuffles about
/// where it stands, so on a map that starts everybody on paved ground its computer players unfold late or never. The
/// Improved and the advanced computer player ask this.
/// </summary>
/// <returns>The cell to drive to, or CELL_NONE when there is none in reach.</returns>
Cell UnitClass::Far_Clear_Spot(void) const
{
	constexpr int NEAREST = 5;
	constexpr int FARTHEST = 60;
	constexpr int ROOM = 6;
	auto is_clear = [&](Cell const & cell) {
		return(Map.In_Radar(cell) && Class->DeploysInto->Legal_Placement(Adjacent_Cell(cell, FACING_NW), NULL));
	};
	Cell const here = Get_Cell();
	Cell cramped = CELL_NONE;
	for (int ring = NEAREST; ring <= FARTHEST; ring++) {
		for (int y = -ring; y <= ring; y++) {
			// Only the first and the last row of a ring are whole rows.
			int const step = std::abs(y) == ring ? 1 : 2 * ring;
			for (int x = -ring; x <= ring; x += step) {
				Cell const cell(here.X + x, here.Y + y);
				if (!is_clear(cell) || !Is_In_Same_Zone(Map[cell].Cell_Coord())) {
					continue;
				}
				int const open_sides = is_clear(cell + Cell(ROOM, 0)) + is_clear(cell + Cell(-ROOM, 0)) + is_clear(cell + Cell(0, ROOM)) + is_clear(cell + Cell(0, -ROOM));
				if (open_sides >= 3 && !Is_Base_Spot_Taken(*this, cell)) {
					return(cell);
				}
				if (cramped == CELL_NONE) {
					cramped = cell;
				}
			}
		}
	}
	return(cramped);
}


/***********************************************************************************************
 * UnitClass::Try_To_Deploy -- The unit attempts to "deploy" at current location.              *
 *                                                                                             *
 *    Certain units have the ability to deploy into a building. When this routine is called    *
 *    for one of those units, it will attempt to deploy at its current location. If the unit   *
 *    is in motion to a destination or it isn't one of the special units that can deploy or    *
 *    it isn't allowed to deploy at this location for some reason it won't deploy. In all      *
 *    other cases, it will begin to deploy and once it begins only a player abort action will  *
 *    stop it.                                                                                 *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  bool; Was deployment begun?                                                        *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/18/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
bool UnitClass::Try_To_Deploy(void)
{
	if (NavCom == NULL && !Locomotion->Is_Moving()) {
		if (Class->DeploysInto != NULL) {

			/*
			**	Determine if it is legal to deploy at this location. If not, tell the
			**	player.
			*/
			Mark(MARK_UP);
			Locomotion->Mark_All_Occupation_Bits(MARK_UP);
			Cell cell;
			Cell ncell = PositionCell;
			if (Class->DeploysInto->Vehicle_On_Corner()) {
				cell = ncell;
			} else {
				cell = Adjacent_Cell(ncell, FACING_NW);
			}
			if (!Class->DeploysInto->Legal_Placement(cell, NULL)) {
				if (House->Is_Player_Control()) {
					Speak(VOX_DEPLOY);
				}
				if (!House->Is_Human_Player()) {
					Class->DeploysInto->Flush_For_Placement(cell, House);
				}
				Locomotion->Mark_All_Occupation_Bits(MARK_DOWN);
				Mark(MARK_DOWN);
				IsDeploying = false;
				return(false);
			}
			Locomotion->Mark_All_Occupation_Bits(MARK_DOWN);
			Mark(MARK_DOWN);

			/*
			**	If the unit is not facing the correct direction, then start it rotating
			**	toward the right facing, but still flag it as if it had deployed. This is
			**	because it will deploy as soon as it reaches the correct facing.
			*/
			Dir256 dfacing = Class->DeploysInto->Deploy_Facing();
			if (PrimaryFacing.Current().As_Dir256() != dfacing) {
				if (!Locomotion->Is_Moving_Now()) {
					Locomotion->Do_Turn(DirType(dfacing));
				}
				Transmit_Message(RADIO_OVER_OUT);
				IsDeploying = true;
				return(true);
			}

			bool selected = IsSelected;

			/*
			**	Since the unit is already facing the correct direction, actually do the
			**	deploy logic. If for some reason this cannot occur, then don't delete the
			**	unit, just mark it as not deploying.
			*/
			Mark(MARK_UP);
			Locomotion->Mark_All_Occupation_Bits(MARK_UP);
			BuildingClass * building = new BuildingClass(Class->DeploysInto, House);
			if (building != NULL) {
				building->Assign_Mission(MISSION_CONSTRUCTION);
				if (building->Unlimbo(cell)) {
					Transfer_Slaves(building);

					Transmit_Message(RADIO_OVER_OUT);

					for (int i = 0; i < Technos.Count(); i++) {
						TechnoClass * techno = Technos[i];
						if (techno->TarCom != NULL && techno->TarCom->RTTI == RTTI_UNIT && techno->TarCom == this) {
							if (techno->IsActive && techno != this && techno != building) {
								if ((building->Class->IsMobileWar || building->Class->IsConstructionYard) && techno->RTTI == RTTI_INFANTRY && ((InfantryTypeClass *)techno->TClass)->IsVehicleThief) {
									techno->Assign_Target(NULL);
								} else {
									techno->Assign_Target(building);
								}
							}
						}
					}

					building->ActLike = ActLike;
					building->Group = Group;
					building->Veterancy = Veterancy;
					building->Shield.Take_Over(building, Shield, false);
					Hand_Over_Mind_Control(*this, *building);
					building->AttachedEffects.Phobos.Take_Over(building, this);
					Hand_Over_Protection(*this, *building);
					if (Are_Ares_Rules()) {
						building->Take_Over_Bomb(*this);
					}
					building->LimpetType = LimpetType;
					building->LimpetSpeedFactor = LimpetSpeedFactor;

					// The vehicle's DeploySound plays as it unpacks (UnitClass::TryToDeploy, 0x7393C0).
					Sound_Effect(Class->AuxSound1, Center_Coord());
					if (!building->House->Is_Player_Control()) {
						building->IsToRebuild = true;
						building->IsToRepair = true;
					}

					if (building->Class->IsArtillary || building->Class->IsTickTank) {
						building->BarrelPitch.Set(DIR_E);
					}

					building->Assign_Target(TarCom);

					/*
					**	Always reveal the construction yard to the player that owned the
					**	mobile construction vehicle.
					*/
					building->Revealed(House);

					// gamemd sets the flag so that the queued construction starts on the first update. Unlimbo has already
					// started it, and a flag left set would end the buildup after one frame.
					if (building->MissionQueue != MISSION_NONE) {
						building->IsReadyToCommence = true;
					}

					/*
					**	When the MCV deploys, always consider production to have started
					**	for the owning house. This ensures that in multiplay, computer
					**	opponents will begin construction as soon as they start their
					**	base.
					*/
					House->Start_Computer_Base(*building);

					/*
					**	Force the newly placed construction yard to be in the same strength
					**	ratio as the MCV that deployed into it.
					*/
					building->Strength = HealthRatio * building->Class->MaxStrength;
					building->Strength = std::max(building->Strength, 1);

					if (selected) building->Select();

					/*
					**	Force the MCV to drop any flag it was carrying.  This will also set
					**	the owner house's flag home cell (since the house's FlagHome is
					**	presumably 0 at this point).
					*/
					Stun();

					if (Tag != NULL) {
						building->Attach_Tag(Tag);
						Tag->AttachCount--;
						Tag = NULL;
					}

					Delete_Me();
					return(true);
				} else {

					/*
					**	Could not deploy the construction yard at this location! Just revert
					**	back to normal "just sitting there" mode and await further instructions.
					*/
					delete building;
				}
			}
			Locomotion->Mark_All_Occupation_Bits(MARK_DOWN);
			Mark(MARK_DOWN);
			IsDeploying = false;
		}
	}
	return(false);
}


/// <summary>
/// Breaks the radio contact of a tethered unit that has left the object it was tethered to, and gives it the
/// orders queued while it was tethered (the tail of gamemd's per-cell routine, 0x739EC0). The unit is released once
/// it stands on no structure's cell or has reached its destination.
/// </summary>
void UnitClass::Break_Away_From_Contact(void)
{
	bool const entering = Mission == MISSION_ENTER && (Dynamic_Cast<TechnoClass *>(NavCom) == NULL || Contact_With_Whom() == NavCom);
	if (!IsTethered || entering || Mission == MISSION_UNLOAD) {
		return;
	}

	bool const arrived = NavCom == NULL || (Is_Target_Cell(NavCom) && static_cast<CellClass *>(NavCom)->CellID == PositionCoord.As_Cell());

	/*
	**	Special hack check to make sure that even though it has moved one
	**	cell, if it is still on the building (e.g., service depot), have
	**	it scatter again.
	*/
	if (Map[(Coord const &)PositionCoord].Cell_Building() == NULL || arrived) {
		TechnoClass * contact = Contact_With_Whom();
		RadioMessageType response = Transmit_Message(RADIO_UNLOADED);
		if (response == RADIO_RUN_AWAY) {
			if (NavCom != NULL && NavCom != Get_Cell_Ptr()) {

				/*
				**	Special case hack to allow automatic transition to loading
				**	onto a transport (or other situation) if the destination
				**	so indicates.
				*/
				TechnoClass * techno = Dynamic_Cast<TechnoClass *>(NavCom);
				if (techno != NULL) {
					Transmit_Message(RADIO_DOCKING, techno);
				}
			} else if (Class->IsToHarvest || Class->IsToVeinHarvest) {
				// Only a weapons factory or a repair bay answers RADIO_RUN_AWAY.
				Assign_Mission(MISSION_HARVEST);
			} else {
				BuildingClass * building = dynamic_cast<BuildingClass *>(contact);
				if (!House->Is_Human_Player() && building != NULL && building->Class->IsWeaponsFactory) {
					Cell where = House->Where_To_Go(this);
					if (where != CELL_NONE) {
						Assign_Mission(MISSION_MOVE);
						Assign_Destination(&Map[where]);
						Commence();
						ArchiveTarget = &Map[where];
						Assign_Mission(MISSION_GUARD_AREA);
					} else {
						ArchiveTarget = NULL;
					}
				} else {
					AbstractClass * target = ArchiveTarget;
					if (target != NULL && target != NavCom) {
						Assign_Destination(target);
					} else {
						Set_Ref(this, NavCom, NULL);
						Scatter(COORD_NONE, true);
					}
				}
			}

		} else if (response != RADIO_NEGATIVE && (Class->IsToHarvest || Class->IsToVeinHarvest)) {
			if (ArchiveTarget != NULL) {
				Assign_Mission(MISSION_HARVEST);
				Assign_Destination(ArchiveTarget);
				ArchiveTarget = NULL;
			} else if (NavCom == NULL) {

				/*
				**	Since there is no place to go, move away to clear
				**	the pad for another harvester.
				*/
				Scatter(COORD_NONE, true);
			}
		}
	}

	if (Map[(Coord const &)PositionCoord].Cell_Building() && NavCom == NULL && NavQueue.Count() == 0 && RouteQueue.Count() == 0) {
		Scatter(COORD_NONE, true, true);
	}
}


/***********************************************************************************************
 * UnitClass::Per_Cell_Process -- Performs operations necessary on a per cell basis.           *
 *                                                                                             *
 *    This routine will perform the operations necessary that occur when a unit is at the      *
 *    center of a cell. These operations could entail deploying into a construction yard,      *
 *    radioing a transport unit, and looking around for the enemy.                             *
 *                                                                                             *
 * INPUT:   why   -- Specifies the circumstances under which this routine was called.          *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/18/1994 JLB : Created.                                                                 *
 *   06/17/1995 JLB : Handles case when building says "NO!"                                    *
 *   06/30/1995 JLB : Gunboats head back and forth now.                                        *
 *=============================================================================================*/
void UnitClass::Per_Cell_Process(PCPType why)
{
	Cell	cell = PositionCell;

	if (why == PCP_END || why == PCP_ROTATION) {
		/*
		**	Check to see if this is merely the end of a rotation for the MCV as it is
		**	preparing to deploy. In this case, it should begin its deploy process.
		*/
		if (IsDeploying) {
			Try_To_Deploy();
			if (!IsActive) return;			// Unit no longer exists -- bail.
		}
	}

	BENCH_SCOPE(BENCH_PCP);
	if (why == PCP_END) {

		// A vehicle with Convert.Water or Convert.Land changes type as it drives onto a cell of the other kind (Ares).
		if (Class->ConvertWater != NULL || Class->ConvertLand != NULL) {
			LandType const land = Get_Cell_Ptr()->Land_Type();
			UnitTypeClass const * const converted = (land == LAND_WATER || land == LAND_BEACH) ? Class->ConvertWater : Class->ConvertLand;
			if (converted != NULL) {
				Convert_To(converted);
			}
		}

		if (Class->IsSmallVisceroid) {
			if (NavCom != NULL && NavCom->RTTI == RTTI_UNIT) {
				UnitClass * unit = static_cast<UnitClass*>(NavCom);
				if (unit->Class->IsSmallVisceroid) {
					if (Center_Coord().As_Cell() == NavCom->Center_Coord().As_Cell()) {
						unit->Class = const_cast<UnitTypeClass *>(Rule->LargeVisceroid);
						unit->Strength = unit->Class->MaxStrength;
						unit->ThreatPosed = unit->Risk();
						Map[unit->LastAdjacencyCell].Adjust_Threat(unit->Owner(), unit->ThreatPosed);
						Delete_Me();
						return;
					}
				}
			}
		}

		// A vehicle leaves its bunker once it drives off the bunker's cells.
		if (BunkerLinkedItem != NULL && BunkerLinkedItem->RTTI == RTTI_BUILDING && Get_Cell_Ptr()->Cell_Building() != BunkerLinkedItem) {
			((BuildingClass *)BunkerLinkedItem)->Bunker_Down();
		}

		// A vehicle on the eaten mission is ground up by the structure it reaches, ally or not (UnitClass::UpdatePosition, 0x73A0E0).
		if (Mission == MISSION_EATEN && NavCom != NULL && NavCom->RTTI == RTTI_BUILDING) {
			BuildingClass * grinder = (BuildingClass *)NavCom;
			if (grinder->Class->IsGrinding && Get_Cell_Ptr()->Cell_Building() == grinder && Grinder_Takes(*grinder, *this)) {
				grinder->Grind(this);
				return;
			}
		}

		if (Mission == MISSION_ENTER && NavCom != NULL && NavCom->RTTI == RTTI_BUILDING) {
			BuildingClass * grinder = (BuildingClass *)NavCom;
			if (grinder->Class->IsGrinding && House->Is_Ally(grinder) && Get_Cell_Ptr()->Cell_Building() == grinder && Grinder_Takes(*grinder, *this)) {
				grinder->Grind(this);
				return;
			}
			// A vehicle that stops on a free bunker takes it in as its radio contact; the bunker then drives it in step by step.
			if (grinder->Class->IsBunker && Get_Cell_Ptr()->Cell_Building() == grinder && grinder->Can_Bunker(this) && (!grinder->In_Radio_Contact() || grinder->Contains_Link(this))) {
				if (Transmit_Message(RADIO_HELLO, grinder) == RADIO_ROGER) {
					if (Transmit_Message(RADIO_IM_IN, grinder) == RADIO_ROGER) {
						Set_Ref(this, NavCom, NULL);
						ArchiveTarget = NULL;
						return;
					}
					Transmit_Message(RADIO_OVER_OUT, grinder);
				}
			}
			if (grinder->Class->Absorbs_Units() && Get_Cell_Ptr()->Cell_Building() == grinder && grinder->Can_Absorb(this)) {
				Set_Ref(this, NavCom, NULL);
				ArchiveTarget = NULL;
				grinder->Absorb(this);
				return;
			}
		}

		TechnoClass	* whom = Contact_With_Whom();
		if ((Mission == MISSION_ENTER || Mission == MISSION_PATROL) && whom != NULL) {
			Cell center = Center_Coord();
			Cell whom_center = whom->Center_Coord();
			// A repair building is reached at its dock, which can lie off its center cell: a naval yard's dock is beside its footprint.
			Cell const arrival = whom->RTTI == RTTI_BUILDING ? static_cast<BuildingClass *>(whom)->Destination_Coord_For(this).As_Cell() : whom->Center_Coord().As_Cell();
			if (Center_Coord().As_Cell() == arrival && whom->RTTI == RTTI_BUILDING) {
				ClassID const clsid = Locomotion_Class_ID(Locomotion.get());
				if (clsid == ClassID_HoverLocomotion && static_cast<BuildingClass *>(whom)->Class->IsCanUnitRepair && NavCom == nullptr) {
					Set_Ref(this, NavCom, whom);
				}
				if (whom == NavCom) {
					BASECLASS::Per_Cell_Process(PCP_END);
					Transmit_Message(RADIO_IM_IN);
					Locomotion->Power_Off();
					return;
				}
			}
		}

		/*
		**	If this is a unit that is driving onto a building then the unit must enter
		**	the building as the final step.
		*/
		if (IsTethered && whom != NULL) {
			if (whom->RTTI == RTTI_BUILDING && Mission == MISSION_ENTER) {
				if (whom == Map[cell - Cell(0, 1)].Cell_Building()) {
					switch (Transmit_Message(RADIO_IM_IN, whom)) {
						case RADIO_ROGER:
							break;

						case RADIO_ATTACH:
							break;

						default:
							Scatter(COORD_NONE, true);
							break;
					}
				}
			}
		}

		TechnoClass * techno = Contact_With_Whom();

		/*
		**	Unit entering a transport vehicle will break radio contact
		**	and attach itself to the transporter.
		*/
		TechnoTypeClass const * ttype = (techno != NULL) ? techno->TClass : NULL;

		// NavCom is not tested here: a walking passenger clears it before it arrives, so
		// the radio contact is what identifies the transport.
		if (Mission == MISSION_ENTER && ttype != NULL && ttype->Max_Passengers() > 0 &&
			PositionCell == techno->PositionCell) {

			BASECLASS::Per_Cell_Process(PCP_END);

			// RADIO_IM_IN is answered with RADIO_ATTACH even by a full transport, so the
			// room has to be checked here as well.
			if (techno->Can_Fit_Passenger(this) && Transmit_Message(RADIO_IM_IN, techno) == RADIO_ATTACH) {
				Board_Transport(techno);
			}
			return;
		}

		Break_Away_From_Contact();

		/*
		**	If this is a loaner unit and is is off the edge of the
		**	map, then it gets eliminated. That is, unless it is carrying cargo. This means that
		**	it is probably carrying an incoming reinforcement and it should not be eliminated.
		*/
		if (Edge_Of_World_AI()) {
			return;
		}

		/*
		**	The unit performs looking around at this time. If the
		**	unit moved further than one square during the last track
		**	move, don't do an incremental look. Do a full look around
		**	instead.
		*/
		if (IsPlanningToLook) {
			IsPlanningToLook = false;
			Look(false);
		} else {
			Look(true);
		}

		bool broke_ice = false;
		if (TheaterClass::As_Reference(Scen->Theater).IsIceGrowth) {
			Map.DirtyIceCells.Clear();
			if (Class->Weight >= Rule->IceBreakingWeight) {
				broke_ice = Map.Break_Ice(&Map[(Coord const &)PositionCoord], this);
			} else if (Class->Weight >= Rule->IceCrackingWeight) {
				broke_ice = Map.Crack_Ice(&Map[(Coord const &)PositionCoord], this);
			}
			if (broke_ice) {
				IsSinking = true;
				Stun();
				Map.Recalc_Ice_Cells();
			}
		}

		/*
		**	Act on new orders if the unit is at a good position to do so.
		*/
		if (!IsDumping && Ready_To_Commence()) {
			Commence();
		}

		if (Class->IsToHarvest && Mission != MISSION_UNLOAD && CurrentMission != MISSION_ENTER && MissionQueue != MISSION_ENTER && !IsDumping) {
			RadioClass * radio = Contact_With_Whom();
			if (radio != NULL && radio->What_Am_I() == RTTI_BUILDING && static_cast<BuildingClass *>(radio)->Class->IsRefinery) {
				Transmit_Message(RADIO_OVER_OUT);
			}
		}

		if (Class->IsToVeinHarvest && Mission != MISSION_UNLOAD && CurrentMission != MISSION_ENTER && MissionQueue != MISSION_ENTER && !IsDumping) {
			RadioClass * radio = Contact_With_Whom();
			if (radio != NULL && radio->What_Am_I() == RTTI_BUILDING && static_cast<BuildingClass *>(radio)->Class->IsWeeder) {
				Transmit_Message(RADIO_OVER_OUT);
			}
		}

		/*
		**	Certain units require some setup time after they come to a halt.
		*/
		if (NavCom == NULL && Path[0] == FACING_NONE) {
			if (!Class->Fires_While_Moving()) {
				Arm = Rearm_Delay(true)/4;
			}
		}

		/*
		**	If after all is said and done, the unit finishes its move on an impassable cell, then
		**	it must presume that it is in the case of a unit driving onto a bridge that blows up
		**	before the unit completes it's move. In such a case the unit should have been destroyed
		**	anyway, so blow it up now.
		*/
		CellClass * cellptr = &Map[(Coord const &)PositionCoord];
		LandType land = cellptr->Land_Type();
		if (!Locomotion->Is_Moving() && Can_Enter_Cell(cellptr) == MOVE_NO && (!IsOnBridge || !cellptr->IsUnderBridge) && !IsSinking) {

			// A vehicle blocked by a structure, such as a service depot it lost contact with, is sent off the cell instead.
			if (cellptr->Cell_Building() != NULL) {
				Scatter(COORD_NONE, true, true);
			} else {
				new AnimClass(Combat_Anim(Strength, Rule->C4Warhead, land, PositionCoord), PositionCoord, 0, 1, ShapeFlags_Type(SHAPE_CENTER|SHAPE_WIN_REL|SHAPE_ZGRAD), Get_Explosion_Z(PositionCoord));
				int damage = Strength;
				Combat_Lighting(Center_Coord(), damage, Rule->C4Warhead, false);
				Take_Damage(damage, 0, Rule->C4Warhead, NULL, true);
				return;
			}
		}
	}

	/*
	**	Destroy any crushable wall that is driven over by a tracked vehicle.
	*/
	CellClass * cellptr = &Map[cell];
	if ((Class->IsCrusher || Has_Ability(ABILITY_CRUSHER)) && cellptr->Overlay != OVERLAY_NONE) {
		OverlayTypeClass const * optr = OverlayTypes[cellptr->Overlay];

		// A CrusherAll vehicle crushes any wall, not only a crushable one (UnitClass::PerCellProcess, 0x73AFD4).
		if (optr->IsCrushable || (optr->IsWall && Class->MZone == MZONE_CRUSHER_ALL)) {
			Sound_Effect(optr->CrushSound, Center_Coord());
			cellptr->Reduce_Wall(-1);
			IsCrushing = false;
			if (Class->Unit.Motion.IsTiltingOnOverlays.value_or(true)) {
				RockingForwardsPerFrame += (float)Class->Unit.Motion.CrushOverlayTilt;
			}
		}
	}

	/*
	**	Check to see if crushing of any unfortunate infantry is warranted.
	*/
	Overrun_Square(PositionCell, false);

	if (!IsActive) {
		return;
	}
	BASECLASS::Per_Cell_Process(why);
}


/// <summary>
/// Determines if this unit should be rendered, and marks it for redraw if so.
/// A vehicle still being disgorged by a building is held back until the building's door
/// says it may be seen, so that it does not appear before it has been let out.
/// </summary>
/// <param name="rect">The rectangle to record the unit's dirty area within.</param>
/// <param name="forced">Is this redraw forced by outside circumstances?</param>
/// <returns>bool; Was the unit rendered?</returns>
bool UnitClass::Render(Rect & rect, bool forced, bool extras_only) const
{
	if (IsTethered) {
		TechnoClass * radio = Contact_With_Whom();
		if (radio->RTTI == RTTI_BUILDING) {
			if (radio->Mission == MISSION_UNLOAD || radio->MissionQueue == MISSION_UNLOAD) {
				if (!radio->Door.Is_Ready_To_Close()) {
					return(false);
				}
			}
		}
	}
	/*
	 * Units have no extras pass (only buildings do), so always render the body.
	 */
	// A vehicle in a bunker is drawn every frame, since the bunker's animated walls redraw over it.
	return(BASECLASS::Render(rect, forced || Is_Bunkered(), false));
}


/// <summary>
/// Whether the composite is blitted in two pieces, so that the upper half of a vehicle too tall for a
/// bridge sorts above the deck.
/// </summary>
bool UnitClass::Is_Composite_Fudged(void) const
{
	if (!Class->IsTooBigToFitUnderBridge) {
		return(false);
	}
	if (Is_Z_Fudge_Bridge() && Get_Z_Fudge_Column() == 0) {
		return(true);
	}
	return(Is_Leaving_War_Factory());
}


// Where a rectangle of the scratch surface lands on the destination. The unit is composed at its center.
static Rect Composite_Screen_Rect(Rect const & dirty, Point2D drawpoint)
{
	return(Rect(drawpoint.X + dirty.X - UNIT_COMPOSITE_CENTER, drawpoint.Y + dirty.Y - UNIT_COMPOSITE_CENTER, dirty.Width, dirty.Height));
}


/// <summary>
/// Transfers the composed unit image to the destination surface.
/// This routine is the last step of drawing a turreted vehicle. The image built up on the
/// scratch surface is blitted out with whatever cloaking or translucency effect the unit's
/// visual character calls for. A vehicle too tall to fit under a bridge goes across in two
/// pieces, so that its upper half sorts above the bridge deck.
/// </summary>
/// <param name="surface">The surface to blit the composed unit onto.</param>
/// <param name="drawpoint">The pixel position to center the unit upon.</param>
/// <param name="cliprect">The clipping rectangle to draw within.</param>
/// <param name="brightness">The lighting level to blit the unit at.</param>
void UnitClass::Unit_Blit_Voxel(Surface & surface, Point2D drawpoint, Rect cliprect, int brightness) const
{
	bool const fudge = Is_Composite_Fudged();

	Blitter const * blitter = NULL;
	int predoffset = 0;
	ConvertClass * converter = Effect_Converter(ColorSchemes[House_Display_Scheme(House)]);

	switch (Visual_Character()) {

	case VISUAL_INDISTINCT:
		blitter = converter->Blitter_From_Flags(ShapeFlags_Type(SHAPE_ALPHA | SHAPE_TRANSLUCENT25 | SHAPE_ZGRAD));
		break;

	case VISUAL_DARKEN:
		blitter = converter->Blitter_From_Flags(ShapeFlags_Type(SHAPE_ALPHA | SHAPE_TRANSLUCENT50 | SHAPE_ZGRAD));
		break;

	case VISUAL_SHADOWY:
		blitter = converter->Blitter_From_Flags(ShapeFlags_Type(SHAPE_ALPHA | SHAPE_TRANSLUCENT50 | SHAPE_ZGRAD));
		break;

	case VISUAL_RIPPLE: {
		int stage = CloakingDevice.Fetch_Stage();
		if (stage == 0) {
			blitter = converter->Blitter_From_Flags(GpuDraw_Voxel_Blit_Flags(ShapeFlags_Type(SHAPE_ALPHA | SHAPE_TRANSLUCENT25 | SHAPE_PREDATOR | SHAPE_ZGRAD)));
		} else if (stage == 1) {
			blitter = converter->Blitter_From_Flags(GpuDraw_Voxel_Blit_Flags(ShapeFlags_Type(SHAPE_ALPHA | SHAPE_TRANSLUCENT50 | SHAPE_PREDATOR | SHAPE_ZGRAD)));
		} else {
			blitter = converter->Blitter_From_Flags(GpuDraw_Voxel_Blit_Flags(ShapeFlags_Type(SHAPE_ALPHA | SHAPE_TRANSLUCENT50 | SHAPE_PREDATOR | SHAPE_ZGRAD)));
		}

		predoffset = Get_Predator_Offset();
		break;
	}

	case VISUAL_HIDDEN:
		break;

	default: {
		// The composite is opaque in the 8-bit surface, so a warp's half see-through is applied here.
		ShapeFlags_Type flags = ShapeFlags_Type(SHAPE_ALPHA | SHAPE_ZGRAD | Mirage_Shimmer_Flags());
		if (Is_Warp_Fading()) {
			flags = ShapeFlags_Type(flags | SHAPE_TRANSLUCENT50);
		}
		blitter = converter->Blitter_From_Flags(flags);
		break;
	}
	}

	GpuDraw_Voxel_Cloak(Visual_Character() != VISUAL_NORMAL, Visual_Character() == VISUAL_RIPPLE ? predoffset : -1);

	Rect rect = Composite_Screen_Rect(UnitCompositeDirtyRect, drawpoint);

	if (IsSinking && SinkingYOffset == 0) {
		Set_Sinking_Waterline(rect.Y + rect.Height);
	}

	if (fudge) {
		Rect source_rect;
		rect.Height = 32;
		source_rect = UnitCompositeDirtyRect;
		source_rect.Height = 32;
		Bit_Blit(surface, cliprect, rect, *LogicalSurface, LogicalSurface->Get_Rect(), source_rect, *blitter, Draw_Z_Adjust() - (UnitCompositeDirtyRect.Height - 32) / 3, ZGRAD_GROUND, brightness, predoffset);
		rect.Y += 32;
		rect.Height = UnitCompositeDirtyRect.Height - 32;
		source_rect = Rect(UnitCompositeDirtyRect.X, UnitCompositeDirtyRect.Y + 32, UnitCompositeDirtyRect.Width, UnitCompositeDirtyRect.Height);
		source_rect.Height -= 32;
		Bit_Blit(surface, cliprect, rect, *LogicalSurface, LogicalSurface->Get_Rect(), source_rect, *blitter, Draw_Z_Adjust(), ZGRAD_90DEG, brightness, predoffset);
	} else {
		Bit_Blit(surface, cliprect, rect, *LogicalSurface, LogicalSurface->Get_Rect(), UnitCompositeDirtyRect, *blitter, Draw_Z_Adjust(), Get_Z_Gradient(), brightness, predoffset);
	}


}


/// <summary>
/// Draws a cached turret composite straight to the destination surface, with the pixels, depth and
/// emissive values the scratch surface route gives.
/// A composite is already run-length encoded, so no scratch surface or second copy is needed. A composite
/// wholly outside the clip draws nothing.
/// </summary>
/// <param name="surface">The surface to blit the composite onto.</param>
/// <param name="drawpoint">The pixel position to center the unit upon.</param>
/// <param name="cliprect">The clipping rectangle to draw within.</param>
/// <param name="brightness">The lighting level to blit the unit at.</param>
/// <param name="entry">The cached composite, captured from the scratch surface with the unit at its center.</param>
/// <returns>Returns false, with nothing drawn, for a vehicle that is not in the plain visual state, is
/// sinking, warping or sorted in two pieces, a draw that the clip cuts, or a pass with the shadow plane
/// on or an emissive draw strength set. Those go through the scratch surface.</returns>
bool UnitClass::Unit_Blit_Composite(Surface & surface, Point2D drawpoint, Rect cliprect, int brightness, StaticBufferClass::Entry const & entry) const
{
	if (IsSinking || SinkingYOffset > 0 || Is_Warp_Fading() || Is_Composite_Fudged() || Visual_Character() != VISUAL_NORMAL || Mirage_Shimmer_Flags() != 0) {
		return(false);
	}
	if ((Emissive_Is_Enabled() && Emissive_Draw_Strength != 0) || entry.Width == 0 || entry.Height == 0) {
		return(false);
	}

	Rect const dirty(Point2D(entry.X + UNIT_COMPOSITE_CENTER, entry.Y + UNIT_COMPOSITE_CENTER), entry.Width, entry.Height);
	Rect const rect = Composite_Screen_Rect(dirty, drawpoint);

	// A composite wholly outside the clip draws nothing in the scratch route either. A clipped one takes
	// a different depth start there, so it goes that way.
	Rect const window(0, 0, cliprect.Width, cliprect.Height);
	Rect const visible = Intersect(rect, window);
	if (!visible.Is_Valid() || visible.Width <= 0 || visible.Height <= 0) {
		return(true);
	}
	if (!(Intersect(cliprect, surface.Get_Rect()) == cliprect) || !(visible == rect)) {
		return(false);
	}

	ConvertClass * converter = Effect_Converter(ColorSchemes[House_Display_Scheme(House)]);
	RLEBlitter const * blitter = converter->RLEBlitter_From_Flags(ShapeFlags_Type(SHAPE_ALPHA | SHAPE_ZGRAD));
	if (blitter == NULL) {
		return(false);
	}

	// The scratch route clears the emissive values under the whole rectangle, transparent pixels included.
	if (Emissive_Is_Enabled()) {
		Emissive_After_Bit_Blit(surface, cliprect.X + rect.X, cliprect.Y + rect.Y, *LogicalSurface, dirty.X, dirty.Y, dirty.Width, dirty.Height);
	}

	BSurface bsurface(entry.Width, entry.Height, 1, entry.Data);
	RLE_Blit(surface, cliprect, rect, bsurface, bsurface.Get_Rect(), bsurface.Get_Rect(), *blitter, Draw_Z_Adjust(), Get_Z_Gradient(), brightness, 0, NULL, Point2D());
	return(true);
}


/// <summary>
/// Draws this unit from its voxel model.
/// This routine lays down the vehicle's shadow, its hull, and whatever turret and barrel
/// it carries. A turreted vehicle is composed on the scratch surface first so that the
/// pieces sort correctly against one another, then blitted to the screen in one piece.
/// </summary>
/// <param name="xdrawpoint">The pixel position to center the unit's model upon.</param>
/// <param name="xcliprect">The clipping rectangle to draw within.</param>
/// <param name="brightness">The lighting level to draw the unit at.</param>
void UnitClass::Unit_Draw_Voxel(Point2D xdrawpoint, Rect xcliprect, int brightness) const
{
	// The shadow, hull, turret and barrel blits all take the one depth adjustment.
	ZAdjustOnceScope const z_adjust_once(this);

	// gamemd's UnitClass::DrawAsVXL (0x73B470) halves the body's brightness while the vehicle is deactivated. A
	// turreted vehicle is shaded once when it is blitted, so the whole vehicle is darkened here.
	if (IsDeactivated) {
		brightness /= 2;
	}

	VoxelDataStruct *voxl;
	Point2D drawpoint = xdrawpoint;
	Point2D offset(0, 0);
	Matrix3D main_matrix;

	int frame = TotalFramesWalked % Class->Voxel.MotLib->Get_Frame_Count();

	// Without TurretBob=yes the turret and barrel stay on the hull's pixel, as gamemd's DrawAsVXL draws them.
	if (Class->IsTurretBob) {
		switch (frame) {
			case 0:
			case 7:
			case 15:
				break;

			case 1:
			case 6:
			case 8:
			case 14:
				offset = Point2D(0, -1);
				break;

			default:
				offset = Point2D(0, -2);
				break;
		}
	}

	Rect cliprect = xcliprect;
	int has_turret = false;
	ShapeFlags_Type flags = SHAPE_NORMAL;

	if (Class->IsTurretEquipped && Class->AuxVoxel.VoxLib != NULL || Class->AuxVoxel2.VoxLib != NULL &&  Class->AuxVoxel2.MotLib != NULL) {
		has_turret = true;
	}

	// The cache keys come first. A shadow or turret composite found in the cache needs no matrix, so the matrices
	// are built only when one is missing.
	LocomotionClass * const locomotor = static_cast<LocomotionClass *>(Locomotion.get());
	int key = 0;
	locomotor->Shadow_Key(&key);

	if (!IsSinking) {
		Point2D shadow_drawpoint = xdrawpoint;
		if (Class->IsHunterSeeker) {
			Coord coord = PositionCoord;
			coord.Z = Map.Get_Height_GL(coord);
			TacticalMap->Coord_To_Pixel(coord, shadow_drawpoint);
			shadow_drawpoint += Locomotion->Shadow_Point();
		}

		if (IsInTransport) {
			shadow_drawpoint.Y -= 14;
		}

		int height = HeightAGL;
		CellClass * cellptr = &Map[Get_Coord()];

		if (IsInTransport) {
			if (!IsOnBridge && height >= BRIDGE_LEPTON_HEIGHT) {
				if (cellptr->IsUnderBridge && (cellptr->IsBridgeEastWest && cellptr->Adjacent_Cell(FACING_N).IsUnderBridge ||
					!cellptr->IsBridgeEastWest && cellptr->Adjacent_Cell(FACING_W).IsUnderBridge)) {
					shadow_drawpoint.Y -= 4 * LEVEL_PIXEL_H;
				}
			}
		}

		if (Is_Shadow_Keyed(*Class, height)) {
			int shadow_key = 0;
			Draw_Keyed_Shadow(*Class, &Class->ShadowVoxelIndex, Locomotion->Shadow_Matrix(&shadow_key), key, height, xcliprect, shadow_drawpoint);
		} else if (!Draw_Cached_Voxel_Shadow(Class->Voxel, key, &Class->ShadowVoxelIndex, xcliprect, shadow_drawpoint)) {
			int shadow_key = 0;
			main_matrix = Locomotion->Shadow_Matrix(&shadow_key);
			Draw_Voxel_Shadow(Class->Voxel, Class->ShadowIndex, key, &Class->ShadowVoxelIndex, xcliprect, shadow_drawpoint, Get_Isometric_View_Matrix() * main_matrix, true);
		}
	}

	Surface * old_surface = LogicalSurface;
	if (has_turret) {
		LogicalSurface = EightBitSurface;
		drawpoint = Point2D(UNIT_COMPOSITE_CENTER, UNIT_COMPOSITE_CENTER);
		flags = ShapeFlags_Type(SHAPE_ALPHA|SHAPE_ZGRAD);
		cliprect = LogicalSurface->Get_Rect();
		IsCompositingToEightBitSurface = true;
		GpuDraw_Composite_Begin(*old_surface);
	}

	int const key_seed = UseVoxelCache ? 0 : -1;
	key = key_seed;
	locomotor->Draw_Key(&key);

	// The pose the locomotor folded into the key (ramp and facing), which the turret and barrel keys build on.
	int const pose = key;

	key = Voxel_Frame_Cache_Key(key, frame);

	Rect rect = cliprect;
	if (!has_turret && SinkingYOffset > 0) {
		rect = Intersect(rect, Rect(0, 0, TacticalRect.Width, SinkingYOffset - TacticalMap->TacPixelY));
	}

	UnitCompositeDirtyRect = RECT_NONE;

	bool const apc_in_water = strcmp(Class->IniName, "APC") == 0 && Map[Get_Coord()].Land_Type() == LAND_WATER && !IsOnBridge && HeightAGL < LEVEL_LEPTON_H;
	bool const no_spawn_alt = Class->IsNoSpawnAlt && Class->NoSpawnAltVoxel.VoxLib != NULL && SpawnManager && SpawnManager->Docked_Count() == 0;

	/*
	**	If there is a turret, then it must be rendered as well. This may include
	**	firing animation if required.
	*/
	/*
	 * As UnitClass::DrawAsVXL (0x73B470): a multi-turret vehicle that is not a gattling type shows
	 * the numbered turret and barrel its current weapon maps to.
	 */
	VoxelDataStruct const * turret = &Class->AuxVoxel;
	VoxelDataStruct const * barrel = &Class->AuxVoxel2;
	if (Class->Has_Multiple_Turrets() && !Class->IsGattling) {
		int const index = CurrentTurretNumber >= 0 && CurrentTurretNumber < TechnoTypeClass::WEAPON_SLOT_COUNT ? CurrentTurretNumber : 0;
		if (Class->ChargerTurrets[index].VoxLib != NULL && Class->ChargerTurrets[index].MotLib != NULL) {
			turret = &Class->ChargerTurrets[index];
			barrel = &Class->ChargerBarrels[index];
		}
	}

	/*
	 * Turret and barrel images are cached as gamemd does (UnitClass::DrawAsVXL, 0x73B470, through
	 * TechnoClass::Draw_Voxel, 0x706640, with VoxelTurretWeaponCache and VoxelTurretBarrelCache). gamemd
	 * keys them by the body pose and the turret facing; this key is stricter, adding the hull facing, the
	 * turret frame or barrel pitch and the weapon slot, so a cached image is the one the matrix would
	 * render. Only a vehicle that composes on the scratch surface (has_turret) caches, and only when the
	 * hull pose is itself cacheable. The turret flags carry SHAPE_NOTRANS to leave the flags unchanged.
	 */
	int const turret_slot = turret == &Class->AuxVoxel ? 0 : int(turret - Class->ChargerTurrets);
	auto const part_key = [&](int sub, int sub_limit) -> int {
		if (!has_turret || key == -1 || pose < 0 || pose >= (1 << 11) || sub < 0 || sub >= sub_limit || turret_slot < 0 || turret_slot >= 8) {
			return(-1);
		}
		return(pose | (int(PrimaryFacing.Current().As_Dir32()) << 11) | (int(SecondaryFacing.Current().As_Dir32()) << 16) | (sub << 21) | (turret_slot << 27));
	};
	ShapeFlags_Type const part_flags = has_turret ? ShapeFlags_Type(flags | SHAPE_NOTRANS) : flags;

	bool const turret_drawn = Class->IsTurretEquipped && turret->VoxLib != NULL;

	// A body at rest on its first frame lets the turret play its own frames (UnitClass::DrawAsVXL, 0x73B470).
	int turret_frame = frame;
	if (turret_drawn && frame == 0 && turret->MotLib != NULL && turret->MotLib->Get_Frame_Count() > 0) {
		turret_frame = TurretAnimFrame % turret->MotLib->Get_Frame_Count();
	}

	int const turret_key = part_key(turret_frame, 64);
	int const barrel_key = part_key(int(BarrelPitch.Current().As_Dir32()), 32);

	/*
	 * The finished hull, turret and barrel picture is cached too, keyed by the three part keys, which fix
	 * every input of the composition. A cached picture is copied whole onto the scratch surface in place
	 * of the part draws; it holds the same pixels because draws onto the scratch surface read neither the
	 * depth buffer nor the brightness.
	 */
	VoxelCompositeKey const composite_key{Class, key, turret_key, barrel_key};
	bool const is_turret_keyed = turret_drawn && (Class->DrawArt.Extra.Is_Any() || Class->DrawArt.BarrelOffset != 0 || Class->DrawArt.IsBarrelOver.has_value() || Is_Drawing_Recoil());
	bool const composite_cacheable = turret_drawn && !is_turret_keyed && !GpuDraw_Voxels_Wanted() && !apc_in_water && !no_spawn_alt && !Class->IsDisableVoxelCache && frame >= 0 && frame < 32 && turret_key != -1 && barrel_key != -1;
	StaticBufferClass::Entry const * composite = NULL;
	if (composite_cacheable) {
		Sync_Voxel_Composites();
		auto const found = VoxelComposites.find(composite_key);
		if (found != VoxelComposites.end()) {
			composite = found->second;
		}
	}

	bool composite_drawn = false;
	if (composite != NULL) {
		Perf_Count(PERF_COUNT_VOXEL_HIT);
		if (Unit_Blit_Composite(*old_surface, xdrawpoint, xcliprect, Iron_Curtain_Brightness(brightness), *composite)) {
			composite_drawn = true;
		} else {
			Techno_Blit_Voxel(*composite, drawpoint, cliprect, SHAPE_NOTRANS, brightness);
		}
	} else {
		// A hull with no turret or barrel to place found in the cache needs no matrix.
		bool const hull_only = !turret_drawn && !(Class->AuxVoxel2.VoxLib != NULL && Class->AuxVoxel2.MotLib != NULL);
		VoxelIndexClass * const hull_cache = no_spawn_alt ? &Class->NoSpawnAltVoxelIndex : &Class->VoxelIndex;
		bool const hull_cached = hull_only && !GpuDraw_Voxels_Wanted() && !apc_in_water && key != -1 && !Class->IsDisableVoxelCache && (*hull_cache)[key] != NULL;
		if (!hull_cached) {
			int matrix_key = key_seed;
			main_matrix = Locomotion->Draw_Matrix(&matrix_key);
		}

		if (hull_cached) {
			Draw_Voxel(no_spawn_alt ? Class->NoSpawnAltVoxel : Class->Voxel, no_spawn_alt ? 0 : frame, key, hull_cache, rect, drawpoint, Matrix3D(true), brightness, flags);
		} else if (apc_in_water) {
			Draw_Voxel(Class->AuxVoxel, frame, -1, NULL, rect, drawpoint, Get_Isometric_View_Matrix() * main_matrix, brightness, flags);
		} else if (no_spawn_alt) {
			Draw_Voxel(Class->NoSpawnAltVoxel, 0, key, &Class->NoSpawnAltVoxelIndex, rect, drawpoint, Get_Isometric_View_Matrix() * main_matrix, brightness, flags);
		} else {
			Draw_Voxel(Class->Voxel, frame, key, &Class->VoxelIndex, rect, drawpoint, Get_Isometric_View_Matrix() * main_matrix, brightness, flags);
		}

		if (is_turret_keyed) {
			Draw_Turrets(main_matrix, TurretDrawing{*turret, *barrel, turret_frame, turret_key, barrel_key, cliprect, drawpoint + offset, brightness, part_flags});
		} else if (turret_drawn) {
			main_matrix.Translate_X(float(Class->TurretOffset * VOXEL_UNITS_PER_LEPTON));
			main_matrix.Rotate_Z(GpuDraw_Facing_Radian(SecondaryFacing.Current()) - GpuDraw_Facing_Radian(PrimaryFacing.Current()));

			// The voxel draw has no turret recoil: gamemd's UnitClass::DrawAsVXL (0x73B470) does not move the turret back.
			// The barrel pitches about the turret origin, not FireFLH, as DrawAsVXL does (0x73BB6E-0x73BBBD).
			Matrix3D barrel_matrix = main_matrix;
			Vector3 vec2 = main_matrix.Get_Translation();
			barrel_matrix.Translate(-vec2);
			barrel_matrix.Rotate_Y(-BarrelPitch.Current().As_Radian32());
			barrel_matrix.Translate(vec2);

			bool draw_barrel;
			if (SecondaryFacing.Current().As_Dir4() <= 0 || SecondaryFacing.Current().As_Dir4() >= 3) {
				draw_barrel = false;
				if (barrel->VoxLib != NULL && barrel->MotLib != NULL) {
					Draw_Voxel(*barrel, 0, barrel_key, &Class->AuxVoxel2Index, cliprect, drawpoint + offset, Get_Isometric_View_Matrix() * barrel_matrix, brightness, part_flags);
				}
			} else {
				draw_barrel = true;
			}

			Draw_Voxel(*turret, turret_frame, turret_key, &Class->AuxVoxelIndex, cliprect, drawpoint + offset, Get_Isometric_View_Matrix() * main_matrix, brightness, part_flags);

			if (draw_barrel) {
				if (barrel->VoxLib != NULL && barrel->MotLib != NULL) {
					Draw_Voxel(*barrel, 0, barrel_key, &Class->AuxVoxel2Index, cliprect, drawpoint + offset, Get_Isometric_View_Matrix() * barrel_matrix, brightness, part_flags);
				}
			}
		} else {
			voxl = &Class->AuxVoxel2;
			if (voxl->VoxLib != NULL && voxl->MotLib != NULL) {
				main_matrix.Rotate_Y(-(BarrelPitch.Current().As_Radian32() - main_matrix.Get_Y_Rotation()));
				main_matrix.Translate(float(Get_Class_Weapon_Data(0)->FireFLH.X * VOXEL_UNITS_PER_LEPTON), 0, float(Get_Class_Weapon_Data(0)->FireFLH.Z * VOXEL_UNITS_PER_LEPTON));
				Draw_Voxel(Class->AuxVoxel2, frame, -1, &Class->VoxelIndex, cliprect, drawpoint, Get_Isometric_View_Matrix() * main_matrix, brightness, SHAPE_NORMAL);
			}
		}

		// A picture is kept only while it lies wholly on the scratch surface and the shared buffer is under half full.
		Rect const dirty = UnitCompositeDirtyRect;
		if (composite_cacheable && dirty.Is_Valid() && Intersect(dirty, LogicalSurface->Get_Rect()) == dirty && VoxelStaticBuffer.Used() < VoxelStaticBuffer.Capacity() / 2) {
			Sync_Voxel_Composites();
			StaticBufferClass::Entry * entry = VoxelStaticBuffer.Add(*LogicalSurface, dirty, short(dirty.X - drawpoint.X), short(dirty.Y - drawpoint.Y));
			if (entry != NULL) {
				VoxelComposites[composite_key] = entry;
			}
		}
	}

	if (has_turret) {
		rect = xcliprect;
		if (SinkingYOffset > 0) {
			rect = Intersect(rect, Rect(0, 0, TacticalRect.Width, SinkingYOffset - TacticalMap->TacPixelY));
		}
		if (!composite_drawn) {
			GpuDraw_Composite_Show(*LogicalSurface, UnitCompositeDirtyRect);
			Unit_Blit_Voxel(*old_surface, xdrawpoint, rect, Iron_Curtain_Brightness(brightness));
			LogicalSurface->Fill_Rect(UnitCompositeDirtyRect, TBLACK);
		}
		GpuDraw_Composite_End();
		LogicalSurface = old_surface;
		IsCompositingToEightBitSurface = false;
	}

}


/// <summary>
/// Draws this unit from its shape artwork.
/// This routine handles the unit types that are drawn from shapes rather than voxels --
/// visceroids, jellyfish, limpet drones and the sprite based vehicles. A turreted vehicle
/// is composed on the scratch surface first so that its turret and voxel barrel can be
/// layered in the right order, then blitted to the destination in one piece.
/// </summary>
/// <param name="xdrawpoint">The pixel position to center the unit's artwork upon.</param>
/// <param name="xcliprect">The clipping rectangle to draw within.</param>
/// <param name="brightness">The lighting level to draw the unit at.</param>
void UnitClass::Unit_Draw_Shape(Point2D xdrawpoint, Rect xcliprect, int brightness) const
{
	VoxelDataStruct * voxl;
	int shapenum;                // Working shape number.
	ShapeSet const * shapefile;  // Working shape file pointer.

	/*
	**	Verify the legality of the unit class.
	*/
	shapefile = (ShapeSet const *)Get_Image_Data();
	UnitTypeClass const * const damaged = Damaged_Vehicle_Image(*this);
	if (damaged != NULL && damaged->Get_Image_Data() != NULL) {
		shapefile = (ShapeSet const *)damaged->Get_Image_Data();
	}
	bool barrel_above_turret = true;

	if (Class->IsSmallVisceroid || Class->IsLargeVisceroid) {
		if (VisceroidsAsSnoBees) {
			if (Class->IsSmallVisceroid) {
				shapefile = (ShapeSet const *)UnitTypeClass::SmallVisceroidShapes;
			} else {
				shapefile = (ShapeSet const *)UnitTypeClass::LargeVisceroidShapes;
			}
			shapenum = PrimaryFacing.Current().As_Dir8();
			switch (shapenum) {
				case FACING_N:
				case FACING_NE:
					shapenum = 2;
					break;
				case FACING_SE:
					shapenum = 4;
					break;
				case FACING_S:
				case FACING_SW:
					shapenum = 6;
					break;
				case FACING_NW:
					shapenum = 0;
					break;
				default:
					break;
			}
			shapenum += (((unsigned int)(Frame + (Fetch_ID() >> 1)) >> 3) & 1);
		} else {
			shapenum = Fetch_Stage();
			if (shapenum >= 90) {
				shapenum -= 90;
				shapefile = (ShapeSet const *)Class->AltImageData;
			}
		}
		Draw_Object(shapefile, shapenum, xdrawpoint, xcliprect, DIR_N, 256, 0, ZGRAD_90DEG, false, brightness);
		return;
	}

	if (Class->IsJellyfish || Class->IsLimpetDrone) {
		int zoff = 0;
		if (Class->IsJellyfish) {
			zoff = -TacticalMap->Z_Lepton_To_Pixel(PositionCoord.Z);
		}
		Draw_Object(shapefile, Fetch_Stage(), xdrawpoint, xcliprect, DIR_N, 256, zoff, ZGRAD_90DEG, false, brightness);
		return;
	}

	// A type whose shape file did not load draws nothing.
	if (shapefile == NULL) {
		static std::unordered_set<UnitTypeClass const *> reported;
		if (reported.insert(Class).second) {
			DebugString("Unit %s has no shape file to draw\n", Class->Name());
		}
		return;
	}

	// A disguised body is drawn at facing 0 (UnitClass::DrawAsSHP, 0x73C5F0). gamemd indexes facings
	// only at 8; 16, 32 and 64 are an OpenTS extension.
	shapenum = (MirageType == NULL) ? Shape_Facing_Index(PrimaryFacing.Current(), Class->Facings) : 0;

	if (FiringSyncDelay >= 0) {
		shapenum = Class->StartFiringFrame + FiringSyncDelay / 2 + shapenum * Class->FiringFrames;
	} else if (Locomotion->Is_Moving() || Class->IdleRate != 0) {
		shapenum = Class->StartWalkFrame + shapenum * Class->WalkFrames + TotalFramesWalked % Class->WalkFrames;
	} else {
		if (DeathCounter >= 0) {
			int deathframe = DeathCounter / Class->DeathFrameRate;
			int StartDeathFrame = Class->StartDeathFrame;
			int lastframe = Class->DeathFrames - 1;
			if (deathframe >= lastframe) {
				deathframe = lastframe;
			}
			shapenum = deathframe + StartDeathFrame;
		} else if (IsOccupyingCell) {
			if (Class->StandingFrames == 0) {
				shapenum = Class->StartWalkFrame + shapenum * Class->WalkFrames;
			} else {
				shapenum = Class->StartStandFrame + shapenum * Class->StandingFrames;
			}
		}
	}

	/*
	**	If there is a turret, then it must be rendered as well. This may include
	**	firing animation if required.
	*/
	if (Class->IsTurretEquipped) {

		Point2D drawpoint = xdrawpoint;
		if (IsInTransport) {
			drawpoint.Y -= 14;
		}

		/*
		**	Actually perform the draw. Overlay an optional shimmer effect as necessary.
		*/
		Draw_Shape(*LogicalSurface, *NormalDrawer, shapefile, shapenum + shapefile->Get_Count() / 2, drawpoint, xcliprect, ShapeFlags_Type(SHAPE_DARKEN | SHAPE_CENTER | SHAPE_WIN_REL | SHAPE_ALPHA | SHAPE_ZGRAD), NULL, Get_Z_Adjust() - 2);

		Surface * old_surface = LogicalSurface;
		LogicalSurface = EightBitSurface;
		Point2D pt = Point2D(UNIT_COMPOSITE_CENTER, UNIT_COMPOSITE_CENTER);

		Matrix3D nmtx;
		Rect srect = LogicalSurface->Get_Rect();
		IsCompositingToEightBitSurface = true;
		UnitCompositeDirtyRect = RECT_NONE;

		voxl = &Class->AuxVoxel2;
		if (voxl->VoxLib != NULL && voxl->MotLib != NULL) {
			int key = -1;
			Matrix3D mtx = Locomotion->Draw_Matrix(&key);
			mtx.Translate_X(Class->TurretOffset / 8);
			double sec = SecondaryFacing.Current().As_Radian32();
			double pri = PrimaryFacing.Current().As_Radian32();
			mtx.Rotate_Z(sec - pri);

			nmtx = mtx;

			Vector3 trans = mtx.Get_Translation();
			nmtx.Translate(-trans);

			// The turret slides back after its pivot is removed, as gamemd's UnitClass::DrawAsSHP (0x73C5F0) does (0x73C9DE).
			nmtx.Translate_X(-TurretRecoil.TravelSoFar);

			Vector3 flh = Vector3(Get_Class_Weapon_Data()->FireFLH.X / -8, 0, Get_Class_Weapon_Data()->FireFLH.Z / -8);
			nmtx.Translate(-flh);

			FacingClass face = BarrelPitch;
			if (PrimaryWeapon->Bullet->IsInvisible) {
				Dir256 dir256 = face.Current().As_Dir256();
				if (dir256 > DIR_E && dir256 <= DIR_S) {
					dir256 = (Dir256)((dir256 - DIR_E) / 3 + DIR_E);
				} else {
					dir256 = (Dir256)((DIR_E - dir256) / 3 + DIR_E);
				}
				face.Set(dir256);
			}

			// The barrel slides back by its recoil travel before it pitches, as gamemd's DrawAsSHP does (0x73CB5A).
			nmtx.Translate_X(-BarrelRecoil.TravelSoFar);

			DirType facing = face.Current();
			nmtx.Rotate_Y(-facing.As_Radian32());
			nmtx.Translate(flh);
			nmtx.Translate(trans);
			if (SecondaryFacing.Current().As_Dir4() > 0) {
				DirType dir = SecondaryFacing.Current();
				barrel_above_turret = true;
				if (dir.As_Dir4() >= 3) {
					barrel_above_turret = false;
				}
			} else {
				barrel_above_turret = false;
			}
		}

		/// Draw the main shape
		Draw_Object(shapefile, shapenum, pt, srect, DIR_N, 256, 0, ZGRAD_GROUND, 0, brightness, NULL, 0, Point2D(0, 0), ShapeFlags_Type(SHAPE_ALPHA|SHAPE_ZGRAD));

		/*
		 * The the voxel barrel below the turret at certain angles
		 */
		voxl = &Class->AuxVoxel2;
		if (voxl->VoxLib != NULL && voxl->MotLib != NULL && !barrel_above_turret) {
			Draw_Voxel(Class->AuxVoxel2, 0, -1, 0, srect, pt, Get_Isometric_View_Matrix() * nmtx, brightness, ShapeFlags_Type(SHAPE_ZGRAD|SHAPE_ALPHA));
		}

		// Eight rather than Facings, because artwork lays the strip after eight walk blocks.
		int turretframe = Class->StartTurretFrame;
		if (turretframe == -1) {
			turretframe = FACING_COUNT * Class->WalkFrames;
		}

		turretframe += Shape_Facing_Index(SecondaryFacing.Current(), Class->TurretFacings);
		Draw_Object(shapefile, turretframe, pt, srect, DIR_N, 256, 0, ZGRAD_GROUND, false, brightness, NULL, 0, Point2D(0, 0), ShapeFlags_Type(SHAPE_NOTRANS|SHAPE_ALPHA|SHAPE_ZGRAD));

		/*
		 * The the voxel barrel above the turret at other angles
		 */
		voxl = &Class->AuxVoxel2;
		if (voxl->VoxLib != NULL && voxl->MotLib != NULL && barrel_above_turret) {
			Draw_Voxel(Class->AuxVoxel2, 0, -1, 0, srect, pt, Get_Isometric_View_Matrix() * nmtx, brightness, ShapeFlags_Type(SHAPE_NOTRANS|SHAPE_ZGRAD|SHAPE_ALPHA));
		}

		int apparent_brightness = Phobos_Tinted_Brightness(this, Apparent_Brightness(brightness));
		Unit_Blit_Voxel(*old_surface, xdrawpoint, xcliprect, apparent_brightness);
		LogicalSurface->Fill_Rect(UnitCompositeDirtyRect, 0);
		LogicalSurface = old_surface;
		IsCompositingToEightBitSurface = false;

	} else {
		static int _zadj = 0;
		Draw_Object(shapefile, shapenum, xdrawpoint, xcliprect, DIR_N, 256, _zadj, Get_Z_Gradient(), 0, brightness, NULL, 0, Point2D(0, 0), SHAPE_NORMAL);
	}
}


/// <summary>
/// Updates a DisguiseWhenStill vehicle's look (UnitClass::UpdateDisguise, 0x7468C0). Moving
/// drops the disguise. On seven frames in eight, a soldier of a house that is not an ally
/// standing next to it also drops it and blocks a new one for InfantryBlinkDisguiseTime frames.
/// A still DisguiseWhenStill vehicle without a disguise and out of radio contact takes a random
/// DefaultMirageDisguises terrain type.
/// </summary>
void UnitClass::Mirage_AI(void)
{
	// Whether it may take a look is settled before this frame's checks (0x7468C6..0x746918).
	bool const may_disguise = MirageType == NULL && Class->IsDisguiseWhenStill && !Locomotion->Is_Moving() && Contact_With_Whom() == NULL;

	if (Locomotion->Is_Moving()) {
		MirageType = NULL;
		return;
	}
	if (Frame % 8 != 0) {
		Cell const cell = Get_Cell();
		for (FacingType facing = FACING_FIRST; facing < FACING_COUNT; facing++) {
			InfantryClass const * infantry = Map[Adjacent_Cell(cell, facing)].Cell_Infantry();
			if (infantry != NULL && !House->Is_Ally(infantry)) {
				MirageBlockedUntil = Frame + Rule->InfantryBlinkDisguiseTime;
				MirageType = NULL;
				return;
			}
		}
	}
	if (may_disguise && Frame >= MirageBlockedUntil && Rule->DefaultMirageDisguises.Count() > 0) {
		MirageType = Rule->DefaultMirageDisguises[Random_Pick(0, Rule->DefaultMirageDisguises.Count() - 1)];
		MirageCreationFrame = Frame;
		Mark(MARK_CHANGE);
	}
}


/// <summary>
/// Is a disguised Mirage vehicle inside the blink that follows its last shot, when a computer house may pick it.
/// </summary>
bool UnitClass::Is_Blinking_Disguise(void) const
{
	return(Frame < MirageBlinkUntil);
}


/// <summary>
/// Can this vehicle flatten the object because of its OmniCrusher flag, whatever the object's Crushable
/// flag says (ObjectClass::IsCrushable, 0x5F6CD0). Buildings, allies and Iron Curtained objects are never crushed this way.
/// </summary>
bool UnitClass::Is_Omni_Crushable(TechnoClass const * object) const
{
	return(Class->IsOmniCrusher && object != NULL && object->RTTI != RTTI_BUILDING && !object->TClass->IsOmniCrushResistant && !House->Is_Ally(object) && !object->Is_Iron_Curtained());
}


/// <summary>
/// Can this vehicle crush the object, as ObjectClass::IsCrushable (0x5F6CD0) decides. Allies are
/// not excluded here, so callers apply their own ally rule. The invulnerable cheat protects from it.
/// </summary>
/// <param name="object">The occupant or path blocker to test.</param>
/// <returns>bool; Is the object a valid target for crushing by this vehicle?</returns>
bool UnitClass::Can_Crush(ObjectClass const * object) const
{
	if (object == NULL || Debug_Blocks_Damage(object)) return(false);
	if (!object->Is_Techno()) return(object->Class_Of()->IsCrushable);

	TechnoClass const * techno = static_cast<TechnoClass const *>(object);
	if (Is_Omni_Crushable(techno)) return(true);
	if (!techno->Class_Of()->IsCrushable || techno->Is_Iron_Curtained()) return(false);

	/*
	**	A soldier dug in with DeployedCrushable=no, such as a deployed Guardian GI, is not crushed.
	*/
	if (techno->RTTI == RTTI_INFANTRY) {
		InfantryClass const * soldier = static_cast<InfantryClass const *>(techno);
		if (soldier->IsDugInSafe) return(false);
	}
	return(true);
}


/// <summary>
/// Does a disguised Mirage vehicle look like terrain to the house when the house picks a target
/// (UnitClass::IsDisguisedAs, 0x746750)? Allies of its owner see it as it is, and so does a house
/// with a detector in the vehicle's cell. The drawn look has its own rule, Is_Shown_As_Terrain_To.
/// </summary>
bool UnitClass::Is_Disguised_As(HouseClass const * house) const
{
	if (MirageType == NULL || house == NULL || House->Is_Ally(house) || Map[Get_Cell()].DisguiseSensorCount[house] > 0) {
		return(false);
	}
	return(true);
}


/// <summary>
/// Is this Mirage vehicle drawn as its terrain to the viewer (UnitClass::DrawAsSHP and DrawAsVXL,
/// through TechnoClass slot 0x440, 0x70EE30)? A vehicle that the local player controls looks like
/// terrain to every viewer in frames 8 to 55 of each 256-frame cycle. Any other vehicle looks like a
/// tank to every viewer while it blinks after a shot. Otherwise it looks like terrain unless a disguise
/// detector of the viewer covers its cell, and an ally of the owner gets no exception.
/// </summary>
bool UnitClass::Is_Shown_As_Terrain_To(HouseClass const * viewer) const
{
	if (MirageType == NULL) {
		return(false);
	}
	if (Is_Disguise_Blinking_To_Player(*House)) {
		return(PhobosDrawRules::Is_Disguise_Shown(Mirage_Cycle()));
	}
	if (Is_Blinking_Disguise()) {
		return(false);
	}
	return(viewer == NULL || Map[Get_Cell()].DisguiseSensorCount[viewer] == 0);
}


/// <summary>
/// The position of the current frame in the 256-frame cycle that the owner's terrain window and
/// shimmer follow. Cycle 0x40 is the frame the current look was picked.
/// </summary>
int UnitClass::Mirage_Cycle(void) const
{
	return((Frame - MirageCreationFrame + 0x40) & 0xFF);
}


/// <summary>
/// The translucency the owner of a disguised Mirage vehicle sees on it (UnitClass::DrawObject, 0x73B140,
/// through TechnoClass slot 0x43C, 0x70ED80). The owner's cycle is 256 frames long and starts 64 frames
/// before the current look was taken. It is 25% or 50% in short bursts of that cycle and none otherwise.
/// Other viewers see no shimmer.
/// </summary>
int UnitClass::Mirage_Shimmer_Flags(void) const
{
	if (MirageType == NULL || !Is_Disguise_Blinking_To_Player(*House)) {
		return(0);
	}
	return(Shimmer_Flags(Mirage_Cycle()));
}


// Parts adapted from Phobos (https://github.com/Phobos-developers/Phobos), src/Ext/Unit/Hooks.Firing.cpp, GPL-3.0-only.
bool UnitClass::Is_Fire_Up_Type(void) const
{
	return(Class->DrawArt.FireUp >= 0 && !Class->IsTurretEquipped && !Class->IsVoxel && !IsInLimbo);
}


/// <summary>
/// Does a vehicle that fires on the FireUp frame of its firing sequence still wait for that frame? Starts the sequence, and holds
/// it while the shot of its weapon is delayed. A vehicle that cannot fire on the move drops the sequence while it drives.
/// </summary>
bool UnitClass::Is_Fire_Up_Waiting(WeaponTypeClass const & weapon, int which)
{
	if (!Class->IsOpportunityFire && Locomotion->Is_Really_Moving_Now()) {
		FiringSyncDelay = -1;
		return(true);
	}

	int const length = 2 * Class->FiringFrames - 1;
	if (length >= 0 && FiringSyncDelay == -1) {
		FiringSyncDelay = length;
		FiringState.Resume_Sequence();
	}

	int next = 0;
	bool const is_in_sequence = weapon.Keys.IsBurstInSequence;
	int const stage = Class->DrawArt.FireUp + (is_in_sequence ? FiringState.Burst_Stage(weapon, BurstIndex, next) : 0);
	bool const at_stage = (length - FiringSyncDelay) / 2 == stage;
	if (FiringState.Is_Sequence_Delayed(*this, weapon, which, at_stage) || !at_stage) {
		return(true);
	}
	if (is_in_sequence && Class->DrawArt.FireUp + next > length) {
		FiringState.IsRearmForced = true;
	}
	return(false);
}


/// <summary>
/// Starts the firing sequence over for a new target, unless FireUp.ResetInRetarget is off and the target is within range.
/// </summary>
void UnitClass::Restart_Fire_Up(void)
{
	if (FiringSyncDelay != -1 && TarCom != NULL && (Class->DrawArt.IsFireUpReset || !In_Range(TarCom, What_Weapon_Should_I_Use(TarCom)))) {
		FiringSyncDelay = -1;
		FiringState.Resume_Sequence();
	}
}


/***********************************************************************************************
 * UnitClass::Draw_It -- Draws a unit object.                                                  *
 *                                                                                             *
 *    This routine is the one that actually draws a unit object. It displays the unit          *
 *    according to its current state flags and centered at the location specified.             *
 *                                                                                             *
 * INPUT:   x,y   -- The X and Y coordinate of where to draw the unit.                         *
 *                                                                                             *
 *          window   -- The clipping window to use.                                            *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/20/1994 JLB : Created.                                                                 *
 *   06/27/1994 JLB : Takes a window parameter.                                                *
 *   08/15/1994 JLB : Removed infantry support.                                                *
 *   01/07/1995 JLB : Harvester animation support.                                             *
 *   07/08/1995 JLB : Uses general purpose draw routine.                                       *
 *=============================================================================================*/
void UnitClass::Draw_It(Point2D const & point, Rect const & cliprect) const
{
	// A disguised Mirage is drawn as its terrain while Is_Shown_As_Terrain_To says the viewer sees it so.
	if (MirageType != NULL && PlayerPtr != NULL && Is_Shown_As_Terrain_To(View_House())) {
		// The vehicle stays clickable and type-selectable while it looks like terrain.
		TacticalMap->Add_To_Selectables((ObjectClass *)this, point);
		ShapeSet const * shape = (ShapeSet const *)MirageType->Get_Image_Data();
		CellClass & cellptr = Map[Get_Cell()];
		if (cellptr.Drawer == NULL) {
			cellptr.Init_Drawer();
		}
		if (shape != NULL && cellptr.Drawer != NULL) {
			Point2D drawpoint = point;
			drawpoint.Y += MirageType->YDrawFudge;
			Draw_Shape(*LogicalSurface, *cellptr.Drawer, shape, 0, drawpoint, cliprect, ShapeFlags_Type(SHAPE_CENTER|SHAPE_WIN_REL|SHAPE_ALPHA|Mirage_Shimmer_Flags()), NULL, -12, ZGRAD_90DEG, cellptr.TileBrightness);
			// The terrain's shadow, its frame in the second half of the shape, goes down too and is never
			// see-through (TechnoClass::DrawObject, 0x705E00, from UnitClass::DrawAsSHP).
			if (DrawShapeShadows && !Class->IsNoShadow) {
				Draw_Shape(*LogicalSurface, *cellptr.Drawer, shape, shape->Get_Count() / 2, drawpoint, cliprect, ShapeFlags_Type(SHAPE_DARKEN|SHAPE_CENTER|SHAPE_WIN_REL|SHAPE_ALPHA), NULL, -4 - TacticalMap->Z_Lepton_To_Pixel(Height));
			}
		}
		return;
	}

	// The gather effect is OREGATH.SHP, which gamemd draws in UnitClass::DrawIt (0x73CEC0) with the animation palette (0x73D276).
	static KeptShapeClass harvesting_shape("OREGATH.SHP");

	Point2D adjusted_point = point;
	adjusted_point.Y -= IonBlastYDrawOffset;
	Point2D raw_point = adjusted_point;
	if (IsInTransport) {
		adjusted_point.Y += 14;
	}

	Cell cell = PositionCell;

	/*
	**	If drawing of this unit is not explicitly prohibited, then proceed
	**	with the render process.
	*/
	// A simple deployer is hidden while its deploying animation plays in its place.
	if (SimpleDeployFrame != -1 && !Class->Unit.Deploy.IsVisibleInAnim) {
		return;
	}

	if (Visual_Character(false, NULL) != VISUAL_HIDDEN) {

		TacticalMap->Add_To_Selectables((ObjectClass *)this, adjusted_point);
		int height = HeightAGL;
		CellClass * cptr = &Map[Get_Coord()];

		int brightness = 0;
		if (Jumpjet_Brightness(brightness)) {
			// It has the light of its height.
		} else if (((!IsOnBridge && height >= BRIDGE_LEPTON_HEIGHT) || (IsOnBridge && height >= 0)) &&
				(cptr->IsUnderBridge &&
					(cptr->IsBridgeEastWest && cptr->Adjacent_Cell(FACING_N).IsUnderBridge ||
					!cptr->IsBridgeEastWest && cptr->Adjacent_Cell(FACING_W).IsUnderBridge))) {
			brightness = Map[cell].Brightness + (4 * IonStormClass::Level_Light());
		} else {
			brightness = Map[cell].Brightness + (Map[cell].IsOvershadowed ? -500 : 0);
		}
		brightness += Rule->ExtraUnitLight;

		// The gather sparkles are not drawn while a temporal warp holds the unit or a warp moves it, as in gamemd.
		if (Class->IsToHarvest && IsHarvesting && !Locomotion->Is_Moving_Now() && WarpedBy == NULL && !Is_Warp_Fading()) {
			Point2D pixel;
			FacingType face = (FacingType)PrimaryFacing.Current().As_Dir8();
			TacticalMap->Coord_To_Pixel(Move_Coord(Render_Coord(), face, 150), pixel);
			// Each of the 8 facings has 15 frames, and the block counts down from facing 7 as in gamemd.
			GatherPicture gather;
			Find_Gather_Picture(*this, gather);
			ShapeSet const * const gather_shape = gather.Shapes != NULL ? gather.Shapes : harvesting_shape.Get();
			int const gather_frame = (Frame + TotalFramesWalked) % gather.Frames + (FACING_COUNT - 1 - face) * gather.Frames;
			Draw_Shape(*LogicalSurface, gather.Drawer != NULL ? *gather.Drawer : *AnimDrawer, gather_shape, gather_frame, pixel, cliprect, ShapeFlags_Type(SHAPE_CENTER|SHAPE_ALPHA|SHAPE_ZGRAD), NULL, Get_Z_Adjust() - 2, ZGRAD_GROUND, brightness);
		}

		UnitTypeClass * oldclass = Class;
		if (IsSimpleDeployed && Class->UnloadingClass != NULL && Class->UnloadingClass->RTTI == RTTI_UNITTYPE) {
			((UnitClass *)this)->Class = (UnitTypeClass *)Class->UnloadingClass;
		}
		if (Class->WaterImage != NULL && Class->WaterImage->RTTI == RTTI_UNITTYPE && !IsOnBridge && Map[Get_Coord()].Land_Type() == LAND_WATER) {
			((UnitClass *)this)->Class = (UnitTypeClass *)Class->WaterImage;
		}
		// A damaged vehicle has a picture of its own (Phobos); a shape keeps the facings and frames of the vehicle's type.
		UnitTypeClass const * const damaged = Damaged_Vehicle_Image(*this);
		if (damaged != NULL && damaged->IsVoxel && oldclass->IsVoxel) {
			((UnitClass *)this)->Class = const_cast<UnitTypeClass *>(damaged);
		}
		if (IsDumping && (Class->IsToHarvest || Class->IsToVeinHarvest)) {

			// The rules default has only ever covered Tiberium harvesters, so a weeder
			// swaps only where its own type names a class.
			UnitTypeClass const * unloading = Class->IsToHarvest ? Rule->UnloadingHarvester : NULL;
			if (Class->UnloadingClass != NULL) {
				unloading = Class->UnloadingClass;
			}
			if (unloading != NULL) {
				((UnitClass *)this)->Class = (UnitTypeClass *)unloading;
			}
		}

		/*
		**	Actually perform the draw. Overlay an optional shimmer effect as necessary.
		*/
		if (CurrentTube == TUBE_NONE) {
			if (Class->IsVoxel) {
				if (Class->Voxel.VoxLib != NULL) {
					Unit_Draw_Voxel(adjusted_point, cliprect, brightness);
				}
			} else {
				Unit_Draw_Shape(adjusted_point, cliprect, brightness);
			}
		}

		((UnitClass *)this)->Class = oldclass;

		/*
		**	If this unit is carrying the flag, then draw that on top of everything else.
		*/
		if (Flagged != HOUSE_NONE) {
			Draw_Shape(*LogicalSurface, *ColorSchemes[House_Display_Scheme(Houses[Flagged])]->Converter, (ShapeSet const *)MFCD::Retrieve("FLAGFLY.SHP"), Frame % 14, raw_point, cliprect, ShapeFlags_Type(SHAPE_CENTER|SHAPE_ALPHA), NULL, 0, ZGRAD_GROUND, brightness);
		}

		BASECLASS::Draw_It(raw_point, cliprect);

		if (TargetingLaserTimer != 0) {
			Draw_Target_Laser();
		}
	}
}


/***********************************************************************************************
 * UnitClass::Harvesting -- Harvests tiberium at the current location.                         *
 *                                                                                             *
 *    This routine is used to by the harvester to harvest Tiberium at the current location.    *
 *    When harvesting is complete, this routine will return true.                              *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  bool; Is harvesting complete?                                                      *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/18/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
bool UnitClass::Harvesting(void)
{
	CellClass * ptr = &Map[Get_Coord()];

	/*
	**	Keep waiting if still heading toward a spot to harvest.
	*/
	if (NavCom != NULL) return(true);

	bool harvest;
	if (Class->IsToHarvest) {
		harvest = (Tiberium_Load() < 1 && ptr->Land_Type() == LAND_TIBERIUM);
	} else {
		harvest = (Weed_Load() < 1 && ptr->Land_Type() == LAND_WEEDS && ptr->OverlayData >= OVERLAYDATA_FIRST_SOLID_VEIN);
	}

	if (harvest) {
		if (Class->IsToVeinHarvest) {

			if (Class->IsToVeinHarvest) {
				ptr->Reduce_Weed();
				Storage.Increase_Amount(1, 0);
				if (Weed_Load() < 1) {
					Storage.Increase_Amount(1, 0);
				}
				Set_Stage(0);
				Set_Rate(Rule->HarvesterLoadRate * 3);
			}

		} else {

			/*
			**	Lift some Tiberium from the ground. Try to lift a complete
			**	"level" of Tiberium. A level happens to be 6 steps. If there
			**	is a partial level, then lift that instead. Never lift more
			**	than the harvester can carry.
			*/
			TiberiumType tib = ptr->Tiberium_Type_Here();
			int reducer = std::min(1, Class->Capacity - Storage.Get_Total_Amount());
			reducer = ptr->Reduce_Tiberium(reducer);
			if (reducer <= 0) {
				return(false);
			}
			Storage.Increase_Amount(reducer, tib);
			Set_Stage(0);
			Set_Rate(Rule->HarvesterLoadRate);
		}

	} else {

		/*
		**	If the harvester is stopped on a non Tiberium field and the harvester
		**	isn't loaded with Tiberium, then no further action can be performed
		**	by this logic routine. Bail with a failure and thus cause a branch to
		**	a better suited logic processor.
		*/
		Set_Stage(0);
		Set_Rate(0);
		return(false);
	}

	return(true);
}


/***********************************************************************************************
 * UnitClass::Mission_Unload -- Handles unloading cargo.                                       *
 *                                                                                             *
 *    This is the AI control sequence for when a transport desires to unload its cargo and     *
 *    then exit the map.                                                                       *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns with the delay before calling this routine again.                          *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/18/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
int UnitClass::Do_MISSION_UNLOAD(void)
{
	// The order drives a vehicle out of its tank bunker (UnitClass::Mission_Unload, 0x73D630).
	if (Is_Bunkered()) {
		static_cast<BuildingClass *>(BunkerLinkedItem)->Empty_Bunker();
		return(Current_Mission_Control().Normal_Delay() + Random_Pick(0, 2));
	}

	// A harvester unloads at its dock before anything else, and with Deploy.NoTiberium (Phobos) deploys only when it is empty.
	bool const is_harvester = Class->IsToHarvest || Class->IsToVeinHarvest;
	if (is_harvester && (Class->IsSimpleDeployer || Class->IsDeployFire || Class->Unit.Deploy.IsBlockedByTiberium)
		&& (In_Radio_Contact() || IsDumping || (Class->Unit.Deploy.IsBlockedByTiberium && Storage.Get_Total_Amount() > 0))) {
		return(Unload_Harvester());
	}

	// Passengers get out before the vehicle deploys in any other way (0x73D6EC), and the unloading that has begun goes on to its end.
	if (Class->Max_Passengers() > 0 && (Class->IsSimpleDeployer || Class->IsDeployFire) && (!Skips_Passenger_Unload() || (Status != 0 && !Class->Unit.Deploy.IsKeepingPassengers && SimpleDeployFrame == -1 && !IsSimpleDeployed))) {
		return(Unload_Passengers());
	}

	int delay = 0;
	if (Do_Special_Unload(delay)) {
		return(delay);
	}

	if (Class->Max_Passengers() > 0 && !Skips_Passenger_Unload()) {
		return(Unload_Passengers());
	} else if ((Class->IsToHarvest || Class->IsToVeinHarvest) && Class->DeploysInto == NULL) {
		return(Unload_Harvester());
	} else if (Class->DeploysInto != NULL) {
		return(Unload_Into_Structure());
	} else {
		if (Class->IsMobileEMP && !Is_Immobilized()) {
			EMPulse_Blast();
			Assign_Mission(MISSION_GUARD);
		}
	}

	return(Current_Mission_Control().Normal_Delay() + Random_Pick(0, 2));
}


bool UnitClass::Do_Special_Unload(int & delay)
{
	if (Class->IsSimpleDeployer) {
		delay = Simple_Deploy_AI();
		return(true);
	}

	// A DeployFire=yes vehicle without IsSimpleDeployer or passenger seats fires its first weapon at its own cell
	// and retries after 14 to 16 frames (UnitClass::Mission_Unload, 0x73D630). It never deploys, so it never uses DeployFireWeapon.
	if (Class->IsDeployFire && (Class->Max_Passengers() < 1 || Skips_Passenger_Unload())) {
		Assign_Target(&Map[Get_Cell()]);
		Fire_At(&Map[Get_Cell()], 0);
		delay = 14 + Random_Pick(0, 2);
		return(true);
	}

	return(false);
}


bool UnitClass::Unload_Next_Passenger(bool play_sound)
{
	FootClass * passenger = Cargo.Detach_Object();
	if (passenger != NULL && Class->IsGunner && Cargo.How_Many() == 0) {
		Remove_Gunner(passenger);
	}

	if (passenger != NULL) {
		auto const open_to_passenger = [this, passenger](Cell const & cell, FacingType face) {
			return(passenger->Can_Enter_Cell(&Map[cell], face, Get_Cell_Height()) == MOVE_OK);
		};

		// As in gamemd's UnitClass::Mission_Unload (0x73D8CB), a passenger gets out on a side where two cells in a row are
		// open to it and walks on to the second. When no side has two, a second pass takes one with a single open cell,
		// but does not look behind the transport again.
		FacingType const toface = (FacingType)(DirType((DirType(DIR_S)-DirType(DIR_STEP_256)).As_Int()) + PrimaryFacing.Current()).Round_To_8();
		bool placed = false;
		bool want_two = true;
		Cell newcell;

		for (int index = 0; index < FACING_COUNT; index++) {
			FacingType const newface = Facing_Add(toface, FacingType(index));
			newcell = Adjacent_Cell(PositionCell, newface);
			Cell const farcell = Adjacent_Cell(newcell, newface);

			if (!open_to_passenger(newcell, newface) || (want_two && !open_to_passenger(farcell, newface))) {
				if (want_two && index == FACING_COUNT - 1) {
					want_two = false;
					index = 0;
				}
				continue;
			}
			if (Map[newcell].IsUnderBridge) {
				continue;
			}

			// Infantry stand on a free spot of the cell. A vehicle takes the nearest clear cell of the playable area,
			// so a transport that unloads at the edge of the map leaves none outside it (0x73DADD).
			Coord coord;
			if (passenger->RTTI == RTTI_INFANTRY) {
				coord = Map.Closest_Free_Spot(newcell.As_Coord());
			} else {
				newcell = Map.Nearby_Location(newcell, passenger->TClass->Speed, -1, Is_Amphibious_Unload() ? passenger->TClass->MZone : MZONE_NORMAL);
				coord = newcell.As_Coord();
			}
			if (newcell != CELL_NONE) {
				ScenarioInitScope const scope;
				placed = passenger->Unlimbo(coord, DirType(newface).As_Dir256());
			}
			if (want_two) {
				newcell = farcell;
			}
			break;
		}

		if (placed) {
			// gamemd's UnitClass::Mission_Unload (0x73DC67) plays this only once the passenger is placed.
			if (play_sound) {
				Play_Transport_Sound(false);
			}
			passenger->Assign_Mission(MISSION_MOVE);
			passenger->Assign_Destination(&Map[newcell]);
			if (Team != NULL) {
				Team->Add(passenger);
			}
		} else {
			/*
			**	If the attached unit could NOT be deployed, then re-attach
			**	it and then bail out of this deploy process.
			*/
			Cargo.Attach(passenger);
			if (Class->IsGunner && Cargo.How_Many() == 1) {
				Receive_Gunner(passenger);
			}
			passenger->Hidden();
			return(false);
		}
	}
	return(true);
}


int UnitClass::Unload_Passengers(void)
{
	enum {
		INITIAL_CHECK,
		MANEUVERING,
		OPENING_DOOR,
		UNLOADING,
		CLOSING_DOOR
	};

	FacingType	dir;
	Cell		cell;

	/// derives from RA's UNIT_TRUCK
	switch (Status) {
		case INITIAL_CHECK:
			// A jump jet that has arrived and hovers still counts as under orders to move, so it is not waited for.
			{
				JumpjetLocomotionClass const * hover = Locomotor_As<JumpjetLocomotionClass const>(Locomotion.get());
				if (Locomotion->Is_Moving() && !(hover != NULL && hover->Is_Stopped_Aloft())) {
					return(10);
				}
			}
			// A transport that stands on water with no destination goes to the nearest land cell and unloads there (UnitClass::Mission_Unload, 0x73D630).
			if (NavCom == NULL && Map[Get_Cell()].Land_Type() == LAND_WATER && Ground[LAND_WATER].Cost[Unload_Speed()] == 0) {
				Cell const shore = Map.Nearby_Location(Get_Cell(), SPEED_WHEEL, -1, MZONE_NORMAL, false, Point2D(1, 1), false, false, false, true);
				if (shore != CELL_NONE) {
					Assign_Destination(&Map[shore]);
					return(10);
				}
			}
			dir = Desired_Load_Dir(NULL, cell);
			if (Cargo.How_Many() && cell != CELL_NONE) {
				Locomotion->Do_Turn(DirType(dir));
				Status = MANEUVERING;
				return(1);
			} else {
				Assign_Mission(MISSION_GUARD);
			}
			break;

		case MANEUVERING:
			if (!IsRotating) {
				Status = UNLOADING;
				return(1);
			}
			break;

		case UNLOADING:
			// A passenger with no free cell stays aboard and tries again the next time (UnitClass::Mission_Unload, 0x73D630).
			if (Cargo.How_Many()) {
				int const no_queue = Class->NoQueueUpToUnload != -1 ? Class->NoQueueUpToUnload : (int)Rule->IsNoQueueUpToUnload;
				if (no_queue) {
					// Every passenger leaves in this frame, and the sound plays once, when the last one is out or no more fit.
					bool any = false;
					while (Cargo.How_Many() && Unload_Next_Passenger(false)) {
						any = true;
					}
					if (any) {
						Play_Transport_Sound(false);
					}
					if (Cargo.How_Many() == 0) {
						Status = CLOSING_DOOR;
					}
				} else {
					Unload_Next_Passenger();
				}
			} else {
				Status = CLOSING_DOOR;
			}
			break;

		/*
		**	Close APC door in preparation for normal operation.
		*/
		case CLOSING_DOOR:
			Assign_Mission(MISSION_GUARD);
			IsMissionUnloadStandby = true;
			break;
	}
	return(Current_Mission_Control().Normal_Delay() + Random_Pick(0, 2));
}


int UnitClass::Unload_Into_Structure(void)
{
	/// derives from RA's UNIT_MCV
	switch (Status) {
		case 0:
			Transmit_Message(RADIO_OVER_OUT);
			Path[0] = FACING_NONE;
			Status = 1;
			// fall through

		case 1:
			if (!Locomotion->Is_Moving()) {
				Try_To_Deploy();
				if (IsActive) {
					if (IsDeploying) {
						Status = 2;
					} else {
						if (!House->Is_Human_Player() && Session.Type != GAME_NORMAL) {
							Assign_Mission(MISSION_HUNT);
						} else {
							Assign_Mission(MISSION_GUARD);
						}
					}
				}
			} else if (MissionQueue != MISSION_NONE && MissionQueue != MISSION_UNLOAD) {
				Commence();
			}
			break;

		case 2:
			if (!IsDeploying) {
				Enter_Idle_Mode();
				Commence();
			} else if (!Try_To_Deploy()) {
				if (NavCom != NULL) {
					IsDeploying = false;
				}
			}
			break;
	}
	//return(1);
	return(Current_Mission_Control().Normal_Delay() + Random_Pick(0, 2));
}


bool UnitClass::Finish_Harvester_Unload(void)
{
	if (Class->IsToVeinHarvest) {
		IsDumping = false;
		if (NavCom != NULL && MissionQueue != MISSION_NONE && MissionQueue != MISSION_HARVEST) {
			if (Locomotion->Is_Moving()) {
				Stop_Driver();
			}
			if (Ready_To_Commence()) {
				Commence();
			}
		} else {
			Assign_Mission(MISSION_HARVEST);
			if (Ready_To_Commence()) {
				if (In_Radio_Contact()) {
					Transmit_Message(RADIO_OVER_OUT);
				}
				Commence();
			}
		}
	} else {
		BuildingClass * building = Map[Adjacent_Cell(PositionCell, FACING_W)].Cell_Building();
		bool active = false;
		if (building != NULL && building->Class->IsRefinery) {
			active = building->Anim_Active(BANIM_PRODUCTION);
		}
		if (!active) {
			IsDumping = false;
			if (NavCom != NULL && MissionQueue != MISSION_NONE && MissionQueue != MISSION_HARVEST) {
				if (Locomotion->Is_Moving()) {
					Stop_Driver();
				}
				if (Ready_To_Commence()) {
					Commence();
				}
			} else {
				Assign_Mission(MISSION_HARVEST);
				if (Ready_To_Commence()) {
					if (In_Radio_Contact()) {
						Transmit_Message(RADIO_OVER_OUT);
					}
					Commence();
				}
			}
		} else {
			return(true);
		}
	}
	return(false);
}


int UnitClass::Dump_Harvester_Load(void)
{
	BuildingClass * building = Map[Adjacent_Cell(PositionCell, FACING_W)].Cell_Building();
	if (building == NULL) {
		// The dock was removed while the unload was under way.
		if (In_Radio_Contact()) {
			Transmit_Message(RADIO_OVER_OUT);
		}
		IsDumping = false;
		Assign_Mission(MISSION_HARVEST);
		return(1);
	}
	if (Fetch_Stage() >= Rule->HarvesterDumpRate * TICKS_PER_MINUTE) {
		building->Update_Refinery_Smoke_Systems();
		if (!building->Anim_Active(BANIM_SPECIAL_ONE)) {
			building->Begin_Anim(BANIM_SPECIAL_ONE, building->HealthRatio <= Rule->ConditionYellow);
		}
		bool dumped = false;
		int slot = Storage.First_Used_Slot();
		if (slot != -1) {
			// Each pass hands over everything held of one ore type, or HarvesterDumpAmount of it (Phobos).
			int const held = Storage.Get_Amount(slot);
			double const limit = Class->Unit.Service.DumpAmount.value_or(Rule->UnitDefault.General.DumpAmount);
			int amount = Storage.Decrease_Amount(limit > 0.0 && limit < held ? std::max((int)limit, 1) : held, slot);
			if (amount > 0) {
				dumped = true;
				// Ore is paid to the house that owns the dock building, as UnitClass::Mission_Unload
				// (0x73D630) does; weed goes to the harvester's house.
				HouseClass * const payee = Class->IsToVeinHarvest ? House : building->House;
				int const before = payee->Credits;
				int const available_before = payee->Available_Money();
				if (Class->IsToVeinHarvest) {
					payee->Harvested_Weed(amount, slot);
				} else {
					// The purifier bonus is paid to the bank even when the ore itself is stored (Ares Refinery.UseStorage).
					if (building->Class->IsRefineryUseStorage) {
						int const stored_slot = Rule->PhobosGeneral.StorageTiberium;
						if (stored_slot >= 0 && stored_slot < Tiberiums.Count() && Tiberiums[stored_slot]->CreditValue > 0) {
							int const stored = amount * Tiberiums[slot]->CreditValue / Tiberiums[stored_slot]->CreditValue;
							payee->Store_Harvested(stored, (TiberiumType)stored_slot);
							DebugString("Harvester: frame %d %s stores %d of ore type %d\n", Frame, Class->Name(), stored, stored_slot);
						} else {
							payee->Store_Harvested(amount, (TiberiumType)slot);
						}
					} else {
						payee->Harvested(amount, (TiberiumType)slot);
					}
					payee->Purified(amount, (TiberiumType)slot);
				}
				building->Note_Income(payee->Available_Money() - available_before);
				DebugString("Harvester: frame %d %s unloads %d of ore type %d for %d credits\n", Frame, Class->Name(), amount, slot, payee->Credits - before);
				Set_Stage(0);
			}
		}
		if (!dumped) {
			DebugString("Harvester: frame %d %s is empty\n", Frame, Class->Name());
			if (building->Class->IsRefinery) {
				building->Begin_Anim(BANIM_PRODUCTION, false);
			}
			building->End_Anim(BANIM_SPECIAL_ONE);
			Status = 4;
		}
	}
	if (Status == 3 && NavCom != NULL) {
		if (MissionQueue != MISSION_NONE && MissionQueue != MISSION_HARVEST) {
			if (building->Class->IsRefinery) {
				building->Begin_Anim(BANIM_PRODUCTION, false);
			}
			building->End_Anim(BANIM_SPECIAL_ONE);
			Status = 4;
		}
	}
	return(1);
}


int UnitClass::Unload_Harvester(void)
{
	BuildingClass * building;

	/// derives from RA's UNIT_HARVESTER
	if (!In_Radio_Contact()) {
		Enter_Idle_Mode();
		IsDumping = false;
		if (Locomotion->Is_Moving()) {
			Stop_Driver();
		}
		if (Ready_To_Commence()) {
			Commence();
		}
		return(1);
	}

	BuildingClass const * dock = Contact_With_Whom() != NULL ? Contact_With_Whom()->As_BuildingClass() : NULL;
	DirType const unload = dock != NULL ? dock->Dock_Unload_Dir() : DirType(DIR_E);
	if (PrimaryFacing.Current().As_Dir256() != unload.As_Dir256()) {
		if (!IsRotating) {
			Locomotion->Do_Turn(unload);
		}
		return(5);
	}

	if (!IsDumping) {
		IsDumping = true;
		DebugString("Harvester: frame %d %s docks carrying %d\n", Frame, Class->Name(), Storage.Get_Total_Amount());
		Set_Stage(0);
		Set_Rate(1);

		if (Class->IsToHarvest) {
			building = Map[Adjacent_Cell(PositionCell, FACING_W)].Cell_Building();
			if (building != NULL) {
				building->Begin_Anim(BANIM_PRE_PRODUCTION, false);
			}
		}

		Status = 3;
	} else {
		switch (Status) {
			case 4:
				if (Finish_Harvester_Unload()) {
					return(1);
				}
				break;

			case 3:
				return(Dump_Harvester_Load());

			default:
				break;
		}
	}
	return(Current_Mission_Control().Normal_Delay() + Random_Pick(0, 2));
}


/// <summary>
/// Picks where a harvester that has unloaded goes back to: the ore cell it last mined, or with HarvesterScanAfterUnload
/// (Phobos) the ore nearest to it within TiberiumLongScan when that is closer. A weeder always goes back.
/// </summary>
AbstractClass * UnitClass::Ore_After_Unload(AbstractClass * last_ore)
{
	bool const scan = PhobosRules::Set_Or(Class->HarvesterScanAfterUnload, Rule->IsHarvesterScanAfterUnload);
	if (!scan || Class->IsToVeinHarvest) {
		return(last_ore);
	}
	Cell const found = Search_For_Tiberium(Rule->TiberiumLongScan / CELL_LEPTON_W);
	if (found == CELL_NONE || !Map.Is_Valid(found)) {
		return(last_ore);
	}
	CellClass * cell = &Map[found];
	int const to_found = Distance(cell->Center_Coord());
	if (to_found > 0 && to_found < Distance(last_ore->Center_Coord())) {
		return(cell);
	}
	return(last_ore);
}


/***********************************************************************************************
 * UnitClass::Mission_Harvest -- Handles the harvesting process used by harvesters.            *
 *                                                                                             *
 *    This is the AI process used by harvesters when they are doing their harvesting action.   *
 *    This entails searching for nearby Tiberium, heading there, harvesting, and then          *
 *    returning to a refinery for unloading.                                                   *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns with the delay before calling this routine again.                          *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/18/1994 JLB : Created.                                                                 *
 *   06/21/1995 JLB : Force guard mode if no Tiberium found.                                   *
 *   09/28/1995 JLB : Aborts harvesting if there are no more refineries.                       *
 *=============================================================================================*/
int UnitClass::Do_MISSION_HARVEST(void)
{
	int i;

	enum {
		LOOKING,
		HARVESTING,
		FINDHOME,
		HEADINGHOME,
		GOINGTOIDLE,
	};

	// A slave miner deploys beside the ordered cell (UnitClass::Mission_Harvest, 0x73E5E0).
	if (Class->Is_Gathering_Refinery() && SlaveManager) {
		SlaveManager->Order_Harvest();
		return(Current_Mission_Control().Normal_Delay() + Random_Pick(0, 2));
	}

	/*
	**	A non-harvesting type unit will just sit still if it is given the harvest mission. This
	**	allows combat units to act "brain dead".
	*/
	if (!Class->IsToHarvest && !Class->IsToVeinHarvest) return(TICKS_PER_SECOND*30);

	if (Class->Dock.Count() == 0 && !House->Is_Human_Player()) {
		Assign_Mission(MISSION_GUARD);
		return(1);
	}

	/*
	**	If there are no more refineries, then drop into guard mode.
	*/
	for (i = 0; i < Class->Dock.Count(); i++) {

			if (House->BQuantity.Value(Class->Dock[i]->HeapID) <= 0) {
				continue;
			}

	switch (Status) {

		/*
		**	Go and find a Tiberium field to harvest.
		*/
		case LOOKING:
			if (Class->IsToVeinHarvest) {
				if (Weed_Load() == 1) {
					Status = FINDHOME;
					return(1);
				}
			}

			/*
			**	When full of tiberium, just skip to finding a free refinery
			**	to unload at.
			*/
			else if (Tiberium_Load() >= 1) {
				Status = FINDHOME;
				return(1);
			}

			{

				/*
				**	Look for ore where we last found some - mine the same patch
				*/
				if (ArchiveTarget != NULL) {
					Assign_Destination(Ore_After_Unload(ArchiveTarget));
					ArchiveTarget = 0;
				}
				IsHarvesting = false;
				bool ok = false;
				if (Class->IsToVeinHarvest) {
					ok = Goto_Weed(EconomyRules::Harvester_Cells(Class->HarvesterLongScan, Rule->TiberiumLongScan));
				} else {
					// gamemd (0x73E828) drops the order of a unit with a teleport locomotor before it looks for ore.
					if (Locomotor_As<TeleportLocomotionClass const>(Locomotion.get()) != NULL && NavCom != NULL) {
						Assign_Destination(NULL);
					}
					ok = Goto_Tiberium(EconomyRules::Harvester_Cells(Class->HarvesterLongScan, Rule->TiberiumLongScan));
				}
				if (ok) {
					if (Class->IsToHarvest) {
						House->IsTiberiumShort = false;
					}
					IsHarvesting = true;
					Set_Rate(2);
					Set_Stage(0);
					Status = HARVESTING;
					return(1);
				} else {

					/*
					**	If the harvester isn't on Tiberium and it is not heading toward Tiberium, then
					**	force it to go into guard mode. This will prevent the harvester from repeatedly
					**	searching for Tiberium.
					*/
					if (NavCom == NULL) {

						/*
						**	If the archive target is legal, then head there since it is presumed
						**	that the archive target points to the last place it harvested at. This might
						**	solve the case where the harvester gets stuck and can't find Tiberium just because
						**	it is greater than 32 squares away.
						*/
						if (ArchiveTarget != NULL) {
							Assign_Destination(ArchiveTarget);
						} else {
							Status = GOINGTOIDLE;
							IsUseless = true;
							// Inside its war factory a harvester only queues the way to the ore it found, so NavCom stays empty.
							if (Class->IsToHarvest && NavQueue.Count() == 0) {
								House->IsTiberiumShort = true;
							}
							return(TICKS_PER_SECOND*7);
						}
					} else {
						IsUseless = false;
					}
				}
			}
			break;

		/*
		**	Harvest at current location until full or Tiberium exhausted.
		*/
		case HARVESTING:
			if (Fetch_Rate() == 0) {
				Set_Stage(0);
				Set_Rate(Rule->HarvesterLoadRate);
			}

			if (Fetch_Stage() < ARRAY_SIZE(Harvester_Load_List)+1) return(1);
			if (!Harvesting()) {
				IsHarvesting = false;
				if ((Class->IsToHarvest && Tiberium_Load() == 1) || (Class->IsToVeinHarvest && Weed_Load() == 1)) {
					Status = FINDHOME;
					Cell cell;
					if (Class->IsToHarvest) {
						cell = Search_For_Tiberium(EconomyRules::Harvester_Cells(Class->HarvesterShortScan, Rule->TiberiumShortScan));
					} else {
						cell = Search_For_Weed(EconomyRules::Harvester_Cells(Class->HarvesterShortScan, Rule->TiberiumShortScan));
					}
					if (cell != CELL_NONE) {
						ArchiveTarget = &Map[cell];
					} else {
						ArchiveTarget = NULL;
					}
				} else {
					bool ok;
					if (Class->IsToHarvest) {
						ok = Goto_Tiberium(EconomyRules::Harvester_Cells(Class->HarvesterShortScan, Rule->TiberiumShortScan));
					} else {
						ok = Goto_Weed(EconomyRules::Harvester_Cells(Class->HarvesterShortScan, Rule->TiberiumShortScan));
					}
					if (!ok && NavCom == NULL)	{
						ArchiveTarget = NULL;
						Status = FINDHOME;
					} else {
						Status = HARVESTING;
						IsHarvesting = true;
					}
				}
				return(1);
			}
			return(1);
//			return(TICKS_PER_SECOND*Rule->OreDumpRate);

		/*
		**	Find and head to refinery.
		*/
		case FINDHOME:
			if (Class->IsTeleporter && NavCom != NULL && Find_Docking_Bay(Class->Dock, false, true) != NULL) {
				Assign_Destination(NULL);
			}
			// A soldier on the waiting place beside the refinery would keep the harvester from asking for its turn. The Improved and the advanced
			// computer player's asks from where it stands. In the original it waits until the place is free.
			if (NavCom != NULL && House->Is_Improved_AI() && !Locomotion->Is_Moving_Now() && Distance(NavCom) < 3 * CELL_LEPTON) {
				Assign_Destination(NULL);
			}
			if (NavCom == NULL) {
				BuildingClass * freebay = Find_Docking_Bay(Class->Dock, false, true);

				// Under ScenarioInit a busy refinery does not refuse, so this sweep sees every bay.
				BuildingClass * anybay;
				{
					ScenarioInitScope const scope;
					anybay = Find_Docking_Bay(Class->Dock, false, false);
				}

				/*
				**	A free refinery is reserved only when it is within reach. Otherwise the harvester drives
				**	to the nearest refinery of any kind and waits there. A Chrono Miner always drives there.
				*/
				int const reach = ProductionRules::Type_Or_Rule(Class->HarvesterTooFarDistance, Class->IsTeleporter ? Rule->ChronoHarvTooFarDistance : Rule->HarvesterTooFarDistance) * CELL_LEPTON;
				/*
				**	Since the refinery said it was ok to load, establish radio
				**	contact with the refinery and then await docking orders.
				*/
				if (freebay != NULL && Get_Coord().Gamemd_Distance_To(freebay->Center_Coord()) <= reach && Transmit_Message(RADIO_HELLO, freebay) == RADIO_ROGER) {
					Status = HEADINGHOME;
				} else if (anybay != NULL && (Class->IsTeleporter || Get_Coord().Gamemd_Distance_To(anybay->Center_Coord()) > 3 * CELL_LEPTON)) {
					Cell cell = Cell(anybay->Get_Coord()) + Cell(anybay->Class->QueueingCell.X, anybay->Class->QueueingCell.Y);
					Cell nearby = Map.Nearby_Location(cell, SPEED_WHEEL, -1, MZONE_NORMAL, false, Point2D(1, 1), false, false, false, true);
					if (nearby != CELL_NONE) {
						Assign_Destination(&Map[nearby]);
					} else {
						Assign_Destination(NULL);
					}
				}
			}
			break;

		/*
		**	In communication with refinery so that it will successfully dock and
		**	unload. If, for some reason, radio contact was lost, then hunt for
		**	another refinery to unload at.
		*/
		case HEADINGHOME:
			Assign_Mission(MISSION_ENTER);
			return(1);

		/*
		**	The harvester has nothing to do. There is no Tiberium nearby and
		**	no where to go.
		*/
		case GOINGTOIDLE:
			if (IsUseless) {
				// gamemd (0x73E6EA) queues Repair when any listed depot would take it, ignoring who is using it.
				if (Find_Docking_Bay(Rule->RepairBay, false, false) != NULL) {
					Assign_Mission(MISSION_REPAIR);
				} else {
					Assign_Mission(MISSION_HUNT);
				}
			}
			BuildingClass *bptr = Map[(Coord const &)PositionCoord].Cell_Building();
			if (bptr != NULL) {
				if (bptr->Class->IsRefinery || bptr->Class->IsWeeder) {
					Assign_Destination(&Map[Nearby_Location(bptr)]);
				}
			}
			Assign_Mission(MISSION_GUARD);
			break;

	}
	return(Current_Mission_Control().Normal_Delay() + Random_Pick(0, 2));

	}

	Assign_Mission(MISSION_GUARD);
	return(1);
}


// The state of the hunt that a Deploy script line starts.
static constexpr int HUNT_FROM_SCRIPT = 2;


/// <summary>
/// Sends this vehicle to a place where the structure it deploys into fits, and has it deploy there (Phobos). The hunt does the
/// search, as it does for a computer player's construction vehicle.
/// </summary>
void UnitClass::Find_Deploy_Spot(void)
{
	Force_Mission(MISSION_HUNT);
	Status = HUNT_FROM_SCRIPT;
}


/***********************************************************************************************
 * UnitClass::Mission_Hunt -- This is the AI process for aggressive enemy units.               *
 *                                                                                             *
 *    Computer controlled units must be intelligent enough to find enemies as well as to       *
 *    attack them. This AI process will handle both the simple attack process as well as the   *
 *    scanning for enemy units to attack.                                                      *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns with the delay before calling this routine again.                          *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/18/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
int UnitClass::Do_MISSION_HUNT(void)
{
	if (Class->DeploysInto != NULL && (Status == HUNT_FROM_SCRIPT || Rule->BuildConst.Is_In_List(Class->DeploysInto) || TarCom != NULL || House->Is_Human_Player())) {
		enum {
			FIND_SPOT,
			WAITING
		};

		if (Status == HUNT_FROM_SCRIPT) {
			Status = FIND_SPOT;
		}

		switch (Status) {

			/*
			**	This stage handles locating a convenient spot, rotating to face the correct
			**	direction and then commencing the deployment operation.
			*/
			case FIND_SPOT:
				if (Goto_Clear_Spot()) {
					if (Try_To_Deploy()) {
						Status = WAITING;
					}
				}
				break;

			/*
			**	This stage watchdogs the deployment operation and if for some reason, the deployment
			**	is aborted (the IsDeploying flag becomes false), then it reverts back to hunting for
			**	a convenient spot to deploy.
			*/
			case WAITING:
				if (!IsDeploying) {
					Status = FIND_SPOT;
				}
				break;
		}
	} else {

		return(BASECLASS::Do_MISSION_HUNT());
	}
	return(Current_Mission_Control().Normal_Delay()+Random_Pick(0, 2));
}


/***********************************************************************************************
 * UnitClass::Can_Enter_Cell -- Determines cell entry legality.                                *
 *                                                                                             *
 *    Use this routine to determine if the unit can enter the cell                             *
 *    specified and given the direction of entry specified. Typically,                         *
 *    this is used when determining unit travel path.                                          *
 *                                                                                             *
 * INPUT:   cell     -- The cell to examine.                                                   *
 *                                                                                             *
 *          facing   -- The facing that the unit would enter the specified                     *
 *                      cell. If this value is -1, then don't consider                         *
 *                      facing when performing the check.                                      *
 *                                                                                             *
 * OUTPUT:  Returns the reason why it couldn't enter the cell or MOVE_OK if movement is        *
 *          allowed.                                                                           *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/07/1992 JLB : Created.                                                                 *
 *   04/16/1994 JLB : Converted to member function.                                            *
 *   07/04/1995 JLB : Allowed to drive on building trying to enter it.                         *
 *=============================================================================================*/
MoveType UnitClass::Can_Enter_Cell(CellClass const * cellptr, FacingType dir, int cell_height, CellClass const *cellptr2, bool use_locomotor_enter_check) const
{
	if (Flies_Over_Cells()) {
		return(MOVE_OK);
	}

	bool bridge = cellptr->IsUnderBridge && (cell_height == -1 || abs(cell_height - cellptr->Height) > 1);
	TubeClass *tunnel = cellptr->Get_Tunnel();

	if (Restricted_Land_Blocks_Entry(cellptr, cell_height)) {
		return(MOVE_NO);
	}

	if (dir == FACING_COUNT) {
		if (tunnel != NULL) {
			Cell exit = tunnel->Exit;
			if (exit != Cell(0, 0)) {
				return(MOVE_OK);
			}
		}
		return(MOVE_NO);
	}

	if (Tunnel_Blocks_Entry(cellptr, dir, tunnel)) {
		return(MOVE_NO);
	}

	MoveType retval = Can_Reach(cellptr, dir, cell_height, bridge, cellptr2);

	if (retval == MOVE_NO) {
		return(MOVE_NO);
	}

	/*
	**	Moving off the edge of the map is not allowed unless
	**	this is a loaner vehicle.
	*/
	if (!ScenarioInit && !Map.In_Local_Radar(cellptr) && !Is_Allowed_To_Leave_Map() && IsLocked) {
		return(MOVE_NO);
	}

	retval = BASECLASS::Can_Enter_Cell(cellptr, dir, cell_height, cellptr2, use_locomotor_enter_check);

	if (retval == MOVE_NO) {
		return(MOVE_NO);
	}

	return(Occupied_Cell_Verdict(cellptr, dir, cell_height, bridge, retval));
}


/// <summary>
/// Gives the part of the Can_Enter_Cell verdict that reads what stands in the cell, the ground included. The
/// levels, the tunnels, the edge of the map and the locomotor have to allow the step already.
/// </summary>
/// <param name="cell_height">The height the unit enters at, or -1 when it is not known.</param>
/// <param name="bridge">Does the step lead onto the bridge deck over the cell?</param>
/// <param name="retval">The verdict so far.</param>
MoveType UnitClass::Occupied_Cell_Verdict(CellClass const * cellptr, FacingType dir, int cell_height, bool bridge, MoveType retval) const
{
	unsigned char flags = cellptr->Flag.Composite;
	bool vehicle = cellptr->Flag.Occupy.Vehicle;
	HousesType inftype = cellptr->InfType;
	if (cell_height != -1 && cellptr->IsUnderBridge && cell_height == cellptr->Height + BRIDGE_CELL_HEIGHT) {
		flags = cellptr->BridgeFlag.Composite;
		vehicle = cellptr->BridgeFlag.Occupy.Vehicle;
		inftype = cellptr->BridgeInfType;
	}

	if (Overlay_Blocks_Entry(cellptr, retval)) {
		return(MOVE_NO);
	}

	/*
	**	Loop through all of the objects in the square setting a bit
	**	for how they affect movement.
	*/
	bool crushable = false;
	ObjectClass * obj = cellptr->Cell_Occupier(bridge);
	while (obj != NULL) {

		if (const_cast<UnitClass *>(this) != obj) {

			// A parasite whose victim shares this cell may enter it (UnitClass::CanReach, 0x73F0A0, at 0x73F530).
			if (ParasiteImUsing.has_value() && ParasiteImUsing->Victim != NULL && ParasiteImUsing->Victim->Get_Cell() == obj->Get_Cell()) {
				return(MOVE_OK);
			}

			// A structure in radio contact with this vehicle does not stop it on a cell outside the structure's
			// NumberImpassableRows (UnitClass::CanReach, 0x73F0A0).
			RTTIType const rtti = obj->RTTI;
			if (rtti == RTTI_BUILDING && obj == Contact_With_Whom() && !((BuildingClass *)obj)->Blocks_Cell(cellptr)) {
				obj = obj->Next;
				continue;
			}

			/*
			**	Always allow entry if trying to move on a cell with
			**	authorization from the occupier.
			*/
			if (obj == Contact_With_Whom() && IsTethered) {
				return(MOVE_OK);
			}
			if (obj == NavCom && (Mission == MISSION_ENTER || Mission == MISSION_EATEN) && rtti == RTTI_BUILDING && ((BuildingClass *)obj)->Takes_Walk_Ins(this)) {
				return(MOVE_OK);
			}
			if (obj == BunkerLinkedItem) {
				return(MOVE_OK);
			}

			if (Class->IsSmallVisceroid && rtti == RTTI_UNIT && ((UnitClass *)obj)->Class->IsSmallVisceroid) {
				return(MOVE_OK);
			}

			if (rtti == RTTI_BUILDING) {
				bool skip = false;
				std::optional<MoveType> const verdict = Building_Occupant_Verdict(obj, cellptr, dir, retval, skip);
				if (verdict) {
					return(*verdict);
				}
				if (skip) {
					obj = obj->Next;
					continue;
				}
			}

			std::optional<MoveType> const verdict = Occupant_Verdict(obj, retval, crushable);
			if (verdict) {
				return(*verdict);
			}
		} else {

			/*
			 * Ignore this unit itself; clear its own vehicle reservation from
			 * the cell flags so it isn't considered a blockage.
			 */
			vehicle = false;
			flags &= ~0x20;
		}

		/*
		**	Move to next object in chain.
		*/
		obj = obj->Next;
	}

	/*
	**	If the cell is out and out impassable because of underlying terrain, then
	**	return this immutable fact.
	*/
	if (!bridge && Ground[cellptr->Land_Type()].Cost[Class->Speed] == 0) {
		return(MOVE_NO);
	}

	/*
	**	If some allied object has reserved the cell, then consider the cell
	**	as blocked by a moving object.
	*/
	if (retval == MOVE_OK && !crushable && (flags & 0x3F) != 0 && !Class->IsJellyfish) {

		/*
		**	If reserved by a vehicle, then consider this blocked terrain.
		*/
		if (vehicle) {
			retval = MOVE_MOVING_BLOCK;
		} else {
			if (inftype != HOUSE_NONE && House->Is_Ally(inftype)) {
				retval = MOVE_MOVING_BLOCK;
			} else {

				/*
				**	Enemy infantry have reserved the cell. If this unit can crush
				**	infantry, consider the cell passable. If not, then consider the
				**	cell destroyable if it has a weapon. If neither case applies, then
				**	this vehicle should avoid the cell altogether.
				*/
				if (!Class->IsCrusher && !Has_Ability(ABILITY_CRUSHER)) {
					if (Class->IsTrain || (PrimaryWeapon != NULL && PrimaryWeapon->Bullet->IsAntiGround)) {
						retval = MOVE_DESTROYABLE;
					} else {
						return(MOVE_NO);
					}
				}
			}
		}
	}

	/*
	**	If its ok to move into the cell because we can crush whats in the cell, then
	**	make sure no one else is already moving into the cell to crush something.
	*/
	if (retval == MOVE_OK && crushable && vehicle) {

		/*
		**	However, if the cell is occupied by a crushable vehicle, then we can
		**	never be sure if some other friendly vehicle is also trying to crush
		**	the cell at the same time. In the case of a crushable vehicle in the
		**	cell, then allow entry.
		*/
		if (!cellptr->Cell_Unit() || (!cellptr->Cell_Unit()->Class->IsCrushable && !Is_Omni_Crushable(cellptr->Cell_Unit()))) {
			return(MOVE_MOVING_BLOCK);
		}
	}

	/*
	**	Return with the most severe reason why this cell would be impassable.
	*/
	return(retval);
}


bool UnitClass::Restricted_Land_Blocks_Entry(CellClass const * cellptr, int cell_height) const
{
	if (Class->MovementRestrictedTo != LAND_NONE) {
		if (cellptr->Land_Type() == LAND_TUNNEL) {
			IsometricTileTypeClass * itptr = IsometricTileTypes[cellptr->ITType];
			if (itptr->Width == 5 && itptr->Height == 3 || itptr->Width == 4 && itptr->Height == 3) {
				if (cellptr->SubTile != 2) {
					return(true);
				}
			} else if ((itptr->Width == 3 && itptr->Height == 4 || itptr->Width == 3 && itptr->Height == 5) && cellptr->SubTile != 6) {
				return(true);
			}
		}
		if (cellptr->Land_Type() != Class->MovementRestrictedTo && cellptr->Land_Type() != LAND_TUNNEL) {
			if (cellptr->Overlay < OVERLAY_RAILWAY_BRIDGE1 || cellptr->Overlay > OVERLAY_RAILWAY_BRIDGE2 || cell_height == cellptr->Height) {
				return(true);
			}
		}
	}
	return(false);
}


bool UnitClass::Overlay_Blocks_Entry(CellClass const * cellptr, MoveType & retval) const
{
	/*
	**	Certain vehicles can drive over walls. Check for this case and
	**	and return the appropriate flag. Other units treat walls as impassable.
	*/
	if (cellptr->Overlay != OVERLAY_NONE) {
		OverlayTypeClass const * optr = OverlayTypes[cellptr->Overlay];

		if (optr->IsCrate && !House->Is_Human_Player() && Session.Type == GAME_NORMAL) {
			return(true);
		}

		if (optr->IsWall) {

			/*
			**	If the blocking wall is crushable (and not owned by this player or one of this players
			**	allies, then record that it is crushable and let the normal logic take over. The end
			**	result should cause this unit to consider the cell passable.
			*/
			// A CrusherAll vehicle takes any wall as a crusher takes a crushable one (UnitClass::CanReach, 0x73F42E).
			if ((optr->IsCrushable && (Class->IsCrusher || Has_Ability(ABILITY_CRUSHER))) || Class->MZone == MZONE_CRUSHER_ALL) {
				if (House->Is_Ally(cellptr->Owner)) {
					if (retval < MOVE_FRIENDLY_DESTROYABLE) retval = MOVE_FRIENDLY_DESTROYABLE;
				}
			} else {
				if (Is_Weapon_Equipped()) {
					WarheadTypeClass const * whead = Weapon_For_Wall(*this, *optr, PrimaryWeapon)->WarheadPtr;

					if (whead->IsWallDestroyer || (whead->IsWoodDestroyer && optr->Armor == ARMOR_WOOD)) {
						if (House->Is_Ally(cellptr->Owner)) {
							if (retval < MOVE_FRIENDLY_DESTROYABLE) retval = MOVE_FRIENDLY_DESTROYABLE;
						} else {
							if (retval < MOVE_DESTROYABLE) retval = MOVE_DESTROYABLE;
						}
					} else {
						return(true);
					}
				} else {
					return(true);
				}
			}
		}
	}
	return(false);
}


std::optional<MoveType> UnitClass::Building_Occupant_Verdict(ObjectClass * obj, CellClass const * cellptr, FacingType dir, MoveType & retval, bool & skip) const
{
	BuildingClass * bptr = (BuildingClass *)obj;

	if (bptr->Class->IsGate) {
		if (!bptr->Is_Gate_Open()) {
			if (bptr->House->Is_Ally(House)) {
				if (retval < MOVE_CLOSED_GATE) retval = MOVE_CLOSED_GATE;
			} else {
				if (!Is_Weapon_Equipped()) {
					return(MOVE_NO);
				}
				if (retval < MOVE_DESTROYABLE) retval = MOVE_DESTROYABLE;
			}
		}
		skip = true;
		return(std::nullopt);
	}

	// The cells outside the NumberImpassableRows of a service depot or bunker do not stop a vehicle (UnitClass::CanReach, 0x73F0A0).
	if ((bptr->Class->IsCanUnitRepair || bptr->Class->IsBunker) && !bptr->Blocks_Cell(cellptr)) {
		skip = true;
		return(std::nullopt);
	}

	/*
	 * A unit entering a UnitAbsorb structure drives over its blocked cells, as the ENTER check of
	 * UnitClass::CanReach (0x73F0A0, type flag 0x16AE) allows. A repair bay keeps its blocked columns closed
	 * to it and is entered from the cells beside them.
	 */
	if (dir != FACING_NONE && bptr->Class->Absorbs_Units() && Mission == MISSION_ENTER && obj == NavCom) {
		skip = true;
		return(std::nullopt);
	}

	/*
	 * Various special-purpose buildings do not block movement.
	 */
	if (bptr->Class->IsInvisibleInGame || bptr->Class->IsPassable) {
		skip = true;
		return(std::nullopt);
	}
	if (bptr->Class->IsLimpetMine) {
		skip = true;
		return(std::nullopt);
	}
	if (std::optional<MoveType> fence = Fence_Wall_Verdict(bptr, skip); fence || skip) {
		return(fence);
	}

	/*
	 * The bib of a refinery or weeder is a legal destination for a
	 * harvester whose house is mutually allied and that is heading for the dock.
	 */
	if (bptr->Class->IsBibbed) {
		// Ares closes the bib of a war factory or refinery to enemies, whose parked vehicle would hold up its owner.
		bool const closed = Are_Ares_Rules() && (bptr->Class->IsWeaponsFactory || bptr->Class->IsRefinery) && !bptr->House->Is_Ally(House);
		if (!closed && Map[Adjacent_Cell(cellptr->CellID, FACING_E)].Cell_Building() != bptr) {
			skip = true;
			return(std::nullopt);
		}
		if (Class->IsToHarvest && bptr->Class->IsRefinery &&
			House->Is_Ally(bptr->House) && bptr->House->Is_Ally(House)) {
			Cell bcell = bptr->PositionCell;
			if (cellptr->CellID == bcell + Cell(2, 1)) {
				skip = true;
				return(std::nullopt);
			}
		}
		if (Class->IsToVeinHarvest && bptr->Class->IsWeeder &&
			House->Is_Ally(bptr->House) && bptr->House->Is_Ally(House)) {
			Cell bcell = bptr->PositionCell;
			if (cellptr->CellID == bcell + Cell(2, 1)) {
				skip = true;
				return(std::nullopt);
			}
		}
	}
	return(std::nullopt);
}


std::optional<MoveType> UnitClass::Occupant_Verdict(ObjectClass * obj, MoveType & retval, bool & crushable) const
{
	// A terrain object that has IsPassable (Phobos) is no obstacle.
	if (Terrain_Is_Passable(obj)) {
		return(std::nullopt);
	}

	/*
	**	Special check to allow entry into the sea transport this vehicle
	**	is trying to enter.
	*/
	if (Mission == MISSION_ENTER && obj == NavCom && obj->RTTI == RTTI_UNIT) {
		return(MOVE_OK);
	}

	/*
	**	Guard area should not allow the guarding unit to enter the cell with the
	**	guarded unit.
	*/
	if (Mission == MISSION_GUARD_AREA && ArchiveTarget == obj) {
		return(MOVE_NO);
	}

	FootClass *foot = obj->As_FootClass();

	bool is_moving = foot != NULL &&
			(foot->NavCom || foot->PrimaryFacing.Is_Rotating() || foot->Locomotion->Is_Moving());

	if (House->Is_Ally(obj)) {
		if (is_moving) {
			int face = PrimaryFacing.Current().As_Dir8();
			DirType d = ((FootClass const *)obj)->PrimaryFacing.Current().Right_180();
			int techface = d.As_Dir8();
			if (face == techface && Distance(((ObjectClass *)obj)->Center_Coord()) <= 2 * CELL_LEPTON - 1 && ::Direction(PositionCoord, ((ObjectClass *)obj)->PositionCoord).As_Dir8() == face) {
				return(MOVE_NO);
			}
			if ((foot->IsOccupyingCell && foot->RTTI != RTTI_INFANTRY) || foot->Locomotion->Will_Jump_Tracks()) {
				if (retval < MOVE_MOVING_BLOCK) retval = MOVE_MOVING_BLOCK;
			}
		} else {

			/*
			 * An allied object that is not moving blocks the cell outright
			 * if it is a building; otherwise it only temporarily blocks
			 * the cell.
			 */
			if (obj->RTTI == RTTI_BUILDING) return(MOVE_NO);

			if (!Class->IsJellyfish) {
				if (retval < MOVE_TEMP) retval = MOVE_TEMP;
			}
		}
	} else {

		/*
		**	Cloaked enemy objects are not considered if this is a Find_Path()
		**	call.
		*/
		TechnoClass * tech = Dynamic_Cast<TechnoClass *>(obj);
		if (tech == NULL || tech->Cloak != CLOAKED) {

			/*
			**	If this unit can crush infantry, and there is an enemy infantry in the
			**	cell, don't consider the cell impassible. This is true even if the unit
			**	doesn't contain a legitimate weapon.
			*/
			bool crusher = Class->IsCrusher || Has_Ability(ABILITY_CRUSHER);
			if (!crusher || !Can_Crush(obj)) {

				/*
				 * Any non-allied blockage is considered impassable if the unit
				 * is not equipped with a weapon (unless it is a train).
				 */
				if (PrimaryWeapon == NULL && !Class->IsTrain) return(MOVE_NO);

				/*
				**	Some kinds of terrain are considered destroyable if the unit is equipped
				**	with the weapon that can destroy it. Otherwise, the terrain is considered
				**	impassable.
				*/
				RTTIType rtti = obj->RTTI;
				switch (rtti) {
					case RTTI_TERRAIN: {

						WeaponTypeClass const * weapon = Class->Get_Weapon(What_Weapon_Should_I_Use(obj))->Weapon;
						if (weapon != NULL && weapon->WarheadPtr != NULL &&
							weapon->WarheadPtr->IsWoodDestroyer) {

							if (retval < MOVE_DESTROYABLE) retval = MOVE_DESTROYABLE;
						} else {
							return(MOVE_NO);
						}
						break;
					}

					case RTTI_BUILDING: {

						if (((BuildingClass *)obj)->Class->IsBridgeRepairHut) {
							return(MOVE_NO);
						}
						if (retval < MOVE_DESTROYABLE) retval = MOVE_DESTROYABLE;
						break;
					}

					default:
						if (retval < MOVE_DESTROYABLE) retval = MOVE_DESTROYABLE;
						break;
				}
			} else {
				if (!House->Is_Ally(obj)) crushable = true;
			}
		} else {
			if (retval < MOVE_CLOAK) retval = MOVE_CLOAK;
		}
	}
	return(std::nullopt);
}


/***********************************************************************************************
 * UnitClass::What_Action -- Determines what action would occur if clicked on object.          *
 *                                                                                             *
 *    Use this function to determine what action would likely occur if the specified object    *
 *    were clicked on while this unit was selected as current. This function controls, not     *
 *    only the action to perform, but indirectly controls the cursor shape to use as well.     *
 *                                                                                             *
 * INPUT:   object   -- The object that to check for against "this" object.                    *
 *                                                                                             *
 * OUTPUT:  Returns with the default action to perform. If no clear action can be determined,  *
 *          then ACTION_NONE is returned.                                                      *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   01/11/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
ActionType UnitClass::What_Action(ObjectClass const * object, bool disallow_force) const
{
	ActionType action = BASECLASS::What_Action(object, disallow_force);

	// A Shift-click toggles the selection of any own object, a transport included (UnitClass::MouseOverObject, 0x73FD50).
	if (action == ACTION_TOGGLE_SELECT) {
		return(action);
	}

	/*
	**	If the unit doesn't have a weapon, but can crush the object, then consider
	**	the object as a movable location.
	*/
	if (action == ACTION_ATTACK && !Can_Player_Fire()) {
		if ((Class->IsCrusher || Has_Ability(ABILITY_CRUSHER)) && (object->Class_Of()->IsCrushable || (object->Is_Techno() && Is_Omni_Crushable(static_cast<TechnoClass const *>(object))))) {
			action = ACTION_MOVE;
		} else {
			action = ACTION_SELECT;
		}
	}

	/*
	**	Don't allow special deploy action unless there is something to deploy.
	*/
	if (action == ACTION_SELF) {
		if (Class->DeploysInto != NULL) {

			Cell cell = Center_Coord().As_Cell();
			if (Rule->BuildConst.Is_In_List(Class->DeploysInto) || Rule->BuildWeapons.Is_In_List(Class->DeploysInto)) {
				cell = Adjacent_Cell(cell, FACING_NW);
			}

			/*
			**	The MCV will get the no-deploy cursor if it couldn't
			**	deploy at its current location.
			*/
			((UnitClass &)(*this)).Mark(MARK_UP);
			Locomotion->Mark_All_Occupation_Bits(MARK_UP);
			if (!Class->DeploysInto->Legal_Placement(cell)) {
				action = ACTION_NO_DEPLOY;
			}
			Locomotion->Mark_All_Occupation_Bits(MARK_DOWN);
			((UnitClass &)(*this)).Mark(MARK_DOWN);
		} else {

			/*
			**	All other units can "deploy" their passengers if they in-fact have
			**	passengers and are a transport vehicle. Otherwise, they cannot
			**	perform any self action.
			*/
			if (Is_Bunkered()) {
				// The deploy order takes the vehicle out of its tank bunker (UnitClass::MouseOverObject, 0x73FD50).
				action = ACTION_SELF;
			} else if (Class->Max_Passengers() > 0 && !Skips_Passenger_Unload()) {
				if (Class->IsNoManualUnload) {
					// A NoManualUnload transport shows no deploy cursor and cannot be told to unload (Ares).
					action = ACTION_SELECT;
				} else if (Cargo.How_Many() == 0) {
					action = ACTION_NO_DEPLOY;
				} else {
					bool can_deploy = false;
					if (IsOnBridge) {
						can_deploy = true;
					} else {
						CellClass * cellptr = &Map[(Coord const &)PositionCoord];
						ObjectClass * object = Cargo.Attached_Object();
						if (object == NULL || Ground[cellptr->Land_Type()].Cost[object->TClass->Speed] >= 0.01) {
							can_deploy = true;
						}
					}
					if (!can_deploy) {
						action = ACTION_NO_DEPLOY;
					}
				}
			} else {
				if (Class->IsMobileEMP) {
					if (Charge < Class->MaxCharge) {
						action = ACTION_NO_DEPLOY;
					}
				} else if (!Class->IsSimpleDeployer && !Class->IsDeployFire) {
					// UnitClass::MouseOverObject (0x73FD50) offers the self action to a DeployFire=yes vehicle.
					action = ACTION_NONE;
				}
			}
		}
	}

	if (action == ACTION_SELF && !Can_Deploy_Now()) {
		action = ACTION_NO_DEPLOY;
	}

	// A Bunkerable vehicle may enter its owner's empty bunker.
	BuildingClass const * bunker = object != NULL && object->RTTI == RTTI_BUILDING ? (BuildingClass const *)object : NULL;
	if (bunker != NULL && bunker->Class->IsBunker && House->Is_Ally(bunker) && House->Is_Player_Control() && BunkerLinkedItem != bunker) {
		action = bunker->Can_Bunker(this) ? ACTION_ENTER : ACTION_NO_ENTER;
	}

	TechnoClass const * techno = Dynamic_Cast<TechnoClass const *>((AbstractClass const *)object);

	/*
	**	Special return to friendly refinery action.
	*/
	if (House->Is_Player_Control() && techno != NULL && techno->House->Is_Ally(this) && House->Is_Ally(techno->House)) {
		if (object->RTTI == RTTI_BUILDING && ((UnitClass *)this)->Transmit_Message(RADIO_CAN_LOAD, (TechnoClass*)object) == RADIO_ROGER) {
			// An aircraft never enters a structure by the ground cursor (UnitClass::MouseOverObject, 0x73FD50).
			action = TClass->MZone == MZONE_FLYER ? ACTION_NO_ENTER : ACTION_ENTER;
		}
	}

	/*
	**	Special return to friendly repair factory action.
	*/
	if (House->Is_Player_Control() && action == ACTION_SELECT && object->RTTI == RTTI_BUILDING) {
		BuildingClass * building = (BuildingClass *)object;
		if (building != NULL && building->House->Is_Ally(this) && House->Is_Ally(building->House)) {
			if (building->Class->IsCanUnitRepair && ((UnitClass *)this)->Transmit_Message(RADIO_CAN_LOAD, building) == RADIO_ROGER && !building->In_Radio_Contact() && !building->Cargo.Is_Something_Attached()) {
				action = ACTION_MOVE;
			}
		}
	}

	// A repairing vehicle that can deploy keeps its deploy verdict over itself.
	bool deploying = object == this && (action == ACTION_SELF || action == ACTION_NO_DEPLOY);

	// Force-move outranks a healing vehicle's offer over a transport, as it does a healing soldier's (Ares).
	bool const boarding = Are_Ares_Rules() && !disallow_force && House->Is_Ally(object) && Boards_Instead_Of_Healing(object);

	if (Combat_Damage() < 0 && House->Is_Player_Control() && !boarding) {
		if (House->Is_Ally(object)) {
			if (Can_Heal(object) && object != this && object->Not_Underground()) {
				if ( object->RTTI != RTTI_AIRCRAFT || Map[object->Center_Coord()].Cell_Building() == NULL) {
					if (object->HealthRatio < Rule->ConditionGreen) {
						action = object->RTTI == RTTI_INFANTRY ? ACTION_HEAL : ACTION_GREPAIR;
					}
				}
			} else if ( object->RTTI != RTTI_BUILDING && !deploying ) {
				action = ACTION_SELECT;
			}
		} else if (!deploying) {
			// Nothing it can do there, which ends as the no-move cursor (UnitClass::MouseOverObject, 0x73FD50).
			action = ACTION_NONE;
		}
	}

	/*
	**	Check to see if it can enter a transporter.
	*/
	if (action != ACTION_NO_ENTER && action != ACTION_ATTACK &&
		action != ACTION_GREPAIR && action != ACTION_GUARD_AREA) {

		action = Transport_Enter_Action(object, action);
	}

	if (action == ACTION_ATTACK) {
		if (!Is_Weapon_Equipped()) {
			action = ACTION_ATTACK_SUPPORT;
		}
	}

	/*
	**	If it doesn't know what to do with the object, then just
	**	say it can't move there.
	*/
	if (action == ACTION_NONE && House->Is_Player_Control()) {
		action = ACTION_NOMOVE;
	}

	if (action == ACTION_ATTACK && !Can_Attack_Now()) {
		action = ACTION_NONE;
	}

	return(Refuse_Immune_Target(*object, action));
}


/***********************************************************************************************
 * UnitClass::What_Action -- Determines action to perform on specified cell.                   *
 *                                                                                             *
 *    This routine will determine what action to perform if the mouse were clicked over the    *
 *    cell specified. At the unit level, only the harvester is checked for. The lower          *
 *    classes determine the regular action response.                                           *
 *                                                                                             *
 * INPUT:   cell  -- The cell that the mouse might be clicked on.                              *
 *                                                                                             *
 * OUTPUT:  Returns with the action type that this unit will perform if the mouse were         *
 *          clicked of the cell specified.                                                     *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/21/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
ActionType UnitClass::What_Action(Cell const & cell, bool check_fog, bool disallow_force) const
{
	if (!House->Is_Player_Control()) {
		return(ACTION_NONE);
	}

	CellClass * cellptr = &Map[cell];

	ActionType action = BASECLASS::What_Action(cell, check_fog, disallow_force);

	if (Combat_Damage() < 0 && House->Is_Player_Control() && action == ACTION_ATTACK) {
		action = ACTION_ATTACK_SUPPORT;
	}

	OverlayType overlay = OVERLAY_NONE;
	if (check_fog && Scen->Special.IsFogOfWar && cellptr->FoggedObjects != NULL) {
		for (int i = 0; i < cellptr->FoggedObjects->Count(); i++) {
			FoggedObjectClass * fogged = (*cellptr->FoggedObjects)[i];
			if (fogged->CanDraw && fogged->RTTI == RTTI_OVERLAY) {
				overlay = fogged->Overlay;
			}
		}
	}

	Coord coord = cell;
	coord.Z = Map.Get_Height_GL(coord);
	if (Map[coord].IsUnderBridge) {
		coord.Z += BRIDGE_LEPTON_HEIGHT;
	}

	if (!Map.Is_Shrouded(coord)) {
		if (action == ACTION_MOVE) {
			if ((cellptr->Land_Type() == LAND_TIBERIUM || overlay != OVERLAY_NONE && OverlayTypes[overlay]->IsTiberium && check_fog) && (Class->IsToHarvest || Class->Is_Gathering_Refinery())) {
				return(ACTION_HARVEST);
			}
			if ((cellptr->Land_Type() == LAND_WEEDS || overlay == OVERLAY_VEINS && cellptr->OverlayData >= OVERLAYDATA_FIRST_SOLID_VEIN && check_fog) && Class->IsToVeinHarvest) {
				return(ACTION_HARVEST);
			}
		}
	}

	if (action == ACTION_MOVE) {
		if (Map[cell].Has_Tunnel()) {
			if (Map[cell].Can_Enter_Tunnel((FootClass *)this)) {
				return(ACTION_ENTER_TUNNEL);
			}
			return(ACTION_NO_ENTER_TUNNEL);
		}
	} else {
		if (action == ACTION_ATTACK && !Can_Attack_Now()) {
			action = ACTION_NONE;
		}
	}

	return(action);
}


/// <summary>
/// Whether a player's teleporting harvester on guard takes up harvesting by itself (UnitClass::Mission_Guard, 0x740810):
/// next to a refinery of its owner, or while it still moves with a full load.
/// </summary>
bool UnitClass::Resumes_Teleport_Mining(void) const
{
	for (FacingType face = FACING_FIRST; face < FACING_COUNT; face++) {
		BuildingClass const * building = Get_Cell_Ptr()->Adjacent_Cell(face).Cell_Building();
		if (building != NULL && building->Class->IsRefinery && building->House == House) {
			return(true);
		}
	}
	return(Tiberium_Load() == 1 && Locomotion->Is_Moving());
}


/***********************************************************************************************
 * UnitClass::Mission_Guard -- Special guard mission override processor.                       *
 *                                                                                             *
 *    Handles the guard mission for the unit. If the IQ is high enough and the unit is         *
 *    a harvester, it will begin to harvest automatically. An MCV might autodeploy.            *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns the time delay before this command is executed again.                      *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/08/1995 JLB : Created.                                                                 *
 *   05/08/1995 JLB : Fixes gunboat problems.                                                  *
 *=============================================================================================*/
int UnitClass::Do_MISSION_GUARD(void)
{
	if (SlaveManager && SlaveManager->Should_Wake_Up()) {
		SlaveManager->Wake_Up();
	}

	if (Class->IsToHarvest || Class->IsToVeinHarvest) {
		if (House->Is_Human_Player() && Class->IsTeleporter && Resumes_Teleport_Mining()) {
			Assign_Mission(MISSION_HARVEST);
			return(1);
		}
	}

	bool needs_dock = true;
	if (/*House->IsBaseBuilding &&*/ !House->Is_Human_Player() && (Class->IsToHarvest || Class->IsToVeinHarvest)) {
		for (int i = 0; i < Class->Dock.Count(); i++) {
			if (House->BQuantity.Value(Class->Dock[i]->HeapID) > 0) {
				needs_dock = false;
				break;
			}
		}
	}

	if (needs_dock || (Class->IsToHarvest && House->IsTiberiumShort)) {
		// AIAutoDeployMCV=no (Phobos) leaves the vehicle folded while the house has a yard.
		bool const is_wanted = Rule->PhobosKeys.IsAIAutoDeployMCV || House->ConYards.Count() == 0;
		if (Rule->BuildConst.Is_In_List(Class->DeploysInto) && House->IsBaseBuilding && !House->Is_Human_Player() && is_wanted) {
			Assign_Mission(MISSION_UNLOAD);
			return(Current_Mission_Control().Normal_Delay() + Random_Pick(0, 2));
		}
		if (Class->IsToVeinHarvest && IsDroppedFromTeam) {
			IsDroppedFromTeam = false;
			Assign_Mission(MISSION_HARVEST);
		}
	} else {
		Assign_Mission(MISSION_HARVEST);
		return(1);
//		return(Current_Mission_Control().Normal_Delay() + Random_Pick(0, 2));
	}
	return(BASECLASS::Do_MISSION_GUARD());
}


/***********************************************************************************************
 * UnitClass::Mission_Move -- Handles special move mission overrides.                          *
 *                                                                                             *
 *    This routine intercepts the normal move mission and if a gunboat is being processed,     *
 *    changes its mission to hunt. This is an attempt to keep the gunboat on the hunt mission  *
 *    regardless of what the player did.                                                       *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns the number of ticks before this routine should be called again.            *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/09/1995 JLB : Created.                                                                 *
 *   09/28/1995 JLB : Harvester stick in guard mode if no more refineries.                     *
 *=============================================================================================*/
int UnitClass::Do_MISSION_MOVE(void)
{
	IsHarvesting = false;

	/*
	**	Always make sure that that transport door is closed if the vehicle is moving.
	*/
	if (!Door.Is_Door_Closed()) {
		APC_Close_Door();
	}

	return(BASECLASS::Do_MISSION_MOVE());
}


/// <summary>
/// Handles the patrol mission for a vehicle.
/// This routine sees the transport door shut before handing the mission over to the
/// normal foot object patrol logic.
/// </summary>
/// <returns>The delay in game frames before this mission should be processed again.</returns>
int UnitClass::Do_MISSION_PATROL(void)
{
	IsHarvesting = false;

	/*
	**	Always make sure that that transport door is closed if the vehicle is moving.
	*/
	if (!Door.Is_Door_Closed()) {
		APC_Close_Door();
	}

	return(BASECLASS::Do_MISSION_PATROL());
}

/***********************************************************************************************
 * UnitClass::Desired_Load_Dir -- Determines the best cell and facing for loading.             *
 *                                                                                             *
 *    This routine examines the unit and adjacent cells in order to find the best facing       *
 *    for the transport and best staging cell for the potential passengers. This location is   *
 *    modified by adjacent cell passability and direction of the potential passenger.          *
 *                                                                                             *
 * INPUT:   passenger   -- Pointer to the potential passenger.                                 *
 *                                                                                             *
 *          moveto      -- Reference to the cell number that specifies where the potential     *
 *                         passenger should move to first.                                     *
 *                                                                                             *
 * OUTPUT:  Returns with the direction the transport should face before opening the transport  *
 *          door.                                                                              *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/23/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
FacingType UnitClass::Desired_Load_Dir(ObjectClass * passenger, Cell & moveto) const
{
	/*
	**	Determine the ideal facing that provides the least resistance. This would be the direction
	**	of the potential passenger or the current transport facing if it is going to unload.
	*/
	FacingType face = FACING_N;
	FacingType faceto;
	if (passenger != NULL) {
		faceto = (FacingType)Direction(passenger).As_Dir256();
	} else {
		faceto = (FacingType)(PrimaryFacing.Current().Right_180()).As_Dir256();
	}
	int desired = (int)(signed char)faceto;

	/*
	**	Sweep through the adjacent cells in order to find the best candidate.
	*/
	FacingType bestdir = FACING_N;
	int bestval = -1;
	for (; face < FACING_COUNT; face++) {
		int value = 0;
		Cell cellnum = Adjacent_Cell(PositionCell, face);

		/*
		**	Base the initial value of the potential cell according to whether the passenger is
		**	allowed to enter the cell. If it can't, then give such a negative value to the
		**	cell so that it is prevented from ever choosing that cell for load/unload.
		*/
		if (passenger != NULL) {
			value = (passenger->Can_Enter_Cell(&Map[cellnum], face, Get_Cell_Height()) == MOVE_OK || passenger->PositionCell == cellnum) ? 128 : -128;
		} else {
			CellClass * cell = &Map[Cell(cellnum)];
			if (Ground[cell->Land_Type()].Cost[Unload_Speed()] == 0 || cell->Flag.Occupy.Building || cell->Flag.Occupy.Vehicle || cell->Flag.Occupy.Monolith || (cell->Flag.Composite & 0x01F) == 0x01F) {
				value = -128;
			} else {
				if (cell->Cell_Techno() && !House->Is_Ally(cell->Cell_Techno())) {
					value = -128;
				} else {
					value = 128;
				}
			}
		}

		/*
		**	Give more weight to the cells that require the least rotation of the transport or the
		**	least roundabout movement for the potential passenger.
		*/
		value -= (int)abs((int)(signed char)DirType(face).As_Dir256() - desired);
		if (face == FACING_S) {
			value -= 100;
		}
//		if (face == FACING_SW || face == FACING_SE) value += 64;

		/*
		**	If the value for the potential cell is greater than the last recorded potential
		**	value, then record this cell as the best candidate.
		*/
		if (bestval == -1 || value > bestval) {
			bestval = value;
			bestdir = face;
		}
	}

	/*
	**	If a suitable direction was found, then return with the direction value.
	*/
	FacingType facing = FACING_S;
	moveto = CELL_NONE;
	if (bestval > 0) {
		moveto = Adjacent_Cell(PositionCell, bestdir);
		facing = (FacingType)Harvester_Load_List[bestdir];
	}

	if (Class->IsTrain) {
		facing = PrimaryFacing.Current().As_Dir8();
	}

	return(facing);
}


/***********************************************************************************************
 * UnitClass::Flag_Attach -- Attaches a house flag to this unit.                               *
 *                                                                                             *
 *    This routine will attach a house flag to this unit.                                      *
 *                                                                                             *
 * INPUT:   house -- The house that is having its flag attached to it.                         *
 *                                                                                             *
 * OUTPUT:  Was the house flag successfully attached to this unit?                             *
 *                                                                                             *
 * WARNINGS:   A unit can only carry one flag at a time. This might be a reason for failure    *
 *             of this routine.                                                                *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/23/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
bool UnitClass::Flag_Attach(HousesType house)
{
	if (house != HOUSE_NONE && Flagged == HOUSE_NONE) {
		Flagged = house;
		Mark(MARK_CHANGE);
		return(true);
	}
	return(false);
}


/***********************************************************************************************
 * UnitClass::Flag_Remove -- Removes the house flag from this unit.                            *
 *                                                                                             *
 *    This routine will remove the house flag that is attached to this unit.                   *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Was the flag successfully removed?                                                 *
 *                                                                                             *
 * WARNINGS:   This routine doesn't put the flag into a new location. That operation must      *
 *             be performed or else the house flag will cease to exist.                        *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/23/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
bool UnitClass::Flag_Remove(void)
{
	if (Flagged != HOUSE_NONE) {
		Flagged = HOUSE_NONE;
		Mark(MARK_CHANGE);
		return(true);
	}
	return(false);
}


/***********************************************************************************************
 * UnitClass::Pip_Count -- Fetches the number of pips to display on unit.                      *
 *                                                                                             *
 *    This routine is used to fetch the number of "fullness" pips to display on the unit.      *
 *    This will either be the number of passengers or the percentage full (in 1/5ths) of       *
 *    a harvester.                                                                             *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns with the number of pips to draw on this unit.                              *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/25/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
int UnitClass::Pip_Count(void) const
{
	switch (Class->PipScale) {
		case PIPSCALE_TIBERIUM:
			return((int)(Storage.Get_Total_Amount() / (double)Class->Capacity * Class->Max_Pips() + 0.5));

		case PIPSCALE_CHARGE:
			return((int)((Charge / (double)Class->MaxCharge) * Class->Max_Pips() + 0.5));

		default:
			return(BASECLASS::Pip_Count());
	}
}


/***********************************************************************************************
 * UnitClass::APC_Close_Door -- Closes an APC door.                                            *
 *                                                                                             *
 *    This routine will initiate closing of the APC door.                                      *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/25/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
void UnitClass::APC_Close_Door(void)
{
	Door.Close_Door(Class->DeployTime);
}


/***********************************************************************************************
 * UnitClass::APC_Open_Door -- Opens an APC door.                                              *
 *                                                                                             *
 *    This routine will initiate opening of the APC door.                                      *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/25/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
void UnitClass::APC_Open_Door(void)
{
	if (!Locomotion->Is_Moving() && !IsRotating) {
		Door.Open_Door(Class->DeployTime);
	}
}


/***********************************************************************************************
 * UnitClass::Crew_Type -- Fetches the kind of crew that this object produces.                 *
 *                                                                                             *
 *    When a unit is destroyed, a crew member might be generated. This routine will return     *
 *    with the infantry type to produce for this unit. This routine will be called for every   *
 *    survivor that is generated.                                                              *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns with a suggested infantry type to generate as a survivor from this unit.   *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   08/13/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
InfantryTypeClass const * UnitClass::Crew_Type(void) const
{
	return(BASECLASS::Crew_Type());
}


/***********************************************************************************************
 * UnitClass::Mission_Repair -- Handles finding and proceeding on a repair mission.            *
 *                                                                                             *
 *    This mission handler will look for a repair facility. If one is found then contact       *
 *    is established and then the normal Mission_Enter logic is performed. The repair facility *
 *    will take over the actual repair coordination process.                                   *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns the number of game frames to delay before calling this routine again.      *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   10/02/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
int UnitClass::Do_MISSION_REPAIR(void)
{
	// Only the unit's own depots; gamemd's FootClass::FindCloserDockBuilding (0x4DEE80) walks Owner->Buildings.
	BuildingClass * nearest = Find_Docking_Bay(Rule->RepairBay, false, true);

	IsHarvesting = false;

	// With no free depot, a busy one this unit could reach sends it idle (gamemd 0x740EF0); with none at all it keeps polling.
	if (nearest == NULL) {
		if (Find_Docking_Bay(Rule->RepairBay, false, false) != NULL) {
			Enter_Idle_Mode();
		}
	} else {

		/*
		**	Try to establish radio contact with the repair facility. If contact
		**	was established, then proceed with normal enter mission, which handles
		**	the repair process.
		*/
		if (Transmit_Message(RADIO_HELLO, nearest) == RADIO_ROGER) {
			Assign_Mission(MISSION_ENTER);
			return(1);
		}
	}

	/*
	**	If no action could be performed at this time, then wait
	**	around for a bit before trying again.
	*/
	return(Current_Mission_Control().Normal_Delay());
}


/***********************************************************************************************
 * UnitClass::Fire_Direction -- Determines the direction of firing.                            *
 *                                                                                             *
 *    This routine will return with the facing that a projectile will travel if it was         *
 *    fired at this instant. The facing should match the turret facing for those units         *
 *    equipped with a turret. If the unit doesn't have a turret, then it will be the facing    *
 *    of the body.                                                                             *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns with the default firing direction for a projectile.                        *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/25/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
DirType UnitClass::Fire_Direction(void) const
{
	if (Class->IsTurretEquipped) {
		return(SecondaryFacing.Current());
	}

	return(BASECLASS::Fire_Direction());
}


/***********************************************************************************************
 * UnitClass::Can_Fire -- Determines if turret can fire upon target.                           *
 *                                                                                             *
 *    This routine determines if the turret can fire upon the target                           *
 *    specified.                                                                               *
 *                                                                                             *
 * INPUT:   target   -- The target to fire upon.                                               *
 *                                                                                             *
 *          which    -- Which weapon to use to determine legality to fire. 0=primary,          *
 *                      1=secondary.                                                           *
 *                                                                                             *
 * OUTPUT:  Returns the fire status type that indicates if firing is allowed and if not, why.  *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   04/26/1994 JLB : Created.                                                                 *
 *   06/01/1994 JLB : Returns reason why it can't fire.                                        *
 *=============================================================================================*/
FireErrorType UnitClass::Can_Fire(AbstractClass * target, int which) const
{
	// A wreck in its death animation cannot fire (UnitClass::GetFireError, 0x740FD0, error 6).
	if (DeathCounter >= 0) {
		return(FIRE_CANT);
	}

	// A unit with a missile still leaving it is busy for every weapon (UnitClass::GetFireError, 0x740FD0, error 10).
	if (SpawnManager && SpawnManager->Launching_Count() > 0) {
		return(FIRE_BUSY);
	}

	// A DirectRocker-linked unit cannot fire, as UnitClass::GetFireError (0x740FD0) returns error 5 for it.
	if (DirectRockerLinkedUnit != NULL) {
		return(FIRE_ILLEGAL);
	}

	FireErrorType	fire = BASECLASS::Can_Fire(target, which);

	if (fire == FIRE_OK || fire == FIRE_FACING) {
		bool buildable = Map[(Coord const &)PositionCoord].Can_Build_Here();
		if (Class->IsDeployToFire && Deploy_To_Fire() && !buildable) {
			return(FIRE_MUST_DEPLOY);
		}
	}

	if (fire == FIRE_OK) {
		// A unit whose exit link was refused is tethered with no contact (see BuildingClass::KickOutUnit, 0x443C60).
		if (IsTethered && Contact_With_Whom() != NULL && Contact_With_Whom()->RTTI == RTTI_BUILDING) {
			return(FIRE_CANT);
		}

		WeaponTypeClass const * weapon = Get_Class_Weapon_Data(which)->Weapon;

		if (Combat_Damage() < 0) {
			TechnoClass const * techno = Dynamic_Cast<TechnoClass const *>((AbstractClass const *)target);
			if (!Can_Heal(techno) || techno->HealthRatio >= Rule->ConditionGreen) {
				return(FIRE_ILLEGAL);
			}
		}

		/*
		**	If this unit cannot fire while moving, then bail.
		*/
		if (!Class->Fires_While_Moving() && NavCom != NULL) {
			return(FIRE_MOVING);
		}

		// A weapon with FireWhileMoving=no waits for the unit to stop, unless the unit is a BalloonHover type.
		if (!weapon->IsFireWhileMoving && !Class->IsBalloonHover && NavCom != NULL) {
			return(FIRE_MOVING);
		}

		if ((weapon->UseSparkParticles || weapon->UseFireParticles) && NavCom != NULL) {
			return(FIRE_MOVING);
		}

		// A vehicle with a temporal weapon stops to fire (UnitClass::GetFireError, 0x740FD0).
		if (TemporalImUsing && NavCom != NULL) {
			return(FIRE_MOVING);
		}

		/*
		**	If the turret is rotating and the projectile isn't a homing type, then
		**	firing must be delayed until the rotation stops.
		*/
		if (!IsFiring && IsRotating && weapon->Bullet->ROT == 0) {
			return(FIRE_ROTATING);
		}

		// An OmniFire weapon fires in any direction (UnitClass::GetFireError, 0x740FD0).
		if (!weapon->IsOmniFire && !Class->IsLargeVisceroid && !Class->IsSmallVisceroid && !Class->IsJellyfish) {
			DirType turret;
			/*
			**	Determine if the turret facing isn't too far off of facing the target.
			*/
			if (Class->IsTurretEquipped) {
				turret = SecondaryFacing.Current();
			} else {
				turret = PrimaryFacing.Current();
			}
			DirType rot = (weapon->Bullet->ROT ? DIR_STEP_16 : DIR_STEP_32);
			if (rot < (turret - Direction(target))) {
				return(FIRE_FACING);
			} else {
				//return(BASECLASS::Can_Fire(target, which));
			}

		}

		FireErrorType locomotion_fire = Locomotion->Can_Fire();
		if (locomotion_fire != FIRE_OK) {
			return(locomotion_fire);
		}
	}
	return(fire);
}


/***********************************************************************************************
 * UnitClass::Fire_At -- Try to fire upon the target specified.                                *
 *                                                                                             *
 *    This routine is the auto-fire logic for the turret. It will check                        *
 *    to see if firing is technically legal given the specified target.                        *
 *    If it is legal to fire, it does so. It is safe to call this routine                      *
 *    every game tick.                                                                         *
 *                                                                                             *
 * INPUT:   target   -- The target to fire upon.                                               *
 *                                                                                             *
 *          which    -- Which weapon to use when firing. 0=primary, 1=secondary.               *
 *                                                                                             *
 * OUTPUT:  bool; Did firing occur?                                                            *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   04/26/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
BulletClass * UnitClass::Fire_At(AbstractClass * target, int which)
{
	BulletClass * bullet = NULL;
	WeaponTypeClass const * weap = Get_Class_Weapon_Data(which)->Weapon;
	if (weap == NULL) return(NULL);

	bool sync = false;
	if (which != 1) {
		int burst = BurstIndex % weap->Burst;
		int frame = burst < 2 ? Class->FiringSyncFrame[burst] : -1;
		sync = FiringSyncDelay != -1 && frame != -1;
	}

	if (Can_Fire(target, which) == FIRE_OK) {
		bullet = BASECLASS::Fire_At(target, which);

		if (bullet != NULL) {

			// Every shot that used rounds restarts the reload timer of a unit short of ammunition (UnitClass::Fire, 0x741340).
			if (Class->MaxAmmo > 0 && Ammo < Class->MaxAmmo && !Class->IsManualReload && Rounds_Per_Shot(weap) != 0) {
				Start_Reloading();
			}

			if (!sync && Class->FiringFrames > 0 && !Is_Fire_Up_Type()) {
				FiringSyncDelay = 2 * Class->FiringFrames - 1;
			}

			if (bullet->Class != NULL && bullet->Class->IsScalable) {
				bullet->Init_Scalable();
			}

			// Firing opens a DisguiseWhenStill vehicle to computer targeting for the weapon's blink time.
			if (Class->IsDisguiseWhenStill) {
				MirageBlinkUntil = Frame + weap->DisguiseFakeBlinkTime;
			}
		}
	}

	return(bullet);
}


/***********************************************************************************************
 * UnitClass::Class_Of -- Fetches a reference to the class type for this object.               *
 *                                                                                             *
 *    This routine will fetch a reference to the TypeClass of this object.                     *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns with reference to the type class of this object.                           *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/29/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
ObjectTypeClass const * UnitClass::Class_Of(void) const
{
	return(Class);
}


/***********************************************************************************************
 * UnitClass::Tiberium_Load -- Determine the Tiberium load as a percentage.                    *
 *                                                                                             *
 *    Use this routine to determine what the Tiberium load is (as a floating point percentage).*
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns with the current "fullness" rating for the object.                         *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   03/17/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
double UnitClass::Tiberium_Load(void) const
{
	if (Class->IsToHarvest) {
		return(Storage.Get_Total_Amount() / (double)Class->Capacity);
	}
	return(0.0);
}


/***********************************************************************************************
 * UnitClass::Approach_Target -- Handles approaching the target in order to attack it.         *
 *                                                                                             *
 *    This routine will check to see if the target is infantry and it can be overrun. It will  *
 *    try to overrun the infantry rather than attack it. This only applies to computer         *
 *    controlled vehicles. If it isn't the infantry overrun case, then it falls into the       *
 *    base class for normal (complex) approach algorithm.                                      *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   03/17/1995 JLB : Created.                                                                 *
 *   07/12/1995 JLB : Flamethrower tanks don't overrun -- their weapon is better.              *
 *=============================================================================================*/
void UnitClass::Approach_Target(void)
{
	/*
	**	Only if there is a legal target should the approach check occur.
	*/
	if (!House->Is_Human_Player() && TarCom != NULL && NavCom == NULL) {

		/*
		**	Special case:
		**	If this is for a unit that can crush infantry, and the target is
		**	infantry, AND the infantry is pretty darn close, then just try
		**	to drive over the infantry instead of firing on it.
		*/
		TechnoClass * target = Dynamic_Cast<TechnoClass *>(TarCom);
		if ((Class->IsCrusher || Has_Ability(ABILITY_CRUSHER)) && Distance(TarCom) < Rule->CrushDistance && target && ((TechnoTypeClass const *)(target->Class_Of()))->IsCrushable && (Class->IsAutoCrush || !House->Is_Human_Player())) {
			Assign_Destination(TarCom);
			return;
		}
	}

	/*
	**	A BalloonHover unit with a vertical weapon flies at its target and never searches for a firing
	**	spot, as UnitClass::ApproachTarget does (0x7414E0).
	*/
	if (Class->IsBalloonHover && TarCom != NULL) {
		WeaponDataStruct const * weapon = Get_Class_Weapon_Data(What_Weapon_Should_I_Use(TarCom));
		if (weapon->Weapon != NULL && weapon->Weapon->Bullet != NULL && weapon->Weapon->Bullet->IsVertical) {
			Assign_Destination(TarCom);
			return;
		}
	}

	/*
	**	An OmniCrusher drives at its target to flatten it, for a human house too (UnitClass::ApproachTarget, 0x7414E0).
	*/
	if (Class->IsOmniCrusher && Class->IsOmniCrusherAggressive && TarCom != NULL && NavCom == NULL && Is_Omni_Crushable(Dynamic_Cast<TechnoClass *>(TarCom))) {
		Assign_Destination(TarCom);
		return;
	}

	/*
	**	In the other cases, uses the more complex "get to just within weapon range"
	**	algorithm.
	*/
	BASECLASS::Approach_Target();
}


/***********************************************************************************************
 * DriveClass::Overrun_Square -- Handles vehicle overrun of a cell.                            *
 *                                                                                             *
 *    This routine is called when a vehicle enters a square or when it is about to enter a     *
 *    square (controlled by parameter). When a vehicle that can crush infantry enters a        *
 *    cell that contains infantry, then the infantry will be destroyed (regardless of          *
 *    affiliation). When a vehicle threatens to overrun a square, all occupying infantry       *
 *    will attempt to get out of the way.                                                      *
 *                                                                                             *
 * INPUT:   cell     -- The cell that is, or soon will be, entered by a vehicle.               *
 *                                                                                             *
 *          threaten -- Don't kill, but just threaten to enter the cell.                       *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   01/19/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
void UnitClass::Overrun_Square(Cell const & cell, bool threaten)
{
	CellClass * cellptr = &Map[cell];
	bool isbridge = false;

	if (cellptr->IsUnderBridge) {
		isbridge = IsOnBridge || (Map[Center_Coord().As_Cell()].Height == (cellptr->Height + BRIDGE_CELL_HEIGHT));
	}

	if (Class->IsCrusher || Has_Ability(ABILITY_CRUSHER)) {
		if (threaten) {

			/*
			**	If the cell contains infantry, then they will panic when a vehicle tries
			**	drive over them. Have the infantry run away instead.
			*/
			if (isbridge) {

				/*
				**	Scattering is controlled by the game difficulty level.
				*/
				if (cellptr->BridgeFlag.Composite & 0x1F) {
					cellptr->Incoming(COORD_NONE, true, false, true);
				}

			} else {

				/*
				**	Scattering is controlled by the game difficulty level.
				*/
				if (cellptr->Flag.Composite & 0x1F) {
					cellptr->Incoming(COORD_NONE, true, false, false);
				}
			}
		} else {
			ObjectClass * object = cellptr->Cell_Occupier(isbridge);
			int crushed = false;
			bool crushed_vehicle = false;
			std::vector<std::pair<int, WarheadTypeClass const *>> crush_damages;
			while (object != NULL) {
				if (Can_Crush(object) && (!House->Is_Ally(object) || Class->IsTrain) && !object->IsFalling && Relative_Distance(object->Center_Coord()) < CELL_LEPTON*64
					&& !(object->Is_Techno() && AgentBridge_Protects(static_cast<TechnoClass const *>(object)->House))) {

					/*
					**	If we're running over infantry, let's see if the infantry we're
					**	squashing is a thief trying to capture us.  If so, let him succeed.
					*/
					if (object->RTTI == RTTI_INFANTRY && ((InfantryClass *)object)->Class->IsVehicleThief && ((InfantryClass *)object)->NavCom == this && !Class->IsTrain && !((InfantryClass *)object)->Is_Theft_Refused(this)) {
						ObjectClass * next = object->Next;
						IsOwnedByPlayer = ((InfantryClass *)object)->IsOwnedByPlayer;
						Detach_All(false);
						((InfantryClass *)object)->Break_Mind_Control_For_Theft(this);
						Captured(((InfantryClass *)object)->House);
						object->Delete_Me();
						object = next;
					} else {

						ObjectClass * next = object->Next;
						crushed = true;
						if (object->RTTI == RTTI_UNIT) {
							crushed_vehicle = true;
						}

						if (object->Is_Techno()) {
							TechnoClass const * victim = (TechnoClass const *)object;
							int const damage = victim->TClass->CrushDamage[victim->Veterancy.Rank()];
							if (damage != 0) {
								crush_damages.emplace_back(damage, victim->TClass->CrushDamageWarhead);
							}
						}

						/*
						**	Record credit for the kill(s)
						*/
						Sound_Effect(object->Class_Of()->CrushSound, PositionCoord);
						if (object->Is_Techno() && TraceDamageType != NULL && static_cast<TechnoClass const *>(object)->TClass == TraceDamageType) {
							DebugString("DAMAGETRACE frame %d %s cell %d,%d crushed by %s of %s\n", Frame, TraceDamageType->Name(), object->Get_Cell().X, object->Get_Cell().Y, Class->Name(), House->Class->Name());
						}
						object->Record_The_Kill(this);
						object->Mark(MARK_UP);
						object->Limbo();
						object->Delete_Me();

						object = next;
					}
				} else {
					object = object->Next;
				}
			}
			if (crushed) {
				Do_Uncloak();

				// Crushing a vehicle rocks the crusher back once, as TryCrushCell does.
				if (crushed_vehicle && RockingForwardsPerFrame == 0.0f && Class->Unit.Motion.IsTiltingOnVehicles.value_or(true)) {
					RockingForwardsPerFrame = (float)Class->Unit.Motion.CrushTilt.value_or(-0.05f);
				}
			}

			// Each crushed object with a CrushDamage hurts the crusher after the crushed objects are gone (Ares).
			for (auto [damage, warhead] : crush_damages) {
				if (!IsActive || Strength <= 0) {
					break;
				}
				DebugString("Crush damage: %s takes %d\n", Class->Name(), damage);
				Take_Damage(damage, 0, warhead != NULL ? warhead : Rule->C4Warhead, NULL, false);
			}
		}
	}
}


/***********************************************************************************************
 * UnitClass::Assign_Destination -- Assign a destination to a unit.                            *
 *                                                                                             *
 *    This will assign the specified destination to the unit. It is presumed that doing is     *
 *    is all that is needed in order to cause the unit to move to the specified destination.   *
 *                                                                                             *
 * INPUT:   target   -- The target (location) to move to.                                      *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/09/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
void UnitClass::Assign_Destination(AbstractClass * target, bool immediate)
{
	/*
	**	Abort early if there is anything wrong with the parameters
	**	or the unit already is assigned the specified destination.
	*/
	if (target == NavCom) return;

	if (Balloon_Hover_Holds_Destination(target)) {
		return;
	}

	// A simple deployer takes no new destination while its deploy or pack-up animation runs (gamemd UnitClass::SetDestination, 0x741970).
	if (target != NULL && Class->IsSimpleDeployer && SimpleDeployFrame != -1) {
		return;
	}

	/*
	**	Transport vehicles must tell all passengers that are about to load, that they
	**	cannot proceed. This is accomplished with a radio message to this effect.
	*/
	TechnoClass * loader = In_Radio_Contact() ? Contact_With_Whom() : NULL;

	// Never hang up on the object being headed for: a transport can be a passenger too,
	// and cutting contact mid-dock restarts the docking handshake without end.
	if (Class->Max_Passengers() > 0 && loader != NULL && loader != target &&
		(loader->RTTI == RTTI_INFANTRY || loader->RTTI == RTTI_UNIT)) {

		Transmit_Message(RADIO_OVER_OUT);
	}

	/*
	 * If tethered to a carryall while sleeping, untether before moving.
	 */
	if (target != NULL && In_Radio_Contact() && Mission == MISSION_SLEEP && IsTethered && Contact_With_Whom()->RTTI == RTTI_AIRCRAFT) {
		AircraftClass * a = (AircraftClass *)Contact_With_Whom();
		if (a->Class->IsCarryall) {
			a->Assign_Destination(NULL);
			Transmit_Message(RADIO_UNTETHER);
			Transmit_Message(RADIO_OVER_OUT);
		}
	}

	BuildingClass * b = dynamic_cast<BuildingClass *>(target);

	Update_Teleporter_Locomotor(target);

	if (Negotiate_Entry_Contact(target, b)) {
		return;
	}

	Retarget_Subterranean_Drive(target, immediate);

	bool needsswap = false;

	if (target != NULL) {
		bool surface = false;

		/*
		 * A subterranean unit that is told to move immediately must decide whether
		 * it can burrow straight to the destination or has to plan a surface route.
		 */
		if (Class->IsSubterranean && immediate) {
			surface = Plan_Subterranean_Route(target, needsswap);
		}

		/*
		 * The non-subterranean (and the no-plan subterranean) immediate path clears
		 * the route queue before surfacing a tunneler that is on its way up.
		 */
		if (!surface) {
			if (immediate) {
				Referrers_Removed(this, RouteQueue);
				RouteQueue.Clear();
				surface = true;
			}
		}

		/*
		 * Surfacing tunneler keeps its current cell at the route front.
		 */
		if (surface) {
			if (Locomotion->Is_Surfacing()) {
				Referrer_Added(this, target);
				RouteQueue.Add_Head(target);
				target = &Map[Get_Coord()];
			}
		}

		/*
		 * If the locomotor is a tunnel locomotor and the unit is on the ground,
		 * surface the tunneler by swapping the tunnel locomotor for a drive one.
		 * (Mirrors BuildingClass weapons-factory exit, building.cpp:6236-6251.)
		 */
		Swap_Tunnel_For_Drive_Locomotor(target, needsswap);
	} else {
		Referrers_Removed(this, RouteQueue);
		RouteQueue.Clear();
	}

	if (Dock_At_Repair_Facility(b, target, immediate)) {
		return;
	}

	if (Queue_For_Weapons_Factory(target)) {
		return;
	}

	Send_Harvester_To_Dock(b, target);

	Power_On_At_Repair_Facility();

	BASECLASS::Assign_Destination(target, immediate);
}


bool UnitClass::Balloon_Hover_Holds_Destination(AbstractClass const * target)
{
	// A BalloonHover vehicle with a target keeps its destination and its Attack mission when it is told to stop, unless the
	// target lies within a quarter turn of its facing (gamemd UnitClass::SetDestination, 0x741970).
	if (target == NULL && Class->IsBalloonHover && NavCom != NULL && TarCom != NULL) {
		bool keep = NavCom == TarCom;
		if (!keep) {
			CellClass const * navcell = dynamic_cast<CellClass const *>(NavCom);
			keep = navcell != NULL && navcell->Cell_Occupier() == TarCom;
		}
		if (!keep) {
			int const turn = (short)(Direction(TarCom).Raw - PrimaryFacing.Current().Raw);
			keep = turn >= 0x4000 || turn <= -0x4000;
		}
		if (keep) {
			if (Get_Mission() != MISSION_ATTACK) {
				Set_Mission(MISSION_ATTACK);
			}
			return(true);
		}
	}
	return(false);
}


void UnitClass::Update_Teleporter_Locomotor(AbstractClass const * target)
{
	/*
	**	A teleporter drives, carrying its own locomotor, unless it is being sent onto a free dock
	**	cell of the refinery it is talking to; then it goes back to its own locomotor and enters.
	**	A held or immobilized teleporter keeps its current locomotor, so the switch is skipped
	**	(UnitClass::SetDestination, 0x741970 in gamemd: !IsImmobilized, LocomotorSource and !IsAttackedByLocomotor).
	*/
	if (Class->IsTeleporter && target != NULL && !Is_Immobilized() && LocomotorSource == NULL) {
		ClassID const current = Locomotion_Class_ID(Locomotion.get());
		BuildingClass const * refinery = In_Radio_Contact() ? dynamic_cast<BuildingClass const *>(Contact_With_Whom()) : NULL;
		CellClass const * dock = dynamic_cast<CellClass const *>(target);
		bool const to_refinery = refinery != NULL && refinery->Class->IsRefinery && dock != NULL && dock->Cell_Unit() == NULL;

		if (!to_refinery) {
			if (current != ClassID_DriveLocomotion) {
				std::unique_ptr<ILocomotion> drive = Create_Locomotor(ClassID_DriveLocomotion);
				drive->Link_To_Object(this);
				IPiggyback * piggy = Piggyback_Of(drive.get());
				if (piggy != NULL && piggy->Begin_Piggyback(Locomotion)) {
					Locomotion = std::move(drive);
				}
			}
		} else if (current != ClassID_TeleportLocomotion) {
			IPiggyback * piggy = Piggyback_Of(Locomotion.get());
			if (piggy != NULL && piggy->Is_Piggybacking()) {
				if (IsLocomotorProcessing) {
					IsPiggybackEndPending = true;
				} else {
					// The driver gives up the cell it had reserved ahead; dropped as it is, it would leave that cell reserved for good.
					Locomotion->Mark_All_Occupation_Bits(0);
					Locomotion = piggy->End_Piggyback();
					Assign_Mission(MISSION_ENTER);
				}
			}
		}
	}
}


bool UnitClass::Negotiate_Entry_Contact(AbstractClass *& target, BuildingClass * b)
{
	/*
	**	Handle entry logic here.
	*/
	if (Mission == MISSION_ENTER || MissionQueue == MISSION_ENTER) {

		/*
		**	If not already in radio contact (presumed with the transport), then
		**	either try to establish contact if allowed, or just move close and
		**	wait until radio contact can be established.
		*/
		if (!In_Radio_Contact()) {
			if (b != NULL) {

				/*
				**	Determine if the transport is already in radio contact. If so, then just move
				**	toward the transport and try to establish contact at a later time.
				*/
				// An UnitAbsorb structure is queued up to even when free (QueueUpToEnter, gamemd UnitClass::SetDestination, 0x741970).
				// NoQueueUpToEnter.Buildings (Phobos) sends the vehicle straight in.
				if (b->Class->IsUnitAbsorb && b->Takes_Entrants_At_Once()) {
					ArchiveTarget = NULL;
				} else if (b->Class->IsUnitAbsorb) {
					Set_Ref(this, NearbyObject, b);
					ArchiveTarget = NULL;
					target = NULL;
				} else if (b->In_Radio_Contact()) {
					// A busy Tank Bunker takes no archive target: the vehicle gives up its destination (gamemd UnitClass::SetDestination, 0x741970).
					if (b->Class->IsBunker) {
						target = NULL;
					} else {
						ArchiveTarget = target;
					}

					/*
					**	HACK ALERT: The repair bay is counting on the assignment of the NavCom by this routine.
					**	The refinery must NOT have the navcom assigned by this routine.
					**	A busy repair bay only holds a place for a unit that is damaged below ConditionGreen.
					*/
					if (b->Class->IsCanUnitRepair) {
						target = NULL;
						if (Get_Health_Ratio() < Rule->ConditionGreen) {
							Set_Ref(this, NearbyObject, b);
						}
					}
				} else {
					AbstractClass * oldnav = NavCom;
					if (Transmit_Message(RADIO_DOCKING, b) != RADIO_ROGER) {
						Transmit_Message(RADIO_OVER_OUT);
						if (b->Class->IsCanUnitRepair) {
							ArchiveTarget = target;
						}
					} else {
						if (b->Class->IsDockUnload && NavCom != oldnav) {
							target = NavCom;
						}
					}
				}
			} else {
				TechnoClass * techno = Dynamic_Cast<TechnoClass *>(target);
				if (techno != NULL && techno->RTTI == RTTI_UNIT && static_cast<UnitClass *>(techno)->Queues_Up_To_Enter()) {

					// A vehicle sent into another vehicle always queues up beside it first (QueueUpToEnter, gamemd 0x741970).
					Set_Ref(this, NearbyObject, techno);
					ArchiveTarget = NULL;
					target = NULL;
				} else if (techno != NULL) {

					/*
					**	Determine if the transport is already in radio contact. If so, then just move
					**	toward the transport and try to establish contact at a later time.
					*/
					if (techno->In_Radio_Contact()) {
						ArchiveTarget = target;
					} else {
						if (Transmit_Message(RADIO_HELLO, techno) == RADIO_ROGER) {
							if (Transmit_Message(RADIO_DOCKING) == RADIO_ROGER) {
								return(true);
							}
							Transmit_Message(RADIO_OVER_OUT);
						}
					}
				}
			}
		} else {
			Path[0] = FACING_NONE;
		}
	} else {
		Path[0] = FACING_NONE;
	}
	return(false);
}


void UnitClass::Retarget_Subterranean_Drive(AbstractClass *& target, bool & immediate)
{
	/*
	 * Subterranean units prepend their navigation target onto the queue and
	 * re-target the nearest reachable cell when driving rather than burrowing.
	 */
	if (target != NULL && Class->IsSubterranean && Locomotion->Is_Moving()) {
		ClassID const clsid = Locomotion_Class_ID(Locomotion.get());
		if (clsid == ClassID_DriveLocomotion) {
			Referrer_Added(this, target);
			NavQueue.Add_Head(target);
			Referrers_Removed(this, RouteQueue);
			RouteQueue.Clear();
			CellClass * tcell = Get_Target_Cell_Ptr();
			target = tcell;
			immediate = false;
			if (tcell != NULL && tcell->IsUnderBridge && !Is_Moving_Onto_Bridge()) {
				Cell nearby = Map.Nearby_Location(tcell->CellID, SPEED_TRACK, Map.Get_Cell_Zone(tcell->CellID, Class->MZone, false), Class->MZone, false, Point2D(1, 1), false, true, false, false);
				if (nearby != CELL_NONE) {
					target = &Map[nearby];
				}
			}
		}
	}
}


bool UnitClass::Plan_Subterranean_Route(AbstractClass *& target, bool & needsswap)
{
	bool useplan = false;
	bool isbridge = Is_Moving_Onto_Bridge();

	Cell from = Destination_Coord().As_Cell();
	bool canburrowfrom = Map[from].Can_Burrow_Here();

	Cell to = target->Center_Coord().As_Cell();
	CellClass * tocell = &Map[to];
	bool isunderbridgeto = tocell->IsUnderBridge;
	bool canburrowto = tocell->Can_Burrow_Here();
	int height = Get_Height_AGL();

	if (isbridge) {
		if (isunderbridgeto) {
			int z1 = Map.Zone_Connection_Index(from, 3, 0);
			if (z1 == Map.Zone_Connection_Index(to, 3, 0) && z1 != -1) {
				if (!Map.ZoneConnections[z1].IsPassable) {
					Cell d1 = Map.Get_Zone_Connection_Destination(from, from);
					Cell d2 = Map.Get_Zone_Connection_Destination(to, to);
					if (d1.Gamemd_Distance_To(d2) <= 2) {
						needsswap = true;
					}
				} else {
					needsswap = true;
				}
			}
		}
		if (!needsswap) {
			useplan = true;
		}
	} else if (isunderbridgeto) {
		useplan = true;
	}

	if (((!canburrowfrom && height >= 0) || !canburrowto) && !needsswap || useplan) {
		target = Plan_Route(*target);
		return(true);
	}
	return(false);
}


void UnitClass::Swap_Tunnel_For_Drive_Locomotor(AbstractClass * target, bool needsswap)
{
	if (target != NULL && !Locomotion->Is_Moving()) {
		ClassID const clsid = Locomotion_Class_ID(Locomotion.get());
		if (clsid == ClassID_TunnelLocomotion && Get_Height_AGL() == 0) {
			Coord tc = target->Center_Coord();
			int gl = Map.Get_Height_GL(tc);
			if (tc.Z < gl) tc.Z = gl;

			bool doswap = needsswap;
			if (!doswap) {
				if (!Is_Moving_Onto_Bridge()
					&& !Map[target->Center_Coord()].IsUnderBridge
					&& Map[Destination_Coord()].Can_Burrow_Here()
					&& Map[target->Center_Coord()].Can_Burrow_Here()) {
					Cell to = target->Center_Coord().As_Cell();
					if (!Is_Route_Broken(Get_Target_Cell(), to)) {
						doswap = true;
					}
				} else {
					doswap = true;
				}
			}

			if (doswap) {
				IPiggyback * piggy = Piggyback_Of(Locomotion.get());
				if (piggy != NULL && piggy->Is_Piggybacking()) {
					Locomotion = piggy->End_Piggyback();
				}
				std::unique_ptr<ILocomotion> walk = Create_Locomotor(ClassID_DriveLocomotion);
				walk->Link_To_Object(this);
				piggy = Piggyback_Of(walk.get());
				if (piggy != NULL) {
					piggy->Begin_Piggyback(Locomotion);
					Locomotion = std::move(walk);
					Locomotion->Force_New_Slope(Map[Get_Coord()].Ramp);
				}
			}
		}
	}
}


/// <summary>
/// Tells whether a passenger sent into this transport queues up beside it first. Phobos's NoQueueUpToEnter, from the
/// type or [General], turns that off, and passengers then walk to the transport and board it.
/// </summary>
bool UnitClass::Queues_Up_To_Enter(void) const
{
	return(!PhobosRules::Set_Or(Class->NoQueueUpToEnter, Rule->IsNoQueueUpToEnter));
}


bool UnitClass::Dock_At_Repair_Facility(BuildingClass * b, AbstractClass *& target, bool immediate)
{
	/*
	**	If the player clicked on a friendly repair facility and the repair
	**	facility is currently not involved with some other unit (radio or unloading).
	*/
	if (b != NULL && b->Class->IsCanUnitRepair) {
		if (b->In_Radio_Contact() && b->Contact_With_Whom() != this) {
			// Negotiate_Entry_Contact has already kept the bay as the archive target and dropped the destination, as gamemd does (0x741970).
			if (target != NULL) {
				ArchiveTarget = target;
			}
		} else {

			/*
			**	Establish radio contact protocol. If the facility responds correctly,
			**	then remain in radio contact and proceed toward the desired destination.
			*/
			if (Transmit_Message(RADIO_HELLO, b) == RADIO_ROGER) {
				if (Transmit_Message(RADIO_DOCKING) == RADIO_ROGER) {
					BASECLASS::Assign_Destination(target, immediate);
					Path[0] = FACING_NONE;
					return(true);
				}

				/*
				**	Failure to establish a docking relationship with the refinery.
				**	Bail & await further instructions.
				*/
				Transmit_Message(RADIO_OVER_OUT);
				target = NULL;
			}
		}
	}
	return(false);
}


bool UnitClass::Queue_For_Weapons_Factory(AbstractClass * target)
{
	// In contact with a weapons factory, a destination other than the door cell, (4,1) from its top-left cell, is queued, not
	// assigned. An enter order is assigned at once, and a unit that a locomotor weapon holds leaves the contact instead
	// (UnitClass::SetDestination, 0x742D48).
	BuildingClass * wf = (BuildingClass *)Contact_With_Whom();
	if (wf != NULL && wf->Fetch_RTTI() == RTTI_BUILDING && wf->Class->IsWeaponsFactory && Mission != MISSION_ENTER) {
		if (LocomotorSource != NULL) {
			Transmit_Message(RADIO_OVER_OUT);
			return(false);
		}
		Cell exitcell = wf->Get_Coord().As_Cell() + Cell(4, 1);
		if (target != &Map[exitcell]) {
			Referrers_Removed(this, NavQueue);
			NavQueue.Clear();
			Referrers_Removed(this, RouteQueue);
			RouteQueue.Clear();
			if (target != NULL) {
				Queue_Navigation_List(target);
			}
			return(true);
		}
	}
	return(false);
}


void UnitClass::Send_Harvester_To_Dock(BuildingClass * b, AbstractClass *& target)
{
	/*
	 * Harvesters and weeders automatically enter their dock building when the
	 * clicked target is that building (and the houses are allied).
	 */
	if (b != NULL && Class->Dock.Count() > 0 && b->Class == (BuildingTypeClass *)Class->Dock[0] &&
		Fetch_RTTI() == RTTI_UNIT && (Class->IsToHarvest || Class->IsToVeinHarvest) &&
		Mission != MISSION_UNLOAD && b->House->Is_Ally(House) && House->Is_Ally(b->House)) {

		if (Contact_With_Whom() != b && !b->In_Radio_Contact() && Transmit_Message(RADIO_HELLO, b) == RADIO_ROGER &&
			Mission != MISSION_ENTER && Mission != MISSION_HARVEST) {
			Assign_Mission(MISSION_ENTER);
			target = NULL;
		} else {
			if (target != NULL && target->Fetch_RTTI() == RTTI_BUILDING && Contact_With_Whom() != target) {
				Cell nearby = Map.Nearby_Location(b->Get_Coord().As_Cell(), SPEED_WHEEL, Map.Get_Cell_Zone(b->Get_Coord().As_Cell(), Class->MZone, false), Class->MZone, false, Point2D(1, 1), false, true, false, false);
				if (nearby != CELL_NONE) {
					target = &Map[nearby];
				} else {
					target = NULL;
				}
			}
		}
	}
}


void UnitClass::Power_On_At_Repair_Facility(void)
{
	/*
	 * If the locomotor is unpowered and we are not in an ion storm, power it
	 * back on when an adjacent friendly repair facility occupies our cell.
	 */
	if (!Locomotion->Is_Powered() && !IonStormClass::Is_Ion_Storm_Active()) {
		CellClass * cellptr = Get_Cell_Ptr();
		if (!cellptr->IsUnderBridge) {
			ObjectClass * occupier = cellptr->Cell_Occupier();
			while (occupier != NULL) {
				if (occupier != this && occupier->Fetch_RTTI() == RTTI_BUILDING && ((BuildingClass *)occupier)->Class->IsCanUnitRepair) {
					Locomotion->Power_On();
					break;
				}
				occupier = occupier->Next;
			}
		}
	}
}


/***********************************************************************************************
 * UnitClass::Greatest_Threat -- Fetches the greatest threat for this unit.                    *
 *                                                                                             *
 *    This routine will search the map looking for a good target to attack. It takes into      *
 *    consideration the type of weapon it is equipped with.                                    *
 *                                                                                             *
 * INPUT:   threat   -- The threat type to search for.                                         *
 *                                                                                             *
 * OUTPUT:  Returns with a target value of the target that this unit should pursue. If there   *
 *          is no suitable target, then TARGET_NONE is returned.                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/09/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
AbstractClass * UnitClass::Greatest_Threat(ThreatType threat, Coord const & coord, bool onlyenemy) const
{
	PerfScope threat_scope(PERF_FRAME_THREAT);
	if (House->Is_Human_Player() && Class->IsDeployToFire) {
		return(NULL);
	}
	if (!(threat & (THREAT_INFANTRY|THREAT_VEHICLES|THREAT_BUILDINGS|THREAT_TIBERIUM|THREAT_CIVILIANS|THREAT_POWER|THREAT_FACTORIES|THREAT_BASE_DEFENSE|THREAT_OCCUPIABLE|THREAT_TECH))) {
		// A multi-turret, non-gattling unit scans with the weapon of the turret it aims with
		// (UnitClass::GreatestThreat, 0x743190); any other unit scans with primary and secondary.
		if (Class->Fires_Turret_Weapon()) {
			int const turret = (CurrentTurretNumber >= 0 && CurrentTurretNumber < TechnoTypeClass::WEAPON_SLOT_COUNT) ? CurrentTurretNumber : 0;
			WeaponTypeClass const * turret_weapon = Get_Class_Weapon_Data(turret)->Weapon;
			if (turret_weapon != NULL) {
				threat = ThreatType(threat | turret_weapon->Allowed_Threats());
			}
		} else {
			threat = ThreatType(threat | Weapon_Threats());
		}
	}

	return(BASECLASS::Greatest_Threat(threat, coord, onlyenemy));
}


/***********************************************************************************************
 * UnitClass::Read_INI -- Reads units from scenario INI file.                                  *
 *                                                                                             *
 *    This routine is used to read all the starting units from the                             *
 *    scenario control INI file. The units are created and placed on the                       *
 *    map by this routine.                                                                     *
 *                                                                                             *
 *    INI entry format:                                                                        *
 *      Housename, Typename, Strength, Coord, Facingnum, Missionname, Triggername              *
 *                                                                                             *
 * INPUT:   buffer   -- Pointer to the loaded scenario INI file.                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/24/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
void UnitClass::Read_INI(CCINIClass const & ini)
{
	UnitClass	* unit;         // Working unit pointer.
	UnitType		classid;    // Unit class.
	char			buf[128];
	int len = ini.Entry_Count(INI_NAME);
	std::vector<int> followers(len, -1);
	std::vector<UnitClass *> source_units(len, nullptr);

	for (int index = 0; index < len; index++) {
		char const * entry = ini.Get_Entry(INI_NAME, index);

		ini.Get_String(INI_NAME, entry, NULL, buf, sizeof(buf));
		MapParse::Begin_Line(INI_NAME, entry);

		HouseClass * inhousep = Placed_Object_House(strtok(buf, ","));
		if (inhousep != NULL) {
			classid = UnitTypeClass::From_Name(strtok(NULL, ","));

			if (classid != UNIT_NONE) {

				unit = new UnitClass(UnitTypes[classid], inhousep);
				if (unit != NULL) {

					/*
					**	Read the raw data.
					*/
					int strength;
					Coord coord;
					Dir256 dir;
					MissionType mission;
					Read_Placed_Foot_Fields(unit, strength, coord, dir, mission);

					char * token;
					token = strtok(NULL, ",");
					if (token != NULL) {
						unit->IsOnBridge = atoi(token) != 0;
						if (unit->IsOnBridge) {
							coord.Z = Map.Get_Height_GL(coord) + BRIDGE_LEPTON_HEIGHT;
						}
					}

					token = strtok(NULL, ",");
					if (token != NULL) {
						followers[index] = atoi(token);
					}

					token = strtok(NULL, ",");
					if (token != NULL) {
						unit->IsTeamRecruitable = atoi(token) != 0;
					}

					token = strtok(NULL, ",");
					if (token != NULL) {
						unit->IsAutocreateRecruitable = atoi(token) != 0;
					}

					if (unit->Unlimbo(coord, dir)) {
						unit->Strength = unit->Class->MaxStrength * (double)strength / 256.0;
						if (unit->Strength > unit->Class->MaxStrength-3) unit->Strength = unit->Class->MaxStrength;
						if (unit->Strength == 0) unit->Strength = 1;
						if (Session.Type == GAME_NORMAL || unit->House->Is_Human_Player()) {
							unit->Assign_Mission(mission);
							if (unit->Ready_To_Commence()) {
								unit->Commence();
							}
						} else {
							unit->Enter_Idle_Mode();
						}
						source_units[index] = unit;

					} else {

						/*
						**	If the unit could not be unlimboed, then this is a catastrophic error
						**	condition. Delete the unit.
						*/
						delete unit;
					}
				}
			}
		}
	}

	for (int index = 0; index < len; index++) {
		UnitClass * unit = source_units[index];
		if (unit != NULL) {
			int followerid = followers[index];
			if (followerid >= 0 && followerid < len && source_units[followerid] != NULL) {
				if (source_units[followerid]->Is_Followed_By(unit)) {
					MapParse::Begin_Line(INI_NAME, ini.Get_Entry(INI_NAME, index));
					MapParse::Report("the vehicles follow each other in a circle, the follower is left out");
					continue;
				}
				Set_Ref(unit, unit->FollowingMe, source_units[followerid]);
				source_units[followerid]->IsFollowing = true;
			} else {
				Set_Ref(unit, unit->FollowingMe, NULL);
			}
		}
	}
}


/***********************************************************************************************
 * UnitClass::Write_INI -- Store the units to the INI database.                                *
 *                                                                                             *
 *    This routine will store all the unit data to the INI database.                           *
 *                                                                                             *
 * INPUT:   ini   -- Reference to the INI database object to store to.                         *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/03/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
void UnitClass::Write_INI(CCINIClass & ini)
{
	/*
	**	First, clear out all existing unit data from the ini file.
	*/
	ini.Clear(INI_NAME);

	/*
	**	Write the unit data out.
	*/
	for (int index = 0; index < Units.Count(); index++) {
		UnitClass * unit = Units[index];
		if (unit != NULL && !unit->IsInLimbo && unit->IsActive) {
			char	uname[10];
			char	buf[128];

			sprintf(uname, "%d", index);
			sprintf(buf, "%s,%s,%d,%d,%d,%d,%s,%s,%d,%d,%d,%d,%d,%d",
				(char const *)unit->House->Class->IniName,
				(char const *)unit->Class->IniName,
				(int)(unit->HealthRatio*256),
				unit->PositionCell.X,
				unit->PositionCell.Y,
				unit->PrimaryFacing.Current().As_Dir256(),
				MissionClass::Mission_Name(unit->Mission),
				(unit->Tag != NULL && unit->Tag->Class != NULL) ? (char const *)unit->Tag->Class->IniName : "None",
				unit->Veterancy.To_Integer(),
				unit->Group,
				unit->IsOnBridge,
				(unit->FollowingMe != NULL) ? Units.ID(unit->FollowingMe) : -1,
				unit->IsTeamRecruitable,
				unit->IsAutocreateRecruitable
				);
			ini.Put_String(INI_NAME, uname, buf);
		}
	}
}


/***********************************************************************************************
 * UnitClass::Credit_Load -- Fetch the full credit value of cargo carried.                     *
 *                                                                                             *
 *    This will determine the value of the cargo carried (limited to considering only gold     *
 *    and gems) and return that value. Use this to determine how 'valuable' a harvester is.    *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns with the credit value of the cargo load of this unit (harvester).          *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/29/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
int UnitClass::Credit_Load(void) const
{
	return(Storage.Get_Total_Value());
}


/***********************************************************************************************
 * UnitClass::Should_Crush_It -- Determines if this unit should crush an object.               *
 *                                                                                             *
 *    Call this routine to determine if this unit should crush the object specified. The       *
 *    test for crushable action depends on proximity and ability of the unit. If a unit        *
 *    should crush the object, then it should be given a movement order to enter the cell      *
 *    where the object is located.                                                             *
 *                                                                                             *
 * INPUT:   it -- The object to see if it should be crushed.                                   *
 *                                                                                             *
 * OUTPUT:  bool; Should "it" be crushed by this unit?                                         *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/29/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
bool UnitClass::Should_Crush_It(TechnoClass const * it) const
{
	/*
	**	If this unit cannot crush anything or the candidate object cannot be crushed,
	**	then it obviously should not try to crush it -- return negative answer.
	*/
	if (!(Class->IsCrusher || Has_Ability(ABILITY_CRUSHER)) || !Can_Crush(it)) return(false);

	/*
	**	Objects that are far away should really be fired upon rather than crushed.
	*/
	if (Distance_To(it) > Rule->CrushDistance) return(false);

	/*
	**	Human controlled units don't automatically crush. Neither do computer controlled ones
	**	if they are at difficult setting.
	*/
	if ((House->Is_Human_Player() && !Rule->IsAutoCrush && !Class->IsAutoCrush) || House->Difficulty == DIFF_HARD) return(false);

	/*
	**	If the house IQ indicates that crushing should not be allowed, then don't
	**	suggest that crushing be done.
	*/
	if (!House->Is_Human_Player() && House->IQ < Rule->IQCrush) return(false);

	/*
	**	A soldier of a Disguised=yes type, or one that looks like a friend to this house, is not
	**	crushed. UnitClass::ShouldCrashIt (0x7438F0) applies IsDisguisedAs (0x5227F0) for this test.
	*/
	if (it->RTTI == RTTI_INFANTRY) {
		InfantryClass const * soldier = static_cast<InfantryClass const *>(it);
		if (soldier->Class->IsDisguised || soldier->Looks_Friendly_To(House)) return(false);
	}

	return(true);
}


/***********************************************************************************************
 * UnitClass::Scatter -- Causes the unit to scatter to a nearby location.                      *
 *                                                                                             *
 *    This scatter logic will actually look for a nearby location rather than an adjacent      *
 *    free location. This is necessary because sometimes a unit is required to scatter more    *
 *    than one cell. A vehicle on a service depot is a prime example.                          *
 *                                                                                             *
 * INPUT:   threat   -- The coordinate that a potential threat resides. If this is a non       *
 *                      threat related scatter, then this parameter will be zero.              *
 *                                                                                             *
 *          forced   -- Should the scatter be performed even if it would be otherwise          *
 *                      inconvenient?                                                          *
 *                                                                                             *
 *          nokidding-- Should the scatter be performed even if it would otherwise be          *
 *                      illegal?                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   10/02/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
void UnitClass::Scatter(Coord const & threat, bool forced, bool nokidding)
{
	if (!Can_Scatter()) return;

	// A vehicle that stands on its own Teleport locomotor never scatters. One that is driving carries it, and does.
	if (Locomotion_Class_ID(Locomotion.get()) == ClassID_TeleportLocomotion) return;

	/*
	**	Certain missions prevent scattering regardless of whether it would be
	**	a good idea or not.
	*/
	if (!Current_Mission_Control().IsScatter && !forced) return;

	if (PrimaryFacing.Is_Rotating()) return;

	if (NavCom != NULL && !nokidding) return;

	// The frame of the deploying animation is set while a simple deployer deploys or packs up.
	if (IsSimpleDeployed || SimpleDeployFrame != -1) return;

	// This holds a vehicle that is being repaired on a depot, stunned by an EM pulse or cut off from its power.
	if (!Locomotion->Is_Powered()) return;

	if (threat == COORD_NONE) {
		Cell nearby = Map.Nearby_Location(Destination_Coord().As_Cell(), Class->Speed, -1, MZONE_NORMAL, IsOnBridge, Point2D(1,1), false, true);
		if (nearby != CELL_NONE) {
			Assign_Destination(&Map[nearby]);
		}
		return;
	}

	/*
	**	Certain missions prevent scattering regardless of whether it would be
	**	a good idea or not.
	*/
	if (Current_Mission_Control().IsParalyzed) return;

	if ((Fetch_RTTI() != RTTI_UNIT || !((UnitClass *)this)->IsDumping) && (NavCom == NULL || (nokidding && !IsRotating))) {
		if (TarCom == NULL || forced || Random_Pick(1, 4) == 1) {
			FacingType	toface;

			if (threat != COORD_NONE) {
				toface = Dir_Facing(::Direction(threat, PositionCoord));
				toface = Facing_Add(toface, Random_Pick(FACING_0, FACING_90)-FACING_45);
			} else {
				toface = (PrimaryFacing.Current().As_Dir8());
				toface = Facing_Add(toface, Random_Pick(FACING_0, FACING_90)-FACING_45);
			}

			Cell altcell(0, 0);
			Cell newcell(0, 0);
			Cell destcell(Destination_Coord());

			CellClass *cellptr = &Map[destcell];

			int z = cellptr->Height + (Is_Moving_Onto_Bridge() ? BRIDGE_CELL_HEIGHT : 0);
			Coord destcoord = Destination_Coord();
			destcoord.Z = z * LEVEL_LEPTON_H;

			FacingType face;
			for (face = FACING_N; face < FACING_COUNT; face++) {
				FacingType newface = Facing_Add(toface, face);
				Cell checkcell = Adjacent_Cell(destcell, newface);
				CellClass *cptr = &Map[checkcell];

				if (Map.In_Local_Radar(checkcell) && Can_Enter_Cell(cptr, newface, Get_Cell_Height()) == MOVE_OK) {
					if (altcell == CELL_NONE) altcell = checkcell;
					if (CELL_NONE == Cell(0,0)) {
						Coord checkcoord = checkcell.As_Coord();
						checkcoord.Z = destcoord.Z;
						if (checkcell == TacticalMap->Coord_To_Cell(checkcoord) && !Map[checkcell].IsUnderBridge) {
							newcell = checkcell;
							break;
						}
					}
				}
			}

			Cell destination = newcell;
			if (destination == CELL_NONE) {
				destination = altcell;
			}

			if (destination != CELL_NONE) {
				Assign_Mission(MISSION_MOVE);
				Assign_Destination(&Map[destination]);
			}
		}
	}
}


/***********************************************************************************************
 * UnitClass::Limbo -- Limbo this unit.                                                        *
 *                                                                                             *
 *    This will cause the unit to go into a limbo state. If it was carrying a flag, then       *
 *    the flag will be dropped where the unit is at.                                           *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  bool; Was this unit limboed?                                                       *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   10/08/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
bool UnitClass::Limbo(void)
{
	if (BASECLASS::Limbo()) {
		if (Flagged != HOUSE_NONE) {
			Houses[Flagged]->Flag_Attach(Get_Cell());
			Flagged = HOUSE_NONE;
		}
		return(true);
	}
	return(false);
}


/***********************************************************************************************
 * UnitClass::Mission_Guard_Area -- Guard area logic for units.                                *
 *                                                                                             *
 *    This logic is similar to normal guard area except that APCs owned by the computer will   *
 *    try to load up with nearby infantry. This will give the computer some fake intelligence  *
 *    when playing in skirmish mode.                                                           *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns with the delay to use before calling this routine again.                   *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   11/03/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
int UnitClass::Do_MISSION_GUARD_AREA(void)
{
	// A slave miner that guards an area looks for ore after SlaveMinerKickFrameDelay frames, as in guard mode.
	if (SlaveManager && SlaveManager->Should_Wake_Up()) {
		SlaveManager->Wake_Up();
		return(Current_Mission_Control().Normal_Delay() + Random_Pick(0, 2));
	}
	return(BASECLASS::Do_MISSION_GUARD_AREA());
}


/// <summary>
/// Is this unit free to start moving?
/// A transport must have its door settled shut before it may drive off; one that is open
/// or still animating holds the vehicle where it is.
/// </summary>
/// <returns>bool; May the unit begin moving?</returns>
bool UnitClass::Is_Ready_To_Move(void) const
{
	if (Door.Is_Ready_To_Open()) {
		return(true);
	}

	return(false);
}


/// <summary>
/// Marks the cell at the coordinate specified as occupied by this unit.
/// A vehicle riding a bridge claims the bridge deck rather than the ground below it.
/// </summary>
/// <param name="coord">The coordinate of the cell to occupy.</param>
void UnitClass::Set_Occupy_Bit(Coord const & coord)
{
	CellClass &cell = Map[coord];
	if (Map.Get_Height_GL(coord) + BRIDGE_LEPTON_HEIGHT <= coord.Z && cell.IsUnderBridge) {
		cell.BridgeFlag.Occupy.Vehicle = true;
	} else {
		cell.Flag.Occupy.Vehicle = true;
	}
}


/// <summary>
/// Releases this unit's claim on the cell at the coordinate specified.
/// A vehicle riding a bridge gives up the bridge deck rather than the ground below it.
/// </summary>
/// <param name="coord">The coordinate of the cell to release.</param>
void UnitClass::Clear_Occupy_Bit(Coord const & coord)
{
	CellClass &cell = Map[coord];
	if (Map.Get_Height_GL(coord) + BRIDGE_LEPTON_HEIGHT <= coord.Z && cell.IsUnderBridge) {
		cell.BridgeFlag.Occupy.Vehicle = false;
	} else {
		cell.Flag.Occupy.Vehicle = false;
	}
}


/// <summary>
/// May this unit be handed its next order now?
/// The mission system consults this routine before starting a queued mission. A vehicle
/// that is still rolling, still unloading, or still being disgorged by a war factory is
/// left to finish what it is doing.
/// </summary>
/// <returns>bool; Is the unit ready to begin its next mission?</returns>
bool UnitClass::Ready_To_Commence(void)
{
	if (CurrentMission == MISSION_STICKY || CurrentMission == MISSION_RESCUE) {
		return(false);
	}

	if (IsDumping) {
		return(false);
	}

	// A simple deployer whose deploy or pack-up animation is running takes no new order until it ends (gamemd
	// UnitClass::ReadyToNextMission, 0x744270, which checks the Deploying and Undeploying flags).
	if (CurrentMission == MISSION_UNLOAD && Class->IsSimpleDeployer && SimpleDeployFrame != -1) {
		return(false);
	}

	if (MissionQueue != MISSION_ENTER) {
		if (Is_Order_Held_By_Move() && HeightAGL >= 0 &&
			Mission != MISSION_GUARD && (Mission != MISSION_ATTACK || TarCom != NULL) && !IsMissionUnloadStandby) {

			return(false);
		}
	}

	if (!Door.Is_Door_Closed()) {
		return(false);
	}

	RadioClass * radio = Contact_With_Whom();
	if (radio != NULL) {
		// A queued Move or Enter starts even in contact with a war factory, as UnitClass::ReadyToNextMission (0x744270) allows.
		if (radio->RTTI == RTTI_BUILDING && ((BuildingClass *)radio)->Class->IsWeaponsFactory && MissionQueue != MISSION_MOVE && MissionQueue != MISSION_ENTER) {
			return(false);
		}
	} else {
		BuildingClass * building = Map[Get_Coord()].Cell_Building();
		if (building != NULL && building->Class->IsWeaponsFactory && (PositionCoord.As_Cell() - building->PositionCoord.As_Cell() == Cell(0, 1))) {
			return(false);
		}
	}

	return(true);
}


/// <summary>
/// Reads this unit back in from a save game stream.
/// The unit is withdrawn from the target tracker under the identity it is carrying now,
/// since the one it is about to be given is the one it was saved with. Post_Load enters it
/// again once that identity has arrived.
/// </summary>
/// <param name="stream">The stream to read this unit from.</param>
/// <returns>bool; Was the record read whole?</returns>
bool UnitClass::Load(SaveStreamClass & stream)
{
	TargetTracker.Remove_Index(Fetch_ID());
	return(BASECLASS::Load(stream));
}


/// <summary>
/// Lists the members this unit carries.
/// </summary>
/// <param name="stream">The stream carrying the members.</param>
void UnitClass::Serialize(SaveStreamClass & stream)
{
	BASECLASS::Serialize(stream);

	stream.Serialize(FiringSyncDelay);
	stream.Serialize(Class);
	stream.Serialize(FollowingMe);
	stream.Serialize(Flagged);
	stream.Serialize(IsFollowing);
	stream.Serialize(IsDumping);
	stream.Serialize(IsHarvesting);
	stream.Serialize(IsSimpleDeployed);
	stream.Serialize(IsLandingToDeploy);
	stream.Serialize(SimpleDeployFrame);
	stream.Serialize(GunnerPassengers);
	stream.Serialize(MirageType);
	stream.Serialize(MirageBlockedUntil);
	stream.Serialize(MirageBlinkUntil);
	stream.Serialize(IsCompositingToEightBitSurface);
	stream.Serialize(VisceroidFacing);
	stream.Serialize(Charge);
	stream.Serialize(DeathCounter);
	stream.Serialize(IsSinkingWreck);
	stream.Serialize(Unused1);
	stream.Serialize(MirageCreationFrame);
	if (stream.Revision() >= PHOBOS_KEYS_REVISION) {
		stream.Serialize(ExtraTurretRecoil);
		stream.Serialize(ExtraBarrelRecoil);
	}
}


/// <summary>
/// Enters this unit in the target tracker under the identity it was saved with.
/// </summary>
void UnitClass::Post_Load(void)
{
	BASECLASS::Post_Load();

	TargetTracker.Add_Index(Fetch_ID(), this);
}


/// <summary>
/// Adds this unit's state to the running game state checksum.
/// The network code compares these checksums between machines in order to detect a game
/// that has fallen out of sync.
/// </summary>
/// <param name="crc">The checksum engine to submit this unit's state to.</param>
void UnitClass::Compute_CRC(CRCEngine & crc) const
{
	BASECLASS::Compute_CRC(crc);

	crc(Class->Fetch_RTTI());
	crc(Class->Fetch_ID());
	if (FollowingMe != NULL) {
		crc(FollowingMe->Fetch_ID());
	}
	crc(Flagged);
	crc(IsFollowing);
	crc(IsDumping);
	crc(IsHarvesting);
	crc(IsToScatter);
	crc(IsLandingToDeploy);
	crc(MirageBlinkUntil);
}


/// <summary>
/// Removes all references this unit holds to the object specified.
/// This routine is called when an object is about to disappear, so that no dangling
/// pointer to it survives anywhere in the game.
/// </summary>
/// <param name="target">The object that is going away.</param>
/// <param name="all">Should even the passive references be severed?</param>
void UnitClass::Detach(AbstractClass const * target, bool all)
{
	BASECLASS::Detach(target, all);
	if (FollowingMe == target) {
		Set_Ref(this, FollowingMe, NULL);
	}
	if (Class == target) {
		Class = NULL;
	}
}


/// <summary>
/// Offers the destruction events to the unit's tag, as the unit is destroyed or changes owner
/// (UnitClass::RegisterDestruction, 0x744720). A transferable tag that a hijacker brought along
/// is offered none.
/// </summary>
/// <param name="source">The object responsible, or NULL if there was none.</param>
void UnitClass::Spring_Destruction_Events(TechnoClass * source)
{
	if (Tag != NULL) {
		if (EnteredByInfType == INFANTRY_NONE || !Tag->Is_To_Inherit()) {
			Spring_Destroyed_By_House(source, NULL);
			if (source != NULL && Tag != NULL) {
				Tag->Spring(TEVENT_DESTROYED, this);
			}
			if (Tag != NULL) {
				Tag->Spring(TEVENT_DESTROYED_ANY, this);
			}
			if (Tag != NULL) {
				Tag->Spring(TEVENT_DESTROYED_ANY_X, this);
			}
		}
	}
}


/// <summary>
/// Records the destruction of this unit.
/// This routine springs whatever destruction events are hanging off the unit's tag before
/// handing the kill on for the usual scoring bookkeeping.
/// </summary>
/// <param name="source">The object responsible for the kill, or NULL if there was none.</param>
void UnitClass::Record_The_Kill(TechnoClass * source)
{
	Spring_Destruction_Events(source);
	BASECLASS::Record_The_Kill(source);
}


/***********************************************************************************************
 * UnitClass::Mission_Attack -- AI for heading towards and firing upon target.                 *
 *                                                                                             *
 *    This AI routine handles heading to within range of the target and then firing upon       *
 *    it until it is destroyed. If the target is destroyed, then the unit will change          *
 *    missions to match its "idle mode" of operation (usually guarding).                       *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns with the delay before calling this routine again.                          *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/18/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
int UnitClass::Do_MISSION_ATTACK(void)
{
	return(BASECLASS::Do_MISSION_ATTACK());
}


/***********************************************************************************************
 * UnitClass::Weed_Load -- Determine the Weed load as a percentage.                            *
 *                                                                                             *
 *    Use this routine to determine what the Weed load is (as a floating point percentage).    *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns with the current "fullness" rating for the object.                         *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   03/17/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
double UnitClass::Weed_Load(void) const
{
	if (Class->IsToVeinHarvest) {
		return((double)Storage.Get_Total_Amount() / Class->Capacity);
	}
	return(0.0);
}


/// <summary>
/// Fetches the maximum speed this unit may travel at.
/// A limpet drone clamped to the vehicle drags its top speed down; otherwise this is the
/// normal speed for any foot object.
/// </summary>
int UnitClass::Get_Max_Speed(void) const
{
	int speed = BASECLASS::Get_Max_Speed();
	if (LimpetType.Any()) {
		speed = (int)(speed * LimpetSpeedFactor);
	}
	return(speed);
}


/// <summary>
/// Plans a route from the unit's destination cell to the given target. When the journey
/// crosses movement zones (under-bridge destinations, burrowable start or end cells,
/// bridge approaches), the intermediate travel legs (bridge entry/exit cells, zone
/// connection cells, nearest reachable cells) are queued in RouteQueue ahead of the
/// target itself. The first leg is then popped and returned as the immediate destination.
/// </summary>
/// <param name="object">The desired final movement target.</param>
/// <returns>The first leg of the planned route, or NULL if no route is possible.</returns>
AbstractClass * UnitClass::Plan_Route(AbstractClass const & object) const
{
	DynamicVectorClass<AbstractClass *> & route = ((UnitClass *)this)->RouteQueue;
	Referrers_Removed(this, route);
	route.Clear();

	bool onbridge = Is_Moving_Onto_Bridge();

	Cell from = Destination_Coord().As_Cell();

	bool canburrowfrom = Map[from].Can_Burrow_Here() || Get_Height_AGL() < 0;

	AbstractClass * dest = (AbstractClass *)&object;
	Cell to = dest->Center_Coord().As_Cell();

	CellClass * toptr = &Map[to];
	bool isunderbridgeto = toptr->IsUnderBridge;
	bool canburrowto = toptr->Can_Burrow_Here();

	if (onbridge) {
		if (isunderbridgeto) {
			Cell frombridge = Map.Get_Zone_Connection_Destination(from, to);
			Cell tobridge = Map.Get_Zone_Connection_Destination(to, to);

			if (Is_Route_Broken(frombridge, tobridge)) {
				Cell fromspot = Map.Nearby_Location(frombridge, SPEED_TRACK, Map.Get_Cell_Zone(frombridge), MZONE_NORMAL, false, Point2D(1, 1), false, true, true);
				Cell tospot = Map.Nearby_Location(tobridge, SPEED_TRACK, Map.Get_Cell_Zone(frombridge), MZONE_NORMAL, false, Point2D(1, 1), false, true, true);

				if (fromspot != CELL_NONE && tospot != CELL_NONE) {
					route.Add(&Map[fromspot]);
					route.Add(&Map[tospot]);

				} else if (Map.Is_Same_Cell_Zone(from, to, MZONE_NORMAL, true, true, false)) {
					if (frombridge != from) {
						route.Add(&Map[frombridge]);
					}
					route.Add(&Map[tobridge]);

				} else if (fromspot != CELL_NONE) {
					tospot = Map.Nearby_Location(to, SPEED_TRACK, -1, MZONE_NORMAL, true, Point2D(1, 1), false, false, true);
					if (tospot != CELL_NONE && fromspot != tospot) {
						route.Add(&Map[fromspot]);
						dest = &Map[tospot];
					} else {
						Cell fallback = Map.Nearby_Location(to, SPEED_TRACK, Map.Get_Cell_Zone(from, MZONE_NORMAL, true), MZONE_NORMAL, true, Point2D(1, 1), false, true, false);
						if (fallback == CELL_NONE || Get_Height_AGL() < 0) {
							return(NULL);
						}
						dest = &Map[fallback];
					}

				} else {
					Cell fallback = Map.Nearby_Location(to, SPEED_TRACK, Map.Get_Cell_Zone(from, MZONE_NORMAL, true), MZONE_NORMAL, true, Point2D(1, 1), false, true, false);
					if (fallback == CELL_NONE || Get_Height_AGL() < 0) {
						return(NULL);
					}
					dest = &Map[fallback];
				}

			} else {
				if (frombridge != from) {
					route.Add(&Map[frombridge]);
				}
				route.Add(&Map[tobridge]);
			}

		} else if (canburrowto) {
			Cell frombridge = Map.Get_Zone_Connection_Destination(from, to);

			if (Is_Route_Broken(frombridge, to)) {
				Cell fromspot = Map.Nearby_Location(frombridge, SPEED_TRACK, Map.Get_Cell_Zone(frombridge), MZONE_NORMAL, false, Point2D(1, 1), false, true, true);

				if (fromspot != CELL_NONE) {
					route.Add(&Map[fromspot]);

				} else if (Map.Is_Same_Cell_Zone(from, to, MZONE_NORMAL, true, false, false)) {
					if (frombridge != from) {
						route.Add(&Map[frombridge]);
					}

				} else {
					Cell fallback = Map.Nearby_Location(to, SPEED_TRACK, Map.Get_Cell_Zone(from, MZONE_NORMAL, true), MZONE_NORMAL, true, Point2D(1, 1), false, true, false);
					if (fallback == CELL_NONE || Get_Height_AGL() < 0) {
						return(NULL);
					}
					dest = &Map[fallback];
				}

			} else if (frombridge != from) {
				route.Add(&Map[frombridge]);
			}

		} else {
			Cell frombridge = Map.Get_Zone_Connection_Destination(from, to);

			if (Is_Route_Broken(frombridge, to)) {
				Cell fromspot = Map.Nearby_Location(frombridge, SPEED_TRACK, Map.Get_Cell_Zone(frombridge), MZONE_NORMAL, false, Point2D(1, 1), false, true, true);
				Cell tospot = Map.Nearby_Location(to, SPEED_TRACK, Map.Get_Cell_Zone(to), MZONE_NORMAL, false, Point2D(1, 1), false, true, true);

				if (fromspot != CELL_NONE && tospot != CELL_NONE) {
					route.Add(&Map[fromspot]);
					route.Add(&Map[tospot]);

				} else if (Map.Is_Same_Cell_Zone(from, to, MZONE_NORMAL, true, false, false)) {
					if (frombridge != from) {
						route.Add(&Map[frombridge]);
					}

				} else if (fromspot != CELL_NONE) {
					Cell altdest = Map.Nearby_Location(to, SPEED_TRACK, -1, MZONE_NORMAL, true, Point2D(1, 1), false, true, true);
					if (altdest != CELL_NONE && altdest != fromspot) {
						route.Add(&Map[fromspot]);
						dest = &Map[altdest];
					} else {
						Cell fallback = Map.Nearby_Location(to, SPEED_TRACK, Map.Get_Cell_Zone(from, MZONE_NORMAL, true), MZONE_NORMAL, true, Point2D(1, 1), false, true, false);
						if (fallback == CELL_NONE || Get_Height_AGL() < 0) {
							return(NULL);
						}
						dest = &Map[fallback];
					}

				} else {
					Cell fallback = Map.Nearby_Location(to, SPEED_TRACK, Map.Get_Cell_Zone(from, MZONE_NORMAL, true), MZONE_NORMAL, true, Point2D(1, 1), false, true, false);
					if (fallback == CELL_NONE || Get_Height_AGL() < 0) {
						return(NULL);
					}
					dest = &Map[fallback];
				}

			} else if (frombridge != from) {
				route.Add(&Map[frombridge]);
			}
		}

	} else if (canburrowfrom) {
		if (isunderbridgeto) {
			Cell tobridge = Map.Get_Zone_Connection_Destination(to, to);

			if (Is_Route_Broken(from, tobridge)) {
				Cell tospot = Map.Nearby_Location(tobridge, SPEED_TRACK, Map.Get_Cell_Zone(tobridge), MZONE_NORMAL, false, Point2D(1, 1), false, true, true);

				if (tospot != CELL_NONE) {
					route.Add(&Map[tospot]);

				} else if (Map.Is_Same_Cell_Zone(from, to, MZONE_NORMAL, false, true, false)) {
					if (tobridge != from) {
						route.Add(&Map[tobridge]);
					}

				} else {
					Cell altdest = Map.Nearby_Location(to, SPEED_TRACK, -1, MZONE_NORMAL, false, Point2D(1, 1), false, false, true);
					if (altdest != CELL_NONE) {
						dest = &Map[altdest];
					} else {
						Cell fallback = Map.Nearby_Location(to, SPEED_TRACK, Map.Get_Cell_Zone(from), MZONE_NORMAL, false, Point2D(1, 1), false, true, false);
						if (fallback == CELL_NONE || Get_Height_AGL() < 0) {
							return(NULL);
						}
						dest = &Map[fallback];
					}
				}

			} else if (tobridge != from) {
				route.Add(&Map[tobridge]);
			}

		} else if (!canburrowto && Is_Route_Broken(from, to)) {
			Cell tospot = Map.Nearby_Location(to, SPEED_TRACK, Map.Get_Cell_Zone(to), MZONE_NORMAL, false, Point2D(1, 1), false, true, true);

			if (tospot != CELL_NONE) {
				route.Add(&Map[tospot]);

			} else if (!Map.Is_Same_Cell_Zone(from, to, MZONE_NORMAL, true, true, false)) {
				Cell altdest = Map.Nearby_Location(to, SPEED_TRACK, -1, MZONE_NORMAL, false, Point2D(1, 1), false, false, true);
				if (altdest != CELL_NONE) {
					dest = &Map[altdest];
				} else {
					Cell fallback = Map.Nearby_Location(to, SPEED_TRACK, Map.Get_Cell_Zone(from), MZONE_NORMAL, false, Point2D(1, 1), false, false, false);
					if (fallback == CELL_NONE || Get_Height_AGL() < 0) {
						return(NULL);
					}
					dest = &Map[fallback];
				}
			}
		}

	} else if (isunderbridgeto) {
		Cell tobridge = Map.Get_Zone_Connection_Destination(to, to);

		if (Is_Route_Broken(from, tobridge)) {
			Cell fromspot = Map.Nearby_Location(from, SPEED_TRACK, Map.Get_Cell_Zone(from), MZONE_NORMAL, false, Point2D(1, 1), false, true, true);
			Cell tospot = Map.Nearby_Location(tobridge, SPEED_TRACK, Map.Get_Cell_Zone(tobridge), MZONE_NORMAL, false, Point2D(1, 1), false, true, true);

			if (fromspot != CELL_NONE && tospot != CELL_NONE) {
				route.Add(&Map[fromspot]);
				route.Add(&Map[tospot]);

			} else if (Map.Is_Same_Cell_Zone(from, to, MZONE_NORMAL, false, true, false)) {
				if (tobridge != from) {
					route.Add(&Map[tobridge]);
				}

			} else if (fromspot != CELL_NONE) {
				Cell altdest = Map.Nearby_Location(to, SPEED_TRACK, -1, MZONE_NORMAL, false, Point2D(1, 1), false, false, true);
				if (altdest != CELL_NONE && fromspot != altdest) {
					route.Add(&Map[fromspot]);
					dest = &Map[altdest];
				} else {
					Cell fallback = Map.Nearby_Location(to, SPEED_TRACK, Map.Get_Cell_Zone(from), MZONE_NORMAL, false, Point2D(1, 1), false, false, false);
					if (fallback == CELL_NONE || Get_Height_AGL() < 0) {
						return(NULL);
					}
					dest = &Map[fallback];
				}

			} else {
				Cell fallback = Map.Nearby_Location(to, SPEED_TRACK, Map.Get_Cell_Zone(from), MZONE_NORMAL, false, Point2D(1, 1), false, false, false);
				if (fallback == CELL_NONE || Get_Height_AGL() < 0) {
					return(NULL);
				}
				dest = &Map[fallback];
			}

		} else if (tobridge != from) {
			route.Add(&Map[tobridge]);
		}

	} else if (canburrowto) {
		if (Is_Route_Broken(from, to)) {
			Cell fromspot = Map.Nearby_Location(from, SPEED_TRACK, Map.Get_Cell_Zone(from), MZONE_NORMAL, false, Point2D(1, 1), false, true, true);

			if (fromspot != CELL_NONE) {
				route.Add(&Map[fromspot]);

			} else if (!Map.Is_Same_Cell_Zone(from, to, MZONE_NORMAL, false, false, false)) {
				Cell fallback = Map.Nearby_Location(to, SPEED_TRACK, Map.Get_Cell_Zone(from), MZONE_NORMAL, false, Point2D(1, 1), false, false, false);
				if (fallback == CELL_NONE || Get_Height_AGL() < 0) {
					return(NULL);
				}
				dest = &Map[fallback];
			}
		}

	} else {
		if (Is_Route_Broken(from, to)) {
			Cell fromspot = Map.Nearby_Location(from, SPEED_TRACK, Map.Get_Cell_Zone(from), MZONE_NORMAL, false, Point2D(1, 1), false, true, true);
			Cell tospot = Map.Nearby_Location(to, SPEED_TRACK, Map.Get_Cell_Zone(to), MZONE_NORMAL, false, Point2D(1, 1), false, true, true);

			if (fromspot != CELL_NONE && tospot != CELL_NONE) {
				route.Add(&Map[fromspot]);
				route.Add(&Map[tospot]);

			} else if (!Map.Is_Same_Cell_Zone(from, to, MZONE_NORMAL, true, true, false)) {
				if (fromspot != CELL_NONE) {
					Cell altdest = Map.Nearby_Location(to, SPEED_TRACK, -1, MZONE_NORMAL, false, Point2D(1, 1), false, false, true);
					if (altdest != CELL_NONE && fromspot != altdest) {
						route.Add(&Map[fromspot]);
						dest = &Map[altdest];
					} else {
						Cell fallback = Map.Nearby_Location(to, SPEED_TRACK, Map.Get_Cell_Zone(from), MZONE_NORMAL, false, Point2D(1, 1), false, false, false);
						if (fallback == CELL_NONE || Get_Height_AGL() < 0) {
							return(NULL);
						}
						dest = &Map[fallback];
					}
				} else {
					Cell fallback = Map.Nearby_Location(to, SPEED_TRACK, Map.Get_Cell_Zone(from), MZONE_NORMAL, false, Point2D(1, 1), false, false, false);
					if (fallback == CELL_NONE || Get_Height_AGL() < 0) {
						return(NULL);
					}
					dest = &Map[fallback];
				}
			}
		}
	}

	route.Add(dest);
	Referrer_Added(this, dest);
	AbstractClass * next = RouteQueue[0];
	Referrer_Removed(this, route[0]);
	route.Delete_Index(0);
	return(next);
}


/// <summary>
/// Determines whether a clean direct route exists between two cells, or whether route
/// planning must insert intermediate travel legs. The route is considered broken if the
/// cells are in different movement zones, if the unit is underground, if distant cells
/// fall outside the local radar, or if a trial path walk between them fails. Identical
/// and adjacent cell pairs are never considered broken.
/// </summary>
/// <param name="from">Starting cell.</param>
/// <param name="to">Ending cell.</param>
/// <returns>true if there is no clean direct route between the cells.</returns>
bool UnitClass::Is_Route_Broken(Cell const & from, Cell const & to) const
{
	if (HeightAGL >= 0 && Map.Is_Same_Cell_Zone(from, to, MZONE_NORMAL, 0, 0, 0)) {
		if (from == to) {
			return(false);
		}
		int dist = std::max(abs(to.X - from.X), abs(to.Y - from.Y));
		if (dist == 1) {
			return(false);
		}
		if (dist >= 12 || !Map.In_Local_Radar(from) || !Map.In_Local_Radar(to)) {
			return(true);
		}
		return(Search.Test_Cell_Walk(from, to, this, false, Map[to].IsUnderBridge, MZONE_NORMAL) > 15);
	}
	return(true);
}


/// <summary>
/// Changes ownership of this unit to the house specified.
/// A vehicle that has another following it takes its follower along, so that a captured
/// pair does not end up split between two houses.
/// </summary>
/// <param name="house">The house that is to take ownership of this unit.</param>
/// <returns>bool; Did ownership actually change hands?</returns>
bool UnitClass::Captured(HouseClass * house)
{
	if (house != House) {
		UnitClass * follower = FollowingMe;
		IsFollowing = NULL;

		if (follower != NULL) {
			follower->Captured(house);
			Set_Ref(this, FollowingMe, follower);
			follower->IsFollowing = true;
		}

		return(BASECLASS::Captured(house));
	}
	return(false);
}


/// <summary>
/// Is the vehicle this one, or one of those behind it? The code that walks a train of vehicles needs it to end, so no
/// vehicle may come to follow one that is already behind it.
/// </summary>
bool UnitClass::Is_Followed_By(UnitClass const * vehicle) const
{
	UnitClass const * tail = this;
	while (tail != NULL && tail != vehicle) {
		tail = tail->FollowingMe;
	}
	return(tail != NULL);
}


/// <summary>
/// Makes a vehicle follow this one, in place of the one that did, and away from the one it followed.
/// </summary>
/// <returns>bool; Was it done? It is not when the two would follow each other in a circle.</returns>
bool UnitClass::Set_Follower(UnitClass * follower)
{
	if (follower->Is_Followed_By(this)) {
		return(false);
	}
	if (FollowingMe != NULL) {
		FollowingMe->IsFollowing = false;
		Set_Ref(this, FollowingMe, NULL);
	}
	for (int index = 0; index < Units.Count(); index++) {
		if (Units[index]->FollowingMe == follower) {
			Set_Ref(Units[index], Units[index]->FollowingMe, NULL);
		}
	}
	Set_Ref(this, FollowingMe, follower);
	follower->IsFollowing = true;
	return(true);
}


/// <summary>
/// Gives this unit to another house as UnitClass::SetOwningHouse (0x7463A0) does. A unit with a
/// follower takes the follower along first, so the pair stays with one house.
/// </summary>
/// <param name="newowner">The house that takes the unit.</param>
/// <param name="announce">Is the change announced? Passed on to the base class.</param>
/// <returns>bool; Did ownership actually change hands?</returns>
bool UnitClass::Set_Owning_House(HouseClass * newowner, bool announce)
{
	if (newowner == NULL || newowner == House) {
		return(false);
	}
	UnitClass * follower = FollowingMe;
	IsFollowing = false;
	if (follower != NULL) {
		follower->Set_Owning_House(newowner, true);
		Set_Ref(this, FollowingMe, follower);
		follower->IsFollowing = true;
	}
	return(BASECLASS::Set_Owning_House(newowner, announce));
}


/// <summary>
/// Is this object treated as a vehicle by the rest of the game?
/// Some unit types -- visceroids and their kin -- are units only as a convenience and
/// should not be counted or handled as vehicles.
/// </summary>
/// <returns>bool; Should this object be considered a vehicle?</returns>
bool UnitClass::Considered_Vehicle(void) const
{
	return(!Class->IsNonVehicle);
}


/// <summary>
/// Discharges this unit's stored EM pulse charge.
/// This routine is used by the mobile EM pulse cannon once it has built up a full charge.
/// The pulse goes off at the vehicle's own position and the charge is spent.
/// </summary>
void UnitClass::EMPulse_Blast(void)
{
	if (!Is_Immobilized() && Charge >= Class->MaxCharge) {
		// Looked up, not created: nothing reads a weapon made after the rules load, so its section would be ignored.
		WeaponTypeClass const * weapon = WeaponTypeClass::Find_Declared("MobileEMPulseWeapon");
		if (weapon != NULL && weapon->Bullet != NULL && weapon->WarheadPtr != NULL) {
			CellClass * cptr = &Map[Center_Coord().As_Cell()];
			BulletClass * bullet = Create_Bullet(weapon->Bullet, cptr, this, weapon->Attack, weapon->WarheadPtr, 1234, weapon->IsBright);
			if (bullet != NULL) {
				bullet->Set_Coord(PositionCoord);
				bullet->Bullet_Explodes(true);
				bullet->Delete_Me();
			}
		}
		Charge = 0;
	}
}


/// <summary>
/// Ends a crashing vehicle that has reached the ground (UnitClass notice 0x117C, 0x746100).
/// A BalloonHover type sets off its death weapon, any other type explodes with its Explosion
/// and DestroyAnim, and the vehicle is then removed. Nothing under it is crushed.
/// </summary>
void UnitClass::Land_Crashed(void)
{
	DebugString("Crash: %s lands at %d,%d\n", Class->Name(), Get_Cell().X, Get_Cell().Y);
	if (Class->IsBalloonHover) {
		Fire_Death_Weapon();
	} else {
		Explode();
	}
	Delete_Me();
}


/// <summary>
/// Creates the explosion that accompanies this unit's destruction.
/// A loaded harvester adds a blast in proportion to the Tiberium it was carrying, and a
/// sufficiently sturdy vehicle will rock the screen on its way out.
/// </summary>
void UnitClass::Explode(void)
{
	TypeList<AnimTypeClass const *> const & explosion = Class->Explosion_Set();
	if (explosion.Count() > 0) {
		AnimTypeClass const * anim = explosion.Pick(Scen->RandomNumber);

		/*
		**	SSM launchers will really explode big if they are carrying
		**	missiles at the time of the explosion.
		*/
		if (Class->IsExploding || Has_Ability(ABILITY_EXPLODES)) {
			if (Class->MaxAmmo == -1 || Ammo > 0) {
				anim = explosion[explosion.Count() - 1];
			}
		}

		new AnimClass(anim, PositionCoord);

		/*
		**	Harvesters explode with a force equal to the amount of
		**	Tiberium they are carrying.
		*/
		if (Storage.Get_Total_Amount() > 0 && Rule->IsExplosiveHarvester && !Scen->Special.IsHarvesterImmune) {
			int power = 0;
			for (int i = 0; i < Tiberiums.Count(); i++) {
				power += Storage.Get_Amount(i) * Tiberiums[i]->Power;
			}
			// Ares rules deal the blast through TiberiumExplosiveWarhead and its own CellSpread, and only a positive one.
			if (!Are_Ares_Rules()) {
				Wide_Area_Damage(PositionCoord, CELL_LEPTON * 1.5, power, this, Rule->C4Warhead);
			} else {
				if (Rule->TiberiumExplosiveAnim != NULL) {
					new AnimClass(Rule->TiberiumExplosiveAnim, PositionCoord);
				}
				if (Rule->TiberiumExplosiveWarhead != NULL && power > 0) {
					Explosion_Damage(PositionCoord, power, this, Rule->TiberiumExplosiveWarhead);
				}
			}
		}

		/*
		**	Very strong units that have an explosion will also rock the
		**	screen when they are destroyed.
		*/
		if (Class->MaxStrength > Rule->ShakeScreen) {
			int shakes = Class->MaxStrength / (Rule->ShakeScreen / 2) + 3;
			shakes = std::min(shakes, 6);
			Shake_The_Screen(shakes);
		}
	}

	// Plays with or without an Explosion list; gamemd (0x738680) draws this pick after the explosion effects.
	if (Class->DestroyAnim.Count() > 0) {
		AnimClass * const wreck = new AnimClass(Wreck_Anim(*this), PositionCoord);
		wreck->Set_Invoker(this);
		if (wreck->Class->CreateUnit.Type != NULL) {
			wreck->OwnerHouse = (HousesType)House->HeapID;
			wreck->IsFromDeathUnit = true;
			wreck->DeathFacing = PrimaryFacing.Current().As_Dir256();
			wreck->DeathHasTurret = Class->IsTurretEquipped;
			wreck->DeathTurretFacing = SecondaryFacing.Current().As_Dir256();
		}
	}
}


/// <summary>
/// Is this unit unable to move?
/// A vehicle that is playing out its death throes is immobilized on top of all the usual
/// reasons that apply to any foot object.
/// </summary>
/// <returns>bool; Is the unit prevented from moving?</returns>
bool UnitClass::Is_Immobilized(void) const
{
	return(DeathCounter != -1 || BASECLASS::Is_Immobilized());
}


ClassID UnitClass::Class_ID(void) const
{
	return(ClassID_UnitClass);
}


/// <summary>
/// Fetches the RTTI type of this object.
/// </summary>
/// <returns>Returns with RTTI_UNIT.</returns>
RTTIType UnitClass::Fetch_RTTI(void) const
{
	return(RTTI_UNIT);
}


/// <summary>
/// Fetches the displayable name of this unit.
/// </summary>
/// <returns>Returns with a pointer to the name to present to the player.</returns>
char const * UnitClass::Full_Name(void) const
{
	return(Class->Full_Name());
}


/// <summary>
/// Fetches the direction this unit's weapon is pointing.
/// This routine returns the turret facing for a turreted vehicle and the body facing for
/// everything else, so a caller need not know which kind of unit it is dealing with.
/// </summary>
/// <returns>Returns with the direction the unit is currently aiming.</returns>
DirType UnitClass::Turret_Facing(void) const
{
	if (Class->IsTurretEquipped) {
		return(SecondaryFacing.Current());
	} else {
		return(PrimaryFacing.Current());
	}
}


/// <summary>
/// Turns this vehicle into another vehicle type where it stands, as FootClass::Convert_Class describes.
/// </summary>
/// <returns>bool; Did the vehicle change type?</returns>
bool UnitClass::Convert_To(UnitTypeClass const * type)
{
	return(Convert_Class(type, [](FootClass & self, TechnoTypeClass const * to) {
		static_cast<UnitClass &>(self).Class = const_cast<UnitTypeClass *>(static_cast<UnitTypeClass const *>(to));
	}));
}


/// <summary>
/// Deploys or packs up a simple deployer where it stands (the unload mission of an
/// IsSimpleDeployer unit): a DeployToLand unit in the air lands first, the DeployingAnim plays
/// in the unit's place, backward when it packs up, and the unit then returns to guard.
/// </summary>
int UnitClass::Simple_Deploy_AI(void)
{
	switch (Status) {
		case 0:
			// UnitClass::Deploy (0x739AC0) starts the landing of an airborne DeployToLand unit whether or not its locomotor still has a move;
			// a hovering jumpjet keeps its moving flag, so waiting for it to stop would keep the unit in the air.
			if (!IsSimpleDeployed && Class->IsDeployToLand && HeightAGL > 0) {
				IsLandingToDeploy = true;
				Assign_Target(NULL);
				if (NavCom == NULL) {
					Assign_Destination(&Map[Get_Cell()]);
				}
				return(5);
			}
			// Undeploy waits for nothing. A jumpjet that has landed to deploy keeps its own cell as its destination, and counts as moving for good.
			if (!IsSimpleDeployed && Locomotion->Is_Moving()) {
				return(5);
			}
			// A vehicle with DeployDir or DeployingAnims (Phobos) turns first.
			if (!IsSimpleDeployed) {
				std::optional<Dir256> const facing = Deploy_Facing();
				if (facing && PrimaryFacing.Current().As_Dir8() != DirType(*facing).As_Dir8()) {
					if (!PrimaryFacing.Is_Rotating()) {
						Locomotion->Do_Turn(DirType(*facing));
					}
					return(1);
				}
			}
			if (AnimTypeClass const * const deploying = Deploying_Anim()) {
				bool const is_reversed = IsSimpleDeployed && Class->Unit.Deploy.IsUndeployReversed;
				AnimClass * anim = new AnimClass(deploying, Center_Coord());
				anim->Set_Invoker(this);
				// The unit's DeployAnim takes its GetRemapColour drawer, its Palette= or its house colors (UnitClass::Deploy 0x739AC0, Undeploy 0x739CD0).
				if (Class->Unit.Deploy.IsAnimInUnitColors) {
					anim->AlternativeDrawer = Remap_Converter();
					anim->AlternativeBrightness = Map[Get_Cell()].Brightness;
				}
				if (is_reversed) {
					anim->Play_Backward();
				}
				// The unit steps its animation value once per Rate frames from Start. Deploy ends after End-1 steps,
				// undeploy after End-2 (UnitClass::Deploy 0x739AC0, Undeploy 0x739CD0).
				int const steps = deploying->Stages - (is_reversed ? 2 : 1);
				SimpleDeployFrame = Frame + std::max(steps, 0) * std::max(deploying->Delay, 1);
			} else if (Class->Unit.Deploy.IsDeployingEmpty) {
				// Without an animation the deploying is marked all the same, so Mission_Unload does not take it for an unloading that goes on.
				SimpleDeployFrame = Frame;
			}
			// As UnitClass::Deploy (0x739AC0) and Undeploy (0x739CD0).
			Sound_Effect(IsSimpleDeployed ? Class->AuxSound2 : Class->AuxSound1, Center_Coord());
			Status = 1;
			return(1);

		case 1:
			if (SimpleDeployFrame != -1 && Frame < SimpleDeployFrame) {
				return(1);
			}
			SimpleDeployFrame = -1;
			IsSimpleDeployed = !IsSimpleDeployed;
			DebugString("Deploy: %s %s\n", Class->Name(), IsSimpleDeployed ? "deploys" : "packs up");
			Mark(MARK_CHANGE);
			Change_Ammo_On_Deploy(IsSimpleDeployed && Class->ConvertDeploy != NULL ? Class->ConvertDeploy : Class);
			// A vehicle with Convert.Deploy becomes that type as it finishes deploying, and stands undeployed as the new type.
			if (IsSimpleDeployed && Class->ConvertDeploy != NULL && Convert_To(Class->ConvertDeploy)) {
				IsSimpleDeployed = false;
			}
			Assign_Mission(MISSION_GUARD);
			// As UnitClass::Undeploy (0x739CD0): a DeployToLand unit that packs up moves to a nearby cell, which takes it off the ground.
			if (!IsSimpleDeployed && Class->IsDeployToLand) {
				Assign_Destination(&Map[Nearby_Location(this)]);
				// The move keeps the unload mission from committing to guard, so this state waits instead of packing again.
				Status = 2;
			}
			return(1);
	}
	return(1);
}


// Whether passengers may leave onto water: the type's AmphibiousUnload, or the general one when the type does not set it.
bool UnitClass::Is_Amphibious_Unload(void) const
{
	return(Class->AmphibiousUnload != -1 ? Class->AmphibiousUnload != 0 : Rule->IsAmphibiousUnload);
}


/// <summary>
/// The speed type that decides which cells passengers can leave onto: foot, or the first passenger's own when this is an
/// AmphibiousUnload transport.
/// </summary>
SpeedType UnitClass::Unload_Speed(void) const
{
	if (Is_Amphibious_Unload() && Cargo.Attached_Object() != NULL && Cargo.Attached_Object()->Is_Foot()) {
		return(((FootClass const *)Cargo.Attached_Object())->TClass->Speed);
	}
	return(SPEED_FOOT);
}


/// <summary>
/// Finds a land cell a flying unit can come down on among the
/// eight cells around it. A cell fits when it is land, not under a bridge, open to the unit and holds no other object.
/// </summary>
/// <returns>Cell; The landing cell, or CELL_NONE when none of those cells fits.</returns>
Cell UnitClass::Nearby_Landing_Cell(void) const
{
	auto const fits = [this](Cell const & cell) {
		CellClass * cellptr = &Map[cell];
		if (!May_Simple_Deploy(*cellptr, false, true) || cellptr->IsUnderBridge) {
			return(false);
		}
		if (Can_Enter_Cell(cellptr) != MOVE_OK) {
			return(false);
		}
		return(cellptr->Cell_Techno(Point2D(0, 0), false, this) == NULL);
	};

	Cell const here = Get_Cell();
	for (FacingType face = FACING_N; face < FACING_COUNT; face++) {
		Cell const cell = Adjacent_Cell(here, face);
		if (fits(cell)) {
			return(cell);
		}
	}
	return(CELL_NONE);
}
