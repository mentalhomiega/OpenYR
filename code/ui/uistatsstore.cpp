/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Where the statistics live and how a finished match reaches them: Statistics.ini in the user folder, filled from the game's own
// figures as each match ends.

#include "always.h"

#include "_rules.h"
#include "autotest.h"
#include "cdfile.h"
#include "ccini.h"
#include "dbgprint.h"
#include "globals.h"
#include "house.h"
#include "houstype.h"
#include "mods.h"
#include "mpscore.h"
#include "replay.h"
#include "scenario.h"
#include "session.h"
#include "shellmap.h"
#include "strutil.h"
#include "ui/uistats.h"
#include "ui/uiuserfile.h"

#include <chrono>
#include <ctime>
#include <string>


namespace
{

char const FILE_NAME[] = "Statistics.ini";

std::string Path(void)
{
	return(CDFileClass::Write_Path_For(FILE_NAME));
}

std::string Load_Notice;
bool Desynced = false;

// Test runs count only when a script asks, so the player's own figures stay theirs.
bool Counting_In_Tests(void)
{
	return(ConfigINI.Get_Bool("Statistics", "InTests", false));
}

std::string Today(void)
{
	std::time_t const now = std::time(nullptr);
	std::tm local = {};
	localtime_s(&local, &now);
	char text[16];
	std::strftime(text, sizeof(text), "%Y-%m-%d", &local);
	return(text);
}

UIStatsKind Kind_Of_Game(void)
{
	if (Session.Type == GAME_NORMAL) {
		return(UI_STATS_CAMPAIGN);
	}
	return(Session.Type == GAME_SKIRMISH ? UI_STATS_SKIRMISH : UI_STATS_NETWORK);
}

// What the game knows of the match that has just ended, for the player who played it.
UIStatsMatchType Finished_Match(UIStatsResult result)
{
	UIStatsMatchType match;
	match.Kind = Kind_Of_Game();
	match.Result = result;
	match.Seconds = (long long)Scen->ElapsedTimer / TIMER_SECOND;
	match.Date = Today();
	if (match.Kind == UI_STATS_CAMPAIGN) {
		match.Map = Scen->Description[0] != '\0' ? Scen->Description : Scen->ScenarioName;
	} else {
		match.Map = Session.Options.ScenarioDescription;
	}

	HouseClass const * const house = PlayerPtr;
	match.Country = house->Class->Full_Name();
	for (int victim = 0; victim < ARRAY_SIZE(house->UnitsKilled); victim++) {
		match.UnitsDestroyed += house->UnitsKilled[victim];
		match.BuildingsDestroyed += house->BuildingsKilled[victim];
	}
	match.UnitsLost = house->UnitsLost;
	match.BuildingsLost = house->BuildingsLost;
	if (match.Kind != UI_STATS_CAMPAIGN) {
		match.Score = Round_Score_Of(house);
	}
	return(match);
}

}


UIStatsClass & UI_Stats(void)
{
	static UIStatsClass stats;
	static bool loaded = false;
	// A test run starts with no figures, so its results do not depend on what an earlier run left in the file.
	if (!loaded && AutoTest_Active()) {
		loaded = true;
	}
	if (!loaded) {
		loaded = true;
		std::string aside;
		UIUserFileLoad const load = UI_User_File_Load_Record(Path(), stats, aside);
		if (load == UIUserFileLoad::SET_ASIDE) {
			Load_Notice = std::string(FILE_NAME) + " could not be read, so it was kept as " + aside + " and the figures start again.";
		} else if (load == UIUserFileLoad::SET_ASIDE_FAILED) {
			Load_Notice = std::string(FILE_NAME) + " could not be read and could not be moved aside; the figures start again and the next match writes over it.";
		}
		if (!Load_Notice.empty()) {
			DebugString("%s\n", Load_Notice.c_str());
		}
	}
	return(stats);
}


std::string const & UI_Stats_Load_Notice(void)
{
	UI_Stats();
	return(Load_Notice);
}


std::string UI_Stats_Scope_Key(void)
{
	return(Lower(Active_Mod_List()));
}


std::string UI_Stats_Scope_Name(void)
{
	std::string names;
	for (ModClass const & mod : Active_Mods()) {
		names += (names.empty() ? "" : ", ") + mod.Name;
	}
	return(names.empty() ? std::string("Yuri's Revenge") : names);
}


bool UI_Stats_Save(void)
{
	return(UI_User_File_Write(Path(), UI_Stats().Save()));
}


void UI_Stats_Reset(void)
{
	UI_Stats().Reset(UI_Stats_Scope_Key());
	UI_Stats_Save();
}


void UI_Stats_Match_Started(void)
{
	Desynced = false;
}


void UI_Stats_Match_Desynced(void)
{
	Desynced = true;
}


void UI_Stats_Match_Ended(UIStatsResult result)
{
	UIStatsContextType context;
	context.Spectator = PlayerPtr == NULL || PlayerPtr->IsObserver;
	context.Replay = Session.Play || Replay_Is_Playing();
	context.Autotest = AutoTest_Active() && !Counting_In_Tests();
	context.MenuBackground = Shellmap_Running();
	context.Desynced = Desynced;
	long long const seconds = (long long)Scen->ElapsedTimer / TIMER_SECOND;
	char const * const refusal = UI_Stats_Refusal(context, result, seconds);
	if (refusal != nullptr) {
		DebugString("Statistics: not counted, %s.\n", refusal);
		return;
	}

	auto const begun = std::chrono::steady_clock::now();
	UIStatsMatchType const match = Finished_Match(result);
	UI_Stats().Record(UI_Stats_Scope_Key(), UI_Stats_Scope_Name(), match);
	UI_Stats_Save();
	Desynced = false;
	long long const microseconds = std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - begun).count();

	UIStatsScopeType const * const scope = UI_Stats().Scope(UI_Stats_Scope_Key());
	DebugString("Statistics: counted a %s %s as %s after %s, score %lld, destroyed %lld units and %lld buildings, lost %lld and %lld; played %lld, won %lld.\n",
		match.Kind == UI_STATS_CAMPAIGN ? "campaign" : match.Kind == UI_STATS_SKIRMISH ? "skirmish" : "network", match.Result == UI_STATS_WON ? "win" : match.Result == UI_STATS_LOST ? "loss" : "exit",
		match.Country.c_str(), match.Seconds >= UI_STATS_LEFT_MINIMUM ? "two minutes or more" : "under two minutes", match.Score, match.UnitsDestroyed,
		match.BuildingsDestroyed, match.UnitsLost, match.BuildingsLost, scope->Played(), scope->Won());
	DebugString("Statistics file written in %lld us.\n", microseconds);
}


void UI_Stats_Add_For_Test(UIStatsMatchType const & match)
{
	if (AutoTest_Active()) {
		UI_Stats().Record(UI_Stats_Scope_Key(), UI_Stats_Scope_Name(), match);
		UI_Stats_Save();
	}
}
