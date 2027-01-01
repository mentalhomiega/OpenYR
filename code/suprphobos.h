/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-only
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
// Adapted from Phobos (https://github.com/Phobos-developers/Phobos), src/Ext/SWType, GPL-3.0-only.

#pragma once

#include <climits>
#include <string>
#include <vector>

#include "coord.h"
#include "phobosrules.h"
#include "typeconvert.h"
#include "typelist.h"

class BuildingClass;
class BuildingTypeClass;
class CCINIClass;
class CRCEngine;
class HouseClass;
class SaveStreamClass;
class SuperClass;
class TechnoClass;
class TechnoTypeClass;
class WarheadTypeClass;
class WeaponTypeClass;


/*
 * The superweapon keys that Phobos adds, as one superweapon type reads them. Apply runs what a shot does besides the
 * effect of the weapon's Type; it works for every Type, and for a weapon whose Type is no known name.
 */
struct PhobosSuperKeys
{
	// The RollChances and RandomWeightsN keys of a list: which of its entries one shot picks.
	struct RandomPick
	{
		void Serialize(SaveStreamClass & stream);

		// The entries of a list of count to use, in order: every one without weights, else what the rolls pick.
		std::vector<int> Choose(size_t count) const;

		std::vector<double> Chances;
		std::vector<std::vector<int>> Weights;
	};

	void Read(CCINIClass const & ini, char const * section);

	// UseWeeds: the charge comes from the weeds that the house has stored, and not from time. Below 0 the amount is WeedCapacity.
	bool IsWeedUsed = false;
	int WeedAmount = -1;
	bool IsWeedTimer = false;
	double WeedReadyShare = 0.9;
	int Weeds_Needed(void) const;
	void Serialize(SaveStreamClass & stream);
	void Compute_CRC(CRCEngine & crc) const;

	// Does a shot do anything by these keys alone?
	bool Has_Effects(void) const;

	// Does the house meet SW.AuxTechnos, SW.NegTechnos and SW.TechLevel?
	bool Is_Available_To(HouseClass const & house) const;

	// Runs every effect of a shot the weapon fired at the cell.
	void Apply(SuperClass & super, Cell const & cell) const;

	// Does the type appear in a SW.AuxTechnos or SW.NegTechnos list of any weapon, so that gaining or losing an object
	// of it can change which weapons a house has?
	static bool Counts_For_Weapons(TechnoTypeClass const * type);

	TypeList<TechnoTypeClass const *> AuxTechnos;
	TypeList<TechnoTypeClass const *> NegTechnos;
	int TechLevel = 0;

	// The sidebar tab the cameo goes to, 0 to 3, or -1 to follow the interface.
	int TabIndex = -1;

	TypeList<BuildingTypeClass const *> LimboTypes;
	std::vector<int> LimboIDs;
	RandomPick LimboPick;
	std::vector<int> LimboKillIDs;
	std::vector<int> LimboKillCounts;
	unsigned LimboKillHouses = PhobosRules::HOUSE_OWNER;

	WarheadTypeClass const * DetonateWarhead = nullptr;
	WeaponTypeClass const * DetonateWeapon = nullptr;
	int DetonateDamage = INT_MIN;
	bool IsDetonateFull = true;
	bool IsDetonateAtFirer = false;

	std::vector<int> Next;
	RandomPick NextPick;
	bool IsNextRealLaunch = true;
	bool IsNextIgnoreInhibitors = false;
	bool IsNextIgnoreDesignators = true;

	std::vector<int> Link;
	RandomPick LinkPick;
	bool IsLinkGrant = false;
	bool IsLinkReady = false;
	bool IsLinkReset = false;
	std::string MessageLinked;
	std::string EvaLinked;

	TypeConvertRules Convert;

	// What the firer, its allies and everybody else read and hear when the weapon fires, in that order.
	enum {AUDIENCE_OWNER, AUDIENCE_ALLIES, AUDIENCE_ENEMIES, AUDIENCE_COUNT};
	std::string MessageActivated[AUDIENCE_COUNT];
	std::string EvaActivated[AUDIENCE_COUNT];

	// EMPulse. The cannon's weapon slot, or below zero for the one it would pick itself, and whether the other EMPulse
	// weapons of the same cannons wait until the first cannon has fired.
	int PulseWeaponIndex = 0;
	bool IsPulseSuspendOthers = false;

	private:
		void Deliver_And_Kill(HouseClass & house) const;
		void Detonate(SuperClass & super, Cell const & cell) const;
		void Launch_Next(SuperClass & super, Cell const & cell) const;
		void Launch_Linked(SuperClass & super) const;
		void Announce(HouseClass const & house) const;
};


// The EMPulse weapon slot a cannon fires for the superweapon it was last given, aimed at the cell.
int Pulse_Weapon_Slot(BuildingClass const & cannon, Cell const & target);

// Puts the other EMPulse weapons that share a cannon with this one on hold, if EMPulse.SuspendOthers asks for it.
void Suspend_Other_Pulses(SuperClass const & super);

// Ends the hold that the weapon with this type number put on others.
void Release_Other_Pulses(HouseClass & house, int type);
