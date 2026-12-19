/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "ui/screens/stats/uistatspage.h"

#include <utility>


namespace
{

char const * const KIND_LABELS[UI_STATS_KIND_COUNT] = {"Skirmish", "LAN and online", "Campaign missions"};
char const * const RESULT_WORDS[] = {"Won", "Lost", "Left"};

UIStatsKindRow Kind_Row(std::string const & label, UIStatsKindTotals const & totals)
{
	return(UIStatsKindRow{label, UI_Stats_Format_Count(totals.Played()), UI_Stats_Format_Count(totals.Won), UI_Stats_Format_Count(totals.Lost),
		UI_Stats_Format_Count(totals.Left), UI_Stats_Format_Time(totals.Seconds)});
}

std::string Plural(long long count, char const * one, char const * many)
{
	return(UI_Stats_Format_Count(count) + " " + (count == 1 ? one : many));
}

}


std::string UI_Stats_Format_Count(long long count)
{
	std::string digits = std::to_string(count);
	for (long long place = (long long)digits.size() - 3; place > 0; place -= 3) {
		digits.insert((std::size_t)place, " ");
	}
	return(digits);
}


std::string UI_Stats_Format_Time(long long seconds)
{
	if (seconds < 60) {
		return(std::to_string(seconds) + " s");
	}
	long long const minutes = seconds / 60;
	if (minutes < 60) {
		return(std::to_string(minutes) + " min");
	}
	std::string const rest = std::to_string(minutes % 60);
	return(std::to_string(minutes / 60) + " h " + (rest.size() < 2 ? "0" : "") + rest + " min");
}


UIStatsPageState UI_Stats_Page_Build(UIStatsScopeType const * scope, std::string const & scope_name, std::string const & notice)
{
	UIStatsPageState state;
	state.Title = "Statistics";
	state.Scope = "Showing: " + scope_name + ". Kept on this PC only and never sent anywhere.";
	state.Notice = notice;
	state.KindHeading = "Match";
	state.PlayedHeading = "Played";
	state.WonHeading = "Won";
	state.LostHeading = "Lost";
	state.LeftHeading = "Abandoned";
	state.TimeHeading = "Time";
	state.RecentHeading = "Recent matches";
	state.DateHeading = "Date";
	state.MapHeading = "Map";
	state.ResultHeading = "Result";
	state.ScoreHeading = "Score";
	state.ResetCaption = "Reset";
	state.BackCaption = "Back";

	if (scope == nullptr || scope->Played() == 0) {
		state.Empty = "No matches yet. A finished skirmish, network game or campaign mission, or one you leave after two minutes, is counted here.";
		return(state);
	}
	state.HasMatches = true;

	UIStatsKindTotals all;
	for (int kind = 0; kind < UI_STATS_KIND_COUNT; kind++) {
		UIStatsKindTotals const & totals = scope->Kinds[kind];
		state.Kinds.push_back(Kind_Row(KIND_LABELS[kind], totals));
		all.Won += totals.Won;
		all.Lost += totals.Lost;
		all.Left += totals.Left;
		all.Seconds += totals.Seconds;
	}
	state.Kinds.push_back(Kind_Row("All matches", all));

	UIStatsCountryType const * const favourite = scope->Favourite();
	state.Facts.push_back(UIStatsFactRow{"Favourite country", favourite == nullptr ? std::string("None yet")
		: favourite->Name + " (" + Plural(favourite->Played, "game", "games") + ", " + UI_Stats_Format_Count(favourite->Won) + " won)"});
	state.Facts.push_back(UIStatsFactRow{"Best score", !scope->HasBest ? std::string("None yet")
		: UI_Stats_Format_Count(scope->Best.Score) + " on " + scope->Best.Map + ", " + scope->Best.Date});
	state.Facts.push_back(UIStatsFactRow{"Destroyed", Plural(scope->UnitsDestroyed, "unit", "units") + ", " + Plural(scope->BuildingsDestroyed, "building", "buildings")});
	state.Facts.push_back(UIStatsFactRow{"Lost", Plural(scope->UnitsLost, "unit", "units") + ", " + Plural(scope->BuildingsLost, "building", "buildings")});

	for (UIStatsMatchType const & match : scope->Recent) {
		state.Recent.push_back(UIStatsRecentRow{match.Date, KIND_LABELS[match.Kind], match.Map, RESULT_WORDS[match.Result],
			match.Score < 0 ? std::string("-") : UI_Stats_Format_Count(match.Score)});
	}
	return(state);
}


UIStatsPagePresenterClass::UIStatsPagePresenterClass(UIStatsPageState state) :
	State(std::move(state))
{
}


/// <summary>
/// Carries out a request from the screen. Reset closes the screen with the choice to reset, which the caller confirms; Back closes
/// it. A page with no figures has nothing to reset.
/// </summary>
void UIStatsPagePresenterClass::Execute(UIIntent const & intent)
{
	if (intent.Name == "reset") {
		if (State.HasMatches) {
			Choice = UI_STATS_PAGE_RESET;
			Result = UI_RESULT_ACCEPTED;
		}
	} else if (intent.Name == "cancel") {
		Result = UI_RESULT_CANCELLED;
	}
}


void UIStatsPagePresenterClass::Refresh(void)
{
}
