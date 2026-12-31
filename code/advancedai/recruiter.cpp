/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * Follows ideas of the Advanced AI by Rampastring in Vinifera (GPL-3.0-or-later).
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "advancedai/recruiter.h"

#include "_rtti.h"
#include "_rules.h"
#include "advancedai/army.h"
#include "advancedai/attackplan.h"
#include "advancedai/buildsteps.h"
#include "advancedai/knowledge.h"
#include "advancedai/airules.h"
#include "advancedai/roles.h"
#include "aircraft.h"
#include "autotest.h"
#include "dbgprint.h"
#include "airctype.h"
#include "building.h"
#include "builtype.h"
#include "ccrand.h"
#include "factory.h"
#include "globals.h"
#include "house.h"
#include "houstype.h"
#include "infatype.h"
#include "rules.h"
#include "unittype.h"

#include <algorithm>

using AdvancedAIRoles::Add_Force;
using AdvancedAIRoles::ForceList;
using AdvancedAIRoles::RoleType;

// What the house expects of enemies it has not seen, in credits, against what it has seen.
constexpr int EXPECTED_WORTH = 3000;
// The soldiers who cannot leave an island are only worth their price as its guard, in credits.
constexpr int ISLAND_GUARD = 5000;
// Aircraft that did worse than this so far, in percent, are not made any more while the army can walk to the enemy.
constexpr int LEAST_FROM_AIRCRAFT = 60;


template<typename F>
static void For_Each_Type(RecruiterClass::KindType kind, F && fn)
{
	auto walk = [&](auto const & types) {
		for (int index = 0; index < types.Count(); index++) {
			fn(*types[index]);
		}
	};
	switch (kind) {
		case RecruiterClass::VEHICLES:
		case RecruiterClass::SHIPS:
			walk(UnitTypes);
			break;

		case RecruiterClass::SOLDIERS:
			walk(InfantryTypes);
			break;

		default:
			walk(AircraftTypes);
			break;
	}
}


static int Count_Of(HouseClass const & house, TechnoTypeClass const & type)
{
	int const id = type.Fetch_Heap_ID();
	switch (static_cast<RTTIType>(type.RTTI)) {
		case RTTI_UNITTYPE:
			return(house.UQuantity.Value(id));

		case RTTI_INFANTRYTYPE:
			return(house.IQuantity.Value(id));

		default:
			return(house.AQuantity.Value(id));
	}
}


// The enemies to arm against: those seen, and in place of those not seen yet what this house could field itself.
static ForceList Expected_Enemies(HouseClass const & house, KnowledgeClass const & knowledge)
{
	ForceList enemies;
	for (SightingType const & sighting : knowledge.Sightings()) {
		int const amount = sighting.Health * sighting.Confidence() / 100;
		if (amount > 0 && (sighting.Is_Building() || sighting.Is_Armed())) {
			Add_Force(enemies, *sighting.Type, amount);
		}
	}

	std::vector<TechnoTypeClass const *> mirror;
	for (RecruiterClass::KindType kind : {RecruiterClass::VEHICLES, RecruiterClass::SOLDIERS}) {
		For_Each_Type(kind, [&](TechnoTypeClass const & type) {
			if (!type.IsNaval && AdvancedAIRoles::Is_Fighter(type) && house.Can_Build_By_The_Rules(type)) {
				mirror.push_back(&type);
			}
		});
	}
	if (BuildingTypeClass const * plant = house.Get_First_Acted(Rule->BuildPower)) {
		mirror.push_back(plant);
	}
	for (TechnoTypeClass const * type : mirror) {
		Add_Force(enemies, *type, std::max(1, EXPECTED_WORTH * 100 / static_cast<int>(mirror.size()) / std::max(1, type->Raw_Cost())));
	}
	return(enemies);
}


void RecruiterClass::Remember(TechnoTypeClass const & type, int destroyed, int lost)
{
	// Once a record is this long, the older half of it fades.
	constexpr int LONG_RECORD = 40000;

	auto found = std::find_if(Records.begin(), Records.end(), [&](RecordType const & record) { return(record.Type == &type); });
	if (found == Records.end()) {
		Records.push_back({&type, 0, 0});
		found = Records.end() - 1;
	}
	found->Destroyed += destroyed;
	found->Lost += lost;
	if (std::max(found->Destroyed, found->Lost) > LONG_RECORD) {
		found->Destroyed /= 2;
		found->Lost /= 2;
	}
}


int RecruiterClass::Experience_With(TechnoTypeClass const & type) const
{
	auto const found = std::find_if(Records.begin(), Records.end(), [&](RecordType const & record) { return(record.Type == &type); });
	return(found != Records.end() ? AdvancedAIRules::Experience(found->Destroyed, found->Lost, type.Raw_Cost()) : 100);
}


// How well a type trades for its price and build time, by its weapons and by what became of it in this match.
int RecruiterClass::Value_Of(HouseClass & house, TechnoTypeClass const & type, ForceList const & enemies) const
{
	int const trade = AdvancedAIRoles::Trade_Value(type, enemies) * Experience_With(type) / 100;
	return(AdvancedAIRules::Trade_For_Time(trade, type.Raw_Cost(), house.Available_Money(), FactoryClass::Frames_For_Time(type.Time_To_Build_For(house))));
}


/// <summary>
/// Notes the types that further structures of the house's side would unlock and that would do clearly better than the best one it can make now.
/// </summary>
void RecruiterClass::Look_Ahead(HouseClass & house, ForceList const & enemies, KindType kind)
{
	constexpr long long CLEARLY = 125;		// Percent.
	constexpr std::size_t MOST = 3;

	std::vector<TechnoTypeClass const *> & better = BetterTypes[kind];
	better.clear();
	if (Ranks[kind].empty()) {
		return;
	}
	int const present = Ranks[kind].front().Value;
	AdvancedAIBuildSteps::HoldingsType const holdings = AdvancedAIBuildSteps::Holdings(house);
	std::vector<RankType> hopes;
	For_Each_Type(kind, [&](TechnoTypeClass const & type) {
		if (type.IsNaval || AdvancedAIRoles::Is_Champion(type) || !AdvancedAIRoles::Is_Fighter(type) || house.Can_Build(&type, false, false) != 1 || house.Can_Build_By_The_Rules(type) || AdvancedAIBuildSteps::Missing_Step_To(house, type, holdings) == NULL) {
			return;
		}
		int const value = Value_Of(house, type, enemies);
		if (value * 100LL >= present * CLEARLY) {
			hopes.push_back({&type, value, false});
		}
	});
	std::stable_sort(hopes.begin(), hopes.end(), [](RankType const & left, RankType const & right) { return(left.Value > right.Value); });
	for (std::size_t index = 0; index < std::min(hopes.size(), MOST); index++) {
		better.push_back(hopes[index].Type);
	}
}


void RecruiterClass::Rank(HouseClass & house, KnowledgeClass const & knowledge, AttackPlanType const * plan, KindType kind, ReachType reach)
{
	bool const wants_reach = reach == ReachType::DISTANT;
	std::vector<RankType> & ranks = Ranks[kind];
	ranks.clear();
	ForceList const enemies = Expected_Enemies(house, knowledge);
	For_Each_Type(kind, [&](TechnoTypeClass const & type) {
		if (type.IsNaval != (kind == SHIPS) || (kind == SHIPS && reach == ReachType::ANY && !AdvancedAIRoles::Is_Ship(type)) || (kind == SHIPS && type.Max_Passengers() > 0) || !AdvancedAIRoles::Is_Fighter(type) || !house.Can_Build_By_The_Rules(type)) {
			return;
		}
		int value = Value_Of(house, type, enemies);
		if (plan != NULL) {
			int extra = 0;
			for (int role = 0; role < static_cast<int>(RoleType::COUNT); role++) {
				extra += AdvancedAIRoles::Has_Role(type, static_cast<RoleType>(role)) ? plan->Mix[role] : 0;
			}
			value = value * (100 + extra) / 100;
		}
		// Only a long reach harms what stands inland.
		constexpr int INLAND = 12;
		value = kind == SHIPS && reach != ReachType::ANY && AdvancedAIRoles::Ground_Reach(type) >= INLAND ? value * 2 : value;
		bool const has_long_arm = type.IsNaval || type.Is_Flyer() || AdvancedAIRoles::Has_Role(type, RoleType::SIEGE);
		if (value > 0) {
			// One that swims but harms no structure, as a dog does, has nothing to do on the other side.
			bool const is_homebound = reach == ReachType::OVERSEAS && !type.IsNaval && !type.Is_Flyer() && (!AdvancedAIRoles::Crosses_Water(type) || !AdvancedAIRoles::Harms_Structures(type));
			ranks.push_back({&type, wants_reach && !has_long_arm ? 0 : value, is_homebound});
		}
	});
	// Only types that can still get at the enemy are made, and the money is kept while there is none.
	if (wants_reach) {
		std::erase_if(ranks, [](RankType const & rank) { return(rank.Value == 0); });
	}
	std::stable_sort(ranks.begin(), ranks.end(), [](RankType const & left, RankType const & right) { return(left.Value > right.Value); });
	if (kind == VEHICLES || kind == SOLDIERS) {
		Look_Ahead(house, enemies, kind);
	}
	if (AutoTest_Active() && Frame % TICKS_PER_MINUTE < 6 * TICKS_PER_SECOND && !ranks.empty()) {
		std::string best;
		for (std::size_t index = 0; index < ranks.size() && index < 5; index++) {
			best += " " + std::string(ranks[index].Type->Name()) + " " + std::to_string(ranks[index].Value);
		}
		AUTOTEST_LOG("aireason %s rates%s, frame %d\n", house.Class->Name(), best.c_str(), Frame);
	}
}


// How many aircraft the house's pads can hold.
static int Aircraft_Berths(HouseClass const & house)
{
	int berths = 0;
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass const & building = *Buildings[index];
		if (building.House == &house && !building.IsInLimbo && building.Class->IsHelipad) {
			berths += std::max(1, building.Class->NumberOfDocks);
		}
	}
	return(berths);
}


// Whether a type needs a technology center.
static bool Is_Top_Tier(TechnoTypeClass const & type)
{
	auto const is_tech = [](int structure) { return(structure >= 0 && structure < BuildingTypes.Count() && Rule->BuildTech.Is_In_List(BuildingTypes[structure])); };
	return(std::any_of(type.Prerequisite.begin(), type.Prerequisite.end(), [&](int entry) {
		TypeList<int> const * const group = entry < 0 ? Rule->Prerequisite_Group_Buildings(entry) : NULL;
		return(group != NULL ? std::any_of(group->begin(), group->end(), is_tech) : is_tech(entry));
	}));
}


// What the objects of all rated types are worth, in credits.
int RecruiterClass::Worth_Of_All(HouseClass const & house) const
{
	int worth = 0;
	for (std::vector<RankType> const & ranks : Ranks) {
		for (RankType const & rank : ranks) {
			worth += Count_Of(house, *rank.Type) * rank.Type->Raw_Cost();
		}
	}
	return(worth);
}


// The value of the best type of a kind. Another object adds less the more of its type there are.
int RecruiterClass::Best_Value(HouseClass const & house, KindType kind) const
{
	int const army_worth = std::max(1, Worth_Of_All(house));
	int best = 0;
	for (RankType const & rank : Ranks[kind]) {
		int const share = static_cast<int>(Count_Of(house, *rank.Type) * 100LL * rank.Type->Raw_Cost() / army_worth);
		best = std::max(best, rank.Value * 100 / (100 + share));
	}
	return(best);
}


bool RecruiterClass::Prefers(HouseClass const & house, KindType kind, KindType other) const
{
	constexpr int CLEARLY = 130;		// Percent.
	return(Best_Value(house, kind) * 100LL > static_cast<long long>(Best_Value(house, other)) * CLEARLY);
}


/// <summary>
/// Whether the factories of the other kind make better use of the money at hand, and will spend it soon.
/// </summary>
bool RecruiterClass::Leaves_Money_To(HouseClass & house, KindType kind, KindType other) const
{
	constexpr int SOON = 4 * TICKS_PER_MINUTE;
	int const factories = other == VEHICLES ? house.UnitFactories : house.InfantryFactories;
	if (factories == 0 || Ranks[other].empty() || !Prefers(house, other, kind)) {
		return(false);
	}
	TechnoTypeClass const & type = *Ranks[other].front().Type;
	int const frames = std::max(1, FactoryClass::Frames_For_Time(type.Time_To_Build_For(house)));
	int const at_work = Rule->IsAllowParallelAIQueues ? factories : 1;
	return(house.Available_Money() < static_cast<long long>(type.Raw_Cost()) * at_work * SOON / frames);
}


TechnoTypeClass const * RecruiterClass::Choose(HouseClass & house, KindType kind, ReachType reach) const
{
	// More than this many only stand in each other's way.
	constexpr int MOST = 300;
	int const money = house.Available_Money();
	int soldiers_worth = 0;
	int guard_worth = 0;
	int army_worth = 0;
	int army = 0;
	for (std::vector<RankType> const & ranks : Ranks) {
		for (RankType const & rank : ranks) {
			int const worth = Count_Of(house, *rank.Type) * rank.Type->Raw_Cost();
			army_worth += worth;
			guard_worth += rank.IsHomebound ? worth : 0;
			army += Count_Of(house, *rank.Type);
			soldiers_worth += &ranks == &Ranks[SOLDIERS] ? worth : 0;
		}
	}

	if (army >= MOST) {
		return(NULL);
	}

	// The expensive vehicles of a technology center are never cheap enough while money is short. An army of some size saves for them, and
	// prefers them until they are a quarter of its worth.
	constexpr int HEAVY_ARMY = 6000;
	constexpr int HEAVY_FIRST = 2;
	int price_sum = 0;
	for (RankType const & rank : Ranks[kind]) {
		price_sum += rank.Type->Raw_Cost();
	}
	int const average_price = price_sum / std::max(1, static_cast<int>(Ranks[kind].size()));
	auto const is_heavy = [&](TechnoTypeClass const & type) { return(type.Raw_Cost() > average_price && Is_Top_Tier(type)); };
	int heavy_worth = 0;
	for (RankType const & rank : Ranks[kind]) {
		heavy_worth += is_heavy(*rank.Type) ? Count_Of(house, *rank.Type) * rank.Type->Raw_Cost() : 0;
	}
	bool const lacks_heavy = kind == VEHICLES && army_worth >= HEAVY_ARMY && heavy_worth * 4 < army_worth;
	auto const can_pay = [&](TechnoTypeClass const & type) {
		int const price = type.Cost_Of(&house);
		return(price <= money || (is_heavy(type) && army_worth >= HEAVY_ARMY && money * 3 >= price));
	};

	// The one of its kind comes before more of the others, once the army is large enough to go with it.
	constexpr int COMPANY = 4;
	constexpr int LEAST_LUCK = 60;
	for (RankType const & rank : Ranks[kind]) {
		TechnoTypeClass const & type = *rank.Type;
		if (AdvancedAIRoles::Is_Champion(type) && rank.Value > 0 && !rank.IsHomebound && can_pay(type) && army_worth >= COMPANY * type.Raw_Cost() && Experience_With(type) >= LEAST_LUCK && house.Can_Build_By_The_Rules(type)) {
			AUTOTEST_LOG("aireason %s makes %s, the only one it may have, army %d money %d, frame %d\n", house.Class->Name(), type.Name(), army_worth, money, Frame);
			return(&type);
		}
	}

	if ((kind == SOLDIERS && Leaves_Money_To(house, SOLDIERS, VEHICLES)) || (kind == VEHICLES && army_worth >= HEAVY_ARMY && Leaves_Money_To(house, VEHICLES, SOLDIERS))) {
		return(NULL);
	}
	// Vehicles come first when money is short, unless the soldiers do clearly better: soldiers are slower and die to every blast. A house that
	// cannot spend its money takes both.
	int const most_soldiers = money > AdvancedAIRules::WELL_OFF ? 100 : money > 10000 ? 70 : 40;
	if (kind == SOLDIERS && !Prefers(house, SOLDIERS, VEHICLES) && house.UnitFactories > 0 && army_worth > 0 && (money < 1500 || soldiers_worth * 100 / army_worth > most_soldiers)) {
		return(NULL);
	}
	if (kind == AIRCRAFT_KIND) {
		int craft = 0;
		for (RankType const & rank : Ranks[AIRCRAFT_KIND]) {
			craft += Count_Of(house, *rank.Type);
		}
		if (money < 2000 || craft >= Aircraft_Berths(house)) {
			return(NULL);
		}
		if (reach == ReachType::ANY && !Ranks[kind].empty() && Experience_With(*Ranks[kind].front().Type) < LEAST_FROM_AIRCRAFT) {
			return(NULL);
		}
	}

	TechnoTypeClass const * best = NULL;
	TechnoTypeClass const * second = NULL;
	int best_value = 0;
	int second_value = 0;
	for (RankType const & rank : Ranks[kind]) {
		if (!can_pay(*rank.Type) || (rank.IsHomebound && guard_worth >= ISLAND_GUARD)) {
			continue;
		}
		// Another one adds less the more of its type there are.
		int const share = army_worth > 0 ? static_cast<int>(Count_Of(house, *rank.Type) * 100LL * rank.Type->Raw_Cost() / army_worth) : 0;
		int const value = rank.Value * 10000 / (100 + share) * (lacks_heavy && is_heavy(*rank.Type) ? HEAVY_FIRST : 1);
		// Since the types were ranked, a prerequisite may be lost or a build limit reached.
		if (value > second_value && !house.Can_Build_By_The_Rules(*rank.Type)) {
			continue;
		}
		if (value > best_value) {
			second = best;
			second_value = best_value;
			best = rank.Type;
			best_value = value;
		} else if (value > second_value) {
			second = rank.Type;
			second_value = value;
		}
	}
	return(second != NULL && Percent_Chance(AdvancedAISkillType::Of(house).SecondBest) ? second : best);
}
