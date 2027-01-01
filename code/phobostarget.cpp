/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "phobostarget.h"

#include "builtype.h"
#include "building.h"
#include "bullettype.h"
#include "ccini.h"
#include "cell.h"
#include "dbgprint.h"
#include "house.h"
#include "houstype.h"
#include "object.h"
#include "strutil.h"
#include "techno.h"

#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>


unsigned Get_Phobos_Flags(CCINIClass const & ini, char const * section, char const * entry, unsigned fallback, std::span<PhobosRules::FlagName const> names)
{
	std::string const text = ini.Get_String(section, entry);
	if (text.empty()) {
		return(fallback);
	}
	bool ok = true;
	unsigned const flags = PhobosRules::Parse_Flags(text, names, ok);
	if (!ok) {
		DebugString("[%s] %s=%s names something it does not know; those names are ignored.\n", section, entry, text.c_str());
	}
	return(flags);
}


unsigned Get_Phobos_Choice(CCINIClass const & ini, char const * section, char const * entry, unsigned fallback, std::span<PhobosRules::FlagName const> names)
{
	std::string const text = ini.Get_String(section, entry);
	if (text.empty()) {
		return(fallback);
	}
	bool ok = true;
	unsigned const value = PhobosRules::Parse_Choice(text, names, fallback, ok);
	if (!ok) {
		DebugString("[%s] %s=%s is not a value it takes; it is ignored.\n", section, entry, text.c_str());
	}
	return(value);
}


// The trimmed, non-empty items of a comma-separated value, or nothing when the key is absent or empty.
static std::vector<std::string> List_Items(CCINIClass const & ini, char const * section, char const * entry)
{
	return(Split_List(ini.Get_String(section, entry), ',', " \t", true));
}


// The values a key's items give through convert, or fallback when the key is absent or empty.
template <typename Value, typename Convert>
static std::vector<Value> Get_List_Values(CCINIClass const & ini, char const * section, char const * entry, std::vector<Value> const & fallback, Convert convert)
{
	std::vector<std::string> const items = List_Items(ini, section, entry);
	if (items.empty()) {
		return(fallback);
	}
	std::vector<Value> values;
	for (std::string const & item : items) {
		values.push_back(convert(item));
	}
	return(values);
}


std::vector<int> Get_Int_Vector(CCINIClass const & ini, char const * section, char const * entry, std::vector<int> const & fallback)
{
	return(Get_List_Values(ini, section, entry, fallback, [](std::string const & item) {
		return(atoi(item.c_str()));
	}));
}


std::vector<double> Get_Percent_List(CCINIClass const & ini, char const * section, char const * entry, std::vector<double> const & fallback)
{
	return(Get_List_Values(ini, section, entry, fallback, [](std::string const & item) {
		return(item.find('%') != std::string::npos ? atof(item.c_str()) / 100.0 : atof(item.c_str()));
	}));
}


std::vector<int> Get_Switch_List(CCINIClass const & ini, char const * section, char const * entry, std::vector<int> const & fallback)
{
	return(Get_List_Values(ini, section, entry, fallback, [](std::string const & item) {
		char const first = (char)std::toupper((unsigned char)item[0]);
		return(first == 'Y' || first == 'T' || first == '1' ? 1 : 0);
	}));
}


unsigned Get_Area_Fire_Target(CCINIClass const & ini, char const * section, char const * entry, unsigned fallback)
{
	return(Get_Phobos_Choice(ini, section, entry, fallback, PhobosRules::AREA_FIRE_TARGET_NAMES));
}


unsigned Get_Affected_Targets(CCINIClass const & ini, char const * section, char const * entry, unsigned fallback)
{
	return(Get_Phobos_Flags(ini, section, entry, fallback, PhobosRules::TARGET_NAMES));
}


unsigned Get_Affected_Houses(CCINIClass const & ini, char const * section, char const * entry, unsigned fallback)
{
	return(Get_Phobos_Flags(ini, section, entry, fallback, PhobosRules::HOUSE_NAMES));
}


bool Phobos_Cell_Allowed(CellClass const * cell, unsigned allowed, bool explicit_empty, bool bridge_is_land)
{
	if (allowed == PhobosRules::TARGET_ALL || cell == NULL) {
		return(true);
	}
	ObjectClass const * first = cell->Cell_Occupier();
	bool const has_techno = first != NULL && first->As_TechnoClass() != NULL;
	bool const water = cell->Land_Type() == LAND_WATER && !(bridge_is_land && cell->Is_Bridge_Here());
	return(PhobosRules::Cell_Allowed(allowed, has_techno, water, explicit_empty));
}


bool Phobos_Cell_And_Objects_Allowed(CellClass const * cell, unsigned allowed, unsigned houses, HouseClass const * owner, bool explicit_empty, bool bridge_is_land)
{
	if (cell == NULL || !Phobos_Cell_Allowed(cell, allowed, explicit_empty, bridge_is_land)) {
		return(false);
	}
	for (ObjectClass const * object = cell->Cell_Occupier(); object != NULL; object = object->Next) {
		TechnoClass const * techno = object->As_TechnoClass();
		if (techno == NULL) {
			continue;
		}
		if ((owner != NULL && !Phobos_House_Allowed(houses, owner, techno->House)) || !Phobos_Techno_Allowed(techno, allowed)) {
			return(false);
		}
	}
	return(true);
}


bool Phobos_Techno_Allowed(TechnoClass const * techno, unsigned allowed, bool aircraft_separately)
{
	if (allowed == PhobosRules::TARGET_ALL || techno == NULL) {
		return(true);
	}
	PhobosRules::TargetKind kind = PhobosRules::KIND_UNIT;
	switch (techno->What_Am_I()) {
		case RTTI_INFANTRY:
			kind = PhobosRules::KIND_INFANTRY;
			break;
		case RTTI_AIRCRAFT:
			kind = PhobosRules::KIND_AIRCRAFT;
			break;
		case RTTI_BUILDING:
			// A one-cell structure that undeploys into a vehicle counts as a vehicle.
			kind = static_cast<BuildingClass const *>(techno)->Class->Is_Single_Cell_Vehicle() ? PhobosRules::KIND_UNIT : PhobosRules::KIND_BUILDING;
			break;
		default:
			break;
	}
	return(PhobosRules::Techno_Allowed(allowed, kind, aircraft_separately));
}


bool Phobos_House_Allowed(unsigned flags, HouseClass const * owner, HouseClass const * target)
{
	if (flags == PhobosRules::HOUSE_ALL || owner == NULL || target == NULL) {
		return(true);
	}
	bool const neutral = target->Class != NULL && target->Class->IsMultiplayPassive;
	return(PhobosRules::House_Allowed(flags, owner == target, neutral, owner->Is_Ally(target)));
}


bool Phobos_Target_Allowed(AbstractClass const * target, HouseClass const * firer_house, unsigned allowed, unsigned houses)
{
	if (target == NULL || (allowed == PhobosRules::TARGET_ALL && houses == PhobosRules::HOUSE_ALL)) {
		return(true);
	}
	TechnoClass const * techno = target->As_TechnoClass();
	CellClass const * cell = target->As_CellClass();
	ObjectClass const * object = target->As_ObjectClass();
	if (object != NULL && (techno == NULL || !techno->In_Air())) {
		cell = object->Get_Cell_Ptr();
	}
	if (cell != NULL && !Phobos_Cell_Allowed(cell, allowed, true)) {
		return(false);
	}
	if (techno != NULL) {
		if (!Phobos_Techno_Allowed(techno, allowed) || !Phobos_House_Allowed(houses, firer_house, techno->House)) {
			return(false);
		}
	}
	return(true);
}


bool Is_Tunneling(AbstractClass const * target)
{
	TechnoClass const * const techno = target != NULL ? target->As_TechnoClass() : NULL;
	return(techno != NULL && techno->In_Which_Layer() == LAYER_UNDERGROUND);
}


bool Is_Shot_At_Layer(BulletTypeClass const & projectile, TechnoClass const & target)
{
	return(target.In_Air() ? projectile.IsAntiAircraft : projectile.Keys.IsAntiUnderground && Is_Tunneling(&target));
}


// The numbered lists are read until one is absent, and an unnumbered list replaces list 0, as Phobos reads them.
std::vector<std::vector<int>> Get_Random_Weights(CCINIClass const & ini, char const * section, char const * entry, char const * format, std::vector<std::vector<int>> const & fallback)
{
	std::vector<std::vector<int>> weights;
	for (int roll = 0; ; roll++) {
		char key[64];
		snprintf(key, sizeof(key), format, roll);
		std::vector<int> list = Get_Int_Vector(ini, section, key, {});
		if (list.empty()) {
			break;
		}
		weights.push_back(std::move(list));
	}
	std::vector<int> first = Get_Int_Vector(ini, section, entry, {});
	if (!first.empty()) {
		if (weights.empty()) {
			weights.push_back(std::move(first));
		} else {
			weights[0] = std::move(first);
		}
	}
	return(weights.empty() ? fallback : weights);
}
