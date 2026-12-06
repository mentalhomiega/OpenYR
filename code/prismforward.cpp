/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "prismforward.h"

#include "armortypes.h"
#include "building.h"
#include "builtype.h"
#include "ccini.h"
#include "ccrand.h"
#include "dbgprint.h"
#include "ebolt.h"
#include "findmake.h"
#include "globals.h"
#include "house.h"
#include "laser.h"
#include "objectkeyrules.h"
#include "radbeam.h"
#include "_rules.h"
#include "rules.h"
#include "simmath.h"
#include "voc.h"
#include "weapon.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <utility>


void PrismForwardingKeys::Read(CCINIClass const & ini, char const * section)
{
	if (ini.Is_Present(section, "PrismForwarding")) {
		Role = PrismRules::Parse_Role(ini.Get_String(section, "PrismForwarding"), Role);
	}
	if (ini.Is_Present(section, "PrismForwarding.Targets")) {
		Targets = ObjectKeyRules::Split_List(ini.Get_String(section, "PrismForwarding.Targets"));
	}
	MaxFeeds = ini.Get_Int(section, "PrismForwarding.MaxFeeds", MaxFeeds);
	MaxChainLength = ini.Get_Int(section, "PrismForwarding.MaxChainLength", MaxChainLength);
	MaxNetworkSize = ini.Get_Int(section, "PrismForwarding.MaxNetworkSize", MaxNetworkSize);
	if (ini.Is_Present(section, "PrismForwarding.SupportModifier")) {
		SupportModifier = ini.Get_Float(section, "PrismForwarding.SupportModifier", SupportModifier);
		IsSupportModifierSet = true;
	}
	DamageAdd = ini.Get_Int(section, "PrismForwarding.DamageAdd", DamageAdd);
	IsToAllies = ini.Get_Bool(section, "PrismForwarding.ToAllies", IsToAllies);
	IsBreakSupport = ini.Get_Bool(section, "PrismForwarding.BreakSupport", IsBreakSupport);
	ChargeDelay = ini.Get_Int(section, "PrismForwarding.ChargeDelay", ChargeDelay);
	Intensity = ini.Get_Int(section, "PrismForwarding.Intensity", Intensity);
	SupportWeapon = TGet_Class(ini, section, "PrismForwarding.SupportWeapon", SupportWeapon);
	EliteSupportWeapon = TGet_Class(ini, section, "PrismForwarding.EliteSupportWeapon", EliteSupportWeapon);
}


namespace {

PrismForwardingKeys const & Keys(BuildingClass const * tower)
{
	return(tower->Class->PrismForwarding);
}


WeaponTypeClass const * Support_Weapon(BuildingClass const * tower)
{
	PrismForwardingKeys const & keys = Keys(tower);
	if (tower->Veterancy.Is_Elite() && keys.EliteSupportWeapon != nullptr) {
		return(keys.EliteSupportWeapon);
	}
	return(keys.SupportWeapon);
}


// The art's AlternateFLH0, or AlternateFLH1 while elite; one left at 0,0,0 or unset gives the primary weapon's mounting.
Coord Support_Origin(BuildingClass const * tower)
{
	bool const elite = tower->Veterancy.Is_Elite();
	std::vector<TPoint3D<int>> const & seats = tower->Class->AlternativeFLH;
	size_t const seat = elite ? 1 : 0;
	if (seat < seats.size()) {
		TPoint3D<int> const flh = seats[seat];
		bool const unset = flh == TPoint3D<int>(0, 0, 0) || flh == tower->Class->Weapons[0].FireFLH;
		if (!unset) {
			return(tower->TechnoClass::Turret_Coord(-1 - (int)seat));
		}
	}
	return(tower->Turret_Coord(0));
}


double Support_Modifier(BuildingClass const * tower)
{
	PrismForwardingKeys const & keys = Keys(tower);
	double const modifier = keys.IsSupportModifierSet ? keys.SupportModifier : Rule->PrismSupportModifier / 100.0;
	return(modifier * Rule->PrismSupportScale / 100.0);
}


bool Supports_Type(BuildingClass const * supporter, BuildingTypeClass const * type)
{
	std::vector<std::string> const & targets = Keys(supporter).Targets;
	if (targets.empty()) {
		return(supporter->Class == type);
	}
	for (std::string const & name : targets) {
		if (stricmp(name.c_str(), type->Name()) == 0) {
			return(true);
		}
	}
	return(false);
}


// The straight line between the two towers' positions, as the stock network measures it (0x44B3E4).
int Tower_Distance(BuildingClass const * a, BuildingClass const * b)
{
	double const dx = (double)(a->PositionCoord.X - b->PositionCoord.X);
	double const dy = (double)(a->PositionCoord.Y - b->PositionCoord.Y);
	double const dz = (double)(a->PositionCoord.Z - b->PositionCoord.Z);
	return((int)Sim_Sqrt(dx * dx + dy * dy + dz * dz));
}


// Whether the supporter reaches the tower it would feed: within its support weapon's Range and outside its MinimumRange,
// where a Range of -2 cells reaches any distance; without a support weapon, its primary weapon's range plus a cell.
bool In_Support_Range(BuildingClass const * supporter, BuildingClass const * fed)
{
	int const distance = Tower_Distance(supporter, fed);
	WeaponTypeClass const * weapon = Support_Weapon(supporter);
	if (weapon == nullptr) {
		return(distance <= supporter->Weapon_Range(0) + CELL_LEPTON);
	}
	if (distance < weapon->MinimumRange) {
		return(false);
	}
	return(weapon->Range == -2 * CELL_LEPTON || distance <= weapon->Range);
}


bool May_Support(BuildingClass const * supporter, BuildingClass const * fed, BuildingClass const * master)
{
	if (!supporter->IsActive || supporter->IsInLimbo || supporter->Strength <= 0) return(false);
	if (!PrismRules::Supports(supporter->Prism_Role())) return(false);
	if (supporter->Arm > 0 || supporter->PrismDelay != 0 || supporter->PrismStage != BuildingClass::PRISM_IDLE) return(false);
	if (supporter->DrainingMe != NULL || supporter->Mission == MISSION_ATTACK) return(false);
	if (supporter->CurrentMission == MISSION_CONSTRUCTION || supporter->CurrentMission == MISSION_DECONSTRUCTION) return(false);
	if (supporter->House != fed->House) {
		// An allied supporter must be allied with the tower it feeds and with the firing tower.
		if (!Keys(supporter).IsToAllies || !supporter->House->Is_Ally(fed->House) || !supporter->House->Is_Ally(master->House)) return(false);
	}
	return(Supports_Type(supporter, fed->Class) && In_Support_Range(supporter, fed));
}

}


bool BuildingClass::Uses_Ares_Prism(void) const
{
	return(Are_Ares_Rules() && Prism_Role() != PRISM_ROLE_NO);
}


PrismRoleType BuildingClass::Prism_Role(void) const
{
	PrismRoleType const role = Class->PrismForwarding.Role;
	if (role != PRISM_ROLE_DEFAULT) {
		return(role);
	}
	return(Rule->PrismType != NULL && Class == Rule->PrismType ? PRISM_ROLE_YES : PRISM_ROLE_NO);
}


/// <summary>
/// Gathers the Ares prism network of this firing tower and starts every member charging (Ares PrismForwarding).
/// The towers that may feed a member are enlisted together, nearest first, level after level from this tower,
/// within each member's MaxFeeds and MaxChainLength and this tower's MaxNetworkSize. The farthest members start
/// first and this tower last, ChargeDelay frames apart for each link.
/// </summary>
/// <param name="weapon">The weapon this tower fires when its charge is over.</param>
void BuildingClass::Ares_Prism_Charge(int weapon)
{
	struct Member {
		BuildingClass * Tower;
		int FedIndex;
		int Depth;
		int Height;
	};
	std::vector<Member> network = {{this, -1, 0, 0}};
	int const network_limit = PrismRules::Limit(Class->PrismForwarding.MaxNetworkSize, Rule->PrismSupportMax);

	for (size_t at = 0; at < network.size(); at++) {
		BuildingClass * const fed = network[at].Tower;
		PrismForwardingKeys const & keys = Keys(fed);
		if (keys.MaxChainLength >= 0 && network[at].Depth >= keys.MaxChainLength) {
			continue;
		}

		std::vector<std::pair<int, BuildingClass *>> candidates;
		for (int index = 0; index < Buildings.Count(); index++) {
			BuildingClass * const other = Buildings[index];
			bool const member = std::any_of(network.begin(), network.end(), [other](Member const & m) {return(m.Tower == other);});
			if (!member && May_Support(other, fed, this)) {
				candidates.emplace_back(Tower_Distance(other, fed), other);
			}
		}
		std::stable_sort(candidates.begin(), candidates.end(), [](auto const & a, auto const & b) {return(a.first < b.first);});

		int const feed_limit = PrismRules::Limit(keys.MaxFeeds, Rule->PrismSupportMax);
		int feeds = 0;
		for (auto const & candidate : candidates) {
			if (!PrismRules::Within((int)network.size() - 1, network_limit) || !PrismRules::Within(feeds, feed_limit)) {
				break;
			}
			network.push_back({candidate.second, (int)at, network[at].Depth + 1, 0});
			feeds++;
		}
	}

	int deepest = 0;
	for (Member const & member : network) {
		deepest = std::max(deepest, member.Depth);
	}

	// Every feeder follows the tower it feeds, so walking back gives each tower the longest chain behind it.
	for (size_t index = network.size() - 1; index > 0; index--) {
		Member & fed = network[network[index].FedIndex];
		fed.Height = std::max(fed.Height, network[index].Height + 1);
	}
	int const intensity = Class->PrismForwarding.Intensity;
	bool const supported = network.size() > 1;

	PrismDamageAdd = 0;
	PrismModifierSum = 0.0;
	for (size_t index = 1; index < network.size(); index++) {
		Member const & member = network[index];
		PrismDamageAdd += Keys(member.Tower).DamageAdd;
		PrismModifierSum += Support_Modifier(member.Tower);
		member.Tower->PrismTargetCoord = network[member.FedIndex].Tower->Turret_Coord(0);
		member.Tower->PrismBeamBoost = PrismRules::Beam_Boost(intensity, member.Height, false, supported);
		member.Tower->Start_Delayed_Fire(PRISM_SLAVE, PrismRules::Chain_Wait(deepest, member.Depth, Keys(member.Tower).ChargeDelay));
	}
	SupportingPrisms = (int)network.size() - 1;
	PrismBeamBoost = PrismRules::Beam_Boost(intensity, network[0].Height, true, supported);
	DebugString("Prism: tower at %d,%d gathers %d supporting in %d links, beam +%d\n", Get_Cell().X, Get_Cell().Y, SupportingPrisms, deepest, PrismBeamBoost);

	// The weapon to fire is kept in the target coordinate, which only a supporting tower uses.
	PrismTargetCoord = Coord(weapon, 0, 0);
	Start_Delayed_Fire(PRISM_MASTER, PrismRules::Chain_Wait(deepest, 0, Class->PrismForwarding.ChargeDelay));
}


/// <summary>
/// Fires the support beam of an Ares prism network member at the tower it feeds, from its support weapon's laser,
/// electric bolt or radiation beam, or else the stock house-colored laser, and rests it for the weapon's ROF or
/// [General] PrismSupportDelay. A member with PrismForwarding.BreakSupport=yes that can fire at a target of its
/// own fires at it instead.
/// </summary>
void BuildingClass::Ares_Prism_Support(void)
{
	if (Class->PrismForwarding.IsBreakSupport && PrismRules::Fires(Prism_Role()) && TarCom != NULL) {
		int const weapon = What_Weapon_Should_I_Use(TarCom);
		if (Can_Fire(TarCom, weapon) == FIRE_OK) {
			PrismBeamBoost = 0;
			Fire_At(TarCom, weapon);
			SupportingPrisms = 0;
			return;
		}
	}

	WeaponTypeClass const * weapon = Support_Weapon(this);
	Coord const origin = Support_Origin(this);
	if (weapon == nullptr) {
		LaserDrawClass * beam = new LaserDrawClass(origin, PrismTargetCoord, 0, House->Laser_Color(), RGBClass(0, 0, 0), RGBClass(0, 0, 0), Rule->PrismSupportDuration, false, true, 1.0f, 0.0f);
		beam->IsHouseColor = true;
		beam->Thickness = 3 + PrismBeamBoost;
		Arm = Rule->PrismSupportDelay;
	} else {
		// A laser wins over a bolt and a bolt over a radiation beam, as when a weapon fires.
		if (weapon->IsLaser) {
			RGBClass inner;
			RGBClass outer;
			Weapon_Beam_Colors(weapon, House, inner, outer);
			LaserDrawClass * beam = new LaserDrawClass(origin, PrismTargetCoord, 0, inner, outer, weapon->LaserOuterSpread, weapon->LaserDuration, false, true, 1.0f, 0.0f);
			beam->IsHouseColor = weapon->IsHouseColor;
			beam->CoreThickness = weapon->LaserThickness;
			beam->Thickness = (weapon->IsHouseColor ? std::max(1, weapon->LaserThickness) : beam->Thickness) + PrismBeamBoost;
		} else if (weapon->IsElectricBolt) {
			EBoltClass::Fire_For_Weapon(weapon, origin, PrismTargetCoord, 0);
		} else if (weapon->IsRadBeam) {
			RadBeamClass::Fire(origin, PrismTargetCoord, Rad_Beam_Color(weapon, House, Rule->RadColor), weapon->BeamDuration, weapon->BeamAmplitude);
		}
		if (weapon->Sound.Count() > 0) {
			Sound_Effect((VocType)weapon->Sound[Sim_Random_Pick(0, weapon->Sound.Count() - 1)], Center_Coord());
		}
		Arm = weapon->ROF;
	}
	SupportingPrisms = 0;
	PrismBeamBoost = 0;
}
