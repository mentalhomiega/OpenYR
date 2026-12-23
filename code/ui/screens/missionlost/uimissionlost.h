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


enum UIMissionLostChoice
{
	UI_MISSION_LOST_MENU,
	UI_MISSION_LOST_LOAD,
	UI_MISSION_LOST_RESTART,
};


struct UIMissionLostState
{
	std::string Mission;
	// When the mission's newest save was written, or empty when it has none.
	std::string SaveStamp;
	bool Saved = false;
	// The difficulty a restart plays at, as an index of DifficultyNames.
	int Difficulty = 0;
	std::vector<std::string> DifficultyNames;
	std::string DifficultyCaption;
};


class UIMissionLostPresenterClass : public UIPresenterClass
{
	public:
		explicit UIMissionLostPresenterClass(UIMissionLostState state);
		virtual void Execute(UIIntent const & intent) override;
		virtual void Refresh(void) override;

		UIMissionLostState State;
		UIMissionLostChoice Choice = UI_MISSION_LOST_MENU;

	private:
		void Update_Caption(void);
};


std::unique_ptr<UIViewClass> UI_Mission_Lost_View(UIMissionLostPresenterClass & presenter);

// Asks what to do with a lost mission. The save stamp is empty when the mission has no save. The difficulty comes in as
// the one the mission was played at and goes out as the one chosen for a restart.
UIMissionLostChoice UI_Mission_Lost_Dialog(std::string const & mission, std::string const & save_stamp, int & difficulty);
