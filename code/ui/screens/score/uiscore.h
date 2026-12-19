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


struct UIScorePlayer
{
	std::string Rank;
	std::string Name;
	std::string Country;
	std::string Outcome;
	std::string ChipStyle;
	bool Local = false;
	bool Winner = false;
	int Kills = 0;
	int Losses = 0;
	int Built = 0;
	int Score = 0;

	// What the row shows while the figures count up.
	int KillsShown = 0;
	int LossesShown = 0;
	int BuiltShown = 0;
	int ScoreShown = 0;
	std::string BarStyle;
};


struct UIScoreState
{
	std::string Result;
	std::string Title;
	std::string Map;
	std::string Game;
	std::string Time;
	std::string PlayerHeading;
	std::string KillsHeading;
	std::string LossesHeading;
	std::string BuiltHeading;
	std::string ScoreHeading;
	std::string ContinueCaption;
	// The people who watched, in words ("Watching: Ann"); empty when nobody did.
	std::string Watching;
	std::vector<UIScorePlayer> Players;
};


class UIScorePresenterClass : public UIPresenterClass
{
	public:
		UIScorePresenterClass(UIScoreState const & state, UIClockClass & clock, std::function<void(void)> report);
		virtual void Execute(UIIntent const & intent) override;
		virtual void Refresh(void) override;

		// Have the figures reached their final values?
		bool Counted(void) const {return(IsCounted);}

		UIScoreState State;

	private:
		void Show_Share(double share);

		UIClockClass & Clock;
		std::function<void(void)> Report;
		int Started = -1;
		bool IsCounted = false;
};


std::unique_ptr<UIViewClass> UI_Score_View(UIScorePresenterClass & presenter);

// Shows the result of a match until the player leaves it. False when the screen could not be opened.
bool UI_Score_Dialog(UIScoreState const & state);
