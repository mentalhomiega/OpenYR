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
#include "autotest.h"
#include "conquer.h"
#include "msgloop.h"
#include "scorestage.h"
#include "ui/screens/missionscore/uimissionscore.h"
#include "ui/uishell.h"
#include "ui/uiview.h"

#include <utility>


// A test run takes its picture once the window has opened.
static constexpr int OPENING_MILLISECONDS = 1200;


bool UI_Mission_Score_Dialog(UIMissionScoreState const & state, std::function<bool(UIMapPreviewImage &)> next_picture, UIMissionScoreChoice & choice)
{
	ScoreTintScope const tint;
	UIMissionScorePresenterClass presenter(state, UIShell.Clock(), std::move(next_picture));
	std::unique_ptr<UIViewClass> view = UI_Mission_Score_View(presenter);

	// The mission is over, so this services the program without running the game's main loop.
	bool noted = false;
	int const opened = UIShell.Clock().Milliseconds();
	UIResult const result = UIShell.Run_Modal(*view, [&]() {
		Windows_Message_Handler();
		Call_Back();
		if (!noted && UIShell.Clock().Milliseconds() - opened >= OPENING_MILLISECONDS) {
			noted = true;
			AutoTest_Score_Shown();
		}
		return(noted && AutoTest_Closes_Score());
	});

	choice = presenter.Choice;
	return(result != UI_RESULT_FAILED_TO_OPEN);
}
