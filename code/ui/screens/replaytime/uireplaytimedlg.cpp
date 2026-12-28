/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "matchtime.h"
#include "replay.h"
#include "ui/screens/replaytime/uireplaytime.h"
#include "ui/uienginehost.h"
#include "ui/uishell.h"
#include "ui/uiview.h"
#include "watchtable.h"

#include <optional>


namespace
{

std::string Place_Text(void)
{
	return("Now " + Watch_Clock_Text(Replay_Match_Seconds()) + (Replay_Is_Live() ? ", received up to " : ", ends at ") + Watch_Clock_Text(Replay_End_Seconds()));
}


std::string Go_To(std::string const & text)
{
	std::optional<int> const seconds = Parse_Match_Time(text);
	return(seconds ? Replay_Skip_To(*seconds) : "Type a time such as 12 or 12:30.");
}

}


void UI_Replay_Time_Dialog(void)
{
	if (!Replay_Can_Skip() && !Replay_Can_Go_Back()) {
		return;
	}
	UIReplayTimePresenterClass presenter(Place_Text, Go_To);
	std::unique_ptr<UIViewClass> view = UI_Replay_Time_View(presenter);
	UI_Run_Modal(*view);
}
