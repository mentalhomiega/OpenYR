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
#include "report/reportsend.h"
#include "scorestage.h"
#include "ui/screens/score/uiscore.h"
#include "ui/uishell.h"
#include "ui/uitheme.h"
#include "ui/uiview.h"


bool UI_Score_Dialog(UIScoreState const & state)
{
	UIMenuTintType const tint_before = UI_Theme_Forced_Tint();
	char const side = ScoreStageClass::Side_Letter();
	UI_Theme_Force_Tint(side == 'A' ? UI_TINT_ALLIED : (side == 'Y' ? UI_TINT_YURI : UI_TINT_SOVIET));

	UIScorePresenterClass presenter(state, UIShell.Clock(), Report_Save_For_Player);
	std::unique_ptr<UIViewClass> view = UI_Score_View(presenter);

	// The match is over, so this services the program without running the game's main loop.
	bool noted = false;
	UIResult const result = UIShell.Run_Modal(*view, [&presenter, &noted]() {
		Windows_Message_Handler();
		Call_Back();
		if (presenter.Counted() && !noted) {
			noted = true;
			AutoTest_Score_Shown();
		}
		return(noted && AutoTest_Post_Win());
	});

	UI_Theme_Force_Tint(tint_before);
	return(result != UI_RESULT_FAILED_TO_OPEN);
}
