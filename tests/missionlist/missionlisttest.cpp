/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Pins how a client mission list (INI/Battle.ini, INI/BattleClient.ini) is read and how the mission browser groups its
// missions by it, from list text written for this test. No game data is read.

#include "missionlist.h"
#include "ui/screens/missionbrowser/uimissionbrowser.h"

#include <cstdio>
#include <string>

namespace {

int Failures = 0;


void Check(bool condition, char const * what)
{
	std::printf("%-72s %s\n", what, condition ? "ok" : "FAILED");
	if (!condition) {
		Failures++;
	}
}


// The shape of Mental Omega's list: heading sections, a spacer, missions, a value that names no section, a mission with a
// comment after its key, an Enabled=no mission and a mission before any heading.
char const * const LIST =
	"[ACT1]\n"
	"Description=---- Act One ----\n"
	"[ACT2]\n"
	"Description=-------- Act Two --------\n"
	"[NULL]\n"
	"Description=      \n"
	"[Battles]\n"
	"0=FIRST     ; a comment\n"
	"A1=ACT1\n"
	"1=ONE\n"
	"1b=NOSUCHSECTION\n"
	"2=TWO\n"
	"N1=NULL\n"
	"A2=ACT2\n"
	"3=THREE\n"
	"4=FOUR\n"
	"[FIRST]\n"
	"Scenario=FIRST.MAP\n"
	"Description=Before any heading\n"
	"[ONE]\n"
	"Scenario=ONE.MAP\n"
	"Description=Mission One ; trimmed\n"
	"LongDescription=Line one@@Line three\n"
	"[TWO]\n"
	"Scenario=two.map\n"
	"[THREE]\n"
	"Scenario=THREE.MAP\n"
	"Description=Mission Three\n"
	"Enabled=no\n"
	"[FOUR]\n"
	"Scenario=MISSING.MAP\n"
	"Description=Mission Four\n";


UIBrowserMission Make_Mission(char const * key, char const * map, UIBrowserGroupType group, int campaign)
{
	UIBrowserMission mission;
	mission.Key = key;
	mission.Title = key;
	mission.Map = map;
	mission.Group = group;
	mission.Campaign = campaign;
	return(mission);
}


class FakeServiceClass : public UIMissionBrowserServiceClass
{
	public:
		virtual void Show_Mission(UIMissionBrowserState & state, int) override
		{
			state.Briefing = "Game briefing";
		}
};


void Check_Parse(void)
{
	MissionListType const list = Mission_List_Parse(LIST);

	Check(list.Headings.size() == 3, "a heading section starts a group; a blank one is a spacer");
	Check(list.Headings.size() == 3 && list.Headings[0] == "Missions" && list.Headings[1] == "Act One" && list.Headings[2] == "Act Two",
		"the dashes around a heading are cut and a mission before any heading gets Missions");
	Check(list.Missions.size() == 5, "a value that names no section is passed over");
	Check(list.Missions.size() == 5 && list.Missions[0].Scenario == "FIRST.MAP" && list.Missions[0].Heading == 0
		&& list.Missions[1].Heading == 1 && list.Missions[2].Heading == 1 && list.Missions[3].Heading == 2,
		"the missions keep the list's order and belong to the heading before them");
	Check(list.Missions.size() == 5 && list.Missions[1].Title == "Mission One", "a comment after the value is not part of the name");
	Check(list.Missions.size() == 5 && list.Missions[1].Description == "Line one\n\nLine three", "@ in a long description is a line break");
	Check(list.Missions.size() == 5 && list.Missions[2].Title == "Undefined mission", "a mission without Description= is named as the client names it");
	Check(list.Missions.size() == 5 && list.Missions[1].Enabled && !list.Missions[3].Enabled, "Enabled=no turns a mission off");

	Check(Mission_List_Parse("[Other]\nA=B\n").Is_Empty(), "a file without [Battles] gives an empty list");
	Check(Mission_List_Parse("").Is_Empty(), "an empty file gives an empty list");
	Check(Mission_List_Load("no such file.ini").Is_Empty(), "a missing file gives an empty list");
}


void Check_Browser(void)
{
	UIMissionBrowserState state;
	state.Missions = {
		Make_Mission("EXTRA", "EXTRA.MAP", UI_BROWSER_YR_ALLIED, 0),
		Make_Mission("THREE", "THREE.MAP", UI_BROWSER_YR_SOVIET, 1),
		Make_Mission("TWO", "TWO.MAP", UI_BROWSER_OTHER, 2),
		Make_Mission("ONE", "ONE.MAP", UI_BROWSER_OTHER, 3),
		Make_Mission("TEST", "TEST.MAP", UI_BROWSER_TESTING, 4),
		Make_Mission("EPILOGUE", "EPILOGUE.MAP", UI_BROWSER_OTHER, 5),
	};
	state.Missions[5].Ending = true;

	int const placed = UI_Mission_Browser_Apply_List(state, Mission_List_Parse(LIST));
	Check(placed == 3, "a list mission with no campaign (FIRST, MISSING) is passed over");
	Check(state.Missions[0].Key == "ONE" && state.Missions[1].Key == "TWO" && state.Missions[2].Key == "THREE"
		&& state.Missions[3].Key == "EXTRA" && state.Missions[4].Key == "TEST" && state.Missions[5].Key == "EPILOGUE", "the listed missions come first in list order, the rest keep theirs");
	Check(state.Missions[0].Title == "Mission One" && state.Missions[1].Title == "Undefined mission", "a listed mission takes the list's name");
	Check(!state.Missions[2].Playable && !state.Missions[2].Reason.empty(), "a mission the list turns off cannot start");
	Check(state.Missions[3].Title == "EXTRA" && state.Missions[3].ListGroup < 0, "an unlisted mission keeps its name and its own group");

	UI_Mission_Browser_Build_Groups(state);
	Check(state.Groups.size() == 5, "the list's groups come first, then the groups of the missions it omits");
	Check(UI_Mission_Browser_Group_Name(state, state.Groups[0]) == "Act One" && state.Groups[0].Missions.size() == 2
		&& UI_Mission_Browser_Group_Name(state, state.Groups[1]) == "Act Two",
		"a list group shows its heading and holds the missions in list order");
	Check(state.Groups[2].Type == UI_BROWSER_YR_ALLIED && state.Groups[3].Type == UI_BROWSER_ENDINGS && state.Groups[4].Type == UI_BROWSER_TESTING,
		"an unlisted mission stays in its own group after the list's, and one that ends the game joins the endings");
	Check(UI_Mission_Browser_First_Playable(state) == 0, "the browser opens on the list's first mission");

	FakeServiceClass service;
	state.Selected = 0;
	UIMissionBrowserPresenterClass presenter(service, state);
	Check(presenter.State.Briefing == "Line one\n \nLine three", "the list's long description is the briefing, its blank lines kept");
	Check(presenter.State.Subtitle == "Act One", "the subtitle is the list's heading");
	Check(presenter.State.Rows.size() > 2 && presenter.State.Rows[0].Text == "[-] Act One (2)", "the header shows the heading and its count");

	presenter.Execute(UIIntent{"rowclick", 4, std::string()});
	Check(presenter.State.Briefing == "Game briefing", "a mission with no long description keeps the game's briefing");
}


void Check_Plain_List(void)
{
	UIMissionBrowserState state;
	state.Missions = {Make_Mission("A", "A.MAP", UI_BROWSER_YR_ALLIED, 0)};
	UI_Mission_Browser_Build_Groups(state);
	Check(state.Groups.size() == 1 && state.ListHeadings.empty() && state.Groups[0].ListGroup < 0,
		"with no mission list the groups are the stock ones");
}

}


int main(void)
{
	Check_Parse();
	Check_Browser();
	Check_Plain_List();

	std::printf("%s\n", Failures == 0 ? "all checks passed" : "CHECKS FAILED");
	return(Failures == 0 ? 0 : 1);
}
