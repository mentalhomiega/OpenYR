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

/* $Header: /CounterStrike/FOOT.H 1     3/03/97 10:24a Joe_bostic $ */
/***********************************************************************************************
 ***              C O N F I D E N T I A L  ---  W E S T W O O D  S T U D I O S               ***
 ***********************************************************************************************
 *                                                                                             *
 *                 Project Name : Command & Conquer                                            *
 *                                                                                             *
 *                    File Name : FOOT.H                                                       *
 *                                                                                             *
 *                   Programmer : Joe L. Bostic                                                *
 *                                                                                             *
 *                   Start Date : April 14, 1994                                               *
 *                                                                                             *
 *                  Last Update : April 14, 1994   [JLB]                                       *
 *                                                                                             *
 *---------------------------------------------------------------------------------------------*
 * Functions:                                                                                  *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */

#pragma once

#include "ftimer.h"
#include "iloco.h"
#include "team.h"
#include "techno.h"

#include <cstdint>
#include <memory>

class UnitClass;
class BuildingClass;
class WaypointClass;
struct PathStruct;


/*
 * One planned order: the mission a unit carries out when its turn in the plan comes.
 */
struct PlannedOrderClass
{
	MissionType Mission;
	xTargetClass Target;
	xTargetClass Destination;

	template<typename S>
	void Serialize(S & stream)
	{
		stream.Serialize(Mission);
		stream.Serialize(Target);
		stream.Serialize(Destination);
	}

	// The place the order sends the unit to, where the overlay draws its node: the destination, or else the target.
	xTargetClass const & Place(void) const { return(Destination.Is_Valid() ? Destination : Target); }
};

// The most orders a unit's plan holds. gamemd's planning node refuses the order after the sixteenth (PlanningNodeClass::ProcessCommand, 0x638120).
inline constexpr int PLANNED_ORDER_LIMIT = 16;

// The most units of one house that may hold a plan (PlanningNodeClass::CanCreatePlanningNode, 0x639130).
inline constexpr int PLANNED_UNIT_LIMIT = 128;

// Why a unit cannot take another planned order. PLANNED_ORDER_OPEN means it can.
enum PlannedOrderBlock
{
	PLANNED_ORDER_OPEN,
	PLANNED_ORDER_AFTER_TERMINAL,	// The last order ends the path: enter, capture or eaten.
	PLANNED_ORDER_AFTER_CONTINUAL,	// The last order never completes: attack or guard area at a cell, or guard area with no target.
	PLANNED_ORDER_NODE_FULL,		// The unit already holds PLANNED_ORDER_LIMIT orders.
	PLANNED_ORDER_HOUSE_FULL,		// The house already holds PLANNED_UNIT_LIMIT units with plans.
	PLANNED_ORDER_AFTER_LOOP,		// The plan is a closed loop, which no order may follow.
};


/****************************************************************************
**	Movable objects are handled by this class definition. Moveable objects
**	cover everything except buildings.
*/
class FootClass : public TechnoClass
{
		typedef TechnoClass BASECLASS;
	public:
		/*
		 * This is the recorded waypoint path that this object is following, or PATH_NONE if
		 * it is not on one. Rather than heading for a single destination, an object on a path
		 * carries out the order stored at each of the path's waypoints in turn.
		 */
		PathType CurrentPath;

		/*
		 * When the waypoint's own cell cannot be used, this is the offset from that cell to
		 * the nearby cell the object was sent to instead. It is zero whenever the object is
		 * heading straight for the waypoint.
		 */
		Cell WaypointOffsetCell;

		/*
		 * This is the cell that the object was actually ordered to for the waypoint it is
		 * heading for. It is compared against the waypoint's own location so that a waypoint
		 * dragged elsewhere causes the order to be issued again.
		 */
		Cell WaypointTargetCell;

		/*
		 * This specifies how strongly the path finder should steer this object clear of
		 * dangerous regions of the map, copied from its type as the object is unlimboed. A
		 * value of zero ignores threat altogether; larger values buy a wider detour.
		 */
		double ThreatAvoidanceCoefficient;

		/*
		 * This is the running count of animation steps this object has taken. It advances
		 * once every WalkRate game frames while the locomotor reports movement, and every
		 * IdleRate frames while it stands still; FootClass::Update lists the other cases. The
		 * walk cycle, the tread animation and the harvesting animation are all indexed from it.
		 */
		int TotalFramesWalked;

		/*
		 * This is the cell this object was standing in when it last found a path, or the
		 * cell it is currently stepping toward once a locomotor takes over. A faster object
		 * that finds this one in its way reads this to learn where it is committed to going,
		 * and routes around that instead of shoving through -- so it is the whole basis of
		 * traffic avoidance between moving units. It is the cell being moved to, not the cell
		 * occupied.
		 */
		Cell LastPathingCell;

		/*
		 * This is the cell whose neighbors are currently credited with this object's
		 * presence -- their adjacent object counts, and the threat this object lends to its
		 * map region. It trails the real position until the object finishes moving into a
		 * new cell, at which point the old credits are withdrawn and applied to the new one.
		 */
		Cell LastAdjacencyCell;

		/*
		 * While the object is traveling through a tunnel, this is the coordinate of the
		 * next bend it is heading for. Reaching it moves the object on to the following
		 * tunnel segment, and at the end of the tube it carries the height that the object
		 * will surface at.
		 */
		Coord LastTubeCoord;

		/*
		**	This is the "throttle setting" of the unit. It is a fractional value with 0 = stop
		**	and 255 = full speed.
		*/
		double Speed;

		/*
		**	This is the override speed adjuster. Normally, this is a fixed point
		**	value of 0x0100, but it can be modified by crate powerups.
		*/
		double SpeedBias;

		/*
		 * This is the list of intermediate travel legs (bridge entry/exit and zone
		 * connection cells) generated by route planning toward the destination. As
		 * each leg is reached, the next is popped and assigned as the destination.
		 */
		DynamicVectorClass<AbstractClass *> RouteQueue;

		/*
		 * Orders recorded in planning mode, carried out in order once the house commits.
		 * The queue is saved, and it is not part of the checksum.
		 */
		DynamicVectorClass<PlannedOrderClass> PlannedOrders;

		/*
		 * The place the unit is heading for under the planned order it is carrying out, or an
		 * invalid target when no planned order is in progress. The overlay draws it as the leg
		 * in progress.
		 */
		xTargetClass PlannedLeg;

		/*
		**
		**	This is the desired destination of the unit. The unit will attempt to head
		**	toward this target (avoiding intervening obstacles).
		*/
		AbstractClass * NavCom;
		AbstractClass * SuspendedNavCom;

		/*
		**	A sequence of move destinations can be given to a unit. The sequence is
		**	stores as an array of movement targets.
		*/
		DynamicVectorClass<AbstractClass *> NavQueue;

		/*
		**	This points to the team that "owns" this object. This pointer is used to
		**	quickly process the team when this object is the source of the change. An
		**	example would be if this object were to be destroyed, it would inform the
		**	team of this fact by using this pointer.
		*/
		TeamClass * Team;

		/*
		**	This points to the next member in the team that this object is part of. This
		**	is used to quickly process each team member when the team class is the source
		**	of the change. An example would be if the team decided that everyone is going
		**	to move to a new location, it would inform each of the objects by chaining
		**	through this pointer.
		*/
		FootClass * Member;

		/*
		 * This is the cell this object holds as its post while it breaks off a patrol to
		 * fight, or NULL when it is not engaged. Threat scans and reachability tests are
		 * measured from here, so a patrolling unit cannot be lured across the map.
		 */
		CellClass * PatrolCell;

		/*
		**	Since all objects derived from this class move according to a path list.
		**	This is the path list. It specifies, as a simple list of facings, the
		**	path that the object should follow in order to reach its destination.
		**	This path list is limited in size, so it might require several generations
		**	of path lists before the ultimate destination is reached. The game logic
		**	handles regenerating the path list as necessary.
		*/
		FacingType Path[CONQUER_PATH_MAX];

		/*
		**	When there is a complete findpath failure, this timer is initialized so
		**	that a findpath won't be calculated until this timer expires.
		*/
		CDTimerClass<FrameTimerClass> PathDelay;
		enum {PATH_RETRY=10};
		int TryTryAgain;		// Number of retry attempts remaining.

		/*
		**	If the object has recently attacked a base, then this timer will not
		**	have expired yet.  It is used so a building does not keep calling
		**	for help from the same attacker.
		*/
		CDTimerClass<FrameTimerClass> BaseAttackTimer;

		/*
		 * When the object first finds another object standing in its way, this timer is
		 * started. Until it expires the object keeps trying the direct route in the hope
		 * that the obstruction moves on, and only afterwards is the path finder allowed to
		 * spend the effort of routing the long way around it.
		 */
		CDTimerClass<FrameTimerClass> BlockagePathDelay;

		// While this runs, the object cannot start a move, launch spawned craft or, if Organic, fire.
		CDTimerClass<FrameTimerClass> ParalysisTimer;

		// Whether the object was sinking last frame, so the sinking sounds play once as it starts.
		bool WasSinking;

		// The frames a unit holds after a chronosphere warp has set it down (gamemd keeps this at unit+0x284). A landing the warp
		// had to move to another cell sets it to ChronoDelay (0x719983), and it then stays for every later warp of the unit.
		int ChronoArrivalHold;

		// How many AttackMove.Follow followers took this object as their leader lately (Phobos): 1 for a soldier and 3 for any
		// other follower, less 1 each frame. An object at 6 or more takes no more followers.
		int AttackMoveFollowers;

		// The attack-move order as gamemd keeps it (FootClass+0x5C4 to 0x5D1): MegaMission is MISSION_ATTACK_MOVE while the order
		// runs and MISSION_NONE otherwise. Meanwhile the object is on Move toward MegaDestination, on Attack against MegaTarget, or on
		// Attack against a threat it found on the way, which IsAttackMoveTargetTaken marks.
		MissionType MegaMission;
		AbstractClass * MegaTarget;
		AbstractClass * MegaDestination;
		bool IsAttackMoveTargetTaken;

		// The sound from the type's MoveSound list playing while the object moves, and the frames
		// it keeps playing after the object stops. MoveSoundVoc is the sound picked for the current
		// move, or VOC_NONE. None of these is saved, so a loaded object starts with no move sound.
		AudioHandle MoveSoundHandle;
		bool IsMoveSoundPlaying;
		int MoveSoundDelay;
		VocType MoveSoundVoc;

		/*
		 * This is the locomotor that actually moves the object, created from the class ID
		 * named by its type. It can be swapped while the game runs -- a falling object is
		 * handed to a ballistic locomotor and a unit crossing a tunnel walks -- so all
		 * movement is asked of this interface rather than of the type's setting.
		 */
		std::unique_ptr<ILocomotion> Locomotion;

		/*
		**	This is the coordinate that the unit is heading to
		**	as an immediate destination. This coordinate is never further
		**	than once cell (or track) from the unit's location. When this coordinate
		**	is reached, then the next location in the path list becomes the
		**	next HeadTo coordinate.
		*/
		Coord HeadToCoord;

		/*
		 * If this object is traveling through a tunnel, then this is the tube it entered.
		 * It is TUBE_NONE at all other times. This is what the rest of the game consults to
		 * know that the object is underground, and therefore must not be drawn, targeted,
		 * or blocked by whatever happens to be standing above it.
		 */
		char CurrentTube;

		/*
		 * This is how far along the tube's list of facings the object has walked. Each
		 * segment reached steps it on, and the FACING_NONE entry that ends the list means
		 * the object has arrived at the far mouth and may surface.
		 */
		char CurrentTubeDir;

		/*
		 * This is the waypoint within the current path that the object is heading for. As
		 * the order recorded at each waypoint is carried out, this advances to the one after
		 * it, and the path is abandoned once there are no waypoints left.
		 */
		char NextWaypoint;

		/*
		**	This flag tells a unit that, if after reaching its destination, it
		**	should scatter away. It's meant to help a LST unload its units by
		**	having its previous passengers get out of the way.
		*/
		bool IsToScatter;

		/*
		**	This flag controls whether a range limiting effect should be in place. If
		**	true, then target scanning will be limited to the range of the object
		**	regardless of what was requested from the target scanning logic. This value
		**	is used for ships so that they won't permanently stick on a an attack mission
		**	for a target they can never get within range of. This value will toggle when
		**	a path cannot be generated and the target is not within range. It will also
		**	toggle when path limiting is true, but there is not target found within
		**	the limited range.
		*/
		bool IsScanLimited;

		/*
		**	If this unit has officially joined the team's group, then this flag is
		**	true. A newly assigned unit to a team is not considered part of the
		**	team until it actually reaches the location where the team is. By
		**	using this flag, it allows a team to continue to intelligently attack
		**	a target without falling back to regroup the moment a distant member
		**	joins.
		*/
		bool IsInitiated;

		/*
		**	When the player gives this object a navigation target AND that target
		**	does not result in any movement of the unit, then a beep should be
		**	sounded. This typically occurs when selecting an invalid location for
		**	movement. This flag is cleared if any movement was able to be performed.
		**	It never gets set for computer controlled units.
		*/
		bool IsNewNavCom;

		/*
		**	There are certain cases where a unit should perform a full scan rather than
		**	the more efficient "ring scan". This situation occurs when a unit first
		**	appears on the map or when it finishes a multiple cell movement track.
		*/
		bool IsPlanningToLook;

		// Paces Airborne_Look: 15 frames between looks.
		CDTimerClass<FrameTimerClass> SightTimer;

		/*
		**	Certain units have the ability to metamorphize into a building. When this
		**	operation begins, certain processes must occur. During these operations, this
		**	flag will be true. This ensures that any necessary special case code gets
		**	properly executed for this unit.
		*/
		bool IsDeploying;

		// The locomotor is running its Process, so it must not be replaced until that returns;
		// a teleporter that reaches its refinery's dock meanwhile hands back to its own
		// locomotor afterwards.
		bool IsLocomotorProcessing;
		bool IsPiggybackEndPending;

		// The object changed to a type with another locomotor while its own was running.
		bool IsLocomotorReplacePending;

		// The cell, house and radius that SensorsSight coverage was last laid down for. The
		// radius is not saved; Restore_Sensor_Radii rebuilds it from the type once a load has resolved the pointers.
		Cell SensorCell;
		HouseClass * SensorHouse;
		int SensorRadius;
		void Update_Sensors(bool lift);
		static void Restore_Sensor_Radii(void);

		// Called from UnitClass::AI and AircraftClass::AI; see the definition for the gate.
		void Airborne_Look(void);

		/*
		**	This flag tells the system that the unit is doing a firing animation. This is
		**	critical to the firing logic.
		*/
		bool IsFiring;

		/*
		**	This unit could be either rotating its body or rotating its turret. During the
		**	process of rotation, this flag is set. By examining this flag, unnecessary logic
		**	can be avoided.
		*/
		bool IsRotating;

		/*
		**	If this object is unloading from a hover transport, then this flag will be
		**	set to true. This handles the unusual case of an object disembarking from the
		**	hover lander yet not necessarily tethered but still located in an overlapping
		**	position. This flag will be cleared automatically when the object moves to the
		**	center of a cell.
		*/
		bool IsUnloading;

		/*
		**	If the navigation movement queue is to be looped rather than consumed, then
		**	this flag will be true. By looping, the unit will travel through the locations
		**	in the queue indefinately.
		*/
		bool IsNavQueueLoop;

		/*
		**	If this object is scattering, then this flag will be true. While true, the
		**	NavCom should not be arbitrarily changed. This flag will automatcially be
		**	cleared when the object moves one cell.
		*/
		bool IsScattering;

		/*
		 * If this object has already been put into its idle state during the current game
		 * frame, then this flag will be true. It is cleared again at the start of every
		 * frame, and it keeps the idle handling from running twice over for one object.
		 */
		bool IsIdle;

		/*
		 * This is true while a committed plan is running. Each time the unit goes idle the next
		 * planned order is issued; the flag clears when the queue runs out.
		 */
		bool IsPlanRunning;

		/*
		 * This is true when the unit went idle as it was placed on the map (it just left a transport, say), or reached
		 * its destination by a jumpjet locomotor, or is held after a teleport, while its plan runs. Its next planned
		 * order is issued on its next update outside a hold, after the placing code has given its own order.
		 */
		bool IsPlanAdvanceDeferred;

		// Set as this object reaches the centre of a cell with Ares TiberiumDamageEnabled; its next update checks that cell for tiberium.
		bool IsTiberiumCellEntered;

		/*
		 * The planned order the unit is carrying out. An aircraft that must rearm takes it back to the
		 * front of its plan, so it resumes the order after reloading. Like PlannedOrders, it is not saved.
		 */
		PlannedOrderClass PlannedRunningOrder;
		bool HasPlannedRunningOrder;

		/*
		 * The number of planned orders still to run before the plan's loop starts, or -1 when the plan
		 * is not a loop. At 0 every order the unit starts goes back to the end of its plan, so the unit
		 * patrols the loop until it gets a normal order. Like PlannedOrders, it is not saved.
		 */
		int PlannedLoopLead;

		/*
		 * The number of planned orders that may still start before the first one that is not committed yet, or -1 when
		 * every order is committed. Orders recorded while an earlier plan runs wait for their own commit.
		 */
		int PlannedCommittedLead;

		// True while the running planned order is a loop order, whose copy is already back at the end of the plan.
		bool IsPlannedRunningInLoop;

		// True while Advance_Planned_Order runs for this unit.
		bool IsAdvancingPlan;

		/*
		 * This is the distance, expressed in screen pixels, that the object is lifted up
		 * the display while an ion storm blast tosses it about. It is thrown away at the
		 * start of every game frame, so the blast must keep renewing it to hold the object
		 * in the air.
		 */
		char IonBlastYDrawOffset;

		/*
		 * If this vehicle is in the act of crushing something beneath it, then this flag
		 * will be true. While it is set the vehicle is held down to a crawl and rocks
		 * through a shallower angle, so that it appears to labor over the obstacle.
		 */
		bool IsCrushing;

		/*
		 * If this object currently claims the cells it stands over, then this flag will be
		 * true. A hovering or levitating object gives up its claim while it is off the
		 * ground so that others may pass beneath it, and takes it up again upon landing.
		 */
		bool IsOccupyingCell;

		/*
		 * If this object has found another object standing in its way, then this flag will
		 * be true. It is cleared again once the object moves, and with the BlockagePathDelay
		 * timer it decides when the path finder may spend the effort of routing around.
		 */
		bool IsToPathAroundBlockage;

		/*
		 * If this object has been released from a team, then this flag will be true. A weed
		 * harvester consults it to return to harvesting rather than standing guard where the
		 * team left it, and clears it once it does.
		 */
		bool IsDroppedFromTeam;

		/*
		 * A script step that sends this object into a structure sets the flag for that kind of
		 * structure. While a flag is set, Guard and Area Guard look again for the nearest such
		 * structure; the flag clears when none is found (FootClass::Mission_Guard, 0x4D5070).
		 */
		bool IsToEnterBioReactor;
		bool IsToEnterBattleBunker;
		bool IsToGarrisonStructure;

		/*
		 * Log-only state of the retry above (not saved): the structure cell the last logged retry
		 * named and the retries since the flag was set, so that a retry every frame of a
		 * structure nobody can reach logs a line when the outcome changes and then now and then.
		 */
		Cell RetryLogCell;
		unsigned RetryLogCount;

		/*---------------------------------------------------------------------
		**	Constructors, Destructors, and overloaded operators.
		*/
		FootClass(HouseClass * house);
		virtual ~FootClass(void) override;

		virtual void Serialize(SaveStreamClass & stream) override;

		/*---------------------------------------------------------------------
		**	Member function prototypes.
		*/
		bool Basic_Path(Cell cell, int path_offset = 0, int avoidance = 0);

		// Repeats the movement step that Path_Ahead_Put_Off cut short earlier in this frame.
		void Late_Move_Start(bool step_flag);
		void Step_Locomotor_At_Once(void);
		void Advance_Path(int count);

		virtual void Compute_CRC(CRCEngine &) const override;
		virtual Coord Destination_Coord(void) const override;
		virtual RadioMessageType Receive_Message(RadioClass * from, RadioMessageType message, intptr_t & param) override;
		virtual bool Can_Demolish(void) const override;
		bool Is_Recruitable(HouseClass const * house=NULL) const;
		bool Jumpjet_Brightness(int & brightness) const;
		bool Is_On_Priority_Mission(void) const;
		virtual bool Is_Moving_Onto_Bridge(void) const override;
		virtual bool Occupies_Cells(void) const override {return(IsOccupyingCell);};
		virtual void Delete_Me(void) override;
		virtual bool Should_Delete_Off_Map(void);
		virtual bool Is_Considered_Slow(void);
		virtual bool Deploy_To_Fire(void) const {return(false);};

		/*
		**	Coordinate inquiry functions. These are used for both display and
		**	combat purposes.
		*/
		virtual Coord Likely_Coord(void) const;
		virtual bool Is_In_Same_Zone_As(ObjectClass const * object) const override;
		virtual bool Is_In_Same_Zone(Coord const & coord) const override;

		virtual void On_Movement_Blocked(void);
		virtual bool JumpJet_To_Walk(void) {return(false);};

		/*
		**	Driver control support functions. These are used to control cell
		**	occupation flags and driver instructions.
		*/
		virtual bool Start_Driver(Coord & headto);
		virtual bool Stop_Driver(void);
		bool Is_Leaving_War_Factory(void) const;
		void Forget_Stopped_Order(void);

		// Puts the object at a place on the map at once, dropping the move it was making.
		bool Convert_Class(TechnoTypeClass const * type, void (* set_class)(FootClass &, TechnoTypeClass const *));
		bool Type_Change_Keeps_Weapon_Managers(TechnoTypeClass const * type) const;
		bool Type_Change_Fits_Transport(TechnoTypeClass const * type) const;
		void Teleport_To(Coord dest);
		void Replace_Locomotor(void);
		void Finish_Locomotor_Replacement(void);
		// Starts a chronosphere warp that holds the object on its cell and then lands it at dest.
		void Begin_Chrono_Warp(Coord dest);
		// A chrono reinforcement is placed on the map, prepared with Begin_Chrono_Arrival, and then set going with Start_Chrono_Arrival.
		void Begin_Chrono_Arrival(Coord landing);
		void Start_Chrono_Arrival(void);
		void Carry_Locomotor_In_Teleport(void);
		void Drop_Step(void);
		virtual bool Is_Chrono_Warping(void) const override;
		bool Is_Guarding_Miner(void);

		virtual void Assign_Destination(AbstractClass * target, bool = true) override;
		virtual bool Enter_Idle_Mode(bool initial=false, bool = true) override;
		virtual bool Plan_Waits_For_Rearm(void) const;
		virtual void Started_Planned_Leg(void);
		void Requeue_Interrupted_Planned_Leg(void);
		bool Planned_Leg_Replaces_Idle(bool result) const;

		// Planning mode: queue an order, start the queue on commit, and issue the next order when idle.
		PlannedOrderBlock Planned_Order_Block(void) const;
		bool Add_Planned_Order(PlannedOrderClass const & order);
		bool Is_Free_For_Plan(void) const;
		void Start_Planned_Orders(void);
		bool Advance_Planned_Order(void);
		void Clear_Planned_Orders(void);
		int Planned_Order_Index(xTargetClass const & place) const;
		bool Can_Close_Planned_Loop(int index) const;
		bool Close_Planned_Loop(int index);
		virtual bool Is_Allowed_To_Leave_Map(void) const override;
		virtual bool Is_Docked_For_Repair(void);
		void Link_DropPod(void);
		Cell Move_Order(Cell const & where, bool consider_fog);

		/*
		**	Display and rendering support functionality. Supports imagery and how
		**	object interacts with the map and thus indirectly controls rendering.
		*/
		virtual VisualType Visual_Character(bool raw = false, HouseClass const * = NULL) const override;
		virtual bool Limbo(void) override;
		virtual bool Unlimbo(Coord const & , Dir256 dir = DIR_N) override;
		virtual bool Paradrop(Coord const & coord) override;
		virtual LayerType In_Which_Layer(void) const override;
		virtual void Draw_It(Point2D const & point, Rect const & cliprect) const override;
		virtual bool Mark(MarkType mark=MARK_CHANGE) override;
		virtual int Get_Z_Adjust(void) const override;
		virtual ZGradientType Get_Z_Gradient(void) const override;
		virtual void Draw_Action_Line(void) const override;
		void Draw_Navigation_Queue_Lines(Coord const & from) const;
		void Draw_Order_Line(Surface & surface) const;
		virtual void Draw_Voxel(VoxelDataStruct const & voxeldata, int frame, int key, VoxelIndexClass * cache, Rect const & cliprect, Point2D const & point, Matrix3D const & matrix, int brightness, ShapeFlags_Type flags) const override;
		void Draw_Voxel_Shadow(VoxelDataStruct const & voxeldata, int layer_index, int key, VoxelIndexClass * cache, Rect const & cliprect, Point2D const & point, Matrix3D const & matrix, bool force_cache, int layer_frame = 0) const;
		bool Is_Shadow_Keyed(TechnoTypeClass const & image, int height) const;
		void Draw_Keyed_Shadow(TechnoTypeClass const & image, VoxelIndexClass * cache, Matrix3D matrix, int key, int height, Rect const & cliprect, Point2D const & place) const;
		bool Draw_Cached_Voxel_Shadow(VoxelDataStruct const & voxeldata, int key, VoxelIndexClass * cache, Rect const & cliprect, Point2D const & point) const;
		virtual void Draw_Object(ShapeSet const * shapefile, int shapenum, Point2D const & xy, Rect const & rect, Dir256 rotation=DIR_N, int scale=0x0100, int zadjust=0, ZGradientType zgrad=ZGRAD_GROUND, bool=false, int brightness=0, ShapeSet const * zshapefile=0, int zshapenum=0, Point2D zoff=Point2D(0,0), ShapeFlags_Type flags=SHAPE_NORMAL) const;

		/*
		**	User I/O.
		*/
		virtual ActionType What_Action(ObjectClass const *, bool disallow_force = false) const override;
		virtual ActionType What_Action(Cell const &, bool check_fog = false, bool disallow_force = false) const override;
		ActionType Transport_Enter_Action(ObjectClass const * object, ActionType action) const;
		void Board_Transport(TechnoClass * transport);
		bool Try_Quick_Boarding(void);
		virtual bool Active_Click_With(ActionType action, ObjectClass * object, bool) override;
		virtual bool Active_Click_With(ActionType action, Cell const & cell, bool) override;

		/*
		**	Combat related.
		*/
		virtual void Stun(void) override;
		bool Crash(TechnoClass * source);
		virtual ResultType Take_Damage(int & damage, int distance, WarheadTypeClass const * warhead, TechnoClass * source=0, bool forced=false, bool=false, HouseClass * sourcehouse=NULL) override;
		virtual void Iron_Curtain(int duration, HouseClass * source, bool force_shield) override;
		virtual void Death_Announcement(TechnoClass const * source=0) const override;
		bool Charge_Adjacent_Structure(void);
		bool Is_Charging_Unordered(void) const;
		virtual bool Captured(HouseClass * newowner) override;
		virtual bool Set_Owning_House(HouseClass * newowner, bool announce) override;
		virtual void Berzerk(void) {};
		virtual void Start_Fear(void) {};
		virtual void Stop_Fear(void) {};
		virtual void Do_Idle(int second) {};

		/*
		**	AI.
		*/
		virtual void AI(void) override;

		// Sinks a sinking object one frame. Returns true once it is too deep to see, and the caller removes it.
		bool Advance_Sinking(void);

		// Starts, re-aims and ends the MoveSound loop. The argument says whether the walk counter stepped this frame.
		void Update_Move_Sound(bool stepped);

		virtual void Sell_Back(int control) override;
		virtual void Set_Waypoint_Path(PathType path, char index) override;
		void Execute_Waypoint_Path(WaypointClass * waypoint);
		virtual int Offload_Tiberium_Bail(void);
		virtual AbstractClass * Greatest_Threat(ThreatType threat, Coord const & coord, bool) const override;
		virtual void Detach(AbstractClass const * target, bool all) override;
		virtual void Detach_All(bool all=true) override;
		virtual int Do_MISSION_RETREAT(void) override;
		virtual int Do_MISSION_ENTER(void) override;
		virtual int Do_MISSION_MOVE(void) override;
		virtual MissionType Respond_Mega_Mission(MissionType mission, AbstractClass * target, AbstractClass * destination) override;
		virtual bool Has_Mega_Mission(void) const override;
		void Clear_Mega_Mission(void);
		bool Continue_Mega_Mission(void);
		bool Refresh_Mega_Mission(void);
		void Update_Attack_Move(void);
		bool In_Auxiliary_Search_Range(AbstractClass * target) const;
		bool Attack_Move_Drops_Target(void);
		bool Attack_Move_Follow(void);
		bool Approach_Stops_When_In_Range(void) const;
		void Approach_Target_Stop_When_In_Range(bool in_range);
		void Advance_Route_Queue(void);
		virtual int Do_MISSION_CAPTURE(void) override;
		virtual int Do_MISSION_ATTACK(void) override;
		void Hover_Attack_Lift_Off(void);
		bool Is_Closing_In_For_Melee(void) const;
		virtual int Do_MISSION_GUARD(void) override;
		virtual int Do_MISSION_HUNT(void) override;
		virtual int Do_MISSION_GUARD_AREA(void) override;
		virtual int Do_MISSION_RESCUE(void) override;
		virtual int Do_MISSION_EATEN(void) override;
		virtual int Do_MISSION_PATROL(void) override;
		virtual bool Is_Allowed_To_Recloak(void) const override;
		virtual bool Is_In_Team(void) const override {return(Team!=NULL);};
		virtual void Advance_Waypoint_Path(void) override;
		void Remove_From_Team(bool enter_idle=true) {if (Team != NULL) Team->Remove(this, -1, enter_idle);}
		bool Enter_Bio_Reactor(void);
		bool Enter_Grinder(void);
		bool Enter_Battle_Bunker(void);
		bool Garrison_Structure(void);
		bool Retry_Structure_Entry(void);
		void Retry_Stopped_Walk(void);
		double Threat_Avoidance_Value(void) const;

		/*
		**	Scenario and debug support.
		*/
#ifdef _DEBUG
		virtual void Debug_Dump(MonoClass *mono) const override;
#endif

		/*
		**	Movement and animation.
		*/
		void Handle_Navigation_List(void);
		void Queue_Navigation_List(AbstractClass * target);
		void Clear_Navigation_List(void);
		virtual void Per_Cell_Process(PCPType why) override;

		// Ares tiberium effects on the cell this object stands in.
		void Tiberium_Contact_Damage(void);
		void Tiberium_Transmogrify(Coord const & where);
		void Tiberium_Heal(void);
		void Spill_Tiberium(Coord const & where) const;
		virtual void Overrun_Square(Cell const & cell, bool threaten) {};
		virtual int Current_Speed(void);
		int Speed_With(int top_speed, double throttle) const;
		void Start_Crash_Spin(void);
		virtual void Approach_Target(void);
		// The walking locomotor calls this when a walk ends with no destination left (vt_entry_54C).
		virtual void Walk_Ended(void) {}
		virtual void Fixup_Path(PathStruct *) {};
		virtual void Set_Speed(double speed);
		virtual void Stop_Movement_Animation(void);
		virtual MoveType Can_Enter_Cell(CellClass const * cellptr, FacingType dir = FACING_NONE, int cell_height = -1, CellClass const * = 0, bool = true) const override;
		virtual MoveType Can_Reach(CellClass const * current_cell, FacingType facing, int & cell_height, bool & onto_bridge, CellClass const * adjacent_cell) const override;
		virtual void Set_Coord(Coord const & coord) override;
		int Optimize_Moves(PathStruct *path, MoveType threshhold);
		virtual void Override_Mission(MissionType mission, AbstractClass * tarcom, AbstractClass * navcom) override;
		virtual bool Restore_Mission(void) override;
		Cell Adjust_Dest(Cell const & cell) const;

		/*
		**	Landing zone support functionality.
		*/
		virtual bool Is_LZ_Clear(AbstractClass * target) const;

		Cell Safety_Point(Cell const & src, Cell const & dst, int start, int max);
		int Rescue_Mission(AbstractClass * tarcom);
		bool Tiberium_Check(Cell & center);
		bool Goto_Tiberium(int rad);
		Cell Search_For_Tiberium(int rad);

		bool Weed_Check(Cell & center, int x, int y);
		bool Goto_Weed(int rad);
		Cell Search_For_Weed(int rad);

	private:
		PathStruct * Find_Path(Cell const & dest, FacingType * final_moves, int maxlen, MoveType threshhold, int path_offset, int avoidance);
};


inline void FootClass::Draw_Object(ShapeSet const * shapefile, int shapenum, Point2D const & xy, Rect const & rect, Dir256 rotation, int scale, int zadjust, ZGradientType zgrad, bool zwrite, int brightness, ShapeSet const * zshapefile, int zshapenum, Point2D zoff, ShapeFlags_Type negflags) const
{
	Techno_Draw_Object(shapefile, shapenum, xy, rect, rotation, scale, zadjust, zgrad, zwrite, brightness, zshapefile, zshapenum, zoff, negflags);
}


inline FootClass * AbstractClass::As_FootClass(void)
{
	return(Rtti_Foot_Cast<FootClass>(this));
}


inline FootClass const * AbstractClass::As_FootClass(void) const
{
	return(Rtti_Foot_Cast<FootClass const>(this));
}


extern DynamicVectorClass<FootClass *> Feet;

// Reads the fields a placed unit or aircraft line starts with, after its house and type name:
// strength, cell, facing, mission, tag, veterancy and group. The caller reads what follows.
void Read_Placed_Foot_Fields(FootClass * foot, int & strength, Coord & coord, Dir256 & dir, MissionType & mission);

// Starts the planned orders of every unit of the house (the PLAN_COMMIT event).
void Planned_Orders_Commit(HouseClass const * house);

// Tells whether a mission ends its waypoint path, so no order may follow it (PlanningNodeClass::ProcessCommand, 0x638380).
bool Planned_Order_Is_Terminal(MissionType mission);

// Tells whether a mission never completes at its target, so no order may follow it (FUN_00638C40, 0x638C40).
bool Planned_Order_Is_Continual(MissionType mission, xTargetClass const & target);

// Counts the units of a house that hold at least one planned order (PlanningNodeClass::CanCreatePlanningNode, 0x639130).
int Planned_Unit_Count(HouseClass const * house);

// Gives the message for a planned order that a unit cannot take, or NULL when it can take one (event.cpp).
char const * Planned_Order_Block_Label(PlannedOrderBlock block);
