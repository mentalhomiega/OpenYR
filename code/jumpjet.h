/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "facing.h"
#include "ipiggy.h"
#include "loco.h"
#include "phobosdraw.h"

#include <memory>
#include <vector>


class WarheadTypeClass;

class JumpjetLocomotionClass final : public LocomotionClass, public IPiggyback
{
		typedef LocomotionClass BASECLASS;

	public:

		/*---------------------------------------------------------------------
		**	Constructors, Destructors, and overloaded operators.
		*/
		JumpjetLocomotionClass(void);
		virtual ~JumpjetLocomotionClass(void) override;

		virtual ClassID Class_ID(void) const override;

		virtual void Serialize(SaveStreamClass & stream) override;
		virtual void Link_To_Object(void *pointer) override;

		virtual bool Is_Moving(void) override;
		virtual Coord Destination(void) override;
		virtual Coord Head_To_Coord(void) override;
		virtual bool Process(void) override;
		virtual void Move_To(Coord to) override;
		virtual void Stop_Moving(void) override;
		virtual void Begin_Fall(void) override;
		virtual void Do_Turn(DirType coord) override;
		virtual LayerType In_Which_Layer(void) override;
		virtual bool Is_Moving_Now(void) override;
		virtual void Mark_All_Occupation_Bits(int mark) override;

		virtual bool Begin_Piggyback(std::unique_ptr<ILocomotion> & carried) override;
		virtual std::unique_ptr<ILocomotion> End_Piggyback(void) override;
		virtual bool Is_Ok_To_End(void) override;
		virtual bool Is_Piggybacking(void) override {return(Piggybacker.Has_Locomotor());}
		virtual IPiggyback * As_Piggyback(void) override {return(this);}
		bool Stays_Aloft(void) const;
		bool Hovers_At_Stop(void) const;
		bool Is_Stopped_Aloft(void) const;
		bool Hovers_Over_Water(Coord const & at) const;

		// Speeds in leptons per game frame, and the flight state's name, for the autotest speed probe.
		virtual Matrix3D Build_Draw_Matrix(int *key, bool matrix) override;
		virtual Matrix3D Build_Shadow_Matrix(int *key, bool matrix) override;
		Matrix3D Leaned(Matrix3D matrix, int *key) const;
		JumpjetLean Lean(void) const;

		double Current_Speed(void) const;
		double Target_Speed(void) const;
		DirType Facing_Current(void) const;
		char const * State_Name(void) const;

		/*---------------------------------------------------------------------
		**	Member function prototypes.
		*/
		void Process_Grounded(void);
		void Process_Ascent(void);
		void Process_Hover(void);
		void Arrive_Aloft(void);
		void Take_Planned_Order(void);
		bool Let_Go_At_Arrival(void);
		bool Cell_Claimed_By_Other(Cell const & cell) const;
		bool Cell_Claimed_By_Other_Object(Cell const & cell) const;
		bool Holds_Cell(FootClass const * foot, Cell const & cell) const;
		static std::vector<JumpjetLocomotionClass const *> & All_Jumpjets(void);
		bool Relocate_If_Claimed(Cell const & cell);
		void Process_Cruise(void);
		void Process_Descent(void);
		void Cancel_Landing(void);
		void Process_Crashing(void);
		void Begin_Crash(void);
		void Movement_AI(void);
		Coord Closest_Free_Spot(Coord const & to) const;
		int Desired_Flight_Level(void) const;
		int Predicted_Flight_Level(bool & is_way_clear) const;

		int Turn_Rate(void) const;
		int Cruise_Speed(void) const;
		double Climb_Step(void) const;
		double Crash_Step(void) const;
		int Cruise_Height(void) const;
		double Acceleration(void) const;
		double Wobble_Rate(void) const;
		int Wobble_Height(void) const;

	private:
		void Drop_Landing_Claim(void);

		/*
		 * This is the coordinate the jumpjet is flying to, or COORD_NONE if it has been
		 * given nowhere to go. A jumpjet pays no attention to the path list and travels
		 * straight there, so this serves as both the immediate and the final destination.
		 */
		Coord HeadToCoord;

		/*
		 * If the jumpjet has somewhere to be, then this flag will be true. It says nothing
		 * about whether the object is off the ground -- one still climbing away and one
		 * settling onto its landing spot are both moving.
		 */
		bool IsMoving;

		/*
		 * This is the stage of flight the jumpjet is in. Each game frame is handed to the
		 * processing routine belonging to this stage, which flies the object and decides
		 * when it is time to pass on to the next one.
		 */
		enum ProcessStateType {
			GROUNDED,
			ASCENDING,
			HOVERING,
			CRUISING,
			DESCENDING,
			CRASHING,
			CRASHED,
		} CurrentState;

		/*
		 * This is the direction the jumpjet is traveling in. It swings around toward the
		 * destination while the object flies, and the object is carried along it by the
		 * current speed each game frame.
		 */
		FacingClass Facing;

		/*
		 * These are the jumpjet's present and wanted speeds, expressed in leptons per game
		 * frame. Each stage of flight sets the target it wants, and the speed eases toward
		 * it at the jumpjet acceleration rate -- braking half again as hard as it picks up.
		 */
		double CurrentSpeed;
		double TargetSpeed;

		/*
		 * This is how many leptons per game frame a crashing vehicle drops by. It starts at the
		 * type's JumpjetCrash when the vehicle is let go in the air, and a held vehicle's speed
		 * grows by one lepton each frame until it lands.
		 */
		double CrashSpeed;

	public:
		// The warhead that lifted the vehicle, whose Jumpjet keys replace those of the type (Phobos), or NULL for a jumpjet.
		WarheadTypeClass const * Lifter = NULL;

	private:

		/*
		 * This is the altitude the jumpjet is trying to hold, expressed in leptons above the
		 * ground. It is the cruising height while under way, a fraction of that while
		 * turning or slowing, and zero once the unit has committed to a landing.
		 */
		int FlightLevel;

		/*
		 * This is the phase of the jumpjet's wobble, expressed in radians. It winds on while
		 * the unit hovers or cruises and is reset whenever it does neither, so that an
		 * object always begins to wobble from a level attitude.
		 */
		double CurrentWobble;

		/*
		 * If the jumpjet has claimed the spot it means to touch down on, then this flag will
		 * be true. The claim keeps anything else from taking the spot while the unit
		 * descends, and it is given up if the unit is ordered away again.
		 */
		bool IsLanding;

		// The unit's own locomotor, carried while a locomotor warhead's holder controls the unit.
		PiggybackSlot Piggybacker;
};
