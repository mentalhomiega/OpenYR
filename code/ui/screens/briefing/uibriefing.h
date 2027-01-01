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


// One line of a briefing. The page wraps it.
struct UIBriefingRow
{
	// An objective's own mark, such as "Objective 1:" or "2.", shown before its text; empty on every other line.
	std::string Label;
	std::string Text;
	bool Objective = false;
	// The first line of a paragraph, which stands a gap below the line before it.
	bool Opens = false;
	// Text of a script written without spaces, such as Chinese, may break anywhere.
	bool Unspaced = false;
};


// The text and the tip of the button that closes the page. An empty one keeps the page's own.
struct UIBriefingButton
{
	std::string Caption;
	std::string Tip;
};


struct UIBriefingState
{
	std::string Mission;
	std::vector<UIBriefingRow> Rows;
	std::string CloseCaption;
	std::string CloseTip;
	bool Video = false;
};


class UIBriefingPresenterClass : public UIPresenterClass
{
	public:
		explicit UIBriefingPresenterClass(UIBriefingState state);
		virtual void Execute(UIIntent const & intent) override;
		virtual void Refresh(void) override {}

		UIBriefingState State;
		bool ChoseVideo = false;
};


// Splits a briefing at its line breaks and at '@', which breaks a line in the older mission files. A line that starts with
// "Objective", or with a number and a mark such as "1." or "1)", is an objective; no other line is taken for one.
std::vector<UIBriefingRow> UI_Briefing_Rows(std::string_view text);

std::unique_ptr<UIViewClass> UI_Briefing_View(UIBriefingPresenterClass & presenter);

// Shows a mission's briefing in the modern menu style: over the game, with a Back button, or before the mission starts,
// with a Start button. Returns true when the player asked for the briefing movie.
bool UI_Briefing_Dialog(std::string const & mission, std::string const & text, bool video, bool starting, UIBriefingButton const & button = {});
