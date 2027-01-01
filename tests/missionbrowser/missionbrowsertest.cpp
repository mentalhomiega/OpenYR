/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Pins the mission browser's groups, rows and presenter, and the reading of a battle file's Scenario= value. The
// rows and the presenter need no game data; the picture and briefing come from a service this harness fakes.

#include "campaignname.hh"
#include "ui/screens/missionbrowser/uimissionbrowser.h"

#include <cstdio>
#include <initializer_list>
#include <string>
#include <utility>

namespace {

int Failures = 0;
int Checked = 0;


void Check(bool passed, char const * what)
{
	Checked++;
	if (!passed) {
		Failures++;
		std::printf("FAILED: %s\n", what);
	}
}


void Test_Scenario_Prefix(void)
{
	std::string archive;
	std::string file;

	Check(Campaign_Split_Scenario("RA2->ALL01T.MAP", archive, file) && archive == "RA2" && file == "ALL01T.MAP",
		"an RA2 prefix names the archive and leaves the map file");
	Check(Campaign_Split_Scenario("ra2->SOV05U.MAP", archive, file) && archive == "RA2" && file == "SOV05U.MAP",
		"the prefix is read without regard to case");
	Check(!Campaign_Split_Scenario("ALL01UMD.MAP", archive, file) && archive.empty() && file == "ALL01UMD.MAP",
		"a plain name has no archive and is the file");
	Check(!Campaign_Split_Scenario("PlayMovies->EA_WWLOGO,A00_f00e", archive, file) && archive.empty()
		&& file == "PlayMovies->EA_WWLOGO,A00_f00e", "another prefix is not split off");
	Check(Campaign_Split_Scenario("RA2->PlayMovies->EA_WWLOGO,A00_f00e", archive, file) && archive == "RA2"
		&& file == "PlayMovies->EA_WWLOGO,A00_f00e", "only the first arrow is the archive");
	Check(!Campaign_Split_Scenario("", archive, file) && file.empty(), "an empty value names nothing");
	Check(Campaign_Is_Boot_Camp_Map("TRN02T.MAP") && !Campaign_Is_Boot_Camp_Map("ALL01T.MAP"), "a lesson is known by its map's name");
}


void Test_Mission_File(void)
{
	Check(Campaign_Is_Mission_File("ALL01T.MAP"), "a map file is a mission");
	Check(Campaign_Is_Mission_File("trn01t.map"), "the extension is read without regard to case");
	Check(!Campaign_Is_Mission_File(""), "an empty value is not a mission");
	Check(!Campaign_Is_Mission_File("EA_WWLOGO,A00_f00e"), "a movie sequence is not a mission");
	Check(!Campaign_Is_Mission_File("PlayMovies->X.MAP"), "a value with an arrow is not a plain map file");
}


UIBrowserMission Make_Mission(char const * key, char const * map, UIBrowserGroupType group, bool playable, int campaign)
{
	UIBrowserMission mission;
	mission.Key = key;
	mission.Title = std::string("Title of ") + key;
	mission.Map = map;
	mission.Group = group;
	mission.Campaign = campaign;
	mission.Playable = playable;
	mission.Reason = playable ? std::string() : std::string("The map is missing.");
	return(mission);
}


/// Fakes the engine: each shown mission gets a briefing that names it, and the shows are counted.
class FakeServiceClass : public UIMissionBrowserServiceClass
{
	public:
		virtual void Show_Mission(UIMissionBrowserState & state, int index) override
		{
			Shows++;
			state.Briefing = Blank ? std::string() : std::string("Briefing for ") + state.Missions[index].Key;
			LastShown = index;
		}

		virtual std::string Dropped_File(void) override { return(std::exchange(Dropped, std::string())); }
		virtual std::string Pick_Pack(void) override { return("picked.zip"); }
		virtual UIPackChange Add_Pack(std::string const & path) override { Added += path + ";"; return(Change); }
		virtual UIPackChange Remove_Pack(UIBrowserPack const & pack) override { Removed = pack.Folder; return(Change); }
		virtual UIPackChange Rename_Pack(UIBrowserPack const & pack, std::string const & name) override { Renamed = pack.Folder + "=" + name; return(Change); }
		virtual void Read_Again(UIMissionBrowserState & state) override { state = Fresh; }

		std::string Dropped;
		std::string Added;
		std::string Removed;
		std::string Renamed;
		UIPackChange Change;
		UIMissionBrowserState Fresh;
		int Shows = 0;
		int LastShown = -1;
		bool Blank = false;
};


// Missions in battle-file order: YR Allied, YR Soviet, RA2 Allied (one cannot start), RA2 Allied, and a testing one.
UIMissionBrowserState Sample_State(void)
{
	UIMissionBrowserState state;
	state.Missions = {
		Make_Mission("YR_ALL01", "ALL01UMD.MAP", UI_BROWSER_YR_ALLIED, true, 1),
		Make_Mission("YR_SOV01", "SOV01UMD.MAP", UI_BROWSER_YR_SOVIET, true, 2),
		Make_Mission("RA2_ALL01", "ALL01T.MAP", UI_BROWSER_RA2_ALLIED, false, 3),
		Make_Mission("RA2_ALL02", "ALL02S.MAP", UI_BROWSER_RA2_ALLIED, true, 4),
		Make_Mission("DEBUG_ALL02", "ALL02UMD.MAP", UI_BROWSER_TESTING, true, 5),
	};
	state.Difficulties = { UIChoice{0, "Easy"}, UIChoice{1, "Normal"}, UIChoice{2, "Hard"} };
	state.Difficulty = 1;
	return(state);
}


void Test_Groups_And_Rows(void)
{
	UIMissionBrowserState state = Sample_State();
	UI_Mission_Browser_Build_Groups(state);

	Check(state.Groups.size() == 4, "only the groups with missions are made");
	Check(state.Groups[0].Type == UI_BROWSER_YR_ALLIED && state.Groups[1].Type == UI_BROWSER_YR_SOVIET
		&& state.Groups[2].Type == UI_BROWSER_RA2_ALLIED && state.Groups[3].Type == UI_BROWSER_TESTING,
		"the groups follow the order of the types, whatever the battle file's order");
	Check(!state.Groups[3].Expanded, "the testing group starts closed");
	Check(state.Groups[2].Missions.size() == 2 && state.Groups[2].Missions[0] == 2, "a group keeps its missions in list order");

	UI_Mission_Browser_Layout(state);
	// Four headers, and the missions of the three open groups.
	Check(state.Rows.size() == 8, "a closed group gives its header and none of its missions");
	Check(state.Rows[0].Header && state.Rows[0].Text == "[-] Yuri's Revenge: Allied (1)", "an open header shows the open sign, its title and count");
	Check(state.Rows[6].Header == false && state.Rows[7].Header && state.Rows[7].Text == "[+] Testing (1)",
		"a closed header shows the closed sign");
	Check(state.Rows[7].Index == 3 && !state.Rows[7].Selected, "a header's index is its group");

	bool cannot_start_marked = false;
	for (UIBrowserRow const & row : state.Rows) {
		if (!row.Header && row.Disabled && row.Text.find("(cannot start)") != std::string::npos) {
			cannot_start_marked = true;
		}
	}
	Check(cannot_start_marked, "a mission that cannot start is greyed out and marked in its text, not by colour alone");
}


void Test_Selection_Opens_Group(void)
{
	UIMissionBrowserState state = Sample_State();
	state.Selected = 4;
	UI_Mission_Browser_Build_Groups(state);
	Check(state.Groups[3].Expanded, "a selected mission opens its group, even one that starts closed");

	UI_Mission_Browser_Layout(state);
	bool selected_row = false;
	for (UIBrowserRow const & row : state.Rows) {
		if (!row.Header && row.Selected && row.Index == 4) {
			selected_row = true;
		}
	}
	Check(selected_row, "the selected mission's row is marked selected");
}


void Test_Presenter(void)
{
	FakeServiceClass service;
	UIMissionBrowserPresenterClass presenter(service, Sample_State());

	Check(presenter.State.Selected == -1 && presenter.State.Notice == "Pick a mission to start it.",
		"the browser opens with nothing selected and says how to start");
	Check(!presenter.State.Playable && service.Shows == 0, "nothing shows until a mission is picked");

	// Row 0 is the Yuri's Revenge Allied header; closing it removes its one mission from the list.
	presenter.Execute(UIIntent{"rowclick", 0, std::string()});
	Check(!presenter.State.Groups[0].Expanded && presenter.State.Rows.size() == 7, "a header row closes its group");
	presenter.Execute(UIIntent{"rowclick", 0, std::string()});
	Check(presenter.State.Groups[0].Expanded && presenter.State.Rows.size() == 8, "a second click opens the group again");

	// Row 1 is the first Allied mission.
	presenter.Execute(UIIntent{"rowclick", 1, std::string()});
	Check(presenter.State.Selected == 0 && presenter.State.Title == "Title of YR_ALL01" && presenter.State.Briefing == "Briefing for YR_ALL01",
		"a click on a mission row selects it and shows its briefing");
	Check(presenter.State.MapName == "ALL01UMD.MAP" && presenter.State.Subtitle == "Yuri's Revenge: Allied" && presenter.State.Playable,
		"the selection carries its map, its group and whether it can start");

	presenter.Execute(UIIntent{"difficulty", 2, std::string()});
	Check(presenter.State.Difficulty == 2, "a difficulty from the list is taken");
	presenter.Execute(UIIntent{"difficulty", 9, std::string()});
	Check(presenter.State.Difficulty == 2, "a difficulty outside the list is refused");

	presenter.Execute(UIIntent{"ok", 0, std::string()});
	Check(presenter.Picked.has_value() && *presenter.Picked == 1 && presenter.Result.has_value()
		&& *presenter.Result == UI_RESULT_ACCEPTED, "Play accepts the selected mission's campaign");
}


void Test_Blank_Briefing_Is_Explained(void)
{
	FakeServiceClass service;
	service.Blank = true;
	UIMissionBrowserPresenterClass presenter(service, Sample_State());

	presenter.Execute(UIIntent{"rowclick", 1, std::string()});
	Check(presenter.State.Briefing == "This mission has no briefing.", "a mission with no briefing text says so");
}


void Test_Header_Click_Toggles_Group(void)
{
	FakeServiceClass service;
	UIMissionBrowserPresenterClass presenter(service, Sample_State());

	// Row 4 is the Red Alert 2 Allied header.
	presenter.Execute(UIIntent{"rowclick", 4, std::string()});
	Check(presenter.State.Selected == -1 && !presenter.State.Groups[2].Expanded, "a header click closes its group and selects nothing");
	Check(service.Shows == 0, "a header click does not show a mission");
}


void Test_Unplayable_Mission(void)
{
	FakeServiceClass service;
	UIMissionBrowserPresenterClass presenter(service, Sample_State());

	// Row 5 is the Red Alert 2 mission whose map is missing.
	presenter.Execute(UIIntent{"rowclick", 5, std::string()});
	Check(presenter.State.Selected == 2 && !presenter.State.Playable && presenter.State.Notice == "The map is missing.",
		"a mission that cannot start is selected and shows its reason");

	presenter.Execute(UIIntent{"rowplay", 5, std::string()});
	Check(!presenter.Picked.has_value() && !presenter.Result.has_value(), "a double click does not start a mission that cannot start");
	presenter.Execute(UIIntent{"ok", 0, std::string()});
	Check(!presenter.Result.has_value(), "Play does nothing for a mission that cannot start");
}


void Test_Double_Click_Plays(void)
{
	FakeServiceClass service;
	UIMissionBrowserPresenterClass presenter(service, Sample_State());

	presenter.Execute(UIIntent{"rowplay", 1, std::string()});
	Check(presenter.Picked.has_value() && *presenter.Picked == 1 && presenter.State.Selected == 0,
		"a double click on a mission row selects it and plays it");
}


void Test_Cancel_And_Empty_Play(void)
{
	FakeServiceClass service;
	UIMissionBrowserPresenterClass presenter(service, Sample_State());

	presenter.Execute(UIIntent{"ok", 0, std::string()});
	Check(!presenter.Result.has_value(), "Play with no mission selected does nothing");
	presenter.Execute(UIIntent{"cancel", 0, std::string()});
	Check(presenter.Result.has_value() && *presenter.Result == UI_RESULT_CANCELLED && !presenter.Picked.has_value(),
		"Back cancels without a pick");
}


void Test_Remembered_Mission(void)
{
	FakeServiceClass service;
	UIMissionBrowserState remembered = Sample_State();
	remembered.Selected = 3;
	UI_Mission_Browser_Build_Groups(remembered);
	UIMissionBrowserPresenterClass presenter(service, remembered);

	Check(presenter.State.Selected == 3 && presenter.State.Playable && service.Shows == 1 && service.LastShown == 3,
		"a remembered mission is selected and its briefing shown when the browser opens");
}


void Test_Won_Text(void)
{
	UIMissionBrowserState state = Sample_State();
	state.ShowProgress = true;
	state.Missions[0].Completed = true;
	state.Missions[0].WonLevel = 2;
	state.Missions[1].Completed = true;
	state.Missions[3].Completed = true;
	state.Missions[3].WonLevel = 0;
	UI_Mission_Browser_Build_Groups(state);

	Check(UI_Mission_Browser_Won_Text(state, state.Missions[0]) == "Won on Hard", "a mission won on Hard says so in words");
	Check(UI_Mission_Browser_Won_Text(state, state.Missions[3]) == "Won on Easy", "a mission won on Easy says so");
	Check(UI_Mission_Browser_Won_Text(state, state.Missions[1]) == "Won", "a win with no difficulty on record is just won");
	Check(UI_Mission_Browser_Won_Text(state, state.Missions[2]).empty(), "a mission not won says nothing");
	Check(UI_Mission_Browser_Medal(state, state.Missions[0]) == UI_MEDAL_GOLD, "a win on Hard carries a gold star");
	Check(UI_Mission_Browser_Medal(state, state.Missions[3]) == UI_MEDAL_BRONZE, "a win on Easy carries a bronze star");
	Check(UI_Mission_Browser_Medal(state, state.Missions[1]) == UI_MEDAL_OUTLINE, "a win with no difficulty on record carries an outline");
	Check(UI_Mission_Browser_Medal(state, state.Missions[2]) == UI_MEDAL_NONE, "a mission not won carries no star");
	state.Missions[3].WonLevel = 1;
	Check(UI_Mission_Browser_Medal(state, state.Missions[3]) == UI_MEDAL_SILVER, "a win on Normal carries a silver star");
	state.Missions[3].WonLevel = 0;

	state.Difficulties = { UIChoice{0, "Cadet"}, UIChoice{1, "Officer"}, UIChoice{2, "General"} };
	Check(UI_Mission_Browser_Won_Text(state, state.Missions[0]) == "Won on General", "a mod's own difficulty names are used");
	state.Missions[0].WonLevel = 7;
	Check(UI_Mission_Browser_Won_Text(state, state.Missions[0]) == "Won", "a level the difficulty list lacks falls back to won");

	UI_Mission_Browser_Layout(state);
	bool status_row = false;
	for (UIBrowserRow const & row : state.Rows) {
		if (!row.Header && row.Index == 3) {
			status_row = (row.Status == "Cadet" && row.Medal == UI_MEDAL_BRONZE);
		}
	}
	Check(status_row, "the row of a won mission carries its star and difficulty");

	FakeServiceClass service;
	UIMissionBrowserPresenterClass presenter(service, state);
	presenter.Execute(UIIntent{"rowclick", 1, std::string()});
	Check(presenter.State.Selected == 0 && presenter.State.Won == UI_Mission_Browser_Won_Text(state, state.Missions[presenter.State.Selected]),
		"the details show the selected mission's win");

	state.ShowProgress = false;
	Check(UI_Mission_Browser_Won_Text(state, state.Missions[0]).empty() && UI_Mission_Browser_Medal(state, state.Missions[0]) == UI_MEDAL_NONE,
		"nothing is shown when the mission progress setting is off");
}


void Test_First_Playable(void)
{
	// The Red Alert 2 mission comes first in the list, but Yuri's Revenge's group is shown first, so it is the default.
	UIMissionBrowserState state;
	state.Missions = {
		Make_Mission("RA2_ALL01", "ALL01T.MAP", UI_BROWSER_RA2_ALLIED, true, 1),
		Make_Mission("YR_ALL01", "ALL01UMD.MAP", UI_BROWSER_YR_ALLIED, true, 2),
	};
	Check(UI_Mission_Browser_First_Playable(state) == 1, "the default mission is the first in the order the list shows the groups");

	state.Missions[1].Playable = false;
	Check(UI_Mission_Browser_First_Playable(state) == 0, "a mission that cannot start is skipped");

	state.Missions[1].Playable = true;
	state.Missions[1].Title = state.Missions[1].Key;
	Check(UI_Mission_Browser_First_Playable(state) == 0, "a mission titled by its bare key comes after a described one");
	state.Missions[0].Playable = false;
	Check(UI_Mission_Browser_First_Playable(state) == 1, "a bare-key mission is still chosen when nothing else can start");
	state.Missions[1].Title = "Title of YR_ALL01";
	state.Missions[0].Playable = true;
	state.Missions[1].Playable = false;

	state.Missions[0].Playable = false;
	Check(UI_Mission_Browser_First_Playable(state) == -1, "nothing is chosen when no mission can start");
}


void Test_Rows_Ignore_Stale_Indexes(void)
{
	FakeServiceClass service;
	UIMissionBrowserPresenterClass presenter(service, Sample_State());

	presenter.Execute(UIIntent{"rowclick", 99, std::string()});
	presenter.Execute(UIIntent{"rowclick", -1, std::string()});
	Check(presenter.State.Selected == -1 && service.Shows == 0, "a row index outside the list changes nothing");
}


UIBrowserMission Pack_Mission(char const * key, char const * map, char const * pack, int campaign)
{
	UIBrowserMission mission = Make_Mission(key, map, UI_BROWSER_OTHER, true, campaign);
	mission.Pack = pack;
	return(mission);
}


MissionListType Pack_List(std::initializer_list<char const *> headings, char const * map, char const * title)
{
	MissionListType list;
	for (char const * heading : headings) {
		list.Headings.push_back(heading);
	}
	MissionListMissionType entry;
	entry.Scenario = map;
	entry.Title = title;
	list.Missions.push_back(entry);
	return(list);
}


// Two packs that each have a mission1.map and a heading "Part 1", and a missing list for the third.
void Test_Packs_Keep_Their_Own_Missions(void)
{
	UIMissionBrowserState state;
	state.Missions = {
		Pack_Mission("1.M1", "MISSION1.MAP", "A/", 10),
		Pack_Mission("2.M1", "MISSION1.MAP", "B/", 11),
		Pack_Mission("2.M2", "MISSION2.MAP", "B/", 12),
		Pack_Mission("3.M1", "MISSION1.MAP", "C/", 13),
	};

	MissionListType const list_a = UI_Mission_Browser_Name_Pack_List(Pack_List({"Part 1", "Part 2"}, "mission1.map", "A one"), "Alpha");
	Check(list_a.Headings.size() == 2 && list_a.Headings[0] == "Alpha: Part 1" && list_a.Headings[1] == "Alpha: Part 2",
		"a list with two headings carries the pack's name before each");
	Check(UI_Mission_Browser_Apply_List(state, list_a, "A/") == 1, "a pack's list places its own mission");

	MissionListType const list_b = UI_Mission_Browser_Name_Pack_List(Pack_List({"Part 1", "Part 2"}, "mission1.map", "B one"), "Beta");
	Check(UI_Mission_Browser_Apply_List(state, list_b, "B/") == 1, "a second pack's list places its mission of the same map name");

	int a = -1;
	int b = -1;
	for (int index = 0; index < (int)state.Missions.size(); index++) {
		if (state.Missions[index].Key == "1.M1") a = index;
		if (state.Missions[index].Key == "2.M1") b = index;
	}
	Check(a >= 0 && state.Missions[a].Title == "A one" && state.Missions[b].Title == "B one",
		"two packs' maps of one name each take their own pack's title");
	Check(state.ListHeadings.size() == 4 && state.ListHeadings[2] == "Beta: Part 1",
		"the same heading in two packs makes two headings, each with its pack's name");

	UI_Mission_Browser_Place_Rest(state, "B/", "Beta");
	UI_Mission_Browser_Place_Rest(state, "C/", "Gamma");
	int placed_c = -1;
	int placed_b2 = -1;
	for (UIBrowserMission const & mission : state.Missions) {
		if (mission.Key == "3.M1") placed_c = mission.ListGroup;
		if (mission.Key == "2.M2") placed_b2 = mission.ListGroup;
	}
	Check(placed_c >= 0 && state.ListHeadings[placed_c] == "Gamma", "a pack with no list is under a heading of its name");
	Check(placed_b2 >= 0 && state.ListHeadings[placed_b2] == "Beta", "a pack's mission its list leaves out is under a heading of its name");

	MissionListType one = UI_Mission_Browser_Name_Pack_List(Pack_List({"Only"}, "m.map", "t"), "Delta");
	Check(one.Headings.size() == 1 && one.Headings[0] == "Delta", "a list with one heading takes the pack's name alone");
	MissionListType none = UI_Mission_Browser_Name_Pack_List(MissionListType(), "Delta");
	Check(none.Headings.size() == 1 && none.Headings[0] == "Delta", "a list with no heading takes the pack's name alone");

	MissionListType hostile = UI_Mission_Browser_Name_Pack_List(Pack_List({"<b>x</b>", "{{y}}"}, "m.map", "t"), "[[TXT_X]]");
	Check(hostile.Headings[0] == "[[TXT_X]]: <b>x</b>", "a heading's text is kept as it is and never read as markup");
}


UIMissionBrowserState Two_Sided_State(void)
{
	UIMissionBrowserState state = Sample_State();
	state.Missions.pop_back();
	state.Other.Missions = {Pack_Mission("1.M1", "MISSION1.MAP", "A/", 10), Pack_Mission("1.M2", "MISSION2.MAP", "A/", 11)};
	state.Other.Selected = 1;
	state.Other.Empty = "No mission packs";
	state.Other.EmptyNote = "Turn one on in Options, Mods.";
	state.Empty = "No missions";
	UI_Mission_Browser_Build_Groups(state);
	UI_Mission_Browser_Layout(state);
	return(state);
}


void Test_Two_Sides(void)
{
	FakeServiceClass service;
	UIMissionBrowserState state = Two_Sided_State();
	state.Selected = 1;
	UIMissionBrowserPresenterClass presenter(service, state);
	Check(!presenter.State.Custom && presenter.State.Selected == 1, "the Campaign side opens with its selection");

	presenter.Execute(UIIntent{"side", 1, std::string()});
	Check(presenter.State.Custom && presenter.State.Missions.size() == 2 && presenter.State.Selected == 1,
		"the toggle shows the Custom side with its own selection");
	Check(presenter.State.Title == "Title of 1.M2" && presenter.State.HasMission, "the briefing follows the Custom side's mission");

	presenter.Execute(UIIntent{"rowclick", 1, std::string()});
	presenter.Execute(UIIntent{"side", 0, std::string()});
	Check(!presenter.State.Custom && presenter.State.Selected == 1 && presenter.State.Title == "Title of YR_SOV01",
		"going back restores the Campaign side's own selection");
	presenter.Execute(UIIntent{"side", 1, std::string()});
	Check(presenter.State.Selected != 1 || presenter.State.Title == "Title of 1.M2", "the Custom side keeps the mission picked there");
	presenter.Execute(UIIntent{"side", 1, std::string()});
	Check(presenter.State.Custom, "pressing the side already on show changes nothing");

	presenter.Execute(UIIntent{"ok", 0, std::string()});
	Check(presenter.Picked.has_value() && (*presenter.Picked == 10 || *presenter.Picked == 11), "Play starts the Custom side's mission");
}


// Both sides share the difficulty and the display options, whichever opens first.
void Test_Joined_Sides(void)
{
	UIMissionBrowserState campaign = Sample_State();
	campaign.Difficulties.resize(3);
	campaign.Difficulty = 2;
	campaign.ShowIds = true;
	campaign.ShowProgress = true;

	UIMissionBrowserState custom = Sample_State();
	custom.Missions.pop_back();
	std::size_t const custom_count = custom.Missions.size();

	UIMissionBrowserState const shown = UI_Mission_Browser_Join_Sides(campaign, custom, true);
	Check(shown.Custom && shown.Missions.size() == custom_count && shown.Other.Missions.size() == campaign.Missions.size(),
		"the Custom side can open first");
	Check(shown.Difficulties.size() == 3 && shown.Difficulty == 2 && shown.ShowIds && shown.ShowProgress,
		"the Custom side keeps the difficulty and the display options");

	UIMissionBrowserState const stock = UI_Mission_Browser_Join_Sides(campaign, custom, false);
	Check(!stock.Custom && stock.Missions.size() == campaign.Missions.size() && stock.Other.Missions.size() == custom_count
		&& stock.Difficulty == 2, "the Campaign side opens with the other side kept");
}


void Test_Empty_Custom_Side(void)
{
	FakeServiceClass service;
	UIMissionBrowserState state = Sample_State();
	state.Missions.pop_back();
	state.Selected = 0;
	state.Other.Empty = "No mission packs";
	state.Other.EmptyNote = "Turn one on in Options, Mods.";
	UIMissionBrowserPresenterClass presenter(service, state);

	presenter.Execute(UIIntent{"side", 1, std::string()});
	Check(presenter.State.Custom && presenter.State.Rows.empty() && presenter.State.Empty == "No mission packs"
		&& presenter.State.EmptyNote == "Turn one on in Options, Mods.", "an empty Custom side says so in words");
	Check(!presenter.State.Playable && !presenter.State.HasMission, "Play is off on an empty side");
	presenter.Execute(UIIntent{"ok", 0, std::string()});
	Check(!presenter.Picked.has_value(), "Play does nothing on an empty side");
	presenter.Execute(UIIntent{"side", 0, std::string()});
	Check(!presenter.State.Custom && presenter.State.Playable, "the Campaign side comes back playable");
}

}


// Two packs, one with two headings, and a third that has no mission left.
UIMissionBrowserState Pack_State(void)
{
	UIMissionBrowserState state;
	state.Missions = {
		Make_Mission("A1", "M1.MAP", UI_BROWSER_OTHER, true, 1),
		Make_Mission("A2", "M2.MAP", UI_BROWSER_OTHER, true, 2),
		Make_Mission("SAME", "M1.MAP", UI_BROWSER_OTHER, false, 3),
		Make_Mission("B2", "M2.MAP", UI_BROWSER_OTHER, true, 4),
	};
	state.Missions[0].Pack = state.Missions[1].Pack = "Mods\\A\\";
	state.Missions[2].Pack = state.Missions[3].Pack = "Mods\\B\\";
	state.Missions[3].Completed = true;
	state.Packs = { UIBrowserPack{"Mods\\A\\", "Alpha", "A2"}, UIBrowserPack{"Mods\\B\\", "Beta", ""}, UIBrowserPack{"Mods\\C\\", "Gamma", ""} };
	MissionListType list;
	list.Headings = { "One", "Two" };
	list.Missions.resize(2);
	list.Missions[0].Scenario = "M1.MAP";
	list.Missions[0].Title = "First";
	list.Missions[1].Scenario = "M2.MAP";
	list.Missions[1].Title = "Second";
	list.Missions[1].Heading = 1;
	UI_Mission_Browser_Apply_List(state, UI_Mission_Browser_Name_Pack_List(list, "Alpha"), "Mods\\A\\", "Alpha");
	UI_Mission_Browser_Place_Rest(state, "Mods\\B\\", "Beta");
	return(state);
}


void Test_Pack_Selector(void)
{
	UIMissionBrowserState custom = Pack_State();
	UI_Mission_Browser_Show_Pack(custom, "");
	Check(custom.PackChoices.size() == 4 && custom.PackChoices[0].Label == "All packs" && custom.PackChoices[2].Label == "Beta" && custom.PackChoice == 0,
		"the selector has one entry for all packs and one for each");
	Check(custom.PackCount == "4 missions", "the count says how many missions all packs have");
	custom.Selected = UI_Mission_Browser_First_Playable(custom);
	UI_Mission_Browser_Build_Groups(custom);

	FakeServiceClass service;
	UIMissionBrowserState campaign = Sample_State();
	campaign.ShowProgress = true;
	UIMissionBrowserPresenterClass browser(service, UI_Mission_Browser_Join_Sides(campaign, custom, true));
	Check(browser.State.Custom && browser.State.Title == "First" && browser.State.Rows.size() == 7, "all packs are listed under three headings");
	Check(browser.State.Rows[0].Text == "[-] Alpha: One (0 / 1 completed)", "a heading names its pack while all packs show");

	browser.Execute(UIIntent{"pack", 1, std::string()});
	Check(browser.State.PackShown == "Mods\\A\\" && browser.State.Rows.size() == 4 && browser.State.Rows[0].Text == "[-] One (0 / 1 completed)",
		"one pack alone shows its own headings without its name");
	Check(browser.State.PackCount == "2 missions, 0 won", "the count is that of the pack");
	Check(browser.State.Title == "Second", "the mission last selected in the pack is selected again");

	browser.Execute(UIIntent{"pack", 2, std::string()});
	Check(browser.State.Rows.size() == 3 && browser.State.Missions[browser.State.Selected].Key == "B2", "a pack with no remembered mission selects the first that can start");
	Check(browser.State.PackCount == "2 missions, 1 won", "won missions are counted for the pack");
	Check(browser.State.Packs[1].LastMission == "B2", "the selected mission is kept for its pack");
	int const shows = service.Shows;
	browser.Execute(UIIntent{"pack", 2, std::string()});
	Check(service.Shows == shows, "the choice that is in force changes nothing");

	browser.Execute(UIIntent{"pack", 3, std::string()});
	Check(browser.State.Rows.empty() && !browser.State.HasMission && !browser.State.Playable && browser.State.PackCount == "0 missions, 0 won", "a pack without missions shows none");
	browser.Execute(UIIntent{"pack", 0, std::string()});
	Check(browser.State.Rows.size() == 7 && browser.State.HasMission, "all packs are back");

	browser.Execute(UIIntent{"side", 0, std::string()});
	Check(!browser.State.Custom && browser.State.Missions.size() == 5, "the Campaign side is not filtered");
	browser.Execute(UIIntent{"pack", 2, std::string()});
	Check(browser.State.PackChoice == 0, "the selector does nothing on the Campaign side");
}


void Test_One_And_No_Pack(void)
{
	UIMissionBrowserState one = Pack_State();
	one.Packs.resize(1);
	one.Missions.erase(one.Missions.begin() + 2, one.Missions.end());
	UI_Mission_Browser_Show_Pack(one, "");
	Check(one.PackChoices.size() == 1 && one.PackChoices[0].Label == "Alpha" && one.PackShown == "Mods\\A\\", "one pack is the only entry and is chosen");

	UIMissionBrowserState none;
	UI_Mission_Browser_Show_Pack(none, "Mods\\A\\");
	Check(none.PackChoices.size() == 1 && none.PackChoices[0].Label == "No packs" && none.PackShown.empty() && none.PackCount.empty(), "no pack gives one entry that says so");
}


void Test_Pack_Changes(void)
{
	UIMissionBrowserState custom = Pack_State();
	UI_Mission_Browser_Show_Pack(custom, "");
	FakeServiceClass service;
	service.Fresh = UI_Mission_Browser_Join_Sides(Sample_State(), custom, false);
	UIMissionBrowserPresenterClass browser(service, service.Fresh);

	browser.Refresh();
	Check(service.Added.empty(), "nothing is added while nothing is dropped");

	// A cancelled install changes nothing.
	service.Dropped = "dropped.zip";
	browser.Refresh();
	Check(service.Added == "dropped.zip;" && !browser.State.Custom && browser.State.PackNote.empty(), "a dropped file is handed on once, and a cancelled install changes nothing");

	service.Change = UIPackChange{true, "Mods\\B\\", "Beta added", true, "2 files were left out."};
	browser.Execute(UIIntent{"addpack", 0, std::string()});
	Check(service.Added == "dropped.zip;picked.zip;" && browser.State.Custom && browser.State.PackShown == "Mods\\B\\" && browser.State.OnePack,
		"a pack added from the Campaign side is shown on the Custom side");
	Check(browser.State.Playable && browser.State.Missions[browser.State.Selected].Pack == "Mods\\B\\", "its first mission is ready to start");
	Check(browser.State.PackNote == "Beta added: 2 missions. 2 files were left out.", "the line under the selector says what was added");

	browser.Execute(UIIntent{"renamepack", 0, std::string()});
	Check(browser.State.Renaming && browser.State.PackName == "Beta" && browser.State.PackNote.empty(), "renaming starts from the name");
	browser.Execute(UIIntent{"packname", 0, "  "});
	browser.Execute(UIIntent{"savename", 0, std::string()});
	Check(browser.State.Renaming && service.Renamed.empty(), "an empty name is not taken");
	browser.Execute(UIIntent{"cancel", 0, std::string()});
	Check(!browser.State.Renaming && !browser.Result.has_value(), "Escape ends the renaming and not the screen");
	browser.Execute(UIIntent{"renamepack", 0, std::string()});
	browser.Execute(UIIntent{"packname", 0, " Better "});
	browser.Execute(UIIntent{"ok", 0, std::string()});
	Check(!browser.State.Renaming && service.Renamed == "Mods\\B\\=Better" && !browser.Picked.has_value(), "Enter saves the name and starts nothing");

	service.Change = UIPackChange{true, std::string(), "Beta was removed.", false, std::string()};
	browser.Execute(UIIntent{"removepack", 0, std::string()});
	Check(service.Removed == "Mods\\B\\" && browser.State.PackShown.empty() && browser.State.PackNote == "Beta was removed.", "a removed pack leaves the choice at all packs");
	service.Removed.clear();
	browser.Execute(UIIntent{"removepack", 0, std::string()});
	browser.Execute(UIIntent{"renamepack", 0, std::string()});
	Check(service.Removed.empty() && !browser.State.Renaming, "all packs at once cannot be removed or renamed");
}


int main(void)
{
	Test_Pack_Changes();
	Test_Packs_Keep_Their_Own_Missions();
	Test_Two_Sides();
	Test_Joined_Sides();
	Test_Empty_Custom_Side();
	Test_Scenario_Prefix();
	Test_Mission_File();
	Test_Groups_And_Rows();
	Test_Selection_Opens_Group();
	Test_Presenter();
	Test_Header_Click_Toggles_Group();
	Test_Blank_Briefing_Is_Explained();
	Test_Unplayable_Mission();
	Test_Double_Click_Plays();
	Test_Cancel_And_Empty_Play();
	Test_Remembered_Mission();
	Test_Won_Text();
	Test_First_Playable();
	Test_Rows_Ignore_Stale_Indexes();

	std::printf("%d of %d checks passed\n", Checked - Failures, Checked);
	return(Failures == 0 ? 0 : 1);
}
