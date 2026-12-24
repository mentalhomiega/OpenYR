/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "ui/uiscreen.h"

#include <memory>
#include <string>
#include <vector>

class UIViewClass;
struct UIKeyboardState;


// One line of the key overview: a group's name, or a command and the keys that give it.
struct UIKeysRow
{
	std::string Name;
	std::string Primary;
	std::string Secondary;
	bool Heading = false;
};


// The commands of the Controls page that have a key, each group under its heading. A group without one is left out.
std::vector<UIKeysRow> UI_Keys_Rows(UIKeyboardState const & keyboard);


class UIKeysPresenterClass : public UIPresenterClass
{
	public:
		explicit UIKeysPresenterClass(std::vector<UIKeysRow> rows);
		virtual void Execute(UIIntent const & intent) override;
		virtual void Refresh(void) override {}

		std::vector<UIKeysRow> Rows;
};


std::unique_ptr<UIViewClass> UI_Keys_View(UIKeysPresenterClass & presenter);

// Lists the key bindings in force until the player closes the window. A network match goes on under it.
void UI_Keys_Dialog(void);
