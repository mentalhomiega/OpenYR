/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "ui/uimodtheme.h"


bool UIModTheme::Is_Empty(void) const
{
	return(true);
}


UIModTheme UI_Mod_Theme_Read(INIClass const &, std::string const &)
{
	return(UIModTheme());
}


std::vector<std::pair<std::string, std::string>> UI_Mod_Theme_Tokens(UIModTheme const &)
{
	return(std::vector<std::pair<std::string, std::string>>());
}


std::string UI_Mod_Theme_Style(UIModTheme const &)
{
	return(std::string());
}
