/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "ra2rules.h"

#include "_deploymentconfig.h"
#include "_rules.h"
#include "campaign.h"
#include "ccfile.h"
#include "ccini.h"
#include "dbgprint.h"
#include "deploymentconfig.h"
#include "globals.h"
#include "houstype.h"
#include "mods.h"
#include "ra2overlay.h"
#include "rawfile.h"
#include "rules.h"
#include "strutil.h"
#include "techtype.h"
#include "ui/uitheme.h"

#include <memory>
#include <set>
#include <string>
#include <vector>

namespace
{

// The files the overlay is worked out from. Loaded is false when no overlay applies to the running mission.
struct OverlayFilesType
{
	bool Loaded = false;
	CCINIClass Overlay;
	CCINIClass Original;
	std::vector<std::unique_ptr<CCINIClass>> Mods;

	OverlayFilesType(void);
	RA2OverlaySourcesType Sources(CCINIClass const & map) const;
};


OverlayFilesType::OverlayFilesType(void)
{
	if (!Scenario_Is_From_RA2() || !DeploymentConfig.Gives_RA2_Mission_Rules()) {
		return;
	}

	std::string const name = UI_Theme_Base_Directory() + "ra2rules.ini";
	RawFileClass overlay(name.c_str());
	if (!overlay.Is_Available()) {
		DebugString("RA2 mission: %s is missing, so the mission runs on the rules as they are.\n", name.c_str());
		return;
	}
	Overlay.Load(overlay, false);

	CCFileClass original(DeploymentConfig.RA2RulesFile.c_str());
	if (original.Is_Available()) {
		Original.Load(original, false);
	}

	for (ModClass const & mod : Active_Mods()) {
		RawFileClass rules(mod.RulesFile.c_str());
		if (!mod.RulesFile.empty() && rules.Is_Available()) {
			Mods.push_back(std::make_unique<CCINIClass>());
			Mods.back()->Load(rules, false);
		}
	}
	Loaded = true;
}


RA2OverlaySourcesType OverlayFilesType::Sources(CCINIClass const & map) const
{
	RA2OverlaySourcesType sources{Overlay, Original, map, {}};
	for (std::unique_ptr<CCINIClass> const & mod : Mods) {
		sources.Mods.push_back(mod.get());
	}
	return(sources);
}

}


void Read_RA2_Mission_Rules(CCINIClass const & map)
{
	OverlayFilesType const files;
	if (!files.Loaded) {
		return;
	}
	CCINIClass rules;
	RA2_Overlay_Combine(files.Sources(map), rules);
	Rule->Addition(rules);
	DebugString("RA2 mission: %d sections of the rules changed.\n", rules.Section_Count());
}


void Limit_RA2_Player_Types(CCINIClass const & map)
{
	OverlayFilesType const files;
	if (!files.Loaded) {
		return;
	}
	std::set<std::string> const buildable = RA2_Overlay_Buildable(files.Sources(map));
	std::string const player = map.Get_String("Basic", "Player");
	HousesType const country = HouseTypeClass::From_Name(map.Get_String(player.c_str(), "Country", player.c_str()).c_str());
	if (buildable.empty() || country == HOUSE_NONE) {
		return;
	}

	int limited = 0;
	for (int index = 0; index < TechnoTypes.Count(); index++) {
		TechnoTypeClass & type = *TechnoTypes[index];
		if (type.Level < 0 || buildable.contains(Upper(type.Name())) || map.Section_Present(type.Name())) {
			continue;
		}
		// -1 stands for no limit, as Country_Mask_Allowed reads it.
		type.ForbiddenHouses = (type.ForbiddenHouses == -1 ? 0 : type.ForbiddenHouses) | (1 << (country & 31));
		limited++;
	}
	DebugString("RA2 mission: %d types are kept from %s, which Red Alert 2 does not let a player build.\n", limited, HouseTypes[country]->Name());
}
