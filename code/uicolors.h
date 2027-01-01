/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "palette.h"
#include "rgb.h"

#include <optional>

class CCINIClass;


/*
 * The kinds of control the Color.<kind>.* keys name. The first six are in the order of their key names.
 */
enum UIControlKind {
	UI_CONTROL_BUTTON,
	UI_CONTROL_LABEL,
	UI_CONTROL_LIST,
	UI_CONTROL_CHECKBOX,
	UI_CONTROL_COMBOBOX,
	UI_CONTROL_OBSERVER,
	UI_CONTROL_GROUPBOX,
	UI_CONTROL_SLIDER,
	UI_CONTROL_EDIT,
	UI_CONTROL_COUNT
};


/*
 * The colors that [UISettings] of the UI file gives the controls of the dialogs (the Ares Color.* keys). A color the
 * file leaves out stays unset, and the control keeps the color its scheme gives it.
 */
struct UIDialogColorsType
{
	void Read(CCINIClass const & ini);

	// The color text of this kind of control is printed in, or none for the scheme's. A color set for the kind comes
	// first, then Color.Text; an observer dropdown never takes the default.
	std::optional<RGBClass> Text_For(UIControlKind kind) const
	{
		if (KindText[kind].has_value()) {
			return(KindText[kind]);
		}
		return(kind == UI_CONTROL_OBSERVER ? std::nullopt : Text);
	}

	// The text color of a disabled control of this kind, or none for the scheme's. A color set for the kind comes first,
	// then Color.Disabled, which does not reach a button or an observer dropdown.
	std::optional<RGBClass> Disabled_For(UIControlKind kind) const
	{
		if (KindDisabled[kind].has_value()) {
			return(KindDisabled[kind]);
		}
		return(kind == UI_CONTROL_BUTTON || kind == UI_CONTROL_OBSERVER ? std::nullopt : Disabled);
	}

	// The color the text of a control is printed in: its disabled color while it is disabled, else its text color.
	std::optional<RGBClass> Print_Color_For(UIControlKind kind, bool disabled) const
	{
		return(disabled ? Disabled_For(kind) : Text_For(kind));
	}

	// The background color of a selected entry in this kind of control, or none for the scheme's. A list, dropdown list or
	// observer dropdown has selected entries. A color set for the kind comes first, then Color.Selection; an observer
	// dropdown never takes the default.
	std::optional<RGBClass> Selection_For(UIControlKind kind) const
	{
		if (KindSelection[kind].has_value()) {
			return(KindSelection[kind]);
		}
		return(kind == UI_CONTROL_OBSERVER ? std::nullopt : Selection);
	}

	std::optional<RGBClass> Border1;
	std::optional<RGBClass> Border2;
	std::optional<RGBClass> Text;
	std::optional<RGBClass> Disabled;
	std::optional<RGBClass> KindDisabled[UI_CONTROL_COUNT];
	std::optional<RGBClass> Selection;
	std::optional<RGBClass> KindSelection[UI_CONTROL_COUNT];
	std::optional<RGBClass> KindText[UI_CONTROL_COUNT];
};


/*
 * While one of these lives, text printed through Simple_Text_Print takes the palette entry nearest the color in place of its
 * scheme's color. A scope given no color leaves the text as it was; scopes nest and restore what they replaced.
 */
class UITextColorScope
{
	public:
		explicit UITextColorScope(std::optional<RGBClass> const & color);
		~UITextColorScope();
		UITextColorScope(UITextColorScope const &) = delete;
		UITextColorScope & operator = (UITextColorScope const &) = delete;

		// Gives the palette of the normal drawer, which prints the text and so has the entries.
		static void Set_Palette(PaletteClass const & palette);

		// The palette entry the text is printed with, or -1 for the scheme's color.
		static int Entry(void);

	private:
		int Previous;
};
