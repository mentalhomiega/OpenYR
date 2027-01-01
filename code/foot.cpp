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

/* $Header: /CounterStrike/FOOT.CPP 2     3/06/97 1:46p Joe_bostic $ */
/***********************************************************************************************
 ***              C O N F I D E N T I A L  ---  W E S T W O O D  S T U D I O S               ***
 ***********************************************************************************************
 *                                                                                             *
 *                 Project Name : Command & Conquer                                            *
 *                                                                                             *
 *                    File Name : FOOT.CPP                                                     *
 *                                                                                             *
 *                   Programmer : Joe L. Bostic                                                *
 *                                                                                             *
 *                   Start Date : April 22, 1994                                               *
 *                                                                                             *
 *                  Last Update : October 5, 1996 [JLB]                                        *
 *                                                                                             *
 *---------------------------------------------------------------------------------------------*
 * Functions:                                                                                  *
 *   FootClass::AI -- Handle general movement AI.                                              *
 *   FootClass::Active_Click_With -- Initiates attack or move according to target clicked on.  *
 *   FootClass::Active_Click_With -- Performs action as a result of left mouse click.          *
 *   FootClass::Adjust_Dest -- Adjust candidate movement cell to account for formation.        *
 *   FootClass::Approach_Target -- Sets the navigation computer to approach target object.     *
 *   FootClass::Assign_Destination -- Assigns specified destination to NavCom.                 *
 *   FootClass::Basic_Path -- Finds the basic path for a ground object.                        *
 *   FootClass::Body_Facing -- Set the body rotation/facing.                                   *
 *   FootClass::Can_Demolish -- Checks to see if this object can be sold back.                 *
 *   FootClass::Can_Enter_Cell -- Checks to see if the object can enter cell specified.        *
 *   FootClass::Clear_Navigation_List -- Clears out the navigation queue.                      *
 *   FootClass::Death_Announcement -- Announces the death of a unit.                           *
 *   FootClass::Debug_Dump -- Displays the status of the FootClass to the mono monitor.        *
 *   FootClass::Detach -- Detaches a target from tracking systems.                             *
 *   FootClass::Detach_All -- Removes this object from the game system.                        *
 *   FootClass::Enters_Building -- When unit enters a building for some reason.                *
 *   FootClass::FootClass -- Normal constructor for the foot class object.                     *
 *   FootClass::Greatest_Threat -- Fetches the greatest threat to this object.                 *
 *   FootClass::Handle_Navigation_List -- Processes the navigation queue.                      *
 *   FootClass::Is_Allowed_To_Leave_Map -- Checks to see if it can leave the map and the game. *
 *   FootClass::Is_On_Priority_Mission -- Checks to see if this object should be given priority*
 *   FootClass::Is_Recruitable -- Determine if this object is recruitable as a team members.   *
 *   FootClass::Likely_Coord -- Fetches the coordinate the object will be at shortly.          *
 *   FootClass::Mark -- Unit interface to map rendering system.                                *
 *   FootClass::Mission_Attack -- AI for heading towards and firing upon target.               *
 *   FootClass::Mission_Capture -- Handles the capture mission.                                *
 *   FootClass::Mission_Enter -- Enter (cooperatively) mission handler.                        *
 *   FootClass::Mission_Guard_Area -- Causes unit to guard an area about twice weapon range.   *
 *   FootClass::Mission_Hunt -- Handles the default hunt order.                                *
 *   FootClass::Mission_Move -- AI process for moving a vehicle to its destination.            *
 *   FootClass::Mission_Retreat -- Handle reatreat from map mission for mobile objects.        *
 *   FootClass::Offload_Tiberium_Bail -- Fetches the Tiberium to offload per step.             *
 *   FootClass::Override_Mission -- temporarily overrides a units mission                      *
 *   FootClass::Per_Cell_Process -- Perform action based on once-per-cell condition.           *
 *   FootClass::Queue_Navigation_List -- Add a target to the objects navigation list.          *
 *   FootClass::Receive_Message -- Movement related radio messages are handled here.           *
 *   FootClass::Rescue_Mission -- Calls this unit to the rescue.                               *
 *   FootClass::Restore_Mission -- Restores an overridden mission                              *
 *   FootClass::Sell_Back -- Causes this object to be sold back.                               *
 *   FootClass::Set_Speed -- Initiate unit movement physics.                                   *
 *   FootClass::Sort_Y -- Determine the sort coordinate for foot class objects.                *
 *   FootClass::Start_Driver -- This starts the driver heading to the destination desired.     *
 *   FootClass::Stop_Driver -- This routine clears the driving state of the object.            *
 *   FootClass::Stun -- Prepares a ground travelling object for removal.                       *
 *   FootClass::Take_Damage -- Handles taking damage to this object.                           *
 *   FootClass::Unlimbo -- Unlimbos object and performs special fixups.                        *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */

#include "always.h"
#include "pathahead.h"
#include "perfstat.h"

#include "firingreach.h"
#include "foot.h"

#include "mapparse.h"
#include "tag.h"
#include "tagtype.h"

#include "_astar.h"
#include "_bench.h"
#include "_convert.h"
#include "_keyboar.h"
#include "_map.h"
#include "_rect.h"
#include "_rtti.h"
#include "_rules.h"
#include "_surface.h"
#include "_tactica.h"
#include "_uicontrol.h"
#include "actionline.h"
#include "aircraft.h"
#include "anim.h"
#include "armortypes.h"
#include "astar.h"
#include "bench.h"
#include "building.h"
#include "builtype.h"
#include "ccrand.h"
#include "objectkeyrules.h"
#include "cell.h"
#include "convert.h"
#include "ddist.h"
#include "gmmath.h"
#include "goptions.h"
#include "house.h"
#include "incdec.h"
#include "infantry.h"
#include "infatype.h"
#include "inline.h"
#include "ion.h"
#include "ipiggy.h"
#include "loco.h"
#include "teleport.h"
#include "mono.h"
#include "partsys.h"
#include "revent.h"
#include "radsite.h"
#include "rules.h"
#include "saveload.h"
#include "savestream.h"
#include "session.h"
#include "swizzle.h"
#include "syncrechook.h"
#include "tactical.h"
#include "team.h"
#include "tracker.h"
#include "tube.h"
#include "uicontrol.h"
#include "dbgprint.h"
#include "drive.h"
#include "economyrules.h"
#include "houstype.h"
#include "productionrules.h"
#include "scenario.h"
#include "tiberium.h"
#include "jumpjet.h"
#include "phobosrules.h"
#include "phobostechno.h"
#include "phobosupkeep.h"
#include "unit.h"
#include "walk.h"
#include "unittype.h"
#include "vein.h"
#include "veteranrules.h"
#include "voc.h"
#include "vox.h"
#include "waypoint.h"
#include "warhead.h"
#include "weapon.h"
#include "xsurface.h"

#include "bench.hh"
#include "color.hh"
#include "tube.hh"
#include "autotest.h"
#include "dbgprint.h"

#include <algorithm>
#include <cstring>
#include <intrin.h>
#include <iterator>


DynamicVectorClass<FootClass *> Feet;

/***********************************************************************************************
 * FootClass::FootClass -- Default constructor for foot class objects.                         *
 *                                                                                             *
 *    This is the default constructor for FootClass objects. It sets the foot class values to  *
 *    their default starting settings.                                                         *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   11/23/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
FootClass::FootClass(HouseClass * house) :
	BASECLASS(house),
	IsToScatter(false),
	IsScanLimited(false),
	IsInitiated(false),
	IsNewNavCom(false),
	IsPlanningToLook(false),
	SightTimer(0),
	IsDeploying(false),
	IsLocomotorProcessing(false),
	IsPiggybackEndPending(false),
	IsLocomotorReplacePending(false),
	WasSinking(false),
	ChronoArrivalHold(0),
	AttackMoveFollowers(0),
	MegaMission(MISSION_NONE),
	MegaTarget(NULL),
	MegaDestination(NULL),
	IsAttackMoveTargetTaken(false),
	MoveSoundHandle(),
	IsMoveSoundPlaying(false),
	MoveSoundDelay(0),
	MoveSoundVoc(VOC_NONE),
	SensorCell(CELL_NONE),
	SensorHouse(NULL),
	SensorRadius(0),
	IsFiring(false),
	IsRotating(false),
	IsUnloading(false),
	IsNavQueueLoop(false),
	IsScattering(false),
	IsIdle(false),
	IsPlanRunning(false),
	IsPlanAdvanceDeferred(false),
	IsTiberiumCellEntered(false),
	PlannedRunningOrder(),
	HasPlannedRunningOrder(false),
	PlannedLoopLead(-1),
	PlannedCommittedLead(-1),
	IsPlannedRunningInLoop(false),
	IsAdvancingPlan(false),
	IonBlastYDrawOffset(0),
	IsCrushing(false),
	IsOccupyingCell(true),
	IsToPathAroundBlockage(false),
	IsDroppedFromTeam(false),
	IsToEnterBioReactor(false),
	IsToEnterBattleBunker(false),
	IsToGarrisonStructure(false),
	RetryLogCell(-1, -1),
	RetryLogCount(0),
	CurrentPath(PATH_NONE),
	WaypointOffsetCell(0,0),
	WaypointTargetCell(0,0),
	ThreatAvoidanceCoefficient(0),
	TotalFramesWalked(0),
	LastPathingCell(0,0),
	LastAdjacencyCell(0,0),
	LastTubeCoord(0,0,0),
	Speed(0),
	SpeedBias(1),
	NavCom(NULL),
	SuspendedNavCom(NULL),
	Team(0),
	Member(0),
	PatrolCell(0),
	PathDelay(0),
	TryTryAgain(PATH_RETRY),
	BaseAttackTimer(0),
	HeadToCoord(COORD_NONE),
	CurrentTube(-1),
	CurrentTubeDir(0),
	NextWaypoint(0)
{
	std::fill(std::begin(Path), std::end(Path), FACING_NONE);
	PlannedLeg = TargetClass();
	Feet.Add(this);
	TeamPtrTracker.Add(this);
}


/// <summary>
/// Destroys the object and unlinks it from the game.
/// This routine will resign the object from whatever team it belongs to and then remove it
/// from the global foot and team trackers.
/// </summary>
FootClass::~FootClass(void)
{
	// A sound still playing when the object is removed stops with it, as gamemd's AudioController destructor does.
	MoveSoundHandle.Stop();
	if (Team != NULL && GameActive) {
		Team->Remove(this);
	}

	Feet.Delete(this);
	TeamPtrTracker.Delete(this);
	Path_Ahead_Forget(this);
};


#ifdef _DEBUG
/***********************************************************************************************
 * FootClass::Debug_Dump -- Displays the status of the FootClass to the mono monitor.          *
 *                                                                                             *
 *    This routine is used to output the current status of the foot class to the mono          *
 *    monitor. Through this display bugs may be tracked down or eliminated.                    *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/02/1994 JLB : Created.                                                                 *
 *   07/04/1995 JLB : Handles aircraft special case.                                           *
 *=============================================================================================*/
void FootClass::Debug_Dump(MonoClass * mono) const
{
	mono->Fill_Attrib(53, 13, 12, 1, IsInitiated ? MonoClass::INVERSE : MonoClass::NORMAL);
	mono->Fill_Attrib(1, 18, 12, 1, IsPlanningToLook ? MonoClass::INVERSE : MonoClass::NORMAL);
	mono->Fill_Attrib(53, 14, 12, 1, IsDeploying ? MonoClass::INVERSE : MonoClass::NORMAL);
	mono->Fill_Attrib(53, 15, 12, 1, IsFiring ? MonoClass::INVERSE : MonoClass::NORMAL);
	mono->Fill_Attrib(53, 16, 12, 1, IsRotating ? MonoClass::INVERSE : MonoClass::NORMAL);
	mono->Fill_Attrib(53, 18, 12, 1, IsUnloading ? MonoClass::INVERSE : MonoClass::NORMAL);

	mono->Set_Cursor(45, 1);mono->Printf("%02X", Speed);
	if (NavCom) {
		mono->Set_Cursor(29, 5);
		mono->Printf("%08X", NavCom);
	}
	if (SuspendedNavCom) {
		mono->Set_Cursor(38, 5);
		mono->Printf("%08X", SuspendedNavCom);
	}

	if (Team) Team->Debug_Dump(mono);
	if (Group != 255) {
		mono->Set_Cursor(59, 1);mono->Printf("%d", Group);
	}

	static char	const * _p2c[9] = {"-","0","1","2","3","4","5","6","7"};
	for (int index = 0; index < std::min(12, ARRAY_SIZE(Path)); index++) {
		mono->Set_Cursor(54+index, 3);
		mono->Printf("%s", _p2c[((abs((int)Path[index]+1)) % ARRAY_SIZE(_p2c))]);
	}
	mono->Set_Cursor(72, 3);mono->Printf("%4d", (int)PathDelay);
	mono->Set_Cursor(67, 3);mono->Printf("%3d", TryTryAgain);
	if (HeadToCoord != COORD_NONE) {
		mono->Set_Cursor(54, 5);mono->Printf("%5d,%5d,%3d", HeadToCoord.X, HeadToCoord.Y, HeadToCoord.Z);
	}

	BASECLASS::Debug_Dump(mono);
}
#endif


/***********************************************************************************************
 * FootClass::Set_Speed -- Initiate unit movement physics.                                     *
 *                                                                                             *
 *    This routine is used to set a unit's velocity control structure.                         *
 *    The game will then process the unit's movement during the momentum                       *
 *    physics calculation.                                                                     *
 *                                                                                             *
 * INPUT:   unit  -- Pointer to the unit to alter.                                             *
 *                                                                                             *
 *          speed -- Throttle setting (0=stop, 255=full throttle).                             *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/07/1992 JLB : Created.                                                                 *
 *   09/24/1993 JLB : Revised for faster speed.                                                *
 *   04/02/1994 JLB : Revised for new system.                                                  *
 *   04/15/1994 JLB : Converted to member function.                                            *
 *   07/21/1994 JLB : Simplified.                                                              *
 *=============================================================================================*/
void FootClass::Set_Speed(double speed)
{
	if (speed >= 1.0) {
		speed = 1.0;
	} else if (speed <= 0.0) {
		speed = 0.0;
	}

	Speed = speed;
}


/***********************************************************************************************
 * FootClass::Mark -- Unit interface to map rendering system.                                  *
 *                                                                                             *
 *    This routine is the interface function for units as they relate to                       *
 *    the map rendering system. Whenever a unit's imagery changes, this                        *
 *    function is called.                                                                      *
 *                                                                                             *
 * INPUT:   mark  -- Type of image change (MARK_UP, _DOWN, _CHANGE)                            *
 *             MARK_UP  -- Unit is removed.                                                    *
 *             MARK_CHANGE -- Unit alters image but doesn't move.                              *
 *             MARK_DOWN -- Unit is overlaid onto existing icons.                              *
 *                                                                                             *
 * OUTPUT:  bool; Did the marking operation succeed? Failure could be the result of marking    *
 *                down when it is already down, or visa versa.                                 *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/14/1991 JLB : Created.                                                                 *
 *   04/15/1994 JLB : Converted to member function.                                            *
 *   12/23/1994 JLB : Performs low level check before processing.                              *
 *=============================================================================================*/
bool FootClass::Mark(MarkType mark)
{
	assert(this != NULL);

	if (mark == MARK_CHANGE) {
		return(true);
	}

	if (BASECLASS::Mark(mark)) {
		if (In_Which_Layer() == LAYER_GROUND) {

			Cell cell = Get_Cell();

			/*
			**	Inform the map of the refresh, occupation, and overlap
			**	request.
			*/
			switch (mark) {
				case MARK_UP:
					Map.Pick_Up(cell, this);
					break;

				case MARK_DOWN:
				case MARK_DOWN_FORCED:
					Map.Place_Down(cell, this);
					break;
			}
		}
		return(true);
	}
	return(false);
}


/// <summary>
/// Determines if the specified location shares this object's destination zone.
/// This routine is consulted before an object commits to a journey, so that it does not set
/// off toward somewhere its locomotor could never actually walk or drive to. An object with
/// no movement zone restriction always answers yes.
/// </summary>
/// <param name="coord">The location to compare against this object's destination.</param>
/// <returns>bool; Are the two locations in the same movement zone?</returns>
bool FootClass::Is_In_Same_Zone(Coord const & coord) const
{
	MZoneType zone = TClass->MZone;
	if (zone == MZONE_NONE) {
		return(true);
	}

	Cell cell1 = coord.As_Cell();

	if (cell1 == CELL_NONE) {
		return(false);
	}

	// The zone of the cell this foot is stepping into, or of its own cell when it stands still, is compared with the zone
	// of the given cell (FootClass::IsInSameZoneAsCoords, 0x4D3810). FootClass::GetDestination (0x4DBDF0) asks the locomotor
	// for Head_To_Coord, not for the end of the journey.
	return(Map.Is_Same_Cell_Zone(Destination_Coord().As_Cell(), cell1, zone, Is_Moving_Onto_Bridge(), Map[cell1].IsUnderBridge, Is_Allowed_To_Leave_Map()));
}


void FootClass::Late_Move_Start(bool step_flag)
{
	if (!IsActive || IsInLimbo || Locomotion == NULL || IsSinking || IsFalling) {
		return;
	}
	IsLocomotorProcessing = true;
	if (WalkLocomotionClass * walk = dynamic_cast<WalkLocomotionClass *>(Locomotion.get())) {
		walk->Late_Start(step_flag);
	} else if (DriveLocomotionClass * drive = dynamic_cast<DriveLocomotionClass *>(Locomotion.get())) {
		drive->Late_Start(step_flag);
	}
	IsLocomotorProcessing = false;
	Finish_Locomotor_Replacement();
}


/// <summary>
/// Runs one step of the locomotor now, so that a move just ordered starts in this frame. A soldier sent away by a
/// scatter with no threat starts so (InfantryClass::Scatter, 0x51D0D0). It may be called while a step is running.
/// </summary>
/// <remarks>A soldier whose step is blocked scatters the ones in its way, and they step at once in turn. gamemd sets no
/// limit to that chain; here it ends after MAX_CHAIN soldiers, and the rest start with their own next step.</remarks>
void FootClass::Step_Locomotor_At_Once(void)
{
	static int const MAX_CHAIN = 16;
	static int chain = 0;

	if (!IsActive || IsInLimbo || Locomotion == NULL || chain >= MAX_CHAIN) {
		return;
	}
	bool const in_step = IsLocomotorProcessing;
	IsLocomotorProcessing = true;
	chain++;
	Locomotion->Process();
	chain--;
	IsLocomotorProcessing = in_step;
	if (!in_step) {
		Finish_Locomotor_Replacement();
	}
}


/***********************************************************************************************
 * FootClass::Basic_Path -- Finds the basic path for a ground object.                          *
 *                                                                                             *
 *    This is a common routine used by both infantry and other ground travelling units. It     *
 *    will fill in the unit's basic path to the NavCom destination.                            *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  bool; Was a path found? A failure to find a path means either the target cannot    *
 *                be found or the terrain prohibits the unit's movement.                       *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   10/17/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
bool FootClass::Basic_Path(Cell cell, int path_offset, int avoidance)
{
	/// simplifies movement zone types
	static const MZoneType _simple_mzone[MZONE_COUNT] = {
		MZONE_NORMAL,
		MZONE_NORMAL,
		MZONE_NORMAL,
		MZONE_AMPHIBIOUS,
		MZONE_AMPHIBIOUS,
		MZONE_AMPHIBIOUS,
		MZONE_SUBTERANNEAN,
		MZONE_INFANTRY,
		MZONE_INFANTRY,
		MZONE_FLYER,
		MZONE_WATER,
		MZONE_WATER,
		MZONE_NORMAL,
	};

	PathStruct		* path;			// Pointer to path control structure.
	int 			skip_path = false;

	if (path_offset < 0 || path_offset >= ARRAY_SIZE(Path)) {
		std::fill(std::begin(Path), std::end(Path), FACING_NONE);
		return(false);
	}

	// Keep an existing path prefix, but always terminate the new suffix.
	std::fill(std::begin(Path) + path_offset, std::end(Path), FACING_NONE);

	if (!Is_In_Same_Zone(cell)) {
		return(false);
	}

	/*
	**	When the navigation computer is set to a location that is impassible, then
	**	find a nearby cell that can be entered and try to head toward that instead.
	**	EXCEPT when that cell is very close -- then just bail.
	*/
	int dist = Distance(cell);
	int checkdist = Team != NULL ? Rule->StrayDistance : Rule->CloseEnoughDistance;
	int maxdist = 0;

	bool istrain = TClass->IsTrain;

	MoveType move = Can_Enter_Cell(&Map[cell]);

	if (move == MOVE_TEMP && dist > checkdist && !istrain) {

		MZoneType mzone = _simple_mzone[TClass->MZone];
		bool check = TClass->IsSubterranean && Map[cell].Can_Burrow_Here() ? true : false;

		Cell nearby = Map.Nearby_Location(cell, TClass->Speed, Map.Get_Cell_Zone(PositionCell, mzone, IsOnBridge), mzone, IsOnBridge, Point2D(1, 1), false, true, check, true, PositionCell);
		maxdist = std::max(abs(nearby.X - cell.X), abs(nearby.Y - cell.Y));

		if (nearby != CELL_NONE && Gamemd_Distance(Coord(cell), Coord(nearby)) < dist) {

			int adist = Search.Test_Cell_Walk(nearby, cell, this, Map[nearby].IsUnderBridge, Map[cell].IsUnderBridge, check ? MZONE_NORMAL : MZONE_NONE);
			if (adist <= maxdist + 6) {
				Assign_Destination(&Map[nearby]);
				cell = nearby;
			}
		}
	}

	if (move == MOVE_NO && !istrain) {

		if (Map[cell].Cell_Building() != NULL) {

			MZoneType mzone = _simple_mzone[TClass->MZone];
			bool check = TClass->IsSubterranean && Map[cell].Can_Burrow_Here() ? true : false;

			Cell nearby = Map.Nearby_Location(cell, TClass->Speed, Map.Get_Cell_Zone(PositionCell, mzone, IsOnBridge), mzone, IsOnBridge, Point2D(1, 1), false, true, check, true, PositionCell);

			// Without a nearby cell the destination stays as it is; Map[CELL_NONE] is no cell.
			if (nearby != CELL_NONE) {
				Assign_Destination(&Map[nearby]);
				cell = nearby;
			}
		}
	}

	if (!skip_path) {
		Mark(MARK_UP);

		/*
		**	Try to find a path to the destination. If a failure occurs, then keep trying
		**	with greater determination until either a complete failure occurs, or a decent
		**	path was found.
		*/
		bool found = false;		// Found a best path yet?
		PathStruct path1;
		FacingType workpath[PATH_LENGTH_MAX + 1];	// Staging area for path list.
		MoveType maxtype = MOVE_OK;

		path = Find_Path(cell, &workpath[0], ARRAY_SIZE(workpath), maxtype, path_offset, avoidance);

		if (path && path->Cost) {
			memcpy(&path1, path, sizeof(path1));
			found = true;
		}

		/*
		**	If a good path was found, then record it in the object's path
		**	list.
		*/
		if (found) {
			Fixup_Path(&path1);
			int length = std::clamp(path->Length, 0, ARRAY_SIZE(Path) - path_offset);
			memcpy(&Path[path_offset], &workpath[0], length * sizeof(Path[0]));
		}

		Mark(MARK_DOWN);

		PathDelay = 0;

		// The cars of a train line up behind the last step of the path, so they keep their orders when there is no step. gamemd
		// (0x4D3EEB) goes on without one and reads whatever the stack holds, which differs from run to run.
		int const last_step = path != NULL ? path->Length - 2 : -1;	// the length counts the end mark too
		if (RTTI == RTTI_UNIT && Path[0] != FACING_NONE && last_step >= 0) {
			UnitClass * unit = (UnitClass *)this;
			UnitClass * follower = unit->FollowingMe;
			Cell ncell = cell;
			if (follower != NULL && !unit->IsFollowing) {
				while (follower != NULL) {
					CellClass *cptr = &Map[ncell];
					ncell = cptr->Adjacent_Cell(FacingType((workpath[last_step] + FACING_180) % FACING_COUNT)).Fetch_CellID();
					AbstractClass *nav = follower->NavCom;
					if (nav == NULL || nav->Destination_Coord().As_Cell() != ncell) {
						follower->Assign_Mission(MISSION_MOVE);
						follower->Assign_Destination(&Map[ncell]);
						follower->Basic_Path(ncell);
					}
					follower = follower->FollowingMe;
				}
			}
		}

		if (path != NULL) {
			LastPathingCell = PositionCell;
			return(true);
		}

		PathDelay = Rule->PathDelay * TICKS_PER_MINUTE;
	}

	/*
	**	If a basic path couldn't be determined, then abort the navigation process.
	*/
	Stop_Driver();

	Cell mycell = PositionCoord;
	maxdist = std::max(abs(mycell.X - cell.X), abs(mycell.Y - cell.Y));
	if (maxdist > 1 || (!IsOnBridge && Map[cell].IsUnderBridge)) {
		if (Team != NULL) {
			Locomotion->Lock();
			Team->Remove(this);
			Locomotion->Unlock();
		}

		Assign_Destination(NULL);
		Assign_Target(NULL);

		if (!House->Is_Human_Player()) {
			Assign_Mission(MISSION_GUARD_AREA);
			if (Session.Type != GAME_NORMAL) {
				Cell where = House->Where_To_Go(this);
				if (where != CELL_NONE) {
					Assign_Destination(&Map[where]);
				}
			}
		} else {
			Assign_Mission(MISSION_GUARD);
		}
	}

	return(false);
}

/// <summary>
/// Removes completed steps from the front of the active movement path.
/// </summary>
void FootClass::Advance_Path(int count)
{
	if (count <= 0) {
		return;
	}

	int const advance = std::min(count, ARRAY_SIZE(Path));
	std::memmove(Path, Path + advance, (ARRAY_SIZE(Path) - advance) * sizeof(Path[0]));
	std::fill(std::end(Path) - advance, std::end(Path), FACING_NONE);
}


/***********************************************************************************************
 * FootClass::Mission_Move -- AI process for moving a vehicle to its destination.              *
 *                                                                                             *
 *    This simple AI script handles moving the vehicle to its desired destination. Since       *
 *    simple movement is handled directly by the engine, this routine merely waits until       *
 *    the unit has reached its destination, and then causes the unit to enter idle mode.       *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns with the delay before calling this routine again.                          *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/18/1994 JLB : Created.                                                                 *
 *   10/02/1996 JLB : Player controlled or human owned units don't scan for targets.           *
 *=============================================================================================*/
int FootClass::Do_MISSION_MOVE(void)
{
	if (NavCom == NULL && !Locomotion->Is_Moving() && MissionQueue == MISSION_NONE) {
		Enter_Idle_Mode();
		return(1);
	}

	Retry_Stopped_Walk();

	// A move order scans for no target. Opportunity fire scans on the move in TechnoClass::AI (0x6F9E50).
	return(Current_Mission_Control().Normal_Delay() + Random_Pick(0, 2));
}


/// <summary>
/// Handles the patrol mission state machine. The unit scans for threats while
/// traveling, breaks off to engage any threat it can reach, then returns to
/// its patrol point or resumes its archived travel destination.
/// </summary>
/// <returns>The delay in game frames before this mission should be processed again.</returns>
int FootClass::Do_MISSION_PATROL(void)
{
	int trange = Threat_Range(2);
	IsOnPatrol = true;
	int dist = (trange / CELL_LEPTON_W) + 6;

	enum {
		PATROL_FIND_TARGET,		/// scan for a target and take up the patrol
		PATROL_ENGAGE_TARGET,	/// fighting the target; approach until it is gone
		PATROL_RETURN,			/// heading back; re-scan from the patrol cell
		PATROL_RESET			/// wait until moving again before scanning anew
	};

	switch (Status) {

		case PATROL_RESET:
			if (NavCom != NULL) {
				Status = PATROL_FIND_TARGET;
				return(1);
			}
			break;

		case PATROL_FIND_TARGET: {
			Perf_Count(PERF_COUNT_SCAN_MISSION);
			AbstractClass * target = Greatest_Threat(THREAT_AREA, Get_Coord(), false);
			ObjectClass * optr = target->As_ObjectClass();
			int primary = What_Weapon_Should_I_Use(optr);

			// A threat is taken when IsCloseEnough reaches it with a clear line, or it can walk within the patrol distance (FootClass::Mission_Patrol, 0x4D4280).
			if (optr != NULL && (Is_Close_Enough(optr, primary) || Search.Test_Cell_Walk(Cell(Destination_Coord()), Cell(optr->Destination_Coord()), this, Is_Moving_Onto_Bridge(), optr->Is_Moving_Onto_Bridge(), MZONE_NONE) < dist)) {

				/*
				 * Take up patrol at the cell the target occupies. If that cell is
				 * tucked under a bridge and this unit isn't crossing onto the
				 * bridge, find a nearby clear cell instead.
				 */
				PatrolCell = Get_Target_Cell_Ptr();
				if (PatrolCell->IsUnderBridge && !Is_Moving_Onto_Bridge()) {
					Cell cell = Map.Nearby_Location(PatrolCell->CellID, TClass->Speed, Map.Get_Cell_Zone(PatrolCell->CellID, TClass->MZone, false), TClass->MZone, false, Point2D(1,1), false, true, false, false);
					if (cell != CELL_NONE) {
						PatrolCell = &Map[cell];
					} else {
						PatrolCell = NULL;
						return(60);
					}
				}

				/*
				 * Remember where to resume travel once the threat is dealt with.
				 */
				if (ArchiveTarget == NULL) {
					if (RouteQueue.Count() > 0) {
						ArchiveTarget = RouteQueue[RouteQueue.Count()-1];
					} else if (NavCom != NULL) {
						ArchiveTarget = NavCom;
					} else {
						ArchiveTarget = PatrolCell;
					}
				}

				Assign_Destination(NULL);
				Assign_Target(target);
				Status = PATROL_ENGAGE_TARGET;

			} else if (NavCom == NULL || !Locomotion->Is_Moving()) {
				Enter_Idle_Mode();
				Status = PATROL_RESET;
				return(1);
			}
			break;
		}

		case PATROL_ENGAGE_TARGET: {
			ObjectClass * optr = TarCom->As_ObjectClass();
			int primary = What_Weapon_Should_I_Use(optr);

			/*
			 * Engineers shouldn't try to recapture an allied building that is
			 * still healthy enough.
			 */
			if (Is_Renovator() && optr != NULL && optr->RTTI == RTTI_BUILDING && House->Is_Ally(((TechnoClass *)optr)->House) && optr->HealthRatio > Rule->ConditionRed) {
				Assign_Target(NULL);
			} else if (optr != NULL && (Is_Close_Enough(optr, primary) || Search.Test_Cell_Walk(PatrolCell->CellID, Cell(optr->Destination_Coord()), this, PatrolCell->IsUnderBridge, optr->Is_Moving_Onto_Bridge(), MZONE_NONE) < dist)) {
				Approach_Target();
				if (TarCom != NULL) {
					break;
				}
				Assign_Destination(ArchiveTarget);
				ArchiveTarget = NULL;
				PatrolCell = NULL;
				Status = PATROL_FIND_TARGET;
				return(45);
			}

			/*
			 * The target is gone or out of reach. Scan for another threat from
			 * the patrol cell before giving up the engagement.
			 */
			if (TarCom == NULL) {
				Perf_Count(PERF_COUNT_SCAN_MISSION);
				AbstractClass * target = Greatest_Threat(THREAT_AREA, PatrolCell->Center_Coord(), false);
				ObjectClass * scanptr = target->As_ObjectClass();
				int scanweapon = What_Weapon_Should_I_Use(scanptr);
				if (scanptr != NULL && (Is_Close_Enough(scanptr, scanweapon) || Search.Test_Cell_Walk(PatrolCell->CellID, Cell(scanptr->Destination_Coord()), this, PatrolCell->IsUnderBridge, scanptr->Is_Moving_Onto_Bridge(), MZONE_NONE) < dist)) {
					Assign_Target(target);
					Assign_Destination(NULL);
					return(1);
				}
			}

			/*
			 * Head for whichever is closer; the patrol cell or the archived
			 * travel destination.
			 */
			Status = PATROL_RETURN;
			Assign_Target(NULL);
			if (ArchiveTarget != NULL) {
				CellClass * tcell = Get_Target_Cell_Ptr();
				bool onbridge = Is_Moving_Onto_Bridge();
				CellClass * acell = &Map[ArchiveTarget->Center_Coord()];
				int patrolwalk = Search.Test_Cell_Walk(tcell->CellID, PatrolCell->CellID, this, onbridge, PatrolCell->IsUnderBridge, MZONE_NONE);
				if (patrolwalk < Search.Test_Cell_Walk(tcell->CellID, acell->CellID, this, onbridge, acell->IsUnderBridge, MZONE_NONE)) {
					Assign_Destination(PatrolCell);
				} else {
					Assign_Destination(ArchiveTarget);
				}
				return(1);
			}
			Status = PATROL_FIND_TARGET;
			Enter_Idle_Mode();
			Status = PATROL_RESET;
			return(1);
		}

		case PATROL_RETURN: {
			Perf_Count(PERF_COUNT_SCAN_MISSION);
			AbstractClass * target = Greatest_Threat(THREAT_AREA, PatrolCell->Center_Coord(), false);
			ObjectClass * optr = target->As_ObjectClass();
			int primary = What_Weapon_Should_I_Use(optr);

			if (optr != NULL && (Is_Close_Enough(optr, primary) || Search.Test_Cell_Walk(PatrolCell->CellID, Cell(optr->Destination_Coord()), this, PatrolCell->IsUnderBridge, optr->Is_Moving_Onto_Bridge(), MZONE_NONE) < dist)) {
				Assign_Target(target);
				Assign_Destination(NULL);
				Status = PATROL_ENGAGE_TARGET;
				break;
			}

			if (NavCom == NULL) {
				Assign_Target(NULL);
				if (ArchiveTarget != NULL) {
					Assign_Destination(ArchiveTarget);
					ArchiveTarget = NULL;
					Status = PATROL_FIND_TARGET;
					PatrolCell = NULL;
				} else {
					Status = PATROL_FIND_TARGET;
					Enter_Idle_Mode();
					Status = PATROL_RESET;
					return(1);
				}
			}
			break;
		}

		default:
			break;
	}

	return(Current_Mission_Control().Normal_Delay() + Random_Pick(0, 2));
}


/***********************************************************************************************
 * FootClass::Mission_Capture -- Handles the capture mission.                                  *
 *                                                                                             *
 *    Capture missions are nearly the same as normal movement missions. The only difference    *
 *    is that the final destination is handled in a special way so that it is not marked as    *
 *    impassable. This allows the object (usually infantry) the ability to walk onto the       *
 *    object and thus capture it.                                                              *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns with the number of game ticks to delay before calling this routine.        *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   03/19/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
int FootClass::Do_MISSION_CAPTURE(void)
{
	InfantryClass * inf = As_InfantryClass();

	/*
	**	If there is a valid TarCom but the NavCom isn't set, then set the NavCom accordingly.
	*/
	// A soldier with C4, the C4 ability, Engineer, Occupier, Assaulter or Infiltrate sets out for its target structure (FootClass::Mission_Capture, 0x4D4B20).
	if (Is_Target_Building(TarCom) && NavCom == NULL && inf != NULL
		&& (inf->Class->IsBomber || inf->Has_Ability(ABILITY_C4) || inf->Class->IsEngineer || inf->Class->IsOccupier || inf->Class->IsAssaulter || inf->Class->IsCapture)) {
		Assign_Destination(TarCom);
	}

	if (Mission == MISSION_SABOTAGE) {
		BuildingClass * building = dynamic_cast<BuildingClass *>(NavCom);
		if (building != NULL && !building->Class->Can_Plant_C4()) {
			Assign_Target(NULL);
			Assign_Destination(NULL);
			Enter_Idle_Mode();
			return(1);
		}
	}

	if (NavCom == NULL /*&& !In_Radio_Contact()*/) {
		Enter_Idle_Mode();
		if (Map[Center_Coord()].Cell_Building()) {
			Scatter(COORD_NONE, true);
		}
	}

	// A garrison soldier whose structure takes nobody in, or cannot be reached, would stand on this mission for good. The Improved computer player sends it hunting.
	bool const is_stranded = TarCom != NULL && NavCom == NULL && MissionQueue == MISSION_NONE && Mission == MISSION_CAPTURE;
	if (is_stranded && inf != NULL && inf->Class->IsOccupier && House->Is_Improved_AI() && !House->Is_Advanced_AI()) {
		Assign_Target(NULL);
		Assign_Mission(MISSION_HUNT);
	}

	// A computer's object with no target goes hunting, except an Occupier=yes soldier, which stays on the Capture mission (0x4D4C14).
	if (TarCom == NULL && !House->Is_Human_Player() && (inf == NULL || !inf->Class->IsOccupier)) {
		Assign_Target(NULL);
		Assign_Destination(NULL);
		Assign_Mission(MISSION_HUNT);
	}

	return(Current_Mission_Control().Normal_Delay() + Random_Pick(0, 2));
}


/// <summary>
/// Sends a grounded unit whose type sets HoverAttack to a cell beside it, which takes a jumpjet
/// into the air so it fights from there.
/// </summary>
void FootClass::Hover_Attack_Lift_Off(void)
{
	if (TClass->IsHoverAttack && HeightAGL == 0) {
		Assign_Destination(&Map[Nearby_Location(this)]);
	}
}


/***********************************************************************************************
 * FootClass::Mission_Attack -- AI for heading towards and firing upon target.                 *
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
int FootClass::Do_MISSION_ATTACK(void)
{
	Hover_Attack_Lift_Off();

	// A charge that started by itself ends as soon as something to shoot at comes into range (0x4D4DC0).
	if (Is_Charging_Unordered()) {
		AbstractClass * const threat = Greatest_Threat(THREAT_RANGE, PositionCoord, false);
		if (threat != NULL) {
			Assign_Target(threat);
		}
	}

	if (TarCom != NULL) {
		Approach_Target();
	} else {
		Enter_Idle_Mode();
	}

	int const delay = Current_Mission_Control().Normal_Delay() + Random_Pick(0, 2);
	return(Is_Closing_In_For_Melee() ? delay / 2 : delay);
}


/// <summary>
/// Whether a CloseRange=yes soldier, or an object whose first weapon reaches two cells or less, is from 1.1 to 3 cells
/// away from its target. The attack and area guard missions then run again sooner (0x4D4EB7 and 0x4D7060), so the
/// object keeps up with a target that walks away.
/// </summary>
bool FootClass::Is_Closing_In_For_Melee(void) const
{
	if (TarCom == NULL) {
		return(false);
	}
	bool const close_range = RTTI == RTTI_INFANTRY && static_cast<InfantryClass const *>(this)->Class->IsCloseRange;
	WeaponTypeClass const * first = Get_Class_Weapon_Data(0)->Weapon;
	if (!close_range && (first == NULL || first->Range > 2 * CELL_LEPTON)) {
		return(false);
	}
	Coord const gap = Center_Coord() - TarCom->Center_Coord();
	int const distance = Gamemd_Length_2D(gap.X, gap.Y);
	return(distance >= 1.1 * CELL_LEPTON && distance <= 3 * CELL_LEPTON);
}


// Returns the nearest structure out of limbo for which accepts is true, by distance to its centre; an exact tie goes to the one
// listed last.
template<class ACCEPTS>
static BuildingClass * Nearest_Structure(FootClass const * foot, ACCEPTS accepts)
{
	BuildingClass * best = NULL;
	int best_distance = INT_MAX;
	for (int index = Buildings.Count() - 1; index >= 0; index--) {
		BuildingClass * building = Buildings[index];
		if (building->IsInLimbo || !accepts(building)) {
			continue;
		}
		int const distance = foot->Distance(building->Center_Coord());
		if (distance < best_distance) {
			best_distance = distance;
			best = building;
		}
	}
	return(best);
}


// A garrison is entered on the Capture mission, with the destination set first.
static void Head_For_Garrison(FootClass * foot, BuildingClass * building)
{
	if (foot->NavCom != building || foot->CurrentMission != MISSION_CAPTURE) {
		foot->Assign_Destination(building);
		foot->Assign_Mission(MISSION_CAPTURE);
	}
}


/// <summary>
/// Sends this object into the nearest grinder of its owner (FootClass::EnterGrinder, 0x4DFA70). The scan runs
/// from the last building back to the first, so a tie goes to the later one, as it does in gamemd's list. The
/// object takes the eaten mission with the grinder as its destination, and is ground up on arrival.
/// </summary>
/// <returns>bool; Was a grinder found?</returns>
bool FootClass::Enter_Grinder(void)
{
	BuildingClass * best = NULL;
	int best_distance = INT_MAX;
	for (int index = Buildings.Count() - 1; index >= 0; index--) {
		BuildingClass * building = Buildings[index];
		if (building->House != House || building->IsInLimbo || building->Strength <= 0 || !building->Class->IsGrinding || !Grinder_Takes(*building, *this)) {
			continue;
		}
		Coord const from = Center_Coord();
		Coord const to = building->Center_Coord();
		int const distance = Gamemd_Length_3D(from.X - to.X, from.Y - to.Y, from.Z - to.Z);
		if (distance < best_distance) {
			best_distance = distance;
			best = building;
		}
	}
	if (best == NULL) {
		return(false);
	}
	Assign_Destination(best);
	Assign_Mission(MISSION_EATEN);
	return(true);
}


/// <summary>
/// Carries out the eaten mission (FootClass::Mission_Eaten, 0x4D4CB0): the object keeps heading for the structure
/// it was sent into, which grinds it up on arrival. One with no destination left goes idle.
/// </summary>
/// <returns>The delay in game frames before this mission should be processed again.</returns>
int FootClass::Do_MISSION_EATEN(void)
{
	// A grinder whose keys refuse this object is no place to go to.
	BuildingClass const * const grinder = NavCom != NULL ? NavCom->As_BuildingClass() : NULL;
	if (grinder != NULL && grinder->Class->IsGrinding && !Grinder_Takes(*grinder, *this)) {
		Assign_Destination(NULL);
	}
	if (NavCom == NULL) {
		Enter_Idle_Mode();
	}
	return(Current_Mission_Control().Normal_Delay() + Random_Pick(0, 2));
}


/// <summary>
/// Sends this object into its owner's nearest structure that absorbs it now, such as a Bio Reactor
/// with room (FootClass::EnterBioReactor, 0x4DFB70). An object already in radio contact with that
/// structure, or already queued up to enter it (NearbyObject), keeps its orders. Sets IsToEnterBioReactor when a structure is found and clears it
/// otherwise.
/// </summary>
/// <returns>bool; Was a structure found?</returns>
bool FootClass::Enter_Bio_Reactor(void)
{
	BuildingClass * best = Nearest_Structure(this, [this](BuildingClass const * building) {return(building->Can_Absorb(this));});
	IsToEnterBioReactor = best != NULL;
	if (best != NULL && Contact_With_Whom() != best && NearbyObject != best) {
		Assign_Mission(MISSION_ENTER);
		Assign_Destination(best);
	}
	return(best != NULL);
}


/// <summary>
/// Sends this soldier into its owner's nearest structure it can garrison now, such as a Battle
/// Bunker (FootClass::EnterBattleBunker, 0x4DFCB0). Only structures with a TechLevel of 0 or more
/// are offered, because the owner's list of occupiable structures holds only those
/// (BuildingClass::Unlimbo, 0x440580). Sets IsToEnterBattleBunker when a structure is found and
/// clears it otherwise.
/// </summary>
/// <returns>bool; Was a structure found?</returns>
bool FootClass::Enter_Battle_Bunker(void)
{
	InfantryClass const * infantry = As_InfantryClass();
	BuildingClass * best = Nearest_Structure(this, [&](BuildingClass const * building) {
		return(building->House == House && building->Class->Level >= 0 && building->Can_Be_Occupied_By(infantry));
	});
	IsToEnterBattleBunker = best != NULL;
	if (best != NULL) {
		Head_For_Garrison(this, best);
	}
	return(best != NULL);
}


/// <summary>
/// Sends this soldier into the nearest structure it can garrison now, whether its own house's or a
/// neutral one (FootClass::GarrisonStructure, 0x4DFE00). Sets IsToGarrisonStructure when a
/// structure is found and clears it otherwise.
/// </summary>
/// <returns>bool; Was a structure found?</returns>
bool FootClass::Garrison_Structure(void)
{
	InfantryClass const * infantry = As_InfantryClass();
	BuildingClass * best = Nearest_Structure(this, [&](BuildingClass const * building) {return(building->Can_Be_Occupied_By(infantry));});
	IsToGarrisonStructure = best != NULL;
	if (best != NULL) {
		Head_For_Garrison(this, best);
	}
	return(best != NULL);
}


/// <summary>
/// Sets a computer player's soldier or vehicle on its way again when it stands still with a destination. A path search
/// that fails, in a crowd for one, stops the locomotor for good and leaves the destination in place. The original has no
/// such second try, so this is for the Improved and the advanced computer player.
/// </summary>
void FootClass::Retry_Stopped_Walk(void)
{
	bool const stopped = NavCom != NULL && !Locomotion->Is_Moving() && PathDelay == 0;
	if (stopped && RTTI != RTTI_AIRCRAFT && !In_Radio_Contact() && !IsTethered && House->Is_Improved_AI()) {
		AbstractClass * const destination = NavCom;
		Assign_Destination(destination);
	}
}


/// <summary>
/// Looks again for a structure of the kind a script step sent this object into, when
/// IsToEnterBioReactor, IsToEnterBattleBunker or IsToGarrisonStructure is set (FootClass::Mission_Guard, 0x4D5070, and Mission_AreaGuard, 0x4D6AA0). A
/// soldier that found its structure full on arrival is sent to the next one this way.
/// </summary>
/// <returns>bool; Was a flag set, so that the search took the place of the guard mission's own work?</returns>
bool FootClass::Retry_Structure_Entry(void)
{
	bool found = false;
	if (IsToEnterBioReactor) {
		found = Enter_Bio_Reactor();
	} else if (IsToEnterBattleBunker) {
		found = Enter_Battle_Bunker();
	} else if (IsToGarrisonStructure) {
		found = Garrison_Structure();
	} else {
		return(false);
	}
	TechnoClass const * structure = found && NavCom != NULL ? NavCom->As_TechnoClass() : NULL;
	Cell const cell = structure != NULL ? structure->Get_Cell() : Cell(-1, -1);

	// The search runs on every call of the guard mission, so an unreachable structure repeats it each frame (as in gamemd). The log
	// gets the first retry, each change of the outcome and then one line in every RETRY_LOG_INTERVAL.
	unsigned const RETRY_LOG_INTERVAL = 1000;
	RetryLogCount++;
	bool const changed = RetryLogCount == 1 || cell != RetryLogCell;
	if (changed || RetryLogCount % RETRY_LOG_INTERVAL == 0) {
		char again[24] = "";
		if (!changed) {
			snprintf(again, sizeof(again), " (retry %u)", RetryLogCount);
		}
		DebugString("%s at %d,%d looks again for a structure to enter: %s at %d,%d%s\n", TClass->Name(), Get_Cell().X, Get_Cell().Y, structure != NULL ? structure->TClass->Name() : "none", cell.X, cell.Y, again);
		RetryLogCell = cell;
	}
	if (!found) {
		RetryLogCount = 0;
		RetryLogCell = Cell(-1, -1);
	}
	return(true);
}


/// <summary>
/// Starts charging this soldier's own Overpowerable structure next to it, when its second weapon has an ElectricAssault
/// warhead (FootClass::Mission_Guard, 0x4D5070, and Mission_AreaGuard, 0x4D6AA0). The structure is marked as a target the
/// soldier took by itself, a mark that any later target or order clears.
/// </summary>
/// <returns>bool; Did it find one?</returns>
bool FootClass::Charge_Adjacent_Structure(void)
{
	if (TarCom != NULL || RTTI != RTTI_INFANTRY) {
		return(false);
	}
	WeaponTypeClass const * second = Get_Class_Weapon_Data(1)->Weapon;
	if (second == NULL || second->WarheadPtr == NULL || !second->WarheadPtr->IsElectricAssault) {
		return(false);
	}
	for (FacingType facing = FACING_FIRST; facing < FACING_COUNT; facing++) {
		BuildingClass * building = Map[Adjacent_Cell(Get_Cell(), facing)].Cell_Building();
		if (building != NULL && building->Class->IsOverpowerable && building->House == House) {
			Assign_Target(building);
			IsOpportunityTarget = true;
			Assign_Mission(MISSION_ATTACK);
			return(true);
		}
	}
	return(false);
}


bool FootClass::Is_Charging_Unordered(void) const
{
	BuildingClass const * building = IsOpportunityTarget && TarCom != NULL ? TarCom->As_BuildingClass() : NULL;
	return(building != NULL && building->Class->IsOverpowerable && building->House == House);
}


/***********************************************************************************************
 * FootClass::Mission_Guard -- Handles the AI for guarding in place.                           *
 *                                                                                             *
 *    Units that are performing stationary guard duty use this AI process. They will sit       *
 *    still and target any enemies that get within range.                                      *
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
int FootClass::Do_MISSION_GUARD(void)
{
	if (Retry_Structure_Entry()) {
		return(Current_Mission_Control().Normal_Delay());
	}

	if (Charge_Adjacent_Structure()) {
		return(1);
	}

	if (TarCom != NULL) {
		Hover_Attack_Lift_Off();
	}

	// A guard object takes no target on the mission's own timer. Its range scan runs in TechnoClass::AI once the
	// targeting timer runs out (TechnoClass::Update, 0x6F9E50), and FootClass::Mission_Guard (0x4D5070) never acquires.
	if (TarCom == NULL) {
		Random_Animate();
	}

	int dtime = Current_Mission_Control().Normal_Delay();

	InfantryClass * inf = As_InfantryClass();
	if (inf != NULL) {

		/*
		**	If this is a bomber type infantry and the current target is a building, then go into
		**	sabotage mode if not already.
		*/
		if (!House->Is_Human_Player() && (inf->Class->IsBomber || inf->Has_Ability(ABILITY_C4)) && Mission != MISSION_SABOTAGE) {
			BuildingClass * building = dynamic_cast<BuildingClass *>(TarCom);
			if (building != NULL && building->Class->Can_Plant_C4()) {
				Assign_Mission(MISSION_SABOTAGE);
			}
		}
	}

	return((Arm != 0) ? (int)Arm : (dtime+Random_Pick(0, 2)));
}


/***********************************************************************************************
 * FootClass::Mission_Hunt -- Handles the default hunt order.                                  *
 *                                                                                             *
 *    This routine is the default hunt order for game objects. It handles searching for a      *
 *    nearby object and heading toward it. The act of targeting will cause it to attack        *
 *    the target it selects.                                                                   *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns the game tick delay before calling this routine again.                     *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   10/17/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
int FootClass::Do_MISSION_HUNT(void)
{
	// The hunt scan restarts the targeting timer, as FootClass::Mission_Hunt (0x4D5350) does through TargetAndEstimateDamage.
	// A StupidHunt=yes type skips the scan. When it skips the scan or the scan finds nothing, a computer player's object in a
	// campaign game (GAME_NORMAL) walks to the human player's starting cell and any other idles (FootClass::Mission_Hunt,
	// 0x4D54EE; the cell is read from HouseClass::CurrentPlayer at 0x4D5514).
	if (TClass->IsStupidHunt || !Target_And_Estimate_Damage(PositionCoord, THREAT_NORMAL)) {
		Cell const home = PlayerPtr != NULL ? PlayerPtr->Starting_Cell_Or_Default() : CELL_NONE;
		if (House->Is_Human_Player() || Session.Type != GAME_NORMAL) {
			Random_Animate();
		} else if (home != CELL_NONE) {
			if (SlaveManager) {
				SlaveManager->All_Guard();
			}
			Assign_Destination(&Map[home]);
			Assign_Mission(MISSION_MOVE);
			if (Ready_To_Commence()) {
				Commence();
			}
		}
	} else {
		InfantryClass * infantry = RTTI == RTTI_INFANTRY ? (InfantryClass *)this : NULL;
		if (infantry != NULL && infantry->Class->IsEngineer && !infantry->Class->IsBomber && !infantry->Has_Ability(ABILITY_C4)) {
			Assign_Destination(TarCom);
			Assign_Mission(MISSION_CAPTURE);
			if (Ready_To_Commence()) {
				Commence();
			}
		} else {
			// Any structure target sends a C4 soldier to sabotage it; Mission_Capture drops the order for one that cannot take C4 (FootClass::Mission_Hunt, 0x4D5416).
			BuildingClass * building = dynamic_cast<BuildingClass *>(TarCom);
			if (infantry != NULL && (infantry->Class->IsBomber || infantry->Has_Ability(ABILITY_C4)) && building != NULL) {
				Assign_Destination(TarCom);
				Assign_Mission(MISSION_SABOTAGE);
				if (Ready_To_Commence()) {
					Commence();
				}
			} else if (infantry != NULL && infantry->Is_Vehicle_Captor(TarCom)) {
				Assign_Destination(TarCom);
				Assign_Mission(MISSION_CAPTURE);
				if (Ready_To_Commence()) {
					Commence();
				}
			} else {
				// A soldier drops its destination before it approaches again (FootClass::Mission_Hunt, 0x4D54BE).
				if (infantry != NULL) {
					Assign_Destination(NULL);
				}
				Approach_Target();
			}
		}
	}
	return(Current_Mission_Control().Normal_Delay() + Random_Pick(0, 2));
}


/// <summary>
/// Is a chrono teleport holding this object? It is while the object's own locomotor is a teleport
/// that has not finished its warp.
/// </summary>
/// <returns>bool; True while the teleport is waiting to jump or holding the object after it.</returns>
bool FootClass::Is_Chrono_Warping(void) const
{
	TeleportLocomotionClass const * teleport = Locomotor_As<TeleportLocomotionClass const>(Locomotion.get());
	return(teleport != NULL && teleport->Is_Warping());
}


/// <summary>
/// Drops the step between two cells that the object is part way through and the rest of its path, so its locomotor
/// goes on from wherever the object is put next. The caller has released the cell it was entering. A vehicle on the
/// map takes up the cell it stands on again.
/// </summary>
void FootClass::Drop_Step(void)
{
	Path[0] = FACING_NONE;
	if (!Locomotion->Drop_Step() || RTTI != RTTI_UNIT || IsOccupyingCell) {
		return;
	}
	IsOccupyingCell = true;
	if (IsDown) {
		Set_Occupy_Bit(PositionCoord);
	}
}


/// <summary>
/// Gives the object a teleport locomotor that carries its own locomotor until a chrono warp or arrival has run
/// out (gamemd 0x65F03C and the chronosphere start). An object that already has a teleport locomotor keeps it.
/// </summary>
void FootClass::Carry_Locomotor_In_Teleport(void)
{
	if (Locomotor_As<TeleportLocomotionClass>(Locomotion.get()) != NULL) {
		return;
	}
	Locomotion->Mark_All_Occupation_Bits(MARK_UP);
	Locomotion->Stop_Movement_Animation();
	Locomotion->Stop_Moving();
	Drop_Step();
	std::unique_ptr<ILocomotion> carried = std::move(Locomotion);
	Locomotion = Create_Locomotor(ClassID_TeleportLocomotion);
	Locomotion->Link_To_Object(this);
	Locomotion->Unlimbo();
	IPiggyback * piggy = Piggyback_Of(Locomotion.get());
	piggy->Begin_Piggyback(carried);
}


/// <summary>
/// Prepares a chrono reinforcement that has just been placed at landing (trigger action 107, gamemd 0x65F017):
/// the object is given a teleport locomotor that carries its own, told to land where it stands, and flagged as
/// warping in with the hold ChronoReinfDelay. Start_Chrono_Arrival then sets the arrival going.
/// </summary>
/// <param name="landing">The coordinate the object was placed at.</param>
void FootClass::Begin_Chrono_Arrival(Coord landing)
{
	Carry_Locomotor_In_Teleport();
	static_cast<TeleportLocomotionClass *>(Locomotion.get())->Begin_Chrono_Arrival(landing);
	ChronoArrivalHold = Rule->ChronoReinfDelay;
}


/// <summary>
/// Sets a prepared chrono reinforcement going (gamemd 0x65F27B): it is taken off the map and its teleport
/// locomotor starts at the landing stages, the cell clearing, on its next step. The object lands again
/// where it was placed and the hold runs from there.
/// </summary>
void FootClass::Start_Chrono_Arrival(void)
{
	Mark(MARK_UP);
	static_cast<TeleportLocomotionClass *>(Locomotion.get())->Start_Chrono_Arrival();
}


/// <summary>
/// Starts a chronosphere warp that lands the object at dest. The object stays on its cell for 60 frames
/// (gamemd 0x7197E4), then its teleport locomotor clears the landing cell and sets it down at dest. A
/// locomotor that is not a teleport is carried until the warp has landed, and the move it was making
/// is dropped.
/// </summary>
/// <param name="dest">The coordinate the object lands at.</param>
void FootClass::Begin_Chrono_Warp(Coord dest)
{
	IsBeingWarpedOut = true;
	Stop_Driver();
	Assign_Destination(NULL);

	Carry_Locomotor_In_Teleport();
	if (IonStormClass::Is_Ion_Storm_Active() && Locomotion->Is_Ion_Sensitive()) {
		Locomotion->Power_Off();
	} else {
		Locomotion->Power_On();
	}
	TeleportLocomotionClass * teleport = static_cast<TeleportLocomotionClass *>(Locomotion.get());
	teleport->Begin_Chrono_Warp(dest, TClass->Unit.Teleport.SpherePreDelay.value_or(Rule->UnitDefault.General.SpherePreDelay));
}


/// <summary>
/// Whether this object may become the type with the weapons it was made with. A type whose primary weapon mind controls,
/// freezes in time or parasites is refused when the object holds no mind control, temporal or parasite manager, as
/// those are built with the object (Ares: a unit made without one cannot gain it through a type change).
/// </summary>
bool FootClass::Type_Change_Keeps_Weapon_Managers(TechnoTypeClass const * type) const
{
	for (WeaponDataStruct const * data : {&type->Weapons[0], &type->EliteWeapons[0]}) {
		WeaponTypeClass const * weapon = data->Weapon;
		WarheadTypeClass const * warhead = weapon != NULL ? weapon->WarheadPtr : NULL;
		if (warhead == NULL) continue;
		if ((warhead->IsMindControl && !CaptureManager) || (warhead->IsTemporal && !TemporalImUsing) || (warhead->IsParasite && !ParasiteImUsing)) {
			return(false);
		}
	}
	return(true);
}


/// <summary>
/// Whether the transport this object sits in still takes it as the new type: the type must be allowed as a passenger,
/// fit the transport's SizeLimit, and the hold must have room for the change in size (Ares).
/// </summary>
bool FootClass::Type_Change_Fits_Transport(TechnoTypeClass const * type) const
{
	if (Transporter == NULL) {
		return(true);
	}
	TechnoTypeClass const * hold = Transporter->TClass;
	if (!ObjectKeyRules::Passenger_Allowed(type->Name(), hold->PassengersAllowed, hold->PassengersDisallowed) || type->Size > hold->SizeLimit) {
		return(false);
	}
	return(!hold->IsPassengersBySize || Transporter->Cargo.Total_Size() - TClass->Size + type->Size <= hold->Max_Passengers());
}


/// <summary>
/// Turns this object into another type of its own kind where it stands. It keeps its owner, rank, mission, team,
/// selection and place, and the same share of its health; ammo above the new type's maximum is cut, and
/// a type with unlimited ammunition makes it unlimited. A type with another locomotor gets a fresh one where the object
/// stands. A type that would gain a mind control, temporal or parasite weapon the object has no manager for is refused,
/// and so is one that its transport no longer takes. The owner's prerequisites are checked again after a change.
/// </summary>
/// <param name="type">The new type, which the caller has checked is of this object's kind.</param>
/// <param name="set_class">Stores the new type in the object's own type member.</param>
/// <returns>bool; Did the object change type?</returns>
bool FootClass::Convert_Class(TechnoTypeClass const * type, void (* set_class)(FootClass &, TechnoTypeClass const *))
{
	TechnoTypeClass const * old_type = Techno_Type_Class();
	if (type == NULL || type == old_type) {
		return(false);
	}
	if (!Type_Change_Keeps_Weapon_Managers(type)) {
		DebugString("Convert: %s cannot become %s, which has a mind control, temporal or parasite weapon it lacks\n", old_type->Name(), type->Name());
		return(false);
	}
	if (!Type_Change_Fits_Transport(type)) {
		DebugString("Convert: %s cannot become %s inside its transport\n", old_type->Name(), type->Name());
		return(false);
	}

	DebugString("Convert: %s becomes %s\n", old_type->Name(), type->Name());
	if (House != NULL) {
		House->Tracking_Remove(this);
	}
	set_class(*this, type);
	if (std::memcmp(&type->Locomotor, &old_type->Locomotor, sizeof(type->Locomotor)) != 0) {
		if (IsLocomotorProcessing) {
			IsLocomotorReplacePending = true;
		} else {
			Replace_Locomotor();
		}
	}
	if (House != NULL) {
		House->Tracking_Add(this);
		House->IsRecalcNeeded = true;
	}
	Shield.Convert(this);
	AttachedEffects.Phobos.Convert(this);
	Strength = ObjectKeyRules::Converted_Strength(Strength, old_type->MaxStrength, type->MaxStrength);
	EstimatedHealth = Strength;
	// A type with unlimited ammunition has a maximum of -1, which the object takes over whatever it had left. With a count kept
	// from a limited type it would stop for good at 0, since nothing reloads it (Phobos, TechnoExt::ConvertToType).
	Ammo = std::min(Ammo, type->MaxAmmo);
	IsCloakable = type->IsCloakable || IsCloakable;
	Reset_Converted_Mind_Control(*this, *old_type);
	if (old_type->TechnoKeys->IsTargetingOwnPosition && !type->TechnoKeys->IsTargetingOwnPosition) {
		Assign_Target(NULL);
	}
	Mark(MARK_CHANGE);
	if (IsSelected && House != NULL && House->Is_Player_Control()) {
		Map.Flag_To_Redraw(GS_REDRAW_DIRTY);
	}
	return(true);
}


/// <summary>
/// Gives the object a fresh locomotor of the kind its type now names, where it stands, and drops the old one with
/// its move, as a type conversion to a type with another locomotor does (Ares).
/// </summary>
void FootClass::Replace_Locomotor(void)
{
	Locomotion->Mark_All_Occupation_Bits(0);
	Locomotion->Stop_Movement_Animation();
	Locomotion = Create_Locomotor(TClass->Locomotor);
	Locomotion->Link_To_Object(this);
	Locomotion->Unlimbo();
	if (IonStormClass::Is_Ion_Storm_Active() && Locomotion->Is_Ion_Sensitive()) {
		Locomotion->Power_Off();
	} else {
		Locomotion->Power_On();
	}
	Assign_Destination(NULL);
}


/// <summary>
/// Gives the object the locomotor of the type it changed to while its old locomotor was running, and sends it on to where
/// it was going. Does nothing when no such change waits. Call it each time the locomotor's Process has returned.
/// </summary>
void FootClass::Finish_Locomotor_Replacement(void)
{
	if (!IsLocomotorReplacePending) {
		return;
	}
	IsLocomotorReplacePending = false;
	if (!IsActive || IsInLimbo) {
		return;
	}
	AbstractClass * const going = NavCom;
	Replace_Locomotor();
	Path[0] = FACING_NONE;
	if (going != NULL) {
		Assign_Destination(going);
	}
}


/// <summary>
/// Puts the object at a place on the map at once, as a teleport locomotor does, without leaving
/// the map, so it keeps its team and its selection. A fresh locomotor drops any move it was part
/// way through. The place is not checked: the caller sees to what stands there.
/// </summary>
/// <param name="dest">Where the object goes.</param>
void FootClass::Teleport_To(Coord dest)
{
	CellClass * cellptr = &Map[dest.As_Cell()];
	dest.Z = Map.Get_Height_GL(dest) + (cellptr->IsUnderBridge ? BRIDGE_LEPTON_HEIGHT : 0);
	Stop_Driver();
	Locomotion->Mark_All_Occupation_Bits(0);
	Locomotion->Stop_Movement_Animation();
	Mark(MARK_UP);
	PositionCoord = dest;
	IsOnBridge = cellptr->IsUnderBridge;
	Mark(MARK_DOWN);
	Locomotion = Create_Locomotor(TClass->Locomotor);
	Locomotion->Link_To_Object(this);
	Locomotion->Unlimbo();
	if (IonStormClass::Is_Ion_Storm_Active() && Locomotion->Is_Ion_Sensitive()) {
		Locomotion->Power_Off();
	} else {
		Locomotion->Power_On();
	}
	Assign_Destination(NULL);
}


/***********************************************************************************************
 * FootClass::Stop_Driver -- This routine clears the driving state of the object.              *
 *                                                                                             *
 *    This is the counterpart routine to the Start_Driver function. It clears the driving      *
 *    status flags and destination coordinate record.                                          *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  bool; Was driving stopped?                                                         *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   10/17/1994 JLB : Created.                                                                 *
 *   12/12/1994 JLB : Greatly simplified.                                                      *
 *=============================================================================================*/
bool FootClass::Stop_Driver(void)
{
	Locomotion->Stop_Moving();
	return(false);
}


/// <summary>
/// Whether the object is on its way out of the war factory that has just built it.
/// </summary>
bool FootClass::Is_Leaving_War_Factory(void) const
{
	BuildingClass const * factory = dynamic_cast<BuildingClass const *>(Contact_With_Whom());
	return(NavCom != NULL && factory != NULL && factory->Class->IsWeaponsFactory);
}


/// <summary>
/// Drops a destination the locomotor no longer heads for and the path to it, as an EMP leaves them: the stun stops the
/// locomotor and turns new moves away. A drive locomotor with a path but no destination never starts, and a team sends
/// only a member with no destination on its way, so the object would stand for good. An unloading object keeps its order.
/// One that is leaving a war factory goes on to the door cell, because it takes no other order before it is out and the
/// factory builds nothing more until then. No locomotor finishes a move of a paralysed object, so it goes on when the
/// paralysis ends (FootClass::AI).
/// </summary>
void FootClass::Forget_Stopped_Order(void)
{
	if (NavCom != NULL && Mission != MISSION_UNLOAD && Coord(Locomotion->Destination()) == COORD_NONE) {
		Path[0] = FACING_NONE;
		if (Is_Leaving_War_Factory()) {
			if (ParalysisTimer == 0) {
				Locomotion->Move_To(NavCom->Destination_Coord_For(this));
			}
		} else {
			Assign_Destination(NULL);
		}
	}
}


/***********************************************************************************************
 * FootClass::Start_Driver -- This starts the driver heading to the destination desired.       *
 *                                                                                             *
 *    Before a unit can move it must be started by this routine. This routine handles          *
 *    reserving the cell and setting the driving flag.                                         *
 *                                                                                             *
 * INPUT:   headto   -- The coordinate of the immediate drive destination. This is one cell    *
 *                      away from the unit's current location.                                 *
 *                                                                                             *
 * OUTPUT:  bool; Was driving initiated?                                                       *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   10/17/1994 JLB : Created.                                                                 *
 *   12/12/1994 JLB : Uses simple spot index finder.                                           *
 *=============================================================================================*/
bool FootClass::Start_Driver(Coord & headto)
{
	Locomotion->Move_To(headto);
	return(Locomotion->Is_Moving() != 0);
}


/***********************************************************************************************
 * FootClass::Stun -- Prepares a ground travelling object for removal.                         *
 *                                                                                             *
 *    This routine clears the units' navigation computer in preparation for removal from the   *
 *    game. This is probably called as a result of unit destruction in combat. Clearing the    *
 *    navigation computer ensures that the normal AI process won't start it moving again while *
 *    the object is undergoing any death animations.                                           *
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
void FootClass::Stun(void)
{
	Assign_Destination(NULL);
	Path[0] = FACING_NONE;
	Stop_Driver();
	BASECLASS::Stun();
}


/// <summary>
/// Sends a destroyed or doomed soldier or vehicle falling out of the sky (FootClass::Crash, 0x4DEBB0).
/// The object is stunned, its cargo dies with it, and a vehicle is set rocking. Its jumpjet locomotor
/// then drops it spinning to the ground, where Land_Crashed ends it. An object on the ground, or one
/// a locomotor warhead holds, or one without a jumpjet locomotor to fall with, does not crash.
/// </summary>
/// <param name="source">The object responsible for the kill. This may be NULL.</param>
/// <returns>bool; Was the object sent into a crash?</returns>
bool FootClass::Crash(TechnoClass * source)
{
	// Nothing else can carry an object down, so one that cannot fall is destroyed where it is.
	if (HeightAGL <= 0 || IsAttackedByLocomotor || Locomotor_As<JumpjetLocomotionClass const>(Locomotion.get()) == NULL) {
		return(false);
	}

	if (Strength > 0) {
		if (!Spring_First_Damaged(source)) {
			return(true);
		}
		Record_The_Kill(source);
		if (!IsActive) {
			return(true);
		}
		Strength = 0;
	}

	DebugString("Crash: %s falls from %d leptons\n", TClass->Name(), HeightAGL);
	IsCrashing = true;
	Transmit_Message(RADIO_OVER_OUT);
	Stun();
	Kill_Cargo(source);

	// The crash sound and voice start as the fall does (FootClass::Update, 0x4D9920).
	Sound_Effect(TClass->CrashingSound, Center_Coord());
	if (House->Is_Player_Control()) {
		Unit_Voice_Effect(TClass->VoiceCrashing, Center_Coord());
	}

	// A soldier does not rock as it falls.
	if (RTTI != RTTI_INFANTRY && ScenarioInit == 0) {
		Start_Crash_Spin();
	}

	Detach_This_From_All(this, false);
	return(true);
}


/// <summary>
/// Picks the rates at which a crashing object rolls and pitches. CrashSpin.Multiplier (Phobos) scales them, and leaves them as
/// they are when it is zero or less.
/// </summary>
void FootClass::Start_Crash_Spin(void)
{
	double const multiplier = TClass->Unit.Motion.CrashSpin;
	if (multiplier <= 0.0) {
		return;
	}
	RockingSidewaysPerFrame = (float)(Random_Double(0.10, 0.25) * multiplier);
	if (Random_Pick(0, 1) == 0) {
		RockingSidewaysPerFrame = -RockingSidewaysPerFrame;
	}
	RockingForwardsPerFrame = (float)(Random_Double(0.0, 0.1) * multiplier);
}


/// <summary>
/// Heads for the first queued route point and drops it from the queue. Assigning the destination can already
/// remove the point from the queue when its previous owner detaches, so the queue is read again afterwards.
/// </summary>
void FootClass::Advance_Route_Queue(void)
{
	AbstractClass * next = RouteQueue[0];
	Assign_Destination(next, false);
	if (RouteQueue.Count() > 0 && RouteQueue[0] == next) {
		Referrer_Removed(this, next);
		RouteQueue.Delete_Index(0);
	}
}


/***********************************************************************************************
 * FootClass::Approach_Target -- Sets the navigation computer to approach target object.       *
 *                                                                                             *
 *    This routine will set the navigation computer to approach the target indicated by the    *
 *    targeting computer. It is through this function that the unit nears the target so        *
 *    that weapon firing may occur.                                                            *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/31/1994 JLB : Created.                                                                 *
 *   12/13/1994 JLB : Made part of TechnoClass.                                                *
 *   12/22/1994 JLB : Enhanced search algorithm.                                               *
 *   05/20/1995 JLB : Always approaches if the object is off the map.                          *
 *=============================================================================================*/
void FootClass::Approach_Target(void)
{
	if (RTTI == RTTI_UNIT && (((UnitClass *)this)->Class->IsJellyfish || ((UnitClass *)this)->IsSimpleDeployed)) {
		return;
	}

	// As FootClass::ApproachTarget (0x4D5690): a passenger of an open-topped transport waits for targets to come in range.
	if (IsInOpenToppedTransport) {
		return;
	}

	/*
	**	Determine that if there is an existing target it is still legal
	**	and within range.
	*/
	// A holder stays where it is while it holds its target (FootClass::ApproachTarget, 0x4D5690).
	if (LocomotorTarget != NULL && LocomotorTarget == TarCom) {
		return;
	}

	if (TarCom != NULL) {
		int primary = What_Weapon_Should_I_Use(TarCom);

		// A DrainWeapon can only drain from directly over its target, so the unit heads for the target's center.
		WeaponTypeClass const * drain = Get_Class_Weapon_Data(primary)->Weapon;
		if (drain != NULL && drain->IsDrainWeapon && TarCom->Is_Techno() && Map[Get_Cell()].Cell_Building() != TarCom) {
			Cell const over = ((TechnoClass *)TarCom)->Center_Coord().As_Cell();
			if (NavCom != &Map[over]) {
				Assign_Destination(&Map[over]);
			}
			return;
		}

		/*
		**	If the target is too far away then head toward it.
		*/
		int maxrange = Weapon_Range(primary);
		// The approach ends only when the shot can also reach the target past any wall or cliff (FootClass::ApproachTarget, 0x4D5690).
		bool inrange = Is_Close_Enough(TarCom, primary);

		// The approach reach is 128 leptons shorter than the weapon range from 512 leptons up (FootClass::ApproachTarget, 0x4D56E6).
		if (maxrange > 0x1FF) {
			maxrange -= 0x80;
		}

		/*
		 * A unit on a sticky mission that finds its target out of range will
		 * just forget about the target rather than give chase.
		 */
		if (!inrange && CurrentMission == MISSION_STICKY) {
			Assign_Target(NULL);
			Assign_Destination(NULL);
			return;
		}

		// A CanApproachTarget=no object, a magnetron holding its victim, a vehicle in a bunker or a passenger
		// of an open-topped transport forgets a target out of reach instead of chasing it. An attack order
		// still chases, as do a human player's area guard and a computer player's hunt
		// (FootClass::ApproachTarget, 0x4D5690).
		bool const can_approach = TClass->IsCanApproachTarget && LocomotorTarget == NULL && BunkerLinkedItem == NULL && !IsInOpenToppedTransport;
		if (!inrange && !can_approach) {
			bool const chase = CurrentMission == MISSION_ATTACK
				|| (CurrentMission == MISSION_GUARD_AREA && House->Is_Human_Player())
				|| (CurrentMission == MISSION_HUNT && !House->Is_Human_Player());
			if (!chase) {
				Assign_Target(NULL);
				Assign_Destination(NULL);
				return;
			}
		}

		/*
		 * A unit that must deploy to fire, and is sitting on ground that it
		 * cannot deploy upon, must restrict the search to deployable ground
		 * within a reasonable distance of the target.
		 */
		bool checkbuild = false;
		if (RTTI == RTTI_UNIT && ((UnitClass *)this)->Class->IsDeployToFire) {
			if (!Map[(Coord const &)PositionCoord].Can_Build_Here()) {
				checkbuild = true;
				int dist = Distance(TarCom) + 2 * CELL_LEPTON;
				if (maxrange >= dist) {
					maxrange = dist;
				}
			}
		}

		/*
		 * A unit heading for a spot it picked drops that spot, and picks another, once the
		 * target is more than ApproachTargetResetMultiplier times the reach from it. gamemd
		 * compares the whole-lepton 3D distance (FootClass::ApproachTarget, 0x4D59D2).
		 */
		struct ApproachEnd
		{
			FootClass * Foot;
			bool InRange;
			~ApproachEnd(void) { Foot->Approach_Target_Stop_When_In_Range(InRange); }
		} approach_end = { this, inrange };

		if (NavCom != NULL && !inrange && TClass->IsCanRecalcApproachTarget) {
			if (Rule->ApproachTargetResetMultiplier * maxrange < (TarCom->Center_Coord() - NavCom->Center_Coord()).Gamemd_Length()) {
				Set_Ref(this, NavCom, NULL);
			}
		}

		/*
		 * Flying objects need no path validation when looking for a location
		 * to attack from.
		 */
		bool flyer = (RTTI == RTTI_AIRCRAFT);

		ClassID const clsid = Locomotion_Class_ID(Locomotion.get());
		if (clsid == ClassID_JumpjetLocomotion) {
			flyer = true;
		}

		// ApproachTarget.PursuitTarget (Phobos, 0x4D57EA): head for the target itself, not for a spot at weapon range from it,
		// unless the target is in range and ApproachTarget.StopWhenInRange has the object stand.
		if (TClass->AttackMove.IsApproachPursuit && !(inrange && Approach_Stops_When_In_Range())) {
			Assign_Destination(TarCom);
			return;
		}

		/*
		 * If the unit is not heading somewhere on the ground, and the weapon
		 * cannot already bear on the target, then scan for a better location.
		 */
		if ((NavCom == NULL || In_Air()) && (!inrange || !IsLocked || checkbuild)) {

			/*
			 * If a queued route exists, then advance to the next location on it.
			 */
			if (RouteQueue.Count() > 0) {
				Advance_Route_Queue();
				return;
			}

			/*
			 * When attacking a destroyable cliff, retarget to the closest passable
			 * cell so that the cliff can actually be approached.
			 */
			if (TarCom->RTTI == RTTI_CELL) {
				CellClass * cellptr = (CellClass *)TarCom;
				if (cellptr->Is_Tile_Destroyable_Cliff()) {
					Cell cell = Map.Closest_Passable_Cell(cellptr->CellID, Destination_Coord().As_Cell());
					Assign_Target(&Map[cell]);
				}
			}

			/*
			**	If the object that we are attacking is a building adjust the unit's
			**	max range so that people can stand far away from the buildings and
			**	hit them.
			*/
			if (TarCom->RTTI == RTTI_BUILDING) {
				BuildingClass * obj = (BuildingClass *)TarCom;
				if (obj != NULL) {
					maxrange += ((obj->Class->Width() + obj->Class->Height()) * (CELL_LEPTON / 4));
				}
			}

			/*
			**	Adjust the max range of an infantry unit for where he is standing
			**	in the room.
			*/
			double adjust;
			if (RTTI == RTTI_INFANTRY) {
				adjust = (double)maxrange - 281.6;
			} else {
				adjust = (double)maxrange - 179.2;
			}
			maxrange = (int)adjust;
			maxrange = (maxrange <= 0) ? 0 : maxrange;
			if (maxrange > 0 && maxrange <= 256) {
				maxrange = 256;
			}

			// A CloseRange infantryman searches at least 332 leptons out (FootClass::ApproachTarget, 0x4D5690).
			if (RTTI == RTTI_INFANTRY && TClass->IsCloseRange && maxrange < 332.8) {
				maxrange = 332;
			}

			// The free spot of a cell nearest a coordinate, in that cell (CellClass::FindInfantrySubposition, 0x481180).
			// Nothing is free in a cell a vehicle or structure fills, and the result is then COORD_NONE.
			auto subposition = [](CellClass & cell, Coord const & toward) -> Coord {
				Coord const corner = Coord_Whole(cell.Cell_Coord());
				Coord spot = cell.Closest_Free_Spot(Coord(corner.X + (toward.X & (CELL_LEPTON_W - 1)), corner.Y + (toward.Y & (CELL_LEPTON_H - 1)), toward.Z));
				if (spot != COORD_NONE) {
					spot.Z = Map.Get_Height_GL(toward);
				}
				return(spot);
			};

			Coord tcoord = TarCom->Center_Coord();
			Coord trycoord;
			Cell tcell = tcoord.As_Cell();
			Cell trycell = tcell;

			Dir256 dir = DirType().Direction(tcoord, Center_Coord()).As_Dir256();

			/*
			 * Determine if the target is sitting upon a bridge.
			 */
			bool tarbridge = false;
			if (TarCom->RTTI == RTTI_CELL) {
				tarbridge = ((CellClass *)TarCom)->IsUnderBridge;
			} else {
				ObjectClass * obj = dynamic_cast<ObjectClass *>(TarCom);
				if (obj != NULL) {
					tarbridge = obj->IsOnBridge;
				}
			}

			MZoneType mzone = TClass->MZone;
			bool found = false;

			// A CloseRange object lifts itself off the map while its destination zone is tested, so that it does not block its own spot.
			auto clear_to_move = [&](Cell const & cell) -> bool {
				if (Flies_Over_Cells()) {
					return(true);
				}
				if (TClass->IsCloseRange) {
					Mark(MARK_UP);
				}
				bool const clear = Map[cell].Is_Clear_To_Move(TClass->Speed, false, false, Map.Get_Cell_Zone(Destination_Coord().As_Cell(), mzone, IsOnBridge), mzone);
				if (TClass->IsCloseRange) {
					Mark(MARK_DOWN);
				}
				return(clear);
			};

			// A CloseRange object already within 1.5 cells of its target just steps to the free spot of its own
			// cell nearest the target, when that is closer than where it stands, and then heads for the target's cell.
			if (TClass->IsCloseRange) {
				Coord const here = Get_Cell_Ptr()->Cell_Coord();
				Coord goal = TarCom->Center_Coord();
				if (TarCom->Is_Techno()) {
					goal = ((TechnoClass *)TarCom)->Get_Cell_Ptr()->Cell_Coord();
				}
				Coord const goalcell = Map[goal].Cell_Coord();
				int const apart = Gamemd_Length_2D(here.X - goalcell.X, here.Y - goalcell.Y);
				if (apart <= 384) {
					Coord const spot = subposition(*Get_Cell_Ptr(), TarCom->Center_Coord());
					if (spot != COORD_NONE) {
						int const nearer = Gamemd_Length_2D(spot.X - goal.X, spot.Y - goal.Y);
						if (nearer < apart) {
							Locomotion->Force_Immediate_Destination(spot);
							found = true;
						}
					}
				}
			}

			/*
			**	Sweep through the cells between the target and the unit, looking for
			**	a cell that the unit can enter but which is also within weapon range
			**	of the target. If after a reasonable search, no appropriate cell could
			**	be found, then the target will be assigned as the movement destination
			**	and let "the chips fall where they may."
			*/
			for (int range = maxrange; !found && (double)range > CELL_LEPTON / 1.25; range -= CELL_LEPTON) {
				static int _angles[] = {
					DIR_MIN,
					DIR_STEP_32, -DIR_STEP_32,
					DIR_STEP_16, -DIR_STEP_16,
					DIR_STEP_16 + DIR_STEP_32, -(DIR_STEP_16 + DIR_STEP_32),
					DIR_STEP_8, -DIR_STEP_8,
					DIR_STEP_8 + DIR_STEP_16, -(DIR_STEP_8 + DIR_STEP_16),
					DIR_STEP_4, -DIR_STEP_4
				};

				for (int index = 0; index < ARRAY_SIZE(_angles); index++) {
					trycoord = Coord(Move_Coord(tcoord, DirType((Dir256)(dir + _angles[index])).Snap_To_256(), range).As_Cell(), 0);

					// A CloseRange infantryman aims for the free spot of that cell nearest its target.
					if (RTTI == RTTI_INFANTRY && TClass->IsCloseRange) {
						trycoord = subposition(Map[trycoord], tcoord);
						if (trycoord == COORD_NONE) continue;
					}

					if (checkbuild && !Map[trycoord].Can_Build_Here()) continue;

					trycoord.Z = Map.Get_Height_GL(trycoord);
					if (Map[trycoord].IsUnderBridge) {
						trycoord.Z += BRIDGE_LEPTON_HEIGHT;
					}

					// A CloseRange object also takes a spot within 1.2 cells of the target, whatever its weapon's reach.
					WeaponTypeClass * approach_weapon = Get_Class_Weapon_Data(primary)->Weapon;
					auto reaches_from = [&](Coord const & spot) {
						FiringReach const firing = approach_weapon != NULL ? Firing_Reach(*this, TarCom, *approach_weapon) : FiringReach();
						bool reach = TClass->In_Range(spot, TarCom, approach_weapon, firing.Extra, firing.Minimum) && Clear_Line_Of_Fire(spot, TarCom, approach_weapon);
						if (!reach && TClass->IsCloseRange) {
							Coord const at = TarCom->Center_Coord();
							reach = Gamemd_Length_2D(spot.X - at.X, spot.Y - at.Y) < 307.2;
						}
						return(reach);
					};
					bool reaches = reaches_from(trycoord);
					if (reaches) {
						trycell = trycoord.As_Cell();
						bool const usable = Map.In_Local_Radar(trycell);
						bool clear = usable && clear_to_move(trycell);

						/*
						**	A spot the unit cannot enter, a wall or another object's cell for one, is not dropped. A vehicle
						**	steps off it, one adjacent cell after another, and takes the first cell its weapon reaches from
						**	that it can enter (FootClass::ApproachTarget, 0x4D6342 to 0x4D6723). Each step starts from the
						**	cell the last one reached, so the eight steps walk N, NE+N, and so on, not the eight neighbours of the
						**	first spot; the reach test uses a ground height of 0.
						*/
						if (usable && !clear && RTTI != RTTI_INFANTRY) {
							Cell const spot = trycell;
							Cell walk = spot;
							for (int step = 0; step < 8; step++) {
								walk = walk + AdjacentCell[step];
								if (!Map.Is_Valid(walk)) continue;
								Coord const centre = Coord(walk.X * CELL_LEPTON_W + CELL_LEPTON_W / 2, walk.Y * CELL_LEPTON_H + CELL_LEPTON_H / 2, 0);
								bool near_reach = reaches_from(centre);
								if (near_reach && clear_to_move(walk)) {
									trycell = walk;
									clear = true;
									break;
								}
							}
							if (!clear) {
								trycell = spot;
							}
						}

						if (clear) {

							int maxdist = std::max(abs(trycell.X - tcell.X), abs(trycell.Y - tcell.Y));
							CellClass * cellptr = &Map[trycell];

							if (flyer) {
								found = true;
								break;
							}

							if (Search.Test_Cell_Walk(trycell, tcell, this, cellptr->IsUnderBridge, tarbridge, MZONE_NONE) <= maxdist + 8) {
								found = true;
								break;
							}

							Cell destcell = Destination_Coord().As_Cell();
							int destdist = std::max(abs(destcell.X - trycell.X), abs(destcell.Y - trycell.Y));
							if (Search.Test_Cell_Walk(destcell, trycell, this, Is_Moving_Onto_Bridge(), cellptr->IsUnderBridge, MZONE_NONE) <= destdist + 8) {
								found = true;
								break;
							}
						}
					}
				}
				if (found) break;
			}

			/*
			**	If a suitable intermediate location was found, then head toward it.
			**	Otherwise, head toward the enemy unit directly.
			*/
			if (found) {
				Assign_Destination(&Map[trycell]);
			} else if (TClass->IsHunterSeeker || (RTTI == RTTI_INFANTRY && ((InfantryClass *)this)->Is_Vehicle_Captor(TarCom))) {
				Assign_Destination(TarCom);
			} else {
				trycell = Map.Nearby_Location(trycell,
					TClass->Speed,
					Map.Get_Cell_Zone(Destination_Coord().As_Cell(), mzone, Is_Moving_Onto_Bridge()),
					mzone,
					Map[trycell].IsUnderBridge,
					Point2D(1, 1),
					false,
					true,
					false,
					false);
				Assign_Target(NULL);

				if (trycell != CELL_NONE) {
					Assign_Destination(&Map[trycell]);
				} else {
					Assign_Destination(NULL);
				}
			}
		}
	}
}


/***********************************************************************************************
 * FootClass::Mission_Guard_Area -- Causes unit to guard an area about twice weapon range.     *
 *                                                                                             *
 *    This mission routine causes the unit to scan for targets out to twice its weapon range   *
 *    from the home point. If a target was found, then it will be attacked. The unit will      *
 *    chase the target until it gets up to to its weapon range from the home position.         *
 *    In that case, it will return to home position and start scanning for another target.     *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns with time delay before calling this routine again.                         *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   12/23/1994 JLB : Created.                                                                 *
 *   07/27/1995 JLB : Greatly simplified.                                                      *
 *=============================================================================================*/
int FootClass::Do_MISSION_GUARD_AREA(void)
{
	// A vehicle in a tank bunker guards in place (FootClass::Mission_AreaGuard, 0x4D6AA0).
	if (BunkerLinkedItem != NULL) {
		Assign_Mission(MISSION_GUARD);
		Commence();
		return(1);
	}

	if (Retry_Structure_Entry()) {
		return(Current_Mission_Control().Normal_Delay());
	}

	if (!House->Is_Human_Player()) {
		/*
		**	The navigation queue only needs to be processed if there is
		**	currently no navigation target for this object.
		*/
		if (NavQueue.Count() > 0 && NavCom == NULL && NavQueue[0] == ArchiveTarget) {
			AbstractClass * target = NavQueue[0];

			/*
			**	Check to see if the navigation queue even exists and
			**	has at least one valid entry. If it does, then process it by
			**	assigning the object's NavCom to the first entry on the list.
			*/
			if (target != NULL) {
				Assign_Destination(target);
				Referrer_Removed(this, NavQueue[0]);
				NavQueue.Delete_Index(0);

				/*
				**	If the navigation queue is to loop (indefinately), then append the
				**	target value from the first part to the end of the queue.
				*/
				if (IsNavQueueLoop) {
					Referrer_Added(this, target);
					NavQueue.Add(target);
				}
			}
		}
	}

	if (Is_Target_Cell(ArchiveTarget)) {
		BuildingClass * building = Map[ArchiveTarget->Center_Coord()].Cell_Building();
		if (building != NULL && House->Is_Ally(building->House) && !House->Is_Human_Player() && (RTTI != RTTI_UNIT || !static_cast<UnitClass *>(this)->Class->IsToHarvest)) {
			Cell nearby = Map.Nearby_Location((Cell)ArchiveTarget->Center_Coord(), SPEED_TRACK, Map.Get_Cell_Zone((Cell)PositionCoord));
			if (nearby != CELL_NONE) {
				ArchiveTarget = &Map[nearby];
			}
		}
	}

	if (RTTI == RTTI_UNIT && static_cast<UnitClass *>(this)->Class->IsToHarvest && !Is_Guarding_Miner()) {
		Assign_Mission(MISSION_HARVEST);
		Commence();
		return(1+Random_Pick(1, 10));
	}

	/*
	**	Ensure that the archive target is valid.
	*/
	if (ArchiveTarget == NULL && MissionQueue == MISSION_NONE) {
		ArchiveTarget = &Map[(Coord const &)PositionCoord];
	}

	/*
	**	If this is a bomber type infantry and the current target is a building, then go into
	**	sabotage mode if not already.
	*/
	InfantryClass * infantry = As_InfantryClass();
	BuildingClass * building = dynamic_cast<BuildingClass *>(TarCom);
	if (!House->Is_Human_Player() && infantry != NULL && (infantry->Class->IsBomber || infantry->Has_Ability(ABILITY_C4)) && Mission != MISSION_SABOTAGE && building != NULL && building->Class->Can_Plant_C4()) {
		Assign_Mission(MISSION_SABOTAGE);
		return(1);
	}

	/*
	**	Make sure that the unit has not strayed too far from the home position.
	**	If it has, then race back to it.
	*/
	int maxrange = (int)(Threat_Range(1) * 1.1);

	// A foot object as home uses GuardModeStray instead of the cell-home range.
	if (ArchiveTarget != NULL && ArchiveTarget->As_FootClass() != NULL) {
		maxrange = Rule->GuardModeStrayDistance;
	}

	if (ArchiveTarget != NULL) {
		if (TarCom == NULL) {
			Retry_Stopped_Walk();
		}
		if (!IsFiring && NavCom == NULL && Distance(ArchiveTarget) > maxrange) {
			Assign_Target(NULL);
			Assign_Destination(ArchiveTarget);
		}

		// The area scan waits for the targeting timer to run out (FootClass::Mission_AreaGuard, 0x4D6AA0).
		if (TarCom == NULL && Can_Passive_Acquire_Targets()) {
			if (Targeting_Timer_Finished()) {
				Target_And_Estimate_Damage(ArchiveTarget->Center_Coord(), THREAT_AREA);
			}
			if (TarCom != NULL) {
				return(1);
			}
			Random_Animate();
		} else {
			Approach_Target();
		}
	}

	Charge_Adjacent_Structure();

	int dtime = Current_Mission_Control().Normal_Delay();
	if (RTTI == RTTI_AIRCRAFT) {
		dtime *= 2;
	}
	dtime += Random_Pick(1, 5);
	return(Is_Closing_In_For_Melee() ? dtime / 6 : dtime);
}


/// <summary>
/// Drops this object by parachute and gives it the order it carries out on the ground. ParadropMission and AIParadropMission
/// (Phobos) name that order. Without them a soldier guards, or hunts for a computer player, and a vehicle gets no order.
/// </summary>
bool FootClass::Paradrop(Coord const & coord)
{
	if (!BASECLASS::Paradrop(coord)) {
		return(false);
	}
	PlaneKeys const & keys = TClass->Unit.Plane;
	UnitGeneralDefaults const & rules = Rule->UnitDefault.General;
	bool const is_human = House->Is_Human_Player();
	MissionType mission = is_human ? keys.ParadropMission.Value : keys.AIParadropMission.Value;
	if (mission == MISSION_NONE) {
		mission = is_human ? rules.ParadropMission.Value : rules.AIParadropMission.Value;
	}
	if (mission == MISSION_NONE && RTTI == RTTI_INFANTRY) {
		mission = is_human ? MISSION_GUARD : MISSION_HUNT;
	}
	if (mission != MISSION_NONE) {
		Assign_Mission(mission);
	}
	return(true);
}


/***********************************************************************************************
 * FootClass::Unlimbo -- Unlimbos object and performs special fixups.                          *
 *                                                                                             *
 *    This routine will make sure that the home position for the foot class object gets        *
 *    reset. This is necessary since the home position may change depending on the unit's      *
 *    transition between limbo and non-limbo condition.                                        *
 *                                                                                             *
 * INPUT:   coord    -- The coordinate to unlimbo the unit at.                                 *
 *                                                                                             *
 *          dir      -- The initial direction to give the unit.                                *
 *                                                                                             *
 * OUTPUT:  bool; Was the unit unlimboed successfully?                                         *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   12/23/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
bool FootClass::Unlimbo(Coord const & coord, Dir256 dir)
{
	// A vehicle taken off the map between two cells would finish that step at the old place.
	if (coord != PositionCoord) {
		Drop_Step();
	}

	/*
	**	Try to unlimbo the unit.
	*/
	if (BASECLASS::Unlimbo(coord, dir)) {

		Locomotion->Unlimbo();

		bool off = false;
		if (IonStormClass::Is_Ion_Storm_Active()) {
			if (Locomotion->Is_Ion_Sensitive()) {
				off = true;
			}
		}

		if (off) {
			Locomotion->Power_Off();
		} else {
			Locomotion->Power_On();
		}

		/*
		**	Mobile units are always revealed to the house that owns them.
		*/
		Revealed(House);

		/*
		**	Start in a still (non-moving) state.
		*/
		Path[0] = FACING_NONE;

		Cell cell = PositionCell;
		for (int face = FACING_FIRST; face < FACING_COUNT; face++) {
			Cell c = Adjacent_Cell(cell, FacingType(face));
			CellClass *cptr = &Map[c];
			cptr->AdjacentObjectCount++;
		}

		if (!In_Air()) {
			LastAdjacencyCell = cell;
		}

		double avoidance = TClass->ThreatAvoidanceCoefficient;
		ThreatAvoidanceCoefficient = avoidance;
		return(true);
	}
	return(false);
}


/// <summary>
/// Hurts this object for entering a tiberium cell (Ares TiberiumDamageEnabled), unless it is tiberium-proof, on a bridge or
/// above HoverHeight. The hit has no attacker, and one that kills may bring back a SmallVisceroid.
/// </summary>
void FootClass::Tiberium_Contact_Damage(void)
{
	Coord const where = Center_Coord();
	TiberiumType const tib = Map[where].Tiberium_Type_Here();
	if (tib == TIBERIUM_NONE || IsOnBridge || Get_Height_AGL() > Rule->HoverHeight || Is_Tiberium_Proof()) {
		return;
	}
	TiberiumClass const * tiberium = Tiberiums[tib];
	int damage = EconomyRules::Tiberium_Damage(tiberium->ContactDamage, tiberium->Power);
	WarheadTypeClass const * warhead = tiberium->ContactWarhead != NULL ? tiberium->ContactWarhead : Rule->C4Warhead;
	if (Take_Damage(damage, 0, warhead, NULL, false) == RESULT_DESTROYED) {
		Tiberium_Transmogrify(where);
	}
}


/// <summary>
/// Puts a neutral SmallVisceroid where this object died of tiberium, at its type's or the [General] TiberiumTransmogrify
/// chance, in a map with TiberiumDeathToVisceroid=yes. A visceroid with no room to stand is not made.
/// </summary>
void FootClass::Tiberium_Transmogrify(Coord const & where)
{
	int const chance = ProductionRules::Type_Or_Rule(TClass->TiberiumTransmogrify, Rule->TiberiumTransmogrify);
	if (!Scen->IsTiberiumDeathToVisceroid || Rule->SmallVisceroid == NULL || chance <= 0 || !Percent_Chance(chance)) {
		return;
	}
	HouseClass * neutral = House_From_HousesType(HouseTypeClass::From_Name("Neutral"));
	if (neutral == NULL) {
		return;
	}
	ObjectClass * visceroid = Rule->SmallVisceroid->Create_One_Of(neutral);
	if (visceroid != NULL && !visceroid->Unlimbo(where, DIR_N)) {
		visceroid->Delete_Me();
	}
}


/// <summary>
/// Mends this object on a tiberium cell (Ares TiberiumHealEnabled) when its type has TiberiumHeal=yes or it has the
/// TIBERIUM_HEAL veteran ability, unless it is on a bridge or above HoverHeight. It mends on the frames that are a whole
/// number of the tiberium's heal delays into the game.
/// </summary>
void FootClass::Tiberium_Heal(void)
{
	if (Strength <= 0 || Strength >= TClass->MaxStrength || !(TClass->IsTiberiumHeal || Has_Ability(ABILITY_TIBERIUM_HEAL))) {
		return;
	}
	TiberiumType const tib = Map[Center_Coord()].Tiberium_Type_Here();
	if (tib == TIBERIUM_NONE || IsOnBridge || Get_Height_AGL() > Rule->HoverHeight) {
		return;
	}
	TiberiumClass const * tiberium = Tiberiums[tib];
	double const minutes = ProductionRules::Type_Or_Rule(tiberium->HealDelay, Rule->TiberiumHeal);
	if (Frame % std::max((int)(minutes * TICKS_PER_MINUTE), 1) != 0) {
		return;
	}
	int step = ProductionRules::Type_Or_Rule(tiberium->HealStep, Rule->RepairStep);
	if (RTTI == RTTI_INFANTRY) {
		step = ProductionRules::Type_Or_Rule(tiberium->HealIStep, Rule->IRepairStep);
	} else if (RTTI == RTTI_UNIT) {
		step = ProductionRules::Type_Or_Rule(tiberium->HealUStep, ProductionRules::Type_Or_Rule(Rule->URepairStep, Rule->RepairStep));
	}
	Strength = std::min(Strength + step, TClass->MaxStrength);
}


/// <summary>
/// Leaves tiberium in up to five of the cells around where this object was destroyed (Ares TiberiumRemains): the tiberium of
/// its own cell, else the first tiberium type, in each neighbouring cell that can take it, starting north and going clockwise.
/// </summary>
void FootClass::Spill_Tiberium(Coord const & where) const
{
	Cell const cell = where.As_Cell();
	TiberiumType tib = Map[cell].Tiberium_Type_Here();
	if (tib == TIBERIUM_NONE) {
		tib = TiberiumType(0);
	}
	if (tib >= Tiberiums.Count()) {
		return;
	}
	int placed = 0;
	for (int face = FACING_FIRST; face < FACING_COUNT && placed < 5; face++) {
		Cell const next = Adjacent_Cell(cell, (FacingType)face);
		if (Map.In_Radar(next) && Map[next].Place_Tiberium(tib, 0)) {
			placed++;
		}
	}
}


/***********************************************************************************************
 * FootClass::Take_Damage -- Handles taking damage to this object.                             *
 *                                                                                             *
 *    This routine intercepts the damage assigned to this object and if this object is         *
 *    a member of a team, it informs the team that the damage has occurred. The team may       *
 *    change it's priority or action based on this event.                                      *
 *                                                                                             *
 * INPUT:   damage      -- The damage points inflicted on the unit.                            *
 *                                                                                             *
 *          distance    -- The distance from the point of damage to the unit itself.           *
 *                                                                                             *
 *          warhead     -- The type of damage that is inflicted.                               *
 *                                                                                             *
 *          source      -- The perpetrator of the damage. By knowing who caused the damage,    *
 *                         the team know's who to "get even with".                             *
 *                                                                                             *
 * OUTPUT:  Returns with the result type of the damage.                                        *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   12/30/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
ResultType FootClass::Take_Damage(int & damage, int distance, WarheadTypeClass const * warhead, TechnoClass * source, bool forced, bool no_crew, HouseClass * sourcehouse)
{
	// Ares TiberiumRemains: whether this object leaves tiberium if the hit destroys it, and where it stands before the hit.
	bool const remains = TClass->TiberiumRemains >= 0 ? TClass->TiberiumRemains != 0 : (Rule->IsTiberiumHealEnabled && TClass->IsTiberiumHeal);
	Coord const where = remains ? Center_Coord() : Coord(0, 0, 0);

	// A sonic warhead drives out a parasite eating this foot, and the attacker drops its target (FootClass::ReceiveDamage, 0x4D7330).
	if (warhead != NULL && warhead->IsSonic && ParasiteEatingMe != NULL && ParasiteEatingMe->ParasiteImUsing) {
		ParasiteEatingMe->ParasiteImUsing->Exit_Unit();
		if (source != NULL) {
			source->Assign_Target(NULL);
		}
	}

	// The parasite inside reacts to the hit as dealt, before armor or other modifiers change it (FootClass::ReceiveDamage, 0x4D7330).
	if (ParasiteEatingMe != NULL && ParasiteEatingMe->ParasiteImUsing) {
		ParasiteEatingMe->ParasiteImUsing->Victim_Hit(damage, source, warhead);
	}

	ResultType result = BASECLASS::Take_Damage(damage, distance, warhead, source, forced, no_crew, sourcehouse);

	if (result == RESULT_ALREADY_DESTROYED) {
		return(result);
	}

	if (result == RESULT_DESTROYED && remains) {
		Spill_Tiberium(where);
	}

	if (result != RESULT_NONE && Team) {

		Team->Took_Damage(this, result, source);

	} else {

		if (result != RESULT_DESTROYED && result != RESULT_NONE) {

			/*
			**	Determine if the target that is currently being attacked has a weapon that can
			**	do harm to a ground based unit. This information is needed so that an appropriate
			**	response will occur when damage is taken.
			*/
//			bool tweap = false;
//			if (As_Techno(TarCom)) {
//				tweap = (As_Techno(TarCom)->TClass->PrimaryWeapon != NULL);
//			}

			if (Team != NULL && Team->Class->IsWhiner && !House->Is_Human_Player()) {
				if (source == NULL) {
					return(result);
				}
				if (warhead == NULL || !warhead->Keys.IsNonprovocative) {
					Base_Is_Attacked(source);
				}
			}

			/*
			**	This ensures that if a unit is in sticky mode, then it will snap out of
			**	it when it takes damage.
			*/
			if (source != NULL && Current_Mission_Control().IsNoThreat && !Current_Mission_Control().IsZombie) {
				Enter_Idle_Mode();
			}

			#if 0
			/*
			**	If this object is not part of a team and it can retaliate for the damage, then have
			**	it try to do so. This prevents it from just sitting there and taking damage.
			*/
			if (Is_Allowed_To_Retaliate(source)) {

				int primary = What_Weapon_Should_I_Use(source->As_Target());
				if (In_Range(source, primary) || !House->IsHuman) {
					Assign_Target(source->As_Target());
				}

				if (Mission == MISSION_AMBUSH) {
					Assign_Mission(MISSION_HUNT);
				}

				/*
				**	Simple retaliation cannot occur because the source of the damage
				**	is too far away. If scatter logic is enabled, then scatter now.
				*/
				if (TarCom == NULL && NavCom == NULL && Rule->IsScatter) {
					Scatter(COORD_NONE, true);
				}

			} else {

				/*
				**	If this object isn't doing anything important, then scatter.
				*/
				if (Current_Mission_Control().IsScatter && !IsTethered && !IsDriving && TarCom == NULL && NavCom == NULL && RTTI != RTTI_AIRCRAFT && RTTI != RTTI_VESSEL) {
					if (!House->IsHuman || Rule->IsScatter) {
						Scatter(COORD_NONE, true);
					}
				}
			}
			#endif
		}
	}
	return(result);
}


/***********************************************************************************************
 * FootClass::Active_Click_With -- Initiates attack or move according to target clicked on.    *
 *                                                                                             *
 *    At this level, the object is known to have the ability to attack or move to the          *
 *    target specified (in theory). Perform the attack or move as indicated.                   *
 *                                                                                             *
 * INPUT:   target   -- The target clicked upon that will precipitate action.                  *
 *                                                                                             *
 * OUTPUT:  Returns with the type of action performed.                                         *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   01/06/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
bool FootClass::Active_Click_With(ActionType action, ObjectClass * object, bool is_waypoint)
{
	assert(object != NULL);

	// A DirectRocker-linked unit that is not Pushy refuses the click (FootClass::ObjectClickedAction, 0x4D74E0).
	if (DirectRockerLinkedUnit != NULL && !TClass->IsPushy) {
		return(false);
	}

	switch (action) {
		case ACTION_DETONATE:
			if (BombHouse != NULL) {
				OutList.push_back(EventClass(BombHouse->HeapID, EventClass::DETONATE, TargetClass(this)));
			}
			return(true);

		case ACTION_GUARD_AREA:
			if (Can_Player_Fire() && Can_Player_Move()) {
				if (((RTTI == RTTI_INFANTRY &&
						((InfantryClass *)this)->Class->IsBomber) || Has_Ability(ABILITY_C4)) &&
						object->RTTI == RTTI_BUILDING &&
						((BuildingClass *)object)->Class->Can_Plant_C4() &&
						!House->Is_Ally(object)) {

					Player_Assign_Mission(MISSION_SABOTAGE, NULL, object);
				} else {
					Player_Assign_Mission(MISSION_GUARD_AREA, object);
				}
				return(true);
			}
			break;

		case ACTION_SELF:
			Player_Assign_Mission(MISSION_UNLOAD);
			return(true);

		case ACTION_ATTACK:
			if (Can_Player_Fire()) {
				Player_Assign_Mission(MISSION_ATTACK, object);
				return(true);
			}
			break;

		case ACTION_ENTER:
			if (Can_Player_Move() && object && Dynamic_Cast<TechnoClass *>(object) /*&& !((RadioClass *)object)->In_Radio_Contact()*/) {
				Player_Assign_Mission(MISSION_ENTER, NULL, object);
				return(true);
			}
			break;

		case ACTION_CAPTURE:
			if (Can_Player_Move()) {
				Player_Assign_Mission(MISSION_CAPTURE, NULL, object);
				return(true);
			}
			break;

		case ACTION_SABOTAGE:
			if (Can_Player_Move() && object->RTTI == RTTI_BUILDING && ((BuildingClass *)object)->Class->Can_Plant_C4()) {
				Player_Assign_Mission(MISSION_SABOTAGE, NULL, object);
				return(true);
			}
			break;

		case ACTION_NOMOVE:
			if (Map.Is_Shrouded(object->Center_Coord()) && !TClass->IsMoveToShroud) {
				return(false);
			}
			/// intentional fallthrough
		case ACTION_MOVE:
			if (Can_Player_Move()) {

				AbstractClass * targ = object;

				Coord center = object->Center_Coord();
				if (center.Z <= Map.Get_Height_GL(center)) {
					center.Z = Map.Get_Height_GL(center);
				}

				if (((TClass->IsSubterranean && !Rule->IsShroudedSubteranneanMovesAllowed) || RTTI == RTTI_AIRCRAFT) && Map.Is_Shrouded(center)) return(true);

				MZoneType mzone = TClass->MZone;
				Cell cell = object->Destination_Coord().As_Cell();
				bool in_radar = Map.In_Local_Radar(cell);
				CellClass * cptr = &Map[Destination_Coord()];

				if (mzone == MZONE_SUBTERANNEAN) mzone = MZONE_NORMAL;
				else if (mzone == MZONE_FLYER) mzone = MZONE_INFANTRY;

				bool moveanywhere = TClass->IsSubterranean || (RTTI == RTTI_INFANTRY && ((InfantryClass*)this)->Class->IsJumpJet) || RTTI == RTTI_AIRCRAFT;

				bool ontobridge = Is_Moving_Onto_Bridge();
				Coord coord = cell.As_Coord();
				coord.Z = Map.Get_Height_GL(coord);
				bool shrouded = Map.Is_Shrouded(coord);
				bool forcemove = !is_waypoint && (Keyboard->Down(Options.KeyForceMove1) || Keyboard->Down(Options.KeyForceMove2));

				if (moveanywhere && action == ACTION_NOMOVE) {
					Cell nearby = Map.Nearby_Location(cell, TClass->Speed, -1, mzone, Map[cell].IsUnderBridge, Point2D(1, 1), false, true, TClass->IsSubterranean && HeightAGL < 0, true);
					if (nearby != CELL_NONE) {
						targ = &Map[nearby];
					}
				} else {
					/*
					**	If the destination object is not the same zone, then pick a nearby location.
					*/
					if (!in_radar || !moveanywhere && (shrouded || action == ACTION_NOMOVE || forcemove && RTTI == RTTI_INFANTRY || !Map.Is_Same_Cell_Zone(cptr->CellID, cell, mzone, ontobridge, Map[cell].IsUnderBridge, false))) {
						Cell nearby = Map.Nearby_Location(cell, TClass->Speed, Map.Get_Cell_Zone(cptr->CellID, mzone, ontobridge), mzone, Map[cell].IsUnderBridge, Point2D(1, 1), false, true, false, true);
						if (nearby != CELL_NONE) {
							targ = &Map[nearby];
						}
					}
				}

				if (targ != NULL) {
					Player_Assign_Mission(MISSION_MOVE, NULL, targ);
				}
				return(true);
			}
			break;

		case ACTION_PATROL_WAYPOINT:
			return(false);

		case ACTION_ATTACK_SUPPORT: {
				WeaponDataStruct const * wdata = Get_Class_Weapon_Data(0);
				bool heals = (wdata != 0 && wdata->Weapon != 0 && wdata->Weapon->Attack < 0);
				Player_Assign_Mission(heals ? MISSION_GUARD_AREA : MISSION_GUARD, this, NULL);
			}
			return(true);

		default:
			return(true);
	}
	return(false);
}


/***********************************************************************************************
 * FootClass::Active_Click_With -- Performs action as a result of left mouse click.            *
 *                                                                                             *
 *    This routine performs the action requested when the left mouse button was clicked over   *
 *    a cell. Typically, this is just a move command.                                          *
 *                                                                                             *
 * INPUT:   action   -- The predetermined action that should occur.                            *
 *                                                                                             *
 *          cell     -- The cell number that the action should occur at.                       *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   01/19/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
bool FootClass::Active_Click_With(ActionType action, Cell const & cell, bool is_waypoint)
{
	// A DirectRocker-linked unit that is not Pushy refuses the click (FootClass::CellClickedAction, 0x4D7D50).
	if (DirectRockerLinkedUnit != NULL && !TClass->IsPushy) {
		return(false);
	}

	action = What_Action(cell, false, is_waypoint);

	if (!Map.In_Local_Radar(cell) && action != ACTION_NOMOVE) {
		return(false);
	}

	switch (action) {
		case ACTION_PATROL_WAYPOINT:
			if (Can_Player_Move()) {
				Cell moveto = Move_Order(cell, false);
				Player_Assign_Mission(MISSION_PATROL, NULL, &Map[moveto]);
				break;
			}
			return(false);

		case ACTION_GUARD_AREA:
			if ((Can_Player_Fire() || Is_Renovator()) && Can_Player_Move()) {
				Player_Assign_Mission(MISSION_GUARD_AREA, &Map[cell]);
				break;
			}
			return(false);

		case ACTION_HARVEST:
			Player_Assign_Mission(MISSION_HARVEST, NULL, &Map[cell]);
			break;

		case ACTION_MOVE:
			if (AllowVoice && Rule->MoveFlash != NULL) {
				Coord coord = cell;
				coord.Z = Map.Get_Height_GL(coord);
				if (Map[coord].IsUnderBridge) {
					coord.Z += BRIDGE_LEPTON_HEIGHT;
				}
				int scenid = Scen->UniqueID;
				if (Session.Type != GAME_NORMAL && Session.Type != GAME_SKIRMISH) {
					Scen->UniqueID = -3;
					((AnimTypeClass *)Rule->MoveFlash)->YSortAdjust = -5000;
				}
				AnimClass * moveflash = new AnimClass(Rule->MoveFlash, coord);
				if (Session.Type != GAME_NORMAL && Session.Type != GAME_SKIRMISH) {
					Scen->UniqueID = scenid;
					Anims.Delete(moveflash);
					MoveFlashes.Add(moveflash);
				}
			}
			// Fall into next case.

		case ACTION_NOMOVE: {
			Cell moveto = Move_Order(cell, false);
			if (moveto != CELL_NONE) {
				Player_Assign_Mission(MISSION_MOVE, NULL, &Map[moveto]);
				break;
			}
		}
		return(false);

		case ACTION_ATTACK: {
			VeinholeMonsterClass * veinhole = VeinholeMonsterClass::Get_Monster_At(cell);
			if (veinhole != NULL && !veinhole->IsDead && veinhole->Strength > 0) {
				Player_Assign_Mission(MISSION_ATTACK, veinhole);
				break;
			} else {
				Player_Assign_Mission(MISSION_ATTACK, &Map[cell]);
				break;
			}
		}
		return(false);

		/*
		**	Engineer attempting to capture bridge to repair it
		*/
		case ACTION_CAPTURE:
			if (Can_Player_Move()) {
				Player_Assign_Mission(MISSION_CAPTURE, NULL, &Map[cell]);
				break;
			}
			return(false);

		case ACTION_ENTER:
			if (Can_Player_Move()) {
				Player_Assign_Mission(MISSION_ENTER, NULL, &Map[cell]);
				break;
			}
			return(false);

		case ACTION_SABOTAGE:
			Player_Assign_Mission(MISSION_SABOTAGE, NULL, &Map[cell] );
			break;

		case ACTION_ENTER_TUNNEL: {
			TubeClass * tunnel = Map[cell].Get_Tunnel();
			TubeClass * exittunnel = Map[(Cell)tunnel->Exit].Get_Tunnel();
			Cell exit = Adjacent_Cell((Cell)tunnel->Exit, Facing_Sub(exittunnel->EnterDir, FACING_180));
			Player_Assign_Mission(MISSION_MOVE, NULL, &Map[exit]);
			break;
		}
	}
	return(true);
}


/// <summary>
/// Puts the object into its idle state now that it has run out of orders.
/// This routine will end any piggyback locomotion and then look around for further work --
/// a queued route destination, a waypoint path to resume, or an archived target to head back
/// to -- before finally bringing the object to a halt.
/// </summary>
/// <param name="resume_waypoint">Should an interrupted waypoint path be resumed?</param>
/// <returns>bool; Was other work taken up instead of going idle?</returns>
bool FootClass::Enter_Idle_Mode(bool initial, bool resume_waypoint)
{
	if (!IsIdle) {
		IsIdle = true;

		// Idle mode frees what this object is warping (TechnoClass::EnterIdleMode, 0x709A40).
		if (TemporalImUsing && TemporalImUsing->Target != NULL) {
			TemporalImUsing->Let_Go();
		}

		// An attack-move that goes on keeps the object from taking its next planned order (TechnoClass::EnterIdleMode, 0x709A40).
		bool const attack_moving = Refresh_Mega_Mission();

		if (IsToScatter) {
			IsToScatter = false;
			Scatter(COORD_NONE, true);
		}

		bool was_piggybacking = false;
		IPiggyback * piggy = Piggyback_Of(Locomotion.get());
		if (piggy != NULL && piggy->Is_Ok_To_End()) {
			Locomotion = piggy->End_Piggyback();
			was_piggybacking = true;
		}

		if (RouteQueue.Count() > 0) {
			Advance_Route_Queue();
			return(true);
		}

		// gamemd queues the next planned order as an event (TechnoClass::TryNextPlanningTokenNode, 0x6385c0), so the order
		// reaches a unit that is placed on the map (TechnoClass::Unlimbo, 0x6F6E1B) after the order of whatever placed it.
		if (!attack_moving) {
			if (initial && IsPlanRunning) {
				IsPlanAdvanceDeferred = true;
			} else if (Advance_Planned_Order()) {
				return(true);
			}
		}

		if (CurrentMission != MISSION_PATROL || Status == 0) {
			if (resume_waypoint) {
				Advance_Waypoint_Path();
			}
		}

		if (was_piggybacking) {
			return(true);
		}

		// A slave does not return to a remembered cell, as it takes orders only from its miner (FootClass::EnterIdleMode, 0x4D82B0).
		if (RTTI == RTTI_INFANTRY && SlaveOwner == NULL) {
			AbstractClass *target = ArchiveTarget;
			if (target != NULL) {
				if (CurrentMission != MISSION_GUARD_AREA) {
					Assign_Mission(MISSION_MOVE);
					ArchiveTarget = NULL;
				}
				Assign_Destination(target, true);
			}
		}

		Set_Speed(0);
	}

	return(false);
}


/// <summary>Counts the units of a house that hold at least one planned order.</summary>
int Planned_Unit_Count(HouseClass const * house)
{
	int count = 0;
	for (int index = 0; index < Feet.Count(); index++) {
		FootClass const * foot = Feet[index];
		if (foot->House == house && foot->PlannedOrders.Count() > 0) {
			count++;
		}
	}
	for (int index = 0; index < Buildings.Count(); index++) {
		if (Buildings[index]->House == house && Buildings[index]->Plan.Orders.Count() > 0) {
			count++;
		}
	}
	return(count);
}


/// <summary>Tells whether a mission ends its waypoint path. MISSION_EATEN keeps gamemd's number 9, which gamemd also tests.</summary>
bool Planned_Order_Is_Terminal(MissionType mission)
{
	return(mission == MISSION_ENTER || mission == MISSION_CAPTURE || mission == MISSION_EATEN);
}


/// <summary>
/// Tells whether a mission never completes at its target. An attack or guard area at a cell is
/// continual, and so is a guard area with no target.
/// </summary>
bool Planned_Order_Is_Continual(MissionType mission, xTargetClass const & target)
{
	RTTIType const kind = target;
	if (mission == MISSION_ATTACK) {
		return(kind == RTTI_CELL);
	}
	if (mission == MISSION_GUARD_AREA) {
		return(kind == RTTI_CELL || kind == RTTI_NONE);
	}
	return(false);
}


namespace {
	/// <summary>Checks that the unit is active, outside limbo and alive, so it can carry out a plan.</summary>
	bool Planned_Unit_Can_Run(FootClass const & foot)
	{
		return(foot.IsActive && !foot.IsInLimbo && foot.Strength > 0);
	}
}


/// <summary>
/// Checks that the object target and the object destination of a planned order are still alive,
/// as EventClass::Execute requires for a mega mission. A cell is always valid.
/// </summary>
bool Planned_Order_Objects_Live(PlannedOrderClass const & order)
{
	xTargetClass const * targets[] = {&order.Target, &order.Destination};
	for (xTargetClass const * target : targets) {
		if (target->Is_Valid()) {
			ObjectClass * object = target->As_Object();
			if (object != NULL && (!object->IsActive || object->Strength == 0 || object->IsInLimbo)) {
				return(false);
			}
		}
	}
	return(true);
}


/// <summary>
/// Tells why the unit cannot take another planned order, checking the last queued order first.
/// </summary>
/// <returns>PlannedOrderBlock; PLANNED_ORDER_OPEN when the unit can take one.</returns>
/// <remarks>The order of the checks follows gamemd (PlanningNodeClass::ProcessCommand). A terminal or
/// continual last order blocks first, then a closed loop (0x6383C4), then the count, and the house limit applies
/// only to a unit with no plan yet.
/// The house limit is also checked for the whole selection before any order is given (display.cpp).</remarks>
PlannedOrderBlock FootClass::Planned_Order_Block(void) const
{
	int const queued = PlannedOrders.Count();
	if (queued > 0) {
		PlannedOrderClass const & last = PlannedOrders[queued - 1];
		if (Planned_Order_Is_Terminal(last.Mission)) {
			return(PLANNED_ORDER_AFTER_TERMINAL);
		}
		if (Planned_Order_Is_Continual(last.Mission, last.Target)) {
			return(PLANNED_ORDER_AFTER_CONTINUAL);
		}
	}
	if (PlannedLoopLead >= 0) {
		return(PLANNED_ORDER_AFTER_LOOP);
	}
	if (queued >= PLANNED_ORDER_LIMIT) {
		return(PLANNED_ORDER_NODE_FULL);
	}
	if (queued == 0 && Planned_Unit_Count(House) >= PLANNED_UNIT_LIMIT) {
		return(PLANNED_ORDER_HOUSE_FULL);
	}
	return(PLANNED_ORDER_OPEN);
}


bool FootClass::Planned_Leg_Replaces_Idle(bool result) const
{
	return(result && HasPlannedRunningOrder && (CurrentMission == PlannedRunningOrder.Mission || MissionQueue == PlannedRunningOrder.Mission));
}


/// <summary>
/// Appends a planned order to the unit's queue.
/// </summary>
/// <returns>bool; Was the order queued? False when the unit cannot take one (see Planned_Order_Block).</returns>
bool FootClass::Add_Planned_Order(PlannedOrderClass const & order)
{
	if (Planned_Order_Block() != PLANNED_ORDER_OPEN) {
		return(false);
	}
	PlannedOrders.Add(order);

	// The first order after the last commit marks where a running plan has to stop (PlanningNodeClass, 0x639A50).
	if (PlannedCommittedLead < 0) {
		PlannedCommittedLead = PlannedOrders.Count() - 1;
	}
	return(true);
}


/// <summary>
/// Tells whether the unit is idle enough for a committed plan to take it over at once.
/// </summary>
/// <returns>bool; True on a guard mission, and on an attack or guard area mission aimed at a cell (a guard area
/// with no target counts too). A unit on any other mission, such as a move or an enter order, is busy.</returns>
/// <remarks>The plan commit starts a plan only for such a unit (EventClass plan commit 0x637e00, testing 0x638c70).
/// A busy unit keeps its order and takes the plan when it goes idle (TechnoClass::TryNextPlanningTokenNode, 0x6385c0,
/// called from EnterIdleMode and the mission handlers). So a soldier walking to a transport still boards it.</remarks>
bool FootClass::Is_Free_For_Plan(void) const
{
	if (CurrentMission == MISSION_GUARD) {
		return(true);
	}
	if (CurrentMission == MISSION_ATTACK || CurrentMission == MISSION_GUARD_AREA) {
		if (TarCom != NULL) {
			return(TarCom->RTTI == RTTI_CELL);
		}
		return(CurrentMission == MISSION_GUARD_AREA);
	}
	return(false);
}


/// <summary>
/// Starts the unit's committed plan. A unit that is free for it issues its first order now; a busy unit keeps its
/// current order and takes the plan when it goes idle (see Is_Free_For_Plan). Each later order is issued
/// when the unit goes idle.
/// </summary>
void FootClass::Start_Planned_Orders(void)
{
	PlannedCommittedLead = -1;
	if (PlannedOrders.Count() > 0) {
		IsPlanRunning = true;
		if (Is_Free_For_Plan()) {
			Advance_Planned_Order();
		}
	}
}


/// <summary>
/// Issues the next planned order of a running plan.
/// </summary>
/// <returns>bool; Was an order issued? False when the plan is not running, or when no committed order is left
/// to issue, which stops the plan until the next commit (TechnoClass::TryNextPlanningTokenNode, 0x6385C0). A unit that is inactive, in limbo or dead clears the plan. An order whose object target
/// or object destination is gone (dead, inactive or in limbo) is dropped and the next order is tried,
/// so the rest of the plan still runs (PlanningNodeClass::ProcessPendingPlans, 0x637270).</returns>
bool FootClass::Advance_Planned_Order(void)
{
	if (!IsPlanRunning) {
		return(false);
	}
	if (!Planned_Unit_Can_Run(*this)) {
		Clear_Planned_Orders();
		return(false);
	}

	// The teleport locomotor refuses a move until its hold after a jump has ended, so the order waits for that end
	// (TechnoClass::EnterIdleMode, 0x709A40, tests IsNotWarpingIn, and 0x719BF0 calls it as the hold ends).
	if (Is_Chrono_Warping()) {
		IsPlanAdvanceDeferred = true;
		return(false);
	}

	// A unit that must rearm first keeps its plan; its idle mission sends it to a dock.
	if (Plan_Waits_For_Rearm()) {
		return(false);
	}

	// A loop order that ends at once would start the next one inside this call, round the loop forever, so the next waits for the unit's update.
	if (IsAdvancingPlan && PlannedLoopLead >= 0) {
		IsPlanAdvanceDeferred = true;
		return(false);
	}

	// The order that starts here is the one a deferred advance was waiting to start.
	IsPlanAdvanceDeferred = false;

	while (PlannedOrders.Count() > 0 && PlannedCommittedLead != 0) {
		PlannedOrderClass const order = PlannedOrders[0];
		PlannedOrders.Delete_Index(0);
		if (PlannedCommittedLead > 0) {
			PlannedCommittedLead--;
		}

		// gamemd puts an order of the loop back at the end of the plan as it starts it (TechnoClass::PopPlanningTokenNode, 0x636590).
		bool const in_loop = PlannedLoopLead == 0;
		if (PlannedLoopLead > 0) {
			PlannedLoopLead--;
		}
		if (!Planned_Order_Objects_Live(order)) {
			continue;
		}
		if (in_loop) {
			PlannedOrders.Add(order);
		}

		PlannedRunningOrder = order;
		HasPlannedRunningOrder = true;
		IsPlannedRunningInLoop = in_loop;
		PlannedLeg = order.Place();
		EventClass leg(House->HeapID, EventClass::MEGAMISSION, TargetClass(this), order.Mission, order.Target, order.Destination);
		bool const was_advancing = IsAdvancingPlan;
		IsAdvancingPlan = true;
		leg.Execute_Planned_Leg();
		IsAdvancingPlan = was_advancing;
		Started_Planned_Leg();
		return(true);
	}

	IsPlanRunning = false;
	HasPlannedRunningOrder = false;
	IsPlannedRunningInLoop = false;
	if (PlannedOrders.Count() == 0) {
		PlannedLoopLead = -1;
	}
	PlannedLeg.Invalidate();
	return(false);
}


/// <summary>
/// Called after a planned leg has been issued, so a unit can commit the leg it queued.
/// </summary>
void FootClass::Started_Planned_Leg(void)
{
}


/// <summary>
/// Tells whether the unit must rearm before it carries on with its plan.
/// </summary>
/// <returns>bool; False for every unit. An aircraft that rearms at a dock overrides this.</returns>
bool FootClass::Plan_Waits_For_Rearm(void) const
{
	return(false);
}


/// <summary>
/// Puts the attack the unit was carrying out back at the front of its plan, when its target still lives.
/// </summary>
/// <remarks>Only an attack is put back, because only an attack spends ammunition and a rearm can cut it short.
/// A move leg is not put back.</remarks>
void FootClass::Requeue_Interrupted_Planned_Leg(void)
{
	if (HasPlannedRunningOrder && PlannedRunningOrder.Mission == MISSION_ATTACK && Planned_Order_Objects_Live(PlannedRunningOrder)) {
		// A loop order's copy already went back to the end of the plan; it moves to the front instead.
		if (IsPlannedRunningInLoop && PlannedOrders.Count() > 0) {
			PlannedOrders.Delete_Index(PlannedOrders.Count() - 1);
		}
		PlannedOrders.Add_Head(PlannedRunningOrder);
		if (PlannedCommittedLead >= 0) {
			PlannedCommittedLead++;
		}
	}
	HasPlannedRunningOrder = false;
	IsPlannedRunningInLoop = false;
}


/// <summary>
/// Drops every planned order the unit has not yet started and stops its running plan.
/// </summary>
void FootClass::Clear_Planned_Orders(void)
{
	PlannedOrders.Clear();
	IsPlanRunning = false;
	IsPlanAdvanceDeferred = false;
	HasPlannedRunningOrder = false;
	IsPlannedRunningInLoop = false;
	PlannedLoopLead = -1;
	PlannedCommittedLead = -1;
	PlannedLeg.Invalidate();
}


/// <summary>
/// Finds the first of the unit's planned orders that sends it to a place.
/// </summary>
/// <returns>int; The index in PlannedOrders, or -1 when no order goes there.</returns>
int FootClass::Planned_Order_Index(xTargetClass const & place) const
{
	for (int index = 0; index < PlannedOrders.Count(); index++) {
		if (PlannedOrders[index].Place() == place) {
			return(index);
		}
	}
	return(-1);
}


/// <summary>
/// Tells whether the unit's plan can loop back to the planned order at an index.
/// </summary>
/// <returns>bool; False when the plan is a loop already, when the index names no order, and when the order is
/// one of the last two, so a loop always has at least three orders (TechnoClass check 0x63AC70).</returns>
bool FootClass::Can_Close_Planned_Loop(int index) const
{
	return(PlannedLoopLead < 0 && index >= 0 && index <= PlannedOrders.Count() - 3);
}


/// <summary>
/// Makes the unit's plan a closed loop back to the planned order at an index.
/// </summary>
/// <returns>bool; Was the loop closed? False when Can_Close_Planned_Loop refuses the index.</returns>
/// <remarks>The orders before the index run once. The rest repeat in order until the unit gets a normal order
/// (PlanningNodeClass loop, 0x639740).</remarks>
bool FootClass::Close_Planned_Loop(int index)
{
	if (!Can_Close_Planned_Loop(index)) {
		return(false);
	}
	PlannedLoopLead = index;
	return(true);
}


/// <summary>
/// Starts the planned orders of every unit of the house, in the order of the global feet list.
/// </summary>
void Planned_Orders_Commit(HouseClass const * house)
{
	for (int index = 0; index < Feet.Count(); index++) {
		FootClass * foot = Feet[index];
		if (foot->House == house) {
			foot->Start_Planned_Orders();
		}
	}
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass * building = Buildings[index];
		if (building->House == house && building->Plan.Orders.Count() > 0) {
			building->Plan.IsRunning = true;
		}
	}
}


/***********************************************************************************************
 * FootClass::Per_Cell_Process -- Perform action based on once-per-cell condition.             *
 *                                                                                             *
 *    This routine is called as this object moves from cell to cell. When the center of the    *
 *    cell is reached, check to see if any trigger should be sprung. For moving units, reduce  *
 *    the path to the distance to the target. This forces path recalculation in an effort to   *
 *    avoid units passing each other.                                                          *
 *                                                                                             *
 * INPUT:   why   -- Specifies the circumstances under which this routine was called.          *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/08/1995 JLB : Created.                                                                 *
 *   07/08/1995 JLB : Handles generic enter trigger event.                                     *
 *   07/16/1995 JLB : If next to a scanner and cloaked, then shimmer.                          *
 *=============================================================================================*/
void FootClass::Per_Cell_Process(PCPType why)
{
	Cell cell;

	if (why == PCP_END) {

		if (Rule->IsTiberiumDamageEnabled) {
			IsTiberiumCellEntered = true;
		}

		IsScattering = false;

		/*
		**	Clear any unloading flag if necessary.
		*/
		IsUnloading = false;

		if (LastAdjacencyCell != Cell(0, 0)) {
			if (Map.Cell_Region(LastAdjacencyCell) != Map.Cell_Region(PositionCell)) {
				HousesType owner = Owner();
				Get_Cell_Ptr()->Adjust_Threat(owner, ThreatPosed);
				Map[LastAdjacencyCell].Adjust_Threat(owner, -ThreatPosed);
			}
			int face;
			for (face = FACING_FIRST; face < FACING_COUNT; face++) {
				Cell c = Adjacent_Cell(LastAdjacencyCell, (FacingType)face);
				CellClass *cptr = &Map[c];
				cptr->AdjacentObjectCount--;
			}
			LastAdjacencyCell = PositionCell;
			for (face = FACING_FIRST; face < FACING_COUNT; face++) {
				Cell c = Adjacent_Cell(LastAdjacencyCell, (FacingType)face);
				CellClass *cptr = &Map[c];
				cptr->AdjacentObjectCount++;
			}
		}

		/*
		**	If adjacent to an enemy techno that has the ability to reveal a sub,
		**	then shimmer the cloaked object.
		*/
		if (Cloak == CLOAKED) {
			for (FacingType face = FACING_N; face < FACING_COUNT; face++) {
				cell = Adjacent_Cell(PositionCell, (FacingType)face);

				if (Map.In_Local_Radar(cell)) {
					TechnoClass const * techno = Map[cell].Cell_Techno();

					if (techno && !techno->House->Is_Ally(this) && (techno->TClass->IsScanner || techno->Has_Ability(ABILITY_SENSORS))) {
						Do_Shimmer();
						break;
					}
				}
			}
		}

		/*
		**	Shorten the path if the target is now within weapon range of this
		**	unit and this unit is on an attack type mission.
		*/
		int primary = What_Weapon_Should_I_Use(TarCom);
		bool inrange = false;
		FootClass const * foot = dynamic_cast<FootClass *>(TarCom);
		if (foot != NULL) {
			inrange = In_Range(foot->Likely_Coord(), primary);
		}

		if ((Mission == MISSION_RESCUE || Mission == MISSION_GUARD_AREA || Mission == MISSION_ATTACK || Mission == MISSION_HUNT) && inrange && RouteQueue.Count() == 0) {
			Assign_Destination(NULL);
			Path[0] = FACING_NONE;
		}

		cell = PositionCell;
		CellClass * cellptr = &Map[cell];

		/*
		**	Trigger event associated with the player entering the cell.
		*/
		TagClass * tag = cellptr->Tag;
		int x = cell.X;
		int y = cell.Y;
		if (((!cellptr->IsUnderBridge && !cellptr->WasUnderBridge) || IsOnBridge) && tag != NULL) {
			tag->Spring(TEVENT_PLAYER_ENTERED, this, PositionCell);

			/*
			**	Yuri's Revenge has a second entry event that aircraft overflying the cell also
			**	spring. The tag may have gone with the first event, so it is fetched again.
			*/
			if (cellptr->Tag != NULL) {
				cellptr->Tag->Spring(TEVENT_ENTERED_OR_OVERFLOWN, this, PositionCell);
			}

			// gamemd offers the spy events to the cell's tag only when a disguised infantryman enters.
			if (RTTI == RTTI_INFANTRY && DisguiseType != NULL && DisguiseHouse != NULL && cellptr->Tag != NULL) {
				cellptr->Tag->Spring(TEVENT_SPY_ENTERING_AS_HOUSE, this, PositionCell);
				if (cellptr->Tag != NULL) {
					cellptr->Tag->Spring(TEVENT_SPY_ENTERING_AS_INFANTRY, this, PositionCell);
				}
			}
		}

		/*
		**	Check for horizontal trigger crossing.
		*/
		if (cellptr->IsHorizontalLine) {
			for (int index = 0; index < Map.MapRect.Width; index++) {
				cellptr = &Map[Cell(index+Map.MapRect.X, y)];
				tag = cellptr->Tag;
				if (tag != NULL) {
					if (tag->Is_Cross_Horizontal()) {
						tag->Spring(TEVENT_CROSS_HORIZONTAL, this, PositionCell);
					}
				}
			}
		}

		/*
		**	Check for vertical trigger crossing.
		*/
		if (cellptr->IsVerticalLine) {
			for (int index = 0; index < Map.MapRect.Height; index++) {
				tag = Map[Cell(x, index+Map.MapRect.Y)].Tag;
				if (tag != NULL) {
					if (tag->Is_Cross_Vertical()) {
						tag->Spring(TEVENT_CROSS_VERTICAL, this, PositionCell);
					}
				}
			}
		}

		/*
		**	Check for zone entry trigger events.
		*/
		for (MapTriggerID = 0; MapTriggerID < MapTags.Count(); MapTriggerID++) {
			tag = MapTags[MapTriggerID];
			if (tag != NULL) {
				if (tag->Is_Enters_Zone()) {
					if (Map.Is_Same_Cell_Zone(tag->Get_Position(), Destination_Coord().As_Cell(), TClass->MZone, Map[tag->Get_Position()].IsUnderBridge, Is_Moving_Onto_Bridge())) {
						tag->Spring(TEVENT_ENTERS_ZONE, this, Destination_Coord().As_Cell());
					}
				}
			}
		}

		BuildingClass * building = cellptr->Cell_Building();
		if (building != NULL) {
			if (building->Class->IsLaserFence && building->LaserFenceFrame < 8) {
				RTTIType rtti = RTTI;
				if (rtti > RTTI_NONE && (rtti <= RTTI_AIRCRAFT || rtti == RTTI_INFANTRY) && Strength > 0) {
					Take_Damage(Strength, 0, Rule->C4Warhead, building, true, true);
				}
			}
		}

		if (IsOnBridge && !Map[(Coord const &)PositionCoord].IsUnderBridge) {
			Fall_From_Height();
		}

		/*
		**	If any of these triggers cause this unit to be destroyed, then
		**	stop all further processing for this unit.
		*/
		if (!IsActive) return;

		if (!Map.In_Local_Radar((Cell const &)PositionCell) && Should_Delete_Off_Map()) {
			if (RTTI == RTTI_UNIT && TClass->IsHunterSeeker && TarCom != NULL) {
				TechnoClass * techno = Dynamic_Cast<TechnoClass *>(TarCom);
				WeaponTypeClass * weap = PrimaryWeapon;
				WarheadTypeClass const * wh = weap->WarheadPtr;
				int damage = weap->Attack;
				techno->Take_Damage(damage, 0, wh, this, true, true);
			}
			Delete_Me();
			return;
		}

		if (IsSelected && !House->Is_Player_Control() && Map.Is_Shrouded(PositionCoord)) {
			Unselect();
		}
	}

	if (CurrentPath != PATH_NONE) {
		WaypointPathClass * path = PlayerPtr->Paths[CurrentPath];
		WaypointClass * next_waypoint = path->Get_Waypoint(NextWaypoint);
		if (next_waypoint != NULL) {
			Cell wp_cell = next_waypoint->Location;
			if (Map.DraggedWaypoint == next_waypoint) {
				wp_cell = Map.DraggedWaypointCoord;
			}
			if (WaypointOffsetCell + wp_cell != WaypointTargetCell) {
				Execute_Waypoint_Path(next_waypoint);
			}
		} else {
			CurrentPath = PATH_NONE;
			NextWaypoint = NULL;
			WaypointOffsetCell = Cell(0, 0);
			WaypointTargetCell = Cell(0, 0);
		}
	}

	BASECLASS::Per_Cell_Process(why);
}


/***************************************************************************
 * FootClass::Override_Mission -- temporarily overrides a units mission    *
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
void FootClass::Override_Mission(MissionType mission, AbstractClass * tarcom, AbstractClass * navcom)
{
	Sync_Record_Mission(*this, CurrentMission, mission, SYNC_MISSION_OVERRIDE, (uintptr_t)_ReturnAddress());

	Set_Ref(this, SuspendedNavCom, NavCom);
	BASECLASS::Override_Mission(mission, tarcom, navcom);

	Assign_Destination(navcom);
}


/***************************************************************************
 * FootClass::Restore_Mission -- Restores an overridden mission            *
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
bool FootClass::Restore_Mission(void)
{
	if (BASECLASS::Restore_Mission()) {
		Assign_Destination(SuspendedNavCom);
		return(true);
	}
	return(false);
}


/***********************************************************************************************
 * FootClass::Receive_Message -- Movement related radio messages are handled here.             *
 *                                                                                             *
 *    This routine handles radio message that are related to movement. These are used for      *
 *    complex coordinated maneuvers.                                                           *
 *                                                                                             *
 * INPUT:   from     -- Pointer to the originator of this radio message.                       *
 *                                                                                             *
 *          message  -- The radio message that is being received.                              *
 *                                                                                             *
 *          param    -- The optional parameter (could be a movement destination).              *
 *                                                                                             *
 * OUTPUT:  Returns with the radio response appropriate to the message received. Usually the   *
 *          response is RADIO_ROGER.                                                           *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/14/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
RadioMessageType FootClass::Receive_Message(RadioClass * from, RadioMessageType message, intptr_t & param)
{
	BuildingClass const * building = NULL;
	ObjectClass *object = NULL;

	switch (message) {

		/*
		**	Answers if this object is located on top of a service depot.
		*/
		case RADIO_ON_DEPOT:
			building = Map[Center_Coord()].Cell_Building();
			if (building == (RadioClass const *)from) {
				return(RADIO_ROGER);
			}
			return(RADIO_NEGATIVE);

		/*
		**	Intercept the repair request and if this object is moving, then no repair
		**	is possible.
		*/
		case RADIO_REPAIR:
			if (NavCom != NULL) return(RADIO_NEGATIVE);
			break;

		/*
		**	Something bad has happened to the object in contact with. Abort any coordinated
		**	activity with this object. Basically, ... run away! Run away!
		*/
		case RADIO_RUN_AWAY:
			if (In_Radio_Contact()) {
				if (NavCom == Contact_With_Whom()) {
					Assign_Destination(NULL);
				}
			}
			if (Mission == MISSION_SLEEP) {
				Assign_Mission(MISSION_GUARD);
				if (Ready_To_Commence()) {
					Commence();
				}
			}
			if (Mission == MISSION_ENTER) {
				Assign_Mission(MISSION_GUARD);
			}
			if (!IsRotating && NavCom == NULL) {
				Scatter(COORD_NONE, true, true);
			}
			break;

		/*
		**	Checks to see if this unit needs to move somewhere. If it is already in motion,
		**	then it doesn't need further movement instructions.
		*/
		case RADIO_NEED_TO_MOVE:
			param = (intptr_t)NavCom;
			if (NavCom == NULL || !Locomotion->Is_Moving()) {
				return(RADIO_ROGER);
			}
			return(RADIO_NEGATIVE);

		/*
		**	Radio request to move to location specified. Typically this is used
		**	for complex loading and unloading missions.
		*/
		case RADIO_MOVE_HERE:
			object = (ObjectClass *)param;
			{
				if (object != NULL && PositionCell == Cell(object->Center_Coord())) {
						return(RADIO_YEA_NOW_WHAT);
				} else {
					if (Mission == MISSION_GUARD && MissionQueue == MISSION_NONE) {
						Assign_Mission(MISSION_MOVE);
					}
					if (MissionQueue == MISSION_ENTER && Ready_To_Commence()) {
						Commence();
					}
					Assign_Destination((ObjectClass *)param);
					Shorten_Mission_Timer();
				}
			}
			return(RADIO_ROGER);

		/*
		**	Requests if this unit is trying to cooperatively load up. Typically, this occurs
		**	for passengers and when vehicles need to be repaired.
		*/
		case RADIO_TRYING_TO_LOAD:
			if (Mission == MISSION_ENTER || MissionQueue == MISSION_ENTER) {
				BASECLASS::Receive_Message(from, message, param);
				return(RADIO_ROGER);
			}
			break;
	}
	return(BASECLASS::Receive_Message(from, message, param));
}


/***********************************************************************************************
 * FootClass::Mission_Enter -- Enter (cooperatively) mission handler.                          *
 *                                                                                             *
 *    This mission handler will cooperatively coordinate the object to maneuver into the       *
 *    object it is in radio contact with. This is used by infantry when they wish to load      *
 *    into an APC as well as by vehicles when they wish to enter a repair facility.            *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns the number of game ticks before this routine should be called again.       *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/15/1995 JLB : Created.                                                                 *
 *   09/22/1995 JLB : Modified to handle the "on hold" condition.                              *
 *=============================================================================================*/
int FootClass::Do_MISSION_ENTER(void)
{
	// An object sent into its owner's grinder keeps heading there and is ground up on arrival.
	if (RTTI == RTTI_INFANTRY || RTTI == RTTI_UNIT) {
		BuildingClass * grinder = NULL;
		if (NavCom != NULL && NavCom->RTTI == RTTI_BUILDING) {
			grinder = (BuildingClass *)NavCom;
		} else if (ArchiveTarget != NULL && ArchiveTarget->RTTI == RTTI_BUILDING) {
			grinder = (BuildingClass *)ArchiveTarget;
		}
		if (grinder != NULL && (grinder->Class->Is_Walk_In_Facility() || grinder->Class->IsBunker)) {
			if (grinder->Takes_Walk_Ins(this)) {
				ArchiveTarget = grinder;
				if (NavCom == NULL) {
					Assign_Destination(grinder);
				}
				return(Current_Mission_Control().Normal_Delay() + Random_Pick(0, 2));
			}
			ArchiveTarget = NULL;
			Assign_Destination(NULL);
			Enter_Idle_Mode();
			return(Current_Mission_Control().Normal_Delay());
		}
	}

	/*
	**	Find out who to coordinate with. If in radio contact, then this the transporter is
	**	defined. If not in radio contact, then try the archive target value to see if that
	**	is suitable.
	*/
	TechnoClass * contact = Contact_With_Whom();
	if (contact == NULL) {
		contact = Dynamic_Cast<TechnoClass *>(ArchiveTarget);
	}

	/*
	**	If in contact, then let the transporter handle the movement coordination.
	*/
	if (contact != NULL) {

		/*
		**	If the transport says to "bug off", then abort the enter mission. The transport may
		**	likely say all is 'ok' with the "RADIO ROGER", then try again later.
		*/
		RadioMessageType const answer = Transmit_Message(RADIO_DOCKING, contact);

		// A transport that answers with the docking message is driving to this passenger; with NoQueueUpToEnter or
		// AmphibiousEnter on it, the passenger waits for it and keeps the link (Phobos's FootClass_Mission_Enter_CheckLink).
		bool waits_for_transport = false;
		if (answer == RADIO_DOCKING && contact->RTTI == RTTI_UNIT) {
			UnitTypeClass const * transport_type = static_cast<UnitClass *>(contact)->Class;
			waits_for_transport = PhobosRules::Set_Or(transport_type->NoQueueUpToEnter, Rule->IsNoQueueUpToEnter) || PhobosRules::Set_Or(transport_type->AmphibiousEnter, Rule->IsAmphibiousEnter);
		}
		if (answer != RADIO_ROGER && !IsTethered && !waits_for_transport) {
			Transmit_Message(RADIO_OVER_OUT);
			Enter_Idle_Mode();
		} else if (waits_for_transport) {
			return(Current_Mission_Control().Normal_Delay() + Random_Pick(0, 2));
		} else {
			if (NavCom == NULL && RouteQueue.Count() > 0 ) {
				IPiggyback * piggy = Piggyback_Of(Locomotion.get());
				if (piggy != NULL && piggy->Is_Ok_To_End()) {
					Locomotion = piggy->End_Piggyback();
				}
				if (RouteQueue.Count() > 0) {
					Advance_Route_Queue();
				}
			} else if (TClass->IsTeleporter) {
				// A teleporter is given its destination again each time, as gamemd's Mission_Enter does
				// (0x4D9290), because its locomotor refuses a destination while it holds after a jump.
				AbstractClass * destination = NavCom;
				Set_Ref(this, NavCom, NULL);
				Assign_Destination(destination, true);
			}
		}

	} else {

		/*
		**	Since there is no potential object to enter, then abort this
		**	mission with some default standby mission.
		*/
		if (!Move_To_Object_Nearby()) {
			if (NavCom == NULL || NavCom->RTTI != RTTI_UNIT && NavCom->RTTI != RTTI_AIRCRAFT) {

				// A harvester that lost its refinery goes back to harvesting, where a player's would stand guard.
				if (RTTI == RTTI_UNIT && (static_cast<UnitClass *>(this)->Class->IsToHarvest || static_cast<UnitClass *>(this)->Class->IsToVeinHarvest)) {
					Assign_Target(NULL);
					Assign_Destination(NULL);
					Assign_Mission(MISSION_HARVEST);
				} else {
					Enter_Idle_Mode();
				}
			}
		}
		Commence();
	}

	return(Current_Mission_Control().Normal_Delay() + Random_Pick(0, 2));
}


/***********************************************************************************************
 * FootClass::Assign_Destination -- Assigns specified destination to NavCom.                   *
 *                                                                                             *
 *    This routine will assign the specified target to the navigation computer. No legality    *
 *    checks are performed.                                                                    *
 *                                                                                             *
 * INPUT:   target   -- The target value to assign to the navigation computer.                 *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/08/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
void FootClass::Assign_Destination(AbstractClass * target, bool)
{
	Sync_Record_Destination(*this, target, (uintptr_t)_ReturnAddress());

	// As FootClass::SetDestination (0x4D94B0): a passenger of an open-topped transport takes no destination.
	if (IsInOpenToppedTransport && target != NULL) {
		return;
	}

	// A held vehicle takes no orders, and a holder that moves lets go of its vehicle (0x4D94B0).
	if (IsAttackedByLocomotor && target != NULL) {
		return;
	}

	// A vehicle in a tank bunker stays there until a deploy order (0x4D94B0).
	if (BunkerLinkedItem != NULL && target != NULL) {
		return;
	}
	if (LocomotorTarget != NULL && target != NULL) {
		Release_Locomotor(true);
	}
	if (target != NULL && TClass->IsOpenTopped && RTTI == RTTI_UNIT && Cargo.Is_Something_Attached()) {
		Let_Go_Before_Move(*this);
	}

	Set_Ref(this, NavCom, target);

	if (NavCom != NULL) {
		if (ParticleSystems[ATTACHED_PARTICLE_FIRE] != NULL) {
			ParticleSystems[ATTACHED_PARTICLE_FIRE]->Delete_Me();
			Set_Ref(this, ParticleSystems[ATTACHED_PARTICLE_FIRE], NULL);
		}

		ClassID const locoid = Locomotion_Class_ID(Locomotion.get());

		if (locoid == ClassID_HoverLocomotion && PathDelay == 0) {
			PathDelay = 1;
		}

		Coord where = NavCom->Destination_Coord_For(this);
		if (SpawnOwner != NULL && NavCom == SpawnOwner) {
			where += Spawner_Recycle_Offset(*SpawnOwner);
		}
		Locomotion->Move_To(where);

	} else if (RTTI != RTTI_AIRCRAFT || (CurrentMission != MISSION_ATTACK && MissionQueue != MISSION_ATTACK) || TarCom == NULL) {
		Locomotion->Stop_Moving();
		Set_Ref(this, NavCom, NULL);
	}

	/*
	**	Presume that the easiest path is tried first. As the findpath proceeds, when
	**	a failure occurs, this threshhold will be increased until path failure
	**	cannot be prevent. At this point, all movement should cease.
	*/
	IsToPathAroundBlockage = false;
	BlockagePathDelay = Rule->BlockagePathDelay;
	PathDelay = 0;
}


/***********************************************************************************************
 * FootClass::Detach_All -- Removes this object from the game system.                          *
 *                                                                                             *
 *    This routine will remove this object from the game system. This routine is called when   *
 *    this object is about to be deleted. All other objects should no longer reference this    *
 *    object in that case.                                                                     *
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
void FootClass::Detach_All(bool all)
{
	if (all) {
		if (Team && !ScenarioInit) {
			Team->Remove(this);
		}
	}

	if (!all) {
		if (In_Radio_Contact() && !House->Is_Ally(Contact_With_Whom())) {
			Transmit_Message(RADIO_OVER_OUT);
		}
	} else {
		Transmit_Message(RADIO_OVER_OUT);
	}

	BASECLASS::Detach_All(all);
}


/***********************************************************************************************
 * FootClass::Rescue_Mission -- Calls this unit to the rescue.                                 *
 *                                                                                             *
 *    This routine is called when the house determines that it should attack the specified     *
 *    target. This routine will determine if it can attack the target specified and if so,     *
 *    the amount of power it can throw at it. This returned power value is used to allow       *
 *    intelligent distribution of retaliation.                                                 *
 *                                                                                             *
 * INPUT:   target   -- The target that this object just might be assigned to attack and thus  *
 *                      how much power it can bring to bear should be returned.                *
 *                                                                                             *
 * OUTPUT:  Returns with the amount of power that this object can bring to bear against the    *
 *          potential target specified.                                                        *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/08/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
int FootClass::Rescue_Mission(AbstractClass * tarcom)
{
	/*
	**	If the target specified is not legal, then it cannot be attacked. Always return
	**	zero in this case.
	*/
	if (tarcom == NULL) return(0);

	/*
	**	If the unit is already assigned to destroy the tarcom then we need
	**	to return a negative value which tells the computer to lower the
	**	desired threat rating.
	*/
	if (TarCom == tarcom) {
		return(-Risk());
	}

	/*
	**	If the unit is currently attacking a target that has a weapon then we
	**	cannot abandon it as it will destroy us if we return to base.
	*/
	if (TarCom != NULL) {
		TechnoClass * techno = Dynamic_Cast<TechnoClass *>(TarCom);
		if (techno != NULL && techno->Is_Weapon_Equipped()) {
			return(0);
		}
	}

	/*
	**	If the unit is in a harvest mission or is currently attacking
	**	something, or is not very effective, then it will be of no help
	**	at all.
	*/
	bool basedefense = Team != NULL && Team->Class->IsBaseDefense;
	if ((Team != NULL && !basedefense) || Mission == MISSION_HARVEST || !Risk()) {
		return(0);
	}

	/*
	**	Find the distance to the target modified by the range.  If the
	**	the distance is 0, then things are ok.
	*/
	int dist = Distance(tarcom) - Weapon_Range(House->Is_Improved_AI() ? What_Weapon_Should_I_Use(tarcom) : 0);
	int threat = Risk() * 1024;
	int speed = -1;
	if (dist > 0) {

		/*
		**	Next we need to figure out how fast the unit moves because this
		**	decreases the distance penalty.
		*/
		speed = std::max((unsigned)Get_Max_Speed(), (unsigned)1);

		int ratio = (speed > 0) ? std::max(dist / speed, 1) : 1;

		/*
		**	Finally modify the threat by the distance the unit is away.
		*/
		threat = std::max(threat/ratio, 1);
	}
	return(threat);
}


/***********************************************************************************************
 * FootClass::Death_Announcement -- Announces the death of a unit.                             *
 *                                                                                             *
 *    This routine is called when a unit (infantry, vehicle, or aircraft) is destroyed.        *
 *                                                                                             *
 * INPUT:   source   -- The perpetrator of this death.                                         *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/01/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
void FootClass::Death_Announcement(TechnoClass const * ) const
{
	// A UnitLost.Suppress warhead kills without the announcement (Ares).
	if (DamageWarhead != NULL && DamageWarhead->IsUnitLostSuppress) {
		if (AutoTest_Active()) {
			DebugString("AUTOTEST unitlost %s suppressed\n", TClass->Name());
		}
		return;
	}
	if (House->Is_Player_Control() && !TClass->IsInsignificant && !TClass->IsSpawned) {
		if (Submit_Radar_Event(RADAREVENT_UNIT_LOST, Get_Coord().As_Cell())) {
			if (!TClass->IsEvaLostSet) {
				Speak(VOX_UNIT_LOST);
			} else if (!TClass->IsDontScore && !ObjectKeyRules::Names_Nothing(TClass->EvaLost) && !TClass->EvaLost.empty()) {
				Speak_Eva(TClass->EvaLost.c_str());
			}
		}
	}
}


/***********************************************************************************************
 * FootClass::Greatest_Threat -- Fetches the greatest threat to this object.                   *
 *                                                                                             *
 *    This routine will return with the greatest threat (best target) for this object. For     *
 *    movable ground object, they won't automatically return ANY target if this object is      *
 *    cloaked. Otherwise, cloaking is relatively useless.                                      *
 *                                                                                             *
 * INPUT:   method   -- The request method (bit flags) to use when scanning for a target.      *
 *                                                                                             *
 * OUTPUT:  Returns with the best target to attack. If there is no target that qualifies, then *
 *          TARGET_NONE is returned.                                                           *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/08/1995 JLB : Created.                                                                 *
 *   07/10/1996 JLB : Handles scan range limitation.                                           *
 *=============================================================================================*/
AbstractClass * FootClass::Greatest_Threat(ThreatType method, Coord const & coord, bool onlyenemy) const
{
	PerfScope threat_scope(PERF_FRAME_THREAT);
	/*
	**	If the scan is forced to be limited, then limit the scan now.
	*/
	if (IsScanLimited) {
		method = ThreatType(method & ~THREAT_AREA);
		method = ThreatType(method | THREAT_RANGE);
	}

	/*
	**	Perform the search for the target. A scan that names no kind finds nothing here; the
	**	UnitClass and InfantryClass overrides add their weapons' kinds before this point.
	*/
	AbstractClass * target = BASECLASS::Greatest_Threat(method, coord, onlyenemy);

	/*
	**	If no target could be located and this object is under scan range
	**	restrictions, then this restriction must be lifted now.
	*/
	if (IsScanLimited && target == NULL) {
		const_cast<FootClass*>(this)->IsScanLimited = false;
	}

	/*
	**	Return with final target found.
	*/
	return(target);
}


/***********************************************************************************************
 * FootClass::Detach -- Detaches a target from tracking systems.                               *
 *                                                                                             *
 *    This routine will detach the specified target from the tracking systems of this object.  *
 *    It will be removed from the navigation computer and any queued mission record.           *
 *                                                                                             *
 * INPUT:   target   -- The target to be removed from this object.                             *
 *                                                                                             *
 *          all      -- Is the unit really about to be eliminated? If this is true then even   *
 *                      friendly contact (i.e., radio) must be eliminated.                     *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/18/1995 JLB : Created.                                                                 *
 *   07/24/1996 JLB : Removes target from NavQueue list.                                       *
 *=============================================================================================*/
void FootClass::Detach(AbstractClass const * target, bool all)
{
	int index;

	BASECLASS::Detach(target, all);

	if (Team == target) {
		Team = NULL;
	}

	if (Member == target && all) {
		if (target != NULL) {
			Set_Ref(this, Member, Member->Member);
		}
	}

	if (ArchiveTarget == target) {
		ArchiveTarget = NULL;
	}

	// An attack-move at an object that dies or cloaks goes on to the cell the object stood on (FootClass::PointerExpired, 0x4D9960).
	if (MegaTarget == target) {
		Set_Ref(this, MegaDestination, target != NULL && !ObjectTeardown::Is_Active() ? (AbstractClass *)&Map[target->Center_Coord()] : NULL);
		Set_Ref(this, MegaTarget, NULL);
	}
	if (MegaDestination == target) {
		Set_Ref(this, MegaDestination, (AbstractClass *)NULL);
	}

	if (SuspendedNavCom == target) {
		Set_Ref(this, SuspendedNavCom, NULL);
	}

	/*
	**	If the navigation computer is assigned to the target, then the navigation
	**	computer must be cleared.
	*/
	if (NavCom == target) {
		CellClass * cptr;
		if (all || !target->Is_Techno() || (cptr = &Map[target->Center_Coord()], !cptr->Is_Sensed(House))) {
			Set_Ref(this, NavCom, NULL);
		}
		//Restore_Mission();
	}

	/*
	**	Remove the target from the NavQueue list as well.
	*/
	for (index = 0; index < NavQueue.Count(); index++) {
		if (NavQueue[index] == target) {
			Referrer_Removed(this, NavQueue[index]);
			NavQueue.Delete_Index(index);
			index--;
		}
	}

	for (index = 0; index < RouteQueue.Count(); index++) {
		if (RouteQueue[index] == target) {
			Referrer_Removed(this, RouteQueue[index]);
			RouteQueue.Delete_Index(index);
			index--;
		}
	}
}


/***********************************************************************************************
 * FootClass::Offload_Tiberium_Bail -- Fetches the Tiberium to offload per step.               *
 *                                                                                             *
 *    This routine is called when a packet/package/bail of Tiberium needs to be offloaded      *
 *    from the object. This function is overridden for those objects that can contain          *
 *    Tiberium.                                                                                *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns with the number of credits offloaded from the object.                      *
 *                                                                                             *
 * WARNINGS:   This routine must be called multiple times in order to completely offload the   *
 *             Tiberium. When this routine return 0, all Tiberium has been offloaded.          *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/19/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
int FootClass::Offload_Tiberium_Bail(void)
{
	return(0);
}


/***********************************************************************************************
 * FootClass::Can_Enter_Cell -- Checks to see if the object can enter cell specified.          *
 *                                                                                             *
 *    This routine examines the specified cell to see if the object can enter it. This         *
 *    function is to be overridden for objects that could have the possibility of not being    *
 *    allowed to enter the cell. Typical objects at the FootClass level always return          *
 *    MOVE_OK.                                                                                 *
 *                                                                                             *
 * INPUT:   cell     -- The cell to examine.                                                   *
 *                                                                                             *
 *          facing   -- The direction that this cell might be entered from.                    *
 *                                                                                             *
 * OUTPUT:  Returns with the move check result type. This will be MOVE_OK if there is not      *
 *          blockage. There are various other values that represent other blockage types.      *
 *          The value returned will indicated the most severe reason why entry into the cell   *
 *          is blocked.                                                                        *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/19/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
MoveType FootClass::Can_Enter_Cell(CellClass const * cell, FacingType, int cell_height, CellClass const *, bool use_locomotor_enter_check) const
{
	if (Locomotion != NULL && use_locomotor_enter_check) {
		Cell cellnum = cell->CellID;
		return(Locomotion->Can_Enter_Cell(cellnum));
	}
	return(MOVE_OK);
}


/// <summary>
/// Determines if this object can step between two adjacent cells.
/// This routine is used by the Can_Enter_Cell logic to police elevation changes. The step is
/// refused unless the two cells are level, joined by a ramp, or joined by a bridge that this
/// object is permitted to travel over or under.
/// </summary>
/// <param name="current_cell">The cell being stepped out of.</param>
/// <param name="facing">The direction of travel, or FACING_NONE to merely resolve the
/// height.</param>
/// <param name="cell_height">The elevation to travel at. This is filled in with the bridge deck
/// height when the cell turns out to be spanned by one.</param>
/// <param name="onto_bridge">Set to true when the step climbs onto a bridge deck.</param>
/// <param name="adjacent_cell">The cell being stepped into, or NULL to derive it from the
/// facing.</param>
/// <returns>Returns with MOVE_OK if the step is legal, or MOVE_NO if the elevation change
/// forbids it.</returns>
MoveType FootClass::Can_Reach(CellClass const * current_cell, FacingType facing, int & cell_height, bool & onto_bridge, CellClass const * adjacent_cell) const
{
	if (adjacent_cell == NULL) {
		adjacent_cell = &Map[Adjacent_Cell(current_cell->CellID, Facing_Sub(facing, FACING_180))];
	}

	if (facing != FACING_NONE) {
		if (adjacent_cell == NULL || current_cell == NULL) {
			return(MOVE_OK);
		}

		if (!current_cell->Can_Step_Into(adjacent_cell, cell_height, onto_bridge)) {
			return(MOVE_NO);
		}
	} else {
		if (cell_height == -1 && current_cell->IsUnderBridge) {
			cell_height = current_cell->Height + BRIDGE_CELL_HEIGHT;
		}
	}
	return(MOVE_OK);
}


/***********************************************************************************************
 * FootClass::Can_Demolish -- Checks to see if this object can be sold back.                   *
 *                                                                                             *
 *    This routine determines if it is legal to sell the object back. A foot class object can  *
 *    only be sold back if it is sitting on a repair bay.                                      *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Was the object successfully sold back?                                             *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   08/13/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
bool FootClass::Can_Demolish(void) const
{
	switch ((RTTIType)RTTI) {
		case RTTI_UNIT:
		case RTTI_AIRCRAFT:
			if (In_Radio_Contact() &&
				Contact_With_Whom()->RTTI == RTTI_BUILDING &&
				((BuildingClass *)Contact_With_Whom())->Class->IsUnitSell &&
				Distance(Contact_With_Whom()->Center_Coord()) < CELL_LEPTON / 2 &&
				!(TClass->UnsellableAtDock < 0 ? Rule->IsUnitsUnsellable : TClass->UnsellableAtDock != 0)) {

				return(true);
			}
			break;

		default:
			break;
	}
	return(BASECLASS::Can_Demolish());
}


/***********************************************************************************************
 * FootClass::Sell_Back -- Causes this object to be sold back.                                 *
 *                                                                                             *
 *    When an object is sold back, a certain amount of money is refunded to the owner and then *
 *    the object is removed from the game system.                                              *
 *                                                                                             *
 * INPUT:   control  -- The action to perform. The only supported action is "1", which means   *
 *                      to sell back.                                                          *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   08/13/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
void FootClass::Sell_Back(int control)
{
	if (control != 0) {
		if (House->Is_Player_Control()) {
			Announce_Sold_Foot(*this);
		}
		int const refund = Refund_Amount();
		House->Refund_Money(refund);
		if (Rule->DisplayIncome.Shown(false)) {
			Add_Flying_Money(refund, this, House, Rule->DisplayIncome.Allowed_Houses(PhobosRules::HOUSE_ALL), Center_Coord());
		}
		Stun();
		Limbo();
		Delete_Me();
	}
}


/***********************************************************************************************
 * FootClass::Likely_Coord -- Fetches the coordinate the object will be at shortly.            *
 *                                                                                             *
 *    This routine comes in handy when determining where a travelling object will be at        *
 *    when considering the amount of time it would take for a normal unit to travel one cell.  *
 *    Using this information, an intelligent "approach target" logic can be employed.          *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns with the coordinate the object is at or soon will be.                      *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   08/13/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
Coord FootClass::Likely_Coord(void) const
{
	return(Target_Coord());
}


/***********************************************************************************************
 * FootClass::Adjust_Dest -- Adjust candidate movement cell to account for formation.          *
 *                                                                                             *
 *    This routine modify the specified cell if the unit is part of a formation. The           *
 *    adjustment will take into consideration the formation relative offset from the           *
 *    (presumed) center cell specified.                                                        *
 *                                                                                             *
 * INPUT:   cell  -- The cell to presume as the desired center point of the formation.         *
 *                                                                                             *
 * OUTPUT:  Returns with the cell that should be used as the actual destination. If this       *
 *          object is part of a formation, then the cell location will be appropriately        *
 *          adjusted.                                                                          *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   03/11/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
Cell FootClass::Adjust_Dest(Cell const & cell) const
{
	return(cell);
}


/***********************************************************************************************
 * FootClass::Handle_Navigation_List -- Processes the navigation queue.                        *
 *                                                                                             *
 *    This routine will process the navigation queue. If the queue is present and valid and    *
 *    there is currently no navigation target assigned to this object, then the first entry    *
 *    of the queue will be assigned. The remaining entries will move down. If the queue is     *
 *    to be processed as a circular list, then the first entry is appended to the end.         *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   This routine might end up assigning a movement destination.                     *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/18/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
void FootClass::Handle_Navigation_List(void)
{
	/*
	**	The navigation queue only needs to be processed if there is
	**	currently no navigation target for this object.
	*/
	if (NavCom == NULL && NavQueue.Count()) {
		AbstractClass * target = NavQueue[0];

		/*
		**	Check to see if the navigation queue even exists and
		**	has at least one valid entry. If it does, then process it by
		**	assigning the object's NavCom to the first entry on the list.
		*/
		if (target != NULL) {
			Assign_Destination(target);
			Referrer_Removed(this, NavQueue[0]);
			NavQueue.Delete_Index(0);

			/*
			**	If the navigation queue is to loop (indefinately), then append the
			**	target value from the first part to the end of the queue.
			*/
			if (IsNavQueueLoop) {
				Referrer_Added(this, target);
				NavQueue.Add(target);
			}
		}
	}
}


/***********************************************************************************************
 * FootClass::Queue_Navigation_List -- Add a target to the objects navigation list.            *
 *                                                                                             *
 *    This routine will append the destination target to the object's NavQueue list. After     *
 *    doing so, if the object is not doing anything important, then it will be started on      *
 *    that destination. This is functionally the same as Assign_Destination, but it stores     *
 *    the target to the NavQueue first.                                                        *
 *                                                                                             *
 * INPUT:   target   -- The movement target destination to append the queue.                   *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   The queue is of finite size and any queue requests that would exceed that size  *
 *             are ignored. If there are no queue entries pending and the unit is not          *
 *             otherwise occupied, then the queue target might be carried directly into the    *
 *             NavCom.                                                                         *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/18/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
void FootClass::Queue_Navigation_List(AbstractClass * target)
{
	if (target != NULL) {
		int count = NavQueue.Count();
		/*
		**	If the target is this object itself, then this indicates that the
		**	queue list is to be processed as a loop. Otherwise, just tack the
		**	navigation target to the end of the list.
		*/
		if (target == this && count > 0) {
			IsNavQueueLoop = true;
		} else {
			if (count == 0) {
				IsNavQueueLoop = false;
			}
			Referrer_Added(this, target);
			NavQueue.Add(target);
		}

		/*
		**	If this object isn't doing anything, then start acting on the
		**	navigation queue now.
		*/
		if (NavCom == NULL && Mission == MISSION_GUARD) {
			TechnoClass *tptr = Contact_With_Whom();
			if (tptr == NULL || tptr->RTTI != RTTI_BUILDING || !((BuildingClass*)tptr)->Class->IsWeaponsFactory) {
				Enter_Idle_Mode();
			}
		}
	}
}


/***********************************************************************************************
 * FootClass::Clear_Navigation_List -- Clears out the navigation queue.                        *
 *                                                                                             *
 *    This routine will clear out any values in the navigation queue. This is the preferred    *
 *    way of aborting a navigation queue for a unit. If the unit is already travelling, it     *
 *    won't be interrupted by this routine.                                                    *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   This will clear the navigation list but not the navigation computer. Thus a     *
 *             unit will still travel to its current immediate destination.                    *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/30/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
void FootClass::Clear_Navigation_List(void)
{
	Referrers_Removed(this, NavQueue);
	NavQueue.Clear();
}


/***********************************************************************************************
 * FootClass::Is_Allowed_To_Leave_Map -- Checks to see if it can leave the map and the game.   *
 *                                                                                             *
 *    This routine will determine if this object has permission to leave the map and thus      *
 *    leave the game. Typical objects with this permission are transports used to drop of      *
 *    reinforcements.                                                                          *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  bool; Does this object have permission to travel off the map edge and leave the    *
 *                game?                                                                        *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   08/05/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
bool FootClass::Is_Allowed_To_Leave_Map(void) const
{
	/*
	**	If the unit hasn't entered the map yet, then don't allow leave the game.
	*/
	if (!IsLocked) return(false);

	/*
	**	A unit that isn't marked as a loaner is a gift to the player. Such objects can never
	**	leave the map unless they are part of a team that gives it special permision.
	*/
	if (!TClass->IsTrain && !IsALoaner && Mission != MISSION_RETREAT && (Team == NULL || !Team->Is_Leaving_Map())) return(false);

	return(true);
}


/***********************************************************************************************
 * FootClass::Is_Recruitable -- Determine if this object is recruitable as a team members.     *
 *                                                                                             *
 *    This will examine this object to determine if it is suitable as a team recruit. Some     *
 *    objects are disqualified if they are otherwise premptively occupied.                     *
 *                                                                                             *
 * INPUT:   house -- Pointer to the house that is trying to recruit this object.               *
 *                                                                                             *
 * OUTPUT:  bool; Is this object suitable for recruitment by a team.                           *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/14/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
bool FootClass::Is_Recruitable(HouseClass const * house) const
{
	/*
	**	If not of the correct house presuasion, then recruitment is not allowed.
	*/
	if (house != NULL && house != House) {
		return(false);
	}

	/*
	**	If the object is not a playing member of the game, then don't consider it available.
	*/
	if (IsInLimbo) {
		return(false);
	}

	/*
	**	If it is already part of another team, then it is not available for
	**	general recruitment.
	*/
	if (Team != NULL) {
		return(false);
	}

	/*
	**	If it is currently in a mission the precludes recruitment into a team, then
	**	return with this information.
	*/
	if (!Is_Recruitable_Mission(Mission)) {
		return(false);
	}

	if (!IsTeamRecruitable) {
		return(false);
	}

	// With Phobos rules an object that TeamClass::Can_Add would refuse does not count, so the computer
	// player builds another one instead of leaving the team short.
	if (Are_Phobos_Rules() && (!IsActive || Strength <= 0 || !IsAutocreateRecruitable || IsToEnterBioReactor || IsToEnterBattleBunker || IsToGarrisonStructure
		|| DrainTarget != NULL || BunkerLinkedItem != NULL || LocomotorSource != NULL)) {
		return(false);
	}

	/*
	**	It was not disqualified for general team recruitment, so return that
	**	it is available.
	*/
	return(true);
}


/***********************************************************************************************
 * FootClass::Is_On_Priority_Mission -- Checks to see if this object should be given priority. *
 *                                                                                             *
 *    Some objects are on an important mission that must succeed. If the object is on such     *
 *    a mission, then it will be more aggressive in its movement action.                       *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  bool; Is this object on a priority mission?                                        *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/30/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
bool FootClass::Is_On_Priority_Mission(void) const
{
	if (Mission == MISSION_ENTER) return(true);
	return(false);
}


/***********************************************************************************************
 * FootClass::Mission_Retreat -- Handle reatreat from map mission for mobile objects.          *
 *                                                                                             *
 *    This will try to make this mobile object leave the map. It does this by assigning a      *
 *    movement destination that is located off the edge of the map.                            *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns with the number of game frames to delay before calling this routine        *
 *          again.                                                                             *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   10/05/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
int FootClass::Do_MISSION_RETREAT(void)
{
	enum {
		FIND_EDGE,
		TRAVELLING
	};

	switch (Status) {

		/*
		**	Find a suitable edge to travel to and then assign destination there.
		*/
		case FIND_EDGE:
			if (NavCom != NULL) {
				Status = TRAVELLING;
			} else {

				Cell cell(0,0);

				/*
				**	If this is part of a team, then pick the edge where the team as likely
				**	entered from.
				*/
				if (Team != NULL && Team->Class->Get_Origin() != CELL_NONE) {
					cell = Map.Calculated_Cell(House->Starting_Edge(), Team->Class->Get_Origin(), Center_Coord().As_Cell(), TClass->Speed);
				}

				/*
				**	If an edge hasn't been found, then try to find one that is not based on any
				**	team information.
				*/
				if (cell == CELL_NONE) {
					cell = Map.Calculated_Cell(House->Starting_Edge(), CELL_NONE, Center_Coord().As_Cell(), TClass->Speed);
				}

				// With no edge cell found this is the off-map cell, as in gamemd's FootClass::Mission_Retreat (0x4DA2C0).
				Assign_Destination(&Map[cell]);
				Status = TRAVELLING;
			}
			break;

		/*
		**	While travelling, monitor that all is proceeding according to plan.
		*/
		case TRAVELLING:
			if (NavCom == NULL) {
				Status = FIND_EDGE;
			}
			break;
	}

	return(Current_Mission_Control().Normal_Delay() + Random_Pick(0, 2));
}


/// <summary>
/// Determines the visual character of this object.
/// The locomotor gets first say, so that a submerging or burrowing locomotion can hide the
/// object. Failing that, the normal cloaking rules decide the matter.
/// </summary>
/// <param name="raw">Should the check be based on the unmodified cloak condition?</param>
/// <returns>Returns with the visual character to use when displaying this object.</returns>
VisualType FootClass::Visual_Character(bool raw, HouseClass const * house) const
{
	VisualType visual = VISUAL_NORMAL;

	if (Locomotion != NULL) {
		visual = Locomotion->Visual_Character(raw);
	}
	if (visual == VISUAL_NORMAL) {
		visual = BASECLASS::Visual_Character(raw, house);
	}

	return(visual);
}


/***********************************************************************************************
 * FootClass::AI -- Handle general movement AI.                                                *
 *                                                                                             *
 *    This basically just sees if this object is within weapon range of the target and if      *
 *    so, it will stop movement so that firing may commence. This prevents the occasional      *
 *    case of an attacker driving right up to the defender before firing.                      *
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
void FootClass::AI(void)
{
	if (AttackMoveFollowers > 0) {
		AttackMoveFollowers--;
	}

	BASECLASS::AI();

	// An EMP that ended during the paralysis left the way out of the war factory to this moment (Forget_Stopped_Order).
	if (IsActive && !IsInLimbo && ParalysisTimer == 1 && StunDuration == 0 && Is_Leaving_War_Factory()) {
		ParalysisTimer = 0;
		Forget_Stopped_Order();
	}

	if (IsPlanAdvanceDeferred && !Is_Chrono_Warping()) {
		IsPlanAdvanceDeferred = false;
		if (IsActive && !IsInLimbo) {
			Advance_Planned_Order();
		}
	}

	// An object that starts to sink plays its VoiceSinking and its SinkingSound, or the rules' (FootClass::Update, 0x4DA530).
	if (IsSinking != WasSinking) {
		WasSinking = IsSinking;
		if (IsSinking) {
			Unit_Voice_Effect(TClass->VoiceSinking, Center_Coord());
			Sound_Effect(TClass->SinkingSound != VOC_NONE ? TClass->SinkingSound : Rule->SinkingSound, Center_Coord());
		}
	}

	Update_Sensors(false);

	if (IsActive && ParasiteEatingMe != NULL && ParasiteEatingMe->ParasiteImUsing) {
		ParasiteEatingMe->ParasiteImUsing->Update();
	}

	/*
	 * As FootClass::Update (0x4DA530): every RadApplicationDelay frames an object on the ground
	 * takes the radiation of its cell, times RadLevelFactor, as damage through RadSiteWarhead.
	 */
	if (Rule->RadiationKinds.Is_Custom()) {
		if (IsActive && !IsInLimbo && !Is_Immune_To_Radiation() && !In_Air()) {
			RadSiteClass::Radiate_Foot(this);
		}
	} else if (IsActive && !IsInLimbo && Rule->RadApplicationDelay > 0 && Frame % Rule->RadApplicationDelay == 0 && !Is_Immune_To_Radiation() && !In_Air()) {
		int const level = Map[Center_Coord()].Rad_Level();
		if (level > 0 && Rule->RadSiteWarhead != NULL) {
			int damage = (int)(level * Rule->RadLevelFactor);
			Take_Damage(damage, 0, Rule->RadSiteWarhead, NULL, false, true);
		}
	}

	// Ares tiberium damage, one hit for each tiberium cell this object enters.
	if (IsTiberiumCellEntered) {
		IsTiberiumCellEntered = false;
		if (IsActive && !IsInLimbo) {
			Tiberium_Contact_Damage();
		}
	}
	if (Rule->IsTiberiumHealEnabled && IsActive && !IsInLimbo) {
		Tiberium_Heal();
	}

	/*
	 * As FootClass::Update (0x4DA530): a BalloonHover object over a cell inside the playable area
	 * joins it, even when it does not move into a new cell.
	 */
	if (IsActive && !IsLocked && TClass->IsBalloonHover && Map.In_Local_Radar(Get_Cell())) {
		IsLocked = true;
	}

	// A flier that stays aloft never runs Per_Cell_Process, so it springs the tag of the cell below it here (FootClass::Update, 0x4DA530).
	if (IsActive && !IsInLimbo && (Frame & 15) == 0 && In_Air()) {
		TagClass * const cell_tag = Map[Get_Cell()].Tag;
		if (cell_tag != NULL) {
			cell_tag->Spring(TEVENT_ENTERED_OR_OVERFLOWN, this, Get_Cell());
		}
	}

	if (IsActive) {
		IsIdle = false;

		bool stepped = false;

		// A DirectRocker-linked unit that is not Pushy runs no locomotor step (FootClass::Update, 0x4DA530).
		if (Locomotion != NULL && !IsSinking && !IsFalling && (DirectRockerLinkedUnit == NULL || TClass->IsPushy)) {
			IsLocomotorProcessing = true;
			Locomotion->Process();
			IsLocomotorProcessing = false;
			if (!IsActive) {
				return;
			}
			if (IsPiggybackEndPending) {
				IsPiggybackEndPending = false;
				IPiggyback * piggy = Piggyback_Of(Locomotion.get());
				if (piggy != NULL && piggy->Is_Piggybacking()) {
					Locomotion->Mark_All_Occupation_Bits(0);
					Locomotion = piggy->End_Piggyback();
					Assign_Mission(MISSION_ENTER);
				}
			}
			Finish_Locomotor_Replacement();
			// FootClass::Update (0x4DA530) steps the walk counter on the walk rate while the locomotor moves, and on the idle rate
			// while it stands still. A unit that stands still on a hover-attack target, and is not deployed, also steps on each
			// walk-rate frame, and a DeployToLand foot of any kind in the air steps every frame. Warp-in is taken as a chrono teleport hold.
			bool const moving = Locomotion->Is_Moving_Now();
			bool const warp_out = IsBeingWarpedOut;
			bool const warp_in = Is_Chrono_Warping();
			bool const attacked = IsAttackedByLocomotor;
			bool const busy = warp_out || warp_in || attacked;
			bool const is_unit = RTTI == RTTI_UNIT;
			bool const hover_holding = is_unit && TClass->IsHoverAttack && TarCom != NULL;
			bool const deployed = is_unit && static_cast<UnitClass const *>(this)->IsSimpleDeployed;
			bool const deploy_to_land = TClass->IsDeployToLand;
			bool const holds_still = (!moving || warp_in) && (!hover_holding || deployed);
			bool const off_walk_frame = (Frame % TClass->WalkRate) != 0 || busy;
			bool step = !holds_still && !off_walk_frame;
			if (!step) {
				step = TClass->IdleRate != 0 && !moving && (Frame % TClass->IdleRate) == 0 && !busy;
				if (!step) {
					step = deploy_to_land && HeightAGL >= 1 && !busy;
				}
			}
			// An AirRate object off the ground steps on its air rate alone, whether it moves or hovers.
			if (TClass->AirRate > 0 && (HeightAGL > 0 || In_Air())) {
				step = (Frame % TClass->AirRate) == 0 && !busy;
			}
			if (step) {
				TotalFramesWalked++;
				stepped = true;
			}
		}

		Update_Move_Sound(stepped);

		if (Try_Quick_Boarding()) {
			return;
		}

		if ((Frame & 63) == 63 && NavCom == NULL && !IsOnBridge && Get_Cell_Ptr()->Ramp == 0 && Is_On_Elevation() && HeightAGL == 0) {
			Scatter(Coord(0,0,0), true);
		}

		IPiggyback * piggy = Piggyback_Of(Locomotion.get());
		if (piggy != NULL) {
			if (piggy->Is_Ok_To_End()) {
				Locomotion = piggy->End_Piggyback();
			}
		}

		IonBlastYDrawOffset = 0;

		Enter_Object_Nearby();
	}

// FootClass::Per_Cell_Process does this function already.
#ifdef OBSOLETE
	if (IsActive) {
		if (!IsScattering && !IsTethered && !IsInLimbo && RTTI != RTTI_AIRCRAFT && TarCom != NULL && In_Range(TarCom)) {
			Assign_Destination(NULL);
		}
	}
#endif
}


// Starts, re-aims and ends the MoveSound loop. A move starts a sound when the walk counter stepped
// this frame or the locomotor reports movement, unless the object is falling, crashing, or a
// DirectRocker-linked unit that is not Pushy. A playing sound is re-aimed at the object's place on
// every update, as gamemd's FootClass::Update (0x4DA530) does through AudioController::PlayEvent
// (0x750D40). After the object stops, the sound plays on for three updates and ends on the fourth.
// gamemd's update does not test InLimbo here, so a limboed object that is still moving keeps the flag set.
void FootClass::Update_Move_Sound(bool stepped)
{
	bool const moving = stepped || (Locomotion != NULL && Locomotion->Is_Moving_Now());
	bool const may_move = !IsFalling && !IsCrashing && (DirectRockerLinkedUnit == NULL || TClass->IsPushy);

	if (moving && may_move) {
		if (!IsMoveSoundPlaying && TClass->MoveSound.Count() > 0) {
			MoveSoundHandle.Stop();
			MoveSoundHandle.Clear();
			MoveSoundVoc = (VocType)TClass->MoveSound.Pick(NonCriticalRandomNumber());
			IsMoveSoundPlaying = true;
			Start_Placed_Sound(MoveSoundVoc, Center_Coord(), &MoveSoundHandle);
		}
		MoveSoundDelay = 3;
	} else if (IsMoveSoundPlaying) {
		if (MoveSoundDelay == 0 || IsFalling || IsCrashing) {
			MoveSoundHandle.End_Looping();
			IsMoveSoundPlaying = false;
			MoveSoundDelay = 0;
			MoveSoundVoc = VOC_NONE;
		} else {
			MoveSoundDelay--;
		}
	}

	// A loop that Limbo ended has no voc, so it is not re-aimed or restarted.
	if (IsMoveSoundPlaying && MoveSoundVoc != VOC_NONE) {
		Follow_Sound(MoveSoundVoc, Center_Coord(), &MoveSoundHandle);
	}
}


/// <summary>
/// Sinks this object one frame and lays a wake every fourth frame. The caller removes the
/// object when this returns true.
/// </summary>
bool FootClass::Advance_Sinking(void)
{
	int const speed = RTTI == RTTI_UNIT ? TClass->Unit.Motion.SinkSpeed.value_or(Rule->UnitDefault.General.SinkSpeed) : 5;
	PositionCoord = Coord(PositionCoord.X, PositionCoord.Y, PositionCoord.Z - speed);
	if (HeightAGL < -400) {
		return(true);
	}

	if ((Frame & 3) == 0) {
		// The Y offset is drawn before the X offset, as gamemd does, so the synchronized sequence matches.
		int const dy = Scen->RandomNumber(-170, 170);
		int const dx = Scen->RandomNumber(-170, 170);

		// The wake sits on the ground under the object, not at its sinking height.
		Coord const wake(PositionCoord.X + dx, PositionCoord.Y + dy, PositionCoord.Z - HeightAGL);
		Spawn_Wake(wake, Wake_Of(*TClass, WAKE_SINKING));
	}
	return(false);
}


/// <summary>
/// Draws the voxel body of this object.
/// This override shifts the draw position by whatever offset the locomotor asks for, so that
/// a bobbing or lurching locomotion carries the artwork along with it.
/// </summary>
void FootClass::Draw_Voxel(VoxelDataStruct const & voxeldata, int frame, int key, VoxelIndexClass * cache, Rect const & cliprect, Point2D const & point, Matrix3D const & matrix, int brightness, ShapeFlags_Type flags) const
{
	Matrix3D mtx = matrix;
	Point2D pt = point;

	if (Locomotion != NULL) {
		pt = Point2D(Locomotion->Draw_Point()) + point;
	}

	BASECLASS::Draw_Voxel(voxeldata, frame, key, cache, cliprect, pt, mtx, brightness, flags);
}


/// <summary>
/// Fetches the depth buffer bias to render this object with.
/// The locomotor's own adjustment is combined with the fudge factor for whatever the object
/// happens to be passing -- a column, a tunnel, a cliff or a bridge -- so that it sorts in
/// front of or behind the terrain as the type data asks.
/// </summary>
/// <returns>Returns with the amount to bias this object's depth by when it is drawn.</returns>
int FootClass::Get_Z_Adjust(void) const
{
	int adjust = 0;
	if (Locomotion != NULL) {
		adjust = Locomotion->Z_Adjust();
	}

	bool const under_bridge = Is_Z_Fudge_Bridge();
	int column = TClass->ZFudgeColumn * Get_Z_Fudge_Column(under_bridge);
	int tunnel = TClass->ZFudgeTunnel * Get_Z_Fudge_Tunnel();
	int cliff = TClass->ZFudgeCliff * Get_Z_Fudge_Cliff();
	int bridge = 0;
	if (under_bridge) {
		bridge = TClass->ZFudgeBridge;
	}

	int max_fudge = std::max(column, tunnel);
	max_fudge = std::max(max_fudge, cliff);
	max_fudge = std::max(max_fudge, bridge);

	adjust += BASECLASS::Get_Z_Adjust();
	adjust += max_fudge;
	return(adjust);
}


/// <summary>
/// Fetches the depth gradient to render this object with.
/// The locomotor decides, so that a climbing or diving locomotion can lay its object into the
/// depth buffer at the appropriate slope. Objects without a locomotor stand upright.
/// </summary>
/// <returns>Returns with the Z gradient to use, which is ZGRAD_90DEG by default.</returns>
ZGradientType FootClass::Get_Z_Gradient(void) const
{
	if (Locomotion != NULL) {
		return(Locomotion->Z_Gradient());
	}
	return(ZGRAD_90DEG);
}


/// <summary>
/// Draws the ground shadow for this object's voxel body.
/// The locomotor has the final say over whether a shadow is appropriate at all -- a burrowed
/// or submerged object casts none -- and over where the shadow should be offset to.
/// </summary>
void FootClass::Draw_Voxel_Shadow(VoxelDataStruct const & voxeldata, int layer_index, int key, VoxelIndexClass * cache, Rect const & cliprect, Point2D const & point, Matrix3D const & matrix, bool force_cache, int layer_frame) const
{
	if (Locomotion != nullptr && Locomotion->Is_To_Have_Shadow() == (bool)true) {
		Point2D drawpoint = point;
		if (Locomotion != NULL) {
			drawpoint = Point2D(Locomotion->Shadow_Point()) + point;
		}
		Techno_Draw_Voxel_Shadow(voxeldata, layer_index, key, cache, cliprect, drawpoint, matrix, force_cache, layer_frame);
	}
}


/// <summary>
/// Draws the ground shadow from the voxel cache when that settles the draw.
/// This does what Draw_Voxel_Shadow does for a shadow that is cached or not wanted, and needs no matrix
/// for it; the caller builds the matrix only when this returns false.
/// </summary>
/// <returns>Returns true when the shadow is done (drawn from the cache, or none is to be drawn), false
/// when Draw_Voxel_Shadow must render it.</returns>
bool FootClass::Draw_Cached_Voxel_Shadow(VoxelDataStruct const & voxeldata, int key, VoxelIndexClass * cache, Rect const & cliprect, Point2D const & point) const
{
	if (Locomotion == nullptr || Locomotion->Is_To_Have_Shadow() != (bool)true) {
		return(true);
	}
	return(Techno_Draw_Cached_Voxel_Shadow(voxeldata, key, cache, cliprect, Point2D(Locomotion->Shadow_Point()) + point));
}


/// <summary>
/// Fetches the speed this object should be traveling at.
/// This is the type's maximum speed after the owner country's speed multiplier for the type's
/// category, the object's own speed bias, any veteran speed ability, and the object's current
/// throttle have all been taken into account. The difficulty's and the country's Groundspeed=
/// are not part of it, as in gamemd. A unit that is carrying the flag is deliberately hobbled.
/// </summary>
/// <returns>Returns with the current speed of the object.</returns>
int FootClass::Current_Speed(void)
{
	return(Speed_With(Get_Max_Speed(), Speed));
}


// The speed of this object if it had the top speed and the throttle given.
int FootClass::Speed_With(int top_speed, double throttle) const
{
	int speed = top_speed * House->Country_Speed_Multiplier(TClass) * SpeedBias * AttachedEffects.Speed_Multiplier();
	if (Has_Ability(ABILITY_FASTER)) {
		speed = VeteranRules::Multiplied(speed, Rule->VeteranSpeed);
	}
	speed *= throttle;
	if (RTTI == RTTI_UNIT && ((UnitClass *)this)->Flagged != HOUSE_NONE) {
		speed /= 2;
	}
	return(speed);
}


/// <summary>
/// Draws this object.
/// Foot objects are rendered by their derived classes, each of which knows whether it is a
/// shape or a voxel, so this override deliberately does nothing.
/// </summary>
void FootClass::Draw_It(Point2D const &, Rect const &) const
{
	// Do nothing.
}


/***********************************************************************************************
 * DriveClass::Limbo -- Prepares vehicle and then limbos it.                                   *
 *                                                                                             *
 *    This routine removes the occupation bits for the vehicle and also handles cleaning up    *
 *    any vehicle reservation bits. After this, it then proceeds with limboing the unit.       *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  bool; Was the vehicle limboed?                                                     *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   12/22/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
bool FootClass::Limbo(void)
{
	Update_Sensors(true);

	// As gamemd's FootClass::Limbo (0x4DB260) does, this ends the loop and leaves IsMoveSoundPlaying alone.
	// Clearing the voc stops the per-update follow from restarting the ended loop.
	MoveSoundHandle.Stop();
	MoveSoundHandle.Clear();
	MoveSoundVoc = VOC_NONE;

	if (!IsInLimbo) {
		Cell cell = LastAdjacencyCell;
		for (FacingType face = FACING_FIRST; face < FACING_COUNT; face++) {
			Cell newcell = Adjacent_Cell(cell, face);
			CellClass * cptr = &Map[newcell];
			cptr->AdjacentObjectCount--;
		}
		Stop_Driver();
		if (Locomotion != NULL) {
			Locomotion->Mark_All_Occupation_Bits(0);
		}
	}
	return(BASECLASS::Limbo());
}


/// <summary>
/// Lists the members every moving object carries.
/// </summary>
/// <param name="stream">The stream carrying the members.</param>
void FootClass::Serialize(SaveStreamClass & stream)
{
	BASECLASS::Serialize(stream);

	stream.Serialize(CurrentPath);
	stream.Serialize(WaypointOffsetCell);
	stream.Serialize(WaypointTargetCell);
	stream.Serialize(ThreatAvoidanceCoefficient);
	stream.Serialize(TotalFramesWalked);
	stream.Serialize(LastPathingCell);
	stream.Serialize(LastAdjacencyCell);
	stream.Serialize(LastTubeCoord);
	stream.Serialize(Speed);
	stream.Serialize(SpeedBias);
	stream.Serialize(RouteQueue);
	stream.Serialize(NavCom);
	stream.Serialize(SuspendedNavCom);
	stream.Serialize(NavQueue);
	stream.Serialize(Team);
	stream.Serialize(Member);
	stream.Serialize(PatrolCell);
	stream.Serialize(Path);
	stream.Serialize(PathDelay);
	stream.Serialize(TryTryAgain);
	stream.Serialize(BaseAttackTimer);
	stream.Serialize(BlockagePathDelay);
	stream.Serialize(ParalysisTimer);
	stream.Serialize(WasSinking);
	stream.Serialize(IsTiberiumCellEntered);
	stream.Serialize(ChronoArrivalHold);
	stream.Serialize(AttackMoveFollowers);
	stream.Serialize(MegaMission);
	stream.Serialize(MegaTarget);
	stream.Serialize(MegaDestination);
	stream.Serialize(IsAttackMoveTargetTaken);

	/*
	 * The locomotor is a sub-object rather than a member, so it travels as a record of
	 * its own.
	 */
	if (stream.Is_Saving()) {
		Save_Object(stream, Locomotion.get());
	} else {
		Locomotion = Load_Locomotor(stream);
	}

	stream.Serialize(HeadToCoord);
	stream.Serialize(CurrentTube);
	stream.Serialize(CurrentTubeDir);
	stream.Serialize(NextWaypoint);
	stream.Serialize(IsToScatter);
	stream.Serialize(IsScanLimited);
	stream.Serialize(IsInitiated);
	stream.Serialize(IsNewNavCom);
	stream.Serialize(IsPlanningToLook);
	stream.Serialize(SightTimer);
	stream.Serialize(IsDeploying);
	stream.Serialize(SensorCell);
	stream.Serialize(SensorHouse);
	stream.Serialize(IsFiring);
	stream.Serialize(IsRotating);
	stream.Serialize(IsUnloading);
	stream.Serialize(IsNavQueueLoop);
	stream.Serialize(IsScattering);
	stream.Serialize(IsIdle);
	stream.Serialize(IonBlastYDrawOffset);
	stream.Serialize(IsCrushing);
	stream.Serialize(IsOccupyingCell);
	stream.Serialize(IsToPathAroundBlockage);
	stream.Serialize(IsDroppedFromTeam);
	stream.Serialize(IsToEnterBioReactor);
	stream.Serialize(IsToEnterBattleBunker);
	stream.Serialize(IsToGarrisonStructure);
	stream.Serialize(PlannedOrders);
	stream.Serialize(PlannedLeg);
	stream.Serialize(IsPlanRunning);
	stream.Serialize(IsPlanAdvanceDeferred);
	stream.Serialize(PlannedRunningOrder);
	stream.Serialize(HasPlannedRunningOrder);
	stream.Serialize(PlannedLoopLead);
	stream.Serialize(IsPlannedRunningInLoop);
	if (stream.Revision() >= COMPUTER_AI_REVISION) {
		stream.Serialize(PlannedCommittedLead);
	}
	// IsAdvancingPlan -- set and cleared inside Advance_Planned_Order, so it is false whenever a save is made.
	// IsLocomotorProcessing -- true only while the locomotor's Process runs.
	// IsPiggybackEndPending -- set and consumed within one Process call.
	// IsLocomotorReplacePending -- as well.
	// MoveSoundHandle -- sound state; a loaded object starts its move sound again.
	// IsMoveSoundPlaying
	// MoveSoundDelay
	// MoveSoundVoc
	// SensorRadius -- rebuilt by Restore_Sensor_Radii once the types are resolved.
}


/// <summary>
/// Fetches the display layer this object belongs in.
/// The locomotor makes this decision, since it is the part that knows whether the object is
/// currently on the ground, in the air, or under it.
/// </summary>
/// <returns>Returns with the layer this object should be rendered in.</returns>
LayerType FootClass::In_Which_Layer(void) const
{
	return(Locomotion->In_Which_Layer());
}


/// <summary>
/// Sets this object's location on the map.
/// This routine will lift the object off the map before moving it and set it back down
/// afterward, so that the cells it is recorded as occupying stay correct.
/// </summary>
void FootClass::Set_Coord(Coord const & coord)
{
	if (IsDown) {
		Mark(MARK_UP);
		BASECLASS::Set_Coord(coord);
		Mark(MARK_DOWN);
	} else {
		BASECLASS::Set_Coord(coord);
	}
}


/// <summary>
/// Attaches a drop pod locomotor to this object.
/// This routine piggybacks a ballistic locomotor onto whatever the object was using, so
/// that it can be dropped from orbit. The original locomotor takes over again once the
/// descent is finished.
/// </summary>
void FootClass::Link_DropPod(void)
{
	std::unique_ptr<ILocomotion> locomotion = std::move(Locomotion);
	std::unique_ptr<ILocomotion> ballistic = Create_Locomotor(ClassID_BallisticLocomotion);
	ballistic->Link_To_Object(this);
	IPiggyback * piggy = Piggyback_Of(ballistic.get());
	piggy->Begin_Piggyback(locomotion);
	Locomotion = std::move(ballistic);

}


/// <summary>
/// Handles an idle object that may be sitting on a repair dock.
/// This routine is called when the object has run out of orders. It drops the object into
/// its idle mode, but withholds the automatic advance to the next waypoint when the object
/// is deliberately entering a building that can repair it.
/// </summary>
/// <returns>bool; Did the object pick up further orders instead of falling idle?</returns>
bool FootClass::Is_Docked_For_Repair(void)
{
	if (NavCom == NULL && TarCom == NULL) {
		TechnoClass * whom = Contact_With_Whom();
		BuildingClass * bptr = NULL;
		if (whom != NULL && whom->RTTI == RTTI_BUILDING) {
			bptr = (BuildingClass *)whom;
		}
		bool going_to_repair = (CurrentMission == MISSION_ENTER && bptr != NULL && bptr->Class->IsCanUnitRepair);
		return(Enter_Idle_Mode(false, going_to_repair == false));
	}
	return(false);
}


/// <summary>
/// Stops whatever animation goes with this object's movement.
/// Derived classes override this routine to halt their walking or turning artwork when the
/// object comes to rest. At this level there is nothing to stop.
/// </summary>
void FootClass::Stop_Movement_Animation(void)
{
	//nothing
}


/// <summary>
/// Can this object reach where the other object is headed?
/// This routine is a convenience for the zone test. It compares against the other object's
/// destination rather than where it happens to be standing at this instant.
/// </summary>
/// <returns>bool; Are the two in the same movement zone?</returns>
bool FootClass::Is_In_Same_Zone_As(ObjectClass const * object) const
{
	return(Is_In_Same_Zone(object->Destination_Coord().As_Cell()));
}


/// <summary>
/// Adds this object's movement state to the consistency check.
/// This routine is used by the network code to prove that every machine agrees about where
/// this object is going and what it is doing on the way.
/// </summary>
void FootClass::Compute_CRC(CRCEngine & crc) const
{
	BASECLASS::Compute_CRC(crc);
	crc(ThreatAvoidanceCoefficient);
	crc(LastPathingCell.Gamemd_Length());
	crc(LastTubeCoord.Gamemd_Length());
	crc(Speed);
	crc(SpeedBias);
	if (NavCom != NULL) crc(NavCom->Fetch_ID());
	if (SuspendedNavCom != NULL) crc(SuspendedNavCom->Fetch_ID());
	if (Team != NULL) crc(Team->Fetch_ID());
	if (Member != NULL) crc(Member->Fetch_ID());
	crc((int)PathDelay);
	crc(TryTryAgain);
	crc((int)BaseAttackTimer);
	crc(HeadToCoord.Gamemd_Length());
	crc(CurrentTube);
	crc(CurrentTubeDir);
	crc(IsScanLimited);
	crc(IsInitiated);
	crc(IsNewNavCom);
	crc(IsPlanningToLook);
	crc((int)SightTimer);
	crc(IsDeploying);
	crc(IsFiring);
	crc(IsRotating);
	crc(IsUnloading);
	crc(IsNavQueueLoop);
	crc(IsScattering);
	crc(IsIdle);
	crc(IonBlastYDrawOffset);
	crc(ChronoArrivalHold);
}


/// <summary>
/// Can this object cloak itself again?
/// Some objects are forbidden from cloaking while they are still under way, so they must
/// come to a halt before they can disappear.
/// </summary>
/// <returns>bool; Is the object allowed to recloak?</returns>
bool FootClass::Is_Allowed_To_Recloak(void) const
{
	if (BASECLASS::Is_Allowed_To_Recloak()) {
		if (!TClass->IsCloakStop || !Locomotion->Is_Moving_Now()) {
			return(true);
		}
	}
	return(false);
}


/// <summary>
/// Fetches the location this object is traveling toward.
/// An object making its way through a tunnel reports the tunnel exit, since that is where
/// it will surface. An object with nowhere to be reports its own center.
/// </summary>
/// <returns>Returns with the coordinate being headed for.</returns>
Coord FootClass::Destination_Coord(void) const
{
	if (CurrentTube >= TUBE_FIRST) {
		Cell exit = Tubes[CurrentTube]->Exit;
		return(exit.As_Coord());
	} else {
		Coord tmp = Locomotion->Head_To_Coord();
		Coord head_to = tmp;
		if (head_to != COORD_NONE) {
			return(head_to);
		}
		return(Center_Coord());
	}
}


/// <summary>
/// Handles this object changing hands.
/// This routine remembers where the object was standing at the moment it was captured, so
/// that its adjacency tracking remains valid under the new owner.
/// </summary>
/// <returns>bool; Was the object captured?</returns>
bool FootClass::Captured(HouseClass * newowner)
{
	if (BASECLASS::Captured(newowner)) {
		if (!In_Air()) {
			LastAdjacencyCell = PositionCell;
		}
		return(true);
	}
	return(false);
}


/// <summary>
/// Gives this foot object to another house as FootClass::SetOwningHouse (0x4DBED0) does. The
/// object leaves its team when the new owner is the human player, and it remembers the cell it
/// stands on for adjacency unless it is in the air.
/// </summary>
/// <param name="newowner">The house that takes the object.</param>
/// <param name="announce">Is the change announced? Passed on to the base class.</param>
/// <returns>bool; Was the object given over? False when the house already owns it.</returns>
bool FootClass::Set_Owning_House(HouseClass * newowner, bool announce)
{
	if (!BASECLASS::Set_Owning_House(newowner, announce)) {
		return(false);
	}
	if (newowner->Is_Human_Player()) {
		Remove_From_Team(false);
	}
	if (!In_Air()) {
		LastAdjacencyCell = PositionCell;
	}
	return(true);
}


/// <summary>
/// Is this object considered slow?
/// Slow is meant in the slow-witted sense. A team that has IsGuardSlower set will tweak
/// itself to better guard the members that answer true -- typically the unarmed, the
/// unpromotable, and anything that would rather deploy than fight.
/// </summary>
/// <returns>bool; Is the object considered slow?</returns>
bool FootClass::Is_Considered_Slow(void)
{
	/*
	 * Slow is used in slow-witted sense here.
	 * When a unit that is considered "slow" is part of a team which has IsGuardSlower set,
	 * the team gets tweaked to better guard this unit.
	 */

	if (Get_Class_Weapon_Data(0) == NULL) {
		return(true);
	}
	if (TClass->Level == -1) {
		return(true);
	}
	if (TClass->DeploysInto != NULL) {
		return(true);
	}
	return(false);
}


/// <summary>
/// Handles this object being unable to make any progress.
/// This routine gives a hunting object the chance to forget its orders and look for
/// something else to do, rather than grinding away against whatever is in its path.
/// </summary>
void FootClass::On_Movement_Blocked(void)
{
	if (Mission == MISSION_HUNT) {
		Assign_Target(NULL);
		Assign_Destination(NULL);
	}
}


/// <summary>
/// Draws the lines that show this object's current orders: the firing point to the target,
/// the object to the far end of its route, and on through every queued destination. They
/// appear for a short while after an order, while the queue-move key is held, or always
/// when UI.INI asks for that.
/// </summary>
void FootClass::Draw_Action_Line(void) const
{
	if (!TarCom && !NavCom) {
		return;
	}

	bool queueing = Keyboard->Down(Options.KeyQueueMove1) || Keyboard->Down(Options.KeyQueueMove2);
	if (!UIControls.IsAlwaysShowActionLines && ActionLineTimer.Value() <= 0 && !queueing) {
		return;
	}

	if (TarCom != NULL) {
		Draw_Action_Line_Segment(*CompositeSurface, Turret_Coord(), Predict_Target_Coord(), UIControls.Target_Line_Style(), 3, 4, 64);
	}

	if (NavCom != NULL) {
		AbstractClass * destination = RouteQueue.Count() ? RouteQueue[RouteQueue.Count() - 1] : NavCom;
		Coord end_coord = Action_Line_Coord(destination);
		Draw_Action_Line_Segment(*CompositeSurface, PositionCoord, end_coord, UIControls.Movement_Line_Style(), 3, 4, 128);

		if (UIControls.IsShowNavComQueueLines) {
			Draw_Navigation_Queue_Lines(end_coord);
		}
	}
}


/// <summary>
/// Draws one line for this object's order, whatever the action line settings say: the line from its
/// turret to its target, or when it has none, the line to the last queued destination, or to its
/// destination when none is queued (FootClass action line, 0x4DC340).
/// </summary>
void FootClass::Draw_Order_Line(Surface & surface) const
{
	if (TarCom != NULL) {
		Draw_Action_Line_Segment(surface, Turret_Coord(), Predict_Target_Coord(), UIControls.Target_Line_Style(), 3, 4, 64);
	} else if (NavCom != NULL || NavQueue.Count() > 0) {
		AbstractClass const * destination = NavQueue.Count() > 0 ? NavQueue[NavQueue.Count() - 1] : NavCom;
		Draw_Action_Line_Segment(surface, PositionCoord, Action_Line_Coord(destination), UIControls.Movement_Line_Style(), 3, 4, 128);
	}
}


/// <summary>
/// Draws the queued destinations as a chain of lines that starts at the coordinate given.
/// </summary>
void FootClass::Draw_Navigation_Queue_Lines(Coord const & from) const
{
	Coord start_coord = from;
	for (int index = 0; index < NavQueue.Count(); index++) {
		AbstractClass * target = NavQueue[index];
		if (target != NULL) {
			Coord end_coord = Action_Line_Coord(target);
			Draw_Action_Line_Segment(*CompositeSurface, start_coord, end_coord, UIControls.Navigation_Queue_Line_Style(), 3, 4, 128);
			start_coord = end_coord;
		}
	}
}


/// <summary>
/// Fetches how strongly this object should steer around danger.
/// This routine is used by the path finder when weighting the threat of the regions it
/// passes through. A team that has been told to avoid threats forces its members to the
/// maximum avoidance.
/// </summary>
/// <returns>Returns with the avoidance coefficient, where zero ignores threats entirely.</returns>
double FootClass::Threat_Avoidance_Value(void) const
{
	if (Team != NULL && Team->Class->AvoidThreats) {
		return(1.0);
	}
	return(ThreatAvoidanceCoefficient);
}


/// <summary>
/// Should this object be quietly removed once it wanders off the map?
/// This routine is consulted as objects reach the edge of the world. A team member only
/// qualifies once its team is actually leaving, and a train is spared while its destination
/// is still within the local view.
/// </summary>
/// <returns>bool; Should the object be deleted?</returns>
bool FootClass::Should_Delete_Off_Map(void)
{
	if (!IsLocked) {
		return(false);
	}
	if (Team != NULL && !Team->Is_Leaving_Map()) {
		return(false);
	}
	if (TClass->IsTrain && NavCom != NULL && Map.In_Local_Radar(NavCom->Center_Coord())) {
		return(false);
	}
	return(true);
}


/// <summary>
/// Assigns this object to one of the player's waypoint paths.
/// This routine is used when a recorded path is handed to the object, and also to clear
/// that assignment again.
/// </summary>
/// <param name="path">The path to follow, or PATH_NONE to clear the assignment.</param>
/// <param name="index">The waypoint within the path to head for first.</param>
void FootClass::Set_Waypoint_Path(PathType path, char index)
{
	if (path != PATH_NONE) {
		CurrentPath = path;
		NextWaypoint = index;
		WaypointClass *wpc = PlayerPtr->Paths[path]->Get_Waypoint(index);
		WaypointTargetCell = wpc->Location.As_Cell();
	} else {
		CurrentPath = PATH_NONE;
		NextWaypoint = 0;
		WaypointTargetCell = Cell(0,0);
	}
	WaypointOffsetCell = Cell(0,0);
}


/// <summary>
/// Carries out the order recorded at a waypoint.
/// This routine performs the same click the player would have performed on the waypoint's
/// cell, shifting the order to a nearby reachable cell when the waypoint itself is occupied
/// or cannot be walked to directly. A waypoint that cannot be acted upon at all abandons
/// the path.
/// </summary>
/// <param name="waypoint">The waypoint to act upon. A NULL waypoint abandons the path.</param>
void FootClass::Execute_Waypoint_Path(WaypointClass * waypoint)
{
	bool action_succeeded = false;

	if (IsOnPatrol) {
		IsOnWaypointPatrol = true;
	}

	if (waypoint != NULL) {
		PlayerPtr->Fetch_Waypoint_Data(waypoint, CurrentPath, NextWaypoint);

		Coord waypoint_coord = waypoint->Location;
		ObjectClass * occupying_object = Map[waypoint_coord].Cell_Occupier();
		TechnoClass * occupying_techno = Dynamic_Cast<TechnoClass *>(occupying_object);

		WaypointTargetCell = waypoint_coord;

		bool was_voice_allowed = AllowVoice;
		AllowVoice = false;

		Cell waypoint_cell = waypoint_coord;

		ActionType waypoint_action = ACTION_NONE;
		Cell waypoint_offset;
		Cell adjusted_waypoint;
		CellClass * adjusted_cell = NULL;
		CellClass * waypoint_map_cell = NULL;
		ActionType adjusted_action = ACTION_NONE;
		int waypoint_zone = -1;
		int adjusted_zone = -1;
		int destination_zone = -1;
		MoveType entry_result = MOVE_OK;
		int walk_distance_limit = 0;
		bool is_direct_waypoint = true;
		bool should_click_occupier = false;

		if (occupying_techno != NULL) {
			BuildingClass * building;
			bool needs_repair;
			bool needs_reload;
			bool is_allied_building;

			ActionType occupier_action = What_Action(occupying_object, true);

			if (PlayerPtr->Is_Ally(occupying_techno->House)) {
				if (occupying_techno->RTTI == RTTI_BUILDING) {
					building = (BuildingClass *)occupying_techno;

					needs_repair = (building->Class->IsCanUnitRepair &&
						Strength < (int)TClass->MaxStrength &&
						RTTI != RTTI_INFANTRY);

					needs_reload = (building->Class->IsCanUnitReload &&
						Ammo < TClass->MaxAmmo &&
						Ammo != -1);

					is_allied_building = building->House->Is_Ally(PlayerPtr);

					if ((needs_repair || needs_reload) &&
						is_allied_building &&
						occupier_action != ACTION_SELECT &&
						occupier_action != ACTION_TOGGLE_SELECT) {
						should_click_occupier = true;
					}
				}
			} else if (occupier_action != ACTION_TOGGLE_SELECT &&
					   occupier_action != ACTION_SELECT &&
					   occupier_action != ACTION_MOVE &&
					   occupier_action != ACTION_NOMOVE) {
				should_click_occupier = true;
			}

			if (!should_click_occupier) {
				/*
				 * The waypoint cell is occupied but the occupier wasn't clicked on.
				 * Try to shift the waypoint to a reachable nearby cell, then carry
				 * on with the normal waypoint processing.
				 */
				Cell nearby_cell = Map.Nearby_Location(
					waypoint_cell,
					TClass->Speed,
					Map.Get_Cell_Zone(waypoint_cell, TClass->MZone, Map[waypoint_cell].IsUnderBridge),
					TClass->MZone,
					false,
					Point2D(1, 1),
					false,
					true,
					false,
					true,
					Cell(0, 0));

				if (nearby_cell != CELL_NONE) {
					WaypointOffsetCell = nearby_cell - waypoint_cell;
					is_direct_waypoint = false;
				}
			}
		}

		if (should_click_occupier) {
			ActionType click_action = What_Action(occupying_object, true);
			action_succeeded = Active_Click_With(click_action, occupying_object, true);
			WaypointOffsetCell = Cell(0, 0);
		} else {

			waypoint_action = What_Action(waypoint_cell, false, true);
			waypoint_offset = WaypointOffsetCell;
			adjusted_waypoint = waypoint_cell + waypoint_offset;
			adjusted_cell = &Map[adjusted_waypoint];
			waypoint_map_cell = &Map[waypoint_cell];
			adjusted_action = What_Action(adjusted_waypoint, false, true);

			waypoint_zone = Map.Get_Cell_Zone(waypoint_cell, TClass->MZone, waypoint_map_cell->IsUnderBridge);
			adjusted_zone = Map.Get_Cell_Zone(adjusted_waypoint, TClass->MZone, adjusted_cell->IsUnderBridge);
			destination_zone = Map.Get_Cell_Zone(Destination_Coord().As_Cell(), TClass->MZone, Is_Moving_Onto_Bridge());
			entry_result = Can_Enter_Cell(adjusted_cell, FACING_NONE,
				adjusted_cell->Height + (BRIDGE_CELL_HEIGHT * adjusted_cell->IsUnderBridge), 0, true);

			walk_distance_limit = std::max(abs((int)waypoint_offset.X), abs((int)waypoint_offset.Y));
			walk_distance_limit = std::min(5, walk_distance_limit + 3);

			if (waypoint_action != adjusted_action && is_direct_waypoint ||
				entry_result != MOVE_OK ||
				adjusted_zone != waypoint_zone ||
				destination_zone != adjusted_zone ||
				is_direct_waypoint && Search.Test_Cell_Walk(adjusted_waypoint, waypoint_cell, this,
					adjusted_cell->IsUnderBridge, waypoint_map_cell->IsUnderBridge, MZONE_NONE) > walk_distance_limit) {
				action_succeeded = Active_Click_With(waypoint_action, waypoint_cell, true);
				WaypointOffsetCell = Cell(0, 0);
			} else {
				action_succeeded = Active_Click_With(waypoint_action, adjusted_waypoint, true);
				WaypointTargetCell = adjusted_waypoint;
			}
		}

		if (was_voice_allowed) {
			AllowVoice = true;
		}
	}

	if (!action_succeeded) {
		CurrentPath = PATH_NONE;
		NextWaypoint = 0;
		WaypointOffsetCell = Cell(0, 0);
		WaypointTargetCell = Cell(0, 0);
	}

	IsOnWaypointPatrol = false;
}


/***********************************************************************************************
 * FootClass::Tiberium_Check -- Search for and head toward nearest available Tiberium patch.   *
 *                                                                                             *
 *    This routine is used to move a harvester to a place where it can load up with            *
 *    Tiberium. It will return true only if it can start harvesting. Otherwise, it sets        *
 *    the navigation computer toward the nearest Tiberium and lets the unit head there         *
 *    automatically.                                                                           *
 *                                                                                             *
 * INPUT:   center   -- Reference to the center of the radius scan.                            *
 *                                                                                             *
 *          x,y      -- Relative offset from the center cell to perform the check upon.        *
 *                                                                                             *
 * OUTPUT:  bool; Is it located directly over a Tiberium patch?                                *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/18/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
bool FootClass::Tiberium_Check(Cell & center)
{
	/*
	**	If the specified offset from the origin will cause it
	**	to spill past the map edge, then abort this cell check.
	*/
	if (!Map.In_Local_Radar(center)) return(false);

	if ((Session.Type != GAME_NORMAL || (!IsOwnedByPlayer || !Map.Is_Shrouded(center.As_Coord(Map.Get_Height_GL(center)), House)))) {
		if (!Map.Is_Same_Cell_Zone(Destination_Coord().As_Cell(), center, TClass->MZone, Is_Moving_Onto_Bridge(), false, false)) return(false);
		CellClass * cptr = &Map[center];
		if (!Can_Enter_Cell(cptr) && cptr->Land_Type() == LAND_TIBERIUM) {
			return(true);
		}
	}
	return(false);
}


/***********************************************************************************************
 * FootClass::Goto_Tiberium -- Searches for and heads toward tiberium.                         *
 *                                                                                             *
 *    This routine will cause the unit to search for and head toward nearby Tiberium. When     *
 *    the Tiberium is reached, then this routine should not be called again until such time    *
 *    as additional harvesting is required. When this routine returns false, then it should    *
 *    be called again until such time as it returns true.                                      *
 *                                                                                             *
 *    gamemd's MoveToTiberium (0x4DCFE0) takes a second flag, which Mission_Harvest sets       *
 *    when the archive target was empty. It only hands the flag on to ScanForTiberium          *
 *    (0x4DD0A0), which never reads it, so the flag changes nothing and we have no parameter.  *
 *                                                                                             *
 * INPUT:   rad = size of ring to search                                                       *
 *                                                                                             *
 * OUTPUT:  Has the unit reached Tiberium and harvesting should begin?                         *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/22/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
bool FootClass::Goto_Tiberium(int rad)
{
	if (NavCom == NULL) {
		Cell newcell = Search_For_Tiberium(rad);
		if (newcell != CELL_NONE) {
			if (newcell == Center_Coord().As_Cell()) {
				return(true);
			}
			Assign_Destination(&Map[newcell]);
		}
	}
	return(false);
}


/// <summary>
/// Finds the most valuable Tiberium patch within reach.
/// This routine is used by the harvest mission to pick somewhere to go. Every harvester, whatever
/// its house, takes the richest cell of the nearest ring that has any, as gamemd (0x4dd0a0) does.
/// </summary>
/// <param name="rad">The limit of the search, expressed in cells from this object.</param>
/// <returns>Returns with the cell of the Tiberium found. Otherwise, CELL_NONE is
/// returned.</returns>
Cell FootClass::Search_For_Tiberium(int rad)
{
	Cell bestcell = CELL_NONE;

	Cell center = Center_Coord().As_Cell();
	if (Map[center].Land_Type() == LAND_TIBERIUM) {
		return(center);
	} else {

		/*
		**	Perform a ring search outward from the center.
		*/
		Cell cell(0,0);
		int bestvalue = -1;
		for (int radius = 1; radius < rad; radius++) {
			for (int x = -radius; x <= radius; x++) {
				cell = center + Cell(x, -radius);
				if (Tiberium_Check(cell)) {
					int value = Map[cell].Tiberium_Value();
					if (value > bestvalue) {
						bestvalue = value;
						bestcell = cell;
					}
				}

				cell = center + Cell(x, +radius);
				if (Tiberium_Check(cell)) {
					int value = Map[cell].Tiberium_Value();
					if (value > bestvalue) {
						bestvalue = value;
						bestcell = cell;
					}
				}

				cell = center + Cell(-radius, x);
				if (Tiberium_Check(cell)) {
					int value = Map[cell].Tiberium_Value();
					if (value > bestvalue) {
						bestvalue = value;
						bestcell = cell;
					}
				}

				cell = center + Cell(+radius, x);
				if (Tiberium_Check(cell)) {
					int value = Map[cell].Tiberium_Value();
					if (value > bestvalue) {
						bestvalue = value;
						bestcell = cell;
					}
				}
			}
			if (bestvalue != -1) break;
		}
	}
	return(bestcell);
}


/// <summary>
/// Finds the nearest harvestable weed patch.
/// This routine is used by the weed harvesting logic to pick somewhere to go. Only patches
/// the harvester can actually reach are considered.
/// </summary>
/// <param name="rad">The limit of the search, expressed in cells from this object.</param>
/// <returns>Returns with the cell of the weed found. Otherwise, CELL_NONE is returned.</returns>
Cell FootClass::Search_For_Weed(int rad)
{
	Cell bestcell = CELL_NONE;
	Cell center = Center_Coord().As_Cell();
	if (Weed_Check(center, 0, 0)) {
		return(center);
	} else {

		/*
		**	Perform a ring search outward from the center.
		*/
		Cell cell(0,0);
		for (int radius = 1; radius < rad; radius++) {
			for (int x = -radius; x <= radius; x++) {
				cell = center;
				if (Weed_Check(cell, x, -radius)) {
					bestcell = cell;
				}

				cell = center;
				if (Weed_Check(cell, x, +radius)) {
					bestcell = cell;
				}

				cell = center;
				if (Weed_Check(cell, -radius, x)) {
					bestcell = cell;
				}

				cell = center;
				if (Weed_Check(cell, +radius, x)) {
					bestcell = cell;
				}
			}
			if (bestcell != CELL_NONE) break;
		}
	}
	return(bestcell);
}


/***********************************************************************************************
 * FootClass::Weed_Check -- Search for and head toward nearest available Weed patch.           *
 *                                                                                             *
 *    This routine is used to move a harvester to a place where it can load up with            *
 *    Weed. It will return true only if it can start harvesting. Otherwise, it sets            *
 *    the navigation computer toward the nearest Weed and lets the unit head there             *
 *    automatically.                                                                           *
 *                                                                                             *
 * INPUT:   center   -- Reference to the center of the radius scan.                            *
 *                                                                                             *
 *          x,y      -- Relative offset from the center cell to perform the check upon.        *
 *                                                                                             *
 * OUTPUT:  bool; Is it located directly over a Weed patch?                                    *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/18/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
bool FootClass::Weed_Check(Cell & center, int x, int y)
{
	Cell cell = center + Cell(x, y);

	/*
	**	If the specified offset from the origin will cause it
	**	to spill past the map edge, then abort this cell check.
	*/
	if (!Map.In_Local_Radar(cell)) return(false);

	/*
	 * Pass the probed cell back through the center reference. The
	 * caller reads it back to learn which cell satisfied the check.
	 */
	center = cell;

	if ((Session.Type != GAME_NORMAL || (!IsOwnedByPlayer || !Map.Is_Shrouded(center.As_Coord(Map.Get_Height_GL(center)), House)))) {
		if (!Map.Is_Same_Cell_Zone(Destination_Coord().As_Cell(), center, TClass->MZone, Is_Moving_Onto_Bridge(), false, false)) return(false);
		CellClass * cptr = &Map[center];
		if (!Can_Enter_Cell(cptr) && cptr->Land_Type() == LAND_WEEDS && cptr->OverlayData >= OVERLAYDATA_FIRST_SOLID_VEIN) {
			return(true);
		}
	}
	return(false);
}


/***********************************************************************************************
 * FootClass::Goto_Weed -- Searches for and heads toward weed.                                 *
 *                                                                                             *
 *    This routine will cause the unit to search for and head toward nearby Weed. When         *
 *    the Weed is reached, then this routine should not be called again until such time        *
 *    as additional harvesting is required. When this routine returns false, then it should    *
 *    be called again until such time as it returns true.                                      *
 *                                                                                             *
 * INPUT:   rad = size of ring to search                                                       *
 *                                                                                             *
 * OUTPUT:  Has the unit reached Weed and harvesting should begin?                             *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/22/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
bool FootClass::Goto_Weed(int rad)
{
	if (NavCom == NULL) {
		Cell newcell = Search_For_Weed(rad);
		if (newcell != CELL_NONE) {
			if (newcell == Center_Coord().As_Cell()) {
				return(true);
			}
			Assign_Destination(&Map[newcell]);
		}
	}
	return(false);
}


/// <summary>
/// Is this object about to step onto a bridge?
/// An object traveling through a tunnel is never considered to be heading onto a bridge,
/// since its destination is underground rather than on the deck.
/// </summary>
/// <returns>bool; Is the object moving onto a bridge?</returns>
bool FootClass::Is_Moving_Onto_Bridge(void) const
{
	if (CurrentTube >= 0) {
		return(false);
	}
	return(BASECLASS::Is_Moving_Onto_Bridge());
}

/***********************************************************************************************
 * FootClass::Is_LZ_Clear -- Determines if landing zone is free for landing.                   *
 *                                                                                             *
 *    This routine examines the landing zone (as specified by the target parameter) in order   *
 *    to determine if it is free to be landed upon. Call this routine when it is necessary     *
 *    to double check this. Typically this occurs right before a helicopter lands and also     *
 *    when determining the landing zone in the first place.                                    *
 *                                                                                             *
 * INPUT:   target   -- The target that is the "landing zone".                                 *
 *                                                                                             *
 * OUTPUT:  bool; Is the landing zone clear for landing?                                       *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   10/31/94   JLB : Created.                                                                 *
 *=============================================================================================*/
bool FootClass::Is_LZ_Clear(AbstractClass * target) const
{
	if (target == NULL) return(false);
	Cell cell = target->Center_Coord().As_Cell();
	if (!Map.In_Local_Radar(cell)) return(false);

	/*
	**	If the requested landing location is occupied, then only consider that location
	**	legal if the occupying object is in radio contact with the aircraft. This presumes that
	**	the two objects know what they are doing.
	*/
	ObjectClass const * object = Map[cell].Cell_Object();
	if (object) {
		if (this == object) return(true);

		if (Contact_With_Whom() == object) {
			return(true);
		}

		// A spawned aircraft may land on its spawner or on another spawned aircraft (FootClass::IsLandZoneClear, 0x4DDC60).
		TechnoClass const * occupier = object->As_TechnoClass();
		return(TClass->IsSpawned && occupier != NULL && (occupier->SpawnManager || occupier->TClass->IsSpawned));
	}

	if (!Map[cell].Is_Clear_To_Move(SPEED_TRACK, false, false)) return(false);

	for (int i = 0; i < Aircraft.Count(); i++) {
		AircraftClass * aptr = Aircraft[i];
		if (aptr->IsActive && !aptr->IsInLimbo && aptr->NavCom == target && aptr != this) {
			return(false);
		}
	}

	return(true);
}


/// <summary>
/// Determines what action to perform if this object is ordered onto the cell.
/// This routine adds the shroud restriction to the base class decision. A shrouded cell can
/// only be moved toward, and only if this object is allowed to travel into the shroud at
/// all. Patrol waypoint orders survive the restriction unchanged.
/// </summary>
/// <returns>Returns with the action to perform.</returns>
ActionType FootClass::What_Action(Cell const & cell, bool check_fog, bool disallow_force) const
{
	ActionType action = BASECLASS::What_Action(cell, check_fog, disallow_force);

	Coord coord = cell;
	coord.Z = Map.Get_Height_GL(coord);
	if (Map[coord].IsUnderBridge) {
		coord.Z += BRIDGE_LEPTON_HEIGHT;
	}

	if (Map.Is_Shrouded(coord) && action != ACTION_NONE) {
		if (TClass->IsMoveToShroud && Map.In_Local_Radar(cell)) {
			if (action != ACTION_PATROL_WAYPOINT) {
				action = ACTION_MOVE;
			}
		} else {
			action = ACTION_NOMOVE;
		}
	}

	return(action);
}


/// <summary>
/// Determines what action to perform if this object is ordered onto the target.
/// This routine adds the shroud restriction to the base class decision. A target hidden
/// under the shroud can only be moved toward, and only if this object is allowed to travel
/// into the shroud at all.
/// </summary>
/// <returns>Returns with the action to perform.</returns>
ActionType FootClass::What_Action(ObjectClass const * target, bool disallow_force) const
{
	ActionType action = BASECLASS::What_Action(target, disallow_force);

	Coord coord = target->Center_Coord();
	coord.Z = Map.Get_Height_GL(coord);
	if (Map[coord].IsUnderBridge) {
		coord.Z += BRIDGE_LEPTON_HEIGHT;
	}

	if (Map.Is_Shrouded(coord) && action != ACTION_NONE && Session.Type == GAME_NORMAL) {
		if (TClass->IsMoveToShroud) {
			action = ACTION_MOVE;
		} else {
			action = ACTION_NOMOVE;
		}
	}

	return(action);
}


/// <summary>
/// Resolves the action for pointing this object at a possible transport: ACTION_ENTER if it
/// would be taken aboard, ACTION_NO_ENTER if it would be refused, and the incoming action
/// unchanged if the object is not a transport this one could board.
/// </summary>
/// <param name="object">The object under the cursor.</param>
/// <param name="action">The action decided so far.</param>
ActionType FootClass::Transport_Enter_Action(ObjectClass const * object, ActionType action) const
{
	if (object == NULL || object == this) return(action);
	if (!House->Is_Ally(object) || !House->Is_Player_Control()) return(action);
	if (::Dynamic_Cast<TechnoClass const *>(object) == NULL) return(action);

	TechnoTypeClass const * tclass = object->TClass;
	if (tclass == NULL || tclass->Max_Passengers() <= 0) return(action);

	// A NoManualEnter transport shows no enter cursor (Ares).
	if (tclass->IsNoManualEnter) return(action);

	// A moving transport, or one on a team whose script forbids loading, takes nobody.
	if (object->Is_Foot()) {
		FootClass const * foot = (FootClass const *)object;
		if ((foot->Team != NULL && !foot->Team->Class->IsLoadable) || foot->Locomotion->Is_Moving()) {
			return(ACTION_NO_ENTER);
		}
	}

	switch (const_cast<FootClass *>(this)->Transmit_Message(RADIO_CAN_LOAD, (TechnoClass *)object)) {
		case RADIO_ROGER:
			return(ACTION_ENTER);

		case RADIO_NEGATIVE:
			return(ACTION_NO_ENTER);

		default:
			return(action);
	}
}


/// <summary>
/// Takes this object off the map and into the cargo of a transport that has accepted it. A gunner transport
/// takes it as its gunner when it is the only passenger, and the transport then plays its entering sound.
/// </summary>
/// <param name="transport">The transport that takes this object aboard.</param>
void FootClass::Board_Transport(TechnoClass * transport)
{
	// A gattling weapon has to spin up again after the ride (the cell arrival of vehicles, 0x739EC0).
	Reset_Gattling();
	Limbo();
	transport->Cargo.Attach(this);
	if (transport->TClass->IsGunner && transport->Cargo.How_Many() == 1) {
		transport->Receive_Gunner(this);
	}
	transport->Play_Transport_Sound(true);
	Hidden();
}


/// <summary>
/// Boards the vehicle transport this object is entering as soon as it is within the transport's board distance, when
/// the transport's NoQueueUpToEnter is on, instead of walking onto its cell and waiting for its turn on the radio.
/// An object that is on its way to the transport with no destination is sent to it. Has no effect on any other object.
/// </summary>
/// <returns>Returns true if this object is now inside the transport.</returns>
bool FootClass::Try_Quick_Boarding(void)
{
	if (Mission != MISSION_ENTER || IsInLimbo || (RTTI != RTTI_INFANTRY && RTTI != RTTI_UNIT)) {
		return(false);
	}

	TechnoClass * transport = Contact_With_Whom();
	if (transport == NULL || transport->RTTI != RTTI_UNIT) {
		transport = Dynamic_Cast<TechnoClass *>(NavCom);
	}
	if (transport == NULL || transport->RTTI != RTTI_UNIT) {
		transport = Dynamic_Cast<TechnoClass *>(ArchiveTarget);
	}
	if (transport == NULL || transport->RTTI != RTTI_UNIT || transport->IsInLimbo) {
		return(false);
	}

	UnitTypeClass const * type = static_cast<UnitClass *>(transport)->Class;
	if (type->Max_Passengers() <= 0 || !PhobosRules::Set_Or(type->NoQueueUpToEnter, Rule->IsNoQueueUpToEnter)) {
		return(false);
	}

	int const board_distance = type->NoQueueUpToEnterBoardDistance != -1 ? type->NoQueueUpToEnterBoardDistance : Rule->NoQueueUpToEnterBoardDistance;
	Coord const here = Get_Coord();
	Coord const there = transport->Get_Coord();
	if (abs(here.X - there.X) >= board_distance || abs(here.Y - there.Y) >= board_distance || abs(here.Z - there.Z) >= LEVEL_LEPTON_H) {
		if (NavCom == NULL && static_cast<UnitClass *>(transport)->NavCom == NULL && !transport->IsOnBridge) {
			Assign_Destination(transport);
		}
		return(false);
	}

	// The same refusals Phobos's CanEnterNow adds to the radio check: a transport on water takes nobody unless AmphibiousEnter is on.
	bool const amphibious = PhobosRules::Set_Or(type->AmphibiousEnter, Rule->IsAmphibiousEnter);
	if (transport->IsOnBridge || IsDeactivated || Is_Mind_Controlled()
		|| (!amphibious && transport->Get_Cell_Ptr()->Land_Type() == LAND_WATER)
		|| Transmit_Message(RADIO_CAN_LOAD, transport) != RADIO_ROGER) {
		return(false);
	}

	if (transport->Tag) {
		transport->Tag->Spring(TEVENT_PLAYER_ENTERED, this);
	}
	ArchiveTarget = NULL;
	Assign_Destination(NULL);
	Board_Transport(transport);
	return(true);
}


/// <summary>
/// Handles the rescue mission state machine.
/// This routine will have the object engage any threat close to the spot the mission began
/// at, then head for whatever destination its house nominates. Once it arrives, it settles
/// into a guard area mission.
/// </summary>
/// <returns>The delay in game frames before this mission should be processed again.</returns>
int FootClass::Do_MISSION_RESCUE(void)
{
	enum {
		ENGAGE_THREATS,		/// clear any threat near the spot the mission began at
		TRAVELLING			/// heading for the destination the house nominated
	};

	switch (Status) {

		case ENGAGE_THREATS:
			if (TarCom != NULL) {
				Approach_Target();
			} else {
				if (ArchiveTarget == NULL) {
					ArchiveTarget = &Map[(Coord const &)PositionCoord];
				}

				IsScanLimited = false;

				ObjectClass * threat = (ObjectClass *)Greatest_Threat(THREAT_NORMAL, ArchiveTarget->Center_Coord(), false);
				if (threat != NULL) {
					if (threat->Distance(ArchiveTarget->Center_Coord()) < Threat_Range(1) * 1.5) {
						Assign_Target(threat);
					}
				}

				if (TarCom != NULL) {
					return(1);
				} else {
					Status = TRAVELLING;
					Cell where = House->Where_To_Go(this);
					if (where != CELL_NONE) {
						Assign_Destination(&Map[where]);
					} else {
						Assign_Destination(NULL);
					}
					ArchiveTarget = NULL;
				}
			}
			break;

		case TRAVELLING:
			if (NavCom == NULL) {
				ArchiveTarget = NULL;
				Assign_Mission(MISSION_GUARD_AREA);
				Commence();
			}
			break;
	}

	return(Current_Mission_Control().Normal_Delay() + Random_Pick(0, 2));
}


/// <summary>
/// Fetches the cell this object should actually be sent to.
/// This routine will find the closest reachable cell to the one ordered, so that clicking
/// on an impassable or shrouded location still sends the object as near as it can
/// reasonably get. An object that is not allowed to move into shroud refuses the order
/// outright.
/// </summary>
/// <param name="where">The cell that was ordered as the destination.</param>
/// <param name="consider_fog">Should the fog of war be considered when deciding the action?</param>
/// <returns>Returns with the cell to head toward, or CELL_NONE if the order is refused.</returns>
Cell FootClass::Move_Order(Cell const & where, bool consider_fog)
{
	/*
	**	Find the closest same-zoned cell to where the unit currently is.
	**	This will allow the unit to come as close to the destination cell
	**	as is reasonably possible, when clicking on an impassable cell
	**	(as is likely when clicking in the shroud.)  It looks for the
	**	nearest cell using an expanding-radius box, and ignores cells
	**	off the edge of the map.
	*/

	ActionType action = What_Action(where, consider_fog, false);
	bool inradar = Map.In_Local_Radar(where);

	Coord coord = where;
	coord.Z = Map.Get_Height_GL(coord);
	if (Map[coord].IsUnderBridge) {
		coord.Z += BRIDGE_LEPTON_HEIGHT;
	}

	if (TClass->IsMoveToShroud || !Map.Is_Shrouded(coord)) {

		Cell cell = where;
		CellClass * cptr = &Map[Destination_Coord()];

		MZoneType mzone = TClass->MZone;
		if (mzone == MZONE_SUBTERANNEAN) {
			mzone = MZONE_NORMAL;
		} else if (mzone == MZONE_FLYER && IonStormClass::Is_Ion_Storm_Active()) {
			mzone = MZONE_INFANTRY;
		}

		bool moveanywhere = (TClass->IsSubterranean || (RTTI == RTTI_INFANTRY && ((InfantryClass *)this)->Class->IsJumpJet && !IonStormClass::Is_Ion_Storm_Active()) || RTTI == RTTI_AIRCRAFT) ? true : false;
		bool ontobridge = Is_Moving_Onto_Bridge();

		Coord coord2 = where.As_Coord();
		coord2.Z = Map.Get_Height_GL(coord2);
		if (Map[coord2].IsUnderBridge) {
			coord2.Z += BRIDGE_LEPTON_HEIGHT;
		}

		bool shroud = Map.Is_Shrouded(coord2);

		if (moveanywhere && action == ACTION_NOMOVE) {
			cell = Map.Nearby_Location(where, TClass->Speed, -1, mzone, Map[where].IsUnderBridge, Point2D(1, 1), false, true, TClass->IsSubterranean && HeightAGL < 0);
		} else if (!inradar || shroud || (!moveanywhere && !Map.Is_Same_Cell_Zone(cptr->CellID, cell, mzone, ontobridge, Map[where].IsUnderBridge, false))) {
			cell = Map.Nearby_Location(where, TClass->Speed, Map.Get_Cell_Zone(cptr->CellID, mzone, ontobridge), mzone, Map[where].IsUnderBridge, Point2D(1, 1), false, true, false, true);
		}

		if (cell != CELL_NONE) {
			return(cell);
		}
	}

	return(CELL_NONE);
}


/// <summary>
/// Sends this object on to the next leg of its waypoint path.
/// This routine is used once the current waypoint has been satisfied. If the object is not
/// following a path at all, then it does nothing.
/// </summary>
void FootClass::Advance_Waypoint_Path(void)
{
	if (CurrentPath != PATH_NONE) {
		WaypointClass * wp = PlayerPtr->Paths[CurrentPath]->Get_Waypoint(NextWaypoint);
		WaypointClass * next_wp = PlayerPtr->Paths[CurrentPath]->Get_Next_Waypoint(wp);
		Execute_Waypoint_Path(next_wp);
	}
}


/// <summary>
/// Removes this object from the game.
/// This routine will detach the object from whatever team it belongs to before letting the
/// base class perform the actual deletion, so that no team is left holding a dead member.
/// </summary>
void FootClass::Delete_Me(void)
{
	if (Team != NULL) {
		Team->Remove(this);
	}
	BASECLASS::Delete_Me();
}


/// <summary>
/// An organic vehicle dies under the Iron Curtain; anything else is protected, as
/// FootClass::IronCurtain (0x4DEAE0) does.
/// </summary>
void FootClass::Iron_Curtain(int duration, HouseClass * source, bool force_shield)
{
	if (Is_Immune_To_Iron_Curtain(force_shield)) {
		return;
	}
	CurtainEffect const effect = TClass->IsOrganic ? Curtain_Effect(*TClass, force_shield) : CURTAIN_PROTECTS;
	if (effect == CURTAIN_PASSES) {
		return;
	}
	if (effect == CURTAIN_KILLS) {
		int damage = TClass->MaxStrength;
		Take_Damage(damage, 0, Curtain_Warhead(*TClass, force_shield), NULL, false);
		return;
	}

	/*
	 * A parasite eating this foot is doomed for 50 frames and then driven out, so it dies
	 * rather than coming back out. The curtain also ends the foot's paralysis, as
	 * FootClass::IronCurtain (0x4DEAE0) does.
	 */
	if (ParasiteEatingMe != NULL && ParasiteEatingMe->ParasiteImUsing) {
		ParasiteEatingMe->ParasiteImUsing->SuppressedUntil = Frame + 50;
		ParasiteEatingMe->ParasiteImUsing->Exit_Unit();
	}
	ParalysisTimer = 0;
	TechnoClass::Iron_Curtain(duration, source, force_shield);
}


/// <summary>
/// Looks around once each time SightTimer expires, while this object is in the air, moving now (a hovering
/// jump jet is not), and owned by an ally of a human player. gamemd's FootClass::Update (0x4DA530) does the same for
/// aircraft and vehicles of an ally of the local player; asking about every human player instead gives every copy of
/// a network game the same looks. The timer runs whether or not the object qualifies. Infantry keep their
/// own once-a-second look in InfantryClass::AI.
/// </summary>
void FootClass::Airborne_Look(void)
{
	if (!IsActive || IsInLimbo || !Locomotion || !In_Air() || !Locomotion->Is_Moving_Now() || !House->Is_Ally_Of_Player_View()) {
		return;
	}
	if (SightTimer == 0) {
		Look();
		SightTimer = TICKS_PER_SECOND;
	}
}


/// <summary>
/// Rebuilds the radius that every loaded object's sensor coverage was laid down with.
/// Call once the swizzler has resolved the type pointers; the radius is not saved, and the type
/// is not known while the object's own record is being read.
/// </summary>
void FootClass::Restore_Sensor_Radii(void)
{
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass * const techno = Technos[index];
		if (techno->Is_Foot()) {
			FootClass * const foot = static_cast<FootClass *>(techno);
			foot->SensorRadius = foot->SensorCell != CELL_NONE ? foot->TClass->SensorsSight : 0;
		}
	}
}


/// <summary>
/// Keeps the cells this object senses in step with its cell and owner. Every object whose type
/// has SensorsSight above zero senses the cells within that radius for its owner, whatever its
/// Sensors flag (FootClass::AddSensorsAt, 0x4DE7B0). A sensed cell reveals the cloaked objects
/// standing on it. With lift, or while the object is in limbo, the coverage is taken away
/// (FootClass::RemoveSensorsAt, 0x4DE940), and only the coverage this object laid down is removed.
/// </summary>
void FootClass::Update_Sensors(bool lift)
{
	Cell const now = (lift || IsInLimbo || TClass->SensorsSight <= 0) ? CELL_NONE : Get_Cell();
	int const radius = now == CELL_NONE ? 0 : TClass->SensorsSight;
	if (now == SensorCell && (now == CELL_NONE || (House == SensorHouse && radius == SensorRadius))) {
		return;
	}

	for (int pass = 0; pass < 2; pass++) {
		Cell const origin = pass == 0 ? SensorCell : now;
		HouseClass * house = pass == 0 ? SensorHouse : House;
		int const span = pass == 0 ? SensorRadius : radius;
		if (origin == CELL_NONE || house == NULL) {
			continue;
		}
		for (int y = -span; y < span; y++) {
			for (int x = -span; x < span; x++) {
				Cell const cell(origin.X + x, origin.Y + y);
				if (x * x + y * y >= span * span || !Map.In_Radar(cell)) {
					continue;
				}
				CellClass * cellptr = &Map[cell];
				if (pass == 0) {
					// Only a count above zero is lowered, so this object never takes a cell below zero.
					if (!cellptr->Is_Sensed(house)) {
						continue;
					}
					cellptr->Remove_Sensor(house);
				} else {
					cellptr->Add_Sensor(house);
				}
				Cloak_Cell_Occupiers(cellptr);
			}
		}
	}
	SensorCell = now;
	SensorHouse = now == CELL_NONE ? NULL : House;
	SensorRadius = radius;
}


/***********************************************************************************************
 * Read_Placed_Foot_Fields -- Reads the common fields of a unit or aircraft line of a map.      *
 *                                                                                             *
 *    The line is under way in strtok, past the house and type name. A short line gives zero   *
 *    and a map report instead of ending the game.                                             *
 *                                                                                             *
 * INPUT:   foot     -- The object just made for the line.                                     *
 *          strength -- Receives the strength out of 256.                                      *
 *          coord    -- Receives the cell, as a coordinate.                                    *
 *          dir      -- Receives the facing.                                                   *
 *          mission  -- Receives the mission.                                                  *
 *=============================================================================================*/
void Read_Placed_Foot_Fields(FootClass * foot, int & strength, Coord & coord, Dir256 & dir, MissionType & mission)
{
	strength = MapParse::Next_Int();

	Cell cell;
	if (NewINIFormat >= 4) {
		unsigned short x = MapParse::Next_Int();
		unsigned short y = MapParse::Next_Int();
		cell = Cell(x,y);
	} else {
		int c = MapParse::Next_Int();
		cell = Cell(c);
	}
	coord = cell;

	dir = (Dir256)MapParse::Next_Int();
	mission = MissionClass::Mission_From_Name(strtok(NULL, ","));

	TagTypeClass * tp = TagTypeClass::From_Name(strtok(NULL,","));
	if (tp != NULL) {
		TagClass * tt = Find_Or_Make(tp);
		if (tt != NULL) {
			foot->Attach_Tag(tt);
		}
	}

	char * token = strtok(NULL, ",");
	if (token != NULL) {
		foot->Veterancy.From_Integer(atoi(token));
	}

	token = strtok(NULL, ",");
	if (token != NULL) {
		foot->Group = atoi(token);
	}
}


/// <summary>
/// Whether a move that is not over keeps the next order waiting. With ReadyToNextMission.MovingCheck=no it holds up only
/// an unload order, and a computer player's unit that is entering, capturing or sabotaging something.
/// Adapted from Phobos (GPL-3.0).
/// </summary>
bool FootClass::Is_Order_Held_By_Move(void) const
{
	if (!Rule->PhobosKeys.Is_Ready_Moving_Checked() && MissionQueue != MISSION_UNLOAD) {
		bool const is_going_in = CurrentMission == MISSION_ENTER || CurrentMission == MISSION_CAPTURE || CurrentMission == MISSION_EATEN || CurrentMission == MISSION_SABOTAGE;
		if (House->Is_Human_Player() || !is_going_in) {
			return(false);
		}
	}
	return(Locomotion->Is_Moving_Now());
}


/// <summary>
/// Whether BalloonHoverPathingFix (Phobos) lets the unit pass over any cell, whatever stands there.
/// </summary>
bool FootClass::Flies_Over_Cells(void) const
{
	return(Rule->PhobosKeys.IsBalloonHoverPathingFixed && TClass->IsBalloonHover && In_Air());
}
