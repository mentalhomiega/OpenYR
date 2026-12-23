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
#include <string_view>
#include <vector>

class UIViewClass;


// One line of the Credits screen: a section heading, a line of text or a blank line.
struct UICreditsRow
{
	std::string Text;
	bool Heading = false;
	bool Gap = false;
};


class UICreditsPresenterClass : public UIPresenterClass
{
	public:
		explicit UICreditsPresenterClass(std::vector<UICreditsRow> rows);
		virtual void Execute(UIIntent const & intent) override;
		virtual void Refresh(void) override;

		std::vector<UICreditsRow> Rows;
		// Whether the screen offers the game's own credit roll, and whether its button can be pressed.
		bool Original = false;
		bool OriginalEnabled = true;
		// Set when the player leaves the screen for the roll.
		bool PlayOriginal = false;
};


// The rows of a credits file (ui/credits.ini), sections in the order [Credits] Sections= lists them.
std::vector<UICreditsRow> UI_Credits_Parse(std::string_view text);

std::unique_ptr<UIViewClass> UI_Credits_View(UICreditsPresenterClass & presenter);

// Shows the Credits screen from ui/credits.ini. original offers a button for the game's own credit roll, which enabled lets
// the player press; true when they did.
bool UI_Credits_Dialog(bool original, bool enabled);
