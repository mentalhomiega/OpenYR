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

class UIViewClass;


struct UIReplayTimeState
{
	std::string Time;		// The text of the field.
	std::string Place;		// Where the replay is and how far it goes.
	std::string Fault;		// Why the time cannot be gone to, or empty.

	bool operator==(UIReplayTimeState const &) const = default;
};


// Asks for a time of the match to skip to. The box stays open while the time is refused.
class UIReplayTimePresenterClass : public UIPresenterClass
{
	public:
		// place gives the line on where the replay is, and go_to skips to the time typed or says why it cannot.
		UIReplayTimePresenterClass(std::function<std::string(void)> place, std::function<std::string(std::string const &)> go_to);
		virtual void Execute(UIIntent const & intent) override;
		virtual void Refresh(void) override;

		UIReplayTimeState State;

	private:
		std::function<std::string(void)> Place;
		std::function<std::string(std::string const &)> GoTo;
};


std::unique_ptr<UIViewClass> UI_Replay_Time_View(UIReplayTimePresenterClass & presenter);

void UI_Replay_Time_Dialog(void);
