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

/* $Header: /CounterStrike/AIRCRAFT.H 1     3/03/97 10:24a Joe_bostic $ */
/***********************************************************************************************
 ***              C O N F I D E N T I A L  ---  W E S T W O O D  S T U D I O S               ***
 ***********************************************************************************************
 *                                                                                             *
 *                 Project Name : Command & Conquer                                            *
 *                                                                                             *
 *                    File Name : AIRCRAFT.H                                                   *
 *                                                                                             *
 *                   Programmer : Joe L. Bostic                                                *
 *                                                                                             *
 *                   Start Date : July 22, 1994                                                *
 *                                                                                             *
 *                  Last Update : November 28, 1994 [JLB]                                      *
 *                                                                                             *
 *---------------------------------------------------------------------------------------------*
 * Functions:                                                                                  *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */

#pragma once

#include "foot.h"
#include "iflyctrl.h"

#include <cstdint>

class AircraftTypeClass;


/*
**	This aircraft class is used for all flying sentient objects. This includes fixed wing
**	aircraft as well as helicopters. It excludes bullets even though some bullets might
**	be considered to be "flying" in a loose interpretatin of the word.
*/
class AircraftClass : public FootClass, public IFlyControl
{
		typedef FootClass BASECLASS;

	public:
		/*
		**	This is a pointer to the class control structure for the aircraft.
		*/
		AircraftTypeClass * Class;

		// The frame a rearming pad gives this aircraft its next round when its type sets its own ReloadRate, or -1 before it docks.
		int PadReloadFrame;

		//-----------------------------------------------------------------------------
		AircraftClass(AircraftTypeClass const * type = NULL, HouseClass * house = NULL);
		virtual ~AircraftClass(void) override;

		virtual ClassID Class_ID(void) const override;
		virtual bool Load(SaveStreamClass & stream) override;
		virtual void Serialize(SaveStreamClass & stream) override;
		virtual void Post_Load(void) override;

		virtual bool In_Air(void) const override;
		virtual bool On_Ground(void) const override;


		/*
		 * IFlyControl methods.
		 */
		virtual LONG Landing_Altitude(void) override;
		virtual LONG Landing_Direction(void) override;
		virtual BOOL Is_Loaded(void) override;
		virtual LONG Is_Strafe(void) override;
		virtual LONG Is_Fighter(void) override;
		virtual LONG Is_Locked(void) override;

		virtual void Init(void) override;
		virtual void Detach(AbstractClass const * target, bool all = true) override;

		virtual bool Commence(void) override;
		virtual bool Ready_To_Commence(void) override;
		void Allow_New_Mission(void) {IsReadyToCommence = true;}
		virtual void Assign_Mission(MissionType mission) override;
		virtual void Set_Mission(MissionType mission) override;
		virtual void Override_Mission(MissionType mission, AbstractClass * tarcom, AbstractClass * navcom) override;

		virtual int Do_MISSION_ATTACK(void) override;
		virtual AbstractClass * Greatest_Threat(ThreatType threat, Coord const & coord, bool onlyenemy) const override;
		virtual int Do_MISSION_UNLOAD(void) override;
		virtual int Do_MISSION_HUNT(void) override;
		virtual int Do_MISSION_RETREAT(void) override;
		virtual int Do_MISSION_MOVE(void) override;
		virtual int Do_MISSION_ENTER(void) override;
		virtual int Do_MISSION_GUARD(void) override;
		virtual int Do_MISSION_GUARD_AREA(void) override;
		virtual int Do_MISSION_PATROL(void) override;
		virtual int Do_MISSION_PARADROP_APPROACH(void) override;
		virtual int Do_MISSION_PARADROP_OVERFLY(void) override;
		virtual int Do_MISSION_SPYPLANE_APPROACH(void) override;
		virtual int Do_MISSION_SPYPLANE_OVERFLY(void) override;

		virtual void Assign_Destination(AbstractClass * target, bool = true) override;

		/*
		**	Query functions.
		*/
		virtual RTTIType Fetch_RTTI(void) const override;
		virtual void Compute_CRC(CRCEngine &) const override;
		virtual LayerType In_Which_Layer(void) const override;
		virtual bool Considered_Vehicle(void) const override;
		virtual DirType Turret_Facing(void) const override;
		virtual MoveType Can_Enter_Cell(CellClass const * cell, FacingType facing = FACING_NONE, int cell_height = -1, CellClass const * = 0, bool = true) const override;
		virtual ObjectTypeClass const * Class_Of(void) const override;
		bool Convert_To(AircraftTypeClass const * type);
		virtual char const * Full_Name(void) const override;
		virtual ActionType What_Action(ObjectClass const *, bool disallow_force = false) const override;
		bool Can_Tote(UnitClass const * unit) const;
		virtual ActionType What_Action(Cell const &, bool check_fog = false, bool disallow_force = false) const override;
		virtual FacingType Desired_Load_Dir(ObjectClass * passenger, Cell & moveto) const override;
		AbstractClass * Good_Fire_Location(AbstractClass * target) const;
		bool Cell_Seems_Ok(Cell const & cell, bool landing=false) const;
		bool Waypoint_Reached(void) const;
		Dir256 Pose_Dir(void) const;
		DirType Landing_Facing(void);
		int Turning_Radius(void) const;
		bool Is_Heading_To_Dock(void) const;
		Coord Rear_Approach_Point(Coord const & destination);
		bool Is_Over_Destination_Cell(void) const;
		bool Smooth_Moving_Arrived(void) const;
		bool Circle_Without_Dock(void);
		void Update_Without_Dock(void);
		bool Extended_Guard(void);
		bool Extended_Area_Guard(void);
		void Hover_Over(Coord const & center);
		AbstractClass * Good_LZ(void) const;
		BuildingClass * Find_Dock_Building(void);
		TechnoClass * Airstrike_Caller(void) const;
		bool Refuses_Mission(MissionType mission) const;

		/*
		 * Whether the aircraft has limited ammunition and a weapon, so that it rearms at a dock.
		 */
		bool Reloads_At_Dock(void) const;
		virtual bool Plan_Waits_For_Rearm(void) const override;
		virtual void Started_Planned_Leg(void) override;
		virtual DirType Fire_Direction(void) const override;
		virtual bool Can_Player_Fire(void) const override;
		virtual FireErrorType Can_Fire(AbstractClass * target, int which) const override;
		virtual bool Should_Delete_Off_Map(void) override;

		/*
		**	Landing zone support functionality.
		*/
		AbstractClass * New_LZ(AbstractClass * oldlz) const;

		/*
		**	Object entry and exit from the game system.
		*/
		virtual bool Unlimbo(Coord const & , Dir256 facing = DIR_N) override;

		/*
		**	Display and rendering support functionality. Supports imagery and how
		**	object interacts with the map and thus indirectly controls rendering.
		*/
		virtual void Look(bool incremental=false, bool=false) override;
		void Draw_Rotors(Point2D const & xy, Rect const & cliprect) const;
		virtual int Exit_Object(TechnoClass *) override;
		virtual void Draw_It(Point2D const & point, Rect const & cliprect) const override;

		/*
		**	User I/O.
		*/
		virtual bool Active_Click_With(ActionType action, ObjectClass * object, bool) override;
		virtual bool Active_Click_With(ActionType action, Cell const & cell, bool) override;
		virtual void Player_Assign_Mission(MissionType mission, AbstractClass * target=NULL, AbstractClass * destination=NULL) override;

		/*
		**	Combat related.
		*/
		virtual ResultType Take_Damage(int & damage, int distance, WarheadTypeClass const * warhead, TechnoClass * source, bool forced=false, bool=false, HouseClass * sourcehouse=NULL) override;
		virtual BulletClass * Fire_At(AbstractClass * target, int which) override;
		virtual void Reduce_Ammunition(int rounds) override;
		bool Crash(TechnoClass * source);

		/*
		**	AI.
		*/
		int Paradrop_Cargo(void);
		void Drop_Off_Cargo(void);
		void Drop_Paratrooper(void);
		int Paradrop_Delay(void) const;
		// Whether ParadropEndDelay (Phobos) keeps this plane on its heading, off the map, after its drop.
		bool Is_Flying_On_After_Drop(void) const;
		bool Spy_Plane_Photograph(void);
		void Spy_Plane_Exit(void);
		virtual void AI(void) override;
		virtual bool Enter_Idle_Mode(bool initial = false, bool = true) override;
		virtual RadioMessageType Receive_Message(RadioClass * from, RadioMessageType message, intptr_t & param) override;
		virtual void Scatter(Coord const & threat, bool forced=false, bool nokidding=false) override;

		/*
		**	Scenario and debug support.
		*/
#ifdef _DEBUG
		virtual void Debug_Dump(MonoClass *mono) const override;
#endif

		/*
		**	File I/O.
		*/
		static void Read_INI(CCINIClass const & ini);
		static void Write_INI(CCINIClass & ini);

	public:

		/*
		 * If this aircraft has fired during its current attack run, then this flag will be
		 * true. The ammunition is deducted when the run ends rather than at each shot, so a
		 * strafing pass costs one round however many shots it fires.
		 */
		bool IsToSpendAmmo;

		/*
		**	If this is a passenger carrying aircraft then this flag will be set. This is
		**	necessary because once the passengers are unloaded, the fact that it was a
		**	passenger carrier must still be known.
		*/
		bool Passenger;

		/// Unused
		bool IsKamikaze;

		/// Unused
		bool field_35B;

		/*
		 * If this aircraft is committed to a strafing run, or a spy plane has reached its target
		 * and is flying on past it, then this flag will be true. It is reported to the locomotor
		 * through Is_Locked so the aircraft will hold its heading and not slow down to land.
		 */
		bool IsLockedStraight;

		// The shots fired so far in the current strafing run.
		int StrafeShotsFired;

		// The weapon of the current attack. It stays the same through a strafing run.
		int AttackWeapon;

		// Strafing.TargetCell: the cell the rest of a strafing run falls on.
		Cell StrafeCell;

		WeaponTypeClass * Attack_Weapon(void) const;
		// Whether the aircraft is at the point of an attack where it fires.
		bool Is_In_Firing_Pass(void) const;

		// How many more times a paradrop plane may come back over its target without dropping anyone.
		int ParadropPasses;

		/*
		 * The docking structure that an airport-bound aircraft is heading for. The aircraft
		 * keeps to its choice while the structure can still take it, so that it does not
		 * keep changing its mind between pads as others fall vacant.
		 */
		BuildingClass * DockNowHeadingTo;

	private:
		/*
		**	Most attack aircraft can make several attack runs. This value contains the
		**	number of attack runs the aircraft has left. When this value reaches
		**	zero then the aircraft is technically out of ammo.
		*/
		int AttacksRemaining;

		/*
		 * If the aircraft is at a good point to change orders, then this
		 * flag will be set to true.
		 */
		bool IsReadyToCommence;

		int Do_MISSION_MOVE_Carryall(void);
		int Do_MISSION_MOVE_Normal(void);
		void Announce_Incoming(void) const;

		/*
		 * This is the name of the scenario INI section that lists the aircraft to be
		 * placed upon the map when the scenario begins.
		 */
		static char const * const INI_NAME;
};


inline AircraftClass * AbstractClass::As_AircraftClass(void)
{
	return(Rtti_Leaf_Cast<AircraftClass>(this, RTTI_AIRCRAFT));
}


inline AircraftClass const * AbstractClass::As_AircraftClass(void) const
{
	return(Rtti_Leaf_Cast<AircraftClass const>(this, RTTI_AIRCRAFT));
}


bool Counts_As_Civ_Evac(ObjectClass const * candidate);
