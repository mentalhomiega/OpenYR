/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "ftimer.h"

#include <vector>

class AbstractClass;
class AircraftClass;
class AircraftTypeClass;
class SaveStreamClass;
class TechnoClass;


// Keeps the aircraft or missiles an object with a Spawner weapon carries, launches them at
// its target, brings aircraft back to rearm and replaces lost ones (Yuri's Revenge's
// SpawnManagerClass, 0x6B6C90).
class SpawnManagerClass
{
	public:
		SpawnManagerClass(void) = default;
		SpawnManagerClass(TechnoClass * owner, AircraftTypeClass * type, int count, int regenrate, int reloadrate);

		void AI(void);
		void Set_Target(AbstractClass * target);
		void Reset_Target(void);
		void Kill_Nodes(void);
		void Lose_Power(void);
		void Detach(AbstractClass const * target);
		void Spawn_Deleted(AircraftClass const * unit);
		int Docked_Count(void) const;
		int Launching_Count(void) const;
		// Read by the autotest probes; the cycle state is otherwise private.
		AbstractClass const * Current_Target(void) const { return Target; }
		AbstractClass const * Queued_Target(void) const { return NewTarget; }
		int Cycle_Status(void) const { return Status; }
		int Next_Spawn_Frame(void) const { return NextSpawnFrame; }
		int Node_Count(void) const { return (int)Nodes.size(); }
		int Node_Status(int index) const { return Nodes[index].Status; }
		AircraftClass const * Node_Unit(int index) const { return Nodes[index].Unit; }
		int Alive_Count(void) const;
		// The frames until a lost spawn is replaced: that of one place, counted from 1, or with 0 the first to come.
		// -1 when no spawn is lost.
		int Regen_Time_Left(int place) const;
		int Regen_Rate(void) const { return RegenRate; }
		// Whether the launch is over and no unit is starting or on its way back.
		bool Is_Only_Reloading(void) const;
		void Serialize(SaveStreamClass & stream);

	private:
		enum StatusType {
			STATUS_IDLE,
			STATUS_LAUNCHING,
			STATUS_COOLDOWN,
		};

		enum NodeStatusType {
			NODE_IDLE,
			NODE_TAKEOFF,
			NODE_PREPARING,
			NODE_ATTACKING,
			NODE_RETURNING,
			NODE_UNUSED,
			NODE_RELOADING,
			NODE_DEAD,
		};

		struct NodeType {
			AircraftClass * Unit = nullptr;
			int Status = NODE_DEAD;
			FrameCountdown Timer;
			bool IsMissile = false;

			bool Is_Timer_Expired(void) const;
			void Start_Timer(int frames);
			void Serialize(SaveStreamClass & stream);
		};

		// The type of a new spawn by Spawns.Queue: the first entry that no living spawn accounts for, or Spawns (Phobos).
		AircraftTypeClass const * Next_Spawn_Type(void) const;
		AircraftClass * Create_Spawn(NodeType & node, AircraftTypeClass const * type) const;
		void Launch(NodeType & node, int index);
		void Lose_Node(NodeType & node);
		void Release_To_Kamikaze(AircraftClass * unit);
		void Send_Home(AircraftClass * unit) const;
		void Take_New_Target(void);

		TechnoClass * Owner = nullptr;
		AircraftTypeClass * SpawnType = nullptr;
		std::vector<NodeType> Nodes;
		int RegenRate = 0;
		int ReloadRate = 0;
		AbstractClass * Target = nullptr;
		AbstractClass * NewTarget = nullptr;
		int Status = STATUS_IDLE;
		int NextUpdateFrame = 0;
		int NextSpawnFrame = 0;
};
