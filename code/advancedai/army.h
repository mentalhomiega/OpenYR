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

#include "coord.h"

#include "advancedai/airules.h"
#include "advancedai/attackplan.h"
#include "advancedai/homeground.h"
#include "advancedai/ledger.h"
#include "advancedai/neutralstructures.h"
#include "advancedai/roles.h"
#include "advancedai/routemap.h"
#include "advancedai/stances.h"

#include <vector>

class BuildingClass;
class FootClass;
class HouseClass;
class KnowledgeClass;
class TechnoClass;
class TechnoTypeClass;
struct SightingType;


// What difficulty changes for the advanced computer player. Money, speed, sight and strength stay the same.
struct AdvancedAISkillType {
	int Attacks;				// Attacks at once.
	int Reaction;				// Seconds between a threat at the base and the answer.
	int Decision;				// Seconds between two looks at the attack plans.
	int Scouts;
	int SecondBest;				// Percent of the choices that take the second best.

	static AdvancedAISkillType const & Of(HouseClass const & house);
};


// The army of the advanced computer player: a reserve that gathers in front of the base and defends it, the attacks sent out from it,
// scouts, and aircraft. Its orders are those a person can give, and only so many a second.
class ArmyClass
{
	public:
		// Whether the army has a plan list to go by. If not, the house plays with its teams instead.
		bool Is_In_Command(void) const {return(IsInCommand);}
		// Whether no enemy can be reached by land, so that only what crosses the water or flies can attack.
		bool Is_Marooned(void) const {return(IsMarooned);}
		void Look_For_Ways(HouseClass & house, KnowledgeClass const & knowledge);

		void Defend(HouseClass & house, KnowledgeClass const & knowledge);
		void Lead_Attacks(HouseClass & house, KnowledgeClass const & knowledge);
		void Prepare_Attack(HouseClass & house, KnowledgeClass const & knowledge);
		void Scout(HouseClass & house, KnowledgeClass const & knowledge);
		void Fly(HouseClass & house, KnowledgeClass const & knowledge);
		// What all of its soldiers are worth, in credits.
		int Worth(HouseClass const & house) const;
		void Take_Structures(HouseClass const & house, KnowledgeClass const & knowledge);

		/// <summary>
		/// Has the most expensive vehicles of the reserve close up while an attack is far from home, and makes them a part of it when it fights.
		/// </summary>
		/// <returns>bool; Are they to be shifted now, from the one place to the other?</returns>
		bool Shift_To_Battle(HouseClass const & house, Cell & from, Cell & to);

		// The engineer to train for the next attack, or NULL when there are enough.
		TechnoTypeClass const * Engineer_To_Train(HouseClass & house) const;
		TechnoTypeClass const * Hunter_To_Train(HouseClass & house) const;

		// Whether the soldiers on land can reach none of the known enemy structures, so that it takes ships, aircraft or longer weapons.
		bool Wants_Reach(void) const {return(WantsReach);}

		int Enemies_Left(HouseClass const & house, KnowledgeClass const & knowledge) const;
		bool Is_Far_Ahead(HouseClass const & house, KnowledgeClass const & knowledge) const;
		// The plan the army is being built for, or NULL.
		AttackPlanType const * Current_Plan(HouseClass const & house) const;

		void Refill_Orders(void);

		// Notes what the army destroyed or lost, in credits.
		void Remember(int destroyed, int lost) {Destroyed += destroyed; Lost += lost; Ledger.Remember_Loss(lost);}
		// Notes a unit an enemy lost, whether destroyed or taken over.
		void Remember_Enemy_Loss(HouseClass const & enemy, int worth) {Ledger.Remember_Kill(enemy, worth);}
		void Remember_Engineer(int worth) {EngineersLost += worth;}
		void Remember_Capture(int worth) {Captured += worth;}

		template<typename S>
		void Serialize(S & stream)
		{
			stream.Serialize(IsInCommand);
			stream.Serialize(IsMarooned);
			stream.Serialize(WantsReach);
			stream.Serialize(Rally);
			stream.Serialize(RallyFrame);
			stream.Serialize(Front);
			stream.Serialize(Squads);
			stream.Serialize(Scouts);
			stream.Serialize(Garrison);
			stream.Serialize(OutOfReach);
			stream.Serialize(OutOfReachFrame);
			stream.Serialize(OutOfReachByAir);
			stream.Serialize(OutOfReachByAirFrame);
			stream.Serialize(Patients);
			stream.Serialize(Plan);
			stream.Serialize(PlanFrame);
			stream.Serialize(NextAttackFrame);
			stream.Serialize(LastAttackFrame);
			stream.Serialize(NextScoutFrame);
			stream.Serialize(ThreatFrame);
			stream.Serialize(LastAlarmFrame);
			stream.Serialize(Stances);
			stream.Serialize(Surprise);
			stream.Serialize(IsTested);
			stream.Serialize(OrdersLeft);
			stream.Serialize(Destroyed);
			stream.Serialize(Lost);
			stream.Serialize(BalanceFrame);
			stream.Serialize(SoldFor);
			stream.Serialize(Neutral);
			stream.Serialize(SphereGroup);
			stream.Serialize(SpherePlace);
			stream.Serialize(SphereFrame);
			stream.Serialize(Ledger);
			stream.Serialize(EngineersLost);
			stream.Serialize(Captured);
		}

		template<typename C>
		void Compute_CRC(C & crc) const
		{
			crc(static_cast<int>(Squads.size()));
			for (SquadType const & squad : Squads) {
				crc(static_cast<int>(squad.Members.size()));
				crc(static_cast<int>(squad.Stage));
				crc(squad.StageFrame);
			}
			crc(static_cast<int>(Garrison.size()));
			crc(Plan);
			crc(OrdersLeft);
		}

	private:
		enum class StageType {
			MARCH,			// On its way, leg by leg, so that nobody arrives alone.
			GATHER,			// Closing up in front of the target.
			BOMBARD,		// Its long-range weapons open on the defenses, and the others stay in front of them.
			ASSAULT,
			WITHDRAW,		// Back to the rally point, where it joins the reserve again.

			COUNT
		};

		// One attack. Its soldiers are kept by AbstractClass::ID, the lowest first.
		struct SquadType {
			std::vector<int> Members;
			std::vector<int> Engineers;		// They follow the members and take structures.
			StageType Stage = StageType::MARCH;
			int StageFrame = 0;
			int Plan = 0;
			Cell Target = Cell(0, 0);
			std::vector<Cell> Way;
			int Leg = 0;
			int Strength = 0;		// Members it set out with.
			int ProgressFrame = 0;	// When its assault last did any damage.
			int ProgressMark = 0;	// The lowest strength its targets had together, and how many they were.
			int ProgressCount = 0;
			int MetWorth = 0;		// The most enemies its assault had around it at one time, in credits.
			int ExpectedWorth = 0;	// What it reckoned to meet at the target.
			int Surprise = 100;		// The enemies it reckons with there against these, in percent.
			int Doubt = 100;		// How much of the guess at unseen enemies counted when it set out, in percent.
			bool IsFlying = false;	// Made of flyers only, which go by the guns against aircraft alone.
			bool IsLate = false;	// Fell behind another attack, and follows it as a group.

			template<typename S>
			void Serialize(S & stream)
			{
				stream.Serialize(Members);
				stream.Serialize(Engineers);
				stream.Serialize(Stage);
				stream.Serialize(StageFrame);
				stream.Serialize(Plan);
				stream.Serialize(Target);
				stream.Serialize(Way);
				stream.Serialize(Leg);
				stream.Serialize(Strength);
				stream.Serialize(ProgressFrame);
				stream.Serialize(ProgressMark);
				stream.Serialize(ProgressCount);
				stream.Serialize(MetWorth);
				stream.Serialize(ExpectedWorth);
				stream.Serialize(Surprise);
				stream.Serialize(Doubt);
				stream.Serialize(IsFlying);
				stream.Serialize(IsLate);
				if (stream.Is_Loading()) {
					Stage = static_cast<StageType>(AdvancedAIRules::Saved_Choice(static_cast<int>(Stage), static_cast<int>(StageType::COUNT)));
					if (Stage == StageType::MARCH) {
						AdvancedAIRules::Check_Saved_Way(Way, Leg, Target);
					}
				}
			}
		};

		struct ScoutType {
			int ID = 0;
			Cell Goal = Cell(0, 0);
			int GoalFrame = 0;

			template<typename S>
			void Serialize(S & stream)
			{
				stream.Serialize(ID);
				stream.Serialize(Goal);
				stream.Serialize(GoalFrame);
			}
		};

		using SoldiersType = std::vector<FootClass *>;

		// What else an attack looks for in its target.
		struct WishType {
			Cell Elsewhere = Cell(0, 0);			// A place to keep away from, or 0,0.
			HouseClass const * Raider = nullptr;	// The enemy to answer first, or NULL.
			bool IsSoft = false;					// Whether few guards count for more than anything else.
		};

		bool Is_Tried_In_Vain(SightingType const & sighting, bool is_flying) const;
		bool Can_Hit_From_Land(SightingType const & sighting, int reach) const;

		SoldiersType Reserve(HouseClass const & house) const;
		// With the ground of the base given, the place is kept off its lanes and ore.
		Cell Place_In_Line(FootClass const & soldier, Cell const & anchor, Cell const & front, int strength, HomeGroundClass const * ground = NULL) const;
		SoldiersType Soldiers_Of(HouseClass const & house, std::vector<int> const & ids) const;
		bool Is_Assigned(int id) const;

		void Post_Garrison(HouseClass const & house, SoldiersType const & reserve, int worth);
		void Lead_Attack(HouseClass & house, KnowledgeClass const & knowledge, SquadType & squad);
		// Takes those far behind out of an attack that begins its assault. Enough of them follow as a group, and few go home.
		void Leave_Late_Behind(HouseClass const & house, SquadType & squad, SoldiersType const & members, Cell const & middle);
		void Take_Turns(SoldiersType & soldiers) const;
		void Stand_By(HouseClass const & house, SoldiersType soldiers, int strength);
		void Stand_Guard(HouseClass const & house, SoldiersType const & garrison);
		SoldiersType Stop_Intruders(HouseClass const & house, KnowledgeClass const & knowledge, SoldiersType const & soldiers);

		SoldiersType Meet_On_The_Way(HouseClass const & house, KnowledgeClass const & knowledge, SoldiersType const & soldiers);
		void Sell_What_Is_Lost(HouseClass const & house, KnowledgeClass const & knowledge);

		// Whether the soldier is better off dug in where it is, and so takes no other order. It digs in here.
		bool Holds_Dug_In(HouseClass const & house, FootClass & soldier);
		void Go(FootClass & soldier, Cell const & cell, bool is_fighting);
		void Attack(FootClass & soldier, TechnoClass & target);
		bool Is_Packing_Up(FootClass & vehicle);
		void Focus_Fire(KnowledgeClass const & knowledge, SoldiersType const & soldiers);

		void Meet_Enemies(KnowledgeClass const & knowledge, SquadType & squad, Cell const & middle) const;
		void Learn_From(HouseClass const & house, SquadType & squad);
		void Set_Stage(HouseClass const & house, SquadType & squad, StageType stage, char const * reason, int odds);
		void Join_Attacks(HouseClass const & house);
		SoldiersType Engineers_Of(HouseClass const & house, SquadType const * squad) const;
		void Lead_Engineers(HouseClass const & house, KnowledgeClass const & knowledge, SquadType const & squad, SoldiersType const & engineers, Cell const & middle);
		void March(HouseClass & house, KnowledgeClass const & knowledge, SquadType & squad, SoldiersType const & members, Cell const & middle);
		void Assault(HouseClass & house, KnowledgeClass const & knowledge, SquadType & squad, SoldiersType const & members, Cell const & middle);
		bool Find_Target(HouseClass const & house, KnowledgeClass const & knowledge, AttackPlanType const & plan, Cell const & from, SoldiersType const & soldiers, bool is_flying, Cell & target, WishType const & wish) const;
		Cell Place_To_Search(HouseClass const & house, KnowledgeClass const & knowledge, Cell const & from) const;
		Cell Fallback_Place(HouseClass const & house) const;
		void Survey(HouseClass const & house, KnowledgeClass const & knowledge, Cell const & from, bool is_flying = false) const;
		// Whether the soldiers with the longest reach have a known defense to shoot at that cannot answer. They get their orders here.
		bool Bombard(HouseClass const & house, SoldiersType const & members, KnowledgeClass const & knowledge, Cell const & place);
		// Sends damaged vehicles to the depot and forgets those that are well again.
		void Mend(HouseClass const & house);
		bool Send_Attack(HouseClass & house, KnowledgeClass const & knowledge, SoldiersType const & soldiers, bool is_flying, HouseClass const * raider);

		// Whether a soldier can take part in an attack: anyone, or those who get over the water.
		bool May_Attack(FootClass const & soldier) const;
		// Finds the place for the army on an island, on its shore toward the enemy.
		Cell Place_Ashore(Cell const & center, Cell const & enemy, int radius) const;

		bool IsInCommand = false;
		bool IsMarooned = false;
		bool WantsReach = false;
		Cell Rally = Cell(0, 0);
		int RallyFrame = 0;				// When the rally point last moved.
		Cell Front = Cell(0, 0);		// Where the reserve looks: the next point on the way to the enemy.
		std::vector<SquadType> Squads;
		std::vector<SquadType> Followers;	// Groups that split off this moment. They join the attacks at once.
		std::vector<ScoutType> Scouts;
		std::vector<int> Garrison;		// Those who stay at the yards and factories of the base, by ID.
		std::vector<int> OutOfReach;	// Enemy structures an attack could not hit, by ID.
		int OutOfReachFrame = 0;		// When the last of them was added.
		std::vector<int> OutOfReachByAir;	// The same for attacks by air.
		int OutOfReachByAirFrame = 0;
		std::vector<int> Patients;		// Those on the way to a depot or in it, by ID.
		int Plan = -1;
		int PlanFrame = 0;
		int NextAttackFrame = 0;
		int LastAttackFrame = -1;		// When the last attack on the ground set out, at first when the first plan was picked.
		int NextScoutFrame = 0;
		int ThreatFrame = -1;			// When the present threat to the base was noticed, or -1.
		int LastAlarmFrame = 0;
		StancesClass Stances;
		int Surprise = 100;				// The enemies its attacks meet against those that were known before, in percent.
		bool IsTested = false;			// Whether an attack of its own has met the enemies yet.
		int OrdersLeft = 0;
		int Destroyed = 0;				// What the fights of the last minutes brought and cost, in credits.
		int Lost = 0;
		int BalanceFrame = 0;
		NeutralStructuresClass Neutral;
		std::vector<int> SphereGroup;	// The vehicles that wait side by side for the Chronosphere, by ID, sorted.
		Cell SpherePlace = Cell(0, 0);	// The middle of them.
		int SphereFrame = 0;			// When they were last told to.
		LedgerClass Ledger;
		// What engineers it lost, and what structures of its enemies they took, in credits.
		int EngineersLost = 0;
		int Captured = 0;
		std::vector<int> SoldFor;		// The engineers the house sold a structure for, by ID.
};
