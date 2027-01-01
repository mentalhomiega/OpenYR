/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "ipiggy.h"
#include "loco.h"

#include <memory>

class HouseClass;
class TechnoClass;


/*
 * Where a teleport stands. An order is carried out the next time the locomotor is processed:
 * the object leaves its cell and is set down at the destination in that same call, and then it
 * holds still for the arrival delay. gamemd has no wait before that jump (0x7192F0, 0x719715).
 * A chronosphere warp is the exception. It runs gamemd's stage machine (0x7192F0, stage at
 * locomotor +0x34): the object waits on its cell for 60 frames (TELEPORT_WARP_OUT, stage 1); then
 * it leaves the map and the landing cell is cleared (TELEPORT_CLEAR, stage 2, 0x718260 with
 * argument 0), again each frame while the cell had to be changed (TELEPORT_RECLEAR, stage 3); it is
 * set down (TELEPORT_LAND, stage 4, argument 1); the landing is checked for Iron Curtained
 * neighbours and water (TELEPORT_ARRIVE, stage 5, 0x7187A0); and it holds for the arrival hold
 * (TELEPORT_ARRIVAL_HOLD, stage 6). The end of that hold also runs stage 7 (0x719BAF), which drops
 * the object's destination, so the carried locomotor takes over in the frame the hold ends.
 */
enum TeleportWarpPhase
{
	TELEPORT_IDLE = 0,
	TELEPORT_WARP_OUT = 1,
	TELEPORT_HOLD = 2,
	TELEPORT_CLEAR = 3,
	TELEPORT_RECLEAR = 4,
	TELEPORT_LAND = 5,
	TELEPORT_ARRIVE = 6,
	TELEPORT_ARRIVAL_HOLD = 7,
};


// Destroys a unit with a C4 hit that ignores its defences, as gamemd's chronosphere stages do; house gets the credit for it.
void Chrono_Kill(TechnoClass * techno, HouseClass * house = NULL);


class TeleportLocomotionClass final : public LocomotionClass, public IPiggyback
{
		typedef LocomotionClass BASECLASS;

	public:
		TeleportLocomotionClass(void);

		virtual ClassID Class_ID(void) const override;

		virtual void Serialize(SaveStreamClass & stream) override;

		virtual bool Is_Moving(void) override;
		virtual Coord Destination(void) override;
		virtual void Move_To(Coord to) override;
		virtual void Stop_Moving(void) override;
		virtual void Do_Turn(DirType dir) override;
		virtual bool Process(void) override;
		virtual LayerType In_Which_Layer(void) override;
		virtual void Mark_All_Occupation_Bits(int mark) override;

		// A chronosphere warp carries the object's own locomotor until the arrival hold has run out.
		virtual bool Begin_Piggyback(std::unique_ptr<ILocomotion> & carried) override;
		virtual std::unique_ptr<ILocomotion> End_Piggyback(void) override;
		virtual bool Is_Ok_To_End(void) override;
		virtual bool Is_Piggybacking(void) override {return(Piggybackee.Has_Locomotor());}
		virtual IPiggyback * As_Piggyback(void) override {return(this);}

		// Holds the object on its cell for countdown frames, then runs the landing stages that set it down at to (chronosphere warps only).
		void Begin_Chrono_Warp(Coord to, int countdown);

		// Prepares a chrono reinforcement placed at to (trigger action 107); Start_Chrono_Arrival then starts its landing stages.
		void Begin_Chrono_Arrival(Coord to);
		void Start_Chrono_Arrival(void) {IsArrivalPending = true;}

		// The warp-out wait of a chronosphere warp, in frames (gamemd sets it at 0x7197E4).
		static constexpr int CHRONO_WAIT_FRAMES = 60;

		virtual bool Is_Stationary(void);

		/*
		 * Is the object holding after a jump, the state gamemd reports as IsWarpingIn?
		 */
		bool Is_Warping(void) const;

		// The autotest log reads the phase and the frame its current wait ends.
		TeleportWarpPhase Warp_Phase(void) const {return(static_cast<TeleportWarpPhase>(WarpPhase));}
		int Warp_End(void) const {return(WarpEnd);}

	private:
		/*
		 * This is the coordinate that the object will be set down at the next time this
		 * locomotor is processed. If COORD_NONE, then no teleport is pending -- there is
		 * no separate moving flag, so this doubles as one.
		 */
		Coord DestinationCoord;

		/*
		 * The phase of the teleport and the frame its hold ends.
		 */
		int WarpPhase;
		int WarpEnd;

		/*
		 * A chrono reinforcement (gamemd unit+0x280 set to 3): IsArrival skips the landing check and keeps the
		 * object warping in until its hold ends; IsArrivalPending sends it to stage 3 on the next step.
		 */
		bool IsArrival;
		bool IsArrivalPending;
		// The landing of a chrono reinforcement, kept apart from DestinationCoord, which an order given before its first step clears.
		Coord ArrivalCoord;
		// The landing place whose occupation bit this object has set for its pending jump, or COORD_NONE.
		Coord ReservedSpot;

		/*
		 * The object's own locomotor while a chronosphere warp carries it. Null when nothing is carried.
		 */
		PiggybackSlot Piggybackee;

		int Warp_Distance(Coord const & to) const;
		bool Targets_Cell(Coord const & dest) const;
		Coord Choose_Destination(Coord const & to) const;
		Coord Reserve_Destination(Coord const & to);
		bool Stands_At(Coord const & landing) const;
		bool Is_Landing_Free(Coord const & landing) const;
		void Release_Spot(void);
		void Leave_Spot(void);
		void Take_Spot(void);
		int Warp_Delay(Coord const & to) const;
		void Start_Warp(void);
		void End_Wait_Or_Hold(void);

		// What clearing the landing cell of a chronosphere warp came to.
		enum ClearResult
		{
			CLEAR_DEAD,		// The arriving object was destroyed; this locomotor may be gone.
			CLEAR_MOVED,	// The landing cell had to be changed.
			CLEAR_OK,		// The cell is clear.
		};

		void Chrono_Clear_Stage(bool first);
		void Chrono_Land_Stage(void);
		void Chrono_Arrive_Stage(void);
		ClearResult Clear_Landing(void);
		bool Check_Landing(void);
};
