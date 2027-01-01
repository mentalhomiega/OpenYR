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

#include "phobosscenario.h"

#include "ccini.h"
#include "savestream.h"


/// <summary>
/// Reads the map's own keys.
/// </summary>
void PhobosScenarioState::Read(CCINIClass const & ini)
{
	StartingPoints = ini.Get_Int("Header", "NumberStartingPoints", -1);
	Banners.clear();
}


void PhobosScenarioState::Read_Briefing(CCINIClass const & ini, char const * section)
{
	IsBriefingShown = ini.Get_Bool(section, "ShowBriefing", IsBriefingShown);
	BriefingTheme = ini.Get_ThemeType(section, "BriefingTheme", BriefingTheme);
}


void PhobosScenarioState::Serialize(SaveStreamClass & stream)
{
	stream.Serialize(StartingPoints);
	stream.Serialize(IsBriefingShown);
	stream.Serialize(BriefingTheme);
	stream.Serialize(Banners);
}
