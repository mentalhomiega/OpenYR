/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "ra2overlay.h"

#include "ini.h"
#include "strutil.h"

#include <algorithm>
#include <string_view>

namespace
{

char const * const SectionNames = "RedAlert2.SectionNames";
char const * const OriginalValues = "RedAlert2.OriginalValues";
char const * const Player = "RedAlert2.Player";


bool Mod_Sets(std::vector<INIClass const *> const & mods, char const * section, char const * key)
{
	return(std::any_of(mods.begin(), mods.end(), [section, key](INIClass const * mod) { return(mod->Is_Present(section, key)); }));
}

}


void RA2_Overlay_Combine(RA2OverlaySourcesType const & sources, INIClass & result)
{
	INIClass const & overlay = sources.Overlay;

	for (int index = 0; index < overlay.Section_Count(); index++) {
		char const * const section = overlay.Section_Name(index);
		if (Equals_No_Case(section, SectionNames) || Equals_No_Case(section, OriginalValues) || Equals_No_Case(section, Player)) {
			continue;
		}
		for (int entry = 0; entry < overlay.Entry_Count(section); entry++) {
			char const * const key = overlay.Get_Entry(section, entry);
			if (!Mod_Sets(sources.Mods, section, key)) {
				result.Put_String(section, key, overlay.Get_String(section, key).c_str());
			}
		}
	}

	for (int index = 0; index < overlay.Entry_Count(OriginalValues); index++) {
		char const * const section = overlay.Get_Entry(OriginalValues, index);
		std::string const keys = overlay.Get_String(OriginalValues, section);
		for (std::string_view part : Split_Views(keys, ',')) {
			std::string const key(Trim_Chars(part, TRIM_SPACE_TAB));
			if (!key.empty() && sources.Original.Is_Present(section, key.c_str()) && !Mod_Sets(sources.Mods, section, key.c_str())) {
				result.Put_String(section, key.c_str(), sources.Original.Get_String(section, key.c_str()).c_str());
			}
		}
	}

	for (int index = 0; index < overlay.Entry_Count(SectionNames); index++) {
		char const * const old_name = overlay.Get_Entry(SectionNames, index);
		std::string const name = overlay.Get_String(SectionNames, old_name);
		for (int entry = 0; !name.empty() && entry < sources.Map.Entry_Count(old_name); entry++) {
			char const * const key = sources.Map.Get_Entry(old_name, entry);
			result.Put_String(name.c_str(), key, sources.Map.Get_String(old_name, key).c_str());
		}
	}
}


std::set<std::string> RA2_Overlay_Buildable(RA2OverlaySourcesType const & sources)
{
	std::set<std::string> buildable;
	if (sources.Overlay.Get_Bool(Player, "NewTypes", true)) {
		return(buildable);
	}

	INIClass const & rules = sources.Original;
	for (char const * list : {"InfantryTypes", "VehicleTypes", "AircraftTypes", "BuildingTypes"}) {
		for (int index = 0; index < rules.Entry_Count(list); index++) {
			std::string const type = rules.Get_String(list, rules.Get_Entry(list, index));
			if (rules.Get_Int(type.c_str(), "TechLevel", -1) >= 0) {
				buildable.insert(Upper(type));
			}
		}
	}
	return(buildable);
}
