// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 OpenTS contributors

// The match statistics: what each match adds to the figures, the file that keeps them, and the rules for which matches count.
// Files go in a scratch folder of this run.

#include "testscratch.h"
#include "ui/screens/stats/uistatspage.h"
#include "ui/uistats.h"
#include "ui/uiuserfile.h"

#include <cstdio>
#include <fstream>
#include <iterator>

namespace
{

int Failures = 0;

void Expect(bool ok, char const * what)
{
	if (!ok) {
		std::printf("FAIL: %s\n", what);
		Failures++;
	}
}

void Put_File(std::filesystem::path const & path, std::string const & text)
{
	std::ofstream(path, std::ios::binary) << text;
}

std::string Get_File(std::filesystem::path const & path)
{
	std::ifstream in(path, std::ios::binary);
	return(std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>()));
}

UIStatsMatchType Match(UIStatsKind kind, UIStatsResult result, char const * country, long long score = -1)
{
	UIStatsMatchType match;
	match.Kind = kind;
	match.Result = result;
	match.Country = country;
	match.Map = "Dustbowl";
	match.Date = "2026-12-19";
	match.Seconds = 600;
	match.Score = score;
	match.UnitsDestroyed = 10;
	match.BuildingsDestroyed = 2;
	match.UnitsLost = 4;
	match.BuildingsLost = 1;
	return(match);
}


void Test_Stats(std::filesystem::path const & folder)
{
	UIStatsClass stats;
	Expect(stats.Is_Empty() && stats.Scope("") == nullptr, "nothing is kept at first");

	stats.Record("", "Yuri's Revenge", Match(UI_STATS_SKIRMISH, UI_STATS_WON, "Americans", 5000));
	stats.Record("", "Yuri's Revenge", Match(UI_STATS_SKIRMISH, UI_STATS_LOST, "Russians", 1200));
	stats.Record("", "Yuri's Revenge", Match(UI_STATS_SKIRMISH, UI_STATS_WON, "Russians", 3000));
	stats.Record("", "Yuri's Revenge", Match(UI_STATS_SKIRMISH, UI_STATS_LEFT, "Russians", 100));
	stats.Record("", "Yuri's Revenge", Match(UI_STATS_NETWORK, UI_STATS_LOST, "Americans", 800));
	stats.Record("", "Yuri's Revenge", Match(UI_STATS_CAMPAIGN, UI_STATS_WON, "Soviet"));

	UIStatsScopeType const * scope = stats.Scope("");
	Expect(scope != nullptr && scope->Name == "Yuri's Revenge", "the scope has its name");
	Expect(scope->Played() == 6 && scope->Won() == 3, "games and wins add up over the kinds");
	Expect(scope->Kinds[UI_STATS_SKIRMISH].Won == 2 && scope->Kinds[UI_STATS_SKIRMISH].Lost == 1 && scope->Kinds[UI_STATS_SKIRMISH].Left == 1,
		"skirmish games are kept apart");
	Expect(scope->Kinds[UI_STATS_NETWORK].Played() == 1 && scope->Kinds[UI_STATS_CAMPAIGN].Played() == 1, "network and campaign are kept apart");
	Expect(scope->Kinds[UI_STATS_SKIRMISH].Seconds == 2400, "time played adds up");
	Expect(scope->UnitsDestroyed == 60 && scope->BuildingsDestroyed == 12 && scope->UnitsLost == 24 && scope->BuildingsLost == 6, "destroyed and lost add up");
	Expect(scope->Favourite() != nullptr && scope->Favourite()->Name == "Russians" && scope->Favourite()->Played == 3 && scope->Favourite()->Won == 1,
		"the favourite country is the one with most games, with its wins");
	Expect(scope->HasBest && scope->Best.Score == 5000 && scope->Best.Map == "Dustbowl" && scope->Best.Date == "2026-12-19", "the best score keeps its map and date");
	Expect(scope->Recent.size() == 6 && scope->Recent.front().Kind == UI_STATS_CAMPAIGN, "the latest match is first");

	stats.Record("", "", Match(UI_STATS_SKIRMISH, UI_STATS_WON, "Russians", 100));
	Expect(stats.Scope("")->Favourite()->Name == "Russians" && stats.Scope("")->Best.Score == 5000, "a lower score leaves the best alone");
	for (int more = 0; more < 12; more++) {
		stats.Record("", "", Match(UI_STATS_SKIRMISH, UI_STATS_WON, "Cubans"));
	}
	Expect(stats.Scope("")->Recent.size() == UIStatsClass::RECENT_MAX, "the list of latest matches keeps ten");
	Expect(stats.Scope("")->Favourite()->Name == "Cubans", "twelve more games change the favourite");

	UIStatsMatchType odd = Match(UI_STATS_SKIRMISH, UI_STATS_WON, "A|B");
	odd.Map = "Pipe|Map\tTab";
	stats.Record("mentalomega", "Mental Omega", odd);
	Expect(stats.Scope("mentalomega") != nullptr && stats.Scope("mentalomega")->Played() == 1, "a mod has figures of its own");
	Expect(stats.Scope("")->Played() == 6 + 13, "the mod's match does not reach the base game");
	Expect(stats.Scope("mentalomega")->Recent.front().Map == "Pipe Map Tab" && stats.Scope("mentalomega")->Countries[0].Name == "A B",
		"separators and control characters are cleaned from names");

	std::string const path = (folder / "Statistics.ini").string();
	Expect(UI_User_File_Write(path, stats.Save()), "the statistics are written");
	UIStatsClass loaded;
	std::string aside;
	Expect(UI_User_File_Load_Record(path, loaded, aside) == UIUserFileLoad::OK, "the statistics load again");
	Expect(loaded.Save().Write() == stats.Save().Write(), "the statistics are the same after the file");
	Expect(loaded.Scope("")->Best.Score == 5000 && loaded.Scope("mentalomega")->Name == "Mental Omega" && loaded.Scope("")->Recent[0].Score == -1,
		"the best score, names and a missing score survive the file");

	stats.Reset("");
	Expect(stats.Scope("") == nullptr && stats.Scope("mentalomega") != nullptr, "a reset forgets one scope and keeps the other");
	stats.Reset("mentalomega");
	Expect(stats.Is_Empty(), "resetting the last scope leaves nothing");

	std::string const good = Get_File(path);
	auto const damaged = [&](std::string const & text, char const * what) {
		Put_File(path, text);
		UIStatsClass attempt;
		std::string moved;
		UIUserFileLoad const load = UI_User_File_Load_Record(path, attempt, moved);
		Expect(load == UIUserFileLoad::SET_ASIDE && attempt.Is_Empty() && !std::filesystem::exists(path) && std::filesystem::exists(moved), what);
	};
	size_t const at = good.find("Skirmish=");
	damaged(good.substr(0, at) + "Skirmish=1|2|x|4\n" + good.substr(good.find('\n', at) + 1), "a total with a letter in it sets the file aside");
	damaged(good.substr(0, at) + good.substr(good.find('\n', at) + 1), "a scope with a total missing sets the file aside");
	damaged(good.substr(0, good.size() / 2) + "\n[Scope2", "a file cut off in the middle sets the file aside");
	damaged("[Scope1]\nKey=\nName=x\n", "a scope with no figures sets the file aside");
	damaged("not an ini file", "text that is no INI file sets the file aside");
	Put_File(path, "[Format]\nVersion=1\n");
	UIStatsClass empty;
	std::string unused;
	Expect(UI_User_File_Load_Record(path, empty, unused) == UIUserFileLoad::OK && empty.Is_Empty(), "a file with no scope loads as empty");
}


void Test_Counting(void)
{
	UIStatsContextType normal;
	Expect(UI_Stats_Counts(normal, UI_STATS_WON, 30) && UI_Stats_Counts(normal, UI_STATS_LOST, 5), "a finished match counts however short");
	Expect(!UI_Stats_Counts(normal, UI_STATS_LEFT, 119), "a match left before two minutes does not count");
	Expect(UI_Stats_Counts(normal, UI_STATS_LEFT, 120), "a match left after two minutes counts");

	UIStatsContextType spectator;
	spectator.Spectator = true;
	UIStatsContextType replay;
	replay.Replay = true;
	UIStatsContextType autotest;
	autotest.Autotest = true;
	UIStatsContextType menu;
	menu.MenuBackground = true;
	UIStatsContextType desync;
	desync.Desynced = true;
	Expect(!UI_Stats_Counts(spectator, UI_STATS_WON, 900), "a spectator's match does not count");
	Expect(!UI_Stats_Counts(replay, UI_STATS_WON, 900), "a replay does not count");
	Expect(!UI_Stats_Counts(autotest, UI_STATS_WON, 900), "an autotest run does not count");
	Expect(!UI_Stats_Counts(menu, UI_STATS_WON, 900), "the menu's background battle does not count");
	Expect(!UI_Stats_Counts(desync, UI_STATS_LOST, 900), "a match a desync ended does not count");

	Expect(UI_Stats_Refusal(normal, UI_STATS_WON, 30) == nullptr && UI_Stats_Refusal(normal, UI_STATS_LEFT, 120) == nullptr, "a match that counts has no refusal");
	Expect(std::string(UI_Stats_Refusal(normal, UI_STATS_LEFT, 5)) == "a match left too early", "the refusal for an early exit says so");
	Expect(std::string(UI_Stats_Refusal(spectator, UI_STATS_WON, 900)) == "a spectator's match" && std::string(UI_Stats_Refusal(autotest, UI_STATS_WON, 900)) == "an autotest run",
		"each refusal names its reason");
	UIStatsContextType both = spectator;
	both.Desynced = true;
	Expect(!UI_Stats_Counts(both, UI_STATS_WON, 900), "a match with two reasons not to count does not count");
}

void Test_Page(void)
{
	Expect(UI_Stats_Format_Count(0) == "0" && UI_Stats_Format_Count(999) == "999" && UI_Stats_Format_Count(1000) == "1 000"
		&& UI_Stats_Format_Count(1234567) == "1 234 567", "counts have a space between the thousands");
	Expect(UI_Stats_Format_Time(42) == "42 s" && UI_Stats_Format_Time(540) == "9 min" && UI_Stats_Format_Time(3900) == "1 h 05 min"
		&& UI_Stats_Format_Time(7200) == "2 h 00 min", "times read in seconds, minutes and hours");

	UIStatsPageState const empty = UI_Stats_Page_Build(nullptr, "Mental Omega", "");
	Expect(!empty.HasMatches && !empty.Empty.empty() && empty.Kinds.empty() && empty.Recent.empty(), "a page with no figures says so in words");
	Expect(empty.Scope.find("Mental Omega") != std::string::npos && empty.Scope.find("this PC only") != std::string::npos,
		"the page names the game it shows and says the figures stay on this PC");
	UIStatsScopeType const none;
	Expect(!UI_Stats_Page_Build(&none, "x", "").HasMatches, "a scope with no matches gives the empty page");

	UIStatsClass stats;
	for (int match = 0; match < 12; match++) {
		stats.Record("", "Yuri's Revenge", Match(match % 3 == 0 ? UI_STATS_NETWORK : UI_STATS_SKIRMISH, match % 2 == 0 ? UI_STATS_WON : UI_STATS_LOST, "Cubans", 100 * match));
	}
	UIStatsPageState const page = UI_Stats_Page_Build(stats.Scope(""), "Yuri's Revenge", "it was set aside");
	Expect(page.HasMatches && page.Empty.empty() && page.Notice == "it was set aside", "a page with figures shows them and carries the notice");
	Expect(page.Kinds.size() == 4 && page.Kinds[3].Label == "All matches" && page.Kinds[3].Played == "12" && page.Kinds[3].Won == "6" && page.Kinds[3].Lost == "6",
		"the table has a row for each kind and one for all");
	Expect(page.Facts.size() == 4 && page.Facts[0].Value == "Cubans (12 games, 6 won)" && page.Facts[1].Value == "1 100 on Dustbowl, 2026-12-19", "the facts name the favourite country and the best score");
	Expect(page.Recent.size() == 10 && page.Recent[0].Score == "1 100" && page.Recent[0].Result == "Lost", "the page lists the last ten matches, newest first");

	UIStatsPagePresenterClass presenter(empty);
	presenter.Execute(UIIntent{"reset", 0, std::string()});
	Expect(!presenter.Result.has_value(), "Reset does nothing on a page with no figures");
	UIStatsPagePresenterClass shown(page);
	shown.Execute(UIIntent{"reset", 0, std::string()});
	Expect(shown.Result.has_value() && *shown.Result == UI_RESULT_ACCEPTED && shown.Choice == UI_STATS_PAGE_RESET, "Reset leaves the page with the choice, which the caller confirms");
	UIStatsPagePresenterClass left(page);
	left.Execute(UIIntent{"cancel", 0, std::string()});
	Expect(left.Result.has_value() && *left.Result == UI_RESULT_CANCELLED && left.Choice == UI_STATS_PAGE_NONE, "Back closes the page with no choice");
}

}


int main()
{
	std::filesystem::path const folder = TestScratch::Folder("playerstats");
	Test_Stats(folder);
	Test_Counting();
	Test_Page();
	std::error_code ignored;
	std::filesystem::remove_all(folder, ignored);

	std::printf(Failures == 0 ? "playerstats: all passed\n" : "playerstats: %d failed\n", Failures);
	return(Failures == 0 ? 0 : 1);
}
