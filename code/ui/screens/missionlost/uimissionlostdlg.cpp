/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "_ui.h"
#include "ui/screens/missionlost/uimissionlost.h"
#include "ui/uienginehost.h"
#include "ui/uishell.h"
#include "ui/uiview.h"


UIMissionLostChoice UI_Mission_Lost_Dialog(std::string const & mission, std::string const & save_stamp, int & difficulty)
{
	UIMissionLostState state;
	state.Mission = mission;
	state.SaveStamp = save_stamp;
	state.Difficulty = difficulty;
	state.DifficultyNames = UI_Difficulty_Names();

	UIMissionLostPresenterClass presenter(std::move(state));
	std::unique_ptr<UIViewClass> view = UI_Mission_Lost_View(presenter);

	if (UI_Run_Modal(*view) != UI_RESULT_ACCEPTED) {
		return(UI_MISSION_LOST_MENU);
	}

	difficulty = presenter.State.Difficulty;
	return(presenter.Choice);
}
