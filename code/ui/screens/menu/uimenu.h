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

#include <functional>
#include <memory>
#include <string>
#include <vector>

class UIViewClass;


enum UIMenuKindType
{
	UI_MENU_MAIN,
	UI_MENU_SINGLE_PLAYER,
	UI_MENU_MOVIES,
	UI_MENU_TITLE_MULTIPLAYER,
	UI_MENU_MULTIPLAYER,
	UI_MENU_MULTIPLAYER_FIRESTORM,
	UI_MENU_GAME_TYPE,
};


struct UIMenuItemType
{
	std::string Label;
	int Choice = 0;
	bool Enabled = true;

	// A short line under the button; empty shows none.
	std::string Hint;
};


struct UIMenuState
{
	UIMenuKindType Kind = UI_MENU_MAIN;
	std::string Title;

	// Lines the styles print in a corner of the screen, such as the version; empty prints none.
	std::vector<std::string> Stamp;

	// The version shown under the faction emblem of the modern title menus; empty shows no emblem.
	std::string Version;

	// The player's name on the profile panel of the modern title menus; empty shows no panel.
	std::string Profile;

	// The menu choice that ends the game, returned when the player presses Update and the launcher has started.
	int UpdateExitChoice = 0;

	bool Wide = true;

	// Whether a title screen menu opens with the slide-out from its middle; false shows it at once.
	bool Slide = true;
	std::vector<UIMenuItemType> Items;
	int Top = -1;
};


class UIMenuPresenterClass : public UIPresenterClass
{
	public:
		explicit UIMenuPresenterClass(UIMenuState state);
		virtual void Execute(UIIntent const & intent) override;
		virtual void Refresh(void) override;

		UIMenuState State;

		int Choice = 0;
};


std::unique_ptr<UIViewClass> UI_Menu_View(UIMenuPresenterClass & presenter);

void UI_Menu_Place(UIMenuState & state);

int UI_Menu_Dialog(UIMenuState const & state, int nothing, std::function<bool(void)> const & hook = nullptr);
