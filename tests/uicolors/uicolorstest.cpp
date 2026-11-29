/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Holds the dialog color choices in uicolors.h to what the UI file page describes: which color a control's text, selection
// and disabled text take when the file sets a default, a color for the kind of control, or both.
//
// Needs no game data.

#include "uicolors.h"

#include <cstdio>

namespace {

int Failures = 0;
int Checked = 0;


void Check(bool passed, char const * what)
{
	Checked++;
	if (!passed) {
		Failures++;
		std::printf("FAILED: %s\n", what);
	}
}


void Test_Default_Text(void)
{
	UIDialogColorsType colors;
	Check(!colors.Text_For(UI_CONTROL_BUTTON).has_value(), "no key leaves the text to its scheme");

	colors.Text = RGBClass(1, 2, 3);
	Check(colors.Text_For(UI_CONTROL_BUTTON) == RGBClass(1, 2, 3), "Color.Text colors a button's text");
	Check(colors.Text_For(UI_CONTROL_EDIT) == RGBClass(1, 2, 3), "Color.Text colors an edit box's text");
	Check(!colors.Text_For(UI_CONTROL_OBSERVER).has_value(), "Color.Text leaves an observer dropdown alone");
}


void Test_Kind_Text(void)
{
	UIDialogColorsType colors;
	colors.KindText[UI_CONTROL_LIST] = RGBClass(9, 8, 7);
	Check(colors.Text_For(UI_CONTROL_LIST) == RGBClass(9, 8, 7), "Color.List.Text colors a list without a default");
	Check(!colors.Text_For(UI_CONTROL_BUTTON).has_value(), "Color.List.Text leaves a button alone");

	colors.Text = RGBClass(1, 2, 3);
	Check(colors.Text_For(UI_CONTROL_LIST) == RGBClass(9, 8, 7), "the color for the kind wins over Color.Text");
	Check(colors.Text_For(UI_CONTROL_BUTTON) == RGBClass(1, 2, 3), "a kind without a color takes Color.Text");

	colors.KindText[UI_CONTROL_OBSERVER] = RGBClass(5, 5, 5);
	Check(colors.Text_For(UI_CONTROL_OBSERVER) == RGBClass(5, 5, 5), "Color.Observer.Text colors an observer dropdown");
}


void Test_Selection(void)
{
	UIDialogColorsType colors;
	Check(!colors.Selection_For(UI_CONTROL_LIST).has_value(), "no key leaves the selection to its scheme");

	colors.Selection = RGBClass(255, 0, 0);
	Check(colors.Selection_For(UI_CONTROL_LIST) == RGBClass(255, 0, 0), "Color.Selection colors a selected list entry");
	Check(colors.Selection_For(UI_CONTROL_COMBOBOX) == RGBClass(255, 0, 0), "Color.Selection colors a selected dropdown entry");
	Check(!colors.Selection_For(UI_CONTROL_OBSERVER).has_value(), "Color.Selection leaves an observer dropdown alone");

	colors.KindSelection[UI_CONTROL_COMBOBOX] = RGBClass(0, 255, 0);
	Check(colors.Selection_For(UI_CONTROL_COMBOBOX) == RGBClass(0, 255, 0), "Color.Combobox.Selection wins over Color.Selection");
	Check(colors.Selection_For(UI_CONTROL_LIST) == RGBClass(255, 0, 0), "Color.Combobox.Selection leaves a list alone");

	colors.KindSelection[UI_CONTROL_OBSERVER] = RGBClass(98, 98, 98);
	Check(colors.Selection_For(UI_CONTROL_OBSERVER) == RGBClass(98, 98, 98), "Color.Observer.Selection colors an observer dropdown");
}


void Test_Disabled(void)
{
	UIDialogColorsType colors;
	colors.Text = RGBClass(1, 2, 3);
	Check(!colors.Print_Color_For(UI_CONTROL_LIST, true).has_value(), "a disabled list keeps its scheme's color without Color.Disabled");
	Check(colors.Print_Color_For(UI_CONTROL_LIST, false) == RGBClass(1, 2, 3), "an enabled list takes Color.Text");

	colors.Disabled = RGBClass(159, 0, 0);
	Check(colors.Print_Color_For(UI_CONTROL_LIST, true) == RGBClass(159, 0, 0), "Color.Disabled colors a disabled list");
	Check(colors.Print_Color_For(UI_CONTROL_LABEL, true) == RGBClass(159, 0, 0), "Color.Disabled colors a disabled label");
	Check(!colors.Print_Color_For(UI_CONTROL_BUTTON, true).has_value(), "Color.Disabled leaves a disabled button alone");
	Check(!colors.Print_Color_For(UI_CONTROL_OBSERVER, true).has_value(), "Color.Disabled leaves a disabled observer dropdown alone");
	Check(colors.Print_Color_For(UI_CONTROL_LIST, false) == RGBClass(1, 2, 3), "Color.Disabled leaves an enabled list alone");

	colors.KindDisabled[UI_CONTROL_BUTTON] = RGBClass(167, 0, 0);
	Check(colors.Print_Color_For(UI_CONTROL_BUTTON, true) == RGBClass(167, 0, 0), "Color.Button.Disabled colors a disabled button");
	colors.KindDisabled[UI_CONTROL_LIST] = RGBClass(7, 7, 7);
	Check(colors.Print_Color_For(UI_CONTROL_LIST, true) == RGBClass(7, 7, 7), "Color.List.Disabled wins over Color.Disabled");
	Check(colors.Print_Color_For(UI_CONTROL_LABEL, true) == RGBClass(159, 0, 0), "Color.List.Disabled leaves a label alone");
}

}


int main(void)
{
	Test_Default_Text();
	Test_Kind_Text();
	Test_Selection();
	Test_Disabled();

	std::printf("%d of %d checks passed\n", Checked - Failures, Checked);
	return(Failures == 0 ? 0 : 1);
}
