/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-only
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
// Adapted from Phobos (https://github.com/Phobos-developers/Phobos), src/New/Type/Affiliated/TypeConvertGroup, GPL-3.0-only.

#include "always.h"

#include "typeconvert.h"

#include "aircraft.h"
#include "airctype.h"
#include "ccini.h"
#include "crc.h"
#include "foot.h"
#include "globals.h"
#include "house.h"
#include "infantry.h"
#include "infatype.h"
#include "phobostarget.h"
#include "savestream.h"
#include "suprkeys.h"
#include "techtype.h"
#include "unit.h"
#include "unittype.h"

#include <cstdio>
#include <string>


namespace {

// Makes a pair from the values of its keys. Returns false without a To.
bool Make_Pair(std::string const & from, std::string const & to, unsigned houses, TypeConvertRules::Pair & pair)
{
	TypeList<TechnoTypeClass const *> target;
	SuperKeyParse::Techno_List(to, target);
	if (target.Count() == 0) {
		return(false);
	}
	pair.To = target[0];
	SuperKeyParse::Techno_List(from, pair.From);
	pair.Houses = houses;
	return(true);
}

}


bool Convert_Foot(FootClass * object, TechnoTypeClass const * to)
{
	if (object == NULL || to == NULL || object->TClass == to || object->TClass->RTTI != to->RTTI) {
		return(false);
	}
	switch (object->RTTI) {
		case RTTI_UNIT:
			return(static_cast<UnitClass *>(object)->Convert_To(static_cast<UnitTypeClass const *>(to)));
		case RTTI_INFANTRY:
			return(static_cast<InfantryClass *>(object)->Convert_To(static_cast<InfantryTypeClass const *>(to)));
		case RTTI_AIRCRAFT:
			return(static_cast<AircraftClass *>(object)->Convert_To(static_cast<AircraftTypeClass const *>(to)));
		default:
			return(false);
	}
}


void TypeConvertRules::Read(CCINIClass const & ini, char const * section, unsigned default_houses)
{
	// AffectedHouses is the former name of AffectsHouse, which overrides it.
	std::vector<Pair> pairs;
	for (int index = 0; ; index++) {
		char from[40];
		char to[40];
		char old_houses[40];
		char houses[40];
		snprintf(from, sizeof(from), "Convert%d.From", index);
		snprintf(to, sizeof(to), "Convert%d.To", index);
		snprintf(old_houses, sizeof(old_houses), "Convert%d.AffectedHouses", index);
		snprintf(houses, sizeof(houses), "Convert%d.AffectsHouse", index);
		Pair pair;
		unsigned const affected = Get_Affected_Houses(ini, section, houses, Get_Affected_Houses(ini, section, old_houses, default_houses));
		if (!Make_Pair(ini.Get_String(section, from), ini.Get_String(section, to), affected, pair)) {
			break;
		}
		pairs.push_back(pair);
	}
	Pair plain;
	unsigned plain_houses = Get_Affected_Houses(ini, section, "Convert.AffectedHouses", default_houses);
	plain_houses = Get_Affected_Houses(ini, section, "Convert.AffectsHouse", plain_houses);
	if (Make_Pair(ini.Get_String(section, "Convert.From"), ini.Get_String(section, "Convert.To"), plain_houses, plain)) {
		if (pairs.empty()) {
			pairs.push_back(plain);
		} else {
			pairs[0] = plain;
		}
	}
	if (!pairs.empty()) {
		Pairs = std::move(pairs);
	}
}


void TypeConvertRules::Apply_To(FootClass * object, HouseClass const * owner) const
{
	for (Pair const & pair : Pairs) {
		if (owner != NULL && !Phobos_House_Allowed(pair.Houses, owner, object->House)) {
			continue;
		}
		if (pair.From.Count() == 0 || pair.From.Is_In_List(object->TClass)) {
			Convert_Foot(object, pair.To);
			return;
		}
	}
}


void TypeConvertRules::Apply_To_All(HouseClass const * owner) const
{
	for (Pair const & pair : Pairs) {
		for (int which = 0; which < std::max(1, pair.From.Count()); which++) {
			TechnoTypeClass const * const from = pair.From.Count() > 0 ? pair.From[which] : NULL;
			for (int index = 0; index < Technos.Count(); index++) {
				TechnoClass * const techno = Technos[index];
				if (techno == NULL || !techno->IsActive || !techno->Is_Foot() || techno->Strength <= 0) {
					continue;
				}
				FootClass * const object = static_cast<FootClass *>(techno);
				if (from == NULL) {
					Apply_To(object, owner);
				} else if (object->TClass == from && (owner == NULL || Phobos_House_Allowed(pair.Houses, owner, object->House))) {
					Convert_Foot(object, pair.To);
				}
			}
		}
	}
}


void TypeConvertRules::Pair::Serialize(SaveStreamClass & stream)
{
	stream.Serialize(From);
	stream.Serialize(To);
	stream.Serialize(Houses);
}


void TypeConvertRules::Serialize(SaveStreamClass & stream)
{
	stream.Serialize(Pairs);
}


void TypeConvertRules::Compute_CRC(CRCEngine & crc) const
{
	for (Pair const & pair : Pairs) {
		crc(pair.From.Count());
		crc(pair.To->Fetch_Heap_ID());
		crc((int)pair.Houses);
	}
}
