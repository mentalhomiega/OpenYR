/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "watchstats.h"

#include "_rules.h"
#include "building.h"
#include "builtype.h"
#include "event.h"
#include "foot.h"
#include "globals.h"
#include "goptions.h"
#include "house.h"
#include "houstype.h"
#include "infantry.h"
#include "infatype.h"
#include "init.h"
#include "loadscreen.h"
#include "monotonic.h"
#include "mpscore.h"
#include "nettiming.h"
#include "playerdisplay.h"
#include "rules.h"
#include "scenario.h"
#include "session.h"
#include "techno.h"
#include "techtype.h"
#include "unit.h"
#include "unittype.h"
#include "watchview.h"

#include <algorithm>
#include <map>


namespace
{

// What is counted for a house beside the figures the game keeps.
struct Counts
{
	int Harvested = 0;
	int ValueDestroyed = 0;
	int ValueLost = 0;
	WatchRateClass Income;
	WatchRateClass Actions;
	int LastActionFrame = -1;
	unsigned long long ActionTypes = 0;		// The event types seen on that frame.
};

Counts Counted[HOUSE_MAX];
std::vector<WatchPlayer> Players;
std::int64_t NextRead = 0;
constexpr std::int64_t READ_NANOSECONDS = 250000000;

// The match clock of a skirmish or a replay: the frames counted so far, each at the length the game speed gave it.
double ClockNanoseconds = 0.0;
int ClockFrame = 0;


bool Clock_Follows_Frames(void)
{
	return(Session.Type == GAME_NORMAL || Session.Type == GAME_SKIRMISH);
}


void Advance_Clock(void)
{
	if (Clock_Follows_Frames() && Frame > ClockFrame) {
		NetTiming::FramePeriod const period = NetTiming::Solo_Frame_Period(Options.GameSpeed, Session.Type == GAME_NORMAL, Options.ClassicGameSpeeds);
		ClockNanoseconds += (double)period.Nanoseconds / std::max(1u, period.Frames) * (Frame - ClockFrame);
		ClockFrame = Frame;
	}
}


Counts * Counts_Of(HouseClass const * house)
{
	return(house != NULL && Is_Watching_Match() ? &Counted[House_Slot(house)] : NULL);
}


// Does the event stand for something the person did? The rest are the network's own traffic and the match's settings.
bool Is_Order(int type)
{
	switch (type) {
		case EventClass::POWERON:
		case EventClass::POWEROFF:
		case EventClass::ALLY:
		case EventClass::MEGAMISSION:
		case EventClass::MEGAMISSION_F:
		case EventClass::IDLE:
		case EventClass::SCATTER:
		case EventClass::DEPLOY:
		case EventClass::PLACE:
		case EventClass::PRODUCE:
		case EventClass::SUSPEND:
		case EventClass::ABANDON:
		case EventClass::ABANDON_COUNT:
		case EventClass::PRIMARY:
		case EventClass::SPECIAL_PLACE:
		case EventClass::REPAIR:
		case EventClass::SELL:
		case EventClass::SELLCELL:
		case EventClass::ARCHIVE:
		case EventClass::DETONATE:
		case EventClass::ALL_CHEER:
		case EventClass::PLAN_ORDER:
		case EventClass::PLAN_COMMIT:
		case EventClass::PLAN_LOOP:
		case EventClass::BEACON_PLACE:
		case EventClass::BEACON_DELETE:
			return(true);
		default:
			return(false);
	}
}


// Ore miners and the vehicle a slave miner is.
bool Is_Harvester(TechnoClass const & techno)
{
	return((techno.RTTI == RTTI_UNIT && static_cast<UnitClass const &>(techno).Class->IsToHarvest) || techno.TClass->Enslaves != NULL);
}


// A vehicle that founds a base is a unit the player has, but no part of the army's value.
bool Founds_Base(TechnoClass const & techno)
{
	if (techno.RTTI != RTTI_UNIT) {
		return(false);
	}
	BuildingTypeClass const * const base = static_cast<UnitClass const &>(techno).Class->DeploysInto;
	return(base != NULL && base->IsConstructionYard);
}


void Read_Building(BuildingClass const & building, WatchFigures & figures)
{
	if (Is_Harvester(building)) {
		figures.Harvesters++;
	} else if (building.Class->IsRefinery) {
		figures.Refineries++;
	}
	if (building.Class->ProduceCashAmount > 0) {
		figures.Derricks++;
	}
}


using ArmyMap = std::map<TechnoTypeClass const *, int>;

void Read_Unit(TechnoClass const & unit, WatchFigures & figures, ArmyMap & army)
{
	// A slave miner's slaves and a carrier's planes come with their owner.
	if (unit.SlaveOwner != NULL || unit.SpawnOwner != NULL) {
		return;
	}
	if (Is_Harvester(unit)) {
		figures.Harvesters++;
		return;
	}
	if (!Founds_Base(unit)) {
		figures.ArmyValue += unit.TClass->Cost_Of(unit.House);
	}
	army[unit.TClass]++;
}


void Read_Objects(std::vector<WatchPlayer> & players)
{
	int slots[HOUSE_MAX];
	std::fill(std::begin(slots), std::end(slots), -1);
	for (std::size_t index = 0; index < players.size(); index++) {
		slots[House_Slot(players[index].House)] = (int)index;
	}
	std::vector<ArmyMap> armies(players.size());

	auto read = [&](TechnoClass const & techno) {
		int const slot = techno.House != NULL ? slots[House_Slot((HouseClass const *)techno.House)] : -1;
		if (slot < 0 || !techno.IsActive || techno.Strength <= 0) {
			return;
		}
		if (techno.RTTI == RTTI_BUILDING) {
			Read_Building(static_cast<BuildingClass const &>(techno), players[slot].Figures);
		} else {
			Read_Unit(techno, players[slot].Figures, armies[slot]);
		}
	};
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass const & techno = *Technos[index];
		if (!techno.IsActive || techno.IsInLimbo) {
			continue;
		}
		read(techno);
		techno.Cargo.For_Each_Attached([&](FootClass const * passenger) {read(*passenger);});
		if (techno.RTTI == RTTI_BUILDING) {
			BuildingClass const & building = static_cast<BuildingClass const &>(techno);
			for (int seat = 0; seat < building.Occupants.Count(); seat++) {
				read(*building.Occupants[seat]);
			}
		}
	}

	for (std::size_t index = 0; index < players.size(); index++) {
		std::vector<WatchArmyType> & army = players[index].Figures.Army;
		for (auto const & [type, count] : armies[index]) {
			army.push_back({std::string(type->Name()) + WATCH_CAMEO_SUFFIX, type->Full_Name(), count, count * type->Cost_Of(players[index].House)});
		}
		Watch_Sort_Army(army);
	}
}


WatchFigures Read_House(HouseClass * house, int second)
{
	Counts const & counts = Counted[House_Slot(house)];
	WatchFigures figures;
	figures.Cash = house->Available_Money();
	figures.PowerUsed = house->Power_Drain();
	figures.PowerMade = house->Power_Output();
	figures.Score = house->PointTotal;
	figures.Actions = house->Is_Human_Player() ? counts.Actions.Per_Minute(second) : -1;
	figures.Income = counts.Income.Per_Minute(second);
	figures.Harvested = counts.Harvested;
	figures.Spent = (int)house->CreditsSpent;
	figures.ValueDestroyed = counts.ValueDestroyed;
	figures.ValueLost = counts.ValueLost;
	for (int victim = 0; victim < (int)std::size(house->UnitsKilled); victim++) {
		figures.UnitsKilled += house->UnitsKilled[victim];
		figures.BuildingsKilled += house->BuildingsKilled[victim];
	}
	figures.UnitsLost = house->UnitsLost;
	figures.BuildingsLost = house->BuildingsLost;
	return(figures);
}


WatchRGB Color_Of(HouseClass const * house)
{
	RGBClass const rgb = House_Display_RGB(house);
	return(WatchRGB{rgb.Get_Red(), rgb.Get_Green(), rgb.Get_Blue()});
}


// Computer players share one name, so a name several players have gets a number: "Computer 2".
void Number_Shared_Names(std::vector<WatchPlayer> & players)
{
	std::map<std::string, int> uses;
	for (WatchPlayer const & player : players) {
		uses[player.Name]++;
	}
	std::map<std::string, int> given;
	for (WatchPlayer & player : players) {
		std::string const name = player.Name;
		if (uses[name] > 1) {
			player.Name = name + " " + std::to_string(++given[name]);
		}
	}
}


char const * Kind_Of(TechnoClass const & techno)
{
	switch ((RTTIType)techno.RTTI) {
		case RTTI_BUILDING: return(static_cast<BuildingClass const &>(techno).Class->BuildCat == BUILDCAT_COMBAT ? "Defense" : "Building");
		case RTTI_INFANTRY: return("Infantry");
		case RTTI_AIRCRAFT: return("Aircraft");
		default: break;
	}
	return(techno.TClass->IsNaval ? "Ship" : "Vehicle");
}


std::string Name_Of(HouseClass const * house)
{
	for (WatchPlayer const & player : Players) {
		if (player.House == house) {
			return(player.Name);
		}
	}
	return(house->Class->Full_Name());
}

}


std::vector<WatchPlayer> const & Watch_Players(void)
{
	return(Players);
}


void Watch_Stats_Reset(void)
{
	std::fill(std::begin(Counted), std::end(Counted), Counts());
	Players.clear();
	NextRead = 0;
	ClockNanoseconds = 0.0;
	ClockFrame = 0;
}


void Watch_Stats_Update(void)
{
	if (!Is_Watching_Match()) {
		if (!Players.empty()) {
			Watch_Stats_Reset();
		}
		return;
	}
	Advance_Clock();
	std::int64_t const now = Monotonic_Nanoseconds();
	if (now < NextRead) {
		return;
	}
	NextRead = now + READ_NANOSECONDS;

	std::vector<WatchPlayer> players;
	for (int index = 0; index < Houses.Count(); index++) {
		HouseClass * const house = Houses[index];
		if (house == NULL || house->IsObserver || house->Class->IsMultiplayPassive) {
			continue;
		}
		WatchPlayer player;
		player.House = house;
		player.Name = Session.Shown_Name(house);
		char const * const flag = Country_Flag_File(house->Class->HeapID);
		player.Flag = flag != NULL ? flag : "";
		player.Color = Color_Of(house);
		player.Defeated = house->IsDefeated;
		player.Figures = Read_House(house, Watch_Clock_Seconds());
		players.push_back(std::move(player));
	}
	Number_Shared_Names(players);
	Read_Objects(players);
	Players = std::move(players);
}


int Watch_Clock_Seconds(void)
{
	if (Clock_Follows_Frames()) {
		return((int)(ClockNanoseconds / 1e9));
	}
	return(Scen->ElapsedTimer / TIMER_SECOND);
}


void Watch_Note_Harvest(HouseClass const * house, int credits)
{
	if (Counts * const counts = Counts_Of(house)) {
		counts->Harvested += credits;
		counts->Income.Add(Watch_Clock_Seconds(), credits);
	}
}


void Watch_Note_Income(HouseClass const * house, int credits)
{
	if (Counts * const counts = Counts_Of(house)) {
		counts->Income.Add(Watch_Clock_Seconds(), credits);
	}
}


void Watch_Note_Kill(HouseClass const * killer, TechnoClass const & victim)
{
	if (Counts * const counts = Counts_Of(killer)) {
		counts->ValueDestroyed += victim.TClass->Cost_Of(victim.House);
	}
}


void Watch_Note_Loss(TechnoClass const & victim)
{
	if (Counts * const counts = Counts_Of(victim.House)) {
		counts->ValueLost += victim.TClass->Cost_Of(victim.House);
	}
}


void Watch_Note_Event(int house, int type)
{
	Counts * const counts = house >= 0 && house < Houses.Count() ? Counts_Of(Houses[house]) : NULL;
	if (counts == NULL || !Is_Order(type)) {
		return;
	}
	// One order to a group of units is an event for each unit, all run on one frame, and counts once.
	if (counts->LastActionFrame != Frame) {
		counts->LastActionFrame = Frame;
		counts->ActionTypes = 0;
	}
	unsigned long long const bit = 1ull << type;
	if ((counts->ActionTypes & bit) == 0) {
		counts->ActionTypes |= bit;
		counts->Actions.Add(Watch_Clock_Seconds(), 1);
	}
}


std::vector<WatchSelectedValue> Watch_Selected_Values(void)
{
	std::map<int, WatchSelectedValue> values;
	for (int index = 0; index < CurrentObject.Count(); index++) {
		TechnoClass const * const techno = Dynamic_Cast<TechnoClass const *>((AbstractClass const *)CurrentObject[index]);
		if (techno == NULL || techno->House == NULL) {
			continue;
		}
		HouseClass const * const owner = techno->House;
		auto const [entry, added] = values.try_emplace(owner->HeapID);
		WatchSelectedValue & value = entry->second;
		if (added) {
			value.Name = Name_Of(owner);
			value.Color = Color_Of(owner);
		}
		value.Count++;
		value.Value += techno->TClass->Cost_Of(techno->House);
	}
	std::vector<WatchSelectedValue> listed;
	for (auto const & [house, value] : values) {
		listed.push_back(value);
	}
	return(listed);
}


WatchCard Watch_Selected_Card(void)
{
	WatchCard card;
	TechnoClass const * const techno = CurrentObject.Count() > 0 ? Dynamic_Cast<TechnoClass const *>((AbstractClass const *)Best_Selected_Object()) : NULL;
	if (techno == NULL || techno->House == NULL) {
		return(card);
	}
	card.Name = techno->TClass->Full_Name();
	card.Kind = Kind_Of(*techno);
	card.Owner = Name_Of(techno->House);
	card.Icon = std::string(techno->TClass->Name()) + WATCH_CAMEO_SUFFIX;
	card.Cost = Watch_Money_Text(techno->TClass->Cost_Of(techno->House));
	card.Health = std::to_string((int)techno->Strength) + "/" + std::to_string(techno->TClass->MaxStrength);
	return(card);
}
