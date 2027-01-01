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
#include "strutil.h"
#include "ui/uiclamp.h"

#include <algorithm>
#include <string_view>
#include <utility>


namespace
{

char const * const GROUP_TITLES[UI_BROWSER_GROUP_COUNT] = {
	"Yuri's Revenge: Allied",
	"Yuri's Revenge: Soviet",
	"Red Alert 2: Boot Camp",
	"Red Alert 2: Allied",
	"Red Alert 2: Soviet",
	"Other campaigns",
	"Epilogues",
	"Testing",
};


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
		if (!UI_Mission_Browser_In_Pack_Shown(state, mission)) {
			return(false);
		}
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


namespace
{

// The difficulty a mission was won on, or null when the win has none on record or the list no longer holds it.
UIChoice const * Won_Difficulty(UIMissionBrowserState const & state, UIBrowserMission const & mission)
{
	for (UIChoice const & difficulty : state.Difficulties) {
		if (difficulty.Value == mission.WonLevel) {
			return(&difficulty);
		}
	}
	return(nullptr);
}

}


std::string UI_Mission_Browser_Won_Text(UIMissionBrowserState const & state, UIBrowserMission const & mission)
{
	if (!state.ShowProgress || !mission.Completed) {
		return(std::string());
	}
	UIChoice const * const difficulty = Won_Difficulty(state, mission);
	return(difficulty == nullptr ? std::string("Won") : "Won on " + difficulty->Label);
}


UIMedalType UI_Mission_Level_Medal(int level)
{
	return(level <= 0 ? UI_MEDAL_BRONZE : level == 1 ? UI_MEDAL_SILVER : UI_MEDAL_GOLD);
}


UIMedalType UI_Mission_Browser_Medal(UIMissionBrowserState const & state, UIBrowserMission const & mission)
{
	if (!state.ShowProgress || !mission.Completed) {
		return(UI_MEDAL_NONE);
	}
	if (Won_Difficulty(state, mission) == nullptr) {
		return(UI_MEDAL_OUTLINE);
	}
	return(UI_Mission_Level_Medal(mission.WonLevel));
}


std::string UI_Mission_Browser_Group_Name(UIMissionBrowserState const & state, UIBrowserGroup const & group)
{
	if (Index_In_Range(group.ListGroup, state.ListHeadings.size())) {
		if (!state.PackShown.empty() && Index_In_Range(group.ListGroup, state.PackHeadings.size()) && !state.PackHeadings[group.ListGroup].empty()) {
			return(state.PackHeadings[group.ListGroup]);
		}
		return(state.ListHeadings[group.ListGroup]);
	}
	// A mod whose missions are the only ones on offer has nothing for them to be other than.
	if (group.Type == UI_BROWSER_OTHER && std::none_of(state.Groups.begin(), state.Groups.end(), [](UIBrowserGroup const & shown) {
			return(shown.ListGroup >= 0 || shown.Type < UI_BROWSER_OTHER);
		})) {
		return("Missions");
	}
	return(UI_Mission_Browser_Group_Title(group.Type));
}


namespace
{

/// <summary>
/// Gives the missions a list's headings and order. The headings follow the ones already there, and a mission that already has
/// a heading keeps it and its place, ahead of the ones placed now. With names the list's title, description and Enabled= also
/// replace the mission's own. Returns how many missions the list placed.
/// </summary>
int Place_Missions(UIMissionBrowserState & state, MissionListType const & list, bool names, std::string const & pack, std::string const & pack_name)
{
	int const base = (int)state.ListHeadings.size();
	state.ListHeadings.insert(state.ListHeadings.end(), list.Headings.begin(), list.Headings.end());
	state.PackHeadings.resize(base);
	for (std::string const & heading : list.Headings) {
		// UI_Mission_Browser_Name_Pack_List put the name of the pack in front of a list with more headings than one.
		state.PackHeadings.push_back(!pack_name.empty() && list.Headings.size() > 1 && heading.starts_with(pack_name + ": ") ? heading.substr(pack_name.size() + 2) : std::string());
	}

	std::vector<UIBrowserMission> ordered;
	std::vector<bool> placed(state.Missions.size(), false);
	for (int index = 0; index < (int)state.Missions.size(); index++) {
		if (state.Missions[index].ListGroup >= 0) {
			placed[index] = true;
			ordered.push_back(state.Missions[index]);
		}
	}

	int count = 0;
	for (MissionListMissionType const & entry : list.Missions) {
		for (int index = 0; index < (int)state.Missions.size(); index++) {
			UIBrowserMission & mission = state.Missions[index];
			if (placed[index] || _stricmp(mission.Pack.c_str(), pack.c_str()) != 0 || _stricmp(mission.Map.c_str(), entry.Scenario.c_str()) != 0) {
				continue;
			}

			placed[index] = true;
			if (names) {
				mission.Title = entry.Title;
				mission.Description = entry.Description;
				if (!entry.Enabled && mission.Playable) {
					mission.Playable = false;
					mission.Reason = "This mission is turned off in the mod's mission list.";
				}
			}
			mission.ListGroup = base + entry.Heading;
			ordered.push_back(mission);
			count++;
			break;
		}
	}

	for (int index = 0; index < (int)state.Missions.size(); index++) {
		if (!placed[index]) {
			ordered.push_back(state.Missions[index]);
		}
	}
	state.Missions = std::move(ordered);
	return(count);
}

}


int UI_Mission_Browser_Apply_List(UIMissionBrowserState & state, MissionListType const & list, std::string const & pack, std::string const & pack_name)
{
	return(Place_Missions(state, list, true, pack, pack_name));
}


int UI_Mission_Browser_Apply_Groups(UIMissionBrowserState & state, MissionGroupsType const & groups, std::string const & pack, std::string const & pack_name)
{
	std::erase_if(state.Missions, [&groups, &pack](UIBrowserMission const & mission) {
		return(_stricmp(mission.Pack.c_str(), pack.c_str()) == 0
			&& std::any_of(groups.Epilogues.begin(), groups.Epilogues.end(), [&mission](MissionEpilogueType const & epilogue) {
				return(_stricmp(mission.Map.c_str(), epilogue.Scenario.c_str()) == 0);
			}));
	});
	// The mod's grouping data wins over the heading an earlier list gave a mission.
	for (UIBrowserMission & mission : state.Missions) {
		if (_stricmp(mission.Pack.c_str(), pack.c_str()) == 0
			&& std::any_of(groups.Groups.Missions.begin(), groups.Groups.Missions.end(), [&mission](MissionListMissionType const & entry) {
				return(_stricmp(mission.Map.c_str(), entry.Scenario.c_str()) == 0);
			})) {
			mission.ListGroup = -1;
		}
	}
	return(Place_Missions(state, groups.Groups, false, pack, pack_name));
}


MissionListType UI_Mission_Browser_Name_Pack_List(MissionListType list, std::string const & pack_name)
{
	if (list.Headings.size() <= 1) {
		list.Headings.assign(1, pack_name);
		for (MissionListMissionType & mission : list.Missions) {
			mission.Heading = 0;
		}
		return(list);
	}
	for (std::string & heading : list.Headings) {
		heading = pack_name + ": " + heading;
	}
	return(list);
}


void UI_Mission_Browser_Place_Rest(UIMissionBrowserState & state, std::string const & pack, std::string const & pack_name)
{
	int heading = -1;
	for (UIBrowserMission & mission : state.Missions) {
		if (_stricmp(mission.Pack.c_str(), pack.c_str()) != 0 || mission.ListGroup >= 0) {
			continue;
		}
		if (heading < 0) {
			state.ListHeadings.push_back(pack_name);
			heading = (int)state.ListHeadings.size() - 1;
			state.PackHeadings.resize(state.ListHeadings.size());
		}
		mission.ListGroup = heading;
	}
}


void UI_Mission_Browser_Switch_Side(UIMissionBrowserState & state)
{
	std::swap(state.Missions, state.Other.Missions);
	std::swap(state.Groups, state.Other.Groups);
	std::swap(state.ListHeadings, state.Other.ListHeadings);
	std::swap(state.PackHeadings, state.Other.PackHeadings);
	std::swap(state.Selected, state.Other.Selected);
	std::swap(state.Empty, state.Other.Empty);
	std::swap(state.EmptyNote, state.Other.EmptyNote);
	state.Custom = !state.Custom;
	UI_Mission_Browser_Layout(state);
}


UIMissionBrowserState UI_Mission_Browser_Join_Sides(UIMissionBrowserState campaign, UIMissionBrowserState custom, bool show_custom)
{
	campaign.Other.Missions = std::move(custom.Missions);
	campaign.Other.Groups = std::move(custom.Groups);
	campaign.Other.ListHeadings = std::move(custom.ListHeadings);
	campaign.Other.PackHeadings = std::move(custom.PackHeadings);
	campaign.Packs = std::move(custom.Packs);
	campaign.PackShown = std::move(custom.PackShown);
	campaign.PackChoices = std::move(custom.PackChoices);
	campaign.PackChoice = custom.PackChoice;
	campaign.PackCount = std::move(custom.PackCount);
	campaign.OnePack = custom.OnePack;
	campaign.Other.Selected = custom.Selected;
	campaign.Other.Empty = std::move(custom.Empty);
	campaign.Other.EmptyNote = std::move(custom.EmptyNote);
	if (show_custom) {
		UI_Mission_Browser_Switch_Side(campaign);
	}
	return(campaign);
}


bool UI_Mission_Browser_In_Pack_Shown(UIMissionBrowserState const & state, UIBrowserMission const & mission)
{
	return(mission.Pack.empty() || state.PackShown.empty() || _stricmp(mission.Pack.c_str(), state.PackShown.c_str()) == 0);
}


void UI_Mission_Browser_Show_Pack(UIMissionBrowserState & state, std::string const & folder)
{
	state.PackShown.clear();
	state.PackChoices.clear();
	state.PackChoice = 0;
	if (state.Packs.size() != 1) {
		state.PackChoices.push_back(UIChoice{0, state.Packs.empty() ? "No packs" : "All packs"});
	}
	for (UIBrowserPack const & pack : state.Packs) {
		int const place = (int)state.PackChoices.size();
		state.PackChoices.push_back(UIChoice{place, pack.Name});
		if (state.Packs.size() == 1 || _stricmp(pack.Folder.c_str(), folder.c_str()) == 0) {
			state.PackChoice = place;
			state.PackShown = pack.Folder;
		}
	}

	state.OnePack = !state.PackShown.empty();

	int missions = 0;
	int won = 0;
	for (UIBrowserMission const & mission : state.Missions) {
		if (UI_Mission_Browser_In_Pack_Shown(state, mission)) {
			missions++;
			won += mission.Completed ? 1 : 0;
		}
	}
	state.PackCount.clear();
	if (!state.Packs.empty()) {
		state.PackCount = std::to_string(missions) + (missions == 1 ? " mission" : " missions");
		if (state.ShowProgress) {
			state.PackCount += ", " + std::to_string(won) + " won";
		}
	}
	UI_Mission_Browser_Build_Groups(state);
}


std::vector<std::string> UI_Mission_Browser_Paragraphs(std::string const & briefing)
{
	std::vector<std::string> paragraphs;
	std::string current;
	for (std::string_view line : Split_Views(briefing, '\n')) {
		line = Trim_Chars(line, TRIM_SPACE_TAB_EOL);
		if (!line.empty()) {
			current += (current.empty() ? "" : "\n");
			current += line;
		} else if (!current.empty()) {
			paragraphs.push_back(current);
			current.clear();
		}
	}
	if (!current.empty()) {
		paragraphs.push_back(current);
	}
	return(paragraphs);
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
			if (state.Missions[index].ListGroup == heading && UI_Mission_Browser_In_Pack_Shown(state, state.Missions[index])) {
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
			if (state.Missions[index].Group == type && state.Missions[index].ListGroup < 0 && UI_Mission_Browser_In_Pack_Shown(state, state.Missions[index])) {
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
			+ " (" + (state.ShowProgress ? std::to_string(std::count_if(group.Missions.begin(), group.Missions.end(), [&state](int index) {
				return(state.Missions[index].Completed);
			})) + " / " + std::to_string(group.Missions.size()) + " completed" : std::to_string(group.Missions.size())) + ")";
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
			row.Medal = UI_Mission_Browser_Medal(state, mission);
			if (row.Medal != UI_MEDAL_NONE) {
				UIChoice const * const difficulty = Won_Difficulty(state, mission);
				row.Status = difficulty == nullptr ? std::string("Won") : difficulty->Label;
			}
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
		State.Notice = State.Missions.empty() ? std::string() : std::string("Pick a mission to start it.");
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
	} else if (intent.Name == "side") {
		if ((intent.Value != 0) != State.Custom) {
			Switch_Side();
		}
	} else if (intent.Name == "pack") {
		// A list that is filled again sends its own choice, which changes nothing.
		if (State.Custom && intent.Value != State.PackChoice) {
			State.PackNote.clear();
			State.Renaming = false;
			Show_Pack(intent.Value);
		}
	} else if (intent.Name == "addpack") {
		Busy = true;
		std::string const path = Service.Pick_Pack();
		Busy = false;
		Add_Pack(path);
	} else if (intent.Name == "removepack") {
		if (UIBrowserPack const * const pack = Chosen_Pack()) {
			UIBrowserPack const copy = *pack;
			State.Renaming = false;
			Busy = true;
			UIPackChange const change = Service.Remove_Pack(copy);
			Busy = false;
			Apply_Change(change);
		}
	} else if (intent.Name == "renamepack") {
		if (UIBrowserPack const * const pack = Chosen_Pack()) {
			State.Renaming = true;
			State.PackName = pack->Name;
			State.PackNote.clear();
		}
	} else if (intent.Name == "packname") {
		if (State.Renaming) {
			State.PackName = intent.Text;
		}
	} else if (intent.Name == "savename" || (State.Renaming && intent.Name == "ok")) {
		// Enter in the name's field saves it and does not start the mission.
		UIBrowserPack const * const pack = Chosen_Pack();
		std::string const name(Trim_Chars(State.PackName, TRIM_SPACE_TAB_EOL));
		if (State.Renaming && pack != nullptr && !name.empty()) {
			UIBrowserPack const copy = *pack;
			State.Renaming = false;
			if (name != copy.Name) {
				Apply_Change(Service.Rename_Pack(copy, name));
			}
		}
	} else if (intent.Name == "keepname" || (State.Renaming && intent.Name == "cancel")) {
		State.Renaming = false;
	} else if (intent.Name == "ok") {
		if (Index_In_Range(State.Selected, State.Missions.size()) && State.Missions[State.Selected].Playable) {
			Picked = State.Missions[State.Selected].Campaign;
			Result = UI_RESULT_ACCEPTED;
		}
	} else if (intent.Name == "cancel") {
		Result = UI_RESULT_CANCELLED;
	}
}


/// <summary>
/// Adds the pack in a file dropped on the window.
/// </summary>
void UIMissionBrowserPresenterClass::Refresh(void)
{
	if (!Busy) {
		Add_Pack(Service.Dropped_File());
	}
}


void UIMissionBrowserPresenterClass::Add_Pack(std::string const & path)
{
	if (path.empty()) {
		return;
	}
	State.Renaming = false;
	State.PackNote.clear();
	Busy = true;
	UIPackChange const change = Service.Add_Pack(path);
	Busy = false;
	Apply_Change(change);
}


UIBrowserPack const * UIMissionBrowserPresenterClass::Chosen_Pack(void) const
{
	auto const pack = std::find_if(State.Packs.begin(), State.Packs.end(), [this](UIBrowserPack const & each) {
		return(!State.PackShown.empty() && _stricmp(each.Folder.c_str(), State.PackShown.c_str()) == 0);
	});
	return(State.Custom && pack != State.Packs.end() ? &*pack : nullptr);
}


/// <summary>
/// Shows the packs as they are after a change, on the Custom side with the changed pack chosen.
/// </summary>
void UIMissionBrowserPresenterClass::Apply_Change(UIPackChange const & change)
{
	if (change.Changed) {
		Service.Read_Again(State);
		if (!State.Custom) {
			UI_Mission_Browser_Switch_Side(State);
		}
		if (!change.Folder.empty()) {
			UI_Mission_Browser_Show_Pack(State, change.Folder);
		}
		Show_Pack(State.PackChoice);
	}
	State.PackNote = change.Note;
	if (change.Count) {
		State.PackNote += ": " + State.PackCount.substr(0, State.PackCount.find(',')) + ".";
	}
	if (!change.More.empty()) {
		State.PackNote += " " + change.More;
	}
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
	State.HasMission = true;
	UIBrowserMission const & mission = State.Missions[index];
	for (UIBrowserPack & pack : State.Packs) {
		if (_stricmp(pack.Folder.c_str(), mission.Pack.c_str()) == 0) {
			pack.LastMission = mission.Key;
		}
	}
	State.Subtitle = UI_Mission_Browser_Group_Name(State, UIBrowserGroup{mission.Group, mission.ListGroup});
	State.Title = mission.Title;
	State.MapName = mission.Map;
	State.Playable = mission.Playable;
	State.Notice = mission.Playable ? std::string() : mission.Reason;
	State.Won = UI_Mission_Browser_Won_Text(State, mission);
	State.WonMedal = UI_Mission_Browser_Medal(State, mission);
	Service.Show_Mission(State, index);
	if (!mission.Description.empty()) {
		State.Briefing = mission.Description;
	}
	State.Paragraphs = UI_Mission_Browser_Paragraphs(State.Briefing);
	if (State.Paragraphs.empty()) {
		State.Briefing = "This mission has no briefing.";
		State.Paragraphs.push_back(State.Briefing);
	}
	UI_Mission_Browser_Layout(State);
}


/// <summary>
/// Shows the other side of the list, with the mission last selected on it; a side with none selected shows no briefing.
/// </summary>
void UIMissionBrowserPresenterClass::Switch_Side(void)
{
	UI_Mission_Browser_Switch_Side(State);
	if (Index_In_Range(State.Selected, State.Missions.size())) {
		Select(State.Selected);
	} else {
		Clear_Mission();
	}
}


/// <summary>
/// Shows one pack alone or all of them, with the mission last selected there, or else the first that can start.
/// </summary>
void UIMissionBrowserPresenterClass::Show_Pack(int choice)
{
	if (!Index_In_Range(choice, State.PackChoices.size())) {
		return;
	}
	// The first entry is "All packs", unless there is one pack only and the choice has nothing to change.
	int const place = State.Packs.size() == 1 ? choice : choice - 1;
	std::string const folder = Index_In_Range(place, State.Packs.size()) ? State.Packs[place].Folder : std::string();
	UI_Mission_Browser_Show_Pack(State, folder);

	// All packs keep the mission that is selected. A pack alone shows its own.
	if (!folder.empty()) {
		std::string const last = State.Packs[place].LastMission;
		State.Selected = -1;
		for (int index = 0; index < (int)State.Missions.size(); index++) {
			if (_stricmp(State.Missions[index].Pack.c_str(), folder.c_str()) == 0 && _stricmp(State.Missions[index].Key.c_str(), last.c_str()) == 0) {
				State.Selected = index;
			}
		}
	}
	if (!Index_In_Range(State.Selected, State.Missions.size())) {
		State.Selected = UI_Mission_Browser_First_Playable(State);
	}
	UI_Mission_Browser_Build_Groups(State);
	UI_Mission_Browser_Layout(State);
	if (Index_In_Range(State.Selected, State.Missions.size())) {
		Select(State.Selected);
	} else {
		Clear_Mission();
	}
}


/// <summary>
/// Empties the briefing, for a list with no mission selected.
/// </summary>
void UIMissionBrowserPresenterClass::Clear_Mission(void)
{
	State.HasMission = false;
	State.Playable = false;
	State.Subtitle.clear();
	State.Title.clear();
	State.MapName.clear();
	State.Briefing.clear();
	State.Paragraphs.clear();
	State.Notice.clear();
	State.Won.clear();
	State.WonMedal = UI_MEDAL_NONE;
	int const generation = State.Preview.Generation + 1;
	State.Preview = UIMapPreviewImage();
	State.Preview.Generation = generation;
	State.HasPreview = false;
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
