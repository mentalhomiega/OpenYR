/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Parts adapted from Phobos (https://github.com/Phobos-developers/Phobos), GPL-3.0-only.

// The attack and move script lines that Phobos adds.

#include "always.h"

#include "phobosteamtarget.h"
#include "phobostechno.h"

#include "_map.h"
#include "_rules.h"
#include "aircraft.h"
#include "airctype.h"
#include "aitrig.h"
#include "building.h"
#include "builtype.h"
#include "bullettype.h"
#include "ccrand.h"
#include "cell.h"
#include "dbgprint.h"
#include "globals.h"
#include "house.h"
#include "houstype.h"
#include "infantry.h"
#include "infatype.h"
#include "rules.h"
#include "team.h"
#include "teamtype.h"
#include "techno.h"
#include "techtype.h"
#include "unit.h"
#include "unittype.h"
#include "warhead.h"
#include "weapon.h"

#include <algorithm>
#include <iterator>
#include <string>
#include <vector>


namespace {

constexpr int WAIT_FRAMES = 30;


struct CandidateType
{
	TechnoClass const & Object;
	TechnoTypeClass const & Type;
	BuildingTypeClass const * Building;		// NULL when the object is no structure.
	FootClass const & Leader;

	bool Is_Unit(void) const {return(Object.RTTI == RTTI_UNIT);}
	bool Is_Vehicle_Structure(void) const {return(Building != NULL && Building->Is_Single_Cell_Vehicle());}
	bool Is_Factory_Of(RTTIType type) const {return(Building != NULL && Building->ToBuild == type);}
	bool Is_Harvester(void) const {return(Is_Unit() && static_cast<UnitTypeClass const &>(Type).IsToHarvest);}
	bool Is_On_Water(void) const {return(Object.Get_Cell_Ptr()->Land_Type() == LAND_WATER);}
	bool Hides_Things(void) const {return(Building != NULL && (Type.IsGapGenerator || Building->IsCloakGenerator));}
	bool Is_Hut_Of_Broken_Bridge(void) const {return(Building != NULL && Building->IsBridgeRepairHut && Map.Can_Repair_Bridge(Object.Center_Coord()));}
};


bool Controls_Minds(CandidateType const & candidate)
{
	for (int which = 0; which < 2; which++) {
		WeaponTypeClass const * weapon = candidate.Object.Get_Class_Weapon_Data(which)->Weapon;
		if (weapon != NULL && weapon->WarheadPtr != NULL && weapon->WarheadPtr->IsMindControl) {
			return(true);
		}
	}
	return(false);
}


/// <summary>
/// Does the object aim at one of the leader's house, or aim at anything while near the leader?
/// </summary>
bool Threatens_House(CandidateType const & candidate)
{
	TechnoClass const * target = Dynamic_Cast<TechnoClass *>(candidate.Object.TarCom);
	if (target == NULL) {
		return(false);
	}
	if (target->House == candidate.Leader.House) {
		return(true);
	}
	if (candidate.Object.House->Class->IsMultiplayPassive) {
		return(false);
	}
	int const distance = candidate.Leader.Distance(&candidate.Object);
	for (int which = 0; which < 2; which++) {
		if (candidate.Object.Get_Class_Weapon_Data(which)->Weapon != NULL && distance <= candidate.Object.Weapon_Range(which) * 4) {
			return(true);
		}
	}
	int const guard_range = candidate.Leader.TClass->ThreatRange;
	return(guard_range > 0 && distance <= guard_range * 2);
}


struct TargetKindType
{
	bool IsNeutralAllowed;
	bool (* Test)(CandidateType const & candidate);
};

// The kinds of target that an attack or move line names by number, as the Phobos documentation lists them.
constexpr TargetKindType TargetKinds[] = {
	{true, [](CandidateType const &) {return(false);}},
	{false, [](CandidateType const &) {return(true);}},										// 1 anything
	{false, [](CandidateType const & c) {return(c.Building != NULL && !c.Is_Vehicle_Structure());}},			// 2 structures
	{false, [](CandidateType const & c) {return(c.Is_Harvester() || ((c.Is_Unit() || c.Building != NULL) && c.Type.IsResourceGatherer));}},	// 3 miners
	{false, [](CandidateType const & c) {return(c.Object.RTTI == RTTI_INFANTRY);}},						// 4 infantry
	{false, [](CandidateType const & c) {return(c.Is_Vehicle_Structure() || c.Is_Unit() || c.Object.RTTI == RTTI_AIRCRAFT);}},	// 5 vehicles
	{false, [](CandidateType const & c) {return(c.Building != NULL && c.Building->ToBuild != RTTI_NONE);}},			// 6 factories
	{false, [](CandidateType const & c) {return(c.Building != NULL && c.Building->IsBaseDefense);}},			// 7 base defenses
	{true, Threatens_House},													// 8 house threats
	{false, [](CandidateType const & c) {return(c.Building != NULL && c.Building->Power > 0);}},				// 9 power plants
	{true, [](CandidateType const & c) {return(c.Building != NULL && static_cast<BuildingClass const &>(c.Object).Occupants.Count() > 0);}},	// 10 occupied
	{true, [](CandidateType const & c) {return(c.Building != NULL && c.Building->IsCaptureable && c.Building->IsNeedsEngineer);}},		// 11 tech structures
	{false, [](CandidateType const & c) {return((c.Building != NULL && (c.Building->IsRefinery || c.Type.IsResourceGatherer))
		|| (c.Is_Unit() && !c.Is_Harvester() && c.Type.IsResourceGatherer));}},					// 12 refineries
	{false, Controls_Minds},													// 13 mind controllers
	{false, [](CandidateType const & c) {return(c.Object.RTTI == RTTI_AIRCRAFT || c.Type.IsJumpJet || c.Object.In_Air());}},	// 14 air units
	{false, [](CandidateType const & c) {return(c.Type.IsNaval || c.Is_On_Water());}},					// 15 naval
	{false, [](CandidateType const & c) {return(c.Type.RadarJamRadius > 0 || c.Type.InhibitorRange != -1 || c.Hides_Things());}},		// 16 disruptors
	{false, [](CandidateType const & c) {return(!c.Type.IsNaval && (c.Is_Vehicle_Structure() || (c.Is_Unit() && !c.Object.In_Air())));}},	// 17 ground vehicles
	{false, [](CandidateType const & c) {return(c.Is_Harvester() || (c.Is_Unit() && c.Type.IsResourceGatherer)
		|| (c.Building != NULL && (c.Building->IsRefinery || c.Building->IsOrePurifier || c.Type.IsResourceGatherer)));}},	// 18 economy
	{false, [](CandidateType const & c) {return(c.Is_Factory_Of(RTTI_INFANTRYTYPE));}},					// 19 infantry factories
	{false, [](CandidateType const & c) {return(!c.Type.IsNaval && c.Is_Factory_Of(RTTI_UNITTYPE));}},			// 20 vehicle factories
	{false, [](CandidateType const & c) {return(c.Is_Factory_Of(RTTI_AIRCRAFTTYPE) || (c.Building != NULL && c.Building->IsHelipad));}},	// 21 aircraft factories
	{false, [](CandidateType const & c) {return(c.Building != NULL && (c.Building->IsRadar || c.Building->IsSpySat));}},	// 22 radars
	{false, [](CandidateType const & c) {return(c.Building != NULL && Rule->BuildTech.Is_In_List(c.Building));}},		// 23 tech labs
	{false, [](CandidateType const & c) {return(c.Type.IsNaval && c.Is_Factory_Of(RTTI_UNITTYPE));}},			// 24 naval factories
	{false, [](CandidateType const & c) {return(c.Building != NULL
		&& (c.Building->SuperWeapon != SUPER_NONE || c.Building->SuperWeapon2 != SUPER_NONE || c.Building->SuperWeaponList.Count() > 0));}},	// 25 superweapons
	{false, [](CandidateType const & c) {return((c.Is_Factory_Of(RTTI_BUILDINGTYPE) && c.Building->IsConstructionYard)
		|| (c.Is_Unit() && Rule->BaseUnit.Is_In_List(&static_cast<UnitTypeClass const &>(c.Type))));}},				// 26 construction yards
	{true, [](CandidateType const & c) {return(c.Object.House->Class->IsMultiplayPassive);}},				// 27 neutrals
	{false, [](CandidateType const & c) {return(c.Hides_Things());}},							// 28 cloak and gap generators
	{false, [](CandidateType const & c) {return(c.Type.RadarJamRadius > 0);}},						// 29 radar jammers
	{false, [](CandidateType const & c) {return(c.Type.InhibitorRange != -1);}},						// 30 inhibitors
	{false, [](CandidateType const & c) {return(c.Building == NULL && (c.Type.IsNaval || c.Is_On_Water()));}},		// 31 naval units
	{false, [](CandidateType const & c) {return(c.Building == NULL || c.Is_Vehicle_Structure() || c.Type.IsResourceGatherer);}},	// 32 mobile units
	{true, [](CandidateType const & c) {return((c.Building != NULL && c.Building->IsCaptureable) || c.Is_Hut_Of_Broken_Bridge());}},	// 33 capturable
	{false, [](CandidateType const & c) {return(c.Leader.Distance(&c.Object) <= c.Leader.Threat_Range(1));}},		// 34 area threats
	{false, [](CandidateType const & c) {return(c.Is_Factory_Of(RTTI_UNITTYPE));}},						// 35 vehicle and naval factories
	{false, [](CandidateType const & c) {return(c.Building != NULL && !c.Building->IsBaseDefense && !c.Is_Vehicle_Structure());}},		// 36 non-defensive structures
	{true, [](CandidateType const & c) {return(c.Is_Hut_Of_Broken_Bridge());}},						// 37 bridge repair huts
};


enum ListUseType {
	LIST_NONE,		// The argument is a kind of target.
	LIST_ANY,		// The argument is a list of [AITargetTypes], and any of its types will do.
	LIST_RANDOM		// As above, but the line picks one of the types by chance.
};

enum OrderType {
	ORDER_CLOSER,
	ORDER_FARTHER,
	ORDER_MORE_THREAT,
	ORDER_LESS_THREAT
};


// What a line looks for.
struct SearchType
{
	ListUseType Use;
	OrderType Order;
	bool IsForAllies;
};


struct AttackLineType
{
	SearchType Search;
	bool IsRepeated;
};

constexpr AttackLineType AttackLines[] = {
	{{LIST_NONE, ORDER_CLOSER, false}, true},
	{{LIST_NONE, ORDER_CLOSER, false}, false},
	{{LIST_ANY, ORDER_CLOSER, false}, true},
	{{LIST_ANY, ORDER_CLOSER, false}, false},
	{{LIST_RANDOM, ORDER_CLOSER, false}, true},
	{{LIST_NONE, ORDER_FARTHER, false}, true},
	{{LIST_NONE, ORDER_FARTHER, false}, false},
	{{LIST_ANY, ORDER_FARTHER, false}, true},
	{{LIST_ANY, ORDER_FARTHER, false}, false},
	{{LIST_RANDOM, ORDER_FARTHER, false}, true},
	{{LIST_NONE, ORDER_MORE_THREAT, false}, true},
	{{LIST_NONE, ORDER_MORE_THREAT, false}, false},
	{{LIST_ANY, ORDER_MORE_THREAT, false}, true},
	{{LIST_ANY, ORDER_MORE_THREAT, false}, false},
	{{LIST_NONE, ORDER_LESS_THREAT, false}, true},
	{{LIST_NONE, ORDER_LESS_THREAT, false}, false},
	{{LIST_ANY, ORDER_LESS_THREAT, false}, true},
	{{LIST_ANY, ORDER_LESS_THREAT, false}, false},
};

constexpr SearchType MoveLines[] = {
	{LIST_NONE, ORDER_CLOSER, false},
	{LIST_ANY, ORDER_CLOSER, false},
	{LIST_RANDOM, ORDER_CLOSER, false},
	{LIST_NONE, ORDER_CLOSER, true},
	{LIST_ANY, ORDER_CLOSER, true},
	{LIST_RANDOM, ORDER_CLOSER, true},
	{LIST_NONE, ORDER_FARTHER, false},
	{LIST_ANY, ORDER_FARTHER, false},
	{LIST_RANDOM, ORDER_FARTHER, false},
	{LIST_NONE, ORDER_FARTHER, true},
	{LIST_ANY, ORDER_FARTHER, true},
	{LIST_RANDOM, ORDER_FARTHER, true},
};


bool Is_Type_Named(TechnoTypeClass const & type, std::string const & name)
{
	return(stricmp(type.Name(), name.c_str()) == 0);
}


std::vector<std::string> const * Named_List(int argument)
{
	return(argument >= 0 && argument < (int)Rule->AITargetTypeLists.size() ? &Rule->AITargetTypeLists[argument] : NULL);
}


// Is the object under the mind control of a house that is no ally of this one?
bool Is_Held_By_Enemy(HouseClass const & house, TechnoClass const & object)
{
	return(object.MindControlledBy != NULL && !house.Is_Ally(object.MindControlledBy->House));
}


/// <summary>
/// The house a team looks for targets of, or NULL for any: its main enemy when the team type or the script line 14004
/// asks for that.
/// </summary>
HouseClass const * Only_Enemy(TeamClass const & team, FootClass const & leader)
{
	int const forced = team.House->EnemyOnlyMode;
	bool const is_enemy_only = forced == -1 ? team.Class->OnlyTargetHouseEnemy : forced == 1;
	return(is_enemy_only ? leader.House->Enemy_House() : NULL);
}


bool Is_Wanted(SearchType const & search, int argument, int picked, CandidateType const & candidate)
{
	if (search.Use == LIST_ANY) {
		return(Is_In_Target_List(candidate.Type, argument));
	}
	if (search.Use == LIST_RANDOM) {
		std::vector<std::string> const * names = Named_List(argument);
		return(names != NULL && picked >= 0 && picked < (int)names->size() && Is_Type_Named(candidate.Type, (*names)[picked]));
	}
	if (argument < 0 || argument >= (int)std::size(TargetKinds)) {
		return(false);
	}
	TargetKindType const & kind = TargetKinds[argument];
	return((kind.IsNeutralAllowed || !candidate.Object.House->Class->IsMultiplayPassive) && kind.Test(candidate));
}


/// <summary>
/// Can the leader reach the object with what it knows: is it no hidden ship it may not aim at, no ship ashore that it may
/// not aim at, and not cloaked out of its house's sight?
/// </summary>
bool Is_Seen_And_Allowed(FootClass const & leader, TechnoClass const & object)
{
	constexpr int NAVAL_UNDERWATER_NEVER = 0;
	constexpr int NAVAL_NONE = 6;
	constexpr int LAND_NOT_OK = 2;

	TechnoTypeClass const & leader_type = *leader.TClass;
	if (object.TClass->IsNaval) {
		if (object.Cloak == CLOAKED && object.TClass->IsUnderwater
			&& (leader_type.NavalTargeting == NAVAL_UNDERWATER_NEVER || leader_type.NavalTargeting == NAVAL_NONE)) {
			return(false);
		}
		if (leader_type.LandTargeting == LAND_NOT_OK && object.Get_Cell_Ptr()->Land_Type() != LAND_WATER) {
			return(false);
		}
	}
	return(object.Cloak != CLOAKED || Map.Is_Sensed(object.Center_Coord(), leader.House));
}


/// <summary>
/// The tests an object has to pass to be attacked, beyond being of the wanted kind.
/// </summary>
/// <param name="is_infiltrator">Does the team carry an engineer or a spy, which need no weapon?</param>
bool Can_Be_Attacked(FootClass const & leader, TechnoClass const & object, bool is_infiltrator)
{
	TechnoTypeClass const & type = *object.TClass;
	if (object.House == leader.House || (leader.House->Is_Ally(&object) && !Is_Held_By_Enemy(*leader.House, object))
		|| object.IsBeingWarpedOut || !type.IsLegalTarget) {
		return(false);
	}
	if (type.IsImmune && !(is_infiltrator && object.RTTI == RTTI_BUILDING)) {
		return(false);
	}
	if (!is_infiltrator) {
		WeaponTypeClass const * weapon = leader.Get_Class_Weapon_Data(leader.What_Weapon_Should_I_Use(const_cast<TechnoClass *>(&object)))->Weapon;
		if (weapon == NULL || weapon->Bullet == NULL || !(object.In_Air() ? weapon->Bullet->IsAntiAircraft : weapon->Bullet->IsAntiGround && !weapon->Bullet->Keys.IsAntiAirOnly)) {
			return(false);
		}
		if (weapon->WarheadPtr != NULL && weapon->WarheadPtr->Versus(object.Targeting_Armor(weapon->WarheadPtr)) == 0.0) {
			return(false);
		}
		if (object.Current_Mission_Control().IsNoThreat || (object.EstimatedHealth <= 0 && leader.TClass->VHPScan == VHP_SCAN_STRONG)) {
			return(false);
		}
	}
	if (leader.RTTI == RTTI_AIRCRAFT) {
		return(true);
	}
	MZoneType const zone = leader.TClass->MZone;
	int const leader_zone = Map.Get_Cell_Zone(leader.Get_Cell(), zone, leader.IsOnBridge);
	return(Zone_Allows_Target(leader, object, leader_zone));
}


/// <summary>
/// The threat of an object by the values of the rules, lessened by its distance.
/// </summary>
double Threat_Of(FootClass const & leader, TechnoClass const & object)
{
	TechnoTypeClass const & type = *object.TClass;
	double threat = type.Risk;
	if (type.SpecialThreatValue > 0) {
		threat += type.SpecialThreatValue * Rule->TargetSpecialThreatCoefficientDefault;
	}
	if (object.House->Enemy == leader.House->HeapID) {
		threat += Rule->EnemyHouseThreatBonus;
	}
	threat += object.Strength * (1 - object.HealthRatio);
	return(threat * 128.0 / (leader.Distance(&object) / (double)CELL_LEPTON_W + 1.0));
}


/// <summary>
/// Finds the object the line wants that comes first in its order. The first of equal ones wins.
/// </summary>
TechnoClass * Find_Target(TeamClass const & team, FootClass const & leader, SearchType const & search, int argument, bool is_attack, bool is_infiltrator)
{
	HouseClass const * const only = search.IsForAllies ? NULL : Only_Enemy(team, leader);
	bool const is_by_threat = search.Order == ORDER_MORE_THREAT || search.Order == ORDER_LESS_THREAT;
	bool const is_highest_first = search.Order == ORDER_FARTHER || search.Order == ORDER_MORE_THREAT;

	TechnoClass * best = NULL;
	double best_value = 0;
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass * object = Technos[index];
		if (object == &leader || !Phobos_Is_Available(object) || (only != NULL && object->House != only)) {
			continue;
		}
		BuildingTypeClass const * building = object->RTTI == RTTI_BUILDING ? static_cast<BuildingTypeClass const *>(object->TClass) : NULL;
		if ((building != NULL && building->IsInvisibleInGame)
			|| !Is_Wanted(search, argument, team.Phobos.PickedType, CandidateType{*object, *object->TClass, building, leader})) {
			continue;
		}
		if (is_attack ? !Can_Be_Attacked(leader, *object, is_infiltrator) : search.IsForAllies != leader.House->Is_Ally(object)) {
			continue;
		}
		if (!Is_Seen_And_Allowed(leader, *object)) {
			continue;
		}

		double value = is_by_threat ? Threat_Of(leader, *object) : leader.Distance(object);
		if (is_by_threat && leader.TClass->VHPScan == VHP_SCAN_NORMAL) {
			if (object->EstimatedHealth <= 0) {
				value /= 2;
			} else if (object->EstimatedHealth <= object->TClass->MaxStrength / 2) {
				value *= 2;
			}
		}
		if (best == NULL || (is_highest_first ? value > best_value : value < best_value)) {
			best = object;
			best_value = value;
		}
	}
	return(best);
}


/// <summary>
/// Picks the type that a random line goes for, among those of its list that the other side, or for a friendly move the
/// own side, has on the map. A type is the likelier the more objects there are of it.
/// </summary>
/// <returns>Whether there is a type to go for; always for the lines that do not pick one.</returns>
bool Pick_Type(TeamClass & team, SearchType const & search, int argument)
{
	int & picked = team.Phobos.PickedType;
	if (search.Use != LIST_RANDOM) {
		picked = -1;
		return(true);
	}
	std::vector<std::string> const * names = Named_List(argument);
	if (names == NULL || team.Member == NULL) {
		return(false);
	}
	if (picked >= 0) {
		return(true);
	}

	HouseClass const & house = *team.Member->House;
	std::vector<int> present;
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass const & object = *Technos[index];
		if (!Phobos_Is_Available(&object)) {
			continue;
		}
		bool const is_ally = house.Is_Ally(&object);
		if (search.IsForAllies ? !is_ally : (is_ally && !Is_Held_By_Enemy(house, object))) {
			continue;
		}
		auto const found = std::find_if(names->begin(), names->end(), [&object](std::string const & name) { return(Is_Type_Named(*object.TClass, name)); });
		if (found != names->end()) {
			present.push_back((int)(found - names->begin()));
		}
	}
	if (present.empty()) {
		return(false);
	}
	picked = present[Random_Pick(0, (int)present.size() - 1)];
	return(true);
}


/// <summary>
/// Ends the line the team is on, with what it remembers for the line alone.
/// </summary>
void End_Line(TeamClass & team)
{
	team.Phobos.PickedType = -1;
	team.Phobos.WaitTries = 0;
	team.Phobos.WaitTimer = 0;
	team.IsNextMission = true;
}


/// <summary>
/// Has a team without a target look again a second later while the script line 12000 allows it, or else ends the line.
/// </summary>
void Wait_Or_End(TeamClass & team)
{
	PhobosTeamState & state = team.Phobos;
	if (state.WaitTries == 0) {
		End_Line(team);
		return;
	}
	if (state.WaitTries > 0) {
		state.WaitTries--;
	}
	state.PickedType = -1;
	state.WaitTimer = WAIT_FRAMES;
}


// Does the test hold for one of the members that are alive and on the map?
template<typename TEST>
bool Has_Member(TeamClass const & team, TEST const & test)
{
	for (FootClass const * member = team.Member; member != NULL; member = member->Member) {
		if (Phobos_Is_Available(member) && test(*member)) {
			return(true);
		}
	}
	return(false);
}


// Is a member an aircraft on the ground that has to reload before it can go anywhere?
bool Has_Aircraft_Reloading(TeamClass const & team)
{
	return(Has_Member(team, [](FootClass const & member) {
		return(member.RTTI == RTTI_AIRCRAFT && !member.In_Air()
			&& static_cast<AircraftTypeClass const *>(member.TClass)->IsAirportBound && member.Ammo < member.TClass->MaxAmmo);
	}));
}


bool Is_Armed(TechnoClass const & object)
{
	return(object.Get_Primary_Weapon() != NULL || object.Get_Secondary_Weapon() != NULL);
}


// Does an engineer or a spy belong to the team?
bool Has_Infiltrator(TeamClass const & team)
{
	return(Has_Member(team, [](FootClass const & member) {
		if (member.RTTI != RTTI_INFANTRY) {
			return(false);
		}
		InfantryTypeClass const & type = *static_cast<InfantryClass const &>(member).Class;
		return(type.IsEngineer || (type.IsAgent && type.IsCapture));
	}));
}


bool Has_Armed_Member(TeamClass const & team)
{
	return(Has_Member(team, [](FootClass const & member) { return(Is_Armed(member)); }));
}


bool Can_Aim_At(TechnoClass const & object, bool is_airborne)
{
	for (WeaponTypeClass const * weapon : {object.Get_Primary_Weapon(), object.Get_Secondary_Weapon()}) {
		if (weapon != NULL && weapon->Bullet != NULL && (is_airborne ? weapon->Bullet->IsAntiAircraft : weapon->Bullet->IsAntiGround && !weapon->Bullet->Keys.IsAntiAirOnly)) {
			return(true);
		}
	}
	return(false);
}


// Can the leader, or a soldier that fires out of it, still attack the team's target?
bool Is_Target_Good(FootClass const & leader, TechnoClass const & target, bool is_infiltrator)
{
	if (target.TClass->IsImmune || (leader.House->Is_Ally(&target) && !Is_Held_By_Enemy(*leader.House, target))) {
		return(false);
	}
	bool const is_airborne = target.In_Air();
	if ((is_infiltrator && !is_airborne) || Can_Aim_At(leader, is_airborne)) {
		return(true);
	}
	bool is_aimed_by_passenger = false;
	if (leader.TClass->IsOpenTopped) {
		leader.Cargo.For_Each_Attached([&](FootClass * passenger) { is_aimed_by_passenger |= Can_Aim_At(*passenger, is_airborne); });
	}
	return(is_aimed_by_passenger);
}


bool Is_Bomber(FootClass const & member)
{
	return(member.RTTI == RTTI_INFANTRY && static_cast<InfantryClass const &>(member).Class->IsBomber);
}


// A ship that may not aim at the land stays on guard when the target is there.
bool Is_Bound_To_Water(FootClass & member, TechnoClass const & target)
{
	if (!member.TClass->IsUnderwater || member.TClass->LandTargeting != 2 || target.Get_Cell_Ptr()->Land_Type() == LAND_WATER) {
		return(false);
	}
	member.Assign_Target(NULL);
	member.Assign_Destination(NULL, false);
	Phobos_Order(member, MISSION_GUARD_AREA);
	return(true);
}


/// <summary>
/// Sends a member at a target the team has just picked, each in its own way: engineers capture, spies enter and bombers
/// plant their charge.
/// </summary>
void Start_Attack(FootClass & member, TechnoClass & target)
{
	if (member.TarCom == &target) {
		Phobos_Order(member, MISSION_ATTACK);
		return;
	}
	if (Is_Bound_To_Water(member, target)) {
		return;
	}
	if (member.RTTI == RTTI_UNIT && member.TClass->MaxSpeed == 0 && !member.Is_Close_Enough_With_Selected_Weapon(&target)) {
		return;
	}
	if (member.RTTI == RTTI_AIRCRAFT) {
		if (member.Ammo > 0 && member.HeightAGL <= 0) {
			member.Assign_Destination(&target, false);
			Phobos_Order(member, MISSION_ATTACK);
		}
		member.Assign_Target(&target);
		return;
	}
	member.Assign_Target(&target);

	MissionType mission = MISSION_ATTACK;
	if (member.RTTI == RTTI_INFANTRY) {
		InfantryTypeClass const & type = *static_cast<InfantryClass const &>(member).Class;
		if (type.IsBomber) {
			mission = MISSION_SABOTAGE;
		} else if (type.IsCapture && type.IsAgent) {
			mission = MISSION_ENTER;
		} else if (type.IsEngineer) {
			mission = MISSION_CAPTURE;
		}
	}
	Phobos_Order(member, mission);
}


/// <summary>
/// Keeps a member at the team's target.
/// </summary>
/// <returns>Whether it can go on; a ship may find its target ashore.</returns>
bool Keep_Attacking(FootClass & member, TechnoClass & target)
{
	if (Is_Bound_To_Water(member, target)) {
		return(false);
	}
	if (member.RTTI == RTTI_AIRCRAFT) {
		if (static_cast<AircraftTypeClass const *>(member.TClass)->IsAirportBound && member.Ammo > 0 && member.TarCom != &target && !member.In_Air()) {
			member.Assign_Target(&target);
		} else if (member.CurrentMission != MISSION_ATTACK && member.CurrentMission != MISSION_ENTER) {
			if (member.Ammo > 0) {
				if (member.TarCom != &target) {
					member.Assign_Target(&target);
				}
				Phobos_Order(member, MISSION_ATTACK);
			} else {
				member.Enter_Idle_Mode(false, true);
			}
		}
		return(true);
	}
	if (Is_Bomber(member)) {
		if (member.CurrentMission != MISSION_SABOTAGE) {
			Phobos_Order(member, MISSION_SABOTAGE);
		}
		return(true);
	}
	if (member.TarCom != &target) {
		member.Assign_Target(&target);
	}
	if (member.CurrentMission != MISSION_ATTACK && member.CurrentMission != MISSION_UNLOAD && member.CurrentMission != MISSION_DECONSTRUCTION
		&& member.CurrentMission != MISSION_CAPTURE && member.CurrentMission != MISSION_ENTER) {
		member.Assign_Mission(MISSION_ATTACK);
	}
	return(true);
}


/// <summary>
/// Pays the reward of the script line 14000 when a member has destroyed the target.
/// </summary>
/// <returns>Whether one has.</returns>
bool Take_Kill(TeamClass & team)
{
	PhobosTeamState & state = team.Phobos;
	if (!state.IsTargetKilled) {
		return(false);
	}
	state.IsTargetKilled = false;
	team.Target = NULL;
	if (state.WeightReward > 0) {
		AITriggerTypeClass::Change_Weight_Of_Team(team.Class, state.WeightReward);
		state.WeightReward = 0;
	}
	return(true);
}


TechnoClass * Team_Target(TeamClass & team)
{
	TechnoClass * target = Dynamic_Cast<TechnoClass *>(team.Target);
	if (!Phobos_Is_Available(target)) {
		team.Target = NULL;
		return(NULL);
	}
	return(target);
}


void Log_Target(TeamClass const & team, TechnoClass const & target, char const * what)
{
	if (TeamClass::TraceScripts) {
		Cell const cell = target.Center_Coord().As_Cell();
		DebugString("TEAMTRACE frame %d team %s %p %s %s at %d,%d\n", Frame, team.Class->Name(), (void const *)&team, what, target.TClass->Name(), cell.X, cell.Y);
	}
}


/// <summary>
/// Has the members that are far from the target keep going.
/// </summary>
/// <returns>Whether as many are near it as the script line 12002 asks for.</returns>
bool Has_Arrived(TeamClass & team, FootClass const & leader, TechnoClass const & target)
{
	int const near_enough = Phobos_Near_Distance(team);
	bool is_any_near = false;
	bool is_leader_near = false;
	bool are_all_near = true;
	for (FootClass * member = team.Member; member != NULL; member = member->Member) {
		if (!Phobos_Is_Available(member) || member->IsBeingWarpedOut) {
			continue;
		}
		bool const is_aircraft = member->RTTI == RTTI_AIRCRAFT;
		if (member->Distance(target.Center_Coord()) <= near_enough) {
			is_any_near = true;
			is_leader_near |= member == &leader;
			if (is_aircraft && member->Ammo <= 0) {
				member->Enter_Idle_Mode(false, true);
			}
		} else {
			are_all_near = false;
			if (is_aircraft && member->Ammo > 0) {
				member->Assign_Mission(MISSION_MOVE);
			}
		}
	}
	switch (team.Phobos.MoveEnd) {
		case PhobosTeamState::MOVE_END_ANY:
			return(is_any_near);
		case PhobosTeamState::MOVE_END_ALL:
			return(are_all_near);
		default:
			return(is_leader_near);
	}
}


void Start_Move(FootClass & member, TechnoClass const & target)
{
	if (!Phobos_Is_Available(&member) || Is_Bound_To_Water(member, target)) {
		return;
	}
	member.Assign_Target(NULL);
	member.Assign_Destination(NULL, false);
	Phobos_Order(member, MISSION_GUARD);
	member.Assign_Mission(MISSION_MOVE);
	Cell const at = target.Center_Coord().As_Cell();
	Cell const near_by = Map.Nearby_Location(at, member.TClass->Speed, -1, member.TClass->MZone);
	member.Assign_Destination(&Map[near_by != CELL_NONE ? near_by : at], true);
}


void End_Move(TeamClass & team)
{
	team.Phobos.TargetDistance = 0;
	team.Phobos.MoveEnd = PhobosTeamState::MOVE_END_LEADER;
	End_Line(team);
}

}


bool Phobos_Is_Available(TechnoClass const * techno)
{
	return(techno != NULL && techno->IsActive && techno->Strength > 0 && !techno->IsInLimbo && techno->IsLocked && techno->Transporter == NULL);
}


bool Is_In_Target_List(TechnoTypeClass const & type, int index)
{
	std::vector<std::string> const * const names = Named_List(index);
	return(names != NULL && std::any_of(names->begin(), names->end(), [&type](std::string const & name) { return(Is_Type_Named(type, name)); }));
}


FootClass * Phobos_Team_Leader(TeamClass const & team)
{
	FootClass * leader = team.Fetch_A_Leader();
	return(Phobos_Is_Available(leader) && (leader->IsInitiated || leader->RTTI == RTTI_AIRCRAFT) ? leader : NULL);
}


void Phobos_Order(FootClass & member, MissionType mission)
{
	member.Assign_Mission(mission);
	member.Commence();
}


int Phobos_Near_Distance(TeamClass const & team)
{
	return(team.Phobos.TargetDistance > 0 ? team.Phobos.TargetDistance * CELL_LEPTON_W : Rule->CloseEnoughDistance);
}


void Note_Phobos_Team_Kill(TechnoClass const & killer, TechnoClass const & victim)
{
	TechnoClass const & credited = killer.SpawnOwner != NULL ? *killer.SpawnOwner : killer;
	if (credited.Is_Foot()) {
		TeamClass * team = static_cast<FootClass const &>(credited).Team;
		if (team != NULL && team->Target == &victim) {
			team->Phobos.IsTargetKilled = true;
		}
	}
}


void Run_Phobos_Attack_Line(TeamClass & team, int number, int argument, bool is_next)
{
	AttackLineType const & line = AttackLines[number];
	if (is_next) {
		team.Phobos.IsTargetKilled = false;
	}
	if (team.Phobos.WaitTimer != 0) {
		return;
	}
	TechnoClass * target = Team_Target(team);
	if (Take_Kill(team)) {
		target = NULL;
		if (!line.IsRepeated) {
			for (FootClass * member = team.Member; member != NULL; member = member->Member) {
				if (member->RTTI == RTTI_AIRCRAFT) {
					member->Assign_Target(NULL);
					Phobos_Order(*member, MISSION_GUARD);
				}
			}
			End_Line(team);
			return;
		}
	}

	FootClass * const leader = Phobos_Team_Leader(team);
	bool const is_infiltrator = Has_Infiltrator(team);
	if (leader == NULL || Has_Aircraft_Reloading(team) || (!is_infiltrator && !Has_Armed_Member(team))) {
		End_Line(team);
		return;
	}

	if (target == NULL) {
		if (Pick_Type(team, line.Search, argument)) {
			target = Find_Target(team, *leader, line.Search, argument, true, is_infiltrator);
		}
		if (target == NULL) {
			Wait_Or_End(team);
			return;
		}
		Log_Target(team, *target, "attacks");
		team.Target = target;
		team.Phobos.WaitTries = 0;
		for (FootClass * member = team.Member; member != NULL; member = member->Member) {
			if (member->IsActive && member->Strength > 0 && !member->IsInLimbo && member != target) {
				Start_Attack(*member, *target);
			}
		}
		return;
	}

	if (!Is_Target_Good(*leader, *target, is_infiltrator)) {
		team.Target = NULL;
		return;
	}
	for (FootClass * member = team.Member; member != NULL; member = member->Member) {
		if (Phobos_Is_Available(member) && member != target && !Keep_Attacking(*member, *target)) {
			End_Line(team);
			return;
		}
	}
}


void Run_Phobos_Move_Line(TeamClass & team, int number, int argument)
{
	SearchType const & search = MoveLines[number];
	if (team.Phobos.WaitTimer != 0) {
		return;
	}
	FootClass * const leader = Phobos_Team_Leader(team);
	if (leader == NULL || Has_Aircraft_Reloading(team)) {
		End_Move(team);
		return;
	}

	TechnoClass * target = Team_Target(team);
	if (target != NULL) {
		if (Has_Arrived(team, *leader, *target)) {
			End_Move(team);
		}
		return;
	}
	if (Pick_Type(team, search, argument)) {
		target = Find_Target(team, *leader, search, argument, false, false);
	}
	if (target == NULL) {
		Wait_Or_End(team);
		if (team.IsNextMission) {
			End_Move(team);
		}
		return;
	}
	Log_Target(team, *target, "moves to");
	team.Target = target;
	team.Phobos.WaitTries = 0;
	for (FootClass * member = team.Member; member != NULL; member = member->Member) {
		Start_Move(*member, *target);
	}
}
