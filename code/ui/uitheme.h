/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include <string>
#include <utility>
#include <vector>

// Records the folder the UI files are read from, ending in a separator.
void UI_Theme_Set_Directory(std::string const & directory);

// The folder the UI files are read from, ending in a separator.
std::string UI_Theme_Base_Directory(void);

// The folder holding the files of the menu style in force, ending in a separator. A file there
// replaces the shipped UI file of the same name.
std::string UI_Theme_Directory(void);

// The screen size the menu style in force is laid out for; the menus scale with the window
// from it.
float UI_Theme_Reference_Width(void);
float UI_Theme_Reference_Height(void);

// Whether the title picture, Title.PCX, has no art: it is almost all one colour, as a mod's warning screen is. The classic
// style cuts its menu column and bottom bar from that picture, so it draws plain panels in their place while this is true.
// Settled the first time it is asked.
bool UI_Theme_Title_Art_Missing(void);

// The faction tints of the modern menus. The colours of each tint are set by its own sheet. The first three are the
// game's own; a mod adds more in its mod.ini ([Menu] Tints=, see UI_CONSISTENCY.md), which follow in the order the mods name them.
using UIMenuTintType = int;

enum
{
	UI_TINT_ALLIED,
	UI_TINT_SOVIET,
	UI_TINT_YURI,
	UI_TINT_BUILTIN_COUNT
};

// One faction tint.
struct UIMenuTint
{
	// The name the MenuTheme setting is saved under, such as Soviet.
	std::string Id;

	// The name the settings page lists.
	std::string Name;

	// The body class that selects the tint's colours, such as theme-soviet.
	std::string Class;

	// The accent colour as 0xRRGGBB, the one colour a tint added by a mod is made from; zero for the game's own.
	unsigned Accent = 0;

	// A tint a mod added. The game's own take their colours from the tint sheets, a mod's from Tokens.
	bool Custom = false;

	// The picture of the tint's logo, a file of the mod, or empty for the game's own logo.
	std::string Logo;

	// The --t- colour variables of a mod's tint, derived from its accent, as name and CSS colour.
	std::vector<std::pair<std::string, std::string>> Tokens;
};

// The game's own tint at index, which is UI_TINT_ALLIED, UI_TINT_SOVIET or UI_TINT_YURI.
inline UIMenuTint const & UI_Theme_Builtin_Tint(UIMenuTintType tint)
{
	static UIMenuTint const TINTS[UI_TINT_BUILTIN_COUNT] = {
		{"Allied", "Allied", "theme-allied"},
		{"Soviet", "Soviet", "theme-soviet"},
		{"Yuri", "Yuri", "theme-yuri"}
	};
	return(TINTS[tint]);
}

// How many tints there are: the game's three and those the mods in force add.
int UI_Theme_Tint_Count(void);

// The tint at index, which is below UI_Theme_Tint_Count().
UIMenuTint const & UI_Theme_Tint_Info(UIMenuTintType tint);

// The index of the tint with the name, found without regard to case, or -1.
UIMenuTintType UI_Theme_Tint_Find(std::string const & id);

// The tint the modern menus show: the one the MenuTheme setting names, or for Random (and for a name no tint has, such as
// the tint of a mod that is no longer in force) the one drawn the first time it is asked for in this run.
UIMenuTintType UI_Theme_Tint(void);

// Makes UI_Theme_Tint give this tint whatever the setting says, until it is lifted with -1. The loading notice takes the
// tint of the loading screen it stands over with it.
void UI_Theme_Force_Tint(UIMenuTintType tint);

// The tint in force by UI_Theme_Force_Tint, or -1.
UIMenuTintType UI_Theme_Forced_Tint(void);

// The colour variables of a tint made from an accent colour (0xRRGGBB), by the recipe tools/uitheme/make_tokens.py writes the
// game's own tints from, which keeps only the accent's hue.
std::vector<std::pair<std::string, std::string>> UI_Theme_Derive_Tokens(unsigned accent);
