/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"
#include "ui/screens/missionbrowser/uimissionbrowser.h"
#include "ui/uiclamp.h"

#include <utility>


namespace
{

char const * const GROUP_TITLES[UI_BROWSER_GROUP_COUNT] = {
	"Yuri's Revenge: Allied",
	"Yuri's Revenge: Soviet",
	"Red Alert 2: Allied",
	"Red Alert 2: Soviet",
	"Endings",
	"Other campaigns",
	"Testing",
};


/// <summary>
/// Puts a space on each empty line, since the page gives an empty line no height and a paragraph break would vanish.
/// </summary>
std::string Keep_Blank_Lines(std::string text)
{
	for (std::size_t at = text.find("\n\n"); at != std::string::npos; at = text.find("\n\n", at)) {
		text.insert(at + 1, " ");
	}
	return(text);
}

}


/// <summary>
/// Fetches the title of a group, as its header shows it.
/// </summary>
char const * UI_Mission_Browser_Group_Title(UIBrowserGroupType type)
{
	if (type < 0 || type >= UI_BROWSER_GROUP_COUNT) {
		return("");
	}
	return(GROUP_TITLES[type]);
}


/// <summary>
/// Returns the first mission that Play can start, walking the groups in the order of their type and each group's
/// missions in list order. That is the first playable line of the list, so the browser opens on the top of the list.
/// A mission named only by its campaign key, which a mod gives no description, comes after the described ones, so the
/// browser does not open on a bare identifier when a real title is on offer.
/// </summary>
int UI_Mission_Browser_First_Playable(UIMissionBrowserState const & state)
{
	int bare = -1;
	auto const consider = [&](int index, int group, int list_group) {
		UIBrowserMission const & mission = state.Missions[index];
		if (mission.ListGroup != list_group || (list_group < 0 && mission.Group != group) || !mission.Playable) {
			return(false);
		}
		if (stricmp(mission.Title.c_str(), mission.Key.c_str()) != 0) {
			return(true);
		}
		if (bare < 0) {
			bare = index;
		}
		return(false);
	};

	for (int heading = 0; heading < (int)state.ListHeadings.size(); heading++) {
		for (int index = 0; index < (int)state.Missions.size(); index++) {
			if (consider(index, 0, heading)) {
				return(index);
			}
		}
	}
	for (int type = 0; type < UI_BROWSER_GROUP_COUNT; type++) {
		for (int index = 0; index < (int)state.Missions.size(); index++) {
			if (consider(index, type, -1)) {
				return(index);
			}
		}
	}
	return(bare);
}


std::string UI_Mission_Browser_Group_Name(UIMissionBrowserState const & state, UIBrowserGroup const & group)
{
	if (Index_In_Range(group.ListGroup, state.ListHeadings.size())) {
		return(state.ListHeadings[group.ListGroup]);
	}
	return(UI_Mission_Browser_Group_Title(group.Type));
}


int UI_Mission_Browser_Apply_List(UIMissionBrowserState & state, MissionListType const & list)
{
	std::vector<UIBrowserMission> ordered;
	std::vector<bool> placed(state.Missions.size(), false);
	state.ListHeadings = list.Headings;

	for (MissionListMissionType const & entry : list.Missions) {
		for (int index = 0; index < (int)state.Missions.size(); index++) {
			UIBrowserMission & mission = state.Missions[index];
			if (placed[index] || _stricmp(mission.Map.c_str(), entry.Scenario.c_str()) != 0) {
				continue;
			}

			placed[index] = true;
			mission.Title = entry.Title;
			mission.Description = entry.Description;
			mission.ListGroup = entry.Heading;
			if (!entry.Enabled && mission.Playable) {
				mission.Playable = false;
				mission.Reason = "This mission is turned off in the mod's mission list.";
			}
			ordered.push_back(mission);
			break;
		}
	}

	int const count = (int)ordered.size();
	for (int index = 0; index < (int)state.Missions.size(); index++) {
		if (!placed[index]) {
			UIBrowserMission mission = state.Missions[index];
			if (mission.Ending && mission.Group != UI_BROWSER_TESTING) {
				mission.Group = UI_BROWSER_ENDINGS;
			}
			ordered.push_back(mission);
		}
	}
	state.Missions = std::move(ordered);
	return(count);
}


/// <summary>
/// Fills the groups from the missions. Groups are made in the order of their type, so a mission's place in the battle
/// file does not move it. The testing group starts closed, since its missions are kept for testing only.
/// </summary>
void UI_Mission_Browser_Build_Groups(UIMissionBrowserState & state)
{
	state.Groups.clear();
	for (int heading = 0; heading < (int)state.ListHeadings.size(); heading++) {
		UIBrowserGroup group;
		group.ListGroup = heading;
		for (int index = 0; index < (int)state.Missions.size(); index++) {
			if (state.Missions[index].ListGroup == heading) {
				group.Missions.push_back(index);
			}
		}
		if (!group.Missions.empty()) {
			state.Groups.push_back(group);
		}
	}

	for (int type = 0; type < UI_BROWSER_GROUP_COUNT; type++) {
		UIBrowserGroup group;
		group.Type = (UIBrowserGroupType)type;
		group.Expanded = (type != UI_BROWSER_TESTING);

		for (int index = 0; index < (int)state.Missions.size(); index++) {
			if (state.Missions[index].Group == type && state.Missions[index].ListGroup < 0) {
				group.Missions.push_back(index);
			}
		}

		if (!group.Missions.empty()) {
			state.Groups.push_back(group);
		}
	}

	// A selected mission is shown, so its group opens even when the group was closed.
	if (Index_In_Range(state.Selected, state.Missions.size())) {
		for (UIBrowserGroup & group : state.Groups) {
			for (int index : group.Missions) {
				if (index == state.Selected) {
					group.Expanded = true;
				}
			}
		}
	}
}


/// <summary>
/// Rebuilds the rows. Each group gives a header, and its missions follow it while the group is open. The header text
/// spells the open or closed state as a sign, so the state reads without colour.
/// </summary>
void UI_Mission_Browser_Layout(UIMissionBrowserState & state)
{
	state.Rows.clear();

	for (int group_index = 0; group_index < (int)state.Groups.size(); group_index++) {
		UIBrowserGroup const & group = state.Groups[group_index];

		UIBrowserRow header;
		header.Header = true;
		header.Collapsed = !group.Expanded;
		header.Index = group_index;
		header.Text = std::string(group.Expanded ? "[-] " : "[+] ") + UI_Mission_Browser_Group_Name(state, group)
			+ " (" + std::to_string(group.Missions.size()) + ")";
		state.Rows.push_back(header);

		if (!group.Expanded) {
			continue;
		}

		for (int index : group.Missions) {
			UIBrowserMission const & mission = state.Missions[index];

			UIBrowserRow row;
			row.Index = index;
			row.Selected = (index == state.Selected);
			row.Disabled = !mission.Playable;
			row.Text = mission.Title + (mission.Playable ? std::string() : std::string("  (cannot start)"));
			state.Rows.push_back(row);
		}
	}
}


/// <summary>
/// Makes the browser's presenter for a list. A mission selected in the state is shown at once.
/// </summary>
UIMissionBrowserPresenterClass::UIMissionBrowserPresenterClass(UIMissionBrowserServiceClass & service, UIMissionBrowserState state) :
	State(std::move(state)),
	Service(service)
{
	if (State.Groups.empty()) {
		UI_Mission_Browser_Build_Groups(State);
	}
	UI_Mission_Browser_Layout(State);
	if (Index_In_Range(State.Selected, State.Missions.size())) {
		Select(State.Selected);
	} else {
		State.Notice = "Pick a mission to start it.";
	}
}


/// <summary>
/// Carries out a request from the screen. A row's click opens or closes a group, or selects its mission; a double
/// click on a mission selects it and starts it when Play can. Play accepts the screen only for a mission that can start.
/// </summary>
void UIMissionBrowserPresenterClass::Execute(UIIntent const & intent)
{
	if (intent.Name == "rowclick" || intent.Name == "rowplay") {
		if (!Index_In_Range(intent.Value, State.Rows.size())) {
			return;
		}

		UIBrowserRow const row = State.Rows[intent.Value];
		if (row.Header) {
			if (intent.Name == "rowclick") {
				Toggle(row.Index);
			}
			return;
		}

		Select(row.Index);
		if (intent.Name == "rowplay") {
			Execute(UIIntent{"ok", 0, std::string()});
		}
	} else if (intent.Name == "difficulty") {
		if (Index_In_Range(intent.Value, State.Difficulties.size())) {
			State.Difficulty = State.Difficulties[intent.Value].Value;
		}
	} else if (intent.Name == "ok") {
		if (Index_In_Range(State.Selected, State.Missions.size()) && State.Missions[State.Selected].Playable) {
			Picked = State.Missions[State.Selected].Campaign;
			Result = UI_RESULT_ACCEPTED;
		}
	} else if (intent.Name == "cancel") {
		Result = UI_RESULT_CANCELLED;
	}
}


void UIMissionBrowserPresenterClass::Refresh(void)
{
}


/// <summary>
/// Selects a mission, fills the briefing through the service and shows why a mission cannot start.
/// </summary>
void UIMissionBrowserPresenterClass::Select(int index)
{
	if (!Index_In_Range(index, State.Missions.size())) {
		return;
	}

	State.Selected = index;
	UIBrowserMission const & mission = State.Missions[index];
	State.Subtitle = Index_In_Range(mission.ListGroup, State.ListHeadings.size()) ? State.ListHeadings[mission.ListGroup]
		: std::string(UI_Mission_Browser_Group_Title(mission.Group));
	State.Title = mission.Title;
	State.MapName = mission.Map;
	State.Playable = mission.Playable;
	State.Notice = mission.Playable ? std::string("Press Play to start this mission.") : mission.Reason;
	Service.Show_Mission(State, index);
	if (!mission.Description.empty()) {
		State.Briefing = Keep_Blank_Lines(mission.Description);
	}
	if (State.Briefing.empty()) {
		State.Briefing = "This mission has no briefing.";
	}
	UI_Mission_Browser_Layout(State);
}


/// <summary>
/// Opens a closed group or closes an open one, and rebuilds the rows.
/// </summary>
void UIMissionBrowserPresenterClass::Toggle(int group)
{
	if (!Index_In_Range(group, State.Groups.size())) {
		return;
	}

	State.Groups[group].Expanded = !State.Groups[group].Expanded;
	UI_Mission_Browser_Layout(State);
}
