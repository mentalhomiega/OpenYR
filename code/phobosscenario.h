/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
// Parts adapted from Phobos (https://github.com/Phobos-developers/Phobos), GPL-3.0-only.

#pragma once

#include "phobosbanner.h"
#include "theme.hh"

#include <vector>

class CCINIClass;
class SaveStreamClass;


/*
 * What a scenario remembers for the map keys and trigger actions of Phobos.
 */
struct PhobosScenarioState
{
	// NumberStartingPoints of the map's [Header], or -1.
	int StartingPoints = -1;

	// ShowBriefing and BriefingTheme: does the mission start with the page of its briefing, and with which music?
	bool IsBriefingShown = false;
	ThemeType BriefingTheme = THEME_NONE;

	// The banners that trigger actions put on the screen, in the order in which they came.
	std::vector<PhobosBanner> Banners;

	void Read(CCINIClass const & ini);

	// Reads the two briefing keys of one section. A key that is missing keeps its value.
	void Read_Briefing(CCINIClass const & ini, char const * section);
	void Serialize(SaveStreamClass & stream);
};
