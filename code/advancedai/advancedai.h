/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * Follows ideas of the Advanced AI by Rampastring in Vinifera (GPL-3.0-or-later).
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "advancedai/army.h"
#include "advancedai/baseplanner.h"
#include "advancedai/fleet.h"
#include "advancedai/knowledge.h"
#include "advancedai/recruiter.h"
#include "advancedai/spies.h"
#include "advancedai/targets.h"

class HouseClass;
class TechnoClass;
class TechnoTypeClass;
class SuperClass;
class SuperWeaponTypeClass;


// The computer player behind ComputerAIType::ADVANCED: one object for each house that plays it. It gets no extra money, speed or sight.
class AdvancedAIClass
{
	public:
		explicit AdvancedAIClass(HouseClass & house) : House(house) {}

		// Runs once for each game frame, and does one of its duties in most of them.
		void AI(void);

		// Puts the next structure on the base plan. The house calls it before it picks what to build.
		void Plan_Structure(void);
		void Note_No_Defense(void) {Planner.Note_No_Defense();}
		UnitTypeClass const * Base_Unit_To_Build(void);
		int Harvesters_Worth_It(void) const {return(Planner.Harvesters_Worth_It());}

		bool Is_Ore_Gone(void) const {return(Planner.Is_Ore_Gone());}

		// Whether it leads the army itself. If not, the house goes on with its teams.
		bool Leads_Army(void) const {return(Army.Is_In_Command());}
		// What a factory makes next, or NULL for nothing now.
		TechnoTypeClass const * Choose_Production(RecruiterClass::KindType kind);
		// Where a naval yard goes, or 0,0.
		Cell Place_For_Yard(BuildingTypeClass const & type) const {return(Fleet.Place_For_Yard(House, type));}

		// Where to aim a superweapon, or CELL_NONE to hold it.
		Cell Place_To_Aim(AdvancedAITargets::AimType aim) const;
		// The same for a power that helps its own soldiers.
		Cell Place_To_Support(SuperWeaponTypeClass const & power) const;
		void Chronoshift(SuperClass const & sphere);
		HouseClass * Main_Enemy(HouseClass * present) const {return(AdvancedAITargets::Main_Enemy(House, Knowledge, present));}

		void Shot_By(TechnoClass const & shooter) {Knowledge.Shot_By(House, shooter);}

		void Remember_Kill(TechnoTypeClass const & killer, int worth) {Recruiter.Remember(killer, worth, 0); Army.Remember(worth, 0);}
		void Remember_Loss(TechnoTypeClass const & victim, int worth) {Recruiter.Remember(victim, 0, worth); Army.Remember(0, worth);}
		void Remember_Enemy_Loss(HouseClass const & enemy, int worth) {Army.Remember_Enemy_Loss(enemy, worth);}
		void Remember_Engineer(int worth) {Army.Remember_Engineer(worth);}
		// Notes a structure taken from an enemy.
		void Remember_Capture(int worth) {Army.Remember_Capture(worth);}

		KnowledgeClass const & What_It_Knows(void) const {return(Knowledge);}

		template<typename S>
		void Serialize(S & stream)
		{
			stream.Serialize(Knowledge);
			stream.Serialize(Planner);
			stream.Serialize(Recruiter);
			stream.Serialize(Army);
			stream.Serialize(Fleet);
			stream.Serialize(Spies);
		}

		template<typename C>
		void Compute_CRC(C & crc) const
		{
			Knowledge.Compute_CRC(crc);
			Army.Compute_CRC(crc);
			Fleet.Compute_CRC(crc);
		}

	private:
		// The frames in which each duty comes around once.
		static constexpr int ROUND_FRAMES = 16;

		HouseClass & House;
		KnowledgeClass Knowledge;
		BasePlannerClass Planner;
		RecruiterClass Recruiter;
		ArmyClass Army;
		FleetClass Fleet;
		SpiesClass Spies;

		RecruiterClass::ReachType Reach_Wanted(void) const;
};
