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
#include "ui/uistats.h"

#include <memory>
#include <string>
#include <vector>

class UIViewClass;


// One line of the table of games: a kind of match and its figures, as the page shows them.
struct UIStatsKindRow
{
	std::string Label;
	std::string Played;
	std::string Won;
	std::string Lost;
	std::string Left;
	std::string Time;
};


struct UIStatsFactRow
{
	std::string Label;
	std::string Value;
};


struct UIStatsRecentRow
{
	std::string Date;
	std::string Mode;
	std::string Map;
	std::string Result;
	std::string Score;
};


struct UIStatsPageState
{
	std::string Title;

	// Which game the figures are of and where they are kept, as one line.
	std::string Scope;

	// Said above the figures when the file could not be read; empty otherwise.
	std::string Notice;

	// Shown in place of the figures while no match counts yet; empty once one does.
	std::string Empty;

	std::string KindHeading;
	std::string PlayedHeading;
	std::string WonHeading;
	std::string LostHeading;
	std::string LeftHeading;
	std::string TimeHeading;
	std::string RecentHeading;
	std::string DateHeading;
	std::string MapHeading;
	std::string ResultHeading;
	std::string ScoreHeading;
	std::string ResetCaption;
	std::string BackCaption;

	std::vector<UIStatsKindRow> Kinds;
	std::vector<UIStatsFactRow> Facts;
	std::vector<UIStatsRecentRow> Recent;

	bool HasMatches = false;
};


enum UIStatsPageChoice
{
	UI_STATS_PAGE_NONE,
	UI_STATS_PAGE_RESET,
};


class UIStatsPagePresenterClass : public UIPresenterClass
{
	public:
		explicit UIStatsPagePresenterClass(UIStatsPageState state);
		virtual void Execute(UIIntent const & intent) override;
		virtual void Refresh(void) override;

		UIStatsPageState State;
		UIStatsPageChoice Choice = UI_STATS_PAGE_NONE;
};


/// Makes the page's figures from the scope. A scope with no matches, or none at all (null), gives the empty page.
UIStatsPageState UI_Stats_Page_Build(UIStatsScopeType const * scope, std::string const & scope_name, std::string const & notice);

/// A time as the page shows it: "42 s", "9 min" or "3 h 05 min".
std::string UI_Stats_Format_Time(long long seconds);

/// A count with a space between the thousands, as "12 345".
std::string UI_Stats_Format_Count(long long count);

std::unique_ptr<UIViewClass> UI_Stats_Page_View(UIStatsPagePresenterClass & presenter);

/// Shows the player's statistics. Reset asks first and then forgets the figures of the game in force. Back or Escape closes the page.
void UI_Stats_Page_Dialog(void);
