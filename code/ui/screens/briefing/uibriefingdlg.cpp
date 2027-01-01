/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "ui/screens/briefing/uibriefing.h"
#include "ui/uienginehost.h"
#include "ui/uiview.h"

#include <utility>


bool UI_Briefing_Dialog(std::string const & mission, std::string const & text, bool video, bool starting, UIBriefingButton const & button)
{
	UIBriefingState state;
	state.Mission = mission;
	state.Rows = UI_Briefing_Rows(text);
	state.CloseCaption = !button.Caption.empty() ? button.Caption : starting ? "Start" : "Back";
	state.CloseTip = button.Tip;
	state.Video = video;

	UIBriefingPresenterClass presenter(std::move(state));
	std::unique_ptr<UIViewClass> view = UI_Briefing_View(presenter);
	return(UI_Run_Modal(*view) == UI_RESULT_ACCEPTED && presenter.ChoseVideo);
}
