/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include <set>
#include <string>
#include <vector>

class INIClass;

// What ui/ra2rules.ini changes in the rules for a Red Alert 2 mission, worked out from the files alone.

struct RA2OverlaySourcesType
{
	INIClass const & Overlay;               // ui/ra2rules.ini.
	INIClass const & Original;              // Red Alert 2's rules file, or an empty INI when the player has none.
	INIClass const & Map;                   // The mission's map.
	std::vector<INIClass const *> Mods;     // The rules files of the mods in force, whose keys the overlay leaves alone.
};

// Fills result with the rules to read before the map's own: the overlay's values, the original values it asks for, and the map's
// sections of renamed types under their new name. A value a mod sets is left out; the map's own are not.
void RA2_Overlay_Combine(RA2OverlaySourcesType const & sources, INIClass & result);

// The IDs of the object types Red Alert 2's rules list with a TechLevel of 0 or more, which are the only ones the player of its
// missions may build. Empty when the overlay lets the player build everything or there are no original rules.
std::set<std::string> RA2_Overlay_Buildable(RA2OverlaySourcesType const & sources);
