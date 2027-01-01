/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
// Parts adapted from Phobos (https://github.com/Phobos-developers/Phobos), GPL-3.0-only.

#include "always.h"

#include "radtype.h"

#include "_rules.h"
#include "ccini.h"
#include "globals.h"
#include "keytable.h"
#include "rules.h"
#include "savestream.h"
#include "strutil.h"
#include "warhead.h"

#include <algorithm>


static char const * const RADIATION = "Radiation";


void RadiationTypes::Read(CCINIClass const & ini)
{
	static char const * const LIST = "RadiationTypes";

	// The ordinary keys of this section are in RulesClass already, and reading them again here only repeats them.
	if (ini.Is_Present(RADIATION)) {
		KeyTable::Read(General, ini, RADIATION);
		IsGlobalDelay = ini.Get_Bool(RADIATION, "UseGlobalRadApplicationDelay", IsGlobalDelay);
	}

	int const count = ini.Entry_Count(LIST);
	for (int index = 0; index < count; index++) {
		std::string const name = ini.Get_String(LIST, ini.Get_Entry(LIST, index));
		if (!name.empty()) {
			Find_Or_Make(ini, name.c_str());
		}
	}
	// A later file, such as a map, can change a type without listing it again.
	for (Type & type : Types) {
		if (ini.Is_Present(type.Name.c_str())) {
			KeyTable::Read(type.Keys, ini, type.Name.c_str());
		}
	}
}


int RadiationTypes::Find_Or_Make(CCINIClass const & ini, char const * name)
{
	if (Equals_No_Case(name, RADIATION)) {
		return(GENERAL);
	}
	for (size_t index = 0; index < Types.size(); index++) {
		if (Equals_No_Case(Types[index].Name, name)) {
			return((int)index);
		}
	}
	Type type;
	type.Name = name;
	if (ini.Is_Present(name)) {
		KeyTable::Read(type.Keys, ini, name);
	}
	Types.push_back(type);
	return((int)Types.size() - 1);
}


RadiationValues RadiationTypes::Values(int type) const
{
	RadiationValues values;
	values.DurationMultiple = Rule->RadDurationMultiple;
	values.ApplicationDelay = Rule->RadApplicationDelay;
	values.BuildingApplicationDelay = General.BuildingApplicationDelay.value_or(0);
	values.BuildingDamageMaxCount = General.BuildingDamageMaxCount.value_or(-1);
	values.LevelMax = Rule->RadLevelMax;
	values.LevelDelay = Rule->RadLevelDelay;
	values.LightDelay = Rule->RadLightDelay;
	values.LevelFactor = Rule->RadLevelFactor;
	values.LightFactor = Rule->RadLightFactor;
	values.TintFactor = Rule->RadTintFactor;
	values.Color = Rule->RadColor;
	values.SiteWarhead = Rule->RadSiteWarhead;
	values.IsWarheadDetonated = General.IsWarheadDetonated.value_or(false);
	values.IsWarheadDetonatedFull = General.IsWarheadDetonatedFull.value_or(true);
	values.IsOwned = General.IsOwned.value_or(false);
	values.IsInvokerKept = General.IsInvokerKept.value_or(false);

	if (type >= 0 && type < (int)Types.size()) {
		RadiationTypeKeys const & keys = Types[type].Keys;
		if (!IsGlobalDelay) {
			values.ApplicationDelay = keys.ApplicationDelay.value_or(values.ApplicationDelay);
			values.BuildingApplicationDelay = keys.BuildingApplicationDelay.value_or(values.BuildingApplicationDelay);
		}
		values.DurationMultiple = keys.DurationMultiple.value_or(values.DurationMultiple);
		values.BuildingDamageMaxCount = keys.BuildingDamageMaxCount.value_or(values.BuildingDamageMaxCount);
		values.LevelMax = keys.LevelMax.value_or(values.LevelMax);
		values.LevelDelay = keys.LevelDelay.value_or(values.LevelDelay);
		values.LightDelay = keys.LightDelay.value_or(values.LightDelay);
		values.LevelFactor = keys.LevelFactor.value_or(values.LevelFactor);
		values.LightFactor = keys.LightFactor.value_or(values.LightFactor);
		values.TintFactor = keys.TintFactor.value_or(values.TintFactor);
		values.Color = keys.Color.value_or(values.Color);
		values.SiteWarhead = keys.SiteWarhead != nullptr ? keys.SiteWarhead : values.SiteWarhead;
		values.IsWarheadDetonated = keys.IsWarheadDetonated.value_or(values.IsWarheadDetonated);
		values.IsWarheadDetonatedFull = keys.IsWarheadDetonatedFull.value_or(values.IsWarheadDetonatedFull);
		values.IsOwned = keys.IsOwned.value_or(values.IsOwned);
		values.IsInvokerKept = keys.IsInvokerKept.value_or(values.IsInvokerKept);
	}
	// Delays of zero would divide by zero; they count as one frame.
	values.LevelDelay = std::max(values.LevelDelay, 1);
	values.LightDelay = std::max(values.LightDelay, 1);
	return(values);
}


bool RadiationTypes::Is_Custom(void) const
{
	return(!Types.empty() || Reaches_Buildings() || General.IsWarheadDetonated.value_or(false) || General.IsOwned.value_or(false)
		|| General.IsInvokerKept.value_or(false));
}


bool RadiationTypes::Reaches_Buildings(void) const
{
	if (General.BuildingApplicationDelay.value_or(0) > 0) {
		return(true);
	}
	return(!IsGlobalDelay && std::ranges::any_of(Types, [](Type const & type) {return(type.Keys.BuildingApplicationDelay.value_or(0) > 0);}));
}


char const * RadiationTypes::Name(int type) const
{
	return(type >= 0 && type < (int)Types.size() ? Types[type].Name.c_str() : RADIATION);
}


void RadiationTypes::Type::Serialize(SaveStreamClass & stream)
{
	stream.Serialize(Name);
	KeyTable::Serialize(Keys, stream);
}


void RadiationTypes::Serialize(SaveStreamClass & stream)
{
	stream.Serialize(IsGlobalDelay);
	stream.Serialize(Types);
	KeyTable::Serialize(General, stream);
}


void RadiationTypes::Detach(void const * target)
{
	for (Type & type : Types) {
		if (type.Keys.SiteWarhead == target) {
			type.Keys.SiteWarhead = nullptr;
		}
	}
	if (General.SiteWarhead == target) {
		General.SiteWarhead = nullptr;
	}
}
