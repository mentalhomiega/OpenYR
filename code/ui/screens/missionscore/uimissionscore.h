/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "ui/uipreview.h"
#include "ui/uiscreen.h"

#include <functional>
#include <memory>
#include <string>

class UIViewClass;


enum class UIMissionScoreChoice
{
	Continue,
	Replay,
	MainMenu
};


struct UIMissionScoreState
{
	std::string Title;
	std::string Mission;
	std::string Rank;
	std::string Message;
	std::string EnemiesLabel;
	std::string EnemiesValue;
	std::string ParLabel;
	std::string ParValue;
	std::string YourLabel;
	std::string YourValue;
	std::string Difficulty;

	// The star the win earned, one of UIMedalType; UI_MEDAL_NONE when the mission lists show no progress.
	int Medal = 0;

	std::string ContinueCaption;
	std::string ContinueTip;
};


class UIMissionScorePresenterClass : public UIPresenterClass
{
	public:
		// next_picture gives the next frame of the emblem animation, and false when the side has none.
		UIMissionScorePresenterClass(UIMissionScoreState const & state, UIClockClass & clock, std::function<bool(UIMapPreviewImage &)> next_picture);
		virtual void Execute(UIIntent const & intent) override;
		virtual void Refresh(void) override;

		UIMissionScoreState State;
		UIMapPreviewImage Emblem;
		UIMissionScoreChoice Choice = UIMissionScoreChoice::Continue;

	private:
		UIClockClass & Clock;
		std::function<bool(UIMapPreviewImage &)> Next_Picture;
		int NextTime = 0;
		bool HasEmblem = true;
};


std::unique_ptr<UIViewClass> UI_Mission_Score_View(UIMissionScorePresenterClass & presenter);

// Shows the score of a won mission until the player makes a choice. False when the screen could not be opened.
bool UI_Mission_Score_Dialog(UIMissionScoreState const & state, std::function<bool(UIMapPreviewImage &)> next_picture, UIMissionScoreChoice & choice);
