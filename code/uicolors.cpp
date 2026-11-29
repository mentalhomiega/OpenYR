/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "uicolors.h"

#include "ccini.h"


namespace {

char const * const UI_SETTINGS = "UISettings";

// Sets the color to what the key names; a section without the key leaves it as it was.
void Read_Color(CCINIClass const & ini, char const * key, std::optional<RGBClass> & color)
{
	if (ini.Is_Present(UI_SETTINGS, key)) {
		color = ini.Get_RGBClass(UI_SETTINGS, key, RGBClass());
	}
}

}


/// <summary>
/// Reads the colors the file sets and keeps the ones it leaves out.
/// </summary>
void UIDialogColorsType::Read(CCINIClass const & ini)
{
	Read_Color(ini, "Color.Border1", Border1);
	Read_Color(ini, "Color.Border2", Border2);
}
