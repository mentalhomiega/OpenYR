/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include <optional>
#include <string>
#include <utility>
#include <vector>

class INIClass;

// A menu theme a mod declares under [MenuTheme] in its mod.ini. It layers its colours, art, sounds and font over the modern
// menus' layout and the Bracket frames; it replaces a frame only where the mod gives frame art. Every colour and file is
// optional, and a file that is missing is left out, so the menus keep the default look for it. The manual's mod.ini page
// describes the keys.
struct UIModTheme
{
	// The mod's folder, ending in a separator. Files are found by their name in this folder.
	std::string Folder;

	// The label shown in the log and on the title menu.
	std::string Name;

	// [MenuTheme] Force=: no turns the theme off; yes or nothing leaves it on.
	std::optional<bool> Force;

	// The colours as 0xRRGGBB. Accent is the colour the buttons, frames and selections are made from (the recipe of a tint);
	// Text is the colour of captions and labels, AltText the colour of the text on controls, Panel the fill of the panels,
	// and Disabled the text of a disabled control.
	std::optional<unsigned> Accent;
	std::optional<unsigned> Text;
	std::optional<unsigned> AltText;
	std::optional<unsigned> Panel;
	std::optional<unsigned> Disabled;

	// The names of the files, which lie in the mod's folder. Empty when the key is absent or the file is missing.
	std::string Background;
	std::string MenuArt;
	std::string ButtonArt;
	std::string ButtonHoverArt;
	std::string PanelArt;
	std::string ClickSound;
	std::string HoverSound;
	std::string Font;

	// A picture that shows above the main menu's panel in place of the game's logo. Only its opaque part is drawn, scaled to
	// LogoScale percent of the panel's width (at most 130) with its proportions kept, LogoGap dp above the panel.
	std::string Logo;

	// LogoAlign= left, center or right places the logo against the panel's left edge, centre or right edge; LogoOffset= moves it
	// by x,y dp from there; LogoScale= and LogoGap= are above.
	std::string LogoAlign = "center";
	int LogoOffsetX = 0;
	int LogoOffsetY = 0;
	int LogoScale = 120;
	int LogoGap = 16;

	// The opaque part of the logo picture in pixels (the whole picture when it cannot be read).
	int LogoLeft = 0;
	int LogoTop = 0;
	int LogoWidth = 0;
	int LogoHeight = 0;

	// The name of a game theme (a music track of the mods' theme files) that plays in the menus in place of the game's menu theme.
	// Empty for the game's own. ClientIni's MainMenuTheme gives it when the section does not.
	std::string MenuMusic;

	// How many pixels of the button art and the panel art are edge, the same on all four sides, for the nine-slice.
	int ButtonSlice = 4;
	int PanelSlice = 8;

	// The size in pixels of each picture that loaded, for the log and the checks; zero for one that is missing.
	int ButtonWidth = 0;
	int ButtonHeight = 0;
	int PanelWidth = 0;
	int PanelHeight = 0;

	// Whether the mod gave any key that has an effect.
	bool Is_Empty(void) const;
};

// Reads the [MenuTheme] section of a mod's mod.ini, with the mod's folder. A key naming a CnCNet client file, ClientIni=,
// supplies the colours the section does not give itself. Returns an empty theme when the section is absent.
UIModTheme UI_Mod_Theme_Read(INIClass const & ini, std::string const & folder);

// The theme in force: the one the last active mod declares, unless the mod's Force=no turns it off or the menu style is
// Classic. Null for none.
UIModTheme const * UI_Mod_Theme(void);

// The logo picture of the last active mod whose theme has one, unless its Force=no turns the theme off; empty for none. Unlike
// UI_Mod_Theme it answers in the Classic style, which draws the logo where the title art is missing.
std::string UI_Mod_Theme_Logo(void);

// The --t- colour variables the theme sets over the tint in force, as name and CSS colour.
std::vector<std::pair<std::string, std::string>> UI_Mod_Theme_Tokens(UIModTheme const & theme);

// The style sheet for what the theme draws from files: the backdrop, the title menu's art, the buttons and the panels, and the
// font. Empty when the theme has no such file.
std::string UI_Mod_Theme_Style(UIModTheme const & theme);

// The width and height of a PNG file in a folder, or false when the file is not a readable PNG.
bool UI_Mod_Theme_Picture_Size(std::string const & path, int & width, int & height);
