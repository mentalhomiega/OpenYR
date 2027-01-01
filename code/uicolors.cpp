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

#include "palette.h"

#include <cstdio>
#include <initializer_list>


namespace {

char const * const UI_SETTINGS = "UISettings";

int ActiveEntry = -1;

// The kinds of control as the keys spell them, in the order of UIControlKind.
char const * const KIND_NAMES[UI_CONTROL_COUNT] = {
	"Button", "Label", "List", "Checkbox", "Combobox", "Observer", "Groupbox", "Slider", "Edit"};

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
	Read_Color(ini, "Color.Text", Text);
	Read_Color(ini, "Color.Disabled", Disabled);
	for (UIControlKind kind : {UI_CONTROL_BUTTON, UI_CONTROL_LABEL, UI_CONTROL_LIST, UI_CONTROL_CHECKBOX, UI_CONTROL_COMBOBOX, UI_CONTROL_OBSERVER, UI_CONTROL_SLIDER}) {
		char key[48];
		std::snprintf(key, sizeof(key), "Color.%s.Disabled", KIND_NAMES[kind]);
		Read_Color(ini, key, KindDisabled[kind]);
	}
	Read_Color(ini, "Color.Selection", Selection);
	for (UIControlKind kind : {UI_CONTROL_LIST, UI_CONTROL_COMBOBOX, UI_CONTROL_OBSERVER}) {
		char key[48];
		std::snprintf(key, sizeof(key), "Color.%s.Selection", KIND_NAMES[kind]);
		Read_Color(ini, key, KindSelection[kind]);
	}
	for (int kind = 0; kind < UI_CONTROL_COUNT; kind++) {
		char key[48];
		std::snprintf(key, sizeof(key), "Color.%s.Text", KIND_NAMES[kind]);
		Read_Color(ini, key, KindText[kind]);
	}
}


static PaletteClass TextPalette;


void UITextColorScope::Set_Palette(PaletteClass const & palette)
{
	TextPalette = palette;
}


UITextColorScope::UITextColorScope(std::optional<RGBClass> const & color) :
	Previous(ActiveEntry)
{
	if (color.has_value()) {
		ActiveEntry = TextPalette.Closest_Color(*color);
	}
}


UITextColorScope::~UITextColorScope()
{
	ActiveEntry = Previous;
}


int UITextColorScope::Entry(void)
{
	return(ActiveEntry);
}
