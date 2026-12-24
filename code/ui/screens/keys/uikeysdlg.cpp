/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "ui/screens/keyboard/uikeyboard.h"
#include "ui/screens/keys/uikeys.h"
#include "ui/uienginehost.h"
#include "ui/uiview.h"


void UI_Keys_Dialog(void)
{
	UIKeysPresenterClass presenter(UI_Keys_Rows(UI_Keyboard_New_Presenter()->State));
	std::unique_ptr<UIViewClass> view = UI_Keys_View(presenter);
	UI_Run_Modal(*view);
}
